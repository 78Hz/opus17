// Opus 17 - physically modelled pipe organ
// The interface, drawn with NanoVG on a 1280 x 800 sheet that scales with the window (after 78Hz/pipe):
// the console, the wind, the workshop (every physical part of every pipe), the room and, in the
// standalone program, the audio driver and device.
#include "DistrhoUI.hpp"
#include "DistrhoStandaloneUtils.hpp"
#include "Params.hpp"
#include "Wav.hpp"
#include "FontPlex.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <functional>
#include <string>
#include <vector>

START_NAMESPACE_DISTRHO

using namespace o17;

static constexpr float kW = 1280.f, kH = 800.f;

enum Screen { kScrConsole = 0, kScrWind, kScrWorkshop, kScrRoom, kScrAudio, kNumScreens };
static const char* const kScreenNames[kNumScreens] = { "CONSOLE", "WIND", "WORKSHOP", "ROOM", "AUDIO" };

static std::string upper(std::string s)
{
    for (auto& c : s) c = (char)std::toupper((unsigned char)c);
    return s;
}

static std::string fmt(const char* f, double v)
{
    char b[64]; std::snprintf(b, sizeof(b), f, v); return b;
}

static std::vector<std::string> split(const std::string& s, char sep)
{
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) { if (c == sep) { out.push_back(cur); cur.clear(); } else cur += c; }
    out.push_back(cur);
    return out;
}

static std::string baseName(const std::string& path)
{
    const size_t slash = path.find_last_of("/\\");
    return slash == std::string::npos ? path : path.substr(slash + 1);
}

// The physical parts that can be changed per pipe, as shown (value in SI units x toUI)
struct PartUi { int field; const char* label; const char* unit; double toUI, min, max, step; const char* source; };
static const PartUi kPartUi[kNumPartFields] = {
    { fCutup, "CUT-UP", "% OF MOUTH WIDTH", 100.0, 20, 45, 0.1, "Voiced. Toepfer: 1/4 at first, up to 1/3 (§986, §995, §1005)" },
    { fFlueH, "FLUE HEIGHT", "MM", 1000.0, 0.05, 3.0, 0.005, "Voiced (Toepfer gives no figure, §903)" },
    { fToeD, "TOE HOLE", "MM DIAMETER", 1000.0, 0.5, 30.0, 0.05, "Voiced (Toepfer: rule only, §636-637)" },
    { fL, "STOPPER POSITION", "MM SOUNDING LENGTH", 1000.0, 20.0, 1400.0, 0.1, "Tuned: equal temperament, a' = 440 Hz at 13 C" },
    { fY0, "UPPER LIP OFFSET", "MM FROM JET CENTRE", 1000.0, -2.0, 2.0, 0.01, "Voiced (0 = centred)" },
};
static const PartUi kCalUi[kNumCalFields] = {
    { cGrowth, "JET GROWTH", "x BICKLEY THEORY", 1.0, 0.05, 2.0, 0.01, "Calibrated (theory alone overblows). Voiced at 0.35" },
    { cPhase, "JET WAVE SPEED", "x CENTRE VELOCITY", 1.0, 0.15, 0.7, 0.005, "Sutton & Elliott 1990, organ-pipe jet: 0.33" },
    { cWallX, "WALL LOSS", "x SMOOTH-WALL THEORY", 1.0, 1.0, 2.0, 0.01, "Rucz et al. 2025, wooden pipes: 1.28-1.50" },
    { cNoise, "AIR NOISE", "x RHO V^2", 1.0, 0.0, 0.1, 0.001, "Calibrated by ear (Verge: dipole, ~V^2)" },
};

class Opus17UI : public UI
{
public:
    Opus17UI()
        : UI(DISTRHO_UI_DEFAULT_WIDTH, DISTRHO_UI_DEFAULT_HEIGHT)
    {
        for (int i = 0; i < kNumParams; ++i) pv[i] = paramInfo(i).def;
        table.setDefaults();
        font = createFontFromMemory("plex", o17_res::kFontPlex, (uint)o17_res::kFontPlexSize, false);
        fontBold = createFontFromMemory("plexbold", o17_res::kFontPlexBold, (uint)o17_res::kFontPlexBoldSize, false);
        const double sf = getScaleFactor();
        if (sf != 1.0) setSize((uint)(kW * sf), (uint)(kH * sf));
        setGeometryConstraints((uint)(kW * 0.5 * sf), (uint)(kH * 0.5 * sf), true, false);
        standalone = isUsingNativeAudio();
        // the standalone program on the system's audio: DPF opens MIDI inputs only when asked, so open them all
        if (standalone && supportsMIDI() && !isMIDIEnabled()) requestMIDI();
        for (float& v : chestHist) v = 0.f;
    }

protected:
    // ------------------------------------------------------------ host -> UI
    void parameterChanged(uint32_t index, float value) override
    {
        if (index >= (uint32_t)kNumParams) return;
        pv[index] = value;
        if (index < (uint32_t)kOutFirst) repaint();
    }

    void stateChanged(const char* key, const char* value) override
    {
        const char* v = value ? value : "";
        for (int i = 0; i < kNumStates; ++i)
        {
            if (std::strcmp(key, kStateKeys[i]) != 0) continue;
            st[i] = v;
            if (i == kStatePipes) parsePipes(v, table);
            if (i == kStateCalibration) parseCal(v, table);
        }
        repaint();
    }

