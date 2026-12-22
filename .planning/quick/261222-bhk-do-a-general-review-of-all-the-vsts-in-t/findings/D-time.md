# D-time: delay, stutter, tape-stop and reverb

All `measured` numbers come from standalone scratch harnesses compiled against the repo sources with a minimal JUCE stub (`/private/tmp/claude-501/s/884428528956/scratchpad/dtime`). No plugin binary was built or run. Plugin paths are relative to `plugins/`.

### O-DigiDelay (v1.9.5) — Minor issues
Clean digital delay: smoothed parameters, feedback clamped at 0.95, non-finite guard in the loop, padded buffer. Read: PluginProcessor.h/.cpp, NOTES. Not read: editor.
- **[O-DigiDelay-1] Medium · traced · new** — Zero tail reported when Feedback is below 1 %
  - Where: O-DigiDelay/Source/PluginProcessor.cpp:392
  - What happens: the single echo arrives up to about 2 s after the input, but the reported tail is 0. A host that trusts the tail can cut that echo at the end of a bounce or when it suspends the plugin. Factory "Subtle Doubler" and "Haas Widener" use feedback 0.
  - Why: `if (feedbackValue < 0.01f) return 0.0;` ignores the first echo.
  - Fix: return at least the maximum delay (about 2.03 s with spread and modulation).
- **[O-DigiDelay-2] Low · measured · new** — Repeats lose treble depending on the exact delay time
  - Where: O-DigiDelay/Source/PluginProcessor.cpp:326-338
  - What happens: with Mod at 0 and a delay that falls half-way between samples, each pass loses 0.53 dB at 10 kHz, 1.07 dB at 12 kHz and 2.53 dB at 15 kHz (48 kHz), so about 5 dB at 10 kHz after 10 repeats. A whole-sample delay loses nothing, so a small tempo change alters the tone of the repeats.
  - Why: the Lagrange read sits inside the feedback loop even when the delay is static.
  - Fix: round the settled delay to a whole sample when Mod is 0, as O-simpleReverb does.
- **[O-DigiDelay-3] Low · traced · new** — Feedback period is one sample too long
  - Where: O-DigiDelay/Source/PluginProcessor.cpp:336-338
  - What happens: echoes slip 1 sample per repeat. This matters only for short, pitched combs: at 1 ms / 48 kHz the period is 49 samples instead of 48 (36 cents flat); at 12 ms it is 3 cents flat.
  - Why: the popped sample is stored and pushed on the next iteration, so the loop is D+1.
  - Fix: pop before pushing in the same iteration, with the read delay adjusted so the first echo stays at D.

### O-ReverseDelay (v1.23.1) — Solid
Granular reverse delay with a carefully bounded feedback loop, block-size-independent scheduling and guarded loop filters. Read: ReverseGrain, CaptureBuffer, GrainScheduler, PluginProcessor.cpp:803-2960, the drive, drift and allpass parts of PluginProcessor.h. Not read: WindowLut.h, editor.
- **[O-ReverseDelay-1] Low · measured · new** — Drive aliases inside the loop at high settings
  - Where: O-ReverseDelay/Source/PluginProcessor.cpp:2634
  - What happens: at Drive 100 %, a 7 kHz tone at 0.5 peak folds to 13 kHz at -18.8 dB and to 1 kHz at -25.7 dB relative to the tone (48 kHz). At mid drive (ratio 2.83) these are -35.9 and -52.5 dB. Measured on the `tanh(d*x)/d` curve alone, not the whole loop.
  - Why: the tanh runs at the host rate and comes after the loop low-pass, so the low-pass only acts on the products one lap later.
  - Fix: first-order antiderivative anti-aliasing on `driveShape`, with its half-sample delay accounted for in the loop.
- **[O-ReverseDelay-2] Low · traced · new** — A non-finite input sample is stored in the capture ring
  - Where: O-ReverseDelay/Source/PluginProcessor.cpp:2712
  - What happens: one NaN from upstream is replayed by every grain that covers it until it ages out. With Freeze on, the ring recirculates its contents, so it stays until unfreeze.
  - Why: the guard at line 2657 protects the feedback state; the direct `inL + fbLw` write is not checked.
  - Fix: replace non-finite values with 0 at the push.

