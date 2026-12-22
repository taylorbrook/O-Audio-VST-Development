# O-Reed Changelog

## [1.8.1] - 2026-12-22

The sound engine is unchanged from 1.8.0.

### Fixed

- **Existing installations now get the current factory presets.** The plugin wrote its factory presets only into an empty folder, so every update kept the ones from the first launch. They are now rewritten once per version. In presets first installed with 1.0.2, Mouthpiece Volume goes from 0.15-0.40 to 0 in all 24, and Duduk's Breath from 0.45 to 0.50; with the old files, Bass Clarinet, Duduk and Giant Clarinet did not speak at the top of the range. Only the 24 factory files are written: edits made directly to those files are replaced, while the User folder and any other file are left alone.
- **Playing several notes no longer allocates memory on the audio thread.** JUCE's list of held notes grew and shrank as keys were pressed and released. It now has a fixed size. Stealing a voice allocates nothing.

### Tests

- `O-Reed-behaviour-gate` gains `bank` (updating an older installation) and `alloc` (forced steals, mono legato, pedals, all-notes-off at 2x and 4x). 1.8.0 fails both.
- `O-Reed-render-test` runs in a private home, so it can no longer write to the real preset folder, and now checks note-on blocks for allocations.

## [1.8.0] - 2026-12-22

The upper register speaks. All 24 factory presets sound from C2 to C6 (MIDI 36-84); in 1.7.5 most fell silent above about D4. **Every preset changes.** Not yet listened to.

### Fixed

- **Notes above about D4 did not speak (O-Reed-1).** Three losses grew with pitch until the reed could not make them up:
  - Reed damping had a units error (a rate in s^-1 applied as a force, about 55 times too much), which turned the reed into a 400 Hz lowpass. It now follows from the reed's mass and stiffness; Reed Damping and the lip set its Q between 0.5 and 0.3.
  - Bore loss used a fixed cutoff. It now follows the note, so the fundamental loses the same share at every pitch.
  - Open tone holes absorbed the fundamental. That loss is now limited to 0.2 % per round trip.
- **Dual Bore silenced two presets.** The second bore was only fed the first one's wave, so an octave drone cancelled the note (Arghul), and Feedback Path replaced part of the reed's own return, which stopped it (Impossible Bore). Each bore now has its own reed, and Feedback Path adds to the breath pressure. Arghul and Launeddas gain a real drone.
- **4x oversampling silenced notes (O-Reed-2).** The first note at 4x, and any note held through a switch, went silent. A held note now fades for 5 ms and speaks again at the new rate.
- **Embouchure did nothing with ordinary MIDI (O-Reed-3).** CC74 / MPE slide now bends it around the knob instead of replacing it.
- **Note Expression tuning was lost after the first block (O-Reed-4).** Dorico's microtonal offsets now hold for the whole note.
- **Monophonic and Max Voices did nothing (O-Reed-5).** Monophonic (the default) plays one note, glides legato between keys and returns to the last key still held. Polyphonic stops at Max Voices; a stolen note fades over 5 ms.
- **Knob positions that broke the note (O-Reed-6).** Register Hole moves the note to its upper register (the twelfth on a cylinder, the octave on a cone) instead of muting it; its effect fades out towards B4 on a cylinder and F#5 on a cone, above which the note keeps its register. Bore Diameter speaks from 0 to 1. Mouthpiece Volume no longer overloads the bore at middle settings or flattens the pitch at the top.
- **Bore Character now gives a conical spectrum (O-Reed-7).** The second harmonic rises from -44 to about -7 dB at C3 as the knob goes from 0 to 1. The saxophone, oboe, bassoon, shehnai, suona and zurna presets no longer sound like clarinets.

### Changed

- Duduk: Breath 0.45 -> 0.50, so that it reaches C6.
- Tooltips for Feedback Path, Mouthpiece Volume and Dual Bore describe the new behaviour (French and Chinese pending review).

### Known

- Low notes still start slowly, as before: up to a second at C2 on some presets.
- Still flat towards the top: about 5-20 cents at C6.
- Above C6 some presets do not speak. Breath below about 0.4 is quiet or silent at the default settings, as on a real reed.

### Tests

- New `O-Reed-behaviour-gate` (663 checks). The 1.7.5 source fails 280 of them.

## [1.7.5] - 2026-12-11

**New A4 REF dial. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- The Tuning tab's A4 REF knob is now the suite's fluted dial, drawn by the shared tuning panel (scala-tuning-engine 3.4.0): fluted rim, smooth cap, brown ink index line and a printed 7-dot scale with larger dots at 400 Hz, 440 Hz and 480 Hz. It replaces the plain parchment knob and its indicator bar.
- Only the index turns, now about the knob centre (the old bar pivoted 3 px above it). Size, position, caption, readout and drag are unchanged.

### Testing

- Gate counts equal 1.7.4: check-ui-labels 214 PASS, ui_tip_render_check 758 PASS; check-i18n --strict-v2 passes.
- Renders at the editor frame (900 x 600), 1x and 4x, in en / fr / zh-Hans, in 24 views that show the knob (every gate state and each visualization mode): every box outside the knob moves 0 px; the closest dot sits 9.5 px from the A4 REF caption below it. 1x renders differ by up to 65 px at up to 4/255 in the header strip (y 0-64), far from the dial; the old-vs-old control shows the same flicker there (up to 65 px, 4/255), so it is render noise, not this change. 0 px movement everywhere.
- Drag gives the same values and master-tune calls as 1.7.4; host values 400 / 420 / 480 Hz put the index at -135 / -67.5 / +135 deg. Double-click, Alt-click and the wheel still do nothing on this knob.

## [1.7.4] - 2026-12-11

**New dials. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- All 27 dials are now the suite's fluted dial from the shared fluted-dial module 1.2.0: fluted rim, smooth cap, ink index line, printed dot scale with larger dots at minimum, centre and maximum. The rim and cap stay still; only the index turns. It replaces the arc knob (track, green value arc, centre disc and indicator line).
- The dials draw at 42 px at the same centres inside the unchanged 50 px click areas, so the printed scales clear the section headers, including their hover band.
- The index now sweeps the printed scale from 7:30 to 4:30, -135 to +135 degrees, so the gap is at the bottom (the old arc's gap was at 3 o'clock). Values and drag behaviour are unchanged.
- There is no hover lift; the printed scale never moves. Captions, readouts and click areas do not move.

### Testing

- check-ui-labels 214 PASS and ui_tip_render_check (758 PASS, ALL CHECKS PASSED; its module-ran witness now counts the fluted dials), both unchanged from 1.7.3; check-i18n --strict-v2 passes.
- Renders at the editor frame (900 x 600), 1x and 4x, in en / fr / zh-Hans, at rest and in all 4 gate states, each at four scroll positions of the instrument panel: every box outside the dials moves 0 px; the closest dot sits 2.0 px from the section header above it, also while the header shows its hover band (top dot).
- Drag and double-click reset on Breath and Output give the same values as 1.7.3; host values put the index at -135 / -67.5 / +135 deg for 0 / 0.25 / 1; no dot moves on hover or press.

