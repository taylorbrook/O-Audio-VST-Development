# O-DigiDelay Changelog

All notable changes to this plugin will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [1.9.6] - 2026-12-22

**The reported tail now covers every echo.** Audio is bit-identical to 1.9.5. No parameter, preset or state change.

### Fixed

- **With Feedback below 1 %, the plugin reported no tail** (review O-DigiDelay-1), although its one echo arrives up to 2.02 s after the input. A host that trusts the value could cut that echo at the end of a bounce or when it suspends the plugin. It now reports 2.05 s. This affected the factory presets Subtle Doubler and Haas Widener.
- **At higher Feedback the reported tail was one repeat short.** The first echo is not scaled by Feedback, and the estimate left it out; it also ignored Spread and Mod. At 10 % it reported 6.0 s where the longest render takes 8.06 s to fall to -60 dB; it now reports 8.14 s. The default 30 % goes from 11.5 to 13.7 s.

The value still assumes the longest delay time, so it stays right when Time, Spread, Mod, Division or the tempo changes after the host has read it. The 30 s cap stays, and is reached from about 61 % Feedback (was 63 %).

### Testing

- New `tests/tail-gate`: renders a pulse and compares the last output above -60 dB with the reported tail, across Feedback, Time, Spread, Mod, sync, sample rates, mono and stereo, changes made after the host has read the value, and the 24 factory presets at 30, 60 and 120 BPM. Fails on 1.9.5, passes on 1.9.6.
- 384 renders (24 presets, 4 sample rates, mono and stereo, 2 block sizes, with automation and bypass) hash the same as 1.9.5.

## [1.9.5] - 2026-12-11

**New dials. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- All 6 dials are now the suite's fluted dial from the shared fluted-dial module 1.2.0: fluted rim, smooth cap, ink index line, printed dot scale with larger dots at minimum, centre and maximum. The rim and cap stay still; only the index turns. It replaces the vine value arcs.
- The dials draw at 50 px at the same centres inside the unchanged 60 px click areas, so the printed scales clear the caption chips above them.
- Until the host has sent its first values a dial points at minimum, as the empty arc did.
- Captions, readouts and click areas do not move.

### Testing

- check-ui-labels 130 PASS (unchanged from 1.9.4); ui_tip_render_check 300 passed (unchanged); check-i18n --strict-v2 passes.
- Renders at the shipping frame (700 x 196), 1x and 4x, in en / fr / zh-Hans, at rest and in all 2 gate states: every box outside the dials moves 0 px; the closest dot sits 1.8 px from the Spread caption chip (top dot).
- Drag, double-click value entry (readout and dial), Alt-click, the wheel and the arrow keys on Time and Feedback give the same values as 1.9.4; host values put the index at -135 / -67.5 / +135 deg for 0 / 0.25 / 1; no dot moves on hover or press.

## [1.9.4] - 2026-11-03

O-DigiDelay now uses the shared preset-manager module (1.1.1) instead of its own older copies. No DSP or parameter change. Factory presets, user presets and saved sessions load with the same values as 1.9.3, and bypass is still never saved in or applied from a preset.

### Fixed

- **The preset bar no longer waits forever if the WebView bridge is missing.** It stops after 5 seconds and logs an error.

### Changed

- `OuariconPresetManager.h` and `preset-manager.js` now come from `modules/persistence/preset-manager`. The two things the local copy did that the module did not are kept. Bypass stays out of presets through `setExcludedParameters`. The IN-07 apply rules move into the module as `setValidatedApply` (1.1.1): a host gesture around each set, values clamped, and a non-number value loads as the default.

## [1.9.3] - 2026-10-26

French typography fix (ui-hardening-phase0). No DSP, parameter, preset or state change.

### Fixed

- The French save-preset prompt ("Nom de ce préréglage :") now has a non-breaking space before the colon, so the colon can never wrap onto its own line. The fr-lint T4 finding was masked while the UI Static Gates CI was red.

## [1.9.2] — 2026-10-19

### Changed

- **Double-click a dial to type a value** — Enter or click away applies, Esc cancels. **Alt/Option-click resets** a control to its default (neither gesture did anything before). Time takes ms (or `1.2 s`); with Sync on it takes a division name (`1/8D`, `1/16(5)`, or just `8T`), and Alt-click resets the division.
- The Alt-click default comes from the plugin itself through a new `getParameterDefaults` native function, so it always matches the parameter's real default.

## [1.9.1] - 2026-10-04

Readability pass. UI only; no parameter, range, preset or state change.

### Changed

- **Every text run is larger.** Knob and SYNC captions 9 -> 12 px, knob
  readouts 11 -> 14 px, OUT caption 9 -> 12 px, SYNC face 9 -> 11 px, preset
  name 11 -> 13 px, Load/Save 9 -> 11 px, preset arrows 12 -> 14 px, dropdown
  header/rows 9/10 -> 11/12 px, settings captions and controls 9 -> 11 px,
  tooltip body/title 11/9 -> 12/11 px, footer 9 -> 11 px, title 16 -> 17 px.
- **Text is darker.** `--ink` #3C2F2F -> #1E1614. The footer moves from
  `--walnut-dark` to `--ink`; the dropdown header and empty row from
  `--text-walnut-mid` to `--walnut-dark`; the tooltip title from `--leaf-dark`
  to `--olive-ink`.
- **Boxes widened to hold the larger captions:** Load/Save pin 62 -> 74 px
  (CHARGER is the binding caption), SYNC toggle 50 -> 64 px, settings popover
  pin 170 -> 196 px, hover-help switch min-width 42 -> 48 px, OUT container
  38 -> 50 px (left 635 -> 629, so the meter stays at x 645).
- **`.knob-container` pinned to 60 px.** At 12 px FEEDBACK (66.8 px) is wider
  than the knob, so the shrink-to-fit container shifted the knob 3.4 px between
  languages (check-ui-labels [7]). Pinned, a wide caption overhangs evenly.
- **Header right inset 66 -> 74 px** so the 12 px SORTIE above the meter
  clears the preset bar (check-ui-labels [8b]).

### Testing

- check-ui-labels, check-i18n and tests/ui_tip_render_check.js all green in
  en / fr / zh-Hans at the shipping 700 x 196 frame.

## [1.9.0] - 2026-09-30

Factory bank grows from 12 to 24 presets, and now ships with the plugin.
No parameter, range or state format changed.

### Fixed

