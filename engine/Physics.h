// Opus 17 — physics engine (header only, no dependencies).
//
// Every quantity is SI. Sources are given where a value comes from one; values with
// no source are marked GUESS and are exposed in the Workshop.
#pragma once
#include <cmath>
#include <complex>
#include <vector>
#include <array>
#include <algorithm>
#include <cstdint>
#include "BickleyTable.h"

namespace o17 {

constexpr double kPi = 3.14159265358979323846;

// ---------------------------------------------------------------- air
// Ideal-gas mixture of dry air and water vapour; saturation pressure Buck (1996);
// viscosity Sutherland's law (mu0 1.716e-5 Pa s at 273.15 K, S 110.4 K); Pr 0.71.
struct Air {
    double rho = 1.2, c = 343, mu = 1.8e-5, nu = 1.5e-5, gamma = 1.4, Pr = 0.71;
    static Air make(double tC, double rh, double pPa = 101325.0) {
        Air a;
        const double R = 8.314462618, Md = 0.0289647, Mw = 0.01801528, T = 273.15 + tC;
        const double ps = 611.21 * std::exp((18.678 - tC / 234.5) * (tC / (257.14 + tC)));
        const double xw = std::clamp(rh / 100.0 * ps / pPa, 0.0, 0.2);
        const double M = (1 - xw) * Md + xw * Mw, cv = (1 - xw) * 2.5 + xw * 3.04;
        a.gamma = (cv + 1) / cv;
        a.rho = pPa * M / (R * T);
        a.c = std::sqrt(a.gamma * R * T / M);
        a.mu = 1.716e-5 * std::pow(T / 273.15, 1.5) * (273.15 + 110.4) / (T + 110.4);
        a.nu = a.mu / a.rho;
        return a;
    }
};

// ---------------------------------------------------------------- numerics
inline void ifftReal(std::vector<std::complex<double>>& X, std::vector<double>& out) {
    // X holds bins 0..N/2 of a real signal of length N = 2*(X.size()-1); simple O(N^2)-free radix-2
    const size_t N = 2 * (X.size() - 1);
    std::vector<std::complex<double>> a(N);
    for (size_t k = 0; k < X.size(); ++k) a[k] = X[k];
    for (size_t k = 1; k + 1 < X.size(); ++k) a[N - k] = std::conj(X[k]);
    for (size_t i = 1, j = 0; i < N; ++i) {
        size_t bit = N >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap(a[i], a[j]);
    }
    for (size_t len = 2; len <= N; len <<= 1) {
        const double ang = 2 * kPi / double(len);
        const std::complex<double> wl(std::cos(ang), std::sin(ang));
        for (size_t i = 0; i < N; i += len) {
            std::complex<double> w(1, 0);
            for (size_t k = 0; k < len / 2; ++k) {
                auto u = a[i + k], v = a[i + k + len / 2] * w;
                a[i + k] = u + v; a[i + k + len / 2] = u - v; w *= wl;
            }
        }
    }
    out.resize(N);
    for (size_t i = 0; i < N; ++i) out[i] = a[i].real() / double(N);
}
inline double interpTable(const double* xs, const double* ys, int n, double x) {
    if (x <= xs[0]) return ys[0];
    if (x >= xs[n - 1]) return ys[n - 1];
    int lo = 0, hi = n - 1;
    while (hi - lo > 1) { int m = (lo + hi) / 2; if (xs[m] > x) hi = m; else lo = m; }
    return ys[lo] + (x - xs[lo]) / (xs[hi] - xs[lo]) * (ys[hi] - ys[lo]);
}
// implicit duct/orifice flow: I (Q - Q0)/dt = dp - K Q|Q|
inline double flowStep(double Q0, double dp, double I, double K, double dt) {
    const double a = I / dt, r = dp + a * Q0;
    if (K <= 0) return r / a;
    const double m = (-a + std::sqrt(a * a + 4 * K * std::fabs(r))) / (2 * K);
    return r >= 0 ? m : -m;
}

// ---------------------------------------------------------------- stop calibration
// Constants of the jet that cannot yet be predicted from geometry. They are set once
// for the stop (calibration), each with its starting source.
struct StopCalibration {
    double growthScale = 1.0;   // x growth of the Bickley sinuous mode (our Rayleigh solution) — calibrated
    double phaseSpeed  = 0.33;  // wave speed / local centre velocity: Sutton & Elliott 1990 (organ-pipe jet)
    double spread      = 0.129; // jet half-width growth db/dx: Sutton & Elliott 1990
    double noise       = 0.02;  // turbulence noise, fraction of rho V^2 (Verge: dipole, ~V^2) — calibrated by ear
    double wallX       = 1.3;   // wall loss vs smooth-wall theory: Rucz et al. 2025, Table 2 (1.28-1.50)
    double mouthK      = 1.3;   // mouth correction 1.3 (Sp/Sm) r_m: Ingerslev & Frobenius via Fletcher 1976
};

// ---------------------------------------------------------------- one pipe's physical parts
struct PipeParts {
    double width = 0.1241, depth = 0.1241;   // bore (Töpfer §205.3 at C)
    double cutup = 0.29;                     // cut-up / mouth width (Töpfer ¼..⅓)
    double flueH = 0.0015;                   // flue height (voiced)
    double y0 = 0.0;                         // upper-lip offset from jet centre (voiced)
    double L = 1.25;                         // sounding length, mouth to stopper (tuned)
    double toeD = 0.012, toeL = 0.03;        // toe hole (voiced) and bore length (GUESS)
    double footV = 1.2e-4;                   // foot chamber volume (GUESS, scaled)
    double grooveV = 4e-4;                   // groove volume (GUESS)
    double palA = 8e-4;                      // pallet opening area (GUESS, scaled)
};

// ---------------------------------------------------------------- shared wind
struct WindParts {
    double fanP = 900, fanTau = 2.0, inletD = 0.06;        // blower (GUESS)
    double resA = 0.24, resM = 13.456, resRise = 0.15, resV0 = 0.010;  // reservoir (GUESS; p = m g / A)
    double trL = 1.0, trD = 0.08;                          // trunk (GUESS)
    double chestV = 0.03;                                  // pallet box (GUESS)
    double palT = 0.010;                                   // pallet travel time (GUESS)
};

struct WindState {
    double s = 0, pr = 0, x = 0, xd = 0, Qtr = 0, pc = 0, Qin = 0;
};

class Wind {
public:
    WindParts p; WindState st; Air air; bool blowerOn = false;
    double fixedChest = -1;   // >= 0: laboratory mode, chest held at this pressure
    void step(double dt, double Qout) {
        const double rho = air.rho, rc2 = rho * air.c * air.c;
        if (fixedChest >= 0) { st.pc = fixedChest; return; }
        st.s += ((blowerOn ? 1.0 : 0.0) - st.s) * dt / p.fanTau;
        const double pb = p.fanP * st.s;
        const double valve = std::clamp((p.resRise - st.x) / (0.2 * p.resRise), 0.0, 1.0); // curtain valve (GUESS)
        const double Ain = kPi * p.inletD * p.inletD / 4, dpin = pb - st.pr;
        st.Qin = dpin > 0 ? 0.61 * Ain * valve * std::sqrt(2 * dpin / rho) : 0;
        const double acc = (st.pr * p.resA - p.resM * 9.81) / p.resM;
        st.xd += acc * dt; st.x += st.xd * dt;
        if (st.x <= 0) { st.x = 0; if (st.xd < 0) st.xd = 0; }
        if (st.x >= p.resRise) { st.x = p.resRise; if (st.xd > 0) st.xd = 0; }
        const double Vr = p.resV0 + p.resA * st.x;
        const double At = kPi * p.trD * p.trD / 4;
        st.Qtr = flowStep(st.Qtr, st.pr - st.pc, rho * p.trL / At, rho / (2 * At * At), dt);
        st.pr += rc2 / Vr * (st.Qin - st.Qtr - p.resA * st.xd) * dt;
        st.pc += rc2 / p.chestV * (st.Qtr - Qout) * dt;
    }
};

// ---------------------------------------------------------------- pipe
class Pipe {
public:
    PipeParts p; const StopCalibration* cal = nullptr; Air air; double fs = 48000;
    // public state for meters
    double pg = 0, pf = 0, Uj = 0, Qpal = 0, Qtoe = 0, palPos = 0; bool key = false;
    double level = 0;   // running output level for sleep detection
    int os = 1;         // internal oversampling factor (fs here is the internal rate)

