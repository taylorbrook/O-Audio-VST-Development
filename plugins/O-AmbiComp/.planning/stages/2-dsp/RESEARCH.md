# Stage 2: DSP - Research

**Date:** 2026-12-08
**Scope:** the ten open questions in `CONTEXT.md`, plus what turned up while answering them.
**Method:** read of the Stage 1 sources, O-Comp, `ambi-core` and the pinned JUCE 8.0.15 source; seven numerical experiments (scripts in `research-numerics/`, Apple M4 Max, clang `-O3`, no fast-math). No plugin code was written and no host was run.

Tags: **[src]** read in source this session, **[num]** computed this session, **[inferred]** reasoned, not run.

---

## Summary

| # | Question | Answer |
|---|----------|--------|
| 1 | Floor at −120 dB: attack onset from silence | A fixed −120 dB floor delays every onset from silence by a constant **0.69 × attack time** against O-Comp (+6.9 ms at 10 ms, +69 ms at 100 ms). **Recommended instead:** a floating floor `min(−60, T − k/2)`. It gives 0 dB of reduction on silence at every setting and is identical to O-Comp whenever `T − k/2 ≥ −60`. Needs the user's confirmation (R1) |
| 2 | O-Comp port | Three functions, 53 lines, `PluginProcessor.cpp:687–739`, plus the envelope lines 588–594. Only `computeMakeupGainLinear` is APVTS-bound. O-Comp does not smooth threshold, ratio or knee; this plugin does |
| 3 | Harness structure | Split by included headers (O-Granulator pattern). Two render tiers: engine-level and processor-level. Faults and the gain tap live in the engine under `OAMBICOMP_TEST_FAULTS`. **G-NULL needs a unity fast path in the engine** (see section 3) |
| 4 | G-ROT floor | Measured 5e-8…1e-7 at orders 1, 3, 7 with 8–17 dB of compression and 4–18 dB of limiting. 1e-5 leaves a factor of 100 |
| 5 | `StateVariableTPTFilter` at Q = 64 | `processSample` is out of line and costs 2.0 % of a core at 64 channels. A hand-rolled loop over channels (sample-major scratch) costs 0.22 %. Use the hand-rolled loop from the start. `prepare` allocates; `reset` and `setCutoffFrequency` do not |
| 6 | Interpolator | Section C reproduces; D = 12 stands. Float tables cost 5e-8 relative. Plain dot-product loops are enough (0.87 % of a core for the whole limiter detector) |
| 7 | Sliding minimum and A/B chains | Ring sizes below. A warm-up of `Lmax` samples holds the ceiling (the minimum is `Lmax − D`). Two numerical corrections: the release recursion must run in deficit form, and `req` needs a lower clamp of 2⁻²⁰ |
| 8 | G-CLICK thresholds | Per-parameter table in section 8. Ratio must be smoothed as the slope `1 − 1/R`, or a 20 → 1 step reads 59×. Detector-side parameters cannot be gated on audio; they use the gain tap |
| 9 | G-CPU method | Back-to-back timing at user-interactive QoS, median of three, child process, Release. Prototype total: **1.2 % of a core** with everything on (gate: 5 %) |
| 10 | G-RT | `malloc_logger` hook, O-Contrabass form (`tests/rt-gate/main.cpp:55–100`), with the liveness probe and thread scope |

Seven items need adoption in the plan phase, one of them a user decision (see "Deviations").

---

## 1. Detector floor and onset from silence [num]

`floor.py`. Step from digital silence to a constant level, R = 3, time until 1 dB of reduction and until 90 % of the final reduction.

| Setting | Attack | −60 dB (O-Comp) | −120 dB fixed | `min(−60, T − k/2)` |
|---------|--------|-----------------|---------------|----------------------|
| T −18, k 6, step to 0 dB | 0.1 ms | 0.15 / 0.35 ms | 0.21 / 0.44 ms | 0.15 / 0.35 ms |
| | 10 ms | 12.8 / 35.1 ms | 19.7 / 42.0 ms | 12.8 / 35.1 ms |
| | 100 ms | 128 / 351 ms | 197 / 420 ms | 128 / 351 ms |
| T −40, k 6, step to 0 dB | 10 ms | 4.4 / 27.1 ms | 11.3 / 34.0 ms | 4.4 / 27.1 ms |
| | 100 ms | 44 / 271 ms | 113 / 340 ms | 44 / 271 ms |
| T −60, k 20, step to 0 dB | 10 ms | 0.02 / 23.0 ms | 6.6 / 30.0 ms | 1.2 / 24.6 ms |
| | 100 ms | 0.02 / 230 ms | 65.7 / 300 ms | 11.7 / 246 ms |

