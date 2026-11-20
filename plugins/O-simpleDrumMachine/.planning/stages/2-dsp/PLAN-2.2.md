---
title: "O-simpleDrumMachine Stage 2.2 (DSP — shaping, retrigger, choke) — Execution Plan"
created: 2026-11-20
juce_version: "8.0.15"
summary: "Four waves: (W0) pre-flight + amendments A4/A5 recorded, (W1) engine — voice envelope + fades, retrigger/choke/fade-all dispatch, pad-bus TPT SVF + tap/cutoff smoothers, params wired, test seams, (W2) render-harness — H4 re-baseline, new rows H13–H20, H10/H12 extensions, audition WAV (no pause), (W3) build + gate battery + path-scoped commit."
stages: [2]
phase: "2.2"
agents: [dsp-agent]
requirements: [DSP-03, DSP-05, FUNC-07, QUAL-01, QUAL-02]
---

# O-simpleDrumMachine — Stage 2.2 Execution Plan (shaping, retrigger, choke)

## Goal

Every pad gets its complete sound: a custom AD envelope with the end-of-sample fade, a click-free 3 ms retrigger, choke groups, CC 120/123 fade-all, and a pad-bus Cytomic TPT SVF (Off / LP / HP) with smoothed taps and cutoff. The engine follows ARCHITECTURE §2, §4, §5 and Algorithm Details, amended by CONTEXT-2.1 A1–A3 and the new A4/A5 below. `tests/render-harness` proves every ROADMAP 2.2 criterion and still passes all 14 rows from 2.1. pluginval L10 (VST3 + AU), auval and state-check 8/8 stay green.

**Out of scope (later phases):**
- Async loader, user files, embedding, voiceRefs + entry-counter reaper, FUNC-06 Missing, formal alloc gate → **2.3**. The simple retire list stays.
- Editor wiring (UI FIFO, triggerCount flashes) → **3.1**.
- Mono SVF optimisation (RESEARCH OPEN-4). Keep the stereo state per the contract.

---

## Inputs (required reading for the executor)

| File | Purpose |
|---|---|
| `stages/2-dsp/CONTEXT-2.2.md` | Locked decisions: envelope law, `kFadeMs = 3.0`, CC 123 = CC 120, SVF contract, idle/skip policy, audition without a pause. |
| `stages/2-dsp/RESEARCH-2.2.md` | Q1–Q6 answers, the voice-state sketch (Q4), the SVF + smoother recipe, probe specs H13–H20, pitfalls P1–P15. **Authoritative over ARCHITECTURE where they differ, except where D1–D10 below override.** |
| `stages/2-dsp/CONTEXT-2.1.md` "Amendments (plan phase)" | A1–A3 still apply. T2 appends A4/A5 here. |
| `research/ARCHITECTURE.md` §2, §4, §5, Algorithm Details | Engine contract. **Not edited** (checksum-locked `07f920d8…d60ee`). |
| `ROADMAP.md` Phase 2.2 | Test criteria → H13–H20. |
| `parameter-spec.md` (LOCKED `ecd25c43…b2776d`) | Attack/Decay/Filter/Cutoff/Reso/Choke ranges; choke defaults (pads 7/9/11 = group 1). Never edited. |
| `Source/dsp/DrumEngine.{h,cpp}`, `Source/PluginProcessor.cpp:444-602`, `tests/render-harness/main.cpp` | Code being extended. RESEARCH cites the line numbers. |
| `../../../JUCE/modules/juce_audio_basics/utilities/juce_SmoothedValue.h:240-410` | `skip()` / `reset()` semantics (P5, P8). |

---

## Plan-phase decisions

