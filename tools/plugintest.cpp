// Headless test of the plugin processor: plays notes through processBlock, checks output and timing.
#include <juce_audio_processors/juce_audio_processors.h>
#include <cstdio>
#include <cmath>
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();
int main() {
    juce::ScopedJuceInitialiser_GUI init;
    std::unique_ptr<juce::AudioProcessor> p(createPluginFilter());
    const double sr = 44100; const int bs = 256;
    p->setPlayConfigDetails(0, 2, sr, bs);
    p->prepareToPlay(sr, bs);
    juce::AudioBuffer<float> buf(2, bs); juce::MidiBuffer midi;
    double peak = 0, sum2 = 0; long n = 0; bool bad = false;
    const int blocks = int(8 * sr / bs);
    auto t0 = juce::Time::getMillisecondCounterHiRes();
    for (int b = 0; b < blocks; ++b) {
        midi.clear();
        const double t = b * bs / sr;
        if (b == int(3.0 * sr / bs)) for (int k : {48, 52, 55, 60, 64, 67, 72}) midi.addEvent(juce::MidiMessage::noteOn(1, k, 0.8f), 10);
        if (b == int(6.0 * sr / bs)) for (int k : {48, 52, 55, 60, 64, 67, 72}) midi.addEvent(juce::MidiMessage::noteOff(1, k), 5);
        buf.clear();
        p->processBlock(buf, midi);
        for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < bs; ++i) {
            const float v = buf.getSample(ch, i); if (!std::isfinite(v)) bad = true;
            if (t > 3.5 && t < 6.0) { peak = std::max(peak, (double) std::fabs(v)); sum2 += v * v; ++n; }
        }
    }
    auto ms = juce::Time::getMillisecondCounterHiRes() - t0;
    std::printf("finite: %s  chord peak %.3f  rms %.4f  time %.0f ms for 8 s audio (%.1f %% realtime)\n", bad ? "NO" : "yes", peak, std::sqrt(sum2 / std::max(1L, n)), ms, ms / 80.0);
    // state round trip
    juce::MemoryBlock mb; p->getStateInformation(mb); p->setStateInformation(mb.getData(), int(mb.getSize()));
    std::printf("state bytes %d\n", int(mb.getSize()));
    return bad ? 1 : 0;
}
