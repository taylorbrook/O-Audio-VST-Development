---
phase: 29-correction-pass-by-cluster
plan: 16
subsystem: research-corpus
tags: [research, spatial, logic-pro, surround, dbap, dorico, note-expression, as-built, juce-8.0.15]

requires:
  - phase: 29-01
    provides: "29-MANIFEST.md ownership, 29-FACT-HITS.tsv, 29-gate.py, cluster protocol P0-P12"
  - phase: 28-hub-docs
    provides: "host- anchors in host-format-quirks.md (Logic surround, Dorico NE, AU caches), rt-iir-default-ctor, lic-saf-module-licences"
provides:
  - "microtonal-dorico-integration: note-expression 1.1.2 with as-of stamp, 8.0.15 patch path, 13 consumers listed from git grep, 64-slot noteIdToPitch (was std::map), note-on-only tuning with host-dorico-note-expression link; current, stamped"
  - "juce8-multichannel-spatial-audio: Logic 7.1 = Emagic default order, ten named formats, single-output AU effects (hub links), Logic column of the DAW matrix corrected, kMono / kAmbi2cdOrderACN fixed, 8.0.15 paths; current, stamped"
  - "logic-pro-multichannel-octaphonic-dbap: as-built-noted, host- links at the format table, 12-row As Built for O-Octagon 1.17.1 (containers, measured output and bounce order, DBAP features)"
  - "sound-spatialization-algorithms: §4.5 DBAP for irregular arrays and the 2011-04-14 errata ([UNVERIFIED], not re-fetched), comparison row, O-Octagon pointer; current, stamped"
  - "spatial-plugin-briefs: as-built-noted (D-20 example banner), As Built: O-Orbit 1.4.5 shipped differently, four briefs never built, O-Octagon outside the briefs"
  - "29-16-FACT-CLASS.tsv (10 rows) and link-requests-4a.md (no requests)"
affects: [29-24, phase-33]

actuals:
  tokens: 11800
  tasks: 3
  commits: 6
plan_head_before: f68e829840c22d51a4ef6e837b0e0c2991c4770b
plan_head_after: 34baa55ea566e3c543841a40871861d68be19ed9

tech-stack:
  added: []
  patterns:
    - "A JUCE fact that is right for JUCE but wrong for a host stays in the table with the host qualifier in the cell and a hub-linked sentence under the table (MPEG_7_1_C is JUCE's toCoreAudio tag; Logic uses Emagic_Default_7_1)"
    - "A historical fact hit inside a wrapped sentence gets its as-of note as a new paragraph after the sentence, not a line inserted mid-sentence"

key-files:
  created:
    - .planning/phases/29-correction-pass-by-cluster/29-16-FACT-CLASS.tsv
    - .planning/phases/29-correction-pass-by-cluster/link-requests-4a.md
  modified:
    - research/microtonal-dorico-integration.md
    - research/juce8-multichannel-spatial-audio.md
    - research/logic-pro-multichannel-octaphonic-dbap.md
    - research/sound-spatialization-algorithms.md
    - research/spatial-plugin-briefs.md

key-decisions:
  - "juce8-multichannel keeps kAudioChannelLayoutTag_MPEG_7_1_C in the 7.1 row: it is what toCoreAudio(create7point1()) returns in JUCE 8.0.15 (first match in SpeakerLayoutTable); the cell now names Logic's Emagic_Default_7_1 and two hub-linked sentences follow the table"
  - "The DAW matrix's Logic ambisonic cells read 'Not a named format [UNVERIFIED]': the hub records the ten named surround formats, but nobody checked whether Logic hosts an ambisonic plugin bus"
  - "microtonal-dorico-integration counts 13 consumers including O-GranulatorInstrument (its CMake adds the module); the hub's module row lists 12 because O-GranulatorInstrument also has its own stamped NE path"
  - "Pre-rewrite commit ids in the Dorico doc (819b2b4, cd2c2c6, db20a04, b8c9b00) resolve neither in the current history nor in the 2026-10-29 commit map; one note says so instead of guessing replacements"
  - "logic-pro-dbap's bounce row reports the 2026-08-14 measurement (bounce order 1,2,3,4,7,8,5,6; LFE ordinary) from the O-Octagon CHANGELOG, which also records Logic Pro 12.3"

