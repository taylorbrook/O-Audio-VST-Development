---
plugin: O-simpleDrumMachine
stage: 2
phase: "2.2"
title: "Shaping, retrigger, choke — execute summary"
date: 2026-11-20
status: execute_complete
requirements: [DSP-03, DSP-05, FUNC-07, QUAL-01, QUAL-02]
---

# Stage 2.2 SUMMARY — shaping, retrigger, choke

Every pad now has its full sound: AD envelope, a 1 ms end-of-sample fade, a 3 ms retrigger fade, choke groups, CC 120/123 fade-all, and a pad-bus TPT SVF (Off/LP/HP) with smoothed taps and cutoff. All 12 PLAN tasks are done. Every gate passes: render-harness 27/27, state-check 8/8, pluginval L10 VST3 and AU, auval and check-i18n.

## Tasks

| Task | Result |
|---|---|
| T1 pre-flight | Checksums matched (parameter-spec `ecd25c43…`, ARCHITECTURE `07f920d8…`). On `main`. Baseline at HEAD: render-harness 14/14, state-check 8/8. 2.1 pluginval VST3 wall time 1.19 s. Stage gate: all critical checks passed (schema skipped, build, pluginval). |
| T2 | CONTEXT-2.2.md gained "Amendments (plan phase)" with A4 (k map), A5 (choke before the empty return) and the D3 margin rule. ARCHITECTURE.md and parameter-spec.md are unchanged. |
| T3 | `PadParams` has attack, decay, filterType, cutoff, reso and choke. `readEngineParams` reads them; the `choiceIndex` helper clamps before `lround`, and NaN maps to 0. |
| T4 | Voice envelope (Attack/Decay/Hold/Tail), a stateless end fade (D8), the integer fade countdown (D6), and `renderVoice` returning `finished`. |
| T5 | `trigger` runs choke → empty return → retrigger → idle reset. `fadeAll()` replaces `allStop()`, and CC 120 and CC 123 both route to it. `stopAllVoices()` is now used only by `prepare`. |
| T6 | Per-pad stereo TPT SVF. k = √2 + (0.1 − √2)·res. Seven smoothers per pad, all through `finiteOr`. D5 fast paths, the persistent coefficient countdown (D9), idle detection (D10) and a NaN scrub. |
| T7 | Test seams, used only by the harness. |
| T8 | H4 re-baselined with a pre-faded noise tail. H3/H7 docstrings updated. H10/H12 extended with filters, A/D, chokes, retriggers and CC 120/123. |
| T9 | New rows H13–H20; H19 prints 6 rows. |
| T10 | `--audition` writes `tests/render-harness/out/audition-2.2.wav`. `out/` is gitignored. |
| T11 | Build, install (`build-and-install.sh`, dev variant) and the gate battery, all green. |
| T12 | This summary, the STATUS update and a path-scoped commit. |

## Deviations

1. **H4/H13 pre-faded tail.** A 2 ms raised-cosine taper alone left the last 1 ms near −12 dB, so `needsEndFade` stayed true. `preFadeTail()` also scales the last 2 ms by 1e-3. The last frame stays non-zero, so H4's lengths hold. H4 now also fails if `needsEndFade[0]` is set.
2. **The envelope is double, not float (D7).** A float decay coefficient raised to the ~4800th power drifts by about 1.4e-4 relative, which is more than H13's margin. Output samples are still float.
3. **Idle counting is per sample** from the sample after the last voice ends. This keeps H10 bit-invariant across block sizes.
4. **H19 retrigger spacing is 1500 samples at every rate** so that each retrigger lands on a tone peak. That is exactly 1/64 at 120 BPM only at 48 k.
5. **The H19 cutoff NC jumps 20 → 20000 Hz**, because the parameter maximum is below 0.45·fs at 48 k.
6. **H14 factory row uses the pad with the loudest frame 0 (pad 6, −7.24 dB), not the snare.** RESEARCH assumed every factory frame 0 was above −8 dBFS, but the snare's is −31 dB. The −8 dBFS liveness floor is unchanged.
7. **H19 click-cutoff has one NC per row, at Reso 0 (approved by the user on 2026-11-20).** The Reso 0 upward jump reads 18.3×, above the 10× floor. Reso 100 reads 6.6× (modelled 7.6×) and is printed as INFO. The verdict limit is unchanged.
8. **H20 arm B fires its triggers at block start**, because the engine API has no sub-slicing. Arm C injects NaN, +inf and −inf into all 145 float params at all three rates.

