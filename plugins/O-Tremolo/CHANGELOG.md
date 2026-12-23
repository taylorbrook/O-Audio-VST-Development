# Changelog

All notable changes to O-Tremolo will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [1.12.1] - 2026-12-23

Help text for Tempo Sync and Smoothing corrected. No sound, parameter, preset or state change.

### Fixed

- **Smoothing help (English, French, Chinese)** said a sine "only" gets shallower. High settings also delay the wave, by up to 30 ms, and the text now says so. In French, "vers le haut" (which reads as "upwards") is now "à l'approche du maximum".
- **Tempo Sync help (French, Chinese)** could be read as if the Speed knob steps through divisions only while the host plays. It does so whenever Tempo Sync is on. The French is also more idiomatic ("cale sur les temps", "fréquence libre en Hz"). The English was right and is unchanged.
- The new French and Chinese are not yet reviewed.

### Testing

- `ui_tip_render_check`: 264 passed, 0 failed. Its [6] self-test had failed since 1.11.0: the planted text had a fixed length, and in the narrower EB Garamond it fits the window (356 px tall, 420 px in the old font, 400 px window). The planted text now grows until it is taller than the window. The overflow check itself was working.
- No C++ source differs from 1.12.0.

## [1.12.0] - 2026-12-22

Tempo Sync follows the beat, and Smoothing smooths. No parameter ID, range or factory preset value changed. Not yet listened to.

### Changed

- **Smoothing is now a time, the same at every sample rate.** The knob sets a time constant on a squared curve, up to 30 ms at 100 %, and at most a tenth of a cycle so that fast rates keep their depth. Before, it was a per-sample filter coefficient: a square edge at 2 Hz did not change up to 70 %, and 100 % did less at higher sample rates.
- **Existing patches that use Square or Pulse with Smoothing above 0 get softer edges.** Square at 4.5 Hz (10-90 % edge): 2.7 to 5.2 ms at the default 30 %, 2.7 to 12.5 ms at 50 %, 5.4 to 47 ms at 100 %. Set Smoothing to 0 for the hardest edge, which is unchanged.
- Patches with Sine, Triangle or Phasor get slightly shallower as Smoothing goes up. At 100 % and 4.5 Hz or faster, a sine keeps 85 % of its depth, a triangle 73 % and a phasor 68 %. Factory presets keep their stored values; the largest changes are Vintage Amp (6.94 to 6.60 dB of swing) and Wide Stereo (7.96 to 7.65 dB).
- Hover help for Tempo Sync and Smoothing rewritten in English, French and Chinese (French and Chinese not yet reviewed).

### Fixed

- **Tempo Sync locks to the beat, not only to the rate.** While the host plays and reports its position and tempo, the wave follows the beat through start, locate, loop, tempo change and division change. Before, it sat at a different place in the beat after each start. A jump crossfades over 5 ms. When stopped, with sync off, or in a host that reports no position or tempo, the tremolo runs free as before.
- **Cycles count from PPQ 0, the start of the host's timeline.** 1/1 is always 4 beats, so in 3/4 or another metre it does not line up with every bar.
- Triplet divisions use exact values, so they no longer drift off the beat late in a song.
- Switching Pan Sync on starts the right side from the current level rather than from an old one.

### Testing

- New `tests/sync-smooth-gate`: 16 of 45 checks fail on 1.11.3, none on 1.12.0.
- With Smoothing at 0 and no beat lock, the output is bit-identical to 1.11.3 (40 renders; Noise is random and was not compared).
- `ui_tip_render_check`: 262 passed, with the same single [6] failure as 1.11.3.

## [1.11.3] - 2026-12-11

**New dials. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- Both dials are now the suite's fluted dial from the shared fluted-dial module 1.2.0: fluted rim, smooth cap, ink index line, printed dot scale with larger dots at minimum, centre and maximum. The rim and cap stay still; only the index turns. It replaces the seed knob with its engraving texture, centre motif and ochre indicator.
- The dials draw at their full 60 px click areas.
- The index now sweeps the printed scale, -135 to +135 degrees, so it meets the end dots (the old indicator swept 280 degrees). Values and drag behaviour are unchanged; the synced Speed stepper lands each division on the same 270-degree arc.
- Hovering lifts the body, cap and index only (1.05); the printed scale never moves. Captions, readouts and click areas do not move.

### Testing

- check-ui-labels 130 PASS (unchanged from 1.11.2); ui_tip_render_check (262 passed) with the same single pre-existing [6] failure as 1.11.2 (a planted-overflow self-test of that gate, not this change), in three runs before and after; check-i18n --strict-v2 passes.
- Renders at the editor frame (600 x 400), 1x and 4x, in en / fr / zh-Hans, at rest and in all 3 gate states: every box outside the dials moves 0 px; the closest dot sits 1.8 px from the Speed readout (Depth, top dot).
- Drag, double-click value entry, Alt-click and the wheel on Speed (free and synced) and Depth give the same values as 1.11.2; host values put the index at -135 / -67.5 / +135 deg for 0 / 0.25 / 1; no dot moves on hover or press.

## [1.11.2] - 2026-10-26

Windows WebView2 hardening (ui-hardening-phase0). No DSP, parameter, preset or state change; macOS behaviour and look unchanged.

### Fixed

- **Windows: the WebView2 user-data folder moved out of bare `%TEMP%`** to `%APPDATA%\Ouaricon\WebView2\O-Tremolo`, created before the editor opens. `%TEMP%` is wiped by cleaners and can be locked by other processes, and the folder was shared by every plugin using it.
- **Windows: when WebView2 cannot start** (runtime missing, data folder unusable) the editor now shows a native "needs Microsoft Edge WebView2" notice with a download link, instead of JUCE's silent fallback to the legacy IE control (a "page not found" window). The effect keeps working and host automation still reaches every parameter. Same convention as O-simpleSubtractive v1.7.4.

## [1.11.1] — 2026-10-19

### Changed

- **Double-click a dial to type a value** — Enter or click away applies, Esc cancels. **Alt/Option-click resets** a control to its default (neither gesture did anything before). With Tempo Sync on, the Speed dial takes a division name (`1/8T`, or just `8T`) and Alt-click resets the division.
- The Alt-click default comes from the plugin itself through a new `getParameterDefaults` native function, so it always matches the parameter's real default.

## [1.11.0] - 2026-09-26

**Every caption now clears WCAG AA against the paper as it actually renders,
and the house serif actually renders.** MINOR: a UI pass (review R4/R5), per
`.planning/quick/archive/2026-Q3/260924-nho-…/260924-nho-UI-DESIGN-REVIEW.md` Phase C. Page
CSS, two JS lines, CMake resource list and four resource-provider branches.
No DSP, parameter, range, type, state format or i18n key changed. The knob
JS is untouched, so the O-ReverseDelay keyboard/ARIA knob port stays out of
scope (R7).

### Root cause

The page's ground is `img.background` (paper.jpg), not a colour.
`measure-ui --contrast` reads the nearest opaque background-colour, so it
scored every caption against body `#2A2A2A` (18/24 below AA, min 1.04). That
is the wrong ground in both directions, so the pass was measured with an
image-aware probe instead. The probe hides all text (transitions off), takes
a 2x screenshot and uses the 5th percentile of the real pixels under each
glyph band. On that ground, v1.10.0 had **16-17 of 24 text leaves below AA,
min 1.52**:

- The footer is `#3C2F2F` at 0.4 alpha: 1.52.
- Knob values are `#5C4033` over the stain: 2.35.
- The preset and toggle buttons had `#2C3E10` text on rgba olive/sage
  washes. Those let the stain through, giving 3.3-4.2.
- The pressed hover-help switch is cream on `#8BA870`: 2.48.
- The dropdown header is `#8B7355`: 3.60.

### Changed

