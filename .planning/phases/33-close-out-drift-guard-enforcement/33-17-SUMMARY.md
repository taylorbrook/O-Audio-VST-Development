---
phase: 33-close-out-drift-guard-enforcement
plan: 17
subsystem: research-lint
tags: [research-lint, strict-mode, lint-04, d-05, pd-7, drift-guard]
status: complete

requires:
  - phase: 33-close-out-drift-guard-enforcement
    provides: "33-16: status required (class R); 33-15: lint rule fixes and SA-3 home-path-absolute rule; check-research-corpus.sh at 35 self-test cases"
provides:
  - "`research-lint.py --strict`: exits 2 (`EXIT_STRICT = 2`) when a reported finding of a `strict: true` rule is error or warn; the strict mode line plus `Strict failures:` / `Caveat-downgraded:` summary lines"
  - "a required boolean `strict:` on every rule in research-lint-rules.yaml; `strict: false` only on never-verified, juce-version-stale and age-stale; missing, non-boolean, or error+false is exit 1"
  - "`--list-rules` 6th column `strict` / `report`; `--self-test` per-rule strict assertions"
  - "fixtures/research/strict-fail.md (PD-11): exits 2 under --strict"
  - "research/README.md: Strict column, strict-mode paragraph, plain `Corrected <date>:` paragraph form (RV29.IN-06)"
  - "class S in test-phase33-close-out.sh, with controls and four mutants"
affects: [33-18, 33-25]

actuals:
  tokens: 17000
  tasks: 3
  commits: 5
plan_head_before: 2b5938feaef94d5450084dc7e53494cc23931261
plan_head_after: 2c9eb2cf9c65169207d10160c380414f31262c23

tech-stack:
  added: []
  patterns:
    - "Strict is rule data, not engine code: one shared `is_strict_failure` predicate reads the rule's flag and is used by both the report and the self-test"
    - "The harness checks the engine's `Strict failures:` count against its own count, built from the finding lines and --list-rules column 6"
    - "Temp engine copies with one literal edit (EXIT_STRICT 0, freshness counted as strict, count off by one) give each harness predicate a control that only it can catch"

key-files:
  created:
    - .claude/scripts/fixtures/research/strict-fail.md
  modified:
    - .claude/scripts/research-lint.py
    - .claude/scripts/research-lint-rules.yaml
    - research/README.md
    - .claude/scripts/tests/test-phase33-close-out.sh
    - .claude/scripts/tests/test-phase33-close-out-mutations.sh
    - .planning/phases/33-close-out-drift-guard-enforcement/33-MANIFEST.md

key-decisions:
  - "Strict mode is carried on LintContext (`strict=`) so main()'s `return lint_run(registry, active, root, args.paths, args.json_path, ctx)` line stays byte-identical; corpus self-test S26 mutates that exact line"
  - "Report-mode stdout and the --json payload are byte-identical to before (cmp on the corpus); strict mode only adds strict_failures and caveat_downgraded to the JSON summary"
  - "An unreadable doc in strict mode exits 1, because a doc that cannot be linted must not pass strict silently"
  - "RV29.WR-02 is fixed, with neither half carried: strict output keeps `Suppressed: <s>` and adds `Caveat-downgraded: <d>`"
  - "LINT-04 stays Pending: the touched-set gate and the hook land in 33-18, which also declares it"

requirements-completed: []  # LINT-04 advanced (strict mode exists, data-driven, gated by class S); touched-set CHECK 15 and hook land in 33-18, which also declares it

