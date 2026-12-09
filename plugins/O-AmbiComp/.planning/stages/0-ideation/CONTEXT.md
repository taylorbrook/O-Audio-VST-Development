# Stage 0 (Ideation / Research & Planning) — CONTEXT

**Plugin:** O-AmbiComp
**Date:** 2026-12-08
**Outcome:** Stage 0 complete — ARCHITECTURE.md and ROADMAP.md produced. Next: `/implement O-AmbiComp` (Stage 1: `ambi-core` v1.0.0, then the plugin shell).

---

## What this plugin is

An ambisonic insert (AmbiX, orders 1–7, in == out) with a linked compressor and a lookahead true-peak limiter. The fidelity claim is testable: processing a rotated recording equals rotating the processed recording. It is the first plugin of the O-Ambi* suite and it brings the shared `ambi-core` module with it.

## Binding user decisions (2026-12-08, unchanged)

- Max order 7 (64 channels); in == out count in {4, 9, 16, 25, 36, 49, 64}, accepted by count; `quadraphonic()` is first order for Logic.
- Directional compression deferred to v1.1. No gate, multiband, external sidechain, AAX.
- `ambi-core` is built first and kept minimal: weights + field-energy detector, rotation matrices orders 1–7, bus-layout helper, rotation test harness. Not in v1: t-design builders, lock-free matrix handoff, covariance analyser.
- O-simpleAmbisonics is a reference and oracle only; never modified.
- Factory presets never set Makeup (`output_gain`).

---

## The six open questions, decided

1. **`detector_order` → explicit "Auto (track order)" at index 0, then 1…7 (8 entries), default Auto.** Numeric entries clamp to the track order. A plain 1–7 list makes "7" mean both "follow the track" and "limit to 7", and a preset saved as "3" on a third-order track would silently truncate the detector on a seventh-order track. Auto must be index 0 from v1 because inserting it later shifts stored indices.

2. **`lookahead` → fixed-maximum latency.** The plugin reports `Lmax = ceil(5 ms · fs)` (240 samples at 48 kHz) once in `prepareToPlay()`. The knob moves the limiter window inside that delay. The parameter is automatable, and a latency change mid-playback is host-inconsistent. Limiter on/off and bypass do not move latency either. Lookahead changes are click-free through two scalar gain chains that are crossfaded.

3. **Rotation orders 4–7 → the Ivanic–Ruedenberg recursion in double, generalised from `ShRotator.h`.** The recurrence is already order-generic; only the storage (83 elements) and loop bound were tied to order 3. New closed-form layout `blockOffset(l) = l(4l² − 1)/3 − 1`, 679 elements at order 7. Validated three ways: the float `ShRotator.h` oracle for blocks 1–3 (≤ 1e-6), re-encoding at the rotated direction with an independent SH evaluator (≤ 1e-12), and Python projection goldens built with the numerics scripts' `sh.py` and 240-point design (≤ 1e-8). A Stage 0 Python prototype already measures 1.9e-13 against re-encoding, 6.0e-15 orthogonality, 1.4e-15 composition, and 2.98 for the transposed negative control.

4. **True-peak detector → custom 4-phase polyphase interpolator, per channel before the energy sum, detector path only.** Per channel is mandatory: the detector is quadratic, so its base-rate samples are aliased and inter-sample values cannot be recovered from them. `juce::dsp::Oversampling` is not used (fractional 59.5-sample latency, heap overrun on oversized blocks, unneeded down-sampler). The prototype is a Kaiser-windowed 4th-band sinc of length 8D + 1, so phase 0 is a pure delay of exactly D samples and the delay is identical on every channel. D = 12 (24 taps per phase): under-read 0.12 dB against a 32× reference; 72 MAC per channel per sample. **Latency contribution: zero** — D is spent inside the lookahead window. CPU at 64 channels: about 4.6 k of the plugin's 6.7 k flops per sample, ≈ 0.32 GFLOP/s at 48 kHz in total, an estimated 1–3 % of a core.

