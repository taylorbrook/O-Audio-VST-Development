---
phase: 26-index-discovery-repair
plan: 07
subsystem: tooling
tags: [research-corpus, corpus-check, self-test, negative-controls, discovery, inject-context]

requires:
  - phase: 26-04
    provides: "check-research-corpus.sh CHECKs 1-5, $WORK/fail_check, PHASE 27 LINT SLOT, reserved --self-test"
  - phase: 26-05
    provides: "discover-resources.py --plugin/--manifest, STATUS_EXCLUDE, WEIGHT_PLUGIN, result_sort_key; rank-*.md fixtures"
  - phase: 26-06
    provides: "inject-context.py --root, status_tag(), loud 'Context injection failed' stderr"
provides:
  - "check-research-corpus.sh CHECK 6 (discovery smoke), CHECK 7 (status exclusion), CHECK 8 (determinism), CHECK 9 (ranking + tags)"
  - "check-research-corpus.sh --self-test: S0 positive control + 11 single-point mutations, each proven to turn its CHECK red"
  - "Report-line contract 'S<n> <CHECK label>: caught' / 'NOT CAUGHT' / 'MUTATION NOT APPLIED' / 'SELF-TEST INVALID' for Phase 27"
affects: [27, 28, 29, 30, 31, 32, 33, research-lint, every later v1.6 acceptance check]

actuals:
  tokens: 6127     # chars/4 over the realized diff (24507 chars, check-research-corpus.sh only)
  tasks: 3
  commits: 3       # MEASURED: git rev-list --count 742b57c6..45940d18
plan_head_before: 742b57c6db810aefe2f445c06b200548751fa3ce
plan_head_after: 45940d183fc27a3a2657f6b78448159ea2845fad

tech-stack:
  added: []
  patterns:
    - "Negative controls on fresh temp copies: one tree per case, one token-keyed mutation, the script's own default mode run on the copy"
    - "Positive control first (S0): a red unmutated copy invalidates the run instead of making every negative trivially caught"
    - "Exclusion expectation hard-coded in the gate, never imported from the code under test"

key-files:
  created: []
  modified:
    - .claude/scripts/check-research-corpus.sh

key-decisions:
  - "CHECK 7's needs-fix/superseded set is spelled out in the check, not imported from discover-resources.py, so S8 (emptying STATUS_EXCLUDE) cannot also empty the expectation"
  - "Self-test labels are the full parenthesised CHECK labels (e.g. 'CHECK 6 (discovery smoke)'), stricter than the bare 'CHECK n' in the plan table"
  - "Self-test root is physically resolved (pwd -P) so the child validator's resolved PROJECT_ROOT and the check's REPO_ROOT agree; st_guard compares physical paths"
  - "CHECK 6 also fails on 'failed' text in discover-resources.py stderr, not only inject-context.py (D-12 applied to both entry points)"

patterns-established:
  - "A new CHECK must add a self-test case that turns it red; a changed mutation token must be updated in apply_mutation (documented in the script header)"

requirements-completed: [TOOL-09, TOOL-05, TOOL-07]

coverage:
  - id: D1
    description: "CHECK 6-8: injection/discovery smoke, 20-query status-exclusion sweep, determinism; green on the tree with 17 excluded"
    requirement: TOOL-09
    verification:
      - kind: integration
        ref: "bash .claude/scripts/check-research-corpus.sh -> rc 0, 'PASS — 101 research docs, baseline 13, 88 indexed, 17 excluded.', no 'CHECK n' on stderr"
        status: pass
    human_judgment: false
  - id: D2
    description: "CHECK 9: fixture-root ranking B > A > snapshot, [SNAPSHOT 2026-03], C and D never injected"
    requirement: TOOL-05
    verification:
      - kind: integration
        ref: "bash .claude/scripts/check-research-corpus.sh -> 'CHECK 9: fixture ranking B > A > snapshot, snapshot tagged, C and D excluded.'"
        status: pass
    human_judgment: false
  - id: D3
    description: "--self-test: S0 passes, S1-S11 all caught, real tree byte-identical"
    requirement: TOOL-07
    verification:
      - kind: integration
        ref: "plan Task 3 verify 1 -> rc=0 n=11 bad=0 same=yes; verify 2 -> default rc 0 and git diff --quiet research .claude/scripts .claude/hooks"
        status: pass
      - kind: other
        ref: "scratch-copy negatives: token drift -> 'S10 ...: MUTATION NOT APPLIED' rc 1; broken positive control -> 'SELF-TEST INVALID' rc 1; out-of-root target -> 'refusing to write outside the self-test root' rc 1, nothing written"
        status: pass
    human_judgment: false

duration: 8min
completed: 2026-11-17
status: complete
---

# Phase 26 Plan 07: Corpus Check Completion and Self-Test Summary

