---
phase: 26-index-discovery-repair
verified: 2026-11-18T00:50:00Z
status: gaps_found
score: 8/9 must-haves verified
covered_files:
  - .claude/hooks/regenerate-manifest.py
  - .claude/hooks/validators/validate-research-frontmatter.py
  - .claude/resource-index.json
  - .claude/resource-index.schema.json
  - .claude/scripts/check-research-corpus.sh
  - .claude/scripts/discover-resources.py
  - .claude/scripts/fixtures/research-validator-baseline.txt
  - .claude/scripts/fixtures/research/invalid-date.md
  - .claude/scripts/generate-resource-index.py
  - .claude/scripts/inject-context.py
  - .claude/scripts/research_frontmatter.py
  - .claude/scripts/tests/test-schema-passthrough.sh
  - .claude/scripts/tests/test-verify-freshness.sh
  - .claude/scripts/verify-freshness.py
  - .planning/phases/26-index-discovery-repair/26-01-PLAN.md
  - .planning/phases/26-index-discovery-repair/26-01-SUMMARY.md
  - .planning/phases/26-index-discovery-repair/26-02-PLAN.md
  - .planning/phases/26-index-discovery-repair/26-02-SUMMARY.md
  - .planning/phases/26-index-discovery-repair/26-03-PLAN.md
  - .planning/phases/26-index-discovery-repair/26-03-SUMMARY.md
  - .planning/phases/26-index-discovery-repair/26-04-PLAN.md
  - .planning/phases/26-index-discovery-repair/26-04-SUMMARY.md
  - .planning/phases/26-index-discovery-repair/26-05-PLAN.md
  - .planning/phases/26-index-discovery-repair/26-05-SUMMARY.md
  - .planning/phases/26-index-discovery-repair/26-06-PLAN.md
  - .planning/phases/26-index-discovery-repair/26-06-SUMMARY.md
  - .planning/phases/26-index-discovery-repair/26-07-PLAN.md
  - .planning/phases/26-index-discovery-repair/26-07-SUMMARY.md
  - .planning/phases/26-index-discovery-repair/26-08-PLAN.md
  - .planning/phases/26-index-discovery-repair/26-08-SUMMARY.md
covered_digest: "v4:sha256:0adc7e9065e93df48cab5de465baad30d978abd1ecf659ef9bbe63d21a28878e"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: gaps_found
  previous_score: 5/7
  gaps_closed:
    - "Generator skips and reports an impossible-date doc instead of aborting (TOOL-01)"
    - "Validator exits 2 with a named error on an impossible-date doc, CLI and hook mode (TOOL-03)"
    - "Regen hook exits 2 with a may-be-stale warning when the generator exits non-zero (WR-04)"
  gaps_remaining:
    - "Prohibition (26-01 / 26-08): a failure that hits every doc is now swallowed as an empty index with exit 0 (review CR-03, introduced by 26-08)"
  regressions:
    - "26-08's per-doc catch-all made a systemic failure worse than before the plan: it used to crash and leave the old index in place, it now replaces the index with documents [] and exits 0"
gaps:
  - truth: "Prohibition (26-01, restated in 26-08): MUST NOT swallow a generation failure silently; the per-doc catch-all MUST NOT hide a systemic failure as a silently shrunken or empty index"
    status: failed
    reason: "Reproduced on temp roots, real tree untouched. With a good 2-doc index, shadowing `yaml` with a module that raises ImportError makes generate-resource-index.py print 'skipped ...: unexpected error: ImportError' for every doc, replace the index with 0 documents, and exit 0. The regen hook on the same root exits 0 and shows Claude nothing, so the exit-2 branch added in 26-08 never fires. A schema pattern defect (`^[a-z0-9-+$`) gives the same result: PatternError per doc, index with 0 documents, exit 0. Before 26-08 (generator at b56e7981) the same yaml-missing run crashed with exit 1 and left the 2-doc index in place, which the new hook branch would have reported. The plan's stated mitigation (the 'unexpected error:' prefix, plus CHECK 3's count equality) only helps when someone runs the gate by hand. On the live PostToolUse path the index is wiped and discovery returns nothing, which is the 2026-08-20 freeze mode the phase exists to end. No self-test case covers this path (S13 removes the catch-all, it does not make every doc fail)."
    artifacts:
      - path: ".claude/scripts/generate-resource-index.py"
        issue: "read_entry() catch-all (lines 67-70) swallows ImportError and schema exceptions that raise for every doc; generate_manifest() has no 'every doc failed unexpectedly' backstop, so write_index() replaces the good index; load_schema() checks jsonschema but not PyYAML and does not compile the schema's patterns"
      - path: ".claude/hooks/regenerate-manifest.py"
        issue: "Only reacts to a non-zero generator exit; a wiped index with exit 0 passes silently"
    missing:
      - "Pre-flight in generate-resource-index.load_schema(): import yaml as well as jsonschema, run Draft202012Validator.check_schema() and one entry_errors() call, and exit 1 on any failure (review CR-03 fix)"
      - "Backstop in generate_manifest(): if every doc was skipped with 'unexpected error:', exit 1 without writing the index"
      - "Rename the summary label 'Files skipped (invalid frontmatter)' to 'Files skipped'"
      - "Self-test case (yaml shadowed via PYTHONPATH, or a broken schema pattern) asserting generator exit != 0, regen hook exit 2 and an unchanged index; Phase 27's lint case then becomes S16"
