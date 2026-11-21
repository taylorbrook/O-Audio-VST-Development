---
title: "Analog-style EQ: four RBJ biquad bands and a tanh stage, as built"
created: 2026-11-20
last_verified: 2026-11-20
juce_version: "8.0.15"
summary: "Build an analog-style EQ from four cookbook biquads (low shelf, two bells, high shelf) whose coefficients are rebuilt in place from stack arrays every 32 samples while a 30 ms ramp moves, then a fixed 2 tanh(x/2) stage with unity small-signal gain that reads -0.68 dB and 1.96 % THD on a 0 dBFS sine, without oversampling; no passive, matched or transformer behaviour is modelled."
domain: dsp
type: algorithm
keywords: [analog-eq, eq, biquad, rbj-cookbook, shelving-filter, peaking-filter, bell-filter, saturation, tanh, waveshaper, coefficient-smoothing, arraycoefficients, realtime-safety, cramping, matched-z, passive-eq, transformer]
stages: [2]
agents: [dsp, research]
status: current
plugins: [O-AnalogEQ, O-Marimba]
---

# Analog-style EQ: four RBJ biquad bands and a tanh stage, as built

An analog-style EQ here is a fixed chain of four cookbook biquads (low shelf, low-mid bell, high-mid bell, high shelf) followed by a gentle tanh waveshaper; the "analog" is the band layout, the stepped Q and the saturation, not a circuit model.

- Rebuild biquad coefficients on the audio thread only from the stack-array factory, assigned into the existing coefficient object; never through the allocating reference-counted factory, whatever alias it is spelled under.
- Smooth frequency and gain, rebuild coefficients every few dozen samples while a ramp moves, and leave them untouched when nothing moves.
- Keep a bypassed band running and crossfade its output; a skipped biquad holds stale state and bursts when it is switched back on.
- Clamp every cutoff below Nyquist before building coefficients; a cookbook section asked for a frequency above Nyquist is unstable.
- Call the tanh stage what it is: a memoryless soft clip with unity small-signal gain and odd harmonics only, run without oversampling.

## Sources

