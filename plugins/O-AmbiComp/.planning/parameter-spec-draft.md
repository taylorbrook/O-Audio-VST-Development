> **SUPERSEDED 2026-12-10** by [parameter-spec.md](parameter-spec.md) (generated at mockup v1 finalisation from `kParams`); this draft is kept for history only.

# O-AmbiComp — Parameter Specification (DRAFT)

---
version: 0.1.0-draft
plugin: O-AmbiComp
created: 2026-12-08
source: BRIEF.md parameter table
status: draft (full parameter-spec.md required before Stage 1 — produced by mockup finalization)
---

> **DRAFT** — extracted from BRIEF.md for Stage 0 complexity/architecture planning.
> Ranges follow O-Comp where a counterpart exists (same IDs, ranges and skews) and are
> starting proposals to be validated by Stage 0. Continuous ranges use a skew FACTOR,
> never a lambda NormalisableRange (invisible to the WebView slider frontend).

## Compressor

| Param | ID | Type | Range | Default | Unit | Notes |
|-------|----|------|-------|---------|------|-------|
| Threshold | `threshold` | float | -60 to 0 (step 0.1) | -18 | dB | Threshold on the sound-field level √e (0 dB = a single full-scale plane wave). |
| Ratio | `ratio` | float | 1 to 20 (step 0.1) | 3 | :1 | Compression ratio. |
| Attack | `attack_time` | float | 0.1 to 100 (step 0.1) | 10 | ms | Compressor attack. |
| Release | `release_time` | float | 10 to 1000 (step 1) | 120 | ms | Compressor release. |
| Knee | `knee` | float | 0 to 20 (step 0.1) | 6 | dB | Soft-knee width. |
| Makeup | `output_gain` | float | -12 to +24 (step 0.1) | 0 | dB | Output gain after compression, same gain on every channel. Factory presets never set it. |
| Auto Makeup | `auto_gain` | bool | Off / On | Off | — | Automatic makeup gain. |
| Mix | `mix` | float | 0 to 100 | 100 | % | Dry/wet for parallel compression; dry path latency-aligned on every channel. |

## Detector / sidechain

| Param | ID | Type | Range | Default | Unit | Notes |
|-------|----|------|-------|---------|------|-------|
| Detector | `detector_source` | choice | Field energy / Omni (W) | Field energy | — | Field energy: e = (1/Q)·Σ(2n+1)·x² over all SN3D channels (rotation-proof). Omni (W): conventional W-only detection, for comparison. |
| Detector Mode | `detector_mode` | choice | RMS / Peak | RMS | — | Level measurement feeding the gain computer. |
| Detector Order | `detector_order` | choice | 1 / 2 / 3 / 4 / 5 / 6 / 7 | 7 (= track order) | — | Highest order that drives the detector, capped at the track's order. Audio path is never truncated. Stage 0 to decide: "Auto = track order" as an explicit choice vs clamping. |
| SC HPF | `sc_hpf` | float | 0 (off) to 2000 (step 0.1, skew 0.3) | 0 | Hz | Sidechain high-pass, identical coefficients on every channel. Nyquist-clamped. |
| SC LPF | `sc_lpf` | float | 0 (off) to 20000 (step 0.1, skew 0.3) | 0 | Hz | Sidechain low-pass, identical coefficients on every channel. Nyquist clamp, not a 20 kHz ceiling. |
| SC Listen | `sc_listen` | bool | Off / On | Off | — | Audition the filtered sidechain (all channels, same filter). |

## Limiter

| Param | ID | Type | Range | Default | Unit | Notes |
|-------|----|------|-------|---------|------|-------|
| Limiter On | `limiter_enabled` | bool | Off / On | On | — | Enables the true-peak limiter after the compressor. |
| Ceiling | `ceiling` | float | -24 to 0 (step 0.1) | -1 | dB | Ceiling for any unit-gain virtual microphone in any direction (√e bound), 4× oversampled detector. |
| Limiter Release | `limiter_release` | float | 10 to 1000 (step 1) | 100 | ms | Limiter release. |
| Lookahead | `lookahead` | float | 1.5 to 5 (step 0.1) | 3 | ms | Limiter lookahead. Sets reported latency; Stage 0 to decide fixed-maximum latency vs latency change on edit. |

## Global

| Param | ID | Type | Range | Default | Unit | Notes |
|-------|----|------|-------|---------|------|-------|
| Bypass | `bypass` | bool | Off / On | Off | — | Latency-compensated bypass; output must null against the delayed input. |

**Parameter count:** 19

## Not parameters (derived from the host)

- Ambisonic order and channel count: taken from the negotiated bus layout (4/9/16/25/36/49/64 channels, in == out; Quad = first order). Shown as a readout.

## Next Steps

- [ ] Complete UI mockup workflow (/start → option 3)
- [ ] Finalize design and generate full parameter-spec.md
- [ ] Validate consistency between draft and final spec