deferred: []
advisory: []
---

# Phase 26: Index and Discovery Repair Verification Report

**Phase Goal:** Stage agents receive research again. The index rebuilds completely, discovery and injection return ranked results without crashing, and known-wrong docs are fenced off before injection switches back on.
**Verified:** 2026-11-18T00:50:00Z
**Status:** gaps_found
**Re-verification:** Yes, after gap-closure plan 26-08

## Summary

Plan 26-08 closed the three gaps from the previous report. I reproduced each on temp roots and each now behaves as required. The headline outcome still holds: injection returns 12.5 KB of research, all 17 Category 1 docs are fenced, the index holds 88 docs, the gate passes, and the self-test catches 14 of 14 mutations.

One new defect, reproduced, came with 26-08 (code review CR-03). The per-doc `except Exception` that fixed the impossible-date crash also catches failures that hit every doc. When PyYAML is unavailable or the schema has a bad pattern, the generator now replaces the good index with `documents: []` and exits 0. The regen hook's new exit-2 branch keys on a non-zero generator exit, so it never fires. Before 26-08 the same condition crashed and left the old index in place. This is the "swallowed generation failure" that the 26-01 prohibition, and 26-08's own second prohibition, forbid. I do not accept the plan's claim that it is resolved: the only mitigation is the gate, which runs when someone invokes it, not on the edit path. The fix is small and the review gives it.

## Goal Achievement

### Observable Truths