    void uiIdle() override
    {
        // the meters come in as output parameters; redraw about 30 times a second
        const auto now = std::chrono::steady_clock::now();
        if (now - lastFrame < std::chrono::milliseconds(33)) return;
        lastFrame = now;
        chestHist[histPos] = pv[kOutChest];
        histPos = (histPos + 1) % kHist;
        repaint();
    }

    void onNanoDisplay() override
    {
        hits.clear();
        const float s = getWidth() / kW;
        scale(s, s);
        fontFaceId(font);

        fill(0, 0, kW, kH, frameCol);
        fill(8, 8, kW - 16, kH - 16, paper);
        beginPath(); rect(8.5f, 8.5f, kW - 17.f, kH - 17.f); strokeColor(ink); strokeWidth(1.f); stroke();

        drawHeader();
        switch (screen)
        {
        case kScrConsole: drawConsole(); break;
        case kScrWind: drawWind(); break;
        case kScrWorkshop: drawWorkshop(); break;
        case kScrRoom: drawRoom(); break;
        case kScrAudio: drawAudio(); break;
        default: break;
        }
        drawKeyboard();
        if (!toast.empty())
        {
            const float w = 640;
            beginPath(); roundedRect(kW / 2 - w / 2, kKeysTop - 50, w, 34, 3); fillColor(accent); NanoVG::fill();
            text(kW / 2, kKeysTop - 33, toast, 17, paper, ALIGN_CENTER | ALIGN_MIDDLE);
        }
    }

    // ----------------------------------------------------------------- input
    bool onMouse(const MouseEvent& ev) override
    {
        const float s = getWidth() / kW;
        const float x = (float)ev.pos.getX() / s, y = (float)ev.pos.getY() / s;
        if (!ev.press)
        {
            if (dragHit >= 0 && dragHit < (int)hits.size()) { const Hit& h = hits[(size_t)dragHit]; if (h.param >= 0) editParameter((uint32_t)h.param, false); }
            dragHit = -1;
            if (heldKey >= 0) { sendNote(0, (uint8_t)(heldKey + kLowestMidi), 0); heldKey = -1; repaint(); }
            return false;
        }
        if (ev.button != 1) return false;
        toast.clear();
        if (y >= kKeysTop && y <= kKeysTop + kKeysH)
        {
            const int k = keyAt(x, y);
            if (k >= 0) { pressKey(k); return true; }
        }
        for (int i = (int)hits.size() - 1; i >= 0; --i)
        {
            const Hit& h = hits[(size_t)i];
            if (x < h.x || y < h.y || x > h.x + h.w || y > h.y + h.h) continue;
            if (h.param >= 0)
            {
                dragHit = i; dragStartY = y; dragStartV = pv[h.param];
                editParameter((uint32_t)h.param, true);
            }
            if (h.dragX) { dragHit = i; h.dragX(x); }
            if (h.click) h.click();
            repaint();
            return true;
        }
        return false;
    }

    bool onMotion(const MotionEvent& ev) override
    {
        const float s = getWidth() / kW;
        const float x = (float)ev.pos.getX() / s, y = (float)ev.pos.getY() / s;
        if (heldKey >= 0)
        {
            const int k = keyAt(x, y);
            if (k >= 0 && k != heldKey) { sendNote(0, (uint8_t)(heldKey + kLowestMidi), 0); pressKey(k); }
            return true;
        }
        if (dragHit < 0 || dragHit >= (int)hits.size()) return false;
        const Hit& h = hits[(size_t)dragHit];
        if (h.dragX) { h.dragX(x); repaint(); return true; }
        if (h.param < 0) return false;
        const ParamInfo& pi = paramInfo(h.param);
        float v = dragStartV + (dragStartY - y) / 200.f * (pi.max - pi.min);
        setParam(h.param, std::max(pi.min, std::min(pi.max, v)));
        repaint();
        return true;
    }

    bool onScroll(const ScrollEvent& ev) override
    {
        const float s = getWidth() / kW;
        const float x = (float)ev.pos.getX() / s, y = (float)ev.pos.getY() / s;
        const int dir = ev.delta.getY() > 0 ? 1 : -1;
        for (int i = (int)hits.size() - 1; i >= 0; --i)
        {
            const Hit& h = hits[(size_t)i];
            if (x < h.x || y < h.y || x > h.x + h.w || y > h.y + h.h) continue;
            if (h.scroll) { h.scroll(dir); repaint(); return true; }
            if (h.param < 0) continue;
            const ParamInfo& pi = paramInfo(h.param);
            const float step = (pi.max - pi.min) / 100.f;
            editParameter((uint32_t)h.param, true);
            setParam(h.param, std::max(pi.min, std::min(pi.max, pv[h.param] + dir * step)));
            editParameter((uint32_t)h.param, false);
            repaint();
            return true;
        }
        return false;
    }

    void uiFileBrowserSelected(const char* filename) override
    {
        if (!filename) return;
        const std::string path = filename;
        WavData wav; std::string err;
        if (!readWavFile(path, wav, err, 48000 * 30)) { toast = "IMPULSE RESPONSE: " + err; repaint(); return; }
        if (wav.channels != 1 && wav.channels != 2) { toast = fmt("THE FILE HAS %.0f CHANNELS: USE A MONO OR STEREO WAV", wav.channels); repaint(); return; }
        setStateValue(kStateIr, path);
        toast = "ROOM: " + upper(baseName(path));
        repaint();
    }

private:
    // ===================================================== small draw helpers (after 78Hz/pipe)
    struct Hit
    {
        float x, y, w, h;
        std::function<void()> click;
        int param = -1;
        std::function<void(float)> dragX;    // horizontal slider: called with the pointer's x
        std::function<void(int)> scroll;     // wheel: +1 / -1
    };
    std::vector<Hit> hits;

