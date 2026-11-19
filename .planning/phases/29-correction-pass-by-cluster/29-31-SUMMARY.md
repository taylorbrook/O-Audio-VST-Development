---
phase: 29-correction-pass-by-cluster
plan: 31
subsystem: research-corpus
tags: [juce-8.0.15, dynamics, rms-detector, gain-smoother, binaural, upols, gap-closure, negative-controls]

requires:
  - phase: 29-correction-pass-by-cluster
    provides: "29-29 re-prepare fixes (CustomCompressor ring, binaural 0-block clamp) and 29-30 gap fix-text assertions"
provides:
  - "RMSDetector (dynamics §2.2) sized and cleared on every prepare, running sum a double clamped at 0; GainSmoother (§3.2) reset to unity on prepare"
  - "BinauralAmbisonicsDecoder (binaural §6.3 / §6.4) left unprepared and silent on a non-positive or absent block size"
  - "G2CR-01 and G2WR-03 GAP rows with pre-fix-blob controls plus 7 partial-revert negative controls in test-phase29-corrections.sh"
  - "Four commit shas for the 29-32 ledger rows"
affects: [29-32, phase-33-close-out]

actuals:
  tokens: 4413
  tasks: 3
  commits: 4
plan_head_before: 49d75a26ba9242720631567b4390be29c34e67f2
plan_head_after: 9576667d02f5813b75e8c4ee42f8bddefddba2d1

tech-stack:
  added: []
  patterns:
    - "Partial-revert negative control: revert ONE part of a fix on an in-memory copy and require the fix-text predicate to report it"
    - "Real-class harness: measure a composite (CustomCompressor) with its real members, never stubs, before claiming re-prepare safety"

key-files:
  created:
    - .planning/phases/29-correction-pass-by-cluster/29-31-SUMMARY.md
  modified:
    - research/dynamics-processing-compression-limiting.md
    - research/ambisonics-binaural-decoding-deep-dive.md
    - .claude/scripts/tests/test-phase29-corrections.sh

key-decisions:
  - "RMSDetector running sum is a double clamped at 0 (beyond the verifier's list): a fresh float-sum detector reads NaN on silence after loud input in 109 of 200 runs"
  - "Binaural §6.3 keeps the jmax(1, samplesPerBlock) clamp as a no-op after the new guard so the committed GWR-02 predicate stays valid; Phase 33 may retarget it"
  - "h29 bin-zero is superseded by G2WR-03 by design (a 0 block now means unprepared, not a 1-sample decoder)"

patterns-established:
  - "Each 29-31 predicate ships with a pre-fix-blob control and per-part partial-revert controls"

requirements-completed: [FIX-01, FIX-05]

coverage:
  - id: D1
    description: "Dynamics RMSDetector and GainSmoother reset on every prepare; RMS sum a double clamped at 0; three Corrected notes backed by the real-detector run"
    requirement: FIX-01
    verification:
      - kind: integration
        ref: "scratch h31 check.sh g2cr on HEAD (JUCE 8.0.15, hardened libc++)"
        status: pass
      - kind: unit
        ref: ".claude/scripts/tests/test-phase29-corrections.sh#G2CR-01 + 'gap: G2CR-01' + 4 'g2cr-01: partial revert' controls"
        status: pass
    human_judgment: false
  - id: D2
    description: "Binaural decoder stays unprepared and silent on a non-positive block size or when never prepared; two Corrected notes"
    requirement: FIX-01
    verification:
      - kind: integration
        ref: "scratch h31 check.sh g2wr03 on HEAD (JUCE 8.0.15, hardened libc++)"
        status: pass
      - kind: unit
        ref: ".claude/scripts/tests/test-phase29-corrections.sh#G2WR-03 + 'gap: G2WR-03' + 3 'g2wr-03: partial revert' controls"
        status: pass
    human_judgment: false
  - id: D3
    description: "Adjacency: untouched fences byte-identical, frontmatter unchanged, lint counts unchanged, gates green, every earlier test PASS line kept"
    requirement: FIX-05
    verification:
      - kind: other
        ref: "29-gate.py --plan 29-03 / --plan 29-18 fails=0; research-lint caveat-downgraded 5 / 4, 0 error 0 warn; comm -23 of PASS lines empty; check-research-corpus.sh exit 0"
        status: pass
    human_judgment: false

