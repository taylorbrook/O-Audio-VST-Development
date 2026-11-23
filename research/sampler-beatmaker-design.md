---
title: "Sample playback instruments and the step beatmaker, as built"
created: 2026-11-21
last_verified: 2026-11-21
juce_version: "8.0.15"
summary: "Decode every sample whole into RAM, bucket velocity by (v - 1) / floor(128 / layers) so an edge value picks the lower layer, keep the playhead double through the interpolator and clamp the loop crossfade to half the loop; as built a float read position keeps 1/8 sample of resolution from 21.8 s and none at 174.8 s (2^23 samples, 48 kHz), and the step clock places every 16th on its rounded sample (0 samples error over 47 hits, 44.1 kHz)."
domain: dsp
type: reference
keywords: [sampler, multi-sample, velocity-layers, round-robin, dynamic-crossfade, keyswitch, loop-crossfade, interpolation, lagrange, hermite, playhead-precision, sample-loading, disk-streaming, beatmaker, step-sequencer, humanize, swing, drum-synthesis, hat-choke]
stages: [2]
agents: [dsp, research]
status: current
plugins: [O-MicrotonalSampler, O-simpleBeatmaker, O-simpleSampler]
---

# Sample playback instruments and the step beatmaker, as built

A sample instrument turns a note into a read of recorded audio at a pitch ratio, and a step beatmaker turns a grid and a host clock into sample-accurate triggers; this doc records how the suite's two sample voices and its drum sequencer do both.

- Decode the whole file into RAM off the audio thread, publish it by pointer, and free the old buffer on a non-audio thread.
- Bucket velocity with integer division on (v - 1), so a value exactly at a layer's top edge selects the lower layer, and pin each edge with a test.
- Keep the read position in double through the fractional-index computation; a float position has no fraction left at 2^23 samples.
- Clamp the loop crossfade to half the loop and read the incoming leg at the position minus the loop length, so the wrap is sample-continuous.
- Enumerate sequencer steps over a window shifted half a sample early and anchor each offset to the bar grid, so a step on a block edge fires once, on its rounded sample.

## Sources

| Path | Role |
|---|---|
| `plugins/O-MicrotonalSampler/Source/MicrotonalSamplerVoice.h` | shipped code |
| `plugins/O-MicrotonalSampler/Source/MicrotonalSamplerVoice.cpp` | shipped code |
| `plugins/O-MicrotonalSampler/Source/VoiceDsp.h` | shipped code |
| `plugins/O-MicrotonalSampler/Source/SampleMap.h` | shipped code |
| `plugins/O-MicrotonalSampler/Source/SampleLoader.cpp` | shipped code |
| `plugins/O-MicrotonalSampler/Source/LoaderSupport.h` | shipped code |
| `plugins/O-MicrotonalSampler/Source/FilenameParser.cpp` | shipped code |
| `plugins/O-MicrotonalSampler/Source/TechniqueDefaults.h` | shipped code |
| `plugins/O-MicrotonalSampler/Source/TriggerMapping.h` | shipped code |
| `plugins/O-MicrotonalSampler/Source/RetiredMapReaper.h` | shipped code |
| `plugins/O-MicrotonalSampler/Source/PluginProcessor.h` | shipped code |
| `plugins/O-MicrotonalSampler/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-MicrotonalSampler/Source/tests/loop_crossfade_check.cpp` | shipped test |
| `plugins/O-MicrotonalSampler/Source/tests/dynamics_layer_check.cpp` | shipped test |
| `plugins/O-MicrotonalSampler/Source/tests/merge_rr_check.cpp` | shipped test |
| `plugins/O-MicrotonalSampler/Source/tests/ks_default_check.cpp` | shipped test |
| `plugins/O-MicrotonalSampler/Source/tests/cc_pc_trigger_check.cpp` | shipped test |
| `plugins/O-MicrotonalSampler/Source/tests/loader_robustness_check.cpp` | shipped test |
| `plugins/O-MicrotonalSampler/Source/tests/aliasing_check.cpp` | shipped test |
| `plugins/O-MicrotonalSampler/CHANGELOG.md` | CHANGELOG |
| `plugins/O-MicrotonalSampler/CMakeLists.txt` | cmake |
| `plugins/O-MicrotonalSampler/docs/dynamics-mapping.md` | plugin research |
| `plugins/O-MicrotonalSampler/.planning/stages/2-dsp/VERIFICATION.md` | plugin verification |
| `plugins/O-MicrotonalSampler/.planning/stages/4-polish/VERIFICATION.md` | plugin verification |
| `plugins/O-simpleSampler/Source/SampleSound.h` | shipped code |
| `plugins/O-simpleSampler/Source/SampleVoice.h` | shipped code |
| `plugins/O-simpleSampler/Source/dsp/LagrangeInterpolation.h` | shipped code |
| `plugins/O-simpleSampler/Source/dsp/Grain.h` | shipped code |
| `plugins/O-simpleSampler/Source/PluginProcessor.h` | shipped code |
| `plugins/O-simpleSampler/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-simpleSampler/Source/samples/LICENSE.md` | plugin research |
| `plugins/O-simpleSampler/tests/render-harness/main.cpp` | shipped test |
| `plugins/O-simpleSampler/CHANGELOG.md` | CHANGELOG |
| `plugins/O-simpleSampler/CMakeLists.txt` | cmake |
| `plugins/O-simpleSampler/.planning/research/ARCHITECTURE.md` | plugin research |
| `plugins/O-simpleSampler/.planning/stages/2-dsp/VERIFICATION.md` | plugin verification |
| `plugins/O-simpleBeatmaker/Source/SequencerClock.h` | shipped code |
| `plugins/O-simpleBeatmaker/Source/TimingFeelEngine.h` | shipped code |
| `plugins/O-simpleBeatmaker/Source/UnifiedTriggerRouter.h` | shipped code |
| `plugins/O-simpleBeatmaker/Source/DrumVoiceEngine.h` | shipped code |
| `plugins/O-simpleBeatmaker/Source/BeatmakerIDs.h` | shipped code |
| `plugins/O-simpleBeatmaker/Source/PluginProcessor.h` | shipped code |
| `plugins/O-simpleBeatmaker/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-simpleBeatmaker/tests/render-harness/main.cpp` | shipped test |
| `plugins/O-simpleBeatmaker/CHANGELOG.md` | CHANGELOG |
| `plugins/O-simpleBeatmaker/CMakeLists.txt` | cmake |
| `plugins/O-simpleBeatmaker/.planning/research/ARCHITECTURE.md` | plugin research |
| `plugins/O-simpleBeatmaker/.planning/stages/2-dsp/VERIFICATION.md` | plugin verification |
| `modules/juce_audio_formats/format/juce_BufferingAudioFormatReader.h` | JUCE 8.0.15 source |
| `modules/juce_audio_formats/format/juce_MemoryMappedAudioFormatReader.h` | JUCE 8.0.15 source |
| `modules/juce_audio_basics/synthesisers/juce_Synthesiser.cpp` | JUCE 8.0.15 source |
| (memory: `project_o_microtonalsampler_cc_dynamic_crossfade`) | memory slug |
| (memory: `project_o_microtonalsampler_keyswitch_optin_default`) | memory slug |
| (memory: `pattern_adsr_setparameters_per_block_kills_release`) | memory slug |
| (memory: `critical_juce_synthesiser_voice_steal_allocates`) | memory slug |
| (memory: `pattern_gate_stimulus_below_threshold_is_vacuous`) | memory slug |
| (memory: `pattern_stereo_in_mono_out_buffer_width_lies`) | memory slug |

