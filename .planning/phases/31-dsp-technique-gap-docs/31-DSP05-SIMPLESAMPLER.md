# DSP-05 digest: O-simpleSampler

Plan 31-12. Every source read at PIN `a938612e01d3` with `git show` / `git grep` (31-MANIFEST.md); no working-tree, untracked or Skipped path was opened. Version at PIN 1.6.3 (CMake `VERSION`); newest tag `O-simpleSampler-v1.6.1`, so 1.6.3 is installed, not published. JUCE behaviour is read from `~/JUCE` 8.0.x (`juce_Synthesiser.cpp`). Memory is cited by slug only. Input for 31-14 (`research/sampler-beatmaker-design.md`); this digest is not the doc.

## Scope

Every manifest `## DSP-05 digest split` row with Reader 31-12 (20 rows), plus `Source/samples/LICENSE.md`, which the plan names as a loading fact. Paths are under `plugins/O-simpleSampler/`.

| Path | Treatment |
|---|---|
| `Source/SampleSound.h`, `Source/SampleVoice.h`, `Source/dsp/LagrangeInterpolation.h`, `Source/dsp/Grain.h`, `Source/dsp/WindowLuts.h`, `Source/PluginProcessor.h` | read in full (6 rows; SampleVoice.h was "by section" in the manifest, read in full per the plan) |
| `Source/PluginProcessor.cpp` | read by section: createParameterLayout, constructor voice pool, prepareToPlay, builtInBlob, resampleToEngineRate, decodeAndPublish, loadBuiltInSource, dropSampleCommit, loadSourceFromFileChooser, handleAsyncUpdate, snapToZeroCross, computeZeroCrossSnaps, processBlock |
| `CHANGELOG.md` | read by section: all 15 `^## \[` headings; token grep (interpolat, loop, voice, steal, envelope, ADSR, release, crossfade, resampl, Lagrange, Stretch, grain, load, zero-cross, DSP, harness); entries 1.0.0, 1.1.0, 1.2.0, 1.3.1, 1.6.1, 1.6.2, 1.6.3 read; others by matching lines (all UI / i18n, "No DSP") |
| `CMakeLists.txt` | read by section: `VERSION`, `IS_SYNTH`, both `juce_add_binary_data` targets, `OUARICON_BUILD_TESTS` (manifest said full; the rest is build wiring) |
| `tests/render-harness/main.cpp` | read by section: header comment, `continuityFraction`, `render` (fs, block), checks 1-9 and `noteoff-click`; the two state round-trip probes by name only (not DSP) |
| `.planning/research/ARCHITECTURE.md` | read by section: headings, Core Components (voice, read engine, AA, ADSR), File I/O, MIDI Routing, Parameter Mapping engine-config line, Algorithm Details (AA, loop) (61 kB; manifest said full) |
| `.planning/stages/1-foundation/SUMMARY.md` | read by section: headline only (silent 16-voice shell) |
| `.planning/stages/1-foundation/RESEARCH.md`, `VERIFICATION.md` | not read: Stage 1 is the silent shell; no sampler technique |
| `.planning/stages/2-dsp/RESEARCH.md` | read by section: headings, §4 source loading, §10 loop, P2 declick, P3.1-P3.3 |
| `.planning/stages/2-dsp/SUMMARY.md` | read by section: headings, the three Deviation sections, Phase 2.3 tasks 15-16 |
| `.planning/stages/2-dsp/VERIFICATION.md` | read in full |
| `.planning/stages/4-polish/RESEARCH.md` | read by section: headings, §3 RT-safety items 1-2 (retired depth 1) |
| `.planning/stages/4-polish/SUMMARY.md`, `VERIFICATION.md` | read in full |
| `Source/samples/LICENSE.md` | read in full (beyond the split; named by the plan) |

## Design facts

