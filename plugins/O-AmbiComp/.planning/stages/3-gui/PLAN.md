---
title: "O-AmbiComp Stage 3 (GUI) — Execution Plan"
created: 2026-12-10
juce_version: "8.0.15"
summary: "Four phases, four commits, strictly serial, one installed build at the end. Phase 3.0 (T1–T4, 0.4.1): UI mockup with a user approval stop and the final parameter-spec.md; engine publishes a true full-order level in and the envelope level (F1 option A, audio bit-identical); read-and-reset meter atomics in the processor adapter (F2). Phase 3.1 (T5–T9, 0.5.0): Stage 1 editor kept as PingEditor behind OAMBICOMP_PING_EDITOR, glossary rows, page skeleton in three languages, WebView editor with relay arrays over kParams, gate fixtures. Phase 3.2 (T10–T15, 0.6.0): knob / toggle / select binding, meter transport and ballistics, LED columns, transfer curve with live dot, history, header readout. Phase 3.3 (T16–T20, 0.7.0): tooltips, preset bar, settings popover, full gate sweep, install, auval + pluginval 10."
stages: [3]
agents: [ui-design, ui-finalization, dsp, gui, build-gate-runner]
---

# O-AmbiComp — Stage 3 Execution Plan (GUI)

## Goal

O-AmbiComp 0.7.0 replaces the temporary Stage 1 editor with the WebView UI: three sections (Compressor | Detector / sidechain | Limiter), the 19 parameters of the contract and no more, four LED meter columns, a transfer curve with a live dot, a 10 s history, an order / channel readout, preset bar, and en / fr / zh-Hans passing every UI gate.

1. Every one of the 19 parameters is bound in both directions; host automation and preset loads move every control; readouts show scaled values (ROADMAP 3.1, 3.2).
2. "Level in" is the full-order sound-field level in every detector setting, and no limiter event shorter than a timer period is lost between the audio thread and the page (UI-01; F1, F2).
3. The live dot lies on the drawn transfer curve, because both use the envelope level and the engine's own gain law.
4. The header shows the negotiated order, the channel count and the effective detector order when clamped (UI-02).
5. House style and three languages pass check-i18n, both lints, check-ui-labels, contrast and the tooltip clamp gate at the widest language (UI-03).
6. The audio path is bit-identical to 0.4.0: the 669 Stage 2 harness rows pass unchanged and the nine fault controls still fail.

Requirements closed here: UI-01, UI-02, UI-03.

Out of scope: factory presets (FUNC-08, Stage 4); host matrix (COMPAT-03, Stage 4); host checks 2–6 and the Stage 2 listening checklist (user, on the installed 0.4.0 until T20 replaces it); per-order bars and the energy heatmap; a resizable window; the Quad remap. No parameter is added, renamed or re-ranged. ARCHITECTURE.md and ROADMAP.md are checksummed contracts and are not edited.

---

## Inputs (required reading for the executor)

| File | Purpose |
|---|---|
| `stages/3-gui/CONTEXT.md` | Requirements, constraints and the layout / style decisions. Binding, except "no DSP change" and "mockup before plan", which P1–P3 below replace. |
| `stages/3-gui/RESEARCH.md` | Authoritative for the port list (§1), curve law (§2), meter transport and ranges (§3), relay table and "Off" (§4), canvases (§5), build layout (§7), gate list and the four missing gate files (§8), mockup constraints (§9). Read whole. |
| `research/ARCHITECTURE.md` (**not edited**) | → Parameter Mapping (the 19 rows). |
| `Source/AmbiCompParamIds.h` (`kParams`), `Source/dsp/EngineParams.h` (`Meters`, `kMeterFloorDb`, filter off thresholds), `Source/dsp/GainComputer.h` | The single parameter table; the gain law the page's curve must reproduce. |
| `Source/dsp/AmbiCompEngine.cpp:422–526, 814–825`, `Source/PluginProcessor.cpp:244–277` | Detector feed, the two meter accumulators, `runEngine`. |
| `plugins/O-Comp/Source/PluginEditor.{h,cpp}`, `Source/ui/public/index.html` **at HEAD** (`git show HEAD:…`) | Editor shape and the page parts RESEARCH §1 marks "Copy" / "Port". Read-only. |
| `plugins/O-ParametricEQ/Source/PluginEditor.cpp:446, 843`, `PluginProcessor.cpp:1043`, `tests/meter-ballistics/`, `tests/ui-stub/gen-overrides.py`, `tests/windows-webview2-gate.sh` at HEAD | `pageReady`, `emitEventIfBrowserIsVisible`, read-and-reset, the gates to port. Read-only. |
| `plugins/O-ReverseDelay/Source/ui/public` tooltip renderer (canon, `scripts/ui-canon.js`), `tests/ui_tooltip_clamp_check.js` at HEAD | Tooltip canon and its gate. Read-only. |
| `modules/ui/eb-garamond/` (`snippets/getResource.cpp`), `modules/…/preset-manager` 1.1.1 | Font embed, preset bar. Not edited. |
| `scripts/{check-i18n,i18n-fr-lint,i18n-zh-lint,check-ui-labels,boot-all-uis,measure-ui,check-ui-canon,serve-ui}.js`, `scripts/i18n-{fr,zh}-glossary.js` | The gates. Only the two glossaries are edited (added rows). |
| `~/JUCE` (8.0.15 pin) `modules/juce_gui_extra/misc/juce_WebBrowserComponent.h`, `native/javascript/index.js` | WebView API as pinned; `js/juce/index.js` is copied from here. |

