---
title: "Generative spatial trajectories: grid-evaluated motion paths for a panned source"
created: 2026-11-19
last_verified: 2026-11-19
juce_version: "8.0.15"
summary: "Generate source trajectories as an offset evaluated at each boundary of a 64-sample control grid keyed to the absolute sample counter, the phase a pure function of the sample count or the host PPQ and never integrated per call; as built, six paths render bit-identically at 64, 256, 1024 and ragged block sizes, and a bounce from a grid-aligned song position matches a bounce from zero within 1e-6 m."
domain: spatial-audio
type: algorithm
keywords: [spatial-audio, trajectories, motion-paths, source-motion, control-grid, block-size-invariance, sample-accurate-modulation, tempo-sync, ppq, transport, perlin-noise, deterministic-render, dbap, display-trace]
stages: [2]
agents: [dsp, research]
status: current
plugins: [O-Octagon, O-Orbit]
promoted_from: plugins/O-Octagon/.planning/improvements/motion-engine/RESEARCH.md@0c90353905f2
---

# Generative spatial trajectories: grid-evaluated motion paths for a panned source

A motion engine moves a panned source along a generated path (orbit, figure-8, sweep, drift, pendulum, spiral) inside the plugin, so long gestures need no hand-drawn host automation and render the same on every bounce.

- Evaluate the path at the boundaries of a control grid keyed to an absolute sample counter; derive the phase from position (sample count or host PPQ), never by adding rate × block length per call.
- Add the offset in metres downstream of the position anchor; never write the host-automated position parameters.
- When motion is off, take the pre-motion code path by a branch, not by adding a zero offset.
- Bound the source through parameter ranges (path extent, height amplitude), not through a runtime clamp.
- Draw the display trace from the same generator the audio thread runs; the page only translates and projects.
- Carry "transport playing" apart from "PPQ supplied": a stopped host that still reports a PPQ holds the path there.

## Sources

| Path | Role |
|---|---|
| `plugins/O-Octagon/.planning/improvements/motion-engine/RESEARCH.md` | research (primary) |
| `plugins/O-Octagon/.planning/improvements/motion-engine/SUMMARY.md` | summary |
| `plugins/O-Octagon/.planning/improvements/motion-engine/VERIFICATION.md` | verification |
| `plugins/O-Octagon/Source/DSP/MotionClock.h` | shipped code |
| `plugins/O-Octagon/Source/DSP/MotionPath.h` | shipped code |
| `plugins/O-Octagon/Source/DSP/PerlinNoise.h` | shipped code |
| `plugins/O-Octagon/Source/DSP/GainStage.h` | shipped code |
| `plugins/O-Octagon/Source/DSP/GainStage.cpp` | shipped code |
| `plugins/O-Octagon/Source/DSP/HullProcessor.h` | shipped code |
| `plugins/O-Octagon/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Octagon/Source/PluginEditor.cpp` | shipped code |
| `plugins/O-Octagon/Source/ui/public/js/roomplan.js` | shipped code |
| `plugins/O-Octagon/Source/ui/public/index.html` | shipped code |
| `plugins/O-Octagon/tests/render-harness/main.cpp` | shipped code (test) |
| `plugins/O-Octagon/tests/unit/main.cpp` | shipped code (test) |
| `plugins/O-Octagon/CHANGELOG.md` | changelog |
| `plugins/O-Octagon/CMakeLists.txt` | cmake |
| `plugins/O-Orbit/Source/DSP/MotionEngine.cpp` | shipped code |
| `plugins/O-Orbit/Source/DSP/PerlinNoise.h` | shipped code |
| `plugins/O-Orbit/CMakeLists.txt` | cmake |

All paths read at `0c90353905f2`.

## Problem

A source that should circle a hall for ten minutes needs a long automation lane drawn by hand. Generating the path inside the plugin removes the drawing, but adds requirements a drawn lane meets for free:

