# Research: Circuit-Level Saturation Models

**Plugin:** O-AnalogSaturation
**Milestone:** circuit-level-models
**Created:** 2026-12-08
**Phase:** Research

---

## Context Summary

From CONTEXT.md:
- **Core requirement:** replace all four models with solved circuit models (full Jiles-Atherton MAGNETIC, Koren triode TUBE, flux-domain TRANSFORMER, Shockley diode-clipper DIODE), add an 8x QUALITY tier, and land near v1.9.0 in level and distortion amount at the 50 % default.
- **Scope:** DSP rewrite of the four `process*Sample` functions, a fourth QUALITY choice with state compatibility, new harness gates, copy/i18n only where QUALITY or model descriptions change. No new controls.
- **Success criteria:** harness gates (convergence, finite/bounded at +36 dB, DC, block independence, tier consistency, calibration against `golden-v1.9.0.tsv`), CPU at HIGH within about 3 to 5x v1.9.0, listening pass.

**Evidence.** Everything numeric below was measured with a standalone C++ prototype of the four solvers, kept in `research-proto/` (`proto.cpp`, `fit.py`, `fit2.py`). It emulates the wet chain at the oversampled rate (drive, model, tone filters, 5 Hz DC blocker, INTENSITY mix) and prints the harness metrics. Its v1.9.0 reference models reproduce `golden-v1.9.0.tsv` to 0.001 dB / 0.001 THD point for DIODE, TUBE and TRANSFORMER, so the comparison numbers are trustworthy. It does not include the oversampler FIRs, so aliasing and whole-plugin CPU are not measured here.

---

## Implementation Approach

### Recommended Approach

**Strategy:** one small solver class per model (double-precision state, implicit integration, Newton with a guaranteed starting point and a fixed iteration cap), dropped into the existing `processSample` dispatch.

Every model becomes a struct with `prepare(osRate)`, `reset()` (to its quiescent point, so MODEL crossfade entry and QUALITY switches stay click-free) and `tick(double drivenInput)`. The drive law, ramps, crossfade, dry path, DC blocker and AUTOGAIN are untouched. Solver state and arithmetic are `double`; the audio I/O stays `float`.

#### MAGNETIC: complete Jiles-Atherton, algebraic-state form

- State is the irreversible magnetisation only:
  `M = (1-c)·Mirr + c·Man(H + αM)`, `dMirr/dH = gate · D / (δk − αD)`, `D = Man − Mirr`, `gate = (δ·D > 0)`.
  Differentiating `M` gives the full J-A equation including the `1/(1 − αc·dMan/dH)` factor that v1.9.0 lacks. Verified: this form and the differential form give identical output (−27.38 dB / 3.257 % on the same case).
- Integrated **along H**, not time (the model is rate-independent): `N = clamp(ceil(|ΔH| / (k/2)), 1, 8)` sub-steps per sample on linearly interpolated H.
- θ-method per sub-step with `θ = max(0.5, 1 − k/|h|)`: trapezoidal while the step is short against `k`, sliding toward backward Euler for longer steps so the amplification factor never goes negative. `Mirr` stays inside the hull of its old value and `Man`, so it cannot leave ±Ms. **No deltaH clamp, no dM/dH clamp, no M clamp.**
- The gate kink is resolved without iteration (gate-on candidate, else gate-off, else land on `Man`), which removed the Newton chatter the first prototype showed.
- One fixed-point pass on the `αM` term is enough (α = 0.01): 3 passes vs 1 differ by 0.0003 dB and cost 4x more.
- Fitted parameters (Ms = 1, α = 0.01): **a = 0.319, k = 0.230, c = 0.60**. Output = M, ceiling stays 1.0.

#### TUBE: Koren 12AX7 common-cathode stage

