// Opus 17 - physically modelled pipe organ
// The room: convolution with a measured impulse response loaded from disk. The response is read,
// resampled to the processing rate and normalised off the audio thread; the audio thread only swaps
// in the finished convolver.
#pragma once

#include "Convolver.hpp"
#include "Physics.h"     // kPi
#include "Wav.hpp"
#include <atomic>
#include <cmath>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace o17 {

namespace irtools {
// windowed-sinc resampler (from 78Hz/pipe src/engine/ConvRoom.hpp)
inline std::vector<float> resample(const std::vector<float>& x, double from, double to) {
    if (std::fabs(from - to) < 1e-6 || x.empty()) return x;
    const double ratio = to / from;
    const size_t outLen = (size_t)std::ceil(x.size() * ratio);
    std::vector<float> y(outLen);
    const double fc = std::min(1.0, ratio) * 0.95;
    const int half = 24;
    for (size_t m = 0; m < outLen; ++m) {
        const double t = m / ratio;
        const long c = (long)std::floor(t);
        double acc = 0;
        for (long k = c - half + 1; k <= c + half; ++k) {
            if (k < 0 || k >= (long)x.size()) continue;
            const double d = t - (double)k;
            const double arg = kPi * fc * d;
            const double s = std::fabs(arg) < 1e-9 ? 1.0 : std::sin(arg) / arg;
            const double w = 0.5 + 0.5 * std::cos(kPi * d / half);
            acc += x[(size_t)k] * fc * s * w;
        }
        y[m] = (float)acc;
    }
    return y;
}
} // namespace irtools

class Room {
public:
    static constexpr int kBlock = 512;

    ~Room() {
        delete current;
        StereoConvolver* n = next.exchange(nullptr); if (n != none()) delete n;
        delete retired.exchange(nullptr); delete retired2.exchange(nullptr);
    }

    // Not on the audio thread. Empty path: no room (dry). Returns false and sets error if the file
    // cannot be used; the previous room then stays.
    bool load(const std::string& path, double fs, std::string& error) {
        std::lock_guard<std::mutex> lock(loading);
        delete retired.exchange(nullptr);      // convolvers the audio thread let go of
        delete retired2.exchange(nullptr);
        if (path.empty()) { publish(nullptr); return true; }
        WavData wav;
        if (!readWavFile(path, wav, error, 48000 * 30)) return false;
        if (wav.channels < 1 || wav.channels > 2) { error = "USE A MONO OR STEREO WAV"; return false; }
        const size_t n = wav.frames();
        std::vector<float> l(n), r(n);
        for (size_t i = 0; i < n; ++i) {
            l[i] = wav.samples[i * (size_t)wav.channels];
            r[i] = wav.samples[i * (size_t)wav.channels + (size_t)(wav.channels - 1)];
        }
        l = irtools::resample(l, wav.sampleRate, fs);
        r = irtools::resample(r, wav.sampleRate, fs);
        // unit energy per channel on average, so the wet signal sits at about the level of the dry one
        double e = 0;
        for (size_t i = 0; i < l.size(); ++i) e += 0.5 * ((double)l[i] * l[i] + (double)r[i] * r[i]);
        if (!(e > 1e-12)) { error = "THE IMPULSE RESPONSE IS SILENT"; return false; }
        const float g = (float)(1.0 / std::sqrt(e));
        for (auto& v : l) v *= g;
        for (auto& v : r) v *= g;
        publish(new StereoConvolver(l, r, kBlock));
        return true;
    }

    // Audio thread. in: the dry stereo signal (summed to the one source the measurement had);
    // out: dry * (1 - wet) + room * wet, in place.
    void process(float* L, float* R, int n, float wet, float* scratchIn, float* scratchL, float* scratchR) {
        if (StereoConvolver* c = next.exchange(nullptr)) {
            StereoConvolver* old = current;
            current = c == none() ? nullptr : c;
            // handed back to the loader, which frees it; the audio thread never frees memory
            if (old) {
                StereoConvolver* expected = nullptr;
                if (!retired.compare_exchange_strong(expected, old)) { expected = nullptr; retired2.compare_exchange_strong(expected, old); }
            }
        }
        if (!current || wet <= 0.f) return;
        static constexpr float kMono = 0.70710678f;
        for (int i = 0; i < n; ++i) { scratchIn[i] = (L[i] + R[i]) * kMono; scratchL[i] = 0.f; scratchR[i] = 0.f; }
        current->process(scratchIn, scratchL, scratchR, n, 1.f);
        const float dry = 1.f - wet;
        for (int i = 0; i < n; ++i) { L[i] = dry * L[i] + wet * scratchL[i]; R[i] = dry * R[i] + wet * scratchR[i]; }
    }

    bool active() const { return hasRoom.load(); }

private:
    void publish(StereoConvolver* c) {
        StereoConvolver* stale = next.exchange(c ? c : none());
        if (stale && stale != none()) delete stale;     // a room loaded before the audio thread took the last one
        hasRoom = c != nullptr;
    }

    // marker for "no room" in the mailbox (never dereferenced)
    StereoConvolver* none() const { return reinterpret_cast<StereoConvolver*>(const_cast<char*>(&noneTag)); }
    char noneTag = 0;
    std::mutex loading;
    StereoConvolver* current = nullptr;           // audio thread only
    std::atomic<StereoConvolver*> next { nullptr };
    std::atomic<StereoConvolver*> retired { nullptr }, retired2 { nullptr };
    std::atomic<bool> hasRoom { false };
};

} // namespace o17
