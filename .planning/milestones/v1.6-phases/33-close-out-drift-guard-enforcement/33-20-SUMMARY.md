---
phase: 33-close-out-drift-guard-enforcement
plan: 20
subsystem: research-coverage
tags: [coverage-audit, corpus-gate, check-16, lint-05, stat-04, d-13, pd-8, pd-9, pd-17, pd-18, sa-1, drift-guard]
status: complete

requires:
  - phase: 33-close-out-drift-guard-enforcement
    provides: "33-19: generate-coverage-audit.py --check (exit 0/1/2), regenerated research/coverage-audit.md, class C"
provides:
  - "check-research-corpus.sh `CHECK 16 (coverage audit)`: generate-coverage-audit.py --root REPO --check; exit 1 (drift / unmapped) and exit 2 (config) fail; summary `CHECK 16: coverage audit current; plugins N/N mapped.` parsed from the generator's stamp"
  - "self-test S38 (plugin-matrix fence header edited) and S39 (O-Zzz registry row) caught by CHECK 16; S40 / S41 (CHECK 13 wrong-hub and fenced anchor); S7 plants its own stimulus doc; 41 of 41 caught"
  - "CHECK 13 fence scan starts after the frontmatter; CHECK 14 reads frontmatter with yaml.safe_load, has a sha-control fixture (promoted-sha-absent.md) and prints its affirmative line only on success"
  - "research/README.md: one sentence linking the generated coverage audit (no README doc table)"
  - "test-phase33-close-out.sh class C CHECK 16 part (full mode runs the corpus gate) and two sweep mutants (58 killed)"
affects: [33-21, 33-25]

actuals:
  tokens: 15561
  tasks: 3
  commits: 7
plan_head_before: 125c14771da358469594f8cf1d2aa7dea749cefb
plan_head_after: 5a91af85dded9df8e72ff8b37c58da2da83efdbd

tech-stack:
  added: []
  patterns:
    - "Branch-isolating self-test cases: each new S-case was checked ad hoc against a copy of the check with that one branch removed (S40 without `rel != hub`, S41 without fence skipping, CHECK 14 with `HEAD:` + path) and turns green there, so the case is the branch's own control"
    - "A self-test case that needs corpus data plants it: S7 writes a valid status-current doc without plugins into the copy before mutating"

key-files:
  created:
    - .claude/scripts/fixtures/research/promoted-sha-absent.md
  modified:
    - .claude/scripts/check-research-corpus.sh
    - research/README.md
    - .claude/scripts/tests/test-phase33-close-out.sh
    - .claude/scripts/tests/test-phase33-close-out-mutations.sh
    - .planning/phases/33-close-out-drift-guard-enforcement/33-MANIFEST.md

key-decisions:
  - "CHECK 16 also fails when --check exits 0 without a parseable `plugins N/N mapped` stamp, so the summary line can never be printed from nothing"
  - "S39 uses the unique registry header separator line as MUT_OLD (the O-Zzz row is inserted after it) rather than separator plus the first row, so the case does not depend on which plugin is listed first"
  - "RV30.WR-02 is fixed with the review's third fixture (promoted-sha-absent.md) rather than a self-test case; the optional 12-hex minimum (RV30.IN-03) is not applied: fixtures outside research/ use 8 hex and it is a design choice, not the stated fix"
  - "RV28.IN-06 cases are S40 / S41 (numbered after S39 per the census); both pass against the gate with the branch they guard removed"
  - "LINT-05 and STAT-04 stay Pending: 33-21 and 33-25 also declare them"

requirements-completed: []

