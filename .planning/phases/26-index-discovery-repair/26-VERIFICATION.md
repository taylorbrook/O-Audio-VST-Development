---
phase: 26-index-discovery-repair
verified: 2026-11-18T01:45:00Z
status: passed
score: 9/9 must-haves verified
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
  - .planning/phases/26-index-discovery-repair/26-09-PLAN.md
  - .planning/phases/26-index-discovery-repair/26-09-SUMMARY.md
covered_digest: "v4:sha256:3726590e9d34a46b1f4ad02deead11b4a2327e30b8de35a1262633da00f3aa0b"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: gaps_found
  previous_score: 8/9
  gaps_closed:
    - "Prohibition (26-01 / 26-08 / 26-09): a failure that hits every doc (PyYAML unavailable, a schema defect) is not swallowed as an empty index with exit 0 (review CR-03, threat T-26-31)"
  gaps_remaining: []
  regressions: []
gaps: []
deferred: []
advisory: []
follow_ups:
  - id: CR-04
    severity: warning
    title: "A valid-schema $ref into $defs shrinks the index (88 to 31) with exit 0; the pre-flight probe and backstop do not reach it"
    why_not_a_gap: "Outside the 26-09 must-haves as written (see Truth 9). Not reachable on the current schema."
    suggested_fix: "Root entry_errors() at the full schema so $defs resolve; make the pre-flight probe visit every property (review CR-04 fix text)"
  - id: WR-07
    severity: warning
    title: "Validator has no schema pre-flight: a broken schema gives a traceback and exit 1 in hook mode"
  - id: CR-02
    severity: warning
    title: "verify-freshness regex rewrites lines outside the frontmatter (latent; fix before the Phase 29 stamping pass)"
---

# Phase 26: Index and Discovery Repair Verification Report

**Phase Goal:** Stage agents receive research again. The index rebuilds completely, discovery and injection return ranked results without crashing, and known-wrong docs are fenced off before injection switches back on.
**Verified:** 2026-11-18T01:45:00Z
**Status:** passed
**Re-verification:** Yes, after gap-closure plan 26-09 (commits 2268b9c4, 472ae7b0, 2c919ca1)

## Summary

The one open gap is closed. I re-ran the two spot-checks that failed last time, on fresh `mktemp -d` copies, and both now behave as the prohibition requires. The other eight truths show no regression: the corpus gate passes at 101 docs / baseline 13 / 88 indexed / 17 excluded, the self-test catches 16 of 16 mutations, and the real index is byte-identical before and after every run (md5 6ba4c064...).

The fresh code review's new critical, CR-04, is real and I reproduced it. I judge it a non-blocking follow-up, not a gap. The reasoning is under Truth 9. The short form: CR-04 is a different failure class from the one 26-09 promised to stop, the plan's own boundary truth requires exit 0 whenever any doc survives, the plan surfaced exactly this residual as a flagged assumption, and the current schema cannot trigger it.

## Goal Achievement

### Observable Truths

