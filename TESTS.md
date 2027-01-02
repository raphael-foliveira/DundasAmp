# DundasAmp 0.9.2 validation

Windows x64 Release build using Visual Studio 2022 and Steinberg VST3 SDK 3.8.0.

## 0.9.2 release checks

The clean x64 build used the SDK source subset included in the corresponding source archive. All 47 Steinberg validator checks and the PowerStage, SignalPath and Editor tests passed. The preset generation check and circuit calculations passed.

REAPER 7.86 rendered 112 paired VST3 and JSFX cases per rate with isolated profiles. All 336 comparisons passed. Peak absolute differences were below 2.92 × 10⁻¹¹ at 44.1 kHz and 1.50 × 10⁻⁸ at 48 and 96 kHz. Power bypass and legacy Unity matched the input exactly.

A separate run compared both formats against the public 0.9.1 downloads at all three rates. Each format rendered two seconds of synthetic input through High Gain with an empty slot, then High Gain, Clean, Crunch and bypass with an embedded 12,000-frame stereo impulse at 48 kHz. The impulse used seeded noise with exponential decay. All 30 stereo outputs matched the corresponding 0.9.1 renders sample for sample. At 48 kHz the processed High Gain output also matched independent FFT convolution within 0.000001.

## 0.9.1 preset expansion

The original eight factory entries match v0.9.0 field for field. The DSP and state layout are unchanged. The new bank passed 47 SDK validator tests and all three CTest targets. Separate REAPER instances rendered 32 paired VST3 and JSFX cases per rate including all twelve presets, seven component combinations, five Post EQ shapes, six power tuning cases, the full EQ chain with an IR and Post EQ bypass. All 96 comparisons passed. Peak absolute differences were below 2.92 × 10⁻¹¹ at 44.1 and 48 kHz and 2.33 × 10⁻¹⁰ at 96 kHz. The full regression table below is from 0.9.0.

At 48 kHz, a decaying synthetic 98 Hz input with harmonics and seeded noise gave these raw RMS levels in dBFS, measured from 50 ms to one second. The test ran without a cabinet, pedal or graphical EQ. A tenfold increase in input level produced a 4.08 dB rise from Powerball and an 18.51 dB rise from Twin Normal. This illustrates the different amounts of compression. Actual levels depend on guitar, playing and IR.

| Input scale | Powerball | VH4 Ch 3 | JCM800 | Twin Normal |
| ---: | ---: | ---: | ---: | ---: |
| 0.035 | −20.14 | −19.10 | −25.93 | −32.22 |
| 0.140 | −17.19 | −16.23 | −17.20 | −20.47 |
| 0.350 | −16.06 | −15.25 | −14.48 | −13.71 |

## Tone Stack panel

The graph and audio path both matched 15 independent circuit reference points. SignalPath also checked the plotted gain at five frequencies across 160 combinations of sample rate, resistor, capacitor and network. The native editor test exercised all three starting points, the Loaded switch, typed 82.5 kΩ entry, custom circuit save and recall, Ctrl reset and all three prior saved circuits. A separate JSFX test loaded a previous 570 pF project in REAPER and recovered 47 kΩ, 570 pF and Loaded.

Scripted JSFX clicks exercised the three starting points and the network switch. Wheel input moved both knobs. Three graph readings at 80, 400 and 7200 Hz matched the independent 680 pF reference within 0.000001 linear gain. The audio comparisons below used the production DSP. The final editor update added per-button hover explanations.

## Validation coverage

- The SDK validator passed 47 of 47 tests.
- All three CTest targets passed. SignalPath checks exact bypass delay at 44.1, 48, 96 and 192 kHz, channel isolation, nonfinite input, changing controls, decay, direct and FFT convolution boundaries through 32,768 taps, mono routing and live IR crossfades. It also checks the gain ratios at −24, 0 and +12 dB in all three voices and verifies that each trim changes only its destination gain coefficient.
- Each input filter was 3.01 dB down at its cutoff for both slopes. At a decade into the stopband the filters measured 20 and 40 dB of attenuation respectively within 0.15 dB. The flat, enabled pedal at zero Drive and Level passed random samples unchanged. Mid cuts and boosts at 800 Hz matched the requested gain within 0.001 dB.
- A 3.6 kHz sine at low level measured −6 dB at Presence 0 and +6 dB at 10 relative to 5, within 0.001 dB.
- Editor loads the VST3 in a native test host. It checks mouse drag, Ctrl reset, typed frequency, editing and resetting each interstage gain, all eight slope switches, pedal on/off, Mid boost, reset and page switching, loading state layouts 1–9 including conversion of Unity to bypass, Presence input and reset, voice selection, power, WAV drop, convolution against a direct stereo reference, retention on invalid replacement, clear, project recall after removing the WAV and IR bypass. The installed binary also passed.
- Earlier validation of the unchanged knob drawing code in the [knob comparison](Knobs.png) used five identical knob settings at the same radii and colors on a shared backdrop. Against the local DundasBus continuous dial drawing, 0 of 61,600 pixels differed. Against DundaStrip's standard black dial, 5 pixels differed at the top tick. This check concerns the VST3 dial itself. The JSFX uses REAPER drawing primitives. A test-only JSFX copy injected clicks into its graphics handler in a separate REAPER process. REAPER saved the requested Crunch voice, bypass, input slope and all seven Mid boost settings.