**`check-research-corpus.sh` now runs CHECKs 1–9: the validator baseline, the generator count, the injection and discovery smoke test, a 20-query sweep that keeps needs-fix and superseded docs out, a determinism double run, and fixture-index ranking and tag checks. `--self-test` proves each check can go red. It applies 11 single-point mutations to fresh temp copies of the tree, and all 11 are caught.**

## Performance

- **Duration:** about 8 min
- **Started:** 2026-11-17T21:52:45Z
- **Completed:** 2026-11-17T22:00:36Z
- **Tasks:** 3
- **Files:** 1 modified
- **Runtimes:** the default run takes about 4 s and `--self-test` about 49 s.

## Default-Run Output (real tree)

```
CHECK 1: 101 docs validated, 13 failing, baseline 13.
CHECK 2: validator fixtures, hook scope and path predicate checked.
  Documents indexed: 88
  Files skipped (invalid frontmatter): 13
CHECK 3: 88 indexed, expected 88.
CHECK 4: invalid fixture skipped and reported on a temp root.
CHECK 5: no-op regeneration compared byte for byte.
CHECK 6: injection and discovery smoke queries returned research.
CHECK 7: 20 stage x role queries at threshold 0, 17 needs-fix/superseded excluded.
CHECK 8: injection and discovery each run twice, compared byte for byte.
CHECK 9: fixture ranking B > A > snapshot, snapshot tagged, C and D excluded.
PASS — 101 research docs, baseline 13, 88 indexed, 17 excluded.
```

- **Counts:** 101 docs, a baseline of 13, 88 indexed and 17 excluded.
- **stderr:** only the generator's 13 `Warning: skipped` lines and 10 `Stale resource` warnings. No `failed` text and no `CHECK n` label.

## Self-Test Report (`--self-test`)

```
[check-research-corpus] self-test root: /private/var/folders/.../T/tmp.Dn16qfNEFk (never /Users/taylorbrook/Dev/VST-development)
S0 positive control: pass
S1 CHECK 1 (validator baseline): caught
    added research/2d-scatter-plot-concatenative-synthesis.md
S2 CHECK 1 (validator baseline): caught
S3 CHECK 2 (validator fixtures): caught
S4 CHECK 3 (generator count): caught
S5 CHECK 4 (skip-and-report): caught
S6 CHECK 5 (no-op regen): caught
S7 CHECK 6 (discovery smoke): caught
S8 CHECK 7 (status exclusion): caught
S9 CHECK 8 (determinism): caught
S10 CHECK 9 (ranking + tags): caught
S11 CHECK 9 (ranking + tags): caught
[check-research-corpus] self-test: 11 of 11 mutations caught, positive control passed, 49 s.
SELF-TEST PASS — every CHECK can fail.
```

The plan's verify returned `rc=0 n=11 bad=0 same=yes`. The sha256 of the real `.claude/scripts/*.py`, the validator, `resource-index.json` and the baseline were identical before and after.

### Negative controls on the self-test itself

Each of these ran on a scratch copy of the tree in the session scratchpad. The copies were deleted afterwards.

| Fault injected into the copy | Result |
|---|---|
| `WEIGHT_PLUGIN = 0.3` rewritten as `WEIGHT_PLUGIN=0.3` (token drift) | `token 'WEIGHT_PLUGIN = 0.3' occurs 0 time(s) ... expected exactly 1`, then `S10 CHECK 9 (ranking + tags): MUTATION NOT APPLIED`, `10 of 11`, rc 1 |
| An invalid doc added to the copy's `research/` (positive control broken) | `S0 positive control: FAILED (exit 1)`, `SELF-TEST INVALID: positive control failed ...` with the CHECK 1/3/4 lines, rc 1 |
| S1's target pointed outside the self-test root | `self-test: refusing to write outside the self-test root (...)`, rc 1, nothing written to the outside directory |

My first token-drift attempt rewrote the token as `0.30`. That still contains `WEIGHT_PLUGIN = 0.3` as a substring, so the self-test correctly found exactly one match. This was a mistake in my test, not a gap in the self-test. The rerun above uses a form that really drifts.

## Accomplishments

- **Task 1 (tracer): CHECKs 6–8** (`3129c2c8`)
  - CHECK 6 runs the smoke query of record, prints its stderr, and requires rc 0, `<research_context>`, `MUST-READ (Primary Tier)` and no `failed` text. `discover --stage 2 --role dsp` must return a non-empty JSON list with no `failed` text on stderr.
  - CHECK 7 sweeps stages 0–4 × roles dsp/ui/build/research at `--threshold 0 --max-results 100000`. Every query must return no excluded doc and exactly indexed minus excluded results. A failure names the (stage, role) pair.
  - CHECK 8 runs injection twice and `discover --plugin O-ParametricEQ` twice, then compares each pair with `cmp`.
  - The PASS line now reports the excluded count.