- **Reproducibility.** Two bounces of one session must be identical, random-looking paths included.
- **Block-size invariance.** The render must not depend on how the host chops its buffers.
- **Timeline lock.** A tempo-synced path must sit on the bar wherever playback starts, and do something sensible when the transport stops or the host supplies no position at all.
- **Coexistence.** Existing position automation must keep working, and the path must travel with it.
- **Honest display.** The map must draw the path the audio actually takes, not a second implementation of it.

The obvious port, an engine that integrates `phase += 2π·f·N/fs` once per host block, fails the second requirement by construction: both the sample at which the path is read and the increment depend on N (memory: `pattern_block_rate_envelope_breaks_blocksize_invariance`). A PPQ lock hides the defect only while the path is synced and the transport rolls. Trajectory-driven spatialisation in granular designs is surveyed in [spatial-granular-synthesis-research](spatial-granular-synthesis-research.md); this doc records one built design for a single panned source and its numbers.

## Algorithm

Notation: fs the sample rate; n the absolute sample counter; c the phase in cycles; f the free rate in Hz; m the sync multiplier in cycles per beat; R = extent/2; ρ ∈ [0, 1] the minor/major axis ratio; φ the phase offset; θ the rotation angle; h the height amplitude; u = frac(c); t = 2π·u + φ.

### The control grid

The spatial solve already ran on a 64-sample control grid keyed to an unsigned 64-bit counter that only `prepare` resets. The counter is deliberately not derived from the playhead: a locate would jump the grid and a loop would rewind it. The host block is chopped at grid boundaries, so a 4096-sample block and sixty-four 64-sample blocks reach the same boundaries; 64 divides 2⁶⁴, so even the counter's wrap keeps grid phase. Each boundary solves the gain vector and every gain smoother ramps 5 ms toward it; 64 samples is 1.33 ms at 48 kHz, so ramps overlap rather than step.

The motion engine adds nothing to that structure. It evaluates the offset at the boundary and nowhere else:

```
Pseudocode — one control boundary
if motion on:
    if seed != seeded_with: perlin.seed(seed); seeded_with = seed   # bounded table fill, no allocation
    c      = clock(n, fs, n - block_start, host_clock, sync, f)     # pure in n except the re-base constant
    offset = evaluate(path_params, c, perlin)                        # stateless
publish offset to the display (three relaxed atomics)
solve(anchor, offset, motion on)                                     # gains ramp 5 ms toward the result
```

No accumulator survives across calls. The clock state holds a constant of integration and a held value, and both are written only at grid boundaries, which are absolute, so they are deterministic and block-size invariant.

### The clock

| Situation | Phase at a boundary |
|---|---|
| Free | c = f·(n/fs) + base |
| Synced, rolling, PPQ supplied | c = (ppq_block + (n − n_block)/fs · bpm/60) · m |
| Synced, stopped, PPQ supplied | c = ppq · m, constant: the host's own position, where playback resumes |
| Synced, no PPQ, was rolling, now stopped | hold the last synced c |
| Synced, no PPQ otherwise | free-run from n at bpm/60 · m, bpm 120 when the host gives none |

The synced branch extrapolates each boundary's PPQ from the block-start PPQ, so a long block reaches the same beats as many short ones. Its core, as shipped:

Excerpt at `0c90353905f2` (Sources: shipped code; grep `Stopped, PPQ supplied`):

```cpp
    if (clock != nullptr && clock->ppqValid)
    {
        if (clock->playing)
        {
            const double beats = clock->ppq
                               + (static_cast<double> (samplesSinceBlockStart) / sr) * (bpm / 60.0);
            st.heldCycles = beats * mult;
            st.haveHeld   = true;
            return lockedCycles (st.heldCycles, absoluteSample, sr, st);
        }

        // Stopped, PPQ supplied: the host's own (constant) position — where playback resumes.
        st.heldCycles = clock->ppq * mult;
        st.haveHeld   = true;
        return lockedCycles (st.heldCycles, absoluteSample, sr, st);
    }
```