    void prepare(double sampleRate, const Air& a, const StopCalibration* c) {
        fs = sampleRate; air = a; cal = c; derive(); reset();
    }
    void reset() {
        std::fill(dline.begin(), dline.end(), 0.0); di = 0;
        std::fill(xbuf.begin(), xbuf.end(), 0.0); xi = 0;
        X = 0; uLh = 0; uPrev = 0; Qprev = -1; Qmean = 0; pg = pf = Uj = Qpal = Qtoe = palPos = 0;
        jetUj = -1; level = 0; nz1 = nz2 = 0;
    }
    bool asleep() const { return !key && palPos <= 0 && pg < 0.05 && pf < 0.05 && level < 1e-7; }

    void derive() {
        const double rho = air.rho, c = air.c;
        B = p.width; S = p.width * p.depth; W = p.cutup * p.width; Sm = B * W;
        Z0 = rho * c / S;
        const double am = std::sqrt(Sm / kPi);
        Mr = rho * cal->mouthK * am / Sm;
        Rinf = 4 * kPi * c * Mr * Mr / rho;
        Ze = 1.0 / (1.0 / Rinf + 1.0 / (2 * Mr * fs));
        Kq = 0.5 * rho / (0.6 * 0.6) / (Sm * Sm);      // vortex loss, alpha_vc 0.6 (Verge; Auvray et al. 2014)
        // bore: round trip with Kirchhoff boundary-layer loss and dispersion (x wallX), stopper R = +1
        const double per = 2 * (p.width + p.depth);
        alpha0 = per / (2 * S * c) * std::sqrt(air.nu / 2) * (1 + (air.gamma - 1) / std::sqrt(air.Pr));
        const double Ttrip = 2 * p.L / c * fs;
        // loss/fractional-delay filter: as long as the round trip allows (short treble pipes get fewer taps)
        rtN = std::clamp(2 * int(std::floor((Ttrip - 2) / 2)), 4, kRt);
        D = int(std::floor(Ttrip)) - rtN / 2;
        const double frac = Ttrip - D;
        const int NF = 256;
        std::vector<std::complex<double>> H(NF / 2 + 1);
        for (int k = 0; k <= NF / 2; ++k) {
            const double w = 2 * kPi * k / NF, wsi = w * fs;
            const double att = 2 * p.L * alpha0 * cal->wallX * std::sqrt(wsi);
            H[k] = std::exp(-att) * std::complex<double>(std::cos(-w * frac - att), std::sin(-w * frac - att));
        }
        H[NF / 2] = std::complex<double>(H[NF / 2].real(), 0);
        std::vector<double> h; ifftReal(H, h);
        for (int i = 0; i < kRt; ++i) rt[i] = i < rtN ? h[i] * (0.5 - 0.5 * std::cos(2 * kPi * (i + 0.5) / rtN)) : 0.0;
        size_t need = size_t(D + kRt + 8); size_t n = 1; while (n < need) n <<= 1;
        if (dline.size() != n) { dline.assign(n, 0.0); di = 0; }
        dmask = int(n - 1);
        // foot and toe
        Atoe = kPi * p.toeD * p.toeD / 4;
        Itoe = rho * (p.toeL + 1.7 * p.toeD / 2) / Atoe;       // + 2 x 0.85 a end corrections (Rayleigh)
        Ktoe = rho / (2 * 0.61 * 0.61 * Atoe * Atoe);          // Cd 0.61
        jetUj = -1;
    }