| # | Facet | Fact (plain words) | Source path | Grep token | Kind |
|---|---|---|---|---|---|
| 1 | streaming | No disk streaming: the whole file is decoded into a RAM buffer at its own rate, then resampled; no buffering, memory-mapped or time-slice reader | `plugins/O-simpleSampler/Source/PluginProcessor.cpp` | `juce::AudioBuffer<float> tmp (nCh, nSmp);` | design as built |
| 2 | streaming | The decode size is the header length cast to int with no ceiling; the 30 s cap applies only after the full decode | `plugins/O-simpleSampler/Source/PluginProcessor.cpp` | `(int) reader->lengthInSamples` | design as built |
| 3 | loading | Resample once at load to the engine rate with the stock streaming Lagrange interpolator per channel; ratio = source rate / engine rate; output length floor(N / ratio) | `plugins/O-simpleSampler/Source/PluginProcessor.cpp` | `juce::LagrangeInterpolator interp;` | design as built |
| 4 | loading | Output is capped at 30 s x engine rate; longer sources are truncated and flagged for a UI notice | `plugins/O-simpleSampler/Source/PluginProcessor.cpp` | `maxOut = (int) (kMaxSourceSeconds * engineRate);` | design as built |
| 5 | loading | WAV / AIFF / FLAC through the basic format set; an invalid reader keeps the previous source | `plugins/O-simpleSampler/Source/PluginProcessor.cpp` | `fmt.registerBasicFormats();` | design as built |
| 6 | loading | Every channel is resampled and stored, but the voice reads channel 0 only and adds that mono value to every output channel | `plugins/O-simpleSampler/Source/PluginProcessor.cpp` | `? src->getReadPointer (0) : nullptr;` | design as built |
| 7 | loading | Publish off the audio thread under a mutex: the current buffer moves to a one-deep retired slot, the new buffer becomes current, a raw atomic pointer is stored with release | `plugins/O-simpleSampler/Source/PluginProcessor.cpp` | `retiredSource = std::move (currentSource);` | design as built |
| 8 | loading | The audio thread loads the raw pointer once per block (acquire) and never holds a shared_ptr; each voice gets a raw const float pointer and a length | `plugins/O-simpleSampler/Source/PluginProcessor.cpp` | `auto* src = sourceForAudio.load (std::memory_order_acquire);` | design as built |
| 9 | loading | The retired buffer is freed on the publishing thread at the next publish; depth 1 assumes user-paced swaps | `plugins/O-simpleSampler/Source/PluginProcessor.h` | `previous generation is held one swap longer by retiredSource` | design as built |
| 10 | loading | Every prepareToPlay re-decodes the active source at the new rate; a dropped file has no path, is not persisted and falls back to the bundled piano at the next prepare or state restore | `plugins/O-simpleSampler/Source/PluginProcessor.cpp` | `A "dropped:<name>" identity has no` | design as built |
| 11 | loading | Bundled source: one procedurally generated piano.wav (24-bit mono, 44.1 kHz, 396,944 bytes), self-authored, licensed AGPL-3.0-or-later with the repository | `plugins/O-simpleSampler/Source/samples/LICENSE.md` | `License: **AGPL-3.0-or-later**, together with the rest of this repository` | design as built |
| 12 | loading | The bundled sample's recorded root (48, YIN f0 about 131.6 Hz) is seeded into the live root key on a fresh instance via the AsyncUpdater; the parameter default stays 60 | `plugins/O-simpleSampler/Source/PluginProcessor.h` | `static constexpr int kBuiltInRoot[kNumBuiltIns] = { 48 };` | design as built |
| 13 | loading | Since 1.1.0 the built-in set is the piano only; three commercial-library sources were withdrawn and the source selector parameter removed (21 to 20 parameters) | `plugins/O-simpleSampler/CHANGELOG.md` | `The built-in source set is now **piano only**` | design as built |
| 14 | mapping | One shared sound applies to every note and channel; no key or velocity zones | `plugins/O-simpleSampler/Source/SampleSound.h` | `appliesToNote` | design as built |
| 15 | playhead | Play rate = 2^((note - root + tune + fine/100) / 12) in double, computed once at note-on from the live root key | `plugins/O-simpleSampler/Source/SampleVoice.h` | `voiceRate = std::pow (2.0,` | design as built |
| 16 | playhead | The read position is double; it seeds at the region start, or at the region end when reverse is on | `plugins/O-simpleSampler/Source/SampleVoice.h` | `readPos = params.reverse ? (double) params.endSamp : (double) params.startSamp;` | design as built |
| 17 | playhead | Every read casts the double position to float; the tap index is (int) pos (truncation toward zero) and the fraction pos - i0 is computed in float | `plugins/O-simpleSampler/Source/SampleVoice.h` | `const float frac = pos - (float) i0;` | design as built |
| 18 | interpolation | 3rd-order 4-point Lagrange, stateless random access, taps ym1, y0, y1, y2 with frac in [0, 1) between y0 and y1, Horner evaluation, float throughout | `plugins/O-simpleSampler/Source/dsp/LagrangeInterpolation.h` | `inline float lagrangeInterpolate (float ym1, float y0, float y1, float y2, float frac)` | design as built |
| 19 | interpolation | Each tap index is clamped to [0, len - 1], so a read off either end repeats the edge sample (no out-of-bounds read) | `plugins/O-simpleSampler/Source/SampleVoice.h` | `const int   im1  = juce::jlimit (0, len - 1, i0 - 1);` | design as built |
| 20 | interpolation | No oversampling; a first-order one-pole engages only when the rate is above 1, cutoff 0.5 fs / rate, coefficient computed once per note | `plugins/O-simpleSampler/Source/SampleVoice.h` | `aaEngaged = (voiceRate > 1.0);` | design as built |
| 21 | loop | Loop modes Off / Forward / Ping-Pong; bounds are percent of the region, then overwritten by zero-cross snaps, then clamped start in [regionStart, regionEnd - 1], end in [start + 1, regionEnd] | `plugins/O-simpleSampler/Source/PluginProcessor.cpp` | `loopAbsStart = juce::jlimit (p.startSamp, p.endSamp - 1, loopAbsStart);` | design as built |
| 22 | loop | Crossfade 0-500 ms (default 10 ms, skew 0.4) converted at the engine rate and clamped to half the loop length | `plugins/O-simpleSampler/Source/PluginProcessor.cpp` | `p.xfadeSamp = juce::jlimit (0, (loopAbsEnd - loopAbsStart) / 2,` | design as built |
| 23 | loop | Forward: a dual-head equal-power fade over the last xfade samples; the incoming head reads pos - loopLen (offset 0), so at loopEnd it equals the read at loopStart | `plugins/O-simpleSampler/Source/SampleVoice.h` | `readSourceLagrange (src, len, (float) (readPos - loopLen));` | design as built |
| 24 | loop | The wrap subtracts the loop length in a while loop, keeping the fractional phase; the AA state carries across the wrap | `plugins/O-simpleSampler/Source/SampleVoice.h` | `readPos -= (double) loopLen;` | design as built |
| 25 | loop | Ping-pong reflects to 2 x bound - pos and flips direction; the fade mixes in the mirrored head near the turnaround | `plugins/O-simpleSampler/Source/SampleVoice.h` | `readPos = 2.0 * (double) loopEnd - readPos;` | design as built |
| 26 | loop | A loop of 1 sample or less falls back to the one-shot path | `plugins/O-simpleSampler/Source/SampleVoice.h` | `const bool validLoop = (loopMode != 0 && loopLen > 1);` | design as built |
| 27 | loop | Zero-cross snap off the audio thread: within plus or minus 256 samples, the sign change with the smallest magnitude wins (not the nearest one) | `plugins/O-simpleSampler/Source/PluginProcessor.cpp` | `int snapToZeroCross (const float* d, int len, int nominal, int W = 256) noexcept` | design as built |
| 28 | loop | Reverse seeds the direction at note-on, independent of the loop mode | `plugins/O-simpleSampler/Source/SampleVoice.h` | `dir     = params.reverse ? -1 : +1;` | design as built |
| 29 | loop | End of sample (one-shot): forward stops at the region end, reverse at the region start; the envelope is reset and the voice freed | `plugins/O-simpleSampler/Source/SampleVoice.h` | `One-shot end: forward stops at endSamp, reverse stops at startSamp.` | design as built |
| 30 | envelope | One stock ADSR per voice; defaults attack 5 ms, decay 0.3 s, sustain 1.0, release 0.2 s; times 0-5 s with skew 0.35 | `plugins/O-simpleSampler/Source/PluginProcessor.cpp` | `constexpr float kAdsrTimeSkew = 0.35f;` | design as built |
| 31 | envelope | Envelope settings are pushed per block only when changed and never during release; mid-release changes apply at the next note-on (1.3.1) | `plugins/O-simpleSampler/Source/SampleVoice.h` | `if (! releasing && ! sameAdsr (p.amp, appliedAmpParams))` | design as built |
| 32 | envelope | Velocity level = (1 - v) + v x velocity with v = velocity sensitivity / 100 (default 50 %) | `plugins/O-simpleSampler/Source/SampleVoice.h` | `velLevel = (1.0f - v) + v * juce::jlimit (0.0f, 1.0f, velocity);` | design as built |
| 33 | envelope | One-shot region-end declick: raised-cosine VCA taper over min(region / 4, floor(5 ms x fs)) samples, measured on the read axis | `plugins/O-simpleSampler/Source/SampleVoice.h` | `const int endRampSamp = juce::jmin ((params.endSamp - params.startSamp) / 4,` | design as built |
| 34 | voice steal | 16 voices pre-allocated in the stock synthesiser, note stealing on; voice choice and steal policy are not overridden | `plugins/O-simpleSampler/Source/PluginProcessor.cpp` | `synth.setNoteStealingEnabled (true);` | design as built |
| 35 | voice steal | A steal reaches stopNote without tail-off, which resets the envelope instantly; startNote then clears the filter and restarts the attack (no steal fade) | `plugins/O-simpleSampler/Source/SampleVoice.h` | `// hard stop (voice steal)` | design as built |
| 36 | voice steal | The constructor comment says "quietest/oldest"; the stock policy has no loudness term (same pitch first, then oldest released, protecting the lowest and highest held notes) | `plugins/O-simpleSampler/Source/PluginProcessor.cpp` | `// steal quietest/oldest voice on overflow` | design as built |
| 37 | other | Pitch wheel and controllers are ignored by the voice | `plugins/O-simpleSampler/Source/SampleVoice.h` | `void pitchWheelMoved (int) override {}` | design as built |
| 38 | grain mode | Stretch: fixed 60 ms Hann grains, hop half a grain (2x overlap, no normaliser), 4 grains per voice, steal the oldest | `plugins/O-simpleSampler/Source/SampleVoice.h` | `samplesUntilNextGrain = juce::jmax (1, (int) (lenSamp * 0.5f));` | design as built |
| 39 | grain mode | The Stretch time axis is double and advances 1 sample per output sample; loop, reflect and end act on it; each grain starts at the time axis and reads at the key rate | `plugins/O-simpleSampler/Source/SampleVoice.h` | `timePos += 1.0 * (double) dir;` | design as built |
| 40 | grain mode | A grain's read position and rate are float and advance by float addition per sample | `plugins/O-simpleSampler/Source/dsp/Grain.h` | `absolute fractional position in the SOURCE buffer (samples)` | design as built |
| 41 | grain mode | The pitch mode is latched at note-on; a switch affects only the next note | `plugins/O-simpleSampler/Source/SampleVoice.h` | `latchedPitchMode = params.pitchMode;` | design as built |
| 42 | grain mode | Hann table of 2048 points read with linear interpolation, built once in the processor and shared read-only by all voices | `plugins/O-simpleSampler/Source/dsp/WindowLuts.h` | `explicit WindowLuts (int lutSize = 2048)` | design as built |
| 43 | filter | Per-voice TPT state-variable lowpass; cutoff clamped 20 Hz to 0.45 fs; resonance 0-100 % maps to Q 0.707-12; 20 ms smoothing in the processor, pushed once per block | `plugins/O-simpleSampler/Source/PluginProcessor.cpp` | `0.0f, 100.0f, 0.707f, 12.0f);` | design as built |
| 44 | other | Vintage: sample-and-hold from fs down to 3 kHz, then 16 to 8 bits; full bypass at 0 | `plugins/O-simpleSampler/Source/SampleVoice.h` | `bit-for-bit clean at 0` | design as built |
| 45 | other | A non-finite voice sample is zeroed per sample; the processor also scrubs the block | `plugins/O-simpleSampler/Source/SampleVoice.h` | `if (! std::isfinite (outv)) outv = 0.0f;` | design as built |
| 46 | loop | Pre-build: the incoming head read pos - loopLen + xfade (the MicrotonalSampler port); superseded by row 23 | `plugins/O-simpleSampler/.planning/stages/2-dsp/RESEARCH.md` | `(readPos - loopLen + xfadeSamp)` | pre-build superseded |
| 47 | loop | Pre-build: at the seam the primary head jumps to loop start + xfade; superseded by row 24 | `plugins/O-simpleSampler/.planning/research/ARCHITECTURE.md` | `at the seam the primary head jumps to` | pre-build superseded |
| 48 | loading | Pre-build: atomic shared_ptr swap, old buffer reaped by refcount on whichever thread drops it; superseded by rows 7-9 (Stage 4) | `plugins/O-simpleSampler/.planning/stages/2-dsp/RESEARCH.md` | `Old buffer is reaped automatically by refcount` | pre-build superseded |
| 49 | loading | Pre-build (Stage 4): four built-ins with roots 48 / 69 / 69 / 60; superseded by row 13 (1.1.0) | `plugins/O-simpleSampler/.planning/stages/4-polish/VERIFICATION.md` | `4 built-ins wired (piano/cello/pizz/hit, roots 48/69/69/60)` | pre-build superseded |
| 50 | other | Pre-build: a pitch-wheel bend of plus or minus 2 semitones; superseded by row 37 | `plugins/O-simpleSampler/.planning/research/ARCHITECTURE.md` | `semitone bend (sibling pattern)` | pre-build superseded |

