---
phase: 31-dsp-technique-gap-docs
plan: 01b
subsystem: research-corpus
tags: [manifest, pin, source-inventory, candidates, lead-corrections, dsp]

requires:
  - phase: 31-dsp-technique-gap-docs
    provides: "31-01: PIN a938612e01d3, versions head, Skipped table, test-phase31-gap-docs.sh"
provides:
  - "31-MANIFEST.md complete at PIN a938612e01d3: Docs table, 47 versions rows, 9 technique introductions, 17 lead corrections, 11 Sources and 11 Candidates sections, DSP-05 digest split"
  - "308 in-rows that resolve at PIN, none dirty; 60 verified candidates (57 plugin, 3 module) each anchored by a token git grep -F finds at PIN; 49 dropped with reasons"
affects: [31-02, 31-03, 31-04, 31-05, 31-06, 31-07, 31-08, 31-09, 31-10, 31-11, 31-12, 31-13, 31-14, 31-15, 31-16]

actuals:
  tokens: 24900
  tasks: 2
  commits: 3
plan_head_before: 96ae2c941445015d9ad27293a8cf6aef0b2e17a6
plan_head_after: fa16bcbc9d759c0c97694a44d73f424e00fde573

tech-stack:
  added: []
  patterns:
    - "The generator always rebuilds from the 31-01 manifest commit (c1854692), so a wider doc set only adds lines; the diff from 31-01 has 0 removed lines"
    - "Git wildcard pathspecs must match the whole path: scope greps use 'plugins/*/Source/*', not 'plugins/*/Source'"

key-files:
  created:
    - .planning/phases/31-dsp-technique-gap-docs/31-01b-SUMMARY.md
  modified:
    - .planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md

key-decisions:
  - "O-MultiBandCompressor MS_MODE was introduced in 1.0.0 (CHANGELOG 1.0.0; git log -S MS_MODE 5e037c1f, 5423a5e0), not 1.7.0"
  - "O-Gain is a verified DSP-07 candidate: processor VU 300 ms and K-weighted BS.1770 LUFS ship; true-peak does not (sample peak only, WR-03). The D-09 LUFS-not-built lead is refuted"
  - "Further verified plugins found by the scope rules (D-05): O-Bass and O-FreqPulse (DSP-01a), O-Detune (DSP-01c, 1/sqrt2), O-Bells (DSP-04 sine partial bank), O-Bowed (DSP-09 KS sympathetic strings)"
  - "compressor-unit is verified for DSP-01b on a shared detector design with O-Comp; O-Marimba is dropped there (no key bus or key filter of its own)"
  - "O-GranulatorInstrument is verified for DSP-06 per D-18: its own VoiceAllocator ports the WtSynthesiser policy and instantiates no synthesiser class"
  - "5 of the nine SC1 plugins use the stock synthesiser (CONTEXT said 7, RESEARCH said 6)"

requirements-completed: []

coverage:
  - id: D1
    description: "Manifest completed at the 31-01 PIN with every item 2 and 4-8 section"
    requirement: "DSP-01"
    verification:
      - kind: other
        ref: "Task 2 automated commands 1-3 (in-rows resolve, none dirty, sections-ok)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Pre-doc phase test run still exits 1 with exactly eleven missing-file FAILs"
    verification:
      - kind: integration
        ref: "bash .claude/scripts/tests/test-phase31-gap-docs.sh"
        status: pass
    human_judgment: false

duration: 17min
completed: 2026-11-20
status: complete
---

# Phase 31 Plan 01b: Source manifest completion Summary

**The manifest is now complete at PIN `a938612e01d3`. It holds 308 pin-resolved in-rows, 60 verified candidates (each anchored by a grep token found at the PIN) and 49 dropped ones, 17 lead corrections, and a settled O-MultiBandCompressor M/S version (1.0.0). It also adds two candidates the leads missed: O-Gain ships LUFS, and O-Bells is an additive partial bank.**

## Performance

- **Duration:** about 17 min
- **Started:** 2026-11-21T02:17:16Z
- **Completed:** 2026-11-21T02:34:00Z
- **Tasks:** 2 of 2
- **Files modified:** 1 (the manifest)

## Per-doc counts

