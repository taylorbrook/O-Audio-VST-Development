---
phase: 27-corpus-contract-lint-baseline
plan: 09
subsystem: testing
tags: [research-lint, baseline, code-review-disposition, gap-closure]

requires:
  - phase: 27-corpus-contract-lint-baseline
    provides: "27-08 rule-data fix (coeffs-make-rt legacy IIRCoefficients exemption, fix-evidence-only caveats) at ea962a4c / fc621335; 27-07 baseline layout (27c938cc, tree 27b9742b)"
provides:
  - "warn-only HEAD research-lint baseline after CR-01 / CR-02: 101 docs, 21 rules, 279 findings (error 42, warn 232, info 5)"
  - "baseline .txt header naming HEAD 87d68ba4, run date 2026-11-17 and the delta against the 27b9742b baseline"
  - "27-REVIEW-DISPOSITION.md with all 12 findings decided: 3 fixed, 9 deferred with owners, open: 0"
affects: [Phase 28 hub anchors, Phase 29 correctors, Phase 33 LINT-04 strict mode, 27 re-verification]

actuals:
  tokens: 17123
  tasks: 2
  commits: 2
plan_head_before: 87d68ba4611e6d7bcdef1804d7ea06cc7e0e65d4
plan_head_after: c2657b2076affd5230034e53afa61b2255894303

tech-stack:
  added: []
  patterns:
    - "Baseline delta pinned by set equality: every finding of the untouched rules compared as (path, line, rule, severity, message) against the previous baseline JSON"

key-files:
  created: []
  modified:
    - .planning/research-lint-baseline.json
    - .planning/research-lint-baseline.txt
    - .planning/phases/27-corpus-contract-lint-baseline/27-REVIEW-DISPOSITION.md

key-decisions:
  - "Baseline run date kept at --today 2026-11-17 so the delta against 27b9742b is the CR-01 / CR-02 rule change alone"
  - "WR-01 deferred to Phase 33 close-out (engine change, not rule data); its five false prepareToPlay warns stay in the baseline and Phase 29 correctors do not rewrite them for this rule"
  - "WR-03 owned by whichever plan bumps the JUCE or umappp pin (frozen fixture root first), else Phase 33"

patterns-established:
  - "Review disposition Source cell: fixed = '<plan>: <sha> (<what>)'; deferred = owner first, then reason, no '|'"

requirements-completed: [LINT-01]

coverage:
  - id: D1
    description: "HEAD baseline regenerated after 27-08: (documents, rules, errors, warnings, infos, coeffs-make-rt, iir-default-ctor) = (101, 21, 42, 232, 5, 22, 19); .txt body equals a fresh lint run"
    requirement: LINT-01
    verification:
      - kind: integration
        ref: "python3 -c '... assert r==(101,21,42,232,5,22,19)' over .planning/research-lint-baseline.json"
        status: pass
      - kind: integration
        ref: "diff <(grep '^research/' .planning/research-lint-baseline.txt) <(python3 .claude/scripts/research-lint.py --today 2026-11-17 | grep '^research/')"
        status: pass
    human_judgment: false
  - id: D2
    description: "Delta against 27c938cc is the rule fix alone: 238 findings of the 19 other rules identical; only coeffs-make-rt count changes (52 -> 22); info 27 -> 5"
    requirement: LINT-01
    verification:
      - kind: integration
        ref: "plan Task 1 verify #2 (git show 27c938cc baseline JSON, set equality, counts equality) -> '238 238', rc 0"
        status: pass
    human_judgment: false
  - id: D3
    description: "Deterministic and private-path free: two runs byte-identical (JSON and stdout); no $HOME or /Users/ in either file"
    requirement: LINT-01
    verification:
      - kind: integration
        ref: "cmp run1/run2 JSON and stdout -> identical; ! grep -n -e \"$HOME\" -e '/Users/' (both files) -> rc 0"
        status: pass
    human_judgment: false
  - id: D4
    description: "All 12 review findings decided: CR-01, CR-02, WR-02 fixed with resolvable 27-08 SHAs; 9 deferred with reason and owner; frontmatter equals table; open: 0"
    requirement: LINT-01
    verification:
      - kind: integration
        ref: "plan Task 2 verify #1 python/yaml check -> 'dispositions ok 3 fixed 9 deferred 3 shas'"
        status: pass
    human_judgment: false
  - id: D5
    description: "Regression green on the final tree: fixture-commit proof, corpus check, 26-case self-test"
    requirement: LINT-01
    verification:
      - kind: integration
        ref: "bash .claude/scripts/tests/test-research-lint-fixture-commit.sh -> rc 0, 'research-lint fixture-commit proof: PASS'"
        status: pass
      - kind: integration
        ref: "bash .claude/scripts/check-research-corpus.sh -> rc 0"
        status: pass
      - kind: integration
        ref: "bash .claude/scripts/check-research-corpus.sh --self-test -> rc 0, S0 pass, '26 of 26 mutations caught', 194 s, bad=0"
        status: pass
    human_judgment: false

duration: 5min
completed: 2026-11-18
status: complete
---

# Phase 27 Plan 09: HEAD lint baseline re-run after CR-01 / CR-02 and 27-REVIEW dispositions Summary

**The HEAD research-lint baseline now reads 279 findings (error 42, warn 232, info 5): coeffs-make-rt 52 -> 22 and info 27 -> 5, with the other 19 rules' 238 findings byte-for-byte unchanged against 27c938cc. All 12 27-REVIEW findings are decided (CR-01, CR-02, WR-02 fixed at ea962a4c / fc621335; nine deferred with owners), open: 0.**

## Performance

