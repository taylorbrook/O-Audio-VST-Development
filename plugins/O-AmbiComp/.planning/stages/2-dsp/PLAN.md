---
title: "O-AmbiComp Stage 2 (DSP) — Execution Plan"
created: 2026-12-09
juce_version: "8.0.15"
summary: "Three phases, three commits, strictly serial, one installed build at the end. Phase 2.1 (T1–T6, 0.2.0): headless engine with the linked compressor core (field-energy detector, O-Comp gain law with the floating floor, makeup / mix / bypass folded into one scalar on the shared delay line), processor adapter, harness split with a job-file child protocol and two render tiers, gates G-ROT / G-DIR / G-PROF / G-SKEW / G-NULL / G-CAL / G-GAIN / G-BLK with faults F1–F5. Phase 2.2 (T7–T10, 0.3.0): hand-rolled sample-major SVF sidechain filters, SC Listen, RMS mode, per-order detector gains, G-CLICK / G-NAN / G-RT with faults F7 / F8. Phase 2.3 (T11–T16, 0.4.0): 4-phase true-peak detector on the per-order norm, lookahead gain law with A/B chains, G-CEIL / G-CPU with faults F6 / F9, install, auval + pluginval 10."
stages: [2]
agents: [dsp, build-gate-runner]
---

# O-AmbiComp — Stage 2 Execution Plan (DSP)

## Goal

O-AmbiComp 0.4.0 implements ARCHITECTURE.md → Processing Chain on the Stage 1 shell: a linked compressor driven by the SN3D-weighted field energy and a lookahead true-peak limiter driven by the per-order norm, both applied as **one scalar gain on one shared delay line**. The claims are proven by gates with negative controls, not asserted:

1. Rotation-equivariant to ≤ 1e-5 at orders 1–7 with ≥ 6 dB of compression and ≥ 3 dB of limiting (DSP-01).
2. Bit-exact neutral null and bypass, including after a limiting event has released (DSP-06).
3. The 4× per-order norm of the output stays at or below the ceiling + 0.01 dB; every SH channel and every beam of five families at or below ceiling + 0.1 dB (DSP-03, FUNC-03).
4. Zero allocations and ≤ 5 % of one core at 64 channels (PERF-01, PERF-02); click-free under automation of every parameter (QUAL-01).

Requirements closed here: FUNC-02…FUNC-07, DSP-01…DSP-06, PERF-01, PERF-02, QUAL-01 (auval part re-run), DSP-07 `used_by` re-check.

Out of scope: WebView UI and `parameter-spec.md` (Stage 3); presets (Stage 4); host checks 2–6 (user); the Quad remap (conditional, see P14). No parameter is added, renamed or re-ranged. ARCHITECTURE.md and ROADMAP.md are checksummed contracts and are not edited.

---

## Inputs (required reading for the executor)

| File | Purpose |
|---|---|
| `stages/2-dsp/CONTEXT.md` | Confirmed requirements, user decisions, constraints. Binding, except the floor row, which P1 below replaces. |
| `stages/2-dsp/RESEARCH.md` | Authoritative for every implementation form this plan adopts (sections 1–10, pitfalls checklist). Read whole. |
| `stages/2-dsp/research-numerics/` (`floor.py`, `lim.py`, `click.py`, `click_variants.py`, `rot.py`, `bench.cpp`, `fz.cpp`) | Reference models. `lim.py` part 4 is the reference for the limiter chain indices; `bench.cpp` form (c) for the SVF loop and the plain dot product. |
| `research/ARCHITECTURE.md` (**not edited**) | → Processing Chain; → Parameter Mapping; → Algorithm Details; → Verification Gates and Negative controls; → Parameter Interactions; → Sample Rate Handling. |
| `research/stage0-numerics/stage0_checks.py` | Section C (interpolator design, D = 12, β = 10), section D (limiter alignment). |
| `plugins/O-Comp/Source/PluginProcessor.cpp` **at HEAD** (`git show HEAD:…`), lines 588–594 and 687–739 | The gain law to port. Read-only. |
| `modules/spatial/ambi-core/cpp/{AmbiOrder,AmbiWeights,FieldEnergy}.h`, `testkit/AmbiTestKit.h` | `accumulateOrderPowers`, both `fieldEnergy` overloads, `maxOrderPower`, `sn3dToN3d`; stimuli, rotations, beam families, metrics. Not edited (a needed change is a STOP, not a silent module bump). |
| `plugins/O-AmbiComp/Source/**`, `tests/render-harness/{CMakeLists.txt,main.cpp}` | The Stage 1 shell: `runDelay` slicing and mismatch guard, `AlignedDelay`, the 85 Stage 1 rows, the `--render` child mechanism. |
| `plugins/O-GranulatorInstrument/tests/render-harness/` at HEAD | Header-split harness pattern (`engine_gates_NN.h`); `engine_gates_24b.h:70` for the local 5 ms-frame κ. |
| `plugins/O-Contrabass/tests/rt-gate/main.cpp:55–100` at HEAD | `malloc_logger` hook (`mlog` namespace). |
| `plugins/O-ParametricEQ/tests/render-harness/main.cpp:22795–22860` at HEAD | Back-to-back CPU timing at user-interactive QoS. |

---

## Plan-phase decisions

**User decision (2026-12-09), replaces the CONTEXT floor row:**

- **P1 (R1) Floating detector floor.** `L_dB = max(20·log10(level), min(−60, T − k/2))` with the smoothed T and k of that sample. Silence reads 0 dB of reduction at every setting; sample-identical to O-Comp whenever `T − k/2 ≥ −60`. The envelope is primed to the same expression on the first processed sample after `prepare` / `reset` (the engine does not know T and k before that). The fixed −120 dB floor of the discuss phase is dropped.

**Research deviations R2–R7: all adopted.** SUMMARY records each against the contract text.

