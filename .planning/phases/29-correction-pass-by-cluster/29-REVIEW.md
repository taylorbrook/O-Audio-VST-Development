---
phase: 29-correction-pass-by-cluster
reviewed: 2026-11-19T04:27:05Z
depth: standard
files_reviewed: 112
files_reviewed_list:
  - .claude/scripts/check-research-corpus.sh
  - .claude/scripts/fixtures/research-validator-baseline.txt
  - .claude/scripts/research-lint-rules.yaml
  - .claude/scripts/research-lint.py
  - .claude/scripts/tests/test-phase29-corrections.sh
  - .planning/phases/29-correction-pass-by-cluster/29-gate.py
  - research/2d-scatter-plot-concatenative-synthesis.md
  - research/2d-vowel-morph-xy-pad.md
  - research/O-Bowed-acoustic-instrument-research.md
  - research/O-Bowed-market-research.md
  - research/O-Bowed-research-synthesis.md
  - research/O-Contrabass-bass-waveguide-stability.md
  - research/O-Contrabass-body-acoustics.md
  - research/O-Contrabass-drone-and-subharmonics.md
  - research/O-Contrabass-research-synthesis.md
  - research/O-Detune-market-research.md
  - research/O-Formant-deep-research.md
  - research/O-Formant-market-research.md
  - research/O-Reed-acoustic-properties-reed-instruments.md
  - research/O-Reed-market-research.md
  - research/O-Reed-research-synthesis.md
  - research/O-Wind-market-research.md
  - research/README.md
  - research/agpl-licensing-dependencies.md
  - research/ambisonics-binaural-decoding-deep-dive.md
  - research/ambisonics-encoding-deep-dive.md
  - research/bass-synthesis.md
  - research/bow-string-friction-models.md
  - research/chorus-modulation-effects.md
  - research/circuit-modeling-fundamentals.md
  - research/concatenative-synthesis-comprehensive.md
  - research/concatenative-synthesis-market-research.md
  - research/concatenative-synthesis-plugin-briefs.md
  - research/consonant-noise-synthesis.md
  - research/coverage-audit.md
  - research/cross-platform-webview-best-practices.md
  - research/custom-fft-implementations.md
  - research/delay-effects-comprehensive-guide.md
  - research/detuning-pitch-thickening.md
  - research/dsp-click-prevention-debugging.md
  - research/dynamics-processing-compression-limiting.md
  - research/fft-artifact-prevention.md
  - research/fft-processing-best-practices.md
  - research/flucoma-core-integration-research.md
  - research/flute-physical-modeling-synthesis.md
  - research/flute-waveguide-juce8-implementation.md
  - research/fm-phase-modulation-synthesis-o-simplefm.md
  - research/framework-updates-2026-07.md
  - research/freeze-spectral-freeze-effects.md
  - research/gain-staging-metering-loudness-textbook-research.md
  - research/gain-staging-plugin-market-research.md
  - research/generative-audio-algorithms-reference.md
  - research/generative-plugins-research-synthesis.md
  - research/glitch-effects/README.md
  - research/glitch-effects/degradation-dsp-deep-dive.md
  - research/glitch-effects/multi-effect-sequencer-reuse-audit.md
  - research/glitch-effects/spectral-glitch-datamosh.md
  - research/glottal-pulse-modeling-deep-dive.md
  - research/granular-synthesis-2026-update.md
  - research/granular-synthesis-state-of-the-art.md
  - research/i18n-zh-hans-localization.md
  - research/idiophone-partial-models.md
  - research/juce8-multichannel-spatial-audio.md
  - research/juce8-realtime-safety-traps.md
  - research/licensing-distribution.md
  - research/logic-pro-multichannel-octaphonic-dbap.md
  - research/mallet-percussion-physical-modeling.md
  - research/microtonal-dorico-integration.md
  - research/microtonality-commercial-performance.md
  - research/microtonality-comprehensive-database.md
  - research/microtonality-implementation-juce.md
  - research/microtonality-theory-formats.md
  - research/ml-ai-audio-plugins-2024-2026.md
  - research/ml-inference-frameworks-audio-plugins.md
  - research/ml-integration-juce-plugins.md
  - research/ml-plugin-briefs.md
  - research/modal-synthesis-bells-academic-research.md
  - research/multi-stage-decay-envelopes-comparison.md
  - research/neural-audio-synthesis-technologies.md
  - research/o-tapestop-continuous-mode.md
  - research/o-texture-custom-vae-architecture.md
  - research/parametric-eq-filter-design.md
  - research/physical-modeling-commercial-analog-modeling-ml-approaches.md
  - research/physical-modeling-research-agent-3-physical-modelling-optimization.md
  - research/plugin-development-without-juce.md
  - research/reed-physical-modeling-dsp.md
  - research/repo-modernization-audit-2026-09-21.md
  - research/reverb-comprehensive-research.md
  - research/saf-juce-integration-guide.md
  - research/serum-2-feature-breakdown-competitive-analysis.md
  - research/sound-spatialization-algorithms.md
  - research/spatial-audio-per-grain-spatialization.md
  - research/spatial-audio-plugins-market-research.md
  - research/spatial-granular-synthesis-research.md
  - research/spatial-plugin-briefs.md
  - research/spectral-sequencer-research.md
  - research/spectral-toolbox-synopses.md
  - research/spectral-transient-shaper-research.md
  - research/stutter-effects/README.md
  - research/stutter-effects/path-a-granular-stutter-engine.md
  - research/stutter-effects/path-b-beat-repeater.md
  - research/stutter-effects/path-c-playhead-modulator.md
  - research/stutter-effects/stutter-effects-research-findings.md
  - research/tremolo-amplitude-modulation.md
  - research/umap-dimensionality-reduction-audio-plugins.md
  - research/vocal-formant-synthesis.md
  - research/voice-synthesis-realism.md
  - research/wavetable-synthesis-3d-geometry.md
  - research/wavetable-synthesis-comprehensive.md
  - research/wavetable-synthesis-o-intonationpad.md
  - research/wavetable-synthesis-o-prism.md
  - research/webgl-spectrogram-patterns.md
