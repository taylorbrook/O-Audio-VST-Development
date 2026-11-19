---
phase: 29-correction-pass-by-cluster
plan: 28
subsystem: research-corpus
tags: [research, gap-closure, close-out, review-disposition, resource-index, phase-gate]
status: complete

requires:
  - phase: 29-25
    provides: "WR-04, WR-05, IN-09 fixed and run-proven in the delay and dynamics guides"
  - phase: 29-26
    provides: "WR-06, WR-09 (microtonality) and WR-08 (multichannel) fixed and proven"
  - phase: 29-27
    provides: "WR-07 and IN-10 fixed and run-proven in the binaural doc"
provides:
  - "Phase-wide re-verification after the gap plans: gapdiff (a)-(e), all-plans gate, test script, lint, corpus check, home-path count"
  - "29-REVIEW-DISPOSITION.md with open: 0 (8 fixed with shas and run records, 12 deferred to Phase 33 with reasons)"
  - "Evidence that .claude/resource-index.json already matches the tree (no index commit needed)"
affects: [29-verification, 33]

actuals:
  tokens: 1296
  tasks: 2
  commits: 1
plan_head_before: b4f33967b25aa0b340dd6ccada10b9be42261482
plan_head_after: f9571acc2990bc3646fdbbbb58de7bc5c4d0acc9

tech-stack:
  added: []
  patterns:
    - "Gap close-out proof: compare manifest-listed changed paths, per-commit scope, frontmatter bytes and fence sha256s between the pre-gap commit and HEAD, with a mutated-owner negative control"

key-files:
  created:
    - .planning/phases/29-correction-pass-by-cluster/29-28-SUMMARY.md
  modified:
    - .planning/phases/29-correction-pass-by-cluster/29-REVIEW-DISPOSITION.md

key-decisions:
  - "29 review: 8 findings fixed in 29-25..27; WR-01..03, IN-01..08, IN-11 deferred to Phase 33, 29-REVIEW-DISPOSITION.md open: 0"
  - "No resource-index commit: the full rescan leaves .claude/resource-index.json byte-identical to the HEAD blob (efa5d3e7), because the gap plans changed no frontmatter, which is all the index reads"

requirements-completed: [FIX-01, FIX-02, FIX-03, FIX-04, FIX-05, FIX-06, STAT-01, STAT-02, STAT-03]

coverage:
  - id: D1
    description: "Only the five gap docs moved since the pre-gap commit, in owner-named single-doc commits, with frontmatter unchanged, no 8.0.4 line removed, and every fence still equal to its passing run"
    requirement: FIX-01
    verification:
      - kind: other
        ref: "python3 $S/h28/gapdiff.py -> 12 PASS, SUMMARY gapdiff fails=0, exit 0 (mutated-owner copy -> FAIL b-commit-scope)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Phase-level checks green after the gap: all-plans gate, test script, lint, home-path count"
    requirement: FIX-02
    verification:
      - kind: other
        ref: "29-gate.py --all-plans -> SUMMARY all-plans plans=23 fails=0; test-phase29-corrections.sh -> PASS; research-lint.py -> 0 error, 0 non-staleness warn; git grep -c /Users/ -- research -> 25"
        status: pass
    human_judgment: false
  - id: D3
    description: "STAT-03 adjacency, empty and ordering edges of the index regeneration"
    requirement: STAT-03
    verification:
      - kind: other
        ref: "check-research-corpus.sh x2 -> PASS 104 indexed, 0 README indexed, baseline 0, no frontmatter-issues.txt, index sha256 2309c96f identical before, after run 1 and after run 2"
        status: pass
    human_judgment: false
  - id: D4
    description: "Every 29-REVIEW finding has a disposition: 8 fixed with commit and run record, 12 deferred to Phase 33 with a reason"
    verification:
      - kind: other
        ref: "plan task 2 YAML check -> 20 findings, fixed set = 8 ids, 12 deferred, open 0; ids equal 29-REVIEW.md headings; every table row 5 cells"
        status: pass
    human_judgment: false

duration: 4 min
completed: 2026-11-19
---

# Phase 29 Plan 28: Gap close-out, phase-wide re-verification and review dispositions Summary

**The whole phase is green after the gap plans (all-plans gate 23/23, test PASS, lint 0 error / 0 non-staleness warn, corpus 104/104), only the five gap docs moved since the pre-gap commit `a736cdf7`, the resource index already matched the tree (nothing to commit), and all 20 29-REVIEW findings now carry a disposition: 8 fixed, 12 deferred to Phase 33, open 0.**