## Factory presets

The 0.9.1 preset bank uses one table to generate C++ and JSFX settings. Presets.py verified both copies. CircuitFit.py independently computed the cut and tone values for the four Mesa and Peavey presets. It also checked the selected voice, stack and power band centers for the four new presets against the documented design choices. The [circuit notes](CIRCUITS.md) describe the approximations and their scope.

The VST3 host test applied all twelve parameter sets, checked the displayed preset identity against the parameters, rendered each setting and returned to Tight rhythm. SignalPath checked parameter limits and preservation of bypass, IR, pedal and graphic EQ settings. An instrumented JSFX copy in a separate REAPER instance simulated all twelve menu choices and checked all 41 parameters after each recall. These tests skip manual operation of the native popup menus.

For output trim, a separate mono test fed each preset a decaying synthetic 98 Hz signal with harmonics and seeded noise at 48 kHz, with the pedal off, no IR and flat graphical EQ. At an input scale of 0.14 the RMS outputs after the first 50 ms were −16.20 dBFS (Red), −16.23 (Orange), −16.26 (Rhythm) and −16.21 (Lead). The spread across these four presets was 0.06 dB on this test. At 0.035 it was 5.51 dB and at 0.35 it was 1.90 dB. The different gain structures respond differently as you play softer or harder.

No guitar DI or hardware amplifier was used for a listening comparison. Matching the two software formats and fitting the linear filters do not establish a sonic match to a specific physical amplifier.

## Bias

PowerStage measures a 1 kHz sine over one period at the internal rate of 192 kHz. Preamp stages receive a peak of 1.25 in isolation. The power stage receives 0.55 with Master 8 and Sag 0. Second harmonic amplitudes relative to the fundamental at the factory biases were 3.42%, 6.98%, 4.59%, 2.13% and 2.20% for A, B, C, D and power respectively. At +25% the ratios were 7.29% for each isolated preamp curve and 10.93% for the power curve. Reversing the sign reversed the second harmonic’s polarity. Centered stages measured below 10⁻¹² of the fundamental. These figures describe these test signals only.

With all five biases at +50%, Master 10 and a 200 Hz sine at 0.35 peak, the mean output during 0.5–1.0 seconds was −1.54 × 10⁻⁶. This exceeded the initial 10⁻⁶ steady-state target. The extended test checks the settling interval separately against 10⁻⁵ and retains the 10⁻⁶ steady-state target. Over 2.5–3 seconds the mean was −3.89 × 10⁻⁷ after level matching and output trim. The power path before level matching measured 1.44 × 10⁻¹⁶.

The native editor test covers signed entry, the inactive hint area, Defaults, Ctrl reset, returning from graphic EQ, previous states and saving all five controls. In earlier testing a JSFX copy in an isolated REAPER instance received simulated pointer events for page switching, reset and wheel adjustments. The host reported the expected slider values of +12, +23, −15, +7.5 and +1.

## Power stage

The default power stage uses Master 5, Sag 4, Feedback 2 and Bias +5%. A 1 kHz sine drove the isolated stage at 192 kHz for one second per peak amplitude. The last 100 ms were measured before automatic level matching. Gain change is relative to the quiet tone, with harmonic amplitudes relative to each tone’s fundamental.

| Input peak | Fundamental gain change | Second harmonic | Third harmonic |
| ---: | ---: | ---: | ---: |
| 0.10 | 0 dB | 0.00015% | 0.00050% |
| 0.50 | −0.11 dB | 0.10487% | 0.34588% |
| 1.00 | −1.12 dB | 1.34113% | 5.48386% |

The VST3 test verifies earlier state layouts and explicitly saved zeros. In an earlier REAPER test a new JSFX instance started at Master 5 and power bias +5%. Old projects without these controls loaded with 0 for missing values. A project containing only power controls retained Master 8 and bias 0. Projects with explicit values retained the tested pairs of Master and bias (3 and 0%, 2 and +5%, 7 and −7%).

