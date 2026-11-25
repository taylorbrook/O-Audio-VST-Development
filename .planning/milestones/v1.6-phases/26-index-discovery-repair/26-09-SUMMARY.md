---
phase: 26-index-discovery-repair
plan: 09
subsystem: research-tooling
tags: [python, jsonschema, pyyaml, resource-index, corpus-gate, gap-closure, CR-03]

requires:
  - phase: 26-08
    provides: per-doc `except Exception` catch-all in read_entry(), CHECK 4 regen-hook runs, self-test S1-S14
provides:
  - generator preflight(schema) (PyYAML import, Draft202012Validator.check_schema, one entry_errors probe) exiting 1 before any doc is read
  - generator no-doc-indexed backstop (`if not documents and unexpected:`) exiting 1 without writing either output
  - summary label '  Files skipped: <N>'
  - corpus gate CHECK 4 systemic-failure sub-checks (PyYAML shadowed, schema pattern defect) and backstop probe
  - self-test S15 (pre-flight bypassed) and S16 (backstop disabled), total 16
affects: [phase-27 research-lint (self-test case becomes S17, total 17), 26-SECURITY, 26-VALIDATION, 26-REVIEW-DISPOSITION]

actuals:
  tokens: 4250        # chars/4 over the realized diff (4174 + 12862 chars)
  tasks: 3
  commits: 4          # MEASURED rev-list plan_head_before..plan_head_after; 3 are 26-09's, 120f1676 is a concurrent session's O-ParametricEQ commit
plan_head_before: 4244f71c7dba5b86db9e676c0faf33586a6f3291
plan_head_after: 2c919ca1516562cd00031336aab0feb6c8a22b1d

tech-stack:
  added: []
  patterns:
    - "Systemic pre-flight before a per-doc catch-all: environment and schema defects stop the run before any doc is read"
    - "Backstop keyed on 'nothing indexed AND any unexpected skip', not 'every skip unexpected'"
    - "Gate shadows a module via a per-command PYTHONPATH prefix, never exported"

key-files:
  created: []
  modified:
    - .claude/scripts/generate-resource-index.py
    - .claude/scripts/check-research-corpus.sh

key-decisions:
  - "Backstop rule widened to 'no doc indexed AND >=1 unexpected error: skip' (real corpus: 12 no-frontmatter docs return before import yaml, so 'every skip unexpected' would never fire; measured 89 of 101)"
  - "Two self-test cases (S15 pre-flight, S16 backstop), one per mechanism; Phase 27 lint case becomes S17, total 17"
  - "Validator pre-flight not implemented (outside the gap's missing list); CR-03 fixed for the generator and regen-hook path only"

patterns-established:
  - "Gate needles match only this repo's message prefixes, never library exception classes or wording"

requirements-completed: [TOOL-01, TOOL-09]

coverage:
  - id: D1
    description: "Generator pre-flight: PyYAML missing or an unusable schema exits 1 before any doc is read; index kept; regen hook exits 2 with 'may be stale'"
    requirement: TOOL-01
    verification:
      - kind: integration
        ref: "26-09-PLAN Task 1 verify V1 (yaml shadowed: r1=1 g1=0 s1=0 u1=0 r2=2 g2=0 u2=0)"
        status: pass
      - kind: integration
        ref: "26-09-PLAN Task 1 verify V2 (3 schema defects: bad=0 rh=2 gh=0)"
        status: pass
      - kind: integration
        ref: "bash .claude/scripts/check-research-corpus.sh (CHECK 4 Y1/Y2/P1/P2)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Backstop: nothing indexed plus any 'unexpected error:' skip exits 1 and writes neither output; per-doc-only and zero-doc roots still exit 0 with documents []"
    requirement: TOOL-01
    verification:
      - kind: integration
        ref: "26-09-PLAN Task 2 verify V1 ('backstop edges ok'), V2 (ra=0 rb=0 i=0 n=1), V3 (rc=1 nf=12 ue=89 g=0)"
        status: pass
    human_judgment: false
  - id: D3
    description: "Corpus gate covers the pre-flight and the backstop; self-test 16 of 16"
    requirement: TOOL-09
    verification:
      - kind: integration
        ref: "bash .claude/scripts/check-research-corpus.sh --self-test (16 of 16, S0 pass, 89 s, tooling sha256 unchanged)"
        status: pass
    human_judgment: false
  - id: D4
    description: "Real tree unaffected: 101 / 13 / 88 / 17, temp copy regenerates the same 88 docs, parser/hooks/schema/settings have no diff"
    verification:
      - kind: integration
        ref: "26-09-PLAN Task 1 verify V3 + git diff --quiet on research_frontmatter.py, .claude/hooks, schema, settings.json"
        status: pass
    human_judgment: false