| Doc | Sources in | Sources out | Verified | Dropped |
|---|---|---|---|---|
| DSP-01a | 23 | 12 | 3 | 3 |
| DSP-01b | 18 | 8 | 3 | 3 |
| DSP-01c | 17 | 16 | 8 | 8 |
| DSP-02 | 17 | 8 | 3 | 0 |
| DSP-03 | 20 | 12 | 4 | 18 |
| DSP-04 | 16 | 13 | 2 | 6 |
| DSP-05 | 85 | 67 | 3 | 6 |
| DSP-06 | 53 | 1 | 21 | 1 |
| DSP-07 | 25 | 10 | 8 | 1 |
| DSP-08 | 12 | 4 | 3 | 0 |
| DSP-09 | 22 | 12 | 2 | 3 |

Verified sets:
- DSP-01a: O-MultiBandCompressor, O-Bass, O-FreqPulse.
- DSP-01b: O-Comp, O-MultiBandCompressor, `modules/effects/compressor-unit`.
- DSP-01c: O-MultiBandCompressor (1/sqrt2), O-Detune (1/sqrt2), O-Bowed, O-Contrabass, O-Gain, O-Prism, O-Strata, O-Wind (all 0.5).
- DSP-02: O-simpleSubtractive, O-Prism, O-Strata.
- DSP-03: O-simpleSubtractive, O-Prism, O-Strata, O-simpleSampler.
- DSP-04: O-simpleAdditive, O-Bells.
- DSP-05: O-MicrotonalSampler, O-simpleSampler, O-simpleBeatmaker.
- DSP-06: 21 plugins.
- DSP-07: O-Comp, O-MultiBandCompressor, O-AnalogEQ, O-ParametricEQ, O-AnalogSaturation, O-Marimba, O-Gain, `modules/metering/vu-meter`.
- DSP-08: O-AnalogEQ, O-Marimba, `modules/effects/analog-eq-unit`.
- DSP-09: O-simplePhysicalModelSynth, O-Bowed.

All nine SC1 plugins are verified at least once. O-simpleDrumMachine (🚧 Stage 1) is dropped per PD-14 wherever it appears.

## Lead-correction verdicts

1. MBC sources at `Source/`: changed (`Source/DSP/`).
2. `LagrangeInterpolation.h` at `Source/`: changed (`Source/dsp/`).
3. vu-meter in O-ParametricEQ: refuted.
4. Processor meter ballistics in Comp / MBC / AEQ: refuted (block peaks; only O-Gain has processor ballistics).
5. analog-eq-unit `make*` in `process()` plus the String concatenation: confirmed.
6. note-expression has 15 consumers: changed (13 plugins + 2 render harnesses).
7. Stock-synthesiser count among the nine: changed (5; O-simpleBeatmaker comment-only).
8. M/S introduced in 1.7.0: refuted (1.0.0).
9. No streaming: confirmed.
10. No true-peak: confirmed.
11. No LUFS: refuted (O-Gain).
12. D-07 "RBJ plus tanh, no pre-warp": confirmed.
13. Module use by O-Marimba only: confirmed.
14. M/S probe: changed (O-Detune added).
15. O-Bells modal: changed (additive).
16. Only crossover user is MBC: changed.
17. Scope pathspec: changed.

## Differences from the CONTEXT / RESEARCH leads

- **True-peak and LUFS (D-09).** True-peak is still not built. LUFS is built: O-Gain ships K-weighted momentary and integrated LUFS with the EBU R128 dual gate, plus a `tests/lufs-harness`. DSP-07's Alternatives section can carry true-peak but not LUFS.
- **DSP-07 ballistics.** The ballistics differ per plugin:
  - O-AnalogEQ and O-Marimba use a per-frame JS lerp (0.5 / 0.08), which depends on display frame rate.
  - O-AnalogSaturation eases by real frame time (0.4 / 0.15, the same values as the vu-meter module defaults).
  - O-ParametricEQ works in dB per second from the frame dt.
  - O-Comp and O-MBC have no ballistics.
- **DSP-04.** O-Bells sums `std::sin` partials (its struct is named `ModalPartial`), so it is an additive candidate, not a modal one. O-Marimba and O-Bassoon really are modal resonator banks.
- **DSP-01a.** Two more crossovers use `juce::dsp::LinkwitzRileyFilter`:
  - O-Bass: a 2-band LR4 split, with a linear-phase FIR mode.
  - O-FreqPulse: a 4-band binary tree. It has no allpass compensation and accepts the near-crossover ripple (WR-09).
