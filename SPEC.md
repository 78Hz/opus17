# Opus 17 — Specification

Status: **draft for approval** (phase 1). Nothing here is built yet. Where a value is an assumption rather than a sourced fact it is marked **ASSUMPTION**, with what would settle it.

Opus 17 is a physically modelled pipe organ of two manuals and pedal, inspired by Pasi Opus 14 (St. Cecilia Cathedral, Omaha, 2003). It borrows Opus 14's scales, wind pressure and voicing style, but it is a new, smaller instrument and need not sound like Opus 14.

---

## 1. Principles (binding)

These rules decide every design question that follows. A change that breaks one is a defect, however good it sounds.

### 1.1 The sound comes from the wind

Every pipe speaks because air flows from the blower to its foot and its exciter (jet or reed) and body oscillate together. Pitch, loudness, tone, speech and dying away are what that oscillation does. Nothing after the pipe changes its pitch, level or tone, except the swell box and the room, which are physical too.

### 1.2 What may be adjusted, and how

A pipe may only be changed in ways a builder, voicer or tuner could change a real one. Each such adjustment:

1. is a **modelled physical part or dimension** (cut-up, flue width, toe hole, languid height, ears, beard, nicking, tuning slide, stopper position, reed tongue curvature, tuning wire, and so on);
2. is **stored as a physical value** (millimetres, angles, positions), never as an internal coefficient;
3. is **set offline** by the voicing and tuning procedure (section 7), from criteria a voicer would use, within the range real builders use;
4. is **editable later** through the Workshop, beyond builder practice if wished; outside the range the model was validated in, the interface says so rather than refusing.

Allowed besides: fixing **numerical** error at its source (reducing it, not compensating its effect), and **adding missing physics** from a published source, applied to a whole family of pipes, never to one pipe.

Not allowed:

- any gain, pitch or tone correction after the pipe;
- any correction made while the organ plays (no live tuner);
- gates, thresholds or limits that do not come from the physics;
- constants outside their published ranges, or fitted to the limit of a search;
- choosing random seeds, or retrying, until a pipe passes.

### 1.3 When a pipe fails

1. Find the cause: numerical error, voicing out of range, or missing physics.
2. Fix it at the root under 1.2, recording the source next to the change.
3. If a family still cannot pass within the real-time budget, stop and report with the evidence. No patch.

### 1.4 An instrument is a file

Opus 17 is one instrument description (section 9): stoplist, scales, voicing, tuning, wind system and layout, all in physical units. The engine builds pipes from it in milliseconds, off the audio thread, so any value can be edited and heard. Nothing about Opus 17 is compiled into the engine.

---

## 2. The instrument

### 2.1 Compass and divisions

| | Compass | Keys |
|---|---|---|
| Manual I — Great (Hauptwerk) | C–a³ | 58 |
| Manual II — Swell (enclosed) | C–a³ | 58 |
| Pedal | C–f¹ (flat, parallel) | 30 |

Pitch: a¹ = 440 Hz in equal temperament, at the tuning conditions (section 7.4). Mutations and mixture ranks are tuned pure against their unison (editable).

### 2.2 Stoplist

Every stop takes its scales from the Opus 14 sheet named in the last column (Pasi Organ Builders, *Flue Pipes* and *Reed Pipes*; checked against Vogt, DMA document, 2010, App. 3). The transcriptions in the OpusXIV repository (`data/opus14/`) are reused.

**Great (I)**

| Stop | Construction | Opus 14 source |
|---|---|---|
| Praestant 8' | open cylindrical, metal | HW Octave 8' |
| Rohrflöte 8' | chimney flute | HW Rohrflöte 8' |
| Salicional 8' | narrow open, toe-regulated | HW Salicional 8' |
| Octave 4' | open cylindrical | HW Octave 4' |
| Spitzflöte 4' | open conical | HW Spitzflöte 4' |
| Quinte 2⅔' | open cylindrical | HW Quinte 2⅔' |
| Superoctave 2' | open cylindrical | HW Superoctave 2' |
| Mixture IV | 4 ranks, open cylindrical | HW Mixture 1' IV (scales and composition) |
| Trumpet 8' | conical reed, German shallot | HW Trumpet 8' |

