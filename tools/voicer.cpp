// Offline voicer: evaluates how a pipe speaks, searches voicing, tunes the stopper.
#include "../engine/Voicing.h"
#include <cstdio>
#include <string>
#include <thread>
#include <mutex>
#include <atomic>

using namespace o17;

struct Eval { double f = 0, fundFrac = 0, attack = 9, pf = 0, rms = 0; bool ok = false; };

static double goertzel(const std::vector<float>& x, int a, int b, double f, double fs) {
    const double w = 2 * kPi * f / fs, c = 2 * std::cos(w); double s1 = 0, s2 = 0;
    const int n = b - a;
    for (int i = 0; i < n; ++i) { const double win = 0.5 - 0.5 * std::cos(2 * kPi * i / n); const double s = x[a + i] * win + c * s1 - s2; s2 = s1; s1 = s; }
    return std::sqrt(std::max(0.0, s1 * s1 + s2 * s2 - c * s1 * s2)) / n * 4;
}

Eval evaluate(int note, const PipeParts& parts, const StopCalibration& cal, double chest, double T = 1.0, std::vector<float>* keep = nullptr) {
    const double fs = 48000; const int os = oversampleFor(note);
    Air air = Air::make(13, 60);
    Pipe pipe; pipe.p = parts; pipe.os = os; pipe.prepare(fs * os, air, &cal); pipe.setNoiseBand();
    std::mt19937 rng(7); std::normal_distribution<double> g(0, 1);
    const int N = int(T * fs), on = int(0.05 * fs);
    std::vector<float> y(N);
    const double palT = 0.010, dtw = 1.0 / fs / 4;
    for (int i = 0; i < N; ++i) {
        const double target = i >= on ? 1.0 : 0.0;
        pipe.palPos = std::min(target, pipe.palPos + 1.0 / fs / palT);
        for (int k = 0; k < 4; ++k) pipe.windStep(dtw, chest, 0, 0);
        double acc = 0; for (int s = 0; s < os; ++s) acc += pipe.tick(g(rng));
        y[i] = float(acc / os);
    }
    struct { double pf; } org0{pipe.pf};
    Eval e; e.pf = org0.pf;
    for (float v : y) if (!std::isfinite(v)) return e;
    const double ft = targetFreq(note);
    const int a = N - int(0.35 * fs), b = N;
    double var = 0, m = 0; for (int i = a; i < b; ++i) m += y[i]; m /= (b - a);
    for (int i = a; i < b; ++i) var += (y[i] - m) * (y[i] - m); var /= (b - a);
    e.rms = std::sqrt(var);
    double best = 0, bf = ft;
    for (double f = ft * 0.85; f <= ft * 1.15; f += ft * 0.001) { const double g = goertzel(y, a, b, f, fs); if (g > best) { best = g; bf = f; } }
    e.f = bf;
    e.fundFrac = var > 0 ? (best * best / 2) / var : 0;      // power share of the fundamental
    // attack: fundamental envelope (20 ms windows) reaches 90 % of final
    const int w = int(0.02 * fs);
    for (int s = on; s + w < N; s += w / 2) {
        if (goertzel(y, s, s + w, bf, fs) >= 0.9 * best) { e.attack = (s + w - on) / fs; break; }
    }
    e.ok = e.fundFrac > 0.5 && e.rms > 1e-3;
    if (keep) *keep = y;
    return e;
}

