# Stage 2.1: DSP — Sample engine core + factory kit — Research

**Researched:** 2026-11-19 · **Domain:** one-shot sample engine (router, voice ring, mip + polyphase sinc reader, pad strip) + offline factory-kit render tool
**Confidence:** HIGH for repo and JUCE facts. Every one was read in this session from repo files or the local JUCE 8.0.15 source. MEDIUM for the kit-size estimate: it comes from a numpy approximation of the Beatmaker voices, encoded with the real `flac` CLI.
**Scope:** `CONTEXT-2.1.md` + ROADMAP Phase 2.1 + ARCHITECTURE §1–5, §9 are authoritative and are not restated. This file answers the three open questions and lists what the planner needs that the contracts don't say.

<user_constraints>
## User Constraints (from CONTEXT-2.1.md, locked)
- Engine = ARCHITECTURE components 1–5 + 9 exactly. Do not reopen DSP choices (see Finding F4: the one flagged trade-off goes to the user and is not changed here).
- Synchronous loader subset, simple retire list. CC 120/123 is a hard-stop stub.
- Factory IDs `factory:v1/{kick, sidestick, snare, clap, snare2, lowfloortom, closedhat, highfloortom, pedalhat, lowtom, openhat, lowmidtom, himidtom, crash, hightom, ride}` (`PluginProcessor.cpp:281`). FLACs `Source/samples/factory/<slug>.flac` → symbols `<slug>_flac`. `_Samples` keeps `NAMESPACE BinaryData`.
- Kit: **lean 808**. New RimVoice + CymbalVoice are tool-only. **Listen checkpoint before the FLACs are committed** (one tweak round).
- Render spec: 48 k mono, −1 dBFS peak, −72 dBFS trim + 5 ms fade, 24-bit FLAC, **hard cap 1.5 MB** (target ≤ 1.2 MB). Length budget: kick ≤ 1.2 s, toms ≤ 0.8 s, cymbals ≤ 2.5 s.
- The tool `#include`s `O-simpleBeatmaker/Source/DrumVoiceEngine.h` read-only and is not part of the plugin build.
- Zero audio-thread allocations. Path-scoped commits.
</user_constraints>

## Summary

1. **Beatmaker `decay01` sets a 1/e time constant τ, not a decay-to-silence time.** A −72 dB trim lands at **8.3 τ**. "High kick decay" (decay01 ≥ 0.5, τ ≥ 0.63 s) gives a 5 s+ natural tail and breaks the 1.2 s kick budget. Toms at decay01 = 0 already ring 0.65 s. To get boom *and* a length budget, the tool needs a **per-pad max length with a raised-cosine end fade**, alongside the −72 dB trim.
2. **Size fits.** A prototype kit with lean-808 values and per-pad caps comes to **13.8 s → 1.09 MB** of 24-bit FLAC. A no-cap variant comes to 0.99 MB. Noise voices dominate: crash + ride + open hat ≈ 57% of the bytes. FLAC level 5 vs 8 differs by < 2%, so the JUCE default is fine. No change to the trim threshold is needed.
3. **The render harness gets the factory kit for free.** `ouaricon_add_processor_console` forwards every non-`juce::`, non-`*UIResources` link, so `O-simpleDrumMachine_Samples` is linked into `tests/render-harness`.
4. **`juce::MidiMessageCollector` is not RT-clean on the audio side.** It takes a `CriticalSection`, re-times events by wall-clock ms (non-deterministic offline), and `addEvent` into the host's `MidiBuffer` can grow it. Recommend a lock-free SPSC FIFO instead (F5). There's no UI in 2.1, so this can also wait until 3.1.
5. **Mip selection `L = ceil(log2 r)` drops the top octave for any r > 1.** At Tune +1 st a hat is band-limited to ~10 kHz, against ~21 kHz at Tune 0. This is a contract-level trade-off and is flagged for the user (F4), not changed.

## Findings

### Q1. Lean-808 starting values (Beatmaker 1.6.0 `DrumVoiceEngine.h`)

Voice mappings, verified in the header:

| Voice | Mapping |
|---|---|
| Kick `:93` | f = 50·2^(t/12) Hz; τ_amp = 0.05 + 1.15·d; pitch sweep τ 30 ms, depth f·(0.5 + 2.5·tone); click 1.5 ms noise × 0.5·tone |
| Tom `:150` | f = 120·2^(t/12); τ = 0.08 + 0.6·d; pitch depth f·(0.2 + tone); τ_p 45 ms |
| Snare `:199` | 180/330 Hz × 2^(t/12) sines (body mix 1 − 0.6·tone); BP noise at 1500 + 2500·tone Hz, mix = tone; τ_body = 0.05 + 0.3·d, τ_noise = 0.04 + 0.25·d |
| Clap `:266` | 3 re-bursts (8 ms) spaced 6 + 10·tone ms; BP 900 + 1500·tone; tail τ 0.05 + 0.35·d; tune ignored |
| Hat `:335` | HP noise, cutoff clamp(7000·2^(t/12), 3–12 k), res 0.5 + 0.6·tone, gain 0.5 + 0.5·tone; closed τ 15 + 80·d ms; **open τ 150 + 550·d ms and open ignores tune/tone** |

Velocity gain is `0.25 + 0.75·vel/127`, so **render at vel 127**, which gives gain 1. Use `levelDb = 0`. Normalisation absorbs the rest.

**Starting values** (the ear check finalises them). τ, natural −72 dB length and cap are in seconds:

| Pad | Voice | tune | decay01 | tone01 | τ | natural | cap |
|---|---|---|---|---|---|---|---|
| kick | Kick | −1 | 0.22 | 0.15 | 0.30 | 2.5 | **1.2** |
| sidestick | Rim (new) | — | — | — | 12/8 ms | 0.09 | 0.3 |
| snare | Snare | −2 | 0.35 | 0.35 | 0.155 | 1.25 | 0.6 |
| clap | Clap | — | 0.40 | 0.50 | 0.19 | 1.36 | 0.6 |
| snare2 | Snare | +2 | 0.20 | 0.60 | 0.11 | 0.86 | 0.45 |
| toms ×6 | Tom −7/−4/0/+3/+6/+9 | | 0.17 | 0.25 | 0.18 | 1.5 | **0.8** |
| closedhat | Hat closed | −2 | 0.30 | 0.30 | 0.039 | 0.32 | 0.4 |
| pedalhat | Hat closed | −4 | 0.15 | 0.15 | 0.027 | 0.22 | 0.3 |
| openhat | Hat open | (−2 via closed) | 0.50 | (0.30 via closed) | 0.425 | 3.4 | 1.0 |
| crash | Cymbal (new) | — | — | — | 0.6 | 4.8 | **2.5** |
| ride | Cymbal (new) | — | — | — | 0.4, BP 4.2 k + ping | 3.3 | 2.0 |

Notes:
- The lean-808 goals map to the table as follows:
  - Kick: low tone → small sweep (~44 Hz) and click 0.075.
  - Snare: tone 0.35 → mostly body, BP at 2.4 kHz.
  - Hats: tune −2/−4 → darker.
  - Toms: τ 0.18 vs the Beatmaker default.
- Cymbal oscillators: the 808 square bank is 205.3, 304.4, 369.6, 522.7, 540, 800 Hz. Sum the 6 naive squares, then BP 3.4 k (Q ~1) → HP 7 k.
  - Aliasing from naive squares at 48 k sits under the HP noise floor in the prototype. If the ear check hears it, render at 96 k and decimate. The tool runs offline, so cost doesn't matter.
- Rim: 500 Hz τ 12 ms + 1700 Hz τ 8 ms (0.6) + 1 ms noise click (0.5).

### Q2. FLAC size vs. the 1.2 MB target (measured)

Prototype method: `scratchpad/kit/proto.py`, numpy re-implementation of the five Beatmaker voices plus Rim/Cymbal, then `flac -5/-8` on 24-bit 48 k mono.

| Variant | Total length | FLAC −8 | Biggest |
|---|---|---|---|
| Lean 808 + caps (table above) | 13.8 s | **1.09 MB** | crash 275 k, ride 214 k, open hat 134 k |
| τ sized so −72 dB lands inside budget (no caps) | 13.3 s | 0.99 MB | crash 234 k, ride 183 k |

- Tonal voices compress about 5:1: a 1.2 s kick is 28 kB and each tom ~22 kB. Noise voices barely compress: 24-bit noise ≈ 22 bits/sample until it decays.
- **Bytes are driven by cymbal/open-hat length, not kick/tom length.** If the ear check lengthens anything, the first lever is crash 2.5 → 2.0 s (−55 kB).
- The ~12 s length budget is soft (13.8 s here). The byte cap is the hard gate.
- JUCE `FlacAudioFormat` uses libFLAC's default level unless `withQualityOptionIndex(n > 0)` is set (`juce_FlacAudioFormat.cpp:417`). The level makes no meaningful difference, so leave the default.
- **No change to the −72 dBFS trim is needed.**

