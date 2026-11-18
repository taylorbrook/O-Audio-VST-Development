---
phase: 27-corpus-contract-lint-baseline
plan: 06
subsystem: research-tooling
status: complete
tags: [research-corpus, research-lint, staleness, lint-03, sc4, banner, tdd]
requires:
  - "27-05: research-lint.py engine (pattern, suppression and citation kinds, LintContext, sample {text, context}), research-lint-rules.yaml (16 rules, forms.banner from 27-02)"
provides:
  - "kind: staleness with check juce-version | age | never-verified, registry fields skip_status and params (age: max_age_days 180)"
  - "kind: file with check banner | superseded-target; one finding per doc at the H1 line (line 1 without an H1)"
  - "read_juce_pin(root): <root>/.github/juce-version.txt, stripped, MAJOR.MINOR.PATCH, else None"
  - "--today YYYY-MM-DD (malformed: 'Error: --today must be YYYY-MM-DD', exit 1)"
  - "Summary line '  JUCE pin: <x.y.z>|unresolved'; JSON summary.juce_pin (string or null)"
  - "Sample context keys today and juce_pin (self-test base has neither: no clock, no pin file read)"
  - "Fixtures stale-juce.md, stale-age.md, stale-never.md (one finding each with --today 2026-11-17)"
affects:
  - "27-07: CHECK 12 parses 'JUCE pin:'; README reconciliation notes below"
  - "Phase 29: banner-mismatch is the acceptance check for the banners it stamps; O-Contrabass-body-acoustics.md needs an H1"
tech-stack:
  added: []
  patterns:
    - "Staleness and file checks are built-in checks selected by registry `check:`; thresholds and skip lists are registry data"
    - "Dates of any YAML type normalised by one helper (_as_date); an unparseable value is never-verified, never an exception"
key-files:
  created:
    - .claude/scripts/fixtures/research/stale-juce.md
    - .claude/scripts/fixtures/research/stale-age.md
    - .claude/scripts/fixtures/research/stale-never.md
    - .planning/phases/27-corpus-contract-lint-baseline/27-06-RED-T1.json
    - .planning/phases/27-corpus-contract-lint-baseline/27-06-RED-T2.json
    - .planning/phases/27-corpus-contract-lint-baseline/27-06-RED-T3.json
  modified:
    - .claude/scripts/research-lint.py
    - .claude/scripts/research-lint-rules.yaml
decisions:
  - "Staleness status scope: juce-version-stale, age-stale and never-verified skip historical, snapshot and superseded (registry skip_status); an absent status reads as current"
  - "never-verified reports at line 1 (the missing field has no line); juce-version-stale and age-stale report at their frontmatter key line"
  - "superseded-target-missing reports at the H1 line (the plan's kind-file contract), naming every bad target in one finding"
  - "--today and sample dates accept only YYYY-MM-DD (Python 3.11+ fromisoformat also takes 20261117 and week dates; those are refused)"
  - "A YAML datetime (date with time) in last_verified is unparseable, so never-verified"
metrics:
  duration: "~9 min (04:36-04:45 UTC)"
  completed: 2026-11-17
estimate:
  tokens: 45000
  tasks: 3
actuals:
  tokens: 26400
  tasks: 3
  commits: 6
plan_head_before: 38b03cd5a27b099e86a20c2ce748b39e8ce0e6a7
plan_head_after: c6f60a035c8d8451164508cd3ef7ecbef1f08876
requirements-completed: []
coverage:
  - deliverable: "SC4 version: stale-juce.md --today 2026-11-17 gives exactly one juce-version-stale naming 8.0.4 and 8.0.15, with 'JUCE pin: 8.0.15'"
    human_judgment: false
    verification:
      - kind: command
        ref: "plan Task 1 verify (findings=1 juce=1 pin=1, rc 0); missing pin file -> 'JUCE pin: unresolved', no finding"
        status: pass
  - deliverable: "SC4 age + D-11: stale-age 320 d one age-stale, 180 d none, 181 d one; stale-never one never-verified; doc verified today quiet"
    human_judgment: false
    verification:
      - kind: command
        ref: "plan Task 2 verify 1 (age=1 at180=0 at181=1 never=1) and verify 2 (rc 0); max_age_days 400 copy -> no age-stale"
        status: pass
  - deliverable: "banner-mismatch and superseded-target-missing; 21 rules; HEAD counts"
    human_judgment: false
    verification:
      - kind: command
        ref: "plan Task 3 verify (rc 0, banner-mismatch 17); --list-rules | wc -l = 21; the 17 findings are exactly the 17 status: needs-fix docs"
        status: pass
