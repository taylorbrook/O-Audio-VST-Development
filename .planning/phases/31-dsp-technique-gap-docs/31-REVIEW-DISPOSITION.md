---
phase: 31
review: 31-REVIEW.md
titles: json
findings:
  - id: CR-01
    severity: critical
    disposition: open
    title: "Temp-repo git calls inherit GIT_DIR / GIT_INDEX_FILE and write into the caller's repository or index"
  - id: WR-01
    severity: warning
    disposition: open
    title: "Negative controls are vacuous or missing for at least nine predicates; the \"one NEGCTL per predicate\" claim is false"
  - id: WR-02
    severity: warning
    disposition: open
    title: "Additive doc misstates the maximum spectral tilt"
  - id: WR-03
    severity: warning
    disposition: open
    title: "Sibling link sends \"the port's 2 ms raised cosine\" to the additive doc, which does not describe it"
  - id: WR-04
    severity: warning
    disposition: open
    title: "Sampler doc describes the voice cap as working; the voice-allocation doc records that it does not hold"
  - id: WR-05
    severity: warning
    disposition: open
    title: "Analog-EQ doc cites a fourth external source outside Sources, bypassing the three-external cap (PD-10)"
  - id: WR-06
    severity: warning
    disposition: open
    title: "A7 commit-scope check passes vacuously when `git log` fails in `--doc` mode"
  - id: IN-01
    severity: info
    disposition: open
    title: "Additive doc simplifies the stock steal order to \"stops the oldest voice\""
  - id: IN-02
    severity: info
    disposition: open
    title: "Sampler doc links the anti-alias one-pole to the SVF doc, which describes a different filter for that plugin"
  - id: IN-03
    severity: info
    disposition: open
    title: "Karplus–Strong modal clamp onset names Bb6 where the first clamped note is B6"
  - id: IN-04
    severity: info
    disposition: open
    title: "Smaller gate-script robustness gaps"
  - id: IN-05
    severity: info
    disposition: open
    title: "`python3 -I` hides a user-site PyYAML; the import failure exits 1, which the contract reserves for \"a FAIL\""
  - id: IN-06
    severity: info
    disposition: open
    title: "Cargo-culted pattern — `scratch()` round-trips each mutation through a temp file and guards nothing"
open: 13
total: 13
recorded: 2026-11-21T14:26:22.947Z
---

# Phase 31: Code Review Disposition

| Finding | Severity | Disposition | Source |
|---------|----------|-------------|--------|
| CR-01 | critical | open | - |
| WR-01 | warning | open | - |
| WR-02 | warning | open | - |
| WR-03 | warning | open | - |
| WR-04 | warning | open | - |
| WR-05 | warning | open | - |
| WR-06 | warning | open | - |
| IN-01 | info | open | - |
| IN-02 | info | open | - |
| IN-03 | info | open | - |
| IN-04 | info | open | - |
| IN-05 | info | open | - |
| IN-06 | info | open | - |

Dispositions: `open` (recorded, not yet triaged), `fixed`, `skipped`, `deferred`.
Set `deferred` by hand and put the reason in the Source cell; both are preserved. A `|` in the reason is kept as prose and escaped on the next run.
Re-running the gate keeps every row it can. A row the current review no longer reports is kept and its Source cell flagged, so a finding does not leave this record silently. ONE exception: when a finding id is REUSED by a different finding, the earlier decision cannot keep a row — the id is taken — and it is dropped. A RECORDED decision (anything but `open`) is named on the console when that happens; a row still at `open` is replaced silently, because `open` records no decision to lose.
