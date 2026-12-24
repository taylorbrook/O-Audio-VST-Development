# Ambisonic Effects Processing — Deep Research (Reverb, Saturation, Dynamics, EQ, Modulation)

**Research date:** 2026-12-08 · **Level 3** (`/research`, three parallel investigations, then a synthesis)
**Scope:** effects *on* an existing ambisonic stream (AmbiX = ACN channel order + SN3D normalisation, orders 1–7, Q = (N+1)² channels, input and output at the same order), with fidelity as the priority.
**Builds on (not repeated here):** `ambisonics-encoding-deep-dive.md` (SH maths and normalisations), `ambisonics-binaural-decoding-deep-dive.md` (MagLS, rotation matrices), `saf-juce-integration-guide.md`, `juce8-multichannel-spatial-audio.md`. Part C corrects that last file in places (see §S6).
**Numerical scripts:** `research/ambisonics-processing-numerics/`, which includes the IEM 240-point t-design (GPLv3, compatible with this repo's AGPL). Each claim tagged **[num]** in Part B was computed with these scripts.

**Layout of this document:**
- **Part S** (this section) is the synthesis and the decisions.
- **Part A** covers linear processing: EQ, tremolo, delay, reverb and spatial transforms.
- **Part B** covers nonlinear processing: saturation, dynamics, limiting and parametric methods.
- **Part C** covers the ecosystem: market, hosts, source material, verification, CPU and licensing.

Confidence tags inside the parts: **[src]** = primary source, **[code]** = read in IEM/SAF source, **[derived]** = the researcher's own derivation, **[num]** = numerically checked, **[UNVERIFIED]** / **[2ND]** = treat with caution.

---

## S1. The one rule

> **An ambisonic effect is correct when it commutes with rotation: `process(rotate(x)) == rotate(process(x))`.**

Rotation never mixes channels of different orders (Schur's lemma). As a result, only three kinds of processing keep the image intact for every source direction:

| Class | What | Rotation-safe? | Examples |
|---|---|---|---|
| **G: Global** | One identical LTI or LTV operation on every channel: the same coefficients, LFO phase, delay trajectory and interpolation weights | Exact, with any phase response | EQ, tremolo, chorus, delay, tape wow/flutter, crossovers, linked gain |
| **O: Per-order** | One filter or gain per order n, applied identically to all 2n+1 channels of that order | Exact, but acts as a fixed spatial blur/sharpen | max-rE weighting, "focus", order cleanup at LF |
| **S: Scalar from an invariant** | Any nonlinear function of a **rotation-invariant detector**, applied as one gain or one vector scaling to all channels | Exact | Compressor, limiter, gate, transient shaper, **vector-norm saturator** |
| *Anything else* | Different processing per channel, or a direction-dependent matrix | **Breaks** unless it is meant to be directional | Per-channel saturation and per-channel compression are **wrong**; directional EQ, compression and loudness are deliberate and designed via a t-design |

Corollaries that recur throughout:

- **Normalisation matters for every energy or norm.** In SN3D, weight each order by (2n+1) before summing squares. The invariant energy is `e = (1/Q)·Σ (2n+1)·x²_SN3D`, which reads exactly s² for a single plane wave. Without the weights, energy and diffuseness measurements are wrong and nonlinear effects behave differently depending on the format.
- **W is not a valid detector for fidelity.** It misses antiphase content. It also overshoots the decoded peak by up to 10 dB on diffuse sound and undershoots on sparse scenes. IEM's Omni and MultiBand compressors detect on W [code]. That is a quality gap a high-fidelity suite can close.
- **Directional processing should go through t-design matrices**, as `M = Yᵀ·diag(g)·Y` (scaled by 4π/L) on a design of degree ≥ 2N + the order of g. These are linear, can be interpolated exactly per sample for gain-type operators, and can be null-tested.
- **Residual form:** `x' = x + E·(f(D·x) − D·x)`. At neutral settings the output is bit-identical to the input, so null tests pass by construction, and grid artefacts scale with the effect rather than with the signal. Use this form for every directional or nonlinear mode.

## S2. Per-effect recommendations

| Effect | Recommended core | Advanced / directional mode | Never do |
|---|---|---|---|
| **EQ** | Class G: one TPT SVF or double-precision biquad cascade broadcast to all Q channels. Linear-phase is optional, but the phase must be identical on every channel | **Directional EQ** in Regalia–Mitra form `y = x + ½·M·(x − A(z)x)`: one shared allpass, with M from a t-design gain map. No comb filtering at region edges, and automatable per sample (A §2) | Separate filters for W vs X/Y/Z. Re-flattening the mic's radial filters (it boosts array noise) |
| **Tremolo / auto-pan** | Global tremolo (class G) | **Spatial tremolo:** a time-varying directional-loudness matrix (mask projectors combined per sample, exact). **Rotating tremolo:** per-sample z-rotation (one 2×2 per degree pair), wrapped in fixed rotations for any axis (A §3) | Linearly interpolating rotation matrices across large steps (the top order dips by cos(mΔ/2)) |
| **Chorus / delay / flanger / pitch** | Class G: one delay trajectory and interpolation kernel shared by all channels | A different delay per direction (t-design voices) works as a decorrelator or widener, not a transparent effect | Independent LFOs per channel |
| **Reverb** | **Hybrid** (A §5): (1) ER **mirror bank**, i.e. delayed and filtered whole-scene mirror copies; mirrors are sign flips, so this is nearly free and keeps the input's directionality. (2) Late tail: **W → decorrelating FDN with an output matrix that has orthonormal rows in N3D** (a Hadamard works directly at orders 1, 3 and 7), then N3D→SN3D | Direction-following ER: K t-design directions each feed an ER voice. Convolution: mono→Q ARIR with non-uniform partitioning (≈ 18 cMAC/sample/channel for the tail), or a K-direction early part plus a W-fed late part for full SH→SH | Feeding AmbiX straight into a generic multichannel FDN. **IEM FdnReverb does this** (scrambles direction, gives up to +11.8 dB/ch excess energy at order 7 on SN3D; derived from code, not measured) |
| **Compressor / limiter / gate / transient** | Class S: a linked gain from √e (RMS or peak), with sidechain filters applied identically | **Directional compressor:** an IEM-style mask `P = Yᵀdiag(g)Y` on a ≥ 2N design, with the complement x − Px (the two always sum back exactly), detecting e on the masked stream. **Multi-direction "directivity" compressor:** smooth the gain field across the sphere first | A per-channel compressor (collapses and steers the image) |
| **True-peak limiter** | √e bounds every unit-gain virtual microphone at any head orientation (Cauchy–Schwarz). 4× oversampled detector, 1.5–5 ms lookahead, plus a per-channel guard for fixed-point export | Scale the ceiling by the decoder's row norm to guarantee that no speaker feed clips | Detecting on W or on per-channel peaks only |
| **Saturation / drive** | **Vector-norm saturator:** `x' = x · f(√e)/√e` [derived, num]. Exactly rotation-invariant, and **mathematically identical to mono waveshaping for a single source**, so harmonics land in the source's direction at every order including FOA. Odd harmonics only, so add asymmetry with a signed W term `x·(c₁ + c₂W + …)` | **Spatial mode** (N ≥ 3): residual-form virtual-speaker saturation (decode → f → re-encode) with K ≥ 240, rising to ~900–2500 for order 7 at hot drive. Best separation between sources (−35 dB intermodulation at order 3) | **Per-channel waveshaping**: even harmonics of all sources go to the +X+Y+Z octant, the image drifts with drive (30° → 44.5°), and hard clipping collapses to cube corners [num] |
| **Tape** | Linear parts (head bump, HF loss, wow/flutter) as class G. Nonlinear part via the vector-norm or spatial saturator. **Hiss = isotropic diffuse noise** (uncorrelated in N3D), not identical noise on every channel | — | Identical noise on every channel (it becomes a point source in one corner) |
| **De-esser / dynamic EQ** | Shared dynamic filter, with the detector from e on the sidechain band | Masked: `x + (H_dyn − 1)·(P·x)` | — |
| **Per-source processing** | — | Parametric (COMPASS / HO-DirAC): 20–45 ms latency, musical noise, analysis practical only up to order 3. An "advanced" mode only | — |

## S3. The new idea worth building around: vector-norm saturation

Part B §3 [derived + num] works this out. Nothing equivalent was found in the literature or in products.

- Treat the Q-vector at each sample as one object: **`x' = x·f(√e)/√e`**. With N3D weighting, √e does not change under any rotation, so the processing is exactly rotation-invariant.
- **Single source:** identical to mono waveshaping of the source signal, with the harmonics re-encoded in the source's own direction. This is the "true spatial saturation" no competitor offers (Part C §1: the only "saturation" in the market is per-direction saturation inside Audio Brewers' compressor).
- **Multiple sources:** behaves like a stereo-linked clipper. Intermodulation products land on the partner source at about −20 dB at drive 2.
- **Distinctive character:** at higher orders the norm has a low crest factor on diffuse sound (3.9 dB vs 13.6 dB at order 7). Dry transients saturate hard while the reverb tail is barely touched. It is musically useful, but the same recording sounds different at different orders, so document it or compensate for it.
- **Cost:** about 4.6k ops/sample at order 7 with 4× oversampling, the cheapest correct option.

## S4. Fidelity rules (cross-cutting)

1. **Precision:** design every matrix (t-design projectors, rotations, decoders) in **double**. Apply them in float. Run feedback loops (FDN, IIR at low frequency or high Q) in **double** or as TPT SVF. Use FTZ/DAZ for denormals and **never inject anti-denormal DC** into SH channels.
2. **Identical everything:** the same latency for every channel (report it once), identical oversampling filters, crossovers, smoothing and parameter ramps.
3. **Source material is band-limited per order** (Part C §3, Arni data):

   | Order | em32 usable band | ZM-1 usable band |
   |---|---|---|
   | 2 | 250 Hz – 7 kHz | 250 Hz – 3.2 kHz |
   | 3 | 900 Hz – 6 kHz | 900 Hz – 3 kHz |
   | 4 | 1.8–5.1 kHz | — |

   Detectors and nonlinearities must not be driven by noisy low-frequency or aliased high-frequency high-order content. Offer an **"effective order" control**: low-pass or high-pass the higher orders in the detector or sidechain path only.
4. **t-designs:** degree ≥ 2N for an exact identity, ≥ 2N + N_g for gain maps, ≥ (k+1)N for cubic and other k-th-order nonlinear products. The IEM 240-point design (degree 21, verified exact to N = 10) is the default up to N = 7 for linear and gain work. Sizes from Hardin–Sloane: 24 (degree 7), 60 (10), 108 (14), 240 (21).
5. **Time-varying matrices:** gain-type operators can be linearly combined per sample (exact). Rotations need per-sample z-rotation or SLERP over sub-blocks of at most ~32 samples. Publish matrices to the audio thread lock-free; IEM's AmbisonicWarp uses a plain `bool` handoff, which is a data race (don't copy it).
6. **Visualiser:** accumulate the Q×Q covariance on the audio thread and decode it to a heatmap on the UI thread. That is about 13× cheaper than IEM's per-sample 426-point decode.

## S5. Verification gates (add to the repo's DSP gate family)

These come from Part C §4 and Part B §7. They fit the existing child-process render harness pattern.

| Gate | Pass criterion (starting thresholds) | Negative control that must FAIL |
|---|---|---|
| **Rotation equivariance** (the core gate) | `‖T(Rx) − R·T(x)‖/‖T(x)‖ < 1e-5` (linear) or below an agreed dB floor (nonlinear), for random Wigner-D rotations with a fixed seed. **Include off-axis directions (e.g. 30° az / 20° el)**: 0/90/180/270° hide per-channel errors | Per-channel saturation, per-channel compressor |
| DOA preservation | rE direction error < ~1° on encoded plane-wave noise bursts at t-design directions | ACN channel swap |
| Spread / energy | Change in \|rE\|, plus a per-order energy profile within tolerance | N3D-instead-of-SN3D scaling |
| Diffuse tail | N3D covariance ≈ σ²I per band (off-diagonal coherence near 0, equal energy per order) | Generic FDN on raw AmbiX |
| Channel alignment | Zero inter-channel latency skew | 1-sample skew on one channel |
| Neutral null | Every mode at neutral settings nulls against the input (residual forms guarantee this) | — |
| Existing gates | Click, alloc and NaN gates applied per channel, unchanged | — |

## S6. Host and platform facts that shape the product

From Part C §2. JUCE behaviour was read in the 8.0.15 source and has **not been tested in a host yet**.

- **Accept layouts by channel count, not by `getAmbisonicOrder()`:** any Q ∈ {4, 9, 16, 25, 36, 49, 64} with in == out. Reaper VST3 at orders 4–7 is still broken when gated on JUCE's ambisonic layout detection (forum, June 2025, unresolved).
- **VST3:** 64 channels (7th order) is the hard ceiling. JUCE 8.0.15 includes the 2023 fix for 5th–7th-order speaker-arrangement conversion.
- **AU (JUCE 8.0.15 wrapper):**
  - It advertises HOA layout tags only up to order 5 (36 ch).
  - It probes channel configs only up to 16 ch, and only 8 when Logic is the host.
  - Making the default bus 64 ch, or accepting any in == out count, works around both.
- **Logic has no ambisonic track type.** FOA works only on a **Quad** track, so accept `quadraphonic()` as FOA input and verify channel order with a ping test. Logic is essentially an FOA-only host for this suite.
- **Other hosts:**
  - Reaper 7 (128 ch per track) is the primary HOA host.
  - Nuendo/Cubase officially stop at order 3.
  - Pro Tools reaches order 7 but needs AAX (out of scope).
  - Ableton and Bitwig: stereo tracks only.
- **Correction to `juce8-multichannel-spatial-audio.md`:** its earlier "24-channel VST3 note" is superseded by the 64-channel ceiling above. Its DAW matrix should be updated with the Logic Quad-track and AU-probe facts.

## S7. Market gaps (Part C §1)

| Gap | Current state |
|---|---|
| **True spatial saturation** (vector-norm and spatial modes) | Unclaimed |
| **Algorithmic reverb at orders 5–7 in VST3/AU** | Blue Ripple's 7th-order reverb is VST2/AAX only, at £420 |
| **True-peak limiter that bounds every decoded direction** | Missing |
| **Spatial tremolo / modulation** | Essentially absent |
| **Published fidelity measurements** | No vendor publishes any. The gates in §S5 are themselves a selling point ("rotation-invariant to −100 dB") |

IEM is free but has no AU build and supports its VST3 binaries only up to order 3. Its compressors detect on W only, and its FDN reverb is not ambisonic-correct.

## S8. Suggested build order (CPU at order 7, 48 kHz)

1. **Shared module first:** `ambi-core` with SN3D↔N3D, the invariant energy e, t-design tables (24/60/108/240 points, ISC from SAF or GPL from IEM), projector builders, Wigner-D rotation, a lock-free matrix publisher, and a covariance analyser. Pair it with the **equivariance test harness**. All later plugins depend on this.
2. **Ambi Dynamics:** linked compressor, gate and transient shaper on √e, a true-peak limiter, and a directional mask mode. Trivial CPU; mask mode ≈ 0.2–0.3 GFLOP/s.
3. **Ambi Saturator:** vector-norm saturation plus W asymmetry, 4× oversampling, an optional spatial mode (≈ 4.5 GFLOP/s at order 7 with 4× oversampling; oversample after decoding, ~2.7× cheaper), and tape linear stages. **This is the differentiator.**
4. **Ambi EQ + Tremolo:** class G EQ, directional Regalia–Mitra EQ, and spatial/rotating tremolo. Cheap.
5. **Ambi Reverb:** mirror-bank early reflections plus a W→FDN tail with orthonormal N3D output, and an optional ARIR convolution mode. Factory IRs only from CC-BY sets (Arni, Motus, EigenScape, many OpenAIR rooms); METU and 3D-MARCo are non-commercial, so test-only.

**Licensing:** IEM (GPLv3+), SPARTA (GPLv3) and SAF (ISC core, GPLv2+ modules) can all be combined with the repo's AGPL-3.0.

## S9. Open items / to verify before committing

- Measure IEM FdnReverb's SN3D excess energy; the +11.8 dB/ch figure is derived from code, not measured.
- Confirm the AU and Logic behaviour (Quad-track channel order, >16-ch probing) in a host. Confirm Reaper VST3 behaviour at orders 4–7 on JUCE 8.0.15.
- Sound and listening check of the vector-norm saturator on real multi-source HOA material: does the diffuse-crest-factor effect help or hurt?
- Not fetched, cited from memory: Zotter & Frank ch. 5 (behind an authentication redirect) and several paper citations in Parts A and B (marked there).
- Internals of the Blue Ripple and Noise Makers compressors/limiters are undocumented.

---


# Part A. Linear and Time-Varying-Linear Processing in the Spherical-Harmonic (SH) Domain

Scope: effects that act on an existing AmbiX stream (ACN order, SN3D normalisation, orders 1–7, Q = (N+1)^2 channels) and are linear, either time-invariant or time-varying. This covers EQ, gain and tremolo, delay-based modulation, reverb, and directional transforms. Nonlinear processing (saturation, compression), the DAW ecosystem and testing are covered elsewhere. Encoding math, normalisation conversion, MagLS and the rotation recursions are assumed known.

Notation:
- `chi(t)` is the Q x 1 vector of SH signals. Index `(n,m)` means order n and degree m, with ACN index `q = n^2 + n + m`.
- `y_N(theta)` is the Q x 1 vector of real SH up to order N, evaluated in direction theta.
- **N3D** is orthonormal: `∫_{S^2} y y^T dθ = I` (4π-normalised variants differ only by a global scale).
- **SN3D**: `Y^SN3D_nm = Y^N3D_nm / sqrt(2n+1)`. Write `S = diag(1/sqrt(2n_q+1))`, so `chi_SN3D = S chi_N3D`.
- A t-design is a set `Θ = {θ_l}, l = 1..L` that integrates every polynomial of degree ≤ t exactly: `∫ f dθ = (4π/L) Σ_l f(θ_l)`.
- `Y_Θ = [y_N(θ_1) … y_N(θ_L)]` is a Q x L matrix.

**Do all matrix design in N3D, then convert.** In N3D the identities are clean: rotations are orthogonal, and an ideal diffuse field has covariance `∝ I`. Convert a designed N3D operator to the SN3D/AmbiX stream with `T_SN3D = S T_N3D S^{-1}`. This conversion is a similarity transform, so the operator stays the same; only the coordinates change.

---

## 1. The rotation-invariance principle: what is safe, and why

### 1.1 Rotations are block-diagonal in order

A rotation `g ∈ SO(3)` of the sound scene maps the SH coefficients by

```
chi' = R(g) chi,        R(g) = blkdiag_n { D^n(g) },   D^n ∈ R^{(2n+1)x(2n+1)}
```

`D^n` is the real Wigner-D matrix (Ivanic/Ruedenberg recursion). The block structure follows because the order-n harmonics span an invariant subspace: the Laplace–Beltrami eigenvalue `-n(n+1)` is rotation-invariant. A rotated `Y_nm` is therefore a combination of `Y_nm'` of the **same n** only. Zotter & Frank (2019, §5.2.2) state this explicitly: "T is actually block diagonal T = blkdiag_n{T_n}". In N3D each `D^n` is orthogonal.

### 1.2 Schur's lemma: the only operators that commute with every rotation

Each order-n subspace carries the (2n+1)-dimensional real irreducible representation of SO(3). These irreps are absolutely irreducible, and different n give inequivalent irreps. Schur's lemma then gives:

> A linear operator `T` (Q x Q, possibly a matrix of transfer functions `T(z)`) satisfies `T R(g) = R(g) T` for **all** g **iff** `T = blkdiag_n { c_n · I_{2n+1} }`. With frequency dependence: `T(z) = blkdiag_n { H_n(z) I_{2n+1} }`.

Consequences, in increasing order of risk:

| Class | Form | Commutes with rotation? | Spatial meaning |
|---|---|---|---|
| A. Global | `H(z) · I_Q` (same filter, gain or delay on every channel) | yes | Every point of the scene is processed identically. Directions are untouched. |
| B. Per-order | `blkdiag_n{ H_n(z) I_{2n+1} }` | yes | An isotropic, axisymmetric spatial convolution kernel (Funk–Hecke). Same "blur kernel" for every direction, possibly frequency-dependent. |
| C. Anything else | e.g. different filters on `X` and `Y`, or on two channels of the same order | **no** | A direction-dependent operator. Only legitimate if it is *designed* as one (§2.3, §3, §6). |

Class B is the Funk–Hecke statement. Any isotropic spatial convolution on the sphere, `x'(θ) = ∫ k(θ·θ') x(θ') dθ'`, has SH coefficients `chi'_nm = κ_n chi_nm` with `κ_n = 2π ∫_{-1}^{1} k(μ) P_n(μ) dμ`. Per-order weights are therefore a spherical convolution. Max-rE weights `a_n = P_n(cos(137.9°/(N+1.51)))` (Zotter & Frank eq. A.46, §4) are exactly such a kernel.

### 1.3 What a different filter on W versus X/Y/Z does

Take N = 1, a plane wave from `θ_s` with signal `s`, and a virtual cardioid-family pickup aimed at θ, with γ = the angle between θ and θ_s. Apply `H_0` to W and `H_1` to X, Y, Z (this is class B, so it is rotation-safe but not transparent). In N3D the pickup output becomes

```
p(θ, ω) ∝ s(ω) [ H_0(ω) a_0 + 3 H_1(ω) a_1 cos γ ]
```

- **Magnitude mismatch.** If `|H_1| > |H_0|` in a band, the kernel moves toward a figure-8 in that band. The rear lobe (γ = 180°) becomes strong and **antiphase**. On loudspeakers this gives phasiness and a source that jumps to the opposite side. Binaurally it gives in-head or inverted localisation. If `|H_1| < |H_0|`, the kernel moves toward omni: the image blurs and the source "fills the room". A W-only highpass is the classic error: the bass becomes a pure dipole field.
- **Phase mismatch.** `arg(H_1/H_0) ≠ 0` makes the kernel complex. The front and back contributions no longer add or cancel as designed, so the rE vector shrinks. When the phase difference exceeds 90°, the velocity vector rV can **point backwards**. In frequency terms: rotation-safe, but frequency-dependent smearing of localisation, and comb filtering at the listener when decoded to speakers.
- Generalising to order N: any per-order magnitude or phase mismatch is a frequency-dependent spatial blur or sharpen kernel. It is isotropic, never "steered". It is still a defect unless it is intended (order-dependent smoothing, §2.4).

Different filters *within* an order (class C, e.g. X filtered but not Y) make the result depend on source direction. The sound changes as the source moves. Rotating the scene before versus after the effect gives different results, so a head-tracked binaural renderer will "unlock" the timbre from the scene.

### 1.4 Practical rules

1. **Shared coefficient trajectory.** A class-A process must use *bit-identical coefficients* on all Q channels at every sample. Smooth parameters once and broadcast; never keep per-channel `SmoothedValue`s that might start at different times. The same applies to delay-interpolation fractions, LFO phase, biquad coefficients and convolution partitions.
2. **Same structure on every channel.** Use the same filter topology, the same state layout, and the same latency. SIMD across channels is ideal: four or eight channels per lane-vector run literally the same code.
3. **Rounding differences are acceptable; structural differences are not.** Float rounding that differs per channel (scalar tail versus SIMD body, FMA contraction) produces errors near -140 dBFS. Spatially this is a negligible diffuse noise. It does break bit-exact null tests, so gate with a tolerance.
4. **SN3D and N3D are irrelevant to rotation-safety.** They differ by per-order scalars (class B), which commute with everything in classes A and B.

---

## 2. EQ

### 2.1 Global EQ (class A)

Any EQ applied identically to all Q channels is safe, **independent of its phase response**. Minimum-phase, linear-phase, mixed-phase and IIR are all fine, because the same transfer function multiplies every SH coefficient. This is what IEM MultiEQ and mcfx_filter do. Zotter & Frank §5.3 describe it as "each of the Ambisonic signal's channels is filtered by the same parametric equalizer".

The phase choice is therefore a *musical* decision (pre-ringing versus phase distortion), not a spatial one. The one spatial constraint: **every channel must have the same latency**. Report it with `setLatencySamples()` in `prepareToPlay()`. If an ambisonic bus is ever split (dry W path versus processed path, sidechains, parallel or multiband sums), all branches must be latency-matched *and phase-matched*. The phase match is the subtle part:

- **Multiband splits.** Linkwitz–Riley crossovers sum to an allpass, not to unity. If you split, process only some bands, and recombine, every Q channel must see the same LR allpass. Do not bypass one band on some channels.
- **Bass management.** Use LR4 on both W→sub and Q→decoder paths for phase equality (Zotter & Frank §5.3).

**Topology for high-fidelity EQ:**
- At low frequency and high Q (below ~100 Hz at 96 kHz), float DF2T biquads have coefficient-quantisation and noise-shaping problems. Run the filters in **double**. 64 channels of double TDF-II biquads is cheap on modern CPUs.
- For **modulated or automated** EQ, use the Zavalishin TPT/ZDF SVF (Cytomic/Simper "SvfLinearTrapOptimised2"). Its state is well-behaved under per-sample coefficient change, it does not blow up under fast modulation, and the update cost is low. Compute coefficients once per sample or per sub-block and broadcast them to all channels (rule 1).
- For linear-phase EQ, use partitioned FFT convolution with one kernel shared by all channels. One forward FFT per channel and one shared kernel spectrum is cheap, because the kernel FFT is computed once.

### 2.2 What not to touch: mic-encoding (radial/holographic) filters

Recordings from spherical arrays (Eigenmike em32/em64, Zylia, or first-order tetrahedral arrays after A→B conversion) were encoded with **order-dependent radial (holographic) filters** `1/b_n(kr)`:
- They are regularised (soft-limited to roughly +10 to +20 dB, Tikhonov or "soft-clip" limiting). As a result the effective order is frequency-dependent: at low frequency, higher orders are attenuated or noisy.
- Above the spatial-aliasing frequency `f ≈ N c / (2π r)`, the orders are corrupted.

These are class-B filters baked into the stream. Rules:
- **Never** "re-flatten" per order in post. Boosting high orders at low frequency only amplifies array self-noise, which comes out spatially as hiss with an odd directional character.
- Global (class A) diffuse-field or timbral EQ is fine.
- Per-order **attenuation** (smoothing high orders at low frequency where they are noise, or above the aliasing frequency) is a legitimate, rotation-safe cleanup tool. Section 2.4 covers it.
- If you add synthetic content at full order (for example a reverb tail, §5), consider optionally matching the recording's order-versus-frequency envelope, using a per-order filter on the synthetic part, so the synthetic and recorded parts have the same spatial resolution. This is a design suggestion; I found no published evaluation of it.

### 2.3 Directional EQ (class C, designed)

The goal is a spatial-and-spectral gain function `G(θ, ω)`. The general SH-domain operator is