    void addHit(float x, float y, float w, float h, std::function<void()> f) { hits.push_back({ x, y, w, h, std::move(f), -1, nullptr, nullptr }); }
    void addDrag(float x, float y, float w, float h, int param) { hits.push_back({ x, y, w, h, nullptr, param, nullptr, nullptr }); }

    void fill(float x, float y, float w, float h, Color c) { beginPath(); rect(x, y, w, h); fillColor(c); NanoVG::fill(); }
    void frame(float x, float y, float w, float h)
    {
        beginPath(); roundedRect(x + 0.5f, y + 0.5f, w - 1.f, h - 1.f, 3.f); strokeColor(hair); strokeWidth(1.f); stroke();
    }
    void text(float x, float y, const std::string& s, float size = 16.f, Color c = Color(0, 0, 0, 0.f), int align = ALIGN_LEFT | ALIGN_MIDDLE)
    {
        if (s.empty()) return;
        if (c.alpha == 0.f) c = ink;
        fontSize(size); fillColor(c); textAlign(align); NanoVG::text(x, y, s.c_str(), nullptr);
    }
    // a label: small capitals, letter-spaced, in the second ink unless told
    void cap(float x, float y, const std::string& s, Color c = Color(0, 0, 0, 0.f), int align = ALIGN_LEFT | ALIGN_MIDDLE, float size = 11.f)
    {
        if (c.alpha == 0.f) c = ink2;
        textLetterSpacing(0.9f); text(x, y, upper(s), size, c, align); textLetterSpacing(0.f);
    }
    void textB(float x, float y, const std::string& s, float size, Color c, int align = ALIGN_LEFT | ALIGN_MIDDLE)
    {
        fontFaceId(fontBold); text(x, y, s, size, c, align); fontFaceId(font);
    }
    void titleBar(float x, float y, float w, const std::string& left, const std::string& right = "")
    {
        textLetterSpacing(0.8f); textB(x + 1, y + 13, left, 16, ink); textLetterSpacing(0.f);
        if (!right.empty()) cap(x + w - 1, y + 13, right, ink2, ALIGN_RIGHT | ALIGN_MIDDLE);
        hline(x, y + 26, w, true);
    }
    void button(float x, float y, float w, float h, const std::string& label, bool on, std::function<void()> f, bool enabled = true)
    {
        beginPath(); roundedRect(x + 0.5f, y + 0.5f, w - 1.f, h - 1.f, 3.f);
        if (on) { fillColor(accent); NanoVG::fill(); }
        strokeColor(on ? accent : hair); strokeWidth(1.f); stroke();
        textLetterSpacing(0.6f);
        text(x + w / 2, y + h / 2 + 1, label, 14.5f, on ? paper : (enabled ? ink : ghost), ALIGN_CENTER | ALIGN_MIDDLE);
        textLetterSpacing(0.f);
        if (f && enabled) addHit(x, y, w, h, std::move(f));
    }
    // a gauge: a hairline track ticked at its ends, the value as an accent line ending in a dot
    void gauge(float x, float y, float w, float frac, Color c = Color(0, 0, 0, 0.f))
    {
        if (c.alpha == 0.f) c = accent;
        const float f = std::max(0.f, std::min(1.f, frac));
        beginPath(); moveTo(x, y); lineTo(x + w, y); strokeColor(hair); strokeWidth(1.f); stroke();
        beginPath(); moveTo(x, y - 3); lineTo(x, y + 3); moveTo(x + w, y - 3); lineTo(x + w, y + 3); strokeColor(ink2); strokeWidth(0.75f); stroke();
        if (f > 0.f)
        {
            beginPath(); moveTo(x, y); lineTo(x + w * f, y); strokeColor(c); strokeWidth(1.75f); stroke();
            beginPath(); circle(x + w * f, y, 2.75f); fillColor(c); NanoVG::fill();
        }
    }
    // a knob: a ticked scale, the value as an accent arc, a fine dial and pointer; drag up/down or scroll
    void knob(float cx, float cy, int param, const std::string& label, const std::string& value)
    {
        const ParamInfo& pi = paramInfo(param);
        const float frac = std::max(0.f, std::min(1.f, (pv[param] - pi.min) / (pi.max - pi.min)));
        const float a0 = 0.75f * (float)M_PI, span = 1.5f * (float)M_PI, av = a0 + span * frac;
        beginPath();
        for (int i = 0; i <= 10; ++i)
        {
            const float a = a0 + span * i / 10.f, r1 = 33.f, r2 = i % 5 == 0 ? 39.f : 36.f;
            moveTo(cx + std::cos(a) * r1, cy + std::sin(a) * r1); lineTo(cx + std::cos(a) * r2, cy + std::sin(a) * r2);
        }
        strokeColor(ink2); strokeWidth(0.75f); stroke();
        beginPath(); arc(cx, cy, 30, a0, a0 + span, NanoVG::CW); strokeColor(hair); strokeWidth(1.f); stroke();
        if (frac > 0.001f) { beginPath(); arc(cx, cy, 30, a0, av, NanoVG::CW); strokeColor(accent); strokeWidth(1.75f); lineCap(ROUND); stroke(); lineCap(BUTT); }
        beginPath(); circle(cx, cy, 20); strokeColor(ink); strokeWidth(1.f); stroke();
        beginPath(); moveTo(cx + std::cos(av) * 7, cy + std::sin(av) * 7); lineTo(cx + std::cos(av) * 18, cy + std::sin(av) * 18); strokeWidth(1.25f); lineCap(ROUND); stroke(); lineCap(BUTT);
        cap(cx, cy + 54, label, ink2, ALIGN_CENTER | ALIGN_MIDDLE, 11.5f);
        text(cx, cy + 74, value, 17, accent, ALIGN_CENTER | ALIGN_MIDDLE);
        addDrag(cx - 40, cy - 40, 80, 80 + 46, param);
    }
    void hline(float x, float y, float w, bool light = false)
    {
        beginPath(); moveTo(x, y + 0.5f); lineTo(x + w, y + 0.5f);
        strokeColor(light ? hair : ink); strokeWidth(1.f); stroke();
    }