| # | Truth (source) | Status | Evidence |
|---|----------------|--------|----------|
| 1 | SC1: `inject-context.py --stage 2 --agent dsp-agent --plugin O-ParametricEQ` exits 0 with non-empty `<research_context>` and no "failed"; `discover-resources.py --stage 2 --role dsp` has no KeyError; ranking is deterministic | VERIFIED (regression check) | Re-ran: inject rc 0, 12,583 bytes, one `<research_context>`, 0 "failed" lines on stderr. Discovery rc 0, 0 Tracebacks. `discover-resources.py` and `inject-context.py` have no commits after 26-06. Gate CHECK 6, 8 and 9 pass. |
| 2 | SC2: all 17 Category 1 docs carry `status: needs-fix`; none appears in discovery output | VERIFIED (regression check) | 17 files with `status: needs-fix`; index shows 88 docs, 17 needs-fix. Swept discovery at stages 0-4 by 4 roles, threshold 0, max 500: 0 of the 17 paths appear in output. Gate CHECK 7 passes. |
| 3 | SC3 (real tree): indexed count equals indexable docs; no-op regeneration is byte-identical | VERIFIED | Gate: 101 docs, baseline 13, 88 indexed, 17 excluded. md5 of `.claude/resource-index.json` identical before and after the gate and self-test (6ba4c064...). `git status` clean for `research/`, the index and the issues file. |
| 4 | SC3 (invalid doc, previous gap 1): with a doc dated `2026-02-30` present, the generator skips it, names it on stderr and still writes the index | VERIFIED (gap closed) | Temp root with one good doc and one copy dated `2026-02-30`: `Warning: skipped research/bad-date.md: invalid YAML value: ValueError: day 30 must be in range 1..28 for month 2 in year 2026`, rc 0, index holds exactly `research/rank-b-plugin-tagged.md`, issues file has one dated line. The previous report reproduced rc 1 and no index on this exact input. |
| 5 | SC4 (contract): schema 1.1.0 is the validator's only contract; new fields and domains accepted and passed through | VERIFIED (regression check) | `test-schema-passthrough.sh` rc 0. Schema, validator and fixtures have no change in 26-08. |
| 6 | SC4 / TOOL-03 (exit 2, previous gap 2): validator exits 2 so errors reach Claude, including for an impossible date | VERIFIED (gap closed) | CLI on `invalid-date.md` plus `invalid-multi.md`: rc 2, 4 `FRONTMATTER ERROR` lines (1 invalid-value plus 3 domain/keyword/summary), so the run continues past the bad doc. Hook mode on an in-root temp copy: rc 2, `invalid YAML value: ValueError`. CLI on the temp copy: rc 2. |
| 7 | SC5: `verify-freshness.py` reports 8.0.15 from `.github/juce-version.txt`; `--all` refuses; one corpus command exits 0 on the tree and non-zero when any check is broken | VERIFIED | `--check` prints `JUCE pin: 8.0.15 (.github/juce-version.txt)`. `--all` prints the refusal, rc 1. `test-verify-freshness.sh` rc 0. Gate rc 0. `--self-test` rc 0: S0 pass, S1-S14 all caught, 14 of 14, 70 s. Index md5 unchanged afterwards. |
| 8 | Previous gap 3: when the generator exits non-zero, the regen hook warns and exits 2; it stays quiet and 0 otherwise | VERIFIED (gap closed) | Temp hook root: schema removed gives `generator exited 1; ... may be stale` plus the generator's error line, rc 2. A stub generator exiting 3 with empty stderr gives `generator exited 3 ... may be stale`, rc 2. Successful run with a skipped doc: skip line forwarded, rc 0. Path outside `<root>/research/`: no output, rc 0. |
| 9 | Prohibition (26-01, restated in 26-08): a generation failure is not swallowed silently, and the per-doc catch-all does not hide a systemic failure as an empty index | FAILED | See gap above. Reproduced: yaml missing gives 2 `unexpected error: ImportError` skip lines, index replaced with 0 documents (was 2), generator rc 0; regen hook rc 0 with only the forwarded skip line, which Claude does not see on exit 0. Bad schema pattern gives the same wipe, rc 0. Pre-26-08 generator (b56e7981) on the same yaml-missing input: traceback, exit 1, index still 2 documents. |

**Score:** 8/9 truths verified (0 present, behavior-unverified)

### Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `.claude/scripts/research_frontmatter.py` | Parser reports ValueError/TypeError/RecursionError as `invalid YAML value: ...` | VERIFIED | Clause at lines 66-68, `yaml.safe_load` kept. Imported by generator, validator and regen hook. |
| `.claude/scripts/generate-resource-index.py` | Per-doc skip-and-report, `--root`, no-op regeneration | PARTIAL | Correct for per-doc defects. No guard against a failure that hits every doc (gap). |
| `.claude/hooks/validators/validate-research-frontmatter.py` | Schema-driven, exit 2 | VERIFIED | Unchanged in 26-08; exit 2 on the impossible date via the shared parser. |
| `.claude/hooks/regenerate-manifest.py` | Root-scoped; exit 2 on generator failure | VERIFIED | Branch at lines 59-67; exactly the contract. Limited to non-zero generator exits (see gap). |
| `.claude/scripts/fixtures/research/invalid-date.md` | Negative fixture, `created: 2026-02-30` | VERIFIED | Tracked, outside `research/`, used by CHECK 2 and CHECK 4. |
| `.claude/scripts/check-research-corpus.sh` | CHECKs 1-9, self-test S0-S14 | VERIFIED | Gate rc 0; self-test 14 of 14. No case for a systemic per-doc failure. |
| `.claude/resource-index.schema.json`, `discover-resources.py`, `inject-context.py`, `verify-freshness.py`, test scripts, baseline | As in the previous report | VERIFIED | No change in 26-08; regression checks above pass. |

### Key Link Verification

