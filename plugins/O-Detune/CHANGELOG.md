# O-Detune Changelog

## [1.11.0] - 2026-12-22

**Controls that did nothing now work, and Wobble Depth is in real cents. Existing sessions and presets will sound different; see Changed.**

### Fixed

- Pre-Delay and Feedback respond when moved, and load with a session. The section ran only once its smoothed value was above a threshold, but only the section itself advanced that value, so from 0 it stayed off until the host prepared the plugin a second time. Cassette Lo-Fi, Hybrid Wobble Unison and Supersaw Synth now play their stored 3 / 8 / 5 ms and 15 / 20 / 10 % feedback.
- Feedback does nothing at 0 ms Pre-Delay, as its tooltip says. Once the section ran, it used to give a 50 ms echo and delay the signal by the same amount.
- Width and Mono Safe respond after Width has settled at 100 %. Same cause. At 32 and 64-sample buffers this also held Hybrid Wobble Unison and Supersaw Synth at 100 % instead of 130 / 150 %.
- Wobble Shape "Random" picks a new value each cycle and glides to it, so it follows Rate. It was per-sample noise smoothed almost to nothing: 1.8 cents RMS at depth 50 at any rate, now about 14.
- Factory presets load the Rate and Focus values their source files specify. The stored values had the knob skew inverted: 70s Tape Wobble loaded 0.10 Hz and a 1.6 kHz Focus High instead of 1.5 Hz and 15 kHz.

### Changed

- Wobble Depth is the pitch deviation in cents at any Rate (sine and triangle, before Era scaling). It was right only near 3 Hz: at depth 100 a sine gave 3 cents at 0.1 Hz and about 360 at 10 Hz. The swing is capped by the 50 ms centre delay, so 100 cents falls short below about 0.2 Hz. **Saved sessions:** sine wobble below 3.2 Hz gets deeper and above it shallower (new = old x 3.2 / Rate; triangle 5 / Rate).
- Unison is louder by 4.5 dB (2 voices) to 7.2 dB (7 voices), so Blend no longer drops the level as far: on noise Unison sits 1.5 to 4 dB below Wobble instead of 6 to 11 dB. On a 55 Hz bass, 7 voices reach +3 dB.
- Rate, Depth, Era and Shape moves glide over 50 to 100 ms, since the delay swing now depends on Rate.

### Compatibility

- No parameter ID, range or state format changed.
- User presets saved from a factory preset keep the Rate and Focus they were saved with (for example 0.11 Hz). They are not rewritten. With the Depth change they now wobble at their full depth at that slow rate; reload the factory preset or raise Rate to about 2 Hz to get the corrected version.

### Testing

- New `O-Detune-behaviour-gate` (`tests/behaviour-gate`, `-DOUARICON_BUILD_TESTS=ON`): Pre-Delay, Feedback and wobble cents at 44.1, 48, 88.2, 96 and 192 kHz; Width and Mono Safe; Random; Unison level; preset values; 0 allocations with every changed control moving each block; click checks on Rate, Shape and Pre-Delay steps; random settings with a 0 BPM host. All pass; 61 checks fail on 1.10.4.
- `O-Detune-rt-gate`: all pass.

## [1.10.4] - 2026-12-11

**New dials. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- All 9 dials are now the suite's fluted dial from the shared fluted-dial module 1.2.0: fluted rim, smooth cap, ink index line, printed dot scale with larger dots at minimum, centre and maximum. The rim and cap stay still; only the index turns. It replaces the vine value arcs.
- Every dial draws at its full click area (52 px, Blend and Mix 64 px, Pre-Delay and Feedback 44 px); the printed scales clear everything around them.
- Blend keeps the 64 px size of Mix and leaves out the centre (top) dot of its scale, which would sit on the Blend caption.
- The engine dim now fades the whole dial in the receding engine panel (0.22 to 1.0 across Blend, as the arcs did); captions stay at full ink.
- Captions, readouts and click areas do not move.

### Testing

- check-ui-labels 130 PASS (unchanged from 1.10.3); ui_tip_render_check 532 passed (unchanged); check-i18n --strict-v2 passes.
- Renders at the shipping frame (600 x 480), 1x and 4x, in en / fr / zh-Hans, at rest and in all 4 gate states: every box outside the dials moves 0 px; the closest dot sits 2.4 px from the Blend caption (Blend, upper dots).
- Drag, double-click value entry (readout and dial), Alt-click and the wheel on Blend, Rate and Feedback give the same values as 1.10.3; host values put the index at -135 / -67.5 / +135 deg for 0 / 0.25 / 1; no dot moves on hover or press.

## [1.10.3] - 2026-11-25

Real-time safety and stability for the Focus filters. No parameter, range, preset or state change. At 44.1 kHz and above the output is bit-identical to 1.10.2.

### Fixed

- **Below about 40.8 kHz, the default Focus High setting blew up the output.** `focus_high` runs to an absolute 20 kHz and went into `makeLowPass` unchecked. At a 22.05 k, 32 k or 38 k rate that corner is past Nyquist, where JUCE's bilinear-transform low-pass puts both poles outside the unit circle. At the default 20 kHz setting the wet signal ran to `inf` within a fraction of a second. JUCE's `jassert` for this case is compiled out of Release builds, and pluginval only runs 44.1, 48 and 96 kHz, so neither caught it. Both Focus corners are now clamped to `0.49 × sampleRate` before the coefficients are built, and the clamped corner is the one cached. Any corner strictly below Nyquist is stable. The ceiling is 0.49 rather than 0.45 so that 20 kHz still passes untouched at 44.1 kHz (ceiling 21.6 kHz), which keeps every rate of 44.1 kHz or more bit-identical.

- **Focus filter coefficient updates allocated on the audio thread.** Moving Focus Low or Focus High (by hand or by automation) ran `IIR::Coefficients::makeHighPass/makeLowPass` in `processBlock`, which heap-allocates a ref-counted `Coefficients` object on every update. The four filters were also default-constructed, which makes them first-order. The first biquad assignment changed their order, and `IIR::Filter::check()` then re-ran `reset()` → `HeapBlock::malloc` on the audio thread.
  - `prepareToPlay` now seeds second-order coefficients **before** `prepare()`, so the filter state is sized for a biquad and the order never changes. The seed is never heard: the cached cutoffs are still invalidated, so the first block recomputes them.
  - `processBlock` computes coefficients with `IIR::ArrayCoefficients<float>::make*`. That returns a `std::array`, which is normalised into the existing coefficient storage without allocating. The formulas are the same, so the output is bit-identical.

