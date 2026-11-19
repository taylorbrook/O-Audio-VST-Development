---
title: "O-Tapestop Continuous Mode — Deep Research Synthesis"
created: 2026-08-16
domain: dsp
type: research-synthesis
keywords:
  - tape-stop
  - continuous-mode
  - wow-flutter
  - ornstein-uhlenbeck
  - glitch
  - varispeed
  - debt-servo
  - preset-migration
  - modulation-generator
summary: "Plan for the O-Tapestop v1.1.0 Continuous mode: a per-sample modulation generator for tape speed with Wobble, Random and Glitch characters, position-debt management on the 26 s capture ring, a SpinUp release path, five new parameters and a preset migration for the three-way MODE choice."
stages: [0, 2]
agents: [dsp, research]
plugins: [O-Tapestop]
status: as-built-noted
stale_reason: "Continuous mode shipped in O-Tapestop 1.1.0 as planned, but the generator runs per sample rather than at a 1 kHz control rate, and Glitch was rebuilt in 1.2.0 into a sub-cell scheduler with an extreme event family; O-Tapestop is now 1.7.3."
---

# O-Tapestop Continuous Mode — Deep Research Synthesis

> **Status: As-built-noted** — Continuous mode shipped in O-Tapestop 1.1.0 as planned, but the generator runs per sample rather than at a 1 kHz control rate, and Glitch was rebuilt in 1.2.0 into a sub-cell scheduler with an extreme event family; O-Tapestop is now 1.7.3. See [As built](#as-built).

**Date:** 2026-08-16 · **Target:** O-Tapestop v1.1.0 (MINOR) · **Research:** Level 3 (3 parallel agents: market survey, DSP design, codebase-fit)

## Feature

MODE gains a third choice **Continuous**: while ENGAGE is latched, tape speed `r` moves continuously
(no single gesture). CHARACTER choice param — **Wobble / Random / Glitch** — plus RATE (Sync/Free),
DEPTH, CHAOS knobs. ENGAGE off → resync to dry via existing machinery.

## Architecture decision: B — modulation generator (`State::ContinuousMotion`)

Three candidates evaluated against `TapestopTransport`:

| | Cost | Sonic ceiling | Verdict |
|---|---|---|---|
| A: Looping scratch-envelope LUT | S | Low-Med | **Reject.** Per-pass LUT regeneration breaks the atomic message-thread handoff (audio thread can't signal wraps fast enough — "Random" degenerates to a repeating loop). Events phase-locked to loop length. LUT mean ≠ 1 → unbounded debt drift; fixing it needs B's debt servo anyway. |
| **B: Per-sample generator state** | **M** | **High** | **Recommended.** New `ContinuousMotion` state slots into the engage/release/resync topology exactly like ScratchPass did. Bypassed bitwise-dry, trim blend, resync contracts untouched. |
| C: Auto-retrigger existing gestures | S | Low | **Reject.** Vocabulary is "dip toward full stop + splice back" with fixed 1.25× catchup garnish; cannot express wobble/flutter depth, no reverse, no r > 1. (Could return later as a 4th "Stutter" character inside B.) |

## Character algorithms (from ChowTapeModel dissection + literature)

Composite generator, run at ~1 kHz control rate with linear interp to audio rate (content < 100 Hz):

```
m(t) = D_wow · sin(φ_w)                                        // φ̇_w = 2πf_w(1+jitter), jitter re-drawn per cycle, pow(rand,1.25) skew
     + D_flut · [0.56·sin(φ_f) + 0.20·sin(2φ_f) + 0.24·sin(3φ_f)]   // ChowTape motor stack 230:80:99 normalized
     + D_drift · x_OU(t)                                        // Ornstein-Uhlenbeck: x' = α·x + σ√(1−α²)·gauss(), α = exp(−1/(τ·fs))
r(t) = 1 + m(t) + u_servo(t)
```

- **Wobble** — deterministic sine stack; chaos morphs order→disorder (per-cycle freq jitter 0.5·chaos,
  amp jitter 0.3·chaos, OU drift mix, filtered-noise flutter band above chaos 0.6). Defaults: f_wow 1.2 Hz,
  m_peak 0.4%, flutter 12 Hz. Zero-mean → debt-safe (worst case d_peak = m/(2πf) ≈ 0.19 s).
- **Random** — OU process; RATE → correlation time τ = 1/(2π·RATE); chaos stacks 3 octaves (τ, τ/4, τ/16
  at 1, 0.5·chaos, 0.25·chaos²) and widens excursion clip 1σ(tanh)→3σ. Post-LP 20 Hz for C1 smoothness.
- **Glitch** — tempo-grid event scheduler, one Bernoulli draw per cell, p = chaos², monophonic (no overlap;
  min inter-jump interval ≥ xfLen preserves the 2-voice contract). Event menu: tapestop-dip (reuse
  (1−u)^p curves), reverse-flick, speed-jump {2.0, 1.5, 0.5}, half-speed drag, stutter-repeat
  (position jumps splice at clamp(slice/4, 3 ms, 50 ms)), resync-snap. Extreme events gated above chaos 0.5.
  Optional seeded per-cell hash for loop-repeatable glitches (Glitch 2 precedent).

**Continuity rule (verified):** rate steps with continuous position are click-free (C1 corner, −12 dB/oct);
position jumps are not and must use the 2-voice splice. Invariant: **r may step; P may not.** 2 ms slew
on glitch r steps as polish. Codebase already ships this ("palindrome corner" in ScratchPass).

## Debt management (26 s ring)

- **Wobble:** zero-mean, safe. First upswing from Bypassed clamps at live head (d≈0) — accept or bias first cycle down.
- **Random:** rate mean-reverts but position debt random-walks (σ_d ≈ 0.85 s/hour at 1%, worse at 3σ).
  **Weak debt servo required:** `r += k_s·(d_target − d)`, k_s ≈ 0.2 /s, contribution clamped ≤ 0.2%
  (≈3.5 cents, inaudible); gives σ_e ≈ 22 ms. Servo highpasses rate noise below 0.03 Hz only.
- **Glitch:** events accumulate one-sided debt (reverse-flick +2T; stutter +(n−1)L; speed-jump −T).
  Three layers: (1) debt-biased event selection `w·exp(−λ·d·sign)`, λ ≈ 0.5/s; (2) soft budget ~3 s
  suppresses debt-positive events; (3) hard resync ~6 s fires `enterResync()`-style 50 ms crossfade-skip
  at the next grid boundary — reads as a deliberate "catch" splice, safety doubles as an event type.
- Mode entry applies the existing `max(readAbsFrac, totalWritten − maxDebt)` clamp (SpinUp-entry template).

## Parameters (all appended; existing IDs untouched)

| ID | Type | Notes |
|---|---|---|
| MODE | existing Choice + "Continuous" | see compatibility below |
| CHARACTER | Choice {Wobble, Random, Glitch} | |
| CONT_RATE_SYNC_DIV / CONT_RATE_HZ | Choice (reuse syncDivisionChoices) / Float 0.05–20 Hz log | Sync/Free twin pattern; Wobble = LFO f, Random = 1/(2πτ), Glitch = grid cell |
| CONT_DEPTH | percentRange | `m_peak = 0.001·10^(2.08·depth)` → 0.1%…12% (±2 ¢ … ±2 st). Glitch: event intensity |
| CONT_CHAOS | percentRange | per-character morph (jitter/octave-stack/probability) |

Depth/rate updated live on the absolute 16-sample grid (toneTrack pattern); character + seeds latched at engage edge.

## Release path

**SpinUp-path** (recommended over resync-direct): `ContinuousMotion` case in `release()` seeds
`r0 = clamp(currentR, 0, 1)` → existing `u = pow(r0, 1/p)` → SpinUp → Catchup → ResyncXfade.
Reuses all resync machinery incl. debt clamp; gives START_CURVE/START time meaning in this mode.

## Compatibility (the real cross-cutting risk)

JUCE choice normalization: 2 choices → Scratch stores n=1.0; 3 choices → n=1.0 decodes as index 2 = Continuous.

1. **DAW sessions: SAFE** — APVTS stores the unnormalised index.
2. **Preset manager: BREAKS** — `OuariconPresetManager.h:281/340` save/load normalized. Needs a NEW
   version-gated migration (per-param gate pattern): presetVersion < 1.1.0 → remap MODE n 1.0→0.5.
   Harness probe: canned v1.0 preset with n=1.0 must decode to Scratch. Factory presets regenerate via WR-04.
3. **VST3 MODE automation lanes: silently repoint** (stored normalized; stepCount 2→3). MODE is a setup
   control, not the performance param — release-note the caveat rather than introducing MODE2.
4. **Code:** `PluginProcessor.cpp:485` `pMode > 0.5f` boolean decode must become index-based 3-way; UI MODE
   segment control becomes 3-way.
5. Every existing factory preset must gain the 5 new param IDs (WR-01 reset defense).

## Integration points

- Enum + tick case + servo: `TapestopTransport.h` (enum ~97, tick switch ~320, clamp ~404, refactor
  `enterResync` → `spliceCarrierTo(newPos, rLatch)` helper for glitch jumps, ~491).
- `engageContinuous(...)` modeled on `engageScratch()` (~229): takeover from every state, running crossfade untouched.
- Params: `createParameterLayout()` after ENV block (`PluginProcessor.cpp:311`); atomics in `PluginProcessor.h:186`.
- Engage-edge branch beside `PluginProcessor.cpp:488-499`; RNG: one seeded stream per purpose
  (noise / event-timing / event-target), seeded at engage edge — P0 determinism + block-size invariance by construction.
- TONE_TRACK works unchanged (16-sample grid follows |r|). MIX < 100% in Continuous = tape flanging vs dry —
  in-character, document, don't fix.

## Harness extensions (tests/render-harness)

P0/P1a/P1b per character (enforces RNG discipline) · P2 bitwise-null after Continuous release ·
P4c debt-bound probe (Random depth-max held ≫ ring; window must span several wobble periods) ·
P6 discontinuity scan incl. min-inter-jump edge · zipper probes with liveness gates on all new knobs ·
preset-migration probe.

## Market context (naming/ranges validated against field)

Wow 0.3–4 Hz / flutter 6–20 Hz split is universal (RC-20, ChowTape, SketchCassette, Satin);
subtle = 0.1–0.5% deviation (Satin DIN spec), broken/melted = multi-semitone; nonlinear depth laws
(ChowTape depth³) keep the knob's lower half believable. Preset vocabulary in the wild: wobble, drift,
drunk, warped, melted, seasick, dying battery, sticky capstan, damaged tape, VCR. Seeded repeatable
randomness (Glitch 2, Goodhertz) is valued. Glitch 2's Tape Stop "Play Mode: Stop/Start cycling" is the
closest existing "continuous tapestop" and confirms the event-scheduler framing.

## Proposed factory presets (Continuous mode)

- **Subtle Wobble** — Wobble, 1.2 Hz free, depth ~0.35 (≈0.4%), chaos 0.15
- **Warped Record** — Wobble, synced 1 bar, depth 0.6, chaos 0.35
- **Drunk Tape** — Random, rate 0.5 Hz, depth 0.55, chaos 0.5
- **Seasick** — Random, rate 0.15 Hz, depth 0.75, chaos 0.7
- **Glitch** — Glitch, 1/8 grid, depth 0.6, chaos 0.55
- **Total Meltdown** — Glitch, 1/16 grid, depth 0.9, chaos 0.95

## As Built

Verified 2026-11-18 at `3ac8f460`.

Do not follow the line numbers in §Compatibility and §Integration points: they point at the v1.0.0 source. Use the grep tokens below.

Versions come from `plugins/O-Tapestop/CMakeLists.txt` (1.7.3) and `CHANGELOG.md`. The newest tag is `O-Tapestop-v1.7.1`, so 1.7.2 and 1.7.3 are installed, not published. The first tag is `O-Tapestop-v1.2.1`, so 1.1.0 itself was never tagged. The market survey and the external products named here are not re-verified.

| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |
|---|---|---|---|---|---|
| Continuous MODE choice | shipped | 1.1.0 | the UI labels the choice "Motion"; the parameter value is still Continuous | `plugins/O-Tapestop/Source/ui/public/index.html` (grep `aria.modeCont`) | none |
| Generator (architecture B) | shipped differently | 1.1.0 | its own `ContinuousMotion` class, driven by transport state `ContinuousMotionState`; every state advances per sample, with no 1 kHz control rate or interpolation | `plugins/O-Tapestop/Source/dsp/TapestopTransport.h` (grep `ContinuousMotionState`) | none |
| Wobble | shipped | 1.1.0 | as planned: wow sine plus the 0.56 / 0.20 / 0.24 flutter stack, CHAOS morph to jitter, drift and a noise band | `plugins/O-Tapestop/Source/dsp/ContinuousMotion.h` (grep `double tickWobble`) | none |
| Random and debt servo | shipped | 1.1.0 | as planned: OU octave stack, 20 Hz post-LP, servo 0.2 /s clamped to ±0.2 % | `plugins/O-Tapestop/Source/dsp/ContinuousMotion.h` (grep `kServoPerSecond`) | none |
| Glitch | shipped differently | 1.1.0, rebuilt 1.2.0 and 1.2.1 | 1 to 5 event slots per cell above CHAOS 0.4, slot starts jittered off the grid above 0.5, event lengths down to ⅛ cell; an extreme family above 0.5 (reverse-flick, freeze, slam, chatter, shuffle back-jump, halving-roll and pitch-ramp stutters) | `plugins/O-Tapestop/Source/dsp/ContinuousMotion.h` (grep `void tickGlitch`) | none |
| Glitch debt budgets | shipped | 1.1.0 | 3 s soft and 6 s hard budgets as planned; the 1.2.0 shuffle back-jump is capped at 2 s and the remaining hard-budget headroom | `plugins/O-Tapestop/Source/dsp/ContinuousMotion.h` (grep `kHardDebtSeconds`) | none |
| Position jumps | shipped | 1.1.0 | the planned `spliceCarrierTo` helper carries stutter and resync-snap jumps through the 2-voice crossfade | `plugins/O-Tapestop/Source/dsp/TapestopTransport.h` (grep `void spliceCarrierTo`) | none |
| Parameters | shipped | 1.1.0 | as planned: `CHARACTER`, `CONT_RATE_SYNC_DIV` / `CONT_RATE_HZ` (0.05–20 Hz), `CONT_DEPTH` (0.1 % to 12 %), `CONT_CHAOS` | `plugins/O-Tapestop/Source/PluginProcessor.cpp` (grep `"CONT_CHAOS"`) | none |
| Release path | shipped | 1.1.0 | as planned: SpinUp, Catchup, ResyncXfade, seeded from the last rate clamped to 0..1 | `plugins/O-Tapestop/Source/dsp/TapestopTransport.h` (grep `lastContinuousR`) | none |
| Preset migration | shipped | 1.1.0 | through the preset-manager v1.0.6 migration hook: pre-1.1.0 MODE fractions become round(n)·0.5 | `plugins/O-Tapestop/Source/PluginProcessor.cpp` (grep `setMigrationCallback`) | none |
| MODE automation lanes | shipped as a release note | 1.1.0 | not migrated: a pre-1.1.0 VST3 lane at 1.0 now selects Continuous, as the doc accepted | `plugins/O-Tapestop/CHANGELOG.md` (grep `cannot be migrated`) | none |
| Factory presets | shipped | 1.1.0, bank grown 1.3.0 | the six proposed presets shipped (14 total); 1.3.0 doubled the bank to 28 and grouped it into Tape Stops, Scratch, Wobble & Warp and Glitch & Chaos | `plugins/O-Tapestop/Source/PluginProcessor.cpp` (grep `"Total Meltdown"`) | none |
| Harness extensions | shipped | 1.1.0 | 47 to 62 checks in 1.1.0 and 65 in 1.2.0, including the preset-migration probe | `plugins/O-Tapestop/tests/render-harness/main.cpp` (grep `C-preset-migration`) | none |
