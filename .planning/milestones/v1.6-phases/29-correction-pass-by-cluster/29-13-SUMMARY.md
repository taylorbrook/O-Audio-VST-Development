---
phase: 29-correction-pass-by-cluster
plan: 13
subsystem: research-corpus
tags: [research, o-formant, formant-synthesis, glottal-source, consonants, claim-check, frontmatter, as-built, juce-8.0.15]

requires:
  - phase: 29-01
    provides: "29-MANIFEST.md ownership, 29-FACT-HITS.tsv, 29-gate.py"
  - phase: 28-hub-docs
    provides: "rt- hub anchors the claim-check reads fences against"
provides:
  - "voice-synthesis-realism: new frontmatter (created 2026-04-08), leaves the validator baseline; as-built-noted with banner and a 17-row As Built against O-Formant 1.34.3"
  - "O-Formant-deep-research: as-built-noted (it is the O-Formant Stage 0 plan); banner, stale_reason, 17-row As Built"
  - "2d-vowel-morph-xy-pad, vocal-formant-synthesis, glottal-pulse-modeling-deep-dive, consonant-noise-synthesis: current, stamped 2026-11-18 / 8.0.15 after the full claim-check"
  - "Six snippet corrections, compiled against JUCE 8.0.15 (or value-tested) in a scratch harness"
  - "29-13-FACT-CLASS.tsv (5 rows) and link-requests-2f.md (2 requests)"
affects: [29-24, phase-33]

actuals:
  tokens: 5600
  tasks: 3
  commits: 7
plan_head_before: 1f2d53d2aa33adac7ea5b9391ae08abf80865135
plan_head_after: d51a88ae63e55d9fd8e5672b04e07174f7db0f0e

tech-stack:
  added: []
  patterns:
    - "A doc that is a plugin's plan throughout (Stage 0 synthesis, ranked improvement list) becomes as-built-noted; a technique reference that recommends plugin specifics stays current with one dated pre-build line naming what shipped"
    - "Legacy juce::IIRCoefficients::make* and dsp::IIR::ArrayCoefficients return by value (noexcept, no heap): coeffs-make-rt grep hits on them are not the trap"

key-files:
  created:
    - .planning/phases/29-correction-pass-by-cluster/29-13-FACT-CLASS.tsv
    - .planning/phases/29-correction-pass-by-cluster/link-requests-2f.md
  modified:
    - research/voice-synthesis-realism.md
    - research/O-Formant-deep-research.md
    - research/2d-vowel-morph-xy-pad.md
    - research/vocal-formant-synthesis.md
    - research/glottal-pulse-modeling-deep-dive.md
    - research/consonant-noise-synthesis.md

key-decisions:
  - "voice-synthesis-realism ends as-built-noted, not current: it is O-Formant's ranked improvement plan, and 11 of its 13 priority items shipped in 1.4.0-1.24.0, so its 'current state' lines describe O-Formant 1.1"
  - "O-Formant-deep-research ends as-built-noted: it calls itself 'Pre-planning research — ready for Stage 0', and O-Formant shipped a wavetable instead of PolyBLEP, Cascade as the default topology, a place/manner consonant pad and 64 parameters instead of 22"
  - "The four technique docs stay current with one dated pre-build line each, following 29-12's flute precedent"
  - "Snippet defects found by reading fences against the 8.0.15 headers were fixed in place and compiled, with a plain 'Corrected 2026-11-18:' sentence after each fence; G6 admits callouts only for hub anchors and no hub entry covers these"
  - "vocal-formant-synthesis's footer named O-Lyrica (a physical-modelling harp) as its plugin; reworded, and plugins: set to O-Formant, whose BRIEF cites all five technique docs"

patterns-established:
  - "plugins: on the voice technique docs is O-Formant because plugins/O-Formant/.planning/BRIEF.md cites each of them"

requirements-completed: [FIX-02, STAT-03]