### Testing

- New `O-Detune-rt-gate` (`tests/rt-gate`, built with `-DOUARICON_BUILD_TESTS=ON`, macOS). It counts allocations with the libmalloc `malloc_logger` hook. Control: the v1.10.2 pattern MUST allocate. The v1.10.3 pattern makes 0 allocations and is bit-identical to v1.10.2 on the same noise and cutoff moves. The real `processBlock`, with both Focus cutoffs moved every block at 44.1 k and 96 k, makes 0 allocations.
- `[nyq]`: the real processor at 22.05 k, 32 k and 38 k, with Focus High at 20 kHz, blend 0 (the wobble path, which has no `tanh` to hide a blow-up) and mix 100 %, gives a peak |out| of 0.30. Processor-level control: the same driver linked against a copy of `PluginProcessor.cpp` without the two clamp lines gave `inf` at all three rates. Filter-level control `[nyq-ctl]`: an unclamped 20 kHz low-pass at 32 kHz diverges.
- Also fixed: a stale comment in `js/i18n.js` cited old `PluginProcessor.cpp`, `PluginEditor.cpp` and `index.html` line numbers and said the coefficients were rewritten "every block". It now names the symbols instead.

## [1.10.2] - 2026-10-26

Windows WebView2 hardening (ui-hardening-phase0). No DSP, parameter, preset or state change; macOS behaviour and look unchanged.

### Fixed

- **Windows: the WebView2 user-data folder moved out of bare `%TEMP%`** to `%APPDATA%\Ouaricon\WebView2\O-Detune`, created before the editor opens. `%TEMP%` is wiped by cleaners and can be locked by other processes, and the folder was shared by every plugin using it.
- **Windows: when WebView2 cannot start** (runtime missing, data folder unusable) the editor now shows a native "needs Microsoft Edge WebView2" notice with a download link, instead of JUCE's silent fallback to the legacy IE control (a "page not found" window). The effect keeps working and host automation still reaches every parameter. Same convention as O-simpleSubtractive v1.7.4.

## [1.10.1] — 2026-10-19

### Changed

- **Double-click a dial to type a value** — Enter or click away applies, Esc cancels. **Alt/Option-click resets** a control to its default (neither gesture did anything before). With Tempo Sync on, Rate takes a division name (`1/16T`, `2 bars`, or just `8`).
- The Alt-click default comes from the plugin itself through a new `getParameterDefaults` native function, so it always matches the parameter's real default.

## [1.10.0] - 2026-09-27

The UI pass from the suite design review (quick task 260924-nho), R4 + R5:
WCAG AA text on a ground that can be checked, and the bundled serif. MINOR: no
parameter, range, type or state format changed, and no audio path was touched.

### Changed

- **The ground is now knowable.** `#app` carried `paper1.jpg` with **no**
  `background-color`, over a `#1a1410` body. Two consequences, both fixed:
  every contrast census composited the page over near-black and called 100% of
  it a failure, and — the real defect — a 9 px caption's actual ground was
  whichever part of the texture it landed on. `paper1.jpg` is not `#F5E6D3`: it
  renders as a mid ochre (median `#C09962`) with blotches down to `#3B100A`. A
  pixel probe of the shipped page read **105/105 text nodes below AA, worst
  1.00:1**. `#app` now carries `--paper` with the texture over it under a
  graded wash, and every tint a caption sits on is spelled **opaque**, as its
  old `rgba()` pre-composited over `--paper`.

- **The wash is graded, not flat** — 0.72 across the header band, relaxing to
  0.52 below it. The page's darkest blotch and its only unplated text are the
  same place (the top-left corner, under the logo), and a flat wash strong
  enough for that corner would have scrubbed the grain off the whole page. The
  body therefore keeps **more** visible texture than a flat fix would have left.

- **AA text colours** from `ouaricon-naturalist-001`: `--text-secondary`
  `#8b7355` (3.66:1) and `--text-muted` `#a08870` (2.74:1) are now aliases of
  `--ink-soft` `#5C4033` (7.67:1) and `--ink` `#3C2F2F` (10.45:1). The palette
  originals stay underneath for borders, arcs and decoration. `--accent-green`
  `#5a7a6a` was 3.87:1 as text, so the logo's DETUNE, the active preset row and
  the tooltip heading take `--leaf-text` `#245046`; cream on an engaged fill
  takes `--leaf-fill` `#4a6a5a` (4.90:1) in place of `--accent-green` (3.87:1).

- **The blend dim no longer fades text.** `updatePanelOpacity()` set `opacity`
  on each engine panel, which faded its captions along with its arcs: at the
  default blend of 0.5 both panels sat at 0.675, putting every caption in
  **both** panels at 3.47:1, and a blend pushed fully to one side took the far
  panel's captions to 1.79:1 — while its knobs stayed live, draggable and
  automatable. A dimmed control that still responds is not a disabled control,
  so WCAG's disabled-control exemption does not cover it. `--engine-dim` now
  drives the vine arcs (0.22 → 1.00, a wider swing than the old 0.35 → 1.00),
  the hairline and the plate tint; the ink does not move.

- **The mono-safe slider's caption stays readable when the slider is
  inactive.** The 0.4 opacity moved from the container to the slider itself,
  and `Width: 0%` — the line that explains *why* the control stopped
  responding — takes `--ink-muted` `#7A654B` (4.52:1) instead of reading
  1.95:1. WCAG 1.4.3 would have exempted it; it is the one line a user looking
  for the setting most needs.

- **Opacity dropped from two nodes that own text** — `.version-label` (1.00:1
  on the stain under the bottom-right corner) and `.gear-btn` (2.9:1). Opacity
  on a text node is a contrast change; the gear's idle and hover plates carry
  the affordance instead.

- **`#botanical-overlay` stays at 0.32.** It read *through* the translucent
  panels in 1.9.0 and darkened the captions over it; now that every plate is
  opaque it shows only in the surrounds. Verified by the pixel probe, not
  assumed.

### Added

