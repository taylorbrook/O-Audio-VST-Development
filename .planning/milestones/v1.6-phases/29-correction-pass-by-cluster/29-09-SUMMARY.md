---
phase: 29-correction-pass-by-cluster
plan: 09
subsystem: research-corpus
tags: [research, synthesis, o-bass, o-simplefm, o-marimba, oversampling, latency, iir-filter, synthesiser, as-built, juce-8.0.15]

requires:
  - phase: 29-01
    provides: "29-MANIFEST.md ownership, 29-FACT-HITS.tsv, 29-gate.py, narrowed WR-05/WR-06 caveats"
  - phase: 28-hub-docs
    provides: "rt-oversampler-no-chunk, rt-latency-override, rt-iir-default-ctor, rt-stock-synthesiser"
provides:
  - "bass-synthesis: §12.2 oversampler prepared for two channels at 2x and chunked to the prepared block (compiled, 1024 block = 4 x 256), LadderFilter per-sample calls replaced by one-sample blocks, TB303Bass prepare(), O-Bass as-of line; current and stamped"
  - "fm-phase-modulation-synthesis-o-simplefm: TL;DR item 8 points at WtSynthesiser.h, oversampler chunk rule with O-simpleFM's shipped loop, as-built-noted with a 12-row As Built for O-simpleFM 1.6.1"
  - "mallet-percussion-physical-modeling: IIR seeding rule with rt-iir-default-ctor link, processor fence compiles (ResonatorTube tuning, MalletStrike::isActive), O-Marimba as-of line; current and stamped"
  - "physical-modeling-commercial-analog-modeling-ml-approaches: latency reported with setLatencySamples() in prepareToPlay(), oversampler prepared and chunked, measured JUCE oversampling latencies; current and stamped"
  - "29-09-FACT-CLASS.tsv (4 rows) and link-requests-2b.md (none)"
affects: [29-24, phase-33]

actuals:
  tokens: 3800
  tasks: 3
  commits: 5
plan_head_before: 658932f8ab417c2aee6ca8e15a950490e8259ecb
plan_head_after: f0839abb

tech-stack:
  added: []
  patterns:
    - "juce::dsp::LadderFilter has no public per-sample call in 8.0.15 (processSample is protected); a doc that filters per sample runs a one-sample AudioBlock through process(), which also advances the filter's smoothers"
    - "A fence that is a fragment of a processor (prepareToPlay with override, no class) is compiled verbatim inside a stub base that declares the two virtuals and setLatencySamples, then driven with a 1024 block prepared at 256 and compared with four 256 blocks"

key-files:
  created:
    - .planning/phases/29-correction-pass-by-cluster/29-09-FACT-CLASS.tsv
    - .planning/phases/29-correction-pass-by-cluster/link-requests-2b.md
  modified:
    - research/bass-synthesis.md
    - research/fm-phase-modulation-synthesis-o-simplefm.md
    - research/mallet-percussion-physical-modeling.md
    - research/physical-modeling-commercial-analog-modeling-ml-approaches.md

key-decisions:
  - "bass-synthesis §12.2 takes the hub's (2, 1) oversampler: the original {1, 2} was one channel at 4x, but the fence processes the stereo host buffer and its comment says 2x"
  - "The commercial-doc latency fence is wrapped in a class deriving from juce::AudioProcessor instead of suppressing the setlatency-outside-processor false warn the bare fence raised (the nearest class was the 10.3 helper)"
  - "The FM plan doc stays unstamped (as-built-noted, body not claim-checked), so its frontmatter juce_version 8.0.9 row is historical; the other three docs are stamped and their rows are current claims"
  - "The commercial doc's oversampling latency rows (FIR 10-50 ms, IIR 1-5 ms) were replaced by JUCE 8.0.15 measurements (FIR 0.7-1.5 ms, IIR under 0.12 ms at 44.1 kHz); the other survey rows were not re-verified (D-11)"

patterns-established:
  - "A doc footer 'Research document for <Plugin>' gets one as-of line saying what the plugin actually ships, so a reader does not take the doc as its design"

requirements-completed: [FIX-01, FIX-02, STAT-01, STAT-03]

