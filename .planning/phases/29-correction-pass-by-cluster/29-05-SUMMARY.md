---
phase: 29-correction-pass-by-cluster
plan: 05
subsystem: research-corpus
tags: [research, chorus, tremolo, detune, pitch-shift, spectral, transient-shaper, oversampler, dsp-chorus, linkwitz-riley, juce-8.0.15]

requires:
  - phase: 29-01
    provides: "29-MANIFEST.md ownership, 29-FACT-HITS.tsv, 29-gate.py, cluster protocol P0-P12"
  - phase: 28-hub-docs
    provides: "rt-oversampler-no-chunk and the other eight rt- entries the claim-check reads against"
provides:
  - "detuning-pitch-thickening: granular and delay pitch shifters fixed (both read at the wrong speed), one-voice NaN guard, dual-delay note, oversampler chunk rule with hub link, current, stamped 8.0.15"
  - "chorus-modulation-effects: LFO gains the setPhaseOffset / getCurrentValue its users call, vibrato and BBD LFO rates applied, dsp::Chorus host block split (measured overrun), fastSin replaced, Chorus source path fixed, current, stamped 8.0.15"
  - "tremolo-amplitude-modulation: LFO rates applied in four classes, Linkwitz-Riley harmonic crossover (the Butterworth pair notched 800 Hz by 114 dB), setPhase plus stopped-transport guard, fastSine sign fixed, current, stamped 8.0.15"
  - "spectral-transient-shaper-research: as-built-noted with banner, stale_reason and an 11-row As Built (do not follow 4.2 STFT, 4.4.1 SIMD loop)"
  - "29-05-FACT-CLASS.tsv (4 rows) and link-requests-1d.md (none)"
affects: [29-24, phase-33]

actuals:
  tokens: 5840
  tasks: 3
  commits: 5
plan_head_before: 12f7227807e4e2c485d39c0cc396cb4f110714ad
plan_head_after: 4c6a9b1e96a37a25f975dd747a19ce2c409dfe35

tech-stack:
  added: []
  patterns:
    - "Claim-check runtime negative controls: each corrected DSP class is run in the harness beside the doc's original fence, and both results are recorded"
    - "Guard Malloc (DYLD_INSERT_LIBRARIES=/usr/lib/libgmalloc.dylib) turns a silent oversized-block heap overrun into a crash, so the overrun can be measured without ASan"

key-files:
  created:
    - .planning/phases/29-correction-pass-by-cluster/29-05-FACT-CLASS.tsv
    - .planning/phases/29-correction-pass-by-cluster/link-requests-1d.md
  modified:
    - research/detuning-pitch-thickening.md
    - research/chorus-modulation-effects.md
    - research/tremolo-amplitude-modulation.md
    - research/spectral-transient-shaper-research.md

key-decisions:
  - "spectral-transient-shaper-research is as-built-noted, not current: it is the pre-build plan for O-SpectralShaper (D-17 row 1), and the plugin shipped a 512-point FFT at 50% overlap on the audio thread instead of the recommended 1024 / 75% design with a processing thread"
  - "The broken 4.2 STFT and 4.4.1 SIMD loop in the as-built-noted doc are listed under 'Do not follow' in As Built, not rewritten in the body (D-25 limits body edits on a non-current doc)"
  - "dsp::Chorus oversized-block overrun is fixed in the chorus 11.1 fence with a split loop and a source-cited sentence linking rt-oversampler-no-chunk for the split pattern; no Corrected callout, because no hub entry covers dsp::Chorus"
  - "No SmoothedValue NaN trap sentence was written in the three current docs: every smoother in their snippets has a finite target (constants, LFO values or host parameters), so the trap has no path there"

patterns-established:
  - "A doc snippet whose LFO is prepared but never given a rate is a no-op effect; the claim-check treats it as a code defect and applies the rate in prepare()"

requirements-completed: [FIX-01, FIX-02, STAT-03]

