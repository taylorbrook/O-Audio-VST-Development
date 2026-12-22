# O-IntonationPad Changelog

## [2.12.0] - 2026-12-22

The pitch wheel works, envelope times are right at every sample rate, and the factory presets no longer carry DC. No parameter ID or range changed; the audible level of the factory presets stays within 0.2 dB. Not yet listened to.

### Fixed

- **Envelope times depended on the sample rate.** The envelope always ran as if at 44.1 kHz: a 2 s release lasted 1.83 s at 48 kHz and 0.92 s at 96 kHz. Attack, decay and release now last what the knobs say. At 48 kHz, attack, decay and release are therefore about 9 % longer than before; at 44.1 kHz they are unchanged.
- **Releasing a note during its decay went wrong.** With Sustain at 0 the note stopped dead with a click; with Sustain at 0.2 a 2 s release took 7.6 s. The release now takes the knob's time from any level. Moving an envelope knob no longer disturbs notes that are already releasing; they finish as they began.
- **DC in the wavetables.** Banks with sub-octaves, fifths or detuned partials added a constant offset and a step in every cycle, which aliased. In Ancient Drone the offset reached 1.92 of full scale and the output peaked at 2.75; it now peaks at 0.67. The harmonics inside each table's band limit are unchanged. (Those sub-octaves, fifths and detuned partials still do not sound at their own pitch: see NOTES.md.)
- **Host blocks larger than announced** wrote past the chorus buffer and silenced the rest of the block. Such blocks are now processed in pieces.
- **The pitch wheel did nothing.** It now bends all sounding notes by the Pitch Bend Range, smoothed over 5 ms, and a new note starts at the wheel's position.
- **Position LFO stepped once per host buffer.** It and the gain and pan smoothing now advance every 32 samples on a fixed grid, so bounces no longer depend on the buffer size.
- **Stolen voices clicked.** When a ninth note takes a voice, the old note fades over 5 ms.
- **`.kbm` import.** The mapping's reference note plays at the file's frequency: middle C at 261.63 Hz used to be forced up to 400 Hz and overwrote A4. A4 is no longer touched, a saved mapping keeps its reference, and files declaring a map size outside 0-128 are rejected.

### Testing

- New `O-IntonationPad-dsp-gate` (`tests/dsp-gate`, `-DOUARICON_BUILD_TESTS=ON`, macOS), 31 checks: all pass; 22 fail on the 2.11.6 source. `O-IntonationPad-rt-gate` passes.
- Factory presets with whole-number banks, LFOs off, at 44.1 kHz: held sound within -95 dB of 2.11.6.
- auval and pluginval strictness 10 (VST3 and AU) pass.
- Factory presets as shipped, held chord, 30 Hz and up: overall level within 0.2 dB of 2.11.6.

## [2.11.6] - 2026-12-11

**New A4 REF dial. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- The Tuning tab's A4 REF knob is now the suite's fluted dial, edited in place in the plugin's own copy of the shared tuning panel to match scala-tuning-engine 3.4.0: fluted rim, smooth cap, brown ink index line and a printed 7-dot scale with larger dots at 400 Hz, 440 Hz and 480 Hz. It replaces the plain parchment knob and its indicator bar.
- Only the index turns, now about the knob centre (the old bar pivoted 3 px above it). Size (50 px), position, caption, readout and drag are unchanged.

### Testing

- Gate counts equal 2.11.5: check-ui-labels 845 PASS; check-i18n --strict-v2 passes.
- Renders at 800 x 500, 1x and 4x, in en / fr / zh-Hans, in 42 views that show the knob (every tuning gate state and each visualization mode): every box outside the knob moves 0 px; the closest dot sits 9.5 px from the A4 REF caption below it. A same-session pixel compare against the previous build differs by 1 pixel, by 1/255, in the interval list at the far left of the circle view, 450 px from the knob; the same pixel flips between two loads of the 2.11.5 page too, so it is a text-raster flake, not this change. Nothing moves.
- In the matrix visualization the panel widens and the knob runs past the right edge of the scrolling tuning tab, as it did in 2.11.5: its own click area is clipped by 15 px there, so the right-hand dots are hidden with it. No dots are omitted for this; the layout is unchanged.
- Drag and host values from the A4 parameter give the same readouts and parameter values as 2.11.5; host values at 0, 0.25 and 1 put the index at -135 / -67.5 / +135 deg through both the drag path and the host-sync listener. Double-click, Alt-click and the wheel still do nothing on this knob, and its tooltip is unchanged.

## [2.11.5] - 2026-12-11

**New dials. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- The 37 dials are now the suite's fluted dial from the shared fluted-dial module 1.2.0: fluted rim, smooth cap, brown ink index line, printed dot scale with larger dots at minimum, centre and maximum. Only the index turns.
- It replaces the vine arc and its track ring, and the index sweeps the printed -135..+135 scale.
- The five Voice dials draw at 38 px inside their unchanged 52 px click areas (so their top dots stay inside the main panel, which clips) and the 32 Synth and Effects dials at 36 px inside their unchanged 44 px click areas, at the same centres.
- With hover help on, the dashed outline around a knob sits 1 px further out (3 px instead of 2) so it clears the printed scale; other help outlines are unchanged.
- Captions, readouts and click areas do not move.
- A bypassed section still dims its dials.

### Testing

- check-ui-labels 845 PASS, unchanged from 2.11.4; check-i18n --strict-v2 passes.
- Renders at the editor frame (800 x 500) with the Synth and Effects tabs scrolled to the top, middle and bottom, 1x and 4x, in en / fr / zh-Hans across all 19 gate states and with hover help on over every dial: every box outside the dials moves 0 px; the closest dot sits 1.9 px from the dashed hover-help outline of its own knob (Position, top dot); the Voice dots sit 1.4 px inside the main panel edge.
- Hover-help outline on a knob: offset 3 px, 1.9 px from the nearest dot; other help outlines keep 2 px.
- Drag, readout and dial double-click value entry, Alt-click and the wheel on Voices, Position and EQ Low Gain give the same values as 2.11.4; host values put the index at -135 / -67.5 / +135 deg for 0 / 0.25 / 1; no dot moves on hover.

## [2.11.4] - 2026-11-25

Real-time safety: voice stealing no longer allocates on the audio thread. No sound, parameter, preset or state change.

### Fixed

- **Voice steal allocated on every steal.** JUCE 8.0.15 `Synthesiser::findVoiceToSteal` starts with `usableVoicesToStealArray.clear()`, and `Array::clear()` frees the storage, so the `add()` after it mallocs on the audio thread each time a 9th note steals one of the 8 voices. The processor now owns an `IntonationPadSynthesiser` (`Source/DSP/IntonationPadSynthesiser.h`), the O-simpleWavetable `WtSynthesiser` / O-Bells `BellsSynthesiser` port: the same JUCE steal policy (oldest-first sort, low/top note protection, same preference order) over a fixed 64-slot stack array.

### Testing

- New `O-IntonationPad-rt-gate` (`tests/rt-gate`, built with `-DOUARICON_BUILD_TESTS=ON`, macOS): 8 `WavetableVoice`s filled, then malloc_logger armed around `renderNextBlock` over three stimuli (24 rising steals with note-offs, 40 steals from note 36, 30 repeated pitches). `IntonationPadSynthesiser` 0 allocations on all three; the stock `juce::Synthesiser` control 24 / 40 / 30. Same seeded RNG and stimulus: ported vs stock output bit-identical on all three (steal order unchanged). pluginval strictness 10 + auval pass.

## [2.11.3] - 2026-10-26

In-page preset rename / delete and Windows WebView2 hardening (ui-hardening-phase0). No DSP, parameter, preset or state change; the idle UI looks the same.

### Fixed

- **Renaming and deleting a user preset did nothing on macOS.** Both used the browser's `prompt()` / `confirm()`, which are silent no-ops in the macOS plugin WebView. Rename (✎) now edits the name in place — Enter or clicking away saves, Esc cancels. Delete (✕) now asks on the row itself: the first click turns ✕ red and the name reads *Delete preset "…"?*; a second click within 2.5 s deletes, otherwise it lapses. (The old prompts also showed a raw key instead of their text.)
- **Windows: the WebView2 user-data folder moved out of bare `%TEMP%`** to `%APPDATA%\Ouaricon\WebView2\O-IntonationPad`, created before the editor opens. `%TEMP%` is wiped by cleaners and can be locked by other processes, and the folder was shared by every plugin using it.
- **Windows: when WebView2 cannot start** (runtime missing, data folder unusable) the editor now shows a native "needs Microsoft Edge WebView2" notice with a download link, instead of JUCE's silent fallback to the legacy IE control (a "page not found" window). The synth keeps working and host automation still reaches every parameter. Same convention as O-simpleSubtractive v1.7.4.

## [2.11.2] - 2026-10-19

### Fixed
- **Clicking another dial now applies a typed value.** With a value-entry field open, pressing on a different dial left the field open and its readout frozen. The press now applies the typed value and closes the field before the new drag starts.

## [2.11.1] - 2026-10-19

### Changed
- **Master volume now starts at −6 dB** (linear 0.501187, which the 0.01 step lands on 0.50 = −6.02 dB) on new instances; it stays the last stage of the chain, after the reverb, through the existing 20 ms smoother. Factory presets no longer set it, loading a preset leaves it where you put it, and saving a user preset no longer stores it. Saved sessions recall their stored level unchanged. Range and parameter ID are unchanged.
- **Double-click a dial to type a value** — now on the dial itself as well as its readout, with O-Prism semantics: the field overlays the readout without shifting the layout, Enter or click away applies, Esc cancels, and re-entering the text on screen changes nothing. Volume takes dB (converted to its linear gain; `-inf` / `off` = silence), Hz knobs take `k`, ms knobs take an explicit `s`. **Alt/Option-click resets** a dial to its default (new — there was no reset gesture before).

### Notes
- New `getParameterDefaults` native function serves the C++ normalised defaults for the Alt-click reset.
- `PresetManager::isUserOwnedParameter()` (masterVolume): factory-preset XML keeps the live value instead of resetting it, preset loads overwrite (or add) the user-owned PARAM with the live value before `setStateInformation`, and user-preset saves drop it. Eleven factory presets set masterVolume between 0.75 and 0.9; those values are gone (a voicing follow-up, not a gain fix).

## [2.11.0] - 2026-09-27

**Every active caption now meets WCAG AA on the ground it actually sits on,
nothing renders below 9px, and the house serif actually renders.** MINOR: a UI
pass (review R4/R5), per
`.planning/quick/archive/2026-Q3/260924-nho-…/260924-nho-UI-DESIGN-REVIEW.md` Phase C. No DSP,
parameter, range, state format or i18n key changed. The knob JS is untouched,
so R7 (keyboard/ARIA knobs) is deferred.

### Changed

- **Palette tokens.** The page had 0 custom properties and the review counted
  74 hex literals. `index.html` now has 27 `:root` colour tokens and 19 `*-rgb`
  triples, with 0 hex literals outside `:root`. Every wash reads
  `rgba(var(--x-rgb), a)`. `js/app.js` carries 0 hex: the inline captions
  read `var()`, and the wavetable scope reads the tokens at draw time through
  `getComputedStyle`. `css/tuning-panel.css` maps its `--tuning-*` theme onto
  the page tokens. Its unused `.dark-theme` block is module API and was left
  as it was.
- **The ground is the paper JPG, and it is washed.** Bare, `img/paper.jpg`
  renders at a median luminance of about 0.35, where even `--ink` read
  3.1:1 and the brown readouts 1.4–3.0:1. `measure-ui` cannot see an `<img>`
  ground, so the fix was sized with a pixel probe: text hidden, transitions
  off, a 2x screenshot, and the worse of the p5/p95 glyph-band luminance.
  - The paper now draws at `opacity: 0.5` over `--paper`, which is a 0.5
    wash. At 0.4, the darkest stain still left `--ink` at 4.06:1.
  - The shell illustration moves from 0.35 to 0.25. Its darkest stripes sat
    under OSC B's GAIN caption at 4.32:1.
