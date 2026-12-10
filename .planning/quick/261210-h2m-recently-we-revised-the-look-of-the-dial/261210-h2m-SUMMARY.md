---
phase: quick-261210-h2m
plan: 01
subsystem: ui / shared modules
tags: [ui, knob, dial, webview, css, module, fluted-dial, O-Tapestop, O-Comp]
status: complete
requires:
  - O-AnalogSaturation 2.0.1 fluted dial (2cd66e16)
provides:
  - modules/ui/fluted-dial 1.0.0 (CSS + dot-scale generator + snippets)
  - O-Tapestop 1.7.4 (family A seed tracer)
  - O-Comp 1.11.5 (family B vine tracer)
  - census + batch list for the rollout
affects:
  - modules/registry.yaml (1.5.1)
  - PLUGINS.md (two rows)
tech-stack:
  added: []
  patterns:
    - "Shared CSS module, direct-embed, namespaced fluted-dial* classes, --fd-* tokens read through var() fallbacks only"
    - "Rotation via one custom property (--fd-rot) inherited by the only turning layer"
    - "Dev-time static SVG generator with a byte-exact selftest against reference plugins"
    - "Placement B: drawn dial shrunk inside an unchanged hit box (inset) to buy dot clearance"
key-files:
  created:
    - modules/ui/fluted-dial/css/fluted-dial.css
    - modules/ui/fluted-dial/tools/dial-scale.js
    - modules/ui/fluted-dial/snippets/dial.html
    - modules/ui/fluted-dial/snippets/getResource.cpp
    - modules/ui/fluted-dial/module.yaml
    - modules/ui/fluted-dial/README.md
  modified:
    - modules/registry.yaml
    - PLUGINS.md
    - plugins/O-Tapestop/{CMakeLists.txt, Source/PluginEditor.cpp, Source/ui/public/index.html, css/styles.css, js/app.js, tests/ui_tooltip_clamp_check.js, tests/ui-stub/serve-stub.sh, CHANGELOG.md, .planning/STATUS.md}
    - plugins/O-Comp/{CMakeLists.txt, Source/PluginEditor.cpp, Source/ui/public/index.html, CHANGELOG.md, .planning/STATUS.md}
decisions:
  - "O-Comp dial sizes kept as planned: 46 px main (scale r 27.5, dots 2/1.2) and 28 px detector (r 16.5, dots 1.4/0.9), centred in the unchanged 52/34 px hit boxes; both size classes clear every box by >= 1.0 px in en/fr/zh-Hans, so no step-down was needed"
  - "O-Tapestop keeps its 1.05 hover lift on the whole knob (scale included) as the plan specified; it is an open question for the user"
  - "Census risk uses the house scale (r = 1.2 R, 7 dots) against element boxes; it is a conservative upper bound and each batch must re-measure with its own probe"
metrics:
  duration: "2h27m (12:44-15:11 MST, includes one network-error resume)"
  completed: 2026-12-10
actuals:
  tokens: 19400      # chars/4 over the realized diff 241a20cb..70d41f78 (77,471 chars)
  tasks: 3
  commits: 3
plan_head_before: 241a20cb
plan_head_after: 70d41f78fb2fd44639e8b10604b0beeb7dee3a86
---

# Phase quick-261210-h2m Plan 01: Shared fluted-dial module + two tracers Summary

The O-AnalogSaturation 2.0.1 fluted dial is now a shared CSS module (fluted-dial 1.0.0). It is live on O-Tapestop 1.7.4 (11 seed knobs) and O-Comp 1.11.5 (8 vine-arc knobs). Both plugins were built, installed and listed by auval. No caption, readout or hit area moved, and no interaction changed. The census below covers all 51 plugin folders and gives the batch list for the rest. No other plugin was converted.

## Commits

| # | Hash | What it proved |
|---|------|----------------|
| 1 | 6765f2f3 | `feat(modules/ui): fluted-dial 1.0.0`. The module (6 files) and the registry's own hunk (registry 1.4.1 -> 1.5.0). The generator selftest reproduces the 4 reference scales byte for byte. |
| 2 | a63ca01a | `improve: O-Tapestop v1.7.4`. The full chain on family A: module CSS -> CMake embed -> resource provider -> page -> `--fd-rot` write -> hand-built gate trees -> build -> install. PLUGINS.md row. |
| 3 | 70d41f78 | `improve: O-Comp v1.11.5`. Family B: value arc removed, placement B (a shrunk dial inside the unchanged hit box), the rAF easing re-pointed. Module and registry `used_by` O-Comp (registry 1.5.1). PLUGINS.md row. |

