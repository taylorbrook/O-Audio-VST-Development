---
phase: 26-index-discovery-repair
verified: 2026-11-17T23:10:00Z
status: gaps_found
score: 5/7 must-haves verified
covered_files:
  - .claude/hooks/regenerate-manifest.py
  - .claude/hooks/validators/validate-research-frontmatter.py
  - .claude/resource-index.json
  - .claude/resource-index.schema.json
  - .claude/scripts/check-research-corpus.sh
  - .claude/scripts/discover-resources.py
  - .claude/scripts/fixtures/research-validator-baseline.txt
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
covered_digest: "v4:sha256:1b58064e470552ecc2f78f0037c3c8f5660876062da6cd3f65282adcf7ac6ca9"
behavior_unverified: 0
overrides_applied: 0
gaps:
  - truth: "The index generator validates each doc independently and skips and reports invalid docs instead of aborting (TOOL-01; ROADMAP SC3 'the generator skips it, names it on stderr and still writes the index')"
    status: failed
    reason: "Reproduced on a temp root: one doc with `created: 2026-02-30` makes PyYAML raise ValueError inside parse_frontmatter_text(), which catches only yaml.YAMLError. generate-resource-index.py exits 1 with a traceback and writes NO index (.claude/ stayed empty). One bad doc aborts the whole corpus. This is the same failure class as the 2026-08-20 freeze the phase set out to remove. The skip-and-report path is proven only for the fixture defect types the gate happens to use."
    artifacts:
      - path: ".claude/scripts/research_frontmatter.py"
        issue: "parse_frontmatter_text() catches only yaml.YAMLError (lines 55-59); ValueError from bad timestamps escapes"
      - path: ".claude/scripts/generate-resource-index.py"
        issue: "read_entry() has no per-doc catch-all, so one exception aborts every doc"
    missing:
      - "Catch (ValueError, TypeError, RecursionError) in parse_frontmatter_text() and return (None, 'invalid YAML value: ...')"
      - "Turn any per-doc Exception in generate-resource-index.read_entry() into a skip reason"
      - "Add an impossible-date fixture to CHECK 2/CHECK 4 and a matching --self-test mutation so the gate keeps this fixed"
  - truth: "The validator exits 2 so errors reach Claude (TOOL-03; ROADMAP SC4 validator contract)"
    status: failed
    reason: "Reproduced: on the same impossible-date doc the validator exits 1 with a traceback, in CLI mode (python3 validate-research-frontmatter.py <doc>) and in hook mode (hook_mode() raises uncaught ValueError). Claude Code treats PostToolUse exit 1 as a non-blocking error, so Claude never sees the frontmatter error that the exit-2 contract exists to deliver. In CLI mode it also stops at the first bad doc. The exit-2 behaviour is proven for domain, length and keyword defects only."
    artifacts:
      - path: ".claude/hooks/validators/validate-research-frontmatter.py"
        issue: "validate_file() has no handler for parser exceptions other than yaml.YAMLError; same root cause as the gap above"
    missing:
      - "Same fix in research_frontmatter.parse_frontmatter_text() (single root cause)"
      - "Fixture asserting exit 2 and a named error for an impossible date"
  - truth: "Prohibition (26-01): MUST NOT swallow a generation or validation failure silently"
    status: partial
    reason: "regenerate-manifest.py never checks proc.returncode and forwards only stderr lines containing the edited doc's path. With the impossible-date doc, the generator crashes, the hook exits 0 and prints nothing, and resource-index.json silently stops updating for every doc. This is the silent-freeze mode the prohibition names. Test-tier prohibition, enforcement test covers only named-doc skip lines."
    artifacts:
      - path: ".claude/hooks/regenerate-manifest.py"
        issue: "lines 51-62: generator exit code ignored (review WR-04)"
    missing:
      - "Warn on non-zero generator exit and exit 2 so the failure reaches Claude"
deferred: []
advisory: []
---

# Phase 26: Index and Discovery Repair Verification Report

**Phase Goal:** Stage agents receive research again. The index rebuilds completely, discovery and injection return ranked results without crashing, and known-wrong docs are fenced off before injection switches back on.
**Verified:** 2026-11-17T23:10:00Z
**Status:** gaps_found
**Re-verification:** No, initial verification