- **P2 (R2)** The 20 ms linear ramp of `ratio` is applied to the slope `s = 1 − 1/R`. `calculateGainReduction` takes `s`; at R = 1, s is exactly 0.
- **P3 (R3, R4)** Limiter hold/release in deficit form `u = max(1 − req, ρ·u)`, `h = 1 − u`; `req = clamp(c / max(pk, 1e-9), 2⁻²⁰, 1)`; `h` stored as float before the deque; boxcar sum in double, **divided** by `Le`.
- **P4 (R5)** Sidechain filters: hand-rolled TPT SVF, sample-major scratch `[i·Q + q]`, inner loop over channels, coefficients in double from the same `tan` formula as JUCE. `juce::dsp::StateVariableTPTFilter` is not used.
- **P5 (R6)** Unity fast path: when every `G_out` of a chunk is exactly `1.0f` and the SC Listen weight is exactly 0, the multiply is skipped and the output is the delay's copy.
- **P6 (R7)** G-CLICK thresholds and the gain-tap rows of RESEARCH §8; faults F7 (ramps of length 0) and F8 (SC corner clamp removed).

**Plan-level decisions:**

- **P7 Engine layout.** All under `Source/dsp/`, namespace `AmbiComp`, plain C++20, no JUCE types in any signature. `<cmath>` only; dB conversions are local inline functions (the engine does not include `juce_audio_basics`, so the harness engine tier needs no JUCE processor).

  | File | Contents | Phase |
  |---|---|---|
  | `Ramp.h` | `LinearRamp`: `prepare(fs, ms)`, `snap(v)`, `setTarget(v)`, `next()`, `isRamping()`. Lands exactly on the target (last step assigns it). Under F7 every ramp has length 0 | 2.1 |
  | `GainComputer.h` | Pure functions: `gainReductionDb(envDb, T, s, k)`, `ballisticsCoeff(ms, fs)`, `makeupDb(outputGainDb, autoOn, T, R)`, `detectorFloorDb(T, k)`, `dbToGain`, `gainToDb` | 2.1 |
  | `EngineParams.h` | `struct Params` (19 denormalised fields), `struct Meters { levelInDb, levelOutDb, compGrDb, limGrDb }`, `kFirHalfLength D = 12`, meter floor −120 dB | 2.1 |
  | `AmbiCompEngine.h/.cpp` | `prepare(fs, maxBlock, order)`, `reset()`, `process(in, out, Q, n, params)`, `processDelayOnly(in, out, channels, n)`, `getMeters()`, `latency()`. Owns the `AlignedDelay`, every scratch and every ramp. Test hooks under `OAMBICOMP_TEST_FAULTS` only: `setTestFault(int)`, `setGainTap(std::vector<float>*)`, `setLimiterTap(std::vector<float>*)`, `effectiveScCorners()` | 2.1 → 2.3 |
  | `ScFilterBank.h` | The SVF pair (P4) | 2.2 |
  | `TruePeakDetector.h` | FIR design (double → three float tables of 24 taps), per-channel history scratch `2D + maxBlock`, four-phase per-order powers, `pk` | 2.3 |
  | `LimiterGain.h` | One chain: deficit hold, monotonic deque `Lmax − D + 2`, boxcar ring `Lmax − D`, gain delay `Lmax − Lmin`; plus the A/B manager (latch, warm-up `Lmax`, 10 ms crossfade, swap) | 2.3 |

  `AmbiCompEngine.cpp` is added to the plugin target and to the harness target. `AlignedDelay.h` is unchanged.
- **P8 All seven linear ramps exist from Phase 2.1** (threshold, slope, knee, M, mix, bypass; limiter amount and ceiling join in 2.3, `d_n` and the two crossfades in 2.2). ROADMAP places the threshold / ratio / knee smoothers in 2.2; building them with the first call of the gain law avoids rewriting it. Their click gate still lands in 2.2.
- **P9 Chunk order inside `process`** (in may alias out; the delay is in place):
  1. Snapshot ramp targets from `Params` (once per chunk; the adapter passes the same struct for every slice of a host block).
  2. Detector: SC copy and filters (2.2) → `accumulateOrderPowers` → `fieldEnergy` (block-constant overload when no `d_n` ramp is active, per-sample overload otherwise) → level → floor → envelope → `g_c` → `G_m[i]`.
  3. Limiter input history `x·G_m` written from the **undelayed** input (2.3; before step 5 overwrites it), FIR and gain chain → `g_l[i]`.
  4. `G_out[i] = 1 + b·(G_m(i − Lmax)·(1 + a·(g_l − 1)) − 1)`; track "all exactly 1.0f".
  5. `AlignedDelay::process` in place → `x_d`.
  6. Unity fast path, else one multiply per channel by the one `G_out` buffer. SC Listen crossfade last, weight `w·b` (bypass overrides it).
  7. Meters accumulated (block peak / block maximum); `isfinite` check on the envelope and on ē once per chunk, re-priming to the floor on failure.
