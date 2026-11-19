---
phase: 29-correction-pass-by-cluster
plan: 32
subsystem: research-corpus
tags: [review-disposition, ledger, gap-closure, negative-controls, phase-gates]

requires:
  - phase: 29-correction-pass-by-cluster
    provides: "29-31 fix commits for G2CR-01 (6a1487bd doc, 5e5c2018 test) and G2WR-03 (2cfe1947 doc, 9576667d test) with the h31 run record"
provides:
  - "29-REVIEW-DISPOSITION.md records all 41 review findings (29-REVIEW, 29-GAPS-REVIEW, 29-GAPS2-REVIEW), open: 0, total: 41, gap_review2 key"
  - "Ledger assertion in test-phase29-corrections.sh over 41 ids with a digit-bearing id class and six negative controls"
  - "Phase-wide re-verification after the third gap closure: all gates green"
affects: [29-verification, phase-33-close-out]

actuals:
  tokens: 3235
  tasks: 2
  commits: 1
plan_head_before: 9bdf486419477cbf9253de2e8ff95959ed0fd1dc
plan_head_after: 1fd681bbfa9b8dad4ae7dadef503eb6515253732

tech-stack:
  added: []
  patterns:
    - "Table-only negative control: flip a row in the table alone so the control proves the table regex parses that id form"
    - "Ledger and its assertion committed together when the assertion pins the id count"

key-files:
  created:
    - .planning/phases/29-correction-pass-by-cluster/29-32-SUMMARY.md
  modified:
    - .planning/phases/29-correction-pass-by-cluster/29-REVIEW-DISPOSITION.md
    - .claude/scripts/tests/test-phase29-corrections.sh

key-decisions:
  - "29 gap review round 2: G2CR-01 (with the fresh-instance RMS NaN) and G2WR-03 fixed in 29-31; G2WR-01, G2WR-02, G2IN-01..06 deferred to Phase 33; 29-REVIEW-DISPOSITION.md 41 findings, open 0; ledger assertion parses G2 ids"

patterns-established:
  - "Every review round's ids are appended to LEDGER_IDS and asserted; id class [A-Z][A-Z0-9]*-\\d+"

requirements-completed: [FIX-01, FIX-02, FIX-03, FIX-04, FIX-05, FIX-06, STAT-01, STAT-02, STAT-03]

coverage:
  - id: D1
    description: "All 10 29-GAPS2-REVIEW findings dispositioned in the ledger (2 fixed with 29-31 shas and h31 values, 8 deferred with Phase 33 reasons); 41 findings, open 0"
    requirement: FIX-05
    verification:
      - kind: unit
        ref: ".claude/scripts/tests/test-phase29-corrections.sh#ledger: 41 findings dispositioned, open 0"
        status: pass
      - kind: other
        ref: "plan 29-32 Task 1 verify 1 (frontmatter parse: 41 ids, open 0, total 41)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Ledger assertion parses digit-bearing ids; dropping, reopening or de-sha-ing a G2 row turns it red"
    requirement: FIX-05
    verification:
      - kind: unit
        ref: ".claude/scripts/tests/test-phase29-corrections.sh#NEGCTL ledger: (six controls)"
        status: pass
    human_judgment: false
  - id: D3
    description: "Phase gates green after the third gap closure: gapdiff3 (a)-(g), 29-gate.py --all-plans, corpus check twice with the index byte-identical, lint error 0, 39 removed 8.0.4 lines, SC2 mapping unchanged"
    requirement: FIX-02
    verification:
      - kind: other
        ref: "scratch h32/gapdiff3.py; 29-gate.py --all-plans; check-research-corpus.sh x2; research-lint.py --json; git diff 8f348be1 -- research"
        status: pass
    human_judgment: false

duration: 5min
completed: 2026-11-19
status: complete
---

# Phase 29 Plan 32: Round-2 Review Dispositions and Phase Re-verification Summary

