# O-AmbiComp - Requirements

---
version: 1.0.0
plugin: O-AmbiComp
created: 2026-12-08
lastUpdated: 2026-12-11
---

## Overview

**Target Milestone:** v1.0
**Total Requirements:** 24
**Coverage:** must: 16 | should: 7 | nice: 1

## Requirements

### Functional (FUNC)

| ID | Description | Priority | Status | Verified At |
|----|-------------|----------|--------|-------------|
| FUNC-01 | Insert effect on an AmbiX (ACN/SN3D) stream with identical channel count in and out, orders 1–7 (4/9/16/25/36/49/64 channels) | must | complete | stage-1 |
| FUNC-02 | Linked compressor: one gain applied to every channel (threshold, ratio, attack, release, knee, makeup, auto makeup) | must | complete | stage-2 |
| FUNC-03 | True-peak limiter after the compressor with ceiling, release and lookahead | must | complete | stage-2 |
| FUNC-04 | Sidechain HPF/LPF and sidechain listen | should | complete | stage-2 |
| FUNC-05 | Detector choice: Field energy (default) or Omni (W); RMS or Peak | should | complete | stage-2 |
| FUNC-06 | Detector Order ("effective order") limits which orders drive the detector without truncating the audio path | should | complete | stage-2 |
| FUNC-07 | Latency-aligned dry/wet mix and latency-compensated bypass | should | complete | stage-2 |
| FUNC-08 | Factory presets (none set Makeup) | nice | complete | stage-4 |

### DSP (DSP)

| ID | Description | Priority | Status | Verified At |
|----|-------------|----------|--------|-------------|
| DSP-01 | Rotation equivariance: process(rotate(x)) equals rotate(process(x)) | must | complete | stage-2 |
| DSP-02 | Field-energy detector e = (1/Q)·Σ(2n+1)·x² with correct SN3D per-order weights | must | complete | stage-2 |
| DSP-03 | Limiter ceiling bounds every unit-gain virtual microphone in every direction | must | complete | stage-2 |
| DSP-04 | Identical latency, filters, smoothing and oversampling on every channel | must | complete | stage-2 |
| DSP-05 | Spatial image preserved: direction and spread of sources unchanged by gain reduction | must | complete | stage-2 |
| DSP-06 | Neutral settings null against the (latency-delayed) input | must | complete | stage-2 |
| DSP-07 | Shared module `ambi-core` (weights + detector, rotation matrices orders 1–7, bus-layout helper, rotation test harness) built with the plugin and registered in modules/registry.yaml | must | complete | stage-1 |

### UI (UI)

| ID | Description | Priority | Status | Verified At |
|----|-------------|----------|--------|-------------|
| UI-01 | Gain-reduction metering for compressor and limiter, plus sound-field level in/out | must | complete | stage-3 |
| UI-02 | Readout of detected ambisonic order and channel count | should | complete | stage-3 |
| UI-03 | Ouaricon house style; en/fr/zh-Hans localisation passing the lint gates | should | complete | stage-3 |

### Performance (PERF)

| ID | Description | Priority | Status | Verified At |
|----|-------------|----------|--------|-------------|
| PERF-01 | Real-time safe audio processing (no allocations in processBlock) | must | complete | stage-2 |
| PERF-02 | 64-channel operation at 48 kHz within a small fraction of one core | should | complete | stage-2 |

### Compatibility (COMPAT)

| ID | Description | Priority | Status | Verified At |
|----|-------------|----------|--------|-------------|
| COMPAT-01 | Passes pluginval validation (VST3 and AU) | must | complete | stage-1 |
| COMPAT-02 | Bus layouts accepted by channel count (any of 4…64, in == out); Quad accepted as first order | must | complete | stage-1 |
| COMPAT-03 | Loads on a 64-channel Reaper track (VST3) at orders 1–7; first order on a Logic Quad track (AU) | must | complete | stage-4 |

### Quality (QUAL)

| ID | Description | Priority | Status | Verified At |
|----|-------------|----------|--------|-------------|
| QUAL-01 | No audio artifacts at normal parameter ranges (clicks, zipper noise, NaN) | must | complete | stage-2 |

## Acceptance Criteria Details

### FUNC-01: Ambisonic insert, orders 1–7

**Acceptance Criteria:**
- [x] Plugin instantiates and processes at 4, 9, 16, 25, 36, 49 and 64 channels with in == out
- [x] Reported order matches the channel count

### FUNC-02: Linked compressor

**Acceptance Criteria:**
- [x] The gain applied at each sample is bit-identical across all channels
- [x] Static curve matches threshold/ratio/knee within 0.1 dB for an encoded plane-wave sine

