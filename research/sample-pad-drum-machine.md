---
title: "Sample-pad drum machine as built: pad routing and choke, faded retrigger, band-limited sample read, pad-bus filter and embedded samples"
created: 2026-11-22
summary: "Keep the sample immutable and the pad strip live: a voice latches what it plays at the trigger, every cut (retrigger, choke, all-sound-off) is a fixed 3 ms linear fade, and a sample is freed only when no voice holds it and no audio block can still see its pointer; as built a choked pad is exactly zero 144 samples after the event at 48 kHz."
domain: dsp
type: algorithm
keywords: [drum-machine, sample-pad, one-shot, choke-group, retrigger-fade, voice-pool, mipmap, polyphase, windowed-sinc, ad-envelope, state-variable-filter, sample-loading, rt-publish, reaper, embedded-samples, state-persistence]
stages: [2]
agents: [dsp, research]
status: current
plugins: [O-simpleDrumMachine]
---

# Sample-pad drum machine as built: pad routing and choke, faded retrigger, band-limited sample read, pad-bus filter and embedded samples

A sample-pad drum machine maps each incoming note to a pad, plays that pad's recorded one-shot at a chosen pitch through a short envelope, and sums the pads through per-pad filter, level and pan into one stereo output; this doc records how the suite's pad instrument does that without clicks, aliasing or audio-thread allocation.

- Split a pad into an immutable sample object and a live pad strip; voices latch everything about what they play at the trigger.
- Never cut a voice: retrigger, choke and all-sound-off all start one fixed linear fade, and a voice starts fading at most once.
- Read a transposed sample from a pre-filtered octave level through a unity-DC polyphase sinc, and read it bit-exact at a ratio of exactly 1.
- Put the filter on the pad bus, not on the voice, and switch its type as a crossfade between taps of one filter state.
- Publish a sample by one atomic pointer and free it only when its voice count is zero and the audio thread is past every block that could have read the old pointer.

## Sources

| Path | Role |
|---|---|
| `plugins/O-simpleDrumMachine/Source/dsp/DrumEngine.h` | shipped code |
| `plugins/O-simpleDrumMachine/Source/dsp/DrumEngine.cpp` | shipped code |
| `plugins/O-simpleDrumMachine/Source/dsp/SincTables.h` | shipped code |
| `plugins/O-simpleDrumMachine/Source/dsp/SincTables.cpp` | shipped code |
| `plugins/O-simpleDrumMachine/Source/dsp/SampleData.h` | shipped code |
| `plugins/O-simpleDrumMachine/Source/dsp/SampleData.cpp` | shipped code |
| `plugins/O-simpleDrumMachine/Source/dsp/SamplePool.h` | shipped code |
| `plugins/O-simpleDrumMachine/Source/dsp/SamplePool.cpp` | shipped code |
| `plugins/O-simpleDrumMachine/Source/StateCodec.h` | shipped code |
| `plugins/O-simpleDrumMachine/Source/StateCodec.cpp` | shipped code |
| `plugins/O-simpleDrumMachine/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-simpleDrumMachine/CMakeLists.txt` | cmake |
| `plugins/O-simpleDrumMachine/CHANGELOG.md` | CHANGELOG |
| `plugins/O-simpleDrumMachine/.planning/research/ARCHITECTURE.md` | plugin research |
| `research/band-limited-grain-reader-mipmap-polyphase.md` | theory (corpus) |
| `research/sampler-beatmaker-design.md` | sibling (corpus) |

All repo paths read at `762c74d40376`.

## Problem

A drum pad is hit far more often than a keyboard voice is played, usually faster than its sample decays, and often grouped with pads that must silence each other (an open hat cut by a closed one). A hard cut at a non-zero sample clicks; a voice stolen by a stock allocator allocates on the audio thread; a sample transposed up by a plain short interpolator folds its top octave back as audible grit; a filter switched between types by changing coefficient family steps its state; a sample replaced while a voice still reads it is a use-after-free. The instrument must also play its samples on a machine where the original files do not exist. This doc fixes each of those rules as built.

## Algorithm

Notation: fs the host sample rate; r the pitch ratio 2^(t / 12) for a tune t in semitones; L a mip level; r_L the residual ratio on level L.

### Band-limited sample read

Each sample is stored as three octave levels; level L + 1 is level L low-passed and decimated by 2 with its group delay compensated, so a position on level L is the level-0 position divided by 2^L. A transposed voice latches L = clamp(floor(log2 r), 0, 2) and a kernel set from r_L, then reads through a 16-tap polyphase Kaiser windowed sinc whose every phase row sums to exactly 1. The theory of the octave level plus residual-rate sinc set is in [band-limited-grain-reader-mipmap-polyphase](band-limited-grain-reader-mipmap-polyphase.md); this section will record only the pad reader's own contract.

## As Built

Verified 2026-11-22 at `762c74d40376`.

O-simpleDrumMachine is 1.0.0 in `plugins/O-simpleDrumMachine/CMakeLists.txt` and its CHANGELOG head agrees; it has no release tag, so 1.0.0 is installed, not published.

| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |
|---|---|---|---|---|---|
| O-simpleDrumMachine (sample read, voices, strip, loader, state) | shipped | 1.0.0 (installed, not published; no release tag) | to be completed in the full body | `plugins/O-simpleDrumMachine/Source/dsp/DrumEngine.cpp` (grep `if (q != pad && latched[(size_t) q].choke == pp.choke)`) | to be completed in the full body |