- **D1 Reso → k = Fix A (user-approved 2026-11-20, research F1). Amendment A4.** `k = √2 + (0.1 − √2)·res`, with `res = reso% / 100`. Q 0.707 / 1.32 / 10 at 0 / 50 / 100 %. LP@fc reads −3.01 / +2.42 / +20.0 dB. This replaces the ARCHITECTURE formula `k = 2(1 − 0.95·res)`, which gives Q 0.5 at Reso 0 and fails the ROADMAP −3 dB test.
- **D2 Choke from an empty pad (user-approved, research F2). Amendment A5.** `trigger()` dispatches the choke **before** the empty-sample early return. A pad in a group still silences the other pads in that group when it has no sample, as on hardware. Only reachable from 2.3 on. H17 covers it through a test seam that empties one pad.
- **D3 Click-gate margin (user-approved, research OPEN-3).** If an H19 Type-flip row reads 2.0–2.5× against the plain held reference, measure max|Δ²| against **both** held states (the louder of the two, the full-feature κ) and keep the 2.0× limit. Never widen the limit. Above 2.5× on the both-states measure → STOP and report the measured value.
- **D4 Linear tap crossfade** (research Q2). Three Linear `SmoothedValue`s, 10 ms, targets exactly {1,0,0} / {0,1,0} / {0,0,1}. Log the Reso-100 LP↔HP dip (−5.6 dB for ~10 ms) as an audition item, not a defect.
- **D5 Settled fast paths** (research Q1). Off settled → the bus stays the dry signal while the SVF state still updates. LP settled / HP settled → write the tap directly, with no 0·x terms. Otherwise the full 3-tap mix.
- **D6 Integer fade countdown** (research Q4, P6, P7). `fadeLeft` / `fadeInv`; the gain is `fadeLeft·fadeInv`. A voice starts fading **once**. A choke or CC on an already-fading voice never restarts its fade. `fadeN = ceil(kFadeMs·fs/1000)` = 133 / 144 / 288 at 44.1 / 48 / 96 k.
- **D7 Attack shape** `env_i = min(1, (i+1)/Na)`, with `Na = round(A_eff·fs/1000)` and `A_eff = startFrac > 0 ? max(A, 1) : A`. Na = 0 starts in Decay or Hold at gain 1. Decay `coef` is computed in double and stored as float. The tail is `envStep = env/Nt` with Nt = round(0.001·fs). Flush to 0 below 1e-6.
- **D8 End fade is stateless** from `pos`: `endG = min(1, remaining·endFadeInv)`, where `remaining` **includes the current frame** (P12), so the gain is never 0 on a played frame.
- **D9 Coefficient cadence is per pad and persistent** (P4). `coefCountdown` survives across chunks and is set to 0 on idle entry (P11). Each update calls `cutoff.skip(16)` / `reso.skip(16)`.
- **D10 Idle detection uses pre-Level** `max(|yL|,|yR|)` and counts only while the pad has no active voice. A trigger resets the count (P10).

---

## Tasks

**Roles.** **[agent]** = dsp-agent writes files (no Bash). **[run]** = the execute session runs commands, builds and commits. **BG** = `run_in_background`, log to `$S/<name>.log`. `$S` = the executing session's scratchpad. Paths are relative to `plugins/O-simpleDrumMachine/` unless they start with `scripts/`, `build/`, `../` or `~`.

### Wave 0 — pre-flight

**T1. Pre-flight** [run] — Depends on: none. Output `$S/preflight.txt`. Any mismatch → STOP.
- `shasum -a 256` parameter-spec = `ecd25c43…b2776d`; ARCHITECTURE = `07f920d8…d60ee`.
- Baseline from HEAD: build `render-harness`, `state-check`. Expect render-harness 14/14, state-check 8/8. Save to `$S/baseline-harness.txt`; these numbers are the regression reference.
- Record the pluginval L10 VST3 wall time from `gates/pluginval-vst3.txt` (2.1: 1.19 s).
- `git branch --show-current` = `main`; `git status --short` → `$S/git-status-T1.txt`. Everything outside `plugins/O-simpleDrumMachine` is foreign. At plan time that is `.claude/agent-memory/*`, `.claude/compaction-snapshot.md`, `.planning/state.json`, `.planning/phases/31-*`, `modules/registry.yaml`, and untracked files under O-GrainScatter / O-GranulatorInstrument.

**T2. Record A4 + A5** [agent] — Depends on: T1.
- In `CONTEXT-2.2.md`, append "Amendments (plan phase)":
  - **A4** (D1): the k map. Amends ARCHITECTURE §5 and the Algorithm Details SVF.
  - **A5** (D2): choke dispatch before the empty-sample return. Amends parameter-spec §12 "DSP Usage" by clarification only; the spec file is not edited.
  - D3, the margin rule.
- ARCHITECTURE.md and parameter-spec.md are not edited.

### Wave 1 — engine

**T3. Params plumbing** [agent] — Depends on: T1.
- `DrumEngine::PadParams` gains `attack` (ms), `decay` (ms), `filterType` (int 0..2), `cutoff` (Hz), `reso` (%) and `choke` (int 0..4, 0 = Off).
- `PluginProcessor::readEngineParams` (the "not wired until 2.2" note at `:459`) reads them from the existing atomics. Choice values are rounded and clamped. Floats are passed raw; sanitising lives in the engine (T6).
- Latch once per sub-slice, as 2.1 does. No APVTS listeners; no parameter writes another parameter.