PowerStage swept Master from 0 through 10 in steps of one, then jumped to 0, 10 and 0. Each position lasted 400 ms. The 48 kHz test used a 110 Hz sine plus a 660 Hz sine at 18% of the first sine's amplitude, with input scales of 0.015, 0.125 and 0.6. The test used Clean, Crunch and High Gain at Drive 3, 5 and 7 respectively with Sag 4, power bias +5%, Depth 0 and no IR.

Relative to Master 0, the largest RMS difference in the last 100 ms of each position was **0.2373 dB**. Over all 100 ms windows, including transitions, the largest difference was **0.4578 dB**. This measures average signal level before an IR. It does not guarantee constant peaks or equal perceived volume.

Depth at 10 added 8 dB at 105 Hz within 0.001 dB. At Master and Sag 10 with centered bias, an isolated power stage fed a constant 0.8 changed from 0.50156 initially to 0.24630 after 250 ms. After 750 ms of silence the first sample reached 0.50047 again. These measurements precede gain compensation. The tests also check symmetric clipping and peak compression.

### Feedback and band tuning

The power test checks the feedback equation at 21 loop gains, three biases, two supply levels and ten signal values, including silence and deep clipping. The largest permitted residual is 10⁻¹⁰. A separate test measures the third harmonic of a 1 kHz sine at 0.8 peak through the isolated power knee with centered bias and no sag. Negative Feedback settings 0, 2 and 10 produced 2.67667%, 2.12364% and 1.18306% third harmonic relative to the fundamental. These results apply to this drive level. Heavy clipping can give a different trend.

The native and 4× paths reached +8 dB at Depth centers of 50, 105 and 200 Hz and +6 dB at Presence centers of 1000, 3600 and 8000 Hz within 0.001 dB. Changing all three controls gave identical samples when Master and Depth were at zero and Presence was at 5.

The VST3 editor test verified typed input, Ctrl reset and save/restore of all three controls. In a separate REAPER instance, the instrumented JSFX received clicks on Tune and Done and wheel adjustments on all three knobs. The host reported Feedback 5.1, Presence Frequency 3870 Hz and Depth Frequency 108 Hz as expected.

## Tone stack and Post EQ

SignalPath compares the implemented passive circuit against an independent complex nodal solution from CircuitFit.py, including bilinear frequency warping and fixed recovery gain. All 15 amplitude checks passed within 0.000001 at 80, 400, 790, 3000 and 7200 Hz across the three stacks. The automation stress test includes all five graphic EQs. It exposed excessive peaks with simultaneous boosts. The build caps the signal at ±8 before the power stage and passes the original peak and decay checks.

The VST3 editor test checks stack selection via parameter changes, Ctrl reset, Post EQ point creation, bypass, reset, state recall and audible effect. In the earlier Post EQ test, an instrumented JSFX ran in a temporary REAPER instance. Scripted clicks selected the 500 pF stack, opened Post EQ, added a low shelf, high-pass, bell, high shelf and low-pass, then bypassed the graph. The saved project contained the selected circuit, all five shapes and the bypass flag. Both menu tests substituted a menu result for the native popup.

## Graphic EQ

The native editor tests check the DundaStrip band selection rules, dragging across shape boundaries, reusing disabled slots and state recall. An earlier local comparison of 1,800 impulse responses against DundaStrip at a common internal 192 kHz rate gave a maximum absolute difference below 7.1 × 10⁻¹². It covered five shapes, six frequencies, three gains, five Q values and four filter orders over 8,192 samples per comparison.

An earlier test-only JSFX copy received simulated pointer events inside REAPER. The saved state confirmed all five shapes, all four stage locations, reuse of a disabled slot, dragging a low shelf from 36 Hz to above 1 kHz without changing shape, and the Cranked preset's Master, Sag and Depth values.

## Full 0.9.0 cross-format renders

The tests ran the Windows VST3 and JSFX in separate instances of REAPER with a temporary configuration. Each row covers 108 paired renders. Signals included synthetic impulses, 440 Hz and 7100 Hz tones, seeded noise, a DC step and silence. The table reports upper bounds for the maximum absolute sample difference. The bypass and legacy Unity tests matched the input exactly.

| Sample rate | Amp and IR (32) | Input, interstage EQ and power (32) | Bias (16) | Presets, stack, Post EQ and power tuning (28) |
| --- | ---: | ---: | ---: | ---: |
| 44.1 kHz | 4.55 × 10⁻¹³ | 7.28 × 10⁻¹² | 7.28 × 10⁻¹² | 4.55 × 10⁻¹³ |
| 48 kHz | 1.50 × 10⁻⁸ | 2.92 × 10⁻¹¹ | 1.82 × 10⁻¹² | 2.92 × 10⁻¹¹ |
| 96 kHz | 7.46 × 10⁻⁹ | 1.50 × 10⁻⁸ | 1.82 × 10⁻¹² | 2.33 × 10⁻¹⁰ |