coverage:
  - id: D1
    description: "detuning oversampler prose states the chunk rule with a link to rt-oversampler-no-chunk (FIX-01)"
    requirement: FIX-01
    verification:
      - kind: other
        ref: "grep -c '#rt-oversampler-no-chunk)' research/detuning-pitch-thickening.md (1); research-lint.py: the hit is info (caveat nearby)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Three audit-current docs claim-checked, corrected and stamped 8.0.15; every corrected class compiles against JUCE 8.0.15 and was run beside the original"
    requirement: FIX-02
    verification:
      - kind: other
        ref: "python3 .planning/phases/29-correction-pass-by-cluster/29-gate.py --plan 29-05 (G1-G10)"
        status: pass
      - kind: other
        ref: "scratch harness h05: detune.cpp, chorus.cpp, trem.cpp, spec.cpp compile; rt2/rt4, sv, c111_rt, mod_rt, trem_rt3, fastsin, stft_rt runs"
        status: pass
    human_judgment: false
  - id: D3
    description: "spectral-transient-shaper-research bannered as-built-noted with stale_reason and As Built"
    requirement: STAT-03
    verification:
      - kind: other
        ref: "29-gate.py --plan 29-05 (G3, G4)"
        status: pass
    human_judgment: false
  - id: D4
    description: "Every 29-FACT-HITS.tsv row for the four docs has one class row"
    requirement: FIX-02
    verification:
      - kind: other
        ref: "29-gate.py --plan 29-05 (G10)"
        status: pass
    human_judgment: false
  - id: D5
    description: "Wording of the added explanatory sentences, the spectral banner and the As Built rows"
    verification: []
    human_judgment: true
    rationale: "Whether each sentence reads clearly and the banner reason is fair to the doc is a reader judgment"

duration: 67min
completed: 2026-11-18
status: complete
---

# Phase 29 Plan 05: Cluster 1d (modulation and spectral technique docs) Summary

**The audit skimmed these four docs as current. The full claim-check found working-looking code that does not work. In the detuning doc, both pitch shifters read at the wrong speed: the granular one produced near-DC, and the delay one shifted in the wrong direction. In the chorus and tremolo docs, six effect classes never set an LFO rate, so they did nothing. The chorus doc's `LFO` lacked two methods that four of its own classes call, and the stock `dsp::Chorus` overruns its delay-time buffer on oversized host blocks (crash measured under Guard Malloc). The tremolo doc's harmonic crossover notched 800 Hz by 114 dB at depth 0. Those three docs are fixed, measured against the originals, and stamped 8.0.15. The spectral transient shaper doc is the pre-build plan for O-SpectralShaper, which shipped a different design, so it is now as-built-noted, and its As Built table marks the broken §4.2 STFT as do not follow.**

## Performance

- **Duration:** 67 min
- **Started:** 2026-11-18T22:51:30Z
- **Completed:** 2026-11-18T23:58Z
- **Tasks:** 3
- **Files modified:** 6 (4 docs, 2 new phase files)

## Accomplishments

- `detuning-pitch-thickening`:
  - §4.1 granular and §6.1 delay shifters fixed: each read position now moves at `pitchRatio`.
  - §11 `setupVoices` no longer divides 0 by 0 for one voice.
  - §6.2 dual-delay snippet gets a sentence saying it only mixes.
  - Oversampler chunk rule with hub link.
  - `plugins: [O-Detune]`, `status: current`, stamped 8.0.15.
- `chorus-modulation-effects`:
  - `LFO::setPhaseOffset` / `getCurrentValue` added.
  - Vibrato and BBD rates applied.
  - §11.1 `dsp::Chorus` host-block split, with a source and measurement sentence.
  - Linear-interpolation limitation stated.
  - O-Chorus engine pointer added.
  - `fastSin` replaced by `FastMathApproximations::sin` (error 1.1e-5).
  - JUCE Chorus source path fixed.
  - `status: current`, stamped 8.0.15.