---

## Plan-phase decisions

**User decisions (2026-12-10):**

- **P1 Mockup inside the plan.** The plan is written before the mockup. T1 produces it and stops for the user's approval; no page or editor task starts before that. Geometry in this plan is by reference to the approved mockup, never a number of its own, except the two `setSize` literals, which are copied from it.
- **P2 F1 option A.** The engine publishes (a) `levelInDb` = peak of √e of the **raw input at full track order, every d_n = 1**, and (b) a fifth meter `envDb` = the level the gain computer reads, at the end of the block. Audio is bit-identical. This replaces CONTEXT's "no DSP change in this stage" for the meter path only.
- **P3 F2 yes.** Read-and-reset meter atomics in the processor adapter. The four existing last-block atomics stay as they are (the harness reads them).
- **P4 Ping readout.** The Stage 1 editor is kept as `Source/PingEditor.{h,cpp}` behind the CMake option `OAMBICOMP_PING_EDITOR` (default OFF). Execute is not blocked on host checks 2–6. `getPingArrival` / `resetPing` in the processor stay until Stage 4.

**Claude defaults (not asked; say so if any should change before execute):**

- **P5 Choice faces.** `RMS`, `Peak`, `Auto` and the digits `1`…`7` are byte-identical to the host strings and get `I18N_EXEMPT` rows; `Field energy` and `Omni (W)` are translated (RESEARCH §4 recommendation). Selects are width-pinned at the widest language.
- **P6 Localisation is not a late pass.** `check-i18n` covers the plugin from the first commit that contains `Source/ui/public/index.html`. Glossary rows go in first (T6); every string is added in en / fr / zh-Hans in the task that adds it; `check-i18n` and both lints pass at **every** commit from 0.5.0 on. Phase 3.3 holds what is left: tooltips, preset bar, settings popover, width budgets.
- **P7 Versions and commits.** 0.4.1 (meters) / 0.5.0 / 0.6.0 / 0.7.0, one commit per phase, each only after that phase's gates pass (Stage 2 precedent; RESEARCH §7 named 0.5.0 for the first installed WebView build, which under one install at the end is 0.7.0). Only 0.7.0 is installed: the installed 0.4.0 stays in place for the user's open host checks and listening checklist until T20. No bus change, so no Logic AU I/O cache concern. No tag.
- **P8 Meter pass order (F1).** When the detector feed differs from the raw full-order input, the engine runs the meter pass **first** (`accumulateOrderPowers (in, ambiOrder)` + `fieldEnergy (kAllOrders)` into the existing `pnRows` / `energy` scratch, take the peak), then the detector pass overwrites the scratch. No new buffer, no allocation, and the pass reads `in` before the delay can overwrite it when `in` aliases `out`. "Differs" = a sidechain filter on, source Omni (W), detector order below the track order, any `d_n` ≠ 1 or a `d_n` ramp in flight. Otherwise the existing single pass serves both, as now.
- **P9 `envDb` meter** is the last value of the block (a plain store, not a maximum): the dot shows where the compressor is, not where it peaked. Idle value `kMeterFloorDb`; the page hides the dot at idle.
- **P10 Read-and-reset form (F2).** Five atomics in the adapter: running maximum of level in, level out, compressor GR and limiter GR, written with a compare-exchange loop; `envDb` as a plain store. One reader function `readAndResetUiMeters()` exchanges the four maxima to their idle values. Message thread only.
- **P11 Meter transport.** One event `ambiMeters` at 30 Hz: `[levelIn, levelOut, compGr, limGr, env]` as integer tenths of a dB, skipped when unchanged. One event `ambiStatus` `{order, channels, latency, sampleRate}` on `pageReady` and on change. Timer started by the `pageReady` native function. Numbers travel as numbers: no script string, no `evaluateJavascript`.
- **P12 Page layout.** `index.html` + `js/i18n.js` + `js/app.js` + `js/meters.js` (ballistics step function and LED mapping, no DOM access at module top level, importable under node) + `js/curve.js` (the transfer law, same rule). Canon import `./i18n.js` from `js/app.js`.
- **P13 Relays** are three arrays built by one loop over `AmbiComp::kParams` (type → relay class), 12 + 4 + 3, attachments likewise with three arguments. No named per-parameter member.
- **P14 Knob tables.** O-Comp's four hand-typed tables are not copied: readout from `getScaledValue()` with a format function and unit per ID; element IDs from `data-param`; defaults from one native function `getParamDefaults`.
- **P15 Meter ranges and ballistics** as RESEARCH §3: level −60…+6 dB; compressor GR 0…24 dB top-down, 24 segments; limiter GR 0…12 dB top-down, 24 segments; numeric readouts unclamped; release 20 dB/s (levels) and 12 dB/s (GR) from the frame time delta. The mockup may change segment counts; the ranges are fixed here.
- **P16 Curve law gate.** The page's `curve.js` is checked against numbers dumped from `GainComputer.h` by the harness, so "the dot lies on the curve" does not rest on a hand port.
- **P17 `eb-garamond` `used_by`**: one O-AmbiComp row added by hand to `modules/registry.yaml`; `regen-registry-used-by.sh` is not run.

