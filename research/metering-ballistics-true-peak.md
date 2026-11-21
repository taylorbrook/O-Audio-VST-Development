---
title: "Metering: level detection, display ballistics, VU timing and true-peak"
created: 2026-11-20
last_verified: 2026-11-20
juce_version: "8.0.15"
summary: "Measure level in the processor as a max-hold the editor takes and resets, then smooth it for display on elapsed time, not per frame; the suite's meters send block sample peaks, the one processor-side VU sets a JUCE ballistics filter to 300 ms, which is a 47.7 ms power time constant reaching 99 % of a step in about 187 ms, and per-frame lerps of 0.5 / 0.08 give 24 / 200 ms time constants at 60 Hz but half that at 120 Hz."
domain: dsp
type: algorithm
keywords: [metering, meter-ballistics, peak-meter, sample-peak, true-peak, vu-meter, peak-hold, max-hold, frame-rate, requestanimationframe, gain-reduction-meter, loudness, k-weighting, bs-1770, ebu-mode, webview, display-smoothing]
stages: [2]
agents: [dsp, research]
status: current
plugins: [O-AnalogEQ, O-AnalogSaturation, O-Comp, O-Gain, O-Marimba, O-MultiBandCompressor, O-ParametricEQ]
---

# Metering: level detection, display ballistics, VU timing and true-peak

A level meter has two halves that live on different threads: the audio thread measures a level per block and hands it over, and the editor turns the stream of readings into a needle or a bar that moves at a chosen speed.

- Publish a max-hold from the audio thread (raise with compare-exchange, take with exchange); a plain store read by a 30 Hz timer shows one block in many and drops the peaks between.
- Run display ballistics on elapsed time (dB per second, or a factor raised to the frame count); a fixed factor per animation frame doubles its speed on a 120 Hz display.
- State a time constant, the frame rate it holds at and the 99 % time; the 300 ms of a VU is a rise time to 99 %, not a filter time constant and not a JUCE ballistics-filter setting.
- Keep compressor detector attack and release out of the meter's ballistics; a gain-reduction meter shows the detector, an input or output meter should not.
- Call a sample peak a sample peak: true-peak needs an oversampled detector, and a peak-sample meter under-reads between samples.

## Sources

