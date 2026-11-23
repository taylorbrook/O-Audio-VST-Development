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
last_verified: 2026-11-18
juce_version: "8.0.15"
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
  <!-- research-lint: allow iir-default-ctor reason="the hub's own summary of this trap, stating the fix and linking its entry; not a declaration (33-15 triage of 29 WR-01)" -->
- A default-constructed `IIR::Filter` is first-order; seed real second-order coefficients before `prepare()`, or the first biquad allocates on the audio thread. See [rt-iir-default-ctor](#rt-iir-default-ctor).
- `Coefficients::make*()` heap-allocates; build coefficients on the host thread, or assign `ArrayCoefficients::make*()` in place. See [rt-coeffs-make-rt](#rt-coeffs-make-rt).
- The stock JUCE synthesiser allocates on every voice steal; use the shipped allocation-free port. See [rt-stock-synthesiser](#rt-stock-synthesiser).
- `SmoothedValue::reset()` copies the target into the current value, so a NaN target survives a re-prepare; restore a finite value with `setCurrentAndTargetValue()`. See [rt-smoothedvalue-reset-nan](#rt-smoothedvalue-reset-nan).

## How this hub is verified

- **JUCE source of truth.** Every "Verified against" field cites a JUCE-relative path (`modules/juce_...`) plus a class or member, read from a local JUCE checkout at the pin in `.github/juce-version.txt`. As of `44edf18a` (`2026-11-18`) the pin is 8.0.15. JUCE facts never come from Context7, the JUCE docs site or the JUCE GitHub default branch: those serve a newer major version.
- **The two NE-patched files.** The local checkout carries the project's Note Expression patch in two files, kept in the repo as `vendored/JUCE-overrides/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp` and `vendored/JUCE-overrides/modules/juce_audio_processors_headless/utilities/juce_VST3ClientExtensions.h` (grep `JUCE-NE-PATCH`). Both differ from pristine 8.0.15; their fingerprints are in `vendored/JUCE-overrides/MANIFEST.txt`, and the checkout used here matched the override column as of `44edf18a` (`2026-11-18`). No entry in this hub touches either file: every symbol cited lives in stock `juce_audio_processors_headless/processors`, `juce_dsp` or `juce_audio_basics` sources.
- **"Compiled against JUCE 8.0.15, date".** The Right snippet was copied byte for byte into one translation unit, with every other Right snippet of this hub, and built against that checkout on that date. Abstract snippet processors were completed and instantiated by the harness, which is kept out of the repo. A compile proves the snippet builds; it does not prove it is allocation-free. Real-time claims cite the JUCE source or the memory slug that backs them. "Illustrative (not compiled)" says why a snippet was not built.
- **Applies to.** Each table is derived with `git grep` over the C++ sources under `plugins/` and `modules/` at the recorded sha, starting from the lint rule's own patterns. Only owners where the pattern occurs are rows. `fixed` needs the fix visible in source; Fixed in is the plugin CHANGELOG version that records it, else "unrecorded". `n/a (pattern correct)` marks an owner that never had the defect (its helper returns its latency to the processor); its Fixed in is "n/a". A shared-module row covers that module's consumers.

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
As of `44edf18a` (`2026-11-18`), from `git grep` over `plugins/` and `modules/`: no `AudioProcessor` subclass declares its own `getLatencySamples()` (the rule's declaration patterns have no hit), so there is no table. Two DSP helpers, not processors, declare a `static constexpr int getLatencySamples()` that returns their fixed chunk length; the trap does not cover them. At `762c74d40376`: `plugins/O-Emulator/Source/dsp/FixedChunkFeeder.h` (grep `static constexpr int getLatencySamples() noexcept { return kChunk; }`) and `plugins/O-Texture/Source/DSP/OverlapAddProcessor.h` (grep `static constexpr int getLatencySamples() noexcept { return ACCUM_SIZE; }`).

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
| O-Bowed | n/a (pattern correct) | n/a | `plugins/O-Bowed/Source/BowedStringVoice.h` (grep `getOversamplingLatency`) |
| O-Contrabass | n/a (pattern correct) | n/a | `plugins/O-Contrabass/Source/BowedContrabassVoice.h` (grep `getOversamplingLatency`) |
| O-Reed | n/a (pattern correct) | n/a | `plugins/O-Reed/Source/ReedWindVoice.h` (grep `getOversamplingLatency`) |
| O-Wind | n/a (pattern correct) | n/a | `plugins/O-Wind/Source/FluteSynthVoice.h` (grep `getOversamplingLatency`) |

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
        maxBlock = juce::jmax (1, samplesPerBlock);   // 0 would stall the loop below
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
    int maxBlock = 512;   // never 0: a processBlock before prepareToPlay must still advance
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

O-Marimba passes its convolution's latency, which its own comment in `plugins/O-Marimba/Source/BodyResonance.cpp` (grep `WR-10`) says is 0 today, so the defect is latent until that latency becomes non-zero.

The lint does not check this matrix; Phase 33's coverage audit is the next refresh.

**Lint rule:** `drywet-default-ctor` (error): a `DryWetMixer<...>` declaration with no constructor argument, or with empty braces.

**Memory:** `critical_default_drywetmixer_ignores_setwetlatency`.

<a id="rt-iir-default-ctor"></a>
### A default-constructed IIR filter is first-order

**Symptom:** the first biquad assignment changes the filter's order, and the next processed sample re-sizes the filter state with a heap allocation on the audio thread (memory: `critical_iir_filter_default_ctor_is_first_order`). Measured in the harness on 2026-11-18: a default filter reports order 1 and order 2 after one `ArrayCoefficients::makeLowPass` assignment. Using `ArrayCoefficients` does not prevent this allocation.

**Wrong:**
<!-- research-lint: allow iir-default-ctor reason="quoted anti-pattern" -->
```cpp
juce::dsp::IIR::Filter<float> lowpass;   // coefficients (1, 0, 1, 0): first-order

void prepare (const juce::dsp::ProcessSpec& spec) { lowpass.prepare (spec); }

void process (double fs, float cutoff)   // audio thread: order 1 -> 2, the next sample allocates
{
    *lowpass.coefficients = juce::dsp::IIR::ArrayCoefficients<float>::makeLowPass (fs, cutoff);
}
```

**Right:** Compiled against JUCE 8.0.15, 2026-11-18. The harness read order 2 after `prepare` and an update.
```cpp
struct SidechainHighPass
{
    juce::dsp::IIR::Filter<float> filter;   // default-constructed: first-order until seeded

    void prepare (const juce::dsp::ProcessSpec& spec)   // host thread
    {
        // seed real second-order coefficients before prepare(), so the order never changes later
        *filter.coefficients = juce::dsp::IIR::ArrayCoefficients<float>::makeHighPass (
            spec.sampleRate, (float) (0.25 * spec.sampleRate), 0.707f);
        filter.prepare (spec);
    }

    void setCutoff (double sampleRate, float hz)   // audio thread: same order, assigned in place
    {
        *filter.coefficients = juce::dsp::IIR::ArrayCoefficients<float>::makeHighPass (sampleRate, hz, 0.707f);
    }
};
```

**Verified against:** `modules/juce_dsp/processors/juce_IIRFilter_Impl.h`: the `IIR::Filter::Filter` default constructor installs `Coefficients (1, 0, 1, 0)`, four values, so order 1. `IIR::Filter::reset` calls `memory.malloc` whenever the coefficients' order differs from the stored order; `IIR::Filter::prepare` is only `reset()`; `IIR::Filter::check`, run by every process call, calls `reset()` when the order changed. `modules/juce_dsp/processors/juce_IIRFilter.h` declares these members.

**Detection gate:** an allocation gate that hooks `malloc` itself, not `operator new`: the state block is a `HeapBlock` (memory: `critical_iir_filter_default_ctor_is_first_order`). The lint rule below catches the declaration in docs.

**Applies to:**
As of `c3c1ca6b` (`2026-11-18`), from `git grep` over `plugins/` and `modules/`: rows are the owners of a default-constructed filter member whose order handling was settled from source. `fixed` sets the final order and re-sizes the state on the host thread; `open` first changes the order on the audio thread. Not yet classified at this sha (same declaration, order handling not traced): O-AnalogSaturation, O-Bitrot, O-Bowed, O-Contrabass, O-Polystutter, O-Reed, O-ReverseDelay, O-Wind, O-simplePhysicalModelSynth. O-MultiBandCompressor was classified at `762c74d40376` (2026-11-22): its crossover, phase-match and key filters are prepared first-order, then seeded with second-order taps, and `prepareToPlay` resets every one of them after the seed, so the state is re-sized on the host thread.

| Plugin / module | Status | Fixed in | Evidence |
|---|---|---|---|
| O-Bass | fixed | unrecorded | `plugins/O-Bass/Source/DSP/HarmonicGenerator.cpp` (grep `outputBandpassLow.coefficients = hpCoeffs`) |
| O-Chorus | fixed | unrecorded | `plugins/O-Chorus/Source/DSP/ChorusEngine.cpp` (grep `*toneFilterL.coefficients = *initCoeffs`) |
| O-Comp | fixed | 1.10.1 | `plugins/O-Comp/Source/PluginProcessor.cpp` (grep `scHPF[i].prepare(scSpec)`) |
| O-Detune | open | unrecorded | `plugins/O-Detune/Source/PluginProcessor.cpp` (grep `*focusHighPassL.coefficients = *highPassCoeffs`) |
| O-Emulator | fixed | unrecorded | `plugins/O-Emulator/Source/dsp/ConsoleResampler.cpp` (grep `refcount-only swap`) |
| O-Gain | fixed | unrecorded | `plugins/O-Gain/Source/PluginProcessor.cpp` (grep `preL.coefficients = pre;`) |
| O-Lyrica | fixed | unrecorded | `plugins/O-Lyrica/Source/DSP/BodyResonance.cpp` (grep `sizes filter state for order 2`) |
| O-MultiBandCompressor | fixed | unrecorded | `plugins/O-MultiBandCompressor/Source/DSP/CrossoverNetwork.h` (grep `seedCoefficientStorage();`), `plugins/O-MultiBandCompressor/Source/PluginProcessor.cpp` (grep `multibandProcessor.reset();`, `dryPhaseMatch.reset();`) |
| O-Orbit | open | unrecorded | `plugins/O-Orbit/Source/DSP/DistanceModel.h` (grep `*lpf.coefficients = juce::dsp::IIR::ArrayCoefficients<float>::makeLowPass`) |

The lint does not check this matrix; Phase 33's coverage audit is the next refresh.

**Lint rule:** `iir-default-ctor` (warn): a filter member or array declared with no constructor argument, and the backticked filter class in prose; a Corrected callout linking this anchor, or a note that real second-order coefficients are seeded before `prepare (`, within 10 lines downgrades the hit to info; a bare link to this anchor does not.

**Memory:** `critical_iir_filter_default_ctor_is_first_order`.

<a id="rt-coeffs-make-rt"></a>
### Coefficients::make functions allocate; keep them off the audio thread

**Symptom:** each call creates a new ref-counted coefficients object on the heap, and the object it replaces may be freed on the same thread: an allocation per changed block during automation (memory: `pattern_arraycoefficients_rt_safe_iir`).

**Wrong:**
<!-- research-lint: allow coeffs-make-rt reason="quoted anti-pattern" -->
```cpp
void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
{
    *filter.coefficients = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (fs, freq, q, gain);
}
```

**Right:** Compiled against JUCE 8.0.15, 2026-11-18.
<!-- research-lint: allow iir-default-ctor reason="the entry's compiled Right snippet: prepare() assigns second-order ArrayCoefficients before filter.prepare(), so the member is seeded" -->
```cpp
struct PeakBand
{
    using ArrayCoeffs = juce::dsp::IIR::ArrayCoefficients<float>;

    void prepare (const juce::dsp::ProcessSpec& spec)   // host thread
    {
        sampleRate = spec.sampleRate;
        *filter.coefficients = ArrayCoeffs::makePeakFilter (sampleRate, 1000.0f, 0.707f, 1.0f);
        filter.prepare (spec);
    }

    void update (float freq, float q, float gain)   // audio thread: a stack array, assigned in place
    {
        *filter.coefficients = ArrayCoeffs::makePeakFilter (sampleRate, freq, q, gain);
    }

    juce::dsp::IIR::Filter<float> filter;   // order pinned to 2: seeded before prepare() above
    double sampleRate = 44100.0;
};
```

<!-- research-lint: allow coeffs-make-rt reason="the entry's Verified against prose cites the allocating maker as JUCE source evidence; it is not code to follow" -->
**Verified against:** `modules/juce_dsp/processors/juce_IIRFilter.cpp`: `IIR::Coefficients::makePeakFilter` (like every `Coefficients` maker) returns `*new Coefficients (ArrayCoeffs::makePeakFilter (...))`, and `IIR::ArrayCoefficients::makePeakFilter` returns a `std::array`. `modules/juce_dsp/processors/juce_IIRFilter_Impl.h`: `IIR::Coefficients::assignImpl`, used by the `std::array` assignment operator, calls `clearQuick` and `ensureStorageAllocated` with at least 8, so assigning in place reuses storage that already exists. The assignment must go through that operator: copying raw taps over the stored values breaks, because the stored form has `a0` divided out (memory: `pattern_arraycoefficients_rt_safe_iir`).

**Detection gate:** an allocation gate whose stimulus automates the filter parameters, so coefficients change during the measured blocks [UNVERIFIED]. The lint rule below catches maker calls in docs.

**Applies to:**
As of `c3c1ca6b` (`2026-11-18`), from `git grep` over `plugins/` and `modules/`: rows are the owners that call a `Coefficients` maker. `open` calls it on the audio thread; `fixed` calls it only in a prepare function on the host thread.

| Plugin / module | Status | Fixed in | Evidence |
|---|---|---|---|
| O-AnalogSaturation | fixed | unrecorded | `plugins/O-AnalogSaturation/Source/PluginProcessor.cpp` (grep `transformerLFBumpCoeffs[q] =`) |
| O-Bass | fixed | unrecorded | `plugins/O-Bass/Source/DSP/HarmonicGenerator.cpp` (grep `auto hpCoeffs`) |
| O-Chorus | fixed | unrecorded | `plugins/O-Chorus/Source/DSP/ChorusEngine.cpp` (grep `auto initCoeffs`) |
| O-Contrabass | fixed | unrecorded | `plugins/O-Contrabass/Source/DSP/BowNoiseGenerator.h` (grep `*bodyBand.coefficients`) |
| O-Detune | open | unrecorded | `plugins/O-Detune/Source/PluginProcessor.cpp` (grep `auto highPassCoeffs`) |
| O-Marimba | open | unrecorded | `plugins/O-Marimba/Source/PluginProcessor.cpp` (grep `eqUnit.process(buffer);`); runs the module row below |
| O-MultiBandCompressor | fixed | unrecorded | `plugins/O-MultiBandCompressor/Source/DSP/Compressor.h` (grep `on the host thread`) |
| O-Wind | fixed | unrecorded | `plugins/O-Wind/Source/DSP/StereoWidth.h` (grep `decorrelator.coefficients`) |
| `modules/effects/analog-eq-unit` | open | unrecorded | `modules/effects/analog-eq-unit/cpp/AnalogEQUnit.h` (grep `using IIRCoefficients`) |

The module and O-Marimba rows were added at `762c74d40376` (2026-11-22). The module's `process()` rebuilds each changed band through the allocating maker under the local alias `IIRCoefficients`, whose spelling the lint rule below does not match; it forked from O-AnalogEQ before that plugin's real-time fixes, as [analog-eq-modelling](analog-eq-modelling.md) records.

The lint does not check this matrix; Phase 33's coverage audit is the next refresh.

**Lint rule:** `coeffs-make-rt` (warn): a `Coefficients` maker call that is not the `ArrayCoefficients` form; a note within 10 lines that the call runs on, from or to the message thread, or off the audio thread, downgrades it to info; a mention of the audio thread or of allocation does not.

**Memory:** `pattern_arraycoefficients_rt_safe_iir`.

<a id="rt-stock-synthesiser"></a>
### The stock Synthesiser allocates on every voice steal

**Symptom:** with note stealing on (the default), every steal frees and re-allocates the steal list on the audio thread (memory: `critical_juce_synthesiser_voice_steal_allocates`). An allocation gate sees it only when its stimulus holds more notes than there are voices.

**Wrong:**
<!-- research-lint: allow stock-synthesiser reason="quoted anti-pattern" -->
```cpp
juce::Synthesiser synth;   // stealing is enabled by default
```

**Right:** Compiled against JUCE 8.0.15, 2026-11-18, with the repo copy of the port on the include path.
```cpp
struct SynthEngine
{
    WtSynthesiser synth;   // the shipped port: same steal policy, steal list on the stack

    void prepare (double sampleRate)   // host thread: add voices and sounds here, never while rendering
    {
        synth.setCurrentPlaybackSampleRate (sampleRate);
        synth.setNoteStealingEnabled (true);
        jassert (synth.getNumVoices() <= WtSynthesiser::kMaxStealVoices);
    }

    void render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi)
    {
        synth.renderNextBlock (buffer, midi, 0, buffer.getNumSamples());
    }
};
```

**Shipped example:** `plugins/O-simpleWavetable/Source/WtSynthesiser.h` (grep `kMaxStealVoices`): a line-for-line port of the stock steal policy over a fixed array of 64 voice pointers. Copy the file; a synth with more voices than that needs the constant raised.

**Verified against:** `modules/juce_audio_basics/synthesisers/juce_Synthesiser.cpp`: `Synthesiser::addVoice` pre-sizes `usableVoicesToStealArray` with `ensureStorageAllocated`, and `Synthesiser::findVoiceToSteal` starts with `usableVoicesToStealArray.clear()` and then adds each candidate. `modules/juce_core/containers/juce_Array.h`: `Array::clear` frees the storage (`setAllocatedSize` with 0), so the pre-sizing lasts only until the first steal.

**Detection gate:** an allocation gate whose stimulus plays more notes than the voice count, so a steal happens inside the measured blocks (memory: `critical_juce_synthesiser_voice_steal_allocates`). The lint rule below catches the declaration in docs.

**Applies to:**
As of `c3c1ca6b` (`2026-11-18`), from `git grep` over `plugins/` and `modules/`: rows are the owners that declare the stock class or subclass it and still call its `findVoiceToSteal`. No owner of the stock class disables stealing. The MPE class has the same trap: `juce::MPESynthesiser::findVoiceToSteal` in `modules/juce_audio_basics/mpe/juce_MPESynthesiser.cpp` also starts with `usableVoicesToStealArray.clear()` after `addVoice` pre-sized it (JUCE 8.0.15, code-read, not measured). That class steals nothing by default (`shouldStealVoices { false }` in `juce_MPESynthesiser.h`), so only MPE owners that turn stealing on are rows: O-Contrabass and O-Formant; O-Bowed keeps the default. The MPE rows, the O-Prism row and the O-simpleWavetable "Fixed in" cell were re-read at `762c74d40376` (2026-11-22).

| Plugin / module | Status | Fixed in | Evidence |
|---|---|---|---|
| O-Bassoon | open | unrecorded | `plugins/O-Bassoon/Source/BassoonSynthesiser.h` (grep `findVoiceToSteal (sound, channel, noteNumber)`) |
| O-Bells | open | unrecorded | `plugins/O-Bells/Source/PluginProcessor.h` (grep `Synthesiser synthesiser`) |
| O-Contrabass | open | unrecorded | MPE class: `plugins/O-Contrabass/Source/OContrabassMPESynthesiser.h` (grep `class OContrabassMPESynthesiser : public juce::MPESynthesiser`), `plugins/O-Contrabass/Source/PluginProcessor.cpp` (grep `synth.setVoiceStealingEnabled (true);`) |
| O-Formant | open | unrecorded | MPE class: `plugins/O-Formant/Source/PluginProcessor.h` (grep `class FormantSynthesiser : public juce::MPESynthesiser`), `plugins/O-Formant/Source/PluginProcessor.cpp` (grep `synthesiser.setVoiceStealingEnabled (true);`) |
| O-IntonationPad | open | unrecorded | `plugins/O-IntonationPad/Source/PluginProcessor.h` (grep `Synthesiser synthesiser`) |
| O-Lyrica | open | unrecorded | `plugins/O-Lyrica/Source/PluginProcessor.h` (grep `Synthesiser synthesiser`) |
| O-Marimba | open | unrecorded | `plugins/O-Marimba/Source/PluginProcessor.h` (grep `Synthesiser synthesiser`) |
| O-MicrotonalSampler | open | unrecorded | `plugins/O-MicrotonalSampler/Source/PluginProcessor.h` (grep `findVoiceToSteal (sound.get()`) |
| O-Prism | open | unrecorded | `plugins/O-Prism/Source/PluginProcessor.h` (grep `struct PrismSynthesiser final`): a subclass that overrides only `renderVoices` and keeps the default stealing |
| O-Strata | open | unrecorded | `plugins/O-Strata/Source/PluginProcessor.h` (grep `Synthesiser synthesiser`) |
| O-Wind | open | unrecorded | `plugins/O-Wind/Source/PluginProcessor.h` (grep `Synthesiser synthesiser`) |
| O-simpleAdditive | open | unrecorded | `plugins/O-simpleAdditive/Source/PluginProcessor.h` (grep `Synthesiser synth`) |
| O-simpleFM | open | unrecorded | `plugins/O-simpleFM/Source/PluginProcessor.h` (grep `Synthesiser synth`) |
| O-simpleGrain | open | unrecorded | `plugins/O-simpleGrain/Source/PluginProcessor.h` (grep `Synthesiser synth`) |
| O-simplePhysicalModelSynth | open | unrecorded | `plugins/O-simplePhysicalModelSynth/Source/PluginProcessor.h` (grep `Synthesiser synth`) |
| O-simpleSampler | open | unrecorded | `plugins/O-simpleSampler/Source/PluginProcessor.h` (grep `Synthesiser synth`) |
| O-simpleSubtractive | open | unrecorded | `plugins/O-simpleSubtractive/Source/PluginProcessor.h` (grep `Synthesiser synth`) |
| O-simpleWavetable | fixed | 1.0.0 | `plugins/O-simpleWavetable/Source/PluginProcessor.h` (grep `WtSynthesiser synth`); `plugins/O-simpleWavetable/CHANGELOG.md` 1.0.0 (grep `An allocation-free voice-steal port replaces`); 1.0.1 changed only the port's iteration |

The lint does not check this matrix; Phase 33's coverage audit is the next refresh.

Related: the steal order, the port's design and each plugin's steal policy are in [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md); the two sample instruments on the stock class (O-simpleSampler and O-MicrotonalSampler) and their hard-stop steals are in [sampler-beatmaker-design](sampler-beatmaker-design.md); the allocation-gate blind spots that matter when proving a fix (count calls, not addresses; a global operator-new counter misses malloc-backed heap blocks) are in [test-gate-map](test-gate-map.md), group "Allocation / RT".

**Lint rule:** `stock-synthesiser` (warn): the stock class named with its namespace, a bare member declaration of it, and the class name backticked on its own in prose.

**Memory:** `critical_juce_synthesiser_voice_steal_allocates`.

<a id="rt-smoothedvalue-reset-nan"></a>
### SmoothedValue::reset() does not clear a NaN target

**Symptom:** after a NaN reaches a smoother's target, a re-prepare that calls `reset()` leaves the current value NaN, so the output stays silent or NaN after the source of the NaN is gone (memory: `critical_smoothedvalue_reset_does_not_clear_a_nan`). Measured in the harness on 2026-11-18: with a NaN target, the current value is NaN after `reset()`; a following `setTargetValue (0.5f)` with a 50 ms ramp at 48 kHz yields 2399 NaN samples, then 0.5. Source differs from memory: the memory says the smoother returns NaN for the life of the object, but in 8.0.15 the next finite `setTargetValue` recovers it at the end of one ramp, because `getNextValue` assigns the target on the last step. It stays NaN while NaN keeps arriving, or while no new target is set.

**Wrong:**
```cpp
void prepareToPlay (double sampleRate, int) override
{
    gain.reset (sampleRate, 0.05);   // keeps a NaN target and copies it into the current value
}
```

**Right:** Compiled against JUCE 8.0.15, 2026-11-18. The harness poisoned the smoother with NaN and read 1.0 after `prepare`.
```cpp
struct OutputGain
{
    juce::SmoothedValue<float> gain;

    void prepare (double sampleRate)
    {
        gain.reset (sampleRate, 0.05);   // keeps the target, so a NaN target survives it
        restoreIfNotFinite();
    }

    void restoreIfNotFinite()   // also safe on the audio thread: no allocation
    {
        if (! std::isfinite (gain.getCurrentValue()) || ! std::isfinite (gain.getTargetValue()))
            gain.setCurrentAndTargetValue (1.0f);   // a known finite value
    }
};
```

**Verified against:** `modules/juce_audio_basics/utilities/juce_SmoothedValue.h`: `SmoothedValue::reset` with a sample rate forwards to `reset` with a step count, which calls `setCurrentAndTargetValue` with the current target. `SmoothedValueBase::setCurrentAndTargetValue` sets both values; `SmoothedValue::setTargetValue` returns early when `approximatelyEqual (newValue, this->target)` holds. For finite values that is a tolerance compare; `approximatelyEqual` in `modules/juce_core/maths/juce_MathsFunctions.h` falls back to `exactlyEqual` when either value is not finite, so a NaN target never matches; `SmoothedValue::getNextValue` sets the current value to the target on the last ramp step.

**Detection gate:** render after a re-prepare and assert on the rendered output, not on the upstream state, as `plugins/O-Prism/tests/fx_mod_nan_check.cpp` does (grep `D2`); CI pluginval at strictness 10 fuzzes parameters and reports NaN in the buffer (memory: `pattern_ci_pluginval10_catches_latent_nan`).

**Applies to:**
As of `c3c1ca6b` (`2026-11-18`), from `git grep` over `plugins/` and `modules/` for `setCurrentAndTargetValue` within three lines of `std::isfinite` or `std::isnan`: one owner restores a finite value. Smoothers that are only `reset()` are not rows, because whether a NaN can reach them is not visible to a grep; the trap is not lint-detectable either.

| Plugin / module | Status | Fixed in | Evidence |
|---|---|---|---|
| O-Formant | fixed | unrecorded | `plugins/O-Formant/Source/FormantVoice.cpp` (grep `std::isfinite (sfgT) ? sfgT : 1.0f`) |

The lint does not check this matrix; Phase 33's coverage audit is the next refresh.

**Lint rule:** none (not pattern-detectable). A `reset()` call looks the same whether or not it is meant to clear a NaN, so no rule can tell the trap from normal use.

**Memory:** `critical_smoothedvalue_reset_does_not_clear_a_nan`.
