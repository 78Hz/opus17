# Research status

The specification is withheld until every claim in it is sourced. This file records where the research stands, what could not be obtained, and what "first principles" can and cannot mean for a real-time instrument.

## Notes

| Note | Topic | State |
|---|---|---|
| 01 | Air temperature, tuning conditions, gradients | first pass done; decision needed (tuning climate) |
| 02 | Wind system and wind chest | first pass done; key full texts missing |
| 03 | Flue pipe physics | not started |
| 04 | Reed pipe physics | not started |
| 05 | Scaling and stop character (independent design of scales) | not started |
| 06 | Swell box, room, platform | not started |

## What "first principles" can mean here

Direct numerical solution of the governing equations (compressible Navier–Stokes) is far from real time:

- 3D compressible LES of one small stopped pipe (OpenFOAM, 165 million cells, time step 5 × 10⁻⁸ s): **40 ms of sound took about 600 hours on 1 152 cores** (Ikoga et al., Acta Acustica 8 (2024) 50). That is roughly 5 × 10⁷ times slower than real time on that machine, for one pipe.
- 2D compressible LES of a stopped wooden pipe: 75 ms simulated, 5.5 h on 256 CPUs; the simulated 3rd harmonic deviated from the measured one by **5 %** (Fischer, Bader & Abel, arXiv:1912.06484).

Two consequences, both of which must shape the design:

1. **A real-time model must be a reduced model**: derived from the conservation laws with each simplification stated, justified, and checked against measurement or against high-fidelity simulation. That is the state of the art; the task is to do it carefully, not to pretend otherwise.
2. **No model, not even full CFD, predicts a pipe's pitch to a cent from its drawing.** A 5 % frequency error is about 85 cents. Real organs are brought to pitch by tuning devices after building; the model must do the same, through modelled tuning devices set once.

## Access limits encountered

Several key sources could not be read from this environment, which only reaches the web through a fetch tool:

- HAL (French open archive, which holds many of the relevant theses) blocks automated access.
- Publisher pages (ScienceDirect, ResearchGate, Fraunhofer Publica) block or paywall.
- Large PDFs are returned only in summarised extracts.

Documents that would most improve the research, if obtained and added to the repository's research folder (they are theses or papers the owner may be able to download in a browser):

1. T. Carlsson, *On Dynamic Behaviour of Wind Systems for Pipe Organs*, PhD thesis, Chalmers, 2002.
2. T. Granhäll, *Some unsteady flow phenomena in wind supply systems of pipe organs*, licentiate thesis, Chalmers, 1995.
3. P. Rucz, *Innovative methods for the sound design of organ pipes*, PhD thesis, BME Budapest (hit.bme.hu/~rucz/pub/Rucz_-_PhD_Thesis.pdf — redirect loop from here).
4. HAL hal-03848289, *Incorporating the wind-chest reservoir and a foot model to the organ pipe time domain simulation*.
5. S. Pitsch, S. Holmberg, J. Angster: *Ventilation system design for a church pipe organ…*, Building and Environment (2010); *Research into the effects of temperature on organ tuning*, ISO Journal (2010).
6. PhD theses on flue-pipe jet modelling held on HAL (to be listed in note 3).