- **Bundled EB Garamond** (R5) — `modules/ui/eb-garamond` direct-embedded: four
  `SOURCES` in the UI binary-data target and four `getResource` branches.
  `--font-serif` replaces 10 hand-spelled Georgia stacks. The `.slider`'s
  deliberate Arial stack is left alone. The module's Times-matched vertical
  metrics plus this page's existing unitless line-height pins held every width
  pin: `check-ui-labels` reports the same 129 PASS / 0 FAIL as before the swap.

- **`--paper-rgb`, `--walnut-rgb` and `--select-caret` tokens**, so the washes
  are `rgba(var(--x-rgb), a)` and the dropdown caret's `data:` URI — which
  cannot read a custom property — is the one place a colour literal may stand
  outside `:root`.

### Fixed

- **The version label read `v1.7.1` on a 1.9.0 build.** It now reads `v1.10.0`.

### Testing

- `measure-ui.js --contrast`, en/fr/zh-Hans: **120 findings → 0**; below AA
  40/40 per language (100%) → **0/40**; median 1.29 → **7.45**, min 1.01 →
  **4.52**; 0 under the 9 px floor before and after; nodes over a
  background-image 37 → 4.
- **Real-ground pixel probe** (the census flags a background-image but does not
  sample it), 3 languages × 3 states, worst pixel per glyph run with text
  hidden and transitions frozen: **105/105 below AA → 0/105**; worst 1.00 →
  **4.52**, median 1.50 → **7.45**.
- `check-ui-labels.js` **129 PASS / 0 FAIL** before and after (en/fr/zh-Hans).
- `check-i18n.js`, `i18n-fr-lint.js`, `i18n-zh-lint.js` clean;
  `ui_tip_render_check.js` 532 passed.
- Resolved face confirmed per node by CDP `CSS.getPlatformFontsForNode`, not by
  the declared stack: EB Garamond on the logo, panel labels, knob labels and
  readouts, preset name, version label and dropdown. No non-200 responses.

### Not done

- **R7 keyboard/ARIA on the knobs is still open.** Only knob *presentation*
  (arc `stroke-opacity`) was touched here, not the pointer/interaction code, so
  the O-ReverseDelay port was not triggered. Same call as O-SimpleReverb
  v1.10.0 and O-DigiDelay v1.7.0.

## [1.9.0] - 2026-09-05

