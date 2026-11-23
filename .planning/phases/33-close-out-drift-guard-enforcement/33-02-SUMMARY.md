---
phase: 33-close-out-drift-guard-enforcement
plan: 02
subsystem: testing
tags: [research-corpus, drift-guard, census, review-disposition, memory-drift, mutation-testing]

requires:
  - phase: 33-close-out-drift-guard-enforcement
    provides: "33-01: PIN 762c74d40376, PD-1..PD-20, SA-1..SA-3, 183-row LR census, harness classes K and B, 31-mutant sweep"
provides:
  - "33-MANIFEST.md census: 95 new rows (RV27 11, RV28 6, RV29 34, RV30 15, RV31 7, RV32 13, SUM28 7, EDGE02 2); 278 rows in total"
  - "33-MANIFEST.md ## User actions UA-1..UA-6 with paste-ready text"
  - "Class B over the six REVIEW-DISPOSITION files and the fixed SUM28 / EDGE02 ids (source tokens checked at PIN)"
  - "Mutation sweep: 37 mutants killed (6 new B mutants)"
affects: [33-12b, 33-13, 33-14, 33-15, 33-17, 33-20, 33-23, 33-25]

actuals:
  tokens: 14600
  tasks: 2
  commits: 2
plan_head_before: 270387e8334634fcee80527ad04cdfed98442955
plan_head_after: 59282a3ee5ecc188b41377db99fbc0be4cb524e2

tech-stack:
  added: []
  patterns:
    - "Disposition selection: Disposition `open`, or `deferred` whose Source / Note cell BEGINS `Phase 33`; a deferral naming another phase first is not Phase 33's"
    - "Fixed-id census rows bound to their sources by a token inside a named section, read at PIN"

key-files:
  created: []
  modified:
    - .planning/phases/33-close-out-drift-guard-enforcement/33-MANIFEST.md
    - .claude/scripts/tests/test-phase33-close-out.sh
    - .claude/scripts/tests/test-phase33-close-out-mutations.sh

key-decisions:
  - "A disposition row is Phase 33's only when its Source / Note cell begins `Phase 33`: this excludes 27 WR-03 and 27 IN-01, whose cells mention Phase 33 later as a fallback"
  - "RV rows: Source is the review file holding the finding and its Fix, Target file is the file the fix edits, owner `next-milestone` for every carried row (33-01 convention)"
  - "RV30.IN-04 is carried, not owned by 33-20: its File is test-phase30-promotions.sh, not CHECK 14 as the plan listed"
  - "The fixed memory / drift id list has 9 ids (6 memory SUM28 + SUM28.03#4 claude-md + 2 EDGE02), not 8 as the plan text said"
  - "11 RV29 doc-snippet rows are `fix` owned by 33-13; GWR-03, GWR-07, GIN-04, IN-11 are carried as design decisions"

requirements-completed: []  # LINT-04 and EDGE-02 are advanced (census and gate), not met: 33-17 (strict lint) and 33-23 (memory corrections) complete them

coverage:
  - id: D1
    description: "Census rows for every Phase 33 row of the 27-32 review dispositions, classified by D-15 / PD-17, SA-1 tagged"
    requirement: "LINT-04"
    verification:
      - kind: unit
        ref: "bash .claude/scripts/tests/test-phase33-close-out.sh (B: 86 RV ids expected = census; ends PASS (0 skipped))"
        status: pass
      - kind: other
        ref: "plan Task 2 SA-1 python check (no untagged SA-1 row; RV29.IN-01 names SA-2 and SA-3)"
        status: pass
    human_judgment: true
    rationale: "fix / carried classification against PD-17 is a judgment call the user may veto row by row (SA-1)"
  - id: D2
    description: "SUM28 and EDGE02 memory / drift rows owned by 33-23, SUM28.03#4 as a user row"
    requirement: "EDGE-02"
    verification:
      - kind: unit
        ref: "test-phase33-close-out.sh B: the 9 memory / drift ids have their source token at PIN"
        status: pass
    human_judgment: false
  - id: D3
    description: "## User actions UA-1..UA-6 with exact paste-ready text; CLAUDE.md and .gitignore unmodified"
    verification:
      - kind: other
        ref: "git diff --quiet -- CLAUDE.md .gitignore"
        status: pass
    human_judgment: true
    rationale: "the user applies (or declines) each action; the wording of the replacement text is theirs to accept"
  - id: D4
    description: "Class B extended to dispositions and fixed ids, with controls and 6 new mutants"
    verification:
      - kind: unit
        ref: "bash .claude/scripts/tests/test-phase33-close-out-mutations.sh -> PASS (37 mutants killed), git status unchanged"
        status: pass
      - kind: other
        ref: "guard mutation: RV30.WR-03 deleted from the census -> FAIL B id expected but absent RV30.WR-03"
        status: pass
    human_judgment: false

