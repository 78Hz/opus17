#include "PluginEditor.h"

using namespace juce;
using SA = AudioProcessorValueTreeState::SliderAttachment;
using BA = AudioProcessorValueTreeState::ButtonAttachment;

namespace {
Font fontOf(float size, bool bold = false) {
   #if JUCE_MAJOR_VERSION >= 8
    return Font(FontOptions(size, bold ? Font::bold : Font::plain));
   #else
    return Font(size, bold ? Font::bold : Font::plain);
   #endif
}
void styleRotary(Slider& s) {
    s.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(Slider::TextBoxBelow, false, 80, 20);
    s.setColour(Slider::rotarySliderFillColourId, ui::wood);
    s.setColour(Slider::textBoxTextColourId, ui::ink);
    s.setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
}
void styleLabel(Label& l, float size = 14.f, Colour c = ui::ink, bool bold = false) {
    l.setFont(fontOf(size, bold)); l.setColour(Label::textColourId, c);
}
// a draw stop: round knob with engraved name, pulled = on
class DrawStop : public ToggleButton {
public:
    using ToggleButton::ToggleButton;
    void paintButton(Graphics& g, bool over, bool) override {
        auto r = getLocalBounds().toFloat().reduced(4);
        const float d = jmin(r.getWidth(), r.getHeight());
        auto c = r.withSizeKeepingCentre(d, d);
        const bool on = getToggleState();
        g.setColour(Colours::black.withAlpha(0.5f)); g.fillEllipse(c.translated(2, 3));
        g.setColour(on ? Colour(0xfff3ead8) : Colour(0xffd8cfbf).darker(0.25f)); g.fillEllipse(c);
        g.setColour(on ? ui::wood : Colour(0xff6d655a)); g.drawEllipse(c.reduced(3), 3.f);
        if (over) { g.setColour(Colours::white.withAlpha(0.08f)); g.fillEllipse(c); }
        g.setColour(Colour(0xff2a2018));
        g.setFont(fontOf(d * 0.17f, true));
        g.drawFittedText(getButtonText(), c.reduced(d * 0.15f).toNearestInt(), Justification::centred, 2);
    }
};
class Switch : public ToggleButton {
public:
    using ToggleButton::ToggleButton;
    void paintButton(Graphics& g, bool, bool) override {
        auto r = getLocalBounds().toFloat().reduced(2);
        const bool on = getToggleState();
        g.setColour(on ? ui::ok.withAlpha(0.25f) : ui::panel.brighter(0.1f)); g.fillRoundedRectangle(r, 6);
        g.setColour(on ? ui::ok : ui::muted); g.drawRoundedRectangle(r, 6, 1.5f);
        g.setColour(ui::ink); g.setFont(fontOf(15.f, true));
        g.drawText(getButtonText() + (on ? ": on" : ": off"), r, Justification::centred);
    }
};
} // namespace