```
T(ω) = ∫ y_N(θ) G(θ,ω) y_N(θ)^T dθ  ≈  (4π/L) Y_Θ diag(G(θ_l, ω)) Y_Θ^T     (N3D)
```

This is Zotter & Frank eq. 5.9 with frequency added. Three implementations, in order of preference:

**(a) Regalia–Mitra form. Recommended: one matrix, Q allpasses, and graceful spatial interpolation.**

A peaking or shelving filter in Regalia–Mitra form is

```
H(z; K) = 1 + (K - 1)/2 · (1 - A(z))
```

where `A(z)` is a second-order allpass (peak) or a first-order allpass (shelf), whose coefficients depend only on f_c and bandwidth, and K is the linear gain at f_c. The **gain enters linearly**. A direction-dependent gain `K(θ)` therefore gives

```
T(z) = I + ½ (1 - A(z)) · M,      M = (4π/L) Y_Θ diag(K(θ_l) - 1) Y_Θ^T
```

Per sample: run one allpass per channel (Q allpasses, all with identical coefficients, so this is class A), form `d = x - A x`, then `y = x + 0.5 · M d`. For N = 7 that is 64 allpasses plus one 64 x 64 matrix-vector product per band.

Advantages:
- A source on a region boundary gets the *interpolated gain* `1 + w(K - 1)`. This is still a valid peaking EQ with the same f_c and bandwidth. There is no comb filtering between regions, because all regions share the allpass phase.
- M is linear in K(θ), so automation can interpolate M linearly per sample with no artefacts (§3.3).

Caveat: with a single allpass, the cut bandwidth is narrower than the boost bandwidth. Classic RM asymmetry; Zölzer uses a different allpass coefficient for cuts. If K(θ) mixes boosts and cuts, choose one convention and document it. (Medium confidence that this matters audibly.)

**(b) Region projectors plus per-region filters.** Pick K smooth spatial windows `w_k(θ)` with `Σ_k w_k = 1`. Build the projectors `P_k = (4π/L) Y_Θ diag(w_k(θ_l)) Y_Θ^T`. Then `y = Σ_k H_k(z) (P_k x)`, which costs K·Q filters. When the `H_k` have different phases, overlapping regions produce *phase-mixed* sums, `(1-w)H_a + wH_b`, which can comb. Use linear-phase `H_k`, or write `y = x + Σ_k (H_k - 1) P_k x`. The second form is benign for small boosts and cuts. This is the structure of IEM DirectionalCompressor's mask: a projector `P1` built from a 240-point t-design with sqrt(4π/L) normalisation, symmetric by construction.

**(c) Decode → filter per point → re-encode.** `y = (4π/L) Y_Θ diag(H_l(z)) Y_Θ^T x` costs L filters (L = 240 at order 7 with IEM's design). Use it only if `G(θ, ω)` is truly arbitrary per point. Neighbouring points overlap strongly (each point's beam is about ±137.9°/(N+1.51) wide), so differing phases between neighbours comb. Same advice as (b).

**Avoid rank-1 "beam → EQ → re-encode as point source"** for anything except a deliberate spotlight effect. With `y = x + (H - 1) y_N(θ_b) w^T x` and `w^T y_N(θ_b) = 1`, energy from *off-axis* sources that leaks into the beam is re-encoded **at θ_b**, so sources get dragged toward the beam. Region projectors (b) keep off-axis content in place because `P_k` has rank up to Q.

**Spatial resolution limit.** A directional EQ on an order-N stream cannot be sharper than the order-N kernel. Exact processing of `x(θ)G(θ)` would need order `N + N_G`. Truncating back to N leaks the effect into neighbouring directions. The max-rE spread is ±137.9°/(N+1.51):

| N | spread |
|---|---|
| 1 | ±55° |
| 3 | ±30° |
| 5 | ±21° |
| 7 | ±16° |

Size the UI's minimum region width to this, and use smooth windows (raised-cosine caps or von Mises–Fisher `exp(κ θ·θ_0)`) rather than steps. A step cap is not band-limited: it rings (Gibbs) in the SH domain and aliases on any finite t-design. Zotter & Frank §5.2.3 note that the stepped `ambix_directional_loudness` "will need [larger order] to be lossless".

### 2.4 Per-order filtering ("order EQ", smoothing): legitimate class B

Per-order filters `H_n(z)` are rotation-safe. They act as isotropic, frequency-dependent spatial blur or sharpen. Uses:
- Order-dependent low-frequency cleanup of array noise (§2.2).
- A "spatial focus / blur" control: crossfade the per-order weights between `{1}` and max-rE, or truncate smoothly toward lower order.
- Matching a synthetic part to a recording (§2.2).

Pitfalls:
- **Phase.** If the `H_n` are IIR with different phase per order, the effective spatial kernel becomes complex and frequency-dependent (§1.3). Use linear-phase FIRs with *equal latency* for all orders. Alternatively, use complementary designs whose phases match: same allpass core, different gain, as in the RM form above.
- **Energy.** Per-order gains change diffuse-field energy by `Σ_n (2n+1) |H_n|^2 / Q` (N3D, relative). For a plane wave the energy is weighted by `(2n+1)` per order (Unsöld). Compensate with a global gain if the control is meant to change only "focus".
- **Do not bake max-rE into a stream.** Max-rE is normally applied in the decoder (it is part of AllRAD, MagLS and similar). Baking it in gets it applied twice downstream. It is fine as a creative "blur" if labelled as such.

---

## 3. Gain modulation: tremolo, directional loudness, auto-pan

### 3.1 Global tremolo

`y(t) = g(t) chi(t)` with one `g(t)` for all channels is class A, time-varying, and trivially safe. Smooth `g` per sample.

### 3.2 Directional loudness and directional tremolo (Kronlachner, `ambix_directional_loudness`)

The generic re-mapping and re-weighting formalism (Zotter & Frank eq. 5.3/5.4, from Kronlachner 2014) is

```
x̃(θ̃, t) = g(θ) x(θ, t),   θ̃ = τ(θ)
χ̃ = T χ,   T = ∫ y_Ñ(θ̃) g(τ^{-1}θ̃) y_N(τ^{-1}θ̃)^T dθ̃  ≈ (4π/L̂) Y_{Ñ,Θ} diag{g(τ^{-1}Θ)} Y_{N,τ^{-1}Θ}^T
```

For directional loudness, τ is the identity:

```
T = (4π/L) Y_Θ diag(g(θ_l)) Y_Θ^T        (N3D, Q x Q, symmetric, PSD if g ≥ 0)
```

**Exactness and order expansion.** If `g` is band-limited to order `N_g`, then `x·g` has order `N + N_g` (a product of polynomials adds degrees). Expressed through Gaunt coefficients, `[T]_{q q'} = Σ_p γ_p ∫ Y_q Y_{q'} Y_p` (Alary 2019 eq. 31–32; Zotter & Frank §5.2.3).
- With a t-design the sum is exact when **t ≥ 2N + N_g** for the truncated (Q x Q) operator, or `t ≥ N + Ñ + N_g` for an expanded output order Ñ.
- Truncating the output back to N discards the components between orders N+1 and N+N_g. This spatially low-passes the effect: the window edge is smeared to the order-N resolution. Truncation loses energy (`||T x|| ≤ ||x||·max|g|`) but never adds energy: T is a compression of the multiplication operator, with norm ≤ max|g|. That matters for stability inside feedback loops (§5.4).
- If g is *not* band-limited (steps, warps), no finite t is exact. The error is aliasing of g's high orders into the kept band. Mitigations: smooth g, or use t much greater than 2N. IEM uses the 240-point t = 21 design for order-7 masks and warps, which leaves 7 orders of headroom for g. AllRADecoder uses a 5200-point design.

**Directional tremolo.** Let `g(θ, t) = 1 - d·(1 - ℓ(t))·w(θ)`, where `w` is a smooth window and `ℓ` an LFO in [0, 1]. A general separable form is `g(θ,t) = Σ_k c_k(t) w_k(θ)`. Because T is linear in g:

```
T(t) = Σ_k c_k(t) P_k,    P_k = (4π/L) Y_Θ diag(w_k(Θ)) Y_Θ^T  (precomputed, double → float)
y(t) = Σ_k c_k(t) (P_k x(t))
```

This is exact per sample, with no zipper noise, at a cost of K matrix-vector products. With a constant term (`P_0 = I`), a one-region tremolo is `y = x - d(1-ℓ(t)) (P_1 x)`: one Q x Q matvec per sample, and the gain applies per sample with no interpolation error.

**Moving (rotating) spatial patterns, such as a "lighthouse" tremolo:**

```
g(θ,t) = g_0(R(t)^T θ)   ⇒   T(t) = R(t) T_0 R(t)^T
```

Compute this per block, or implement it as rotate → fixed `T_0` → inverse-rotate per sample using the cheap z-rotation in §3.4.

### 3.3 Zipper-free time-varying matrices

Four schemes, ordered by cost:

1. **Per-sample linear combination of precomputed matrices** (above). Exact whenever the operator is linear in its parameters: directional gains, and the M of the RM directional EQ.
2. **Per-block linear crossfade of the output**: `y = (1-α) T_old x + α T_new x`, or equivalently linear matrix interpolation over the block. SAF's `rotator` does this: `ROTATOR_FRAME_SIZE` fade-in/fade-out vectors applied to the outputs of `prev_M_rot` and `M_rot`. IEM `AmbisonicWarp` uses `addFromWithRamp(T_old → T_new)`.
   - This is **exact for gain-type operators**, because the interpolated matrix equals the matrix of the interpolated gain function.
   - It is **inexact for rotations**: a convex combination of two rotations is not a rotation. For a z-rotation step Δ within a block, the order-n, degree-m component at the block midpoint has magnitude `|cos(mΔ/2)|`. The highest orders momentarily lose energy and blur.
   - Worked example: N = 7, a fast head turn of 360°/s, a 512-sample block at 44.1 kHz. Δ ≈ 4.2°, giving `cos(7·4.2°/2) = 0.967`, about -0.3 dB, recurring every block. Fine for head tracking. Not fine for fast auto-pan at high order.
   - Keep `N·Δ ≪ 1 rad` per interpolation segment: sub-block to 16–64 samples, or use (3).
3. **Sub-block recomputation** of the true matrix: Ivanic recursion, or quaternion SLERP of the rotation then recursion, every 16–64 samples, with linear interpolation inside the sub-block. Recursion costs O(N^4) flops in practice per matrix, roughly tens of µs at order 7 in double. Recursion in float accumulates error with order, so compute in double.
4. **Per-sample exact rotation by factorisation** (§3.4), for rotation-type modulation.

**Thread safety.** Matrices computed off the audio thread must be published with a lock-free double buffer or atomic-pointer swap; the audio thread then ramps from old to new. In the IEM `AmbisonicWarp` code I read, a worker thread writes `_Tnew` while the audio thread may read it, guarded by a plain `bool updateReady` (kronihias fork, `resources/AmbisonicWarp.h`). That is a data race. Do not copy the pattern.

### 3.4 Auto-pan via per-sample z-rotation (exact and cheap)

Rotating the scene by azimuth φ maps each `(n, ±m)` pair, for m > 0 (ACN real SH: `+m ∝ cos mφ`, `-m ∝ sin|m|φ`), as

```
c'_{n, m}  = cos(mφ) c_{n,m} - sin(mφ) c_{n,-m}
c'_{n,-m}  = sin(mφ) c_{n,m} + cos(mφ) c_{n,-m}
```

This is Zotter & Frank eq. 5.7/5.8. m = 0 channels are unchanged, and the pair coefficients depend only on m, not on n. Per sample you need `cos(mφ), sin(mφ)` for m = 1..N. Compute `cos φ, sin φ` once, then use the Chebyshev recursion `cos(mφ) = 2cosφ·cos((m-1)φ) - cos((m-2)φ)` (same for sin), or complex multiplication. Use double for the recursion to avoid drift. Cost is about 4 mults per channel pair: under 300 flops per sample at order 7.

For an arbitrary rotation axis **a**, precompute a fixed `R_a` (block-diagonal) that maps **a** to z. Then `y = R_a^T Rz(φ(t)) R_a x` costs two fixed block-diagonal matvecs (Σ(2n+1)^2 = 680 MACs each at N = 7) plus the per-sample z-rotation. Rotation is orthogonal in N3D, so this is energy-preserving and artefact-free at any speed. The audio-rate limit is only the Doppler-like FM sidebands, which belong to the effect.

```cpp
// per sample, N3D or SN3D (z-rotation is per-order-scalar-agnostic)
double c1 = std::cos(phi), s1 = std::sin(phi);
double cm = 1.0, sm = 0.0;                     // m = 0
for (int m = 1; m <= N; ++m) {
    const double cn = cm * c1 - sm * s1, sn = sm * c1 + cm * s1; cm = cn; sm = sn;
    for (int n = m; n <= N; ++n) {
        const int qp = n*n + n + m, qm = n*n + n - m;
        const float a = x[qp], b = x[qm];
        y[qp] = float(cm * a - sm * b);
        y[qm] = float(sm * a + cm * b);
    }
}
for (int n = 0; n <= N; ++n) y[n*n + n] = x[n*n + n];  // m = 0 untouched
```

(Use the angle-addition recursion here, `cos((m)φ)` from `cos((m-1)φ)`, which is numerically fine for N ≤ 7 in double.)

### 3.5 Classification: energy-preserving or not

- **Energy-preserving** (orthogonal in N3D, for any field): rotation, mirror, per-sample z-rotation auto-pan, and frequency-dependent rotation (§4.3). The last is paraunitary because it is orthogonal at every ω.
- **Not energy-preserving:** directional loudness or tremolo (by design), warping and zoom, per-order weighting, and truncation of any expanded operator. Decide whether a control should preserve *loudness* (W energy, or total N3D energy). If so, add an explicit compensation gain.

---

## 4. Delay, chorus, flanger, vibrato, widening

### 4.1 Shared delay lines

A delay `D(t)`, fixed or modulated, applied identically to all Q channels is class A even when time-varying. Delay commutes with the constant SH mixing, so the effect is "every direction of the scene is chorused identically". Requirements:
- **Identical fractional-delay coefficients per sample.** Compute the interpolator weights once and apply them to Q channels. Lagrange or Hermite FIR interpolation is stateless, so it is trivially identical. Thiran allpass interpolation is stateful but linear, and with identical coefficient trajectories the per-channel states remain consistent; any reset or transient handling must also be identical. IEM RoomEncoder uses SIMD Lagrange weights from a lookup table.
- **Identical feedback paths.** A flanger with feedback `y = x + a·D{y}` per channel is still class A. A saturating feedback path is nonlinear and belongs to the other agent's scope.
- Memory: 64 channels x 2 s x 96 kHz x 4 bytes ≈ 49 MB. Use a single interleaved ring buffer (Q floats per frame), which is SIMD-friendly. One read pointer and one set of weights serve all channels.
- **Pitch shifters, phase vocoders, granular:** the same rule applies to *all decisions*. Grain onsets, windows, transient detection and phase-vocoder phase propagation must be computed once and applied to every channel. A per-channel phase vocoder with its own phase locking scrambles inter-channel phase and destroys the image. Make decisions on W (or on a beam) and apply the same phase advance to every SH channel. This follows from the same principle: inter-channel relative phase *is* the spatial information.

### 4.2 Per-direction modulation (decorrelating chorus or "spatial shimmer")

Decode to a t-design, give each virtual point its own modulated delay, and re-encode:

```
y = (4π/L) Σ_l y_N(θ_l) · D_l{ y_N(θ_l)^T x }
```

This is no longer a gain-type operator. Neighbouring virtual points overlap (their beams are wide), so differing delays comb-filter any source lying between points. The result is a **diffusing or widening** effect, not a transparent one. It is a useful creative tool, but it is a decorrelator, so treat its output energy and coherence like a reverb (§5.5). Using fewer, larger regions with smooth windows (region projectors, §2.3b) reduces combing.

### 4.3 Frequency-dependent rotation for widening and diffuseness (Zotter et al.; Zotter & Frank §5.5)

Rotate each `(n, ±m)` pair by a frequency-dependent angle `m φ̂ cos(ωτ)`. Each pair is processed by a 2 x 2 filter matrix:

```
R(mφ̂ cos ωτ) = [ g1  g2 ; -g2  g1 ],   g1(ω)=cos(α cos ωτ), g2(ω)=sin(α cos ωτ), α = m φ̂
g1(t) = Σ_q J_|q|(α) cos(π|q|/2) δ(t - qτ),   g2(t) = Σ_q J_|q|(α) sin(π|q|/2) δ(t - qτ)
```

The taps are sparse, typically |q| ≤ 5. The **causal-only (q ≥ 0)** variant sounds more natural in listening tests while keeping most of the effect. τ ≈ 1.5 ms gives widening; τ ≈ 15 ms gives distance and diffuseness. Quality degrades for φ̂ above 80°. The operator is orthogonal per frequency, so it is energy-preserving. It is a z-axis effect (widening in azimuth); for another axis, wrap it in fixed rotations. Width saturates above N > 2 in the reported experiment.

---

## 5. Reverb

### 5.0 Physics and targets: what a correct ambisonic diffuse tail is

**Ideal diffuse field** (Zotter & Frank App. A.3.7, eq. A.53–A.55). The field consists of uncorrelated plane waves from all directions, `E{a(θ_1)a(θ_2)} = σ^2 δ(θ_1·θ_2 - 1)`. Its SH coefficients satisfy

```
E{ χ_nm χ_n'm' } = σ^2 δ_nn' δ_mm'          (N3D: all channels uncorrelated, equal energy)
SN3D: E{|χ_nm|^2} = σ^2 / (2n+1);   Σ_m E{|χ_nm|^2} = σ^2 for every order n
```

**Plane wave** (Unsöld / pseudo-allpass, eq. A.52): `Σ_m |χ_nm|^2 = (2n+1)|χ_00|^2` in N3D. This is the same order-energy profile as a diffuse field, but the energy is *coherent* (rank-1) rather than spread over a diagonal covariance. The distinction between a plane wave and a diffuse field lies entirely in the **inter-channel covariance**, not in per-channel energies.

**Targets for a synthetic tail:**
1. Covariance in N3D ≈ `σ^2(ω,t) I` in every band, after the mixing time.
2. W (SN3D) level equal to the intended mono reverb level.
3. Near-zero active intensity (`Re{W* [X Y Z]} ≈ 0`). Equivalently, DirAC diffuseness ψ → 1.
4. The required energy profile per order: in SN3D, each channel of order n carries `1/(2n+1)` of W's energy.

**Failure modes:**
- **"Collapsed" or "in-head" tails.** The tail is too coherent across channels, for example W-only output, per-order filters only (§5.2), or too few independent sources. Decoded to speakers, all speakers carry nearly the same signal, which collapses to the nearest speaker off-centre or to inside the head binaurally. Zotter & Frank Fig. 5.18 (Frank 2016) shows the envelopment sweet spot growing with order for SDM-processed reverb.
- **Wrong order-energy profile.** Equal per-channel energy *in SN3D* means the high orders are too strong by `(2n+1)`, i.e. +11.8 dB per channel at n = 7. Too little high-order energy means a blurred, "small", low-order tail.
- **Spectral brightening** from SDM-style directional modulation of the tail (§5.3).

### 5.1 Why a rotation-invariant reverb cannot be diffuse (an important design fact)

A linear time-invariant SH→SH reverb that commutes with rotations is, by Schur, `T(z) = blkdiag_n{H_n(z) I}`. For a plane-wave input, the output covariance at each frequency is

```
C(ω) = diag(H_n(ω)) y(θ_s) y(θ_s)^T diag(H_n(ω))^H |S(ω)|^2     → rank 1
```

At every frequency the result is a single coherent, axisymmetric "virtual source" around θ_s, never a diffuse field. **A diffuse tail necessarily needs an operator that is not rotation-invariant in each realisation**, for example a decorrelating MIMO network. It can be rotation-invariant only *statistically*: the expected covariance is `∝ I` for every input direction. Corollary: "SH-domain reverb with per-order filters" is a coloured, direction-preserving spatial blur, not a room.

### 5.2 Ways to feed an ambisonic input into a reverb

| Strategy | What it does | Verdict |
|---|---|---|
| **W only → diffuse generator → Q outputs** | Input direction ignored. Physically reasonable for the **late** tail, which is nearly independent of source position in real rooms after the mixing time. | Recommended for the late tail. Cheapest. |
| **Per-channel independent reverbs** (channel q → reverb q → channel q, mutually decorrelated IRs) | Output covariance `diag(|Y_q(θ_s)|^2)`. Directional power `p(θ) = Σ_q |Y_q(θ_s)|^2 Y_q(θ)^2` is **symmetric under θ → -θ for odd-order terms**: axis information is kept, polarity is lost, so a front source reverberates front *and* back equally. With equal energy in SN3D channels, the high orders are too loud (§5.0). | Avoid as a "correct" design; it can be a creative colour. This is roughly what feeding an AmbiX bus into a generic multichannel FDN does (see IEM below). |
| **Decode to K directions (t-design or a few beams) → K decorrelated reverbs → re-encode at the same directions** | Output covariance `Σ_k |w_k(θ_s)|^2 y(θ_k) y(θ_k)^T`. A directional-diffuse tail concentrated around the source direction, decorrelated across directions. With isotropic input it becomes fully diffuse if the K points form a t ≥ 2N design and K ≥ Q. | Recommended for **direction-dependent early and late reverb**. Cost: K reverb voices. |
| **SH-domain per-order decay (class B)** | Coherent spatial blur (§5.1). | Not a reverb tail on its own. Usable *after* a decorrelating stage to shape spatial resolution over time. |
| **Mirror early-reflection bank** (§5.6) | Whole-scene mirror copies, delayed and filtered. Preserves each source's direction relationship. | Recommended for early reflections of a recorded scene. Very cheap. |

**Recommended hybrid** for a high-fidelity ambisonic reverb on a recorded scene:

```
y = x_dry
  + ER(x)                          // mirror bank or direction-dependent K-voice ERs (0–80 ms)
  + Encode_diffuse( FDN( B·x ) )   // late tail; B = W-only or a low-order directional injection
```

A crossfade window between ER and tail should sit around the mixing time. That is tens of ms, growing with room volume; Lindau et al. 2012 give predictors. I have not verified their exact coefficients, so check before use.

### 5.3 Convolution with ambisonic RIRs (ARIRs)

**Mono → SH (a "mono-to-ARIR" convolver).** One measured or synthesised SRIR `h_q(t)` per SH channel (Q IRs). The input is a mono source or the W channel. Output: `y_q = h_q * s`. This is exactly what `mcfx_convolver` and SPARTA `MultiConv`/`MatrixConv` are used for.

Sources of `h_q`:
- Direct SH measurement with an Eigenmike (order ≤ 4 for em32, higher for em64), with radial-filter caveats (§2.2).
- **SDM / ASDM upmix** of a first-order or compact-array SRIR (Tervo SDM; Zotter & Frank §5.7):

  ```
  h̃_N(t) = h(t) · y_N(θ_DOA(t))       (θ_DOA from W·[X Y Z] intensity, band-limited ~200 Hz–4 kHz for FOA)
  ```

  This creates high-order content by **modulating** a mono RIR with a time-varying direction. In the tail, θ_DOA fluctuates quickly, which amplitude-modulates the high orders, leaks low-frequency energy upward and **brightens** the tail (T60 at high frequency increases with order, Z&F Fig. 5.17). The fix is **spectral decay recovery** per band b and order n (eq. 5.21, N3D):

  ```
  h_nm(t,b) = h̃_nm(t,b) · sqrt( (2n+1) E{|h̃_00(t,b)|^2} / Σ_m E{|h̃_nm(t,b)|^2} )
  ```

  E{·} is a short-term envelope estimate, and W is the reference because it is unmodulated.
- **HO-SIRR** (McCormack, Politis, Pulkki et al., JAES 2020) is the higher-order, dedicated-diffuse-stream evolution of SIRR. It renders ARIRs to loudspeaker sets, available in SAF and as the HO-SIRR MATLAB toolbox. A parametric alternative to SDM with explicit diffuse handling.

**Ambisonic input (SH → SH).** The physically correct directional reverb is linear in the input field:

```
y(t) = ∫ H(θ, t) * x(θ, t) dθ,   H(θ,t) = ARIR (Q-vector) for a source in direction θ
⇒ y = H_SH * χ,   H_SH(t) = ∫ H(θ,t) y_N(θ)^T dθ ≈ (4π/K) Σ_k H(θ_k,t) y_N(θ_k)^T    (Q x Q MIMO)
```

The quadrature form *is* "decode to K virtual sources, convolve each with its own mono→SH ARIR, sum". Practical options:
1. **Measured multi-source ARIRs** (K source positions). Rarely available densely; acceptable with K ≈ 6–26 for the early part.
2. **Rotated single ARIR**: `H(θ_k) ≈ R(θ_k ← θ_0) H(θ_0)`. Rotating the whole room is physically wrong, but it gives a reverb that follows the source direction. Cost: K·Q convolutions.
3. **Split early and late** (recommended): early part (≤ ~80 ms) direction-dependent with K inputs; late part from W only into Q outputs (one input FFT, Q convolutions).
4. Full Q x Q convolution: Q^2 = 4096 at order 7. Not practical, and not needed perceptually.

**CPU estimate** (per output channel; uniform partitioning UPOLS with block B, IR length L_h):
- Frequency-domain delay-line cost ≈ `L_h/B` complex MACs per sample per output (plus FFTs).
- For L_h = 3 s at 48 kHz (144 k taps), B = 256 gives ≈ 563 CMAC/sample/output. Multiplied by 16 outputs (N = 3) that is about 9 k CMAC/sample ≈ 3.5 GFLOP/s; at 64 outputs (N = 7) about 14 GFLOP/s. That is heavy but possible on one modern core with NEON/AVX FMA. Treat these as order-of-magnitude estimates.
- **Non-uniform partitioning** (small head blocks for latency, e.g. 8192-sample tail blocks) reduces tail cost to roughly `L_tail/B_tail` ≈ 18 CMAC/sample/output. Order-7, 64-channel, multi-second ARIR convolution then becomes cheap (well under one core). Use non-uniform partitioning plus background-thread tail partitions (Gardner / Wefers). With a mono→SH convolver there is **one input FFT** and Q outputs. With the K-input early part, the cost is K input FFTs and K·Q spectral MACs for the short early IR only.
- All Q channels must use the same partitioning and the same latency (§1.4).
- **SPARTA**: `MultiConv` handles N inputs to N outputs channel-wise; `MatrixConv` is a full MIMO matrix convolver (e.g. 1 x Q, K x Q); `6DoFconv` interpolates between ARIR positions. SAF `saf_tvconv` is a time-varying convolver.

### 5.4 Algorithmic: FDN with ambisonic output (diffuse late tail)

