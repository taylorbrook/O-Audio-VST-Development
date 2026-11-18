# Summary: Dynamic EQ on Bell and Shelf Bands

**Plugin:** O-ParametricEQ
**Milestone:** dynamic-eq
**Created:** 2026-11-17
**Phase:** Execute

## Implementation Summary

**Version:** 0.11.0 → 0.12.0 (MINOR; stateVersion 2; no tag, no push)
**Domain:** mixed (DSP 9 / GUI 6 / Polish 2) · **Agent:** general-purpose

120 hint-2 params (`bNN_dyn_range / threshold / auto / attack / release` × 24) drive a per-band internal detector that moves a signed ±30 dB offset above threshold on Bell / LS / HS / Tilt, written into `Band::dynOffsetDb` via `SlotBand::setDynOffset` at each control tick with a 0.02 dB deadband. A never-armed band's offset is never written, so range 0 is bit-identical to 0.11.0 (XR-lid 16/16 SHA-equal to 0.5.0, N1e 6274ff9b5b0e488a in every wave and in W9).

## Waves

- **W0** backup v0.11.0 (diff -rq clean, 2333/2333, gitignored); baseline = VERIFICATION-4.2; params-v1.tsv frozen.
- **W1** 120 params, ParamText ms / dynThreshold, stateVersion 2; L1/L1v1/L2/L3/L3au, S1 (≤8 ULP), S6/S6b; check_spec 316. Render 197/0.
- **W2** Dynamics.h, SlotBand seam, processor integration; 31 DY rows with controls; mutants 22/24 (W02a redundancy, W18 defence in depth argued equivalent). Render 225/0 after three Taylor calls.
- **W3** CPU early: G10j 17.56 → 17.43 %, G10k 3.415 → 3.375 %, G10l 1.302 → 1.237 % (G10a 2.796 / 2.789 %). Deadband stays **0.02 dB** (ladder not used).
- **W4** DisplayModel live/span, 316 relays; DM-v1 1203/1203 byte-equal; G9 (b) live/span 2.9e-8 / 6.0e-10 / 1.4e-10 dB, control 7 misses by 65.3 dB. Render 229/0.
- **W5** strip row 2 (129 px strip, edges 0 px), span / live / ring / readout; 4 polish picks; bench E-dyn-* rows; page mutants 9/9 (+ XD control).
- **W6** glossaries first, zh 'mt', fr 8 keys reviewed:false, 3 states appended, overrides 96 skewed.
- **W7** De-ess #14 (0 dB rel by call); FC1 13 v1 dc778e7b20220d2d / 14-table 267bc28be68ae996; FC2d 5.219 / 0.4803 dB; DY-fp 13/13; Factory/ bank-hash 188f32a6de5fe1f1. Render 233/0.
- **W8** OPEQ_VERSION 0.12.0, CHANGELOG [0.12.0], REQUIREMENTS DYN-01..06.
- **W9** binding battery (execute/battery/): see table.

## Taylor calls (all 2026-11-17)

1. S1 ≤ 8 ULP on skewed floats (supersedes ≤ 1 ULP); linear/Bool/Choice exact.
2. Click fix targeted + edit slew: outgoing slot frozen through a crossfade; placement change resets key filter only; 5 ms raised-cosine slew on edits / arm / disarm.
3. Auto fast-start: τ 0.1 s for 0.5 s after a seed (0.5 dB of steady in 0.34 s, was 6.6 s).
4. Re-arm onset scored as detector motion (DY-xga 48/48, worst 1.01x; DY-xg keeps 2x d2 on disarm).
5. The 4 polish picks: selected ring r+5.5; static line α 0.45; ring above halo (even-odd clip); live-gain ghost, never a handle.
6. E-dyn-fps two-tier: fps8 to the 3.3 line (≤17.5/25 ms); fps24 no regression vs W5 (≤24/32 ms).
7. De-ess threshold 0 dB rel (raw −30, was +6 rel).
8. W9: commit execute with E-dyn-fps24 p99 open; verify re-checks on a quiet machine.

