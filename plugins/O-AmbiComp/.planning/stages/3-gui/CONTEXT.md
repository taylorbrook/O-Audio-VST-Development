# Stage 3: GUI - Context

## Discussion Summary

**Date:** 2026-12-10
**Participants:** User, Claude
**Mode:** manual (interactive, 4 questions)

Stage 3 replaces the temporary Stage 1 editor (`AmbiCompEditor`: generic editor + status line, 520 × 640) with the WebView UI, in three phases (ROADMAP.md → Stage 3): 3.1 layout and basic controls, 3.2 binding, meters and readouts, 3.3 localisation, tooltips and preset bar. The engine is at 0.4.0 and is not changed by this stage.

**No UI mockup exists yet.** `.planning/mockups/` is absent, and the stage-3 precondition (`v[N]-ui.html` + final `parameter-spec.md`) is not met. This discussion was held before the mockup on purpose: the four decisions below are the mockup's brief. The mockup (`/start O-AmbiComp` → option 3) must be finalised before the plan and execute phases.

## Requirements Confirmed

- **UI-01 (must):** compressor GR meter, limiter GR meter, sound-field level in and out. Source: the four atomics Stage 2 already writes (`meterLevelInDb`, `meterLevelOutDb`, `meterCompGrDb`, `meterLimGrDb`; level = √e at full order in dB, block peak; GR = block maximum in dB). Level scale is the `threshold` scale (0 dB = one full-scale plane wave).
- **UI-02 (should):** readout of the negotiated order and channel count (`currentOrder`, `currentNumChannels`), and the effective detector order when `detector_order` is clamped by the track order.
- **UI-03 (should):** Ouaricon naturalist house style (EB Garamond, paper ground); en / fr / zh-Hans passing check-i18n, the fr / zh lints and check-ui-labels.
- **Controls:** exactly the 19 parameters of ARCHITECTURE.md → Parameter Mapping. Four bools as toggles (`auto_gain`, `sc_listen`, `limiter_enabled`, `bypass`), three choices as combos (`detector_source`, `detector_mode`, `detector_order` with Auto at index 0), twelve continuous as knobs.
- **Displays:** transfer curve with a live level dot, and a scrolling history of field level with compressor and limiter reduction.
- **Tooltips:** include "Lookahead does not change latency" and the detector-order explanation (ROADMAP 3.3).
- **Preset bar** in Phase 3.3 (preset-manager module); factory presets themselves are Stage 4 (FUNC-08).

## Constraints Identified

- The mockup must not add a parameter. `parameter-spec.md` is generated at mockup finalisation and must match ARCHITECTURE.md → Parameter Mapping (IDs, ranges, skews, defaults); `parameter-spec-draft.md` is superseded.
- No DSP change in this stage: displays use only the four meter atomics and the order / channel / latency / sample-rate atomics. Per-order energy bars and the energy heatmap are out (they need new atomics or the covariance analyser).
- No Standalone target: `/show-standalone` does not apply; UI gates use the served-UI route.
- Windows: `withBackend(webview2)` + `withUserDataFolder()`. Explicit resource map (moved into `PluginEditor.cpp`, repo check-i18n rule 8).
- Continuous ranges use a skew factor, never a lambda range (invisible to the WebView slider frontend); readouts use `getScaledValue()`.
- `sc_hpf` and `sc_lpf` at 0 read "Off", not "0 Hz".
- Canvas text: `document.fonts.load()` then repaint; canvas colours mirrored in script (canvas cannot read `var()`).
- New i18n states are appended last; composed readouts (order / channels) use setLabel tokens + `data-i18n-vars`; content-sized boxes pinned at the widest language. Glossary entries for the ambisonic terms before parallel localisation.
- Preset load passes every relay through its default first: page hooks on transient values re-check after ~80 ms.
- The temporary editor's ping readout (host checks 2–6) is deleted with it. Host checks still open at that point must be run on the installed 0.4.0 build first, or the ping readout is kept behind a debug flag (question for the plan).
- Shared checkout on `main`: path-scoped commits; nothing under `plugins/O-Comp/` is edited (its UI is a reference only).

## Approach Decisions

| Decision | Choice | Rationale |
|----------|--------|-----------|
| Layout | Three sections side by side: Compressor \| Detector / sidechain \| Limiter; level meters at the outer edges, displays in a centre band; about 900 × 560 | User, 2026-12-10. The limiter and detector groups do not fit O-Comp's 620 × 420 frame; the three sections follow the signal chain |
| Displays | Transfer curve + GR history (O-Comp's two canvases) | User, 2026-12-10. No DSP change; the history shows compressor and limiter reduction in two inks |
| Meter and knob style | O-Comp LED columns and plain knobs | User, 2026-12-10. Same family as O-Comp and O-MultiBandCompressor; bar meters read a ceiling more precisely than a needle |
| Window | Fixed size | User, 2026-12-10. One `setSize` literal for the UI gates |
| Sequence | Mockup before research / plan | Claude default. Research and plan need the element list and geometry |
| Meter placement | Level in at the left edge, level out at the right edge; compressor GR inside the Compressor section, limiter GR inside the Limiter section, both top-down | Claude default. Each reduction sits beside the controls that cause it |
| Ceiling on the output meter | A marker at the `ceiling` value on the level-out meter | Claude default. Caveat for the tooltip / manual: the meter shows √e, the limiter bounds the per-order norm, so the bar can sit below the marker while the limiter works |
| Limiter off | Limiter section dimmed, controls still editable; limiter GR meter idle | Claude default. Opacity change is a contrast change: the dimmed state must still clear the contrast gate |
| SC Listen | Lit state on the toggle while on; tooltip states that the audition is not limited | Claude default. Stage 2 verify note |
| Order readout | One line in the header: order, channel count, and the effective detector order when clamped (e.g. "Order 3 · 16 ch · detector 3") | Claude default. UI-02 |
| Metering rate | 30 Hz timer push, rAF ballistics in the page | ROADMAP 3.2 |
| Bypass | Header toggle bound to `bypass` | Claude default. O-Comp convention |
| Language selector | House pattern (`uiLanguage` atomic already in the processor) | Claude default |

## Open Questions

For the mockup:

- Exact size (target 900 × 560) and the width split between the three sections; where `mix`, `output_gain` and `auto_gain` sit (Compressor section or an output strip).
- History canvas: time span, and whether level in and out are both drawn.

For the research phase:

- Which O-Comp UI code is reusable as-is (knob drawing, LED meter, value entry, canvases) and which shared modules it needs (preset-manager 1.1.1, eb-garamond, tooltip module); what in it is tied to O-Comp's parameter set.
- Transfer curve from parameters only: the floating floor `min(−60, T − k/2)` and `auto_gain` in the drawn curve; whether the live dot uses `meterLevelInDb` (full order) when the detector is Omni (W) or order-limited, where the two differ.
- Meter ranges: level −60…0 dB or wider (`kMeterFloorDb`); GR scale for the compressor (0…−24?) and limiter (0…−12?).
- Relay types for the three choices and the "Off" readout for the two sidechain filters.
- Fate of the ping readout if host checks 2–6 are still open at execute.
- Gate list for the stage (boot-all-uis, check-ui-labels state count, contrast, tooltip clamp, widest-language layout) and which are run headless without a Standalone.

## Next Phase

Ready for: UI mockup (`/start O-AmbiComp` → option 3), then research phase
