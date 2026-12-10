# Stage 3 (GUI) Integration Checklist - v1

**Plugin:** O-AmbiComp
**Mockup Version:** v1 (finalised 2026-12-10, user approval)
**Generated:** 2026-12-10
**Authority:** `.planning/stages/3-gui/PLAN.md` (T5-T20, P11-P14). Where this list and the plan differ, the plan wins. The C++ and CMake files beside this one are reference shapes, not drop-in files.

## 0. What v1-ui.html is, and how it differs from v1-ui-test.html

- [ ] Frame 900 x 560, fixed; section split, meter columns, canvases and inks as approved in v1.
- [ ] **Knob = the fluted dial only** (`modules/ui/fluted-dial` 1.0.0, placement B as O-Comp 1.11.5): 46 px dial inside the unchanged 52 px `.knob-visual` hit box, module class names, scale from `dial-scale.js --size 46 --r 27.5`. The page links `css/fluted-dial.css` and carries no copy of its rules. The vine arc, key D and `?dial=` are gone.
- [ ] **Detector row, second line:** dial pitch 66 px (test page 62). Dial centres at section x 41 and 107 (frame x 449, 515); SC Listen toggle at frame x 552-608. Measured clearances: SC HPF dots to SC LPF dots 8.6 px, SC LPF dots to the toggle 8.3 px, 12.3 px and 12.0 px to the section edges. The three selects above are where they were.
- [ ] **Section toggles 56 x 24** (Auto Makeup, SC Listen, Active). Nearest neighbours: 9.3 / 9.3 px (Auto Makeup), 8.3 px (SC Listen), 11.3 px (Active).
- [ ] **Auto Makeup caption** is the 66 px column wide, no overhang: en 65.1 px, fr "Comp. auto" 56.1 px, zh 47.0 px. The English face has under 1 px to spare: any change of face, size or letter-spacing there needs a re-measure.
- [ ] **Header line:** `status.plain` "Order 3 · 16 ch"; `status.clamped` adds "· detector N" only when `detector_order` is above the track order, or "· detector W" under Omni (W); `status.notAmbisonic` when order is below 1. Box 164 px (151 px of content); widest measured form 137.4 px (French, Omni).
- [ ] **Bypass** fr "Contour." / zh "旁通": O-Comp has no bypass toggle, so the face is the suite's reviewed one (O-MultiBandCompressor `label.bypass`; glossary roots).
- [ ] Removed: fake signal, parameter monitor, hint bar, keys 1-7 and D, URL hooks, width probe.
- [ ] Toggles are `<button type="button">` now (were `div role="button"`): same IDs, same `data-param`, keyboard reachable.
- [ ] Kept: every element ID; `data-param` on the 19 controls; `.knob-value` on exactly the 12 knob readouts; `.meter-readout` on the 4 meter readouts; two-span Off readouts on `sc_hpf` / `sc_lpf`; `transferCurveCanvas` + `transferDotCanvas` + `historyCanvas`; `#lang-select`; one `#tips-toggle`.