---

## Tasks

Roles: **D** = ui-design / ui-finalization agents (through the ui-mockup skill), **S** = dsp-agent (no Bash), **G** = gui-agent, **R** = runner (builds, gates, controls, commits). `$S` = session scratch directory for logs.

### Phase 3.0 — Mockup and meter sources (0.4.1)

T1 and T2–T4 are independent of each other; T2–T4 may run while the mockup is with the user.

**T1. [ ] UI mockup and `parameter-spec.md` (D, user STOP)**
- Brief: CONTEXT.md → Approach Decisions and Open Questions; RESEARCH §9; P5, P15. About 900 × 560, fixed. 12 knobs, 4 toggles, 3 selects, four LED columns ("In" left edge, "Out" right edge with a ceiling marker, compressor GR and limiter GR inside their sections, top-down), transfer-curve and history canvases in a centre band, header readout line, preset bar, gear (language + hover help). Two-span "Off" readouts on `sc_hpf` and `sc_lpf`. Header line budgeted for the clamped form in French. The mockup decides: exact size, width split, where `mix` / `output_gain` / `auto_gain` sit, history inks.
- Files (new): `.planning/mockups/v[N]-ui.yaml`, `v[N]-ui-test.html`, then at finalisation `v[N]-ui.html`, `.planning/parameter-spec.md`.
- Checks (R): control census of the mockup = the 19 IDs of `kParams`, no more, no fewer; `parameter-spec.md` rows (ID, type, range, skew, default, choices) equal the param-dump of the built 0.4.0 processor, diffed by script, not by eye; `parameter-spec-draft.md` marked superseded; `contract_checksums.parameter_spec` in STATUS.md updated.
- **STOP:** the user approves the mockup version. A requested control beyond the 19 is a STOP back to discuss, not an edit.
- Depends on: none.

