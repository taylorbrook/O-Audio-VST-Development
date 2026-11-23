---
title: "Band-limited grain reader: half-band mip ring and polyphase sinc bank"
created: 2026-11-19
last_verified: 2026-11-19
juce_version: "8.0.15"
summary: "Read a pitched grain from the octave level latched at spawn (floor of log2 of its rate) through a unity-DC 16-tap sinc set chosen from the residual rate; as built, every audible alias of a stereo grain at +12 to +36 semitones sits at or below -80.8 dB (44.1 kHz), against 0 dB for the 4-point polynomial reader it replaced."
domain: dsp
type: algorithm
keywords: [granular, anti-aliasing, mipmap, half-band, polyphase, windowed-sinc, kaiser, pitch-shift, resampling, freeze, read-guard]
stages: [2]
agents: [dsp, research]
status: current
plugins: [O-GrainScatter]
promoted_from: plugins/O-GrainScatter/.planning/improvements/band-limited-reader/RESEARCH.md@0c90353905f2
---

# Band-limited grain reader: half-band mip ring and polyphase sinc bank

The reader lets a grain read a delay ring or a frozen snapshot at any rate up to 8x and back without folding content above the output Nyquist into the audible band.

- Keep the ring at 1/2, 1/4 and 1/8 rate as well, built on the write path by a causal linear-phase half-band, and map every level to level-0 time through its accumulated group delay.
- Latch the octave level once, at spawn, from the grain's base rate: level = clamp(floor(log2 rate), 0, 3). Never switch levels inside a grain.
- Pick the sinc set from the residual rate on the latched level; a Doppler swing moves between sets, never between levels.
- Normalise every stored kernel row to sum exactly 1 in double before storing it as float; a lerp of two unity rows stays unity.
- Clamp every read to the level's settled history, margin(level) = 9 / 80 / 222 / 506 samples behind the head, inside the reader itself.
- Split read positions into an exact integer and a fraction before any division, so a snapshot read equals the live read at the same time, bit for bit.

## Sources

| Path | Role |
|---|---|
| `plugins/O-GrainScatter/.planning/improvements/band-limited-reader/RESEARCH.md` | research (primary) |
| `plugins/O-GrainScatter/.planning/improvements/band-limited-reader/SUMMARY.md` | summary |
| `plugins/O-GrainScatter/.planning/improvements/band-limited-reader/VERIFICATION.md` | verification |
| `plugins/O-GrainScatter/.planning/improvements/band-limited-reader/research-scripts/run2.py` | prototype script |
| `plugins/O-GrainScatter/.planning/improvements/band-limited-reader/research-scripts/run3.py` | prototype script |
| `plugins/O-GrainScatter/.planning/improvements/band-limited-reader/research-scripts/hb2.py` | prototype script |
| `plugins/O-GrainScatter/.planning/improvements/band-limited-reader/research-scripts/align.py` | prototype script |
| `plugins/O-GrainScatter/.planning/improvements/band-limited-reader/research-scripts/phase.py` | prototype script |
| `plugins/O-GrainScatter/.planning/improvements/band-limited-reader/research-scripts/emit_constants.py` | prototype script |
| `modules/synthesis/grain-engine/cpp/BandlimitedReader.h` | module header |
| `modules/synthesis/grain-engine/tests/grain_engine_tests.cpp` | module test |
| `plugins/O-GrainScatter/Source/dsp/DelayBuffer.h` | shipped code |
| `plugins/O-GrainScatter/Source/dsp/GrainPool.h` | shipped code |
| `plugins/O-GrainScatter/Source/dsp/FreezeManager.h` | shipped code |
| `plugins/O-GrainScatter/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-GrainScatter/tests/alias-gate/main.cpp` | shipped code (test) |
| `plugins/O-GrainScatter/CHANGELOG.md` | changelog |
| `plugins/O-GrainScatter/CMakeLists.txt` | cmake |