- `tremolo-amplitude-modulation`:
  - Rates applied in the bias, optical, harmonic and auto-pan classes.
  - Linkwitz-Riley crossover in §6.3 and §10.1.
  - `TremoloLFO::setPhase` added, and the ppq lock runs only while the transport is playing.
  - `fastSine` sign corrected and its error measured (0.0011).
  - `status: current`, stamped 8.0.15.
- `spectral-transient-shaper-research`: `status: as-built-noted`, `stale_reason`, banner, and an 11-row `## As Built` with a "Do not follow" line.
- Plan gate: `SUMMARY plan=29-05 docs=4 fails=0`. The one NOTE is the planned status change.

## Task Commits

1. **Task 1: detuning-pitch-thickening end to end** - `e41ce832` (docs). Tracer gate: auto mode off, `human_verify_mode` end-of-phase, automated-only verify; re-ran it and it passed (`docs=1 fails=0`), so the plan continued.
2. **Task 2: chorus-modulation-effects** - `f99be252`; **tremolo-amplitude-modulation** - `f2eb8870` (docs)
3. **Task 3: spectral-transient-shaper-research** - `fe44589f`; **plan close (class TSV, link requests)** - `4c6a9b1e` (docs)

## Table A: Audit-row re-verification

The audit has no row for any of the four docs. They appear only in its "Current (skimmed, not line-read)" list. The P2 leads are the lint findings at plan start (`12f72278`).

| Doc | Audit row / lead | Token / hits | Verdict |
|---|---|---|---|
| detuning-pitch-thickening | Current list; lint oversampler-no-chunk (prose) :806 | `` `juce::dsp::Oversampling` for quality improvement ``: 1 hit | confirmed prose finding. Chunk rule + hub link added. "Current" refuted by the claim-check (table G) |
| chorus-modulation-effects | Current list; no pattern finding | `juce::`: 40 references | "current" refuted by the claim-check (table G); corrected, then stamped |
| tremolo-amplitude-modulation | Current list; no pattern finding | `juce::`: 44 references | "current" refuted by the claim-check (table G); corrected, then stamped |
| spectral-transient-shaper-research | Current list; no pattern finding | `juce::`: 18 references; `Project: Spectral Transient Shaper` header, §7.2 development phases | changed: a pre-build plan whose plugin shipped differently, so as-built-noted (table F) |

## Table B: Snippet compile record (D-03)

Scratch harness `h05/` lives in the session scratchpad. It has `cfg.h` (core, audio_basics, audio_processors, dsp), `stubs.h` (pure-virtual overrides) and one TU per doc. The fences were extracted from the committed doc text, so what compiled is byte-identical to the doc.

- **Build:** `clang++ -std=c++17 -DNDEBUG=1 -x objective-c++ -I ~/JUCE/modules` (`JUCE_BUILDNUMBER 15`).
- **Runtime:** the runtime tests link the h04 unity objects (`juce_core`, `juce_audio_basics`, `juce_audio_formats`, `juce_dsp`, compilation-time TU).
- **Not committed:** nothing from the harness.

Every JUCE symbol used in the four docs exists in `~/JUCE/modules` 8.0.15: `jmin`, `jmax`, `MathConstants`, `AudioProcessor`, `BusesProperties`, `AudioChannelSet`, `AudioBuffer`, `MidiBuffer`, `ScopedNoDenormals`, `SmoothedValue`, `Random`, `IIRFilter`, `IIRCoefficients`, `AudioProcessorValueTreeState`, `AudioParameterFloat`, `AudioParameterChoice`, `AudioPlayHead::PositionInfo` (`getIsPlaying`, `getPpqPosition`), `dsp::FFT`, `dsp::Oversampling`, `dsp::Chorus`, `dsp::Oscillator`, `dsp::DelayLine`, `dsp::LinkwitzRileyFilter`, `dsp::FastMathApproximations`, `dsp::WindowingFunction`, `dsp::SIMDRegister`, `dsp::ProcessorDuplicator`, `FloatVectorOperations`, `Decibels`. None was missing.

