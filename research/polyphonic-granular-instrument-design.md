---
title: "Polyphonic granular design: a live-input engine and a sample-based instrument, as built"
created: 2026-11-19
last_verified: 2026-11-19
juce_version: "8.0.15"
summary: "Run the granular engine on an absolute 32-sample grid that writes the source before any grain reads it, latch every grain at spawn and key every draw on a counter, never a voice slot or host block; as built the live-input engine costs 17.03 % of one core and the 16-voice sample-based instrument 30.74 %, both bit-identical across host block sizes."
domain: dsp
type: research-synthesis
keywords: [granular, polyphonic-granular, live-input-granular, sample-based-granular, grain-scheduling, voice-allocation, voice-stealing, band-limited-read, mip-ring, integer-thinning, output-law, partial-coherence, freeze, feedback-loop, tape-feedback, level-hold, per-grain-fx, block-size-invariance]
stages: [2]
agents: [dsp, research]
status: current
plugins: [O-Granulator, O-GranulatorInstrument]
promoted_from: plugins/O-Granulator/.planning/research/ARCHITECTURE.md@0c90353905f2
---

# Polyphonic granular design: a live-input engine and a sample-based instrument, as built

A granular engine either reads a ring it keeps recording or a sample tape it was handed; this doc gives one shipped design of each, what they share and where they part.

- Run the engine on an absolute 32-sample grid and write the source (capture ring or tape cell) before any grain reads it; return feedback exactly one cell late.
- Latch every grain parameter, FX state and read level at spawn; key every random draw on a counter (seed, stream or note serial, onset index, slot), never on a voice slot or the host block.
- Hold read positions in double and read through a band-limited octave-level source, one level per grain.
- Normalise level with the partial-coherence power law over the windows actually summed; give a feedback loop its own peak-bounded tap gain 1/(S1 + 1).
- When a loop rewrites a sample tape in place, hold the lane's level with a feed-forward makeup against the pristine copy; a convex write alone erases the lane lap by lap.

## Sources

| Path | Role |
|---|---|
| `plugins/O-Granulator/.planning/research/ARCHITECTURE.md` | research (primary) |
| `plugins/O-Granulator/.planning/stages/2-dsp/RESEARCH-2.1.md` | research |
| `plugins/O-Granulator/.planning/stages/2-dsp/RESEARCH-2.2.md` | research |
| `plugins/O-Granulator/.planning/stages/2-dsp/RESEARCH-2.4.md` | research |
| `plugins/O-Granulator/.planning/stages/2-dsp/SUMMARY-2.1.md` | summary |
| `plugins/O-Granulator/.planning/stages/2-dsp/SUMMARY-2.2.md` | summary |
| `plugins/O-Granulator/.planning/stages/2-dsp/SUMMARY-2.3.md` | summary |
| `plugins/O-Granulator/.planning/stages/2-dsp/SUMMARY-2.4.md` | summary |
| `plugins/O-Granulator/.planning/stages/2-dsp/SUMMARY-2.5a.md` | summary |
| `plugins/O-Granulator/.planning/stages/2-dsp/SUMMARY-2.5b.md` | summary |
| `plugins/O-Granulator/.planning/stages/2-dsp/SUMMARY-2.6.md` | summary |
| `plugins/O-Granulator/.planning/stages/4-polish/RESEARCH-4.md` | research |
| `plugins/O-Granulator/.planning/stages/4-polish/SUMMARY-4.md` | summary |
| `plugins/O-Granulator/Source/dsp/EngineConstants.h` | shipped code |
| `plugins/O-Granulator/Source/dsp/Engine.h` | shipped code |
| `plugins/O-Granulator/Source/dsp/ControlGrid.h` | shipped code |
| `plugins/O-Granulator/Source/dsp/CaptureWriter.h` | shipped code |
| `plugins/O-Granulator/Source/dsp/Spawner.h` | shipped code |
| `plugins/O-Granulator/Source/dsp/StreamScheduler.h` | shipped code |
| `plugins/O-Granulator/Source/dsp/TempoTracker.h` | shipped code |
| `plugins/O-Granulator/Source/dsp/WindowMorphBank.h` | shipped code |
| `plugins/O-Granulator/Source/dsp/OutputLaw.h` | shipped code |
| `plugins/O-Granulator/Source/dsp/GrainFx.h` | shipped code |
| `plugins/O-Granulator/Source/dsp/FeedbackChain.h` | shipped code |
| `plugins/O-Granulator/Source/dsp/ModMatrix.h` | shipped code |
| `plugins/O-Granulator/Source/dsp/ModSources.h` | shipped code |
| `plugins/O-Granulator/Source/dsp/Analysis.h` | shipped code |
| `plugins/O-Granulator/Source/PluginProcessor.h` | shipped code |
| `plugins/O-Granulator/CHANGELOG.md` | changelog |
| `plugins/O-Granulator/CMakeLists.txt` | cmake |
| `plugins/O-GranulatorInstrument/.planning/research/ARCHITECTURE.md` | architecture |
| `plugins/O-GranulatorInstrument/.planning/stages/2-dsp/RESEARCH-2.1.md` | research |
| `plugins/O-GranulatorInstrument/.planning/stages/2-dsp/RESEARCH-2.5b.md` | research |
| `plugins/O-GranulatorInstrument/.planning/stages/2-dsp/SUMMARY-2.1.md` | summary |
| `plugins/O-GranulatorInstrument/.planning/stages/2-dsp/SUMMARY-2.2.md` | summary |
| `plugins/O-GranulatorInstrument/.planning/stages/2-dsp/SUMMARY-2.3.md` | summary |
| `plugins/O-GranulatorInstrument/.planning/stages/2-dsp/SUMMARY-2.4.md` | summary |
| `plugins/O-GranulatorInstrument/.planning/stages/2-dsp/SUMMARY-2.5a.md` | summary |
| `plugins/O-GranulatorInstrument/.planning/stages/2-dsp/SUMMARY-2.6.md` | summary |
| `plugins/O-GranulatorInstrument/.planning/stages/4-polish/RESEARCH-R1.md` | research |
| `plugins/O-GranulatorInstrument/.planning/stages/4-polish/RESEARCH-R2.md` | research |
| `plugins/O-GranulatorInstrument/.planning/stages/4-polish/SUMMARY-R1.md` | summary |
| `plugins/O-GranulatorInstrument/.planning/stages/4-polish/SUMMARY-R2.md` | summary |
| `plugins/O-GranulatorInstrument/Source/dsp/GiConstants.h` | shipped code |
| `plugins/O-GranulatorInstrument/Source/dsp/KaiserResampler.h` | shipped code |
| `plugins/O-GranulatorInstrument/Source/dsp/MipTape.h` | shipped code |
| `plugins/O-GranulatorInstrument/Source/dsp/SlotTape.h` | shipped code |
| `plugins/O-GranulatorInstrument/Source/dsp/Engine.h` | shipped code |
| `plugins/O-GranulatorInstrument/Source/dsp/Engine.cpp` | shipped code |
| `plugins/O-GranulatorInstrument/Source/dsp/VoiceAllocator.h` | shipped code |
| `plugins/O-GranulatorInstrument/Source/dsp/AmpEnv.h` | shipped code |
| `plugins/O-GranulatorInstrument/Source/dsp/MidiCursor.h` | shipped code |
| `plugins/O-GranulatorInstrument/Source/dsp/VoiceQuotas.h` | shipped code |
| `plugins/O-GranulatorInstrument/Source/dsp/GiSpawner.h` | shipped code |
| `plugins/O-GranulatorInstrument/Source/dsp/VoiceGrain.h` | shipped code |
| `plugins/O-GranulatorInstrument/Source/dsp/ScanPlayhead.h` | shipped code |
| `plugins/O-GranulatorInstrument/Source/dsp/GiHeadClamp.h` | shipped code |
| `plugins/O-GranulatorInstrument/Source/dsp/GiRecordHead.h` | shipped code |
| `plugins/O-GranulatorInstrument/Source/dsp/GiRecorder.h` | shipped code |
| `plugins/O-GranulatorInstrument/Source/dsp/GiModMatrix.h` | shipped code |
| `plugins/O-GranulatorInstrument/Source/dsp/forked/FORK-MANIFEST.md` | shipped code |
| `plugins/O-GranulatorInstrument/Source/GiParamIds.h` | shipped code |
| `plugins/O-GranulatorInstrument/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-GranulatorInstrument/Source/PluginProcessor.h` | shipped code |
| `plugins/O-GranulatorInstrument/CHANGELOG.md` | changelog |
| `plugins/O-GranulatorInstrument/CMakeLists.txt` | cmake |