| # | Truth (source) | Status | Evidence |
|---|----------------|--------|----------|
| 1 | SC1: inject smoke exits 0 with non-empty `<research_context>` and no "failed"; discovery has no KeyError; deterministic ranking | VERIFIED (regression check) | Re-ran: inject rc 0, 12,583 bytes, 1 `<research_context>`, 0 "failed" on stderr. Discovery rc 0, 0 Tracebacks. Gate CHECK 6, 8, 9 pass. No commit touched `discover-resources.py` or `inject-context.py` since 26-06. |
| 2 | SC2: all 17 Category 1 docs carry `status: needs-fix`; none appears in discovery output | VERIFIED (regression check) | 17 files with `status: needs-fix`; index 88 docs. Gate CHECK 7 (20 stage x role queries at threshold 0, 17 excluded) passes. `git status` clean for `research/`. |
| 3 | SC3 (real tree): indexed count equals indexable docs; no-op regeneration is byte-identical | VERIFIED | Gate: 101 docs, baseline 13, 88 indexed, 17 excluded. Index md5 6ba4c064... and issues-file md5 2d64827e... identical before the gate and after the gate plus the full self-test. |
| 4 | SC3 (invalid doc): generator skips an impossible-date doc, names it, still writes the index | VERIFIED (regression check) | `invalid-date.md` alone in a temp root: skip named, `Documents indexed: 0`, `Files skipped: 1`, index written, exit 0. Gate CHECK 2 and 4 pass, S12-S14 caught. |
| 5 | SC4: schema 1.1.0 is the validator's only contract; new fields and domains pass through | VERIFIED (regression check) | `test-schema-passthrough.sh` rc 0. Schema, parser, validator unchanged since 26-08 (`git status` clean; last commits 26-08). |
| 6 | SC4 / TOOL-03: validator exits 2 so errors reach Claude, CLI and hook mode | VERIFIED (regression check) | Gate CHECK 2 passes (fixtures incl. impossible date, CLI and hook mode, hook scope). Validator and parser have no diff in 26-09. |
| 7 | SC5: `verify-freshness.py` reports 8.0.15 from the pin file; `--all` refuses; one corpus command exits 0 on the tree, non-zero when any check is broken | VERIFIED | `--check` prints `JUCE pin: 8.0.15 (.github/juce-version.txt)`. `--all` rc 1 with the refusal. `test-verify-freshness.sh` rc 0. Gate rc 0. Self-test: S0 pass, S1-S16 all caught, 16 of 16, 82 s, rc 0. |
| 8 | Regen hook exits 2 with a may-be-stale warning when the generator exits non-zero | VERIFIED (regression check, extended) | Now fires for the CR-03 causes too (Truth 9). Hook unchanged since 26-08. Gate CHECK 4 regen runs pass. |
| 9 | Prohibition (26-01, 26-08, restated in 26-09): the per-doc catch-all MUST NOT hide a systemic failure as a silently shrunken or empty index. A failure that hits every doc exits 1 from the pre-flight; anything else that leaves no doc indexed with an `unexpected error:` skip exits 1 from the backstop; index and issues file stay byte-identical; the regen hook exits 2 | VERIFIED (gap closed) | See below. |

**Score:** 9/9 truths verified (0 present, behavior-unverified)

#### Truth 9 evidence: the previously failing spot-checks, re-run

Scratch root with the tooling copied in and a good 2-doc index (`rank-a`, `rank-b` fixtures). Real tree untouched.

| Stimulus | Generator | Regen hook (same root) | Index afterwards |
|----------|-----------|------------------------|------------------|
| `yaml` shadowed by a module raising `ModuleNotFoundError` (the exact CR-03 case) | rc 1, one line: `Error: PyYAML is required to build the research index: ModuleNotFoundError: ...`, no per-doc skip lines | rc 2: `generator exited 1; .claude/resource-index.json may be stale` plus the PyYAML line | 2 docs, md5 unchanged |
| schema `keywords` pattern `^[a-z0-9-+$` (the other CR-03 case) | rc 1: `Error: Cannot use schema at ...: SchemaError: '^[a-z0-9-+$' is not a 'regex'` | rc 2, same `may be stale` form | 2 docs, md5 unchanged |
| `yaml` shadowed by an empty module (import succeeds, so the pre-flight passes) | both docs skip as `unexpected error: AttributeError`; backstop prints `Error: no doc indexed and 2 of 2 skipped with an unexpected error; index not written`, exit 1 | not run (same exit 1 path) | 2 docs, md5 unchanged |
| per-doc defect only (`invalid-date.md` alone) | rc 0, index written with `documents: []`, no "index not written" line | not applicable | the freeze-prevention prohibition holds |

All four behave exactly as 26-09's truths specify. Before 26-09 the first two gave an empty index and exit 0. Gate CHECK 4's Y1/Y2/P1/P2 sub-checks and the backstop probe pass, and S15 and S16 are caught, so the gate pins both mechanisms.

#### Truth 9 and CR-04: decision on evidence

I reproduced CR-04 in a scratch copy of the real 101-doc corpus with the 88-doc index. I moved `stages.items` into `$defs.Stage` and replaced it with `{"$ref": "#/$defs/Stage"}`.

- `Draft202012Validator.check_schema()` passes. The full-manifest validation of the existing 88-doc index reports 0 errors.
- Generator: rc 0, `Documents indexed: 31`, `Files skipped: 70`; 57 of those are `unexpected error: _WrappedReferencingError: PointerToNowhere: '/$defs/Stage' does not exist within {...}`. The index shrinks from 88 to 31.
- Regen hook on a restored 88-doc index: rc 0, index at 31. Claude sees nothing.
- Validator CLI on a doc with `stages`: traceback, exit 1 (WR-07).
- The corpus gate run inside the same scratch copy exits 1: CHECK 3 reports `31 docs indexed, expected exactly 88`, and CHECK 1, 2 and 9 also go red. So the defect is caught at gate time, not on the live edit path.