- Koren constants μ = 100, Ex = 1.4, Kg1 = 1060, Kp = 600, Kvb = 300. B+ 300 V, Rp 100 k, grid stopper Rg 68 k with 150 pF (Miller, as a fixed grid capacitance, 15.6 kHz), smooth grid-conduction diode (2 kΩ, 0.15 V knee), cathode 1.2 k ‖ 22 µF in series with 330 Ω ‖ 220 nF, 8 Hz output coupling.
- Operating point Vgk −1.47 V, Vp 204 V, 0.96 mA, stage gain −61. Solved once in `prepare`; `reset()` returns to it, so the output is 0 at rest.
- Grid and cathode networks are linear, so trapezoidal companions reduce the stage to a **2x2 Newton on (Vgk, Vpk)** with an analytic Jacobian. Start: previous solution, or when the no-current grid voltage has moved more than 0.5 V, the best of three candidates (previous, cutoff, plate-bottomed). Step limit 4 V grid / 60 V plate, cap 8. A nested bracketed solve is the fallback; it ran 2 times in 384 000 samples across all tiers at +36 dB.
- Asymmetry (grid conduction on one side, cutoff on the other) and the bias shift on the cathode capacitor come from the circuit; the x² term and `TUBE_OUTPUT_NORMALIZATION` go. The coupling capacitor plus the existing wet DC blocker handle DC.
- Fitted scaling: **1 driven unit = 3.32 V at the grid, output gain 0.0243 (inverted back to input polarity)**.
- Rg must stay large. With 6.8 k the grid current at +36 dB (0.25 A) lifts the cathode above B+ and the output collapses to −5.3 dB RMS of thin pulses; with 68 k it holds +0.2 dB.

#### TRANSFORMER: bounded line driver into a flux-domain core

- Core: `dλ/dt = u − ωL·λ·(1 + |λ/λs|^4)`, output = winding voltage `dλ/dt`. fL = 10 Hz, `λs = 1/(2π·120 Hz)` (a driven sine of amplitude 1.0 reaches saturation at 120 Hz). Trapezoidal, scalar Newton started from an outer bound (monotone convergence, 1 to 3 iterations, never more).
- **The core alone cannot be the model.** Measured without a driver stage: 1 kHz THD 0.000 % at the default, 6.5 to 9 dB quieter than v1.9.0 on quiet input, and at +36 dB DRIVE the wet either peaks at 270 (unpadded) or collapses to −47 dB (padded by 1/gain). A transformer's mid band is linear; in hardware the amplifier driving it sets the ceiling.
- So `u = 0.8·tanh(x/0.8)` stays in front as the line-driver stage. At 1 kHz the result equals v1.9.0 (−18.08 / −8.50 / −2.84 dB, 0.93 / 9.29 / 17.91 %), and low frequencies now saturate on flux.
- **This keeps one memoryless curve in TRANSFORMER and is a deviation from success criterion 1 as written.** See Open Questions.
- No DC drift: the `ωL·λ` term is the leak; wet DC measured 0.00000 at +36 dB, 40 Hz.

#### DIODE: series R, shunt C, antiparallel Shockley pair

- `C·dv/dt = (Vin − v)/R − 2·Is·sinh(v/nVt)`, R 2.2 k, C 4.7 nF (15.4 kHz), nVt 45.3 mV. Trapezoidal, scalar Newton started from the smaller of the linear and the static (asinh) solution: both are outer bounds, so convergence is monotone. Max 6 iterations anywhere.
- A silicon pair (Is 2.5 nA) has a far harder knee than the v1.9.0 curve and misses it by up to −4.2 dB / +11 THD points. A **germanium-range Is = 2.4 µA** fits: this is the one component choice the calibration forces.
- Fitted scaling: **1 driven unit = 0.207 V, output gain 1.0**. The ceiling is the diode's log law; `DIODE_CEILING*`, the x³ term and `DIODE_HARDNESS` go.
- The RC costs −1.0 dB at 10 kHz and −2.0 dB at 15 kHz in the 50 % mix at small signal (it opens up when the diodes conduct). Voicing item for the listening pass; 3.3 nF halves it.

#### Calibration against v1.9.0 (1 kHz, MID, D0; prototype vs `golden-v1.9.0.tsv`)

| Model | INT | −24 dBFS | −12 dBFS | 0 dBFS |
|---|---|---|---|---|
| MAGNETIC | 50 | −0.29 dB, 1.39 % (1.43) | +0.42 dB, 4.56 % (4.88) | +0.16 dB, 11.4 % (10.9) |
| MAGNETIC | 100 | −0.23 dB, 4.84 % (9.74) | +0.56 dB, 17.7 % (15.9) | +0.21 dB, 33.4 % (31.4) |
| TUBE | 50 | +0.52 dB, 1.87 % (3.64) | +0.14 dB, 9.94 % (8.42) | −0.85 dB, 16.1 % (16.3) |
| TUBE | 100 | +0.51 dB, 9.13 % (9.51) | −1.41 dB, 31.1 % (27.0) | −1.50 dB, 34.9 % (39.9) |
| TRANSFORMER | 50 | −0.01 dB, 0.93 % (0.93) | −0.01 dB, 9.29 % (9.28) | −0.01 dB, 17.9 % (17.9) |
| TRANSFORMER | 100 | −0.02 dB, 9.63 % (9.62) | −0.01 dB, 33.6 % (33.6) | −0.01 dB, 42.6 % (42.5) |
| DIODE | 50 | +0.03 dB, 0.50 % (1.90) | +0.32 dB, 5.03 % (4.70) | −0.95 dB, 11.3 % (7.79) |
| DIODE | 100 | +0.53 dB, 5.30 % (5.88) | −1.28 dB, 18.8 % (11.3) | −1.39 dB, 28.3 % (32.1) |

