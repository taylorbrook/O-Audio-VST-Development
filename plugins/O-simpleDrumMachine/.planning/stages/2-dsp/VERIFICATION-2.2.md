# Stage 2.2: DSP — Shaping, retrigger, choke — Verification

## Verification Date

2026-11-20 (HEAD 537782f3)

## Goal-Backward Analysis

### Original Goals (CONTEXT-2.2.md, PLAN-2.2.md, ROADMAP Phase 2.2)

1. A custom AD envelope per voice. Decay reaches −60 dB at D ms and Full plays the whole sample. A 1 ms end-of-sample fade applies where `needsEndFade` is set.
2. A click-free 3 ms retrigger into the oldest ring slot.
3. Choke groups read at trigger, dispatched before the empty-pad return (A5). CC 120 and CC 123 both do a 3 ms fade-all.
4. A pad-bus Cytomic TPT SVF (Off/LP/HP) with 10 ms tap crossfades, 20 ms log cutoff smoothing and the A4 k map. Settled Off is bit-exact.
5. Robustness: every smoother target sanitised, no NaN/inf/denormals under full-range sweeps, and no allocations. All 2.1 behaviour preserved.

### Deliverables (SUMMARY-2.2.md + code inspection)

1. `Voice` holds the envelope state, with stages Attack/Decay/Hold/Tail in double. The end fade is stateless, computed from `pos`, and `renderVoice` returns `finished`.
2. `trigger()` runs choke → empty return → `fadePad(pad)` → cut the oldest slot if it is still fading → start the new voice (`DrumEngine.cpp:545`).
3. `startFade` starts a fade at most once (D6). `fadeAll()` replaces `allStop()`, and `PluginProcessor.cpp:546` routes both 120 and 123 to it. `stopAllVoices()` is now used only by `prepare`.
4. `filterPad` (`DrumEngine.cpp:~870`):
   - the D5 fast paths, with mode 0 leaving the bus untouched;
   - a persistent `coefCountdown` (D9);
   - per-sample idle counting after the last voice (D10);
   - a per-chunk NaN scrub, counted.
5. `finiteOr` is applied before every clamp and target, and the cutoff target is clamped to ≤ 0.45·fs. The render harness grew to 27 rows (H13–H20) and gained an `--audition` WAV.

### Goal Achievement

| Goal | Status | Evidence |
|------|--------|----------|
| AD envelope + end fade | ✅ Achieved | H13: D100 −30.000 dB at 50 ms (44.1/48/96 k), ≤ −60 dB at 100 ms at Tune −24, Full bit-identical, A10 ramp error 1.4e-8. H14: the end fade covers the last 48 samples in both directions, and a pre-faded source is bit-identical |
| Click-free retrigger | ✅ Achieved | H19 retrigger 1.11 / 1.13 / 1.00× (limit 2.0×), NC 56–60×. H18: 4 hits < 3 ms cut the oldest slot, ≤ 3 voices, finite |
| Choke + CC fade-all | ✅ Achieved | H17: pads 46/44 are exactly 0 from event + 144 smp at 48 k, at block sizes 512 / 37 / random. Out-of-group pads are bit-identical. CC 120 ≡ CC 123. The empty pad still chokes (A5) |
| SVF | ✅ Achieved | H15: LP/HP 1 k at Reso 0 read −3.00 / −3.01 dB. LP@fc at Reso 100 reads +20.02 dB (A4 liveness). The 0.45·fs clamp gate passes. H16: Off → LP → Off is bit-identical after settle, and the poison scrub is live |
| Robustness / RT | ✅ Achieved | H20: 0 non-finite, 0 subnormal, 0 scrubs at 3 rates, including FTZ off and NaN/±inf injected into all 145 float params. H12: 0 allocations in 199 blocks with filters, chokes and CC. H1–H12 regression rows all pass, and H10 is bit-identical across host block sizes |

## Requirements Verification

**Stage:** stage-2 (phase 2.2 subset)
**Requirements for this phase:** 5 total (2 must, 3 should)

