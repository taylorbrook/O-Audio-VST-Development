# DSP-05 digest: O-MicrotonalSampler

Plan 31-07. Every source read at PIN `a938612e01d3` with `git show` / `git grep` (31-MANIFEST.md); no working-tree, untracked or Skipped path was opened. Version at PIN 1.28.2 (CMake `VERSION`); newest tag `O-MicrotonalSampler-v1.27.0`, so 1.28.2 is installed, not published. Memory is cited by slug only. Input for 31-14 (`research/sampler-beatmaker-design.md`); this digest is not the doc.

## Scope

Every manifest `## DSP-05 digest split` row with Reader 31-07 (44 rows). Paths are under `plugins/O-MicrotonalSampler/`.

| Path | Treatment |
|---|---|
| `Source/MicrotonalSamplerSound.h`, `Source/MicrotonalSamplerVoice.h`, `Source/SampleMap.h`, `Source/SampleLoader.h`, `Source/LoaderSupport.h`, `Source/FilenameParser.h`, `Source/VoiceDsp.h`, `Source/TriggerMapping.h`, `Source/TechniqueDefaults.h`, `Source/RetiredMapReaper.h` | read in full (10 rows) |
| `Source/MicrotonalSamplerVoice.cpp` | read by section: prepareToPlay, selectVariantIndex, renderTailRamp, startNote, stopNote, renderNextBlock, renderCcCrossfade; renderTailRampCc header comment only |
| `Source/FilenameParser.cpp` | read by section: dynamics map, parseAsRrIndex, parseAsTechnique, technique scan, C3=60 note |
| `Source/SampleLoader.cpp` | read by section: processOneFile, folder wildcard loop, cell grouping and numVelocityLayers |
| `Source/PluginProcessor.h` | read by section: LoadMode, CappedSynthesiser, smoothers, liveExpression |
| `Source/PluginProcessor.cpp` | read by section: createParameterLayout, constructor voice pool, prepareToPlay, processBlock (CC 11, KS / CC / PC routing, post-mix gains), loadSampleFolder merge, overrideLoopPoints, proportional loop set |
| `Source/tests/loop_crossfade_check.cpp`, `Source/tests/aliasing_check.cpp` | read in full |
| `Source/tests/merge_rr_check.cpp`, `dynamics_layer_check.cpp`, `ks_default_check.cpp`, `trim_gain_check.cpp`, `cc_pc_trigger_check.cpp`, `technique_parse_check.cpp`, `loader_robustness_check.cpp` | read by section: header comment, assertion descriptions, the mirrored formula in dynamics_layer_check |
| `CHANGELOG.md` | read by section: all 72 `^## \[` headings; facet-token grep (CC Crossfade, opt-in, round robin, crossfade, steal, loop, velocity layer, offline export); entries 1.4.0, 1.7.0, 1.8.0, 1.20.1, 1.20.2, 1.23.0, 1.23.1 read; others by matching lines |
| `CMakeLists.txt` | read by section: `VERSION`, `ouaricon_add_module`, the test `add_executable` lines (manifest said full; the rest is build wiring) |
| `docs/dynamics-mapping.md` | read by section: TL;DR, velocity and CC 11 sections |
| `.planning/stages/2-dsp/VERIFICATION.md` | read in full |
| `.planning/stages/2-dsp/RESEARCH.md` | read by section: headings, RQ-3 steal site |
| `.planning/stages/2-dsp/PHASE-2.1-SUMMARY.md`, `PHASE-2.1-REOPEN-SUMMARY.md`, `PHASE-2.2` .. `PHASE-2.5-SUMMARY.md` (6 rows) | read by section: gate, threshold, PASS lines |
| `.planning/stages/4-polish/VERIFICATION.md` | read by section: PERF-02, QUAL-01 |
| `.planning/stages/1-foundation/RESEARCH.md`, `SUMMARY.md`, `VERIFICATION.md` | not read: Stage 1 is the silent shell; no sampler technique |
| `.planning/stages/4-polish/RESEARCH.md`, `PHASE-4.1` .. `PHASE-4.4-SUMMARY.md` (5 rows) | not read: context budget; their gate outcomes are recorded in 4-polish VERIFICATION, read above |

## Design facts