coverage:
  - id: D1
    description: "Four needs-fix docs corrected: chunked oversamplers (bass, commercial), setLatencySamples in prepareToPlay (commercial), WtSynthesiser.h pointer (FM), IIR seeding rule (mallet)"
    requirement: FIX-01
    verification:
      - kind: other
        ref: "python3 .planning/phases/29-correction-pass-by-cluster/29-gate.py --plan 29-09"
        status: pass
      - kind: other
        ref: "scratch harness h09: t1 (bass §12.2, 1024 vs 4x256, max diff 0, latency 3), t3 (TB303Bass), t4 (BassSynthProcessor body), t5 (WtSynthesiser.h, 16 voices, 20 notes), t6 (MalletPercussionProcessor body), t7 (commercial 10.3 and 10.4: max diff 0, reported latency 82)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Every 29-FACT-HITS.tsv row for the four docs has one class row"
    requirement: FIX-02
    verification:
      - kind: other
        ref: "29-gate.py --plan 29-09 (G10)"
        status: pass
    human_judgment: false
  - id: D3
    description: "FM plan doc bannered as-built-noted with stale_reason and an As Built table for O-simpleFM 1.6.1"
    requirement: STAT-01
    verification:
      - kind: other
        ref: "29-gate.py --plan 29-09 (G3, G4)"
        status: pass
    human_judgment: false
  - id: D4
    description: "All four docs validate; three are current and stamped at the 8.0.15 pin"
    requirement: STAT-03
    verification:
      - kind: other
        ref: "29-gate.py --plan 29-09 (G1, G2, G5-G9)"
        status: pass
    human_judgment: false
  - id: D5
    description: "Banner reason, As Built wording and the as-of plugin lines"
    verification: []
    human_judgment: true
    rationale: "Whether the banner states the change clearly and each As Built row is fair to the shipped plugin is a reader judgment"

duration: 11min
completed: 2026-11-18
status: complete
---

# Phase 29 Plan 09: Cluster 2b (bass, FM, mallet and commercial-modelling docs) Summary

**The bass-synthesis and commercial-modelling oversampler examples now prepare the oversampler and process host blocks in chunks of the prepared size; both compile against JUCE 8.0.15, and a 1024-sample block matches four 256-sample blocks exactly. The commercial doc reports latency with `setLatencySamples()` in `prepareToPlay()`, rounded, instead of declaring its own `getLatencySamples()`. The FM plan doc points voice management at `WtSynthesiser.h` and is as-built-noted for O-simpleFM 1.6.1. The mallet guide states the IIR seeding rule. The claim-check also found five compile failures (LadderFilter per-sample calls, private envelope stage, mismatched ResonatorTube calls, missing `isActive()`); all five are fixed and the fences compile and run.**

## Performance

- **Duration:** 11 min
- **Started:** 2026-11-19T00:41:58Z
- **Completed:** 2026-11-19T00:53Z
- **Tasks:** 3
- **Files modified:** 6 (4 docs, 2 new phase files)

## Accomplishments

- `bass-synthesis`: §12.2 corrected under an rt-oversampler-no-chunk callout. It uses the hub's two-channel 2x oversampler, a `maxBlock` floored to 1, a `jmin` chunk loop and rounded latency. The §13 JUCE resources line carries the chunk rule. §9.2 TB303Bass and §11.1 BassSynthProcessor compile now (one-sample-block LadderFilter calls, `setCutoffFrequencyHz`, a `prepare()`, `FilterEnvelope::isIdle()`). The footer gains an O-Bass 1.8.4 as-of line. The doc is `current` and stamped.
- `fm-phase-modulation-synthesis-o-simplefm`: TL;DR item 8 now uses the `WtSynthesiser.h` pointer and states that O-simpleFM 1.6.1 still ships the stock class. The §2 and Sources oversampler lines carry the chunk rule plus O-simpleFM's shipped loop. The doc has `plugins: [O-simpleFM]`, is `as-built-noted` with a banner, and has a 12-row As Built (one row per TL;DR decision, plus the block-size, DSP-06 and CMake rows).
- `mallet-percussion-physical-modeling`: the Software References IIR line states the seeding rule with the hub link. The §11 processor fence compiles and runs (ResonatorTube tuned per note through `tubeLengthFor()`, `MalletStrike::isActive()`). The footer gains an O-Marimba 1.16.3 as-of line. The doc is `current` and stamped.
- `physical-modeling-commercial-analog-modeling-ml-approaches`: 10.3 `OversampledProcessor` gains `prepare()` and a chunk loop, and 10.4 reports latency from `prepareToPlay()` with `setLatencySamples()`, each under its own callout. The two oversampling latency rows are replaced by measured JUCE figures. The doc is `current` and stamped.
- Plan gate: `SUMMARY plan=29-09 docs=4 fails=0`, no NOTE lines.