patterns-established:
  - "Spatial as-built shape: one row per shipped concept (containers, output order, bounce, solver, each DBAP parameter, visualization) with the plugin path and grep token"

requirements-completed: [FIX-05, FIX-02, STAT-01, STAT-03]

coverage:
  - id: D1
    description: "microtonal-dorico-integration states note-expression 1.1.2, the 8.0.15 patch, 13 consumers with an as-of sha and the note-on-only NE limit with the hub link"
    requirement: FIX-05
    verification:
      - kind: other
        ref: "Task 1 check: python3 -c ... missing [] (13 consumers, 1.1.2, note-expression-juce-8.0.15.patch, host-format-quirks.md#host-dorico-note-expression)"
        status: pass
      - kind: other
        ref: "python3 .planning/phases/29-correction-pass-by-cluster/29-gate.py --plan 29-16 --only research/microtonal-dorico-integration.md -> fails=0"
        status: pass
    human_judgment: false
  - id: D2
    description: "juce8-multichannel-spatial-audio no longer maps 7.1 to MPEG_7_1_C for Logic; Emagic default 7.1, device order and named formats stated with hub links"
    requirement: FIX-05
    verification:
      - kind: other
        ref: "grep -c '#host-logic-7-1-device-order)' -> 2; remaining MPEG_7_1_C hit is JUCE's toCoreAudio tag, checked in modules/juce_audio_basics/native/juce_CoreAudioLayouts_mac.h"
        status: pass
    human_judgment: false
  - id: D3
    description: "logic-pro-multichannel-octaphonic-dbap and spatial-plugin-briefs bannered as-built-noted with As Built tables (STAT-01)"
    requirement: STAT-01
    verification:
      - kind: other
        ref: "29-gate.py G4 PASS on both docs; grep -c 'VBAPRenderer.cpp' research/spatial-plugin-briefs.md -> 1"
        status: pass
    human_judgment: false
  - id: D4
    description: "sound-spatialization-algorithms states DBAP for irregular arrays and the 2011 errata with source marked [UNVERIFIED]"
    requirement: FIX-05
    verification:
      - kind: other
        ref: "grep -ci 'irregular' research/sound-spatialization-algorithms.md -> 6"
        status: pass
    human_judgment: true
    rationale: "The DBAP paragraph restates an external paper that was not re-fetched (D-11); a reader should judge whether the summary of the 2011 errata is adequate"
  - id: D5
    description: "Plan gate over all five docs; 10 fact hits classified"
    requirement: FIX-02
    verification:
      - kind: other
        ref: "python3 .planning/phases/29-correction-pass-by-cluster/29-gate.py --plan 29-16 -> SUMMARY plan=29-16 docs=5 fails=0"
        status: pass
    human_judgment: false

duration: 10min
completed: 2026-11-18
status: complete
---

# Phase 29 Plan 16: Cluster 4a (Spatial Host Facts and Dorico) Summary

**The Dorico doc now matches the shipped note-expression module (1.1.2, 8.0.15 patch, 13 consumers, 64-slot note-id table) and says that live mid-note tuning is dropped. The JUCE multichannel guide says Logic plays 7.1 in the Emagic default order, offers only ten named formats and gives AU effects one output bus, and its Logic DAW column is corrected. The octaphonic DBAP plan and the spatial briefs are marked as built: O-Octagon 1.17.1 for the plan; for the briefs, O-Orbit shipped SAF VBAP and four were never built. The spatialization overview gains DBAP for irregular arrays and the 2011 errata.**

## Performance

- **Duration:** 10 min
- **Started:** 2026-11-19T02:13:41Z
- **Completed:** 2026-11-19T02:23:22Z
- **Tasks:** 3
- **Files modified:** 7 (5 research docs, 2 phase artifacts)

## Accomplishments

