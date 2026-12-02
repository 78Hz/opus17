// Opus 17 — one manual, one stop (Gedackt 8'), 61 keys C..c''''.
#pragma once
#include "Physics.h"
#include <random>

namespace o17 {

constexpr int kNotes = 61;          // MIDI 36 (C, 65.41 Hz at 8') .. 96
constexpr int kLowestMidi = 36;

// Equal temperament, a' = 440 Hz. Key 0 is the 8' C.
inline double targetFreq(int note) { return 440.0 * std::pow(2.0, (note + kLowestMidi - 69) / 12.0); }

// Gedackt scale: Töpfer (1855) §205.3 gives the inner width of C (4 Zoll 7 Linien = 124.1 mm) and of
// c° (2 Zoll 8 Linien = 72.2 mm), i.e. a ratio of 1.719 per octave. Above c° Töpfer changes to metal;
// continuing the wooden scale at the same ratio is our extrapolation.
inline PipeParts defaultParts(int note) {
    PipeParts p;
    const double w = 0.1241 * std::pow(1.719, -note / 12.0), r = w / 0.1241;
    p.width = w; p.depth = w;                 // square: assumption
    p.cutup = 0.29;
    p.flueH = 0.012 * w;                      // voiced
    p.toeD = 0.10 * w;                        // voiced
    p.toeL = 0.25 * w;                        // GUESS
    p.footV = 0.0628 * w * w * w;             // GUESS (120 cm³ at C)
    p.grooveV = 4e-4 * std::sqrt(r);          // GUESS
    p.palA = 8e-4 * r;                        // GUESS
    p.y0 = 0;
    return p;
}

struct NoteVoicing { double flueH, toeD, cutup, y0, L; };

// Treble pipes are only a few samples long at 48 kHz; they run at 2x or 4x the host rate internally
// so that the jet delay and the bore are resolved (decimated by averaging).
inline int oversampleFor(int note) { return note >= 46 ? 4 : note >= 30 ? 2 : 1; }

class Organ {
public:
    Air air; Wind wind; StopCalibration cal; double fs = 48000;
    std::array<Pipe, kNotes> pipes;
    std::array<PipeParts, kNotes> parts;
    double tempC = 13.0, rh = 60.0;          // Lyddington: 13 °C documented; RH not documented (GUESS)
    bool stopOn = true;
    double pan[kNotes][2];

    Organ() { for (int n = 0; n < kNotes; ++n) parts[n] = defaultParts(n); }

    void applyVoicing(const NoteVoicing* v) {
        for (int n = 0; n < kNotes; ++n) {
            parts[n].flueH = v[n].flueH; parts[n].toeD = v[n].toeD; parts[n].cutup = v[n].cutup;
            parts[n].y0 = v[n].y0; parts[n].L = v[n].L;
        }
    }
    void prepare(double sampleRate) {
        fs = sampleRate;
        air = Air::make(tempC, rh);
        wind.air = air;
        for (int n = 0; n < kNotes; ++n) {
            pipes[n].p = parts[n];
            pipes[n].os = oversampleFor(n);
            pipes[n].prepare(fs * pipes[n].os, air, &cal);
            pipes[n].setNoiseBand();
            // pipe layout on the chest: C side left, C# side right, basses outside (common practice)
            const double side = (n % 2 == 0) ? -1.0 : 1.0;
            const double pos = side * (0.15 + 0.75 * (1.0 - n / double(kNotes - 1)));
            const double a = (pos + 1) * 0.25 * kPi;
            pan[n][0] = std::cos(a); pan[n][1] = std::sin(a);
        }
    }
    void setTemperature(double t) {
        tempC = t; air = Air::make(tempC, rh); wind.air = air;
        for (auto& p : pipes) { p.air = air; p.derive(); }
    }
    void updatePart(int n) { pipes[n].p = parts[n]; pipes[n].derive(); }
    void updateAllParts() { for (int n = 0; n < kNotes; ++n) updatePart(n); }
    void noteOn(int n)  { if (n >= 0 && n < kNotes) pipes[n].key = true; }
    void noteOff(int n) { if (n >= 0 && n < kNotes) pipes[n].key = false; }
    void allOff() { for (auto& p : pipes) p.key = false; }

    // render n stereo samples
    void process(float* L, float* R, int n) {
        const int NW = 4; const double dt = 1.0 / fs, dtw = dt / NW;
        for (int i = 0; i < n; ++i) {
            // keys move the pallets (only with the stop drawn the pipe gets wind: slider chest)
            for (auto& p : pipes) {
                const double target = (p.key && stopOn) ? 1.0 : 0.0;
                const double step = dt / wind.p.palT;
                if (p.palPos < target) p.palPos = std::min(target, p.palPos + step);
                else if (p.palPos > target) p.palPos = std::max(target, p.palPos - step);
            }
            for (int k = 0; k < NW; ++k) {
                double Q = 0;
                for (auto& p : pipes) if (!p.asleep()) Q += p.windStep(dtw, wind.st.pc, 0, 0);
                wind.step(dtw, Q);
            }
            double l = 0, r = 0;
            for (int k = 0; k < kNotes; ++k) {
                auto& p = pipes[k];
                if (p.asleep()) continue;
                double y = 0;
                for (int s = 0; s < p.os; ++s) y += p.tick(gauss(rng));
                y /= p.os;
                l += y * pan[k][0]; r += y * pan[k][1];
            }
            L[i] = float(l); R[i] = float(r);
        }
    }
    int activeCount() const { int c = 0; for (auto& p : pipes) if (!p.asleep()) ++c; return c; }
private:
    std::mt19937 rng{1234};
    std::normal_distribution<double> gauss{0.0, 1.0};
};

} // namespace o17
