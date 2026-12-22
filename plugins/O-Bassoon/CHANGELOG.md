# Changelog

All notable changes to O-Bassoon will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [1.7.2] - 2026-12-22

**The Long Drone factory preset holds eight notes.** Nothing else changes: with the same settings the output is bit-identical to 1.7.1.

### Changed

- **Long Drone: Voice Count 4 -> 8.** Since 1.7.1 enforces Voice Count, a fifth held note took a voice from the drone chord. Tongued Long Tone and Bright Bassoon stay at 4.

### Testing

- `O-Bassoon-voicing-gate` loads each factory preset from the refreshed file and counts held voices: 68 checks, 0 failures; the Long Drone check fails on 1.7.1. Peak with eight notes at velocity 127, worst of three chords: Long Drone -1.9 dBFS (-6.5 when it held four).
- 25 renders with equal settings, at 44.1 to 192 kHz, are bit-identical to 1.7.1.

## [1.7.1] - 2026-12-22

**Voice Count limits held notes, and the help text describes the 1.7.0 sound.** No parameter, preset value or state change. Output is bit-identical to 1.7.0 while the count is not reached.

### Fixed

- **Voice Count had no effect on held notes below 15.** With 20 held notes, 15 sounded at every setting from 1 to 14, because the steal search could pick an idle voice. The setting is now the number of voices that sound. Lowering it under a held chord cuts nothing at once; the next note takes back as many voices as needed, each with the 4 ms steal fade.
- **Presets affected:** Long Drone, Tongued Long Tone and Bright Bassoon have a Voice Count of 4, so a fifth held note now takes a voice from the chord. Microtonal Pad and the default sound allow 8. Sessions and user presets with a low count play fewer held notes than before.
- **Help text.** Breath, Tone, Release and Voices described the engine before 1.7.0. Rewritten in English, French and Chinese; the French and Chinese are drafts, marked for review.

### Testing

- `O-Bassoon-voicing-gate` gained 10 Voice Count checks: 64 checks, 0 failures; 5 fail on 1.7.0. `O-Bassoon-rt-gate` now also drops the count under a full pool (nine steals on one note) and checks the cap: 43 checks, 0 failures, 0 allocations; 3 fail on 1.7.0.
- 25 renders of the default sound and the four presets, at or below their Voice Count and at 44.1 to 192 kHz, are bit-identical to 1.7.0.

## [1.7.0] - 2026-12-22

**Notes now hold. Every note sounds different: louder, sustained, and responsive to Breath, velocity and Tone.** Parameter IDs, ranges, defaults and the state format are unchanged. Existing sessions and user presets keep their values but play about 9 dB louder at the onset and 35-40 dB louder once held. Levels below are dBFS RMS, C3 at velocity 100 with default settings, unless stated.

### Changed

- **Held notes stay at their level.** The mode bank is now driven by a periodic, band-limited excitation plus quiet breath noise. Until 1.6.4 a note was one free decay with a noise feed far too weak to hold it: -33 dB early, -61 dB after three seconds. Now -24 dB, steady. The bank uses exact harmonics, as the reference recordings do.
- **The whole range sounds.** The formant curve has a -24 dB floor that falls away above 1.5 kHz, and partial levelling between notes. MIDI 24-94 lie within 7.4 dB; MIDI 94 used to be silent.
- **Tone works on every note.** It tilts the spectrum by up to 6 dB per octave either way around 0.5, on all 16 partials. It changed nothing audible above about C4.
- **Attack Character is audible.** Tongued adds a burst about 8 dB below the note, Soft about 18 dB below.
- **Factory presets re-voiced.** Long Drone: Breath 0.60. Tongued Long Tone: Attack 20 ms. Bright Bassoon: Tone 0.85. No preset sets Output Gain any more.

### Fixed

- **New notes use the Breath setting.** Velocity replaced it at note-on. Breath now sets the level (power 1.5) and 0 is silent.
- **Velocity sets the level of the note**, attack included. Velocities 10, 64 and 127 used to start equally loud.
- **New notes keep the last breath-controller (CC2) value** on their MIDI channel instead of starting at full Breath. Reset All Controllers (CC121) clears it. Moving another expression knob no longer cancels CC2; moving Breath itself more than half a second after the last CC2 message still does.
- **No clicks at Release 0 ms or on a voice steal.** The release lasts at least 4 ms and a stolen note fades over 4 ms.
- **Level no longer depends on the sample rate:** 0.4 dB spread from 44.1 to 192 kHz, was 7.4 dB.
- **Factory presets are refreshed when the plugin version changes.** A leftover guard kept every install on the presets of its first launch. Only the four factory files are rewritten; everything else in the preset folder is left alone.

### Known

