---
milestone: circuit-level-models
domain: mixed
execute_agent: general-purpose
version_bump: major
base_version: 1.9.0
target_version: 2.0.0
created: 2026-12-08
---

# Plan: Circuit-Level Saturation Models

**Plugin:** O-AnalogSaturation
**Milestone:** circuit-level-models
**Created:** 2026-12-08
**Phase:** Plan

---

## Summary

**Improvement:** Replace all four models with solved circuit models (full Jiles-Atherton MAGNETIC, Koren triode TUBE, flux-domain TRANSFORMER, Shockley diode-clipper DIODE), add an 8x ULTRA QUALITY tier, and land near v1.9.0 in level and distortion amount at the 50 % default.
**Approach:** One header-only solver struct per model (`Source/CircuitModels.h`, double state, implicit integration, Newton with a guaranteed start and a fixed cap), ported from `research-proto/proto.cpp` and dropped into the existing `processSample` dispatch. The 8x tier is built and gated first, against the unchanged v1.9.0 models, so infrastructure faults and model faults cannot be confused.
**Version:** 1.9.0 → 2.0.0 (MAJOR)

**Planning assumption (RESEARCH Open Question 1):** TRANSFORMER keeps `0.8·tanh(x/0.8)` as its line-driver stage in front of the flux core. Success criterion 1 is read as "no static waveshaper *as the model* and no stability clamp"; the driver is documented in NOTES and CHANGELOG as a modelled stage. **Confirmed by Taylor at plan approval, 2026-12-08.**

All numbers, component values and gate thresholds are those in RESEARCH.md; this plan does not restate them. Where a task says "the RESEARCH values", `research-proto/proto.cpp` is the reference implementation.

---

## Task Breakdown

### Task 0: Backup

**Outcome:** `backups/O-AnalogSaturation/v1.9.0/` holds the full plugin tree as it is before any change.

**Verification:**
- [x] `diff -rq` between the backup and `plugins/O-AnalogSaturation` (excluding `.planning/improvements`) is empty
- [x] HALT if the backup fails

**Dependencies:** None

**Estimated effort:** Small

---

### Task 1: v1.9.0 baselines, before any model or tier change

**Outcome:** The two reference facts the later gates need exist and are captured from untouched v1.9.0 DSP.
- `tests/render-harness/main.cpp` gains a `--cpu` mode: whole-plugin `processBlock` time per MODEL x QUALITY (INT 50 and INT 100 / +36 dB, 48 kHz, 512-sample blocks, fixed signal, median of repeated runs, spin-wait free since it is offline). Output written to `tests/render-harness/cpu-v1.9.0.tsv`.
- The harness prints `getLatencySamples()` of a standalone `juce::dsp::Oversampling<float>` built with the plugin's own filter type and flags at factor 3.

**Verification:**
- [x] `cpu-v1.9.0.tsv` exists with 12 model x tier rows per condition; two consecutive runs agree within 10 %
- [x] 8x latency printed. Expected 64.25. **If it differs, stop and correct the dry-path numbers in Task 2 (FIR centre, integer delay, reported latency) before going on.**
- [x] The existing 19 gates still pass (harness change is additive)

**Dependencies:** Task 0

**Estimated effort:** Small

---

### Task 2: ULTRA (8x) tier infrastructure, v1.9.0 models untouched

**Outcome:** QUALITY is LOW / MID / HIGH / ULTRA end to end in the processor, still running the v1.9.0 model code.
- QUALITY `StringArray` gains `"ULTRA"`; every `jlimit(0, 2)` on quality becomes `(0, 3)`.
- Third oversampler (factor 3), `initProcessing` with the same prepared block size so the oversized-block chunk loop covers it; `releaseResources` covers it.
- `osFactorForQuality`, `oversamplerLatency`, max-latency sizing and the per-QUALITY coefficient arrays go from 3 to 4 entries.
- Dry path: the half-sample FIR becomes a general fractional FIR, 32-tap Kaiser sinc centred on `15 + frac`, one coefficient set per tier computed in `prepareToPlay`; `configureDryPath` only selects a set and an integer delay (RT-safe, as now). Host latency is `lround(exact)`.
- Harness `kQualities` x4.

**Verification:**
- [x] **Regression:** LOW / MID / HIGH rows of the harness table are identical to `golden-v1.9.0.tsv` (the models have not changed yet, so any difference is an infrastructure fault)
- [x] LATENCY gate: ULTRA reports 64; dry/wet null at 1 kHz vs 19 kHz within 0.05 dB at small signal (widen the FIR to 48 taps if it misses)
- [ ] ZERO gate: INTENSITY 0 is sample-identical to the delayed input at all four tiers
- [x] BLOCK gate extended to ULTRA (oversized host block safe)
- [x] STATE gate: a v1.9.0-shaped state with QUALITY 0 / 1 / 2 reloads at the same index
- [x] QUALITY switch to and from ULTRA: duck / hold still covers the new latency, no click (local 5 ms-frame curvature check)

