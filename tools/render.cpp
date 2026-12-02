// render one note of the organ to a raw float32 mono file (pipe output, no room)
// usage: render note seconds out.f32 [key=val ...]   keys: flueH toeD cutup y0 L growth phase noise chest
#include "../engine/Organ.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <cstdlib>

int main(int argc, char** argv) {
    if (argc < 4) { std::fprintf(stderr, "usage\n"); return 1; }
    const int note = std::atoi(argv[1]); const double T = std::atof(argv[2]);
    o17::Organ org;
    double chest = 550;
    for (int i = 4; i < argc; ++i) {
        std::string a = argv[i]; auto e = a.find('='); if (e == std::string::npos) continue;
        std::string k = a.substr(0, e); double v = std::atof(a.c_str() + e + 1);
        auto& p = org.parts[note];
        if (k == "flueH") p.flueH = v; else if (k == "toeD") p.toeD = v; else if (k == "cutup") p.cutup = v;
        else if (k == "y0") p.y0 = v; else if (k == "L") p.L = v; else if (k == "growth") org.cal.growthScale = v;
        else if (k == "phase") org.cal.phaseSpeed = v; else if (k == "noise") org.cal.noise = v; else if (k == "chest") chest = v;
    }
    if (org.parts[note].L == 1.25 && note != 0) {
        const double c = o17::Air::make(13, 60).c; org.parts[note].L = c / (4 * o17::targetFreq(note));
    }
    org.prepare(48000);
    org.wind.fixedChest = chest;
    const int N = int(T * 48000), on = int(0.1 * 48000);
    std::vector<float> L(N), R(N), out(N);
    int pos = 0;
    while (pos < N) {
        const int n = std::min(256, N - pos);
        if (pos >= on) org.noteOn(note);
        org.process(L.data() + pos, R.data() + pos, n);
        for (int i = 0; i < n; ++i) out[pos + i] = float(org.pipes[note].level >= 0 ? (L[pos + i] / org.pan[note][0]) : 0);
        pos += n;
    }
    FILE* f = std::fopen(argv[3], "wb"); std::fwrite(out.data(), 4, N, f); std::fclose(f);
    auto& p = org.pipes[note];
    std::printf("note %d f_target %.2f  width %.1f mm  L %.1f mm  pf %.1f Pa  pg %.1f  Uj %.2f m/s\n", note, o17::targetFreq(note),
                p.p.width * 1e3, p.p.L * 1e3, p.pf, p.pg, p.Uj);
}