**Structure** (Zotter & Frank §5.6, Fig. 5.14): K delay lines; an orthogonal feedback matrix A (Hadamard via FWHT for K = 2^k, costing K·log2K adds); per-line gains `g^{τ_i}` with `g = 10^{-3/T60}`; and per-line absorption shelves (lo/mid/hi) so every line has the same decay rate.

**Ambisonic output encoding: two correct options.**

1. **Orthonormal output matrix.** Take K ≥ Q lines and let `C` (Q x K) have orthonormal rows, e.g. the first Q rows of a normalised K x K Hadamard, or any random orthogonal matrix. If the line outputs are mutually uncorrelated with equal power σ^2, then `E{yy^T} = C σ^2 I C^T = σ^2 I_Q`, **exactly diffuse in N3D**. Then convert to SN3D: `y_SN3D = S y_N3D` with `S = diag(1/sqrt(2n+1))`.
   - Note the convenient coincidence: Q = 4, 16, 64 for N = 1, 3, 7 are powers of two, so K = Q Hadamard works directly. For N = 2, 4, 5, 6 (Q = 9, 25, 36, 49), use K = 16/32/64 lines and take Q rows.
2. **t-design directional encoding.** Assign each line a direction `θ_k` from a t ≥ 2N design with K ≥ Q points: 24 points (t=7) for N ≤ 3, 60 (t=10) for N ≤ 5, 108 (t=14) for N ≤ 7, all from Hardin–Sloane. Output: `y_N3D = sqrt(4π/K) Y_Θ s`. The t-design identity gives `E{yy^T} = σ^2 (4π/K) Y_Θ Y_Θ^T = σ^2 I`. The advantage is that each line has a **meaning in space**, which enables directional T60 or EQ of the tail (output weights `c_k`, or per-line absorption by direction) and directional injection.

**Level normalisation** (SN3D): to make W match a reference mono reverb of power P, scale so that `E|W|^2 = P`. All SN3D order-n channels then automatically carry `P/(2n+1)`.

**Practical quality points:**
- **Echo density and early sparsity.** Before echo density builds up, the line outputs are *not* uncorrelated in short windows, and the early tail sounds spatially "sputtery". Use input diffusion (2–4 allpasses per line, or velvet-noise injection), short first delays (Z&F suggest closely spaced primes around {2, 3, 5, …} ms for density, longer and sparser for character), and/or a fade-in. IEM FdnReverb implements the fade-in by running a second, short-T60 FDN and subtracting it.
- **Low-frequency coherence.** All lines are ultimately driven by the same input, so at low frequency in short windows the outputs stay somewhat coherent. More lines and longer, mutually prime delays help. Measure per-band coherence (§5.5).
- **Modulation** (delay-length or allpass modulation) reduces metallic ringing. It is legitimate here because the FDN is already a decorrelating, non-rotation-invariant network. Keep modulation *independent per line*: that helps decorrelation.
- **Freeze or infinite T60.** With A orthogonal and gains of 1, float rounding can make the loop marginally gainful or lossy over minutes. Run the loop in double, or renormalise.

**Directional injection** (instead of W only): `in_k = sqrt(4π/K)·y_N(θ_k)^T · w_n-weighted(x)`. This is a max-rE beam of the input toward each line's direction. Combined with option 2's output encoding at the same directions, the *initial* tail energy sits around the source direction and then diffuses as A mixes the lines. Perceptually this gives "the reverb blooms from where the source is". This is my design inference, not a published evaluation.

**Directional FDN (DFDN)** (Alary, Politis, Schlecht, Välimäki, JAES 67(10) 2019; JAES best paper award):
- Each delay line becomes a **group of Q sub-lines** with equal length `m_i`, carrying an ambisonic signal.
- Feedback matrix `𝐀 = A ⊗ I_Q`: channel q of group j feeds only channel q of every group. The Kronecker product of orthogonal matrices is orthogonal.
- A **directional weighting matrix** `T_i` sits in the loop of each group. It is built from Gaunt coefficients of a directional per-sample gain `g_i(θ) = (10^{g_dB(θ)/20})^{m_i}`, with `g_dB(θ) = -60/(f_s) · (1/T60(θ) - 1/T60_max)` (the global part is removed into the common `g_i`). T60(θ) is sampled on a high-degree t-design (t ≥ 20), and its SH expansion is truncated to the order containing 95% of the energy.
- Frequency-dependent variant: filterbank in the loop with per-band T_i (Alary & Politis, ICASSP 2020, "Frequency-dependent directional FDN", with fewer delay lines). 6DoF extension: Alary & Välimäki (arXiv 2110.04082).
- Cost is Q times a conventional FDN (×16 at N = 3).
- **Caution, my reading of the paper:** in their experiments the input is encoded as omnidirectional (`b_i = [1,0,…,0]`). Because `A ⊗ I` never mixes channels, the higher-order channels are populated **only** by the `T_i` (Gaunt) mixing. If T60(θ) is nearly isotropic, `T_i ≈` scalar and the output stays essentially W-only (coherent and collapsed). A DFDN therefore needs either a decorrelated, spatially spread injection (e.g. random orthogonal per-group input vectors), or an additional decorrelating output stage, if a diffuse tail is wanted irrespective of anisotropy. Verify against their sound examples before relying on this.
- **Stability:** `||T_i||_2 ≤ max|g_i| ≤ 1` holds for the *exact* truncated operator (§3.2). The 95%-energy truncation of `g_i` can produce `max|ĝ_i| > 1` (Gibbs overshoot). **Clamp** by computing T_i from the *sampled* g on a t-design, i.e. `(4π/L) Y diag(g) Y^T`, whose norm is ≤ max over samples of |g| exactly. Equivalently, check `σ_max(T_i) < 1` at design time.

**IEM FdnReverb: what it actually does** (source `resources/FeedbackDelayNetwork.h`, kronihias fork of the IEM suite):
- `fdnSize` is up to 64 (`big = 64`). Prime-number delay lengths are generated by `indexGen`. The feedback matrix is a **fast Walsh–Hadamard transform** (`fwht`). Per line: highpass, low/high shelf, and gain `pow(gain, length)`.
- **Input channel i is added to delay line i, and output channel i reads delay line i** (`if (channel < nChannels) delayData[delayPos] += inSample; … channelData[i] = delayData[delayPos]*dryWet + inSample*dryGain`).
- Fade-in is implemented by running a second FDN (`fdnFade`) with `T60 = fadeInTime` and subtracting it.
- Zotter & Frank §5.9.1 say it "is not in particular an Ambisonic tool, but can be used in any multi-channel environment".
- Consequences on an AmbiX bus:
  1. Each SH channel is injected into a different-length line, so the encoded direction is scrambled after the first pass. The input direction survives only as per-channel energy (polarity lost, §5.2 table).
  2. The steady-state tail has **roughly equal energy per channel**. That is correct for a diffuse field **in N3D** but too much high-order energy **in SN3D/AmbiX**, by (2n+1): +7 dB at order 2, +9.5 dB at order 3, +11.8 dB at order 7, per channel. Hadamard mixing makes the line outputs approximately uncorrelated, so the tail is "diffuse-like with an exaggerated high-order share". (Theory-derived, not measured. Confirm with the covariance test in §5.5.)
  3. A fix for an AmbiX workflow: convert SN3D→N3D before the plugin and N3D→SN3D after it, or apply per-order output gains `1/sqrt(2n+1)`.

**IEM RoomEncoder** (shoebox image-source model; `nImgSrc = 237`, i.e. direct sound plus 236 reflections):
- The input is an SH **directivity** signal for the source (e.g. from DirectivityShaper), not a recorded scene.
- For each image source, the plugin samples the directivity in the mirrored source-side direction (`SHEval(directivityOrder, smx, smy, smz, …)`, "decoding"). It applies wall-specific attenuation per reflection count, `reflCoeff^order` and 1/r. It then applies a fractional delay via SIMD Lagrange interpolation, and encodes at the image direction (`SHEval(ambisonicOrder, mx, my, mz, …)`) with per-block coefficient ramps (`SHcoeffsOld`).
- The late tail is left to an FDN, typically IEM's.
- Lesson for a scene processor: image-source early reflections are physically correct only for *point sources at known positions*. For a recorded scene, use the mirror bank (§5.6).

### 5.5 Verifying diffuse correctness (test recipe)

1. Feed white noise bursts encoded at several directions (and W-only noise). Collect the tail after the mixing time.
2. Convert to N3D. Per octave band, compute `C = E{yy^T}` and normalise: `Ĉ = C / (tr C / Q)`. Report `‖Ĉ - I‖_F / sqrt(Q)`, the maximum |off-diagonal coherence|, and the per-order energy ratios `Σ_m C_nm,nm / (2n+1)` relative to order 0. The target is 1 for all n.
3. Compute the DirAC diffuseness `ψ = 1 - ‖⟨Re{W*·[X,Y,Z]}⟩‖ / (⟨|W|^2⟩ + ⟨‖XYZ‖^2⟩/…)` using the first-order SN3D/N3D-consistent formula (Z&F eq. 5.22). The target is ψ → 1 in the tail.
4. Decorrelation sanity check: decode to a dense t-design and verify that the per-direction energy is flat (isotropy) and the inter-point coherence follows the theoretical order-N diffuse kernel.
5. For a binaural check, the interaural coherence should match the HRTF diffuse-field IC curve. MagLS with a covariance constraint is designed to restore it.

### 5.6 Mirror early-reflection bank (scene-preserving ERs, cheap and correct)

Mirroring through a plane that contains the origin is a **diagonal ±1** matrix in SH (Z&F §5.2.1):

| Plane | Sign rule |
|---|---|
| up/down (z) | `c_nm = (-1)^{n+m}` |
| left/right (y) | `c_nm = -1` for m < 0 |
| front/back (x) | `c_nm = -1` iff (m > 0 and m odd) or (m < 0 and m even) |

Two mirrors compose into a 180° rotation about the third axis, which is also diagonal ±1. A first-order wall reflection of an entire recorded scene is approximately "the mirrored scene, delayed and filtered":

```
ER(x) = Σ_{w ∈ walls} a_w · LP_w(z) · z^{-d_w} · M_w · x       (M_w diagonal ±1)
     + Σ_{second order} a_w a_w' · LP · z^{-d_ww'} · M_w M_w' · x
```

- **Cost:** for each reflection, one shared fractional delay and one shared filter per channel (class A), plus a sign pattern. All of these are rotation-consistent with respect to the scene.
- **Approximation:** the mirror direction is exact only for sources in the far field relative to the listener-to-wall distance. The image's true direction is `mirror(source position) - listener`, not `mirror(source direction)`. One delay per wall is used for all sources. It is a "scene-level" approximation that preserves left-right, front-back and up-down consistency of every source's reflection. Add a little per-order blur on ERs (max-rE-like weights) for a natural, less "specular" sound.
- Combine with diffuse late tail (§5.4). Optionally feed the ER bank's output into the FDN as well.

### 5.7 Other algorithmic approaches (briefly)

- **Scattering Delay Networks** (De Sena, Hacıhabiboğlu, Cvetković, Smith, IEEE/ACM TASLP 2015). Nodes sit at first-order reflection points and are connected by delay lines. Each node-to-listener line can be encoded in SH from the node's direction, giving correct first-order ER directions and an approximate tail. This is "ambisonic SDN". Needs source positions, so it suits object sources better than recorded scenes.
- **Velvet-noise and decorrelation-filter reverbs:** Q uncorrelated sparse noises with exponential decay, each convolved and mixed through an orthonormal matrix. Same covariance logic as §5.4, option 1.
- **SAF/SPARTA `decorrelator`** and **SAF `spreader`**: STFT-domain decorrelation and spatial spreading, usable as a diffuse-stage after a W-fed tail. I have not checked their internals for SH-domain correctness. They target loudspeaker or binaural signals, so verify before use on SH.
- **SAF `ambi_roomsim`:** shoebox image-source room simulation with SH receivers (multi-source, multi-receiver), which generates ARIRs.

### 5.8 Commercial landscape (low confidence; the ecosystem agent should verify)

Blue Ripple Sound (O3A third-order suite with reverb and shoebox tools), Noise Makers Ambi Verb HD, Audio Ease 360pan suite (ambisonic convolution reverb via Altiverb tech), FLUX Spat Revolution (Jot-style FDN with ambisonic output), and dearVR PRO (ambisonic output of an ER and reverb model) all exist as ambisonic reverbs. Waves Nx is a head-tracked binaural monitor, not a reverb. I did not verify their internal algorithms.

---

## 6. Directional transforms worth offering

All of these are frequency-independent matrices `T`. Compute them in double in N3D, convert with `S T S^{-1}`, and apply as float matvecs.

| Transform | Matrix | Order-preserving? | Energy-preserving? | Notes |
|---|---|---|---|---|
| **Rotation** (yaw/pitch/roll, quaternion) | `blkdiag D^n` | yes, exactly | yes (orthogonal in N3D) | Per-sample z-rotation trick (§3.4). Interpolation caveat (§3.3). |
| **Mirror** (x, y, z planes) | diagonal ±1 | yes | yes | Free. Also builds the ER bank. |
| **Directional loudness / spatial window** | `(4π/L)Y diag(g)Y^T` | expands to N+N_g; truncated | no (`‖T‖ ≤ max g`) | Smooth windows; min width ≈ max-rE spread. |
| **Warping** (Gerzon "dominance", bilinear `ζ̃ = (α+ζ)/(1+αζ)` toward a pole, applied in a rotated frame for "zoom to direction") | `(4π/L̂) Y_Ñ diag(g(τ^{-1}Θ)) Y_{N,τ^{-1}Θ}^T` | **no**: needs Ñ > N for lossless; truncation smears | no | Loudness de-emphasis `g = (1-αθ_z)/sqrt(1-α^2)` (Z&F eq. 5.15, Kronlachner). In the IEM `AmbisonicWarp` source I read, the de-emphasis gain is computed (`el_g_tmp`) but not applied. Check upstream before assuming it is preserved. |
| **Zoom** (Lorentz/dominance toward the look direction) | warp toward the front: rotate front→z, warp, rotate back | no | no | Same as warp. At high α the content opposite the zoom direction is compressed into a small region and truncation blurs it. Clamp α (e.g. ≤ 0.7) or raise the internal order. |
| **Two-sided warp** (squeeze toward or away from the horizon, symmetric) | Kronlachner variant (`warpToEquator`) | no | no | |
| **Width** (horizontal stretch about the front axis) | azimuth warp via t-design (bijective τ), or frequency-dependent rotation (§4.3) | warp: no; FD-rotation: yes | warp: no; FD-rotation: yes | FD-rotation is the higher-quality, energy-preserving "width/diffuse" control. |
| **Spatial focus / blur** | per-order weights `blkdiag(κ_n I)` | yes | no | Rotation-invariant (class B). |
| **Beam-based spatial filter** (keep, reject or solo a region) | `P`, `I - P` from smooth window | truncated | `P + (I-P) = I`, perfect reconstruction | Reject-region mode is a "spatial notch". Compressor and EQ per region via `x + (H-1)Px`. |
| **Order truncation / upmix** | select first Q' rows | — | no | Upmixing to a higher order without parametric methods only zero-pads. |

**General recipe** (double precision, one-time or off-audio-thread):

```cpp
// Build T (N3D) for directional gain g and optional bijective remap tauInv on a t-design.
// Need t >= Nin + Nout + Ng for exactness when g is band-limited; otherwise pick t >> 2N (e.g. 21 for N=7).
Matrix<double> buildT(int Nin, int Nout, const TDesign& td,
                      std::function<double(Vec3)> g, std::function<Vec3(Vec3)> tauInv)
{
    const int Qin = (Nin+1)*(Nin+1), Qout = (Nout+1)*(Nout+1), L = td.size();
    Matrix<double> T(Qout, Qin, 0.0);
    std::vector<double> yo(Qout), yi(Qin);
    for (int l = 0; l < L; ++l) {
        const Vec3 thOut = td[l];                // integration variable = output direction
        const Vec3 thIn  = tauInv(thOut);        // where that output content came from
        shN3D(Nout, thOut, yo.data());
        shN3D(Nin,  thIn,  yi.data());
        const double w = (4.0 * M_PI / L) * g(thIn);
        for (int r = 0; r < Qout; ++r)
            for (int c = 0; c < Qin; ++c)
                T(r, c) += w * yo[r] * yi[c];
    }
    return T;                                    // then T_SN3D = S_out * T * S_in^{-1}; cast to float
}
```

**Sanity tests:**
- `g ≡ 1`, `τ = id`, `Nin = Nout = N`, t ≥ 2N: `‖T - I‖_max < 1e-12`.
- Rotation: `T T^T = I` and `det(D^n) = 1`.
- Mirror: `T^2 = I`.
- Window: eigenvalues in [min g, max g].

---

## 7. Fidelity specifics

### 7.1 Precision

- **Matrix design** (SH evaluation, Wigner-D recursion, Gaunt or t-design quadrature, warps): always **double**. Recursions in float lose orthogonality as order grows. Check `‖R R^T - I‖`. In double at N = 7 it should be around 1e-14.
- **Matrix application:** float is fine for one-shot (feed-forward) operators. Coefficient rounding is about 6e-8 relative; with 64-term dot products the error stays below -125 dB relative even in the worst case. Inside **feedback loops** (DFDN `T_i`, FDN `A`, frozen tails), errors compound. Use double state, or guarantee a loop-gain margin `σ_max(A·T·g) ≤ 1 - ε`.
- **IIR filters:** double for low-frequency, high-Q, or heavily automated cases. TPT SVF for modulation. Keep coefficient computation shared across channels (rule 1).
- **Long convolutions:** float FFT convolution error grows roughly with sqrt(log2 FFT size). Typically -120 to -130 dB, which is fine. Double is available if a null-test tolerance requires it.
- **Accumulators** for multichannel mixes (64-input sums) can be float. Use pairwise or SIMD lane sums rather than one long serial sum if bit-stability matters.

### 7.2 Denormals

- FDN and IIR tails decay toward denormals, and x86 denormal slowdowns are severe, roughly 10–100×. Use `juce::ScopedNoDenormals` in `processBlock`. It sets FTZ/DAZ on x86. On arm64 JUCE sets FPCR.FZ; Apple Silicon handles denormals in hardware without large penalties, but FZ is still recommended. (Medium confidence on the exact JUCE arm64 behaviour; check `juce::FloatVectorOperations::disableDenormalisedNumberSupport`.)
- **Do not** inject DC or noise "anti-denormal" offsets into SH channels. A DC offset in W is an omnidirectional DC field, and in X/Y/Z it is a directional bias. If you must inject, inject identical, alternating-sign tiny values *inside the reverb loop only*, never into the dry path.

### 7.3 t-designs: degree requirements and sources

The **exactness condition**: a quadrature over a t-design is exact for spherical polynomials of degree ≤ t.

| Operation | Integrand degree | Need |
|---|---|---|
| Decode/re-encode identity at order N (sampling decoder → encoder) | 2N | t ≥ 2N |
| Directional gain g of order N_g, output order N | 2N + N_g | t ≥ 2N + N_g |
| Output order Ñ ≠ N | N + Ñ + N_g | t ≥ N + Ñ + N_g |
| Diffuse encoding of K uncorrelated sources (`(4π/K)Y Y^T = I`) | 2N | t ≥ 2N and K ≥ Q |
| Non-band-limited g (step caps) or remaps τ (warp, zoom) | ∞ | No exact t. Aliasing decreases with t. Smooth g. |
| Nonlinear per-point processing after decoding (other agent) | unbounded; products raise order | t ≫ 2N. Results are inherently approximate and order-expanding. |

**Hardin–Sloane designs** (point count : degree), useful entries:

| Points | Degree t | Suitable for |
|---|---|---|
| 4 | 2 | tetrahedron, N = 1 |
| 6 | 3 | |
| 12 | 5 | icosahedron |
| 14 | 4 | |
| 24 | 7 | N ≤ 3 |
| 36 | 8 | N = 4 |
| 48 | 9 | |
| 60 | 10 | N ≤ 5 |
| 70 | 11 | |
| 84 | 12 | N = 6 |
| 94 | 13 | |
| 108 | 14 | N = 7 exact identity |
| 120 | 15 | |
| 144 | 16 | |
| 156 | 17 | |
| 180 | 18 | |
| 204 | 19 | |
| 216 | 20 | |
| 240 | 21 | N = 7 with 7 orders of g headroom |

Files are `des.3.<points>.<t>.txt` at neilsloane.com/sphdesigns/dim3/; the largest there is 240 points, t = 21.

- IEM ships `tDesignN7.h` (108 points, t = 14) and `tDesignN10.h` (240 points, t = 21). The names reflect "exact for order N products": 2·7 = 14 and 2·10 ≤ 21. AllRADecoder ships `tDesign5200.h` (5200 points). Its degree is likely about 100, consistent with Gräf/Womersley "efficient" designs where `L ≈ t^2/2`; I did not verify the exact degree.
- For larger t: **Womersley "efficient spherical designs"** (symmetric, `L ≈ t^2/2 + o(t^2)`, up to t of a few hundred) and **Gräf & Potts** numerically computed designs (up to t ≈ 1000).
- Prefer symmetric (antipodal) designs. They make odd-degree integrals vanish exactly and improve mirror and rotation consistency.

**Order-N alternatives when no design fits:** least-squares quadrature weights on any dense grid (`w = pinv(Y_grid^T)` style), or Lebedev grids, which carry weights and are exact to their stated degree. Both are fine for offline matrix construction.

### 7.4 Order truncation effects to remember

- Every product (directional gain, warp, nonlinear processing) raises the order. Truncation **spatially low-passes** the effect and **loses energy** (§3.2). For time-varying windows this energy loss itself modulates: a moving narrow window at low N "breathes". Compensate with a W-energy follower, or widen the window.
- Order-truncated binaural playback is coloured (high-frequency loss). This is the decoder's concern (MagLS, covariance constraint), so do not pre-EQ the stream for it.
- **Internal oversampling in order:** for warps and zooms, an internal Ñ > N (e.g. compute at N + 3, then truncate with max-rE-like taper weights) gives softer artefacts than a hard truncation. This is an optional quality mode.

---

## 8. Condensed implementation checklist

1. Keep the SH stream in SN3D/ACN at I/O. Design matrices in N3D (double), convert with `S T S^{-1}`, and apply in float. Use double inside feedback loops.
2. Class A (global) processing: one coefficient or LFO or interpolation trajectory, broadcast to all Q channels. The same latency and structure everywhere. Phase response is free.
3. Class B (per-order): rotation-safe, but it acts as a spatial kernel. Use equal-latency, phase-matched designs. Never re-flatten mic radial filters.
4. Directional EQ: use the Regalia–Mitra form `I + ½(1-A(z)) M`, with M from a t-design and a smooth `K(θ)`. Region projectors are the alternative. Avoid rank-1 beam re-encoding.
5. Time-varying matrices: for gain-type operators, use linear combinations of precomputed projectors per sample (exact). For rotations, use per-sample z-rotation with fixed frames, or sub-block SLERP of at most ~32 samples. Publish matrices lock-free.
6. Reverb: ER via the mirror bank or K-direction voices, and the late tail via W→FDN with **orthonormal or t-design output encoding in N3D**, then converted to SN3D. Verify that the N3D covariance ≈ σ²I per band. Never feed AmbiX straight into a generic multichannel FDN without SN3D→N3D handling.
7. Convolution: mono→Q ARIR with non-uniform partitioning; K-input early part plus W-input late part for SH→SH. SDM-upmixed ARIRs need per-order spectral decay recovery.
8. t-designs: t ≥ 2N for identity, t ≥ 2N + N_g for gains. IEM's 240-point t = 21 design is a good default up to N = 7.

---

## Citations

1. F. Zotter, M. Frank, *Ambisonics: A Practical 3D Audio Theory for Recording, Studio Production, Sound Reinforcement, and Virtual Reality*, Springer Topics in Signal Processing 19, 2019 (open access). Ch. 5 "Signal Flow and Effects in Ambisonic Productions" (§5.2 re-mapping and re-weighting, mirror, rotation, directional level, warping; §5.3 EQ; §5.5 widening; §5.6 FDN; §5.7 SDM and spectral decay recovery; §5.9 IEM/ambix/mcfx/SPARTA). App. A.3.7 (pseudo-allpass and diffuse-field norms). https://link.springer.com/book/10.1007/978-3-030-17207-7 ; PDF: https://rd.springer.com/content/pdf/10.1007/978-3-030-17207-7.pdf
2. M. Kronlachner, "Spatial transformations for the alteration of ambisonic recordings", Master's thesis, KUG / IEM Graz, 2014 (supervisor F. Zotter). https://phaidra.kug.ac.at/o:8569 ; ambix plug-ins: https://github.com/kronihias/ambix
3. M. Kronlachner, F. Zotter, "Spatial transformations for the enhancement of Ambisonic recordings", Proc. ICSA 2014. (Title as recalled; not verified.)
4. B. Alary, A. Politis, S. J. Schlecht, V. Välimäki, "Directional Feedback Delay Network", J. Audio Eng. Soc. 67(10):752–762, 2019. https://acris.aalto.fi/ws/portalfiles/portal/38667960/Alary2019_DFDN_JAES.pdf
5. B. Alary, A. Politis, "Frequency-Dependent Directional Feedback Delay Network", Proc. IEEE ICASSP 2020, pp. 176–180. https://trepo.tuni.fi/handle/10024/129897
6. B. Alary, V. Välimäki, "A Method for Capturing and Reproducing Directional Reverberation in Six Degrees of Freedom", arXiv:2110.04082. https://arxiv.org/pdf/2110.04082
7. IEM Plug-in Suite (D. Rudrich et al.), source code. Upstream: https://git.iem.at/audioplugins/IEMPluginSuite ; mirror read for this report: https://github.com/kronihias/IEMPluginSuite. Files: `resources/FeedbackDelayNetwork.h`, `resources/AmbisonicWarp.h`, `resources/tDesignN7.h` (108 pts), `resources/tDesignN10.h` (240 pts), `AllRADecoder/Source/tDesign5200.h`, `DirectionalCompressor/Source/PluginProcessor.cpp`, `RoomEncoder/Source/PluginProcessor.cpp` and `reflections.h` (`nImgSrc 237`).
8. L. McCormack, Spatial_Audio_Framework (SAF) and SPARTA. https://github.com/leomccormack/Spatial_Audio_Framework (examples: rotator with linear-interpolated matrix crossfade, decorrelator, spreader, ambi_roomsim, matrixconv, multiconv, tvconv) ; https://github.com/leomccormack/SPARTA
9. L. McCormack, V. Pulkki, A. Politis, O. Scheuregger, M. Marschall, "Higher-order spatial impulse response rendering: investigating the perceived effects of spherical order, dedicated diffuse rendering, and frequency resolution", J. Audio Eng. Soc. 68(5), 2020. (Details as recalled.)
10. S. Tervo, J. Pätynen, A. Kuusinen, T. Lokki, "Spatial decomposition method for room impulse responses", J. Audio Eng. Soc. 61(1/2):17–28, 2013.
11. M. Zaunschirm, M. Frank, F. Zotter, "BRIR synthesis using first-order microphone arrays", AES 144th Conv., 2018 (ASDM). (Title as recalled; flagged.)
12. A. Politis, "Microphone array processing for parametric spatial audio techniques", Doctoral thesis, Aalto University, 2016. https://aaltodoc.aalto.fi/handle/123456789/22663 (spherical-harmonic-domain beamforming, diffuse-field coherence, SH-domain processing background).
13. R. H. Hardin, N. J. A. Sloane, spherical t-designs in 3D. http://neilsloane.com/sphdesigns/dim3/
14. R. S. Womersley, Efficient spherical designs. https://web.maths.unsw.edu.au/~rsw/Sphere/EffSphDes/ ; M. Gräf, D. Potts, "On the computation of spherical designs by a new optimization approach based on fast spherical Fourier transforms", Numer. Math. 119, 2011.
15. J. Ivanic, K. Ruedenberg, "Rotation matrices for real spherical harmonics. Direct determination by recursion", J. Phys. Chem. 100(15), 1996 (and 1998 erratum).
16. D. Rocchesso, "Maximally diffusive yet efficient feedback delay networks for artificial reverberation", IEEE Signal Processing Letters 4(9), 1997 (Hadamard FDN). J.-M. Jot, A. Chaigne, "Digital delay networks for designing artificial reverberators", AES 90th Conv., 1991.
17. E. De Sena, H. Hacıhabiboğlu, Z. Cvetković, J. O. Smith, "Efficient synthesis of room acoustics via scattering delay networks", IEEE/ACM TASLP 23(9), 2015.
18. J. Anderson, S. Costello, "Adapting artificial reverberation architectures for B-format signal processing", Ambisonics Symposium, Graz, 2009.
19. P. A. Regalia, S. K. Mitra, "Tunable digital frequency response equalization filters", IEEE Trans. ASSP 35(1), 1987. U. Zölzer (ed.), *DAFX: Digital Audio Effects*, 2nd ed., Wiley 2011.
20. V. Zavalishin, *The Art of VA Filter Design* (TPT/ZDF SVF), Native Instruments, rev. 2.1. https://www.native-instruments.com/fileadmin/ni_media/downloads/pdf/VAFilterDesign_2.1.0.pdf ; A. Simper, "Linear trapezoidal state variable filter", Cytomic tech notes. https://cytomic.com/technical-papers/
21. F. Wefers, *Partitioned convolution algorithms for real-time auralization*, PhD thesis, RWTH Aachen, 2015. W. G. Gardner, "Efficient convolution without input-output delay", J. Audio Eng. Soc. 43(3), 1995.
22. A. Lindau, L. Kosanke, S. Weinzierl, "Perceptual evaluation of model- and signal-based predictors of the mixing time in binaural room impulse responses", J. Audio Eng. Soc. 60(11), 2012.
23. M. A. Gerzon, "Ambisonics in multichannel broadcasting and video", J. Audio Eng. Soc. 33(11), 1985 (dominance, eq. 4a as cited by Zotter & Frank).
24. F. Zotter, M. Frank, M. Kronlachner, J.-W. Choi, "Efficient phantom source widening and diffuseness in Ambisonics", Proc. EAA Joint Symposium on Auralization and Ambisonics, Berlin, 2014 (frequency-dependent rotation; details as recalled).

