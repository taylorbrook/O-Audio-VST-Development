# Stage 2.2: DSP — Shaping, retrigger, choke — Context

## Discussion Summary

**Date:** 2026-11-19
**Participants:** User, Claude
**Phase goal (ROADMAP 2.2):** the complete per-pad sound: AD envelope, SVF, click-free retrigger and choke.
**Requirements:** DSP-03, DSP-05, FUNC-07, QUAL-01, QUAL-02

## Requirements Confirmed

ARCHITECTURE components 2, 4 and 5 (plus Algorithm Details: Envelope, SVF, Choke / retrigger fade) are the contract. CONTEXT-2.1 amendments A1–A3 still apply. No DSP choices are reopened.

- **AD envelope (DSP-03):** custom per voice, not `juce::ADSR`.
  - Linear attack 0–100 ms in output time. A = 0 starts at gain 1. When Start > 0 the attack is floored at 1 ms.
  - Exponential decay to −60 dB over D ms, timed from the end of the attack: `coef = exp(ln(0.001)/(D·fs))`. Below 0.001 the gain runs a 1 ms linear tail and the voice ends.
  - When D ≥ 4999.5 ("Full") there is no decay stage. The voice ends at the sample end.
  - A and D are latched at trigger. Flush to 0 below 1e-6.
- **End-of-sample fade:** wire up the `needsEndFade[0/1]` flags that 2.1 already computes in `SampleData` ("applied from 2.2"). It is a 1 ms fade at the forward or reverse end.
- **Retrigger (D2):** 3 ms linear fade of the outgoing voice. The new voice takes the oldest ring slot. A slot that is still fading is cut from its near-zero fade gain.
- **Choke (FUNC-07):** read at trigger. Pad *p* in group g ≠ Off gives every *other* pad in g a 3 ms fade on its active voice. A pad never chokes itself through the group path.
- **CC 120 / 123 (user):** **both** do a 3 ms fade-all and replace the 2.1 hard-stop stub (`DrumEngine.cpp:397`). Hosts that send CC 123 on transport Stop will therefore cut ringing tails. That is intended: Stop means silence, as on hardware.
- **One fade constant:** `kFadeMs = 3.0` for retrigger, choke, and CC 120/123. `fadeStep = 1/(kFadeMs·fs/1000)`.
- **Pad-bus SVF (DSP-05, D7):** custom Cytomic TPT, one stereo SVF per pad after the voice sum. LP and HP come from one state update.
  - Output `y = gOff·x + gLP·lp + gHP·hp`, with the tap gains crossfaded over 10 ms. Off is the dry tap, never a parked filter.
  - Cutoff is log-smoothed over 20 ms, clamped to ≤ 0.45·fs, with coefficients recomputed every 16 samples. `k = 2(1 − 0.95·res)`, giving Q 0.707 → ≈10 with no self-oscillation.
  - Idle detection: |out| < 1e-6 for 64 samples, then zero the state and go idle. Add a per-block NaN scrub of the SVF state.
- **Sanitising (QUAL-01):** `std::isfinite` on every smoother target before `setTargetValue`. `SmoothedValue::reset()` does not clear a NaN.

## Constraints Identified

- Zero allocations on the audio thread. Everything is sized in `prepareToPlay`, and the SVF and envelope are POD.
- **Smoother policy for idle pads stays as in 2.1:** idle pads `skip()` their smoothers, so results don't depend on how blocks are split. The new cutoff, reso and tap-gain smoothers follow the same rule. As a result, changing Cutoff or Type while a pad is idle produces no audible glide on the next hit.
- **Filter tail after a choke:** the choke fades the *voice*. The pad-bus SVF then rings out naturally at high Reso, about 20 ms at Q 10 at 1 kHz. That is not a click, and the choke gate runs with Filter Off. Don't reset the SVF on a choke, because that would click.
- No parameter writes another parameter. There are no APVTS listeners on the audio path.
- Path-scoped commits (`plugins/O-simpleDrumMachine`), per repo CLAUDE.md.

## Approach Decisions

| Decision | Choice | Rationale |
|----------|--------|-----------|
| Engine design | ARCHITECTURE §2/§4/§5 as written | Contract file, already researched |
| CC 123 | Same as CC 120: 3 ms fade-all (user) | Stop = silence, matches hardware |
| Listen checkpoint | **Audition WAV rendered, no pause** (user) | The click and decay gates are objective. The ear check is a non-blocking verify human item |
| Audition content | Snare-roll retrigger at 1/64, closed→open hat choke, decay sweep 10 ms → Full, LP and HP sweeps at Reso 0 / 50 / 100 | Covers every audible 2.2 behaviour in one file, written to the gitignored `out/` dir |
| Test harness | Extend `tests/render-harness/` with the ROADMAP 2.2 probes | Same harness as 2.1 (14 probes), so it doubles as a regression check |
| Click gate | Local 5 ms-frame κ / max-\|d2\| ratio, toggled vs held. Negative control: `kFadeMs = 0` must FAIL | MEMORY pattern_click_kappa_masked_by_level_change, pattern_gate_stimulus_below_threshold_is_vacuous |
| QUAL-01 sweep | Full-range random sweeps of all 193 params at 44.1 / 48 / 96 k. No NaN/inf, no denormal CPU spikes | ROADMAP 2.2 test criteria |

