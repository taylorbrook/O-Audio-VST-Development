# Stage 2: DSP - Verification

## Verification Date

2026-12-09

Every figure below was re-measured in the verify session, not copied from SUMMARY.md. The plugin, engine, harness and `ambi-core` headers were touched and recompiled (15 build steps); the relinked VST3 and AU binaries are byte-identical (SHA-256 `b3e79cac…` / `52c00425…`) to the installed `O-AmbiComp-dev` 0.4.0 bundles, so the validators ran on the build that was verified.

## Goal-Backward Analysis

### Original Goals (from CONTEXT.md / ROADMAP.md → Stage 2)

1. **Phase 2.1** — the fidelity claim is true and proven for the compressor: one scalar gain on every channel, field-energy detector, O-Comp gain law, makeup / auto makeup / mix / bypass; rotation equivariance, bit-exact neutral null, preserved image.
2. **Phase 2.2** — all compressor-side parameters, click-free: SC HPF / LPF with the 0.45·fs clamp, SC Listen, RMS / Peak, detector source and order.
3. **Phase 2.3** — the ceiling holds, the limiter is equivariant, latency stays `Lmax`, and 64 channels fit the CPU budget.
4. Every gate has a negative control that fails it (F1–F9), and no gate is vacuous (GR asserted).
5. Real-time safe; auval and pluginval 10 still pass.
6. Carried from Stage 1 verify: even orders 2 / 4 / 6 in the harness; the neutral null must not assume the `output_gain` default is bit-exact 0 dB.

### Deliverables

1. `Source/dsp/` — headless `AmbiComp::Engine` (no JUCE types): `GainComputer.h`, `Ramp.h`, `AlignedDelay.h`, one gain buffer per chunk, unity fast path.
2. `ScFilterBank.h` (hand-rolled TPT SVF, shared coefficients), SC Listen crossfade, RMS / peak blend, per-order detector gains with ramps.
3. `TruePeakDetector.h` (4-phase, D = 12, per-order norm) and `LimiterGain.h` (deficit-form hold / release, sliding minimum, boxcar divided by its length, A/B chains).
4. Harness: 669 rows (85 Stage 1 + 210 + 168 + 206), nine fault flags compiled into the render-test target only.
5. G-RT rows at 64 channels (engine and processor); installed 0.4.0, validator logs.
6. Orders 1–7 in every sweep; makeup snapped to its 0.1 dB grid in `snapshotParams()` and treated as exactly 1 only at exactly 0 dB.

### Goal Achievement

| Goal | Status | Evidence |
|------|--------|----------|
| 1 Linked compressor, proven | ✅ Achieved | G-GAIN i 0 differing; static curve 7.79e-06 dB; G-ROT largest 4.57e-07 over 161 rows (gate 1e-5); G-DIR, G-PROF, G-CAL, G-NULL all pass. Code: one `g[i]` multiply per channel (`AmbiCompEngine.cpp` §6) |
| 2 Detector options, click-free | ✅ Achieved | G-CLICK step rows 1.01 … 1.93 (gate 2.0); G-SCF, G-ORD, G-CAL-RMS, G-NAN pass; corner clamp reads 14400.0 Hz at 32 kHz |
| 3 Limiter: ceiling, equivariance, latency, CPU | ✅ Achieved | G-CEIL a worst −0.0098 dB re the set ceiling; beams ≤ −0.0152 dB over 480 directions; latency {221} / {240} / {480}; **G-CPU 2.458 % of one core, screen unlocked** |
| 4 Controls fail, gates not vacuous | ✅ Achieved | F1–F9 fail 112 / 204 / 83 / 132 / 7 / 6 / 50 / 1 / 5 rows, 0 unexpected in every run; F3 / F5 / F6 are injected into G-ROT and pass it, as documented |
| 5 RT-safe, validators | ✅ Achieved | G-RT ×3: probe 1, 0 allocations; auval SUCCEEDED; pluginval 10 SUCCESS on VST3 and AU |
| 6 Stage 1 carry-overs | ✅ Achieved | Orders 1–7 in G-NULL / G-SKEW / G-ROT; processor-tier G-NULL passes from the state default |
| Listening (SUMMARY §7) | ⚠️ Pending | Human gate, eight items. Not run |

## Requirements Verification

**Stage:** stage-2
**Requirements for this stage:** 14 total (9 must, 5 should) — FUNC-02…07, DSP-01…06, PERF-01, PERF-02, QUAL-01 (DSP-07 and COMPAT-01 re-checked)