- The envelope is smoothed in dB, so starting 60 dB lower adds `τ·ln 2 = 0.69 τ` before the knee is reached, whatever the level. At 0.1 ms it is 3 samples. At 10 ms it is 6.9 ms of extra unattenuated transient; at 100 ms it is 69 ms. The last two are audible as a louder first hit after every gap, and they are a difference from O-Comp that the user did not ask for.
- The same asymmetry applies on the way down: when the input drops to digital silence the envelope target is −120 dB, so the reduction lets go faster than O-Comp's.
- Both effects appear only when the input is below −60 dB (gaps between regions, playback start). Programme material above −60 dB behaves identically under all three laws.

**Floating floor.** `L_dB = max(20·log10(level), min(−60, T − k/2))`, using the smoothed T and k of that sample. Envelope reset value = the same expression.

- Silence reads `x = −k/2` at worst, where the knee formula gives exactly 0. Reduction on silence at T −60, k 20, R 20: O-Comp floor 2.375 dB, fixed −120 dB 0, floating 0.
- The static curve is exact at every level and every T down to −60 dB (G-GAIN's requirement), because any level below the knee start reads 0 dB of reduction whatever the floor reports.
- Identical to O-Comp, sample for sample, whenever `T − k/2 ≥ −60`. That is every setting except T below −50 dB with a wide knee.

A clamp on the envelope *state* near the knee start (`T − k/2 − margin`, the option named in CONTEXT) was rejected: it shortens the attack on all material that sits more than `margin` below the knee, not only on silence. With a 6 dB margin the onset from a −50 dB passage drops from 0.87 τ to 0.25 τ.

---

## 2. O-Comp port [src]

| Source | Lines | Port |
|--------|-------|------|
| `calculateGainReduction(level, T, R, k)` | 687–715 | Pure function. Port verbatim, hard-knee guard `k ≤ 1e-6` included. One change: take the slope `s = 1 − 1/R` as the argument (section 8); `x − x/R` becomes `s·x`. At R = 1, s is exactly 0 and the result is exactly 0 |
| `updateCoefficients(attackMs, releaseMs, fs)` | 717–723 | `1 − exp(−1 / (ms·fs/1000))` in float. Writes two members; make it return a pair. Called once per chunk |
| `computeMakeupGainLinear()` | 725–739 | The only APVTS-bound one (four atomics). Becomes `makeupDb(outputGainDb, autoOn, T, R)`. The formula `−T·(1 − 1/R)·0.5` is kept |
| Envelope | 588–594 | `gainToDecibels(level, −60)`, then the branching one-pole in dB. Port with the floor of section 1 |

Differences that are not in the three functions:

- O-Comp reads threshold, ratio and knee **once per block, unsmoothed**. The contract smooths them per sample over 20 ms. The gain law is therefore called per sample with ramped arguments.
- O-Comp's detector is `max |x|` over two channels (peak). There is no RMS path to port; the 10 ms one-pole on `e` is new.
- O-Comp smooths the combined makeup `M` as a linear gain. Kept (contract).
- Metering in O-Comp floors at −60 dB. The meter floor here is separate from the detector floor (CONTEXT).

**Engine interface** (headless, plain C++ plus `juce_audio_basics` for `Decibels`):

```
struct Params { 19 plain fields, denormalised };          // filled by the adapter once per processBlock
void prepare (double fs, int maxBlock, int order);        // all allocation and FIR design here
void reset();
void process (const float* const* in, float* const* out, int Q, int n, const Params&);   // n <= maxBlock
struct Meters { float levelInDb, levelOutDb, compGrDb, limGrDb; };
```

The adapter keeps Stage 1's slicing loop and the channel-mismatch guard, and calls `process` per slice. `processBlockBypassed` calls the same path with `bypass` forced on.

---

## 3. Harness structure

### Files

`tests/render-harness/main.cpp` is 1396 lines with nine row groups. O-Granulator and O-GranulatorInstrument split theirs into headers included by `main.cpp` (`engine_gates_NN.h`), one translation unit, one binary [src]. Same here:

| File | Contents |
|------|----------|
| `main.cpp` | CLI, child dispatch, Stage 1 rows (unchanged) |
| `harness_common.h` | `row`, `gateRow`, `renderInChild`, file format, block-size sequences, `Channels` (moved out of `main.cpp`) |
| `stimuli.h` | S1–S6 from `AmbiTestKit.h`, seeded; the two-tone click stimulus (section 8) |
| `ref_models.h` | Double-precision references written from ARCHITECTURE.md, not from the engine: static curve, interpolator design, 16× reference |
| `gates_21.h`, `gates_22.h`, `gates_23.h` | One per phase and commit |

### Two render tiers

- **Processor tier** (through `AmbiCompProcessor`): G-NULL, G-SKEW, G-BLK, G-BUS, and one G-RT run. These cover the adapter: slicing, bypass entry points, parameter snapshot.
- **Engine tier** (the engine class directly, no JUCE processor): G-ROT, G-DIR, G-PROF, G-CAL, G-GAIN, G-CEIL, G-CLICK, G-CPU, and G-RT under automation. Parameters are a struct, so automation is exact and allocation-free.

The child protocol today is positional (`--render skew <order> <blockMode> <fault> <file>`). Stage 2 needs about fifteen settings per render. Replace the positional arguments with one job file (plain `key value` lines written by the parent into the scratch directory) and keep the binary result format. Add a second result stream for the gain tap.

### Faults and the gain tap

All under `OAMBICOMP_TEST_FAULTS`, in the engine:

| Fault | Where | Note |
|-------|-------|------|
| F1 | detector | Needs Q envelope states and a Q-channel gain scratch that exist only under the macro |
| F2, F4 | output | Move from `PluginProcessor::runDelay` into the engine's output stage. The Stage 1 rows keep passing through `setTestFault` on the processor, which forwards |
| F3 | output | × √(2n+1) per order, `AmbiWeights.h` `sn3dToN3d` |
| F5 | detector | `e = Σ_q x_q² / Q` (no (2n+1) weights); a plane wave reads s/√(N+1) |
| F6 | limiter detector | `pk = √e` at four phases |
| F7 (new) | smoothers | Every ramp length 0. The hard control for G-CLICK (section 8) |
| F8 (new) | SC filter | Corner clamp removed. Control for the 32 kHz row: at 18 kHz on 32 kHz the SVF has g = −5.03 and passes 1e30 in 264 samples [num] |

**Gain tap:** a `std::vector<float>*` that the engine appends `G_out` to per chunk when non-null. G-GAIN's bit test is then `out[q][i] == x_d[q][i] * tap[i]` recomputed in the harness as a float multiply and compared as bit patterns, for every q and i. F1 fails it. Dividing `y/x_d` is not a bit test.

### G-NULL needs a unity fast path [num]

The Stage 1 G-NULL input carries a denormal segment and a −0.0 segment and asserts that both come out (`main.cpp:263`, `1236`). Stage 1 passes because `AlignedDelay` only copies. Stage 2 multiplies by `G_out`, and under `ScopedNoDenormals` (FZ on arm64, DAZ on x86) a denormal times 1.0f is +0.0 (`fz.cpp`: `0x00000123 * 1.0f -> 0x00000000`; −0.0 survives).

**Rule:** while building `G_out` for a chunk, track whether every value is exactly 1.0f. If so, skip the multiply; the output is the delay's copy. This keeps Stage 1's row unchanged and also saves the multiply in bypass. The alternative, dropping denormals from the stimulus, weakens a passing gate.

### Exactness of the neutral path [src, num]

| Factor | Exactly 1.0f when | Note |
|--------|-------------------|------|
| `g_c` | R = 1 → s = 0 → gr = 0 → `pow(10, 0)` | Needs a finite envelope |
| `M` | makeup dB exactly 0 | `output_gain` after a state load is off zero by about 5e-7 dB (Stage 1 P2e), and `10^(5e-7/20)` is 1 + 6e-8, half an ulp from rounding up. **Snap in the adapter:** `round(v·10)/10`. The parameter has a 0.1 step, so this changes nothing else. Auto makeup at R = 1 is exactly 0 |
| `mix` | 100 % | Use `mix / 100.0f` (exact at 0 and 100), not `· 0.01f` |
| limiter | `a == 0`, or idle with `g_l == 1` | Idle exactness needs the two corrections of section 7 |
| bypass | `b == 0` | `1 + 0·(G − 1)` |

Range endpoints (ratio 1, mix 100) are exact after a state load because `snapToLegalValue` returns the start or end value itself. Only interior defaults are inexact, and `output_gain` is the only one that feeds a factor.

`1 + b·(G − 1)` with b = 1 is not bit-equal to G for G ≠ 1 (one rounding, relative 1e-7). It is the same scalar on every channel, so no gate is affected.

---

## 4. G-ROT reference path and floor [num]

`rot.py`. Float32 detector and gain path, compressor (Peak) plus a base-rate limiter on the per-order norm, burst noise, five transforms per case. The transform was a random orthogonal matrix per order block rather than a true SH rotation: the operator depends on the signal only through the `P_n`, so its rounding behaviour is the same, and the script needs no rotation code.

| Order | Stimulus | Comp GR | Limiter GR | `‖T(Rx) − R·T(x)‖_F / ‖T(x)‖_F` |
|-------|----------|---------|------------|----------------------------------|
| 1 | diffuse | 8.7 dB | 6.2 dB | 5.3e-8 |
| 1 | +12 dB | 16.7 dB | 18.3 dB | 4.9e-8 |
| 3 | diffuse | 8.4 dB | 6.1 dB | 5.5e-8 |
| 3 | +12 dB | 16.5 dB | 17.7 dB | 8.4e-8 |
| 7 | diffuse | 8.2 dB | 4.2 dB | 5.8e-8 |
| 7 | +12 dB | 16.2 dB | 16.7 dB | 9.5e-8 |

- **1e-5 has a margin of about 100.** The floor is set by the one rounding of `Rx` to float and the float multiply at the output, not by the order.
- Not modelled: the FIR interpolator and the SC filters. Both are linear and identical on every channel, so they add float rounding of the same size [inferred]. The first real run settles it.
- **Harness path:** x (float) → `ShRotation::apply<double>` → round to float once → child render → compare in double against `ShRotation::apply<double>` of the child render of x. The matrix is built once per rotation by `ShRotation::build`.
- The branch `L_dB > env` and the knee branches are continuous in their inputs, so a rounding-level difference between the two renders cannot flip the result by more than rounding. No gate threshold needs widening for branch flips.
- **G-DIR (a)** collinearity: skip frames whose input norm is below −120 dBFS. Under FTZ a component that underflows is flushed and the two vectors stop being collinear for a reason that is not a defect.

---

## 5. Sidechain filter at 64 channels [src, num]

### What JUCE does

- `processSample` is defined in `juce_StateVariableTPTFilter.cpp` behind an explicit instantiation, so it is a function call per sample per channel unless LTO inlines it. The plugin target links `juce_recommended_lto_flags`; **the harness does not**, so G-CPU would measure the slow form.
- State is `std::vector<SampleType> s1, s2`. `prepare()` calls `resize` (allocates; `prepareToPlay` only). `reset()` is `std::fill`. `setCutoffFrequency()` recomputes g, R2, h: no allocation. Its range `jassert` is compiled out in Release.
- `process (context)` loops channel by channel. A recurrence in time cannot vectorise along time.

### Cost, HPF + LPF on 64 channels, 48 kHz, 64-sample blocks (`bench.cpp`)

| Form | % of one core |
|------|---------------|
| (a) Out-of-line `processSample` per channel (JUCE without LTO) | 2.0 |
| (b) Same recurrence inlined, channel-major | 0.95 |
| (c) Sample-major scratch `[i·Q + q]`, inner loop over channels, transposed in and out | **0.22** |

Form (b) is bound by the latency of the recurrence. Form (c) has no dependency between channels in the inner loop, so the compiler vectorises it without any flag.

**Recommendation:** hand-roll the TPT SVF (ten lines, same equations as JUCE's `processSample`, coefficients from the same `tan` formula in double) in form (c). ARCHITECTURE.md names this as the fallback; the measurement says to start there. Consequences:

- Filtered output is transposed back to a channel-major scratch, so `ambi::accumulateOrderPowers` and SC Listen read it unchanged.
- Both filters off (the default): no copy and no filter; the detector reads the input pointers.
- Channels of orders above N_det are a suffix in ACN order, so the loop bound is `(N_det + 1)²`. Their states are reset when an order's `d_n` leaves 0, by the same rule as "reset when a filter turns on".
- Corner clamp `min(fc, 0.45·fs)` before `tan`; the clamped value is the one cached.
- G-NAN at 32 kHz must assert on the **effective corner** (test hook), not only on a finite output: the once-per-block `isfinite` guard on the envelope would hide a blown filter (project memory: a downstream guard masks the defect).

---

## 6. Interpolator [num]

- `stage0_checks.py` section C re-run: output identical to `output.txt`. **D = 12, β = 10 stands** (under-read −0.12 dB noise, −0.11 dB sines).
- Phase tables (`lim.py` part 1): phase 1 is phase 3 reversed, phase 2 is symmetric. DC sums 0.9999983 / 0.9999999 / 0.9999983. Float32 tables against double: largest tap error 2.8e-8, output difference 4.9e-8 of the peak on white noise. Design in double, store float.
- **Indexing.** With `y[4i + r] = Σ_k h[4k + r]·x_m[i − k]`, k = 0…2D−1, the four values at step i sit at times `i − D + r/4`. So `pk_raw(i)` covers input interval `[i − D, i − D + 1)`, and the contract's `pk(i) = max(pk_raw(i), pk_raw(i − 1))` covers both sides of input sample `i − D`.
- **History.** One scratch per channel of `2D + maxBlock` floats. Per chunk: move the last 2D samples to the front, write `x·G_m` after them, run the FIR on a contiguous span. Chunk boundaries and block slicing then need no special case.
- **Loop form** (`bench.cpp`, whole limiter detector at 64 channels: pre-scale, 72 MAC per channel, four-phase per-order powers, maximum):

| Form | % of one core | Bit-identical to scalar |
|------|---------------|-------------------------|
| Plain dot product per output sample (24-tap inner loop) | 0.87 | — |
| Blocked by 8 outputs, accumulators in registers | 0.79 | yes (0 of 64 differing) |
| Axpy (tap outer, sample inner) | 2.2 | not tested |

  Use the plain dot product. The inner loop has a fixed length of 24 and no reassociation, so every output sample is computed the same way at every block size (G-BLK). The blocked form is the optimisation to reach for if G-CPU misses on another machine; it is bit-identical, so it would not move any other gate. Avoid the axpy form.
- **When the limiter is off** (`a == 0`): skip the FIR but keep writing the `x·G_m` history (64 multiplies per sample, 0.03 %). On off → on, reset both gain chains to idle. The 20 ms on-ramp is longer than `Lmax` at every rate, so the chain is fully valid before `a` reaches 1.

---

## 7. Sliding minimum, boxcar, A/B chains [num]

### Implementation indices

ARCHITECTURE.md writes the law on the input timeline. In the engine every value is indexed by arrival time (input index + D), and the chain is:

```
u(i)   = max (1 − req(i), ρ·u(i−1));   h(i) = 1 − u(i)        // deficit form, see below
mn(i)  = min of h over the last Le + 1 values,  Le = L − D
box(i) = (sum of mn over the last Le values) / Le
g_l(i) = box (i − (Lmax − L))                                   // the only explicit delay
```

D never appears as a delay: it is inside the FIR. `lim.py` part 4 with this chain: output 4× peak −0.994 / −0.997 / −0.998 dB at L = 1.5 / 3 / 5 ms against a −1 dB ceiling, 31.6 dB of reduction on white-noise bursts.

**Margin note for G-CEIL (a):** +0.006 dB at L = 1.5 ms is inside the +0.01 dB threshold but closer than Stage 0's +0.001 (that run had 26–28 dB of reduction). The residue comes from interpolating `x·g` when g moves within the kernel. Keep the threshold; report the measured value per lookahead.

### Sizes

| Buffer | Entries | At 192 kHz |
|--------|---------|------------|
| Monotonic deque (index, value) per chain | `Lmax − D + 2` (the window holds at most Le + 1) | 950 |
| Boxcar ring per chain | `Lmax − D` | 948 |
| Gain delay per chain | `Lmax − Lmin`, Lmin = round(1.5 ms · fs) | 672 |
| Compressor gain delay `G_m` | `Lmax` | 960 |

Two chains: about 30 kB. The deque can pop up to Le entries on one sample; the cost is amortised (each value is pushed and popped once).

### Lookahead change

- A chain reset to "h was 1 forever" and then fed the live `h` gives a gain at or below `req` for every sample leaving the delay once it has run **`Lmax − D`** samples: the `h` of the sample leaving the delay is then live, and every window in the boxcar covers it. ARCHITECTURE.md's `Lmax` is correct with D samples to spare.
- Measured over 12 switches among 1.5 / 2 / 3 / 5 ms during 31.6 dB of limiting: 4× peak −0.996 dB with a warm-up of `Lmax`; **+19.3 dB with a warm-up of 1** (the control fires).
- **Trigger under continuous automation:** latch. When no change is in flight and the target L differs from the active L, reset the idle chain to the target, warm up `Lmax` samples, crossfade 10 ms, swap. Changes arriving meanwhile are picked up after the swap. At most one switch per 15 ms; the idle chain does not run otherwise.

### Two numerical corrections

1. **Release recursion.** `h = min(req, ρ·h + (1 − ρ))` in float32 **never returns to 1.0**: after one limiting event it stalls at 0.999857 (−0.0012 dB) because the increment falls below half an ulp (20 s simulated, release 100 ms). The idle limiter would then never be bit-transparent again. The deficit form `u = max(1 − req, ρ·u)`, `h = 1 − u` is the same law algebraically; `u` decays geometrically and `1 − u` is exactly 1.0f after 1.73 s. `1 − req` is exactly 0 when `req == 1`.
2. **Boxcar running sum.** In double, with float inputs, the sum is exact (no drift, no periodic re-sum) as long as every input is at least 2⁻²⁰: floats that large are multiples of 2⁻⁴³, and a sum below 2¹⁰ of such values fits 53 bits. Measured after 2e5 steps: 0 with inputs in [2⁻²⁰, 1]; −1.3e-12 with inputs down to 1e-9. **Clamp `req` to at least 2⁻²⁰** (120 dB of reduction; unreachable in use) and store `h` as float before the deque.

With both, an idle limiter is exactly 1.0f before the first event and again 1.73 s after the last one.

---

## 8. G-CLICK [num]

`click.py`, `click_variants.py`. Scalar model of the gain path, 220 Hz tone 18 dB over the threshold, event at 1 s, local κ (maximum over 5 ms frames of max |Δ²x| / frame RMS, frames below −80 dBFS skipped; `O-GranulatorInstrument/tests/render-harness/engine_gates_24b.h:70`). Ratio = κ of the event render / the larger κ of the two held renders. "Snap" is every ramp at length 0.

| Event (full-range step) | Smoothed | Snap (hard control) |
|-------------------------|----------|---------------------|
| threshold −18 → −60 | 1.31 | 837 |
| threshold −60 → 0 | 1.48 | 34 |
| ratio 3 → 20 | 1.06 | 22 |
| **ratio 20 → 1, R smoothed linearly** | **59** | 28 |
| ratio 20 → 1, slope `1 − 1/R` smoothed | 2.17 | 28 |
| ratio 1 → 20, slope smoothed | 1.11 | 146 |
| makeup 0 → +24 | 1.44 | 33 |
| makeup +24 → −12 | 5.03 | 2156 |
| auto makeup off → on (T −40, R 10) | 1.37 | 30 |
| mix 100 → 0 / 0 → 100 | 1.19 / 1.07 | 24 / 76 |
| bypass off → on / on → off (10 ms) | 2.96 / 2.44 | 24 / 76 |
| limiter off → on / on → off (9 dB stand-in) | 1.06 / 1.15 | 65 / 23 |
| knee 6 → 20, 20 → 0, 0 → 20 (level at T) | 1.01–1.02 | 5.0–10.7 |
| knee, level 18 dB over T | 1.00 | 1.0 (vacuous) |
| detector RMS ↔ Peak, attack 0.1 ms | 1.00–1.01 | 1.0–1.3 (vacuous) |
| attack / release time | 1.00–1.05 | 1.0 (no ramp exists) |

### Findings

1. **Ratio must be smoothed as the slope `s = 1 − 1/R`.** A linear ramp of R moves the reduction as 1/R: from 20 to 1 nearly all of the change lands in the last millisecond and the ramp ends in a kink worse than no smoothing (59× against 28×). Ramping s moves the reduction linearly in dB: 2.17×. It is still a 20 ms linear ramp on the ratio control, and s = 0 at R = 1 keeps the neutral path exact.
2. **Linear-gain ramps kink at their quiet end.** Makeup +24 → −12 (a 36 dB step) reads 5.0×; bypass reads 2.4–3.0× with 12 dB of reduction. These are properties of the contract's ramps (linear in gain, 20 ms and 10 ms), not defects.
3. **Detector-side changes cannot be gated on audio.** The attack and release ballistics already smooth whatever the detector does, so the snap control reads the same as the smoothed render. The same holds for `detector_order` and `detector_source`, and on a single plane wave those two change nothing at all (e = s² for every `d_n`).

### Recommended gate

- **Stimulus:** two plane-wave tones (220 Hz and 330 Hz) from two off-axis directions, so every channel carries a tone, compressor reduction ≥ 6 dB. Noise on any measured channel makes a curvature metric blind (project memory).
- **Verdict, audio rows:** local κ ratio against the two held references, maximum over channels.

| Parameter | Threshold | Control (F7) must read |
|-----------|-----------|------------------------|
| threshold, ratio (slope), mix, auto makeup, limiter on/off, ceiling, sc_listen, lookahead | ≤ 2.0 | ≥ 10 |
| makeup, steps of ±24 dB or less | ≤ 2.0 | ≥ 10 |
| makeup, full range +24 → −12 | ≤ 8.0 (measured 5.0) | ≥ 100 |
| bypass | ≤ 4.0 (measured 3.0) | ≥ 12 |
| knee, stimulus level at T | ≤ 2.0 | ≥ 4 |

- **Verdict, gain-tap rows** (detector mode, detector order, detector source, SC HPF and LPF, attack, release): largest per-sample change of `20·log10(G)` on the gain tap, event render against the F7 render, with attack 0.1 ms, release 10 ms and the multi-source stimulus S2. Attack and release have no ramp; their rows are INFO (finite, no step in G beyond the ballistics).
- **Sweeps** (each float parameter across its range in 2 s, new value every 64 samples): ≤ 2.0 against a static reference; control F7.
- `lookahead` and `sc_listen` were not in the scalar model. Lookahead moves the gain between two valid boxcar outputs over 10 ms; SC Listen crossfades between the processed, delayed signal and the undelayed detector copy, so the two tones comb during the fade. Expect ≤ 2.0 for both; confirm on the first run before fixing the threshold.

---

## 9. G-CPU [num]

### Method

- Back-to-back timing of `processBlock` (no pacing, so nothing to sleep through), `std::chrono::steady_clock` around each block, `pthread_set_qos_class_self_np (QOS_CLASS_USER_INTERACTIVE, 0)`. O-ParametricEQ's G10 is the template (`tests/render-harness/main.cpp:22795–22860`).
- 64 channels, 48 kHz, 64-sample blocks, 60 s of audio, three repeats, median. Release build only, in a child process, input copy inside the timed span.
- The same automation in every run (threshold and lookahead moving), because a parameter in motion costs ramps and a second limiter chain.
- Rows: everything on (gate, ≤ 5 %); limiter off (reported); SC filters off (reported).
- Do not run it with the screen locked or beside another benchmark; record the machine.

### Prototype figures (`bench.cpp`, M4 Max)

| Stage | % of one core |
|-------|---------------|
| SC HPF + LPF, form (c) | 0.22 |
| Per-order powers and e | 0.03 |
| Gain computer (sqrt, log10, pow per sample) | 0.02 |
| Limiter detector | 0.79–0.87 |
| Delay ring and gain | 0.18 |
| **Total, recommended forms** | **≈ 1.2–1.3** (about 80× real time) |
| Total with JUCE's out-of-line SVF | ≈ 3.0 |

The flop model in ARCHITECTURE.md said 1–3 %. The prototype has no meters, ramps or second chain; allow 0.2 %. The gate has a margin of about 4 on this machine. No fallback (D = 8) is expected to be needed.

---

## 10. G-RT [src]

- **Pattern:** libmalloc's `malloc_logger` hook, counting `type & 2` on the audio thread only. Copy the `mlog` namespace from `plugins/O-Contrabass/tests/rt-gate/main.cpp:55–100`. It sees `malloc`, `calloc`, `realloc` and `HeapBlock`, which an `operator new` counter does not.
- **Two traps, both already handled in that block:** the armed flag and the counter are `volatile` (clang folds a `malloc` between two writes otherwise), and the hook is scoped with `pthread_equal`.
- **Liveness probe first:** a deliberate `malloc(64)` while armed must count 1, or the row is vacuous.
- **Runs:** (1) engine tier, 180 blocks at 64 channels, limiter on, both SC filters on, every float parameter changing each block including `lookahead` (forces the A/B path) and `detector_order`; (2) processor tier, static parameters, after one unarmed warm-up block. Parameter writes through APVTS happen with the hook disarmed.
- `-fsanitize=realtime` is not available in Apple clang 17 (project memory).

---

## Additional findings

- **Block-size invariance.** Every state update in the design is per sample (ramps, envelope, hold, deque, boxcar) and the FIR has a fixed inner loop, so G-BLK holds for static parameters by construction. It cannot hold under automation (parameters are read once per host block), so G-BLK renders use static settings. No reduction over time may enter the audio path; meters may use one.
- **`SmoothedValue`.** `reset()` copies the target into the current value, so it does not clear a NaN. `setCurrentAndTargetValue` on every smoother in `prepare`. The engine needs seven linear ramps and N per-order ramps; a ten-line local ramp struct avoids the JUCE dependency in the engine and the trap. Either satisfies the contract.
- **Rates.** `Lmax` = 221 / 240 / 480 / 960 at 44.1 / 48 / 96 / 192 kHz. Lmin = round(1.5 ms·fs) = 66 at 44.1 kHz, above D + 8 = 20 at every rate. The 20 ms limiter on-ramp (882 samples at 44.1 kHz) exceeds `Lmax` at every rate.
- **`ambi-core` use.** `accumulateOrderPowers`, both `fieldEnergy` overloads (block-constant and per-sample `d_n`) and `maxOrderPower` exist with the signatures the engine needs [src]. The per-sample overload is the one for ramping `d_n`; use the block-constant overload when no ramp is active (it skips orders with `d_n == 0`).
- **Build flags.** No fast-math anywhere in the root or the plugin CMake [src], so the exactness arguments above hold. The harness target links no LTO flags.
- **Meters.** Block peak of √e for level in and out, block maximum of each reduction, written once per `processBlock` (not per slice).

---

## Deviations from ARCHITECTURE.md and CONTEXT.md (for the plan phase)

ARCHITECTURE.md is a checksummed contract and was not edited.

| # | Contract or decision says | Research recommends | Needs |
|---|---------------------------|---------------------|-------|
| R1 | CONTEXT (user, 2026-12-08): detector floor −120 dB | Floating floor `min(−60, T − k/2)`. Same two goals, no onset delay against O-Comp | **User confirmation.** Fallback: fixed −120 dB as decided, with the +0.69 τ onset documented |
| R2 | Ratio: linear 20 ms | The 20 ms linear ramp is applied to the slope `1 − 1/R` | Plan-phase adoption |
| R3 | `h = min(req, ρ·h + (1 − ρ))` | Deficit form, same law | Plan-phase adoption |
| R4 | `req = min(1, c / max(pk, 1e-9))` | Also clamp `req ≥ 2⁻²⁰` | Plan-phase adoption |
| R5 | SC filters: `juce::dsp::StateVariableTPTFilter` | Hand-rolled TPT SVF, sample-major (the contract's own fallback, adopted from the start) | Plan-phase adoption |
| R6 | `out = x_d · G_out` always | Multiply skipped when the chunk's `G_out` is all 1.0f | Plan-phase adoption; G-NULL fails on the denormal segment without it |
| R7 | G-CLICK "house thresholds" | Table in section 8: 2.0 by default, 4.0 bypass, 8.0 full-range makeup, gain-tap rows for the detector side; faults F7 and F8 added | Plan-phase adoption |

Confirmed as written: D = 12; warm-up `Lmax`; G-ROT ≤ 1e-5; per-order norm; one delay line and one scalar; the index algebra of the limiter.

## Pitfalls checklist for the plan

- Snap `output_gain` to the 0.1 dB grid in the adapter; `mix / 100.0f`.
- Unity fast path before the gain multiply.
- Deficit-form release; `req ≥ 2⁻²⁰`; `h` stored as float; boxcar sum in double, divide by Le.
- The only explicit limiter delay is `Lmax − L`; D is inside the FIR.
- FIR reads `x·G_m`; history written even when the limiter is off; chains reset on off → on.
- Plain 24-tap dot product; no axpy form; no time-domain reduction in the audio path.
- SVF: clamp before `tan`, cache the clamped corner, reset state on enable and when an order's `d_n` leaves 0.
- G-NAN at 32 kHz asserts on the effective corner, not only on a finite output.
- G-GAIN compares `x_d · tap` as bit patterns; it does not divide.
- G-DIR skips frames below −120 dBFS.
- Click stimuli are tones on every channel; every click row has an F7 control with a stated minimum.
- `malloc_logger`: volatile flag and counter, thread scope, liveness probe.
- G-CPU: QoS user-interactive, back-to-back, median of three, same automation in every run, harness has no LTO.
- Rebuild the gate binary after any control run; faults are flags in one binary, so there is no source restore, but a stale object after a header edit reads the same way.
- Path-scoped commits; branch and status checked immediately before each.

## Open after research

- **R1** (user).
- G-ROT with the FIR and SC filters in the path: expected ≈ 1e-7, first run settles it.
- κ for `lookahead` and `sc_listen` (not in the scalar model).
- G-CEIL (a) margin at L = 1.5 ms with more than 30 dB of reduction: +0.006 dB against +0.01 dB in the prototype.
- G-CPU on a machine other than the M4 Max.
- The 10 ms RMS window as a musical value (unchanged from Stage 0; hands-on at the end of the stage).
