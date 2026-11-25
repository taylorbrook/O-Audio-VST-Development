---
phase: 27-corpus-contract-lint-baseline
plan: 03
subsystem: research-tooling
status: complete
tags: [research-corpus, contract, hub-anchors, suppression, banner, callout, citations, staleness]
requires:
  - "27-02: research-lint-rules.yaml forms (suppression, anchor, banner, callout, memory_citation) and hubs (24 anchors); --list-rules / --list-anchors"
provides:
  - "research/README.md: corpus contract (TOOL-08 / SC1), no frontmatter, out of the index"
  - "Hub-anchor table: one `| `<anchor-id>` | <hub file> | <topic> |` row per reserved anchor (24), parsed by 27-07 CHECK 11"
  - "Lint-rules table: one `| `<rule-id>` | <severity> | <checks> |` row per Phase 27 rule id (21), parsed by 27-07 CHECK 11"
affects:
  - "27-04/05/06: rule severities and descriptions in the README table; any severity change must update the row"
  - "27-07: CHECK 11 asserts README tables equal --list-anchors / --list-rules"
  - "Phase 28 hub authors (anchor form, reserved ids); Phase 29 (banner, callout, suppression forms)"
tech-stack:
  added: []
  patterns:
    - "Examples of record are copied verbatim from registry good samples, inside fenced markdown blocks"
key-files:
  created:
    - research/README.md
  modified: []
decisions:
  - "README documents the registry as it runs: the callout hub path may carry ../ for subdirectory docs (forms.callout), anchors accept only rt-/lic-/host- and a fourth hub must extend forms.anchor"
  - "Discovery effect documented from discover-resources.py: plan-unbuilt is demoted x0.5 alongside stale/historical/snapshot (the plan context listed only three)"
  - "Staleness section states verify-freshness.py stamps both last_verified and juce_version and only rewrites existing lines, so an unstamped doc needs both lines inserted first"
metrics:
  duration: "~3 min of commits (04:07-04:10 UTC), plus reading"
  completed: 2026-11-18
estimate:
  tokens: 35000
  tasks: 2
actuals:
  tokens: 5300
  tasks: 2
  commits: 3
plan_head_before: c8a82440d6dc717e24eb3052587d91ae3c43c487
plan_head_after: a9fe3905ebc3a2e26de834be9003f35860529ac3
---

# Phase 27 Plan 03: research/README.md corpus contract Summary

`research/README.md` is the written corpus contract. It covers the 16 schema 1.1.0 fields, the 8 status values with banner Word and discovery effect, the banner, Corrected callout and suppression forms (examples of record verbatim), citations, staleness, the 24 reserved hub anchors, and the 21 Phase 27 lint rules. It has no frontmatter and stays out of the index.

## Commits

| Task | Commit | Files |
|------|--------|-------|
| 1 (tracer) hub anchors and forms | ec2d13ef | research/README.md |
| 2 fields, status, citations, staleness, rules, usage | a9fe3905 | research/README.md |

`commits: 3` is the measured `rev-list --count c8a82440..a9fe3905`. Two are this plan's. The third, bd794fc2, is an O-ParametricEQ commit from another live session that landed between the two tasks.

## Verification

| Check | Result |
|-------|--------|
| Anchor-set diff, README rows vs `--list-anchors` | empty, rc 0 (24 rows, rt 9 / lic 7 / host 8, no duplicates) |
| Ten required headings present | all present |
| Every `--list-rules` id has a README row | rc 0 (5 registered today, all present) |
| Rule-row grep for the 21 ids | 21 |
| Status-value rows in `## Status values` | 8 |
| `head -1` | `# Research corpus contract` |
| Examples of record (banner, suppression, callout link) | 1 / 1 / 1 |
| `180` / `never-verified` / `U+2014` / `code point` / `UNVERIFIED` | 2 / 2 / 3 / 2 / 1 |
| `/Users/` in README | 0 |
| Duplicate ids across README tables | none |
| `research/README.md` in `.claude/resource-index.json` | absent (assert rc 0) |
| `bash .claude/scripts/check-research-corpus.sh` | rc 0 after each task (`PASS — 101 research docs, baseline 13, 88 indexed, 17 excluded`) |

Tracer gate (Task 1): ran in end-of-phase mode with automated verify. The verify was re-run end to end and passed, so execution expanded to Task 2.

## Deviations from Plan

1. **[Rule 1] Discovery effect for `plan-unbuilt`.** The plan context listed only stale, historical and snapshot as demoted. `discover-resources.py` `STATUS_DEMOTE` and 26 D-04 also demote `plan-unbuilt` ×0.5. The README follows the code.
2. **[Rule 2] Stamping detail.** `verify-freshness.py` stamps `juce_version` (to the pin) as well as `last_verified`. It only rewrites existing lines. The README says so, because otherwise an author would run it on an unstamped doc, see nothing change, and get no error.
3. **[Rule 2] Callout hub path for subdirectory docs.** `forms.callout` accepts `(../)*<hub>.md`. The README documents `../` for docs under `research/<subdir>/`.

## Forward references (true once later Phase 27 plans land)

- `## Running the lint` says `check-research-corpus.sh` runs the lint in report mode. That wiring lands in 27-07. Today the script carries only a placeholder comment (line 1349).
- 16 of the 21 rule rows describe rules that 27-04, 27-05 and 27-06 will add. The README says that an id `--list-rules` does not yet print is reserved. The `--today` and `--memory-dir` flags those plans add are not documented. They should be added to `## Running the lint` when they land.

## Requirements

TOOL-08 was **not** ticked. Its SC1 index-absence assertion lands in 27-07 CHECK 11.

## Known Stubs

None.

## Threat Flags

None. T-27-08 mitigated: memory is cited by slug only, the memory directory is described in words, and 0 `/Users/` occurrences were found. T-27-09 mitigated: the anchor-set diff against `--list-anchors` is empty, the examples of record are the registry's own good samples, and every registered rule id has a row.

## Self-Check: PASSED

- research/README.md exists and is tracked.
- ec2d13ef and a9fe3905 are ancestors of HEAD.