    // a horizontal slider for a value in [mn, mx]: click or drag sets it, the wheel steps it
    void slider(float x, float y, float w, double value, double mn, double mx, double step, std::function<void(double)> set)
    {
        const float frac = (float)std::max(0.0, std::min(1.0, (value - mn) / (mx - mn)));
        gauge(x, y, w, frac);
        Hit h { x - 6, y - 12, w + 12, 24, nullptr, -1, nullptr, nullptr };
        h.dragX = [=](float px) {
            double v = mn + (double)std::max(0.f, std::min(1.f, (px - x) / w)) * (mx - mn);
            v = std::round(v / step) * step;
            set(std::max(mn, std::min(mx, v)));
        };
        h.scroll = [=](int dir) { set(std::max(mn, std::min(mx, std::round((value + dir * step) / step) * step))); };
        hits.push_back(std::move(h));
    }

    // ======================================================= parameter helpers
    void setParam(int id, float v)
    {
        if (id < 0 || id >= kOutFirst) return;
        if (pv[id] == v) return;
        pv[id] = v;
        setParameterValue((uint32_t)id, v);
    }
    void toggle(int id) { editParameter((uint32_t)id, true); setParam(id, pv[id] >= 0.5f ? 0.f : 1.f); editParameter((uint32_t)id, false); }
    bool on(int id) const { return pv[id] >= 0.5f; }
    void setStateValue(int s, const std::string& v)
    {
        st[s] = v;
        setState(kStateKeys[s], v.c_str());
    }
    bool keySounding(int k) const
    {
        const uint32_t bits = (uint32_t)pv[kOutKeys0 + k / 21];
        return (bits >> (k % 21)) & 1u;
    }

    // ============================================================== header
    void drawHeader()
    {
        textLetterSpacing(1.f); textB(26, 37, "OPUS 17", 34, ink); textLetterSpacing(0.f);
        cap(186, 29, "ONE MANUAL, C-C'''' (61 KEYS)");
        cap(186, 46, "GEDACKT 8' · PHYSICAL MODEL, NO SAMPLES");
        float x = kW - 22;
        for (int i = kNumScreens - 1; i >= 0; --i)
        {
            if (i == kScrAudio && !standalone) continue;
            fontSize(14.5f);
            Rectangle<float> b; textBounds(0, 0, kScreenNames[i], nullptr, b);
            const float w = b.getWidth() + 34;
            x -= w;
            button(x, 18, w, 32, kScreenNames[i], screen == i, [this, i] { screen = i; if (i == kScrAudio) scanDevices(); });
            x -= 8;
        }
        hline(9, 66, kW - 18);
    }

    // ============================================================= keyboard
    static constexpr float kKeysTop = 622.f, kKeysH = 132.f, kKeysX = 26.f, kKeysW = kW - 52.f;
    static bool isBlack(int k) { const int pc = (k + kLowestMidi) % 12; return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10; }
    static int whiteIndex(int k) { int w = 0; for (int i = 0; i < k; ++i) if (!isBlack(i)) ++w; return w; }
    static float whiteW() { return kKeysW / 36.f; }
    void keyRect(int k, float& x, float& y, float& w, float& h) const
    {
        const float ww = whiteW();
        if (!isBlack(k)) { x = kKeysX + whiteIndex(k) * ww; y = kKeysTop; w = ww; h = kKeysH; }
        else { w = ww * 0.58f; x = kKeysX + whiteIndex(k) * ww - w / 2; y = kKeysTop; h = kKeysH * 0.62f; }
    }
    int keyAt(float px, float py) const
    {
        float x, y, w, h;
        for (int k = 0; k < kNotes; ++k) { if (!isBlack(k)) continue; keyRect(k, x, y, w, h); if (px >= x && px <= x + w && py >= y && py <= y + h) return k; }
        for (int k = 0; k < kNotes; ++k) { if (isBlack(k)) continue; keyRect(k, x, y, w, h); if (px >= x && px <= x + w && py >= y && py <= y + h) return k; }
        return -1;
    }
    void pressKey(int k)
    {
        heldKey = k;
        sendNote(0, (uint8_t)(k + kLowestMidi), 100);
        if (screen == kScrWorkshop) selKey = k;
        repaint();
    }
    void drawKeyboard()
    {
        cap(kKeysX, kKeysTop - 14, "KEYBOARD · A KEY LIGHTS WHILE ITS PIPE HAS WIND", ink2);
        float x, y, w, h;
        for (int pass = 0; pass < 2; ++pass)
            for (int k = 0; k < kNotes; ++k)
            {
                if (isBlack(k) != (pass == 1)) continue;
                keyRect(k, x, y, w, h);
                const bool lit = keySounding(k) || k == heldKey;
                beginPath(); rect(x + 0.5f, y + 0.5f, w - 1.f, h - 1.f);
                fillColor(pass == 1 ? (lit ? accent : ink) : (lit ? withAlpha(accent, 0.25f) : paper)); NanoVG::fill();
                strokeColor(pass == 1 ? ink : ink2); strokeWidth(0.75f); stroke();
                if (screen == kScrWorkshop && k == selKey)
                {
                    beginPath(); circle(x + w / 2, y + h - 10, 3.5f); fillColor(pass == 1 ? paper : accent); NanoVG::fill();
                }
                if (pass == 0 && (k + kLowestMidi) % 12 == 0) cap(x + w / 2, y + h - 22, noteName(k), ink2, ALIGN_CENTER | ALIGN_MIDDLE, 9.5f);
            }
        const std::string status = fmt("PALLET BOX %.0f PA", pv[kOutChest]) + fmt(" · PIPES SPEAKING %.0f", pv[kOutActive])
                                   + fmt(" · ENGINE LOAD %.0f %%", 100.0 * pv[kOutLoad])
                                   + (st[kStateIr].empty() ? std::string(" · ROOM: NONE (DRY)") : " · ROOM: " + upper(baseName(st[kStateIr])));
        cap(kKeysX, kH - 26, status, pv[kOutLoad] > 0.9f ? accent : ink2);
        cap(kW - 26, kH - 26, "V0.2 · 78HZ", ink2, ALIGN_RIGHT | ALIGN_MIDDLE);
    }