- **Palette tokens.** The page carried 138 hex literals (136 in CSS, 2 in the
  canvas JS) and no custom property. Every colour is now a `:root` token,
  with `*-rgb` triples for the washes. There are **0 hex literals outside
  `:root`**. The waveform canvas reads `--brown-frame` / `--brown-frame-rgb`
  from the root style.
- **Text on the bare paper is `--ink #1E1612`.** This covers the title, knob
  labels, knob values, section labels and footer. The footer drops its 0.4
  alpha.
- **`--paper-opacity: 0.85`** over a new `--bg-paper` background-colour on
  `.plugin-container`. It is a contrast parameter. At 1.0 the stain under
  DEPTH and the footer held `--ink` to 4.11:1. At 0.9 it reads 4.69, and at
  0.85 it reads 5.02. The background-colour also gives the census the right
  ground.
- **State fills are opaque**, pre-composited once from the v1.10.0 wash over
  its own ground:
  - preset bar `--fill-bar`;
  - `< >` `--fill-nav` / hover;
  - Load and Save `--fill-file` / hover;
  - toggles, gear and waveform select `--fill-sage` / hover / open;
  - toggle on `--fill-olive-active`.

  The look is the same colour as before, minus the stain showing through.
- **Pressed hover-help switch:** `--sage-deep #4E6839` fill with `--bg-paper`
  text (2.48 → 5.10).
- **Walnut text moves off `#8B7355`.** The dropdown header and the
  empty-preset row use `--walnut-deep #6A5641`. The empty row was an inline
  `#888` (3.3:1) and is now the `.empty` class.
- **9 px floor:** the footer version goes from 8 to 9 px. That was the last
  sub-9 px text. The 8 px toggle fleuron is a decorative pseudo-element and
  stays.
- **Bundled EB Garamond** (`modules/ui/eb-garamond`, direct embed): 4
  SOURCES, 4 `getResource()` branches and a `<link>` ahead of the page style.
  `--font-serif` replaces the twelve `'Garamond', 'Times New Roman', …`
  stacks. The bare `'Garamond'` lead never resolved on macOS, and on Windows
  it would let an Office Garamond win. Resolved face verified by CDP: EB
  Garamond on every text node, with 400 and 700 loaded.
- **Side effect:** the waveform column is shrink-to-fit, so the select is
  about 3 px narrower under the narrower face. It is the same in every
  language, and check-ui-labels is green.

### Testing

| Gate (en / fr / zh-Hans, default + gear + preset dropdown) | v1.10.0 | v1.11.0 |
|---|---|---|
| Image-aware probe, below AA at p5 ground | 16 / 17 / 17 of 24 | **0 / 0 / 0**, min 4.85 |
| `measure-ui --contrast`, below AA | 18 / 24 each (vs `#2A2A2A`) | **0 / 24**, min 5.10 |
| `measure-ui --contrast`, under 9 px | 1 each | **0** |
| `check-ui-labels` | PASS | **PASS** |
| `check-i18n` | PASS | **PASS** |

- The image probe is a scratchpad Playwright script over `scripts/serve-ui.js`,
  adapted from O-Gain v1.10.0's. It skips labels hidden under an open popover.
  v1.10.0 was measured from a `git archive HEAD` tree.

## [1.10.0] - 2026-09-05

**Simplified Chinese.** The interface, the hover-help and the accessible names
now render in `zh-Hans` alongside English and French — 34 entries, 43 emitter
rows. MINOR: a language is added and two English hover-help bodies are
corrected; no parameter, range, type or state format changed, and no DSP was
touched.

### Added

- **`zh-Hans` on every entry in both tables** — 9 hover-help entries and 25
  labels, aria names and image alternatives. `LANGUAGES` reads three, the
  selector carries a third `<option>` written as numeric character references
  (`&#31616;&#20307;&#20013;&#25991;`), and `PluginProcessor.h`'s
  `languageCode` / `languageIndex` codec is three-way.

  **DISCLOSED QUALITY LEVEL: `reviewed: 'bt'`, not `'native'`.** This project
  has no native Chinese reader, so the ship bar for the Chinese rollout is a
  BACK-TRANSLATION: an independent pass that has never seen the English source
  renders the shipped Chinese back into English, and the drift is read in a
  language this project can read. Every one of the 43 rows was carried through
  that pass and read — all of them, with `--verbose`, not the twelve the
  default view prints.

      forward   claude-opus-5 forward draft, quick task 260905-acr, 2026-09-05
      reverse   claude-sonnet-4-5, fresh non-interactive session, no tools,
                cwd outside the repo, 2026-09-05

  `reviewed: 'native'` stays OPEN and is printed by the lint's R1 rule on every
  run. Nothing here has been read by a native speaker.

  **What the reverse read found, and why each was accepted.** No row was
  re-authored: no drift on this page could send a reader to a different
  control, which is the discriminator — collision on the page, not drift
  distance. The three worth recording:

  - `Smoothing` → `平滑` → **"Smooth"**. The lowest-scoring row in the batch,
    and an English part-of-speech artefact rather than a meaning drift: 平滑 is
    both the noun and the adjective, and it is the settled glossary root. No
    other control on this page is about smoothing, so there is nothing to
    confuse it with.
  - `Tempo Sync` → `节拍同步` → **"Beat sync"**. 节拍 is beat or metre rather
    than tempo, and this is the settled glossary root for `tempo sync` across
    the suite — re-authoring it here would put every other plugin out of Z5
    conformance for one plugin's reading. The internal cross-reference survived
    intact, which is the thing that actually matters: `tip.speed`'s body came
    back as "when beat sync is enabled", naming the button by exactly the
    string the button shows.
  - `Botanical` → `植物插画` → **"Plant illustration"**. Carried verbatim from
    O-Bass, where the glossary root 植物律 failed the reverse read TWICE
    ("Phytometric", "Plant Law") before being replaced. The row carries a
    termNote with that evidence. The root itself is reported to the glossary
    owners rather than edited here.

- **A CJK font tail on every stack that can render a Han glyph** —
  `…, 'PingFang SC', 'Microsoft YaHei', serif`, placed BEFORE the trailing
  generic. Chromium resolves a bare `serif` against the document's `lang`, so
  under `zh-Hans` the generic is already a Chinese face and a tail written
  after it is never consulted — it would be dead code that still looked right
  on macOS. Measured by computed style with the page in Chinese across both
  states in `tests/i18n-states.json`: 19 visible nodes hold or can receive a
  Han codepoint (own text, `data-tip`, `data-tip-title`, `aria-label`) and all
  19 resolve through a PingFang SC stack.

### Fixed

- **Six font stacks named no face this machine has, and their ASCII changed
  face with the page language.** `.preset-nav-btn`, `.preset-name`,
  `.preset-save-btn`, `.preset-load-btn`, `.toggle-button` and
  `.waveform-selector` read `'Garamond', serif` and nothing else. Garamond is
  absent here — `system_profiler SPFontsDataType` reports 0 family matches for
  Garamond, EB Garamond and Adobe Garamond Pro, against 4 installed families
  for Times New Roman — so all six reached their trailing generic for EVERY
  codepoint they rendered, Latin included, and a bare `serif` resolves against
  the DOCUMENT language. The Latin on those nodes therefore changed face and
  metrics the moment the page language changed, with no translated string
  anywhere near it. All six now name `'Times New Roman'`. **This half of the
  font work holds no Chinese at all and was invisible to every gate in this
  repo until a third language arrived.**

- **Seven elements grew between 2 and 6 px on the Chinese arm from
  `line-height: normal`.** `normal` is not a number — it is whatever the
  RESOLVED FACE calls its natural line box, and the resolved face changes with
  the document language. PingFang SC reports a taller natural box than Times
  New Roman at the same size, and the growth cascaded: +2 px on `.knob-label`
  became +16 px on `.controls-section`. Each of the seven leaves is now pinned
  to its own measured English box — height minus padding minus border, divided
  by its own font-size, unitless and scoped, never global. Every pin is a no-op
  in English and in French, which is the test: `check-ui-labels` reports 0
  moved elements on both those arms.

