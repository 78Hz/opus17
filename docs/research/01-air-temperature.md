# Research note 1 — The air: temperature, tuning conditions and gradients

Question: is 18 °C the correct air temperature for the instrument?

Status of each source: **[search snippet]** (only the search engine's excerpt was seen), **[abstract]**, **[full text]** (read through a fetch tool that returns an extract), **[secondary]** (a non-specialist or practitioner source). Nothing below is from memory.

## 1. What organs are actually tuned at

Published tuning conditions of real organs differ:

| Organ | Stated tuning condition | Source |
|---|---|---|
| Klais, St. Margaret, Munich-Sendling | a¹ = 442 Hz at 15 °C | Klais specification sheet, orgelbau-klais.com/_klais/bilder/pdf/Sendling_Dispo.pdf [search snippet] |
| Woehl organ, Thomaskirche Leipzig (2000) | Chorton 466 Hz at 17 °C | Residenzschloss Altenburg organ booklet, residenzschloss-altenburg.de/files/theme_files/downloads/Orgeln%202024.pdf [search snippet] |
| Altenburg (palace) and Mechterstädt organs | 466.8 Hz and 492 Hz at 15 °C | same booklet [search snippet] |
| Aarau Stadtkirche, choir organ | 436 Hz at 15.6 °C | pipeorganpictures.net/organ/aarau---stadtkirche---choir-organ [search snippet] |
| Létourneau (Canadian builder), tuning practice | requests 21 °C (70 °F) for tuning | letourneauorgans.com/publication/temperature-and-humidity [search snippet] |

Many specifications give only the frequency (e.g. Sauer organ, Thomaskirche Leipzig: a¹ = 440 Hz, no temperature; bach-leipzig.de), which is incomplete: a frequency without a temperature does not define a flue organ's pitch.

Tuners' guidance is that the tuning temperature should be the temperature at which the organ is normally used (Wikipedia, *Pipe organ tuning* [secondary]; Duke Chapel tuning FAQ, chapel.duke.edu/organ-tuning-faq [search snippet]).

**Finding:** there is no single correct tuning temperature. 15 °C appears repeatedly in German and Swiss specifications; North American practice cited here uses 21 °C. 18 °C, used in the earlier draft, was not supported by any source.

## 2. How pitch follows temperature

- For a flue pipe of fixed length the frequency is proportional to the speed of sound, which in an ideal gas is proportional to √T (T absolute). At 18 °C this gives 440 × ½ × 1/291.15 ≈ 0.756 Hz per K, about 3.0 cents per K. *(Derived; see the speed-of-sound sources below.)*
- Consistent with practice: "Flues change by approximately 0.8 Hz per 1 °C. Reed pipes … change by less than this" (Building Conservation Directory 2025, buildingconservation.com/books/bcd2025/158 [search snippet]). A tuner's table (J. Page, Mechanical Music Digest, 2004 [secondary]) gives 431.3 Hz at 40 °F and 448.2 Hz at 80 °F; the √T law gives 448.2 Hz from 431.3 Hz over that interval, so the table follows √T.
- Reeds: a tuner (R. Linnstaedt, Mechanical Music Digest, 2004 [secondary]) reports that reeds with full-length resonators follow the flues more closely than half- or quarter-length ones. This is consistent with reed pitch being set jointly by tongue and resonator, but it is practitioner testimony, not measurement. **Open:** a measured temperature coefficient for reed pipes. To be derived from the reed model and checked against any measurement found.
- Humidity and CO₂ also change the speed of sound. Cramer (1993), *JASA* 93(5), 2510–2516, doi:10.1121/1.405827, gives the dependence on temperature, pressure, humidity and CO₂ for 0–30 °C with uncertainty below 300 ppm [abstract]. A newer thermodynamic model is Gavioso et al., *J. Phys. Chem. Ref. Data* 54(4), 043101 [search snippet]. 300 ppm in c is about 0.5 cent. **To do:** obtain the full equations of one of these and implement them as published.

## 3. Temperatures in churches

- A UK parish church with underfloor heating set to 13 °C fluctuated between about 13 and 15 °C on unoccupied days; churches with intermittent convective or radiant heating rose by 7–9 °C when heated (Pretlove, *An evaluation of heating strategy, thermal environment and carbon emissions in three UK churches*, Int. J. Architectural Heritage; monitoring January 2015; core.ac.uk/download/78911296.pdf [full text]).
- Organs in heated churches: warm air plumes reach the cold organ case and make its temperature non-uniform; pipes in different zones then beat audibly (Pitsch, Holmberg & Angster, Fraunhofer IBP: *Ventilation system design for a church pipe organ using numerical simulation and on-site measurement*, Building and Environment, 2010, St. Martin, Oberesslingen; and *Research into the effects of temperature on organ tuning*, ISO Journal, 2010) [abstract; full texts not obtained — paywalled or bot-blocked].
- Vertical gradients depend on the heating system and can be either sign: up to about 3 K between 0.5 m and 4 m in one UK church (Pretlove); 2.5–3.7 K between floor and a 4.5 m choir loft in a wooden church in Poland (Buildings 10(7):118, 2020 [abstract]); little stratification, and frequent inversions under uninsulated roofs, in two medieval churches heated once or twice a week (AIVC paper, aivc.org/sites/default/files/airbase_6457.pdf [search snippet]).

## 4. Conclusions for the specification

1. The tuning temperature is a property of the **building and how it is used**, not of the organ. The instrument must state it, together with a¹.
2. A flue's pitch follows the air in its body; the model computes the speed of sound from temperature, humidity, pressure and CO₂ by a published equation (Cramer 1993 or newer), not a linear approximation.
3. Realism requires the air to be **non-uniform and time-varying** when the church is heated: gradients of several kelvin inside the case are documented, and their sign depends on the heating system.
4. **Decision needed from the owner:** which building climate Opus 17 assumes — e.g. a continuously moderately heated European church (tuned at 15 °C, the most frequent figure found) or a North American heated church (21 °C) — and whether intermittent heating with case gradients is to be simulated.

## Open items

- Full texts of Pitsch, Holmberg & Angster (2010): measured case temperature fields and detuning.
- Temperature of the **wind** itself (blower heating, intake location) and how quickly a pipe's air column takes the case temperature. No source found yet.
- Measured temperature behaviour of reed pipes.
