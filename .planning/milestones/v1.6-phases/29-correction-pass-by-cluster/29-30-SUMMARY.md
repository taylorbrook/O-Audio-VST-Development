---
phase: 29-correction-pass-by-cluster
plan: 30
subsystem: research-corpus
tags: [research, gap-closure, review-ledger, regression-test, negative-control, phase-gates]

requires:
  - phase: 29-correction-pass-by-cluster
    provides: "29-29 fix commits 102f7d5a, 198a515b, 76636742, 916a09d3, 315e8ac9, 2f2e7f6b; 29-25..27 fix commits; 29-GAPS-REVIEW.md findings"
provides:
  - "29-REVIEW-DISPOSITION.md records all 31 findings (20 29-REVIEW + 11 29-GAPS-REVIEW), open 0, total 31"
  - "Committed ledger assertion with three negative controls"
  - "Committed fix-text assertions for all 12 gap fixes, each negative-controlled on the fix commit's pre-fix blob"
  - "Phase-wide re-verification after the gap closure: all gates green"
affects: [phase-29-verification, phase-33-close-out, gsd-validate-phase-29]

actuals:
  tokens: 4500
  tasks: 3
  commits: 3
plan_head_before: 2e60126f43ba2d7c5ef4a1fb01ab2b9d680b2e65
plan_head_after: 30447d4d3edc8de017831640395943b867e752e4

tech-stack:
  added: []
  patterns:
    - "Gap fix-text predicate table (name, doc, fix sha, predicate): case on the working tree, negctl on git show <sha>^:<doc>"
    - "Ledger regression assertion over a GSD disposition file whose regenerator does not know the gap-review id prefixes"

key-files:
  created: []
  modified:
    - .planning/phases/29-correction-pass-by-cluster/29-REVIEW-DISPOSITION.md
    - .claude/scripts/tests/test-phase29-corrections.sh

key-decisions:
  - "29 gap review: GWR-01, 02, 04, 05, 06 fixed in 29-29; GWR-03, GWR-07, GIN-01..04 deferred to Phase 33; 29-REVIEW-DISPOSITION.md 31 findings, open 0; gap fixes now asserted in test-phase29-corrections.sh"
  - "Ledger assertion requires each fixed row's sha to resolve as a commit (git rev-parse), not just a 7+ hex token, because measured values such as 0.00999999978 are all-hex digits"
  - "Exactly 12 gap negative controls, one per named fix commit; the WR-07 parts landed in 5352cda7 (4.6, 4.4, Appendix A) are covered by the IN-10 control on the same commit"

patterns-established:
  - "A gap fix counts as guarded only when a committed predicate fails on the real pre-fix blob"

requirements-completed: [FIX-01, FIX-02, FIX-03, FIX-04, FIX-05, FIX-06, STAT-01, STAT-02, STAT-03]

coverage:
  - id: D1
    description: "29-REVIEW-DISPOSITION.md: gap_review key, 11 GWR / GIN rows (5 fixed with 29-29 shas and h29 run records, 6 deferred with Phase 33 reasons), total 31, open 0"
    requirement: FIX-02
    verification:
      - kind: unit
        ref: ".claude/scripts/tests/test-phase29-corrections.sh#ledger: 31 findings dispositioned, open 0 (+3 NEGCTL ledger:)"
        status: pass
      - kind: other
        ref: "python3 frontmatter id count -> 31, open 0"
        status: pass
    human_judgment: false
  - id: D2
    description: "12 committed gap fix-text assertions (WR-04, WR-05, IN-09, WR-06, WR-09, WR-08, WR-07, IN-10, GWR-01, GWR-04, GWR-02, GWR-05), each failing on its fix commit's pre-fix blob"
    requirement: FIX-01
    verification:
      - kind: unit
        ref: ".claude/scripts/tests/test-phase29-corrections.sh#gap fix-text assertions (12 cases + 12 NEGCTL gap:)"
        status: pass
    human_judgment: false
  - id: D3
    description: "Phase gates after the gap closure: all-plans gate fails=0, corpus PASS with the index byte-identical over 3 runs, lint error 0, removed 8.0.4 lines 39, only the five 29-29 docs moved"
    requirement: STAT-03
    verification:
      - kind: other
        ref: "29-gate.py --all-plans -> SUMMARY all-plans plans=23 fails=0"
        status: pass
      - kind: other
        ref: "check-research-corpus.sh x3 PASS (104 docs, baseline 0, 104 indexed); resource-index sha 2309c96f unchanged; git status empty"
        status: pass
      - kind: other
        ref: "scratch h30/gapdiff2.py (a)-(e) PASS"
        status: pass
    human_judgment: false