## Boundaries and precision

- **Playhead and position types.** Repitch position `readPos` and rate `voiceRate` are double; the Stretch time axis `timePos` is double; grain `readPos` and `rate` are float; samples are float; the source length is int. Source `plugins/O-simpleSampler/Source/SampleVoice.h` (grep `double readPos   = 0.0;`), `Source/dsp/Grain.h` (grep `float  rate          = 1.0f;`).
- **Fractional index.** Every read narrows the double position to float, then `i0 = (int) pos` and `frac = pos - (float) i0` in float. A float at magnitude 2^k has spacing 2^(k - 23), so the fraction resolution is 1/8 sample from 2^20 samples (21.8 s at 48 kHz, 23.8 s at 44.1 kHz) and 1/2 sample from 2^22 (21.8 s at 192 kHz); at 2^23 samples (174.8 s at 48 kHz) a float holds no fraction at all (derived). The 30 s cap keeps a source below 2^21 samples at 48 kHz and below 2^23 at 192 kHz (derived). Source `SampleVoice.h` (grep `static float readSourceLagrange (const float* src, int len, float pos) noexcept`).
- **Stretch increment quantisation (derived, not measured).** A grain advances `g.readPos += g.rate` in float, so each step rounds to the spacing at the current position: the effective rate is the rate rounded to a multiple of 2^(k - 23). One semitone up (1.0595) reads as 1.0625 (+5.0 cents) between 2^16 and 2^20 samples (1.4-21.8 s at 48 kHz) and as 1.0 (-100 cents) past 2^20 samples. Source `SampleVoice.h` (grep `g.readPos += g.rate;`).
- **Interpolator at the first and last samples.** Taps i0 - 1 .. i0 + 2 are each clamped to [0, len - 1]: at i0 = 0 the left tap repeats sample 0; at i0 = len - 2 the right tap repeats the last sample; at i0 = len - 1 both right taps do. A negative position truncates toward zero, so pos in (-1, 0) gives i0 = 0 with a negative fraction (the cubic extrapolates) and pos below -1 reads clamped taps (derived). Source `SampleVoice.h` (grep `const int   ip2  = juce::jlimit (0, len - 1, i0 + 2);`).
- **Where negative or past-end reads occur (derived).** Forward-loop incoming head: pos - loopLen spans [loopStart - xfade, loopStart), negative whenever loopStart < xfade; this holds on default settings (loop start 0 %, region start 0 %, snapped within 256 samples; 10 ms = 441 samples at 44.1 kHz), so the fade-in leg reads the clamped first samples. Reverse loop: pos + loopLen reaches loopEnd + xfade; ping-pong mirror 2 x bound - pos reaches xfade past either bound; both clamp at the buffer ends. Grains near a region or loop edge read past it and clamp (2-dsp VERIFICATION 2.2b notes).
- **Region clamps.** start = floor(start % x N) clamped [0, N - 1]; end clamped [start + 1, N]; snapped values replace them when 0 <= snapStart < N and start < snapEnd <= N. The snap clamps the nominal to N - 1, so End = 100 % ends at most at N - 1 (the last sample is not played) (derived). A region narrower than the snap window can invert; the voice then sees end <= start and frees itself (silence). Source `plugins/O-simpleSampler/Source/PluginProcessor.cpp` (grep `if (se > p.startSamp && se <= srcLen)     p.endSamp = se;`).
- **Loop clamps.** Loop start in [region start, region end - 1], loop end in [loop start + 1, region end]; crossfade samples in [0, loopLen / 2]; loopLen <= 1 is one-shot. Forward wrap is `while (pos >= end) pos -= len` (and the mirror for reverse); ping-pong reflects at >= end and <= start. Rows 21, 22, 24-26.
- **End of sample.** One-shot forward ends at pos >= region end, reverse at pos <= region start: the envelope resets and the voice frees in that sample. The declick ramp is min(region / 4, floor(0.005 fs)) samples on the read axis, so its output duration scales with 1 / rate (2.5 ms at rate 2, 20 ms at rate 0.25 at 48 kHz) (derived). A release tail that reaches the region end is cut by the same ramp. With a valid loop no ramp applies; the loop continues through the release.
- **Pitch ratio.** double, 2^(semitones / 12), fixed at note-on; root, tune and fine changes reach only the next note (derived from row 15).
- **Velocity, round-robin, choke.** No velocity layers, no round-robin, no choke groups: one sample, one sound for all notes. Velocity scales level only (row 32).

