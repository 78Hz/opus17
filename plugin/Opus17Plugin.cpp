// Opus 17 - physically modelled pipe organ
// DPF wrapper around the engine (engine/): parameters, state, MIDI timing, the room and the meters.
#include "DistrhoPlugin.hpp"
#include "Params.hpp"
#include "Room.hpp"

#include <atomic>
#include <chrono>
#include <cmath>
#include <mutex>
#include <vector>

START_NAMESPACE_DISTRHO

using namespace o17;

// Pa at 1 m -> digital full scale (playback gain only). 0.1: an eight-note chord over three octaves
// (C, c, e, g, c', e', g', c'') peaks at about 5 Pa in the engine, so at about -6 dBFS here.
static constexpr double kOutputScale = 0.1;

class Opus17Plugin : public Plugin
{
public:
    Opus17Plugin()
        : Plugin(kNumParams, 0, kNumStates)
    {
        for (int i = 0; i < kNumParams; ++i) pv[i].store(paramInfo(i).def, std::memory_order_relaxed);
        staged.setDefaults();
        applied.setDefaults();
        stagedDirty = true;
        prepareEngine(getSampleRate());
    }

protected:
    const char* getLabel() const override { return "Opus17"; }
    const char* getDescription() const override
    {
        return "Physically modelled pipe organ: one manual, Gedackt 8'. Wind, pipes and air computed, no samples.";
    }
    const char* getMaker() const override { return "78Hz"; }
    const char* getHomePage() const override { return "https://github.com/78Hz/opus17"; }
    const char* getLicense() const override { return "GPL-3.0"; }
    uint32_t getVersion() const override { return d_version(0, 2, 0); }

    void initAudioPort(bool input, uint32_t index, AudioPort& port) override
    {
        port.groupId = kPortGroupStereo;
        Plugin::initAudioPort(input, index, port);
    }

    void initParameter(uint32_t index, Parameter& p) override
    {
        const ParamInfo& info = paramInfo((int)index);
        p.name = info.name;
        p.symbol = info.symbol;
        p.unit = info.unit;
        p.ranges.min = info.min;
        p.ranges.max = info.max;
        p.ranges.def = info.def;
        switch (info.type)
        {
        case kPBool:   p.hints = kParameterIsAutomatable | kParameterIsBoolean | kParameterIsInteger; break;
        case kPOutput: p.hints = kParameterIsOutput; break;
        default:       p.hints = kParameterIsAutomatable; break;
        }
    }

    void initState(uint32_t index, State& state) override
    {
        state.key = kStateKeys[index];
        state.label = kStateKeys[index];
        state.defaultValue = "";
        state.hints = kStateIsHostReadable;
    }

    float getParameterValue(uint32_t index) const override
    {
        return index < (uint32_t)kNumParams ? pv[index].load(std::memory_order_relaxed) : 0.f;
    }

    void setParameterValue(uint32_t index, float value) override
    {
        if (index < (uint32_t)kOutFirst) pv[index].store(value, std::memory_order_relaxed);
    }

    String getState(const char* key) const override
    {
        std::lock_guard<std::mutex> lock(stateMutex);
        for (int i = 0; i < kNumStates; ++i)
            if (std::strcmp(key, kStateKeys[i]) == 0) return String(states[i].c_str());
        return String();
    }

    void setState(const char* key, const char* value) override
    {
        const std::string v = value ? value : "";
        if (std::strcmp(key, kStateKeys[kStateIr]) == 0)
        {
            { std::lock_guard<std::mutex> lock(stateMutex); states[kStateIr] = v; }
            std::string err;
            room.load(v, getSampleRate(), err);   // on failure the plugin stays dry; the UI reports the error
            return;
        }
        std::lock_guard<std::mutex> lock(stateMutex);
        if (std::strcmp(key, kStateKeys[kStatePipes]) == 0) { states[kStatePipes] = v; parsePipes(v.c_str(), staged); stagedDirty = true; }
        else if (std::strcmp(key, kStateKeys[kStateCalibration]) == 0) { states[kStateCalibration] = v; parseCal(v.c_str(), staged); stagedDirty = true; }
    }

    void activate() override
    {
        prepareEngine(getSampleRate());
    }

    void sampleRateChanged(double newSampleRate) override
    {
        prepareEngine(newSampleRate);
    }