- **The factory bank never shipped.** The 12 factory presets existed only as
  hand-written JSON on the development machine
  (`~/Library/O-DigiDelay/Presets/Factory/`). The processor never called
  `initializeFactoryPresets()`, so an install from a release had none. The
  bank is now defined in `PluginProcessor.cpp` and written on first run.

### Added

- **`initializeFactoryPresets()`.** Presets are written in real units (ms, %,
  division name) and normalized through each parameter's own
  `convertTo0to1`, so no hand-typed normalized values can drift from the
  layout.
- **The `.factory-version` sentinel (ported from preset-manager module
  v1.0.9, WR-04)** in the vendored `OuariconPresetManager.h`. The factory
  files are rewritten only when the plugin version changes, not on every
  processor construction. Factory names are sanitized like save/load/delete.
- **12 new factory presets:**
  - Rhythmic: Quarter Note Echo (1/4), Sixteenth Stutter (1/16), Dotted
    Quarter Space (1/4D), Sixteenth Triplet Roll (1/16T), Quintuplet
    Scatter (1/8(5)).
  - Dub / runaway: Dub Throw (1/4D, 82 %), Runaway (375 ms, 92 %), Endless
    Repeats (1/4, 95 %, the DSP clamp).
  - Texture / mod: Haas Widener (8 ms, R +12 ms), Slow Chorus (18 ms, mod
    60 %), Resonant Comb (12 ms, about 83 Hz, 80 %), Cathedral Wash
    (1900 ms, 85 %, full spread).

### Changed

- The existing 12 presets keep their sound. Their free times are rounded to
  the whole millisecond (500.75 -> 500 ms, for example; every change is under
  1 ms), and synced presets store 500 ms as the TIME value that applies when
  SYNC is switched off.

## [1.8.1] - 2026-09-30

Info-tier sweep of the 2026-09-30 review (CODE_REVIEW.md IN-01..IN-09, IN-11,
IN-13..IN-15). PATCH: no parameter, range or state format changed. IN-10, IN-12
and IN-16 are feature-sized and stay open.

### Fixed

- **IN-01: the mod LFO swept 440 -> 0.3 Hz for 50 ms after load.**
  `dsp::Oscillator`'s frequency smoother starts at 440 Hz, and
  `setFrequency(0.3f)` ramped down from there. It is now
  `setFrequency(0.3f, true)`.
- **IN-02: the triplet factors were rounded.** 0.667, 0.333 and 0.167 are now
  exactly 2/3, 1/3 and 1/6. At 1/16T and 120 BPM the repeats drifted about
  0.2 ms per repeat off the grid.
- **IN-03: the tail estimate was not a decay time.** `getTailLengthSeconds`
  used `2 s / (1 - fb)`, which is 2.86 s at the default 30 % feedback. It now
  returns the time to -60 dB at the longest repeat, `2 s * ln(0.001) / ln(fb)`,
  still capped at 30 s: 11.5 s at 30 %, 19.9 s at 50 %, and the cap from about
  63 %. The 0.95 feedback clamp and the 0-100 % range are unchanged. The inert
  top 5 % is now documented in NOTES.md, because rescaling the range would
  change every saved preset.
- **IN-07: preset apply gaps.** `applyPresetJson` now walks the processor's
  parameters instead of the JSON's keys. A parameter the preset omits, or
  whose value is not a number or bool, goes to its default instead of keeping
  the previous sound. Each set is wrapped in a begin/end gesture, and values
  are clamped to 0..1. `bypass` is still never applied from a preset. All 12
  factory presets carry all 8 parameters, so they load exactly as before. The
  Save dialog now reports the name the manager stored (sanitized, "A/B" ->
  "A_B") instead of the raw text, so the bar matches the list and ◀▶ can find
  it.
- **IN-08: the readouts flashed "1 ms / 0%" on open.** A JUCE slider state
  reads 0 until the backend's first `propertiesChanged` + `valueChanged` pair
  arrives. The knob setup now leaves the markup defaults in place while
  `properties.parameterIndex === -1`. The first real value snaps the arc into
  place instead of sweeping it up from 0.
- **IN-09: the dropdown list and ◀▶ disagreed.** `showPresetDropdown` now
  awaits `presetManager.refresh()` before building the list. A token drops an
  open that a hide overtook mid-await.
- **IN-11: the meter did redundant work.** `updateLEDMeter` returns early when
  the lit count has not changed, and the editor timer skips
  `evaluateJavascript` while the WebView is not showing. The `presetChanged`
  push logic is untouched.
- **IN-15: the delay lines allocated a channel they never used.** Each
  `DelayLine` is now prepared from a copy of the spec with `numChannels = 1`,
  since only channel 0 of each is pushed or popped. The LFO keeps the bus
  spec. This saves about 390k floats per line at 192 kHz.

### Changed

- **IN-13:** three stale comments said `languageIndex()` maps "anything not
  fr" to 0 and the stored code is "en"/"fr". They now name zh-Hans -> 2. The
  code was already correct.
- **IN-04, IN-05, IN-06, IN-14:** resolved by documentation in NOTES.md
  (Known Issues). These cover the tape-like glide on time changes, the
  2000 ms sync clamp, sync with no host tempo, and the suite-wide
  cross-thread state pattern.

### Testing

- Build and install succeeded. `auval -v aufx OuDD OuDv`: AU VALIDATION
  SUCCEEDED.
- pluginval strictness 10 (VST3, `--skip-gui-tests`): SUCCESS.
- `check-i18n`: ALL CHECKS PASS (44 localized plugins).
  `check-ui-labels --plugin O-DigiDelay`: ALL CHECKS PASSED.
  `tests/ui_tip_render_check.js`: 300/300.
- Backup: `backups/O-DigiDelay/v1.8.0/`.
- Deferred: IN-10, IN-12, IN-16 (see NOTES.md, Known Issues).

## [1.8.0] - 2026-09-30

Resolves the Critical and Warning findings of the 2026-09-30 full-plugin review
(CODE_REVIEW.md: CR-01, WR-01..WR-10). MINOR because WR-01 adds a parameter.
No existing parameter ID, range or type changed. The new `bypass` parameter is
appended last, so earlier sessions and presets load unchanged, with bypass off.

### Added