- **Two hover-help bodies asserted things that were no longer true, in English
  and in French both.**
  - `tip.settings` said the settings panel "holds the interface language and
    nothing else". True at v1.8.0, when the popover held one row; false since
    v1.9.0 put the hover-help switch in the same popover. The EXCLUSIVITY
    CLAUSE is deleted rather than extended into a two-item list — an
    enumeration is false again the next time a row lands, which is exactly how
    this one broke.
  - `tip.language` ended both bodies with the fixed pair "English or Français".
    Deleted, not widened to three, for the same reason. The selector already
    lists the languages in their endonyms, which is the one form a reader
    recognises without knowing the page language.

- **`tests/ui_tip_render_check.js` named its own languages and asserted a
  direction.** Two defects that would each have shipped silently:
  - It iterated a three-element array literal naming its languages, so it could
    not see a third arrive — and it used the array-literal spelling rather than
    the joined-pair one the repo-wide inventory greps for, so it was invisible
    to that census as well as to itself. The list is now DERIVED from the
    table's own `LANGUAGES` export, behind a derive-or-abort guard: an empty or
    single-entry list exits non-zero rather than walking zero languages and
    reporting every assertion green.
  - Assertion `[5]` required the non-English pass to be strictly TALLER than
    English on at least one tip. True for French, which wraps to more lines
    against the 240 px cap; **false for Chinese, which says the same thing in
    fewer glyphs and SHRINKS the tip** — measured here, `#depthKnob` 98 → 82
    and `#tempoButton` 114 → 98. The assertion would have hard-failed the
    Chinese arm on a page where nothing was wrong. It now asserts a DIFFERENCE
    in either direction, per non-English language off the derived list, which
    is what it was always for: catching a pass that measured the same boxes as
    English and is therefore decoration.

  The gate runs 263 checks where it ran 186 over two languages.

### Verification

`check-i18n` exit 0 with `LANGUAGES` reading three; `check-ui-labels` exit 0
with 0 FAIL on the English, French and Chinese arms across both states;
`i18n-zh-lint` 0 findings and `BELOW SHIP BAR 0` — and this is the first plugin
in the rollout authored under that lint as a GATE rather than a report, flipped
in its own commit earlier in the same task; `i18n-fr-lint` exit 0, French
untouched; `tests/ui_tip_render_check.js` 263 PASS; `boot-all-uis --strict-tips`
0 dead and 0 late bindings. Zero Han characters anywhere under `Source/**` —
`perl -CSD` with a Han script property, and the positive control fired on the
same run against `js/i18n.js`. `auval -v aufx OuTr OuDv` AU VALIDATION
SUCCEEDED.

## [1.9.1] - 2026-09-03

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


## [1.9.0] - 2026-09-03

A switch for the hover help. The tooltip layer this plugin already had could
not be turned off; twenty of the suite's forty-three plugins already carried
that switch and twenty-three did not. This closes one of the twenty-three.

### Added

- **A hover-help switch in the settings popover.** `#tips-toggle`, a second
  `.settings-row` under the language selector, on the newer `#tips-toggle` /
  `label.hoverHelp` convention rather than the older `#help-toggle` spelling.
  It gates the tooltip renderer's own `show()` — a delegated renderer has no
  bindings to unbind — and persists under the localStorage key
  `otrem.tipsEnabled`.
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

- **The popover grew from 116 px to 120 px, and the widening was measured in BOTH languages rather than only in the one that forced it.** This panel stacks its caption ABOVE its control, so the caption gets the panel's full content box: at 116 px that box was 94.00 px and the French *AIDE AU SURVOL* renders at **95.98 px**, which `check-ui-labels` [4] reported as a 1.98 px overflow. 120 px gives a 98.00 px box. English at the SAME width — the half a *make French fit* change usually skips — is *HOVER HELP* **71.95 px** and *LANGUAGE* **63.55 px**, both well inside; French *LANGUE* is **47.11 px**. It stays a HARD width, not a min-width, so the panel's rectangle is still language-invariant by construction. The panel occupies **y 276..363, 120 x 87 px, identical in both languages** in a 600 x 400 frame, and is absolutely positioned against the gear at `right: 0`, so nothing outside it moves.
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


## [1.8.2] - 2026-08-31

Defects found by reading the French against the code. Stage O of the repo-wide i18n rollout.

### Fixed

- **item 35 — Pan Sync tooltip (`tip.panSync`):** the body said the effect *needs a stereo signal to be heard at all*. The code gates on the **bus**, not the signal: `PluginProcessor.cpp:345` duplicates channel 0 into channel 1 on a 1-in/2-out bus (`totalInputChannels == 1 && totalOutputChannels == 2 && numChannels == 2`), and `:352` branches on `panSyncEnabled && numChannels == 2`. A mono signal on a stereo track therefore pans; only a mono **bus** silences the control. Both bodies now say *the plugin must sit on a stereo (2-channel) bus; on a mono bus this control has no effect* / *Le plugin doit être sur un bus stéréo (2 canaux) ; sur un bus mono, cette commande n’a aucun effet*. The French body is a meaning change and carries `reviewed: false` again. `aria.*`, `NOTES.md` and the source comments make no "stereo signal" claim; nothing else changed.

### Notes

- **Tip height, shipping 600 × 400 frame** (`tests/ui_tip_render_check.js --verbose`): en **98.4 → 114.5 px** (four lines to five), fr **114.5 → 130.6 px** (five to six); the pan tip rect stays fully inside the frame in both languages, 186/186.
- **Gates:** `check-ui-labels` 0 non-label elements moved before and after · `check-i18n` ALL CHECKS PASS · `i18n-fr-lint --strict` exit 0 · `boot-all-uis` 43/43, 0 DEAD, O-Tremolo late count unchanged · `auval` PASS · installed plist 1.8.2.
- **Non-breaking.** No parameter, preset format or state key changed; no DSP changed; no CSS changed.

## [1.8.1] - 2026-08-31

French copy revised. Stage N of the repo-wide i18n rollout — a second reading of every French entry against the suite glossary (`scripts/i18n-fr-glossary.js`) and the ten-check French lint (`scripts/i18n-fr-lint.js`), which did not exist when the drafts were written. `node scripts/i18n-fr-lint.js --plugin O-Tremolo` went from **14 findings to 0**, `--strict` exits 0.

`reviewed: false` stays `false` on all 29 entries. That flag means *a native speaker read this*, and none has. This pass is a machine reading against a list; the header comment records it, the flag records them.

### Changed

- **11 French entries of 29 revised** — 9 whose value changed and 2 that gained only a `termNote`. By category, double-counting where a change carried two: 3 terminology, 6 typography, 2 grammar, 1 meaning. The two visible on screen:
  - **`LIRE` → `OUV`** on the preset Load button. *Lire* means to read or to play; the glossary settles Load as **Charger**, with **Ouvrir** accepted where the button opens a file dialog — which this one does. Neither root fits the 30.00 px content box (CHARGER 51.30, OUVRIR 41.34, CHARG 37.52), so the glossary's own listed abbreviation ships: **OUV, 23.17 px**. It carries no period for the same reason ENR does not — label-in-name (WCAG 2.5.3) matches case-insensitively, and "ouv" is a substring of *Ouvrir un préréglage depuis un fichier* while "ouv." is not. The preset bar now reads **OUV / ENR**, a matched pair.
  - **`aria.loadPreset`: *Lire un préréglage depuis un fichier* → *Ouvrir un préréglage depuis un fichier***, the glossary form.