coverage:
  - id: D1
    description: "--strict from rule data: EXIT_STRICT = 2, required boolean strict on every rule, exactly three freshness rules non-strict, strict-fail fixture exits 2, freshness-only fixture and corpus exit 0"
    requirement: "LINT-04"
    verification:
      - kind: integration
        ref: "Task 1 verify: fixture=2 freshness=0 corpus=0 with strict mode / Strict failures / Caveat-downgraded lines; false=3 true=19 rules=22"
        status: pass
      - kind: integration
        ref: "report-mode stdout and --json on the corpus cmp-identical to the pre-change run"
        status: pass
    human_judgment: false
  - id: D2
    description: "Fail-closed config, --list-rules strict column, per-rule self-test strict assertions"
    requirement: "LINT-04"
    verification:
      - kind: unit
        ref: "Task 2 verify: every --list-rules row has strict/report as column 6; --self-test 0; a rules copy missing one strict line exits 1"
        status: pass
      - kind: unit
        ref: "self-test bites: engine copy ignoring the strict flag gives 'non-strict rule, strict failure' FAILs; stock-synthesiser set to info gives 'strict rule, no strict failure'"
        status: pass
    human_judgment: false
  - id: D3
    description: "README contract: Strict column, strict-mode paragraph, plain Corrected paragraph form; CHECK 11 green"
    requirement: "LINT-04"
    verification:
      - kind: integration
        ref: "bash .claude/scripts/check-research-corpus.sh rc 0 (CHECK 11 and CHECK 12 lines printed); class S README Strict column equals --list-rules column 6"
        status: pass
    human_judgment: false
  - id: D4
    description: "Class S, its controls and four sweep mutants; corpus self-test unchanged"
    requirement: "LINT-04"
    verification:
      - kind: integration
        ref: "test-phase33-close-out.sh → PASS (0 skipped); --controls-only → PASS (0 skipped); test-phase33-close-out-mutations.sh → PASS (44 mutants killed), git status unchanged"
        status: pass
      - kind: integration
        ref: "check-research-corpus.sh --self-test: 35 of 35 mutations caught, positive control passed, 288 s, git status unchanged"
        status: pass
    human_judgment: false

duration: 13 min
completed: 2026-11-23
---

# Phase 33 Plan 17: lint strict mode from rule data Summary

**`research-lint.py --strict` exits 2 when a strict rule has an error or warn finding. Each rule's required `strict:` flag in the YAML decides this, and only the three freshness rules are non-strict. On the corpus it exits 0 (60 freshness warns, 0 strict failures). The new strict-fail fixture exits 2.**

## Performance

- **Duration:** 13 min
- **Started:** 2026-11-23T17:10:52Z
- **Completed:** 2026-11-23T17:23:29Z
- **Tasks:** 3 of 3
- **Files modified:** 7 (1 created)

## Accomplishments

- **Task 1 (tracer), engine and rule data:**
  - Added `EXIT_STRICT = 2` and `STRICT_SEVERITIES`. `_validate_rule` requires `strict` to be a bool. An error rule with `strict: false` is rejected.
  - 22 `strict:` lines were inserted after each `severity:` line: 19 true, and false on never-verified, juce-version-stale and age-stale. The YAML field reference documents the field.
  - `--strict` replaces the mode line and adds `Strict failures:` / `Caveat-downgraded:` after `JUCE pin`. Every other line is unchanged.
  - Results: fixture 2, stale-never 0, corpus 0 (51 caveat-downgraded, 28 suppressed).
  - The docstring exit-code and output contracts now cover strict mode.
- **Tracer gate:** the verify was re-run after the commit and passed, so the plan expanded to Tasks 2 and 3.
- **Task 2:**
  - `--list-rules` gains a 6th column.
  - `--self-test` asserts strict behaviour per rule. Both directions were proven to bite on temp copies.
  - The config guard was proven on three temp copies: a missing flag, error+false, and a non-boolean value. Each exits 1 and names the rule.
  - README: the Strict column, a `--strict` usage line, and a Strict mode paragraph. That paragraph covers exit 2, which rules count, that downgraded and suppressed findings never fail, and that 33-18 gates the touched set and the hook. Also the plain `Corrected <date>:` paragraph form (RV29.IN-06).
  - Manifest: RV29.WR-02, RV29.IN-06 and LR32.P3.1 are set to `fixed`, with evidence.
