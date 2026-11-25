---
phase: 29-correction-pass-by-cluster
plan: 08
subsystem: research-corpus
tags: [research, physical-modelling, o-contrabass, o-wind, oversampling, iir-filter, synthesiser, as-built, juce-8.0.15]

requires:
  - phase: 29-01
    provides: "29-MANIFEST.md ownership, 29-FACT-HITS.tsv, 29-gate.py, narrowed WR-05/WR-06 caveats"
  - phase: 28-hub-docs
    provides: "rt-oversampler-no-chunk, rt-setlatency-outside-processor, rt-iir-default-ctor, rt-coeffs-make-rt, rt-stock-synthesiser"
provides:
  - "O-Contrabass-bass-waveguide-stability: §4.2 unchunked oversampler replaced by a pointer to the shipped 1.12.3 chunked render (renderChunk), WR-01 false warn suppressed, checklist latency line rounded, D-09 Lagrange3rd verdict, as-built-noted with a 7-row As Built"
  - "O-Contrabass-body-acoustics: §7 skeleton seeds every IIR filter second-order before prepare() and assigns ArrayCoefficients in place (compiled and run against 8.0.15), H1 added, as-built-noted with an 8-row As Built"
  - "flute-waveguide-juce8-implementation: WtSynthesiser.h pointer for voice allocation, oversampler chunk rule, IIR seeding rule, as-built-noted with an 8-row As Built for O-Wind 1.22.2"
  - "29-08-FACT-CLASS.tsv (4 rows) and link-requests-2a.md (none)"
affects: [29-24, phase-33]

actuals:
  tokens: 7200
  tasks: 3
  commits: 4
plan_head_before: cd91d8b4803fa95477105d56d9137b5cc6063dac
plan_head_after: 22a500ba40fbf4e0ea991156f365a110b31cf435

tech-stack:
  added: []
  patterns:
    - "A per-voice oversampler is chunked around the synthesiser's render call, so the pointer cites the processor's chunk loop, not the voice"
    - "A doc skeleton's IIR fix is proven by reading the filter's private state order after prepare() (original 1, corrected 2), not only by compiling"

key-files:
  created:
    - .planning/phases/29-correction-pass-by-cluster/29-08-FACT-CLASS.tsv
    - .planning/phases/29-correction-pass-by-cluster/link-requests-2a.md
  modified:
    - research/O-Contrabass-bass-waveguide-stability.md
    - research/O-Contrabass-body-acoustics.md
    - research/flute-waveguide-juce8-implementation.md

key-decisions:
  - "D-09 'Lagrange3rd only': confirmed, no doc edit. O-Contrabass ships two Lagrange3rd rails exactly as the doc recommends; the Thiran / Lagrange mix the audit saw is O-Bowed (Thiran) vs O-Contrabass, recorded in As Built"
  - "body-acoustics uses a rung-1 in-place fix, not a pointer: the shipped BodyResonator prepares its modes before seeding them, so it carries the same first-order trap and is not the better reference"
  - "body-acoustics dryHP is constructed with an identity biquad (second-order from construction) so the declaration is never first-order; the modes array is seeded in prepare() before prepare(), the hub's Right form"
  - "All three docs stay unstamped (as-built-noted, bodies not claim-checked): the three frontmatter juce_version rows are historical; the body-acoustics '8.0.4 idioms' line is a current claim, rewritten with an as-of stamp"

patterns-established:
  - "Stock-synthesiser pointer prose avoids the literal class token, so it needs no suppression; the grep token for O-Wind's stock use is `Synthesiser synthesiser` (no semicolon)"

requirements-completed: [FIX-01, FIX-02, STAT-01, STAT-03]