Simplified Chinese joins English and French (task 260905-rwh, Stage 4 wave 4c —
O-Detune is the wave's tracer). MINOR: a third language, a repaired render gate
and nine geometry pins. No parameter, range, type or state format changed, and
no audio path was touched.

**This download ships six versions.** The last published release was 1.5.4
(2026-08-02); 1.6.0 through 1.9.0 were never tagged and are released together
here. In order:

- **1.6.0** — the whole page speaks French, not just a tooltip: 22 keyed
  elements and 8 keyed accessible names on the repo's canonical i18n runtime.
- **1.7.0** — hover-help on every control the page has: 18 tooltips (16
  parameters plus the gear and the language selector), English and French.
- **1.7.1** — 26 French entries revised against the suite glossary and lint.
- **1.8.0** — a hover-help switch in the settings popover, gating the tooltip
  renderer and persisted under `odet.tipsEnabled`.
- **1.8.1** — the French rendering of that surface became `Infobulles`, with
  every dependent sentence re-agreed to feminine plural.
- **1.9.0** — Simplified Chinese, detailed below.

### Added

- **`zh-Hans` on every one of the 71 emitter rows** — 19 `I18N` entries (title
  and body) and 33 `LABELS` entries. Authored at `reviewed: 'mt'`, committed
  there, and promoted to **`reviewed: 'bt'`** only after an independent blind
  reverse read. `'native'` stays open on every row: this project has no native
  Chinese reader, and `i18n-zh-lint` rule R1 prints that quality level on every
  run rather than leaving it to a reader's memory.
- **The endonym `简体中文`** beside `English` and `Français`, written as numeric
  character references to match this file's existing convention for `Français`.
- **A three-way `languageCode` / `languageIndex` codec** in `PluginProcessor.h`.
  Anything that is neither `fr` nor `zh-Hans` degrades to English, so a
  hand-edited session cannot store an unvalidated value. **No Chinese character
  appears anywhere under `Source/`** — the C++ carries only the ASCII code.

### Changed

- **Two hover-help bodies lost an enumeration, in English and French alike.**
  The gear body asserted the settings popover held nothing besides the language
  row, which stopped being true when v1.8.0 added the hover-help switch — and
  `check-i18n` assertion [16] *requires* that switch, which is exactly what made
  the sentence false. The language body named the selector's options in full,
  true for as long as the selector held two entries. Both are **deletions**, not
  extensions: a body that counts a panel's controls has to be re-edited every
  time the panel grows, in every language, and it is that edit that gets
  forgotten. The Chinese was authored from the corrected English, after a
  re-read — no tool in this repo compares a `zh` body against its own `en`.
- **`tests/ui_tip_render_check.js` derives its language list at BOTH of its two
  language sites.** A gate has an assertion site and a *walk* site and they are
  separate code. This file's walk was a three-element array written by hand —
  the form no repo-wide census can see, because there is no name to grep for.
  Both now read the table's own `LANGUAGES` export, guarded so that a list that
  goes empty makes the gate **exit non-zero** rather than sweep zero languages
  and report a clean sheet. The guard was fired against the walk, not assumed.
- **Assertion `[5]` asserts a difference where it used to assert a direction.**
  It required the non-English pass to be strictly *taller*, which held while the
  only other language wrapped to more lines against the 240 px cap. Chinese does
  the opposite — the `zh` arm shrank 13 of 14 tips — so the old form would have
  hard-failed a page on which nothing was wrong. What the assertion is for is
  catching a pass that measured English twice; movement is the property that
  tests, not direction. Evaluated per non-English language off the derived list.
- **All nine font stacks carry a CJK tail, placed BEFORE the trailing generic.**
  Chromium resolves a bare `serif` against the document's `lang`, so under
  `zh-Hans` the generic is already a Chinese face and a tail written after it is
  never consulted — and the page still looks right on macOS, which is what makes
  that mistake survive review. **No face had to be named**: Georgia is installed
  on the build machine (measured with `system_profiler SPFontsDataType`, 4
  family matches), so every stack was already Latin-safe.
- **The one node whose face no file declared.** The `#width` range input took its
  typeface from the UA stylesheet, not from anything the page declares, so no
  grep of any file in this repo could see it; a computed-style census found it.
  Repaired on `.slider` with **Arial first**, then the tail, so the Latin metrics
  of the English and French arms do not move.
- **Nine `line-height` pins.** `line-height: normal` is not a number — it is
  whatever the resolved face reports as its natural line box, and the resolved
  face changes with the document language. Every Han-carrying leaf grew 3–4 px
  and the growth cascaded to 89 moved non-label elements. Each pin is derived
  from that leaf's own measured English box (height minus padding minus border),
  unitless, never global; the five `line-height` declarations the page already
  carried were read for a specificity conflict first, and none of them targets a
  pinned selector.

### Verified

- `check-i18n` exit 0 with `LANGUAGES` reading three; `check-ui-labels` exit 0
  with **0 FAIL on the English, French and Chinese arms**; `i18n-zh-lint` 0
  findings and `BELOW SHIP BAR 0`; `i18n-fr-lint` exit 0 — French untouched.
- `measure-ui --mode box --report all` reads **0 on all four screens beside 45
  visible Han-bearing nodes, none of which resolves to a non-CJK face**. A zero
  from a Han-gated screen run before the table lands is not a zero at all, so
  every screen here was run afterwards and every zero is quoted with the
  non-empty count that makes it a measurement.
- Zero Han under `Source/**/*.{h,cpp}`, with a positive control fired on the
  same run against the UI table — a negative grep whose control was never run is
  not evidence.
- The blind reverse read ran twice, against **two different models**, each from
  a fresh session outside the repo with no tool access and repo access forbidden
  in the prompt, on separately salted batches. Round one caught two bodies whose
  Chinese was ambiguous on the page and both were re-authored; round two,
  independently, read both corrections back as the English says them.
- `auval -v` AU VALIDATION SUCCEEDED, triple read off `auval -a`.

## [1.8.1] - 2026-09-03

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


## [1.8.0] - 2026-09-03

A switch for the hover help. The tooltip layer this plugin already had could
not be turned off; twenty of the suite's forty-three plugins already carried
that switch and twenty-three did not. This closes one of the twenty-three.

### Added

- **A hover-help switch in the settings popover.** `#tips-toggle`, a second
  `.settings-row` under the language selector, on the newer `#tips-toggle` /
  `label.hoverHelp` convention rather than the older `#help-toggle` spelling.
  It gates the tooltip renderer's own `show()` — a delegated renderer has no
  bindings to unbind — and persists under the localStorage key
  `odet.tipsEnabled`.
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

- **The second row costs nothing.** With the popover forced open it occupies **y 386..448, 176 x 62 px — byte-identical in English and French** — inside a 600 x 480 frame. The switch face grows from **42.00 px to 43.61 px** for *Marche*, which is the min-width floor doing exactly what it is for: the growth goes LEFTWARD into the panel's own slack, the button's right edge does not move, and `check-ui-labels` [7] reports 0 non-label elements displaced.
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


## [1.7.1] - 2026-08-31

French copy revised. Stage N of the repo-wide i18n rollout.

### Changed

- **26 French entries revised** against the suite glossary and lint: ten
  terminology fixes in a caption or tooltip title, twenty typographic (straight
  apostrophes to `’`, no-break spaces before `%`, `:` and `;`, and between a
  number and its unit), two agreement fixes and four where the French had
  drifted from what the English says. The visible ones: **SAUVER → ENREG**,
  **AMPLEUR → PROFONDEUR**, **RETOUR → RÉINJ.** (*retour* is a monitor send in
  French, not delay feedback), **PRÉ-DLY → PRÉ-DÉL.**, and the blend caption
  **MÉLANGE → FONDU**. The preset button's accessible name is now *Enregistrer
  les réglages actuels*, which is also what makes the shortened ENREG caption a
  substring of its own accessible name (WCAG 2.5.3 label-in-name).
- **One French sentence said the wrong thing.** The Blend tooltip opened
  *"Fond enchaîné"* — a background, not a crossfade; it now reads *"Fondu
  enchaîné"*. Three smaller corrections went with it: the Sync body called the
  host transport *le défilement*, the Width body said *dose* where the control
  scales a level, and the Random body named the modulation amount *amplitude*
  where the knob beside it is captioned *Profondeur*.
- **`<html lang>` now follows the language selector** (canon change, all
  plugins), so assistive technology reads the page in the language it is
  displayed in.

Every French entry is still flagged `reviewed: false`: this was a second
machine reading against a glossary and a lint, not a native speaker's.

## [1.7.0] - 2026-08-30

### Added

- **Hover-help, in English and French, on every control the page has.** Eighteen
  tooltips — sixteen parameters plus the gear and the language selector — each
  with a title, a body saying what the control does and when to reach for it,
  and a closing range in the unit the readout actually shows. Every French body
  is a machine draft flagged `reviewed: false`; no native speaker has read one.
- **A renderer to paint them, because the canon does not.** `applyI18n()` writes
  `data-tip-title` and `data-tip` ATTRIBUTES onto the bound anchors and stops
  there; v1.6.0 had no tooltip surface, no tooltip CSS and no hover handler, so
  eighteen bound bodies with no other change would have shipped eighteen
  invisible strings past three green gates. `index.html` now carries a
  `#tooltip` surface, a `.tooltip` rule in this page's own paper-and-walnut
  vocabulary, and a delegated `setupTooltips()` ported from O-simpleFM: it
  follows the cursor, flips to the other side of it and then clamps on all four
  edges at 8 px, and it is called after `initI18n()` inside the same try/catch.
- **A focus latch, so a mouse click cannot park a tip on screen.** A click on a
  `<button>` focuses it, and an unconditional `focusin` rule re-opens the tip
  that `pointerdown` has just hidden. Here that put the gear's own tip square on
  the language selector the click had opened — **5624 px² of overlap**, measured
  by removing the latch and re-running the gate. `:focus-visible` is
  deliberately not the discriminator: Chromium reports it false for a
  programmatic `.focus()` after a click, so a gate driving focus directly would
  measure "no tip" and record that as correct.
- **`tests/ui_tip_render_check.js` — the only gate in this repo that can see a
  rendered tooltip on this page.** 393 assertions: every binding resolves, every
  anchor shows a tip with non-empty text, the rendered title and body are
  byte-equal to the table in both languages, and the tip rectangle stays inside
  600 × 480 at every anchor. It drives `en → fr → en` across four states, plants
  a 3200-character body and confirms the viewport assertion reports the
  overflow, and asserts both halves of the focus latch separately.

### Changed

- Version 1.6.0 → 1.7.0. No parameter IDs, ranges, types or DSP behaviour
  changed; no label, caption or accessible name changed.

### Notes

- **Two parameters are host-reachable and not page-reachable.** `focus_low`
  (20–500 Hz) and `focus_high` (1–20 kHz) are automatable, are implemented in
  the DSP, are relayed to the WebView and are even given slider states and
  formatters by the page — but they have no element. They therefore get no
  tooltip, because a body with nothing to bind to fails the gate and adding two
  controls to a 600 × 480 frame is a feature change, not a localization.
  Reported, not fixed.
- **The Width tooltip cannot be opened with a pointer while Mono-Safe is on.**
  Mono-Safe defaults on and puts `.disabled` on `.slider-container`, which has
  been `pointer-events: none` since v1.5.4. The keyboard still reaches it —
  focus is unaffected by `pointer-events` — so the tip is half-reachable rather
  than dead. Making a disabled control hoverable is a UX decision, not a
  localization, so nothing was changed.
- **Option words stay English inside a French body where they are visible on the
  page.** `Sine`, `Triangle`, `Random`, `Linear`, `Exp`, `60s`/`70s`/`80s` and
  the voice-count digits are `AudioParameterChoice` options, exempt under D-01
  arm 1, and read English in both languages — so a French body naming "Sinus"
  would point at a word that is not on screen. Where the option string appears
  nowhere on the page (the two toggles render as a switch with no text), the
  range is ordinary prose and is localized.
- French bodies take French convention — decimal comma, a space before `%` —
  while the value readouts keep their point, because D-03 exempts the readout
  node and that has not moved.

## [1.6.0] - 2026-08-28

### Added

- **The whole page speaks French, not just a tooltip.** 22 keyed elements and 8
  keyed accessible names in a new `Source/ui/public/js/i18n.js`, driven by the
  repo's canonical i18n runtime (canon v2, byte-compared against
  `scripts/i18n-canon.js`). Every French string is a machine draft flagged
  `reviewed: false` — no native speaker has read them yet.
