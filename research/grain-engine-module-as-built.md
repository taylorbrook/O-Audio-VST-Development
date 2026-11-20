---
title: "grain-engine module as built: counter RNG, fractional scheduler, fade-on-steal pool, window tables"
created: 2026-11-19
last_verified: 2026-11-19
juce_version: "8.0.15"
summary: "Every random value a grain gets is a pure function of (seed, onset index, slot), and onsets are counted per sample with their fractions kept, so a grain stream is bit-identical at every host block size; as built, eight plugins link the shared module and the scheduler test holds bit-identity at blocks 1 to 16384."
domain: dsp
type: reference
keywords: [granular, grain-engine, shared-module, counter-rng, scheduler, fractional-onset, block-size-invariance, voice-pool, fade-on-steal, window-table, adoption]
stages: [2]
agents: [dsp, research]
status: current
plugins: [O-Freeze, O-GrainScatter, O-Granulator, O-GranulatorInstrument, O-Polystutter, O-ReverseDelay, O-TextureForge, O-simpleGrain]
promoted_from: modules/synthesis/grain-engine/README.md@0c90353905f2
---

# grain-engine module as built: counter RNG, fractional scheduler, fade-on-steal pool, window tables

The module holds the parts every granular engine in the suite needs and that must behave identically wherever they are used: a counter-keyed random source, an onset clock, a grain pool and grain window tables, plus a band-limited reader for pitched-up grains.

- Draw every random grain value from the counter RNG keyed on the onset index and a fixed slot per quantity; never from a sequential generator.
- Keep onset fractions: carry the overshoot into the next interval and start each grain's window that many samples in.
- When the onset buffer is full, drop the grain and count it; never move a later onset.
- Steal a busy slot by moving its grain to a spare slot that fades it out; refuse instead where a missing grain is the right answer.
- Build window tables and their moments in the constructor; read them on the audio thread only.

## Sources

| Path | Role |
|---|---|
| `modules/synthesis/grain-engine/README.md` | research (primary) |
| `modules/synthesis/grain-engine/module.yaml` | module manifest |
| `modules/synthesis/grain-engine/cpp/CounterRng.h` | module header |
| `modules/synthesis/grain-engine/cpp/GrainScheduler.h` | module header |
| `modules/synthesis/grain-engine/cpp/GrainPool.h` | module header |
| `modules/synthesis/grain-engine/cpp/WindowLut.h` | module header |
| `modules/synthesis/grain-engine/cpp/BandlimitedReader.h` | module header |
| `modules/synthesis/grain-engine/tests/grain_engine_tests.cpp` | module test |
| `modules/synthesis/grain-engine/tests/CMakeLists.txt` | module test |
| `plugins/O-Freeze/CMakeLists.txt` | cmake |
| `plugins/O-GrainScatter/CMakeLists.txt` | cmake |
| `plugins/O-Granulator/CMakeLists.txt` | cmake |
| `plugins/O-GranulatorInstrument/CMakeLists.txt` | cmake |
| `plugins/O-Polystutter/CMakeLists.txt` | cmake |
| `plugins/O-ReverseDelay/CMakeLists.txt` | cmake |
| `plugins/O-TextureForge/CMakeLists.txt` | cmake |
| `plugins/O-simpleGrain/CMakeLists.txt` | cmake |
| `plugins/O-Freeze/Source/PluginProcessor.h` | shipped code |
| `plugins/O-Freeze/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Freeze/Source/SpectralFreeze.cpp` | shipped code |
| `plugins/O-GrainScatter/Source/dsp/DelayBuffer.h` | shipped code |
| `plugins/O-GrainScatter/Source/dsp/GrainScatterRng.h` | shipped code |
| `plugins/O-GrainScatter/Source/dsp/GrainPool.h` | shipped code (plugin-local, module-header name) |
| `plugins/O-GrainScatter/Source/dsp/GrainScheduler.h` | shipped code (plugin-local, module-header name) |
| `plugins/O-Granulator/Source/dsp/EngineConstants.h` | shipped code |
| `plugins/O-Granulator/Source/dsp/StreamScheduler.h` | shipped code |
| `plugins/O-GranulatorInstrument/Source/dsp/Engine.h` | shipped code |
| `plugins/O-GranulatorInstrument/Source/dsp/MipTape.h` | shipped code |
| `plugins/O-Polystutter/Source/DSP/RepeatLane.h` | shipped code |
| `plugins/O-Polystutter/Source/DSP/CounterRng.h` | shipped code (plugin-local, module-header name) |
| `plugins/O-ReverseDelay/Source/PluginProcessor.h` | shipped code |
| `plugins/O-ReverseDelay/Source/dsp/GrainScheduler.h` | shipped code (plugin-local, module-header name) |
| `plugins/O-ReverseDelay/Source/dsp/ReverseGrain.h` | shipped code |
| `plugins/O-TextureForge/Source/dsp/GrainScheduler.h` | shipped code (plugin-local, module-header name) |
| `plugins/O-TextureForge/Source/dsp/GrainVoice.h` | shipped code |
| `plugins/O-TextureForge/Source/dsp/SharedCorpus.h` | shipped code |
| `plugins/O-simpleGrain/Source/GrainVoice.h` | shipped code |
| `plugins/O-simpleGrain/Source/dsp/GrainSource.h` | shipped code |
| `plugins/O-simpleGrain/Source/dsp/WindowLuts.h` | shipped code |
| `plugins/O-Tapestop/Source/dsp/WindowLut.h` | shipped code (plugin-local, module-header name) |
| `plugins/O-Freeze/CHANGELOG.md` | changelog |
| `plugins/O-GrainScatter/CHANGELOG.md` | changelog |
| `plugins/O-TextureForge/CHANGELOG.md` | changelog |
| `plugins/O-simpleGrain/CHANGELOG.md` | changelog |

