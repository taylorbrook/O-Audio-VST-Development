---
phase: 29-correction-pass-by-cluster
plan: 03
subsystem: research-corpus
tags: [research, latency, oversampling, drywetmixer, iir, coefficients, eq, dynamics, delay, juce-8.0.15]

requires:
  - phase: 29-01
    provides: "29-MANIFEST.md ownership, 29-FACT-HITS.tsv, 29-gate.py, narrowed WR-05/WR-06 caveats"
  - phase: 28-hub-docs
    provides: "rt-setlatency-outside-processor, rt-latency-int-cast, rt-oversampler-no-chunk, rt-drywet-default-ctor, rt-iir-default-ctor, rt-latency-override, rt-coeffs-make-rt hub entries and their compiled Right snippets"
provides:
  - "dynamics-processing-compression-limiting corrected (processor reports latency, roundToInt of the fractional oversampler latency, chunked processSamplesUp), status current, stamped 8.0.15"
  - "delay-effects-comprehensive-guide corrected (sized DryWetMixers, seeded per-channel IIR filters, no getLatencySamples override), status current, stamped 8.0.15"
  - "parametric-eq-filter-design corrected (ArrayCoefficients assigned in place to ProcessorDuplicator::state) with the D-30 biquad family-switch trap entry, status current, stamped 8.0.15"
  - "29-03-FACT-CLASS.tsv (3 rows) and link-requests-1b.md (none)"
affects: [29-24, phase-33]

actuals:
  tokens: 5205
  tasks: 3
  commits: 4
plan_head_before: fa11da1de1ff1249bcbad3e58da91bed22a72e9f
plan_head_after: f945e5535fa1a8b0bcf7d9c3b7cd8b1d39a3d0f0

tech-stack:
  added: []
  patterns:
    - "A fence that fixes several traps carries one Corrected callout per anchor, separated by a lone `>` line, with no blank line before the fence"
    - "Corrected oversampler helpers expose the fractional latency through a float getter; only the AudioProcessor rounds it (juce::roundToInt) and calls setLatencySamples"
    - "ProcessorDuplicator coefficient updates assign ArrayCoefficients::make* results to `*dup.state` (the default Coefficients is already second-order, so no seeding is needed there)"

key-files:
  created:
    - .planning/phases/29-correction-pass-by-cluster/29-03-FACT-CLASS.tsv
    - .planning/phases/29-correction-pass-by-cluster/link-requests-1b.md
  modified:
    - research/dynamics-processing-compression-limiting.md
    - research/delay-effects-comprehensive-guide.md
    - research/parametric-eq-filter-design.md

key-decisions:
  - "dynamics 11.2 rounds with juce::roundToInt instead of the hub's (int) std::round, so the plan's grep for 'setLatencySamples((int)' reads 0 and no cast sits on the latency line"
  - "delay 16.3 reports only compensable latency (0 for a plain delay): the old override summed the echo time, which is the effect and not latency, and called a DryWetMixer::getLatencyInSamples that does not exist"
  - "The D-30 trap entry sits in parametric-eq 13.1 (Coefficient Update Smoothing), the only section that discusses clicks on filter changes; the doc has no filter-type or bypass section"

patterns-established:
  - "Claim-check compile negatives: the original line is compiled once in the scratch harness to prove the defect before it is replaced"

requirements-completed: [FIX-01, FIX-02, STAT-03]