### Q3. Audition file
Write it to `tools/render-factory-kit/out/audition.wav` (gitignore `out/`):
- 48 k, 24-bit, mono.
- All 16 pads in GM order, onsets every 0.6 s. Cymbals (14, 16) get their full length before the next onset. Add 1 s of silence at the end.
- The tool prints the per-pad table (length, natural −72 length, bytes, total vs cap) and then `afplay`/`open` hints.
- The tool takes `--audition-only` (no FLAC write) and `--write` (FLACs + json). This makes the listen checkpoint a natural stop between the two runs.

### Q4. Tool build wiring
- Root `CMakeLists.txt:47-57` auto-adds every `plugins/*/CMakeLists.txt`. Release CI configures only the tagged plugin.
- Add `option(OSDM_BUILD_KIT_TOOL "…" OFF)` + `add_subdirectory(tools/render-factory-kit)` to the plugin CMake. Default OFF, so neither CI nor the plugin build ever sees Beatmaker.
- The tool target:
  - `juce_add_console_app(osdm-render-factory-kit …)`.
  - `juce_generate_juce_header(...)`. `DrumVoiceEngine.h` and `BeatmakerIDs.h` both `#include <JuceHeader.h>`, and Beatmaker's `Source/` has no `JuceHeader.h` of its own (verified), so the tool's generated header is the one picked up.
  - Include dir `${CMAKE_SOURCE_DIR}/plugins/O-simpleBeatmaker/Source`.
  - Link `juce_audio_formats`, `juce_dsp` (the Snare/Clap/Hat use `dsp::StateVariableTPTFilter`), and `juce_audio_basics`.
- `factory-kit.json`:
  - Record the Beatmaker version from `O-simpleBeatmaker/CMakeLists.txt:18`, currently `1.6.0`. The tool can bake it in at configure time with `file(STRINGS … REGEX)`.
  - Record per pad: voice, tune/decay/tone, cap, noise seed, length, and bytes.
- The plugin's `_Samples` SOURCES get the 16 FLACs. Keep `factory-kit.json` in the target: it is harmless and documents the kit in the binary.

### Q5. Harness linkage
`scripts/param-dump/ParamDump.cmake` (`ouaricon_add_processor_console`, link loop):
- It forwards every plugin PRIVATE link that is a target and not `juce::*` or `*UIResources`. So `O-simpleDrumMachine_Samples` **is** linked, and the harness exercises the real factory decode.
- The comment there ("binary-data targets, which only the editor reads") is stale. Behaviour is what we want, so no change is needed.
- `tests/render-harness/main.cpp` registers as a second `ouaricon_add_processor_console(... render-harness)` call under the existing `OUARICON_BUILD_TESTS AND APPLE` block.