All paths read at `0c90353905f2`.

## Components

All five headers live in namespace `ouaricon::grain`. Only `WindowLut` needs JUCE (core); the rest is plain C++20, header-only and allocation-free on the audio path.

### CounterRng

A namespace of free functions. Every draw is a pure function of three keys: the **seed** (one 64-bit value per session, saved with it), the **counter** (the event's index, for a grain the scheduler's onset index) and the **slot** (a fixed small integer per randomised quantity: pan, pitch, length and so on). `mix` is the splitmix64 finaliser.

Excerpt at `0c90353905f2` (Sources: module header; grep `inline uint64_t hash (uint64_t seed, uint64_t counter, uint32_t slot)`):

```cpp
    inline uint64_t hash (uint64_t seed, uint64_t counter, uint32_t slot) noexcept
    {
        return mix (mix (seed ^ mix (counter)) + slot);
    }

    // Uniform in [0, 1), 24-bit resolution (exact in float).
    inline float uniform (uint64_t seed, uint64_t counter, uint32_t slot) noexcept
    {
        return static_cast<float> (hash (seed, counter, slot) >> 40) * (1.0f / 16777216.0f);
    }
```

`uniformInt (seed, counter, slot, n)` maps the top 32 bits to [0, n) by a multiply and shift. `Draw (seed, stream, counter)` pre-mixes a stream key, `mix (seed ^ stream)`, so two consumers that share a counter (the scheduler's jitter and the grain's own draws) never get the same values; `Draw::nextFloat (s)` is exactly `uniform (mix (seed ^ stream), counter, s)`.

Why it makes grains reproducible: there is no generator state. A value cannot depend on where a block boundary fell, on the order other draws ran in, or on whether a draw was skipped because its randomisation was at 0. Two copies of the RNG are interchangeable only when their key chain is bit-identical. A copy that chains four keys (seed, stream, index, slot) through `mix` in a different order produces different values for every key, so moving a plugin from it to this one changes its sound.

### GrainScheduler

A free-running onset clock. Intervals are doubles and are never truncated: at a nominal 137.37 samples, onset k sits at exactly k × 137.37. An onset due between two samples is reported on the later one, with `frac` = how far past the exact instant that sample is, in [0, 1). The grain starts with its window already `frac` samples in: window phase = (age + frac) / length, age = 0, 1, 2 and so on.