// ------------------------------------------------------------------ Console
class ConsolePage : public Component {
public:
    explicit ConsolePage(Opus17Processor& p) : proc(p) {
        stop.setButtonText("Gedackt 8'"); addAndMakeVisible(stop);
        stopA = std::make_unique<BA>(p.apvts, "stop", stop);
        blower.setButtonText("Blower"); addAndMakeVisible(blower);
        blowerA = std::make_unique<BA>(p.apvts, "blower", blower);
        for (auto* s : { &volume, &roomMix, &windP }) { styleRotary(*s); addAndMakeVisible(*s); }
        volA = std::make_unique<SA>(p.apvts, "volume", volume);
        roomA = std::make_unique<SA>(p.apvts, "room", roomMix);
        windA = std::make_unique<SA>(p.apvts, "wind", windP);
        for (auto* l : { &lVol, &lRoom, &lWind }) { styleLabel(*l, 13.f, ui::muted); l->setJustificationType(Justification::centred); addAndMakeVisible(*l); }
        lVol.setText("Volume", dontSendNotification); lRoom.setText("Room", dontSendNotification);
        lWind.setText("Wind pressure (reservoir weights)", dontSendNotification);
        styleLabel(title, 26.f, ui::ink, true); title.setText("Opus 17", dontSendNotification); addAndMakeVisible(title);
        styleLabel(sub, 14.f, ui::muted);
        sub.setText("One manual, C-c'''' (61 keys). Gedackt 8', stopped wood, Toepfer scale. Slider chest, weighted reservoir.", dontSendNotification);
        addAndMakeVisible(sub);
        styleLabel(meters, 15.f, ui::ink); addAndMakeVisible(meters);
    }
    void update() {
        meters.setText(String::formatted("Pallet box %.0f Pa   |   Pipes speaking %d   |   Engine load %.0f %%",
                       proc.mChest.load(), proc.mActive.load(), 100.0 * proc.mCpu.load()), dontSendNotification);
    }
    void paint(Graphics& g) override { g.fillAll(ui::bg); }
    void resized() override {
        auto r = getLocalBounds().reduced(20);
        auto top = r.removeFromTop(40); title.setBounds(top.removeFromLeft(200)); sub.setBounds(top);
        r.removeFromTop(10);
        auto row = r.removeFromTop(220);
        stop.setBounds(row.removeFromLeft(220).reduced(10));
        row.removeFromLeft(20);
        auto col = row.removeFromLeft(160); blower.setBounds(col.removeFromTop(50).reduced(4));
        auto knobs = row;
        const int w = knobs.getWidth() / 3;
        auto k1 = knobs.removeFromLeft(w), k2 = knobs.removeFromLeft(w), k3 = knobs;
        lVol.setBounds(k1.removeFromTop(20)); volume.setBounds(k1.reduced(10));
        lRoom.setBounds(k2.removeFromTop(20)); roomMix.setBounds(k2.reduced(10));
        lWind.setBounds(k3.removeFromTop(20)); windP.setBounds(k3.reduced(10));
        r.removeFromTop(10);
        meters.setBounds(r.removeFromTop(30));
    }
private:
    Opus17Processor& proc;
    DrawStop stop; Switch blower;
    Slider volume, roomMix, windP; Label lVol, lRoom, lWind, title, sub, meters;
    std::unique_ptr<BA> stopA, blowerA; std::unique_ptr<SA> volA, roomA, windA;
};

