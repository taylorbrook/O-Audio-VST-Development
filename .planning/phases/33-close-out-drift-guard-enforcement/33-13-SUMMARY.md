---
phase: 33-close-out-drift-guard-enforcement
plan: 13
subsystem: research-corpus
tags: [research-corpus, review-fix, d-15, pd-17, sa-1, rt-hub, census, d-18-wave-2, resource-index]
status: complete

requires:
  - phase: 33-close-out-drift-guard-enforcement
    provides: "33-01/33-02: PIN 762c74d40376, PD-13..PD-17, census rows owned by 33-13; 33-03..33-12b: content wave docs (lo-fi, drum, reverb mapping) and the RV29.IN-01 home-path fix"
provides:
  - "RT hub: rt-latency-override says no AudioProcessor subclass declares getLatencySamples and names the two static DSP helpers; SmoothedValue Verified-against names approximatelyEqual with the exactlyEqual non-finite fallback"
  - "Eight research docs carry the RV29 / RV31 review fixes, one single-file commit each"
  - "All 16 census rows owned by 33-13 fixed with a sha; no content-wave row (33-03..33-13) pending"
  - "D-18 wave 2 closed: whole corpus has no strict-relevant finding; .claude/resource-index.json committed once, alone (b882f8cd)"
affects: [33-15, 33-17, 33-21, 33-25]

actuals:
  tokens: 20425
  tasks: 3
  commits: 12
plan_head_before: 5499cf51ddc6bf265ab94e3da377322db724d639
plan_head_after: b882f8cd9990f10d128c0bd76e719dc7777b9c2a

tech-stack:
  added: []
  patterns:
    - "A review fix that touches a snippet is checked by compiling the edited fence: the detector classes were compiled and run with a stub jmax; TapeDelay was type-checked against the JUCE 8.0.15 headers with clang++ -fsyntax-only; each dated note states which"
    - "A review finding is re-verified at source before its wording lands; when source shows more instances than the review named, the fix names them all"

key-files:
  created: []
  modified:
    - research/juce8-realtime-safety-traps.md
    - research/sampler-beatmaker-design.md
    - research/voice-allocation-rt-safe-stealing.md
    - research/karplus-strong-simple-physical-models.md
    - research/analog-eq-modelling.md
    - research/dynamics-processing-compression-limiting.md
    - research/delay-effects-comprehensive-guide.md
    - research/microtonality-implementation-juce.md
    - research/ambisonics-binaural-decoding-deep-dive.md
    - .planning/phases/33-close-out-drift-guard-enforcement/33-MANIFEST.md
    - .claude/resource-index.json

key-decisions:
  - "RV28.IN-01: source at the PIN has two static constexpr getLatencySamples helpers (O-Emulator FixedChunkFeeder, O-Texture OverlapAddProcessor), not one; the hub names both and says the trap does not cover them"
  - "RV31.WR-01: the unconditional cap claim also appeared in the voice-allocation overview and the O-Bassoon row; both were qualified with the same worst-case wording so the class is closed, not only the review's four places"
  - "RV29 snippet fixes added dated 2026-11-22 notes that say how each was checked (compiled and run, or type-checked and not re-run), so no note claims more than was done"
  - "Index committed by 33-13 (no deferral): git status --porcelain -- research/ was empty and the index diff held only the content-wave docs"

requirements-completed: []  # LINT-04 advanced (33-13 rows closed); later 33 plans also declare it

coverage:
  - id: D1
    description: "RT hub RV28.IN-01 and IN-02 fixed at source (tracer)"
    requirement: "LINT-04"
    verification:
      - kind: other
        ref: "Task 1 verify: fixes-ok (validator, PD-13 gate, approximatelyEqual and FixedChunkFeeder present); anchors and headings identical to the PIN"
        status: pass
    human_judgment: false
  - id: D2
    description: "RV29 / RV31 review fixes in eight docs; every 33-13 census row fixed"
    requirement: "LINT-04"
    verification:
      - kind: other
        ref: "Task 2 verify: '33-13 not final []' (16 owned rows); docs-ok over the nine (33-13) docs"
        status: pass
    human_judgment: false
  - id: D3
    description: "D-18 wave 2 closed: corpus gate, census check, index commit, harness"
    requirement: "LINT-04"
    verification:
      - kind: other
        ref: "Task 3 verify: corpus strict-relevant=[]; content-wave pending []; check-research-corpus.sh rc 0 (130 docs, 130 indexed); committed-alone; test-phase33-close-out.sh PASS (0 skipped)"
        status: pass
    human_judgment: false