`$S` = `/private/tmp/claude-501/-Users-taylorbrook-Dev-VST-development/4b930e21-5a2d-4a0d-ae82-b75f8d016322/scratchpad/plan29gaps` (scratch only; `$S/h28/` holds gapdiff.py and every output named below, nothing committed).

## Performance

- **Duration:** 4 min
- **Started:** 2026-11-19T07:32:24Z
- **Completed:** 2026-11-19T07:36:30Z
- **Tasks:** 2 / 2
- **Files modified:** 1 (plus this SUMMARY)

## Accomplishments

- gapdiff.py (checks a-e) passes on HEAD; a copy with one owner mutated fails check (b), so the check can fail.
- Phase-wide gates re-run green after the gap edits (table below).
- Resource index: two full rescans leave it byte-identical to itself and to the committed blob. Recorded "index byte-identical, nothing to commit".
- 29-REVIEW-DISPOSITION.md: 20 rows, 8 fixed (each with fixing plan, sha and PASS run record), 12 deferred (each `Phase 33:` with a reason), `open: 0`, `total: 20`, titles and `recorded` unchanged.

## Task Commits

1. **Task 1 (tracer): phase-wide re-verification, then the index commit** - no commit. The index was byte-identical after the rescan (evidence below). Tracer gate: gapdiff re-run on the final HEAD `f9571acc`, 12 PASS, exit 0.
2. **Task 2: record every 29-REVIEW disposition** - `f9571acc` (docs) - 29-REVIEW-DISPOSITION.md only

## Evidence table (SC1-SC5 and gap truth G)

| Criterion | Command | Result |
|-----------|---------|--------|
| SC1 no needs-fix, Category 1 code corrected, 0 lint errors | `grep -rl '^status: needs-fix' research`; `research-lint.py --json $S/h28/lint-end.json` | 0 docs; findings: 0 error, 56 warn (never-verified 26, juce-version-stale 20, age-stale 10 only), 58 info, all caveat-downgraded |
| SC2 version hits classified, no bulk replace | `git diff 8f348be1 -- research \| grep -c '^-.*8\.0\.4'`; gapdiff (d) | 39 (same as at verification); 0 removed `8.0.4` lines since `a736cdf7` |
| SC3 domain corrections in place | `bash .claude/scripts/tests/test-phase29-corrections.sh` | last line `PASS`; 0 FAIL; FIX-02..06 and 21 NEGCTL lines PASS |
| SC4 statuses, banners, As Built | test script SC4 lines; frontmatter census; gapdiff (c) | `PASS SC4` x2; 104 docs: 51 current, 35 as-built-noted, 12 snapshot, 3 historical, 1 each superseded, plan-unbuilt, stale; the five gap docs' frontmatter byte-identical to `a736cdf7` |
| SC5 validator, index 100 %, corpus exit 0 | `validate-research-frontmatter.py` over 104 docs; `check-research-corpus.sh` | validator exit 0; `PASS — 104 research docs, baseline 0, 104 indexed, 1 excluded`; CHECK 3 104 of 104; CHECK 11 README unindexed |
| Gate, all plans | `29-gate.py --all-plans` | `SUMMARY all-plans plans=23 fails=0`, exit 0 |
| Truth G (every reproduced defect in a stamped doc fixed and behaviour-proven) | closure table below; gapdiff (e) | WR-04..09, IN-09, IN-10 each map to a commit and a PASS run record; all 8 fence sha256s at HEAD equal the last passing `git:HEAD` run in h25/h26/h27. IN-11 is an accepted residual (deferred list) |
| Nothing else moved | gapdiff (a), (b) | manifest-listed paths changed `a736cdf7..HEAD` = exactly the five gap docs (0 non-manifest research paths changed); 8 research commits, each names one doc and its owning plan |
| IN-01 remainder | `git grep -c '/Users/' -- research` summed | 25 (was 32; the 7 in juce8-multichannel are gone) |
| STAT-03 adjacency | corpus CHECK 3, CHECK 11; index parse | 104 indexed = 104 non-README docs on disk; 0 README paths in the index |
| STAT-03 empty | baseline file; issues file | baseline has 0 non-comment lines; `.claude/frontmatter-issues.txt` absent |
| STAT-03 ordering | sha256 of the index before, after run 1, after run 2 | `2309c96f...` all three; `cmp` run 1 vs run 2 identical; `git hash-object` equals `HEAD:.claude/resource-index.json` (`efa5d3e7`) |