    // wind sub-step for this pipe's pallet, groove, toe and foot; returns pallet flow
    double windStep(double dt, double pc, double palA, double palT) {
        const double rho = air.rho, rc2 = rho * air.c * air.c;
        (void)palA;
        const double a = palPos * p.palA;
        if (a < 1e-8) Qpal = 0;
        else Qpal = flowStep(Qpal, pc - pg, rho * 0.02 / a, rho / (2 * 0.61 * 0.61 * a * a), dt);  // eff. length 20 mm (GUESS)
        Qtoe = flowStep(Qtoe, pg - pf, Itoe, Ktoe, dt);
        Uj = std::sqrt(2 * std::max(pf, 0.0) / rho);
        const double Qflue = 2.0 / 3.0 * B * p.flueH * Uj;      // Poiseuille-like exit, centre velocity Uj
        pg += rc2 / p.grooveV * (Qpal - Qtoe) * dt;
        pf += rc2 / p.footV * (Qtoe - Qflue) * dt;
        (void)palT;
        return Qpal;
    }

    // Jet: Fletcher (1976) deflection  eta = v/(jw) [1 - cosh(Gamma(w)) e^{-j w tau}],
    // Gamma = growthScale * integral of Bickley sinuous growth along a jet spreading as
    // b = max(0.4 h, spread x) with centre velocity V = Uj min(1, 2.9 sqrt(h/x)) (Sutton & Elliott);
    // tau = integral dx / (phaseSpeed V(x)).  Realised as: eta = X - C[X](t - tau), X = int v dt,
    // C a zero-phase FIR with response cosh(Gamma).
    void designJet(double U) {
        const double h = p.flueH;
        const int nx = 24;
        double tau = 0; std::array<double, nx> bx{}, ux{};
        for (int i = 0; i < nx; ++i) {
            const double x = (i + 0.5) / nx * W;
            bx[i] = std::max(0.4 * h, cal->spread * x);
            ux[i] = U * std::min(1.0, 2.9 * std::sqrt(h / x));
            tau += (W / nx) / (cal->phaseSpeed * ux[i]);
        }
        bW = std::max(0.4 * h, cal->spread * W);
        uWr = std::min(1.0, 2.9 * std::sqrt(h / W));          // labium centre velocity / Uj
        const double ts = tau * fs;
        const int half = std::clamp(int(std::floor(ts)) - 2, 0, kJetHalf);
        const int ntap = 2 * half + 2;                             // centre at half + frac
        const double shift = ts - std::floor(ts);
        const int NF = 512;
        std::vector<std::complex<double>> Hc(NF / 2 + 1);
        for (int k = 0; k <= NF / 2; ++k) {
            const double w = 2 * kPi * k / NF, wsi = w * fs;
            double G = 0;
            for (int i = 0; i < nx; ++i) {
                const double St = wsi * bx[i] / ux[i];
                const double g = St >= 4.0 / 3.0 ? 0.0 : interpTable(kBickleySt, kBickleyG, kBickleyN, St);
                G += g / bx[i] * (W / nx);
            }
            G *= cal->growthScale;
            const double mag = std::cosh(std::min(G, 30.0));
            const double ph = -w * (shift + half);
            Hc[k] = mag * std::complex<double>(std::cos(ph), std::sin(ph));
        }
        Hc[NF / 2] = std::complex<double>(Hc[NF / 2].real(), 0);
        std::vector<double> h2; ifftReal(Hc, h2);
        for (int i = 0; i < ntap; ++i) jetFir[i] = h2[i] * (0.5 - 0.5 * std::cos(2 * kPi * (i + 0.5) / ntap));
        jetTaps = ntap;
        jetDelay = std::max(1, int(std::floor(ts)) - half);
        jetUj = U;
    }

