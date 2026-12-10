# Stage 3: GUI - Research

**Date:** 2026-12-10
**Scope:** the six research questions in `CONTEXT.md`, plus what turned up while answering them.
**Method:** read of the O-AmbiComp 0.4.0 sources, O-Comp 1.11.4 and O-ParametricEQ (editor, page, tests), the gate scripts under `scripts/`, `modules/` and the pinned JUCE 8.0.15 source. `check-ui-canon` was run. No plugin code was written, no build and no host was run.

**Held before the mockup.** `CONTEXT.md` puts the mockup first; the user ran research first. Nothing below depends on the mockup's geometry, and section 9 lists what the mockup must now respect. The plan phase still needs `v[N]-ui.html` and `parameter-spec.md`.

Tags: **[src]** read in source this session, **[run]** tool run this session, **[calc]** arithmetic, **[inferred]** reasoned, not run.

---

## Summary

| # | Question | Answer |
|---|----------|--------|
| 1 | Reuse from O-Comp | The C++ editor shape and the page's i18n canon block, value entry, toggle and select binding port as they are. The knob is O-Comp's SVG vine arc (family B); it is tied to O-Comp by four hand-typed tables that this plugin should not copy. Meter transport and the peak hold should come from O-ParametricEQ, not O-Comp |
| 2 | Transfer curve and live dot | The floating floor does not appear in the static curve. The curve needs threshold, ratio, knee, makeup, auto makeup and mix. **The live dot cannot be placed correctly from `meterLevelInDb`** in the default RMS mode (3 dB off on a sine); it needs the envelope level, which the engine does not publish |
| 3 | Meter ranges | Level −60…+6 dB, compressor GR 0…24 dB, limiter GR 0…12 dB, numeric readouts unclamped. Mockup decision |
| 4 | Relays and "Off" | 12 `WebSliderRelay`, 4 `WebToggleButtonRelay`, 3 `WebComboBoxRelay`, IDs from `AmbiComp::kParams`. "Off" is O-Comp's two-span readout, extended to `sc_lpf` ≥ 20 kHz |
| 5 | Ping readout | Run host checks 2–6 on the installed 0.4.0 before execute. If they are still open, keep the Stage 1 editor behind a CMake option rather than a debug line in the page |
| 6 | Gates | Nine, all headless on the served-UI route. Four need files this plugin does not have yet (section 8) |

**Three findings that change the plan:**

- **F1. `meterLevelInDb` is not the full-order input level.** It is the peak of the detector feed. With a sidechain filter on, Omni (W), or a detector order below the track order, the "level in" meter reads the filtered or order-limited signal. PLAN-2 P19 and the processor header both say full order. Section 2.
- **F2. The 30 Hz timer misses most blocks.** The four atomics hold the last block only. At 48 kHz and 512 samples the timer sees 1 block in 3.1; at 64 samples, 1 in 25. A short limiter event is usually not shown. Section 3.
- **F3. The current editor's `setSize (kWidth, kHeight)` is invisible to the gates.** `readEditorSize` matches numeric literals only. Section 8.

F1 and F2 need small changes outside the page. Both leave the audio path untouched, but `CONTEXT.md` says "no DSP change in this stage", so they are the user's call (section 10).

---

## 1. What ports from O-Comp, and what does not

**C++ editor** (`plugins/O-Comp/Source/PluginEditor.{h,cpp}`, 588 lines) **[src]**. Ports as a shape:

- Member order relays → `webView` → attachments; attachments take three arguments (`parameter, relay, nullptr`).
- Windows: `withBackend (webview2)`, `withUserDataFolder` under `userApplicationDataDirectory/Ouaricon/WebView2/O-AmbiComp`, `areOptionsSupported` probe, native notice and download link when it fails.
- Ten preset native functions, `getUiLanguage` / `setUiLanguage`. `AmbiCompProcessor` already has `presetManager`, `uiLanguage`, `languageCode`, `languageIndex` in O-Comp's form.
- Explicit `getResource` ladder: 11 URLs (`/`, `/js/i18n.js`, two JUCE frontend files, `paper-bg.jpg`, `shell.png`, `/modules/preset-manager.js`, the EB Garamond stylesheet and three faces). `modules/ui/eb-garamond/snippets/getResource.cpp` has the font branches.
- `js/juce/index.js` in O-Comp is byte-identical to the JUCE 8.0.15 copy **[run]**; copy from JUCE.