| Requirement | Priority | Status | Acceptance Criteria |
|-------------|----------|--------|---------------------|
| FUNC-02: linked compressor | must | ✅ Complete | Gain bit-identical across channels (G-GAIN i, 0 differing, orders 1–7); static curve 7.79e-06 dB of 0.1 |
| FUNC-03: true-peak limiter | must | ✅ Complete | Per-order norm (≥ √e) ≤ ceiling −0.0098 dB on S1–S4; latency `Lmax` at every lookahead, every channel |
| FUNC-04: SC HPF / LPF, listen | should | ✅ Complete | G-SCF 0.0188 dB, coefficients shared; listen rows 1.51 / 1.93 |
| FUNC-05: detector source and mode | should | ✅ Complete | G-CAL-RMS −3.0175 against −3.0103; omni / peak / rms options pass G-ROT, G-CAL, G-PROF |
| FUNC-06: detector order | should | ✅ Complete | Auto == 7 == N exact, ≠ N−1; profile unchanged 9.3e-07 dB with order 1 on a 7th-order input |
| FUNC-07: aligned mix and bypass | should | ✅ Complete | Bypass and `processBlockBypassed` null bit-exact; G-CEIL-MIX −0.0175 dB; mix / bypass click rows ≤ 1.34 |
| DSP-01: rotation equivariance | must | ✅ Complete | 161 rows, 20 Haar rotations each, largest 4.57e-07; F1 (min 0.00861), F2 (0.503 … 1.88), F4 (0.142 … 0.784) fail; F3 fails G-PROF / G-NULL |
| DSP-02: field-energy detector | must | ✅ Complete | S5 reads −6.0206 dB at every order, spread under rotation 0 dB; F5 reads −15.0515 |
| DSP-03: limiter bound | must | ✅ Complete | 480 look directions × 5 beam families ≤ −0.0152 dB; S4 (W = 0) limited by ≥ 30 dB with max abs W out = 0; F6 reads +5.5 … +10.6 dB |
| DSP-04: identical processing per channel | must | ✅ Complete | G-SKEW = `Lmax` on all channels in every phase; shared SC coefficients; F4 reads 241 on ch 5 |
| DSP-05: spatial image preserved | must | ✅ Complete | Collinearity 1.33e-15; rE error 2.13e-05° (worst truncated decode order); profile 9.7e-07 dB |
| DSP-06: neutral null | must | ✅ Complete | 0 differing: Stage 1 (48), 2.1 (21), 2.2 (7), limiter idle (21), recovery after a burst (7) |
| PERF-01: real-time safety | must | ✅ Complete | 0 allocations at 64 ch, engine and processor, liveness probe 1 |
| PERF-02: CPU at 64 ch / 48 kHz | should | ✅ Complete | 2.458 % of one core (gate 5 %), unlocked |
| QUAL-01: no artifacts | must | ✅ Complete | Click and NaN gates pass under automation; auval passes. Listening confirmation still open (below) |
| DSP-07 `used_by` (re-check) | must | ✅ Complete | `registry.yaml`: O-AmbiComp 0.4.0 under `ambi-core` and `preset-manager` |
| COMPAT-01 (re-check) | must | ✅ Complete | pluginval 10 SUCCESS, both formats, editor tests included |

**Requirements Summary:**
- ✅ Complete: 15 of this stage (19 of 24 overall)
- ⚠️ Partial: 0
- ⏸️ Deferred (later stage): 5 (UI-01…03 stage-3; FUNC-08, COMPAT-03 stage-4)
- ❌ Failed: 0

## Automated Checks

