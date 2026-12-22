# O-Bass Changelog

## [1.10.0] - 2026-12-22

**The dry signal now passes through untouched, High Fidelity harmonics arrive with the note, and mono tracks get the full effect.** Sound change: existing sessions and factory presets keep their settings but sound different. No parameter, range, preset-file or state-format change.

### Changed

- **Output = input + harmonics.** The dry signal no longer passes through the crossover, so bypass and Enhance 0 % return the input exactly (with Output at 0 dB and no soft clipping). Before, both shifted the phase around the crossover, and a blend with a dry copy cancelled there. The harmonics themselves and their polarity are unchanged; how they add to a note's own partials is not. Factory presets on a synthetic bass line: RMS -0.3 to +1.1 dB, peaks 0.8 to 2.6 dB lower, single third-octave bands up to about 8 dB either way.
- **High Fidelity sounds the same as Low Latency.** Its harmonics came from a delayed FIR low band and started about 46 ms after the note; they now start with the Low Latency ones (about 5.5 ms). The FIR is removed. The Mode parameter stays, so sessions and automation still load.
- **Harmonics on mono tracks are 6 dB louder**, equal to the same signal on a stereo track.
- **Only mono to mono and stereo to stereo are offered.** Mono to stereo gave harmonics without the dry signal on the right, and layouts wider than stereo overwrote every channel after the second. A session that used one of those may not reopen as before.

### Fixed

- **Crash when the host sends a block larger than it announced**, or a short block in High Fidelity followed by a normal one in Low Latency. Root cause: the band buffers were written without a length check, and High Fidelity resized one of them to each block. Audio is now processed in pieces that fit.
- **Crash on mono tracks in High Fidelity.**
- **Memory allocation on the audio thread** in High Fidelity whenever the block size changed.
- **High Fidelity ignored the Crossover knob** in saved sessions and after a mode switch.
- **Bypass let about 20 ms of harmonics through** when playback was prepared with bypass already on.

### Notes

- Output gain and the soft clip still act in bypass.
- Factory presets are not re-voiced.

### Testing

- New `tests/signal-gate`: exact null, mono level, High Fidelity timing and match, latency 0, harmonic polarity. New `tests/block-gate`: oversized and varying blocks, heap calls on the audio thread, layouts, mono. Both pass; both fail or crash on 1.9.0.
- `tests/enhance-gate` and `tests/preset-gate` pass with no change to their expectations.
- The largest change of the fundamental in `enhance-gate` goes from 0.2 to 0.3 dB (45 Hz, Enhance 100 %; limit 0.5 dB).
- auval passes (1-1 and 2-2 only); pluginval strictness 10 (VST3) passes.
- Not yet listened to in a DAW.

## [1.9.0] - 2026-12-12

**Enhance now adds harmonics you can hear, the same amount at any input level.** Sound change: existing sessions and factory presets keep their settings but sound stronger. No parameter, range, preset-file or state-format change.

### Changed

- **New harmonic generator.** The low band is divided by its own envelope, shaped (Chebyshev T2, T3, T4) and multiplied by the envelope again, so a bass note gets the same 2nd, 3rd and 4th harmonics relative to its fundamental whether it is loud or quiet. Weights 1 / 0.7 / 0.4.
- **Harmonics are added on top of the signal.** They are high-passed at the crossover and low-passed at five times the crossover (1.2 kHz at most), instead of a fixed 30-500 Hz band.
- **Enhance curve.** 0 % adds nothing. For a steady 60 Hz note at the 80 Hz crossover, the 2nd harmonic sits 15.7 dB below the fundamental at 25 %, 6.7 dB below at 50 % and 2.4 dB above at 100 %.
- **The low band stays stereo and is no longer saturated.** Before, everything below the crossover was summed to mono and passed through a soft clipper even at Enhance 0 %. The harmonics themselves are mono, on both channels.
- The crossover-dependent intensity boost (1.0-1.7x) is removed; the new generator does not need it.

### Fixed

- **Enhance no longer moves the fundamental.** Root cause: the old "harmonics" signal was mostly the fundamental with inverted polarity (the 3rd Chebyshev term 4x^3 - 3x has a linear part), so mixing it in first cancelled the note and then overshot. In a model of 1.8.5, a 100 Hz note at -12 dBFS lost 12.5 dB at Enhance 50 %, and a 60 Hz note lost 5 dB at 25 % and gained 6.5 dB at 100 %. The fundamental now stays within 0.2 dB at every setting.
- **The effect no longer depends on input level.** In 1.8.5 the 2nd harmonic was about 9 dB weaker, relative to the note, at -24 dBFS than at -12 dBFS, and a note at -3 dBFS barely changed.
- **Two notes at once no longer produce a sum tone louder than the notes.** With 50 Hz + 65 Hz in, the 15 Hz difference tone drops from -25 to -50 dBFS (model).

