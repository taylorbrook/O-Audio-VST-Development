---
phase: 29-correction-pass-by-cluster
plan: 19
subsystem: research-corpus
tags: [research, microtonality, mts-esp, scala, note-expression, iir-filter, synthesiser, dedupe, juce-8.0.15]

requires:
  - phase: 29-01
    provides: "29-MANIFEST.md ownership, 29-FACT-HITS.tsv, 29-gate.py, cluster protocol P0-P12"
  - phase: 28-hub-docs
    provides: "rt-iir-default-ctor, rt-coeffs-make-rt, rt-stock-synthesiser Right forms in juce8-realtime-safety-traps.md"
provides:
  - "microtonality-comprehensive-database: superseded (superseded_by the three siblings), banner, 'Where this content lives now' map of all 55 ## sections (none only here), minimal As Built"
  - "microtonality-implementation-juce: four IIR declarations seeded before prepare() under rt-iir-default-ctor callouts, in-place ArrayCoefficients cutoff update, WtSynthesiser.h pointer (1.2 line + Appendix A), vocoder phase / envelope bugs fixed; as-built-noted with As Built rows against scala-tuning-engine 3.3.0, note-expression 1.1.2, pitch-collections 1.0.0"
  - "microtonality-theory-formats: current, stamped 2026-11-18 / 8.0.15 after the bounded claim-check"
  - "microtonality-commercial-performance: snapshot (as of 2026-01), banner, minimal As Built"
  - "29-19-FACT-CLASS.tsv (4 rows) and link-requests-4d.md (no requests)"
affects: [29-24, phase-33]

actuals:
  tokens: 9500
  tasks: 3
  commits: 4
plan_head_before: b1950a717b9c7e68f5d7d5aab183f5be839f8ef0
plan_head_after: 2eb4729ab6c19c6c7cd6c9ed4cb48aeb6952adca

tech-stack:
  added: []
  patterns:
    - "Dedupe by measurement: each database section's non-blank lines were matched against the three siblings (verbatim, then markdown-stripped), and every remaining line was traced by token before a section could be called 'only here'"
    - "superseded_by is written as a one-line flow list, because the shared gate reads the value on the superseded_by: line itself"

key-files:
  created:
    - .planning/phases/29-correction-pass-by-cluster/29-19-FACT-CLASS.tsv
    - .planning/phases/29-correction-pass-by-cluster/link-requests-4d.md
  modified:
    - research/microtonality-comprehensive-database.md
    - research/microtonality-implementation-juce.md
    - research/microtonality-theory-formats.md
    - research/microtonality-commercial-performance.md

key-decisions:
  - "No database section is 'only here': all 54 content sections are verbatim or condensed copies of a sibling section, and the Master Table of Contents is navigation for this file only. So, per the plan's explicit branch, no sibling got a See-also line and there is no See-also commit"
  - "The section map sits directly before ## Master Table of Contents, after the database's Version / Compiled preamble, rather than on the line right after the banner, so the preamble stays in the pre-## block and does not become part of the map section"
  - "microtonality-implementation-juce is as-built-noted and not stamped: its corrected fences were compiled against 8.0.15, but its ~2,300-line body of illustrative code was not claim-checked, so its 8.0.4 frontmatter stays historical (D-14)"
  - "While correcting the §4.4 fence, two defects in the same fence were fixed that the harness exposed. The carrier setters never sized carrierPhases (an out-of-range write, segfault in the harness), and envelopes were read with getCurrentValue() and never advanced (silent output). The §1.6 cutoff clamp moved from 20 kHz to 0.45 x sample rate"

patterns-established:
  - "A doc whose guidance differs from shipped modules lists consumers per module by git grep of plugins/*/CMakeLists.txt and, separately, plugin-local copies by git ls-files (TuningEngine: 6 module consumers + 7 local copies)"

requirements-completed: [FIX-05, FIX-01, FIX-02, STAT-01, STAT-02, STAT-03]