## Key numbers

| Quantity | Value | Conditions | Source | Kind |
|---|---|---|---|---|
| Voice pool | 16, stock steal | any rate | shipped code, grep `kMaxVoices         = 16` | derived |
| Interpolator | 4 taps, 3rd order, float | every Repitch read and grain read | shipped code, grep `lagrangeInterpolate` | derived |
| Source cap | 30 s = 1,440,000 samples | 48 kHz engine rate | shipped code, grep `kMaxSourceSeconds` | derived |
| Bundled sample | about 3.0 s (132,300 samples), root 48 | 24-bit mono 44.1 kHz, 396,944 bytes | samples LICENSE.md | derived |
| Loop crossfade | 0-500 ms, default 10 ms (480 samples), at most loopLen / 2 | 48 kHz | shipped code, grep `0.0f, 500.0f, 0.01f, 0.4f` | derived |
| Zero-cross window | plus or minus 256 samples | per marker | shipped code, grep `int W = 256` | derived |
| Region-end ramp | at most 5 ms (240 samples on the read axis) | 48 kHz, one-shot | shipped code, grep `0.005 * fs` | derived |
| AA one-pole | g = 1 - exp(-pi / rate); g = 0.79 at rate 2 | rate > 1 | shipped code, grep `aaCoeff   = aaEngaged` | derived |
| Stretch grain | 60 ms = 2880 samples, hop 1440, 4 per voice | 48 kHz | shipped code, grep `kStretchGrainMs` | derived |
| Fraction resolution | 1/8 sample past 2^20 samples (21.8 s) | 48 kHz, float read position | shipped code, grep `float pos) noexcept` | derived |
| Repitch tuning | f48 = 131.2 Hz, f60 / f48 = 2.000, f36 / f48 = 0.501 | 44.1 kHz, block 512, autocorrelation | 2-dsp VERIFICATION gate | measured as built |
| Pitch / time independence | duration ratio note 36 / 48: Repitch 1.89, Stretch 0.93 | 44.1 kHz, block 512 | 2-dsp VERIFICATION gate | measured as built |
| Loop seam | max sample delta 0.004; continuity 0.953 fwd, 0.944 ping-pong | 44.1 kHz, loop 20-45 %, 0 / 10 / 100 ms | 2-dsp VERIFICATION gate | measured as built |
| Note-off tail | tailRms 0.0116 vs 0.0000 before the 1.3.1 fix | sustain 0, decay 3 s, forward loop | CHANGELOG entry 1.3.1 | measured as built |