Cells: RMS difference from v1.9.0, new THD (v1.9.0 THD).

**Tolerance set for the calibration gate (requirement 6), at INTENSITY 50, MID, 1 kHz, all three levels:**
- RMS within **±1.25 dB** of the v1.9.0 row (prototype worst case 0.95 dB).
- THD between **0.5x and 2x** the v1.9.0 value at −12 and 0 dBFS; at −24 dBFS only the 2x upper bound applies (a real diode and a real triode are cleaner than the old curves near zero: DIODE 0.26x, TUBE 0.51x).
- INTENSITY 100 rows are reported, not gated: DIODE and TUBE run up to 1.5 dB quieter at full scale because their circuit ceilings sit below the old ones.

#### Behaviour the prototype confirms

| Check | Result |
|---|---|
| Tier consistency (INT 50, −12 dBFS, 1x/2x/4x/8x) | RMS spread ≤ 0.011 dB, THD spread ≤ 0.005 pt, all four models (v1.9.0 MAGNETIC: 15.9 % at LOW vs 4.9 % at MID) |
| +36 dB DRIVE, INT 100, 0 dBFS; 44.1 / 96 / 192 kHz x 1x / 8x; 40 Hz, 1 kHz, 9 kHz (72 cases) | all finite; max Newton iterations 7 |
| Peak at +36 dB, 0 dBFS | DIODE 2.39, TUBE 1.53, MAGNETIC 1.29, TRANSFORMER 1.86 (v1.9.0: 1.59 / 1.33 / 1.00 / 0.97) |
| DRIVE sweep from −24 dBFS, INT 100 (0 / 12 / 24 / 36 dB) | THD rises monotonically to 32.6 / 38.8 / 39.6 / 43.2 % (DIODE / TUBE / MAGNETIC / TRANSFORMER) |
| TRANSFORMER THD, 40 Hz vs 1 kHz, INT 50 | −24 dBFS: 2.35 % vs 0.93 %; −12 dBFS: 20.9 % vs 9.29 %; 0 dBFS: 21.1 % vs 17.9 % |
| TUBE small-signal response in the 50 % mix | +0.5 dB at 3 to 6 kHz, −1.7 dB at 15 kHz, −0.6 dB at 40 Hz |
| Wet DC after the blocker | 0.00000 in every case |

**Pros:**
- No stability clamp anywhere; each solver has a proof-style reason it cannot diverge (monotone start, bracketed fallback, or bounded hull).
- MAGNETIC stops changing character with QUALITY.
- Level continuity is met at the default without any per-model makeup fudge.

**Cons:**
- CPU: the model cores cost 5 to 30x their v1.9.0 equivalents per oversampled sample (see Risk 1).
- DIODE's ceiling is a soft log law (2.3 at the extreme), not a fixed 1.5.
- TRANSFORMER keeps a static driver curve.

### Alternative Approaches Considered

**Wave digital filters.** Clean for the diode clipper, awkward for the triode (three-port nonlinearity) and no help for J-A. Three different formalisms for four models; not chosen.

**Tabulated solves.** A 2-D table of the tube plate solve would cut TUBE cost, but adds interpolation error and memory, and the Newton solve already converges in 2 to 3 iterations. Held as the fallback if the CPU gate fails.

**J-A in differential form with trapezoidal + Newton (the usual published route).** Prototyped first. Same audio, but the gate kink made Newton chatter (one non-converged sub-step per sample at +36 dB) and giant steps multiply `dMan/dH` at one point by a huge ΔH. The algebraic-state form has neither problem.

**Pure flux core for TRANSFORMER, or a series coupling capacitor for a circuit-made bump.** Pure core: unusable, numbers above. Series C (f0 38 Hz, Q 1.1): gives +0.9 dB at 60 Hz but −19 dB at 20 Hz and 60 % THD at 40 Hz / −12 dBFS. Not chosen.