int main(int argc, char** argv) {
    std::string mode = argc > 1 ? argv[1] : "calib";
    const double chest = 550;   // pallet-box pressure, Pa (~56 mm water): voicing choice
    if (mode == "calib") {
        const int notes[] = {0, 12, 24, 36, 48, 60};
        const double growths[] = {0.2, 0.35, 0.5, 0.7, 1.0};
        const double phases[] = {0.25, 0.33, 0.45};
        for (double gsc : growths) for (double ph : phases) {
            StopCalibration cal; cal.growthScale = gsc; cal.phaseSpeed = ph;
            std::atomic<int> okNotes{0}; std::mutex mu; std::string report;
            auto work = [&](int idx0) {
                for (int ii = idx0; ii < 6; ii += 2) {
                    const int note = notes[ii];
                    PipeParts base = defaultParts(note);
                    base.L = Air::make(13, 60).c / (4 * targetFreq(note)) - 0.6 * base.width;
                    double bestScore = -1; Eval be; PipeParts bp = base;
                    for (double cu : {0.25, 0.29, 0.333}) for (double hf : {0.006, 0.01, 0.016, 0.025}) for (double tf : {0.05, 0.08, 0.12, 0.18}) {
                        PipeParts p = base; p.cutup = cu; p.flueH = hf * base.width; p.toeD = tf * base.width;
                        Eval e = evaluate(note, p, cal, chest, 0.8);
                        const double score = e.ok ? e.fundFrac + std::min(e.pf, 400.0) / 400.0 : 0;
                        if (score > bestScore) { bestScore = score; be = e; bp = p; }
                    }
                    if (be.ok) okNotes++;
                    char buf[256]; std::snprintf(buf, sizeof buf, "  n%02d ok=%d frac=%.2f f=%.1f/%.1f pf=%.0f att=%.2f cu=%.3f h=%.2fmm toe=%.1fmm\n",
                        note, be.ok, be.fundFrac, be.f, targetFreq(note), be.pf, be.attack, bp.cutup, bp.flueH * 1e3, bp.toeD * 1e3);
                    std::lock_guard<std::mutex> lk(mu); report += buf;
                }
            };
            std::thread t1(work, 0), t2(work, 1); t1.join(); t2.join();
            std::printf("growth %.2f phase %.2f : %d/6 speak\n%s", gsc, ph, okNotes.load(), report.c_str());
            std::fflush(stdout);
        }
    }
    if (mode == "voice") {
        StopCalibration cal; cal.growthScale = 0.35;            // calibrated: see report
        std::vector<NoteVoicing> V(kVoicing, kVoicing + kNotes); std::vector<Eval> E(kNotes);
        const int first = argc > 2 ? std::atoi(argv[2]) : 0, last = argc > 3 ? std::atoi(argv[3]) : kNotes - 1;
        for (int n = 0; n < kNotes; ++n) if (n < first || n > last) {   // keep existing voicing, re-measure
            PipeParts q = defaultParts(n); q.flueH = V[n].flueH; q.toeD = V[n].toeD; q.cutup = V[n].cutup; q.y0 = V[n].y0; q.L = V[n].L;
            E[n] = evaluate(n, q, cal, chest, 0.9);
        }
        std::atomic<int> next{first}; std::mutex mu;
        auto work = [&]() {
            for (int note; (note = next++) <= last;) {
                PipeParts base = defaultParts(note);
                const double c = Air::make(13, 60).c, ft = targetFreq(note);
                double Lguess = c / (4 * ft) - 0.75 * base.width;
                double bestScore = -1; PipeParts bp = base; Eval be;
                // voice at the current length estimate, then move the stopper by quarter-wave scaling
                // and voice again at the new length; repeat until the voiced pipe is within 1 %
                for (int round = 0; round < 4; ++round) {
                    base.L = Lguess; bestScore = -1;
                    for (double cu : {0.29, 0.333}) for (double hf : {0.004, 0.006, 0.008, 0.011, 0.015}) for (double tf : {0.06, 0.09, 0.13, 0.18}) {
                        PipeParts p = base; p.cutup = cu; p.flueH = std::max(hf * base.width, 1e-4); p.toeD = tf * base.width;
                        Eval e = evaluate(note, p, cal, chest, 0.7);
                        if (!e.ok) continue;
                        Eval elo = evaluate(note, p, cal, chest * 0.88, 0.7), ehi = evaluate(note, p, cal, chest * 1.12, 0.7);
                        if (!elo.ok || !ehi.ok) continue;
                        // and must keep speaking if the stopper is moved 3 % either way (room to tune)
                        PipeParts ps = p; ps.L = p.L * 0.97; PipeParts pl = p; pl.L = p.L * 1.03;
                        if (!evaluate(note, ps, cal, chest, 0.7).ok || !evaluate(note, pl, cal, chest, 0.7).ok) continue;
                        const double pfScore = std::min(e.pf, 350.0) / 350.0;
                        const double score = e.fundFrac + pfScore - std::max(0.0, e.attack - 0.25);
                        if (score > bestScore) { bestScore = score; bp = p; be = e; }
                    }
                    if (bestScore < 0) break;
                    if (std::fabs(be.f / ft - 1) < 0.01) break;
                    Lguess = bp.L * be.f / ft;
                }
                // fine tuning within +-3 %: bisection, every step must still speak
                if (bestScore >= 0) {
                    double lo = bp.L * 0.97, hi = bp.L * 1.03, Lc = bp.L * be.f / ft; Eval ec = be; double Lok = bp.L;
                    Lc = std::clamp(Lc, lo, hi);
                    for (int it = 0; it < 30; ++it) {
                        PipeParts q = bp; q.L = Lc; Eval e2 = evaluate(note, q, cal, chest, 0.9);
                        if (!e2.ok) { if (Lc < Lok) lo = Lc; else hi = Lc; Lc = 0.5 * (lo + hi); continue; }
                        ec = e2; Lok = Lc;
                        if (std::fabs(ec.f - ft) < ft * 1e-4) break;
                        if (ec.f > ft) lo = Lc; else hi = Lc;
                        const double guess = Lc * ec.f / ft;
                        Lc = (guess > lo && guess < hi) ? guess : 0.5 * (lo + hi);
                    }
                    bp.L = Lok; be = ec;
                }
                std::lock_guard<std::mutex> lk(mu);
                V[note] = {bp.flueH, bp.toeD, bp.cutup, bp.y0, bp.L}; E[note] = be;
                std::fprintf(stderr, "n%02d ok=%d frac=%.2f f=%.2f/%.2f cents=%+.1f pf=%.0f att=%.2f cu=%.3f h=%.2fmm toe=%.1fmm L=%.1fmm\n",
                    note, be.ok, be.fundFrac, be.f, ft, 1200 * std::log2(be.f / ft), be.pf, be.attack, bp.cutup, bp.flueH * 1e3, bp.toeD * 1e3, bp.L * 1e3);
            }
        };
        std::thread t1(work), t2(work); t1.join(); t2.join();
        FILE* f = std::fopen("engine/Voicing.h", "w");
        std::fprintf(f, "// Generated by tools/voicer (mode voice). Gedackt 8', 61 notes.\n"
                        "// Stop calibration: growthScale 0.35, phaseSpeed 0.33. Chest 550 Pa, 13 C, ET a'=440.\n"
                        "// flueH, toeD: voiced (speaks its fundamental, stays on it at chest +-12 %%);\n"
                        "// cutup: voiced within Töpfer's 1/4..1/3; L: stopper position found by tuning.\n"
                        "#pragma once\n#include \"Organ.h\"\nnamespace o17 {\nstatic const NoteVoicing kVoicing[kNotes] = {\n");
        for (int n = 0; n < kNotes; ++n)
            std::fprintf(f, "  {%.6e, %.6e, %.4f, %.3e, %.6e},  // %d ok=%d frac=%.2f cents=%+.2f pf=%.0f att=%.2f\n", V[n].flueH, V[n].toeD, V[n].cutup, V[n].y0, V[n].L,
                         n, E[n].ok, E[n].fundFrac, 1200 * std::log2(E[n].f / targetFreq(n)), E[n].pf, E[n].attack);
        std::fprintf(f, "};\n}\n"); std::fclose(f);
    }
    if (mode == "retune") {
        // scan the stopper over +-10 % for pipes not within 2 cents; keep the voicing
        StopCalibration cal; cal.growthScale = 0.35;
        std::vector<NoteVoicing> V(kVoicing, kVoicing + kNotes);
        for (int n = 0; n < kNotes; ++n) {
            PipeParts q = defaultParts(n); q.flueH = V[n].flueH; q.toeD = V[n].toeD; q.cutup = V[n].cutup; q.y0 = V[n].y0; q.L = V[n].L;
            const double ft = targetFreq(n); Eval e = evaluate(n, q, cal, chest, 0.9);
            if (e.ok && std::fabs(1200 * std::log2(e.f / ft)) < 2) continue;
            double bestErr = 1e9, bestL = q.L; Eval be = e;
            for (double s = 0.90; s <= 1.10001; s += 0.0025) {
                PipeParts r = q; r.L = V[n].L * s; Eval es = evaluate(n, r, cal, chest, 0.9);
                if (!es.ok) continue;
                const double err = std::fabs(1200 * std::log2(es.f / ft));
                if (err < bestErr) { bestErr = err; bestL = r.L; be = es; }
            }
            // refine around the best point
            for (double step = 0.001; step > 1e-5; step *= 0.5) {
                for (double sgn : {-1.0, 1.0}) {
                    PipeParts r = q; r.L = bestL * (1 + sgn * step); Eval es = evaluate(n, r, cal, chest, 0.9);
                    if (!es.ok) continue;
                    const double err = std::fabs(1200 * std::log2(es.f / ft));
                    if (err < bestErr) { bestErr = err; bestL = r.L; be = es; }
                }
            }
            V[n].L = bestL;
            std::fprintf(stderr, "retune n%02d: %.2f cents at L=%.2f mm (frac %.2f)\n", n, 1200 * std::log2(be.f / ft), bestL * 1e3, be.fundFrac);
        }
        FILE* f = std::fopen("engine/Voicing.h", "w");
        std::fprintf(f, "// Generated by tools/voicer (modes voice, retune). Gedackt 8', 61 notes.\n"
                        "// Stop calibration: growthScale 0.35, phaseSpeed 0.33. Chest 550 Pa, 13 C, ET a'=440.\n"
                        "// flueH, toeD: voiced (speaks its fundamental, stays on it at chest +-12 %%);\n"
                        "// cutup: voiced within Toepfer's 1/4..1/3; L: stopper position found by tuning.\n"
                        "#pragma once\n#include \"Organ.h\"\nnamespace o17 {\nstatic const NoteVoicing kVoicing[kNotes] = {\n");
        for (int n = 0; n < kNotes; ++n)
            std::fprintf(f, "  {%.6e, %.6e, %.4f, %.3e, %.6e},  // %d\n", V[n].flueH, V[n].toeD, V[n].cutup, V[n].y0, V[n].L, n);
        std::fprintf(f, "};\n}\n"); std::fclose(f);
    }
    return 0;
}