findings:
  critical: 0
  warning: 9
  info: 11
  total: 20
  necessity: 0
status: issues_found
---

# Phase 29: Code Review Report

**Reviewed:** 2026-11-19T04:27:05Z
**Depth:** standard
**Files Reviewed:** 112 (three tiers, below)
**Status:** issues_found

## Summary

Scope: the `71c31c92..HEAD` diff (179 commits) over the 112 listed files.

**How deeply each file was reviewed:**

- **Full read (tooling):** `29-gate.py` and `test-phase29-corrections.sh`, both new. Diff only for `research-lint.py`, `research-lint-rules.yaml`, `check-research-corpus.sh` (the S7, S31 and S32 changes) and `research-validator-baseline.txt`. I ran all of these: `research-lint.py --self-test` passes (57 bad samples caught, 5 caveat samples downgraded). `test-phase29-corrections.sh` passes. `29-gate.py --all-plans` reports `plans=23 fails=0`. I did not re-run the corpus `--self-test`; its 32/32 result is taken from 29-24-SUMMARY.
- **Changed C++ checked against JUCE 8.0.15 (`~/JUCE`):** the 17 docs with `> **Corrected` callouts listed in the brief, plus chorus-modulation-effects, tremolo-amplitude-modulation, detuning-pitch-thickening, vocal-formant-synthesis, ambisonics-encoding-deep-dive, umap-dimensionality-reduction-audio-plugins (umappp API checked against `build/_deps/umappp-src`), licensing-distribution, juce8-realtime-safety-traps, juce8-multichannel-spatial-audio, cross-platform-webview-best-practices and README.
- **Light pass only (the other ~80 docs):** automated scans of every changed doc, not read for factual errors. The scans covered:
  - relative links and anchors (no broken link on a changed line; the 31 broken TOC anchors are all pre-existing);
  - absolute home paths on added lines;
  - every `Verified … at` and `As of` SHA (all resolve);
  - banner, `status`, `stale_reason` and `## As Built` agreement (one wording drift, below);
  - the module versions and consumer counts quoted in As Built tables (note-expression 1.1.2 / 13, scala-tuning-engine 3.3.0 / 6, pitch-collections 1.0.0 / 3, reverb-unit 1.2.0 / 3, and the 49-plugin `withBackend` claim; all correct as of their SHAs).