**Swell (II), enclosed**

| Stop | Construction | Opus 14 source |
|---|---|---|
| Gedeckt 8' | stopped | OW Gedeckt 8' |
| Gamba 8' | narrow open, toe holes, roller beards | UW Gamba 8' |
| Voix céleste 8' | as Gamba, from c⁰, tuned sharp | UW Celeste 8' |
| Flûte harmonique 8' | open, overblowing from c² | UW Harmonic Flute 8' |
| Principal 4' | open cylindrical | UW Principal 4' |
| Rohrflöte 4' | chimney flute; open tapered from c♯³ | OW Rohrflöte 4' |
| Nazard 2⅔' | open cylindrical, wide | UW Nazard 2⅔' |
| Octavin 2' | open, overblowing from c⁰ | UW Octavin 2' |
| Tierce 1⅗' | open cylindrical, wide | UW Tierce 1⅗' |
| Trompette 8' | conical reed, French open shallot | UW Trompette 8' |
| Oboe 8' | reed, narrow cone with bell | UW Oboe 8' |
| Vox humana 8' | reed, short compound resonator | HW Vox Humana 8' |
| Tremulant | on the Swell wind | — |

**Pedal**

| Stop | Construction | Opus 14 source |
|---|---|---|
| Subbass 16' | stopped wood | Ped Subbass 16' |
| Praestant 16' | open wood; Haskell basses C–B (4.4) | Ped Praestant 16' |
| Octave 8' | open cylindrical, metal | Ped Octave 8' |
| Gedeckt 8' | stopped | Ped Gedeckt 8' |
| Choralbass 4' | open cylindrical | Ped Octave 4' |
| Posaune 16' | conical reed | Ped Posaune 16' |

**Couplers:** II/I, I/P, II/P. **Combination pistons:** 8 general, plus Set and General Cancel.

27 speaking stops and the Tremulant; 30 ranks; **1 560 pipes**.

### 2.3 Layout in the case

Each pipe has a position (metres) in the case: chests and their height, C side and C♯ side, front or back. Positions set the pipe's air temperature (7.5), its place in the stereo image and its path to the room. **ASSUMPTION:** a conventional layout — Great at impost height in the centre, Swell box above it, Pedal at the sides on the floor; to be drawn in phase 2 and editable.

---

## 3. The wind system

Everything is modelled as lumped acoustic elements (volumes, orifices, inertances, valves and moving masses), in SI units.

### 3.1 Parts