## Verification gates

All gates are the offline render harness (`OUARICON_BUILD_TESTS`, off by default, not in CI), fs 44.1 kHz, block 512, plus auval and pluginval strictness 5. Gates are described, not re-run here. CHANGELOG 1.4.0 records "ALL PASS, 12 probes" with 1.3.1's numbers unchanged.

| Gate | Stimulus | Threshold | Negative control | Result | Source path |
|---|---|---|---|---|---|
| makes-sound | defaults, note 48 held 1 s | rms > 0.005 over 50-300 ms, all finite | none | rms 0.215 | `plugins/O-simpleSampler/.planning/stages/2-dsp/VERIFICATION.md` |
| repitch-tuning | notes 36 / 48 / 60, Repitch | f48 within 8 % of 131 Hz; f60/f48 in (1.85, 2.15); f36/f48 in (0.43, 0.57) | none | 131.2 Hz, 2.000, 0.501 | same |
| stretch-pitch-tracks | notes 48 / 60, Stretch | f60/f48 in (1.8, 2.2) | none | 2.012 | same |
| stretch-time-independence | one-shot full region, notes 36 / 48, both modes | Repitch ratio > 1.6, Stretch < 1.3, Repitch > 1.4 x Stretch | Repitch itself is the contrast | 1.89 vs 0.93 | same |
| loop-seam-continuity | loop 20-45 %, fwd at 0 / 10 / 100 ms, ping-pong at 10 ms, 2.5 s | continuity > 0.85 and max delta < 0.5 | none | 0.953 / 0.944; delta 0.004 | `plugins/O-simpleSampler/tests/render-harness/main.cpp` |
| region-end-declick | End 30 %, one-shot note 48 | final 6 ms max delta < 0.5 x preceding peak | a hard cut is about the content level (stated, not run) | 0.0008 | same |
| vintage-clean-at-zero | vintage 0 vs 100 | relative difference > 0.05; flatness ratio > 1.2 | vintage 100 must differ | flatness 0.0026 vs 0.309 | `plugins/O-simpleSampler/.planning/stages/2-dsp/VERIFICATION.md` |
| aa-uptranspose-stable | note 84 (rate 8), both modes | finite, peak < 2.0, rms > 0.0003 | none; no aliasing measure | pass | same |
| stress-bounded | 5-note chord, Stretch, vintage 80, cutoff 300 Hz, res 85 %, loop on | peak < 20, held rms > 0.001, tail rms < 0.02 | none; 5 notes never reach the 16-voice cap | tail rms 0.0000 | same |
| noteoff-click | sustain 0, decay 3 s, release 0.3 s, loop on, note-off at 0.85 s | tail rms > 0.2 x pre rms | v1.3.0 voice code: tail rms 0.0000, fails | pre 0.0274 / tail 0.0116 | `plugins/O-simpleSampler/CHANGELOG.md` |
| auval / pluginval | build | AU validation; pluginval strictness 5, VST3 and AU | none | pass (Stage 4, 21 then 20 params) | `plugins/O-simpleSampler/.planning/stages/4-polish/VERIFICATION.md` |