**Dependencies:** Task 1

**Estimated effort:** Medium

---

### Task 3: `Source/CircuitModels.h`

**Outcome:** Four header-only solver structs with no JUCE dependency: `prepare(osRate)`, `reset()` to the quiescent point, `tick(double)`. Ported from `proto.cpp` with the RESEARCH values. Test-only counters (max iterations, fallback count) behind a macro the harness defines; they compile out of the plugin.
- MAGNETIC: algebraic-state J-A, sub-stepped along H, θ-method, non-iterated gate resolution. No deltaH, dM/dH or M clamp.
- TUBE: Koren 12AX7 stage, 2x2 Newton with analytic Jacobian, three-candidate start on large moves, bracketed fallback. Operating point solved in `prepare`.
- TRANSFORMER: driver curve into flux core, scalar Newton from an outer bound.
- DIODE: R / C / antiparallel Shockley pair, scalar Newton from the smaller of the linear and asinh solutions.
- No allocation, no locks, no `std::function` in `tick`; `prepare` is arithmetic only so `switchQuality` may call it on the audio thread.

**Verification:**
- [x] A small driver in the harness (or a harness mode) including only `CircuitModels.h` reproduces the prototype's calibration table (RESEARCH, "Calibration against v1.9.0") to 0.01 dB / 0.01 THD point
- [x] 72-case extreme sweep (44.1 / 96 / 192 kHz x 1x / 8x x 40 Hz / 1 kHz / 9 kHz at +36 dB, INT 100): all finite, max iterations within the caps (DIODE 8, TUBE 8 + fallback, TRANSFORMER 4, MAGNETIC 8 x 3)
- [x] `reset()` then silence in gives exactly 0 out for every model

**Dependencies:** Task 0 (independent of Task 2; can be written alongside it)

**Estimated effort:** Large

---

### Task 4: Wire the solvers into the processor

**Outcome:** The four `process*Sample` bodies call the solvers; the v1.9 curves are gone.
- Per-channel solver instances per model; `prepare` at `sampleRate * osFactor` in `prepareToPlay` and in `switchQuality`.
- `reset()` in `resetModelState` (MODEL crossfade entry, all models on QUALITY switch) and `releaseResources`.
- Removed: the v1.9 curve constants (`DIODE_CEILING*`, `DIODE_HARDNESS`, `TUBE_OUTPUT_NORMALIZATION`, the x² / x³ terms), `magneticDeltaHClamp` / `MAGNETIC_DELTAH_CLAMP_BASE`, the TRANSFORMER LF-bump and TUBE presence filters and their coefficient sets.
- Kept unchanged: drive law, ramps, MODEL crossfade, dry path, wet DC blocker, AUTOGAIN, TRANSFORMER HF sheen, MAGNETIC head bump and HF roll-off.
- `getTailLengthSeconds()` 0.05 → 0.1.

**Verification:**
- [ ] Builds with no warnings; no reference to a removed constant or filter remains (`grep`)
- [x] Harness table at 1 kHz / MID matches the Task 3 driver's numbers within what the oversampler FIRs explain (≤ 0.05 dB)
- [ ] ZERO gate still sample-identical at all four tiers
- [x] Nothing outside the four model bodies and the listed removals changed in the wet chain (diff review against the backup)

**Dependencies:** Task 2, Task 3

**Estimated effort:** Medium

---

### Task 5: v2.0.0 harness gates

**Outcome:** `tests/render-harness/main.cpp` carries the 13-gate set from RESEARCH ("Harness gates for v2.0.0"): FINITE, CONV, DC, BOUND (replaces CEIL), CAL (replaces SAME, against `golden-v1.9.0.tsv`), TIER, XFREQ, DRIVE, LINK, BLOCK, LATENCY, STATE, ZERO, ALIAS, CPU. Plus a MODEL-switch click check (each model entered under a live signal, local 5 ms-frame curvature). `golden-v2.0.0.tsv` written once the gates pass.

**Verification:**
- [x] All gates PASS; exit code 0
- [x] Negative controls, each run once and recorded in SUMMARY: (a) the v1.9.0 MAGNETIC fails TIER (known 15.9 % vs 4.9 %); (b) the gate binary built against the backup fails CAL-independent new gates it should fail (XFREQ for TRANSFORMER); (c) rebuild the gate after each control so no stale binary reports green
- [x] No gate is vacuous: each prints the measured value next to its threshold
- [x] INTENSITY 100 calibration rows printed, not gated