coverage:
  - id: D1
    description: "voice-synthesis-realism has valid frontmatter, created = first-commit date, and leaves the validator baseline"
    requirement: STAT-03
    verification:
      - kind: other
        ref: "python3 .claude/hooks/validators/validate-research-frontmatter.py research/voice-synthesis-realism.md (exit 0); 29-gate.py G7 PASS"
        status: pass
    human_judgment: false
  - id: D2
    description: "Four technique docs claim-checked and stamped current; two plan docs as-built-noted with banner and As Built"
    requirement: STAT-03
    verification:
      - kind: other
        ref: "python3 .planning/phases/29-correction-pass-by-cluster/29-gate.py --plan 29-13: SUMMARY plan=29-13 docs=6 fails=0"
        status: pass
    human_judgment: false
  - id: D3
    description: "All 5 fact-hit rows classified (4 current claim, 1 historical)"
    requirement: FIX-02
    verification:
      - kind: other
        ref: "29-gate.py G10; git diff 8f348be1 over the six docs removes only the four stamped juce_version lines"
        status: pass
    human_judgment: false
  - id: D4
    description: "Six snippet corrections compile against JUCE 8.0.15 and behave as stated"
    verification:
      - kind: other
        ref: "scratchpad h13/: vf_formant (gain 5.0 -> 0.02 at 100 Hz), vf_shift (envelope error 4119x -> 0), vm_morpher (first F1 730 Hz), cn_hint (11 of 11 hints = 1)"
        status: pass
    human_judgment: false
  - id: D5
    description: "The As Built rows and dated pre-build lines describe O-Formant 1.34.3 fairly"
    verification: []
    human_judgment: true
    rationale: "Whether each divergence sentence is fair to the shipped plugin is a reader judgment; rows were sourced from CMake, CHANGELOG and source greps"

duration: 16min
completed: 2026-11-18
status: complete
---

# Phase 29 Plan 13: Cluster 2f (voice / formant) Summary

**`voice-synthesis-realism` now has frontmatter (created 2026-04-08) and passes the validator. The claim-check found that it and `O-Formant-deep-research` are O-Formant plans that have since shipped, so both are now as-built-noted, each with a 17-row As Built against O-Formant 1.34.3. The other four voice docs are now current and stamped 8.0.15. Reading their JUCE fences turned up six snippet defects the audit missed, and all six are fixed and compiled:**

- a parallel formant bank built from peak filters, which passed the source through about five times over (two places);
- a call to `IIRFilter::process()`, which does not exist, on a filter that was never seeded;
- an inverted envelope ratio in the formant-preserving pitch shift;
- a morpher that never stored its sample rate, never seeded its smoothed values and threw its formant gains away;
- a parameter layout without `ParameterID` version hints.

## Performance

- **Duration:** 16 min
- **Started:** 2026-11-19T01:31:02Z
- **Completed:** 2026-11-19T01:47:00Z
- **Tasks:** 3
- **Files modified:** 8 (6 docs, 2 new phase files)

## Accomplishments

- `voice-synthesis-realism`:
  - New frontmatter (`plugins: [O-Formant]`, `status: as-built-noted`, `stale_reason`), banner, and a 17-row As Built covering the ranked plan item by item.
  - 11 of the 13 tiered items shipped in 1.4.0-1.24.0. Vibrato humanization shipped only in part. Subglottal zeros and overlap-add LPC were never built.
  - Leaves the validator baseline (STAT-03).
- `O-Formant-deep-research`: `plugins`, `status: as-built-noted`, `stale_reason`, banner, and a 17-row As Built. Not stamped (D-14).
- `2d-vowel-morph-xy-pad`: current and stamped. Two edits:
  - §6 morpher corrected (sample rate stored, smoothed values seeded, gains applied), plus a seeding note in §4.2.
  - A dated O-Formant pre-build line under §7.
- `vocal-formant-synthesis`: current and stamped. Edits:
  - §12.1 and §13 parallel banks moved from peak filters to band-pass filters with gain.
  - §5.4 tilt filter now uses `processSingleSampleRaw()` and is seeded in `prepare()`.
  - §7.1 envelope ratio fixed.
  - §14.3 "Nyquist/2" fixed.
  - The O-Lyrica footer corrected.
- `glottal-pulse-modeling-deep-dive`: current and stamped, with a dated O-Formant pre-build line under §7.
- `consonant-noise-synthesis`: current and stamped. The §8.2 layout now passes `juce::ParameterID { id, 1 }`, and a dated O-Formant pre-build line was added.
- Plan gate: `SUMMARY plan=29-13 docs=6 fails=0`, exit 0. Two NOTEs, both status changes explained in table F.