- **Spillover bypass (WR-01).** NOTES.md advertised "delay tail continues on
  bypass", but there was no `getBypassParameter()` and no
  `processBlockBypassed` override. JUCE's default passed the input through
  and froze the delay lines, so the repeats stopped dead. There is now an
  `AudioParameterBool` "bypass", returned from `getBypassParameter()`, so the
  host's bypass switch drives it. While it is on, a 20 ms ramp takes the
  delay-line input to 0 and the dry signal to unity. Wet level and feedback
  are untouched, so the tail rings out at the level it had.
  `processBlockBypassed` runs the same path. Verified with an offline render
  (VST3, 200 ms / 50 %): echoes after bypass are bit-identical to the
  unbypassed render, and a burst played during bypass passes dry and is never
  delayed. `bypass` is excluded from preset save and apply in
  `OuariconPresetManager.h`, so a preset saved while bypassed cannot bypass
  the plugin on load.

### Fixed

- **CR-01: the Save dialog used the editor after it was freed.** The
  self-deleting `AlertWindow`'s modal callback captured a raw `this` and the
  WebView's `complete`. Closing the plugin window while the name prompt was
  open, then pressing Save or Cancel, read `processorRef` from a freed editor
  and called into a destroyed `WebBrowserComponent`. The callback now holds a
  `SafePointer` to the editor and returns while it is null, and it calls
  `complete` only while the editor lives. The editor watches the dialog
  through a `SafePointer<AlertWindow>` and dismisses it in its destructor.
- **WR-02: the first block ramped from the constructor defaults.**
  `SmoothedValue::reset()` snaps *current* to *target*, and on the first
  `prepareToPlay` the target was still the constructor literal (dry 1.0,
  wet 0.3, and so on). A Dry 0 / Wet 100 session therefore leaked dry signal
  that faded out over the first 20 ms of every first playback or bounce.
  `prepareToPlay` now arms a snap, and the first processed block calls
  `setCurrentAndTargetValue` with the live values. The synced time is
  included, because the play head is only valid inside processBlock.
  Offline: the first 480 ms at Dry 0 is silent (−240 dB).
- **WR-03: the knob arcs drew 90° at 0 and a closed ring at 100 %.** The
  markup's `stroke-dasharray="157.08"` (dash = gap = circumference) did not
  match the JS offset math, which assumed a 117.81 dash. The dasharray is now
  `117.81 314.16` (one 270° dash, then a gap longer than the circle). The
  sweep start moves from 10:30 to the conventional 7:30 (`rotate(135deg)`),
  so the gap is at the bottom. Headless renders: 0 % draws nothing, 50 % runs
  7:30 → 12, and 100 % runs 7:30 → 4:30.
- **WR-04: the last dropdown row sat outside the 196 px frame.** The list
  opens at y 38, and `max-height: 180px` ended it at y 218 inside a clipping
  `.container`. It is now `150px` (ends at y 188). With 14 rows scrolled to
  the bottom, the last row ends at y 186.
- **WR-05: mouse-wheel moves sent no automation gesture.** Each wheel burst
  is now one gesture: the first event calls `sliderDragStarted()`, and 150 ms
  of wheel inactivity calls `sliderDragEnded()`. Touch and Latch automation
  now records wheel moves.
- **WR-06: a sync-mode TIME drag opened its gesture on `time`.** The values
  went to `division`, so in Touch or Latch the Time lane was overwritten for
  the whole drag. A sync drag no longer starts or ends a gesture on `time`.
- **WR-07: the preset name went stale after a host restore.** A host preset
  recall, an A/B compare or an undo went through `setStateInformation`, which
  rewrote the preset name, and the page was never told. The processor now
  bumps a state revision counter. The editor's 30 Hz timer emits
  `presetChanged` when the counter moves and the WebView is showing, and the
  page re-reads the name and list.
- **WR-08: the output meter read 6 dB low in mono.** It averaged L and R, and
  a mono layout never writes R. The processor now zeroes the right snapshot
  when there is no right channel and publishes the active channel count, and
  the editor averages over that count. Stereo metering is unchanged.
- **WR-09: hover tips came back during a knob drag.** The `pointerover` and
  `pointermove` handlers now return while `dragState.isDragging` is set.
