---
phase: 33-close-out-drift-guard-enforcement
plan: 18
subsystem: research-lint
tags: [research-lint, strict-mode, lint-04, d-07, d-08, pd-8, pd-9, pd-10, drift-guard, hooks]
status: complete

requires:
  - phase: 33-close-out-drift-guard-enforcement
    provides: "33-17: research-lint.py --strict (EXIT_STRICT = 2, strict flag per rule), fixtures/research/strict-fail.md, class S"
provides:
  - "`.claude/scripts/research-touched-docs.py ROOT GITDIR [BASELINE]`: docs whose `git hash-object --no-filters` blob differs from, or is absent in, `git ls-tree -r 8f348be1 -- research/`, in LC_ALL=C order; exit 2 on a git failure"
  - "check-research-corpus.sh `CHECK 15 (strict lint)`: --strict over the touched set (130 docs today), empty set never linted, strict-fail fixture control must exit 2; `LINT_BASELINE=8f348be1`"
  - "self-test S36 (EXIT_STRICT mutated to 0) and S37 (strict-fail fixture planted in research/), 37 of 37 caught"
  - "`.claude/hooks/research-lint-strict.py`, the 4th PostToolUse `Write|Edit` entry in .claude/settings.json (timeout 5)"
  - "test-phase33-close-out.sh: class S touched-set edge controls (temp repo plus the gate's own CHECK 15 block on a stub lint) and class H"
affects: [33-19, 33-20, 33-25]

actuals:
  tokens: 11900
  tasks: 3
  commits: 6
plan_head_before: 7b0f08c405a8098fb9b6eab2bcd3e4a36e02b856
plan_head_after: e8d97655ba3e88f0afdfc2f9d5b141cde4ab2747

tech-stack:
  added: []
  patterns:
    - "Touched set by blob comparison (hash-object --no-filters vs ls-tree at the baseline): works in plain copies and counts uncommitted edits"
    - "The harness extracts the gate's own CHECK 15 block and runs it against a stub lint that logs each call, so 'never lint with zero paths' and 'C-order set' are proven on the real code, not a re-implementation"
    - "Self-test copies resolve cited repo paths against the real tree through an exported env root (RESEARCH_CORPUS_LINT_ROOT), mirroring RESEARCH_CORPUS_GIT_DIR"

key-files:
  created:
    - .claude/scripts/research-touched-docs.py
    - .claude/hooks/research-lint-strict.py
  modified:
    - .claude/scripts/check-research-corpus.sh
    - .claude/settings.json
    - .claude/scripts/tests/test-phase33-close-out.sh
    - .claude/scripts/tests/test-phase33-close-out-mutations.sh

key-decisions:
  - "CHECK 15 in a self-test copy lints with --root = the real repository (RESEARCH_CORPUS_LINT_ROOT, exported by --self-test): the copy holds only the gate's inputs, so repo-path-missing (strict) fired 1765 times on paths like plugins/ and modules/ and S0 failed. The docs, engine and rules linted are still the copy's"
  - "The hook skips any non-.md path before importing anything, then applies is_research_doc_path; it drops the per-rule count lines from the forwarded strict output and keeps the findings, mode line and summary"
  - "A symlinked research doc is always in the touched set (its own blob says nothing about the target the lint reads)"
  - "LINT-04 is complete: status required (33-16), strict mode (33-17), strict enforced over the touched set and at write time (33-18)"

requirements-completed: [LINT-04]

coverage:
  - id: D1
    description: "CHECK 15 strict lint over the touched set with an in-check strict-fail control; helper deterministic and sorted"
    requirement: "LINT-04"
    verification:
      - kind: integration
        ref: "check-research-corpus.sh rc 0 with 'CHECK 15: 130 touched docs strict-clean; fixture control exit 2.'; helper twice identical, 130 docs, LC_ALL=C sorted"
        status: pass
    human_judgment: false
  - id: D2
    description: "S36 and S37 caught; touched-set adjacency, empty and ordering edges pinned; helper mutants killed"
    requirement: "LINT-04"
    verification:
      - kind: integration
        ref: "check-research-corpus.sh --self-test: 37 of 37 caught, S0 passes, 359 s, git status unchanged"
        status: pass
      - kind: integration
        ref: "test-phase33-close-out.sh PASS (0 skipped); class S touched-set controls incl. temp helpers without README exclusion / comparing paths (flagged)"
        status: pass
    human_judgment: false
  - id: D3
    description: "Strict PostToolUse hook registered once (timeout 5); class H on a temp root"
    requirement: "LINT-04"
    verification:
      - kind: unit
        ref: "settings.json valid JSON, exactly one research-lint-strict.py Write|Edit entry with timeout 5; real hook: fixture path outside research/ 0 silent, research/coverage-audit.md 0"
        status: pass
      - kind: integration
        ref: "class H five cases pass; test-phase33-close-out-mutations.sh PASS (51 mutants killed), git status unchanged"
        status: pass
    human_judgment: false

duration: 21 min
completed: 2026-11-23
---

# Phase 33 Plan 18: strict lint enforced on touched docs and at write time Summary

**CHECK 15 runs `research-lint.py --strict` over every research doc whose blob differs from 8f348be1 (130 today, all clean). It requires the strict-fail fixture to exit 2. A new PostToolUse hook reports strict failures to Claude on each research write with exit 2.**

## Performance

- **Duration:** about 21 min
- **Started:** 2026-11-23T17:24:40Z
- **Completed:** 2026-11-23T17:45:30Z
- **Tasks:** 3 of 3
- **Files modified:** 6 (2 created)