| # | Facet | Fact (plain words) | Source path | Grep token | Kind |
|---|---|---|---|---|---|
| 1 | streaming | No disk streaming: no buffering, memory-mapped or time-slice reader in Source; every file is fully decoded into a RAM buffer | `plugins/O-MicrotonalSampler/Source/SampleLoader.cpp` | `juce::AudioBuffer<float> sourceBuf (srcChannels, srcSamples + 1);` | design as built |
| 2 | streaming | Each variant is stored as a 2-channel float buffer at the host rate; extra source channels are dropped, mono is duplicated | `plugins/O-MicrotonalSampler/Source/SampleLoader.cpp` | `outVariant.audio = std::make_shared<juce::AudioBuffer<float>> (2, outNumSamples);` | design as built |
| 3 | loading | Decode reads 65,536-sample blocks and polls a cancel predicate between blocks | `plugins/O-MicrotonalSampler/Source/SampleLoader.cpp` | `constexpr int kReadBlockSamples = 1 << 16;` | design as built |
| 4 | loading | A header length is checked as int64 against a 2^28 samples-per-channel ceiling before the int cast and the allocation | `plugins/O-MicrotonalSampler/Source/LoaderSupport.h` | `inline constexpr juce::int64 kMaxSamplesPerFile = 1 << 28;` | design as built |
| 5 | loading | Sample-rate conversion happens once at load with a Lagrange interpolator per channel when the rates differ by more than 0.1 Hz | `plugins/O-MicrotonalSampler/Source/SampleLoader.cpp` | `const bool needsResample = std::abs (srcSR - targetSR) > 0.1;` | design as built |
| 6 | loading | Resampled length is ceil(src / ratio); one cleared guard sample pads the source so the interpolator look-ahead stays in bounds | `plugins/O-MicrotonalSampler/Source/LoaderSupport.h` | `return (int) std::ceil ((double) srcSamples / srcRatio);` | design as built |
| 7 | loading | The load target rate is the host rate at load time (48 kHz fallback); prepareToPlay has no reload path, so a later host-rate change is absorbed by the play-rate term | `plugins/O-MicrotonalSampler/Source/PluginProcessor.cpp` | `getSampleRate() > 0.0 ? getSampleRate() : 48000.0,` | derived |
| 8 | loading | Folder load is non-recursive over wav, aif, aiff and flac on a background thread; completion returns to the message thread | `plugins/O-MicrotonalSampler/Source/SampleLoader.cpp` | `const juce::String wildcards = "*.wav;*.aif;*.aiff;*.flac";` | design as built |
| 9 | loading | The map is a shared_ptr snapshot: the message thread atomic-stores a new map; each voice atomic-loads it at note-on and holds it for the note | `plugins/O-MicrotonalSampler/Source/MicrotonalSamplerVoice.cpp` | `currentMap = std::atomic_load (sampleMapSource);` | design as built |
| 10 | loading | A voice that holds the last reference to a replaced map hands it to a 64-slot single-producer ring drained by an 8 Hz message-thread timer, so the free never runs on the audio thread | `plugins/O-MicrotonalSampler/Source/RetiredMapReaper.h` | `static constexpr int kCapacity = 64;` | design as built |
| 11 | mapping | A cell is keyed by (MIDI note, velocity layer, technique); lookup picks the nearest-pitch cell, ties go to the lower note (the sample is transposed up) | `plugins/O-MicrotonalSampler/Source/SampleMap.h` | `c.midiNote < best->midiNote` | design as built |
| 12 | mapping | Primary lookup searches the requested technique on every layer outward (lower layer first at equal distance) before falling back to technique 0 | `plugins/O-MicrotonalSampler/Source/SampleMap.h` | `Tie-break: equidistant layers prefer the LOWER (quieter) layer.` | design as built |
| 13 | mapping | The layer count is the highest populated layer + 1, clamped 1..4, so a library on layer 2 only buckets velocity into 3 bands | `plugins/O-MicrotonalSampler/Source/SampleLoader.cpp` | `built.numVelocityLayers = juce::jlimit (1, 4, maxLayer + 1);` | design as built |
| 14 | mapping | Filenames give note (C3 = MIDI 60), velocity layer, round-robin index and technique; 8 technique slots | `plugins/O-MicrotonalSampler/Source/FilenameParser.cpp` | `convention switched to C3=60` | design as built |
| 15 | mapping | Play rate = (target frequency / the cell note's 12-TET A440 frequency) x (sample rate / host rate), in double | `plugins/O-MicrotonalSampler/Source/VoiceDsp.h` | `return (desiredFreq / cellRefFreq) * (slotSR / sr);` | design as built |
| 16 | velocity layers | Velocity 0..1 is rounded to 1..127 and bucketed by integer division into bands of width 128 / layers | `plugins/O-MicrotonalSampler/Source/MicrotonalSamplerVoice.cpp` | `(vel - 1) / layerWidth` | design as built |
| 17 | crossfade | Velocity mode blends the primary layer with the adjacent layer by an equal-power pair fixed at note-on; the partner must be an exact layer and the same technique | `plugins/O-MicrotonalSampler/Source/MicrotonalSamplerVoice.cpp` | `const int xfadeTech = cellLow->technique;` | design as built |
| 18 | crossfade | One equal-power law (cos, sin of x times pi/2) serves the velocity, loop and CC morphs; constant power is chosen over constant gain | `plugins/O-MicrotonalSampler/Source/VoiceDsp.h` | `return { std::cos (t), std::sin (t) };` | design as built |
| 19 | crossfade | CC Crossfade mode gathers every populated layer of the resolved technique in ascending order (up to 4, no gaps, no technique mixing) | `plugins/O-MicrotonalSampler/Source/SampleMap.h` | `for (int layer = 0; layer < 4 && count < maxOut; ++layer)` | design as built |
| 20 | crossfade | In CC mode all gathered layers advance every sample; only the two bracketing the smoothed CC 11 position are read and summed | `plugins/O-MicrotonalSampler/Source/MicrotonalSamplerVoice.cpp` | `wrapLoopPosition (dynLayers[(size_t) k].pos, lpS[k], lpE[k]);` | design as built |
| 21 | crossfade | A dB-linear loudness ramp sits on top of the CC morph: gain = dB(range x (d - 1)), range 0..40 dB, default 20 dB | `plugins/O-MicrotonalSampler/Source/MicrotonalSamplerVoice.cpp` | `const float dynGain = juce::Decibels::decibelsToGain (rangeDb * (d - 1.0f));` | design as built |
| 22 | crossfade | CC Crossfade is the default dynamics mode; Velocity is the other choice | `plugins/O-MicrotonalSampler/Source/PluginProcessor.cpp` | `juce::StringArray { "Velocity", "CC Crossfade" },` | design as built |
| 23 | crossfade | The per-block post-mix expression gain (CC 11 squared, 10 ms ramp) applies only in Velocity mode; CC mode bypasses it | `plugins/O-MicrotonalSampler/Source/PluginProcessor.cpp` | `expressionSmoother.setTargetValue (v * v);` | design as built |
| 24 | crossfade | CC 11 is scanned per block, last value wins, and written to an audio-thread atom the voices read; the APVTS parameter is only a mirror | `plugins/O-MicrotonalSampler/Source/PluginProcessor.cpp` | `liveExpression.store (ccVal, std::memory_order_relaxed);` | design as built |
| 25 | crossfade | The CC position is smoothed per voice over 20 ms and seeded from the live CC 11 value at note-on, not from velocity | `plugins/O-MicrotonalSampler/Source/MicrotonalSamplerVoice.cpp` | `dynamicsSmoother.reset (sampleRate, 0.02);` | design as built |
| 26 | other | Per-technique and per-(technique, layer) trims (plus or minus 12 dB) are summed in dB and folded into the layer gains once at note-on | `plugins/O-MicrotonalSampler/Source/SampleMap.h` | `inline constexpr float kTrimMaxDb = 12.0f;` | design as built |
| 27 | round-robin | Each cell holds up to 64 variants; selection is per note-on with modes Cycle, Random No-Repeat (default) and Random | `plugins/O-MicrotonalSampler/Source/PluginProcessor.cpp` | `juce::StringArray { "Cycle", "Random No-Repeat", "Random" },` | design as built |
| 28 | round-robin | One uint8 atomic counter per (note, layer, technique): 4096 counters; 0xFF means no previous variant | `plugins/O-MicrotonalSampler/Source/MicrotonalSamplerVoice.h` | `static constexpr int kRrCounterSize = 128 * 4 * kMaxTechniques;` | design as built |
| 29 | round-robin | Random modes use a per-voice xorshift32 seeded from the voice address and the sample rate | `plugins/O-MicrotonalSampler/Source/MicrotonalSamplerVoice.cpp` | `s ^= s << 13;` | design as built |
| 30 | round-robin | Counters reset to 0xFF on ReplaceAll, on ReplaceLayer for that layer and for every merged cell; Layer-as-round-robin merge appends variants up to the cap | `plugins/O-MicrotonalSampler/Source/SampleMap.h` | `std::max (0, maxVariantsPerCell - existing)` | design as built |
| 31 | round-robin | A load group sharing one cell asks for confirmation when no file has an rr / take / tk token, tokens are mixed, or two indices collide | `plugins/O-MicrotonalSampler/Source/LoaderSupport.h` | `inline bool isAmbiguousRrGroup (const std::vector<int>& rrIndices) noexcept` | design as built |
| 32 | loop | Every sample of at least 18 samples loops the whole file by default: start 0, end N - 2; shorter samples are one-shots | `plugins/O-MicrotonalSampler/Source/SampleLoader.cpp` | `if (N >= 18)` | design as built |
| 33 | loop | The loop crossfade is a fixed 8 samples before the loop end, with a continuous equal-power phase that reaches 1 at the wrap | `plugins/O-MicrotonalSampler/Source/VoiceDsp.h` | `const double fadeStart = (double) (lpEnd - 8);` | design as built |
| 34 | loop | The incoming leg of the loop crossfade reads at position - loop length + 8 | `plugins/O-MicrotonalSampler/Source/VoiceDsp.h` | `pos - (double) lpLen + 8.0` | design as built |
| 35 | loop | A one-shot read clamps the position to the last sample, so the voice holds that value until the envelope ends | `plugins/O-MicrotonalSampler/Source/VoiceDsp.h` | `const double clamped = juce::jmin (pos, (double) (N - 1));` | design as built |
| 36 | loop | The editor's crossfade-length argument is logged only; the 8-sample fade is global | `plugins/O-MicrotonalSampler/Source/PluginProcessor.cpp` | `crossfadeLen: recorded in DBG log for v1.1` | design as built |
| 37 | interpolation | 4-tap cubic Hermite (Catmull-Rom) read, taps clamped to the buffer; no anti-alias filter on transposition | `plugins/O-MicrotonalSampler/Source/VoiceDsp.h` | `inline float cubicInterp (const float* buf, int N, double pos) noexcept` | design as built |
| 38 | playhead | Positions and play rates are double; the integer tap is floor(pos) and the fraction is cast to float | `plugins/O-MicrotonalSampler/Source/VoiceDsp.h` | `(float) (pos - (double) i)` | design as built |
| 39 | playhead | A non-finite position snaps to the loop start and a zero host rate is replaced by 44.1 kHz, so the wrap loop cannot spin | `plugins/O-MicrotonalSampler/Source/VoiceDsp.h` | `(hostSR > 0.0) ? hostSR : 44100.0` | design as built |
| 40 | envelope | One stock ADSR per voice; parameters are read once at note-on (defaults 5 ms, 100 ms, 1.0, 300 ms) | `plugins/O-MicrotonalSampler/Source/MicrotonalSamplerVoice.cpp` | `adsr.setParameters ({ 0.005f, 0.1f, 1.0f, 0.3f });` | design as built |
| 41 | other | Tuning engine frequency plus a VST3 Note Expression delta are applied at note-on only; pitch wheel and controllers are ignored by the voice | `plugins/O-MicrotonalSampler/Source/MicrotonalSamplerVoice.cpp` | `void MicrotonalSamplerVoice::pitchWheelMoved (int /*newPitchWheelValue*/) {}` | design as built |
| 42 | voice steal | 16 voices are pre-allocated; the polyphony parameter (1..16, default 16) is a runtime cap | `plugins/O-MicrotonalSampler/Source/PluginProcessor.h` | `voiceCap.store (juce::jlimit (1, 16, cap), std::memory_order_relaxed);` | design as built |
| 43 | voice steal | At the cap, the subclass picks a victim with the stock steal policy and hard-stops it (no tail-off) before the base note-on runs | `plugins/O-MicrotonalSampler/Source/PluginProcessor.h` | `stopVoice (steal, /*velocity=*/0.0f, /*allowTailOff=*/false);` | design as built |
| 44 | voice steal | When a still-active voice is restarted, startNote renders a linear tail from the last envelope value to 0 over ceil(5 ms) + 16 samples into scratch buffers and mixes it into the next blocks | `plugins/O-MicrotonalSampler/Source/MicrotonalSamplerVoice.cpp` | `kMaxStealRamp = (int) std::ceil (0.005 * sampleRate) + 16;` | design as built |
| 45 | voice steal | The free-voice search is not overridden; the name appears in a comment only | `plugins/O-MicrotonalSampler/Source/PluginProcessor.h` | `// findFreeVoice.` | design as built |
| 46 | trigger | Technique precedence per block is keyswitch > CC > program change > previous value; the cursor is captured at note-on and frozen for the note | `plugins/O-MicrotonalSampler/Source/TriggerMapping.h` | `if (ksTech >= 0) return juce::jlimit (0, kMaxTech - 1, ksTech);` | design as built |
| 47 | trigger | Keyswitches are opt-in (default off); the default range is MIDI 0..7, one semitone per technique; in-range note-ons and note-offs are absorbed when on | `plugins/O-MicrotonalSampler/Source/TechniqueDefaults.h` | `static constexpr bool kDefaultKsEnabled  = false;` | design as built |
| 48 | loop | Pre-build: an RMS loop detector searched the last 60 % for a quiet sustain region; superseded by row 32 (whole-file loop, 1.4.0) | `plugins/O-MicrotonalSampler/.planning/stages/2-dsp/VERIFICATION.md` | `LoopDetector::detectLoop` | pre-build superseded |
| 49 | loop | Pre-build: the loop fade used an 8-entry weight table capped at 7/8; superseded by row 33 (continuous phase, 1.23.2) | `plugins/O-MicrotonalSampler/.planning/stages/2-dsp/VERIFICATION.md` | `loopXfadeLut` | pre-build superseded |
| 50 | crossfade | Plugin doc: CC 11 never changes the playing layer and is only a squared post-mix gain; superseded by rows 20-23 (CC Crossfade default, 1.21.0) | `plugins/O-MicrotonalSampler/docs/dynamics-mapping.md` | `CC 11 does not change which sample layer is playing.` | pre-build superseded |

## Boundaries and precision

- **Velocity-layer edge.** Band = (vel - 1) / floor(128 / N), clamped to N - 1. N = 4: 1-32, 33-64, 65-96, 97-127. A value exactly at a band's top (32, 64, 96) selects the lower layer; the next value selects the upper. N = 3: width 42, bands 1-42, 43-84, 85-127 (127 clamps from 3 to 2). Source `plugins/O-MicrotonalSampler/Source/MicrotonalSamplerVoice.cpp` (grep `(vel - 1) / layerWidth`); pinned for N = 1, 2, 4, 8 by `Source/tests/dynamics_layer_check.cpp` (grep `N=4, vel=32  → layer 0 (high edge)`).
- **Velocity crossfade at the edge.** Fade weight x = 0.5 (|d| - inner) / fw with the layer centre at (idx + 0.5) x width on the 1..127 scale. With crossfade 1.0, vel 32 gives x = 0.5 (0.707 / 0.707) and vel 33 gives x = 0.469 with the roles swapped; the centre formula uses vel, not vel - 1, so the equal point sits half a step low (derived). Crossfade 0 is a hard switch. Source `MicrotonalSamplerVoice.cpp` (grep `0.5f * (absD - innerEdge) / fw`).
- **Empty layers.** The primary cell falls back to the nearest populated layer (lower wins a tie); the crossfade partner stays exact, so an empty neighbour means no crossfade. Source `SampleMap.h` (grep `findCellNearestLayer`).
- **CC crossfade position.** d clamped to [0, 1]; p = d x (n - 1); bracket = floor(p), floor(p) + 1 capped at the top. At d = k / (n - 1) the weight is wholly on gathered layer k; d = 1 plays the top layer alone. Gathered layers are spaced by gathered index, not layer number (a sparse {0, 2} stack puts layer 2 at d = 1). Source `MicrotonalSamplerVoice.cpp` (grep `juce::jlimit (0, lastIdx, (int) std::floor (p))`).
- **Round-robin wrap.** Cycle: next = (last + 1) mod N; the 0xFF sentinel or a stale last >= N restarts at 0. Random No-Repeat draws from N - 1 and shifts results >= last up by one; with no last it draws uniformly. N = 1 always returns 0. The counter is keyed by the cell's own note, so played notes that share a nearest cell share its counter. Source `MicrotonalSamplerVoice.cpp` (grep `next = hasLast ? ((int) last + 1) % N : 0;`, `(last != 0xFFu) && ((int) last < N)`).
- **Loop clamps.** Auto: [0, N - 2] for N >= 18, else one-shot (end 0). Manual (editor and proportional set): start in [0, N - 1], end in [start + 1, N]. Source `plugins/O-MicrotonalSampler/Source/PluginProcessor.cpp` (grep `juce::jlimit (0, juce::jmax (0, numSamples - 1), loopStart);`). The loop crossfade length is fixed at 8 samples and not clamped to the loop length; a Manual loop shorter than 8 samples starts its fade before the loop start (derived). Wrap is `while (pos >= end) pos -= length`; end <= 0 or length <= 0 leaves pos untouched (`VoiceDsp.h`, grep `while (pos >= (double) lpEnd)`).
- **Keyswitch edge.** Inclusive [ks_low, ks_high]; technique = note - ks_low clamped to min(7, count - 1); ks_high < ks_low disables the scan. The cursor is resolved once per block before rendering, so a keyswitch late in a block also sets the technique of notes earlier in that block (derived). Source `TechniqueDefaults.h` (grep `noteNumber - ksLow);`).
- **CC trigger bands.** Default band i spans floor(i x 128 / n) to floor((i + 1) x 128 / n) - 1; the first matching slot wins; CC number 0..119. Source `TriggerMapping.h` (grep `const int start = (slotN * 128) / n;`).
- **Playhead and precision.** Positions `posLow`, `posHigh` and each CC layer's position are double; play rate double; samples float; the tap index is int floor(pos); the fraction is float. Buffer lengths are int, at most 2^28 per channel at load. Derived: a double position at 2^28 samples has a spacing of 2^-24 sample. Had the position been float, its spacing would reach one whole sample at 2^24 = 16,777,216 samples (349.5 s at 48 kHz). Source `VoiceDsp.h` (grep `inline void wrapLoopPosition (double& pos, int lpStart, int lpEnd) noexcept`).
- **Choke groups.** None in this plugin.

## Key numbers

| Quantity | Value | Conditions | Source | Kind |
|---|---|---|---|---|
| Voice pool / polyphony cap | 16 / 1..16, default 16 | any rate | shipped code, grep `1, 16, 16` | derived |
| Steal tail length | ceil(0.005 x SR) + 16 = 256 samples (5.33 ms) | 48 kHz | shipped code, grep `kMaxStealRamp` | derived |
| Loop crossfade | 8 samples (0.17 ms) | 48 kHz, every loop | shipped code, grep `(double) (lpEnd - 8)` | derived |
| One-shot threshold | N < 18 samples | after load-time resample | shipped code, grep `if (N >= 18)` | derived |
| CC morph smoothing | 20 ms per voice | CC Crossfade mode | shipped code, grep `dynamicsSmoother.reset (sampleRate, 0.02);` | derived |
| Expression and output-gain ramps | 10 ms, linear | per block | shipped code, grep `outputGainSmoother.reset (sampleRate, 0.01);` | derived |
| Dynamic range | 0..40 dB, default 20 dB (d = 0 is -20 dB) | CC Crossfade mode | shipped code, grep `juce::NormalisableRange<float> (0.0f, 40.0f, 0.1f),` | derived |
| Variants per cell / RR counters | 64 / 4096 | 128 notes x 4 layers x 8 techniques | shipped code, grep `kMaxVariantsPerCell = 64` | derived |
| Trim range | plus or minus 12 dB | per technique and per (technique, layer) | shipped code, grep `kTrimMaxDb` | derived |
| Per-file ceiling | 2^28 samples per channel (about 46 min at 96 kHz) | load | shipped code, grep `kMaxSamplesPerFile` | derived |
| RAM per variant | 8 bytes x N; a 10 s sample at 48 kHz is 3.84 MB | 2 ch float | shipped code, grep `(2, outNumSamples)` | derived |
| Retired-map ring | 64 slots, drained at 8 Hz | reload boundaries | shipped code, grep `startTimerHz (kDrainHz);` | derived |
| CPU | about 16 % of one core (about 1 % of the system) | 16 voices, 48 kHz / 256, M4 Max, Activity Monitor | 4-polish VERIFICATION | measured as built |

## Verification gates

All shipped checks are `EXCLUDE_FROM_ALL` console executables with exit code = failed assertions; none is registered with CTest or CI. Gates are described, not re-run here.

| Gate | Stimulus | Threshold | Negative control | Result | Source path |
|---|---|---|---|---|---|
| loop_crossfade_check (W9 / W11) | 220-sample buffer, loop 100-160, +1 tail plateau 148-164, -1 head plateau 96-112; +-Inf / NaN positions; host rate 0 | before-wrap read -1 within 0.02; wrap step < 0.02; finite rates and positions | none shipped; the old capped table gave about -0.786 (step 0.214) | 21/21 pass (CHANGELOG 1.23.2) | `plugins/O-MicrotonalSampler/Source/tests/loop_crossfade_check.cpp` |
| merge_rr_check | cells with null audio, 60 + 10 variants into a 64 cap | insert, append order, 64 cap, 6 skipped names with prefix | none | pass (re-run 1.23.6) | `plugins/O-MicrotonalSampler/Source/tests/merge_rr_check.cpp` |
| dynamics_layer_check | band edges N = 1, 2, 4, 8; vel 0 and 128; sparse and single-layer maps; gather stacks | exact band per edge; nearest-layer and gather order | none; the band formula is a mirrored copy, not the voice call | pass (re-run 1.23.6) | `plugins/O-MicrotonalSampler/Source/tests/dynamics_layer_check.cpp` |
| ks_default_check | shipped defaults; notes -1..9 over range 0..7; counts 4 and 1 | ks off, range 0..7, notes 8 / 9 forwarded, 8 distinct techniques | none | 27 assertions pass (1.23.3) | `plugins/O-MicrotonalSampler/Source/tests/ks_default_check.cpp` |
| trim_gain_check | fresh table; -6, +6 and -6 + -6 dB; out-of-range indices | exactly 1.0 default; about 0.5012, 1.995, 0.2512; unity out of range | none | pass (1.23.2 sweep) | `plugins/O-MicrotonalSampler/Source/tests/trim_gain_check.cpp` |
| cc_pc_trigger_check | default and custom CC / PC tables; precedence inputs | first slot wins; KS > CC > PC > history | none | 51/51 (1.23.3) | `plugins/O-MicrotonalSampler/Source/tests/cc_pc_trigger_check.cpp` |
| technique_parse_check | 67 filename cases mixing note, velocity, RR and technique tokens | exact token slot; substring rejected | substring cases must return -1 | pass (re-run 1.23.6) | `plugins/O-MicrotonalSampler/Source/tests/technique_parse_check.cpp` |
| loader_robustness_check | length ceiling, resample length, split RR form, RR ambiguity groups, bare p / f pre-note | per helper contract | none | 46/46 (1.23.6) | `plugins/O-MicrotonalSampler/Source/tests/loader_robustness_check.cpp` |
| aliasing_check | planned: 20 Hz - 24 kHz sweep at +50 c | alias bin > -60 dBFS above 8 kHz | n/a | no gate: body is a stub that prints and returns 0 | `plugins/O-MicrotonalSampler/Source/tests/aliasing_check.cpp` |
| Stage 2 gates 1-5 | build, pluginval strictness 5 in-process, auval | SUCCESS | none | pass; listening items deferred | `plugins/O-MicrotonalSampler/.planning/stages/2-dsp/VERIFICATION.md` |
| QUAL-01 listening | 7 items incl. 24-note steal cluster and loops under 1024 samples | no clicks, zipper or aliasing | none | 6 pass, mixed-rate item skipped | `plugins/O-MicrotonalSampler/.planning/stages/4-polish/VERIFICATION.md` |

## CHANGELOG entries that change the technique

| Plugin | Version | Entry (grep token) | Changes the technique? | Effect on doc |
|---|---|---|---|---|
| O-MicrotonalSampler | 1.4.0 | `Loaded samples now loop the entire file by default.` | yes | whole-file loop default; detector removed |
| O-MicrotonalSampler | 1.7.0 | `Expression control for dynamics (MIDI CC 11).` | yes | squared post-mix gain (now Velocity mode only) |
| O-MicrotonalSampler | 1.8.0 | `Round-robin sample variants.` | yes | variants, three modes, counters |
| O-MicrotonalSampler | 1.9.0 | `Layer as round-robin` | yes | merge-append load mode, 64 cap |
| O-MicrotonalSampler | 1.11.3 | `Ramp coefficient division underflow` | yes | steal tail needs >= 2 samples |
| O-MicrotonalSampler | 1.14.0 | `Per-cell round-robin counter expanded` | yes | technique axis: 8 slots, 4096 counters |
| O-MicrotonalSampler | 1.15.0 | `CC + Program Change technique triggers.` | yes | trigger precedence |
| O-MicrotonalSampler | 1.17.2 | `Velocity layer lookup falls back to the nearest populated layer` | yes | empty-layer fallback; pre-note dynamics |
| O-MicrotonalSampler | 1.19.0 | `When an articulation was populated on fewer velocity layers than ord` | yes | technique fidelity before layer fidelity |
| O-MicrotonalSampler | 1.20.1 / 1.20.2 | `v1.20.1's` (30/N floor, reverted) | no (net) | Alternatives: guessing sample loudness failed |
| O-MicrotonalSampler | 1.21.0 | `CC Crossfade dynamics engine` | yes | CC morph engine, default mode |
| O-MicrotonalSampler | 1.22.0 | `Add a tunable **Dynamic Range** knob` | yes | dB-linear loudness ramp |
| O-MicrotonalSampler | 1.23.0 | `per-technique and per-dynamic-layer loudness trims` | yes | trims folded at note-on |
| O-MicrotonalSampler | 1.23.1 | `C1 — Audio-thread use-after-free` | yes | failed note-start clears CC state |
| O-MicrotonalSampler | 1.23.2 | `W10 (WR-02) — a reload-boundary voice-steal could` | yes | reaper; continuous loop fade; finite guards |
| O-MicrotonalSampler | 1.23.3 | `keyswitches are now **opt-in**` | yes | KS default off, range 0..7 |
| O-MicrotonalSampler | 1.23.6 | `WR-04 — RR split-form fabricated a round-robin index` | yes | loader length checks, ambiguity rule |
| O-MicrotonalSampler | 1.23.8 / 1.23.9 | `Offline export: CC 11 dynamics jumped instead of ramping.` | yes | audio-thread CC atom; pending gate |
| O-MicrotonalSampler | 1.24.0 - 1.28.2 | `Output level now starts at −6 dB` | no | UI, i18n and output default only |

## Deviation ledger

| Item | Claimed (CONTEXT / RESEARCH / memory / plugin research) | As built | Source |
|---|---|---|---|
| Loop points | Stage 2 VERIFICATION: RMS scan + zero-crossing auto-detect | whole-file loop [0, N - 2] since 1.4.0; detector source absent at PIN | `SampleLoader.cpp` (grep `if (N >= 18)`) |
| Loop fade | Stage 2 VERIFICATION: 8-entry weight table | continuous phase reaching 1 at the wrap (1.23.2) | `VoiceDsp.h` (grep `(pos - fadeStart) / 8.0`) |
| CC 11 role | docs/dynamics-mapping.md: never selects a layer; squared post-mix gain | CC Crossfade default morphs layers; post-mix gain only in Velocity mode | `PluginProcessor.cpp` (grep `if (! ccCrossfade`) |
| Steal ramp site | Stage 2 RESEARCH RQ-3: the stock steal restarts the active voice, so startNote renders the tail | the cap subclass hard-stops the victim first, so the restarted voice is inactive and gets no tail (derived) | `PluginProcessor.h` (grep `/*allowTailOff=*/false`) |
| Steal hooks | manifest DSP-06 Candidates: free-voice search among the steal hooks | only noteOn / noteOff are overridden; that name appears in a comment | `PluginProcessor.h` (grep `// findFreeVoice.`) |
| CC position source | memory (memory: `project_o_microtonalsampler_cc_dynamic_crossfade`): the voice reads the expression parameter | since 1.23.8 the voice reads the processor's audio-thread CC atom; the parameter is the fallback | `MicrotonalSamplerVoice.h` (grep `setLiveExpressionSource`) |
| Single-layer CC | same memory, 1.21.0 section: squared CC gain | dB-linear ramp (1.22.0); the memory's own 1.22.0 section agrees | `MicrotonalSamplerVoice.cpp` (grep `dynGain`) |
| Keyswitch default | memory (memory: `project_o_microtonalsampler_keyswitch_optin_default`): opt-in, range 0..7, 8-name vocabulary | agrees | `TechniqueDefaults.h` (grep `kDefaultKsHighNote`) |
| Pre-note dynamics | FilenameParser.h header: pre- and post-note dynamics symmetric | bare p / f rejected before the note since 1.23.6 | `FilenameParser.cpp` (grep `v1.23.6 (IN-03): reject BARE single-letter dynamics`) |
| Technique tokens | default vocabulary slots 3 = stacc, 7 = trem | parser maps sv to 3, mart to 7, trem to 8, flaut to 9; 8 and 9 clamp to 7 at load; no stacc token | `FilenameParser.cpp` (grep `return 8;`) |

## Pitfalls

| Rule | Source path (grep token) | Memory slug |
|---|---|---|
| Keyswitch scans absorb every note-on in range; ship them off and the range exactly one slot per technique | `plugins/O-MicrotonalSampler/Source/TechniqueDefaults.h` (grep `keyswitches are now OPT-IN`) | (memory: `project_o_microtonalsampler_keyswitch_optin_default`) |
| Read CC dynamics from an audio-thread atom, never from a parameter written by the message thread; offline export outruns it | `plugins/O-MicrotonalSampler/Source/PluginProcessor.cpp` (grep `liveExpression.store`) | (memory: `project_o_microtonalsampler_cc_dynamic_crossfade`) |
| Adopt a parameter move only when no CC forward is pending, or offline dynamics sawtooth | `plugins/O-MicrotonalSampler/Source/PluginProcessor.cpp` (grep `pendingCC11Value.load (std::memory_order_relaxed) < 0`) | none |
| Do not apply CC 11 as both layer morph and post-mix gain (double attenuation at pp) | `plugins/O-MicrotonalSampler/Source/PluginProcessor.cpp` (grep `ccCrossfade`) | (memory: `project_o_microtonalsampler_cc_dynamic_crossfade`) |
| Hold the previous map across startNote; hand a retired map to the message thread | `plugins/O-MicrotonalSampler/Source/MicrotonalSamplerVoice.cpp` (grep `std::shared_ptr<SampleMap> prevMap = currentMap;`) | none |
| Every failed note-start must clear CC-mode state, or the render reads a freed map | `plugins/O-MicrotonalSampler/Source/MicrotonalSamplerVoice.cpp` (grep `v1.23.1 (CR-01): match stopNote hard-off`) | none |
| Guard the host-rate divisor and non-finite positions, or the wrap loop hangs | `plugins/O-MicrotonalSampler/Source/VoiceDsp.h` (grep `std::isfinite (pos)`) | none |
| Validate an untrusted header length as int64 before the int cast and the allocation | `plugins/O-MicrotonalSampler/Source/LoaderSupport.h` (grep `isAcceptableSampleLength`) | none |
| Pad the resampler source with one guard sample | `plugins/O-MicrotonalSampler/Source/SampleLoader.cpp` (grep `srcSamples + 1`) | none |
| Restore the RR counter when a selected variant is skipped | `plugins/O-MicrotonalSampler/Source/MicrotonalSamplerVoice.cpp` (grep `(*rrCounters)[(size_t) counterIdx].store (prevCounter,`) | none |
| Equal-power fades bump about +3 dB on correlated layers; accepted deliberately | `plugins/O-MicrotonalSampler/Source/VoiceDsp.h` (grep `a ~+3 dB bump`) | none |
| A test that mirrors a formula can drift from the voice it claims to pin | `plugins/O-MicrotonalSampler/Source/tests/dynamics_layer_check.cpp` (grep `Mirrors MicrotonalSamplerVoice::startNote`) | none |

## Open items

1. **Loop-wrap offset (derived, not measured).** The incoming fade leg ends at loop start + 8 while playback resumes at loop start, so 8 samples of loop-head material repeat at every wrap. `loop_crossfade_check` cannot see it: its head plateau is flat over 96-112 (a gate blind to an offset; (memory: `pattern_gate_stimulus_below_threshold_is_vacuous`)). For `/improve`: check with a ramp stimulus.
2. **Cap steal is a hard cut (derived).** At the cap the victim stops with no tail-off and the restarted voice is inactive, so the 5 ms tail never renders on this path. This contradicts the QUAL-01 steal PASS and the 1.11.3 validation note. For `/improve`: needs a measured click gate. Input for 31-15.
3. **No aliasing gate.** `aliasing_check` is a stub; the voice transposes with no anti-alias filter. Record as a gap for 31-14.
4. **Technique token / vocabulary drift** (Deviation ledger row "Technique tokens"): a staccato file lands on slot 0; sv files land on the slot named stacc.
5. **EDGE-02 (memory vs source).** (memory: `project_o_microtonalsampler_cc_dynamic_crossfade`) predates 1.23.8 on the CC position source. The keyswitch memory agrees with the code. The memory's claim that existing sessions keep their stored ks value was not checked here.
6. **Stale plugin doc.** `plugins/O-MicrotonalSampler/docs/dynamics-mapping.md` predates the CC Crossfade default (1.21.0).
7. **Manifest correction for 31-15.** The DSP-06 Candidates row lists the free-voice search as a steal hook; at PIN it is a comment only.
8. **Short Manual loops.** The fade length is not clamped to the loop length (loops can be 1 sample long).
9. **Gates outside CI.** Every check is a manual `EXCLUDE_FROM_ALL` target; results come from CHANGELOG notes.