duration: 14min
completed: 2026-11-19
status: complete
---

# Phase 29 Plan 31: G2CR-01 and G2WR-03 Gap Closure Summary

**The dynamics RMS detector and gain smoother now reset on every prepare (RMS sum a clamped double, no NaN on re-prepare or on silence), and the binaural decoder stays silent and unprepared on a 0 block size; both proven on the real fences against JUCE 8.0.15 and guarded by blob and partial-revert controls.**

## Performance

- **Duration:** 14 min
- **Started:** 2026-11-19T19:49:48Z
- **Completed:** 2026-11-19T20:03:47Z
- **Tasks:** 3
- **Files modified:** 3 (plus this SUMMARY)

## Accomplishments

- G2CR-01 closed: `RMSDetector::prepare` assigns its window (`buffer.assign((size_t) juce::jmax(1, windowSamples), 0.0f);`), resets `writeIndex` and `sum = 0.0;`, the member is `double sum = 0.0;`, `process()` returns `sqrt(jmax(0.0, sum) / size)`; `GainSmoother::prepare` sets `smoothedGain = 1.0f;`. `CustomCompressor` is byte-identical.
- The fresh-instance NaN found by the planning probe is closed with it: 109 of 200 runs NaN before, 0 after, silence floor -155 dB instead of -55.2 dB.
- G2WR-03 closed: `prepareToPlay` returns with `blockSize = 0` for `samplesPerBlock <= 0`; `processBlock` clears and returns while `blockSize == 0`.
- Test script: 2 GAP rows (full 40-char shas), 2 blob controls, 7 partial-revert controls; 88 PASS lines (77 before), last line `PASS`, `INFO gap fix-text assertions: 14`.

## Task Commits

1. **Task 1: G2CR-01 (tracer)** - `6a1487bd26d512c872ae919e25d69d9f2fc556b6` (docs, dynamics doc), `5e5c2018e5f2cc204b9f42c1e6c7dec5850bec6b` (test)
2. **Task 2: G2WR-03** - `2cfe194757670b6190be672d3fbd6e680e2f57a5` (docs, binaural doc), `9576667d02f5813b75e8c4ee42f8bddefddba2d1` (test)
3. **Task 3: regression re-run + SUMMARY** - this commit (docs)

Tracer gate: auto mode off, `human_verify_mode` end-of-phase, automated-only verify; all five Task 1 verify commands re-run on HEAD and passed before Task 2 started.

## Table B: run record (h31, compiled and run, JUCE 8.0.15 / JUCE_BUILDNUMBER 15, 2026-11-19, `-D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_EXTENSIVE`)

