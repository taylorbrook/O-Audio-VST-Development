---
phase: 27
review: 27-REVIEW.md
titles: json
findings:
  - id: CR-01
    severity: critical
    disposition: fixed
    title: "`coeffs-make-rt` flags legacy `juce::IIRCoefficients::make*`, which does not allocate — 30 of 52 corpus findings are false, and the message is wrong for them"
  - id: CR-02
    severity: critical
    disposition: fixed
    title: "The `iir-default-ctor` / `coeffs-make-rt` caveats downgrade audit-confirmed defects to `info`; the caveat matches the trap's own trigger"
  - id: WR-01
    severity: warning
    disposition: deferred
    title: "`setlatency-outside-processor` enclosing scope matches `AudioProcessorEditor`, crosses fence boundaries, and reports correct `prepareToPlay()` snippets at `warn`"
  - id: WR-02
    severity: warning
    disposition: fixed
    title: "The fixture-commit proof's \"independent\" count reuses the rule's own regexes and ignores severity, so it cannot detect a wrong rule"
  - id: WR-03
    severity: warning
    disposition: deferred
    title: "CHECK 12 fixtures are coupled to the live JUCE and umappp pins; a pin bump turns the corpus gate red"
  - id: WR-04
    severity: warning
    disposition: deferred
    title: "Impossible-state guards — `lint_doc(ctx=None)`, `run_pattern(ctx=None)`, `read_juce_pin(None)`"
  - id: IN-01
    severity: info
    disposition: deferred
    title: "`dep-version-mismatch` charges an ORT version to anira"
  - id: IN-02
    severity: info
    disposition: deferred
    title: "Banner-shaped lines anywhere in the body are exempt from every pattern rule"
  - id: IN-03
    severity: info
    disposition: deferred
    title: "`--only \"\"` silently runs every rule"
  - id: IN-04
    severity: info
    disposition: deferred
    title: "A future-dated `last_verified` is never reported"
  - id: IN-05
    severity: info
    disposition: deferred
    title: "Two staleness thresholds: `verify-freshness.py --check` uses 90 days, the lint and README use 180"
  - id: IN-06
    severity: info
    disposition: deferred
    title: "CHECK 11 compares only anchor ids, not each anchor's hub file"
open: 0
total: 12
recorded: 2026-11-18T05:08:58.232Z
---

# Phase 27: Code Review Disposition

| Finding | Severity | Disposition | Source |
|---------|----------|-------------|--------|
| CR-01 | critical | fixed | 27-08: ea962a4c (coeffs-make-rt exempts legacy juce::IIRCoefficients; 30 negative rows pin it in the 8f348be1 proof) |
| CR-02 | critical | fixed | 27-08: fc621335 (caveats keep only fix evidence; proof step (g) fails an audit row at info) |
| WR-01 | warning | deferred | Phase 33 close-out (before LINT-04 strict) or /gsd-code-review 27 --fix. Needs an engine change to the enclosing search (bound it to the hit's fence, anchor ok on the AudioProcessor base, treat a prepareToPlay definition as processor scope), outside this gap's rule-data scope; non-blocking per 27-VERIFICATION (every audit row still at warn or higher). Known false warns in the 27-09 baseline: fft-artifact-prevention.md:648 and :655, saf-juce-integration-guide.md:1049, dsp-click-prevention-debugging.md:382, O-Contrabass-bass-waveguide-stability.md:477. These are correct prepareToPlay code; Phase 29 correctors do not rewrite them for this rule |
| WR-02 | warning | fixed | 27-08: ea962a4c (negative and refuted rows must not be reported; vacuity guard), fc621335 (severity assertion; header says (f) proves the engine, not the patterns); WR-01's prepareToPlay rows join the negative set when WR-01 is fixed |
| WR-03 | warning | deferred | Before any JUCE pin bump (8.0.16 / 8.0.17 is a deferred decision) or umappp pin bump: the plan that bumps the pin moves CHECK 12's fixture runs to a frozen root first; otherwise Phase 33 close-out. CHECK 12 is green while the pins equal the fixtures (JUCE 8.0.15, umappp 3.3.2) |
| WR-04 | warning | deferred | Phase 33 close-out or /gsd-code-review 27 --fix. Necessity cleanup (make ctx required in lint_doc, drop run_pattern's unused ctx and read_juce_pin's root-is-None branch); no behaviour change today |
| IN-01 | info | deferred | Phase 29. framework-updates-2026-07.md:57 (anira 1.26.0, the ORT-coupled number) is a known dep-version-mismatch false positive in the baseline; suppress it with a reason when that doc is corrected, or narrow the attribution window at Phase 33 |
| IN-02 | info | deferred | Phase 33 (before LINT-04 strict). Scope the banner exemption to the post-H1 banner candidate; Phase 29 writes the banners, so the exemption is settled after them |
| IN-03 | info | deferred | Phase 33 close-out or /gsd-code-review 27 --fix. Treat --only with an empty value as a usage error (exit 1) |
| IN-04 | info | deferred | Phase 33 close-out or /gsd-code-review 27 --fix. Report a future-dated last_verified (negative day count) instead of reading it as fresh; the LINT-03 boundary below zero |
| IN-05 | info | deferred | Phase 33 close-out. Align verify-freshness.py --check (90 days) with the lint and README (180 days, D-10); Phase 27 left verify-freshness's own threshold unchanged (27-PATTERNS) |
| IN-06 | info | deferred | Phase 28 (when the hub anchors land) or Phase 33. CHECK 11 should compare (anchor, hub file) pairs, not anchor ids alone |

Dispositions: `open` (recorded, not yet triaged), `fixed`, `skipped`, `deferred`.
Set `deferred` by hand and put the reason in the Source cell; both are preserved. A `|` in the reason is kept as prose and escaped on the next run.
Re-running the gate keeps every row it can. A row the current review no longer reports is kept and its Source cell flagged, so a finding does not leave this record silently. ONE exception: when a finding id is REUSED by a different finding, the earlier decision cannot keep a row — the id is taken — and it is dropped. A RECORDED decision (anything but `open`) is named on the console when that happens; a row still at `open` is replaced silently, because `open` records no decision to lose.