## [1.7.3] - 2026-11-25

Real-time safety and latency reporting. No parameter, preset, state or UI change.

### Fixed

- **Heap allocations on the audio thread every block.** `BoreWaveguide::updateParams` (run per voice, per block, and at each note start) copy-assigned three `IIR::Coefficients` temporaries, about 6 allocations per block with 2 voices. The bell, radiation and viscothermal coefficients are now assigned through `std::array`, which normalises in place in the filter's existing storage. The arithmetic is unchanged. The 2x/4x switch's `prepare()` calls were measured and do not allocate; this was the only source.
- **Latency at 4x was reported as the 2x figure.** `prepareToPlay` now reports the latency of the oversampler the `oversampling` parameter selects (44.1 kHz: 4 samples at 2x, 5 at 4x). A switch during playback is noticed in `processBlock`, stored in an atomic, and reported by a 100 ms message-thread timer. `setLatencySamples` is never called from the audio thread, and no message is posted (`triggerAsyncUpdate` mallocs in `MessageQueue::post`).
- **Shared turbulence RNG.** The breath turbulence came from a function-`static juce::Random(42)` shared by every voice of every instance. That was a data race between instances on different threads, and renders were not reproducible within one process. Each voice now owns its generator, seeded `42 + voice index` and re-seeded in `prepareToPlay`.

### Sound

- A single voice is bit-identical to v1.7.2: voice 0 keeps seed 42. With two or more voices sounding, the extra voices now draw their own turbulence instead of interleaving one stream, a difference of 8.3e-4 peak in the harness timeline. This is the startup-seeding noise at 2% of breath pressure.

### Testing

- New `O-Reed-render-test --alloc` gate. It uses libmalloc's `malloc_logger` hook (sees `HeapBlock` too), checked live by a liveness probe and scoped to the audio thread. Results: steady 2x, switch to 4x, switch back, and re-prepared at 4x, 100 blocks each, all **0 allocations**. Latency 4 / 5 / 4 / 5 follows the parameter. On v1.7.2 the same gate counts 600 allocations over 100 steady blocks and latency stays 4 / 4 / 4 / 4. Note-on blocks are reported but not gated: one allocation when the held-note count first passes the capacity of JUCE `MPEInstrument`'s private notes array (stock JUCE, amortised).
- `--oversize-block`: the control in v1.7.2 was only live because of the shared RNG; with per-voice RNGs the block structure is inaudible at defaults. The control now uses a pair of note-ons 10 samples apart straddling a 256 boundary: MPE's 32-sample minimum sub-block snaps the second only inside a single 1024 call (control differs by 3.1e-3). 1x1024 == 4x256 bit-exact; deterministic.

## [1.7.2] - 2026-11-25

Real-time safety: oversized host blocks. No parameter, preset, state or UI change. Blocks within the prepared size render exactly as before.

### Fixed