- **A settings popover, bottom-left, carrying the language selector.** Styled in
  this plugin's own naturalist vocabulary and positioned absolutely inside
  `#app`, so it contributes nothing to any flow box. It opens upwards; the gear
  is 6 px from the bottom of a 480 px frame.
- **The language choice persists with the session.** `getUiLanguage` /
  `setUiLanguage` native functions and a non-parameter `uiLanguage` property on
  the APVTS state tree. It is deliberately NOT an `AudioParameterChoice`: it
  must not appear in a DAW automation lane, and a preset must not be able to
  change which language somebody reads their plugin in.

### Changed

- **Every native `title=` on the preset bar is deleted.** All five carried the
  only help their element had, so each text moved verbatim to `data-i18n-aria`
  and was then translated. A native title renders a second, untranslated OS
  tooltip; no new hover-help prose was authored — that is a later stage.
- **Five per-element layout pins, so French cannot move anything that is not a
  label.** The preset action buttons are pinned to 60 px, the engine knobs take
  their full grid cell, the Feedback and Mono-Safe captions are pinned to their
  English boxes, and the Width caption and its readout are spread rather than
  left-packed. Each was reverted alone and confirmed to re-break the geometry
  gate. The visible English cost: the preset bar reserves 32 px, and the Width
  readout moves to the right edge of the column it already sat in.

### Fixed

- The page's version label read `v1.5.4` and now reads `v1.6.0`, matching
  `CMakeLists.txt`.

No parameter IDs, ranges, types or DSP behaviour changed.

## [1.5.4] - 2026-08-02

### Fixed

- **Plugin bundle now reports its real version to hosts.** `juce_add_plugin` had no
  `VERSION` keyword, so every prior release shipped reporting 1.0.0 (AU version
  65536) regardless of the actual release number. `VERSION 1.5.4` is now declared
  in CMakeLists.txt.

### Changed

- Synced vendored preset-manager module to v1.0.5 (byte-identical to
  `modules/persistence/preset-manager`).
- Added AGPL-3.0 license notice headers to all Ouaricon-authored sources.

## [1.5.3] - 2026-07-01

Code-review follow-ups (see `.planning/REVIEW.md`). All changes preserve existing
audio behavior except WR-01, which activates a control that previously did nothing.

### Fixed

- **CR-01 (RT-safety): Focus filter no longer allocates on the audio thread.**
  `processBlock` called `IIR::Coefficients::makeHighPass/makeLowPass` — each a heap
  allocation — every block, unconditionally. Coefficients are now recomputed only
  when a Focus cutoff actually changes (cached `lastFocusLow`/`lastFocusHigh`),
  eliminating per-block allocation and wasted CPU when the Focus controls are static.
  Root cause: coefficient factories were called each block regardless of change.
- **WR-01: The "Randomization" (`random_amt`) knob now affects the audio.** It was
  read and target-smoothed but never applied to any DSP. It now scales per-voice
  unison humanization (LFO rate ±0.3 and modulation depth ±0.5 at full), layered on
  the selected distribution. At `random_amt = 0` the factors are 1.0, so existing
  presets/sessions are unchanged.
- **WR-03: Removed non-functional latency reporting.** `getLatencySamples()` was a
  non-virtual method in JUCE 8 (never called by the host) and `setLatencySamples()`
  was never invoked, so the host always saw 0. The ~50 ms wobble/unison delay is a
  wet-path effect (dry is undelayed), so no PDC latency should be reported; the dead
  override and `latencySamples` member were removed. Host behavior is unchanged (still 0).

### Changed

- **WR-02: Removed illusory parameter smoothing.** `smoothedWobbleRate`,
  `smoothedWobbleDepth`, `smoothedUnisonDetune`, `smoothedUnisonSpread`, and
  `smoothedRandomAmt` set targets every block but were never read — the DSP used the
  raw atomic values. They were dead code (no audible effect) and have been removed;
  the four smoothers actually consumed (blend, width, delay, feedback) are retained.