## Summary

The phase's headline outcome is real. Research injection works again, all 17 Category 1 docs are fenced, the index rebuilds (88 of 101, 13 pre-existing baseline failures), and all acceptance commands pass when I ran them myself. One reproduced defect (code review CR-01) breaks the requirement that makes the index robust, TOOL-01, and the exit-2 half of TOOL-03. One impossible date in any research doc aborts the generator, writes no index, and the validator and regen hook then fail silently. That is the same class of failure as the 2026-08-20 freeze, which this phase was meant to end. The corpus gate does not exercise it, so the gate stays green. It is a small, localized fix (one `except` clause plus a fixture).

## Goal Achievement

### Observable Truths

ROADMAP success criteria are the contract. SC3 and SC4 each split into a part the evidence supports and a part a reproduced input breaks.

| # | Truth (source) | Status | Evidence |
|---|----------------|--------|----------|
| 1 | SC1: `inject-context.py --stage 2 --agent dsp-agent --plugin O-ParametricEQ` exits 0 with non-empty `<research_context>`, no "failed"; `discover-resources.py --stage 2 --role dsp` has no KeyError; plugin-tagged doc outranks tied doc; two runs give same order | VERIFIED | Ran the smoke command: rc 0, 12,583 bytes of `<research_context>`, stderr holds only 10 "Stale resource" warnings, no "failed". Discovery `--stage 2 --role dsp` rc 0, no Traceback or KeyError. 31 real docs lack `stages` and 32 lack `agents` and still process. On a fixture index, `rank-b-plugin-tagged` 1.05 > `rank-a-untagged` 0.75 > snapshot 0.375, identical on two runs. md5 of discovery and injection output identical across two runs. |
| 2 | SC2: all 17 Category 1 docs carry `status: needs-fix` in or before the discovery re-enable commit; none appears in discovery output; `superseded` excluded; stale/historical/snapshot rank below current | VERIFIED | `grep ^status: needs-fix` gives exactly 17 files and all 17 match the 17 rows of `.planning/research/AUDIT-2026-11-17.md` Category 1 (wavetable pair counted as 2). Index status counts: needs-fix 17, no status 71. I swept discovery at stages 0-4 by roles dsp/ui/build/research/dsp-agent/gui-agent, threshold 0, max 500: 71 distinct docs returned, 0 of them needs-fix. Fence commits fca724f8, c9817aab, 16a5be22, 335d66a0 precede 56eaa053 (re-enable) in `git log`. Fixture: snapshot demoted to 0.375; needs-fix and superseded fixtures excluded (5 indexed, 3 returned). |
| 3 | SC3 (real tree): indexed count equals indexable docs, `i18n-zh-hans-localization` and `O-Contrabass-bass-waveguide-stability` fixed; no-op regeneration is byte-identical | VERIFIED | Index version 1.1.0, 88 documents, both named docs present (`O-Contrabass-bass-waveguide-stability` as needs-fix/dsp). Gate CHECK 3 88 = 88, CHECK 5 byte-compared. md5 of `.claude/resource-index.json` before and after a gate run is identical (6ba4c064...). `git status` clean for index, issues file, scripts, hooks, `research/`. |
| 4 | SC3 (invalid doc): with a deliberately invalid doc present, the generator skips it, names it on stderr and still writes the index (TOOL-01 "instead of aborting") | FAILED | Holds for the gate's fixture defects. Reproduced break: temp root with one good doc plus a copy with `created: 2026-02-30`. Generator printed a `ValueError: day 30 must be in range 1..28 for month 2 in year 2026` traceback, rc 1, and `.claude/` was empty (no index, no issues file). See gap 1. |
| 5 | SC4 (contract): schema 1.1.0 with the 7 new fields and 6 new domains is the validator's only contract; accepts `type: reference` and `domain: licensing`; generator copies the new fields; writes outside `<root>/research/` trigger no hook | VERIFIED | Schema properties include status, superseded_by, stale_reason, plugins, promoted_from, last_verified, juce_version; domain enum has licensing, ci, testing, i18n, accessibility, host-quirks; status enum has the 8 values. `test-schema-passthrough.sh` rc 0, all 7 fields pass through and all 6 domains index. `valid-reference.md` validates rc 0. Hook scope: `is_research_doc_path` resolves before `is_relative_to`; gate CHECK 2 confirms silence outside root. |
| 6 | SC4/TOOL-03 (exit 2): validator exits 2 on a bad domain, a 501-character summary and a mixed-case keyword, and exits 2 so errors reach Claude | FAILED | Holds for that fixture: `invalid-multi.md` gives exactly three FRONTMATTER ERROR lines, rc 2. Reproduced break: the impossible-date doc gives a traceback and rc 1 in CLI mode, and in hook mode `hook_mode()` raises an uncaught ValueError (process exit 1). See gap 2. |
| 7 | SC5: `verify-freshness.py` reports 8.0.15 from `.github/juce-version.txt`; `--all` refuses; one corpus-check command exits 0 on the tree and non-zero when any check is broken | VERIFIED | `--check` prints `JUCE pin: 8.0.15 (.github/juce-version.txt)`. `--all` prints the refusal, rc 1. `test-verify-freshness.sh` rc 0 (21 cases, `--all` refused in 11 orderings, old default gone). `check-research-corpus.sh` rc 0 (101 docs, baseline 13, 88 indexed, 17 excluded). `--self-test` rc 0: S0 positive control passed, 11 of 11 mutations caught (S1-S11). |