**All 41 Phase 29 review findings are now recorded (open 0): G2CR-01 and G2WR-03 fixed with their 29-31 shas and h31 values, eight G2 findings deferred to Phase 33 with reasons, and the committed ledger assertion parses the digit-bearing G2 ids with three new negative controls. Every phase gate is green.**

## Performance

- **Duration:** 5 min
- **Started:** 2026-11-19T20:07:46Z
- **Completed:** 2026-11-19T20:13:00Z
- **Tasks:** 2
- **Files modified:** 2 (plus this SUMMARY)

## Accomplishments

- Ledger: `gap_review2: 29-GAPS2-REVIEW.md` added after `gap_review:`; 10 frontmatter entries and 10 table rows appended after GIN-04 (G2CR-01, G2WR-01..03, G2IN-01..06); `total: 41`, `open: 0`. The diff removes exactly one line (`total: 31`); the 31 existing entries and rows are byte-identical. One footer line added.
- Test: `LEDGER_IDS` 41 ids, `LEDGER_FIXED` 15 ids, id-count and total checks from `len(LEDGER_IDS)`, both ledger regexes use `[A-Z][A-Z0-9]*-\d+`, case renamed, three new negative controls.
- Phase gates re-run on HEAD 1fd681bb: all green (evidence table below).

## Task Commits

1. **Task 1: dispositions + ledger assertion (tracer)** - `1fd681bbfa9b8dad4ae7dadef503eb6515253732` (docs; exactly the two paths, `git show --stat HEAD` checked)
2. **Task 2: re-verification + SUMMARY** - this commit (docs)

Tracer gate: auto mode off, `human_verify_mode` end-of-phase, automated-only verify; all four Task 1 verify commands re-run on the committed HEAD and passed (41 / PASS, 7 / 2 / 0) before Task 2 started.

## Disposition summary (41 rows)

31 rows unchanged (13 fixed, 18 deferred). The 10 new rows:

| Id | Severity | Disposition | Source (abridged) |
|----|----------|-------------|-------------------|
| G2CR-01 | critical | fixed | 29-31 6a1487bd; h31 check.sh g2cr PASS on HEAD 9576667d: re-prepare NaN 0 of 20000; compressor with real detectors equal to fresh (out 0.125745133, GR -5.96909904 dB, diff 0); fresh-instance NaN 0 of 200 (-155.0 dB); smoother first output 1; base NaN 20000 of 20000, out 0.249998212 / GR 0 dB, fresh NaN 109 of 200 (-55.2 dB), smoother 0.253122091, window 0 exit 133; test 5e5c2018, blob control + 4 partial reverts |
| G2WR-01 | warning | deferred | Phase 33: g_gwr01 / g_gwr04 accept partial reverts; test hardening |
| G2WR-02 | warning | deferred | Phase 33: blob() check=True on 14 short shas; test tooling |
| G2WR-03 | warning | fixed | 29-31 2cfe1947; h31 check.sh g2wr03 PASS on HEAD 9576667d: block 0 for 0 and -1, latency 0, 256-sample block max abs 0; never prepared max abs 0, exit 0; 1-sample block unchanged (FFT 2, 4.08e-8); base block 1, 256-tap HRTF cut to 2 taps (max err 0.422), never-prepared exit 139; test 9576667d, blob control + 3 partial reverts |
| G2IN-01 | info | deferred | Phase 33: TapeDelay dry channels above preparedChannels; note wording |
| G2IN-02 | info | deferred | Phase 33: uninitialised sampleRate before prepare(); one TapeDelay pass with GIN-01 |
| G2IN-03 | info | deferred | Phase 33: §4.6 note vs FFT-size-only clamp |
| G2IN-04 | info | deferred | Phase 33: GWR-06 assertion matches one phrasing; corpus clean today |
| G2IN-05 | info | deferred | Phase 33: regex half done in 29-32; LEDGER_IDS from review headings remains |
| G2IN-06 | info | deferred | Phase 33: fixed row passes on any resolvable commit |