- **WR-04: Simplified `wobble_era`.** The `EraPreset` struct carried `darkness` and
  `drift` fields that were never applied — only the depth multiplier had any effect.
  Replaced with a plain depth-multiplier table and corrected the misleading comments;
  Era behavior is unchanged (per-decade wobble-depth scaling).

### Removed (dead code sweep)

- Unused `wobbleLFO` (`juce::dsp::Oscillator`) that was prepared but never processed
  (IN-01); unused members `feedbackStateL/R`, `randomRefreshCounter`, `noiseLastQuarter`
  and the corresponding `generateLFO` parameter (IN-02).

### Testing

- Rebuilt Release (VST3 + AU), reinstalled with dual-variant cache sweep, `auval` pass.
- Behavior-preservation verified by construction: all removed smoothers were unread,
  and every new humanization factor collapses to 1.0 at `random_amt = 0`.

## [1.5.2] - 2026-02-18

### Added

- **Licensing module integration** (compile-flag gated, off for local dev)
  - Optional OuariconLicense support behind `OUARICON_LICENSING_ENABLED` flag
  - License overlay hides WebView UI until activation when enabled
  - CMake flag `OUARICON_LICENSING=ON` enables licensing for release builds

## [1.5.1] - 2026-02-17

### Added

- **Version number displayed in UI** - Small "v1.5.1" label in bottom-right corner
  - Uses naturalist muted color at 60% opacity, 9px serif font
  - Non-interactive (pointer-events: none)

## [1.5.0] - 2026-02-07

### Added

- **Full preset system** using Ouaricon preset-manager module
  - Preset bar in header with prev/next navigation, save, and load buttons
  - Dropdown preset browser (click preset name to see all presets)
  - 6 factory presets: Default, 70s Tape Wobble, Cassette Lo-Fi, Hybrid Wobble Unison, Supersaw Synth, Thick Vocals
  - Save/load user presets via native file dialogs
  - Factory presets are read-only; user presets stored in ~/Library/O-Detune/Presets/User/
  - DAW session state now includes preset name (restored on project reload)

## [1.4.1] - 2026-02-03

### Fixed

- **Mono-safe toggle no longer causes noise**
  - Root cause: Division in side/mid ratio calculation amplified tiny floating-point noise when signal was near zero
  - Fix: Added noise floor check (-120 dB) to skip processing on silent signals
  - Ratio calculation now only happens when mid signal is above noise floor

## [1.4.0] - 2026-02-03

### Changed

- **UI streamlined - Advanced panel removed**
  - Pre-Delay and Feedback knobs moved to Output section (as smaller knobs)
  - Randomization knob now appears in Unison panel only when Distribution = "Random"
  - Advanced section completely removed for cleaner interface

- **Tempo Sync moved under Wobble Rate knob**
  - Sync toggle now directly below the Rate knob in Wobble panel
  - When Sync enabled, Rate display shows musical divisions (1/4, 1/8, 1/16, etc.) instead of Hz
  - Same tempo sync behavior as O-Tremolo

### Technical Notes

- Window height reduced from 520px to 480px
- Output row now uses 5-column grid layout
- New small knob size class (44px) for Pre-Delay and Feedback
- Musical divisions mapped from normalized rate value (0.0 = 4 bars, 1.0 = 1/32)

## [1.3.9] - 2026-02-03

### Removed

- **Character panel completely removed** (Drive, Color, Age parameters)
  - User-requested simplification of plugin interface
  - Removes 3 APVTS parameters: `drive`, `color`, `age`
  - Removes tube saturation, tone shaping, and tape hiss/drift processing
  - Reduces CPU usage by eliminating character DSP processing chain

### Technical Notes

- Removed from PluginProcessor.cpp: Character parameter definitions, `processDrive()` helper, color filter processing, age hiss/envelope follower, filter drift modulation
- Removed from PluginProcessor.h: `smoothedDrive`, `smoothedColor`, `smoothedAge`, `colorFilterL/R`, `filterDriftPhase`, `envelopeL/R`, `processDrive()` declaration
- Removed from PluginEditor: `driveRelay`, `colorRelay`, `ageRelay` and their attachments
- Removed from UI: Character panel HTML, CSS styles, JavaScript knob configs and formatters
- Parameter count reduced from 21 to 18

## [1.3.8] - 2026-02-03

### Fixed

- **Age hiss is now dynamic (envelope-following)** - No more constant hiss
  - Root cause: Hiss noise was generated at constant level based only on Age parameter value
  - The noise did not respond to input signal level, creating constant background hiss
  - Fix: Added envelope follower that tracks input signal amplitude
  - Hiss is now proportional to signal level (silent when no audio passes through)
  - Fast attack (~1ms) catches transients, slower release (~50ms) provides natural decay

### Technical Notes

- Added `envelopeL` and `envelopeR` state variables for per-channel envelope tracking
- Envelope follower uses asymmetric attack/release coefficients
- Envelope scaled by 3x for sensitivity, clamped to 1.0 max
- Hiss level = `ageMix * 0.05 * envScale` (was just `ageMix * 0.05`)

## [1.3.7] - 2026-02-03

### Fixed

- **Character panel (Drive, Color, Age) now has audible effect** (critical bug fix)
  - Root cause: Smoothed values for Color and Age were never advanced with `getNextValue()`
  - The parameter smoothing system requires calling `getNextValue()` per-sample to progress the ramp
  - Color and Age used `getCurrentValue()` for threshold checks but never advanced the smoothing state
  - Result: Parameters were stuck at their initial values and never responded to user adjustment
  - Fix: Restructured Color and Age processing to advance smoothed values per-sample
  - Both parameters now properly respond to knob/automation changes in real-time

### Technical Notes

- `SmoothedValue<float>` requires `getNextValue()` to be called to progress the interpolation
- `getCurrentValue()` only reads current state without advancing
- Color filter now updates coefficients per-sample (was per-block) for smoother automation
- Age hiss level now calculated per-sample for proper parameter tracking

## [1.3.6] - 2026-02-03

### Fixed

- **Restored wobble engine functionality** (was accidentally not working in v1.3.5)
  - Restored from v1.3.0 backup and carefully reapplied only unison changes
  - Wobble engine code is now identical to the working v1.3.0 version
  - Unison engine updated with new chorus algorithm (from v1.3.4/v1.3.5)

### Technical Notes