- **P10 Exactness rules** (RESEARCH §3): adapter snaps `output_gain` to the 0.1 dB grid (`std::round(v·10)/10`) and passes `mix / 100.0f`; `M` is exactly `1.0f` when makeup dB is exactly 0 (explicit branch, no `pow`); `G_m = (1 − mix) + mix·g_c·M` written in that order; no reciprocal multiplies in the limiter.
- **P11 Parameters not yet implemented are inert, not approximated.** 0.2.0 ignores `detector_mode` (Peak always), `detector_source`, `detector_order`, `sc_*`, and the four limiter parameters (`a ≡ 0`). 0.3.0 ignores the limiter parameters. Neither version is installed (CONTEXT: one installed build at the end).
- **P12 Two render tiers** (RESEARCH §3). Processor tier through `AmbiCompProcessor`: G-NULL, G-SKEW, G-BLK, G-BUS, M1, one G-RT run. Engine tier on `AmbiCompEngine` directly: G-ROT, G-DIR, G-PROF, G-CAL, G-GAIN, G-CEIL, G-CLICK / G-NAN, G-CPU, G-RT under automation. Every render uses a freshly constructed and prepared engine or processor in a child process; a child may run several renders of one job.
- **P13 Job file.** The positional `--render` arguments are replaced by `--job <file>`: plain `key value` lines written by the parent into the scratch directory (tier, order, rate, block mode, setting, stimulus, seed, rotation index, fault, automation script, taps wanted, output path). The binary result format is kept; a second stream carries the gain tap. The Stage 1 rows are ported onto the job file **without changing what they assert**; their count (85) and verdicts are the regression check for the port.
- **P14 Quad remap is not built.** It is added only if host check 3 reports W off buffer channel 0 (a follow-up `/improve`, `quadraphonic()` only). Stage 2 assumes W on channel 0 and `kDefaultOrder = 3`.
- **P15 Harness matrix.** Orders 1–7 (even orders added to `kOrders`). 48 kHz for the full sweep; 44.1 and 96 kHz for G-SKEW, G-NULL, G-CEIL; 32 kHz for the G-NAN corner row only. Block modes 32 / 512 / 4096 (prepared at 512) / seeded variable. G-ROT: 20 Haar rotations, one fixed printed seed. Settings as ARCHITECTURE.md (P-neutral, P-typical, P-heavy, P-detector) plus **P-limit** (compressor neutral, ceiling −12 dB) for limiter rows. A render tagged non-neutral fails its row if compressor GR < 6 dB (and limiter GR < 3 dB where the limiter is under test), read from the taps.
- **P16 Fault F9 (new): lookahead warm-up of 1 sample.** Control for the ceiling-under-lookahead-change row (research measured +19.3 dB). Nine faults in all: F1–F6 (contract), F7, F8 (R7), F9.
- **P17 Versions and commits.** `VERSION` in `CMakeLists.txt` 0.2.0 / 0.3.0 / 0.4.0, one commit per phase, each only after that phase's gates pass and its controls fail. AU I/O is unchanged, so no Logic cache concern. No tag.
- **P18 `ceiling` is ramped as the linear gain `c`** (one `pow` per chunk, 20 ms linear). Either domain satisfies the contract; G-CLICK decides. If the ceiling row reads above 2.0, switch to a dB ramp and record it.
- **P19 Meters** (CONTEXT default): engine accumulates per `process` call; the adapter resets before the first slice and publishes four `std::atomic<float>` once per `processBlock`. Level in / out = block peak of √e at full order in dB; GR = block maximum in dB, positive. Stage 3 reads them; Stage 2 gates read the taps, not the meters, except one row that checks meter against tap within 0.01 dB.

---

## Tasks

**Roles.** **[agent]** = dsp-agent writes files (Read / Edit / Write only, no Bash). **[run]** = the build/gate runner executes commands and commits. **BG** = `run_in_background`, log to `$S/<name>.log`; `$S` = the executing session's scratchpad. Paths are relative to `plugins/O-AmbiComp/` unless they start with `modules/`, `scripts/`, `build/`, `plugins/` or `~`.

### Phase 2.1 — Linked compressor core and the equivariance harness (0.2.0)

**T1. Pre-flight** [run]
- Files: none. Output to `$S/preflight.txt`.
- Depends on: none.
- Steps:
  - `git branch --show-current` = `main`; `git status --short` saved (the foreign-file list for all three commits).
  - Contract hashes (`shasum -a 256` of BRIEF, REQUIREMENTS, ARCHITECTURE, ROADMAP) against `STATUS.md` → `contract_checksums`. Mismatch → STOP.
  - Baseline: `cmake -S . -B build` (BG), `ninja -C build O-AmbiComp-render-test` (BG), run it → **85/85**, `--fault 2` and `--fault 4` fail as required. This is the reference for P13's port.
  - `git status --short plugins/O-Comp plugins/O-simpleAmbisonics modules/spatial` recorded (must end the stage unchanged by us).
- Done when: all recorded, baseline green, no STOP.

**T2. Engine core** [agent]
- Files (new): `Source/dsp/Ramp.h`, `Source/dsp/GainComputer.h`, `Source/dsp/EngineParams.h`, `Source/dsp/AmbiCompEngine.h`, `Source/dsp/AmbiCompEngine.cpp`.
- Depends on: T1.
- Contents per P7, P9, P10. Phase 2.1 scope of `process`: full-order detector (`d_n ≡ 1`), Peak level `√e`, floating floor (P1), dB-domain branching envelope with per-chunk coefficients, `gainReductionDb` per sample with ramped T / s / k, `M` ramp (linear gain, 20 ms), `mix` ramp (20 ms), bypass ramp `b` (10 ms), `G_m` scalar delay of `Lmax`, unity fast path, meters. `a ≡ 0`.
- Points that are easy to get wrong:
  - `gainReductionDb`: O-Comp's three branches verbatim with `s` in place of `(1 − 1/R)`; hard-knee guard `k ≤ 1e-6`; returns exactly 0 when `s == 0`.
  - `g_c = 1.0f` by branch when `gr == 0` (no `pow`); same for `M`.
  - Every ramp gets `snap(target)` in `prepare` and in `reset` — never a "reset" that keeps a stale current value. Envelope and the `G_m` delay line are re-primed (`G_m` history = 1.0f).
  - `prepare` does all allocation: `G_m` ring `Lmax`, `G_out` / `e` / level scratch `maxBlock`, `Pn` rows `8 × maxBlock`, delay 64 rings. `process` asserts `n ≤ maxBlock` and allocates nothing.
  - `processDelayOnly`: the delay on the given channels, `G_m` history fed with 1.0f, no detector. Used by the adapter's mismatch guard and when the order is −1.
  - Faults (macro only): **F1** per-channel gain from each channel's own x² (Q envelope states and a Q-row gain scratch that exist only under the macro); **F2** swap ACN 1 ↔ 3 and **F4** one extra sample on ACN 5, both at the output stage (moved from the processor); **F3** output × `sn3dToN3d[n]` per order; **F5** `e = Σ x² / Q`. Gain tap: `G_out` appended per chunk when the pointer is non-null.
