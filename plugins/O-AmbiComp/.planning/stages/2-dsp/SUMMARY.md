# O-AmbiComp — Stage 2 (DSP) Summary

Date: 2026-12-09. Version at end of stage: 0.4.0 (installed as O-AmbiComp-dev).

Every measured number below is copied from the runner's records (`gates-21.txt`, `gates-22.txt`, `gates-23.txt`, and the final-build logs `p23-plain.log`, `p23-f1.log` … `p23-f9.log`, `p23-cpu.log`). Where a number was not in those records it is marked "not recorded".

## 1. What was built

A headless engine (`Source/dsp/`, namespace `AmbiComp`, C++20, no JUCE types) behind the Stage 1 processor shell:

- Linked compressor: SN3D-weighted field-energy detector, O-Comp gain law, floating detector floor, makeup / auto makeup / mix / bypass folded into one scalar gain on one shared delay line of `Lmax` samples.
- Detector options: sidechain HPF / LPF (hand-rolled TPT SVF, corner clamped to 0.45 fs), SC Listen, RMS / Peak, detector source (field / omni), detector order.
- Lookahead true-peak limiter on the per-order norm: 4-phase interpolating detector (D = 12, Kaiser beta 10), deficit-form hold / release, minimum + boxcar gain chain, A/B chains for lookahead changes.

Processing chain: input -> (sidechain copy -> SC HPF -> SC LPF -> per-order detector gains -> field energy -> Peak/RMS level -> floor -> envelope -> gain law -> makeup, mix) -> limiter (true-peak of x*G_m from the undelayed input -> required gain -> hold/release -> min -> boxcar -> A/B blend) -> one scalar `G_out` per sample -> shared delay `Lmax` -> multiply -> SC Listen crossfade -> output.

| Phase | Version | Commit | Rows in the harness at that commit | Result |
|---|---|---|---|---|
| 2.1 Linked compressor core | 0.2.0 | 203effe7 | 295 (Stage 1: 85, Phase 2.1: 210) | all pass, 0 failures |
| 2.2 Detector options | 0.3.0 | e3d7b8ff | 463 (+ Phase 2.2: 168) | all pass, 0 failures |
| 2.3 True-peak limiter | 0.4.0 | 0.4.0 commit: see git log | 669 (+ Phase 2.3: 206) | all pass, 0 failures |

Gate entry: the 1-foundation -> 2-dsp gate PASSED (build, pluginval). Its interactive code-review checkpoint was skipped with a recorded justification (non-interactive session; the focus items concern Stage 2 code).

No tag was created.

## 2. Gate tables

Unless a row says otherwise the values are from the final 0.4.0 build (`p23-plain.log`, 669 rows, all PASS). "At commit" values are from that phase's own record.

### 2.0 Stage 1 rows (85, regression check for the job-file port)

| Rows | Count | Measured |
|---|---|---|
| Parameters and state P1 … P4e | 15 | 19 parameters, type split 12 / 3 / 4, 0 wrong in every row |
| L1 latency at 44.1 / 48 / 88.2 / 96 / 192 kHz | 1 | 221 / 240 / 441 / 480 / 960 |
| G-BUS a / b / c | 3 | wrong = 0 of 20 / 68 / 18 |
| G-SKEW orders 1, 3, 5, 7 x 4 block modes | 16 | skew = 240 on every channel |
| G-NULL orders 1, 3, 5, 7 x 4 block modes x 3 paths | 48 | differing = 0 in every row |
| M1 runtime channel mismatch | 2 | no crash, differing = 0, non-finite = 0 |

### 2.1 Phase 2.1 (210 rows)

