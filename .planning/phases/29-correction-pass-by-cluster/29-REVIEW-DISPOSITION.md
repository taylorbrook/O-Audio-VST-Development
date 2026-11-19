---
phase: 29
review: 29-REVIEW.md
titles: json
findings:
  - id: WR-01
    severity: warning
    disposition: open
    title: "Narrowed caveats still downgrade contrary and advisory notes; bad samples pin only the two old phrasings"
  - id: WR-02
    severity: warning
    disposition: open
    title: "Gate G2 passes any doc whose findings were downgraded to info or suppressed; new suppressions are not accounted"
  - id: WR-03
    severity: warning
    disposition: open
    title: "Gate G10 never checks that a `current claim` / `instruction` hit was actually edited"
  - id: WR-04
    severity: warning
    disposition: open
    title: "Corrected `BBDDelay::prepare()` never sizes the delay line, so the delay is inert"
  - id: WR-05
    severity: warning
    disposition: open
    title: "`TapeDelay::processSample` indexes a 2-element filter array with an unchecked channel, and its LFOs run at 2x in stereo"
  - id: WR-06
    severity: warning
    disposition: open
    title: "Corrected vocoder still reads `envelopes[i]` out of range when carriers outnumber bands"
  - id: WR-07
    severity: warning
    disposition: open
    title: "The binaural UPOLS FFT is too short for non-power-of-two host block sizes"
  - id: WR-08
    severity: warning
    disposition: open
    title: "`juce8-multichannel-spatial-audio.md` marked current at 8.0.15 but cites source paths that do not exist in 8.0.15"
  - id: WR-09
    severity: warning
    disposition: open
    title: "The microtonality As Built row claims `WtSynthesiser.h` ships in O-GranulatorInstrument"
  - id: IN-01
    severity: info
    disposition: open
    title: "Absolute home paths remain in docs this phase edited (public repo)"
  - id: IN-02
    severity: info
    disposition: open
    title: "SC2 in `test-phase29-corrections.sh` checks only the first class row of a removed line and can mis-parse diff headers"
  - id: IN-03
    severity: info
    disposition: open
    title: "SC3 content assertions are substring presence checks; dead code in the negative-control loop"
  - id: IN-04
    severity: info
    disposition: open
    title: "Two copies of the class table with no sync check"
  - id: IN-05
    severity: info
    disposition: open
    title: "Self-test S7 is still corpus-data dependent"
  - id: IN-06
    severity: info
    disposition: open
    title: "A second, uncontracted \"Corrected\" form is invisible to G6 and the README contract"
  - id: IN-07
    severity: info
    disposition: open
    title: "The iir caveat comment says \"callout line ending in a link\" but the pattern is not end-anchored"
  - id: IN-08
    severity: info
    disposition: open
    title: "`29-gate.py` CLI and error-path rough edges"
  - id: IN-09
    severity: info
    disposition: open
    title: "`LookAheadCompressor` divides by zero for a look-ahead under one sample"
  - id: IN-10
    severity: info
    disposition: open
    title: "The binaural filter load does not check filter length against the partition"
  - id: IN-11
    severity: info
    disposition: open
    title: "`UpdateChecker` notification logic"
open: 20
total: 20
recorded: 2026-11-19T04:29:15.694Z
---

# Phase 29: Code Review Disposition

| Finding | Severity | Disposition | Source |
|---------|----------|-------------|--------|
| WR-01 | warning | open | - |
| WR-02 | warning | open | - |
| WR-03 | warning | open | - |
| WR-04 | warning | open | - |
| WR-05 | warning | open | - |
| WR-06 | warning | open | - |
| WR-07 | warning | open | - |
| WR-08 | warning | open | - |
| WR-09 | warning | open | - |
| IN-01 | info | open | - |
| IN-02 | info | open | - |
| IN-03 | info | open | - |
| IN-04 | info | open | - |
| IN-05 | info | open | - |
| IN-06 | info | open | - |
| IN-07 | info | open | - |
| IN-08 | info | open | - |
| IN-09 | info | open | - |
| IN-10 | info | open | - |
| IN-11 | info | open | - |

Dispositions: `open` (recorded, not yet triaged), `fixed`, `skipped`, `deferred`.
Set `deferred` by hand and put the reason in the Source cell; both are preserved. A `|` in the reason is kept as prose and escaped on the next run.
Re-running the gate keeps every row it can. A row the current review no longer reports is kept and its Source cell flagged, so a finding does not leave this record silently. ONE exception: when a finding id is REUSED by a different finding, the earlier decision cannot keep a row — the id is taken — and it is dropped. A RECORDED decision (anything but `open`) is named on the console when that happens; a row still at `open` is replaced silently, because `open` records no decision to lose.