### Notes

- High Enhance settings add level (about +6 dB RMS at 100 % on a note below the crossover). On hot signals the output soft clip engages and the LIMIT light shows it; turn Output down.
- High Fidelity mode still delays the low band, and so the harmonics, by the FIR length (about 46 ms at 44.1 kHz) with no latency reported. Not changed here.
- Factory presets are not re-voiced yet.

### Testing

- New `tests/enhance-gate` renders sines through the processor (48 kHz, 512-sample blocks): Enhance 0 % and bypass add nothing (harmonics below -130 dBFS), fundamental within 0.2 dB at every setting, 2nd harmonic rises with Enhance, harmonic levels identical at -24 and -14 dBFS, low-band stereo difference kept. PASS, 0 failures. The gate was not run against 1.8.5.
- auval passes; pluginval strictness 10 (VST3, GUI tests skipped) passes.
- Not yet listened to in a DAW.

## [1.8.5] - 2026-12-11

**New dials. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- All 3 dials are now the suite's fluted dial from the shared fluted-dial module 1.2.0: fluted rim, smooth cap, ink index line, printed dot scale with larger dots at minimum, centre and maximum. The rim and cap stay still; only the index turns. It replaces the seed knob with its engraving texture and ochre indicator.
- The dials draw at 57 px at the same centres inside the unchanged 65 px click areas, so the printed scales clear the captions above them.
- The index now sweeps the printed scale, -135 to +135 degrees, so it meets the end dots (the old indicator swept 280 degrees). Values and drag behaviour are unchanged.
- Hovering lifts the body, cap and index only (1.05); the printed scale never moves. Captions, readouts and click areas do not move.

### Testing

- check-ui-labels 130 PASS and ui_tip_render_check (145 passed), both unchanged from 1.8.4; check-i18n --strict-v2 passes.
- Renders at the editor frame (420 x 320), 1x and 4x, in en / fr / zh-Hans, at rest and in both gate states: every box outside the dials moves 0 px; the closest dot sits 2.3 px from the caption above (Frequency / Output, top dot).
- Drag, double-click value entry (dial and readout) and Alt-click on Frequency and Output give the same values as 1.8.4; host values put the index at -135 / -67.5 / +135 deg for 0 / 0.25 / 1; no dot moves on hover or press.

## [1.8.4] - 2026-11-02

O-Bass now uses the shared preset-manager module (1.1.0) instead of its own older copies. No DSP or parameter change; factory presets, user presets and saved sessions load with the same values as 1.8.3.

### Fixed

- **Factory presets are no longer rewritten every time the plugin opens.** Each new instance and each host scan wrote all ten files to disk, and two instances starting together could collide on them. They are now written once per plugin version.
- **The preset bar no longer waits forever if the WebView bridge is missing.** It stops after 5 seconds and logs an error.

### Changed

- `OuariconPresetManager.h` and `preset-manager.js` now come from `modules/persistence/preset-manager`, which also brings its later preset fixes and API.

## [1.8.3] - 2026-10-26

Windows WebView2 hardening and locale-independent meter data (ui-hardening-phase0). No DSP, parameter, preset or state change; no visual change.

### Fixed

- **Windows: the WebView2 user-data folder moved out of bare `%TEMP%`** to `%APPDATA%\Ouaricon\WebView2\O-Bass`, created before the editor opens. `%TEMP%` is wiped by cleaners and can be locked by other processes, and the folder was shared by every plugin using it.
- **Windows: when WebView2 cannot start** (runtime missing, data folder unusable) the editor now shows a native "needs Microsoft Edge WebView2" notice with a download link, instead of JUCE's silent fallback to the legacy IE control (a "page not found" window). The effect keeps working and host automation still reaches every parameter. Same convention as O-simpleSubtractive v1.7.4.
- **Meters on comma-decimal systems.** The meter push was built with `String::formatted("%f")`, which follows the host's C locale: on a French-region system it wrote `-12,5` and the page received the wrong number of arguments. Numbers are now always written with a `.`, and a non-finite value falls back to the meter's own floor.

## [1.8.2] — 2026-10-19

### Fixed

- **Clicking another dial now applies a typed value.** With a value-entry field open, pressing on a different dial left the field open and its readout frozen. The press now applies the typed value and closes the field before the new drag starts.

## [1.8.1] — 2026-10-19

### Changed

- **Double-click a dial to type a value** — Enter or click away applies, Esc cancels. **Alt/Option-click resets** a control to its default (this was double-click).
- Double-click works on the knob or on its readout. Frequency takes Hz (`0.1k` = 100 Hz), Enhance a percentage, Output dB.

