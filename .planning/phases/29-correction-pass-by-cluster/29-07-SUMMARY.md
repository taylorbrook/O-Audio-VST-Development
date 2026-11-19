---
phase: 29-correction-pass-by-cluster
plan: 07
subsystem: research-corpus
tags: [research, stutter, beat-repeat, granular, playhead, iir, arraycoefficients, juce-8.0.15]

requires:
  - phase: 29-01
    provides: "29-MANIFEST.md ownership, 29-FACT-HITS.tsv, 29-gate.py, cluster protocol P0-P12"
  - phase: 28-hub-docs
    provides: "rt-coeffs-make-rt, rt-iir-default-ctor and rt-setlatency-outside-processor anchors the spokes now link to"
provides:
  - "stutter-effects-research-findings: three dead plugins/tache_plugins/Scatter paths reclassified to the commits that moved (b7fcc2d7) and deleted (89b427ed) Scatter; PositionInfo fence null / empty-Optional fix; setlatency hub link; current, stamped 8.0.15"
  - "path-b-beat-repeater: three audio-thread Coefficients::make calls corrected to ArrayCoefficients in place under two callouts; short-host-block buffer fix (ASan heap overflow); as-built-noted with a 9-row As Built (O-Polystutter 1.19.1)"
  - "path-c-playhead-modulator: four BandSplitter Coefficients::make calls corrected under a callout; 'Linkwitz-Riley, flat sum' comment corrected (measured -26.7 dB notch); makeCopyOf without reallocation; as-built-noted with a 7-row As Built (O-Tapestop Scratch envelope)"
  - "path-a-granular-stutter-engine: as-built-noted with a 10-row As Built (O-GrainScatter 3.6.0; Scatter deleted)"
  - "stutter-effects/README: new frontmatter (created 2026-01-15), as-built-noted, banner, 5-row As Built mapping the three paths to shipped plugins"
  - "29-07-FACT-CLASS.tsv (4 rows) and link-requests-1f.md (none)"
affects: [29-24, phase-33]

actuals:
  tokens: 4670
  tasks: 3
  commits: 6
plan_head_before: dbfa694c4b91fd07de5adcb02131c4dac5ac5bba
plan_head_after: 213d64737bca8a9818ca15fa9f2321103ec16e76

tech-stack:
  added: []
  patterns:
    - "Allocation count through libmalloc's malloc_logger hook in a non-ASan build (ASan replaces malloc, so the hook sees nothing); ASan runs separately for memory errors"
    - "A design-doc fence is extracted verbatim from the original (git show HEAD:) and the corrected file into one harness, each in its own namespace, so the negative control and the fix run side by side"

key-files:
  created:
    - .planning/phases/29-correction-pass-by-cluster/29-07-FACT-CLASS.tsv
    - .planning/phases/29-correction-pass-by-cluster/link-requests-1f.md
  modified:
    - research/stutter-effects/stutter-effects-research-findings.md
    - research/stutter-effects/path-b-beat-repeater.md
    - research/stutter-effects/path-c-playhead-modulator.md
    - research/stutter-effects/path-a-granular-stutter-engine.md
    - research/stutter-effects/README.md

key-decisions:
  - "The three path docs and the stutter README are as-built-noted, not current as the manifest proposed: each is a build plan whose subject shipped (Path A as O-GrainScatter, Path B as O-Polystutter, Path C's envelope in O-Tapestop), which is D-17 row 1; the findings doc stays current"
  - "D-05's premise for the stutter coefficient findings was wrong: none of the seven Coefficients::make calls ran in prepare(). All seven were corrected to the rt-coeffs-make-rt Right form (ArrayCoefficients assigned in place), none suppressed"
  - "ProcessorDuplicator<IIR::Filter, IIR::Coefficients> needs no rt-iir-default-ctor seeding: its default state is IIR::Coefficients(), six values, order 2 (measured order 2 after prepare and after every update)"
  - "The dead Scatter paths existed (plugins/tache_plugins/Scatter, moved by b7fcc2d7, deleted by 89b427ed), so they are rewritten as plain text plus `git show b7fcc2d7^:...` retrieval commands, not marked [UNVERIFIED]"
  - "The as-built-noted docs keep juce_version 8.0.4 and are not stamped (D-14), as plan 29-06 did for its as-built-noted docs; their hit rows are historical"

