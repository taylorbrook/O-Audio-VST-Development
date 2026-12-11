# O-Chorus Changelog

## [1.10.4] - 2026-12-11

**New dials. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- All 8 dials are now the suite's fluted dial from the shared fluted-dial module 1.2.0: fluted rim, smooth cap, ink index line, printed dot scale with larger dots at minimum, centre and maximum. The rim and cap stay still; only the index turns. It replaces the vine value arcs.
- The dials draw at 36 px at the same centres inside the unchanged 48 px click areas, so the printed scales clear the Load / Save buttons above Mix and Drive.
- Rate, Depth and Voices sit directly under the plugin title, so each keeps the 36 px size and leaves out the top (centre) dot of its scale, which would touch the title in Chinese.
- Captions, readouts and click areas do not move.

### Testing

- check-ui-labels 88 PASS (unchanged from 1.10.3); ui_tip_render_check 345 passed (unchanged); check-i18n --strict-v2 passes.
- Renders at the shipping frame (700 x 125), 1x and 4x, in en / fr / zh-Hans, at rest and in the gate state: every box outside the dials moves 0 px; the closest dot sits 1.9 px from the Load button (Mix, top dot).
- Drag, double-click value entry (readout and dial), Alt-click, the wheel and the arrow keys on Rate and Mix give the same values as 1.10.3; host values put the index at -135 / -67.5 / +135 deg for 0 / 0.25 / 1; no dot moves on hover or press.

## [1.10.3] - 2026-10-26

Windows WebView2 hardening (ui-hardening-phase0). No DSP, parameter, preset or state change; macOS behaviour and look unchanged.

### Fixed

- **Windows: the WebView2 user-data folder moved out of bare `%TEMP%`** to `%APPDATA%\Ouaricon\WebView2\O-Chorus`, created before the editor opens. `%TEMP%` is wiped by cleaners and can be locked by other processes, and the folder was shared by every plugin using it.
- **Windows: when WebView2 cannot start** (runtime missing, data folder unusable) the editor now shows a native "needs Microsoft Edge WebView2" notice with a download link, instead of JUCE's silent fallback to the legacy IE control (a "page not found" window). The effect keeps working and host automation still reaches every parameter. Same convention as O-simpleSubtractive v1.7.4.

## [1.10.2] — 2026-10-19

### Fixed

- **Clicking another dial now applies a typed value.** With a value-entry field open, pressing on a different dial left the field open and its readout frozen. The press now applies the typed value and closes the field before the new drag starts.

## [1.10.1] — 2026-10-19

### Changed

- **Double-click a dial to type a value** — Enter or click away applies, Esc cancels. **Alt/Option-click resets** a control to its default (this was double-click).
- Double-click works on the dial or its readout. Percent knobs take a percentage, Rate takes Hz, and Voices rounds to a whole count (1-8); Alt/Option-click on Voices still lands on a whole count.

## [1.10.0] - 2026-09-30

Sixteen new factory presets, and a preset list you can actually reach. MINOR
because the factory bank grows. No parameter ID, range, state or DSP change.

### Added
- **Sixteen factory presets (22 in all):** Choir Pad, Dark Thick, Eighties Poly,
  Fast Vibrato, Glassy, Grit Chorus, Mono Chorus, Parallel Wash, Seasick,
  Slow Swirl, Slow Vibrato, Spinner, Stereo Widener, Strings, Subtle Doubler and
  Tape Warble. The factory sentinel is version-stamped, so the new bank is
  written on the first load of v1.10.0.

### Fixed
- **Every preset in the list can be selected.** Root cause: the editor is
  700 x 125 px with `overflow: hidden` on `.container`, and the list opened at
  y ~33 with `max-height: 160px`. Only the first four rows were visible; the
  rest (Vibrato, Warm and every user preset) were clipped by the frame with no
  scrollbar to reach them. The list is now a column-flow grid of four rows that
  fits the frame (bottom edge at 116.5 px). More names add columns that grow
  leftward from the bar, and past 668 px the panel scrolls sideways instead of
  clipping.

## [1.9.0] - 2026-09-30

Info-tier sweep of the 2026-09-30 `CODE_REVIEW.md` (IN-01..07). MINOR because the
knobs gain keyboard control (IN-05). No parameter ID, range, state or DSP change.

### Added
- **The knobs are keyboard sliders (IN-05).** Each of the 8 knobs is focusable,
  has `role="slider"`, is named by its caption, and reports `aria-valuenow` and
  `aria-valuetext` (the readout text). Arrow keys move 1% (Shift: 0.2%),
  Page Up/Down move 10%, and Home/End go to the ends. Voices moves one count per
  key. A burst of key presses is one host gesture (200 ms debounce, shared with
  the wheel), and a key at a bound opens no gesture. Focus shows a 1 px outline,
  so no layout moves.

### Fixed
- **Host reset clears the chorus (IN-01).** There was no `AudioProcessor::reset()`
  override, so `ChorusEngine::reset()` never ran. A transport jump, bypass flush
  or offline render start could replay up to 31 ms of old audio. `reset()` now
  clears the delay lines, tone filters, LFO phase and Voices crossfade.
- **A knob drag no longer sticks after a release outside the window (IN-02).**
  The drag now uses pointer events with `setPointerCapture`, and ends on
  `pointerup`, `pointercancel` or `lostpointercapture`, so the host gesture
  always closes. The settings popover now dismisses on `pointerdown` instead of
  `mousedown`, because the new drag suppresses the compatibility `mousedown` and
  a knob press would otherwise have left the popover open.
- **The preset name follows host program changes and session restores (IN-03).**
  The page polls the current preset name at 2 Hz and refreshes the list and
  display only when the name differs, with one call in flight at a time.
- **Save… writes where the user chose (IN-04).** A save into the user presets
  folder works as before: sanitised name, and a name that would shadow a factory
  preset is refused. A save into the factory folder is refused.
  `savePresetToFile()` has no factory guard of its own. A save anywhere else
  writes that file as an export.
- Stale "Stage 1 (Foundation) - Placeholder UI" header comment in
  `PluginEditor.h` (IN-06).

### Notes
- IN-07 (a centred wet voice plays at −3 dB on stereo outputs, so Vibrato sits
  3 dB below bypass) is documented in NOTES.md and not changed. It is the
  equal-power pan law and affects every setting at Width 0. A √2 boost at
  Voices 1 only would put a 3 dB step between 1 and 2 voices.

### Testing
- Built and installed (VST3 + AU). `auval -v aufx OuCh OuDv` passes.
- check-i18n, check-ui-canon, check-ui-labels and `tests/ui_tip_render_check.js`
  (345 checks) pass.
- A throwaway real-event probe passes 19/19: ARIA, keys and bounds, the gesture
  count per drag and key burst, `lostpointercapture`, double-click reset, popover
  dismissal on a knob press, and the preset-name poll. Against the v1.8.0 page it
  fails 12/19, which covers IN-02, IN-03 and IN-05. Drag-off tracking passes on
  both, because Chromium captures the mouse implicitly. The WebView case that
  motivated IN-02 still needs a hands-on check in a host.
- Needs a DAW check: keyboard control of a knob in Logic, Save… to Desktop, and
  switching presets from the host's program menu with the editor open.