---

# Phase 27 Plan 06: Staleness and file contract rules (LINT-03, SC4) Summary

research-lint now reports version drift against `.github/juce-version.txt` (juce-version-stale), verification dates older than 180 days (age-stale), and unstamped docs (never-verified). It also enforces two file-level contracts: the D-05/D-06 status banner (banner-mismatch) and `superseded_by` targets (superseded-target-missing). `--today` pins the run date. All three SC4 fixtures give exactly one finding, and a doc verified today against the pin gives none.

## Commits

| Task | Commit | Type | Files |
|------|--------|------|-------|
| 1 RED | 3431fa03 | test | stale-juce.md, 27-06-RED-T1.json |
| 1 GREEN (tracer) | 09bc9b73 | feat | research-lint.py (staleness kind, read_juce_pin, --today, JUCE pin line), research-lint-rules.yaml (juce-version-stale) |
| 2 RED | ca69ab2c | test | stale-age.md, stale-never.md, 27-06-RED-T2.json |
| 2 GREEN | dd2d8508 | feat | research-lint.py (age, never-verified, params), research-lint-rules.yaml (age-stale, never-verified) |
| 3 RED | 73be078b | test | 27-06-RED-T3.json |
| 3 GREEN | c6f60a03 | feat | research-lint.py (file kind, banner, superseded-target), research-lint-rules.yaml (banner-mismatch, superseded-target-missing) |

`commits: 6` is the measured `rev-list --count 38b03cd5..c6f60a03`. All six commits belong to this plan; no other session's commit landed in between.

## HEAD report (`--today 2026-11-17`)

The corpus run exits 0 with 101 docs and 309 findings (error 42, warn 240, info 27). Before this plan it reported 136. It prints `JUCE pin: 8.0.15`, `Memory dir: present` and `Pins unresolved: 0`.

| Rule | Plan-time expectation | Actual |
|------|----------------------|--------|
| never-verified | 67 | 67 |
| juce-version-stale | 59 | 59 |
| age-stale | 30 | 30 |
| banner-mismatch | 17 | 17 |
| superseded-target-missing | 0 (no doc has superseded_by) | 0 |

All 16 earlier rules keep their 27-05 counts.

The 17 banner-mismatch findings match the 17 `status: needs-fix` docs exactly (file-list diff is empty). 16 of them have no banner under the H1. The 17th, `research/O-Contrabass-body-acoustics.md`, has no H1 at all (its first heading is `## Executive Summary`), so it is reported at line 1. Phase 29 has to add an H1 there before a banner can satisfy the rule.

## TDD record