gapdiff output (final HEAD): `PASS a-changed-set`, `PASS b-commit-scope commits=8 bad=[]`, `PASS c-frontmatter docs=5 differing=[]`, `PASS d-no-8.0.4-removed removed=0`, 8 x `PASS e-fence` (BBDDelay `bb43e64c`, TapeDelay `c1a44a07`, LookAheadCompressor `37f94497`, MicrotonalVocoder `af1c6388`, BinauralAmbisonicsDecoder class `a5d42eaf`, prepareToPlay `1d1e1eb2`, processBlock `c9b86671`, §4.6 `473edc45`), `SUMMARY gapdiff fails=0`.

## Closure table

| Finding | Doc | Fix | Run record | Commit |
|---------|-----|-----|------------|--------|
| WR-04 | delay-effects-comprehensive-guide.md | BBDDelay sets a 1 s maximum before `delayLine.prepare` | h25 bbd PASS on 25def2b6: 4800 -> 4801, 48000 -> 48001; base 3 | 29-25 `8c7d60c9` |
| WR-05 | delay-effects-comprehensive-guide.md | TapeDelay channel bound, `advanceModulation()` once per frame, `process()` | h25 tape PASS: wow pi/2, L-R 0, ch 2 guarded; base 2x, exit 133 | 29-25 `1869415e` |
| WR-06 | microtonality-implementation-juce.md | vocoder loops `min(carriers, envelopes)`, 0.0f with none | h26 voc PASS on 0feebe0b: finite, 0, bit-identical where base was right; base exit 133, NaN | 29-26 `05ac0a9b` |
| WR-07 | ambisonics-binaural-decoding-deep-dive.md | FFT = `nextPowerOfTwo (2 * blockSize)` in §6.3, §4.6, §4.4, Appendix A | h27 upols / fft46 PASS on 5352cda7: B 300, 480 within 1.5e-6; base 7.12, 8.02 | 29-27 `b5bd443b`, `5352cda7` |
| WR-08 | juce8-multichannel-spatial-audio.md | seven Sources lines repo-relative, present in 8.0.15 | paths 7 missing [], 0 home paths; gate 29-16 fails=0 | 29-26 `0feebe0b` |
| WR-09 | microtonality-implementation-juce.md | As Built row: WtSynthesiser.h in O-simpleWavetable only; VoiceAllocator.h port in O-GranulatorInstrument | fact triple `1 0 1`; gate 29-19 fails=0 | 29-26 `27923ee1` |
| IN-09 | dynamics-processing-compression-limiting.md | `jmax (1, ...)` keeps one look-ahead slot | h25 look PASS: 0 ms -> 1; 5 ms -> 240; base exit 133 | 29-25 `25def2b6` |
| IN-10 | ambisonics-binaural-decoding-deep-dive.md | filter load bounded to blockSize + 1 taps, asserted | h27 taps PASS: exact, cut, empty, 1029 taps ASan clean; base heap-buffer-overflow | 29-27 `5352cda7` |

## Deferred list (owner: Phase 33)

| Finding | Owner | Reason |
|---------|-------|--------|
| WR-01 | Phase 33 | Rule-engine change in the shared research-lint-rules.yaml with new self-test samples; goes with Phase 33 strict lint (LINT-04) and the deferred Phase 27 WR-07 caveat change. None of the 21 iir-default-ctor info findings hides unfixed code; 29-25..27 re-listed every caveat-downgraded finding in their docs |
| WR-02 | Phase 33 | 29-gate.py is phase-local; Phase 33 strict mode surfaces caveat downgrades and new suppressions. The gap plans did the G2 check by hand; the verifier's optional G2 note is folded in |
| WR-03 | Phase 33 | All 52 current-claim / instruction rows were edited; gap edits touch no FACT-HITS line (gapdiff a-b) |
| IN-01 | Phase 33 | 25 absolute home paths remain in seven docs (prism 11, intonationpad 5, repo-modernization 4, Contrabass 2, framework-updates 1, logic-pro-dbap 1, microtonal-dorico 1); Phase 33 removes them and adds a lint rule |
| IN-02 | Phase 33 | Test tooling (SC2 parsing); the test passes today |
| IN-03 | Phase 33 | Test tooling (SC3 substring checks, dead code); the test passes today |
| IN-04 | Phase 33 | Test tooling (class-table sync check); the two tables agree today (231 rows) |
| IN-05 | Phase 33 | S7 corpus-data dependence must be fixed in the plan that fills `plugins:` for STAT-04 |
| IN-06 | Phase 33 | Plain `Corrected <date>:` paragraph form joins the README contract and G6 there |
| IN-07 | Phase 33 | End-anchor the iir caveat pattern together with WR-01 |
| IN-08 | Phase 33 | 29-gate.py CLI rough edges; fix only if Phase 33 reuses the gate |
| IN-11 | Phase 33 (or `/gsd-code-review 29 --fix` sooner) | UpdateChecker in licensing-distribution.md needs a design rework (semantic-version compare, instance-owned notification via SafePointer or WeakReference, bounded read). **Accepted residual against truth G until then.** |