    // ============================================================= console
    void drawConsole()
    {
        // the draw stop
        const float cx = 190, cy = 300;
        titleBar(60, 92, 260, "STOP");
        const bool drawn = on(kParamStop);
        beginPath(); circle(cx, cy, 86); strokeColor(hair); strokeWidth(1.f); stroke();
        beginPath(); circle(cx, cy, drawn ? 78 : 70); fillColor(drawn ? paper : withAlpha(ghost, 0.5f)); NanoVG::fill();
        strokeColor(drawn ? accent : ink2); strokeWidth(drawn ? 2.5f : 1.f); stroke();
        textB(cx, cy - 10, "GEDACKT", 24, drawn ? ink : ink2, ALIGN_CENTER | ALIGN_MIDDLE);
        textB(cx, cy + 20, "8'", 26, drawn ? accent : ink2, ALIGN_CENTER | ALIGN_MIDDLE);
        cap(cx, cy + 112, drawn ? "DRAWN · CLICK TO PUSH IN" : "IN · CLICK TO DRAW", ink2, ALIGN_CENTER | ALIGN_MIDDLE);
        addHit(cx - 86, cy - 86, 172, 172, [this] { toggle(kParamStop); });
        button(110, 450, 160, 38, on(kParamBlower) ? "BLOWER ON" : "BLOWER OFF", on(kParamBlower), [this] { toggle(kParamBlower); });

        // the controls
        titleBar(400, 92, 820, "CONTROLS", "DRAG UP / DOWN OR SCROLL");
        knob(480, 200, kParamVolume, "VOLUME", fmt("%+.1f DB", pv[kParamVolume]));
        knob(680, 200, kParamRoom, "ROOM", st[kStateIr].empty() ? std::string("NO ROOM") : fmt("%.0f %% WET", 100.0 * pv[kParamRoom]));
        knob(880, 200, kParamWind, "WIND PRESSURE", fmt("%.0f PA", pv[kParamWind]));
        knob(1080, 200, kParamTemp, "AIR TEMPERATURE", fmt("%.1f °C", pv[kParamTemp]));

        // what the wind is doing
        titleBar(400, 360, 820, "WIND", "SEE THE WIND PAGE FOR EVERY PART");
        const float gx = 560, gw = 520;
        auto row = [&](float y, const char* name, float frac, const std::string& v) {
            cap(410, y, name, ink);
            gauge(gx, y, gw, frac);
            text(1210, y, v, 16, ink, ALIGN_RIGHT | ALIGN_MIDDLE);
        };
        row(412, "BLOWER", pv[kOutBlower], fmt("%.0f %%", 100.0 * pv[kOutBlower]));
        row(448, "RESERVOIR", pv[kOutReservoir] / 1000.f, fmt("%.0f PA", pv[kOutReservoir]));
        row(484, "PALLET BOX", pv[kOutChest] / 1000.f, fmt("%.0f PA", pv[kOutChest]));
        row(520, "ENGINE LOAD", pv[kOutLoad], fmt("%.0f %% OF ONE CORE", 100.0 * pv[kOutLoad]));
        text(410, 566, "Play from a MIDI keyboard or click the keys below. The stop speaks only with the blower on and wind in the reservoir.", 14, ink2);
    }