**Confidence flags** (collected from the text):
- Commercial product internals (§5.8): unverified.
- DFDN collapse with omnidirectional injection and isotropic T60: my inference from the published structure.
- IEM FdnReverb high-order energy surplus on SN3D: derived from code plus theory, not measured.
- The 5200-point design's degree: unverified.
- JUCE arm64 FZ behaviour: medium confidence.
- RM cut-bandwidth asymmetry audibility: medium confidence.
- Citations 3, 9, 11, 24: bibliographic details as recalled.

---

# Part B. Nonlinear and signal-dependent processing of Ambisonic (AmbiX ACN/SN3D, N = 1…7) signals

Scope: saturation/distortion/tape, compression, limiting, expansion/gating, de-essing, multiband and dynamic EQ, transient shaping, and the parametric (sound-field-analysis) methods that make directional versions of these possible. Linear processing (EQ, reverb, rotation) and the ecosystem (DAWs, test tooling) are covered in other sections.

How much to trust each claim:

- **[src]** means a primary source supports it. These are listed in §9.
- **[code]** means I read it in the IEM Plug-in Suite source (GPLv3, `github.com/tu-studio/IEMPluginSuite`, master branch, fetched 2026-12-08).
- **[derived]** means I derived it here. I believe it is correct, but no source I found states it.
- **[num]** means I computed it numerically for this report. The scripts are in `research/ambisonics-processing-numerics/`. They use the 240-point spherical design from IEM `resources/tDesignN10.h`, which I verified integrates SH products exactly to N = 10, so it is a 21-design (Hardin–Sloane).
- **[uncertain]** marks a claim I could not verify.

---

## 0. Conventions and the one property that matters

- Order N, channel count Q = (N+1)². ACN index q = n² + n + m.
- SN3D → N3D conversion: x_nm^N3D = √(2n+1) · x_nm^SN3D.
- A plane wave s(t) from direction θ produces x = y(θ) s(t). In N3D, Σ_m Y_nm(θ)² = 2n+1 (addition theorem), so ‖y(θ)‖²_N3D = Q. In SN3D, |Y_nm^SN3D| ≤ 1 and W = Y_00 = 1.
- FOA ACN/SN3D for a plane wave at azimuth φ and elevation ϑ: W = s, Y = s·sinφ cosϑ, Z = s·sinϑ, X = s·cosφ cosϑ.
- **Rotations.** A rotation R ∈ SO(3) acts on SH signals as a block-diagonal matrix 𝐑 = blkdiag(D⁰, D¹(R), …, D^N(R)). Each block D^n is (2n+1)×(2n+1) and **orthogonal in N3D**. Rotation never mixes orders.
- **Equivariance.** We want a processor 𝒯 to satisfy 𝒯(𝐑x) = 𝐑 𝒯(x) for every R. Physically, rotating the scene and then processing gives the same result as processing and then rotating. A head-tracked binaural renderer rotates the scene after your plug-in, so every non-equivariant processor makes the effect depend on where the listener looks. **This is the design criterion for everything below.**
- **What equivariance allows** [derived, standard representation theory]:
  - Linear maps: by Schur's lemma, the linear equivariant maps are exactly **per-order scalars**, diag(h₀ I₁, h₁ I₃, …, h_N I_{2N+1}), where each h_n may be an LTI filter. Consequences:
    - (i) An identical filter on all channels is allowed. This covers crossovers, sidechain filters, dynamic EQ and delays.
    - (ii) Per-order filters are allowed. These are radial/order weightings such as max-rE.
    - (iii) Anything that treats two channels of the *same* order differently is not allowed.
  - Memoryless nonlinear maps: any map of the form x ↦ G(invariants(x))·x is equivariant. The invariants include W, the per-order powers P_n = Σ_m (x_nm^N3D)², and the total energy. So is "decode to the continuous sphere → apply a pointwise function of direction → re-encode", which §3.1 discusses.

---

## 1. Why a per-channel nonlinearity on SH channels is wrong

### 1.1 The formal argument [derived]

Let F(x)_q = f(x_q) be one memoryless function applied to each channel. If F(𝐑x) = 𝐑F(x) holds for every rotation, f must be linear. A sketch:

1. Take FOA and rotate about z by α. That rotation mixes (X, Y) by a 2×2 rotation.
2. Equivariance then requires f(cosα·a − sinα·b) = cosα·f(a) − sinα·f(b) for all a, b and α. This is Cauchy's equation plus homogeneity, so f is linear.
3. Higher orders contain the same 2×2 sub-blocks, so the argument carries over.

SH channels are coefficients of a function on the sphere, not loudspeaker feeds or microphone capsules. A nonlinearity on a coefficient has no physical meaning. The same coefficient can be large or small depending only on how the scene is oriented relative to the coordinate axes.

### 1.2 Where the distortion products go: the Hadamard-power rule [derived]

Expand f(x) = Σ_k c_k x^k and apply it per channel to a single plane wave x = y s:

```
F(y s)_q = Σ_k c_k (y_q)^k s^k    ⇒    the term s^k is encoded with the pattern  y^{∘k} = (y_q^k)_q
```