**T2. [ ] Engine: full-order level in and envelope meter (S)**
- `Meters` gains `envDb`; `levelInDb` documented as full order. Engine per P8, P9. Fault flag **F10** under `OAMBICOMP_TEST_FAULTS`: the level-in meter takes the detector feed (the 0.4.0 behaviour).
- Files (modify): `Source/dsp/EngineParams.h`, `Source/dsp/AmbiCompEngine.{h,cpp}`. Header comment in `PluginProcessor.h:126` corrected.
- Depends on: none.

**T3. [ ] Adapter: read-and-reset meter atomics (S)**
- P10. `runEngine` writes the five after `engine.getMeters()`; the four last-block stores are untouched. `prepareToPlay` sets the idle values.
- Files (modify): `Source/PluginProcessor.{h,cpp}`.
- Depends on: T2.

**T4. [ ] Harness rows, controls, commit 0.4.1 (R; S writes the rows)**
- New rows in `tests/render-harness/gates_30.h` (header-split pattern):
  - **M-LEVEL** (engine tier), orders 3 and 7: level-in meter against the stimulus's full-order √e peak, ≤ 0.1 dB, in four detector settings: default, `sc_hpf` 2 kHz, Omni (W), detector order 1. Each non-default row first computes the detector-feed level and requires it to sit ≥ 6 dB from the full-order level, or the row is reported VACUOUS and counts as a failure (a single plane wave reads the same through W: use a stimulus whose W partly cancels, and a tone below the filter corner).
  - **M-ENV** (engine tier): `envDb` at block end against the reference envelope of `ref_models.h`, ≤ 0.05 dB, Peak and RMS modes, steady state and mid-release; steady sine in RMS mode reads level − 3.01 dB ± 0.1.
  - **M-HOLD** (processor tier): one block with a limiter event, then 20 quiet blocks; the last-block atomic reads idle, `readAndResetUiMeters()` returns the event, a second call returns idle.
  - **F10** control: M-LEVEL's three non-default settings fail at both orders, the default rows pass.
- Gates: the 669 existing rows pass with unchanged names and values (G-NULL and the idle-limiter null are the bit-identity proof); controls F1–F9 fail 112 / 204 / 83 / 132 / 7 / 6 / 50 / 1 / 5 rows, 0 unexpected; G-RT 0 allocations; **G-CPU re-taken alone, screen unlocked** (variant 0 has the filters on, so it now pays the extra pass): limit 5 %, 0.4.0 read 2.458 %.
- Files: `tests/render-harness/gates_30.h` (new), `main.cpp`, `CMakeLists.txt` (harness), `CMakeLists.txt` (`VERSION 0.4.1`).
- **STOP:** any of the 669 rows changes value; G-CPU above 5 %.
- Commit: `feat: O-AmbiComp 0.4.1 - …`. Not installed.
- Depends on: T2, T3.

### Phase 3.1 — Layout and basic controls (0.5.0)

Starts only after the T1 approval.

**T5. [ ] Stage 1 editor → `PingEditor` (G)**
- Rename the class to `AmbiCompPingEditor`, move to `Source/PingEditor.{h,cpp}` unchanged in behaviour. CMake `option (OAMBICOMP_PING_EDITOR … OFF)`: ON adds the source and the definition `OAMBICOMP_PING_EDITOR=1`; `createEditor()` switches on it inside the existing `#if JUCE_WEB_BROWSER` guard.
- Check (R): the ON configuration compiles and links once (scratch build tree, or flip the cache option in `build/`, build, flip back and rebuild, confirming with `CMakeCache.txt` that the tree is left OFF).
- Files: `Source/PingEditor.{h,cpp}` (new, from the old editor), `Source/PluginProcessor.cpp`, `CMakeLists.txt`.
- Depends on: T4.

**T6. [ ] Glossary rows (G)**
- `scripts/i18n-fr-glossary.js`, `scripts/i18n-zh-glossary.js`: field energy, omni / W, ceiling, lookahead, true peak, detector, sidechain, limiter, knee, makeup. French starts from O-Comp's reviewed faces (`Détecteur / Sidechain`, `Écoute SC`, `SC PH`, `SC PB`) and the O-simpleAmbisonics ambisonics block. Added rows only; both lints re-run repo-wide afterwards to show no other plugin's result moved.
- Depends on: T1.