Two re-base rules keep the free run continuous. A rate change is observed at a boundary, where base += (f_old − f_new)·t; a position-derived phase would otherwise jump, since f·t is discontinuous in f. Entering the free run from any other branch sets base = c_last − f·t_last, so it continues from the last returned phase at the new rate. Entering sync with a PPQ is not re-based: it snaps to the bar on purpose, because re-basing would make a bounce depend on when the switch was made. The 5 ms ramps smooth the snap.

The sync menu is Free plus fourteen divisions, and m is cycles per beat with no hidden factor (Hz = bpm/60 · m). A division names the duration of one cycle: a quarter note is one cycle per beat (m = 1), one bar is one cycle per four beats (m = 0.25, 4/4 assumed; no time signature is read), a triplet is 3/2 its parent's rate and a dotted note 2/3. The table runs from 6 (sixteenth triplet) to 0.0625 (four bars).

The host clock is read once per block into a value struct (bpm, ppq, ppq valid, playing) and handed to the solve. Bpm and PPQ are copied only when finite; a rejected value takes the absent branch (bpm 120, the no-PPQ rules).

### Injection downstream of the position anchor

The host-automated position stays the anchor and is never written. At a boundary with motion on, the anchor is converted to metres through the same room mapping the shaper uses, the offset is added in metres (so a 6 m extent is 6 m in any hall), and the shaper is entered at its metres seam. Width sub-points are derived from the moved point, so a wide source translates rigidly and its spread axis re-orients as it circles, as hand automation would make it. The effective height, anchor height + offset z, reaches both consumers that read height: the sub-point shaper and the proximity level cue. Missing the second moves the source without moving its level cue, which no digest catches.

With motion off, a branch takes the pre-motion call and the pre-motion dirty check verbatim, so the off state is structurally unchanged rather than arithmetically equal. With motion on, the dirty check (skip the solve when the parameter snapshot is unchanged) is bypassed: the offset changes every boundary while the parameters do not.

`prepare` has no host clock, so it solves and snaps the gains at the anchor. The first boundary repeats that snap against its own solve when the offset is the only thing new since `prepare`; otherwise it takes the ordinary 5 ms ramp a static render takes. In the unmapped fallback mode the renderer never reads a position, so motion runs inaudibly there and the map still animates.

### Safety bound through parameter ranges

There is no runtime clamp on the moved position. The extent runs 0–24 m (R ≤ 12 m), the height amplitude 0–8 m, and the anchor height −2 to 8 m, so the source height spans −10 to 16 m at worst. Outside the speaker hull the trim attenuates linearly in dB per metre and floors at −24 dB: 24 m out at the default 1 dB/m, 8 m out at the 3 dB/m maximum. Beyond the floor only the distance rolloff and the air filter still change, and both stay finite. Every parameter is sanitised at ingestion, and the offset is trigonometry and noise of finite values, so it cannot be non-finite.

The free rate runs 0.01–4 Hz, skewed so 0.3 Hz sits at mid-travel. An orbit at R = 12 m and 4 Hz moves 2π·12·4·64/48000 ≈ 0.40 m per boundary at 48 kHz, which the gain ramps cover as they cover hand automation. The synced rate is not held to that range: the fastest division at 120 BPM is 12 Hz, about 1.2 m per boundary at the same extent.

### Path vocabulary

All paths are anchor-relative metres, evaluated by one stateless function:

| Path | x | y | z |
|---|---|---|---|
| Orbit | R cos t | Rρ sin t | h sin t |
| Figure-8 | R sin t | Rρ sin 2t | h sin t |
| Sweep | R(2·fold(u + φ/2π) − 1) | 0 | h sin t |
| Drift | R·fbm(c) | Rρ·fbm(c + 1000) | h·fbm(c + 2000) |
| Pendulum | R sin t | 0 | h sin t |
| Spiral | R·s cos t | Rρ·s sin t | h sin t |