| Gate | Rows | Gate value | Measured |
|---|---|---|---|
| G-NULL through the engine, 3 rates x orders 1-7, 16 renders each | 21 | 0 differing | 0 differing, 0 renders wrong of 16 in every row |
| G-SKEW, P-neutral and P-typical, 3 rates x orders 1-7 | 21 | = Lmax | 221 / 240 / 480 on all channels, 0 renders wrong of 8 |
| G-BLK typical and heavy, orders 1-7 | 14 | bit-identical | 0 differing samples, 0 differing tap values |
| G-ROT S1-S4 x typical, heavy, orders 1-7, 20 rotations | 56 | <= 1e-5 | largest row 1.06e-07 (o5 s1 heavy) in the final build; 3.87e-07 at the 0.2.0 commit (row not recorded) |
| G-DIR a collinearity | 21 | <= 1e-6 | largest 1.33e-15 |
| G-DIR b rE direction, worst over decode orders 1…N | 21 | <= 0.1 deg | largest 2.13e-05 deg (o5 s3) |
| G-PROF per-order profile | 7 | <= 0.01 dB | largest 9.7e-07 dB |
| G-PROF front ACN3 / W | 7 | 1.000 within 1e-6 | 1.000000, max deviation 0 |
| G-CAL S5, 10 directions + 5 rotations | 7 | <= 0.01 dB | reads -6.0206 dB (expected -6.0206); largest error 1.1e-06 dB; spread under rotation 0 dB |
| G-GAIN i out == x_d * tap | 7 | 0 differing | 0 differing |
| G-GAIN ii static curve, 1260 points | 7 | <= 0.1 dB | 7.79e-06 dB (worst at T -60, R 10, k 0, level -40 dB) |
| G-GAIN iii silence at T -60, k 20, R 20 | 7 | exact | 0 tap values other than 1.0f of 4800; GR meter 0 dB |
| G-FLOOR onset from silence | 7 | 12.8 +/- 0.2 ms | 12.77 ms (reference model 12.77; a fixed -120 dB floor 19.69) |
| M-METER compressor GR meter vs tap | 7 | <= 0.01 dB | largest difference 2.89e-06 dB |

### 2.2 Phase 2.2 (168 rows)

| Gate | Rows | Gate value | Measured |
|---|---|---|---|
| G-ROT with each detector option (omni, ord2, hpf200, lpf2k, peak, rms, all) | 49 | <= 1e-5 | largest 2.82e-07 (o3 peak) |
| G-NULL with each detector option, 15 renders | 7 | 0 differing | 0 differing |
| G-CAL with each detector option, 35 renders | 7 | <= 0.01 dB | 0.00722 dB (worst option hpf200) |
| G-PROF with each detector option | 7 | <= 0.01 dB | largest 9.41e-07 dB |
| G-GAIN i with each detector option | 7 | 0 differing | 0 differing |
| G-CAL-RMS | 7 | <= 0.01 dB | 6 kHz sine reads -3.0175 dB re its peak (expected -3.0103); S5 reads -0.0003 dB (RMS), +0.0000 dB (peak) |
| G-ORD Auto == 7 == N, != N-1 | 7 | exact | Auto vs 7 = 0, Auto vs N = 0, Auto vs N-1 = 23753 … 23758 tap values differing (order 1: no lower order) |
| G-ORD order 1 on order 7: profile unchanged | 1 | <= 0.01 dB | 9.3e-07 dB |
| G-SCF magnitude, HPF and LPF at 20 / 200 / 2000 Hz | 6 | <= 0.1 dB | largest error 0.0188 dB (200 Hz, both filters) |
| G-SCF shared coefficients, orders 1, 3, 7 | 3 | exact | 0 differing of 2700 / 13500 / 56700 |
| G-CLICK audio steps (table below) | 36 | per row | 1.01 … 1.93 |
| G-CLICK audio sweeps, 5 parameters x orders 3, 7 | 10 | <= 2.0 | 1.00 in every row |
| G-CLICK gain-tap rows (mode, order, source) | 12 | event < F7 | event below F7 by a factor of 8.0 … 1.1e10 |
| G-CLICK gain-tap INFO rows (sc_hpf, sc_lpf, attack, release) | 6 | finite | 1.15e-05 … 0.0802 dB per sample |
| G-NAN 32 kHz, SC LPF 18 kHz | 1 | corner 14400.0, finite | corner 14400.0 Hz, 0 non-finite |
| G-NAN effective-corner hook | 1 | exact | 44.1 k, LPF 19999 -> 19845.0 |
| G-RT engine, 64 ch, 180 blocks of 256 | 1 | probe 1, count 0 | probe 1, allocations 0, non-finite 0 |

G-CLICK audio steps, kappa ratio (plain) and the F7 reading (ramps of length 0). Plain and F7 columns are from `gates-22.txt` (0.3.0 commit); the plain values are the same in the final build.

