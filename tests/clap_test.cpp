// Loads the built Opus17.clap and plays it through the real plugin binary: the parameters, a chord,
// the pitch of single notes across the compass (measured on the sound), and state save / restore.
// Build: g++ -O1 -std=c++17 -Idpf/distrho/src/clap -Iengine tests/clap_test.cpp -o clap_test -ldl
// usage: clap_test build/bin/Opus17.clap [impulse response .wav]
#include "entry.h"
#include "plugin-factory.h"
#include "plugin.h"
#include "ext/params.h"
#include "ext/state.h"
#include "events.h"
#include "Voicing.h"
#include <dlfcn.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static const void* hostExt(const clap_host_t*, const char*) { return nullptr; }
static void hostNoop(const clap_host_t*) {}
static clap_host_t host = { CLAP_VERSION, nullptr, "test", "test", "", "1", hostExt, hostNoop, hostNoop, hostNoop };

struct EvList { std::vector<clap_event_midi_t> ev; };
static uint32_t inSize(const clap_input_events_t* l) { return (uint32_t)((EvList*)l->ctx)->ev.size(); }
static const clap_event_header_t* inGet(const clap_input_events_t* l, uint32_t i) { return &((EvList*)l->ctx)->ev[i].header; }
static bool outPush(const clap_output_events_t*, const clap_event_header_t*) { return true; }

struct Stream { std::string data; size_t pos = 0; };
static int64_t sWrite(const clap_ostream_t* s, const void* b, uint64_t n) { ((Stream*)s->ctx)->data.append((const char*)b, n); return (int64_t)n; }
static int64_t sRead(const clap_istream_t* s, void* b, uint64_t n) { Stream* st = (Stream*)s->ctx; uint64_t k = std::min<uint64_t>(n, st->data.size() - st->pos); memcpy(b, st->data.data() + st->pos, k); st->pos += k; return (int64_t)k; }

static constexpr double kFs = 48000;
static constexpr int kBlock = 512;

struct Host {
    const clap_plugin_t* p = nullptr;
    EvList evs;
    clap_input_events_t in { &evs, inSize, inGet };
    clap_output_events_t out { nullptr, outPush };
    float L[kBlock], R[kBlock];
    float* outs[2] = { L, R };
    clap_audio_buffer_t ob {};
    Host() { ob.data32 = outs; ob.channel_count = 2; }
    void midi(uint8_t a, uint8_t b, uint8_t c) {
        clap_event_midi_t e {}; e.header.size = sizeof(e); e.header.type = CLAP_EVENT_MIDI; e.header.space_id = CLAP_CORE_EVENT_SPACE_ID;
        e.data[0] = a; e.data[1] = b; e.data[2] = c; evs.ev.push_back(e);
    }
    // renders seconds of mono (L + R) into y
    void render(double seconds, std::vector<float>* y) {
        const int blocks = (int)(seconds * kFs / kBlock);
        for (int b = 0; b < blocks; ++b) {
            clap_process_t pr {}; pr.steady_time = -1; pr.frames_count = kBlock; pr.audio_outputs = &ob; pr.audio_outputs_count = 1;
            pr.in_events = &in; pr.out_events = &out;
            p->process(p, &pr);
            evs.ev.clear();
            if (y) for (int i = 0; i < kBlock; ++i) y->push_back(L[i] + R[i]);
        }
    }
};