## [1.8.0] - 2026-09-26

**Every caption now clears WCAG AA against the paper as it actually renders,
and the house serif actually renders.** MINOR: a UI pass (review R4/R5), per
`.planning/quick/archive/2026-Q3/260924-nho-…/260924-nho-UI-DESIGN-REVIEW.md` Phase C. Page
CSS, one JS line pair, the CMake resource list and four resource-provider
branches. No DSP, parameter, range, type, state format or i18n key changed.
The knob JS is untouched, so the O-ReverseDelay keyboard/ARIA knob port stays
out of scope (R7).

### Root cause

The page's ground is `img.background` (paper.jpg), not a colour.
`measure-ui --contrast` reads the nearest opaque background-colour, so it
scored every caption against body `#2A2A2A` (15/22 below AA, min 1.12) — the
wrong ground in both directions. The pass was measured with an image-aware
probe instead: all text hidden (transitions off), a 2x screenshot, and the
worse of p5/p95 of the real pixels under each glyph band, with pixels inside
a foreign open popover excluded. On that ground v1.7.0 had **12 of 22 text
leaves below AA in every language, min 2.76**:

- Knob values are `#5C4033` on the bare paper: 2.76-3.18.
- `< >`, Load, Save and the gear are `#2C3E10` on rgba olive washes that let
  the stain through: 3.21-3.90.
- OUTPUT / OUT / LIMIT are `#3C2F2F` over the stain and the botanical plate:
  3.39-4.05.
- The dropdown header is `#8B7355`: 3.57.

### Changed

- **Palette tokens.** The page carried 133 hex literals (132 in CSS, 1 in
  JS) and no custom property. Every colour is now a `:root` token, with
  `*-rgb` triples for the remaining translucent plates. **0 hex literals
  outside `:root`.**
- **Text on the bare paper is `--ink #1E1612`:** title, knob labels, knob
  values, meter label.
- **`--paper-opacity: 0.85`** over a new `--bg-paper` background-colour on
  `.plugin-container`. It is a contrast parameter, and the background-colour
  also gives the census the right ground.
- **State fills are opaque**, pre-composited once from the v1.7.0 wash over
  its own ground: preset bar and LIMIT `--fill-bar`, preset name
  `--fill-name`, `< >` `--fill-nav`, Load / Save `--fill-file`, gear
  `--fill-gear` (+ hover variants). Same colour as before, minus the stain.
  The gear's open state (olive 70 %, 4.44:1) takes `--olive-ink-deep`.
- **Walnut text moves off `#8B7355`.** The dropdown header and the
  empty-preset row use `--walnut-deep #6A5641`. The empty row was an inline
  `style.color = '#888'` (3.3:1) and is now the `.empty` class.
- **9 px floor:** already met — no declaration under 9 px (the dropdown
  header is the floor at 9 px).
- **Bundled EB Garamond** (`modules/ui/eb-garamond`, direct embed): 4
  SOURCES, 4 `getResource()` branches and a `<link>` ahead of the page style.
  `--font-serif` replaces the ten `'Garamond', 'Times New Roman', …` stacks.
  The bare `'Garamond'` lead never resolved on macOS, and on Windows it would
  let an Office Garamond win. Resolved face verified by CDP: EB Garamond on
  every Latin node (400, 700, italic in the dropdown), PingFang SC on Han.
- **Two width pins re-taken for the face.** EB Garamond sets OUT at 24.72 px
  (pin 24 → 25; check-ui-labels [4] caught it) and LIMIT at 36.19 px
  (pin 36 → 37). Each is its new English box rounded up; French and Chinese
  fit inside both, so the rows stay language-invariant. The meter row and
  the preset row shift 0.5 px, identically in every language.

### Known

- The module ships no Bold-Italic, so the dropdown's active factory row
  renders italic without the bold. It is still marked by its olive fill.
- The open preset dropdown overlaps the OUTPUT caption by about 4 px
  (x 298.7 vs dropdown right edge 302.5). Unchanged from v1.7.0.

### Testing

| Gate (en / fr / zh-Hans, default + gear + preset dropdown) | v1.7.0 | v1.8.0 |
|---|---|---|
| Image-aware probe, below AA | 12 / 12 / 12 of 22, min 2.76 | **0 / 0 / 0**, min 5.57 |
| `measure-ui --contrast`, below AA | 15 / 22 each (vs `#2A2A2A`) | **0 / 22**, min 5.57 |
| `measure-ui --contrast`, under 9 px | 0 | **0** |
| `check-ui-labels` | PASS | **PASS** (FAIL on OUT before the re-pin) |
| `check-i18n` | PASS | **PASS** |
| `tests/ui_tip_render_check.js` | — | **PASS** (145) |