| Step | Gate | F7 minimum | o3 plain | o3 F7 | o7 plain | o7 F7 |
|---|---|---|---|---|---|---|
| threshold -18 -> -60 | 2.0 | 10 | 1.50 | 834.18 | 1.50 | 834.55 |
| threshold -60 -> 0 | 2.0 | 10 | 1.74 | 34.23 | 1.74 | 34.24 |
| ratio 3 -> 20 | 2.0 | 10 | 1.08 | 27.76 | 1.09 | 27.78 |
| ratio 20 -> 1 | 2.0 | 10 | 1.27 | 29.79 | 1.27 | 29.81 |
| ratio 1 -> 20 | 2.0 | 10 | 1.27 | 214.86 | 1.32 | 215.00 |
| knee 6 -> 20 (at T) | 2.0 | 4 | 1.02 | 4.97 | 1.02 | 4.98 |
| knee 20 -> 0 (at T) | 2.0 | 4 | 1.01 | 5.97 | 1.01 | 5.97 |
| knee 0 -> 20 (at T) | 2.0 | 4 | 1.02 | 7.21 | 1.03 | 7.22 |
| makeup 0 -> +24 | 2.0 | 10 | 1.37 | 32.40 | 1.41 | 32.43 |
| makeup +24 -> 0 | 2.0 | 10 | 1.46 | 513.57 | 1.46 | 514.03 |
| makeup +24 -> -12 | 8.0 | 100 | 1.73 | 2147.50 | 1.73 | 2149.47 |
| auto makeup off -> on | 2.0 | 10 | 1.26 | 30.22 | 1.26 | 30.25 |
| mix 100 -> 0 | 2.0 | 10 | 1.17 | 25.94 | 1.17 | 25.97 |
| mix 0 -> 100 | 2.0 | 10 | 1.18 | 103.81 | 1.23 | 103.89 |
| bypass off -> on | 4.0 | 12 | 1.34 | 1892.51 | 1.34 | 2017.88 |
| bypass on -> off | 4.0 | 12 | 1.34 | 2075.78 | 1.34 | 2191.89 |
| sc_listen off -> on (unmodelled) | 2.0 | 10 | 1.51 | 631.17 | 1.51 | 673.25 |
| sc_listen on -> off (unmodelled) | 2.0 | 10 | 1.93 | 554.05 | 1.93 | 605.06 |

### 2.3 Phase 2.3 (206 rows)

Ceiling readings are relative to the SET ceiling (the 0.02 dB detector-side margin is inside the engine, not in the reference or the thresholds).

| Gate | Rows | Gate value | Measured |
|---|---|---|---|
| G-CEIL a, 4x per-order norm, S1-S4 at +12 dB, 3 ceilings x 3 lookaheads, orders 1, 3, 7, 3 rates | 36 | <= +0.01 dB | worst per lookahead: 1.5 ms -0.0098 (44.1k o7 s3); 3 ms -0.0165; 5 ms -0.0180. S4 rows: max abs W out = 0 with limiter GR >= 31.3 dB |
| G-CEIL beams, SH channels (S3, S4; orders 1, 3, 7) | 6 | <= +0.1 dB | largest -0.0152 dB (o3 s3) |
| G-CEIL beams, 5 families, 480 look directions | 6 | <= +0.1 dB | largest -0.0152 dB (o3 s3, omni) |
| G-CEIL b, 16x reference (Kaiser 14, 16 samples a side), ceiling -1 dB | 12 | <= +0.7 dB, reported | worst +0.4458 dB (o1 s2, 1.5 ms); 5 ms worst +0.3269; range at 1.5 ms +0.0662 … +0.4458 |
| G-CEIL-MIX heavy, mix 50 % | 3 | <= +0.01 dB | -0.0175 / -0.0174 / -0.0169 dB (o1 / o3 / o7) |
| G-CEIL-LA 12 lookahead switches | 5 | <= +0.01 dB, GR >= 20 | -0.0153 / -0.0136 / -0.0119 (48k o1 / o3 / o7), -0.0133 (44.1k o3), -0.0185 (96k o3); limiter GR at the switches >= 31.8 dB; latency 240 / 221 / 480 |
| G-ROT with the limiter, S1-S4 x heavy, limit, orders 1-7 | 56 | <= 1e-5 | largest 4.57e-07 (o1 s4 limit); limiter GR >= 14.6 dB in every row |
| G-NULL limiter on and idle, 3 rates x orders 1-7 | 21 | 0 differing, tap exactly 1.0f | 0 differing, 0 tap values other than 1.0f, 0 renders wrong of 5; same settings at full level give 7.8 … 12.0 dB of limiting |
| G-NULL recovery after a +12 dB burst, orders 1-7 | 7 | 0 differing from 2.5 s | 0 differing; limiter GR in the burst 24.4 … 26.3 dB; tap exactly 1.0f from 1.724 … 1.727 s after the burst |
| G-SKEW / L1 with the limiter, 7 renders each | 9 | Lmax only | {221} / {240} / {480}, 0 renders wrong of 7; working renders: limiter GR >= 9.5 dB, largest sample -12.02 dB (ceiling -12) |
| G-BLK heavy + limiter and limit + limiter, orders 1-7 | 14 | bit-identical | 0 differing samples, 0 differing tap values (gain and limiter taps) |
| G-CLICK limiter rows (table below) | 22 | per row | 1.00 … 1.56 |
| G-RT engine + limiter, 64 ch, 180 blocks, every parameter changing | 1 | probe 1, count 0 | probe 1, allocations 0, non-finite 0, limiter GR 29.6 dB |
| G-RT processor, static, 64 ch, 180 blocks | 1 | probe 1, count 0 | probe 1, allocations 0, non-finite 0, limiter GR 7.6 dB |
| M-METER limiter GR meter vs tap, orders 1-7 | 7 | <= 0.01 dB | largest difference 3.1e-06 dB |