- **AA inks** (from `ouaricon-naturalist-001`):
  - On the washed paper only near-black clears 4.5:1. Knob readouts move
    from brown to `--ink`. The OSC A/B and GAIN captions move to `--leaf`
    (GAIN was olive `#6B8E23`, 1.1:1). The chord placeholder, ink at 0.4
    (1.7:1), is now solid `--ink` and keeps its italic.
  - Tuning-panel muted text (Intervals, Tonic, A4 REF, Stretch, PB Range,
    Scale Intervals, the True Keys hint, the degree and unit columns) moves
    from walnut (3.3–3.9:1 on its cream) to `--text-muted #6A5641`.
  - Export HTML and Generate were white on lime (2.10:1). They now use a
    `--sage-deep` fill (6.09:1). The True Keys cents move from lime text to
    `--leaf`.
  - The FX bypass buttons get OPAQUE fills, pre-composited over `--paper`.
    The On face is `--fx-on-bg` (moss-ink, 7.4:1, was 3.05:1). The Off face is
    `--fx-off-bg` with `--brown` text (6.05:1, was ink at 0.4, 1.4:1).
  - Interval-chip cents on the enabled and root chips are solid `--moss-ink`.
    They were brown at 0.6 (2.0:1) and moss-ink at 0.7 (3.0:1).
  - The frequency-count badge is de-emphasised by colour, not by `opacity`.
    The zero-cents grey `#888` is now `--text-muted`.
  - The dice-menu descriptions and the preset browser's category, factory
    and action glyphs had bone or moss at 0.4–0.6. They now use solid
    `--bone-dim` or `--moss` (≥ 4.93:1 on the dark overlays).
- **9px floor.** Keyboard note names were 6px. The chip cents, frequency
  cents and count, range badge, overflow marker, preset category and factory
  tags, and the matrix and rotation tables were 7–8px. All are now 9px. The
  rotation-table line-height pin goes from 1.125 to 1, so its cells keep the
  measured 9.00px line box.
- **Bundled EB Garamond** (`modules/ui/eb-garamond`, direct embed): 4
  SOURCES, 4 `getResource()` branches, and the stylesheet linked before the
  others.
  - Five stacks fold into one `--font-serif`: `'Garamond'`/Times, the
    tooltip and tuning `-apple-system`, the preset-tag `-apple-system`, the
    Arial-first button carriers, and the True Keys Menlo. EB Garamond's
    figures are tabular, so the Menlo column loses no alignment.
  - A `button, input, select, textarea` rule gives every form control the
    face. That includes the tuning panel's generated inputs, which fell back
    to the UA's Arial.
  - CDP resolved faces, all states, English: before, Times 3778 glyphs,
    SF 2590, Arial 722 and Menlo 20. After, EB Garamond 7196. The only
    other faces left are symbol fallbacks for ⚙ ◄ ► ✕ ✎ 🎲, which the subset
    lacks. Chinese keeps PingFang for Han.
- **Preset ◀ ▶** go from 11 to 14px. EB Garamond draws the triangles about
  25% smaller than Arial did.

### Testing

- Real-ground pixel probe (`ground-probe.js`, all 19 `i18n-states.json`
  states, scroll-clipped and occluded text excluded, hover tooltip parked):
  - below AA: en 138 → 6, fr 136 → 6, zh-Hans 133 → 6;
  - under 9px: 159 → 0;
  - min on active text: 1.02–1.08 → 4.55 (zh-Hans 4.79), median 8.34.
- `measure-ui --contrast` (en / fr / zh-Hans, 360 text nodes each):
  - below AA: 164 → 6 (45.6% → 1.7%);
  - under 9px: 159 → 0;
  - median ratio: 7.68 → 10.45.
- **The 6 remaining findings on both tools** are the captions and readouts
  of a BYPASSED effect section. `.fx-section.bypassed .fx-knobs` dims them to
  0.35 and sets `pointer-events: none`, so they form an inactive component,
  which WCAG 1.4.3 exempts. The dim is the bypass signal, so it was kept.
- `check-ui-labels` passes: no clipped labels and no non-label moves between
  English and fr/zh-Hans.
- `check-i18n`, `i18n-fr-lint` and `i18n-zh-lint` pass.
- Headless screenshots of all four tabs, the dice menu and the preset browser
  were reviewed before and after. No page errors.
- Regression surface: UI files only (`index.html`, `css/tuning-panel.css`,
  `js/app.js` inline styles and scope colours), CMake binary data, and 4
  resource branches. No DSP, parameter or state code was touched, so no
  render null test was run.

## [2.10.0] - 2026-09-05

**Simplified Chinese.** The interface, all 80 hover-help anchors and the
accessible names now render in `zh-Hans` alongside English and French — 199
entries, 276 emitter rows, the largest table in the suite's Chinese rollout so
far. MINOR: a language is added, one English hover-help body is corrected, and
the tuning panel's load order is fixed; no parameter, range, type or state
format changed, and no DSP was touched.

### Added

- **`zh-Hans` on all 199 entries** — 79 hover-help entries and 120 labels,
  captions, aria names and image alternatives, across the Voice, Tuning, Synth
  and Effects tabs. `LANGUAGES` reads three, the selector carries a third
  `<option>` written as numeric character references
  (`&#31616;&#20307;&#20013;&#25991;`), and `PluginProcessor.h`'s
  `languageCode` / `languageIndex` codec is three-way and pure ASCII.

  **DISCLOSED QUALITY LEVEL: `reviewed: 'bt'`, not `'native'`.** This project
  has no native Chinese reader, so the ship bar is a BACK-TRANSLATION: an
  independent pass that has never seen the English renders the shipped Chinese
  back into English, and the drift is read in a language this project can read.
  All 276 rows were carried through that pass **three times**:

      forward   claude-opus-5 forward draft, quick task 260905-acr, 2026-09-05
      reverse 1 claude-sonnet-4-5, fresh non-interactive session, no tools,
                cwd outside the repo
      reverse 2 claude-opus-4-1, second fresh session, fresh salt, no tools —
                a DIFFERENT MODEL, because a fresh session of the same model
                guards against correlation but not against self-agreement
      reverse 3 claude-sonnet-4-5, third fresh session, fresh salt, no tools

  Every round used a fresh salt, and the control fired each time: round 3's
  blinded row ids share none with round 1 and none with round 2.

  **Three rows failed and were re-authored.** The discriminator is collision on
  the page, not drift distance — can a reader on this page confuse this string
  with another control on it?

  - `Stretch` was drafted on the glossary root `延展` and came back as
    "Sustain" on the caption and "Spread" on the tooltip title. Both name a
    different control on this same page: the envelope sustain is `延音`
    (sharing the first character) and the stereo spread is `展宽` (sharing the
    second). One row colliding with two neighbours. Now `拉伸`, which shares no
    character with either; rounds 2 and 3 both returned "Stretch".
  - `Timing` was drafted on `时值` and **two different models in two sessions
    both returned "Duration"** — and they are right about the Chinese: `时值`
    is a note's value in beats, while this control is a random timing offset
    per chord voice. Agreement across two models is what makes it an evidenced
    defect rather than one reader's preference. Now `时序`; round 3 returned
    "Timing".
  - `Pitch circle` was drafted on `音高圆盘` and came back "Pitch wheel" —
    which on this page is a real and different thing, described in the PB Range
    tip. Now `音高圆环`; round 3 returned "Pitch circle".

  `reviewed: 'native'` stays OPEN and is printed by the lint's R1 rule on every
  run. Nothing here has been read by a native speaker.

- **A CJK font tail on every stack that can render a Han glyph**, in BOTH
  `index.html` and `css/tuning-panel.css`, placed BEFORE the trailing generic.
  Chromium resolves a bare generic against the document's `lang`, so under
  `zh-Hans` it is already a Chinese face and a tail written after it is never
  consulted. Verified by computed style across all 19 states: 103 Han-bearing
  nodes of 291 visible, all 103 reaching a PingFang SC stack.

### Fixed

- **Nineteen font stacks named no face this machine has.** Eighteen read
  `'Garamond', serif` in the markup, and the nineteenth — the purest case in
  the suite — was a lone `font-family: monospace` in `css/tuning-panel.css`,
  naming nothing at all, so BOTH its Latin and its Han were resolved by the
  document language. Garamond is absent here (0 family matches, against 4 for
  Times New Roman and 4 for Menlo), so every one of the eighteen reached its
  trailing generic for every codepoint including Latin. **An editor who read
  only the markup would have covered eighteen of nineteen and left the worst
  one.** All now name an installed face; the mono stack takes
  `'Menlo', 'Consolas'` ahead of the tail.

- **Thirteen `<button>` elements rendered their Chinese through no declaration
  at all.** A form control does not inherit `font-family` — the UA stylesheet
  gives it one, here Arial — so a sweep that reads every declaration in both
  files finds nothing wrong with them and only computed style finds them. Arial
  has no Han glyphs, so their Chinese captions were resolved by the
  document-language fallback. Arial is kept FIRST so the Latin metrics of the
  English and French arms do not move.

- **Thirty-five text leaves grew 2 to 4 px on the Chinese arm**, cascading to
  +17 px on the tuning panel and +18 px on the dice menu. `line-height: normal`
  is not a number: it is whatever the resolved face calls its natural line box,
  and the resolved face changes with the document language. Thirteen pins and
  three floors, each derived from that leaf's own measured English box — height
  minus its own padding minus its own border, divided by its own line count,
  divided by its own font-size. Unitless, scoped, never global, and no-ops in
  English and French.

- **The rotation table's mode column collapsed to one character wide.** A Latin
  word's min-content width is the whole word; Chinese breaks between any two
  Han characters, so `模式` has a min-content width of one glyph. The
  auto-sized column shrank from 34.06 px to 20.98 px and wrapped its own header
  to two lines, taking the table from 205 px to 217 px. Repaired with `nowrap`
  **and** a `min-width` floored at the English box — neither works alone.

- **The tuning panel's 80 tip anchors did not exist when the first sweep ran.**
  Seventeen `TIP_BINDINGS` selectors resolved to nothing on that pass. They
  were bound by a later re-sweep and DID carry their tips at settle — measured,
  80 of 80 in all three languages, so this was never user-visible — but the
  page spent its first frames with a seventeen-anchor hole in the help layer,
  and the boot census could not tell that hole from a permanent one. The import
  is now static and the panel's synchronous `render()` runs at module top
  level, ahead of the first sweep; `render()` is idempotent so `init()`'s own
  call is a no-op rather than a second subtree the sweep has never seen. The
  asynchronous half now waits for `DOMContentLoaded` explicitly rather than
  being pushed past it by an accidental network round trip.

- **The language hover-help enumerated the selector's options**, in English and
  in French. True while the selector held two entries and false the moment this
  version added a third. Deleted rather than widened. The GEAR body is the
  opposite case and was deliberately left alone: it names both of its choices
  and is correct — checked, not assumed.

### Verification

`check-i18n` exit 0 with `LANGUAGES` reading three; `check-ui-labels` exit 0,
0 FAIL on the English, French and Chinese arms across all 19 states;
`i18n-zh-lint` 0 findings with three `termNote` exemptions reported —
authored under that lint as a **gate** rather than a report, and it blocked one
of this version's own corrections until the exemption was stated on the tooltip
title as well as the caption; `i18n-fr-lint` exit 0; `boot-all-uis
--strict-tips` 0 dead and 0 late bindings, with O-Bells still reporting its
known 2 as the control that the census is not blind. Zero Han characters
anywhere under `Source/**`, with the positive control fired on the same run.
`auval -v aumu OuIP OuDv` AU VALIDATION SUCCEEDED.