- Velocity 127 with Breath at 1 can pass 0 dBFS from about four notes: +1.3 dB peak with 4 voices, +3.6 with 8, +5.4 with 16. At velocity 100 and default Breath, 16 voices peak at -1.4 dBFS.

### Testing

- New `O-Bassoon-voicing-gate` (`tests/voicing-gate`, `-DOUARICON_BUILD_TESTS=ON`) on the real processor: 54 checks, 0 failures; 41 fail on 1.6.4. With only the steal fade removed, the steal check fails (214.7 against a limit of 1.5). It redirects HOME, so the real preset folder is never touched.
- `O-Bassoon-rt-gate`: 0 allocations on every steal, 328/328 steal picks equal to JUCE's. Its stub gained the Breath parameter that `startNote` now reads.
- The parameter inventory is identical to 1.6.4; renders at block 64 and 2048 are bit-identical.

## [1.6.4] - 2026-12-11

**New A4 REF dial. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- The Tuning tab's A4 REF knob is now the suite's fluted dial, drawn by the shared tuning panel (scala-tuning-engine 3.4.0): fluted rim, smooth cap, brown ink index line and a printed 7-dot scale with larger dots at 400 Hz, 440 Hz and 480 Hz. It replaces the plain parchment knob and its indicator bar.
- Only the index turns, now about the knob centre (the old bar pivoted 3 px above it). Size, position, caption, readout and drag are unchanged.

### Testing

- Gate counts equal 1.6.3: check-ui-labels 172 PASS, ui_tip_render_check 293 PASS; check-i18n --strict-v2 passes.
- Renders at the editor frame (900 x 600), 1x and 4x, in en / fr / zh-Hans, in 21 views that show the knob (every gate state and each visualization mode): every box outside the knob moves 0 px; the closest dot sits 9.5 px from the A4 REF caption below it. 1x zh-Hans states 3-5 differ by 10 px (max 3/255) in a 24 x 16 px cell around the gear button, top right, far from the dial. The same cell flips between two renders on repeated loads of the 1.6.3 page too (3 of 11 loads), and hiding the dials leaves it flipping: a glyph-raster flake, not this change. 0 px movement everywhere.
- Drag gives the same values and master-tune calls as 1.6.3; host values 400 / 420 / 480 Hz put the index at -135 / -67.5 / +135 deg. Double-click, Alt-click and the wheel still do nothing on this knob.

## [1.6.3] - 2026-12-11

**New dials. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- All 10 dials are now the suite's fluted dial from the shared fluted-dial module 1.2.0: fluted rim, smooth cap, ink index line, printed dot scale with larger dots at minimum, centre and maximum. The rim and cap stay still; only the index turns. It replaces the arc knob (track, green value arc, centre disc and indicator line).
- The dials draw at their full 60 px click areas; the printed scales clear the section labels above them.
- The index now sweeps the printed scale from 7:30 to 4:30, -135 to +135 degrees, so the gap is at the bottom (the old arc's gap was at 3 o'clock). Values and drag behaviour are unchanged.
- Hovering lifts the body, cap and index only (1.04); the printed scale never moves. Captions, readouts and click areas do not move.

### Testing

- check-ui-labels 172 PASS and ui_tip_render_check (293 PASS, ALL CHECKS PASSED; its module-ran witness now counts the fluted dials), both unchanged from 1.6.2; check-i18n --strict-v2 passes.
- Renders at the editor frame (900 x 600), 1x and 4x, in en / fr / zh-Hans, at rest and in all 3 gate states: every box outside the dials moves 0 px; the closest dot sits 1.8 px from the section label above its row (top dot).
- Drag and double-click reset on Vibrato Rate and Output give the same values as 1.6.2; host values put the index at -135 / -67.5 / +135 deg for 0 / 0.25 / 1; no dot moves on hover or press.

## [1.6.2] - 2026-11-26

Real-time safety: voice stealing no longer allocates on the audio thread. No sound, parameter, preset or state change.

### Fixed

- **Voice steal allocated on every steal.** JUCE 8.0.15 `Synthesiser::findVoiceToSteal` starts with `usableVoicesToStealArray.clear()`, and `Array::clear()` frees the storage, so the `add()` calls after it malloc on the audio thread each time a note steals a voice. `BassoonSynthesiser` reached it two ways: its own at-cap branch (`voice_count` below 16) and the base `findFreeVoice` fallback when all 16 voices are busy. `BassoonSynthesiser` now overrides `findVoiceToSteal` with the O-simpleWavetable `WtSynthesiser` port: the same JUCE steal policy (oldest-first sort, low/top note protection, same preference order) over a fixed 64-slot stack array. Both paths reach it because the call is virtual.

### Testing