All paths read at `0c90353905f2`.

## Problem

A grain read at rate r > 1 from a ring sampled at fs resamples it down: everything between fs/(2r) and fs/2 in the source folds back below the output Nyquist. A short polynomial interpolator does not filter that band. The reader it replaced, a 4-point Lagrange read, measured in the prototype:

| Worst audible spurious, source content in the audible band | r = 1.06 | 1.5 | 2 | 4 | 8 |
|---|---|---|---|---|---|
| 44.1 kHz | −10 dB | −2 dB | −1 dB | 0 dB | 0 dB |
| 48 kHz | −12 dB | −3 dB | −1 dB | 0 dB | 0 dB |

From one octave up the aliases come out at full level, and the same interpolator's −1 dB passband, averaged over fractions, ends at 12.4 kHz (44.1 kHz) / 13.5 kHz (48 kHz). A direct sinc at rate r needs about 2·N·r taps for N zero crossings (256 taps at r = 8), which is not viable per grain. Decimated octave copies cut the residual rate below 2 (below 4 under Doppler), where a 16-tap kernel is enough. Background on interpolator choices: [granular-synthesis-state-of-the-art](granular-synthesis-state-of-the-art.md); the mipmap proposal this realises: [granular-synthesis-2026-update](granular-synthesis-2026-update.md). The suite's two sample voices still read through unfiltered 4-tap kernels; [sampler-beatmaker-design](sampler-beatmaker-design.md) records those reads and the float-playhead precision contract.

## Algorithm

Notation: r is the grain's base rate (source samples per output sample), ℓ its latched level, m the per-sample rate modulation (Doppler; 1 without it), r′ = r·m / 2^ℓ the residual rate on level ℓ, and p₀ a time in level-0 samples.

### The mip ring

Level ℓ + 1 is level ℓ through a 127-tap Kaiser half-band, decimated 2:1, computed on the write path for every pushed sample.

- **Spec.** The decimation junk band must land above 20 kHz whenever a level is read at r′ ≥ 1, so the transition is 0.25 ± δ with δ = (0.5 − 20/fs) / 2; 44.1 kHz is the strictest case, δ = 0.0232.
- **Design as built.** Kaiser β 9.2, centre tap exactly 0.5, even offsets exactly 0, the 32 odd taps rescaled to sum to 0.5, so DC is exactly 1 and Nyquist exactly 0. Stopband −92.0 dB from 0.2732. β was raised during the build: with the centre pinned, the rounder prototype β fell 0.05 dB short of −90 dB.
- **Tap count.** In the prototype a Kaiser half-band reached −58 / −74 / −107 dB at 79 / 103 / 151 taps (44.1 kHz); 127 taps is the first length in that series to reach the −90 dB target, with a group delay of 63 parent samples.
- **Causal and block-size invariant.** Level ℓ + 1 takes a sample whenever level ℓ's absolute index is odd; the half-band history is written twice so the 32 folded pairs are contiguous, and accumulation runs in double. The stored levels are a pure function of the input sequence.
- **Cost.** 32 multiplies per level output, so about 32·(1/2 + 1/4 + 1/8) = 28 multiply-adds per input sample per channel for three levels.
- **Contiguous reads.** Each level ring carries a 16-sample guard written twice, so a 16-tap window never wraps and no tap needs a modulo.
- **Memory.** The three levels add 0.875x the ring: a 12 s stereo float ring at 192 kHz grows from 18.4 MB to 34.6 MB. Allocate it all in prepare; clearing zeroes without resizing.

### Group-delay mapping

Level ℓ lags level 0 by D(ℓ) = 63·(2^ℓ − 1) level-0 samples (63 / 189 / 441). A level-ℓ read for level-0 time p₀ uses p_ℓ = (p₀ + D(ℓ) − (2^ℓ − 1)) / 2^ℓ, so a grain sees the same instant on every level. The offset D(ℓ) − (2^ℓ − 1) is 62 / 186 / 434, which 2^ℓ does not divide for ℓ ≥ 2; the shipped code therefore maps an integer time and a fraction separately and never forms a per-level double origin.