duration: 6min
completed: 2026-11-18
status: complete
---

# Phase 26 Plan 09: CR-03 Systemic-Failure Gap Closure Summary

**The index generator now exits 1 before any write when PyYAML is missing or the schema fails `check_schema`. A backstop also exits 1 without writing when nothing indexes and any doc failed unexpectedly. The regen hook turns both into exit 2 (may be stale), and the corpus gate pins both mechanisms with self-test cases S15 and S16 (16 of 16 caught).**

## Performance

- **Duration:** about 6 min of execution wall time after context load (the self-test alone took 89 s)
- **Started:** 2026-11-18T01:04:50Z
- **Completed:** 2026-11-18T01:10Z
- **Tasks:** 3 of 3
- **Files modified:** 2

## Accomplishments

- `preflight(schema)` plus a `first_line(err)` helper in `generate-resource-index.py`. `load_schema()` now ends with `return preflight(schema)`. Two new messages: `Error: PyYAML is required to build the research index: ...` and `Error: Cannot use schema at <path>: ...`. The `Cannot load schema at` message (schema file missing) is unchanged.
- A backstop in `generate_manifest()`: `if not documents and unexpected:` prints `Error: no doc indexed and <k> of <n> skipped with an unexpected error; index not written` as the last stderr line and exits 1. It sits before both the index write and the issues-file block.
- The summary label is now `  Files skipped: <N>`. `  Documents indexed: <N>` is unchanged.
- CHECK 4 in the corpus gate now covers:
  - `hookroot-systemic`, which starts with a one-document index (non-vacuity check). Y1/Y2 shadow PyYAML and P1/P2 plant a broken keywords pattern, each run through the generator and then the regen hook.
  - An in-process `gen_backstop_probe`: all docs raise, then one survivor.
- Self-test cases S15 and S16. The summary line and comparison now expect 16. The header says S1-S16. The PHASE 27 LINT SLOT is intact.

## Task Commits

1. **Task 1 (tracer): pre-flight.** `2268b9c4` (fix)
2. **Task 2: backstop + label.** `472ae7b0` (fix)
3. **Task 3: gate CHECK 4 sub-checks + S15/S16.** `2c919ca1` (test)

**Plan metadata:** recorded in the docs commit that follows this SUMMARY.

A concurrent session committed `120f1676` (O-ParametricEQ dynamic-eq) between Task 2 and Task 3. It touches none of this plan's paths, but the measured `commits: 4` includes it.

## RED / GREEN Evidence

**Task 1 RED (HEAD 4244f71c):**
- V1: `r0=0 n0=2 r1=0 g1=1 s1=2 u1=1 r2=0 g2=1 u2=1`. With yaml shadowed, both docs became `unexpected error: ModuleNotFoundError` skips, the index was wiped, the generator exited 0 and the hook exited 0.
- V2: `r0=0 bad=3 rh=0 gh=1`. The pattern defect gave PatternError skips, the type defect UnknownType and the minLength defect TypeError. All three exited 0 with an empty index.

**Task 1 GREEN:**
- V1: `r0=0 n0=2 r1=1 g1=0 s1=0 u1=0 r2=2 g2=0 u2=0`
- V2: `r0=0 bad=0 rh=2 gh=0`. Each defect exits 1 with `Cannot use schema at`, and check_schema rejects all three.
- V3: `88 documents match the working-tree index`, `rc=0 m=0 e=0`
- V4: passthrough test and corpus gate both exit 0

**Tracer gate:** end-of-phase mode with an automated-only verify, so the verify was re-run and passed. Tracer verified end to end, then expansion continued.

**Task 2 RED (after Task 1):**
- V1: AssertionError on `'  Files skipped: 1'`. The old `Files skipped (invalid frontmatter): 1` label was still printed.
- V2: `ra=0 rb=0 i=0 n=1`. This is the empty edge, and it was already passing.
- V3: `rc=0 nf=12 ue=89 g=1`. The real-corpus copy wiped its index with exit 0.

**Task 2 GREEN:**
- V1: `backstop edges ok`
- V2: `ra=0 rb=0 i=0 n=1`
- V3: `rc=1 nf=12 ue=89 g=0`, last line `Error: no doc indexed and 89 of 101 skipped with an unexpected error; index not written`
- Corpus gate: exit 0. Ordering awk: exit 0.