coverage:
  - id: D1
    description: "Three needs-fix docs corrected: chunked-oversampler pointer, seeded IIR skeleton with in-place coefficients, WtSynthesiser.h pointer"
    requirement: FIX-01
    verification:
      - kind: other
        ref: "python3 .planning/phases/29-correction-pass-by-cluster/29-gate.py --plan 29-08"
        status: pass
      - kind: other
        ref: "scratch harness h08: t1 (renderChunk excerpt, 1024 block at 256), t2 (body skeleton, orders 2 after prepare, 50 automated blocks), n_t2_orig/n_t2_fence (state order 1 vs 2), t3 (WtSynthesiser.h, 8 notes on 4 voices)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Every 29-FACT-HITS.tsv row for the three docs has one class row"
    requirement: FIX-02
    verification:
      - kind: other
        ref: "29-gate.py --plan 29-08 (G10)"
        status: pass
    human_judgment: false
  - id: D3
    description: "Three docs bannered as-built-noted with stale_reason and As Built tables naming O-Contrabass 1.12.3 and O-Wind 1.22.2"
    requirement: STAT-01
    verification:
      - kind: other
        ref: "29-gate.py --plan 29-08 (G3, G4)"
        status: pass
    human_judgment: false
  - id: D4
    description: "All three docs validate"
    requirement: STAT-03
    verification:
      - kind: other
        ref: "29-gate.py --plan 29-08 (G1, G2, G6-G9)"
        status: pass
    human_judgment: false
  - id: D5
    description: "Banner reasons and As Built wording"
    verification: []
    human_judgment: true
    rationale: "Whether each banner states the change clearly and each As Built row is fair to the shipped plugin is a reader judgment"

duration: 8min
completed: 2026-11-18
status: complete
---

# Phase 29 Plan 08: Cluster 2a (O-Contrabass and flute waveguide docs) Summary

**The O-Contrabass stability doc's oversampler example no longer passes a whole host block to `processSamplesUp()`; §4.2 now points at the shipped 1.12.3 chunked render (`renderChunk`). The body-acoustics skeleton seeds its eight mode filters and dry high-pass with second-order coefficients before `prepare()` and assigns `ArrayCoefficients` in place; it compiles and runs against JUCE 8.0.15. The flute guide sends voice allocation to `WtSynthesiser.h` instead of the stock synthesiser. All three docs are as-built-noted, with As Built tables for O-Contrabass 1.12.3 and O-Wind 1.22.2.**

## Performance

- **Duration:** 8 min
- **Started:** 2026-11-19T00:31:13Z
- **Completed:** 2026-11-19T00:39Z
- **Tasks:** 3
- **Files modified:** 5 (3 docs, 2 new phase files)

## Accomplishments

- `O-Contrabass-bass-waveguide-stability`: §4.2 Corrected callout plus a pointer and a 4-line excerpt of the shipped chunk loop. The heading and reference-list prose carry the chunk rule. The WR-01 false warn is suppressed with its reason, and the checklist line now reads as a rounded, processor-side report. Frontmatter is filled (`summary`, `stages`, `agents`, `plugins`); the doc is `as-built-noted` with a banner and a 7-row As Built.
- `O-Contrabass-body-acoustics`: §7 skeleton corrected in place under two callouts (rt-iir-default-ctor, rt-coeffs-make-rt), and the IIR prose in §5 and §7 carries the seeding rule. The "8.0.4 idioms" line became an 8.0.15 as-of statement. The doc had no H1, so one was added; it is `as-built-noted` with a banner and an 8-row As Built.
- `flute-waveguide-juce8-implementation`: §2.4 points at `WtSynthesiser.h` and the hub; §1.4 and §1.5 carry the IIR and chunk rules. It is `as-built-noted` with a banner and an 8-row As Built for O-Wind.
- Plan gate: `SUMMARY plan=29-08 docs=3 fails=0`, no NOTE lines.

## Task Commits

1. **Task 1: O-Contrabass-bass-waveguide-stability end to end** - `fef5e93a` (docs). Tracer gate: auto mode off, `human_verify_mode` end-of-phase, verify automated-only, so it was re-run (gate exit 0, `renderChunk` count 4) and the plan continued.
2. **Task 2: O-Contrabass-body-acoustics** - `50a12573` (docs)
3. **Task 3: flute-waveguide-juce8-implementation** - `62f753ba`; **plan close (class TSV, link requests)** - `22a500ba` (docs)

