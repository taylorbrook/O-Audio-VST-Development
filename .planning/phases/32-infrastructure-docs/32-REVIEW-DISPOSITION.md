---
phase: 32
review: 32-REVIEW.md
titles: json
findings:
  - id: WR-01
    severity: warning
    disposition: open
    title: "The real-doc per-doc loop and the phase-invariant block cannot be reached by any control or by the sweep (the CENSUS_ATTRS bug class)"
  - id: WR-02
    severity: warning
    disposition: open
    title: "A7 never sees inline memory citations; five live occurrences in the real docs are neither resolved nor copy-checked"
  - id: WR-03
    severity: warning
    disposition: open
    title: "The A3 INFRA-06 census integer check passes rows that are missing cells"
  - id: WR-04
    severity: warning
    disposition: open
    title: "The table parsers assume a separator row and stop at the first blank line, so malformed Sources rows escape A2 and A5"
  - id: WR-05
    severity: warning
    disposition: open
    title: "The PD-10 window controls take their length from `NGRAM`, so \"8 fails / 7 passes\" is enforced only by the message text"
  - id: IN-01
    severity: info
    disposition: open
    title: "`PHASE_SUBJ_RE` misses breaking-change and revert subjects, so they bypass the A9 scope ban"
  - id: IN-02
    severity: info
    disposition: open
    title: "`commit_files` uses the user's global git config"
  - id: IN-03
    severity: info
    disposition: open
    title: "`LINECITE_RE` flags URL ports as line citations"
  - id: IN-04
    severity: info
    disposition: open
    title: "A missing memory dir skips A7 silently and the gate still exits 0"
  - id: IN-05
    severity: info
    disposition: open
    title: "The temp-repo steps do not stop on failure and set no ceiling directory"
  - id: IN-06
    severity: info
    disposition: open
    title: "The `Foo.h:L120` citation form has no control"
  - id: IN-07
    severity: info
    disposition: open
    title: "Dead constants `NONREPO_ROLES` and `SIX_NAMES`"
  - id: IN-08
    severity: info
    disposition: open
    title: "Sweep quality nits"
open: 13
total: 13
recorded: 2026-11-22T06:47:32.782Z
---

# Phase 32: Code Review Disposition

| Finding | Severity | Disposition | Source |
|---------|----------|-------------|--------|
| WR-01 | warning | open | - |
| WR-02 | warning | open | - |
| WR-03 | warning | open | - |
| WR-04 | warning | open | - |
| WR-05 | warning | open | - |
| IN-01 | info | open | - |
| IN-02 | info | open | - |
| IN-03 | info | open | - |
| IN-04 | info | open | - |
| IN-05 | info | open | - |
| IN-06 | info | open | - |
| IN-07 | info | open | - |
| IN-08 | info | open | - |

Dispositions: `open` (recorded, not yet triaged), `fixed`, `skipped`, `deferred`.
Set `deferred` by hand and put the reason in the Source cell; both are preserved. A `|` in the reason is kept as prose and escaped on the next run.
Re-running the gate keeps every row it can. A row the current review no longer reports is kept and its Source cell flagged, so a finding does not leave this record silently. ONE exception: when a finding id is REUSED by a different finding, the earlier decision cannot keep a row — the id is taken — and it is dropped. A RECORDED decision (anything but `open`) is named on the console when that happens; a row still at `open` is replaced silently, because `open` records no decision to lose.