| Doc | Locating token | Fix type | Record |
|---|---|---|---|
| detune | `class GranularPitchShifter` (§4.1) | in place | compiled (8.0.15, 2026-11-18). Run: unity ratio returns the input (440 Hz, magnitude 0.500); +100 / −100 cents move a 4 kHz partial to the grain-rate comb line on the correct side (4200 / 3800 Hz). Negative control: the original output magnitude is 0.000 at every test frequency (near-DC) |
| detune | `class DelayPitchShifter` (§6.1) | in place | compiled (8.0.15, 2026-11-18). Run: +100 cents → 466 Hz, −100 → 415 Hz, +700 → 659 Hz from 440 Hz. Negative control: original +100 → 414 Hz, −100 → 465 Hz (inverted), +1200 → silence |
| detune | `class DualDelayPitchShifter` (§6.2) | none (sentence after fence) | compiled (8.0.15, 2026-11-18) |
| detune | `class PitchThickenerProcessor` (§11) | in place | compiled (8.0.15, 2026-11-18), instantiated with stubbed pure virtuals and run through `processBlock`. `setupVoices` run: one voice → detune 0, pan 0.5, pre-delay 12.5 ms. Negative control: original → NaN |
| detune | §2.2, §4.3, §5.1, §7, §8.1 `class MicroShift`, §10.1; §9.1, §12.1, §12.2 fragments in smallest context | none | compiled (8.0.15, 2026-11-18) |
| chorus | `class LFO` (§2.1) with `DecorrelatedLFO`, `StereoChorus`, `EnsembleChorus`, `ChorusProcessor` | in place | compiled (8.0.15, 2026-11-18), all instantiated. Negative control: the original fails `no member named 'setPhaseOffset' in 'LFO'` (four classes) and `no member named 'getCurrentValue'` |
| chorus | `class Vibrato` (§8.1), `class BBDModel` (§9.2) | in place | compiled (8.0.15, 2026-11-18). Run with a 1 kHz input: vibrato 937–1063 Hz, BBD 990.5–1009.5 Hz period to period. Negative control: originals 1000.0 Hz flat (no modulation) |
| chorus | `juce::dsp::Chorus<float> chorus;` (§11.1) | in place | compiled (8.0.15, 2026-11-18). Run under Guard Malloc, `prepare` at 256 then one 1024-sample block: corrected fence returns, exit 0. Negative control: the original fence crashes, exit 139 (SIGSEGV) |
| chorus | `float fastSin` (§13.2) | in place | compiled (8.0.15, 2026-11-18). Run: max error from `sin (2 pi p)` is 1.1e-5. Negative control: original max error 1.52, output range ±0.84 (it computed sin of ±1 radian, not a cycle) |
| chorus | remaining fences (delay line, allpass, Thiran, basic chorus, flanger, phaser, compander; §6.2 and §13.1 fragments) | none | compiled (8.0.15, 2026-11-18) |
| tremolo | `class HarmonicTremolo` (§6.3), `processHarmonic` (§10.1) | in place | compiled (8.0.15, 2026-11-18). Run at depth 0: 50 Hz–20 kHz within 0.02 dB. Negative controls: original Butterworth pair, 800 Hz −114 dB. An inverted-high-band variant was also tried and measured +3.0 dB at the crossover, so it was rejected |
| tremolo | `class BiasTremolo`, `OpticalTremolo`, `AutoPan` (§4.3, §5.3, §8.1) | in place | compiled (8.0.15, 2026-11-18). Run: 10 ms RMS swing bias 0.4 dB, optical 6.7 dB, harmonic 3.9 dB; auto-pan left 0.000–0.707. Negative control: originals 0.0 dB and a fixed 0.500 (no modulation) |
| tremolo | `class TremoloLFO` (§2.1) with §9.2 host sync | in place | compiled (8.0.15, 2026-11-18); §9.2 compiled as a processor member. Negative control: the original §9.2 fails `no member named 'setPhase' in 'TremoloLFO'` |
| tremolo | `float fastSine` (§11.1) | in place | compiled (8.0.15, 2026-11-18). Run: max error 0.00109, `fastSine(0.25)` = 1.0. Negative control: original `fastSine(0.25)` = −1.0 (inverted) |
| tremolo | `class TremoloProcessor` (§10.1, APVTS) and the remaining fences | none / in place (harmonic part) | compiled (8.0.15, 2026-11-18), instantiated and run through `processBlock` |
| spectral | `class STFTProcessor` (§4.2) | none (as-built-noted; As Built "Do not follow") | compiled (8.0.15, 2026-11-18). Run with an identity spectrum: output RMS 0.09 of the input, residual 78% after the best delay/gain fit |
| spectral | §4.1, §4.3, §4.4.1, §4.4.2 fragments, `class SpectralTransientDetector` (§4.5) | none | compiled (8.0.15, 2026-11-18) in the smallest context. The §4.4.1 tail overrun is from source reading (`SIMDRegister::fromRawArray` loads `size()` elements), not run |