`process (numSamples, out, capacity, nextInterval)` writes `Onset { offset, frac, index }` records into a caller-owned array and returns `{ count, dropped }`. The callback returns the gap to the following onset and is called once per onset with the onset index.

Excerpt at `0c90353905f2` (Sources: module header; grep `Re-arm BEFORE the capacity test`):

```cpp
                double frac = 0.0 - untilNext;   // not -untilNext: that is -0.0 at reset
                if (frac >= 1.0)
                    frac = 0.0;

                const uint64_t index = nextIndex++;

                // Re-arm BEFORE the capacity test — see header.
                latched    = std::max (kMinInterval, static_cast<double> (nextInterval (index)));
                untilNext  = latched - frac;
                sinceOnset = frac;

                if (result.count < capacity)
                    out[result.count++] = { i, frac, index };
                else
                    ++result.dropped;
```

Three contracts follow from that loop:

- **Fractional onsets.** The overshoot `frac` is subtracted from the next gap, so the grid never drifts. The minimum gap is one sample, so there is at most one onset per sample and `frac` stays in [0, 1).
- **Block-size invariance.** All state advances per sample and the callback is keyed on the onset index, so the stream of (absolute sample, frac, index) is identical at every host block size. The callback must be a pure function of its argument and the parameters: jitter comes from `CounterRng` keyed on the index, never from a sequential generator.
- **Drop without shift.** The clock is re-armed before the capacity test, so an onset the array cannot hold is a missing grain, never a moved one. Drops are counted and returned; count them, do not trust a bound.

The gap is latched at each onset, so a knob change reaches the gap after the next onset. `rescheduleNext (interval)` re-times the pending gap when that is too slow; if the new instant has already passed, the onset fires on the next sample at frac 0. `jittered (nominal, amount, u)` returns nominal × (1 + dev × (2u − 1)) with dev = min (1, amount) × 0.9: the mean is exactly the nominal gap, and the gap never falls below 0.1 of it, which caps the instantaneous onset rate at 10 times nominal.

### GrainPool

`GrainPool<Grain, NumLive, NumFade = 8>` holds `NumLive` slots that take new grains and `NumFade` spare slots that exist only so a stolen grain can finish quietly. `Grain` is the caller's plain struct; a slot is value-initialised when it is handed out.

- **Fade-on-steal.** `obtain()` returns the first free live slot. When none is free it steals the earliest-obtained grain; `obtain (progress)` steals the grain with the largest progress value instead (window phase, so usually the quietest). The victim's whole state is copied into a spare slot, where it keeps rendering from where it was while its gain falls linearly to 0 over the fade time (5 ms by default), and the new grain takes the stolen slot. Live slots are never reordered.
- **Bitwise-neutral when nothing is stolen.** A live slot's fader has gain exactly 1.0f and step 0, so multiplying by `fade.next()` is a bitwise no-op and a steal-free render equals one from a pool without the feature.
- **Spares exhausted.** With every spare already fading, the spare nearest silence is reused. That is the only remaining cut, and it lands on a grain already partway faded.
- **Refuse-on-full.** `tryObtain()` returns `nullptr` when every live slot is busy and steals nothing, for engines where a missing grain is better than a stolen one.

`render (fn)` calls `fn (grain, fader)` for every sounding slot, live and fading; a slot retires when `fn` returns false or its fade reaches 0. `fade.next()` must run once per rendered sample, in block-wise renderers too. `liveWeight()` counts a live grain as 1 and a fading one by its current gain, which is what a density normaliser should divide by.

### WindowLut

Five shapes in parameter order, Hann first so index 0 is the default: Hann, Tukey, Gaussian (σ 0.18, its end pedestal subtracted and the result renormalised so both ends are exactly 0 and the centre exactly 1), Triangular, and Expo-Decay (a 2 % raised-cosine attack into e^(−5u), landing on 0). Tables have 2048 points by default over φ = i / (N − 1), both ends included; `readAt` is one clamp, one lookup and one lerp.