- **Crash on host blocks larger than the prepared size.** Each voice's 2x/4x oversampler and its mono `voiceBuffer` are sized to `prepareToPlay`'s `samplesPerBlock`. The MPE synthesiser splits a block only at MIDI events, so a longer host block (offline bounce, some hosts' first block) ran past the oversampler's stage buffers: a `jassert` in Debug, a heap overrun in Release. `processBlock` now calls `renderNextBlock` in chunks no longer than the prepared block. MIDI is passed whole, because `MPESynthesiserBase::renderNextBlock` dispatches only the events inside the rendered range. Nothing follows the synth, so no buffer view is needed. Port of the O-Contrabass 1.12.3 / O-Bowed 1.10.4 fix.

### Testing

- New render harness `tests/render-harness` (`O-Reed-render-test --oversize-block`, built with `-DOUARICON_BUILD_TESTS=ON`). Prepared at 256: 1x1024 host blocks == 4x256 bit-exact, peak 0.209, all finite. Each render runs in its own child process, and B rendered twice is identical. The control (prepared and fed at 1024) differs by 9.6e-4, so the comparison can see block structure. The v1.7.1 source dies on the same gate (child A SIGTRAP, exit 133).

### Known issue (not changed here)

- `ReedWindVoice.cpp` seeds turbulence from a function-`static juce::Random _turbRng(42)`. It is shared by every voice and every plugin instance in the process. Renders are therefore not reproducible within one process, and two instances on different threads race on it. This is why the gate uses a child process per render. Making it a per-voice member changes the noise stream, so it is left for a separate change.

## [1.7.1] - 2026-10-27

ui-hardening-phase0 (B4). The editor is the only file that changed. No DSP, parameter, preset or state change, and the page itself is untouched.

### Fixed

- **The tuning tab works.** The shared Scala tuning panel calls 20 native functions: intervals, tonic, octave stretch, master tune, load/save .scl/.kbm, EDO/harmonic/Rank-2 generators, the embedded library and the HTML export. None of them was registered, so every call's promise never settled and the tab was dead (open since 2026-08-31). All 20 are now registered, with the same shapes as O-Wind. The master tune reads and writes the `referencePitch` parameter, so the host stays the single source of truth. File dialogs are guarded against re-entry.
- **Windows: the WebView2 user-data folder moved out of bare `%TEMP%`** to `%APPDATA%\Ouaricon\WebView2\O-Reed`, created before the editor opens.
- **Windows: when WebView2 cannot start**, the editor now shows a native "needs Microsoft Edge WebView2" notice with a download link instead of JUCE's legacy-IE "page not found" window. The instrument keeps playing, and automation still reaches every parameter. Same convention as O-simpleSubtractive v1.7.4.

### Known limitation

- Custom tuning edits (scale, tonic, stretch) are not yet saved with the session or preset; the engine's state is not part of `getStateInformation`. That fix is a state-format change and is out of scope for this patch.

## [1.7.0] - 2026-09-27

**Every caption on the page now meets WCAG AA, nothing renders below 9px, the
house serif actually renders, and the XY pad's markers and axis captions no
longer pile on top of each other.** MINOR: a UI pass (review R4/R5), per
`.planning/quick/archive/2026-Q3/260924-nho-…/260924-nho-UI-DESIGN-REVIEW.md`. No DSP,
parameter, range, state format or i18n key changed. The knob code is
untouched, so R7 (keyboard/ARIA on the Family C knobs) is deferred.

### Changed

- **AA inks** (from `ouaricon-naturalist-001`):
  - `--brown-text-lighter` `#8B7B6F` → `#76655A`. It inks the section titles
    and chevrons, the dropdown and XY captions, and the FX placeholder, which
    read 3.32–3.58:1 before. It now reads 4.54:1 on `--bg-paper`, the darkest
    ground it meets.
  - Brand label: `opacity: 0.5` (3.21:1) is replaced by `--bg-accent` ink,
    5.51:1 on the header.
  - FX placeholder body: `opacity: 0.7` dropped (2.20:1).
  - Hover-help switch, pressed state: `--green-mid` → `--green-dark` fill.
    Paper ink reads 4.97:1, up from 3.06.
  - Tuning panel (overrides local to this page; the shared CSS has five
    consumers): `--tuning-text-muted` is re-pointed at the new `--walnut-text`
    `#715D45`, which covers the interval list, tonic, A4 REF, Stretch, the
    pitch-circle caption and the generator rows (3.66–4.41 → 5.1+:1).
    Generate and Export HTML move from white on `#8BC34A` (2.10:1) to paper on
    `--green-dark`. Their hover goes darker (`--green-darkest`), because the
    shared `brightness(1.1)` would lift the fill below AA.
  - Tuning load-failure notice: inline `#8B7355` → `var(--walnut-text)`.
- **9px floor.** Knob captions 8 → 9px (27 captions). XY axis captions
  8 → 9px. XY preset markers were 7px; see below.
- **Bundled EB Garamond** (`modules/ui/eb-garamond`, direct embed): 4 SOURCES
  and 4 `getResource()` branches, linked first in `<head>`. The three copies of
  the `'Garamond', Georgia, …` stack fold into one `--font-serif`, with
  `'EB Garamond'` first and the CJK tail before `serif`. The bare `'Garamond'`
  was installed nowhere, so the page had been rendering in **Georgia**. The
  cents and readout digits change from Georgia's old-style figures to lining
  figures.
- **XY pad markers.** Each preset is now a 5px walnut dot at its exact
  coordinate plus a 9px AA caption beside it. They were 7px centred text at
  opacity 0.6 (2.01:1). Dots are clamped 3px inside the pad, so edge presets
  are no longer half clipped. Presets closer together than a caption is wide
  share one caption above their dots: `Clar · B.Clar`, and `Sax S·A·T·B`
  (the four saxophones, 10px apart on the bottom edge, used to overprint one
  another). 15 dots, 11 captions. The marker text stays English on every
  language (I18N_EXEMPT, unchanged reasoning).
- **XY axis captions moved outside the pad.** DOUBLE REED rotated about its
  own centre and rendered ~60px inside the pad, on top of Ddk, and BORE
  CHARACTER overprinted the sax cluster. A new `.xy-pad-frame` keeps the old
  200 × 170 footprint: captions sit in a 12px strip on the left and below, and
  the pad itself is 188 × 158. Nothing else on the page moves. The pad maps
  pointer coordinates from its own rect, so the smaller pad changes
  resolution, not mapping. The CLIFF 2 note in `js/i18n.js` is retired, and
  kept as the record of why the captions moved.

### Docs

- CHANGELOG headings normalised from `## vX.Y.Z (date)` to `## [X.Y.Z] - date`
  (all 21). The release workflow's awk extracts notes only from the bracket
  form, so every O-Reed release so far published with blank notes.

### Testing

- `measure-ui --contrast` (en / fr / zh-Hans):
  - below AA: 74/171 → 0/167 per language (43.3% → 0%);
  - under 9px: 44 → 0;
  - median ratio 5.58 → 5.68, minimum 2.01 → 4.54.
  - The node count moves 171 → 167 because 15 text markers became 11
    captions.
- `measure-ui --report all`: undeclared-font 0. In `--mode box`, wrap-count is
  0 and line-height-normal is 1: the zh-Hans bore-viz placeholder, identical
  on the v1.6.0 tree.
- Resolved face: `document.fonts` reports EB Garamond 400 / italic / 700
  loaded.
- `check-ui-labels`: ALL CHECKS PASSED before and after (fr / zh-Hans).
- `check-i18n`: pass.
- `tests/ui_tip_render_check.js`: pass (15 marker witnesses still counted).

## [1.6.0] - 2026-09-07

Simplified Chinese (task 260907-ja8, wave 4f). MINOR: a third interface language
across the whole page — 168 rows, 36 hover-help entries and 96 captions. No
parameter, range, type or state format changed, and no audio path was touched.
The stored language is still the ASCII BCP-47 code; a session saved by an older
build reopens in English.

**Disclosed quality level.** Every Chinese row ships at `reviewed: 'bt'`: an
INDEPENDENT back-translation — the Chinese was sent to a separate agent that
never saw the English, with file, web and repository access forbidden, and the
recovered English was read against the source line by line. `'native'` stays
open: no native Chinese reader has read this table, and the lint prints that
worklist on every run.

### Added

- **Simplified Chinese on all 168 rows.** 131 authored here; the 37 shared
  `scala-tuning-engine` captions were copied byte-for-byte from O-Bassoon, which
  had already carried them through their own back-translation.
- **简体中文 in the language selector**, beside English and Français.
- **A CJK font tail on every stack this page renders**, before the trailing
  generic. Chromium resolves a bare `serif` against the document's language, so
  a tail written after the generic is never consulted.

### Fixed

- **The tuning panel no longer renders through the system UI face.** The shared
  module declares `-apple-system` on `.tuning-panel` and this plugin never
  overrode it, so 116 nodes — every caption, every interval row, every label in
  the generator — resolved through a stack naming no Chinese face and ending at
  a bare `sans-serif`. Two of the module's four consumers already carried the
  override; all four now agree. Latin readers get the page's own Garamond /
  Georgia / Times New Roman there instead of the system face.
- **The panel's thirteen buttons and dropdowns name a face at all.** A
  `<button>` and a `<select>` inherit no `font-family`, so the panel's rule never
  reached them and they rendered on a bare Arial.
- **Chinese line boxes no longer push the page around.** Chinese caption line
  boxes run about 30% taller than this page's Latin stack at the same font size,
  which moved 266 elements at the 900 x 600 frame. Twenty-one caption surfaces
  are now pinned to their measured English line-box RATIO, so all three
  languages lay out identically and no Latin arm moved.
- **A tuning-panel width floor that was measured against the old face.** The
  octave-stretch caption's floor was the French box under the system face; under
  the page's own face French needs 2px more, and the slider beside it was giving
  that back.
- **A hover-help body promised the tuning tab stays English.** It has been false
  in English and in French since v1.5.0, which localized that tab. Corrected.
- **A hover-help body claimed the settings panel holds the language selector and
  nothing more.** It has been false since v1.4.0, which put the hover-help
  switch in the same panel. Corrected in both languages.
- **Both bodies enumerated the languages on offer.** A sentence that counts the
  selector's options is false the day the selector grows one; the selector is
  its own list. Removed.

### Unchanged and deliberately so

- The fifteen instrument markers on the XY pad, the option words inside the six
  dropdowns and every numeric readout stay English in all three languages. They
  are the strings the host's automation lane names, and the language body says
  so.

## [1.5.0] - 2026-09-06

The tuning tab is localized — English and French (task 260906-s71). MINOR: the
shared `scala-tuning-engine` module moves to **v3.1.0** and brings 37 new caption
keys with it. No parameter, range, type or state format changed, and no audio
path was touched.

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
- **A French geometry regression on the tuning tab.** `Intervals · notes: 11`
  wraps to two lines in the 122 px interval column and the French rendering does
  not, so 53 elements below the header rose 12 px. Floored with
  `min-height: 24px` on `.interval-list-header` at its own measured English box —
  in this plugin's own `#tuning-container`-scoped CSS, never in the shared
  `modules/tuning/scala-tuning-engine/snippets/tuning-panel.css`, which has five
  consumers.
- **`min-width` floors on `.tonic-label` (41.59 px) and `.octave-stretch-label`
  (51.84 px)**, each at its widest arm, because both share a flex row with a
  non-caption that absorbs the slack.

### Notes

- The 37 French strings are copied byte-for-byte from an already-reviewed table
  and ship `reviewed: true`.
- Simplified Chinese is **not** added here: this plugin declares `en, fr`, and
  `check-i18n` requires every key in every declared language and no others. The
  `zh-Hans` column arrives with the rest of this plugin's table in the Chinese
  rollout's wave 4f.
- `check-i18n` now scans the module JS this plugin's `CMakeLists.txt` embeds, so
  the panel's prose is inside the gate rather than beside it.

## [1.4.1] - 2026-09-03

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


## [1.4.0] - 2026-09-03

A switch for the hover help. v1.3.0 gave this plugin 35 tooltips and no way to
turn them off; twenty of the suite's forty-three plugins already carried that
switch and twenty-three did not. This closes one of the twenty-three.

### Added

- **A hover-help switch in the settings popover.** `#tips-toggle`, a second
  `.settings-row` under the language selector, on the newer `#tips-toggle` /
  `label.hoverHelp` convention rather than the older `#help-toggle` spelling. It
  gates `setupTooltips`'s own `show()` — a delegated renderer has no bindings to
  unbind — and persists under the localStorage key `oreed.tipsEnabled`.
- **`data-tip-always` on `#gear-btn` and on `#tips-toggle`, and on nothing
  else.** Those two controls are the ones that REACH and RESTORE the help layer,
  so they keep explaining themselves while it is off. `#lang-select`
  deliberately does not carry it: it is only reachable through the gear, which
  already explained itself on the way in.
- **Five i18n keys, four of them settled roots copied rather than authored.**
  `label.hoverHelp`, `ui.on`, `ui.off` and `aria.helpToggle` take the French
  glossary roots verbatim from `scripts/i18n-fr-glossary.js` — *Aide au survol /
  Marche / Arrêt / Activer ou désactiver l'aide au survol*. The fifth,
  `tip.tipsToggle`, is the tooltip's own title and body.

### Measured

- **The second row costs nothing.** With the popover forced open it occupies
  **y 37..103.59, 190 x 66.59 px — byte-identical in English and French** —
  inside a 900 x 600 frame. The switch face grows 42.00 -> 45.30 px for
  *Marche*, leftward into slack the panel already had; `check-ui-labels` [7]
  reports **0 non-label elements displaced**.
- Every declaration in `.settings-toggle` above the four switch-specific ones is
  **copied from this page's own language `<select>`** — its font stack, ink,
  plate, hairline and radius — so the two controls in the popover match by
  construction rather than by a second designer re-deciding them.

### Also driven

- `tests/ui_tip_render_check.js` [1] **replaces a proxy with the property it
  stood for.** Until this version there was exactly one `.settings-row`, and the
  gate asserted that count as a stand-in for *closest() is right by
  construction, not by luck*. There are two rows now. The count is no longer the
  question: the binding resolves `#lang-select` by its unique id and then walks
  ANCESTORS with `closest()`, which cannot reach a sibling row however many
  exist. What must hold — and is now asserted directly — is that the resolved
  wrapper contains `#lang-select` and does NOT contain `#tips-toggle`.

### Decided

- **Default is ON.** v1.3.1 showed hover help unconditionally, so ON is the
  setting that leaves an existing user's plugin behaving exactly as it did.
  Default OFF would additionally have made `boot-all-uis --strict-tips` and
  `tests/ui_tip_render_check.js` measure an empty tip surface and call it
  correct.

### Not touched

- **The tuning tab is a standing open defect and is untouched here.** This
  version changes the settings popover, the tooltip renderer and the i18n table,
  and nothing else.

## [1.3.1] - 2026-08-31

French copy revised. Stage N of the repo-wide i18n rollout.

### Changed

- **42 of the 90 French entries revised** against the suite glossary (`scripts/i18n-fr-glossary.js`) and lint, which goes from 53 findings to 0 under `--strict`. Two captions move to the settled suite term — `Amortis.` → **Amort.** and `Réinject.` → **Réinjection**; 33 entries gain French typography (59 no-break spaces before `%`, `:`, `;` and between every number and its unit — `800 Hz`, `−60,0 à +12,0 dB`, `0,1 mm`, `16 voix`); and nine entries are corrected for grammar, idiom or meaning. The English copy, the keys, the bindings and the exemptions are byte-identical, and `reviewed: false` still stands on every entry — no native speaker has read this yet.
- **One control had two French names.** The polyphony dropdown's caption read *Mode polyphonique* while its own tooltip and the Max Voices tooltip both said *Mode de polyphonie*; the caption now matches. The mirror case went the other way — the Polyphony Mode tooltip pointed at *Voix maximales* where the knob it names reads **Voix max**, so the tooltip moved.
- **Four French sentences said less than their English.** The Embouchure tooltip had dropped the reed's *rest* opening and hung a gérondif off the wrong subject; the Flutter Tongue tooltip agreed a pronoun to the wrong noun; the Reed Mass, Reed Damping and Air Noise tooltips carried calques (*résonne sur sa propre fréquence*, *résonner à côté de la perce*, *mêlé au niveau de l'anche*) where French has a plain form.
- **Six entries carry a `termNote`** — a recorded, reasoned exemption rather than silence. *Anche dble* and *Flatt.* are width: the settled *Anche double* (67.20 px) and *Flatterzunge* (67.36 px) sit 0.80 and 0.64 px inside a 68.00 px caption cap that truncates silently. *Vib Prof.* / *Vib Vit.* are geometry: the glossary form measured 50.08 px and the label-collision gate failed on it. *Tenue inf.* / *Tenue infinie* are meaning: O-Reed has no ADSR, so the envelope term *Maintien* would name a control that does not exist.
- **`<html lang>` now follows the language selector** (canon change, all plugins), so assistive technology reads the page in the language it is displayed in.