With 19 parameters the relay and attachment members should be three arrays built by a loop over `AmbiComp::kParams` (type → relay class), not 38 named members. The table is already the single definition of the layout.

Two things to take from O-ParametricEQ instead **[src]**:

- **Meter transport:** `emitEventIfBrowserIsVisible (id, juce::var)` (`PluginEditor.cpp:843`) with change detection, and a `pageReady` native function that starts the timer (`:446`). O-Comp builds a script string for `evaluateJavascript` 30 times a second and had a comma-decimal locale bug in it (v1.11.3). The event route carries numbers as numbers. The page listens with `window.__JUCE__.backend.addEventListener`. The event is dropped only when the WebView's own visible flag is false, which this editor never sets.
- **Read-and-reset peaks:** `readAndResetOutputPeak` is `atomic.exchange` (`PluginProcessor.cpp:1043`). See F2.

**Page** (`index.html`, 2460 lines, one inline module) **[src]**:

| Part | Lines | Verdict |
|------|-------|---------|
| i18n canon block (`trLabel`, `setLabel`, `applyI18n`, `initI18n`) | 2151–2260 | Copy. Byte-checked by check-i18n [6] |
| Value entry (`scaledToNorm`, `attachValueEntry`, parsers) | 1364–1530 | Copy. Reads the live range from `state.properties` |
| Toggle and select binding | 1639–1733 | Copy the form (if / else around `setLabel`, never a ternary: check-i18n [13]) |
| Preset bar and dropdown | 1964–2090 | Copy; `PresetManager` from preset-manager 1.1.1 |
| Settings popover, hover-help switch | 2091–2337 | Copy; check-i18n [16] needs `#lang-select` with `#tips-toggle` or `#help-toggle` |
| Tooltip renderer `setupTooltips` | 2338– | Works, but is variant `357ecf2b`, shared with five other plugins; the canon is O-ReverseDelay's (`scripts/ui-canon.js`) **[run]**. Take the canon for a new page |
| Knob (`setupKnob`, `updateKnob`, vine animation) | 1250–1340, 1533–1637 | Port the drawing and the drag. Drop the tables (below) |
| LED meter `updateMeterDisplay` | 1835–1856 | Port. Hard-codes −60…0 and bottom-up; needs a range argument and a top-down mode for the two GR columns |
| Transfer curve | 1735–1814 | Rewrite (section 2): no dot, no makeup, reads `getNormalisedValue()` against typed ranges |
| Envelope / GR history | 1858–1945 | Port the ring buffer and the rAF loop; second ink for the limiter |

**Tied to O-Comp's parameter set:** `params` (min / max / format per ID), `knobConfigs` (element IDs), `paramDefaults` (hand-computed normalised defaults, already wrong for this plugin: threshold −20, ratio 2, release 100) and the transfer curve's `−60 + norm · 60` arithmetic. For 12 knobs, replace all four:

- readout from `state.getScaledValue()` for every knob, not only the skewed two; keep only a format function and a unit per ID;
- element IDs derived from `data-param`;
- defaults from one native function `getParamDefaults` (a map id → `getDefaultValue()`), because `state.properties` carries no default.

There is no shared knob module and no tooltip module in `modules/ui/` (only `eb-garamond`) **[src]**. Modules needed: `preset-manager` 1.1.1 and `ambi-core` (both already linked), `eb-garamond` 1.0.0 as a direct embed. `registry.yaml` `used_by` for `eb-garamond` needs an O-AmbiComp row (the list is known to lag: 3 rows today; add only this one, by hand, not with `regen-registry-used-by.sh`).

---

## 2. Transfer curve, live dot and F1

**Static curve [src: `GainComputer.h`, `AmbiCompEngine.cpp:333–341`].** For a detector level `x` in dB:

```
GR(x)  = gainReductionDb (x, T, s, k)          s = 1 − 1/R
M      = output_gain + (auto_gain ? −T · s · 0.5 : 0)
y(x)   = x + 20 log10 ((1 − mix) + mix · 10^((M − GR(x)) / 20))
```

- **The floating floor is not in the curve.** `detectorFloorDb = min (−60, T − k/2)` is at or below the knee's lower edge, where `GR` is already 0. It changes onset timing, not the static law **[inferred from the two formulas]**.
- **Auto makeup and Makeup shift the curve up**; with `mix` below 100 % the curve bends toward the diagonal. O-Comp draws none of the three. Drawing them is what makes the dot land on the curve.
- **The ceiling is a guide line, not a clamp on the curve.** The limiter bounds `max_n √P_n`; the axes are `√e`, a weighted mean of the `P_n` (`FieldEnergy.h:87`), so `√e ≤ max_n √P_n`. The output can sit below the line while the limiter works, never above it at the base rate **[inferred]**. Same caveat as the ceiling marker on the level-out meter.
- Parameter reads: `getScaledValue()` on the six slider states and the `auto_gain` toggle state. Redraw on their `valueChangedEvent`, not per frame.

**Live dot.** The compressor acts on the envelope `envDb`, which is not published. What is published as "level in" is this **[src]**:

- `AmbiCompEngine.cpp:521–522`: `peakIn` is the maximum of `e[i]`.
- `e` is filled at `:445–492` from `det` (the sidechain-filtered copy when a filter is on, `:430–434`) with the detector gains `d_n` (0 above the detector order, all 0 above W for Omni).
- The output meter at `:814–815` uses `kAllOrders` and the full track order.

So `meterLevelInDb` is the instantaneous peak of the **detector feed**, and equals the documented full-order input level only when both filters are off, the source is Field energy and the detector order is Auto or ≥ the track order. That is the default, which is why nothing looked wrong. No harness row checks the level meters (M-METER covers the two GR meters only).

As a dot position it is also wrong in the default mode: RMS level is `√ē` over 10 ms, the meter is the block peak of `√e`. On one plane-wave sine the two differ by 3.01 dB **[calc]**, so the dot would sit 3 dB right of the point the compressor is working at, and off the curve whenever attack or release is in flight.

**F1 options:**

| | Change | Effect |
|---|---|---|
| **A (recommended)** | Engine: `peakEnergyIn` from the raw input at full order when the detector feed differs from it (a filter on, Omni, detector order below track order, or a `d_n` ramp in flight); otherwise as now. Plus a fifth meter `envDb` at block end | "Level in" is what UI-01 and P19 say. Dot at `(envDb, y(envDb))` lies on the curve by construction. Audio bit-identical; one more `accumulateOrderPowers` + `fieldEnergy` pass in non-default detector settings only, the same cost as the output meter already paid every block. G-CPU to re-take with a filter on |
| B | No engine change. Label the left meter "Detector", place the dot by inverting the curve from `meterCompGrDb` | No code outside the page. The dot disappears when GR is 0; in / out meters are not comparable with a sidechain filter on; UI-01 "sound-field level in" is not met as written |
| C | No engine change, meter labelled "In" | Wrong reading in every non-default detector setting |

Under A, add one harness row: level-in meter against the stimulus level with `sc_hpf` at 2 kHz and with Omni (W), and a negative control that takes the detector feed.

---

## 3. Meters: transport, hold, ranges (F2)

**F2 [src + calc].** `runEngine` calls `engine.resetMeters()` at the top of every host block and stores four atomics at the end (`PluginProcessor.cpp:251, 271–276`). A 30 Hz timer reads whatever the last block left:

| Buffer at 48 kHz | Blocks per second | Share of blocks never read |
|---|---|---|
| 1024 | 46.9 | 36 % |
| 512 | 93.8 | 68 % |
| 128 | 375 | 92 % |
| 64 | 750 | 96 % |

For level bars this only adds jitter. For the limiter GR meter it hides the events the meter exists to show: a single intersample peak caught by the limiter lasts one lookahead window (1.5–5 ms) plus release, inside one or two blocks.

