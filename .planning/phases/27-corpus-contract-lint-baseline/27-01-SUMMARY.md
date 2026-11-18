---
phase: 27-corpus-contract-lint-baseline
plan: 01
subsystem: research-tooling
status: complete
tags: [research-corpus, jsonschema, verify-freshness, gate, self-test, cr-02, cr-04]
requires:
  - "Phase 26 corpus gate (check-research-corpus.sh, 16 self-test cases)"
provides:
  - "entry_errors() rooted at a $defs document (local #/$defs refs resolve)"
  - "PREFLIGHT_PROBE covering all 16 DocumentEntry properties"
  - "verify-freshness confined to the frontmatter block (frontmatter_span)"
  - "CHECK 4 R1/R2, CHECK 10 (freshness confinement), self-test S17-S19, ST_TOTAL counter"
affects:
  - "27-02+ lint plans: lint self-test cases start at S20; CHECK numbering continues after 10"
tech-stack:
  added: []
  patterns:
    - "Validator root = {$defs: schema $defs with DocumentEntry swapped, $ref: #/$defs/DocumentEntry}"
    - "Frontmatter-only regex edits: substitute on FRONTMATTER_PATTERN group 1, splice back"
key-files:
  created:
    - .planning/phases/27-corpus-contract-lint-baseline/27-01-RED-T1.json
    - .planning/phases/27-corpus-contract-lint-baseline/27-01-RED-T2.json
  modified:
    - .claude/scripts/research_frontmatter.py
    - .claude/scripts/generate-resource-index.py
    - .claude/scripts/verify-freshness.py
    - .claude/scripts/tests/test-verify-freshness.sh
    - .claude/scripts/check-research-corpus.sh
    - .planning/phases/26-index-discovery-repair/26-REVIEW-DISPOSITION.md
decisions:
  - "CHECK 10 is freshness confinement; the Phase 27 lint report CHECK takes the next number (11) and self-test S20+"
  - "verify-freshness writes 'key: value' explicitly via a lambda replacement (no back-reference), so an empty value cannot produce 'last_verified:<date>'"
  - "TDD split per task: gate-check RED commit (gate red on HEAD code) before the GREEN fix commit"
metrics:
  duration: "~40 min"
  completed: 2026-11-18
estimate:
  tokens: 50000
  tasks: 3
actuals:
  tokens: 13000
  tasks: 3
  commits: 5
plan_head_before: 3f27934a1c9c632400a5fb0acb949fe8d591d2c0
plan_head_after: 1866d32473292ac8b49d934c1f065577d2770660
---

# Phase 27 Plan 01: CR-04 and CR-02 carry-over fixes Summary

The validator now resolves `#/$defs/<X>` refs and the generator pre-flight walks all 16 DocumentEntry properties, so a dangling `$ref` exits 1 before the index can shrink (CR-04). verify-freshness now edits only the frontmatter block (CR-02). CHECK 4 R1/R2 and the new CHECK 10 gate both fixes, and self-test S17-S19 turns each of those checks red: 19 of 19 caught.

## Commits

| Task | Commit | Type | Files |
|------|--------|------|-------|
| 1 RED | 42ae888e | test | check-research-corpus.sh (CHECK 4 R1/R2), 27-01-RED-T1.json |
| 1 GREEN | e6cf3ec1 | fix | research_frontmatter.py, generate-resource-index.py, check-research-corpus.sh (S17, S18, ST_TOTAL) |
| 2 RED | 265fadd4 | test | check-research-corpus.sh (CHECK 10, build_tree, two-digit label regex), 27-01-RED-T2.json |
| 2 GREEN | 27e7edfd | fix | verify-freshness.py, tests/test-verify-freshness.sh, check-research-corpus.sh (S19, S1-S19 header) |
| 3 | 1866d324 | docs | 26-REVIEW-DISPOSITION.md |

## TDD record

**Task 1 RED** (scratch root, HEAD 3f27934a code; schema copy with `stages.items` moved to `$defs.Stage`, plus valid-reference.md and a stage-less doc). The generator exited 0 with **1 document**. It skipped valid-reference.md with `unexpected error: _WrappedReferencingError: PointerToNowhere: '/$defs/Stage' does not exist within {...}`. The target unittest `test_r1_defs_refactor_keeps_both_docs` failed on `assertNotIn('unexpected error')`, and the classifier returned `RED_EVIDENCE_OK` (unittest format, 4 of 4 failing). After the CHECK 4 R1/R2 commit, the gate on HEAD code exited 1 with exactly 4 CR-04 lines: R1 generator, R1 validator, R2 generator and R2 regen hook.
Semantic assessment: the target ran and failed on the planned assertion, for the CR-04 root cause.

**Task 1 GREEN:** 4 of 4 tests ok. R1 gives exit 0 with 2 docs, and the validator exits 0 with empty stderr. R2 gives generator exit 1 with `Cannot use schema at` and the index sha unchanged, and the hook exits 2 with `may be stale`. Removing `plugins` from the probe makes preflight exit 1 naming it. `stages: [1, 9]` still reports a `stages[1]` maximum error.