G-CLICK limiter rows (two tones at +6 dB each, P-limit). Only "limiter on -> off" carries an F7 minimum; the other F7 readings are INFO.

| Event | Gate | o3 plain | o3 F7 | o7 plain | o7 F7 |
|---|---|---|---|---|---|
| ceiling -12 -> -1 | 2.0 | 1.07 | 1.07 (INFO) | 1.09 | 1.10 (INFO) |
| ceiling -1 -> -12 | 2.0 | 1.21 | 4.59 (INFO) | 1.24 | 4.59 (INFO) |
| limiter on -> off | 2.0, F7 >= 10 | 1.43 | 8749.52 | 1.43 | 9079.27 |
| limiter off -> on | 2.0 | 1.56 | 9.50 (INFO) | 1.56 | 9.50 (INFO) |
| lookahead 3 -> 1.5 (unmodelled) | 2.0 | 1.00 | 1.38 (INFO) | 1.00 | 1.44 (INFO) |
| lookahead 1.5 -> 5 (unmodelled) | 2.0 | 1.00 | 1.00 (INFO) | 1.00 | 1.00 (INFO) |
| lookahead 5 -> 3 (unmodelled) | 2.0 | 1.00 | 1.00 (INFO) | 1.00 | 1.00 (INFO) |
| limiter_release 100 -> 10 | INFO | 1.00 | - | 1.00 | - |
| limiter_release 10 -> 1000 | INFO | 1.00 | - | 1.00 | - |
| sweep ceiling -24..0 | 2.0 | 1.00 | 1.00 (INFO) | 1.00 | 1.00 (INFO) |
| sweep lookahead 1.5..5 (unmodelled) | 2.0 | 1.00 | 1.00 (INFO) | 1.00 | 1.00 (INFO) |

The two unmodelled kappa values: `sc_listen` 1.51 (off -> on) and 1.93 (on -> off); `lookahead` 1.00 on every step and sweep row. Neither reached its STOP threshold of 2.0.

### 2.4 Negative controls

The fault is injected only into the renders of the rows listed for it; every other row renders clean and must pass. "ctl" is the number of rows that failed as required. Every run reported 0 unexpected results.

