#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "Organ.h"
#include "Voicing.h"

// Commands from the editor to the audio thread (the engine is only touched there).
struct EngineCmd {
    enum Type { Part, Cal, ResetNote, ResetAll, Temperature } type = Part;
    int note = 0; int field = 0; double value = 0;
};

enum PartField { fCutup, fFlueH, fToeD, fL, fY0, fNumPartFields };
enum CalField { cGrowth, cPhase, cWallX, cNoise, cNumCalFields };

class Opus17Processor : public juce::AudioProcessor {
public:
    Opus17Processor();
    ~Opus17Processor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Opus 17"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Gedackt 8'"; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // ---- used by the editor (message thread)
    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;
    double getPart(int note, int field) const { return uiParts[size_t(note)][size_t(field)]; }
    double getCal(int field) const { return uiCal[size_t(field)]; }
    void setPart(int note, int field, double v);
    void setCal(int field, double v);
    void resetNote(int note);
    void resetAll();
    void loadImpulseResponse(const juce::File& f);
    void loadBuiltInImpulseResponse();
    juce::String irName { "Lyddington (built-in)" }, irPath;
    std::atomic<bool> hasIR { false };
    static bool hasBuiltInIR();

    // meters (written by the audio thread)
    std::atomic<float> mBlower { 0 }, mRes { 0 }, mRise { 0 }, mChest { 0 }, mCpu { 0 };
    std::atomic<int> mActive { 0 };
    std::array<std::atomic<float>, o17::kNotes> mGroove {}, mFoot {}, mJet {}, mLevel {};

    static juce::String noteName(int note);
    static double partDefault(int note, int field);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout();
    void pushCmd(const EngineCmd& c);
    void applyCommands();
    void applyPartToEngine(int note, int field, double v);

    o17::Organ organ;
    juce::dsp::Convolution convolution;
    juce::AudioBuffer<float> dry;
    double sr = 48000;
    float lastTemp = -1000, lastWind = -1;

    juce::AbstractFifo fifo { 1024 };
    std::array<EngineCmd, 1024> cmdBuf {};

    std::array<std::array<double, fNumPartFields>, o17::kNotes> uiParts {};
    std::array<double, cNumCalFields> uiCal {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Opus17Processor)
};
