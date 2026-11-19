---
phase: 29-correction-pass-by-cluster
reviewed: 2026-11-19T07:44:13Z
depth: standard
scope: "git diff a736cdf7..HEAD -- research/ (gap-closure plans 29-25, 29-26, 29-27)"
files_reviewed: 5
files_reviewed_list:
  - research/delay-effects-comprehensive-guide.md
  - research/dynamics-processing-compression-limiting.md
  - research/microtonality-implementation-juce.md
  - research/juce8-multichannel-spatial-audio.md
  - research/ambisonics-binaural-decoding-deep-dive.md
findings:
  critical: 0
  warning: 7
  info: 4
  total: 11
  necessity: 0
status: issues_found
---

# Phase 29: Gap-Closure Code Review Report

**Reviewed:** 2026-11-19T07:44:13Z
**Depth:** standard
**Files Reviewed:** 5
**Status:** issues_found

## Summary

This review covers the eight gap-closure commits `8c7d60c9` .. `5352cda7` (plans 29-25, 29-26, 29-27), restricted to the five research docs above. Each changed hunk was read with its whole class or function, and every JUCE claim was checked against the 8.0.15 source in `~/JUCE`. Nothing was compiled or run in this review: the findings rest on source reading, and the docs' own "compiled and run" figures were checked by hand calculation only.

This file is separate from `29-REVIEW.md` and its disposition ledger; neither was touched. IDs use the `GCR-` / `GWR-` / `GIN-` prefixes so they cannot collide with the ledger's keys.

**The nine original findings are closed as written.** Checked and found correct:

- **WR-04 (BBD sizing).** A default `DelayLine` has `totalSize = 4`, so `getMaximumDelayInSamples()` is 2 (`juce_DelayLine.cpp:39-53`, `:93-96`, `juce_DelayLine.h:135`). The new one-second maximum admits a 48000-sample delay with linear interpolation (`index2 = 48001 < totalSize = 48002`). The "impulse at 4801" figure is consistent with the 8 kHz biquad, whose impulse response peaks at n = 1.
- **WR-05 (TapeDelay).** The filter-array bound and the once-per-frame LFO step are correct in stereo. The 12000-frame phase figures (pi/2 and pi) check out by hand.
- **IN-09 (look-ahead).** A 0 ms setting gives a one-slot ring, reports 1 sample and delays by 1 sample, so the report matches the behaviour.
- **WR-06 (vocoder).** `n = min(carriers, envelopes)` bounds every index in the loop, including `carrierPhases`, which every setter sizes to the carrier count.
- **WR-08 (source paths).** All seven `modules/...` paths exist in `~/JUCE` at 8.0.15.
- **WR-07 / IN-10 (UPOLS).** `nextPowerOfTwo (2 * blockSize)` with `findHighestSetBit` gives the sizes the doc lists. Zero-padding `[prev | cur | 0...]` to N >= 2B keeps output samples B .. 2B-1 free of wrap-around for filters of at most B + 1 taps, so reading at `s + blockSize` is still right. The tap clamp prevents the `paddedFilter` overrun for any block size of 1 or more.
- **WR-09 (As Built row).** `WtSynthesiser.h` is tracked only under `plugins/O-simpleWavetable/`; versions 1.0.4 and 1.3.2 match both `CMakeLists.txt` files at `05ac0a9b`; `kVoiceSlots = 20`; no `juce::Synthesiser` use in `plugins/O-GranulatorInstrument/Source`; both grep tokens hit.

**What remains.** No fix is wrong on its main path, so there are no critical findings. The seven warnings are:

- two edge cases the new guards do not cover (GWR-01, GWR-02);
- one silent degradation in Release builds (GWR-03);
- two state-not-reset defects in functions the fixes touched (GWR-04, GWR-05);
- one new factual claim that JUCE's own change list contradicts (GWR-06);
- one real-time and threading gap left in the vocoder class (GWR-07).

GWR-04, GWR-05 and GWR-07 predate the gap plans. They are reported because the task asked for whole-class judgement and each sits in a function or class that a "Corrected 2026-11-19" note now vouches for.

## Narrative Findings (AI reviewer)

## Warnings

### GWR-01: `TapeDelay` bounds the channel against the filter arrays but not against the delay line's prepared channel count