- **Tukey taper.** α runs from 0.01 to 1.00 on a 0.01 grid. It is rendered by remapping the phase into the Hann table, because a Tukey taper is a Hann half: u = min (φ, 1 − φ), r = min (u / (α/2), 1) × 0.5, w = Hann (r). The flat top is exactly 1.
- **Tilt.** A two-segment linear warp moves the window's midpoint to t in [0.05, 0.95]: q = min (p, t) × 0.5/t + max (p − t, 0) × 0.5/(1 − t). At t = 0.5 it is the bitwise identity, and for symmetric shapes it does not change the mean square.
- **Moments.** μ₁ (mean of w, the amplitude duty that coherent sums follow) and μ₂ (mean of w², the power duty that decorrelated sums follow), whole and per half-window, are integrated from the table the render loop reads, never from a closed form. Tukey has one entry per reachable α. `getMoments()` returns all six; symmetric shapes report equal halves bitwise.
- **Normalisations.** Shape norm √(μ₂,Hann / μ₂); tilt norm √(μ₂ / (t μ₂,lo + (1 − t) μ₂,hi)), exactly 1 for symmetric shapes; loop norm μ₁,Hann / (shape norm × tilt norm × μ₁,eff) for a feedback path that sums coherently; forward norm √(μ₂,eff / N) / μ₁,eff for forward grains that read the same source sample and sum in amplitude.

The constructor allocates and integrates; only the read and norm accessors may run in `prepareToPlay` or on the audio thread.

### Band-limited reader

`BandlimitedReader.h` is optional and leaves the other headers untouched. `MipRing<L>` keeps a stereo ring plus L octave levels built on the write path by a causal 127-tap half-band, `SincBank` holds a 16-tap sinc in 8 cutoff sets × 257 phases, `MipSnapshot` captures every level of a region for freeze playback, and `latchLevel` / `SincBank::setFor` pick the level at spawn and the set from the residual rate. A level-l read needs 9 / 80 / 222 / 506 samples of settled history behind the head, and the read functions clamp to it. Its design, numbers and gates are in [the band-limited reader doc](band-limited-grain-reader-mipmap-polyphase.md).

## Migration gates

Two layers of gate stand behind a plugin moving onto the module: the module's own test console, which every module change must pass, and a per-plugin null run when a plugin swaps its copy for the module's.

### Module tests

`tests/grain_engine_tests.cpp` is a standalone console; it exits 0 only if every check passes.

- **W1 to W9, window moments.** μ₁ and μ₂ are checked three independent ways: against a double-precision rebuild of each 2048-point table (relative error below 2e-6), against 2²⁰-step Simpson quadrature of each continuous window (absolute error below 1/2048), and against closed forms (Hann 1/2 and 3/8, Triangular 1/2 and 1/3, Tukey 1 − α/2 and 1 − 5α/8 at all 100 α). Symmetric shapes must have bitwise-equal halves and a tilt norm of exactly 1.0f. The control is W8: Expo-Decay's halves must stay distinct (μ₂ low half more than 5 times the high half), so a canonicalisation that collapsed every shape would fail.
- **R1 to R3, counter RNG.** Ten (seed, counter, slot) keys must reproduce golden hash, `uniformInt` and `uniform` values taken from the plugin copies the module replaced. `Draw` must equal `uniform` on the pre-mixed key over 1000 counters; one million draws must average 0.5 within 1e-3.
- **S1 to S5, scheduler.** A fixed 137.37-sample interval over 30 s at 48 kHz must put every onset within 1e-6 samples of k × 137.37, with the exact count. A jittered stream must be bit-identical at block sizes 1, 7, 64, 333, 512, 4096 and 16384. With capacity 16 against a gap of 1.5 samples, kept plus dropped must equal the uncapped count and every kept onset must sit at the same sample and frac as in the uncapped run. Jitter must average the nominal within 2e-3 with a floor of 0.1 × nominal; `rescheduleNext` must fire at the next sample when the new gap has passed and at last + new otherwise.
- **P1 to P6, pool.** Steal-free contributions must be bitwise unscaled. A stolen grain must start its fade at exactly 1, fall by at most 1/240 per sample at 48 kHz and retire after 240 or 241 samples. The built-in control: a victim never rendered after the steal is a hard cut, which the check scores as a step of 1 and fails. The progress victim, spare reuse, refusal and `liveWeight` each have a check.
- **B1 to B8, reader.** Unity DC per phase, level alignment, stopbands, block-split invariance, no allocation (global `operator new` is counted), snapshot reads equal to live reads, read margins and level / set choice; [the band-limited reader doc](band-limited-grain-reader-mipmap-polyphase.md) describes them.