- **Typography: ten U+00A0 no-break spaces**, French rule — between a number and its unit (*20,0 Hz*, *120 BPM*) and before `%`, `:` and `;` (*0 %*, *Six formes : …*, *rien ne bouge ; …*). Every one is inside a French tooltip **body**; none is in a key, a selector, an English string or a readout. The readouts (`#speedValue`, `#depthValue`) are untouched and keep rendering `4.5 Hz` and `1/8T` in both languages.
- **Three copy corrections in the French tooltips.** *Noise **tient** quatre niveaux* → ***maintient*** (a calque of "holds"). *Une sinusoïde est déjà lisse et change donc peu* → *…**est déjà lisse : le réglage y** change donc peu*, which is what the English says — the sine does not change, the smoothing does little to it. *120 BPM est présumé* → *le plugin suppose 120 BPM*, avoiding a plural unit count under a singular participle. And *aide contextuelle* → ***aide au survol***, the settled suite term for hover-help.
- **`<html lang>` now follows the language selector** (canon change, all plugins), so assistive technology reads the page in the language it is displayed in.

### Notes

- **Three glossary terms were kept against the lint, each with a `termNote` carrying its measurement.** All three were re-measured with the geometry gate's own `Range.selectNodeContents` at the shipping 600 × 400 frame rather than trusted from the v1.8.0 header, and each was then **planted and confirmed to fail a gate by name**:
  - **`ENR`** — *Enregistrer* 73.28 px and *Enreg* 35.84 px both overrun the 27.00 px content box; *Enr* is 21.50. Planted, `check-ui-labels` [4][fr] reports `label.save "Enreg" 35.8>27.0`.
  - **`SYNC TEMPO`** — *Synchro Tempo* wraps to a widest line of 51.30 px inside a 42.00 px content box that is `overflow: hidden`. Planted, [4][fr] reports it twice, for the clip (75 > 66) and for the text width. *Synchro Pan* is the same 51.30 px, and the glossary has a `tempo sync` key and no `pan sync` key — so the pair **SYNC PAN / SYNC TEMPO** stays whole rather than half-converted.
  - **`ONDE`** — a glossary-**accepted** rendering of Waveform, not a miss. Re-measured anyway: *Forme d'onde* is 107.00 px against the select's intrinsic 88.00 and grows the section, the caption and the select together; planted, assertion 7 reports two moved elements.
- **No English, key, binding, selector, CSS rule or `I18N_EXEMPT` entry changed.** Verified by importing both revisions and comparing: 0 `en` values differ, the key list is identical, `TIP_BINDINGS`, `I18N_EXEMPT` and `LANGUAGES` are byte-equal.
- **Gates:** `i18n-fr-lint --strict` exit 0 · `check-i18n` ALL CHECKS PASS · `check-ui-labels` ALL CHECKS PASSED, **0 non-label elements moved** between English and French, unchanged from baseline · `tests/ui_tip_render_check.js` **186/186**, every French tip rect inside the frame · `boot-all-uis` 43/43 clean.

## [1.8.0] - 2026-08-30

Hover-help, in both languages — and the thing that paints it. Eight tooltips (six parameters plus the gear and the language selector), authored in English and French, bound in `TIP_BINDINGS`, and a renderer, because v1.7.0 had nothing on this page that could show one.

**The copy alone would have been invisible.** `applyI18n()` writes `data-tip-title` and `data-tip` onto the bound anchors and stops there; the code that reads those attributes and paints a surface is per-plugin, and this plugin had none. That was measured rather than assumed: with `setupTooltips()` disabled and everything else identical, `check-i18n --plugin O-Tremolo` and `check-ui-labels --plugin O-Tremolo` both still report **ALL CHECKS PASS**, and `boot-all-uis` counts `aria-label` and `title` and never `data-tip`. Eight unpaintable strings would have shipped past three green gates. Only the new `tests/ui_tip_render_check.js` sees it, and it fails 150 assertions.

### Added

- **Eight tooltip entries in `Source/ui/public/js/i18n.js`**, each `{t, b}` in English and French: Speed, Depth, Waveform, Smoothing, Pan Sync, Tempo Sync, the settings gear and the language selector. Every body says what the control does, when to reach for it, and ends with its range and unit.
- **`setupTooltips()` and a `#tooltip` surface** in `Source/ui/public/index.html`, ported from O-simpleFM's delegated cursor-following renderer and dressed in this page's own vocabulary — the `.preset-dropdown` cream plate, a 2 px `#5C4033` border, and the title line in the `#2C3E10` olive the toggle buttons already use. Delegated on `document` (no anchor carries `data-tip` until `applyI18n()` has run, so a setup-time `querySelectorAll` would bind nothing and fail silently); `pointerover`/`pointerout`/`focusin`/`focusout` because those bubble; `createElement` + `textContent`, never `innerHTML`; clamped on all four edges at 8 px **after** the flip; `pointer-events: none`; `position: fixed` + `visibility: hidden` at rest. Called AFTER `initI18n()` inside the same `try/catch` at the foot of `DOMContentLoaded`.
- **A keyboard latch on the focus arm.** A mouse click on a `<button>` focuses it, so an unconditional `focusin` rule parks a tip on screen after every click — measured on two sibling plugins at 146 x 35 px and 161 x 29 px over the popover the click had just opened. `lastInputWasPointer`, set by any `pointerdown` and cleared by any `keydown`, gates it. `:focus-visible` was rejected as the discriminator: Chromium reports it false for a programmatic `.focus()` after a click, so a gate driving focus directly would measure "no tip" and record that as correct.
- **`tests/ui_tip_render_check.js`** — 186 assertions, the only gate in this repo that can see a rendered tooltip. Drives the real page at the shipping 600 x 400 read out of `PluginEditor.cpp`, hovers all eight anchors in `en`, `fr` and `en` again, asserts the rendered title and body are **byte-equal** to the table (not "contains" — a stale `.tip-title` passes a contains check), and asserts the tip rectangle is inside the frame on all four edges. Both halves of the latch are asserted separately, so the feature cannot silently decay into "focus never shows a tip".
- **`.planning/params.tsv`** — the runtime parameter inventory, and the `OUARICON_BUILD_TESTS` / `ouaricon_add_param_dump()` wiring in `CMakeLists.txt` that produces it. A regex over `createParameterLayout()` is not authoritative; only a walk of `getParameters()` on a constructed processor is.

### Changed

- **`PluginProcessor.cpp` includes `PluginEditor.h` behind `#if JUCE_WEB_BROWSER`**, directly above `createEditor()`, with a `GenericAudioProcessorEditor` fallback. The param-dump console target compiles this TU with `JUCE_WEB_BROWSER=0` and no editor sources, so a top-of-file include breaks the link. Under a normal build `JUCE_WEB_BROWSER=1` and behaviour is byte-identical.

### Notes

- **Seven parameters, six tips.** `SYNC_DIVISION_PARAM` has no control of its own on this page — the Speed knob BECOMES its stepper while Tempo Sync is engaged — so there is no element to bind a seventh tip to. An authored body with no binding is an orphan that `check-i18n` assertion 2 fails, so the division is described inside the Speed and Tempo Sync tips where the user actually meets it. No control was added to make the count come out; that would be a feature change with a geometry cost.
- **Four of the eight bindings use a wrapper.** The two knobs bind `.knob-container` and the select and slider bind `.waveform-section` / `.slider-container`, so the hover target is the whole caption/control/readout cell rather than a 60 px circle with its caption outside the hover area. No `tabindex` was added to `.knob-container`: these knobs are mouse-drag only and a tab stop there would add stops for controls the keyboard still could not move, and would pop a tip open mid click-drag.
- **No unit had to be recovered from a formatter.** `params.tsv` carries `Hz` on Speed and `%` on Depth and Smoothing; Speed and Depth agree independently with the page's own `setupKnob()` suffixes, and Smoothing has no readout node at all. The three parameters with an empty `label` are the choice and the two bools, whose range is their option words.
- **The six waveform names stay English inside the French tooltip body**, because they are byte-identical `WAVEFORM_PARAM` `AudioParameterChoice` options and a French user hunting for "Pulse" in the selector must be told "Pulse". The sentence around them is French. The same holds for the musical divisions.
- **Zero geometry movement.** `check-ui-labels --plugin O-Tremolo` output is **byte-identical** to the v1.7.0 baseline in all three driven states — `moved=0` before and after, the same 10 `[data-i18n]` elements, the same 4 decoration elements in the `[8b]` count. No pin was added and none was needed: the surface is `position: fixed` + `visibility: hidden` + `opacity: 0` at rest, which that gate's visibility predicate rejects, so an unshown tip is neither measured nor swept for text. **No pin means no negative control is owed.**
- **The gear tip describes only what the popover holds** — the language selector and nothing else. O-Tapestop's wording promises a hover-help on/off toggle this plugin does not have, and a tip that lies is worse than no tip.
- **The preset bar gets no tips.** Its five controls took accessible names from their deleted `title=` attributes at v1.7.0 and are self-describing.
- **All eight French tooltip bodies are machine-drafted and flagged `reviewed: false`.** No native speaker has read one word of them; the worklist for this plugin is now 29 entries (8 tooltip, 21 label).
- **Non-breaking.** No parameter is added, removed or renamed, and no DSP changed.