## [1.8.0] - 2026-09-30

Resolves CR-01 and WR-01..07 of the 2026-09-30 `CODE_REVIEW.md`. MINOR: WR-02,
WR-04 and WR-05 change the sound of the Voices control, high-Spread settings and
every preset with Drive above zero. No parameter ID, range or state change.

### Fixed
- **Mono and mono→stereo inserts now chorus (CR-01).** The processor had no
  `isBusesLayoutSupported`, so hosts offered mono layouts that the engine did
  not handle. Mono→mono passed the input through untouched (`numChannels < 2`
  early return). On mono→stereo the right output was cleared before the engine
  ran, so the dry signal came out hard left and the wet path was fed at −6 dB.
  The plugin now accepts mono→mono, mono→stereo and stereo→stereo, and rejects
  stereo→mono. Mono→stereo copies the input into the right channel before the
  engine. Mono→mono runs the same voices, summed unpanned. The version bump
  also refreshes Logic's per-version AU I/O cache.
- **Tone reaches its full range at 44.1/48 kHz (WR-01).** The 2026-06-30
  Nyquist clamp was `nyquist * 0.49` = 0.245·fs. That pinned the cutoff at
  10.8 kHz above +23% Tone at 44.1 kHz (+31% at 48 kHz), so Tone sounded
  different at each sample rate. The clamp is now 0.45·fs (19.8 kHz at
  44.1 kHz). The biquad is stable right up to Nyquist.
- **The Voices crossfade no longer snaps at the end (WR-02).** Phase offset and
  pan were stored once per voice and rewritten only when the 50 ms fade ended.
  So the incoming layer ran on the old count's layout and then jumped in one
  sample (about 1.9 ms of delay-tap jump at 4→8 voices and depth 0.5). Now
  each layer computes its own phase, pan and spread position, and the fade
  covers the difference.
- **A second Voices change during a fade no longer clicks (WR-03).** A new
  count restarted the fade from the old layer, which dropped the half-faded
  layer in one sample. A count that arrives mid-fade is now queued, keeping
  only the latest one, and it starts its own fade when the running one ends.
  Idle voices keep their delay lines fed, so a voice that fades in carries
  current audio rather than a stale buffer.
- **High-Spread voices modulate again (WR-04).** Spread was symmetric
  (base 10 ms ± 15 ms). Above Spread 0.667 the outer voices went below 0 ms and
  were clamped to a static 1-sample delay, which made them unmodulated,
  near-dry copies. This affected Ensemble (voices 0 and 1) and Lush (voice 0).
  Spread is now one-sided: 10 ms up to 25 ms, with every tap between 4.25 and
  30.75 ms. Spread 0, the default, is unchanged.
- **Drive is continuous from zero (WR-05).** The old curve
  `tanh((1+k)x)/tanh(1+k)` sat behind a `drive < 0.01` bypass. It jumped
  +2.4 dB at 1%, then added only 2 dB more across the rest of the knob's
  travel. It is now level-compensated, `tanh(d·x)/d` with d = 4^drive
  (negative half 4^(0.9·drive)). Small-signal gain is exactly 1 at every
  setting, and Drive 0 is still a bit-exact bypass.
  **Audible:** at matching Drive settings the wet path is 2.4–4.4 dB quieter
  than in v1.7.0 on quiet material, and louder peaks saturate harder.
- **The mouse wheel works on Voices (WR-06).** The ±0.02 step was 0.14 of a
  1/7 slot, and the snap rounded it back. Voices now steps one count per notch.
  A wheel notch at a bound no longer opens an empty host gesture.
- **Factory presets refresh on version change (WR-07).** A plugin-side "the
  directory already has files" guard returned before the preset module's
  `.factory-version` sentinel was checked, so existing installs never received
  a corrected bank. The guard is removed.

### Testing
- Built and installed (VST3 + AU). `auval -v aufx OuCh OuDv` passes, including
  the 1-channel and 1→2 render tests.
- A listening pass is still needed: Voices sweeps, Ensemble and Lush at high
  Spread, preset levels with the new Drive curve, and a mono track in Logic.

## [1.7.0] - 2026-09-26

The insect plate ran through five of the eight knob faces, and the page's
contrast figure was a false pass. `measure-ui --contrast` reported 0 of 27 text
nodes below AA because it reads the container's `#F5E6D3`. The ground actually
painted under the text is `paper1.jpg` at full opacity (mean `#C2955B`) plus
the plate. Sampled against those real pixels, knob values read 2.9–3.9:1 and
the LFO caption 2.8:1. MINOR: a visible restyle and a bundled face. No DSP,
parameter, range or state change (260924-nho Phase C, R4/R5).

### Changed
- **Illustration: one specimen, not the plate.** The sheet no longer lies
  rotated across the frame. It stands upright at 330 px, placed so its central
  specimen sits between the two knob groups, behind the LFO ring. A horizontal
  mask (zero outside x 292–408) keeps every knob face (SPREAD ends at 295,
  WIDTH starts at 406) and every caption off painted pixels. A top-edge fade
  drops the neighbouring specimens' wingtips.
- **Paper ground lifted.** The texture sits at 55% over `#F5E6D3`. On the
  sampled ground every text node is now ≥ 5.59:1 on the median pixel under its
  box, and ≥ 5.25:1 on the darkest 5%, in en/fr/zh-Hans (was min 2.83 / 1.97).
- **Palette tokens.** A `:root` block holds every colour the page uses (0
  custom properties before, 45 literal sites replaced). Names follow
  ouaricon-naturalist-001 where the value is the template's (`--bg-paper`,
  `--brown-text`). The LFO ring's SVG attributes moved to CSS.
- **Text is solid ink, never opacity-dimmed.** `--text-soft` `#4A3B2A` for
  knob captions, values, LFO and the tip title (values were `#5C4A32`). The
  0.9/0.95 opacity on the LFO caption, preset arrows, Load/Save and the gear
  is gone.
- **9 px floor.** The LFO caption goes from 8 to 9 px. `line-height: 1` holds
  its 9.00 px line box, so the ring does not move. The unused 8 px
  `.group-label` rule is deleted.
- **EB Garamond bundled** (modules/ui/eb-garamond, direct embed: 4 SOURCES,
  4 `getResource` branches). `--font-serif` leads with it, puts Georgia before
  Times and drops the bare `Garamond`. ◀/▶ now come from one face, so they are
  a matched 17×16 px pair (were 20×21 and 18.33×18 from two system faces).
  The gear keeps its own stack, because U+2699 is not in EB Garamond.

### Verification
- Geometry diff v1.6.3 → v1.7.0, en/fr/zh-Hans: no element moved vertically
  apart from the preset arrows and `.preset-bar`, whose box shrank 5 px around
  them. Load/Save and the preset name hold. The only other deltas are
  advance widths of centred captions and the title (+5.2 px) in the new face.
- `measure-ui --contrast`: 0/27 below AA, 1 → 0 under 9 px, min 5.41 → 6.10.
- `check-ui-labels` all pass (en/fr/zh-Hans). `check-i18n` all pass (44).
  fr/zh lints exit 0. `ui_tip_render_check` 345 passed.