- Done when: five files exist; no JUCE include in any of them; the macro guards every hook.

**T3. Processor adapter** [agent]
- Files (modify): `Source/PluginProcessor.h`, `Source/PluginProcessor.cpp`, `CMakeLists.txt` (add `Source/dsp/AmbiCompEngine.cpp`; `VERSION 0.2.0`).
- Depends on: T2.
- `prepareToPlay`: `engine.prepare(fs, maxBlock, order)`; `setLatencySamples(engine.latency())`, still equal to `latencyForSampleRate` (a harness row keeps checking the five rates). The processor's own `AlignedDelay` member goes; the engine owns it.
- `runDelay` becomes `runEngine(buffer, forceBypass)`: keeps the slicing loop, the ping capture and the mismatch guard exactly as they are. One `Params` snapshot per host block from `rawParams` (P10 snap and `mix / 100.0f`; choices and bools by `>= 0.5f` / `std::round`), `bypass` forced on for `processBlockBypassed`. Order −1 or channel mismatch → `processDelayOnly`.
- `setTestFault` stays on the processor and forwards to the engine; the processor's own F2 / F4 code and `faultHold` are deleted.
- Four meter atomics with getters (P19). No listener writes a parameter. State code untouched.
- Done when: the three files are edited; `grep -c 'juce_add_plugin(' CMakeLists.txt` is still 1.

**T4. Harness split and Phase 2.1 gates** [agent]
- Files: `tests/render-harness/main.cpp` (modify), `tests/render-harness/CMakeLists.txt` (modify: add `../../Source/dsp/AmbiCompEngine.cpp`), new `harness_common.h`, `stimuli.h`, `ref_models.h`, `gates_21.h`.
- Depends on: T2, T3.
- `harness_common.h`: `row` / `gateRow`, job-file writer and parser (P13), `renderInChild`, result and tap formats, block-size sequences, `Channels`, the fault-expectation table (which rows each fault must fail; any other row failing under a fault is a failure).
- `stimuli.h`: S1–S6 from `AmbiTestKit.h`, seeded; levels chosen so P-typical reaches ≥ 6 dB of reduction (asserted, P15).
- `ref_models.h`: double-precision references **written from ARCHITECTURE.md, not from the engine**: static curve, plane-wave detector level, (2.3: interpolator design and the 16× reference).
- `gates_21.h` rows:

  | Gate | Tier | Measurement | Pass |
  |---|---|---|---|
  | G-NULL | processor | Stage 1 rows unchanged (denormal and −0.0 segments kept), now through the engine: P-neutral; `bypass` on with P-heavy; `processBlockBypassed` with P-heavy; P-neutral after a state save / load round trip (P10 snap) | zero differing samples, orders 1–7, all block modes, three rates |
  | G-SKEW | processor | Stage 1 rows, P-neutral and P-typical | same integer index on all Q = `Lmax` = `getLatencySamples()` |
  | G-BLK | processor | P-typical and P-heavy, static, S2, each block mode against 512 | bit-identical |
  | G-ROT | engine | `‖T(Rx) − R·T(x)‖_F / ‖T(x)‖_F`; x → `ShRotation::apply<double>` → round to float once → render; compare in double. S1–S4 × P-typical, P-heavy | ≤ 1e-5 (expected ≈ 1e-7; print every value) |
  | G-DIR | engine | (a) per-sample collinearity of `x_d` and `y`, frames below −120 dBFS skipped, S1–S3, P-heavy; (b) rE direction on the 2000-point Fibonacci grid, input vs output, on ≥ 64 frames with GR ≥ 6 dB | (a) ≤ 1e-6; (b) ≤ 0.1° |
  | G-PROF | engine | `10·log10(E_n/E_0)` output vs input, S1 and S3; front plane wave ACN3 / W | ≤ 0.01 dB; 1.000 |
  | G-CAL | engine | S5 amplitude s from 10 directions, every order: settled detector level via the static curve at a hard knee, and unchanged under 5 rotations | ≤ 0.01 dB |
  | G-GAIN | engine | (i) `out[q][i]` vs `x_d[q][i] * tap[i]` recomputed as a float multiply, compared as bit patterns, every q and i, S2, P-heavy; (ii) settled static curve from S5 over T {−60, −40, −18, 0} × R {1, 2, 3, 10, 20} × k {0, 6, 20} × level −80…0 dB in 4 dB steps, against `ref_models.h`; (iii) silence reads exactly 0 dB at T −60, k 20, R 20 (P1) | (i) zero differing; (ii) ≤ 0.1 dB; (iii) exact |
  | G-FLOOR | engine | Onset from silence, T −18, k 6, R 3, attack 10 ms: time to 1 dB of reduction | 12.8 ms ± 0.2 (RESEARCH §1; a fixed −120 dB floor reads 19.7) |
  | M-METER | engine | compressor GR meter vs block maximum of the tap | ≤ 0.01 dB |

  Fault expectations: **F1** fails G-ROT (≥ 1e-2), G-DIR, G-PROF, G-GAIN(i). **F2** fails G-DIR, G-ROT, G-NULL. **F3** fails G-PROF (ACN3 / W = √3), G-NULL; passes G-ROT (printed as "passes as documented"). **F4** fails G-SKEW, G-ROT, G-NULL. **F5** fails G-CAL (reads s/√(N+1)); passes G-ROT.
- Done when: files exist; `main.cpp` holds the CLI, child dispatch and the Stage 1 rows only.

