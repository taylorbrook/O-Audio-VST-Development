# PROM-07 digest: live-input engine

Plan 30-08 · every read at PIN `0c90353905f2` (`git show` / `git grep` only; no working-tree file under `plugins/`, no untracked file, no paper or memory text). Input for plan 30-11. Plugin: O-Granulator (1.2.0 at PIN, `VERSION` in `plugins/O-Granulator/CMakeLists.txt`).

## Scope

The 15 manifest PROM-07 in-rows with Reader 30-08, and how each was read. Prefix `plugins/O-Granulator/.planning/` omitted.

| Path | Treatment |
|---|---|
| `research/ARCHITECTURE.md` | read in full |
| `stages/2-dsp/SUMMARY-2.1.md` | read in full |
| `stages/2-dsp/SUMMARY-2.2.md` | read in full |
| `stages/2-dsp/SUMMARY-2.3.md` | read in full |
| `stages/2-dsp/SUMMARY-2.4.md` | read in full |
| `stages/2-dsp/SUMMARY-2.5a.md` | read in full |
| `stages/2-dsp/SUMMARY-2.5b.md` | read in full |
| `stages/2-dsp/SUMMARY-2.6.md` | read in full |
| `stages/2-dsp/RESEARCH-2.1.md` | read by section: headings; "Summary for the planner"; §3 R3 (`grain_limit` cap); §4 Q3 (output law at the cap) |
| `stages/2-dsp/RESEARCH-2.2.md` | read by section: headings; "Summary for the planner"; §1.2 R5 law; §3 Q1/R8 quotas; §4 R9 scale quantiser |
| `stages/2-dsp/RESEARCH-2.3.md` | read by section: headings; "Summary for the planner"; §3 ring (R14); §5 crush (D7, R22) |
| `stages/2-dsp/RESEARCH-2.4.md` | read by section: headings; "Summary for the planner" (R23-R38: freeze, tap law, D9, D10, reverb) |
| `stages/2-dsp/RESEARCH-2.5a.md` | read by section: headings; "Summary for the planner" (R39-R58: tempo, matrix, LFO) |
| `stages/2-dsp/RESEARCH-2.5b.md` | read by section: headings; "Summary for the planner" (R59-R78: onset, MPM, f0 ring, follow) |
| `stages/2-dsp/RESEARCH-2.6.md` | read by section: headings; "Summary for the planner" (R79-R103: tail, CPU, QUAL-01/02, R96) |