## [1.6.3] - 2026-09-06

Six of this page's nine `font-family` declarations named `PingFang SC` and not
one of them reached it. A generic TERMINATES the font search, and Chromium
resolves a generic against the document's lang — under `lang="zh-Hans"` the
generic is already a Chinese face — so a CJK tail written after it is dead code.
Every geometry pin on this page had therefore been measured against a face the
stack does not name. PATCH: CSS font ordering and the comments that record its
measurements — no parameter, range, type or state format changed (task
quick-260906-uu7).

### This release ships versions 1.3.0 through 1.6.3

The last published build was **v1.2.3** (2026-06-30). This download carries
eight versions of work. The sections below detail 1.6.3 only, so the span is
summarised here.

- **1.3.0** — *The page speaks French.* Every visible caption keyed with an
  English and a French string, a settings gear opening a language popover, and
  the choice persisted with the session as a non-parameter property on the
  APVTS state tree.
- **1.4.0** — *Hover-help, in English and French.* Ten tooltips — the eight
  parameters, the settings gear, the language selector — plus the renderer that
  makes them visible.
- **1.4.1** — *French copy revised against the suite glossary.* 19 entries, 43
  lint findings to 0. The visible moves: DOSAGE → MIX, ÉCART → ÉTAL.,
  SAUVER → ENREG.
- **1.5.0** — *Simplified Chinese.* A third language: all 28 entries plus the
  简体中文 endonym in the selector. O-Chorus was the pilot for the suite-wide
  zh-Hans rollout.
- **1.6.0** — *A switch for the hover help.* `#tips-toggle` in the settings
  popover, persisted under `ochor.tipsEnabled`.
- **1.6.1** — *The French hover-help caption became `Infobulles`*, with every
  sentence re-agreed from feminine singular to feminine plural.
- **1.6.2** — *The language tooltip stopped enumerating the selector's options*
  — a sentence that had been false in two languages since 1.5.0.
- **1.6.3** — *Han renders in PingFang SC.* Detailed below.

### Fixed

- **The CJK tail sat after the trailing generic, so O-Chorus's Chinese rendered
  in Songti SC — a serif — not the PingFang SC its stacks asked for.** All six
  tailed declarations (`.container`, `.preset-action`, `.settings-label`,
  `.settings-select`, `.settings-toggle`, `.tooltip`) read

      Garamond, 'Times New Roman', serif, 'PingFang SC', 'Microsoft YaHei', sans-serif

  and now read

      Garamond, 'Times New Roman', 'PingFang SC', 'Microsoft YaHei', serif

  Every family the page needs is named, so the one surviving generic is a
  genuine last resort, and it is `serif` because that is this page's Latin
  design intent. The second generic was dead by construction: the first one
  ends the search.

  **Evidence, not inference.** `CSS.getPlatformFontsForNode` over CDP, the same
  probe script run before and after, six selectors × en / fr / zh-Hans. BEFORE:
  every zh-Hans Han run in `Songti SC / STSongti-SC-Regular`. AFTER: every one
  in `蘋方-簡 / PingFangSC-Regular`, zero `Songti` in the transcript. `en` and
  `fr` are byte-identical on both sides — Times New Roman throughout.
  (`measure-ui.js`'s `ff` field is the DECLARED stack string and can never
  answer this; it merely echoes the CSS that was edited.) The mechanism was
  first proved on wave 4a's tracer, quick-260904-qrc.

- **Every geometry pin was re-measured under the face that now renders, and
  every pin comment rewritten with the number that proves it.** No pin VALUE
  had to change — all seven pinned selectors held — but a stale comment that
  happens to still be true is indistinguishable from one nobody checked. What
  MOVED are measurements, all of them zh-Hans and all of them width-only:

  | measurement | before (Songti SC) | after (PingFang SC) |
  |---|---|---|
  | `.settings-select` zh intrinsic width (`width: auto`) | 64.000 px | **65.000 px** |
  | `简体中文` endonym on the zh arm | 36.000 px | **36.797 px** — now language-invariant |
  | eight `.knob-label` spans, zh | 19.61 px | **20.00 px** |
  | one three-character `.knob-label`, zh | 29.41 px | **30.00 px** |
  | `.settings-label` LANGUAGE caption, zh | 19.20 px | **19.61 px** |
  | `.settings-label` HOVER-HELP caption, zh | 38.41 px | **39.20 px** |
  | `voices` tooltip, zh | 384.0 × 51.7 px, 2 body lines | **384.0 × 64.7 px, 3 body lines** |
  | `#tips-toggle` tooltip, zh | 328.0 px wide | **334.8 px wide** |

  **No HEIGHT changed anywhere.** That is why nothing was displaced: the two
  faces give the same 13.00 px `line-height: normal` box at 9 px, so every
  `line-height: 1.1111` held at its 9.984 px pinned box in all three arms, and
  `check-ui-labels` assertion 7 reports 0 moved elements on fr and on zh-Hans.

- **The `width: 65px` pin on `.settings-select` was expected to break and did
  the opposite — it CLOSED.** The zh intrinsic width went 64 → 65, so the one
  1-px mover the pin was written to absorb no longer exists and the control is
  language-invariant on this host for the first time. The pin stays as insurance
  for a host that resolves a third face. Its comment's stated cause was already
  false: it credited the 64 to "PingFang SC", and the run was Songti SC.

- **The `v1.5.0 CJK TAIL` comment block carried four false claims.** Its census
  read "FIVE of this page's EIGHT" — a live grep finds **six of nine**;
  `.settings-toggle` arrived with the v1.6.0 settings row and the census was
  never updated. It spelled the third tail-less rule `#gear-btn` when the
  declaration is on `.gear-btn`. It closed with "Latin still resolves to
  Garamond FIRST, so English geometry is unmoved" — Garamond is not a macOS
  face at all, so Latin had been landing on Times New Roman since the block was
  written. And it described the resolution set without stating that the order
  was wrong. All four are corrected, the ordering rule is stated with its
  attribution, and the block is retitled to the version whose ordering it
  actually describes.

### Changed

- **Two more inert declarations are now documented as inert rather than
  silently trusted.** `.settings-select`'s `line-height: 1.2` computes to
  `normal` in all three arms — Chromium's UA stylesheet overrides line-height on
  `<select>` — so the v1.5.0 comment's "measured 16.00 px in both languages"
  described a declaration the engine discards; the 16 px comes from `height` and
  padding. `.settings-toggle`'s `line-height: 1.2` is a no-op for a different
  reason: the pinned box is 14.000 px and `normal` is also 14.000 px under both
  faces, so `height: 16px` is doing the work the comment credited to the ratio.
  Both declarations are **kept** — removing an inert declaration is a
  behavioural change on any host whose UA sheet does not override it — and both
  now carry the measurement that proves they are inert. Likewise
  `.settings-toggle`'s `min-width: 42px` is documented as a floor that protects
  nothing on the growth side; the button measures 42.00 × 16.00 in all three
  arms because no caption gets near it, not because of the floor.

### Known / deferred