| Fault | ctl at 0.2.0 | ctl at 0.3.0 | ctl at 0.4.0 | Rows that fail | Recorded control values |
|---|---|---|---|---|---|
| F1 per-channel compressor | 112 | 112 | 112 | G-ROT (56), G-DIR a and b (42), G-PROF profile (7), G-GAIN i (7) | G-ROT 0.00861 … 0.553 over the 56 rows (gate 1e-5); G-DIR o1 s1: a 0.449, b 24.7 deg |
| F2 swap of output channels 1 and 3 | 204 | 204 | 204 | G-DIR a and b, G-ROT, G-NULL, G-SKEW | G-SKEW: 3 distinct values, wrong ch {1,3}; Stage 1 G-NULL o1: 31736 of 64576 differing. G-ROT / G-DIR values not recorded |
| F3 N3D scaling at the output | 83 | 83 | 83 | G-PROF profile and front, G-NULL | ACN3 / W = 1.732051, max abs(ratio - 1) = 0.732 (line in `gates-21.txt`, fault label not printed on the line). G-ROT "passes as documented" value not recorded |
| F4 one extra sample on channel 5 | 132 | 132 | 132 | G-SKEW, G-ROT, G-NULL (orders >= 2) | G-SKEW: ch 5 reads 241 against 240. G-ROT value not recorded |
| F5 detector without the 2n+1 weights | 7 | 7 | 7 | G-CAL o1-o7 | o7 reads -15.0515 dB against -6.0206, error 9.03 dB (line in `gates-21.txt`, fault label not printed on the line) |
| F6 limiter detector = sqrt(e) | - | - | 6 | G-CEIL beams on S3 (SH channels and 5 families; o1, o3, o7) | +5.5153 / +8.3859 / +10.5644 dB re ceiling (gate +0.1) |
| F7 every ramp and the A/B fade of length 0 | - | 48 | 50 | G-CLICK steps (36), gain-tap rows (12), limiter on -> off (2) | step table above; limiter on -> off 8749.52 / 9079.27 |
| F8 SC corner clamp removed | - | 1 | 1 | G-NAN 32 kHz row | corner 18000.0 Hz (must be 14400.0), 5696 non-finite samples |
| F9 lookahead warm-up of 1 sample | - | - | 5 | G-CEIL-LA (5) | +21.4201 / +22.5773 / +24.6024 (48k o1 / o3 / o7), +21.6233 (44.1k o3), +21.6469 (96k o3) dB re ceiling (must read >= +6.01) |

Macro check (runner): every `OAMBICOMP_TEST_FAULTS` hit in `build.ninja` belongs to a render-test build statement; no `-ffast-math` / `-Ofast`.

### 2.5 G-CPU

64 channels, 48 kHz, 64-sample blocks, 60 s of audio per run, median of 3 child runs. Machine: Apple M4 Max (Mac16,5), 16 logical cores.

| Configuration | Median, % of one core | Runs | GR in the run |
|---|---|---|---|
| everything on (gate <= 5 %) | 2.326 | 2.349 / 2.326 / 2.311 | limiter 16.0 dB, compressor 12.5 dB |
| limiter off (INFO) | 0.521 | 0.511 / 0.521 / 0.584 | limiter 0.0 dB, compressor 12.5 dB |
| SC filters off (INFO) | 2.108 | 2.315 / 2.108 / 2.107 | limiter 15.8 dB, compressor 15.6 dB |

Caveat, stated plainly: the run was made alone in the harness, but the screen was LOCKED and the machine had a load average of about 19 from system daemons (appinstalld 99 %, duetexpertd 76 %). The plan (K6, T13) says a locked screen invalidates a G-CPU run. The figure passes with about 2x margin under those worse conditions; it must be re-taken unlocked and idle during verify. The plan's prototype estimate was about 1.2-1.5 %; the measured figure is above that and the cause (load, or the engine) is not separated by this run.

### 2.6 Validators (T14, installed O-AmbiComp-dev 0.4.0)

| Check | Result |
|---|---|
| Installed binaries vs build artefacts | cmp-identical |
| `auval -v aufx OuAc OuDv` | AU VALIDATION SUCCEEDED; channel capabilities [4,4] [9,9] [16,16] |
| pluginval strictness 10, VST3 | SUCCESS (editor tests included) |
| pluginval strictness 10, AU | SUCCESS (editor tests included) |
| `stage0_checks.py` re-run | output identical to `research/stage0-numerics/output.txt` (D = 12 final) |
| `params.tsv` regenerated | identical (19 parameters) |

## 3. Deviations

Each is against the contract (ARCHITECTURE.md / ROADMAP.md) or the plan text, with who decided.

### 3.1 Adopted in the plan (P1-P6, P8, P16, P18)