| Check | Result | Notes |
|-------|--------|-------|
| Build (`O-AmbiComp_VST3`, `_AU`, render-test, param-dump) | ✅ Pass | Forced recompile. 8 warnings, all the SDK's `libc++` `#warning`; none from plugin, engine or module code |
| Installed == built | ✅ Pass | SHA-256 equal on both formats; only the `-dev` variant on disk |
| Render harness, plain | ✅ Pass | 669 PASS / 0 FAIL, exit 0; row counts 85 / 210 / 168 / 206 |
| Controls F1 … F9 | ✅ Fail as required | 112 / 204 / 83 / 132 / 7 / 6 / 50 / 1 / 5 rows, `CONTROL OK`, 0 unexpected. Counts all distinct from their neighbours (no stale binary) |
| Fault macro scope | ✅ Pass | 25 `OAMBICOMP_TEST_FAULTS` hits in `build.ninja`, 0 outside render-test build statements; no `-ffast-math` / `-Ofast` |
| G-CPU (alone, screen unlocked, load 2.4) | ✅ Pass | everything on 2.458 % (2.465 / 2.458 / 2.399); limiter off 0.533 %; SC filters off 2.196 % |
| Thin margins (SUMMARY §4) | ✅ Reproduce exactly | `sc_listen` on → off 1.93; threshold −60 → 0 1.74; G-CEIL a 44.1k o7 s3 −0.0098; G-CAL hpf200 0.00722; F1 min 0.00861; F7 knee 4.97 |
| 16× reference (reported) | ✅ Within the agreed +0.7 | worst +0.4458 dB (o1 s2, 1.5 ms) |
| auval `aufx OuAc OuDv` | ✅ Pass | `AU VALIDATION SUCCEEDED`, `[4, 4] [9, 9] [16, 16]` |
| pluginval 10, VST3 / AU | ✅ Pass | `SUCCESS` on both, editor tests run |
| Param dump | ✅ Pass | byte-identical to `params.tsv` (19) |
| Contracts, tags, foreign paths | ✅ Pass | BRIEF / REQUIREMENTS / ARCHITECTURE / ROADMAP hashes equal `STATUS.md` before this session's edits; no O-AmbiComp tag; `plugins/O-Comp`, `plugins/O-simpleAmbisonics`, `modules/spatial` clean |

Values SUMMARY §8 listed as "not recorded", now measured: G-ROT under F3 1.14e-07, F5 1.82e-07, F6 3.45e-07 (56 rows each, fault injected, pass as documented); G-ROT under F2 0.503 … 1.88, under F4 0.142 … 0.784.

## Human Verification

Installed build: `O-AmbiComp-dev` 0.4.0 (VST3 + AU). Listening, Reaper (SUMMARY §7):

- [ ] 1 — RMS against Peak on ambience and percussion: RMS breathes less, no pumping at the window rate
- [ ] 2 — Onset from silence (T −18, R 3, attack 10 ms): first transient caught, no late grab
- [ ] 3 — Limiter on a dense 3rd-order-or-higher mix, 6–12 dB in, each release: no bass distortion, no image shift
- [ ] 4 — Lookahead sweep 1.5 … 5 ms during heavy limiting: no click, no level step, host latency unchanged
- [ ] 5 — Parameter jumps (threshold, ratio, makeup, mix, bypass): no click; fast automation tracks
- [ ] 6 — SC Listen toggle over two sustained tones (thinnest margin, 1.93 of 2.0): no click either way
- [ ] 7 — Limiter enable toggle during limiting; ceiling moves −12 … 0 dB: smooth
- [ ] 8 — Detector order 1 against Auto, Omni (W) against Field: gain reduction changes, the image does not

Still open from Stage 1: host checks 2–6 (Logic Quad, Reaper 4…64 channels).

## Issues Found

- **G-CPU is the engine, not the machine.** Unlocked and near idle it reads 2.458 %, against 2.326 % locked under load. The gap to the 1.2–1.5 % prototype estimate is real cost, about 1.9 % of it the limiter (0.533 % with it off). Passes at 2× margin; no action.
- **SC Listen is not limited.** The audition is the undelayed sidechain crossfaded in after the gain stage, so the ceiling does not apply to it. By design (ARCHITECTURE: an audition), worth a line in the manual and a visible state in the Stage 3 UI.
- **True peak at 16× exceeds the set ceiling by up to +0.446 dB.** The ceiling is defined at 4× (user decision, limit +0.7). A user who needs a hard −1 dBTP at a 16× meter should set the ceiling 0.5 dB lower; candidate for the manual.
- **`sc_listen` on → off κ 1.93 of 2.0** is deterministic (identical across runs and orders), not a noisy margin. Listening item 6 settles it.
- **No Stage 2 code review on record.** The 1 → 2 gate's interactive review checkpoint was skipped during execute. Not a requirement of this stage; `/plugin-critique O-AmbiComp` is available before Stage 3.
- **SUMMARY §2 table** gives the 0.4.0 commit as "see git log": it is `f72cdc32`.
- No code was changed in this session.

## Stage Verdict

**Status:** ⚠️ PARTIAL — every automated goal and all stage-2 requirements verified on a forced recompile; the eight-item listening checklist awaits the user.

**Ready for next stage:** Yes. Stage 3 (GUI) reads the four meter atomics and the 19 parameters, none of which a listening result would change in shape. A listening failure becomes a 0.4.x fix against this stage.

**Blockers (if any):**
- None for Stage 3. Before it starts: the UI mockup (`/start O-AmbiComp` → option 3), which produces the final `parameter-spec.md`.
- Open against earlier stages: listening checklist (this stage), host checks 2–6 (Stage 1).