- **Task 1 RED (3431fa03):** probe `27-06-red_t1.py` (session scratchpad, 6 unittest tests) run against the 27-05 engine. Target `test_stale_juce_reported` failed on its assertion: `[] != [12]`, because no juce-version-stale finding existed. Four other tests failed because `--today` and the rule did not exist. `test_self_test_passes` passed vacuously. Classifier result: `RED_EVIDENCE_OK`.
- **Task 1 GREEN (09bc9b73):** 6/6 pass. Tracer gate (end-of-phase, automated-only verify): verify re-run after the commit gave `findings=1 juce=1 pin=1` and self-test rc 0, so execution expanded to Task 2. Mutation check: removing `skip_status` makes the historical good sample fail (self-test rc 1).
- **Task 2 RED (ca69ab2c):** probe `27-06-red_t2.py` (13 tests). Target `test_stale_age_320_days` failed: `[] != [11]`. 10 tests failed. 3 passed: two no-finding guards and the self-test guard. `RED_EVIDENCE_OK`.
- **Task 2 GREEN (dd2d8508):** 13/13 pass, and the Task 1 probe still passes 6/6. Mutation check: changing `days <= limit` to `days < limit` fails the 180-day good sample.
- **Task 3 RED (73be078b):** probe `27-06-red_t3.py` (13 tests). Target `test_stale_without_banner` failed: `[] != [(6, 'banner-mismatch')]`. 10 tests failed. 3 passed: two clean-banner controls and the self-test guard. `RED_EVIDENCE_OK`.
- **Task 3 GREEN (c6f60a03):** 13/13 pass after one probe fix. `test_superseded_targets` expected the H1 at line 6, but the probe's own frontmatter adds a `superseded_by` line, which puts the H1 at line 7. The engine was right, so only the probe's expectation changed. All three probes pass.
- **REFACTOR:** none.

## Verification

| Check | Result |
|-------|--------|
| Task 1 verify | `findings=1 juce=1 pin=1`, rc 0 |
| `--today 2026-13-01` / `--today 20261117` | `Error: --today must be YYYY-MM-DD`, rc 1 / rc 1 |
| Task 2 verify 1 | `age=1 at180=0 at181=1 never=1`, rc 0 |
| Task 2 verify 2 (fresh doc written at run time, no --today) | 0 staleness findings, rc 0 |
| Threshold as data (`max_age_days: 400` registry copy) | stale-age.md: 0 age-stale |
| Each SC4 fixture, `--today 2026-11-17` | stale-juce 1 (juce-version-stale :12), stale-age 1 (age-stale :11, "320 days ... threshold 180"), stale-never 1 (never-verified :1) |
| Task 3 verify | rc 0; juce-version-stale 59, age-stale 30, never-verified 67, banner-mismatch 17 |
| `--self-test` | rc 0: 21 rules, 53 bad caught, 42 good clean, 4 caveat downgraded, 29 form samples |
| `--list-rules \| wc -l` | 21 |
| Suppression fixture diff (`--today 2026-11-17`) | empty |
| cite-bad / cite-clean (`--memory-dir fixtures/lint-memory --today 2026-11-17`) | 3 / 0 |
| `test-research-lint-fixture-commit.sh` | rc 0. Per-rule `lint/grep/audit` lines on 8f348be1 are identical to 27-05 |
| `check-research-corpus.sh` | rc 0: PASS, 101 research docs, baseline 13, 88 indexed, 17 excluded |
| test-verify-freshness.sh / test-schema-passthrough.sh | rc 0 / rc 0 |
| `/Users/` in script, registry, stale-*.md | 0 each |
| `git status --short research/` | empty |
| `--json` summary | adds `juce_pin: "8.0.15"` |

## Deviations from Plan

1. **[TDD split] Each task is two commits**, following the 27-05 precedent. The fixtures and the RED record went in a `test` commit; the engine and registry went in a `feat` commit with the plan's message. So Task 1's feat commit holds 2 files, not the 3 the plan's step 4 lists: stale-juce.md is in 3431fa03. A `kind: staleness` rule could not go in a RED commit, because the old engine rejects the kind at load (INVALID_RED). The 27-06-RED-T*.json records sit outside `files_modified`, as in 27-02, 27-04 and 27-05.
2. **[Rule 2] `--today` and sample dates are strict YYYY-MM-DD.** Python 3.14's `date.fromisoformat` also accepts `20261117` and ISO week dates. The plan's contract says YYYY-MM-DD, so a regex gate runs before parsing.
3. **[Rule 2] Registry validation for the new fields.** `skip_status` must be a list of slugs, and `params` a mapping. `check: age` requires a non-negative integer `max_age_days`. `skip_status` and `params` are refused on other kinds, `patterns` is refused on staleness and file kinds, and `check: banner` requires forms.banner. Each staleness and file check binds to exactly one rule. Every defect is a ConfigError (exit 1), consistent with the existing validation.
4. **Interface choices the plan left open:** never-verified reports at line 1. Its message names what is missing: `frontmatter absent or invalid`, `last_verified missing`, `last_verified unparseable`, `juce_version missing`, joined with commas. superseded-target-missing names every bad target in one finding. The banner-mismatch message carries a specific `{problem}`: no H1, no banner, wrong Word, no link, or a banner on a current doc.