## [2.9.2] - 2026-09-03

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


## [2.9.1] - 2026-08-31

French copy revised. Stage N of the repo-wide i18n rollout.

### Changed

- **52 French entries revised** (of 199) against the suite glossary and lint: 19
  terminology, 26 typography, 1 grammar, 6 meaning. The visible ones: the Tuning tab
  reads **Accord** rather than *Gamme* (French keeps *Accord* for a tuning system and
  *Gamme* for a scale, and this page shows both); the ADSR row reads **Déclin /
  Maintien / Relâch.** rather than *Chute / Tenue / Extinct.*; **Mix** replaces
  *Dosage* and *Mixage* on the four dry/wet controls and in their tooltip bodies;
  **Réverb** replaces *Réverbe*, **Amort.** replaces *Amortis.*, and the settings
  popover says **Aide au survol** rather than *Aide*, which is what its own switch
  tooltip already called it.
- **Typography, throughout the French copy**: a no-break space before every `%`, `:`
  and `;` and between every number and its unit (*5000 ms*, *20000 Hz*, *±12 dB*,
  *1200 cents*, *48 st*), and inside the guillemets of the delete-preset prompt. The
  three EQ tooltips use `±` where they used the ASCII `+/-`.
- **Four French sentences said something the English does not.** The timing tooltip
  promised *un plaqué naturel* — a block chord — for a control that offsets each voice
  in time, and now says *un égrenage naturel*; the A4-reference tooltip named the pitch
  *La3* against a caption reading *RÉF. A4*, and now names *A4*; the scale-generator
  tooltip had dropped "custom"; and the Sound-Only dice caption said *Conserve gamme,
  accord et volume*, which reads backwards once the Tuning tab stops saying *Gamme*.
- **`<html lang>` now follows the language selector** (canon change, all plugins), so
  assistive technology reads the page in the language it is displayed in.

## [2.9.0] - 2026-08-28

### Added

- **The PAGE speaks French, not only the hover help.** Every control caption, section
  heading, button face, tab name, dialog title, accessible name and status line is now a
  key in `Source/ui/public/js/i18n.js` and re-renders on a language change with no reload
  and no stale English survivor. A gear popover in the tab row holds the language selector
  and the hover-help switch; the choice rides the APVTS state tree as a non-parameter
  `uiLanguage` property and is restored with the session.
- **The C++ language pair, created from scratch.** This plugin had no
  `setTooltipsEnabled` bridge to join, so `getUiLanguage` / `setUiLanguage` are new
  registrations, with a new `std::atomic<int> uiLanguage` behind a `languageCode` /
  `languageIndex` codec on the processor. It is deliberately NOT an
  `AudioParameterChoice`: it must not appear in a DAW automation lane and a preset must
  not be able to change which language somebody reads their interface in.

### Changed

- **The second tooltip renderer is DELETED, not disabled.** v2.8.4's positioner never
  measured — it tested `top + 60 > window.innerHeight` against a tooltip height it never
  took, `left + 220 > window.innerWidth` against a width it never took, and centred on
  `rect.left + rect.width / 2 - 110` with the same 220 baked in a third time. It is
  replaced by the measure-then-pin runtime from O-ReverseDelay: title/body pair, dwell
  delay, width released-measured-and-pinned before `left` is applied, vertical flip,
  vertical clamp, horizontal clamp, and an arrow offset recomputed AFTER the clamp.
  `grep -rn 'tooltipHeight\|tooltipWidth\|data-tooltip' Source/ui/public/` returns
  nothing outside comments.
- **The controller moved out of `index.html` into `js/app.js`.** It was a 1,435-line
  inline `<script type="module">`; the served tree now has the same shape as every other
  canon-v2 plugin. `js/tuning-panel.js` and `js/constants.js` are unchanged in shape.
- **The knob factory builds with `createElement`, not `innerHTML`,** and every caption is
  applied by the CALLER with a plain string literal key. A `{ id, labelKey }` table
  through a loop fails `check-i18n` assertion 13 and would have reported all 37 captions
  as dead translations under assertion 15.

### Fixed

- **`TOOLTIPS.voicingMode` was dead copy.** It was applied by `makeKnob()`, and there has
  never been a voicingMode KNOB — the control is a `<select>` carrying its own, different
  tooltip. 38 table entries, 37 knobs. Not carried forward.
- **Six geometry pins, every value a rendered box measured in both languages.** The
  both-language diff reported **303 non-label elements moved** before them and **0** after:
  `.knob-container` width pinned per size class (84 px / 72 px, from "Complexity" at 80.78
  and "Fréq. méd." at 69.48); `.tab-nav` pinned to 392 px with `flex: 1 1 0` buttons;
  `.preset-save-btn` pinned to 60 px; `.interval-quick-btns` to 101 px; `.viz-mode-toggle`
  height pinned to 34 px; `.tonic-label` and `.octave-stretch-label` to 44 px and 54 px.
  The tuning-panel pins live in `index.html`'s `<style>`, not in `css/tuning-panel.css`,
  so the vendored stylesheet is not forked.

### Notes