Every commit was built in a temp index from `git read-tree HEAD`, with only this task's paths. The PLUGINS.md and registry blobs were rebuilt from HEAD plus only this task's lines, and `update-ref` was guarded on the old HEAD. After the last commit, `git diff -- modules/registry.yaml` shows only the 5 foreign hunks (O-Granulator 0.1.0 -> 1.2.0). The O-AmbiComp Source/tests/CMake changes, the agent-memory files and `.planning/state.json` are all still uncommitted and were not touched. No commit included a path under `plugins/O-Orbit/libs/SAF`. No tags: `git tag --points-at` prints nothing for HEAD, HEAD~1 or HEAD~2. Nothing was pushed.

## Module state (fluted-dial 1.0.0)

CSS contract, `modules/ui/fluted-dial/css/fluted-dial.css`:

```
.fluted-dial            non-rotating body: fluted repeating-conic rim, border, shadow (no size / cursor / hover / transform)
svg.fluted-dial-scale   absolute, centred (left/top 50% + translate -50%), overflow visible, pointer-events none; circles fill --fd-scale-ink
.fluted-dial-cap        absolute, inset --fd-cap-inset (9.5%), radial wheat gradient, 1 px edge
.fluted-dial-pointer    absolute inset 0, rotate(var(--fd-rot, 0deg)), transition --fd-turn (0.05s)   <- the only part that turns
.fluted-dial-index      ink line: top 14.5%, h 22.5%, w 2.5px (all tokens)
Tokens (fallbacks only, no declarations): --fd-flute-a/-b, --fd-flute, --fd-rim, --fd-rim-w, --fd-shadow, --fd-cap-hi/-cap/-cap-lo/-cap-edge,
--fd-cap-inset, --fd-ink, --fd-scale-ink, --fd-index-top/-h/-w, --fd-rot, --fd-turn
```

- Generator `tools/dial-scale.js --size --r [--dots --big --small]` prints one SVG line. `--selftest`: PASS 4/4 (O-AnalogSaturation 90/54/11 and 50/31.5, O-Marimba 48/29.5 and 60/36).
- Served URL `/css/fluted-dial.css`, symbol `fluteddial_css`. The registry entry is the last item before the HOW TO USE banner and lists `used_by` O-Tapestop 1.7.4 and O-Comp 1.11.5.

## Tracer results

### O-Tapestop 1.7.4 (family A seed)

- **Dials:** 11 at 56 px, scale `--size 56 --r 34`, 7 dots (2.2 / 1.3). Palette comes from the plugin's own tokens (`--fd-flute-a: --knob-seg-2`, `--fd-flute-b: --knob-ring`, `--fd-rim: --knob-border`, `--fd-cap-hi: --knob-core`, `--fd-cap: --knob-seg-1`, `--fd-ink: --brown-text`, `--fd-turn: 0s`).
- **Rects:** every `.knob`, `.knob-label`, `.knob-value` and `.col-caption` box matches 1.7.3 exactly (max delta 0 px). Checked in 6 states (stop / scratch / motion x sync / free) x en / fr / zh-Hans.
- **Dot clearance:** no dot within 1.0 px of anything, in any state or language.
  - Minimum is **1.8 px**: the CONT_DEPTH top dot against the "MOTION" `.col-caption` in the motion pane. That caption sits above the dial; the planner's 3.8 px measurement had missed this pane.
  - In stop and scratch the minimum is 3.8 px (MIX against the TONE_TRACK readout; ENV_FREE_MS against the env-plate border).
  - Top big dot: directly above every centre, 34 px +/- 0.5.
- **Interaction:** same values as the 1.7.3 run.
  - Drag 40 px up: 50 % -> 68 %. Index 49.1 deg. Knob, cap and scale transforms are `none` once the mouse is parked.
  - Host side, n = 0 / 0.25 / 1: index at -135 / -67.5 / +135 deg.
  - Double-click entry: field opens; typing "75" gives 75 % and +67.5 deg.
  - Alt-click: back to 50 % (default seeded by the plugin stub).
  - Wheel: 52 %.
- **Gates:**