fold(u) = 2u for u < ½, else 2 − 2u, on the fractional part of its argument; the spiral's s is the same fold, so it winds in over the first half-cycle and out over the second, continuous at both ends. The sweep's fold removes the saw wrap a plain ramp would show. Figure-8 is the 1:2 Lissajous figure and closes at t = 2π. (x, y) are then rotated by θ about the anchor, skipped exactly at θ = 0, so sweep and pendulum are not pinned to the room's x axis. frac(c) is taken in double before narrowing, so a long timeline keeps cycle precision on the cyclic paths.

Drift is seeded fractal noise: four octaves of 1-D gradient noise, lacunarity 2, persistence 0.5, normalised by the amplitude sum, over a 256-entry permutation table filled from a seed of 1–64 by a fixed linear congruential shuffle. After seeding the noise is a pure function, so there is no random stream to interleave across block sizes (memory: `pattern_rng_stream_interleave_blocksize`), and drift is a function of (seed, c). The table index wraps at 256, so drift repeats exactly every 256 cycles: 64 s at 4 Hz, about 85 min at 0.05 Hz. The noise argument is c narrowed to single precision.

### The display trace and the live position

The editor calls the same header-only generator on the message thread for 128 points over one cycle and returns anchor-relative metres. The page adds the anchor's metres from the derivation the puck already uses, projects with its one metres-to-pixel function and closes the path; it does no other arithmetic, so there is no second generator to drift (memory: `pattern_test_fixture_mirrors_drift_silently`). The trace is re-fetched when a shape control changes and on every motion-on. Drift has no closed cycle and its future depends on the PPQ, so it returns no trace; the page draws a tail of the last 48 polled positions. The live offset rides the ~30 Hz meter poll as three floats (the 2 Hz status poll would stutter); the anchor is drawn hollow beside it.

## Key numbers

| Quantity | Value | Conditions | Source | Kind |
|---|---|---|---|---|
| Control grid | 64 samples (1.33 ms) | 48 kHz; boundaries at counter multiples of 64 | shipped code, grep `kControlBlock = 64` | measured as built |
| Gain ramp | 5 ms | every gain smoother | shipped code, grep `outGain.reset (sampleRateToUse, 0.005)` | measured as built |
| Path extent / height amplitude | 0–24 m (R ≤ 12 m) / 0–8 m | parameter ranges | shipped code (parameter layout); CHANGELOG first motion entry | measured as built |
| Hull trim floor | −24 dB: 24 m outside the hull at 1 dB/m, 8 m at 3 dB/m | default and maximum hull attenuation | shipped code, grep `kTrimFloorDb = -24.0f` | derived |
| Free rate range | 0.01–4 Hz, mid-travel 0.3 Hz | skewed range | shipped code, grep `rateRange.setSkewForCentre (0.3f)` | measured as built |
| Worst step per boundary, free | ≈ 0.40 m | orbit, R 12 m, 4 Hz, 48 kHz | 2πRf·64/fs | derived |
| Worst step per boundary, synced | ≈ 1.2 m | fastest division (6 cycles per beat), 120 BPM, R 12 m, 48 kHz | 2πRf·64/fs at 12 Hz | derived |
| Block-size invariance | bit-identical; every boundary solved (1024 of 1024) | six paths; blocks 64, 256, 1024 and ragged 1/7/64/333/4096; rate 1.0 → 1.7 Hz mid-render | VERIFICATION R5 | measured as built |
| Negative controls | accumulator clock: 8 probes fail; dirty check not bypassed: 12 of 1024 boundaries solved | same render suite | SUMMARY §Negative controls | measured as built |
| Off-grid bounce start | 32 samples apart, 9.2 mm | start at 37.5 beats (900 000 samples), 120 BPM, 48 kHz | SUMMARY §Deviations 2 | measured as built |
| Aligned bounce start | worst offset difference 0 m (limit 1e-6 m) | start at 38.4 beats (921 600 = 14 400 × 64 samples) vs tail of a render from 0 | VERIFICATION R4 | measured as built |
| Off-grid shift bound | up to 63 samples | any start not a multiple of 64 samples from the render start | CHANGELOG first motion entry, Compatibility | derived |
| Sweep speed bound | max step 0.003906 m = 2R/2048 (limit × 1.001); a saw wrap would show 2R | R 4 m, 4096 samples per cycle | VERIFICATION R1 (MP2) | measured as built |
| Orbit radius error | 2.4e-7 m (limit 1e-6) | ratio 1 | VERIFICATION R1 (MP3) | measured as built |
| Clock: one call vs boundary walk | equal within 1e-9 cycles | 3000 boundaries, 48 kHz; free with a rate change, synced at 120 BPM | shipped code (test), grep `MP7 cycles-grid-invariant` | measured as built |
| Sync → free switch | step 0.025 m against a steady 0.050 m (5.48 m jump without the re-base); free → sync still snaps 4.49 m | 120 BPM, orbit, free at 1 Hz | CHANGELOG, grep `the Sync→Free step is 0.025 m` | measured as built |
| First-boundary snap | first 64 samples match a static render at the moved position (0.035 off without it) | motion render from `prepare` | CHANGELOG, grep `render's first 64 samples match a static render` | measured as built |
| Display trace | 128 points per cycle; live position within 1.412 px of the drawn trace over 8 ticks | layout gate on the stub page | SUMMARY task 9; VERIFICATION R6 | measured as built |
| Drift repeat period | 256 cycles (64 s at 4 Hz) | permutation index wraps at 256 | shipped code, grep `int xi = (int) std::floor (x) & 255;` | derived |
| Drift tail | last 48 polled positions | ~30 Hz meter poll | shipped code, grep `const TAIL_LENGTH = 48;` | measured as built |