**T5. Build and gate Phase 2.1** [run]
- Depends on: T4.
- `cmake -S . -B build` (BG; new source file), `ninja -C build O-AmbiComp_VST3 O-AmbiComp_AU O-AmbiComp-render-test` (BG). Zero warnings from the plugin's own TUs.
- Macro check: every `OAMBICOMP_TEST_FAULTS` hit in `build/build.ninja` is on a `render-test` object line.
- Harness plain run (BG, log) → every row PASS; then `--fault 1 … 5`, one run each (BG) → exactly the listed rows fail, "control FAILS as required" with the measured value, exit 0.
- Stage 1 regression: the 85 Stage 1 rows are all present and PASS (count them in the log).
- Done when: all of the above; G-ROT's largest value and each control's value are copied to `$S/gates-21.txt`.
- A G-ROT reading above 1e-6 with no fault is inside the gate but outside the prediction: report it, do not tune. A G-NULL miss on the denormal segment means the fast path (P5) is not engaging: find the factor that is not exactly 1.0f (RESEARCH §3 table), do not edit the stimulus.

**T6. Commit 0.2.0** [run]
- Depends on: T5.
- Paths: `Source/dsp/{Ramp,GainComputer,EngineParams,AmbiCompEngine}.h`, `Source/dsp/AmbiCompEngine.cpp`, `Source/PluginProcessor.{h,cpp}`, `CMakeLists.txt`, `tests/render-harness/{CMakeLists.txt,main.cpp,harness_common.h,stimuli.h,ref_models.h,gates_21.h}`, `.planning/stages/2-dsp/PLAN.md` if not yet committed.
- Message: `feat: O-AmbiComp 0.2.0 - linked compressor core (…measured G-ROT, G-NULL, control values…)`.
- Done when: commit lands per Execution notes; `git tag --points-at HEAD` empty.

### Phase 2.2 — Detector options (0.3.0)

**T7. Sidechain filters, SC Listen, RMS, per-order gains** [agent]
- Files: `Source/dsp/ScFilterBank.h` (new), `Source/dsp/AmbiCompEngine.{h,cpp}` (modify), `CMakeLists.txt` (`VERSION 0.3.0`).
- Depends on: T6.
- `ScFilterBank` (P4): HPF then LPF, 12 dB/oct, R2 = √2 (Butterworth); `g = tan(π·fc/fs)` in double after `fc = min(fc, 0.45·fs)`; the **clamped** corner is the cached one. HPF off at 0; LPF off at 0 or ≥ 20 kHz. Corner read per chunk. State reset when a filter turns on and when an order's `d_n` leaves 0. Loop bound `(N_det + 1)²` (all Q while SC Listen is audible). Output transposed back to a channel-major scratch. Both off and SC Listen off: no copy, the detector reads the input pointers.
- `d_n`: N ramps of 20 ms, `d_0 ≡ 1`. Targets: `detector_source = Omni (W)` → 0 for n ≥ 1 (wins over order); else 1 for n ≤ `N_det`, `N_det = Auto ? N : min(choice, N)`. Block-constant `fieldEnergy` overload when no ramp is active, per-sample overload otherwise.
- RMS: `ē += (e − ē)·a_rms` always running, `a_rms = 1 − exp(−1/(0.010·fs))`. Mode weight `m` ramps 20 ms; `L_dB = (1 − m)·dB(√ē) + m·dB(√e)`, single-branch when m is exactly 0 or 1. The floor applies after the blend.
- SC Listen: weight `w` ramps 10 ms; `out = (1 − w·b)·x_d·G_out + w·b·x_sc`; `x_sc` is undelayed (contract). When `w·b ≠ 0` the SC scratch is always written (filters on or off).
- F7 zeroes every ramp length including `d_n`, `m`, `w`. F8 removes the corner clamp. `effectiveScCorners()` hook.
- Done when: files edited; the 2.1 code paths are untouched for default parameters except Peak → RMS now being honoured.

**T8. Phase 2.2 gates** [agent]
- Files: `tests/render-harness/gates_22.h` (new), `main.cpp`, `stimuli.h`, `ref_models.h` (modify).
- Depends on: T7.
- Rows:

  | Gate | Measurement | Pass |
  |---|---|---|
  | G-ROT, G-NULL, G-CAL, G-PROF, G-GAIN(i) | re-run with each P-detector option engaged in turn (Omni (W); order 2; SC HPF 200 Hz; SC LPF 2 kHz; Peak; RMS) and all together | 2.1 thresholds |
  | G-CAL-RMS | plane-wave sine, RMS mode: level reads 3.01 dB below peak; S5 reads s in both modes | ≤ 0.01 dB |
  | G-ORD | `detector_order` 7 on a 3rd-order engine equals Auto (bit-identical tap); Auto on engines of order 1…7 uses N; order 1 on a 7th-order input leaves G-PROF unchanged | exact; ≤ 0.01 dB |
  | G-SCF | magnitude of each filter from a sine sweep of the gain-tap response against the analytic Butterworth, corners 20 / 200 / 2000 Hz; coefficients shared (one impulse per channel in turn gives the same SC Listen response on every channel, bit-identical) | ≤ 0.1 dB; exact |
  | G-CLICK audio rows | two plane-wave tones (220 / 330 Hz) from two off-axis directions, GR ≥ 6 dB; local 5 ms-frame κ of the event render over the larger κ of the two held renders, maximum over channels; steps and 2 s sweeps (new value every 64 samples). Parameters: threshold, ratio, knee (stimulus at T), makeup (±24 steps; full range), auto makeup, mix, bypass, sc_listen | RESEARCH §8 table: ≤ 2.0; bypass ≤ 4.0; makeup +24 → −12 ≤ 8.0; F7 must read ≥ 10 (bypass ≥ 12, full-range makeup ≥ 100, knee ≥ 4) |
  | G-CLICK tap rows | largest per-sample change of `20·log10(G)` on the tap, event vs F7 render, attack 0.1 ms, release 10 ms, S2: detector_mode, detector_order, detector_source, sc_hpf, sc_lpf | event < F7 by the factor printed; attack and release rows INFO (finite) |
  | G-NAN | every G-CLICK render: all samples finite on all channels. 32 kHz, SC LPF 18 kHz: effective corner = 14.4 kHz (hook) **and** finite output | exact; F8 must fail the corner assert |
  | G-RT (engine) | `malloc_logger` (O-Contrabass `mlog`, volatile flag and counter, `pthread_equal` scope); liveness probe `malloc(64)` counts 1; then 180 blocks at 64 channels, both SC filters on, every compressor-side parameter changing each block including `detector_order` and `sc_listen` | probe = 1; count = 0 |

  `sc_listen` κ is unmodelled (two tones comb during the fade): if the first run reads above 2.0 with F7 ≥ 10, report the value and STOP for a threshold decision; do not set it from the measurement silently.
