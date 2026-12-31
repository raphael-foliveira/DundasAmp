# DundasAmp 0.6.1 validation

Windows x64 Release build using Visual Studio 2022 and Steinberg VST3 SDK 3.8.0.

- The SDK validator passed 47 of 47 tests.
- All three CTest targets passed. SignalPath checks exact bypass delay at 44.1, 48, 96 and 192 kHz, channel isolation, nonfinite input, changing controls, decay, direct and FFT convolution boundaries through 32,768 taps, mono routing and live IR crossfades. It also checks the gain ratios at −24, 0 and +12 dB in all three voices and verifies that each trim changes only its destination gain coefficient.
- Each input filter was 3.01 dB down at its cutoff for both slopes. At a decade into the stopband the filters measured 20 and 40 dB of attenuation respectively within 0.15 dB. The flat, enabled pedal at zero Drive and Level passed random samples unchanged. Mid cuts and boosts at 800 Hz matched the requested gain within 0.001 dB.
- A 3.6 kHz sine at low level measured −6 dB at Presence 0 and +6 dB at 10 relative to 5, within 0.001 dB.
- Editor loads the VST3 in a native test host. It checks mouse drag, Ctrl reset, typed frequency, editing and resetting each interstage gain, all eight slope switches, pedal on/off, Mid boost, reset and page switching, loading state layouts 1–6 including conversion of Unity to bypass, Presence input and reset, voice selection, power, WAV drop, convolution against a direct stereo reference, retention on invalid replacement, clear, project recall after removing the WAV and IR bypass. The installed binary also passed.
- The [knob comparison](Knobs.png) used five identical knob settings at the same radii and colors on a shared backdrop. Against the local DundasBus continuous dial drawing, 0 of 61,600 pixels differed. Against DundaStrip's standard black dial, 5 pixels differed at the top tick. This check concerns the VST3 dial itself. The JSFX uses REAPER drawing primitives. A test-only JSFX copy injected clicks into its graphics handler in a separate REAPER process. REAPER saved the requested Crunch voice, bypass, input slope and all seven Mid boost settings.

## Factory presets

The 0.6.1 preset bank uses one table to generate C++ and JSFX settings. Presets.py verified both copies. CircuitFit.py independently computed the cut and tone values for all four new sounds and verified the bank. The [circuit notes](CIRCUITS.md) describe the approximations and their scope.

The VST3 host test applied the eight parameter sets, checked the displayed preset identity against the parameters, rendered each setting and returned to Tight rhythm. SignalPath checked parameter limits and preservation of bypass, IR, pedal and graphic EQ settings. An instrumented JSFX copy in a separate REAPER instance simulated the eight menu choices and checked all 35 parameters after each recall. These tests skip manual operation of the native popup menus.

For output trim, a separate mono test fed each preset a decaying synthetic 98 Hz signal with harmonics and seeded noise at 48 kHz, with the pedal off, no IR and flat graphical EQ. At an input scale of 0.14 the RMS outputs after the first 50 ms were −16.22 dBFS (Red), −16.07 (Orange), −16.21 (Rhythm) and −16.25 (Lead). The spread was 0.18 dB on this test. At 0.035 it was 5.45 dB and at 0.35 it was 2.04 dB. The different gain structures respond differently as you play softer or harder.

No guitar DI or hardware amplifier was used for a listening comparison. Matching the two software formats and fitting the linear filters do not establish a sonic match to a specific physical amplifier.

## Bias

PowerStage measures a 1 kHz sine over one period at the internal rate of 192 kHz. Preamp stages receive a peak of 1.25 in isolation. The power stage receives 0.55 with Master 8 and Sag 0. Second harmonic amplitudes relative to the fundamental at the factory biases were 3.42%, 6.98%, 4.59%, 2.13% and 2.08% for A, B, C, D and power respectively. At +25% the ratios were 7.29% for each isolated preamp curve and 10.38% for the power curve. Reversing the sign reversed the second harmonic’s polarity. Centered stages measured below 10⁻¹² of the fundamental. These figures describe these test signals only.

With all five biases at +50%, Master 10 and a 200 Hz sine at 0.35 peak, the mean output during 0.5–1.0 seconds was −4.79 × 10⁻⁶. This exceeded the initial 10⁻⁶ steady-state target. The extended test checks the settling interval separately against 10⁻⁵ and retains the 10⁻⁶ steady-state target. Over 2.5–3 seconds the mean was −6.03 × 10⁻⁷ after level matching and output trim. The power path before level matching measured −2.24 × 10⁻¹⁶.

The native editor test covers signed entry, the inactive hint area, Defaults, Ctrl reset, returning from graphic EQ, previous states and saving all five controls. A test-only JSFX copy in an isolated REAPER instance received simulated pointer events for page switching, reset and wheel adjustments. The host reported the expected slider values of +12, +23, −15, +7.5 and +1.

## Power stage

The default power stage uses Master 5, Sag 4 and Bias +5%. A 1 kHz sine drove the isolated stage at 192 kHz for one second per peak amplitude. The last 100 ms were measured before automatic level matching. Gain change is relative to the quiet tone, with harmonic amplitudes relative to each tone’s fundamental.