The k-th power of the source signal, which carries the k-th harmonic and the products below it, is encoded with the **element-wise k-th power of the steering vector**. In general y^{∘k} is not y(θ') for any direction θ'. When it is decoded, the products therefore appear at a direction set by the coordinate frame, with an incorrect width (rE). Three consequences:

- **Even k (2nd-harmonic, DC and IM-difference products).** In FOA SN3D, y^{∘2} = [1, sin²φcos²ϑ, sin²ϑ, cos²φcos²ϑ] has every component ≥ 0. **Every even-order product of every source is encoded into the +X+Y+Z octant (azimuth 0…90°, elevation ≥ 0), whatever the source direction.**
  - A source directly behind (φ = 180°) has y = [1, 0, 0, −1] and y^{∘2} = [1, 0, 0, 1]. Its 2nd harmonic is encoded straight in front.
  - A source at (−120°, −30°) has its 2nd harmonic encoded at about (71.6°, +22.9°) [num]. That is the opposite hemisphere in both azimuth and elevation.
- **Odd k.** Signs are preserved, but the pattern is "sharpened" towards the coordinate axis of the largest |y_q|.
- **Hard-clip limit.** Every channel tends to ±const. The FOA image of any generic direction collapses onto one of the 8 cube-vertex directions (±1, ±1, ±1)/√3, with |rV| = √3 (> 1, which is non-physical). If a component is exactly 0, that axis stays 0.

### 1.3 Worked example: plane wave at 90° vs. the rotated equivalent [num]

Set-up: a 1 kHz sine encoded in FOA ACN/SN3D. Per channel, apply `x → tanh(d·x)/d`, with drive d ∈ {0.1 … 8} and unit input amplitude. Extract the fundamental and 3rd harmonic of every channel by DFT. For each, report:

- the direction az = atan2(Y', X');
- the velocity-vector magnitude |rV| = ‖(X', Y', Z')‖ / W'. This is 1 for a clean SN3D plane wave.

**Source at az = 90° (W = s, Y = s, X = Z = 0):**

| drive | az fund | \|rV\| fund | az H3 | \|rV\| H3 | H3/H1 in W |
|---|---|---|---|---|---|
| 0.1 | 90.00 | 1.000 | 90.00 | 1.000 | −61.6 dB |
| 1 | 90.00 | 1.000 | 90.00 | 1.000 | −23.5 dB |
| 8 | 90.00 | 1.000 | 90.00 | 1.000 | −10.0 dB |

This case is "lucky". W and Y are identical, so per-channel tanh equals mono tanh followed by encoding. The image and the harmonics are correct. Many people test exactly this case, at 0/90/180/270°, and conclude that per-channel saturation "works".

**The same scene rotated by −60° about z (source at az = 30°, W = s, Y = 0.5s, X = 0.866s):**

| drive | az fund | \|rV\| fund | az H3 | \|rV\| H3 |
|---|---|---|---|---|
| 0.1 | 30.03 | 1.001 | **10.92** | **0.662** |
| 0.5 | 30.74 | 1.022 | 11.55 | 0.682 |
| 1 | 32.63 | 1.076 | 13.40 | 0.735 |
| 2 | 37.21 | 1.201 | 19.38 | 0.866 |
| 4 | 42.38 | 1.340 | 31.14 | 1.085 |
| 8 | 44.45 | 1.398 | 40.60 | 1.292 |

How to read it:

- **The fundamental's direction depends on level.** It drifts from 30° to 44.5° (toward the cube diagonal) as drive rises. On a dynamic signal, every transient pulls the source sideways. This is an audible "image wobble" that tracks the envelope.
- **The harmonic sits at another direction.** The 3rd harmonic appears at about 11° at low drive. Analytically this is y^{∘3} = [1, .125, 0, .650], giving atan(.125/.65) = 10.9° and |rV| = 0.662. Spectrally, the source splits into a fundamental at one azimuth and its overtones 19° away.
- **|rV| ≠ 1.** Below 1, the decoded harmonic content is partly diffuse/spread. Above 1, it is "super-directional": decoders produce out-of-phase rear lobes that are heard as phasiness.
- **Rotation non-invariance.** The 90° and 30° inputs are the same physical scene rotated by 60°, yet the outputs are not rotations of each other.

Source at 45° (X = Y): the direction is preserved by symmetry, but |rV| goes from 1.00 to 1.405 for the fundamental and from 0.50 to 1.33 for H3. The width is wrong even where the direction is right.

Small-signal closed form for the fundamental [derived]: tanh(u) ≈ u − u³/3. For a sine of amplitude A, the fundamental's pattern is y − (A²/4)·y^{∘3}. The drift therefore starts quadratically in level and points toward the direction of y^{∘3}.

### 1.4 The result even depends on the normalisation convention [num]

Repeat the 90° case in FuMa (W scaled by 1/√2 before the nonlinearity, then rescaled). The direction stays 90° by symmetry, but |rV| is no longer 1:

| drive | \|rV\| fundamental | \|rV\| H3 |
|---|---|---|
| 0.5 | 0.971 | 1.886 |
| 8 | 0.712 | 0.750 |

A physically meaningful operation cannot depend on an arbitrary channel-scaling convention. Per-channel processing does.

### 1.5 Two sources: the cross terms are worse [derived]

Take two sources at +90° (s₁) and −90° (s₂), FOA SN3D: W = s₁ + s₂, Y = s₁ − s₂. Apply per-channel f(x) = x + a x²:

```
W' ⊃ a(s₁² + s₂² + 2 s₁ s₂)
Y' ⊃ a(s₁² + s₂² − 2 s₁ s₂)
```

- The s₂² term (the 2nd harmonic of the source at −90°) appears with equal signs in W' and Y'. It is encoded at **+90°**, on the wrong side.
- The intermodulation term s₁s₂ has opposite signs in W' and Y', so it is encoded at −90°.

### 1.6 HOA does not save you [num]

Per-channel tanh on SN3D, orders 1…7. The tables give the rE direction error (°) and |rE| measured with a max-rE decode to the 240-point design. Clean |rE| is 0.577, 0.861, 0.932 and 0.960 for N = 1, 3, 5, 7.

Single source:

| N | source (az,el) | d = 0.5: fund / H3 err | d = 8: fund err/\|rE\|, H3 err/\|rE\| |
|---|---|---|---|
| 1 | (30, 20) | 0.8° / 23.8° (\|rE\| 0.50) | 19.0°/0.51, 11.8°/0.54 |
| 3 | (30, 20) | 0.1° / 11.5° (\|rE\| 0.68) | 3.1°/0.76, 1.6°/0.82 |
| 7 | (30, 20) | 0.0° / 6.4° (\|rE\| 0.76) | 1.3°/0.87, 0.5°/0.94 |

For a single source, the errors shrink with order: the y^{∘k} pattern of a high-order steering vector stays peaked near the source. What remains is a large loss of rE (blur) of the products, which is worst at low drive. With **two sources**, HOA per-channel saturation still throws products into the wrong places.

Two sources, A = 1 kHz at (30°, 0°) and B = 1.3 kHz at (−100°, 10°), N = 3, drive 2. The "separate" row is the ideal (each source saturated alone):

| method | H3 of A: dir \| rE | IMD 2B−A (1.6 kHz): dir \| rE | level |
|---|---|---|---|
| per-channel SN3D | (79.7°, 0°) \| 0.40 | (68.3°, 0°) \| 0.28 | −18 dB |
| separate (ideal) | (30°, 0°) \| 0.86 | — | — |

The per-channel 3rd harmonic of A lands 50° away, smeared.

**Conclusion.** Per-channel nonlinearity is non-equivariant, depends on the normalisation, misplaces products (even-order products into a fixed octant in FOA), makes the image move with level, and corrupts rE/rV. It is acceptable only as a deliberate "broken" effect.

### 1.7 What is not a problem

- **Linear filters.** Any linear filter applied identically to all Q channels (crossovers, sidechain HPF, dynamic-EQ filters with shared coefficients, oversampling filters, delays) commutes with rotation exactly (§0).
- **Shared time-varying coefficients.** A time-varying filter is still equivariant if all channels share the same coefficient trajectory, with separate states per channel. Consequence for JUCE: one coefficient object or SmoothedValue drives Q state vectors. Never let the per-channel smoothers diverge. Example: one channel's SmoothedValue was `reset()` on a different block than the others.

---

## 2. Dynamics (gain computers)

The core rule [derived]: **a gain-based processor is equivariant if, and only if, its detector is a rotation-invariant functional and the gain is applied as a scalar (or per-order) multiplier.** Every correct approach below is either this rule, or this rule applied after an equivariant linear split (directional mask, band split, parametric stream split).

### 2.1 Rotation-invariant detectors

Let x be the N3D vector (convert SN3D on the fly with √(2n+1)).

| detector | definition | invariant? | plane wave s | notes |
|---|---|---|---|---|
| W (omni) | x₀₀ | yes (order 0 is its own block) | s | pressure at centre. Coherent sum of all sources. Blind to antiphase pairs. **IEM Omni-/MultiBandCompressor use this** [code] |
| normalised energy | e = (1/Q) Σ_n Σ_m (x_nm^N3D)² = (1/Q) Σ_n (2n+1) Σ_m (x_nm^SN3D)² | yes (N3D blocks orthogonal) | s² | **recommended default**. In SN3D you **must** weight order n by (2n+1). An unweighted SN3D sum is *not* invariant |
| per-order powers | P_n = Σ_m (x_nm^N3D)² | yes, each one | (2n+1)s² | gives a "directionality" feature (P_n/P_0) for diffuseness-aware gain |
| DirAC diffuseness | ψ = 1 − ‖⟨W·v⟩‖ / ⟨(W² + ‖v‖²)/2⟩ (FOA, SN3D-appropriate scaling) | yes (norm of a vector; numerator and denominator invariant) | 0 | needs time averaging. Can be computed per band |
| per-channel peak max_q \|x_q\| | — | **no** (varies a few dB with orientation) | s | needed only as a *file-format* clip guard (§5) |

**W versus e: the precise difference** [derived]. For two plane waves s₁ and s₂ separated by angle γ:

```
W²  = s₁² + s₂² + 2 s₁ s₂                         (always fully coherent)
e   = s₁² + s₂² + 2 s₁ s₂ · b_N(γ),   b_N(γ) = (1/Q) Σ_n (2n+1) P_n(cos γ)
```

- b_N is the peak-normalised "basic" (max-directivity) beam pattern. Its −6 dB half-width is 70.6°, 32.6°, 21.4° and 16.0° for N = 1, 3, 5, 7, and its minimum sidelobe is −1/(N+1) [num].
- **e behaves like a sum of per-source energies once sources are separated by more than a beamwidth.** W behaves like the pressure at one omni microphone.
- Two antiphase sources cancel in W (W = 0) but not in e.
- For a diffuse field, ⟨e⟩ = ⟨W²⟩, since every N3D channel has the same power. Long-term the calibration is the same; short-term crest factors differ (§3.2).

**RMS vs peak; sidechain filtering:**

- RMS: average e (it is already a power) with the time constant of your choice. A K-weighted or HPF'd sidechain is fine *if the same filter is applied to all Q channels before forming e*, or to W alone if W is the detector.
- Peak: use √e or max-over-beams (§5) sample by sample.
- IEM's `Compressor.h` is a **peak** detector: `gainToDecibels(abs(x))` per sample, a soft knee, and one-pole attack/release smoothing in the dB domain [code]. Applied to W alone, it compresses on the pressure peak.
- A sidechain filter that differs per channel breaks invariance.

**Stereo-linking analogy.** "Linking" in ambisonics is not optional. An unlinked compressor per SH channel is a per-channel nonlinearity (§1) with memory.

### 2.2 Linked compressor reference implementation

```cpp
// x: Q channels, SN3D in, SN3D out. Equivariant. ~2Q flops/sample.
for (int i = 0; i < numSamples; ++i) {
    float e = 0.f;
    for (int n = 0, q = 0; n <= N; ++n) {
        const float w = float(2 * n + 1);                 // SN3D -> N3D energy weight
        for (int m = -n; m <= n; ++m, ++q) {
            const float v = sc[q][i];                     // sc = identically filtered sidechain copy
            e += w * v * v;
        }
    }
    e *= invQ;                                            // = s^2 for a plane wave
    const float lvl  = useRms ? rms.process(e)            // one-pole on power
                              : std::sqrt(e);             // instantaneous "spatial peak" (upper bound, §5)
    const float gDb  = computer.gainDb(toDb(lvl));        // knee/ratio, attack/release in dB
    gain[i] = dbToGain(gDb + makeup);
}
for (int q = 0; q < Q; ++q) FloatVectorOperations::multiply(x[q], gain, numSamples);   // same gain to all
```

Optional lookahead: delay x and apply the gain to the delayed signal. IEM OmniCompressor uses a fixed 5 ms lookahead and delays the gain curve by a second 5 ms path [code].

### 2.3 Directional compression: the IEM DirectionalCompressor [code] and the general form

IEM's algorithm, read from `DirectionalCompressor/Source/PluginProcessor.cpp`:

1. **Sampling matrix.** Y is the 240 × 64 SH matrix evaluated on the 240-point design (`tDesignN10.h`; I verified it is a 21-design [num]). It is scaled by √(4π/K) and the order-7 SHEval correction is undone.
2. **Mask.** The mask is a cosine-tapered spherical cap. For grid point k at angle δ_k from the mask centre, with w = width/4 (clamped so at least one point is inside):

   ```
   g_k = cos( (clip(δ_k, w, 3w) − w) · (π/4)/w )
   ```

   That gives g = 1 inside w, cos(π/2) = 0 beyond 3w, and a cosine taper between.
3. **Mask matrix.** **P1 = Yᵀ diag(g) Y** (64×64, symmetric, computed in N3D). Then:
   - `mask = P1·x`
   - `rest = x − mask`
   - The two always sum exactly to x.
4. **Detection.** Each of two compressors can be driven by `mask[0]`, `rest[0]` or the original W. In every case this is W of the respective stream, i.e. **the beam is detected through its order-0 component** [code]. The detector is the peak detector above.
5. **Gain.** Applied to mask, rest or both, then summed. SN3D↔N3D conversion is done around the processing.

Analysis [derived]:

- **Equivariance.** P1 is a "directional loudness" matrix (Kronlachner & Zotter 2014; Zotter & Frank 2019, ch. 5 [src]). For a fixed mask it is *rotation-covariant*: rotating the scene and the mask together commutes. With a world-fixed mask it is intentionally direction-selective, which is correct semantics. A world-fixed mask under head tracking is also fine, because the renderer rotates after the plug-in.
- **P1 is not a projector.** g is tapered and the output is order-limited, so P1² ≠ P1. A source at the edge of the mask is split between both streams. That is fine: the complement is defined as x − P1x, so with unity gains the output is bit-exact.
- **Effective spatial resolution.** The mask is band-limited to order N. Its leakage outside the region is roughly the order-N beamwidth: at FOA a "60° mask" is effectively a cardioid-ish weighting, at N = 7 it can be fairly sharp.
- **Detecting via `mask[0]`.** This is the mean pressure of the masked field. It inherits W's coherent-sum behaviour within the region. A better detector is e(mask) (§2.1) or a max-rE beam toward the centre [derived].
- **Blue Ripple O3A Compressor** [src] exposes a "directivity" control that runs from 0 (one gain for all directions, i.e. linked) to independent per-direction compression. They do not document the internals. It is most plausibly the gain-field method of §2.4 [uncertain].

### 2.4 Spatial gain fields: per-direction dynamics without a decode/re-encode of the audio [derived; builds on the directional-loudness matrix of Zotter & Frank ch. 5]

Generalise the IEM mask to K detector directions:

```
p_k(t) = b_kᵀ x(t)                 detector beams (max-rE or basic), k = 1..K     [K·Q MAC/sample, can be decimated]
L_k    = envelope(p_k)             RMS or peak per direction
g_k    = computer(L_k)             per-direction gain, then SPATIALLY SMOOTH g over the sphere (see below)
T(t)   = (1/K) Yᵀ diag(g) Y        Q×Q   (K-point design of degree ≥ 2N  ⇒  T = I when g ≡ 1)
x'     = T x                        Q² MAC/sample
```

- **Equivariance.** In the limit of a dense grid this is equivariant: the detector field and the gain field rotate with the scene. With a finite design, residual grid dependence scales with how fast g varies between points.
- **Spatial smoothing is mandatory.** T only "sees" g through its projection onto SH of order ≤ 2N, because Yᵀdiag(g)Y depends on g's SH coefficients of order ≤ 2N (Gaunt). A sharp g is aliased by a finite grid. Smooth g with a spherical kernel of width ≈ the order-N beamwidth before building T.
- **Cross-talk / "spatial pumping".** A loud source compresses everything within about one beamwidth (FOA: ±70° at −6 dB). At N = 1 this approach is barely better than linked compression. At N ≥ 3 it starts to separate sources (see §3.1's IMD numbers for the same mechanism).
- **Updating T.** Rebuilding T costs K·Q² (N = 7, K = 240: about 1 M MAC). Do it every 128–512 samples, and crossfade T_old·x → T_new·x across the block (2Q² MAC/sample during the fade). Alternative: apply as x + (1/K)Yᵀ[(g − 1) ∘ (Y x)], which costs 2KQ per sample but no rebuild. Smooth g in time (attack/release) *before* building T, never T's entries.

### 2.5 Decode → process → re-encode on a t-design (for dynamics)

Process each virtual speaker with its own compressor and re-encode with E = (1/K) Yᵀ (N3D). This is §2.4 with the gain applied *after* the decode instead of folded into T. With a design of degree t ≥ 2N, linear-regime transparency is exact (E D = I).

- **Artefacts.** Per-channel compressors on virtual speakers are nonlinear in the spatial domain. Each virtual-speaker signal is multiplied by its own g_k(t), and re-encoding truncates the product (g · field) back to order N. This is the same Gaunt truncation as in §2.4, but the gain field is not smoothed, so you get more grid dependence and more "decorrelation-like" spatial modulation of a single source spanning several speakers.
- **Better: §2.4.** It is the same idea, with the gains smoothed before being applied as a matrix, and it is cheaper.
- **Required K:** t ≥ 2N for the linear identity. Use more if the gain field is not smoothed (§3.1 gives the general rule t ≥ (k+1)N for degree-k products).

### 2.6 Multiband dynamics, dynamic EQ, de-essing

- **Crossovers.** The crossover is a linear filter, so it only needs to be **identical on all Q channels** (§0). Linkwitz-Riley IIRs (with allpass compensation on bands that skip a split) are fine: the phase is identical everywhere, so no spatial distortion occurs. Linear-phase FIR is optional; it buys phase-coherent band sums at the cost of latency (taps/2).
- **IEM MultiBandCompressor** [code]:
  - 4 bands, default splits 80/440/2200 Hz;
  - 2nd-order Butterworth sections cascaded into LR4;
  - an LR4-equivalent allpass on the low and high paths;
  - detection per band on **channel 0 (W) only** (peak);
  - one gain per band applied to all channels;
  - documented in Huber 2020 [src].
- **Per-band detector.** Use e_b (energy of the band-filtered Q channels, (2n+1)-weighted) rather than W_b, for the reasons in §2.1. The cost is Q extra MACs per band per sample.
- **Dynamic EQ.** Use one shared coefficient trajectory and Q states (§1.7). A TPT/SVF topology modulates cleanly. For the gain modulation, use the band-split form `x + (g(t) − 1)·BP(x)`. It is equivariant and null-testable at g = 1.
- **De-essing**, three options:
  - Linked: HF-band e or W detector, with a dynamic shelf/band on all channels. Simple and invariant, but it ducks the HF of the whole scene, including cymbals and ambience.
  - **Directional** [derived]: detect on a beam toward the talker, and apply the dynamic band cut only to the masked component:

    ```
    x' = x + (H_dyn(t) − 1) * (P1 x)
    ```

    Here H_dyn is the time-varying band filter, shared across channels, applied to the Q channels of P1·x. Cost is Q² + Q·(filter).
  - Parametric (STFT): per-bin gains on the direct stream when the DOA is inside the talker region (§2.7).

### 2.7 Parametric approaches (COMPASS, HO-DirAC, DirAC, Harpex)

The methods:

- **DirAC (Pulkki 2007) [src]** analyses one DOA and a diffuseness ψ per time-frequency tile, from FOA intensity.
- **HO-DirAC / sector-based (Politis, Vilkamo, Pulkki 2015) [src]** extends this to higher orders by estimating parameters in several spatially selective sectors.
- **COMPASS (Politis, Tervo, Pulkki 2018) [src]** estimates the number of sources and their DOAs per band (subspace methods on the SH covariance). It extracts the source signals with beamformers and the residual "ambient" stream, then re-synthesises at any order.
- **Harpex (Berge & Barrett 2010) [src]** decomposes FOA into two plane waves per TF tile.
- **SPARTA's COMPASS suite** includes `compass_spatedit` [src]. It is a two-instance pair: instance A outputs the per-source beamformer signals, or the residual, to the DAW; instance B re-synthesises. **That is exactly the hook for per-source dynamics or saturation**: compress or saturate each extracted source stream as an ordinary mono signal, then re-encode at its estimated DOA. The documented analysis is limited to 3rd order. The decoder needs 1024-sample buffers and binaural at least 512 [src].

What parametric buys for nonlinear processing [derived]:

- True **per-source** processing. Products are created on a mono stream and then re-encoded at the source DOA, so harmonics are always co-located with the source and there is no inter-source IMD.
- **Direct/diffuse-aware dynamics.** Examples: compress only the direct stream, expand or gate only the diffuse stream (an ambience gate/expander), or use ψ as a sidechain feature.

Artefacts and costs:

- **STFT latency.** Typically 10–45 ms (frame plus hop plus synthesis).
- **Musical noise / bubbling.** Comes from per-tile gain variance, as in any spectral-gain method. It is mitigated with temporal/spectral smoothing of the parameters and gains, and with covariance-domain "optimal mixing" re-synthesis (Vilkamo & Pulkki 2013 [src]).
- **DOA jitter.** Re-encoding at a fluctuating DOA spreads the source. Smooth or track the DOA (COMPASS tracker).
- **Model failure.** More concurrent sources per band than the analysis order supports (FOA ≈ 1–2, N = 3 ≈ 4–8). Dense reverberant recordings push most energy into the "ambient" stream.
- **Transients.** Pre-echo or smearing from the STFT window. This matters for transient shapers and fast compressors. The fix is short windows, which worsens the frequency resolution of the analysis.
- **Fidelity ceiling.** Unprocessed parametric re-synthesis is not bit-transparent. Use a "parametric residual" design, x' = x + Encode_θ̂(Δ), where Δ = processed − unprocessed source stream. When processing is neutral the output then nulls exactly, and analysis errors only affect the *change*, not the whole signal [derived].

---

## 3. Saturation and distortion

The issue is not just placement. **Pointwise nonlinearity raises spatial bandwidth**, exactly as it raises temporal bandwidth.

### 3.1 Saturation in the spatial (virtual-speaker / plane-wave) domain

Define the field on the sphere p(θ, t) = (1/Q) y(θ)ᵀ x(t). This is a peak-normalised basic beam, so a plane wave reads s at its own direction. Apply f pointwise and re-encode:

```
x' = Q · E · f( D x ),     D = (1/Q) Y (K×Q),   E = (1/K) Yᵀ  (N3D, K-point design)
```

**Bandwidth law** [derived]:

- p(·, t) is a polynomial of degree N on the sphere. p^k has degree kN.
- Projecting p^k back onto order ≤ N exactly needs the design to integrate degree kN + N exactly: **t ≥ (k+1)N.**
  - A cubic term (the 3rd harmonic of tanh, soft clippers) needs t ≥ 4N: 4, 12, 20 and 28 for N = 1, 3, 5, 7.
  - A quadratic term (even harmonics) needs t ≥ 3N.
- tanh and hard clipping are infinite-degree, so some aliasing always remains. It decays with the size of the high-order Taylor terms, so it grows with drive.
- **In the continuum limit, decode-f-encode equals "multiply the fields in the SH domain" via Gaunt coefficients, then truncate to order N.** That is the mathematically clean definition of "saturating the sound field". It is equivariant.

**Measured with K = 240 (t = 21) and finer Fibonacci grids with a pinv encoder** [num]. Per-order energy of the output, relative standard deviation over 16 random source directions (0 % = perfectly equivariant), tanh at drive 8:

| N | K = 240 | K = 900 | K = 2500 |
|---|---|---|---|
| 5 | 5.5 % (fund) | 0.21 % | 0.03 % |
| 7 | 14.7 % (fund) | 1.35 % | 0.10 % |

- At drive 2, K = 240 is ≤ 0.8 % up to N = 7.
- The maximum direction error of fundamental and H3 is < 0.75° in all cases with K = 240.
- The variance sits mostly in the highest orders, which carry little energy.
- Rule of thumb: K ≈ 240 is adequate up to N = 3–5. **N = 7 with heavy drive wants K ≈ 900–2500**, or the cheaper alternatives below.

**Truncation of the harmonics** [num]. The fraction of 3rd-harmonic energy that survives re-encoding to order N, compared with the continuum (dense 20 000-point grid):

| N | d = 0.5 | d = 8 |
|---|---|---|
| 1 | 81 % | 96 % |
| 3–7 | 70–72 % | 94–96 % |

The lost part is spatial detail in orders N+1…3N, not direction: the truncated pattern is still axisymmetric about the source. In practice the harmonics come out slightly *wider* than a pure order-N source would be with the same spectrum. |rE| of H3 stays within about 0.01 of a clean source [num].

**Fundamental broadening** [num]. At high drive the beam's main lobe is compressed more than its skirts, so the source widens. |rE| of the fundamental:

| N | clean | d = 8 |
|---|---|---|
| 3 | 0.861 | 0.784 |
| 5 | 0.932 | 0.890 |
| 7 | 0.960 | 0.935 |

Drive therefore audibly "blooms" the image, which may well be musically acceptable.

**Inter-source IMD separation improves with order** [num]. Same two-source test as §1.6, drive 2:

| N | IMD (2A−B etc.) vs fundamental | spread (\|rE\|) |
|---|---|---|
| 1 | −24 dB | 0.09, essentially diffuse; the beams overlap heavily |
| 3 | −35 dB | well placed |

For comparison, linked/vector saturation gives −20 dB and per-channel gives −18 dB. Harmonics of A and B land at their own directions (within 2°, |rE| 0.85 vs 0.86 clean).

**Basic vs max-rE beams.**

- Basic beams have negative sidelobes down to −1/(N+1): −0.5 at FOA, so the rear lobe of a source is saturated inverted. This is harmless for odd f and produces rear even-harmonics of flipped sign for asymmetric f.
- Max-rE decode beams have smaller sidelobes. Exact reconstruction then needs E·diag(1/a_n), which boosts the high-order products. Prefer basic beams and the residual form below.

**The residual ("delta") form, which I recommend** [derived]:

```
x' = x + Q · E · ( f(D x) − D x )
```

- With f linear (low drive) the output is **bit-identical to the input** whatever the D/E mismatch or grid aliasing, so it is null-testable.
- Only the nonlinear excess is re-encoded, so grid aliasing scales with distortion, not with signal.
- D may be any beamformer (max-rE, sharper or wider), and the beam shape becomes a sound-design parameter ("spatial focus of the saturator"). For example, max-rE beams reduce inverted-rear-lobe saturation at FOA.

**Is it "per-loudspeaker saturation"?** Only if the real decoder were a sampling decoder on the same grid. It is better thought of as "saturating the band-limited panning function". That is renderer-independent, which is the point.

### 3.2 Scalar-gain ("dynamic gain") waveshaping: W-driven vs vector-norm

General form: x' = x · G(σ). σ is an invariant, so the output is equivariant by construction (§0).

**(a) W-driven:** σ = W, and G(W) = f(W)/W. For a single plane wave this is exact mono waveshaping of s, but with several sources:

- W is the coherent pressure sum. In the two-source test at N = 3 the harmonics of A were placed at about −40° (|rE| 0.37), i.e. wrong.
- Antiphase content (W ≈ 0) yields no saturation even at high spatial level. The field can therefore exceed any ceiling unsaturated.

**(b) Vector-norm ("spherical-norm") saturation, the key idea, evaluated rigorously** [derived + num]:

```
r  = ‖x‖_N3D / (N+1) = √e          (SN3D: r² = (1/Q) Σ (2n+1) x_nm²)
x' = x · f(r) / r                   (x' = x · f'(0) when r → 0;  f odd-symmetric, f(r)/r smooth)
```

Its properties:

1. **Exactly equivariant.** ‖𝐑x‖ = ‖x‖ in N3D (blocks orthogonal), so x'(𝐑x) = 𝐑x'(x). In SN3D you need the (2n+1) weights; an unweighted SN3D norm is **not** invariant. The direction of x, i.e. its normalised pattern, is preserved instant by instant. Only its "length" is shaped.
2. **For a single plane wave it equals mono waveshaping exactly.** r = |s|, so x' = y · sign(s) f(|s|) = y · f(s) for odd f. Harmonics are perfectly co-located with the source at every order, including FOA (unlike §3.1, which only approaches this as K → ∞). This holds analytically for any N.
3. **Odd harmonics only.** It sees only |s|, so the output is the odd extension of f. Asymmetric, tube/tape-like even harmonics need a signed invariant. W is invariant and signed, so these maps are equivariant [derived]:
   - **x' = x·(c₁ + c₂ W + c₃ r² + …)**, a polynomial in invariants. For a plane wave, x·W = y s², i.e. the 2nd harmonic at the source.
   - **x' = x · f(σ)/σ, σ = sign(W)·r.** This gives exact asymmetric mono shaping for single sources. But in multi-source scenes sign(W) can flip while r is large (antiphase content), and the gain then **jumps**: a click/alias source. Prefer the smooth polynomial form, or soften the sign as σ = r·tanh(W/(εr)).
4. **Multiple sources = linked saturation.** It is a single gain applied to the whole field. It behaves like a stereo-linked clipper: products of A modulate B. In the two-source test [num]:
   - IMD 2fA ± fB appears *at B's direction* (the gain's 2fA component modulating source B), and vice versa;
   - harmonics of each source sit at that source (N = 3: errors < 1°, |rE| 0.84–0.85 vs 0.86 clean);
   - IMD level is about −20 dB at drive 2, versus −35 dB for the N = 3 virtual-speaker method.

   This is the same kind of IMD as a mono or linked bus saturator. It is spatially sensible (products sit with a source), but there is more of it than with spatial-domain saturation.
5. **Content-dependent drive (diffuse vs direct).** For a diffuse field, r² is a sum over about Q roughly independent channels. Its crest factor falls with order [num, white-noise plane waves]:

   | content | crest of W | crest of r = √e |
   |---|---|---|
   | 1 source, any N | 13.1–13.6 dB | 13.1–13.6 dB |
   | 64 incoherent sources, N = 1 | 12.5 dB | 9.3 dB |
   | 64 incoherent sources, N = 3 | 12.6 dB | 5.7 dB |
   | 64 incoherent sources, N = 7 | 13.6 dB | 3.9 dB |

   At equal energy, **direct, transient, spatially concentrated sounds are saturated much harder than diffuse/reverberant sound.** At HOA, the reverb tail of a recording is nearly untouched while the dry attacks clip. This is a distinctive and arguably desirable "spatial saturator" character. At FOA the effect is weak. It also means the drive response depends on order: an N = 7 and an N = 1 version of the same recording saturate differently. You may want a "drive by order" calibration [derived].
6. **Aliasing.** G(r(t)) is a broadband time-varying gain, and x·G creates products just like any waveshaper. Oversample the Q-channel audio path (§3.5). ADAA does not directly apply to the vector form. For the single-source case it reduces to mono ADAA of f, but no general multichannel ADAA exists for x·f(r)/r [uncertain whether a clean derivation exists; I did not find one].
7. **Cost.** Q MACs for r, one f evaluation and Q multiplies per (oversampled) sample. This is the cheapest correct saturator by far.

### 3.3 Parametric/beam-domain harmonic generation (exciter-style) [derived]

```
s_b(t)  = b(θ_b)ᵀ x(t)                  beam (or COMPASS source stream) toward θ_b (fixed or tracked DOA θ̂(t))
h(t)    = HPF{ f(s_b) − s_b }           generated products only
x'      = x + y(θ̂) · h(t)               (N3D encode at the beam/estimated direction)
```

- This is parallel saturation. The original field is untouched, so errors only affect the added content.
- For several sources, use one beam per source (COMPASS/spatedit instance A, or IEM-style masks).
- Broadband FOA DOA from the averaged intensity vector ⟨W·[X Y Z]⟩ works for one dominant source. Do it per band for several.
- The harmonics are coherent with the beam signal, which also contains leakage from other directions within the beamwidth. That leaked content gets harmonics placed at θ̂: a mild mislocalisation of the leaked sources' overtones.

### 3.4 Comparison (single source / two sources; my numbers, N = 3, tanh drive 2)

| method | equivariant | harmonics at source | inter-source IMD | blur of fundamental | transparent at low drive | CPU (N = 7) |
|---|---|---|---|---|---|---|
| per-channel SN3D | **no** | no (50° off, \|rE\| 0.40) | −18 dB, misplaced | yes, level-dependent drift | no (normalisation-dependent) | Q |
| W-driven gain | yes | single source yes, multi no | −16 dB | yes (\|rE\| 0.69) | yes | 2Q |
| **vector-norm gain** | **yes, exactly** | **yes** | −20 dB, placed at the partner source | none for single source | yes | 2Q (+OS) |
| virtual speakers, K-design | approx. (→ exact as K → ∞) | yes | **−35 dB** (N = 3), −24 dB (N = 1) | slight bloom at high drive | with the residual form, yes | 2KQ (+OS) |
| parametric/COMPASS | yes in the model | yes, per source | none between extracted sources | DOA-jitter dependent | with the residual form | STFT, heavy; ≤ 3rd-order analysis in SPARTA |

**Recommendation** [derived]:

- Ship **vector-norm** saturation as the default "linked" mode: cheap, exact, FOA-safe.
- Add the **spatial (virtual-speaker, residual-form) mode** for N ≥ 3 as the "per-direction" mode. A "spatial link" knob can blend the two: (1 − λ)·vector + λ·spatial. Both are equivariant, so the blend is too.
- Use per-channel processing only as a labelled lo-fi effect, if at all.

### 3.5 Oversampling

- **Identical filters.** The anti-imaging and anti-aliasing filters must be identical on all channels (a linear, equivariant operation). `juce::dsp::Oversampling` with numChannels = Q does this.
  - Its FIR 4× latency is fractional (59.5 samples) per this repo's memory notes. Round it and compensate.
  - Never feed it a block larger than prepared.
- **Where to oversample:**
  - **Vector-norm:** upsample all Q channels (r needs inter-sample values of every channel), compute G at the high rate, multiply, then downsample all Q. About Q × 64 MAC per base-rate sample for a 2-stage halfband 4× up+down.
  - **Virtual speakers, cheaper ordering** [derived]: decode at the base rate, oversample the K virtual signals, apply f, downsample, and re-encode at the base rate. Cost is 2KQ + K × 64 per sample, instead of 2KQ × OS + Q × 64.
    - At N = 7, K = 240: about 46 k vs 127 k MAC/sample.
    - At N = 1–3 the two are similar.
  - **Linked dynamics (compressors and limiters):** only the *detector* needs oversampling (true-peak). The audio path stays at the base rate.
- **Aliasing beyond the spatial order.** Temporal aliasing is the usual waveshaper problem. "Spatial aliasing" is the grid problem of §3.1, independent of the temporal oversampling. You need both K and OS.

---

## 4. Mapping of other effects

| effect | best mapping | notes |
|---|---|---|
| **Tape / analog emulation** | **Linear parts**, identical on all Q channels: head bump, HF loss, wow/flutter as a shared modulated fractional delay. This is exact. **Nonlinear part**, by fidelity tier: vector-norm hysteresis-free saturation (cheap, exact); a virtual-speaker (residual form) hysteresis model per direction; or per-source on COMPASS streams | Hysteresis (e.g. Jiles–Atherton) needs signed per-signal state, so it does not fit the scalar-gain form. Running K hysteresis instances is costly: at K = 84–240, a 4–8× oversampled JA solver is about 100× mono cost. **Tape noise/hiss must be an isotropic diffuse field**: independent noise per N3D channel with equal power (SN3D: power ∝ 1/(2n+1)). Identical noise on all channels is a point source at a strange direction [derived] |
| **Transient shaper** | Linked: envelope-difference gain from e (or W), applied as a scalar. Directional: the §2.4 gain field (attack/sustain per detector direction, spatially smoothed) | Transient detection on e is invariant. For HOA diffuse fields e is smoother than W (§3.2), so the shaper reacts mostly to direct onsets. That is desirable: it "dries up" attacks without pumping the reverb. STFT-parametric shapers smear transients, so avoid them |
| **De-esser** | §2.6: directional mask on the talker, H_dyn on P1·x | Linked de-essing ducks the HF of the entire scene |
| **Gate / expander** | Linked on e for noise floors. Directional (mask) for a noisy direction. **Parametric diffuse-stream expander/gate** for ambience reduction | Gating a whole ambisonic recording also gates its ambience. A full-scene gate on a field recording is rarely what is wanted. For broadband noise reduction, STFT Wiener/spectral-subtraction gains computed from tr(covariance) or W, **one gain per TF bin applied to all Q channels**, is equivariant. Musical noise applies as in mono |
| **Dynamic EQ** | Shared time-varying coefficients, Q states. Detector e_band | §1.7 |
| **Limiter** | §5 | |
| **Clipper (hard)** | Vector-norm hard clip, x·min(1, c/r): the "spatial clip". It is equivalent to a zero-attack/zero-release linked limiter on √e | Aliasing is severe, so oversample at least 4–8× |

---

## 5. Limiting and true-peak

### 5.1 What does "peak" mean for an ambisonic stream?

There are four distinct quantities:

1. **SH-channel sample peaks**, max_q |x_q^SN3D|. These matter only for the *file format*: fixed-point export, or a DAW bus that clips. For a single plane wave in SN3D, every |x_q| ≤ |W| = |s|. For multiple sources, higher-order channels can exceed W: two antiphase sources 180° apart give W = 0 but channel peaks of +6.0 dB [num]. This quantity is not rotation-invariant.
2. **Decoded loudspeaker/headphone peaks.** These are what the listener's DAC sees. They depend on the decoder and on rotation (head tracking).
3. **"Spatial peak" bound**, √e. For any **basic beam normalised to unit plane-wave gain**, Cauchy–Schwarz gives |p(θ)| = |y(θ)ᵀx|/Q ≤ ‖y‖‖x‖/Q = √e for all θ and all rotations [derived]. Verified: max over 240 beams ≤ max √e in every test [num]. More generally, for any memoryless decoder D (rows d_l, acting on N3D), |p_l| ≤ ‖d_l‖₂‖x‖₂ = ‖d_l‖₂ √(Q e). So a ceiling on √e scaled by κ = √Q · max_l‖d_l‖ guarantees no decoded feed clips under any rotation.
4. **W peak**, the pressure at the centre. It is not a bound on anything decoded:
   - For diffuse content with 64 incoherent sources, max |W| exceeds max √e by 3–10 dB, because energy-preserving decoders spread it [num].
   - For antiphase content, W = 0 while beams reach +1.5 to +3.4 dB [num].
   - A W-only limiter therefore both over-limits diffuse material and misses antiphase overs.

Measured relationships, all in dB, from 2 s of white-noise plane waves at random directions [num]:

| N, sources | beam max / channel max | beam max / √e max | W max / √e max |
|---|---|---|---|
| 1, 1 | −0.0 | −0.0 | 0 |
| 3, 8 | −6.4 | −0.5 | +5.9 |
| 7, 64 | −13.5 | −3.8 | +9.7 |

Reading the table:

- Decoded beams are usually well below SH-channel peaks for dense content.
- √e is tight for sparse scenes and up to about 4 dB conservative for diffuse ones.

**Binaural renderers** are filters, not memoryless matrices. Peaks after HRTF filtering can exceed the memoryless bound; the rigorous bound is the L1 norm of the filters, which is very conservative. Platform renderers (YouTube, Facebook, Apple) are not under your control.

- Noise Makers recommend −6 dB peak for platform delivery for Ambi Limiter HD [src, vendor claim].
- Blue Ripple's O3A Brickwall limits *all channels* below the ceiling with one shared gain, and warns that SRC can raise peaks [src].

### 5.2 Recommended ceiling approach [derived]

Use a **linked, lookahead, true-peak limiter** whose detector is the maximum of:

1. **κ·√e on a 4× oversampled detector path.** This is the rotation-invariant guarantee for decoded feeds. Pick κ:
   - κ = 1 for "no unit-gain beam/virtual mic exceeds the ceiling";
   - κ = √Q·max‖d_l‖ for a specific target decoder;
   - a user "decoder headroom" trim for platform delivery.
2. **max_q |x_q^SN3D|** at the same oversampled points, as the format guard. Include it only when exporting fixed-point. It is not rotation-invariant, but the gain is linked, so no spatial artefact results; only the amount of limiting varies slightly with orientation.
3. Optional, more accurate but costlier: **the maximum over K beams of a representative decoder** (K = 240 max-rE beams on the oversampled signal). This is about 4KQ MAC/sample: 61 k at N = 7, versus 2.3 k for √e. √e is the bound-guaranteed cheap path; the beam maximum is tighter for diffuse content, by up to 4 dB.

Lookahead gain computer: take the standard approach (Giannoulis/Massberg/Reiss-style ballistics):

1. a sliding-window minimum of the required gain over the lookahead L (1.5–5 ms);
2. a moving-average smoother of length L, so the gain reaches its target before the peak arrives;
3. release in dB.

Apply the gain to all Q channels, delayed by L plus the detector filter delay. The audio path is not oversampled. Inter-sample overs of the audio path are guaranteed only when the oversampled detector sees the same reconstruction. Leave 0.1–0.3 dB of margin, and more if a downstream SRC or codec is expected; Blue Ripple say the same.

```cpp
// per base-rate sample i (detector at OSx via polyphase up-sampler on Q channels, detector-only)
float pk = 0.f;
for (int j = 0; j < OS; ++j) {                       // OS inter-sample points
    float e = 0.f, chMax = 0.f;
    for (int q = 0; q < Q; ++q) { float v = up[q][i*OS+j]; e += wN3D[q]*v*v; chMax = max(chMax, fabs(v)); }
    pk = max(pk, max(kappa * sqrt(e * invQ), formatGuard ? chMax : 0.f));
}
req[i] = min(1.f, ceilingLin / max(pk, 1e-9f));
g[i]   = movingAvg( slidingMin(req, L), L );         // reaches req before the peak exits the delay line
for q: y[q][i] = delayLine[q].pop() * g[i];
```

---

## 6. Latency and CPU estimates [derived; order-of-magnitude, single precision, 48 kHz]

Assumptions:

- 4× oversampling where marked, using 2-stage halfband polyphase with about 64 MAC per channel per base-rate sample for up+down (about 36 for up-only detectors).
- tanh about 10 flop.
- Virtual-speaker grid sized for cubic products, t ≈ 4N, K ≈ t²/2 (approximate Hardin–Sloane counts): K ≈ 16, 84, 216, 400.
- STFT: 1024-point frames, hop 256, about 30 bands with eigen-analysis.

A modern desktop core sustains roughly 10–30 GFLOP/s on well-vectorised code [uncertain; machine-dependent].

| approach | cost per base-rate sample (MAC/flop) | N = 1 (Q = 4) | N = 3 (16) | N = 5 (36) | N = 7 (64) | latency |
|---|---|---|---|---|---|---|
| Linked comp (e detector, scalar gain) | ≈ 2Q | 8 | 32 | 72 | 128 (6 MFLOP/s) | 0, or lookahead (IEM: 5 ms) |
| Linked limiter, 4× TP detector on √e | ≈ 36Q + 8Q | 0.2 k | 0.7 k | 1.6 k | 2.8 k (0.14 GFLOP/s) | lookahead 1.5–5 ms + detector FIR delay (absorbed in lookahead) |
| Limiter with 240-beam detector at 4× | + 4·240·Q | 4 k | 15 k | 35 k | 61 k (2.9 GFLOP/s) | same |
| Directional comp (IEM P1 mask) | Q² + 2Q | 24 | 288 | 1.4 k | 4.2 k (0.2 GFLOP/s) | 0 / lookahead |
| Spatial gain field, K = 240 detectors decimated ×16, T rebuild every 256 samples | KQ/16 + KQ²/256 + 2Q² | 0.1 k | 1.0 k | 6.3 k | 21 k (1 GFLOP/s) | ≥ decimation block |
| Multiband (4-band LR4 IIR, e detectors) | ≈ 85Q + 4·2Q | 0.4 k | 1.5 k | 3.3 k | 6 k (0.29 GFLOP/s) | 0 (IIR). Linear-phase FIR: taps/2, e.g. 1024 samples = 21 ms |
| **Vector-norm saturator, 4×** | 64Q + 4(2Q + 10) | 0.3 k | 1.2 k | 2.6 k | 4.6 k (0.22 GFLOP/s) | OS filter delay: about 0.3–1.3 ms for FIR halfbands; ≈ 0 with polyphase IIR (identical phase on all channels) |
| Virtual-speaker saturator, 4× (decode at 1×, OS on K) | 2KQ + 64K + 40K | 1.8 k | 11 k | 38 k | 93 k (4.5 GFLOP/s) | OS filter delay |
| …same with K = 240 fixed | | 4.6 k | 33 k | 42 k | 56 k | |
| Parametric (COMPASS-like) | 2·Q·FFT + covariance 16Q² + eigen ~ 30·10·Q³/256 | ~3 k | ~15 k | ~70 k | ~330 k (> 15 GFLOP/s) | ≈ 1024–2048 samples (21–43 ms); SPARTA COMPASS: 1024-sample internal buffer [src] |

Practical reading:

- At **N ≤ 3**, every approach is real-time on one core.
- At **N = 7**:
  - linked/vector methods: trivial;
  - directional matrix methods: fine;
  - virtual-speaker saturation: feasible but heavy, a significant fraction of a core with AVX2 at 4×;
  - full parametric analysis at 7th order: impractical in real time, which is why SPARTA's COMPASS analysis stops at 3rd order.

A practical HOA parametric design analyses a 3rd-order (or FOA) subset and applies the per-source changes in the residual form to the full-order signal.

---

## 7. Design recommendations (for a JUCE 8 AmbiX effect line)

1. **Normalisation discipline.** Accept SN3D. Internally either convert to N3D, or carry per-order weights (2n+1) into every energy and norm. Unit-test equivariance: random 𝐑 (Wigner-D), assert `‖𝒯(𝐑x) − 𝐑𝒯(x)‖ / ‖𝒯(x)‖ < 1e-5`. Seed fixed, and include the off-axis directions where per-channel processing visibly fails (30°/20° elevation). Test 0/90/180/270° are NOT sufficient (§1.3).
2. **Compressor/limiter/gate/transient.** Use a linked scalar gain from e. Offer a W detector only as a "pressure/omni" option. Use a lookahead limiter with a √e true-peak detector plus a format guard.
3. **Directional variants.** Use the IEM-style mask (P1 = Yᵀdiag(g)Y on a ≥ 2N design, complement x − P1x), with an e-based detector on the masked stream. Use spatially smoothed gain fields (§2.4) for "directivity"-style compressors à la O3A Compressor.
4. **Saturation.**
   - Default: vector-norm, with an asymmetric option via x·(…+cW).
   - Spatial mode at N ≥ 3: residual-form virtual-speaker processing with K ≥ 240 (≥ 900 for N = 7 hot drive).
   - 4× oversampling with identical filters.
   - Per-channel: never by default.
5. **Tape.** Linear parts shared across all channels; nonlinear via 4. Hiss as isotropic diffuse noise.
6. **Parametric.** Treat as an advanced mode (COMPASS-style or HO-DirAC). Accept 20–40 ms latency. Use the residual form for transparency.
7. **Null tests.** Every mode at neutral settings must null against the input. The residual forms guarantee this by construction. The repo's click-gate and alloc-gate patterns apply unchanged per channel. Add an equivariance gate (item 1) as the ambisonic-specific gate.

---

## 8. Open questions / not verified

- I found no primary text by **Gerzon** specifically on nonlinear processing of B-format, and no Sursound, Gearspace or JUCE thread with a technical treatment. Searches returned nothing usable. Practitioner consensus, as reflected in shipped products (IEM, Blue Ripple, Noise Makers), is "link everything; detect on W or all channels; directional via masks". I did not find a published analysis of vector-norm saturation; §3.2 is my own derivation.
- **Undisclosed internals:**
  - Blue Ripple O3A Compressor's "directivity" and Noise Makers Ambi Limiter HD's detector are not documented.
  - Waves B360, Sound Particles and Ambi Head are not dynamics processors in the sense used here, or I could not confirm that they are; not reviewed.
- **Zotter & Frank 2019, ch. 5** ("Signal flow and effects in Ambisonic productions") covers directional loudness modification and related matrix effects. I could not fetch the chapter text (the Springer link redirects to an auth page), so the attributions to it are from memory of the open-access book [uncertain on section numbers].
- The 240-point file is labelled only by size. Its degree t = 21 is my measurement (exact SH orthogonality through N = 10) [num], consistent with Hardin–Sloane's 240-point 21-design.

---

## 9. Sources

1. F. Zotter, M. Frank, *Ambisonics: A Practical 3D Audio Theory for Recording, Studio Production, Sound Reinforcement, and Virtual Reality*, Springer Topics in Signal Processing 19, 2019 (open access). https://link.springer.com/10.1007/978-3-030-17207-7 , OAPEN: https://library.oapen.org/handle/20.500.12657/23095 . Ch. 5: https://link.springer.com/chapter/10.1007/978-3-030-17207-7_5
2. IEM Plug-in Suite source (GPLv3), D. Rudrich et al.:
   - OmniCompressor: https://github.com/tu-studio/IEMPluginSuite/blob/master/OmniCompressor/Source/PluginProcessor.cpp
   - DirectionalCompressor: https://github.com/tu-studio/IEMPluginSuite/blob/master/DirectionalCompressor/Source/PluginProcessor.cpp
   - MultiBandCompressor: https://github.com/tu-studio/IEMPluginSuite/blob/master/MultiBandCompressor/Source/PluginProcessor.cpp
   - `resources/Compressor.h`: https://github.com/tu-studio/IEMPluginSuite/blob/master/resources/Compressor.h
   - `resources/tDesignN10.h`, 240 points: https://github.com/tu-studio/IEMPluginSuite/blob/master/resources/tDesignN10.h
3. M. Huber (supervisor D. Rudrich), "Multiband Compression for Ambisonics", IEM/KUG project report, 2020. https://phaidra.kug.ac.at/open/o:104573
4. M. Kronlachner, F. Zotter, "Spatial transformations for the enhancement of Ambisonic recordings", Proc. 2nd ICSA, Erlangen, 2014. (Directional loudness, warping.) [cited from memory]
5. A. Politis, S. Tervo, V. Pulkki, "COMPASS: Coding and Multidirectional Parameterization of Ambisonic Sound Scenes", Proc. IEEE ICASSP 2018.
6. L. McCormack, A. Politis, "SPARTA & COMPASS: Real-time implementations of linear and parametric spatial audio reproduction and processing methods", AES Int. Conf. Immersive & Interactive Audio, York, 2019. https://acris.aalto.fi/ws/portalfiles/portal/34325781/ELEC_McCormick_Sparta_AES.pdf ; COMPASS suite docs: https://leomccormack.github.io/sparta-site/docs/plugins/compass-suite
7. A. Politis, J. Vilkamo, V. Pulkki, "Sector-based parametric sound field reproduction in the spherical harmonic domain", IEEE J. Sel. Topics Signal Process. 9(5), 2015. (HO-DirAC.)
8. V. Pulkki, "Spatial sound reproduction with Directional Audio Coding", J. Audio Eng. Soc. 55(6), 2007.
9. J. Vilkamo, V. Pulkki, "Minimization of decorrelator artifacts in directional audio coding by covariance domain rendering", J. Audio Eng. Soc. 61(9), 2013.
10. L. McCormack, V. Pulkki, A. Politis, O. Scheuregger, M. Marschall, "Higher-order spatial impulse response rendering: Investigating the perceived effects of spherical order, dedicated diffuse rendering, and frequency resolution", J. Audio Eng. Soc. 68(5), 2020. (HO-SIRR.)
11. S. Berge, N. Barrett, "High angular resolution planewave expansion", Proc. 2nd Int. Symp. on Ambisonics and Spherical Acoustics, Paris, 2010. (Harpex.)
12. B. Rafaely, *Fundamentals of Spherical Array Processing*, Springer, 2015 (2nd ed. 2019). (SH-domain beamforming, Gaunt/product relations.)
13. F. Zotter, M. Frank, "All-round ambisonic panning and decoding", J. Audio Eng. Soc. 60(10), 2012; F. Zotter, H. Pomberger, M. Noisternig, "Energy-preserving ambisonic decoding", Acta Acustica u. Acustica 98(1), 2012.
14. R. H. Hardin, N. J. A. Sloane, "McLaren's improved snub cube and other new spherical designs in three dimensions", Discrete Comput. Geom. 15, 1996. (Spherical t-designs; 240-point 21-design.)
15. D. Giannoulis, M. Massberg, J. D. Reiss, "Digital dynamic range compressor design — a tutorial and analysis", J. Audio Eng. Soc. 60(6), 2012.
16. Blue Ripple Sound, O3A Compressor: https://www.blueripplesound.com/plugin/o3a_compressor ; O3A Brickwall: https://www.blueripplesound.com/plugin/o3a_brickwall ; O3A Manipulators: https://www.blueripplesound.com/o3a_manipulators
17. Noise Makers, Ambi Limiter HD (KVR listing): https://www.kvraudio.com/product/ambi-limiter-hd-by-noise-makers
18. C. Hold, V. Pulkki, A. Politis, L. McCormack, "Compression of Higher-Order Ambisonic Signals Using Directional Audio Coding", IEEE/ACM TASLP, 2024. (Parametric HOA coding; context for DirAC at higher orders.) https://acris.aalto.fi/ws/portalfiles/portal/130998069/Compression_of_Higher-Order_Ambisonic_Signals_Using_Directional_Audio_Coding.pdf

Sources 4, 5, 7–15 are cited from domain knowledge. I verified that sources 1, 3, 6, 16 and 17 exist during this session; sources 2 are read directly.

## Appendix: numerical scripts

In `research/ambisonics-processing-numerics/`:

| script | what it computes |
|---|---|
| `sh.py` | real ACN/N3D SH, 240-point design loader, Fibonacci grid |
| `exp1.py` | FOA worked example (§1.3–1.4) |
| `exp2.py` | HOA per-channel errors (§1.6) |
| `exp3.py`, `exp4.py` | virtual-speaker invariance, truncation, grid density (§3.1) |
| `exp5.py` | two-source method comparison (§1.6, §3.2, §3.4) |
| `exp6.py` | crest factors and peak proxies (§3.2, §5.1) |

Run with `python3 -I expN.py` from that directory (numpy 2.4, scipy 1.17).

---

# Part C. Ambisonic Effects Suite — Ecosystem, Source Material, Engineering & Verification

Research date: 2026-12-08. Scope: market/prior art, host support for ambisonic insert effects, source material and its limits, fidelity verification, CPU/engineering, licensing. Linear and nonlinear DSP theory is covered elsewhere.

This builds on `research/juce8-multichannel-spatial-audio.md` §3–4 and §8 (channel counts, ACN/SN3D, the DAW matrix, the 24-channel VST3 note). It does not repeat them. It corrects or tightens them where the JUCE 8.0.15 source or primary docs say more.

Confidence tags: **[SRC]** read in JUCE 8.0.15 source (`~/JUCE`, the pin in `.github/juce-version.txt`) or a primary vendor/paper page. **[2ND]** from a secondary source (retailer, KVR, forum). **[UNVERIFIED]** from memory or inference, not checked this session.

---

## 0. Key conclusions

1. **Market gap.** No VST3/AU suite delivers *high-order (5–7) effects* (reverb, saturation, dynamics, modulation) with published fidelity measurements. Each existing option falls short in one way:
   - **Blue Ripple O7A** goes to 7th order but ships only VST2 and AAX, so Nuendo and Cubase cannot load it, and it costs £420 per pack.
   - **IEM** is free and GPLv3, reaches 7th order, ships no AU, and supports its VST3 binaries reliably only up to 3rd order.
   - **SSA aX** reaches 10th order but has no reverb or saturation.
   - **Audio Brewers** and **Noise Makers** stop at 3rd order for reverb and limiting.
2. **Spatial saturation is essentially unclaimed.** The only commercial "saturation" found is per-pole saturation inside Audio Brewers' 6-pole compressor. An algorithmic HOA reverb at 5–7th order in VST3/AU, with a directional early-reflection stage and a tail whose SH covariance matches the diffuse-field ideal, is also nearly empty: only Blue Ripple O7A, which is VST2/AAX.
3. **Logic has no HOA track format.** First-order work runs as a *Quad* track, and late-2025 Logic imports iPhone FOA `.qta` files. Any AU effect must accept `quadraphonic()` as FOA to be usable in Logic at all.
4. **Reaper and JUCE VST3 at orders 4–7 are still broken as of June 2025.** Reaper requests N channels as "bottom-N bits set", and JUCE decodes 4/9/16/25 that way as non-ambisonic speaker sets. Fix: accept layouts by **channel count**, in == out, not by `getAmbisonicOrder()`.
5. **The JUCE 8.0.15 AU wrapper has limits [SRC]:**
   - It advertises HOA layout tags only up to **order 5 (36 ch)**.
   - It probes `AUChannelInfo` only up to **16 channels**.
   - It caps discrete-tag probing at **8 channels when the host is Logic**.
6. **Recorded HOA is band-limited per order.** The Arni dataset (em32, +15 dB Tikhonov) gives:
   - order 2 is valid at ≥250 Hz;
   - order 3 at ≥900 Hz;
   - order 4 at ≥1.8 kHz;
   - all orders only up to roughly 5–6 kHz.

   Zylia ZM-1 order 3 is valid only from 900 Hz to 3 kHz. Effects must not let LF high-order noise or HF aliased components drive detectors or nonlinearities.
7. **The killer gate is rotation equivariance,** `‖P(R x) − R P(x)‖ / ‖R P(x)‖` in dB. Add these alongside it:
   - DOA error from the rE vector;
   - |rE| (spread) preservation;
   - the per-order energy profile, which is flat in SN3D for *both* a plane wave and a diffuse field;
   - SH covariance whiteness for reverb tails;
   - inter-channel latency alignment;
   - negative controls (ACN swap, N3D scaling, a 1-sample skew, unlinked per-channel dynamics).
8. **CPU is not the hard part at 7th order.** At 48 kHz:
   - A full 64×64 matrix costs 4096 MAC/sample.
   - Rotation costs 680 MAC/sample (block-diagonal).
   - A t-design (degree 14, K=108) decode plus re-encode costs 13,824 MAC/sample, about 0.66 GMAC/s, about 1–2 % of one Apple P-core when run as a block GEMM.

   The costs that dominate are convolution reverb (64 output channels) and oversampled spatial-domain nonlinearities, which run K × the oversampling factor in channels.
9. **Licensing.** The suite is AGPL-3.0:
   - IEM is GPLv3-or-later, and SPARTA is GPLv3. Both may be combined with AGPLv3 code under GPLv3 §13.
   - SAF core is ISC. Its optional GPLv2-or-later modules (`saf_tracker`, `saf_hades`) are also compatible.
   - SAF's t-design tables ship under ISC.

---

## 1. Market / prior-art survey: ambisonic EFFECT plug-ins

### 1.1 Master table

Order = maximum ambisonic order on the processing bus. "Effects" lists processors that work on an ambisonic stream in place (ambi in, ambi out), not panners or decoders, unless noted.

| Product (vendor) | Max order | Effect types (ambi→ambi) | Approach (if known) | Formats | Price / licence | Conf. |
|---|---|---|---|---|---|---|
| **IEM Plug-in Suite** (IEM Graz) v1.16.0, 2026-09-30 | 7 | DirectionalCompressor, OmniCompressor, MultiBandCompressor (4-band), MultiEQ, FdnReverb, DualDelay (with rotation/warp), SceneRotator, DistanceCompensator, ToolBox (flip/gain/order trim), MatrixMultiplier, EnergyVisualizer; also encoders, decoders, RoomEncoder, GranularEncoder | Rotation-invariant gain from W or from a directional beam; max-rE decode for visualisation; FDN on channels | Standalone, VST2, VST3 (binaries reliable ≤3rd order per README), LV2; **no AU build option** | Free, **GPL-3.0-or-later** | SRC |
| **SPARTA / COMPASS / HO-DirAC** (Aalto, McCormack) v1.7.x | 10 (sparta_*), 7 (others); COMPASS/HO-DirAC inputs ≤3 | ambiDRC (frequency-dependent DRC), rotator, decorrelator, pitchShifter, matrixconv, compass_gravitator (parametric focus), compass_upmixer (1–3→2–7), compass_spatedit, compass_sidechain, hodirac_upmixer, beamformer, powermap/sldoa/dirass visualisers | SAF library; STFT/QMF time-frequency parametric (DirAC/COMPASS) | VST2, VST3, AAX, LV2 (per site); Reaper up to 128 ch | Free, GPLv3 (HO-DirAC own licence) | SRC |
| **Blue Ripple O3A / O7A** families | 3 (16 ch) / 7 (64 ch) | **Manipulators (27):** Compressor (directivity control), Diffuser, LP/HP filter, Move, Zoom, Directional Emphasis/Mask, Order Amplifier, Portal, Reflection, Spatial Mask, Spotlight, Parametric EQ, Graphic EQ 31-band, **Spatial Equalizer** (EQ painted onto directions), split/join. **Core (free):** Gain, Spatial Delay (feedback with reflection/rotation/filter), Rotation, Look, Visualiser. **Reverb:** Early Reflection, Reverb MS3/MS5 (directional ER + late), Shoebox, Convolution (≤64-ch WAV), Shaped Convolution (output follows input directivity) | Proprietary; Rapture3D directional algorithms; Harpex upsampler licensed | **VST2 (shell) + AAX only**; macOS 10.14–26, Win 10/11. Nuendo/Cubase unsupported (no VST2 shells) | Core free; Manipulators £420; O7A Reverb £420; online activation | SRC |
| **SSA Plugins aX series** | 1 / 3 / 7 (a1/a3/a7); bundle to 10 | aXCompressor (spatially consistent), aXEqualizer (8-band), aXDelay (5 taps, per-tap rotation, feedback), aXGate, aXDeesser, aXMonitor (binaural) | Auto-detects order from input | VST/VST3/AU/AAX [2ND] | $79–99 each; aXBundle $449 [2ND] | 2ND |
| **Audio Brewers** | 1–3 (Reverb); 1–7 (decoders) | ab Reverb (mono/stereo/1–3OA in, independent ER/late, 2022), ab Compressor/Limiter (6 "poles": F/B/L/R/T/B, per-pole compression, brickwall, **saturation**), ab EQ, ab Advanced Decoder (1–7OA, internal upscale to 7OA, beamforming, 2025) | Pole-based (6-direction) processing | VST3/AU/AAX | €49–139 | 2ND |
| **Noise Makers** Ambi Bundle HD | 3 | Ambi Limiter HD (peak limiter), Ambi Verb HD (convolution, 30 ARIRs), Ambi Head HD (binaural), Ambi Pan HD; Ambi Converter (FuMa↔ambiX) | Convolution with measured ARIRs | VST/VST3/AU/AAX [2ND] | Commercial; original Ambi Limiter discontinued | 2ND |
| **Audio Ease 360pan suite 3** | 1/2/3 variants (4/9/16 ch) | **360reverb** (ambisonic convolution reverb with ambisonic IRs), 360pan, 360monitor | Convolution; IRs from Audio Ease's library | AAX/VST3 (Reaper manual exists) | Commercial | SRC (site) |
| **Harpex-X** (Harpex) | FOA in → HOA/surround/binaural out | Parametric upmix (direction estimation, re-synthesis); input ambiX, FuMa B, double-MS | Plane-wave decomposition (Harpex) | VST, VST3, AU, AAX, standalone | KVR shows "Free / €298" — confirm on site | 2ND |
| **Sound Particles SkyDust 3D** | 6 (ACN/SN3D) | Synth with ambisonic output (not an insert effect) | — | AU/VST/AAX | Commercial | 2ND |
| **Sound Particles Space Controller** | ? | Object panner controlled by phone [UNVERIFIED] | — | — | — | UNVERIFIED |
| **Waves B360 / Nx** | 1 | B360 = FOA encoder; Nx = FOA binaural with head tracking. B360 runs on QUAD tracks, **not** Pro Tools "1st-order Ambisonics" tracks | — | Waves formats | Commercial | SRC (Waves page) |
| **Meta (Facebook) 360 Spatial Workstation** | 2nd-order hybrid "TBE" 8(+2) ch | Spatialiser, loudness, encoder | — | AAX/VST | Free, **deprecated** (no updates for years) | UNVERIFIED |
| **Zylia Studio / Ambisonics Converter** | 3 (ZM-1) | A→B conversion only (4/9/16 ch out) | Array encoding | Standalone + plug-in | Free with hardware | SRC |
| **Rode Soundfield plug-in** | 1 | A→B for NT-SF1/SoundField; virtual mics | — | VST/AU/AAX | Free | UNVERIFIED |
| **Sennheiser AMBEO A-B Converter** | 1 | A→B for AMBEO VR mic | — | VST/AU/AAX | Free | UNVERIFIED |
| **dearVR PRO 2 / Spatial Connect** (Dear Reality) | ≤3 out | Object spatialiser with reflections + reverb to ambisonic out | — | VST/AU/AAX | Product line status uncertain 2025–26 | UNVERIFIED |
| **Fiedler Audio Spacelab** (with Fraunhofer IIS) | ? | Object-based reverb, panner, spatialiser; Atmos/MPEG-H; renders stereo → 3D, binaural | Fraunhofer room algorithms | VST3/AU/AAX | Commercial | 2ND (ambisonic order not found) |
| **Envelop for Live (E4L)** | 3 (16 ch) | Max-for-Live encoders, master-bus decoder, some FX; uses M4L internal routing because Live tracks are stereo | — | M4L | Free (open source) | 2ND |
| **ambiX** (Kronlachner) | 7 | ambix_rotator, ambix_mirror, ambix_warp, ambix_directional_loudness, ambix_widening, ambix_converter (FuMa/N3D/SN3D), ambix_binaural, ambix_vmic | Classic SH-domain ops | VST2/LV2 (JUCE, older) | GPL [UNVERIFIED version] | UNVERIFIED |
| **ICST AmbiPlugins** (ZHdK) | 7 | Encoder/decoder, some FX | — | VST3/AU/LV2 | Free | 2ND |
| **FX Mechanics AmbiRR2** | 3 | Virtual room renderer | — | — | Commercial | 2ND |
| **VSL MIR Pro 3D** | (ambisonic output) | Room simulation for orchestral samples | Measured ARIR-based | — | Commercial | 2ND |
| **Steinberg VST AmbiDecoder / AmbiConverter** (Nuendo/Cubase built-in) | 3 | Decoder, converter (FuMa/ambiX) | — | Built-in | With DAW | SRC (help) |
| **Apple Logic built-in** | FOA via Quad; QTA (iPhone FOA) Spatial Playback | No HOA processing | — | — | — | SRC |

### 1.2 Who does what (effect-type coverage)

| Effect type | ≥5th order, VST3/AU | 3rd order, VST3/AU | Notes |
|---|---|---|---|
| EQ (isotropic) | IEM MultiEQ (VST3 binaries ≤3 reliable), SSA aXEqualizer (to 10) | Blue Ripple (VST2/AAX), ab EQ | Commoditised. An isotropic EQ is trivially rotation-invariant: the same filter on every channel. |
| EQ (directional/spatial) | — | Blue Ripple O3A Spatial Equalizer (VST2/AAX) | **Gap** at HOA in VST3/AU |
| Compressor / limiter | IEM Omni/Directional/MultiBand, SPARTA ambiDRC, SSA aXCompressor | Noise Makers Ambi Limiter HD, ab Comp/Lim | A **true-peak limiter in the decoded domain** (guaranteeing any t-design or loudspeaker decode stays below ceiling) is not claimed by anyone [inference] |
| Saturation / distortion | **none found** | ab Comp/Lim per-pole saturation only | **Largest gap** |
| Algorithmic reverb | Blue Ripple O7A MS3/MS5 (VST2/AAX, £420) | IEM FdnReverb (channel FDN, not a spatial design), ab Reverb (≤3), Blue Ripple O3A | **Gap** for 5–7th order VST3/AU with directional ER and a measured diffuse tail |
| Convolution reverb | SPARTA matrixconv/multiconv (generic), Blue Ripple O7A Convolution | 360reverb, Ambi Verb HD | IR source and licence matter (§3.5) |
| Delay | IEM DualDelay, SSA aXDelay, Blue Ripple Spatial Delay | — | Rotation-in-feedback is established prior art |
| Tremolo / modulation | — | — | **Gap**: rotating-directivity tremolo, spatial vibrato, order-dependent chorus |
| Spatial transforms (rotate/zoom/warp/focus) | IEM SceneRotator, SPARTA rotator, ambiX warp, COMPASS gravitator | Blue Ripple Zoom/Move/Portal | Mature |
| Upmixing FOA→HOA | COMPASS (→7), HO-DirAC (→5), Harpex-X, Blue Ripple Harpex Upsampler, ab Advanced Decoder internal | — | Parametric. A suite could ship one as a "front end" for FOA material. |
| Visualisation | IEM EnergyVisualizer, SPARTA powermap/sldoa/dirass, Blue Ripple Visualiser | — | Mature. Use as a reference for our gates. |

### 1.3 Gaps a high-fidelity suite could own

1. **Ship VST3 + AU at orders 1–7 that actually negotiate in Reaper and Nuendo**, using the channel-count acceptance rule in §2.4. Blue Ripple is VST2/AAX only, IEM ships no AU and its VST3 is reliable only to 3rd order, and SSA is the only commercial VST3/AU product at 7th order or above.
2. **Spatial saturation done right.**
   - Spatial-domain waveshaping on a t-design grid, with spatial anti-aliasing: the grid degree sized for the order expansion the nonlinearity causes, then projected back to N.
   - Optional "harmonic order budget" control.
   - Measured rotation-equivariance error published per order.
   - Nobody sells this.
3. **HOA algorithmic reverb (5–7th order) in VST3/AU.**
   - Directional early reflections, encoded as image sources or as reflections parameterised by direction.
   - A late tail whose SH-channel covariance is diagonal with SN3D 1/(2n+1) weighting: an ideal isotropic diffuse field, verifiable.
   - Optional anisotropic decay (e.g. a longer tail overhead).
   - The only 7th-order algorithmic competitor is VST2/AAX at £420.
4. **A decoded-domain true-peak limiter.** The detector runs on a dense t-design or a target loudspeaker decode, so no virtual speaker clips. Linked gain keeps it rotation-invariant, or a smooth directional gain field allows direction-selective limiting.
5. **Ambisonic-native modulation:** tremolo by modulating a rotating directivity pattern, plus spatial chorus and vibrato. Prior art is limited to delays with rotation.
6. **Published fidelity reports.** No vendor found publishes rotation-invariance, DOA or energy-preservation metrics. The gate suite in §4 doubles as marketing material.
7. **Order awareness of source material.** Show the effective order per band (§3.3) and offer a "process at effective order" mode. No product found does this.
8. **Logic users:** a FOA-on-Quad mode with explicit channel-order mapping, since Logic labels the channels L/R/Ls/Rs. Small market, but competitors seldom address it.

---

## 2. Host support for ambisonic INSERT effects (in == out, same order)

### 2.1 Per-host matrix

| Host | Ambisonic track/bus formats | Plug-in formats on those tracks | Max per-track channels | Insert-effect gotchas | Conf. |
|---|---|---|---|---|---|
| **Reaper 7** | No typed "ambisonic track". Tracks have N channels (pin connector). | VST2, VST3, AU, LV2, CLAP | 128 per track (v7+); 64 before v7 | VST3: JUCE sees "bottom N bits set" for 4/9/16/25 channels, so they arrive as non-ambisonic speaker sets; 36/49/64 *are* recognised. Adding orders 4–7 to `isBusesLayoutSupported` made Reaper fall back to stereo (JUCE forum, still open with Reaper 7.4 + JUCE 8.0.6, June 2025). Channel remapping on format change (see existing doc §4). | SRC (forum) |
| **Nuendo / Cubase Pro** | Ambisonics 1st, 2nd, 3rd order buses (16 ch max official) | VST3 only. No VST2 shells, so Blue Ripple is excluded. | 3rd order for Ambisonics buses; user reports Nuendo 15 pans still limited to 3rd even on 4th-order buses | VST3 speaker arrangements `kAmbi1stOrderACN`…`kAmbi3rdOrderACN` are the ones exercised. Built-in VST AmbiDecoder. | SRC (Steinberg help) / 2ND |
| **Pro Tools Ultimate** | Ambisonics 1st–3rd tracks since HD 12.8.2; **4th–7th order widths since 2023.6** (Ultimate) | AAX only | 7th order (8th+ unavailable) | Out of scope (AAX), but it is *the* post-production HOA host. SPARTA reports high compatibility on 25.12. Waves B360 works only on QUAD, not on "1st-order Ambisonics" tracks, which shows Pro Tools distinguishes the two. | SRC / 2ND |
| **Logic Pro (11/12)** | **No ambisonic format.** FOA through Quad project surround. The ten named surround formats are listed in the existing doc §4. iPhone FOA `.qta` import with "Spatial Playback" (macOS Tahoe, late 2025). | AU | 8 discrete (JUCE probes 8 when host is Logic) [SRC]; named formats up to 7.1.4 (12) | An AU FOA effect must accept `AudioChannelSet::quadraphonic()` and treat channels 0–3 as W,Y,Z,X (ACN), *assuming* the file was imported channel-order-preserving. Logic's Quad labels them L,R,Ls,Rs. Verify with a ping test. The bundled plug-ins should be used multi-mono (Gareth Fry). | SRC / 2ND |
| **Ableton Live 12** | None; tracks are stereo | — | 2 | Only via M4L (E4L, 16 ch over internal routing) or external apps | 2ND |
| **Bitwig** | None found | — | 2 per track (forum) | No native multichannel in results | 2ND |
| **Studio One 7** | No native Ambisonics (per Audio Brewers) | — | — | — | 2ND |
| **DaVinci Resolve/Fairlight 19+** | Native Ambisonics tracks (per Audio Brewers) | VST3/AU | ? | Possible secondary target | 2ND |
| **Max/MSP** | mc.* any count | VST/VST3/AU hosting | — | Blue Ripple lists it as a host | 2ND |

### 2.2 VST3 SDK specifics [SRC: JUCE 8.0.15 bundled SDK, `pluginterfaces/vst/vstspeaker.h`]

- `SpeakerArrangement` is a **64-bit bitmask**, one bit per speaker. Dedicated ACN speakers exist only for ACN0–ACN24: `kSpeakerACN0 = 1<<20` … `kSpeakerACN24 = 1<<58`.
- `kAmbi1stOrderACN` to `kAmbi4thOrderACN` are ORs of those ACN bits.
- `kAmbi5thOrderACN = 0x000FFFFFFFFF` (36 low bits), `kAmbi6thOrderACN = 0x0001FFFFFFFFFFFF` (49), and `kAmbi7thOrderACN = 0xFFFFFFFFFFFFFFFF` (64). For 5th–7th order the arrangement is recognised **only as a whole-mask constant**, reusing non-ambisonic speaker bits, and the SDK provides `convertSpeaker_Ambi_1234Order_to_Ambi567Order()`.
- **Consequences:**
  - **64 channels is the hard ceiling** for a VST3 ambisonic bus, i.e. 7th order.
  - A host that builds an N-channel arrangement as "lowest N bits set" produces exactly the 5–7th-order constants for N = 36/49/64, but *not* the 1st–4th-order constants for N = 4/9/16/25. That is precisely the Reaper failure.
  - Steinberg now offers the VST 3 SDK under the MIT licence (heise 2025). This is irrelevant to the AGPL choice but removes the old dual-licence friction.
- JUCE mapping (`juce_VST3Common.h`, struct `Ambisonics`):
  - An explicit table maps `kAmbi5/6/7thOrderACN` to `AudioChannelSet::ambisonic(5/6/7)`.
  - Orders 1–4 map through per-speaker conversion.
  - JUCE fixed a 5th-order mis-conversion in commit `0f80e1be` ("VST3: Fix ambisonic speaker layout conversions", 2023-07-24). JUCE 8.0.15 contains it.

### 2.3 AU specifics [SRC: JUCE 8.0.15 `juce_CoreAudioLayouts_mac.h`, `juce_audio_plugin_client_AU_1.mm`, `juce_AU_Shared.h`]

- JUCE maps `AudioChannelSet::ambisonic(N)` to `kAudioChannelLayoutTag_HOA_ACN_SN3D | (N+1)²`. The tag base is `190<<16`.
- On the way in, any tag in `[HOA_ACN_SN3D, HOA_ACN_SN3D|0xFFFF]` whose low 16 bits are a perfect square maps back to `ambisonic(order)`.
- **`createKnownCoreAudioTags()` adds HOA tags only for orders 0..5**, i.e. 1/4/9/16/25/36 channels. An AU effect therefore *advertises* HOA layout tags (`kAudioUnitProperty_SupportedChannelLayoutTags`) only up to 5th order. 6th and 7th order are not advertised as HOA tags. They can still run as discrete (`DiscreteInOrder | n`) layouts in hosts that probe that far.
- **`maxChannelsToProbeFor()` returns 8 in Logic and 64 elsewhere,** for the discrete-tag probe.
- **`getAUChannelInfo()` (`kAudioUnitProperty_SupportedNumChannels`) probes layouts of 1…16 channels only** (`maxNumChanToCheckFor = 16`). It returns `{-1,-1}` (any matched in==out) only if *every* count 1..16 in==out is supported and nothing else. Otherwise it returns a filtered explicit list plus the *current default* config.
  - **Implication:** an AU that accepts only {4,9,16,25,36,49,64} advertises {4,4}, {9,9}, {16,16} plus its default. Unless the default bus is 25 or more, hosts reading `AUChannelInfo` never see 25+.
  - **Options:**
    - (a) accept any in==out count, which yields `{-1,-1}` — then reject non-square counts at runtime by passing audio through and showing "unsupported order";
    - (b) make 64 channels (7th order) the default bus.

  These are inferences from source and untested in a host. Verify with `auval -v aufx <subtype> <manu>` and Reaper's AU host.
- **Apple's own HOA support:** Logic has no HOA track, so AU HOA matters mainly for Reaper-AU, Max and other AU hosts. AVAudioChannelLayout accepts `HOA_ACN_SN3D | 16` (Apple developer forums).

### 2.4 Recommended bus policy for "any order, in == out" in one binary

```cpp
bool isBusesLayoutSupported (const BusesLayout& l) const override
{
    const auto& in  = l.getMainInputChannelSet();
    const auto& out = l.getMainOutputChannelSet();
    if (in.isDisabled() || in.size() != out.size()) return false;
    const int n = in.size();
    // Accept by COUNT, not by getAmbisonicOrder(): Reaper hands 4/9/16/25 as
    // "bottom-N-bit" speaker sets; Logic hands FOA as quadraphonic().
    const int order = AudioChannelSet::getAmbisonicOrderForNumChannels (n);
    return order >= 1 && order <= 7;           // 4,9,16,25,36,49,64
}
```

- Derive the order from `getTotalNumInputChannels()` in `prepareToPlay()`, the way IEM does. Expose an "order: auto | 1..7" parameter clamped to the bus order, so the plugin can process at a lower effective order (§3.3).
- **Pre-allocate for 64 channels** and precompute per-order tables (rotation recursions, t-designs, max-rE weights) in the constructor. An order change then needs no allocation; it is just a new active channel count in `prepareToPlay`.
- Bus changes happen only while the plugin is not processing: JUCE calls `releaseResources()`, then `setBusesLayout`, then `prepareToPlay`. Never key parameter state to the order, so a session reopened at a different order keeps its settings.
- Test matrix:
  - Reaper VST3 at 4/9/16/25/36/49/64-channel tracks, checking for a stereo fallback;
  - Reaper AU;
  - Nuendo 1–3OA buses;
  - Logic Quad;
  - `auval`;
  - pluginval at level 10, which exercises layouts.

  The repo already gates on pluginval 10.
- **Default layout:** `ambisonic(3)` is safe in Nuendo and Reaper. If AU discovery of 25+ matters more than first-load convenience, use `ambisonic(7)` (see §2.3).

---

## 3. Source material: what an effect must not assume

### 3.1 Capture chains

| Array | Capsules | Radius r | Max order N | Theoretical spatial-alias f ≈ N·c/(2πr) | Notes |
|---|---|---|---|---|---|
| Tetrahedral (Soundfield SPS/ST450, Rode NT-SF1, Sennheiser AMBEO VR, Core Sound TetraMic) | 4 | ≈1–2 cm [UNVERIFIED per model] | 1 | ~3–5 kHz for r≈1.1–1.8 cm [estimate] | A→B uses Gerzon's frequency-dependent correction filters. Above aliasing, the pickup patterns deviate and the vendor converters apply diffuse-field EQ. |
| Zylia ZM-1 | 19 | ≈4.9 cm (back-solved from 3.3 kHz, N=3) | 3 | **3.3 kHz** (paper) | Usable 3rd order only from **900 Hz to 3 kHz** (Table below) |
| mh acoustics em32 | 32 | 4.2 cm | 4 | **5.1 kHz** (paper; formula gives 5.2 kHz) | Rigid sphere |
| mh acoustics em64 / em64d | 64 | 4.2 cm (8.4 cm diameter, em64d datasheet) | 6 | ≈7.8 kHz (formula) | "Selectable up to 6th order" |
| Synthetic (encoded mono sources, panners) | — | — | any | none | Exact SH patterns at all frequencies. Synthetic mixes are the "clean" case. |

**Measured usable bandwidth per SH order** (McKenzie, McCormack & Hold 2021, Arni dataset, array2sh encoding with Tikhonov regularisation limited to +15 dB, diffuse-field EQ above aliasing):

| SH order | em32 lower–upper (Hz) | ZM-1 lower–upper (Hz) |
|---|---|---|
| 0 | 50–8500 | 50–3500 |
| 1 | 50–8000 | 50–3500 |
| 2 | 250–7000 | 250–3200 |
| 3 | 900–6000 | 900–3000 |
| 4 | 1800–5100 | — |

Read it this way: for *recorded* HOA, a "4th-order" em32 signal is really 4th order only between 1.8 and 5.1 kHz. Below that the high orders are attenuated, because regularisation trades order for noise. Above it they are aliased. A less conservative encoder (e.g. +30–40 dB) extends the LF range at the cost of strongly amplified capsule self-noise in high orders.

### 3.2 Consequences for effect design (do-NOTs)

1. **Do not drive detectors from raw high-order channels.** In a directional compressor or limiter sidechain, a DOA-driven effect, or a parametric upmixer front end, band-limit each order's contribution to its valid band. Alternatively detect from a max-rE-weighted *low-order* beam below ~1 kHz. Otherwise amplified LF capsule noise in orders 3+ triggers gain reduction, and aliased HF energy steers the direction estimates.
2. **Do not apply nonlinearities to unregularised high-order noise.** Spatial-domain saturation of a recording with noisy 3rd/4th-order LF content turns that noise into audible, directionally smeared distortion products. Offer an "order taper vs frequency" pre-filter: an order-dependent high-pass that follows the source's Table-III limits, with presets for em32, ZM-1, em64 and synthetic.
3. **Do not assume high orders are present at all.** Zero-padded content (a 3OA recording on a 7OA bus) is common. Detect per-order energy (§4.2) and show the "effective order". Processing at the effective order saves CPU (Fig: t-design K scales with N²) and avoids filling empty orders with numerical noise. If the user *wants* nonlinear order expansion, that is a feature, not a bug.
4. **Do not assume HF spatial accuracy.** Above aliasing, high-order components of recorded material are partly wrong. Parametric processing should fall back to lower-order analysis above ~3–5 kHz.
5. **Do not assume a convention.** The defaults are ambiX (ACN/SN3D). Offer an input/output convention switch: ambiX / N3D / FuMa (≤3rd order) / and "SN3D + legacy FuMa W" for SoundField-era B-format files. JUCE has no FuMa support.
   - **FuMa first order:** W_FuMa = W_SN3D/√2, X = ACN3, Y = ACN1, Z = ACN2. Channel order W,X,Y,Z.
   - **N3D:** a_nm^N3D = √(2n+1) · a_nm^SN3D.
   - FuMa 2nd and 3rd order carry per-channel factors (e.g. √(3)/2 and similar). Use the ambiX paper tables or IEM ToolBox / ambix_converter as the reference.
   - No reliable automatic detection exists. A sanity meter helps: for natural recordings in SN3D, E[W²] ≥ E[ACN1²]+…; a W 3 dB low with large X/Y suggests FuMa.
6. **Do not mismatch latency across channels.** An oversampler, a lookahead or a linear-phase EQ must add identical delay to every SH channel. A one-sample skew between orders rotates and blurs the image (gate G6). The repo memory already notes the fractional 4× FIR latency (59.5 samples), which must be identical across channels.

### 3.3 Effective order vs frequency (the number to display)

For a rigid-sphere array of radius r, a usable order n needs k·r ≈ n at the top (aliasing) and an LF limit set by the regularisation ceiling. The "effective order" curve, N_eff(f) = the max n whose band contains f, is a good UI element and a good processing parameter:

- **em32:** N_eff = 1 below 250 Hz, 2 at 250–900 Hz, 3 at 0.9–1.8 kHz, 4 at 1.8–5.1 kHz, then falling back toward 1–2 above 6–8 kHz.
- **ZM-1:** 1 below 250 Hz, 2 at 250–900 Hz, 3 at 0.9–3 kHz, then 0–1 above 3.5 kHz.

An effect running in a filterbank (STFT, or a crossover per order) can taper processing strength per band by N_eff.

### 3.4 Normalisation and ordering confusions to defend against

| Convention | Ordering | Normalisation | W level for a plane wave of amplitude 1 | First-order X for a frontal plane wave |
|---|---|---|---|---|
| ambiX (JUCE, IEM, SPARTA default, Pro Tools, Nuendo) | ACN | SN3D | 1 | 1 |
| N3D (some research tools, MPEG-H internal) | ACN | N3D | 1 | √3 |
| FuMa (legacy B-format, Soundfield, ≤3rd order) | WXYZ, then RSTUV, KLMNOPQ | MaxN (+ W −3 dB) | 1/√2 | 1 |

Gate G7/G8 (§4.4) catches all of these with a single frontal and a single left plane wave.

### 3.5 Test material and datasets (licences)

| Dataset / source | Content | Format / order | Licence | URL |
|---|---|---|---|---|
| **Arni 6DoF SRIR** (McKenzie, McCormack, Hold 2021) | SRIRs: 3 sources × 7 receivers × 5 absorption configs | em32 (4OA) + ZM-1 (3OA), raw capsules and SH, SOFA, 48 kHz/24-bit, 2.5 s | **CC BY 4.0** | https://doi.org/10.5281/zenodo.5720724 |
| **Motus** (Götz et al., Aalto) | 830 room configurations × 4 source/receiver = 3320 RIRs + 3D models | em32, HOA | **CC BY 4.0** (Aalto portal) | https://zenodo.org/records/4923187 |
| **METU SPARG em32 AIR** | 252-position grid (Zenodo says 240) RIRs in classroom | em32 raw 32-ch, 48 kHz/16-bit | **CC BY-NC-SA 4.0**: non-commercial; do not ship in a product | https://zenodo.org/records/2635758 |
| **TAU-SRIR DB** (Tampere) | Multi-room SRIRs, trajectories | FOA + tetrahedral MIC (from em32) | Permissive custom licence; read LICENSE.txt before redistribution | https://zenodo.org/record/6408611 |
| **3D-MARCo** (Huddersfield, Lee) | Music performances + RIRs, 71 mics simultaneously | Includes em32 A-format and 4OA B-format IRs (ACN/SN3D) | CC BY-NC 3.0 (per soundata loader; confirm on Zenodo) | https://zenodo.org/records/3477602 |
| **EigenScape** (York) | Environmental scenes, 8 classes | em32 4OA | CC BY 4.0 (per soundata) | https://zenodo.org/record/1284156 |
| **OpenAIR** (York) | Room IRs, many B-format | FOA (4 ch) | Per-item CC; many CC BY 4.0 (e.g. Jack Lyons Hall, York Minster) | https://www.openair.hosted.york.ac.uk/ |
| **ARTE** (Ambisonic Recordings of Typical Environments) | Environment recordings | HOA (em32-derived) [UNVERIFIED order] | Check record | https://zenodo.org/records/3386569 |
| **AMBISONIC-DML** (NeurIPS 2025 workshop) | 120 music excerpts, 5OA spatialised with dry stems | 5OA (synthetic) | Unknown; check | https://neurips.cc/virtual/2025/123756 |
| **Space Base** (U. Calgary) | Spatial music recordings, em32 | 4OA | Unknown | https://pages.cpsc.ucalgary.ca/~boyd/pmwiki/Main/SpaceBase |
| **Synthetic** (our harness) | Plane-wave and diffuse noise, any order | Exact | Ours | §4.3 |

Recommended split:
- Use **synthetic signals for all automated gates**, because they are exact and seeded.
- Use **Arni + Motus (CC BY)** for realistic-recording regression and for shipping factory convolution IRs. Attribution is required.
- Use 3D-MARCo and METU **only internally** (NC licences).

---

## 4. Fidelity verification methodology

### 4.1 Definitions (ACN/SN3D, order N, C = (N+1)² channels)

- **Real SH vector** y(û) ∈ ℝ^C for unit direction û. A plane wave s(t) from û encodes as a(t) = y(û)·s(t). In SN3D, Σ_m Y_nm(û)² = 1 for every n (addition theorem), so **every order carries the same energy as W for a plane wave**.
- **Ideal isotropic diffuse field** (in expectation): E[a aᵀ] = σ²·diag(1/(2n+1)) in SN3D, i.e. σ²·I in N3D. So each *order* again carries total energy σ², the same as W, and **all cross-channel covariances are 0**.
  - Corollary: per-order energy does **not** distinguish a plane wave from a diffuse field. The covariance structure does.
  - Per-order energy *does* detect blur (high orders lose energy relative to W) and order-dependent gain errors.
- **Steering/decoding grid:** a spherical t-design {û_k}, k=1..K, with t ≥ 2N gives exact quadrature for products of two order-N functions. Sampling ("basic") decode: g_k = (1/K)·Σ y(û_k)ᵀ a·(4π normalisation as appropriate). Use max-rE weighting for perceptual maps.
- **Energy vector:** r_E = Σ_k g_k² û_k / Σ_k g_k², computed per band from a dense decode.
  - Its direction is the perceived DOA (high-frequency model).
  - |r_E| measures spread; the source width ≈ arccos|r_E|.
- **Velocity/intensity (first order, SN3D):** with v = [ACN3, ACN1, ACN2] = [X,Y,Z],
  - I = ⟨W·v⟩ (time-averaged, per band), pointing toward the source;
  - E = ½⟨W² + ‖v‖²⟩;
  - **diffuseness** ψ = 1 − ‖I‖/E ∈ [0,1].

  For a plane wave ψ=0. For a diffuse field (SN3D, E[X²]=E[W²]/3) ψ=1.

Reference |r_E| for a single plane wave at order N (computed here; the basic value equals N/(N+1)):

| N | C | |rE| basic decode | half-spread° basic | |rE| max-rE weights | half-spread° max-rE |
|---|---|---|---|---|---|
| 1 | 4 | 0.500 | 60.0 | 0.577 | 54.7 |
| 2 | 9 | 0.667 | 48.2 | 0.775 | 39.2 |
| 3 | 16 | 0.750 | 41.4 | 0.861 | 30.6 |
| 4 | 25 | 0.800 | 36.9 | 0.906 | 25.0 |
| 5 | 36 | 0.833 | 33.6 | 0.932 | 21.2 |
| 6 | 49 | 0.857 | 31.0 | 0.949 | 18.4 |
| 7 | 64 | 0.875 | 29.0 | 0.960 | 16.2 |

An effect that should not widen sources must leave |r_E| at the input's value. Δ|r_E| < 0.005 is a good linear-effect tolerance.

### 4.2 Metric set

| ID | Metric | Computation | What it catches | Applies to |
|---|---|---|---|---|
| M1 | **Rotation-equivariance error** e_rot (dB) | 20·log10(‖P(R a) − R P(a)‖ / ‖R P(a)‖) over random R | Anything that breaks isotropy: unlinked per-channel dynamics, per-channel nonlinearity in the SH domain, grid aliasing, order-dependent latency | All "isotropic" effects; directional effects with the parameter direction rotated too (equivariance) |
| M2 | **DOA error** (deg) | arccos(û_in · r̂_E,out) per octave band, plane-wave input | Direction warping, channel-order and sign errors | All |
| M3 | **Spread change** Δ|r_E| | |r_E,out| − |r_E,in| per band | Blurring (reverb "smear" in the dry path, nonlinear order leakage) | All |
| M4 | **Per-order energy profile** | 10·log10(E_n / E_0), E_n = Σ_m ⟨a_nm²⟩, SN3D | Order-dependent gain, max-rE misuse, truncation, zero-padding | All |
| M5 | **SH covariance whiteness** (diffuse tail) | Normalise C_out = ⟨a aᵀ⟩ to N3D, then off-diagonal max \|ρ_ij\| (dB) and diagonal flatness (dB) | Reverb tails that are not isotropic or that leak coherence (e.g. the same delay line feeding several orders); diffuseness ψ → 1 | Reverb, diffuser, decorrelator |
| M6 | **Energy preservation** | Σ_n (2n+1)·Σ_m ⟨a_nm²⟩ (SN3D→N3D energy) in vs out, broadband and per octave | Level errors at unity settings | All |
| M7 | **Inter-channel latency alignment** | Plane-wave impulse → per-channel cross-correlation lag (sub-sample via parabolic fit) | Order-dependent latency (OS filters, lookahead per channel) | All |
| M8 | **Null / identity** | Bypass or mix=0 or neutral settings vs dry (latency-compensated) | Leaks, denormals, smoothing residue | All |
| M9 | **Order separability** | Linear isotropic effect: truncate(P₇(a)) to order 3 == P₃(truncate(a)) | Effects that wrongly couple orders | Linear isotropic only |
| M10 | **W-channel equivalence** | W of P(a) vs a mono reference implementation on W | Gain-law errors | EQ, isotropic dynamics |
| M11 | **Spatial power map** (visual, for reports) | SRP / PWD map on a 2–5° grid; optionally MUSIC for sharp peaks | Human review; publishable plots | All (report only) |

### 4.3 Test signals

1. **Plane-wave bursts on t-design directions.** Pink and white noise, 250 ms, 10 ms raised-cosine edges, encoded with exact SH at order N from every direction of a t-design.
   - Degree 21 gives 240 points for dense coverage; degree 14 gives 108 for quick runs.
   - Add the canonical directions (front, left, up, rear, 45°/35.26° diagonals). These give exact expected channel signs for G7.
2. **Diffuse field (exact in expectation):** independent Gaussian noise per SH channel with SN3D gains 1/√(2n+1). Physically equivalent alternative: K ≥ (N+1)² *incoherent* plane-wave sources on a t-design of degree ≥ 2N.
3. **Mixed scenes:** 1 dominant plane wave + diffuse at DRR ∈ {+20, +6, 0, −6} dB. Checks that dynamics and reverb don't trade direct against diffuse in a direction-dependent way.
4. **Impulses and log sweeps per direction** give a directional IR of the effect (useful for EQ, delay and reverb). Measure the per-direction transfer function H(û, f) and verify it is independent of û for isotropic effects. That is a frequency-domain view of M1.
5. **Real recordings and ARIRs** (Arni/Motus, CC BY) for regression snapshots. Hash output metrics, not audio, when the effect is nondeterministic.
6. **Seeded modulation.** Reverbs and tremolos with random modulation must take a seed parameter in test builds. Otherwise M1 compares two different random realisations.

### 4.4 Gates and thresholds (proposed starting values; calibrate against negative controls)

| Gate | Signal | Pass threshold (linear effects) | Pass threshold (nonlinear / time-varying) |
|---|---|---|---|
| G1 rotation equivariance | 20 random Haar rotations × {plane wave on 10 directions, diffuse, mixed} | e_rot ≤ −100 dB (float), since exact linear chains land near −120…−130 dB | Report the curve vs grid degree. Start at ≤ −40 dB for saturation at drive 12 dB and ≤ −60 dB for dynamics; tighten as the design matures. |
| G2 DOA | 240-pt t-design plane waves, octaves 125 Hz–8 kHz | max error ≤ 0.1° | ≤ 1° mean, ≤ 3° max |
| G3 spread | same | \|Δ|r_E|\| ≤ 0.005 | Report; spec per effect (e.g. reverb wet path is allowed to diffuse) |
| G4 order profile | plane wave + diffuse | \|E_n/E_0 − input\| ≤ 0.1 dB | ≤ 1 dB, or as designed |
| G5 diffuse tail | reverb, 100% wet, 1–2 s after onset, octave bands | — | off-diagonal \|ρ\| ≤ −20 dB (≈ estimator floor for ~1 s of noise per band: \|ρ\| std ≈ 1/√(B·T)); diagonal (N3D) flatness ≤ ±1 dB; ψ ≥ 0.9 |
| G6 latency alignment | encoded impulse | all channels' lag equal to ≤ 0.01 sample | same |
| G7 channel order | front, left, up plane waves | front: ACN3 = W, ACN1 = ACN2 = 0; left: ACN1 = W; up: ACN2 = W (SN3D) | same, at low drive |
| G8 normalisation | front plane wave | ACN3/W = 1.000 (not √3 for N3D, not √2 W for FuMa) | same |
| G9 null | mix 0 / neutral | ≤ −140 dB or bit-exact | ≤ −120 dB |
| G10 bus negotiation | simulated host calls | All of 4/9/16/25/36/49/64 in==out accepted, including "bottom-N-bit" sets (VST3) and `quadraphonic()` (AU); 2→2 and mismatched rejected | — |

**Negative controls (mandatory, per repo practice).** Each must FAIL the named gate. If it doesn't, the gate is vacuous.

| Injected fault | Must fail |
|---|---|
| Swap ACN1↔ACN3 | G2, G7 |
| Apply N3D scaling on output | G4, G8, M6 |
| 1-sample delay on order 3 only | G1, G6 |
| Per-channel (unlinked) compressor | G1, G3 |
| Saturation applied per SH channel (not spatial domain) | G1 (expect e_rot ≈ −10…−20 dB) |
| Reverb with the same delay line feeding ACN0 and ACN4 | G5 |
| Max-rE weights applied to output | G4 |

### 4.5 Harness design for this repo (JUCE plugin, offline)

Fits the existing "render harness" and "child-process bit-identity" patterns in project memory.

```
tools/ambi-verify/
  CMakeLists.txt            # links each plugin's *shared code* target (not VST3) + ambi_math
  ambi_math/                # header-only, ISC/AGPL-clean:
    sh_real.h               #   real SH ACN/SN3D to order 7 (double), N3D/FuMa converters
    rotation.h              #   Ivanic–Ruedenberg real-SH rotation (block-diagonal), Haar-random quaternions
    tdesign.h               #   t-design tables (copied from SAF, ISC, with notice)
    metrics.h               #   rE, intensity/diffuseness, order energy, covariance, lag estimation
    signals.h               #   seeded plane-wave / diffuse / mixed / sweep generators, octave filterbank
  ambi_verify.cpp           # CLI: --plugin X --order N --preset P --gates G1..G10 --seed S --json out.json
  negative_controls.cpp     # fault-injection wrappers around AudioProcessor
  reference/                # python -I scripts (numpy only) recomputing M1–M7 from dumped WAVs for cross-check
```

Flow per (plugin, order, preset):
1. Instantiate the processor directly. Set buses to `ambisonic(N)`, and also to a non-ambisonic N-channel set (G10). Call `prepareToPlay(48000, 512)`, read `getLatencySamples()`.
2. **Each render runs in a child process**: `ambi_verify --render …` writes a raw float file. Project memory notes in-process render drift in O-Prism. Bit-identity comparisons (G9) must use fresh processes. Pass the seed explicitly.
3. For G1: render x, and R·x for 20 rotations. Compute R·P(x) in the parent (double precision), compare, and report the max and 95th-percentile e_rot. Skip the first latency + ramp samples. Also test with block sizes {32, 512, 4096, variable}, because parameter smoothing must not depend on block size.
4. For directional effects (spatial EQ, directional compressor, decoded-domain limiter): rotate the *parameter* direction by R as well (equivariance P_{Rθ}(R x) = R P_θ(x)). Directions are parameters, so this needs a "set direction from quaternion" test hook.
5. Emit JSON metrics plus optional power-map PNGs (equirectangular SRP, 2° grid) for the report. Thresholds live in `tools/ambi-verify/gates.json` per plugin and preset.
6. CI: run orders {1,3,5,7} × {neutral, typical, extreme} presets. Negative controls run on every CI pass and must fail.
Core of G1 and G5. A sketch, double precision in the parent process:

```cpp
// G1: rotation equivariance. x: C x L (SN3D/ACN), renders come from child processes.
double rotationEquivarianceDb (const Mat& x, int order, const Renderer& render,
                               std::mt19937_64& rng, int nRot, int skip)
{
    const Mat y = render (x);                          // P(x)
    double worst = -400.0;
    for (int r = 0; r < nRot; ++r)
    {
        const Quat q  = haarRandomQuaternion (rng);    // uniform on SO(3)
        const Mat  R  = shRotation (order, q);         // block-diag, Ivanic–Ruedenberg
        const Mat  yR = render (R * x);                // P(R x)
        const Mat  Ry = R * y;                         // R P(x)
        const double num = frob (cols (yR - Ry, skip)), den = frob (cols (Ry, skip));
        worst = std::max (worst, 20.0 * std::log10 (num / den + 1e-30));
    }
    return worst;                                      // gate: <= threshold dB
}

// Diffuse-field stimulus, exact in expectation: independent noise per ACN channel,
// SN3D gain 1/sqrt(2n+1).
Mat diffuseSN3D (int order, int L, uint64_t seed)
{
    Mat a (sq (order + 1), L);  Gauss g (seed);
    for (int n = 0; n <= order; ++n)
        for (int m = -n; m <= n; ++m)
            for (int t = 0; t < L; ++t)
                a (n * n + n + m, t) = g() / std::sqrt (2.0 * n + 1.0);
    return a;
}

// G5: whiteness of the tail covariance, after converting to N3D (multiply by sqrt(2n+1)).
// Report max |rho_ij| (i != j) in dB and the diagonal spread in dB, per octave band.
```

Statistical floors to set thresholds against: for T seconds of a band of width B Hz, the off-diagonal correlation estimator has a standard deviation of about 1/√(B·T). At the 125 Hz octave (B≈88 Hz) and T=1 s that is ≈0.11, about −19 dB. Low-band G5 thresholds therefore need longer windows (T≥4 s) or must be relaxed. Higher bands reach −30 dB easily.

7. **Listening:** decode via IEM BinauralDecoder (MagLS) or SPARTA ambiBIN with head tracking. Run an ABX protocol on dry vs processed with level matched (M6), and on processed vs processed-after-rotation (a listening version of M1).

---

## 5. Engineering

### 5.1 CPU budget per order (48 kHz, multiply-accumulates)

| N | C=(N+1)² | Full C×C matrix MAC/smp | Rotation (block-diag) MAC/smp | Rotation MMAC/s | t-design (t=2N) K | Decode+encode MAC/smp (2KC) | Decode+encode MMAC/s | 8-band biquad EQ, all ch MMAC/s |
|---|---|---|---|---|---|---|---|---|
| 1 | 4 | 16 | 10 | 0.5 | 4 | 32 | 1.5 | 7.7 |
| 2 | 9 | 81 | 35 | 1.7 | 12 | 216 | 10.4 | 17.3 |
| 3 | 16 | 256 | 84 | 4.0 | 24 | 768 | 36.9 | 30.7 |
| 4 | 25 | 625 | 165 | 7.9 | 36 | 1800 | 86.4 | 48.0 |
| 5 | 36 | 1296 | 286 | 13.7 | 60 | 4320 | 207.4 | 69.1 |
| 6 | 49 | 2401 | 455 | 21.8 | 84 | 8232 | 395.1 | 94.1 |
| 7 | 64 | 4096 | 680 | 32.6 | 108 | 13824 | 663.6 | 122.9 |

K values are SAF's minimum t-designs (degree 2N; degrees 4 and 6 use the 12-point and 24-point 5- and 7-designs).

**Nonlinear processing in the spatial domain needs a larger grid.** A memoryless polynomial of degree p expands order N toward p·N. Exact projection back onto order N then needs t ≥ (p+1)·N. This belongs to the DSP-theory track, but for budgeting:

- N=3, t≈12 gives K=84.
- N=7, t≈28–30 gives K≈480 (SAF degree 30 = 480 points).
- N=7, K=480: decode + encode ≈ 2·480·64 = 61,440 MAC/smp ≈ 2.9 GMAC/s. That is still feasible as a GEMM, but now the per-grid-point oversampled waveshaping dominates. At 4× oversampling and ~150 MAC per point per input sample (up + down polyphase), it is about 3.5 GMAC/s. **Spatial saturation at 7th order is the most expensive product in the suite.** Offer a quality/grid selector and an "effective order" limit.

**Reference throughput [UNVERIFIED estimate]:**
- An Apple M-series P-core has 4×128-bit FMA pipes, about 16 fp32 FMA/cycle, so ~55–65 GFMA/s peak.
- Accelerate `cblas_sgemm` on (K×C)·(C×B) with B=256–1024 reaches a large fraction of that.
- So 0.66 GMAC/s is about 1–2 % of a core, and 3–6 GMAC/s about 10–20 %.
- On x86 AVX2 (2×256-bit FMA, ~32 fp32 FMA/cycle) the throughput is similar or better.

**Convolution reverb:**
- **Mono-in to 64-out ARIR:** 64 partitioned convolutions. At 3 s and 48 kHz, non-uniform partitioning costs roughly 0.3–0.6 % of a core per channel [estimate], so 20–40 % of a core for 64 channels.
- **Full 64×64 matrix convolution** (4096 convolutions) is infeasible in real time. Use spatial-domain or "shaped" convolution (Blue Ripple's approach), or convolve a reduced number of t-design directions.
- An algorithmic FDN reverb with 64 outputs is cheaper by an order of magnitude [estimate].

### 5.2 Memory layout & SIMD

- **Host buffers are planar** (`float* const*`) and **not** guaranteed contiguous. For matrix ops, copy into an owned contiguous C×B scratch (row = channel, lda = B), run `cblas_sgemm` (Accelerate on macOS; on Windows, Eigen or a hand AVX2 kernel), and copy out. A JUCE-owned `AudioBuffer` *is* contiguous internally, but don't rely on it for host buffers. The copy cost (2·C·B) is negligible next to the GEMM.
- **Identical per-channel filters** (isotropic EQ, the order-group filters in a crossover, per-order shelves): SIMD *across channels*, so each lane carries one channel. Same coefficients mean scalar broadcasts.
  - **macOS:** `vDSP_biquadm` runs multichannel cascaded biquads on planar buffers, and `vDSP_biquadm_SetTargetsSingle` ramps coefficients smoothly. It is a direct fit and removes zipper-noise work.
  - **Cross-platform:** `juce::dsp::SIMDRegister<float>` with `dsp::IIR::Filter<SIMDRegister<float>>`, interleaving 4 (SSE/NEON) or 8 (AVX) channels per lane. All counts except 9, 25 and 49 split evenly into lanes of 4; pad to the next multiple.
  - Transpose cost: one 4×B or 8×B in-register transpose per block per group.
- **Different filters per channel** (spatial-domain processing on K grid points): SIMD across grid points works the same way. K values like 108 and 480 are multiples of 4.
- **Per-sample state that must be linked** (rotation-invariant dynamics): compute the detector once (from W, or from the decoded-domain max or energy) and apply one gain to all C channels. That is a vector-scalar multiply and trivially SIMD.
- **Precision:**
  - Build matrices (rotation recursion, decoders) in **double** and run them in float. Float matrix-application error is about 1e-7 relative (~−140 dB) and fine.
  - Recursive LF filters (high-Q shelves below 50 Hz at 96 kHz) need double or TPT/SVF structures; the repo memory already recommends TPT SVF for tone controls.
  - Long FDN tails are fine in float with denormal protection.
- **Denormals:** `juce::ScopedNoDenormals` in every `processBlock`. It sets FTZ/DAZ on x86 and FZ on ARM. 64-channel reverb tails decaying into denormals are the classic CPU spike.
- **Allocation:** zero allocations on the audio thread. Pre-size for 64 channels and the max grid K; the repo has alloc-gate patterns.

### 5.3 Parameter smoothing for matrices

- **Rotation parameters** (yaw/pitch/roll or quaternion): smooth the *quaternion* (slerp) at a sub-block rate (every 16–64 samples). Rebuild the real-SH rotation with the Ivanic–Ruedenberg recursion, O(Σ(2n+1)²) per update, i.e. 680 entries at N=7, cheap. Within a sub-block, linearly crossfade the *outputs* of the old and new matrices, or the matrix entries. A linear interpolation of rotation matrices is not a rotation: it shrinks |r_E| mid-ramp. Keep ramps short (≤5 ms) or slerp densely.
- **Gain fields** (directional EQ/compressor, spatial masks): smooth in the *spatial domain* (per grid point gains), then re-derive the SH-domain matrix. Or smooth the SH coefficients of the gain field. Both are linear and safe.
- **Order changes inside the plugin** (the "effective order" parameter): crossfade (~20 ms) between the old and new order outputs, zeroing removed orders through the fade.

### 5.4 Latency

- Report one latency with `setLatencySamples()` in `prepareToPlay()`; repo memory notes it is non-virtual in JUCE 8. When the oversampling factor or lookahead changes, call `setLatencySamples` again plus `updateHostDisplay(ChangeDetails().withLatencyChanged(true))`.
- Fractional oversampler latency (59.5 samples for JUCE 4× FIR) must be integer-padded **identically on all channels and on the dry path** (dry/wet mixers). The repo memory flags `DryWetMixer` ignoring `setWetLatency` by default.

### 5.5 Host behaviour when order changes

- **Reaper:** changing the track channel count re-negotiates the buses (`setBusesLayout`) and calls `prepareToPlay`. Format changes can remap channels (existing doc §4.4). The plugin should keep the parameter state and *not* store the order in state, or treat a stored order only as a UI hint.
- **Nuendo:** the bus format is fixed per track. A different order means a different track, so the plugin is re-instantiated or re-arranged.
- **Logic:** Quad only (FOA).
- **Pro Tools:** fixed per track width (out of scope).

### 5.6 Sound-field visualisation cost

- **IEM EnergyVisualizer [SRC]:** decodes to **426 Hammer–Aitoff sample points** with max-rE weights, sample by sample on the audio thread. That is 426 × 64 × 48,000 ≈ **1.3 GMAC/s at 7th order**, then RMS per point per block.
- **Cheaper equivalent (recommended):**
  1. Accumulate the SH covariance matrix R = Σ a aᵀ per block on the audio thread: C(C+1)/2 × B MAC, i.e. 2080 × 48,000 ≈ 0.1 GMAC/s at N=7. Optionally do it on a decimated (÷2…÷4) or band-filtered copy.
  2. Push R (64×64 floats = 16 KB) through a lock-free FIFO at 30–60 Hz.
  3. On the UI/message thread, compute power per direction p_k = y_kᵀ W R W y_k (W = max-rE weights). K=2000 points × 4096 × 30 fps ≈ 0.25 GMAC/s off the audio thread. K=500 is usually enough with bilinear upsampling in the shader.
- **Band-resolved maps:** accumulate R per octave (8 bands → 0.8 GMAC/s at 7th order on the audio thread). Better done on a decimated multirate filterbank, or on the UI thread from a ring buffer of SH samples (64 ch × 48 kHz × 4 B ≈ 12 MB/s, acceptable).
- **Rendering:** equirectangular or Hammer–Aitoff heatmap in WebView canvas/WebGL (the repo's UI stack), texture size about 256×128, colormap in the shader. Optional MUSIC/MVDR map modes (SPARTA powermap) for sharp peaks cost an eigen-decomposition of R per frame. 64×64 is fine at 30 fps on the UI thread with Eigen/LAPACK.

---

## 6. Licensing (AGPL-3.0 repo)

| Component | Licence | Use in AGPL-3.0 project | Conditions |
|---|---|---|---|
| **IEM Plug-in Suite** | **GPL-3.0-or-later** (file headers) | **Yes.** GPLv3 §13 explicitly permits combining or linking with AGPLv3 work. The combined work is conveyed with AGPL §13 (network) applying to the whole and the GPLv3 parts staying GPLv3. | Keep copyright and licence notices; mark modifications; provide source (already required by AGPL) |
| **SPARTA** | GPLv3 | Yes, same reasoning (check "or later" per file) | Same |
| **HO-DirAC** | Own licence terms | **Check before use** | — |
| **SAF core** (`saf_hoa`, `saf_sh`, `saf_vbap`, `saf_cdf4sap`, `saf_hrir`, `saf_reverb`, `saf_utilities`, `saf_sofa_reader`) | **ISC** (third-party pieces MIT/BSD/WOL, noted inline) | Yes | Keep the ISC notice |
| **SAF optional** `saf_tracker`, `saf_hades` | **GPLv2-or-later** (`saf_tracker` header says "version 2 … or any later version") | Yes, via the "or later" upgrade to GPLv3, then §13 | — |
| **SAF deps** | Accelerate (system), OpenBLAS (BSD-3), MKL (Intel Simplified Software Licence, redistribution OK but not FOSS), libmysofa (BSD-3) [UNVERIFIED per version], netCDF (BSD-like) [UNVERIFIED] | Prefer Accelerate on macOS and OpenBLAS or Eigen (MPL-2.0, compatible) on Windows | — |
| **ambiX** (Kronlachner) | GPL [UNVERIFIED version] | Check headers | — |
| **JUCE 8** | AGPLv3 / commercial; the repo elected AGPLv3 (project memory) | — | — |
| **VST3 SDK** | Now MIT (Steinberg, 2025) | Fine | — |
| **AAX SDK** | Proprietary, plus forum claims of a GPLv3 option from AAX 2.8 (unconfirmed) | Out of scope. If ever pursued, confirm the licence text in the SDK download. PACE signing is still required. | — |
| **t-design tables** | Point sets from Hardin & Sloane (low degrees) and, for higher degrees, numerically computed designs (Gräf & Potts / Womersley style) [UNVERIFIED provenance]. **SAF redistributes them inside an ISC-licensed file** (`saf_utility_loudspeaker_presets.c`, degrees 1–21, 30…124). | Copying SAF's tables under ISC is the cleanest provenance. Coordinates of mathematical point sets are arguably facts and not copyrightable in the US, though EU database right is a theoretical concern. Sloane's and Womersley's pages state no explicit licence. | Keep SAF's ISC notice. Alternatively generate designs ourselves (e.g. numerical optimisation) and verify the quadrature exactness in a unit test. |
| **Datasets** | See §3.5. CC BY for Arni, Motus, EigenScape and many OpenAIR items. **NC** for METU and 3D-MARCo. | Ship only CC BY / CC0 IRs as factory content, with attribution in the About box and docs | — |

Practical rule:
- **Reading and porting IEM/SPARTA algorithms into our AGPL code is allowed** with attribution.
- **Shipping the binary is fine** because the whole repo is AGPL, and source is public since 2026-08-03 (project memory).
- Avoid pulling in HO-DirAC or any NC-licensed data.

---

## 6b. Host test checklist (per release)

| Host / format | Orders | Steps | Pass |
|---|---|---|---|
| Reaper 7 VST3 | 1–7 | Track channels 4/9/16/25/36/49/64; insert; check the plugin's I/O pins and the in-plugin order readout; send plane-wave test file; G7 probe readout | Order detected = track order; no stereo fallback |
| Reaper 7 AU | 1–7 | Same | Note which counts AU offers (see §2.3 limits) |
| Nuendo/Cubase VST3 | 1–3 | Ambisonics 1/2/3OA tracks and buses; VST AmbiDecoder monitoring | Insertable on all three; correct ACN (G7 probe) |
| Logic AU | FOA | Quad project; import a 4-ch ambiX ping file (W,Y,Z,X impulses at t = 0,1,2,3 ms); insert plugin with a channel-ID readout | Readout order W,Y,Z,X, or document the remap |
| auval | — | `auval -v aufx <sub> <manu>` | PASS; list of advertised channel configs captured in the log |
| pluginval 10 | — | VST3 + AU | PASS (repo standard) |
| Standalone | — | Not useful for HOA (device channel counts); skip or test 4 ch | — |

## 7. Open questions / to verify in-host

1. AU HOA advertisement above 5th order: does any AU host (Reaper-AU, Max) request `HOA_ACN_SN3D|49/64` from a JUCE AU? The JUCE known-tag list stops at 36 channels. A JUCE patch, or the `{-1,-1}` wildcard route, may be needed.
2. Logic Quad-as-FOA channel order: confirm by ping test that a 4-ch ambiX file imported to a Quad track reaches the AU as buffer channels 0..3 = W,Y,Z,X. Logic re-orders 7.1 (project memory), so Quad must be verified too.
3. Whether Reaper 7.x (current) still sends "bottom-N-bit" arrangements for 4/9/16/25. Run the G10 harness against a real Reaper with a logging build.
4. Nuendo 15: is anything above 3rd order possible for third-party VST3 inserts on 4th-order buses?
5. Status of the dearVR line, Fiedler Spacelab ambisonic output order, and the Noise Makers product line in 2026.

---

## 8. Citations

Primary / source code
- JUCE 8.0.15 source (local `~/JUCE`): `modules/juce_audio_basics/native/juce_CoreAudioLayouts_mac.h` (HOA tag, orders 0..5 known-tags); `modules/juce_audio_plugin_client/juce_audio_plugin_client_AU_1.mm` (`maxChannelsToProbeFor` 8 in Logic / 64); `modules/juce_audio_processors_headless/format_types/juce_AU_Shared.h` (`maxNumChanToCheckFor = 16`); `modules/juce_audio_processors_headless/format_types/juce_VST3Common.h` (struct `Ambisonics`); `.../VST3_SDK/pluginterfaces/vst/vstspeaker.h` (kAmbi1st…7thOrderACN).
- JUCE forum, VST3 orders 4–7 in Reaper: https://forum.juce.com/t/ambisonics-4-5-6-7-broken-in-vst3-7-8-reaper-latest/56662
- JUCE forum, VST3 5th-order conversion bug (fix 0f80e1be): https://forum.juce.com/t/juce-develop-vst-3-7-8-unexpected-audiochannelset-for-high-order-ambisonics/57111
- JUCE forum, Logic wrong channel layouts: https://forum.juce.com/t/logic-pro-wrong-channel-layouts/50358
- IEM Plug-in Suite: https://plugins.iem.at/ ; https://github.com/tu-studio/IEMPluginSuite ; EnergyVisualizer source (426 points): https://github.com/tu-studio/IEMPluginSuite/tree/master/EnergyVisualizer
- SPARTA plug-in overview: https://leomccormack.github.io/sparta-site/docs/plugins/overview/ ; Pro Tools compatibility: https://leomccormack.github.io/sparta-site/docs/help/pro-tools ; Reaper: https://leomccormack.github.io/sparta-site/docs/help/reaper ; SPARTA repo: https://github.com/leomccormack/SPARTA
- Spatial Audio Framework (licence, modules, t-designs): https://github.com/leomccormack/Spatial_Audio_Framework ; LICENSE.md; `framework/include/saf.h`; `framework/modules/saf_utilities/saf_utility_loudspeaker_presets.c`
- Blue Ripple Sound O3A Core: https://www.blueripplesound.com/o3a_core ; O3A Manipulators: https://www.blueripplesound.com/o3a_manipulators ; O7A Reverb: https://www.blueripplesound.com/o7a_reverb ; O3A Reverb: https://www.blueripplesound.com/o3a_reverb ; Pro Tools HD note: https://blueripplesound.com/story/pro-tools-hd
- Audio Ease 360pan suite: https://www.audioease.com/360 ; Reaper manual: https://audioease.com/360/files/360pan-suite-3-Reaper-Manual-1.2.pdf
- Harpex: https://harpex.net/
- Zylia Ambisonics Converter: https://zylia.co/zylia-ambisonics-converter.html
- Eigenmike em64d datasheet: https://eigenmike.com/sites/default/files/documentation-2026-04/em64d_datasheet.pdf
- Waves B360: https://www.waves.com/plugins/b360-ambisonics-encoder
- Steinberg Nuendo ambisonics help: https://archive.steinberg.help/nuendo/v12/en/cubase_nuendo/topics/surround_sound/surround_sound_ambisonics_c.html ; Nuendo VR page: https://new.steinberg.net/nuendo/virtual-reality/
- Apple Logic QTA Spatial Playback: https://support.apple.com/guide/logicpro/apply-spatial-playback-processing-qta-files-lgcp72e87a73/mac ; Logic 11 release notes: https://support.apple.com/en-us/126835
- McKenzie, McCormack, Hold (2021), *Dataset of SRIRs in a Variable Acoustics Room for 6DoF Rendering and Analysis*, arXiv:2111.11882: https://arxiv.org/abs/2111.11882 (Table III usable bands; aliasing 3.3/5.1 kHz)

Secondary
- Steinberg forum, Nuendo pans limited to 3rd order: https://forums.steinberg.net/t/ambisonics-pans-are-still-limited-to-third-order/1028425
- Sound On Sound, Pro Tools 2023.6 (4th–7th order): https://www.soundonsound.com/news/pro-tools-20236-now-available
- Gareth Fry, Logic Pro surround and ambisonics: http://www.garethfry.co.uk/using-logic-pro-for-surround-sound-work-and-ambisonics
- SSA Plugins via KVR: https://www.kvraudio.com/news/ssa-plugins-announces-aax-release-of-ambisonics-plugins-and-sale-41642 ; retailer: https://pluginfox.com/collections/ssa-plugins
- Audio Brewers: https://audiobrewers.squarespace.com/plugins/p/ab-advanced-decoder ; ab Reverb: https://www.kvraudio.com/product/ab-reverb-by-audio-brewers ; ab Compressor/Limiter: https://rekkerd.org/audio-brewers-releases-ab-compressor-limiter-spatial-dynamics-processor/ ; ambisonics in DAWs: https://audiobrewers.squarespace.com/blog/moving-forward-with-ambisonics
- Noise Makers Ambi Bundle HD: https://www.kvraudio.com/news/noise-makers-releases-ambi-bundle-hd-v1-0---high-order-ambisonics-panning-limiting-and-rendering-39312 ; Ambi Limiter HD: https://www.kvraudio.com/product/ambi-limiter-hd-by-noise-makers
- Sound Particles SkyDust 3D (SOS review): https://www.soundonsound.com/reviews/sound-particles-skydust-3d
- Fiedler Spacelab: https://www.soundonsound.com/news/spacelab-3d-audio-plug-fiedler-audio
- Envelop for Live: https://github.com/EnvelopSound/EnvelopForLive
- Bitwig stereo-only (forum): https://www.kvraudio.com/forum/viewtopic.php?p=7269635
- Ableton tracks stereo-only (FLUX doc): https://doc.flux.audio/spat-revolution/Third_Party_AbletonLive.html
- Steinberg VST3 SDK MIT: https://heise.de/-10963451
- AAX open-source discussion: https://forum.juce.com/t/aax-open-source-release/44017

Datasets
- Arni SRIR (CC BY 4.0): https://doi.org/10.5281/zenodo.5720724
- Motus (CC BY 4.0): https://zenodo.org/records/4923187
- METU SPARG em32 (CC BY-NC-SA 4.0): https://zenodo.org/records/2635758
- TAU-SRIR DB: https://zenodo.org/record/6408611
- 3D-MARCo: https://zenodo.org/records/3477602
- EigenScape: https://zenodo.org/record/1284156
- OpenAIR: https://www.openair.hosted.york.ac.uk/
- ARTE: https://zenodo.org/records/3386569
- AMBISONIC-DML: https://neurips.cc/virtual/2025/123756

Background references (not re-fetched this session) [UNVERIFIED URLs]
- Nachbar, Zotter, Deleflie, Sontacchi (2011), *ambiX — A Suggested Ambisonics Format*, Ambisonics Symposium, Lexington.
- Zotter & Frank (2019), *Ambisonics: A Practical 3D Audio Theory…*, Springer (open access): https://link.springer.com/book/10.1007/978-3-030-17207-7 (max-rE, AllRAD, t-designs, rE/rV).
- Ivanic & Ruedenberg (1996/1998), rotation matrices for real spherical harmonics, J. Phys. Chem.
- Hardin & Sloane, spherical t-designs tables: http://neilsloane.com/sphdesigns/
- Womersley, efficient spherical designs: https://web.maths.unsw.edu.au/~rsw/Sphere/EffSphDes/
- Pulkki (2007), Directional Audio Coding (intensity / diffuseness), JAES.