## Task Commits

1. **Task 1: bass-synthesis end to end** - `6b5a4d5f` (docs). Tracer gate: auto mode off, `human_verify_mode` end-of-phase, verify automated-only, so the gate was re-run (exit 0, callout count 2, `status: current` 1) and the plan continued.
2. **Task 2: fm-phase-modulation-synthesis-o-simplefm** - `f58b9fc4`; **mallet-percussion-physical-modeling** - `6de5d964` (docs)
3. **Task 3: physical-modeling-commercial-analog-modeling-ml-approaches** - `461319ef`; **plan close (class TSV, link requests)** - `f0839abb` (docs)

## Table A: Audit-row re-verification

Located by token at plan start (`658932f8`). Line numbers are leads only.

| Doc | Audit row | Token / hits | Verdict |
|---|---|---|---|
| bass | oversampler :967 no chunking | `oversampler.processSamplesUp(block)`: 1 hit (978) | confirmed; corrected in place. The fence also built a one-channel 4x oversampler for a stereo buffer (table G) |
| bass | (lint lead) prose :1020 | `` `juce::dsp::Oversampling` for nonlinear filter processing ``: 1 hit | confirmed prose; chunk rule added |
| fm | stock `juce::Synthesiser` :47 | `` Architecture = `juce::Synthesiser` ``: 1 hit (48) | confirmed; replaced by the `WtSynthesiser.h` pointer. O-simpleFM 1.6.1 uses the stock class (`plugins/O-simpleFM/Source/PluginProcessor.h`, grep `Synthesiser synth`) |
| fm | stock `juce::Synthesiser` :188 | `` `FMVoice : juce::SynthesiserVoice` ``: 1 hit (189) | refuted for this line: it names the voice base class, which the pointer keeps; the lint does not flag it |
| fm | oversampler :147 no block chunking | `` `juce::dsp::Oversampling<float>` with `filterHalfBandPolyphaseIIR` ``: 1 hit (148); Sources line (238): 1 hit | confirmed prose (both); chunk rule added. O-simpleFM itself chunks (hub matrix: fixed) |
| mallet | `IIR::Filter` for modal resonators :942 | `` JUCE `juce::dsp::IIR::Filter` for modal resonators ``: 1 hit (943) | confirmed prose; seeding rule added |
| commercial | oversampler :1216-1221 | `oversampler.processSamplesUp(block)`: 1 hit (1227) | confirmed; corrected in place. The class was also never prepared (table G) |
| commercial | (lint lead) latency-override :1252 | `int getLatencySamples() {`: 1 hit | confirmed; replaced by `setLatencySamples()` in `prepareToPlay()` |

## Table B: Snippet compile record (D-03)

Scratch harness `h09/` in the session scratchpad, built once for this plan: `cfg_min.h` / `cfg.h`, `clang++ -std=c++17 -DNDEBUG=1 -O1 -x objective-c++ -I ~/JUCE/modules`, linked against unity objects for `juce_core`, `juce_audio_basics`, `juce_audio_formats` and `juce_dsp`. Fences were extracted from the doc text by locating token, so what compiled is byte-identical to the doc. Processor fences were also run as plain structs (base class and `override` stripped by script) or inside a stub base. Nothing from the harness is committed.