duration: 12min
completed: 2026-11-23
status: complete
---

# Phase 33 Plan 02: Review, Memory and Drift Backlog Census Summary

**The census now holds every review row that Phases 27-32 left for Phase 33: 86 RV rows, plus 7 SUM28 and 2 EDGE02 memory/drift rows. Each row names an owner plan or a `carried` reason. `## User actions` gives paste-ready text for the 6 user-owned drifts. Class B checks the census against all six disposition files and the memory sources at the PIN.**

## Performance

- **Duration:** about 12 min of execution after context loading (start stamp 2026-11-23T01:22:03Z)
- **Completed:** 2026-11-23T01:35Z
- **Tasks:** 2 (Task 1 tracer, verified end to end before Task 2)
- **Files modified:** 3

## Accomplishments

- **Census (95 rows):** 47 `pending`, 46 `carried`, 2 `user`.
  - Owners: 33-13 (16 rows), 33-15 (11), 33-23 (8), 33-20 (7), 33-14 (2), 33-17 (2), 33-12b (1). The 46 carried rows go to next-milestone.
  - D-15 rows: RV27.IN-02 and WR-07 go to 33-14. RV27.WR-08 and WR-01 go to 33-15. RV28.IN-01 and IN-02 go to 33-13. RV28.IN-06 and IN-07 go to 33-20. RV28.IN-04 and IN-05 are carried, because test-hub-structure.sh is not rerun.
  - SA-1 rows: RV27 WR-04, IN-03, IN-04 and IN-05, and every RV29-RV32 row. Each Detail starts `SA-1; `. RV29.IN-01's Detail is exactly `SA-1; SA-2 content half (33-12b), SA-3 rule half (33-15)`.
  - Memory rows (D-16): SUM28.01#1, 02#agpl, 03#1, 03#2, 03#3 and 03#5. Each cites its slug only. SUM28.03#5 is recorded as an omission (RESEARCH A4). SUM28.03#4 is a claude-md row with Outcome `user`.
- **User actions:**
  - UA-1: delete the `/add-licensing` line. The skill was retired in 83f74130. An optional replacement line is given.
  - UA-2: AU triple comment rewritten as OuAu (release) vs OuDv (dev).
  - UA-3: the build script clears one cache folder, CLAUDE.md clears two (informational).
  - UA-4: the exact .gitignore line for the paper.
  - UA-5: question on adding `juce_version` to the accessibility doc.
  - UA-6: `git.allow_default_branch_commits` in `.planning/config.json`.
