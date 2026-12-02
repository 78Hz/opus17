# Opus 17

A physically modelled pipe organ. No samples: every sound is computed from the wind, the pipe and the air.

**Current build: one manual (61 keys, C–c''''), one stop: Gedackt 8'.** CLAP, VST3, LV2 and a standalone program for Windows (x64), macOS and Linux. The standalone program plays through ASIO or WASAPI on Windows.

**Download the newest Windows build:** [Opus17-windows-x64.zip](https://github.com/78Hz/opus17/releases/latest/download/Opus17-windows-x64.zip). Every push to `main` builds it (see *Building*); the [releases page](https://github.com/78Hz/opus17/releases) also has macOS and Linux.

## Installing (Windows)

Unzip, then:

- **Standalone:** run `Opus17.exe`. Choose the audio driver (ASIO or WASAPI), the device, the sample rate and the buffer on the **AUDIO** page. The choice is kept in `%APPDATA%\Opus17-audio.txt` for the next start. It opens every MIDI input it finds when it starts; for a keyboard plugged in later, press OPEN MIDI INPUTS AGAIN on the AUDIO page. The keys on screen can be played with the mouse.
- **VST3:** copy the `Opus17.vst3` folder to `C:\Program Files\Common Files\VST3`.
- **CLAP:** copy `Opus17.clap` to `C:\Program Files\Common Files\CLAP`.

The files are not code-signed, so Windows may warn before the program first runs.

## The interface

- **CONSOLE**: the draw stop, the blower, volume, room, wind pressure (the reservoir's weights) and air temperature, with the wind at a glance.
- **WIND**: blower, reservoir, top board and pallet box live, the pallet box pressure over the last 4 s, and the groove, foot and jet of each pipe that has wind.
- **WORKSHOP**: every physical part of each pipe (cut-up, flue height, toe hole, stopper position, upper lip offset) and the stop's calibration, each with where its value comes from. Edits are saved with the project.
- **ROOM**: an impulse response loaded from a WAV file, for example `lyd3_000_ortf_48k.wav` (St Andrew's Church, Lyddington) from the [OpenAIR library](https://www.openair.hosted.york.ac.uk/). Without one the organ is heard dry.
- **AUDIO** (standalone only): driver, device, sample rate and buffer.

## What is modelled

- **Wind**: blower, weighted reservoir (the weights set the wind pressure), trunk, pallet box, a pallet and groove for every key, toe hole and foot chamber of every pipe. Pipes share the wind: big chords and switching the blower off affect the pitch and tone as in a real organ.
- **Pipe**: stopped wooden pipe. Bore with boundary-layer losses, mouth with its end correction and radiation, jet from the flue to the upper lip, jet drive and vortex loss at the mouth, jet noise.
- **Air**: temperature and humidity set the speed of sound, so the organ goes sharp in warm air.
- **Room**: convolution with the impulse response from the Room page. The organ's two channels are summed into the one source position the response was measured from.

## Where the numbers come from

| Part | Source |
|---|---|
| Pipe widths (C 124.1 mm, c° 72.2 mm) | Töpfer, *Lehrbuch der Orgelbaukunst* (1855), §205.3; continued at the same ratio above c° (our extrapolation) |
| Cut-up ¼–⅓ of mouth width | Töpfer §§986, 995, 1005 |
| Mouth end correction | Ingerslev & Frobenius (1947), as given by Fletcher (1976) |
| Wall losses (× 1.3 of smooth-wall theory) | Rucz, Esteve Fontestad, Angster, Miklós, *Acta Acustica* 9, 10 (2025) |
| Jet spreading and wave speed | Sutton & Elliott (1990), measured on an organ-pipe jet |
| Jet growth vs frequency | Our solution of the Rayleigh equation for the Bickley jet, **scaled by 0.35 (calibrated)** |
| Jet drive | Elder / Fletcher (1976) |
| Flue height, toe hole, stopper position | Voiced and tuned per pipe by `tools/voicer` |
| Blower, reservoir, chest, groove, foot sizes | Not yet sourced: shown as such in the Workshop |

The jet growth cannot yet be predicted from geometry for organ pipes; it is calibrated once for the stop. Everything a builder can measure or adjust is a physical part, editable in the Workshop.

## Known problems

- **The wind becomes unstable once the reservoir is full.** When the reservoir's top board reaches the top of its travel (about 4 s after the blower starts), playing a note sets the pallet box pressure oscillating, and the swing grows. With one key held, the pressure goes from a steady 550 Pa to a swing of roughly 160–930 Pa within about five seconds. The pitch and loudness swing with it. The WIND page shows this on its pressure graph. Before the reservoir fills, the pipes are within about 7 cents of their targets. Played after it is full, single notes measured up to about 40 cents sharp, and one (c''') measured about 240 cents off, by the build check below. This is in the wind model (`engine/Physics.h`, class `Wind`), not in the plugin.
- A chord held while the blower is still filling the reservoir sounds much louder than the same chord afterwards.