| Part | Model | Physical controls |
|---|---|---|
| Blower | centrifugal fan: pressure–flow curve scaled by rotor speed squared; motor with rotor inertia (spin-up and coast-down) | rated pressure and flow, coast-down time, on/off |
| Reservoir | two wedge bellows, each a hinged top plate loaded with weights or springs; plate mass and hinge give real dynamics (bounce, "bloom" as the wedge closes — Vogt ch. 3); inlet valve opened as the plate falls | plate size, load, spring rate, inlet valve size, leakage |
| Trunks | inertance and compliance per segment, from length and cross-section | length, diameter |
| Regulators (optional, one per division) | spring- or weight-loaded valve and floating top | installed or not, load, valve size |
| Tremulant (Swell) | a beating valve on the Swell trunk with its own mass, spring and exhaust (vent perdu) or closed (doux) | type, speed, depth |
| Chest | wind box volume under the pallets | volume |
| Pallet and groove (per key) | pallet orifice in series with the laminar leather seal (as OpusXIV), groove volume; pallets sized to their pipes by Pykett's rule | pallet length and lift, groove size |
| Slider, passage, toe hole | orifice and passage inertance from groove to pipe foot (Dickson's board thicknesses) | toe-hole diameter |
| Pipe foot | volume between toe and flue | from the pipe's own geometry |

Opus 14 is voiced on 79 mm (775 Pa) of flexible wind from weighted wedge bellows (Vogt ch. 3). Opus 17 uses the same pressure and the same style by default; regulators are optional parts for steadier wind.

### 3.2 How it is solved

- The network from blower to grooves is stiff, so it is integrated implicitly at a **wind rate of fs/8** (6 kHz at 48 kHz): fast enough for groove and trunk resonances and the tremulant, at a fraction of the cost of solving it every sample.
- Each pipe's **foot** is solved at audio rate inside the pipe, fed by its groove's pressure interpolated from the wind rate. The jet's flow (mean and acoustic) is drawn from the foot, so the foot ripples as in a real pipe.
- Pipes give back to their groove the flow they actually drew over each wind step, so pipes sharing a groove and a chest really share wind. **Approximation:** the acoustic flow above about 3 kHz is not passed back to the groove; the passage inertance (OpusXIV: Dickson's bores) makes the groove deaf to it. To be confirmed numerically in phase 2.

### 3.3 What must emerge

- Big chords draw the wind down; the chest sags and recovers through the reservoir's dynamics.
- **Blower off:** the rotor coasts down; the reservoir plays on until it empties, steadily with weights and falling with springs; then pressure collapses, and pipes go flat, dull and breathy and stop one by one (Pykett: falling towards a semitone flat before speech ceases).
- **Blower on with keys held:** pipes start flat and quiet and come up into tune as the pressure rises.

---

## 4. Flue pipes

### 4.1 Body

The body's acoustics come from its geometry by transmission-line theory, reused from OpusXIV (`Resonator.hpp`): lossy cylinders and cones (Keefe 1984), unflanged open ends (Levine & Schwinger), chimneys, stoppers, harmonic-flute holes, wood walls; rectangular wood pipes by equivalent area.

In real time the body is a **digital waveguide**: a delay line for the round trip plus a low-order filter for losses, radiation and end corrections, fitted to the body's reflection function from the transmission-line model. The fit must place the first four resonances within **0.3 cent** and their Q within **5 %** of the transmission-line model, up to 8 kHz; this is checked for every pipe when it is built. (OpusXIV used a sum of up to 24 resonant modes with a modal truncation; a waveguide is cheaper and keeps the delay explicit, which is what pitch depends on.)

### 4.2 Jet and mouth

The jet-drive model (Verge et al. 1997; Fabre & Hirschberg 2000; Auvray, Fabre & Lagrée 2012), as in OpusXIV but without its fitted constants:

- jet speed from foot pressure by Bernoulli, with windway friction and the inertia of the air in the windway (Verge 1995);
- transverse disturbances carried to the lip at a convection speed that is a fraction of the jet speed, and amplified on the way;
- flow split at the upper lip by the jet's position against the lip (a smooth profile across the jet's half-width), giving the jet-drive pressure across the mouth;
- vortex-shedding loss at the lip (Fabre et al. 1996);
- turbulence noise as a dipole at the lip, with the jet's Reynolds number deciding how much (Verge 1995).

The jet's constants (convection ratio, growth rate, source spacing, vortex contraction) are **taken from the literature and held fixed for all flues**; their published ranges are tabulated in the code with sources. Choosing a value within its range is part of the phase-3 validation and is the same for every pipe.

### 4.3 Voicing parts modelled

| Part | Effect in the model |
|---|---|
| Cut-up | mouth height: jet travel, mouth impedance |
| Flue width | jet thickness and flow |
| Languid height / lip setting | jet offset from the lip |
| Toe hole | foot pressure, therefore loudness and speed |
| Ears | mouth end correction |
| Roller beard | **simplified**: mouth end correction and the jet's outward excursion; source to be found in phase 3 |
| Nicking | **simplified**: more turbulence and less jet-wave growth (softer, steadier speech, less chiff); the effect is real but the model is qualitative |
| Tuning slide / stopper / cone | body length at the top |

### 4.4 Special constructions

- **Harmonic flutes** (Flûte harmonique from c², Octavin from c⁰): body of double length with a small hole near the middle. Speaking on the second mode must emerge from the geometry and wind, not be forced. **ASSUMPTION:** hole size and position, which Opus 14's sheets do not give; standard practice, to be sourced.
- **Celeste:** a Gamba rank of its own, tuned sharp by its slide. Default about +6 cents (≈ 1 beat per second at c¹), editable.
- **Rohrflöte 4' above c♯³:** open tapered, as Opus 14's note says.
- **Haskell basses** (Pedal Praestant 16', C–B; full length from c⁰): an open pipe with a narrower inner tube, closed at its top and open at its bottom, hanging inside its upper end (Haskell's patent, 1910; Pykett, *Helpers and Haskells*, 2022). The pipe speaks as an open pipe about as long as the main pipe plus the inner tube, at about half the height, with a stronger 2nd harmonic and more upper harmonics than a full-length pipe. Modelled in the transmission line as a branch: below the inner tube's mouth the bore splits into the annulus (open at the top) and the inner tube (closed at the top). Lowest octave only, as is common practice where height is short; Opus 14's sheet marks the rank "Wood Haskell" but gives no inner-tube dimensions or extent.
  - **ASSUMPTION:** inner-tube area equal to the annulus area and its top projecting slightly above the main pipe (the patent's rules); the inner-tube length chosen so the main pipe stands at the case height of the layout (2.3). Inner-tube length, area and the tuning sleeve at its foot are voicing parts (1.2).
  - **Validation first:** the model must reproduce Pykett's measured pipe (*Experiments on a Haskell organ pipe*, 2022): main pipe 1 293 × 49 mm speaking 120.2 Hz alone and 100.0 Hz with a 303 × 32 mm inner tube, and its 2nd harmonic rising by at least 10 dB relative to the fundamental.

---

## 5. Reed pipes

### 5.1 Model

- **Tongue:** a brass cantilever, clamped at the wedge, free length set by the **tuning wire**. Its own frequency follows beam theory (f₁ = (1.875²/2π)·(t/L²)·√(E/12ρ)) from the tongue thickness on the sheet; its **curvature** (the voicer's main control) sets its rest opening and how it rolls onto the shallot. Damping as measured on free brass tongues (Q ≈ 110–220; median 130, used in OpusXIV).
- **Beating:** the tongue closes progressively onto the shallot face (a rolling contact), so the opening shrinks smoothly; the contact is inelastic.
- **Flow** through the opening by Bernoulli with flow separation (Hirschberg et al.), plus the flow swept by the moving tongue.
- **Shallot and boot:** shallot as a short tube with its opening (German: closed, tapered, triangular opening; French: open); boot volume fed through the toe hole.
- **Resonator:** transmission-line model of the sheet's geometry (cones, cylinders, the Oboe's bell, the Vox humana's compound shape), realised as a waveguide as for flues.

### 5.2 Voicing parts modelled

Tongue thickness (from the sheet), width, curvature, tuning-wire position, shallot opening, toe hole, resonator length (slot or cut) — all editable.

**ASSUMPTION:** tongue widths and curvatures are not on the sheets; they are designed in phase 4 from tongue mechanics so that each tongue speaks at its pitch on its resonator, and recorded as design values.

---

## 6. Sound out of the pipes

- Each flue pipe radiates from its **mouth** and its **top** (or chimney); a reed from its resonator's bell. Each source is placed at its pipe's position (2.3).
- **Swell box:** the Swell's sources pass through an enclosure with shutters; the shutter opening sets an aperture whose transmission falls with frequency. **Simplified model** (a filter derived from the aperture area and box absorption); source to be found.
- **Room:** convolution with measured impulse responses, reusing OpusXIV's convolution engine and IR preparation. Default room: **St Andrew's Church, Lyndhurst** (OpenAIR, Damian T. Murphy, CC BY 4.0), a parish church of a size that suits a two-manual organ. **Custom IRs:** WAV, mono, stereo or first-order B-format (FuMa or AmbiX).
- Output: stereo. A dry output is available for testing.

---

## 7. Voicing and tuning (the workshop, offline)

### 7.1 Rank first, then pipes

As a voicer works: the rank is set from its scale sheet (diameters, cut-ups, languids, toe holes, mouth widths); flue widths start from Ising's rule (Ising 1971), as a starting point only. Then each pipe is voiced.

### 7.2 Voicing a pipe

A deterministic search over the pipe's physical controls (7.1 and 4.3 / 5.2), within builder ranges, for a pipe that:

- speaks on its intended mode, promptly, at its rank's level;
- has its family's character (section 10.3);
- keeps working with margin: the same register and steady pitch across ±15 % wind, slow and fast pallets, and several noise seeds — the middle of the range where it works, not its edge.

### 7.3 Regulation

Loudness across each rank follows a smooth regulation curve, reached through toe holes and flue widths only. Balance between stops is a voicing decision made the same way. No output gains.

### 7.4 Tuning

Each pipe's tuning device (slide, stopper, cone, reed wire) is set once, at the **tuning conditions**: 79 mm wind, all its other stops off, air at **18 °C**, 50 % humidity, 101.325 kPa. It is then left alone.

### 7.5 The air (realistic, not a pitch knob)

The air's temperature, humidity and pressure set the speed of sound, density and viscosity (reusing OpusXIV's air model). Flue pipes follow the speed of sound (about **+3 cents per °C**); reeds, ruled by their tongues, much less — so in a cold church flues and reeds drift apart, as in real organs. Air temperature is a control, defaulting to the tuning conditions. **ASSUMPTION:** a vertical temperature gradient in the case (warm air rising, so high pipes run slightly sharp), default on at a small value to be sourced in phase 2.

---

## 8. Real-time engine

- **Every pipe exists:** all 1 560 pipes are allocated when the instrument loads; only sounding pipes are computed. No voice stealing ever.
- **Pipes are cheap:** a waveguide, a foot, a jet or tongue — of the order of 50 operations per sample. Oversampling only for the few treble pipes whose round trip is too short to resolve at the host rate, decided per pipe when it is built.
- **Threads:** pipes are independent within a wind step once their groove pressures are known, so they run in parallel across cores, grouped by chest.
- **Budget:** full organ with couplers, a ten-note chord and two pedal notes (about 350 pipes), in under **40 % of a four-core 2020-class PC** at 48 kHz, 256-sample buffers. Measured in CI on every change.
- **Deterministic:** the same input gives the same output on the same platform.
- **Safe:** no allocation, locking or file access on the audio thread; denormals flushed; any instability in the numerics (as opposed to the physics) is a defect.
- Rebuilding one pipe takes milliseconds; a rank rebuilds in the background and swaps in at a block boundary.

---

## 9. The instrument file

One human-readable text file (**TOML**) per instrument, containing:

- the air at tuning conditions and the case layout;
- the wind system: every part in 3.1 with its dimensions;
- divisions, chests, stops, ranks, couplers;
- each rank's scale sheet (values at the printed notes, interpolated as a builder does), mixture compositions;
- each pipe's voicing and tuning values, written by the offline voicer, editable by hand or in the Workshop.

Opus 17 is the first such file. Presets (stop combinations, room, air) are separate small files.

---

## 10. Acceptance criteria

All checks are made **on the sound**, on a **freshly started engine**, in **registrations** (not only single stops), at 44.1, 48 and 96 kHz. They run in CI.

### 10.1 Every pipe

| Check | Criterion |
|---|---|
| Tuned | at the tuning conditions, measured over the first 100–400 ms after speech: within **1 cent** (flues), **2 cents** (reeds) |
| Holds | over a 6 s hold, no window more than 1 cent from its mean (no tremulant) |
| Register | speaks its intended mode for ±15 % wind, pallets of 2–60 ms, five noise seeds |
| Repeatable | across five noise seeds: pitch within 0.5 cent, level within 0.5 dB |
| Wind sensitivity | ±10 % wind moves the pitch by a few cents in the physical direction, not by tens. **ASSUMPTION:** the exact band is to be sourced from measurements in phase 3 before it is enforced |
| Failing wind | as wind falls, pitch falls steadily and the pipe stops within about a semitone (Pykett) |
| Speech | within 1.5 × the attack time of the reference recordings for its family and pitch (see 10.3), and on its own note from the start |
| With other stops | drawing every other stop of its division changes its pitch by less than **3 cents** |
| Numerically safe | no NaN, no overflow, no clicks: also under random settings of every physical control across its extended range (fuzzing) |

### 10.2 Every rank

- Level within **±1.5 dB** of its regulation curve; brightness even along the rank.
- No pipe silent, none in the wrong register.

### 10.3 Every stop has its own, correct character

Measured at C, c⁰, c¹, c², c³ against family targets. Where OpusXIV's reference recordings give targets (`data/reference`: principal, string, stopped and harmonic flute, open flute; trumpet and oboe), the harmonic profile is compared to them; the other families have targets from the literature, to be fixed in phase 3:

| Family | Signature |
|---|---|
| Principal | strong 2nd and 3rd harmonics, a moderate series beyond |
| Open flute / conical / chimney | fundamental dominant; upper harmonics weaker than the principal's; the chimney's 5th–6th lifted |
| Stopped | odd harmonics; even harmonics at least 20 dB under their odd neighbours |
| String | many harmonics, at least 8 within 30 dB of the strongest; slower speech |
| Harmonic flute | sounds on the body's second mode where it overblows; fundamental-heavy |
| Trumpet / Posaune | bright, broad harmonic series, strong partials up to 10 or more |
| Trompette | brighter and more fiery than the Trumpet (French shallot) |
| Oboe | nasal: a formant region in the 1–2 kHz range above weak low partials |
| Vox humana | thin and covered: weak fundamental from the short resonator, strong mid partials |

And distinct from each other: at c¹, every pair of 8' stops differs by at least **6 dB rms** over harmonics 1–10, or clearly in speech or noise (the Céleste differs from the Gamba by its tuning, by design). Every milestone ships WAV renders of every stop, so the character is judged by ear as well as by number.

### 10.4 The whole organ

- Blower off and on, held chords and sudden chords behave as in 3.3; no NaN or click at any point.
- Tremulant: the Swell's pressure, pitch and level move at its speed and depth; no pipe changes register.
- CPU budget (section 8).

---

## 11. Plugin and interface

### 11.1 Format and platforms

- **VST3 on Windows (x64)** first, built by GitHub Actions on Windows with MSVC.
- The engine and the tests are built and run on Linux as well (development and CI). The code stays portable so that CLAP, LV2 and AU, and Linux and macOS builds, are added later as build jobs.
- Framework: **DPF** (ISC licence), as OpusXIV.

### 11.2 Design

OpusXIV's visual language: cream ground, IBM Plex Sans Condensed and VT323, a single teal accent, quiet line drawings. Improved for clarity: one job per screen, the most-used controls on the Console, every number labelled with its unit.

**Header (every screen):** instrument name, preset selector and save, blower switch with its state, a small chest-pressure indicator per division, CPU.

**1. Console** — playing.
Great and Swell stop jambs either side, Pedal below; the three keyboards in the middle showing held keys and how many pipes speak on each; couplers and pistons; swell pedal position; tremulant.

**2. Wind** — seeing the wind.
A live schematic: blower → bellows → trunks → (regulators) → chests → grooves → pipe feet. Line thickness shows flow, colour shows pressure, moving particles show air speed; the bellows plates rise and fall; the tremulant valve beats. Click a chest to open its grooves: each key's pressure and each sounding pipe's foot pressure. Beside it: a pressure history (4 s and 2 min), and the wind controls (bellows load, weights or springs, regulators, tremulant type, speed and depth, blower coast-down).

**3. Pipe** — the workshop bench (read-only in the first builds).
Choose a stop and key: a drawing of the pipe to scale with its dimensions and voicing; its live foot pressure, pitch against target and spectrum; its acceptance-check results. Later builds make every physical value editable here (with "retune", rank-wide edits, validated-range warnings).

**4. Room** — the building.
Room choice and custom IR loading, listening distance, room mix, dry output.

Removed from OpusXIV: Tuning, Expression, Voicing (voicing is now part of building the instrument).

---

## 12. Open questions and risks

| Item | Plan |
|---|---|
| Haskell basses: Opus 14's inner-tube dimensions are not published | patent rules and case height (4.4), validated on Pykett's measured pipe; prototyped in phase 3 |
| Harmonic-flute hole size and position | from 19th-century French practice; to be sourced |
| Beards, nicking, swell box | simplified models, stated as such; sources to be found |
| Reed tongue widths and curvatures | designed from tongue mechanics in phase 4 |
| Wind-sensitivity band (10.1) | sourced from published measurements before it is enforced |
| Self-oscillating flues and reeds may prove fragile | prototype the hard families first (harmonic flutes, narrow strings, large stopped basses, Haskell basses, reeds); rule 1.3 applies |
| The default IR is downloaded at build time from OpenAIR | CI fetches it; local builds without it have a dry output only |
| Licence of this repository | to be chosen by the owner |

---

## 13. Reused from OpusXIV

Kept (adapted and re-tested): scale transcriptions and mixture compositions (`data/opus14`), transmission-line resonator maths, jet-drive and reed physics (formulation only, without fitted constants), Pykett pallet sizing and slider-chest passage physics, the air model, convolution engine and IR preparation, fonts and visual language.

Not kept: the live tuner and its trim cache, rank balance offsets, the speaking-threshold gate, the fitted jet constants, the per-sample joint solve of every groove and its pipes, the voice pool and stealing, the modal-sum resonator in real time.

---

## 14. Phases

| # | Phase | Delivers | Ends when |
|---|---|---|---|
| 1 | Specification | this document | approved |
| 2 | Wind system | wind network, tests, plots of blower-off, chords, tremulant | 3.3 behaviour shown, no sound yet |
| 3 | Flue prototypes | one pipe per flue family at C, c¹, c³, voiced and tuned; Haskell bass (Pykett's pipe, then Praestant 16' C) | 10.1 and 10.3 pass for them — **go/no-go** |
| 4 | Reed prototypes | Trumpet, Trompette, Oboe, Vox humana, Posaune at C, c¹, c³ | as phase 3 |
| 5 | The whole organ | offline voicer, Opus 17 instrument file, regulation | 10.1–10.3 pass for all 1 560 pipes |
| 6 | Real-time engine | threading, budget, rebuild path | 8 and 10.4 pass |
| 7 | Plugin | Windows VST3, four screens, CI, demo renders, manual | you approve it in your host |

Each phase ends with WAV renders and a short report: what passed, what failed and why.

---

## References

- Fabre, B. & Hirschberg, A. (2000). Physical modeling of flue instruments: a review of lumped models. *Acta Acustica* 86.
- Verge, M.-P. et al. (1994, 1997). Jet-drive and sound production in recorder-like instruments and flue organ pipes. *JASA*.
- Fabre, B., Hirschberg, A. & Wijnands, A. P. J. (1996). Vortex shedding in steady oscillation of a flue organ pipe. *Acustica* 82.
- Verge, M.-P. (1995). *Aeroacoustics of confined jets.* PhD thesis, TU Eindhoven.
- Auvray, R., Fabre, B. & Lagrée, P.-Y. (2012). Regime change and oscillation thresholds in recorder-like instruments. *JASA* 131.
- Fletcher, N. H. & Rossing, T. D. (1998). *The Physics of Musical Instruments*, 2nd ed., ch. 16–17.
- Keefe, D. H. (1984). Acoustical wave propagation in cylindrical ducts. *JASA* 75.
- Levine, H. & Schwinger, J. (1948). On the radiation of sound from an unflanged circular pipe. *Phys. Rev.* 73.
- Ising, H. (1971). The voicing criterion for flue pipes (the "Ising number"); as presented in Fletcher & Rossing (1998), ch. 17.
- Hirschberg, A. et al. (1990). A quasi-stationary model of air flow in the reed channel of single-reed woodwind instruments. *Acustica* 70.
- Pykett, C. Articles on organ physics (pallet sizes; voicing of flue pipes; physical modelling of flue pipes), colinpykett.org.uk.
- Pykett, C. (2022). *Helpers and Haskells*; *Experiments on a Haskell organ pipe*. colinpykett.org.uk.
- Haskell, W. E. (1910). US patent for organ pipes with a complementary chamber (Estey Organ Co.).
- Dickson, W. E. (1882). *Practical Organ-Building*.
- Vogt, K. (2010). DMA document on Pasi Opus 14, University of Nebraska.
- Pasi Organ Builders. *Flue Pipes*, *Reed Pipes*, *Mixture Compositions* (scale sheets for Opus 14).