| Doc | Locating token | Fix | Measured at HEAD | Fence sha256 at HEAD (= passing run) |
|-----|----------------|-----|------------------|---------------------------------------|
| dynamics | `class RMSDetector` | assign + resets, double sum, clamp | rms-reprep NaN 0 of 20000, last 0.25; rms-silence NaN in 0 of 200, worst 1.79e-08 (-155.0 dB); rms-window0 size 1, out 0.5; rms-window1 0.5 / 0.25 | 03cb2ad4770c3c48fc762ce7aa29f8a3ec576198f3a61b7fbb43886d21253aae |
| dynamics | `class GainSmoother` | `smoothedGain = 1.0f;` in prepare | sm-reprep first output 1 | 3934177e6cf95b9767fadef5a78b9a3f701f7d465fd7e0f8d43b4ebedeb3b239 |
| dynamics | `class CustomCompressor` | not edited | cc-rms out 0.125745133 = fresh, GR -5.96909904 dB = fresh, diff 0; cc-equal rms0/rms5/peak0/peak5 diff 0, NaN 0; cc-fresh-peak0 hash cd6be7fa033c8c26 = base, peak5 82b298b76d574d96 = base; cc-fresh-rms max diff 2.24e-07 | f639266c22687cbe1c1a8be9ab92eb11f20fa05bc09a6938510678f3cbf95512 (= base) |
| dynamics | `class PeakDetector` | not edited | byte-identical | 483ce79f8564315240b31ff6a248f22f8e6cc3e791539beac3bbca15740ebc5d (= base) |
| binaural | `void BinauralAmbisonicsDecoder::prepareToPlay` | `samplesPerBlock <= 0` guard; clamp kept, comment changed | bin-unprep-0 / bin-unprep-neg blockSize 0, 256-sample block max abs 0; bin-trunc blockSize 0; bin-one blockSize 1, fft 2, maxerr 4.08e-08; bin-after block0 0, outmax0 0, stale 0, maxerr 1.46e-06 | 2dd5f9beae6c71adc0587b9fc5e166d7a55453a4d996d612582b3984dbdb3ba8 |
| binaural | `void BinauralAmbisonicsDecoder::processBlock` | `blockSize == 0` early return | bin-never max abs 0, exit 0; bin-reprep 0; bin-reprep-480 0; upols-fresh-256 1.46e-06; upols-fresh-480 1.7e-06 | 4518b8aed3da224bccd407dd9b6d77fbd2812d5ecea2f6e9cbb3f78c4df4eb6d |
| binaural | `class BinauralAmbisonicsDecoder` (§6.2) | not edited | byte-identical | a5d42eafdcc9ec4dea24d80fc1b2ea1d3bc0936fa16ef862a18007091e0b2ade (= base) |
| binaural | `JUCE FFT usage for manual UPOLS` (§4.6) | not edited | byte-identical | ecea6519083daba850f17dcc738af8ddab29f83c7fc9a12aaf5e2b0902e9277e (= base) |
| binaural | `int getConvolutionLatency() const noexcept` (§6.5) | not edited | byte-identical; returns blockSize, so 0 while unprepared | 0d932385e954e0600fe7b5d04b2f22884ec8cf59f40282c5688dcc685ba7ddac (= base) |

## Table N: negative controls (base 49d75a26, the pre-fix text)

| Id | Measured defect on base |
|----|-------------------------|
| rms-reprep | NaN on 20000 of 20000, last nan |
| rms-silence | NaN in 109 of 200 fresh runs; worst non-NaN silence 0.00175 (-55.2 dB) |
| rms-window0 | buffer size 0, exit 133 (hardened trap on an empty vector) |
| rms-window1 | CONTROL: 0.5 / 0.25, exit 0 (unchanged) |
| sm-reprep | first output 0.253122091 |
| cc-rms | out 0.249998212 vs fresh 0.125745133; GR 0 dB vs fresh -5.96909904 dB; diff 0.174503058; detector level NaN |
| cc-equal-rms0 / rms5 / peak0 / peak5 | diff 0.206717983 / 0.105371997 / 0.221127376 / 0.0813477933 |
| bin-unprep-0 / bin-unprep-neg | blockSize 1 (256-sample block max abs 0.5: only one sample processed) |
| bin-one | CONTROL: blockSize 1, fft 2, maxerr 4.08e-08 (unchanged) |
| bin-never | exit 139 (segmentation fault, null FFT engine) |
| bin-trunc | blockSize 1, 256-tap filters cut to 2, maxerr 0.422 vs direct convolution |
| G2CR-01 blob | `g_g2cr01` on `6a1487bd^` fails (PASS NEGCTL) |
| G2WR-03 blob | `g_g2wr03` on `2cfe1947^` fails (PASS NEGCTL) |

## Table P: partial-revert controls and RED predicate lists

