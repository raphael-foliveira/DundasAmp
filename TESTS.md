# DundasAmp 0.2.0 validation

Windows x64 Release build using Visual Studio 2022 and Steinberg VST3 SDK 3.8.0.

- The SDK validator passed 47 of 47 tests.
- Both CTest targets passed. SignalPath checks exact Unity and bypass delay at 44.1, 48, 96 and 192 kHz, channel isolation, nonfinite input, changing controls, decay, direct and FFT convolution boundaries through 32,768 taps, mono routing and live IR crossfades. It also checks the gain ratios at −24, 0 and +12 dB in both voices and verifies that each trim changes only its destination gain coefficient.
- A 3.6 kHz sine at low level measured −6 dB at Presence 0 and +6 dB at 10 relative to 5, within 0.001 dB.
- Editor loads the built VST3 in a native test host. It checks mouse drag, Ctrl reset, typed frequency, editing and resetting each interstage gain, loading both earlier state layouts, Presence input and reset, voice selection, power, WAV drop, convolution against a direct stereo reference, retention on invalid replacement, clear, project recall after removing the WAV and IR bypass.
- The [knob comparison](Knobs.png) used five identical knob settings at the same radii and colors on a shared backdrop. Against the local DundasBus continuous dial drawing, 0 of 61,600 pixels differed. Against DundaStrip's standard black dial, 5 pixels differed at the top tick. This check concerns the VST3 dial itself. The JSFX uses REAPER drawing primitives. Its seven main controls and nine interstage knobs were visually inspected inside REAPER.

## Cross-format renders

`Parity.py` started separate REAPER 7.86 processes with an isolated resource directory. Each 48-channel float WAV contains twelve VST3/JSFX comparisons on impulses, 440 Hz and 7100 Hz tones, seeded noise, a DC step and silence. The runs cover Tight, Clean, Unity, an embedded stereo IR, IR off, all six cuts off, Presence 0, Presence 10 with IR, each interstage gain at −12 dB in isolation, and all three gains adjusted on Clean with IR. The synthetic IR is 2050 frames at 48 kHz, with taps on both sides of convolution block boundaries. This also exercises resampling at 44.1 and 96 kHz.

| Rate | Largest absolute difference | Unity vs. input |
|---|---:|---:|
| 44.1 kHz | 5.56 × 10⁻¹⁷ or less | Exact |
| 48 kHz | 4.55 × 10⁻¹³ or less | Exact |
| 96 kHz | 9.10 × 10⁻¹³ or less | Exact |

Both formats passed. The 48 kHz IR output also matched independent time-domain convolution within 0.000001. Tests used synthetic signals only. They do not establish subjective guitar tone or hardware round-trip latency. The JSFX file reader was exercised using a test fixture and its saved IR data. A manual Explorer-to-JSFX drag and the VST3 Windows file picker were not exercised end to end.