| Gate | Result | Baseline (HEAD) |
|------|--------|-----------------|
| check-ui-labels O-Tapestop | exit 0, 297 PASS | 297 |
| ui_tooltip_clamp_check | exit 0, 153 PASS | 153 |
| check-i18n --strict-v2 | ALL PASS (50 plugins) | pass |

  - **Negative control:** with the `/css/fluted-dial.css` getResource branch removed, check-ui-labels exits 3 on "every requested resource was served — 404: /css/fluted-dial.css". The branch was then restored.
  - check-ui-canon (report-only): `updateKnobVisual` is now variant ad85ddda, not the knob-visual canon 7a8e792a. This is by design, because the rotation write moved to `--fd-rot`.
- **Build:** `build-and-install.sh O-Tapestop` exit 0 (81 s). auval lists `aufx OTsp OuDv O-Tapestop-dev`. `fluted-dial-pointer` occurs 16 times in both the installed AU and VST3 binaries. The configure-copied preset-manager.js was not modified.

### O-Comp 1.11.5 (family B vine)

- **Sizes chosen** (re-measured; the planned sizes held, so no step-down):

| Class | Hit box | Drawn dial | Inset | Scale | Dots | Extras |
|-------|---------|------------|-------|-------|------|--------|
| Main (6 dials) | 52 px | 46 px | 3 px | r 27.5 | 2 / 1.2 | – |
| Detector (2 dials) | 34 px | 28 px | 3 px | r 16.5 | 1.4 / 0.9 | `--fd-flute 10deg`, `--fd-index-w 2px`, lighter shadow |