- The image probe is a scratchpad Playwright script over `scripts/serve-ui.js`.
  v1.7.0 was measured from a `git archive HEAD` tree.

## [1.7.0] - 2026-09-04

**Simplified Chinese.** Every caption, hover-help body and accessible name
renders in 简体中文 alongside English and French. MINOR: a language is added; no
parameter, range, type or state format changed.

Wave 4a of the suite-wide zh-Hans rollout.

### Added

- **`zh-Hans` on all 29 entries.** 28 of the 29 name strings take their rendering from `scripts/i18n-zh-glossary.js`. Lint rule Z5 enforces the
  glossary renderings.
- **The endonym `简体中文`** in the language selector, as numeric character
  references.
- **A third branch in the language codec** (`PluginProcessor.h`), pure ASCII.
  **No Han character exists anywhere under `Source/`.**

### Changed

- **The CJK font tail on five measured declarations, and two more stacks
  repaired without one.** `.preset-nav-btn` and `.preset-name` read
  `'Garamond', serif`; Garamond is not a macOS face, so the bare generic was the
  only survivor — and Chromium resolves a generic against the document's
  language, so their Latin would have rendered in a Chinese face under Chinese
  while rendering Times under English and French. Naming Times New Roman pins
  them. They carry no Han, so they take no CJK tail.
- **Seven line-height pins** closed thirteen moved elements across the knob row.

### Fixed

- **Two hover-help bodies stated things that were false**, in English and in
  French both, and both are removed rather than extended. `tip.settings` said the panel holds one control while the hover-help switch sits beside the selector, and `tip.language` named the two available languages. No gate can
  see this class of defect — the sentences stay grammatical and the tooltips
  render — and both edits are deletions, so the French review flags stand.
- **`alt.botanical` no longer reads 植物律.** The glossary's settled root for
  `botanical` uses 律 — temperament or law — on the alt text of a decorative
  plant illustration, and it FAILED THE REVERSE READ TWICE, from two different
  models: "Phytometric", then "Plant Law [or: Plant Rhythm]". A row whose
  back-translation is not its English has not met the `bt` bar, so this is an
  evidenced defect rather than a preference, which is what a `termNote` is for.
  It now reads 植物插画, matching this wave's rendering of O-AnalogSaturation's
  decorative plate, and a third pass returned "Plant illustration". **The
  glossary itself is not edited** — changing a settled root could put other
  plugins out of conformance, so it is reported to its owners instead.

### Review status

Every Chinese string is at **`reviewed: 'bt'`** — drafted, then read back through
an INDEPENDENT reverse pass, triple by triple, all 35 rows, three times.

- forward: `claude-opus-5 forward draft, quick-260904-qrc Task 3, 2026-09-04`
- reverse round 1: `claude-sonnet-4-5 reverse pass, fresh non-interactive
  session, no tools, cwd outside the repo, 2026-09-04`
- reverse round 2: `claude-opus-5 reverse pass, SECOND fresh session, fresh
  salt, no tools, cwd outside the repo, 2026-09-04`
- reverse round 3: `claude-sonnet-4-5 reverse pass, THIRD fresh session, fresh
  salt, no tools, cwd outside the repo, 2026-09-04`

The English was withheld from every batch and the row ids were blinded with a
per-batch salt, so no pass could recover a string's source or correlate one
round against another. Each round shares zero ids with the last.

**The native-reader level stays OPEN, and that is disclosed rather than hidden.**
This project has no native Chinese reader.

## [1.6.1] - 2026-09-03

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


## [1.6.0] - 2026-09-03

A switch for the hover help. The tooltip layer this plugin already had could
not be turned off; twenty of the suite's forty-three plugins already carried
that switch and twenty-three did not. This closes one of the twenty-three.

### Added

- **A hover-help switch in the settings popover.** `#tips-toggle`, a second
  `.settings-row` under the language selector, on the newer `#tips-toggle` /
  `label.hoverHelp` convention rather than the older `#help-toggle` spelling.
  It gates the tooltip renderer's own `show()` — a delegated renderer has no
  bindings to unbind — and persists under the localStorage key
  `obass.tipsEnabled`.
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

- **The second row costs nothing.** With the popover forced open it occupies **y 226..283, 170 x 57 px — byte-identical in English and French** — inside a 420 x 320 frame, clearing the frame's top by 226 px. The width table this plugin's CHANGELOG already carries is unchanged: the 170 px pin holds both languages. The switch face measures **42.00 x 16.00 px in both languages**: *On* and *Marche* both fit inside the 42 px floor.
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


## [1.5.1] - 2026-08-31

