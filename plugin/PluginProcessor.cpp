#include "PluginProcessor.h"
#include "PluginEditor.h"
#if O17_HAS_BUILTIN_IR
#include "BinaryData.h"
#endif

using namespace juce;

static constexpr double kOutputScale = 0.3;    // Pa at 1 m -> digital full scale (playback gain only)

Opus17Processor::Opus17Processor()
    : AudioProcessor(BusesProperties().withOutput("Output", AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "params", makeLayout())
{
    organ.applyVoicing(o17::kVoicing);
    for (int n = 0; n < o17::kNotes; ++n)
        for (int f = 0; f < fNumPartFields; ++f) uiParts[size_t(n)][size_t(f)] = partDefault(n, f);
    const o17::StopCalibration c;
    uiCal = { c.growthScale, c.phaseSpeed, c.wallX, c.noise };
    organ.cal.growthScale = 0.35;   // the stop's calibration used for voicing (engine/Voicing.h)
    uiCal[cGrowth] = 0.35;
}

AudioProcessorValueTreeState::ParameterLayout Opus17Processor::makeLayout() {
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    p.push_back(std::make_unique<AudioParameterBool>(ParameterID { "stop", 1 }, "Gedackt 8'", true));
    p.push_back(std::make_unique<AudioParameterBool>(ParameterID { "blower", 1 }, "Blower", true));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "volume", 1 }, "Volume", NormalisableRange<float>(-40.f, 12.f, 0.1f), 0.f, AudioParameterFloatAttributes().withLabel("dB")));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "room", 1 }, "Room", NormalisableRange<float>(0.f, 1.f, 0.01f), 0.85f));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "temp", 1 }, "Air temperature", NormalisableRange<float>(0.f, 30.f, 0.1f), 13.f, AudioParameterFloatAttributes().withLabel("C")));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "wind", 1 }, "Wind pressure", NormalisableRange<float>(250.f, 900.f, 1.f), 550.f, AudioParameterFloatAttributes().withLabel("Pa")));
    return { p.begin(), p.end() };
}

double Opus17Processor::partDefault(int note, int field) {
    const auto& v = o17::kVoicing[note];
    switch (field) {
        case fCutup: return v.cutup; case fFlueH: return v.flueH; case fToeD: return v.toeD;
        case fL: return v.L; case fY0: return v.y0; default: return 0;
    }
}

String Opus17Processor::noteName(int note) {
    static const char* n[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const int midi = note + o17::kLowestMidi;
    return String(n[midi % 12]) + String(midi / 12 - 1);
}

bool Opus17Processor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    return layouts.getMainOutputChannelSet() == AudioChannelSet::stereo();
}

void Opus17Processor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    sr = sampleRate;
    organ.tempC = apvts.getRawParameterValue("temp")->load();
    organ.prepare(sr);
    lastTemp = float(organ.tempC);
    dsp::ProcessSpec spec { sr, juce::uint32(samplesPerBlock), 2 };
    convolution.prepare(spec);
    if (irPath.isEmpty()) loadBuiltInImpulseResponse(); else loadImpulseResponse(File(irPath));
    dry.setSize(2, samplesPerBlock);
}

bool Opus17Processor::hasBuiltInIR() {
   #if O17_HAS_BUILTIN_IR
    return true;
   #else
    return false;
   #endif
}

void Opus17Processor::loadBuiltInImpulseResponse() {
   #if O17_HAS_BUILTIN_IR
    convolution.loadImpulseResponse(BinaryData::lyddington_ortf_wav, size_t(BinaryData::lyddington_ortf_wavSize),
                                    dsp::Convolution::Stereo::yes, dsp::Convolution::Trim::no, 0,
                                    dsp::Convolution::Normalise::yes);
    irName = "Lyddington (built-in)"; irPath = {}; hasIR = true;
   #else
    irName = "none loaded (dry)"; irPath = {}; hasIR = false;
   #endif
}

void Opus17Processor::loadImpulseResponse(const File& f) {
    convolution.loadImpulseResponse(f, dsp::Convolution::Stereo::yes, dsp::Convolution::Trim::no, 0,
                                    dsp::Convolution::Normalise::yes);
    irName = f.getFileName(); irPath = f.getFullPathName(); hasIR = true;
}