## Task Commits

1. **Task 1: voice-synthesis-realism end to end** - `7dd7b5d4` (docs). Tracer gate: auto mode off and `human_verify_mode` unset (default end-of-phase), with automated-only verify. The validator and gate were re-run after the commit (validator exit 0, `SUMMARY plan=29-13 docs=1 fails=0`), and execution continued.
2. **Task 2:** O-Formant-deep-research `423b9317`; 2d-vowel-morph-xy-pad `84ad2e0f`; vocal-formant-synthesis `e025a926` (docs)
3. **Task 3:** consonant-noise-synthesis `30facaaa`; glottal-pulse-modeling-deep-dive `f002af5e`; plan close (class TSV, link requests) `d51a88ae` (docs)

Every commit's `git show --stat` names only 29-13 manifest files or this plan's phase files. `.claude/resource-index.json` and `.claude/frontmatter-issues.txt` were left unstaged for 29-24.

## P5 claim-check record per doc

| Doc | (1) Lint dispositions | (2) JUCE fences / symbols | (3) Paths, versions, pins, counts | (4) Plugin statements |
|---|---|---|---|---|
| voice-synthesis-realism | 1 `never-verified` warn. It stays: this is a true signal on an unstamped as-built-noted doc (D-14), and G2 allows it | no code fences call JUCE (formulas only) | no repo paths in the body. The new As Built cites 12 repo paths, all present | Every "current state" and "Actionable for O-Formant" line was checked against the O-Formant CHANGELOG 1.0.0-1.34.3 and source. Result: as-built-noted (table F) |
| O-Formant-deep-research | 2 staleness warns. They stay (true signals, D-14) | `jlimit`, `MathConstants<float>::pi`, `dsp::IIR::ArrayCoefficients<float>::makeBandPass` (returns `{b0,b1,b2,a0=1,a1,a2}`, so the `c[3]` normalisation is right), `Decibels::decibelsToGain`, `jmax`: all present in 8.0.15 | "22 parameters": O-Formant has 64. "16 voices": 16 confirmed. Release tag `O-Formant-v1.34.0`; CMake 1.34.3 | the whole doc is the Stage 0 plan. Result: as-built-noted (table F) |
| 2d-vowel-morph-xy-pad | 2 staleness warns, fixed by the stamp | `SmoothedValue<…, Multiplicative / Linear>` (default value 1 / 0; `skip()` present), `IIRFilter`, `IIRCoefficients::makeBandPass`, `AudioBuffer`, `Decibels`, `jmin` all present. §6 had three defects (table G) | none | "Technical Reference for O-Formant": the five XY positions and Vowel Focus 1-6 / 2.5 match `VowelData.h` and the parameter layout. Formant values and topology differ; one dated line added |
| vocal-formant-synthesis | 2 staleness warns, fixed | `IIRFilter` (legacy: `processSingleSampleRaw`, `processSamples`, `setCoefficients`; there is **no** `process`), `IIRCoefficients::makePeakFilter` / `makeBandPass` / `makeLowPass`, `MidiMessage::getMidiNoteInHertz`, `Random::getSystemRandom`, `ScopedNoDenormals`, `AudioChannelSet::stereo`, `SmoothedValue` all present. Defects listed in table G | none | the footer named O-Lyrica, which is a physical-modelling harp (PLUGINS.md, O-Lyrica CHANGELOG 1.0.0). Reworded |
| glottal-pulse-modeling-deep-dive | 2 staleness warns, fixed | `IIRCoefficients::makeBandPass` / `makeHighShelf (sr, f, Q, gainFactor)`, `IIRFilter::processSingleSampleRaw`, `Random::getSystemRandom`, `MathConstants`, `jlimit` / `jmax` / `jmin` all present and called with the right argument order | none | §1.7's 128 x 2048 wavetable matches `GlottalWavetable.h` and `GlottalTableGenerator.cpp` (log-spaced Rd). The §7 architecture is partly unbuilt; one dated line added |
| consonant-noise-synthesis | 2 staleness warns, fixed | `IIRCoefficients::makePeakFilter` / `makeHighPass` / `makeLowPass`, `IIRFilter`, `Random`, `AudioBuffer`, `AudioParameterFloat` / `AudioParameterChoice`, `RangedAudioParameter`, `StringArray`, `AudioProcessorValueTreeState::ParameterLayout` all present. §8.2 was missing version hints (table G) | none | the §4.4 nasal recommendation and the §6 / §8 engine and parameters were checked against `ConsonantEngine.h`, `NasalPoleZero.h`, `FricationFormantBank.h` and CHANGELOG 1.1.0-1.24.0. One dated line added |

