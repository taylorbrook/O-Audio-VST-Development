# O-simpleDrumMachine - Parameter Specification (Draft)

> Draft extracted from BRIEF.md (2026-11-18). Ranges are the brief's starting proposals for Stage 0 to confirm.
> Full specification will be generated during UI mockup finalization (required before Stage 1).

## Parameters

### Per pad (×16, `N` = 1–16)

IDs are prefixed `padN_` (e.g. `pad1_start`, `pad16_choke`).

| Parameter | ID | Type | Range | Default | Unit | Description |
|-----------|----|------|-------|---------|------|-------------|
| Start | padN_start | Float | 0.0 - 100.0 | 0.0 | % | Playback start as % of sample length. Draggable waveform marker. |
| Tune | padN_tune | Float | -24.0 - 24.0 | 0.0 | st | Pitch by resampling (also changes length). |
| Level | padN_level | Float | -inf - +6.0 | 0.0 | dB | Pad gain. |
| Pan | padN_pan | Float | -100.0 - 100.0 | 0.0 | L/R | Stereo position (L100–R100). |
| Attack | padN_attack | Float | 0.0 - 100.0 | 0.0 | ms | Amp-envelope fade-in. |
| Decay | padN_decay | Float | 10 ms - 5 s, + "Full" at top | Full | ms | Amp-envelope fade-out; "Full" = no truncation. |
| Filter Type | padN_filter_type | Choice | Off / LP / HP | Off | - | Per-pad state-variable filter mode. |
| Cutoff | padN_cutoff | Float | 20.0 - 20000.0 (log) | 20000.0 | Hz | Filter cutoff (LP default 20 kHz; HP neutral is 20 Hz — Stage 0 decides handling). |
| Resonance | padN_reso | Float | 0.0 - 100.0 | 0.0 | % | Filter emphasis at cutoff. |
| Reverse | padN_reverse | Bool | Off/On | Off | - | Play sample backwards; Start measured from displayed start. |
| Velocity Sensitivity | padN_velsens | Float | 0.0 - 100.0 | 75.0 | % | How much velocity affects level (0% = always full). |
| Choke Group | padN_choke | Choice | Off / 1 / 2 / 3 / 4 | Off (factory hats = 1) | - | Pads in the same group cut each other off. |

### Master

| Parameter | ID | Type | Range | Default | Unit | Description |
|-----------|----|------|-------|---------|------|-------------|
| Master Level | master_level | Float | -inf - +6.0 | 0.0 | dB | Output gain. |

## Non-parameter state

- Per pad: sample source (file path + optional embedded data / factory ID), pad name, missing-file flag
- Selected pad index (UI)

## Parameter Count Summary

- **Per pad:** 12 (9 Float, 2 Choice, 1 Bool)
- **Total:** 12 × 16 + 1 = **193 automatable parameters**
- **Open for Stage 0:** Decay "Full" encoding; HP cutoff default; embed samples vs path-only; voice pool vs mono-retrigger per pad