## Index

Unchanged: no commit. `git status --porcelain -- research` was empty before the rescan (no other session held an uncommitted doc); after two rescans `git status --porcelain -- .claude/resource-index.json` was empty and the working file hashes to the HEAD blob `efa5d3e7`. The orchestrator's dispatch note (index not dirty) was correct: the generator reads frontmatter only, and gapdiff (c) shows the gap plans left all five docs' frontmatter byte-identical, so the edit hook had nothing to change.

## Decisions Made

- 29 review: 8 findings fixed in 29-25..27; WR-01..03, IN-01..08, IN-11 deferred to Phase 33, 29-REVIEW-DISPOSITION.md open: 0.
- No index commit, recorded with hash evidence rather than an empty commit.

## Deviations from Plan

**1. [Rule 3 - Blocking] Plan verify `grep '^PASS'` on the corpus output can never match**
- **Found during:** Task 1
- **Issue:** check-research-corpus.sh prints ANSI colour codes even when redirected, so its pass line is `ESC[0;32m[check-research-corpus] PASS — ...`. The plan's verify as written exits 1 although the corpus check exits 0.
- **Fix:** Verified with the colour codes stripped (`sed $'s/\x1b\\[[0-9;]*m//g' | grep -E '^\[check-research-corpus\] (PASS|FAIL)'`), which prints the PASS line and no FAIL. No tooling changed (the plan forbids it).
- **Files modified:** none

**2. [Process] Disposition frontmatter set with an exact-match in-place substitution**
- **Found during:** Task 2
- **Issue:** The plan asks for the Edit tool; the 20 `disposition: open` lines are identical except for the preceding id line.
- **Fix:** A scratch Python step replaced each `id / severity / disposition: open` triple only after asserting it occurs exactly once, plus `open: 20` -> `open: 0`; the table was changed with one Edit. `git diff` shows only disposition, `open:` and table lines changed (41 +/41 -); titles and `recorded` untouched.
- **Files modified:** 29-REVIEW-DISPOSITION.md (commit `f9571acc`)

**Total deviations:** 2 (1 plan-verify defect worked around without changing tooling, 1 editing-method detail). **Impact:** none on the results.

## Issues Encountered

None.

## Observation for the user (not a memory edit)

ASan initialised and ran on this machine with Apple clang 21 during planning (`$S/asan.out`) and in 29-27 execution (two ASan binaries ran to completion, one caught the base heap-buffer-overflow). Memory `critical_asan_runtime_hangs_at_init_on_macos26_xcode263` says ASan hangs at init; it was written for clang 17 and looks out of date for the current toolchain.

## Known Stubs

None.

## Next Phase Readiness

Phase 29 gap closure is ready for re-verification. Phase 33 inherits the 12 deferred findings above, plus the existing Phase 27 / 28 deferrals. Nothing is left uncommitted from this plan; harness files stay in `$S/h28`.

## Self-Check: PASSED

- FOUND: .planning/phases/29-correction-pass-by-cluster/29-REVIEW-DISPOSITION.md, .planning/phases/29-correction-pass-by-cluster/29-28-SUMMARY.md
- FOUND: f9571acc (ancestor of HEAD); fix shas 8c7d60c9, 1869415e, 25def2b6, 05ac0a9b, 27923ee1, 0feebe0b, b5bd443b, 5352cda7 all ancestors of HEAD
- Plan verify task 2: YAML check exit 0; `grep -c 'Phase 33'` on this SUMMARY >= 12

---
*Phase: 29-correction-pass-by-cluster*
*Completed: 2026-11-19*