**Overall:** the API corrections themselves hold up. `ArrayCoefficients` assigned in place, `DryWetMixer(int)`, chunked `Oversampling`, `LinkwitzRileyFilter` two-output `processSample`, `SIMDRegister::abs` and `isSIMDAligned`, the real-only FFT layout and `setLatencySamples` placement all match the 8.0.15 headers.

**Main concerns:**

1. The narrowed lint caveats still clear defects when the nearby note is contrary or merely advisory. I reproduced this, and the gate's G2 ignores `info` findings, so the per-plan gate can print PASS over unfixed code (WR-01, WR-02).
2. Several corrected snippets in docs now marked `current` still have reachable out-of-bounds or broken-DSP paths (WR-04 to WR-07).
3. One doc re-verified as `current` still cites 8.0.15 source paths that do not exist (WR-08).

Necessity was assessed per `necessity-review.md`. No finding qualifies: the defensive clamps that were added (for example `jmax(1, blockSize)` and host-block `jmin`) guard host-supplied values, which is a trust boundary.

## Narrative Findings (AI reviewer)

## Warnings

### WR-01: Narrowed caveats still downgrade contrary and advisory notes; bad samples pin only the two old phrasings

**File:** `.claude/scripts/research-lint-rules.yaml:523`, `.claude/scripts/research-lint-rules.yaml:589`

**Issue:** Phase 29 narrowed both caveat patterns to close 27-REVIEW WR-05 and WR-06. They still match notes that are contrary or advisory rather than evidence of a fix. I reproduced three cases on a scratch doc with `research-lint.py --only iir-default-ctor,coeffs-make-rt`. A no-caveat control in the same doc stayed at `warn`. The `IIR::Filter` hits in the first two cases were more than 10 lines from any other caveat.

1. `We do not seed real second-order coefficients before \`prepare()\` here, so this filter is still first-order.` next to an unseeded `juce::dsp::IIR::Filter<float> other;` gives `info … (caveat nearby)`. The negation is ignored.
2. The imperative advice `Seed real second-order coefficients before prepare() (see [rt-iir-default-ctor](…)).` next to an unseeded filter gives `info`. This is advice, not the "note that coefficients are seeded" the rule comment describes.
3. `// this is NOT on the message thread: it runs per block` inside `processBlock`, above `*filter.coefficients = *Coefficients<float>::makePeakFilter(…)`, gives `info`. This is the WR-05 class with different wording.

The new self-test bad samples cover only the exact 27-REVIEW phrasings (`BUG: assigning biquad coefficients before prepare()` and `audio thread: update the EQ every block`), so the self-test cannot see the class is still open. This is the "gate written to one instance" trap.

The phase also used the advisory sentence as the downgrade device in prose. `research/mallet-percussion-physical-modeling.md:950` is word for word the rule's bad sample #2 (`- JUCE \`juce::dsp::IIR::Filter\` for modal resonators`) with the advice sentence appended, and it now lints `info`. The same holds at `research/flute-waveguide-juce8-implementation.md:78`, `research/parametric-eq-filter-design.md:43,1006` and `research/O-Contrabass-body-acoustics.md:298`. None of the 21 current `iir-default-ctor` info findings hides unfixed code today; I checked each one.

**Fix:**
1. Accept only the D-07 callout form as fix evidence for prose hits: drop the free-text alternative, or require it inside a `//` comment within a fenced block that also contains a `.prepare (` after a `coefficients =` line.
2. Add a negation guard to both caveats, e.g. `(?<!not )(?<!n't )` and `(?i)\b(not|never|no)\b` exclusion on the matched line.
3. Add self-test bad samples for the three probes above.

```yaml
caveat:
  pattern: '^> \*\*Corrected \d{4}-\d{2}-\d{2}\*\* — .*\(\S*#rt-iir-default-ctor\)\.\s*$'
  window: 10
```

### WR-02: Gate G2 passes any doc whose findings were downgraded to info or suppressed; new suppressions are not accounted

