---
phase: 28
review: 28-REVIEW.md
titles: json
findings:
  - id: WR-01
    severity: warning
    disposition: fixed
    title: "host-logic-7-1-device-order gives the wrong channel order for `kAudioChannelLayoutTag_Emagic_Default_7_1`, contradicting the cited JUCE header and the sibling entry"
  - id: WR-02
    severity: warning
    disposition: fixed
    title: "rt-oversampler-no-chunk \"Right\" snippet loops forever on the audio thread when `maxBlock` is 0"
  - id: IN-01
    severity: info
    disposition: deferred
    title: "rt-latency-override says no C++ source declares its own `getLatencySamples()`; one does"
  - id: IN-02
    severity: info
    disposition: deferred
    title: "SmoothedValue \"Verified against\" says the early return is on exact equality"
  - id: IN-03
    severity: info
    disposition: fixed
    title: "Licensing opening bullet gives both security releases the parser hardening, but the hub's table says only 8.0.17 has it"
  - id: IN-04
    severity: info
    disposition: deferred
    title: "test-hub-structure.sh has a dead helper, a stale comment, and leaks a temp dir on every run"
  - id: IN-05
    severity: info
    disposition: deferred
    title: "Already-defended-elsewhere: the HUB-01 lint-rule anchor assertion duplicates CHECK 13, and only works while every rule's anchor is in the rt hub"
  - id: IN-06
    severity: info
    disposition: deferred
    title: "CHECK 13 self-test does not cover the \"wrong hub file\" branch or the fence-skip branch"
  - id: IN-07
    severity: info
    disposition: deferred
    title: "CHECK 13 scans for fences from line 1, but the lint starts after the frontmatter"
  - id: IN-08
    severity: info
    disposition: fixed
    title: "rt-setlatency-outside-processor marks plugins \"fixed\" that never had the defect"
open: 0
total: 10
recorded: 2026-11-18T19:54:53.607Z
---

# Phase 28: Code Review Disposition

| Finding | Severity | Disposition | Source |
|---------|----------|-------------|--------|
| WR-01 | warning | fixed | 1ae98211 (tag definition separated from the measured O-Octagon output order, cited to OutputOrder.h) |
| WR-02 | warning | fixed | 1ae98211 (maxBlock floored with juce::jmax (1, samplesPerBlock)) and the follow-up commit (member default 512, not 0, as the shipped fixes do; found by the verifier) |
| IN-01 | info | deferred | Phase 33 close-out (29 D-37) |
| IN-02 | info | deferred | Phase 33 close-out (29 D-37) |
| IN-03 | info | fixed | Opening bullet corrected (8.0.16 String input, 8.0.17 parsers) in Phase 28; 29-01: d667bc0e (surfaces table column renamed Release item, 8.0.16 String-input row with a dated git grep census) |
| IN-04 | info | deferred | Phase 33 close-out (29 D-37) |
| IN-05 | info | deferred | Phase 33 close-out (29 D-37) |
| IN-06 | info | deferred | Phase 33 close-out (29 D-37) |
| IN-07 | info | deferred | Phase 33 close-out (29 D-37) |
| IN-08 | info | fixed | 29-01: d667bc0e (the four rows read n/a (pattern correct) with Fixed in n/a; the hub legend defines the status) |

Dispositions: `open` (recorded, not yet triaged), `fixed`, `skipped`, `deferred`.
Set `deferred` by hand and put the reason in the Source cell; both are preserved. A `|` in the reason is kept as prose and escaped on the next run.
Re-running the gate keeps every row it can. A row the current review no longer reports is kept and its Source cell flagged, so a finding does not leave this record silently. ONE exception: when a finding id is REUSED by a different finding, the earlier decision cannot keep a row — the id is taken — and it is dropped. A RECORDED decision (anything but `open`) is named on the console when that happens; a row still at `open` is replaced silently, because `open` records no decision to lose.