**T4. Voice envelope + fades** [agent] — Depends on: T3.
- Add the RESEARCH Q4 fields to `Voice` (`DrumEngine.h:160-174`): `env, envStep, decayCoef, envLeft, stage {Attack, Decay, Hold, Tail}, endFadeInv, fadeLeft, fadeInv, fading`.
- Latch at trigger:
  - A_eff, Na, coef (D7). `stage = Hold` when D ≥ 4999.5 (Full).
  - `endFadeInv = needsEndFade[dir < 0] ? 1/(0.001·fs·|inc|) : 0`, in level frames.
- Per output sample: `g = velGain · env · (fading ? fadeLeft·fadeInv : 1) · endG` (D8). Then advance the envelope.
- The voice ends when it leaves the sample, the tail reaches 0, `fadeLeft` reaches 0, or `env < 1e-6`. `renderVoice` returns `finished`, which replaces the position test at `DrumEngine.cpp:570-573`.
- `startFade (Voice&)`: no-op if the voice is already fading (D6). `fadeN == 0` (test seam) → `endVoice` at once, which is the 2.1 behaviour and the negative control.
- Recompute `fadeN`, `Nt` and the floor samples in `prepare`.

**T5. Dispatch: retrigger, choke, fade-all** [agent] — Depends on: T4.
- **trigger (pad, vel)**:
  1. Choke dispatch first (D2). If `choke ≠ 0`, call `startFade` on the active voices of every *other* pad whose `choke` equals this one. Use this slice's latched params (Q3).
  2. Empty-sample return.
  3. Retrigger: `startFade` the pad's non-fading active voice. Take `nextSlot`; if it is still active (fading), `endVoice` it (cut from its near-zero gain). Start the new voice there.
  4. Reset the pad's idle count.
- **fadeAll()** replaces the `allStop()` stub (`DrumEngine.cpp:397`). It calls `startFade` on every active voice. CC 120 **and** CC 123 both route here (`PluginProcessor.cpp:528-529`). Keep `stopAllVoices()` (hard) for `prepare` only.

**T6. Pad-bus SVF + smoothers** [agent] — Depends on: T3.
- Per-pad POD: `float ic1[2], ic2[2], a1, a2, a3, k; int coefCountdown, quiet; bool idle;`. Update equations exactly as in RESEARCH "Recommended implementation". `g = tan(π·fc/fs)`, and k from D1. Compute a1..a3 from one (g, k) pair per update.
- Smoothers per pad:
  - Cutoff: Multiplicative, 20 ms. Target `jlimit(20, 0.45·fs, finiteOr(v, 1000))`. Clamp the **target**.
  - Reso: Linear, 20 ms, on `jlimit(0, 1, finiteOr(v, 0)/100)`.
  - Taps: gOff / gLP / gHP, Linear, 10 ms, from `jlimit(0, 2, round(finiteOr(raw, 0)))` (D4).
  - Every one goes through `finiteOr` before `setTargetValue` (P8) and joins the `pendingSnap` branch (`DrumEngine.cpp:358-374`).
- Strip order per pad:
  1. NaN scrub of the SVF state, counting `++scrubCount`.
  2. Voices → bus.
  3. SVF + taps with the D5 fast paths. The coefficient cadence follows D9.
  4. Idle count (D10). After 64 quiet samples: zero the state, set `idle`, set `coefCountdown = 0`.
  5. Level × Pan, the 2.1 code unchanged.
- Idle pads `skip(n)` all seven smoothers (the 2.1 policy).
- `prepare`: zero all SVF state; `idle = true`, `quiet = 0`, `coefCountdown = 0`.
- No allocation anywhere in `render`.

**T7. Test seams** [agent] — Depends on: T4, T5, T6.
- Harness-only public methods on `DrumEngine`, alongside `getEngine()`:
  - `setFadeMsForTesting(double)` (0 = hard cut).
  - `setTapSmoothMsForTesting`, `setCutoffSmoothMsForTesting` (0 = step).
  - `setStartFloorMsForTesting`.
  - `setCoefIntervalForTesting(int)` (1 = the same-motion reference).
  - `getSvfStateForTesting(pad)`, `poisonSvfStateForTesting(pad)`.
  - `getScrubCount()`, `activeVoiceCount(pad)`.
  - `clearPadForTesting(pad)`, for the D2 empty-pad row. It nulls `padSample[pad]` and retires the old sample through the retire list.
- Each seam sets a plain member read in `prepare` or `render`. Nothing in the plugin build calls them.

### Wave 2 — render harness