### Per-plugin migration

When a plugin replaces its own copy of a part with the module's, the gate is an **old-vs-new null**: the build before and the build after render the same seeded configurations at several block sizes (7 to 512 and variable), and every output pair must be bit-identical. Exact equality is the threshold; there is no tolerance.

Two controls keep the null from passing vacuously:

- **Seed liveness.** In every randomised configuration the three seeds must render pairwise distinct. If they did not, a changed draw would null against itself and prove nothing.
- **Signal present.** Every compared render must carry signal at a stated RMS level, so silent pairs cannot count as matches.

A third check confirms which header the new build compiled: the build's dependency list (`ninja -t deps` or the compiler's `-H` include trace) must show the module path, not a stale local file of the same name. The window tables moved under the same rule, gated by the donor plugin's render-harness digest before and after the move.

A copy whose output is meant to differ cannot pass this gate, by construction: an RNG with another key chain changes every draw. Moving such a copy is a sound change and needs its own review.

## Adoption

Consumers are the plugins whose `CMakeLists.txt` calls `ouaricon_add_module (<target> grain-engine)` at the pin. Each include of a module header's file name was resolved from the including file's directory, then `Source/`, then the module path; only includes that reach the module are listed.

| Plugin | Version at pin | Headers included | Stays plugin-local (why) | Module version linked |
|---|---|---|---|---|
| O-Freeze | 2.9.2 | `CounterRng.h` (`plugins/O-Freeze/Source/PluginProcessor.h`, `plugins/O-Freeze/Source/SpectralFreeze.cpp`) | onset clock and grain slots inline in `plugins/O-Freeze/Source/PluginProcessor.cpp` (`onsetFrac`, `findFreeGrainSlot`): the module's scheduler and pool were packaged from this code, and only the RNG has been swapped for the module copy | 1.1.0 |
| O-GrainScatter | 3.6.0 | `BandlimitedReader.h` (`plugins/O-GrainScatter/Source/dsp/DelayBuffer.h`: `MipRing<3>`, `MipSnapshot`, `SincBank`, `latchLevel`); `CounterRng.h` with `Draw` (`plugins/O-GrainScatter/Source/dsp/GrainScatterRng.h`) | `GrainScheduler` and `GrainPool` in `Source/dsp` are different classes of the same name (sync repeats and spawn requests; a 64-voice pool with spatial and freeze fields), global namespace; the stream and slot enums stay in `GrainScatterRng.h` | 1.1.0 |
| O-Granulator | 1.2.0 | `BandlimitedReader.h` (`MipRing<2>`, `SincBank`, `latchLevel`); `CounterRng.h` (`Draw`); `GrainPool.h` (128 live, 16 fade); `GrainScheduler.h`; `WindowLut.h` | the engine around them: a stream scheduler wrapping one module scheduler per stream with a plugin-local tempo-grid clock (`plugins/O-Granulator/Source/dsp/StreamScheduler.h`), the spawner, and a window morph bank built on `WindowLut` | 1.1.0 |
| O-GranulatorInstrument | 1.3.2 | `BandlimitedReader.h` (`MipRing<4>`, `SincBank`, `latchLevel`, `blr::besselI0`, `blr::dot16`); `CounterRng.h` (`Draw`); `GrainPool.h` (256 live, 32 fade); `GrainScheduler.h` (one per stream); `WindowLut.h` | `MipTape<L>` (`plugins/O-GranulatorInstrument/Source/dsp/MipTape.h`): a positional, writable sibling of the module ring with a private copy of the half-band, because the module ring is circular and append-only; parent files adapted under `Source/dsp/forked` | 1.1.0 |
| O-Polystutter | 1.19.1 | `BandlimitedReader.h` (`plugins/O-Polystutter/Source/DSP/RepeatLane.h`: `MipRing<2>`, `SincBank`, `latchLevel`) | `Source/DSP/CounterRng.h`, global namespace, a four-key hash (seed, stream, index, slot) that gives different values; moving to the module's would change the sound | 1.1.0 |
| O-ReverseDelay | 1.22.4 | `WindowLut.h` (`plugins/O-ReverseDelay/Source/PluginProcessor.h`) | `Source/dsp/GrainScheduler.h`, an integer per-sample countdown, and the `GrainPool` in `Source/dsp/ReverseGrain.h`, which refuses when full; the module took their drop-without-shift and refuse contracts but has fractional timing | 1.1.0 |
| O-TextureForge | 1.8.1 | `BandlimitedReader.h` (`plugins/O-TextureForge/Source/dsp/SharedCorpus.h`: `MipRing<6>`, `SincBank`, `latchLevel`); `CounterRng.h` (`plugins/O-TextureForge/Source/dsp/GrainScheduler.h`) | its own `GrainScheduler` (descriptor-search grain scheduling, `Source/dsp/GrainScheduler.h`) and `GrainPool` (`Source/dsp/GrainVoice.h`), global namespace, per the CMake comment | 1.1.0 |
| O-simpleGrain | 2.0.1 | `BandlimitedReader.h` (`plugins/O-simpleGrain/Source/dsp/GrainSource.h`: `MipRing<6>`, `MipSnapshot`, `SincBank`, `latchLevel`); `CounterRng.h` (`plugins/O-simpleGrain/Source/GrainVoice.h`) | `WindowLuts` in `Source/dsp/WindowLuts.h`, a different shape set whose Gaussian keeps its end pedestal; its own fade-slot pool in `Source/GrainVoice.h` | 1.1.0 |