### Q6. JUCE 8.0.15 API pins
- `AudioFormatManager::createReaderFor (std::unique_ptr<InputStream>)` (`juce_AudioFormatManager.h:149`). The O-simpleSampler `decodeAndPublish` pattern (MemoryInputStream, `false` = don't copy) is the template.
- `FlacAudioFormat::getPossibleBitDepths()` = {16, 24}. A writer is created via `AudioFormatWriterOptions{}.withSampleRate().withNumChannels(1).withBitsPerSample(24)`. The O-simpleGrain `encodeSessionCopy` (`PluginProcessor.cpp:613`) is the template.
- `FilterDesign<float>::designFIRLowpassKaiserMethod (freq, fs, normalisedTransitionWidth, dB)` (`juce_FilterDesign.cpp:74`) **derives the order**: `order = ceil((−dB − 7.95) / (2.285·tw·2π))`. **"63 taps" (ARCHITECTURE §Mip construction) and "≥ 80 dB" are not both achievable** with the needed transition.
  - For decimate-by-2 with passband 0.2·fs_in and stopband 0.25·fs_in: call `(0.225·fs, fs, 0.05, −90)` → order 105 → 106 taps.
  - **Force an even order (odd tap count)** so the group delay `(N−1)/2` is an integer. Then `pos_L = pos_0 / 2^L` aligns exactly when decimating at indices 0, 2, 4….
  - The FIR runs offline, so tap count doesn't matter for cost.
- Sinc table: `dsp::WindowingFunction<float>::fillWindowingTables (…, kaiser, false, 8.0f)`, or compute I0 directly. Normalise each phase row to unity sum. This avoids the JUCE WindowedSinc 0.990 DC trap (MEMORY).
- Neither the sibling Lagrange resamplers (O-simpleSampler `resampleToEngineRate`, O-simpleGrain) nor `Interpolators::WindowedSinc` scale their kernel for downsampling. **Write the offline rate converter from the same table builder**, at cutoff `0.95·min(1, fsOut/fsIn)`. Use a longer kernel (32 taps, β ≈ 10) because it runs offline. When `fsSrc == fsHost` it must be a copy: the factory kit at a 48 k host gives L0 == decoded FLAC.

## Findings that need a plan decision

### F4. Mip `ceil` rule darkens every positive Tune (HIGH impact on hats/cymbals, contract-level)
- With `L = clamp(ceil(log2 r), 0, 2)`, any r > 1 reads L1. L1 is band-limited to about 0.2·fs_host, so output content is capped near 0.2·fs·r: about **10 kHz at +1 st** against about 21 kHz at Tune 0.
- A student nudging a hat to +0.1 st hears an octave of air disappear. The ROADMAP probes don't catch this, because they check spurs, not bandwidth.
- **Recommended fix** (same CPU, ~64 kB more table):
  - Use `L = clamp(floor(log2 r), 0, 2)`, so r_L ∈ [1, 2) except at the r = 4 clamp.
  - Keep **4 kernel tables** with cutoffs `0.95 / 2^(k/4)`, k = 0..3, and pick `k = ceil(4·log2 r_L)`.
  - The loss is then at most a quarter-octave instead of an octave.
  - +24 st still lands on L2 at r_L = 1, so the existing spur probe holds.
- Add a probe: a +1 st white-noise render keeps ≥ −6 dB at 0.4·fs. The user must approve, because this changes ARCHITECTURE D3's selection rule. Otherwise keep `ceil` and record the trade-off.

### F5. UI trigger path: `MidiMessageCollector` vs a lock-free FIFO
`juce_MidiMessageCollector.cpp:83-113`, `removeNextBlockOfMessages`:
- It takes `ScopedLock (midiCallbackLock)` on the audio thread.
- It re-spaces events by `Time::getMillisecondCounterHiRes()` deltas, which is non-deterministic in offline bounces and harness runs.
- It `addEvent`s into the destination buffer. Merging into the host's `MidiBuffer` can reallocate.

**Recommend:** a `juce::AbstractFifo` SPSC queue of `{pad, vel}` (capacity 256), drained at offset 0 of each block straight into `trigger()`. No `MidiBuffer` merge.
- Siblings (O-simpleGrain/FM) use the collector and ship, so this is a cleanliness and determinism call, not a crash.
- 2.1 has no UI caller, so the cheapest option is to stub the queue now and wire it in 3.1.

## Pitfalls (planner must encode)

| # | Pitfall | Guard |
|---|---|---|
| P1 | **Open hat reads the shared HP from `setClosedParams`** (cutoff, res, brightness). Rendering open alone uses the default 7 k / brightness 1. | Tool calls `setClosedParams(tune, *, tone, 0)` before `setOpenParams` for the open-hat render. Use a fresh `HatVoice` per pad so closed-hat env state can't leak in. |
| P2 | Beatmaker voices go inactive at env < 1e-6, but noise seeds default to `0x12345678` unless seeded (only `DrumVoiceEngine::prepareToPlay` seeds). | Construct voice structs directly, call `prepareToPlay(48000)` + explicit `noise.seed(...)`, and record the seed in json. Render a fixed buffer (cap + 0.5 s), not "until inactive". |
| P3 | **Pan/Level smoothers start at their default (centre / 0 dB) and ramp 20 ms.** The "Pan −100 → right peak == 0" probe fails on the first hit. | In `prepareToPlay` (and on the first block after it), `setCurrentAndTargetValue` from the current param. Sanitise with `std::isfinite` first (SmoothedValue NaN memory). |
| P4 | Tune automation can land at ±1e-7 instead of 0 → the sinc path runs and "Tune 0 is bit-exact" fails under host automation. | Snap `|tune| < 0.005` → 0 at trigger, matching the Stage 1 text rule (SUMMARY deviation 6). The fast path then tests `r == 1.0` exactly as CONTEXT says. |
| P5 | `prepareToPlay` at a new fs rebuilds every SampleData while voices hold raw pointers. | Kill all voices (`active = false`, release refs) before the rebuild. Skip the rebuild when fs is unchanged. pluginval L10 calls prepare at many rates, and each rebuild is ~16 decodes + resample + mips ≈ tens of ms. Record the pluginval wall time against Stage 1's 17 s. |
| P6 | Oversized host block (> prepared max) overruns the pad bus buffers (MEMORY oversampler overrun). | Sub-slice boundaries = min(next MIDI event, cursor + maxBlock). One loop handles both. |
| P7 | Start + direct-copy path: `startFrac·(len−1)` is fractional. | On the `r == 1` path, floor the latched position to an integer. Reverse: `(1−s)·(len−1)` floored, `dir = −1`. The Start-50% xcorr probe tolerates ±1 frame. |
| P8 | The end of a capped factory sample is already faded. User samples may end abruptly. | `needsEndFade` per direction, precomputed at load (ARCHITECTURE §3). In 2.1 the AD envelope is not in scope (DSP-03 is 2.2), so voices end at the sample end. Do not wire Decay yet. |
| P9 | Mip padding: kernel reads `i−7 … i+8`. | 8 zero frames on both ends of every level, so the kernel has no bounds branches. The direct-copy path indexes the same padded buffer with a +8 offset. |
| P10 | Rate-change probe (44.1 → 48, 96 → 44.1) needs a non-factory sample. | Add a synchronous `loadPadFromMemory(pad, data, size)` seam (also the future state-restore entry). The harness generates the WAV in memory. |
| P11 | CC 120/123 hard stop clicks. | Expected in 2.1 (stub). Don't add a click probe for CC until 2.2. |
| P12 | Mono factory samples. | Duplicate to L=R *before* the strip (ARCHITECTURE §5). Do it in the voice write, not by storing 2 channels. |

## Reuse map
| Need | Source |
|---|---|
| Memory decode | O-simpleSampler `decodeAndPublish` (`PluginProcessor.cpp:412`) |
| FLAC encode (tool) | O-simpleGrain `encodeSessionCopy` (`PluginProcessor.cpp:613`) |
| Atomic publish + retire | O-simpleSampler `sourceForAudio` / `retiredSource` (`PluginProcessor.cpp:448`) |
| Drum voices | `O-simpleBeatmaker/Source/DrumVoiceEngine.h` (read-only, v1.6.0) |
| Harness target | `ouaricon_add_processor_console` (already used by `tests/state-check`) |
| Alloc gate (formal in 2.3) | O-simpleWavetable dsp-check malloc_logger |

## Recommendations for the planner
1. **Wave A — tool.**
   - Write `tools/render-factory-kit/` with the per-pad cap + raised-cosine fade (80 ms) beside the −72 dB trim, starting from the Q1 table.
   - `--audition-only` writes `out/audition.wav`. **Checkpoint: user ear check.**
   - Then `--write` writes the FLACs + json, the size gate runs, and the FLACs are committed.
2. **Wave B — engine.** Can run in parallel with A using placeholder sine FLACs, or after A.
   - SampleData + table builder + offline converter + mips.
   - Router with sub-slicing.
   - 48-slot voice ring with retrigger as an immediate replace (the fade is 2.2).
   - Pad strip + master.
3. **Wave C — `tests/render-harness`.** The ROADMAP 2.1 probes, plus the P3/P4 regressions (first-hit pan, automation-dust Tune 0) and the F4 bandwidth probe if F4 is adopted.
4. Gates: build VST3/AU, harness green, pluginval L10 VST3+AU (wall time recorded), `auval -v aumu OsDm OuDv`, state-check still 8/8.
5. Ask the user about **F4** (mip rule) and **F5** (FIFO vs collector) at plan time.

## Open items
- F4 / F5 decisions (above).
- Kit values are starting points. Expect one tweak round at the listen checkpoint.

## Sources
- `plugins/O-simpleBeatmaker/Source/DrumVoiceEngine.h` (1–479), `BeatmakerIDs.h`, `CMakeLists.txt:18`
- `plugins/O-simpleDrumMachine/Source/PluginProcessor.cpp:275-300`, `CMakeLists.txt`, `.planning/stages/1-foundation/SUMMARY.md`
- `scripts/param-dump/ParamDump.cmake` (`ouaricon_add_processor_console`)
- `plugins/O-simpleSampler/Source/PluginProcessor.cpp:385-455`; `plugins/O-simpleGrain/Source/PluginProcessor.cpp:600-640`
- JUCE 8.0.15: `juce_FilterDesign.cpp:74-97`, `juce_FlacAudioFormat.cpp:411-421,581,621`, `juce_MidiMessageCollector.cpp:83-113`, `juce_AudioFormatManager.h:149`, `juce_AudioFormatWriterOptions.h:152`
- Prototype: `/private/tmp/claude-501/-Users-taylorbrook-Dev-VST-development/d994ded5-bc3a-42cd-b865-a451b4636126/scratchpad/kit/proto.py` (lean + natural variants, measured with `flac` 1.x CLI)
