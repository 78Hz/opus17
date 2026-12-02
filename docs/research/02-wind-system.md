# Research note 2 — The wind system and the wind chest

Question: what does published research establish about how wind behaves between the blower and the pipe foot, and what must therefore be modelled?

Source status as in note 1: **[search snippet]**, **[abstract]**, **[full text]** (read through a fetch tool that returns an extract), **[secondary]**.

## 1. Findings

### 1.1 The system is dynamic and wave-like, not a set of steady pressures

- "The pipe foot pressure is by nature very unsteady and is a result of the wind system response to the activities of the organ player. Changing flows create propagating pressure waves", which interact and reflect at the system boundaries. Measurements, simulations and a full-scale test rig (related to the reconstructed baroque organ at Örgryte Nya Kyrka, Gothenburg) showed a "very strong influence of the wind trunk length on the pallet box pressure"; wind trunks and layout dominate the dynamic behaviour; tone-channel (groove) transients, unlike pallet-box pressure, are affected by the player's fingering. — T. Carlsson, *On Dynamic Behaviour of Wind Systems for Pipe Organs*, PhD thesis, Chalmers, 2002, ISBN 91-7291-127-1 [abstract; full text not obtained]. An earlier licentiate: T. Granhäll, *Some unsteady flow phenomena in wind supply systems of pipe organs*, Chalmers, 1995 [title only].
- Field measurements on organs in six countries: "significant pressure drops occur at each investigated wind system by higher wind consumptions"; sudden changes in consumption give transient oscillations; bellows oscillate typically at **3–10 Hz** depending on size and type; wind-trunk resonances mostly at **10–20 Hz**; wedge bellows were especially prone to transient oscillation; trunk resonance depends on trunk length. No amplitudes are given in the paper's text. — J. Angster, S. Pitsch, A. Miklós, *Design of new wind systems for pipe organs*, ISMA 2007 [full text].

### 1.2 The reservoir is a mass on an air spring

- A weighted reservoir behaves as the top's mechanical mass on the compressibility of the enclosed air: f = 1/(2π√(M_a C_a)), M_a = m/A, C_a = V/(ρc²). Worked example: 75 kg top, 1.2 × 1.2 m, 0.4 m high → **10.9 Hz**; weighted reservoirs at 50–120 mm wind give about **7.5–13 Hz**; a sprung reservoir's top has about 25 % of a weighted one's mass and resonates higher (example **19 Hz**). The blower can excite the reservoir at its resonance; reservoir-top vibration causes pipe "flutter" (amplitude modulation); flutter was found in **57 % of 83 organs** surveyed; one measured example had side-bands corresponding to about **1–1.7 %** amplitude modulation. — A. J. Taylor, *The effects of centrifugal blowers, control valves, attenuating devices and reservoir resonance on organ pipe flutter*, PhD thesis, University of Salford, 2018 [full text, partly].
- Check: the formula and the 10.9 Hz example were recomputed here (ρc² ≈ 1.41 × 10⁵ Pa) and agree. Substituting p = mg/A and V = Ah gives f = (c/2π)√(ρg/(p h)) — the "1882/√(p·h)" rule of thumb Taylor cites (p in mm water, h in mm) follows from it, so that rule is the same physics, not an independent result.

### 1.3 Note onset: pallet, groove, foot

- Groove pressure starts to rise as the pallet starts to open, peaks early in the pallet's travel, and the pipe speaks only after a delay; "an initial pressure drop" was seen in some organs; all pressure data are in arbitrary units. — A. Woolley, *Mechanical pipe organ actions and why expression is achieved with rhythmic variation rather than transient control*, ISMA 2010 [full text].
- Pykett (*Touch sensitivity in mechanical action organs*, 1996, colinpykett.org.uk/touchsens.htm [full text]) argues for a double pressure peak at the pipe feet on a fast key stroke, but by his own account this is **inferred from the sound, not measured**; his timescales ("at least ten milliseconds") are stated without data. Treated here as a hypothesis, not a fact.
- Chest pressure fluctuations of about **30 Pa** and note-channel oscillations of about **10 %** of the pressure were observed; there is **no simple relation** between foot pressure rise time and attack duration; transients classified by foot pressure after 10 ms against the mean (plosive / abrupt / slow); Keeler's survey of ~200 pipes: mean attack **25–30 periods** for flutes, **~50** for principals, **40+** for strings. — M. Castellengo, *Acoustical analysis of initial transients in flute-like instruments*, Acta Acustica 85 (1999) 387–400 [full text].
- Experimental pipes on a model wind system took about **20–50 periods** to reach steady amplitude. — Rucz, Angster, Miklós, DAGA 2016 [search snippet].

### 1.4 The pipe foot is an acoustic resonator, not just a volume

- Compressible 3D LES of a stopped pipe with three foot lengths: the foot's Helmholtz resonance relative to the pipe's frequency decides the foot–pipe phase (nearly anti-phase when the pipe is above the foot resonance, nearly in phase when below), the foot pressure oscillates at about **half** the pipe's amplitude, and the foot changes the length and stability of the attack. — Ikoga et al., *Numerical study on role of foot of a flue organ pipe*, Acta Acustica 8 (2024) 50, doi:10.1051/aacus/2024060 [full text].

## 2. Consequences for the model

1. **Trunks are acoustic transmission lines**, not lumped resistances: propagation, reflection and trunk resonances of 10–20 Hz are measured behaviour.
2. **The reservoir is a rigid moving top** (mass, hinge geometry for wedge bellows, weights or springs) **on an adiabatic air spring**, fed through a valve whose opening follows the top, and driven by a blower with its own characteristic and blade-pass pulsation.
3. **The pallet box (chest)** is a volume fed by its trunk; **pallets** are moving valves; **grooves** are ducts carrying several pipes along their length.
4. **The pipe foot is modelled acoustically** (at least as a Helmholtz resonator coupled to the windway and the jet), at audio rate. The earlier draft's "foot as a volume only" was wrong.
5. Correction of the earlier draft: the claim that the passage from groove to foot isolates pipes from each other above ~3 kHz was an unsupported assumption and is withdrawn until it is derived and checked.

## 3. Gaps — what is not established by the sources read

- **Quantitative** groove and foot pressure transients (Pa, ms) on real chests: the open sources give arbitrary units or none. Carlsson (2002) is the most likely source.
- Flow through a pallet opening (discharge behaviour as a function of lift, the leather seal, pluck): no measured flow data found yet.
- Pipe-to-pipe interaction through a shared groove (as opposed to through the air): not yet found. Abel et al., *Synchronization of organ pipes* (arXiv physics/0506094) concerns acoustic coupling of pipes, with their pipes winded through flexible tubes, so it does not answer this.
- Wedge-bellows geometry: how the effective area of a hinged top changes with opening angle, and the role of the folds (ribs). No source yet.
- Wind temperature (blower heating).