**Dependencies:** Task 4

**Estimated effort:** Medium

---

### Task 6: CPU bound

**Outcome:** `processBlock` cost per model at HIGH is ≤ 5x the `cpu-v1.9.0.tsv` figure, or the measured shortfall is on the table.

Apply only as far as needed, in this order, re-running CAL / TIER / CONV after each step:
1. Newton tolerances to 1e-5 V
2. single-`exp` Koren and grid evaluation
3. start extrapolated linearly from the last two solutions
4. tabulated plate solve (TUBE only)

**Verification:**
- [x] CPU gate PASS for all four models at HIGH; ULTRA cost reported
- [x] Every other gate still PASS after the last optimisation applied
- [x] **If TUBE (or any model) still exceeds 5x after step 4: stop, record the number, and ask Taylor. Do not trade accuracy for the bound silently.**

**Dependencies:** Task 5

**Estimated effort:** Medium (Small if step 0 already passes)

---

### Task 7: UI and copy

**Outcome:** The QUALITY row has four buttons inside the existing 245 px span: 4 x 56 px, 7 px gaps, same height and type. No other layout change.
- `index.html`: fourth `.quality-button` (`data-quality="3"`, ULTRA); `setupButtonGroup(..., 3)` and the `* 3` in the initial call; the tooltip-placement comment that says "three" updated.
- `i18n.js`: `tip.quality` (four tiers, 8x) and `tip.model` (circuit descriptions) in en / fr / zh-Hans; ULTRA added to the verbatim-token table and the ASCII whitelist comment. French and Chinese follow the repo glossaries.

**Verification:**
- [x] Row measured in the page: left edge and right edge unchanged from v1.9.0, no overlap with the DRIVE dial, ULTRA label not clipped at 56 px
- [ ] Clicking each button sets QUALITY 0 to 3; reopening the editor shows the saved tier
- [x] `check-i18n`, fr / zh lint, `check-ui-labels`, `ui_tip_render_check.js` PASS (pre-existing failures, if any, listed as such)

**Dependencies:** Task 2 (parameter has four choices). Independent of Tasks 3 to 6.

**Estimated effort:** Small

---

### Task 8: Version and documents

**Outcome:** `CMakeLists.txt` `VERSION 2.0.0` and `CircuitModels.h` listed; `CHANGELOG.md` gains `## [2.0.0] - <date>` (bracket form) covering the four models, ULTRA, removed filters, the TRANSFORMER driver stage, the breaking notes (sound; drawn VST3 QUALITY automation shifts); `NOTES.md`, `.planning/parameter-spec.md`, `.planning/params.tsv` updated (QUALITY 4 steps, model descriptions). `.planning/STATUS.md` latest-changes line.

**Verification:**
- [x] Version strings agree everywhere (`grep 1.9.0` finds only history)
- [x] CHANGELOG heading is `## [2.0.0]`

**Dependencies:** Tasks 6, 7

**Estimated effort:** Small

---

### Task 9: Build, install, validate, hand to the listening pass

**Outcome:** v2.0.0 installed via `./scripts/build-and-install.sh O-AnalogSaturation` (cache clear and dual-variant sweep included). SUMMARY.md written with the gate table, CPU table, negative-control results and the voicing list for the listening pass.

**Verification:**
- [ ] Build has no warnings
- [x] `auval` PASS; pluginval strictness 10 PASS for VST3 and AU
- [x] Full harness PASS on the installed build's source
- [x] SUMMARY lists the by-ear items with their one-line change each: TRANSFORMER saturation frequency (120 Hz), TRANSFORMER 60 Hz bump (removed), DIODE capacitor (4.7 nF vs 3.3 nF), TUBE cathode capacitor (22 µF)
- [x] **Nothing committed.** The commit follows Taylor's listening pass (CONTEXT Q8) and the verify phase

**Dependencies:** Task 8

**Estimated effort:** Small

---

## Dependency Graph

```
Task 0 ──> Task 1 ──> Task 2 ──┬──────────────> Task 7 ──┐
   │                           │                         │
   └────────> Task 3 ──────────┴──> Task 4 ──> Task 5 ──> Task 6 ──┴──> Task 8 ──> Task 9
```

**Parallelizable:** Task 3 alongside Tasks 1 and 2. Task 7 alongside Tasks 3 to 6.

---

## Execution Order

