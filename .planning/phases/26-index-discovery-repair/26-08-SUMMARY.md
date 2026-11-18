---
phase: 26-index-discovery-repair
plan: 08
subsystem: tooling
tags: [research-index, frontmatter, pyyaml, hooks, corpus-gate, gap-closure]
gap_closure: true

requires:
  - phase: 26-index-discovery-repair (26-07)
    provides: "check-research-corpus.sh CHECKs 1-9 and --self-test S0-S11"
provides:
  - "parse_frontmatter_text() reports ValueError/TypeError/RecursionError as 'invalid YAML value: <Type>: <first line>'"
  - "read_entry() per-doc catch-all: 'unexpected error: <Type>: <first line>'"
  - "regenerate-manifest.py exits 2 with a may-be-stale warning when the generator exits non-zero"
  - "Negative fixture .claude/scripts/fixtures/research/invalid-date.md (created: 2026-02-30)"
  - "Corpus gate CHECK 2 / CHECK 4 impossible-date, per-doc exception and regen-hook coverage; self-test S12-S14 (total 14)"
affects: [phase-27-lint-self-test, 26-SECURITY T-26-04, 26-VALIDATION]

actuals:
  tokens: 3400
  tasks: 3
  commits: 3
plan_head_before: b56e7981a4c3e20615fcb19825fe0de910ce5f34
plan_head_after: 9f6dcc3c54f771bae56069da99865568988c8d9f

tech-stack:
  added: []
  patterns:
    - "Shared-parser root-cause fix: one except clause closes generator, validator and regen hook together"
    - "Per-doc catch-all with a distinct 'unexpected error:' prefix so it never reads like a frontmatter defect"
    - "Gate needles on version-stable prefixes ('invalid YAML value: ValueError'), never interpreter message text"
    - "Temp hook root (build_hook_root) under $WORK: copied hooks derive their root from __file__"

key-files:
  created:
    - .claude/scripts/fixtures/research/invalid-date.md
  modified:
    - .claude/scripts/research_frontmatter.py
    - .claude/scripts/generate-resource-index.py
    - .claude/hooks/regenerate-manifest.py
    - .claude/scripts/check-research-corpus.sh

key-decisions:
  - "Regen hook exits 2 only on a non-zero generator exit. Exit 2 on skipped docs (STACK.md suggestion) not adopted: the 13 baseline docs would make every research edit exit 2."
  - "CR-01 fixed once in the shared parser; validator source unchanged and gets no catch-all of its own (flagged for a human)."

patterns-established:
  - "A new parser reason form is single-line (first line of the exception message) so frontmatter-issues.txt keeps one dated line per skipped doc"

requirements-completed: [TOOL-01, TOOL-03, TOOL-09]

coverage:
  - id: D1
    description: "Impossible frontmatter date is skipped and named by the generator; index still written"
    requirement: TOOL-01
    verification:
      - kind: integration
        ref: "bash .claude/scripts/check-research-corpus.sh (CHECK 4 impossible-date skip + read_entry probe)"
        status: pass
      - kind: other
        ref: "bash .claude/scripts/check-research-corpus.sh --self-test (S12, S13)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Validator exits 2 with a named 'invalid YAML value: ValueError' error in CLI, multi-path CLI and hook mode"
    requirement: TOOL-03
    verification:
      - kind: integration
        ref: "bash .claude/scripts/check-research-corpus.sh (CHECK 2 impossible-date sub-checks a-c)"
        status: pass
    human_judgment: false
  - id: D3
    description: "Regen hook surfaces a failing generator (warning + exit 2); silent exit 0 on success and out-of-root"
    requirement: TOOL-01
    verification:
      - kind: integration
        ref: "bash .claude/scripts/check-research-corpus.sh (CHECK 4 regen hook runs 1-3); self-test S14"
        status: pass
    human_judgment: false
  - id: D4
    description: "Corpus gate self-test proves the three fixes can go red (14 of 14)"
    requirement: TOOL-09
    verification:
      - kind: other
        ref: "bash .claude/scripts/check-research-corpus.sh --self-test"
        status: pass
    human_judgment: false

duration: 6min
completed: 2026-11-17
status: complete
---

# Phase 26 Plan 08: Impossible-Date Gap Closure Summary

**One `except (ValueError, TypeError, RecursionError)` clause in the shared frontmatter parser, a per-doc catch-all in `read_entry()`, and an exit-2 failure branch in the regen hook close CR-01 and WR-04. The corpus gate now covers all three, and its self-test catches 14 of 14 mutations.**

## Performance

- **Duration:** about 6 min
- **Started:** 2026-11-18T00:14:24Z
- **Completed:** 2026-11-18T00:20Z
- **Tasks:** 3 of 3
- **Files modified:** 5 (1 created, 4 modified)