    // ================================================================ wind
    void drawWind()
    {
        titleBar(60, 92, 1160, "WIND, LIVE: FROM BLOWER TO PIPE FOOT");
        const float gx = 300, gw = 760;
        auto row = [&](float y, const char* name, const char* what, float frac, const std::string& v) {
            cap(70, y, name, ink); cap(190, y, what, ink2);
            gauge(gx, y, gw, frac);
            text(1210, y, v, 16, ink, ALIGN_RIGHT | ALIGN_MIDDLE);
        };
        row(140, "BLOWER", "SPIN", pv[kOutBlower], fmt("%.0f %%", 100.0 * pv[kOutBlower]));
        row(174, "RESERVOIR", "PRESSURE", pv[kOutReservoir] / 1000.f, fmt("%.0f PA", pv[kOutReservoir]));
        row(208, "TOP BOARD", "RISE", pv[kOutRise] / 0.15f, fmt("%.0f MM", 1000.0 * pv[kOutRise]));
        row(242, "PALLET BOX", "PRESSURE", pv[kOutChest] / 1000.f, fmt("%.0f PA", pv[kOutChest]));

        // pallet box pressure, last 4 s
        titleBar(60, 270, 1160, "PALLET BOX PRESSURE, LAST 4 S", fmt("WEIGHTS SET %.0f PA", pv[kParamWind]));
        const float px = 70, py = 306, pw = 1140, ph = 110;
        frame(px, py, pw, ph);
        float top = std::max(100.f, pv[kParamWind] * 1.25f);
        beginPath();
        for (int i = 0; i < kHist; ++i)
        {
            const float v = chestHist[(histPos + i) % kHist];
            const float xx = px + pw * i / (kHist - 1), yy = py + ph - ph * std::max(0.f, std::min(1.f, v / top));
            if (i == 0) moveTo(xx, yy); else lineTo(xx, yy);
        }
        strokeColor(accent); strokeWidth(1.5f); stroke();
        const float ys = py + ph - ph * pv[kParamWind] / top;
        beginPath(); moveTo(px, ys); lineTo(px + pw, ys); strokeColor(hair); strokeWidth(1.f); stroke();

        titleBar(60, 430, 1160, "PIPES WITH WIND", "GROOVE · FOOT · JET");
        int shown = 0;
        for (int s = 0; s < kSlots; ++s)
        {
            const int key = (int)pv[kOutSlot0 + s * 4];
            if (key < 0 || key >= kNotes) continue;
            const float y = 472 + shown * 22.f;
            ++shown;
            text(70, y, noteName(key), 15, ink);
            const float pg = pv[kOutSlot0 + s * 4 + 1], pf = pv[kOutSlot0 + s * 4 + 2], uj = pv[kOutSlot0 + s * 4 + 3];
            cap(150, y, "GROOVE"); gauge(220, y, 200, pg / 1000.f); text(480, y, fmt("%.0f PA", pg), 14, ink, ALIGN_RIGHT | ALIGN_MIDDLE);
            cap(530, y, "FOOT"); gauge(590, y, 200, pf / 1000.f); text(850, y, fmt("%.0f PA", pf), 14, ink, ALIGN_RIGHT | ALIGN_MIDDLE);
            cap(900, y, "JET"); gauge(950, y, 180, uj / 40.f); text(1210, y, fmt("%.1f M/S", uj), 14, ink, ALIGN_RIGHT | ALIGN_MIDDLE);
        }
        if (shown == 0) text(70, 472, "Hold a key to see its groove, foot and jet.", 15, ink2);
    }

    // ============================================================ workshop
    void setPart(int field, double v)
    {
        table.part[selKey][field] = v;
        setStateValue(kStatePipes, serializePipes(table));
    }
    void setCal(int field, double v)
    {
        table.cal[field] = v;
        setStateValue(kStateCalibration, serializeCal(table));
    }
    void drawWorkshop()
    {
        const int n = selKey;
        titleBar(60, 82, 1160, "WORKSHOP: THE PHYSICAL PARTS OF EACH PIPE", "CLICK A KEY TO CHOOSE ITS PIPE");
        button(60, 118, 34, 30, "<", false, [this] { selKey = std::max(0, selKey - 1); });
        frame(98, 118, 90, 30);
        textB(143, 134, noteName(n), 17, ink, ALIGN_CENTER | ALIGN_MIDDLE);
        button(192, 118, 34, 30, ">", false, [this] { selKey = std::min(kNotes - 1, selKey + 1); });
        text(246, 133, "Target " + fmt("%.2f Hz", targetFreq(n)) + " (equal temperament, a' = 440 Hz at 13 °C).  Bore "
                           + fmt("%.1f mm", defaultParts(n).width * 1000) + " square (Toepfer scale, extrapolated above c°).", 14, ink2);

        float y = 174;
        for (const PartUi& p : kPartUi)
        {
            const double v = table.part[n][p.field] * p.toUI, d = partDefault(n, p.field) * p.toUI;
            const bool changed = std::fabs(v - d) > 1e-9;
            cap(60, y - 7, std::string(p.label) + "  (" + p.unit + ")", ink, ALIGN_LEFT | ALIGN_MIDDLE, 11.5f);
            text(60, y + 10, std::string(p.source) + (changed ? fmt("   (changed; voiced %.3f)", d) : ""), 12.5f, changed ? accent : ink2);
            const double toUI = p.toUI; const int field = p.field;
            slider(560, y, 540, v, p.min, p.max, p.step, [this, toUI, field](double uv) { setPart(field, uv / toUI); });
            text(1210, y, fmt(p.step < 0.01 ? "%.3f" : "%.2f", v), 16, ink, ALIGN_RIGHT | ALIGN_MIDDLE);
            y += 40;
        }
        titleBar(60, y - 16, 1160, "STOP CALIBRATION (THE WHOLE RANK)");
        y += 26;
        for (const PartUi& p : kCalUi)
        {
            const double v = table.cal[p.field], d = calDefault(p.field);
            const bool changed = std::fabs(v - d) > 1e-9;
            cap(60, y - 7, std::string(p.label) + "  (" + p.unit + ")", ink, ALIGN_LEFT | ALIGN_MIDDLE, 11.5f);
            text(60, y + 10, std::string(p.source) + (changed ? fmt("   (changed; was %.3f)", d) : ""), 12.5f, changed ? accent : ink2);
            const int field = p.field;
            slider(560, y, 540, v, p.min, p.max, p.step, [this, field](double uv) { setCal(field, uv); });
            text(1210, y, fmt("%.3f", v), 16, ink, ALIGN_RIGHT | ALIGN_MIDDLE);
            y += 38;
        }
        button(60, 550, 250, 30, "RESTORE THIS PIPE'S VOICING", false, [this] {
            for (int f = 0; f < kNumPartFields; ++f) table.part[selKey][f] = partDefault(selKey, f);
            setStateValue(kStatePipes, serializePipes(table));
        });
        button(320, 550, 300, 30, "RESTORE ALL PIPES AND CALIBRATION", false, [this] {
            table.setDefaults();
            setStateValue(kStatePipes, "");
            setStateValue(kStateCalibration, "");
        });
    }

