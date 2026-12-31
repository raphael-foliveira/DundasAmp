# DundasAmp

**A four-stage guitar amp by DundasDSP for Windows x64 VST3 hosts and REAPER JSFX.**

[Download the Windows VST3](https://github.com/raphael-foliveira/DundasAmp/releases/download/v0.2.0/DundasAmp-0.2.0-Windows-x64.zip) · [Download the JSFX](https://github.com/raphael-foliveira/DundasAmp/releases/download/v0.2.0/DundasAmp.jsfx) · [Installation](#installation) · [Build and test](#build-and-test)

Use **Drive** to set the overall amount of distortion. Then decide where it happens. Each of the three panels below the amp lets you filter the signal and set how hard it hits the next stage. Load your own speaker impulse or run the raw amp into your favorite cabinet plug-in.

![DundasAmp in Tight rhythm with the three interstage gains at 0 dB and the IR slot empty](DundasAmp.png)

## Why four stages?

A low note can use up a lot of headroom. Turn down Bass after distortion and the note gets quieter, but the clipping it caused is still there. Cut some bass **before** a stage and you change the way that stage responds to the whole chord.

DundasAmp puts that choice on the front panel. The seven large knobs cover the adjustments you might make between takes. The smaller controls let you change what each stage receives. You can keep the attack relatively clean and push the last stage, or drive the early stages harder and shape the harmonics they produce.

This is an original amp design. Its four soft saturation stages have different amounts and directions of asymmetry. The two voices change how Drive distributes gain across them. Both voices use the same signal path.

## First listen

1. Put DundasAmp on a dry guitar track. Start with DI peaks around −12 dBFS and choose **Tight rhythm** or **Open clean**.
2. Drag a mono or stereo WAV speaker impulse onto the plug-in. Leave the slot empty if you're using a cabinet plug-in after DundasAmp.
3. Play a muted low note followed by an open chord. Raise **A → B Low cut** from 150 to 185 Hz and listen to how the pick attack separates from the low end.
4. Set **A → B Gain** to −6 dB, **B → C Gain** to +3 dB and **C → D Gain** to +2 dB. This moves some of the distortion later in the chain. Use **Output** to match the level before comparing.
5. Ctrl-click any of the three Gain knobs to return it to 0 dB. Switch to **Unity** to hear the original DI at its recorded level.

![Custom Tight settings with less gain into B, extra gain into C and D, Presence at 6.5 and a test impulse loaded](Interstage.png)

The second screenshot uses a synthetic test impulse to illustrate the loader. No speaker IRs are bundled.

## Signal path

```text
Input → A → Low cut → High cut → Gain → B
          → Low cut → High cut → Gain → C
          → Low cut → High cut → Gain → D
          → Bass → Mid → Treble → Presence → IR → Output
```

**Input** controls the level entering A. **Drive** adjusts gain across all four stages. Each interstage **Gain** adds −24 to +12 dB to the drive of the stage on its right. At 0 dB it leaves the voice's gain curve intact. The stages are in series, so changes early in the chain also affect what reaches the later stages.

| Panel | What to listen for |
| --- | --- |
| A → B | Raise Low cut for tighter palm mutes. Lower it to let more of the fundamental drive B. |
| B → C | Try High cut around 4–6 kHz to soften the attack going into C. Add Gain to increase saturation there. |
| C → D | Roll off excess edge before the last stage or reduce Gain to leave more room for peaks. |

Turn either cut fully down to **0 Hz** to disable just that filter. The filters are first order. All three sets of filters and the four saturation stages run at 4× the project sample rate.

**Bass** is a shelf at 175 Hz, **Mid** a bell at 790 Hz and **Treble** a shelf at 2.6 kHz. **Presence** targets pick attack with a broad band at 3.6 kHz, from −6 to +6 dB. All four are flat at 5. **Output** follows the impulse loader. Check the OUT meter after changing an IR or adding gain. There is no automatic normalization, gate or limiter.

## Starting points

The **Voice** buttons change the gain curve and keep your knob positions. The **Preset** menu in VST3 and the two preset buttons in JSFX recall the full amp settings below. They leave the impulse and its on/off setting alone.

| Control | Tight rhythm | Open clean |
| --- | ---: | ---: |
| Voice | Tight | Clean |
| Input | 0 dB | 0 dB |
| Drive | 7 | 3 |
| Bass / Mid / Treble / Presence | 4 / 5 / 5.5 / 5 | 5 / 5 / 5 / 5 |
| A → B low / high cut | 150 / 8500 Hz | 45 / 12000 Hz |
| B → C low / high cut | 105 / 6800 Hz | 30 / 10500 Hz |
| C → D low / high cut | 55 / 10500 Hz | 20 / 13000 Hz |
| All three interstage gains | 0 dB | 0 dB |
| Output | −12 dB | −3 dB |

Drag vertically to adjust a knob. Hold Shift for fine changes or Ctrl-click to reset. In VST3, double-click to type a value and press Enter. Enter filter frequencies in Hz. In JSFX, **Native sliders** reveals REAPER's numeric controls.

**Unity** passes the original input, ignoring Output and the IR. The VST3 power button also bypasses the whole chain. The amp reports 20 samples of delay, including in Unity and bypass. That is about 0.42 ms at 48 kHz, before audio interface buffering.

## Impulse responses

Drop a WAV onto either editor or use **Load IR** in the VST3. Use the IR power switch to compare against the raw amp while keeping the file loaded. **Clear** removes it. The plug-in stores the impulse samples in the project, so reopening it does not depend on the original file path.

- Mono impulses apply to both channels. Stereo impulses process left and right separately. A mono VST3 bus uses the left IR channel.
- The VST3 reads 16-, 24- and 32-bit integer PCM and 32- or 64-bit float WAVs. JSFX uses REAPER's decoder.
- The loader keeps up to 250 ms or 32,768 frames per channel, whichever is shorter, at both source and playback rates. Leading silence is preserved. Longer tails are cut.
- A direct convolution head and partitioned FFT tail add no extra buffering delay. The VST3 crossfades IR replacements. For JSFX, change long IRs while stopped to avoid a possible click or CPU spike.

## Installation

**Windows x64 VST3** — Extract the [Windows package](https://github.com/raphael-foliveira/DundasAmp/releases/download/v0.2.0/DundasAmp-0.2.0-Windows-x64.zip). Close the host and copy the entire `DundasAmp.vst3` folder to `%LOCALAPPDATA%\Programs\Common\VST3\`. Rescan and look for **DundasAmp** by **DundasDSP**. The VST3 supports mono and stereo tracks, with 32- and 64-bit audio.

**REAPER JSFX** — Download [DundasAmp.jsfx](https://github.com/raphael-foliveira/DundasAmp/releases/download/v0.2.0/DundasAmp.jsfx). In REAPER, choose **Options → Show REAPER resource path in explorer/finder**. Put the file in `Effects/DundasDSP/` under that folder, creating the directory if needed. Rescan and search for **JS: DundasAmp**.

**Upgrading from the 0.1.0 preview** — Keep a backup outside the scan paths and replace the existing copy in its original location. The VST3 class ID and existing automation IDs are unchanged. Earlier settings open with the new interstage gains at 0 dB. Save a copy of your project before upgrading if you might need to go back.

## Build and test

Use Visual Studio 2022, CMake 3.25+ and the [Steinberg VST3 SDK](https://github.com/steinbergmedia/vst3sdk) 3.8 source tree with submodules. Set `VST3_SDK_PATH` to your checkout.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DVST3_SDK_PATH=C:/path/to/vst3sdk
cmake --build build --config Release --target EditorTests DspTests --parallel 5
ctest --test-dir build -C Release --output-on-failure -R "^(SignalPath|Editor)$"
python Parity.py build/VST3/Release/DundasAmp.vst3
```

The SDK validator runs during the build. The last command requires Python, NumPy and REAPER for Windows. It renders synthetic test signals in separate instances with a temporary configuration. See [validation results](TESTS.md) for coverage and limitations.

The two formats share parameter ranges and audio behavior. Their project states are independent. The first 14 VST3 parameters correspond to JSFX sliders 1–14. VST3 ID 14 is the host bypass. Presence and the three interstage trims use IDs 15–18 and JSFX sliders 15–18. If you change the signal path, update both implementations and run the comparison.

The editor follows the conventions of [DundaStrip](https://github.com/raphael-foliveira/DundaStrip) and [DundasBus](https://github.com/raphael-foliveira/DundasBus).