## Table A: Audit-row re-verification

Located by token at plan start (`cd91d8b4`). Line numbers are leads only.

| Doc | Audit row | Token / hits | Verdict |
|---|---|---|---|
| stability | oversampler :422-433 no chunk loop (fixed in plugin 1.12.3) | `processSamplesUp(hostBlock)`: 1 hit (453) | confirmed; replaced by the pointer. `plugins/O-Contrabass/CHANGELOG.md` `## [1.12.3]` records the fix and its oversize-block gate |
| stability | :402 "Lagrange3rd only, plugins mix Thiran/Lagrange" | `Lagrange3rd`: 8 hits (§3.3, §3.5, §5, §6) | confirmed, no edit. `git grep -n -E 'Lagrange\|Thiran' -- plugins/O-Contrabass/Source plugins/O-Bowed/Source plugins/O-Bass/Source`: O-Contrabass `WaveguideString.h` declares `bridgeDelay` and `neckDelay` as `DelayLine<float, ...Lagrange3rd>` (8192); O-Bowed uses `Thiran` for its rails and its sympathetic strings; O-Bass has no delay line. The doc's sentence recommends Lagrange3rd for O-Contrabass, which is what shipped, so it is not a wrong current claim; the suite-wide mix is recorded in As Built |
| stability | (lint lead) WR-01 false warn :477 | `setLatencySamples(static_cast<int>(std::ceil(`: 1 hit (477) | confirmed false warn; suppressed |
| stability | (lint lead) checklist :605 | `setLatencySamples(oversampler.getLatencyInSamples())`: 1 hit | confirmed; implicit float-to-int conversion, rewritten to the rounded processor-side form |
| body | "JUCE 8.0.4 idioms" :357 | 1 hit (357) | confirmed; current claim, rewritten with an 8.0.15 as-of stamp |
| body | `std::array<IIR::Filter>` :447-449 | `std::array<juce::dsp::IIR::Filter<float>, kNumModes> modes;`: 1 hit (448); `juce::dsp::IIR::Filter<float> dryHP;`: 1 hit (450) | confirmed; both seeded second-order before `prepare()` |
| flute | stock Synthesiser :209 | `` managed by `juce::Synthesiser` ``: 1 hit (210) | confirmed; replaced by the `WtSynthesiser.h` pointer. O-Wind 1.22.2 uses the stock class (`plugins/O-Wind/Source/PluginProcessor.h`, grep `Synthesiser synthesiser`) |
| flute | `IIR::Filter` :69 | heading `` -- `juce::dsp::IIR::Filter` ``: 1 hit (70) | confirmed prose; seeding rule added |
| flute | oversampler :96-102 no chunking | heading (97) and §1.5 prose (103): 2 hits | confirmed prose; chunk rule plus the `renderChunk` pointer |

## Table B: Snippet compile record (D-03)

Scratch harness `h08/` in the session scratchpad: `cfg_min.h` (core, audio_basics, audio_formats, dsp), `clang++ -std=c++17 -DNDEBUG=1 -O1 -x objective-c++ -I ~/JUCE/modules`, linked against the unity objects for `juce_core`, `juce_audio_basics`, `juce_audio_formats` and `juce_dsp`. Fences were extracted from the doc text by locating token, so what compiled is byte-identical to the doc. Nothing from the harness is committed.

| Doc | Locating token | Fix type | Record |
|---|---|---|---|
| stability | `renderChunk(buffer, midiMessages` (§4.2) | pointer | compiled (8.0.15, 2026-11-18): the 4-line excerpt inside a stub processor with an `MPESynthesiser` and a `renderChunk` that mirrors the shipped one; run with a 1024-sample block prepared at 256 |
| stability | `setLatencySamples(static_cast<int>(std::ceil(` (§4.2 Latency) | none (suppressed) | illustrative (not compiled): pseudocode, not C++ (`prepareToPlay(sampleRate, blockSize):`); unchanged |
| body | `class ContrabassBody` (§7, whole fence) | in place | compiled (8.0.15, 2026-11-18); run: all 8 modes and `dryHP` hold order 2 after `prepare()`, 50 blocks with Size and Damping automated, output finite. Negative control: the original fence leaves the filters' state at order 1 after `prepare()` (coefficients order 2), so the first processed sample re-sizes it; corrected fence state order 2 |
| flute | `WtSynthesiser.h` (§2.4 pointer target) | pointer | compiled (8.0.15, 2026-11-18): the shipped header with 4 stub voices and 8 note-ons in one block (steals) |