- **The three tail-less declarations were NOT reviewed and found clean.** They
  read `Garamond, 'Times New Roman', serif`, and Times New Roman holds none of
  the glyphs they render, so the bare generic IS reached and hands each a
  different fallback — identically in all three languages, so this is the same
  mechanism, permanently, not a language defect. `#preset-prev` ◀ resolves to
  **Hiragino Mincho ProN**, `#preset-next` ▶ to **Lucida Grande**, `.gear-btn`
  ⚙ to **Menlo**. It is already visible: the two nav arrows are a matched pair
  in the markup and are not one on screen — `#preset-prev` 20.00 × 21.00 px at
  y=9.5 against `#preset-next` 18.33 × 18.00 px at y=11.0. Out of scope for
  quick-260906-uu7, which was chartered to the six tailed stacks; a candidate
  for its own task. `.preset-dropdown-item`'s resolved face is **unmeasured** —
  the probe reported no platform fonts for it on either run.

### Verification

`node scripts/check-ui-labels.js --plugin O-Chorus` exit **0**, 87 PASS / 0 FAIL,
`[7][GEOMETRY DIFF]` 0 moved elements on fr and on zh-Hans, coverage 14/14.
`node plugins/O-Chorus/tests/ui_tip_render_check.js` exit **0**, 345 passed / 0
FAIL, real zh-Hans pass. `node scripts/measure-ui.js --plugin O-Chorus --mode box
--report all` exit **0**, four screens, none SKIPPED, counts identical to the
BEFORE run (`undeclared-font: 3` · `line-height-normal: 2` · `wrap-count: 0` ·
`svg-font-attr: 0/0`). No gate fixture was changed: `plugins/O-Chorus/tests/` is
byte-unchanged.

## [1.6.2] - 2026-09-04

Closes the last four Simplified Chinese rows below the rollout's ship bar, and
removes a sentence that had been false in two languages since v1.5.0. PATCH:
tooltip copy and review flags only — no parameter, range, type or state format
changed (task quick-260904-g5l, Stage 3 ZH3-08).

### Fixed

- **`tip.language`'s body ENUMERATED the selector's options, and two of the
  three copies were false.** The `en` body read *"English or Français."* and the
  `fr` body *"English ou Français."* — both went false at **v1.5.0**, when the
  selector gained its `zh-Hans` `<option>` and nobody re-read the prose that
  counted them. Shipped that way for a day.

  The enumeration is **REMOVED, not extended.** Naming all three inside the `en`
  and `fr` bodies would put Han in them, which moves the English tooltip's own
  geometry and drags the CJK font tail onto the very baseline every gate
  measures against — and a body that counts its control's options goes stale
  again at the next language added. The selector already lists them, in their
  endonyms, which is the one form a reader recognises without knowing the page
  language.

  The `zh-Hans` sentence enumerated all three and was TRUE. It came out anyway:
  three bodies describing one control differently is exactly what let the other
  two rot unnoticed.

### Changed

- **All four zh-Hans rows below the ship bar are now `reviewed: 'bt'`, and
  O-Chorus reports 0 entries below it.** `tip.settings` and `tip.tipsToggle`
  had been queued since v1.6.0; `tip.language` joined them when its body
  changed, because the string it was back-translated at no longer existed.

  `tip.tipsToggle`'s v1.5.0 comment reserved it at `'mt'` on the grounds that
  the session that wrote a body cannot be the session that blindly reverses it,
  and named the exact command that would clear it. That reason was right and is
  now **satisfied rather than overridden** — the queued batch was run.

- **The whole 44-row table was re-read, not just the six changed rows.**
  `--emit` is table-scoped rather than ship-bar-scoped, so the batch carried all
  44; the 38 rows already at `'bt'` got a second independent reading and all
  hold. Zero drifts across the 44 triples.

### Back-translation provenance

- **forward** — `forward zh-Hans draft authored by the Stage-3 Task-2 executor (Claude Opus 4.6, GSD quick-260904-g5l), 2026-09-04`
- **reverse** — `reverse pass O-Chorus batch: blind zh->en by claude-sonnet-5 subagent, batch file only, no manifest, no plugin context, 2026-09-04`

A separate **claude-sonnet-5** subagent was handed the blinded batch file and
nothing else — no manifest, no repo access, no plugin name. All three blinding
controls fired: 44/44 ids opaque 12-hex, 0 key or plugin-name fragments in the
batch, ids returned byte-identical and in order. `--ingest` joined 44, refused 0,
0 unjoinable.

**The bar is `reviewed: 'bt'`, and `'native'` stays open.** This project has **no
native Chinese reader**. That is a disclosed quality level, not a hidden one.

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

A switch for the hover help. v1.4.0 gave this plugin a tooltip layer and no way
to turn it off; twenty of the suite's forty-three plugins already had that
switch, and this version starts closing the other twenty-three.

### Added

- **A hover-help switch in the settings popover.** `#tips-toggle`, a second
  `.settings-row` under the language selector, on the newer `#tips-toggle` /
  `label.hoverHelp` convention eight sibling plugins already use rather than the
  older `#help-toggle` spelling of the other eleven. It gates `setupTooltips`'s
  own `show()` — a delegated renderer has no bindings to unbind — and persists
  under the localStorage key `ochor.tipsEnabled`.
- **`data-tip-always` on `#gear-btn` and on `#tips-toggle`, and on nothing
  else.** Those two controls are the ones that REACH and RESTORE the help layer,
  so they keep explaining themselves while it is off. `#lang-select`
  deliberately does not carry it: it is only reachable through the gear, which
  already explained itself on the way in. `tests/ui_tip_render_check.js` [8]
  asserts that asymmetry directly — a blanket exemption would pass a
  "data-tip-always works" check just as well.
- **Five i18n keys, four of them settled roots copied rather than authored.**
  `label.hoverHelp`, `ui.on`, `ui.off` and `aria.helpToggle` take the glossary
  roots verbatim in both new languages — *Aide au survol / Marche / Arrêt /
  Activer ou désactiver l'aide au survol* from `scripts/i18n-fr-glossary.js`,
  and *悬停帮助 / 开 / 关 / 开关悬停帮助* from `scripts/i18n-zh-glossary.js`. The
  fifth, `tip.tipsToggle`, is the tooltip's own title and body.
- **`tests/ui_tip_render_check.js` section 8**, sixteen assertions over the
  switch: default ON, the flip in both directions, the knob tip disappearing and
  RETURNING, both `data-tip-always` controls surviving the gate, `#lang-select`
  staying silent, the face localized in all three languages in both states, and
  the localStorage write in both directions.

### Changed

- **`tip.settings`'s body no longer says the panel holds the interface language
  "and nothing else".** It holds two rows now. A tip that describes a panel by
  enumerating its contents has to be re-read every time the panel changes, and
  this one was one version stale the moment the row landed.
- **Two comments that asserted the opposite of the code they sat above** —
  index.html's "ONE row, because this plugin has no hover-help to toggle" and
  the settings-popover block's "ONE row. This plugin has no hover-help to switch
  on or off". Both were written at v1.3.0, both were falsified by v1.4.0's
  tooltip layer, and both survived v1.4.0 and v1.5.0 untouched. A canon line
  three authors reach around is a canon line that stops being read.

### Measured