| Input peak | Fundamental gain change | Second harmonic | Third harmonic |
| ---: | ---: | ---: | ---: |
| 0.10 | 0 dB | 0.00021% | 0.00069% |
| 0.50 | −0.15 dB | 0.14031% | 0.46902% |
| 1.00 | −1.33 dB | 1.35658% | 6.07586% |

The VST3 test verifies earlier state layouts and explicitly saved zeros. In a separate REAPER test a new JSFX instance started at Master 5 and power bias +5%. Old projects without these controls loaded with 0 for missing values. A project containing only power controls retained Master 8 and bias 0. Projects with explicit values retained the tested pairs of Master and bias (3 and 0%, 2 and +5%, 7 and −7%).

PowerStage swept Master from 0 through 10 in steps of one, then jumped to 0, 10 and 0. Each position lasted 400 ms. The 48 kHz test used a 110 Hz sine plus a 660 Hz sine at 18% of the first sine's amplitude, with input scales of 0.015, 0.125 and 0.6. The test used Clean, Crunch and High Gain at Drive 3, 5 and 7 respectively with Sag 4, power bias +5%, Depth 0 and no IR.

Relative to Master 0, the largest RMS difference in the last 100 ms of each position was **0.2122 dB**. Over all 100 ms windows, including transitions, the largest difference was **0.4561 dB**. This measures average signal level before an IR. It does not guarantee constant peaks or equal perceived volume.

Depth at 10 added 8 dB at 105 Hz within 0.001 dB. At Master and Sag 10 with centered bias, an isolated power stage fed a constant 0.8 changed from 0.50138 initially to 0.24630 after 250 ms. After 750 ms of silence the first sample reached 0.50029 again. These measurements precede gain compensation. The tests also check symmetric clipping and peak compression.

## Graphic EQ

The native editor tests check the DundaStrip band selection rules, dragging across shape boundaries, reusing disabled slots and state recall. A separate local comparison of 1,800 impulse responses against DundaStrip at a common internal 192 kHz rate gave a maximum absolute difference below 7.1 × 10⁻¹². It covered five shapes, six frequencies, three gains, five Q values and four filter orders over 8,192 samples per comparison.

A test-only JSFX copy received simulated pointer events inside REAPER. The saved state confirmed all five shapes, all four stage locations, reuse of a disabled slot, dragging a low shelf from 36 Hz to above 1 kHz without changing shape, and the Cranked preset's Master, Sag and Depth values.

## Cross-format renders

The 0.6.1 tests used the release VST3 and JSFX in a temporary REAPER profile. In addition to the 80 cases per rate below, all eight presets rendered in both formats. Their largest absolute differences were 3.73 × 10⁻⁹ at 44.1 kHz, 5.83 × 10⁻¹¹ at 48 kHz and 1.17 × 10⁻¹⁰ at 96 kHz or less.

`Parity.py` started separate REAPER 7.86 processes with an isolated resource directory. Each 128-channel float WAV contains 32 VST3/JSFX comparisons on impulses, 440 Hz and 7100 Hz tones, seeded noise, a DC step and silence. The runs cover all voices, both input cuts, all eight slopes individually and together, pedal flat, clean boost, light and heavy overdrive, changed mid frequency, power bypass and legacy Unity with IR. They also cover IR bypass, disabled filters, Presence extremes and interstage gain. The synthetic IR is 2050 frames at 48 kHz, with taps on both sides of convolution block boundaries. This also exercises resampling at 44.1 and 96 kHz.

The second 32 comparisons per rate exercise state layouts 5 and 6, all four graphic EQs, pass filter slopes, all 24 slots enabled together, bypass, and eight combinations of Master, Sag and Depth. A further 16 comparisons per rate in a 64-channel render test v6 defaults against v7, centered bias, each control at both endpoints, Master at zero and a mixed extreme setting. The table gives upper bounds on the largest absolute sample difference.

| Rate | Original 32 cases | EQ and power stage | Bias | Power bypass and legacy Unity vs. input |
|---|---:|---:|---:|---:|
| 44.1 kHz | 5.56 × 10⁻¹⁷ | 9.32 × 10⁻¹⁰ | 1.87 × 10⁻⁹ | Exact |
| 48 kHz | 4.55 × 10⁻¹³ | 4.66 × 10⁻¹⁰ | 1.17 × 10⁻¹⁰ | Exact |
| 96 kHz | 2.92 × 10⁻¹¹ | 3.73 × 10⁻⁹ | 3.73 × 10⁻⁹ | Exact |

All 88 comparisons passed at each rate. Default v7 output matched the same v6 settings sample for sample in each format. Power amp bias made no difference with Master at zero. In a separate REAPER run at 48 kHz, the archived 0.4.0 JSFX and the 0.5.0 JSFX produced sample-identical results on all 64 previous cases.

Both formats passed. The rendered flat pedal was sample-identical to the same Crunch setting with the pedal off. The 48 kHz IR output also matched independent time-domain convolution within 0.000001. Tests used synthetic signals only. They do not establish subjective guitar tone or hardware round-trip latency. The JSFX file reader was exercised using a test fixture and its saved IR data. A manual Explorer-to-JSFX drag and the VST3 Windows file picker were not exercised end to end.