| Order | Task | Dependencies | Parallelizable With |
|-------|------|--------------|---------------------|
| 1 | Task 0 Backup | None | - |
| 2 | Task 1 Baselines | 0 | Task 3 |
| 3 | Task 2 ULTRA tier | 1 | Task 3 |
| 3 | Task 3 CircuitModels.h | 0 | Tasks 1, 2 |
| 4 | Task 4 Wire in | 2, 3 | Task 7 |
| 5 | Task 5 Gates | 4 | Task 7 |
| 6 | Task 6 CPU | 5 | Task 7 |
| 6 | Task 7 UI and copy | 2 | Tasks 4 to 6 |
| 7 | Task 8 Version, docs | 6, 7 | - |
| 8 | Task 9 Build, validate | 8 | - |

---

## Risk Notes

1. **CPU bound (highest)**
   - Impact: TUBE may exceed 5x v1.9.0 at HIGH; the prototype did not measure the oversampler's share.
   - Mitigation: baseline first (Task 1), optimisation ladder with a stop-and-ask end (Task 6).

2. **8x latency fraction is derived, not measured**
   - Impact: a wrong fraction combs the dry/wet mix at every INTENSITY below 100.
   - Mitigation: measured in Task 1 before anything depends on it; LATENCY null gate in Task 2 with the 48-tap fallback.

3. **Infrastructure and model changes masking each other**
   - Impact: a dry-path or coefficient-index fault read as a model character change.
   - Mitigation: Task 2 lands on v1.9.0 models and must reproduce `golden-v1.9.0.tsv` exactly at LOW / MID / HIGH.

4. **Clicks entering a stateful model**
   - Impact: audible tick on MODEL change or QUALITY switch.
   - Mitigation: `reset()` to the quiescent point; click checks in Tasks 2 and 5.

5. **QUALITY row geometry**
   - Impact: fourth button collides with the DRIVE dial or shifts tooltip placement.
   - Mitigation: fixed 245 px span (Task 7), measured, plus `check-ui-labels` and the tip render check.

6. **Level-dependent tube bias and the by-ear voicing values**
   - Impact: character that no gate judges.
   - Mitigation: listed in SUMMARY for the listening pass, each a one-line change.

7. **Stale gate binary after a negative control**
   - Impact: a green result from the wrong build.
   - Mitigation: rebuild the gate after each control (Task 5).

---

## Domain Agent Instructions

**Execute Agent:** general-purpose (DSP-dominant with a small UI tail; the work is build-measure-adjust against the harness, which `dsp-agent` cannot run)

**Rules to follow:**
- Audio thread: no allocation, locks or logging in `processBlock`, `switchQuality`, solver `prepare` / `reset` / `tick`
- Solver state and arithmetic in `double`; audio I/O stays `float`
- No stability clamp may be added to make a gate pass. A solver that fails FINITE or CONV is fixed in the solver or escalated
- Do not touch the drive law, ramps, crossfade, DC blocker or AUTOGAIN
- `IIR::Filter` coefficient updates stay alloc-free (`*state = ArrayCoefficients::make*`), as the file already does
- UI: fixed 245 px row; no other layout or artwork change
- Shared checkout: no `git add -A`, no commit in this phase
- Long builds and harness runs in the background (600 s watchdog)

**Files to read first:**
- `.planning/improvements/circuit-level-models/RESEARCH.md` - values, gates, thresholds
- `.planning/improvements/circuit-level-models/research-proto/proto.cpp` - reference solvers
- `Source/PluginProcessor.cpp` lines 140-310 (prepare, latency, dry path), 480-720 (tone coefficients, wet path, quality switch, reset), 830-1077 (the four models)
- `tests/render-harness/main.cpp` - existing table and gates
- `Source/ui/public/index.html` lines 479-530, 998-1006, 1381 - QUALITY row

---

## Success Criteria

From CONTEXT.md:

1. [ ] All four models circuit-level; no static waveshaper as the model and no stability clamp in the signal path (TRANSFORMER driver stage per the planning assumption)
2. [ ] Harness gates pass per model: convergence within the cap, finite and bounded at +36 dB / 100 %, DC 0.00000, block-size independence, aliasing reported per tier
3. [ ] Level and THD at the 50 % default within ±1.25 dB and 0.5x to 2x of the v1.9.0 table
4. [ ] TRANSFORMER THD rises toward low frequencies
5. [ ] Four QUALITY tiers; v1.9.0 sessions reopen at their saved tier; ULTRA latency reported and dry/wet aligned
6. [ ] CPU at HIGH within 5x v1.9.0, measured
7. [ ] 0 % INTENSITY sample-transparent
8. [ ] check-i18n, fr / zh lint, check-ui-labels pass
9. [ ] Build without warnings; auval and pluginval 10 (VST3 + AU) pass
10. [ ] Listening pass by Taylor in the DAW (before the commit)
11. [ ] All tasks completed and verified

---

**Approved:** 2026-12-08 (Taylor), TRANSFORMER driver stage confirmed.

*Generated by improve-milestone plan phase*