## CHANGELOG entries that change the technique

| Plugin | Version | Entry (grep token) | Changes the technique? | Effect on doc |
|---|---|---|---|---|
| O-simpleSampler | 1.0.0 | `**Polyphonic keyboard sampler** (16-voice)` | yes | whole engine: Repitch / Stretch, loop, declick, raw-pointer handoff |
| O-simpleSampler | 1.1.0 | `**Three built-in sources` | yes | one bundled source; selector removed; 20 parameters |
| O-simpleSampler | 1.2.0 | `Source/samples/LICENSE.md` | no (provenance) | licence fact for the bundled sample |
| O-simpleSampler | 1.3.1 | `**Clicks on note-off, at any settings**` | yes | envelope push gated on change and not-releasing |
| O-simpleSampler | 1.6.2 | `**Output level now starts at` | no | output default and preset ownership only |
| O-simpleSampler | 1.3.0, 1.4.0 - 1.6.1, 1.6.3 | `No DSP` | no | UI, i18n, WebView backend |

## Deviation ledger

| Item | Claimed (CONTEXT / RESEARCH / memory / plugin research) | As built | Source |
|---|---|---|---|
| Loop incoming head | 2-dsp RESEARCH P3.2: pos - loopLen + xfade | offset 0, so the wrap is sample-continuous at any fade length | `SampleVoice.h` (grep `(float) (readPos - loopLen)`) |
| Loop seam jump | ARCHITECTURE: primary head jumps to loop start + xfade | wrap subtracts loopLen | `SampleVoice.h` (grep `readPos -= (double) loopLen;`) |
| Source swap | 2-dsp RESEARCH §4: shared_ptr atomic swap, refcount reaping, message thread only | raw atomic pointer, mutex off-audio, depth-1 retirement; prepareToPlay also publishes on the host thread | `PluginProcessor.h` (grep `std::atomic<juce::AudioBuffer<float>*> sourceForAudio`) |
| Built-in set | Stage 4: piano, cello, pizz, hit | piano only since 1.1.0 | `CHANGELOG.md` (grep `**piano only**`) |
| Pitch wheel | ARCHITECTURE: plus or minus 2 semitones | ignored | `SampleVoice.h` (grep `void pitchWheelMoved (int) override {}`) |
| Steal policy | ARCHITECTURE and constructor comment: steal quietest / oldest | stock policy, no loudness term; hard stop with no fade | `~/JUCE` `juce_Synthesiser.cpp` findVoiceToSteal; `SampleVoice.h` (grep `// hard stop (voice steal)`) |
| Zero-cross snap | ARCHITECTURE: nearest zero crossing | smallest-magnitude sign change within plus or minus 256 | `PluginProcessor.cpp` (grep `if (v < bestAbs) { bestAbs = v; best = idx; }`) |
| Playhead display | ARCHITECTURE: `std::atomic<double> displayPlayhead` | float, normalised to the region | `PluginProcessor.h` (grep `std::atomic<float> displayPlayhead { 0.0f };`) |
| Fallback oversampling | ARCHITECTURE: 2x only if aliasing exceeds the harness budget | the harness has no aliasing budget; no oversampling | `main.cpp` (grep `aa-uptranspose-stable`) |
| Release status | LICENSE.md: zero published releases | 1.2.0 was the first published release; newest tag 1.6.1 | `CHANGELOG.md` (grep `First published release.`) |

