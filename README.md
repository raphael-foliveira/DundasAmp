# DundasAmp

**A four-stage guitar amp by DundasDSP for Windows x64 VST3 hosts and REAPER JSFX.**

**0.9.2** · [Download Windows x64 VST3 and JSFX](https://github.com/raphael-foliveira/DundasAmp/releases/download/v0.9.2/DundasAmp-0.9.2-Windows-x64.zip) · [Download JSFX only](https://github.com/raphael-foliveira/DundasAmp/releases/download/v0.9.2/DundasAmp.jsfx) · [Complete corresponding source](https://github.com/raphael-foliveira/DundasAmp/releases/download/v0.9.2/DundasAmp-0.9.2-Corresponding-Source.zip)

The Windows VST3 uses SSE2 to speed up convolution with long impulse responses. The controls, presets, saved settings and 20-sample latency are unchanged. JSFX still uses REAPER’s FFT.

DundasAmp is distributed under the [GNU Affero General Public License v3](LICENSE), without warranty. See [third-party notices](THIRD-PARTY-NOTICES.txt) for the SDK licenses.

[Power tuning](#power-tuning) · [Tone stack and Post EQ](#tone-stack-and-post-eq) · [Amp presets](#amp-presets) · [Installation](#installation) · [Build and test](#build-and-test)

Use **Drive** for preamp distortion and **Master** for power amp breakup. Master automatically compensates for level changes so you can compare settings while leaving **Output** at your preferred level. Shape the signal going into each stage with its own EQ and set how hard it hits. Open **Pedal** for a clean boost or an extra layer of overdrive. Load your own speaker impulse or run the raw amp into your favorite cabinet plug-in.

![DundasAmp in Tight rhythm with the three interstage gains at 0 dB and the IR slot empty](DundasAmp.png)

## Why four stages?

A low note can use up a lot of headroom. Turn down Bass after distortion and the note gets quieter, but the clipping it caused is still there. Cut some bass **before** a stage and you change the way that stage responds to the whole chord.

DundasAmp puts that choice on the front panel. The large knobs cover the adjustments you might make between takes. The smaller controls let you change what each stage receives. You can keep the attack relatively clean and push the last stage, or drive the early stages harder and shape the harmonics they produce.

This is an original amp design. Its four soft saturation stages have different amounts and directions of asymmetry. The three voices change how Drive distributes gain across the preamp. All use the same signal path.

- **Clean** leaves the most headroom. Raise Drive or Input for breakup.
- **Crunch** leaves more room in the first stages than High Gain and gives C and D a larger share of the drive. Try **Classic rock** with a light touch, then dig in.
- **High Gain** pushes the early stages harder. This preserves the former Tight voice. **Tight rhythm** is the preset that also adjusts filters and tone.

## First listen

1. Put DundasAmp on a dry guitar track. Start with DI peaks around −12 dBFS and choose **Tight rhythm** or **Open clean**.
2. Drag a mono or stereo WAV speaker impulse onto the plug-in. Leave the slot empty if you're using a cabinet plug-in after DundasAmp.
3. Play a muted low note followed by an open chord. Raise **A → B Low cut** from 150 to 185 Hz and listen to how the pick attack separates from the low end.
4. Set **A → B Gain** to −6 dB, **B → C Gain** to +3 dB and **C → D Gain** to +2 dB. This moves some of the distortion later in the chain. Use **Output** to match the level before comparing.
5. Ctrl-click any of the three Gain knobs to return it to 0 dB. Use the top-right power button to hear the original DI at its recorded level.

![Custom Crunch settings with Master at 8, Sag at 6 and Depth at 3, with less gain into B, extra gain into C and D, Presence at 6.5 and a test impulse loaded](Interstage.png)

The second screenshot uses a synthetic test impulse to illustrate the loader. No speaker IRs are bundled.

## Amp presets

Use the preset menu at the top right. The eight amp-inspired sounds use the same controls you see on the front panel. Start with the pedal off and empty graphic EQs, then keep the same guitar and cabinet IR as you compare. Preset changes leave the pedal, graphic EQs, IR and bypass alone.

| Menu name | What to try | Power Amp Bias |
| --- | --- | ---: |
| Dual Rectifier Red (Modern) | Play a muted low note, then let a chord ring. Listen for the contrast between the low end and the bright attack. | +4% |
| Dual Rectifier Orange (Vintage) | Play single notes and listen to the softer attack as the power stage compresses. | +8% |
| 6505 Rhythm (Crunch) | Vary pick strength. The Crunch voice keeps the early stages more open. | +5% |
| 6505 Lead | Try fast, muted picking. More bass comes out before stage B and the later stages add sustain. | +3% |
| ENGL Powerball (Hi Lead Open) | Alternate low palm mutes with sustained chords. The steep A → B cut keeps the low end out of the early distortion. Depth adds weight later. | +4% |
| Diezel VH4 (Ch 3 Mega) | Play the same part and listen for fuller mids. Turn Depth down to hear how much weight comes from the 90 Hz band. | +4.5% |
| Marshall JCM800 (2203 High) | Roll the guitar volume back, then open it up. Raise Master to bring out more compression. | +6.5% |
| Fender Twin Reverb (Normal) | Try clean chord voicings with a light attack, then dig in. The Normal preset runs dry. Add reverb after the amp if desired. | +3% |

![Marshall JCM800 preset with Stage B driven harder and Stage D backed off](JCM800.png)

![Dual Rectifier Orange preset in DundasAmp](Orange.png)

![6505 Lead preset in DundasAmp](Lead.png)

The [circuit notes](CIRCUITS.md) explain how the preamp networks and passive tone controls informed these settings. The names identify tonal references. These are independent DundasDSP presets. No manufacturer endorsement or hardware match is implied.

## Stage bias

Open **Bias** next to Pedal. Try **Classic rock**, play a sustained note and turn Stage B from +24% to −24%. Listen for a change in the harmonics. Ctrl-click restores one knob. **Defaults** restores the five factory bias values, including +5% for the power amp. To recover a preset’s specific biases, select that preset again. Click **Amp** to return.

![Bias panel with five independent transfer curves and the factory settings](Bias.png)

A stage with **0%** bias compresses both halves of a waveform equally. Positive bias gives positive peaks more room and clips negative peaks sooner. Negative bias reverses that relationship. For example, +20% moves the stage’s positive limit to 120% and its negative limit to 80% of their centered magnitudes. When you turn a knob, the gray curve shows its factory setting. The colored curve shows the current setting at a fixed reference drive, without Sag. The curves show each stage in isolation.

| Bias | Default | Try this |
| --- | ---: | --- |
| A | +12% | Try ±25% with enough Input to make the first stage break up. |
| B | +24% | Try +35% for a stronger contrast between the two halves of the waveform. |
| C | −16% | Reverse its sign and listen to how the later stages respond. |
| D | +7.5% | Start here for a subtle change near the end of the preamp. |
| Power amp | +5% | Try +15% for a stronger imbalance, then Ctrl-click to return to +5%. |

All five controls span −50% to +50%. The percentage describes clipping headroom. It does not specify a physical tube voltage or a percentage of harmonic distortion. Each transfer passes silence through and keeps the same small-signal slope as the centered version. Bias becomes more audible as the stage clips. It can generate even harmonics. B and C invert their inputs, so the effects can reinforce or partly cancel. At the factory +5% setting, the power amp gives positive peaks slightly more headroom and compresses negative peaks a little earlier. The four preamp stages still clip asymmetrically. Master at zero keeps power amp bias out of the signal path. The four original presets use the defaults. Each new amp preset loads its own five bias values. Switching Voice alone preserves edits.

## Power amp

New instances start with **Master 5**, **Sag 4**, **Negative Feedback 2** and **Power Amp Bias +5%**. Play softly, then dig in. The extra compression and harmonics should stand out more on the louder peaks. Depth starts at 0 and Presence at 5, so the power section starts with no added bass or treble boost.

For a comparison, turn Master to 0, then Ctrl-click it to return to 5. Keep Output and your cabinet IR fixed. Try **Cranked** for more compression and sag.

- **Master** drives the power stage into soft clipping. At zero you hear the preamp, stack and Post EQ with no power amp breakup. From 0 to 1, the power stage fades in at 4× oversampling. At higher settings, peaks compress and harmonics build up.
- **Sag** controls how much sustained demand reduces headroom. The supply responds over about 12 ms and recovers with a 135 ms time constant. Try 0 for a firm response and 6 for more compression after the initial attack. It needs Master up and enough input to make a difference.
- **Depth** adds a broad resonance, from flat at 0 to +8 dB at 10. **Presence** ranges from −6 to +6 dB, flat at 5. Both shape the signal before the power stage clips.
- **Output** is the independent trim after the IR. Master uses a stereo-linked RMS comparison between the original and driven paths before the IR. It responds quickly to knob motion and averages more slowly after the knob settles. This keeps comparisons close while retaining changing peak levels. Harmonics, playing dynamics and the IR can still change perceived loudness. Leave headroom.

The original path and the driven path share the same oversampling delay. Total plug-in latency remains 20 samples.

## Power tuning

Click **Tune** above Presence. The left side of the faceplate changes to three knobs. Master, Sag, Depth and Presence remain available on the right. Click **Done** to return. The three settings are independent of the Tone Stack settings.

![Power amp tuning in DundasAmp](PowerTuning.png)

| Control | Range | Starting point | What to listen for |
| --- | --- | --- | --- |
| Negative Feedback | 0–10 | 2 | Higher values correct more of the power stage’s distortion before it reaches hard clipping. Zero opens the loop. |
| Depth Freq | 50–200 Hz | 105 Hz | Raise Depth, then sweep to find the weight of a palm mute. At Depth 0 the band is flat. |
| Presence Freq | 1000–8000 Hz | 3600 Hz | Turn Presence above 5 to bring out pick attack or below 5 to soften a harsh band. At 5 the band is flat. |

For a quick comparison, select **Dual Rectifier Red (Modern)**. Alternate between Negative Feedback 0 and 7, leaving the rest of the preset alone. Try Master around 5–7 with a mix of light and hard attacks. Master compensates for overall level. Feedback has no effect at Master 0. Both tone bands still work with feedback off.

The model uses a feedback loop around the nonlinear power stage. See [circuit notes](CIRCUITS.md#power-amp-feedback) for the inspiration and limits of the amp presets.

## Tone stack and Post EQ

**Bass, Mid and Treble** work together in a passive circuit after stage D. Turning Mid changes how Bass and Treble respond. All three at noon already give a midrange scoop. Set Mid first, balance the lows and highs, then revisit Mid. With Master up, these adjustments also change which frequencies drive the power amp hardest.

Click **Tone Stack** above Bass to tune the circuit. The panel replaces the lower row while you work. All filters stay active and the compact IR strip keeps your loaded impulse within reach. Click **Tone Stack** again to close it.

![Glass at the default Bass, Mid and Treble positions, with the Modern reference and a test impulse loaded](ToneStack.png)

**Glass**, **Punch** and **Modern** change only the three component settings. Each uses the Standard mid network. Choose any of them with any voice. Ctrl-click **Tone Stack** to restore Modern.

| Starting point | Slope resistor | Treble cap | What to listen for | Amp presets |
| --- | ---: | ---: | --- | --- |
| Glass | 100 kΩ | 250 pF | Deeper mid scoop and lower level for open cleans | Open clean, Twin Normal |
| Punch | 27 kΩ | 470 pF | Fuller low mids for crunch | Classic rock, Cranked |
| Modern | 47 kΩ | 680 pF | More upper mids under the Treble knob | Tight rhythm, Red |

The **solid line** follows the circuit and the main tone knobs. The **dashed line** shows Modern with those same knobs. Hover over the graph to read the frequency and gain. The plot includes the stack’s fixed 6 dB recovery and excludes Post EQ, power amp and speaker response. At Bass 4, Mid 5 and Treble 5.5, try comparing the curves at 500 Hz. Glass gives about −10 dB, Punch −1.3 dB and Modern −3.3 dB. The change in level also affects power amp breakup.

- **Slope resistor** (22–120 kΩ) feeds the bass and mid branches. Increasing it generally deepens the scoop.
- **Treble cap** (180–820 pF) feeds the treble branch. Increasing it lets lower frequencies through that branch. All three knobs interact through the circuit.
- **Mid network** sets the Mid pot and both bass and mid capacitors. Standard uses 25 kΩ and 20 nF. Loaded uses 50 kΩ, a 47 kΩ shunt and 22 nF.

For Orange, use 47 kΩ / 500 pF / Standard. Rhythm and Lead use 47 kΩ / 570 pF / Loaded. See [circuit notes](CIRCUITS.md) for details.

**Post EQ** opens a separate six-band graph between the tone stack and the power amp. Its curve shows only the adjustments made on that page. It starts empty, works at Master 0 and stays in place when you change amp presets. Click its power icon to compare, or Reset to clear just these six bands.

![Post EQ with five editable bands and the preamp stage selectors below](PostEQ.png)

For a practical comparison, cut 3 dB around 250 Hz on Post EQ. Move the same cut to A → B instead and listen to the palm mutes. The earlier cut changes what distorts. The later cut shapes the sound those four stages have already produced. A boost here can still drive the power amp harder.

## Graphic EQ

Click any stage header or its **EQ** preview. The graphical editor takes the place of the amp or pedal controls. Switch directly between the four headers. **Close** returns to the previous view. All five EQs keep processing. To open Post EQ, return to the amp face and click **Post EQ**.

![A to B Graphic EQ with four nodes, a dotted cut curve and four stage previews](GraphicEQ.png)

Each EQ starts with six disabled slots. Click or click-drag an empty part of the plot to use the first available slot. Like DundaStrip, the initial position determines the shape. The shape stays put when you drag across a boundary.

| Initial position | At or above 0 dB | Below 0 dB |
| --- | --- | --- |
| Below 100 Hz | Low shelf | High-pass |
| 100 Hz through 10 kHz | Bell | Bell |
| Above 10 kHz | High shelf | Low-pass |

Bells start at Q 1. Shelves and pass filters start at Q 0.707. Each pass filter begins at 12 dB/octave. Use its slope field for 6, 12, 18 or 24 dB/octave. The 6 dB/octave option has no resonance. Graphic bands are independent of the original cut knobs, which retain their own 6/12 dB switches.

- Drag sideways for frequency. Drag vertically for gain (±24 dB) or pass-filter resonance. Scroll a node or hold Ctrl while dragging for Q. Ctrl-scroll a bell or shelf for gain. Shift gives fine control. Alt-drag locks the direction.
- Right-click a point or use Delete to disable it. Select a numbered slot to view its settings. Toggle the slot with the adjacent power control. The shape menu changes type. Double-click a point to type frequency and use Tab to cycle the available fields.
- The left switch bypasses only this stage's six graphic slots. **Reset** clears those slots. Cut knobs, gain and the other three stages stay intact. Amp presets preserve graphic settings.
- The solid line shows the combined linear filter response for that stage. On the four preamp input and interstage pages the dotted blue line shows the two cut knobs. Drag the blue L/H handles horizontally to move those same controls. On Input, the gold P points follow the active pedal EQ. Drag to adjust the corresponding pedal knobs. The plot excludes clipping, power-stage dynamics and the IR.

## Input pedal

Click **Pedal** to open the input controls. Use **On** to engage the pedal or **Mid boost** to load a starting point and switch it on. Click **Amp** to return. The green dot stays lit while the pedal is engaged. Amp presets leave the pedal alone.

![DundasAmp input pedal with the Mid boost setting](Pedal.png)

- **Clean boost** — Press Reset, switch the pedal on and start at +3 dB Level. At zero Drive, the pedal applies only EQ and gain. Flat EQ and 0 dB Level pass the input unchanged. Boosting Level can still make the amp itself clip.
- **Three-band EQ** — Adjust Bass at 180 Hz and Treble at 2.6 kHz. Mid Freq sweeps 250–2000 Hz with a broad peak (Q 0.8). Each band has ±12 dB of gain.
- **Overdrive** — Raise Drive for an extra layer of soft clipping. The pedal keeps the direct signal and feeds the upper band above a 720 Hz corner into the clipper. A 4.4 kHz low-pass smooths the combined result. The first unit of Drive blends this path in. Higher values push the clipper harder. This is an original design.
- **Mid boost** — Sets Bass to −4 dB, Mid to +4 dB at 850 Hz, Treble to −1 dB, Drive to 1.5 and Level to +5 dB. Try turning Drive back to zero to hear the EQ alone. Reset turns off just the pedal and restores its neutral controls.

## Signal path

```text
Input low cut → Graphic EQ → Pedal EQ → Pedal Drive → Pedal Level → Input high cut
→ Input trim → A → Low cut → Graphic EQ → High cut → Gain → B
                 → Low cut → Graphic EQ → High cut → Gain → C
                 → Low cut → Graphic EQ → High cut → Gain → D
                 → Passive tone stack → Post EQ → Presence → Depth → Power stage
                 → Master level compensation → IR → Output
```

**Input** controls the level entering A. **Drive** adjusts gain across all four stages. Each interstage **Gain** adds −24 to +12 dB to the drive of the stage on its right. At 0 dB it leaves the voice's gain curve intact. The stages are in series, so changes early in the chain also affect what reaches the later stages.

| Panel | What to listen for |
| --- | --- |
| Input → A | Try Low cut at 70–120 Hz to tighten the first stage. High cut around 8 kHz can soften sharp pick transients. Both cuts stay available with the pedal off. |
| A → B | Raise Low cut for tighter palm mutes. Lower it to let more of the fundamental drive B. |
| B → C | Try High cut around 4–6 kHz to soften the attack going into C. Add Gain to increase saturation there. |
| C → D | Roll off excess edge before the last stage or reduce Gain to leave more room for peaks. |

Turn either cut fully down to **0 Hz** to disable just that filter. Low cuts go up to 450 Hz and high cuts to 18 kHz. Click the **dB/oct** switch under any of the eight cuts for a gentle 6 dB/octave roll-off or a steeper 12 dB/octave Butterworth response. Both are 3 dB down at the displayed frequency. Input cuts default to Off. The fixed 20 Hz DC protection stays in place. The pedal, cuts, four saturation stages, passive network and all five graphic EQs run at 4× the project sample rate. The stack and Post EQ add no latency. A guard clips extreme Post EQ peaks above approximately +18 dBFS internally before the power stage.

**Output** follows the impulse loader. Check the OUT meter after changing an IR or adding gain. Master compensation leaves IR gain intact. There is no gate or final limiter.

## Starting points

The **Voice** buttons keep your knob positions. The preset menu recalls the amp and filter settings below. It leaves bypass, graphic EQs, pedal and IR settings alone.

| Control | Tight rhythm | Classic rock | Open clean |
| --- | ---: | ---: | ---: |
| Voice | High Gain | Crunch | Clean |
| Input | 0 dB | 0 dB | 0 dB |
| Drive | 7 | 5 | 3 |
| Bass / Mid / Treble / Presence | 4 / 5 / 5.5 / 5 | 4.5 / 6.5 / 5 / 4.5 | 5 / 5 / 5 / 5 |
| Tone Stack | Modern | Punch | Glass |
| Negative Feedback | 2 | 3.5 | 6 |
| Presence / Depth Freq | 3600 / 105 Hz | 3000 / 115 Hz | 4200 / 100 Hz |
| Input low / high cut | Off / Off | 70 / 8000 Hz | Off / Off |
| A → B low / high cut | 150 / 8500 Hz | 85 / 9500 Hz | 45 / 12000 Hz |
| B → C low / high cut | 105 / 6800 Hz | 55 / 7200 Hz | 30 / 10500 Hz |
| C → D low / high cut | 55 / 10500 Hz | 35 / 11000 Hz | 20 / 13000 Hz |
| All three interstage gains | 0 dB | 0 dB | 0 dB |
| Filter slopes | 6 dB/oct | 6 dB/oct | 6 dB/oct |
| Output | −12 dB | −8 dB | −3 dB |

These three presets use Master 5, Sag 4 and Depth 0. All four original presets use Power Amp Bias +5%. **Cranked** starts from Classic rock, then sets Drive to 3, Master to 8, Sag to 6, Depth to 3 and Negative Feedback to 1.

Drag vertically to adjust a knob. Hold Shift for fine changes or Ctrl-click to reset. In VST3, double-click to type a value and press Enter. Enter filter frequencies in Hz. In JSFX, **Native sliders** reveals REAPER's numeric controls.

**Power** bypasses the entire chain, including Output and IR. The amp reports 20 samples of delay even while bypassed, about 0.42 ms at 48 kHz before interface buffering.

## Impulse responses

Drop a WAV onto either editor or use **Load IR** in the VST3. Use the IR power switch to compare against the raw amp while keeping the file loaded. **Clear** removes it. The plug-in stores the impulse samples in the project, so reopening it does not depend on the original file path.

- Mono impulses apply to both channels. Stereo impulses process left and right separately. A mono VST3 bus uses the left IR channel.
- The VST3 reads 16-, 24- and 32-bit integer PCM and 32- or 64-bit float WAVs. JSFX uses REAPER's decoder.
- The loader keeps up to 250 ms or 32,768 frames per channel, whichever is shorter, at both source and playback rates. Leading silence is preserved. Longer tails are cut.
- A direct convolution head and partitioned FFT tail add no extra buffering delay. The VST3 crossfades IR replacements. For JSFX, change long IRs while stopped to avoid a possible click or CPU spike.

## Installation

**Windows x64 VST3** — Extract the Windows ZIP. Close the host and copy the entire `DundasAmp.vst3` folder to `%LOCALAPPDATA%\Programs\Common\VST3\`. Rescan and look for **DundasAmp** by **DundasDSP**. The VST3 supports mono and stereo tracks, with 32- and 64-bit audio.

**REAPER JSFX** — Use the included DundasAmp.jsfx. In REAPER, choose **Options → Show REAPER resource path in explorer/finder**. Put the file in `Effects/DundasDSP/` under that folder, creating the directory if needed. Rescan and search for **JS: DundasAmp**.

**Upgrading** — Saved circuit selections convert to the corresponding component values. Check any automation on the old Stack selector, which now controls Mid Network. Sessions saved before 0.8.0 start with Negative Feedback 2 and the original Presence and Depth centers. For earlier open-loop breakup, turn Negative Feedback to 0. Projects from before 0.7.0 also use the new passive stack.

## Build and test

Extract the corresponding source ZIP to a short path and open PowerShell in its `DundasAmp` directory. The adjacent `vst3sdk` directory contains all SDK sources used by this build. Use Visual Studio 2022 with Desktop development with C++, the Windows SDK and CMake 3.25 or later. For a Git checkout, place the [pinned Steinberg SDK](https://github.com/steinbergmedia/vst3sdk/tree/9fad9770f2ae8542ab1a548a68c1ad1ac690abe0) alongside DundasAmp and initialize the four submodules listed in [third-party notices](THIRD-PARTY-NOTICES.txt).

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DBUILD_TESTING=ON
cmake --build build --config Release --target EditorTests DspTests PowerTests --parallel 5
ctest --test-dir build -C Release --output-on-failure -R "^(SignalPath|Editor|PowerStage)$"
python Parity.py build/VST3/Release/DundasAmp.vst3
```

The SDK validator runs during the build. To edit the preset bank, change Presets.py and run `python Presets.py`. This updates both the included C++ data and the standalone JSFX. Use `python Presets.py --check` to verify they agree. Run `python CircuitFit.py` to reproduce the filter and tone calculations with NumPy. The last command requires Python, NumPy and REAPER for Windows. It renders synthetic test signals in separate instances with a temporary configuration. See [validation results](TESTS.md) for coverage and limitations.

The two formats share parameter ranges and audio behavior. Their project states are independent. The first 14 VST3 parameters correspond to JSFX sliders 1–14. VST3 ID 14 is host bypass, corresponding to JSFX slider 21. Presence, interstage trims and input cuts use IDs and slider numbers 15–20. VST3 IDs 21–35 correspond to JSFX sliders 22–36 for slopes and pedal controls. The VST3 exposes EQ bypasses on IDs 36–39, six fields per slot on IDs 40–183 and Master, Sag and Depth on IDs 184–186. JSFX stores the graphic slots in project state rather than native slider lanes and exposes Master, Sag and Depth on sliders 37–39. VST3 IDs 187–191 and JSFX sliders 40–44 control bias for A, B, C, D and the power amp in order. Mid Network uses VST3 ID 192 and JSFX slider 45. Slope Resistor and Treble Capacitor use IDs 233–234 and sliders 49–50. Post EQ uses ID 193 for bypass and IDs 194–229 for the six slots. JSFX stores Post EQ in project state with the other four graphs. VST3 IDs 230–232 and JSFX sliders 46–48 control Negative Feedback, Presence Frequency and Depth Frequency, respectively. If you change the signal path, update both implementations and run the comparison.

The editor follows the conventions of [DundaStrip](https://github.com/raphael-foliveira/DundaStrip) and [DundasBus](https://github.com/raphael-foliveira/DundasBus).
