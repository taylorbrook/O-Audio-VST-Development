---
title: "Adaptive grain length via extrema sampling"
created: 2026-11-19
last_verified: 2026-11-19
juce_version: "8.0.15"
summary: "Frozen grains take their length from the span of the next K0 local extrema at their start, with K0 calibrated per snapshot and an offset solved so the clamped mean stays the grain size; as built, sparse-half grains run 5.78x the dense half at full adaptation."
domain: dsp
type: algorithm
keywords: [granular, grain-length, extrema-density, freeze, b-spline-derivative, calibration, signal-adaptive]
stages: [2]
agents: [dsp, research]
status: current
plugins: [O-GrainScatter]
promoted_from: plugins/O-GrainScatter/.planning/improvements/adaptive-grain-length/RESEARCH.md@0c90353905f2
---

# Adaptive grain length via extrema sampling

Signal-adaptive grain length makes each grain read from a frozen snapshot last longer over sparse material and shorter over dense material, while the grain size stays the mean length.

- Measure local density as the time span of the next K0 local extrema of the frozen snapshot's mid signal; long span = sparse, short span = dense.
- Fix K0 once per snapshot so the median span is 100 ms; never derive K from the grain size.
- Map span to length in the log domain with the adaptation amount as the exponent, clamp to the grain-size range, and solve one offset so the clamped mean equals the grain size.
- Spread the analysis over blocks at a fixed rate counted from the engage sample, so readiness is block-size independent; spawn fixed-length grains until it is ready.
- Fall back to the fixed length for fewer than 8 extrema, a loop under 0.2 s, or before readiness; with adaptation off the output must be bit-exact.
- Branch on an adaptation amount above zero; never run the log-exp morph at zero, because the round trip is not exact.

## Sources

| Path | Role |
|---|---|
| `plugins/O-GrainScatter/.planning/improvements/adaptive-grain-length/RESEARCH.md` | research (primary) |
| `plugins/O-GrainScatter/.planning/improvements/adaptive-grain-length/CONTEXT.md` | context |
| `plugins/O-GrainScatter/.planning/improvements/adaptive-grain-length/SUMMARY.md` | summary |
| `plugins/O-GrainScatter/.planning/improvements/adaptive-grain-length/VERIFICATION.md` | verification |
| `plugins/O-GrainScatter/.planning/improvements/adaptive-grain-length/research-scripts/extrema_proto.cpp` | prototype script |
| `plugins/O-GrainScatter/.planning/improvements/adaptive-grain-length/research-scripts/proto_output.txt` | prototype output |
| `plugins/O-GrainScatter/Source/dsp/ExtremaMap.h` | shipped code |
| `plugins/O-GrainScatter/Source/dsp/FreezeManager.h` | shipped code |
| `plugins/O-GrainScatter/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-GrainScatter/tests/adapt-gate/main.cpp` | shipped code (test) |
| `plugins/O-GrainScatter/tests/adapt-gate/RESULTS.txt` | shipped code (test) |
| `plugins/O-GrainScatter/CHANGELOG.md` | changelog |
| `plugins/O-GrainScatter/CMakeLists.txt` | cmake |

All paths read at `0c90353905f2`.

## Problem

A frozen snapshot played with one fixed grain length treats a sustained bass note and a burst of noise alike. The aim is a per-grain length that follows how much is happening where the grain starts, at no per-sample cost, with the grain size still meaning the average length and with nothing audible changing when the adaptation amount is zero.

The control signal comes from extrema sampling. Only that control signal is used here: the paper's sparse-domain reconstruction and its splice engine are not, and grains still read the snapshot through the normal [band-limited reader](band-limited-grain-reader-mipmap-polyphase.md).