## [1.3.0] - 2026-08-30

### Added

- **Hover-help, in both languages.** Every control on the page now explains itself on hover: 35 tooltips — 33 of the plugin's 35 parameters plus the gear button and the language selector — each with an English and a French title and body, switched by the same gear popover the labels use. The bodies were written against the DSP that implements each control (`ReedModel.h`, `BoreWaveguide.h`, `BreathEnvelope.h`, `BreathNoise.h`, `MouthpieceChamber.h`, `ReedWindVoice.cpp`) rather than from the parameter names, and each ends with the control's range and unit.
- **The renderer that paints them.** Canon v2's `applyI18n()` writes `data-tip-title` and `data-tip` onto the anchors and stops there; the thing that reads those attributes and paints a surface is per-plugin code, and this page had none. Authoring the copy without it would have shipped **35 invisible strings past three green gates** — `check-i18n` only counts bindings, `check-ui-labels` has no tooltip awareness at all, and `boot-all-uis` counts `aria-label` and `title` and never `data-tip`. A single `#tooltip` surface, its CSS in this page's own naturalist plate, and a delegated cursor-following handler ported from O-simpleFM land in the same release as the table.
- `tests/ui_tip_render_check.js` — 523 assertions at the real 900×600 frame against the real page. It resolves every binding including its `closest()` walk, hovers a **descendant** of each of the 35 anchors in both languages, byte-compares the rendered title and body against the table, and measures the tip rectangle on all four edges. Three negative controls: an over-long planted body (1987px tall in a 600px frame) that assertion 4 must report; the focus latch driven **both halves separately**; and the `pointerout` child-boundary rule.
- `.planning/params.tsv` — the runtime parameter inventory, produced by walking `AudioProcessor::getParameters()` on a constructed processor rather than by a regex over `createParameterLayout()`. `CMakeLists.txt` gains the `OUARICON_BUILD_TESTS` option and the `ouaricon_add_param_dump()` call behind it; a normal build is unaffected.

