# From schematic to preset

The eight amp-inspired presets each set 41 exposed controls in the existing DundasAmp engine. They add no hidden filters or cabinet responses. The measurements in [TESTS.md](TESTS.md) compare plug-in formats. No original amplifier was measured.

## References

- The [two-channel Mesa Dual Rectifier RP-1F schematic, May 1993, sheets 1–2](https://schematicsonline.com/wp-content/uploads/2022/12/Mesa_Boogie_dualrectifier.pdf#page=1) supplies the component values. The [90s Dual Rectifier manual](https://mesa-boogie.imgix.net/137154_90s-Dual-Rectifier_241105.pdf#page=15) describes the channel voicings. That manual refers to a later reissue.
- [Peavey’s amplifier FAQ](https://peavey.com/collections/guitar-amplifiers) identifies the original 5150 and 6505 as the same design. The reference is the [Peavey EVH 5150 head schematic, sheets 1–3 and 5](https://www.thetubestore.com/lib/thetubestore/schematics/Peavey/Peavey-EVH5150-Schematic.pdf#page=1) with the [6505 head manual](https://assets.peavey.com/literature/manuals/6505_english.pdf#page=9) for the Crunch switch, channel and power controls. The 6505+, II, MH and combo circuits are outside this comparison.

## Four additional voicings

All four use the Standard mid network. The component values in this table are the settings used by DundasAmp. Where the source documents only a tonal goal, the values are original voicing choices.

| Preset | Voice | Slope / treble cap | A → B / B → C / C → D gain | Feedback | Presence / Depth |
| --- | --- | --- | --- | ---: | --- |
| Powerball Hi Lead Open | High Gain | 68 kΩ / 390 pF | +1.5 / −2 / +1.5 dB | 6.5 | 4300 / 95 Hz |
| VH4 Ch 3 Mega | High Gain | 39 kΩ / 560 pF | −1 / +2 / −0.5 dB | 5.5 | 4000 / 90 Hz |
| JCM800 2203 High | Crunch | 33 kΩ / 470 pF | +4.5 / −1.5 / −5 dB | 3 | 3300 / 105 Hz |
| Twin Reverb Normal | Clean | 100 kΩ / 250 pF | +0.5 / 0 / 0 dB | 7 | 3600 / 105 Hz |

**ENGL Powerball.** The [original operator’s manual, controls 18–24](https://doczz.net/doc/6463768/powerball-full-tube-guitar-amplifier-operator%C2%B4s-manual) describes the Open lead voicing for rhythm and the Focused option for stronger low mids. This preset aims for Open. A 195 Hz, 12 dB/octave low cut after A limits bass entering B. Mid 3.6 and the 68 kΩ slope leave a scoop. Depth 4.1 adds weight after the preamp. These are listening targets derived from the manual. The preset adds no gate.

**Diezel VH4.** [Diezel’s channel guide](https://www.diezelamplification.com/vh4/) and [manual, chapter 4](https://www.diezelamplification.com/manuals/en/VH4%26VH4S_Manual_26102016.pdf#page=9) describe the definition and compression of channel 3. Presence and Depth use the documented approximate 4 kHz and 90 Hz centers. The +2 dB push into C, 2.9 kHz high cut before D and fuller midrange are design choices. The ENGL and Diezel tone stack component values are original approximations based on the published voicing descriptions.

**Marshall JCM800.** The [2203 STD preamp drawing](https://schematicheaven.net/marshallamps/jcm800_lead_mstvol_100w_2203.pdf#page=1) shows a 33 kΩ slope resistor, 470 pF treble capacitor and a 10 kΩ cathode resistor at V1b. Stage B receives more drive and −31% bias to emphasize asymmetric breakup. Reducing drive into D approximates the role of the cathode follower. D is still a saturator. The Standard pot values, 20 nF capacitors and interstage cuts approximate the drawing’s controls, 22 nF capacitors and frequency-dependent dividers. There is no direct resistor-to-bias conversion.

**Fender Twin Reverb.** The [AB763 drawing](https://schematicheaven.net/fenderamps/twin_reverb_ab763_schem.pdf#page=1) places tone shaping between the Normal channel’s two triode stages. The 100 kΩ slope and 250 pF treble cap inform the Glass setting here. The remaining pots and capacitors differ, and DundasAmp’s stack stays after D. Low stage drive, mild bias, high feedback and Master 2.4 keep breakup limited. Both power bands are flat. The preset models no reverb, vibrato or speakers.

## Mapping the Mesa and Peavey preamps

The offline calculation in CircuitFit.py uses 96 log-spaced frequencies from 70 Hz to 6.5 kHz. It computes a reduced linear response at each stage and selects the closest pair of first-order cuts on the amp’s knob grid. The fit minimizes RMS magnitude error in decibels after removing a constant gain offset. A cut can be off. The shelving action of a bypassed cathode is only approximated over this band. The response below 70 Hz can differ substantially.

- **A** uses the 220 kΩ plate and 1 µF cathode bypass. **B** uses a 100 kΩ plate and a 1 µF bypass. Nominal cathode resistance is 1.8 kΩ on the Mesa drawing and 1.82 kΩ on the Peavey. The estimate uses a nominal 12AX7 amplification factor of 100 and plate resistance of 62.5 kΩ.
- **A → B** includes a loaded gain pot. For the Rectifier, assume the overdrive branch through R110/C9 in parallel with R322/C10, the 1 nF pot bypass and R241/C12 feeding the grid. Use electrical wiper fractions 0.46 for Red and 0.29 for Orange. For Peavey Lead use the 470 kΩ and 2.2 nF path, 1 nF bypass and 0.42 wiper fraction. For Rhythm use the 470 kΩ and 270 pF branch, 0.62 fraction and a simplified crunch switch path. These are chosen operating points. Pot taper, switch parasitics and exact relay loading are uncertain.
- **B → C** uses the common 470 kΩ series resistor and 1 MΩ return. Including roughly 39 kΩ source resistance gives 20 log₁₀(1000/1509) ≈ −3.6 dB. The 20 or 22 nF coupling capacitor puts the low corner around 5 Hz, below the fit band. The preset uses 5 Hz here to block accumulated DC even though the unconstrained in-band fit would leave this knob off.
- **C** maps to the third, cold-biased triode, V2B on the Rectifier and V2A on the Peavey. Both show an unbypassed 39 kΩ cathode. C gets the strongest asymmetry, −36% or −37%, to favor early limiting of one half-cycle. This percentage is a voicing choice in the local stage polarity. No direct resistance-to-bias conversion exists.
- **C → D** includes the 100 kΩ plate, a 330 kΩ return, 220 kΩ grid stopper and a 1 nF shunt. Mesa places the shunt at the plate, Peavey on the other side of the coupling cap. Estimated grid capacitances for A through D are 120, 90, 15 and 120 pF, respectively, plus the explicit Mesa C12. The fourth stage also includes a cathode shelf. Peavey’s later V5B and V5A gain stages are folded into the drive of stage D with a +4 dB trim. That cannot recreate two independent clipping events.

## Tone controls and dynamics

The audio engine solves the passive network directly at 4× sample rate. A low-impedance source drives the adjustable slope resistor (22–120 kΩ) and treble capacitor (180–820 pF). The four Mesa and Peavey presets use 47 kΩ. The treble pot is 250 kΩ, the bass pot is 1 MΩ and the output load is 1 MΩ. Red and Orange use the Standard network with 20 nF bass and mid capacitors and a 25 kΩ Mid pot. Rhythm and Lead use the Loaded network with the equivalent of 470 pF and 100 pF in parallel, two 22 nF capacitors, a 50 kΩ Mid pot and a 47 kΩ shunt at the junction of Bass and Mid. The model omits extra loading from the presence networks.

For normalized knob position x, Bass uses x / (5 − 4x). Mid and Treble use linear travel. Small end resistances keep the equations well conditioned. The engine reduces the resistive junctions, models the three capacitors with trapezoidal integration and smooths a four-by-four matrix of signal and state coefficients. A fixed gain of two recovers about 6 dB of insertion loss while retaining level changes caused by the pots. Post EQ follows this recovery.

Both editors calculate the steady-state frequency response from a separate copy of the audio matrix at the current knob settings. The characteristic polynomial of the three capacitor states gives the denominator. Convolving it with the first four impulse samples gives the numerator. The graph evaluates this transfer at the internal rate from 40 Hz through 12 kHz. The reference keeps the current Bass, Mid and Treble positions and substitutes 47 kΩ, 680 pF and Standard. Glass and Punch are original design choices.

| Preset | Input low cut | A → B low / high | C → D low / high | Bass / Mid / Treble | Stack |
| --- | ---: | ---: | ---: | ---: | ---: |
| Red | 80 | 395 / 4100 | 90 / 1500 | 5.85 / 3.9 / 6.3 | 680 pF |
| Orange | 80 | 450 / 6100 | 90 / 1500 | 5.23 / 6.6 / 4.7 | 500 pF |
| Rhythm | 80 | 175 / off | 85 / 1600 | 5.23 / 6.5 / 5.2 | 570 pF |
| Lead | 80 | 450 / off | 85 / 1600 | 4.88 / 5.3 / 5.8 | 570 pF |

Cut frequencies are in Hz. Orange and Lead reach the 450 Hz low-cut limit. CircuitFit.py independently solves the original six-node network. Rounding the preset knob positions to hundredths changes the calculated response by less than 0.002 dB across the 96 test frequencies. This measures rounding alone. No physical amp was measured.

## Power amp feedback

Mesa describes the removal of global negative feedback for Red Modern in the [’90s Dual Rectifier manual, Channel Style Select](https://mesa-boogie.imgix.net/137154_90s-Dual-Rectifier_241105.pdf#page=21). The two-channel schematic above shows the switched feedback path on sheet 2. In DundasAmp, Red Modern opens the feedback loop. Orange Vintage and the two 6505 presets apply feedback. All nonzero amounts, band centers and other power settings are voicing choices. No physical amp was measured.

| Preset | Negative Feedback | Presence center | Depth center |
| --- | ---: | ---: | ---: |
| Dual Rectifier Red (Modern) | 0 | 4000 Hz | 90 Hz |
| Dual Rectifier Orange (Vintage) | 3.5 | 3200 Hz | 95 Hz |
| 6505 Rhythm (Crunch) | 5 | 3800 Hz | 110 Hz |
| 6505 Lead | 5 | 3800 Hz | 110 Hz |

The 4× power stage solves **v = x + k (x − F(v))** per sample. Here x is the signal after Presence and Depth, F includes the asymmetric soft knee and current supply droop, and k is the Feedback knob divided by five. The feedforward term preserves the small-signal slope at rest. Four Newton iterations at most solve the loop without an extra sample delay. At zero feedback, the solver is skipped. The reference gain and linked RMS compensation follow the loop.

Presence and Depth are separately tunable bandpass contributions before clipping, with Q of 1 and 0.85. They remain available with feedback off, including in Red Modern. Hardware presence and resonance circuits can act inside a frequency-dependent feedback path. This simplified model does not reproduce that interaction, exact plate voltages, transformer saturation or speaker impedance. Use the same speaker IR for comparisons.