## Table C: Finding dispositions (D-05, D-07)

| Doc | Line (start) | Rule | Severity | Disposition |
|---|---|---|---|---|
| detune | 806 | oversampler-no-chunk (prose) | warn | fixed: chunk rule + hub link (now info, "caveat nearby") |
| detune | 1, 4 | never-verified, juce-version-stale | warn | fixed by stamp |
| chorus | 1, 4 | never-verified, juce-version-stale | warn | fixed by stamp |
| tremolo | 1, 4 | never-verified, juce-version-stale | warn | fixed by stamp |
| spectral | 4, 5 | age-stale, juce-version-stale | warn | left: these are correct signals on an unstamped as-built-noted doc (D-14), and G2 allows them |
| spectral (draft) | As Built | setlatency-outside-processor | warn | avoided: the latency row's grep token was changed to `lastReportedLatency = STFTProcessor::FFT_SIZE`, so the table cell no longer quotes the call |

Info, reviewed (final tree): detune :813, the oversampler prose carrying the chunk rule.

Lint at close: 0 error and 0 warn on the three current docs. Spectral has two staleness warns, which are allowed. No suppressions.

## Table D: Fact classification (D-33)

| Path | Line (8f348be1) | Col | Type | Match | Class | Action |
|---|---|---|---|---|---|---|
| `research/detuning-pitch-thickening.md` | 4 | 16 | juce-version-frontmatter | `8.0.4` | current claim | stamped 8.0.15 by verify-freshness.py after the P5 claim-check (as of 2026-11-18) |
| `research/chorus-modulation-effects.md` | 4 | 16 | juce-version-frontmatter | `8.0.4` | current claim | stamped 8.0.15 by verify-freshness.py after the P5 claim-check (as of 2026-11-18) |
| `research/tremolo-amplitude-modulation.md` | 4 | 16 | juce-version-frontmatter | `8.0.4` | current claim | stamped 8.0.15 by verify-freshness.py after the P5 claim-check (as of 2026-11-18) |
| `research/spectral-transient-shaper-research.md` | 5 | 16 | juce-version-frontmatter | `8.0.4` | historical | kept: the doc is as-built-noted and was not stamped, so juce_version records the version it was last verified against (D-14) |

Counts: current claim 3, historical 1; total 4

## Table E: D-08 scan (gate SCAN lines)

```
SCAN latency-override grep=0 lint=0 suppressed=0 unexplained=-
SCAN setlatency-outside-processor grep=0 lint=0 suppressed=0 unexplained=-
SCAN latency-int-cast grep=0 lint=0 suppressed=0 unexplained=-
SCAN drywet-default-ctor grep=0 lint=0 suppressed=0 unexplained=-
SCAN iir-default-ctor grep=0 lint=0 suppressed=0 unexplained=-
SCAN coeffs-make-rt grep=3 lint=0 suppressed=0 unexplained=research/chorus-modulation-effects.md:803,research/chorus-modulation-effects.md:807,research/tremolo-amplitude-modulation.md:467
SCAN stock-synthesiser grep=0 lint=0 suppressed=0 unexplained=-
SCAN oversampler-no-chunk grep=1 lint=1 suppressed=0 unexplained=-
```

