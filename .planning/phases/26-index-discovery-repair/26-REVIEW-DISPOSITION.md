---
phase: 26
review: 26-REVIEW.md
titles: json
findings:
  - id: CR-02
    severity: critical
    disposition: fixed
    title: "verify-freshness rewrites lines outside the frontmatter and can delete a frontmatter line"
  - id: CR-04
    severity: critical
    disposition: fixed
    title: "The pre-flight misses a valid-schema `$ref`, and every doc that carries the referencing field drops out of the index with exit 0"
  - id: WR-01
    severity: warning
    disposition: open
    title: "Unknown frontmatter keys are dropped silently, so `plugin:` typos lose the plugin boost"
  - id: WR-02
    severity: warning
    disposition: open
    title: "verify-freshness exits 0 when nothing was stamped"
  - id: WR-03
    severity: warning
    disposition: open
    title: "The `--juce-version` override is not validated"
  - id: WR-05
    severity: warning
    disposition: open
    title: "inject-context.py exits 1 at import when PyYAML is missing"
  - id: WR-06
    severity: warning
    disposition: open
    title: "The hard-coded-literal check in test-verify-freshness skips any line containing `#`"
  - id: WR-07
    severity: warning
    disposition: open
    title: "The validator still has no schema pre-flight: a broken schema crashes it with a traceback and exit 1 (CR-03 residual)"
  - id: IN-01
    severity: info
    disposition: open
    title: "discover-resources CLI fails with a traceback (exit 1) on a non-UTF-8 manifest"
  - id: IN-02
    severity: info
    disposition: open
    title: "Neither test script is run by any runner or by the gate"
  - id: IN-03
    severity: info
    disposition: open
    title: "The self-test summary always says \"positive control passed\""
  - id: IN-04
    severity: info
    disposition: open
    title: "\"Updated … (JUCE x)\" is printed when no juce_version line exists"
  - id: IN-05
    severity: info
    disposition: open
    title: "The index `path` pattern admits `..`, and inject-context reads whatever path the index names"
  - id: IN-07
    severity: info
    disposition: open
    title: "batch_update reads files without error handling"
  - id: IN-08
    severity: info
    disposition: open
    title: "`first_line()` is duplicated, and neither copy bounds the message length"
  - id: CR-03
    severity: critical
    disposition: fixed
    title: "The 26-08 per-doc catch-all turns failures that hit every doc into an empty index, with exit 0 from both the generator and the regen hook"
  - id: CR-01
    severity: critical
    disposition: fixed
    title: "An impossible date in any doc crashes the generator and validator, and the regen hook hides it"
  - id: WR-04
    severity: warning
    disposition: fixed
    title: "Regen hook ignores the generator's exit code"
  - id: IN-06
    severity: info
    disposition: skipped
    title: "Generator checks for jsonschema but not PyYAML"
open: 13
total: 19
recorded: 2026-11-18T01:21:02.873Z
---

# Phase 26: Code Review Disposition

| Finding | Severity | Disposition | Source |
|---------|----------|-------------|--------|
| CR-02 | critical | fixed | 27-01: 27e7edfd (fix), 265fadd4 (CHECK 10 gate) |
| CR-04 | critical | fixed | 27-01: e6cf3ec1 (fix), 42ae888e (CHECK 4 R1/R2 gate) |
| WR-01 | warning | open | - |
| WR-02 | warning | open | - |
| WR-03 | warning | open | - |
| WR-05 | warning | open | - |
| WR-06 | warning | open | - |
| WR-07 | warning | open | - |
| IN-01 | info | open | - |
| IN-02 | info | open | - |
| IN-03 | info | open | - |
| IN-04 | info | open | - |
| IN-05 | info | open | - |
| IN-07 | info | open | - |
| IN-08 | info | open | - |
| CR-03 | critical | fixed | 26-09: 2268b9c4, 472ae7b0, 2c919ca1; confirmed by re-review 2026-11-18; leftovers re-filed as CR-04 and WR-07 (not in the current review) |
| CR-01 | critical | fixed | 26-08: 8910562b; confirmed by re-review 2026-11-18 (not in the current review) |
| WR-04 | warning | fixed | 26-08: 03a137eb; confirmed by re-review 2026-11-18 (but see CR-03) (not in the current review) |
| IN-06 | info | skipped | not fixed; re-filed as CR-03 in the 2026-11-18 re-review (not in the current review) |

Dispositions: `open` (recorded, not yet triaged), `fixed`, `skipped`, `deferred`.
Set `deferred` by hand and put the reason in the Source cell; both are preserved. A `|` in the reason is kept as prose and escaped on the next run.
Re-running the gate keeps every row it can. A row the current review no longer reports is kept and its Source cell flagged, so a finding does not leave this record silently. ONE exception: when a finding id is REUSED by a different finding, the earlier decision cannot keep a row — the id is taken — and it is dropped. A RECORDED decision (anything but `open`) is named on the console when that happens; a row still at `open` is replaced silently, because `open` records no decision to lose.