Excerpt at `0c90353905f2` (Sources: module header; grep `static Pos levelPos`):

```cpp
    /** A level position: integer level index + fraction in [0, 1). */
    struct Pos { std::int64_t index; double frac; };

    /** Level-l position of absolute level-0 time t + phi (phi in [0, 1)), exactly. */
    static Pos levelPos (int level, std::int64_t t, double phi) noexcept
    {
        const std::int64_t q = t + delayOf (level) - ((1 << level) - 1);
        const std::int64_t mask = (std::int64_t (1) << level) - 1;
        return { q >> level, (static_cast<double> (q & mask) + phi) / static_cast<double> (1 << level) };
    }
```

Because t is an absolute 64-bit write count and only the fraction is a double, read precision depends on the delay alone, never on how long the ring has run.

### Level latch and sinc set

- **Latch at spawn.** ℓ = clamp(⌊log₂ r⌋, 0, 3), from the base rate including any fixed detune. Rates below 2 and NaN give level 0, so pitched-down grains read level 0 through S0. The level never changes inside a grain, so nothing switches source mid-grain.
- **Set from the residual rate.** The set is the first whose upper edge is ≥ r′: S0 for r′ ≤ 1, S1–S6 with edges 2^(k/6) for k = 1..6, S7 above 2. The choice is a branch-free count of edges below r′. A path with a constant rate picks the set once at spawn; a Doppler path re-picks it per sample from r·m.
- **Why sets, not levels, follow Doppler.** Adjacent set edges differ by at most 2^(1/6), and every row has unity DC, so a set change is a small high-frequency change with no level change; a level change would swap the source mid-grain.

### The sinc bank

8 sets × 257 phases × 16 taps of Kaiser-windowed sinc, 128 KB of float in static storage.

- **Kernel.** A read at i₀ + f uses taps i₀ − 7 … i₀ + 8: 7 older, 8 newer (hence the 8-sample look-ahead in the margins below). Rows are 256 phases plus a lerp end row; the kernel for f is the lerp of the two neighbouring rows. With 256 phases the prototype's worst lerped-kernel error was −98 dB.
- **Unity DC.** Each row is normalised to sum 1 in double and then stored as float.
- **Fixed design.** Every set is designed at the 44.1 kHz point (a 20 kHz audible band, the strictest case) to maximise the output −1 dB passband with every audible spurious component at or below −60 dB at the set's upper edge, so the tables do not depend on the sample rate and prepare does no design work.
- **Decimated-level coverage.** Sets S1–S7 also reject the 10–11 kHz band of a decimated level, which sits in the half-band's transition band. Without it S1 leaves a −19 dB alias at 19.4–20 kHz from +12 st up; covering it costs S1 2.3 kHz of passband.
- **Mono reads.** A mono read sums the two channels' taps first and convolves once (16 multiply-adds, not 32); the reader is linear, so this equals averaging two stereo reads up to float rounding.

| Set | Upper edge r′ | Cutoff (cycles per level sample) | Kaiser β |
|---|---|---|---|
| S0 | 1 | 0.4276 | 6 |
| S1 | 2^(1/6) = 1.122 | 0.3770 | 5.5 |
| S2 | 2^(2/6) = 1.260 | 0.3159 | 6 |
| S3 | 2^(3/6) = 1.414 | 0.2683 | 6 |
| S4 | 2^(4/6) = 1.587 | 0.2289 | 5.75 |
| S5 | 2^(5/6) = 1.782 | 0.1887 | 6 |
| S6 | 2 | 0.1542 | 6 |
| S7 | 4 (designed at 2^1.5 = 2.83) | 0.0664 | 6.5 |

### 16 taps against 24