- **Class B:**
  - Parses the six disposition tables at the PIN. Both header forms work (`| Source |` and the 30 file's `| Note |`). Escaped `\|` cells are handled.
  - Checks a fixed list of 9 memory/drift ids. Each id must find its source token inside its named section.
  - Every id in the LR, RV, SUM28 and EDGE02 families must be expected.
  - 13 new controls. One example: an open RV30 row missing from the census is flagged.

## Task Commits

1. **Task 1: Phase 27 review rows into the census; class B covers dispositions (tracer)** - `6e516c37` (docs)
2. **Task 2: Census rows for 28-32 reviews, memory and drift; user actions; class B complete; sweep** - `59282a3e` (docs)

## Files Created/Modified

- `.planning/phases/33-close-out-drift-guard-enforcement/33-MANIFEST.md`: 95 census rows, conventions for RV / SUM28 / EDGE02 rows, `## User actions`.
- `.claude/scripts/tests/test-phase33-close-out.sh`: `disposition_ids`, `FIXED_SOURCES`, `with_fixed`, `fixed_source_problems`, the FAMILIES id check, and controls.
- `.claude/scripts/tests/test-phase33-close-out-mutations.sh`: 6 new B mutants. The unexpected-id mutant was repointed to FAMILIES.

## Decisions Made

See key-decisions in the frontmatter. In short:
- Selection is anchored at the start of the cell.
- Carried rows go to next-milestone, each with a reason.
- RV29's 11 doc-snippet rows are `fix` (33-13). Each has a concrete stated fix in a research doc. The 15-line-per-file cap is shared, so Evidence says so where several rows edit one doc.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] The plan's literal selection rule ("a Note naming Phase 33") would select 27 WR-03 and IN-01**
- **Found during:** Task 1
- **Issue:** Both cells mention Phase 33 as a fallback, but the plan says they defer elsewhere.
- **Fix:** A row is selected only when its cell begins with `Phase 33`. A control shows that both shapes are not selected.
- **Committed in:** 6e516c37

**2. [Rule 1 - Bug] The plan lists RV30.IN-04 as a CHECK 14 row**
- **Found during:** Task 2
- **Issue:** Its File line is `test-phase30-promotions.sh:255,277` (a dead `check_resolve` parameter).
- **Fix:** Carried, with that reason in Evidence. 33-20 owns WR-02 and IN-01..IN-03 only.
- **Committed in:** 59282a3e

**3. [Rule 1 - Bug] The plan says "eight SUM28 / EDGE02 ids", but it names nine**
- **Fix:** All nine are in FIXED_SOURCES, SUM28.03#4 included, so the user row is also gated.
- **Committed in:** 59282a3e

**4. [Rule 3 - Blocking] Class B's 33-01 control "a non-LR row is not an id-set problem" used RV29.IN-01**
- **Issue:** RV is now an id family, so that control no longer holds.
- **Fix:** It now uses an id outside every family (`XX33.a`), and new controls cover RV ids.
- **Committed in:** 6e516c37

**5. [Rule 1 - Correctness] Requirements not marked complete**
- **Issue:** LINT-04 and EDGE-02 are advanced here, but they are met only when 33-17 lands strict lint and 33-23 applies the memory corrections.
- **Fix:** `requirements-completed: []`, and both stay Pending.

**Total deviations:** 5 (4 auto-fixed, 1 bookkeeping). **Impact:** each keeps the census true to its sources; there is no scope change.

## Issues Encountered

- **Between the two commits, the sweep was red on one mutant.** Task 1 changed the unexpected-id line, and the plan scopes the sweep file to Task 2. The sweep was not run at 6e516c37; at 59282a3e it passes with 37 killed.
- **29 GWR-04 and GWR-05 forward an unnamed class residual to Phase 33.** Both rows are `fixed`. The residual is resize-in-prepare in the delay guide's CircularDelayBuffer and reverse-delay buffers, and in the dynamics RMSDetector. The selection rule does not take `fixed` rows, so the residual has no census row. It is recorded in the manifest convention bullet. Decide whether a later plan, or `/improve` at the next milestone, takes it.
- **RV29.WR-02's durable fix also asks for a suppression count, which PD-7's strict output does not print.** The row tells 33-17 to record that half as carried unless strict mode prints a suppressed count.

## User Setup Required

None. The six items under `## User actions` in 33-MANIFEST.md are optional edits to user-owned files. The SA-1 rows can be vetoed row by row before their owner plans run.

## Next Phase Readiness

- Owner plans 33-12b, 33-13, 33-14, 33-15, 33-17, 33-20 and 33-23 have their rows. Each must end every row it owns `fixed` or `carried`.
- `--final` fails today with 175 pending rows: 128 LR and 47 new.

## Self-Check: PASSED

- FOUND: .planning/phases/33-close-out-drift-guard-enforcement/33-MANIFEST.md
- FOUND: .claude/scripts/tests/test-phase33-close-out.sh
- FOUND: .claude/scripts/tests/test-phase33-close-out-mutations.sh
- FOUND: 6e516c37, 59282a3e (ancestors of HEAD)
- Gate `PASS (0 skipped)`; sweep `PASS (37 mutants killed)` with git status unchanged; SA-1 check passes; CLAUDE.md and .gitignore untouched; `check-research-corpus.sh` exits 0

---
*Phase: 33-close-out-drift-guard-enforcement*
*Completed: 2026-11-23*