- microtonal-dorico-integration: module version 1.1.2 with an as-of stamp. The patch path is now `note-expression-juce-8.0.15.patch`, which clears the repo-path-missing error, and a new paragraph says the spike ran on 8.0.4 and upstream 8.0.15 still drops NE (`MidiEventList::toMidiMessage`). The 13 consumers are listed from `git grep` at `f68e8298`. `updatePendingFromEvents` is described as the 64-slot `std::array` it became in 1.1.2, and the 1.1.1 overflow drop is stated. The note-on-only sentence links host-dorico-note-expression. Counts that described the 8-plugin cohort as current were reworded, the dead `.planning/phases/25-package-docs/` paths now point at `.planning/milestones/v1.5-phases/`, and a note says the four Phase 25 commit ids predate the history rewrite.
- juce8-multichannel-spatial-audio: the 7.1 cell names Logic's Emagic tag. The table is followed by sentences on device order and named formats, each with its hub link. Logic matrix cells: 9.1.6 No, ambisonics `[UNVERIFIED]`, 7.1 "Emagic 7.1 order". Known issue 2 replaces the unsourced ARM/x86 claim with the measured order. Issue 3 adds the per-version I/O cache, and a new issue 7 states that a Logic AU effect gets one output bus. Two VST3 identifiers were corrected (`kMonoAAX` became `kMono`, `kAmbi2ndOrderACN` became `kAmbi2cdOrderACN`), section 6 paths were updated for 8.0.15, and line-number citations became grep tokens.
- logic-pro-multichannel-octaphonic-dbap: banner, a measurement line with both host- links under the format table, and an As Built with 12 rows. It records that O-Octagon 1.17.1 is published, that 7.1, 7.1 SDDS and 5.1.2 are accepted, the Emagic output order and per-speaker assignment (1.1.0), and the bounce order measured at 1.0.0. The DBAP rows give the rolloff (3-18, default 12), the blur square law, the hull, the weights and the field.
- sound-spatialization-algorithms: §4.5 DBAP for irregular arrays, the 2011-04-14 errata (source cited, `[UNVERIFIED]`, not re-fetched), a comparison-matrix row, and the O-Octagon pointer with memory slug `pattern_dbap_not_vbap_for_irregular_arrays`.
- spatial-plugin-briefs: the D-20 example banner and an As Built: O-Orbit 1.4.5 shipped differently (mono or stereo in, 2-24 outputs, SAF VBAP from 4 speakers, no Haas); O-Sphere, O-Drift, O-Widen and O-Rooms never built; O-Octagon 1.17.1 shipped outside the briefs.

## Task Commits

1. **Task 1: microtonal-dorico-integration** - `bf2ab692` (docs)
2. **Task 2a: juce8-multichannel-spatial-audio** - `851ed5a6` (docs)
3. **Task 2b: logic-pro-multichannel-octaphonic-dbap** - `09cac9bf` (docs)
4. **Task 2c: sound-spatialization-algorithms** - `a92c1d8f` (docs)
5. **Task 3: spatial-plugin-briefs** - `8225c95d` (docs)
6. **Plan close: FACT-CLASS.tsv + link-requests-4a.md** - `34baa55e` (docs)

**Plan metadata:** recorded in the final docs commit.

Tracer gate (Task 1): the `--only` gate and the 13-name check were re-run after commit `bf2ab692`. Both exited 0, so the plan went on to the remaining docs.

## P5 claim-check record (the three current docs)