French copy revised. Stage N of the repo-wide i18n rollout.

### Changed
- **9 French entries of 24 revised** against the suite glossary
  (`scripts/i18n-fr-glossary.js`) and lint, which went from 12 findings to 0 at `--strict`:
  5 terminology, 4 typography, 2 grammar/idiom, 2 meaning.
  - The two preset buttons now read **OUV** and **ENR**. *Lire* was wrong twice over — the
    glossary reads it as *to read* or *to play* — and its accessible name moves with it, from
    *Lire un préréglage depuis un fichier* to **Ouvrir un préréglage depuis un fichier**. The
    period is dropped for the same reason ENR has none: WCAG 2.5.3 matches the visible caption
    as a substring of the accessible name, and *ouv.* is not a substring of *Ouvrir…* while
    *ouv* is.
  - The output meter's caption is now **SOR** rather than the English **OUT** it shipped as.
    Its box is pinned to 24 px, so the change moves nothing — measured, not assumed.
  - The preset list's accessible name is now **Cliquer pour voir tous les préréglages**, the
    infinitive the rest of the suite carries, not the conjugated *Cliquez…*.
  - **French typography throughout the hover-help**: no-break spaces before `%`, `:` and `;`
    and between every number and its unit — *200 Hz*, *+18 dB*, *100 %*.
  - **Three sentences that were English in French words** were rewritten: a *sépare … entre*
    calque, a pair of clauses opening on a bare adverb, and *un clic à côté* where the English
    says *a click elsewhere*. The language tip also said *bulle d’aide* where the other 42
    plugins say *aide au survol*, and had dropped *Parameter* from *Parameter values*.
- **`<html lang>` now follows the language selector** (canon change, all plugins), so assistive
  technology reads the page in the language it is displayed in.

### Unchanged, deliberately
- **SAVE stays ENR.** *Enregistrer* measures 73.28 px and *Enreg.* 38.84 px against a 28 px
  content box; neither fits, and widening the pin is a CSS change on a preset row with 0.00 px
  of slack. Carried as a `termNote` with the measurement in it.
- **LIM. stays LIM.** *Limite* is 43.27 px against a 36 px pin.
- Every French entry is still `reviewed: false`. That flag means *a native speaker read this*,
  and none has.

## [1.5.0] - 2026-08-30

### Added
**Hover-help, in both languages — and the renderer that makes it visible.** Stage M batch M1.
Five `I18N` entries with an `en` and an `fr` `{t, b}` each, five `TIP_BINDINGS` rows, a
delegated tooltip renderer ported into `index.html`, and `tests/ui_tip_render_check.js` as the
gate that can actually see a rendered tip.

- **The renderer had to be ported, not just the copy.** v1.4.0 had no `#tooltip` node, no
  `.tooltip` rule and no hover handler. `applyI18n()` only *writes* `data-tip-title` and
  `data-tip` onto the anchors; the code that reads them and paints a surface is per-plugin, and
  this plugin had none. Authoring the copy alone would have shipped **five invisible strings
  past three green gates** — `check-i18n` assertion 2 only counts bindings, `check-ui-labels`
  has no tooltip awareness at all, and `boot-all-uis` counts `aria-label` and `title` and never
  `data-tip`. The renderer is O-simpleFM's delegated family (~85 lines), styled in this
  plugin's own cream-plate vocabulary rather than that plugin's dark chip.
- **Five tips: three parameters and two chrome controls.** `tip.frequency`, `tip.enhance` and
  `tip.output` bind through `.knob-container` — the cell a user aims at — rather than to the
  65 px `.knob` circle, which would leave FREQUENCY's own 86 px caption outside its own
  tooltip. `tip.settings` and `tip.language` bind to `#gear-btn` and `#lang-select` directly.
- **The gear tip describes only what the popover contains.** It holds the language selector and
  nothing else; this plugin has no hover-help toggle, so no sentence promises one.
- **`tests/ui_tip_render_check.js`** — 123 assertions at the shipping 420 x 320 viewport, read
  out of `PluginEditor.cpp` rather than assumed. Every `TIP_BINDINGS` selector must resolve;
  every anchor must SHOW a tip on hover (the vacuity guard); the rendered title and body must be
  **byte-equal** to the table, not merely contain it; the tip rectangle must be inside all four
  viewport edges; and the whole sweep runs `en` -> `fr` -> `en`. It carries its own negative
  control: a planted over-long body must be reported as overflowing, and the restore must be
  proved byte-equal again.