// ------------------------------------------------------------------ Wind
class WindPage : public Component {
public:
    explicit WindPage(Opus17Processor& p) : proc(p) {}
    void paint(Graphics& g) override {
        g.fillAll(ui::bg);
        auto r = getLocalBounds().reduced(20);
        g.setColour(ui::ink); g.setFont(fontOf(18.f, true));
        g.drawText("Wind, live: from blower to pipe foot", r.removeFromTop(28), Justification::left);
        r.removeFromTop(6);
        struct Row { const char* name; const char* what; float v, scale; String text; Colour c; };
        const float rise = proc.mRise.load();
        Row rows[] = {
            { "Blower", "spin", proc.mBlower.load(), 1.f, String(roundToInt(100 * proc.mBlower.load())) + " %", ui::wind },
            { "Reservoir", "pressure", proc.mRes.load(), 900.f, String(roundToInt(proc.mRes.load())) + " Pa", ui::wind },
            { "Top board", "rise", rise, 0.15f, String(roundToInt(rise * 1000)) + " mm", ui::wood },
            { "Pallet box", "pressure", proc.mChest.load(), 900.f, String(roundToInt(proc.mChest.load())) + " Pa", ui::wind },
        };
        for (auto& w : rows) drawRow(g, r.removeFromTop(34), w.name, w.what, w.v / w.scale, w.text, w.c);
        r.removeFromTop(16);
        g.setColour(ui::ink); g.setFont(fontOf(16.f, true));
        g.drawText("Pipes with wind (groove, foot, jet)", r.removeFromTop(24), Justification::left);
        g.setFont(fontOf(13.f));
        int shown = 0;
        for (int n = 0; n < o17::kNotes && shown < 10; ++n) {
            const float pg = proc.mGroove[size_t(n)].load(), pf = proc.mFoot[size_t(n)].load(), uj = proc.mJet[size_t(n)].load();
            if (pg < 1 && pf < 1) continue;
            auto line = r.removeFromTop(26); ++shown;
            g.setColour(ui::ink); g.drawText(Opus17Processor::noteName(n), line.removeFromLeft(60), Justification::left);
            auto third = line.getWidth() / 3;
            drawMini(g, line.removeFromLeft(third), "groove", pg / 900.f, String(roundToInt(pg)) + " Pa");
            drawMini(g, line.removeFromLeft(third), "foot", pf / 900.f, String(roundToInt(pf)) + " Pa");
            drawMini(g, line, "jet", uj / 40.f, String(uj, 1) + " m/s");
        }
        if (shown == 0) { g.setColour(ui::muted); g.drawText("Hold a key to see its groove, foot and jet.", r.removeFromTop(24), Justification::left); }
    }
private:
    static void drawRow(Graphics& g, Rectangle<int> r, const char* name, const char* what, float frac, const String& text, Colour c) {
        g.setColour(ui::ink); g.setFont(fontOf(15.f, true)); g.drawText(name, r.removeFromLeft(120), Justification::left);
        g.setColour(ui::muted); g.setFont(fontOf(12.f)); g.drawText(what, r.removeFromLeft(80), Justification::left);
        auto val = r.removeFromRight(90);
        auto bar = r.reduced(4, 9).toFloat();
        g.setColour(ui::panel); g.fillRoundedRectangle(bar, 3);
        g.setColour(c); g.fillRoundedRectangle(bar.withWidth(bar.getWidth() * jlimit(0.f, 1.f, frac)), 3);
        g.setColour(ui::ink); g.setFont(fontOf(14.f)); g.drawText(text, val, Justification::right);
    }
    static void drawMini(Graphics& g, Rectangle<int> r, const char* label, float frac, const String& text) {
        g.setColour(ui::muted); g.drawText(label, r.removeFromLeft(48), Justification::left);
        auto val = r.removeFromRight(70);
        auto bar = r.reduced(2, 8).toFloat();
        g.setColour(ui::panel); g.fillRoundedRectangle(bar, 2);
        g.setColour(ui::wind); g.fillRoundedRectangle(bar.withWidth(bar.getWidth() * jlimit(0.f, 1.f, frac)), 2);
        g.setColour(ui::ink); g.drawText(text, val, Justification::right);
    }
    Opus17Processor& proc;
};