## Accomplishments

- Gap 1 (TOOL-01): a doc dated `created: 2026-02-30` is now skipped with `Warning: skipped research/<doc>: invalid YAML value: ValueError: ...`. The generator exits 0 and writes the index with every other doc. The verifier's reproduction (rank-b plus rank-a dated 2026-02-30) indexes only `research/rank-b-plugin-tagged.md`.
- Gap 2 (TOOL-03): the validator exits 2 with `FRONTMATTER ERROR [...]: invalid YAML value: ValueError: ...` in CLI and hook mode. In a multi-path CLI call it carries on past the bad doc (4 errors for `invalid-date.md` + `invalid-multi.md`). The validator source has no diff.
- Gap 3 (26-01 prohibition / WR-04): when the generator exits non-zero, the regen hook writes `Warning: regenerate-manifest: generator exited <N>; .claude/resource-index.json may be stale`, adds the generator's last 5 stderr lines and exits 2. It still exits 0 after a successful regeneration (baseline skips included) and for any path outside `<root>/research/`.
- TOOL-09: CHECK 2 and CHECK 4 cover the impossible date, a `read_entry` exception probe and the three regen-hook paths. Self-test S12, S13 and S14 each turn their CHECK red.

## Task Commits

1. **Task 1 (tracer): fixture, parser clause, per-doc catch-all**: `8910562b` (fix)
2. **Task 2: regen hook exits 2 on generator failure**: `03a137eb` (fix)
3. **Task 3: corpus gate CHECK 2/4 coverage + self-test S12-S14**: `9f6dcc3c` (test)

## RED / GREEN evidence

**Task 1 RED** (only the fixture written, at `b56e7981`). The generator ran with `--root` on a temp copy of `research/` plus `invalid-date.md`: **rc 1**, traceback ending `ValueError: day 30 must be in range 1..28 for month 2 in year 2026`, and the temp `.claude/` was left empty (no index, no issues file). Validator CLI on the fixture: **rc 1** with the same traceback.

**Task 1 GREEN** (all 7 plan verifies passed: V1-V7):
- V1, verifier reproduction: rc 0, `Warning: skipped research/bad-date.md: invalid YAML value: ValueError: day 30 must be in range 1..28 for month 2 in year 2026`, index holds exactly `research/rank-b-plugin-tagged.md`.
- V2, parser edges: `2026-02-28` and `2024-02-29` parse. `2026-02-29` gives `day 29 must be in range 1..28 ...`, `2026-02-30` gives `day 30 ...` and `2026-13-01` gives `month must be in 1..12, not 13`, each as a single-line `invalid YAML value: ValueError: ...`. 5000 nested brackets give `invalid YAML value: RecursionError: maximum recursion depth exceeded`.
- V3, adjacency: with the fixture beside the real corpus the documents array equals the control run's, and the fixture is not in it.
- V4, ordering: two runs 1 s apart are byte-identical (index + issues). Issues lines are `[YYYY-MM-DD] `-prefixed, sorted, and include the fixture.
- V5: validator CLI on [invalid-date, invalid-multi] gives rc 2 and 4 FRONTMATTER ERROR lines.
- V6: hook mode on an in-root temp copy gives rc 2 and `invalid YAML value: ValueError`.
- V7: `test-schema-passthrough.sh` and the corpus gate both rc 0.
- Tracer feedback gate: interactive mode, `human_verify_mode` at its end-of-phase default, automated-only verify. All of V1-V7 were re-run after the commit and passed, so the plan expanded with no checkpoint.

**Task 2 RED** (Task 1 committed, hook unchanged): plan V1 printed `r1=0 i1=0 g1=0 r2=0 g2=1 r3=0 s3=0`. With the generator failing (schema removed), the hook exited **0** with no warning: the WR-04 state.

**Task 2 GREEN:** `r1=0 i1=0 g1=0 r2=2 g2=0 r3=0 s3=0`. Run 2's stderr is the may-be-stale warning followed by the generator's `Error: Cannot load schema ...` line. Real tree, baseline doc `wavetable-synthesis-3d-geometry.md`: rc 0, skip line forwarded, no `may be stale`. Backstop probe (stub generator exits 3 with empty stderr): rc 2 with `generator exited 3; .claude/resource-index.json may be stale`.

## Corpus gate

Default run before the plan and after it, identical:

```
[check-research-corpus] PASS — 101 research docs, baseline 13, 88 indexed, 17 excluded.
```

Default run after Task 3: rc 0, no `CHECK <n>` label on stderr (only the 13 baseline skip lines and the stale-resource warnings).

`--self-test` (rc 0, wall clock 70.6 s; the script reports 71 s):