// ---- commands
void Opus17Processor::pushCmd(const EngineCmd& c) {
    int s1, n1, s2, n2;
    fifo.prepareToWrite(1, s1, n1, s2, n2);
    if (n1 > 0) cmdBuf[size_t(s1)] = c; else if (n2 > 0) cmdBuf[size_t(s2)] = c;
    fifo.finishedWrite(n1 + n2);
}
void Opus17Processor::setPart(int note, int field, double v) { uiParts[size_t(note)][size_t(field)] = v; pushCmd({ EngineCmd::Part, note, field, v }); }
void Opus17Processor::setCal(int field, double v) { uiCal[size_t(field)] = v; pushCmd({ EngineCmd::Cal, 0, field, v }); }
void Opus17Processor::resetNote(int note) {
    for (int f = 0; f < fNumPartFields; ++f) uiParts[size_t(note)][size_t(f)] = partDefault(note, f);
    pushCmd({ EngineCmd::ResetNote, note, 0, 0 });
}
void Opus17Processor::resetAll() {
    for (int n = 0; n < o17::kNotes; ++n) for (int f = 0; f < fNumPartFields; ++f) uiParts[size_t(n)][size_t(f)] = partDefault(n, f);
    uiCal = { 0.35, 0.33, 1.3, 0.02 };
    pushCmd({ EngineCmd::ResetAll, 0, 0, 0 });
}

void Opus17Processor::applyPartToEngine(int note, int field, double v) {
    auto& p = organ.parts[size_t(note)];
    switch (field) {
        case fCutup: p.cutup = v; break; case fFlueH: p.flueH = v; break; case fToeD: p.toeD = v; break;
        case fL: p.L = v; break; case fY0: p.y0 = v; break; default: break;
    }
}

void Opus17Processor::applyCommands() {
    int s1, n1, s2, n2;
    fifo.prepareToRead(fifo.getNumReady(), s1, n1, s2, n2);
    auto run = [this](const EngineCmd& c) {
        switch (c.type) {
            case EngineCmd::Part: applyPartToEngine(c.note, c.field, c.value); organ.updatePart(c.note); break;
            case EngineCmd::Cal:
                if (c.field == cGrowth) organ.cal.growthScale = c.value;
                else if (c.field == cPhase) organ.cal.phaseSpeed = c.value;
                else if (c.field == cWallX) organ.cal.wallX = c.value;
                else if (c.field == cNoise) organ.cal.noise = c.value;
                organ.updateAllParts(); break;
            case EngineCmd::ResetNote:
                for (int f = 0; f < fNumPartFields; ++f) applyPartToEngine(c.note, f, partDefault(c.note, f));
                organ.updatePart(c.note); break;
            case EngineCmd::ResetAll:
                organ.applyVoicing(o17::kVoicing);
                organ.cal = o17::StopCalibration(); organ.cal.growthScale = 0.35;
                organ.updateAllParts(); break;
            default: break;
        }
    };
    for (int i = 0; i < n1; ++i) run(cmdBuf[size_t(s1 + i)]);
    for (int i = 0; i < n2; ++i) run(cmdBuf[size_t(s2 + i)]);
    fifo.finishedRead(n1 + n2);
}