The body skeleton fence is followed by no illustrative sentence because it was compiled. The other fences in the three docs are plain-text signal-flow or formula blocks with no JUCE API calls and were not changed.

## Table C: Finding dispositions (D-05, D-07)

| Doc | Line (start) | Rule | Severity | Disposition |
|---|---|---|---|---|
| stability | 26 | banner-mismatch | error | fixed: status `as-built-noted` with banner |
| stability | 424 | oversampler-no-chunk (heading) | warn | fixed: heading reads "chunked", rule sentence plus hub link |
| stability | 453 | oversampler-no-chunk | warn | pointer: fence replaced by the shipped chunk loop under a Corrected callout |
| stability | 477 | setlatency-outside-processor | warn | suppressed: pseudocode for the processor's own `prepareToPlay()`; the enclosing-class check cannot see a class (27 WR-01 false warn); `std::ceil` rounds |
| stability | 605 | setlatency-outside-processor | warn | fixed: checklist line rewritten to the rounded processor-side form |
| stability | 657 | oversampler-no-chunk (reference list) | warn | fixed: chunk rule plus hub link |
| stability | 1, 5 | never-verified, juce-version-stale | warn | left: true signals on an unstamped as-built-noted doc (D-14); G2 allows them |
| body | 1 | banner-mismatch | error | fixed: H1 added, status `as-built-noted` with banner |
| body | 289 | iir-default-ctor (prose) | warn | fixed: seeding rule plus hub link |
| body | 359 | iir-default-ctor (prose) | warn | fixed: seeding rule plus hub link, Corrected callout |
| body | 390 | coeffs-make-rt | warn | fixed in place: `ArrayCoefficients::makeHighPass` assigned before `dryHP.prepare()` |
| body | 441 | coeffs-make-rt | warn | fixed in place: `ArrayCoefficients::makeBandPass` assigned in place |
| body | 448 | iir-default-ctor | warn | fixed in place: modes seeded before `prepare()`, comment on the declaration |
| body | 450 | iir-default-ctor | warn | fixed in place: `dryHP` constructed with an identity biquad |
| body | 1, 4 | never-verified, juce-version-stale | warn | left (D-14) |
| flute | 20 | banner-mismatch | error | fixed: status `as-built-noted` with banner |
| flute | 70 | iir-default-ctor (heading) | warn | fixed: seeding rule plus hub link |
| flute | 97, 103 | oversampler-no-chunk (heading, prose) | warn | fixed: chunk rule, hub link, `renderChunk` pointer |
| flute | 210 | stock-synthesiser | warn | pointer: `WtSynthesiser.h` plus hub link |
| flute | 1, 4 | never-verified, juce-version-stale | warn | left (D-14) |

Info, reviewed (final tree):
- stability :431 heading, :445 `renderChunk` prose, :642 reference line: oversampler mentions with the chunk rule nearby.
- body :289, :359, :455: IIR mentions with the seeding rule nearby (:455 is the `modes` declaration with its comment).
- flute :76 IIR heading; :103, :109 oversampler heading and prose.

Lint at close: 0 error, 0 warn besides the 6 allowed staleness warns; 1 suppression, 0 `suppression-unused`.

## Table D: Fact classification (D-33)