| Requirement | Priority | Status | Acceptance Criteria |
|-------------|----------|--------|---------------------|
| DSP-03: AD envelope | must | ✅ Complete | H13: −60 dB by 100 ms past the attack; Full plays the whole sample bit-exact |
| DSP-05: SVF filter | should | ✅ Complete | H15/H16: −3 dB ±0.5 at fc for LP and HP; Reso range per A4; settled Off is bit-identical |
| FUNC-07: Choke groups | should | ✅ Complete | H17: choke within 3 ms (+0 blocks, applied at the event offset); out-of-group pads are untouched |
| QUAL-01: No artifacts | must | ✅ Complete | H20 full-range 193-param sweeps, plus the H19 click gate |
| QUAL-02: Click-free retrigger/choke | should | ✅ Complete | H19: every row ≤ 2.0× (worst Type flip 1.88×), every NC ≥ 10×. The D3 fallback was not needed |

PERF-01 stays **pending**. H12 now covers triggers and chokes, but "loads" needs the 2.3 async loader. The formal gate is in 2.3.

**Requirements Summary:**
- ✅ Complete: 5 (this phase), 13 overall
- ⚠️ Partial: 0
- ⏸️ Deferred (2.3 / stage 3–4): 11
- ❌ Failed: 0

## Automated Checks

Re-run independently at verify; logs are in `gates/verify/` (`verify.txt` is the digest).

| Check | Result | Notes |
|-------|--------|-------|
| Build VST3 / AU / harnesses | ✅ Pass | `ninja: no work to do` at 537782f3, 0 warnings |
| render-harness | ✅ Pass | 27 pass / 0 fail / 0 warn. Every non-wall-time line is identical to the execute run (deterministic) |
| state-check | ✅ Pass | 8/8 |
| Installed == build | ✅ Pass | `diff -rq` is clean for the VST3 and the component. Only the -dev variant is installed |
| pluginval L10 VST3 | ✅ Pass | SUCCESS. 16.6 s process wall, including launch and scan; this is not comparable to the 2.1 "1.19 s" figure, and no regression is implied |
| pluginval L10 AU | ✅ Pass | SUCCESS, 16.8 s process wall |
| `auval -v aumu OsDm OuDv` | ✅ Pass | AU VALIDATION SUCCEEDED |
| check-i18n | ✅ Pass | Execute-phase run. No UI files changed in 2.2 |
| Static RT inspection | ✅ Pass | `trigger` / `startFade` / `fadeAll` / `filterPad` contain no locks or allocation. The fade is started once (D6). Idle pads skip all 7 smoothers. Choke reads the slice-latched params |

## Human Verification

- [ ] **Audition ear check:** `plugins/O-simpleDrumMachine/tests/render-harness/out/audition-2.2.wav` (51.1 s, normalised to −1 dBFS). Listen for clicks at the 1/64 snare roll, the hat chokes and the Type flips. A dip of about −5.6 dB for 10 ms at the Reso-100 LP↔HP flip is expected (D4).
- [ ] **P14:** in a DAW, check that a transport Stop (CC 123) fade resumes cleanly on the next Play after the host has idled the audio thread.
- [ ] DAW spot check on the -dev instrument: Decay, Attack, Filter and Choke behave as heard in the audition.

## Issues Found

None blocking. Notes:

- **pluginval wall time is not like-for-like with 2.1.** Verify measured the whole process with `/usr/bin/time`. Both runs succeed.
- **Expected regression drift, thresholds untouched.** H3 and H7 correlations moved slightly (0.993 / 0.971, 0.99985 / 0.992) because of the 1 ms Start floor and the reverse end fade.
- **H19 cutoff NC at Reso 100 is 6.6× (INFO).** The Reso 0 NC (18.3×) carries the row's liveness, as the user approved on 2026-11-20.
- **Carried from 2.1:** the retire list still grows until `prepare`; the reaper lands in 2.3.

## Stage Verdict

**Status:** ✅ VERIFIED (phase 2.2 of 3). Human ear-check items are non-blocking.

**Ready for next phase:** Yes, Phase 2.3 (async loader, user files, embedding, voiceRefs + entry-counter reaper, FUNC-06 Missing, formal alloc gate)

**Blockers:** None