- **The second row costs nothing.** With the popover forced open, it occupies
  **y 40..94, 170 x 54 px — byte-identical in English, French and Chinese.** Its
  top edge clears the frame's own top by 40 px in a 125 px frame, the shortest
  in the repo. The 170 px width pin, the 6 px flex gap and the 7px/9px padding
  all stand unchanged; nothing was widened to fit anything.
- **The switch's own face measures 42.00 x 16.00 px in all three languages.**
  *On* / *Marche* / *开* all fit inside the 42 px `min-width` floor, so the
  button never grows and never moves the caption beside it. The `height: 16px`
  pin is the load-bearing one: it matches `.settings-select` exactly, so this
  row is the same height as the language row whichever script renders it. Left
  unpinned, the face's line box follows the script — the same defect
  `.settings-label` was pinned against in v1.5.0 — and would have moved the
  LANGUAGE row and the popover's top edge in Chinese only.
- `check-ui-labels` reports **0 non-label elements displaced** across en / fr /
  zh-Hans, and the visible element set identical in all three.

### Decided

- **Default is ON.** v1.5.0 showed hover help unconditionally, so ON is the
  setting that leaves an existing user's plugin behaving exactly as it did.
  Default OFF would additionally have made `boot-all-uis --strict-tips` and
  `tests/ui_tip_render_check.js` measure an empty tip surface and call it
  correct. O-Polystutter ships this same control defaulting OFF; that is a
  choice its own tooltip history earned, and it is not inherited here.
- **Keyed `tip.tipsToggle`, not the bare `tips-toggle` the eight sibling
  plugins use.** Every key in this file carries the `tip.` prefix, and one
  exception is drift no lint can see.

### Known gap

- **Two `zh-Hans` entries ship at `reviewed: 'mt'`, below this rollout's `'bt'`
  ship bar** — `tip.tipsToggle`'s body (new prose) and `tip.settings`'s body
  (rewritten above). `'bt'` asserts that a second, INDEPENDENT pass, one that
  never saw the English, rendered the Chinese back and the drift was read. No
  such pass was available in the session that wrote these two strings, and the
  session that wrote them cannot be the session that blindly reverses them.
  Marking them `'bt'` would have been claiming a review that did not happen. The
  other 42 zh-Hans entries, including all four new glossary roots, remain at
  `'bt'`. Queued for the next reverse batch:
  `node scripts/i18n-zh-backtranslate.js --emit O-Chorus`.

## [1.5.0] - 2026-09-03

Simplified Chinese. O-Chorus is the pilot for the zh-Hans rollout — every
structural question the remaining 42 plugins will ask was answered here first.

### Added

- **A third language, `zh-Hans`.** All 28 entries — 18 labels and 10 tooltips
  with a title and a body each — plus the endonym 简体中文 in the selector,
  written as the numeric references `&#31616;&#20307;&#20013;&#25991;` to match
  the existing `Fran&ccedil;ais` convention. The stored session/preset property
  round-trips the BCP-47 tag through a three-branch, **pure-ASCII** C++ codec;
  not one Han character exists anywhere under `Source/**/*.{h,cpp}`.
- **Terminology from the suite glossary, not from this file.** Every English
  string that is a `TERMS` key takes that term's root rendering, settled across
  552 shared strings in Stage 1 — *Rate 速率, Depth 深度, Voices 复音数, Spread
  扩散, Width 宽度, Tone 音色, Mix 混合, Drive 驱动, Load 载入, Save 保存*. Lint
  rule Z5 holds the file to them. *LFO* ships as the English token keyed
  `sameAsEn`, so a human still has to agree with it rather than it being
  silently exempted.

### Changed

- **Character budgets: none needed, and the measurement is the point.** The
  three measured O-Chorus cells are unchanged — *depth* 62 px wrap cliff / 10 px
  = 6 characters, *save* the same 6, *spread* 50 px gate cliff / 10 px = 5 — and
  every Chinese caption fits at **2 characters**. Every one is *narrower* than
  its English original, by 0.3 to 19.7 px in the real `.knob-label` node. This is
  the exact inverse of French, where three of eight captions had to be
  abbreviated. **Chinese buys width and spends height.**
- **Three line-height pins, and one width pin.** `line-height: normal` is the
  font's own metrics, and Han faces carry taller ones: 26 elements moved on the
  first Chinese run. Each pin is the node's measured English line box over its
  font size, written unitless so it is font-independent:
  - `.knob-label` — **EN 10.00 px / 9 px → 1.1111**. Closed 24 of the 26: its
    growth to 13.00 px grew `.knob` and `.knob-container` and pushed
    `.knob-value` down 3 px on all eight knobs.
  - `.preset-action` — same 10.00 px / 9 px ratio (the LOAD/SAVE buttons went
    14.00 → 17.00 px border-box).
  - `.settings-label` — same ratio. **Assertion 7 never named this one and could
    not:** the settings popover is `hidden` at rest, so the gate cannot measure
    it. Forced open it is the identical defect. It happens not to propagate today
    only because `.settings-select` is 16 px and taller than both — luck, not
    design, since the row is `space-between` with a `nowrap` caption.
  - **The 26th mover was not a line height.** `#lang-select` measured 65 px in
    English and French and 64 px in Chinese. The three endonyms are
    language-*invariant* (27.501 / 30.489 / 36.792 px in every pass), so the
    widest option cannot explain it — with `appearance: auto` Chromium derives
    the control's intrinsic width from the **selected** option's font run, and
    the Han endonym resolves through PingFang SC a pixel narrower. Pinned to
    65 px, its existing English intrinsic, so English and French are unchanged
    and only the Chinese pass moves.

  No global `line-height` was added: a global one moves English geometry, which
  would be a regression rather than a fix.
- **CJK font tail on five of the page's eight `font-family` declarations**
  (`, 'PingFang SC', 'Microsoft YaHei', sans-serif`). The set was **measured** —
  `getComputedStyle().fontFamily` read on every node that holds or can receive a
  Han codepoint — not derived from the `[data-i18n]` list, which would have
  missed two of the five: `.tooltip` carries no keyed attribute and is filled
  from `data-tip` at hover time, and `.settings-select` holds the only Han in the
  markup. The other three took the tail: `.container` (the inherited stack),
  `.preset-action`, `.settings-label`. **The three omitted, each justified by
  what it renders:** `.preset-nav` (the glyphs U+25C0/U+25B6, whose names live in
  `aria-label` and are never rendered text), `.preset-dropdown-item` (preset
  names are the JSON filenames on disk, ASCII by contract), and `#gear-btn` (the
  single gear glyph U+2699; its tip paints in `#tooltip`). Latin still resolves
  to Garamond first, so English geometry is unmoved.
- **`tests/ui_tip_render_check.js` drives the table's own `LANGUAGES`** instead
  of a hard-coded `['en','fr','en']`, and fails rather than falling back to a
  default pair. Re-run unchanged it would have passed *vacuously* for Chinese —
  and it is the only gate that measures a tooltip against the 125 px frame.
  A second hard-coded pair was found below the first: tip heights were recorded
  only while `drivenStates.length <= 2`, so the Chinese pass rendered and
  asserted correctly while recording nothing. Its assertion 5 now gates on the
  pass **differing** from English rather than *growing*: French wraps to more
  lines, Chinese to fewer (6 tips shrank, 0 grew), so a growth assertion would
  have failed a correct Chinese table.