The reviewer's mechanics are right. The decision turns on what 26-09 promised. I read the prohibition as written together with the truths that scope it:

1. **The prohibition defines its own scope in the next two sentences.** "A failure that hits every doc (PyYAML unavailable, a schema that fails check_schema) exits 1 from the pre-flight... Anything else that leaves no doc indexed with at least one 'unexpected error:' skip exits 1 from the backstop." CR-04's schema passes `check_schema`, and 31 docs stay indexed. It falls in neither clause.
2. **The plan's boundary truth requires the exit-0 shrunken result.** "One doc raises, the other indexes gives exit 0, an index holding only the surviving doc." The second 26-09 prohibition forbids restoring the single-doc freeze, and the backstop "never fires while any doc is indexed". Reading "silently shrunken" to cover CR-04 would require a threshold or rate heuristic the plan never specified, and would collide with that prohibition and that truth. A literal reading of the headline contradicts the plan's own acceptance criteria.
3. **The plan named this residual in advance.** 26-09-PLAN "Flagged Assumptions" lists "Partial systemic failure: a failure that hits most docs but leaves at least one indexed still writes the shrunken index with exit 0", with the fix (regen hook exit 2 on any `unexpected error:` line) marked outside the gap's `missing:` list and flagged for a human. The 26-09 summary repeats it. The prior report's four `missing:` items are all delivered.
4. **The trigger is not in the tree.** The only `$ref` in `.claude/resource-index.schema.json` is the manifest root's `#/$defs/DocumentEntry`, which resolves because the full schema is loaded there. The corpus has no failing doc on this path (88 of 88 index). Phase 33 plans to add `status` to `required`, not a `$ref` refactor.
5. **The phase goal holds.** "The index rebuilds completely" is true on the real tree, and a no-op regeneration is byte-identical.

So this is outside what Phase 26 promised: a latent trap in the `DocumentEntry`-rooted validator (`research_frontmatter.entry_errors`), not a failed must-have. It is a real defect and I do not call it harmless. It is the one remaining hole in the "schema as the single contract" story. A valid schema refactor makes the generator quietly drop every doc that carries the referencing field, and the live hook path stays silent. The generator's `load_schema()` and `preflight()` docstrings ("exit 1 when ... the schema is unusable") overclaim for this case. If the project reads "silently shrunken" literally rather than as scoped by the plan, this becomes a gap and the fix is small (below). Nothing in the evidence forces that reading.

**Recommended follow-up (one small quick task, before any schema refactor and no later than Phase 27, which adds a lint beside the same code):**
- `research_frontmatter.entry_errors()`: validate with `{"$defs": {**schema["$defs"], "DocumentEntry": definition}, "$ref": "#/$defs/DocumentEntry"}` so `$ref` into `$defs` resolves (CR-04 fix; the reviewer verified it in a scratch copy).
- `preflight()`: probe with an entry that sets every `DocumentEntry` property, so each subschema is walked once.
- Add a gate sub-check that plants the `$defs.Stage` refactor and asserts the doc stays indexed (it would also become a self-test case).
- Give the validator the same pre-flight (WR-07).
- Optionally, make the regen hook exit 2 when the generator's stderr carries any `unexpected error:` line (the plan's own suggested closure for partial failure).

### Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `.claude/scripts/generate-resource-index.py` | Per-doc skip-and-report, `--root`, pre-flight, backstop, `Files skipped` label | VERIFIED | `preflight()` at lines 56-72 called by `return preflight(schema)`; backstop `if not documents and unexpected:` before `index_unchanged` and the issues-file block; label `  Files skipped: <N>`. |
| `.claude/scripts/check-research-corpus.sh` | CHECKs 1-9, self-test S0-S16 | VERIFIED | Gate rc 0; self-test 16 of 16, S0 pass, 82 s. Real tree unchanged. |
| `.claude/hooks/regenerate-manifest.py` | Root-scoped; exit 2 on generator failure | VERIFIED | Unchanged. Now exercised for the pre-flight and backstop exits (Truth 9). |
| `.claude/scripts/research_frontmatter.py`, validator, schema, `discover-resources.py`, `inject-context.py`, `verify-freshness.py`, test scripts, baseline, fixtures | As in the previous report | VERIFIED | No change in 26-09; regression checks pass. |