**Task 3:**
- V1: exit 0, no CHECK label on stderr
- V2: `rc=0 caught=16 bad=0`, sha256 of the real tooling, hooks, index, schema, baseline and fixtures unchanged
- V3 (ordering): exit 0
- V4 (post-commit default run + `git diff --quiet` on research, .claude/scripts, .claude/hooks and the schema): exit 0

**Adjacency spot-check:**
- With S15 applied by hand and yaml shadowed, the generator exits 1 via the backstop (`2 of 2 ... index not written`) and the index is unchanged, but there is no `PyYAML is required` line. Only the pre-flight needle catches S15, as the plan intended.

## Default Gate PASS Line

```
[check-research-corpus] PASS — 101 research docs, baseline 13, 88 indexed, 17 excluded.
```
Same as before the plan (101 / 13 / 88 / 17).

## Self-Test Report (16 of 16, 89 s)

```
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
S12 CHECK 2 (validator fixtures): caught
S13 CHECK 4 (skip-and-report): caught
S14 CHECK 4 (skip-and-report): caught
S15 CHECK 4 (skip-and-report): caught
S16 CHECK 4 (skip-and-report): caught
[check-research-corpus] self-test: 16 of 16 mutations caught, positive control passed, 89 s.
[check-research-corpus] SELF-TEST PASS — every CHECK can fail.
```

## Plan-Level Verification

- `test-schema-passthrough.sh`: exit 0. `test-verify-freshness.sh`: exit 0.
- `git diff --quiet -- .claude/scripts/research_frontmatter.py .claude/hooks .claude/resource-index.schema.json .claude/settings.json`: exit 0.
- Each 26-09 commit touches exactly its task file. `.claude/resource-index.json` and `.claude/frontmatter-issues.txt` are in none of them.
- All acceptance greps for Tasks 1-3 match their expected counts. The S4/S5/S6/S13 tokens are still unique, and S15/S16 tokens occur once each. There is no `PatternError`, no `SchemaError` and no `export PYTHONPATH`.

## TDD Gate Compliance

Task 2 is `tdd="true"` inside an `execute` plan, not a `type: tdd` plan. As the plan instructs, RED was shown by running the plan's own verify commands against the committed Task 1 state (output above), and each task was committed once (`fix`). There is no separate `test(...)` RED commit, because the persistent tests for this behaviour land in Task 3's gate commit `2c919ca1`.

## Files Created/Modified

- `.claude/scripts/generate-resource-index.py`: adds `first_line()` and `preflight()`, the `load_schema()` call site, the backstop, the label fix, and two docstring sentences
- `.claude/scripts/check-research-corpus.sh`: adds the CHECK 4 systemic sub-checks, the backstop probe, header text, S15/S16, and the 16-count

## Decisions Made

- The backstop rule is widened to "nothing indexed AND any unexpected skip", as the plan specified. Measured on the real-corpus copy: 12 no-frontmatter skips and 89 unexpected.
- `index_sum()` falls back to the string `missing`, so a missing index fails the comparison instead of tripping `set -e`.

## Deviations from Plan

None. The plan was executed as written.

## Issues Encountered

None. A concurrent session committed `120f1676` mid-plan. Path-scoped commits kept it separate.

## User Setup Required

None. No external service configuration is required.

## Next Phase Readiness / Downstream Notes

1. Phase 27's lint self-test case becomes **S17**, with an expected total of **17**. This replaces S16 in 26-VERIFICATION.md and S15 in 26-08-SUMMARY.
2. 26-SECURITY.md: T-26-31 can close on this plan's evidence. T-26-35..38 are new rows. Refresh with `/gsd-secure-phase 26`.
3. 26-VALIDATION.md needs rows for 26-09-01..03 and negative controls S15-S16. Add them with `/gsd-validate-phase 26`.
4. 26-REVIEW-DISPOSITION.md: CR-03 is fixed for the generator and regen-hook path. The validator pre-flight was not implemented and needs a human decision. IN-06 (generator never checks PyYAML) is now covered by the pre-flight.
5. These flagged assumptions need a human decision:
   - the validator pre-flight
   - partial systemic failure: at least one doc indexes, so the index shrinks and the run still exits 0
   - the two items carried over from 26-08 (no validator catch-all, and the regen hook's outer `except` exits 0)

## Self-Check: PASSED

- FOUND: .claude/scripts/generate-resource-index.py
- FOUND: .claude/scripts/check-research-corpus.sh
- FOUND: 2268b9c4, 472ae7b0, 2c919ca1 (all ancestors of HEAD)

---
*Phase: 26-index-discovery-repair*
*Completed: 2026-11-18*