// fundamental by normalised autocorrelation (the first strong peak), refined parabolically
static double pitchOf(const std::vector<float>& x, double fmin, double fmax) {
    const int n = (int)x.size();
    const int lagMin = (int)(kFs / fmax), lagMax = std::min(n / 2, (int)(kFs / fmin) + 2);
    std::vector<double> r(lagMax + 2, 0.0);
    double e0 = 0; for (int i = 0; i < n - lagMax; ++i) e0 += (double)x[i] * x[i];
    if (e0 <= 0) return 0;
    for (int lag = lagMin; lag <= lagMax + 1 && lag < (int)r.size(); ++lag) {
        double s = 0, e1 = 0;
        for (int i = 0; i < n - lagMax; ++i) { s += (double)x[i] * x[i + lag]; e1 += (double)x[i + lag] * x[i + lag]; }
        r[lag] = s / std::sqrt(e0 * e1 + 1e-30);
    }
    const double best = *std::max_element(r.begin() + lagMin, r.begin() + lagMax + 1);
    for (int lag = lagMin + 1; lag <= lagMax; ++lag)
        if (r[lag] > 0.9 * best && r[lag] >= r[lag - 1] && r[lag] >= r[lag + 1]) {
            const double a = r[lag - 1], b = r[lag], c = r[lag + 1];
            const double d = 0.5 * (a - c) / (a - 2 * b + c);
            return kFs / (lag + (std::isfinite(d) ? d : 0.0));
        }
    return 0;
}

