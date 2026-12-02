// Exercises the standalone's native audio (DPF's RtAudio bridge with the Opus17 patch) without a window:
// opens the default device, lists devices, switches device / rate / buffer, asks for a device that does not
// exist (must fall back), and checks that audio keeps running and the new rate is reported.
// Linux build (ALSA): see .github/workflows/build.yml
#include "DistrhoPluginInfo.h"
#include "jackbridge/JackBridge.cpp"
#include <string>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <thread>
#include <cstdlib>
#include <string>

static std::atomic<long> frames { 0 };
static std::atomic<unsigned> lastRate { 0 }, lastBuffer { 0 };
static int process(jack_nframes_t n, void*) { frames += n; return 0; }
static int srate(jack_nframes_t n, void*) { lastRate = n; return 0; }
static int bufsize(jack_nframes_t n, void*) { lastBuffer = n; return 0; }

static long runFor(double s) { const long f0 = frames; std::this_thread::sleep_for(std::chrono::duration<double>(s)); return frames - f0; }

int main() {
    using namespace DISTRHO_NAMESPACE;
    // start without a remembered choice (the file the bridge keeps it in)
    std::string dir;
    if (const char* x = std::getenv("XDG_CONFIG_HOME")) dir = x; else dir = std::string(std::getenv("HOME") ? std::getenv("HOME") : "/tmp") + "/.config";
    const std::string settings = dir + "/Opus17Test-audio.txt";
    std::remove(settings.c_str());
    jack_status_t status;
    jack_client_t* c = jackbridge_client_open("Opus17Test", JackNoStartServer, &status);
    if (!c) { printf("could not open audio (status 0x%x)\n", (unsigned)status); return 1; }
    printf("native audio: %d\n", (int)isUsingNativeAudio());
    // the plugin wrapper needs ports for the bridge to make its buffers
    jackbridge_port_register(c, "out1", JACK_DEFAULT_AUDIO_TYPE, JackPortIsOutput, 0);
    jackbridge_port_register(c, "out2", JACK_DEFAULT_AUDIO_TYPE, JackPortIsOutput, 0);
    jackbridge_set_process_callback(c, process, nullptr);
    jackbridge_set_sample_rate_callback(c, srate, nullptr);
    jackbridge_set_buffer_size_callback(c, bufsize, nullptr);
    jackbridge_activate(c);
    bool ok = true;
    // (a virtual sound server on a build machine does not always keep real time: audio must run, at any speed)
    long n = runFor(1.0);
    printf("current: [%s]  frames in 1 s: %ld\n", getCurrentAudioDevice(), n);
    ok = ok && n > 0;
    printf("devices:\n%s", getAudioDeviceList());

    // switch to the first listed device at 44.1 kHz, 256
    std::string list = getAudioDeviceList(), api, dev;
    { const size_t t1 = list.find('\t'), t2 = list.find('\t', t1 + 1); api = list.substr(0, t1); dev = list.substr(t1 + 1, t2 - t1 - 1); }
    const bool r1 = requestAudioDevice(api.c_str(), dev.c_str(), 44100, 256);
    n = runFor(1.0);
    printf("request %s / %s @ 44100, 256: %d -> [%s], rate callback %u, buffer callback %u, frames in 1 s: %ld\n",
           api.c_str(), dev.c_str(), (int)r1, getCurrentAudioDevice(), lastRate.load(), lastBuffer.load(), n);
    ok = ok && r1 && lastRate == 44100 && n > 0;

    // a device that is not there: false, the previous device runs again, the reason is reported
    const bool r2 = requestAudioDevice(api.c_str(), "No Such Device", 48000, 512);
    n = runFor(1.0);
    printf("request a missing device: %d -> [%s], frames in 1 s: %ld\n", (int)r2, getCurrentAudioDevice(), n);
    ok = ok && !r2 && n > 0 && std::string(getCurrentAudioDevice()).find("device not found") != std::string::npos;

    jackbridge_deactivate(c);
    jackbridge_client_close(c);

    // the working choice is remembered (driver, device, rate, buffer), not the one that failed
    std::string saved;
    if (FILE* f = std::fopen(settings.c_str(), "rb")) { int ch; while ((ch = std::fgetc(f)) != EOF) saved += (char)ch; std::fclose(f); }
    printf("remembered: [%s]\n", saved.c_str());
    ok = ok && saved == api + "\n" + dev + "\n44100\n256\n";
    printf("%s\n", ok ? "NATIVE AUDIO CHECK PASSED" : "NATIVE AUDIO CHECK FAILED");
    return ok ? 0 : 1;
}