coverage:
  - id: D1
    description: "Database superseded with superseded_by (three siblings), Superseded banner pointing at a superseded_by target, and a section map covering every ## section"
    requirement: FIX-05
    verification:
      - kind: other
        ref: "python3 -c section-map check from 29-19-PLAN Task 1 -> '55 unmapped []', exit 0; grep -c '^status: superseded$' -> 1; research-lint superseded-target-missing 0, banner-mismatch 0"
        status: pass
    human_judgment: false
  - id: D2
    description: "No 'only here' section, so no See-also lines in the siblings; database body otherwise untouched (75 insertions, 0 deletions)"
    requirement: FIX-05
    verification:
      - kind: other
        ref: "git show --numstat c451ee15 -> 75 0; cmp.py section overlap + token trace (table K)"
        status: pass
    human_judgment: true
    rationale: "Whether a condensed copy fully covers a database section is a reading judgment; the per-section evidence is in table K for the verifier"
  - id: D3
    description: "implementation-juce: IIR filters seeded before prepare(), no Coefficients::make* on the audio thread, WtSynthesiser.h pointer; corrected fences compile and run"
    requirement: FIX-01
    verification:
      - kind: other
        ref: "research-lint: iir-default-ctor 4 info (caveat), coeffs-make-rt 0, stock-synthesiser 0; harness h19 (8.0.15, clang 21.0.0, O1 and ASan): filter order 2 after prepare and after updates in §1.6, §3.1, §3.3, §4.4; exit 0"
        status: pass
    human_judgment: false
  - id: D4
    description: "implementation-juce as-built-noted against the in-repo tuning modules"
    requirement: STAT-01
    verification:
      - kind: other
        ref: "grep -c 'modules/tuning/' research/microtonality-implementation-juce.md -> 5; 29-gate G4 PASS"
        status: pass
    human_judgment: false
  - id: D5
    description: "commercial-performance snapshot; theory-formats current and stamped; all four docs valid"
    requirement: STAT-02
    verification:
      - kind: other
        ref: "python3 .planning/phases/29-correction-pass-by-cluster/29-gate.py --plan 29-19 -> SUMMARY plan=29-19 docs=4 fails=0"
        status: pass
    human_judgment: false

duration: 8min
completed: 2026-11-18
status: complete
---

# Phase 29 Plan 19: Cluster 4d (Microtonality) Summary

**The 1,966-line microtonality database is now `superseded` by its three siblings. A new "Where this content lives now" table maps each of its 55 `##` sections to the sibling section that holds the same content. A line-level comparison found no section that exists only in the database, so the siblings get no See-also line and the database body is otherwise untouched. microtonality-implementation-juce now seeds all four default-constructed IIR filters before `prepare()`, and its keyboard-tracking update assigns `ArrayCoefficients` in place. It points at `WtSynthesiser.h` instead of the stock synthesiser, and it is `as-built-noted`: the suite ships scala-tuning-engine 3.3.0, note-expression 1.1.2 and pitch-collections 1.0.0, not MTS-ESP and the Surge library. The theory doc is current and stamped, and the commercial doc is a 2026-01 snapshot.**

## Performance

- **Duration:** 8 min, measured from the recorded start after the context reads
- **Started:** 2026-11-19T03:01:47Z
- **Completed:** 2026-11-19T03:09:52Z
- **Tasks:** 3
- **Files modified:** 6 (4 research docs, 2 phase artifacts)

## Accomplishments

- **Database (D-28):** frontmatter `status: superseded`, `superseded_by` with the three sibling paths, and a `stale_reason`. The banner points at microtonality-implementation-juce. The 57-line section map has a basis paragraph and one row per `##` section. A minimal `## As Built` closes the file. Nothing was moved or copied, and there were no pattern findings to suppress.
- **implementation-juce:**
  - §1.6, §3.1, §3.3 and §4.4 each carry an rt-iir-default-ctor callout over a corrected fence that seeds second-order `ArrayCoefficients` before `prepare()`.
  - In §1.6 the per-note update assigns a stack array in place instead of `*Coefficients::makeLowPass` (rt-coeffs-make-rt is named in the callout).
  - §3.3 gained a `prepare()` that also prepares its delay lines.
  - In §4.4 the bank is built on the host thread.
  - §1.2 has a WtSynthesiser.h pointer line, and the Appendix A class list has an rt-stock-synthesiser callout and names `WtSynthesiser`.
  - Status is `as-built-noted`, with a banner and a 6-row As Built.