- Done when: files exist; every click row names its F7 minimum.

**T9. Build and gate Phase 2.2** [run]
- Depends on: T8.
- Build as T5. Plain run; `--fault 1 … 5` (2.1 expectations must still hold with RMS default), `--fault 7`, `--fault 8`. All BG with logs.
- Done when: all rows PASS, all controls fail as listed; κ per parameter, both control columns and the G-RT count in `$S/gates-22.txt`.

**T10. Commit 0.3.0** [run]
- Paths: `Source/dsp/{ScFilterBank.h,AmbiCompEngine.h,AmbiCompEngine.cpp}`, `CMakeLists.txt`, `tests/render-harness/{main.cpp,stimuli.h,ref_models.h,gates_22.h}` (plus `harness_common.h` if touched).
- Message: `feat: O-AmbiComp 0.3.0 - detector options (…κ range, F7/F8 values, G-RT…)`.

### Phase 2.3 — True-peak limiter (0.4.0)

**T11. True-peak detector and gain law** [agent]
- Files: `Source/dsp/TruePeakDetector.h`, `Source/dsp/LimiterGain.h` (new), `Source/dsp/AmbiCompEngine.{h,cpp}` (modify), `CMakeLists.txt` (`VERSION 0.4.0`).
- Depends on: T10.
- `TruePeakDetector`: prototype `h[k] = sinc((k − 4D)/4)·kaiser(8D + 1, β = 10)[k]` in double, phases 1–3 stored as float (24 taps each); phase 0 is `x_m[i − D]` with no arithmetic. History: per channel `2D + maxBlock` floats; per chunk move the last 2D to the front, append `x·G_m`, **plain 24-tap dot product per output sample** (no axpy form, no blocking). Per-order powers at four phases, `pk_raw = √max`, `pk(i) = max(pk_raw(i), pk_raw(i − 1))`. Always at the full track order. History is written even when `a == 0`; the FIR is skipped then.
- `LimiterGain` (P3), indices exactly as RESEARCH §7:
  ```
  u(i) = max(1 − req(i), ρ·u(i−1));  h(i) = 1 − u(i)
  mn(i) = min of h over the last Le + 1 values,  Le = L − D
  box(i) = (sum of mn over the last Le values) / Le
  g_l(i) = box(i − (Lmax − L))              // the only explicit delay; D is inside the FIR
  ```
  `L = clamp(round(ms·fs/1000), D + 8, Lmax)`; ρ per chunk from `limiter_release`.
- A/B manager: latch — when no change is in flight and the target L differs from the active L, reset the idle chain to "h was 1 forever" at the target, warm up `Lmax` samples (F9: 1 sample), crossfade 10 ms, swap. The idle chain does not run otherwise.
- Engine: `a` ramps 20 ms; off → on resets both chains to idle; `c` ramp per P18; `G = G_m(i − Lmax)·(1 + a·(g_l − 1))`. Limiter tap (`g_l` after the A/B blend) and limiter GR meter. **F6**: `pk = √e` at four phases.
- Done when: files exist; no reciprocal multiply and no time-domain reduction anywhere in the audio path.

**T12. Phase 2.3 gates** [agent]
- Files: `tests/render-harness/gates_23.h` (new), `main.cpp`, `ref_models.h`, `stimuli.h` (modify).
- Depends on: T11.
- `ref_models.h` gains: the 4× interpolator re-implemented from the spec in double; an independent 16× reference (different window and length); the five beam families on the 480-point grid from the test kit.
- Rows:

  | Gate | Measurement | Pass |
  |---|---|---|
  | G-CEIL (a) | 4× per-order norm of the output (ref interpolator), S1–S4 at +12 dB, ceilings −1 / −6 / −12 dB × lookahead 1.5 / 3 / 5 ms, orders 1, 3, 7, three rates; limiter GR ≥ 3 dB asserted; S4 limited although W = 0 | ≤ ceiling + 0.01 dB (value printed per lookahead; prototype +0.006 at 1.5 ms) |
  | G-CEIL beams | every SH channel and every beam of the five families at 4×, S3 and S4 | ≤ ceiling + 0.1 dB |
  | G-CEIL (b) | 16× reference figure | ≤ ceiling + 0.3 dB, reported |
  | G-CEIL-MIX | mix 50 %, P-heavy | (a) threshold |
  | G-CEIL-LA | 12 lookahead switches among 1.5 / 2 / 3 / 5 ms during ≥ 20 dB of limiting | (a) threshold; **F9 must exceed it by ≥ 6 dB** |
  | G-ROT | S1–S4 × P-heavy and P-limit, limiter GR ≥ 3 dB asserted | ≤ 1e-5 |
  | G-NULL | P-neutral with limiter on and idle (limiter tap exactly 1.0f throughout, asserted); limiter off; **recovery**: a +12 dB burst then −30 dB noise — output bit-equal to the delayed input from 2.5 s after the burst (release 100 ms) | zero differing |
  | G-SKEW / L1 | latency and impulse index unchanged with limiter on, at each lookahead, and after toggling `limiter_enabled` and `bypass` mid-render | `Lmax` |
  | G-BLK | P-heavy with the limiter working, each block mode | bit-identical |
  | G-CLICK | ceiling (step and sweep), limiter on / off, lookahead (step and sweep), limiter_release (INFO) with ≥ 6 dB of limiting | ≤ 2.0, F7 ≥ 10. `lookahead` is unmodelled: same STOP rule as `sc_listen` |
  | G-RT | engine tier: 180 blocks, 64 ch, limiter on, both SC filters on, **every** float parameter changing each block including `lookahead`; processor tier: static, after one unarmed warm-up block, APVTS writes disarmed | 0 and 0, probes 1 |
  | G-CPU | 64 ch, 48 kHz, 64-sample blocks, 60 s, everything on, threshold and lookahead automated identically in every run; back-to-back `steady_clock`, `QOS_CLASS_USER_INTERACTIVE`, median of 3, child process, Release, input copy inside the timed span | ≤ 5 % of one core (prototype ≈ 1.2–1.5 %); limiter-off and SC-off figures reported; machine recorded |
  | M-METER | limiter GR meter vs tap | ≤ 0.01 dB |

  **F6** fails G-CEIL beams and the SH-channel check on S3; passes G-ROT.