## Accomplishments

- **Task 1 (tracer):**
  - `research-touched-docs.py` compares blobs. It runs `ls-tree -r -z --full-tree <base>^{commit}` against one batched `hash-object --no-filters --stdin-paths`, with GIT_* removed from the environment. It exits 2 on an unknown baseline.
  - CHECK 15 resolves the git dir the same way CHECK 14 does and fails closed when there is none. It lints the set with `--strict`. On failure it prints only the strict finding lines (it filters out the report-only rule ids it gets from `--list-rules` column 6).
  - When the set is empty, CHECK 15 prints `0 touched docs` and never calls the lint.
  - The fixture control runs on every run.
  - The header claims, NOTES, the CHECK 12 comment and the preflight are updated.
- **Tracer gate:** the verify was re-run after the commit and passed, so the plan expanded.
- **Task 2:**
  - Added S36 and S37, and build_tree now copies the helper.
  - Class S touched-set controls run on a temp repo: baseline equal, one byte uncommitted, committed, c.md added, Z.md sorted first, README.md never listed, restored bytes, unknown baseline, empty research/.
  - The gate's real CHECK 15 block runs against a stub lint. It checks the exact set in C order, that the lint is never called with zero paths, and that the fixture runs once. A block with the guard removed and a block fed in reverse order are both flagged.
  - Two temp helper mutants (README exclusion dropped, path comparison instead of blob comparison) are both flagged.
  - Four sweep mutants were added.
- **Task 3:**
  - Added the hook and the settings entry, with no foreign hunks in settings.json.
  - The hook is added to the preflight and to build_tree.
  - Class H has five cases plus five controls, and there are three sweep mutants.

## Task Commits

1. **Task 1: helper + CHECK 15** - `26cfe66e` (feat)
2. **Task 2a: S36 and S37** - `339b7523` (test)
3. **Task 2b: touched-set edge controls** - `848a5c75` (test)
4. **Task 3a: hook + settings entry** - `09cbb801` (feat)
5. **Task 3b: hook in preflight / build_tree** - `4e3d5252` (chore)
6. **Task 3c: class H** - `e8d97655` (test)

## Files Created/Modified

- `.claude/scripts/research-touched-docs.py`: touched-set helper (new)
- `.claude/hooks/research-lint-strict.py`: PostToolUse strict hook (new)
- `.claude/scripts/check-research-corpus.sh`: CHECK 15, `LINT_BASELINE`, `TOUCHED`, `STRICT_HOOK`, S36, S37, RESEARCH_CORPUS_LINT_ROOT, header
- `.claude/settings.json`: 4th PostToolUse `Write|Edit` entry (timeout 5)
- `.claude/scripts/tests/test-phase33-close-out.sh`: class S touched-set controls and class H (adds the `json` and `shlex` imports)
- `.claude/scripts/tests/test-phase33-close-out-mutations.sh`: seven new mutants (51 total)

## Decisions Made

See key-decisions in the frontmatter.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Self-test S0 failed under CHECK 15 until the lint root was exported**
- **Found during:** Task 2, on the first self-test run
- **Issue:** the self-test copy holds only the gate's inputs. The strict run therefore reported 1765 `repo-path-missing` errors for paths the docs cite (under plugins/, modules/ and so on), and S0 was SELF-TEST INVALID.
- **Fix:** `--self-test` exports `RESEARCH_CORPUS_LINT_ROOT` (the real repo root), and CHECK 15 passes it as `--root`. This mirrors RESEARCH_CORPUS_GIT_DIR. The docs, engine and rules are still the copy's, so S36 and S37 still bite. The change is documented in NOTES.
- **Files modified:** .claude/scripts/check-research-corpus.sh
- **Commit:** `339b7523`

**2. [Rule 2 - Missing critical] The CHECK 15 summary line reflects the real outcome**
- **Found during:** Task 1
- **Issue:** a fixed "strict-clean; fixture control exit 2" line would print even after a failure.
- **Fix:** the line has four states (set not computed / 0 touched / strict-clean / strict lint exit N), and each shows the actual fixture exit.
- **Commit:** `26cfe66e`

**3. [Rule 2] Extra hook hardening**
- **Change:** any non-`.md` path exits 0 before any import (T-33-45). A lint exit outside 0/1/2 also exits 2 with a warning instead of passing silently.
- **Commit:** `09cbb801`

**4. [CLAUDE.md] Commits on `main`**
- **Issue:** the executor's protected-branch guard reports `main` as protected.
- **Resolution:** the project CLAUDE.md mandates trunk-based work on `main`, and the orchestrator required `main`, so commits went to `main`. Every commit was path-scoped, with the branch and status re-checked before each one.

**Total deviations:** 4 (one blocking fix, two hardening changes, one CLAUDE.md precedence). **Impact:** scope unchanged.

## Issues Encountered

- Foreground waits over 180 s are moved to the background, so two self-test runs finished in the background. No tracked file was edited while either ran, and git status was unchanged around both.

## Known Stubs

None.

## User Setup Required

None. The hook is live for every session in this checkout once settings.json is reloaded.

## Next Phase Readiness

LINT-04 is closed. 33-19 (coverage audit, CHECK 16, S38/S39) can follow. Its build_tree additions go next to the helper and hook copies added here.

---
*Phase: 33-close-out-drift-guard-enforcement*
*Completed: 2026-11-23*

## Self-Check: PASSED