**T8. Re-baseline + extend 2.1 rows** [agent] — Depends on: T7.
- **H4:** give the generated noise a 2 ms raised-cosine tail, so `needsEndFade` is false and `bitExactVsL0` plus the three dust arms stay literal (RESEARCH Q6).
- **H3 / H7(b):** update the docstrings to note the 1 ms Start-floor ramp. The assertions stay lag-only.
- **H10:** add LP/HP, Reso, A/D and choke on several pads to `h10Params`, all set before `prepare`. Bit-invariance across block sizes must hold. No automation (P5).
- **H12:** add filters, retriggers inside 3 ms, chokes and CC 120 to the dense blocks. Still advisory (WARN) until 2.3.
- Filter rows use a fresh `Rig`, never a `cc(0,120)` reset (P13).

**T9. New rows H13–H20** [agent] — Depends on: T7.
- RESEARCH "Harness probes" specs are verbatim, including every liveness check and negative control. Summary:
  - **H13 envelope (DSP-03):** (a) D 100 → −30.00 ±0.05 dB at 50 ms; ≤ 0.5·0.001 over [4800, 4848); exact 0 after; voice count 0. Repeat at 44.1 / 96 k. (b) Full is bit-identical to the source; D 4999 ends ≥ 5 dB lower. (c) A 10 ms ramp exact. (d) The Start 50 % floor ramp; Start 0 / A 0 `out[0]` bit-equal. (e) Tune −24, D 100 still ≤ −60 dB at 100 ms of output time.
  - **H14 end fade:** an abrupt DC source fades over the last 48 samples, forward and reverse; `lastNonZero` is unchanged. A pre-faded source is bit-identical. A factory pad on Reverse shows the fade.
  - **H15 SVF response (DSP-05):** Welch |Sxy|/Sxx on seeded noise. LP and HP at 1 kHz, Reso 0 → −3.01 ±0.5 dB. Reso 100 → LP@fc +20 ±0.5 dB (k-map liveness). Clamp gate: at 44.1 k, Cutoff 20000 is bit-identical to 19845; NC at 48 k must differ.
  - **H16 Off identity + NaN:** (a) Off → LP → Off is bit-identical to the source × gain after 10 ms + 1 block; the next hit equals a never-filtered render. (b) Poison under Off: output is bit-identical. Then LP: finite within 1 block, `scrubCount == 1`.
  - **H17 choke (FUNC-07):** 46 sounding, 42 at Level −∞, Filter Off. 46 is exactly 0 from event + N and non-zero at N − 1, at blocks 512 / 37 / random. 44 is also choked. A group-2 pad and the kick are bit-identical to a render without note 42. Self-retrigger takes the retrigger path. CC 120 ≡ CC 123 bit-identical; a second CC mid-fade keeps the gain monotone (P6). **D2 row:** after `clearPadForTesting(7)`, note 42 still chokes 46.
  - **H18 ring + wake:** four hits inside 3 ms → the oldest slot is cut, the output stays finite, and the voice count is ≤ 3. Fade × envelope: an outgoing voice mid-attack fades from its current env (no jump). Idle wake: change Cutoff while idle, then hit → the first coefficient update uses the new cutoff (P11). A Level −∞ pad mid-voice does not idle (P10).
  - **H19 click gate (QUAL-02):**
    - Local 5 ms-frame κ. The stimulus is a tone at fs/48 with events at (m + ¼) periods (P1, P2).
    - Rows: retrigger 1/64 @120; choke; CC fade-all; Start > 0 (9 phases); Type LP↔HP, HP↔Off @ 4 k and Off→LP @ 250, at Reso 0 and 100; cutoff jump vs the same-motion `setCoefIntervalForTesting(1)` render (vs-static is INFO, P3).
    - Run at 44.1 / 48 / 96 k for retrigger, choke and Start.
    - Verdict ≤ 2.0×. Each row's NC (the seam set to 0) must read ≥ 10×, or the row FAILs as vacuous. Apply the D3 rule for the Type rows.
  - **H20 QUAL-01 sweep:**
    - At 44.1 / 48 / 96 k, 8 s each: random host blocks 1..4096; 1–20 raw writes per block over all 193 params (full range); dense notes plus CC 120/123; pinned extremes.
    - Assert: finite; |x| < 1e3; 0 subnormal output samples; 0 subnormal or non-finite SVF state; `scrubCount == 0` (P9).
    - Arm B: FTZ off via `disableDenormalisedNumberSupport(false)`.
    - Arm C: NaN/inf into each float param, then restore. The render equals a fresh instance with the same params.
    - Wall time is INFO.