Not opened: the other RESEARCH sections (each ledger row's pre-build value is stated in the summary tables or the ARCHITECTURE section the SUMMARY errata name). Stage 4, CHANGELOG and CMake belong to 30-10.

Shipped-code spot checks (D2: source wins), all with `git grep <token> 0c90353905f2 -- plugins/O-Granulator/Source`, 27 facts checked: rows 1, 2, 3, 4, 5, 8, 10, 11, 13, 14, 15, 16, 17, 18, 22, 23, 25, 27, 29, 30, 31, 32, 34, 35, 37, 40, 43 below (each row with a `Source/` path). Also checked: `kGainRandDb = 24.0` (ledger 8), `stepAgc` still clamps with `kAgcCeil` (row 34), grain-engine includes (section below). No source line contradicted a SUMMARY as-built claim.

## Design facts

| # | Fact (engine level, plain words) | Source path | Grep token | Kind |
|---|---|---|---|---|
| 1 | One continuously recording stereo ring with two half-band octave levels; the final grain pitch is clamped to ±24 st, so the read rate stays ≤ 4 and the level ≤ 2 | `plugins/O-Granulator/Source/dsp/EngineConstants.h` | `MipRing<kMaxLevel>` | design as built |
| 2 | Ring capacity 41 s = 30 s max span + 10 s max grain reach + 1 s guard, held by a static_assert | `plugins/O-Granulator/Source/dsp/EngineConstants.h` | `ring must hold max span + max reach + guard` | design as built |
| 3 | Read positions are absolute level-0 sample indices in double; the read fraction is quantised to 2^-28 so the delay round trip is identical at every host block size | `plugins/O-Granulator/Source/dsp/Engine.h` | `2^-28` | design as built |
| 4 | The engine runs on an absolute 32-sample grid; the feedback return is delayed exactly 32 samples, so each piece writes the ring before any grain reads it | `plugins/O-Granulator/Source/dsp/EngineConstants.h` | `static_assert (kCell <= kFbDelay` | design as built |
| 5 | Gains within 1e-3 dB of 0 dB snap to exactly 0 dB, and mix 0 bypasses the wet sum, so mix 0 is a bitwise dry null | `plugins/O-Granulator/Source/dsp/ControlGrid.h` | `std::abs (db) < 1.0e-3f` | design as built |
| 6 | Freeze is a head-stop: nothing is pushed while frozen, so held contents are bit-identical; the feedback chain keeps running and its return is discarded | `plugins/O-Granulator/.planning/stages/2-dsp/SUMMARY-2.4.md` | `no push while frozen` | design as built |
| 7 | Grains are anchored in the ring domain (the stopped head while frozen), not in absolute time | `plugins/O-Granulator/.planning/stages/2-dsp/SUMMARY-2.4.md` | `R23 anchor` | design as built |
| 8 | While frozen, position is measured from the reach floor (margin + rate·length + 1) with a minimum spray of ±half a grain of source, which breaks the head-stop buzz | `plugins/O-Granulator/Source/dsp/Spawner.h` | `floor = margin + r·len + 1` | design as built |
| 9 | The stop is deferred: the rising edge latches the stop point about 5 ms of whole cells ahead (9 cells at 48 kHz), so grains that would cross the head fade out first; the reflect at the head is only a safety net | `plugins/O-Granulator/.planning/stages/2-dsp/SUMMARY-2.4.md` | `Deferred head-stop` | design as built |
| 10 | Inside the deferral the reach floor uses max(rate, 1), so sub-unity-rate grains cannot start ahead of the still-moving head | `plugins/O-Granulator/Source/dsp/Spawner.h` | `std::max (p.rate, 1.0)` | design as built |
| 11 | Unfreeze runs a 10 ms crossfade from a held continuation to live input; the continuation blends a point reflection into a mirror over 2 ms, so the splice is value- and slope-continuous | `plugins/O-Granulator/Source/dsp/CaptureWriter.h` | `point reflection: slope-continuous` | design as built |
| 12 | Pre-build: the release crossfade continued from the oldest held sample (writeCount − heldSpan); superseded by row 11 | `plugins/O-Granulator/.planning/research/ARCHITECTURE.md` | `writeCount − heldSpan` | pre-build superseded |
| 13 | Free timing keeps the module scheduler; jitter is a telescoping displacement around the grid, and onset indices run on a per-stream epoch that survives re-enable | `plugins/O-Granulator/Source/dsp/StreamScheduler.h` | `ouaricon::grain::GrainScheduler sched;` | design as built |
| 14 | Tempo timing uses a plugin-local absolute-time grid clock on a held ppq anchor, re-anchored only on a discontinuity or bpm change | `plugins/O-Granulator/Source/dsp/TempoTracker.h` | `anchor.ppq + (abs` | design as built |
| 15 | An onset event re-phases a Free stream at the event sample; a Tempo stream gets one extra grain in a separate top-bit index space, so its grid is untouched | `plugins/O-Granulator/Source/dsp/StreamScheduler.h` | `kBurstBit` | design as built |
| 16 | One shared pool of 128 live grains plus 16 fade slots serves all four streams | `plugins/O-Granulator/Source/dsp/EngineConstants.h` | `kPoolFade   = 16` | design as built |
| 17 | Per-stream quotas are water-filled from parameter demand (density × size); a stream is over quota only when its live count exceeds ceil(quota) | `plugins/O-Granulator/Source/dsp/Spawner.h` | `overQuota  = live_s > ceil (q_s)` | design as built |
| 18 | The grain limit is enforced plugin-side by a 5 ms kill of the furthest-along grain; a limit lowered live converges by one extra kill per spawn | `plugins/O-Granulator/Source/dsp/Spawner.h` | `capKill` | design as built |
| 19 | With a scale on, the pitch offset is a uniform pick among active degrees inside ±pitch_rand; base pitch is never snapped | `plugins/O-Granulator/.planning/stages/2-dsp/SUMMARY-2.2.md` | `D4 picks uniformly among the active degrees` | design as built |
| 20 | Pre-build: nearest-degree snap of the summed pitch; superseded by row 19 | `plugins/O-Granulator/.planning/research/ARCHITECTURE.md` | `Nearest degree, ties up` | pre-build superseded |
| 21 | Absolute pitch follow looks up the f0 of the content a grain will read (content midpoint) through a two-pass plan; the f0 history ring stores per-hop confidence with no hold | `plugins/O-Granulator/.planning/stages/2-dsp/SUMMARY-2.5b.md` | `content-midpoint lookup` | design as built |
| 22 | Window morph Hann → Tukey → trapezoid → exponential as 65 tables of 2048 points, each with cumulative integrals of w and w² for the capped level law; skew is the module's tilt warp | `plugins/O-Granulator/Source/dsp/WindowMorphBank.h` | `C1[k][i]` | design as built |
| 23 | Output law: power P = max(c·S2, (c·S1)²) + (1 − c)·S2 over the (capped) window sums, gain 1/sqrt(max(1, P/μ₂ Hann)); c = 0 is the incoherent law | `plugins/O-Granulator/Source/dsp/OutputLaw.h` | `std::max (c * s2, cs1 * cs1) + (1.0 - c) * s2` | design as built |
| 24 | Pre-build: a dB blend toward the forward-coherent norm keyed on spray, pitch rand and jitter; superseded by row 23 | `plugins/O-Granulator/.planning/research/ARCHITECTURE.md` | `Coherence blend` | pre-build superseded |
| 25 | Coherence c comes from reverse probability, spray width (5 ms break-point) and base pitch / pitch rand (0.5 st break-points); jitter does not decorrelate | `plugins/O-Granulator/Source/dsp/EngineConstants.h` | `kCoherW0Ms = 5.0` | design as built |
| 26 | Per-grain FX are latched at spawn and run read → SVF → drive → crush → ring → window, in a gather → FX → scatter kernel with every operation per sample, never per segment | `plugins/O-Granulator/.planning/stages/2-dsp/SUMMARY-2.3.md` | `gather → FX → scatter` | design as built |
| 27 | Drive is peak-unity r·tanh(d·x)/tanh(d·r) with r = 0.25 and d = 16·drive², inactive below d = 1e-4 | `plugins/O-Granulator/Source/dsp/EngineConstants.h` | `kDriveGain  = 16.0f` | design as built |
| 28 | Pre-build: drive tanh(d·x)/d with d = 1 + 15·drive²; superseded by row 27 | `plugins/O-Granulator/.planning/research/ARCHITECTURE.md` | `d = 1 + 15·drive²` | pre-build superseded |
| 29 | Crush is a sample-rate hold plus a mid-tread quantiser, so silence stays exactly 0 | `plugins/O-Granulator/Source/dsp/GrainFx.h` | `std::nearbyint (x * scale) / scale` | design as built |
| 30 | SVF: band-pass is k·v1 (0 dB peak at every resonance); low- and high-pass carry a latched make-down 1/sqrt(P(k)) | `plugins/O-Granulator/Source/dsp/GrainFx.h` | `svfMake` | design as built |
| 31 | Ring mod is a quadrature rotator renormalised every sample by one Newton step | `plugins/O-Granulator/Source/dsp/GrainFx.h` | `1.5f - 0.5f * (nr * nr + ni * ni)` | design as built |
| 32 | Feedback tap law g_fb = 1/(S1 + 1), a bound that holds for every unimodal window with peak 1, tilted or not | `plugins/O-Granulator/Source/dsp/OutputLaw.h` | `1.0 / (s1 + 1.0)` | design as built |
| 33 | Pre-build: tap law 1/max(1, N_eff·μ₁); superseded by row 32 | `plugins/O-Granulator/.planning/research/ARCHITECTURE.md` | `g_fb = 1/max(1, N_eff` | pre-build superseded |
| 34 | Loop: 0.95·feedback → Butterworth HP → LP → allpass diffuser mix (4.7/8.3/13.9/21.7 ms, g 0.7) → tanh(dx)/d with d = 1 + 7·sat → peak AGC to 0.7 → NaN scrub → +0 → 32-sample return | `plugins/O-Granulator/Source/dsp/EngineConstants.h` | `kDiffuserMs[4] { 4.7, 8.3, 13.9, 21.7 }` | design as built |
| 35 | Wet safety is a knee: identity at or below −6 dBFS, soft above, output never above +6 dBFS | `plugins/O-Granulator/Source/dsp/EngineConstants.h` | `kKneeT     = 0.501187234f` | design as built |
| 36 | Pre-build: wet safety 1.9953·tanh(x/1.9953) over the whole range; superseded by row 35 | `plugins/O-Granulator/.planning/research/ARCHITECTURE.md` | `1.9953·tanh(x/1.9953)` | pre-build superseded |
| 37 | Output reverb is the shared FDN reverb driven through engine-owned atomics (modulated mix, size, damp); predelay, mod and shimmer are fixed; it sits outside the feedback loop | `plugins/O-Granulator/Source/dsp/Engine.h` | `reverb-unit 1.2.0 (atomic bind, D11)` | design as built |
| 38 | Modulation matrix: 16 slots; only routed destinations are evaluated; modulation is added after the base ramp; a route change hands its contribution to a per-destination residual that ramps to 0 in 20 ms | `plugins/O-Granulator/Source/dsp/ModMatrix.h` | `per-destination residual` | design as built |
| 39 | Free LFOs always accumulate phase (rate automation would jump a direct formula); Tempo LFOs read phase from ppq; random shapes hash the cycle index | `plugins/O-Granulator/.planning/stages/2-dsp/SUMMARY-2.5a.md` | `Free LFOs always accumulate` | design as built |
| 40 | Onset detector: 150 Hz HP, fast and slow envelopes, fires on fast > threshold and fast > 2·slow, edge-triggered with a +3 dB re-arm and 50 ms refractory, compared in linear | `plugins/O-Granulator/Source/dsp/Analysis.h` | `! armed && fast <` | design as built |
| 41 | Pitch follower: McLeod pitch method on input decimated to about 12 kHz, 1024-sample window, 2048-point FFT, 128-sample hop; a hop result is committed at the next grid tick | `plugins/O-Granulator/.planning/stages/2-dsp/SUMMARY-2.5b.md` | `hop commit at the next gridTick` | design as built |
| 42 | Octave guard: median of 3 plus an asymmetric harmonic-class lookahead of 3 hops (fifth, octave, twelfth, two octaves) | `plugins/O-Granulator/Source/dsp/EngineConstants.h` | `kGuardHarm[4] { 7.02, 12.0, 19.02, 24.0 }` | design as built |
| 43 | Reported tail is infinite; latency is 0 | `plugins/O-Granulator/Source/PluginProcessor.h` | `std::numeric_limits<double>::infinity()` | design as built |
| 44 | A host sample beyond +80 dBFS or non-finite is zeroed at the ring write and the analysis tap; non-finite wet is zeroed before the reverb | `plugins/O-Granulator/.planning/stages/2-dsp/SUMMARY-2.6.md` | `R96 ring-write guard` | design as built |
| 45 | Analysis taps the conditioned input, never the ring write, so follow harmonises against the source note and the analysis cannot see its own grains | `plugins/O-Granulator/.planning/stages/2-dsp/SUMMARY-2.5b.md` | `R74` | design as built |

## Key numbers

| Quantity | Value | Conditions | Source | Kind |
|---|---|---|---|---|
| Worst-case CPU | 17.08 % of one core (median, N 7) | 48 kHz / 128, Release, all features max, crush 1 %, budget 30 % | SUMMARY-2.6 C7 | measured as built |
| Worst-case CPU at 192 kHz | 63.41 % of one core | same config, `--long` INFO | SUMMARY-2.6 C7 `--long` | measured as built |
| Ring memory | 27,553,920 B (48 kHz); 110,209,920 B (192 kHz) | 41 s, 3 levels, stereo float | SUMMARY-2.6 HR3 | measured as built |
| Tail to exact silence | 295.46 s after input stops | feedback 100 %, span 30 s, spray 100 %, reverb size 100, FTZ on | SUMMARY-2.6 Z7d | measured as built |
| Alias at +24 st | tones −118.5 dB, sweep −94.5 dB | 44.1 kHz; level-0-only control −46.1 / −33.2 dB | SUMMARY-2.1 A1 / A1n | measured as built |
| Level flatness, density 1 → 200 g/s | worst +0.76 dB (limit ±1.5) | size 1000 ms, noise and sine, c = 1 / 0 / 0.5 | SUMMARY-2.2 W2 | measured as built |
| Window morph × skew level | worst −0.033 dB | 1300 renders | SUMMARY-2.2 W1 | measured as built |
| Old (incoherent) law at spray 0 | +19.57 / +19.75 dB hot; new law −0.14 / +0.05 dB | 200 g/s × 1 s | SUMMARY-2.2 W2n | measured as built |
| Stream starvation | fair −0.11 … +0.69 dB vs quota law; native steal-oldest −25.83 dB | demands 400 / 50 / 10 / 1, cap 64 | SUMMARY-2.2 F4 / F4n | measured as built |
| Feedback decay | slowest −27.9 dB/s; pre-build tap law locked +41.4 dB/s | 32 corners, FX gain ≤ 1, linear regime | SUMMARY-2.4 FB3a / FB3n | measured as built |
| Freeze engage click | 1.186× (deferred) vs 23.85× (no deferral) | κ ratio vs same-motion reference, sine, rate 1, position 0 | SUMMARY-2.4 FZ2a / FZ2an | measured as built |
| Freeze release click | 1.147× vs 112.7× (old splice), 6.98× (plain mirror) | spray 50 % | SUMMARY-2.4 FZ2b / FZ2bn | measured as built |
| Pitch follower accuracy | worst 0.36 cent (55–1000 Hz); 2.78 cent at 1500 Hz | 44.1 / 48 / 96 kHz | SUMMARY-2.5b MP1 | measured as built |
| Pitch source step response | 145 ms to 50 % of a 5-st step | 48 kHz | SUMMARY-2.5b PS4 | measured as built |
| LP/HP peak at resonance 100 % | +20.01 dB raw; +10.0055 dB after make-down | res 100 %, k = 0.1 | SUMMARY-2.3 U1i; SUMMARY-2.4 U6 | measured as built |
| Drive RMS rise | +2.24 dB at full drive (peak unchanged) | −12 dBFS sine | SUMMARY-2.3 U2i | measured as built |
| Crush silence threshold | −12.0 dBFS at crush 100 % | grain peak below ½ LSB | RESEARCH-2.3 §5 (R22) | derived |
| Tap-law worst peak gain | −0.17 dB; −0.62 dB per generation with the 0.95 | every unimodal window, peak 1 | RESEARCH-2.4 R29 | derived |
| Block-size null | max abs diff 0 at 441 / 512 / 4096 / var / 8192 vs 32 | full feature set, Free and Tempo | SUMMARY-2.6 N10F / N10T | measured as built |

## Deviation ledger

| Item | RESEARCH (pre-build) | As built | Source |
|---|---|---|---|
| Output law form | ARCH §10: dB κ blend toward the forward norm; μ₂ counted twice | partial-coherence law (row 23), single normalisation | `OutputLaw.h` grep `cs1 * cs1`; SUMMARY-2.2 deviation 1 |
| Capped-law worked example | RESEARCH-2.1 §4: P/μ₂ ≈ 61, −3.2 dB at 200 g/s × 2 s, q 128 | P/μ₂ 43.02, −4.74 dB | SUMMARY-2.1 erratum 1 |
| Worst capped overlap with the bank | 43.02 (Hann) | 332.98 (step 22, skew −1, q 128, N 400) | SUMMARY-2.2 deviation 1 (R6) |
| Scale quantise | ARCH §5: nearest degree of the summed pitch | uniform pick among active degrees; base unsnapped (D4) | SUMMARY-2.2 deviation 2 |
| Custom scale hand-off | CONTEXT: double buffer + version | audio-thread try-lock copy at the grid (P11) | SUMMARY-2.2 deviation 3 |
| Over-quota flag | live > quota | live > ceil(quota) (R8) | `Spawner.h` grep `ceil (q_s)` |
| Mixer level / pan ramps | ARCH: 20 ms base ramps (mute/solo 10 ms) | 10 ms for level, pan and audibility (P12) | SUMMARY-2.2 deviation 4 |
| Gain rand depth | ARCH table: −(0..12 dB)·u | cut only, 100 % = −24 dB (D5) | `EngineConstants.h` grep `kGainRandDb = 24.0` |
| Drive law | ARCH §9: tanh(dx)/d, d = 1 + 15·drive² | peak-unity, d = 16·drive² (D6) | SUMMARY-2.3 erratum 1 |
| Crush quantiser | ARCH §9: mid-rise | mid-tread, silence 0 (D7) | SUMMARY-2.3 erratum 2 |
| SVF band-pass and make-down | ARCH: BP = v1; LP/HP raw | BP = k·v1 (D8); LP/HP × 1/sqrt(P(k)) (D10) | SUMMARY-2.3 erratum 3; SUMMARY-2.4 erratum 2 |
| Ring renormalisation | ARCH / CONTEXT: per pass | per sample, Newton (R14) | SUMMARY-2.3 erratum 4 |
| Wet safety | ARCH §14: 1.9953·tanh(x/1.9953) | knee, identity ≤ −6 dBFS, ceiling float(A) (D9) | SUMMARY-2.4 erratum 1 |
| Feedback tap law | ARCH §10: 1/max(1, N_eff·μ₁) | 1/(S1 + 1), no pan in the tap (R29) | SUMMARY-2.4 erratum 3 |
| Release continuation | ARCH §3: ring at W − heldSpan; RESEARCH-2.4 R26: plain mirror | slope-matched mirror blend over 2 ms | SUMMARY-2.4 deviation 12 |
| Freeze stop | ARCH §3 / PLAN P38: stop on the edge, R25 reflect at the head | stop deferred ~5 ms of cells; reflect is a safety net | SUMMARY-2.4 deviation 11 |
| Deferred-stop floor | RESEARCH-2.4 R24: margin + r·(headLead + 1) + 1 | max(r, 1)·(headLead + 1) | SUMMARY-2.6 deviation 2, erratum 9 |
| Grain limit | ARCH §6: pool `obtain` with stream-fair progress; RESEARCH-2.1 R3: plugin kill | R3 kill plus convergence when lowered live | SUMMARY-2.6 deviation 1, erratum 10 |
| Tempo grid | ARCH §17: per-block ppq origin; re-time if > 0.5 sample off | held anchor, slot tracking, plugin-local clock (R39–R41) | SUMMARY-2.5a errata 1–3 |
| Matrix route change | ARCH §16: per-slot 20 ms shadow | per-destination residual (R49) | SUMMARY-2.5a erratum 9 |
| Free LFO phase | ARCH §15: stateless frac(phase0 + n·inc) | Free accumulates; direct is Tempo only (R50) | SUMMARY-2.5a erratum 10 |
| Onset trigger | ARCH §8/§15: level-triggered, re-tests after refractory | edge trigger with +3 dB re-arm (R60) | SUMMARY-2.5b erratum 2 |
| MPM hop timing | ARCH §15: runs at hop boundaries | computed there, committed at the next grid tick (R59) | SUMMARY-2.5b erratum 1 |
| Octave guard | CONTEXT D20: median-of-3 + 2-hop symmetric hysteresis | asymmetric harmonic-class lookahead N = 3 (R66) | SUMMARY-2.5b erratum 8 |
| f0 ring length | CONTEXT: ≈ 2.8 k entries | 3846 entries at 48 kHz (41 s ring) (R63) | SUMMARY-2.5b erratum 5 |
| Tail | SUMMARY-2.1 P7: 0 until 2.6 | +∞ (D21) | SUMMARY-2.6 erratum 1 |
| Host non-finite input | ARCH §12: NaN scrub on the loop return only | ring-write and wet guards (R96) | SUMMARY-2.6 erratum 7 |
| Phase CPU projections | RESEARCH-2.3 R21: 13–15 %; RESEARCH-2.4 R38: C4 ≈ 18 % | 17.33 % (C3w), 18.57 % (C4), 17.08 % final (C7) | SUMMARY-2.3, 2.4, 2.6 CPU tables |

## grain-engine use

grain-engine 1.1.0 is linked unmodified through stage 2 (every SUMMARY records an empty `modules/` diff for it). PROM-06 explains the classes; this lists only which ones the live-input engine takes and what it keeps local.

| Part | Used or local | Why | Source path · grep token |
|---|---|---|---|
| `MipRing`, `SincBank`, `latchLevel` | module | band-limited ring reads; level and sinc set latched per grain | `plugins/O-Granulator/Source/dsp/EngineConstants.h` · `MipRing<kMaxLevel>` |
| `GrainPool<Grain, 128, 16>` | module | preallocated pool, fade-on-steal; the Grain POD carries all FX state | `plugins/O-Granulator/Source/dsp/Spawner.h` · `GrainPool<Grain, kPoolLive, kPoolFade>` |
| `GrainScheduler` | module, Free mode only | onset clock; Free mode stays bitwise the module's | `plugins/O-Granulator/Source/dsp/StreamScheduler.h` · `ouaricon::grain::GrainScheduler sched;` |
| `CounterRng` | module | every draw keyed by seed, stream, index, slot (spawner, scheduler, scale, LFO) | `plugins/O-Granulator/Source/dsp/Spawner.h` · `CounterRng.h` |
| `WindowLut` | module | exponential table and tilt warp feed the local morph bank | `plugins/O-Granulator/Source/dsp/WindowMorphBank.h` · `WindowLut.h` |
| Tempo grid clock | local | module reschedule is a no-op before the first onset, so a Tempo enable fired off-grid (gap G3) | `plugins/O-Granulator/Source/dsp/TempoTracker.h` · `anchor.ppq + (abs` |
| Window morph bank | local | needs cumulative moments per step; promotion candidate (gap G1) | `plugins/O-Granulator/Source/dsp/WindowMorphBank.h` · `C1[k][i]` |
| Grain-limit kill and stream quotas | local | the pool steals only when all 128 slots are busy (R3); module fade-out call absent (gap G2) | `plugins/O-Granulator/Source/dsp/Spawner.h` · `capKill` |
| Feedback chain, output law, per-grain FX | local | engine-specific; no module equivalent | `plugins/O-Granulator/Source/dsp/OutputLaw.h` · `fbTapGain` |

reverb-unit gained an atomic-pointer `bind` overload (1.2.0) for modulated reverb parameters (gap G4, SUMMARY-2.4 D11); pitch-collections 1.0.0 supplies the scale tables unmodified.

## Pitfalls

| Rule | Source path · grep token | Memory slug |
|---|---|---|
| Write the capture before any grain reads it; bound each pass by the feedback delay | `plugins/O-Granulator/Source/dsp/EngineConstants.h` · `static_assert (kCell <= kFbDelay` | `pattern_grain_read_before_capture_write_blocksize` |
| Keep read positions in double; quantise the fraction | `plugins/O-Granulator/Source/dsp/Engine.h` · `2^-28` | `pattern_float_grain_read_position_degrades_early` |
| Draw before obtain; key draws on a monotonic per-stream counter | `plugins/O-Granulator/.planning/stages/2-dsp/SUMMARY-2.2.md` · `draw-before-obtain` | `pattern_rng_stream_interleave_blocksize` |
| A capped pool truncates every window at phase q/N; normalise with the truncated moment | `plugins/O-Granulator/.planning/stages/2-dsp/RESEARCH-2.1.md` · `Steal-oldest kills each grain at phase` | `pattern_grain_density_norm_over_cap_truncates_window` |
| Forward unison grains at one delay add coherently; jitter does not decorrelate them | `plugins/O-Granulator/.planning/stages/2-dsp/RESEARCH-2.2.md` · `Jitter does not decorrelate` | `pattern_forward_grain_read_is_coherent` |
| The loop needs a coherent (peak-bounded) tap law, not the output law | `plugins/O-Granulator/Source/dsp/OutputLaw.h` · `fbTapGain` | `pattern_overlap_raise_breaks_feedback_not_output` |
| Gate loop decay in dB/s; diffusion changes dB/s, not the sign per generation | `plugins/O-Granulator/.planning/stages/2-dsp/RESEARCH-2.4.md` · `Gate on dB/s` | `pattern_diffusion_slows_decay_per_second_not_per_generation` |
| A stolen grain moves to a fade slot with its FX state | `plugins/O-Granulator/.planning/stages/2-dsp/SUMMARY-2.3.md` · `H2 steal copy` | `pattern_grain_steal_fade_move_to_spare_slot` |
| Pin the ring size derivation with a static_assert | `plugins/O-Granulator/Source/dsp/EngineConstants.h` · `ring must hold max span + max reach + guard` | `pattern_ring_invariant_needs_static_assert` |
| The engine never writes parameters; no cross-parameter logic in listeners | `plugins/O-Granulator/.planning/stages/2-dsp/SUMMARY-2.5a.md` · `no APVTS write in` | `critical_vst3_nested_param_write_in_listener_never_reaches_host` |
| Followers run per sample, coefficients per cell | `plugins/O-Granulator/Source/dsp/ModSources.h` · `EnvFollower` | `pattern_block_rate_envelope_breaks_blocksize_invariance` |
| Tempo onsets on an absolute held anchor, never block-relative | `plugins/O-Granulator/Source/dsp/TempoTracker.h` · `anchor.ppq + (abs` | `pattern_block_relative_scheduling_drops_cross_block_events` |
| LFO phase direct from ppq under Tempo; Free accumulates | `plugins/O-Granulator/.planning/stages/2-dsp/SUMMARY-2.5a.md` · `Free LFOs always accumulate` | `pattern_global_lfo_stateless_block_state` |
| Clamp every frequency to 0.45·fs, never a fixed 20 kHz | `plugins/O-Granulator/Source/dsp/EngineConstants.h` · `kFxNyquist = 0.45` | `pattern_sc_filter_needs_nyquist_clamp` |
| No stock filter objects per grain; a hand TPT SVF in the Grain POD | `plugins/O-Granulator/.planning/research/ARCHITECTURE.md` · `default ctor is first-order and allocates` | `critical_iir_filter_default_ctor_is_first_order` |
| Tukey α = 1 is Hann (morph segment A) | `plugins/O-Granulator/.planning/research/ARCHITECTURE.md` · `Tukey α=1 IS Hann` | `pattern_tukey_taper_is_a_hann_half` |
| Store the seed as int64 | `plugins/O-Granulator/.planning/research/ARCHITECTURE.md` · `getLargeIntValue` | `critical_juce_getlargeintvalue_clamps_unsigned_64` |
| Reset follower state on a non-finite value | `plugins/O-Granulator/.planning/research/ARCHITECTURE.md` · `NaN-sticky guard` | `pattern_envelope_follower_state_sticky_nan` |
| Custom dry/wet at zero latency, not the stock mixer | `plugins/O-Granulator/.planning/research/ARCHITECTURE.md` · `its default ctor ignores` | `critical_default_drywetmixer_ignores_setwetlatency` |
| Arm allocation gates from the first block | `plugins/O-Granulator/.planning/stages/2-dsp/RESEARCH-2.6.md` · `is never armed` | `pattern_malloc_logger_alloc_gate_two_traps` |
| Re-derive a negative control whose stimulus never reaches the hazard | `plugins/O-Granulator/.planning/stages/2-dsp/SUMMARY-2.1.md` · `so it was vacuous` | `pattern_gate_stimulus_below_threshold_is_vacuous` |

## Open items

- Onsets on top of a sustained, crest-rich pad are never detected: the edge trigger re-arms only when fast < 1.41·slow (RESEARCH-2.6 R85; carried to the stage 3 DAW pass, SUMMARY-2.6 "Carried").
- One 1e30 host sample pins the Env source near 1 for about 11 s (SUMMARY-2.6 Z7h3, "decision at verify").
- The C7 CPU witness cannot see a slowed or shared core; a machine-speed check was proposed (SUMMARY-2.6, "Finding for verify").
- The harness render pool drops Z6a's freeze events (SUMMARY-2.6 deviation 11).
- Tempo burst grains sit outside the output law: up to +5.4 dB, bounded by the knee (RESEARCH-2.5b R78, accepted).
- Crush above about 93 % silences a typical −18 dBFS grain (R22; listening item, SUMMARY-2.3 "Carried").
- The old-vs-old level control margin is thin: +0.483 dB against ±0.5 dB (SUMMARY-2.2 deviation 8; rule: widen seeds, never the threshold).
- Not read here: stage-2 VERIFICATION files (outside the manifest rule) — whether verify closed the items above is for 30-10 / 30-11 to confirm against `CHANGELOG.md`. Stage 4 changed DSP in `Engine` and `FeedbackChain` (manifest row, Reader 30-10); facts above read from shipped source already reflect that state.
- Source vs planning: no disagreement found in 27 spot checks. Memory vs source: none checked beyond slugs cited (no memory text read).