coverage:
  - id: D1
    description: "Three needs-fix effect docs corrected under Corrected callouts linking seven rt- anchors; corrected fences compile against JUCE 8.0.15"
    requirement: FIX-01
    verification:
      - kind: other
        ref: "python3 .planning/phases/29-correction-pass-by-cluster/29-gate.py --plan 29-03"
        status: pass
      - kind: other
        ref: "clang++ -std=c++17 -DNDEBUG -x objective-c++ -I ~/JUCE/modules -c (scratch harness dyn.cpp, delay2.cpp, eq.cpp)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Every 29-FACT-HITS.tsv row for the three docs has one class row"
    requirement: FIX-02
    verification:
      - kind: other
        ref: "29-gate.py --plan 29-03 (G10)"
        status: pass
    human_judgment: false
  - id: D3
    description: "All three docs validate (frontmatter, lint 0 error / 0 warn), status current, stamped 8.0.15"
    requirement: STAT-03
    verification:
      - kind: other
        ref: "29-gate.py --plan 29-03 (G1, G2, G3, G5-G9)"
        status: pass
    human_judgment: false
  - id: D4
    description: "D-30 biquad family-switch / near-Nyquist park trap entry in parametric-eq-filter-design"
    verification:
      - kind: other
        ref: "grep -c pattern_biquad_family_switch_and_near_nyquist_park_click research/parametric-eq-filter-design.md (1)"
        status: pass
    human_judgment: true
    rationale: "Whether the entry's wording fairly states the rule without copying the memory file is a reader judgment"

duration: 12min
completed: 2026-11-18
status: complete
---

# Phase 29 Plan 03: Cluster 1b (effects / dynamics / filters) Summary

**Three needs-fix effect docs now match the hub Right blocks: the dynamics limiter returns its fractional oversampler latency for the processor to round, and it oversamples in chunks of the prepared size. The delay guide sizes every DryWetMixer, seeds one IIR filter per channel and has no latency override. The parametric EQ assigns `ArrayCoefficients` in place and carries the biquad family-switch trap. All three compile against JUCE 8.0.15 and are stamped current.**

## Performance

- **Duration:** 12 min
- **Started:** 2026-11-18T22:26:49Z
- **Completed:** 2026-11-18T22:38Z
- **Tasks:** 3
- **Files modified:** 5 (3 docs, 2 new phase files)

## Accomplishments

- `dynamics-processing-compression-limiting`: 9.1 and 11.2 fixed for all three latency/oversampler traps, plus four claim-check fixes. Now `status: current`, stamped 8.0.15.
- `delay-effects-comprehensive-guide`: 3 DryWetMixers sized, 4 filter members seeded (two now per-channel arrays), override replaced. `stale_reason` dropped, `status: current`, stamped 8.0.15.
- `parametric-eq-filter-design`: 9 audio-thread `Coefficients::make*` assignments replaced and two non-compiling constructs fixed. Added two seeding sentences and the D-30 trap entry. `status: current`, stamped 8.0.15.
- Plan gate: `SUMMARY plan=29-03 docs=3 fails=0`, no NOTE lines.

## Task Commits

1. **Task 1: dynamics-processing-compression-limiting end to end** - `766eca1b` (docs)
2. **Task 2: delay-effects-comprehensive-guide** - `fa2f366f` (docs)
3. **Task 3: parametric-eq-filter-design** - `6ec025e8` (docs); **plan close (class TSV, link requests)** - `f945e553` (docs)

## Table A: Audit-row re-verification

Located by token at plan start (`fa11da1d`). Line numbers are leads only.

| Doc | Audit row | Token / hits | Verdict |
|---|---|---|---|
| dynamics-processing-compression-limiting | `setLatencySamples` from non-AudioProcessor `TruePeakLimiter::prepare` :819 | `setLatencySamples((int)oversampler.getLatencyInSamples())`: 1 hit (820), inside `class TruePeakLimiter` (no base class) | confirmed |
| dynamics-processing-compression-limiting | `(int)` cast truncates fractional oversampler latency | same line, 1 hit (820) | confirmed |
| dynamics-processing-compression-limiting | (lead, not an audit row) `setLatencySamples(delaySamples)` | 1 hit (623), inside `class LookAheadCompressor` (a helper) | confirmed as a second helper call; corrected the same way |
| delay-effects-comprehensive-guide | `getLatencySamples() const override` :1327 | 1 hit (1327) | confirmed |
| delay-effects-comprehensive-guide | default `DryWetMixer` :1097/:1161/:1207 | `DryWetMixer<float> (dryWetMixer\|mixer);`: 3 hits (1097, 1161, 1207) | confirmed |
| delay-effects-comprehensive-guide | default-ctor `IIR::Filter` :423/:1098/:1205 | `IIR::Filter<float> ` members: 4 hits (423, 1098, 1205, 1206) | changed: 4 declarations, not 3 (`headBumpFilter` at 1206 also) |
| parametric-eq-filter-design | `*coeffs = *Coefficients::make*()` :692-704, :808-826 | `Coefficients<float>::make`: 9 hits (693, 697, 701, 705; 809, 814, 821, 827, 832) | confirmed (range 2 ends at 832, not 826) |
| parametric-eq-filter-design | no biquad family-switch click / near-Nyquist LP trap | grep `family\|bypass\|park`: 0 hits | confirmed; entry written (table J) |