| Path | Line (8f348be1) | Col | Type | Match | Class | Action |
|---|---|---|---|---|---|---|
| `research/O-Contrabass-bass-waveguide-stability.md` | 4 | 15 | juce-version-frontmatter | `8.0.4` | historical | kept: the doc is as-built-noted and its body was not claim-checked, so it is not stamped and juce_version records the version it was written against (D-14) |
| `research/O-Contrabass-body-acoustics.md` | 4 | 15 | juce-version-frontmatter | `8.0.4` | historical | kept: the doc is as-built-noted and its body was not claim-checked, so it is not stamped and juce_version records the version it was written against (D-14) |
| `research/O-Contrabass-body-acoustics.md` | 357 | 32 | juce-version | `8.0.4` | current claim | §7 intro rewritten: the corrected skeleton was compiled against JUCE 8.0.15, stated with an as-of stamp (`cd91d8b4`, 2026-11-18) |
| `research/flute-waveguide-juce8-implementation.md` | 4 | 16 | juce-version-frontmatter | `8.0.4` | historical | kept: the doc is as-built-noted and its body was not claim-checked, so it is not stamped and juce_version records the version it was written against (D-14) |

Counts: current claim 1, historical 3; total 4

## Table E: D-08 scan (gate SCAN lines)

```
SCAN latency-override grep=0 lint=0 suppressed=0 unexplained=-
SCAN setlatency-outside-processor grep=4 lint=0 suppressed=1 unexplained=research/O-Contrabass-bass-waveguide-stability.md:457,research/O-Contrabass-bass-waveguide-stability.md:590,research/flute-waveguide-juce8-implementation.md:109
SCAN latency-int-cast grep=3 lint=0 suppressed=0 unexplained=research/O-Contrabass-bass-waveguide-stability.md:457,research/O-Contrabass-bass-waveguide-stability.md:462,research/flute-waveguide-juce8-implementation.md:109
SCAN drywet-default-ctor grep=0 lint=0 suppressed=0 unexplained=-
SCAN iir-default-ctor grep=5 lint=4 suppressed=0 unexplained=research/O-Contrabass-body-acoustics.md:467
SCAN coeffs-make-rt grep=9 lint=0 suppressed=0 unexplained=research/O-Contrabass-body-acoustics.md:222,research/O-Contrabass-body-acoustics.md:373,research/O-Contrabass-body-acoustics.md:404,research/O-Contrabass-body-acoustics.md:456,research/O-Contrabass-body-acoustics.md:596,research/flute-waveguide-juce8-implementation.md:81,research/flute-waveguide-juce8-implementation.md:86,research/flute-waveguide-juce8-implementation.md:93,research/flute-waveguide-juce8-implementation.md:94
SCAN stock-synthesiser grep=5 lint=0 suppressed=0 unexplained=research/flute-waveguide-juce8-implementation.md:21,research/flute-waveguide-juce8-implementation.md:26,research/flute-waveguide-juce8-implementation.md:216,research/flute-waveguide-juce8-implementation.md:281,research/flute-waveguide-juce8-implementation.md:440
SCAN oversampler-no-chunk grep=17 lint=5 suppressed=0 unexplained=research/O-Contrabass-bass-waveguide-stability.md:53,research/O-Contrabass-bass-waveguide-stability.md:415,research/O-Contrabass-bass-waveguide-stability.md:437,research/O-Contrabass-bass-waveguide-stability.md:559,research/O-Contrabass-bass-waveguide-stability.md:602,research/O-Contrabass-bass-waveguide-stability.md:672,research/O-Contrabass-bass-waveguide-stability.md:673,research/flute-waveguide-juce8-implementation.md:279,research/flute-waveguide-juce8-implementation.md:313,research/flute-waveguide-juce8-implementation.md:342,research/flute-waveguide-juce8-implementation.md:364,research/flute-waveguide-juce8-implementation.md:444
```

None of the unexplained hits is a missed finding:

- stability :457: §4.2 Latency prose, `` `oversampler.getLatencyInSamples()` `` and `` `setLatencySamples()` `` (empty parens, no cast). :462: the suppressed pseudocode line; its cast wraps `std::ceil`, not the getter. :590: the rewritten checklist line, `setLatencySamples()` with empty parens.
- flute :109: §1.5 prose, getter and setter named with empty parens.
- body :467: `dryHP` declared with an identity-biquad constructor argument (second-order from construction).
- body :222: §3 legacy `juce::IIRCoefficients::makeBandPass`, which returns a value struct and does not allocate (the rule excludes it by design). :373: the Corrected callout (never matched). :404, :456: `ArrayCoefficients` makers. :596: the As Built row naming `ArrayCoefficients::makeBandPass()`.
- flute :81, :86, :93, :94: §1.4 bullets naming `ArrayCoefficients` makers.
- flute :21, :26: `stale_reason` and banner naming `WtSynthesiser.h`. :216: the pointer prose. :281: comparison row "SynthesiserVoice subclass". :440: the As Built row naming `SynthesiserVoice`.
- oversampler: TOC entry, `## 4.` heading, the callout, the §6 signal-flow text block, the CPU table row, the two As Built rows; flute comparison row, staging bullet, CPU row, the SIMD bullet (`` `Oversampling` `` without `dsp::`), the As Built row. All plain mentions with no `processSamplesUp` call.

## Table F: Status vs manifest

| Doc | Proposed | Actual | Note |
|---|---|---|---|
| O-Contrabass-bass-waveguide-stability | as-built-noted | as-built-noted | matches |
| O-Contrabass-body-acoustics | as-built-noted | as-built-noted | matches |
| flute-waveguide-juce8-implementation | as-built-noted | as-built-noted | matches |

The gate printed no `NOTE status-changed` line. The manifest's `fact` edit type for the stability doc resolved to a historical frontmatter row only; `code` for the flute doc resolved to prose rules and a pointer, since its flagged items were prose.

## Table G: Audit misses (D-12)

| Doc | Finding | Action |
|---|---|---|
| body-acoustics | No H1, so the lint could not place a banner (error `banner-mismatch`, "the doc has no H1") | H1 inserted from the frontmatter title |
| stability §6 checklist | `setLatencySamples(oversampler.getLatencyInSamples())` implies an implicit float-to-int truncation of a fractional latency | rewritten to the rounded, processor-side form |
| body-acoustics §10 | Two cross-references cite absolute paths under a user home directory (`/Users/.../research/...`), not repo-relative paths | not changed: outside D-25's allowed body edits for a non-current doc; listed for Phase 33 |

## Table H: Memory-vs-source disagreements and open plugin defects

| Item | Source of truth | Note |
|---|---|---|
| O-Contrabass `BodyResonator` modes are first-order at `prepare()` | `plugins/O-Contrabass/Source/DSP/BodyResonator.cpp` (`prepare` calls `modes[i].prepare (spec)` and `reset()`, then `recomputeCoefficients()`) | open defect for `/improve`: the first processed sample after each prepare re-sizes each mode's state on the audio thread (`IIR::Filter::check` calls `reset`, which mallocs on an order change, `juce_IIRFilter_Impl.h`). The hub lists O-Contrabass as "not yet classified" for rt-iir-default-ctor |
| O-Wind `BoreWaveguide` end-reflection high-shelf | `plugins/O-Wind/Source/DSP/BoreWaveguide.h` (`prepare` calls `endReflectionFilter.prepare (spec)`, then `updateEndReflectionFilter (3000.0f)`) | open defect for `/improve`, same mechanism (high-shelf is second-order). The first-order loss and radiation filters are unaffected |
| O-Wind stock synthesiser | `plugins/O-Wind/Source/PluginProcessor.h` (grep `Synthesiser synthesiser`) | open, already in the rt-stock-synthesiser matrix |
| O-Wind unchunked oversampler | `plugins/O-Wind/Source/PluginProcessor.cpp` (grep `renderNextBlock (buffer, midiMessages, 0, buffer.getNumSamples())`) | open, already in the rt-oversampler-no-chunk matrix |
| O-Bowed source path case split | `git grep` lists both `plugins/O-Bowed/Source/DSP/WaveguideString.h` and `plugins/O-Bowed/Source/dsp/WaveguideString.cpp` | observation only: two directory spellings in the index (see memory `pattern_case_only_rename_pathspec_commit_keeps_old_case`); not a Phase 29 item |