| Doc | Locating token | Fix type | Record |
|---|---|---|---|
| bass | `juce::dsp::Oversampling<float> oversampler{2, 1,` (§12.2) | in place | compiled (8.0.15, 2026-11-18); run with ASan: prepared at 256, one 1024 block equals four 256 blocks (max diff 0), latency 3 |
| bass | `class TB303Bass` (§9.2) | in place | compiled (8.0.15, 2026-11-18); run: 1 s at 55 Hz with accent, finite, peak 1.40 |
| bass | `class BassSynthProcessor` (§11.1) | in place | compiled (8.0.15, 2026-11-18): verbatim with `cfg.h` (syntax), and run as a struct: 40 blocks after a note-on, finite, peak 0.36 |
| bass | `class FilterEnvelope` (§2.3, `isIdle()` added) | in place | compiled (8.0.15, 2026-11-18) together with §11.1 |
| fm | `WtSynthesiser.h` (TL;DR item 8 pointer target) | pointer | compiled (8.0.15, 2026-11-18): the shipped header with 16 stub voices and 20 note-ons in one block (steals) |
| mallet | `class MalletStrike` (`isActive()` added) and `class MalletPercussionProcessor` (§11) | in place | compiled (8.0.15, 2026-11-18): verbatim with `cfg.h` (syntax), with a stub for the doc's undefined `LFO` helper; run as a struct: 2 s after a note-on, finite, peak 0.0039 |
| commercial | `class OversampledProcessor {` (10.3) | in place | compiled (8.0.15, 2026-11-18) with a stub `processNonLinear` (tanh); prepared at 256, one 1024 block equals four 256 blocks (max diff 0) |
| commercial | `class AnalogEmulationProcessor` (10.4) | in place | compiled (8.0.15, 2026-11-18) with the elided members declared and a stub base; reported latency 82 = round(4.433) + 7 + 7 + 64 |