### Changed
- `Source/PluginProcessor.cpp` — `#include "PluginEditor.h"` moved behind a `#if
  JUCE_WEB_BROWSER` guard directly above `createEditor()`, with a `GenericAudioProcessorEditor`
  fallback. The `scripts/param-dump` console target compiles this TU with `JUCE_WEB_BROWSER=0`
  and no editor sources, so a top-of-file include breaks the link. Under a normal build
  `JUCE_WEB_BROWSER=1` and behaviour is byte-identical.
- `CMakeLists.txt` — `option(OUARICON_BUILD_TESTS)` and the `ouaricon_add_param_dump()` call,
  OFF by default.
- `.planning/params.tsv` — the runtime parameter inventory, from a walk of
  `AudioProcessor::getParameters()` on a constructed processor.

### Notes
- **Two of the five parameters have no control on this page, in any version.** `latency_mode`
  (an `AudioParameterChoice`, `Low Latency` / `High Fidelity`) and `bypass` (an
  `AudioParameterBool`) are automatable and reachable from the host, and the WebView exposes
  neither. They therefore get no tip: an authored body with no binding is an ORPHAN and
  `check-i18n` assertion 2 fails it. This is reported as a finding, not papered over with a tip
  nobody can open.
- **All three parameter units come from the runtime dump's own `label` column** — `Hz`, `%`,
  `dB` — and each agrees with the page's own readout formatter. Nothing was inferred.
- **The clamp is the normal path at this frame size, not an edge case.** All five anchors, in
  both languages, place their tip by flipping to the opposite side of the cursor; not one uses
  the naive `x + 14 / y + 16` offset. Two also hit the 8 px margin floor.
- **French grows one of the three knob tips** by 14.9 px (ENHANCE, 108.7 -> 123.6) against the
  208 px `max-width` cap — one extra wrapped line. The gear tip *shrinks* 108.7 -> 93.9.
- **Geometry: zero movement.** `check-ui-labels --plugin O-Bass` is **byte-identical** before
  and after this change, in all three driven states. No geometry pin was added or removed.
- All five French tooltip entries are **machine drafts**, `reviewed: false`. The plugin's
  native-speaker worklist is now **24 entries** (5 tooltip + 19 label). No native speaker has
  read any of it.
- **No parameter IDs, ranges, types, defaults or DSP behaviour changed.**

### Fixed
- **A pointer click no longer leaves the tip parked over what the click just opened.**
  The renderer this stage ported opens a tip on any `focusin`, and a mouse click on a
  `<button>` focuses it — so the tip that `pointerdown` had just hidden reopened
  immediately, with the pointer still on the anchor and no further `pointerover` coming.
  Measured here: clicking the gear left its own tip covering the settings popover by
  **146 x 35 px**. Both gates stayed green throughout; `check-ui-labels` classes the surface
  as `pointer-events: none` decoration and never as a label.

  The fix is an explicit last-input-device latch cleared by any keydown.
  **`:focus-visible` is deliberately not the discriminator** — Chromium reports it false
  for a programmatic `.focus()` following a click, so a gate driving focus directly would
  measure "no tip" and record that as correct.

  `tests/ui_tip_render_check.js` now asserts **both halves separately**: a pointer click
  opens no tip, *and* a real tab-ring walk still does. Asserting only the first would let
  the feature decay into "focus never shows a tip", which passes it perfectly while
  silently removing the keyboard half of hover-help.

  **The first version of that assertion was decoration, and its negative control is what
  said so.** An earlier section of the gate leaves focus on `#gear-btn`, and clicking an
  already-focused element fires no `focusin` at all — so with the latch removed the check
  still passed. It now blurs first, and with the latch removed it fails by
  5110 px².

## [1.4.0] - 2026-08-29

### Added
**The page speaks French.** Stage K batch K2, canon v2. Nineteen keys in a new
`Source/ui/public/js/i18n.js` — twelve visible captions and seven accessible names — a
settings popover in the empty bottom-left margin carrying the language selector, a
`getUiLanguage` / `setUiLanguage` native-function pair, and session persistence through the
APVTS state tree.

- **Localized captions:** the three knob labels (FREQUENCY / ENHANCE / OUTPUT), the limiter
  indicator (LIMIT), the output-meter caption (OUT), both preset buttons (LOAD / SAVE), the
  preset dropdown's two JS-written strings (`No presets available`, `Factory`) and the
  popover's own LANGUAGE row.
- **Accessible names:** the five native `title=` attributes on the preset bar are **deleted**,
  not localized (contract §4 — a native title renders a second, untranslated OS tooltip). Their
  existing English moved verbatim into `data-i18n-aria`; no new prose was invented. The two
  decorative `<img alt>` strings are keyed through `data-i18n-alt`.
- **No hover-help was authored.** `I18N` and `TIP_BINDINGS` are both empty, which is this
  plugin's correct state and which `check-i18n` assertion 2 reports as "0 tip(s) bound".
  Authoring hover-help copy is Stage M's job.