One non-consumer includes a module header's name: O-Tapestop's transport includes `WindowLut.h`, which resolves to its own Hann-only reduction in `plugins/O-Tapestop/Source/dsp/WindowLut.h`; its `CMakeLists.txt` does not link the module.

## Key numbers

| Quantity | Value | Conditions | Source | Kind |
|---|---|---|---|---|
| Plugins linking the module | 8 | `CMakeLists.txt` grep at the pin; includes resolved per plugin | cmake rows; shipped code rows | derived |
| Module test checks | 38 (23 + 15 reader checks) | standalone console, exit 0 iff all pass | module manifest changelog; module test | derived |
| `uniform` resolution | 24 bits, step 2⁻²⁴ | [0, 1), exact in float | shipped code, grep `>> 40) * (1.0f / 16777216.0f)` | derived |
| RNG golden keys | 10 of 10 match the replaced copies | hash, `uniformInt` (n 1000), `uniform` | module test R1 | measured as built |
| `uniform` mean | 0.5 within 1e-3 | 10⁶ draws, seed 42 | module test R3 | measured as built |
| Scheduler grid drift | below 1e-6 samples | interval 137.37, 30 s at 48 kHz, block 512 | module test S1 | measured as built |
| Scheduler block-size invariance | bit-identical onset stream | jittered gap 211.7, blocks 1 / 7 / 64 / 333 / 512 / 4096 / 16384 | module test S2 | measured as built |
| Minimum gap | 1 sample | at most one onset per sample | shipped code, grep `kMinInterval = 1.0` | derived |
| Jitter floor and rate cap | 0.1 × nominal; 10 × nominal rate | amount 1, maximum deviation 0.9 | module test S4; shipped code, grep `float maxDeviation = 0.9f` | measured as built |
| Steal fade | 5 ms linear; max step 1/240 against 1 for a hard cut | 48 kHz, 240-sample fade | module test P2; shipped code, grep `kDefaultFadeMs = 5.0` | measured as built |
| Default spare slots | 8 | `NumFade` template default | shipped code, grep `int NumFade = 8` | derived |
| Window table size | 2048 points | default constructor argument | shipped code, grep `explicit WindowLut (int lutSize = 2048)` | derived |
| Tukey α grid | 100 steps, 0.01 to 1.00 | every reachable α lands on the grid | shipped code, grep `kNumTaperSteps = 100` | derived |
| Tukey remap error | 2.4e-6 (−112.5 dB); 4.2e-7 at α 1 | against a table built from cos, worst near φ 0.999 | shipped code comment, grep `to 2.4e-6` | measured as built |
| Hann and Triangular moments | μ₁ 1/2, μ₂ 3/8; μ₁ 1/2, μ₂ 1/3 | within 1/2048 | module test W3 | measured as built |
| Tilt peak range | 0.05 to 0.95 | shortest half 5 % of the grain | shipped code, grep `kMinPeakPos = 0.05f` | derived |
| RNG migration nulls | 72 to 216 render pairs per plugin, all bit-identical | four consumers; blocks 7 to 512 and variable; 3 seeds | changelog rows (old-vs-new null entries) | measured as built |
| Window-table move | 50 of 50 digests bit-identical | donor render harness, before and after | module manifest changelog, grep `--digest 50/50` | measured as built |
| Reader margins per level | 9 / 80 / 222 / 506 samples | level-0 samples behind the head | module test B7 | measured as built |