## Table A: Audit-row re-verification

Located at plan start (`1f2d53d2`).

| Doc | Audit row | Token / hits | Verdict |
|---|---|---|---|
| voice-synthesis-realism | CL "No frontmatter (13)" | `head -1` = `# Voice Synthesis…`, no `---` block; validator "no frontmatter" | confirmed, then fixed (frontmatter inserted) |
| O-Formant-deep-research | Current (skimmed) | n/a | refuted by the full claim-check: it is the O-Formant Stage 0 plan (table F) |
| vocal-formant-synthesis | Current (skimmed) | n/a | refuted in part: current after fixing 4 snippet defects and a wrong plugin attribution (table G) |
| glottal-pulse-modeling-deep-dive | Current (skimmed) | n/a | confirmed current, with one dated pre-build line |
| consonant-noise-synthesis | Current (skimmed) | n/a | confirmed current after the §8.2 version-hint fix and one dated pre-build line |
| 2d-vowel-morph-xy-pad | Current (skimmed) | n/a | confirmed current after fixing the §6 morpher (3 defects) and one dated pre-build line |

## Table B: Snippet compile record (D-03)

The harness is in the session scratchpad (`h13/`, not committed). It has its own JUCE 8.0.15 unity objects (core, CompilationTime, events, data_structures, audio_basics, audio_processors_headless) and is built with plain clang++ 21 `-std=c++17 -DNDEBUG=1`. The corrected text was kept in `.inc` files and `#include`d into each test, so what compiled is byte-for-byte what the doc says.

| Doc | Locating token | Fix type | Record |
|---|---|---|---|
| vocal-formant-synthesis §12.1 | `class JUCEFormantFilter` | in place | compiled (8.0.15, 2026-11-18). Measured gain for /a/ at 48 kHz: the original was 5.00 at 100 Hz, 4.99 at 730 Hz and 4.99 at 12 kHz (source passed through about five times over). The corrected class gives 0.020, 1.007 and 0.013, and 0.532 at F2 |
| vocal-formant-synthesis §13 | `formantGains[i] = juce::Decibels::decibelsToGain(preset.g[i]);` | in place | compiled (8.0.15, 2026-11-18) as `setVowel()` plus the sample loop in a minimal struct. Same measurement as §12.1 |
| vocal-formant-synthesis §5.4 | `tiltFilter.processSingleSampleRaw(voiced)` | in place | compiled (8.0.15, 2026-11-18). An unseeded legacy `IIRFilter` returned 0 for 64 unit samples. Seeded: gain 0.999 at 100 Hz, 0.105 at 8 kHz |
| vocal-formant-synthesis §7.1 | `int sourceBin = static_cast<int>(bin / pitchShiftFactor);` | in place | compiled (clang++, no JUCE call, 2026-11-18). Value test: a two-peak envelope with harmonics every 10 bins. Maximum relative envelope error, original vs corrected: 4119x vs 0.000 at shift 1.5; 514x vs 0.181 at shift 0.75 (bin quantisation). The original also left 26 stray non-zero bins at 0.75; the corrected code leaves 0 |
| 2d-vowel-morph-xy-pad §6 | `this->sampleRate = sampleRate;` | in place | compiled (8.0.15, 2026-11-18) with a stub `VowelMorpher2D`. An unseeded Multiplicative `SmoothedValue` read 1.25 Hz after 32 samples. The corrected first sub-block F1 is 730 Hz, gain 1.007 at F1 and 0.020 at 100 Hz |
| consonant-noise-synthesis §8.2 | `juce::ParameterID { "consonantAmount", 1 }` | in place | compiled (8.0.15, 2026-11-18). An object compile with the `juce_audio_processors` header (ParameterLayout), plus a run of the same text against the headless module: 11 of 11 parameters carry hint 1, and a bare string ID reads 0 |

