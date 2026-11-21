---
phase: 31-dsp-technique-gap-docs
plan: 18
subsystem: research-corpus-gate
tags: [gate, negative-controls, mutation-testing, git-isolation, gap-closure, review-fixes]

requires:
  - phase: 31-dsp-technique-gap-docs
    provides: "31-17 doc corrections (no body URL outside Sources in the eleven docs); 31-REVIEW.md CR-01, WR-01, WR-05, WR-06, IN-04, IN-06"
provides:
  - "Gate read-only under inherited GIT_DIR / GIT_INDEX_FILE / GIT_WORK_TREE: clean_git_env() on every git call, decoy isolation case + three detector controls"
  - "Targeted negctl(name, base, mut, expect) with doc-line normalisation; 84 PASS NEGCTL lines, one per predicate"
  - "A5 body-URL-vs-Sources check (WR-05 gate side); A7 git log exit + phase-commit presence (WR-06)"
  - "Tracked mutation sweep test-phase31-gap-docs-mutations.sh: PASS (79 mutants killed)"
  - "31-REVIEW-DISPOSITION.md: 11 findings fixed, IN-04 and IN-05 open"
affects: [phase-33]

actuals:
  tokens: 12700
  tasks: 3
  commits: 6
plan_head_before: 9904a57c37d9bb83d9f4ae88dc4118a344d732d6
plan_head_after: 4351c8218f1002380ffb10a32ca2e2cae557702c

tech-stack:
  added: []
  patterns:
    - "GIT_*-stripped child environment for every git subprocess, asserted in-script against a decoy repo"
    - "negative control = new problem (line numbers normalised) containing a targeted expect substring"
    - "line-level mutation sweep over p.append predicates plus literal condition-level mutants, run under mkdtemp"

key-files:
  created:
    - .claude/scripts/tests/test-phase31-gap-docs-mutations.sh
  modified:
    - .claude/scripts/tests/test-phase31-gap-docs.sh
    - .planning/phases/31-dsp-technique-gap-docs/31-REVIEW-DISPOSITION.md

key-decisions:
  - "shrink_sections returns the text unchanged when the kept sections alone reach 150 lines, so run_neg falls back to the synthetic doc (the voice-allocation doc's kept sections exceed 150 lines in --doc mode)"
  - "The sweep does not compare git status itself (concurrent sessions in the shared checkout would make it flaky); the plan's verify commands compare it around each run"

requirements-completed: [DSP-01, DSP-02, DSP-03, DSP-04, DSP-05, DSP-06, DSP-07, DSP-08, DSP-09]

duration: 11min
completed: 2026-11-21
status: complete
---

# Phase 31 Plan 18: Gate hardening and mutation sweep Summary

**The Phase 31 gate now strips every GIT_* variable from its git calls and proves that against a decoy repo. Every control is targeted by an expected substring, and a tracked mutation sweep kills all 79 predicate mutants. A5 now rejects body URLs that are missing from Sources, and A7 now fails on a failing or empty `git log`.**

## Performance

- **Started:** 2026-11-21T17:09:33Z
- **Completed:** 2026-11-21T17:20:27Z
- **Tasks:** 3 (1 tracer, 2 auto)
- **Files:** 1 created, 2 modified

## Task Commits

1. **Task 1 (tracer): CR-01 GIT_* strip and decoy isolation:** `ccb28622` (test). Tracer gate: both `<verify>` commands re-run end to end and passed before expansion.
2. **Task 2: targeted negctl, body-URL and git-log checks:** `cc7f10d3` (test)
3. **Task 3: remaining controls, sweep, dispositions:** `ccaf06ef` (test, gate), `7a3cc1b2` (test, sweep), `e7928a42` (docs, dispositions)

Each commit is path-scoped. `git show --name-only --no-renames` lists exactly one file per commit.

`commits: 6` is measured as `git rev-list --count 9904a57c..HEAD`. One of the six, `4351c821 docs(O-simpleDrumMachine): stage 3.2 research`, belongs to a concurrent session in the shared checkout. Five commits belong to this plan.