---

## Affected Components

### Files to Modify

| File | Changes | Complexity |
|------|---------|------------|
| `Source/PluginProcessor.h` | Per-channel solver state per model; remove v1.9 curve constants, `magneticDeltaHClamp`, LF-bump and presence filter members; 4-entry coefficient arrays; third oversampler; fractional dry FIR | High |
| `Source/PluginProcessor.cpp` | Four `process*Sample` bodies; `prepareToPlay` (8x oversampler, per-tier coefficients, solver prepare, max latency); `resetModelState`, `switchQuality`, `releaseResources`; `osFactorForQuality`, `oversamplerLatency`, `configureDryPath`, `applyQualityToneCoeffs` (`jlimit(0, 2)` becomes `(0, 3)`); QUALITY `StringArray` gains `"ULTRA"` | High |
| `tests/render-harness/main.cpp` | `kQualities` x4; new gates (below); CPU timing; solver counters; state round trip | Medium |
| `Source/ui/public/index.html` | Fourth `.quality-button`; `setupButtonGroup(..., 3)` and the `* 2` in the initial call; button geometry | Low |
| `Source/ui/public/js/i18n.js` | `tip.quality` and `tip.model` bodies in en / fr / zh-Hans; ASCII whitelist comment gains ULTRA and 8x; verbatim-token table gains ULTRA | Low |
| `CMakeLists.txt` | `VERSION 2.0.0`; new source file | Low |
| `CHANGELOG.md`, `NOTES.md`, `.planning/parameter-spec.md`, `.planning/params.tsv` | v2.0.0 entry (`## [2.0.0]` form), model descriptions, QUALITY 4 steps | Low |

### New Files

| File | Purpose |
|------|---------|
| `Source/CircuitModels.h` | The four solver structs, header-only, no JUCE dependency, so the harness and a unit driver can include them directly |
| `tests/render-harness/cpu-v1.9.0.tsv` | Whole-plugin `processBlock` cost per model and tier, captured from v1.9.0 **before** any model changes |

### Dependencies

**JUCE Modules Used:**
- `juce_dsp`: `Oversampling<float>` (third instance, factor 3), `IIR::Filter`, `DelayLine`
- `juce_audio_processors`: `AudioParameterChoice`

**External Dependencies:** none.

---

## Pattern Analysis

### Existing Patterns in Codebase

**Per-QUALITY coefficient sets.** `PluginProcessor.cpp:144` builds one coefficient set per tier at `sampleRate * osFactor`; the solvers need the same (their `T` is `1 / osRate`), so each solver holds per-tier constants or is re-prepared in `switchQuality` (arithmetic only, RT-safe).

**Fractional oversampler latency.** `configureDryPath` (`PluginProcessor.cpp:284`) handles exactly one fraction (0.5). 8x needs a different one, see below.

**Reset points.** `resetModelState` (`:682`) is already called on MODEL crossfade entry and for all models in `switchQuality`; solver `reset()` slots in there and in `releaseResources`.

**Oversized host blocks.** `processBlock` chunks to `preparedBlockSize` (`:398`); the third oversampler is covered by the same loop once it is `initProcessing`-ed with the same size.

**Harness as old/new driver.** `main.cpp` already skips a parameter the build lacks, so the same driver can time v1.9.0.

### JUCE source findings (JUCE 8.0.15, `juce_Oversampling.cpp`, `juce_FilterDesign.cpp`)

- **8x latency is 64.25 samples.** Each equiripple stage's latency is `(orderUp + orderDown) / 2`, order `4n + 2`, with `n` from the design formula. Stage 1: 118 + 78 (49.0 samples, matches the measured 2x figure). Stage 2: 50 + 34 (+10.5, matches 59.5). Stage 3 (0.10 / −70 dB up, 0.12 / −55 dB down): n = 11 and 7, orders 46 + 30, 38 / 8 = +4.75. Derived, not yet measured: the harness should print `getLatencySamples()` at ULTRA as its first check.
- **The dry path needs a general fractional FIR.** Replace the half-sample FIR with the same 32-tap Kaiser sinc centred on `15 + frac` (15.5 at HIGH, 15.25 at ULTRA), integer delay `exact − firDelay` (44 and 49), host told `lround` (60 and 64). Coefficients are computed per tier in `prepareToPlay`; switching picks a set.
- **QUALITY state is stored by index.** APVTS writes the denormalised value (`value="2.0"` for HIGH) and restores through `setDenormalisedValue`, so a v1.9.0 session reopens at the same tier with no migration code. The plugin has no factory presets and no preset manager, so nothing stores a normalised value. Host-drawn VST3 automation is normalised and shifts (accepted in CONTEXT); JUCE's AU wrapper exposes discrete parameters by index, so Logic lanes should hold.