**Differences from the generic production contract (deliberate, from the approval notes):** the page has no `.knob-stem` and no inline `conic-gradient` (the dial is the module's); knob element IDs are `<id>-knob` / `<id>-value`; select options are in the markup (plan P5); the defaults function is `getParamDefaults` (plan P14).

## 1. Copy UI files (T7)

- [ ] `v1-ui.html` -> `Source/ui/public/index.html`
- [ ] `v1-i18n.js` -> `Source/ui/public/js/i18n.js`
- [ ] JUCE frontend (`index.js`, `check_native_interop.js`) from the 8.0.15 pin -> `Source/ui/public/js/juce/`
- [ ] `mockups/paper-bg.jpg`, `mockups/shell.png` -> `Source/ui/public/`
- [ ] No font or dial file is copied: both come from `modules/ui/` through CMake and the provider.
- [ ] Split the inline controller into `js/app.js` + `js/meters.js` + `js/curve.js` (plan P12). The canon import then reads `./i18n.js`. `stepBallistics`, the LED mapping, `gainReductionDb` and `outputFor` move out unchanged; no DOM access at module top level in the two small modules.
- [ ] Opened straight from the mockups folder the page has no dial stylesheet and no JUCE frontend: view it through `scripts/serve-ui.js` once it is in `Source/ui/public`.

## 2. Editor, processor, native functions (T8, T12)

- [ ] `PluginEditor.{h,cpp}` in the shape of `v1-PluginEditor.{h,cpp}`: relay arrays from one loop over `AmbiComp::kParams` (12 / 4 / 3), then `webView`, then attachments in the same loop order.
- [ ] `setResizable (false, false)` and `setSize (900, 560)` with numeric literals, once.
- [ ] Windows: `withBackend (webview2)` + `withUserDataFolder` (`.../Ouaricon/WebView2/O-AmbiComp`, created first), `areOptionsSupported` probe, native notice; every `webView->` outside the constructor guarded.
- [ ] Native functions registered: `getParamDefaults`, `getUiLanguage`, `setUiLanguage`, `pageReady` (the four the page calls today), plus the ten preset functions at T17.
- [ ] Events: `ambiMeters` (five integer tenths of a dB, skipped when unchanged) and `ambiStatus` (`order`, `channels`, `latency`, `sampleRate`), both through `emitEventIfBrowserIsVisible`. The 30 Hz timer starts in `pageReady`.
- [ ] `getResource`: one literal branch per URL, including `/js/i18n.js` as `application/javascript; charset=utf-8`, `/css/fluted-dial.css` (symbol `fluteddial_css`) and the four eb-garamond URLs.
- [ ] Processor: `uiLanguage`, `languageCode`, `languageIndex`, `readAndResetUiMeters()` and the order / channel / latency / sample-rate getters already exist; check that `uiLanguage` is written to and restored from state.
- [ ] `PluginProcessor.cpp` keeps its `#if JUCE_WEB_BROWSER` guard (harness and param dump have no binary data header).

## 3. CMake (T8)

- [ ] `v1-CMakeLists.txt` block placed after the preset-manager module line; one binary-data target; linked PRIVATE.
- [ ] `fluted-dial.css` and the eb-garamond files in SOURCES; `Source/ui/public/js/i18n.js` in SOURCES.
- [ ] `JUCE_WEB_BROWSER=1` and `juce::juce_gui_extra` already present (Stage 1): verify, do not duplicate.
- [ ] `modules/registry.yaml`: O-AmbiComp added by hand to `used_by` of **eb-garamond and fluted-dial** (plan P17 names only the first; the dial module is new since the plan), and to `modules/ui/fluted-dial/module.yaml`.

## 4. Left for the stage tasks (not in v1-ui.html)

- [ ] **T10 value entry.** The page resets on Alt-click and on double-click. When inline value entry takes double-click (O-Comp convention), remove the double-click reset; Alt-click stays. Add the capture-phase blur.
- [ ] **T10 filter readout.** With 0 decimals, 0.1-0.4 Hz reads "0 Hz" just above Off. Decide whether the two filters show one decimal below 10 Hz.
- [ ] **T16 tooltips.** `v1-i18n.js` has a tip for the 19 controls and the settings trio only. Owed: the four meter columns, the two canvases, the header line, and the owed texts of the plan (ceiling marker, 4x true-peak definition).
- [ ] **T17 preset bar.** Markup only; no listener. Wire to `PresetManager` 1.1.1.
- [ ] **T6 glossary.** Every fr entry is `reviewed: false`, every zh entry `reviewed: 'mt'`. Known conflict: zh "Lookahead" is 预读 here (provisional face kept as approved) and 前瞻 in `scripts/i18n-zh-glossary.js`; the zh lint will flag it until one side moves. "Comp. auto" abbreviates the glossary root "compens."; add a `termNote` or a glossary row if the lint asks.
- [ ] **Wheel and arrow step.** `stepBy` moves at least one parameter step in scaled units. Without that floor a 0.02 nudge from the bottom of the two skewed filter ranges snaps back to 0 and the knob never leaves Off. Keep it when the code moves to `js/app.js`.
- [ ] **Language hook.** `init()` wraps `applyI18n` (canvas text, `aria-valuetext` of the filter knobs) and reassigns `window.__setLanguage`; nothing is added inside the canon region.

## 5. Build and test (Debug, then Release)

- [ ] Build VST3 + AU without warnings; no Standalone target (served-UI route for every UI gate).
- [ ] Console: no errors, no 404, no unknown native function.
- [ ] Release: open and close the editor 10 times in a host (member order).

## 6. Parameter binding

- [ ] All 19 parameters sync page <-> APVTS in both directions; automation and preset load move every control.
- [ ] Each of the 12 readouts equals `getScaledValue()` formatted; `sc_hpf` at 0 and `sc_lpf` at 0 or at the top read the localised Off.
- [ ] Limiter off dims the section (graphics only), keeps the controls editable and dims the ceiling marker.

## 7. WebView-specific validation

- [ ] No viewport units; `html, body { height: 100% }`; `user-select: none`; context menu disabled.
- [ ] No text below 9 px; one `prefers-reduced-motion` block covering every transition, including the module's index turn through `--fd-turn: 0s`.
- [ ] Correct MIME types for every resource.

## 8. UI gates

Run from the repo root. ALL must pass before each Stage 3 commit from 0.5.0 on.

- [ ] `node scripts/check-i18n.js --plugin O-AmbiComp` - exit code = number of failed assertions [1]-[16]; 0 = pass
- [ ] `node scripts/i18n-fr-lint.js --plugin O-AmbiComp` - exit 2 on any finding; 0 = clean
- [ ] `node scripts/i18n-zh-lint.js --plugin O-AmbiComp` - exit 2 on any finding; 0 = clean (entries at `reviewed: 'mt'` are counted, not failed)
- [ ] `node scripts/check-ui-labels.js --plugin O-AmbiComp` - needs Playwright; 0 = pass, n > 0 = n assertions failed
- [ ] `node scripts/boot-all-uis.js --plugin O-AmbiComp --strict-tips` - needs Playwright; 0 = run completed (read the table), 2 = a DEAD tip binding
- [ ] Plan gates: binding probe 19/19, meter ballistics, G-CURVE, tooltip clamp, Windows WebView2 gate, `measure-ui --contrast` including the limiter-off state.

**Exit 77 from check-ui-labels or boot-all-uis means Playwright could not be resolved and NOTHING was verified. It is not a pass.**

None of these five gates has been run on v1: they resolve a plugin from `plugins/O-AmbiComp/Source/ui/public`, which does not hold the page yet. What was run at finalisation, on a scratch copy with a stub backend (headless Chromium, 900 x 560): boot with no console error and no 404; census 19 / 12 / 4 / 3 canvases; the canon containment check; fit of every pinned text box in en / fr / zh-Hans across six header and toggle states; drag with release outside the window, arrow key, wheel, Alt-click and double-click reset (gesture begin / end balanced); reduced motion (no transition left).

## 9. Hands-on (host; the plan's verify checklist is the full one)

- [ ] Tab reaches every knob and toggle; arrow keys move a knob.
- [ ] Drag a knob out of the window and release outside: the gesture ends.
- [ ] The hover-help switch toggles tooltips and persists across closing and reopening the editor.
- [ ] fr and zh-Hans relabel the page with no clipping; the header line shows the clamp at order 3 with `detector_order` 7, and "detector W" under Omni (W).
- [ ] macOS Reduce Motion on: no animation runs.

## Parameter List (from parameter-spec.md, `kParams` order)

| # | ID | Type | UI control | Relay | Page element |
|---|----|------|------------|-------|--------------|
| 1 | `threshold` | float | knob | WebSliderRelay | `#threshold-knob` |
| 2 | `ratio` | float | knob | WebSliderRelay | `#ratio-knob` |
| 3 | `attack_time` | float | knob | WebSliderRelay | `#attack_time-knob` |
| 4 | `release_time` | float | knob | WebSliderRelay | `#release_time-knob` |
| 5 | `knee` | float | knob | WebSliderRelay | `#knee-knob` |
| 6 | `output_gain` | float | knob | WebSliderRelay | `#output_gain-knob` |
| 7 | `auto_gain` | bool | toggle | WebToggleButtonRelay | `#auto_gain-toggle` |
| 8 | `mix` | float | knob | WebSliderRelay | `#mix-knob` |
| 9 | `detector_source` | choice | select | WebComboBoxRelay | `#detector_source-select` |
| 10 | `detector_mode` | choice | select | WebComboBoxRelay | `#detector_mode-select` |
| 11 | `detector_order` | choice | select | WebComboBoxRelay | `#detector_order-select` |
| 12 | `sc_hpf` | float | knob | WebSliderRelay | `#sc_hpf-knob` |
| 13 | `sc_lpf` | float | knob | WebSliderRelay | `#sc_lpf-knob` |
| 14 | `sc_listen` | bool | toggle | WebToggleButtonRelay | `#sc_listen-toggle` |
| 15 | `limiter_enabled` | bool | toggle | WebToggleButtonRelay | `#limiter_enabled-toggle` |
| 16 | `ceiling` | float | knob | WebSliderRelay | `#ceiling-knob` |
| 17 | `limiter_release` | float | knob | WebSliderRelay | `#limiter_release-knob` |
| 18 | `lookahead` | float | knob | WebSliderRelay | `#lookahead-knob` |
| 19 | `bypass` | bool | toggle | WebToggleButtonRelay | `#bypass-toggle` |

Totals: 12 slider relays, 4 toggle relays, 3 combo relays; 19 attachments.