- **theory-formats:** bounded claim-check passed (no JUCE-calling fence, no repo path, version, pin or module claim), `status: current`, stamped by `verify-freshness.py` (2026-11-18 / 8.0.15).
- **commercial-performance:** `status: snapshot`, banner "market data as of 2026-01", and a minimal As Built that points at implementation-juce's As Built for what shipped. No market content was changed.

## Task Commits

1. **Task 1 (tracer): database superseded, section map, As Built** - `c451ee15` (docs). No See-also commit because the map found no "only here" section.
2. **Task 2: microtonality-implementation-juce** - `bd404509` (docs)
3. **Task 3: theory-formats + commercial-performance (batch)** - `36c4962c` (docs)
4. **Plan close: FACT-CLASS.tsv + link-requests-4d.md** - `2eb4729a` (docs)

**Plan metadata:** recorded in the final docs commits.

Tracer gate (Task 1): after commit `c451ee15` the `--only` gate and the section-map check were re-run. They returned `SUMMARY plan=29-19 docs=1 fails=0` and `55 unmapped []`, so the plan went on to Tasks 2 and 3.

## P5 claim-check record

| Doc | P4 lint | JUCE symbols (8.0.15) and fence review | Repo paths / versions / counts | Plugin / module statements |
|---|---|---|---|---|
| microtonality-theory-formats | start: age-stale + juce-version-stale only; close: 0 findings | 0 JUCE-calling fences. The §3 and §5 code is plain C++ (`std::` maths, the doc's own `ScalaParser` / `KBMParser` / `TuningEngine` classes) plus `libMTSClient.h` calls; no rt- hub trap token (G11 grep 0 for every rule) | no repo path, pin, module version or plugin count in the body; citation rules report nothing | none: the §5 `TuningEngine` is the doc's own example class, not a statement about the scala-tuning-engine module. Tuning maths and format specs were not re-derived (D-11) |
| microtonality-implementation-juce | start: 6 warns (4 iir-default-ctor, 1 coeffs-make-rt, 1 stock-synthesiser) + 2 staleness; close: 0 pattern warns, 4 iir info (caveat), 2 staleness warns (true signals on an unstamped as-built-noted doc) | only the five corrected fences were compiled (table B); the rest of the body was not claim-checked, so the doc is not stamped | the As Built rows were checked: module versions from each `module.yaml`; consumers by `git grep` of `plugins/*/CMakeLists.txt`; local TuningEngine copies by `git ls-files` | As Built statements checked against source: `TuningEngine::connectMTSClient` logs "Not implemented"; `frequencyTable` is `std::array<std::atomic<double>, 128>`; `applyPendingTuning` is called in the voice files of O-Bowed, O-Contrabass, O-Formant and O-Reed after `getFrequency` |
| microtonality-comprehensive-database | superseded: staleness exempt; 0 findings | not claim-checked (superseded, D-06) | n/a | n/a |
| microtonality-commercial-performance | snapshot: staleness exempt; 0 findings | not claim-checked (snapshot) | n/a | n/a |

## Table A: Audit-row re-verification

| Doc | Audit row (AUDIT-2026-11-17) | Token / hits at start | Verdict |
|---|---|---|---|
| microtonality-implementation-juce | :44 "generic MTS-ESP/Surge, no in-repo modules" | `MTS_RegisterClient` 3, `Tunings.h` 3, `modules/tuning/` 0 | confirmed. The doc also carried 6 warn-level pattern findings the audit row did not list |
| microtonality-comprehensive-database | :44 "duplicates the other three (e.g. :1288 vs implementation-juce :1317)" | at 8f348be1, database :1288 and implementation-juce :1317 both open `createTuningParameters()` | confirmed, and extended: every content section duplicates a sibling (table K) |
| microtonality-commercial-performance | :65 market snapshot "(through 2025)" | `Research Date:** January 2026` 1 | confirmed; as-of taken from the doc's own research date, 2026-01 |
| microtonality-theory-formats | :69 Current list (skimmed, not line-read) | n/a | confirmed current after the bounded claim-check; only the stale 8.0.4 / 2026-02-06 stamp changed |

## Table B: Snippet compile record (D-03)

Harness `h19` in the session scratchpad: one TU per run, built with plain clang 21.0.0 against `~/JUCE` 8.0.15. It links the `h18` per-module unity objects (core, events, data_structures, audio_basics, audio_formats, audio_processors_headless, dsp, osc). The fences were extracted from the doc file by `extract.py` (the fence under each `Corrected 2026-11-18` callout), not retyped. Built at -O1 and at -O0 with ASan, `-Wall -Wshadow`: 0 warnings, exit 0. Nothing from the harness is committed.

| Doc | Locating token | Fix type | Record |
|---|---|---|---|
| implementation-juce §1.6 | `class MicrotonalFilteredVoice` | in place (rt-iir-default-ctor + rt-coeffs-make-rt Right forms) | compiled (8.0.15, 2026-11-18); run: order 1 default, 2 after `prepare` and two `updateFilterForNote` calls |
| implementation-juce §3.1 | `class MicrotonalKarplusStrong` | in place | compiled (8.0.15, 2026-11-18); run: loopFilter order 2 after `prepare`; 4800 samples at 220 Hz, non-zero output |
| implementation-juce §3.3 | `class MicrotonalWaveguide` | in place (new `prepare()`) | compiled (8.0.15, 2026-11-18); run: bridge / nut order 2 / 2; impulse response non-zero |
| implementation-juce §4.4 | `class MicrotonalVocoder` | in place (new `prepare()`, phase sizing, `getNextValue`) | compiled (8.0.15, 2026-11-18); run under ASan: 4 bands, order 2..2, mean output 0.0827. The original setters left `carrierPhases` empty (segfault in `process`), and `getCurrentValue()` gave 0 output |
| implementation-juce Appendix A | `WtSynthesiser               // plugins/O-simpleWavetable/Source/WtSynthesiser.h` | pointer | the listed types (`WtSynthesiser` from the repo header, `juce::SynthesiserVoice`, `MPESynthesiser`, `MPEInstrument`, `SmoothedValue`, `DelayLine<…Lagrange3rd>`) were instantiated in the harness, compiled (8.0.15, 2026-11-18); the fence itself is a type list, not compilable code |

## Table C: Finding dispositions (D-05, D-07)

| Doc | Finding at start | Disposition |
|---|---|---|
| implementation-juce | warn iir-default-ctor (§1.6 `lowpassFilter`) | fixed (callout + seeded `prepare()`); now info, reviewed (caveat) |
| implementation-juce | warn coeffs-make-rt (§1.6 `*...::makeLowPass(`) | fixed: `ArrayCoefficients` assigned in place (exempt form) |
| implementation-juce | warn iir-default-ctor (§3.1 `loopFilter`) | fixed (callout + seeded `prepare()`); now info, reviewed |
| implementation-juce | warn iir-default-ctor (§3.3 `bridgeFilter, nutFilter`) | fixed (callout + new `prepare()`); now info, reviewed |
| implementation-juce | warn iir-default-ctor (§4.4 `std::vector<…IIR::Filter<float>> analysisFilters`) | fixed (callout + new `prepare()`); now info, reviewed |
| implementation-juce | warn stock-synthesiser (Appendix A `juce::Synthesiser`) | pointer (D-01 rung 2): callout + `WtSynthesiser` line |
| implementation-juce | warn age-stale, juce-version-stale | kept: true signals on an unstamped as-built-noted doc (D-14) |
| theory-formats | warn age-stale, juce-version-stale | fixed by the stamp |
| database, commercial | warn age-stale, juce-version-stale | cleared by status (superseded / snapshot are staleness-exempt) |

No suppressions were written. The database had no pattern findings, so D-06's suppress-not-fix rule had nothing to act on.

## Table D: Fact classification (D-33)

| Path | Line (8f348be1) | Col | Type | Match | Class | Action |
|---|---|---|---|---|---|---|
| `research/microtonality-commercial-performance.md` | 5 | 16 | juce-version-frontmatter | `8.0.4` | historical | kept: snapshot doc, not stamped; staleness rules exempt snapshot docs |
| `research/microtonality-comprehensive-database.md` | 5 | 16 | juce-version-frontmatter | `8.0.4` | historical | kept: superseded doc, not claim-checked or stamped (P6, D-14); staleness rules exempt superseded docs |
| `research/microtonality-implementation-juce.md` | 5 | 16 | juce-version-frontmatter | `8.0.4` | historical | kept: as-built-noted doc, not stamped; its corrected fences were compiled against 8.0.15 but the full body was not claim-checked (D-14) |
| `research/microtonality-theory-formats.md` | 5 | 16 | juce-version-frontmatter | `8.0.4` | current claim | fixed: restamped to 8.0.15 by verify-freshness.py after the bounded claim-check (no JUCE-calling fence, no repo path, version or module claim in the body; D-11) |

Counts: current claim 1, historical 3; total 4. SC2 check: `git diff 8f348be1 -- research/microtonality-*.md | grep '^-.*8\.0\.4'` lists 1 line (`-juce_version: "8.0.4"`, theory-formats), classed current claim.

## Table E: D-08 scan (gate SCAN lines, final)

| Rule | grep | lint | suppressed | unexplained | Explanation |
|---|---|---|---|---|---|
| iir-default-ctor | 4 | 4 | 0 | - | the four corrected declarations, all info (caveat) |
| coeffs-make-rt | 6 | 0 | 0 | impl :354, :366, :384, :639, :752, :992 | :354 is the §1.6 Corrected callout (never matched by design); the other five are `ArrayCoefficients<float>::make*` calls, the exempt form |
| stock-synthesiser | 23 | 0 | 0 | 23 lines | `SynthesiserVoice`, `SynthesiserSound`, `MPESynthesiser`, `MPESynthesiserVoice` (commercial :567, :733; database :1065, :1075, :1283, :1299, :1529; impl :174, :185, :215, :1060, :1065, :1091, :1243, :1259, :2152, :2401, :2402), plus `WtSynthesiser` and prose naming the stock class without the backticked bare token (impl :171 pointer line, :2387 callout, :2396 / :2397 list line, :2424 As Built row). None declares or recommends the stock class |
| latency-override, setlatency-outside-processor, latency-int-cast, drywet-default-ctor, oversampler-no-chunk | 0 | 0 | 0 | - | - |

The start-of-plan scan (stock-synthesiser grep 20 / lint 1) had the same classes of hit; the one linted hit (Appendix A) is the one replaced.

## Table F: Status vs manifest

| Doc | Proposed | Actual | Note |
|---|---|---|---|
| microtonality-comprehensive-database | superseded | superseded | matches; manifest `sup` edit type not needed (no pattern findings) |
| microtonality-implementation-juce | as-built-noted | as-built-noted | matches; manifest `seealso` not needed (no "only here" section) |
| microtonality-theory-formats | current | current | matches; stamped 2026-11-18 / 8.0.15; `seealso` not needed |
| microtonality-commercial-performance | snapshot | snapshot | matches; `seealso` not needed |

## Table G: Audit misses (D-12)

| Doc | Defect | Fix |
|---|---|---|
| microtonality-implementation-juce §4.4 | `setCarriersFromPitch` / `setCarriersFromScale` grew `carrierFrequencies` but not `carrierPhases`, so `process()` indexed past the end (harness segfault) | each setter now resizes `carrierPhases`; named in the §4.4 callout |
| microtonality-implementation-juce §4.4 | envelopes were set with `setTargetValue` and read with `getCurrentValue()`, never advanced, so the vocoder output was always 0 | read with `getNextValue()`; named in the callout |
| microtonality-implementation-juce §3.3 | the class had no `prepare()`, so its delay lines were never prepared (`popSample` on an unprepared `DelayLine`) | the new `prepare()` prepares both lines |
| microtonality-implementation-juce §1.6 | a fixed 20 kHz cutoff ceiling exceeds Nyquist below 40 kHz (bilinear warp past π) | clamp at `0.45 * sampleRate` |

All four are inside fences this plan corrected anyway. The rest of the as-built-noted doc's illustrative code was not claim-checked.

## Table H: Memory-vs-source disagreements and open defects for /improve

| Item | Source | Note |
|---|---|---|
| `modules/tuning/note-expression/README.md` integration example declares `juce::Synthesiser synthesiser;` | module README (read only) | the module's own example teaches the rt-stock-synthesiser trap; a module doc fix, outside this phase (no `modules/` edits) |
| Stock synthesiser still in O-Bells, O-IntonationPad, O-Lyrica, O-Marimba, O-Strata, O-Wind, O-simpleAdditive, O-simpleFM, O-simpleGrain (`git grep 'juce::Synthesiser +[a-zA-Z_]+;'`) | plugin source | covered by the rt-stock-synthesiser hub matrix; linked from the As Built row |
| scala-tuning-engine `Mode::MTSESP` is a placeholder; `connectMTSClient()` logs "Not implemented" | `TuningEngine.cpp` | the module description lists "MTS-ESP support"; the source does not implement it. Recorded in the As Built row |
| pitch-collections 7-Limit Just table not ascending | memory `project_pitch_collections_seven_limit_unsorted` | still open; cited in the As Built row |
| plugin-local TuningEngine copies in 7 plugins (O-Bells, O-Formant, O-IntonationPad, O-Lyrica, O-Marimba, O-Prism, O-Strata) | `git ls-files 'plugins/*TuningEngine.cpp'` | not module consumers by the CMake grep; module fixes (for example the embedded-period fix, memory `pattern_embedded_tuning_period_dropped`) do not reach them |

No memory file disagreed with the source it was checked against.

## Table I: Link requests

0 requests (`link-requests-4d.md` says why). The one sibling link written (commercial As Built to `microtonality-implementation-juce.md#as-built`) stays inside this plan's files.

## Table J: Traps written or not written

| Trap | Written? | Where |
|---|---|---|
| rt-iir-default-ctor | yes, 4 callouts | implementation-juce §1.6, §3.1, §3.3, §4.4 |
| rt-coeffs-make-rt | named in the §1.6 callout | implementation-juce §1.6 |
| rt-stock-synthesiser | yes, callout + pointer line | implementation-juce §1.2, Appendix A |
| host-dorico-note-expression | link in the As Built row | implementation-juce As Built |

The plan names no D-29 / D-30 domain traps for this cluster.

## Table K: Section comparison (D-28)

Method: `cmp.py` (session scratchpad) matched each database section's non-blank lines against the three siblings, verbatim and then markdown-stripped, and named the sibling section holding most matches. Every line still unmatched was traced by token (for example `ombak`, `Keystage`, `SSE2`, `TuningsImpl`, `Thiran`, `PSOLA`, `TUNING_REF`, `Latency**: Zero`, every reference URL) and found in a sibling. "n/N" = lines of the section found verbatim in the target doc.

| Database section | Target doc · section | Basis |
|---|---|---|
| Master Table of Contents | none (navigation for this file) | each sibling has its own table of contents |
| The Microtonality Landscape (2020-2026) | commercial-performance · Executive Summary | 3/4 verbatim; the 4th line is a reworded lead-in |
| Implementation Decision Matrix | implementation-juce · Executive Summary › Key Implementation Approaches | 6/6 |
| Quick Start Recommendation | implementation-juce · Executive Summary › Quick Start Recommendation | 15/15 |
| 12-TET (Twelve-Tone Equal Temperament) | theory-formats · 1 › 12-TET | 18/21 |
| Just Intonation | theory-formats · 1 › Just Intonation | 41/43 |
| N-TET Equal Divisions | theory-formats · 1 › N-TET Equal Divisions | 35/39 |
| Historical Temperaments | theory-formats · 1 › Historical Temperaments | 32/34 |
| Xenharmonic Scales | theory-formats · 1 › Xenharmonic Scales | 15/17 |
| Gamelan Tunings | theory-formats · 1 › Gamelan Tunings | 20/25; ombak note in theory-formats |
| Mathematical Foundations | theory-formats · 3 | 52/52 |
| Scale Classification | theory-formats · 4 | 24/25 |
| Scala Format (.scl) | theory-formats · 2 › Scala Format | 59/61 |
| Keyboard Mapping (.kbm) | theory-formats · 2 › Keyboard Mapping | 22/25; white-keys example in theory-formats |
| AnaMark TUN Format (.tun) | theory-formats · 2 › AnaMark TUN | 19/20 |
| MTS-ESP Protocol | theory-formats · 2 › MTS-ESP Protocol | headings match; full API list in implementation-juce 7.1; diagram and latency / CPU in commercial-performance |
| MIDI Tuning Standard (MTS) | theory-formats · 2 › MTS | 9/11 |
| MIDI 2.0 Per-Note Pitch | theory-formats · 2 › MIDI 2.0 Per-Note Pitch | 14/17 |
| Commercial Product Analysis | commercial-performance · Feature Comparison Table | 10/13; Reaktor row in commercial with longer cells |
| Detailed Product Analysis | commercial-performance · Detailed Product Analysis | 32/43; rest traced (Surge architecture, MTS SysEx) |
| Available Masters | commercial-performance · MTS-ESP Integration Guide › Available Masters | 7/7 |
| Implementation Approaches | implementation-juce · Executive Summary › Key Implementation Approaches | the decision matrix with shortened cells |
| Synthesizer Implementation | implementation-juce · 1 | 50/58 |
| Sampler Implementation | implementation-juce · 2.1, 2.2 | 16/34; algorithm table and Catmull-Rom code traced to 2.1 / 2.2 |
| Physical Modeling | implementation-juce · 3 | 29/36; Thiran allpass in 3.2 |
| Effects Processing | implementation-juce · 4 | 14/22; comments reworded |
| JUCE Implementation Patterns | implementation-juce · 5 | 56/68; `TUNING_REF` parameters in 5.6 |
| Performance Optimization | commercial-performance · Performance Optimization | 27/40; SSE2 notes in commercial |
| UI/UX Design Patterns | commercial-performance · UI/UX Design Patterns | 8/19; condensed bullets of the same lists (415-466 Hz range in commercial) |
| Preset Management | commercial-performance · UI/UX › Preset Management | 20/21 |
| MPE (MIDI Polyphonic Expression) | commercial-performance · Modern Approaches › MPE | 15/19 |
| MIDI 2.0 Per-Note Controllers | commercial-performance · Modern Approaches › MIDI 2.0 | 7/15; timeline and KORG Keystage in commercial |
| Web Audio API Microtonality | commercial-performance · Modern Approaches › Web Audio | 6/9 |
| Tuning Accuracy Verification | commercial-performance · Testing › Tuning Accuracy Verification | 5/15; tool list and cent targets condensed from commercial |
| Automated Testing | commercial-performance · Testing › Automated Testing | 11/14 |
| Testing Checklist | commercial-performance · Recommendations › Testing Checklist | 7/7 |
| Common Just Intervals by Limit | theory-formats · Appendix A | 12/12 |
| EDO Comparison Chart | theory-formats · Appendix A | 10/10 |
| Frequency Conversions | implementation-juce · Appendix A | 11/11 |
| Scala File Format Quick Reference | theory-formats · Appendix A | 6/6 |
| KBM File Format Quick Reference | theory-formats · Appendix A | 9/9 |
| Complete Tuning Table Class | implementation-juce · 6.1 | 29/32 |
| Complete Scala File Parser | implementation-juce · 6.2 | 41/47 |
| MTS-ESP Client Integration | theory-formats · 5 › MTS-ESP Client Integration | 18/23 |
| MTS-ESP (ODDSound) | implementation-juce · 7.1 | 11/14 |
| Surge Tuning Library | implementation-juce · 7.2 | 4/10; `Tunings.h` / `TuningsImpl.h` and API calls in 7.2 |
| Pitch Accuracy Issues | implementation-juce · 8.1 | 6/17; same three pitfalls, reformatted |
| Parameter Smoothing | implementation-juce · 8.2 | 7/7 |
| MPE + Microtonality Conflicts | implementation-juce · 8.3 | 13/14 |
| Official Documentation | implementation-juce · 9 (and the other two siblings' lists) | every URL present in a sibling |
| Standards | commercial-performance · Sources › Standards and Specifications | 3 URLs, all present |
| Open Source Implementations | implementation-juce · 9 › Open Source Implementations | Surge, Vital in impl; Scale Workshop in theory-formats · 6 |
| Academic Resources | theory-formats · 6 | Xen wiki, Kyle Gann in theory; J.O. Smith in implementation-juce · 9 |
| Community | commercial-performance · Sources › Community Resources | KVR, Sevish in commercial; JUCE forum in implementation-juce · 9 |
| Testing Tools | commercial-performance · Sources › Testing Tools | PluginDoctor, REW in Sources; Voxengo Span in Tuning Accuracy Verification |

"Only here" sections: none. The database's unique part is its Master Table of Contents (navigation) and its preamble, so no sibling got a See-also line.

## Decisions Made

See `key-decisions` in the frontmatter. In short: no See-also lines, because nothing is only here. The map sits after the preamble. implementation-juce is not stamped. Three extra in-fence defects in §4.4 / §3.3 / §1.6 were fixed while those fences were being corrected.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] superseded_by written as a flow list**
- **Found during:** Task 1
- **Issue:** 29-gate.py G4 reads `superseded_by` with a same-line regex, so a valid YAML block list (value on following lines) failed `superseded without superseded_by`
- **Fix:** wrote the three paths as a one-line flow list `[a, b, c]` (valid YAML, same values; the lint's superseded-target-missing resolves all three)
- **Files modified:** research/microtonality-comprehensive-database.md
- **Verification:** gate G4 PASS; lint superseded-target-missing 0
- **Committed in:** c451ee15

**2. [Rule 1 - Bug] §4.4 vocoder phase sizing and envelope read; §3.3 delay-line prepare; §1.6 Nyquist clamp**
- **Found during:** Task 2 (harness run of the corrected fences)
- **Issue:** see table G; the §4.4 fence segfaulted, then produced silence, once its filters were fixed
- **Fix:** see table G; each fix is inside a fence already under a Corrected callout, and the §4.4 callout names them
- **Files modified:** research/microtonality-implementation-juce.md
- **Verification:** harness h19 -O1 and ASan, exit 0, non-zero output
- **Committed in:** bd404509

**3. [Plan branch, not a deviation] No See-also commit**
- The plan's Task 1 step (3) says to add no line when no section is "only here" and to report that here. So the acceptance item "`git show --numstat` of the See-also commit" has no commit to measure. The manifest's `seealso` edit type for the three siblings went unused.

---

**Total deviations:** 2 auto-fixed (1 blocking, 1 bug), plus the documented plan branch.
**Impact on plan:** none on scope. Every edit stays inside the four owned docs and the two phase artifacts.

## Issues Encountered

None beyond the deviations above.

## User Setup Required

None. No external service configuration required.

## Next Phase Readiness

- Cluster 4d is gated: `SUMMARY plan=29-19 docs=4 fails=0`.
- For 29-24: `.claude/resource-index.json` and `.claude/frontmatter-issues.txt` were rewritten by the hook and left unstaged. The four docs change index status (one superseded and therefore excluded, one snapshot, one as-built-noted, one current).
- For /improve or Phase 33: table H (the note-expression README example uses the stock synthesiser; scala-tuning-engine's MTS-ESP mode is unimplemented; 7 plugin-local TuningEngine copies).

---
*Phase: 29-correction-pass-by-cluster*
*Completed: 2026-11-18*

## Self-Check: PASSED

- FOUND: research/microtonality-comprehensive-database.md, research/microtonality-implementation-juce.md, research/microtonality-theory-formats.md, research/microtonality-commercial-performance.md, .planning/phases/29-correction-pass-by-cluster/29-19-FACT-CLASS.tsv, .planning/phases/29-correction-pass-by-cluster/link-requests-4d.md
- FOUND commits (ancestors of HEAD): c451ee15, bd404509, 36c4962c, 2eb4729a
- Gate: `29-gate.py --plan 29-19` exits 0, `SUMMARY plan=29-19 docs=4 fails=0`