| Path | Role |
|---|---|
| `plugins/O-Comp/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Comp/Source/PluginEditor.cpp` | shipped code |
| `plugins/O-Comp/Source/ui/public/index.html` | shipped code |
| `plugins/O-Comp/CHANGELOG.md` | CHANGELOG |
| `plugins/O-MultiBandCompressor/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-MultiBandCompressor/Source/PluginEditor.cpp` | shipped code |
| `plugins/O-MultiBandCompressor/Source/DSP/Compressor.h` | shipped code |
| `plugins/O-MultiBandCompressor/Source/ui/public/js/app.js` | shipped code |
| `plugins/O-MultiBandCompressor/Source/ui/public/css/styles.css` | shipped code |
| `plugins/O-MultiBandCompressor/CHANGELOG.md` | CHANGELOG |
| `plugins/O-AnalogEQ/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-AnalogEQ/Source/PluginEditor.cpp` | shipped code |
| `plugins/O-AnalogEQ/Source/ui/public/index.html` | shipped code |
| `plugins/O-ParametricEQ/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-ParametricEQ/Source/PluginEditor.cpp` | shipped code |
| `plugins/O-ParametricEQ/Source/editor/PeakHold.h` | shipped code |
| `plugins/O-ParametricEQ/Source/ui/public/index.html` | shipped code |
| `plugins/O-ParametricEQ/tests/meter-ballistics/run.sh` | shipped test |
| `plugins/O-ParametricEQ/tests/meter-ballistics/ballistics.mjs` | shipped test |
| `plugins/O-ParametricEQ/tests/render-harness/main.cpp` | shipped test |
| `plugins/O-ParametricEQ/CHANGELOG.md` | CHANGELOG |
| `plugins/O-AnalogSaturation/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-AnalogSaturation/Source/PluginProcessor.h` | shipped code |
| `plugins/O-AnalogSaturation/Source/PluginEditor.cpp` | shipped code |
| `plugins/O-AnalogSaturation/Source/ui/public/index.html` | shipped code |
| `plugins/O-AnalogSaturation/CHANGELOG.md` | CHANGELOG |
| `plugins/O-Marimba/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Marimba/Source/PluginEditor.cpp` | shipped code |
| `plugins/O-Marimba/Source/ui/public/js/app.js` | shipped code |
| `plugins/O-Gain/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Gain/Source/PluginProcessor.h` | shipped code |
| `plugins/O-Gain/Source/ui/public/js/app.js` | shipped code |
| `plugins/O-Gain/Source/ui/public/index.html` | shipped code |
| `plugins/O-Gain/tests/lufs-harness/main.cpp` | shipped test |
| `plugins/O-Gain/CHANGELOG.md` | CHANGELOG |
| `plugins/O-Gain/CMakeLists.txt` | cmake |
| `plugins/O-Gain/.planning/research/ARCHITECTURE.md` | plugin research |
| `modules/metering/vu-meter/README.md` | module README |
| `modules/metering/vu-meter/cpp/VUMeterBridge.h` | module header |
| `modules/metering/vu-meter/js/vu-meter.js` | module header |
| `modules/metering/vu-meter/module.yaml` | module manifest |
| `modules/juce_dsp/processors/juce_BallisticsFilter.h` | JUCE 8.0.15 source |
| `modules/juce_dsp/processors/juce_BallisticsFilter.cpp` | JUCE 8.0.15 source |
| (memory: `pattern_meter_reference_mark_must_contrast_with_bar_fill`) | memory slug |
| (memory: `pattern_vu_meter_needs_program_level_reference`) | memory slug |
| (memory: `critical_juce_oversampling_4x_fir_latency_is_fractional`) | memory slug |
| (memory: `pattern_oversampler_overruns_on_oversized_host_block`) | memory slug |
| (memory: `pattern_source_grep_gate_hits_configure_copied_module_js`) | memory slug |
| (memory: `pattern_gate_stimulus_below_threshold_is_vacuous`) | memory slug |
| ITU-R, Recommendation BS.1770-5 Algorithms to measure audio programme loudness and true-peak audio level (https://www.itu.int/rec/R-REC-BS.1770, fetched 2026-11-20) | external |
| IEC, IEC 60268-17:1990 Sound system equipment, Part 17: Standard volume indicators (https://webstore.iec.ch/en/publication/1216, fetched 2026-11-20; catalogue page only, standard text paywalled) | external |
| EBU, Tech 3341 Loudness Metering: EBU Mode metering to supplement EBU R 128 loudness normalization (https://tech.ebu.ch/docs/tech/tech3341.pdf, fetched 2026-11-20) | external |

All paths read at `a938612e01d3`.

## Problem

A meter answers two different questions with one moving shape. The level question is what the signal did since the last look: its largest sample, its mean power, its loudness. The display question is how fast the shape may move so a reader can follow it: an instant rise so a peak is not missed, a slower fall so it can be read, sometimes a held peak line. The suite splits the two across threads. The processor measures in the audio callback and stores a number in an atomic; an editor timer reads that number at 30 Hz or 60 Hz and pushes it into the WebView page; the page animates it on its own animation-frame clock, which the display sets (60 Hz on most screens, 120 Hz on high-refresh ones).

Each hand-off loses or bends something. A plain store in a callback that runs every 1.3 ms is read once per 33 ms, so most blocks are never seen. A smoothing factor applied once per animation frame is a different filter on a 120 Hz display. A number called "300 ms" in one API is a time constant, in another a rise time, in a third a cutoff period. And a compressor already has attack and release constants, which are easy to mistake for the meter's own.

Background on what VU, PPM, RMS and loudness meters are for, and which to read when, is in [gain-staging-metering-loudness-textbook-research](gain-staging-metering-loudness-textbook-research.md), section "2. Metering"; this doc records how the suite's meters are built and timed. How a compressor's detector and its gain-reduction readout work is in [dynamics-processing-compression-limiting](dynamics-processing-compression-limiting.md), section "14.2 Gain Reduction Metering"; the detector itself is covered by [sidechain-routing-and-detector-filtering](sidechain-routing-and-detector-filtering.md).

## Algorithm

Notation: x a sample, B the host block size in samples, fs the sample rate, f the display frame rate, dt the elapsed time between two frames in seconds, k a per-frame smoothing factor (the fraction of the remaining distance covered in one frame), tau a time constant, t99 the time an exponential approach takes to cover 99 % of a step (t99 = tau ln 100 = 4.61 tau), dB = 20 log10 of an amplitude.

### Stage 1: the level, measured on the audio thread

Every input and output meter in the suite starts from a block sample peak: the largest absolute sample of the block, taken per channel or as the maximum over the channels, converted to dB with a floor (−60 dB or −100 dB) or sent as a linear amplitude. None measures between samples (that is true-peak, under Alternatives not built), and only one also offers an average reading (RMS per block, a VU, momentary loudness) beside it.

The peak is handed to the editor in one of three ways, and the choice decides whether short transients reach the screen:

- **Last-writer store.** Each block overwrites the atomic. A 30 Hz reader sees the block that happened to finish last; at B = 64 and fs = 48 kHz that is one block in 25, so a transient in any of the other 24 is lost.
- **Max-hold, take and reset.** The audio thread raises the atomic only when the new peak is larger; the editor reads it with an exchange that resets it to the floor, so every block since the last read contributes.
- **Decaying hold in the processor.** The audio thread keeps a peak that falls by a per-block factor and stores that; a reader that misses blocks still sees a value no lower than the decay allows.

The max-hold publish, as one processor writes it:

Excerpt at `a938612e01d3` (Sources: shipped code; grep `while (db > prev && ! a.compare_exchange_weak(prev, db, std::memory_order_relaxed)) {}`):

```cpp
    static void raisePeak(std::atomic<float>& a, float db) noexcept
    {
        float prev = a.load(std::memory_order_relaxed);
        while (db > prev && ! a.compare_exchange_weak(prev, db, std::memory_order_relaxed)) {}
    }
```

The editor side is one exchange per timer tick that returns the held value and writes the floor back. Take-and-reset has its own trap when a host block is longer than a timer tick: ticks with no block in between read the floor, and a release on the page pulls the bar down on each of them (a sawtooth). The fix that ships keeps the last H reads per channel and shows their maximum, with H = min(16, ceil(1.3 B / fs × f) + 1) at the timer rate f = 60 Hz; 1.3 covers block completions that jitter by ±30 % of a block period. That gives H = 2 at 512 / 48 kHz, 3 at 1024 / 44.1 kHz and 5 at 2048 / 44.1 kHz, and adds at most H ticks of hold to a real drop.

The decaying hold is block-size independent only if the per-sample factor is raised to the block length. A peak with a 300 ms amplitude time constant falls by exp(−B / (fs × 0.3)) per block, a straight line in dB of 8.686 / 0.3 = 28.95 dB per second; applying the per-sample factor once per block instead freezes the meter.

### Stage 2: the display, animated on the page

The page holds a target (the last pushed level) and a shown value, and moves the shown value toward the target on each animation frame. Three forms ship:

- **Per-frame lerp.** shown += (target − shown) × k, with k chosen for rise or fall. The step per frame is fixed, so the time constant depends on the frame rate.
- **Per-frame factor scaled by elapsed frames.** The same lerp with k replaced by 1 − (1 − k)^n, n = dt × 60. This is exact at any frame rate: k is the fraction covered per 60 Hz frame.
- **Rate in dB per second.** shown = max(target, shown − r × dt): instant rise, linear fall at r dB/s, plus a peak line that holds for a fixed time and then falls at the same rate, never below the shown level.

The dB-per-second form as it ships, the only one with a gate:

Excerpt at `a938612e01d3` (Sources: shipped code; grep `function meterStep(state, target, dt)`):

```js
function meterStep(state, target, dt) {
    const floor = -60, rate = 20, holdS = 1;
    const t = Number.isFinite(target) ? target : floor;
    const level = Math.max(floor, t, state.level - rate * dt);
    let peak = state.peak, hold = state.hold + dt;
    if (level >= peak) { peak = level; hold = 0; }
    else if (hold > holdS) peak = Math.max(level, peak - rate * Math.min(dt, hold - holdS));
    return { level, peak, hold };
}
```

The page clamps dt to at most 0.1 s, so a frame after a stall does not drop the bar in one jump, and stops its animation loop when the level, the target and the peak are all at the floor.

### Deriving a time constant from a per-frame factor

A per-frame lerp is a one-pole filter sampled at the frame rate, so its time constant follows from k and f alone. Kind `derived` in Key numbers; the frame rate is the condition.

Pseudocode:

```text
tau(k, f)  = -1 / (f * ln(1 - k))          # seconds
t99(k, f)  = tau(k, f) * ln(100)           # 99 % of a step
fixed k at 60 Hz -> tau(k, 60); same k at 120 Hz -> tau(k, 60) / 2
elapsed-frame form: k60 = k, tau = -1 / (60 * ln(1 - k)) at every f
rate form:   speed s per second (factor 1 - exp(-s * dt * 60)) -> tau = 1 / (60 * s)
```

The lerps that ship run in the needle's angle, which is linear in dB, so tau is a time constant in dB, not in amplitude: a fall toward a −60 dB floor covers its first 20 dB fast and its last 20 dB slowly.

### Comparing with the VU's 300 ms

A standard volume indicator is specified by its pointer reaching 99 % of its steady reading in 300 ms for a sine burst at the reference level, with a small overshoot (IEC 60268-17; detail [UNVERIFIED], the standard text is paywalled). Two traps sit between that number and code. First, a filter with a 300 ms time constant is far slower than a VU: its t99 is 1.38 s. Second, the JUCE ballistics filter takes its attack and release "time" in milliseconds and sets its coefficient to exp(−2π × 1000 / (fs × time)), so a time of 300 is a time constant of 300 / 2π = 47.7 ms. In its RMS mode it smooths the squared signal and returns the square root, so a step in amplitude reaches 99 % when the power reaches 98.01 %, at 47.7 × ln(1 / 0.0199) = 187 ms, with no overshoot. A one-pole power follower matches the VU's 300 ms rise only with a power time constant of 300 / 3.92 = 76.6 ms, a ballistics-filter time of 481 ms; the overshoot needs a second-order filter.

None of the peak meters in the suite approaches a VU: a fast lerp on a block peak is a smoothed peak meter whatever the needle face looks like.

### Gain-reduction meters

A gain-reduction meter shows the compressor's own detector, so its motion is the compressor's attack and release, and that is correct. The suite's two compressors publish different quantities: the largest gain reduction computed in the block, or the detector's smoothed value at the block's last sample (the deeper of two when the detectors are unlinked). The page then draws it as a strip from 0 to 24 dB, a region scaled to 12 dB, or a 10 s history scaled to 30 dB. One compressor page adds its own peak line to the strip: it rises at once, holds for 15 ticks of the 30 Hz timer (500 ms) and falls 0.8 dB per tick (24 dB per second), counted in timer ticks rather than frames, so it does not depend on the display rate.

### The vu-meter module's contract

The shared module (`modules/metering/vu-meter`) has two halves. Its C++ bridge stores input and output levels in dB with a −60 dB floor as plain atomic stores, holds four auxiliary slots for gain reduction or envelope values, offers a peak-magnitude helper that takes the maximum over the channels, and builds the page call as a script string. Its JavaScript draws LED, bar and needle meters with defaults attack 0.4, release 0.15, range −60 to +3 dB and a 1 s peak hold. The 0.4 and 0.15 are rates, not per-frame fractions: the factor is 1 − exp(−speed × dt × 60), so the level smoothing is frame-rate independent with tau = 41.7 ms rising and 111 ms falling (33 % and 14 % per 60 Hz frame). The peak line after its hold falls by 5 % of its distance to the floor per frame, which is frame-rate dependent (0 to −20 dB in 8 frames: 133 ms at 60 Hz, 67 ms at 120 Hz) and can fall below the shown level. As of 2026-11-20 no plugin links the module; its `used_by` list is stale (see As Built).

## Key numbers

| Quantity | Value | Conditions | Source | Kind |
|---|---|---|---|---|
| Per-frame lerp, rise | k = 0.5; tau 24.0 ms, t99 111 ms | 60 Hz display; 12.0 ms / 55 ms at 120 Hz | shipped code, grep `const VU_ATTACK_SPEED = 0.5;` | derived |
| Per-frame lerp, fall | k = 0.08; tau 200 ms, t99 921 ms | 60 Hz display; 99.9 ms / 460 ms at 120 Hz | shipped code, grep `const VU_DECAY_SPEED = 0.08;` | derived |
| Elapsed-frame easing, rise / fall | k60 = 0.4 / 0.15; tau 32.6 / 103 ms, t99 150 / 472 ms | any display rate, frame step clamped at 10 frames | shipped code, grep `const ATTACK_SPEED = 0.4, DECAY_SPEED = 0.15;` | derived |
| Module easing, rise / fall | speed 0.4 / 0.15; tau 41.7 / 111 ms, t99 192 / 512 ms | any display rate | module header, grep `const factor = 1 - Math.exp(-speed * deltaTime * 60);` | derived |
| dB-per-second meter | instant rise; fall 20 dB/s; peak hold 1 s then 20 dB/s | dt clamped to 0.1 s; −60 to +6 dB face | shipped code, grep `const floor = -60, rate = 20, holdS = 1;` | measured as built |
| Frame-rate agreement of the dB/s meter | within 0.1 dB at 0.25, 0.5 and 1 s after a drop | 60 Hz vs 120 Hz frames | shipped test, grep `release at ${t} s` | measured as built |
| Ballistics-filter VU | time 300 ms rise and fall; power tau 47.7 ms; 99 % of a step in 187 ms | any fs; RMS mode | shipped code, grep `constexpr float  kVuBallisticsMs      = 300.0f;` | derived |
| Processor peak decay | amplitude tau 300 ms; 28.95 dB/s; no hold | per block, block-size independent | shipped code, grep `constexpr float  kPeakDecaySeconds    = 0.3f;` | derived |
| Take-and-reset hold depth | H = min(16, ceil(1.3 B / fs × 60) + 1): 2 at 512 / 48 kHz, 3 at 1024 / 44.1 kHz | 60 Hz editor timer | shipped code, grep `const int h = (int) std::ceil (jitterMargin * ticksPerBlock) + 1;` | measured as built |
| Blocks a last-writer store hides | 24 of 25 | B = 64, fs = 48 kHz, 30 Hz timer | shipped code, grep `startTimerHz(30);` | derived |
| Momentary loudness window | 400 ms block, 100 ms hop, published at every hop | K-weighted, sum of the channel mean powers | shipped code, grep `constexpr double kLufsBlockSeconds    = 0.4;` | measured as built |
| Gain-reduction peak line | hold 15 ticks (500 ms); fall 0.8 dB per tick (24 dB/s) | 30 Hz editor timer | shipped code, grep `const GR_PEAK_HOLD_TICKS = 15;` | measured as built |

## How it was verified

Gates are described, not re-run here; the frame-rate gate was also run once against the pinned page in a scratch copy while this doc was written.

- **Frame-rate ballistics gate.** A node script lifts the page's own dB-per-second step function by name from the shipped page (it must find exactly one copy), then runs it at 60 Hz and 120 Hz frames. A step from −60 to −6 dB must read −6 on the first frame at both rates; after a drop from −6 to −60 dB the level at 0.25, 0.5 and 1 s must agree within 0.1 dB between the two rates and with −6 − 20 t; the peak must hold −6 until 1.0 s (within one frame), read −16 ± 0.1 dB at 1.5 s and never sit below the level. The negative control rewrites the fall as a fixed step per frame (20 / 60 dB) and must make the two rates differ by more than 1 dB at 0.5 s. Result at the pin: PASS, and the control fires (−16.0 dB at 60 Hz against −26.0 dB at 120 Hz).
- **Take-and-reset hold gate.** The render harness feeds the shipping hold helper with 60 Hz reads of the processor's max-hold while blocks run in real time: a −6 dBFS 1 kHz sine for 3 s at 44.1 kHz with blocks of 1024, 2048 and 4096, at 48 kHz with 1024 and 4096, and at 192 kHz with 2048; every tick after the first H must read within 0.5 dB of −6 on both channels. The control sets H = 1 at 1024 / 44.1 kHz and must show empty reads. A second row jitters the block completions and runs an H − 1 control.
- **Momentary loudness gate.** An offline harness builds stereo pink noise, calibrates it to −18.00 LUFS with an independent K-weighting written from the Recommendation's 48 kHz tables, and runs the processor at 48 kHz in 480-sample blocks. Every closed 400 ms window after the first must read −18 ± 1 dB on the input and output columns, the processor's windows must agree with the reference's on the same hop grid to 0.05 dB, and the reading must differ from the same signal's RMS by more than 0.5 dB (the control that it is a loudness and not an RMS fallback). With +6 dB of gain the output column must read −12 ± 1 dB while the input stays at −18, and a second of silence must take both columns to the floor. The gate runs at 48 kHz only and does not exercise gating or integrated loudness.
- **No gate** covers the ballistics-filter VU timing, the per-frame lerp needles, the LED and fill meters, the elapsed-frame easing, the gain-reduction peak line or the module; their numbers in Key numbers are derived from source, not measured. A timing gate needs a step stimulus large enough to cross its threshold, or it passes vacuously (memory: `pattern_gate_stimulus_below_threshold_is_vacuous`).

## Alternatives not built

- **True-peak metering.** A sample-peak meter under-reads the waveform between samples; BS.1770 Annex 2 estimates the true peak by attenuating 12.04 dB, oversampling at least to 192 kHz (4× at 48 kHz, for example with an order-48, four-phase interpolating FIR), taking the absolute value and adding the 12.04 dB back, reported in dBTP; it notes that a peak-sample meter can under-read a pure tone at a quarter of the sample rate by 3 dB and real transients by several dB (https://www.itu.int/rec/R-REC-BS.1770, fetched 2026-11-20). It trades a polyphase filter per channel on the meter feed for a reading a delivery spec can use (EBU R 128 caps the true peak; Tech 3341 sets its tolerances). The oversampling filter's latency is fractional and only matters if the meter must line up with another reading ([rt-latency-int-cast](juce8-realtime-safety-traps.md#rt-latency-int-cast)), and an oversampler prepared for one block size must be fed host blocks in chunks of at most that size ([rt-oversampler-no-chunk](juce8-realtime-safety-traps.md#rt-oversampler-no-chunk)). Not built: every peak in the suite is a sample peak, and the one readout once labelled true-peak was relabelled sample peak.
- **Live EBU Mode readouts.** The shipped loudness path publishes K-weighted momentary loudness continuously and computes short-term (3 s) and gated integrated loudness only inside a timed measurement. EBU Mode asks for momentary and short-term readouts updated at 10 Hz or faster, integrated at 1 Hz or faster, their maxima, loudness range over the integrated span and the maximum true peak, with no further smoothing after the rectangular windows (https://tech.ebu.ch/docs/tech/tech3341.pdf, fetched 2026-11-20). It trades a running gating store and a loudness-range histogram for a meter that can sign off a mix against a delivery target. Not built.
- **A second-order VU needle.** Matching the standard volume indicator's 300 ms rise and its overshoot needs a second-order response on a rectified average, not a one-pole on a peak or on power (IEC 60268-17; detail [UNVERIFIED]). It trades a tuned two-pole filter, run on the audio thread so the display rate cannot move it, for a needle a user trained on hardware reads correctly. Not built: the suite's needles are smoothed peak meters and its one processor VU is a one-pole power follower.

## Pitfalls

- **A fixed factor per animation frame.** k = 0.5 per frame is a 24 ms time constant at 60 Hz and 12 ms at 120 Hz; the same meter falls twice as fast on a high-refresh display. Scale the factor by elapsed frames or use a rate.
- **The same number meaning two things.** A factor of 0.4 used as a per-60 Hz-frame fraction is a 32.6 ms time constant; 0.4 used as a rate in 1 − exp(−0.4 × dt × 60) is 41.7 ms. Copying the constant between the two forms changes the ballistics.
- **Treating a ballistics-filter time as a VU time.** The JUCE filter's "300 ms" is a 47.7 ms time constant; on power it reaches 99 % of an amplitude step in 187 ms, without overshoot. A design note asking for "300 ms rise to 99 %" is not met by passing 300.
- **A plain store read by a slower timer.** At 64-sample blocks most blocks are overwritten before the 30 Hz timer reads one, so short peaks are lost at random; use a max-hold taken with exchange, then hold over empty ticks when the host block is longer than a tick.
- **A second smoothing stage.** A CSS height or transform transition on a value that the page already eases, or that a 30 Hz push restarts every 33 ms, adds lag the ballistics do not account for; a 60 ms transition on a 30 Hz feed never settles between updates.
- **Compressor constants read as meter ballistics.** The detector's attack and release shape gain reduction and nothing else; an input or output meter that inherits them, or a document that lists them as meter timing, misstates both.
- **Folding channels into one meter.** The maximum over the channels reads a one-sided signal correctly; the mean of the left and right peaks reads it 6.02 dB low. A fill drawn linear in amplitude puts −20 dB at 10 % of the height, so the bottom 40 dB of a peak meter shares a tenth of the bar.
- **A sample-rate table with a silent default.** A filter table keyed by sample rate that falls back to its 48 kHz entry for any rate it does not list puts the filter's corners in the wrong place at 32, 176.4 or 192 kHz; compute the coefficients for the prepared rate instead.
- **A locale-formatted number in the page call.** A meter script built with printf-style "%f" follows the host's C locale and writes a decimal comma on a French-region system, which turns the call into a syntax error and freezes every meter; build the number with a locale-independent conversion.
- **Marks and scales.** A reference or target line must contrast with the bar fill at the height where the bar crosses it, not only with the empty track (memory: `pattern_meter_reference_mark_must_contrast_with_bar_fill`); a VU-style face mapped straight onto dBFS sits above the program level of most instruments, so anchor 0 VU to a reference such as −18 dBFS (memory: `pattern_vu_meter_needs_program_level_reference`).
- **Module adoption read from the manifest.** A module's `used_by` list is written by hand and lags; count consumers from the plugins' CMake files. Configure also copies module JavaScript into a gitignored folder of each plugin's page, so a grep over a working tree finds copies that ship from nowhere (memory: `pattern_source_grep_gate_hits_configure_copied_module_js`).

## As Built

Verified 2026-11-20 at `a938612e01d3`.

O-AnalogEQ is 1.5.7 in `plugins/O-AnalogEQ/CMakeLists.txt`; the newest release tag is `O-AnalogEQ-v1.5.4`, so 1.5.7 is installed, not published. O-AnalogSaturation is 1.8.3 in `plugins/O-AnalogSaturation/CMakeLists.txt`; the newest release tag is `O-AnalogSaturation-v1.8.0`, so 1.8.3 is installed, not published. O-Comp is 1.11.4 in `plugins/O-Comp/CMakeLists.txt`; the newest release tag is `O-Comp-v1.10.1`, so 1.11.4 is installed, not published. O-Gain is 1.10.1 in `plugins/O-Gain/CMakeLists.txt`; the newest release tag is `O-Gain-v1.9.5`, so 1.10.1 is installed, not published. O-Marimba is 1.16.3 in `plugins/O-Marimba/CMakeLists.txt`; the newest release tag is `O-Marimba-v1.16.0`, so 1.16.3 is installed, not published. O-MultiBandCompressor is 1.14.2 in `plugins/O-MultiBandCompressor/CMakeLists.txt`; the newest release tag is `O-MultiBandCompressor-v1.13.0`, so 1.14.2 is installed, not published. O-ParametricEQ is 0.12.1 in `plugins/O-ParametricEQ/CMakeLists.txt`; there is no release tag, so 0.12.1 is installed, not published. `modules/metering/vu-meter` is 1.0.0 in `modules/metering/vu-meter/module.yaml`; modules ship inside plugins and carry no release tag.

Where level and ballistics live, per plugin: every processor measures a block sample peak; O-Gain alone also runs ballistics on the audio thread (a decaying peak, a ballistics-filter VU and K-weighted momentary loudness, with short-term and gated integrated loudness inside its Learn measurement); every other plugin's ballistics, where it has any, run in its page. O-Gain wrote its 0 VU = −18 dBFS reference as one constant in 1.9.0, its post-gain VU pair arrived in 1.5.0, continuous momentary loudness on both columns in 1.6.0, the block-size-independent peak decay in 1.1.0, and the relabelling of its peak readout from true-peak to sample peak in 1.2.0. O-AnalogSaturation moved to a max-hold feed and frame-time easing in 1.7.0 and dropped a CSS transition that was smoothing a second time. O-ParametricEQ stopped using the vu-meter module in 0.9.0, when its page-drawn meter and its frame-rate gate shipped, and added the 1.3 jitter margin to its hold depth in 0.10.0. O-Comp and O-Gain fixed the locale-formatted meter call in 1.11.3 and 1.10.1. No plugin's `CMakeLists.txt` links the vu-meter module; its `module.yaml` `used_by` lists three plugins under pre-rename names and the registry lists none, and the constants O-AnalogSaturation shares with it (0.4 / 0.15) are used in a different formula.

VU 300 ms verdicts: none of the seven plugins matches the standard volume indicator's 300 ms rise to 99 %. O-Gain's ballistics-filter VU is the only average-responding meter and reaches 99 % in about 187 ms; every other meter is a peak meter whose rise is instant or tens of milliseconds.

| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |
|---|---|---|---|---|---|
| O-Gain (level, VU and peak) | shipped differently | 1.10.1 (installed, not published; newest tag O-Gain-v1.9.5) | processor-side: per-channel block peak with a 300 ms amplitude decay (28.95 dB/s, no hold), per-block RMS, and a ballistics-filter VU set to 300 ms rise and fall in RMS mode (power tau 47.7 ms, 99 % in about 187 ms, no overshoot): VU 300 ms match no; page bars −60 to 0 dB with a 60 ms CSS height transition on a 30 Hz push; 0 VU = −18 dBFS | `plugins/O-Gain/Source/PluginProcessor.cpp` (grep `vuBallisticsL.setAttackTime(kVuBallisticsMs);   // ANSI VU attack`) | the design record asks for a 300 ms rise to 99 % with overshoot, which a 300 ms ballistics-filter setting does not give; no gate on VU timing |
| O-Gain (loudness) | shipped | 1.10.1 (installed, not published; newest tag O-Gain-v1.9.5) | K-weighted momentary loudness, 400 ms window at a 100 ms hop, on the pre-gain and post-gain buffers since 1.6.0; short-term (30 hops) and integrated loudness with the −70 LUFS absolute and −10 LU relative gates computed only during Learn; sample peak in dBFS, not dBTP | `plugins/O-Gain/Source/PluginProcessor.cpp` (grep `const double absoluteGateThreshold = std::pow(10.0, (-70.0 + 0.691) / 10.0);`) | K-weighting coefficients exist only for 44.1, 48, 88.2 and 96 kHz; every other rate silently uses the 48 kHz set, so loudness reads wrong at 32, 176.4 or 192 kHz; the harness covers 48 kHz momentary only |
| O-ParametricEQ | shipped | 0.12.1 (installed, not published; newest tag none) | processor max-hold of the per-channel block peak taken by exchange; editor 60 Hz timer holds the last H reads; page dB-per-second ballistics: instant rise, 20 dB/s fall, 1 s peak hold then 20 dB/s, −60 to +6 dB, frame-rate independent: VU 300 ms match no (peak meter by design); vu-meter dropped in 0.9.0 | `plugins/O-ParametricEQ/Source/ui/public/index.html` (grep `function meterStep(state, target, dt)`) | none |
| O-AnalogSaturation | shipped | 1.8.3 (installed, not published; newest tag O-AnalogSaturation-v1.8.0) | processor max-hold of the block peak over all channels (compare-exchange), editor take-and-reset at 30 Hz; page needles ease by 0.4 rising and 0.15 falling per 60 Hz frame, scaled by real frame time (tau 32.6 / 103 ms at any rate): VU 300 ms match no; needle registered to the printed −20 to +3 scale since 1.7.0 | `plugins/O-AnalogSaturation/Source/ui/public/index.html` (grep `const ATTACK_SPEED = 0.4, DECAY_SPEED = 0.15;`) | the face is labelled like a VU scale but reads block peak in dBFS with 0 at full scale, with no program-level reference |
| O-AnalogEQ | shipped differently | 1.5.7 (installed, not published; newest tag O-AnalogEQ-v1.5.4) | last-writer store of the block peak (maximum over channels, −100 dB floor), read at 30 Hz; page needle lerps 0.5 rising and 0.08 falling per animation frame over −60 to +3 dB, snapping to rest within 2° (0.7 dB): tau 24 / 200 ms at 60 Hz, 12 / 100 ms at 120 Hz; VU 300 ms match no | `plugins/O-AnalogEQ/Source/ui/public/index.html` (grep `const VU_ATTACK_SPEED = 0.5;`) | frame-rate dependent ballistics; peaks between timer reads are dropped |
| O-Marimba | shipped differently | 1.16.3 (installed, not published; newest tag O-Marimba-v1.16.0) | same feed and the same per-frame lerp as the analog EQ (0.5 / 0.08, −60 to +3 dB, 2° snap), plus a compressor gain-reduction feed: VU 300 ms match no | `plugins/O-Marimba/Source/ui/public/js/app.js` (grep `const VU_ATTACK_SPEED = 0.5;   // Fast attack`) | frame-rate dependent ballistics; peaks between timer reads are dropped |
| O-Comp | shipped differently | 1.11.4 (installed, not published; newest tag O-Comp-v1.10.1) | last-writer store of the block peak over the main-bus channels (−60 dB floor) for input and output, and of the block's largest gain reduction; page lights 14 LED segments over −60 to 0 dB (4.3 dB each) from the raw value on every frame, no ballistics; gain reduction and detector envelope drawn as a 300-entry (10 s) history scaled to 30 dB; VU 300 ms match no | `plugins/O-Comp/Source/PluginProcessor.cpp` (grep `outputLevelDB.store(juce::Decibels::gainToDecibels(peakOutputLevel, -60.0f));`) | peaks between timer reads are dropped |
| O-MultiBandCompressor | shipped differently | 1.14.2 (installed, not published; newest tag O-MultiBandCompressor-v1.13.0) | last-writer store of per-channel block peaks; editor sends the mean of left and right as one linear 0-1 fill (CSS 30 ms ease-out), no dB scale; four band gain-reduction values are the detector's end-of-block smoothed value (deeper of two when unlinked), drawn over 0-24 dB in the strips and 0-12 dB in the analyzer regions since 1.13.0, with a peak line held 500 ms then falling 24 dB/s in timer ticks; VU 300 ms match no | `plugins/O-MultiBandCompressor/Source/PluginEditor.cpp` (grep `float inputLevel = (inputL + inputR) * 0.5f;`) | the left / right mean under-reads a one-sided signal by 6.02 dB; the linear fill compresses the bottom of the range; peaks between timer reads are dropped |
| `modules/metering/vu-meter` | not built | 1.0.0 (module; ships inside no plugin at the pin) | C++ bridge with plain stores and a −60 dB floor; JavaScript easing as rates (0.4 / 0.15, tau 41.7 / 111 ms, frame-rate independent); peak line falls 5 % of its distance to the floor per frame after a 1 s hold (frame-rate dependent) | `modules/metering/vu-meter/js/vu-meter.js` (grep `attackSpeed: 0.4,      // Fast attack`) | linked by no plugin `CMakeLists.txt`; `used_by` stale; its script builder still uses the locale-dependent "%f" form the plugins fixed; peak line can fall below the level |