Negative controls: the original §9.2, §11.1 and mallet §11 fences fail to compile (table G). Every corrected snippet compiled, so none carries an illustrative sentence. The other fences in the four docs either make no JUCE call (plain C++ DSP sketches, signal-flow and Python blocks) or were read and left unchanged: bass §6 `SubHarmonicGenerator` (depends on the doc's undefined `EnvelopeFollower`; its only JUCE use is `MathConstants`), §8.1 `PsychoacousticBass` (legacy `IIRFilter`, compiles), §10.1 `moogFilter` fragment (compiles inside a stub base), and mallet §5 `ResonatorTube` / §9 `WaveguideTube` (legacy `IIRFilter`, compile).

## Table C: Finding dispositions (D-05, D-07)

| Doc | Line (start) | Rule | Severity | Disposition |
|---|---|---|---|---|
| bass | 23 | banner-mismatch | error | fixed: status `current` (no banner needed) |
| bass | 978 | oversampler-no-chunk | warn | fixed in place under a Corrected callout |
| bass | 1020 | oversampler-no-chunk (prose) | warn | fixed: chunk rule plus hub link |
| bass | 1, 4 | never-verified, juce-version-stale | warn | fixed: stamped (2026-11-18, 8.0.15) |
| fm | 27 | banner-mismatch | error | fixed: status `as-built-noted` with banner |
| fm | 48 | stock-synthesiser | warn | pointer: `WtSynthesiser.h` plus hub link |
| fm | 148, 238 | oversampler-no-chunk (prose) | warn | fixed: chunk rule plus hub link (148 also cites O-simpleFM's loop) |
| fm | 5 | juce-version-stale | warn | left: true signal on an unstamped as-built-noted doc (D-14); G2 allows it |
| mallet | 23 | banner-mismatch | error | fixed: status `current` |
| mallet | 943 | iir-default-ctor (prose) | warn | fixed: seeding rule plus hub link |
| mallet | 1, 4 | never-verified, juce-version-stale | warn | fixed: stamped |
| commercial | 23 | banner-mismatch | error | fixed: status `current` |
| commercial | 1227 | oversampler-no-chunk | warn | fixed in place under a Corrected callout |
| commercial | 1252 | latency-override | error | fixed in place under a Corrected callout |
| commercial | 4, 5 | age-stale, juce-version-stale | warn | fixed: stamped |

The commercial 10.4 fence first raised a `setlatency-outside-processor` warn (the nearest class was the 10.3 helper). It was fixed by wrapping the fence in a class deriving from `juce::AudioProcessor`, not suppressed.

Info, reviewed (final tree):
- bass :994 `setLatencySamples` and :1006 `processSamplesUp` in the corrected fence; :1049 the JUCE resources line.
- fm :152, :242: oversampler prose with the chunk rule.
- mallet :950: the IIR line with the seeding rule.
- commercial :1244 corrected 10.3 call, :1267 the measured-latency note, :1293 `setLatencySamples` inside the processor class.

Lint at close: 0 error. The only warn is the allowed `juce-version-stale` on the FM doc. 0 suppressions.

## Table D: Fact classification (D-33)

| Path | Line (8f348be1) | Col | Type | Match | Class | Action |
|---|---|---|---|---|---|---|
| `research/bass-synthesis.md` | 4 | 16 | juce-version-frontmatter | `8.0.4` | current claim | stamped: the doc passed the claim-check, so verify-freshness.py set juce_version to the pin (8.0.15) with last_verified 2026-11-18 (D-14) |
| `research/fm-phase-modulation-synthesis-o-simplefm.md` | 5 | 16 | juce-version-frontmatter | `8.0.9` | historical | kept: the doc is as-built-noted and its body was not claim-checked, so it is not stamped and juce_version records the version it was written against (D-14) |
| `research/mallet-percussion-physical-modeling.md` | 4 | 16 | juce-version-frontmatter | `8.0.4` | current claim | stamped: the doc passed the claim-check, so verify-freshness.py set juce_version to the pin (8.0.15) with last_verified 2026-11-18 (D-14) |
| `research/physical-modeling-commercial-analog-modeling-ml-approaches.md` | 5 | 16 | juce-version-frontmatter | `8.0.4` | current claim | stamped: the doc passed the bounded claim-check (code, repo facts; survey content not re-verified, D-11), so verify-freshness.py set juce_version to the pin (8.0.15) with last_verified 2026-11-18 (D-14) |

Counts: current claim 3, historical 1; total 4

## Table E: D-08 scan (gate SCAN lines)

```
SCAN latency-override grep=2 lint=0 suppressed=0 unexplained=research/physical-modeling-commercial-analog-modeling-ml-approaches.md:1271,research/physical-modeling-commercial-analog-modeling-ml-approaches.md:1293
SCAN setlatency-outside-processor grep=3 lint=2 suppressed=0 unexplained=research/physical-modeling-commercial-analog-modeling-ml-approaches.md:1271
SCAN latency-int-cast grep=4 lint=0 suppressed=0 unexplained=research/bass-synthesis.md:995,research/physical-modeling-commercial-analog-modeling-ml-approaches.md:1229,research/physical-modeling-commercial-analog-modeling-ml-approaches.md:1235,research/physical-modeling-commercial-analog-modeling-ml-approaches.md:1281
SCAN drywet-default-ctor grep=0 lint=0 suppressed=0 unexplained=-
SCAN iir-default-ctor grep=1 lint=1 suppressed=0 unexplained=-
SCAN coeffs-make-rt grep=5 lint=0 suppressed=0 unexplained=research/bass-synthesis.md:640,research/bass-synthesis.md:643,research/mallet-percussion-physical-modeling.md:451,research/mallet-percussion-physical-modeling.md:455,research/mallet-percussion-physical-modeling.md:730
SCAN stock-synthesiser grep=11 lint=0 suppressed=0 unexplained=research/fm-phase-modulation-synthesis-o-simplefm.md:6,research/fm-phase-modulation-synthesis-o-simplefm.md:26,research/fm-phase-modulation-synthesis-o-simplefm.md:31,research/fm-phase-modulation-synthesis-o-simplefm.md:52,research/fm-phase-modulation-synthesis-o-simplefm.md:177,research/fm-phase-modulation-synthesis-o-simplefm.md:182,research/fm-phase-modulation-synthesis-o-simplefm.md:184,research/fm-phase-modulation-synthesis-o-simplefm.md:185,research/fm-phase-modulation-synthesis-o-simplefm.md:193,research/fm-phase-modulation-synthesis-o-simplefm.md:216,research/fm-phase-modulation-synthesis-o-simplefm.md:264
SCAN oversampler-no-chunk grep=23 lint=6 suppressed=0 unexplained=research/bass-synthesis.md:982,research/bass-synthesis.md:986,research/bass-synthesis.md:988,research/physical-modeling-commercial-analog-modeling-ml-approaches.md:143,research/physical-modeling-commercial-analog-modeling-ml-approaches.md:327,research/physical-modeling-commercial-analog-modeling-ml-approaches.md:1201,research/physical-modeling-commercial-analog-modeling-ml-approaches.md:1203,research/physical-modeling-commercial-analog-modeling-ml-approaches.md:1205,research/physical-modeling-commercial-analog-modeling-ml-approaches.md:1213,research/physical-modeling-commercial-analog-modeling-ml-approaches.md:1217,research/physical-modeling-commercial-analog-modeling-ml-approaches.md:1220,research/physical-modeling-commercial-analog-modeling-ml-approaches.md:1226,research/physical-modeling-commercial-analog-modeling-ml-approaches.md:1261,research/physical-modeling-commercial-analog-modeling-ml-approaches.md:1262,research/physical-modeling-commercial-analog-modeling-ml-approaches.md:1280,research/physical-modeling-commercial-analog-modeling-ml-approaches.md:1365,research/physical-modeling-commercial-analog-modeling-ml-approaches.md:1370
```

None of the unexplained hits is a missed finding:

- latency-override: commercial :1271 is the Corrected callout (never matched); :1293 is the `setLatencySamples(latency)` comment naming `getLatencySamples()` with empty parens.
- setlatency-outside-processor: commercial :1271 is the callout.
- latency-int-cast: bass :995 and commercial :1281 wrap the getter in `std::round` and cast the rounded value. Commercial :1229 is a comment, and :1235 is the helper's `float` getter (no cast).
- coeffs-make-rt: bass :640/:643 and mallet :451/:455/:730 are legacy `juce::IIRCoefficients::make*`, which return a value struct and do not allocate (the rule excludes them by design). All of them are called in `prepare()` or at note-on.
- stock-synthesiser: fm :6 is the summary ("JUCE 8 Synthesiser/FFT/oversampling architecture"). :26 and :31 are the stale_reason and banner, :52 is the pointer line, and :177 is the conventions paragraph ("voice/synthesiser/sound", `SynthesiserVoice`). :182, :184 and :185 are the plain-text file-layout fence (the planned `FMSound.h` / `FMSynthesiser.h`, recorded in As Built). :193 is the `FMVoice : juce::SynthesiserVoice` voice paragraph, :216 the coverage-map row "16-voice Synthesiser", and :264 the As Built row.
- oversampler-no-chunk: bass :982/:986/:988 are the §12.2 heading, the rule sentence and the callout. Commercial :143 and :327 are plain mentions in bullets and tables. :1201/:1203/:1205/:1213 are the 10.3 heading, labels and table header, :1217 the rule sentence, :1220 the callout and :1226 the constructor argument. :1261/:1262 are the measured latency rows, :1280 a comment, and :1365/:1370 a CPU table row and the §11.2 heading. None of these is a `processSamplesUp` call.

## Table F: Status vs manifest

| Doc | Proposed | Actual | Note |
|---|---|---|---|
| bass-synthesis | current | current | matches |
| fm-phase-modulation-synthesis-o-simplefm | as-built-noted | as-built-noted | matches |
| mallet-percussion-physical-modeling | current | current | matches |
| physical-modeling-commercial-analog-modeling-ml-approaches | current | current | matches |

The gate printed no `NOTE status-changed` line. The manifest's `code` edit type for the FM doc resolved to prose rules and a pointer, since its flagged items were prose.

## Table G: Audit misses (D-12, claim-check findings outside the audit rows)

| Doc | Finding | Action |
|---|---|---|
| bass §12.2 | `Oversampling<float> oversampler{1, 2, ...}` is one channel at 4x, but the fence processes the stereo host buffer (a channel overrun in Release) and its comment says 2x | hub form `{2, 1, ..., true}`, in the same callout |
| bass §12.2 | the oversampler's latency was never reported | `setLatencySamples((int)std::round(oversampler.getLatencyInSamples()))` in `prepareToPlay()` (hub Right form) |
| bass §9.2 | `TB303Bass` called `filter.setCutoffFrequency(...)` (no such member) and `filter.process(signal)` with a float (`process` takes a context): does not compile. It also never prepared the LadderFilter, which then runs at its 1000 Hz default | `setCutoffFrequencyHz`, a one-sample `AudioBlock` through `process()`, and a `prepare(const ProcessSpec&)` |
| bass §11.1 | `ladderFilter.processSample(signal, 0)` does not compile: `LadderFilter::processSample` is protected in 8.0.15 (`juce_LadderFilter.h`) | one-sample `AudioBlock` through `process()` (which also advances the filter's cutoff and resonance smoothers) |
| bass §11.1 | `ampEnv.stage == FilterEnvelope::Idle` reads a private member: does not compile | `FilterEnvelope::isIdle()` added in §2.3 and used |
| bass footer | "Research document for O-Bass" reads as if O-Bass were a bass synth; O-Bass 1.8.4 is a bass-enhancer effect | as-of line added (current claim) |
| mallet §11 | `resonatorTube.prepare(sampleRate, 261.6f)` and `prepare(sr, fundamental)` pass two arguments to `ResonatorTube::prepare(sampleRate, tubeLength, tubeRadius)`: does not compile (the two-argument form is `WaveguideTube`'s, which resizes a vector and would allocate at note-on) | `tubeLengthFor(freq)` inverts ResonatorTube's end-corrected closed-pipe formula; `tubeRadius` member |
| mallet §11 | `malletStrike.isActive()` does not exist in `MalletStrike` | `isActive()` added |
| commercial 10.3 | `OversampledProcessor` never called `initProcessing`, so `processSamplesUp` had no prepared buffers | `prepare(int)` with `maxBlock` floored to 1, in the same callout |
| commercial 10.4 | `latency += oversampler.getLatencyInSamples()` truncated a fractional latency to int | `(int)std::round(...)`, in the same callout |
| commercial 10.4 table | "Oversampling (FIR) 10-50ms, (IIR) 1-5ms". JUCE 8.0.15 measures 31-64.25 samples (0.7-1.5 ms) for FIR and 2.34-4.95 samples (under 0.12 ms) for IIR at 44.1 kHz, 2x-8x | both rows replaced, with an as-of note and the chunk rule |

Not changed (bounded by D-11, or a sketch rather than a defect): bass §4 `generateBassOscMix` and §7 `multiBandBassDistortion` use undeclared helpers and make no JUCE calls. Bass §6 depends on an undefined `EnvelopeFollower`, and mallet §5 `VibraphoneMotor` on an undefined `LFO`. Bass §11.1 handles a block's MIDI before rendering it (no sample-accurate timing), which is a design simplification. The FM doc's body was not claim-checked (as-built-noted, D-25).

## Table H: Memory-vs-source disagreements and open plugin defects

| Item | Source of truth | Note |
|---|---|---|
| O-simpleFM stock synthesiser | `plugins/O-simpleFM/Source/PluginProcessor.h` (grep `Synthesiser synth`) | open, already in the rt-stock-synthesiser matrix; recorded in the FM doc's As Built |
| O-simpleFM oversampler | `plugins/O-simpleFM/Source/PluginProcessor.cpp` (grep `juce::jmin (maxBlockSize, numSamples - pos)`) | fixed, matches the rt-oversampler-no-chunk matrix |
| JUCE oversampling latency | measured in the h09 harness | agrees with memory `critical_juce_oversampling_4x_fir_latency_is_fractional` (4x max-quality FIR 59.5 samples) |

No memory slug disagreed with source in this cluster, and no new plugin defect was found.

## Table I: Link requests

0. `link-requests-2b.md` reads "No link requests."

## Table J: Traps written or not written

| Doc | Trap | Written | Where | Evidence |
|---|---|---|---|---|
| bass | rt-oversampler-no-chunk | yes (Corrected callout, prose) | §12.2, §13 | hub link |
| fm | rt-stock-synthesiser | yes (pointer) | TL;DR item 8 | hub link; `WtSynthesiser.h` (grep `kMaxStealVoices`) |
| fm | rt-oversampler-no-chunk | yes (prose) | §2 anti-aliasing stack, Sources | hub link; O-simpleFM chunk loop |
| mallet | rt-iir-default-ctor | yes (prose) | §13 Software References | hub link |
| commercial | rt-oversampler-no-chunk | yes (Corrected callout, prose) | 10.3, 10.4 note | hub link |
| commercial | rt-latency-override | yes (Corrected callout) | 10.4 | hub link |

## Files Created/Modified

- `research/bass-synthesis.md` - chunked two-channel oversampler, LadderFilter and envelope compile fixes, TB303 prepare, O-Bass as-of, stamp
- `research/fm-phase-modulation-synthesis-o-simplefm.md` - WtSynthesiser.h pointer, chunk rule, frontmatter, banner, As Built
- `research/mallet-percussion-physical-modeling.md` - IIR seeding rule, processor compile fixes, O-Marimba as-of, stamp
- `research/physical-modeling-commercial-analog-modeling-ml-approaches.md` - setLatencySamples in prepareToPlay, prepared and chunked oversampler, measured latencies, stamp
- `.planning/phases/29-correction-pass-by-cluster/29-09-FACT-CLASS.tsv` - D-33 rows
- `.planning/phases/29-correction-pass-by-cluster/link-requests-2b.md` - none

## Decisions Made

- Bass §12.2 adopts the hub's two-channel 2x oversampler, because the original's channel count did not match the buffer it processed.
- The commercial latency fence is wrapped in an `AudioProcessor` subclass rather than suppressed, so the corrected doc carries no suppression.
- The FM doc is not stamped: it is as-built-noted and its body was not claim-checked (D-14).

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Five fences in bass-synthesis and mallet did not compile against 8.0.15**
- **Found during:** Task 1 and Task 2 (claim-check)
- **Issue:** protected `LadderFilter::processSample`, nonexistent `setCutoffFrequency`, `process(float)`, private `FilterEnvelope::stage`, mismatched `ResonatorTube::prepare` arity, missing `MalletStrike::isActive`
- **Fix:** minimal in-place corrections (table G); each fence compiled and ran in the harness
- **Files modified:** research/bass-synthesis.md, research/mallet-percussion-physical-modeling.md
- **Committed in:** 6b5a4d5f, 6de5d964

**2. [Rule 1 - Bug] Commercial doc's oversampling latency rows were off by about 10x to 40x for JUCE**
- **Found during:** Task 3
- **Fix:** rows replaced with harness measurements and an as-of note
- **Committed in:** 461319ef

---

**Total deviations:** 2 auto-fixed (both bugs found by the claim-check). **Impact:** each fix stays inside the plan's own four docs. None needed a hub, plugin or module edit.

## Issues Encountered

- The first frontmatter edit script in Task 1 used a wrong list index and stopped on its assertion. The `verify-freshness.py` call after it still ran and rewrote `juce_version` before the `last_verified:` line existed. A second pass inserted `last_verified:` and restamped (final frontmatter verified).
- The PostToolUse hook rewrote `.claude/resource-index.json` and `.claude/frontmatter-issues.txt` on doc edits. Both were left unstaged for plan 29-24 (D-41).

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

Cluster 2b is complete, and 29-24 can merge this class table and link-request file. The O-simpleFM stock-synthesiser allocation stays open for `/improve` (already in the hub matrix).

---
*Phase: 29-correction-pass-by-cluster*
*Completed: 2026-11-18*

## Self-Check: PASSED

All 6 key files exist. Commits 6b5a4d5f, f58b9fc4, 6de5d964, 461319ef and f0839abb are ancestors of HEAD. `29-gate.py --plan 29-09` printed `SUMMARY plan=29-09 docs=4 fails=0` (exit 0).