duration: 6min
completed: 2026-11-19
status: complete
---

# Phase 29 Plan 30: Gap Review Dispositions and Gap-Fix Regression Checks Summary

**All 31 Phase 29 review findings are now recorded in the disposition ledger with open 0. The 11 29-GAPS-REVIEW rows have 5 fixed (with 29-29 shas and h29 measurements) and 6 deferred to Phase 33. test-phase29-corrections.sh now asserts that ledger and the text of all 12 gap fixes. Each new assertion has a negative control that fails on the real pre-fix text, so reverting any gap fix now turns a committed check red.**

## Performance

- **Duration:** about 6 min (18:33:11Z to 18:39Z)
- **Started:** 2026-11-19T18:33:11Z
- **Completed:** 2026-11-19
- **Tasks:** 3 (1 tracer, 1 TDD, 1 auto)
- **Files modified:** 2

## Accomplishments

- **Ledger.** `29-REVIEW-DISPOSITION.md` gains `gap_review: 29-GAPS-REVIEW.md`, 11 frontmatter entries and 11 table rows after IN-11, `total: 31` and one footer line. The 20 original entries are unchanged: the diff is 58 added lines and one changed line (`total: 20` to `total: 31`).
- **Ledger assertion.** The ledger case checks:
  - 31 ids, the same in the frontmatter and in the table
  - matching severity and disposition for each id
  - open 0, total 31, no `open` disposition
  - the fixed set equals the 13 expected ids
  - every fixed row cites a sha that resolves as a commit
  - every deferred row starts with `Phase 33`

  Three negative controls run on in-memory copies: GWR-06 flipped to open, GIN-04 removed, and a `Phase 33` prefix stripped.
- **Gap fix-text assertions.** Two helpers, `klass()` and `fence_with()`, mirror the regions that the 29-29 `fence.py` extracts. There are 12 predicates. Each runs on the working-tree doc, and each negative control runs the same predicate on `git show <fix>^:<doc>`.
- **Test output.** The test now prints 77 PASS lines, up from 49. All 49 earlier lines are still printed, it prints no FAIL line, and the last line is `PASS`.

## Disposition summary (31 findings)

| Source | Fixed | Deferred |
|--------|-------|----------|
| 29-REVIEW (20) | WR-04..WR-09, IN-09, IN-10 (8) | WR-01..03, IN-01..08, IN-11 (12) |
| 29-GAPS-REVIEW (11) | GWR-01, 02, 04, 05, 06 (5) | GWR-03, GWR-07, GIN-01..04 (6) |

New rows:

| Id | Disposition | Source cell (abridged) |
|----|-------------|------------------------|
| GWR-01 | fixed | 29-29 916a09d3; tape-mono PASS (mono prepare + 2-ch buffer exit 0); base exit 133 |
| GWR-02 | fixed | 29-29 2f2e7f6b; bin-zero / fft46-zero PASS (block 1, FFT 2, err 4.08e-8); base exit 138 |
| GWR-03 | deferred | Phase 33: documented limit; truncation flag and 6.5 partition sentence are design additions |
| GWR-04 | fixed | 29-29 315e8ac9, with the 14.1 CustomCompressor sibling; look-reprep / cc-reprep PASS; base stale 0.5 / 0.00999999978; class residual (CircularDelayBuffer, DualBufferReverseDelay, SingleBufferReverseDelay, RMSDetector) Phase 33 |
| GWR-05 | fixed | 29-29 2f2e7f6b; bin-reprep PASS (max abs 0); base 4.136 / 6.6e-7 |
| GWR-06 | fixed | 29-29 102f7d5a, 198a515b; CHANGE_LIST 8.0.11 entry; 0 lines left (base 3); test 76636742 with pre-fix-blob negative controls |
| GWR-07 | deferred | Phase 33: vocoder setter threading model |
| GIN-01 | deferred | Phase 33: TapeDelay dry / wet and denormal consistency |
| GIN-02 | deferred | Phase 33: M_PI to juce::MathConstants in a portability sweep |
| GIN-03 | deferred | Phase 33: As Built steal-policy wording; header comment to the O-GranulatorInstrument backlog |
| GIN-04 | deferred | Phase 33: one 0 ms look-ahead contract for 9.1 and 14.1 |

## Test-script additions

| Block | Cases | Negative controls |
|-------|-------|-------------------|
| Ledger | `ledger: 31 findings dispositioned, open 0` | 3 (`NEGCTL ledger:`) |
| Gap fix-text | 12 (named by finding id) | 12 (`NEGCTL gap: '<name>' fails on the pre-fix blob (<sha>^)`) |