| Control | Problem reported |
|---------|------------------|
| g2cr-01: partial revert (window resized, not assigned) | prepare lacks the assign line; `.resize(` present |
| g2cr-01: partial revert (writeIndex not reset in prepare) | prepare lacks `writeIndex = 0;` |
| g2cr-01: partial revert (sum not clamped at 0) | process lacks `juce::jmax(0.0, sum)` |
| g2cr-01: partial revert (smoothedGain not reset in prepare) | GainSmoother::prepare lacks `smoothedGain = 1.0f;` |
| g2wr-03: partial revert (processBlock early return removed) | processBlock lacks `if (blockSize == 0)` and `buffer.clear();` |
| g2wr-03: partial revert (prepareToPlay guard removed) | prepareToPlay lacks `if (samplesPerBlock <= 0)` and `blockSize = 0;` |
| g2wr-03: partial revert (guard leaves blockSize 1) | prepareToPlay lacks `blockSize = 0;` |

RED, Task 1 step 2 (`g_g2cr01` on the pre-fix doc): prepare lacks the assign line; prepare lacks `sum = 0.0;`; `.resize(` present; lacks `double sum = 0.0;`; process lacks `juce::jmax(0.0, sum)`; GainSmoother::prepare lacks `smoothedGain = 1.0f;`.
RED, Task 2 step 2 (`g_g2wr03` on the pre-fix doc): prepareToPlay lacks `if (samplesPerBlock <= 0)` and `blockSize = 0;`; processBlock lacks `if (blockSize == 0)` and `buffer.clear();`.
RED harness runs (worktree, before editing): g2cr FAIL on rms-reprep, rms-silence, rms-window0, sm-reprep, cc-rms, cc-equal x4 (adjacency cases PASS); g2wr03 FAIL on bin-unprep-0, bin-unprep-neg, bin-never, bin-trunc, bin-after (adjacency cases PASS).

## Table R: 29-29 harness regression (r29, copied from the 29-29 scratch, base da646617, run on HEAD 9576667d)

| Case | Result |
|------|--------|
| tape-mono | exit 0: PASS tape-mono, tape-stereo, tape-ch3; NEGCTL-CONFIRMED (base exit 133) |
| look-reprep | exit 0: PASS look-reprep, look-reprep-smaller, look-zero, look-5ms; 2 NEGCTL-CONFIRMED |
| cc-reprep | exit 0: PASS cc-reprep, cc-zero-after-5ms, cc-5ms; 2 NEGCTL-CONFIRMED |
| fft46-zero | exit 0: PASS fft46-zero (getSize 2), fft46-sizes; NEGCTL-CONFIRMED (base exit 138) |
| bin-reprep | exit 0: PASS bin-reprep (0), bin-reprep-480 (0), upols-fresh-256 (1.46e-06), upols-fresh-480 (1.7e-06); 2 NEGCTL-CONFIRMED |
| bin-zero | superseded by G2WR-03 by design: exactly one FAIL (`FAIL bin-zero block=none fft=none maxerr=none exit=139`), PASS bin-one, NEGCTL-CONFIRMED bin-zero (base exit 138) |

