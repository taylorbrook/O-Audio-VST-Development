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