All paths read at `0c90353905f2`.

## What both designs take from grain-engine

Both designs link the shared grain-engine module unmodified and take the same parts from it. The [grain-engine as-built doc](grain-engine-module-as-built.md) explains each class, and the [band-limited reader](band-limited-grain-reader-mipmap-polyphase.md) doc explains the mip ring, the level latch and the sinc bank; neither is re-explained here.

| Module part | The live-input engine | The sample-based instrument |
|---|---|---|
| `MipRing`, `SincBank`, `latchLevel` | the ring itself: one live stereo ring with two octave levels | the ring's static contracts only (level map, margins, sinc sets) over a local positional tape; the ring is never allocated |
| `GrainPool` | 128 live grains plus 16 fade slots | 256 live grains plus 32 fade spares; the grain is wrapped with voice, note serial and tape |
| `GrainScheduler` | Free timing only, one per stream | one Free clock per (voice, stream), up to 80 |
| `CounterRng` | every draw: spawner, scheduler, scale pick, LFO | the same, plus Note Random |
| `WindowLut` | exponential shape and tilt warp under a local morph bank | the same, under the forked morph bank |
| Bessel I0 helper | not used | the Kaiser window of the offline loader |

What each keeps outside the module:

- **The live-input engine keeps local** the tempo grid clock (the module's reschedule does nothing before the first onset, so a Tempo enable would fire off the grid), the window morph bank (it needs cumulative moments per step), the grain-limit kill and stream quotas (the module pool steals only when every slot is busy), and the feedback chain, output law and per-grain FX, which have no module equivalent.
- **The sample-based instrument forks** 13 leaf files of the live-input engine (FX, morph bank, output law, feedback chain, tempo tracker, scale quantiser, modulation sources, control grid, grain record, telemetry) pinned with a per-file hash and zero drift, because the live-input engine cannot be shared: it owns one live ring and global streams. Convergence into the module is planned and has not happened at the pin.
- **The sample-based instrument keeps local** the positional tape (with a private copy of the ring's half-band filter, which the module does not expose), an N-pair water-fill with integer thinning, and the matrix, tempo clock, record head, head clamp and recorder, which need a voice dimension.
- Both later changes to the loops (the normalised loop AGC and the level-hold makeup) live outside the module. Both designs use the suite reverb unit and the pitch-collection tables unmodified.

## The live-input engine

### Capture and the pass grid

One stereo ring records continuously, with two half-band octave levels. The final grain pitch is clamped to ±24 st, so the read rate stays at or under 4 and the latched level at or under 2. The ring holds 41 s: 30 s of maximum span, 10 s of maximum grain reach and a 1 s guard, pinned by a static assertion.

The engine runs on an absolute 32-sample grid. The feedback return is delayed exactly 32 samples, so each piece writes the ring before any grain reads it. Read positions are absolute level-0 sample indices in double, and the read fraction is quantised to 2^-28, so the delay round trip is identical at every host block size. A host sample above +80 dBFS or non-finite is zeroed at the ring write and at the analysis tap; non-finite wet is zeroed before the reverb. Gains within 1e-3 dB of 0 dB snap to exactly 0 dB, and mix 0 bypasses the wet sum, so mix 0 is a bitwise dry null.

### Freeze

Freeze is a head-stop: nothing is pushed while frozen, so the held contents stay bit-identical; the feedback chain keeps running and its return is discarded. Grains are anchored in the ring domain (the stopped head), not in absolute time. While frozen, position is measured from the reach floor margin + rate·length + 1, with a minimum spray of ±half a grain of source, which breaks the head-stop buzz.

The stop is deferred: the rising edge latches the stop point about 5 ms of whole cells ahead (9 cells at 48 kHz), so grains that would cross the head fade out first; a reflect at the head is only a safety net. Inside the deferral the reach floor uses max(rate, 1), so slow grains cannot start ahead of the still-moving head. Release runs a 10 ms crossfade from a held continuation to live input; the continuation blends a point reflection into a mirror over 2 ms, so the splice is continuous in value and slope.

### Scheduling, quotas and pitch

Four streams share the grid. Free timing keeps the module scheduler; jitter is a telescoping displacement around the grid, and onset indices run on a per-stream epoch that survives a re-enable. Tempo timing uses the local grid clock on a held ppq anchor, re-anchored only on a transport discontinuity or a tempo change. An onset event re-phases a Free stream at the event sample; a Tempo stream gets one extra grain in a separate top-bit index space, so its grid is untouched.

One pool of 128 live grains and 16 fade slots serves all four streams. Per-stream quotas are water-filled from parameter demand (density × size), and a stream is over quota only when its live count exceeds ceil(quota). The grain limit is enforced in the engine by a 5 ms kill of the furthest-along grain; a limit lowered live converges by one extra kill per spawn.

With a scale on, the pitch offset is a uniform pick among the active degrees inside ±pitch randomisation; the base pitch is never snapped. Absolute pitch follow looks up the f0 of the content a grain will read (its midpoint) through a two-pass plan; the f0 history ring stores per-hop confidence with no hold.

### Windows, per-grain FX and the output law

The window morphs Hann → Tukey → trapezoid → exponential as 65 tables of 2048 points, each with cumulative integrals of w and w² for the capped level law; skew is the module's tilt warp. Per-grain FX are latched at spawn and run read → SVF → drive → crush → ring → window, in a gather → FX → scatter kernel with every operation per sample, never per segment:

- Drive is peak-unity: r·tanh(d·x)/tanh(d·r), r = 0.25, d = 16·drive², inactive below d = 1e-4.
- Crush is a sample-rate hold plus a mid-tread quantiser, so silence stays exactly 0.
- The SVF band-pass is k·v1 (0 dB peak at every resonance); low- and high-pass carry a latched make-down 1/sqrt(P(k)).
- Ring modulation is a quadrature rotator renormalised every sample by one Newton step; every frequency is clamped to 0.45·fs.

Output power over the (capped) window sums is P = max(c·S2, (c·S1)²) + (1 − c)·S2 with gain 1/sqrt(max(1, P/μ₂,Hann)); c = 0 is the incoherent law. Coherence c falls with reverse probability, spray width (5 ms break-point) and base pitch or pitch randomisation (0.5 st break-points). Jitter does not decorrelate forward grains.

### Feedback loop and output

The loop taps the grains with g_fb = 1/(S1 + 1), a bound that holds for every unimodal window with peak 1, tilted or not. The chain is 0.95·feedback → Butterworth high-pass → low-pass → allpass diffuser mix (4.7 / 8.3 / 13.9 / 21.7 ms, g 0.7) → tanh(d·x)/d with d = 1 + 7·saturation → peak AGC to 0.7 → NaN scrub → the 32-sample return.

The AGC follows the normalised saturator output, peak = d·max(|xl|, |xr|) = |tanh(d·x)|, so its envelope is at most 1 and the 0.7 ceiling tracks the saturation setting; g = min(1, 0.7/env) with 1 ms attack and 400 ms release. At saturation 0 this is bitwise the earlier staging, which followed the raw saturator output (bounded by 1/d) and so could engage only below about 6 % saturation.

Wet safety is a knee: identity at or below −6 dBFS, soft above, never above +6 dBFS. The output reverb is the suite FDN reverb driven through engine-owned atomics (modulated mix, size, damp), outside the loop. Latency is 0 and the reported tail is infinite.

### Modulation and analysis

The 16-slot matrix evaluates only routed destinations and adds modulation after the base ramp; a route change hands its contribution to a per-destination residual that ramps to 0 in 20 ms. Free LFOs always accumulate phase (rate automation would jump a direct formula); Tempo LFOs read phase from ppq; random shapes hash the cycle index. The envelope follower zeroes an input sample that is non-finite or above +80 dBFS. The engine never writes a parameter.

Analysis taps the conditioned input, never the ring write, so it cannot hear its own grains. The onset detector high-passes at 150 Hz and fires when the fast envelope passes the threshold and twice the slow one, edge-triggered with a +3 dB re-arm and a 50 ms refractory. The pitch follower runs the McLeod pitch method on input decimated to about 12 kHz (1024-sample window, 2048-point FFT, 128-sample hop), commits each hop at the next grid tick, and guards octaves with a median of 3 plus an asymmetric harmonic-class lookahead of 3 hops.

## The sample-based polyphonic instrument

### Sample source and the tape

Four slots hold the source; stream N reads slot N. A slot holds at most 30 s and 2,880,000 session frames. The loader decodes off the audio thread, keeps a pristine copy at the file's native rate and resamples offline with a Kaiser-windowed sinc of 64 zero-crossings per side, its weights normalised so the DC gain is exact; equal rates copy bit-exact.

The working copy is a positional (non-circular) tape at session rate with four half-band octave levels, stored in the module ring's index convention and read through its level-position map at a double frame position, with a 1074-frame flush past the end. A new tape is published to an atomic pending slot and taken at a grid tick; only the audio thread retires a used tape (a 16-entry ring), so a host that idles the audio thread holds at most one pending tape per slot. A new file or recording kill-fades the old tape's grains over 5 ms while new spawns read the new tape; a same-geometry swap (Reset, sample-rate rebuild) is a 20 ms dual-read crossfade. On a sample-rate change the tape is rebuilt from the pristine off-thread; until it lands the read rate carries tapeRate/fs and the record head is parked.

Record-in starts by hand, on a threshold (with a 10 ms pre-roll) or on the next note, one arm per take; a take whose peak stays below −90 dBFS is discarded and one under 0.5 s is too short. The audio thread only stores a ready count; a 20 ms poll copies the take out, and a worker hashes it, writes the WAV, builds and publishes the tape, then encodes the embedded blob. The content hash is XXH64 over a channel and frame header plus the first min(F, 131072) frames of the pristine, quantised to 24 bits.

### Pitch and the read path

Grain pitch = key track × (note − root − fine + bend + glide + MPE + note expression) + stream pitch + modulation + random pick, clamped to ±48 st. Fine tuning describes the file, so it sits inside the key-track term with a minus sign. The rate 2^(st/12)·tapeRate/fs is computed in double, so the root note at full key tracking reads at rate 1 exactly. The read level is always latched against a 4-level ceiling (rate up to 16).

A scan playhead runs per stream (free-run) or per voice (retrigger from 0 at note-on, or ping-pong); the loop region is at least 10 ms. A grain starts at scan centre + spray·W·(u − ½), reflected into [lo, hi − reach] (reverse: [lo + reach, hi]), so it never crosses the loop seam. Where a record head is writing, the forbidden start set is widened by the level's settle margin behind the head and 40 frames (one cell plus 8) ahead; the clamp uses no random draws, and an infeasible case is counted as a forced crossing.

### Voices, allocation and stealing

Twenty voice slots hold up to 16 counted voices plus 4 steal spares, in a fixed array with a custom allocator (the stock synthesiser allocates on steal: [rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser)). The victim order is oldest first by note serial with the lowest and highest held notes protected: same pitch, then released, then no key down, then oldest unprotected, then top, then low. A stolen voice gets a 5 ms forced release from its current level while its grains keep rendering. The class-based steal paths this allocator ports are in [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md). Every scheduler and grain draw keys on the global note serial and onset index, never on the voice slot, so allocation order cannot change random content.

The amp envelope runs per-sample RC segments (attack toward an overshoot of 1.2) with a 2 ms de-click floor and times latched at stage entry; velocity gain is (1 − d) + d·v², and a voice ends below −96 dB. Mono retriggers a new serial from the current envelope level with a 5 ms gain glide; Legato keeps the serial and moves only the pitch; a 128-entry note stack gives last-note priority. Glide is a closed form in absolute time, g(t) = (from − to)·max(0, 1 − (t − t0)/N), and in Poly a new voice glides from the last key. Sustain holds the gate; pedal-up releases every gated voice whose key is up at that sample.

MIDI is iterated in place in host order with clamped offsets (no copy, no cap, no re-sort), so a zero-length note cannot stick. MPE uses the lower zone with a member bend range of 48. VST3 note expression rides a sample-stamped raw-event path correlated by note ID, semis = 240·(value − 0.5), written to every voice and stack entry with that ID; it also moves a running glide's target (see [host-dorico-note-expression](host-format-quirks.md#host-dorico-note-expression)).

### Grain scheduling and the polyphony budget

Each (voice, stream) pair has its own module scheduler, up to 80, and the first onset lands on the note-on sample. One pool of 256 live grains and 32 fade spares serves every pair. Quotas water-fill the live-input engine's demand law over N pairs (density × size per active pair) against a grain limit of 32, 64, 128 or 256.

Integer thinning keeps the live count under the cap without truncating a window. With m = floor(quota) and jitter J in [0, 1], the onset period is T = max(fs/density, (L_max + 1)/(m − J)) for m ≥ 2, where L_max is the longest grain in samples. The level law then counts what thinning produces, N_eff = mean length / T, with full windows. Under Tempo timing, thinning drops whole grid divisions (div·2^j, compared at 1e-6 relative), and a note-on fires one burst onset on a reserved counter before the shared grid takes over. Transitions steal by lexicographic priority (stolen voice, over its integer quota, spawning pair, then age); a pool steal that lands on an already-killing grain also kill-fades the top victim, so a lowered cap converges.

### Render, level and output

One kernel per grain gathers the band-limited reads, runs the latched FX (forked verbatim from the live-input engine) and scatters to the (voice, stream) bus. Coherence takes the relative read velocity 12·|log2(r / v_scan)| as its pitch input, so a static scan gives c = 0 and a scan that follows the grain gives the live-input value; the partial-coherence power law runs per (voice, stream). Per-voice headroom is measured, not assumed (+0.02 dB against the live-input engine at full mix); chords are not normalised, and the output knee bounds the peak.

Stream level and pan ramp after the voice sum. Each stream's audible term goes through its own reverb tank before the stream sum; then a non-finite wet guard, the knee once after the sum, and output gain. There is no dry path; latency and reported tail are both 0. Host bypass clears every channel and never calls the base bypass, which would pass the sidechain to the output ([host-bypass-sidechain-leak](host-format-quirks.md#host-bypass-sidechain-leak)).

Modulation has 17 sources plus None and a 16-slot matrix over 150 destinations, 36 per stream. The first 28 fields of a stream are voice-class (per-voice sources sum into per-voice offsets); the 8 feedback and reverb fields are stream-class. A per-voice source on a stream-class or global destination reads the newest counted voice (highest serial) through one 20 ms ramp, held when silent. Per-voice LFOs restart at their phase on note-on, and their random draws are salted with the voice serial.

### Tape feedback and the level hold

One record head per slot runs at exactly 1× in its loop region and writes the whole cell at the tick: λ = 0.95·feedback·run, the return clamped to ±0.7, and a convex write w = (1 − λ)·wc + λ·r clamped between its two inputs; a non-finite write keeps the old sample. Feedback taps the amp-weighted mean of the voice clouds per stream with g_fb = 1/(S1 + 1) per pair, through four forked chains, and stream s feeds only slot s with a 32-sample return. Each stream has its own feedback controls and switch; Off is a per-stream freeze (20 ms run ramp, then park) that a routed amount cannot lift. Mip children are re-derived over 2048 frames past every wrap and park, because a level-l child depends on 126·(2^l − 1) parent frames (1890 at l = 4), more than the read margin. Freeze stops the heads over 20 ms; Reset rebuilds from the pristine and swaps by dual read; feedback 0 writes nothing, so the copy stays bitwise pristine.

A convex write erases a lane lap by lap, so the head adds a feed-forward level-hold makeup to the return, once per cell, before the writer clamp:

```
Pseudocode (one cell, per slot)
target  = pristine mean square over the latched loop      // 256-frame energy table, O(1)
g       = solve quadratic: written power of (1-λ)·old + λ·g·ret = target
                                                           // old, ret, correlation: 1 s running means
g       = min(g, 100 · κ(λ))      κ(λ) = sqrt((2 − λ)/λ)   // +40 dB times the blend loss
g       = min(g, 0.7 / heldReturnPeak)                     // 50 ms release: peaks are never clipped
g       = min(g, +9 dB over the held cell mean square of the return)
g       = max(g, 1);  if g not finite: g = 1
ramp g linearly across the cell; fall within one cell, rise at most 375 dB/s
```

A cell with a non-finite return updates none of the running means and writes with the previous gain. No target sits below −120 dBFS, so silence is never lifted. A stop-writing latch parks the head when no gated voice drives the stream and the levelled return is more than 6 dB short for 50 ms; a releasing voice does not clear it, a pedal-held one does. Every exp and pow runs once in prepare. The tape bound is untouched: |w| ≤ max(|wc|, 0.7) for any finite gain.

Reverb can also sit inside the loop: a second tank per stream on the tap, before the chain, so the tail is written back. Switching between the two placements is that tank's gate, and the reverb unit's 50 ms ramp is the crossfade. The loop tank runs only while the stream is audible with feedback on and not settled at 0; a finite guard zeroes the tap before it (a NaN in a tank is permanent), a Reset of such a stream holds it off for 60 ms, and a dropped output tank's term stays in the sum for 60 ms so its tail fades.

### What it reuses and changes from the live-input design

It reuses the absolute 32-sample pass engine, adds a voice dimension and positional tapes, and stays bit-identical across host block sizes; with one voice at the root and no scan or feedback it nulls against the live-input engine. About 40 % of the live-input engine does not apply: the capture writer, analysis, write arbiter, freeze head-stop and pitch follow; the scale's absolute-follow mode and scale root are removed. The loop changes most: a convex write into a per-slot copy (Reset restores it) replaces the additive live-ring loop, and the mean tap costs about 3 dB per voice doubling on uncorrelated chords, accepted.

## Comparison

| Dimension | The live-input engine | The sample-based instrument |
|---|---|---|
| Input and buffering | one live stereo ring, 41 s, two octave levels, always recording | four positional tapes from files or takes, at most 30 s each, four octave levels, pristine copy kept |
| Voices and stealing | none: four global streams | 16 counted voices plus 4 spares; oldest-first victim with outer-note protection; 5 ms forced release |
| Grain scheduling | module scheduler per stream (Free) or local grid clock (Tempo); onset bursts | module scheduler per (voice, stream), first onset on the note-on sample; Tempo burst at note-on |
| Grain budget | 128 + 16 pool; ceil-quota water-fill over 4 streams; 5 ms kill of the furthest grain | 256 + 32 pool; water-fill over N pairs with integer thinning, so no grain is truncated |
| Read path and resampling | ring read at rate up to 4, level up to 2, double position, fraction quantised | offline Kaiser resample to session rate; tape read at rate up to 16, level up to 4; start reflected inside the loop |
| Windows and FX | morph bank with cumulative moments; FX latched at spawn | the same leaves, forked verbatim |
| Level law | partial-coherence power over capped sums; coherence from spray, reverse and pitch | same law per (voice, stream) over full windows; coherence from relative read velocity; chords not normalised |
| Modulation | 16-slot matrix, global sources, per-destination residual | 16-slot matrix, 150 destinations, per-voice and stream classes, newest-voice reading |
| Feedback or tape path | additive loop into the live ring; tap 1/(S1 + 1); AGC on the normalised saturator; decays to silence | convex rewrite of each slot's copy; mean tap 1/(S1 + 1) per pair; level-hold makeup against the pristine |
| Freeze | deferred head-stop with a slope-continuous release | heads stop over 20 ms; Reset swaps back to the pristine |
| CPU and polyphony budget | 17.03 % of one core worst case | 30.74 % worst case at 16 voices × 4 streams with loop reverbs |
| Determinism | bit-identical at every host block size | bit-identical at every host block size; draws keyed on note serial, not voice slot |
| Tail and latency | latency 0, tail reported infinite | latency 0, tail reported 0 |

## Key numbers

| Quantity | Value | Conditions | Source | Kind |
|---|---|---|---|---|
| Live-input worst-case CPU | 17.03 % of one core (median) | 48 kHz / 128, Release, every feature at maximum, final tree | SUMMARY-4 (C7) | measured as built |
| Live-input CPU at 192 kHz | 63.41 % of one core | same configuration, stage-2 build | SUMMARY-2.6 C7 long run | measured as built |
| Live ring memory | 27,553,920 B at 48 kHz; 110,209,920 B at 192 kHz | 41 s, 3 levels, stereo float | SUMMARY-2.6 HR3 | measured as built |
| Tail to exact silence | 295.77 s after input stops | feedback 100 %, span 30 s, spray 100 %, reverb size 100, saturation 20 %, FTZ on | SUMMARY-4 AG5a | measured as built |
| Live alias at +24 st | tones −118.5 dB, sweep −94.5 dB (level 0 only: −46.1 / −33.2 dB) | 44.1 kHz | SUMMARY-2.1 A1 / A1n | measured as built |
| Level flatness, density 1 → 200 g/s | worst +0.76 dB (limit ±1.5 dB) | size 1000 ms, noise and sine, c = 1 / 0 / 0.5 | SUMMARY-2.2 W2 | measured as built |
| Incoherent law at spray 0 | +19.57 / +19.75 dB hot; shipped law −0.14 / +0.05 dB | 200 g/s × 1 s | SUMMARY-2.2 W2n | measured as built |
| Stream starvation | fair −0.11 … +0.69 dB against the quota law; module steal-oldest −25.83 dB | demands 400 / 50 / 10 / 1, cap 64 | SUMMARY-2.2 F4 / F4n | measured as built |
| Tap-law worst peak gain | −0.17 dB; −0.62 dB per generation with the 0.95 | every unimodal window, peak 1 | RESEARCH-2.4 (R29) | derived |
| Feedback decay, slowest corner | −27.9 dB/s | 32 corners, FX gain ≤ 1, linear regime | SUMMARY-2.4 FB3a | measured as built |
| Loop AGC engagement | +1.86 dB loop excess at every saturation | static peak model of a self-sustaining loop | RESEARCH-4 (R135) | derived |
| Loop AGC on the runaway corner; on program | min gain 0.745; pumping 0.000 dB p-p | LP resonance 100, saturation 20 %, feedback 100 %, 20 s; kick/snare loop, feedback 50 % | SUMMARY-4 AG1 / AG4 | measured as built |
| Freeze engage / release click | 1.186× / 1.147× (no deferral 23.85×; earlier splice 112.7×, plain mirror 6.98×) | κ ratio against a same-motion reference, sine | SUMMARY-2.4 FZ2a / FZ2b | measured as built |
| Pitch follower accuracy | worst 0.36 cent (55–1000 Hz); 2.78 cent at 1500 Hz | 44.1 / 48 / 96 kHz | SUMMARY-2.5b MP1 | measured as built |
| Live block-size null | max abs difference 0 | 441 / 512 / 4096 / variable / 8192 against 32, Free and Tempo, full features | SUMMARY-2.6 N10F / N10T | measured as built |
| Instrument worst-case CPU | 29.23 %; 30.74 % with loop reverbs (8 tanks); budget 40 % | 48 kHz / 128, 16 voices × 4 streams, cap 256, all FX, feedback 100 % | SUMMARY-R2 gate table | measured as built |
| Instrument FX cost per grain | 0.0496 % of a core (live-input engine 0.064 %) | 48 kHz / 128, 4 streams, band-pass resonance 100 + drive + crush + ring | SUMMARY-2.3 CPU | measured as built |
| Kaiser loader | DC error 0; passband worst 0.0001 dB; stopband worst −113.3 dB | 44.1 ↔ 96 kHz, 64 zero-crossings | SUMMARY-2.1 K1 / K2 | measured as built |
| Instrument alias at +48 / +24 st | −110.8 dB / −105.2 dB | threshold −60 dB | SUMMARY-2.1 P3 | measured as built |
| Root pitch error | 0.0000 cent | 2 s grain, central 50 %, key track 100 % | SUMMARY-2.1 P2 | measured as built |
| Parity null against the live-input engine | −122.9 … −132.0 dB | 1 voice, root, scan 0, feedback 0, 26 rows | SUMMARY-2.2 PN | measured as built |
| Per-voice law error | −0.196 / −0.233 / −0.394 dB at 1 / 4 / 16 voices (thinning off: −39.7 dB) | limit ±0.5 dB | SUMMARY-2.1 Q4 | measured as built |
| Record-head clamp | 0 violations over 4.01 M grain segments (clamp off: 10,325) | levels 0-3, reverse 50 % | SUMMARY-2.4 HC1 | measured as built |
| Instrument click ratios | freeze 0.609×, Reset swap 0.378×, commit swap 1.202× (hard switches 20.5× / 20.4× / 57.3×) | local κ over 5 ms frames; commit on raw max second difference | SUMMARY-2.4 CK1 / CK4; SUMMARY-2.6 CK6 | measured as built |
| Per-lap loss without the level hold | 9 to 30 dB (median 21) | 13 presets, held chord, 5-10 s | RESEARCH-R2 Q1 | prototype |
| κ(λ) | +0.4 / +5.1 / +8.7 / +13.0 dB | amount 100 / 50 / 25 / 10 % | RESEARCH-R2 Corrections | derived |
| Lane level under the level hold | held chord min −2.9, max +1.5 dB (without: −275 dB); presets −0.4 to 0.0 dB at 60 s | 60 s, amount 100 %, saturation 0 / 20 / 100; 13 presets | SUMMARY-R2 LH1 / LHB | measured as built |
| Head writing after note-off, loop reverb | 1.8 s (9.7 s without the latch) | size 100, mix 60, feedback 100 % | SUMMARY-R1 PreTail; SUMMARY-R2 | measured as built |
| Memory, 4 full slots | about 135 MB at 48 kHz, 225 MB at 96 kHz | 30 s each, 1.9375 × level 0 plus the native pristine | instrument ARCHITECTURE, Special Considerations | derived |
| Harness at the pin | 547 PASS (live-input), 564 PASS (instrument), 0 FAIL | final trees | SUMMARY-4; instrument CHANGELOG | measured as built |

## Pitfalls

- **Read before write.** A grain that reads the capture before the cell is written changes with the host block size; write first on a fixed grid and bound each pass by the feedback delay (memory: `pattern_grain_read_before_capture_write_blocksize`).
- **Float read positions.** They lose the fraction early in a long ring or tape; keep them in double and quantise the fraction (memory: `pattern_float_grain_read_position_degrades_early`).
- **Draw order.** Draw before obtaining a slot and key draws on a monotonic per-stream counter, or the pool's state leaks into random content (memory: `pattern_rng_stream_interleave_blocksize`). In a polyphonic engine, key on the note serial, never the voice slot.
- **A capped pool truncates every window** at phase q/N; normalise with the truncated moment, or thin onsets so no window is truncated (memory: `pattern_grain_density_norm_over_cap_truncates_window`).
- **Forward grains add coherently.** Unison forward grains at one delay sum in amplitude, and jitter does not decorrelate them; coherence holds only while read velocity equals content velocity (memory: `pattern_forward_grain_read_is_coherent`).
- **The loop needs its own tap law.** The output law over-drives a loop as overlap rises; tap with a peak-bounded gain and gate decay in dB/s (memory: `pattern_overlap_raise_breaks_feedback_not_output`; memory: `pattern_diffusion_slows_decay_per_second_not_per_generation`).
- **An AGC above the saturator's bound is dead.** Follow the normalised saturator output, or the ceiling is unreachable at ordinary saturation.
- **Steals.** Move a stolen grain to a fade slot with its FX state, and make a lowered cap converge with an extra kill per spawn (memory: `pattern_grain_steal_fade_move_to_spare_slot`; memory: `pattern_cap_lowered_live_never_converges`). Test voice steals with distinct pitches; the policy takes a same-pitch voice first (memory: `pattern_voice_steal_returns_same_pitch_hides_string_change`).
- **Voice steal allocates in the stock synthesiser.** Use a fixed-array allocator: [rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser).
- **No stock filter per grain.** Its default construction is first order and allocates; carry a hand-written TPT SVF in the grain record: [rt-iir-default-ctor](juce8-realtime-safety-traps.md#rt-iir-default-ctor).
- **No stock dry/wet mixer** at zero latency; mix by hand: [rt-drywet-default-ctor](juce8-realtime-safety-traps.md#rt-drywet-default-ctor).
- **Clamp every frequency to 0.45·fs**, never a fixed 20 kHz (memory: `pattern_sc_filter_needs_nyquist_clamp`).
- **Time and phase.** Schedule Tempo onsets on an absolute held anchor, never block-relative; read Tempo LFO phase from ppq and let Free LFOs accumulate (memory: `pattern_block_relative_scheduling_drops_cross_block_events`; memory: `pattern_global_lfo_stateless_block_state`).
- **Pin the ring size** with a static assertion (memory: `pattern_ring_invariant_needs_static_assert`).
- **Bad host samples.** Zero a non-finite or absurd sample before the ring, the analysis tap and the envelope follower (memory: `pattern_envelope_follower_state_sticky_nan`), and guard the tap before a loop reverb: a NaN in a tank is permanent.
- **Retire tapes on the audio thread.** A generation reaper freezes when the host idles that thread (memory: `pattern_generation_reaper_freezes_when_host_idles_audio_thread`).
- **The stock windowed-sinc interpolator** has a DC gain of 0.990; load with a normalised Kaiser sinc (memory: `critical_juce_windowedsinc_dc_gain_is_0990`).
- **Settle mip children over their dependency span** after an in-place write, not the read margin (memory: `pattern_mip_settle_span_is_dependency_not_read_margin`).
- **A convex tape write erases the lane.** Hold it with a feed-forward makeup on an absolute pristine reference, a κ(λ) term and a stop-writing latch that clears on a gated voice, never a counted one; never slew the gain downward (memory: `pattern_level_hold_makeup_in_a_tape_feedback_loop`). The writer clamp masks an overdriving makeup, so gate the clamp count, not only the bound (memory: `pattern_downstream_guard_masks_defect_gate_the_clamp_target`).
- **Call every reverb tank every piece** and gate it through its enabled flag; skipping the call freezes the module's fade (memory: `pattern_run_flag_past_dirty_check_latches`).
- **Note expression.** The shared note-expression table drops live values after the first block; correlate stamped raw events by note ID (memory: `pattern_note_expression_module_same_block_pitch_keyed`).
- **Host traps.** Override bypass and clear every channel ([host-bypass-sidechain-leak](host-format-quirks.md#host-bypass-sidechain-leak)); decide an AU sidechain by signal presence ([host-au-unrouted-sidechain-silence](host-format-quirks.md#host-au-unrouted-sidechain-silence)); never write a parameter from a listener or the engine ([host-vst3-nested-param-write](host-format-quirks.md#host-vst3-nested-param-write)). Persist 64-bit seeds and hashes as int64 or hex (memory: `critical_juce_getlargeintvalue_clamps_unsigned_64`).
- **Gates.** Whole-window κ misses level-changing events, so use local 5 ms frames (memory: `pattern_click_kappa_masked_by_level_change`); a stimulus below the threshold makes a control vacuous (memory: `pattern_gate_stimulus_below_threshold_is_vacuous`); presets voiced against a fading lane must be re-trimmed once the lane holds.

## As Built

Verified 2026-11-19 at `0c90353905f2`.

O-Granulator is 1.2.0 in `plugins/O-Granulator/CMakeLists.txt`; there is no release tag, so 1.2.0 is installed, not published. O-GranulatorInstrument is 1.3.2 in `plugins/O-GranulatorInstrument/CMakeLists.txt`; there is no release tag, so 1.3.2 is installed, not published. Both engines shipped in 1.0.0, including the polish-stage loop changes (the normalised AGC in O-Granulator; per-stream feedback, loop reverbs and the level hold in O-GranulatorInstrument). O-Granulator 1.1.0 and 1.2.0 changed presets and the editor only; O-GranulatorInstrument 1.1.0 to 1.3.2 changed built-in sources, source pitch metadata and presets only. Both link grain-engine 1.1.0 unmodified. The O-Granulator `CMakeLists.txt` comment still names reverb-unit 1.1.0 while the source and module say 1.2.0, a stale comment not fixed here.

| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |
|---|---|---|---|---|---|
| Live ring, 32-sample grid, write before read | shipped as written | 1.0.0 | none | `plugins/O-Granulator/Source/dsp/EngineConstants.h` (grep `static_assert (kCell <= kFbDelay`) | none |
| Freeze head-stop, deferred stop, slope-continuous release | shipped differently | 1.0.0 | planned as a stop on the edge and a release from the oldest held sample | `plugins/O-Granulator/Source/dsp/CaptureWriter.h` (grep `point reflection: slope-continuous`) | none |
| Stream quotas and grain-limit kill | shipped differently | 1.0.0 | planned as a stream-fair pool obtain | `plugins/O-Granulator/Source/dsp/Spawner.h` (grep `capKill`) | none |
| Tempo grid clock | shipped differently | 1.0.0 | planned on a per-block ppq origin | `plugins/O-Granulator/Source/dsp/TempoTracker.h` (grep `anchor.ppq + (abs`) | none |
| Partial-coherence output law | shipped differently | 1.0.0 | planned as a dB blend toward the forward norm | `plugins/O-Granulator/Source/dsp/OutputLaw.h` (grep `std::max (c * s2, cs1 * cs1) + (1.0 - c) * s2`) | Tempo burst grains sit outside the law, up to +5.4 dB, bounded by the knee (accepted) |
| Per-grain FX | shipped differently | 1.0.0 | drive, crush, SVF and ring laws changed from the plan | `plugins/O-Granulator/Source/dsp/GrainFx.h` (grep `svfMake`) | crush above about 93 % silences a typical −18 dBFS grain (listening item) |
| Feedback tap law and loop chain | shipped differently | 1.0.0 | planned tap law scaled by effective overlap | `plugins/O-Granulator/Source/dsp/OutputLaw.h` (grep `1.0 / (s1 + 1.0)`) | none |
| Loop AGC on the normalised saturator | shipped differently | 1.0.0 | the stage-2 build followed the raw saturator; changed in polish before release | `plugins/O-Granulator/Source/dsp/FeedbackChain.h` (grep `d * std::max (std::abs (xl), std::abs (xr))`) | none |
| Wet knee | shipped differently | 1.0.0 | planned as a tanh over the whole range | `plugins/O-Granulator/Source/dsp/EngineConstants.h` (grep `kKneeT     = 0.501187234f`) | none |
| Onset detector and pitch follower | shipped differently | 1.0.0 | edge trigger, commit at the next tick, asymmetric octave guard | `plugins/O-Granulator/Source/dsp/Analysis.h` (grep `! armed && fast <`) | onsets on a sustained, crest-rich pad are not detected |
| Matrix residual, LFO phase, follower input pin | shipped differently | 1.0.0 | planned per-slot shadow and stateless Free LFOs | `plugins/O-Granulator/Source/dsp/ModMatrix.h` (grep `per-destination residual`) | none |
| Kaiser loader and positional tape | shipped differently | 1.0.0 | wider kernel; module index convention instead of a delay in the index | `plugins/O-GranulatorInstrument/Source/dsp/MipTape.h` (grep `No delay is baked into the index`) | the tape duplicates the module's half-band; compressed sources may hash differently across platforms |
| Voice allocator, envelope, glide, MIDI cursor | shipped differently | 1.0.0 | in-place MIDI cursor and closed-form glide | `plugins/O-GranulatorInstrument/Source/dsp/GiConstants.h` (grep `20 voice slots = 16 counted + 4 spares`) | none |
| MPE and note expression | shipped differently | 1.0.0 | stamped raw-event path instead of the module table | `plugins/O-GranulatorInstrument/Source/dsp/Engine.cpp` (grep `240·(value − 0.5)`) | proven in automated tests only; events in a zero-sample flush carry into the next block |
| Integer thinning and pair quotas | shipped differently | 1.0.0 | planned interval scaling with N_eff = min(N, q) | `plugins/O-GranulatorInstrument/Source/dsp/VoiceQuotas.h` (grep `(L_max + 1) / (m − J)`) | none |
| Relative-velocity coherence, measured voice headroom | shipped differently | 1.0.0 | planned verbatim coherence inputs and a fixed headroom | `plugins/O-GranulatorInstrument/Source/dsp/GiConstants.h` (grep `kVoiceGainMeasuredDb = 0.02`) | the ear trim is 0.0 pending a hands-on row |
| Record head, convex write, head clamp, settle | shipped differently | 1.0.0 | wider ahead guard and settle span than planned | `plugins/O-GranulatorInstrument/Source/dsp/GiHeadClamp.h` (grep `g_a = kCell + 8 = 40`) | none |
| Per-stream feedback and loop reverb | shipped | 1.0.0 | added in polish | `plugins/O-GranulatorInstrument/Source/dsp/Engine.h` (grep `Pre ↔ Post IS gate B`) | Reset with notes held can write about 30 ms of fading tail; old sessions re-map routes silently |
| Level-hold makeup | shipped | 1.0.0 | added in polish; cap, ceiling and coefficients changed from the prototype | `plugins/O-GranulatorInstrument/Source/dsp/GiRecordHead.h` (grep `Level-hold makeup (PLAN-R2 PD6`) | 6 dB latch ships, 3 dB measured better with the loop reverb (sign-off open) |
| Record-in and commit | shipped differently | 1.0.0 | 10 ms pre-roll; worker builds the tape | `plugins/O-GranulatorInstrument/Source/dsp/GiRecorder.h` (grep `kPrerollSec  = 0.010`) | none |
| Host bypass | shipped differently | 1.0.0 | also overrides bypass to clear every channel | `plugins/O-GranulatorInstrument/Source/PluginProcessor.cpp` (grep `RS1 leak fix`) | none |
