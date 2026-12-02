// Opus 17 - physically modelled pipe organ
// Parameters and states shared by the plugin (DSP) and its interface.
#pragma once

#include "Organ.h"
#include "Voicing.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <string>

namespace o17 {

enum ParamId {
    // host-automatable controls
    kParamStop = 0, kParamBlower, kParamVolume, kParamRoom, kParamTemp, kParamWind,
    kNumInputParams,
    // meters, written by the audio thread
    kOutBlower = kNumInputParams, kOutReservoir, kOutRise, kOutChest, kOutLoad, kOutActive,
    kOutKeys0, kOutKeys1, kOutKeys2,          // pipes with wind: 21 keys per value, as bits
    kOutSlot0,                                // kSlots x (key, groove Pa, foot Pa, jet m/s); key -1 = empty
    kNumParams = kOutSlot0 + 4 * 6
};
constexpr int kSlots = 6;
constexpr int kOutFirst = kNumInputParams;

enum ParamType { kPFloat, kPBool, kPOutput };
struct ParamInfo { const char* name; const char* symbol; const char* unit; float min, max, def; ParamType type; };

inline const ParamInfo& paramInfo(int i) {
    static ParamInfo table[kNumParams];
    static bool init = false;
    if (!init) {
        table[kParamStop]     = { "Gedackt 8'", "stop", "", 0.f, 1.f, 1.f, kPBool };
        table[kParamBlower]   = { "Blower", "blower", "", 0.f, 1.f, 1.f, kPBool };
        table[kParamVolume]   = { "Volume", "volume", "dB", -40.f, 12.f, 0.f, kPFloat };
        table[kParamRoom]     = { "Room", "room", "", 0.f, 1.f, 0.85f, kPFloat };
        table[kParamTemp]     = { "Air temperature", "temp", "C", 0.f, 30.f, 13.f, kPFloat };
        table[kParamWind]     = { "Wind pressure", "wind", "Pa", 250.f, 900.f, 550.f, kPFloat };
        table[kOutBlower]     = { "Blower speed", "out_blower", "", 0.f, 1.f, 0.f, kPOutput };
        table[kOutReservoir]  = { "Reservoir", "out_reservoir", "Pa", 0.f, 1200.f, 0.f, kPOutput };
        table[kOutRise]       = { "Reservoir rise", "out_rise", "m", 0.f, 0.2f, 0.f, kPOutput };
        table[kOutChest]      = { "Pallet box", "out_chest", "Pa", 0.f, 1200.f, 0.f, kPOutput };
        table[kOutLoad]       = { "Engine load", "out_load", "", 0.f, 4.f, 0.f, kPOutput };
        table[kOutActive]     = { "Pipes speaking", "out_active", "", 0.f, 61.f, 0.f, kPOutput };
        table[kOutKeys0]      = { "Keys 1-21", "out_keys0", "", 0.f, 2097151.f, 0.f, kPOutput };
        table[kOutKeys1]      = { "Keys 22-42", "out_keys1", "", 0.f, 2097151.f, 0.f, kPOutput };
        table[kOutKeys2]      = { "Keys 43-61", "out_keys2", "", 0.f, 2097151.f, 0.f, kPOutput };
        static char names[kSlots * 4][32], syms[kSlots * 4][32];
        static const char* const what[4] = { "key", "groove", "foot", "jet" };
        static const char* const units[4] = { "", "Pa", "Pa", "m/s" };
        static const float maxv[4] = { 60.f, 1200.f, 1200.f, 60.f };
        for (int s = 0; s < kSlots; ++s)
            for (int k = 0; k < 4; ++k) {
                const int i = s * 4 + k;
                std::snprintf(names[i], sizeof(names[i]), "Pipe %d %s", s + 1, what[k]);
                std::snprintf(syms[i], sizeof(syms[i]), "out_pipe%d_%s", s + 1, what[k]);
                table[kOutSlot0 + i] = { names[i], syms[i], units[k], k == 0 ? -1.f : 0.f, maxv[k], k == 0 ? -1.f : 0.f, kPOutput };
            }
        init = true;
    }
    return table[i];
}

// ---- states: per-pipe parts, the stop's calibration and the room's impulse response
enum StateId { kStatePipes = 0, kStateCalibration, kStateIr, kNumStates };
static const char* const kStateKeys[kNumStates] = { "pipes", "calibration", "ir" };

enum PartField { fCutup = 0, fFlueH, fToeD, fL, fY0, kNumPartFields };
enum CalField { cGrowth = 0, cPhase, cWallX, cNoise, kNumCalFields };

// The stop as voiced: engine/Voicing.h, with the jet growth the voicing was done at (0.35)
inline double partDefault(int note, int field) {
    const NoteVoicing& v = kVoicing[note];
    switch (field) {
        case fCutup: return v.cutup; case fFlueH: return v.flueH; case fToeD: return v.toeD;
        case fL: return v.L; case fY0: return v.y0; default: return 0;
    }
}
inline double calDefault(int field) {
    const StopCalibration c;
    switch (field) {
        case cGrowth: return 0.35; case cPhase: return c.phaseSpeed; case cWallX: return c.wallX; case cNoise: return c.noise;
        default: return 0;
    }
}

struct VoicingTable {
    double part[kNotes][kNumPartFields];
    double cal[kNumCalFields];
    void setDefaults() {
        for (int n = 0; n < kNotes; ++n) for (int f = 0; f < kNumPartFields; ++f) part[n][f] = partDefault(n, f);
        for (int f = 0; f < kNumCalFields; ++f) cal[f] = calDefault(f);
    }
};

// Text form of the edits (only values that differ from the voicing are written):
//   pipes:        "<key 0-60> <field 0-4> <value in SI units>" per line
//   calibration:  "<field 0-3> <value>" per line
inline std::string serializePipes(const VoicingTable& t) {
    std::string s; char b[96];
    for (int n = 0; n < kNotes; ++n)
        for (int f = 0; f < kNumPartFields; ++f)
            if (t.part[n][f] != partDefault(n, f)) { std::snprintf(b, sizeof(b), "%d %d %.9g\n", n, f, t.part[n][f]); s += b; }
    return s;
}
inline std::string serializeCal(const VoicingTable& t) {
    std::string s; char b[64];
    for (int f = 0; f < kNumCalFields; ++f)
        if (t.cal[f] != calDefault(f)) { std::snprintf(b, sizeof(b), "%d %.9g\n", f, t.cal[f]); s += b; }
    return s;
}
inline void parsePipes(const char* text, VoicingTable& t) {
    for (int n = 0; n < kNotes; ++n) for (int f = 0; f < kNumPartFields; ++f) t.part[n][f] = partDefault(n, f);
    std::istringstream in(text ? text : "");
    int n, f; double v;
    while (in >> n >> f >> v)
        if (n >= 0 && n < kNotes && f >= 0 && f < kNumPartFields && std::isfinite(v)) t.part[n][f] = v;
}
inline void parseCal(const char* text, VoicingTable& t) {
    for (int f = 0; f < kNumCalFields; ++f) t.cal[f] = calDefault(f);
    std::istringstream in(text ? text : "");
    int f; double v;
    while (in >> f >> v)
        if (f >= 0 && f < kNumCalFields && std::isfinite(v)) t.cal[f] = v;
}

inline std::string noteName(int note) {
    static const char* n[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const int midi = note + kLowestMidi;
    return std::string(n[midi % 12]) + std::to_string(midi / 12 - 1);
}

} // namespace o17