## Pitfalls

| Rule | Source path (grep token) | Memory slug |
|---|---|---|
| Push envelope settings only on change and never during release; a sustain-0 push zeroes the release rate and cuts the tail | `plugins/O-simpleSampler/Source/SampleVoice.h` (grep `clobbering the envelopeVal-based`) | none |
| A long loop fade needs the incoming head at offset 0, or the seam jumps by about the fade length | `plugins/O-simpleSampler/Source/SampleVoice.h` (grep `incoming(loopEnd⁻)=read(loopStart) requires`) | none |
| A region end needs its own ramp: an envelope reset idles instantly, so the release never runs there | `plugins/O-simpleSampler/Source/SampleVoice.h` (grep `UNREACHABLE from the region-end path`) | none |
| Give the audio thread a raw pointer and retire the old buffer off-thread; a held shared_ptr can free on the audio thread | `plugins/O-simpleSampler/Source/PluginProcessor.h` (grep `it can never become the last owner and free a buffer`) | none |
| Build the window table once and share it; building it allocates | `plugins/O-simpleSampler/Source/SampleVoice.h` (grep `WindowLuts::build() allocates`) | none |
| Do not name voice or sound classes SamplerVoice / SamplerSound (ambiguous with the JUCE classes under the namespace import) | `plugins/O-simpleSampler/Source/SampleSound.h` (grep `Keep this name`) | none |
| The stock steal path allocates and takes a lock on the audio thread | `plugins/O-simpleSampler/Source/PluginProcessor.cpp` (grep `synth.setNoteStealingEnabled (true);`) | (memory: `critical_juce_synthesiser_voice_steal_allocates`) |
| A float read position limits the fraction and quantises a float increment; keep positions double through the read | `plugins/O-simpleSampler/Source/dsp/Grain.h` (grep `float  readPos       = 0.0f;`) | none |
| A steal gate needs more notes than voices | `plugins/O-simpleSampler/tests/render-harness/main.cpp` (grep `{ 36, 43, 48, 55, 60 }`) | (memory: `pattern_gate_stimulus_below_threshold_is_vacuous`) |
| Pitch probes on Stretch use autocorrelation; the grain comb confounds spectral bins | `plugins/O-simpleSampler/tests/render-harness/main.cpp` (grep `the Stretch grain comb confounds`) | none |