The 80 regression cases cover all voices, filter slopes, bypass, pedal EQ and drive, interstage gains, 24 preamp bands, Master, Sag, Depth, Presence, bias and IR. The other 28 comparisons cover the feedback and frequency extremes, the eight presets, seven alternate circuit settings at the same knob positions, five Post EQ shapes, all 30 bands together with a stereo impulse and Master off, and exact Post EQ bypass. The empty-IR fixture matches REAPER’s saved empty string encoding.

The synthetic IR has 2050 frames at 48 kHz, with taps on both sides of convolution block boundaries. This tests resampling at 44.1 and 96 kHz. The rendered flat pedal was sample-identical to the same Crunch setting with the pedal off. The 48 kHz IR output matched independent time-domain convolution within 0.000001. These tests do not establish subjective guitar tone or hardware round-trip latency. A manual Explorer-to-JSFX drag and the VST3 Windows file picker were not exercised end to end.

## VST3 IR tail optimization (SSE2, after 0.9.1)

The frequency-domain partition sum uses packed real/imaginary multiplication on
SSE2-capable x86 builds. Other targets retain the scalar implementation. The
128-tap direct head, FFT, partition order, resampling, IR exchange, amp/tone
stack, project state and 20-sample latency are unchanged. The JSFX continues to
use REAPER's FFT implementation; no change to its audio algorithm is needed.

`DspTests` additionally checks the complex partition accumulator against the
scalar expression and dense convolution against an independent direct reference
through 32,768 taps. Both SSE2 and forced-scalar builds passed the full
`DspTests` suite on Linux; `PowerTests` passed with SSE2. The SSE2
`DspTests` also passed under AddressSanitizer and UndefinedBehaviorSanitizer.

Reproduce the isolated benchmark with GCC (or equivalent C++17 compiler):

```sh
g++ -std=c++17 -O3 -DNDEBUG IRBench.cpp -o /tmp/amp-sse2
g++ -std=c++17 -O3 -DNDEBUG -DDUNDASAMP_FORCE_SCALAR_IR IRBench.cpp -o /tmp/amp-scalar
taskset -c 2 /tmp/amp-scalar
taskset -c 2 /tmp/amp-sse2
```

Ryzen 7 5800H, GCC 15.2, Linux, single logical CPU; medians of five warmed
passes, 96,000 stereo frames per pass, fixed seeded synthetic input and IR,
including the output digest in the timing. Full amp uses default parameters.
IR preparation is outside the timed span. No fast-math or target-specific
optimization flags. All ten 64-bit output digests matched between builds.

| IR length / rate | IR-only scalar → SSE2 (ms) | Full amp scalar → SSE2 (ms) |
|---|---:|---:|
| No IR / 48 kHz | 0.196 → 0.224 | 268.501 → 265.960 |
| 128 / 48 kHz | 19.817 → 19.593 | 287.803 → 284.295 |
| 2,048 / 48 kHz | 32.614 → 30.234 | 296.754 → 295.122 |
| 12,000 / 48 kHz | 69.407 → 54.274 | 333.491 → 320.415 |
| 32,768 / 192 kHz | 144.848 → 103.024 | 417.421 → 366.848 |

For the 250 ms IR at 48 kHz this is about 22% less convolution time and 4%
less full-engine time. At the 32,768-tap limit it is about 29% and 12%,
respectively. No meaningful change is expected without FFT tail partitions.
The benchmark measures elapsed time with a steady clock. Host scheduling and
other workloads can affect the results.

### Windows review for PR #1

On Windows x64 with Visual Studio 2022 and an Intel Core i7-12650H, the VST3
passed all 47 SDK validator checks and all three CTest targets. The forced
scalar build also passed DspTests. All ten IRBench output digests matched
across the two builds. The isolated convolution took less time for long IRs,
although full-amp timings varied between runs.

REAPER 7.86 rendered 112 paired VST3 and JSFX cases at each of 44.1, 48 and
96 kHz in separate test profiles. All 336 comparisons passed. The largest
absolute sample difference was below 1.50 × 10⁻⁸.

A separate comparison used the released 0.9.1 VST3 and the optimized VST3.
Both rendered the same 16 seconds of seeded stereo noise at 48 kHz through
a dense 12,000-tap stereo IR. All six renders had identical float samples.
The first 45,000 frames also matched an independent convolution of the raw
amp output within 9 × 10⁻⁸. Median REAPER process CPU time across three
offline runs per build was 3.09 s for 0.9.1 and 2.98 s for the optimized build.
The ranges overlapped. These timings include process startup and disk I/O,
so they cannot predict the change in real-time CPU usage.