**Task 2 RED** (temp copies, HEAD verify-freshness.py):
- **F1:** `last_verified:` / `juce_version: "8.0.0"` became `last_verified:` / `2026-11-17`, so the juce_version line was lost.
- **F2:** the body fence was restamped to `2026-11-17` / `"8.0.15"`.
- Both printed `Updated` (`2 updated, 0 skipped`, rc 0).

The target `test_f1_empty_last_verified_keeps_juce_line` failed on its assertion, and the classifier returned `RED_EVIDENCE_OK`. After the CHECK 10 commit, the gate on HEAD verify-freshness exited 1 with F1, F2 and the F2 parse line. F3 passes at HEAD by design: `count=1` reaches the frontmatter first, so F3 stays as a regression guard.

**Task 2 GREEN:** 3 of 3 tests ok. CHECK 10 is green and test-verify-freshness passes 21 of 21.

**REFACTOR:** none.

## Self-test mutation tokens (each listed on exactly one line by `grep -nF`)

- **S17:** `validator = jsonschema.Draft202012Validator(root)` in research_frontmatter.py:159 → `...(definition)`
- **S18:** `errors = research_frontmatter.entry_errors(PREFLIGHT_PROBE, schema)` in generate-resource-index.py:102 → the old path-only probe dict
- **S19:** `return research_frontmatter.FRONTMATTER_PATTERN.match(content)` in verify-freshness.py:104 → `return re.match(r"(.*)", content, re.DOTALL)`. Caught through F2: the body is restamped, and parse reads the body.

## Verification

- **Default gate:** exit 0, `PASS — 101 research docs, baseline 13, 88 indexed, 17 excluded`. These counts match the pre-plan run.
- **`--self-test`:** rc 0, S0 pass, `19 of 19 mutations caught`, 115 s. S17 and S18 report `CHECK 4 (skip-and-report): caught`, and S19 reports `CHECK 10 (freshness confinement): caught`.
- **Test scripts:** `tests/test-schema-passthrough.sh` rc 0; `tests/test-verify-freshness.sh` rc 0.
- **Untouched paths:** `git status --short research/ .claude/resource-index.json .claude/frontmatter-issues.txt` is empty after the gate runs. `git diff b10f77c7 --stat -- .claude/hooks .claude/resource-index.schema.json` is empty.
- **Grep acceptance:**

  | Check | Result |
  |-------|--------|
  | `PREFLIGHT_PROBE` | 5 |
  | `"$ref": "#/$defs/DocumentEntry"` | 1 |
  | `ST_TOTAL` | 4 |
  | `run_case S18 ` | 1 |
  | `CHECK 10 (freshness confinement)` | 7 |
  | `CHECK [0-9][0-9]*` | 2 |
  | `juce-version.txt` | 3 |
  | `import research_frontmatter` | 1 |
  | `def frontmatter_span` | 1 |

- **S4/S5/S6/S13/S15/S16 generator tokens:** each still occurs exactly once. The S12 token occurs once.
- **Disposition:** `open: 13`. There are 13 `| open | - |` rows and 2 `| CR-0[24] | critical | fixed | 27-01:` rows.
- **`--help`:** prints the same 5 Usage lines in the same shape. The text now reads `CHECKs 1-10` and `~2 min`.

## Deviations from Plan

1. **[TDD split] Two commits per code task instead of one.** The dispatch asked for a RED commit before GREEN, so each code task landed as a `test(27-01)` commit and then a `fix(27-01)` commit. The `test` commit carries the gate check, which is red on HEAD code. The `fix` commit carries the fix plus its self-test mutation. The plan's single commit message is used for the fix commit, so the disposition rows name both SHAs. RED evidence records are committed as `27-01-RED-T1.json` / `27-01-RED-T2.json`. The probes behind them are unittest files in the session scratchpad, not in the repo.
2. **[Rule 2] Two extra details.** The CR-04 hook root drops the copied `invalid-date.md`, so R1/R2 see only the two planned docs. The gate gets a `.github/juce-version.txt` precondition `die` next to the FRESHNESS one.
3. **[Rule 1] `ST_TOTAL` counts at case entry.** It counts every registered non-S0 case at entry, so a MUTATION NOT APPLIED case still counts toward the expected total.
4. **The `--self-test` usage text changed from `~1 min` to `~2 min`.** The measured run takes 107-115 s.

## Known Stubs

None.

## Threat Flags

None. All plants and stamps run under `$WORK`, the self-test root or mktemp scratch roots.

## Requirements

LINT-01 and LINT-03 were not marked complete. This plan only protects them: the lint and the staleness rule land in 27-02+. `requirements.mark-complete` was run and then reverted, so REQUIREMENTS.md is unchanged.

## Self-Check: PASSED

- All 8 key files exist on disk.
- Commits 42ae888e, e6cf3ec1, 265fadd4, 27e7edfd, 1866d324 and a4b74b13 are all ancestors of HEAD.