| ID | Contract / earlier text | What was built | Decided by |
|---|---|---|---|
| P1 | Fixed -120 dB detector floor (discuss phase) | Floating floor `max(20 log10(level), min(-60, T - k/2))`; envelope primed to it on the first sample after prepare / reset. Silence reads exactly 0 dB (G-GAIN iii); onset 12.77 ms (G-FLOOR) | user, 2026-12-09 |
| P2 | 20 ms ramp of `ratio` | Ramp applied to the slope `s = 1 - 1/R`; exactly 0 at R = 1 | research R2, adopted in plan |
| P3 | Limiter hold / release on the gain | Deficit form `u = max(1 - req, rho u)`, `h = 1 - u`; `req` clamped to [2^-20, 1]; boxcar sum in double, divided by Le | research R3, R4 |
| P4 | `juce::dsp::StateVariableTPTFilter` for the sidechain | Hand-rolled TPT SVF, sample-major scratch, coefficients in double from the same `tan` formula | research R5 |
| P5 | One multiply per channel always | Unity fast path: multiply skipped when every `G_out` of the chunk is exactly 1.0f and the SC Listen weight is exactly 0 | research R6 |
| P6 | Contract click gate | G-CLICK thresholds and gain-tap rows of RESEARCH section 8; faults F7 and F8 added | research R7 |
| P8 | ROADMAP places the threshold / ratio / knee smoothers in Phase 2.2 | All compressor-side ramps exist from Phase 2.1; their click gate landed in 2.2 | plan |
| P16 | Six contract faults | F9 added (warm-up of 1 sample) as the control for G-CEIL-LA; nine faults in all | plan |
| P18 | Ceiling smoothing domain left open | Ceiling ramped as linear gain `c` (one `pow` per chunk). Ceiling click rows read 1.07 … 1.24, so the fallback to a dB ramp was not needed | plan |

### 3.2 Decided during execution

1. **Ramps are a slope-continuous cubic (smoothstep from rest), not linear.** User decision 2026-12-09 ("raised-cosine ramps"). Linear ramps read kappa 3.37 / 3.42 (threshold -60 -> 0), 2.46 / 2.56 (ratio 20 -> 1), 3.48 / 3.65 (makeup +24 -> 0), 3.51 and 5.22 (sc_listen), 3.42 (bypass off -> on) against 2.0. The runner's two-tone model reproduced these (5.4 / 3.9 / 5.1 at the aligned timing) and showed the research thresholds had been calibrated on one tone. The first raised-cosine build restarted at zero slope on every retarget (about 120 ms of automation lag at 64-sample blocks; never run); it was replaced by a cubic Hermite segment with a monotone clamp (steady-sweep lag 2L/3, about 13.3 ms). Ramp lengths are unchanged (20 ms / 10 ms).
2. **0.02 dB detector-side ceiling margin** (`kCeilingMarginDb` in `EngineParams.h`, folded into the ramped ceiling target). User decision 2026-12-09 at the plan's K1 STOP: one G-CEIL (a) row read +0.0102 dB (44.1k o7 s3, 1.5 ms) against +0.01. With the margin the worst row reads -0.0098 dB re the set ceiling. Gate thresholds and the reference models still use the set ceiling.
3. **G-CEIL (b) limit +0.7 dB instead of +0.3.** User decision 2026-12-09. The 4x definition of the ceiling is kept; the 16x figure is reported: +0.4658 dB before the margin, +0.4458 dB after.
4. **F1 G-ROT control minimum 1e-3 instead of the predicted 1e-2.** One row (o1 s3 typical) reads 0.00861. User confirmed 2026-12-09.
5. **G-DIR b takes the worst angle over truncated decode orders 1 … N.** The full-order rE is exactly blind to an order-1 fault on a single plane wave; found when F2 did not fail 5 rows. Decided by the dsp-agent, reported to the coordinator.

### 3.3 Implementation and harness decisions that differ from the plan's literal text (dsp-agent)