## [1.7.0] - 2026-08-29

The page speaks French. Every visible caption, every accessible name and the two image `alt` strings now resolve through a label table, and a gear popover in the bottom-right corner switches the interface between English and French. The choice is remembered with the session.

**This release does NOT add hover-help.** O-Tremolo has never had tooltip copy — only five stray native `title=` attributes — and none is invented here. Authoring hover-help is a separate piece of work. `TIP_BINDINGS` is empty and `I18N` carries no bodies, which is this plugin's correct state rather than a gap.

### Added

- **`Source/ui/public/js/i18n.js`** — the label table, English + French, `{en:{t}, fr:{t, reviewed}}`. 21 entries: 12 captions, 2 image `alt` strings and 7 accessible names. Embedded in `juce_add_binary_data` SOURCES **and** served from a `getResource()` branch in the same commit — a file embedded but not served is a 404 that presents as a page stuck in English and nothing else.
- **The canon v2 i18n runtime** in the inline `<script type="module">`: `trLabel`, `applyLabel`, `applyI18nAttributes`, `setLabel`, `applyI18n`, `initI18n`. Byte-identical to `scripts/i18n-canon.js` after comment stripping; `check-i18n.js` assertion 6 compares it. Placed at the TOP of the module rather than the bottom, so a future top-level label read cannot hit the temporal dead zone and take the whole inline-module UI with it.
- **A settings popover**, opened by a gear button 6 px from the bottom-right corner. Positioned absolutely in the 144 px of unused flex space to the right of `.right-panel`, so **no existing element moves to make room** — measured against the v1.6.0 rect sweep, not eyeballed. The language row is STACKED (caption above select) rather than side by side: side by side needs 133.55 px of row, which forces a panel wide enough to overlap `#waveformCanvas`.
- **`getUiLanguage` / `setUiLanguage` native functions** (`Source/PluginEditor.cpp`) and a **`uiLanguage` atomic** on the processor (`Source/PluginProcessor.h`). The page PULLS once at init; nothing is pushed from the editor constructor, which would race the WebView's load.
- **Language persistence.** `uiLanguage` rides the APVTS state tree as a non-parameter property, written as the string `"en"` / `"fr"` so a hand-inspected session says what it means. Deliberately NOT an `AudioParameterChoice`: it must not appear in a DAW automation lane, and a preset must not be able to change which language somebody reads their plugin in.
- **`tests/i18n-states.json`** — the two states the label gate cannot reach by loading the page: the settings popover and the preset dropdown.

### Changed

- **The five native `title=` attributes on the preset bar are DELETED, not localized.** Their existing English moved verbatim into `data-i18n-aria`; no new prose was invented, and this plugin's own wording ("Load preset from file", "Save current settings") was kept rather than harmonised with a sibling's shorter form. A native `title` is a second, untranslated OS tooltip.
- **The preset dropdown's three JS-written strings go through `setLabel()`** instead of raw `textContent`: the Factory and User section headers and "No presets available". The element becomes a `[data-i18n]` element the moment it is written, so the language sweep owns it and it cannot be stranded in the previous language when the selector fires. Preset NAMES stay a plain `textContent` write — a preset name is the JSON filename on disk.
- **Three width pins, each measured against this page's own English boxes and each negative-controlled.** `#loadPreset` 48 px and `#savePreset` 45 px (their English border boxes rounded up), `.knob-container` 60 px, `.settings-popover` 116 px. Together the two preset-bar pins add **0.39 px** to a header with 114.06 px of slack; **no other English element moves at all** between v1.6.0 and v1.7.0.

### Notes

- **All French is machine-drafted and flagged `reviewed: false`.** No native speaker has read it. `node scripts/check-i18n.js` prints the worklist.
- **Six strings stay English on purpose**, each with a reason in `I18N_EXEMPT`: the six waveform names are `WAVEFORM_PARAM` `AudioParameterChoice` options **byte-identical** to the C++ `StringArray`, so translating the caption while the DAW's automation lane keeps the English would put two names on one control. The product name, the company name, the preset name and the two language endonyms are exempt for their own reasons.
- **The two readout nodes are untouched.** `#speedValue` and `#depthValue` show a number with a unit, or a musical division name such as `1/8T` — which is itself a `SYNC_DIVISION_PARAM` choice string verbatim. A readout is never a localized element.
- **Non-breaking.** No parameter is added, removed or renamed. A pre-1.7.0 session has no `uiLanguage` property and opens in English.

## [1.6.0] - 2026-07-08

Synced Speed is now backed by a dedicated discrete division parameter instead of the continuous Speed knob. This removes the two v1.5.0 known limitations and makes the synced rate exact at every tempo. Non-breaking: adds one parameter at the end of the layout, so existing sessions and older presets load fine (the new parameter falls back to its default).

### Added

- **`SYNC_DIVISION_PARAM` — a discrete "Sync Division" choice parameter** (16 choices mirroring the musical-division table: `1/1 … 1/32`, triplets, quintuplets). When Tempo Sync is ON, this is now the source of truth for the modulation rate. Default `1/8` (index 3), reproducing the 4.5 Hz Speed default at 120 BPM. Automatable and preset-saved like any other parameter.

### Changed

- **Tempo-synced rate is computed directly from the selected division — no 20 Hz cap, no nearest-Hz search.** When synced, the DSP now sets `speedHz = beatsPerSecond / division.beatMultiplier` straight from `SYNC_DIVISION_PARAM` (falling back to 120 BPM when the host reports no tempo). Previously the synced rate was derived by nearest-searching the 16 divisions against the continuous `SPEED_PARAM` (0.1–20 Hz), which the v1.5.0 knob then stepped through. In free (non-synced) mode the Speed knob is unchanged — continuous 0.1–20 Hz. (`Source/PluginProcessor.cpp`)
  - **Resolves v1.5.0 Known Limitation (1): fast divisions unreachable at high tempos.** Divisions whose synced rate exceeds 20 Hz (e.g. `1/32`, `1/32Q`, `1/32T` above ~135 BPM) are now selectable — the 20 Hz `SPEED_PARAM` ceiling no longer bounds the synced rate.
  - **Resolves v1.5.0 Known Limitation (2): adjacent divisions colliding under the 0.1 Hz snap.** Divisions are now selected by discrete index, so triplet/quintuplet neighbours that map to rates <0.1 Hz apart at very low tempos no longer collapse onto the same `SPEED_PARAM` step.
