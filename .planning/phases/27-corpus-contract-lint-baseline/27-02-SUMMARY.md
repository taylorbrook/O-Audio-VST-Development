---
phase: 27-corpus-contract-lint-baseline
plan: 02
subsystem: research-tooling
status: complete
tags: [research-corpus, research-lint, rules-as-data, suppression, hub-anchors, tdd]
requires:
  - "27-01: research_frontmatter.FRONTMATTER_PATTERN / parse_frontmatter_text, corpus gate CHECK 1-10"
provides:
  - ".claude/scripts/research-lint.py: report-only lint (exit 0 report, 1 config/usage), pattern + suppression kinds, --json, --self-test, --list-rules, --list-anchors"
  - ".claude/scripts/research-lint-rules.yaml: version 1; forms (suppression, anchor, banner, callout, memory_citation) with samples; hubs (24 reserved anchors); rules latency-override + 4 suppression rules"
  - "D-01/D-02 suppression grammar pinned by fixtures/research/lint-suppression.{md,expected}"
affects:
  - "27-03 README documents the forms and the hub table from this registry"
  - "27-04/05/06 add rules as YAML entries (new kinds go in RUNNERS); rule ids from the plan context are reserved"
  - "27-07 wires the lint into check-research-corpus.sh (CHECK 11, self-test S20+)"
  - "Phase 28 hub authors append anchors under hubs:, never rename"
tech-stack:
  added: []
  patterns:
    - "Rules as data: the script knows kinds and suppression checks (missing-reason, malformed, unknown-rule, unused); ids, patterns, messages and samples live only in YAML"
    - "Suppression rules bind to a built-in check via `check:`; `{rule}` in a message is the suppressed rule id"
    - "DocModel: body_start after frontmatter, fence map (opening line -> closing line), excluded lines (suppression, banner, callout outside fences)"
key-files:
  created:
    - .claude/scripts/research-lint.py
    - .claude/scripts/research-lint-rules.yaml
    - .claude/scripts/fixtures/research/lint-suppression.md
    - .claude/scripts/fixtures/research/lint-suppression.expected
    - .planning/phases/27-corpus-contract-lint-baseline/27-02-RED-T1.json
    - .planning/phases/27-corpus-contract-lint-baseline/27-02-RED-T2.json
    - .planning/phases/27-corpus-contract-lint-baseline/27-02-RED-T3.json
  modified: []
decisions:
  - "Suppression rules carry a `check:` field binding them to one built-in check, so the script holds no suppression rule id"
  - "Suppression, banner and callout regexes match the stripped line; pattern rules match html.unescape(line)"
  - "`  Documents unreadable: n` prints only when n > 0, so the summary block stays the 5-line contract on a clean tree"
  - "Hub anchors are validated against forms.anchor at load; the anchor form's prefix set is (rt|lic|host) and a new hub must extend it"
metrics:
  duration: "~7 min wall (commits 20:59-21:04 local)"
  completed: 2026-11-18
estimate:
  tokens: 60000
  tasks: 3
actuals:
  tokens: 15400
  tasks: 3
  commits: 6
plan_head_before: 2233fcd531dd8dd462778a21b95cd929db3d5e24
plan_head_after: 9575e3166a9e31acafd68348dab12107177f57d8
---

# Phase 27 Plan 02: research-lint skeleton, suppression grammar and hub anchor registry Summary

`research-lint.py` loads every rule, contract form and reserved hub anchor from `research-lint-rules.yaml` and lints the corpus in report mode. `--only latency-override` reports exactly the 10 plan-time body hits and none of the 4 frontmatter `stale_reason` lines. It exits 0, and two runs give identical bytes. The D-01 suppression spelling with its D-02 scope is the only honoured form. The fixture pins the reasonless, empty-reason, em-dash, colon, unknown-rule and unused shapes line by line. `--list-anchors` prints the 24 reserved anchors.

## Commits

| Task | Commit | Type | Files |
|------|--------|------|-------|
| 1 RED | 927c063a | test | research-lint-rules.yaml (latency-override + samples), 27-02-RED-T1.json |
| 1 GREEN | dcbaa2d7 | feat | research-lint.py |
| 2 RED | 10eb3386 | test | lint-suppression.md, lint-suppression.expected, 27-02-RED-T2.json |
| 2 GREEN | 43930170 | feat | research-lint.py, research-lint-rules.yaml (forms.suppression + 4 rules) |
| 3 RED | 03fc9764 | test | research-lint-rules.yaml (forms with samples, hubs, callout good sample), 27-02-RED-T3.json |
| 3 GREEN | 9575e316 | feat | research-lint.py |

## TDD record

The probes are unittest files in the session scratchpad (`red_t1.py`, `p02_red_t2.py`, `p02_red_t3.py`), not in the repo. 27-01 set this precedent. Each RED record is committed and returned `RED_EVIDENCE_OK`.

- **Task 1 RED:** 7 of 7 tests failed. The target `test_tracer_corpus_latency_override` failed on `assertEqual(returncode, 0)` because research-lint.py did not exist (exit 2). This is a feature-absent RED, not a probe fault.
- **Task 1 GREEN:** 7 of 7 tests ok. The tracer gate ran in end-of-phase mode with automated verify and was re-run end to end: rc=0, n=10, fm=0, d=0, same=0. Result: verified, expanded.
- **Task 2 RED:** the target `test_fixture_matches_expected` failed. The Task 1 engine reported the covered lines 28, 29, 36 and 78 and emitted no suppression-* finding. `test_corpus_count_unchanged` passed by design.
- **Task 2 GREEN:** 5 of 5 tests ok, and Task 1's 7 still pass.
- **Task 3 RED:** the target `test_callout_line_excluded` failed because the callout line was reported as latency-override, the D-07 self-match. `--list-anchors`, the anchor column, form counting and hub validation failed as planned. `test_bad_anchor_prefix_rejected` passed at RED only because `--list-anchors` was an unknown argument. At GREEN its stderr was checked: `Error: hub lic: anchor 'rt-pwyw' does not start with lic-`.
- **Task 3 GREEN:** 7 of 7 tests ok, and the Task 1 and Task 2 probes still pass.
- **REFACTOR:** none.