### Quality — read this before trusting the Chinese

- **The ship bar is an independently back-translated draft, and there is NO
  NATIVE CHINESE READER on this project.** Nobody who reads Chinese as a first
  language has looked at any string here. All 28 entries are at the second of
  three review levels: drafted, then read back against the English triple by
  triple, all 38 rows. The third level — native review — remains open and is not
  a gate. This is a *disclosed* quality level, not a hidden one; the lint prints
  the count below the bar on every run.
- **What made the back-translation independent.** The batch is emitted with the
  English deliberately withheld, and the reverse pass was run by a different
  model in a fresh session with the row **ids blinded** to `r01..r38` — an id
  like `label.depth` leaks the English word it is meant to recover. Both
  provenance strings are recorded so the bar is auditable:
  - forward: `claude-opus-5 gsd-executor forward draft, 2026-09-03`
  - reverse: `claude-sonnet-5 independent reverse pass, blind row ids r01-r38
    rejoined by orchestrator, 2026-09-03`

  The ingest tool refuses a provenance that is missing or byte-identical to the
  forward one; **both refusal shapes were fired deliberately as positive controls
  before the real run was trusted**, because a refusal that never fires proves
  nothing.
- **38 triples read: 24 exact, 14 accepted as synonyms, 0 corrected.** The
  lexical score is a sort key, not a verdict — the lowest-scoring triple of all
  38 (*Voices → 复音数 → "Voice Count"*, score 0.00) is correct, because 复音数
  states the count sense the English leaves implicit and the parameter is
  literally an integer 1 to 8. Each accepted drift and its reason is recorded in
  the `i18n.js` header.
- **≤9 px LEGIBILITY TIER — a disclosed limitation.** Han glyphs carry far more
  stroke detail into the same em than Latin, and at or below 9 px they are at the
  legibility floor. Five of this page's localized nodes render at 9 px. The suite
  **ships at parity size anyway**, because raising the Chinese size would move
  English geometry and break the zero-shift guarantee the gates enforce. Chinese
  users on this page read captions at the floor. Known, accepted, not hidden.
- **Risk A5 was NOT closed, and is not silently dropped.** The research doc's
  `line-height: normal` +30% figure was reconfirmed on the real page in Chromium
  (10.00 → 13.00 px at 9 px, exactly the predicted row), but the re-measurement
  **in the shipped WKWebView was not taken because it cannot be**: this plugin's
  WebView bridge exposes twelve native functions and no `evaluateJavascript`
  path, so nothing can read a computed style from inside the host without
  shipping a debug hook in a release build. The figure remains a
  headless-Chromium number. Recorded in `research/i18n-zh-hans-localization.md`
  §3.4 and its A5 risk row.

### Known issues

- **The lint's Traditional-only set and the glossary contradict each other on
  像 (U+50CF).** The set is derived from OpenCC as
  `keys(TSCharacters) \ keys(STCharacters)`, and that difference contains 像 — a
  standard simplified character, and the one the glossary's own root rendering
  for *pan* uses (声像). Any plugin with a Pan control will have rule Z5 *require*
  a rendering that rule Z3 then *flags*. Two drafts here tripped it and were
  reworded to 声场 / 立体声场, which is legitimate for a chorus but is a route
  around the defect, not a fix — a plugin with a Pan knob cannot reword past it.
  Reported for the rollout; not fixed here.
- **`tip.language`'s English and French bodies still name two of three
  languages** ("English or Français" / "English ou Français"), authored when the
  selector had two options. The Chinese body names all three, and the
  back-translation surfaced the mismatch. Correcting the other two means editing
  a French string a human has already signed off, which needs a French review
  pass this release does not carry.

## [1.4.1] - 2026-08-31

French copy revised. Stage N of the repo-wide i18n rollout.

### Changed

- **19 French entries revised** against the suite glossary
  (`scripts/i18n-fr-glossary.js`) and its lint, taking O-Chorus from 43 lint
  findings to 0. Six terminology moves, ten casing, eight typography, four
  grammar and register. The visible ones:
  - **DOSAGE → MIX** and **ÉCART → ÉTAL.** on the knob captions. *Mix* is what
    French DAWs show; *Dosage* was elegant French nobody else in the suite used.
    *Écart* was doing double duty for both Detune and Spread across 43 plugins,
    and the glossary gives it to Detune — Spread is *Étalement*, abbreviated
    here because the full word would widen the knob cell.
  - **SAUVER → ENREG.** on the Save button. *Sauver* is a calque; the French for
    saving a preset is *Enregistrer*, which needs a 78.52 px button against a
    62 px one, so the caption carries the standard abbreviation and the
    accessible name carries the full *Enregistrer le préréglage*.
  - **Typographic spacing throughout the tooltips** — a no-break space before
    every `%` and `;` and `:`, and between every number and its unit, so
    *0 à 100 %*, *10 ms* and *2 kHz* can no longer break across a line.
  - Four sentences repaired: *Plus de voix épaissit* → *épaississent*
    (agreement), *changée en jouant* → *changé pendant le jeu* (a gerund whose
    subject was the wrong noun), two verbs given the object French requires, and
    Drive's advice put back into the imperative the rest of the page uses.
- **`<html lang>` now follows the language selector** (canon change, all
  plugins), so assistive technology reads the page in the language it is
  displayed in.

### Notes

- `reviewed: false` still stands on all 28 entries. That flag means *a native
  speaker read this*, and none has; this pass is a second machine reading
  against a glossary and a lint, recorded in the `i18n.js` header instead.
- Nothing moved by a pixel. Every caption node on this page carries
  `text-transform: uppercase`, so lower-casing the table is invisible on screen
  — *VITESSE* and *Vitesse* both render and measure at 41.61 px — and the two
  abbreviations were chosen against the same measured cliffs the captions were.
  `check-ui-labels` reports the same zero moved elements as v1.4.0.

## v1.4.0 (2026-08-30)

### Added

- **Hover-help, in English and French.** Every one of the eight parameters now
  has a tooltip, plus the settings gear and the language selector — ten entries,
  ten `TIP_BINDINGS` rows, each with an `en` and an `fr` `{t, b}`. Hover a knob
  cell and a surface follows the cursor with the control's name and a short
  description ending in its range.
- **The renderer that makes them visible.** v1.3.0 had no `#tooltip` node, no
  `.tooltip` rule and no hover handler anywhere on the page, so authoring the
  copy alone would have shipped ten INVISIBLE strings past three green gates.
  That is not a guess — it was measured on this plugin: with `setupTooltips()`
  commented out and everything else identical, `check-i18n --plugin O-Chorus`
  reported ALL CHECKS PASS and `check-ui-labels --plugin O-Chorus` reported ALL
  CHECKS PASSED with zero FAILs, while the new render gate reported 158
  failures. `check-i18n` assertion 2 only counts bindings, `check-ui-labels` has
  no tooltip awareness at all, and `boot-all-uis` counts `aria-label` and
  `title` and never `data-tip`.