// ------------------------------------------------------------------ Workshop
class WorkshopPage : public Component {
public:
    explicit WorkshopPage(Opus17Processor& p) : proc(p) {
        styleLabel(head, 18.f, ui::ink, true); head.setText("Workshop: physical parts", dontSendNotification); addAndMakeVisible(head);
        for (int n = 0; n < o17::kNotes; ++n) noteBox.addItem(Opus17Processor::noteName(n), n + 1);
        noteBox.setSelectedId(25, dontSendNotification);
        noteBox.onChange = [this] { refresh(); };
        addAndMakeVisible(noteBox);
        styleLabel(noteLabel, 14.f, ui::muted); noteLabel.setText("Pipe", dontSendNotification); addAndMakeVisible(noteLabel);
        // per-pipe parts: { field, label, unit, toUI, min, max, step, source }
        addPart(fCutup, "Cut-up", "% of mouth width", 100.0, 20, 45, 0.1, "Voiced. Toepfer: 1/4 at first, up to 1/3 (§986, §995, §1005)");
        addPart(fFlueH, "Flue height", "mm", 1000.0, 0.05, 3.0, 0.005, "Voiced (Toepfer gives no figure, §903)");
        addPart(fToeD, "Toe hole", "mm diameter", 1000.0, 0.5, 30.0, 0.05, "Voiced (Toepfer: rule only, §636-637)");
        addPart(fL, "Stopper position", "mm sounding length", 1000.0, 20.0, 1400.0, 0.1, "Tuned: equal temperament, a' = 440 Hz at 13 C");
        addPart(fY0, "Upper lip offset", "mm from jet centre", 1000.0, -2.0, 2.0, 0.01, "Voiced (0 = centred)");
        styleLabel(calHead, 16.f, ui::ink, true); calHead.setText("Stop calibration (whole rank)", dontSendNotification); addAndMakeVisible(calHead);
        addCal(cGrowth, "Jet growth", "x Bickley theory", 0.05, 2.0, 0.01, "Calibrated (theory alone overblows). Voiced at 0.35");
        addCal(cPhase, "Jet wave speed", "x centre velocity", 0.15, 0.7, 0.005, "Sutton & Elliott 1990, organ-pipe jet: 0.33");
        addCal(cWallX, "Wall loss", "x smooth-wall theory", 1.0, 2.0, 0.01, "Rucz et al. 2025, wooden pipes: 1.28-1.50");
        addCal(cNoise, "Air noise", "x rho V^2", 0.0, 0.1, 0.001, "Calibrated by ear (Verge: dipole, ~V^2)");
        restoreNote.setButtonText("Restore this pipe's voicing"); restoreNote.onClick = [this] { proc.resetNote(note()); refresh(); };
        restoreAll.setButtonText("Restore all pipes and calibration"); restoreAll.onClick = [this] { proc.resetAll(); refresh(); };
        addAndMakeVisible(restoreNote); addAndMakeVisible(restoreAll);
        styleLabel(info, 13.f, ui::muted); addAndMakeVisible(info);
        refresh();
    }
    void selectNote(int n) { noteBox.setSelectedId(n + 1); }
    void refresh() {
        const int n = note();
        for (auto& c : parts) {
            const double v = proc.getPart(n, c.field) * c.toUI;
            c.slider.setValue(v, dontSendNotification);
            const double d = Opus17Processor::partDefault(n, c.field) * c.toUI;
            c.tag.setText(c.source + (std::abs(v - d) > 1e-6 ? "   (changed; voiced " + String(d, 3) + ")" : String()), dontSendNotification);
        }
        for (auto& c : cals) c.slider.setValue(proc.getCal(c.field), dontSendNotification);
        info.setText("Pipe " + Opus17Processor::noteName(n) + ": target " + String(o17::targetFreq(n), 2) + " Hz.  Bore "
                     + String(o17::defaultParts(n).width * 1000, 1) + " mm square (Toepfer scale, extrapolated above c°).", dontSendNotification);
    }
    void paint(Graphics& g) override { g.fillAll(ui::bg); }
    void resized() override {
        auto r = getLocalBounds().reduced(20);
        auto top = r.removeFromTop(30); head.setBounds(top.removeFromLeft(320));
        noteLabel.setBounds(top.removeFromLeft(50)); noteBox.setBounds(top.removeFromLeft(110));
        r.removeFromTop(4); info.setBounds(r.removeFromTop(22));
        for (auto& c : parts) layoutRow(c, r.removeFromTop(44));
        r.removeFromTop(8); calHead.setBounds(r.removeFromTop(24));
        for (auto& c : cals) layoutRow(c, r.removeFromTop(44));
        r.removeFromTop(8);
        auto b = r.removeFromTop(32); restoreNote.setBounds(b.removeFromLeft(240)); b.removeFromLeft(10); restoreAll.setBounds(b.removeFromLeft(280));
    }
private:
    struct Ctl { int field = 0; double toUI = 1; String source; Slider slider; Label name, tag; };
    void initCtl(Ctl& c, const String& label, const String& unit, double mn, double mx, double step) {
        c.slider.setSliderStyle(Slider::LinearHorizontal);
        c.slider.setTextBoxStyle(Slider::TextBoxRight, false, 80, 22);
        c.slider.setRange(mn, mx, step);
        c.slider.setColour(Slider::trackColourId, ui::wood);
        c.slider.setColour(Slider::textBoxTextColourId, ui::ink);
        styleLabel(c.name, 14.f, ui::ink, true); c.name.setText(label + "  (" + unit + ")", dontSendNotification);
        styleLabel(c.tag, 12.f, ui::muted);
        addAndMakeVisible(c.slider); addAndMakeVisible(c.name); addAndMakeVisible(c.tag);
    }
    void addPart(int field, const String& label, const String& unit, double toUI, double mn, double mx, double step, const String& src) {
        auto& c = parts.emplace_back(); c.field = field; c.toUI = toUI; c.source = src;
        initCtl(c, label, unit, mn, mx, step);
        c.slider.onValueChange = [this, &c] { proc.setPart(note(), c.field, c.slider.getValue() / c.toUI); refreshTags(); };
    }
    void addCal(int field, const String& label, const String& unit, double mn, double mx, double step, const String& src) {
        auto& c = cals.emplace_back(); c.field = field; c.source = src;
        initCtl(c, label, unit, mn, mx, step); c.tag.setText(src, dontSendNotification);
        c.slider.onValueChange = [this, &c] { proc.setCal(c.field, c.slider.getValue()); };
    }
    void refreshTags() {
        const int n = note();
        for (auto& c : parts) {
            const double v = c.slider.getValue(), d = Opus17Processor::partDefault(n, c.field) * c.toUI;
            c.tag.setText(c.source + (std::abs(v - d) > 1e-6 ? "   (changed; voiced " + String(d, 3) + ")" : String()), dontSendNotification);
        }
    }
    void layoutRow(Ctl& c, Rectangle<int> r) {
        auto left = r.removeFromLeft(300);
        c.name.setBounds(left.removeFromTop(20)); c.tag.setBounds(left);
        c.slider.setBounds(r.reduced(0, 8));
    }
    int note() const { return jlimit(0, o17::kNotes - 1, noteBox.getSelectedId() - 1); }
    Opus17Processor& proc;
    Label head, noteLabel, calHead, info; ComboBox noteBox;
    std::list<Ctl> parts, cals;
    TextButton restoreNote, restoreAll;
};