### Fixed

- **The unconditional focus arm would have parked a tooltip on screen after every click.** A mouse click on a `<button>` focuses it, so the reference renderer's `focusin` rule re-opens the tip that `pointerdown` has just hidden — and it sits on top of whatever the click opened. Measured here with the guard clause removed: clicking the gear pinned its own tip at `[603, 45, 260×137]` **across the settings popover the click had just opened**, overlapping it by **5280 px²**. The renderer carries an explicit last-input-device latch instead. `:focus-visible` is deliberately not the discriminator — Chromium reports it false for a programmatic `.focus()` after a click, so a gate driving focus directly would measure "no tip" and record that as correct.

### Changed

- `Source/PluginProcessor.cpp` moves `#include "PluginEditor.h"` behind `#if JUCE_WEB_BROWSER`, directly above `createEditor()`, with a `GenericAudioProcessorEditor` fallback. The param-dump console target builds with `JUCE_WEB_BROWSER=0` and does not compile the editor TU, so a top-of-file include breaks the link. Under a normal build `JUCE_WEB_BROWSER=1` and behaviour is byte-identical to v1.2.0.
- Three comments in `index.html` that said this plugin has no hover-help are rewritten, because they no longer do. The settings popover still holds the language selector alone and `tip.gearBtn`'s body says exactly that.

### Not changed, deliberately

- **`instrumentPreset` does not change the sound, and its tooltip says so.** `pInstrumentPreset` is fetched in `ReedWindVoice.cpp:50` and is never `load()`ed anywhere in `Source/` — the parameter has no consumer, so choosing an instrument in the dropdown moves the automation lane and nothing else. Wiring it is an audio change, not a hover-help one. A tip that lied about it would be worse than no tip, so the body records what the control actually does.
- **The reported latency does not follow Oversampling, and its tooltip says so.** `setLatencySamples()` is called once in `prepareToPlay()` from the default 2× oversampler (`PluginProcessor.cpp:392-394`) and is never re-reported when the control changes, so selecting 4× leaves the host compensating by the 2× figure.
- **Two of the 35 parameters get no tooltip, because they have no control on this page.** `referencePitch` is driven by `#ref-pitch-knob` inside the **shared** `scala-tuning-engine` tuning panel, which is lazy-mounted and absent from the DOM when `applyI18n()` first runs; binding it would log a `tip target not found` warning on every load, and adding an anchor to the module is a cross-plugin edit that `/module-upgrade` would revert. `tuningSystem` has no control anywhere — `bindComboBox('tuningSystem', 'tuningSystem')` resolves to `null` and warns on every load. Both are host-reachable and automatable; neither is page-reachable. Adding a control to satisfy the count is a feature change with a geometry cost.
- **Option strings stay English inside the French bodies.** The six `<select>` elements are empty in the markup and are filled at runtime from the host's own choice properties, so `Simple`, `Multi-segment`, `Lip`, `Breath`, `Throat`, `Monophonic`, `Polyphonic`, `2x`, `4x`, `Off` and `On` are what the user reads 20px from the tooltip. The prose around them is French; the tokens are not, because a translated token would name a value that appears nowhere on the control. Where a body names another *knob*, it uses that knob's localized caption, because those are keyed and the page does show the French.
- **Tooltip titles are the parameter's full name, not the page's caption.** All 27 knob captions were cut to fit the 68px box measured in v1.2.0 — `Reed Hard.`, `Inf. Sustain`, `Rev. Bore` each end in a truncating period — and a 260px tooltip is exactly where the full word belongs. It is also the name the host's automation lane shows.
- All 35 French tooltips are machine drafts flagged `reviewed: false`, joining the 55 label entries already waiting. No native speaker has read any of it.

## [1.2.0] - 2026-08-29

### Added

- **The PAGE speaks French.** Every visible string in the O-Reed UI is now a keyed label with an English and a French face, switched from a gear popover in the header bar. 55 label entries across 52 keyed elements and 3 keyed accessible names. **This release does NOT add hover-help copy** — v1.1.0 had none, and authoring it is a separate, later piece of work.
- **A UI-language preference that persists.** `uiLanguage` rides the APVTS state tree as a non-parameter property, written as a readable `"en"` / `"fr"` string in `getStateInformation()` and read back in `setStateInformation()` AFTER the preset manager has replaced the tree. Deliberately not an `AudioParameterChoice`: it must not appear in a DAW automation lane, and a preset must not be able to change which language somebody reads their plugin in. The guard is `isVoid()`, not `isBool()` — the ValueTree/XML round-trip rebuilds every property as a `var` over the attribute STRING and does not preserve the type.
- `Resources/ui/js/i18n.js`, embedded in `juce_add_binary_data` SOURCES and served from a `getResource()` branch in the same commit. A file that is one without the other is a 404 that presents as a missing panel and nothing else.
- `tests/i18n-states.json`, so the label gate can reach the 34 captions that live inside collapsed sections and the inactive FX tab.

### Fixed