- New `O-Bassoon-rt-gate` (`tests/rt-gate`, built with `-DOUARICON_BUILD_TESTS=ON`, macOS): 16 `BassoonVoice`s wired like the processor (stub APVTS for the three params `startNote` reads), filled, then malloc_logger armed around `renderNextBlock` over three stimuli (48 rising steals with note-offs, 64 steals from note 24, 40 repeated pitches), each at cap 8 (at-cap branch) and cap 16 (full-pool fallback). `BassoonSynthesiser` 0 allocations on all six runs; the stock-steal control 96 / 128 / 80 per cap (608 total). On every steal a probe also asks the stock JUCE policy from the same voice state: same voice on 328/328 steals. Audio bit-identity is not checked in-process because `Vibrato` seeds its start phase from `juce::Random::getSystemRandom()`.

## [1.6.1] - 2026-10-27

ui-hardening-phase0 (B4). Editor-only. No DSP, parameter, preset or state change.

### Fixed

- **Tuning panel: Rank-2 generator, Save .SCL and Save .KBM work.** `generateRank2`, `saveScalaFile` and `saveKBMFile` were never registered, so those three controls awaited a promise that never settled. They are now registered, matching the other 17 tuning natives.

## [1.6.0] - 2026-09-27

The UI pass from design review 260924-nho (Phase C): AA text colours from `ouaricon-naturalist-001` (R4), the template's 9px floor, and the bundled EB Garamond face (R5). MINOR because the change is visible. No parameter, range, type or state format changed, and no DSP or processor file was touched. The only C++ change is four `getResource()` branches for the font files. The Family C knob interaction JS is untouched, so R7 (keyboard/ARIA knobs from O-ReverseDelay) stays open for this plugin.

### Changed
- **Text colours are AA** (tokens in `:root`):
  - **Section captions, Soft/Tongued end-labels, About version and "Made by":** `--brown-text-lighter` moves `#8B7B6F → #715D45`, the template's walnut that is safe on either paper tone. It read 3.55 on the section boxes and 3.64 on the About card.
  - **Header subtitle:** a solid `--brand-ink` `#C7B4A3` (4.69 on `--brown-frame`) replaces `opacity: 0.55` (3.54).
  - **Hover-help On and the open gear:** the fill is the new `--leaf-fill` `#4E6839`. Paper text on it reads 5.10, up from 3.06.
  - **Tuning panel,** page-local under `#tuning-container` because the shared `tuning-panel.css` has five consumers and stays byte-frozen (values as O-Bowed v1.10.0). `--tuning-text-muted` `#8B7355 → #6A5641` (3.66–4.21 → 5.68 on paper). Generate and Export HTML move to white on `#4E6839` (6.24, was 3.75 on `#6B8E4E`). The panel's load-error notice moves to the same ink.