duration: 9 min
completed: 2026-11-22
---

# Phase 33 Plan 13: Review doc fixes and the D-18 wave 2 close Summary

**All 16 review rows owned by 33-13 are fixed, each checked at source first. The RT hub now says no `AudioProcessor` subclass declares `getLatencySamples()` and names the two static helpers that do. Its SmoothedValue entry names `approximatelyEqual`. Eight more docs carry the RV29 snippet fixes and the RV31 wording fixes. The whole corpus is clean for strict-relevant rules, and the regenerated index is committed alone.**

## Performance

- **Duration:** ~9 min (03:26Z to 03:35Z, 2026-11-23 UTC; 2026-11-22 local)
- **Tasks:** 3 of 3
- **Files modified:** 11: 9 research docs, the manifest and the index
- **Commits:** 12 before this SUMMARY: 9 single-doc commits, 2 manifest commits and 1 index commit

## Accomplishments

- PD-14 passed for all nine docs. Every subject since `8f348be1` carries a `(26..33)` scope, and `git status` was empty for each doc.
- Every row was re-verified at source before its edit:
  - JUCE 8.0.15 is at `~/JUCE` (CMake `project(JUCE VERSION 8.0.15)`). The checks covered `juce_SmoothedValue.h` `setTargetValue`, `approximatelyEqual` in `juce_MathsFunctions.h`, and `findVoiceToSteal` in `juce_Synthesiser.cpp`.
  - Plugin files were read at the PIN: `FixedChunkFeeder.h`, `OverlapAddProcessor.h`, `ModalResonator.h` and `VoiceAllocator.h`.
- Hub anchors and headings are identical to the PIN.
- Every doc passed PD-13 and the validator before its commit. The largest diff was the delay guide: 13 insertions and 6 deletions across its four rows, under the 15-line cap.

## D-15 / PD-17 ledger (33-13 rows)

| Row | Doc | Fix | Commit |
|---|---|---|---|
| RV28.IN-01 | juce8-realtime-safety-traps | no `AudioProcessor` subclass declares it; names both static helpers (`FixedChunkFeeder.h`, `OverlapAddProcessor.h`) | 8bbfdd8e |
| RV28.IN-02 | juce8-realtime-safety-traps | `approximatelyEqual (newValue, this->target)`; `exactlyEqual` for non-finite values; NaN conclusion kept | 8bbfdd8e |
| RV31.WR-01 | sampler-beatmaker-design, voice-allocation-rt-safe-stealing | cap-15 / cap-14 outcomes stated as the worst case | 13731dfb, f338fabf |
| RV31.IN-01 | karplus-strong-simple-physical-models | clamp onset (B6 / D#7) separated from stacking (D7 / F#7; four by C8), re-derived from the mode law | 5c28bc94 |
| RV31.IN-04 | voice-allocation-rt-safe-stealing | "the wavetable voice's 2 ms raised cosine ...; the MPE voice's 3 ms decay" | f338fabf |
| RV31.IN-05 | analog-eq-modelling | "Transformer stage models"; repetition dropped | 92332b03 |
| RV29.G3WR-02 | dynamics-processing-compression-limiting | non-finite guard in `RMSDetector` and `PeakDetector` | 6d9dcb98 |
| RV29.G3WR-03 | dynamics-processing-compression-limiting | one-sample default window | 6d9dcb98 |
| RV29.G3IN-01 | dynamics-processing-compression-limiting | comment above `prepare()`: a full reset, not for live parameter changes | 6d9dcb98 |
| RV29.GIN-01 | delay-effects-comprehensive-guide | `process()` documented as wet-only | 9f58ef15 |
| RV29.GIN-02 | delay-effects-comprehensive-guide | `juce::MathConstants<float>::twoPi` | 9f58ef15 |
| RV29.G2IN-01 | delay-effects-comprehensive-guide | note says unprepared channels pass dry; prepare with the bus width | 9f58ef15 |
| RV29.G2IN-02 | delay-effects-comprehensive-guide | `sampleRate = 44100.0`, phases reset, early return when unprepared | 9f58ef15 |
| RV29.GIN-03 | microtonality-implementation-juce | "same order of preference"; physically held keys only | 669ca4b7 |
| RV29.G2IN-03 | ambisonics-binaural-decoding-deep-dive | dated sentence: the `jmax` clamps only the FFT-size expression | 59ad3bc2 |
| RV29.G3IN-02 | ambisonics-binaural-decoding-deep-dive | 4.6 comment assumes `blockSize >= 1`; §6.3 treats a non-positive block as unprepared | 59ad3bc2 |

Census outcomes: `0db25f7b` (RV28), `261f8f8e` (the other 14).

## Task Commits

1. **Task 1: RT hub (tracer):** `8bbfdd8e` (doc), `0db25f7b` (census)
2. **Task 2: remaining review rows:** `13731dfb`, `f338fabf`, `5c28bc94`, `92332b03`, `6d9dcb98`, `9f58ef15`, `669ca4b7`, `59ad3bc2` (docs), `261f8f8e` (census)
3. **Task 3: wave 2 close:** `b882f8cd` (index, alone)

Tracer gate: auto mode was off, `human_verify_mode` was at its end-of-phase default, and the verify was automated-only. The tracer verify was re-run and passed (`fixes-ok`), so the plan continued.

## Index commit (PD-16)

There was no index deferral. `git status --porcelain -- research/` was empty, nothing was staged, and the branch was `main`. The index diff held only the content-wave changes: the new entries for `lofi-degradation-console-emulation.md` (plugins O-Bitrot, O-Emulator) and `sample-pad-drum-machine.md` (O-simpleDrumMachine), the reverb doc's O-simpleReverb mapping, and the updated stale_reason text. `.claude/frontmatter-issues.txt` was not touched.

## Decisions Made

See `key-decisions` in the frontmatter.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] RV28.IN-01 has two helpers at source, not one**
- **Found during:** Task 1
- **Issue:** The plan and the review name one DSP helper. At the PIN, `git grep` also finds `plugins/O-Texture/Source/DSP/OverlapAddProcessor.h:110` with the same `static constexpr int getLatencySamples()`.
- **Fix:** The hub sentence names both helpers, each cited by path and grep token at the PIN.
- **Files modified:** research/juce8-realtime-safety-traps.md
- **Commit:** 8bbfdd8e