**Fix (recommended):** four more atomics in the processor adapter, written as a running maximum (`max` for levels and GR) in `runEngine`, and read by the editor with `exchange` to the idle value. The existing four stay as they are, because `tests/render-harness/main.cpp:304–307` and `gates_23.h:1310` read them as "the last block". No engine change. With one audio writer and one reader, a max that races the exchange can lose at most one block's value; a compare-exchange loop on the writer side removes even that. Then no page-side hold is needed beyond the ballistics.

**Transport:** one event `ambiMeters` at 30 Hz carrying `[levelIn, levelOut, compGr, limGr, env]` in tenths of a dB as integers (O-ParametricEQ's form; skips the send when nothing changed). A second event `ambiStatus` `{order, channels, latency, sampleRate}` sent on `pageReady` and when any of the four changes (they change only in `prepareToPlay`).

**Ballistics** in the page's rAF loop: instant attack, release by a fixed dB per second (levels 20 dB/s, GR 12 dB/s as a starting point), computed from the frame's time delta so 60 and 120 Hz displays agree. O-ParametricEQ gates this with `tests/meter-ballistics/ballistics.mjs`, which runs the page's own step function under node; port it.

**Ranges (for the mockup):**

- Level in and out: **−60…+6 dB**. 0 dB is one full-scale plane wave; several coherent sources exceed it, and that is the case the limiter is for. `kMeterFloorDb` (−120) is the idle value, drawn as an empty column. Ceiling marker on the out column from the `ceiling` slider state.
- Compressor GR: **0…24 dB**, top-down, 24 segments = 1 dB each. The law has no upper bound (`s · x`), so the numeric readout shows the unclamped value.
- Limiter GR: **0…12 dB**, top-down, 24 segments = 0.5 dB each. Idle and dimmed when `limiter_enabled` is off.
- History: 300 points at 30 Hz = 10 s (O-Comp's span). Draw level in (or the envelope under option A), compressor GR and limiter GR; level out is already on the right-hand column.
- Rulers beside a bordered column need the column's border box, or the marks drift linearly across the scale (O-Gain 1.9.4).

---

## 4. Relays, choices and "Off"

| Type | Count | Parameters | Relay | Page state |
|------|-------|-----------|-------|-----------|
| Float | 12 | threshold, ratio, attack_time, release_time, knee, output_gain, mix, sc_hpf, sc_lpf, ceiling, limiter_release, lookahead | `WebSliderRelay` | `getSliderState` |
| Bool | 4 | auto_gain, sc_listen, limiter_enabled, bypass | `WebToggleButtonRelay` | `getToggleState` |
| Choice | 3 | detector_source (2), detector_mode (2), detector_order (8) | `WebComboBoxRelay` | `getComboBoxState`, `getChoiceIndex` / `setChoiceIndex` |

- **Choice faces.** The house rule is byte-identity: a caption equal to the host's option string is exempt from translation, so the page and the automation lane agree (`RMS`, `Peak`, `Auto`, `1`…`7`). O-Comp's `sc_source` translates its two faces (Interne / Externe) and is the one sibling that goes the other way. Recommended: exempt `RMS`, `Peak`, `Auto` and the digits with `I18N_EXEMPT` rows; translate `Field energy` and `Omni (W)` as O-Comp does, since they are prose. Either way the selects are width-pinned at the widest language, never content-sized.
- **`detector_order` entries above the track order** stay selectable (the state must survive a move to a higher-order track). The header readout shows the clamp.
- **Effective detector order** needs no C++: `idx == 0 ? N : min (idx, N)` from the combo state and `ambiStatus.order`; Omni (W) overrides it. Composed through `setLabel (el, key, {tokens})` with a `data-i18n-vars` default in the markup (check-i18n [12]); compute the token values into plain variables first ([13]). Three keys: plain (`Order {n} · {q} ch`), clamped (adds `detector {d}`), not ambisonic (`order == −1`: the plugin only delays).
- **"Off":** O-Comp's two child spans (a number span the render path writes, a `[data-i18n]` Off span the language sweep owns; never `textContent` on the parent). O-Comp tests `value < 0.05`. Here `sc_lpf` is also off at ≥ 20 kHz (`EngineParams.h`), so the top of its travel must read Off as well. The value entry must accept "off" and 0.
- **Lambda ranges:** none; `kParams` uses skew factors, 0.3 on the two filters only.
- **Preset loads** send every relay its default and then the value. The only page reaction with a side effect here is the limiter section's dimming; it is a pure function of the toggle state, so no debounce is needed. Do not add hooks that act on a transient.
- **Dimming the limiter section** is an opacity change and therefore a contrast change: dim the graphics, keep the text ink, and include the dimmed state in the contrast run.

---

## 5. Canvases

- Colours mirrored in a script constant (canvas cannot read `var()`); `'EB Garamond'` first in every `ctx.font`.
- `document.fonts.load ("11px 'EB Garamond'").then (repaint)` for the transfer curve, which is drawn on parameter change only. The history canvas repaints every frame and picks the face up by itself.
- Canvas strings go through `trLabel (key, uiLanguage, vars)` and live in `I18N`; no gate sees them, so their contrast and their width in French are checked by hand (`ctx.measureText`).
- Device pixel ratio: O-Comp's canvases have a fixed backing store (`width="210" height="240"`) stretched by CSS and no `devicePixelRatio` handling **[src]**, so they are soft on a Retina display **[inferred]**. Size the backing store at `devicePixelRatio` and scale the context once.
- The dot is drawn on a second canvas layered over the curve, so 60 Hz dot motion does not redraw the grid and curve.

---

## 6. Ping readout

The Stage 1 editor is the only reader of `getPingArrival` / `resetPing`. Host checks 2–6 are still open, and checks 2 and 4 can change `kDefaultOrder`, which changes what the new header reads by default.

- **Recommended:** the user runs checks 2–6 on the installed 0.4.0 before `/plugin-execute`. Then the Stage 1 editor is deleted; the capture code in the processor stays until Stage 4's host matrix (COMPAT-03 uses the same ping file).
- **If still open at execute:** keep the Stage 1 editor as `Source/PingEditor.{h,cpp}` behind a CMake option (`OAMBICOMP_PING_EDITOR`, default OFF) that switches `createEditor()`. A debug line inside the page would have to pass label coverage, the composed-string rule and the geometry diff in three languages for a tool nobody ships.

---

## 7. Build and file layout

- `juce_add_binary_data (O-AmbiComp_UIResources …)` **after** `ouaricon_add_module (… preset-manager)` (the module copies `preset-manager.js` into the gitignored `Source/ui/public/modules/` at configure time), linked PRIVATE. Sources as O-Comp's list.
- `PluginProcessor.cpp` includes the editor only under `#if JUCE_WEB_BROWSER`; the harness and param-dump targets compile with it off. Keep that guard; the new editor includes `BinaryData.h`, which those targets do not have.
- `setSize` with **two numeric literals**, once (F3).
- Page as `index.html` + `js/i18n.js` + `js/app.js`. The canon import is `./i18n.js` from `js/app.js`; O-Comp's inline module needs the one allowed re-rooting. A separate `app.js` is also what `check-ui-canon` reads.
- `tests/windows-webview2-gate.sh` from O-ParametricEQ takes a plugin root and ports unchanged.
- Version: 0.5.0 at the first installed WebView build. No bus change, so Logic's AU I/O cache is not involved.

---

## 8. Gates

All run headless through `scripts/serve-ui.js`; none needs a Standalone.

| Gate | Command | Needs |
|------|---------|-------|
| check-i18n (16 assertions) | `node scripts/check-i18n.js --plugin O-AmbiComp` | `i18n.js` embedded and served in the same commit ([8]); it joins the repo-wide run the moment `Source/ui/public/index.html` exists |
| French and Chinese lints | `node scripts/i18n-fr-lint.js --plugin O-AmbiComp`, `i18n-zh-lint.js` | glossary rows first (below) |
| check-ui-labels | `node scripts/check-ui-labels.js --plugin O-AmbiComp` | literal `setSize` (F3); `tests/i18n-states.json`; a real seed |
| boot-all-uis | `node scripts/boot-all-uis.js --plugin O-AmbiComp --strict-tips` | no dead tip binding, no 404, no unknown native |
| measure-ui contrast | `node scripts/measure-ui.js --plugin O-AmbiComp --contrast` | blind to canvas text and to the paper JPG ground: sample pixels for those |
| check-ui-canon | `node scripts/check-ui-canon.js` | report only; currently "no UI root" **[run]** |
| Tooltip render | with the canon renderer: port of `plugins/O-ReverseDelay/tests/ui_tooltip_clamp_check.js`. (O-Comp's `ui_tip_render_check.js` belongs to its own renderer family and does not fit the canon) | hover help ON in the probe; `.knob-value` is that gate's knob census, so non-knob readouts (GR numbers, header line) get their own class |
| Meter ballistics | port of O-ParametricEQ `tests/meter-ballistics/` | the page's step function importable under node |
| Windows WebView2 | `tests/windows-webview2-gate.sh` | — |

Files the gates need that do not exist yet:

1. **`tests/ui-stub/generic-overrides.json`.** `.planning/params.tsv` seeds sliders with skew 1 and never seeds combos (every combo becomes `['1','2','3','4']`). Without overrides the two filters are measured on a linear range and `detector_order` with four entries instead of eight. Generate it from `kParams` (param-dump or a harness `--dump-params`, O-ParametricEQ's `gen-overrides.py`), with `combos {choices, def}`, the 0.3 skews and native fixtures (`getParamDefaults`, preset list).
2. **`tests/i18n-states.json`**, new states appended last: settings popover, preset dropdown, `auto_gain` on, `sc_listen` on, limiter off (dimmed), bypass on, and three `eval` states that call `window.__stubEmit ('ambiStatus', …)` for order 7 / 64 ch, a clamped detector order, and the not-ambisonic case. The widest header line is the clamped one in French.
3. **Glossary rows** in `scripts/i18n-fr-glossary.js` and `i18n-zh-glossary.js` before any parallel localisation. The French glossary has an ambisonics block from O-simpleAmbisonics (`order` → `ordre`, renderings marked assumed) and no row matching sidechain, detector, ceiling or lookahead **[run: grep]**. To add: field energy, omni / W, ceiling, lookahead, true peak, detector, sidechain; O-Comp's reviewed faces (`Détecteur / Sidechain`, `Écoute SC`, `SC PH`, `SC PB`) are the starting point.
4. **`tests/ui_binding_probe.js`** (bridge parity): the generic stub does not reject unknown native names, so it cannot prove a control is wired. A census of the 19 states plus the native-function names against `PluginEditor.cpp`.

Tooltips owed by `CONTEXT.md`: lookahead does not change latency; detector order and its clamp; SC Listen is not limited; the ceiling marker and the 4× true-peak definition (16× reads up to +0.446 dB over).

---

## 9. What the mockup must respect

- 19 controls, no more. 12 knobs, 4 toggles, 3 selects; plus four LED columns, two canvases, header readout, preset bar, gear (language + hover help).
- Level columns −60…+6, GR columns top-down 24 segments (section 3).
- Two-span "Off" readouts on both filter knobs.
- Selects width-pinned; the header line budgeted in French for the clamped form.
- No per-order bars, no heatmap.
- The left column is either "In" (option A) or "Detector" (option B): decide F1 before the mockup labels it.

---

## 10. Decisions for the user

1. **F1:** option A (engine publishes a true full-order level in and the envelope; audio unchanged, 0.4.x → meters only) or B (page only, left meter relabelled "Detector"). Recommended: A.
2. **F2:** four read-and-reset atomics in the processor adapter. Recommended: yes.
3. **Choice faces:** exempt `RMS` / `Peak` / `Auto` / digits, translate `Field energy` and `Omni (W)`. Recommended as stated.
4. **Ping readout:** run host checks 2–6 before execute, or keep the old editor behind `OAMBICOMP_PING_EDITOR`.

Not verified this session: everything tagged **[inferred]**; F1 was read in source, not measured with a stimulus; no page was rendered.