**T7. [ ] Page skeleton (G)**
- `Source/ui/public/index.html` from the approved `v[N]-ui.html`; `js/i18n.js` (three languages, every key the page shows, P5 exempt rows); `js/app.js` with the i18n canon block copied byte-exact from O-Comp HEAD lines 2151–2260 and the canon import; `js/juce/index.js` copied from the JUCE pin; `paper-bg.jpg`, `shell.png`; empty `js/meters.js`, `js/curve.js` exports. Controls render and are inert in this task.
- Canvas colours mirrored in one script constant; `'EB Garamond'` first in every `ctx.font`.
- Depends on: T1, T6.

**T8. [ ] WebView editor and CMake (G)**
- `Source/PluginEditor.{h,cpp}` rewritten: relay arrays (P13) → `webView` → attachments; `setSize` with the mockup's two numeric literals, once; Windows `withBackend (webview2)` + `withUserDataFolder` (`…/Ouaricon/WebView2/O-AmbiComp`), `areOptionsSupported` probe and native notice; explicit `getResource` ladder in `PluginEditor.cpp` (root, `js/*.js`, two JUCE frontend files, images, `/modules/preset-manager.js`, EB Garamond stylesheet and faces from the module snippet); native functions: the ten preset functions, `getUiLanguage`, `setUiLanguage`, `getParamDefaults`, `pageReady`.
- `CMakeLists.txt`: `juce_add_binary_data (O-AmbiComp_UIResources …)` **after** `ouaricon_add_module (… preset-manager)`, linked PRIVATE; `eb-garamond` embed; `VERSION 0.5.0`; the Stage 1 comment block removed. `PluginProcessor.cpp` keeps the `#if JUCE_WEB_BROWSER` guard (harness and param-dump have no `BinaryData.h`).
- Depends on: T5, T7.

**T9. [ ] Gate fixtures, phase gates, commit 0.5.0 (R; G writes the files)**
- `tests/ui-stub/gen-overrides.py` + `generic-overrides.json` generated from the param-dump: 0.3 skews, `combos {choices, def}` (8 entries for `detector_order`), native fixtures (`getParamDefaults`, preset list).
- `tests/ui_binding_probe.js`: census of the 19 page states by type and ID, and of every native-function name the page calls, against `PluginEditor.cpp` and `kParams`. Negative control: one relay ID misspelt in a scratch copy fails it.
- `tests/i18n-states.json` with the base state (more states appended last in later tasks).
- Gates: build VST3 + AU (not installed); harness still 669 + T4 rows; `check-i18n --plugin O-AmbiComp` 16/16 and the repo-wide run unchanged for the other plugins; fr and zh lints; `boot-all-uis --plugin O-AmbiComp --strict-tips` (no 404, no unknown native); binding probe 19/19; `check-ui-labels` at the base state; `tests/windows-webview2-gate.sh` (ported unchanged); `check-ui-canon` report recorded.
- ROADMAP 3.1 criteria: editor opens at the mockup size (headless capture beside the mockup in `$S`, compared by the runner); every control renders; census = 19.
- Commit: `feat: O-AmbiComp 0.5.0 - …`. The gitignored `Source/ui/public/modules/*.js` is not committed.
- Depends on: T8.

### Phase 3.2 — Binding, meters, readouts (0.6.0)

**T10. [ ] Knobs (G)**
- Drawing and drag ported from O-Comp (SVG vine arc, family B) without its tables (P14). Value entry copied (`scaledToNorm`, `attachValueEntry`, parsers; live range from `state.properties`). Double-click reset from `getParamDefaults`. Two-span "Off" on `sc_hpf` (below its off threshold) and `sc_lpf` (also at ≥ 20 kHz); thresholds read from `EngineParams.h`, not retyped from O-Comp; value entry accepts "off" and 0. A capture-phase `pointerdown` blur so an open value entry commits when another dial is pressed.
- Depends on: T9.

**T11. [ ] Toggles and selects (G)**
- Four toggles (`getToggleState`), three selects (`getComboBoxState`), if / else around `setLabel`, never a ternary. Limiter section dimmed when `limiter_enabled` is off: graphics dimmed, text ink kept, controls editable; a pure function of the toggle state (no debounce, nothing that acts on a transient during preset load). SC Listen lit while on. `detector_order` entries above the track order stay selectable.
- States appended to `tests/i18n-states.json`: `auto_gain` on, `sc_listen` on, limiter off, bypass on.
- Depends on: T9.