## Deviations

Disarm slews to exact 0.0 and resets detector + Auto average; placement keeps envelope; Auto fast start; setAllRandom hint-1 first; "0.0 dB rel" unsigned; L5/S2/S4/S7/XR-pm/FP4 counts → 316; S6b is a script; DY-k / DY-gc stimulus choices; DY-x split (+ xr / xe / kerr / kgc / gs / xga); row-2 column order; strip 129 px (plan ~120); reduced-motion halo outside the ring; E-bind-in reference = stored value; bench fake-home pin 13 → 14; read-only test accessors.

## Mutant scores

W2 first 17/19; W2 after click fix **22/24**; W4 DisplayModel 4/4; W5b page **9/9** (+ XD double-draw control fails fps24).

## CPU

| Mode | W3 | W3 fix | W9 run 1 (load 2.94) | W9 re-run (load 1.55) | Line |
|---|---|---|---|---|---|
| G10a | 2.796 | 2.789 | 2.812 | 2.736 | ≤ 10 |
| G10b | 5.318 | 5.519 | 5.489 | 5.412 | ≤ 35 |
| G10j | 17.56 | 17.43 | 17.48 | 17.46 | ≤ 35 |
| G10k | 3.415 | 3.375 | 3.505 | 3.548 | ≤ 10 |
| G10l | 1.302 | 1.237 | 1.549 | 1.557 | ≤ G10a + 5 (7.736) |
| G10i INFO | 28.0 | 27.99 | 27.93 | 27.65 | — |

W9 run 1: 7/1, the FAIL was the G10d0 synthetic self-check (load-sensitive, VERIFICATION-4.1 issue); re-run 8/0.

## W9 battery (execute/battery/battery.txt)

All rc 0: build-harness (124 objects deleted, 96 rebuilt), dump, sessions-vs-050 16/16, designer 150/0/18, render 233/0, XR-lid 16/16 plain + analyzer, L1v1 196/196, params golden 316, N1e 6274ff9b5b0e488a, S6b, G9 (b) incl. control 7, meter-ballistics, install (0.12.0 -dev VST3 + AU, diff -rq identical, no unsuffixed orphan), pluginval 10 VST3 / AU, auval -v aufx OuPQ OuDv, Factory/ unchanged (14 json, bank-hash 188f32a6de5fe1f1, listing bdc9da75be04d74e before = after, User/ none), check-i18n, fr-lint (plugin + suite), zh-lint (plugin + suite), ui-labels, boot, PN1, WebView2 gate, render --long 233/0, bench builds (clean), g10-rerun.

Not rc 0: bench verdict, **E-dyn-fps24 p99 only** (median 17 ms in every run; every other bench row ALL-PASS Release + Debug, 0 assertions, 0 leaks; E-dyn-fps8 17 / 18 ms).

| Run | Release median / p99 | Debug median / p99 | Machine |
|---|---|---|---|
| 1 | 17 / 42 FAIL | 17 / 45 FAIL | load 1.76 → 4.22 |
| 2 | 17 / 24 PASS | 17 / 38 FAIL (draw p99 31) | mediaanalysisd ~168 % |
| 3 | 17 / 40 FAIL (draw p99 31) | 17 / 24 PASS | after mediaanalysisd quiet; CGPDFService 91 %, Unreal Editor open, load 3.4 |

Bound: ≤ 24 / 32 ms (W5 reference + spread). Runs kept in `execute/battery/bench-run1..3/`.

## Open items (for verify)

1. **E-dyn-fps24 p99** (Taylor call 2026-11-17: commit execute, verify re-checks). Verify re-runs the bench on a quiet machine (Unreal and other heavy apps closed). If it still fails, investigate the draw() p99 spikes (31 ms vs 10 ms in passing runs); first suspect: the per-band curve cache rebuilding many bands in one frame.

## Build status

Backup backups/O-ParametricEQ/v0.11.0/ · build-and-install.sh O-ParametricEQ · Success.

Hands-on list: `execute/HANDS-ON.md`.