## Pitfalls

- **A same-named local header is not the module.** A quoted include searches the including file's directory first, so a plugin-local `GrainScheduler.h`, `GrainPool.h`, `CounterRng.h` or `WindowLut.h` wins over the module's. The local classes sit in the global namespace and the module's in `ouaricon::grain`, so both compile and nothing warns. Count adoption from resolved includes and the build's dependency list, never from file names. A test harness that adds the module path should add it after the plugin's own (`-idirafter`) so the module cannot shadow a local header.
- **Adoption lists drift.** Metadata lists of who uses the module lag the build files; count consumers from the `CMakeLists.txt` link line.
- **RNG copies with another key chain are not interchangeable.** Swapping one in changes every random value. Run the golden-key check before any move; if it fails, the move is a sound change.
- **A sequential generator in the interval callback** breaks block-size invariance: the jitter then depends on how many onsets earlier blocks drew. Key it on the onset index.
- **Steal without fade** cuts a live envelope, often near its peak: a step of up to 1 against at most 1/240 per sample with the fade. The fade advances only when `fade.next()` runs, so a renderer that skips it on some samples stretches the fade, and one that calls it twice halves it.
- **Dropping the fraction drifts the grid.** Rounding a 137.37-sample gap to 137 moves the hundredth onset 37 samples early; starting each window at phase 0 instead of `frac` adds up to one sample of start jitter, audible at high densities.
- **Trusting a capacity bound.** Onsets beyond the array are dropped, never deferred; read `dropped` and report it.
- **Closed-form normalisation.** A shape or tilt norm taken from the continuous formula drifts from the table the loop reads; use the moments `WindowLut` integrates.
- **Building `WindowLut` in `prepareToPlay`.** The constructor allocates its tables and integrates 100 Tukey grids; construct it once with the processor.
- **Dividing a density normaliser by `countActive()`.** Fading grains then count at full weight; divide by `liveWeight()`.

## As Built

Verified 2026-11-19 at `0c90353905f2`.

grain-engine is 1.1.0 in `modules/synthesis/grain-engine/module.yaml`; modules ship inside plugins and carry no release tag. Its 1.0.0 release added the counter RNG, scheduler, pool and window tables, and 1.1.0 added the band-limited reader without touching them.