### Key Link Verification

| From | To | Via | Status | Details |
|------|----|-----|--------|---------|
| `generate-resource-index.py` `load_schema()` | `preflight()` | `return preflight(schema)` | WIRED | Reproduced: PyYAML and schema-defect runs exit 1 before any doc is read (no skip line precedes the error). |
| `generate-resource-index.py` | index write | `if not documents and unexpected:` before `index_unchanged` | WIRED | Empty-yaml-module run exits 1 with the index md5 unchanged. |
| `regenerate-manifest.py` | generator | `returncode != 0` branch | WIRED | Pre-flight and backstop exits reach it: rc 2, `may be stale`. |
| `check-research-corpus.sh` | `hookroot-systemic`, backstop probe, S15, S16 | CHECK 4 | WIRED | 16 of 16 caught. |
| validator, generator, regen hook | `research_frontmatter.py` | import | WIRED | Unchanged. |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
|----------|---------------|--------|--------------------|--------|
| `inject-context.py` output | doc text | index entries, then `research/*.md` | Yes, 12,583 bytes | FLOWING |
| `discover-resources.py` output | scored results | `.claude/resource-index.json` (88 docs) | Yes | FLOWING |
| `resource-index.json` | documents | `research/**/*.md` frontmatter via generator | Yes; no-op regeneration byte-identical | FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|----------|---------|--------|--------|
| yaml missing keeps the index (CR-03 case 1) | generator and regen hook on a temp root, yaml shadowed | gen rc 1, hook rc 2, 2 docs kept | PASS |
| Broken schema pattern keeps the index (CR-03 case 2) | same, bad `pattern` in the temp schema | gen rc 1 `Cannot use schema at`, hook rc 2, 2 docs kept | PASS |
| Backstop with the pre-flight passing | empty `yaml` module | exit 1, `index not written`, index unchanged | PASS |
| Per-doc defect still writes the index | `invalid-date.md` alone | exit 0, `documents: []` | PASS |
| Corpus gate | `bash .claude/scripts/check-research-corpus.sh` | rc 0, 101 / 13 / 88 / 17 | PASS |
| Gate self-test | `--self-test` | rc 0, 16 of 16, 82 s | PASS |
| TOOL-04, TOOL-06 tests | both test scripts | rc 0 | PASS |
| TOOL-02 smoke | `inject-context.py --stage 2 --agent dsp-agent --plugin O-ParametricEQ` | rc 0, 12,583 bytes, no "failed" | PASS |
| TOOL-06 | `verify-freshness.py --check`; `--all` | `JUCE pin: 8.0.15`; `--all` rc 1 | PASS |
| `$ref` into `$defs` (CR-04), real-corpus scratch copy | generator, hook, validator, gate | gen rc 0 with 31 of 88 indexed; hook rc 0; validator traceback; gate rc 1 (CHECK 3: 31 vs 88) | FAIL as a defect; non-blocking (see Truth 9) |

### Probe Execution

The phase declares no `probe-*.sh`. The corpus gate and its self-test are the acceptance command and were run above. SKIPPED (none declared).

### Requirements Coverage

Every ID in the PLAN frontmatter (union: TOOL-01, 02, 03, 04, 05, 06, 07, 09) is accounted for against REQUIREMENTS.md. TOOL-08 is mapped to Phase 27 and not claimed here. No orphans.