- Wobble engine unchanged from v1.3.0
- Unison engine uses per-voice sine LFO (from v1.3.4)
- Gain compensation: 1/N with always-on tanh() saturation (from v1.3.5)
- voiceRandomOffsets initialized in prepareToPlay for Random distribution

## [1.3.5] - 2026-02-03

### Fixed

- **Eliminated clipping on loud signals** (especially with Random distribution)
  - Root cause: `1/sqrt(N)` gain compensation wasn't enough when LFO phases aligned
  - Fix: Changed to `1/N` gain compensation (more conservative)
  - Added always-on `tanh()` soft saturation (not just above threshold)
  - This provides gentle compression that increases naturally with level

### Technical Notes

- Previous: `gainCompensation = 1/sqrt(N)`, conditional clipper above 0.9
- Now: `gainCompensation = 1/N`, always-on `tanh(s)` saturation
- `tanh(x)` is transparent at low levels, compresses smoothly at high levels

## [1.3.4] - 2026-02-03

### Changed

- **Complete rewrite of unison engine using classic chorus algorithm**
  - Previous approach (drift modulation with smoothing) still had click artifacts
  - New approach: Per-voice sine LFO modulating delay time (proven click-free design)
  - This is how classic chorus pedals work (Boss CE-1, Roland Dimension D, etc.)

### How It Works Now

- Each voice has a sine LFO at a slightly different rate
- LFO continuously modulates delay time (sine is always smooth)
- Detune parameter controls modulation depth (50 cents ≈ ±3ms sweep)
- Distribution affects LFO rate spread between voices:
  - Linear: Even rate spread
  - Exponential: Outer voices have more rate difference
  - Random: Uses stored random values to vary rates (no updates during playback)

### Technical Notes

- Base LFO rate: 0.5 Hz (2-second cycle)
- Max modulation depth: ±3ms around 50ms center
- Sine wave is continuous everywhere (no discontinuities at phase wrap)
- Random offsets now only affect LFO rate, not detune values directly

## [1.3.3] - 2026-02-03

### Fixed

- **Eliminated remaining clicks in unison engine** (especially with Random distribution)
  - Root cause: When detune values changed (random offset updates), driftRate could flip sign causing sudden direction reversal
  - Fix: Added dual-layer smoothing system
    1. Per-voice detune smoothing (α=0.0002, ~100ms time constant)
    2. Per-voice delay time smoothing (α=0.001, ~20ms time constant)
  - All parameter changes now interpolate smoothly over time

### Changed

- Reduced drift range from ±10ms to ±5ms for subtler chorusing effect
- Detune direction now based on smoothed detune value (prevents sign-flip clicks)

### Technical Notes

- `smoothedVoiceDetunes[voice]` prevents sudden detune jumps from random offsets
- `smoothedDelayTimes[voice]` provides final safety net for delay discontinuities
- Exponential smoothing: `value += (target - value) * coefficient`

## [1.3.2] - 2026-02-03

### Fixed

- **Eliminated clicks in unison engine** (critical bug fix)
  - Root cause: Sawtooth drift phase wrapped abruptly from 1.0→0.0, causing ~20ms delay jump
  - Fix: Replaced sawtooth with triangle wave modulation
  - Triangle wave reverses direction smoothly at boundaries (no discontinuity)
  - Creates chorus-like oscillation around target pitch (sounds natural)

### Changed

- Reduced drift range from ±20ms to ±10ms for faster cycles and more stable pitch perception
- Delay offset now centered around centerDelay (±driftRange/2) for symmetric modulation

### Technical Notes

- Triangle wave: phase 0→0.5 rising, 0.5→1 falling
- Direction reversal at 0.5 creates smooth pitch oscillation
- Smaller drift range = more frequent direction changes = less perceived pitch drift

## [1.3.1] - 2026-02-03

### Fixed

- **Unison engine now produces audible pitch detuning** (critical bug fix)
  - Root cause: Static delay times don't create pitch shift - delay-based pitch shifting requires continuously modulating delay time
  - Fix: Implemented per-voice sawtooth drift phases that continuously modulate delay time
  - Each voice now has a drifting delay offset that creates actual pitch variation
  - Drift phases staggered at init for richer chorusing effect
  - Proper pitch ratio calculation: 2^(cents/1200) determines drift rate

- **Fixed glitch distortion when Spread + Random distribution used with loud signals**
  - Root cause #1: Random distribution double-applied `voiceRandomOffsets` (once in distribution calc, again in effectiveDetune)
  - Root cause #2: Voice accumulation had no output limiting, causing clipping on loud signals
  - Root cause #3: Random offsets refreshed too frequently (1024 samples), causing audible jumps
  - Fix: Random offsets only applied once per distribution mode
  - Fix: Added soft clipper after voice accumulation (tanh compression above 0.9)
  - Fix: Increased random refresh interval to 4096 samples with smoothed interpolation

### Changed

- Voice gain compensation changed from `1/N` to `1/sqrt(N)` for better loudness consistency across voice counts
- Random offset interpolation now uses 70/30 blend toward new target (smoother transitions)

### Technical Notes

- Drift range: ±20ms around 50ms center delay
- Drift rate derived from pitch ratio: `driftRate = 1 - pitchRatio`
- Soft clipper threshold: 0.9, uses `tanh(x * 1.5) / 1.5` for gentle saturation

## [1.3.0] - 2026-02-03

### Added

- **All 14 placeholder parameters now functional** - Complete parameter implementation
  - Wobble: Era presets (60s/70s/80s), multi-waveform LFO (Sine/Triangle/Random), tempo sync
  - Unison: Voice count (2/3/4/5/7), distribution modes (Linear/Exp/Random), spread, randomization
  - Character: Drive (tube saturation), Color (tone shaping with age drift), Age (hiss + filter drift)
  - Output: Width (M/S stereo spread), Pre-delay, Feedback, Mono-safe

### Changed

- **Mono-safe now forces width to 0** - Enabling mono-safe automatically sets stereo width to mono
  - Width slider becomes disabled (grayed out) when mono-safe is active
  - Previous width value is preserved and restored when mono-safe is disabled
  - Width automation is ignored while mono-safe is active

### Technical Notes

- SmoothedValue used for all 12 continuous parameters (zipper-free automation)
- Era presets affect wobble depth and age drift intensity
- DSP helper functions: generateLFO, processDrive, processWidth, processMonoSafe
- Real-time safe: all buffers preallocated, no allocations in processBlock