- **Sixty-three of the seventy-seven tooltips were HAND-SPLIT.** The plan expects copy
  authored as `"Label: sentence."` split on the first `": "`; that shape holds on 14 of
  them. 61 were authored as a bare sentence with no colon, and 2 more have a colon that is
  not a title separator (`Normal: mono delay. PingPong: …` would have been titled
  "Normal"; the A4 reference tip's first `": "` is 71 characters in). Every hand-split
  title is the control's OWN EXISTING English caption — no hover-help prose was authored,
  which is Stage M's job — and every body is byte-identical to v2.8.4.
- **The counts in the plan were wrong and are corrected here.** "~37 tips" is a grep
  count; parsed out of the DOM there are **77 live anchors carrying 74 unique strings**
  (20 in `index.html`, 17 in the tuning panel's template, 37 applied by `makeKnob`, 3 on
  the wavetable/delay dropdowns), plus 3 new controls. Three tips are worn by two controls
  each and share one key.
- **Two contract §6 rewrites,** both composed with a count and an inflected noun, both
  reachable at n = 0: `Intervals (12 notes)` → `Intervals: 12` and `12 notes` →
  `Notes: 12`. The English loses the word "notes" from the interval header; that is the
  visible cost of authoring around the inflection rather than building a plural engine.
- **`grep -rn 'data-i18n' js/tuning-panel.js` is a real key reference.** Two repo-level
  gate assumptions had to be fixed before this plugin could pass, each in its own commit
  ahead of this one: `check-i18n` assertion 12 classified injected MARKUP as prose, and
  assertion 15 could not see a key declared inside injected markup.
- **The vertical clamp IS independently reproducible here,** unlike on O-Polystutter,
  O-Lyrica and O-SpectralShaper. Removing it and re-hovering all 184 rendered tips reports
  two French tips off the bottom of the frame, by 53 px and 67 px, both on tall tuning-tab
  anchors. The sweep is not blind: removing the HORIZONTAL clamp instead reports 26
  off-frame tips out to 74 px.
- All French is machine-drafted and flagged `reviewed: false` — 199 entries, 79 tooltip
  and 120 label. No native speaker has read it.

## [2.8.4] - 2026-08-02

### Fixed

- **EQ blows up to Inf/NaN on any EQ parameter change (Windows CI pluginval failure).** The
  v2.8.3 release run failed `build-windows` in the pluginval strictness-10 *Automation* and
  *Fuzz parameters* tests with Inf/NaN/subnormal output. Root cause (reproduced locally on
  macOS with `--random-seed 0x5e6bc4b` — the bug is cross-platform; earlier green runs were
  fuzz luck): `EQProcessor::updateCoefficients()` copied the **6 raw** values returned by
  `IIR::ArrayCoefficients::makeXXX` (`{b0,b1,b2,a0,a1,a2}`) over
  `Coefficients::getRawCoefficients()`, but `IIR::Coefficients` stores **5 normalised**
  values (each divided by a0, a0 dropped). The feedback polynomial was mis-aligned (raw a0
  landed in the a1 slot, unnormalised) → the shelf/peak filters went unstable to Inf on the
  first coefficient update. Plain playback was clean because the EQ defaults sit inside the
  ±0.1 dB process gate — only automation/fuzz triggered an update. Fix: assign through
  `Coefficients::operator=(std::array)`, which normalises by a0; still RT-safe because
  `prepare()` pre-reserves the coefficient Array's ≥8-slot storage, so the audio-thread
  assignment never allocates. Verified: seeded repro seeds `0x5e6bc4b`/`0xbd3fa3` + 2 random
  strictness-10 runs all pass; per-stage non-finite instrumentation confirmed the EQ stage
  as the sole source before the fix and clean after.
- **Note:** O-Bells `Source/DSP/EQProcessor.cpp` contains the identical raw-copy pattern
  (3 call sites) and needs the same fix. O-Chorus and O-MultiBandCompressor were audited
  and are correct.

## [2.8.3] - 2026-08-02

### Fixed

- **Windows build failure (MSVC C2440/C2119).** MSVC rejects `SafePointer(this)` init-captures
  inside nested lambdas; all five `FileChooser::launchAsync` callbacks in `PluginEditor.cpp`
  now hoist the `SafePointer` to a local and capture it by value (same fix as O-Lyrica v2.3.3).
  Behaviour is unchanged on all platforms.

## [2.8.2] - 2026-07-09

Safe INFO-tier cleanup sweep from the v2.8.0 deep code review (`CODE_REVIEW.md`). Dead-code /
cosmetic only — **no behavior change, no parameter/state/UI change.** All Critical + Warning findings
were already resolved in v2.8.1.

### Changed

- **IN-01 — Extracted duplicated silence threshold.** The literal `0.0001f` appeared 4× in
  `WavetableVoice::renderNextBlock` (amplitude early-out + base/spacing/inversion mix skips). Replaced
  with a single file-scope `constexpr float kSilenceThreshold = 0.0001f;`. Identical numeric behavior.
- **IN-02 — Removed dead voice methods.** `WavetableVoice::setWavetablePosition` /
  `setWavetablePosition2` (the non-LFO variants) were never called — the processor drives position
  exclusively through `setWavetablePositionWithLFO` / `...2WithLFO`. Deleted both definitions and
  declarations. (The oscillator-level `WavetableOscillator::setWavetablePosition`, called by the
  WithLFO paths, is untouched.)
- **IN-04 — Removed 5 registered-but-never-called native functions** from `PluginEditor.cpp`:
  `setTuningIntervals`, `setTemperamentPreset`, `getTemperamentPreset`, `getEmbeddedTuningCategories`,
  `getPresetCategories`. No JS `getNativeFunction(...)` call resolves to any of them (the UI uses
  hardcoded category lists and the APVTS attachment path for temperament). The `parseAndApplyIntervals`
  and `checkAndResetForScaleChange` helpers they shared remain live (still used by `applyGeneratedScale`
  / `loadEmbeddedTuning` / file-load paths). `tuning_temperamentPreset` remains automatable via APVTS —
  removing its dead WebView accessors accepts it as automation-only (report IN-06).
- **IN-05 — Fixed `tuning-panel.js` docstring.** The usage example told callers to pass
  `window.__JUCE__` (the low-level postMessage handler, which has no `getNativeFunction` → an all-dead
  panel). Corrected to pass the `Juce` ES-module namespace, matching what `index.html` already does.
- **IN-07 — Dropped unused `numBanks` parameter** from `wireWavetableDisplay` in `index.html` (bank
  index comes from `bankState.getChoiceIndex()`; the argument was never referenced). Updated both call
  sites.

### Notes

- Remaining deferred INFO findings: IN-06 (temperament has no UI control — now formally automation-only
  per the IN-04 accessor removal), IN-09 (torn frequency-table read — moot since CR-05 moved rebuilds
  off the audio thread), IN-10 (reverb pre-delay click / `getActiveNotes` UI race — cosmetic), IN-11
  (`smoothedGainB` flush — mitigated by `ScopedNoDenormals`). No RT-safety or correctness findings remain.

## [2.8.1] - 2026-07-08

Resolves all Critical + Warning findings from the v2.8.0 deep code review (`CODE_REVIEW.md`).
No parameter IDs, ranges, types, or state format changed — presets and sessions load unchanged.

### Fixed

- **CR-01 — Wavetable bank generation could run on the audio thread.** `WavetableVoice::setWavetableBank/Bank2` called `BankCache::getBank()` every block, whose slow path allocates a ~22 MB `MipmapTable` and runs additive synthesis under a mutex. **Root cause:** the pre-warm was fire-and-forget and callers hit the locking `getBank` unconditionally. **Fix:** added lock-free `BankCache::getBankIfReady()` (audio thread never locks/allocates), gated the setters on an actual index change (folds in IN-03), and `prepareToPlay` now synchronously warms the two currently-selected banks before audio starts. A switch to a not-yet-warmed bank keeps the current bank until the background warm completes.
- **CR-02 — WebView knob readouts ignored `NormalisableRange` skew.** `setupKnob` displayed `min + norm*(max-min)` (linear), so ~10 skewed knobs read wrong (filterCutoff ~8× off) and Master Volume showed nonsense dB; double-click edits wrote wrong values. **Fix:** the readout is now driven by `state.getScaledValue()` (the true C++ engineering value); the display/range-endpoint ratio handles unit conversion (s→ms, gain→%), Master Volume uses `20·log10(gain)`, and the double-click inverse maps display→scaled→normalised (skew-aware). Linear knobs are behavior-identical.
- **CR-03 — FileChooser `launchAsync` completions captured raw `this`.** Closing the editor while a tuning file dialog was open dereferenced a destroyed editor and invoked a `complete` callback owned by the dead WebView. **Fix:** all 5 dialogs now capture a `Component::SafePointer` and bail with a bare `return` on the null path (no `complete()` call — it is itself a UAF).
- **CR-04 — EQ heap-allocated IIR coefficients on the audio thread.** `updateCoefficients()` called `Coefficients::makeLowShelf/makePeakFilter/makeHighShelf` (each `new`-allocates a ref-counted `Ptr`) every block during automation. **Fix:** switched to `ArrayCoefficients` (stack `std::array<float,6>`) copied in place via `getRawCoefficients()`; `prepare()` does the one-time allocation.
- **CR-05 — Automatable tuning params ran mutex + `make_shared` + 128×`pow` on the audio thread.** APVTS dispatches `parameterChanged` synchronously on the calling thread, so host automation of Master Tune / Octave Stretch / Pitch Bend / Temperament rebuilt the frequency table on the audio callback. **Fix:** `parameterChanged` now stashes the value into an atomic + dirty flag and `triggerAsyncUpdate()`s; the real `TuningEngine` work runs in `handleAsyncUpdate()` on the message thread (`getFrequency` already reads the table lock-free).
- **CR-06 — Factory presets seeded from live state, not defaults.** `buildFactoryPresetXml` started from `copyState()` (current values) then applied only sparse overrides, so unspecified params inherited whatever was loaded before, and "Init" (empty overrides) never re-inited. **Fix:** every PARAM is reset to `param->convertFrom0to1(param->getDefaultValue())` before overrides are applied. User presets (full-state saves) are unaffected.
- **WR-01 — `generateChord()` heap-allocated on every note-on.** It returned a `std::vector<ChordVoice>` by value and built more vectors internally (intervals, Drop-2 close-voice copy). **Fix:** `ChordGenerator` now uses pre-reserved member scratch buffers (reserved in the ctor) and `generateChord` returns a `const&` — no allocation in steady state (single-threaded audio use).
- **WR-02 — `keyRoot` (an `AudioParameterChoice`) was wired through a `WebSliderRelay`.** It worked only by coincidence of the linear choice mapping. **Fix:** converted to `WebComboBoxRelay` + `WebComboBoxParameterAttachment` + `getComboBoxState`/`setupComboBox`, matching the other five choice params.
- **WR-03 — Delay/reverb delay lines overflowed above 96 kHz.** Fixed 192000 / 19200-sample ctor sizes cover only up to 96 kHz for the 2.0 s delay / 200 ms pre-delay maxima. **Fix:** each `prepare()` now `setMaximumDelayInSamples(ceil(maxSeconds·sampleRate)+1)`. (auval 192 kHz render test passes.)
- **WR-04 — Preset name used verbatim as filename.** A "/" (or Windows-illegal char) silently dropped the save into a subfolder / failed the write. **Fix:** `getPresetFile` sanitizes via `juce::File::createLegalFileName`, and `savePreset` rejects names that sanitize to empty.
- **WR-05 — Chord base MIDI note passed unclamped.** Extreme voicings (Thirds/Quartal/Quintal at a high root) could push the base note past 127. **Fix:** clamp `baseMidiNote` to [0,127] alongside the spacing/inversion notes.
- **WR-06 — Fallback single-voice path discarded the NE offset and bypassed the TuningEngine.** It built the note from `getMidiNoteInHertz` after `applyPendingTuning` had already consumed the NE slot. **Fix:** the fallback now uses `resolveFrequency(note, 0.0) * neRatio`, consistent with the chord path. (Latent — the branch is not taken in the current default configuration.)

### Notes

- **Build-metadata fix (follow-up).** `CMakeLists.txt` set the version via the non-existent `juce_add_plugin` keyword `PLUGIN_VERSION`, which JUCE's argument parser silently ignores — the bundle fell back to `PROJECT_VERSION` and reported **1.0.0** in the VST3/AU `Info.plist`. Corrected to the recognized `VERSION "2.8.1"` keyword so the shipped bundles report the true version. No code, parameter, or state change.
- Also bumps the stale PLUGINS.md registry row (2.7.2 → 2.8.1) — folds in IN-08.
- Info findings IN-01/02/04..07/09..11 were out of scope for this pass and remain open (see NOTES.md → Known Limitations).

## [2.8.0] - 2026-04-26

### Added

- **adds VST3 Note Expression microtonal support for Dorico** (per O-Lyrica 2.3.0 reference shape). End users must set Microtonality to "VST3 Note Expression" on the assigned Dorico expression map.
- **Shared `note-expression` module adoption** (`modules/tuning/note-expression` v1.0.0).

### Technical notes

- **Composition with TuningEngine + chord generator (multi-sub-voice).** `WavetableVoice::startNote` derives a multiplicative NE delta from the noteOn MIDI pitch via `applyPendingTuning(table, midi, 1.0)` and applies it to every sub-voice's `resolveFrequency` result. NE deltas correlate to the original noteOn pitch (Pattern 1: noteId, not pitch); sub-voice octave shifts inherit the tuned root, so chord intervals remain musically correct relative to Dorico's microtonal root pitch.
- **Files modified:** `Source/PluginProcessor.{h,cpp}`, `Source/DSP/WavetableVoice.{h,cpp}`, `CMakeLists.txt`.
- **Version bump rationale:** MINOR (2.7.2 → 2.8.0) — new user-visible feature, backward compatible, no preset impact.

## [2.7.2] - 2026-03-09

### Added
- Preset system with save/load/browse/rename/delete and 12 factory presets

### Fixed
- CMakeLists.txt version synced (was stale at 2.4.7)
- Cross-platform preset folder paths for Windows/Linux compatibility
- Replaced heap-allocating vector with constexpr array in processBlock

## [2.7.1] - 2026-03-09

### Fixed
- CMakeLists.txt `PLUGIN_VERSION` synced to 2.7.0 (was stale at 2.4.7)
- `PresetManager::getUserPresetFolder()` now uses platform-conditional paths (macOS: `~/Library/Audio/Presets/`, Windows/Linux: `userApplicationDataDirectory`)
- Replaced `static const std::vector<int>` in `processBlock` with `constexpr std::array` and pointer-based interface to eliminate heap allocation

## [2.7.0] - 2026-03-09

### Added
- **Preset system** with save/load/browse/rename/delete functionality
  - User presets stored as XML in `~/Library/Audio/Presets/Ouaricon/O-IntonationPad/`
  - Preset browser overlay with category filtering (Ambient, Cinematic, Classic Pads, Drones, Experimental)
  - Prev/Next navigation buttons for quick preset browsing
  - Save dialog with name input and category selection
  - Rename and delete support for user presets (factory presets are read-only)
- **12 factory presets** demonstrating the plugin's range:
  - **Classic Pads:** Init, Pythagorean Fifths, Glass Bells, Warm Analog
  - **Ambient:** Deep Space, Crystal Cave
  - **Cinematic:** Film Score, Cinematic Tension
  - **Drones:** Ancient Drone, Sacred Geometry
  - **Experimental:** Microtonal Explorer, Whisper Texture
- `PresetManager` class handling all preset I/O via native functions
- 9 new native functions: `getPresetList`, `getPresetCategories`, `loadPreset`, `savePreset`, `deletePreset`, `renamePreset`, `loadNextPreset`, `loadPrevPreset`, `getCurrentPresetName`

## [2.6.0] - 2026-03-09

### Added
- Parameter randomization with three modes callable from UI dice button:
  - **Gentle**: ±15% variation from current values — subtle exploration
  - **Wild**: Full range randomization with musically constrained ranges (filter cutoff biased to 200Hz–12kHz, wet mixes capped at 50–65%, sustain stays above 20%)
  - **Sound Only**: Randomizes wavetable banks, positions, filter, LFO, envelope, and effects — preserves key root, voicing mode, voice count, complexity, stereo spread, all tuning parameters, and master volume
- Dice button (🎲) in the header area with click-to-open dropdown menu for mode selection
- Roll animation on the dice button when randomizing
- `randomizeParameters` native function for WebView → C++ communication

## [2.5.0] - 2026-03-09

### Added
- Voicing Mode parameter with 7 chord voicing strategies:
  - **Free** (default): Original behavior — voices spread across octaves round-robin
  - **Close**: All voices constrained within one octave
  - **Open**: Voices spread across 2 octaves (odd voices shifted up one octave)
  - **Drop-2**: Close voicing with 2nd-highest note dropped down one octave
  - **Thirds**: Voices stacked in major 3rds from root (scales proportionally for microtonal tunings)
  - **Quartal**: Voices stacked in perfect 4ths from root
  - **Quintal**: Voices stacked in perfect 5ths from root
- Voicing Mode dropdown in the Voice tab UI (between Key Root and Intervals)
- `voicingMode` APVTS choice parameter (automatable, saved in presets)

## [2.4.8] - 2026-03-09

### Fixed
- Voice state race in `getActiveNotes()` — UI timer could read partially-initialized sub-voice arrays
  - **Root cause:** `activeSubVoices` was a plain `int` set BEFORE array initialization in `startNote()`. The 30Hz UI timer calling `getActiveNotes()` could observe the new count while info/gain arrays were still being populated, reading uninitialized data
  - **Fix:** Changed `activeSubVoices` to `std::atomic<int>` with `memory_order_release` store AFTER all arrays are fully initialized. UI reads via `memory_order_acquire`, guaranteeing all array writes are visible before the count
- Weak memory ordering on `TuningEngine::frequencyTable` — audio thread could see partially-rebuilt table
  - **Root cause:** All 128 atomic stores in `rebuildFrequencyTable()` and the load in `getFrequency()` used `memory_order_relaxed`, providing no cross-thread visibility guarantee. After a temperament change, the audio thread could read a mix of old and new frequencies
  - **Fix:** Added `frequencyTableVersion` atomic counter — `rebuildFrequencyTable()` increments with `memory_order_release` after all stores; `getFrequency()` loads with `memory_order_acquire` before reading, ensuring the fully-rebuilt table is visible
- Unguarded `scaleName` read in `getActiveTuningName()` — data race with UI thread
  - **Root cause:** `scaleName` (a `juce::String`) was read without holding `intervalMutex`, but written under the mutex in `setCustomIntervals()`/`setSingleInterval()`. Concurrent UI read during a temperament preset change could observe a torn string
  - **Fix:** Added `std::lock_guard<std::mutex>` on `intervalMutex` around the `scaleName` read (only taken in the non-12-TET path, so no overhead for the common case)
- Stale filter LFO phase — cutoff modulation frozen within each audio block
  - **Root cause:** `currentLfoPhaseA` was captured once at block start (line 567) and reused unchanged across all 32-sample sub-blocks in the filter modulation loop. The LFO value was identical for every sub-block, causing the filter to step rather than sweep
  - **Fix:** Replaced static capture with a running phase variable (`filterLfoRunningPhase`) that advances by `lfoPhaseIncrementA * samplesThisBlock` after each sub-block, producing smooth per-sub-block filter movement

## [2.4.7] - 2026-03-09

### Fixed
- Detached `std::thread` for BankCache pre-warming could outlive plugin instance
  - **Root cause:** `std::thread(...).detach()` in `prepareToPlay()` is fire-and-forget — if the plugin is destroyed while the thread is still running, undefined behavior
  - **Fix:** Replaced with `std::async` stored as `std::future<void>` member; destructor calls `.wait()` to join before teardown
- Double-buffer race in `setIntervalEnabled`/`resetEnabledIntervals` when two UI calls interleave
  - **Root cause:** Both functions read `activeSnapshotIndex_` with relaxed ordering, write to the computed inactive slot, then store. Two interleaved calls read the same index, both write to the same slot, and the second store silently drops the first's changes
  - **Fix:** Replaced `store` with `compare_exchange_weak` CAS loop — if another call flipped the index between read and write, retry from the updated index. Applied to all 3 double-buffer write sites (`setIntervalEnabled`, `resetEnabledIntervals`, `setStateInformation`)
- Dangling pointer to interval snapshot data readable by audio-thread voices
  - **Root cause:** `WavetableVoice::cachedEnabledDegrees` stored a `const std::vector<int>*` pointing into the active `IntervalSnapshot`. After the UI flips the active index, the old slot becomes the inactive target for the next UI write — creating a data race if a voice reads the stale pointer during `startNote()` while the UI mutates the now-inactive slot
  - **Fix:** Changed from `const std::vector<int>*` to `std::vector<int>` (value copy). `setChordGenerationParams` now accepts `const std::vector<int>&` and copies by value, isolating voice data from snapshot mutations

## [2.4.6] - 2026-03-08

### Fixed
- Zipper noise on master volume and filter cutoff when automated
  - **Root cause:** `buffer.applyGain(masterVolume)` applied a single gain value per block with no interpolation; `filter.setCutoffFrequency()` set cutoff once per block — both produce audible stairstepping when DAW automation changes the value between blocks
  - **Fix:** Added `juce::SmoothedValue<float>` (20ms linear ramp) for both parameters. Master volume now applies per-sample smoothed gain. Filter cutoff processes in 32-sample sub-blocks with smoothed cutoff updates, preserving LFO and velocity modulation on top of the smoothed base value

## [2.4.5] - 2026-03-08

### Fixed
- Audio dropouts on first wavetable bank switch
  - **Root cause:** `BankCache::getBank()` lazy-allocated ~22MB `MipmapTable` under per-bank mutex on the audio thread when a bank was accessed for the first time, blocking `processBlock()` for the duration of generation
  - **Fix:** Added `BankCache::preWarmAll()` static method; `prepareToPlay()` now spawns a detached background thread that pre-generates all 20 banks before the audio thread needs them. Existing double-checked locking (acquire/release atomics + per-bank mutex) ensures correct synchronization if the audio thread races a bank still being warmed

## [2.4.4] - 2026-03-08

### Fixed
- Wavetable waveform canvases in Synth tab displaying solid black with no wave shape
  - **Root cause:** `resizeCanvas()` called in constructor before canvas was inserted into DOM — `clientWidth`/`clientHeight` returned 0, creating a 0x0 canvas buffer that could never render. Regression from v2.4.2 fix which moved resize to construction-only.
  - **Fix:** Replaced eager `resizeCanvas()` with `ResizeObserver` that fires after browser computes layout. Added guard against zero dimensions. Observer also triggers redraw on any future resize.

## [2.4.3] - 2026-03-08

### Added
- Integrated Ouaricon licensing module (compile-flag gated, OFF for local dev builds)

## [2.4.2] - 2026-03-06

### Fixed
- Waveform visualizer flickering during LFO animation
  - **Root cause:** `resizeCanvas()` was called inside `fetchAndDraw()` every frame — setting `canvas.width`/`canvas.height` implicitly clears the canvas, creating a blank flash during the async native IPC round-trip
  - **Fix:** Resize only once at construction; added fetch coalescing to prevent overlapping async calls from racing

## [2.4.1] - 2026-03-06

### Changed
- Wavetable waveform canvases now animate with LFO modulation — displays update at 30 Hz showing the effective wavetable position after LFO Rate + Depth are applied (per oscillator)
- Envelope/filter row (Attack, Decay, Sustain, Release, Filter, Flt LFO, Vel>Flt, Volume) and randomization row (Timing, Detune) now use compact `small` knobs to prevent clipping

### Technical
- Added `std::atomic<float>` modulated position members to PluginProcessor, updated per processBlock
- New `wavetableModPos` event emitted from timerCallback with `{posA, posB}` JSON payload
- JS listener redraws both WavetableDisplay instances using current bank index + modulated position

## [2.4.0] - 2026-03-06

### Added
- Wavetable waveform visualization canvas next to each oscillator dropdown (OSC A & OSC B) in the Synth tab
  - 120x68px dark-themed canvas with green waveform stroke and gradient fill matching plugin aesthetic
  - Real-time updates when wavetable bank or morph position changes
  - DPR-aware rendering for crisp display on Retina screens
  - C++ native function `getWavetableFrameForPosition` bridges wavetable frame data to WebView (256 sample points per frame)

## [2.3.0] - 2026-03-05

### Added
- 4 new mellow wavetable banks (16→20 total):
  - **Soft Flute** — breathy, fundamental-heavy with faint odd harmonics and micro-detuned breathiness
  - **Velvet Pad** — ultra-smooth even harmonics with steep rolloff, creamy analog pad texture
  - **Whisper** — micro-detuned partial pairs at low amplitudes, ghostly airy shimmer
  - **Deep Haze** — sub-dominant with slow-blooming mid partials, foggy ambient warmth

## [2.2.7] - 2026-03-05

### Refactored
- Removed redundant `<script>` tag for `check_native_interop.js` (already imported via `juce/index.js`)
- Merged duplicate `.tuning-panel` CSS rule blocks into one
- Removed empty `.tuning-panel.compact .interval-list` CSS rule
- Extracted `setSliderFromRange()` helper to deduplicate normalisation pattern in `setOctaveStretch()` and `setPitchBendRange()`
- Fixed redundant ternary `cents.toFixed(isOctave ? 1 : 1)` → `cents.toFixed(1)`
- Extracted `NOTE_NAMES` into shared `js/constants.js` module, replacing 3 duplicate definitions across `index.html` and `tuning-panel.js`

## [2.2.6] - 2026-03-05

### Refactored
- `renderNextBlock()`: pre-compute `amplitudeGain*smoothedGainA*panL` (and panR, gainB variants) into 4 locals before the oscillator loop, eliminating 12 redundant multiplications per sub-voice per block
- `startNote()`: extracted `initializeSingleSubVoice()` helper that initializes all 6 oscillators + 3 infos for one sub-voice slot — fallback branch now shares code with the main chord-generation loop
- `getActiveNotes()`: extracted `tryAdd` lambda to deduplicate three near-identical gain-check-then-push blocks into one helper called 3× per sub-voice
- `WavetableOscillator::processBlockStereo()`: replaced single `if (phase >= 1.0f) phase -= 1.0f` with `phase -= std::floor(phase)` for correctness at extreme frequencies, matching `advancePhase()` style
- `PluginProcessor` LFO phase wrap: replaced single-subtraction wrap with `std::fmod()` for robustness when large block sizes cause multi-period phase jumps

## [2.2.5] - 2026-03-05

### Refactored
- EQProcessor: extracted `updateCoefficients()` helper called from both `prepare()` and `process()`, added dirty-flag caching so coefficients only recompute when parameters change (eliminates per-buffer audio-thread allocation from `makeLowShelf`/`makePeakFilter`/`makeHighShelf`)
- ReverbProcessor: extracted `applyReverbParams()` helper with dirty-flag so `reverb.setParameters()` only called when size/damping actually change
- TuningEngine `setBuiltInPreset()`: converted 10-case switch to `PRESET_TABLE` lookup array (data pointer, size, name, period), retains Bohlen-Pierce tritave period and Equal12TET mode handling
- TuningEngine: extracted `ensureIntervalsInitialized()` helper to eliminate triplicated 12-TET init pattern across `setMode()`, `setSingleInterval()`, and constructor
- PluginEditor: extracted `parseAndApplyIntervals()` method to deduplicate JSON-to-vector parsing between `setTuningIntervals` and `applyGeneratedScale` native functions

## [2.2.4] - 2026-03-05

### Fixed
- ScaleGenerator `generateRank2()` clamped `generatorCents` against the raw `periodCents` before `periodCents` itself was validated — swapped clamp order so period is validated first
- JsonHelper string values (`arrayToJSON(vector<string>)` and `JsonObjectBuilder::add(key, String)`) were embedded without escaping — added `escape()` helper that replaces `\` → `\\` and `"` → `\"`

## [2.2.3] - 2026-03-05

### Removed
- Dead `calculateCustomFrequency()` wrapper method from TuningEngine — only the unlocked variant is used (by `rebuildFrequencyTable()`)
- Unused `modules/pitch-circle.js` file, its BinaryData entry, and PluginEditor resource route — tuning-panel.js draws its own pitch circle inline
- Dead `scaleName` parameter from `TuningExporter::generatePitchCircleSVG()` (was `ignoreUnused`)
- Unused `complexity` parameter from `ChordGenerator::generateChord()` — accepted but never read
- Unreachable `case BuiltInPreset::Custom` in `setBuiltInPreset()` switch — already handled by early return
- Unreachable `Mode::MTSESP` branch from `getActiveTuningName()` — no code ever sets this mode

## [2.2.2] - 2026-03-04

### Refactored
- Extract repeated JSON string-building patterns into `Source/Util/JsonHelper.h` utility
- `JsonHelper::arrayToJSON()` overloads for `vector<double>`, `vector<bool>`, `vector<string>`
- `JsonHelper::JsonObjectBuilder` with chained `.add("key", value)` for object construction
- `JsonHelper::JsonArrayBuilder` for composing arrays of objects
- Replaced all manual JSON concatenation in PluginEditor.cpp (`doubleVectorToJSON`, `getEmbeddedTuningList`, `getEmbeddedTuningCategories`, `getEnabledIntervals`, `timerCallback` active notes)

## [2.2.1] - 2026-03-04

### Fixed
- Added clarifying comment to empty `releaseResources()` body explaining it's intentionally empty (synthesiser and effects clean up in their own destructors)

## [2.2.0] - 2026-03-04

### Added
- **Velocity to Filter parameter**: New `velocityToFilter` APVTS parameter (0.0-1.0, default 0.0) modulates filter cutoff based on most-recent note-on velocity — low velocity = darker, high velocity = brighter
- Formula: `effectiveCutoff = filterCutoff * (1.0 - velocityToFilter * (1.0 - velocity))`
- WebView relay (`velocityToFilterRelay`) and parameter attachment for UI integration
- MIDI note-on velocity tracking in processBlock (scans MidiBuffer before synth render)

### Technical
- New cached `std::atomic<float>*` pointer (`cachedVelocityToFilter`) for real-time-safe parameter reads
- `lastNoteVelocity` member (audio thread only) stores most-recent velocity, initialized to 1.0 (full brightness when no notes played)
- Velocity modulation applied before LFO filter modulation in signal chain
- No breaking changes: default 0.0 means no modulation, preserving existing behavior

## [2.1.0] - 2026-03-04

### Added
- **Decay Time parameter**: New `decayTime` APVTS parameter (0.01-5.0s, default 0.1s, exponential skew 0.3) controls envelope decay phase — previously hardcoded to 0.1s
- **Sustain Level parameter**: New `sustainLevel` APVTS parameter (0.0-1.0, default 1.0) controls envelope sustain level — previously hardcoded to 1.0
- Full ADSR envelope now user-controllable: Attack, Decay, Sustain, Release all exposed as automatable parameters
- WebView relays and parameter attachments for both new parameters

### Technical
- `WavetableVoice::setEnvelopeParameters()` signature changed from `(attack, release)` to `(attack, decay, sustain, release)` — all 4 ADSR values now passed from processBlock
- No breaking changes: existing presets silently use defaults (decay=0.1s, sustain=1.0) matching previous hardcoded behavior
- 2 new cached `std::atomic<float>*` pointers in processor for real-time-safe parameter reads

## [2.0.4] - 2026-03-04

### Changed
- `TuningEngine::getIntervals()` no longer acquires `intervalMutex`. Writers (`setCustomIntervals`, `setSingleInterval`, `setMode`) now publish an immutable `shared_ptr<const vector<double>>` snapshot after every `scaleIntervals` mutation; `getIntervals()` reads it via `std::atomic_load` — zero contention with `rebuildFrequencyTable()` which holds the mutex for 128 frequency calculations in Scala mode

## [2.0.3] - 2026-03-04

### Changed
- Replaced deprecated `std::atomic_load`/`std::atomic_store` on `std::shared_ptr<const IntervalSnapshot>` with a double-buffer (`IntervalSnapshot[2]` + `std::atomic<int>` index). The C++20-deprecated free functions used a global spinlock internally and were never lock-free. The new pattern: UI thread writes to the inactive slot then flips the index with release semantics; audio thread reads the active slot with acquire semantics. No heap allocation or reference counting on the audio thread path
- Removed `#include <memory>` dependency for `shared_ptr` from the interval snapshot mechanism

## [2.0.2] - 2026-03-04

### Changed
- Position setters (`setWavetablePosition`, `setWavetablePosition2`, `setWavetablePositionWithLFO`, `setWavetablePosition2WithLFO`) now iterate only `activeSubVoices` instead of all 12 `MAX_SUB_VOICES`. With typical 5-voice chords, this skips 7 inactive slots × 3 oscillator types × 2 layers = 42 unnecessary `setWavetablePosition` calls per voice per block (plus 7 `fastSin` + `jlimit` computations in the LFO variants). Bank setters unchanged — they must set all 12 to be ready for the next note-on

## [2.0.1] - 2026-03-04

### Changed
- Cached all 41 APVTS parameter pointers as `std::atomic<float>*` members, initialized once in constructor
- `processBlock` and `prepareToPlay` now use direct `->load()` instead of `getRawParameterValue("stringKey")` per call
- Eliminates ~41 string-keyed hash map lookups per audio block with zero behavior change

## [2.0.0] - 2026-02-25

### Added
- **Interactive tooltip help system**: "?" toggle button in the header bar activates contextual tooltips on hover for every interactive UI element across all four tabs (Voice, Tuning, Synth, Effects). Tooltips describe each knob's function, range, and musical purpose. Subtle dashed outline highlights the hovered element when help mode is active
- **Tooltip coverage**: 34 knob tooltips, 3 dropdown tooltips, 4 tab tooltips, 4 effect section tooltips, 4 bypass button tooltips, tuning panel elements (visualization modes, library, file operations, generator, reference pitch, octave stretch, scale name, interval list)

### Technical
- Tooltip system uses event delegation with a single floating popup div positioned near the hovered element
- `data-tooltip` attributes added to DOM via `makeKnob()` factory (TOOLTIPS map), `makeWavetableDropdown()` factory (DROPDOWN_TOOLTIPS map), and static HTML attributes
- Tuning panel tooltips added directly in `tuning-panel.js` render() template
- No new dependencies or APVTS parameters — purely UI-side feature

## [1.15.17] - 2026-02-25

### Changed
- Renamed UI title label from "O-IntonationPad" to "Ouaricon Intonation Pad"

## [1.15.16] - 2026-02-25

### Changed
- **Batch cleanup (backlog #23-30):**
  - #23: Extracted shared `.scrollable-tab` CSS class from duplicate `#tuning-tab`/`#effects-tab` scrollbar rules
  - #24: Already resolved — OSC A/B selects already use shared `WAVETABLE_BANKS` array via `makeWavetableDropdown()`
  - #25: Replaced `static_cast<size_t>(i)` intermediate variable with `size_t` loop variable in 6 setter methods (WavetableVoice.cpp)
  - #26: Removed redundant `juce_audio_formats` and `juce_events` from CMakeLists.txt (no audio file I/O; juce_events is transitively linked)
  - #27: Removed 17 version annotation comments from index.html — git log is the record
  - #28: Merged triple iteration in `updateActiveNotes` into single-pass loop building `activeMidi`, `uniqueNotes`, and `groups` together
  - #29: Removed verbose entry/intermediate DBG calls in TuningEngine.cpp (`setSingleInterval` ENTER, init message); consolidated remaining to short format
  - #30: Added historical-document note to `.planning/STATUS.md` and `.planning/parameter-spec.md`

## [1.15.15] - 2026-02-25

### Fixed
- **Fixed broken masterVolume formatter double-converting dB values**: Formatter applied `20 * Math.log10(v)` to a value already in dB (parameter range -60 to 6), producing nonsensical display values. Now displays the raw dB value with one decimal place (backlog item #22)

## [1.15.14] - 2026-02-25

### Changed
- **Refactored knob drag handling to single global listener pair**: Each of 34 `setupKnob` calls registered its own `mousemove`/`mouseup` on `document` (68 handlers total, all executing on every mouse move to check `if (!isDragging)`). Replaced with one `knobDrag` state object and a single pair of document-level listeners that reference the active knob. Removed per-knob `isDragging`, `lastY`, `virtualNorm` locals. No behavior change (backlog item #19)

## [1.15.13] - 2026-02-25

### Changed
- **Removed dead `intervalScaleSize` variable from UI**: Variable was set on scale-size change detection but never read — `renderIntervalToggles` ran unconditionally regardless. Removed declaration, assignment, and dead if-block. No behavior change (backlog item #18)

## [1.15.12] - 2026-02-25

### Changed
- **Replaced local `generateEDO` lambda with `ScaleGenerator::generateEDO()`**: Local lambda in `EmbeddedTunings.cpp` reimplemented EDO generation without validation. Now delegates to the shared `ScaleGenerator` implementation (with period stripped to match `EmbeddedTuning` struct convention). No behavior change (backlog item #17)

## [1.15.11] - 2026-02-25

### Changed
- **Removed dead `tuning_tuningMode` parameter**: No UI relay existed for this parameter — `temperamentPreset` already sets tuning mode implicitly via `setBuiltInPreset()`. Removed the parameter definition, listener registration, and `parameterChanged` handler case. No behavior change (backlog item #16)

## [1.15.10] - 2026-02-25

### Changed
- **Removed dead `getNextSample()` method from `WavetableOscillator`**: 35-line per-sample method was never called — `processBlockStereo()` (block-based, added in v1.15.0) and `advancePhase()` are used exclusively. No behavior change (backlog item #15)

## [1.15.9] - 2026-02-25

### Fixed
- **Fixed wrong relay type for `delayMode` parameter**: Changed from `WebSliderRelay`/`WebSliderParameterAttachment` to `WebComboBoxRelay`/`WebComboBoxParameterAttachment` to match the `AudioParameterChoice` declaration. UI now renders a proper dropdown selector instead of a continuous knob with a formatter hack (backlog item #14)

## [1.15.8] - 2026-02-25

### Changed
- **Removed dead LFO phase increment computation from `prepareToPlay`**: `lfoPhaseIncrementA`/`B` were computed from parameter reads (lines 368-371) but unconditionally overwritten in `processBlock` before use. Removed 4 dead lines; phase resets retained (backlog item #13)

## [1.15.7] - 2026-02-25

### Changed
- **Replaced `dynamic_cast` with `static_cast` for synth voice access**: All voices are `WavetableVoice*` — the RTTI lookup was unnecessary overhead on the audio thread (`processBlock` line 468, `prepareToPlay` line 381) and message thread (`getActiveNotes` line 694). Null guard on `getVoice(i)` retained via `static_cast` null-propagation

## [1.15.6] - 2026-02-24

### Changed
- **Eliminated 128 redundant mutex acquisitions in `rebuildFrequencyTable()`**: Extracted `calculateCustomFrequencyUnlocked()` (no-lock variant) from `calculateCustomFrequency()`. `rebuildFrequencyTable()` now acquires `intervalMutex` once for the entire 128-note loop instead of per-note. `calculateCustomFrequency()` retains its lock as a safe public-facing wrapper

## [1.15.5] - 2026-02-24

### Changed
- **Deduplicated knob UI markup**: Replaced 34 hand-written SVG knob blocks (~370 lines) with a `makeKnob()` JS factory function and data-driven config arrays. All knob DOM structure is now generated programmatically on `DOMContentLoaded`
- **Deduplicated wavetable bank options**: Both OSC A/B `<select>` elements are now built from a shared `WAVETABLE_BANKS` array via `makeWavetableDropdown()`, eliminating the duplicated 16-option HTML lists

### Technical
- Added `makeKnob(id, label, size, labelStyle)` factory: creates knob-container with SVG vine-arc, label, and value div. Calculates viewBox/radius/dasharray from size parameter ('small' = 44px or default = 52px)
- Added `makeWavetableDropdown(selectId, oscLabel)` helper: builds dropdown-container with label and `<select>` from shared bank array
- Added `populateKnobs(containerId, knobConfigs)` batch helper
- All `setupKnob()` wiring unchanged — factory handles DOM creation only
- Net reduction: ~290 lines (1870 → 1579)

## [1.15.4] - 2026-02-24

### Fixed
- **Stack buffer overrun in WavetableVoice::renderNextBlock**: Scratch buffers (`scratchL`/`scratchR`) were stack-allocated as `float[2048]` with only a `jassert` guard — a host requesting >2048 samples would silently write past the end in Release builds. Root cause: `jassert` is a no-op in Release, so the size limit was unenforceable. Fix: scratch buffers are now heap-allocated `std::vector<float>` members sized in `prepare()` to the host's actual `maximumBlockSize`, with a hard `jmin` clamp in `renderNextBlock` replacing the `jassert`-only guard

### Technical
- Added `WavetableVoice::prepare(int maxBlockSize)` — called from `PluginProcessor::prepareToPlay()`, resizes scratch vectors to host-reported block size
- Removed `static constexpr MAX_BLOCK_SIZE = 2048` and `jassert(numSamples <= MAX_BLOCK_SIZE)` — replaced by `juce::jmin(numSamples, preparedBlockSize)` hard clamp with early return if `preparedBlockSize` not yet set
- Scratch buffers changed from `alignas(16) float[2048]` stack arrays to `std::vector<float>` members — no alignment loss since `std::vector` uses heap allocation (typically 16-byte aligned on modern allocators)

## [1.15.3] - 2026-02-24

### Fixed
- **Thread-safe EQ/Reverb parameter updates**: EQProcessor and ReverbProcessor setters now write to `std::atomic<float>` targets instead of directly mutating filter coefficients or reverb parameters. All coefficient/parameter updates happen exclusively in `process()` on the audio thread, eliminating potential data races if setters are ever called from the message thread

### Technical
- EQProcessor: Replaced `float lowGainDB/midGainDB/midFreqHz/highGainDB` with `std::atomic<float>` targets; removed `updateLowShelf()`, `updateMidPeak()`, `updateHighShelf()` private methods; coefficient recalculation moved into `process()`
- ReverbProcessor: Replaced `float preDelaySamples` and `juce::Reverb::Parameters reverbParams` with `std::atomic<float>` targets for size, damping, predelay, mix; `reverb.setParameters()` and `dryWetMixer.setWetMixProportion()` now called only from `process()`

## [1.15.2] - 2026-02-24

### Fixed
- **Real-time safety**: Replaced mutex-based interval caching with lock-free atomic shared pointer snapshots. `processBlock` no longer acquires `enabledIntervalsMutex` — eliminates priority inversion when the UI thread holds the lock in `setIntervalEnabled()` or `resetEnabledIntervals()`

### Technical
- Introduced `IntervalSnapshot` struct (immutable: `enabledFlags`, `enabledDegrees`, `scaleDegreeCount`) published by UI thread via `std::atomic_store`, read by audio thread via `std::atomic_load`
- Removed `enabledIntervalsMutex`, `enabledIntervalsDirty`, `cachedEnabledDegrees`, `cachedScaleDegreeCount` — all replaced by single `std::shared_ptr<const IntervalSnapshot>`
- Moved scale-size-change detection from `processBlock` to message-thread paths: `parameterChanged` (temperament callback) and 5 editor WebView callbacks (`setTuningIntervals`, `setTemperamentPreset`, `loadScalaFile`, `applyGeneratedScale`, `loadEmbeddedTuning`)
- Added `checkAndResetForScaleChange()` public method for editor callbacks to trigger interval reset when scale degree count changes

## [1.15.1] - 2026-02-23

### Improved
- **Choir wavetable realism**: Redesigned Bank 2 (Choir) from 12 to 16 partials with ensemble detuning, proper formant structure, and phase diversity. Micro-detuned unison pairs (1.003, 0.997) and detuned octave (2.005) simulate multiple singers. Formant peaks at F1 (~700 Hz), F2 (~1200 Hz), and F3 (~2500 Hz) with 3:1+ peak-to-valley amplitude ratios create convincing vocal resonance. Varied phase offsets (0.3–3.1 rad) produce natural interference patterns instead of synthetic-sounding additive tones

## [1.15.0] - 2026-02-23

### Improved
- **Block-based (voice-major) processing**: Restructured `renderNextBlock()` from sample-major to voice-major loop order for 30-50% CPU reduction through improved cache locality. Each oscillator now processes the entire audio block sequentially before moving to the next, keeping phase/wavetable state hot in L1 cache instead of thrashing across up to 72 oscillator objects per sample

### Technical
- Added `processBlockStereo()` method to `WavetableOscillator` — hoists frame position and mipmap data pointers out of the inner loop (constant per block), processes full block with additive stereo output
- Gain smoothing moved from per-sample to block-rate using `blockCoeff = 1 - pow(1 - gainSmoothCoeff, numSamples)` — mathematically equivalent single-step exponential approach at ~250ms time constant
- Sub-voice delay handling split into pre-delay `advancePhase()` and post-delay `processBlockStereo()` for mid-block delay expiry
- Scratch buffers (`alignas(16) float[2048]`) used for accumulation; envelope applied in a final per-sample output pass
- Pan, complexity, voice count, spacing, and inversion gains all smoothed at block rate
- No changes to WavetableData.h, PluginProcessor.cpp, or UI

## [1.14.0] - 2026-02-23

### Improved
- **Per-sub-voice LFO phase offsets**: Each of the 12 chord sub-voices now receives an independent random LFO phase offset (0 to 2PI) at note-on, breaking the lock-step wavetable modulation that caused mechanical pumping. The root voice (i=0) always tracks the global LFO exactly while all others drift independently, creating organic ensemble movement. Applies to both Osc A and Osc B LFOs, and covers base, spacing, and inversion oscillators per sub-voice so each chord tone moves as a cohesive unit

### Technical
- Added `setWavetablePositionWithLFO()` and `setWavetablePosition2WithLFO()` methods to WavetableVoice — each computes per-sub-voice modulated wavetable positions using individual phase offsets
- Bhaskara I fast sine approximation (max error ~0.2%) replaces `std::sin()` for LFO computation since it now runs per-sub-voice per-block (up to 12x more calls)
- LFO sine computation moved from PluginProcessor to WavetableVoice; processor now passes raw phase and depth
- Phase offsets initialized in `startNote()` using existing `randomPtr`; no new parameters added
- No changes to WavetableOscillator.h or WavetableData.h

## [1.13.0] - 2026-02-23

### Added
- **Stereo Spread parameter**: New `stereoSpread` APVTS parameter (0-100%, default 50%) distributes chord voices across the stereo field for spatial separation. At 0% all voices are centered (mono), at 100% voices reach their maximum pan positions
- **Per-sub-voice constant-power panning**: Each of the 12 sub-voices gets an independent pan position using constant-power pan law (cos/sin). Root voice (i=0) is always centered. The 5th (i=1) has a reduced pan range (max ±0.15) for mono compatibility. Higher chord extensions alternate left/right with increasing width
- **Smooth pan transitions**: Pan positions update per-sample using the same ~250ms exponential smoothing as spacing/inversion crossfades, allowing stereo spread changes on held notes without clicks
- **Random pan variation**: Each sub-voice receives ±0.05 random pan offset at note-on for ensemble feel, using the existing randomPtr
- **Spread knob on Voice tab**: SVG vine-arc knob added to the top row alongside Voices, Complexity, Spacing, and Inversion

### Technical
- `renderNextBlock()` now accumulates separate `mixedSampleL` and `mixedSampleR` totals instead of a single `mixedSample`, writing independently to channels 0 and 1
- Pan factors computed once in `startNote()` (direction * normalizedWidth + random offset), then scaled by `cachedStereoSpread` each sample in `renderNextBlock()`
- Mono output fallback: averages L+R when output has only 1 channel
- No changes to WavetableOscillator.h or WavetableData.h

## [1.12.0] - 2026-02-23

### Improved
- **Within-frame linear interpolation**: `WavetableOscillator::getNextSample()` now computes a fractional sample position and linearly interpolates between adjacent samples within each wavetable frame (for both the lower and upper frame reads) before the existing frame-to-frame interpolation. Eliminates audible stairstepping/quantization noise on sustained pad notes, especially at low frequencies. Memory reads increase from 2 to 4 per oscillator tick but adjacent samples share cache lines so real cost is negligible
- **Early-out for silent oscillators**: `WavetableVoice::renderNextBlock()` now skips oscillator processing when effective gain is below threshold (0.0001). Added lightweight `advancePhase(int)` method to `WavetableOscillator` that steps phase forward without reading the wavetable, keeping skipped oscillators in sync. Early-out applied independently to base, spacing, and inversion oscillator pairs — with typical settings (voiceCount=5, complexity=50%, spacing=0%) this skips ~85% of oscillator processing. The delay-period path also uses `advancePhase` instead of `getNextSample` to avoid unnecessary wavetable reads

## [1.11.0] - 2026-02-22

### Added
- **Effects chain**: 4 post-synthesis effects in the previously empty Effects tab: Chorus, Delay, EQ, Reverb
- **Chorus**: JUCE built-in chorus with Rate (0.1-10 Hz), Depth, and Mix controls. Fixed 7ms centre delay
- **Delay**: Normal and PingPong stereo modes with Time (1-2000 ms), Feedback (0-95%), and Mix. Lagrange3rd interpolation with 8 kHz lowpass feedback filter for natural decay
- **EQ**: 3-band parametric/shelf with Low shelf (200 Hz), Mid peak (200-8000 Hz variable), High shelf (8 kHz). Each band +/-12 dB
- **Reverb**: Schroeder reverb with Size, Damping, Pre-delay (0-200 ms), and Mix. Pre-delay implemented via separate delay line before reverb algorithm
- **Per-effect bypass toggles**: Each effect section has an On/Off button that visually dims the section and skips processing
- **20 new APVTS parameters**: 16 continuous (4 per effect) + 4 boolean bypass toggles, all with full DAW automation support
- **Effects UI**: Scrollable Effects tab with collapsible sections, SVG vine-arc knobs matching existing style, and bypass state visual feedback

### Technical
- DSP processors copied from O-Prism (DelayProcessor, EQProcessor, ReverbProcessor) with self-contained implementations
- Effects chain processes after synth filter, before master volume: Chorus -> Delay -> EQ -> Reverb
- Early-exit optimization: effects only process when mix > 0.001 (or EQ gain > 0.1 dB)
- Tail length updated to 2.5s to account for reverb/delay tails
- WebView relays use WebSliderRelay for continuous params and WebToggleButtonRelay for bypasses

## [1.10.0] - 2026-02-21

### Added
- **Independent LFO rate per oscillator**: Each wavetable now has its own LFO rate knob (Rate A and Rate B), allowing different modulation speeds on each oscillator. The two LFOs run as independent free-running sine waves
- **New APVTS parameter**: `lfoRate2` (0.01–20 Hz, default 0.5 Hz) for OSC B's LFO rate

### Changed
- **Synth tab layout tightened**: Reduced gaps, margins, and knob sizes to ensure all four rows (OSC A, OSC B, envelope/filter, timing/detune) are fully visible without clipping
- **LFO Rate moved into oscillator rows**: Rate knob now lives alongside Pos, Depth, and Gain in each oscillator's row instead of the shared envelope row

## [1.9.0] - 2026-02-21

### Changed
- **Independent gain knobs replace mix crossfade**: Removed the single Mix knob (A/B crossfade) and replaced it with two independent Gain knobs — one for each oscillator. Both can now play at full volume simultaneously for layered sounds, or be individually controlled
- **Two-row oscillator layout**: Synth tab now shows OSC A and OSC B on separate rows, each with its own wavetable selector, position knob, LFO depth knob, and gain knob
- **New APVTS parameters**: `gainA` (default 100%) and `gainB` (default 0%) replace the old `oscMix` parameter. Saved presets using `oscMix` will need to be re-saved

## [1.8.1] - 2026-02-20

### Fixed
- **Mix, LFO B, and Position B knobs unresponsive**: The v1.8.0 dual oscillator UI controls (oscMix, wavetablePos2, lfoDepth2, wavetableBank2) had APVTS parameters and HTML elements but were missing WebSliderRelay/WebComboBoxRelay bindings in the C++ editor. `Juce.getSliderState()` returned null for these parameters, causing `setupKnob` to bail out without attaching drag handlers. Added relays, `withOptionsFrom` registrations, and parameter attachments for all four missing parameters.

## [1.8.0] - 2026-02-20

### Added
- **Dual wavetable oscillator**: Added a second independent wavetable oscillator (OSC B) with its own bank selection, morphing position, and LFO depth
- **Oscillator mix control**: New Mix knob crossfades between OSC A and OSC B (0% = pure A, 100% = pure B) with smooth per-sample interpolation
- **Independent LFO depths**: Each oscillator has its own LFO depth control while sharing the global LFO rate — allows static texture on one oscillator with modulated morphing on the other
- **5 new APVTS parameters**: `wavetableBank2`, `wavetablePos2`, `oscMix`, `lfoDepth2` — all automatable and saved with DAW sessions
- **Reorganized Synth tab**: OSC A controls on the left, Mix knob in the center, OSC B controls on the right

### Technical
- WavetableVoice now holds 72 oscillators per voice (36 for OSC A + 36 for OSC B), all sharing the same chord voicing frequencies
- Linear crossfade: `output = oscA * (1 - mix) + oscB * mix`, smoothed with the same ~250ms exponential coefficient used for gain fading

## [1.7.0] - 2026-02-20

### Added
- **Standard waveforms**: Added Sine, Square, and Triangle to the wavetable bank selector (Synth tab), bringing the total from 9 to 12 banks
- **Sine bank**: Pure fundamental at all wavetable positions — clean, uncolored tone
- **Square bank**: Band-limited square wave (odd harmonics, 1/n amplitude) with morphing from sine (position 0%) to full square (position 100%)
- **Triangle bank**: Band-limited triangle wave (odd harmonics, 1/n² amplitude, alternating phase) with morphing from sine to full triangle
- **Phase offset support**: Wavetable partial system now supports per-partial phase offsets, enabling proper alternating-sign waveforms like triangle

## [1.5.1] - 2026-02-19

### Fixed
- **Tuning tab not scrollable**: When the "Generate Scale" dropdown was expanded, controls below it were unreachable. Added vertical scrolling to the tuning tab with a themed scrollbar
- **Intervals table fixed height**: The interval list had a hardcoded `max-height: 300px` with internal scroll, regardless of scale size. Removed the constraint so the table auto-extends to fit all scale degrees (7-note, 12-note, 31-note, etc.), with tab-level scrolling handling overflow
- **Center visualization lacked visual separation from right panel**: The center visualization area (Circle, Polar, Matrix, TrueKeys, Rotation) now has its own distinct panel styling (background, border, border-radius) to visually separate it from the tuning library controls on the right

## [1.5.0] - 2026-02-19

### Added
- **Interactive interval selector on Voice tab**: Replaced the static Scale dropdown (10 preset scales) with a dynamic toggle list sourced from the tuning engine. Each interval from the currently loaded tuning appears as a clickable toggle — enable or disable individual intervals to control which scale degrees participate in chord generation
- **Works with any scale size**: The interval selector dynamically expands and contracts for 12-TET, 19-EDO, 31-EDO, Just Intonation, or any custom Scala tuning — not limited to 12-note scales
- **All/None quick-select buttons**: Instantly enable all intervals or disable all except root
- **Auto-reset on scale change**: When the tuning is changed on the Tuning tab (different interval count), the enabled intervals automatically reset to all-enabled
- **Interval labels**: Shows semitone names (m2, M2, m3, M3, P4, TT, P5, m6, M6, m7, M7) for 12-note scales, degree numbers for other scale sizes, with cents values displayed on each toggle
- **State persistence**: Enabled/disabled interval state saved and restored with DAW sessions

### Changed
- **ChordGenerator refactored**: Now accepts a dynamic set of enabled scale degree offsets instead of a hardcoded scale type index. Chord building uses enabled intervals directly with progressive complexity thresholds
- **Audio-thread cache**: Enabled degree offsets cached with atomic dirty flag for lock-free audio thread reads

### Removed
- `keyScale` APVTS parameter (10 preset scales: Major, Minor, Dorian, etc.) — replaced by the interval selector
- All 10 hardcoded scale arrays from ChordGenerator (majorScale, minorScale, dorianScale, etc.)
- Scale-degree chord quality lookup system (Major/Minor/Diminished)

### Breaking
- Saved DAW sessions with old `keyScale` parameter will have that value silently dropped. Default behavior (all intervals enabled) provides full chromatic chord voicing similar to the old Major scale with high complexity

## [1.4.1] - 2026-02-18

### Fixed
- **Chord voices always played in 12-TET regardless of temperament selection**: Regression introduced in v1.3.0 when TuningEngine replaced TuningSystem. Root cause: `setBuiltInPreset()` called `setCustomIntervals()` (which rebuilds the frequency table) while `currentMode` was still `TwelveTET` — the mode was set to `Scala` only AFTER the rebuild, so the table always got 12-TET values. Fix: set mode BEFORE `setCustomIntervals()` so the rebuild uses the correct mode.
- **Temperament mode override during state restoration**: `tuning_tuningMode` parameter (default: 12-TET) could override the mode set by a non-12-TET temperament preset during APVTS state restore. Fix: guard `tuning_tuningMode` handler so it only applies when preset is Equal12TET or Custom.
- **Restored original pitch-class tuning math for 12-note scales**: TuningEngine's linear mapping produced standard JI intervals, but the original TuningSystem used a pitch-class-based formula (12-TET base frequency * centsToRatio) that produced the plugin's characteristic wider-than-standard intervals. Fix: `calculateCustomFrequency()` now uses the original pitch-class approach for 12-note scales, preserving the intended pad character.
- **Restored Just Intonation as default temperament**: `tuning_temperamentPreset` default changed from Equal 12-TET (index 0) to Just Intonation (index 8), matching the pre-v1.3.0 `tuningSystem` parameter default. TuningEngine now explicitly initialized to JI in constructor since JUCE doesn't fire `parameterChanged` for initial values.

## [1.4.0] - 2026-02-18

### Fixed
- **Tuning panel layout**: Fixed broken 4-item CSS grid (intervals, viz-toggle, viz-container, controls as separate grid items) to proper 3-column structure matching O-Bells v2.0.0 (`tuning-intervals-column` | `tuning-center-column` wrapping viz-toggle + viz-container | `tuning-controls-panel`)
- **CSS grid columns**: Updated from `140px 1fr 200px` to `160px 1fr 220px`
- **Visualization container**: Changed from visible bordered box to transparent seamless container

### Added
- **Larger pitch circle**: SVG upgraded from 188x188 to 320x320 viewBox with proportionally larger spokes and dots
- **Note highlighting on pitch circle**: Active MIDI notes now highlight their corresponding scale degree spokes in red with thicker strokes (via `noteOn`/`noteOff` + `updateSpokeHighlights()`)
- **Note name labels**: `getNoteLabel()` shows chromatic note names (C, C#, D...) for 12-note scales instead of raw degree numbers; degree numbers used for non-12 scales
- **TrueKeys with actual frequencies**: Upgraded from simple MIDI-note-difference calculation to real frequency-based interval reporting using `updateHeldNotes(midi[], freq[])` bridge — shows note names (e.g. "C4 -> E4 (M3)"), actual cent values, and interval identification (m2, M2, m3, M3, P4, TT, P5, m6, M6, m7, M7, P8)
- **Total span display**: TrueKeys shows total cent span when 3+ notes are held
- **MIDI-to-note-name helper**: `midiToNoteName()` converts MIDI numbers to readable names (e.g. 60 -> "C4")
- **Interval identification**: `identifyInterval()` maps cent values to common interval names with 15c tolerance

### Changed
- `activeScaleDegrees` Set tracks which scale degrees are currently sounding for spoke highlighting
- `spokeElements` array stored for fast in-place color updates without full SVG redraw
- Polar canvas enlarged from 180x180 to 300x300
- Interval degree column widened from 20px to 24px with `flex-shrink: 0`
- TrueKeys view uses `.tk-grid` layout with accent border-left styling

## [1.3.0] - 2026-02-17

### Added
- **Full tuning module integration**: Replaced 5-button tuning selector with the `scala-tuning-engine` module v2.1.0 — matching O-Bells and O-Lyrica tuning functionality
- **5 visualization modes**: Pitch circle, linear keyboard, interval ruler, harmonic series, and lattice views
- **Embedded tuning library**: 24+ built-in tuning presets across Historical, World, Experimental, and Mathematical categories
- **Scale generator**: Create EDO, harmonic series, and rank-2 temperaments directly in the UI
- **Scala file I/O**: Import/export `.scl` and `.kbm` files for interoperability with other microtonal software
- **Editable intervals**: Click any interval in the table to fine-tune individual scale degrees
- **Master tune control**: A4 reference tuning (400-480 Hz, default 440 Hz)
- **Octave stretch**: Adjustable octave ratio (1190-1210 cents, default 1200)
- **Pitch bend range**: Configurable pitch bend (1-48 semitones)
- **HTML export**: Export tuning documentation as a standalone HTML page
- **Tuning panel note highlighting**: Active MIDI notes forwarded to tuning panel via `noteOn`/`noteOff` bridge

### Changed
- Replaced old `TuningSystem` class (5 presets) with `TuningEngine` + `ScaleGenerator` + `TuningExporter` + `EmbeddedTunings`
- APVTS parameters: removed `tuningSystem` choice, added `tuning_masterTune`, `tuning_octaveStretch`, `tuning_pitchBendRange`, `tuning_temperamentPreset`
- 24 native functions registered for C++ ↔ WebView communication (matching O-Bells pattern)
- State persistence now saves custom intervals, scale name, tonic, and active preset in ValueTree

### Breaking
- Saved DAW sessions with old `tuningSystem` parameter will reset to default tuning (12-TET)

## [1.2.0] - 2026-02-17

### Added
- **Real-time complexity fading on held notes**: Changing the complexity knob smoothly fades chord extensions (7th, 9th, 11th, 13th) in/out on already-sounding notes with ~250ms crossfades
- **Real-time voice count fading on held notes**: Changing the voice count knob smoothly fades additional voices in/out on held notes (same 250ms crossfade)
- **Real-time inversion crossfade on held notes**: Changing the inversion knob crossfades each voice between its base pitch and a randomly-chosen octave-shifted pitch (±1 octave, 250ms crossfade). Each voice has a random threshold so inversions engage progressively as the knob increases
- **Per-voice complexity threshold system**: Triad voices (root, 3rd, 5th) always at full volume; extensions fade based on their complexity tier
- **Gain-aware UI**: Keyboard, frequency list, and pitch circle all reflect per-voice gain with opacity fading — during inversion crossfades, both the base and inverted notes appear simultaneously with their respective gains

### Changed
- Each sub-voice now has dual oscillators (base + inverted pitch) initialized at note-on; all 12 sub-voices always active
- Voice count, complexity, and inversion are all applied as three independent real-time smoothed gain multipliers
- Voice distribution assigns intervals sequentially (root, 3rd, 5th, 7th, 9th...) instead of skipping intervals

## [1.1.0] - 2026-02-17

### Added
- **Live note visualization on Voice tab**: Mini piano keyboard (C2-B5, 4 octaves) highlights all active chord tones in real-time as you play
- **Frequency/cent detail list**: Shows each sounding voice's note name, exact frequency (Hz), and cent deviation from 12-TET — making tuning differences visible
- **Pitch circle active note highlighting**: Tuning tab's pitch circle now lights up active pitch classes when notes are playing (uses existing but previously unwired API)
- **C++ to WebView event bridge**: New `emitEventIfBrowserIsVisible("activeNotes")` timer at 30Hz pushes chord data from audio engine to UI

### Technical
- Added `SubVoiceInfo` struct to `WavetableVoice` for storing MIDI note + frequency per sub-oscillator
- Added `getActiveNotes()` API to `PluginProcessor` for collecting active voice data across all synthesiser voices
- `PluginEditor` now inherits from `juce::Timer` for periodic UI updates

## [1.0.0] - 2026-02-17

### Initial Release
- Wavetable pad synthesizer with JI-harmonic wavetable (256 frames)
- 1-note chord mode: single MIDI note generates 2-12 voice chords
- 5 tuning systems: 12-TET, Just Intonation, Pythagorean, Historical, Scala
- 10 scale modes with scale-degree chord quality analysis
- 3 randomization axes: inversion, timing, detune
- Global LFO modulating wavetable position
- ADSR envelope, state-variable lowpass filter
- 4-tab WebView UI with Ouaricon Naturalist aesthetic
- Interactive pitch circle visualization on Tuning tab