## Table B: Snippet compile record (D-03)

Scratch harness `h03/` in the session scratchpad. It has `cfg.h` plus one TU per doc, built with `clang++ -std=c++17 -DNDEBUG -x objective-c++ -I ~/JUCE/modules -c` into `bin/`; `~/JUCE` reports `JUCE_BUILDNUMBER 15`. The delay and EQ TUs were generated from the committed doc text, so the fences compiled are byte-identical to the doc. Nothing from the harness is committed.

| Doc | Locating token | Fix type | Record |
|---|---|---|---|
| dynamics | `class LookAheadCompressor   // helper` + `class LookAheadProcessor` (9.1) | in place | compiled (8.0.15, 2026-11-18), with stub `EnvelopeDetector` / `GainComputer` (the doc's own types) |
| dynamics | `class TruePeakLimiter   // helper` + `class LimiterProcessor` (11.2) | in place | compiled (8.0.15, 2026-11-18) |
| dynamics | `buffer.getWritePointer(0)[sample] *= gainReduction;` (8.1) | in place (claim-check) | compiled (8.0.15, 2026-11-18); negative control: original `buffer.getSample(0, sample) *= ...` fails `expression is not assignable` |
| dynamics | `lowCrossover.processSample(ch, in[i], lowSplit, midHigh);` (10.2) | in place (claim-check) | compiled (8.0.15, 2026-11-18) |
| dynamics | `dryBuffer.makeCopyOf(buffer, true);` (12) | in place (claim-check) | compiled (8.0.15, 2026-11-18) |
| dynamics | `auto abs = Register::abs(samples);   // abs() is static` (15.1) | in place (claim-check) | compiled (8.0.15, 2026-11-18); negative control: original `samples.abs()` fails `too few arguments to function call` |
| delay | `// Anti-aliasing filter (models BBD clock filter); seeded in prepare()` (7.3) | in place | compiled (8.0.15, 2026-11-18), with stubs for the doc's undeclared `compress` / `expand` / `delaySamples` / `noiseAmount` |
| delay | `juce::dsp::DryWetMixer<float> dryWetMixer { maxWetLatency };` (15.1, whole class) | in place | compiled (8.0.15, 2026-11-18) |
| delay | `juce::dsp::DryWetMixer<float> mixer { 4096 };` (15.2, whole class) | in place | compiled (8.0.15, 2026-11-18) |
| delay | `std::array<juce::dsp::IIR::Filter<float>, 2> lowpassFilters;` (15.3, whole class) | in place | compiled (8.0.15, 2026-11-18) |
| delay | `class DelayProcessor : public juce::AudioProcessor {` (16.3) | in place | compiled (8.0.15, 2026-11-18); negative control: `mixer.getLatencyInSamples()` fails `no member named 'getLatencyInSamples' in 'juce::dsp::DryWetMixer<float>'` |
| parametric-eq | `*filters[0].state = ArrayCoeffs::makeLowShelf(` (11.1, whole class, instantiated and `prepare`d in `main`) | in place | compiled (8.0.15, 2026-11-18); negative control: original `*filters[0].coefficients = ...` fails `no member named 'coefficients' in 'juce::dsp::ProcessorDuplicator<...>'` |
| parametric-eq | `using ArrayCoeffs = juce::dsp::IIR::ArrayCoefficients<float>;` in `updateAllBands()` (12.1, whole class) | in place | compiled (8.0.15, 2026-11-18) |
| parametric-eq | `(double) c[1] * ejw` (12.2) | in place (claim-check) | compiled (8.0.15, 2026-11-18); negative control: original `c[1] * ejw` fails `invalid operands to binary expression ('float' and 'std::complex<double>')` |
| parametric-eq | `void updateCoefficientsSmoothed(` (13.1, unchanged) | none | compiled (8.0.15, 2026-11-18) as part of the claim-check |

## Table C: Finding dispositions (D-05, D-07)

| Doc | Line (start) | Rule | Severity | Disposition |
|---|---|---|---|---|
| dynamics | 24 | banner-mismatch | error | fixed: status `current`, no banner needed |
| dynamics | 623 | setlatency-outside-processor | warn | fixed in place: helper getter + `LookAheadProcessor`, callout (rt-setlatency-outside-processor) |
| dynamics | 820 | latency-int-cast | warn | fixed in place: float getter, `juce::roundToInt` in the processor, callout (rt-latency-int-cast) |
| dynamics | 820 | setlatency-outside-processor | warn | fixed in place: `LimiterProcessor` reports it, callout (rt-setlatency-outside-processor) |
| dynamics | 826 | oversampler-no-chunk | warn | fixed in place: `jmin` chunk loop, `maxBlock` floored at 1, member default 512, callout (rt-oversampler-no-chunk) |
| dynamics | 1223 | oversampler-no-chunk (prose) | warn | fixed: chunk rule + hub link added to the JUCE Resources bullet |
| dynamics | 1, 4 | never-verified, juce-version-stale | warn | fixed by stamp |
| delay | 25 | banner-mismatch | error | fixed: status `current` |
| delay | 423 | iir-default-ctor | warn | fixed in place: `prepare()` seeds before `prepare()`, callout |
| delay | 1097, 1161, 1207 | drywet-default-ctor | error | fixed in place: sized constructor, callout each fence |
| delay | 1098, 1205, 1206 | iir-default-ctor | warn | fixed in place: per-channel arrays seeded with `ArrayCoefficients` before `prepare()`, callout each fence |
| delay | 1327 | latency-override | error | fixed in place: `setLatencySamples` in `prepareToPlay()`, callout (rt-latency-override) |
| delay | 4, 5 | age-stale, juce-version-stale | warn | fixed by stamp |
| parametric-eq | 24 | banner-mismatch | error | fixed: status `current` |
| parametric-eq | 42, 992 | iir-default-ctor (prose) | warn | fixed: P4 seeding sentence + rt-iir-default-ctor link |
| parametric-eq | 693, 697, 701, 705 | coeffs-make-rt | warn | fixed in place: `ArrayCoefficients` into `state`, one callout |
| parametric-eq | 809, 814, 821, 827, 832 | coeffs-make-rt | warn | fixed in place: `ArrayCoefficients` into `state`, one callout |
| parametric-eq | 1, 4 | never-verified, juce-version-stale | warn | fixed by stamp |

Info, reviewed (start tree): dynamics:1181, `setLatencySamples(lookAheadSamples)` in the 15.3 `prepareToPlay()` override ("caveat nearby"). Correct in context, no edit.

Info, reviewed (final tree):
- dynamics :657 and :892: corrected calls inside `AudioProcessor` subclasses.
- dynamics :853: `processSamplesUp` inside the chunk loop.
- dynamics :1231: the 15.3 call above.
- dynamics :1273: oversampler prose with the chunk rule.
- delay :423, :1110, :1224, :1225: seeded filters under rt-iir-default-ctor callouts.
- delay :1355: the corrected `setLatencySamples` call.
- parametric-eq :43, :1006: prose carrying the seeding sentence.

Lint at close: 0 error, 0 warn across the three docs; 0 suppressions.

## Table D: Fact classification (D-33)

| Path | Line (8f348be1) | Col | Type | Match | Class | Action |
|---|---|---|---|---|---|---|
| `research/delay-effects-comprehensive-guide.md` | 5 | 16 | juce-version-frontmatter | `8.0.4` | current claim | stamped 8.0.15 by verify-freshness.py after the P5 claim-check (as of 2026-11-18) |
| `research/dynamics-processing-compression-limiting.md` | 4 | 16 | juce-version-frontmatter | `8.0.4` | current claim | stamped 8.0.15 by verify-freshness.py after the P5 claim-check (as of 2026-11-18) |
| `research/parametric-eq-filter-design.md` | 4 | 16 | juce-version-frontmatter | `8.0.4` | current claim | stamped 8.0.15 by verify-freshness.py after the P5 claim-check (as of 2026-11-18) |

Counts: current claim 3; total 3

## Table E: D-08 scan (gate SCAN lines)

```
SCAN latency-override grep=3 lint=0 suppressed=0 unexplained=research/delay-effects-comprehensive-guide.md:1346,research/delay-effects-comprehensive-guide.md:1355,research/dynamics-processing-compression-limiting.md:666
SCAN setlatency-outside-processor grep=7 lint=4 suppressed=0 unexplained=research/dynamics-processing-compression-limiting.md:613,research/dynamics-processing-compression-limiting.md:666,research/dynamics-processing-compression-limiting.md:829
SCAN latency-int-cast grep=2 lint=0 suppressed=0 unexplained=research/dynamics-processing-compression-limiting.md:842,research/dynamics-processing-compression-limiting.md:893
SCAN drywet-default-ctor grep=5 lint=0 suppressed=0 unexplained=research/delay-effects-comprehensive-guide.md:1109,research/delay-effects-comprehensive-guide.md:1176,research/delay-effects-comprehensive-guide.md:1226,research/delay-effects-comprehensive-guide.md:1346,research/delay-effects-comprehensive-guide.md:1354
SCAN iir-default-ctor grep=11 lint=6 suppressed=0 unexplained=research/delay-effects-comprehensive-guide.md:1223,research/parametric-eq-filter-design.md:670,research/parametric-eq-filter-design.md:725,research/parametric-eq-filter-design.md:805,research/parametric-eq-filter-design.md:920
SCAN coeffs-make-rt grep=6 lint=0 suppressed=0 unexplained=research/delay-effects-comprehensive-guide.md:434,research/delay-effects-comprehensive-guide.md:1130,research/dynamics-processing-compression-limiting.md:574,research/dynamics-processing-compression-limiting.md:586,research/parametric-eq-filter-design.md:672,research/parametric-eq-filter-design.md:756
SCAN stock-synthesiser grep=0 lint=0 suppressed=0 unexplained=-
SCAN oversampler-no-chunk grep=3 lint=2 suppressed=0 unexplained=research/dynamics-processing-compression-limiting.md:873
```

None of the unexplained hits is a missed finding. Each one is a correct mention:

- Callout lines, which pattern rules never match by design:
  - delay :1346
  - dynamics :613, :829
  - parametric-eq :672, :756
- delay :1355: the comment `the host reads getLatencySamples()`. The call on that line is the lint's info finding.
- dynamics :666: the existing note "`getLatencySamples()` is non-virtual. Use `setLatencySamples()` in `prepareToPlay()`". Both names have empty parens.
- dynamics :842: the helper's `float getLatencyInSamples() const noexcept` getter, which has no cast.
- dynamics :893: `setLatencySamples(juce::roundToInt(limiter.getLatencyInSamples()))`, which rounds and does not cast.
- delay :1109, :1176, :1226: sized `DryWetMixer` declarations. delay :1354: the comment "DryWetMixer adds none".
- Filter mentions that are not default-constructed members:
  - delay :1223: the comment "IIR::Filter is mono".
  - parametric-eq :670: a heading.
  - parametric-eq :725, :805: `ProcessorDuplicator` template arguments. Its default `Coefficients` assigns six values, so the order is 2 from construction.
  - parametric-eq :920: a function parameter reference.
- `ArrayCoefficients::make*`, which the rule exempts:
  - delay :434, :1130
  - dynamics :574, :586: legacy `juce::IIRCoefficients::makeHighPass`, a value type
- dynamics :873: the `Oversampling` member declaration, not a `processSamplesUp` call.

## Table F: Status vs manifest

| Doc | Proposed | Actual | Note |
|---|---|---|---|
| delay-effects-comprehensive-guide | current | current | matches |
| dynamics-processing-compression-limiting | current | current | matches |
| parametric-eq-filter-design | current | current | matches |

The gate printed no `NOTE status-changed` line.

## Table G: Audit misses (D-12, claim-check findings outside the audit rows)

| Doc | Finding | Action |
|---|---|---|
| dynamics 8.1 | `buffer.getSample(ch, sample) *= gainReduction;` does not compile (`getSample` returns by value) | write through `getWritePointer(ch)[sample]` |
| dynamics 10.2 | `LinkwitzRileyFilter::process(context)` returns only the type set with `setType()` (default low-pass); the comment claimed it "splits into LP and HP simultaneously". Mid and high bands came out wrong. `auto tempMidHigh = input;` also copied an `AudioBuffer` (heap) per call | per-sample `processSample(ch, in, low, high)` two-way split, plus a low-band allpass at the high crossover so the three bands stay in phase; no buffer copy |
| dynamics 12 | `juce::AudioBuffer<float> dryBuffer; dryBuffer.makeCopyOf(buffer);` allocated per block | member buffer, `makeCopyOf(buffer, true)`, comment says it is sized in `prepareToPlay()` |
| dynamics 15.1 | `samples.abs()` does not compile (`SIMDRegister::abs` is static); `fromRawArray` / `copyToRawArray` jassert SIMD alignment, which host buffers do not guarantee; the tail was skipped | static `Register::abs(samples)`, scalar head until aligned, scalar tail |
| delay 15.1 / 15.3 | one mono `IIR::Filter` shared by both channels (state crosses channels); 15.1 also advanced `smoothedDelay` once per channel-sample | `std::array` of two filters indexed by channel; 15.1 loops samples outside channels so the delay advances once per sample |
| delay 16.3 | the latency sum added the echo time (`delayLine.getDelay()`), which is the effect, not compensable latency; it also called `DryWetMixer::getLatencyInSamples()`, which does not exist in 8.0.15 | reports only extra stage latency (0 for a plain delay) via `setLatencySamples` |
| parametric-eq 11.1 | `filters[n].coefficients` does not compile: the member of `ProcessorDuplicator` is `state` | fixed together with the coeffs-make-rt correction |
| parametric-eq 12.2 | `c[1] * ejw` (float times `std::complex<double>`) does not compile | operands cast to double |

Not changed (illustrative, no hub trap, bounded by D-11):
- delay ping-pong 5.3 and 15.2 `delayTimeSamples` is never initialised.
- delay BBD 7.3 uses undeclared helpers.
- dynamics 9.1 divides by zero for a 0 ms look-ahead.
- parametric-eq 3.2 hand-written SVF damping naming.

## Table H: Memory-vs-source disagreements and open plugin defects

| Item | Source of truth | Note |
|---|---|---|
| `pattern_biquad_family_switch_and_near_nyquist_park_click` names "O-SimpleReverb v1.11.0" | `PLUGINS.md` and `plugins/O-simpleReverb/` | Memory spells the plugin `O-SimpleReverb`; the repo name is `O-simpleReverb` (3.0.1, installed). The trap entry cites the repo path. Memory correction is Phase 33 (EDGE-02). |
| O-simpleReverb tone stage | `plugins/O-simpleReverb/Source/PluginProcessor.h` (grep `warmFilter`) | Source agrees with the memory rule: `StateVariableTPTFilter` low-pass into an always-on shelf; the header comment states why. |

No open plugin defect found. dynamics :966 names O-Comp and O-MultiBandCompressor as custom compressors. Checked against source: neither uses `juce::dsp::Compressor`. O-MultiBandCompressor has its own `CrossoverNetwork.h` and does not use `LinkwitzRileyFilter`.

## Table I: Link requests

0. `link-requests-1b.md` reads "No link requests."

## Table J: Traps written or not written

| Doc | Trap | Written | Where | Evidence |
|---|---|---|---|---|
| parametric-eq-filter-design | biquad family switch / near-Nyquist low-pass park click (D-30) | yes | 13.1 Coefficient Update Smoothing. The doc has no filter-type or bypass section; this is where it discusses clicks on coefficient changes | memory `pattern_biquad_family_switch_and_near_nyquist_park_click`; `plugins/O-simpleReverb/Source/PluginProcessor.h` (grep `warmFilter`) |
| parametric-eq-filter-design | rt-iir-default-ctor (prose, P4) | yes | Executive Summary bullet and Software References bullet | hub link |
| dynamics-processing-compression-limiting | rt-oversampler-no-chunk (prose, P4) | yes | JUCE Resources bullet | hub link |

## Files Created/Modified

- `research/dynamics-processing-compression-limiting.md` - latency/oversampler fixes, claim-check fixes, current + stamp
- `research/delay-effects-comprehensive-guide.md` - mixer/filter/latency fixes, claim-check fixes, current + stamp
- `research/parametric-eq-filter-design.md` - coefficient fixes, claim-check fixes, D-30 trap entry, current + stamp
- `.planning/phases/29-correction-pass-by-cluster/29-03-FACT-CLASS.tsv` - D-33 rows
- `.planning/phases/29-correction-pass-by-cluster/link-requests-1b.md` - none

## Decisions Made

- Fences that fix several traps carry stacked callouts, one per anchor: dynamics 11.2 has 3, delay 15.1 and 15.3 have 2 each. Each fence that fixes one trap carries one callout.
- `juce::roundToInt` rounds the limiter latency. It is the hub's round form, and no cast sits on the reported latency line.
- Delay 15.1 / 15.3 filters became per-channel arrays rather than `ProcessorDuplicator`. That keeps the per-sample loops as written and only changes the declarations and the index.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Claim-check defects outside the audit rows (table G)**
- **Found during:** Tasks 1-3 (P5 claim-check)
- **Issue:** three snippets did not compile (`getSample() *=`, `SIMDRegister::abs`, `float * std::complex<double>`). Other snippets misused an API: Linkwitz-Riley `process()`, a shared mono filter, `ProcessorDuplicator::coefficients`. Two allocated per block, and the delay latency sum reported the echo time and called a getter that does not exist.
- **Fix:** minimal in-place edits, each compiled in the harness, with negative controls for the non-compiling originals. No callout, because no hub anchor covers them, except where the fix rides on a callout fence (16.3, 11.1).
- **Files modified:** the three docs
- **Committed in:** 766eca1b, fa2f366f, 6ec025e8

---

**Total deviations:** 1 auto-fix class (Rule 1). **Impact:** needed for an honest `current` stamp; no edit outside the plan's five files.

## Issues Encountered

None. The PostToolUse hook rewrote `.claude/resource-index.json` on each doc edit. It was left unstaged for the orchestrator (D-41).

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

Cluster 1b is complete, and 29-24 can merge this class table and link-request file. There are no open plugin items. One memory spelling drift (`O-SimpleReverb` vs `O-simpleReverb`) goes to Phase 33.

---
*Phase: 29-correction-pass-by-cluster*
*Completed: 2026-11-18*

## Self-Check: PASSED

All 5 key files exist; commits 766eca1b, fa2f366f, 6ec025e8, f945e553 are ancestors of HEAD; `29-gate.py --plan 29-03` printed `SUMMARY plan=29-03 docs=3 fails=0` (exit 0).