- **Task 2: CHECK 9** (`a2ae272d`)
  - Builds a temp root from the five `rank-*.md` fixtures and requires `Documents indexed: 5`.
  - `discover --manifest` must return the order b, a, 0.
  - `inject --root` must show `[SNAPSHOT 2026-03]`, put B before A, never mention fixture C or D, and print no `failed` text.
  - Each sub-failure is reported separately with the value it observed.
- **Task 3: `--self-test`** (`45940d18`)
  - Uses `st_guard`, `build_tree`, `mutate` (with `MUT_OLD`/`MUT_NEW`), `apply_mutation`, `run_case` and `self_test`, which replaces the stub.
  - The existing trap cleans up `ST_ROOT`.
  - The header now documents the mode, its runtime, and the rule that a new CHECK needs a self-test case.
  - The PHASE 27 LINT SLOT marker is still between CHECK 9 (line 827) and the final report (lines 833 and 837).

## Task Commits

1. **Task 1 (tracer): discovery end to end (CHECKs 6–8):** `3129c2c8` (feat)
2. **Task 2: ranking and tags on a fixture index (CHECK 9):** `a2ae272d` (feat)
3. **Task 3: `--self-test` negative controls:** `45940d18` (feat)

`git show --stat HEAD` listed only `.claude/scripts/check-research-corpus.sh` after each commit.

## Verification Results

- **Task 1:**
  - Verify 1: V1=0 (rc 0, no `CHECK n` on stderr).
  - Verify 2: V2=0 (CHECKs 6–8 present, CHECK 8 above the lint slot).
  - Acceptance greps: `CHECK 6 (discovery smoke)` 9, `CHECK 7 (status exclusion)` 3, `CHECK 8 (determinism)` 6, `--threshold 0` 3.
- **Tracer gate** (end-of-phase, automated-only verify): re-ran after the commit and got `Tracer verified end-to-end — expanding`.
- **Task 2:**
  - Verify 1: V1=0. Verify 2: V2=0.
  - Acceptance greps: `CHECK 9 (ranking + tags)` 11, `rank-b-plugin-tagged` 2, `Ranking fixture C` 1.
- **Task 3:**
  - Verify 1: rc=0, n=11, bad=0, sha256 unchanged.
  - Verify 2, run after the commit: V2=0 (default run green and `git diff --quiet -- research .claude/scripts .claude/hooks`).
  - Acceptance greps: `self_test` 2, `MUTATION NOT APPLIED` 4, `SELF-TEST INVALID` 2, `not implemented` 0.
- **Plan-level checks:**
  - `verify-freshness.py --check` printed `JUCE pin: 8.0.15 (.github/juce-version.txt)`.
  - The validator exits 2 on `invalid-multi.md`.
  - `git status --short` shows nothing new from this plan.

## Decisions Made

See `key-decisions` in the frontmatter.

## Deviations from Plan

### Auto-fixed Issues

None. No bugs were found in the code under test.

**1. [Note] Stricter than written.**
- CHECK 6 also greps discover's stderr for `failed`.
- Self-test cases match the full parenthesised CHECK label rather than just `CHECK n`.
- The self-test root is resolved with `pwd -P`.
- `mutate` also refuses symlink targets.

All of these tighten the plan's truths without changing its scope.

**2. [Note] Scratch paths.** The plan's verify commands write `cc-err.txt` and `st-out.txt` to the repo root. I wrote them to the session scratchpad instead, as the shared-checkout instructions require. The commands were otherwise unchanged.

**3. [Note] Commits on `main`.** Commits went to `main` as the orchestrator required (trunk-based project, shared checkout). The protected-branch FATAL in the generic step-0 guard was not applied. Before each commit I ran the root-pin guard, `git branch --show-current` and `git status --short`, and committed with the pathspec `-- .claude/scripts/check-research-corpus.sh`.

**Total deviations:** 0 auto-fixed and 3 process notes.
**Impact:** None on scope.

## Issues Encountered

- A zsh heredoc whose delimiter (`PY`) matched an inner bash heredoc delimiter ended the outer heredoc early during an edit. Nothing was written. I retried with a distinct delimiter.

## Known Stubs

None.

## Threat Flags

None. The self-test writes only under its own `mktemp -d` root (T-26-23 mitigated, and shown by the out-of-root negative control).

## User Setup Required

None.

## Next Phase Readiness

Phase 26 is complete. `bash .claude/scripts/check-research-corpus.sh` is the acceptance command for Phases 27–33.

Phase 27 adds its lint in the `PHASE 27 LINT SLOT` and must add a matching self-test case in `apply_mutation` and `self_test` (a new `S12`). It must also raise the `11` expectation in `self_test` and in the plan verify.

## Self-Check: PASSED

- FOUND: `.claude/scripts/check-research-corpus.sh`
- FOUND commits: `3129c2c8`, `a2ae272d` and `45940d18` are all ancestors of HEAD.