// ------------------------------------------------------------------ Room
class RoomPage : public Component {
public:
    explicit RoomPage(Opus17Processor& p) : proc(p) {
        styleLabel(head, 18.f, ui::ink, true); head.setText("Room and air", dontSendNotification); addAndMakeVisible(head);
        styleLabel(irLabel, 14.f, ui::ink); addAndMakeVisible(irLabel);
        load.setButtonText("Load impulse response..."); addAndMakeVisible(load);
        load.onClick = [this] {
            chooser = std::make_unique<FileChooser>("Choose an impulse response", File(), "*.wav;*.aif;*.aiff;*.flac");
            chooser->launchAsync(FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this](const FileChooser& fc) {
                auto f = fc.getResult(); if (f.existsAsFile()) { proc.loadImpulseResponse(f); update(); }
            });
        };
        builtIn.setButtonText(Opus17Processor::hasBuiltInIR() ? "Use Lyddington (built-in)" : "No built-in room: load an IR");
        builtIn.setEnabled(Opus17Processor::hasBuiltInIR()); addAndMakeVisible(builtIn);
        builtIn.onClick = [this] { proc.loadBuiltInImpulseResponse(); update(); };
        for (auto* s : { &roomMix, &temp }) { styleRotary(*s); addAndMakeVisible(*s); }
        roomA = std::make_unique<SA>(p.apvts, "room", roomMix);
        tempA = std::make_unique<SA>(p.apvts, "temp", temp);
        for (auto* l : { &lRoom, &lTemp }) { styleLabel(*l, 13.f, ui::muted); l->setJustificationType(Justification::centred); addAndMakeVisible(*l); }
        lRoom.setText("Room (wet / dry)", dontSendNotification);
        lTemp.setText("Air temperature (C)", dontSendNotification);
        styleLabel(note, 13.f, ui::muted); addAndMakeVisible(note);
        note.setText("Load lyd3_000_ortf_48k.wav (St Andrew's, Lyddington, OpenAIR) or any stereo IR; the file path is remembered. "
                     "The pipes were tuned at 13 C, the documented temperature of Lyddington church. Warmer air raises the pitch "
                     "(speed of sound), as in a real organ: about +3 cents per degree.", dontSendNotification);
        update();
    }
    void update() { irLabel.setText("Impulse response: " + proc.irName, dontSendNotification); }
    void paint(Graphics& g) override { g.fillAll(ui::bg); }
    void resized() override {
        auto r = getLocalBounds().reduced(20);
        head.setBounds(r.removeFromTop(30)); irLabel.setBounds(r.removeFromTop(26));
        auto b = r.removeFromTop(34); load.setBounds(b.removeFromLeft(220)); b.removeFromLeft(10); builtIn.setBounds(b.removeFromLeft(220));
        r.removeFromTop(14);
        auto k = r.removeFromTop(200); auto k1 = k.removeFromLeft(200), k2 = k.removeFromLeft(200);
        lRoom.setBounds(k1.removeFromTop(20)); roomMix.setBounds(k1.reduced(10));
        lTemp.setBounds(k2.removeFromTop(20)); temp.setBounds(k2.reduced(10));
        note.setBounds(r.removeFromTop(60));
    }