**File:** `research/delay-effects-comprehensive-guide.md:1267-1270`, `research/delay-effects-comprehensive-guide.md:1311`

**Issue:** The new guard and the new `process()` loop both use `lowpassFilters.size()` (always 2) as the limit. The delay line is prepared for `spec.numChannels` (line 1249), which can be 1. After a mono `prepare()`, `process()` on a two-channel buffer, or a direct `processSample (1, x)`, passes the guard and reaches `delayLine.popSample (1, ...)` and `delayLine.pushSample (1, ...)` (lines 1281, 1292).

**Evidence:** `DelayLine::prepare` sizes `writePos` / `readPos` and `bufferData` to `spec.numChannels` (`~/JUCE/modules/juce_dsp/processors/juce_DelayLine.cpp:77-90`). `pushSample` and `popSample` index `writePos[(size_t) channel]` / `readPos[(size_t) channel]` with no check (`juce_DelayLine.cpp:114-131`), and `interpolateSample` reads `bufferData.getSample (channel, ...)`. Channel 1 on a one-channel line is an out-of-range `std::vector<int>` read and write on the audio thread. The correction note's test covers only the other direction ("three channels prepared, channel 2 returns untouched"). A mono-prepared, stereo-processed instance is a realistic wiring: a mono-in / stereo-out bus with the spec built from the input count.

**Fix:** Bound against both limits, and hoist the limit out of the sample loop:

```cpp
int preparedChannels = 0;                       // member

void prepare(const juce::dsp::ProcessSpec& spec) {
    preparedChannels = juce::jmin ((int) spec.numChannels, (int) lowpassFilters.size());
    ...
}

void processSample(int channel, float& sample) {
    jassert (channel >= 0 && channel < preparedChannels);
    if (channel < 0 || channel >= preparedChannels)
        return;
    ...
}

void process (juce::AudioBuffer<float>& buffer) {
    const int numCh = juce::jmin (buffer.getNumChannels(), preparedChannels);
    for (int i = 0; i < buffer.getNumSamples(); ++i) {
        for (int ch = 0; ch < numCh; ++ch)
            processSample (ch, buffer.getWritePointer (ch)[i]);
        advanceModulation();
    }
}
```

### GWR-02: `BinauralAmbisonicsDecoder::prepareToPlay` has no lower bound on the block size; a zero block defeats the new FFT sizing and the new tap clamp

**File:** `research/ambisonics-binaural-decoding-deep-dive.md:1191-1198`, `research/ambisonics-binaural-decoding-deep-dive.md:1250-1257`

**Issue:** `blockSize = samplesPerBlock` is used unchecked. With `samplesPerBlock == 0`:

- `juce::nextPowerOfTwo (0)` returns 0 (`--n` gives -1, the ORs leave it, `n + 1` is 0), so `fftSize = 0`.
- `juce::findHighestSetBit (0)` is documented as illegal and asserts; on Clang it evaluates `31 - __builtin_clz (0)`, which is undefined. The FFT is then built with a garbage order.
- `paddedFilter (fftSize * 2)` is empty, but the new clamp is `min (size, blockSize + 1)`, which is 1. A non-empty filter then copies one float into an empty vector: a heap write past the buffer.

So the note's claim that "a longer filter can no longer overrun the work buffer" (line 1289) holds only for a block size of 1 or more. The §4.6 snippet (lines 773-774) has the same unguarded pair.

**Evidence:** `~/JUCE/modules/juce_core/maths/juce_MathsFunctions.h:665-674` (`nextPowerOfTwo`), `:676-680` ("An input value of 0 is illegal!"), `~/JUCE/modules/juce_core/maths/juce_BigInteger.cpp:45-50`. The suite treats a zero `samplesPerBlock` as a real host input: `plugins/O-AnalogSaturation/Source/PluginProcessor.cpp:115`, `plugins/O-Comp/Source/PluginProcessor.cpp:375` and `plugins/O-Bitrot/Source/PluginProcessor.cpp:1300` all clamp with `juce::jmax (1, samplesPerBlock)`.

**Fix:**

```cpp
blockSize = juce::jmax (1, samplesPerBlock);            // hosts can pass 0 before the device is known
fftSize   = juce::nextPowerOfTwo (2 * blockSize);       // >= 2, so the order below is legal
const int fftOrder = juce::findHighestSetBit ((juce::uint32) fftSize);
```