```
[check-research-corpus] self-test root: /private/var/folders/.../T/tmp.DDLDiREC6H (never /Users/.../VST-development)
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
[check-research-corpus] self-test: 14 of 14 mutations caught, positive control passed, 71 s.
[check-research-corpus] SELF-TEST PASS — every CHECK can fail.
```

Plan verify: `rc=0 caught=14 bad=0`. The sha256 of the real scripts, hooks, index, baseline and fixtures was the same before and after the self-test, so no mutation leaked. The post-commit default run passed, and `git diff --quiet -- research .claude/scripts .claude/hooks` exited 0.

Adjacent regression checks: `test-schema-passthrough.sh` and `test-verify-freshness.sh` both rc 0. `git diff --quiet -- .claude/hooks/validators/validate-research-frontmatter.py .claude/settings.json` exited 0.

## Files Created/Modified

- `.claude/scripts/fixtures/research/invalid-date.md`: new negative fixture whose only defect is `created: 2026-02-30`. With that one line set to 2026-02-28 it passes the schema.
- `.claude/scripts/research_frontmatter.py`: new `except (ValueError, TypeError, RecursionError) as e:` branch and docstring reason list.
- `.claude/scripts/generate-resource-index.py`: `read_entry()` per-doc `except Exception as e:` returns `unexpected error: ...`. Module docstring updated.
- `.claude/hooks/regenerate-manifest.py`: `if proc.returncode != 0:` branch (warning, 5-line stderr tail, `sys.exit(2)`). Docstring no longer promises an exit 0 in every case.
- `.claude/scripts/check-research-corpus.sh`: `REGEN_HOOK`, preconditions, `build_tree` copy, `build_hook_root`, CHECK 2 (a)-(c), CHECK 4 impossible-date skip / exception probe / regen runs 1-3, S12-S14, total 14, header text. The PHASE 27 LINT SLOT marker is unchanged.

## Decisions Made

- Exit 2 from the regen hook only on a non-zero generator exit (see key-decisions). Exit 2 on skipped docs is not adopted.
- To make Task 2 a single atomic change, the hook was rewritten in one Write call instead of an Edit. The final content matches the plan's edit exactly.

## Deviations from Plan

**1. [TDD process] RED evidence for Task 2 recorded as a shell-verify run, not a separate `test(...)` commit**
- **Found during:** Task 2 (`tdd="true"`)
- **Issue:** The plan sets a single commit per task, and Task 2's test is an inline shell verify. The regression test that persists is the gate coverage that lands in Task 3. No TAP/JUnit/unittest report exists for `gsd_run check tdd-red-evidence` to classify.
- **Fix:** Ran the plan's own V1 before the fix and recorded it above (`r2=0 g2=1`, the WR-04 state), then GREEN after it. The plan's commit messages and order were kept.
- **Impact:** None on the code. RED evidence was assessed by inspection (the target assertion `r2 == 2` failed for the planned reason), not by the classifier.

Otherwise the plan was executed as written.

## Issues Encountered

None. The self-test now takes about 71 s (49 s at plan time), because the default run gains the hook-root sub-checks and 3 more cases.

## Notes for downstream work

1. Phase 27's lint self-test case becomes **S15**, not S12 as 26-07-SUMMARY says, and the expected total becomes **15**.
2. The 26-01 truth "regenerate-manifest.py ... always exits 0" no longer holds: the hook now exits 2 on a generator failure. 26-SECURITY.md row T-26-04 cites the old exit-0 evidence. Refresh it via `/gsd-secure-phase 26`.
3. 26-VALIDATION.md needs rows for 26-08-01..03 and negative controls S12-S14, via `/gsd-validate-phase 26`.
4. Two flagged assumptions still need a human decision:
   - (a) `validate_file()` has no catch-all of its own, so an exception class outside ValueError/TypeError/RecursionError would still exit 1 in hook mode.
   - (b) The regen hook's outer `except Exception` path (the hook itself failing) still warns and exits 0.
5. Every other 26-REVIEW finding (CR-02, WR-01..03, WR-05, WR-06, IN-01..07) is still open.

## User Setup Required

None.

## Next Phase Readiness

All three gaps in 26-VERIFICATION.md have code and gate coverage. Phase 26 is ready for re-verification.

## Self-Check: PASSED

- FOUND: .claude/scripts/fixtures/research/invalid-date.md (tracked; `research/invalid-date.md` not tracked)
- FOUND: 8910562b, 03a137eb, 9f6dcc3c (ancestors of HEAD)
- Commit count measured from the ledger: 3 (`b56e7981..9f6dcc3c`)

---
*Phase: 26-index-discovery-repair*
*Completed: 2026-11-17*
