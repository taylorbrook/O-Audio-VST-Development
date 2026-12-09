---
phase: quick-261209-mey
plan: 01
subsystem: ui
status: complete
tags: [webview-ui, vu-meter, knobs, O-AnalogEQ, O-Marimba, looks-only]
requires: [O-AnalogSaturation 2.0.1-2.0.3 design (72def061)]
provides: [O-AnalogEQ 1.5.8 fan-window VU + fluted dual knobs, O-Marimba 1.16.6 fan-window VU + fluted knobs]
affects: [plugins/O-AnalogEQ, plugins/O-Marimba, PLUGINS.md]
tech-stack:
  added: []
  patterns: [non-rotating knob body with --knob-rot / rotating marker layer, SVG needle <g> rotated by CSS transform (transform-box view-box) to keep the 0.15 s transition, VU face dots placed on the meter's own linear law]
key-files:
  modified:
    - plugins/O-AnalogEQ/Source/ui/public/index.html
    - plugins/O-AnalogEQ/Source/ui/public/js/i18n.js
    - plugins/O-AnalogEQ/CMakeLists.txt
    - plugins/O-AnalogEQ/CHANGELOG.md
    - plugins/O-AnalogEQ/.planning/STATUS.md
    - plugins/O-Marimba/Source/ui/public/index.html
    - plugins/O-Marimba/Source/ui/public/js/app.js
    - plugins/O-Marimba/CMakeLists.txt
    - plugins/O-Marimba/CHANGELOG.md
    - plugins/O-Marimba/.planning/STATUS.md
    - plugins/O-Marimba/NOTES.md
    - PLUGINS.md
decisions:
  - "AnalogEQ fan face keeps the '10' numeral: the rendered 20/10 numeral gap measured 1.55 px (plan threshold 1.5 px)"
metrics:
  completed: 2026-12-09
  tasks: 2
actuals:
  tokens: 15238
  tasks: 2
  commits: 2
plan_head_before: e3d7b8ff249a3c5b68cabad4c08f652c364cbbf3
plan_head_after: dfa68b24bd5d9689a3c6f3c6bb0b18013b14a797
---

# Phase quick-261209-mey Plan 01: Fan-window VU + fluted dials port Summary

O-AnalogSaturation 2.0.1-2.0.3 fan-window VU meter (cream fan, green outline, dot scale, rust +3 dot, one-colour hairline needle, dial-cap hub) and fluted dot-scale dials ported to O-AnalogEQ 1.5.8 and O-Marimba 1.16.6. Both meter faces were redrawn for the plugins' existing linear -60..+3 dB law (sweep +/-37 deg), so the readings and ballistics are unchanged.

## Commits

| Task | Plugin | Commit | Files |
|------|--------|--------|-------|
| 1 | O-AnalogEQ 1.5.8 | 21dd5b25 | index.html, js/i18n.js (comment), CMakeLists, CHANGELOG, STATUS, PLUGINS.md row |
| 2 | O-Marimba 1.16.6 | dfa68b24 | index.html, js/app.js, CMakeLists, CHANGELOG, STATUS, NOTES, PLUGINS.md row |

No tags. Both commits are path-scoped (`-- plugins/<Name> PLUGINS.md`), the submodule guard passed and the index was empty at commit time. The other session's O-AmbiComp / registry / agent-memory changes were not touched.

## Render probe results (scratch Playwright scripts, generic UI stub, `__stubEmit('outputLevel', dB)`, 2.5 s settle)

Needle registration (needle angle from the computed transform vs the `data-db` dot angle about 45,70):

| Plugin | 0 dB | -20 dB | -60 dB | -100 dB snap |
|--------|------|--------|--------|--------------|
| O-AnalogEQ | 33.480 vs 33.481 (delta 0.001) PASS | 9.980 vs 9.982 (0.002) PASS | -37.000 vs -36.999 (0.001) PASS | -37.0000 PASS |
| O-Marimba | 33.480 vs 33.481 (0.001) PASS | 9.980 vs 9.982 (0.002) PASS | -37.000 vs -36.999 (0.001) PASS | -37.0000 PASS |

Clearances:
- AnalogEQ numerals (9 px line boxes): 60/40 4.46 px, 40/20 12.82, 20/10 1.55, 10/0 2.96. **"10" kept** (>= 1.5 px). VU dot/numeral intersections 0. 0/+3 dot edge gap 0.93 px (centre distance minus radii). Knob dots vs freq numerals / band labels / dB readouts: 0 intersections, min 1.51 px. Fan right edge x 869.5 of 920; ANALOG ends at x 695 against the fan's left edge at 758.5.
- Marimba numerals: 60/20 14.83 px, 20/0 7.80 px. Dot edge gaps: 0/+3 0.85 px, -5/0 2.92 px. Knob dots vs captions, readouts, waveform, velocity curve, tab bar, VU and tuning buttons: **0 intersections on SOUND and TUNING in en, fr and zh-Hans**; tightest is STRIKE's top dot vs the MALLET "50%" readout, 1.02 px (predicted 1.0). A4 REF min 10.64 px. Small knobs measure 48x48 at exactly the planned centres; OUTPUT 60x60 at 402,308.5. LEVEL label top 353 vs hub bottom 350.6.
- "60" vs resting needle: the probe measured the text's **line box** (10 px tall, taller than the glyph) corner at 0.76 px (AEQ) / 0.77 px (Marimba) from the needle axis, so the box sits about 0.1 px clear of the 1.3 px stroke edge. The plan's 2.0 / 1.9 px figures are for the glyph ink. At 4x the ink is visibly clear of the needle at rest in both plugins.
- Marimba EFFECTS tab: before and after screenshots are **byte-identical** (cmp) in en, fr and zh-Hans. The before set was also self-identical across two captures.

Interaction checks (scratch scripts):
- AnalogEQ: dragging the inner and outer rings turns only the marker layers (the body transforms stay `none`). Alt-click resets gain to 0.0 dB. No wheel handler on the knobs at HEAD, so no wheel change is expected.
- Marimba: dragging turns the indicator and leaves the body alone. Double-click opens value entry. The VU hover tip ("Level Meter") still shows with hover help on. In the stub, Alt-click and wheel changed nothing. Wheel has no knob handler at HEAD. The Alt-click handler is untouched but resets to `paramDefaults`, which the generic stub does not seed, so **Alt-click reset in the real plugin is not proven by this probe.**

## Gates (real output)

- `node scripts/check-ui-labels.js --plugin O-AnalogEQ` → `== ALL CHECKS PASSED ==` (exit 0)
- `node plugins/O-AnalogEQ/tests/ui_tip_render_check.js` → `== ALL CHECKS PASSED ==   (429 passed)`
- `node scripts/check-ui-labels.js --plugin O-Marimba` → `== ALL CHECKS PASSED ==` (exit 0)
- `node scripts/check-i18n.js --strict-v2` → `ALL CHECKS PASS — 50 localized plugin(s)` (run after each task)
- Both tasks' full `<automated>` verify chains printed `VERIFY ALL PASS` (exit 0).

## Build / install

- `./scripts/build-and-install.sh O-AnalogEQ` rc=0. It swept the alternate-variant `O-AnalogEQ.vst3` / `.component` and installed O-AnalogEQ-dev 1.5.8 (Info.plist: 1.5.8 for both AU and VST3). The embedded UI contains `VU_MIN_ANGLE = -37`. `auval -a`: `aufx OuAE OuDv - Ouaricon Audio Development: O-AnalogEQ-dev`. `auval -v aufx OuAE OuDv`: AU VALIDATION SUCCEEDED.
- `./scripts/build-and-install.sh O-Marimba` rc=0. Installed O-Marimba-dev 1.16.6 (AU and VST3 plists show 1.16.6) and the embedded UI is new. `auval -a`: `aumu OuMa OuDv - Ouaricon Audio Development: O-Marimba-dev`. `auval -v`: AU VALIDATION SUCCEEDED.
- Both builds waited until the other session's ninja/cmake run was idle.

## Deviations from Plan

1. **[Process] Statement order in the VU script (both plugins).** The `VU_*` consts now come before `currentVUAngle` / `targetVUAngle`, because those are initialised from `VU_MIN_ANGLE` (avoids a TDZ). Values and logic are as planned, and mapDBToAngle's code is byte-for-byte unchanged. In Marimba only its two comments changed, from +/-90 to +/-37 as the plan asked.
2. **[Comment] Marimba `--bg-cream` token comment** changed from "knob hub" to "knob cap highlight", because the hub it described is gone. The plan only named the comments for `--green-dark` / `--green-darkest`.
3. **[Rule 3 - tooling] My first Marimba build waiter matched its own shell command line** (pgrep -f on `build-and-install.sh`). I killed it before it ever started a build and replaced it with an exact-process waiter script. No build overlapped the other session's.
4. **AnalogEQ "before" 4x render** came from the v1.5.7 backup through a scratch repoRoot. Its 1x render is byte-identical to the 1x HEAD "before" render, so it shows the same page.

No functional deviations. No package installs.

## Screenshots (untracked, durable)

O-AnalogEQ: `/Users/taylorbrook/Dev/VST-development/plugins/O-AnalogEQ/.planning/improvements/261209-fan-vu-port/` — before-main-920x220.png, after-main-920x220.png, before-main-4x.png, after-main-4x.png, after-main-fr-4x.png, after-main-zh-Hans-4x.png, before-vu-crop-4x.png, after-vu-0dB-4x.png, after-vu--20dB-4x.png, after-vu--60dB-4x.png, after-vu--100dB-4x.png, before-knobs-crop-4x.png, after-knobs-crop-4x.png.

O-Marimba: `/Users/taylorbrook/Dev/VST-development/plugins/O-Marimba/.planning/improvements/261209-fan-vu-port/` — before-sound-600x400.png, after-sound-600x400.png, before-sound-4x.png, after-sound-4x.png, after-sound-fr-4x.png, after-sound-zh-Hans-4x.png, after-sound-vu-0dB-4x.png, after-sound-vu--20dB-4x.png, after-sound-vu--60dB-4x.png, before-tuning-4x.png, after-tuning-4x.png, before-effects-600x400.png, after-effects-600x400.png.

## Left for a human DAW check

- Open both plugins in a DAW (AU and VST3). Check the needle moves smoothly with programme material and with the 0.15 s transition in WKWebView, and check the knob markers track host automation.
- Alt/Option-click reset on Marimba knobs, in the real host (the stub cannot prove it).
- A visual taste check of the 112 px AnalogEQ fan. The window sits in the upper part of the slot, with the hub and LEVEL caption below it, as designed.

## Known Stubs

None.

## Self-Check: PASSED

- Commits 21dd5b25 and dfa68b24 are ancestors of HEAD; `git rev-list --count e3d7b8ff..HEAD` = 2.
- All modified files listed above exist; screenshot folders exist with 13 files each.