- `tests/ui_tip_render_check.js` — 240 assertions, the seat where an invisible
  tooltip becomes loud. It drives the real page at the shipping 700 x 125 frame
  read out of `PluginEditor.cpp`, hovers all ten anchors in `en`, then `fr`,
  then `en` again, and asserts the rendered title and body are BYTE-EQUAL to the
  table (not "contains" — a stale `.tip-title` passes a contains check) and that
  the tip rectangle is inside all four viewport edges every time.

### Notes

- **THE CLAMP IS THE NORMAL PATH ON THIS FRAME, AND THE NUMBER SAYS SO.** All
  20 placements (ten anchors x two languages) overflow the naive `cursor + 16`
  offset, and 17 of the 20 are outside on BOTH sides of the flip and land on the
  SECOND clamp. A renderer that flipped once and stopped would put a tooltip
  partly off-screen at 17 of 20 anchors here.
- **All eight parameters have an EMPTY `label` in the runtime dump.** Not one
  calls `withLabel()`, so `params.tsv` carries no unit and its
  `textAtMin`/`textAtMax` are raw parameter values. Seven of the eight disagree
  with what the user reads, because the page's own formatter rescales them —
  `depth` dumps `0.00 .. 1.00` and renders `50%`; `tone` dumps `-1.00 .. 1.00`
  and renders `+0%` with a formatter-added sign. Every range in the tooltip
  bodies was recovered from the `params` array at `index.html:686-693`, and
  `rate` is the only parameter whose dumped numbers could be quoted as they
  stand.
- **Not one of the eight knobs carries an id**, so all eight bindings are
  `.knob[data-param="..."]` attribute selectors walking up to
  `.knob-container`. The only id inside a knob is on the SVG arc, and
  `.knob-vine` is `fill: none` with `stroke-width: 3` — walked with
  `elementFromPoint`, 147 of 4526 points inside the cell land on it. A tip bound
  to the id would have a hover target 3.2 % the size of the cell, and one that
  changes size with the parameter value.
- **The two chrome anchors bind BARE, with no wrapper**, because `#gear-btn`
  and `#settings-popover` share `.settings-cluster`: a wrapper walk from
  `#lang-select` would resolve to the gear's anchor and show the gear's tip.
- **The focus arm is latched to the keyboard.** A mouse click on a `<button>`
  focuses it, so an unconditional `focusin` rule re-opens the tip `pointerdown`
  just hid, on top of whatever the click opened. Measured here by deleting the
  latch: clicking `#gear-btn` left a 384 x 52 tip covering the 170 x 32 settings
  popover it had just opened by **4672 px2**. `:focus-visible` is deliberately
  not the discriminator — Chromium reports it false for a programmatic
  `.focus()` after a click, so a gate driving focus directly would measure "no
  tip" and record that as correct.
- **A `pointerdown`-only guard is not enough for a knob drag**, so `drag.active`
  suppresses a show outright. A drag long enough to cross into the neighbouring
  `.knob-container` would otherwise open that neighbour's tip mid-gesture, over
  the readout the user is dragging to reach; the `pointerover` arrives AFTER the
  `pointerdown`.
- **A claim in this version's own first draft was false, and measuring it caught
  it.** The tooltip CSS comment originally said these ten bodies "would run
  10-12 lines at O-Bass's 208 px cap and none could be shown". They run four to
  five lines there, and the tallest is 90.7 px inside a 109 px well — it fits.
  What the shipped 384 px cap buys is headroom: 64.7 px tallest, 44.3 px spare
  instead of 18.3, which is the room a native-speaker review needs to lengthen a
  sentence. The comment now says what was measured.
- **Geometry: nothing moved.** `check-ui-labels --plugin O-Chorus` is identical
  before and after in both driven states, `moved=0` both, once the `#lfo-dot`
  NOTE is set aside — that dot is animated by `requestAnimationFrame` and its
  sampled position differs between two runs of the SAME tree. The `[8b]`
  inert-element count stays at **3**, not 5: the latch plus `pointerdown ->
  hide()` means the gate's state-driver click leaves no tip open. That count is
  what moved 7 -> 9 on O-Emulator with the defect present. **No geometry pin was
  added, so none is claimed and no negative control is owed.**
- The eight `.knob-value` readouts stay English forever (D-03 binds to NODES).
  A number inside a localized tooltip body is ordinary prose, so `0 to 100%`
  becomes `0 à 100 %`.
- Every French string is a machine draft, `reviewed: false`. The
  native-speaker worklist for this plugin is now 28 entries (10 tooltip,
  18 label).

### Changed

- `CMakeLists.txt` gains the `OUARICON_BUILD_TESTS` option and the
  `ouaricon_add_param_dump(OuariconChorus ...)` call, and
  `PluginProcessor.cpp` moves `#include "PluginEditor.h"` behind
  `#if JUCE_WEB_BROWSER` directly above `createEditor()` with a
  `GenericAudioProcessorEditor` fallback. The param-dump console target builds
  with `JUCE_WEB_BROWSER=0` and does not compile the editor TU, so a
  top-of-file include breaks the link. Under a normal build
  `JUCE_WEB_BROWSER=1` and behaviour is byte-identical.
- `.planning/params.tsv` — the runtime parameter inventory this version's
  ranges were reconciled against, committed alongside the wiring that produces
  it.

### Not done, deliberately

- **No hover-help on/off toggle.** Two shipped plugins have one; the other 19
  tooltip plugins do not. Adding one means a second control in the gear
  popover, a persisted preference through C++ and a `data-tip-always` bypass so
  the toggle's own tip works when tips are off — a separate pass across 41
  plugins, not a side effect of this one.
- **No preset-bar tips.** Those four controls took accessible names from their
  deleted `title=` attributes at v1.3.0 and are self-describing.
- **The gear tip describes ONLY the language selector**, because that is all the
  popover holds. O-Tapestop's wording promises a hover-help toggle this plugin
  does not have, and a tip that lies is worse than no tip.