- **9px floor.** The Soft/Tongued end-labels move from 8.5px to 9px; their line-height pin is re-derived (`1.1765 → 1.1111`) so the 10px line box is unchanged. The tuning Matrix and Rotation tables move from 8px to 9px (page-local).
- **Bundled EB Garamond** from `modules/ui/eb-garamond`, by direct embed: 4 `SOURCES` lines, 4 `getResource()` branches, and `/css/eb-garamond.css` linked before `tuning-panel.css`. `--font-serif` (and `--font-serif-latin` for the two product-name nodes, which carry no CJK tail) replace the five hand-written stacks. The stack used to lead with `'EB Garamond'`, a face installed nowhere, then a bare `'Garamond'`; the page resolved to Georgia, and the tuning panel and product names to Times New Roman. The bare `'Garamond'` is dropped so an Office-installed Windows Garamond cannot outrank the bundled face.
  - **Knob readouts go from 10.5px to 11.5px.** EB Garamond's x-height is smaller than Georgia's, so at one size the italic readouts drew about 20% narrower ("800 ms" 35.5 → 28.4 px; 31.1 at 11.5px). The 14px min-height already holds the 11.5px line box, so no row grows.
  - **Tuning-panel width floors re-pinned** for the new face: `.tonic-label` 39.83 → 41.5px and `.octave-stretch-label` 51 → 52.02px (French, the widest arm). Left at the Times-measured floors, French moved `#tonic-down/-value/-up` 0.8px and `#octave-stretch` 1.0px (check-ui-labels [7]).
  - **Geometry vs v1.5.0 (English):** no vertical move on the Sound, Tuning or About tabs. The settings popover is 1px shorter (the select's line box). Everything else is horizontal shrink from the narrower face.

### Fixed
- **About tab version** read `1.2.2` since v1.2.2; it now reads `1.6.0`. It is still a literal in `index.html`, bumped by hand.

### Measured (v1.5.0 → v1.6.0, served page at the shipping 900×600 frame, en / fr / zh-Hans)

| Gate | Before | After |
|---|---|---|
| `measure-ui.js --contrast`, per language | 45 / 105 below AA (42.9%), 2 under 9px, min 3.06 | 0 / 105, 0 under 9px, min 4.54 |
| Real-ground pixel probe (text + SVG fill hidden, 2× capture, p5/p95 under each glyph box; sound / tuning / about / settings × 3 languages; scroll-clipped rows excluded) | 102 / 300 below AA, min 3.00 | 0 / 300, min 4.54 |
| CDP resolved face (Latin) | Georgia + Times New Roman | EB Garamond (PingFang SC for Han); 0 unserved requests |
| `check-ui-labels.js` | ALL PASSED (172) | ALL PASSED (172) |
| `tests/ui_tip_render_check.js` | ALL PASSED | ALL PASSED |
| `check-i18n.js`, `i18n-fr-lint.js`, `i18n-zh-lint.js` | pass | pass |
| `auval -v aumu OBsn OuDv` (built + installed v1.6.0) | pass | pass |

- **Not changed:** two symbol glyphs still come from system fallback, as before: the tuning panel's ◄ ► (Arial; module markup) and the header ⚙ (Menlo). Neither is in the EB Garamond subset. The pitch-circle SVG labels are `#5C4033`, already AA.

## [1.5.0] - 2026-09-06

The tuning tab is localized — English, French and Simplified Chinese (task
260906-s71). MINOR: the shared `scala-tuning-engine` module moves to **v3.1.0**
and brings 37 new caption keys with it, plus the geometry pins that keeping the
Chinese arm inside the frame required. No parameter, range, type or state format
changed, and no audio path was touched.

### Added

- **37 localized captions on the tuning tab**, keyed in the shared module's own
  markup as `data-i18n` attributes: the five visualisation buttons
  (`vizCircle` `vizPolar` `vizMatrix` `vizTrueKeys` `vizRotation`), the interval
  list header and its true-keys hint, the tuning library header and its six
  category filters, the A4 reference and octave-stretch labels, the four
  `.scl`/`.kbm` file buttons and the HTML export, the scale generator's header,
  its three type options and its six input labels, the generator button, the
  tonic selector, the rotation-table mode header and the library's note count.
- **Two counted captions ride `data-i18n-vars`** — `label.intervalsCount` and
  `label.noteCount` — so the language sweep owns the number and no inflection
  logic lives inside a translated string.

### Fixed

- **The panel re-localizes after every lazy re-render.** It mounts after
  `initI18n()` has already run and rebuilds sub-trees on interaction, so module
  v3.1.0 calls `window.__reapplyI18n()` after each of its six `innerHTML`
  injections. Without it the first render would be localized and every later one
  English.
- **The Chinese arm's line boxes are pinned as a RATIO, not a length.**
  PingFang SC's ascent + descent against the Garamond/Times stack's grew every
  `line-height: normal` caption in the panel by 3 px, which accumulated to +20 px
  down the controls column and pushed 13 labels further outside the frame than
  English. `line-height: 1.11` is set on the eight caption selectors **and named
  separately on `.viz-btn`, `.tuning-file-btn` and `.generator-btn`**, because
  the UA `font` shorthand resets `line-height` on form controls and an inherited
  ratio never reaches a `<button>`.
- **The panel's 11 buttons gained this plugin's CJK font tail.** `<button>` does
  not inherit `font-family`, so the UA stylesheet was giving them Arial — which
  carries no Han — and every Chinese caption on them resolved through an unnamed
  fallback face. `measure-ui --report undeclared-font` 11 → 0.
- **`min-width` floors on `.tonic-label` (39.83 px) and `.octave-stretch-label`
  (51 px)**, each at its widest arm. Both share a flex row with a non-caption
  (`.tonic-selector` centres its children; `.octave-stretch-row` gives its slider
  `flex: 1`), so a caption that shrinks in one language moves its neighbour.

### Notes

- The Chinese is **`reviewed: 'bt'`** — verified by an independent blind reverse
  read, not by a native speaker. This project has no native Chinese reader and
  `'native'` stays open on every row; `i18n-zh-lint` rule R1 prints that quality
  level on every run rather than leaving it to memory. The 37 rows were copied
  byte-for-byte from O-MicrotonalSampler's already-reviewed table and proven
  identical by comparison, not asserted to be a copy.
- `check-i18n` now scans the module file itself. It reads every
  `${CMAKE_SOURCE_DIR}/modules/**.js` this plugin's `CMakeLists.txt` embeds, so
  the panel's prose and its key references are inside the gate rather than beside
  it — the gate was observed failing on the unlocalized panel before the
  localization landed.

## [1.4.0] - 2026-09-05

Simplified Chinese joins English and French (task 260905-rwh, Stage 4 wave 4c).
MINOR: a third language, four font-site edits, eight geometry pins and a repaired
render gate. No parameter, range, type or state format changed, and no audio path
was touched.

### Added

- **`zh-Hans` on every one of the 62 emitter rows** — 13 `I18N` entries (title
  and body) and 36 `LABELS` entries. Authored at `reviewed: 'mt'`, committed
  there, and promoted to **`reviewed: 'bt'`** only after an independent blind
  reverse read. `'native'` stays open on every row: this project has no native
  Chinese reader, and `i18n-zh-lint` rule R1 prints that quality level on every
  run rather than leaving it to a reader's memory.
- **The endonym `简体中文`**, as numeric character references.
- **A three-way `languageCode` / `languageIndex` codec.** Anything that is
  neither `fr` nor `zh-Hans` degrades to English. **No Chinese character appears
  anywhere under `Source/`.**

### Changed

- **Two hover-help bodies lost an enumeration, in English and French alike.** The
  gear body said the settings panel held the language row and nothing besides,
  which stopped being true when v1.3.0 added the hover-help switch — `check-i18n`
  assertion [16] *requires* that switch, which is precisely what made the clause
  false. The language body named the selector's options in full. Both are
  deletions, not extensions, and the Chinese was authored from the corrected
  English after a re-read.
- **The two Latin-exposed bare generics now name a face, and take NO CJK tail.**
  `.header-title` and `.about-title` read `'EB Garamond', 'Garamond', serif` and
  neither family is installed on the build machine (measured — 0 matches each),
  so the stack fell straight through to a bare generic, which Chromium resolves
  against the *document language*: under `zh-Hans` those nodes' Latin glyphs came
  out of a Chinese serif face with different metrics from the English arm. Times
  New Roman is named to close that. They take **no tail** because both render the
  literal product name, which is `I18N_EXEMPT` and stays English in every
  language — a tail there would be decoration, and a wave that appends the tail to
  everything it measured can no longer tell a needed tail from a decorative one.
- **The two stacks that already name an installed face take the tail only**,
  placed *before* the trailing generic.
- **Eight geometry pins.** Five are `line-height`, each derived from that leaf's
  own measured English box, unitless, never global; the cascade they close moved
  103 non-label elements through the two-column sections grid. The other three
  are on the About tab and exist because **the Chinese is SHORTER** — the half a
  clip check is blind to. The blurb wraps to three lines in English and French and
  two in Chinese, so it lost 19.38 px, shrank the card and dragged the credit row
  15.4 px up after it; it now carries a `min-height` floor at the English height,
  which is a floor and not a cap, so a language needing a fourth line still gets
  one. And the version row's caption is 57.72 px in English and 24.89 px in
  Chinese, so the version *number* beside it slid 16.4 px left — a non-label
  element displaced by a label that shrank.
- **`tests/ui_tip_render_check.js` derives its language list at BOTH of its two
  language sites.** The joined-pair assertion was the loud half; the two
  hand-written sweep calls were the silent one, and no repo-wide census can see
  them because a call site spells no list to grep for. Guarded so a list that goes
  empty makes the gate exit non-zero rather than sweep nothing and report green.

### Deliberately unchanged, and recorded as checked

- **The Tuning tab stays in English, and the copy says so in all three
  languages.** Its panel is `modules/tuning/scala-tuning-engine/js/tuning-panel.js`
  — 1041 lines holding **0 `data-i18n`, 0 `applyI18n` and 0 occurrences of
  `'fr'`**, so it has no i18n hooks in *any* language. Five plugins embed it
  (O-Bassoon, O-Bowed, O-Contrabass, O-Reed, O-Wind), which makes any edit a
  five-plugin change with five builds and five `auval`s. The language hover-help
  already disclosed this in English and French, and the Chinese row carries the
  same disclosure. Recorded as a deferred item with all five consumers named.

### Verified

- `check-i18n` exit 0; `check-ui-labels` exit 0 with **0 FAIL on the English,
  French and Chinese arms**; `i18n-zh-lint` 0 findings and `BELOW SHIP BAR 0`;
  `i18n-fr-lint` exit 0 — French untouched.
- The render gate passes with a real Chinese arm swept, and its derive-or-abort
  guard was **fired** rather than assumed: a planted empty language export makes
  it exit non-zero, and the reverting edit leaves the table byte-identical by
  sha256.
- `measure-ui --mode box --report all`: `undeclared-font` 0, `wrap-count` 0,
  `svg-font-attr` 0, beside 43 visible Han-bearing nodes of which none resolves to
  a non-CJK face. `line-height-normal` reads 3, all of them tab buttons whose
  height is 36 px on both arms.
- Zero Han under `Source/**/*.{h,cpp}`, positive control fired on the same run.
- One glossary catch worth recording: the first draft rendered the tuning-panel
  load failure as a near-synonym of the phrase the suite has already settled, and
  rule Z5 reported it. A second rendering that reads perfectly well is still a
  second rendering, and Z5 is the only thing in this repo that can see it.
- `auval -v` AU VALIDATION SUCCEEDED, triple read off `auval -a`.

## [1.3.1] - 2026-09-03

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


## [1.3.0] - 2026-09-03

A switch for the hover help. The tooltip layer this plugin already had could
not be turned off; twenty of the suite's forty-three plugins already carried
that switch and twenty-three did not. This closes one of the twenty-three.

### Added

- **A hover-help switch in the settings popover.** `#tips-toggle`, a second
  `.settings-row` under the language selector, on the newer `#tips-toggle` /
  `label.hoverHelp` convention rather than the older `#help-toggle` spelling.
  It gates the tooltip renderer's own `show()` — a delegated renderer has no
  bindings to unbind — and persists under the localStorage key
  `obsn.tipsEnabled`.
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

- **The second row costs nothing.** With the popover forced open it occupies **y 37..103.59, 190 x 66.59 px — byte-identical in English and French** — inside a 900 x 600 frame. The switch face grows 42.00 -> 45.30 px for *Marche*, leftward into the panel's own slack; `check-ui-labels` [7] reports 0 non-label elements displaced.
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


## [1.2.2] - 2026-08-31

Defects found by reading the French against the code. Stage O of the repo-wide i18n rollout.

### Fixed

- **item 36 — Breath knob tooltip:** the tip said a MIDI breath controller
  (CC2) "takes over while it is moving and hands control back half a second
  after it stops". `BassoonVoice.cpp:167` composes the breath target as
  `lastUiBreath * cc2Normalised` — a product, not a takeover: with the knob at
  0 a breath controller does nothing, and with CC2 at 0 the knob does nothing.
  The tip now says what the breath meter's accessible name (`aria.breathMeter`,
  "UI breath × CC2") already said — the effective breath is knob × CC2, the
  knob sets the ceiling, CC2 scales it, both must be above zero — and keeps
  the half-second idle window after which the knob alone applies again
  (`BassoonVoice.cpp:202-207`). French rewritten in the same commit
  (`reviewed: false` — a meaning change). The i18n.js header note that
  repeated the "takes over" claim is corrected too.