With 16 taps the output passband swings inside each octave of pitch: wide just above an octave boundary (r′ → 1), narrow just below the next (r′ → 2). As built, the −1 dB point is 16.2 kHz at 0 / +12 / +24 / +36 st and 8.3 kHz at +11.9 st (44.1 kHz), so +11.9 st is duller than +12.1 st. In the prototype, 24 taps raise the worst case to 13.5 kHz and 32 taps to 15.9 kHz (44.1 kHz), at about +50 % and 2x reader CPU. A listening check across +11 to +13 st accepted the 16-tap step. Moving to 24 taps is not a one-line change: the back and ahead tap counts, the read margins and every set design follow the tap count.

### Read guard

A level-ℓ read needs level samples up to p_ℓ + 8, and those exist only margin(ℓ) = D(ℓ) + 8·2^ℓ + 1 level-0 samples behind the head: 9 / 80 / 222 / 506. The reader clamps the delay to that margin itself.

Excerpt at `0c90353905f2` (Sources: module header; grep `delay = std::max (delay`):

```cpp
    std::int64_t locateStart (int level, double delay, int set, float* k) const noexcept
    {
        delay = std::max (delay, static_cast<double> (margin (level)));
        const double dI = std::floor (delay);
        const double df = delay - dI;
        std::int64_t t = count[0] - static_cast<std::int64_t> (dI);
        double phi = 0.0;
        if (df > 0.0) { t -= 1; phi = 1.0 - df; }
        const Pos p = levelPos (level, t, phi);
        bank->kernel (set, p.frac, k);
        return wrap (level, p.index - blr::kTapsBack);
    }
```

One margin source drives three things: the spawn pre-roll, the read-head floor used by the density estimate, and this clamp. The clamp is needed because a spawn guard computed from the base rate cannot see Doppler: a grain spawned at the floor and advanced at up to twice its rate steps past the head and, without the clamp, wraps to the oldest audio in the ring. The clamp costs one max per read and changes no grain that respects the guard. Grains pinned to the floor sit about 11 ms further back at +36 st than under the old reader's 4-sample margin, and 5 samples further back at unity.

### The freeze snapshot

- **Copy every level, do not rebuild.** The live levels already carry continuous filter history; rebuilding the levels from level 0 at capture gives edge transients and costs audio-thread CPU.
- **End at margin(3).** At capture, level ℓ has not yet received the newest D(ℓ) + 8·2^ℓ samples. Every level, level 0 included, ends 506 samples behind the head, so all levels are settled and agree; the held audio ends about 10 ms before the engage at 48 kHz.
- **Kernel room.** Each level keeps 8 level samples before the start and 8 after the end, so a read anywhere in the loop never clamps; positions outside the stored span clamp to it.
- **Same coordinates as live.** A snapshot position b becomes absolute level-0 time origin + ⌊b⌋ plus the fraction b − ⌊b⌋, mapped through the same integer-and-fraction function as a live read. Snapshot reads are bit-identical to live reads at the same absolute time.
- **Seam.** The loop crossfade blends reads at b and b − loop length; the reader is linear, so blending two reads equals reading the blend.
- **Size.** A snapshot slot holds 1.875x the samples of a level-0-only slot.

### Mip settle span after an in-place write

The ring in the module only appends. A consumer that rewrites level-0 frames in place (overdub, record into a tape) must re-derive the children those frames feed. A level-ℓ child depends on 127 parent samples, the newest being its own odd parent index, so the stale span after the last written frame is 126·(2^L − 1) level-0 frames: 882 at L = 3 and 1890 at L = 4. That is longer than margin(L), 506 or 1074, which bounds the read reach, not the dependency chain; settling only to the read margin leaves the deepest level stale (memory: `pattern_mip_settle_span_is_dependency_not_read_margin`).

## Key numbers