- **The French decimal separator is left as the suite's comma** (`0,05 à
  5,00 Hz`), matching all 21 shipped tooltip plugins, and flagged as an open
  decision: O-Comp's Stage M executor kept the readout's POINT instead, on the
  grounds that the readout prints `1.00 Hz` in both languages under D-03.
  Exactly one string on this page is affected.
- **An already-open tip does not re-render on a language change.** `applyI18n()`
  rewrites the anchors' attributes; nothing re-reads them for the surface
  currently on screen. This is canon behaviour shared with all 21 shipped
  tooltip plugins — reported, not worked around.

## v1.3.0 (2026-08-29)

### Added

- **The page speaks French.** Every visible caption on the UI is now keyed and
  carries an English and a French string: the eight knob captions, the LFO ring
  heading, the two preset buttons and the new language caption. A settings gear
  in the bottom-left corner opens a popover holding the language selector, and
  the choice is persisted with the session as a non-parameter property on the
  APVTS state tree (`uiLanguage`, read back through an `isVoid()` guard — the
  XML round-trip rebuilds every property as a `var` over the attribute STRING,
  so `isBool()`/`isInt()` would be false for every saved session).
- New `Source/ui/public/js/i18n.js`, embedded in `juce_add_binary_data` SOURCES
  **and** served from a `getResource()` branch, in the same change. A file
  embedded but not served — or served but not embedded — is a 404 that presents
  as a page stuck in English and nothing else.
- Two native functions, `getUiLanguage` / `setUiLanguage`. The page PULLS once
  at init; nothing is pushed from the editor constructor, which would race the
  WebView's load.

### Changed

- **The four native `title=` attributes on the preset bar are DELETED, not
  localized.** A native `title` renders a second, untranslated OS tooltip. Their
  existing English text moved verbatim into `data-i18n-aria` accessible names —
  no hover-help prose was invented, and this plugin still has none.
- **`.preset-action` is pinned to 62 px.** The preset bar is a shrink-to-fit
  flex row flush against the header's right edge, so an unpinned button that
  grows in French drags the arrows and the preset name with it. The pin makes
  the row's geometry language-invariant; it widens the two buttons in English
  by 23 and 25.66 px, moving the preset cluster 48.66 px left inside a header
  that has ~290 px of empty middle. Nothing else on the page moved.

### Not changed

- No parameter IDs, ranges, types, defaults or DSP behaviour. All French is
  machine-drafted and flagged `reviewed: false`; no native speaker has read it.

## v1.2.3 (2026-06-30)

### Changed

- **UI legibility — darker, slightly larger text.** The knob labels/values and section
  labels used low-contrast tan/beige tones (`#8B7355`, `#a08870`) on the cream paper
  background (`#F5E6D3`), making them hard to read. Darkened to the brown family and bumped
  each text element +1px:
  - Knob values (`1.00 Hz`, `50%`…): `#a08870` → `#5C4A32`, 9px → 10px (value box 12px → 13px).
  - Knob labels (Rate/Depth…): `#8B7355` → `#4A3B2A`, 8px → 9px.
  - Section labels (MODULATION/CHARACTER) + LFO label: `#8B7355` → `#5C4A32`, 7px → 8px, opacity 0.7 → 0.9.
  - Preset bar (name/Load/Save/nav arrows): `#4A3B2A` → `#3C2F2F`, +1px, opacity → 0.95–1.0.
  - Title: 15px → 16px.
- Pure cosmetic CSS change in `Source/ui/public/index.html`; no DSP, parameter, or state
  changes. Aesthetic (vintage naturalist / paper texture) preserved.

## v1.2.2 (2026-06-30)

### Fixed

- **WR-01 — Per-voice delay collapse at high Spread.** At moderate-to-high Spread the
  per-voice base delay went negative (voice 0 at Spread 1.0 = base 10ms − spread 15ms =
  −5ms). JUCE `DelayLine::popSample` silently ignores negative delays (reuses the last
  clamped value) and `setDelay` clamps to 0, so the affected voice collapsed toward ~0ms
  and stopped modulating symmetrically — thinner, lopsided chorusing (worst on the factory
  **Ensemble** preset, voices=8/spread=1.0). Fix: clamp each voice's modulated delay to
  `[1 sample, maxDelaySamples]` before `popSample`. No crash existed (verified against
  `juce_DelayLine.cpp` — no OOB read/NaN), so this was a quality/correctness fix.
- **WR-02 — Double delay-line push during voice-count crossfade.** During the ~50ms
  voice-count crossfade both the old-count and new-count passes ran `popSample` **and**
  `pushSample` on each overlapping voice, advancing that delay line's read/write pointers
  at 2× the real sample rate and writing the input into two adjacent buffer slots — an
  audible pitch/doubling glitch on every Voices change. Fix: unified the two passes into a
  single per-voice loop that multi-taps overlapping voices (`popSample(..., updateReadPointer=false)`
  for the first tap, `true` for the last) and pushes exactly once per voice per sample.
- **WR-03 — Tone filter unstable at low sample rates.** `updateToneFilter` computed
  `1/tan(pi·cutoff/fs)` with cutoff up to 20kHz and no Nyquist guard; at sample rates
  ≤ ~40kHz (e.g. 22.05kHz/32kHz, exercised by pluginval's SR sweep) `tan()` blew up or went
  negative, pushing the biquad poles outside the unit circle → NaN/Inf output. Fix: clamp
  cutoff to `0.49 × Nyquist` before computing coefficients.

### Notes

- Root causes from the 2026-06-30 deep code review (`O-Chorus-CODE-REVIEW.md`, 3 warnings).
- No parameter IDs, ranges, or state format changed — presets and sessions load unchanged.

## v1.2.1 (2026-02-25)

### Added

- Compile-flag gated licensing module (OUARICON_LICENSING)
  - OuariconLicense manager in PluginProcessor
  - License overlay UI in PluginEditor (activation gate)
  - License status listener toggles WebView visibility
  - OFF by default for local dev builds

## v1.2.0 (2026-02-08)

### Added

- **Preset system** via Ouaricon preset-manager module
  - Factory/user preset persistence (JSON-based, stored in ~/Library/O-Chorus/Presets/)
  - Preset navigation (prev/next arrows) with dropdown menu
  - Save/load preset dialogs (native file chooser)
  - DAW session state includes current preset name
  - Program API (getNumPrograms/setCurrentProgram) for DAW preset browsing
- **6 factory presets:**
  - **Classic** — Vintage 2-voice chorus (0.5 Hz, subtle)
  - **Lush** — Rich 6-voice ensemble (slow, deep, wide spread)
  - **Shimmer** — Bright sparkling 4-voice chorus (2 Hz, bright tone)
  - **Ensemble** — Dense 8-voice string ensemble (full spread, full width)
  - **Vibrato** — Pure vibrato effect (3 Hz, 100% wet, single voice)
  - **Warm** — Warm analog-style 3-voice chorus (dark tone, high drive)

## v1.1.0 (2026-02-08)

### Added

- **Spread parameter** (0.0–1.0): Offsets each voice's base delay time across ±15ms range
  - At 0%: All voices share the same base delay (original behavior)
  - At 100%: Voices are distributed symmetrically across a 30ms delay range
  - Makes the Voices parameter audibly meaningful — more voices = richer, thicker sound
  - Inspired by classic multi-voice chorus designs (Juno-60, Dimension D)

### Root Cause

- The Voices parameter previously had minimal audible effect because all voices shared
  the same 10ms base delay time. Only LFO phase offset and tiny depth variation (0.85–1.15x)
  differentiated voices, producing nearly identical tonal results regardless of voice count.

## v1.0.1 (2026-02-08)

### Changed

- Renamed UI display title from "O-Chorus" to "Ouaricon Chorus"

## v1.0.0 (2026-02-08)

### Initial Release

- 8-voice BBD-style chorus engine with Lagrange3rd interpolated delay lines
- 7 parameters: Rate, Depth, Voices, Width, Tone, Mix, Drive
- Per-voice LFO phase offset with seeded depth variation for organic modulation
- Tanh saturation with asymmetric drive for analog warmth
- One-pole tone filter (2kHz-20kHz range)
- Equal-power stereo panning with width control
- Voice count crossfade (50ms) for click-free transitions
- Naturalist-styled WebView UI (700x250) with paper texture background
- LFO ring animation with frame-rate-independent timing
- Knob interaction: vertical drag, shift for fine control, double-click reset, mouse wheel with gesture brackets
- Cross-platform: VST3 + AU, WebView2 static linking for Windows
