# O-AmbiComp - Creative Brief

## Overview

**Type:** Effect (ambisonic insert: compressor + true-peak limiter)
**Core Concept:** A dynamics processor for ambisonic recordings that compresses and limits the whole sound field without moving, smearing or collapsing the spatial image.
**Status:** 💡 Ideated
**Created:** 2026-12-08

## Vision

O-AmbiComp is the first plugin of a planned ambisonic effects suite (O-Ambi*: saturator, EQ/tremolo and reverb to follow). It sits as an insert on an AmbiX track (ACN channel order, SN3D normalisation) at any order from 1 to 7, with the same channel count in and out.

The fidelity claim is specific and testable: **processing a rotated recording gives the same result as rotating the processed recording.** The plugin achieves this by measuring level with a detector that does not change when the scene is rotated, and applying one shared gain to every channel. Existing ambisonic compressors detect on the W channel alone, which misses antiphase content and can misread diffuse sound by up to 10 dB.

Two processors in series:

1. **Compressor**: a linked gain driven by the total sound-field energy, with a sidechain high-pass and low-pass applied identically to every channel.
2. **True-peak limiter**: a lookahead limiter whose detector bounds the level of *any* virtual microphone pointed in *any* direction, so no decoded speaker feed or head orientation can exceed the ceiling. No current product offers this.

At neutral settings the output must null against the input.

Directional compression (compress only a chosen region of the sphere) is planned for v1.1, not v1.

## Parameters

Ranges follow O-Comp where a counterpart exists.

| Parameter | Range | Default | Description |
|-----------|-------|---------|-------------|
| Threshold | -60 to 0 dB | -18 dB | Compressor threshold on the sound-field level |
| Ratio | 1:1 to 20:1 | 3:1 | Compression ratio |
| Attack | 0.1 to 100 ms | 10 ms | Compressor attack |
| Release | 10 to 1000 ms | 120 ms | Compressor release |
| Knee | 0 to 20 dB | 6 dB | Soft-knee width |
| Makeup | -12 to +24 dB | 0 dB | Output gain after compression |
| Auto Makeup | off / on | off | Automatic makeup gain |
| Detector | Field energy / Omni (W) | Field energy | Field energy is the rotation-proof default; Omni (W) is offered for comparison with conventional tools |
| Detector Mode | RMS / Peak | RMS | Level measurement used by the compressor |
| SC HPF | 0 (off) to 2000 Hz | off | Sidechain high-pass, identical on every channel |
| SC LPF | 0 (off) to 20000 Hz | off | Sidechain low-pass, identical on every channel |
| SC Listen | off / on | off | Audition the filtered sidechain |
| Detector Order | 1 to 7 (capped at the track's order) | track order | "Effective order": limits which orders drive the detector, for recordings whose higher orders are noisy at low frequencies or aliased at high frequencies. Audio path is never truncated |
| Limiter On | off / on | on | Enables the true-peak limiter |
| Ceiling | -24 to 0 dB | -1 dB | Limiter ceiling for any decoded direction |
| Limiter Release | 10 to 1000 ms | 100 ms | Limiter release |
| Lookahead | 1.5 to 5 ms | 3 ms | Limiter lookahead (sets plugin latency) |
| Mix | 0 to 100 % | 100 % | Dry/wet for parallel compression, latency-aligned |
| Bypass | off / on | off | Latency-compensated bypass |

Parameter count: 19. Factory presets never set Makeup.

## UI Concept

**Layout:** Not yet designed. To be defined in the mockup phase.
**Visual Style:** Ouaricon naturalist house style (EB Garamond, paper ground), consistent with O-Comp.
**Key Elements:**
- Gain-reduction metering for compressor and limiter, and sound-field level in/out.
- A readout of the detected ambisonic order and channel count.
- A sound-field energy view (heatmap of where the energy is) is a candidate, not a v1 commitment; it needs the covariance analyser, which is outside the first `ambi-core`.

## Use Cases

- Controlling dynamics of a 3rd-order ZM-1 or Eigenmike field recording before decoding, without the image shifting as the gain changes.
- Mastering a 5th to 7th-order mix in Reaper with a guaranteed ceiling for every loudspeaker feed and every binaural head orientation.
- Parallel compression of an ambisonic ambience bed.
- First-order use in Logic on a Quad track.

## Inspirations

- O-Comp and O-MultiBandCompressor (house dynamics behaviour, parameter conventions, metering).
- IEM OmniCompressor and DirectionalCompressor (the reference free tools; W-only detection is the weakness to beat).
- Blue Ripple O3A Compressor (directivity-aware dynamics).

## Technical Notes

Research: `research/ambisonics-processing-effects-deep-dive.md` (Part S for decisions; Part B §2, §5, §7 for dynamics and limiting; Part C §2, §4, §5 for hosts, verification and CPU). Do not re-research these.

- **Detector:** `e = (1/Q) · Σ (2n+1) · x²` over all Q = (N+1)² SN3D channels. The (2n+1) per-order weights are mandatory in SN3D. It reads s² for a single plane wave.
- **Gain:** one scalar gain applied to all channels. Sidechain filters, lookahead delay, oversampling filters and parameter smoothing are identical on every channel.
- **Limiter:** √e bounds every unit-gain virtual microphone (Cauchy–Schwarz). Detector oversampled 4×, lookahead 1.5 to 5 ms, plus a per-channel sample-peak guard for fixed-point export.
- **Bus layout:** accept any in == out channel count in {4, 9, 16, 25, 36, 49, 64}, by count rather than by JUCE's ambisonic-order detection (Reaper VST3 is broken above 3rd order otherwise). Accept `quadraphonic()` as first order for Logic. The JUCE 8.0.15 AU wrapper facts (advertises up to 5th order, probes up to 16 channels, 8 in Logic) were read from source and are untested in a host.
- **Shared module `ambi-core` (new, minimal first version), built with this plugin:**
  - SN3D/N3D per-order weights and the field-energy detector
  - rotation matrices for orders 1 to 7
  - the bus-layout helper
  - the rotation test harness
  
  Not in the first version: t-design matrix builders, lock-free matrix handoff, covariance analyser (added when the directional mode, saturator and reverb need them).
- **Existing code to use as reference and test oracle, without modifying the verified plugin:** `plugins/O-simpleAmbisonics/Source/dsp/ShRotator.h` (Ivanic–Ruedenberg rotation, 3rd order, validated), `ShEncoder.h` (3rd-order encoder), `TripleBuffer.h`. Existing gain-computer DSP: `modules/effects/compressor-unit` (v1.4.1) and O-Comp.
- **Verification gates:** rotation test with off-axis directions (0/90/180/270° hide errors), direction preservation, per-order energy profile, zero inter-channel latency skew, neutral-settings null. Failure checks that the gates must catch: a per-channel compressor, a channel swap, N3D scaling, a one-sample skew on one channel.
- **Precision:** matrices designed in double. FTZ/DAZ for denormals; never inject anti-denormal DC into the channels.
- **CPU:** linked dynamics are trivial even at 64 channels; the cost is the 4× oversampled detector and the per-channel lookahead delay.

## Out of Scope (v1)

- Directional compression (v1.1; needs t-design matrix builders in `ambi-core`).
- Gate and transient shaper.
- Multiband.
- External sidechain input.
- AAX / Pro Tools.

## Next Steps

- [ ] Plan architecture (`/plan O-AmbiComp`)
- [ ] Create UI mockup (`/start O-AmbiComp` → option 3)
- [ ] Start implementation (`/implement O-AmbiComp`)