| Path | Role |
|---|---|
| `plugins/O-AnalogEQ/Source/PluginProcessor.h` | shipped code |
| `plugins/O-AnalogEQ/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-AnalogEQ/tests/render-harness/main.cpp` | shipped test |
| `plugins/O-AnalogEQ/tests/check-param-cache.js` | shipped test |
| `plugins/O-AnalogEQ/CHANGELOG.md` | CHANGELOG |
| `plugins/O-AnalogEQ/CMakeLists.txt` | cmake |
| `plugins/O-AnalogEQ/.planning/architecture.md` | plugin research |
| `modules/effects/analog-eq-unit/cpp/AnalogEQUnit.h` | module header |
| `modules/effects/analog-eq-unit/README.md` | module README |
| `modules/effects/analog-eq-unit/module.yaml` | module manifest |
| `plugins/O-Marimba/Source/PluginProcessor.h` | shipped code |
| `plugins/O-Marimba/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Marimba/CMakeLists.txt` | cmake |
| `plugins/O-Marimba/CHANGELOG.md` | CHANGELOG |
| `modules/juce_dsp/processors/juce_IIRFilter.h` | JUCE 8.0.15 source |
| `modules/juce_dsp/processors/juce_IIRFilter.cpp` | JUCE 8.0.15 source |
| `modules/juce_dsp/processors/juce_IIRFilter_Impl.h` | JUCE 8.0.15 source |
| `modules/juce_dsp/processors/juce_ProcessorDuplicator.h` | JUCE 8.0.15 source |
| `modules/juce_dsp/widgets/juce_WaveShaper.h` | JUCE 8.0.15 source |
| `modules/juce_core/containers/juce_Array.h` | JUCE 8.0.15 source |
| (memory: `pattern_arraycoefficients_rt_safe_iir`) | memory slug |
| (memory: `pattern_biquad_family_switch_and_near_nyquist_park_click`) | memory slug |
| (memory: `pattern_stereo_in_mono_out_buffer_width_lies`) | memory slug |
| (memory: `pattern_gate_stimulus_below_threshold_is_vacuous`) | memory slug |
| W3C Audio Working Group (ed. R. Toy, after R. Bristow-Johnson), Audio EQ Cookbook, Working Group Note 08 June 2021 (https://www.w3.org/TR/audio-eq-cookbook/, fetched 2026-11-20) | external |
| M. Vicanek, Matched Second Order Digital Filters, 14 February 2016 (https://vicanek.de/articles/BiquadFits.pdf, fetched 2026-11-20) | external |
| D. T. Yeh and J. O. Smith, Discretization of the '59 Fender Bassman Tone Stack, DAFx-06 (https://ccrma.stanford.edu/~dtyeh/papers/yeh06_dafx.pdf, fetched 2026-11-20) | external |

All paths read at `a938612e01d3`.

## Problem

A four-band EQ with shelves at the ends and two bells in the middle is the first EQ most people write, and in real time it fails in a handful of predictable ways: the coefficients change whenever a knob moves, the convenient factory that makes them allocates, a coefficient that jumps once per block zips, a switched-off band keeps old samples in its state, and a cutoff near or past Nyquist breaks the formula. On top of that sits the word "analog": it invites a reader to assume circuit behaviour (passive boost and cut that interact, transformer colour, a bandwidth that matches the analog curve up to Nyquist) that a cookbook biquad chain does not have.

Biquad theory, the cookbook formulas, bilinear-transform warping and the matched-response techniques are in [parametric-eq-filter-design](parametric-eq-filter-design.md), sections "2.3 Robert Bristow-Johnson's EQ Cookbook", "9. Frequency Warping and Compensation" and "10. Matched Analog Response Techniques"; this doc records what the suite's analog-style EQ builds, its numbers, and what it does not model. A state-variable (topology-preserving) filter is the other way to build these bands with smooth modulation; [subtractive-filters-zdf-svf](subtractive-filters-zdf-svf.md) covers it.

## Algorithm

Notation: fs the sample rate, f0 a band's frequency, g its linear amplitude gain (g = 10^(dB/20)), A = sqrt(g) the cookbook's amplitude, Q the quality factor, x and y a sample in and out, N the coefficient-update chunk in samples.

### Signal chain

Mono or stereo, input width equal to output width (an asymmetric layout is refused, see Pitfalls). Per block: low shelf, low-mid bell, high-mid bell, high shelf, then the tanh stage, then a ramped output gain. Each band is one second-order section per channel; the channels share one coefficient object, so one rebuild retunes both.

### The four bands

- **Shelves.** The cookbook low and high shelf, with Q fixed at 0.707. In the cookbook's terms that is a shelf slope S = 1 at every gain: the steepest shelf that stays monotonic. f0 is the shelf midpoint, where the response passes half the dB gain; the high shelf reaches its full gain exactly at Nyquist.
- **Bells.** The cookbook peaking section. Its Q is defined so that a boost of N dB followed by a cut of N dB at the same Q and f0 is a wire, so boost and cut are mirror images and the bandwidth does not change with gain (constant Q in the sense of [parametric-eq-filter-design](parametric-eq-filter-design.md), section "7.1 Constant-Q vs. Proportional-Q"). Q is a three-way choice, not a continuous control: 0.5, 1 and 2, which are 2.54, 1.39 and 0.71 octaves between the half-gain points in the analog limit.
- **Ranges.** Frequencies are skewed (skew 0.3), so the middle of a knob sits low in its range: 77 Hz on the 30-500 Hz shelf, 3.8 kHz on the 2-20 kHz shelf. Gains run ±12 dB in 0.1 dB steps; the exact figures are in Key numbers.
- **Gain argument.** The coefficient factory takes the linear gain g and takes its square root itself; passing dB, or A, gives the wrong curve.
- **Warping.** The cookbook pre-warps f0 and readjusts the bell bandwidth for the bilinear transform. Nothing else compensates: a bell's gain is forced back to 0 dB at Nyquist, so a high bell's upper skirt is pulled down (cramping, numbers in Key numbers).

### The coefficient path

Parameters are read once per block through pointers resolved when the processor is constructed. Frequency and gain each pass through a linear 30 ms smoother (linear in Hz and in dB), seeded to the current value at prepare time so nothing sweeps from zero on load. A band is moving while either smoother ramps, when its Q choice changed, or on the first block after prepare. If any band moves, the block runs in chunks of N = 32 samples (never more than the scratch buffer); at each chunk start every moving band advances its smoothers by the chunk length and rebuilds from the end-of-chunk values, so the last chunk of a ramp lands exactly on the target. If nothing moves, the block runs in one pass and no coefficient is touched.

Excerpt at `a938612e01d3` (Sources: shipped code; grep `*lfFilter.state = ArrayCoeffs::makeLowShelf(`):

```cpp
            if (lfMoving)
                *lfFilter.state = ArrayCoeffs::makeLowShelf(
                    currentSampleRate, clampFreq(lfFreqSm.skip(n)), 0.707f, dBtoGain(lfGainSm.skip(n)));
            if (lmfMoving)
                *lmfFilter.state = ArrayCoeffs::makePeakFilter(
                    currentSampleRate, clampFreq(lmfFreqSm.skip(n)), qValues[lmfQ], dBtoGain(lmfGainSm.skip(n)));
            if (hmfMoving)
                *hmfFilter.state = ArrayCoeffs::makePeakFilter(
                    currentSampleRate, clampFreq(hmfFreqSm.skip(n)), qValues[hmfQ], dBtoGain(hmfGainSm.skip(n)));
            if (hfMoving)
                *hfFilter.state = ArrayCoeffs::makeHighShelf(
                    currentSampleRate, clampFreq(hfFreqSm.skip(n)), 0.707f, dBtoGain(hfGainSm.skip(n)));
```

`ArrayCoeffs` is the JUCE array-coefficient factory: it returns the six cookbook numbers in a stack array. Assigning that array into the shared coefficient object normalises by a0 and writes five values into storage that already holds eight slots (the shared object is built as a second-order set at construction), so nothing allocates. The reference-counted factory computes the same numbers and then wraps them in a new heap object; copying that object in also copies its storage through a temporary array, and dropping it frees it ([rt-coeffs-make-rt](juce8-realtime-safety-traps.md#rt-coeffs-make-rt)). A Q change is a step: the new Q is used from the next chunk, with no ramp.

Two guards sit in the same path. Every frequency is clamped to 0.99 × fs / 2 before a build. And the output gain uses the same 30 ms ramp; the JUCE gain stage's own default ramp is zero, which steps.

### Band on and off

Each band carries a 30 ms linear wet/dry ramp driven by its on/off switch, and the filter always runs. A band fully on filters in place; a band fully off filters into a scratch buffer whose samples are discarded, so its state keeps tracking the signal; a band in the middle of a ramp filters into scratch and blends per sample, advancing the ramp once per sample for all channels. The blend is linear in amplitude: wet and dry are the same signal filtered, so they add coherently and an equal-power pair would bulge.

### The saturation stage

y = 2 tanh(x / 2), applied to every sample after the four bands and before the output gain, when the stage is switched on. It is memoryless and odd-symmetric, so it adds odd harmonics only. Its slope at zero is 1, so small signals pass at unity gain; its output is bounded at ±2 (+6.02 dBFS). On a sine the loss and the distortion grow with level: −0.68 dB at the peak and 1.96 % THD (third harmonic −34.1 dB) at 0 dBFS, 0.52 % at −6 dBFS, 0.13 % at −12 dBFS. Because it follows the bands, a +12 dB boost drives it 12 dB harder. It runs at the host rate, so its harmonics fold back: the third harmonic of a 10 kHz tone at 48 kHz lands at 18 kHz. The on/off switch is read once per block and takes effect at once, with no crossfade.

### What the code does not model

Stated from the code: no gain-dependent (proportional) Q, no interaction between bands or between boost and cut, no pre-warp beyond the cookbook's own, no matched-magnitude or matched-pole design, no oversampling, no input drive control, no transformer, valve or tape stage, no memory or frequency dependence in the saturation, no tolerance or component spread between channels. Those options are in Alternatives not built.

## Module variant

The shared module `modules/effects/analog-eq-unit` carries the same four bands, the same ranges, the same Q choices and the same 2 tanh(x / 2) stage as O-AnalogEQ, and it is what O-Marimba runs in its effects chain. It forked from the plugin before the plugin's real-time fixes and never received them. Its coefficients are rebuilt in the process path through the allocating reference-counted coefficient factory, under a type alias whose spelling matches the legacy value-type coefficient class; see [rt-coeffs-make-rt](juce8-realtime-safety-traps.md#rt-coeffs-make-rt). The alias spelling also escapes the pattern rule that is meant to flag that factory, so a lint-clean copy of the call is still wrong.

| Facet | Plugin as built | `modules/effects/analog-eq-unit` |
|---|---|---|
| Coefficient API | stack-array factory, assigned into the shared coefficient object (no allocation) | allocating reference-counted factory under a type alias, dereferenced and copied into the shared object (allocates and frees per rebuild) |
| Where coefficients are rebuilt | every 32 samples while a 30 ms frequency / gain ramp moves; untouched otherwise | in the process path, once per block whenever a value differs from the last block's (every block during automation), with no smoothing; also once in prepare |
| Saturation placement | after the four bands, before the ramped output gain; hard on/off per block | same order; output gain unramped (JUCE default ramp of zero) |
| Band ranges and Q | 30-500, 100-2000, 500-8000, 2000-20000 Hz; ±12 dB; Q 0.5 / 1 / 2; shelves 0.707 | identical; no Nyquist clamp, so at fs = 32 kHz a 20 kHz high shelf puts its poles at radius 1.50 to 2.05 (unstable) |
| Band on/off | 30 ms crossfade, filter always fed | hard branch: a band switched off is not fed and keeps stale state |
| Parameter lookup | 16 pointers resolved in the constructor; a name gate keeps it so | 16 lookups per block, each building its ID by concatenating the prefix and a literal into a new string on the audio thread |
| Version / consumers | O-AnalogEQ 1.5.7 | 1.4.0 (header comment still says 1.0.0); consumed only by O-Marimba as of 2026-11-20, through an include path in its `CMakeLists.txt` since O-Marimba 1.8.0; the master enable named in the module README is added by the consumer, not by the module |

## Key numbers

| Quantity | Value | Conditions | Source | Kind |
|---|---|---|---|---|
| Low shelf | 30-500 Hz, default 100 Hz; ±12 dB in 0.1 dB steps | frequency skew 0.3 (knob middle 77 Hz) | shipped code, grep `juce::NormalisableRange<float>(30.0f, 500.0f, 0.1f, 0.3f), 100.0f, "Hz"));` | measured as built |
| Bells | 100-2000 Hz default 500; 500-8000 Hz default 2000; ±12 dB | skew 0.3 | shipped code, grep `juce::NormalisableRange<float>(500.0f, 8000.0f, 0.1f, 0.3f), 2000.0f, "Hz"));` | measured as built |
| High shelf | 2000-20000 Hz, default 8000 Hz; ±12 dB | skew 0.3 (knob middle 3.8 kHz) | shipped code, grep `juce::NormalisableRange<float>(2000.0f, 20000.0f, 0.1f, 0.3f), 8000.0f, "Hz"));` | measured as built |
| Bell Q choices | 0.5 / 1 / 2 = 2.54 / 1.39 / 0.71 octaves; default 1 | half-gain bandwidth, analog limit; shelves Q 0.707 (slope S = 1) | shipped code, grep `static constexpr float qValues[] = { 0.5f, 1.0f, 2.0f }; // WIDE, MED, TIGHT` | derived |
| Saturation | 2 tanh(x / 2): 0 dB small-signal gain, ceiling +6.02 dBFS; 0 dBFS sine −0.68 dB peak, 1.96 % THD; −12 dBFS 0.13 % | any fs, no oversampling, after the bands | shipped code, grep `saturation.functionToUse = [](float x) { return std::tanh(x * 0.5f) * 2.0f; };` | derived |
| Parameter ramp | 30 ms linear (1440 samples at 48 kHz) on frequency, gain, band mix and output gain | 48 kHz | shipped code, grep `static constexpr float kSmoothingSeconds = 0.03f; // 30 ms parameter ramp` | measured as built |
| Coefficient update | every 32 samples while moving: 45 rebuilds per ramp, 0.67 ms apart | 48 kHz; 42 per ramp at 44.1 kHz | shipped code, grep `static constexpr int   kSmoothingBlock   = 32;` | derived |
| Nyquist clamp | f0 ≤ 0.99 × fs / 2; the high shelf's top is clamped below fs = 40.4 kHz, the high bell's below 16.2 kHz | any fs | shipped code, grep `return juce::jmin(hz, nyquist * 0.99f);` | derived |
| Bell cramping | +12 dB, Q 2 bell at 8 kHz: one octave above reads +0.40 dB (analog +1.47 dB); 0 dB at Nyquist | fs = 44.1 kHz; +0.53 dB at 48 kHz, +1.20 dB at 96 kHz | shipped code, the peaking formula the excerpt calls, evaluated by script | derived |
| Saturation aliasing | third harmonic of 10 kHz folds to 18 kHz, 34 dB under the fundamental | 48 kHz, 0 dBFS sine | shipped code, grep `if (analogOn) saturation.process(context);` | derived |

## How it was verified

Gates are described, not re-run here. The render harness drives the real processor at 48 kHz in 64-sample blocks and reads each audio verdict off the rendered output; each audio gate carries a non-vacuity check that its stimulus really crosses its threshold (memory: `pattern_gate_stimulus_below_threshold_is_vacuous`).

- **Bus layout.** Stereo/stereo and mono/mono must be accepted and both asymmetric pairs refused. The asymmetric pair is the stimulus that matters: a symmetric pair passes on a build without the refusal too.
- **Output-gain ramp.** All bands and the saturation off, a DC bed of 0.5, the output gain stepped from 0 to +1.008 dB. The largest per-sample step through the change must stay under 10 times the ramp's own per-sample increment (the ramp is 1440 samples, so an unramped jump is about 1440 times larger), and a separation check requires the jump to exceed the allowance by more than ten times. Before the bed and after the ramp the level must read unity and +1.008 dB.
- **Band crossfade, falling edge.** An 80 Hz sine at 0.5 through a +12 dB low shelf at its default corner, the band switched off mid-render: the largest first difference through the switch must stay under 1.5 times the sine's own slew, measured on the same render before the switch.
- **Band crossfade, stale state.** The same band: 0.9 amplitude with the band on, then 0.02 with it off, then on again. The peak of the first 30 ms after re-enabling must stay within 1.5 times the settled quiet level.
- **Parameter-pointer name gate.** A static check that each cached pointer's name matches the parameter ID it holds, that the cache covers the layout in both directions, and that no per-block lookup survives outside the constructor; three negative controls (a swapped pair, a reintroduced lookup, a missing entry) each fail it.
- **Result.** The harness recorded 19 of 19 checks passing at the release that last ran it, with output byte-identical to the release before; the name gate 11 of 11.
- **No gate** compares the band responses with the cookbook, measures the saturation stage, hooks the allocator to prove the coefficient path allocation-free, checks the Nyquist clamp (it was checked with an auval render at 22.05 and 11.025 kHz when it shipped), or covers the shared module at all.

## Alternatives not built

- **Matched or magnitude-matched biquads.** The bilinear transform squeezes a response toward Nyquist; a matched design instead takes the poles from impulse invariance (so a peak does not narrow near Nyquist) and fits the numerator to unity gain at DC and to the analog prototype's magnitude at the centre or cutoff frequency (a simpler, more robust variant matches at Nyquist instead), all in closed form cheap enough to update at near sample rate; the same note reviews matched-Z, Orfanidis's prescribed-Nyquist-gain peaking EQ and Massberg's shelf (https://vicanek.de/articles/BiquadFits.pdf, fetched 2026-11-20). It trades a little more arithmetic per rebuild for an upper bell skirt that keeps its analog shape at 44.1 and 48 kHz. Not built: every band is the plain cookbook section, whose own pre-warp places f0 and the bandwidth correctly and nothing more (https://www.w3.org/TR/audio-eq-cookbook/, fetched 2026-11-20).
- **Passive-network interaction.** In a passive EQ or tone network the controls are not orthogonal: turning one moves the others' curves, and the filter coefficients follow complicated trajectories as the controls change; a symbolic analysis of the circuit gives the continuous-time coefficients in closed form, which a bilinear transform then discretises, or the network is built as a wave digital filter (https://ccrma.stanford.edu/~dtyeh/papers/yeh06_dafx.pdf, fetched 2026-11-20). Boost and cut on one frequency that do not cancel, and gain-dependent bandwidth ([parametric-eq-filter-design](parametric-eq-filter-design.md), section "7.1 Constant-Q vs. Proportional-Q"), are of this kind. It trades independent, predictable bands for the behaviour of one specific circuit, and needs that circuit's component values. Not built: the four bands are independent and each cut is the exact inverse of the same boost.
- **Transformer or valve stage models.** An audio transformer can be simulated as a wave digital filter built on the gyrator-capacitor analogy, coupled in both directions to the stage that drives it; measured output transformers distort only at low frequencies, below about 100 Hz and 30 Hz for the two units measured, and the model reproduces that (Paiva, Pakarinen, Välimäki and Tikander, Real-Time Audio Transformer Emulation for Virtual Tube Amplifiers (https://doi.org/10.1155/2011/347645, fetched 2026-11-20; abstract only)). It trades a memoryless curve for a stateful, frequency-dependent and level-dependent nonlinearity with parameters fitted to one unit. Not built: the saturation is a fixed memoryless tanh, the same at every frequency.

## Pitfalls

- **An allocating coefficient rebuild on the audio thread.** The reference-counted factory creates a heap object per call, and the object it replaces may be freed on the same thread; during automation that is an allocation and a free per block per band ([rt-coeffs-make-rt](juce8-realtime-safety-traps.md#rt-coeffs-make-rt)). Use the array form, assigned into the existing coefficient object (memory: `pattern_arraycoefficients_rt_safe_iir`); never hand-copy the six array values over the five stored ones.
- **An alias that hides the allocating class.** A type alias named like the legacy value-type coefficient class, which does not allocate, points at the allocating one; a lint rule or a reviewer that exempts the legacy name by spelling passes it. Read the alias, not the name.
- **String-built parameter IDs per block.** Concatenating a prefix and a literal into a parameter ID allocates a new string on every lookup; resolve the pointers once, outside the audio thread.
- **Change detection that fires every block.** A rebuild guarded by "the value differs from last block" rebuilds on every block of a ramp or an automation lane, which is exactly when a stepped coefficient zips and an allocating factory hurts most. Smooth, rebuild on a fixed chunk while moving, and skip the rebuild when nothing moves.
- **A hard band bypass.** Skipping a filter removes a whole shelf between two blocks (a click) and leaves its two state samples holding whatever it saw last, possibly minutes earlier and much louder, which bursts out on re-enable. Feed the filter always and crossfade its output. The same holds for an enable switch wrapped around a whole EQ unit.
- **Cutoffs at or past Nyquist.** A 20 kHz shelf at a 32 kHz host rate is past Nyquist; the cookbook section's poles land outside the unit circle. Clamp before the build. Below the clamp, a bell's gain is forced to 0 dB at Nyquist, so a high, narrow bell is lopsided at 44.1 and 48 kHz; that is cramping, not a bug in the formula.
- **The wrong gain argument.** The factory wants the linear gain g = 10^(dB/20) and takes its root itself; dB or A gives a curve that is wrong by a factor of two in dB or worse.
- **Calling a tanh stage gain-neutral.** Its small-signal gain is 0 dB, but a 0 dBFS sine loses 0.68 dB at the peak and a boosted band drives it harder; the claim holds only for quiet signals. Switching it on or off without a crossfade steps the waveform by up to 7.6 % of full scale on a 0 dBFS peak.
- **No oversampling under a waveshaper.** Its harmonics above Nyquist fold back as inharmonic tones; the stage is gentle enough that the folded third harmonic sits about 34 dB down at 0 dBFS, more than 50 dB down at −12 dBFS.
- **Switching a band's filter family.** A band that changes shape (shelf to bell, or high-pass to low-pass) mid-signal swaps coefficients whose states mean different things and clicks; a low-pass parked near Nyquist can blow up (memory: `pattern_biquad_family_switch_and_near_nyquist_park_click`). Each band here keeps one shape, so only its Q steps.
- **An asymmetric bus layout.** A duplicated filter prepared for the output channel count runs over a buffer as wide as the wider of input and output; with one filter and two channels the second channel indexes a missing filter (memory: `pattern_stereo_in_mono_out_buffer_width_lies`). Refuse asymmetric layouts and clamp the processed width to the prepared count.
- **A silent default.** The duplicated filter's shared coefficient object starts as all zeros, which outputs silence; build real coefficients in prepare or force a build on the first block, as both implementations do.

## As Built

Verified 2026-11-20 at `a938612e01d3`.

O-AnalogEQ is 1.5.7 in `plugins/O-AnalogEQ/CMakeLists.txt`; the newest release tag is `O-AnalogEQ-v1.5.4`, so 1.5.7 is installed, not published. O-Marimba is 1.16.3 in `plugins/O-Marimba/CMakeLists.txt`; the newest release tag is `O-Marimba-v1.16.0`, so 1.16.3 is installed, not published. `modules/effects/analog-eq-unit` is 1.4.0 in `modules/effects/analog-eq-unit/module.yaml`; modules ship inside plugins and carry no release tag.

History, from `plugins/O-AnalogEQ/CHANGELOG.md`: the saturation was retuned in 1.0.10 from tanh(1.5 x) × 1.1 (+4.35 dB small-signal gain) to 2 tanh(x / 2); 1.1.8 stopped rebuilding all four bands every block; 1.1.9 added the 30 ms smoothing with the array-coefficient rebuild every 32 samples and the 0.99 × Nyquist clamp; 1.5.1 added the band crossfade, the output-gain ramp and the bus-layout refusal; 1.5.3 cached the parameter pointers. O-Marimba added the module in 1.8.0 and its master EQ enable (default off) in 1.8.1; the module has received none of those fixes.

| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |
|---|---|---|---|---|---|
| O-AnalogEQ (bands and coefficient path) | shipped | 1.5.7 (installed, not published; newest tag O-AnalogEQ-v1.5.4) | the anchor of this doc: array-coefficient rebuild every 32 samples while moving (since 1.1.9), 0.99 × Nyquist clamp (1.1.9), band crossfade and output ramp (1.5.1), cached pointers (1.5.3) | `plugins/O-AnalogEQ/Source/PluginProcessor.cpp` (grep `*lfFilter.state = ArrayCoeffs::makeLowShelf(`) | a Q change steps with no ramp; no gate on the band responses or on allocation |
| O-AnalogEQ (saturation) | shipped | 1.5.7 (installed, not published; newest tag O-AnalogEQ-v1.5.4) | 2 tanh(x / 2) after the bands since 1.0.10, at the host rate | `plugins/O-AnalogEQ/Source/PluginProcessor.cpp` (grep `saturation.functionToUse = [](float x) { return std::tanh(x * 0.5f) * 2.0f; };`) | the on/off switch is a hard per-block switch (a step of up to 7.6 % of full scale on hot material); the design record still describes tanh(1.5 x), even harmonics, hard band bypass and an unramped output gain |
| O-Marimba | shipped differently | 1.16.3 (installed, not published; newest tag O-Marimba-v1.16.0) | runs the shared module (not the plugin's path) after body resonance and before the compressor; the whole unit sits behind a master enable, default off | `plugins/O-Marimba/Source/PluginProcessor.cpp` (grep `eqUnit.process(buffer);`) | every module defect below; the enable is a hard branch, so a disabled EQ's filters hold stale state and switching it on can click |
| `modules/effects/analog-eq-unit` | shipped differently | 1.4.0 (module; ships inside O-Marimba) | same bands and saturation; per the Module variant table: allocating coefficient rebuild, no smoothing, unramped output gain, hard band bypass, no Nyquist clamp, string-built parameter lookup | `modules/effects/analog-eq-unit/cpp/AnalogEQUnit.h` (grep `float gainFactor = std::pow(10.0f, lfGain / 20.0f);`) | open defect for `/improve`: coefficients rebuilt in the process path through the allocating factory ([rt-coeffs-make-rt](juce8-realtime-safety-traps.md#rt-coeffs-make-rt)); open defect: a parameter ID concatenated per lookup on the audio thread, 16 per block; also no smoothing or output ramp, stale state on band re-enable, an unstable high shelf above Nyquist at low host rates; the README calls it safe for the audio thread |