| Quantity | Value | Conditions | Source | Kind |
|---|---|---|---|---|
| Half-band stopband | −92.0 dB | 127 taps, Kaiser β 9.2, from 0.25 + 0.0232 (the 44.1 kHz point) | VERIFICATION R1 B3; shipped code, grep `kHalfbandOdd` | measured as built |
| Accumulated group delay D(ℓ), ℓ = 1 / 2 / 3 | 63 / 189 / 441 samples | level-0 samples | shipped code, grep `static constexpr int delayOf` | derived |
| Read margin per level 0 / 1 / 2 / 3 | 9 / 80 / 222 / 506 samples | level-0 samples behind the write head; tight | module test B7; shipped code, grep `static constexpr int margin` | measured as built |
| Level alignment, levels 1 / 2 / 3 against level 0 | +0.0001 / −0.0005 / +0.0031 samples | Gaussian transient, bound 0.05 | VERIFICATION R1 B2 | measured as built |
| Worst row sum error | 5.1e-08 stored, 9.3e-08 lerped | every phase of every set, bound 1e-6 | VERIFICATION R1 B1 | measured as built |
| Driven stopbands S0–S6 | −60.6 to −94.4 dB | each set at its upper edge, tones 20 Hz–20 kHz, 44.1 kHz | VERIFICATION R1 B3 | measured as built |
| S7 driven stopband | −62.4 dB at r′ 2.83, −25.6 dB at r′ 3.99 | report only | VERIFICATION R1 B3 | measured as built |
| Worst audible alias, stereo +12 / +24 / +36 st | −95.8 / −95.9 / −80.8 dB (old reader 0.0 dB) | 44.1 kHz, worst of 36 tones and an out-of-band sweep | VERIFICATION R2; CHANGELOG, grep `Total audible spurious power` | measured as built |
| Worst audible alias, spatial +36 st, Doppler 1.4 | −63.5 dB (old reader 0.0 dB) | 44.1 kHz, mono path, Doppler forced | VERIFICATION R2 | measured as built |
| Frozen +36 st alias | −95.3 dB (old reader 0.0 dB) | 44.1 kHz, tones on whole loop cycles | VERIFICATION R3 | measured as built |
| Output −1 dB point, 0 / +12 / +24 / +36 st | 16.2 kHz (44.1 kHz) / 17.7 kHz (48 kHz) | 16 taps | SUMMARY §Technical Decisions Made | measured as built |
| Output −1 dB point, +11.9 st | 8.3 kHz (44.1 kHz) / 9.1 kHz (48 kHz) | 16 taps, r′ just below 2 | SUMMARY §Technical Decisions Made; §Deviations from Plan | measured as built |
| Reader CPU, 64 grains at +24 st | 871 ns/sample stereo (+83 %), 1234 ns/sample spatial (+61 %) | 48 kHz, against the old reader's 477 / 765 ns | SUMMARY §Technical Decisions Made | measured as built |
| Sinc bank size | 128 KB | 8 × 257 × 16 float | shipped code, grep `The shared bank (128 KB` | derived |
| Lerped-kernel error, 256 phases | −98 dB | worst over fractions | RESEARCH §5; `research-scripts/phase.py` | prototype |

## How it was verified

The gates are described, not re-run here.