**T12. [ ] Meter and status transport, C++ (G)**
- P11. Timer at 30 Hz started by `pageReady`, stopped in the destructor; `readAndResetUiMeters()` each tick; change detection on the integer tenths; `ambiStatus` from the order / channel / latency / sample-rate atomics.
- Files: `Source/PluginEditor.{h,cpp}`.
- Depends on: T9 (and T3).

**T13. [ ] LED columns and ballistics (G)**
- `js/meters.js`: `stepBallistics (state, target, dtSeconds, ratePerSecond)` (instant attack, linear-in-dB release) and the LED mapping with a range argument and a top-down mode. Four columns per P15; `kMeterFloorDb` draws an empty column; ceiling marker on "Out" from the `ceiling` slider state; rulers positioned from the column's border box; limiter GR idle and dimmed with the section. Numeric GR readouts get their own class (not `.knob-value`, which is the tooltip gate's knob census).
- `tests/meter-ballistics/ballistics.mjs` ported from O-ParametricEQ: 60 Hz and 120 Hz frame trains decay to within 0.1 dB of each other; attack is one frame. Negative control: a per-frame constant instead of the time delta fails the 60 / 120 comparison.
- Depends on: T12.

**T14. [ ] Transfer curve, live dot, history (G; R for the dump)**
- `js/curve.js`: `gainReductionDb (x, T, s, k)` and `outDb (x, p)` exactly as RESEARCH §2 (`s = 1 − 1/R`, `M = output_gain + (auto_gain ? −T·s·0.5 : 0)`, `mix` blend). Curve canvas redrawn on `valueChangedEvent` of the six slider states and `auto_gain` only; `document.fonts.load ("11px 'EB Garamond'")` then repaint; ceiling drawn as a guide line. Dot on a second layered canvas at `(env, outDb (env))` from `ambiMeters`, hidden at idle. Both canvases sized at `devicePixelRatio`, context scaled once.
- History: 300 points at 30 Hz, ring buffer and rAF loop ported; envelope level, compressor GR and limiter GR in separate inks. Canvas strings through `trLabel` and present in `I18N`.
- **G-CURVE:** harness `--dump-curve` writes `GR(x)` from `GainComputer.h` on a grid (x −80…+6 dB; T, R, k at range ends and three interior points; R = 1 included) as JSON; `tests/curve-law/curve.mjs` requires `curve.js` within 0.01 dB on every point. Negative control: knee term removed in a scratch copy fails.
- Files: `js/curve.js`, `js/app.js`, `tests/curve-law/curve.mjs` (new), `tests/render-harness/main.cpp` (`--dump-curve`).
- Depends on: T10 (slider states), T12.

**T15. [ ] Header readout, phase gates, commit 0.6.0 (G, R)**
- One header line from `ambiStatus` and the `detector_order` / `detector_source` states: effective detector order `idx == 0 ? N : min (idx, N)`, Omni (W) overrides. Three keys through `setLabel (el, key, {tokens})` with `data-i18n-vars` defaults in the markup; token values computed into plain variables first: plain, clamped, not ambisonic (`order == −1`).
- Three `eval` states appended last to `tests/i18n-states.json` (`window.__stubEmit ('ambiStatus', …)`): order 7 / 64 ch, clamped detector order, not ambisonic. Box pinned at the widest language (the clamped form in French).
- Gates: everything of T9 again; binding probe extended to drive each of the 19 states from the stub and read the control back (both directions), and to assert each readout equals `getScaledValue()` formatted; meter ballistics; G-CURVE; `check-ui-labels` across all states (state-count pin bumped); a stub probe that emits an `ambiMeters` frame and reads the four columns and the dot position back.
- Commit: `feat: O-AmbiComp 0.6.0 - …`.
- Depends on: T10–T14.

### Phase 3.3 — Tooltips, presets UI, sweep, install (0.7.0)