- **Language persistence:** `uiLanguage` rides the APVTS state tree as a non-parameter
  property, written as a readable `"en"` / `"fr"` string before `getStateAsXml()` and read back
  after `setStateFromXml()` through an `isVoid()` guard — the XML round-trip rebuilds every
  property as a `var` over the attribute STRING, so `isBool()` would never fire
  (`critical_valuetree_xml_roundtrip_loses_type`). It is deliberately **not** an
  `AudioParameterChoice`: a preset must not be able to change which language somebody reads
  their plugin in. The page PULLS it once at init; nothing pushes from the editor constructor,
  which would race the WebView's load.

### Changed
**Six width pins, so the page's geometry no longer depends on the language.** At 420 x 320
this is the narrowest frame in its batch and nothing on it had a fixed-width text box: every
row is `justify-content: center` over shrink-to-fit children, so any caption that changed
width — in *either* direction — moved its neighbours. Half the French below is NARROWER than
its English, which a clip check cannot see at all.

- `#loadPreset` → **49 px**, `#savePreset` → **46 px** (each its own English border box rounded
  up). NOT the 62 px the rest of the batch used: `.preset-row` already measured **374.16 px
  inside a 374.00 px content box** in English at v1.3.3, so 62 px would have added 31.39 px to
  a row with zero slack.
- `.limit-label` → 36 px, `.controls-row .knob-container:nth-child(1) .knob-label` → 86 px,
  `:nth-child(2)` → 68 px, `.settings-popover` → 170 px. Each was reverted alone and confirmed
  to re-break `check-ui-labels` assertion 7.
- `.knob-container:nth-child(3)`'s label is deliberately **unpinned**: OUTPUT (56.02) and
  SORTIE (50.94) are both under the 65 px knob floor, so that container measures 65.00 px in
  either language.
- `.meter-label` → 24 px and `.settings-label { white-space: nowrap }` ship as declared
  **guards**, not pins: each one's negative control PASSES on the shipped strings.

**English geometry:** 30 of 38 elements moved, 2 added (the gear cluster), 0 vanished, document
scroll extent unchanged at 420 x 320. The largest move is 1.42 px, on the preset bar, and every
one of the 30 is attributable to a named pin. **French vs English: zero non-label elements
moved**, in the default state, with the popover open and with the preset dropdown open.

**No parameter IDs, ranges, types, defaults or DSP behaviour changed.**

### Notes
- All nineteen French strings are **machine drafts**, every entry `reviewed: false`. No native
  speaker has read them.
- The French on this page is abbreviated where the frame demanded it, and the alternatives are
  recorded with their measured cost in `js/i18n.js`: CHARGER (51.30) and SAUVER (43.02) do not
  fit the preset row, LIMITE (43.27) does not fit the limiter indicator, and SORTIE (40.41) on
  the meter caption would move the meter 8.42 px in **both** languages. `label.out` therefore
  ships `sameAsEn` — keyed rather than exempted, so the judgement stays on the reviewer's
  worklist.
- **Found and deliberately not fixed:** `.preset-row` overflows its content box by 0.16 px in
  ENGLISH and has since the layout was authored. It is sub-pixel, invisible, and repairing it
  would change English geometry on a row this commit only pinned.


## [1.3.3] - 2026-07-08

### Fixed
Resolves the Critical + Warning findings from the v1.3.2 deep code review (`CODE_REVIEW.md`).

- **CR-01 — FileChooser use-after-free on editor teardown:** the async Save-preset and
  Load-preset `launchAsync` completions captured raw `this` with no lifetime guard, so
  destroying the editor while a native dialog was open (close window, switch track, remove
  plugin) fired the completion against a freed editor. Both completions are now
  `juce::Component::SafePointer`-guarded and bail with a **bare `return`** on teardown —
  they must *not* call `complete()`, which is owned by the already-dead WebView Impl (calling
  it is itself a UAF). Matches the codebase `pattern_webview_launchasync_safepointer_no_complete`.