- **WR-10: the native Save dialog was English-only.** The page now passes the
  title, prompt, Save and Cancel strings to `savePresetWithDialog`, taken
  from four new `js.*` entries in `i18n.js` (same shape as O-Formant's). No
  French or Han literal is added under `Source/`. The prompt's French and the
  full-word "Enregistrer" are machine-drafted (`reviewed: false`), and the
  zh-Hans prompt is `reviewed: 'mt'`.

### Testing

- Build and install succeeded. `auval -v aufx OuDD OuDv` passes and lists
  `Bypass`. pluginval strictness 10 (VST3) reports SUCCESS.
- `check-i18n` passes on all 44 localized plugins, and
  `tests/ui_tip_render_check.js` passes 300/300.
- The offline pedalboard renders for WR-01 and WR-02 are described above.
- Regression baseline: `backups/O-DigiDelay/v1.7.0/`. No automated
  baseline-vs-current regression suite exists for this plugin.
- Not selected: IN-01..IN-16. Swept in 1.8.1, except IN-10, IN-12 and IN-16.

## [1.7.0] - 2026-09-27

UI pass R4/R5 from review 260924-nho: palette tokens, a paper wash, opaque
control fills, caption chips over the butterfly echoes, the 9px floor and the
bundled EB Garamond face. MINOR because colour, face and two sizes visibly
change. No DSP, parameter, range, state-format or i18n-key change. The knob
interaction JS is untouched, so keyboard/ARIA knobs (R7) remain open.

### Changed

- **Palette tokens (R4).** The page `<style>` had 0 custom properties and 47
  hex literals. It now opens with a `:root` block, and no hex literal remains
  outside it. Palette washes read `rgba(var(--x-rgb), a)`; black drop shadows
  stay literal. The one colour in JS (the "no presets" row's inline `#888`,
  3.3:1) moved to a `.preset-dropdown-item.empty` rule in `--text-walnut-mid`.
- **Paper wash.** `.paper-background` lays `--paper` at 0.40 over
  `paper1.jpg`, the same wash O-Lyrica and O-Polystutter carry. Bare, the JPG
  renders at a median of `#C3985F` with stains near L 0.25. The container's
  fallback colour is now the washed median `--paper-ground #D7B78D`.
- **Opaque control fills.** The preset bar, `< >`, LOAD/SAVE, the preset name,
  the gear and the SYNC toggle were sage/olive/cream at 0.25–0.8. On the
  stained paper and the echoes the same ink read 2.6–4.0:1 depending on what
  was underneath. Each fill is now the original rgba pre-composited over
  `--paper` (`--bar-fill`, `--btn-fill`, `--nav-fill`, `--gear-fill`,
  `--toggle-off`/`--toggle-on`, plus their hover and open states). The preset
  bar reads paler than before because it no longer takes on the stain.
- **Caption chips.** Knob captions, readouts, SYNC, OUT and the footer sit on
  the butterfly feedback echoes, whose darkness is set by FEEDBACK × WET. At
  full feedback and wet, 20 copies at full opacity put engraving behind every
  caption (TIME readout 2.11:1, OUT 2.40:1), so no ink colour could hold a
  fixed ratio there. Each now sits on a text-hugging `--chip` (paper at 0.8),
  widened 3px per side by offset box-shadows so layout does not move. To make
  the chip hug, `.knob-label` (60px), `.led-meter-label` (38px) and
  `.knob-value` (`min-width: 60px`) became `fit-content`. Their containers keep
  their widths, so every knob, readout and the meter stay where they were.
- **Footer.** Ink at 0.4 (1.59:1) is replaced by `--walnut-dark` on one chip.
  The box is `max-content`, centred between `left: 0` and `right: 0`.
- **9px floor.** The version label and the preset-dropdown header go 8 → 9px.
  The header's colour moves from `--walnut` (3.70:1) to `--text-walnut-mid`,
  and its zh line-height pin goes 1.125 → 1, keeping the same 9px content box.
- **Bundled EB Garamond (R5).** `modules/ui/eb-garamond` is direct-embedded: 4
  SOURCES in `OuariconDigitalDelay_UIResources` and 4 `url ==` `getResource`
  branches. The stylesheet is linked before the page `<style>`, and
  `--font-serif` replaces the nine `Garamond, 'Times New Roman'` stacks. CDP
  `getPlatformFontsForNode` resolves every Latin run to EB Garamond and the
  Han runs to PingFang SC. The ⚙ glyph is in neither face and falls back to a
  system symbol font, as it did under Times.

### Testing

- **Pixel probe** (text hidden, transitions off, 2× screenshot, worse of the
  p5/p95 luminance under each glyph band). It runs 6 states (default, echoes
  at maximum with long and short time, SYNC on, settings popover, preset menu)
  in en, fr and zh-Hans. Before: **296/444** text nodes below AA, min
  **1.59**, 21 under 9px. After: **0/444**, min **4.84**, 0 under 9px.
- **`measure-ui --contrast`**: 3/31 → **0/31** below AA per language, min
  2.15 → 5.21. Under 9px: 2 → 0.
- `check-ui-labels` (en/fr/zh-Hans): pass, 130 PASS lines before and after.
  `check-i18n`, `i18n-fr-lint`, `i18n-zh-lint` and
  `tests/ui_tip_render_check.js` (300 checks): pass. `check-ui-canon` still
  reports the pre-existing preset-manager fork.
- Build + install (VST3/AU, `-dev`): pass. `auval -v aufx OuDD OuDv`: pass.
  BinaryData carries the css and all three woff2 faces.

### Not changed

- **The knob rings are unchanged.** The vine (`#5A7A6A`) and track (walnut at
  0.3) fall below WCAG 1.4.11's 3:1 non-text ratio on the washed paper. They
  are the page's signature look, so this pass left them alone.

## [1.6.0] - 2026-09-05

**Simplified Chinese.** Every caption, hover-help body and accessible name now
renders in `zh-Hans` alongside English and French — 36 entries, 46 emitter rows.
MINOR: a language is added and two English hover-help bodies are corrected; no
parameter, range, type or state format changed, and no DSP was touched.

### Ships in this release

**This is the first release since v1.2.12 (2026-08-02), and the download contains
versions 1.3.0 through 1.6.0.** The five versions between them are not described
below; each has its own section further down this file.

- **v1.3.0 — the page speaks French.** Every visible caption keyed and given an
  English and a French string — the six knob captions, the sync caption and both
  of its faces, the output-meter caption, the two preset buttons and the preset
  dropdown's written strings — selectable from a gear popover in the bottom-left
  corner; the choice persists with the session as a non-parameter `uiLanguage`
  property on the APVTS state tree, deliberately not an automatable parameter.
  Also corrected a defect present since v1.0.0: `.led-meter-label` was 18px wide
  while the English word "OUT" renders 20.91px, painting 2.91px outside its own
  content box.
- **v1.4.0 — hover-help, in both languages.** Nine tooltips — the SYNC toggle,
  all six knobs, the settings gear and the language selector — and the
  cursor-following renderer to paint them, which this page did not previously
  have. `.tooltip` is capped at 300px rather than the suite's usual 250px: this
  frame is 700 x 196, short rather than narrow, so the wider cap converts longer
  French into width instead of the height 196px cannot spare.
- **v1.4.1 — French copy revised** against the suite glossary, which went from 40
  lint findings to 0: SPREAD reads ÉTAL., WET reads TRAITÉ, TIME reads DURÉE and
  the preset Save button reads ENREG, plus typographic apostrophes, no-break
  spaces and a LOAD button whose French accessible name finally contains its own
  caption (WCAG 2.5.3). `<html lang>` now follows the selector, so assistive
  technology reads the page in the language it is displayed in.
- **v1.5.0 — a switch for the hover help.** A second row in the settings popover;
  the tooltip layer could not previously be turned off. Default ON, so an
  existing user's plugin behaves exactly as it did.
- **v1.5.1 — the French caption for that surface became `Infobulles`**, the noun
  French DAW and OS interfaces use, with every sentence re-agreed from feminine
  singular to feminine plural.

Everything below describes v1.6.0 only.

### Added

- **`zh-Hans` on all 36 entries.** `LANGUAGES` reads three, the selector carries
  a third `<option>` written as numeric character references
  (`&#31616;&#20307;&#20013;&#25991;`), and `PluginProcessor.h`'s
  `languageCode` / `languageIndex` codec is three-way and pure ASCII.

  **DISCLOSED QUALITY LEVEL: `reviewed: 'bt'`, not `'native'`.** This project
  has no native Chinese reader, so the ship bar for the Chinese rollout is a
  BACK-TRANSLATION: an independent pass that has never seen the English source
  renders the shipped Chinese back into English, and the drift is read in a
  language this project can read. **Every one of the 46 rows was carried through
  that pass and read**, with `--verbose` rather than the twelve the default view
  prints.

      forward   claude-opus-5 forward draft, quick task 260905-acr, 2026-09-05
      reverse   claude-sonnet-4-5, fresh non-interactive session, no tools,
                cwd outside the repo, 2026-09-05

  `reviewed: 'native'` stays OPEN and is printed by the lint's R1 rule on every
  run. Nothing here has been read by a native speaker.

  Every drift was accepted with a written reason; none could send a reader to a
  different control, which is the discriminator. The recurring shape is
  ABBREVIATION EXPANSION and is not a defect: this page's captions are
  all-caps abbreviations — MOD, SPREAD, OUT — and Chinese has no equivalent
  two-glyph abbreviation convention, so the round trip spells them out
  ("Modulation", "Widen", "Output") while the zh the user actually reads is
  correct.

  `spread` carries two glossary roots and took the listed alternate 展宽 rather
  than 扩散, which is reverb DIFFUSION — the same rendering O-IntonationPad's
  stereo spread took in the same wave, so one idea reads as one word across the
  suite.

- **A CJK font tail on all nine font stacks**, placed BEFORE the trailing
  generic. Chromium resolves a bare generic against the document's `lang`, so
  under `zh-Hans` it is already a Chinese face and a tail written after it is
  never consulted. **This is the only plugin in its wave that needed the tail
  and nothing else:** all nine stacks already named `'Times New Roman'` ahead of
  the generic, so none of its Latin was ever exposed to the document language.
  Verified by computed style with the page in Chinese: 22 Han-bearing nodes of
  65 visible, all 22 through a PingFang SC stack.

### Fixed

- **Two hover-help bodies asserted things that were no longer true**, in English
  and in French both. The gear body said the settings panel holds nothing
  besides the interface language — true when written, false since the
  hover-help switch landed in the same panel — and the language body spelled out
  the two languages the selector then held. Both clauses are DELETED rather than
  extended: an enumeration is false again the next time a row or an option
  lands, which is exactly how both of these broke.

- **Seven elements grew 2 to 3 px on the Chinese arm** from `line-height:
  normal`, which is not a number — it is whatever the resolved face calls its
  natural line box, and the resolved face changes with the document language.
  Each leaf is now pinned to its own measured English box, unitless and scoped;
  every pin is a no-op in English and French.

- **`tests/ui_tip_render_check.js` named its own languages and asserted a
  direction.** It iterated a three-element array literal, which is the spelling
  the repo-wide inventory grep cannot see, so it was invisible to that census as
  well as to itself. And its assertion `[5]` required the non-English pass to be
  strictly TALLER — true for French, **false for Chinese, which says the same
  thing in fewer glyphs and SHRINKS the tip**: measured here, SPREAD 92 → 77,
  WET 92 → 77, DRY 92 → 77. The old line would have hard-failed the Chinese arm
  on a page where nothing was wrong. The list is now derived from the table's
  own `LANGUAGES` export behind a derive-or-abort guard — an empty list exits
  non-zero rather than walking zero languages and reporting green — and the
  assertion now requires a DIFFERENCE in either direction, per non-English
  language. The gate runs 300 checks where it ran 186.

### Verification

`check-i18n` exit 0; `check-ui-labels` exit 0 with 0 FAIL on the English, French
and Chinese arms; `i18n-zh-lint` 0 findings and `BELOW SHIP BAR 0` — authored
under that lint as a **gate** rather than a report, flipped earlier in the same
task; `i18n-fr-lint` exit 0; the tip gate 300 PASS. Zero Han characters anywhere
under `Source/**`, with the positive control fired on the same run.
`auval -v aufx OuDD OuDv` AU VALIDATION SUCCEEDED.

## [1.5.1] - 2026-09-03

The French rendering of the hover-help surface changes suite-wide (task
260903-ukp; O-Gain 1.3.3 was the tracer). PATCH: French strings and source
comments only — no parameter, range, type or state format changed.

### Changed

- **The French caption is now `Infobulles`** (feminine plural). The superseded
  rendering named the ACTION — help on hover; *infobulle* is the noun French
  DAW and OS interfaces use for the surface itself. The glossary root moved
  with it, ROOT-ONLY: `scripts/i18n-fr-glossary.js` now reads
  `'hover help': ['infobulles']` and
  `'toggle hover help': ['activer ou désactiver les infobulles']`, with the old
  rendering REMOVED rather than kept as an accepted alternate — so a plugin
  drifting back is a red G1 gate, not a silent pass.
- **Every sentence re-agreed from feminine singular to feminine plural**, not
  substituted: `cette …` → `ces infobulles`, `l’…` → `les infobulles`,
  `de l’…` → `des infobulles`, `toute l’…` → `toutes les infobulles`,
  `Une fois désactivée` → `Une fois désactivées`; the distributive `chaque …`
  → `chaque infobulle` is the one place the new term stays singular.
  Bare back-references that carried no occurrence of the old phrase — clauses
  reading *le réglage de l’aide*, *l’état de l’aide*, *son affichage ou non*,
  and the pronouns in *Lorsqu’elle est désactivée … la réactiver* — were
  rewritten too. A regex pass would have left every one of them pointing at an
  antecedent that no longer exists.
- Every changed body was read by the developer at a blocking checkpoint
  *before* it was written, so each ships `reviewed: true` legitimately and the
  repo-wide unreviewed-French TOTAL stays at 0.


## [1.5.0] - 2026-09-03

A switch for the hover help. The tooltip layer this plugin already had could
not be turned off; twenty of the suite's forty-three plugins already carried
that switch and twenty-three did not. This closes one of the twenty-three.

### Added

- **A hover-help switch in the settings popover.** `#tips-toggle`, a second
  `.settings-row` under the language selector, on the newer `#tips-toggle` /
  `label.hoverHelp` convention rather than the older `#help-toggle` spelling.
  It gates the tooltip renderer's own `show()` — a delegated renderer has no
  bindings to unbind — and persists under the localStorage key
  `odd.tipsEnabled`.
- **`data-tip-always` on `#gear-btn` and on `#tips-toggle`, and on nothing
  else.** Those two controls are the ones that REACH and RESTORE the help
  layer, so they keep explaining themselves while it is off. `#lang-select`
  deliberately does not carry it: it is only reachable through the gear, which
  already explained itself on the way in.
- **Five i18n keys, four of them settled roots copied rather than authored.**
  `label.hoverHelp`, `ui.on`, `ui.off` and `aria.helpToggle` take the French
  glossary roots verbatim from `scripts/i18n-fr-glossary.js` — *Aide au survol
  / Marche / Arrêt / Activer ou désactiver l'aide au survol*. The fifth,
  `tip.tipsToggle`, is the tooltip's own title and body.

### Measured

- **The second row costs nothing.** With the popover forced open it occupies **y 109.2..164, 170 x 54.8 px — byte-identical in English and French** — inside a 700 x 196 frame, clearing the frame's top by 109 px. The switch face measures **42.00 x 14.80 px in both languages**: *On* and *Marche* both fit inside the 42 px floor.
- **The switch's face is a `min-width: 42px` floor, not a pinned width**, so a
  longer French face grows LEFTWARD into slack the popover already has. The row
  is `space-between` and the button is a `[data-i18n]` node, so nothing the
  geometry gate measures moves. `check-ui-labels` [7] reports **0 non-label
  elements displaced** between English and French, and the visible element set
  identical in both.
- Every declaration in `.settings-toggle` above the four switch-specific ones
  is **copied from this page's own language `<select>`** — its font stack, ink,
  plate, hairline and radius — so the two controls in the popover match by
  construction rather than by a second designer re-deciding them.

### Decided

- **Default is ON.** The previous version showed hover help unconditionally, so
  ON is the setting that leaves an existing user's plugin behaving exactly as
  it did. Default OFF would additionally have made `boot-all-uis --strict-tips`
  measure an empty tip surface and call it correct.


## [1.4.1] - 2026-08-31

French copy revised. Stage N of the repo-wide i18n rollout.

### Changed

- **20 French entries revised** against the suite glossary
  (`scripts/i18n-fr-glossary.js`) and its lint, which went from 40 findings to
  0 (`--strict` exit 0). Eight terminology changes, nine typographic, three of
  meaning. The visible ones: the SPREAD knob reads **ÉTAL.** rather than ÉCART
  (*Écart* is the suite's word for detune, and *Étalement* at 60.47 px does not
  fit a 60 px caption box), the WET knob reads **TRAITÉ** rather than EFFET,
  the TIME knob reads **DURÉE** rather than TEMPS, and the preset bar's Save
  button reads **ENREG** rather than SAUVER (*Sauver* is a calque;
  *Enregistrer* needs 66.52 px in a 48 px box). Straight apostrophes became
  typographic ones throughout, and no-break spaces now sit before `:`, `;`, `%`
  and between every number and its unit, so a French body no longer breaks a
  line in front of a punctuation mark or between "15" and "ms".
- **The French accessible name of the preset LOAD button now contains its own
  caption.** It read "Ouvrir un préréglage depuis un fichier" under a button
  captioned CHARGER, so a voice-control user saying the visible word did not
  hit the button (WCAG 2.5.3, label in name). It now reads "Charger un
  préréglage depuis un fichier". The Save button's abbreviation ships without a
  trailing period for the same reason — `Enreg` is a stem of "Enregistrer les
  réglages actuels" and `Enreg.` is not.
- **`<html lang>` now follows the language selector** (canon change, all
  plugins), so assistive technology reads the page in the language it is
  displayed in.

All French remains `reviewed: false`: this pass is a second machine reading
against a glossary and a lint, not a native-speaker review.

## [1.4.0] - 2026-08-30

### Added

- **Hover-help, in both languages.** Nine tooltips: the SYNC toggle, all six
  knobs, the settings gear and the language selector. Each carries an English
  and a French title and body in `js/i18n.js`, every French string
  `reviewed: false`. Hovering a control opens a small plate near the cursor;
  moving away, pressing Escape or pressing anywhere closes it. Tabbing to a
  control opens its tip too — which on this page reaches the gear and the
  language selector, the only two focusable anchors; the knobs and the sync
  toggle are `div`s with no `tabindex` and have never been keyboard-operable, so
  a tip is not offered where the control itself is not reachable either.
- **A renderer to paint them, because this plugin had none.** `applyI18n()` only
  writes `data-tip-title` / `data-tip` attributes onto the anchors named in
  `TIP_BINDINGS`; the code that reads those and paints a surface is per-plugin,
  and v1.3.0 had no `#tooltip` element, no `.tooltip` rule and no hover handler.
  Authoring the copy alone would have shipped nine invisible strings past three
  green gates — `check-i18n` sees bindings > 0, `check-ui-labels` has no tooltip
  awareness at all, and `boot-all-uis` counts `aria-label` and `title` and never
  `data-tip`. `setupTooltips()` in `index.html` is the missing half, ported from
  O-simpleFM's delegated cursor-following family and styled in this page's own
  cream-and-olive vocabulary.
- `tests/ui_tip_render_check.js` — the gate that can actually SEE a painted tip.
  216 assertions at the shipping 700 x 196 frame, in English and French and back
  to English: every binding resolves, every anchor really opens a tip, the
  rendered title and body are byte-EQUAL to the table (not "contains"), and the
  tip rectangle is fully inside the frame at all four edges.

### Fixed

- **A click no longer parks a tip over the panel it just opened.** The reference
  renderer opens a tip on any `focusin`, and a mouse click on a `<button>`
  focuses it — so the tip `pointerdown` had just hidden reopened immediately and
  sat on top of the settings popover. Measured here by deleting the guard:
  4964 px² of the popover covered. The fix is an explicit last-input-device
  latch cleared by any keydown, not `:focus-visible` (Chromium reports that
  false for a programmatic focus following a click, so a gate driving focus
  directly would measure "no tip" and record it as correct).

### Changed

- **`.tooltip` is capped at 300 px, not the 250 px the wider-framed plugins
  use.** This frame is 700 x 196 — short, not narrow. The cap converts longer
  French into extra HEIGHT, which is the one dimension 196 px cannot spare, so
  it is set wide enough to buy back about a line and a half.
- The clamp runs **after** the flip and unconditionally. Measured over 27 hovers
  at this frame: 27 flipped above the cursor, and 19 of those then had to be
  pushed back down onto the 8 px top rail. With the second clamp removed, 19 of
  27 tips land outside the top edge.

### Not changed

- No parameter IDs, ranges, types, defaults or DSP behaviour. `division` gets no
  tip of its own: it has no control of its own either — it shares the TIME knob
  when SYNC is on — and a second binding on the same anchor would silently
  overwrite the first. `tip.time` and `tip.sync` carry that explanation instead.
- The preset bar gets no tips; its five controls already carry accessible names.
  There is still no hover-help on/off toggle — these tips are always on, as on
  nineteen of the suite's twenty-one other tooltip plugins.
- All French is machine-drafted and flagged `reviewed: false`; no native speaker
  has read it. The worklist is now 31 entries — 22 labels and 9 tooltips.

## [1.3.0] - 2026-08-29

### Added

- **The page speaks French.** Every visible caption on the UI is now keyed and
  carries an English and a French string: the six knob captions, the sync
  caption and both of its faces, the output-meter caption, the two preset
  buttons, the preset dropdown's two written strings and the new language
  caption. A settings gear in the bottom-left corner opens a popover holding the
  language selector, and the choice is persisted with the session as a
  non-parameter property on the APVTS state tree (`uiLanguage`, read back
  through an `isVoid()` guard — the XML round-trip rebuilds every property as a
  `var` over the attribute STRING, so `isBool()`/`isInt()` would be false for
  every saved session).
- New `Source/ui/public/js/i18n.js`, embedded in `juce_add_binary_data` SOURCES
  **and** served from a `getResource()` branch, in the same change. A file
  embedded but not served — or served but not embedded — is a 404 that presents
  as a page stuck in English and nothing else.
- Two native functions, `getUiLanguage` / `setUiLanguage`. The page PULLS once
  at init; nothing is pushed from the editor constructor, which would race the
  WebView's load.
- `tests/i18n-states.json`, so the label gate also measures the two states whose
  captions are written by JavaScript — the settings popover and the preset
  dropdown.

### Fixed

- **The output-meter caption overflowed its own box in ENGLISH, and had since
  v1.0.0.** `.led-meter-label` was `width: 18px`, matching the 18 px meter under
  it, but the word "OUT" renders 20.91 px in this face — 2.91 px painted outside
  its content box. The label and its container are widened to 38 px and the
  container moved left 10 px, so the meter itself stays on the identical
  absolute x = 645 while the caption finally fits. Keying the node is what
  exposed it: no French string could have avoided it either, since SORTIE
  (35.77), SORT. (28.05) and even SOR (19.92) are all wider than 18 px.

### Changed

- **The five native `title=` attributes on the preset bar are DELETED, not
  localized.** A native `title` renders a second, untranslated OS tooltip. Their
  existing English text moved verbatim into `data-i18n-aria` accessible names —
  no hover-help prose was invented, and this plugin still has none.
- **`.preset-action-btn` is pinned to 62 px.** The preset bar is a shrink-to-fit
  flex row flush against the header's right edge, so an unpinned button that
  grows in French drags the arrows and the preset name with it. The pin makes
  the row's geometry language-invariant; it widens the two buttons in English by
  21.00 and 23.66 px, moving the preset cluster 44.66 px left inside a header
  that has 115.47 px of empty middle. Nothing else on the page moved.

### Not changed

- No parameter IDs, ranges, types, defaults or DSP behaviour. All French is
  machine-drafted and flagged `reviewed: false`; no native speaker has read it.

## [1.2.12] - 2026-08-02

### Fixed
- WebView/editor robustness fixes from code review (findings WR-05, WR-07)
  - **WR-05:** The Windows WebView2 user-data folder is now plugin-specific (`tempDirectory/O-DigiDelay_WebView`) instead of the bare temp root shared by every Ouaricon plugin. WebView2 places a lock on its user-data folder, so pointing every plugin/instance at the same directory could cause lock contention on Windows — a failed WebView2 construction silently falls back to IE (blank UI, no error). Matches the project-wide convention.
  - **WR-07:** Renamed the butterfly overlay asset `butterfly2_Black and white.png` → `butterfly2_bw.png` (space-free). The resource provider does an exact-string match on the request path; a filename with spaces breaks if the WebView engine percent-encodes them to `%20` (`getResource` returns 404 → the butterfly overlay and feedback echoes silently disappear). Updated the CSS references (`index.html`), the `getResource` match + `BinaryData` symbol (`PluginEditor.cpp`), and the `juce_add_binary_data` source entry (`CMakeLists.txt`). Butterfly overlay verified rendering on macOS after rebuild.

## [1.2.11] - 2026-07-01

### Fixed
- Preset-system fixes from code review (findings WR-03, WR-04, IN-02, IN-03, IN-01)
  - **WR-03:** The "Save preset" dialog no longer implies a destination it ignores. It was a folder-navigable `FileChooser`, but the chosen folder was discarded — the preset always went to the managed User folder while the UI reported success with the name. Replaced with a name-only prompt, since presets must live in the managed folder to appear in the list and navigate with prev/next.
  - **WR-04:** Preset names are now sanitized before use as filenames (`replaceCharacters("/\\:", "___")`), applied consistently in `savePreset`/`loadPreset`/`deletePreset`/`isFactoryPreset` so the same name round-trips. Previously a name containing `/` (e.g. "Koto / Harp") was interpreted as a path by `getChildFile()` and the file was silently dropped. (Shared-module regression — see propagation note.)
  - **IN-02:** Saved preset JSON now records the real plugin version (`JucePlugin_VersionString`) instead of a hard-coded `"1.0.0"`, for both user and factory presets — restores future version-migration capability.
  - **IN-03:** `getNextPreset`/`getPreviousPreset` no longer snap to index 0 after loading an out-of-list preset from a file. They now resume from the last in-list position (`lastListIndex`).
  - **IN-01:** Corrected the `OuariconPresetManager` docstring to match the actual preset path (`~/Library/{pluginName}/Presets/`). The path itself was left unchanged to avoid orphaning existing user presets; switching to Application Support would require a one-time migration.

## [1.2.10] - 2026-07-01

### Fixed
- DSP robustness hardening from code review (findings WR-01, WR-02, WR-06, IN-04)
  - **WR-02:** NaN/Inf can no longer poison the delay line permanently. `ScopedNoDenormals` does not catch NaN/Inf, so a single non-finite upstream sample used to recirculate through the feedback path forever. Recirculated feedback is now sanitized each sample (`if (!std::isfinite(x)) x = 0.f`) for both channels.
  - **WR-01:** Delay buffer now has genuine modulation headroom. It was sized `2000ms + 25ms` but spread (15ms) + mod (10ms) consumed that 25ms exactly — zero margin at 48/96/192 kHz. Added a 5ms safety pad so the max read index never reaches `maximumDelayInSamples`.
  - **WR-06:** Fixed cross-thread data race on the output meter. RMS levels (`LinearSmoothedValue`, not thread-safe) were written on the audio thread and read on the message thread by the 30 Hz editor timer. Meter values are now published through `std::atomic<float>` (relaxed) written at the end of `processBlock` and read in the getters.
  - **IN-04:** Added `isBusesLayoutSupported` — accepts mono→mono and stereo→stereo, rejects mismatched/other layouts.

## [1.2.9] - 2026-02-14

### Fixed
- Black screen on CI/release builds (overlay never displayed)
  - Root cause: `setSize()` called before license overlay was created, so `resized()` never sized the overlay — it had zero bounds (0,0,0,0) and was invisible
  - Fix: moved `setSize()` to end of constructor (after overlay creation), matching O-Tremolo pattern
  - Now the activation dialog properly displays on first launch of release builds

## [1.2.8] - 2026-02-14

### Fixed
- Pitch black UI on CI/release builds (both macOS and Windows)
  - Root cause: licensing starts in `Checking` status, hiding the WebView before page loads
  - WebView2 and WKWebView do not load content when the component is hidden
  - Fix: re-navigate WebView after license validation makes it visible (matches O-Tremolo fix 620f185)

## [1.2.7] - 2026-02-14

### Added
- Version branding footer in UI showing "Ouaricon Audio v1.2.7"
- `getPluginVersion` native function exposing version string to WebView

## [1.2.6] - 2026-02-09

### Fixed
- Licensing module fix

## [1.2.5] - 2026-02-09

### Changed
- Migrated internal project files from `.ideas/` to `.planning/` directory structure

## [1.2.4] - 2026-02-08

### Added
- Licensing module integration (compile-flag gated, OFF for local dev)
- Ouaricon shared module system support via OuariconModules.cmake

### Changed
- Extracted `getChoiceIndexSafe()` helper for safe combo box index access
- Removed unused `formatters` object from JavaScript UI code

## [1.2.3] - 2026-02-07

### Changed
- Knobs replaced with SVG vine-arc style (matching O-Detune visual system)
  - Removed old CSS conic-gradient knobs with physical indicator lines
  - New SVG circular arc knobs with smooth animated fill
  - 270-degree arc with stroke-dashoffset rendering
  - RequestAnimationFrame interpolation (0.15 smoothing factor)
  - Mouse wheel support added to all knobs
  - Time knob sync/division logic preserved unchanged
- Track color: rgba(139, 115, 85, 0.3), vine color: #5a7a6a

## [1.2.2] - 2026-02-07

### Changed
- UI title changed from "O-DIGIDELAY" to "OUARICON DIGITAL DELAY"
- HTML document title updated to match

## [1.2.1] - 2026-01-24

### Changed
- Renamed plugin from "Ouaricon Digital Delay" to "O-DigiDelay" across:
  - DAW display name and window title
  - Binary files (O-DigiDelay.vst3, O-DigiDelay.component)
  - Source folder (plugins/O-DigiDelay/)
  - Preset folder path (~\~/Library/O-DigiDelay/)
- Plugin codes (OuDD) unchanged for session compatibility

### Migration Notes
- Existing presets migrated from `~/Library/Ouaricon Digital Delay/` to `~/Library/O-DigiDelay/`
- DAW sessions will recognize plugin (same plugin code OuDD)

## [1.2.0] - 2026-01-12

### Added
- Preset Manager integration with save/load functionality
  - Save presets to `~/Library/O-DigiDelay/Presets/User/`
  - Load presets from file or browse available presets
  - Navigate presets with previous/next buttons
  - Click preset name to see dropdown of all presets
- 12 factory presets:
  - Short Slap, Long Ambient, Stereo Wide, Subtle Doubler
  - Tape Echo, Eighth Note Sync, Dotted Eighth, Triplet Feel
  - Swell Pad, Lo-Fi Drift, Clean Repeat, Ping Pong Style

### Changed
- Header layout restructured: title moved to left, preset bar added on right
- Preset bar positioned 50px from right edge to avoid output meter label overlap
- WebView navigation now uses `parentHierarchyChanged` pattern for JUCE 8 stability
- State serialization now includes preset manager (preserves current preset name in DAW sessions)

### Technical Notes
- Added `OuariconPresetManager` C++ integration
- 9 native functions registered for preset operations
- Preset Manager JavaScript module imported from module system

## [1.1.3] - 2026-01-12

### Fixed
- Time dial now responds to dragging when Sync is enabled
  - Root cause: JavaScript was calling non-existent JUCE WebComboBoxState methods
  - `getSelectedId()` → `getChoiceIndex()` (JUCE 8 API)
  - `setSelectedId()` → `setChoiceIndex()` (JUCE 8 API)
  - All 5 occurrences corrected in index.html

## [1.1.2] - 2026-01-12

### Changed
- Time dial sync completely rewritten following Tremolo pattern
  - Uses virtual normalized position for smooth drag feel
  - Snaps to nearest division (12 discrete positions) when Sync is ON
  - Same sensitivity (0.005) as Tremolo for consistent control feel
  - Proper initialization of drag position from current division
  - Display shows rhythmic values (1/4, 1/8, 1/4D, 1/8T, etc.)

## [1.1.1] - 2026-01-12

### Changed
- Butterfly image shifted up additional 30 pixels (total 70px from v1.0.0)
- Output meter sensitivity increased significantly
  - Applied 6x gain boost to RMS signal
  - Added logarithmic curve for better response to quieter signals

## [1.1.0] - 2026-01-12

### Added
- Output LED meter now displays actual signal level (RMS) via timer-based C++ to WebView messaging
- Musical divisions table in JavaScript for tempo-synced time display
- Time knob now shows musical division names (1/4, 1/8, 1/4T, etc.) when Sync is enabled

### Changed
- Replaced division dropdown with integrated tempo-synced time dial
  - When Sync is OFF: Time dial controls delay time in ms (1-2000ms)
  - When Sync is ON: Time dial selects from 12 musical divisions
- Shifted butterfly image up by 40 pixels for better visual balance
- Time knob display contextually updates based on Sync toggle state

### Removed
- Division dropdown selector (functionality moved to time dial when Sync is ON)

### Technical Notes
- Added `getRmsLevelLeft()` and `getRmsLevelRight()` public getters to PluginProcessor
- Added Timer inheritance to PluginEditor for 30Hz RMS meter updates
- Exposed `updateLEDMeter()` function globally (window scope) for C++ evaluateJavascript calls
- Division parameter still used internally (controlled by time knob when Sync is ON)

## [1.0.0] - 2026-01-12

### Added
- Initial release
- Clean digital delay with Lagrange3rd interpolation
- Tempo sync with 12 musical subdivisions (straight, dotted, triplets, quintuplets)
- Stereo spread via Haas effect (0-15ms offset)
- Delay time modulation (chorus-like movement)
- Feedback with stability limiting (max 95%)
- Separate Wet/Dry controls
- WebView UI with botanical paper aesthetic
- LED output meter (visual only in v1.0.0)
