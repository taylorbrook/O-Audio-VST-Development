---
phase: 27
review: 27-REVIEW.md
titles: json
findings:
  - id: CR-01
    severity: critical
    disposition: open
    title: "`coeffs-make-rt` flags legacy `juce::IIRCoefficients::make*`, which does not allocate — 30 of 52 corpus findings are false, and the message is wrong for them"
  - id: CR-02
    severity: critical
    disposition: open
    title: "The `iir-default-ctor` / `coeffs-make-rt` caveats downgrade audit-confirmed defects to `info`; the caveat matches the trap's own trigger"
  - id: WR-01
    severity: warning
    disposition: open
    title: "`setlatency-outside-processor` enclosing scope matches `AudioProcessorEditor`, crosses fence boundaries, and reports correct `prepareToPlay()` snippets at `warn`"
  - id: WR-02
    severity: warning
    disposition: open
    title: "The fixture-commit proof's \"independent\" count reuses the rule's own regexes and ignores severity, so it cannot detect a wrong rule"
  - id: WR-03
    severity: warning
    disposition: open
    title: "CHECK 12 fixtures are coupled to the live JUCE and umappp pins; a pin bump turns the corpus gate red"
  - id: WR-04
    severity: warning
    disposition: open
    title: "Impossible-state guards — `lint_doc(ctx=None)`, `run_pattern(ctx=None)`, `read_juce_pin(None)`"
  - id: IN-01
    severity: info
    disposition: open
    title: "`dep-version-mismatch` charges an ORT version to anira"
  - id: IN-02
    severity: info
    disposition: open
    title: "Banner-shaped lines anywhere in the body are exempt from every pattern rule"
  - id: IN-03
    severity: info
    disposition: open
    title: "`--only \"\"` silently runs every rule"
  - id: IN-04
    severity: info
    disposition: open
    title: "A future-dated `last_verified` is never reported"
  - id: IN-05
    severity: info
    disposition: open
    title: "Two staleness thresholds: `verify-freshness.py --check` uses 90 days, the lint and README use 180"
  - id: IN-06
    severity: info
    disposition: open
    title: "CHECK 11 compares only anchor ids, not each anchor's hub file"
open: 12
total: 12
recorded: 2026-11-18T05:08:58.232Z
---

# Phase 27: Code Review Disposition

| Finding | Severity | Disposition | Source |
|---------|----------|-------------|--------|
| CR-01 | critical | open | - |
| CR-02 | critical | open | - |
| WR-01 | warning | open | - |
| WR-02 | warning | open | - |
| WR-03 | warning | open | - |
| WR-04 | warning | open | - |
| IN-01 | info | open | - |
| IN-02 | info | open | - |
| IN-03 | info | open | - |
| IN-04 | info | open | - |
| IN-05 | info | open | - |
| IN-06 | info | open | - |

Dispositions: `open` (recorded, not yet triaged), `fixed`, `skipped`, `deferred`.
Set `deferred` by hand and put the reason in the Source cell; both are preserved. A `|` in the reason is kept as prose and escaped on the next run.
Re-running the gate keeps every row it can. A row the current review no longer reports is kept and its Source cell flagged, so a finding does not leave this record silently. ONE exception: when a finding id is REUSED by a different finding, the earlier decision cannot keep a row — the id is taken — and it is dropped. A RECORDED decision (anything but `open`) is named on the console when that happens; a row still at `open` is replaced silently, because `open` records no decision to lose.