- Faults are injected only into the renders of rows listed for that fault; all other rows render clean, so an unexpected failure is attributable.
- kappa is evaluated at every sample of each 5 ms frame, not once per frame.
- Gain-path click rows also print an "aligned" reading (change made Lmax earlier) as INFO.
- sc_hpf / sc_lpf / attack / release gain-tap rows are INFO (finite and positive gain required); sweep rows print F7 as INFO with no minimum.
- The gain-tap click metric is the event's own gain contribution (event render against the held renders), not the raw tap.
- G-SCF reference is the bilinear-warped Butterworth (what a TPT SVF realises), not the analogue prototype.
- G-CAL with the HPF options reads a 6 kHz sine in RMS mode (S5 is DC-like and is removed by a high-pass).
- P2a type split asserts 12 / 3 / 4 per the contract table; the plan text says 11 / 3 / 5.
- Stage 1 G-NULL renders now name a setting (P-neutral); what they assert is unchanged.
- The limiter is pinned off (`limiter_enabled` written Off) for every parameter-writing render of Phases 2.1 and 2.2, so those rows measure the compressor alone. The Phase 2.2 G-RT row is not pinned (limiter live, static settings).
- A/B crossfade is index-driven smoothstep; the gain delay ring is sized Lmax - (D + 8).
- The limiter GR meter and tap read the applied factor `1 + a (g_l - 1)`.
- Beam families come from the ambi-core test kit through `ref_models.h`; the 16x reference is Kaiser 14 with 16 samples a side.
- F7 is a required control only for "limiter on -> off" among the limiter click rows; the others are INFO because the gain law itself ramps those changes. There is no full-range ceiling step row.
- Limiter click stimulus: two tones at +6 dB each on P-limit.
- G-NULL recovery runs at P-neutral with the limiter on at the default -1 dB ceiling.
- Compressor GR in Phase 2.3 rows is read from the engine meter (engine tier) or the gain / limiter taps (processor tier).
- G-CEIL beams and G-CEIL (b) run at 48 kHz, orders 1, 3, 7 only.
- A wrong row count for any phase adds a failure. CLI gained `--phase s1|21|22|23` and `--cpu`.

## 4. Thin margins for the verifier

| Row | Reading | Gate |
|---|---|---|
| G-CLICK sc_listen on -> off (o3, o7) | 1.93 | 2.0 |
| G-CLICK threshold -60 -> 0 (o3, o7) | 1.74 | 2.0 |
| G-CEIL a 44.1k o7 s3, 1.5 ms | -0.0098 dB (would be +0.0102 without the 0.02 dB margin) | +0.01 dB |
| G-CAL with detector options (hpf200), G-CAL-RMS sine | 0.00722 dB; -3.0175 against -3.0103 | 0.01 dB |
| F1 control, G-ROT s3 typical rows | 0.00861 (o1), 0.0103, 0.0129, 0.0119, 0.0126, 0.0116, 0.0115 (o2 … o7) | must be >= 1e-3 (plan predicted >= 1e-2) |
| F7 control, knee rows | 4.97 … 7.22 | must be >= 4 |
| G-CPU | 2.326 % under an invalidating machine state | 5 % |

## 5. Requirement checklist

| Requirement | Proven by | Control |
|---|---|---|
| FUNC-02 linked compressor | G-GAIN i (0 differing, 14 rows across 2.1 / 2.2), G-GAIN ii (7.79e-06 dB) | F1 fails G-GAIN i |
| FUNC-03 true-peak limiter | G-CEIL a (-0.0098 dB worst), G-CEIL-MIX, G-CEIL-LA; G-SKEW / L1 with the limiter ({221} / {240} / {480} at every lookahead) | F6, F9 |
| FUNC-04 SC HPF / LPF and listen | G-SCF magnitude (0.0188 dB) and shared coefficients; G-CLICK sc_listen rows; G-NAN | F8 |
| FUNC-05 detector source and mode | G-CAL-RMS; G-ROT / G-CAL / G-PROF with omni, peak, rms options; G-CLICK tap rows for mode and source (held taps differ in 46752 … 46790 values) | F5 |
| FUNC-06 detector order | G-ORD (Auto == 7 == N exact, != N-1; profile unchanged 9.3e-07 dB) | - |
| FUNC-07 aligned mix and bypass | G-NULL bypass and processBlockBypassed rows (0 differing); G-CLICK mix and bypass rows; G-CEIL-MIX; G-SKEW | F4 |
| DSP-01 rotation equivariance | G-ROT: 56 + 49 + 56 rows, largest 4.57e-07 over all phases, orders 1-7, 20 Haar rotations | F1, F2, F4 fail; F3, F5, F6 pass as documented (values not recorded) |
| DSP-02 field-energy detector | G-CAL (1.1e-06 dB, spread under rotation 0 dB), G-CAL-RMS | F5 (9.03 dB) |
| DSP-03 limiter bound | G-CEIL beams: 480 look directions, 5 families, largest -0.0152 dB; S4 (W = 0) limited by >= 31.3 dB with max abs W out = 0 | F6 (+5.5 … +10.6 dB) |
| DSP-04 identical processing per channel | G-SKEW in all phases; G-SCF shared coefficients | F4 (ch 5 reads 241) |
| DSP-05 spatial image preserved | G-DIR a (1.33e-15), G-DIR b (2.13e-05 deg), G-PROF (9.7e-07 dB) | F1, F2, F3 |
| DSP-06 neutral null | G-NULL: Stage 1 (48), 2.1 (21), 2.2 (7), 2.3 idle (21) and recovery (7), all 0 differing | F2, F3, F4 |
| PERF-01 real-time safety | G-RT x3: 0 allocations at 64 ch (engine 2.2, engine + limiter, processor), probes 1 | liveness probe |
| PERF-02 CPU | G-CPU 2.326 % of one core (see caveat in 2.5) | - |
| QUAL-01 no artifacts | G-CLICK (all rows within gates), G-NAN, G-BLK (0 differing in 2.1 and 2.3), auval SUCCEEDED | F7, F8 |
| COMPAT-01 pluginval | strictness 10 SUCCESS, VST3 and AU, editor tests included | - |
| DSP-07 `used_by` | registry rows for O-AmbiComp updated to 0.4.0 by the runner | - |