- **Task 3:** class S, made of four always-run assertions, three full-mode assertions and nine controls.
  - Its `Strict failures:` check uses its own count, taken from the finding lines and column 6.
  - Four sweep mutants were added, and each is killed.

## Task Commits

1. **Task 1: strict mode from rule data** - `ed70ead3` (feat)
2. **Task 2a: list column and self-test assertions** - `fbec6a39` (feat)
3. **Task 2b: README documents strict mode** - `2ba71ca1` (docs)
4. **Task 2c: census outcomes** - `74734031` (docs)
5. **Task 3: class S** - `2c9eb2cf` (test)

## Files Created/Modified

- `.claude/scripts/research-lint.py`: `--strict`, `EXIT_STRICT`, strict validation, `is_strict_failure` / `is_downgraded`, strict summary lines, 6th list column, self-test assertions
- `.claude/scripts/research-lint-rules.yaml`: `strict:` on all 22 rules, plus a field reference entry
- `.claude/scripts/fixtures/research/strict-fail.md`: the PD-11 strict negative fixture
- `research/README.md`: Strict column, strict-mode paragraph, plain Corrected form
- `.claude/scripts/tests/test-phase33-close-out.sh`: class S and its header claims
- `.claude/scripts/tests/test-phase33-close-out-mutations.sh`: four S mutants
- `33-MANIFEST.md`: three census outcomes

## Decisions Made

These are listed in key-decisions in the frontmatter. In short:
- The strict flag is carried on LintContext, which keeps S26's mutation target byte-identical.
- Report mode and JSON are byte-stable.
- An unreadable doc in strict mode exits 1.
- WR-02 is fully fixed.
- LINT-04 stays Pending until 33-18.

## Deviations from Plan

**1. [Rule 2 - Missing critical] An unreadable doc in strict mode exits 1**
- **Found during:** Task 1
- **Issue:** the lint warns about an unreadable path and continues, so `--strict research/typo.md` would exit 0. A strict gate would then pass a doc it never linted.
- **Fix:** in strict mode with no strict failure, `unreadable > 0` gives exit 1. Report mode is unchanged. This is documented in the docstring and the README.
- **Commit:** `ed70ead3`

**2. [Rule 2 - Missing critical] Class S has a README-column check and an independent-count oracle**
- **Found during:** Task 3
- **Issue:** CHECK 11 compares only (id, severity), so the new README Strict column could drift unseen. Also, the plan's mutant "treat freshness warns as strict" needs a harness predicate that can see it.
- **Fix:** in full mode, class S asserts that the README Strict column equals `--list-rules` column 6, and that exactly the three freshness rules are `report`. Every strict run is checked against the harness's own count. A temp engine control that prints the count one too high was also added, so the `Strict failures` predicate has a control that only it catches (fourth mutant).
- **Commit:** `2c9eb2cf`

**Total deviations:** 2. Both were auto-added for correctness.
**Impact on plan:** scope unchanged. CHECK 11 and its awk parse were not modified.

## Issues Encountered

- One shell heredoc ended early, because the harness text it carried has its own `PY` terminator line. No file was changed by the failed command. The edit was redone from a scratchpad script.
- The corpus self-test (288 s) was moved to the background after 180 s. No tracked file was edited until it finished, and git status was unchanged around it.

## Known Stubs

None.

## User Setup Required

None.

## Next Phase Readiness

Ready for 33-18. It needs to:
- add CHECK 15 for the touched set, using `--strict` on the set and the strict-fail fixture planted in research/;
- add S36, which mutates `EXIT_STRICT = 2`, a line that exists once in research-lint.py;
- add S37, which plants the fixture;
- write the PostToolUse hook.

---
*Phase: 33-close-out-drift-guard-enforcement*
*Completed: 2026-11-23*

## Self-Check: PASSED