## [1.2.1] - 2026-08-31

French copy revised. Stage N of the repo-wide i18n rollout.

### Changed

- **16 French entries revised** against the suite glossary
  (`scripts/i18n-fr-glossary.js`) and lint (`scripts/i18n-fr-lint.js`): 5
  terminology, 6 typography, 4 grammar/idiom, 1 restored meaning. The lint went
  from 26 findings to 0 and `--strict` exits 0. The two most visible: the
  Release knob's caption is **Relâch.** rather than *Relâche* — the suite's
  settled term is *Relâchement*, whose 79.81 px does not fit this caption's
  78 px box, while the listed abbreviation's 45.59 px is narrower than both
  *Relâche* and English *Release* — and its tooltip title now spells
  **Relâchement** out in full. Typographically, 26 no-break spaces landed
  before every colon and semicolon and between every number and its unit
  (*0 à 10 Hz*, *2000 ms*, *100 cents*), which is French typographic practice
  and what the rest of the suite now does.
- **The attack envelope's tooltip names the textbook ADSR stages** — *étage de
  déclin* / *étage de maintien* rather than *décroissance* / *palier* — and the
  attack-character tooltip says *filtrée en passe-bas*, which is what the
  600 Hz one-pole filter on the soft onset actually is. The vibrato-depth
  tooltip regained the English's "bends the pitch", which the first draft had
  dropped.
