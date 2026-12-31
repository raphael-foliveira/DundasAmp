# From schematic to preset

These are four voicings of the existing DundasAmp engine. The presets set 35 exposed controls each. They add no hidden filters or cabinet responses. The measurements in [TESTS.md](TESTS.md) compare plug-in formats. No original amplifier was measured.

## References

- The [two-channel Mesa Dual Rectifier RP-1F schematic, May 1993, sheets 1–2](https://schematicsonline.com/wp-content/uploads/2022/12/Mesa_Boogie_dualrectifier.pdf#page=1) supplies the component values. The [90s Dual Rectifier manual](https://mesa-boogie.imgix.net/137154_90s-Dual-Rectifier_241105.pdf#page=15) describes the channel voicings. That manual refers to a later reissue.
- [Peavey’s amplifier FAQ](https://peavey.com/collections/guitar-amplifiers) identifies the original 5150 and 6505 as the same design. The reference is the [Peavey EVH 5150 head schematic, sheets 1–3 and 5](https://www.thetubestore.com/lib/thetubestore/schematics/Peavey/Peavey-EVH5150-Schematic.pdf#page=1) with the [6505 head manual](https://assets.peavey.com/literature/manuals/6505_english.pdf#page=9) for the Crunch switch, channel and power controls. The 6505+, II, MH and combo circuits are outside this comparison.

## Mapping the preamp

The offline calculation in CircuitFit.py uses 96 log-spaced frequencies from 70 Hz to 6.5 kHz. It computes a reduced linear response at each stage and selects the closest pair of first-order cuts on the amp’s knob grid. The fit minimizes RMS magnitude error in decibels after removing a constant gain offset. A cut can be off. The shelving action of a bypassed cathode is only approximated over this band. The response below 70 Hz can differ substantially.

- **A** uses the 220 kΩ plate and 1 µF cathode bypass. **B** uses a 100 kΩ plate and a 1 µF bypass. Nominal cathode resistance is 1.8 kΩ on the Mesa drawing and 1.82 kΩ on the Peavey. The estimate uses a nominal 12AX7 amplification factor of 100 and plate resistance of 62.5 kΩ.
- **A → B** includes a loaded gain pot. For the Rectifier, assume the overdrive branch through R110/C9 in parallel with R322/C10, the 1 nF pot bypass and R241/C12 feeding the grid. Use electrical wiper fractions 0.46 for Red and 0.29 for Orange. For Peavey Lead use the 470 kΩ and 2.2 nF path, 1 nF bypass and 0.42 wiper fraction. For Rhythm use the 470 kΩ and 270 pF branch, 0.62 fraction and a simplified crunch switch path. These are chosen operating points. Pot taper, switch parasitics and exact relay loading are uncertain.
- **B → C** uses the common 470 kΩ series resistor and 1 MΩ return. Including roughly 39 kΩ source resistance gives 20 log₁₀(1000/1509) ≈ −3.6 dB. The 20 or 22 nF coupling capacitor puts the low corner around 5 Hz, below the fit band. The preset uses 5 Hz here to block accumulated DC even though the unconstrained in-band fit would leave this knob off.
- **C** maps to the third, cold-biased triode, V2B on the Rectifier and V2A on the Peavey. Both show an unbypassed 39 kΩ cathode. C gets the strongest asymmetry, −36% or −37%, to favor early limiting of one half-cycle. This percentage is a voicing choice in the local stage polarity. No direct resistance-to-bias conversion exists.
- **C → D** includes the 100 kΩ plate, a 330 kΩ return, 220 kΩ grid stopper and a 1 nF shunt. Mesa places the shunt at the plate, Peavey on the other side of the coupling cap. Estimated grid capacitances for A through D are 120, 90, 15 and 120 pF, respectively, plus the explicit Mesa C12. The fourth stage also includes a cathode shelf. Peavey’s later V5B and V5A gain stages are folded into the drive of stage D with a +4 dB trim. That cannot recreate two independent clipping events.

## Tone controls and dynamics

CircuitFit.py solves the passive tone network by nodal analysis. It uses the 47 kΩ slope resistor and 250 kΩ treble pot, 680 pF for Red, 500 pF for Orange and the parallel 470 and 100 pF pair for Peavey. Mid and bass capacitors are 20 nF or 22 nF. The estimate uses a low-impedance driver and a 1 MΩ load. It fits the resulting curve to DundasAmp’s 175 Hz shelf, 790 Hz bell and 2.6 kHz shelf. Knob numbers differ from physical amps. The model omits the extra loading of the presence networks.

| Preset | Input low cut | A → B low / high | C → D low / high | Bass / Mid / Treble | Tone fit error |
| --- | ---: | ---: | ---: | ---: | ---: |
| Red | 80 | 395 / 4100 | 90 / 1500 | 8.6 / 4.7 / 10 | 0.91 dB |
| Orange | 80 | 450 / 6100 | 90 / 1500 | 8.2 / 4.4 / 8.4 | 0.47 dB |
| Rhythm | 80 | 175 / off | 85 / 1600 | 7.9 / 5.1 / 9.2 | 0.56 dB |
| Lead | 80 | 450 / off | 85 / 1600 | 8.1 / 5.1 / 9.9 | 0.60 dB |

Frequencies are in Hz. Orange and Lead reached the 450 Hz low-cut limit and Red reached the treble limit. Errors describe only the three-knob fit to the simplified passive network after level alignment. They say nothing about the error relative to a recorded amplifier.

Drive, remaining gain trims, asymmetric clipping, Master, Sag, Depth and Presence are listening targets chosen within DundasAmp’s control ranges. Red has a firmer response. Orange uses more supply compression. The Peavey presets add resonance after distortion. The power stage retains its fixed 105 Hz depth frequency. The engine does not simulate exact plate voltages, grid current, negative feedback, transformer saturation or speaker impedance. Use the same speaker IR for comparisons.