| Doc | P4 lint | JUCE symbols (8.0.15) | Repo paths / versions / counts | Plugin / module statements |
|---|---|---|---|---|
| microtonal-dorico-integration | start: 1 error (repo-path-missing), 2 warns (age, juce-version); close: 0 findings | fences quote the module, not JUCE: excerpts compared with `NoteExpression.h` (`applyPendingTuning`, `NEUpdateFn`, `NEQueryFn`, `VST3Extensions` members) and `NoteExpression_VST3.cpp` (`DispatchRegistrar`): match. JUCE side: `VST3ClientExtensions::Vst3RawEvent`, `onVst3RawEvent`, `queryIEditController` exist in the patched `juce_VST3ClientExtensions.h` | 1.1.2 (`module.yaml`); patch files 8.0.9 / 8.0.14 / 8.0.15 in `scripts/juce-patches/`; 13 consumers by `git grep`; `.doricolib` 6,431 B, 48 containers, 1 `kVST3NoteExpression`, `<pluginNames />`; packaging-template strings present; `scripts/verify-au-link.sh`, `modules/cmake/OuariconModules.cmake`, spike reference path exist; Phase 25 paths moved (fixed) | O-Lyrica excerpt condensed (note added: real base frequency is `tuningEngine->getFrequency` plus humanize, `trigger` takes 4 arguments); module behaviour checked against the 1.1.1 / 1.1.2 changelog and source |
| juce8-multichannel-spatial-audio | start: never-verified only; close: 0 | fences: `AudioChannelSet` statics (`create7point1point2`, `create7point1point4`, `ambisonic`, `quadraphonic`), `getAmbisonicOrder`, `getAmbisonicOrderForNumChannels`, `getChannelSet`, `getMainInputChannelSet`, `setBusesLayout`, `canApplyBusesLayout`, `applyBusLayouts`, `getBusBuffer`: all present. No rt- trap in any fence (no latency, DryWetMixer, IIR, oversampler or Synthesiser code). Layout table: every CoreAudio cell equals `toCoreAudio`'s result; every VST3 / AAX identifier exists in the bundled SDKs after the two fixes | version heading and the SDK sentence now name the pin; JUCE file paths updated to `juce_audio_processors_headless` | none (no plugin named) |
| sound-spatialization-algorithms | start: never-verified only; close: 0 | no JUCE code (theory doc, D-11) | the one repo path added (`plugins/O-Octagon/Source/DSP/DbapSolver.h`) exists; memory slug resolves | O-Octagon DBAP statement checked against `DbapSolver.h` (grep `2011-04-14`) |

## Table A: Audit-row re-verification

| Doc | Audit row (AUDIT-2026-11-17) | Token / hits at start | Verdict |
|---|---|---|---|
| microtonal-dorico-integration | :38 JUCE 8.0.4 (patch) | `note-expression-juce-8.0.4.patch` 1 | confirmed; fixed to 8.0.15 |
| microtonal-dorico-integration | :42 note-expression 1.1.0 (:47) | `(v1.1.0;` 1 | confirmed (module is 1.1.2); fixed |
| microtonal-dorico-integration | :42 8.0.4 patch (:101-104) | `8.0.4` 3 (lines 5, 101, 104) | confirmed; 101 kept historical, 104 fixed |
| microtonal-dorico-integration | :42 7 consumers (:169 / :244) | `seven Phase 24` 1; `8 cohort` 4 | changed: :169 is a historical Phase 24 sentence (kept, current list added after it); the "8 cohort" mentions at :244 / :274 / :526 were current claims (reworded); :474 historical |
| microtonal-dorico-integration | :42 omits live mid-note NE dropped | `mid-note` 0 | confirmed; sentence + hub link added |
| microtonal-dorico-integration | :42 spike skill / registry.yaml drift | n/a (not this doc) | out of scope (EDGE-03, modules/ read only); see table H |
| juce8-multichannel-spatial-audio | :41 7.1 -> `MPEG_7_1_C` (:36) | `MPEG_7_1_C` 1 | changed: the tag is JUCE's correct `toCoreAudio` result for `create7point1()`; it is wrong only as a statement about Logic. Cell qualified, hub links added |
| juce8-multichannel-spatial-audio | :41 device order, 10 named formats, effects cannot be multi-out | `Emagic` 0, `named` 0, `multi-out` 0 | confirmed omissions; all three stated with hub links |
| logic-pro-multichannel-octaphonic-dbap | :41 written before Aug 11 / 14 measurements (:36-43) | format table 1 | confirmed: the table itself is right; the measurement links and As Built were added, body kept (D-25) |
| sound-spatialization-algorithms | :41 missing DBAP-for-irregular + 2011 errata | `DBAP` 0, `2011` 0 | confirmed; §4.5 added |
| spatial-plugin-briefs | :56 O-Orbit equal-power + Haas (:22-50) | `equal-power` 3, `Haas` 4 | confirmed: shipped SAF VBAP, no Haas stage (`grep -ri haas plugins/O-Orbit/Source` 0) |
| spatial-plugin-briefs | :56 four briefs never built | `O-Sphere` etc. in `PLUGINS.md` 0, `plugins/` 0 | confirmed |
| spatial-plugin-briefs | :56 O-Octagon (1.17.0) absent | `O-Octagon` 0 | confirmed; O-Octagon is now 1.17.1 |