## [1.2.0] - 2026-02-02

### Added

- **Blend-responsive panel opacity** - Wobble and Unison panels now fade based on blend knob position
  - Blend at 0%: Wobble panel fully visible, Unison panel faded (35% opacity)
  - Blend at 100%: Wobble panel faded, Unison panel fully visible
  - Provides clear visual feedback for which engine is active
  - Smooth 200ms CSS transition between states
  - Minimum 35% opacity ensures controls remain usable

### Technical Notes

- Panel opacity updates via blend parameter's valueChangedEvent
- Initial state synced on load from JUCE parameter value

## [1.1.1] - 2026-02-02

### Fixed

- **UI knobs now move smoothly** (visual animation improvement)
  - Root cause: Knob visuals relied solely on JUCE parameter callbacks without frontend animation interpolation. Backend updates fire at audio block rate, causing discrete visual jumps.
  - Fix: Implemented `requestAnimationFrame` loop with exponential smoothing interpolation (factor 0.15) for vine arc SVG updates
  - Removed CSS `transition` property on `.knob-vine` stroke-dashoffset (now handled by JS)
  - Text value displays update immediately (no lag) while visual arcs interpolate smoothly

### Added

- **Mouse wheel support for knobs** - scroll up/down to adjust values with fine control (±2% per scroll tick)

### Technical Notes

- Animation system tracks target vs current normalized values per knob
- Loop runs only when knobs are animating (no idle CPU cost)
- Smoothing factor 0.15 provides balance between responsiveness and smoothness

## [1.1.0] - 2026-02-02

### Changed

- **Complete UI redesign to Ouaricon Naturalist aesthetic**
  - Replaced dark gradient background with aged parchment paper texture
  - Added nudibranch (sea slug) botanical illustration overlay at 32% opacity
  - Converted all knobs from CSS indicator style to SVG vine-arc design (O-Freeze style)
  - Changed typography from system sans-serif to Georgia serif with brown earth tones
  - Restyled panels with subtle translucent backgrounds and brown borders
  - Updated dropdowns with parchment background and custom arrow indicator
  - Converted toggles to botanical green theme matching Ouaricon brand
  - Restyled slider with green thumb matching accent palette

### Visual Elements

- **Color Palette:** Paper (#F5E6D3), Text (#3C2F2F, #8b7355), Accent green (#5a7a6a)
- **Typography:** Georgia/Times New Roman serif, letter-spacing for labels
- **Knob Design:** 52px standard / 64px large SVG circles with animated vine arc fill
- **Botanical Overlay:** Nudibranch illustration positioned right side

### Technical Notes

- Window size changed from 600x400 to 600x520 to accommodate improved layout
- Added paper1.jpg and slug.png to BinaryData resources
- All parameter bindings preserved from v1.0.1 (no DSP changes)

## [1.0.1] - 2026-02-02

### Fixed

- **UI knobs and dropdowns now respond to interaction** (critical bug fix)
  - Root cause #1: ComboBox API used wrong method names (`getChosenItemIndex` → `getChoiceIndex`)
  - Root cause #2: Build system cache issue - HTML changes weren't being picked up by ninja incremental builds
  - Fix: Changed to correct JUCE 8 API `getChoiceIndex()`/`setChoiceIndex()` + clean rebuild required

### Technical Notes

- **JUCE 8 ComboBox API:** Uses `getChoiceIndex()`/`setChoiceIndex()`, NOT `getChosenItemIndex()`/`setChosenItemIndex()`
- **Build cache issue:** When modifying WebView HTML/JS, delete `juce_binarydata_*` directory and run `cmake ..` to force BinaryData regeneration
- Files modified: Source/ui/public/index.html (3 method calls corrected)

## [1.0.0] - 2026-02-01

### Initial Release

**O-Detune** - Colorful lo-fi detuning plugin that combines analog tape wobble with unison thickness in one mono-safe package.

### Features

#### Dual-Engine Architecture
- **Wobble Engine**: Delay-based pitch modulation with tape-style wow/flutter
  - Rate: 0.1-10 Hz (slow wow to fast flutter)
  - Depth: 0-100 cents pitch deviation
  - Era presets: 60s (Ampex), 70s (Teac), 80s (Cassette)
  - LFO shapes: Sine, Triangle, Random
  - Tempo sync support

- **Unison Engine**: Multi-voice pitch shifting for supersaw-style thickness
  - 3-voice detuning (fixed in v1.0, expansion planned)
  - Detune range: 0-50 cents
  - Linear distribution
  - Stereo spread control

- **Blend Control**: Crossfade between engines (0 = Wobble, 1 = Unison)

#### Character Processing
- **Drive**: Subtle warmth to tube-style saturation (tanh waveshaping)
- **Color**: Tone shaping from dark (low-pass) to bright (high-shelf)
- **Age**: Combined degradation (hiss + filter drift)

#### Output Section
- **Width**: Stereo spread (0-200%, mono to extra-wide)
- **Mix**: Wet/dry blend with latency compensation
- **Focus Filter**: Frequency-selective processing (20Hz-20kHz)
- **Mono-Safe**: Guaranteed mono compatibility toggle

#### Advanced Controls
- **Pre-Delay**: 0-50ms spatial depth
- **Feedback**: 0-80% recirculation
- **Randomization**: Per-voice variation amount

### Technical Details
- 21 automatable parameters
- Latency: 50ms (2400 samples @ 48kHz)
- CPU-efficient delay-based architecture
- Real-time safe DSP (no allocations in processBlock)
- WebView UI with colorful lo-fi aesthetic

### Factory Presets
1. **Default** - Balanced starting point
2. **Thick Vocals** - 3-voice unison for vocal thickening
3. **Supersaw Synth** - Wide 5-voice detuning for synths
4. **70s Tape Wobble** - Authentic Teac-style pitch variation
5. **Cassette Lo-Fi** - Degraded 80s tape character
6. **Hybrid Wobble Unison** - Combined wobbling unison voices

### Supported Formats
- VST3 (macOS)
- Audio Units (AU) (macOS)
- Standalone application

### System Requirements
- macOS 11+ (Apple Silicon native)
- DAW supporting VST3 or AU plugins

---

*Developed by Ouaricon Development*
*Taylor Brook*