**2. [Rule 2 - Completeness] RV31.WR-01 class closed in the voice-allocation doc**
- **Found during:** Task 2
- **Issue:** The review named lines 272 and 296. The same unconditional claim also appears in the overview bullet "Cap by counting" and in the O-Bassoon row.
- **Fix:** Both got the same worst-case qualifier. The doc changed 5 lines, under the cap, and no new design decision was needed.
- **Files modified:** research/voice-allocation-rt-safe-stealing.md
- **Commit:** f338fabf

**3. [Rule 2 - Honesty] Dated notes for the snippet fixes**
- **Found during:** Task 2
- **Issue:** The 2026-11-19 notes in the dynamics and delay docs describe the earlier fixes. Without a new note, the code changes would land with no record of how they were checked.
- **Fix:** Each doc got one dated 2026-11-22 sentence or paragraph:
  - Dynamics: compiled and run with a stub `jmax`. The figures match the review's measurement.
  - Delay: type-checked against the JUCE 8.0.15 headers, not re-run.
  - Ambisonics: points to §6.3.
- **Commits:** 6d9dcb98, 9f58ef15, 59ad3bc2

**Total deviations:** 3 auto-fixed (1 Rule 1, 2 Rule 2). **Impact:** each stays inside PD-17's limits. All three are wording or precision changes; none is a design change.

## Issues Encountered

None.

## Notes for later plans

- The delay guide still has four `M_PI` uses outside `TapeDelay::advanceModulation()`. GIN-02 covered only that function, so they were left alone. They are a candidate for a later snippet-portability pass.
- RV29.GIN-03's other half, the `VoiceAllocator.h:39` header comment that contradicts its own code, remains O-GranulatorInstrument backlog (`/improve`). No plugin source was edited.

## Next Phase Readiness

D-18 wave 2 is closed: content is complete, the corpus is clean, and the index has been committed once. The plan is ready for 33-14 and the wave-3 lint changes.

## Self-Check: PASSED

- All 9 research docs, the manifest and the index exist and are committed.
- All 12 commits are ancestors of HEAD: 8bbfdd8e, 0db25f7b, 13731dfb, f338fabf, 5c28bc94, 92332b03, 6d9dcb98, 9f58ef15, 669ca4b7, 59ad3bc2, 261f8f8e, b882f8cd.
- Plan verification:
  - Corpus strict-relevant list is empty.
  - No content-wave row is pending.
  - `check-research-corpus.sh` exits 0.
  - The index was committed alone.
  - `test-phase33-close-out.sh` prints `PASS (0 skipped)`.
