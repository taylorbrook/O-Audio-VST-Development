# Stage 2: DSP - Context

## Discussion Summary

**Date:** 2026-12-08
**Participants:** User, Claude
**Mode:** manual (interactive, 4 questions)

Stage 2 implements ARCHITECTURE.md → Processing Chain on top of the Stage 1 shell (0.1.0: bit-exact delayed pass-through, 19 parameters, latency `Lmax`). Three phases (ROADMAP.md → Stage 2): 2.1 linked compressor core and the equivariance harness, 2.2 detector options, 2.3 true-peak limiter. The architecture is a fixed contract; this discussion settled only the points it left open.

## Requirements Confirmed

- **FUNC-02…FUNC-07, DSP-01…DSP-06, PERF-01, PERF-02, QUAL-01** are verified in this stage. DSP-07 is re-checked only for `used_by`.
- **Engine:** a headless class (no APVTS) taking `(in, out, Q, n)` plus a parameter struct; the processor is a thin adapter. One Q-channel delay line, one scalar gain buffer per chunk.
- **Gain law:** ported from O-Comp into a plugin-local header (`compressor-unit` is not linked), with one deviation (floor, below).
- **Limiter:** per-order norm `max_n √P_n` at four interpolation phases, index algebra exactly as ARCHITECTURE.md → Limiter gain law; latency stays `Lmax` under `lookahead`, `limiter_enabled` and `bypass`.
- **Gates:** G-ROT, G-DIR, G-PROF, G-SKEW, G-NULL, G-CAL, G-GAIN, G-CEIL, G-BLK, G-RT, G-CPU, G-CLICK / G-NAN, with fault controls F1–F6 under `OAMBICOMP_TEST_FAULTS`. Every non-neutral run asserts compressor GR ≥ 6 dB, and limiter GR ≥ 3 dB where the limiter is under test.
- **Carried from Stage 1 verify:**
  - Add even orders 2 / 4 / 6 to the harness order set (Stage 1 rendered 1 / 3 / 5 / 7 only).
  - G-NULL must not assume the `output_gain` default is bit-exact 0 dB (P2e: 1.5e-08 of span). The neutral setting writes makeup explicitly, or the engine treats the makeup factor as exactly `1.0f` only when the denormalised value is exactly 0.
  - pluginval 10 and auval re-run at the end of the stage.

## Constraints Identified

- ARCHITECTURE.md is immutable; the 19 parameters and their ranges do not change. No parameter is added.
- Host checks 2–6 are still open (user, any time before Stage 4). Stage 2 assumes W on buffer channel 0 and `kDefaultOrder = 3`.
- The boxcar divides by its length (no reciprocal multiply), or an idle limiter is not bit-transparent.
- The limiter FIR reads `x·G_m`, not `x`.
- `SmoothedValue::reset()` does not clear a NaN: `setCurrentAndTargetValue` in `prepareToPlay`, and an `isfinite` check on the envelope once per block.
- SC LPF needs the `0.45·fs` clamp (not a 20 kHz ceiling); filter state resets when a filter turns on.
- Fault variants are built by compile flag in the harness target only; a build check asserts the macro is absent from the plugin targets. Rebuild the gate after any control run (a stale control binary reports the control's fail count).
- Renders run in child processes with explicit seeds.
- Shared checkout on `main`: path-scoped commits, `git branch --show-current` and `git status --short` immediately before each one. Nothing under `plugins/O-simpleAmbisonics/` or `plugins/O-Comp/` is edited.
- Long harness runs go in the background (600 s watchdog).

## Approach Decisions

| Decision | Choice | Rationale |
|----------|--------|-----------|
| Host checks 2–6 | Not run; proceed | User, 2026-12-08. The Quad remap (`quadraphonic()` only) is a conditional task, added only if check 3 later shows W off channel 0. A failed check 2 or 4 changes `kDefaultOrder` (one line + VERSION bump) |
| Detector level floor | −120 dB (O-Comp uses −60 dB) | User, 2026-12-08. Silence reads 0 dB of reduction at every threshold / knee setting, and the static-curve gate (G-GAIN) covers T down to −60 dB. ARCHITECTURE.md → Level, ballistics, static curve allows the change. Envelope reset value follows the floor |
| Delivery | One research / plan / execute / verify cycle, three commits | User, 2026-12-08. Versions 0.2.0 (Phase 2.1), 0.3.0 (2.2), 0.4.0 (2.3). Each phase's gates and negative controls pass before the next phase starts. One installed `-dev` build at the end of the stage for listening in Reaper |
| CPU fallback if G-CPU misses | Optimise first, keep accuracy | User, 2026-12-08. Keep D = 12 (24 taps per phase, under-read 0.12 dB). Hand-vectorise the FIR and the sidechain filter loop first; shorten to D = 8 only if that is not enough, and report it |
| Meter atomics (Stage 2 writes, Stage 3 reads) | Field level in and out = √e at full order (all `d_n = 1`) in dB, block peak; compressor GR and limiter GR = block maximum in dB | Claude default. Same scale as `threshold` (0 dB = one full-scale plane wave). Meter floor is separate from the detector floor |
| Harness rates | 48 kHz for the full sweep; 44.1 and 96 kHz for G-SKEW, G-NULL and G-CEIL | Claude default. `Lmax`, `L` and the envelope coefficients are the rate-dependent parts |

## Open Questions

For the research phase:

- **Floor at −120 dB:** attack onset from digital silence against the −60 dB floor (the dB-domain envelope starts 60 dB lower). Quantify the delay at attack 0.1 / 10 / 100 ms; if it is audible, clamp the envelope's lower bound nearer the knee start (`T − k/2 − margin`) instead of a fixed constant.
- **O-Comp port:** exact lines to port (`calculateGainReduction`, `updateCoefficients`, `computeMakeupGainLinear`) and what in them is stereo- or APVTS-bound.
- **Harness structure:** how F1–F6 are injected into the engine without touching the plugin build; test hook that exposes the gain buffer for G-GAIN; where the existing 85 rows of `tests/render-harness/main.cpp` (49 kB, one file) should be split.
- **G-ROT reference path:** `ShRotation::apply` in double on a float render; expected floor (≈ 1e-6…1e-7) at order 7 and whether 1e-5 leaves enough margin.
- **`StateVariableTPTFilter` at Q = 64:** does `processSample` per channel vectorise, or is a hand-rolled loop needed from the start; allocation behaviour of `prepare` / `reset` / `setCutoffFrequency`.
- **Interpolator:** re-run `stage0_checks.py` section C to confirm D = 12; float table precision; contiguous history prefix across chunk boundaries with block slicing.
- **Sliding minimum + A/B chains:** ring sizes at 192 kHz (`Lmax` = 960), warm-up of the idle chain, crossfade trigger when `lookahead` is automated continuously.
- **G-CLICK thresholds:** house values for the local 5 ms-frame metric, per parameter.
- **G-CPU method:** spin-wait timing, user-interactive QoS, same automation in every run.
- **G-RT:** allocation counter pattern in use in the repo (which plugin's harness to copy).

## Next Phase

Ready for: research phase