- **Two knob captions were being silently ellipsised in ENGLISH.** `.knob-label` is `nowrap` + `overflow: hidden` + `text-overflow: ellipsis` capped by `.knob-control`'s 60px width, and "Embouchure" (61.44px) and "Double Reed" (60.58px) both overran it — rendering "EMBOUCHUR…" and "DOUBLE REE…" since v1.0.0. The box is now 68px. Every `.param-row` is `flex-wrap: wrap` in an 854px content box and the widest row holds seven knobs (500px), so no row rewraps and no row changes height; the knobs sit 8px further apart.
- **A broken `<script>` tag threw on every page load.** `index.html` carried a CLASSIC `<script src="/js/juce/index.js">` alongside the ES-module `import` of the same file. `js/juce/index.js` is a module, so the classic load threw `SyntaxError: Unexpected token 'export'` before defining anything, on every open of the editor, in the shipping plugin. It was a no-op that only produced an error; the tag is deleted and the module import — which is what actually provides `Juce` — is untouched. `check_native_interop.js` is a genuine classic script and is unchanged.
- **The FX tab's placeholder hugged the left edge of a 900px tab.** `.effects-placeholder` carries `align-items: center; justify-content: center; height: 100%` but had no width, so as a flex item of a `flex-start` row it shrink-wrapped its widest child instead of filling and centring its panel. `width: 100%` was added. **"Coming Soon" and its sentence now sit in the middle of the FX tab rather than at its left edge** — a visible change, on a placeholder tab with no other content.

### Changed

- The `Bore:` / `Reed:` readouts under the XY pad are split into a caption span and a value span (the caption is translated, the number is not). The caption span is pinned to 31px so the two readouts land at a language-invariant x; in English they move 9.41px and 8.00px right, into a row with roughly 570px of unused width, and they now line up with each other.
- `.toggle-control` is pinned to 126px so `DUAL BORE` -> `DOUBLE PERCE` cannot resize the control's own box. The track and the caption are left-aligned inside it and neither moves in either language.
- The tuning-panel load-failure notice is built with `createElement` + `setLabel` instead of an `innerHTML` string, so it is localized like everything else and no markup path can carry a translated string.
- The header bar gains a 22px gear button at its right-hand end; the tab group and the Ouaricon wordmark move 30px left.

### Not changed, deliberately

- **The fifteen XY-pad instrument markers stay in English.** They are the abbreviation set of the `instrumentPreset` `AudioParameterChoice`, and three of them — `Oboe`, `Suona`, `Piri` — are byte-identical to their option strings. The pad must name the same instruments the host automation lane and the dropdown beside it name, so the set is not split across two languages. A French user still reads `Oboe` and `E.Hrn` there. Recorded as an `I18N_EXEMPT` entry with that reason.
- **The Tuning tab stays in English.** Every caption in it belongs to the shared `modules/tuning/scala-tuning-engine` module, which is referenced by path rather than copied; localizing it is a cross-plugin change and a local edit would be reverted by `/module-upgrade`.
- **`CMakeLists.txt` still declares `PLUGIN_VERSION`, which JUCE ignores.** It is not a `juce_add_plugin` keyword — JUCE reads `VERSION` — so the plugin reports the project version to the host no matter what that line says. The number is bumped to 1.2.0 in place and the defect is left standing: correcting it is a host-visible change that several plugins share and it needs one decision across all of them.

### Technical Notes

- **All French is a machine draft.** Every entry is flagged `reviewed: false`; no native speaker has read any of it.
- **Four geometry cliffs, each invisible to the assertion that catches the others**, are documented with their measured numbers in the header of `Resources/ui/js/i18n.js`: the ellipsising `.knob-label`, the centre-growing XY axis caption in a pad full of markers, the `max-height: 0` collapse boxes whose clipped children still hold their rectangles, and `.section-content`'s max-height ceiling. Every pin was reverted alone and confirmed to re-break its gate; none is decoration.
- Twelve of the 27 knob captions are SHORTER in French than in English. A clip-only check would have certified all twelve.
- **Files:** `Resources/ui/index.html`, `Resources/ui/js/i18n.js` (new), `Source/PluginProcessor.{h,cpp}`, `Source/PluginEditor.cpp`, `CMakeLists.txt`, `tests/i18n-states.json` (new).
- **Version:** 1.1.0 -> 1.2.0 (MINOR — new user-visible feature, backward compatible; a pre-1.2.0 session has no `uiLanguage` property and defaults to English).

## [1.1.0] - 2026-04-26

### Added

- **adds VST3 Note Expression microtonal support for Dorico.** O-Reed responds to Dorico's per-note tuning messages (`kTuningTypeID` Note Expression events), enabling microtonal playback of quarter-tones and arbitrary tuning deltas authored in Dorico's tonality system. End users must set Microtonality to "VST3 Note Expression" on the assigned expression map (see O-Lyrica 2.3.0 for procedure).
- **Shared `note-expression` module adoption.** O-Reed consumes the Ouaricon module at `modules/tuning/note-expression` (v1.0.0), same shape as O-Lyrica v2.3.0 / O-Bells v4.1.0 / O-Prism v1.17.0 / O-Wind v1.16.0 / O-IntonationPad v2.8.0.

### Technical Notes