**Total deviations:** 4 (1 process, 2 Rule 2, 1 interface note). **Impact:** none on SC4. Every fixture and boundary check passes with exact counts.

## Notes for 27-07 (README reconciliation; research/README.md not edited here)

- The rule ids and severities in README rows :240-244 match the shipped rules.
- **Missing from "Running the lint":** the `--today YYYY-MM-DD` flag (malformed value: exit 1). The summary block description also lacks `JUCE pin: <x.y.z>|unresolved`, plus `Memory dir:` / `Pins unresolved:` from 27-05. JSON `summary.juce_pin` is not mentioned either.
- **juce-version-stale (:240):** the value is `str()` with whitespace and quotes stripped, so an unquoted `8.0` reads as "8.0". The comparison is an exact string, so a newer version is also reported. The finding sits at the frontmatter `juce_version:` line. With a missing or malformed pin file the check is skipped and the summary says `unresolved`.
- **age-stale (:241):** the finding sits at the frontmatter `last_verified:` line. A quoted date string is parsed like an unquoted one. An unparseable date (or a datetime with a time) belongs to never-verified.
- **never-verified (:242):** it also fires on a doc with no frontmatter, invalid YAML frontmatter (for example an impossible date) or an unparseable `last_verified`, not only on a missing field. The finding is at line 1.
- **Staleness exemption (:157):** matches. `skip_status: [historical, snapshot, superseded]` lives in the registry per rule.
- **banner-mismatch (:243):** the finding is at the H1 line, or line 1 when the doc has no H1. The candidate is the first non-blank line after the H1, and a `## ` line there counts as no banner. The pointer test is a markdown link `[text](target)` anywhere on the banner line. The Word is lowercased and compared to the status as-is.
- **superseded-target-missing (:244):** the finding is at the H1 line, not the frontmatter line. A target resolves component by component with exact case under `--root` (the 27-05 resolver).
- **Non-lint fixtures now carry findings** (informational; none is linted with an expectation). rank-0-snapshot, rank-c-needs-fix, rank-d-superseded and valid-reference get banner-mismatch. rank-d-superseded also gets superseded-target-missing, because its target exists only in CHECK 9's temp tree. rank-a/b/c get never-verified and age-stale. invalid-date and invalid-multi get never-verified. If CHECK 12 lints `fixtures/research/` wholesale, it must scope to the lint fixtures (lint-suppression, cite-*, stale-*).

## Requirements

LINT-03 is **not** ticked. 27-07 also declares it and has no SUMMARY yet.

## Known Stubs

None.

## Threat Flags

None beyond the plan's register:
- T-27-16 is mitigated. No code path writes to research/, `git status --short research/` is empty, and messages only point at verify-freshness.py.
- T-27-17 is mitigated. Dates and versions of any YAML type go through `_as_date` / `_scalar`, which never raise. Invalid frontmatter becomes one never-verified finding, and the corpus run exits 0.

## Self-Check: PASSED

- Created files exist: stale-juce.md, stale-age.md, stale-never.md, 27-06-RED-T1.json, 27-06-RED-T2.json, 27-06-RED-T3.json.
- Commits 3431fa03, 09bc9b73, ca69ab2c, dd2d8508, 73be078b and c6f60a03 are ancestors of HEAD.