coverage:
  - id: D1
    description: "CHECK 16 runs generate-coverage-audit.py --check inside the corpus gate and is green on the tree"
    requirement: "LINT-05"
    verification:
      - kind: integration
        ref: "check-research-corpus.sh rc 0 with 'CHECK 16: coverage audit current; plugins 50/50 mapped.' (re-run after commit as the tracer gate)"
        status: pass
    human_judgment: false
  - id: D2
    description: "CHECK 16 proven able to fail (S38 fenced drift, S39 new plugin); S7 independent of corpus data; CHECK 13 / 14 review nits closed"
    requirement: "STAT-04"
    verification:
      - kind: integration
        ref: "check-research-corpus.sh --self-test: 41 of 41 caught, S0 pass, 399 s, git status unchanged"
        status: pass
      - kind: integration
        ref: "ad hoc: S40 / S41 green against the CHECK 13 code without the wrong-hub / fence-skip branch; CHECK 14 red with resolve() using HEAD:path"
        status: pass
    human_judgment: false
  - id: D3
    description: "README points to the generated audit; README-row, coverage-audit and review census rows closed; class C asserts the CHECK 16 line"
    requirement: "LINT-05"
    verification:
      - kind: integration
        ref: "grep -c '](coverage-audit.md)' research/README.md = 1; no 33-20 census row pending; test-phase33-close-out.sh PASS (0 skipped); mutations PASS (58 mutants killed)"
        status: pass
    human_judgment: false

duration: 16 min
completed: 2026-11-23
---

# Phase 33 Plan 20: coverage audit inside the corpus gate Summary

**CHECK 16 runs `generate-coverage-audit.py --check` inside check-research-corpus.sh. It is green on the tree (`plugins 50/50 mapped`). Self-test cases S38 (a fenced edit) and S39 (a new `O-Zzz` registry row) prove it can fail, and the self-test now catches 41 of 41. The README links the audit, and all 15 census rows owned by 33-20 are closed.**

## Performance

- **Duration:** about 16 min
- **Started:** 2026-11-23T18:05:13Z
- **Completed:** 2026-11-23T18:21Z
- **Tasks:** 3 of 3
- **Files modified:** 6 (1 created)

## Accomplishments

- **Task 1 (tracer):**
  - Added CHECK 16 after CHECK 15. It treats exit 1 as drift or an unmapped plugin, exit 2 as a config error, and exit 0 without a stamp as a failure.
  - On failure it lists the unmapped plugins first, then up to 60 lines of the diff.
  - build_tree now copies the generator and PLUGINS.md, and the preflight requires both.
  - The header claims and the usage line now say CHECKs 1-16.
  - **Tracer gate:** the verify was re-run after the commit and passed, so the plan expanded.
- **Task 2:**
  - Added S38 and S39 (CHECK 16) and S40 and S41 (CHECK 13 wrong hub and fenced anchor).
  - S7 now plants `research/selftest-no-plugins.md` in its copy.
  - CHECK 13 starts its fence scan after the frontmatter, using the lint's own regex and body start.
  - CHECK 14 now:
    - reads the frontmatter with `yaml.safe_load`;
    - asserts the new sha-control fixture;
    - notes the history-rewrite dependency;
    - prints its affirmative line only on success.
  - Self-test: 41 of 41 caught, in 399 s, with git status unchanged.
- **Task 3:**
  - Added one README sentence that links the coverage audit once.
  - Census: LR32.P1.3-8, LR32.P3.3 and LR32.P2.1 are `applied`.
  - Class C full mode now runs the corpus gate and checks the CHECK 16 line at 50/50. It has three synthetic controls, and the sweep has two new mutants.

## Task Commits

1. **Task 1: CHECK 16** - `96ef258e` (feat)
2. **Task 2: S38, S39, S7, S40, S41, CHECK 13/14 nits + fixture** - `2cfcfa18` (test); census outcomes `847292a4` (docs)
3. **Task 3: README sentence** - `cff9c842` (docs); class C + sweep `b69024b6` (test); census `efed650d` (docs), then a follow-up fix `5a91af85` (fix)

## Files Created/Modified