Add the same `jmax (1, ...)` (or a stated `blockSize >= 1` precondition) to the §4.6 snippet.

### GWR-03: The filter load now truncates over-long HRTF filters silently in Release, and the doc's own recommended configuration triggers it

**File:** `research/ambisonics-binaural-decoding-deep-dive.md:1246-1251`

**Issue:** The only signal that a filter was cut is a `jassert`, which compiles out in Release. A Release build then decodes with the first `blockSize + 1` taps of each filter, with no flag, return value or log. This is not a corner case in the doc's own terms:

- Appendix A recommends 256-tap filters (line 1754).
- §4.4 lists B = 64 and B = 128 as needing 4 and 2 partitions for that length (lines 706-707).
- §6.5 points readers to a 64-sample partition as the shipped practice (line 1395).

A reader who combines those with the §6.3 code gets 65 or 129 of 256 taps. The class also still declares `numPartitions` (line 1176), which nothing sets or reads, so it looks as though partitioning is handled.

**Evidence:** Lines 1248-1251 (assert, then clamp). The shipped convolver cited by §6.5 uses K partitions of 64 taps, not one (`plugins/O-simpleAmbisonics/Source/dsp/BinauralConvolver.h:125`, `:247`, `:389`). The correction note at line 1289 documents the limit ("such a filter needs the K-partition form of §4.2"), so this is a documented limit with a silent failure mode. It follows the fix suggested in 29-REVIEW IN-10; what is missing is a way to see it in Release.

**Fix:** Keep the clamp, since it is what prevents the overrun, but make the truncation observable and state the precondition where the reader picks the block size:

```cpp
// member
bool filtersTruncated = false;    // true when a filter was longer than blockSize + 1 taps

// in the load loop
if (decodingFilterLeft[n].size()  > (size_t) blockSize + 1
 || decodingFilterRight[n].size() > (size_t) blockSize + 1)
    filtersTruncated = true;      // the processor must surface this: the decode is not the designed one
```

In §6.5, add one sentence: with this single-partition form the partition must be at least `filterLength - 1` samples (255 for the recommended 256 taps); a 64-sample partition needs the K-partition form.

### GWR-04: `LookAheadCompressor::prepare` does not clear the ring, so a second `prepare()` replays stale audio

**File:** `research/dynamics-processing-compression-limiting.md:621-622`