**T16. [ ] Tooltips (G)**
- Canon renderer (O-ReverseDelay form, per `scripts/ui-canon.js`), not O-Comp's variant. A tip on every control and meter, three languages. Owed texts: lookahead does not change latency; detector order and its clamp; SC Listen is an audition and is not limited; the ceiling marker (the bar shows √e, the limiter bounds the per-order norm, so the bar can sit under the marker while the limiter works); the 4× true-peak definition (a 16× reading can sit up to about 0.45 dB over the ceiling).
- `tests/ui_tooltip_clamp_check.js` ported from O-ReverseDelay, hover help ON in the probe.
- Depends on: T15.

**T17. [ ] Preset bar and settings popover (G)**
- Preset bar and dropdown copied from O-Comp with `PresetManager` 1.1.1 (factory list is empty until Stage 4; save / load / delete of user presets work). Settings popover with `#lang-select` and the hover-help switch (`#tips-toggle`). Language applied through the canon `applyI18n`; any page hook wraps it from `init()`.
- States appended last: settings popover open, preset dropdown open.
- Depends on: T15.

**T18. [ ] Full gate sweep (R)**
- `check-i18n` 16/16; fr and zh lints; `check-ui-labels` over every state in three languages; `boot-all-uis --strict-tips`; tooltip clamp; binding probe; ballistics; G-CURVE; Windows WebView2 gate; `check-ui-canon` report.
- `measure-ui --contrast`, including the limiter-off state. The gate is blind to canvas text and to the paper JPG ground: sample pixels for the canvas labels, the history inks and any text over `paper-bg.jpg`, in the normal and the dimmed state. Canvas strings measured with `ctx.measureText` in French against their boxes. Resolved face checked (EB Garamond, not the fallback) on DOM text and on the curve canvas after the font load.
- Harness: 669 + T4 rows, controls F1–F10.
- Depends on: T16, T17.

