# O-simpleDrumMachine - Requirements

---
version: 1.0.0
plugin: O-simpleDrumMachine
created: 2026-11-18
lastUpdated: 2026-11-19
---

## Overview

**Target Milestone:** v1.0
**Total Requirements:** 24
**Coverage:** must: 17 | should: 6 | nice: 1

## Requirements

### Functional (FUNC)

| ID | Description | Priority | Status | Verified At |
|----|-------------|----------|--------|-------------|
| FUNC-01 | 16 pads triggered by MIDI notes 36–51 in MPC 4×4 order | must | complete | stage-2 |
| FUNC-02 | User sample loading per pad (drag-and-drop + file chooser) | must | complete | stage-3 |
| FUNC-03 | Synthesized factory kit loaded on instantiation (embedded binary data) | must | complete | stage-2 |
| FUNC-04 | One-shot playback; note-off ignored | must | complete | stage-2 |
| FUNC-05 | Pad samples + settings persist in plugin state and restore on reopen | must | complete | stage-2 |
| FUNC-06 | Restore with absent/corrupt embedded sample data and no original file marks the pad Missing (silent, no crash) | must | complete | stage-2 |
| FUNC-07 | Choke groups (Off / 1–4) | should | complete | stage-2 |

### DSP (DSP)

| ID | Description | Priority | Status | Verified At |
|----|-------------|----------|--------|-------------|
| DSP-01 | Per-pad Start offset (0–100% of sample length) | must | complete | stage-2 |
| DSP-02 | Per-pad Tune ±24 st via interpolated resampling | must | complete | stage-2 |
| DSP-03 | Per-pad AD amp envelope (Attack 0–100 ms, Decay 10 ms–5 s / Full) | must | complete | stage-2 |
| DSP-04 | Per-pad Level, Pan, Velocity Sensitivity | must | complete | stage-2 |
| DSP-05 | Per-pad SVF filter (Off/LP/HP, cutoff, resonance) | should | complete | stage-2 |
| DSP-06 | Per-pad Reverse playback | should | complete | stage-2 |

### UI (UI)

| ID | Description | Priority | Status | Verified At |
|----|-------------|----------|--------|-------------|
| UI-01 | 4×4 pad grid showing sample name + MIDI note; flashes on note-on | must | complete | stage-3 |
| UI-02 | Selected-pad waveform with draggable Start marker bound to the Start param | must | complete | stage-3 |
| UI-03 | AD envelope overlay drawn on the waveform | should | complete | stage-3 |
| UI-04 | Plain-language tooltip on every control (simple-family standard) | should | complete | stage-3 |
| UI-05 | Simple-family visual aesthetic | nice | complete | stage-3 |

### Performance (PERF)

| ID | Description | Priority | Status | Verified At |
|----|-------------|----------|--------|-------------|
| PERF-01 | Real-time safe audio processing (no allocations/locks in processBlock) | must | complete | stage-2 |
| PERF-02 | Sample decode + resample runs off the audio thread; atomic buffer swap | must | complete | stage-2 |

### Compatibility (COMPAT)

| ID | Description | Priority | Status | Verified At |
|----|-------------|----------|--------|-------------|
| COMPAT-01 | Passes pluginval strictness 10 (VST3 and AU) | must | complete | stage-1 |
| COMPAT-02 | auval passes as aumu instrument | must | complete | stage-4 |

### Quality (QUAL)

| ID | Description | Priority | Status | Verified At |
|----|-------------|----------|--------|-------------|
| QUAL-01 | No audio artifacts at normal parameter ranges | must | complete | stage-2 |
| QUAL-02 | Click-free retrigger and choke (~2–5 ms fade) | should | complete | stage-2 |

## Acceptance Criteria Details

### FUNC-01: MIDI pad triggering
- [x] Notes 36–51 each fire exactly one pad (36 = pad 1, bottom-left)
- [x] Notes outside 36–51 are ignored
- [x] Velocity reaches the pad's level stage