    // ================================================================ room
    void drawRoom()
    {
        titleBar(60, 92, 1160, "ROOM AND AIR");
        cap(70, 140, "IMPULSE RESPONSE", ink2);
        text(260, 140, st[kStateIr].empty() ? std::string("None: the organ is heard dry") : baseName(st[kStateIr]), 17, ink);
        if (!st[kStateIr].empty()) text(260, 162, st[kStateIr], 12.5f, ink2);
        button(70, 190, 260, 34, "LOAD IMPULSE RESPONSE...", false, [this] {
            FileBrowserOptions o;
            o.title = "Choose an impulse response (WAV)";
            openFileBrowser(o);
        });
        button(340, 190, 200, 34, "NO ROOM (DRY)", st[kStateIr].empty(), [this] { setStateValue(kStateIr, ""); });
        knob(160, 330, kParamRoom, "ROOM (WET / DRY)", fmt("%.0f %% WET", 100.0 * pv[kParamRoom]));
        knob(360, 330, kParamTemp, "AIR TEMPERATURE", fmt("%.1f °C", pv[kParamTemp]));
        const char* lines[] = {
            "Load lyd3_000_ortf_48k.wav (St Andrew's Church, Lyddington, from the OpenAIR library) or any mono or stereo WAV.",
            "The path is kept with the project or preset; the file itself is not copied.",
            "The organ's two channels are summed into the one source position the response was measured from.",
            "The pipes were tuned at 13 °C, the temperature documented for the Lyddington measurement.",
            "Warmer air raises the pitch through the speed of sound, as in a real organ: about +3 cents per degree.",
        };
        float y = 470;
        for (const char* l : lines) { text(70, y, l, 14, ink2); y += 22; }
    }

    // =============================================================== audio
    struct Device { std::string api, name; std::vector<int> rates; bool isDefault = false; };
    std::vector<Device> devices;
    std::vector<std::string> apis;
    std::string selApi, selDevice;
    int selRate = 48000, selBuffer = 256;

    void scanDevices()
    {
        devices.clear(); apis.clear();
        for (const std::string& line : split(getAudioDeviceList(), '\n'))
        {
            const auto f = split(line, '\t');
            if (f.size() < 4 || f[0].empty()) continue;
            Device d; d.api = f[0]; d.name = f[1]; d.isDefault = f[3] == "d";
            for (const std::string& r : split(f[2], ',')) if (!r.empty()) d.rates.push_back(std::atoi(r.c_str()));
            devices.push_back(d);
            if (std::find(apis.begin(), apis.end(), d.api) == apis.end()) apis.push_back(d.api);
        }
        const auto cur = split(getCurrentAudioDevice(), '\t');
        if (cur.size() >= 4 && !cur[0].empty())
        {
            selApi = cur[0]; selDevice = cur[1];
            selRate = std::atoi(cur[2].c_str()); selBuffer = std::atoi(cur[3].c_str());
        }
        else if (!apis.empty()) selApi = apis[0];
    }
    const Device* findDevice(const std::string& api, const std::string& name) const
    {
        for (const Device& d : devices) if (d.api == api && d.name == name) return &d;
        return nullptr;
    }