- Done when: files exist.

**T13. Build and gate Phase 2.3** [run]
- Depends on: T12.
- Build as T5. Re-run `stage0_checks.py` section C once and `cmp` against `research/stage0-numerics/output.txt` (D = 12 is final). Plain run, then `--fault 1 … 9` (BG, one at a time; **not** beside G-CPU). G-CPU alone, screen unlocked, no other benchmark running.
- Done when: every row PASS; all nine controls fail exactly their listed rows; `$S/gates-23.txt` holds G-CEIL per lookahead, the 16× figure, G-CPU three ways, G-ROT maximum.
- STOP conditions (report with the numbers, no threshold change): G-CEIL (a) above +0.01 dB; G-CPU above 5 % (then CONTEXT's order applies: blocked-by-8 FIR form first — it is bit-identical — and D = 8 only with the user's word).

**T14. Install and validators** [run]
- Depends on: T13.
- `./scripts/build-and-install.sh O-AmbiComp` (BG): AU cache cleared, both `-dev` and unsuffixed bundles swept, VST3 + AU installed.
- `auval -v aufx OuAc OuDv` (BG) → `AU VALIDATION SUCCEEDED`, channel capabilities still `[4,4] [9,9] [16,16]`. Never `auval -a`.
- pluginval strictness 10 on the installed VST3 and AU, one at a time (BG, `--timeout-ms 600000`), GUI tests included as in Stage 1 verify.
- Installed bundles compared with the build artefacts (`cmp` on the binaries). Logic and Reaper are **not** opened by the runner.
- Done when: all three validators pass with output captured.

**T15. Bookkeeping and SUMMARY** [agent writes SUMMARY; run does the rest]
- Files: `.planning/stages/2-dsp/SUMMARY.md` (new), `PLUGINS.md` (only the O-AmbiComp row → `🚧 Stage 2 | 0.4.0 | … | <date>`), `modules/registry.yaml` (`bash scripts/regen-registry-used-by.sh`, then keep **only** the O-AmbiComp rows under `ambi-core` and `preset-manager`; every other hunk is foreign — the script rewrites ~100 drifted rows), `.planning/params.tsv` regenerated and diffed (must be unchanged: 19 rows, same ranges).
- SUMMARY contents: gate table per phase with measured values and every control's value; deviations P1–P6, P8, P16, P18 against the contract text; G-CPU machine and figures; the two unmodelled κ values; requirement checklist FUNC-02…07, DSP-01…06, PERF-01/02, QUAL-01 with the row that proves each; contract hashes start and end; a listening checklist for the user in Reaper (RMS window, onset from silence, limiter on dense material, lookahead sweep) ; open items (host checks 2–6, Quad remap conditional, G-CPU on another machine).
- Done when: contract hashes equal T1's; `git status --short plugins/O-Comp plugins/O-simpleAmbisonics modules/spatial` equals T1's.

**T16. Commit 0.4.0** [run]
- Paths: `Source/dsp/{TruePeakDetector.h,LimiterGain.h,AmbiCompEngine.h,AmbiCompEngine.cpp}`, `CMakeLists.txt`, `tests/render-harness/{main.cpp,ref_models.h,stimuli.h,gates_23.h}`, `.planning/stages/2-dsp/SUMMARY.md`, `.planning/params.tsv` (if changed: it must not be), one `PLUGINS.md` row, our `registry.yaml` hunks.
- Message: `feat: O-AmbiComp 0.4.0 - true-peak limiter (…G-CEIL, G-CPU, G-RT, validators…)`.
- Done when: commit lands; no tag; `STATUS.md` left to the orchestrator.

---

## Dependency graph

```
T1 ─ T2 ─ T3 ─ T4 ─ T5 ─ T6 (0.2.0) ─ T7 ─ T8 ─ T9 ─ T10 (0.3.0) ─ T11 ─ T12 ─ T13 ─ T14 ─ T15 ─ T16 (0.4.0)
```

Strictly serial. A phase does not start until the previous commit exists. Within a phase the engine task and the gate task touch different files and may be written in one agent pass, but the gates are not run until both exist.

## Execution notes

