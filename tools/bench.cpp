// Engine checks: CPU cost with many pipes, every note's pitch and level through the full wind system,
// wind sag in a full chord, blower-off behaviour. Writes raw float32 stereo renders.
#include "../engine/Voicing.h"
#include <chrono>
#include <cstdio>
#include <string>

using namespace o17;

static double goertzel(const std::vector<float>& x, size_t a, size_t b, double f, double fs) {
    const double w = 2 * kPi * f / fs, c = 2 * std::cos(w); double s1 = 0, s2 = 0; const size_t n = b - a;
    for (size_t i = 0; i < n; ++i) { const double win = 0.5 - 0.5 * std::cos(2 * kPi * double(i) / double(n)); const double s = x[a + i] * win + c * s1 - s2; s2 = s1; s1 = s; }
    return std::sqrt(std::max(0.0, s1 * s1 + s2 * s2 - c * s1 * s2)) / double(n) * 4;
}
static double peakNear(const std::vector<float>& y, size_t a, size_t b, double ft, double fs, double* fout) {
    double best = 0, bf = ft;
    for (double f = ft * 0.97; f <= ft * 1.03; f += ft * 0.0002) { const double g = goertzel(y, a, b, f, fs); if (g > best) { best = g; bf = f; } }
    *fout = bf; return best;
}

int main(int argc, char** argv) {
    const double fs = 48000; std::string mode = argc > 1 ? argv[1] : "all";
    if (mode == "notes" || mode == "all") {
        // every note alone, full wind system (blower on, reservoir filled first)
        std::printf("note  target    measured  cents   fund dB   attack(90%%)\n");
        for (int n = 0; n < kNotes; ++n) {
            Organ org; org.applyVoicing(kVoicing); org.cal.growthScale = 0.35; org.prepare(fs); org.wind.blowerOn = true;
            const size_t N = size_t(4.0 * fs), on = size_t(2.5 * fs);
            std::vector<float> L(N), R(N), y(N);
            for (size_t pos = 0; pos < N; pos += 256) {
                const int k = int(std::min<size_t>(256, N - pos));
                if (pos >= on) org.noteOn(n);
                org.process(L.data() + pos, R.data() + pos, k);
            }
            for (size_t i = 0; i < N; ++i) y[i] = L[i] / float(org.pan[n][0]);
            double f; const double a = peakNear(y, N - size_t(0.6 * fs), N, targetFreq(n), fs, &f);
            double tAtt = -1; const size_t w = size_t(0.02 * fs);
            for (size_t s = on; s + w < N; s += w / 2) { double ff; if (peakNear(y, s, s + w, f, fs, &ff) >= 0.9 * a) { tAtt = double(s + w - on) / fs; break; } }
            std::printf("%-4d  %8.2f  %8.2f  %+6.1f  %7.1f   %.3f s\n", n, targetFreq(n), f, 1200 * std::log2(f / targetFreq(n)), 20 * std::log10(a + 1e-12), tAtt);
            std::fflush(stdout);
        }
    }
    if (mode == "cpu" || mode == "all") {
        Organ org; org.applyVoicing(kVoicing); org.cal.growthScale = 0.35; org.prepare(fs); org.wind.blowerOn = true;
        std::vector<float> L(256), R(256);
        for (int i = 0; i < int(2.5 * fs / 256); ++i) org.process(L.data(), R.data(), 256);
        for (int count : {1, 10, 20, 40, 61}) {
            for (int n = 0; n < kNotes; ++n) (n < count) ? org.noteOn(n) : org.noteOff(n);
            for (int i = 0; i < 40; ++i) org.process(L.data(), R.data(), 256);   // settle
            const auto t0 = std::chrono::steady_clock::now();
            const int blocks = int(1.0 * fs / 256);
            for (int i = 0; i < blocks; ++i) org.process(L.data(), R.data(), 256);
            const double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
            std::printf("%2d pipes: %.1f %% of one core (real time = 100 %%), pallet box %.0f Pa\n", count, 100 * sec / 1.0, org.wind.st.pc);
        }
    }
    if (mode == "chord" || mode == "all") {
        // C major chord over 3 octaves, then blower off while held: write stereo render
        Organ org; org.applyVoicing(kVoicing); org.cal.growthScale = 0.35; org.prepare(fs); org.wind.blowerOn = true;
        const size_t N = size_t(60 * fs); std::vector<float> L(N), R(N);
        const int chord[] = {0, 12, 16, 19, 24, 28, 31, 36};
        for (size_t pos = 0; pos < N; pos += 256) {
            const double t = double(pos) / fs;
            if (t >= 2.5) for (int c : chord) org.noteOn(c);
            if (t >= 8.0) org.wind.blowerOn = false;
            org.process(L.data() + pos, R.data() + pos, int(std::min<size_t>(256, N - pos)));
            if (pos % size_t(fs) < 256) std::printf("t=%4.1f s  reservoir %5.0f Pa  rise %5.1f mm  pallet box %5.0f Pa\n", t, org.wind.st.pr, org.wind.st.x * 1e3, org.wind.st.pc);
        }
        FILE* f = std::fopen("/tmp/chord.f32", "wb");
        for (size_t i = 0; i < N; ++i) { std::fwrite(&L[i], 4, 1, f); std::fwrite(&R[i], 4, 1, f); }
        std::fclose(f);
    }
}