### Similar Implementations

- O-Prism and O-Bass solved the latency-changing switch the same way (duck, switch, hold). No other plugin in the repo has an implicit circuit solver; this is the first.

---

## Per-filter decision (requirement 7)

| Filter | Decision | Reason |
|---|---|---|
| TRANSFORMER LF bump (60 Hz, +2 dB) | **Removed** | Low-frequency behaviour now comes from flux saturation. Consequence: small-signal level at 60 Hz in the 50 % mix is 1.8 dB below v1.9.0. Listening-pass item; re-adding it is one line. |
| TRANSFORMER HF sheen (8 kHz shelf, +1 dB) | **Kept** | The core model has no leakage inductance or winding capacitance; a real resonance sits above Nyquist at LOW and would differ by tier. |
| TUBE presence (3 kHz, +1.5 dB) | **Removed** | The partly bypassed 330 Ω cathode section gives a +1.6 dB shelf from about 2.4 kHz and the grid RC rolls off above 15 kHz: measured +0.5 dB at 3 to 6 kHz in the mix. |
| MAGNETIC head bump (80 Hz) | **Kept** | Playback-head geometry, not hysteresis (per CONTEXT). |
| MAGNETIC HF roll-off (12 kHz) | **Kept** | Gap and spacing loss, not hysteresis (per CONTEXT). |
| DIODE | n/a | Had no filter; gains the clipper's own RC. |

## Other open items from CONTEXT, answered

- **Iteration caps:** DIODE 8 (max seen 6), TUBE 8 + bracketed fallback (max seen 7), TRANSFORMER 4 (max seen 3), MAGNETIC 8 sub-steps x 3 Newton iterations.
- **AUTOGAIN:** no retune. It is a ratio of block RMS envelopes and does not depend on the curve. The LINK gate stays as is. The CEIL gate is the one tuned to v1.9.0 and is replaced by per-model peak bounds.
- **float vs double:** double for all solver state and arithmetic.
- **Tail:** `getTailLengthSeconds()` 0.05 s is short for the tube's 33 ms cathode and 8 Hz coupling time constants; raise to 0.1 s.

## Harness gates for v2.0.0

1. FINITE: full table including ULTRA rows, plus the 44.1 / 96 / 192 kHz x LOW / ULTRA sweep at +36 dB.
2. CONV: per model, max iterations ≤ cap and fallback count reported (needs test-only counters in `CircuitModels.h`).
3. DC: steady state and MAGNETIC abrupt stop, unchanged thresholds.
4. BOUND: peak at +36 dB / 0 dBFS ≤ 2.5 (DIODE), 1.7 (TUBE), 1.4 (MAGNETIC), 2.0 (TRANSFORMER). Replaces CEIL.
5. CAL: tolerance above, against `golden-v1.9.0.tsv`. Replaces SAME.
6. TIER: INT 50, −12 dBFS, four tiers within 0.1 dB RMS and 0.3 THD point.
7. XFREQ: TRANSFORMER THD(40 Hz) ≥ 2x THD(1 kHz) at −24 dBFS and ≥ 1.5x at −12 dBFS, INT 50.
8. DRIVE, LINK, BLOCK: kept, BLOCK extended to ULTRA.
9. LATENCY: ULTRA reports 64; dry/wet null at 1 kHz vs 19 kHz within 0.05 dB at small signal.
10. STATE: a v1.9.0-shaped state with QUALITY 0 / 1 / 2 reloads at the same index.
11. ZERO: INTENSITY 0 is sample-identical to the delayed input at every tier.
12. ALIAS: inharmonic energy for a 5 kHz sine at INT 100, reported per tier, non-increasing from LOW to ULTRA.
13. CPU: `processBlock` time per model at HIGH ≤ 5x the `cpu-v1.9.0.tsv` figure.

---

## Complexity Assessment

### Overall Complexity: High