| From | To | Via | Status | Details |
|------|----|-----|--------|---------|
| validator, generator, regen hook | `research_frontmatter.py` | import | WIRED | Same shared parser; one clause fixed all three. |
| `regenerate-manifest.py` | `generate-resource-index.py` | subprocess, `returncode != 0` | WIRED for crashes; PARTIAL for wipes | Reacts only to non-zero exit; a wiped index with exit 0 passes. |
| `check-research-corpus.sh` | `invalid-date.md`, `regenerate-manifest.py` | CHECK 2, CHECK 4, S12-S14 | WIRED | 14 of 14 caught. |
| `discover-resources.py` STATUS_EXCLUDE | `inject-context.py` | module import | WIRED | Second fence unchanged. |
| `verify-freshness.py` | `.github/juce-version.txt` | `read_juce_pin()` | WIRED | Live output 8.0.15. |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
|----------|---------------|--------|--------------------|--------|
| `inject-context.py` output | doc text | index entries, then `research/*.md` | Yes, 12.5 KB | FLOWING |
| `discover-resources.py` output | scored results | `.claude/resource-index.json` (88 docs) | Yes | FLOWING |
| `resource-index.json` | documents | `research/**/*.md` frontmatter via generator | Yes, byte-identical regeneration | FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|----------|---------|--------|--------|
| Impossible date skipped, index written | generator `--root` on temp root with `2026-02-30` doc | rc 0, 1 doc indexed, skip named | PASS |
| Validator exit 2 on impossible date, multi-path | validator CLI on `invalid-date.md` + `invalid-multi.md` | rc 2, 4 errors | PASS |
| Validator hook mode | stdin payload to the validator copied into a temp root | rc 2, named error | PASS |
| Regen hook on generator failure | schema removed; stub generator exit 3 with empty stderr | rc 2, may-be-stale warning both times | PASS |
| Regen hook quiet cases | success with skipped doc; out-of-root path | rc 0; rc 0 and no output | PASS |
| Corpus gate | `bash .claude/scripts/check-research-corpus.sh` | rc 0, 101/13/88/17 | PASS |
| Gate self-test | `--self-test` | rc 0, 14 of 14, 70 s | PASS |
| TOOL-04, TOOL-06 tests | both test scripts | rc 0 | PASS |
| TOOL-02 smoke | `inject-context.py --stage 2 --agent dsp-agent --plugin O-ParametricEQ` | rc 0, 12,583 bytes, no "failed" | PASS |
| Systemic failure keeps old index (CR-03) | yaml shadowed on a temp root with a good 2-doc index | rc 0, index 0 documents, hook rc 0 | FAIL |
| Schema-defect variant (CR-03) | bad `pattern` in a temp schema | rc 0, 2 skipped as PatternError, index 0 documents | FAIL |

### Probe Execution

The phase declares no `probe-*.sh`. The corpus gate and its self-test are the acceptance command and were run above. SKIPPED (none declared).

### Requirements Coverage

Every ID in the PLAN frontmatter (union: TOOL-01, 02, 03, 04, 05, 06, 07, 09) is accounted for. TOOL-08 is mapped to Phase 27 in REQUIREMENTS.md and not claimed here. No orphans.

| Requirement | Source Plan | Description | Status | Evidence |
|-------------|-------------|-------------|--------|----------|
| TOOL-01 | 26-01, 26-03, 26-08 | Generator skips and reports invalid docs instead of aborting; indexed count == indexable | SATISFIED for the requirement text | Truths 3 and 4. Per-doc defects, impossible dates included, no longer abort. The CR-03 wipe is a separate failure class, tracked under the prohibition gap. |
| TOOL-02 | 26-05, 26-06 | Discovery and injection never crash on missing optional fields; smoke test | SATISFIED | Truth 1 |
| TOOL-03 | 26-01, 26-08 | Validator reads schema as single contract and exits 2; hooks only on `<root>/research/` | SATISFIED | Truths 5 and 6. A broken schema still gives a validator traceback (exit 1), tracked in CR-03. |
| TOOL-04 | 26-01 | Schema 1.1.0 fields and domains passed through | SATISFIED | Truth 5 |
| TOOL-05 | 26-05, 26-07 | Status-aware and plugin-aware discovery, deterministic tiebreak | SATISFIED | Truths 1-2. The plugin boost is shown on the fixture index; no real doc carries `plugins:` yet (WR-01). |
| TOOL-06 | 26-04 | Pin from `.github/juce-version.txt`; `--all` refuses | SATISFIED | Truth 7 |
| TOOL-07 | 26-02, 26-03, 26-05, 26-07 | 17 Category 1 docs fenced before discovery re-enabled | SATISFIED | Truth 2 |
| TOOL-09 | 26-04, 26-07, 26-08 | One command runs the full corpus check; used as acceptance check | SATISFIED | Truth 7 |