void Opus17Processor::processBlock(AudioBuffer<float>& buffer, MidiBuffer& midi) {
    ScopedNoDenormals noDenormals;
    const auto t0 = Time::getHighResolutionTicks();
    const int N = buffer.getNumSamples();
    keyboardState.processNextMidiBuffer(midi, 0, N, true);
    applyCommands();

    const float temp = apvts.getRawParameterValue("temp")->load();
    if (std::abs(temp - lastTemp) > 0.05f) { organ.setTemperature(temp); lastTemp = temp; }
    const float wind = apvts.getRawParameterValue("wind")->load();
    if (wind != lastWind) { organ.wind.p.resM = wind * organ.wind.p.resA / 9.81; lastWind = wind; }   // weights on the reservoir
    organ.wind.blowerOn = apvts.getRawParameterValue("blower")->load() > 0.5f;
    organ.stopOn = apvts.getRawParameterValue("stop")->load() > 0.5f;

    float* L = buffer.getWritePointer(0);
    float* R = buffer.getWritePointer(1);
    int pos = 0;
    for (const auto meta : midi) {
        const int at = jlimit(0, N, meta.samplePosition);
        if (at > pos) { organ.process(L + pos, R + pos, at - pos); pos = at; }
        const auto m = meta.getMessage();
        if (m.isNoteOn()) organ.noteOn(m.getNoteNumber() - o17::kLowestMidi);
        else if (m.isNoteOff()) organ.noteOff(m.getNoteNumber() - o17::kLowestMidi);
        else if (m.isAllNotesOff() || m.isAllSoundOff()) organ.allOff();
    }
    if (pos < N) organ.process(L + pos, R + pos, N - pos);

    const float gain = float(kOutputScale * Decibels::decibelsToGain((double) apvts.getRawParameterValue("volume")->load()));
    const float wet = hasIR ? apvts.getRawParameterValue("room")->load() : 0.0f;
    if (dry.getNumSamples() < N) dry.setSize(2, N, false, false, true);
    dry.copyFrom(0, 0, buffer, 0, 0, N); dry.copyFrom(1, 0, buffer, 1, 0, N);
    if (hasIR) { dsp::AudioBlock<float> block(buffer); convolution.process(dsp::ProcessContextReplacing<float>(block)); }
    for (int ch = 0; ch < 2; ++ch) {
        float* o = buffer.getWritePointer(ch); const float* d = dry.getReadPointer(ch);
        for (int i = 0; i < N; ++i) o[i] = gain * (wet * o[i] + (1 - wet) * d[i]);
    }

    // meters
    mBlower = float(organ.wind.st.s); mRes = float(organ.wind.st.pr); mRise = float(organ.wind.st.x);
    mChest = float(organ.wind.st.pc); mActive = organ.activeCount();
    for (int n = 0; n < o17::kNotes; ++n) {
        const auto& p = organ.pipes[size_t(n)];
        mGroove[size_t(n)] = float(p.pg); mFoot[size_t(n)] = float(p.pf); mJet[size_t(n)] = float(p.Uj); mLevel[size_t(n)] = float(p.level);
    }
    const double secs = Time::highResolutionTicksToSeconds(Time::getHighResolutionTicks() - t0);
    mCpu = float(0.9 * mCpu.load() + 0.1 * secs / (N / sr));
}

void Opus17Processor::getStateInformation(MemoryBlock& destData) {
    auto state = apvts.copyState();
    auto xml = state.createXml();
    auto* v = xml->createNewChildElement("Voicing");
    for (int n = 0; n < o17::kNotes; ++n) {
        auto* e = v->createNewChildElement("Pipe");
        e->setAttribute("n", n);
        for (int f = 0; f < fNumPartFields; ++f) e->setAttribute("f" + String(f), uiParts[size_t(n)][size_t(f)]);
    }
    auto* c = xml->createNewChildElement("Calibration");
    for (int f = 0; f < cNumCalFields; ++f) c->setAttribute("c" + String(f), uiCal[size_t(f)]);
    xml->setAttribute("ir", irPath);
    copyXmlToBinary(*xml, destData);
}

void Opus17Processor::setStateInformation(const void* data, int sizeInBytes) {
    auto xml = getXmlFromBinary(data, sizeInBytes);
    if (!xml) return;
    if (auto* v = xml->getChildByName("Voicing")) {
        for (auto* e : v->getChildIterator()) {
            const int n = e->getIntAttribute("n", -1); if (n < 0 || n >= o17::kNotes) continue;
            for (int f = 0; f < fNumPartFields; ++f) setPart(n, f, e->getDoubleAttribute("f" + String(f), partDefault(n, f)));
        }
    }
    if (auto* c = xml->getChildByName("Calibration"))
        for (int f = 0; f < cNumCalFields; ++f) setCal(f, c->getDoubleAttribute("c" + String(f), uiCal[size_t(f)]));
    const auto ir = xml->getStringAttribute("ir");
    if (ir.isNotEmpty()) { File f(ir); if (f.existsAsFile()) loadImpulseResponse(f); }
    xml->deleteAllChildElementsWithTagName("Voicing");
    xml->deleteAllChildElementsWithTagName("Calibration");
    apvts.replaceState(ValueTree::fromXml(*xml));
}

juce::AudioProcessorEditor* Opus17Processor::createEditor() { return new Opus17Editor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Opus17Processor(); }
