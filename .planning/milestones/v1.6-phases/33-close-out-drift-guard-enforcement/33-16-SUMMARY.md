---
phase: 33-close-out-drift-guard-enforcement
plan: 16
subsystem: research-lint
tags: [research-frontmatter, schema, lint-04, d-09, status-required, drift-guard]
status: complete

requires:
  - phase: 33-close-out-drift-guard-enforcement
    provides: "33-15: check-research-corpus.sh at 34 self-test cases (S31/S32 tightened), test-phase33-close-out.sh classes K and B"
provides:
  - "`status` is in `$defs.DocumentEntry.required` of .claude/resource-index.schema.json; its description says required, not 'absent means current' (D-09)"
  - "CHECK 2: a status-less copy of valid-reference.md exits 2 with exactly one FRONTMATTER ERROR line naming status; S35 (status dropped from required) is caught"
  - "Class R in test-phase33-close-out.sh, with controls and three mutants in the sweep"
  - "research/README.md contract rows say status is required"
affects: [33-17, 33-18, 33-25]

actuals:
  tokens: 5150
  tasks: 2
  commits: 3
plan_head_before: ed6bbd294f0e9c40ae3ae98c451727372c71ebc1
plan_head_after: 86f4c31ff7d561c9fdcd13f6344b79c54a3b5084

tech-stack:
  added: []
  patterns:
    - "A required-field change lands in one commit with every fixture and probe that would break, so no gate is red between commits"
    - "A count assertion needs its own control: the 'schema without status' control is caught by the exit code alone, so a second-defect control (two errors) is what kills the 'any error count' mutant"

key-files:
  created: []
  modified:
    - .claude/resource-index.schema.json
    - .claude/hooks/validators/validate-research-frontmatter.py
    - .claude/scripts/fixtures/research/invalid-multi.md
    - .claude/scripts/check-research-corpus.sh
    - research/README.md
    - .claude/scripts/tests/test-phase33-close-out.sh
    - .claude/scripts/tests/test-phase33-close-out-mutations.sh

key-decisions:
  - "Schema `version` const and index headers left alone (RESEARCH A1); the index did not change, since all 130 docs already carried status"
  - "README closing line reads 'Phase 33 made `status` required (33-16) and makes the lint strict for touched docs': strict lands in 33-17, so only the status half is past tense"
  - "README lint-rule row for banner-mismatch (line 248) still mentions an absent status: it describes the lint's robustness branch, which the plan keeps"
  - "LINT-04 stays Pending: its strict-lint half lands in 33-17 / 33-18"

requirements-completed: []  # LINT-04 advanced (status required); strict lint lands in 33-17 / 33-18, which also declare it

coverage:
  - id: D1
    description: "status required in the schema; validator docstring, invalid-multi.md, CR-04 probe and README updated in one commit; 0 docs or index entries lack status"
    requirement: "LINT-04"
    verification:
      - kind: unit
        ref: "Task 1 verify: schema required list holds status, description has no 'absent means current'; status-less copy of valid-reference.md exits 2 with 1 FRONTMATTER ERROR ('status: missing required field')"
        status: pass
      - kind: integration
        ref: "find research -name '*.md' ! -name README.md -exec grep -L '^status:' → []; index entries without status → []; bash .claude/scripts/check-research-corpus.sh rc 0"
        status: pass
    human_judgment: false
  - id: D2
    description: "CHECK 2 status-less assertion and self-test S35"
    requirement: "LINT-04"
    verification:
      - kind: integration
        ref: "bash .claude/scripts/check-research-corpus.sh --self-test: 35 of 35 mutations caught (S35 CHECK 2 caught), positive control passed, git status unchanged"
        status: pass
    human_judgment: false
  - id: D3
    description: "Class R in the phase harness, its controls and mutants; past harnesses kept green"
    requirement: "LINT-04"
    verification:
      - kind: integration
        ref: "bash .claude/scripts/tests/test-phase33-close-out.sh → PASS (0 skipped); --controls-only → PASS (0 skipped); test-phase33-close-out-mutations.sh → PASS (40 mutants killed)"
        status: pass
      - kind: integration
        ref: "test-phase30-promotions.sh → PASS, test-phase31-gap-docs.sh → PASS (0 skipped) (default mode; neither takes --controls-only); test-phase32-infra-docs.sh --controls-only → PASS (0 skipped); test-research-lint-fixture-commit.sh → PASS"
        status: pass
    human_judgment: false

duration: 7 min
completed: 2026-11-23
---

# Phase 33 Plan 16: status is a required frontmatter field Summary

**`status` is now in the schema's required list. A doc without it fails validation with one named error. CHECK 2, self-test S35 and the new class R each prove this, and all 130 corpus docs already carried the field.**

## Performance

- **Duration:** 7 min
- **Started:** 2026-11-23T17:02:03Z
- **Completed:** 2026-11-23T17:09:18Z
- **Tasks:** 2 of 2
- **Files modified:** 7