## Table B: Snippet compile record (D-03)

No snippet was corrected or added, so no scratch harness was built. The only code changes were two VST3 identifiers in a table (`kMono`, `kAmbi2cdOrderACN`), checked against `vstspeaker.h` in the JUCE 8.0.15 tree, and the DBAP formula in prose.

## Table C: Finding dispositions (D-05, D-07)

| Doc | Finding at start | Disposition |
|---|---|---|
| microtonal-dorico-integration | error repo-path-missing :104 | fixed (8.0.15 patch path) |
| microtonal-dorico-integration | warn age-stale :4, juce-version-stale :5 | fixed by the stamp after the claim-check |
| juce8-multichannel-spatial-audio | warn never-verified | fixed by the stamp |
| sound-spatialization-algorithms | warn never-verified | fixed by the stamp |
| logic-pro-multichannel-octaphonic-dbap | warn never-verified | kept: true signal on an as-built-noted doc not claim-checked (D-14) |
| spatial-plugin-briefs | warn never-verified | kept: same reason |

No pattern-rule findings in any of the five docs, no suppressions written. No info findings.

## Table D: Fact classification (D-33)

| Path | Line (8f348be1) | Col | Type | Match | Class | Action |
|---|---|---|---|---|---|---|
| `research/microtonal-dorico-integration.md` | 5 | 16 | juce-version-frontmatter | `8.0.4` | current claim | stamped: verify-freshness.py set juce_version to the pin 8.0.15 (.github/juce-version.txt) and last_verified 2026-11-18 after the claim-check |
| `research/microtonal-dorico-integration.md` | 101 | 6 | juce-version | `8.0.4` | historical | kept byte-identical: spike-era fact (the spike ran on 8.0.4); new paragraph after it states the pin is 8.0.15 as of f68e8298 and that upstream 8.0.15 still drops NE in MidiEventList::toMidiMessage (juce_VST3Common.h) |
| `research/microtonal-dorico-integration.md` | 104 | 24 | note-expression | `note-expression-juce-8.0.4` | current claim | fixed: patch path now scripts/juce-patches/note-expression-juce-8.0.15.patch (apply-juce-patches.sh derives the file from .github/juce-version.txt); clears repo-path-missing |
| `research/microtonal-dorico-integration.md` | 104 | 24 | patch-file | `note-expression-juce-8.0.4.patch` | current claim | fixed: scripts/juce-patches/note-expression-juce-8.0.15.patch exists at f68e8298; the 8.0.4 file does not |
| `research/microtonal-dorico-integration.md` | 104 | 45 | juce-version | `8.0.4` | current claim | fixed with the patch path (8.0.15 = .github/juce-version.txt); as-of f68e8298 stated in the paragraph that follows |
| `research/microtonal-dorico-integration.md` | 474 | 9 | plugin-count | `8 cohort plugins` | historical | kept byte-identical: v1.6 carry-forward note written for the 8-plugin v1.5 cohort; a line after the paragraph adds "(The cohort was 8 plugins at the time; as of f68e8298 the module has 13 consumers.)" |
| `research/microtonal-dorico-integration.md` | 526 | 7 | plugin-count | `8 plugins` | current claim | fixed: troubleshooting symptom reworded to "A consumer plugin's installer leaves out the suite asset"; the consumer count (13 as of f68e8298, git grep of plugins/*/CMakeLists.txt) lives in the TuningEngine composition section |
| `research/juce8-multichannel-spatial-audio.md` | 17 | 18 | juce-version | `8.0.4` | current claim | fixed: heading now reads JUCE Version: 8.0.15 (re-verified 2026-11-18 at f68e8298; pin in .github/juce-version.txt); doc claim-checked and stamped |
| `research/juce8-multichannel-spatial-audio.md` | 598 | 69 | juce-version | `8.0.4` | current claim | fixed: JUCE 8.0.15 (the pin as of f68e8298) bundles the SDK with 5th-7th order arrangements, cited by Ambisonics::mappings in juce_audio_processors_headless/format_types/juce_VST3Common.h |
| `research/logic-pro-multichannel-octaphonic-dbap.md` | 20 | 19 | juce-version | `8.0.14` | historical | kept byte-identical: research-date record (2026-08-10, JUCE 8.0.14); the doc is as-built-noted and not stamped; As Built row states the pin is now 8.0.15 (.github/juce-version.txt) |

Counts: current claim 7, historical 3; total 10. SC2 check: `git diff 8f348be1 -- <the five docs> | grep '^-.*8\.0\.4'` lists 4 lines (juce8-multichannel :17 and :598, Dorico :5 and :104), all classed current claim.

Acceptance note (Task 2): `grep -c 'MPEG_7_1_C' research/juce8-multichannel-spatial-audio.md` is 1, not 0. That hit is the 7.1 row's CoreAudio cell, kept on purpose as a correct non-Logic mapping: in JUCE 8.0.15 `CoreAudioLayouts::toCoreAudio` returns the first `SpeakerLayoutTable` entry whose channel set equals `create7point1()`, and that entry is `kAudioChannelLayoutTag_MPEG_7_1_C` (`modules/juce_audio_basics/native/juce_CoreAudioLayouts_mac.h`). `kAudioChannelLayoutTag_Emagic_Default_7_1` maps to the SDDS set. The cell now names Logic's tag.

## Table E: D-08 scan (gate SCAN lines)

| Rule | grep | lint | suppressed | unexplained | Explanation |
|---|---|---|---|---|---|
| stock-synthesiser | 2 | 0 | 0 | microtonal-dorico-integration.md:187, :188 | prose naming the Phase 24 propagation-pattern variants ("classic-Synthesiser-multi-osc", "classic-Synthesiser-physical-period", "classic-Synthesiser-multi-sub-voice"); a historical catalogue, no stock Synthesiser code or recommendation |
| latency-override, setlatency-outside-processor, latency-int-cast, drywet-default-ctor, iir-default-ctor, coeffs-make-rt, oversampler-no-chunk | 0 | 0 | 0 | - | - |

## Table F: Status vs manifest

| Doc | Proposed | Actual | Note |
|---|---|---|---|
| microtonal-dorico-integration | current | current | matches; stamped |
| juce8-multichannel-spatial-audio | current | current | matches; stamped |
| logic-pro-multichannel-octaphonic-dbap | as-built-noted | as-built-noted | matches |
| sound-spatialization-algorithms | current | current | matches; stamped |
| spatial-plugin-briefs | as-built-noted | as-built-noted | matches |

Frontmatter edits are line-level. The other four docs had no `summary`, `stages`, `agents` or `status`; those lines were inserted. The two as-built-noted docs also got `stale_reason` and `plugins`. The Dorico doc's `summary` and `related` lines were rewritten (the `related` paths had moved to `.planning/milestones/v1.5-phases/`), and it got `status` and `plugins` (the 13 consumers).

## Table G: Audit misses (D-12, claim-check findings the audit did not list)

| Doc | Finding | Action |
|---|---|---|
| microtonal-dorico-integration §Host-Side Quirks | said `updatePendingFromEvents` builds a `std::map<int32_t, int>`; since 1.1.2 it is a fixed 64-slot `std::array` (the map allocated on the audio thread) | corrected |
| microtonal-dorico-integration §Raw-event queue | omitted the 1.1.1 overflow drop | one clause added |
| microtonal-dorico-integration | three `.planning/phases/25-package-docs/...` paths and three `related:` paths are dead (moved to `.planning/milestones/v1.5-phases/`); the lint does not check `.planning/` paths | corrected |
| microtonal-dorico-integration | commit ids `819b2b4`, `cd2c2c6`, `db20a04`, `b8c9b00` resolve neither in the current history nor in the 2026-10-29 commit map | one note added; ids kept (history record) |
| microtonal-dorico-integration | O-Lyrica excerpt names a helper that does not exist (`computeBaseFrequencyViaTuningEngine`) and calls `trigger` with 2 arguments (4 in source) | note after the fence, excerpt kept as a condensed pattern |
| juce8-multichannel-spatial-audio §1 | VST3 column: `kMonoAAX` (not a VST3 identifier; `kMono`), `kAmbi2ndOrderACN` (the SDK spells it `kAmbi2cdOrderACN`) | corrected |
| juce8-multichannel-spatial-audio §4 | Logic column claimed 9.1.6 and ambisonics; Logic's ten named formats include neither | 9.1.6 "No"; ambisonics `[UNVERIFIED]` |
| juce8-multichannel-spatial-audio §4 | "A vs B layouts depend on ARM vs x86" had no source | replaced by the measured device order; old claim marked `[UNVERIFIED]` |
| juce8-multichannel-spatial-audio §1, §3, §6 | absolute `/Users/...` path with a line number, a `line 372-376` citation, and two `juce_audio_processors/` paths that moved to `juce_audio_processors_headless/` in 8.0.15 | grep-token citations, paths updated |
| logic-pro-multichannel-octaphonic-dbap §6 / §6a | listed the bounce-order and LFE-gain tests as open; O-Octagon 1.0.0 ran both (bounce order 1,2,3,4,7,8,5,6; LFE ordinary) | As Built row (body untouched, D-25) |

## Table H: Memory-vs-source disagreements and open plugin defects

| Item | Source of truth | Note |
|---|---|---|
| `modules/tuning/note-expression/module.yaml` `requirements.juce_patch` names `note-expression-juce-8.0.9.patch` and `juce_version: "8.0.4"`; its description also names the 8.0.9 patch | `.github/juce-version.txt` 8.0.15; `apply-juce-patches.sh` derives the patch name from the pin | module drift, modules/ read only; for a module bump (also noted in the audit for `registry.yaml`) |
| `modules/tuning/note-expression/README.md` heading says v1.1.0 | `module.yaml` 1.1.2 | module drift, for a module bump |
| `modules/tuning/note-expression/install-microtonal-suite.cmake.in` points at `git show 819b2b4:...` | the sha does not resolve | module drift |
| hub host-logic-* entries: "no Logic version is recorded" | `plugins/O-Octagon/CHANGELOG.md` `## [1.0.0]` records "Logic Pro 12.3, BlackHole 64ch" for the 2026-08-14 measurements | hub is orchestrator-owned; for Phase 33 |
| hub host-dorico-note-expression "Applies to" lists 12 consumers | `git grep` gives 13 (O-GranulatorInstrument adds the module and has its own stamped path, listed as its own row) | consistent, not a disagreement; recorded so 29-24 does not read 12 vs 13 as drift |
| O-Orbit `rt-iir-default-ctor` row is open in the RT hub | `plugins/O-Orbit/Source/DSP/DistanceModel.h` | open plugin item for /improve; linked from the briefs As Built |
| O-Octagon 1.17.1: when the host bypasses the VST3 with an 8-channel input negotiated, JUCE's default bypass passes all 8 track channels | `plugins/O-Octagon/CHANGELOG.md` `## [1.17.1]` | documented side effect, possibly worth an /improve (same family as host-bypass-sidechain-leak); not written into a doc |

## Table I: Link requests

0 requests. `link-requests-4a.md` says so. Hub links written directly: host-dorico-note-expression (1), host-logic-7-1-device-order (2 in juce8-multichannel, 2 in logic-pro-dbap), host-logic-named-surround-formats (5 in juce8-multichannel, 2 in logic-pro-dbap), host-au-cache and host-logic-au-io-config-cache (1 each), rt-iir-default-ctor and lic-saf-module-licences (1 each, briefs). One same-plan link: sound-spatialization-algorithms → logic-pro-multichannel-octaphonic-dbap.

## Table J: Traps written or not written

| Trap | Doc | Form | Written |
|---|---|---|---|
| Dorico NE at note-on only (D-29) | microtonal-dorico-integration, §Sample-offset timing | one sentence + host-dorico-note-expression | yes |
| Logic 7.1 device order (D-29) | juce8-multichannel (under the layout table, known issue 2); logic-pro-dbap (under the format table) | sentence + host-logic-7-1-device-order | yes |
| Logic named surround formats (D-29) | juce8-multichannel (under the layout table, the matrix note, issue 7, testing checklist); logic-pro-dbap | sentence + host-logic-named-surround-formats | yes |
| Logic per-version AU I/O cache | juce8-multichannel known issue 3 | sentence + host-au-cache, host-logic-au-io-config-cache | yes (not required by the plan; the doc already discussed the AU cache) |

## Files Created/Modified

- `research/microtonal-dorico-integration.md` - module 1.1.2, 8.0.15 patch, 13 consumers, 64-slot table, note-on-only sentence, moved paths, sha note, frontmatter, stamp
- `research/juce8-multichannel-spatial-audio.md` - Logic 7.1 / named formats / single-output effects with hub links, Logic matrix column, two VST3 identifiers, 8.0.15 paths, frontmatter, stamp
- `research/logic-pro-multichannel-octaphonic-dbap.md` - frontmatter, banner, measurement links, As Built (12 rows)
- `research/sound-spatialization-algorithms.md` - §4.5 DBAP, matrix row, frontmatter, stamp
- `research/spatial-plugin-briefs.md` - frontmatter, banner, As Built (6 rows)
- `.planning/phases/29-correction-pass-by-cluster/29-16-FACT-CLASS.tsv` - 10 rows
- `.planning/phases/29-correction-pass-by-cluster/link-requests-4a.md` - no requests

## Decisions Made

See key-decisions in the frontmatter.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Claim-check defects beyond the audit rows**
- **Found during:** Tasks 1 and 2 (P5)
- **Issue:** the stale `std::map` description, dead `.planning/phases/` paths and the misnamed O-Lyrica helper (Dorico doc), two invalid VST3 identifiers, Logic matrix cells and moved JUCE paths (multichannel doc)
- **Fix:** corrected in place (table G)
- **Committed in:** bf2ab692, 851ed5a6

**2. [Scope note] MPEG_7_1_C kept in the 7.1 row**
- The acceptance criterion allowed either 0 hits or a recorded correct non-Logic mapping. The JUCE source shows that the tag is right for JUCE, so removing it would have made the table wrong. It is recorded under table D.

**3. [Scope note] The Task 1 note on JUCE 8.0.4 is a paragraph after the sentence, not a line directly after hit line 101**
- Line 101 is the first line of a three-line sentence. A line inserted after it would split the sentence. The note was placed after the paragraph, and line 101 stays byte-identical (G10 PASS).

---

**Total deviations:** 1 auto-fixed (Rule 1), 2 scope notes
**Impact on plan:** all within the five owned docs; no file outside the manifest touched.

## Issues Encountered

None.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- Cluster 4a is gated: `29-gate.py --plan 29-16` prints `SUMMARY plan=29-16 docs=5 fails=0`.
- For 29-24: no link requests; the hub observations in table H (Logic 12.3 recorded in the O-Octagon CHANGELOG; the 12 vs 13 consumer framing) are hub-side and for Phase 33.
- Module drift for a later module bump: the note-expression `module.yaml` patch file and juce_version, the README version, and the install script's dead sha.

---
*Phase: 29-correction-pass-by-cluster*
*Completed: 2026-11-18*

## Self-Check: PASSED

- FOUND: the five research docs, `29-16-FACT-CLASS.tsv`, `link-requests-4a.md`
- FOUND commits: bf2ab692, 851ed5a6, 09cac9bf, a92c1d8f, 8225c95d, 34baa55e (all ancestors of HEAD)
- Acceptance: MPEG_7_1_C 1 (recorded under table D), `#host-logic-7-1-device-order)` 2, `irregular` 6, `VBAPRenderer.cpp` 1, `#host-dorico-note-expression)` 1; gate `SUMMARY plan=29-16 docs=5 fails=0`