No memory slug disagreed with source in this cluster.

## Table I: Link requests

0. `link-requests-2a.md` reads "No link requests."

## Table J: Traps written or not written

| Doc | Trap | Written | Where | Evidence |
|---|---|---|---|---|
| stability | rt-oversampler-no-chunk | yes (Corrected callout, pointer, prose) | §4.2, §7 reference list | hub link; `renderChunk` |
| body-acoustics | rt-iir-default-ctor | yes (Corrected callout, prose) | §5 Phase coherence check, §7 | hub link |
| body-acoustics | rt-coeffs-make-rt | yes (Corrected callout) | §7 | hub link |
| flute | rt-iir-default-ctor | yes (prose) | §1.4 | hub link |
| flute | rt-oversampler-no-chunk | yes (prose, pointer) | §1.5 | hub link; `renderChunk` |
| flute | rt-stock-synthesiser | yes (pointer) | §2.4 | hub link; `WtSynthesiser.h` (grep `kMaxStealVoices`) |

## Files Created/Modified

- `research/O-Contrabass-bass-waveguide-stability.md` - chunked-oversampler pointer, WR-01 suppression, checklist fix, frontmatter, banner, As Built
- `research/O-Contrabass-body-acoustics.md` - seeded IIR skeleton with in-place coefficients, 8.0.15 as-of, H1, frontmatter, banner, As Built
- `research/flute-waveguide-juce8-implementation.md` - WtSynthesiser.h pointer, chunk and seeding rules, frontmatter, banner, As Built
- `.planning/phases/29-correction-pass-by-cluster/29-08-FACT-CLASS.tsv` - D-33 rows
- `.planning/phases/29-correction-pass-by-cluster/link-requests-2a.md` - none

## Decisions Made

- The Lagrange3rd sentence is left as written: it describes what O-Contrabass shipped. The suite mix goes in As Built rather than into the body (D-25).
- Body-acoustics takes rung 1 (in-place), because the shipped resonator has the same order trap.
- No doc is stamped. Each is as-built-noted with an unchecked body, so its frontmatter `juce_version` 8.0.4 stays (D-14).

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] body-acoustics had no H1**
- **Found during:** Task 2
- **Issue:** The banner must be the first line under the H1, and the doc had none, so `banner-mismatch` could not clear
- **Fix:** H1 inserted from the frontmatter title (one added line)
- **Files modified:** research/O-Contrabass-body-acoustics.md
- **Committed in:** 50a12573

**2. [Rule 1 - Bug] stability checklist implied a truncating latency report**
- **Found during:** Task 1
- **Fix:** checklist line rewritten to round up with `std::ceil` and report from the processor
- **Committed in:** fef5e93a

---

**Total deviations:** 2 auto-fixed (1 blocking, 1 bug). **Impact:** both needed to clear the plan's own findings; no edit outside the plan's five files.

## Issues Encountered

- The first harness link failed on debug/release and `juce_graphics` symbols, because `cfg.h` pulls in `juce_audio_processors`. Rebuilding with `cfg_min.h` and `-DNDEBUG=1` fixed it (harness only).
- The PostToolUse hook rewrote `.claude/resource-index.json` and `.claude/frontmatter-issues.txt` on doc edits. Both were left unstaged for plan 29-24 (D-41).

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

Cluster 2a is complete, and 29-24 can merge this class table and link-request file. Two open plugin defects go to `/improve`: O-Contrabass BodyResonator and the O-Wind end-reflection filter (table H). The body-acoustics absolute paths are a Phase 33 item.

---
*Phase: 29-correction-pass-by-cluster*
*Completed: 2026-11-18*

## Self-Check: PASSED

All 5 key files exist. Commits fef5e93a, 50a12573, 62f753ba and 22a500ba are ancestors of HEAD. `29-gate.py --plan 29-08` printed `SUMMARY plan=29-08 docs=3 fails=0` (exit 0).