int main(int argc, char** argv) {
    const char* path = argc > 1 ? argv[1] : "build/bin/Opus17.clap";
    void* lib = dlopen(path, RTLD_NOW);
    if (!lib) { printf("dlopen failed: %s\n", dlerror()); return 1; }
    auto entry = (const clap_plugin_entry_t*)dlsym(lib, "clap_entry");
    entry->init(path);
    auto fac = (const clap_plugin_factory_t*)entry->get_factory(CLAP_PLUGIN_FACTORY_ID);
    const clap_plugin_descriptor_t* d = fac->get_plugin_descriptor(fac, 0);
    printf("plugin: %s by %s (%s)\n", d->name, d->vendor, d->id);
    Host h;
    h.p = fac->create_plugin(fac, &host, d->id);
    h.p->init(h.p);
    auto params = (const clap_plugin_params_t*)h.p->get_extension(h.p, CLAP_EXT_PARAMS);
    const uint32_t np = params->count(h.p);
    printf("parameters: %u\n", np);
    h.p->activate(h.p, kFs, 1, kBlock);
    h.p->start_processing(h.p);

    bool ok = np == 39;

    // the blower fills the reservoir first (about 3 s), then a chord: sound, finite, not clipping
    h.render(3.0, nullptr);
    for (int k : { 48, 52, 55, 60 }) h.midi(0x90, (uint8_t)k, 100);
    std::vector<float> chord;
    h.render(3.0, &chord);
    double sum = 0, peak = 0; bool finite = true;
    for (size_t i = chord.size() / 2; i < chord.size(); ++i) { sum += chord[i] * chord[i]; peak = std::max(peak, (double)std::fabs(chord[i])); if (!std::isfinite(chord[i])) finite = false; }
    const double rms = std::sqrt(sum / (chord.size() / 2));
    printf("chord C3 E3 G3 C4: rms %.4f (%.1f dBFS), peak %.3f, finite %d\n", rms, 20 * std::log10(rms + 1e-12), peak, finite);
    ok = ok && finite && rms > 1e-3 && peak < 1.0;
    for (int k : { 48, 52, 55, 60 }) h.midi(0x80, (uint8_t)k, 0);
    h.render(2.0, nullptr);

    // single notes across the compass: pitch against equal temperament, a' = 440 Hz (the instrument's tuning at 13 C)
    printf("note   target Hz   measured Hz   cents\n");
    double worst = 0;
    for (int midi : { 36, 41, 48, 53, 57, 60, 64, 69, 72, 76, 81, 84, 88, 93, 96 }) {
        h.midi(0x90, (uint8_t)midi, 100);
        std::vector<float> y;
        h.render(2.5, &y);
        h.midi(0x80, (uint8_t)midi, 0);
        h.render(1.5, nullptr);
        const double target = 440.0 * std::pow(2.0, (midi - 69) / 12.0);
        std::vector<float> tail(y.end() - (int)kFs, y.end());
        const double f = pitchOf(tail, target / 1.5, target * 1.5);
        const double cents = f > 0 ? 1200 * std::log2(f / target) : 9999;
        printf("%4d   %9.2f   %11.2f   %+6.1f\n", midi, target, f, cents);
        worst = std::max(worst, std::fabs(cents));
    }
    // the bar: within 20 cents of the target (through the whole wind system the pipes were measured 2-8 cents flat)
    printf("largest deviation %.1f cents (limit 20)\n", worst);
    ok = ok && worst <= 20.0;

    auto state = (const clap_plugin_state_t*)h.p->get_extension(h.p, CLAP_EXT_STATE);
    Stream s; clap_ostream_t os { &s, sWrite };
    const bool saved = state->save(h.p, &os);
    clap_istream_t is { &s, sRead };
    const bool loaded = state->load(h.p, &is);
    printf("state save %d (%zu bytes), load %d\n", saved, s.data.size(), loaded);
    ok = ok && saved && loaded;

    // a state with values put in (DPF's CLAP state: key \0 value \0 ...); loads it into the plugin
    auto loadWith = [&](const std::string& key, const std::string& value) {
        Stream t; t.data = s.data;
        const std::string from = key + std::string(1, '\0') + std::string(1, '\0');
        const size_t at = t.data.find(from);
        if (at == std::string::npos) return false;
        t.data.replace(at, from.size(), key + std::string(1, '\0') + value + std::string(1, '\0'));
        clap_istream_t ts { &t, sRead };
        return state->load(h.p, &ts);
    };
    // the pitch of a' soon after it speaks (0.3-0.8 s)
    auto earlyPitch = [&](int midi) {
        h.midi(0x90, (uint8_t)midi, 100);
        std::vector<float> y; h.render(0.8, &y);
        h.midi(0x80, (uint8_t)midi, 0); h.render(1.5, nullptr);
        std::vector<float> w(y.begin() + (int)(0.3 * kFs), y.end());
        const double target = 440.0 * std::pow(2.0, (midi - 69) / 12.0);
        return pitchOf(w, target / 1.5, target * 1.5);
    };
    // a per-pipe edit through the state reaches the engine: a' with its stopper pushed 5 % further in
    const double f0 = earlyPitch(69);
    char edit[64]; std::snprintf(edit, sizeof(edit), "33 3 %.9g\n", o17::kVoicing[33].L * 0.95);
    const bool l1 = loadWith("pipes", edit);
    const double f1 = earlyPitch(69);
    const bool l2 = loadWith("pipes", "");
    const double f2 = earlyPitch(69);
    printf("a' stopper 5 %% further in (state 'pipes'): loaded %d, %.2f Hz -> %.2f Hz (%+.0f cents); restored %d: %.2f Hz\n",
           (int)l1, f0, f1, 1200 * std::log2(f1 / f0), (int)l2, f2);
    ok = ok && l1 && l2 && 1200 * std::log2(f1 / f0) > 40 && std::fabs(1200 * std::log2(f2 / f0)) < 15;

    // the room through the state: a note's tail after release, without and with an impulse response
    if (argc > 2) {
        auto tailEnergy = [&]() {
            h.midi(0x90, 57, 100); h.render(1.0, nullptr); h.midi(0x80, 57, 0);
            std::vector<float> y; h.render(1.0, &y); h.render(2.0, nullptr);
            double e = 0; for (size_t i = (size_t)(0.3 * kFs); i < y.size(); ++i) e += (double)y[i] * y[i];
            return 10 * std::log10(e + 1e-20);
        };
        const double dry = tailEnergy();
        const bool l3 = loadWith("ir", argv[2]);
        const double wet = tailEnergy();
        printf("room (state 'ir' = %s): loaded %d, tail 0.3-1 s after release %.1f dB dry, %.1f dB with the room\n", argv[2], (int)l3, dry, wet);
        ok = ok && l3 && wet > dry + 20;
    }

    h.p->stop_processing(h.p); h.p->deactivate(h.p); h.p->destroy(h.p); entry->deinit();
    printf("%s\n", ok ? "CLAP CHECK PASSED" : "CLAP CHECK FAILED");
    return ok ? 0 : 1;
}