5. **Mix / bypass alignment → one shared Q-channel delay line and one scalar gain.** Because every stage is a scalar gain, dry/wet, makeup, limiter and bypass collapse into `out = x_delayed · G_out` with one gain buffer for all channels. Inter-channel skew is impossible by construction (one ring, one index), the dry and wet paths are the same samples, and neutral settings and bypass give `G_out = 1.0f` exactly, so the null is bit-exact. No `DryWetMixer`. Own `bypass` parameter via `getBypassParameter()`, and `processBlockBypassed` runs the same delay.

6. **AU wrapper → facts re-read in JUCE 8.0.15 source; seven host checks for Stage 1.** Confirmed in source: channel-info probe stops at 16 channels and always includes the default; HOA tags stop at order 5; Logic probes 8 channels; the discrete-tag loop excludes the maximum count itself. Default bus `ambisonic(3)`, formats VST3 + AU. Stage 1 verifies: auval pass and advertised configurations; Logic offers the AU on a Quad track; Logic ping test puts W on buffer channel 0 (the DSP only needs that, since it depends on each channel's order, not its position within the order); Reaper VST3 at all seven counts without stereo fallback; Reaper channel-count change with the plugin loaded; Reaper AU offered counts; pluginval 10. Fallback defaults: order 1 if Logic hides the plugin, order 7 if Reaper falls back to stereo.

---

## Findings beyond the six questions

- **√e does not bound every unit-gain virtual microphone.** It bounds the order-N basic beam only. Measured on 7th-order diffuse material, relative to max √e: max-rE −4.7 dB, in-phase −0.3, cardioid +6.2, W +10.3. The architecture uses the **per-order norm `max_n √P_n`** as the limiter detector: rotation-invariant, bounds every SH channel and every beam with non-negative order weights (proved by a per-order Cauchy–Schwarz and a convex-combination step, and checked numerically), and free because the per-order powers are computed anyway. It replaces the brief's "√e plus per-channel sample-peak guard", whose per-channel maximum is not rotation-invariant and would fail DSP-01 whenever it binds. **Needs user confirmation**; the √e-only alternative is a one-line change with a narrower claim.
- **An unweighted SN3D energy sum is still rotation-invariant** (the deep-dive says otherwise in Part B §2.1). The missing (2n+1) weights break calibration, not invariance. So the N3D-scaling negative control cannot fail the rotation gate; it is assigned to the per-order-profile and calibration gates, and two controls were added (F5 unweighted detector, F6 √e-only limiter).
- **`compressor-unit` is not linkable here**: stereo-only buffers, own prefixed parameters, fixed knee, own lookahead. Its knee formula also differs from O-Comp's (slightly negative reduction in the lower half of the knee). O-AmbiComp ports O-Comp's law.
- **The limiter's alignment indices are load-bearing**: a first prototype with one extra lookahead of gain delay overshot the ceiling by 14–24 dB; the corrected algebra holds the 4× ceiling to 0.001 dB.

## Complexity and strategy

- **Tier 5 / DEEP**, executed as synthesis of the existing deep-dive.
- **Score 5.0** (capped; raw 10.0 = parameters 2.0 + 8 components + 0 features) → **phased**.
- Stage 1: Phase 1.1 `ambi-core` v1.0.0 with its own tests, Phase 1.2 plugin shell with final latency and bit-exact pass-through. Stage 2: 2.1 linked compressor + equivariance harness, 2.2 detector options, 2.3 true-peak limiter. Stage 3: three GUI phases after the mockup. Stage 4: presets, host matrix, sweep.
- **Highest risk:** host bus negotiation (untestable from source), then limiter alignment (prototyped).

## Constraints honoured

- JUCE 8.0.15 (classes verified in local source); `setLatencySamples()` in `prepareToPlay()`; no `IIR::Filter` (shared-coefficient TPT SVF instead); Nyquist clamp at 0.45·fs; no `Oversampling`, no `DryWetMixer`; own latency-compensated bypass; layouts by count, never by named set; skew factors only; FTZ/DAZ and no DC injection; no audio-thread allocation; `setCurrentAndTargetValue` instead of `SmoothedValue::reset()`.
- Stage 0 wrote only under `plugins/O-AmbiComp/.planning/`. No source code, no commits, no PLUGINS.md edit.