None of the unexplained hits is a missed finding:
- **chorus :803 / :807:** `juce::IIRCoefficients::makeLowPass` / `makeBandPass` in `BBDModel::prepare()`. These are the legacy `juce_audio_basics` coefficients, built in prepare, not in `processBlock`.
- **tremolo :467:** the §6.3 measurement sentence that names `IIRCoefficients::makeLowPass`.

## Table F: Status vs manifest

| Doc | Proposed | Actual | Note |
|---|---|---|---|
| chorus-modulation-effects | current | current | matches |
| detuning-pitch-thickening | current | current | matches |
| tremolo-amplitude-modulation | current | current | matches |
| spectral-transient-shaper-research | current | as-built-noted | changed, as Task 3 anticipated. The doc is the pre-build plan for O-SpectralShaper ("Project: Spectral Transient Shaper", §7.2 development phases, §8 recommended starting point). The plugin shipped differently: 512 points at 50% overlap, on the audio thread, ±12 dB curves (D-17 row 1). Its §4.2 STFT does not reconstruct (measured). The gate printed `NOTE status-changed ... current -> as-built-noted` |

## Table G: Audit misses (D-12, claim-check findings in docs the audit called current)

| Doc | Finding | Action |
|---|---|---|
| detune §4.1 | `grainPhases[g] += pitchRatio` advanced the grain delay by the ratio, so each read position moved at `1 − ratio` (near-stationary): output magnitude 0.000 | delay advances by `1 − pitchRatio`; the read position moves at `pitchRatio` (measured) |
| detune §6.1 | `readSpeed = 1 − (pitchRatio − 1)` shifted pitch the opposite way (+100 cents → 414 Hz) and went silent at an octave | `readSpeed = pitchRatio` (measured 466 / 415 / 659 Hz) |
| detune §6.2 | `DualDelayPitchShifter` never advances `crossfadePos`, and both lines start together, so it returns `delay1` alone | plain sentence after the fence; code unchanged (new code would be needed) |
| detune §11 | `setupVoices` computed `v / (count − 1)`: NaN pan, detune and pre-delay for one voice | one voice sits in the centre (measured) |
| chorus §2.1 | `LFO` had no `setPhaseOffset` / `getCurrentValue`; §2.2, §4.2, §5.1 and §12.1 call them and did not compile | both methods added |
| chorus §8.1, §9.2 | `Vibrato` had a `rate` member it never applied; `BBDModel` never prepared or rated its LFO; neither modulated | rate applied in `prepare()` (measured) |
| chorus §11.1 | whole host block passed to `dsp::Chorus::process`. `Chorus::prepare` sizes its delay-time buffer to `maximumBlockSize`, and `process` checks a longer block with `jassert` only | split loop, plus a sentence citing `juce_Chorus.h` and the Guard Malloc measurement, with a link to rt-oversampler-no-chunk for the pattern |
| chorus §11.2 | limitation list omitted that `dsp::Chorus` uses linear delay interpolation, which the doc's own §13.3 calls a chorus pitfall | limitation added (from `juce_Chorus.h`) |
| chorus §13.2 | `fastSin` was a Taylor sin of ±1 radian labelled Bhaskara "~0.1%": max error 1.52 against a sine cycle | `FastMathApproximations::sin` over −pi..pi, measured error 1.1e-5 |
| chorus §14 | `juce_dsp/processors/juce_Chorus.h`; 8.0.15 has `juce_dsp/widgets/juce_Chorus.h` | path fixed |
| tremolo §4.3, §5.3, §6.3, §8.1 | four classes prepared a `TremoloLFO` without a rate: no modulation | public `rateHz` applied in `prepare()` (measured) |
| tremolo §6.3, §10.1 | `IIRCoefficients::makeLowPass` + `makeHighPass` at 800 Hz, added: −114 dB at 800 Hz with depth 0 | `juce::dsp::LinkwitzRileyFilter` split, flat within 0.02 dB (measured) |
| tremolo §9.2 | called `lfo.setPhase`, which `TremoloLFO` lacked. The ppq lock also ran with the transport stopped, so a host repeating one position would restart the LFO every block | `setPhase` added; lock runs only while `getIsPlaying()` |
| tremolo §11.1 | `fastSine` returned −sin (sign inverted against the LFO it would replace); "~0.06%" not supported (measured 0.11%) | argument `1 − 2·phase`; comment states the measured 0.0011 |
| spectral §4.2 | `STFTProcessor` frames are circularly shifted, and its output FIFO never shifts: no reconstruction (RMS 0.09, 78% residual) | As Built "Do not follow", pointer to the shipped engine (D-25: no body rewrite) |
| spectral §4.4.1 | SIMD loop has no tail and reads and writes past `numSamples` | As Built "Do not follow" |