### FUNC-02: User sample loading
- [x] Dropping a WAV/AIFF/FLAC on a pad replaces that pad's sample — live-probe (h) pad 5 + well (3.2 verify 2026-11-21)
- [x] File chooser load works on the selected pad — async chooser → loadPadFromFile(selected), prefs round trip (3.2 verify 2026-11-21; native dialog = human check)
- [x] A sample at a different rate from the host plays at the correct pitch — H8 rate-conversion

### FUNC-03: Factory kit
- [x] A fresh instance makes sound on all 16 pads with no files on disk

### FUNC-04: One-shot playback
- [x] A short note-off does not truncate the sample

### FUNC-05: State persistence
- [x] Save/reopen in the DAW restores every pad's sample and all params

### FUNC-06: Missing file
- [x] Restoring a state whose embedded sample data is absent or corrupt *and* whose original path is gone shows the pad as Missing; audio stays silent and safe (harness: strip the `Sample` child and point `origPath` at a nonexistent file)
- [x] Restoring with a moved user file whose embedded data is intact still plays from the embedded copy

### DSP-01: Start offset
- [x] Start 50% begins playback at the sample's midpoint (render-harness check)
- [x] Changing Start while a voice plays affects only the next trigger

### DSP-02: Tune
- [x] +12 st doubles playback rate (halves length); −12 st halves it

### DSP-03: AD envelope
- [x] Decay 100 ms makes output −60 dB (or silent) by ~100 ms past the attack — H13 (2.2 verify 2026-11-20)
- [x] Decay "Full" plays the whole sample — H13 bit-identical

### DSP-04: Level / Pan / Vel Sens
- [x] Vel Sens 0% gives identical level at vel 1 and 127
- [x] Pan hard-left produces silence on the right channel

### PERF-01: Real-time safety
- [x] Alloc gate on processBlock reports zero allocations during triggers, loads, and chokes

### PERF-02: Off-thread loading
- [x] Loading a large file during playback causes no dropouts

### UI-01: Pad grid
- [x] Each pad shows its sample name and note number; incoming MIDI flashes the matching pad — state-check P13 + live-probe (a)(b) (3.2 verify 2026-11-21)

### UI-02: Start marker
- [x] Dragging the marker moves the Start param and vice versa (host automation updates the marker) — parameter half done at 3.1 verify 2026-11-21 (Start knob ↔ `padN_start` relay, binding probe pad 1/16); waveform marker drag + host-driven marker verified 3.2 (live-probe d, pad 1/16, 2026-11-21)

### COMPAT-01 / COMPAT-02
- [x] pluginval strictness 10 SUCCESS (VST3 + AU) — stage-1 verify 2026-11-19
- [x] `auval -v aumu <subtype> <mfr>` SUCCEEDED — `auval -v aumu OsDm OuDv` on the 1.0.0 build, stage-4 verify 2026-11-22

### QUAL-01: No artifacts
- [x] Full-range sweeps of all per-pad params produce no NaN/inf, clicks, or denormal spikes — H20 (3 rates, FTZ off, NaN/inf injection) + H19 click gate (2.2 verify 2026-11-20)

---

## Traceability

| Stage | Requirements Verified |
|-------|----------------------|
| stage-1 | COMPAT-01 |
| stage-2 | FUNC-01, 03–07, DSP-*, PERF-*, QUAL-* |
| stage-3 | FUNC-02, UI-* |
| stage-4 | COMPAT-02, all remaining |

## Out of Scope (v1.0)

| Feature | Reason | Future Version |
|---------|--------|----------------|
| Internal step sequencer | O-simpleBeatmaker covers it; this plugin teaches DAW-side sequencing | — |
| Multi-out (per-pad outputs) | Keep simple; stereo only | v1.1+ |
| End marker / loop points | Start-only by design choice | v1.1+ |
| Velocity layers / round-robin | Beyond simple-family scope | — |

---
*Generated from BRIEF.md on 2026-11-18*
*Schema: .planning/workflow/schemas/plugin-requirements.schema.json*
