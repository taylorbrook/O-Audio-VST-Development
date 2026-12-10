# O-AmbiComp — Parameter Specification

---
version: 1.0.0
plugin: O-AmbiComp
created: 2026-12-10
source: Source/AmbiCompParamIds.h (kParams), cross-read with .planning/params.tsv (param dump of the built processor)
generated_by: UI mockup finalisation, v1 (user approval 2026-12-10)
supersedes: parameter-spec-draft.md
status: final
---

**CRITICAL CONTRACT:** this specification is immutable during implementation. It restates the 19 rows of
`AmbiComp::kParams`; the code is the definition, and this file must diff clean against the processor's param dump.

## Total Parameter Count

**Total:** 19 parameters (12 float, 4 bool, 3 choice) = 12 knobs, 4 toggles, 3 selects.

## Parameters

Rows are in `kParams` order (the order `createParameterLayout()` adds them, and the order of the param dump).

| ID | Name | Type | Min | Max | Step | Skew | Default | Unit | Choices | UI control | Section |
|----|------|------|-----|-----|------|------|---------|------|---------|------------|---------|
| `threshold` | Threshold | float | -60 | 0 | 0.1 | 1 | -18 | dB |  | knob | Compressor |
| `ratio` | Ratio | float | 1 | 20 | 0.1 | 1 | 3 | :1 |  | knob | Compressor |
| `attack_time` | Attack | float | 0.1 | 100 | 0.1 | 1 | 10 | ms |  | knob | Compressor |
| `release_time` | Release | float | 10 | 1000 | 1 | 1 | 120 | ms |  | knob | Compressor |
| `knee` | Knee | float | 0 | 20 | 0.1 | 1 | 6 | dB |  | knob | Compressor |
| `output_gain` | Makeup | float | -12 | 24 | 0.1 | 1 | 0 | dB |  | knob | Compressor |
| `auto_gain` | Auto Makeup | bool | 0 | 1 | 1 | 1 | Off |  |  | toggle | Compressor |
| `mix` | Mix | float | 0 | 100 | 0.1 | 1 | 100 | % |  | knob | Compressor |
| `detector_source` | Detector | choice | 0 | 1 | 1 | 1 | Field energy |  | Field energy, Omni (W) | select | Detector / Sidechain |
| `detector_mode` | Detector Mode | choice | 0 | 1 | 1 | 1 | RMS |  | RMS, Peak | select | Detector / Sidechain |
| `detector_order` | Detector Order | choice | 0 | 7 | 1 | 1 | Auto |  | Auto, 1, 2, 3, 4, 5, 6, 7 | select | Detector / Sidechain |
| `sc_hpf` | SC HPF | float | 0 | 2000 | 0.1 | 0.3 | 0 | Hz |  | knob | Detector / Sidechain |
| `sc_lpf` | SC LPF | float | 0 | 20000 | 0.1 | 0.3 | 0 | Hz |  | knob | Detector / Sidechain |
| `sc_listen` | SC Listen | bool | 0 | 1 | 1 | 1 | Off |  |  | toggle | Detector / Sidechain |
| `limiter_enabled` | Limiter On | bool | 0 | 1 | 1 | 1 | On |  |  | toggle | Limiter |
| `ceiling` | Ceiling | float | -24 | 0 | 0.1 | 1 | -1 | dB |  | knob | Limiter |
| `limiter_release` | Limiter Release | float | 10 | 1000 | 1 | 1 | 100 | ms |  | knob | Limiter |
| `lookahead` | Lookahead | float | 1.5 | 5 | 0.1 | 1 | 3 | ms |  | knob | Limiter |
| `bypass` | Bypass | bool | 0 | 1 | 1 | 1 | Off |  |  | toggle | Header |

## Reading the table

- **Min / Max / Step / Skew** are the four `ParamDef` fields as written in `kParams`. For a float they are the
  `NormalisableRange<float> (min, max, step, skew)`: a skew **factor**, never a lambda range. For a bool
  (0 / 1 / 1 / 1) and a choice (0 / last index / 1 / 1) they are the table's filler values and carry no range.
- **Default**: a float's engineering value; a bool's host text (`Off` = 0, `On` = 1); a choice's string
  (all three choices default to index 0).
- **Unit** is the host label; an empty cell is no unit.
- **Choices** are the exact host strings in index order, separated by a comma and a space.
- **Section** is where the control sits in mockup v1 (`mockups/v1-ui.yaml`); `Header` is the header bar.

## Notes

- `sc_hpf`: 0 is off. `sc_lpf`: 0 or the top of its range is off (`ScFilterBank.h`). Both readouts show "Off" there.
- `detector_order`: index 0 is Auto (the track order); a choice above the track order is clamped to it.
- The ambisonic order and the channel count are not parameters and are never state: they come from the bus.
- Every parameter is automatable. Parameter ID version hint: 1 (`kParamVersionHint`).
- Relays in Stage 3: float -> `WebSliderRelay` (12), bool -> `WebToggleButtonRelay` (4), choice -> `WebComboBoxRelay` (3).
- No parameter is added, renamed or re-ranged by the UI mockup.