The bin-zero FAIL is the h29 harness itself crashing: its `zero 0` mode runs one-sample blocks by writing into `ambiBuffer`, which an unprepared decoder never sizes (the program prints `blockSize 0 fftSize 0` and then segfaults in the harness's own `setSample`). The contract it encoded (a 0 block gives a 1-sample decoder) is the one G2WR-03 removes.

## Table C: lint (caveat-downgraded counts, unchanged)

| Doc | Caveat-downgraded | Error | Warn |
|-----|-------------------|-------|------|
| dynamics-processing-compression-limiting.md | 5 (lines now 659, 859, 898, 1239, 1281; +1 shift from the GainSmoother line) | 0 | 0 |
| ambisonics-binaural-decoding-deep-dive.md | 4 (lines now 1428, 1514, 1586, 1590) | 0 | 0 |

Gates: `29-gate.py --plan 29-03` docs=3 fails=0; `--plan 29-18` docs=2 fails=0. `check-research-corpus.sh` exit 0 (104 docs). `.claude/resource-index.json` unchanged and never staged. Both docs' frontmatter byte-identical to base; 0 home paths.

## Observations for the user

1. The planning probe found a second RMS defect that the verifier did not list: a FRESH `RMSDetector` with a float running sum reads NaN on digital silence after loud input in 109 of 200 runs (rounding residue below 0) and reads silence at up to -55.2 dB in the rest. The double sum clamped at 0 fixes both (0 of 200, -155 dB). This goes past the verifier's `missing` list; it is reversible.
2. h29's bin-zero case is superseded by G2WR-03 (Table R).
3. The §6.3 `blockSize = juce::jmax (1, samplesPerBlock);` line is now a no-op kept only because the committed GWR-02 predicate requires it; Phase 33 may retarget that predicate to the guard.
4. The §4.6 FFT sketch still clamps a 0 block to 1 (G2IN-03, deferred to Phase 33); it was not touched (fence sha equal to base).

## Files Created/Modified

- `research/dynamics-processing-compression-limiting.md` - RMSDetector / GainSmoother fixes, three Corrected notes (§2.2, §3.2, §14.1)
- `research/ambisonics-binaural-decoding-deep-dive.md` - §6.3 guard, §6.4 early return, two Corrected notes
- `.claude/scripts/tests/test-phase29-corrections.sh` - `member`, `g_g2cr01`, `in_order`, `g_g2wr03`, `drop_block`; 2 GAP rows; 7 partial-revert controls

## Decisions Made

- Double running sum with a 0 clamp (not a float sum with the clamp only, which leaves the -55 dB floor).
- Clamp line kept in §6.3 (GWR-02 predicate); only its trailing comment changed.
- Mutation (a) of G2CR-01 uses the pre-fix line literal `        buffer.resize(windowSamples, 0.0f);` copied from the base text.

## Deviations from Plan

1. **[Rule 3 - Blocking] r29 copy of h29 `check.sh` made executable.** Found during Task 3: the 29-29 `check.sh` is mode 644 in `O`, so the Task 3 verify's `[ -x "$S/r29/h29/check.sh" ]` would print "r29 absent" and exit 3. `chmod +x` applied to the copy in this plan's scratch only; `O` untouched.
2. **h31 asserts more than the plan listed (additions only).** Fence-identity PASS lines `fence-peak`, `fence-cc`, `fence-62`, `fence-46`, `fence-65` carry the FIX-05 adjacency truth; in g2wr03, `bin-reprep`, `bin-reprep-480` and `upols-fresh-*` run on the fixed side only, because the base (49d75a26) already carries the 29-29 history fix, so a base run would not be a defect control.
3. **Base sha.** The plan was written at HEAD 5461a0ab; execution started at 49d75a26 (the docs-only commit that created plans 29-31 / 29-32). The foreign-edit check against 30447d4d was empty, so 49d75a26 is the base used throughout.

No measured value differed from the planning probe: 20000 of 20000 NaN, 109 of 200, 0.253122091, 0.249998 / diff 0.1745, 2.24e-7, 1.79e-8 (-155 dB), 0.422, exit 139, exit 133, diffs 0.207 / 0.105 / 0.221 / 0.081 all reproduced.

**Total deviations:** 1 auto-fixed (Rule 3, scratch only) plus 2 recorded notes. **Impact:** none on the committed text.

## Issues Encountered

None.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- 29-32 can write its ledger rows from the four shas above.
- Deferred, untouched: G2WR-01, G2WR-02, G2IN-01..06 (Phase 33).

## Self-Check: PASSED

- FOUND: research/dynamics-processing-compression-limiting.md, research/ambisonics-binaural-decoding-deep-dive.md, .claude/scripts/tests/test-phase29-corrections.sh
- FOUND commits: 6a1487bd, 5e5c2018, 2cfe1947, 9576667d (all ancestors of HEAD); `git rev-list --count 49d75a26..HEAD` = 4
- h31 g2cr and g2wr03 exit 0 on HEAD 9576667d; test-phase29-corrections.sh last line `PASS`

---
*Phase: 29-correction-pass-by-cluster*
*Completed: 2026-11-19*