patterns-established:
  - "A plan doc whose plugin shipped under another name gets plugins: [<shipped plugin>] and an As Built first row stating the name change and the starting point's fate"

requirements-completed: [FIX-01, FIX-02, STAT-03]

coverage:
  - id: D1
    description: "Three repo-path-missing errors and seven coeffs-make-rt warns dispositioned: paths reclassified, all seven calls corrected under Corrected callouts, no suppression (FIX-01)"
    requirement: FIX-01
    verification:
      - kind: other
        ref: "python3 .planning/phases/29-correction-pass-by-cluster/29-gate.py --plan 29-07 (G2, G6): SUMMARY plan=29-07 docs=5 fails=0"
        status: pass
      - kind: other
        ref: "scratch harness h07/t2 (orig vs fix: TapeDegrader 24 -> 0 allocs, RepeatLane 30 -> 0, BandSplitter::setSettings 96 -> 0, filter order 2 throughout)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Every 29-FACT-HITS row for the five docs classified (FIX-02)"
    requirement: FIX-02
    verification:
      - kind: other
        ref: "29-gate.py --plan 29-07 G10; --render-class-table: current claim 1, historical 3"
        status: pass
    human_judgment: false
  - id: D3
    description: "Five docs carry valid frontmatter with a status; the README gains frontmatter that passes entry_errors in-process (STAT-03)"
    requirement: STAT-03
    verification:
      - kind: other
        ref: "29-gate.py --plan 29-07 G1, G3, G4, G5, G7; head -1 research/stutter-effects/README.md is ---"
        status: pass
    human_judgment: false
  - id: D4
    description: "Status change of four docs from the manifest's current to as-built-noted, and the wording of their banners, stale_reason sentences and As Built rows"
    verification: []
    human_judgment: true
    rationale: "The manifest is the place the user reviewed statuses; changing four of five is a judgment the user should confirm, and whether each As Built row reads fairly is a reader judgment"

duration: 16min
completed: 2026-11-19
status: complete
---

# Phase 29 Plan 07: Cluster 1f (stutter family) Summary

**All seven stutter coefficient findings were real audio-thread allocations, not the prepare()-time calls the audit assumed. They are corrected to `ArrayCoefficients` assigned in place, and the harness measured 24, 30 and 96 allocations going to 0. The claim-check also turned up three more defects in the path code: an ASan heap overflow on short host blocks in Path B, a "Linkwitz-Riley, flat sum" crossover that notches −26.7 dB at each crossover, and an empty-Optional dereference in the findings doc. The three Scatter paths existed until July, so they now name the commits that moved and deleted Scatter. Four of the five docs end as-built-noted rather than current, because the three paths shipped as O-GrainScatter, O-Polystutter and O-Tapestop's Scratch envelope. The findings doc is current and stamped 8.0.15, and the README has frontmatter.**

## Performance

- **Duration:** 16 min (wall clock per `date`)
- **Started:** 2026-11-19T00:11:48Z
- **Completed:** 2026-11-19T00:28Z
- **Tasks:** 3
- **Files modified:** 7 (5 docs, 2 new phase files)

## Accomplishments

- `stutter-effects-research-findings`:
  - The Scatter section is now in the past tense. It names `b7fcc2d7` (moved to archive/, 2026-07-02) and `89b427ed` (deleted, 2026-07-20) and gives `git show b7fcc2d7^:...` commands.
  - The line-number heading became a function name.
  - The PositionInfo fence now checks `getPlayHead()` and the Optional before dereferencing.
  - The latency sentence now links rt-setlatency-outside-processor.
  - Current, stamped.