### O-Tapestop (v1.7.5) — Minor issues
Varispeed transport over a 26 s ring, with good guards, latched edges and a bitwise bypass. Read: dsp/*, PluginProcessor.cpp. Not read: editor.
- **[O-Tapestop-1] Medium · measured · new** — Continuous mode drifts seconds behind the mix
  - Where: O-Tapestop/Source/dsp/ContinuousMotion.h:109 (clamp), :281 (servo), :320 (Wobble drift)
  - What happens: simulated for 10 minutes at 48 kHz. Factory "Seasick" sits 0.5 s late on average and reaches 1.13 s. Random at depth 100 / chaos 50 / 1.2 Hz reaches 1.39 s. Wobble at depth 100 / chaos 100 reaches 5.5 s, mean 2.7 s. Wobble with chaos 0 stays within 0.02 s, and "Drunk Tape", "Loose Capstan" and "Pitch Tide" within 0.06 s. One random seed per case.
  - Why: the random component makes position debt wander, while the correcting servo is limited to ±0.2 % speed at every depth, and the live head stops it wandering the other way.
  - Fix: scale the servo clamp with the modulation peak (for example 10-15 % of it, never below 0.2 %).
- **[O-Tapestop-2] Medium · measured · new** — Fast playback aliases with no filtering
  - Where: O-Tapestop/Source/dsp/VarispeedVoice.h:144
  - What happens: at 2x speed a 15 kHz tone comes out at 18 kHz at full level (0.0 dB), and 13 kHz at 22 kHz. At 1.5x, 18 kHz lands at 21 kHz at -2.2 dB. This affects "Jump up", "Slam" and scratch curves on bright material at 44.1/48 kHz. Measured on the interpolator formula alone.
  - Why: Catmull-Rom interpolation has no band limit, and the tone filter is open at speeds of 1x and above.
  - Fix: use the grain-engine `BandlimitedReader`, already used by O-Polystutter, when |rate| > 1.
- **[O-Tapestop-3] Medium · traced · known-open** — Level dip in the resync crossfade
  - Where: O-Tapestop/Source/dsp/TapestopTransport.h (header note); improvements/2026-08-16-audit-queue.md, item 4 B2b
  - What happens: the project's own harness records a -6.21 dB dip. I did not re-run it.
  - Why: an equal-gain fade between two uncorrelated positions.
  - Fix: as queued. The square-root law recovers about 3 dB.
- **[O-Tapestop-4] Low · traced · new** — Tail reported as 0 s
  - Where: O-Tapestop/Source/PluginProcessor.cpp:920
  - What happens: while engaged, output can lag input by up to seconds, so the end can be cut on a bounce.
  - Why: constant 0.0.
  - Fix: report a fixed bound that covers the lag.

### O-Polystutter (v1.19.2) — Needs work
The trigger scheduler, slice snapshot and band-limited pitch-up are sound. The tape section and the control smoothing are well behind them. Read: RepeatLane, TapeDegrader, TriggerScheduler, PluginProcessor.cpp audio path. Not read: BandlimitedReader.h, preset values, editor.
- **[O-Polystutter-1] High · measured · new** — Wow and Flutter have no audible pitch effect
  - Where: O-Polystutter/Source/DSP/TapeDegrader.cpp:161-162
  - What happens: Wow at 100 % gives ±0.07 cent and Flutter at 100 % gives ±0.22 cent. The intended 2 % and 1 % would be about 34 and 17 cents. The tooltips promise a "warbly, lo-fi feel". What is heard is a 5-sample delay and slight treble loss switching in above 1 %.
  - Why: the depth multiplies a 5-sample base delay, so the delay moves by only ±0.1 and ±0.05 samples.
  - Fix: set the excursion to depth·fs/(2π·f) samples around a base delay large enough to hold it, and keep the line running so it does not switch in. Existing sessions and presets with these knobs up will change sound.
- **[O-Polystutter-2] Medium · measured · new** — Swing accumulates instead of alternating
  - Where: O-Polystutter/Source/DSP/RepeatLane.cpp:449-450, :551-552
  - What happens: at 100 % swing the onsets, in subdivisions, are 0.16, 1.32, 2.32, 3.48, 4.48, 5.64, 6.64, 7.80, so the eighth repeat is 0.80 late. The slice also starts at 0 and is restarted at 0.16. Heard on MIDI, manual and sparse triggers; frequent beat-sync retriggers hide it.
  - Why: every even repeat adds the offset to its interval and no odd repeat takes it back.
  - Fix: even intervals sub + s, odd intervals sub - s, with no added offset at the trigger.
- **[O-Polystutter-3] Medium · measured · new** — Moving PITCH during a repeat clicks
  - Where: O-Polystutter/Source/DSP/RepeatLane.cpp:223-224, :642
  - What happens: 0.1-semitone steps on a 200 Hz sine gave a largest sample-to-sample jump of 0.454, against 0.007 with the knob still.
  - Why: the read position is `effectivePosition * pitchRatio`, so a new ratio moves the whole position.
  - Fix: accumulate the read position by the ratio, or latch the ratio per repeat.
- **[O-Polystutter-4] Medium · traced · new** — Mix and lane level steps
  - Where: O-Polystutter/Source/PluginProcessor.cpp:1589-1601, :1567
  - What happens: Dry and Wet change in block-sized steps. Enabling a second lane drops the first by 6 dB at once, and disabling a lane cuts it mid-waveform. Lane volume is also set per block, but 1 % steps at 64 samples showed no measurable jump (0.0073 against 0.0069).
  - Why: gains are read once per block with no ramp, and wet is divided by the number of enabled lanes.
  - Fix: smooth dry, wet-per-lane and a per-lane enable gain over about 10-20 ms.
- **[O-Polystutter-5] Medium · traced · new** — Tail reported as 0 s
  - Where: O-Polystutter/Source/PluginProcessor.h:55
  - What happens: 16 repeats of 1/4 at 120 BPM last 8 s and can be cut on a bounce or by host suspension.
  - Why: constant 0.0.
  - Fix: report repeats × subdivision for the longest enabled lane.
- **[O-Polystutter-6] Medium · measured · new** — Saturation turns the signal down
  - Where: O-Polystutter/Source/DSP/TapeDegrader.cpp:122-138
  - What happens: at 100 % the level falls 11.6 dB for a full-scale sine and 6.4 dB at half scale, but 0.5 dB at 0.1. Crossing the 1 % threshold switches the tanh in with a level step on loud material.
  - Why: `tanh(drive*x)/drive` caps the output at 1/drive.
  - Fix: use a level-matched makeup gain and blend the shaper in from 0 %.
- **[O-Polystutter-7] Medium · measured · new** — Dropout rate depends on sample rate and is far too dense
  - Where: O-Polystutter/Source/DSP/TapeDegrader.cpp:246
  - What happens: at 10 % the output is muted 19 % of the time at 48 kHz and 31 % at 96 kHz. At 100 % it is 66 % and 77 %.
  - Why: the chance is `dropoutAmount * 0.001` per sample, not per second.
  - Fix: define events per second and divide by the sample rate. Changing the density itself will alter presets that use Dropout.
- **[O-Polystutter-8] Low · traced · known-open** — Retrigger fade is a recursive smoother (IN-01) and hiss is mono (IN-04)
  - Where: O-Polystutter/CODE_REVIEW.md, IN-01 and IN-04
  - What happens, why, fix: as recorded there.

### O-simpleReverb (v3.0.2) — Solid
Modern FDN, plate and spring engines with orthogonal mixing, per-line decay gains, whole-sample static reads and smoothed changes. No significant defect found. Read: dsp/*, ModulationFx.h, processor audio path. Not read: editor, render tests.

Measured T60 at 1 kHz, 44.1/48/96/192 kHz: Booth, Room, Hall, Ambient, Plate and Spring at a short and a long setting are all within about 5 % of target. The fixed 15 s tail covers the 14 s maximum decay.

### modules/effects/reverb-unit (v1.3.0) — Minor issues
8-line Householder FDN with series diffusion and shimmer. Read: ReverbUnit.h. Used by O-Marimba, O-GranulatorInstrument and O-Granulator. The matrix is lossless and the shimmer loop did not run away in any of 36 settings (size 0.25-1, shimmer 0.1-1, damping 0 and 0.5); every tail decayed to silence.
- **[reverb-unit-1] Low · measured · new** — One NaN stays in the reverb until it is cleared
  - Where: modules/effects/reverb-unit/cpp/ReverbUnit.h:283
  - What happens: after a single NaN input sample, every output sample was still non-finite 20 s later. Low because the callers mostly protect it: O-Granulator zeroes non-finite wet samples before the reverb, and O-Marimba guards its voice resonators. If one did get through in O-Marimba, the output guard (O-Marimba/Source/PluginProcessor.cpp:365) would turn it into silence rather than clear it. O-GranulatorInstrument's path into the reverb was not traced.
  - Why: `jlimit` passes NaN through, so it stays in the tank and damping filters.
  - Fix: check the tank write and clear the unit's state when it is non-finite.
- **[reverb-unit-2] Medium · measured · new** — Decay and level jump at the default Size
  - Where: modules/effects/reverb-unit/cpp/ReverbUnit.h:446-456 (delays), :353 (linear read)
  - What happens: at 48 kHz, Damp 0 and Mod 0, the 8 kHz T60 is 1.54 s at Size 0.45, 3.35 s at 0.50 and 2.04 s at 0.55. The steady wet level is +1.5, +7.0 and +2.2 dB. At 44.1 kHz, Size 0.50 gives 1.58 s and +1.4 dB. With Damp 0.2 and Mod 0.2 the level bump is about 1.5-2 dB, and with Damp 0.5 it is about 1-1.5 dB.
  - Why: at Size 0.50 and 48 kHz (or a multiple) all delays are whole samples, so the linear reads lose nothing. Any other size or rate low-passes every lap.
  - Fix: round the settled delays of the four unmodulated lines and use a higher-order read on the modulated four. The three consumers will sound brighter at most sizes.
- **[reverb-unit-3] Low · traced · new** — Shimmer reads at 2x with no band limit
  - Where: modules/effects/reverb-unit/cpp/ReverbUnit.h:387-425
  - What happens: content above a quarter of the sample rate folds back into the shimmer loop. Level not measured.
  - Why: no low-pass before the octave-up read. The grain is also a fixed 4096 samples, so 85 ms at 48 kHz and 21 ms at 192 kHz.
  - Fix: low-pass the shimmer input at about fs/4 and scale the grain with the sample rate.

**Opportunities**
- All eight channels receive the same diffused mono signal, so the diffuser adds echo density but no channel decorrelation. Different delay lengths per channel in each stage would give a denser, wider onset.