- **Duration:** 5 min
- **Started:** 2026-11-18T06:51:17Z
- **Completed:** 2026-11-18T06:56:16Z
- **Tasks:** 2
- **Files modified:** 3

## Accomplishments

- **Baseline regenerated (SC5):** `python3 .claude/scripts/research-lint.py --today 2026-11-17 --json .planning/research-lint-baseline.json` on HEAD 87d68ba4, rc 0. The .txt has a 23-line `#` header (21 old lines plus the delta line and the run-date line), the 28-line summary block and 279 `research/` finding lines.
- **Delta pinned:**

  | Figure | 27b9742b baseline | 87d68ba4 baseline |
  |--------|-------------------|-------------------|
  | Findings | 309 | 279 |
  | error / warn / info | 42 / 240 / 27 | 42 / 232 / 5 |
  | coeffs-make-rt reported | 52 (36 warn, 16 info) | 22 (22 warn) |
  | iir-default-ctor reported | 19 (13 warn, 6 info) | 19 (19 warn), same path:line set |
  | other 19 rules | 238 findings | 238 identical findings |

  coeffs-make-rt: 30 removed, 0 added. The 5 remaining info findings are all setlatency-outside-processor, which is unchanged.
- **LINT-01 ordering edge:** two consecutive runs give byte-identical JSON and stdout (`cmp`).
- **LINT-03 boundary edge:** the run date stays 2026-11-17. Every age-stale, juce-version-stale and never-verified finding is in the identical 238-finding set.
- **Dispositions:** CR-01, CR-02 and WR-02 are fixed, and their Source cells cite 27-08 ea962a4c / fc621335. The CR-01 cell also names 8f348be1, the fixture commit, and that SHA resolves too. WR-01, WR-03, WR-04 and IN-01..IN-06 are deferred, each with an owner and a reason. Before citing them, I confirmed WR-01's five path:line pairs as `warn setlatency-outside-processor` lines and IN-01's line as `warn dep-version-mismatch` in the new baseline.

## Task Commits

1. **Task 1 (tracer): HEAD baseline regenerated, delta pinned to the CR-01 / CR-02 fix** - `0f358ee8` (docs)
2. **Task 2: dispositions for all 12 review findings, then the full regression** - `c2657b20` (docs)

## Verification results (final tree)

| Check | Result |
|-------|--------|
| JSON tuple (docs, rules, err, warn, info, coeffs, iir) | (101, 21, 42, 232, 5, 22, 19) |
| 19 other rules vs 27c938cc | 238 = 238, counts equal except coeffs-make-rt; rc 0 |
| .txt body vs fresh run | `diff` empty, rc 0 |
| `$HOME` / `/Users/` in either file | none |
| two runs `cmp` | JSON identical, stdout identical |
| Task 1 acceptance greps | Findings line 1, `rule coeffs-make-rt: 22` 1, `coeffs-make-rt 52 -> 22` 1, `^research/` 279; line 3 names 87d68ba4 and 2026-11-17 |
| Disposition python check | `dispositions ok 3 fixed 9 deferred 3 shas` |
| Task 2 acceptance greps | `disposition: open` 0, `\| open \|` 0, `\| fixed \|` 3, `\| deferred \|` 9, `^open: 0$` 1; `total: 12` and `recorded:` kept |
| `tests/test-research-lint-fixture-commit.sh` | rc 0, `research-lint fixture-commit proof: PASS` |
| `check-research-corpus.sh` | rc 0 (after each task) |
| `check-research-corpus.sh --self-test` | rc 0, S0 pass, `26 of 26 mutations caught`, S22-S26 caught, 194 s, 0 NOT CAUGHT / NOT APPLIED / INVALID |
| `git status --short research/ .claude/scripts/fixtures/ .claude/resource-index.json .claude/frontmatter-issues.txt` | empty |
| `git show --stat` per commit | Task 1: exactly the two baseline files; Task 2: exactly the disposition file |

## Files Created/Modified

- `.planning/research-lint-baseline.json`: the lint's `--json` report on HEAD 87d68ba4.
- `.planning/research-lint-baseline.txt`: header updated (SHA, run-date note, delta line); body taken verbatim from the lint's stdout.
- `.planning/phases/27-corpus-contract-lint-baseline/27-REVIEW-DISPOSITION.md`: 12 dispositions, `open: 0`.

## Decisions Made

- The header's line 3 and line 5 name 87d68ba4. That is the tree the lint ran on, the 27-08 close-out commit, not this plan's own commit.
- The Source cell text is the plan's wording verbatim. The CR-01 cell's mention of `8f348be1` is caught by the SHA regex in the verify. It resolves to a commit, so the check stays strict.

## Deviations from Plan

None - plan executed exactly as written. Every measured figure equals the plan-time figure.

## Issues Encountered

None.

## Known Stubs

None.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- Phase 27's gap-closure is complete: 9 of 9 plans have summaries. The phase is ready for re-verification (`/gsd-verify-work 27`).
- Phase 29 starts from a baseline with no CR-01 false positive and no audit-confirmed row at info. The known residual false positives are recorded as deferred: WR-01 (5 setlatency warns) and IN-01 (1 dep-version-mismatch).

## Self-Check: PASSED

- FOUND: .planning/research-lint-baseline.json, .planning/research-lint-baseline.txt, .planning/phases/27-corpus-contract-lint-baseline/27-REVIEW-DISPOSITION.md
- FOUND commits: 0f358ee8, c2657b20 (ancestors of HEAD; `git rev-list --count 87d68ba4..HEAD` = 2); cited 27-08 commits ea962a4c, fc621335 resolve

---
*Phase: 27-corpus-contract-lint-baseline*
*Completed: 2026-11-18*