- **`<html lang>` now follows the language selector** (canon change, all
  plugins), so assistive technology reads the page in the language it is
  displayed in.

English copy, keys, tip bindings, exemptions, markup and CSS are unchanged, and
every French entry stays `reviewed: false` — no native speaker has read them
yet. Gates: `check-i18n` ALL CHECKS PASS; `check-ui-labels` byte-identical to
its pre-change baseline with 0 non-label elements moved in either language;
`tests/ui_tip_render_check.js` 198 PASS / 0 FAIL with all three negative
controls firing; `boot-all-uis` 43/43 clean, 0 DEAD bindings.

## [1.2.0] - 2026-08-30

Hover-help, in both languages — and the renderer that makes it visible, because
this page had no way to paint one.

### Added

- **Twelve tooltips in `Resources/ui/js/i18n.js`** — all ten APVTS parameters
  plus `#gear-btn` and `#lang-select` — each with an English and a French
  `{title, body}`, every French entry `reviewed: false`. Every body ends with
  the control's range and unit, taken from the runtime parameter dump
  (`.planning/params.tsv`), and every body describes THIS model rather than a
  generic control: the vibrato freezing into a fixed detune at 0 Hz, CC2's
  half-second takeover window, `tone` touching only partials 6–16, the
  attack-character snapshot at note-on, the missing decay and sustain stages,
  the 2.5 s modal tail a short Release truncates, and the release-tail-first
  voice stealing.