**T10. Audition WAV (no pause)** [agent] — Depends on: T9.
- Add a `--audition` flag to the render-harness. It writes `tests/render-harness/out/audition-2.2.wav` (48 k / 24-bit / stereo) with:
  - a snare roll retriggered at 1/64;
  - closed → open → closed hat chokes;
  - a decay sweep 10 ms → Full on the snare;
  - LP and HP cutoff sweeps on noise and on the kit loop at Reso 0 / 50 / 100;
  - one Reso-100 LP↔HP flip (the D4 dip).
- Add `tests/render-harness/.gitignore` containing `out/`.
- Print the segment timestamps. **Execute does not wait for a listen.** The ear check is a non-blocking verify item.

### Wave 3 — build, gates, commit

**T11. Build + gate battery** [run] — Depends on: T8, T9, T10.
- Configure non-destructively (`cmake -S . -B build`, never `--reconfigure`). BG builds: `O-simpleDrumMachine_VST3 _AU`, `state-check`, `render-harness`.
- Install with `./scripts/build-and-install.sh O-simpleDrumMachine` (Phase 4 dual-variant sweep).
- Gates → `.planning/stages/2-dsp/gates/` (overwrite the 2.1 files; git keeps history):
  - render-harness, all rows PASS (14 regression + H13–H20), with the per-row κ / NC table;
  - state-check 8/8;
  - pluginval L10 VST3 + AU SUCCESS, with wall time vs 1.19 s (flag if > 2×);
  - `auval -v aumu OsDm OuDv` SUCCEEDED;
  - `node scripts/check-i18n.js` PASS.
- Run `render-harness --audition` and record the path.
- Any FAIL → fix and re-run. Never loosen a threshold. If a threshold looks wrong, STOP and report the measured value (D3 is the only pre-approved fallback).

**T12. Bookkeeping + commit** [run] — Depends on: T11.
- Write `SUMMARY-2.2.md`: tasks, deviations, A4/A5, the gate results, the κ/NC table, the H20 scrub and subnormal counts, the H12 alloc count, pluginval wall time and the audition path.
- Human items for verify: the audition ear check; P14 (CC 123 fade resuming after a host idle).
- STATUS.md → `stage_2_2_execute_complete`.
- Re-check `git branch --show-current` + `git status --short` immediately before the commit. Commit path-scoped: `git commit -- plugins/O-simpleDrumMachine`. Never `-A`; never `modules/registry.yaml`. `tests/render-harness/out/` must not be staged.

---

## Dependency graph

```
T1 ─┬─ T2
    └─ T3 ─┬─ T4 ─ T5 ─┐
           └─ T6 ──────┴─ T7 ─┬─ T8 ──┐
                              └─ T9 ─ T10 ─┴─ T11 ─ T12
```

## Success criteria

- [ ] Decay 100 ms ≤ −60 dB at 100 ms past the attack (44.1 / 48 / 96 k, and at Tune −24); Full plays the whole sample bit-exact (DSP-03).
- [ ] The end-of-sample 1 ms fade applies only when `needsEndFade` is set; lengths unchanged.
- [ ] LP and HP at 1 kHz read −3 dB ±0.5 on noise at Reso 0, and +20 dB at Reso 100; settled Off is bit-identical to the unfiltered path (DSP-05, A4).
- [ ] Pad 42 silences 46 (and 44) exactly N samples after the event at any block size; other pads are untouched; an empty pad still chokes (FUNC-07, A5).
- [ ] CC 120 and CC 123 give identical 3 ms fade-alls; fades never restart.
- [ ] Click gate ≤ 2.0× for retrigger, choke, fade-all, Start > 0, Type flips and cutoff jumps, with every NC ≥ 10× (QUAL-02).
- [ ] 193-param random sweeps at 3 rates: finite, bounded, 0 subnormals, `scrubCount == 0`, including with FTZ off (QUAL-01).
- [ ] 2.1 rows H1–H12 pass (H4 re-baselined per Q6); state-check 8/8; pluginval L10 VST3 + AU; auval; check-i18n.
- [ ] Audition WAV written; ear check queued for verify.

## Risks

| Risk | Mitigation |
|---|---|
| Type-flip κ lands at 2.0–2.5× in C++ | D3: compare against both held states; > 2.5× → STOP |
| Block-size dependence from smoother `skip` or the coefficient counter | D9 persistent counter; H10 runs settled only (P5) |
| The NaN scrub hides a sanitiser leak | `scrubCount == 0` in H20; poison liveness in H16 (P9) |
| A 2.1 regression from the end fade or the Start floor | The H4 re-baseline is planned; T1 baseline numbers kept for comparison |
| An SVF tail leaks between harness rows | Fresh `Rig` for filter rows (P13) |
| An NC reads vacuous (tone phase) | Events at (m + ¼) periods; NC ≥ 10× liveness per row (P2) |