## Test Criteria (from ROADMAP 2.2)

- [ ] Decay 100 ms: output ≤ −60 dB at 100 ms past the attack. Decay Full plays the whole sample (DSP-03).
- [ ] Filter: LP 1 kHz is −3 dB ±0.5 at 1 kHz on noise, and HP mirrors it. Once settled, Off is bit-identical to the unfiltered path (DSP-05).
- [ ] Choke: pad 42 kills pad 46's tail within 3 ms + 1 block. Pads outside the group are unaffected (FUNC-07).
- [ ] Click gate: retrigger at 1/64, choke, Filter Type flips (deep LP ↔ deep HP ↔ Off), cutoff sweeps, and Start > 0 hits, with the negative control (QUAL-02).
- [ ] Random sweeps of all 193 params at 44.1 / 48 / 96 k: no NaN/inf, no denormal spikes (QUAL-01).
- [ ] Regression: 2.1 render-harness probes H1–H14 still pass, plus state-check, pluginval L10 VST3 + AU, and auval.

## Open Questions (for research)

- **Off bit-identity:** with `gOff = 1, gLP = gHP = 0` settled, is `y = 1·x + 0·lp + 0·hp` bit-exact in float? It isn't if lp or hp is non-finite or the sum is reordered. A settled fast path that copies x is probably needed. Confirm against the 2.1 strip code.
- **Tap-gain crossfade law:** linear vs equal-power across Off↔LP↔HP. LP+HP ≠ x at resonance, so check the mid-crossfade level dip or bump at Reso 100.
- **Choke latency bound:** "3 ms + 1 block" assumes the choke is applied at the trigger's sample offset inside the sub-sliced render. Confirm the 2.1 router already places it there.
- **Envelope × retrigger interaction:** the outgoing voice's fade multiplies its current envelope gain (fade × env). Confirm there is no extra state.
- **Denormals in the SVF ring-out:** with `ScopedNoDenormals` plus the idle zeroing, is a per-sample flush needed? Probably not, so measure it.
- **Start > 0 floor at A = 0:** this changes 2.1 behaviour, where Start > 0 had no floor. Re-baseline any 2.1 probe that checks onset samples.

## Next Phase

Ready for: research phase (Stage 2.2)

## Amendments (plan phase)

Recorded 2026-11-20 from PLAN-2.2 D1–D3. `research/ARCHITECTURE.md` (checksum-locked) and `parameter-spec.md` (LOCKED) are **not** edited; where they and this section differ, this section wins for Stage 2.2 onward. CONTEXT-2.1 A1–A3 still apply.

### A4 — Resonance → k map (RESEARCH F1 → PLAN D1, user-approved 2026-11-20)

**Amends:** ARCHITECTURE §5 "Resonance" and Algorithm Details "SVF" (`k = 2(1 − 0.95·res)`), and the `k` formula in the CONTEXT summary above.

- `k = √2 + (0.1 − √2)·res`, with `res = Reso% / 100` (linear in k).
- Q = 1/k = 0.707 / 1.32 / 10 at Reso 0 / 50 / 100 %. LP (and HP) at fc read −3.01 / +2.42 / +20.0 dB.
- Why: in the Simper form used here (`hp = x − k·v1 − v2`), Q = 1/k. The contract formula gives Q 0.5 at Reso 0 (−6.02 dB at fc), which contradicts its own "Q 0.707 at 0 %" and fails the ROADMAP "−3 dB ±0.5" test by construction. A4 makes the stated Q range (0.707 → 10, no self-oscillation) true.
- Gate: H15 (LP/HP −3.01 ±0.5 dB at Reso 0; LP@fc +20 ±0.5 dB at Reso 100 as the k-map liveness).

### A5 — Choke dispatch before the empty-sample return (RESEARCH F2 → PLAN D2, user-approved 2026-11-20)

**Amends (clarification only):** parameter-spec §12 "DSP Usage" for Choke Group, and ARCHITECTURE §2 "Choke". The spec file is not edited.

- `trigger (pad, vel)` runs the choke dispatch **first**: if the pad's choke group g ≠ Off, every *other* pad whose group is g starts its 3 ms fade. Only then does an empty pad (no published sample) return.
- So a pad in a group silences the rest of the group even when it has no sample, as on hardware, consistent with "empty pads still flash".
- Reachable only from 2.3 on (pads can be emptied then). Covered now by H17's D2 row through the harness-only `clearPadForTesting` seam.

### D3 — Click-gate margin rule (RESEARCH OPEN-3, user-approved 2026-11-20)

- The QUAL-02 verdict limit stays **≤ 2.0×** for every H19 row. It is never widened.
- Only for the H19 **Filter Type flip** rows: if a row reads 2.0–2.5× against the plain held reference, it is re-measured as max|Δ²| against **both** held states (the louder of the two — the full-feature κ) and judged against the same 2.0× limit.
- Above 2.5× on the both-states measure → STOP and report the measured value; no fallback is pre-approved.
