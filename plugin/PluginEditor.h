#pragma once
#include "PluginProcessor.h"

namespace ui {
const juce::Colour bg { 0xff1b1916 }, panel { 0xff262320 }, wood { 0xffc98a3c }, ink { 0xffece7df },
                   muted { 0xffa59e93 }, wind { 0xff6fa8e0 }, warn { 0xfff0a53a }, ok { 0xff8fc46a };
}

class ConsolePage;
class WindPage;
class WorkshopPage;
class RoomPage;

class Opus17Editor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit Opus17Editor(Opus17Processor&);
    ~Opus17Editor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    Opus17Processor& proc;
    juce::TabbedComponent tabs { juce::TabbedButtonBar::TabsAtTop };
    std::unique_ptr<ConsolePage> console;
    std::unique_ptr<WindPage> windPage;
    std::unique_ptr<WorkshopPage> workshop;
    std::unique_ptr<RoomPage> room;
    juce::MidiKeyboardComponent keyboard;
    juce::Label status;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Opus17Editor)
};