private:
    Opus17Processor& proc;
    Label head, irLabel, lRoom, lTemp, note; TextButton load, builtIn; Slider roomMix, temp;
    std::unique_ptr<SA> roomA, tempA; std::unique_ptr<FileChooser> chooser;
};

// ------------------------------------------------------------------ Editor
Opus17Editor::Opus17Editor(Opus17Processor& p)
    : AudioProcessorEditor(&p), proc(p), keyboard(p.keyboardState, MidiKeyboardComponent::horizontalKeyboard)
{
    console = std::make_unique<ConsolePage>(p);
    windPage = std::make_unique<WindPage>(p);
    workshop = std::make_unique<WorkshopPage>(p);
    room = std::make_unique<RoomPage>(p);
    tabs.addTab("Console", ui::panel, console.get(), false);
    tabs.addTab("Wind", ui::panel, windPage.get(), false);
    tabs.addTab("Workshop", ui::panel, workshop.get(), false);
    tabs.addTab("Room", ui::panel, room.get(), false);
    tabs.setColour(TabbedComponent::backgroundColourId, ui::bg);
    tabs.setTabBarDepth(34);
    addAndMakeVisible(tabs);
    keyboard.setAvailableRange(o17::kLowestMidi, o17::kLowestMidi + o17::kNotes - 1);
    keyboard.setLowestVisibleKey(o17::kLowestMidi);
    keyboard.setKeyWidth(18.f);
    addAndMakeVisible(keyboard);
    styleLabel(status, 12.f, ui::muted); addAndMakeVisible(status);
    setSize(1120, 720);
    setResizable(true, true);
    setResizeLimits(900, 600, 2000, 1400);
    startTimerHz(25);
}
Opus17Editor::~Opus17Editor() { stopTimer(); }
void Opus17Editor::paint(Graphics& g) { g.fillAll(ui::bg); }
void Opus17Editor::resized() {
    auto r = getLocalBounds();
    status.setBounds(r.removeFromBottom(20).reduced(8, 0));
    auto kb = r.removeFromBottom(110);
    keyboard.setKeyWidth(jmax(10.f, kb.getWidth() / 36.5f));
    keyboard.setBounds(kb.reduced(8, 4));
    tabs.setBounds(r);
}
void Opus17Editor::timerCallback() {
    console->update();
    windPage->repaint();
    status.setText("Opus 17 v0.1  |  physical model, no samples  |  IR: " + proc.irName, dontSendNotification);
}