**Issue:** `delayLine.resize (delaySamples, 0.0f)` value-initialises only elements it adds. On a second `prepare()` with the same or a smaller look-ahead the ring keeps its previous contents, and `writePos = 0` then plays them out as the first `delaySamples` output samples (240 samples at the doc's 5 ms / 48 kHz). Hosts call `prepareToPlay` repeatedly: on a sample-rate change, an offline bounce, and in some hosts on transport start. The 2026-11-19 fix edited the line directly above and the note at line 668 vouches for `prepare()`, but its test ran a single prepare.

**Evidence:** `std::vector::resize (n, v)` semantics; lines 620-622. The sibling `CustomCompressor::prepare` (lines 1040-1045, outside this diff) has the same `resize`. It also leaves the old ring active when `lookAheadMs` goes from positive back to 0, because the `!delayBuffer.empty()` branch at line 1076 still fires.

**Fix:**

```cpp
delaySamples = juce::jmax(1, static_cast<int>(lookAheadMs * 0.001f * sampleRate));
delayLine.assign((size_t) delaySamples, 0.0f);   // size AND clear: prepare() can run more than once
writePos = 0;
```

### GWR-05: `BinauralAmbisonicsDecoder::prepareToPlay` does not clear the overlap-save history on a second prepare

**File:** `research/ambisonics-binaural-decoding-deep-dive.md:1207`

**Issue:** `prevInputBlocks[n].resize (blockSize, 0.0f)` has the same defect as GWR-04. After a second `prepareToPlay()` the first block is convolved against the last block of the previous run, so up to `filterLength - 1` samples of stale, HRTF-filtered audio appear on both ears at restart. If the block size changed, the retained samples are also from the wrong positions. The function already uses `assign` for the spectra and scratch buffers (lines 1211-1212, 1219-1221), so the history is the one piece of state left stale. The 2026-11-19 note says "every buffer here and in §6.4 is sized from `fftSize`" (line 1289); sized, but not reset.

**Evidence:** Line 1207 against lines 1211-1221; §6.4 reads `prevInputBlocks[n][s]` into the first half of the FFT input at line 1343.

**Fix:**

```cpp
prevInputBlocks[n].assign((size_t) blockSize, 0.0f);   // clear the history: prepareToPlay can run again
```

### GWR-06: The new source lines say "JUCE 8.0.15 moved it out of `juce_audio_processors`"; the move predates 8.0.15

**File:** `research/juce8-multichannel-spatial-audio.md:622-623`

**Issue:** Both paths are correct, but the parenthetical added with them gives the wrong version. The headless module was not introduced in 8.0.15.

**Evidence:**

- `~/JUCE/CHANGE_LIST.md:41-51` lists "Added a new juce_audio_processors_headless module" under **Version 8.0.11**. The 8.0.15 entry (lines 6-12) has no module change.
- `~/JUCE/BREAKING_CHANGES.md:376-378` already describes `AudioProcessor` as part of `juce_audio_processors_headless`, under the "Version 8.0.9" heading (line 357), two headings below 8.0.13.
- The repo agrees: `scripts/juce-patches/note-expression-juce-8.0.14.patch:14-15` targets `modules/juce_audio_processors_headless/...`, and `research/framework-updates-2026-07.md:138-140` records the relocation as already present in 8.0.14.

The local checkout has no git history, so the exact release that moved these two files was not confirmed beyond "8.0.11 added the module". The same sentence stands in `research/ambisonics-encoding-deep-dive.md:1384` (outside this diff); the gap plan copied it from there.

**Fix:** Drop the version from the claim, or state the one the change list supports:

```markdown
- JUCE Source: `modules/juce_audio_processors_headless/processors/juce_AudioProcessor.h` (in `juce_audio_processors_headless`, not `juce_audio_processors`, since the module was added in JUCE 8.0.11)
- JUCE Source: `modules/juce_audio_processors_headless/format_types/juce_VST3Common.h` (same module)
```

Apply the same wording to `ambisonics-encoding-deep-dive.md:1384`.

### GWR-07: The vocoder's carrier setters reallocate the vectors `process()` iterates, with no thread contract (predates the gap plan, same class)

**File:** `research/microtonality-implementation-juce.md:1000-1021` (setters), `research/microtonality-implementation-juce.md:1029-1038` (loop)

**Issue:** The bound added at line 1029 makes `process()` safe only while the three vectors are stable. `setCarrierFrequencies` copy-assigns `carrierFrequencies`; `setCarriersFromPitch` and `setCarriersFromScale` `clear()` and `push_back()`; all three `resize` `carrierPhases`. Any of these can reallocate. `prepare()` is labelled "Host thread" (line 985), but the setters carry no label, and `setCarriersFromPitch` ("derive carriers from analysis pitch") is by its purpose a playback-time call. Both possible readings are defects:

- Called on the audio thread, the setters allocate there.
- Called on another thread, they race `process()`: `n` is read at line 1029, then `carrierPhases[i]` and `carrierFrequencies[i]` are indexed after the storage may have been freed or shrunk.

The note at line 1056 says the out-of-range read "on the audio thread" is fixed. That holds for the carrier and band count mismatch, but not for a concurrent setter.

**Evidence:** Lines 1000-1021 against 1029-1038; no lock, atomic or capacity reservation anywhere in the class (lines 973-1053).

**Fix:** State the contract and remove the allocation. A minimal form:

```cpp
// prepare(), host thread: reserve once, one carrier per band at most
carrierFrequencies.reserve(bandCentresHz.size());
carrierPhases.reserve(bandCentresHz.size());

// Audio thread only (or with processing suspended). Never allocates: capacity was reserved in prepare().
void setCarriersFromPitch(double fundamentalHz, int numHarmonics) {
    const auto count = (size_t) juce::jlimit (0, (int) carrierFrequencies.capacity(), numHarmonics);
    carrierFrequencies.resize(count);
    carrierPhases.resize(count, 0.0);
    for (size_t i = 0; i < count; ++i)
        carrierFrequencies[i] = fundamentalHz * (double) (i + 1);
}
```

Give the other two setters the same clamp and comment.

## Info

### GIN-01: The new `TapeDelay::process()` never uses the class's `DryWetMixer` and has no denormal guard

**File:** `research/delay-effects-comprehensive-guide.md:1309-1316`

**Issue:** `process()` is the block entry point the gap fix added to a section titled "Complete Implementation Examples". It writes `sample = delayed`, so the first two channels come out 100 % wet, while `mixer` (declared at line 1229, prepared at line 1263) is never pushed or mixed. The sibling `StereoDelay` and `PingPongDelay` call `pushDrySamples` / `mixWetSamples` around the same loop (lines 1144, 1167, 1195, 1213). Channels beyond two pass through dry, so a three-channel buffer ends up part wet-only and part dry-only. The loop also runs two IIR filters inside a `tanh` feedback path with no `juce::ScopedNoDenormals`, which §16.1 lists as essential (line 1330).

**Fix:** Either wrap the loop with `juce::ScopedNoDenormals`, `mixer.pushDrySamples (block)` and `mixer.mixWetSamples (block)` as §15.1 and §15.2 do, or add a comment that `process()` returns the wet signal only and the caller mixes.

### GIN-02: `advanceModulation()` uses `M_PI`, which MSVC does not define by default

**File:** `research/delay-effects-comprehensive-guide.md:1300-1304`

**Issue:** The lines were moved, not written, by the fix, but they now form a new function that the note at line 1320 describes as "compiled against JUCE 8.0.15". That compile was on macOS. JUCE does not define `M_PI` or `_USE_MATH_DEFINES` (no match in `~/JUCE/modules/juce_core`), and this project builds on Windows. `2.0f * M_PI` also promotes the phase maths to `double` before narrowing back to `float`.

**Fix:** Use `juce::MathConstants<float>::twoPi`, as the vocoder in `microtonality-implementation-juce.md:1033` already does.

### GIN-03: As Built row: "ports the same steal policy" is not exact for sustain-pedal notes

**File:** `research/microtonality-implementation-juce.md:2428`

**Issue:** The corrected row is right about where the code lives. Its claim that O-GranulatorInstrument "ports the same steal policy" holds for the order of preference, but not for which voices are protected:

- `WtSynthesiser` (and stock JUCE) protect the lowest and highest voices that are not released, which includes pedal-sustained notes (`plugins/O-simpleWavetable/Source/WtSynthesiser.h:57`; `~/JUCE/modules/juce_audio_basics/synthesisers/juce_Synthesiser.cpp:530`, "even if sustained").
- `VoiceAllocator::chooseVictim` protects only voices whose physical key is down (`plugins/O-GranulatorInstrument/Source/dsp/VoiceAllocator.h:147-148`, `if (! v[k].isKeyDown()) continue;`). A pedal-held bass or top note is stealable there.

The row's words "lowest and highest held notes" fit the allocator but not the "same policy" claim.

Out of scope, for the plugin owner: the header comment at `VoiceAllocator.h:39` says "lowest / highest NON-released note", which its own code at line 147 contradicts. One of the two is wrong.

**Fix:** "it ports the same order of preference (the oldest voice on the target pitch, then released, then no key down, then oldest) into a fixed 20-slot allocator; low / top protection there covers physically held keys only, not pedal-sustained notes".

### GIN-04: After the fix, the doc's two look-ahead snippets disagree on what 0 ms means

**File:** `research/dynamics-processing-compression-limiting.md:620`, `research/dynamics-processing-compression-limiting.md:1040-1045`

**Issue:** §9.1 now turns a 0 ms (or sub-sample) look-ahead into one sample of delay and one sample of reported latency. §14.1 `CustomCompressor` treats 0 ms as "no delay line" (`if (params.lookAheadMs > 0.0f)`, and an empty buffer bypasses at line 1076). Both are safe; they are different contracts in one doc. A reader who merges them gets a compressor that reports 1 sample of latency with look-ahead "off".

**Fix:** Pick one. The cleaner contract for §9.1 is `delaySamples = jmax (0, ...)` with `process()` bypassing the ring when `delayLine.empty()`, so that 0 ms means zero latency, as in §14.1. Otherwise add a sentence to the note at line 668 saying the two classes differ.

---

_Reviewed: 2026-11-19T07:44:13Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