Not changed (illustrative, bounded by D-11):
- chorus `LFO` random shape and `SmoothedRandomLFO` call `juce::Random::getSystemRandom()` on the audio thread.
- chorus `ModulationDelayLine::readCubic` reads one stale sample for delays under about 2 samples.
- chorus §3.3 calls D > 0.5 a stability bound for the first-order Thiran coefficient.
- detune §10.1 and §7.2 divide by `totalVoices − 1`.
- spectral §4.5 band setup gives empty low bands at 1024 points. A 0/0 there touches no bins.
- tremolo §5.2 table wording about rise and fall.

## Table H: Memory-vs-source disagreements and open plugin defects

| Item | Source of truth | Note |
|---|---|---|
| `dsp::Chorus` oversized host block, 5 plugins | `git grep -n 'chorus.process' -- plugins` + `modules/juce_dsp/widgets/juce_Chorus.h` (`Chorus::prepare`, `Chorus::process`) | **Open plugin defect for /improve.** O-Bells, O-Formant, O-IntonationPad, O-Lyrica and O-Wind declare `juce::dsp::Chorus<float> chorus` and pass the whole host buffer to `chorus.process`. O-IntonationPad splits only its filter stage. A host block longer than the prepared size overruns the chorus delay-time buffer. Reproduced on the JUCE widget in the harness, not in the plugins. No hub entry or memory slug covers it yet: a Phase 33 hub candidate next to rt-oversampler-no-chunk |
| O-SpectralShaper Lookahead | `plugins/O-SpectralShaper/CHANGELOG.md` 1.3.2 Known Limitations; `PluginProcessor.cpp` (grep `remains a deferred no-op`) | inert since 1.3.2; it only adds latency. Recorded as the As Built open item, not new |

No memory slug disagreed with source in this cluster.

## Table I: Link requests

0. `link-requests-1d.md` reads "No link requests."

## Table J: Traps written or not written

| Doc | Trap | Written | Where | Evidence |
|---|---|---|---|---|
| detuning-pitch-thickening | rt-oversampler-no-chunk (prose, P4) | yes | §13 JUCE Resources bullet | hub link |
| chorus-modulation-effects | `dsp::Chorus` oversized host block | fence corrected under P5, with a source + measurement sentence; no P7 trap entry | §11.1 | `juce_Chorus.h` source, harness Guard Malloc run. Not written as a trap entry because there is no memory slug and no shipped fix (P7). Hub candidate for Phase 33 |
| detune, chorus, tremolo | rt-smoothedvalue-reset-nan | no | n/a | every smoother in the snippets has a finite target, so the trap has no path here; not named by the plan |
| all four | other rt- entries (latency, DryWetMixer, IIR::Filter default ctor, Coefficients::make*, stock Synthesiser) | no | n/a | no fence uses those APIs. `juce::IIRFilter` (audio_basics) and `LinkwitzRileyFilter` are not `dsp::IIR::Filter` |
| chorus / tremolo | LFO state reset on preset load, per-sample SmoothedValue misuse, DelayLine sizing, processBlock allocation (plan watch list) | no defect found | n/a | no snippet loads state. The smoothers are advanced once per sample as intended. Every delay buffer covers its max delay plus the cubic guard. Allocation happens only in `prepare()` |