    // one audio sample; pc is the pallet-box pressure; returns radiated pressure at 1 m
    inline double tick(double noiseIn) {
        const double rho = air.rho;
        // the jet's response follows the jet speed; redesigned at most every 64 samples (~1.3 ms)
        if (--jetHold <= 0 && Uj > 0.3 && (jetUj < 0 || std::fabs(Uj - jetUj) > 0.01 * jetUj)) { designJet(Uj); jetHold = 64; }
        // jet displacement at the labium
        double eta = X;
        if (jetUj > 0) {
            double acc = 0; int idx = (xi - jetDelay) & kXMask;
            for (int k = 0; k < jetTaps; ++k) { acc += jetFir[k] * xbuf[idx]; idx = (idx - 1) & kXMask; }
            eta -= acc;
        }
        double Qj = 0, uW = 0;
        if (Uj > 0.3) {
            uW = uWr * Uj;
            Qj = B * uW * bW * (1 + std::tanh((p.y0 - eta) / bW));
        }
        if (Qprev < 0) { Qprev = Qj; Qmean = Qj; }
        Qmean += (Qj - Qmean) * (2 * kPi * 2.0 / fs);
        // Elder/Fletcher drive (arXiv:1005.3413 eq. 6): volume flow through the mouth inertance + momentum
        double dps = -(Mr * (Qj - Qprev) * fs + rho * uW / S * (Qj - Qmean));
        Qprev = Qj;
        // turbulence noise: dipole source ~ rho V^2 (Verge), band-limited
        if (Uj > 0.3) {
            nz1 += (noiseIn - nz1) * nzA; nz2 += (nz1 - nz2) * nzA;
            dps += cal->noise * rho * Uj * Uj * (nz1 - nz2) * 4.0 * nzNorm;   // same noise level at any internal rate
        }
        // bore
        double bIn = 0; { int idx = (di - D) & dmask; for (int k = 0; k < rtN; ++k) { bIn += rt[k] * dline[idx]; idx = (idx - 1) & dmask; } }
        const double A = Z0 + Ze, r = dps + 2 * bIn + Ze * uLh;
        const double m = (-A + std::sqrt(A * A + 4 * Kq * std::fabs(r))) / (2 * Kq);
        const double u = r >= 0 ? m : -m;
        const double pr = Ze * (u - uLh);
        const double uL = uLh + pr / (2 * Mr * fs);
        uLh = uL + pr / (2 * Mr * fs);
        di = (di + 1) & dmask; dline[di] = bIn - Z0 * u;
        const double v = u / Sm;
        X = X * xLeak + v / fs;
        xi = (xi + 1) & kXMask; xbuf[xi] = X;
        const double out = rho / (4 * kPi) * (u - uPrev) * fs;
        uPrev = u;
        level += (out * out - level) * 0.0005;
        return out;
    }
    void setNoiseBand() { const double fc = 4000.0; nzA = 1 - std::exp(-2 * kPi * fc / fs); nzNorm = std::sqrt(0.408 / nzA); xLeak = 1 - 2 * kPi * 3.0 / fs; }

    // geometry derived
    double B = 0, S = 0, W = 0, Sm = 0, Z0 = 0, Mr = 0, Rinf = 0, Ze = 0, Kq = 0, alpha0 = 0;
    double Atoe = 0, Itoe = 0, Ktoe = 0;
private:
    static constexpr int kRt = 32, kJetHalf = 127, kJetMax = 256, kXN = 4096, kXMask = kXN - 1;
    std::array<double, kRt> rt{};
    std::vector<double> dline = std::vector<double>(4096, 0.0); int di = 0, dmask = 4095, D = 100, rtN = 32;
    std::array<double, kXN> xbuf{}; int xi = 0;
    std::array<double, kJetMax> jetFir{}; int jetTaps = 0, jetDelay = 1;
    double X = 0, xLeak = 1, uLh = 0, uPrev = 0, Qprev = -1, Qmean = 0, jetUj = -1, bW = 1e-3, uWr = 1;
    double nz1 = 0, nz2 = 0, nzA = 0.3, nzNorm = 1; int jetHold = 0;
};

} // namespace o17