## How it was verified

Gates are described, not re-run here. Each compares offsets or renders directly, not audio by ear, because the 5 ms ramps would hide a few samples of phase error.

- **Motion off unchanged.** A render with motion off must match the pre-motion build's own digest, with the motion-solve counter at 0. Result: equal, counter 0. The digest was later re-anchored to a narrowed scenario when unrelated spatial laws changed, transcribed from the pristine earlier tree rather than re-recorded from the new build (memory: `pattern_reanchor_cross_version_digest_probe`). No separate control deleting the branch is recorded.
- **Anchor never written.** Across 3000 blocks of motion the position parameters read back bit-unchanged, and a host step of the anchor leaves the offset series bit-identical while moving the render.
- **Block-size invariance.** Every path at four block-size patterns, free mode with a mid-render rate change, plus a synced pass with a rolling playhead whose PPQ is derived from elapsed samples: bit-identical offsets and every boundary solved. Control 1 drops the dirty-check bypass: the gate first passed vacuously (two parameter events forced solves on a frozen offset), so it was tightened to count every boundary and then failed at 12 of 1024 (memory: `pattern_probe_must_target_the_branch_the_fix_changed`). Control 2 puts an accumulator in the clock's place: eight probes fail.
- **Bounce determinism.** Drift with one seed rendered twice is bit-identical; another seed differs.
- **Mid-timeline start.** A render from 38.4 beats against the tail of a render from 0, within 1e-6 m: worst 0. The planned 37.5 beats was dropped because it lies off the grid (Pitfalls).
- **Transport.** Synced and stopped holds; free and stopped keeps moving, in a render and in a unit check of the clock with a stopped host that still reports a PPQ. The no-PPQ synced branch has no render or unit gate.
- **Path analytics.** Figure-8 closes bit-exactly; the sweep's largest per-sample step stays at the ideal linear speed 2R/2048 (×1.001); orbit radius within 1e-6 m; spiral continuous at the half-cycle; rotation by 90° maps x onto y; the sync table is checked against the musical definitions (quarter = 1, bar entries, triplet and dotted triples) with no two entries equal.
- **Free/sync continuity.** Sync to free must step no more than twice the steady per-boundary step (0.025 against 0.050 m), and free to sync must still snap to the bar (4.49 m), so the snap check is not vacuous.
- **Trace.** On the stub page the live position must sit on the drawn trace (1.412 px worst over 8 ticks), and a source scan finds no path generator in the page code.