| Requirement | Source Plan | Description | Status | Evidence |
|-------------|-------------|-------------|--------|----------|
| TOOL-01 | 26-01, 26-03, 26-08, 26-09 | Generator skips and reports invalid docs instead of aborting; indexed count == indexable | SATISFIED | Truths 3, 4, 9 |
| TOOL-02 | 26-05, 26-06 | Discovery and injection never crash on missing optional fields; smoke test | SATISFIED | Truth 1 |
| TOOL-03 | 26-01, 26-08 | Validator reads the schema as the single contract, exits 2; hooks fire only on `<root>/research/` | SATISFIED | Truths 5, 6. WR-07 (a broken schema gives a validator traceback) is a hardening gap, not in the requirement text. |
| TOOL-04 | 26-01 | Schema 1.1.0 fields and domains passed through | SATISFIED | Truth 5 |
| TOOL-05 | 26-05, 26-07 | Status-aware and plugin-aware discovery, deterministic tiebreak | SATISFIED | Truths 1, 2. The boost is shown on the fixture index; no real doc carries `plugins:` yet (WR-01). |
| TOOL-06 | 26-04 | Pin from `.github/juce-version.txt`; `--all` refuses | SATISFIED | Truth 7 |
| TOOL-07 | 26-02, 26-03, 26-05, 26-07 | 17 Category 1 docs fenced before discovery re-enabled | SATISFIED | Truth 2 |
| TOOL-09 | 26-04, 26-07, 26-08, 26-09 | One command runs the full corpus check, used as the acceptance check | SATISFIED | Truth 7; gate and self-test cover the new mechanisms |

REQUIREMENTS.md still shows TOOL-02 through TOOL-07 unchecked and "Gaps Found" in the traceability table. The orchestrator owns that table; all eight rows can now be marked Complete.

### Anti-Patterns Found

No `TBD`, `FIXME` or `XXX` markers in the phase's files. Findings from 26-REVIEW.md, weighed against the must-haves:

| File | Pattern | Severity | Impact |
|------|---------|----------|--------|
| `research_frontmatter.py:148-155`, `generate-resource-index.py:64-67, 183-186` | CR-04: `$ref` into `$defs` shrinks the index with exit 0 (reproduced) | WARNING | Latent; outside the 26-09 must-haves as written; not reachable on the current schema. Follow-up above. |
| `validate-research-frontmatter.py:84-100` | WR-07: no schema pre-flight; traceback and exit 1 on a broken schema | WARNING | The regen hook now reports the same defect with exit 2. Not a must-have. |
| `verify-freshness.py:204-219` | CR-02: regex rewrites lines outside the frontmatter | WARNING | Not a must-have: TOOL-06 needs the pin source and the `--all` refusal, both verified. No such doc in the corpus. Fix before the Phase 29 stamping pass. |

### Human Verification Required

None. Every finding above was reproduced, and the CR-04 classification is argued from the plan text and the evidence, not left for someone else to settle.

### Warnings (not gaps against a must-have)

- **WR-01**: unknown frontmatter keys are dropped silently. Four docs (`research/2d-vowel-morph-xy-pad.md`, `O-Contrabass-research-synthesis.md`, `O-Contrabass-drone-and-subharmonics.md`, `O-Formant-deep-research.md`) use `plugin:`, so they never get the plugin boost. Phase 29 is the natural fix.
- **WR-02, WR-03, WR-06**: `verify-freshness` exits 0 when nothing was stamped, `--juce-version` is unvalidated, the hard-coded-literal test skips any line containing `#`.
- **WR-05**: `inject-context.py` exits 1 at import when PyYAML is absent (pre-existing; makes the loss visible on the injection path).
- **IN-01 to IN-05, IN-07, IN-08**: as listed in 26-REVIEW.md. IN-08 (unbounded `unexpected error:` message length, about 2.6 KB per line in the CR-04 case) would be fixed with CR-04.
- **26-09 assumptions still open**, same family as CR-04: the validator has no catch-all of its own, and the regen hook's outer `except Exception` path warns and exits 0.
- **Open code-review criticals**: CR-02 and CR-04 are still open in 26-REVIEW-DISPOSITION.md. They do not block this phase's verdict, but they should be dispositioned by a person, and CR-04 should be closed before the next schema change.

### Gaps Summary

No gaps. The one gap from the previous report (the 26-01 / 26-08 prohibition, review CR-03, threat T-26-31) is closed, and I confirmed it by re-running the failing spot-checks, not from the summary. A systemic failure (PyYAML unavailable, a schema the metaschema rejects, or nothing indexing with an unexpected error) now stops before it writes, keeps the existing index byte-identical, and reaches Claude through the regen hook's exit 2. Per-doc defects still skip, name the doc and write the index, so the single-doc freeze the phase exists to end stays gone.

CR-04 is a separate failure class: a valid schema refactor that the `DocumentEntry`-rooted validator cannot resolve. I reproduced it, placed it outside what 26-09 promised, and filed it as a non-blocking follow-up with a concrete fix.

---

_Verified: 2026-11-18T01:45:00Z_
_Verifier: Claude (gsd-verifier)_