**Score:** 5/7 truths verified (0 present, behavior-unverified)

### Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `.claude/resource-index.schema.json` | Schema 1.1.0 | VERIFIED | Fields, enums, version const present and consumed by validator and generator via `research_frontmatter.py` |
| `.claude/scripts/research_frontmatter.py` | Shared parser and contract | PARTIAL | Substantive and wired from validator, generator and regen hook, but `parse_frontmatter_text()` mishandles ValueError (gap 1) |
| `.claude/scripts/generate-resource-index.py` | Per-doc skip-and-report, `--root`, no-op regen | PARTIAL | Works for tested defects; aborts on parser ValueError |
| `.claude/hooks/validators/validate-research-frontmatter.py` | Schema-driven, exit 2, root-scoped | PARTIAL | Works for schema violations; exit 1 on parser ValueError |
| `.claude/hooks/regenerate-manifest.py` | Root-scoped, forwards skip lines | PARTIAL | Ignores generator exit code (gap 3) |
| `.claude/scripts/discover-resources.py` | Status-aware, plugin-aware, deterministic | VERIFIED | Exclusion, demotion, boost and `.get` defaults confirmed by live runs |
| `.claude/scripts/inject-context.py` | Second fence, status tags, loud failure, exit 0 | VERIFIED | Smoke run rc 0; reuses discover's STATUS_EXCLUDE |
| `.claude/scripts/verify-freshness.py` | Pin from file, `--all` refuses | VERIFIED | Confirmed live (but see Warnings, CR-02) |
| `.claude/scripts/check-research-corpus.sh` | One command, CHECKs 1-9, `--self-test` | VERIFIED | Passes, self-test 11/11; blind to the CR-01 input class |
| `.claude/scripts/tests/test-schema-passthrough.sh`, `test-verify-freshness.sh` | TOOL-04 and TOOL-06 tests | VERIFIED | Both rc 0 |
| `.claude/scripts/fixtures/research/*.md`, `research-validator-baseline.txt` | Fixtures, 13-entry frozen baseline | VERIFIED | Present; baseline 13 matches CHECK 1 |

### Key Link Verification