    void drawAudio()
    {
        const auto cur = split(getCurrentAudioDevice(), '\t');
        titleBar(60, 82, 1160, "AUDIO OUTPUT (THIS PROGRAM ONLY)", "A PLUGIN USES ITS HOST'S AUDIO");
        if (cur.size() >= 4 && !cur[0].empty())
            text(70, 124, "In use: " + cur[0] + "  ·  " + cur[1] + "  ·  " + cur[2] + " Hz  ·  " + cur[3] + " samples ("
                              + fmt("%.1f ms)", 1000.0 * std::atof(cur[3].c_str()) / std::max(1.0, std::atof(cur[2].c_str()))), 16, ink);
        else
            text(70, 124, "No audio device is open.", 16, accent);
        if (cur.size() >= 5 && !cur[4].empty()) text(70, 146, "Could not open: " + cur[4], 13.5f, accent);

        // drivers
        cap(70, 178, "DRIVER");
        float y = 192;
        for (const std::string& a : apis)
        {
            button(70, y, 200, 32, a, a == selApi, [this, a] { selApi = a; selDevice.clear(); });
            y += 38;
        }
        if (apis.empty()) text(70, 206, "No drivers found.", 14, ink2);

        // devices of the chosen driver
        cap(300, 178, "DEVICE");
        y = 192;
        int shown = 0;
        for (const Device& d : devices)
        {
            if (d.api != selApi) continue;
            if (shown >= 9) { text(300, y + 14, "(more devices not shown)", 13, ink2); break; }
            std::string label = d.name.size() > 52 ? d.name.substr(0, 52) + "..." : d.name;
            if (d.isDefault) label += "  (default)";
            const std::string nm = d.name;
            beginPath(); roundedRect(300.5f, y + 0.5f, 539.f, 31.f, 3.f);
            if (nm == selDevice) { fillColor(accent); NanoVG::fill(); }
            strokeColor(nm == selDevice ? accent : hair); strokeWidth(1.f); stroke();
            text(312, y + 16, label, 14, nm == selDevice ? paper : ink);
            addHit(300, y, 540, 32, [this, nm] { selDevice = nm; });
            y += 36; ++shown;
        }

        // sample rate and buffer
        const Device* dev = findDevice(selApi, selDevice);
        const bool asio = selApi == "ASIO";
        cap(870, 178, "SAMPLE RATE");
        static const int kRates[4] = { 44100, 48000, 88200, 96000 };
        for (int i = 0; i < 4; ++i)
        {
            const int r = kRates[i];
            bool ok = true;
            if (dev && !dev->rates.empty()) ok = std::find(dev->rates.begin(), dev->rates.end(), r) != dev->rates.end();
            button(870 + (i % 2) * 175, 192 + (i / 2) * 38, 168, 32, fmt("%.0f HZ", r), r == selRate, [this, r] { selRate = r; }, ok);
        }
        cap(870, 286, "BUFFER (SAMPLES)");
        static const int kBuf[7] = { 0, 64, 128, 256, 512, 1024, 2048 };
        for (int i = 0; i < 7; ++i)
        {
            const int b = kBuf[i];
            if (b == 0 && !asio) continue;
            const int slot = asio ? i : i - 1;
            button(870 + (slot % 2) * 175, 300 + (slot / 2) * 38, 168, 32, b == 0 ? std::string("DRIVER'S CHOICE") : fmt("%.0f", b),
                   b == selBuffer, [this, b] { selBuffer = b; });
        }

        // MIDI: every input is opened at start; plugged in later, open them again
        cap(70, 470, "MIDI INPUT");
        text(70, 494, !supportsMIDI() ? "Not available" : isMIDIEnabled() ? "Every MIDI input is open" : "No MIDI input found", 15, ink);
        button(70, 514, 200, 32, "OPEN MIDI INPUTS AGAIN", false, [this] {
            const bool ok = requestMIDI();
            toast = ok && isMIDIEnabled() ? "MIDI INPUTS OPEN" : "NO MIDI INPUT FOUND";
        }, supportsMIDI());

        const bool canApply = !selApi.empty() && !selDevice.empty();
        button(870, 470, 343, 36, "USE THIS DEVICE", canApply, [this] {
            const bool ok = requestAudioDevice(selApi.c_str(), selDevice.c_str(), (uint)selRate, (uint)selBuffer);
            toast = ok ? "AUDIO: " + upper(selApi + " · " + selDevice) : "COULD NOT OPEN " + upper(selDevice) + ": THE PREVIOUS DEVICE IS BACK";
            scanDevices();
        }, canApply);
        button(870, 514, 168, 32, "RESCAN", false, [this] { scanDevices(); });
        const bool haveAsio = std::find(apis.begin(), apis.end(), std::string("ASIO")) != apis.end();
        const bool asioOpen = cur.size() >= 1 && cur[0] == "ASIO";
        if (haveAsio)
            button(1045, 514, 168, 32, "ASIO PANEL", false, [this] { if (!showAudioDriverPanel()) toast = "THIS DRIVER HAS NO CONTROL PANEL"; }, asioOpen);

        std::vector<std::string> notes;
        if (haveAsio) notes.push_back("ASIO drivers are listed by name only: a driver is loaded when it is used. Its own panel sets what it offers.");
        notes.push_back("The choice is remembered for the next start. If the device cannot be opened, the previous one is used again.");
        notes.push_back("Outputs 1 and 2 of the device are used.");
        y = 562;
        for (const std::string& l : notes) { text(300, y, l, 12.5f, ink2); y += 17; }
    }

    // ============================================================== state
    FontId font = -1, fontBold = -1;
    float pv[kNumParams];
    std::string st[kNumStates];
    VoicingTable table;
    int screen = kScrConsole;
    int selKey = 24;   // C3, middle of the compass
    int heldKey = -1;
    int dragHit = -1; float dragStartY = 0, dragStartV = 0;
    bool standalone = false;
    std::string toast;
    static constexpr int kHist = 120;
    float chestHist[kHist]; int histPos = 0;
    std::chrono::steady_clock::time_point lastFrame {};

    // the drafting palette of 78Hz/pipe
    Color ink = Color(31, 43, 56), ink2 = Color(86, 99, 111), paper = Color(243, 240, 231), ghost = Color(206, 205, 201),
          frameCol = Color(217, 212, 199), accent = Color(179, 38, 62), hair = Color(31, 43, 56, 0.30f);
    static Color withAlpha(Color c, float a) { c.alpha = a; return c; }

    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Opus17UI)
};

UI* createUI()
{
    return new Opus17UI();
}

END_NAMESPACE_DISTRHO