- **Speed knob is dual-bound in the UI.** Synced → the knob drives/reads the discrete `syncDivision` choice state, stepping through all 16 divisions in slow→fast order (one detent per division, ~14 px each) with the indicator snapping and the readout showing the division name — no Hz round-trip math. Free → continuous Hz exactly as before. (`Source/ui/public/index.html`, `Source/PluginEditor.cpp/.h` — added a `WebComboBoxRelay` + `WebComboBoxParameterAttachment`.)
- **Factory presets carry an explicit `SYNC_DIVISION_PARAM`.** Each preset's division is the one nearest its stored Speed at 120 BPM, so toggling sync reproduces the pre-v1.6.0 behavior. The one already-synced factory preset, **Synced Sidechain, is set to `1/16`** — its current synced rate (8.0 Hz @ 120 BPM). (`Source/PluginProcessor.cpp`)

### Fixed

- Supersedes the v1.5.0 "fast divisions can be unreachable at high tempos" and low-tempo division-collision limitations (see Changed above). The synced division shown on the knob and the rate the DSP plays are now the same discrete selection by construction — they can no longer disagree.

### Migration Notes

- **Non-breaking.** `SYNC_DIVISION_PARAM` is appended to the end of the parameter layout; sessions and presets saved before v1.6.0 simply omit it and load with the default (`1/8`). An old session that was tempo-synced will now play the default division rather than whatever the continuous Speed value happened to nearest-snap to — set the Sync Division knob to taste if it differs.
- The v1.5.1 host-BPM readout plumbing (`getHostBpm`) is retained on the C++ side but is no longer consumed by the UI (the synced readout now shows the tempo-independent division name).

## [1.5.1] - 2026-07-08

Two small synced-Speed consistency fixes. No new parameters; existing sessions and presets load and sound identical.

### Fixed