- **A hover-help RENDERER, in the same commit as the copy.** v1.1.0 had no
  `#tooltip` element, no `.tooltip` rule and no hover handler, and canon v2's
  `applyI18n()` only writes `data-tip-title` / `data-tip` onto the anchors. The
  copy alone would therefore have shipped twelve invisible strings past three
  green gates. `setupTooltips()` is ported from O-simpleFM's delegated,
  cursor-following family — delegated on `document`, `pointerover`/`pointerout`/
  `focusin`/`focusout` because those bubble, a child-boundary guard so the tip
  does not flicker inside a `.knob-control`, `createElement` + `textContent`
  never `innerHTML`, and a flip-then-clamp on all four edges at an 8 px margin.
  Styled in this page's own naturalist vocabulary: the `.settings-popover`
  plate, with the title line in `--green-dark`.
- **A last-input-device latch on the focus arm.** A mouse click on a `<button>`
  focuses it, so the reference renderer's unconditional `focusin` rule leaves a
  tip parked over whatever the click just opened. Measured here with the latch
  removed: clicking `#gear-btn` pins a 260 × 137 tip across the settings popover
  by **5280 px²**. `:focus-visible` is deliberately not the discriminator —
  Chromium reports it false for a programmatic `.focus()` after a click, so a
  gate driving focus directly would measure "no tip" and record that as correct.
- **`tests/ui_tip_render_check.js`** — 198 assertions at the shipping 900 × 600
  frame. Every binding resolves; every anchor SHOWS a tip when a DESCENDANT is
  hovered (which is what exercises the delegated `closest()` walk); the rendered
  title and body are BYTE-EQUAL to the table, not "contains"; the rect is inside
  the frame on all four edges and within the `max-width` cap; then the whole
  sweep again in French and back. `TIP_BINDINGS`, `setSize` and the `max-width`
  cap are all PARSED from the shipped files, never retyped.

### Fixed

- **The settings popover was painted UNDERNEATH the tab bar, and had been since
  it shipped in v1.1.0.** `body` is `display: flex`, so `.header-bar`,
  `.tab-bar` and `.tab-content` are flex items — and `z-index` applies to a flex
  item at `position: static`, so each opened its own stacking context.
  `.header-bar` and `.tab-bar` both carried `z-index: 10`, a tie broken by
  document order, so the tab bar painted over everything inside the header,
  including `.settings-popover` — whose own `z-index: 21` is scoped inside the
  header's context and cannot reach out of it. Measured at v1.1.0:
  `document.elementFromPoint` at the popover's top-left AND at `#lang-select`'s
  centre both returned `.tab-btn`, and only the bottom 3 px of the 40 px panel
  was reachable. **The language selector — the only control the entire i18n
  feature adds — was unclickable from the moment it shipped.** `.header-bar`
  moves to `z-index: 30`; the two bars do not overlap, so nothing that was
  visible stops being visible and no rectangle changes. No gate saw this:
  `check-ui-labels` drives a "settings popover open" state and compares rects,
  and a rect is unchanged by paint order. It surfaced only when the new render
  gate tried to HOVER `#lang-select` and got a `pointerover` on `.tab-btn`.

### Notes

- **No hover-help on/off toggle, and the gear's tip says so.** Two shipped
  plugins have one; nineteen do not. The popover keeps exactly the language
  selector it had, and `tip.gearBtn`'s body describes only that — a tip that
  promises a control the plugin does not have is worse than no tip.
- **No `tabindex` was added to `.knob-control`.** The knobs are mouse-drag only
  and have never been keyboard-operable, so ten new tab stops would be ten stops
  for controls the keyboard still could not move — and a tip popping open
  mid-drag. `#gear-btn` and `#lang-select` are natively focusable and reach the
  focus arm through `closest()`.
- **Units for four parameters were recovered from the page's own formatter, not
  invented.** `breath`, `tone`, `attack_character` and `voice_count` carry an
  empty `label` in the dump; `PARAMS` in `index.html` declares `unit: ''` for
  all four (lines 813–815, 818) and `formatValue` (line 907) appends nothing, so
  they are genuinely unitless and the bodies say "0 to 1" and "1 to 16 voices".
  `vibrato_depth`'s APVTS label is `" cents"` while the readout renders `" c"`;
  the body spells it out, because a tooltip is where the abbreviation gets
  explained.
- **Geometry: zero movement.** `check-ui-labels --plugin O-Bassoon` is
  BYTE-IDENTICAL to the v1.1.0 baseline, in all three driven states, `moved=0`
  before and after — the surface is `position: fixed` + `visibility: hidden` +
  `opacity: 0` at rest, and that gate's visibility predicate rejects all three.
  `boot-all-uis` reads `text=35 aria=6 title=0 i18n=26` before and after,
  unchanged. No geometry pin was added, so none is claimed; the one CSS change
  is the `z-index` fix above, and reverting it ALONE re-breaks the render gate
  with two FAILs.