## Gate results (`gates/`)

| Gate | Result |
|---|---|
| render-harness | **27/27 PASS**: the 14 regression rows plus H13–H20, with H19 as 6 rows |
| state-check | 8/8 |
| pluginval L10 VST3 | SUCCESS, 1 s wall (2.1: 1.19 s) |
| pluginval L10 AU | SUCCESS, 3 s wall |
| auval `aumu OsDm OuDv` | AU VALIDATION SUCCEEDED |
| check-i18n | ALL CHECKS PASS |

Regression notes:
- H3 correlation is now 0.993 / 0.971 and H7 is 0.99985 / 0.992. This comes from the 1 ms Start floor and the reverse end fade. Lags are unchanged and the thresholds are untouched.
- H10's peak rose to 10.95 dB because of the added Reso and filters. It is still bit-identical across block sizes.

### Key readings

- **H13 envelope:** D100 reads −30.000 dB at 50 ms at 44.1, 48 and 96 k, and −60.01 dB after 100 ms at Tune −24. Full is bit-identical. The A10 ramp error is 1.4e-8.
- **H15 SVF:** LP / HP 1 k at Reso 0 read −3.00 / −3.01 dB. At Reso 100, LP reads +20.02 dB. Clamp gate is bit-identical at 44.1 k, and the 48 k NC differs.
- **H17 choke:** pads 46 and 44 are exactly 0 from event + 144 (48 k), at block sizes 512, 37 and random. The kick and the group-2 pad are bit-identical. An empty pad 42 still chokes (A5).

### κ / NC table (H19, limit ≤ 2.0×, NC ≥ 10×)

| Row | 44.1 k | 48 k | 96 k | NC |
|---|---|---|---|---|
| Retrigger | 1.11× | 1.13× | 1.00× | 56.6 / 59.5 / 59.5× |
| Choke | 1.71× | 1.72× | 1.55× | 160.5 / 170.2 / 240.5× |
| CC fade-all | — | 1.72× | — | 170.2× |
| Start > 0 (worst of 9 phases) | 1.40× | 1.43× | 1.03× | 33.8 / 36.1 / 35.5× |
| Type flips (Reso 0 / 100) | — | 1.07–1.88× | — | 35.5–209.1× |
| Cutoff jump vs K=1 | — | 1.00–1.09× | — | 18.3× (Reso 0); Reso 100 6.6× INFO |

The D3 fallback was not needed; the worst Type flip read 1.88×.

### QUAL-01 (H20) and allocation (H12)

- **H20 at 44.1, 48 and 96 k, arms A, B (FTZ off) and C (NaN/inf):** 0 non-finite samples, 0 samples ≥ 1e3, 0 subnormal output samples, 0 bad or subnormal SVF states, `scrubCount` 0. Restored renders are bit-identical to a fresh instance. Wall time is 17–47 ms per 8 s (INFO).
- **H12:** 0 allocations in 199 armed blocks with filters, retriggers, chokes and CC 120/123. The hook is live.

## Audition

`tests/render-harness/out/audition-2.2.wav`: 48 k / 24-bit / stereo, 51.1 s, normalised to −1 dBFS from a raw peak of +8.84 dBFS.
- It covers the snare roll at 1/64, the hat chokes, the decay sweep, LP and HP sweeps on noise and on the kit at Reso 0 / 50 / 100, and a Reso-100 LP↔HP flip.
- Run `render-harness --audition` to regenerate it; segment timestamps are printed.

## Human items for verify

- [ ] Audition ear check. Listen for clicks at retriggers, chokes and Type flips, and expect the D4 dip of about −5.6 dB for 10 ms at the Reso-100 flip.
- [ ] P14: check that a CC 123 fade resumes cleanly after the host has idled.