## Pitfalls

- **Integrating per call.** `phase += rate·N/fs` per host block makes both the read instant and the increment depend on N. Evaluate the phase from position at the grid boundary instead.
- **Grid alignment of song positions.** The grid is aligned to the counter since `prepare`, not to the timeline. Two renders starting at song positions that differ by other than a multiple of 64 samples evaluate the path at instants up to 63 samples apart; the ramps absorb it (9.2 mm at a 37.5-beat start), but a bit-exact comparison must pick aligned starts (38.4 beats is 14 400 grids at 48 kHz and 120 BPM). Do not "fix" this by deriving the grid from the playhead: a locate or loop would then jump it.
- **A stopped host that still supplies PPQ.** Treating "PPQ valid" as "playing", as the engine this vocabulary came from does, sends a stopped host to the no-PPQ rule, and the path free-runs away from the bar it will snap back to. Hold at the stopped host's PPQ; keep the held value only for a host that stops supplying one.
- **Ramps hiding grid steps.** Positions step every 64 samples and the 5 ms gain ramps make the output smooth, so a click or listening test will not show a phase error of a few samples. Gate the offsets themselves.
- **A dirty check on the parameter snapshot.** With motion on the offset changes while the snapshot does not; bypass the skip, and count solves at every boundary, or a gate passes on a frozen offset.
- **Height has two readers.** Add the offset's z to every consumer of source height, the level cue as well as the shaper.
- **Free mode is anchored to the render start.** A re-prepare restarts free motion from phase 0 wherever the song is, and live playback continues from wherever free motion had reached. Use sync for timeline-locked motion.
- **Fast synced divisions.** The free-rate range does not bound a synced path; the fastest division at a high tempo moves a large path more than a metre per boundary.
- **Drift periodicity.** The noise table repeats every 256 cycles, which is about a minute at the fastest free rate.
- **Tempo change inside a block.** Boundaries inside a block extrapolate from the block-start tempo; the path re-syncs at the next block.
- **Sync tables copied with their labels.** A copied table ran four times slower than its labels and gave two triplet/dotted pairs identical rates. Derive each multiplier from the musical definition and gate it against the definition, not against the table.

## As Built

Verified 2026-11-19 at `0c90353905f2`.

O-Octagon is 1.17.1 in `plugins/O-Octagon/CMakeLists.txt`; the newest release tag is `O-Octagon-v1.17.1`, so 1.17.1 is published. O-Orbit is 1.4.5 in `plugins/O-Orbit/CMakeLists.txt`; the newest release tag is `O-Orbit-v1.1.0`, so 1.4.5 is installed, not published. The motion engine shipped in O-Octagon 1.8.0; its path vocabulary, noise table and first sync table came from O-Orbit's motion engine. Later entries that changed the technique: the sync table (1.10.0), the host-clock finite check (1.10.1), and the free-run re-base and first-boundary snap (1.15.2).

| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |
|---|---|---|---|---|---|
| Path evaluated at the absolute 64-sample grid | shipped as written | 1.8.0 | none | `plugins/O-Octagon/Source/DSP/GainStage.cpp` (grep `THE MOTION OFFSET, A PURE FUNCTION OF ABSOLUTE POSITION`) | none |
| Phase from position; rate-change re-base | shipped as written | 1.8.0 | none | `plugins/O-Octagon/Source/DSP/MotionClock.h` (grep `inline double cyclesAt`) | O-Orbit's engine still integrates per host block (`plugins/O-Orbit/Source/DSP/MotionEngine.cpp`, grep `void MotionEngine::advance`) |
| Playing carried apart from PPQ valid | shipped differently | 1.8.0 | planned as bpm, ppq and ppq-valid only, after O-Orbit, whose PPQ is valid only while playing | `plugins/O-Octagon/Source/DSP/MotionClock.h` (grep `// the transport is rolling`) | the no-PPQ synced branch has no render or unit gate |
| Sync table in cycles per beat | shipped differently | 1.8.0 | 1.10.0 rewrote it from the musical definitions (the 1.8.0 table ran 4× slower than its labels; triplets used 4/3); mirrored into O-Orbit | `plugins/O-Octagon/Source/DSP/MotionClock.h` (grep `inline constexpr double kSyncMultipliers[kNumSyncChoices]`) | bar entries assume 4/4 |
| Host clock through the finite check | shipped differently | 1.8.0 | 1.10.1: non-finite bpm or PPQ takes the absent branch | `plugins/O-Octagon/Source/PluginProcessor.cpp` (grep `if (std::isfinite (*ppq))`) | none |
| Free-run re-base on entry from sync or hold | shipped differently | 1.8.0 | 1.15.2: before it, sync → free jumped (5.48 m) | `plugins/O-Octagon/Source/DSP/MotionClock.h` (grep `ENTERING THE FREE RUN RE-BASES TOO`) | none |
| Offset at the metres seam; branch when off | shipped as written | 1.8.0 | motion-off digest re-anchored to a narrowed scenario in 1.13.0 | `plugins/O-Octagon/Source/DSP/GainStage.cpp` (grep `subPoints = shaper::shapeAt`) | none |
| Effective height to shaper and level cue | shipped as written | 1.8.0 | none | `plugins/O-Octagon/Source/DSP/GainStage.cpp` (grep `const float zEff = motionOn`) | none |
| First-boundary snap to the moved position | shipped differently | 1.8.0 | 1.15.2: before it, motion renders opened at the anchor and converged over ~15 ms | `plugins/O-Octagon/Source/DSP/GainStage.cpp` (grep `if (firstBoundary && motionOn && unchangedSincePrepare)`) | none |
| Safety bound by parameter ranges | shipped as written | 1.8.0 | none | `plugins/O-Octagon/Source/PluginProcessor.cpp` (grep `rateRange.setSkewForCentre (0.3f)`) | none |
| Six-path generator, fold, rotation | shipped as written | 1.8.0 | none | `plugins/O-Octagon/Source/DSP/MotionPath.h` (grep `inline Vec3 evaluate`) | drift repeats every 256 cycles; its noise argument is single precision |
| Seeded noise table | shipped as written | 1.8.0 | none | `plugins/O-Octagon/Source/DSP/PerlinNoise.h` (grep `BYTE-COPY of plugins/O-Orbit/Source/DSP/PerlinNoise.h`) | two hand copies, no shared module (`plugins/O-Orbit/Source/DSP/PerlinNoise.h`) |
| Trace from the same generator; drift tail | shipped as written | 1.8.0 | trace re-fetched on every motion-on since 1.10.1 | `plugins/O-Octagon/Source/PluginEditor.cpp` (grep `oo::motion::evaluate (mp, static_cast<double> (i) / kPoints, unused)`) | the three live floats are read independently; a torn triple is accepted |
| Motion controls as a Position / Motion tab pair | shipped differently | 1.8.0 | planned as a seventh control group, which overflowed the fixed column (756 against 592 px) | `plugins/O-Octagon/Source/ui/public/index.html` (grep `id="gtab-motion"`) | none |
| Render and unit gates | shipped | 1.8.0 | free/sync continuity gate added in 1.15.2 | `plugins/O-Octagon/tests/render-harness/main.cpp` (grep `DH mid-timeline-start-phase`) | none |