### FUNC-03: True-peak limiter

**Acceptance Criteria:**
- [x] With the limiter on, output √e never exceeds the ceiling (within 0.1 dB) on plane-wave, multi-source and diffuse test signals
- [x] Reported latency equals the maximum lookahead (5 ms, `ceil(0.005 · fs)` samples), does not change with the lookahead setting, and is identical on every channel

### DSP-01: Rotation equivariance

**Acceptance Criteria:**
- [x] ‖T(Rx) − R·T(x)‖ / ‖T(x)‖ below the gate threshold (starting point 1e-5, to be set in Stage 0) for random rotations with a fixed seed, at orders 1, 3, 5 and 7
- [x] Test set includes off-axis directions (e.g. 30° azimuth / 20° elevation), not only 0/90/180/270°
- [x] Failure checks FAIL the gate: per-channel compressor, channel swap, N3D scaling, one-sample skew on one channel

### DSP-02: Field-energy detector

**Acceptance Criteria:**
- [x] A single plane wave of amplitude s from any direction reads e = s² (within float tolerance) at every order
- [x] Detector value is unchanged by rotation of the input

### DSP-03: Limiter bound

**Acceptance Criteria:**
- [x] For a dense set of virtual-microphone directions (≥ 240 points), no unit-gain beam of the output exceeds the ceiling
- [x] An antiphase test signal that reads zero on W is still limited

### DSP-04: Identical processing on every channel

**Acceptance Criteria:**
- [x] Impulse on each channel in turn emerges at the same sample index
- [x] Sidechain filter coefficients are shared, not per-channel

### DSP-05: Spatial image preserved

**Acceptance Criteria:**
- [x] Energy-vector direction error below the gate threshold (starting point 1°) under heavy gain reduction
- [x] Per-order energy profile of the output equals the input's, scaled by the applied gain

### DSP-06: Neutral null

**Acceptance Criteria:**
- [x] Ratio 1:1, limiter off, makeup 0 dB, mix 100 %: output minus delayed input is digital silence

### DSP-07: ambi-core module

**Acceptance Criteria:**
- [x] Rotation matrices at order 3 agree with O-simpleAmbisonics ShRotator.h (used as oracle, not modified)
- [x] Rotation matrices at orders 1–7 are orthogonal and agree with re-encoding at the rotated direction
- [x] Module registered in modules/registry.yaml with O-AmbiComp in used_by

### PERF-01: Real-time safety

**Acceptance Criteria:**
- [x] Allocation gate reports zero allocations in processBlock at 64 channels

### COMPAT-01: pluginval

**Acceptance Criteria:**
- [x] pluginval strictness 10 passes for VST3 and AU

### COMPAT-02: Bus layouts

**Acceptance Criteria:**
- [x] isBusesLayoutSupported accepts discrete/ambisonic layouts of 4, 9, 16, 25, 36, 49, 64 channels with in == out, and quadraphonic
- [x] Mismatched in/out counts and non-square counts are rejected

### COMPAT-03: Hosts

**Acceptance Criteria:**
- [x] Reaper: VST3 processes correctly at orders 1–7 (channel ping test confirms order)
- [x] Logic: AU loads on a Quad track; channel order confirmed with a ping test

### QUAL-01: No artifacts

**Acceptance Criteria:**
- [x] Click gate and NaN gate pass per channel under parameter automation
- [x] auval passes

---

## Traceability

| Stage | Requirements Verified |
|-------|----------------------|
| stage-1 | FUNC-01, COMPAT-01, COMPAT-02, DSP-07 (moved forward 2026-12-08) |
| stage-2 | FUNC-02…07, DSP-01…06, PERF-*, QUAL-01 |
| stage-3 | UI-* |
| stage-4 | FUNC-08, COMPAT-03, all remaining |

## Out of Scope (v1.0)

| Feature | Reason | Future Version |
|---------|--------|----------------|
| Directional compression | Needs t-design matrix builders in ambi-core | v1.1 |
| Gate, transient shaper | Whole-scene gate cuts ambience; keep v1 small | v1.x |
| Multiband | Separate plugin-sized scope | later |
| External sidechain input | Bus-layout complexity on ambisonic tracks | later |
| Sound-field energy view | Needs covariance analyser in ambi-core | v1.1+ |
| AAX / Pro Tools | No AAX builds in this repo | — |

---
*Generated from BRIEF.md on 2026-12-08*
*Schema: .planning/workflow/schemas/plugin-requirements.schema.json*