## Accomplishments

- **Task 1 (tracer):** one commit with five files.
  - Schema: `"status"` appended to `$defs.DocumentEntry.required`. The description now reads "Content status; required (discovery excludes needs-fix and superseded)". `version` is unchanged.
  - Validator: the docstring says the schema requires `status`. There is no code change, because the validator holds no field list.
  - `invalid-multi.md`: `status: current` inserted after `type: reference`. It still has exactly its three defects.
  - CR-04 `no-stages.md` printf: now includes `status: current`.
  - README: the field-table row now reads `yes`. The Status values sentence says `status` is required. The banner and Staleness lines no longer say "absent reads as current", and the closing Phase 33 line is updated.
  - Sweep: 0 research docs and 0 index entries lack status. The corpus check passed with rc 0, and the tracer verify was re-run and passed.
- **Task 2:**
  - CHECK 2 now builds a status-less copy of `valid-reference.md` under `$WORK`. The copy must exit 2 with exactly one `FRONTMATTER ERROR` line naming `status: missing required field`.
  - S35 drops `status` from the copy's schema required list, and CHECK 2 catches it. The self-test caught 35 of 35, and git status was unchanged.
  - Class R in `test-phase33-close-out.sh`:
    - The status-less assertion always runs.
    - Full mode also checks that every non-README doc has `status` in its frontmatter.
    - Controls: a temp validator root whose schema drops `status` (flagged), and the same root with the real schema (passes). A second defect gives two errors (flagged). The sweep is run on temp trees with README exempt (passes), and on a doc with status only in its body (flagged).
  - Three mutants were added to the sweep: any error count, any exit code, and the README exemption widened. All 40 mutants were killed.

## Task Commits

1. **Task 1: atomic status-required change** - `f8fdcb91` (feat)
2. **Task 2a: CHECK 2 assertion and S35** - `18f49b31` (test)
3. **Task 2b: class R, harness and sweep** - `86f4c31f` (test)

No past harness needed a change. Every synthetic doc in test-phase30/31/32 already carries `status: current`.

## Files Created/Modified

- `.claude/resource-index.schema.json` - status required
- `.claude/hooks/validators/validate-research-frontmatter.py` - docstring
- `.claude/scripts/fixtures/research/invalid-multi.md` - `status: current`
- `.claude/scripts/check-research-corpus.sh` - CR-04 printf, CHECK 2 assertion, S35, header (CHECK 2 claim, S1-S35)
- `research/README.md` - status-required contract wording
- `.claude/scripts/tests/test-phase33-close-out.sh` - class R and header claim
- `.claude/scripts/tests/test-phase33-close-out-mutations.sh` - three R mutants

## Decisions Made

See key-decisions in the frontmatter. In short:

- The schema version is unchanged.
- The README closing line is past tense only for the status half. Strict lint is 33-17.
- The banner-mismatch rule row is unchanged, because it describes the lint's robustness branch.
- LINT-04 stays Pending.

## Deviations from Plan

**1. [Rule 3 - Blocking] The past-harness verify passes `--controls-only` to two harnesses that do not accept it**
- **Found during:** Task 2 verify
- **Issue:** `test-phase30-promotions.sh` and `test-phase31-gap-docs.sh` exit 2 ("unknown argument: --controls-only"). Only test-phase32 has the flag. The plan's verify loop would print `red:` whatever this plan changed.
- **Fix:** ran both in their default (full) mode, which is a stronger check: phase30 gave PASS, and phase31 gave PASS (0 skipped). test-phase32 `--controls-only` gave PASS (0 skipped), and test-research-lint-fixture-commit.sh gave PASS. Neither harness was given a new flag, because they are Phase 30/31 harnesses and the census marks them carried.
- **Files modified:** none

**2. [Rule 2 - Missing critical] Added a second-defect control and two extra mutants to class R**
- **Found during:** Task 2
- **Issue:** the plan's single control (a schema without status) is flagged by the exit code alone, so the planned mutant ("accept any error count") would survive it.
- **Fix:** added a control in which the status-less copy also has a bad domain. It expects 2 errors to be flagged. Also added the mutants "any exit code" and "README exemption widened", each killed by an existing control.
- **Committed in:** `86f4c31f`

**Total deviations:** 2 (1 blocking verify-command defect, 1 missing control)
**Impact on plan:** none on scope. Both make the gate's claims honest.

## Issues Encountered

The corpus self-test (287 s) was moved to the background by the harness after 180 s. No tracked file was edited until it finished, so the git-status comparison around it stayed valid.

## User Setup Required

None.

## Next Phase Readiness

Ready for 33-17 (strict lint). LINT-04's status half is gated; its strict half remains.

---
*Phase: 33-close-out-drift-guard-enforcement*
*Completed: 2026-11-23*

## Self-Check: PASSED