All paths read at `a938612e01d3`.

## Problem

Three shipped instruments play notes from stored or synthesised material: a multi-sample voice with velocity and controller-driven dynamic layers, round-robin variants and keyswitched techniques; a single-sample keyboard voice with loops and a granular stretch mode; and a step beatmaker whose drum voices are synthesised, not sampled. None had a technique doc. Each decision that looks small decides an audible result: which layer a velocity at an edge picks, whether a round-robin counter repeats, whether a loop seam clicks, whether a long sample detunes because its position lost precision, whether a step that lands exactly on a block edge fires once and on the right sample. This doc fixes those rules as built, with the boundary and precision contracts stated exactly, and records what is not built: no instrument streams from disk.

## Algorithm

Notation: fs the engine sample rate; N a buffer length in samples; L the number of velocity layers; v a MIDI velocity 1..127; n the round-robin variant count of a cell; spp samples per quarter note; h half a sample in quarter notes, 0.5 / spp.

### Loading and memory model

Both sample voices decode the whole file into RAM; nothing streams. The multi-sample loader reads 65,536-sample blocks on a background thread, polls a cancel predicate between blocks, and stores each variant as a 2-channel float buffer at the host rate (mono duplicated, extra channels dropped), so RAM is 8 bytes per frame: a 10 s sample at 48 kHz costs 3.84 MB. It checks the header length as a 64-bit integer against a 2^28 samples-per-channel ceiling before the int cast and the allocation, and pads the resampler source with one cleared guard sample. Sample-rate conversion runs once at load with a Lagrange interpolator per channel when the rates differ by more than 0.1 Hz; a later host-rate change is absorbed by the play-rate term, not by a reload. The map is a shared snapshot: the message thread swaps in a new map atomically, each voice takes its own reference at note-on and holds it for the note, and a voice that drops the last reference hands the map to a 64-slot ring that an 8 Hz message-thread timer drains, so no free runs on the audio thread.