**File:** `.planning/phases/29-correction-pass-by-cluster/29-gate.py:245-261`

**Issue:** G2 fails only on `error`, non-staleness `warn`, staleness on a current doc, or `suppression-unused`.

- Every `info` finding passes, including caveat downgrades. Combined with WR-01, a plan doc with an unfixed `IIR::Filter` member plus one advisory sentence prints `PASS G2`.
- An honoured `<!-- research-lint: allow … -->` added by the plan is never surfaced as a FAIL or a NOTE. This phase added three: `O-Contrabass-bass-waveguide-stability.md:459`, `fft-artifact-prevention.md:635`, and the two new hub entries at `juce8-realtime-safety-traps.md:432,455`.
- G11 lists suppressions only for its eight SCAN rules and never fails, so a suppression on any other rule is invisible.

The docstring's claim "G2 research-lint reports no error, no warn …" is accurate, but it is the only lint check, and it can be satisfied without fixing anything.

**Fix:** Have G2 emit `NOTE downgraded <path>:<line> <rule>` for every caveat-suffixed finding. FAIL on any honoured suppression whose line is not present at `FIXTURE_SHA`, i.e. one added during the phase, unless it is listed in the plan's FACT-CLASS or a new `29-NN-SUPPRESSIONS.tsv` allow-list:

```python
added = {n for n in added_lines(path)}          # from git diff -U0 FIXTURE_SHA
for s in lint.get("suppressed", []):
    if s["path"] == path and s["line"] in added and (path, s["line"]) not in allowed:
        bad.append(f"{s['line']} new suppression {s['rule']}")
```

### WR-03: Gate G10 never checks that a `current claim` / `instruction` hit was actually edited

**File:** `.planning/phases/29-correction-pass-by-cluster/29-gate.py:435-437`