## Open items

1. **Stretch pitch quantisation (derived, not measured).** Float grain position plus float increment rounds the per-sample step: about +5 cents for one semitone up from 2^16 samples (1.4 s at 48 kHz), unison past 2^20 (21.8 s). For `/improve`: an autocorrelation probe at a late region start.
2. **Repitch fraction resolution (derived).** 1/8 sample past 21.8 s at 48 kHz, 1/2 sample past 21.8 s at 192 kHz. For `/improve`: pass the double position into the read.
3. **Default forward loop reads before the buffer (derived).** With loop and region start at 0 %, the incoming fade leg spans negative positions and reads the clamped first samples (near zero after the snap), so the seam dips instead of crossfading. `loop-seam-continuity` starts its loop at 20 % and cannot see it. For `/improve`: a gate at loop start 0 %.
4. **Steal is a hard cut, and no gate reaches the cap (derived).** The stock steal resets the envelope instantly; the stress chord uses 5 notes against 16 voices. Input for 31-15 (DSP-06).
5. **Unbounded decode.** The full file is decoded before the 30 s cap, and the int64 length is cast to int with no ceiling (digest A has an int64 ceiling of 2^28). For `/improve`.
6. **No aliasing gate.** The anti-alias filter is first order; `aa-uptranspose-stable` checks only finite and bounded output. Same gap as digest A item 3; record for 31-14.
7. **Dropped source lost on prepare (derived).** A host rate change or session reload replaces a dropped file with the bundled piano without notice.
8. **Precision threshold in digest A.** 31-DSP05-MICROTONAL.md says a float position reaches one-sample spacing at 2^24 samples; float spacing is 1 from 2^23 (derived). 31-14 should use 2^23 (174.8 s at 48 kHz).
9. **Stale text.** The constructor comment's "quietest/oldest" and LICENSE.md's "zero published releases" disagree with the code and the tags.
10. **Gates outside CI.** The harness is opt-in (`OUARICON_BUILD_TESTS` OFF); results come from VERIFICATION and CHANGELOG notes.