No `> **Corrected` callout was used. G6 admits only hub anchors, and no `rt-` / `host-` entry covers these defects, so a plain "Corrected 2026-11-18: …" sentence follows each fence (the 29-12 precedent).

## Table C: Finding dispositions (D-05, D-07)

| Doc | Line | Rule | Severity | Disposition |
|---|---|---|---|---|
| voice-synthesis-realism | 1 | never-verified | warn | left: a true signal on an unstamped as-built-noted doc (D-14). G2 allows it |
| O-Formant-deep-research | 1, 4 | never-verified, juce-version-stale | warn | left: same reason |
| 2d-vowel-morph-xy-pad | 1, 4 | never-verified, juce-version-stale | warn | fixed: stamped 2026-11-18 / 8.0.15 |
| vocal-formant-synthesis | 1, 4 | never-verified, juce-version-stale | warn | fixed: stamped |
| glottal-pulse-modeling-deep-dive | 1, 4 | never-verified, juce-version-stale | warn | fixed: stamped |
| consonant-noise-synthesis | 1, 4 | never-verified, juce-version-stale | warn | fixed: stamped |

There were no pattern-rule findings at any severity, at start or at close. Info, reviewed: none. Lint at close over the six docs: 0 errors, 3 warns (the two as-built-noted docs' staleness), 0 suppressions.

## Table D: Fact classification (D-33)

| Path | Line (8f348be1) | Col | Type | Match | Class | Action |
|---|---|---|---|---|---|---|
| `research/O-Formant-deep-research.md` | 4 | 16 | juce-version-frontmatter | `8.0.4` | historical | kept: the claim-check moved the doc to as-built-noted (it is the O-Formant Stage 0 plan), so it is not stamped (D-14) and the frontmatter keeps the JUCE version it was written against; the line is byte-identical |
| `research/2d-vowel-morph-xy-pad.md` | 4 | 16 | juce-version-frontmatter | `8.0.4` | current claim | fixed: the doc passed the claim-check and verify-freshness.py stamped juce_version "8.0.15" with last_verified 2026-11-18 (the pin in .github/juce-version.txt, as of 423b9317) |
| `research/vocal-formant-synthesis.md` | 4 | 16 | juce-version-frontmatter | `8.0.4` | current claim | fixed: the doc passed the claim-check and verify-freshness.py stamped juce_version "8.0.15" with last_verified 2026-11-18 (the pin in .github/juce-version.txt, as of 84ad2e0f) |
| `research/consonant-noise-synthesis.md` | 4 | 16 | juce-version-frontmatter | `8.0.4` | current claim | fixed: the doc passed the claim-check and verify-freshness.py stamped juce_version "8.0.15" with last_verified 2026-11-18 (the pin in .github/juce-version.txt, as of e025a926) |
| `research/glottal-pulse-modeling-deep-dive.md` | 4 | 16 | juce-version-frontmatter | `8.0.4` | current claim | fixed: the doc passed the claim-check and verify-freshness.py stamped juce_version "8.0.15" with last_verified 2026-11-18 (the pin in .github/juce-version.txt, as of 30facaaa) |

Counts: 4 current claim, 1 historical; 5 in total. `voice-synthesis-realism` has no hit rows. Over the six docs, the only `-…8.0.x` lines in `git diff 8f348be1` are the four current-claim frontmatter rows.

## Table E: D-08 scan (gate SCAN lines)

```
SCAN latency-override grep=0 lint=0 suppressed=0 unexplained=-
SCAN setlatency-outside-processor grep=0 lint=0 suppressed=0 unexplained=-
SCAN latency-int-cast grep=0 lint=0 suppressed=0 unexplained=-
SCAN drywet-default-ctor grep=0 lint=0 suppressed=0 unexplained=-
SCAN iir-default-ctor grep=0 lint=0 suppressed=0 unexplained=-
SCAN coeffs-make-rt grep=17 lint=0 suppressed=0 unexplained=research/2d-vowel-morph-xy-pad.md:710,research/O-Formant-deep-research.md:504,research/consonant-noise-synthesis.md:788,…:790,…:792,…:794,…:800,…:802,…:804,…:806,research/glottal-pulse-modeling-deep-dive.md:773,…:777,…:1036,research/vocal-formant-synthesis.md:489,…:855,…:875,…:979
SCAN stock-synthesiser grep=6 lint=0 suppressed=0 unexplained=research/O-Formant-deep-research.md:121,…:463,…:585,…:600,…:712,research/glottal-pulse-modeling-deep-dive.md:1172
SCAN oversampler-no-chunk grep=2 lint=0 suppressed=0 unexplained=research/O-Formant-deep-research.md:390,research/glottal-pulse-modeling-deep-dive.md:521
```

None of the unexplained hits is a missed finding.

- **coeffs-make-rt (17).** Sixteen hits are the legacy `juce::IIRCoefficients::make*` API. In 8.0.15 `juce_IIRFilter.h` (juce_audio_basics) these are `noexcept` static functions that return a five-float struct by value. The seventeenth (O-Formant-deep :504) is `dsp::IIR::ArrayCoefficients<float>::makeBandPass`, which returns a `std::array<float, 6>`. None of the 17 touches the heap. The rt-coeffs-make-rt trap is `dsp::IIR::Coefficients<T>::make*`, which returns a reference-counted heap object; no doc in this cluster uses it. The token matches only because `Coefficients::make` is a substring of `IIRCoefficients::make` and `ArrayCoefficients<…>::make`.
- **stock-synthesiser (6).** O-Formant-deep :121, :463, :585 and :600 are `MPESynthesiser` (the plan's voice framework); :712 is the As Built row naming it. The rt-stock-synthesiser hub says MPE synths use a different class and are not rows. Glottal :1172 is "Singing Voice Synthesiser" in the GOLF paper title.
- **oversampler-no-chunk (2).** O-Formant-deep :390 is the prose "Oversampling (2x): Simple fallback", which names no JUCE class and was never built (As Built row §4.3). Glottal :521 is the heading "Oversampling as a Complement".
- **iir-default-ctor (0).** No doc in the cluster declares `dsp::IIR::Filter`. Every filter is the legacy `juce::IIRFilter`, whose default constructor allocates nothing. As the §5.4 fix found, though, an unseeded one outputs silence.

## Table F: Status vs manifest

| Doc | Proposed | Actual | Note |
|---|---|---|---|
| voice-synthesis-realism | current | **as-built-noted** | Claim-check item 4 failed: the doc is "Research for improving O-Formant", with an "Actionable for O-Formant" plan in every section and a 13-item priority list (§15). Its "current state" lines describe O-Formant 1.1 ("no jitter/shimmer modeling", parallel bank, fixed bandwidths, static Rd). 1.4.0-1.24.0 shipped 11 of the 13 items. D-17 row 1 gives as-built-noted with banner and As Built; the body is not rewritten (D-25). Gate: `NOTE status-changed … current -> as-built-noted` |
| O-Formant-deep-research | current | **as-built-noted** | The doc states "Status: Pre-planning research — ready for Stage 0" and is the O-Formant design synthesis: staging, a 22-parameter list, critical DSP decisions, UI concept. O-Formant 1.34.3 diverges on anti-aliasing, topology, consonant controls, parameter count and effects. D-17 row 1. Gate NOTE printed |
| 2d-vowel-morph-xy-pad | current | current | matches; stamped |
| vocal-formant-synthesis | current | current | matches; stamped |
| glottal-pulse-modeling-deep-dive | current | current | matches; stamped |
| consonant-noise-synthesis | current | current | matches; stamped |

The frontmatter of the two as-built-noted docs is additive only (0 deletions in the frontmatter). The four stamped docs each rewrite one `juce_version` line through verify-freshness.py. The pre-existing non-schema keys `plugin:`, `companion_docs:` and `companion:` were left in place (line-level edits only; the validator ignores them). Their removal is Phase 33 cleanup.

## Table G: Audit misses (D-12, claim-check findings in docs the audit called current)

| Doc | Finding | Action |
|---|---|---|
| vocal-formant-synthesis §12.1, §13 | parallel bank of `makePeakFilter` peaking EQs: each passes the input at unity away from its centre, so the sum returned the source about 5x with dips at F2-F5 (an anti-formant filter) | band-pass plus a per-formant gain; compiled and measured (table B) |
| vocal-formant-synthesis §5.4 | `juce::IIRFilter` has no `process()`, so the snippet does not compile; the tilt filter was also never given coefficients, and an unseeded legacy filter outputs 0 | `processSingleSampleRaw()`, seeded in `prepare()`; compiled |
| vocal-formant-synthesis §7.1 | formant-preserving shift multiplied by env(source)/env(target), the inverse of the correction, and left unshifted bins in place | ratio fixed, every bin written; value-tested. The function's per-call `std::vector` allocations are noted |
| vocal-formant-synthesis footer | "Research document for O-Lyrica": O-Lyrica is a physical-modelling harp. The 2026-03 coverage audit matched it to this doc by name | reworded to say so and name O-Formant; `plugins: [O-Formant]` |
| vocal-formant-synthesis §14.3 | "freq > Nyquist/2" (that is fs/4); JUCE asserts at fs/2 | "freq at or above Nyquist, sampleRate / 2" |
| 2d-vowel-morph-xy-pad §6 | `prepare()` never stored the sample rate (coefficients always at 44.1 kHz); Multiplicative / Linear `SmoothedValue`s start at 1 / 0 so the first block glided from about 1 Hz; per-formant gains computed and discarded | all three fixed; compiled (table B). One seeding sentence added after the §4.2 fence |
| consonant-noise-synthesis §8.2 | bare string parameter IDs give version hint 0, which JUCE 8.0.15 asserts on in an AU build (`juce_AudioProcessor.cpp`) | `juce::ParameterID { id, 1 }` on all 11; compiled, hints checked |
| 2d-vowel, glottal, consonant | O-Formant recommendations (§7 architecture, §6.4 formant tuning, §8 engine and parameters) read as the plan of record | one dated pre-build line each, stating what O-Formant 1.34.3 shipped |
| O-Formant-deep-research, voice-synthesis-realism | plan docs presented as current | as-built-noted (table F) |

## Table H: Memory-vs-source disagreements and open plugin defects

| Item | Source of truth | Note |
|---|---|---|
| voice-synthesis-realism "100 Rd steps x 2048" for O-Formant | `plugins/O-Formant/Source/dsp/GlottalWavetable.h` (grep `kNumRdSteps = 128`) | O-Formant has used 128 Rd steps since 1.0.0 (commit `527cd8a1` and CHANGELOG 1.0.0). 100 is the GOLF paper's figure. Recorded in As Built; the body is unchanged (D-25) |
| O-Formant parameters without UI controls | O-Formant CHANGELOG (1.27-1.29 tooltip work): `consonantVOT`, `sourceFilterCoupling` and the five `tuning_*` parameters are host-only | already self-reported in the plugin's CHANGELOG; noted only |
| O-Formant `sourceFilterCoupling` / tilt key off unbent `tunedF0` | CHANGELOG 1.25.x CR-01 note | self-reported as deliberate; no action |
| Coverage audit maps O-Lyrica to "Vocal synthesis / formant processing" | `research/coverage-audit.md` (grep `O-Lyrica | Vocal synthesis`) | wrong (O-Lyrica is a harp). That doc is 29-15's snapshot; reported here, not edited |

No memory slug disagrees with source for this cluster. No new plugin defect for `/improve`.

## Table I: Link requests

2 in `link-requests-2f.md`:

1. voice-synthesis-realism §12 → `O-Formant-market-research.md` (29-23).
2. O-Formant-deep-research §10 companion table → `O-Formant-market-research.md` (29-23).

Within this plan's own docs, the O-Formant-deep As Built names `voice-synthesis-realism.md` as the row-by-row record of the realism work. The other companions are already named in §10.

## Table J: Traps written or not written

| Trap | Doc | Outcome |
|---|---|---|
| rt-iir-default-ctor / rt-coeffs-make-rt | all six | **not written**: no doc uses `dsp::IIR::Filter` or `dsp::IIR::Coefficients<T>::make*` (table E) |
| rt-stock-synthesiser | O-Formant-deep-research | not written: the doc recommends `MPESynthesiser`, which is not a row in the hub |
| rt-oversampler-no-chunk | O-Formant-deep-research §4.3, glottal §2.4 | not written: neither names `juce::dsp::Oversampling`, and O-Formant never oversamples (As Built row §4.3) |
| rt-smoothedvalue-reset-nan | 2d-vowel, vocal-formant | not written: `reset (sampleRate, seconds)` there sets ramp length and is not used to clear a NaN |

## Files Created/Modified

- `research/voice-synthesis-realism.md` - new frontmatter, banner, As Built
- `research/O-Formant-deep-research.md` - frontmatter (plugins, status, stale_reason), banner, As Built
- `research/2d-vowel-morph-xy-pad.md` - frontmatter, stamp, §6 morpher fix, §4.2 seeding note, §7 pre-build line
- `research/vocal-formant-synthesis.md` - frontmatter, stamp, §5.4 / §7.1 / §12.1 / §13 fixes, §14.3 row, footer
- `research/glottal-pulse-modeling-deep-dive.md` - frontmatter, stamp, §7 pre-build line
- `research/consonant-noise-synthesis.md` - frontmatter, stamp, §8.2 version hints, pre-build line
- `.planning/phases/29-correction-pass-by-cluster/29-13-FACT-CLASS.tsv` - 5 D-33 rows
- `.planning/phases/29-correction-pass-by-cluster/link-requests-2f.md` - 2 requests

## Decisions Made

- Two plan docs are as-built-noted; four technique docs are current with dated pre-build lines (table F).
- `plugins: [O-Formant]` on all six docs: O-Formant's `.planning/BRIEF.md` cites the five companions, and voice-synthesis-realism is O-Formant's improvement plan.
- Snippet defects found by reading against the 8.0.15 headers were fixed, not just reported, because a stamped current doc should not carry a snippet that does not compile or that inverts its own purpose.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] voice-synthesis-realism and O-Formant-deep-research statuses changed from the manifest's proposal**
- **Found during:** Tasks 1 and 2 (claim-check item 4)
- **Issue / fix:** see table F. The plan allows it ("a pre-build section that diverged makes the doc as-built-noted (table F)")
- **Committed in:** 7dd7b5d4, 423b9317

**2. [Rule 1 - Bug] Six snippet defects in docs the audit called current**
- **Found during:** Tasks 2 and 3 (claim-check item 2)
- **Issue / fix:** tables B and G
- **Files modified:** research/vocal-formant-synthesis.md, research/2d-vowel-morph-xy-pad.md, research/consonant-noise-synthesis.md
- **Committed in:** e025a926, 84ad2e0f, 30facaaa

**3. [Rule 1 - Bug] vocal-formant-synthesis attributed to O-Lyrica**
- **Found during:** Task 2 (claim-check item 4)
- **Fix:** footer reworded; `plugins: [O-Formant]`
- **Committed in:** e025a926

---

**Total deviations:** 3 groups (2 status changes, 6 snippet fixes, 1 attribution fix). **Impact:** all are inside this plan's files; no hub, module or plugin edit.

## Issues Encountered

- The PostToolUse validator hook blocked four times on a `last_verified:` line inserted empty before stamping. This is expected (P9). Each doc validates after verify-freshness.py.
- The first harness link failed because the unity objects were built with `NDEBUG` and the test TUs were not. Rebuilt with `-DNDEBUG=1`. Linking the full `juce_audio_processors` was avoided: the §8.2 function was object-compiled with that header, and its version hints were checked at run time against the headless module through a `ParameterLayout` shim.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

Cluster 2f is complete. 29-24 can merge the class table and the link-request file, and drop `voice-synthesis-realism` from `research-validator-baseline.txt`. For Phase 33:
- the non-schema `plugin:` / `companion_docs:` / `companion:` keys;
- the coverage-audit O-Lyrica mapping (29-15's doc, a snapshot);
- the two link requests.

---
*Phase: 29-correction-pass-by-cluster*
*Completed: 2026-11-18*

## Self-Check: PASSED

All 8 key files exist. Commits 7dd7b5d4, 423b9317, 84ad2e0f, e025a926, 30facaaa, f002af5e and d51a88ae are ancestors of HEAD (`git rev-list --count 1f2d53d2..HEAD` = 7). `29-gate.py --plan 29-13` printed `SUMMARY plan=29-13 docs=6 fails=0` (exit 0). `grep -c '^status:'` is 1 on each of the six docs, and `grep -c '^## As Built$'` is 1 on both as-built-noted docs. The validator exits 0 on voice-synthesis-realism.