- `.claude/scripts/check-research-corpus.sh`: CHECK 16, S38-S41, S7 stimulus, CHECK 13 frontmatter skip, CHECK 14 yaml / sha control / summary, header
- `.claude/scripts/fixtures/research/promoted-sha-absent.md`: CHECK 14 sha control (new)
- `research/README.md`: pointer sentence
- `.claude/scripts/tests/test-phase33-close-out.sh`: class C CHECK 16 part; class S block end marker
- `.claude/scripts/tests/test-phase33-close-out-mutations.sh`: two class C mutants
- `33-MANIFEST.md`: 15 census rows closed

## Census outcomes (33-20 rows)

| Row | Outcome |
|-----|---------|
| RV28.IN-06, RV28.IN-07, RV29.IN-05, RV30.WR-02, RV30.IN-01, RV30.IN-02, RV30.IN-03 | fixed (2cfcfa18) |
| LR32.P1.3-8 | applied (doc-plugins rows + README sentence cff9c842) |
| LR32.P3.3 | applied (no README doc table) |
| LR32.P2.1 | applied (by 33-19 regeneration; accessibility domain-status row) |

## Decisions Made

See key-decisions in the frontmatter.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Class S block extraction ended at `# Final report`**
- **Found during:** Task 1 (read ahead for Task 3)
- **Issue:** The harness extracts the CHECK 15 block from `# CHECK 15 (strict lint)` up to `# Final report`. With CHECK 16 inserted between those markers, the extracted block also contained CHECK 16. Under class S's stub environment that part fails.
- **Fix:** `S15_END = "# CHECK 16 (coverage audit)\n"`. I landed this in the Task 3 harness commit as the plan orders. As a result, the harness was red between `96ef258e` and `b69024b6`.
- **Commit:** `b69024b6`

**2. [Rule 2 - Missing critical] A fixture file outside files_modified**
- **Issue:** The stated fix for RV30.WR-02 is a third fixture, and the census Evidence says "check-research-corpus.sh and a fixture". The preflight requires that fixture.
- **Fix:** I added `.claude/scripts/fixtures/research/promoted-sha-absent.md` and committed it with the script in one commit, so no commit ever fails its preflight.
- **Commit:** `2cfcfa18`

**3. [Rule 1 - Bug] Census Evidence cells quoted table rows containing `|`**
- **Found during:** Task 3 final harness run
- **Issue:** `efed650d` quoted audit table rows in seven Evidence cells. The pipes inside those quotes split each row, so class B reported "malformed census row" and "id expected but absent".
- **Fix:** I reworded the cells without pipes in a new follow-up commit, not an amend. After that, the harness printed PASS (0 skipped).
- **Commit:** `5a91af85`

**4. [Minor] S39 MUT_OLD**
- The plan says to use the separator line plus the first row. I used the separator line alone, which is unique in PLUGINS.md, so the case does not depend on which plugin is first.

**5. [CLAUDE.md] Commits on `main`**
- The project CLAUDE.md requires trunk-based work on `main`, and the orchestrator required `main`. Every commit was path-scoped, with the branch and status re-checked before it.

**Total deviations:** 3 auto-fixed (1 blocking, 1 missing critical, 1 bug), 1 minor, 1 CLAUDE.md precedence. **Impact:** scope unchanged.

## Issues Encountered

- The foreground self-test was moved to the background after 180 s. I waited for it without editing any tracked file, and git status was unchanged across the run.

## Known Stubs

None.

## Next Phase Readiness

- LINT-05 and STAT-04 stay Pending because 33-21 and 33-25 also declare them.
- 33-21 owns the resource-index commit.
- The corpus gate now covers coverage drift, so a new plugin with no doc turns it red.

## Self-Check: PASSED

- FOUND: .claude/scripts/fixtures/research/promoted-sha-absent.md, .claude/scripts/check-research-corpus.sh, research/README.md
- FOUND: 96ef258e, 2cfcfa18, 847292a4, cff9c842, b69024b6, efed650d, 5a91af85 (ancestors of HEAD)
