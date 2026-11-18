---
title: "JUCE 8 real-time safety traps"
created: 2026-11-18
domain: dsp
type: reference
keywords:
  - realtime-safety
  - audio-thread
  - juce8
  - latency
  - oversampling
  - dry-wet-mixer
  - iir-filter
  - coefficients
  - synthesiser
  - smoothed-value
  - allocation
summary: "Canonical, source-verified home for the JUCE 8 real-time safety traps: latency reporting, fractional oversampler latency, oversized host blocks, DryWetMixer wet latency, IIR filter order and coefficient allocation, stock Synthesiser voice stealing and SmoothedValue NaN. Each entry gives the wrong and right form, the JUCE 8.0.15 source it was checked against, a compiled fix and a per-plugin status table."
stages: [0, 2, 4]
agents: [dsp, research]
status: current
---

# JUCE 8 real-time safety traps

- `getLatencySamples()` is non-virtual in JUCE 8; a processor reports its latency with `setLatencySamples()` in `prepareToPlay()`. See [rt-latency-override](#rt-latency-override).
- Only the processor can report latency: a helper class returns its latency and the processor passes it to `setLatencySamples()`. See [rt-setlatency-outside-processor](#rt-setlatency-outside-processor).
- `Oversampling::getLatencyInSamples()` is fractional (59.5 at 4x steep FIR): round it explicitly and compensate the dry path with the exact value. See [rt-latency-int-cast](#rt-latency-int-cast).
- An oversampler is sized for the prepared block; split a longer host block into pieces no larger than that size. See [rt-oversampler-no-chunk](#rt-oversampler-no-chunk).
- A default-constructed `DryWetMixer` ignores `setWetLatency()`; construct it with its maximum wet latency. See [rt-drywet-default-ctor](#rt-drywet-default-ctor).

## How this hub is verified

- **JUCE source of truth.** Every "Verified against" field cites a JUCE-relative path (`modules/juce_...`) plus a class or member, read from a local JUCE checkout at the pin in `.github/juce-version.txt`. As of `44edf18a` (`2026-11-18`) the pin is 8.0.15. JUCE facts never come from Context7, the JUCE docs site or the JUCE GitHub default branch: those serve a newer major version.
- **The two NE-patched files.** The local checkout carries the project's Note Expression patch in two files, kept in the repo as `vendored/JUCE-overrides/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp` and `vendored/JUCE-overrides/modules/juce_audio_processors_headless/utilities/juce_VST3ClientExtensions.h` (grep `JUCE-NE-PATCH`). Both differ from pristine 8.0.15; their fingerprints are in `vendored/JUCE-overrides/MANIFEST.txt`, and the checkout used here matched the override column as of `44edf18a` (`2026-11-18`). No entry in this hub touches either file: every symbol cited lives in stock `juce_audio_processors_headless/processors`, `juce_dsp` or `juce_audio_basics` sources.
- **"Compiled against JUCE 8.0.15, date".** The Right snippet was copied byte for byte into one translation unit, with every other Right snippet of this hub, and built against that checkout on that date. Abstract snippet processors were completed and instantiated by the harness, which is kept out of the repo. A compile proves the snippet builds; it does not prove it is allocation-free. Real-time claims cite the JUCE source or the memory slug that backs them. "Illustrative (not compiled)" says why a snippet was not built.
- **Applies to.** Each table is derived with `git grep` over the C++ sources under `plugins/` and `modules/` at the recorded sha, starting from the lint rule's own patterns. Only owners where the pattern occurs are rows. `fixed` needs the fix visible in source; Fixed in is the plugin CHANGELOG version that records it, else "unrecorded". A shared-module row covers that module's consumers.

## Traps

<a id="rt-latency-override"></a>
### getLatencySamples() is non-virtual; report latency with setLatencySamples()

**Symptom:** the processor does not compile: `error: only virtual member functions can be marked 'override'` (the Wrong snippet below, built against JUCE 8.0.15 as a negative control). Without the `override` keyword the method compiles and silently hides the base member, and the host keeps reading the base value.

**Wrong:**

<!-- research-lint: allow latency-override reason="quoted anti-pattern" -->
```cpp
class LatentProcessor : public juce::AudioProcessor
{
public:
    int getLatencySamples() const override { return 64; }
};
```

**Right:** Compiled against JUCE 8.0.15, 2026-11-18.

```cpp
class LatentProcessor : public juce::AudioProcessor
{
public:
    void prepareToPlay (double sampleRate, int) override
    {
        lookAheadSamples = juce::roundToInt (0.005 * sampleRate);   // 5 ms
        setLatencySamples (lookAheadSamples);   // the host reads getLatencySamples()
    }

private:
    int lookAheadSamples = 0;
};
```

**Verified against:** `modules/juce_audio_processors_headless/processors/juce_AudioProcessor.h`: `AudioProcessor::getLatencySamples` is an inline `const noexcept` member that returns the stored value and is not virtual; `AudioProcessor::setLatencySamples` is a public, non-virtual member. Its body in `modules/juce_audio_processors_headless/processors/juce_AudioProcessor.cpp` stores the value and, when it changed, calls `updateHostDisplay` with the latency-changed flag, which is how the host learns of it.

**Detection gate:** the compiler, for the `override` form (Symptom above). The hidden-member form compiles; the lint rule below catches it in docs, and no repo gate catches it in plugin source [UNVERIFIED].

**Applies to:**

As of `44edf18a` (`2026-11-18`), from `git grep` over `plugins/` and `modules/`: no C++ source declares its own `getLatencySamples()` (the rule's declaration patterns have no hit), so there is no table.

The lint does not check this matrix; Phase 33's coverage audit is the next refresh.

**Lint rule:** `latency-override` (error): a `getLatencySamples()` declaration carrying the override keyword, a line that starts by declaring an int-returning `getLatencySamples()`, and prose that tells the reader to override it.

**Memory:** none recorded. No memory file covers this trap, and the rule carries no `memory:` field.

<a id="rt-setlatency-outside-processor"></a>
#### Called from a class that is not the processor

**Symptom:** `setLatencySamples()` is a member of `juce::AudioProcessor`, so a helper class that calls it does not compile: `error: use of undeclared identifier 'setLatencySamples'` (the Wrong snippet below, built against JUCE 8.0.15 as a second negative control). In a doc the same snippet reads as if the helper reports its own latency.

**Wrong:**

<!-- research-lint: allow setlatency-outside-processor reason="quoted anti-pattern" -->
```cpp
struct TruePeakLimiter
{
    void prepare (double sampleRate) { setLatencySamples (juce::roundToInt (0.005 * sampleRate)); }
};
```

**Right:** Compiled against JUCE 8.0.15, 2026-11-18.

```cpp
struct LookAhead   // helper: computes the latency, cannot report it
{
    void prepare (double sampleRate) { samples = juce::roundToInt (0.005 * sampleRate); }
    int getLookAheadSamples() const noexcept { return samples; }
    int samples = 0;
};

class LimiterProcessor : public juce::AudioProcessor
{
public:
    void prepareToPlay (double sampleRate, int) override
    {
        lookAhead.prepare (sampleRate);
        setLatencySamples (lookAhead.getLookAheadSamples());   // the processor reports it
    }

private:
    LookAhead lookAhead;
};
```

**Verified against:** `modules/juce_audio_processors_headless/processors/juce_AudioProcessor.h`: `AudioProcessor::setLatencySamples` is declared on `AudioProcessor` itself, so an unqualified call resolves only inside a subclass.

**Detection gate:** the compiler, for an unqualified call in a helper (Symptom above). The lint rule below catches it in docs.

**Applies to:**

As of `44edf18a` (`2026-11-18`), from `git grep` over `plugins/` and `modules/`: every `setLatencySamples()` call with an argument sits in a processor's `PluginProcessor.cpp`, and no helper class calls it. The rows are the owners whose voice helper returns its oversampler latency to the processor, which reports it.

| Plugin / module | Status | Fixed in | Evidence |
|---|---|---|---|
| O-Bowed | fixed | unrecorded | `plugins/O-Bowed/Source/BowedStringVoice.h` (grep `getOversamplingLatency`) |
| O-Contrabass | fixed | unrecorded | `plugins/O-Contrabass/Source/BowedContrabassVoice.h` (grep `getOversamplingLatency`) |
| O-Reed | fixed | unrecorded | `plugins/O-Reed/Source/ReedWindVoice.h` (grep `getOversamplingLatency`) |
| O-Wind | fixed | unrecorded | `plugins/O-Wind/Source/FluteSynthVoice.h` (grep `getOversamplingLatency`) |

The lint does not check this matrix; Phase 33's coverage audit is the next refresh.

**Lint rule:** `setlatency-outside-processor` (warn): a `setLatencySamples()` call with an argument whose nearest enclosing class or struct line is not an `AudioProcessor` subclass; a call inside a processor class is downgraded to info.

**Memory:** none recorded. No memory file covers this trap, and the rule carries no `memory:` field.

<a id="rt-latency-int-cast"></a>
### Oversampler latency is fractional; round it, never truncate it

**Symptom:** the reported latency is short by a fraction of a sample and a dry path delayed by that integer sits early, so a dry/wet sum loses high end (memory: `critical_juce_oversampling_4x_fir_latency_is_fractional`). Measured in the harness on 2026-11-18: `getLatencyInSamples()` returns 49.0 at 2x and 59.5 at 4x for the steep half-band FIR, 3.1373 at 2x and 4.4327 at 4x for the max-quality polyphase IIR, and 61.0 at 4x steep FIR with `useIntegerLatency` set. A cast to int turns 59.5 into 59.

**Wrong:**

<!-- research-lint: allow latency-int-cast reason="quoted anti-pattern" -->
```cpp
class OversampledProcessor : public juce::AudioProcessor
{
    void prepareToPlay (double, int samplesPerBlock) override
    {
        oversampling.initProcessing ((size_t) samplesPerBlock);
        setLatencySamples ((int) oversampling.getLatencyInSamples());   // 59.5 -> 59
    }
    juce::dsp::Oversampling<float> oversampling { 2, 2, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple };
};
```

**Right:** Compiled against JUCE 8.0.15, 2026-11-18. The harness printed a reported latency of 60 for this processor.

```cpp
class OversampledProcessor : public juce::AudioProcessor
{
public:
    OversampledProcessor()
        : oversampling (2, 2, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true) {}

    void prepareToPlay (double, int samplesPerBlock) override
    {
        oversampling.initProcessing ((size_t) samplesPerBlock);
        exactLatency = oversampling.getLatencyInSamples();     // fractional: 59.5 at 4x FIR
        setLatencySamples ((int) std::round (exactLatency));   // round explicitly, never truncate
        // compensate the dry path with exactLatency, not with the reported integer
    }

private:
    juce::dsp::Oversampling<float> oversampling;
    float exactLatency = 0.0f;
};
```

**Shipped example:** `plugins/O-Prism/Source/dsp/DistortionProcessor.cpp` (grep `firDelay`): the dry path takes the half sample with an integer delay plus a short linear-phase FIR, and the host gets the rounded value.

**Verified against:** `modules/juce_dsp/processors/juce_Oversampling.h`: `Oversampling::getLatencyInSamples` returns `SampleType`, and its doc comment says the value may not be an integer and must be rounded or compensated. `modules/juce_dsp/processors/juce_Oversampling.cpp`: `Oversampling::getUncompensatedLatency` sums each stage's latency divided by the cumulative factor; `Oversampling::getLatencyInSamples` adds the fractional delay only when `useIntegerLatency` was set. Setting it moves the fraction onto the wet path with an interpolating delay rather than removing it; memory records that this delay is not exact at high frequencies (memory: `critical_juce_oversampling_4x_fir_latency_is_fractional`).

**Detection gate:** a 50 % dry/wet sweep at the highest oversampling setting: the sum must be flat to the top octave (memory: `critical_juce_oversampling_4x_fir_latency_is_fractional`). The lint rule below catches the cast in docs.

**Applies to:**

As of `ced260e6` (`2026-11-18`), from `git grep` over `plugins/` and `modules/`: rows are the owners that turn a JUCE oversampler's `getLatencyInSamples()` into a reported integer. `open` truncates with a cast; `fixed` rounds explicitly.

| Plugin / module | Status | Fixed in | Evidence |
|---|---|---|---|
| O-AnalogSaturation | fixed | 1.7.0 | `plugins/O-AnalogSaturation/Source/PluginProcessor.cpp` (grep `std::lround(oversamplerLatency`) |
| O-Bowed | fixed | unrecorded | `plugins/O-Bowed/Source/PluginProcessor.cpp` (grep `std::ceil (voice->getOversamplingLatency`) |
| O-Contrabass | fixed | unrecorded | `plugins/O-Contrabass/Source/PluginProcessor.cpp` (grep `std::ceil(v->getOversamplingLatency`) |
| O-Prism | fixed | 1.30.1 | `plugins/O-Prism/Source/dsp/DistortionProcessor.cpp` (grep `std::lround (exact - firDelay)`) |
| O-Reed | fixed | unrecorded | `plugins/O-Reed/Source/PluginProcessor.cpp` (grep `std::ceil(voice->getOversamplingLatency`) |
| O-Strata | open | unrecorded | `plugins/O-Strata/Source/PluginProcessor.cpp` (grep `static_cast<int> (distortion.getLatencyInSamples`) |
| O-Wind | fixed | unrecorded | `plugins/O-Wind/Source/PluginProcessor.cpp` (grep `std::ceil (firstVoice->getOversamplingLatency`) |
| O-simpleFM | fixed | unrecorded | `plugins/O-simpleFM/Source/PluginProcessor.cpp` (grep `std::round (oversampler->getLatencyInSamples`) |

O-Strata uses the 2x max-quality polyphase IIR (3.1373 measured), so the cast and rounding give the same integer today; the fraction is still uncompensated, and its dry path is not delayed at all (see [rt-drywet-default-ctor](#rt-drywet-default-ctor)).

The lint does not check this matrix; Phase 33's coverage audit is the next refresh.

**Lint rule:** `latency-int-cast` (warn): an `(int)` or `static_cast<int>` applied directly to an oversampler's `getLatencyInSamples()` call.

**Memory:** `critical_juce_oversampling_4x_fir_latency_is_fractional`.

<a id="rt-oversampler-no-chunk"></a>
### The oversampler is sized for the prepared block; split longer host blocks

**Symptom:** a host block longer than the size given to `prepareToPlay()` (an offline bounce, some hosts' first block) makes a Release build write past the oversampler's stage buffers: a crash or corrupted audio, with no assert outside Debug (memory: `pattern_oversampler_overruns_on_oversized_host_block`).

**Wrong:**

<!-- research-lint: allow oversampler-no-chunk reason="quoted anti-pattern" -->
```cpp
void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
{
    juce::dsp::AudioBlock<float> block (buffer);   // the whole host block
    auto up = oversampling.processSamplesUp (block);
    // non-linear processing on up
    oversampling.processSamplesDown (block);
}
```

**Right:** Compiled against JUCE 8.0.15, 2026-11-18. The harness prepared it for 256 samples and fed it one 1024-sample block without fault.

```cpp
class ChunkedProcessor : public juce::AudioProcessor
{
public:
    ChunkedProcessor()
        : oversampling (2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true) {}

    void prepareToPlay (double, int samplesPerBlock) override
    {
        maxBlock = samplesPerBlock;
        oversampling.initProcessing ((size_t) maxBlock);
        setLatencySamples ((int) std::round (oversampling.getLatencyInSamples()));
    }

    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
    {
        juce::dsp::AudioBlock<float> block (buffer);
        const int numSamples = buffer.getNumSamples();   // may exceed maxBlock

        for (int start = 0; start < numSamples; start += maxBlock)
        {
            const int n = juce::jmin (maxBlock, numSamples - start);
            auto sub = block.getSubBlock ((size_t) start, (size_t) n);
            auto up = oversampling.processSamplesUp (sub);
            juce::ignoreUnused (up);   // non-linear processing on up goes here
            oversampling.processSamplesDown (sub);
        }
    }

private:
    juce::dsp::Oversampling<float> oversampling;
    int maxBlock = 0;
};
```

**Shipped example:** `plugins/O-Contrabass/Source/PluginProcessor.cpp` (grep `renderChunk`): a synth plugin renders voices and the master chain per sub-block; `renderNextBlock` with a start and length already dispatches only the MIDI events inside that range.

**Verified against:** `modules/juce_dsp/processors/juce_Oversampling.cpp`: `Oversampling::initProcessing` sizes each stage for the given maximum block times its factor, and each stage's `processSamplesUp` and `processSamplesDown` check the block length against that buffer with a `jassert` only. `Oversampling::processSamplesUp` returns an empty block only when the object is not ready; it never splits or clamps.

**Detection gate:** a fresh instance prepared at 256 samples and fed one 1024-sample block must not crash and must match four 256-sample blocks (memory: `pattern_oversampler_overruns_on_oversized_host_block`). The lint rule below catches unsplit calls in docs.

**Applies to:**

As of `ced260e6` (`2026-11-18`), from `git grep` over `plugins/` and `modules/`: rows are the owners that call `processSamplesUp`. For a voice-owned oversampler the split must happen around the synthesiser's render call.

| Plugin / module | Status | Fixed in | Evidence |
|---|---|---|---|
| O-AnalogSaturation | fixed | 1.7.0 | `plugins/O-AnalogSaturation/Source/PluginProcessor.cpp` (grep `juce::jmin(preparedBlockSize`) |
| O-Bowed | open | unrecorded | `plugins/O-Bowed/Source/PluginProcessor.cpp` (grep `synthesiser.renderNextBlock (buffer, midiMessages, 0, buffer.getNumSamples())`) |
| O-Contrabass | fixed | 1.12.3 | `plugins/O-Contrabass/Source/PluginProcessor.cpp` (grep `renderChunk`) |
| O-Prism | fixed | 1.30.1 | `plugins/O-Prism/Source/PluginProcessor.cpp` (grep `juce::jmin (preparedBlockSize, fxTotal - fxStart)`) |
| O-Reed | open | unrecorded | `plugins/O-Reed/Source/PluginProcessor.cpp` (grep `synthesiser.renderNextBlock(buffer, midi, 0, buffer.getNumSamples())`) |
| O-Strata | open | unrecorded | `plugins/O-Strata/Source/dsp/DistortionProcessor.cpp` (grep `oversampling.processSamplesUp`) |
| O-Wind | open | unrecorded | `plugins/O-Wind/Source/PluginProcessor.cpp` (grep `synthesiser.renderNextBlock (buffer, midiMessages, 0, buffer.getNumSamples())`) |
| O-simpleFM | fixed | unrecorded | `plugins/O-simpleFM/Source/PluginProcessor.cpp` (grep `juce::jmin (maxBlockSize, numSamples - pos)`) |

The lint does not check this matrix; Phase 33's coverage audit is the next refresh.

**Lint rule:** `oversampler-no-chunk` (warn): a call to `processSamplesUp`, and a backticked oversampler class name in prose; a split loop within 15 lines downgrades the hit to info.

**Memory:** `pattern_oversampler_overruns_on_oversized_host_block`.

<a id="rt-drywet-default-ctor"></a>
### A default-constructed DryWetMixer ignores setWetLatency()

**Symptom:** the dry path is not delayed, so dry and wet arrive out of time and the mix combs (memory: `critical_default_drywetmixer_ignores_setwetlatency`). Measured in the harness on 2026-11-18: with a wet latency of 10 and a fully dry mix, a dry impulse comes out at sample 0 from a default-constructed mixer and at sample 10 from a sized one. Nothing asserts.

**Wrong:**

<!-- research-lint: allow drywet-default-ctor reason="quoted anti-pattern" -->
```cpp
juce::dsp::DryWetMixer<float> mixer;   // maximum wet latency 0

void prepare (const juce::dsp::ProcessSpec& spec, float wetLatencySamples)
{
    mixer.prepare (spec);
    mixer.setWetLatency (wetLatencySamples);   // silently ignored
}
```

**Right:** Compiled against JUCE 8.0.15, 2026-11-18. This is the sized mixer from the measurement above.

```cpp
struct LatentWetPath
{
    static constexpr int maxWetLatency = 4096;   // >= any value passed to setWetLatency()

    void prepare (const juce::dsp::ProcessSpec& spec, float wetLatencySamples)
    {
        mixer.prepare (spec);
        mixer.setWetLatency (wetLatencySamples);   // honoured: the dry delay line is sized
    }

    juce::dsp::DryWetMixer<float> mixer { maxWetLatency };
};
```

**Shipped example:** `plugins/O-Bitrot/Source/PluginProcessor.h` (grep `kMaxWetLatencySamples`).

**Verified against:** `modules/juce_dsp/processors/juce_DryWetMixer.h`: the `DryWetMixer` default constructor and `explicit DryWetMixer (int maximumWetLatencyInSamples)`. `modules/juce_dsp/processors/juce_DryWetMixer.cpp`: the default constructor delegates with 0; `DryWetMixer::setWetLatency` only sets the dry delay line's delay; `DryWetMixer::pushDrySamples` copies the dry block straight through when `maximumWetLatencyInSamples` is 0, so that delay is never applied. `DryWetMixer::reset` sizes the dry FIFO to the next power of two of the prepared block, so a sized mixer still needs host blocks no longer than the prepared size (see [rt-oversampler-no-chunk](#rt-oversampler-no-chunk)).

**Detection gate:** a 50 % mix tone sweep: the response must be flat and the phase delay must equal the fully wet delay (memory: `critical_default_drywetmixer_ignores_setwetlatency`). The lint rule below catches the declaration in docs.

**Applies to:**

As of `ced260e6` (`2026-11-18`), from `git grep` over `plugins/` and `modules/`: rows are the owners whose mixer is given a wet latency with `setWetLatency()`, plus O-Prism, which replaced its mixer. Owners that never call `setWetLatency()` have no wet latency to align, and the trap does not apply to them.

| Plugin / module | Status | Fixed in | Evidence |
|---|---|---|---|
| O-Bitrot | fixed | unrecorded | `plugins/O-Bitrot/Source/PluginProcessor.h` (grep `dryWetMixer { kMaxWetLatencySamples }`) |
| O-Emulator | fixed | unrecorded | `plugins/O-Emulator/Source/PluginProcessor.h` (grep `dryWetMixer { kMaxWetLatencySamples }`) |
| O-Marimba | open | unrecorded | `plugins/O-Marimba/Source/BodyResonance.cpp` (grep `dryWetMixer.setWetLatency`) |
| O-Prism | fixed | 1.30.1 | `plugins/O-Prism/Source/dsp/DistortionProcessor.cpp` (grep `dryIntegerDelay`) |
| O-Strata | open | unrecorded | `plugins/O-Strata/Source/dsp/DistortionProcessor.cpp` (grep `dryWetMixer.setWetLatency`) |

O-Marimba passes its convolution's latency, which its own comment in `plugins/O-Marimba/Source/BodyResonance.h` (grep `WR-10`) says is 0 today, so the defect is latent until that latency becomes non-zero.

The lint does not check this matrix; Phase 33's coverage audit is the next refresh.

**Lint rule:** `drywet-default-ctor` (error): a `DryWetMixer<...>` declaration with no constructor argument, or with empty braces.

**Memory:** `critical_default_drywetmixer_ignores_setwetlatency`.