- **First MPE consumer of the shared note-expression module.** `ReedWindVoice` extends `juce::MPESynthesiserVoice` and reads MIDI pitch via `getCurrentlyPlayingNote().initialNote` from `noteStarted()` (no parameter form). Pattern 1 (`noteId` correlation in the shared module's `updatePendingFromEvents`) holds regardless of MPE channel.
- **Helper-based composition (single source of truth).** `applyPendingTuning` is invoked INSIDE `getBaseFrequencyFromTuning(midiNote)`, so all three call sites — `noteStarted()` legato (line 141), `noteStarted()` normal (line 202), `notePitchbendChanged()` (line 374) — inherit the NE delta with one insertion. `exchange(0.0)` consume semantics correct for one-NE-per-noteOn delivery: first call in a block consumes the slot; subsequent calls return base unchanged (NE applies once per noteStarted, MPE pitch-bend updates per-block on top).
- **Composition order:** tuning engine → NE delta → MPE pitch-bend → `bore.setFrequency(freq)` (bore waveguide period derived from the final tuned frequency; Pattern 2 satisfied — first sample at tuned pitch).
- **Files modified:** `Source/PluginProcessor.{h,cpp}`, `Source/ReedWindVoice.{h,cpp}`, `CMakeLists.txt` (added `PLUGIN_VERSION "1.1.0"` line + `ouaricon_add_module(O-Reed note-expression)`).
- **Version:** 1.0.12 → 1.1.0 (MINOR — new user-visible feature, backward compatible, no preset impact).

## [1.0.12] - 2026-04-26

### Fixed

- **Parameter-sensitive parasitic high-frequency oscillation** -- with v1.0.11 bore delay math correct (1046 Hz request -> 1062 Hz output, ~26 cents sharp), the reed-bore loop still locked to a wrong high-frequency mode at certain reed parameter combinations. Symptom: "very high-pitched tones that don't correspond with MIDI notes" reproducible by sweeping `reedHardness`/`reedMass`/`reedDamping`. Root cause: when `reedMass` is high and `reedDamping` low, reed natural frequency `f_n = sqrt(k_eff/mu_r)/2pi` falls into the audible range (1-3 kHz at extremes: e.g. `mu_r=0.06, k_eff=20e6 -> f_n=2907 Hz, Q=2.19`). With `Q = sqrt(k_eff*mu_r)/g_eff > 1`, the reed acts as a sharp bandpass resonator that dominates the bore feedback signal, locking output to `f_n` regardless of MIDI note. Real clarinets avoid this via heavy lip loading (effective reed Q ~0.5-1.5). Fix: enforce a `Q_MAX = 0.5` cap on the reed by raising `g_eff` to `sqrt(k_eff*mu_r)/Q_MAX` whenever the natural Q would exceed the ceiling. Single-line physical fix in `ReedModel::processSample()` after embouchure-effective parameters are computed; preserves natural-frequency variation (timbral character intact) while preventing reed from becoming a high-Q resonator that hijacks the bore loop. Verified across reed param sweep (`reedHardness`/`reedMass`/`reedDamping` in {0, 0.5, 1}) at MIDI 36/60/84 -- output dominant frequency now tracks bore setpoint at all combos. v1.0.11 pitch accuracy preserved.

## [1.0.11] - 2026-04-16

### Fixed

- **Notes play flat — pitch progressively wrong with higher MIDI notes** -- bore waveguide delay compensation only subtracted 1 sample (for the internal `prevBellReflection` storage) but the voice loop has a SECOND single-sample latch via `prevBoreMinus` in `ReedWindVoice` (lines 516, 542). The reed reads `p_bore_minus` from the previous iteration, so the actual round-trip delay = `4*halfDelay + 2 + bellPD + viscPD` while the code compensated for `4*halfDelay + 1 + bellPD + viscPD`. This made every note flat by a `D/(D+1)` ratio: ~17 cents at A4, ~33 cents at A5, ~67 cents at A6, >semitone at C8. Fix: change `compensatedDelay = totalDelay - viscPD - bellPD - 1.0f` to `- 2.0f` in `BoreWaveguide::setFrequency()` to compensate both storage samples (one inside the bore, one in the external feedback latch).

## [1.0.10] - 2026-04-11

### Fixed

- **No sound / silent output on default patch** -- `toneHoleCutoff` parameter defaulted to 1500 Hz instead of 8000 Hz, which opened 3 of 4 tone holes fully (scatter=-0.165 each) and 1 partially (scatter=-0.058). Each open tone hole junction radiates ~16.5% of the sum of forward and backward bore wave energy. With 4 active scattering junctions, the bore lost ~70% of its energy per round trip -- far exceeding the reed model's ability to sustain self-oscillation (reed gain ~1-3% per round trip). Fix: changed default `toneHoleCutoff` from 1500 Hz to 8000 Hz (all holes closed). Root cause: the toneHoleCutoff parameter controls progressive tone hole opening from bell-end first; at 1500 Hz (`cutoff_norm=0.167`), holes 1-3 were fully open (`opening=1.0`) and hole 4 was 33% open.

## [1.0.9] - 2026-04-09

### Fixed

- **Some notes silent, others produce glitchy high-pitched clipping tone** -- bore waveguide delay compensation computed filter group delays at DC instead of at the playing frequency. The DC formula (`sr / 2π*fc`) overestimates the viscothermal filter's group delay by up to 20x at high frequencies (e.g., 22.9 samples at DC vs 1.4 samples at 2kHz for a narrow bore). Combined with the bell allpass being hardcoded at 0.5 samples (actual: 5-30 samples depending on frequency), the `compensatedDelay` could go negative for many note/parameter combinations. When negative, all 5 bore segments clamped to the 2-sample minimum, producing a fixed ~4.4kHz parasitic tone regardless of MIDI note — or preventing self-oscillation entirely (silence). Three fixes:
  1. **Frequency-dependent viscothermal group delay**: replaced DC approximation with exact one-pole formula `GD(f) = p*(cos(ω)-p) / (1-2p*cos(ω)+p²)` evaluated at the target frequency. Stored filter pole coefficient from `updateParams()` for use in `setFrequency()`.
  2. **Frequency-dependent bell allpass group delay**: replaced static `bellGD = 0.5` with exact first-order allpass formula `GD(f) = (1-a²) / (1+a²-2a*cos(ω))`. Stored allpass coefficient similarly.
  3. **Safety clamp on compensatedDelay**: added `std::max(4.0f, compensatedDelay)` before segment division, matching O-Wind/O-Bowed pattern. Prevents negative delays from reaching Thiran interpolation. Reduced per-segment minimum from 2.0 to 1.0 for better high-frequency resolution.

## [1.0.8] - 2026-04-08

### Fixed

- **Voices not clearing after note-off (4-28s delay)** -- bore waveguide energy decayed too slowly for timely voice cleanup. With `feedbackGain=1.0` and viscothermal `g=0.995` (0.5% loss/round-trip), the bore ring-down took ~4s at 440Hz and ~28s at C2 (65Hz). Voices stayed allocated the entire time, eating polyphony and wasting CPU. Two fixes:
  1. **Post-release bore damping**: once breath envelope reaches Off state, apply exponential damping (~50ms time constant) to the bore feedback path. This drains bore energy in ~500ms regardless of pitch, while preserving the natural 150ms breath release tail.
  2. **Energy estimate tracks bore wave directly**: changed `energyEstimate` from tracking `|lastRadiatedOutput|` (highpass-filtered at ~3400Hz) to `|seg_bwd[0]|` (full-spectrum backward wave at reed). The radiation highpass severely underreported bore energy for low notes where most energy is below the cutoff. Energy estimate now reflects actual bore content.

## [1.0.7] - 2026-04-08

### Fixed

- **Continuous tone at -12 dB after note-off** -- reed model self-excited at zero mouth pressure due to Bernoulli flow through the full rest opening (H_eff ≈ 0.54mm). With Z_c ≈ 1.08e6 and S_opening ≈ 5.4e-6 m², the reed junction reflection gain exceeded 1.0 for bore pressures below ~14 Pa, creating a negative resistance that sustained oscillation indefinitely. Root cause: `dp = -p_bore_minus` drives flow through the open reed channel even without breath, and `Z_c * u_reed` exceeds the incoming wave amplitude at low levels. Fix: gate the reed opening by mouth pressure (threshold = 1% of closure pressure) so the reed rests closed against the mouthpiece when breath is off, matching physical behavior. The bore now rings down naturally through viscothermal loss (~0.5%/round-trip).

## [1.0.6] - 2026-04-07

### Fixed

- **Silent output from voice DSP** -- four interacting bugs prevented the reed model from producing audible sound:
  1. **Reed force unit mismatch**: `dp * A_reed` used total force (N) but stiffness/damping/mass params are per-unit-area. Removed `A_reed` multiplier so pressure (Pa) drives the reed directly.
  2. **Reed force sign inversion**: `+dp` opened the reed under pressure (wrong). Changed to `-dp` so positive mouth pressure closes the reed, enabling negative-resistance self-oscillation.
  3. **Numerical instability**: explicit Euler integration diverged because damping rate (~270 kHz) >> sample rate (~88 kHz). Replaced with semi-implicit Euler (implicit damping) for unconditional stability.
  4. **Startup deadlock**: hard reed closure (`S_opening = max(x+H, 0)`) gave zero flow when closed, preventing bore excitation. Added 0.5% soft minimum opening for startup leakage.
- **Mouth pressure overdriving reed**: fixed 12000 Pa scaling (3x the reed's closure pressure) which permanently overblew the reed. Now scales to `reedModel.getClosurePressure()` so the reed operates in the self-oscillation regime at any parameter setting.
- **Output normalization**: removed impedance-based normalization (`1/2.67e6`) that crushed signal by ~5000x. Replaced with `1/500` matching O-Wind/O-Bowed approach.
- **Radiation filter killing fundamental**: output was taken from highpass-filtered bore radiation (3400 Hz cutoff), attenuating the fundamental by ~22 dB. Now uses bore pressure at reed (full spectrum), consistent with other physical model plugins.
- **Turbulence seeding**: added 2% breath-proportional noise to seed bore resonance during reed closure.

## [1.0.5] - 2026-04-07

### Fixed

- **Bore waveguide self-oscillation** -- removed `feedbackGain` compensation from `BoreWaveguide` that was introduced in v1.0.4. The formula `1 / max(0.5, viscGain * 0.98)` yielded ~1.026 feedback gain, giving a round-trip gain of ~1.02 (>1.0). This caused the bore to self-excite after any note, producing a continuous high-pitched tone at ~-12 dB that never decayed. The bell allpass filter has unity gain (no energy loss to compensate for), and the viscothermal filter's 0.5% loss is correct physical damping. Root cause: v1.0.4 feedbackGain overcompensation.

## [1.0.4] - 2026-04-06

### Improved

- **Bore feedback gain compensation** -- added `feedbackGain` to `BoreWaveguide` that compensates for cumulative viscothermal filter and bell reflection losses. Computed as `1 / max(0.5, viscGain * 0.98)` clamped to 2.0x, applied to the backward-traveling wave returning to the reed. Prevents energy decay from damping sustained tones, similar to O-Wind's mechanism.

## [1.0.3] - 2026-04-06

### Fixed

- **Mouthpiece chamber damping** -- increased Helmholtz resonator damping from 0.001 to 0.05, bringing Q from ~164 down to ~3. The original Q~164 produced an unrealistic 4.6 kHz spike that colored all patches using the chamber. New damping models realistic mouthpiece cavity losses.
- **Mouthpiece chamber bypassed by default** -- changed `mouthpieceVol` parameter default from 0.3 to 0.0 so the chamber is off unless explicitly enabled. All 24 factory presets updated to 0.0.

## [1.0.2] - 2026-04-06

### Fixed

- **Tone hole energy conservation** — scatter coefficient formula changed from `-holeStrength / (1 + holeStrength)` to `-2*holeStrength / (2 + holeStrength)` (normalized Kelly-Lochbaum). The old formula destroyed ~24% of wave energy at each three-port junction. Applies to all 4 tone holes and the register hole.

## [1.0.1] - 2026-04-06

### Fixed

- **Bell radiation output model** — replaced allpass-difference output tap (`th4_fwd + p_reflected`) with direct forward-wave tap through a first-order highpass radiation filter. The allpass difference cancelled ~99.6% of fundamental energy at 440 Hz. New model uses `radiationFilter.processSample(th4_fwd)` matching O-Wind's radiation approach. Bell allpass retained for reflection path only.

## [1.0.0] - 2026-04-06

Initial release of O-Reed -- physical modeling reed wind instrument synthesizer.

### Features

- **Physical Modeling Engine** -- Guillemain-style reed ODE with symplectic Euler integration, Bernoulli flow model with Psi confinement (single-to-double reed), mass-spring-damper reed dynamics
- **Conical Bore Waveguide** -- Strategy C dual delay-line bore with Thiran allpass interpolation, viscothermal loss modeling, bell radiation filter, scale-dependent smoothing
- **Breath Envelope** -- Attack/sustain/release with velocity-scaled chiff overshoot, configurable air noise mix
- **Mouthpiece Chamber** -- Helmholtz resonance simulation for pitch correction and spectral coloring
- **Tone Hole Model** -- Lattice lowpass filter simulating open tone holes, skewed frequency control (200-8000 Hz)
- **Expression System** -- Vibrato (lip/breath/throat sources), growl (vocal fold coupling), flutter tongue, subtone mode
- **Impossible Physics** -- Infinite sustain, reverse bore, dual bore (parallel waveguide drone), cross-modulation feedback path
- **Dual Bore Drone** -- Second parallel waveguide with +/-2400 cent pitch offset for arghul/launeddas/mijwiz drone effects
- **Legato Engine** -- Portamento with configurable glide time, voice stealing with energy-based cleanup
- **Oversampling** -- 2x (default) and 4x modes with JUCE dsp::Oversampling
- **Microtonal Tuning** -- Scala/TUN file support, MTS-ESP client, 12-TET, configurable reference pitch (220-880 Hz) via scala-tuning-engine module
- **MPE Support** -- Per-note pressure, slide, and glide via MPESynthesiser (16 voices)
- **35 Parameters** across 8 categories: Primary, Secondary, Advanced, Expressive, Impossible Physics, Tuning, Voice Config, Output
- **WebView UI** -- 3-tab layout (Instrument, Expression, Advanced) with collapsible sections, XY pad, tuning panel, 28 slider knobs, 6 comboboxes, 1 toggle
- **24 Factory Presets**:
  - Western (9): Bb Clarinet, Bass Clarinet, Alto Sax, Tenor Sax, Soprano Sax, Baritone Sax, Oboe, English Horn, Bassoon
  - Non-Western (9): Duduk, Shehnai, Suona, Hichiriki, Zurna, Piri, Arghul, Launeddas, Mijwiz
  - Sound Design (6): Glass Reed, Metal Wind, Impossible Bore, Breath Drone, Giant Clarinet, Micro Reed
- **Preset System** -- OuariconPresetManager with factory/user presets, save/load, navigation, FileChooser dialog

### Validation

- pluginval level 10 PASS (VST3 + AU)
- auval PASS (aumu ORed OuDv)
- Zero build errors, zero warnings (excluding JUCE/module upstream)

### Formats

- VST3
- AU (Audio Unit)
- Standalone