## Evidence

**Task 1 decoy runs** (external GIT_INDEX_FILE at a scratch index copy, then GIT_DIR at a scratch repo):
```
rc=0/0 objects=0
PASS (0 skipped)
PASS (0 skipped)
env-isolation-ok
```
The scratch index sha256 was unchanged. The output contains `PASS A7 temp repo isolated from inherited GIT_DIR, GIT_INDEX_FILE and GIT_WORK_TREE (CR-01)` and the three `PASS NEGCTL CR-01 detector` lines.

For contrast, the HEAD-before-plan extraction run under a scratch `GIT_INDEX_FILE` exits 1 and changes the hash. It fails with `FAIL NEGCTL A7 real extraction on a temp-repo rename  temp repo setup failed: error: invalid object ...`, the CR-01 reproduction.

**Task 2 RED, seen before the A5 predicate existed:**
```
FAIL NEGCTL A5 body URL absent from Sources  expected a new problem containing 'body URL not in Sources: https://example.org/not-in-sources'; new problems: []
```
It went GREEN after the predicate and the synthetic Alternatives URL fix (`https://example.org/primary`).

**Final gate:** `PASS (0 skipped)`, 84 `PASS NEGCTL` lines, `git status --short` identical before and after. The output includes `PASS A5 externals research/analog-eq-modelling.md` and `PASS A7 git log and phase-commit presence`. All eleven `--doc` runs end `PASS (1 skipped)`.

**Sweep:**
```
INFO 55 p.append mutants, 24 fixed mutants
PASS (79 mutants killed)
```
There were no `FAIL MUT` lines, and `git status --short` was identical before and after. A runtime is about 75 s with 8 workers. A survivor check confirms the sweep is not vacuous: with the A5 body-URL control removed and its predicate neutralised, the gate still ends `PASS (0 skipped)` (rc 0), which the sweep reports as `survived`.

**Closing gates:** the sentinels `sweep-ok`, `closing-ok`, `env-isolation-ok` (re-run), `targeted-ok`, `shape-ok` and `env-code-ok` all passed. `check-research-corpus.sh` exited 0. research-lint reported error 0 / warn 0 on all eleven docs. The disposition frontmatter shows open `['IN-04', 'IN-05']` and `open: 2`.

## Still open

- **IN-04 (partial):** 31-18 normalised doc line numbers in `negctl` (third bullet). Two items remain open. First, the scope of `DECISION_RE`: the lookbehind skips prefixed ids such as `PD-7` and `WR-03`. Second, the A5 fetch-date check works per line, not per URL.
- **IN-05:** `python3 -I` hides a user-site PyYAML, and the import failure exits 1 rather than a setup code. It was not in this plan's scope.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Length-below-150 control failed in `--doc` mode on the voice-allocation doc**
- **Found during:** Task 2, the per-doc `--doc` sweep.
- **Issue:** The voice-allocation doc's kept sections (Sources, Key numbers, As Built) already exceed 150 lines. `shrink_sections` therefore could not produce a short doc, and the control FAILed.
- **Fix:** `shrink_sections` returns the text unchanged when its result still has 150 lines or more. `run_neg` then falls back to the synthetic doc, as it does for every other non-applicable mutation.
- **Files modified:** `.claude/scripts/tests/test-phase31-gap-docs.sh`
- **Commit:** `cc7f10d3`

Note: the new sweep file is committed as mode 100644, while the gate is 100755. Both are invoked with `bash`, so this has no functional effect.

## Known Stubs

None.

## Self-Check: PASSED

- FOUND: .claude/scripts/tests/test-phase31-gap-docs.sh, .claude/scripts/tests/test-phase31-gap-docs-mutations.sh, .planning/phases/31-dsp-technique-gap-docs/31-REVIEW-DISPOSITION.md
- FOUND commits: ccb28622, cc7f10d3, ccaf06ef, 7a3cc1b2, e7928a42 (all ancestors of HEAD)