- **Roles.** dsp-agent has no Bash: it writes T2–T4, T7, T8, T11, T12 and SUMMARY. The runner builds, runs every gate and control, installs, validates and commits. A gate failure goes back to the agent with the log excerpt; the runner does not patch DSP.
- **Thresholds are fixed by this plan.** A miss is investigated or reported. No threshold, stimulus or assertion is changed to obtain a pass; the three named STOP points (two unmodelled κ rows, G-CEIL (a), G-CPU) are the only places a number may be revisited, and only with the user.
- **Controls after every engine edit.** Faults are flags in one binary, so there is no source restore, but a stale object after a header edit reads like a passing control. Each `--fault` run follows a `ninja` that reports the harness up to date; a control whose fail count equals the previous control's is suspect.
- **600 s watchdog.** Configure, every ninja, every harness run, build-and-install, auval and pluginval are BG with logs in `$S`. Greps and `cmp` run in the foreground.
- **Copy from HEAD** (`git show HEAD:<path>`) wherever another plugin is the template. Nothing under `plugins/O-Comp/`, `plugins/O-simpleAmbisonics/`, `plugins/O-Contrabass/`, `plugins/O-GranulatorInstrument/`, `plugins/O-ParametricEQ/` or `modules/` (except our `registry.yaml` hunks) is edited.
- **Commit discipline** (trunk-based on `main`, shared checkout): never `git add -A` / `commit -a`; `git branch --show-current` and `git status --short` immediately before each commit; new files go in through a temp index (`GIT_INDEX_FILE=$S/idx`, `read-tree HEAD`, `update-index --add`, `write-tree`, `commit-tree`, `update-ref` with the old-value check), then the real index is resynced for our paths only; `registry.yaml` blob = `git show HEAD:modules/registry.yaml` + our hunks; `${SHA}:path` in zsh; `git log -1 --stat` after each; no tags.
- **Handoff.** After execute: `/clear` → `/plugin-verify O-AmbiComp 2-dsp`.

## Success criteria

| Criterion (REQUIREMENTS / ROADMAP) | Proven by |
|---|---|
| FUNC-02: gain bit-identical on all channels; static curve ≤ 0.1 dB | G-GAIN (i), (ii); F1 fails (i) |
| FUNC-03 / DSP-03: ceiling holds; no beam or SH channel above it; antiphase signal limited; latency = `Lmax` on every channel, independent of lookahead | G-CEIL (a), beams, (b), -MIX, -LA; G-SKEW / L1 in 2.3; F6, F9 fail |
| FUNC-04…07: detector source, mode, order, SC filters and listen, makeup / auto / mix / bypass all functional | G-ORD, G-CAL-RMS, G-SCF, G-CLICK rows per parameter, G-NULL bypass rows |
| DSP-01: rotation equivariance ≤ 1e-5, orders 1–7, off-axis directions, with compression ≥ 6 dB and limiting ≥ 3 dB | G-ROT in all three phases; F1, F2, F4 fail; F3, F5, F6 pass as documented |
| DSP-02: plane wave reads s at every order and `N_det`; unchanged by rotation | G-CAL, G-CAL-RMS; F5 fails |
| DSP-04: identical processing on every channel; shared SC coefficients | G-SKEW; G-SCF shared-coefficient row; F4 fails |
| DSP-05: image preserved | G-DIR (a) ≤ 1e-6, (b) ≤ 0.1°; G-PROF ≤ 0.01 dB; F1, F2, F3 fail |
| DSP-06: neutral null bit-exact, bypass bit-exact, idle limiter bit-exact, exact again after release | G-NULL in all three phases incl. state round trip and recovery; F2, F3, F4 fail |
| Detector floor (P1): silence reads 0 dB; onset matches O-Comp | G-GAIN (iii), G-FLOOR |
| PERF-01: zero allocations at 64 channels under automation | G-RT ×3 with liveness probes |
| PERF-02: ≤ 5 % of one core | G-CPU |
| QUAL-01: click-free, finite; block-size invariant; auval | G-CLICK, G-NAN (F7, F8 fail), G-BLK, T14 |
| COMPAT-01 still holds | T14 pluginval 10, VST3 + AU |
| DSP-07 `used_by` | T15 registry rows |
| Stage 1 behaviour intact | 85 Stage 1 rows present and passing at every phase |
| Gates are not vacuous | nine fault runs; GR assertions on every non-neutral render; macro absent from plugin targets |
| Contracts untouched; no tag; no foreign file staged | T1 / T15 hashes; `git log -1 --stat` ×3 |

## Risks

- **K1 G-CEIL (a) margin at L = 1.5 ms** (+0.006 of +0.01 dB in the prototype, with more reduction now possible). STOP point in T13. The residue is interpolation of `x·g` while g moves inside the kernel; the likely remedies (a longer minimum window, a small detector-side margin) are product decisions, not tuning.
- **K2 Unmodelled click rows** (`sc_listen`, `lookahead`). STOP rule in T8 / T12; the contract fallback for lookahead (apply changes only at idle) stays in reserve.
- **K3 Job-file port breaks a Stage 1 row silently.** The 85-row count and both Stage 1 fault runs are checked at T1 and again at T5.
- **K4 G-ROT with the FIR and SVF in the path** is predicted (≈ 1e-7), not measured. Margin of 100 against the gate.
- **K5 Harness wall time.** Orders 1–7 × 20 rotations × stimuli × settings is a few thousand 64-channel renders. Renders are ≈ 1 s of audio and batched per job (P12); if one plain run exceeds about 8 minutes, split the binary's run by `--phase 21|22|23` rather than thinning the matrix.
- **K6 G-CPU is machine- and state-dependent.** Only the M4 Max figure exists; a locked screen or a neighbouring build invalidates the run (recorded in the log header).
- **K7 Exactness depends on build flags.** No fast-math anywhere today; T5's macro check also greps the plugin and harness compile lines for `-ffast-math` / `-Ofast` and fails on a hit.
- **K8 Host checks 2–6 still open.** A failed check 3 adds the Quad remap; a failed 2 or 4 changes `kDefaultOrder`. Neither invalidates Stage 2's gates (all run at the engine or processor level by channel count).