- **DSP-01c.** O-Detune encodes and decodes with 1/sqrt2. RESEARCH had it as "unmatched".
- **DSP-06.**
  - O-Prism subclasses the stock class (`struct PrismSynthesiser final`).
  - O-Contrabass and O-Formant enable MPE voice stealing (`setVoiceStealingEnabled`).
  - O-Contrabass names `findFreeVoice` in a comment only.

## Open items for later phases

- `/improve`, analog-eq-unit: the allocation inside `process()` plus the String concatenation (confirmed at PIN; D-07).
- `/improve`, M/S gain law: inconsistent across the suite (0.5 vs 1/sqrt2). This is reported as a finding, not fixed (D-06).
- `/improve`, VU ballistics: O-AnalogEQ and O-Marimba VU motion depends on display frame rate.
- Phase 33: RESEARCH Pitfall 3's "6 of the 9" stock-synthesiser count is also wrong (5).

## Task Commits

1. **Task 1 (tracer): Docs table and DSP-01a.** `21be42cc` docs(31-01b): docs table and DSP-01a sources and candidates at the phase pin
2. **Task 2: remaining ten docs and items 4, 5, 8.** `fa16bcbc` docs(31-01b): source manifest at the phase pin

Each commit names only the manifest (`git show --name-only --no-renames`). `commits: 3` is measured from the ledger. It includes `54c6b6b5`, a concurrent session's O-simpleDrumMachine commit that landed between the two tasks; that commit is not part of this plan.

## Verification

- Tracer gate: automated only under `end-of-phase`. Task 1's verify was re-run after its commit and passed before Task 2 started.
- Task 2 commands:
  - 308 in-rows, 0 unresolved; 57 verified plugin rows, 0 token misses; SC1 gap empty.
  - No in-row is dirty, and the paper's path is listed under Skipped.
  - `sections-ok` passes.
  - The pre-doc test run exits 1 with exactly eleven `missing file` FAILs (`FAILED: 11 assertion(s) (67 skipped)`, versions table 47 rows, A7 PASS).
- `git diff <31-01 manifest commit>..HEAD -- 31-MANIFEST.md`: 0 removed lines. The PIN line, the versions header and Skipped are unchanged.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Scope pathspec `'plugins/*/Source'` matched no file**
- **Found during:** Task 1
- **Issue:** a git wildcard pathspec must match the whole path, so every item 7 scope grep returned empty.
- **Fix:** used `'plugins/*/Source/*'` and recorded it as lead correction 17.
- **Commit:** 21be42cc

**2. [Rule 2 - D-05 breadth] Candidates outside the plan's named lists**
- **Found during:** Task 2
- **Issue:** the scope rules and probes surfaced verified users the plan did not name:
  - O-Gain (DSP-07)
  - O-Bass, O-FreqPulse (DSP-01a)
  - O-Detune (DSP-01c)
  - O-Bells (DSP-04)
  - O-Bowed (DSP-09)
  - DSP-09 also gained dropped rows for O-Contrabass, O-Reed and O-Wind, each pointing to that plugin's existing waveguide doc.
- **Fix:** recorded each one with evidence, as D-05 requires.
- **Commit:** fa16bcbc

**3. [Rule 2] Planning-file scan excludes GUI stages and mockups**
- **Issue:** the technique-token scan pulled in UI-stage files (for example O-MicrotonalSampler `stages/3-gui/RESEARCH.md`).
- **Fix:** the generator skips `/stages/*gui*/` and `/mockups/`, and classifies review files (including `review/**/SUMMARY.md`) as out.
- **Commit:** fa16bcbc

### CLAUDE.md-driven adjustment

- The executor's Step 0 guard reports `main` as protected. Project CLAUDE.md mandates trunk-based work on `main`, and 31-01 committed there too, so both commits went to `main` with path-scoped pathspecs. `.planning/config.json` was not changed.

## Self-Check: PASSED

- FOUND: .planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md
- FOUND: 21be42cc (ancestor of HEAD)
- FOUND: fa16bcbc (ancestor of HEAD)