| From | To | Via | Status | Details |
|------|----|-----|--------|---------|
| validator, generator, regen hook | `research_frontmatter.py` | import | WIRED | Single shared parser and schema contract |
| `discover-resources.py` STATUS_EXCLUDE | `inject-context.py` | module import | WIRED | Second fence confirmed in code and by the 26-06 summary; gate CHECK 7 |
| `verify-freshness.py` | `.github/juce-version.txt` | `read_juce_pin()` | WIRED | Live output 8.0.15 |
| research doc edit | regenerated index | PostToolUse hook | PARTIAL | Wired for success; failure of the generator is swallowed (gap 3) |
| `check-research-corpus.sh` | all 9 checks | `--self-test` mutations | WIRED | 11/11 caught |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
|----------|---------------|--------|--------------------|--------|
| `inject-context.py` output | doc title, summary, section | index entries, then `research/*.md` | Yes, 12.5 KB of real doc text | FLOWING |
| `discover-resources.py` output | scored results | `.claude/resource-index.json` (88 real docs) | Yes, 71 distinct docs across queries | FLOWING |
| `resource-index.json` | documents | `research/**/*.md` frontmatter via generator | Yes, regenerated byte-identical | FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|----------|---------|--------|--------|
| TOOL-02 smoke | `python3 .claude/scripts/inject-context.py --stage 2 --agent dsp-agent --plugin O-ParametricEQ` | rc 0, 12.5 KB, no "failed" | PASS |
| Corpus gate | `bash .claude/scripts/check-research-corpus.sh` | rc 0, PASS | PASS |
| Gate self-test | `bash .claude/scripts/check-research-corpus.sh --self-test` | rc 0, 11/11 caught, 48 s | PASS |
| TOOL-04 | `bash .claude/scripts/tests/test-schema-passthrough.sh` | rc 0, all PASS | PASS |
| TOOL-06 | `bash .claude/scripts/tests/test-verify-freshness.sh` | rc 0, all PASS | PASS |
| Fence sweep | 30 discovery queries at threshold 0 vs 17 needs-fix paths | 0 intersections | PASS |
| Determinism | two runs of discovery and injection, md5 | identical | PASS |
| Invalid-doc abort (CR-01) | generator on temp root with `created: 2026-02-30` | rc 1, traceback, no index | FAIL |
| Validator exit 2 (CR-01) | validator CLI and `hook_mode()` on the same doc | rc 1 / uncaught ValueError | FAIL |

### Probe Execution

Step 7c: the phase declares no `probe-*.sh`; the corpus check and its self-test are the acceptance command and were run above. SKIPPED (none declared).

### Requirements Coverage

Every ID from the PLAN frontmatter (union: TOOL-01, 02, 03, 04, 05, 06, 07, 09) is accounted for. TOOL-08 is mapped to Phase 27 in REQUIREMENTS.md and was not claimed here. No orphans.

| Requirement | Source Plan | Description | Status | Evidence |
|-------------|-------------|-------------|--------|----------|
| TOOL-01 | 26-01, 26-03 | Generator validates each doc independently, skips and reports, no abort; indexed count == indexable | BLOCKED (partial) | Count and tested skip paths verified; impossible date aborts the whole run (truth 4) |
| TOOL-02 | 26-05, 26-06 | Discovery and injection never crash on missing optional fields; smoke test | SATISFIED | Truth 1 |
| TOOL-03 | 26-01 | Validator reads schema as the single contract, exits 2; hooks only on `<root>/research/` | BLOCKED (partial) | Single contract and hook scope verified; exit 2 fails for the impossible-date input (truth 6) |
| TOOL-04 | 26-01 | Schema 1.1.0 fields and domains; generator passes fields through | SATISFIED | Truth 5, passthrough test |
| TOOL-05 | 26-05, 26-07 | Status-aware and plugin-aware discovery, deterministic tiebreak | SATISFIED | Truths 1-2. The +0.3 boost is demonstrated on the fixture index only: 0 of 88 real docs carry `plugins:` yet (see Warnings) |
| TOOL-06 | 26-04 | Pin read from `.github/juce-version.txt`; `--all` removed or refuses | SATISFIED | Truth 7 (see CR-02 warning) |
| TOOL-07 | 26-02, 26-03, 26-05, 26-07 | 17 Category 1 docs `needs-fix` before discovery re-enabled | SATISFIED | Truth 2 |
| TOOL-09 | 26-04, 26-07 | One command runs the full corpus check; used as acceptance check | SATISFIED | Truth 7 |

### Anti-Patterns Found

No `TBD`, `FIXME` or `XXX` markers in the phase's Python and shell files. No stub implementations found. Findings from 26-REVIEW.md that I judged against the must-haves:

| File | Pattern | Severity | Impact |
|------|---------|----------|--------|
| `.claude/scripts/research_frontmatter.py:55-59` | Uncaught ValueError from YAML timestamps (CR-01, reproduced by me) | BLOCKER | Breaks TOOL-01 and TOOL-03 exit 2 for a realistic authoring error |
| `.claude/hooks/regenerate-manifest.py:51-62` | Generator exit code ignored (WR-04, code read) | BLOCKER in combination with CR-01 | Makes the CR-01 freeze silent; fix together |
| `.claude/scripts/verify-freshness.py:204-219` | Regex spans lines and the whole file (CR-02, reproduced by me) | WARNING | Not a must-have failure: TOOL-06 requires the pin source and `--all` refusal, both verified. On a temp copy with `last_verified:` empty, `juce_version: "8.0.0"` was replaced by a bare date line (invalid YAML) and the tool reported success. Latent: no such doc in the corpus today |

### Human Verification Required

None. Every finding above is reproduced and does not need a human to judge.

### Warnings (not gaps against a must-have)

- **CR-02 (verify-freshness writes outside the frontmatter, can delete a frontmatter line).** Reproduced. Latent today, but this is a file-writing tool that reports success on damage. Fix before the Phase 29 stamping pass uses it.
- **WR-01.** Unknown frontmatter keys are dropped silently. `research/2d-vowel-morph-xy-pad.md`, `O-Contrabass-research-synthesis.md`, `O-Contrabass-drone-and-subharmonics.md` and `O-Formant-deep-research.md` use `plugin:`, so they never get the plugin boost. TOOL-05's mechanism works (fixture), and 0 of 88 real docs carry `plugins:`, so the boost is unproven on the real corpus until a later phase tags docs. Phase 29 (frontmatter correction) is the natural fix, but nothing there is written down for these four docs.
- **WR-02, WR-03, WR-06.** `verify-freshness` exits 0 when nothing was stamped, `--juce-version` is unvalidated, and the hard-coded-literal test skips any line containing `#`. The WR-06 weakness makes the TOOL-06 "no hard-coded pin" test vacuous for a fallback-with-comment regression.
- **WR-05.** `inject-context.py` exits 1 at import when PyYAML is absent. Pre-existing. TOOL-02 as worded concerns missing optional fields, which is verified, so this does not fail the requirement.
- **IN-02.** Neither test script is called by the corpus gate, so TOOL-04 and TOOL-06 regressions surface only if someone runs them.
- **IN-05.** The index `path` pattern admits `..`. Low risk, hand-edited index only.

### Gaps Summary

One root cause produces all three gaps: the shared frontmatter parser catches `yaml.YAMLError` but not the `ValueError` PyYAML raises for an impossible calendar date (`2026-02-30`, `2026-13-01`). Reproduced on a temp root, the real tree untouched:

1. The generator crashes and writes no index. TOOL-01's "skips and reports invalid docs instead of aborting" fails for this input, and a single such typo recreates the freeze the phase was meant to cure.
2. The validator exits 1, not 2, in both CLI and hook mode. The exit-2 contract that gets errors in front of Claude fails for this input.
3. The regen hook ignores the generator's exit code, so the index silently stops updating. This violates the phase's own plan 26-01 prohibition "MUST NOT swallow a generation or validation failure silently".

The gate, the validation audit and the security audit all report green because none of them has an impossible-date fixture. This is a coverage hole in the evidence, not a sign the rest is fake. I rejected treating it as a pass-for-tested-inputs, because the failing input is an ordinary authoring mistake, and the requirement text says "instead of aborting".

Suggested closure plan (small, one plan): add the `except (ValueError, TypeError, RecursionError)` clause in `research_frontmatter.parse_frontmatter_text()`; wrap `generate-resource-index.read_entry()` in a per-doc catch-all; make `regenerate-manifest.py` report a non-zero generator exit and exit 2; add an impossible-date fixture to CHECK 2 and CHECK 4 plus a `--self-test` mutation. Optionally fold in CR-02, WR-01 (rename `plugin:` to `plugins:` in the four docs), WR-03 and WR-06 in the same pass. Run `/gsd-plan-phase 26 --gaps`.

The following requirements are SATISFIED and need no rework: TOOL-02, TOOL-04, TOOL-05, TOOL-06, TOOL-07, TOOL-09.

---

_Verified: 2026-11-17T23:10:00Z_
_Verifier: Claude (gsd-verifier)_