**Justification:**
- Files affected: 9 plus 2 new
- DSP changes: Significant (all four models, third oversampler, dry-path FIR)
- UI changes: Minor (one button, tooltip copy)
- Parameter changes: Modify (QUALITY gains a choice)
- Breaking changes: Yes (sound; drawn VST3 QUALITY automation)

### Risk Areas

1. **CPU bound (highest risk)**
   - Risk: prototype cost per oversampled sample, new vs v1.9.0: MAGNETIC 61 to 93 ns vs 26; DIODE 123 to 158 vs 23; TRANSFORMER 100 vs 9; TUBE 220 to 235 vs 8. Whether the plugin stays within 5x at HIGH depends on the oversampler's own cost, which the prototype does not measure. TUBE is the likely failure.
   - Mitigation: capture `cpu-v1.9.0.tsv` first. Then, in order: loosen Newton tolerances to 1e-5 V (saves about one iteration); run the three-candidate start only on large input moves (already so); single-`exp` Koren and grid evaluation; linear extrapolation of the start from the last two solutions; table for the plate solve. If TUBE still exceeds 5x, that number goes to Taylor rather than cutting accuracy silently.

2. **8x latency fraction**
   - Risk: 64.25 is derived from source, and a quarter-sample FIR is asymmetric, so its flatness near 20 kHz is unproven.
   - Mitigation: gate 9; widen the FIR to 48 taps if the null misses.

3. **MAGNETIC extreme-drive cost**
   - Risk: at +36 dB every sample hits the 8-sub-step cap (17 Newton iterations per sample, 240 to 270 ns).
   - Mitigation: within budget as measured; the cap bounds it.

4. **Clicks on MODEL change into a stateful model**
   - Risk: the incoming model starts from rest under a live signal.
   - Mitigation: the existing 10 ms crossfade covers it; harness click check on MODEL switches (local 5 ms frame curvature, as v1.7.0 used).

5. **QUALITY button row**
   - Risk: four 75 px buttons overrun the 245 px row and collide with the DRIVE dial.
   - Mitigation: keep the 245 px span: four 56 px buttons with 7 px gaps, same height and type. `check-ui-labels` and the tip render check rerun.

6. **Tube bias shift**
   - Risk: the 22 µF cathode capacitor moves the bias after loud passages (33 ms), which AUTOGAIN then follows.
   - Mitigation: it is the circuit's own behaviour; listening-pass item. A smaller capacitor shortens it.

---

## Domain Detection

| Domain | Score | Keywords Found |
|--------|-------|----------------|
| DSP | 9 | processblock, filter, gain, dsp, algorithm, sample, frequency, latency, buffer |
| GUI | 5 | ui, css, html, layout, visual |
| Polish | 3 | preset, cpu, pluginval |

**Detected Domain:** mixed (DSP-dominant with a small UI/i18n tail)
**Recommended Execute Agent:** general-purpose. `dsp-agent` has no shell, and this work is build-measure-adjust against the harness throughout.

---

## Version Impact

### Recommended Version Bump: MAJOR (1.9.0 to 2.0.0)

**Justification:**
- [ ] Bug fix only (PATCH)
- [ ] New feature, backward compatible (MINOR)
- [x] Breaking changes (MAJOR)

**Breaking Change Analysis:**
- Parameter IDs: Unchanged
- Parameter ranges: QUALITY 3 to 4 choices (index-compatible state; normalised VST3 automation shifts)
- Preset format: Unchanged (no presets)
- Sound: every model renders differently at the same settings

---

## Open Questions

1. **TRANSFORMER keeps a static driver curve.** Research found no bounded, level-compatible transformer without one, and proceeds on "line driver (`0.8·tanh`) into flux core". This contradicts success criterion 1 ("no static waveshaper remains") for that one model. If that is not acceptable, the alternative is a pure core with DRIVE redefined for TRANSFORMER, and criterion 6 dropped for it. Planning assumes the driver stays unless told otherwise.
2. **Voicing values to settle by ear, not by gate:** TRANSFORMER saturation frequency (120 Hz proposed; 100 to 150 measured), DIODE capacitor (4.7 nF vs 3.3 nF), TUBE cathode capacitor (22 µF), and whether TRANSFORMER wants its 60 Hz bump back.

---

## Next Phase

This research document feeds into the **Plan** phase, which will:
- Create atomic task breakdown (first task: `cpu-v1.9.0.tsv` and the ULTRA latency print, before any model changes)
- Define dependencies between tasks
- Set verification criteria per task from the gate list above
- Determine execution order

---

*Generated by improve-milestone research phase*