The single-sample voice decodes at the file's own rate, resamples every channel with the stock streaming Lagrange interpolator (output length floor(N / ratio)), then caps the result at 30 s of engine-rate audio. It reads channel 0 only and adds that mono value to every output channel. It publishes under a mutex off the audio thread: the current buffer moves to a one-deep retired slot and a raw pointer is stored with release ordering; the audio thread loads the pointer once per block and never owns a reference, so it can never free a buffer. Every prepare re-decodes the active source at the new rate. The bundled source is one self-authored, procedurally generated piano sample that carries the repository's licence ([lic-agpl-position](agpl-licensing-dependencies.md#lic-agpl-position)).

### Mapping

The multi-sample map keys a cell by (MIDI note, velocity layer, technique). File names supply the note (C3 = MIDI 60), the layer, a round-robin index and one of 8 technique slots. Lookup takes the nearest-pitch cell, and a tie goes to the lower note, so the sample is transposed up. The requested technique is searched on every layer outward from the requested one, lower layer first at equal distance, before falling back to technique 0. The play rate is (target frequency / the cell note's 12-TET frequency) × (file rate / host rate), in double; the target frequency comes from the tuning engine plus any per-note expression delta, fixed at note-on. The single-sample voice has one sound for every note and channel, no zones, and a rate of 2^((note - root + tune + fine / 100) / 12) in double, fixed at note-on.

### Velocity layers and the layer edge

L is the highest populated layer + 1, clamped to 1..4, so a library on layer 2 alone buckets velocity into 3 bands. The voice rounds velocity to v in 1..127 and divides:

Excerpt at `a938612e01d3` (Sources: shipped code; grep `(vel - 1) / layerWidth`):

```cpp
    const int vel        = juce::jlimit (1, 127, (int) std::round (velocity * 127.0f));
    const int numLayers  = juce::jmax (1, currentMap->numVelocityLayers);
    const int layerWidth = juce::jmax (1, 128 / numLayers);
    const int layerIdx   = juce::jlimit (0, numLayers - 1, (vel - 1) / layerWidth);
```

**Edge rule.** With L = 4 the width is 32 and the bands are 1-32, 33-64, 65-96, 97-127: a velocity exactly at a band's top edge (32, 64, 96) selects the lower layer, and the next value selects the upper. With L = 3 the width is 42, the bands are 1-42, 43-84, 85-127, and 127 clamps from 3 to 2. A shipped test pins the edges for L = 1, 2, 4 and 8 (grep `N=4, vel=32`), but it mirrors the formula rather than calling the voice. If the requested layer is empty, the primary cell falls back to the nearest populated layer, lower on a tie (grep `findCellNearestLayer`).

In velocity mode the primary layer is blended with an adjacent exact layer of the same technique by an equal-power pair fixed at note-on; an empty neighbour means no blend, and a blend amount of 0 is a hard switch. The fade weight is 0.5 (|d| - inner) / fw around a layer centre of (index + 0.5) × width on the 1..127 scale; because the centre uses v and the band uses v - 1, the equal-power point sits half a step below the band edge (derived).

### Round-robin

A cell holds up to 64 variants, chosen at each note-on in one of three modes: Cycle, Random No-Repeat (the default) and Random. One 8-bit atomic counter exists per (note, layer, technique), 4096 in all, with 0xFF meaning "no previous variant".

**Wrap rule.** Cycle takes (last + 1) mod n; the sentinel, or a stale last of n or more, restarts at 0 (grep `next = hasLast ? ((int) last + 1) % N : 0;`). Random No-Repeat draws from n - 1 values and shifts any result at or above the last one up by one, so it never repeats; with no last it draws uniformly. A cell with one variant returns 0 before any counter is touched. The random modes use a per-voice xorshift generator seeded from the voice address and the sample rate. The counter is keyed by the cell's own note, so played notes that map to one nearest cell share a counter. Counters reset to the sentinel on a full reload, on a single-layer replace for that layer, and for every merged cell; a load mode that treats layers as takes appends variants up to the cap. When a selected variant is skipped, the counter is restored. A load group that shares one cell asks for confirmation when no file carries a take token, tokens are mixed, or two indices collide. The single-sample voice and the beatmaker have no round-robin.

### Dynamic layers under a controller

The default dynamics mode crossfades layers live from controller 11 (memory: `project_o_microtonalsampler_cc_dynamic_crossfade`). At note-on the voice gathers every populated layer of the resolved technique in ascending order (up to 4, no gaps, no technique mixing). Every gathered layer advances every sample, so a layer entering mid-note is already time-aligned, but only the two that bracket the controller position are read: d in [0, 1], p = d × (k - 1) for k gathered layers, weights by the same equal-power law between floor(p) and floor(p) + 1 (capped at the top). d = 1 plays the top layer alone; gathered layers are spaced by gathered index, not layer number. Each voice smooths d over 20 ms and seeds it from the live controller value at note-on, not from velocity. A dB-linear ramp sits on top: gain = 10^(range × (d - 1) / 20) with range 0..40 dB, default 20 dB. The processor scans controller 11 once per block (last value wins) into an audio-thread atomic that the voices read; the parameter is only a mirror, which keeps offline export from outrunning it. The post-mix expression gain (controller squared, 10 ms ramp) applies only in velocity mode, so the controller never attenuates twice. Per-technique and per-(technique, layer) trims of up to 12 dB fold into the layer gains at note-on.

### Opt-in keyswitches

Keyswitches are off on a fresh instance (memory: `project_o_microtonalsampler_keyswitch_optin_default`); when on, the default range is MIDI 0..7, one semitone per technique, and every note-on and note-off inside the inclusive range is absorbed rather than played. Technique = note - low edge, clamped to the technique count; a range whose high edge is below its low edge disables the scan (grep `noteNumber - ksLow);`). Per block, the technique cursor resolves keyswitch, then controller band, then program change, then the previous value; the first matching controller band wins, and a note captures the cursor at note-on for its whole life. Because the cursor resolves once per block before rendering, a keyswitch late in a block also sets the technique of notes earlier in that block (derived).

### Loops and the loop crossfade

**Multi-sample.** Every sample of at least 18 samples loops the whole file by default, start 0 and end N - 2; shorter samples are one-shots that hold their last sample until the envelope ends. A manual loop clamps start to [0, N - 1] and end to [start + 1, N]. The crossfade is a fixed 8 samples before the loop end, not clamped to the loop length, with a continuous equal-power phase that reaches 1 at the wrap (grep `(double) (lpEnd - 8)`):

Excerpt at `a938612e01d3` (Sources: shipped code; grep `pos - (double) lpLen + 8.0`):

```cpp
        const float x = juce::jlimit (0.0f, 1.0f, (float) ((pos - fadeStart) / 8.0));
        const auto  w = equalPowerWeights (x);

        const float outSample = cubicInterp (buf, N, pos);
        const float inSample  = cubicInterp (buf, N, pos - (double) lpLen + 8.0);

        return outSample * w.first + inSample * w.second;
```

The incoming leg ends at loop start + 8 while the wrap resumes at loop start, so 8 samples of loop-head material repeat at every wrap (derived from the code, not measured). A manual loop shorter than 8 samples starts its fade before its own start (derived). The wrap is `while (pos >= end) pos -= length`; a non-finite position snaps to the loop start and a zero host rate is replaced by 44.1 kHz, so the loop cannot spin.

**Single-sample.** Loop modes are Off, Forward and Ping-Pong. Bounds are percentages of the play region, replaced by zero-cross snaps (within ±256 samples the sign change with the smallest magnitude wins), then clamped: loop start in [region start, region end - 1], loop end in [loop start + 1, region end]. The crossfade, 0-500 ms (default 10 ms), is converted at the engine rate and clamped to [0, loop length / 2] (grep `p.xfadeSamp = juce::jlimit (0, (loopAbsEnd - loopAbsStart) / 2,`). A loop of 1 sample or less falls back to one-shot. Forward reads the incoming leg at pos - loop length, offset 0, so at the loop end it equals the read at the loop start and the wrap is sample-continuous at any fade length; the wrap subtracts the loop length and keeps the fraction. Ping-pong reflects to 2 × bound - pos and mixes in the mirrored head near the turnaround. With loop and region starting at 0 %, the forward incoming leg reads negative positions, which the interpolator clamps to the first sample, so the default seam dips instead of crossfading (derived).

### Interpolation and the playhead

The multi-sample voice reads with a 4-tap cubic Hermite (Catmull-Rom) kernel; the single-sample voice uses a 4-tap 3rd-order Lagrange kernel, stateless and random access, evaluated in Horner form. Both clamp every tap to [0, N - 1], so a read off either end repeats the edge sample and never reads out of bounds. Neither oversamples. The single-sample voice engages a first-order one-pole only when the rate exceeds 1 (cutoff 0.5 fs / rate, set once per note); the multi-sample voice has no anti-alias filter. The suite's band-limited alternative for transposed reads is described in [band-limited-grain-reader-mipmap-polyphase](band-limited-grain-reader-mipmap-polyphase.md).

**Precision contract.** The multi-sample voice keeps positions and rates in double: the tap is floor(pos) as an int and the fraction (pos - tap) is cast to float only after the subtraction (grep `(float) (pos - (double) i)`). Its buffers are at most 2^28 samples, where a double has a spacing of 2^-24 sample. The single-sample voice stores its position in double but narrows it to float at every read; the tap is (int) pos, truncating toward zero, and the fraction is computed in float:

Excerpt at `a938612e01d3` (Sources: shipped code; grep `static float readSourceLagrange (const float* src, int len, float pos) noexcept`):

```cpp
    static float readSourceLagrange (const float* src, int len, float pos) noexcept
    {
        if (src == nullptr || len <= 0)
            return 0.0f;

        const int   i0   = (int) pos;
        const float frac = pos - (float) i0;
        const int   im1  = juce::jlimit (0, len - 1, i0 - 1);
        const int   ip0  = juce::jlimit (0, len - 1, i0);
        const int   ip1  = juce::jlimit (0, len - 1, i0 + 1);
        const int   ip2  = juce::jlimit (0, len - 1, i0 + 2);
        return lagrangeInterpolate (src[im1], src[ip0], src[ip1], src[ip2], frac);
    }
```

A float at position n in [2^k, 2^(k+1)) has a spacing of 2^(k - 23) samples. The fraction therefore resolves 1/8 sample from 2^20 samples (21.8 s at 48 kHz) and nothing at all from 2^23 samples (174.8 s at 48 kHz) (derived). The 30 s cap keeps a source under 2^21 samples at 48 kHz (1/8-sample resolution at its end) and under 2^23 at 192 kHz (1/2 sample). A position in (-1, 0) truncates to tap 0 with a negative fraction, so the cubic extrapolates. In the granular stretch mode each grain's position and rate are float and advance by float addition, so the per-sample step rounds to the spacing: one semitone up (1.0595) reads as 1.0625, +5.0 cents, between 2^16 and 2^20 samples, and as 1.0 past 2^20 (derived, not measured).

### Envelope and release

Both sample voices use one stock ADSR per voice. The multi-sample voice reads its parameters once at note-on. The single-sample voice pushes envelope settings per block only when they changed and never during release, and applies a change made mid-release at the next note-on; pushing during release recomputes the release rate from the sustain level and, at sustain 0, ends the tail in one block (memory: `pattern_adsr_setparameters_per_block_kills_release`). A one-shot that reaches its region end gets its own raised-cosine taper over min(region / 4, floor(0.005 fs)) samples on the read axis, because resetting the envelope there skips the release; the taper's duration in time scales with 1 / rate. The beatmaker's voices have no attack and no release stage: each envelope jumps to 1 at the trigger and decays as a one-pole, and note-offs are ignored. Envelope shapes in general are compared in [multi-stage-decay-envelopes-comparison](multi-stage-decay-envelopes-comparison.md).

### Voice stealing

Both sample voices sit on the stock JUCE synthesiser class with 16 pre-allocated voices; the multi-sample processor adds a runtime polyphony cap of 1 to 16 (default 16) and, at the cap, hard-stops whatever voice the stock steal search returns before the new note starts. At the default cap of 16 the pool is full, so the victim follows the stock order (same pitch first, then the oldest released, protecting the lowest and highest held notes). Below that the search also sees idle voices and counts one as the lowest held note. At a cap of 15 the real lowest held note loses its protection, and it is stolen when it is the oldest unprotected voice. At a cap of 14 or less, when no active voice is releasing, the search returns a second idle voice and the cap does not hold. Both are derived from the stock code and a policy simulation, not measured (the cap pitfall is in [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md)). In both, the stolen note ends with no fade on that path, and the stock steal path allocates on the audio thread ([rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser); memory: `critical_juce_synthesiser_voice_steal_allocates`). Steal policy, tail ramps and allocation-free stealing are the subject of [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md). The beatmaker has no pool: one instance per drum voice, and a retrigger sets that voice's envelopes back to 1 at once with oscillator phase and filter state carried over.

### The beatmaker path

**One trigger path.** Sequencer hits are written into a member MIDI buffer first; host note-ons inside the block (3 bytes, velocity above 0, filtered by raw bytes so a SysEx message never allocates) are appended. A sequencer hit and a host note for the same drum are indistinguishable downstream, and on the same sample the sequencer hit triggers first, then voices go in row order. No on-screen pad path ships. A 128-entry table maps the General MIDI notes 36, 38, 39, 42, 46 and 45 to kick, snare, clap, closed hat, open hat and tom; other notes and every note-off are ignored, and host MIDI plays whether or not the transport runs. The render is the stock synthesiser's sub-slice loop without its minimum-sub-block coalescing: render every voice up to the event, then trigger, with 1-sample spans allowed. Mute and solo gate a hit at emit time (no feel draw) and again at the trigger for host MIDI.

**Step clock.** The transport is read once per block. A reported host tempo always wins; the tempo control applies only where the host reports none. The pattern runs only while the host plays, or while a preview is on in real time; stopping clears the clock and the late-hit queue and lets ringing voices finish. One step is a 16th, 0.25 quarter note; patterns are 8, 16 or 32 steps on a 6 × 32 grid of atomic 8-bit cells (0 off, 1-127 velocity). The pattern is period-aligned to quarter-note 0: bar start = ppq - fmod(ppq, length × 0.25); the host's bar start and time signature are not read. Enumeration is stateless over a half-open window shifted half a sample early:

Excerpt at `a938612e01d3` (Sources: shipped code; grep `const double lo = ppqStart - halfSamplePpq;`):

```cpp
                const double blockEnd = ppqStart + blockPpq;
                const double halfSamplePpq = 0.5 / samplesPerPpq;
                const double lo = ppqStart - halfSamplePpq;
                const double hi = blockEnd - halfSamplePpq;
```

A step is taken when step ≥ lo - 1e-9 and step < hi - 1e-9 (grep `if (stepPpq >= lo - 1.0e-9 && stepPpq < hi - 1.0e-9)`). Its in-block offset is llround((bar start - ppq) × spp) + llround(k × samples per 16th), clamped to [0, block length - 1], so the MIDI offset and the displayed position agree at half-sample positions. Bars are scanned from -1 to 1 + ceil(block ppq / bar ppq), so a block longer than one period still enumerates every step.

**Block-edge rule.** A step whose exact position is the first sample of a block lies inside the window and fires at offset 0. A step at the last half sample of a block (position N - 0.5) is excluded there and fires at offset 0 of the next block, because llround rounds .5 away from zero onto that block's first sample. Each step fires once, in the block that holds its rounded sample. At 120 BPM and 44.1 kHz a 16th is 5512.5 samples, so every odd step sits on a .5 and rounds up; the offset clamp absorbs a rounding of -1 at a block start (grep `off = juce::jlimit (0, numSamples - 1, off);`). A jump of more than 0.125 quarter note from the last block end is flagged as a loop or relocate and drops the late-hit queue (grep `discontinuityOut = true;`); a smaller backward jump can re-fire a step and a smaller forward one skips the steps in the gap, because no fired-step memory exists (derived). Without a host position, the preview integrates a double step phase at the tempo, wrapped against the current length first. Pattern slots recalled by notes 0-11 switch at the note's own sample: the block splits into segments so later steps read the new grid. Clock positions and samples per quarter note are double; in-bar sample positions are 32-bit, in-block offsets int, and the running block start and queued targets 64-bit; tempo is read once per block, so a ramp inside a block is ignored.

**Timing feel.** Humanisation is late-only: offset = t × humanize × 30 ms × (1 - quantize), with t the mean of two uniforms (centre-weighted, mean 0.5, so the mean lateness is 15 ms at full humanize and no quantize); velocity += s × humanize × 24 × (1 - quantize) with s symmetric, rounded and clamped to 1-127 (grep `static constexpr double kHumanizeMaxSec = 0.030;`). Each drum voice owns one generator seeded with a fixed per-voice constant at every prepare and never reseeded on the audio thread, so a session start or a rate change replays the same sequence, and muting one voice does not shift another's. Four draws are made per committed hit, also at full quantize. The offset is llround(dt × fs) samples added to the nominal offset; a hit that lands past the block end waits in a fixed 64-entry queue keyed by its 64-bit absolute sample and is emitted before the next block's new steps; a full queue drops the hit without notice. Swing is not applied: the swing parameter survives only as a hidden, non-automatable, unread parameter so that sessions load, and a test sets it to maximum and requires every hit at offset 0.

**Synthesised voices, retrigger and choke.** The drum voices are synthesised: five per-voice structs serve six voices, and no sample file or audio-format reader exists. Kick and tom are a sine with an exponential pitch drop and a noise click; the snare adds two sines to band-passed noise; the clap is band-passed noise in four bursts plus a tail; both hats share one high-passed noise source with separate envelopes. Sines come from a shared 1024-point table with linear interpolation, warmed in prepare so its one-time allocation never runs on the audio thread; float oscillator phases are wrapped by one subtraction per sample. Each envelope is env × exp(-1 / (τ fs)), τ floored at 0.1 ms, with the voice idle below 1e-6 (-120 dB). Velocity scales gain only, 0.25 + 0.75 × v / 127. A closed-hat trigger first swaps the open hat's envelope coefficient to a 3 ms time constant, decaying from its current level, then starts the closed envelope; an open-hat trigger restores the long coefficient. The choke works only through a triggered closed hat, so a muted closed hat does not choke, and a closed and an open hat on the same step fire closed then open, so the open hat rings in full (derived). The hats share one filter, so the open hat's own tune and tone controls are read by nothing.

## Key numbers

| Quantity | Value | Conditions | Source | Kind |
|---|---|---|---|---|
| Velocity layer edge | band = (v - 1) / floor(128 / L), clamped to L - 1; L = 4: 1-32, 33-64, 65-96, 97-127; v = 32, 64, 96 select the lower layer | 1 ≤ L ≤ 4; v rounded to 1..127 | shipped code, grep `(vel - 1) / layerWidth`; shipped test | derived |
| Round-robin depth and wrap | up to 64 variants per cell; Cycle (last + 1) mod n; no-repeat draws from n - 1; 4096 counters | 128 notes × 4 layers × 8 techniques | shipped code, grep `next = hasLast ? ((int) last + 1) % N : 0;` | derived |
| Controller morph | 20 ms per-voice smoothing; dynamic range 0-40 dB, default 20 dB (d = 0 is -20 dB) | controller crossfade mode | shipped code, grep `dynamicsSmoother.reset (sampleRate, 0.02);` | derived |
| Multi-sample loop crossfade | fixed 8 samples (0.17 ms), not clamped to the loop; auto loop [0, N - 2] for N ≥ 18 | 48 kHz | shipped code, grep `(double) (lpEnd - 8)` | derived |
| Single-sample loop crossfade | 0-500 ms, default 10 ms (480 samples), clamped to [0, loop length / 2]; loop ≤ 1 sample is one-shot | 48 kHz | shipped code, grep `validLoop` | derived |
| Playhead and fractional index | double position; tap floor(pos), fraction cast to float after subtraction (multi-sample); position narrowed to float, tap (int) pos, fraction in float (single-sample) | every read | shipped code, grep `(float) (pos - (double) i)` | derived |
| Float read position resolution | 1/8 sample from 2^20 samples (21.8 s); no fraction from 2^23 = 8,388,608 samples (174.8 s) | spacing 2^(floor(log2 n) - 23) samples at position n; 48 kHz; float read position | shipped code, grep `float pos) noexcept` | derived |
| Grain increment rounding | one semitone up reads +5.0 cents between 2^16 and 2^20 samples, unison past 2^20 | float grain position and rate; 48 kHz | shipped code, grep `g.readPos += g.rate;` | derived |
| Memory per sample | 8 bytes per frame (2 ch float); 3.84 MB for 10 s; per-file ceiling 2^28 samples; single-sample cap 30 s | 48 kHz | shipped code, grep `kMaxSamplesPerFile` | derived |
| Loop seam | continuity 0.953 forward, 0.944 ping-pong; max sample delta 0.004 | 44.1 kHz, block 512, loop 20-45 %, fades 0 / 10 / 100 ms | VERIFICATION gate | measured as built |
| Step length and window | 16th = 0.25 quarter note = 5512.5 samples; window [start - h, end - h) less 1e-9 | 120 BPM, 44.1 kHz | shipped code, grep `const double halfSamplePpq = 0.5 / samplesPerPpq;` | derived |
| Grid accuracy | 0 samples error over 47 hits | 44.1 kHz, block 512, 120 BPM | VERIFICATION gate | measured as built |
| Humanisation | late-only 0 to +30 ms (1323 samples), velocity ±24, both × (1 - quantize); measured spread 137-1267 samples, velocity 79-122 | 44.1 kHz, humanize 100 %, quantize 0, 16 kicks | shipped code, grep `kHumanizeMaxSec`; VERIFICATION gate | measured as built |
| Hat choke | 3 ms time constant; open tail RMS 0.1275 to 0.0092 | 44.1 kHz, closed hat at 150 ms, window 300-600 ms | shipped code, grep `chokeCoef = coefForSeconds (0.003, fs);`; VERIFICATION gate | measured as built |
| Discontinuity threshold | 0.125 quarter note (62.5 ms) | 120 BPM | shipped code, grep `> 0.125` | derived |

## How it was verified

Gates are described, not re-run here. Every gate below is a manual target outside CI; results come from verification records and change-log notes.

- **Loop crossfade (multi-sample).** A 220-sample buffer looping 100-160 with a +1 tail plateau and a -1 head plateau, plus infinite and NaN positions and a zero host rate. Threshold: the read before the wrap is -1 within 0.02 and the step across the wrap is under 0.02; rates and positions stay finite. Result 21 of 21. No negative control ships; the old capped weight table gave about -0.786. The head plateau is flat over the 8 samples the incoming leg offsets by, so this gate cannot see the 8-sample repeat at the wrap (memory: `pattern_gate_stimulus_below_threshold_is_vacuous`).
- **Layer edges and gathering.** Band edges for 1, 2, 4 and 8 layers, velocities 0 and 128, sparse and single-layer maps: the exact band at each edge, nearest-layer fallback and gather order. Pass. The band formula in the test is a copy of the voice's, not a call to it.
- **Round-robin merge.** Cells with null audio, 60 + 10 variants into a 64 cap: insert, append order, the cap and the skipped names. Pass, no negative control.
- **Keyswitch default.** The shipped defaults, notes -1..9 over range 0..7, technique counts 4 and 1: keyswitches off, notes 8 and 9 forwarded, 8 distinct techniques. 27 assertions pass. Trigger precedence (keyswitch, then controller, then program change, then history) passes 51 of 51.
- **Loading.** Length ceiling, resample length, split take tokens and ambiguity groups: 46 of 46.
- **Single-sample render harness** (44.1 kHz, block 512). Tuning at notes 36, 48 and 60: 131.2 Hz against 131 Hz ± 8 %, ratios 2.000 and 0.501. Stretch against Repitch duration at notes 36 and 48: 0.93 against 1.89, Repitch itself as the contrast. Loop seam over 20-45 % at fades 0, 10 and 100 ms and ping-pong at 10 ms: continuity above 0.85 and delta under 0.5, recorded 0.953 / 0.944 and 0.004; the loop starts at 20 %, so the default start-at-0 dip is outside it. Region-end declick: final 6 ms delta 0.0008 against a limit of half the preceding peak. Note-off tail at sustain 0: tail RMS 0.0116 against 0.0000 on the earlier voice code, which is the negative control and fails. Up-transposition to rate 8 checks only that output is finite and bounded.
- **Beatmaker render harness** (44.1 kHz, block 512 unless stated, synthetic play head). Grid accuracy: kick, snare and 16 hats over two bars, every offset equal to round(k × samples per 16th), 47 hits, error 0. Block boundary at block 423, straight and humanised: each (voice, step, bar) fires once at the right sample, 70 unique. Humanize spread: offsets in [0, 1323], recorded 137-1267, velocities 79-122. Full quantize removes humanisation: every offset 0 and every velocity 100. Hat choke: choked tail 0.0092 against the open-only render's 0.1275. Switch on a downbeat at 97.3 BPM, block sizes 32-4096 and all 64 offsets at block 64: the new pattern from the switch sample and no old hits; removing the half-sample window fails these. Six transport and preview cases: no hits except real-time preview. The inert swing parameter at maximum: every offset 0.
- **No gate** measures aliasing on transposition (the planned sweep is a stub that returns 0), a steal or retrigger click, the 8-sample loop-wrap repeat, the default single-sample loop at start 0, float-position precision on long samples, small host relocations, or mute and solo.

## Alternatives not built

- **Disk streaming.** A buffering reader wraps a file reader and pre-reads fixed blocks on a background time-slice thread, so only a window ahead of each playhead sits in memory; a read that the thread has not reached waits up to a timeout and otherwise returns silence (JUCE source `modules/juce_audio_formats/format/juce_BufferingAudioFormatReader.h`). It trades RAM for disk load and a latency budget: each voice needs a pre-loaded head of every sample to cover the first read, the background thread must keep ahead of every active voice at its play rate, and a slow disk turns into dropouts rather than load-time waits. Not built: every shipped sample instrument decodes the whole file into RAM; the multi-sample loader bounds that with a per-file ceiling of 2^28 samples per channel, and the single-sample loader with a 30 s cap after decoding.
- **Memory-mapped reading.** A memory-mapped reader maps a section of an uncompressed file and reads it in place, with very fast random access but only for formats that support mapping; pages that are not yet resident fault on first touch unless they are touched ahead of time (JUCE source `modules/juce_audio_formats/format/juce_MemoryMappedAudioFormatReader.h`). It trades a page fault on the audio thread and an uncompressed, rate-matched file on disk for zero decode time. Not built: the loaders resample once at load to the engine rate and accept compressed formats.

## Pitfalls

- **Layer edge off by one.** Bucketing on v instead of v - 1 moves every edge up by one; a crossfade centre computed on a different scale from the band puts the equal-power point half a step off the edge. Pin each edge with a test that calls the voice, not a copy of its formula.
- **Round-robin state in the wrong place.** A counter keyed by the played note instead of the sample cell repeats variants across neighbouring notes; one that survives a reload indexes past a shorter variant list; one advanced for a variant that is then skipped breaks the cycle. Key by cell, reset on every reload or replace of that cell, and restore the counter on a skip.
- **A loop crossfade longer than the loop.** Clamp the fade to half the loop; a fixed fade on a short manual loop starts before the loop start and reads the wrong material.
- **An offset incoming leg.** Reading the incoming leg at pos - length + fade, while the wrap resumes at the loop start, repeats the fade's worth of samples at every wrap. Read at pos - length.
- **An incoming leg before the buffer.** With the loop at the start of the sample, pos - length is negative; clamped taps repeat the first sample and the seam dips. Clamp the fade to the loop start too, or start the fade later.
- **Float playhead drift.** A float position loses fraction resolution with length (1/8 sample at 21.8 s, none at 174.8 s, 48 kHz), and a float increment rounds the pitch of a granular read by cents. Keep position and increment in double through the fractional-index computation.
- **A release applied twice.** Pushing envelope parameters per block during release recomputes the release rate; at sustain 0 the tail ends in one block (memory: `pattern_adsr_setparameters_per_block_kills_release`). Push on change, never while releasing.
- **Keyswitch notes leaking or swallowing.** A keyswitch range on by default absorbs every played note inside it; ship keyswitches off, size the range to exactly one note per technique, and absorb note-offs as well as note-ons in the range.
- **A controller applied twice.** Driving both the layer morph and a post-mix gain from controller 11 attenuates quiet dynamics twice; read the controller from an audio-thread value, not a parameter written on the message thread, or offline export outruns it.
- **A buffer freed on the audio thread.** A voice holding the last reference to a replaced sample map or buffer frees it in the render; retire it to a non-audio thread.
- **An untrusted header length.** Check the length as a 64-bit value against a ceiling before the int cast and the allocation, and before decoding.
- **A stolen or retriggered voice that cuts.** A hard stop or an envelope reset to 1 is a step in the output; no shipped gate reaches the voice cap.
- **A step on the block edge.** An unshifted window fires a step that rounds onto a block's first sample one sample early, in the previous block; subtracting the block start before rounding loses the .5 and rounds the other way from the displayed position.
- **A fixed bar scan.** Scanning only the neighbouring bars drops steps when a block spans more than one pattern period; derive the scan range from the window.
- **Unwrapped float phase.** Wrapping only the lookup input lets the accumulator grow until it detunes after long playback; wrap the accumulator.
- **A mono bus.** On a mono output the right pointer can alias the left; add once or the voice doubles (memory: `pattern_stereo_in_mono_out_buffer_width_lies`).

## As Built

Verified 2026-11-21 at `a938612e01d3`.

O-MicrotonalSampler is 1.28.2 in `plugins/O-MicrotonalSampler/CMakeLists.txt`; the newest release tag is `O-MicrotonalSampler-v1.27.0`, so 1.28.2 is installed, not published. O-simpleSampler is 1.6.3 in `plugins/O-simpleSampler/CMakeLists.txt`; the newest release tag is `O-simpleSampler-v1.6.1`, so 1.6.3 is installed, not published. O-simpleBeatmaker is 1.6.0 in `plugins/O-simpleBeatmaker/CMakeLists.txt`; the newest release tag is `O-simpleBeatmaker-v1.6.0`, so 1.6.0 is published.

History, from the CHANGELOGs: O-MicrotonalSampler made the whole-file loop the default in 1.4.0, added controller 11 as a post-mix gain in 1.7.0, round-robin variants in 1.8.0, the layer-as-take merge in 1.9.0, the technique axis of the counters in 1.14.0 and controller and program-change triggers in 1.15.0; 1.20.1 tried a loudness floor scaled by layer count and 1.20.2 reverted it; 1.21.0 added the controller crossfade engine as the default mode, 1.22.0 the dynamic range, 1.23.0 the trims, 1.23.2 the map reaper, the continuous loop fade and the finite guards, 1.23.3 opt-in keyswitches with the range 0..7, and 1.23.8 the audio-thread controller value. O-simpleSampler shipped the engine in 1.0.0, became piano-only in 1.1.0 and gated envelope pushes in 1.3.1. O-simpleBeatmaker shipped the engine in 1.0.0, wrapped oscillator phase and filtered the host merge to note-ons in 1.0.1, derived the bar scan from the window in 1.0.2, silenced the stopped transport, added preview and slot switching at the note's sample and shifted the window half a sample in 1.5.0, and removed swing in 1.6.0.

| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |
|---|---|---|---|---|---|
| O-MicrotonalSampler (loading, mapping, velocity layers, round-robin) | shipped | 1.28.2 (installed, not published; newest tag O-MicrotonalSampler-v1.27.0) | the reference multi-sample design: whole-file RAM decode, 2^28 ceiling, map snapshot with a message-thread reaper; up to 4 layers, 8 techniques, 64 variants per cell, three round-robin modes (default Random No-Repeat); no disk streaming | `plugins/O-MicrotonalSampler/Source/MicrotonalSamplerVoice.cpp` (grep `(vel - 1) / layerWidth`) | the edge test mirrors the formula instead of calling the voice; the staccato file token has no slot and the sv token lands on the slot named stacc; voice cap: below 15 the cap does not hold while no voice is releasing; at 15 the lowest held note is unprotected (derived, code-read and policy simulation, not measured; see voice-allocation-rt-safe-stealing) |
| O-MicrotonalSampler (controller crossfade, keyswitches) | shipped | 1.28.2 (installed, not published; newest tag O-MicrotonalSampler-v1.27.0) | controller crossfade is the default dynamics mode since 1.21.0, dynamic range since 1.22.0, audio-thread controller value since 1.23.8; keyswitches opt-in with range 0..7 since 1.23.3 | `plugins/O-MicrotonalSampler/Source/TechniqueDefaults.h` (grep `static constexpr bool kDefaultKsEnabled  = false;`) | the controller-crossfade memory note predates the audio-thread controller value (the voice no longer reads the parameter first); the plugin's own dynamics-mapping doc predates the crossfade default |
| O-MicrotonalSampler (loops, interpolation, playhead) | shipped differently | 1.28.2 (installed, not published; newest tag O-MicrotonalSampler-v1.27.0) | whole-file default loop [0, N - 2]; fixed 8-sample fade not clamped to the loop; incoming leg at pos - length + 8, so 8 samples repeat at each wrap (derived, not measured); 4-tap cubic Hermite with no anti-alias filter; double playhead | `plugins/O-MicrotonalSampler/Source/VoiceDsp.h` (grep `pos - (double) lpLen + 8.0`) | open defect for `/improve`: the wrap repeat and short manual loops; no aliasing gate (the check is a stub) |
| O-simpleSampler (loading, loops, interpolation) | shipped differently | 1.6.3 (installed, not published; newest tag O-simpleSampler-v1.6.1) | one sample for every note, no layers or round-robin; channel 0 only; 30 s cap after a full decode whose length is cast to int with no ceiling; 0-500 ms fade clamped to half the loop, offset-0 incoming leg, ping-pong; 3rd-order Lagrange read with the double position narrowed to float; first-order anti-alias one-pole above rate 1 | `plugins/O-simpleSampler/Source/SampleVoice.h` (grep `static float readSourceLagrange (const float* src, int len, float pos) noexcept`) | open for `/improve` (derived): float read resolution on long sources; the default start-at-0 loop reads before the buffer; unbounded decode; a dropped file is lost on the next prepare |
| O-simpleSampler (envelope, stretch mode) | shipped | 1.6.3 (installed, not published; newest tag O-simpleSampler-v1.6.1) | envelope pushed only on change and never during release since 1.3.1; region-end raised-cosine taper; stretch grains 60 ms Hann at half-grain hop with float position and rate | `plugins/O-simpleSampler/Source/SampleVoice.h` (grep `g.readPos += g.rate;`) | open for `/improve` (derived, not measured): the float grain increment rounds a semitone to +5 cents from 1.4 s and to unison from 21.8 s at 48 kHz |
| O-simpleBeatmaker (trigger router, step clock, timing feel) | shipped | 1.6.0 (published, tag O-simpleBeatmaker-v1.6.0) | one merged MIDI stream for sequencer and host note-ons, no pad path; period-aligned 16th grid with the half-sample window since 1.5.0; late-only humanisation with fixed per-voice seeds; swing removed in 1.6.0 and kept as a hidden inert parameter | `plugins/O-simpleBeatmaker/Source/SequencerClock.h` (grep `const double lo = ppqStart - halfSamplePpq;`) | small host relocations under 0.125 quarter note can re-fire or skip a step; a full late-hit queue drops hits silently; 8- and 32-step wraps and mute or solo are not gated |
| O-simpleBeatmaker (synthesised voices, retrigger, choke) | shipped | 1.6.0 (published, tag O-simpleBeatmaker-v1.6.0) | six synthesised voices from five structs, no samples, no pool; one-pole decays; velocity scales gain only; closed hat chokes the open hat with a 3 ms time constant | `plugins/O-simpleBeatmaker/Source/DrumVoiceEngine.h` (grep `hat.applyChoke(); hat.triggerClosed (velocity);`) | the open hat's tune and tone controls are read by nothing; a retrigger resets the envelope to 1 with no fade and no gate measures the click |