- **Module tests (38 / 38).** Unity DC on every stored and lerped row (bound 1e-6); scaling one row by 1.001 must fail, and does. Level alignment on a Gaussian transient read on every level (bound 0.05 samples); removing the D(ℓ) term must fail, and is off by 62 samples. Half-band and S0–S6 stopbands driven at each set's edge (−60 dB); S7 reported. Block-split pushes give identical levels; push, read, capture, snapshot read and clear allocate nothing; snapshot reads equal live reads bit for bit at every level and set; margin(ℓ) keeps every tap settled and is tight; the latch and set choice match their formulas at every edge.
- **Alias gate.** Metric: total power below 20 kHz outside ±400 Hz of the wanted component, relative to an in-band reference tone, so it is never lower than the worst single alias. Stimulus: 36 tones from 50 Hz to 20 kHz and an out-of-band sweep at +12 / +24 / +36 st on the stereo path, +36 st on the spatial path with Doppler forced to 1.0 and 1.4, frozen +36 st, and +24 st through the whole processor. Threshold −60 dB. The same driver built against the previous reader is the negative control and must fail the stereo, spatial and frozen rows; it reads 0.0 dB (−0.2 dB through the processor, against −117.0 dB as built). Doppler 2 rows are report only: −67.3 dB at r′ 2.00 and −38.5 dB at r′ 3.78.
- **Octave-boundary timing.** A transient read at rate 1.99 (level 0) and 2.01 (level 1); cross-correlation lag 0.000 samples (bound 0.05). The old reader has no levels and passes too, so the row's own positive control carries it: a deliberate 0.2-sample offset reads 0.197.
- **Position precision.** Reads on a ring whose head is past 2^21 at 192 kHz against the same reads on a fresh ring, on all four levels: −400 dB (bound −100 dB). A float read position must fail, and gives −47.9 dB. The earlier row compared against an analytic sine and so measured the interpolator, not position precision; it was re-referenced, not loosened.
- **Block size.** Every render row nulls bit-exact across 32, 512 and variable blocks, freeze included.
- **Level.** A row whose purpose is "gain is exactly 1 below one grain" was re-referenced to the same build with density compensation off: bit-identical; a 0.99 gain must fail and gives −40 dB. Unity-pitch level rows moved 0.5–0.7 dB because the sinc now removes white noise above about 20.5 kHz; all stay within ±1.5 dB.
- **CPU.** 64 grains at +24 st, 48 kHz; a verify re-measure gave 876 / 1224 ns, within run-to-run spread of the build figures, about 4–6 % of one core.
- **Listening.** Pitch swept across +11 to +13 st on bright material, freeze engaged and released at 0 / +24 / +36 st, and unity pitch compared with the old reader: all accepted.

## Pitfalls

- **Best-effort band.** A residual rate between 2.83 and 4 on a decimated level has no −60 dB guarantee: about −38 dB at +35 st with Doppler 2. It needs Doppler above 1.41 near the top of an octave; normal trajectory motion keeps Doppler within ±1 %, so only trajectory jumps reach it.
- **Low-Doppler imaging.** Doppler below about 0.9 on a grain at +12 st or higher drops r′ below 1 on a decimated level; S0 then passes the level's 10–11 kHz band, which holds the half-band's decimation junk, into the output at up to −30 dB. Same trigger: trajectory jumps.
- **Settle span is not the read margin.** After rewriting level-0 frames, settle 126·(2^L − 1) frames, not margin(L).
- **Snapshot reads need the exact split.** A per-level double origin cannot hold the 186 and 434 sample offsets exactly at levels 2 and 3, and snapshot reads then drift from live reads; map an integer time and a fraction, as live reads do.
- **Unity pitch changes too.** Every grain reads through the sinc, so unity-pitch output is no longer identical to a polynomial reader. Re-reference gates that nulled against the old build or an analytic signal; do not loosen them.
- **Timbre steps at octave boundaries.** With 16 taps the top end drops from about 16 kHz to about 8 kHz across each octave of pitch. If that matters, re-design for more taps (see above); a round-to-nearest latch would need a half-band about twice as long, because below r′ 1 its transition band becomes audible.
- **Build the bank off the audio thread.** The shared bank is a function-local static built on first use; call the ring's or snapshot's prepare before audio starts so the first read does not build it.
- **Engaging freeze too early.** With fewer than 506 samples in the ring the loop length is 0 and frozen grains are silent until the next engage.
- **Seam confounds a frozen alias row.** The equal-power seam crossfade adds about 3 dB on correlated audio with either reader; place test tones on whole loop cycles or away from the seam.

## As Built

Verified 2026-11-19 at `0c90353905f2`.