- **(A) Synced rate now matches the readout in Standalone / no host BPM.** When Tempo Sync was engaged but the host reported no BPM (e.g. the Standalone build, or a host that doesn't publish tempo), the WebView readout snapped division names using a 120 BPM fallback (`rebuildSyncSteps`), but the DSP guard `if (tempoSyncEnabled && bpm > 0.0)` fell through to the raw continuous `SPEED_PARAM` Hz — so the *displayed* division and the *actual* modulation rate disagreed. The DSP now mirrors the UI's fallback: when synced with no host BPM it uses an effective 120 BPM for the nearest-division snap, so the readout and the audio agree. (`Source/PluginProcessor.cpp`)
- **(B) Indicator no longer holds a stale angle in the no-reachable-division edge case.** In the stepped Speed knob's `updateVisual()`, the branch taken when no musical division fits the knob's Hz range at the current tempo (`syncSteps.length === 0`) updated only the text readout, leaving the indicator pointer at whatever angle it last painted. That branch now also rotates the indicator from the normalized value, matching the continuous-mode behavior. (`Source/ui/public/index.html`)

## [1.5.0] - 2026-07-08

### Changed

- **Synced Speed knob now steps through discrete divisions.** When Tempo Sync is engaged, the Speed knob no longer sweeps continuously (0.1–20 Hz) with only its text readout snapping to a division — the **indicator itself now snaps** to one discrete detent per reachable musical division, and dragging advances division-by-division (≈14 px per step). This makes a synced tremolo rate read clearly at a glance instead of appearing continuous. In free (non-synced) mode the knob behaves exactly as before (continuous Hz).
  - **Root cause:** the division quantization lived only in the DSP (`processBlock` nearest-`kMusicalDivisions` search) and in the WebView *text* readout. The knob indicator and drag handler stayed bound to the raw continuous `SPEED_PARAM`, so the pointer glided smoothly while the readout jumped — the knob looked continuous even though the audio was stepped.
  - **Implementation (UI-only, `Source/ui/public/index.html`):** added `rebuildSyncSteps()` (builds the slow→fast list of divisions whose synced rate falls inside the knob's real Hz range — exactly the set the DSP can select, so knob and audio stay in lockstep), `nearestSyncIndex()` (mirrors the C++ nearest search to highlight the playing detent), and `speedHzToNorm()` (range/skew-aware Hz→normalized round-trip). The Speed knob's `updateVisual()` snaps the indicator to `idx/(N-1)` of the arc when synced; the drag handler steps the division index instead of accumulating continuous normalized value. The sync toggle and the 1 s host-tempo interval now re-snap the knob through a single hoisted `updateSpeedVisual()`, replacing the previous duplicated text-only updates.
  - **No DSP / parameter / state changes:** `SPEED_PARAM` and the tempo-sync DSP path are untouched, so existing sessions and presets load and sound identical. Removed the now-dead `getMusicalDivisionName()` helper (its callers were consolidated into the single updater).

### Known Limitations

- **Fast divisions can be unreachable at high tempos.** Because the synced rate is still derived from the continuous `SPEED_PARAM` (capped at 20 Hz), divisions whose rate would exceed 20 Hz at faster tempos are not selectable — the stepper simply omits them (unchanged from prior behavior; the DSP could never reach them either). Lifting this would require a dedicated sync-division parameter and is deferred.

## [1.4.8] - 2026-07-07

Resolves all findings from a deep GSD code review (see `CODE_REVIEW.md`): 1 critical, 2 warnings, 5 info.

### Fixed

- **CR-01 (crash): FileChooser use-after-free on editor teardown.** The `savePresetWithDialog` and `loadPresetFromFile` native functions launched `juce::FileChooser::launchAsync` with completions that captured a raw `this` and called the WebView-owned `complete()` callback. Closing the plugin window (or removing the track) while the native Save/Load dialog was open fired the completion against a destroyed editor → use-after-free. **Root cause:** the codebase's `SafePointer` teardown pattern was not applied here. Both completions now capture a `juce::Component::SafePointer` and bail with a bare `return` if the editor is gone — notably *without* calling `complete()`, which is itself owned by the dead WebView.
- **WR-01 (zipper noise): Depth parameter is now smoothed.** `depth` scales the per-sample output gain, so an un-smoothed step from automation, preset recall, or a UI drag produced an audible click/zipper. Depth is now ramped with a 20 ms `juce::SmoothedValue` consumed per-sample in both the mono and pan-sync paths. (LFO rate remains block-updated — rate steps are inaudible and lower-risk to leave unchanged.)
- **WR-02 (display drift): Knob readouts use the JUCE scaled value.** Speed/Depth readouts remapped normalized→real with hardcoded JS literals (`0.1–20`, `0–100`), which would silently drift from the C++ `NormalisableRange`/skew. They now read `SliderState.getScaledValue()` (authoritative from C++) and refresh on `propertiesChangedEvent`. The duplicated remap in the tempo-sync toggle handler was removed too.

### Changed

- **IN-02:** Preset dropdown now distinguishes **Factory** vs **User** presets (via the `isFactoryPreset` native fn) instead of labeling every entry "Factory".
- **IN-03:** Visualizer smoothing state (`smoothedY`) is reset per redraw instead of persisting across draws; removed a dead `phase` local in the noise case.
- **IN-04:** Tempo-sync readout now shows the division for the **real host tempo**. Added a `getHostBpm` native function (host BPM cached on the audio thread) that the UI polls while sync is active, replacing the hardcoded 120 BPM assumption.
- **IN-05:** Waveform selector index divisor is now derived from the waveform-list length (single `WAVEFORM_NAMES` source of truth) instead of a hardcoded `×5`, so adding/removing a waveform can't silently break the mapping. (Kept the working `WebSliderRelay` binding rather than rewiring to a ComboBox relay, to avoid regression risk.)

### Notes

- **IN-01 (intentionally not fixed):** the async `promptDelete` change in the shared `preset-manager.js` module is inert in O-Tremolo (no delete affordance is wired in the UI). Adding a delete control is new functionality, out of scope for this review-fix pass; the module sync is committed as-is.
- Native-function bridge verified balanced (12 C++ ↔ 12 JS, all names match).

## [1.4.7] - 2026-02-12

### Added

- **Version branding footer** - Added "Ouaricon Audio v{version}" display at the bottom of the plugin UI, dynamically fetched from C++ via `getPluginVersion` native function

## [1.4.5] - 2026-02-12

### Added

- **Version number in UI footer** - Added "Ouaricon Audio v1.4.5" branding footer at the bottom of the plugin UI. Version is fetched dynamically from C++ via `getPluginVersion` native function so it always stays in sync with the build

## [1.4.3] - 2026-02-12

### Fixed

- **Fixed license overlay blink on macOS** - Auth screen no longer flashes momentarily when opening a licensed plugin. Changed overlay from `addAndMakeVisible` to `addChildComponent` to prevent forced-visible intermediate state during editor construction
- **Fixed missing macOS activation in portal** - License refresh cycle was omitting `product_id` and `app_version` from the re-activation request body, causing the backend to not properly associate macOS activations with the product. Portal now correctly shows activations for all platforms

## [1.4.2] - 2026-02-12

### Fixed

- **Fixed Windows build pipeline** - Resolved CI/CD issues preventing successful Windows builds

## [1.4.1] - 2026-02-08

### Fixed

- **Fixed release title metadata** - GitHub release now displays clean "O-Tremolo" name instead of showing CMake variable reference
- **Rebuilt cross-platform binaries** - Fresh macOS (Universal) and Windows builds with latest CI pipeline

## [1.4.0] - 2026-02-06

### Added

- **5 new factory presets** expanding the preset library from 5 to 10:
  - **Helicopter** - Fast triangle wave at ~12 Hz, 90% depth, minimal smoothing for stuttery blade effect
  - **Vintage Amp** - Medium sine at ~5.5 Hz, 55% depth, heavy smoothing for classic amp tremolo
  - **Synced Sidechain** - Tempo-synced pulse wave at full depth, mimics sidechain compression pumping
  - **Wide Stereo** - Slow triangle at ~2 Hz with pan sync for gentle stereo widening
  - **Glitch** - Fast noise at ~18 Hz, full depth, zero smoothing for experimental textures

- **Windows WebView2 cross-platform support** - Plugin now works correctly on Windows:
  - Added `NEEDS_WEBVIEW2 TRUE` for static linking of WebView2Loader
  - Added `JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1` compile definition
  - Explicitly requests WebView2 backend (prevents silent IE fallback)
  - Sets user data folder to temp directory (prevents access denied in DAW hosts)
  - Guards resource provider with `JUCE_WEB_BROWSER_RESOURCE_PROVIDER_AVAILABLE`

### Technical Notes

- Factory presets use normalized parameter values (0-1 range matching APVTS)
- WebView2 configuration follows O-AnalogEQ reference pattern
- No breaking changes - existing macOS sessions and presets remain compatible

## [1.3.1] - 2026-01-24

### Changed

- **Renamed plugin from "Ouaricon Tremolo" to "O-Tremolo"** - Affects all user-facing identifiers:
  - DAW display name now shows "O-Tremolo"
  - Binary files renamed: `O-Tremolo.vst3`, `O-Tremolo.component`
  - Preset folder moved to `~/Library/Application Support/O-Tremolo/Presets/`
  - Source folder renamed from `plugins/OuariconTremolo/` to `plugins/O-Tremolo/`
  - Plugin window title updated

### Technical Notes

- CMake PRODUCT_NAME changed from "Ouaricon Tremolo" to "O-Tremolo"
- Internal CMake target remains `OuariconTremolo` for build system compatibility
- Plugin codes unchanged (OuTr) - maintains DAW session compatibility
- No breaking changes - existing sessions will continue to work

## [1.3.0] - 2026-01-12

### Added

- **Preset management system** - Full preset save/load functionality using the Ouaricon Module System
  - **Factory presets**: 5 built-in presets (Default, Slow Pulse, Fast Chop, Auto-Pan, Subtle)
  - **User presets**: Save custom settings to `~/Library/Application Support/Ouaricon Tremolo/Presets/User/`
  - **Preset bar UI**: Header now displays current preset name with navigation controls
    - Previous/Next buttons for cycling through presets
    - Save button for creating user presets
    - Click preset name to see all available presets
  - **DAW session integration**: Preset state automatically saved/restored with DAW projects

### Changed

- **Header layout updated** - Title moved to left side with preset bar on right (matching Ouaricon Marimba style)
- **State management refactored** - Now uses `OuariconPresetManager` for unified state handling

### Technical Notes

- Integrated `preset-manager` module v1.0.0 from Ouaricon Module System (`modules/persistence/preset-manager/`)
- CMake integration via `ouaricon_add_module(OuariconTremolo preset-manager)`
- Added 8 native functions for WebView↔C++ preset communication:
  - `savePreset`, `loadPreset`, `getPresetList`, `getCurrentPreset`
  - `selectNextPreset`, `selectPreviousPreset`, `deletePreset`, `isFactoryPreset`
- Factory presets use normalized parameter values (0-1 range)
- Presets stored as JSON with APVTS parameter serialization
- No breaking changes - existing DAW sessions remain compatible

## [1.2.1] - 2026-01-06

### Fixed

- **Improved dial value readability** - Speed and Depth knob value displays (e.g., "4.5 Hz", "75%") now use bold font weight for better legibility
  - Applied `font-weight: bold` to `.knob-value` CSS class
  - Dial labels remain unchanged (already bold)
  - Enhances readability of parameter values against vintage botanical background

### Technical Notes

- CSS-only change (added `font-weight: bold` to `.knob-value` class in index.html:308)
- No breaking changes - purely cosmetic improvement

## [1.2.0] - 2026-01-06

### Changed

- **Redesigned parameter dials with vintage botanical seed aesthetic** - Speed and Depth knobs now feature hand-drawn seed cross-section illustrations inspired by 18th/19th century botanical engravings
  - **Visual design**: 10-segment radial seed chamber pattern using CSS conic-gradient (similar to citrus cross-section from botanical manuscripts)
  - **Color palette**: Vintage warm tones replacing modern green - cream (#F5DEB3), sepia (#E8D5B7), tan (#8B7355), cornsilk center (#FFF8DC)
  - **Engraving effects**: Cross-hatching texture overlay with fine radial lines and concentric circles for authentic botanical illustration feel
  - **Indicator integration**: Value indicator redesigned as triangular seed segment (golden brown #8B6914) that rotates within the seed pattern
  - **Borders and depth**: Aged paper outer ring with engraved inset shadows for dimensional vintage aesthetic
  - **Botanical motif**: Subtle flower symbol (✿) in center matching the plugin's flora theme

### Technical Notes

- CSS-only implementation (no JavaScript changes required)
- Knob background uses layered gradients: outer ring (radial), seed segments (conic), inner core (radial)
- Engraving texture created with `repeating-conic-gradient` (radial lines) and `repeating-radial-gradient` (concentric circles)
- Indicator uses CSS triangle technique (transparent borders with colored top border)
- Mix-blend-mode multiply for authentic engraving overlay effect
- All existing knob functionality preserved (rotation range, interactivity, JUCE parameter binding)
- No breaking changes - purely visual enhancement

## [1.1.4] - 2026-01-05

### Fixed

- **Fixed mono->stereo centering** - Mono input now properly centered between L/R channels
  - **Root cause**: When a mono track was processed, the DAW provided a stereo buffer but only populated channel 0, leaving channel 1 silent
  - **Solution**: Detect mono input → stereo output configuration and duplicate channel 0 to channel 1 before processing tremolo
  - **Result**: Mono sources now output centered stereo signal instead of hard-panned left
  - Pan Sync behavior preserved: when OFF = centered tremolo, when ON = stereo phase offset

- **Fixed GUI blank screen on reopen** - Plugin GUI now loads correctly every time it's reopened
  - **Root cause**: `hasNavigated` flag was declared `static` in `parentHierarchyChanged()`, persisting across editor instances
  - **Impact**: First GUI open worked, but closing and reopening resulted in blank white window because flag was still `true`
  - **Solution**: Converted `hasNavigated` to member variable so each editor instance tracks navigation independently
  - **Result**: GUI reliably loads on every open/reopen within the same session

### Technical Notes

- Added mono input detection using `getTotalNumInputChannels()` and `getTotalNumOutputChannels()`
- Mono→stereo duplication happens before tremolo processing to ensure consistent behavior with Pan Sync
- GUI fix maintains JUCE 8 safety requirements (navigation only after window context exists)
- Both fixes preserve real-time safety (no allocations in audio thread)

## [1.1.3] - 2026-01-05

### Fixed

- **Eliminated remaining clicks from phasor and noise waveforms** - Extended s-curve smoothing to cover all waveform types
  - **Phasor**: Added polynomial transitions at both wrap boundaries (end and start of cycle)
    - Last 2% of cycle smoothly prepares for wrap discontinuity
    - First 2% of cycle smoothly recovers from wrap
    - Eliminates 2.0-unit discontinuity at cycle boundary
  - **Noise**: Added smooth interpolation between all quarter-boundary transitions
    - Transitions at 0°, 90°, 180°, 270° now use cubic polynomial s-curves
    - Each transition spans 2% of quarter duration (0.5% of full cycle)
    - Previous held value tracked for smooth interpolation
  - All waveforms now click-free across full speed range (0.1-20 Hz)
  - Consistent 2% transition width across square, pulse, phasor, and noise

### Technical Notes

- Added `noisePrevHeldValue` member variable to track previous random value
- Phasor now uses bidirectional smoothing (end-of-cycle and start-of-cycle zones)
- Noise transitions use `quarterPhase` calculation for precise boundary detection
- All smoothing uses `smoothTransition()` cubic polynomial (3t² - 2t³)
- Real-time safety preserved (no allocations in audio thread)

## [1.1.2] - 2026-01-05

### Fixed

- **Eliminated audio clicks from sharp waveform transitions** - Phasor, square, and pulse waveforms now use polynomial transition zones (cubic smoothstep) instead of hard edges
  - Transition width: 2% of cycle for smooth S-curve interpolation
  - High-fidelity approach appropriate for LFO frequencies (0.1-20 Hz)
  - Zero audible artifacts while preserving waveform character

- **Fixed noise waveform behavior** - Changed from continuous noise burst to smooth sample-and-hold
  - Samples new random value 4 times per LFO cycle (at 0°, 90°, 180°, 270°)
  - Creates organic random amplitude modulation instead of harsh noise
  - **Critical fix**: Resolved Pan Sync phase offset issue where stereo channels triggered new random values every sample instead of holding for 1/4 cycle
  - Solution: Modified `generateWaveform()` to accept `mainLfoPhase` parameter, ensuring noise uses consistent phase tracking regardless of Pan Sync stereo offset
  - Matches professional tremolo implementations

### Changed

- **UI color consistency** - Waveform visualizer and dropdown menu now use pale green background matching button theme
  - Changed from cream `rgba(255, 248, 231, 0.8)` to pale green `rgba(139, 168, 112, 0.3)`
  - Improved visual coherence across interface elements

### Technical Notes

- Added `smoothTransition()` helper function using cubic polynomial (3t² - 2t³)
- Sample-and-hold state variables: `noiseHeldValue`, `noiseLastQuarter`
- Modified `generateWaveform()` signature to accept `mainLfoPhase` parameter for Pan Sync compatibility
- Noise waveform now ignores stereo phase offset, uses main LFO phase for consistent quarter tracking
- JavaScript visualizer updated to match C++ waveform behavior
- All changes preserve real-time safety (no allocations in audio thread)

## [1.1.1] - 2026-01-05

### Fixed

- **UI polish improvements** - Enhanced visual layout and interactivity
  - Centered text in waveform dropdown menu for better visual balance
  - Tightened spacing between knobs and their labels/values (gap reduced from 8px to 4px)
  - Adjusted depth dial position upward by 5px for improved vertical alignment
  - Waveform visualizer now responds to depth parameter (amplitude scales with depth 0-100%)

### Technical Notes

- CSS modifications only (no C++ changes required)
- Waveform amplitude calculation: `baseAmplitude * depthNormalized` where depthNormalized = 0.0 to 1.0
- Added `.depth-knob-container` class for specific positioning control
- All changes are visual-only, no parameter behavior changes

## [1.1.0] - 2026-01-05

### Added

- **Musical division display when tempo sync is enabled** - Speed dial now displays musical rhythmic values (e.g., "1/8T", "1/4Q") instead of Hz when tempo sync is ON
  - Expanded from 6 to 16 musical divisions including:
    - Straight divisions: 1/1, 1/2, 1/4, 1/8, 1/16, 1/32
    - Triplet divisions: 1/2T, 1/4T, 1/8T, 1/16T, 1/32T (3 notes in space of 2)
    - Quintuplet divisions: 1/2Q, 1/4Q, 1/8Q, 1/16Q, 1/32Q (5 notes in space of 4)
  - Preserves musical relationship when DAW tempo changes (Option A parameter storage)
  - Hz display retained when tempo sync is OFF for continuous frequency control

### Changed

- **Tempo sync behavior** - Speed parameter now snaps to musical divisions when synced, ensuring tremolo stays locked to musical timing regardless of tempo changes
- **UI responsiveness** - Speed display automatically switches between Hz and musical notation when toggling tempo sync button

### Technical Notes

- Updated `MusicalDivision` table in PluginProcessor.cpp with 16 divisions using precise beat multipliers
- Modified WebView UI JavaScript to detect tempo sync state and format speed display accordingly
- Beat multiplier calculations:
  - Triplets: `(base_beats * 2/3)` - e.g., 1/8T = 0.5 beats * 2/3 = 0.333 beats
  - Quintuplets: `(base_beats * 4/5)` - e.g., 1/8Q = 0.5 beats * 4/5 = 0.4 beats
- No breaking changes - existing presets and sessions remain compatible

## [1.0.1] - 2026-01-05

### Fixed

- **Critical crash on plugin load** - Fixed initialization order bug that caused segmentation fault during editor construction
  - **Root Cause #1**: `setSize(600, 400)` was called in constructor BEFORE `webView` was created. When JUCE tried to resize child components, it dereferenced a nullptr causing crash at `Component::setBounds()`.
  - **Root Cause #2**: `WebBrowserComponent::goToURL()` was called in constructor before component was attached to a native window. In JUCE 8, WebKit requires valid window context for navigation.
  - **Solution #1**: Moved `setSize()` to END of constructor, after all components are created and added
  - **Solution #2**: Moved WebView navigation from constructor to `parentHierarchyChanged()` callback
  - **Impact**: Plugin now loads successfully in all DAWs (Logic Pro, Ableton, Reaper) and passes AU/VST3 validation

### Technical Notes

- Fixed component initialization order: relays → webView → attachments → addAndMakeVisible → setSize
- Added `parentHierarchyChanged()` override for safe WebView navigation
- Implemented one-time navigation guard using static flag
- Added safety checks (`isShowing()` and `webView != nullptr`) before navigation
- Exception type: `EXC_BAD_ACCESS (SIGSEGV)` at `KERN_INVALID_ADDRESS 0x0000000000000040`

## [1.0.0] - 2026-01-04

### Added

- Initial release of OuariconTremolo
- Tremolo effect with 6 waveform types (Sine, Triangle, Phasor, Noise, Square, Pulse)
- Speed control (0.1-20.0 Hz)
- Depth control (0-100%)
- Smoothing filter (0-100%)
- Pan Sync mode (stereo modulation with 180° L/R phase offset)
- Tempo Sync (locks to DAW BPM with note division quantization)
- Botanical vintage WebView UI with real-time waveform visualizer
- VST3 and AU formats
- macOS support

### Known Issues

- Plugin crashes on load (fixed in v1.0.1)