REQUIREMENTS.md currently marks TOOL-01, 03 and 09 Complete and the other five "Gaps Found". The orchestrator owns that table; with the CR-03 gap open I would leave the phase's checkboxes as they stand until it is closed.

### Anti-Patterns Found

No `TBD`, `FIXME` or `XXX` markers in the phase's files. Findings from 26-REVIEW.md weighed against the must-haves:

| File | Pattern | Severity | Impact |
|------|---------|----------|--------|
| `.claude/scripts/generate-resource-index.py:67-75`, `.claude/hooks/regenerate-manifest.py:59` | CR-03: catch-all hides a failure that hits every doc as an empty index, exit 0 (reproduced by me, both causes) | BLOCKER | Violates the carried-forward no-silent-swallow prohibition; regression from 26-08 |
| `.claude/scripts/verify-freshness.py:204-219` | CR-02: regex rewrites lines outside the frontmatter and can drop a frontmatter line (not touched by 26-08; reproduced in the previous pass) | WARNING | Not a must-have: TOOL-06 needs the pin source and `--all` refusal, both verified. Latent: no such doc in the corpus. Fix before the Phase 29 stamping pass. |

### Human Verification Required

None. Every finding above was reproduced and does not need a human to judge.

### Warnings (not gaps against a must-have)

- **CR-02**: see above.
- **WR-01**: unknown frontmatter keys are dropped silently. Four docs (`research/2d-vowel-morph-xy-pad.md`, `O-Contrabass-research-synthesis.md`, `O-Contrabass-drone-and-subharmonics.md`, `O-Formant-deep-research.md`) use `plugin:`, so they never get the plugin boost. Phase 29 is the natural fix, but nothing there names these four docs.
- **WR-02, WR-03, WR-06**: `verify-freshness` exits 0 when nothing was stamped, `--juce-version` is unvalidated, and the hard-coded-literal test skips any line containing `#`.
- **WR-05**: `inject-context.py` exits 1 at import when PyYAML is absent (pre-existing). Note this makes PyYAML loss visible on the injection path, but not on the generator path (CR-03).
- **IN-02**: neither test script is called by the gate. IN-03: the self-test summary prints "positive control passed" unconditionally. IN-05: the index `path` pattern admits `..`.
- **26-08 flagged assumptions, still open**: the validator has no catch-all of its own (an exception class outside ValueError/TypeError/RecursionError would exit 1 in hook mode), and the regen hook's outer `except Exception` path still warns and exits 0. Both are the same family as CR-03 and can be closed in the same pass.
- **Stale audit docs**: 26-SECURITY.md T-26-04 and 26-VALIDATION.md predate the CR-03 finding and still describe the hook and catch-all as closed.

### Gaps Summary

One gap remains, and it is a regression from the fix. The three gaps from the previous report are closed and reproduced as closed: an impossible date is skipped and named, the validator exits 2 in CLI and hook mode, and a crashing generator now reaches Claude through the regen hook's exit 2.

The remaining gap is CR-03. `read_entry()`'s catch-all is right for a defect in one doc and wrong for a failure that raises for every doc (missing PyYAML, a bad schema pattern). Those now end in a wiped index and exit 0, where before 26-08 they crashed and left the old index in place. The regen hook cannot report it, because the generator "succeeded". Claude's discovery then returns nothing until someone reruns the generator by hand.

Suggested closure (one small plan, `/gsd-plan-phase 26 --gaps`):

1. In `generate-resource-index.load_schema()`, import `yaml`, run `Draft202012Validator.check_schema()` and one `entry_errors()` call, and exit 1 on any failure.
2. In `generate_manifest()`, exit 1 without writing if every doc was skipped with `unexpected error:`. Rename the summary label to `Files skipped`.
3. Give the validator the same pre-flight so a broken schema gives exit 2, not a traceback.
4. Add a self-test case (yaml shadowed via `PYTHONPATH`, or a broken schema pattern) asserting generator exit != 0, regen hook exit 2 and an unchanged index.

Optionally fold in CR-02, WR-01 (rename `plugin:` to `plugins:` in the four docs), WR-05 and the two flagged assumptions.

The following requirements are SATISFIED and need no rework: TOOL-01 (text as worded), TOOL-02, TOOL-03, TOOL-04, TOOL-05, TOOL-06, TOOL-07, TOOL-09.

---

_Verified: 2026-11-18T00:50:00Z_
_Verifier: Claude (gsd-verifier)_