Total: 13 new cases and 15 new negative controls. PASS lines went from 49 to 77, and `comm -23` of the sorted before / after PASS lines is empty. A run with `HOME` set to an empty directory prints `INFO WR-08 JUCE path check skipped: ~/JUCE/modules absent` and still ends `PASS`.

### RED evidence (task 2: each predicate on its fix commit's pre-fix blob)

| Case | Blob | Problems on the pre-fix blob |
|------|------|------------------------------|
| WR-04 | 8c7d60c9^ | setMaximumDelayInSamples x0 in BBDDelay, want 1 |
| WR-05 | 1869415e^ | no `void advanceModulation()`, no `void process (...)`, advanceModulation on 0 lines |
| IN-09 | 25def2b6^ | LookAheadCompressor lacks the jmax(1, ...) slot |
| WR-06 | 05ac0a9b^ | no `std::min(carrierFrequencies.size(), envelopes.size())`, no `n > 0 ?` |
| WR-09 | 27923ee1^ | As Built row says WtSynthesiser.h ships in both; no VoiceAllocator.h path |
| WR-08 | 0feebe0b^ | 7 absolute home paths; 2 cited paths missing under ~/JUCE |
| WR-07 | b5bd443b^ | all five banned forms present; nextPowerOfTwo (2 * x0 |
| IN-10 | 5352cda7^ | filter-load clamp x0, want 2 |
| GWR-01 | 916a09d3^ | preparedChannels on 0 lines; channel bounded by lowpassFilters.size() |
| GWR-04 | 315e8ac9^ | both classes: .assign( x0 and .resize( present |
| GWR-02 | 2f2e7f6b^ | lacks both jmax (1, ...) forms |
| GWR-05 | 2f2e7f6b^ | prepareToPlay lacks prevInputBlocks[n].assign(, still has .resize( |

What the RED results show: every predicate failed on its planned content, and none failed because of a region-extraction error (zero or several class starts). On the working tree all 12 pass. The ledger predicate was also run on the HEAD-before ledger (20 rows) and failed for the intended reason: 11 gap ids were missing and total was 20.

## Evidence (task 3)

| Check | Command | Result |
|-------|---------|--------|
| G2: only the five 29-29 docs moved | `$S/h30/gapdiff2.py` (a) | PASS: the manifest-changed set since `da646617` is exactly the five; no non-manifest research change |
| Commit scope | gapdiff2 (b) | PASS: 5 commits, one research doc each, all `docs(29-29)` |
| Frontmatter / STAT-03 empty edge | gapdiff2 (c), (d) | PASS: 5 frontmatter blocks byte-identical; `git diff --quiet da646617 HEAD -- .claude/resource-index.json` |
| No new home path | gapdiff2 (e) | PASS: sum 25 (ceiling 25) |
| SC1-SC5 phase gate | `29-gate.py --all-plans` | `SUMMARY all-plans plans=23 fails=0`; G4 PASS on the microtonality guide (STAT-01 adjacency) |
| Corpus (STAT-03 adjacency / empty) | `check-research-corpus.sh` (3 runs) | PASS: 104 docs, 0 failing, baseline 0 (CHECK 1), 104 indexed of 104 expected (CHECK 3), README contract unindexed (CHECK 11). No README path in the index, 104 non-README docs on disk |
| STAT-03 ordering | sha256 of `.claude/resource-index.json` before, between and after the runs | one value (2309c96f...); `git status --porcelain` on it empty; never staged |
| SC2 / SC3 / SC4 and the gap fixes | `test-phase29-corrections.sh` | PASS (77 PASS lines) |
| Lint | `research-lint.py --json $S/h30/lint-end.json` | error 0 (warn 56, info 58) |
| Removed 8.0.4 lines | `git diff 8f348be1 -- research \| grep -c '^-.*8\.0\.4'` | 39 |
| GWR-06 closure | test GWR-06 cases + 2 negative controls | PASS |
| STAT-01 ordering | gapdiff2 (a) | the microtonality guide is not among the docs changed since the 29-29 base; no As Built table changed |
| STAT-01 empty edge | WR-09 case | fails if the VoiceAllocator.h path is absent from the row, or if the file lacks `struct VoiceAllocator` |
| Read-only test | `git diff --quiet -- research .planning/phases/29-correction-pass-by-cluster` | clean after every run |

The corpus `--self-test` was not re-run because no file it covers changed.

## Task Commits

1. **Task 1 (tracer): ledger dispositions + ledger assertion**
   - `b296a4fe` docs(29-30): record 29-GAPS-REVIEW dispositions (5 fixed in 29-29, 6 deferred to Phase 33)
   - `1f040fa1` test(29-30): assert every review finding is dispositioned, open 0
   - Tracer gate (interactive, end-of-phase, automated-only verify): verify re-run passed, so expansion went ahead.
2. **Task 2 (TDD): gap fix-text assertions**
   - `30447d4d` test(29-30): assert every gap fix's text, negative control on the pre-fix blob
3. **Task 3: phase-wide re-verification.** Scratch only, no commit besides this SUMMARY.

Each commit names one path. The O-simpleDrumMachine session modified `plugins/O-simpleDrumMachine/.planning/stages/1-foundation/CONTEXT.md` during this plan. That file was not staged.

## Files Created/Modified

- `.planning/phases/29-correction-pass-by-cluster/29-REVIEW-DISPOSITION.md`: `gap_review` key, 11 findings and rows, `total: 31`, footer line
- `.claude/scripts/tests/test-phase29-corrections.sh`: ledger block (`ledger()`, `is_commit()`, 1 case, 3 negative controls); gap block (`klass()`, `fence_with()`, 12 predicates, `INFO gap fix-text assertions: 12`, 12 cases, 12 negative controls)

## Decisions Made

- The fixed-row sha check resolves each candidate with `git rev-parse --verify <sha>^{commit}`. A bare hex-token match would be vacuous, because GWR-04's Source contains `0.00999999978`, which is all hex digits.
- The WR-09 repo-side half (VoiceAllocator.h exists and contains `struct VoiceAllocator`, and no tracked WtSynthesiser in O-GranulatorInstrument) is part of the case only. The negative control evaluates just the doc-text predicate.
- The WR-08 `~/JUCE` path half is part of the predicate when `~/JUCE/modules` exists. On the pre-fix blob it adds two missing paths alongside the 7 home paths.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] The task 3 verify line's `grep -q '^PASS'` cannot match the corpus output**
- **Found during:** Task 3
- **Issue:** `check-research-corpus.sh` writes ANSI colour codes even when redirected. Its PASS line is `ESC[0;32m[check-research-corpus] PASS — ...`, so no line starts with `PASS`. The verify command exactly as written exits 1. The same was true for the 29-29 scratch `corpus.txt`.
- **Fix:** Ran the command as written (exit 1 at that grep) and recorded it. Then ran the same chain with the colour stripped (`sed $'s/\x1b\\[[0-9;]*m//g' | grep -q '^\[check-research-corpus\] PASS'`). It reached the end and printed count 0 for the index status. The corpus script exited 0 on every run.
- **Files modified:** none (scratch only)
- **Commit:** none

**2. [CLAUDE.md] Commits on `main`**
- `git.base-branch --is-protected main` reports true. The project CLAUDE.md requires trunk-based work on `main` in the single checkout, and the orchestrator dispatched this plan as a sequential executor there, as it did for 29-29. Commits were path-scoped, and branch and status were re-checked before each one.

**Total deviations:** 1 auto-fixed (verify-command defect), 1 CLAUDE.md-driven. **Impact on plan:** none on deliverables.

## Issues Encountered

- The plan's `fails_when` for the index-status count treats a non-zero exit as failure. However, `grep -c .` exits 1 when it prints `0`, which is the passing value. The printed count (0) is the meaningful result here, as in the earlier gap plans.

## Observations for the user

1. The GSD ledger regenerator parses only CR / BL / WR / IN ids. Regenerating `29-REVIEW-DISPOSITION.md` (for example through `/gsd-code-review`) would drop the 11 GWR / GIN rows. The new ledger case turns the test red if that happens.
2. Line 40 of `.planning/research/PITFALLS.md` still credits JUCE 8.0.15 with moving `juce_AudioProcessor.h` into the headless module. That is the origin of GWR-06, and it is outside research/, so it was not edited.
3. 29-VALIDATION can now be re-audited (`/gsd-validate-phase 29`). The static checks its re-audit list asks for are committed: the 29-25..27 fix-text checks with negative controls, the multichannel home-path count, the As Built VoiceAllocator row, and the disposition ledger count.

## Known Stubs

None.

## User Setup Required

None.

## Next Phase Readiness

Phase 29 is complete (30 of 30 plans) and ready for phase verification. Six gap-review findings and the resize-in-prepare class residual go to Phase 33.

## Self-Check: PASSED

- FOUND: `.planning/phases/29-correction-pass-by-cluster/29-REVIEW-DISPOSITION.md`, `.claude/scripts/tests/test-phase29-corrections.sh`
- FOUND: b296a4fe, 1f040fa1, 30447d4d (ancestors of HEAD); no deletions in any commit

---
*Phase: 29-correction-pass-by-cluster*
*Completed: 2026-11-19*