O-GrainScatter is 3.6.0 in `plugins/O-GrainScatter/CMakeLists.txt`; the newest release tag is `O-GrainScatter-v3.0.1`, so 3.6.0 is installed, not published. The reader shipped in grain-engine 1.1.0 (`version:` in `modules/synthesis/grain-engine/module.yaml`) and reached its first consumer in O-GrainScatter 3.3.0. Later entries left the reader unchanged: 3.4.0 added grain skip and window tilt, 3.5.0 [adaptive grain length](adaptive-grain-length-extrema-sampling.md) (frozen grains still read through the reader; the alias gate re-ran green with its negative control still failing), 3.5.1 moved the counter RNG to the module and 3.6.0 moved pitch collections to a module. Other consumers of the reader are covered in [the grain-engine as-built doc](grain-engine-module-as-built.md).

| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |
|---|---|---|---|---|---|
| Module reader: mip ring, sinc bank, snapshot class | shipped | grain-engine 1.1.0 | none | `modules/synthesis/grain-engine/cpp/BandlimitedReader.h` (grep `class SincBank`) | none |
| Half-band cascade, β 9.2 | shipped differently | grain-engine 1.1.0 | β raised from the pre-build design to clear −90 dB with the centre pinned; this doc states the shipped value | `modules/synthesis/grain-engine/cpp/BandlimitedReader.h` (grep `127-tap Kaiser half-band (beta 9.2)`) | none |
| Sinc sets, decimated-level coverage, S7 at 2.83 | shipped differently | grain-engine 1.1.0 | S1–S7 also cover the 10–11 kHz band; S7 designed at r′ 2.83; top-of-octave passband 8.3 kHz, narrower than predicted | `modules/synthesis/grain-engine/cpp/BandlimitedReader.h` (grep `kSincSets[kNumSets]`) | none |
| Snapshot integer-and-fraction positions | shipped differently | grain-engine 1.1.0 | replaced per-level double origins; this doc states the shipped rule | `modules/synthesis/grain-engine/cpp/BandlimitedReader.h` (grep `Ring::levelPos (level, origin`) | none |
| Live ring in the first consumer | shipped as written | 3.3.0 | none | `plugins/O-GrainScatter/Source/dsp/DelayBuffer.h` (grep `ouaricon::grain::MipRing<3>`) | none |
| Level latch at spawn, set per sample on the Doppler path | shipped as written | 3.3.0 | none | `plugins/O-GrainScatter/Source/dsp/GrainPool.h` (grep `sincSetFor (advanceRate, v.level)`) | none |
| One margin for pre-roll, density floor and read clamp | shipped as written | 3.3.0 | none | `plugins/O-GrainScatter/Source/PluginProcessor.cpp` (grep `readMargin = DelayBuffer::margin`) | none |
| Freeze snapshot ending at margin(3) | shipped as written | 3.3.0 | none | `plugins/O-GrainScatter/Source/dsp/FreezeManager.h` (grep `kCaptureEndDelay = DelayBuffer::margin`) | none |
| Alias gate with the old-reader negative control | shipped | 3.3.0 | none | `plugins/O-GrainScatter/tests/alias-gate/main.cpp` (grep `verdict <= -60 dB audible spurious`) | none |
| Known limits | shipped | 3.3.0 | none | `plugins/O-GrainScatter/CHANGELOG.md` (grep `Known limits`) | best-effort band above r′ 2.83 and low-Doppler imaging, both documented, not fixed |
| 24-tap bank | not built | n/a | 16 taps kept after the listening check | `modules/synthesis/grain-engine/cpp/BandlimitedReader.h` (grep `inline constexpr int kTaps      = 16`) | none |
| In-place write and settle on the module ring | not built | n/a | the module ring only appends; a consumer that rewrites frames settles its own copy | `modules/synthesis/grain-engine/cpp/BandlimitedReader.h` (grep `void push (float inL, float inR)`) | none |