## Files Created/Modified

- `research/detuning-pitch-thickening.md`: shifter speeds, one-voice guard, dual-delay note, chunk rule, plugins, current + stamp
- `research/chorus-modulation-effects.md`: LFO methods, vibrato/BBD rates, dsp::Chorus split and limitation, O-Chorus pointer, fastSin, source path, plugins, current + stamp
- `research/tremolo-amplitude-modulation.md`: LFO rates, Linkwitz-Riley crossover, setPhase + playing guard, fastSine, plugins, current + stamp
- `research/spectral-transient-shaper-research.md`: plugins, as-built-noted, stale_reason, banner, As Built
- `.planning/phases/29-correction-pass-by-cluster/29-05-FACT-CLASS.tsv`: D-33 rows
- `.planning/phases/29-correction-pass-by-cluster/link-requests-1d.md`: none

## Decisions Made

- Each "Current" doc got the full P5 claim-check, and every defect found was measured against the original fence before the fix was written (D-12).
- **Harmonic crossover:** Linkwitz-Riley replaced the Butterworth pair (D-01 rung 1, the smallest change that is correct). The one-line alternative, inverting the high band, measured +3 dB at the crossover.
- **Plugins field:** each of the four docs names itself research for one plugin, so each gets `plugins:` (D-15).
- **Spectral doc:** it keeps `juce_version` 8.0.4 and `last_verified` 2026-02-06, because it is not stamped as non-current (D-14), so its fact row is `historical`.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Claim-check defects in docs the audit called current (table G)**
- **Found during:** Tasks 1-3 (P5 claim-check)
- **Issue:** 16 defects, listed in table G:
  - pitch shifters reading at the wrong speed
  - LFOs never given a rate
  - methods missing from an LFO class, so four fences did not compile
  - a crossover notching its own crossover frequency
  - inverted or mislabelled sine approximations
  - a stale JUCE path
  - a `dsp::Chorus` heap overrun on oversized blocks
- **Fix:** Minimal in-place edits, each verified at runtime against the original. No Corrected callout, because no hub anchor covers any of them. In the as-built-noted doc, As Built "Do not follow" entries instead of body rewrites.
- **Files modified:** the four docs
- **Committed in:** e41ce832, f99be252, f2eb8870, fe44589f

---

**Total deviations:** 1 auto-fix class (Rule 1). **Impact:** this was the work the plan asked for (D-12 audit misses). Every edit stayed inside the plan's six manifest files.

## Issues Encountered

- **zsh word splitting:** the shell did not split a linker-object variable, so link commands use `${=VAR}` (harness only).
- **First test of the fixed granular shifter:** with a 440 Hz sine it looked unshifted. Analysis showed this is the 4-grain comb structure (lines at f + k·100 Hz with 40 ms grains), not a bug. The test moved to 4 kHz and 8 kHz partials, which land on the correct side.
- **Hook rewrites:** the PostToolUse hook rewrote `.claude/resource-index.json` on each doc edit. It was left unstaged for the orchestrator (D-41).

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

Cluster 1d is complete, and 29-24 can merge this class table and the empty link-request file. One open plugin defect goes to `/improve`: the `dsp::Chorus` oversized-block overrun in O-Bells, O-Formant, O-IntonationPad, O-Lyrica and O-Wind (table H). It is also a Phase 33 hub candidate.

---
*Phase: 29-correction-pass-by-cluster*
*Completed: 2026-11-18*

## Self-Check: PASSED

All 6 key files exist. Commits e41ce832, f99be252, f2eb8870, fe44589f and 4c6a9b1e are ancestors of HEAD. `29-gate.py --plan 29-05` printed `SUMMARY plan=29-05 docs=4 fails=0` (exit 0).