Totals: 15 fixed, 26 deferred, 0 open.

## Test-script changes

| Change | Detail |
|--------|--------|
| `LEDGER_IDS` | + `G2CR-01`, `G2WR-01..03`, `G2IN-01..06` (`"%02d" % i` form); 41 ids |
| `LEDGER_FIXED` | + `G2CR-01`, `G2WR-03`; 15 ids |
| Count checks | frontmatter and table id counts vs `len(LEDGER_IDS)`; `total` vs `str(len(LEDGER_IDS))` |
| Regexes | table `rows` regex and `INFO ledger rows` regex: `[A-Z]+` -> `[A-Z][A-Z0-9]*` (nothing else changed) |
| Case | `ledger: 31 findings dispositioned, open 0` -> `ledger: 41 findings dispositioned, open 0` |
| New controls | `a G2 row flipped to open in the table only` (reports G2WR-02 frontmatter vs table, is open, neither fixed nor deferred); `the G2CR-01 entry and row removed` (ids 40, missing G2CR-01, fixed set missing); `G2CR-01 fixed without a resolvable sha` (`G2CR-01 fixed without a commit sha ([])`) |

RED (before the ledger edit): `FAIL ledger: 41 findings dispositioned, open 0` naming the ten missing G2 ids in frontmatter and table, `total '31'`, fixed sets missing G2CR-01 / G2WR-03; two of the new controls FAIL as vacuous (no G2 rows yet); `FAILED: 3 assertion(s)`.

PASS lines: 88 before (incl. the final `PASS`), 91 after. The only vanished line is `PASS ledger: 31 findings dispositioned, open 0`; new lines are the renamed case and the three new controls. Each of the six ledger controls was confirmed (scratch probe copy printing the problem lists) to fail for its intended reason.

## Evidence table

| Check | Command | Result |
|-------|---------|--------|
| Ledger parse | Task 1 verify 1 | `41`, exit 0 |
| Ledger case + controls | `bash .claude/scripts/tests/test-phase29-corrections.sh` | last line `PASS`; 7 matching lines (case + 6 NEGCTL ledger) |
| Regex widening | Task 1 verify 3 | `2` |
| PASS-line guard | `comm -23` before/after minus the renamed line | `0` |
| (a) changed set | `h32/gapdiff3.py` | PASS: manifest-changed = the two 29-31 docs, non-manifest none |
| (b) commit scope | gapdiff3 | PASS commits=2, each one research doc, subject `docs(29-31)` |
| (c) frontmatter | gapdiff3 | PASS both docs byte-identical base 49d75a26 vs HEAD |
| (d) index | gapdiff3 | PASS `git diff --quiet` rc 0 |
| (e) home paths | gapdiff3 | PASS sum 25, ceiling 25 |
| STAT-01 ordering (f) | gapdiff3 | PASS 32 changed lines, 0 banner / As Built lines |
| FIX-02 precision (g) | gapdiff3 | PASS 5 removed lines, none with x.y.z; added versions `['8.0.15']` only |
| SC1-SC5 gates | `29-gate.py --all-plans` | `SUMMARY all-plans plans=23 fails=0` (0 FAIL lines; G4 PASS on every non-current doc); diff vs the 29-30 run is line-number shifts in the two docs only |
| STAT-03 corpus | `check-research-corpus.sh` x2 | both exit 0, `[check-research-corpus] PASS — 104 research docs, baseline 0, 104 indexed, 1 excluded.` |
| STAT-03 adjacency | corpus CHECK 3 / CHECK 11 | `104 indexed, expected 104`; README contract present, unindexed; 0 README entries in the index; 104 non-README docs on disk |
| STAT-03 empty / ordering | sha256 of `.claude/resource-index.json` before, between, after | one value `2309c96f...0ea121b`; `git status --porcelain` empty; CHECK 1 baseline 0 |
| Test | `test-phase29-corrections.sh` | exit 0, 91 PASS lines, 0 FAIL, last `PASS` |
| Lint | `research-lint.py --json` | exit 0; error 0 (warn 56, info 58) |
| FIX-02 boundary | `git diff 8f348be1 -- research \| grep -c '^-.*8\.0\.4'` | `39` |
| FIX-02 adjacency | SC2 INFO line | `INFO SC2 removed 8.0.4 lines: 39 mapped, by class {'current claim': 38, 'instruction': 1}` (count 1); G10 green in --all-plans |
| FIX-02 empty | GWR-06 cases | both PASS; `git grep '8\.0\.15 moved' -- research` 0 lines |
| FIX-02 ordering | `FIX-02 merged class table has exactly one row per FACT-HITS row` | PASS (231 FACT-HITS rows) |
| STAT-01 empty | status / banner / As Built at base and HEAD | both docs `status: current`, 0 banners, 0 As Built, at both revisions |
| G2CR-01 closure | ledger row + `gap: G2CR-01` case + 4 partial-revert controls | PASS |
| G2WR-03 closure | ledger row + `gap: G2WR-03` case + 3 partial-revert controls | PASS |
| Gap truth G2 | every 29-GAPS2-REVIEW id in the ledger, open 0 | PASS (41 / 41) |