## Building

Needs CMake, a C++17 compiler and Git (the DPF patch is applied at configure time). On Linux, the X11/OpenGL development packages, plus ALSA and PulseAudio for the standalone program's audio.

```
git clone --recursive https://github.com/78Hz/opus17
cmake -S opus17 -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

The plugins and the program are in `build/bin`. On Windows, build with MinGW (MSYS2 UCRT64), as `.github/workflows/build.yml` does. ASIO is built into the Windows standalone (option `O17_ASIO`, on by default).

GitHub Actions builds every push to `main` for Windows, macOS and Linux and puts the zips on the release named "latest build". The Linux build also runs the checks in `tests/` (the room; the built CLAP played through, including the pitch of single notes; the standalone's audio device handling on a virtual sound server), and compares the ASIO SDK files with the SDK downloaded from Steinberg. The zips are published even when a check fails; a versioned release is made only when all pass.

`tools/voicer.cpp` voices and tunes the rank and writes `engine/Voicing.h`; `tools/bench.cpp` and `tools/render.cpp` measure and render the engine without a plugin.

## Licences

Opus 17 is free software under the **GNU General Public License, version 3** (`LICENSE`). The Windows standalone program contains the Steinberg ASIO SDK, which Steinberg offers under GPLv3 (or a proprietary licence); it is used here under GPLv3.

Built with:
- [DPF](https://github.com/DISTRHO/DPF) (ISC licence), with a local patch (`patches/dpf-native-audio-devices.patch`): choosing the standalone's driver and device, and ASIO on Windows. DPF includes RtAudio and RtMidi by Gary P. Scavone (MIT-style licences).
- [PFFFT](https://github.com/marton78/pffft) (BSD-style licence), `third_party/pffft`.
- Steinberg ASIO SDK 2.3.4 (GPLv3 option): the host files only, `third_party/asiosdk`. They were taken from a copy on GitHub (jcelerier/asio-2, commit `496a076`, "initial commit of version 2.3.4"), because steinberg.net could not be reached when they were added. That copy differed from Steinberg's files only in line endings (LF for CRLF), which were restored. `tools/check_asiosdk.py` compares the files byte for byte with Steinberg's `ASIO-SDK_2.3.4_2025-10-15.zip` (downloaded from steinberg.net by every build).
- IASIOThiscallResolver (public domain; from RtAudio 5.1.0), `third_party/iasiothiscallresolver`.
- IBM Plex Sans Condensed (SIL Open Font License 1.1), `resources/OFL-IBMPlexSansCondensed.txt`.
- The convolver (`plugin/Convolver.hpp`), WAV reader (`plugin/Wav.hpp`) and interface style come from 78Hz/pipe.

ASIO is a trademark of Steinberg Media Technologies GmbH.