**Issue:** G10 fails when a `historical` hit line was removed, but not in the converse case. A hit classed `current claim` (a stale `8.0.4` statement the plan must fix) whose line is untouched still passes, as long as a class row with a non-empty `action` exists. `test-phase29-corrections.sh` SC2 also only maps *removed* lines to rows, so it has the same blind spot. Today all 52 `current claim` and `instruction` rows have their lines changed (I checked with the gate's own `removed_old_lines`), so nothing is wrong now. But the gate would print green for a plan that classified a stale claim and then forgot to edit it.

**Fix:**

```python
if cls in ("current claim", "instruction") and line_no not in removed:
    problems.append(f"{line_no}:{h['col']} {cls} hit line was not edited")
```

### WR-04: Corrected `BBDDelay::prepare()` never sizes the delay line, so the delay is inert

**File:** `research/delay-effects-comprehensive-guide.md:432-437`

**Issue:** The callout adds a complete-looking `prepare()` that calls `delayLine.prepare(spec)` without `setMaximumDelayInSamples`. `juce::dsp::DelayLine<float> delayLine;` is default-constructed, which in JUCE 8.0.15 is `DelayLine(0)` (`juce_DelayLine.cpp:40-53`). `popSample(0, delaySamples)` therefore goes through `setDelay`, which jasserts and clamps the delay to 0 (`juce_DelayLine.cpp:60-62`). The BBD "delay" passes the signal through undelayed in Release and asserts in Debug. The doc is now `status: current`.

**Fix:**

```cpp
void prepare(const juce::dsp::ProcessSpec& spec) {
    *antiAliasFilter.coefficients = juce::dsp::IIR::ArrayCoefficients<float>::makeLowPass(spec.sampleRate, 8000.0f);
    antiAliasFilter.prepare(spec);
    delayLine.setMaximumDelayInSamples((int) std::ceil(spec.sampleRate * 1.0));   // longest BBD time
    delayLine.prepare(spec);
}
```

### WR-05: `TapeDelay::processSample` indexes a 2-element filter array with an unchecked channel, and its LFOs run at 2x in stereo

**File:** `research/delay-effects-comprehensive-guide.md:1263-1290`

**Issue:** The correction replaced the shared filters with `std::array<IIR::Filter<float>, 2>`. `processSample(int channel, …)` indexes them with `[(size_t) channel]` and no bound. `prepare()` accepts any `spec.numChannels`, and `delayLine` is prepared for that count. A third channel is undefined behaviour (`std::array::operator[]`). The corrected `StereoDelay` in the same doc clamps with `jmin(numChannels, 2)`; TapeDelay does not.

There is a second problem in the same function, which runs once per channel per sample. It advances `wowPhase` and `flutterPhase` on every call, so in stereo the wow and flutter rates double and L and R read different phases. The phase fixed exactly this per-channel advance for `smoothedDelay` in StereoDelay ("once per sample, both channels") but left it here, in a doc now marked `current`.

**Fix:** Add `jassert (channel < 2)` with an early return for higher channels. Move the LFO advance into a `advanceModulation()` called once per sample by the caller (or only when `channel == 0`):

```cpp
void processSample(int channel, float& sample) {
    if (channel >= (int) lowpassFilters.size()) return;   // mono/stereo only
    ...
    if (channel == 0) advanceLfos();                        // once per sample frame
}
```

### WR-06: Corrected vocoder still reads `envelopes[i]` out of range when carriers outnumber bands

**File:** `research/microtonality-implementation-juce.md:1006-1030`

**Issue:** The callout says the carrier setters now size `carrierPhases` ("an out-of-range write before"). But `process()` iterates `i < carrierFrequencies.size()` and reads `envelopes[i]`, and `envelopes` is sized in `prepare()` from `bandCentresHz.size()`. `setCarriersFromPitch(f0, numHarmonics)` and `setCarriersFromScale(root, ratios)` set an arbitrary carrier count. Any count above the band count reads past `envelopes` on the audio thread. The comment "one analysis band per carrier" is not enforced. An empty carrier set also divides by zero at the return (NaN output).

**Fix:** Loop over `std::min(carrierFrequencies.size(), envelopes.size())`, or have each carrier setter `jassert` that its count equals `envelopes.size()`. Guard the normalisation:

```cpp
const size_t n = std::min(carrierFrequencies.size(), envelopes.size());
for (size_t i = 0; i < n; ++i) { ... }
return n > 0 ? output / (float) n : 0.0f;
```

### WR-07: The binaural UPOLS FFT is too short for non-power-of-two host block sizes

**File:** `research/ambisonics-binaural-decoding-deep-dive.md:773`, `research/ambisonics-binaural-decoding-deep-dive.md:1190`

**Issue:** The changed line 773 computes the order as `juce::roundToInt(std::log2(2 * blockSize))`, and the §6.3 `prepareToPlay` (line 1190) truncates with `static_cast<int>(std::log2(fftSize))`.

- With `blockSize = 300`, round gives order 9: a 512-point FFT for 600 samples.
- With `blockSize = 480` (common at 48 kHz), truncation gives 512 for 960 samples.

`performRealOnlyForwardTransform` then transforms only the first 512 samples. The overlap-save output read at `s + blockSize` comes from outside the transform. The convolution is silently wrong, with no assert. The doc is `current` and says the decoder was "compiled … and run", but only at `B = 256`, where both formulas happen to be exact.

**Fix:** Round up, and keep the buffers sized to the real FFT size:

```cpp
fftSize   = juce::nextPowerOfTwo(2 * blockSize);
const int fftOrder = juce::roundToInt(std::log2(fftSize));   // exact now
```

Alternatively, state and `jassert (juce::isPowerOfTwo (blockSize))`, and run the convolver on a fixed power-of-two partition as §6.5 already recommends.

### WR-08: `juce8-multichannel-spatial-audio.md` marked current at 8.0.15 but cites source paths that do not exist in 8.0.15

**File:** `research/juce8-multichannel-spatial-audio.md:620-626`

**Issue:** The doc was re-verified to `status: current`, `juce_version: "8.0.15"` in this phase. Its source list still points at `modules/juce_audio_processors/processors/juce_AudioProcessor.h` and `modules/juce_audio_processors/format_types/juce_VST3Common.h`. Neither exists in `~/JUCE` (8.0.15): both moved to `juce_audio_processors_headless/` (checked with `ls`). The same block carries seven `/Users/<name>/JUCE/…` absolute paths. The phase fixed exactly this path and the absolute paths in `ambisonics-encoding-deep-dive.md` ("JUCE 8.0.15 moved it out of `juce_audio_processors`"), but not here.

**Fix:** Rewrite lines 620-626 as repo-relative JUCE paths with the `juce_audio_processors_headless/` locations for `juce_AudioProcessor.h` and `juce_VST3Common.h`.

### WR-09: The microtonality As Built row claims `WtSynthesiser.h` ships in O-GranulatorInstrument

**File:** `research/microtonality-implementation-juce.md:2424`

**Issue:** The row says "`WtSynthesiser.h` in O-simpleWavetable and O-GranulatorInstrument". `git ls-files | grep -i WtSynthesiser` finds the file only under `plugins/O-simpleWavetable/`. `git grep -i WtSynth -- plugins/O-GranulatorInstrument` matches only planning docs. Those docs say O-GranulatorInstrument ports the steal *policy* into a custom fixed-array allocator, with no JUCE Synthesiser and no `WtSynthesiser` class (`plugins/O-GranulatorInstrument/.planning/research/ARCHITECTURE.md:57`). An As Built table is the phase's verified-fact deliverable, so a wrong "Shipped" cell defeats its purpose.

**Fix:** "`WtSynthesiser.h` in O-simpleWavetable; O-GranulatorInstrument ports its steal policy into a custom 20-slot allocator (no Synthesiser class)".

## Info

### IN-01: Absolute home paths remain in docs this phase edited (public repo)

**File:** `research/wavetable-synthesis-o-prism.md:1396` (changed line, EOF newline only), plus 31 untouched lines in `wavetable-synthesis-o-prism.md`, `juce8-multichannel-spatial-audio.md`, `wavetable-synthesis-o-intonationpad.md`, `repo-modernization-audit-2026-09-21.md`, `O-Contrabass-body-acoustics.md:578-581`, `framework-updates-2026-07.md`, `logic-pro-multichannel-octaphonic-dbap.md`, `microtonal-dorico-integration.md`

**Issue:** 32 `/Users/<name>/…` paths survive in eight docs this phase touched, and origin is public. The phase normalised these in `ambisonics-encoding-deep-dive.md` but not elsewhere.

**Fix:** Run a one-pass `sed` to repo-relative or `modules/…` (JUCE) paths, and add a lint rule.

### IN-02: SC2 in `test-phase29-corrections.sh` checks only the first class row of a removed line and can mis-parse diff headers

**File:** `.claude/scripts/tests/test-phase29-corrections.sh:38-51`

**Issue:** When a removed `8.0.4` line has several hit rows, only `rows[0]["class"]` is checked, so a `historical` second row on the same line passes SC2. The gate's G10 does catch it per hit. Also, header detection by a `"--- "` / `"+++ "` prefix treats a removed content line starting `-- ` or an added content line starting `++ ` as a file header. The first desyncs `old`; the second resets `cur` to `None`.

**Fix:** Check every matching row (`any(r["class"] == "historical" …)`). Track the hunk state, so that a line counts as a header only between `diff --git` and the first `@@`.

### IN-03: SC3 content assertions are substring presence checks; dead code in the negative-control loop

**File:** `.claude/scripts/tests/test-phase29-corrections.sh:103-106`, `:146-153`

**Issue:** `"2.1.0" in t` also matches `12.1.0`, and none of the checks asserts that the old value is gone. `mut`, `seen` and `key` are unused. The `mkdtemp()` directory is never removed.

**Fix:** Use word-boundary regexes (`r'\bv?2\.1\.0\b'`), add absence assertions for the superseded values, delete the dead variables, and `shutil.rmtree(tmpd)` at the end.

### IN-04: Two copies of the class table with no sync check

**File:** `.claude/scripts/tests/test-phase29-corrections.sh:54-56`; `.planning/phases/29-correction-pass-by-cluster/29-gate.py:152-165`

**Issue:** The test reads the merged `29-FACT-CLASS.tsv`; the gate reads the per-plan `29-NN-FACT-CLASS.tsv`. They agree today (231 rows, identical sets), but nothing fails if they drift.

**Fix:** Add an SC2 case asserting that the merged file equals the union of the per-plan files.

### IN-05: Self-test S7 is still corpus-data dependent

**File:** `.claude/scripts/check-research-corpus.sh:338-342`

**Issue:** The mutation now needs an indexed doc without `plugins` (39 of 104). This is acknowledged in 29-24-SUMMARY; it will report NOT CAUGHT (loudly) once STAT-04 fills `plugins` everywhere.

**Fix:** Have S7 plant its own fixture doc without `plugins` in the self-test tree.

### IN-06: A second, uncontracted "Corrected" form is invisible to G6 and the README contract

**File:** e.g. `research/ambisonics-binaural-decoding-deep-dive.md:480,787,987,1275,1377,1557,1654`; 25 such lines in 11 docs (`git grep -c '^Corrected 20' -- research`)

**Issue:** Plain `Corrected 2026-11-18: …` paragraphs carry no hub link and are not covered by README §Corrected callout, G6 or the lint's `callout` form. They are reasonable for non-trap fixes, but no check enforces their date or shape.

**Fix:** Document the form in README (non-trap corrections) and give G6 a matching regex.

### IN-07: The iir caveat comment says "callout line ending in a link" but the pattern is not end-anchored

**File:** `.claude/scripts/research-lint-rules.yaml:513-523`

**Issue:** `.*\(\S*#rt-iir-default-ctor\)` matches the link anywhere in a callout, including a "see also" link inside a callout for a different trap.

**Fix:** Anchor the pattern with `\)\.\s*$`, as the `callout` form at line 254 does.

### IN-08: `29-gate.py` CLI and error-path rough edges

**File:** `.planning/phases/29-correction-pass-by-cluster/29-gate.py:239-240`, `:467-472`, `:539-544`

**Issue:**
- `--all-plans --only X` always FAILs, with an `OWN` fail for every plan that does not own X.
- `--list` and `--render-class-table` with `--all-plans` silently run on `plan=None`.
- A lint crash raises an uncaught `RuntimeError`, so no `SUMMARY` line is printed.

**Fix:** Reject `--only`, `--list` and `--render-class-table` together with `--all-plans` as usage errors. Catch `RuntimeError` in `main` and print `SUMMARY … fails=1`.

### IN-09: `LookAheadCompressor` divides by zero for a look-ahead under one sample

**File:** `research/dynamics-processing-compression-limiting.md:619-636`

**Issue:** `delayLine.resize(delaySamples)` with 0 makes `% (int) delayLine.size()` undefined, and `delayLine[writePos]` reads an empty vector. The bug predates this phase, but the snippet was touched and the doc is now `current`.

**Fix:** `delaySamples = juce::jmax(1, …)`, or bypass the delay when it is 0.

### IN-10: The binaural filter load does not check filter length against the partition

**File:** `research/ambisonics-binaural-decoding-deep-dive.md:1240-1262`

**Issue:** `std::copy` of `decodingFilterLeft[n]` into `paddedFilter` (2 × fftSize floats) has no length check:

- A filter longer than `blockSize + 1` aliases circularly in single-partition overlap-save. A SADIE II KU100 filter of 256 taps against a 64-sample block would do this.
- A filter longer than `2 * fftSize` overruns the vector.

**Fix:** `jassert (decodingFilterLeft[n].size() <= (size_t) blockSize + 1)`, and copy at most that many taps.

### IN-11: `UpdateChecker` notification logic

**File:** `research/licensing-distribution.md:213`, `:232`, `:237`

**Issue:**
- `latestVersion != currentVersion` reports a downgrade or a pre-release as an update.
- `callAsync` targets a free function with no plugin-instance context, so it is unclear which editor shows the notification, or whether one exists.
- `stopThread(6000)` force-kills the thread if `readEntireStreamAsString()` outlasts it. The 5 s timeout covers only the connection.

**Fix:** Compare parsed semantic versions. Post to an instance through a `WeakReference` or `SafePointer`. Bound the read, or check `threadShouldExit()` while reading.

---

_Reviewed: 2026-11-19T04:27:05Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
