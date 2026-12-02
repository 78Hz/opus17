// The room on its own: an impulse response loaded from disk (resampled when its rate differs), its level,
// swapping rooms while audio runs, a file that cannot be read, and no room (dry).
// usage: room_test <stereo or mono impulse response .wav>
#include "Room.hpp"
#include <cmath>
#include <cstdio>
#include <vector>

using namespace o17;

// energy of the wet signal for a unit impulse on both channels, wet = 1
static double impulseEnergy(Room& room, int len, bool* finite) {
    std::vector<float> L(256), R(256), a(256), b(256), c(256);
    double e = 0;
    for (int done = 0; done < len; done += 256) {
        for (int i = 0; i < 256; ++i) { L[i] = R[i] = (done == 0 && i == 0) ? 1.f : 0.f; }
        room.process(L.data(), R.data(), 256, 1.f, a.data(), b.data(), c.data());
        for (int i = 0; i < 256; ++i) { e += 0.5 * ((double)L[i] * L[i] + (double)R[i] * R[i]); if (!std::isfinite(L[i]) || !std::isfinite(R[i])) *finite = false; }
    }
    return e;
}

int main(int argc, char** argv) {
    if (argc < 2) { std::printf("usage: room_test <ir.wav>\n"); return 2; }
    bool ok = true, finite = true;
    for (double fs : { 48000.0, 44100.0, 96000.0 }) {
        Room room; std::string err;
        const bool loaded = room.load(argv[1], fs, err);
        // the input (1, 1) is summed to one source as (L + R) / sqrt 2 = sqrt 2; the response has unit energy
        // per channel, so the wet energy should be 2
        const double e = loaded ? impulseEnergy(room, (int)(fs * 6), &finite) : 0;
        std::printf("%.0f Hz: loaded %d %s, wet energy %.4f (expected 2)\n", fs, (int)loaded, err.c_str(), e);
        ok = ok && loaded && std::fabs(e - 2.0) < 0.02;
    }
    {
        Room room; std::string err;
        room.load(argv[1], 48000, err);
        const double e1 = impulseEnergy(room, 48000 * 6, &finite);
        const bool bad = room.load("/no/such/file.wav", 48000, err);
        const double e2 = impulseEnergy(room, 48000 * 6, &finite);
        std::printf("missing file: loaded %d (%s), the room before stays: %d\n", (int)bad, err.c_str(), (int)(std::fabs(e1 - e2) < 1e-6));
        ok = ok && !bad && std::fabs(e1 - e2) < 1e-6;
        // several loads before the audio thread takes one: only the last is used, nothing leaks into the audio
        for (int i = 0; i < 3; ++i) room.load(argv[1], 48000, err);
        const double e3 = impulseEnergy(room, 48000 * 6, &finite);
        std::printf("three loads in a row, then audio: wet energy %.4f\n", e3);
        ok = ok && std::fabs(e3 - e1) < 1e-4;
        room.load("", 48000, err);
        std::vector<float> L(256, 0.25f), R(256, -0.5f), a(256), b(256), c(256);
        room.process(L.data(), R.data(), 256, 0.85f, a.data(), b.data(), c.data());
        const bool dry = L[17] == 0.25f && R[200] == -0.5f;
        std::printf("no room: dry signal unchanged %d\n", (int)dry);
        ok = ok && dry;
    }
    ok = ok && finite;
    std::printf("%s\n", ok ? "ROOM CHECK PASSED" : "ROOM CHECK FAILED");
    return ok ? 0 : 1;
}
