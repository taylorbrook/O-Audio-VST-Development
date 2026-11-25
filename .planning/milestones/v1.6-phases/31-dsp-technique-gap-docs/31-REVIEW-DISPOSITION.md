---
phase: 31
review: 31-REVIEW.md
titles: json
findings:
  - id: WR-01
    severity: warning
    disposition: open
    title: "Sampler doc states the cap-15 and cap-14 steal outcomes as unconditional; both hold only in a worst case"
  - id: WR-02
    severity: warning
    disposition: open
    title: "A7 scope check reads the per-commit file list without checking `git show`'s exit status, so it still passes vacuously (residual of the WR-06 class)"
  - id: IN-01
    severity: info
    disposition: open
    title: "Karplus–Strong As Built row puts the start of mode stacking at the clamp onset"
  - id: IN-02
    severity: info
    disposition: open
    title: "CR-01 decoy injects all three GIT_* variables at once, so the original leak path is never reproduced and the decoy-HEAD check cannot fire"
  - id: IN-03
    severity: info
    disposition: open
    title: "A5 body-URL check sees only `http(s)://` URLs; a scheme-less DOI or a name-only citation still slips past the PD-10 cap"
  - id: IN-04
    severity: info
    disposition: open
    title: "Voice-allocation \"Where the fade lives\" calls the 2 ms tail \"the port's\" two paragraphs after saying it is not in the port"
  - id: IN-05
    severity: info
    disposition: open
    title: "Analog-EQ alternative still titled \"Transformer or valve stage models\" but now describes only the transformer, and repeats itself"
  - id: CR-01
    severity: critical
    disposition: fixed
    title: "Temp-repo git calls inherit GIT_DIR / GIT_INDEX_FILE and write into the caller's repository or index"
  - id: WR-03
    severity: warning
    disposition: fixed
    title: "Sibling link sends \"the port's 2 ms raised cosine\" to the additive doc, which does not describe it"
  - id: WR-04
    severity: warning
    disposition: fixed
    title: "Sampler doc describes the voice cap as working; the voice-allocation doc records that it does not hold"
  - id: WR-05
    severity: warning
    disposition: fixed
    title: "Analog-EQ doc cites a fourth external source outside Sources, bypassing the three-external cap (PD-10)"
  - id: WR-06
    severity: warning
    disposition: fixed
    title: "A7 commit-scope check passes vacuously when `git log` fails in `--doc` mode"
  - id: IN-06
    severity: info
    disposition: fixed
    title: "Cargo-culted pattern — `scratch()` round-trips each mutation through a temp file and guards nothing"
open: 7
total: 13
recorded: 2026-11-21T17:32:02.598Z
---

# Phase 31: Code Review Disposition

| Finding | Severity | Disposition | Source |
|---------|----------|-------------|--------|
| WR-01 | warning | open | - |
| WR-02 | warning | open | - |
| IN-01 | info | open | - |
| IN-02 | info | open | - |
| IN-03 | info | open | - |
| IN-04 | info | open | - |
| IN-05 | info | open | - |
| CR-01 | critical | fixed | 31-18 ccb28622 (not in the current review) |
| WR-03 | warning | fixed | 31-17 86ff69ff (not in the current review) |
| WR-04 | warning | fixed | 31-17 4d7065c4 (not in the current review) |
| WR-05 | warning | fixed | 31-17 4927ad9f; 31-18 cc7f10d3 (not in the current review) |
| WR-06 | warning | fixed | 31-18 cc7f10d3 (not in the current review) |
| IN-06 | info | fixed | 31-18 cc7f10d3 (not in the current review) |

Dispositions: `open` (recorded, not yet triaged), `fixed`, `skipped`, `deferred`.
Set `deferred` by hand and put the reason in the Source cell; both are preserved. A `|` in the reason is kept as prose and escaped on the next run.
Re-running the gate keeps every row it can. A row the current review no longer reports is kept and its Source cell flagged, so a finding does not leave this record silently. ONE exception: when a finding id is REUSED by a different finding, the earlier decision cannot keep a row — the id is taken — and it is dropped. A RECORDED decision (anything but `open`) is named on the console when that happens; a row still at `open` is replaced silently, because `open` records no decision to lose.
