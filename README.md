# Opus 17

A physically modelled pipe organ. No samples: every sound is computed from the wind, the pipe and the air.

**Current build: one manual (61 keys, C–c''''), one stop: Gedackt 8'.** VST3 and standalone, Windows x64.

## What is modelled

- **Wind**: blower, weighted reservoir (the weights set the wind pressure), trunk, pallet box, a pallet and groove for every key, toe hole and foot chamber of every pipe. Pipes share the wind: big chords and switching the blower off affect the pitch and tone as in a real organ.
- **Pipe**: stopped wooden pipe. Bore with boundary-layer losses, mouth with its end correction and radiation, jet from the flue to the upper lip, jet drive and vortex loss at the mouth, jet noise.
- **Air**: temperature and humidity set the speed of sound, so the organ goes sharp in warm air.
- **Room**: convolution with an impulse response loaded on the Room page.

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

## Building

```
cmake -B build
cmake --build build --config Release --target Opus17_VST3 Opus17_Standalone
```

JUCE 8 is fetched by CMake (JUCE is dual-licensed AGPLv3 / commercial). Windows builds are produced by GitHub Actions on every push to `main` (artifact `Opus17-windows-x64`).

`tools/voicer.cpp` voices and tunes the rank and writes `engine/Voicing.h`.