- **Clearances**, identical in en, fr and zh-Hans:
  - Main: minimum **1.5 px** (OUTPUT top dot to the preset bar).
  - Detector: minimum **1.1 px** (SC HPF / SC LPF top dot to the strip's 1 px rule).
  - 0 hits under 1.0 px.
- **Rects:** every `.control-group`, `.knob-container`, `.knob-visual`, `.param-label`, `.value-display`, `.title`, `.preset-bar`, `.toggle-button`, `.sc-strip`, `.sc-section-label`, `select` and `.led-meter` box matches 1.11.4 exactly (max delta 0). Each `.fluted-dial` is centred in its `.knob-visual` to within 0.01 px, with the top dot directly above.
- **Interaction:** same values as the 1.11.4 run.
  - Drag 40 px up: -20.0 -> -8.0 dB. Dial, cap and `.knob-visual` transforms are `none`.
  - Host side: `__stubStates.sliders.get('threshold').setNormalisedValue(n)` for 0 / 0.25 / 1 settles at -134.97 / -67.52 / +134.97 deg after 1.5 s of rAF easing.
  - Double-click entry "-30": -30.0 dB, index 0.02 deg.
  - Alt-click: -20.0 dB (the page's default).
  - Wheel: -18.8 dB.
  - Detector drag: SC HPF 400 Hz.
- **Gates:**

| Gate | Result | Baseline (HEAD) |
|------|--------|-----------------|
| check-ui-labels O-Comp | exit 0, 171 PASS | 171 |
| ui_tip_render_check | exit 0, 312 PASS | 312 |
| check-i18n --strict-v2 | ALL PASS | pass |
| dial-scale selftest | 4/4 | – |

- **Build:** `build-and-install.sh O-Comp` exit 0 (74 s). auval lists `aufx OuCp OuDv O-Comp-dev`. `fluted-dial-pointer` occurs 12 times in the installed AU binary.

### Screenshot folders (untracked, durable)

- **O-Tapestop:** `/Users/taylorbrook/Dev/VST-development/plugins/O-Tapestop/.planning/improvements/261210-fluted-dial/`
  - `before-|after-<pane>-<lang>-<1x|4x>.png` for panes stop-sync, stop-free, scratch-sync, scratch-free, motion-sync, motion-free
  - `after-crop-stop-pane-4x.png`, `after-crop-output-col-4x.png`
  - hovered dial: `after-hover-MIX-4x.png`
  - `before-|after-probe.json`
- **O-Comp:** `/Users/taylorbrook/Dev/VST-development/plugins/O-Comp/.planning/improvements/261210-fluted-dial/`
  - `before-|after-main-<lang>-<1x|4x>.png`
  - `after-crop-main-row-4x.png`, `after-crop-detector-strip-4x.png`
  - hovered dial: `after-hover-threshold-4x.png` (the hover-help tip is showing)
  - `before-|after-probe.json`

## Census

**Method.**
- UI root comes from `serve-ui.resolveUiRoot`. The version is read from CMakeLists.
- Marker counts are over index.html + css + js, excluding `modules/` and `js/juce/`: stem, vine, conic, `--arc`, fluted markers, JS-built knob classes and `rotate(`.
- Each plugin was loaded once headless at its shipping frame, in en, default state, fonts ready.
- A "dial" is the outermost visible square element with a knob / dial / rotary class.
- "ring" is the free space from the dial box to the nearest painted box: text, bordered, filled or replaced elements. For a bordered ancestor, the distance to its border band is used.
- "need" is 0.2 R + big-dot radius.
- "dot" is the real clearance of the house 7-dot scale at r = 1.2 R (rounded to 0.5) against the same boxes. Risk is graded on this: high < 1.0 px (shrink or re-place needed), medium < 3 px, low otherwise.
- Element boxes are conservative. A full-width H2 or label box counts even where no glyph is drawn, so "high" means the house scale does not fit as drawn and that batch must size each dial class with its own probe, as O-Comp did. It does not mean the batch is blocked.
- States behind clicks (tabs, FX panels, popovers) are unmeasured.

| plugin | UI root | version | family | dials | sizes px | built by (static / JS / module) | min headroom vs needed | risk | proposed batch |
|--------|---------|---------|--------|-------|----------|---------------------------------|------------------------|------|----------------|
| O-AmbiComp | - | 0.4.1 | excluded (GUI stage in another session; mockup should use the module) | ? | - | static | no UI root yet | unmeasured | - |
| O-AnalogEQ | Source/ui/public | 1.5.8 | fluted (hand port, dual concentric) | 8 | 41 / 65 | static | ring 0 / need 8.7; dot 0 (svg.freq-notches) | high | 0 |
| O-AnalogSaturation | Source/ui/public | 2.0.3 | fluted (reference) | 2 | 50 / 90 | static | ring 0 / need 11.8; dot 0 (DIV.border) | high | 0 |
| O-Bass | Source/ui/public | 1.8.4 | C conic | 3 | 65 | static | ring 6 / need 8.7; dot 0 (DIV.knob-label) | high | C1 |
| O-Bassoon | Resources/ui | 1.6.2 | D svg track/fill arc (knob-svg) | 10 | 60 | static | ring 4 / need 8.2; dot 1.8 (DIV.section-label) | medium | D1 |
| O-Bells | Resources/ui | 4.9.5 | B vine (JS-built, FX tab) | ? | 44 / 50 | JS | FX tab knobs JS-built behind a tab: unmeasured | unmeasured | B2 |
| O-Bitrot | Source/ui/public | 1.17.3 | C conic | 30 | 40 / 50 / 56 / 58 | static | ring 0 / need 6; dot 0 (DIV.ctl-label) | high | C1 |
| O-Bowed | Resources/ui | 1.10.4 | D svg track/fill arc (knob-svg) | 26 | 30 / 55 | static | ring 2 / need 7.7; dot 0 (DIV.section-label) | high | D1 |
| O-Chorus | Source/ui/public | 1.10.3 | B vine | 8 | 48 | static | ring 0 / need 6.8; dot 0 (DIV.title) | high | B1 |
| O-Comp | Source/ui/public | 1.11.5 | converted (B vine tracer) | 8 | 34 / 52 | static | (52/34 hit boxes; drawn 46/28) dot 1.1 after conversion | done | done |
| O-Contrabass | Source/ui/public | 1.12.5 | D svg track/fill arc (knob-svg) | 24 | 55 / 70 | static | ring 0 / need 7.7; dot 0 (DIV.knob-value) | high | D1 |
| O-Detune | Source/ui/public | 1.10.3 | B vine | 9 | 16 / 44 / 52 / 64 | static | ring 1 / need 8.6; dot 0 (SPAN.blend-label) | high | B1 |
| O-DigiDelay | Source/ui/public | 1.9.4 | B vine | 6 | 60 | static | ring 4 / need 8.2; dot 0 (DIV.knob-label) | high | B1 |
| O-Emulator | Source/ui/public | 1.5.1 | C conic | 4 | 60 | static | ring 7 / need 8.2; dot 0 (DIV.ctl-label) | high | C1 |
| O-Formant | Source/ui/public | 1.34.4 | C conic | 21 | 38 / 55 | static | ring 0 / need 7.7; dot 0 (H3.) | high | C2 |
| O-Freeze | Source/ui/public | 2.9.2 | B vine | 8 | 42 / 60 | static | ring 4 / need 6.2; dot 0 (DIV.#lfo-group-label) | high | B1 |
| O-FreqPulse | Resources/ui | 1.20.2 | none (linear sliders) | 0 | - | static | - | - | - |
| O-Gain | Source/ui/public | 1.10.1 | D svg path arc + dot | 3 | 36 / 48 | static | ring 2 / need 6.8; dot 0 (DIV.gain-display#gain-display) | high | D2 |
| O-GrainScatter | Source/ui/public | 3.6.0 | C conic | 34 | 48 | static | ring 2 / need 6.8; dot 0 (SPAN.knob-name) | high | C2 |
| O-Granulator | Source/ui/public | 1.2.0 | A seed + M (reverb-unit) | 64 | 58 | static + module reverb-unit | ring 0 / need 8; dot 0 (DIV.knob-value#val-input_gain) | high | A4 |
| O-GranulatorInstrument | Source/ui/public | 1.3.3 | A seed + M (reverb-unit) | 64 | 58 | static + module reverb-unit | ring 0 / need 8; dot 0 (DIV.knob-value#val-output_gain) | high | A4 |
| O-IntonationPad | Source/ui/public | 2.11.4 | B vine (JS-built) | 5 | 52 | JS | ring 4 / need 7.4; dot 0 (DIV.preset-bar) | high | B2 |
| O-Lyrica | Resources/ui | 2.6.8 | B vine (JS-built) + ref knob | ? | 44 / 60 | JS | knobs JS-built / behind panels: unmeasured | unmeasured | B2 |
| O-Marimba | Source/ui/public | 1.16.6 | fluted (hand port) + M consumer | 8 | 48 / 60 | static + module analog-eq-unit+compressor-unit+reverb-unit | ring 0 / need 8.2; dot 0 (svg.knob-scale) | high | 0 |
| O-MicrotonalSampler | Resources/ui | 1.29.4 | B vine (JS-built ouaricon-knob-visual) | 9 | 44 | JS | ring 3.7 / need 6.4; dot 0 (ASIDE.no-selection#loop-editor-panel) | high | B2 |
| O-MultiBandCompressor | Source/ui/public | 1.15.0 | A seed | 39 | 28 / 44 / 60.2 | static | ring 4 / need 8.2; dot 0 (SPAN.knob-value#low-threshold-value) | high | A3 |
| O-Octagon | Source/ui/public | 1.17.1 | none (rotate() hits are meter ticks) | 0 | - | static | - | - | - |
| O-Orbit | Resources/ui | 1.4.6 | C conic | 6 | 55 | static | ring 4 / need 7.7; dot 0 (LABEL.) | high | C1 |
| O-ParametricEQ | Source/ui/public | 0.12.1 | A seed | 2 | 40 | static | ring 4 / need 6; dot 0 (SPAN.cap) | high | A3 |
| O-Polystutter | Source/ui/public | 1.19.1 | D plain .knob | 48 | 32 / 42 | static | ring 2 / need 6.2; dot 0 (DIV.knob-label) | high | D2 |
| O-Prism | Source/ui/public | 1.31.0 | B vine | 48 | 44 / 52 / 64 | static | ring 0 / need 8.6; dot 0 (DIV.section-header) | high | B1 |
| O-Reed | Resources/ui | 1.7.3 | D svg track/fill arc (knob-svg) | 27 | 50 | static | ring -50 / need 7.2; dot 0 (DIV.bore-viz-placeholder) | high | D1 |
| O-ReverseDelay | Source/ui/public | 1.23.0 | A-arc (CSS --arc ring + cap + tick) | 21 | 46 / 56 / 62 | static | ring 4 / need 8.4; dot 4.3 (DIV.knob-value#val-jitter) | low | A-arc |
| O-SpectralShaper | Resources/ui | 1.10.3 | C conic | 6 | 56 / 62.3 / 75.5 / 76.9 / 79.2 | static | ring -1.6 / need 10.1; dot 0 (DIV.knob-sidebar(border)) | high | C1 |
| O-Strata | Source/ui/public | 1.1.5 | B vine | 48 | 44 / 52 / 64 | static | ring 0 / need 8.6; dot 0 (DIV.section-header) | high | B1 |
| O-Tapestop | Source/ui/public | 1.7.4 | converted (A seed tracer) | 5 | 56 | static | ring 7 / need 7.8; dot 4.3 (DIV.knob-value#val-TONE_TRACK); probe 1.8 (MOTION caption, motion pane) | done | done |
| O-Texture | Source/ui/public | 0.6.3 | D plain .knob + indicator | 3 | 64 | static | ring 6 / need 8.6; dot 8.6 (DIV.knob-label) | low | D2 |
| O-TextureForge | Source/ui/public | 1.9.0 | C conic | 17 | 30 / 38 / 44 | static | ring 3 / need 5.4; dot 2 (SPAN.knob-value) | medium | C2 |
| O-Tremolo | Source/ui/public | 1.11.2 | C conic | 2 | 60 | static | ring 4 / need 8.2; dot 1.8 (DIV.knob-value#speedValue) | medium | C1 |
| O-Wind | Resources/ui | 1.22.3 | D svg track/fill arc (knob-svg) | 26 | 55 | static | ring 4 / need 7.7; dot 0 (DIV.section-label) | high | D1 |
| O-simpleAdditive | Source/ui/public | 1.4.4 | A seed | 15 | 48 / 56 | static | ring 4 / need 7.8; dot 0 (H2.group-title) | high | A1 |
| O-simpleAmbisonics | Source/ui/public | 1.0.2 | A seed | 8 | 44 / 54 / 92 | static | ring 8 / need 12; dot 0 (H2.group-title) | high | A2 |
| O-simpleBeatmaker | Source/ui/public | 1.6.0 | A seed | 20 | 38 / 50 | static | ring 3 / need 7.2; dot 0 (DIV.vs-name) | high | A2 |
| O-simpleDrumMachine | Source/ui/public | 1.0.0 | A seed | 10 | 40 / 48 | static | ring 1.5 / need 6; dot 1 (H2.group-title) | medium | A2 |
| O-simpleFM | Source/ui/public | 1.6.2 | A seed | 15 | 48 / 56 | static | ring 6 / need 7.8; dot 0 (H2.group-title) | high | A1 |
| O-simpleGrain | Source/ui/public | 2.1.0 | A seed | 7 | 48 / 56 | static | ring -4.2 / need 6.8; dot 0 (H2.group-title) | high | A1 |
| O-simplePhysicalModelSynth | Source/ui/public | 1.5.1 | A seed | 14 | 46 / 56 | static | ring 6 / need 7.8; dot 0.3 (H2.group-title) | high | A1 |
| O-simpleReverb | Source/ui/public | 3.0.1 | A seed | 6 | 54 | static | ring 4.5 / need 7.6; dot 0 (I.) | high | A2 |
| O-simpleSampler | Source/ui/public | 1.7.0 | A seed | 17 | 48 / 56 | static | ring 6 / need 7.8; dot 0 (H2.group-title) | high | A1 |
| O-simpleSubtractive | Source/ui/public | 1.7.5 | A seed | 25 | 46 / 54 | static | ring 6 / need 7.6; dot 0 (DIV.knob-label) | high | A1 |
| O-simpleWavetable | Source/ui/public | 1.0.4 | A seed | 14 | 44 / 54 / 92 | static | ring 0 / need 6.4; dot 0 (SPAN.pip) | high | A2 |

The "dials" column counts the dials visible in the default state. Multi-pane plugins have more dials behind tabs.

**Survey discrepancies, resolved:**
- **O-Orbit:** 6 visible 55 px conic knobs (11 knob-class elements in markup), no stem. Family C.
- **O-SpectralShaper:** 6 conic knobs, 56-79 px. Family C. The mix knob already sits 1.6 px into its sidebar border box.
- **O-MicrotonalSampler:** a JS-built `ouaricon-knob-visual` vine (6 vine refs, 9 dials at 44 px). Family B2.
- **O-Gain:** no `knob-vine` class. It uses an SVG path track / fill arc plus a dot (`knob-svg-container`). Family D2: it still loses its arc under D-01.
- **O-Octagon:** its `rotate()` hits are the room-plan meter tick. It has no rotary knobs.
- **O-AmbiComp:** excluded (GUI stage in another session). Its mockup should link the module rather than draw its own dial.
- **O-ReverseDelay:** still carries 24 `knob-stem` mentions next to the `--arc` ring. It needs its own recipe (A-arc).
- **O-FreqPulse:** linear sliders only. No dials.

### Batch list for /gsd-quick-batch (each line at most 6 plugins)

| Batch | Plugins | Sizes / scales | Notes |
|-------|---------|----------------|-------|
| **0** | O-AnalogSaturation, O-Marimba, O-AnalogEQ | 90/54/11, 50/31.5; 60/36, 48/29.5; AnalogEQ 65 outer + 41 inner | Re-point the hand ports onto the module. AnalogSaturation byte-identity against its own before render, using the README's 90 px overrides. Marimba's scale stays outside its hover-scaled knob. AnalogEQ's concentric dual knob needs a ring-marker addition, so module 1.1.0. |
| **A1** | O-simpleFM, O-simpleSampler, O-simpleAdditive, O-simpleGrain, O-simplePhysicalModelSynth, O-simpleSubtractive | 56/34, 54/32.5, 48/29.5 and 46/27.5 | Seed house, same recipe as Tapestop. The dots hit the H2 group titles, so expect placement B (shrink inside the hit box) for the top row of each group. |
| **A2** | O-simpleAmbisonics, O-simpleWavetable, O-simpleBeatmaker, O-simpleDrumMachine, O-simpleReverb | 92/55 (11 dots), 54/32.5, 50/30, 48/29.5, 44/26.5, 40/24, 38/23 | Hero dials (92 px) take 11 dots plus the 90 px overrides. Beatmaker builds some knobs in JS (6 JS hits). |
| **A3** | O-ParametricEQ, O-MultiBandCompressor | 60/36, 44/26.5, 40/24, 28/16.5 | MBC: 39 dials in three sizes. Readouts sit close under the dials. |
| **A4** | O-Granulator, O-GranulatorInstrument | 58/35 | 64 dials each, grid cells with readouts at 0 px. Placement B is certain. Both consume reverb-unit (batch M). |
| **A-arc** | O-ReverseDelay | 62/37, 56/34, 46/27.5 | Ask the user first whether its value arc goes too (see open questions). |
| **B1** | O-Chorus, O-Detune, O-DigiDelay, O-Freeze, O-Prism, O-Strata | 64/38.5, 60/36, 52/31, 48/29.5, 44/26.5, 42/25, 16 (Detune) | Same recipe as O-Comp. Chorus has the same title/preset geometry as Comp, so expect its 48 px dials to draw at about 42. Prism and Strata share a layout (48 dials each). |
| **B2** | O-Bells, O-Lyrica, O-IntonationPad, O-MicrotonalSampler | 60/36, 52/31, 50/30, 44/26.5 | JS-built knobs: the rotation and dial markup are in JS. Bells / Lyrica FX tabs are unmeasured, so their probes must open the tabs. |
| **C1** | O-Bass, O-Bitrot, O-Emulator, O-Tremolo, O-Orbit, O-SpectralShaper | 65/39, 60/36, 58/35, 56/34, 55/33, 50/30, 40/24, 75-79 (SpectralShaper) | Conic without a stem: delete the conic background, add the module children, re-point whatever rotates. |
| **C2** | O-Formant, O-GrainScatter, O-TextureForge | 55/33, 48/29.5, 44/26.5, 38/23, 30/18 | Formant has 271 knob elements across tabs. TextureForge has 26 `rotate(` hits, which need care. |
| **D1** | O-Bassoon, O-Bowed, O-Contrabass, O-Reed, O-Wind | 70/42, 60/36, 55/33, 50/30, 30/18 | Physical-model family. The SVG `knob-svg` track/fill arc is removed, as for vine. 4 of 5 are Resources/ui roots. |
| **D2** | O-Gain, O-Polystutter, O-Texture | 64/38.5, 48/29.5, 42/25, 36/21.5, 32/19 | Gain's SVG path arc and dot. Polystutter has 48 small dials. |
| **M** | modules/effects/analog-eq-unit, compressor-unit, reverb-unit | – | Each draws its own knobs: one module upgrade each, then re-embed in the consumers (Marimba: all three; Granulator and GranulatorInstrument: reverb-unit). |
| **none** | O-FreqPulse, O-Octagon | – | – |
| **excluded** | O-AmbiComp | – | – |

## Deviations from Plan

### Auto-fixed issues

**1. [Rule 3 - Blocking] Probe used the generic stub's Map API**
- **Found during:** Task 2 before-probe.
- **Issue:** `window.__stubStates.sliders` is a Map, not an object (the plan wrote `sliders.threshold`).
- **Fix:** the scratch probe uses `.get('threshold')`. The probe is scratch only; no repo change.

**2. [Measurement] Tapestop's worst clearance is 1.8 px, not the planned 3.8 px**
- The planner did not render the motion pane, where the "MOTION" `.col-caption` sits above CONT_DEPTH.
- 1.8 px still meets the >= 1.0 px rule, so nothing was shrunk. The 1.05 hover lift brings that dot to about 0 px from the caption while the mouse is over the dial. It is raised as an open question rather than changed.

**3. [Process] Network-error resume**
- The first run was cut off after the gate-tree edits. All on-disk edits were re-verified (`bash -n serve-stub.sh`, the grep counts, the registry hunk list) before continuing.
- Nothing was committed before the cutoff. No work was redone.

### Not done here (by instruction)

- STATE.md, ROADMAP.md and the docs commit are left to the orchestrator.
- No plugin beyond the two tracers was touched. Task 3 changed no plugin files: `git status -- plugins` shows only the other session's O-AmbiComp changes.

## Known Stubs

None.

## Threat Flags

None. The only new surface is one exact-match getResource branch per tracer serving compiled-in CSS (T-261210-01, accepted).

## Left for a human DAW check

- Open both plugins in a DAW (Logic / Live) and check the dials read well at 1x on a real display.
- Check the WKWebView render of `repeating-conic-gradient` flutes at 28 px (O-Comp detector) against the headless Chromium render.
- Check that host automation moves the index: O-Comp eases it, O-Tapestop moves it instantly.

## User checkpoint

Look at these first:
1. O-Tapestop stop pane and OUTPUT column, 4x: `/Users/taylorbrook/Dev/VST-development/plugins/O-Tapestop/.planning/improvements/261210-fluted-dial/after-crop-stop-pane-4x.png` and `.../after-crop-output-col-4x.png`. Compare with `before-stop-free-en-4x.png`.
2. O-Tapestop motion pane (the 1.8 px case): `.../after-motion-free-en-4x.png`.
3. O-Comp main row and detector strip, 4x: `/Users/taylorbrook/Dev/VST-development/plugins/O-Comp/.planning/improvements/261210-fluted-dial/after-crop-main-row-4x.png` and `.../after-crop-detector-strip-4x.png`.
4. Hovered dials: `.../O-Tapestop/.../after-hover-MIX-4x.png` and `.../O-Comp/.../after-hover-threshold-4x.png`.

Open questions:
1. **Hover lift on seed-house plugins.** O-Tapestop's `.knob:hover` scale(1.05) now carries the dot scale too. At rest the closest dot is 1.8 px from the MOTION caption; on hover it is about 0. Should the hover keep lifting the whole knob (as shipped), lift only the body/cap (a CSS change in each plugin), or be dropped?
2. **O-Comp sizes.** Accept 46 px main and 28 px detector dials inside the unchanged 52 / 34 px click areas? The alternative is a different trade-off: a smaller scale radius at full dial size.
3. **O-Comp flute colour.** It uses its `--tan-hi` light flute with the module's wheat dark flute, because the page has no wheat token. Keep it, or map the dark flute to a Comp token?
4. **O-ReverseDelay's value arc** (CSS `--arc` ring, 1.23.0). Remove it as D-01 does for vine arcs, or keep it as the one exception?
5. **Batch order.** Proposed: 0 -> A1 -> A2 -> B1 -> C1 -> D1 -> A3 -> A4 -> B2 -> C2 -> D2 -> M -> A-arc. Change it?
6. **Census risk scale.** Nearly every plugin reads "high" because element boxes (full-width titles and labels) are conservative. Each batch should expect to pick per-class drawn sizes the way O-Comp did. Is placement B (a smaller drawn dial at the same centre) the accepted default for the whole rollout?

## Self-Check: PASSED

- FOUND: modules/ui/fluted-dial/{css/fluted-dial.css, tools/dial-scale.js, snippets/dial.html, snippets/getResource.cpp, module.yaml, README.md}
- FOUND commits on main: 6765f2f3, a63ca01a, 70d41f78 (`git rev-list --count 241a20cb..HEAD` = 3)
- FOUND: both screenshot folders. auval lists O-Tapestop-dev and O-Comp-dev. Both installed binaries contain `fluted-dial-pointer`.