## Fixture review (lint-suppression.expected)

The 13 expected lines were written by hand from the fixture before the suppression engine existed. They were then confirmed against the GREEN run with an empty diff:

| Line | Expected | Why |
|------|----------|-----|
| 31 | error latency-override | (A) Line after the closing fence. Lines 28-29 inside the fence are suppressed by line 26. |
| 37 | error latency-override | (B) Two hits on one line give one finding. Line 36 is suppressed by line 35. |
| 41, 42 | missing-reason, latency-override | (C) A suppression with no reason hides nothing. |
| 46, 49 | missing-reason x2 | (D) Empty `reason=""` and whitespace-only `reason="   "`. |
| 54, 55, 56 | malformed x2, latency-override | (E) The em-dash and `lint-allow:` forms stack, hide nothing, and the target is reported. |
| 60 | unknown-rule | (F) `no-such-rule`. |
| 65 | warn suppression-unused | (G) The suppression precedes a blank line. |
| 71 | error latency-override | (H) Inside a ```text fence, so line 70 is code: neither honoured nor reported. |
| 76 | malformed | (I) Line 77's valid suppression stacks under it and suppresses line 78. |

Summary: 13 findings (12 error, 1 warn) and 4 suppressed (28, 29, 36, 78).

## Verification

| Check | Result |
|-------|--------|
| Task 1 corpus verify | rc=0, n=10, fm=0, d=0, same=0 |
| `--self-test` | rc 0, `Self-test: 5 rules, 8 bad caught, 6 good clean, 29 form samples` |
| Empty registry (`rules: []`) | rc 1 with `Error: ... 'rules:' is missing or empty (no vacuous run)` |
| Bad registries (missing, scalar, invalid YAML, duplicate id, non-slug id) | each rc 1 with an `Error:` line and no report |
| Fixture diff against `.expected` | empty (diff rc 0) |
| `--list-anchors` | rt=9, lic=7, host=8 |
| `hub: rt` changed to `hub: lic` | rc 1, `Error: rule latency-override: hub anchor lic-latency-override is not reserved in hub lic (...)` |
| Rename via data (`latency-override-copy`, hub line dropped) | `--list-rules` lists it, and the corpus reports 10 findings under that id |
| `grep -c yaml.safe_load research-lint.py` | 2 |
| Grep acceptance: `rt-smoothedvalue-reset-nan` / `host-logic-7-1-device-order` / `research/agpl-licensing-dependencies.md` | 1 / 2 / 1 |
| Determinism | `--json` byte-identical across two runs, with 0 occurrences of `/Users/` |
| `bash .claude/scripts/check-research-corpus.sh` | rc 0, `PASS — 101 research docs, baseline 13, 88 indexed, 17 excluded` |
| `git status --short research/` | empty after every run |

Self-test negative controls, all on temp copies:

| Mutation | Result |
|----------|--------|
| Pattern set to `zzzqqq` | latency-override bad-1 fails |
| Pattern set to `setLatencySamples` | latency-override bad-1 and good-1 fail |
| Reason non-blank check removed | missing-reason bad-2 and bad-3 fail |
| Fence-block scope reduced to one line | suppression-unused good-1 fails |
| Banner accepts the en dash / lowercase | form banner bad-2 and bad-3 fail |
| Callout dropped from the excluded forms | latency-override good-2 fails |

## Deviations from Plan

1. **[TDD split] Two commits per task (RED `test`, then GREEN `feat`).** The dispatch required this. The plan's commit messages are used for the GREEN commits. Because of the split, the plan's "confirm 4 files in `git show --stat HEAD`" for Task 2 spans two commits: the fixture pair landed in 10eb3386 and the engine plus YAML in 43930170. Likewise, Task 1's YAML landed in the RED commit 927c063a. The RED evidence records are committed as `27-02-RED-T{1,2,3}.json`, which are outside the plan's `files_modified`.
2. **[Rule 2] Suppression rules carry a `check:` field.** The plan did not specify how the engine maps the four suppression rules to their built-in checks. Without `check:`, the script would need the rule ids, which breaks "the script holds no rule id". The loader rejects a check bound to two rules, and a suppression rule without forms.suppression.
3. **[Rule 2] Extra fixture cases.** The plan listed cases A-H. I added a whitespace-only reason (D, line 49) and a stacking case (I), so the D-02 stacking clause is proven by the fixture as well as by the self-test.
4. **`{rule}` placeholder in suppression messages.** This names the suppressed rule id in the finding text, and the text still comes from YAML.

## Known Stubs

None.

## Threat Flags

None. The lint reads research/ and writes only the `--json` target. T-27-04 is met: `yaml.safe_load` only, with shape validated before use. T-27-05 is met: reasonless, malformed and unknown-rule suppressions hide nothing, unused ones surface, and `suppressed` records the reason. T-27-06 is met: `git status --short research/` stays empty. T-27-07 is met: patterns are compiled once and matched per line.

## Requirements

LINT-01 is not marked complete. This plan ships the engine, the suppression grammar and one rule. LINT-01 also needs the Category 1 rules proven on `8f348be1` (27-04).

## Self-Check: PASSED

- All 7 created files exist and are tracked.
- Commits 927c063a, dcbaa2d7, 10eb3386, 43930170, 03fc9764 and 9575e316 are all ancestors of HEAD.