Matthew Nielsen, "Keyframe Audio via Extrema Sampling", International Conference on Digital Audio Effects (DAFx-2026, Cambridge), 2026, pages not listed on the archive page. (https://dafx.de/paper-archive/details/TlJDjO6aNmuslUa9Ku9Pmg, fetched 2026-11-19). DOI: none assigned (DAFx archive checked 2026-11-19)

[granular-synthesis-2026-update](granular-synthesis-2026-update.md) cites the same paper under an older title; the archive title above is the one of record.

## Algorithm

Notation: y[i] is the snapshot loop signal, N its loop length in samples, M the number of kept extrema, n_j their sorted positions, G the grain size and a the adaptation amount in [0, 1], both in samples where a length is meant.

### The signal analysed

y is the mid channel, (left + right) / 2, of the loop as it is heard: the captured region minus the seam crossfade, with the equal-power seam blend applied by the analysis itself (the blend is applied at read time, so no stored copy holds it). The loop is periodic with period N. One array costs half of a two-channel analysis and gives one density per read point. Anti-phase side content cancels in the mid channel and reads as sparse; that is accepted.

### Extremum detection

- Derivative: d[i] = (y[i+1] − y[i−1]) / 2, the cubic B-spline derivative at the knot (eq. 3 of the paper). It is zero at Nyquist, so an alternating signal produces no extrema.
- Candidate: the sign of d[i] is nonzero and differs from the sign of the last nonzero d. Runs of exact zeros never fire, so digital silence yields no extrema.
- Position: n = (i − 1) + |d₋| / (|d₋| + |d[i]|), reverse linear interpolation of the derivative (eq. 4 and 5 of the paper), where d₋ is the last nonzero derivative.
- Value: v = the uniform cubic B-spline of y evaluated at n (eq. 1, 2 and 6 of the paper).
- Threshold: keep the candidate only when |v − v_kept| > ε, ε = 0.001 (−60 dBFS), against the last kept extremum, which gives hysteresis. Both sides of the test are B-spline values; the paper's own pseudocode tests the raw sample, which makes no practical difference to a density measure.

Excerpt at `0c90353905f2` (Sources: shipped code; grep `const float d = 0.5f`):

```cpp
            const float d = 0.5f * (y (i + 1) - y (i - 1));
            const int s = (d > 0.0f) - (d < 0.0f);
            if (s == 0)
                continue;
            if (sPrev != 0 && s != sPrev)
            {
                const float a0 = std::fabs (dPrev), a1 = std::fabs (d);
                const double nm = static_cast<double> (i - 1) + static_cast<double> (a0 / (a0 + a1));
```

Wrap: a warm-up pass over the last min(2048, N − 1) loop samples seeds the detector state and stores nothing; the main pass then runs i = 1 … N with circular neighbours (i = N is i = 0). Every stored position falls in [0, N), already sorted, and the extremum just after the seam is judged like any other. Positions are stored as float.

### Span at a read point

Unwrap the positions across periods: n̂_j = n_(j mod M) + N·⌊j / M⌋. Write K0 = k + f with integer k and fraction f.

- Forward grain at loop point p: m = index of the last extremum at or before p (−1 means the previous period's last), and L(p) = (1 − f)·n̂_(m+k) + f·n̂_(m+k+1) − n̂_m. This is the span of eq. 12 of the paper, with a fractional K.
- Reverse grain: anchor p at the start the grain would have with the fixed length, take m = the first extremum at or after p, and L(p) = n̂_m − [(1 − f)·n̂_(m−k) + f·n̂_(m−k−1)], so the span covers the audio the grain actually reads.
- L is floored at 1 sample. Each lookup is one binary search, O(log M), at spawn only.

### K0 calibration

K is not derived from the grain size. M counts extrema, so dense regions dominate it, and on a half-sine, half-noise snapshot the time-mean length overshoots badly (see the negative control under How it was verified). Instead K0 is fixed per snapshot:

1. Take P = 256 read points p_j = (j + ½)·N / P and T = 100 ms in samples.
2. Start from K0 = max(1, M·T / N), then run 4 fixed-point steps K0 ← clamp(K0·T / median_j L(p_j), 1, M − 2).
3. Store ln L_med, the log of the median span, and the sorted table r_j = ln L(p_j) − ln L_med.

### Mean-preserving length

len(p) = clamp(G·exp(a·(ln L(p) − ln L_med) + c), ℓ_lo, ℓ_hi), with ℓ_lo = 10 ms and ℓ_hi = 500 ms, the grain-size range.

- a acts as an exponent on the density contrast, which matters because the raw contrast between a low sine and noise is large.
- c is solved so the clamped mean over the P points equals G: the mean is monotone in c, so 40 bisection steps over c ∈ [−12, 12] suffice, and prefix sums over the sorted exp(a·r_j) make each evaluation two binary searches.
- c is re-solved only when the analysis generation, the grain size or the amount changes, and never at a = 0.
- Changing the grain size moves only c, so unclamped lengths scale exactly in proportion and nothing is re-analysed. Where the clamps bite, the mean wins over proportionality.
- Lengths are in output samples at every pitch; dividing the span by the playback rate would make the mean move with pitch.

### Spreading the analysis over blocks

Pseudocode:

```text
W = warm + N + 5 * 4096              # one unit per analysed sample, 4096 per calibration step
ready = engage + ceil(W / 32)        # 32 units per output sample
every block, before any spawn:
    quota = min(W, (blockEnd - engage) * 32)
    run detection chunks (2048 samples) and whole calibration steps until done >= quota
```

The block that contains the ready sample starts with a quota of at least W, so the analysis is complete before any of its spawns, for any block split. A grain is adapted only when the analysis is valid and its start sample is at or after the ready sample. The analysis runs on every engage, also at a = 0: it writes only private state, and turning the amount up mid-hold then works at once.

### Where it sits in the spawn

Position, scatter (which stays on the grain size, not the adapted length), the read-head pre-roll guard and pitch are computed exactly as without adaptation, so a grain starts at the same point at every amount. Then, for a frozen grain with a > 0 and a ready analysis, the length is replaced; size randomisation multiplies the adapted length with the same random draw; a reverse grain's base moves so its fixed-length start holds; the window tilt is computed after the length. No new random draw is added; the grain scheduler and counter RNG it relies on are described in [the grain-engine as-built doc](grain-engine-module-as-built.md).

### Degenerate input

| Case | Threshold | What the shipped code does | Output |
|---|---|---|---|
| Silent or near-silent snapshot | fewer than 8 kept extrema (ε = 0.001) | calibration stops at its first step and marks the analysis invalid | fixed length |
| Loop too short | N < ⌈0.2 s × sample rate⌉, or N above the prepared storage | analysis marked done and invalid at engage, no work queued | fixed length |
| Grain before readiness | start sample < engage + ⌈W / 32⌉ | not adapted | fixed length |
| Span with no extremum or a single one | M = 0 or 1 is below the 8-extremum floor | the span lookup never runs | fixed length |
| No extremum ahead inside the loop | M ≥ 8 | the unwrapped index continues into the next period, so the span crosses the seam | long span, bounded by ℓ_hi |
| Two coincident extrema | span 0 | span floored at 1 sample before the log | bounded by ℓ_lo |

All fallback cases render bit-exact against adaptation off (gate F1 below). Prototype counts put −80 dB noise at M = 0 and −50 dB noise at M/N 0.30, so the floor sits between them.

## Key numbers

| Quantity | Value | Conditions | Source | Kind |
|---|---|---|---|---|
| Sparse-half / dense-half mean length | 5.78 | 1 s 55 Hz sine + 1 s noise at equal RMS, grain size 100 ms, full adaptation | VERIFICATION R3 L1 | measured as built |
| Same ratio | 2.80 | as above, half adaptation; adaptation off gives 1.0000 | VERIFICATION R3 L2 | measured as built |
| Mean adapted length error, forward | −0.15 … +1.97 % | grain size 50 / 100 / 200 ms, full adaptation, ≥ 2387 spawns per row, bound ±5 % | VERIFICATION R3 M1 | measured as built |
| Mean adapted length error, reverse | −1.55 … +1.32 % | as above, reverse grains | VERIFICATION R3 M2 | measured as built |
| Fixed-K negative control mean | 237.2 ms (+137 %) | grain size 100 ms, K = G·M / N, no calibration | VERIFICATION R3 N1 | measured as built |
| Extrema count M, sine / noise / silence | 220 / 47031 / 0 | 2 s capture, 48 kHz, 55 Hz sine, white noise ±0.3 | VERIFICATION R2 U1 | measured as built |
| K0, sine / noise | 11.0 / 2366.4 | as above | VERIFICATION R2 U1 | measured as built |
| Analysis step, worst 32-sample block (median of 9) | 12.6 µs; total 401 µs over 77.3 ms | 2 s white noise capture, 48 kHz | VERIFICATION R2 C1 | measured as built |
| Same at 96 kHz | 14.6 µs; total 893 µs over 69.7 ms | 2 s white noise capture, 96 kHz | VERIFICATION R2 C1 | measured as built |
| Ready time after engage | 3690 samples (76.9 ms) | 2 s capture, 48 kHz, every block split | shipped code, grep `readyAbs = engageAbs + (totalUnits`; RESULTS D2 | derived |
| Level, half adaptation vs off | −0.003 dB (old-vs-old control 0.007 dB) | equal-RMS sparse/dense, 100 grains/s, grain size 200 ms, scan 30 %, 16 seeds × 8 s | VERIFICATION R4 V1 | measured as built |
| Level rise at the read-head floor | +1.29 dB (half) / +1.70 dB (full) | as above at scan position 0 | VERIFICATION R4 V3 | measured as built |
| Allocations in the audio path | 0 | engage, analysis, re-engage mid-analysis, release, amount 0 ↔ 100, 32-sample and variable blocks | VERIFICATION R2 R1 | measured as built |
| Peak M / N, adversarial input | 0.892 | decaying square at Nyquist rate, 48 kHz, 2 s | prototype output (Sources), §2 | prototype |
| Per-spawn lookup | 62.7 ns | noise snapshot, M = 47030, Apple M4 Max | prototype output (Sources), §4 | prototype |

## How it was verified

The gates are described, not re-run here. One driver builds three binaries: the current build, the same driver against the previous release (extracted with git archive) as the reference, and a fixed-K twin as the negative control.

- **Adaptation off is bit-exact.** Stimulus: free, synced, spatial and frozen renders, including reverse with size randomisation and tilt, +24 semitones, and a synced re-engage. Threshold: peak difference exactly 0 against the reference. Result: 0.0 on all 8; full adaptation on the three live paths is also bit-exact, and an old session loaded into an instance preset to half adaptation reads 0.
- **Analysis matches the prototype.** M and K0 within 1 % for sine, noise and silence: 220 / 47031 / 0 against 220 / 47030 / 0.
- **Liveness.** Stimulus: a snapshot of exactly one period of 1 s 55 Hz sine then 1 s noise at equal RMS. Threshold: sine-half / noise-half mean length ≥ 3.0 at full and ≥ 1.8 at half adaptation, with the adaptation-off control at 1.00 ± 0.02. Result: 5.78, 2.80, 1.0000. Stationary material moves lengths by only about ±13 %, so it would make a vacuous stimulus (memory: `pattern_gate_stimulus_below_threshold_is_vacuous`).
- **Mean length.** Mean adapted length before size randomisation, sparse/dense and bass-plus-snare captures at three grain sizes, forward and reverse. Threshold ±5 %. Result in Key numbers.
- **Negative control.** The fixed-K twin uses K = G·M / N with no calibration and must fail the mean row; it gives 237.2 ms at a 100 ms grain size (+137 %), so the mean rows are not vacuous.
- **Proportionality.** Grain size 50 → 100 ms at the anchors logged in the 100 ms render: ratio 2.000000 on all 2387 grains, and every logged length equals the map's lookup (0 mismatches).
- **Fallbacks.** Silent snapshot, −80 dB noise, a loop frozen after 85 ms, and spawns before readiness: each renders bit-exact against adaptation off with 0 adapted grains; the first adapted spawn falls after the ready sample.
- **Block size.** 32-sample and variable blocks null the 512-sample render at −400 dBFS (bound −120) through engage, an amount and size jump, a re-engage mid-analysis and a spatial path; the first adapted spawn is identical across the three splits.
- **Allocations.** An operator-new counter around every block after the first counts 0. Its liveness probe calls the global operator new directly and counts 1; a plain allocate-and-free probe was elided by the optimiser and counted 0.
- **Level.** Threshold |Δ| ≤ 0.5 dB with the old-vs-old control ≤ 0.2 dB. The design moved off the read-head floor to scan 30 % with 16 seeds × 8 s: at 4 seeds × 4 s the control read 0.39 dB and could not resolve 0.5 dB. A dense noise cloud at full vs off reads 0.000 dB. The floor case is kept as an info row (see Pitfalls).
- **Engage cost.** Fails only if the worst 32-sample block's analysis step (median of 9 runs) exceeds 50 µs. Three recorded runs measured 11.1–12.6 µs at 48 kHz and 14.1–15.3 µs at 96 kHz; Key numbers carries the verification re-measure.

## Pitfalls

- **Level rises at the read-head floor.** At scan position 0 the freeze spray pins about half the grains to the read-head floor, where they start in step and sum coherently. Density compensation uses one coherence term for the whole cloud, which cannot track a cluster that is coherent over sustained audio and decorrelated over noise. Measured +1.29 dB at half and +1.70 dB at full adaptation; accepted as a known limitation. A per-region coherence estimate, or counting floor-pinned grains apart, is the open lever.
- **Readiness takes time.** For about 77 ms after each engage (2 s capture at 48 kHz) grains keep the fixed length. Re-engaging mid-analysis bumps the generation and restarts the count from the new engage sample.
- **Allocate only at prepare.** Each sample yields at most one candidate, so M ≤ N is the hard bound, and the adversarial input reaches 0.89 N; a bound of N / 2 would be wrong. Size the position store to the maximum loop length before playback.
- **Solver stack.** The offset solve keeps 2 × 256 doubles (about 4 KB) on the audio-thread stack and runs only when its key changes.
- **Absolute threshold.** ε is absolute, so quiet dense material reads as sparse and gets long grains.
- **Clamp edges.** Because the mean is pinned, adaptation fades near 10 ms and 500 ms: at a 400 ms grain size and full adaptation, lengths only span 261–500 ms.
- **Low density thins out.** Short grains over dense passages stop overlapping at low spawn rates, and compensation never boosts, so the cloud thins there exactly as with a smaller grain size.
- **Scatter stays on the grain size.** Scattering by the adapted length would make the read point depend on the length it decides. Long sparse-region grains scattered by only ±1 grain size overlap heavily; random per-grain offsets and the freeze detune keep that from forming a stable comb, which a listening check confirmed.

## As Built

Verified 2026-11-19 at `0c90353905f2`.

O-GrainScatter is 3.6.0 in `plugins/O-GrainScatter/CMakeLists.txt`; the newest release tag is `O-GrainScatter-v3.0.1`, so 3.6.0 is installed, not published. The technique shipped in 3.5.0, whose CHANGELOG entry sits under the `## [3.5.1]` heading; 3.5.1 moved the counter RNG into the grain-engine module with byte-identical renders (including a frozen job at 70 % adaptation), and 3.6.0 changed only pitch collections.

| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |
|---|---|---|---|---|---|
| Snapshot extrema analysis | shipped as written | 3.5.0 | none | `plugins/O-GrainScatter/Source/dsp/ExtremaMap.h` (grep `void scan`) | none |
| Block-spread analysis and ready time | shipped as written | 3.5.0 | none | `plugins/O-GrainScatter/Source/dsp/ExtremaMap.h` (grep `readyAbs = engageAbs + (totalUnits`) | none |
| K0 calibration and offset solve | shipped as written | 3.5.0 | none | `plugins/O-GrainScatter/Source/dsp/ExtremaMap.h` (grep `double solveC`) | none |
| Length clamp 10–500 ms | shipped as written | 3.5.0 | none | `plugins/O-GrainScatter/Source/dsp/FreezeManager.h` (grep `kAdaptMaxMs`) | none |
| Spawn branch and offset re-solve | shipped as written | 3.5.0 | counter RNG source moved to the module in 3.5.1, renders unchanged | `plugins/O-GrainScatter/Source/PluginProcessor.cpp` (grep `freezeManager.adaptReady (absSample)`) | none |
| Fallbacks | shipped as written | 3.5.0 | none | `plugins/O-GrainScatter/Source/dsp/ExtremaMap.h` (grep `kMinExtrema`) | none |
| Level at the read-head floor | shipped | 3.5.0 | none | `plugins/O-GrainScatter/CHANGELOG.md` (grep `Level at Scan 0`) | +1.29 / +1.70 dB accepted; per-region coherence not built |
| Gate with fixed-K negative control | shipped as written | 3.5.0 | none | `plugins/O-GrainScatter/tests/adapt-gate/main.cpp` (grep `N1`) | none |
| UI control | shipped | 3.5.0 | one knob beside the grain size, tooltips in three languages | `plugins/O-GrainScatter/CHANGELOG.md` (grep `Core Engine cells are 58 px`) | none |
| Analysis as a grain-engine module class | not built | n/a | candidate only; the analysis stays plugin-local | `plugins/O-GrainScatter/Source/dsp/ExtremaMap.h` (grep `No JUCE`) | none |