O-Freeze is 2.9.2 in `plugins/O-Freeze/CMakeLists.txt`; the newest release tag is `O-Freeze-v2.5.0`, so 2.9.2 is installed, not published.
O-GrainScatter is 3.6.0 in `plugins/O-GrainScatter/CMakeLists.txt`; the newest release tag is `O-GrainScatter-v3.0.1`, so 3.6.0 is installed, not published.
O-Granulator is 1.2.0 in `plugins/O-Granulator/CMakeLists.txt`; there is no release tag, so 1.2.0 is installed, not published.
O-GranulatorInstrument is 1.3.2 in `plugins/O-GranulatorInstrument/CMakeLists.txt`; there is no release tag, so 1.3.2 is installed, not published.
O-Polystutter is 1.19.1 in `plugins/O-Polystutter/CMakeLists.txt`; the newest release tag is `O-Polystutter-v1.15.0`, so 1.19.1 is installed, not published.
O-ReverseDelay is 1.22.4 in `plugins/O-ReverseDelay/CMakeLists.txt`; the newest release tag is `O-ReverseDelay-v1.22.2`, so 1.22.4 is installed, not published.
O-TextureForge is 1.8.1 in `plugins/O-TextureForge/CMakeLists.txt`; there is no release tag, so 1.8.1 is installed, not published.
O-simpleGrain is 2.0.1 in `plugins/O-simpleGrain/CMakeLists.txt`; the newest release tag is `O-simpleGrain-v1.5.6`, so 2.0.1 is installed, not published.

| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |
|---|---|---|---|---|---|
| Counter RNG and `Draw` | shipped | grain-engine 1.0.0 | none | `modules/synthesis/grain-engine/cpp/CounterRng.h` (grep `struct Draw`) | none |
| Fractional scheduler, drop without shift | shipped | grain-engine 1.0.0 | none | `modules/synthesis/grain-engine/cpp/GrainScheduler.h` (grep `Re-arm BEFORE the capacity test`) | none |
| Fade-on-steal pool, refuse-on-full | shipped | grain-engine 1.0.0 | none | `modules/synthesis/grain-engine/cpp/GrainPool.h` (grep `Grain* tryObtain() noexcept`) | none |
| Window tables, moments, norms | shipped | grain-engine 1.0.0 | none | `modules/synthesis/grain-engine/cpp/WindowLut.h` (grep `Moments getMoments`) | none |
| Band-limited reader | shipped | grain-engine 1.1.0 | summary only here | `modules/synthesis/grain-engine/cpp/BandlimitedReader.h` (grep `class SincBank`) | none |
| Module test console | shipped | grain-engine 1.1.0 | none | `modules/synthesis/grain-engine/tests/grain_engine_tests.cpp` (grep `void testPool()`) | none |
| RNG moved onto the module (O-Freeze 2.9.2, O-GrainScatter 3.5.1, O-TextureForge 1.8.1, O-simpleGrain 2.0.1) | shipped as written | per plugin | none | `plugins/O-Freeze/CHANGELOG.md` (grep `is the grain-engine module copy`) | none |
| Window tables moved out of O-ReverseDelay | shipped | grain-engine 1.0.0 | the plugin's CHANGELOG has no entry for the move; the digest gate is recorded in the module manifest | `plugins/O-ReverseDelay/CMakeLists.txt` (grep `grain-engine: WindowLut`) | none |
| Module scheduler and pool in O-Freeze, O-GrainScatter, O-TextureForge, O-simpleGrain, O-ReverseDelay | not built | n/a | each keeps its own classes (Adoption) | `plugins/O-Freeze/Source/PluginProcessor.cpp` (grep `findFreeGrainSlot() noexcept`) | none |
| Module RNG in O-Polystutter | not built | n/a | its four-key hash is kept; moving would change its sound | `plugins/O-Polystutter/Source/DSP/CounterRng.h` (grep `inline uint64_t hash (uint64_t seed, uint64_t stream`) | none |
| Adoption metadata | shipped differently | grain-engine 1.1.0 | the manifest's `used_by` names five plugins at older versions; the build files link eight | `modules/synthesis/grain-engine/module.yaml` (grep `used_by:`) | `used_by` lags the build files; the suite registry also lists a non-consumer |