- **WR-01 — factory `crossover_freq` ignored the 0.5 skew:** the factory table authored
  `crossover_freq` as plain linear fractions, but that value is applied as a *normalised*
  APVTS value through a skewed (0.5) 40–200 Hz range, so the whole table compressed into the
  bottom quarter (e.g. "Default" landed at 50 Hz instead of the plugin's true 80 Hz). The
  table is now authored in engineering units (Hz) and converted per-param via the real
  `NormalisableRange::convertTo0to1`, so "Default" reproduces the plugin default and every
  preset lands at its intended frequency. Matches `pattern_factory_preset_normalized_ignores_skew`.
- **WR-02 — `latency_mode` (Mode) was inert during playback:** Mode was read only in
  `prepareToPlay`, so toggling Low Latency ↔ High Fidelity via automation/generic editor had
  no effect until the host re-prepared the plugin. `processBlock` now reads `latency_mode` and,
  on change, performs the RT-safe atomic `setMode()` flip on both the crossover and clean-mode
  processors (cached so it fires only on change). Known limitation retained: in High Fidelity
  mode the FIR *tap* reload for a crossover-frequency change is still deferred to the next
  `prepareToPlay()`.
- **WR-03 — `applyPresetJson` didn't reset omitted parameters:** loading a preset only wrote
  the keys present in the JSON, so a factory preset (which stores just 3 of 5 params) inherited
  stale live state — most visibly, loading a preset while Bypass was on left the plugin silently
  bypassed. `applyPresetJson` now resets every parameter to its default before applying the
  preset's values (inlined from shared `preset-manager` v1.0.3). Matches
  `pattern_preset_apply_needs_reset_to_defaults`.

## [1.3.2] - 2026-07-01

### Fixed
- Preset-manager module sync (`preset-manager` v1.0.2) — fixes from the O-DigiDelay code review:
  - **WR-04:** preset names are sanitized before use as filenames (`/\\:` → `_`) in save/load/delete/isFactory, so a name containing `/` no longer silently drops the file.
  - **IN-02:** preset JSON records the real plugin version instead of a hard-coded `"1.0.0"`.
  - **IN-03:** prev/next resume from the last in-list position instead of snapping to index 0 after loading an out-of-list preset from file.
  - **IN-01:** corrected the preset-path docstring.
- Set `VERSION 1.3.2` in CMake (was previously unset, so `JucePlugin_VersionString` reported `1.0.0`).

## [1.3.1] - 2026-01-28

### Added
- **VU Meter**: Horizontal output level meter at bottom center with smooth ballistics
- Timer-based metering from C++ (30fps, same reliable pattern as O-Comp)

### Changed
- **Improved layout**: Title on top row, preset bar below, 3 knobs in single row, meter at bottom
- Window size refined to 420×320 pixels

## [1.3.0] - 2026-01-28

### Changed
- **Compact UI**: Reduced window size from 500×450 to 400×350 pixels (better fit for 3-knob layout)
- **Display title**: Changed in-plugin title from "O-Bass" to "Ouaricon Bass"

## [1.2.1] - 2026-01-28

### Changed
- **More dramatic harmonic enhancement**: Increased DSP coefficients for noticeably stronger bass effect
  - `kInputDrive`: 2.0 → 4.0 (more saturation into waveshaper)
  - `kH2Weight`: 0.5 → 0.8 (stronger 2nd harmonic warmth)
  - `kH3Weight`: 0.3 → 0.5 (more 3rd harmonic presence)
  - `kHarmonicMix`: 0.7 → 1.2 (louder harmonic content in mix)
- Root cause: Previous coefficients were too conservative, effect was barely audible at max enhance

## [1.2.0] - 2026-01-28

### Changed
- Code quality cleanup: removed unused code, extracted magic numbers to constants, added documentation

## [1.1.1] - 2026-01-27

### Performance
- **IIR coefficient updates optimized**: Filter coefficients now update every 16 samples during parameter smoothing instead of per-sample. Reduces CPU overhead during crossover frequency automation.
- **Buffer resize checks removed**: Replaced runtime buffer size checks in processBlock() with debug-only jassert assertions. Buffers are pre-allocated in prepareToPlay() making runtime checks unnecessary overhead.

## [1.1.0] - 2026-01-27

### Removed
- **Colored Mode**: Removed entirely (parameter, UI toggle, DSP processor)
  - ColoredModeProcessor.h/.cpp deleted
  - `enhanceMode` parameter removed
  - Mode toggle removed from WebView UI
  - Factory presets simplified (no more mode-specific presets)

### Fixed
- **Dead code removed**: ~80 lines of unreachable code after early `return` in processBlock()
- **Limit indicator now works**: Output gain stage with soft clipping restored
- **Buffer validation**: Added channel check in HarmonicGenerator::process()

### Changed
- Plugin now has a single, clean processing path
- Factory presets renamed ("Aggressive Colored" -> "Maximum Enhancement")

## [1.0.2] - 2026-01-27

- Renamed from OBass to O-Bass

## [1.0.1] - 2026-01-26

- Added buffer size validation in CleanModeProcessor
- Disabled Colored mode pending further testing

## [1.0.0] - 2026-01-26

- Initial release
- Crossover filtering with LR4 topology
- Dual mode: Clean (transparent) and Colored (warm) enhancement
- WebView UI with botanical aesthetic