- **Both negative controls were run in both directions.** Removing the focus
  latch makes `[NC-2a]` fail by 5280 px² while `[NC-2b]`, the keyboard half,
  stays green — which is what makes them independent rather than one assertion
  counted twice. Removing the gate's `blur()` before the click makes `[NC-2a]`
  pass with the latch still removed, so that one line is the whole reason the
  assertion can fail at all. An over-long body planted in the served `i18n.js`
  is reported as leaving the frame, and the restore is proved byte-identical by
  hash.
- **All twelve French tooltip bodies are machine drafts.** The native-speaker
  worklist for this plugin is now 44 entries (12 tooltip, 32 label).
- **The Tuning tab still stays English for a French user** — every caption in it
  belongs to the shared `scala-tuning-engine` module. `tip.langSelect`'s body
  now says so, rather than leaving a user to read it as a bug.

## [1.1.0] - 2026-08-28

The PAGE speaks French, not only a tooltip — because this plugin never had a
tooltip.

### Added

- **31 label keys and 5 accessible-name keys in a new `Resources/ui/js/i18n.js`**,
  covering the header strip, the three tabs, the four section headings, all ten
  knob captions, the Soft/Tongued end-label pair, the whole About card, and the
  one JS-written string on the page.
- **A settings popover in the header strip**, carrying the language selector.
  One row: this plugin has no hover-help to switch on or off. It opens
  downwards, dismisses on an outside `mousedown` and on Escape, and its width is
  pinned so its own rectangle is language-invariant.
- **A `getUiLanguage` / `setUiLanguage` native-function pair and session
  persistence.** `uiLanguage` is an `std::atomic<int>` behind a two-function
  string codec, saved as a readable `"en"` / `"fr"` property on the APVTS state
  tree — deliberately NOT an `AudioParameterChoice`, so it never appears in a
  DAW automation lane and no preset can change which language somebody reads
  their plugin in.
- **`plugins/O-Bassoon/tests/i18n-states.json`**, driving the About tab and the
  settings popover so their labels are measured rather than skipped.

### Changed

- **Every native `title=` is DELETED** (contract §4). All three were the only
  help their element had, so each text moved to `data-i18n-aria` unchanged —
  the vibrato dot, the breath meter and the voice-dot row. **No hover-help prose
  was invented**; authoring that copy is a later stage. `TIP_BINDINGS` and
  `I18N` are both empty, which `check-i18n` assertion 2 reports as
  "0 tip(s) bound" rather than passing silently.
- **The tuning-panel load-failure notice is built with `createElement` +
  `setLabel`** instead of an `innerHTML` string. It now declares its own key and
  becomes a `[data-i18n]` element, so a language switch after the failure
  re-renders it instead of stranding it in the previous language.
- **Two nodes were SPLIT** (contract §5). `Version 1.0.0` became a keyed caption
  beside an unkeyed number, so the shipping version never sits inside a
  translated string; `Made by <link>` had its caption keyed in its own span.
  Four section headings gained an inner `<span>` so `applyLabel`'s `textContent`
  write cannot delete the sibling it shares its flex row with.

### Notes

- **The `.knob-label` cap is the only tight box on this page** —
  `max-width: 78px` with `nowrap` + `ellipsis`, which clips SILENTLY. Every
  caption was measured as rendered at 900 × 600. The widest French is
  `PROFONDEUR` at 72.8px, 5.2px inside the cap. `Attack Char` (73.0px) became
  `Caractère` (62.0px) rather than the literal `Car. attaque` (76.2px): 1.8px of
  margin is inside the range where a Windows/WebView2 font metric decides
  whether a caption ellipsises, and Windows metrics are hardware-blocked.
- **Six of the visible labels SHRANK in French** rather than growing.
- **Geometry.** English v1.0.0 → v1.1.0: 1 of 121 elements moved — the header
  subtitle slid 32px left for the gear cluster — and the document scroll extent
  is unchanged at 900 × 600. English → French at a fixed frame: **0 non-label
  elements moved**, measured with a full, untruncated element path.
- **The About blurb is authored to the English LINE COUNT**, not merely
  translated. A shorter first draft shrank the card by one 19.4px line and
  pulled the byline up; the geometry diff caught it.
- **The Tuning tab stays English for a French user.** Every caption in it
  belongs to the shared `scala-tuning-engine` module, referenced by path from
  `CMakeLists.txt` rather than copied, so localizing it is a cross-plugin change
  and a local edit would be reverted by `/module-upgrade`.
- All French is machine-drafted and flagged `reviewed: false`. No native speaker
  has read it.
- No parameter IDs, ranges, types, DSP behaviour or preset content changed.