**T19. [ ] Registry, PLUGINS.md, versions (R)**
- `modules/registry.yaml`: O-AmbiComp added to `eb-garamond` `used_by` by hand (blob = `git show HEAD:modules/registry.yaml` + this hunk; the file carries another session's uncommitted edits). `PLUGINS.md` row: Stage 3, 0.7.0. `CMakeLists.txt` `VERSION 0.7.0`.
- Depends on: T18.

**T20. [ ] Install, validate, SUMMARY, commit 0.7.0 (R; G writes SUMMARY)**
- `./scripts/build-and-install.sh O-AmbiComp` (cache clear and dual-variant sweep per CLAUDE.md); `auval -a | grep -i ambicomp` and `auval` `[4,4] [9,9] [16,16]`; pluginval 10 on VST3 + AU with editor tests. Before installing over 0.4.0, state in the handoff that host checks 2–6 now need a build with `-DOAMBICOMP_PING_EDITOR=ON`.
- `stages/3-gui/SUMMARY.md`: what was built, every gate figure, deviations from this plan, the hands-on checklist for verify (below), the choice-face and version decisions.
- Commit: `feat: O-AmbiComp 0.7.0 - …`. STATUS.md and REQUIREMENTS.md (UI-01…03) are updated by the verify phase, not here.
- Depends on: T19.

---

## Dependency graph

```
T1 (mockup, user STOP) ─────────────┬─ T6 ─ T7 ─┐
T2 ─ T3 ─ T4 (0.4.1) ─ T5 ──────────┴───────────┴─ T8 ─ T9 (0.5.0)
T9 ─┬─ T10 ─────────┬─ T14 ─┐
    ├─ T11 ─────────┤       ├─ T15 (0.6.0) ─┬─ T16 ─┬─ T18 ─ T19 ─ T20 (0.7.0)
    └─ T12 ─ T13 ───┴───────┘               └─ T17 ─┘
```

## Execution notes

- **Thresholds are fixed by this plan.** A miss is investigated or reported; no threshold, stimulus or state list is changed to obtain a pass. STOP points with the user: T1 approval; a Stage 2 row changing value; G-CPU above 5 %; a control beyond the 19; a change needed in `ambi-core`, `preset-manager` or `eb-garamond`.
- **Nothing outside the plugin is edited** except added rows in the two glossaries and our hunk of `modules/registry.yaml` and `PLUGINS.md`. O-Comp, O-ParametricEQ and O-ReverseDelay are templates read with `git show HEAD:<path>`.
- **Controls.** F10 is a flag in the harness binary: each `--fault` run follows a `ninja` that reports the harness up to date. The page-side negative controls (binding probe, ballistics, G-CURVE) run on scratch copies of the page under `$S`, never on an edited source file that then needs restoring; a scratch UI tree needs the gitignored `modules/*.js` and the font files copied in.
- **`grep` gates over `Source/`** exclude `Source/ui/public/modules` (configure-copied, gitignored).
- **600 s watchdog.** Configure, every ninja, harness runs, build-and-install, auval and pluginval run in the background with logs in `$S`.
- **Headless only.** No Standalone target: every UI gate uses `scripts/serve-ui.js`. Benches and rAF probes are not run with the screen locked.
- **Commit discipline** (trunk-based on `main`, shared checkout): never `git add -A` / `commit -a`; `git branch --show-current` and `git status --short` immediately before each commit; new files through a temp index, the real index resynced for our paths only; `${SHA}:path` in zsh; `git log -1 --stat` after each; no tags.
- **Handoff.** After execute: `/clear` → `/plugin-verify O-AmbiComp 3-gui`.

## Success criteria

| Criterion (REQUIREMENTS / ROADMAP) | Proven by |
|---|---|
| Editor opens at the mockup size; every control renders; none beyond the 19 (ROADMAP 3.1) | T1 census, T9 capture, binding probe 19/19, `setSize` literals read by check-ui-labels |
| Host automation and preset loads update every control; readouts use scaled values (ROADMAP 3.2) | Binding probe both directions (T15); hands-on in verify |
| Two GR meters and level in / out track a signal (UI-01) | M-LEVEL, M-ENV, M-HOLD, F10 (T4); `ambiMeters` stub probe (T15); hands-on |
| Level in is full order in every detector setting (F1) | M-LEVEL non-default rows pass, F10 fails them |
| Short limiter events reach the page (F2) | M-HOLD |
| Dot lies on the curve | M-ENV + G-CURVE with its control |
| Order, channels and clamped detector order in the header (UI-02) | Three `eval` states pass check-ui-labels; hands-on in Reaper |
| House style, en / fr / zh-Hans (UI-03; ROADMAP 3.3) | check-i18n 16/16, both lints, check-ui-labels all states, contrast incl. dimmed state and sampled canvas pixels, tooltip clamp, resolved face |
| Audio unchanged from 0.4.0 | 669 rows unchanged, F1–F9 counts unchanged, G-RT 0, G-CPU ≤ 5 % |
| Loads in hosts | auval, pluginval 10 VST3 + AU with editor tests, Windows WebView2 gate |

**Hands-on checklist for verify (user, Reaper unless noted):** each control moves under automation and after a preset load; meters follow a test signal, limiter GR flickers on single intersample peaks at a 64-sample buffer; the dot rides the curve in Peak and RMS modes; "In" does not move when `sc_hpf` is raised; the header follows a channel-count change (16 → 64 → 4) and shows the clamp; language switch en / fr / zh; limiter-off dimming is readable; Logic AU on a Quad track opens the editor.

## Risks

- **Mockup drift from the constraints.** The mockup is made after this plan; if it moves a meter, drops a canvas or changes a range, the affected task is re-read against it before starting and the difference is recorded in SUMMARY. A control count other than 19 is a STOP.
- **F1 extra pass cost.** One more `accumulateOrderPowers` + `fieldEnergy` at 64 channels in non-default detector settings; the output meter already pays the same every block. G-CPU has a margin of about 2× (2.458 % against 5 %).
- **M-LEVEL vacuity.** A single plane wave reads the same through W as at full order; the row's own ≥ 6 dB precondition catches a stimulus that cannot tell the two apart.
- **Repo-wide gates.** From the 0.5.0 commit the plugin is in the repo-wide check-i18n run; a red plugin blocks other sessions' sweeps. P6 keeps it green at every commit.
- **Canvas text and paper ground** are invisible to the contrast and label gates; they are covered only by the pixel samples and `measureText` checks of T18.
- **Throttled WebView timing.** rAF and timers stall with the screen locked; ballistics are gated under node, not in the page, for that reason.
- **Preset load transients.** Every relay passes through its default first; the only state-dependent page reaction (limiter dimming) is stateless. No hook may be added that acts on a transient.
- **Shared checkout.** `modules/registry.yaml` and the glossaries are touched by other sessions; re-read immediately before editing, commit our hunks only.