## 6. Contract hashes

At the end of the stage (from `gates-23.txt`):

| File | sha256 |
|---|---|
| `.planning/BRIEF.md` | 3934ae5557bd79b7a66e8e73081c517b6e505584a66210dc3dfa2ec08e1e5f48 |
| `.planning/REQUIREMENTS.md` | f91778e0d9c3438fd1b0fbb66b454cfc56d5858a6e7e0e120165e80d890eff64 |
| `.planning/research/ARCHITECTURE.md` | af999843043bad094b6c3ac06e66443e729296807fb440224101798240e02a4d |
| `.planning/ROADMAP.md` | 612188a03571a0718781308e4bcabfd6fea99ede065180c303686575ebab782e |

Start (T1): identical — the runner's pre-flight record (taken at HEAD 2e83e7ec before any edit) lists the same four values, and they equal `STATUS.md` -> `contract_checksums`.

Foreign status at the end (`plugins/O-Comp`, `plugins/O-simpleAmbisonics`, `modules/spatial`): empty. No tag.

## 7. Listening checklist (Reaper, VST3, user)

Numbers cannot settle these; each is a short listen on real material.

1. **RMS window.** Detector mode RMS against Peak on a sustained ambience and on a percussive scene: RMS should breathe less on low-frequency content; no pumping at the 10 ms window rate.
2. **Onset from silence.** Start playback from silence into a loud entry at threshold -18, ratio 3, attack 10 ms: the first transient should be caught as O-Comp catches it (no late grab, no overshoot burst).
3. **Limiter on dense material.** Full 3rd-order or higher mix driven 6-12 dB into the limiter, ceiling -1 dB, at each release setting: no distortion on bass, no audible image shift or collapse while limiting.
4. **Lookahead sweep.** Sweep lookahead 1.5 … 5 ms by hand and by automation during heavy limiting: no click, no level step, no change of host latency.
5. **Parameter jumps (ramps are now cubic).** Step threshold, ratio, makeup, mix and bypass with the mouse and with stepped automation: no click; fast continuous automation should track without audible lag (steady-sweep lag about 13 ms).
6. **SC Listen toggle.** Toggle on and off over two sustained tones (the on -> off row is the thinnest margin, 1.93 of 2.0): no click either way; the audition is the undelayed sidechain.
7. **Limiter enable toggle** during limiting and **ceiling moves** -12 … 0 dB: smooth, no click.
8. **Detector order and source.** Order 1 against Auto on a 3rd-order or higher scene, and Omni (W) against Field: gain reduction changes, the image does not.

## 8. Open items

- Host checks 2-6 (user): Reaper orders 1-7 with channel ping, Logic Quad track, as listed in Stage 1.
- Quad remap: conditional on host check 3 reporting W off buffer channel 0; not built (P14).
- G-CPU: re-run with the screen unlocked and the machine idle during verify; then on another machine (only the M4 Max figure exists).
- `PluginEditor` is still the temporary generic editor; the WebView UI is Stage 3.
- `parameter-spec.md` is a Stage 3 deliverable.
- Meters: four atomics are published per block for Stage 3; only meter-vs-tap rows gate them.
- Control values not recorded in the summary records (available in the per-fault logs): G-ROT / G-DIR under F2 and F4, G-ROT under F3 / F5 / F6 ("passes as documented"), the row that read 3.87e-07 at the 0.2.0 commit.
- Verify must re-check the thin margins in section 4, in particular `sc_listen` on -> off.

Next: `/clear`, then `/plugin-verify O-AmbiComp 2-dsp`.