    void run(const float**, float** outputs, uint32_t frames, const MidiEvent* events, uint32_t eventCount) override
    {
        const auto t0 = std::chrono::steady_clock::now();
        float* const L = outputs[0];
        float* const R = outputs[1];

        takeVoicing();
        const float temp = pv[kParamTemp].load(std::memory_order_relaxed);
        if (std::fabs(temp - lastTemp) > 0.05f) { organ.setTemperature(temp); lastTemp = temp; }
        const float wind = pv[kParamWind].load(std::memory_order_relaxed);
        if (wind != lastWind) { organ.wind.p.resM = wind * organ.wind.p.resA / 9.81; lastWind = wind; }   // weights on the reservoir
        organ.wind.blowerOn = pv[kParamBlower].load(std::memory_order_relaxed) > 0.5f;
        organ.stopOn = pv[kParamStop].load(std::memory_order_relaxed) > 0.5f;

        uint32_t pos = 0;
        for (uint32_t e = 0; e < eventCount; ++e)
        {
            const MidiEvent& ev = events[e];
            const uint32_t at = std::min(ev.frame, frames);
            if (at > pos) { organ.process(L + pos, R + pos, (int)(at - pos)); pos = at; }
            const uint8_t* d = ev.size > MidiEvent::kDataSize ? ev.dataExt : ev.data;
            if (ev.size < 3) continue;
            const uint8_t status = d[0] & 0xF0;
            const int key = (int)d[1] - kLowestMidi;
            if (status == 0x90 && d[2] > 0) organ.noteOn(key);
            else if (status == 0x80 || (status == 0x90 && d[2] == 0)) organ.noteOff(key);
            else if (status == 0xB0 && (d[1] == 120 || d[1] == 123)) organ.allOff();
        }
        if (pos < frames) organ.process(L + pos, R + pos, (int)(frames - pos));

        const float gain = (float)(kOutputScale * std::pow(10.0, pv[kParamVolume].load(std::memory_order_relaxed) / 20.0));
        const float wet = pv[kParamRoom].load(std::memory_order_relaxed);
        for (uint32_t done = 0; done < frames;)
        {
            const uint32_t n = std::min<uint32_t>(frames - done, (uint32_t)scratchIn.size());
            room.process(L + done, R + done, (int)n, wet, scratchIn.data(), scratchL.data(), scratchR.data());
            done += n;
        }
        for (uint32_t i = 0; i < frames; ++i) { L[i] *= gain; R[i] *= gain; }

        writeMeters();
        const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        const double budget = frames / getSampleRate();
        load = 0.9 * load + 0.1 * (budget > 0 ? secs / budget : 0.0);
        pv[kOutLoad].store((float)load, std::memory_order_relaxed);
    }

private:
    void prepareEngine(double fs)
    {
        if (fs <= 0) fs = 48000;
        {
            std::lock_guard<std::mutex> lock(stateMutex);
            applied = staged;
            stagedDirty = false;
        }
        copyTableToEngine();
        organ.tempC = pv[kParamTemp].load(std::memory_order_relaxed);
        organ.prepare(fs);
        lastTemp = (float)organ.tempC;
        lastWind = -1.f;
        const size_t block = std::max<size_t>(64, getBufferSize());
        scratchIn.assign(block, 0.f); scratchL.assign(block, 0.f); scratchR.assign(block, 0.f);
        std::string ir;
        { std::lock_guard<std::mutex> lock(stateMutex); ir = states[kStateIr]; }
        std::string err;
        room.load(ir, fs, err);
    }

    void copyTableToEngine()
    {
        for (int n = 0; n < kNotes; ++n)
        {
            auto& p = organ.parts[(size_t)n];
            p.cutup = applied.part[n][fCutup]; p.flueH = applied.part[n][fFlueH]; p.toeD = applied.part[n][fToeD];
            p.L = applied.part[n][fL]; p.y0 = applied.part[n][fY0];
        }
        organ.cal = StopCalibration();
        organ.cal.growthScale = applied.cal[cGrowth];
        organ.cal.phaseSpeed = applied.cal[cPhase];
        organ.cal.wallX = applied.cal[cWallX];
        organ.cal.noise = applied.cal[cNoise];
    }

    // audio thread: picks up edited pipes and calibration if the state is not being written just now
    void takeVoicing()
    {
        std::unique_lock<std::mutex> lock(stateMutex, std::try_to_lock);
        if (!lock.owns_lock() || !stagedDirty) return;
        bool calChanged = false;
        bool noteChanged[kNotes] = {};
        for (int f = 0; f < kNumCalFields; ++f) if (staged.cal[f] != applied.cal[f]) calChanged = true;
        for (int n = 0; n < kNotes; ++n)
            for (int f = 0; f < kNumPartFields; ++f) if (staged.part[n][f] != applied.part[n][f]) noteChanged[n] = true;
        applied = staged;
        stagedDirty = false;
        lock.unlock();
        copyTableToEngine();
        if (calChanged) organ.updateAllParts();
        else for (int n = 0; n < kNotes; ++n) if (noteChanged[n]) organ.updatePart(n);
    }

    void writeMeters()
    {
        auto put = [this](int i, double v) { pv[i].store((float)v, std::memory_order_relaxed); };
        put(kOutBlower, organ.wind.st.s);
        put(kOutReservoir, organ.wind.st.pr);
        put(kOutRise, organ.wind.st.x);
        put(kOutChest, organ.wind.st.pc);
        put(kOutActive, organ.activeCount());
        uint32_t bits[3] = {};
        int slot = 0;
        for (int n = 0; n < kNotes; ++n)
        {
            const Pipe& p = organ.pipes[(size_t)n];
            const bool wind = p.pg >= 1.0 || p.pf >= 1.0;
            if (wind) bits[n / 21] |= 1u << (n % 21);
            if (wind && slot < kSlots)
            {
                put(kOutSlot0 + slot * 4 + 0, n); put(kOutSlot0 + slot * 4 + 1, p.pg);
                put(kOutSlot0 + slot * 4 + 2, p.pf); put(kOutSlot0 + slot * 4 + 3, p.Uj);
                ++slot;
            }
        }
        for (; slot < kSlots; ++slot) { put(kOutSlot0 + slot * 4, -1); for (int k = 1; k < 4; ++k) put(kOutSlot0 + slot * 4 + k, 0); }
        put(kOutKeys0, bits[0]); put(kOutKeys1, bits[1]); put(kOutKeys2, bits[2]);
    }

    Organ organ;
    Room room;
    std::atomic<float> pv[kNumParams];
    mutable std::mutex stateMutex;
    std::string states[kNumStates];
    VoicingTable staged, applied;   // staged: written by setState; applied: what the engine has (audio thread)
    bool stagedDirty = false;
    float lastTemp = -1000.f, lastWind = -1.f;
    double load = 0;
    std::vector<float> scratchIn, scratchL, scratchR;

    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Opus17Plugin)
};

Plugin* createPlugin()
{
    return new Opus17Plugin();
}

END_NAMESPACE_DISTRHO