The corpus `--self-test` was not re-run: no file it covers changed.

## Files Created/Modified

- `.planning/phases/29-correction-pass-by-cluster/29-REVIEW-DISPOSITION.md` - gap_review2 key, 10 entries and rows, total 41, footer line
- `.claude/scripts/tests/test-phase29-corrections.sh` - 41-id ledger assertion, widened id class, renamed case, 3 new negative controls

## Decisions Made

- New negative-control mutations held in named variables (`m_g2open`, `m_g2drop`, `m_g2nosha`), matching the existing `m_open` / `m_drop` / `m_strip` style; the drop control is guarded by `count("G2CR-01") == 0` like the GIN-04 one.
- The sha-strip control replaces the whole G2CR-01 Source cell via an anchored regex, so it stays valid if the cell wording changes.

## Deviations from Plan

None - plan executed exactly as written. (Commits made on `main` per the project CLAUDE.md trunk-based rule and the orchestrator's sequential instructions.)

## Issues Encountered

None.

## Observations for the user

1. The GSD ledger regenerator still drops the GWR / GIN / G2 rows on a regeneration (its id pattern is anchored to CR / BL / WR / IN); the committed test turns red if that happens.
2. `.planning/research/PITFALLS.md` line 40 still says "JUCE 8.0.15 moved `juce_AudioProcessor.h` into `juce_audio_processors_headless/`" (the move is 8.0.11; outside research/, not a gate target).
3. Carried from 29-31: the folded-in fresh-instance RMS NaN fix (109 of 200 -> 0 of 200); h29 bin-zero superseded by G2WR-03 by design; the §6.3 `jmax (1, samplesPerBlock)` line kept only for the GWR-02 predicate (Phase 33 may retarget it); the §4.6 sketch still clamps a 0 block to 1 (G2IN-03, Phase 33).
4. The phase is ready for `/gsd-verify-work 29` re-verification.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- Phase 29 complete on disk (32 of 32 SUMMARYs); ready for re-verification.
- Deferred to Phase 33: G2WR-01, G2WR-02, G2IN-01..06 (plus the earlier deferred rows).

## Self-Check: PASSED

- FOUND: .planning/phases/29-correction-pass-by-cluster/29-REVIEW-DISPOSITION.md, .claude/scripts/tests/test-phase29-corrections.sh
- FOUND commits: 1fd681bb, 6a1487bd, 5e5c2018, 2cfe1947, 9576667d (all ancestors of HEAD); `git rev-list --count 9bdf4864..HEAD` = 1 before this commit
- Artifact strings present: `gap_review2: 29-GAPS2-REVIEW.md` (1), `ledger: 41 findings dispositioned, open 0` (1)

---
*Phase: 29-correction-pass-by-cluster*
*Completed: 2026-11-19*