- `path-b-beat-repeater`:
  - `applyFilterSweep` and `applyHFRolloff` corrected under two callouts.
  - `processBlock` sizes its work buffers to the host block without reallocating.
  - `plugins: [O-Polystutter]`, as-built-noted, banner, 9-row As Built.
- `path-c-playhead-modulator`:
  - `BandSplitter::updateFilters` corrected under a callout, with the crossover comment fixed.
  - `split` copies without reallocating.
  - `plugins: [O-Tapestop]`, as-built-noted, banner, 7-row As Built.
- `path-a-granular-stutter-engine`: `plugins: [O-GrainScatter]`, as-built-noted, banner, 10-row As Built.
- `stutter-effects/README`: frontmatter (`created` 2026-01-15, `type: guide`, three plugins), as-built-noted, banner, 5-row As Built.
- Plan gate: `SUMMARY plan=29-07 docs=5 fails=0`.

## Task Commits

1. **Task 1: findings doc end to end** - `6a27374a` (docs). Tracer gate: auto mode off, `human_verify_mode` end-of-phase, automated-only verify. It was re-run and passed (`docs=1 fails=0`, `` `plugins/tache_plugins `` count 0), so the plan continued.
2. **Task 2: path-b and path-c** - path-b `22bfb471`, path-c `85f4ee15` (docs)
3. **Task 3: path-a, README, plan close** - path-a `991daf11`, README `23bc8fa3`, class TSV + link requests `213d6473` (docs)

## Table A: Audit-row re-verification

The leads come from `.planning/research/AUDIT-2026-11-17.md` and the manifest's Audit rows column. Each one was located by token at `dbfa694c`.

| Doc | Audit row | Token / hits | Verdict |
|---|---|---|---|
| stutter-effects/README | CL "No frontmatter (13): ... stutter-effects/README" | first line `# Stutter Audio Effects Research`: 1 | confirmed. Frontmatter added |
| stutter-effects/* | Current list | `stutter-effects/*`: 1 row | refuted for README, path-a, path-b, path-c. Each is a build plan whose subject shipped, so they are as-built-noted (table F). Confirmed for the findings doc after the table G fixes |
| path-b | Current-list note ":415 ProcessorDuplicator<IIR::Filter> fine if coeffs set in prepare" | `ProcessorDuplicator<juce::dsp::IIR::Filter<float>,`: 2 | changed. The declarations are fine (default state is order 2, measured). But the coefficients are not set in prepare: all three `make*` calls run in `processBlock` paths, so they were corrected, not suppressed |
| path-c | Current-list note ":918 ProcessorDuplicator<IIR::Filter> fine if coeffs set in prepare" | `ProcessorDuplicator<juce::dsp::IIR::Filter<float>,`: 4 | changed. Same as path-b. `updateFilters()` runs from `prepare()` and from `setSettings()`, which is the crossover setter used during playback |
| findings | lint repo-path-missing ×3 (`plugins/tache_plugins/Scatter/...`) | `` `plugins/tache_plugins ``: 3 | changed. The paths existed until `b7fcc2d7` / `89b427ed` (`git log --all -- plugins/tache_plugins`). Rewritten as current-claim facts with an as-of sha; backticked count now 0 |

## Table B: Snippet compile record (D-03)

Scratch harness `h07/` lives in the session scratchpad. Each test is one TU with `juce_core`, `juce_audio_basics` and `juce_dsp` (`clang++ -std=c++17 -DNDEBUG=1 -x objective-c++ -I ~/JUCE/modules`, `JUCE_BUILDNUMBER 15`). They link the h04 unity objects. Fences are extracted verbatim with `fence.py`, the original from `git show HEAD:` and the fix from the working tree. Allocations are counted with libmalloc's `malloc_logger` hook in builds without ASan. Memory errors are checked in separate ASan builds. Nothing from the harness is committed.

Every `juce::` symbol in the four docs' fences exists in `~/JUCE/modules` 8.0.15, and none was missing: path-a 11, path-b 25, path-c 17, findings 4. That includes `dsp::LinkwitzRileyFilter`, which the path-c note now names.

| Doc | Locating token | Fix type | Record |
|---|---|---|---|
| findings | `if (const auto posInfo = playHead->getPosition())` | in place | compiled and run (8.0.15, 2026-11-18): null head, then empty Optional, then 128 BPM / ppq 4.5. The fix reads correctly with no dereference. Negative control: the original fence on an empty Optional trips the libc++ hardening assertion `optional operator-> called on a disengaged value` (exit 134) |
| findings | SmoothedValue, FloatVectorOperations, ScopedNoDenormals, atomic peak fences | none | compiled and run verbatim (8.0.15, 2026-11-18) |
| path-b | `*filter.state = juce::dsp::IIR::ArrayCoefficients<float>::makeHighPass(` | in place | compiled (8.0.15, 2026-11-18). `RepeatLane::processBlock` ×16 with sweep 0.5 made 30 allocations originally and 0 after the fix. Filter order is 2 throughout |
| path-b | `*rolloffFilter.state = juce::dsp::IIR::ArrayCoefficients<float>::makeLowPass(` | in place | compiled (8.0.15, 2026-11-18). `TapeDegrader::processRepeat` ×8 at rolloff 0.5 made 24 allocations originally and 0 after the fix. Order 2 |
| path-b | `dryBuffer.makeCopyOf(buffer, true);` | in place | compiled and run (8.0.15, 2026-11-18) with the doc's processor as a struct, at blocks 512 / 256 / 100 / 512. Negative control: the original gives an ASan `heap-buffer-overflow` READ on the first 256 block, because the lane loops 512 samples over a 256-sample dry copy. Fixed: clean under ASan, and 0 allocations after the first call to `juce::Random::getSystemRandom()` (its static init, which is not this code) |
| path-c | `using ArrayCoeffs = juce::dsp::IIR::ArrayCoefficients<float>;` (`updateFilters`) | in place | compiled (8.0.15, 2026-11-18). `setSettings` ×8 made 96 allocations originally and 0 after the fix. All four orders are 2 after prepare |
| path-c | `low.makeCopyOf(input, true);` | in place | compiled (8.0.15, 2026-11-18). `split` + `recombine` over blocks 512 / 256 / 100 / 512 / 300, with band buffers sized by `setSize` as in `MultibandTimeProcessor::prepare`: 12 allocations originally, 0 after the fix |
| path-c | crossover note (`not a Linkwitz-Riley crossover`) | in place (comment) | measured (8.0.15, 2026-11-18) at 48 kHz. Summed bands: −0.58 dB at 50 Hz, **−26.65 dB at 200 Hz**, −0.89 dB at 1 kHz, **−26.65 dB at 4 kHz**, −0.67 dB at 12 kHz. Identical before and after, because the note documents the behaviour and does not change it |
| path-a, other path-b / path-c fences | `ScatterAudioProcessor::` sketches, JS editor, parameter layouts | none | not compiled. They are sketches against deleted Scatter source or UI code. No sentence was added, because no code in them was corrected |

## Table C: Finding dispositions (D-05, D-07)

| Doc | Line at start | Rule | Severity | Disposition | Enclosing function |
|---|---|---|---|---|---|
| findings | 46, 48, 49 | repo-path-missing | error | fixed: plain-text historical path plus removal commits and `git show` commands | n/a (prose) |
| path-b | 350 | coeffs-make-rt | warn | fixed (callout, ArrayCoefficients in place) | `RepeatLane::applyFilterSweep`, called from `RepeatLane::processBlock` |
| path-b | 357 | coeffs-make-rt | warn | fixed (same callout) | `RepeatLane::applyFilterSweep` |
| path-b | 657 | coeffs-make-rt | warn | fixed (callout) | `TapeDegrader::applyHFRolloff`, called from `TapeDegrader::processRepeat` per repeat block |
| path-c | 854, 857, 859, 862 | coeffs-make-rt | warn | fixed (one callout over the fence) | `BandSplitter::updateFilters`, called from `prepare()` and from `setSettings()` (`MultibandTimeProcessor::setCrossoverFrequencies`) |
| findings | 4, 5 | age-stale, juce-version-stale | warn | fixed by stamp | n/a |
| path-a, path-b, path-c | 4, 5 | age-stale, juce-version-stale | warn | left. These are correct signals on unstamped as-built-noted docs (D-14), and G2 allows them | n/a |
| README | 1 | never-verified | warn | left. Same reason (as-built-noted, not stamped) | n/a |

No suppression was written. All seven coefficient calls were wrong in context, so suppressing them would have violated D-05 / T-29-15. Info, reviewed: none. Lint at close: 0 error. The 7 remaining warns are all staleness warns on as-built-noted docs.

## Table D: Fact classification (D-33)

| Path | Line (8f348be1) | Col | Type | Match | Class | Action |
|---|---|---|---|---|---|---|
| `research/stutter-effects/path-a-granular-stutter-engine.md` | 5 | 16 | juce-version-frontmatter | `8.0.4` | historical | kept: the doc is as-built-noted and was not stamped, so juce_version records the version it was last verified against (D-14) |
| `research/stutter-effects/path-b-beat-repeater.md` | 5 | 16 | juce-version-frontmatter | `8.0.4` | historical | kept: the doc is as-built-noted and was not stamped, so juce_version records the version it was last verified against (D-14) |
| `research/stutter-effects/path-c-playhead-modulator.md` | 5 | 16 | juce-version-frontmatter | `8.0.4` | historical | kept: the doc is as-built-noted and was not stamped, so juce_version records the version it was last verified against (D-14) |
| `research/stutter-effects/stutter-effects-research-findings.md` | 5 | 16 | juce-version-frontmatter | `8.0.4` | current claim | stamped 8.0.15 by verify-freshness.py after the P5 claim-check (as of 2026-11-18) |

Counts: current claim 1, historical 3; total 4. The README has no hit rows, because it had no frontmatter and no body token at `8f348be1`. The three Scatter path fixes are current-claim facts but not hit-list tokens, so they appear in table A only.

## Table E: D-08 scan (gate SCAN lines)

```
SCAN latency-override grep=0 lint=0 suppressed=0 unexplained=-
SCAN setlatency-outside-processor grep=1 lint=0 suppressed=0 unexplained=research/stutter-effects/stutter-effects-research-findings.md:343
SCAN latency-int-cast grep=0 lint=0 suppressed=0 unexplained=-
SCAN drywet-default-ctor grep=1 lint=0 suppressed=0 unexplained=research/stutter-effects/stutter-effects-research-findings.md:61
SCAN iir-default-ctor grep=6 lint=0 suppressed=0 unexplained=research/stutter-effects/path-b-beat-repeater.md:422,research/stutter-effects/path-b-beat-repeater.md:712,research/stutter-effects/path-c-playhead-modulator.md:930,research/stutter-effects/path-c-playhead-modulator.md:932,research/stutter-effects/path-c-playhead-modulator.md:934,research/stutter-effects/path-c-playhead-modulator.md:936
SCAN coeffs-make-rt grep=4 lint=0 suppressed=0 unexplained=research/stutter-effects/path-b-beat-repeater.md:357,research/stutter-effects/path-b-beat-repeater.md:364,research/stutter-effects/path-b-beat-repeater.md:668,research/stutter-effects/path-b-beat-repeater.md:1211
SCAN stock-synthesiser grep=0 lint=0 suppressed=0 unexplained=-
SCAN oversampler-no-chunk grep=0 lint=0 suppressed=0 unexplained=-
```

None of the unexplained hits is a missed finding:
- **findings :343:** the Latency Reporting sentence. It states the correct rule (the processor calls `setLatencySamples()` from `prepareToPlay()`) and links the hub. It is prose.
- **findings :61:** a table cell naming Scatter's `juce::dsp::DryWetMixer<float>`. It is prose about a deleted plugin. Scatter's source shows no `setWetLatency` and no reported latency, so the default constructor's zero wet-latency capacity was never exercised.
- **iir-default-ctor (6):** the `ProcessorDuplicator<juce::dsp::IIR::Filter<float>,` template arguments. `ProcessorDuplicator()` creates `new IIR::Coefficients()`, which assigns six values (order 2), and every `MonoProcessorType` shares that state. The harness read order 2 after `prepare` and after every update, so there is no order change and no state re-size (`juce_ProcessorDuplicator.h`, `IIR::Coefficients::Coefficients()` in `juce_IIRFilter.cpp`).
- **coeffs-make-rt :357 / :364 / :668:** the corrected `ArrayCoefficients<float>::make*` calls, which the rule exempts. **:1211:** the As Built grep token `ArrayCoefficients<float>::makeLowPass` (shipped `TapeDegrader.cpp`).

## Table F: Status vs manifest

| Doc | Proposed | Actual | Reason |
|---|---|---|---|
| stutter-effects-research-findings | current | current | matches (after the table G fixes) |
| path-a-granular-stutter-engine | current | as-built-noted | a build plan ("Extend Scatter", "Estimated Development Time") whose subject shipped as O-GrainScatter. Its starting point, Scatter, is gone. D-17 row 1 |
| path-b-beat-repeater | current | as-built-noted | a build plan ("New plugin from scratch") that shipped as O-Polystutter. Triggers, tape stage and filter differ. D-17 row 1 |
| path-c-playhead-modulator | current | as-built-noted | a build plan that was never built as its own plugin. Its envelope shipped in O-Tapestop, which is "at least one concept shipped, in any form". D-17 row 1 |
| stutter-effects/README | current | as-built-noted | an index whose recommendations ("Start with Path A: 80% of code exists in Scatter") the claim-check could not pass. Same treatment as glitch-effects/README in 29-06 |

The gate printed four `status-changed` NOTEs, one per row above. The plan allows this ("or carries the status the claim-check required with the reason in table F"). These docs keep normal discovery: as-built-noted is not demoted.

## Table G: Audit misses (D-12, claim-check findings in docs the audit called current)

| Doc | Finding | Action |
|---|---|---|
| findings, Level 1 | "Found complete working granular stutter implementation at `plugins/tache_plugins/Scatter/`". Scatter was deleted on 2026-07-20 | rewritten in the past tense with the move and delete commits, plus the O-GrainScatter lineage (`plugins/O-GrainScatter/NOTES.md`, grep `Scatter plugin`) |
| findings, Level 1 | "Core Algorithm (from PluginProcessor.cpp:400-489)" is a line-number citation into a deleted file (28 D-04) | "condensed from Scatter's `processGrainVoices()`" |
| findings, Thread 3 | `posInfo->getBpm()` dereferences `getPosition()`'s Optional unchecked, and `playHead` is not null-checked (measured trap, table B) | both checked |
| path-b §1.3 / §3.1 | the audit's "fine if coeffs set in prepare". The coefficients are built per block on the audio thread | corrected (tables B, C) |
| path-b §2.1 | `laneOutputBuffer` stays at `samplesPerBlock` while `dryBuffer.makeCopyOf(buffer)` shrinks to the host block, so a lane reads past the dry copy (ASan heap overflow), and each size change reallocates | both buffers sized to the block with `avoidReallocating` |
| path-c §3.1 | "Linkwitz-Riley crossover (flat summed response)" over single Q-0.707 Butterworth sections. The sum notches −26.65 dB at each crossover (measured) | comment corrected, pointing at `juce::dsp::LinkwitzRileyFilter`. The filters themselves are unchanged (design choice, D-11) |
| path-c §3.1 | `makeCopyOf(input)` reallocates the band buffers whenever the host block size changes (12 allocations over 5 blocks) | `makeCopyOf(input, true)` |

Not changed (bounded by D-11, or not a defect at this status):
- path-a §2.2 `engageFreeze()` calls `frozenBuffer.setSize` and §3.3 returns a `std::vector`. Both allocate, but the doc never says which thread calls them. The shipped design is cited in As Built (`FreezeManager.h`).
- path-a §3.3 calls its bucket algorithm "Bjorklund's". It yields a Euclidean rhythm, possibly rotated, which is theory (D-11).
- path-b `juce::Random::getSystemRandom()` on the audio thread: shared state, but no allocation after the first call. Not a hub trap. The shipped plugin uses a seeded `CounterRng`.
- findings "Some hosts only check on plugin load" and the commercial-plugin facts are external and were not re-fetched (D-11).

## Table H: Memory-vs-source disagreements and open plugin defects

| Item | Source of truth | Note |
|---|---|---|
| Audit "path-b / path-c ProcessorDuplicator fine if coeffs set in prepare" | the docs' own call graphs | The audit skimmed, and the coefficients are set on the audio thread. Corrected in the docs. No memory slug is involved |
| O-Tapestop source comments cite `research/stutter-effects/path-c-playhead-modulator.md:328-367` | `plugins/O-Tapestop/Source/dsp/ScratchEnvelope.h` | This line citation drifts with every doc edit. This plan moved it by +4 lines (frontmatter and banner). Outside the corpus, noted for O-Tapestop's next /improve; no plugin edit |
| PLUGINS.md O-Polystutter "Packaged v1.12.4 — repackage pending" | `plugins/O-Polystutter/CMakeLists.txt` 1.19.1 | already noted by 29-06. No edit |

No memory slug was cited or contradicted in this cluster. No open plugin defect was found: the shipped O-Polystutter filters already use the corrected form (`RepeatLane::updateFilterCoefficients`, `TapeDegrader::updateRolloffFilter`).

## Table I: Link requests

0. `link-requests-1f.md` reads "No link requests." Every link written stays inside cluster 1f (README → path docs and their `#as-built` anchors, README → findings) or goes into a hub (rt-coeffs-make-rt, rt-setlatency-outside-processor), so each was written directly.

## Table J: Traps written or not written

| Doc | Trap | Written | Where | Evidence |
|---|---|---|---|---|
| path-b, path-c | rt-coeffs-make-rt | yes, as Corrected callouts over the fixed fences (3) | §1.3, §3.1 (path-b); §3.1 (path-c) | hub anchor; harness counts |
| findings | rt-setlatency-outside-processor | yes, one sentence with a hub link | Thread 3, Latency Reporting | hub anchor |
| path-b, path-c | rt-iir-default-ctor | no | n/a | `ProcessorDuplicator`'s default state is already order 2 (measured), so the trap does not apply |
| all five | DryWetMixer, stock Synthesiser, oversampler chunking, SmoothedValue NaN | no | n/a | no fence uses them with latency, voices, oversampling or a NaN path. Findings' `SmoothedValue` fence calls `reset(sampleRate, 0.01)`, which is the ramp-length overload, not a NaN clear |

## Files Created/Modified

- `research/stutter-effects/stutter-effects-research-findings.md`: Scatter paths, PositionInfo fix, latency link, current + stamp
- `research/stutter-effects/path-b-beat-repeater.md`: two callouts, three corrected calls, buffer sizing, plugins, status, stale_reason, banner, As Built
- `research/stutter-effects/path-c-playhead-modulator.md`: callout, four corrected calls, crossover note, makeCopyOf, plugins, status, stale_reason, banner, As Built
- `research/stutter-effects/path-a-granular-stutter-engine.md`: plugins, status, stale_reason, banner, As Built
- `research/stutter-effects/README.md`: new frontmatter, banner, As Built
- `.planning/phases/29-correction-pass-by-cluster/29-07-FACT-CLASS.tsv`: 4 D-33 rows
- `.planning/phases/29-correction-pass-by-cluster/link-requests-1f.md`: none

## Decisions Made

- **Statuses:** four docs became as-built-noted instead of current (table F). The README took the same treatment as glitch-effects/README in 29-06. It carries no `last_verified` / `juce_version` lines, because an unstamped as-built-noted doc does not need them, and G2 allows its `never-verified` warn.
- **README fields:** `type: guide`, `domain: dsp`, `stages: [0, 2]`, `agents: [dsp, research]`, `plugins: [O-GrainScatter, O-Polystutter, O-Tapestop]`. `created` 2026-01-15 is the first commit (`1405ae81`).
- **plugins fields:** path-a `[O-GrainScatter]`, path-b `[O-Polystutter]`, path-c `[O-Tapestop]` (from the shipped plugins' own citations of these docs in `.planning/BRIEF.md`, `creative-brief.md` and source comments). The findings doc has none, because it is general research.
- **Coefficient fixes:** they follow the hub Right form's comment wording ("audio thread: a stack array, assigned in place"). No doc says "RT-safe" or "no allocation". The allocation counts live in this SUMMARY only (D-02).

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] D-05 / audit premise wrong: coefficient calls were on the audio thread**
- **Found during:** Task 2
- **Issue:** The plan and the audit expected suppressions ("coefficients are built in prepare()"). Every call ran per block.
- **Fix:** All seven calls were corrected per rt-coeffs-make-rt Right under Corrected callouts. No suppression was written.
- **Files modified:** path-b, path-c
- **Verification:** harness allocation counts (table B); gate G2 / G6
- **Committed in:** 22bfb471, 85f4ee15

**2. [Rule 1 - Bug] Additional claim-check defects (table G)**
- **Found during:** Tasks 1 and 2
- **Issue:** empty-Optional dereference, a short-block heap overflow, a false "flat sum" crossover comment, and reallocating copies
- **Fix:** minimal in-place edits, each measured against the original
- **Files modified:** findings, path-b, path-c
- **Committed in:** 6a27374a, 22bfb471, 85f4ee15

**3. [Plan-permitted status change] Four docs as-built-noted instead of current**
- **Found during:** Tasks 2 and 3 (P5 item 4, plugin statements)
- **Issue:** The three path docs are build plans for plugins that shipped, and the README recommends extending a deleted plugin.
- **Fix:** status, stale_reason, banner and As Built per P8 / P9. These docs are not stamped (D-14).
- **Committed in:** 22bfb471, 85f4ee15, 991daf11, 23bc8fa3

---

**Total deviations:** 2 auto-fix classes (Rule 1) and 1 plan-permitted status change. **Impact:** every edit stayed inside the plan's seven manifest files. The status change goes against the manifest the user reviewed, so it is flagged for confirmation (coverage D4).

## Issues Encountered

- The `malloc_logger` hook counts nothing under ASan, because ASan replaces malloc. The first BandSplitter count read 0 / 0 for both versions until the test was rebuilt without ASan. The h07 `link.sh` now builds UBSan only, and ASan runs are separate.
- A harness buffer built with the `AudioBuffer(2, 512)` constructor reallocates once when `setSize(..., avoidReallocating)` grows it back to 512. The constructor and `setSize` round the channel list differently. The doc's code sizes its buffers with `setSize` in prepare, so the test was changed to do the same, and it reads 0.
- The PostToolUse hook rewrote `.claude/resource-index.json` and `.claude/frontmatter-issues.txt`. Both were left unstaged for 29-24 (D-41).

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

Cluster 1f is complete, and 29-24 can merge the class table and the empty link-request file. The four status changes against the manifest (table F) need user confirmation at the phase verify step. One drift is outside the corpus: O-Tapestop's source comments cite path-c by line numbers (table H).

---
*Phase: 29-correction-pass-by-cluster*
*Completed: 2026-11-19*

## Self-Check: PASSED

All 7 key files exist. Commits 6a27374a, 22bfb471, 85f4ee15, 991daf11, 23bc8fa3 and 213d6473 are ancestors of HEAD. `29-gate.py --plan 29-07` printed `SUMMARY plan=29-07 docs=5 fails=0` (exit 0). `head -1 research/stutter-effects/README.md` is `---`.
