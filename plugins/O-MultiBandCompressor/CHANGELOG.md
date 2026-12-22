# O-MultiBandCompressor Changelog

## [1.16.0] - 2026-12-22

**Compression no longer depends on the host's buffer size, switches no longer click, and Peak mode compresses as set.** Existing sessions will sound different; see the first two entries. No parameter, range, preset value or state format change.

### Changed

- **Compression is the same at every buffer size.** The detectors ran over the whole allocated band buffer, so whenever the host sent blocks shorter than the maximum it had announced, they were fed silence after each block and released early. Prepared for 512 and run at 128, the presets came out 1.7 dB louder (median, pink noise) and up to 4.2 dB louder than at 512. Sessions that ran on short blocks now get the full gain reduction; sessions whose blocks were always full length are unaffected by this change.
- **Peak detection holds the peak for about half a cycle** of each band's low end (10 / 2.5 / 0.5 / 0.25 ms, Low to High). The reading used to fall to zero at every zero crossing, so a slow attack with a fast release barely compressed: Low band, 60 Hz at 0 dBFS, 200 / 10 ms, 4.0 dB of gain reduction where the curve asks for 15; now 14.9. Any band with Peak/RMS below 100 % compresses more: the factory presets come out 0.4 dB quieter on pink noise (median), 2.4 dB at most. 100 % RMS is unchanged.
- A bypassed or solo-muted band keeps its detector running, so it returns with its current gain reduction instead of a stale one.

### Fixed

- **Bypass, Solo, SC Listen and M/S Mode no longer click.** Each crossfades over 10 ms. On a 50 Hz tone the largest one-sample step at the switch was 24 to 168 times the tone's own; now at most 1.02 times. An M/S Mode change carries the filter state across, so there is no filter transient; a change that arrives during a crossfade follows it.
- **More than two channels crashed the plugin, and mono in / stereo out was silent on the right.** Only mono to mono and stereo to stereo are offered now. An instance saved as mono in / stereo out may reopen in another layout.
- **A block longer than the host announced overran the heap.** Longer blocks are now processed in slices.
- **One NaN or Inf sample silenced a channel until playback restarted.** The affected block is cleared and the filters recover.

### Testing

- New gate `O-MultiBandCompressor-preset-test --robustness`: layouts, NaN/Inf recovery, short and oversized blocks, every switch at 15 phases, rapid toggling, Peak mode, heap calls on the audio thread (none). On 1.15.1 it fails and then crashes on the oversized block.
- With the peak hold disabled, all 50 presets plus Solo, SC Listen, Bypass and Auto-Makeup in all four M/S modes render bit-identically to 1.15.1 at full-length blocks.
- Preset harness 50 presets, 0 failures; `--spectrum` passes.

## [1.15.1] - 2026-12-11

**New dials. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- All 39 dials are now the suite's fluted dial from the shared fluted-dial module 1.2.0: fluted rim, smooth cap, ink index line, printed dot scale with larger dots at minimum, centre and maximum. The rim and cap stay still; only the index turns. It replaces the seed knob and its turning stem.
- The band dials draw at 32 px inside their unchanged 36 px click areas, the detector dials at 24 px inside 28 px and the Input / Mix / Output dials at 38 px inside 44 px, all at the same centres, so the printed scales clear the readouts, captions and detector titles around them.
- The 24 px detector dials use the small-dial settings (finer flutes, a 2 px index, a lighter shadow).
- The keyboard focus ring on the band and global dials sits 1 px further out (offset 4 px instead of 3) so it clears the printed scale; the detector dials keep 3 px. Colour and dotted style are unchanged.
- The index and the dots are the page's brown ink (#3C2F2F) in all four bands, instead of the old stem's brown (#5C4033); the band colours stay on the band borders and titles.
- Hovering lifts the body, cap and index only (1.05; 0.98 while pressed); the printed scale never moves. Captions, readouts and click areas do not move.

### Testing

- check-ui-labels 130 PASS, unchanged from 1.15.0; check-i18n --strict-v2 passes.
- Renders at the editor frame (900 x 640), 1x and 4x, in en / fr / zh-Hans, at rest, in all 4 gate states and with each ring dial keyboard-focused: every box outside the dials moves 0 px; the closest dot sits 1.1 px from the detector title above (HiMid SC HPF, top dot).
- Drag, double-click value entry, Alt-click, the wheel and the arrow keys on Low Threshold, HiMid SC HPF and Output give the same values as 1.15.0; host values put the index at -135 / -67.5 / +135 deg for 0 / 0.25 / 1; no dot moves on hover or press.
- Keyboard focus rings: band dials offset 4 px, 1.4 px outside the dots; detector dials offset 3 px, 1.1 px outside the dots; Input / Mix / Output offset 4 px, 1.4 px outside the dots.

## [1.15.0] - 2026-11-22

**The analyzer now reads true dBFS on a real frequency axis.** MINOR: scope accuracy and display. No parameter, range, preset, state format, i18n key or audio-path change — the analyzer only observes the output.

### Fixed

- **The trace was ~60 dB too hot and pinned to the ceiling.** `juce::dsp::WindowingFunction` normalises by default, and the FFT magnitudes were never scaled, so a 0 dBFS sine came out at +60 to +66 dB against a 0 dB top; anything above roughly −60 dBFS drew as a flat line along the top edge. Magnitudes are now scaled by 2 / Σw on an un-normalised Hann window: a 0 dBFS sine reads 0 dB, a −20 dBFS sine reads −20 dB.
- **Staircase low end.** A 2048-point FFT (23 Hz bins at 48 kHz) fed 64 log-spaced output bins, so everything below ~300 Hz drew as flat shared-bin steps. Now 8192 points (5.9 Hz) and 256 output points, with points narrower than one FFT bin interpolated at their exact frequency.
- **Trace offset from the crossover lines.** Output bin k covered [edge k, edge k+1] but was drawn at k/63 of the width — up to half a bin off the overlay's log axis. Each point is now evaluated at exactly the frequency the UI draws it at (`freqToX`).
- **The grid marked no frequency.** Eight evenly spaced vertical lines on a log axis. Lines now sit at 50/100/200/500/1k/2k/5k/10k (decades stronger), labelled along the top edge so the crossover chips never cover them, and horizontal lines every 12 dB (−24 and −48 labelled), range 0 to −72 dBFS.
- **(L+R)/2 mono sum.** Anti-phase content cancelled and a one-sided signal read 6 dB low. L and R are now analysed separately and power-averaged.
- **Choppy, laggy motion.** Non-overlapping 2048-sample frames and a symmetric 0.7 smoothing. Frames now hop at ~45 Hz at any sample rate; the display rises fast and falls at 30 dB/s, time-based.
- The spectrum hand-off could, in a narrow race, re-deliver an already-read frame (separate ready flag beside the slot exchange). The fresh flag now travels inside the exchanged slot index.
- The live canvas re-sizes its backing store if the element size or device pixel ratio changes, instead of keeping its first-frame size.

### Verification

- New gate `O-MultiBandCompressor-preset-test --spectrum` (render harness, `DSP/SpectrumAnalyzer.h` driven directly): 16/16 PASS — 0 dBFS 1 kHz at 44.1/48/96 kHz reads −0.3 to −0.6 dB at the 1 kHz point; −20 dBFS 100 Hz → −20.0; −6 dBFS 40 Hz → −6.2; −12 dBFS 12 kHz → −12.0; L-only −6 dBFS → −9.7 (power avg); anti-phase does not cancel; 60 Hz skirt strictly monotonic; ±1 octave leakage below the −72 dB floor; silence at floor. Negative control: restoring the unscaled magnitude fails 9/16 (reads +66 dB).
- Preset harness unchanged: 47 presets, 0 failures.

## [1.14.2] - 2026-10-26

Windows WebView2 hardening (ui-hardening-phase0). No DSP, parameter, preset or state change; macOS behaviour and look unchanged.

### Fixed

- **Windows: the WebView2 user-data folder moved out of bare `%TEMP%`** to `%APPDATA%\Ouaricon\WebView2\O-MultiBandCompressor`, created before the editor opens. `%TEMP%` is wiped by cleaners and can be locked by other processes, and the folder was shared by every plugin using it.
- **Windows: when WebView2 cannot start** (runtime missing, data folder unusable) the editor now shows a native "needs Microsoft Edge WebView2" notice with a download link, instead of JUCE's silent fallback to the legacy IE control (a "page not found" window). The effect keeps working and host automation still reaches every parameter. Same convention as O-simpleSubtractive v1.7.4.

## [1.14.1] - 2026-10-19

### Fixed
- **Clicking another dial now applies a typed value.** With a value-entry field open, pressing on a different dial left the field open and its readout frozen. The press now applies the typed value and closes the field before the new drag starts.

## [1.14.0] - 2026-09-26

**Every caption now meets WCAG AA and the 9px floor, and the house serif actually
renders.** MINOR: a UI pass (review R4/R5), per `.planning/quick/archive/2026-Q3/260924-nho-…/260924-nho-UI-DESIGN-REVIEW.md`.
No DSP, parameter, range, state format or i18n key changed. The knob keyboard and
ARIA handling is untouched.

### Changed

- **Palette tokens.** `styles.css` carried 202 hex literals and no custom
  property. Every literal is now one of 32 `:root` tokens, and palette washes
  use `rgba(var(--walnut-rgb), a)` triples. Tokenising alone moves no pixel.
- **AA inks** (from `ouaricon-naturalist-001`). Walnut `#8B7355` stays for
  borders and rings, and text moves off it:
  - `--text-muted #6A5641`: the Detector/Sidechain titles (3.79 → 5.46:1) and
    the empty preset row.
  - Gear and hover-help toggle: the quiet rest state is now carried by the ink,
    not by `opacity: 0.55` (2.52 → 5.46:1). The border keeps the 0.55 wash.
  - HI-MID band title `--ochre-ink #7A5C10` (4.29 → 5.27:1). The band border
    keeps `#8B6914`.
  - Active Solo/Bypass/SC Listen and Auto-Mu fills `#5E7A28 → #556B2F`: white
    text goes from 3.81 to 4.89:1. The dragged crossover chip is now olive-dark.
  - Tooltip title `--olive-ink #4E632B` (was 4.49:1 at the popover's dark end).
  - Analyzer placeholder: solid `#6A5641` instead of ink at 0.4 alpha.
- **9px floor.** Knob captions go from 8 to 9px and Detector titles from 7 to
  9px, both with the 10 / 9 line-height pin. Band columns keep 15.06px of their
  20px slack, and nothing overflows in any language.
- **Bundled EB Garamond** (`modules/ui/eb-garamond`, direct embed): 4 SOURCES
  and 4 `resourceMap` rows. `--font-serif` leads with the bundled face,
  followed by Georgia, then Times, then the CJK tail. The bare `'Garamond'`
  lead is dropped. The canvas placeholder repaints on `document.fonts.ready`
  while no live spectrum owns the canvas. The Auto-Mu toggle keeps its
  documented Arial (v1.12.0 form-4 note).
- `.plugin-container` gets `background-color` = the gradient's dark stop. It is
  invisible under the gradient. Without it, `measure-ui --contrast` fell
  through to body `#2A2A2A` and reported 109/133 labels against grey.

### Testing

- `measure-ui --contrast` (en/fr/zh-Hans, same ground both runs):
  - below AA: 7/133 → **0/133**;
  - under 9px: 40 → **0**;
  - min ratio: 2.52 → **4.94**.
- `check-ui-labels`: all pass (fr and zh-Hans geometry diff green).
  `check-i18n`: pass.
- Resolved face: EB Garamond 400/700 loaded.
- `scripts/serve-ui.js` now also reads table-form `getResource()` maps. This
  plugin is the only one that uses that form. Without it, the gate's served
  tree 404'd the font, measured Georgia, and reported 183 false French moves.

## [1.13.0] - 2026-09-25

> **This download ships v1.12.2 as well** — the previous release tag was v1.12.1.
> v1.12.2 fixed a per-band sidechain low-pass that built an unstable detector
> biquad at sample rates under 40 kHz, where a band quietly stopped compressing
> (up to 7 dB of gain reduction lost per band at 32 kHz). Full entry for v1.12.2
> is in `plugins/O-MultiBandCompressor/CHANGELOG.md`.

**Gain reduction now reads off the analyzer, not just off four strip meters.**
MINOR: one new view of a number the plugin already computed. No parameter, range,
type, state format or DSP path changed, and no new translatable string was added.

### Added

- **Per-band gain reduction drawn over the spectrum.** Four regions spanning the
  analyzer between the crossovers, each filling downward from its top edge at
  12 dB full scale, with a peak line that holds 500 ms and then falls at 24 dB/s.
  The band that is compressing is now the one you are looking at, rather than a
  strip meter three inches below the frequency it belongs to.

  Twelve dB rather than the strip meters' 24 because program material compresses
  1–6 dB, which on a 24 dB scale over a 100 px box is a 4-to-25 px sliver. Past
  12 dB the fill pins and the number keeps reading the true value.

  It is drawn as DOM, not into the spectrum canvas. `sendSpectrumData()` returns
  early unless the FFT has new data, so the canvas redraws at FFT cadence while
  gain reduction arrives on every 30 Hz tick; sharing the canvas would have
  coupled the two rates and put new code in the one path whose failure mode is a
  frozen analyzer. The regions sit in the overlay layer the crossover lines
  already use, and inherit its `pointer-events: none` — `check-ui-labels`
  classifies all 52 of them as decoration, which is the gate confirming the drag
  handles keep their pointer priority.

- **A numeric readout in each band's strip meter.** The bar it sits in was the
  only place the exact figure was not available.

- **Bypassed and solo-muted bands are hatched in the analyzer.** Both states
  already store a gain reduction of 0 (`Compressor.h:177`,
  `MultiBandProcessor.h:130`), so before this a band you had switched out of the
  signal was the same flat rectangle as a band that simply was not compressing.
  The region follows the eight existing `*_SOLO` / `*_BYPASS` toggles, so
  automation and preset loads move it too, not just clicks.

### Changed

- **The band regions move from `updateBandRanges()`.** That function is the single
  point both the 30 Hz C++ push and the live crossover drag already funnel
  through. Hooking the drag alone is the v1.4.0 mistake — it leaves host
  automation and preset loads behind, and the regions would have drifted off the
  crossovers whenever the frequencies changed from anywhere but the mouse.

### Fixed

- **A contrast defect introduced earlier in this same release.** The strip
  readout first shipped here at a resting opacity of 0.45 as de-emphasis;
  `measure-ui --contrast` read the composite at **1.32:1** against a 4.5 need.
  It now sits on a deterministic cream chip, the same device `.crossover-label`
  uses to stay readable over the analyzer, and measures **8.73:1** in all three
  languages. Without the chip the backing is whatever the `.gr-fill` gradient
  happens to be under it — between 7.95:1 over the empty meter and 3.35:1 over
  its olive stop, i.e. AA or not depending on the signal.

### Testing

- `check-ui-labels --plugin O-MultiBandCompressor`: ALL CHECKS PASSED, including
  assertion 7 (no non-label element moves between en / fr / zh-Hans at the parsed
  900 x 640 frame) and "no uncaught page error during the sweep".
- `check-i18n`: ALL CHECKS PASS. Zero new keys — every string the new nodes render
  is digits plus `dB`, identical in all three languages, which is also why
  assertion 7 holds by construction rather than by luck.
- `measure-ui --contrast`: page-wide AA shortfalls 339 → 327. The twelve that
  went are the four readouts × three languages; v1.13.0 contributes **zero**. The
  remaining 327 are the pre-existing 8 px `.knob-label` baseline, untouched here.
- Analyzer readouts are `opacity: 0` until their band compresses, so the contrast
  tool reports them `vis: false` and never measures them. Computed by hand
  instead: worst case is the readout over its own fill over the spectrum fill's
  top stop, **4.72:1**, above the 4.5 need. Stated because an unmeasured node is
  a coverage hole, not a pass.
- Geometry verified against the push: at 5.2 / 0.1 / 6.8 / 1.3 dB the four fills
  computed 34.67 / 0.67 / 45.33 / 8.67 % of an 80 % zone, which is the scale
  reproducing itself, and the band edges landed on the crossovers at 180 Hz /
  1.9 kHz / 7.2 kHz.

### Compatibility

No parameter, range, type or state-format change. A v1.12.2 preset or session
restores exactly. Bumping the version restamps the factory-preset directory's
`.factory-version` sentinel, which is the designed behaviour on every version
change.

## [1.12.2] - 2026-09-14

**The per-band sidechain low-pass could build an unstable filter below 40 kHz.**
PATCH: no parameter, range, type, state format or string changed, and nothing
rendered in English, French or Simplified Chinese is different.

### Fixed

- **A band stopped compressing at any sample rate under 40 kHz.**
  `updateSidechainFilters` treated "20 kHz or above is Off" as the upper bound, which
  is an absolute number where Nyquist is not. At 32 kHz Nyquist is 16 kHz, so any
  band whose SC LPF sat between 16 and 20 kHz built a detector biquad whose pole pair
  sits at |z| = 1.32 — outside the unit circle — and that band's detector state
  diverged.

  Nothing about this was audible as a glitch, which is why it survived. The
  divergence never reaches a sample: `EnvelopeDetector::processSample` carries the
  v1.6.1 non-finite guard, which rewrites the runaway value to zero. So the output
  stays finite, no band slams shut, nothing is NaN by the time it can be measured —
  the band simply stops seeing its own signal and quietly gives up. Measured on
  *Acoustic Guitar* at 32 kHz, gain reduction moved by up to 7 dB per band against
  the same preset with a legal corner. The guard was doing its job; it was hiding a
  defect upstream of it.

  Both detector filters now clamp their corner to 0.45 × rate; 0.45 rather than 0.5
  because at exactly Nyquist the pole pair lands *on* the unit circle. At 44.1 kHz
  and above nothing changes. Found while verifying the same code in O-Comp, fixed
  there as v1.10.1 — where, with no such guard in its envelope, the identical defect
  silenced the plugin outright.

### Compatibility

No parameter, range, type or state-format change. A v1.12.1 preset or session
restores exactly.

## [1.12.1] - 2026-09-07

**The spectrum placeholder stops advertising an internal build stage.** PATCH:
no parameter, range, type, state format or string changed, and nothing rendered
in English, French or Simplified Chinese is different.

### Fixed

- **The spectrum-analyzer placeholder canvas no longer paints an internal
  build-stage phase number below its caption.** It was a development-time marker
  that had been shipping on a user-visible surface. Wave 4d localized the
  caption above it and deferred this one as **D3** — explicitly a product
  question with no localization budget attached, so it was left exactly as found
  and recorded for the developer. This release is that decision being taken. The
  1.12.0 entry above describes the marker as it stood at that release and is
  correct history; it is not amended.
- **This closes IN-09** in `CODE_REVIEW.md` (the v1.6.0 review), which flagged
  the same string and offered two remedies. The first — drop the dev-phase
  caption — is the one taken. `initializeSpectrumPlaceholder()` itself is kept;
  only the second paint call goes.

### Changed

- **The surviving localized caption moved to the canvas centre.** Its y-offset
  was `height / 2 - 10`; the pair of lines straddled the centre and the offset
  existed only to make room for the removed line. With one line left it is drawn
  at `height / 2`. No `textBaseline` is set: this 2D context is the same object
  the live analyser lazily caches as `spectrumCtx`, and `textBaseline` is
  persistent context state, so setting it here would arm a trap for the first
  person to paint text on the live spectrum path.
- **The verification premise recorded in `js/i18n.js` was amended with the
  code.** It claimed one string-literal `fillText` call survived one line below
  the caption; after this change zero survive, so the negative grep it nominates
  is now absolute. A comment stating a permanent fact about a plugin is wrong the
  first time the plugin changes — wave 4d's own finding M3.

## [1.12.0] - 2026-09-06

**Simplified Chinese (`zh-Hans`) joins English and French.** Stage 4 wave 4d of
the suite-wide localization rollout, and this plugin was the wave's tracer.
MINOR: a third language, one new hover-help key, font and line-height work, and
a three-way language codec. No parameter, range, type or state format changed;
no English or French string changed.

### Added

- **99 rows of Simplified Chinese** — every key in both `I18N` and `LABELS`,
  plus one new entry (below). The endonym `简体中文` joins the language selector,
  written as numeric character references and copied byte for byte from a
  shipped sibling rather than retyped.
- **`canvas.spectrumPlaceholder`** — the spectrum canvas painted one hard-coded
  English phrase that no gate in this repo can see: `check-i18n` walks text
  nodes and `textContent` writes, `check-ui-labels` has no canvas awareness, and
  `measure-ui` reads computed style on elements. None of them reaches
  `fillText`. It shipped untranslated on the **French** page too, for the whole
  of the French rollout. It is now an `I18N` key with an empty body, read
  through `tr()` from the paint routine and deliberately not in `LABELS`. The
  build-stage marker painted one line below it is a product question with no
  localization budget attached and is left exactly as found.

### Changed

- **`PluginProcessor.h`'s language codec is three-way, and it was edited by
  hand.** Through 1.11.2 the `languageCode` / `languageIndex` pair diverged from
  the copy in every sibling plugin by single spaces — the return type padded one
  column short, two spaces before each parameter list — and carried no doc
  comment. A sweep keyed on the sibling text matches neither line, reports
  success, and would have left this plugin shipping a two-way codec behind a
  three-language table. The edit is proved by a grep asserting the Chinese code
  on both the encode and the decode line, never by a sweep's exit code. No
  Chinese character exists anywhere under `Source/` — what is persisted is an
  ASCII language code.
- **Seven `line-height` pins.** A Han glyph's line box under `line-height:
  normal` is roughly **30% taller** than a Latin one at the same font-size, so
  every caption leaf that inherited `normal` grew when the page went Chinese and
  the growth propagated — each of the four band headers gained 4 px, which
  walked every knob, meter and readout below it down the page.
  `check-ui-labels` named **187 moved elements** on the Chinese arm and none on
  the French one. Each pin is that leaf's own measured English line box divided
  by its own font-size, written unitless and never global, and the value is what
  English and French already computed, so neither of those arms moves.
- **Font stacks carry a CJK tail before their trailing generic.** All seven
  declared `Garamond, 'Times New Roman', serif` stacks name Times New Roman,
  which is installed, so the Latin half was already safe and each took the tail
  and nothing else. Chromium resolves a bare `serif` against the document's
  `lang`, so under `zh-Hans` the generic is already a Chinese face and a tail
  written after it is never consulted.
- **`.toggle-button` names a face for the first time.** Four `font-family:
  inherit` declarations already sat in this stylesheet; a grep of it reports a
  plugin that has had the form-control repair, and the computed census reports
  one node — `#auto-makeup` — still resolving to a bare `Arial` that no file
  here declares. Arial is kept FIRST, then the tail, so the English and French
  Latin metrics do not move.
- **`tests/i18n-states.json` drives a second state.** The single state never
  opened the preset dropdown, which carries five keys built at runtime; the
  measured node count went 975 → 999.

### Not changed, and checked rather than assumed

- **Both hover-help bodies were already true.** This is the first plugin in the
  rollout whose language body carries no enumeration of the selector's options,
  and whose settings body already names both of the popover's controls. Every
  wave before this one deleted a stale sentence here; this one read both bodies
  in full and left them. The stale-enumeration probe reads 0 on this file, and
  it read 0 before the work too.
- **The `html` element resolves to the UA default** because the page declares
  its stack on `body`. It renders no text and everything under `body`
  re-declares, so it is read, left, and recorded rather than repaired.

### Review status

Every Chinese row ships `reviewed: 'bt'` — **back-translated, not native**.
This project has no native Chinese reader, so the substitute is an independent
blind reverse pass: the Chinese was emitted with the English deliberately
withheld and the row ids blinded behind a per-batch salt, rendered back into
English by a separate model in a fresh session with repository access forbidden,
and every one of the 99 triples was read. `reviewed: 'native'` stays open and is
a disclosed quality level, printed by the lint's R1 on every run.

One row was re-authored on that evidence. The gain-reduction meter cap was first
drafted as a two-character contraction built the way English `GR` and French
`RG` are; the blind reader returned it as *"Increase/Decrease"* — the opposite
of what the meter shows. It now carries the whole phrase. A correction round
with a fresh salt, a fresh session and a **different model** returned *"Gain
Reduction"*, and corrected nothing further, so there was no round two.

## [1.11.2] - 2026-09-03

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


## [1.11.1] - 2026-08-31

French copy revised. Stage N of the repo-wide i18n rollout — a second reading of
every French string against the suite glossary (`scripts/i18n-fr-glossary.js`)
and the French lint (`scripts/i18n-fr-lint.js`). No English copy, key, binding,
selector or CSS rule changed.

### Changed

- **34 French strings revised across 31 entries** — 10 terminology, 10
  typography, 6 grammar/register, 8 meaning. The visible ones: the Release
  caption is **Relâch.** and its tip title **Relâchement** (was Relâche /
  Rétablissement — *Rétablissement* is not the French for a compressor release);
  the Ratio caption and tip are **Ratio**, not *Taux*; Bypass is **Contour.** /
  **Contournement**, not *Dériv.* / *Dérivation*; Pk/RMS is **Crête/RMS**, not
  *Crê/RMS*, which cut a French abbreviation at a vowel.
- **The Mid/Side tip names the French option faces.** It listed *Off / Mid /
  Side / Both* — the English ones. The French UI shows « Aucun », « Mid »,
  « Side », « Les deux », so the tip described a control that is not there.
- **Two tips said "mixage" where they meant the Mix knob's stage** (Output Gain,
  Output Meter). In French that reads as a DAW mixdown.
- **French typographic spacing throughout**: U+00A0 before `%`, `:`, `;` and
  `?`, between every number and its unit (*24 dB*, *200 ms*, *20 kHz*, *50 %*),
  and inside the guillemets. 42 no-break spaces, all inside French strings.
- **Grammar and register fixes**: the three crossover tips said *Faites-la
  glisser* of a masculine *point de séparation*; the Release tip said *trop lent*
  of *la compression*; Solo and Sidechain Listen opened with *Écoute*, which is
  either the familiar *tu* or a claim that a button hears.
- **A fast attack no longer "clips".** The Attack tip said *écrêtent les
  transitoires*; a fast attack brides them.
- **`<html lang>` now follows the language selector** (canon change, all
  plugins), so assistive technology reads the page in the language it is
  displayed in.

### Not changed, deliberately

- **`reviewed: false` stays false on all 70 entries.** That flag means a native
  speaker read the string. This pass is a second machine reading against a
  glossary and a lint; the header records it, the flag records them.
- **The Makeup caption stays `Compens.`** The glossary's root *Compensation*
  measures 69.23 px in a 60.16 px grid track and re-deals the three 1fr columns
  to 55.63/55.64/69.23, moving every knob inside them; the glossary lists no
  abbreviation for makeup. Reported for the glossary to grow rather than
  exempted with a `termNote` — a width constraint is not a contextual exemption.
- **`label.msMid` keeps "Mid"**, with a `termNote`: this is the M/S encoding,
  not the frequency band the glossary's *Médium* names two rows away.

## [1.11.0] - 2026-08-27

The PAGE speaks French now, not only the hover help. Every control caption,
section heading, button face and accessible name is localized; value readouts
and preset names stay English on purpose. Second plugin on canon v2, after
O-Tapestop v1.6.0.

### Added

- **38 label keys** in a new `LABELS` table in `js/i18n.js`, plus a reasoned
  `I18N_EXEMPT` list. One key per concept: the four bands share `label.thresh`,
  `label.ratio` and the rest rather than carrying four copies that could drift.
- **`data-i18n` on 77 elements and `data-i18n-aria` on 6.** The element owns its
  caption; the authored English stays in the markup as the fallback that renders
  if `applyI18n()` never runs.
- **`tests/i18n-states.json`** so the label gate opens the settings popover and
  measures the two captions and the toggle inside it.

### Changed

- **Canon v1 → canon v2** in `js/app.js`, verbatim from `scripts/i18n-canon.js`:
  `trLabel`, `applyLabel`, `setLabel`, and the `[data-i18n]` / attribute sweeps
  inside `applyI18n`. The call site did not move — it still runs from
  `initializeDeferredUI()` inside its own try/catch.
- **`updateToggleUI`'s discriminator moved to `data-state-caption="onoff"`.**
  Through v1.10.0 it asked whether the element had a `data-label` attribute;
  `applyLabel()` now WRITES `dataset.label` on every keyed element, so that
  attribute no longer separates a self-naming toggle (SOLO, BYPASS, SC LISTEN)
  from a state-showing one (Auto-MU, Hover help). Reading `dataset.label` back
  is still the documented fix for
  `pattern_js_state_updater_overwrites_html_labels` — and under canon v2 the
  mirror is in the CURRENT language rather than whichever one was authored.
- **The hover-help toggle's On/Off face and Auto-MU's are keys, not literals.**
  A literal holds one string, so switching to French mid-session restored an
  English "On". Two `setLabel()` calls behind an `if`/`else`, never a ternary in
  the argument.
- **`labelKnob` copies the caption's KEY, not its rendered text.** A borrowed
  string is stranded in whichever language was active when bindings ran; the
  knob now carries `data-i18n-aria` and re-renders inside the same sweep.
- **The preset dropdown's script-built strings go through `setLabel`** — the
  empty row, the delete confirmation and its two buttons. The confirmation
  prompt became its own `<span>`: `applyLabel()` writes `textContent`, so a key
  on the strip itself would have deleted the button row underneath it the first
  time the language changed while the prompt was open.
- **The per-item delete button carries a keyed static accessible name plus
  `aria-describedby`** pointing at that row's preset name, replacing a composed
  ``` `Delete preset ${name}` ``` literal. Canon v2's attribute sweep resolves a
  key without vars by design, and a literal written here would have been
  stranded in the previous language.
- **The `lang-select` tooltip no longer says control labels stay in English.**
  Rewritten in both languages; the half that stayed true — value readouts are
  English either way (D-03) — is stated explicitly.

### Fixed — layout, from the measured English↔French geometry diff

`node scripts/check-ui-labels.js --plugin O-MultiBandCompressor` reported **222
non-label elements moved** at the shipping 900 × 640 before any fix. D-04 forbids
an auto-shrink font and a short-variant fallback, so every fix below pins a
container or spends slack it already had.

| Moved | By | Cause | Fix |
|---|---|---|---|
| the whole page below the header | dy +27.0 | ENREGISTRER 90.1 px vs SAVE 40.6 px grew the preset bar past the header's 30.2 px of air and wrapped the 367.8 px title to two lines | `#savePreset` / `#loadPreset` pinned to 56 px; French set to the compact `Enreg.` / `Ouvrir` |
| the preset bar, brand name and gear | dx ±44.4 | same | same |
| `.preset-name-display` | — | needed to free the 22 px the pinned buttons cost | `min-width` 150 → 128; `max-width` untouched, so a long name still grows to 190 and ellipsizes |
| every band's knob grid and the knobs and readouts in it | dw +14.9, dx −7.4 | `.band-controls` is `align-items: center`, so `.knob-grid` was SHRINK-TO-FIT and its `1fr` tracks sized to the widest French caption | `.knob-grid { width: 100% }` |
| every band's button row | dw +1.2 | same shrink-to-fit shape | `.button-row { width: 100% }` |
| all five footer knobs, readouts, the select and the Auto-MU toggle | dx up to −11.8 | `justify-content: space-around` over five shrink-to-fit groups; ENTRÉE, AUTO-COMP and the widened select re-dealt the row | `.control-group { width: 100px }` |
| the M/S select | dw +19 | a `<select>` sizes to its widest OPTION and "Both" became "Les deux" | `.mode-select` `min-width: 70px` → `width: 96px` |

**One of these corrects an English bug nothing was measuring.** Each band's knob
grid rendered 126.4 px inside a 188.5 px band, so the three knobs were never on
the band's own thirds. French did not cause it; French exposed it.

`.tooltip { max-width }` is untouched at 230 px.

### Known, and left alone

- The four `<option>` elements of the M/S select are keyed but can never be
  measured by the label gate: a native `<select>` popup is UA-rendered and the
  options have no box in the document. The select itself is pinned at 96 px,
  which is the geometry that actually matters for them.
- The two sidechain-filter readouts read `Off` at 0 Hz in both languages, and
  they are the one string in `I18N_EXEMPT` worth arguing with. They are EDITABLE
  — `attachValueEntry()` opens a field over them and `parseFreq()` maps a typed
  "off" back to 0 — and D-03 forbids touching an editable readout's parser.
- Preset category headings in the dropdown come from C++ and stay English, as
  the preset names themselves do (D-02).
- All 70 French entries (32 tooltip, 38 label) are machine drafts flagged
  `reviewed: false`. `Enreg.` / `Ouvrir` were picked by MEASURED WIDTH rather
  than by meaning and should be the first two a native speaker challenges.

## [1.10.0] - 2026-08-26

Hover help now speaks French, and all of its copy moved out of the code into one
table. First plugin in the suite to be localized — it is the pattern the other
42 are being cut from.

### Added

- **A language selector, English / Français**, in a new gear popover at the top
  right. Switching re-renders every tooltip immediately, with no reload. The
  choice rides the APVTS state tree as a non-parameter property `uiLanguage`, so
  it is remembered with the session and never appears in a DAW automation lane.
  Loading a preset cannot change it — `OuariconPresetManager::loadPreset` walks
  only `preset["parameters"]` and never touches a state-tree property.
- **`Source/ui/public/js/i18n.js`** — all 32 tooltip keys in both languages, plus
  the selector-to-key bindings. Copy now lives in exactly one place. The English
  is byte-for-byte the v1.9.0 wording; this release moved it, it did not rewrite
  it.
- **`getUiLanguage` / `setUiLanguage`** native functions. The page PULLS the
  stored language once at init and never polls: it paints English synchronously
  first, so a fresh instance is never blank and never flashes the wrong language.

### Changed

- **The hover-help "?" button moved into the gear popover.** It is the same
  toggle with the same machine-wide preference file behind it — moved, not
  duplicated — now labelled "Hover help" and reading On / Off.
- **The toggle's own tooltip is one entry covering both states** instead of two
  hard-coded English sentences swapped on click. A state-dependent string
  written outside the table would have been stranded in the previous language
  the moment the selector re-rendered everything else.
- **Per-band tooltip titles are composed from the table in both languages.**
  v1.9.0 built them in JS as `` `${bandName} — ${title}` `` against a hard-coded
  `BAND_LABELS`. The four band names are now i18n keys of their own and the
  per-band entries carry a `{band}` placeholder, so French reads
  "Haut-médium — Seuil", not "High-Mid — Seuil". The joining em-dash stays a
  literal.

### Fixed

- **The settings popover was unclickable where it overlapped the analyzer.**
  `.plugin-header` and `.spectrum-section` both sit at `z-index: 1` and the
  spectrum comes later in the DOM, so it won the tie and swallowed the popover's
  pointer events — the panel rendered correctly and simply did not respond.
  Fixed the way the preset dropdown above it already solves the same tie, by
  lifting the whole header while the panel is open. Found by rendering the page,
  not by reading it.
- **`.tooltip` z-index 1000 → 10001.** The tip layer is a sibling of the header,
  and both the preset dropdown and the new popover lift that header to 9999
  while open — so a tip raised over the language selector or the hover-help
  toggle painted *behind* the panel carrying them. `max-width` is deliberately
  unchanged at 230 px: French wraps taller inside the same cap, which the
  existing vertical flip already handles.

### Notes

- **All 32 French entries are machine-drafted and flagged `reviewed: false`.**
  `node scripts/check-i18n.js` prints the per-plugin worklist for a native
  speaker. The flag is required, not optional — the gate rejects a French entry
  that does not carry it, and rejects one that is a straight copy of the English.
- Control labels, value readouts and preset names stay in English. This release
  localizes hover help only.

## [1.9.0] - 2026-08-20

Bands now engage at sensible thresholds. Two detector-level fixes, both raising
what the sidechain actually reads.

### Fixed

- **Stereo link no longer mono-sums the sidechain.** Linked mode (the default,
  M/S off) averaged the *signed* samples — `(L+R)/2` — before rectification.
  That is a mono fold-down of the detector: hard-panned content read −6 dB,
  decorrelated stereo (cymbals, wide synths, reverb — most of what lives in the
  HIMID/HIGH bands) read ~3–6 dB low, and anti-phase content was invisible to
  the detector entirely. Root cause of "bands only activate with the threshold
  really low." Each channel is now filtered on its own sidechain state
  (both filter states already existed for the unlinked path), rectified, and
  linked on the **max** of the channels — the standard stereo-link topology.
  Mono and centered content detect identically to before.
- **RMS reading calibrated +3 dB (AES-17 style).** A steady full-scale sine's
  RMS now reads its peak level instead of 3 dB under it, so the peak/RMS blend
  no longer shifts the effective threshold down as it moves toward RMS.

### Changed

- **SC Listen in linked mode is now true stereo**: each channel outputs its own
  filtered sidechain signal instead of both channels carrying the mono sum.
- **Existing presets/sessions compress somewhat harder on stereo material** —
  the detector now sees level it previously under-read (mostly HIMID/HIGH;
  the LOW band's largely-correlated content barely shifts). Parameter IDs,
  ranges, and state format are unchanged; nothing breaks loading.

### Testing

- Render harness: 47/47 active presets engage, all Init presets inert,
  order-independence clean, no non-finite output. A/B against the v1.8.0
  detector (baseline rebuilt from backup): every active preset deepens by
  ~2–3.5 dB GR with no preset changing which bands engage. On the harness's
  mostly-correlated noise bed the RMS calibration dominates the shift; on
  wide stereo program the link fix contributes more.

## [1.8.0] - 2026-08-20

All 39 dials now use the suite's house knob instead of a styled range input.

### Changed

- **The dials are the seed cross-section knob used across the rest of the suite.**
  Through v1.7.0 every control here was an `<input type="range">` dressed up as a
  flat circle, with `::-webkit-slider-thumb` and `::-moz-range-thumb` both sized to
  `0x0` — so the control itself never showed its own position. Only the text
  underneath moved, and the drag was horizontal, which is not how any other plugin
  in the suite behaves. They are now a `<div class="knob">` with a rotating
  `.knob-stem`, ported from O-ReverseDelay: twenty alternating cream and tan wedges
  under an outer ring, with a brown stem sweeping −135° to +135°.

  The palette needed no translation — O-ReverseDelay's knob colours are the same
  seven this stylesheet already used, and the unused `.placeholder-circle` rule in
  it was already this exact ring formula. The house knob had been designed into
  this plugin and never wired up.

  Geometry is deliberately *not* ported. O-ReverseDelay's knob is 56 px; four band
  columns with three knob rows have to fit 900×640 here, so the three established
  sizes (36 / 28 / 44 px) are kept and only the face changes. Stem lengths are set
  per size to land at about 85% of each radius.

### Added

- **Drag, wheel and keyboard.** Vertical drag, 220 px for the full sweep, held with
  `setPointerCapture` so the pointer leaving the knob mid-drag does not drop it.
  Shift drags five times finer. Wheel and arrow keys step 0.02, and the knobs are
  focusable with `role="slider"`, carrying `aria-valuenow`/`aria-valuetext` and
  borrowing their name from the caption beside them.

  The drag ends on `pointerup`, `pointercancel` *and* `lostpointercapture`, and the
  handler is idempotent. All four paths can fire, and a drag released outside the
  window that never closed its gesture would leave the host writing automation for
  a parameter nobody is touching.

- **Double-click a readout to type a value.** Enter or clicking away commits, Esc
  cancels, and text that cannot be read is discarded without ever writing the
  parameter. Frequencies take a `k` suffix ("1.5k"); a bare number is always Hz,
  because on a knob reading "1.2 kHz" someone typing "440" means 440 Hz. "Off"
  works on both sidechain filters, "Peak" and "RMS" on the detector blend.

  Typed values convert through the live `start`/`end`/`skew` the WebSliderRelay
  pushes up from C++, not through the display formulas, so entry cannot drift from
  the real ranges. Text left untouched is never written back — the readouts are
  rounded, so committing an unedited field would otherwise quantise the parameter
  to whatever the display had rounded to.

- **Alt/Option-click resets a knob to its default**, read from the APVTS through a
  new `getParameterDefaults` native function. Sent normalised, which is what
  `getDefaultValue()` already holds and what the page consumes, so the round trip
  is exact with no skew inversion in between. A hardcoded JS table would have
  drifted silently the moment a range moved, and only on the skewed parameters —
  the same bug O-Prism carried unnoticed for about twenty versions.

### Notes

The readout formatters are untouched. They were correct and working, and rewriting
them onto `getScaledValue()` is a separate change with its own regression surface;
value entry does not depend on them.

## [1.7.0] - 2026-08-19

Twenty-five more factory presets (50 total), and a categorised preset browser to
make a bank that size navigable.

### Added

- **Preset categories.** The browser now groups presets under seven headings — Init,
  Mastering, Mix Bus, Corrective, Instruments, Voice, Creative — plus a User group
  that appears once something has been saved. Headings stick to the top of the list
  while their group scrolls.

  The category lives in this plugin's own preset table, not in the shared
  `OuariconPresetManager`, so the twenty-odd other plugins vendoring that module are
  untouched. It is deliberately *not* written into the `Factory/*.json` files either:
  it is recovered by name lookup, so a hand-edited or renamed preset file cannot carry
  a stale category around. Anything absent from the factory table reports as "User",
  which is exactly the set that should have a delete button — so the dropdown no
  longer needs its old per-name `isFactoryPreset()` fan-out (N native round trips on
  every list change) and makes one `getPresetCategories()` call instead.

- **◀ / ▶ now walk the grouped order.** They previously stepped through
  `getPresetList()`'s flat alphabetical order, which was also the dropdown's order, so
  the two agreed. Grouping breaks that agreement, and the buttons have to follow what
  the user can see — otherwise ▶ from the last Mastering preset lands in the middle of
  Instruments. Navigation is now driven from the same flattened group order the
  browser renders.

- **Twenty-five presets.**
  - *Init* (2): **Init 3-Band** (XOVER3 parked at 16 kHz, high band bypassed),
    **Init Wide Bands** (80 / 700 / 6000 — an octave below the stock split in each
    position, so a bass fundamental sits inside the low band rather than straddling a
    crossover).
  - *Mastering* (4): **Streaming Loudness**, **Club Master** (90 Hz low crossover,
    3.5:1 — an uncontrolled sub is what actually distorts on a big rig), **Vinyl Prep**
    (deliberately asymmetric: 4.5:1 low and a filtered 3:1 top, the two things that
    damage a cutter head, with the mids left near-alone), **Mid Focus Master** (M/S
    Mid — the mirror of *Wide and Controlled*).
  - *Mix Bus* (6): **Drum Bus Glue** (the slow, RMS counterpart to *Drum Bus Punch* on
    the same source), **Guitar Bus**, **Synth Bus**, **Percussion Bus**,
    **Orchestral Bus**, **Room Mic Bus** (low thresholds plus auto-makeup, which lifts
    the tail toward the transient rather than the reverse).
  - *Corrective* (2): **Plosive Control** (0.5 ms at 8:1 — not *Low End Control* with a
    faster attack; that one levels the bass region, this catches a single blast of air
    and releases in 60 ms), **Sub Rumble Control** (XOVER1 at 45 Hz so the band holds
    rumble and not the bass fundamental).
  - *Instruments* (3): **Kick Drum**, **Snare Drum**, **Upright Bass** (20-25 ms and
    RMS-led where *Bass Tighten* is 8 ms and peak-led, because an upright's level
    varies with stopping position rather than pick attack).
  - *Voice* (3): **Lead Vocal Tight**, **Backing Vocal Stack** (gentler overall but the
    de-esser stays strong — stacking makes sibilance worse, not better, as every double
    lands its "s" slightly apart), **Dialogue Leveller**.
  - *Creative* (5): **Pumping Bass**, **Lo-Fi Squash**, **Telephone Squeeze**,
    **Mid Side Slam** (M/S Both), **Dark Tilt**.

### Changed

- **The harness's "should be inert" check keys off the Init category, not the name
  "Init Flat".** Any Init preset added later is covered without the harness learning
  its name; the flip side is that an Init preset that ships a ratio above 1:1 now fails
  there instead of passing as an ordinary working preset.

- **The dropdown's max height is 420px, up from 260px.** Fifty presets across seven
  groups did not fit; the editor is 640px tall and the bar sits at the top, so the open
  list still clears the bottom edge.

- **The delete-confirmation strip is now pinned to the top of the list.** It is
  prepended into the scrolling container, so with a 50-entry list the confirmation for
  a delete button well below the fold used to render off-screen — which reads as
  nothing having happened.

### Fixed

- **`.preset-dropdown-header` was dead CSS.** Defined in v1.5.0, never referenced by
  `app.js`. Its styling is now what `.preset-group-heading` uses, with the background
  changed from `rgba(139,168,112,0.25)` to the same olive pre-composited onto the
  dropdown's parchment — a translucent heading lets the rows it is pinned over show
  through it.

### Testing

- The preset harness passes 50/50 with zero failures, and the reverse-order pass
  reports every preset identical in both directions. Every preset that existed in
  v1.6.0 measures byte-identical gain reduction to its v1.6.0 baseline, so none of the
  existing sounds moved.
- Two new presets were retuned after their first harness measurement, which is what the
  harness is for:
  - *Sub Rumble Control*, authored at -40 dB / 8:1 on the band-level staircase,
    measured 31 dB of gain reduction — a gate, not a control. The staircase is
    calibrated for bands carrying program material and this one is not: below 45 Hz
    there should be almost nothing, so the threshold has to sit above the noise floor
    of a clean recording. At -22 dB / 6:1 it measures 14.4 dB, in line with the rest of
    the Corrective group.
  - *Dark Tilt*'s high band, at -42 dB / 8:1, measured 27 dB and was therefore
    compressing continuously — a fixed tilt wearing a compressor's clothes, and the
    exact behaviour its own comment claimed it avoided. At -32 dB / 5:1 it measures
    16.7 dB and actually tracks the material.
- Grouping, the ◀ / ▶ walk order and the sticky headings were verified in a browser
  against a stubbed JUCE backend, with the fixture generated from the C++ table so the
  test cannot drift from it: 3 / 8 / 7 / 9 / 11 / 5 / 7 factory presets per group,
  delete buttons only under User, and ▶ from the last Init preset landing on the first
  Mastering preset rather than the next name alphabetically.
- `auval -v aufx OMbc OuDv`: PASS. `pluginval --strictness-level 10`: SUCCESS.
## [1.6.1] - 2026-08-19

Resolves the Critical and all five Warning findings from the 2026-08-19 deep code
review (CODE_REVIEW.md): CR-01, WR-01..WR-05. No parameter, preset, or state-format
changes.

### Fixed

- **M/S "Both" mode was not independent mid/side compression (CR-01).** Mode 3 sent
  the [mid, side] buffer through the same stereo-linked path as L/R. The linked
  detector averages its channels, and (M+S)/2 = ((L+R)+(L−R))/(2·√2) = L/√2 — the
  detector was the left channel only, so a right-only signal produced zero gain
  reduction. The single computed gain applied to both M and S is algebraically the
  same as applying it to L and R, i.e. not M/S processing at all. Root cause: no
  unlinked detector topology existed. `Compressor` now has a per-channel
  (dual-mono) path — per-channel envelope detectors, gain-reduction ballistics,
  sidechain filter state, and makeup state — selected by a `linkedDetector` flag
  that only "Both" mode clears; every other path is element-[0]-only and
  bit-compatible with v1.6.0. The band meter reports the deeper of the two
  channels. Verified by probe: right-only noise now drives −16..−29 dB GR
  (previously exactly 0), and a quiet-mid/loud-side signal's output side/mid ratio
  collapses from 45:1 to 2.1:1 (shared-gain behaviour would keep 45:1).

- **Meters and crossover lines froze on comma-decimal host locales (WR-01).** The
  three 30 Hz UI pushes (`sendGainReductionMeters`, `sendInputOutputMeters`,
  `sendCrossoverPositions`) built their JavaScript with
  `juce::String::formatted("%f", …)`, which routes through `vswprintf` and honours
  `LC_NUMERIC` — a comma-decimal locale (several Windows hosts) emitted
  `updateGainReductionMeters(0,500000, …)`, a JS syntax error on every tick, and
  all meters silently stopped. Now built with locale-independent
  `juce::String(value, digits)` concatenation, matching `sendSpectrumData`.

- **Mid/Side modes mirrored the stereo image near each crossover (WR-02).** The
  processed channel exits the crossover carrying its AP(f1)·AP(f2)·AP(f3) all-pass
  rotation (each LR4 pair sums to a 2nd-order all-pass); the passthrough channel
  carried none, so around each crossover the two sat ≈180° apart and the M/S
  decode swapped L and R even at 1:1 ratios. The passthrough channel now runs
  through a matching chain of the same three all-passes (new `PhaseMatchChain`,
  corners clamped identically to the crossover's via the shared
  `CrossoverNetwork::clampCrossoverFrequencies`).

- **Parallel (Mix < 100%) combing (WR-03).** The dry path was captured before the
  crossover, so at intermediate Mix settings the un-rotated dry signal cancelled
  against the wet path's all-pass rotation wherever the chain's phase passed −180°
  — multiple notches, deepest near 50% (the shipped Parallel Crush preset at 35%
  bakes this in). The dry copy now runs through the same `PhaseMatchChain` before
  `pushDrySamples`, so dry and wet sum coherently at every Mix value.

- **Makeup and Auto-Makeup gain stepped at block boundaries (WR-04).** `makeupDB`
  was latched once per block and applied per sample unsmoothed — audible zipper on
  Makeup knob turns and a hard multi-dB click when toggling AUTO_MAKEUP. Total
  makeup (manual + auto) is now one-pole smoothed per sample (~15 ms), snapping on
  the first sample after prepare/reset so sessions don't open with a fade-in.

- **A single NaN input permanently disabled a band's compression (WR-05).** One
  non-finite sample entering `EnvelopeDetector`'s sliding RMS sum could never be
  subtracted back out; `rmsSum` stayed NaN, `GainComputer` returned 0 GR forever
  (`std::min(0, NaN)` → 0), and the band silently stopped compressing until the
  next `prepareToPlay`. The detector now zeroes non-finite inputs at entry and
  self-heals a poisoned accumulator by rebuilding the window from silence. This is
  the codebase's documented envelope-follower sticky-NaN pattern.

### Testing

- Preset render harness: 47/47 real presets engage, load-order-independence pass
  clean across all 50. ("Init 3-Band" / "Init Wide Bands" flags come from the
  parallel v1.7.0 preset work's on-disk factory set — 1:1-ratio init templates,
  inert by design, not part of this branch's 25-preset factory list.)
- CR-01 behavioral probe (right-only detector visibility, mono engagement,
  channel-separation ratio): 3/3 pass.
- auval (aufx OMbc OuDv): PASS.

## [1.6.0] - 2026-07-23

Nine more factory presets (25 total), and a sidechain-filter bug found while
verifying them.

### Fixed

- **Per-band sidechain HPF and LPF could silently stay off when the parameter
  asked for them.** `Compressor::updateSidechainFilters()` set `scHPFEnabled = true`
  only inside its "the frequency changed" branch. When the requested frequency was
  above zero *and* equal to the cached `currentSCHPFFreq`, neither branch ran and the
  enabled flag kept whatever value it already had — so any path that had previously
  disabled the filter left it disabled while the UI showed a frequency. Same hole in
  the low-pass branch.

  Reachable with a single knob: set SC HPF to 100 Hz, turn it down to Off, then back
  to 100 Hz — the filter stayed off. It also fired on every preset switch, because
  `currentSCHPFFreq` survives the switch, which is how it was found: presets showed
  3–4 dB of different gain reduction depending purely on which preset had been loaded
  before them.

  The enabled flags are now derived from the requested frequency on every call, and
  only the coefficients are recomputed conditionally.

- **Sidechain coefficient updates no longer allocate on the audio thread.**
  `Coefficients::makeHighPass`/`makeLowPass` return a newly heap-allocated
  ref-counted object; they ran inside `processBlock` on every sidechain frequency
  change (any knob move or automation ramp). Now uses `ArrayCoefficients`, which
  returns a stack `std::array`, assigned through
  `Coefficients::operator=(std::array)`. `prepare()` seeds both filters with a real
  biquad so that assignment reuses already-allocated storage rather than growing it.

  Note for anyone touching this again: `Coefficients` stores **5** normalised values,
  not the 6 raw ones `ArrayCoefficients` returns — `assignImpl` drops `a0` and divides
  the rest by it. Copying the array over `getRawCoefficients()` writes unnormalised
  coefficients and overruns the logical size.

### Added

- **Three more harshness presets.** *Cymbal Sizzle Control* (7 kHz+, peak detection,
  1 ms attack, for overhead and hat wash), *Nasal Honk Control* (crossovers at 800 Hz
  and 2 kHz put the high-mid band exactly on the honky region; deliberately slower
  than the other harshness presets because honk is a sustained resonance rather than a
  transient) and *Amp Fizz Control* (3.5 kHz+ with a 10 kHz sidechain low-pass, so the
  band responds to amp-sim fizz rather than being held down by genuine air).

- **Six instrument presets.** *Electric Guitar*, *Piano* (widest dynamic range of
  anything here, so every band is gentle with a wide knee), *Strings Ensemble* (the
  slowest preset in the set — 40–60 ms attacks so the bow articulation is never
  clamped), *Brass Section* (the 1–4 kHz blare band is the aggressive one), *Mallet
  Percussion* (25–35 ms attacks let the mallet strike through; what is controlled is
  the ring after it) and *Woodwind Breath* (gentle body bands, with the work happening
  above 5 kHz where breath and key noise live).

- **Order-independence check in the preset harness.** It now measures every preset a
  second time in reverse order and fails if any band differs by more than 0.01 dB.
  This is the check that caught the sidechain bug above, and it guards against any
  future DSP state that survives a preset switch.

### Changed

- The version is now set once as `OMBC_VERSION` in the plugin CMakeLists and consumed
  by both the plugin and the test harness. The harness previously repeated it as a
  literal, and a stale value there would restamp the real factory-preset directory
  with the wrong `.factory-version`.

### Testing

- `auval -v aufx OMbc OuDv` — PASS
- pluginval strictness 10 — SUCCESS, 3 consecutive runs
- Preset harness: 24 presets active, Init Flat correctly inert, 0 failures, no
  non-finite output, **all 25 presets identical in forward and reverse order**
- All 25 factory `.json` files regenerated by the installed binary

## [1.5.0] - 2026-07-22

Adds preset management with 16 factory presets, and puts on-screen controls on
three per-band parameters that previously had none.

No parameter IDs, ranges or types changed. Sessions saved by v1.4.x and earlier
restore unchanged — the state is still the APVTS tree under the same tag, now with
one extra `currentPreset` attribute that older saves simply do not carry.

### Added

- **Preset bar in the header** — previous / next, a clickable name that opens the
  preset list, and Save / Load buttons that use the native file dialogs. Presets
  live in `~/Library/O-MultiBandCompressor/Presets/` under `Factory/` and `User/`.
  Factory presets are read-only; user presets carry a delete button in the list,
  behind an in-DOM confirmation. (`window.confirm()` is a silent no-op in some JUCE
  WebView backends, so the module's `onConfirmDelete` hook is supplied rather than
  relying on the fallback.)

  Uses the shared `preset-manager` module (v1.0.5) via `ouaricon_add_module`, so
  the plugin picks up module fixes automatically rather than through a vendored copy.

- **16 factory presets.** Mastering and bus: Init Flat, Mastering Glue, Transparent
  Master, Loud and Punchy, Warm Tape Glue. Corrective: Low End Control, Mud Tamer,
  De-Esser Vocal, Harshness Tamer. Instrument and bus: Vocal Bus, Drum Bus Punch,
  Bass Tighten, Acoustic Guitar, Podcast Voice. Effect: Parallel Crush, Wide and
  Controlled (M/S Side).

- **Per-band Detector / Sidechain controls.** `*_PEAK_RMS`, `*_SC_HPF` and
  `*_SC_LPF` have existed since the plugin shipped and were fully wired into the
  DSP, but had no control in the UI — they were reachable only through host
  automation. Each band now carries them in a sub-group below the six gain-stage
  knobs, separated by a rule because they shape what the compressor *hears* rather
  than what it does about it.

  Their readouts are driven by `SliderState.getScaledValue()`, so the displayed
  value comes from the real C++ `NormalisableRange` instead of a range restated in
  JavaScript. The six existing knobs keep their current formulas — those readouts
  are correct and rewriting them carries regression risk for no gain.

- **Factory preset verification harness** (`tests/render-harness`, off by default,
  build with `-DOUARICON_BUILD_TESTS=ON`). Loads each factory preset, renders
  correlated stereo pink noise, and reports the gain reduction every band actually
  reaches. This is what the preset values below were tuned against.

### Changed

- Plugin window is 900×640, up from 900×600, to seat the new per-band knob row
  without crowding the band columns. `.plugin-container` in `styles.css` and
  `setSize()` in `PluginEditor.cpp` must stay in agreement.

- `getStateInformation` / `setStateInformation` now route through the preset
  manager so a session remembers which preset is loaded.

### Preset design notes

**Thresholds follow a band-level staircase.** Threshold here is measured on the
*band* signal, not the full-range input, and in a mix balanced to roughly
−12 dBFS RMS the 8 kHz+ band typically sits 25–30 dB below the low band. A preset
using one threshold across all four bands would squash the lows and never engage
up top. The four values step down about −20 / −24 / −30 / −38 and shift from there
per application.

**Values are authored in engineering units, not normalised fractions.**
`FactoryPresetDef` stores normalised 0–1 values, but `ATTACK`, `RELEASE`,
`XOVER1/2/3` and `SC_HPF`/`SC_LPF` all carry a skew of 0.3. Writing the fractions
by hand would recall those parameters 10–30× wrong — a hand-written `0.3` for the
de-esser's 0.3 ms attack would have produced 4.0 ms. The table is therefore written
in dB / ms / Hz / ratio and converted through each parameter's own
`NormalisableRange` via `convertTo0to1()` in `buildFactoryPresets()`.

**Solo and SC Listen are never engaged in a preset.** Both are audition states; a
preset shipping either one would mute or replace the mix the moment it loaded.

**Where the invisible-until-now parameters are used.** Peak detection (`PEAK_RMS`
at or near 0) on de-essers and plosive bands, where an RMS window would average the
sibilant away; RMS-leaning detection (70–85) on the glue and levelling presets.
`SC_HPF` at 25–30 Hz on low bands so inaudible subsonic energy does not pull a
whole band down. `SC_LPF` at 11–12 kHz on the de-esser bands so cymbals and air do
not hold the de-esser open.

### Testing

- `auval -v aufx OMbc OuDv` — PASS
- pluginval strictness 10 — SUCCESS, 3 consecutive runs
- Frontend rendered in a browser against a JUCE-bridge stub: no console errors, all
  56 readouts correct, no band column overflows its height, preset dropdown escapes
  the header stacking context, load / next / previous / delete-with-confirmation all
  verified end to end
- `withNativeFunction` vs `getNativeFunction` diffed: no bridge gaps
- All 16 factory `.json` files decode back to their authored engineering values;
  all 56 parameters present in each; no solo or SC-listen engaged; all values in [0, 1]
- Preset harness: 15 presets active, Init Flat correctly inert, 0 failures, no
  non-finite output. Single-purpose presets engage exactly their intended band
  (De-Esser Vocal high only, Harshness Tamer high-mid only, Low End Control low
  only, Mud Tamer low-mid only), and peak gain reduction rises monotonically with
  intended density: Transparent Master −2.6…−4.6 dB, Mastering Glue −4.9…−7.6,
  Warm Tape Glue −6.3…−12.7, Loud and Punchy −9.3…−14.7, Parallel Crush −30.8…−33.9.

  Three presets were retuned on the strength of those numbers: Vocal Bus and
  Podcast Voice had their low crossover moved to 120 Hz with a gentler low band, so
  a male fundamental (roughly 85–180 Hz) sits in the RMS body band rather than under
  the fast plosive band; Acoustic Guitar's low band went from 4:1 at −26 dB to 3:1
  at −22 dB, having hollowed out the 82 Hz low E and the ~100 Hz body resonance.

  Caveat on reading those figures: pink noise is continuously dense, so it is a
  worst case for bands deliberately designed to stay dormant on real material. The
  vocal low bands still read −15…−17 dB against noise; on speech, where there is
  little below 120 Hz except plosives, they engage far less. The figures are most
  useful as a relative ordering, not as absolute expectations.

## [1.4.2] - 2026-07-22

UI-only release. No DSP, parameter, or state-format changes — presets and
automation load unchanged.

### Fixed

- **The three buttons under each band now say what they are: SOLO, BYPASS and
  SC LISTEN.** Until now all three showed the word "Off" (or "On" once engaged),
  so a band's button row read "Off Off Off" and nothing on screen distinguished
  solo from bypass from sidechain listen. The only way to tell them apart was to
  hover for a tooltip or to click one and listen.

  Root cause: `updateToggleUI()` in `app.js` was shared by every toggle in the
  plugin and unconditionally rewrote the button's text to "On"/"Off" on bind and
  on every state change. The `S` / `B` / `SC` glyphs authored in `index.html`
  were therefore overwritten the moment the UI connected to the backend, and had
  never actually been visible in a DAW.

  Each band button now carries its own name in a `data-label` attribute, and
  `updateToggleUI()` keeps that name instead of relabelling. Engaged state is
  shown by the existing `.active` styling — the olive fill the buttons already
  had — which is now the sole indicator rather than a redundant one. The global
  Auto-MU toggle has no `data-label` and is unchanged: it sits beside its own
  "AUTO-MU" caption, so On/Off is the informative thing to show there.

### Changed

- **Band buttons size to their text** instead of a fixed 28 px square. The row
  measures 163 px inside a 189 px band column, so it stays centred with room to
  spare and the panel does not reflow. `white-space: nowrap` keeps "SC LISTEN"
  on one line; the buttons also inherit the panel's Garamond stack, which the
  browser default button font had been overriding.

- **`aria-pressed` now tracks each band button's state.** Engaged/disengaged is
  conveyed by fill colour alone now that the text is a fixed label, so the state
  is exposed to assistive technology explicitly.

### Testing

Verified in a browser against a stubbed JUCE bridge at the plugin's real 900×600
size: all four bands render an identical single-line row with no overflow, the
labels survive toggling on and off, `.active` and `aria-pressed` both track
state, and the Auto-MU toggle still reads On/Off. Built clean and validated with
auval.

## [1.4.1] - 2026-07-22

UI-only release, following on from the v1.4.0 tooltip work. No DSP, parameter, or
state-format changes — presets and automation load unchanged.

### Added

- **"?" button in the header to switch the tooltips off and on.** The hover help
  added in v1.4.0 is useful while learning the plugin and gets in the way once you
  know it, so it is now switchable. The button sits to the right of the Ouaricon
  mark: filled olive when help is on, a quiet outline when it is off.

  The setting is stored **outside** the plugin state, in a machine-wide preference
  file (`~/Library/Application Support/Ouaricon/O-MultiBandCompressor.settings` on
  macOS, `%APPDATA%\Ouaricon\` on Windows), read through two new WebView native
  functions (`getTooltipsEnabled` / `setTooltipsEnabled`). Keeping it out of the
  APVTS is deliberate: tooltip visibility is a preference about *you*, not about a
  mix, so every instance agrees on it, it survives DAW restarts, and loading
  somebody else's preset can never switch your help text off. It is written through
  on every click rather than left to the auto-save timer, so a force-quit does not
  lose it.

  Defaults to **on**, matching v1.4.0 exactly for anyone updating.

  The "?" keeps its own tooltip while help is switched off — the control that turns
  the tips back on has to be able to explain itself — and re-shows that tip in place
  straight after a click, so the new state is confirmed without moving the mouse.

### Fixed

- **Tooltips near the right edge of the window wrapped into a narrow ribbon.** The
  positioner measured the tip, then set `left`; because a fixed-position box with
  `width:auto` shrink-to-fits whatever space remains to its right, applying a
  near-the-edge `left` afterwards re-wrapped the copy and re-flowed it taller than
  the measurement it had just been placed from. The header "?" button, as the
  right-most control in the interface, rendered its tip 70 px wide instead of 230.

  Root cause: `showTooltip()` took a single `getBoundingClientRect()` at the tip's
  *previous* offset and treated that width as final. It now releases the width,
  measures from `left: 0` where the full viewport is available, pins the measured
  width in px so the box cannot re-flow, and only then measures height and places
  the tip. Present since v1.4.0; it went unnoticed because every other control sits
  far enough inboard that the squeeze was small.

### Testing

- Browser harness against a ~20-line JUCE-bridge stub at the true 900×600 plugin
  size (see `pattern_module_toplevel_init_tdz` — build/auval cannot see a dead
  WebView UI): toggle off suppresses every control tip, the "?" keeps its own,
  toggle on restores them, `setTooltipsEnabled` is called once per click and *not*
  on the start-up read.
- Tooltip-geometry regression sweep across 11 controls spanning all four corners
  (header button, far-left knob, far-right knob, all three crossover handles, both
  level meters, a GR meter, a band header, the analyzer): all now measure the full
  230 px, sit fully on-screen, and flip above/below correctly.
- JS↔C++ bridge diff: both `getNativeFunction` names in `app.js` have matching
  `withNativeFunction` registrations in `PluginEditor.cpp` (see
  `pattern_webview_native_fn_bridge_gap` — an unregistered name fails silently).

## [1.4.0] - 2026-07-22

UI-only release. No DSP, parameter, or state-format changes — presets and automation from
v1.3.0 load unchanged.

### Added

- **Tooltips across the whole interface.** Every control now shows hover help: the six
  knobs and three buttons in each of the four bands, all five global controls, both level
  meters, the four gain-reduction meters, the band headers, the spectrum analyzer, and the
  three crossover handles. Copy explains what the control does and states its range, so
  the numbers in the readouts have context.
  Implemented as a styled tooltip layer rather than native `title=` attributes: the OS
  tooltip has a fixed ~1 s delay and system chrome that clashes with the parchment theme.
  The custom layer uses a 120 ms delay, parchment fill with a `#5C4033` border in Garamond,
  flips above/below when it would run off the top, clamps horizontally to the viewport
  while its arrow keeps pointing at the control, and hides instantly on mouse-down so it
  never sits over a knob being dragged.
  The tooltip element lives outside `.plugin-container` (which is `overflow: hidden`) so
  tips on edge controls are not clipped. Copy is written via `textContent`, never
  `innerHTML`. Per-band wording is defined once in `BAND_TOOLTIPS` and applied to all four
  bands, so the four copies cannot drift apart.

### Fixed

- **Band header frequency ranges never updated.** The four `.band-range` readouts were
  literal strings in `index.html` (`20 Hz - 200 Hz`, etc.) and no code ever wrote to them.
  Moving a crossover repositioned the line, relabelled that one line, and repatched the
  DSP, while all four band headers went on advertising the factory defaults — so at any
  non-default crossover setting the headers were simply wrong. Preset loads and host
  automation had the same gap.
  Fix: `updateBandRanges()` rewrites all four readouts from the current crossover
  frequencies, called from both paths that can change them — `updateCrossoverPositions()`
  (the 30 Hz C++ push, which covers automation and preset recall) and `handleCrossoverDrag()`
  (using the live drag value, so the headers track the handle instead of trailing it by up
  to a frame).

- **Plugin bundle reported version 1.0.0.** `juce_add_plugin()` had no `VERSION` argument,
  so JUCE fell back to `PROJECT_VERSION` and every build since the first shipped as 1.0.0
  regardless of the CHANGELOG — confirmed against the installed bundle's
  `CFBundleShortVersionString`. Added `VERSION 1.4.0`. Hosts that key their plugin cache on
  the bundle version were unable to tell releases apart before this.

- **Crossover lines rendered at the wrong position on open.** The markup hardcoded
  `left: 15% / 45% / 75%`, but the log-scale positions of the 200 Hz / 2 kHz / 8 kHz
  defaults are `33.3% / 66.7% / 86.7%`. The lines were visibly misplaced until the first
  timer push corrected them. Initial values now match the defaults.

- **`applyOrderingConstraints()` misread a crossover parked at its minimum.** It used
  `getNormalisedValue() || 0.5`, so a legitimate normalised value of exactly `0` (the
  bottom of the range) was replaced by the `0.5` fallback — e.g. XOVER1 at 20 Hz was
  treated as ~68 Hz when constraining its neighbours. Changed to `??` and factored the
  three reads into `getCrossoverFreqs()`, now shared with the drag handler.

### Changed

- `formatFrequency()` drops a trailing `.0`, so 2000 Hz reads `2 kHz` rather than `2.0 kHz`,
  matching the strings the markup already shipped. Affects the crossover line labels as
  well as the new band ranges.

### Verification

- **Static frontend check:** all 55 tooltip selectors resolve against `index.html`; every
  `.closest()` wrapper class exists; the `.tooltip*` classes, `--arrow-x`, and
  `[data-placement]` rules are present in `styles.css`; all four `range-*` ids exist in the
  markup and are written by `app.js`; and `updateBandRanges` is reachable from **both**
  `updateCrossoverPositions` and `handleCrossoverDrag` — a regression in either alone would
  leave half the feature dead while the other half still looked correct.

- **Browser harness** — `app.js`/`index.html`/`styles.css` loaded unmodified against a stub
  of the JUCE `getSliderState`/`getToggleState`/`getComboBoxState` bridge, driven with real
  mouse events. This caught a defect that every other gate passed:
  `initializeTooltips()` was called from `initializeUI()`, which runs at module top level —
  above the `let`/`const` tooltip state, still in the temporal dead zone — throwing
  `ReferenceError: Cannot access 'tooltipEl' before initialization`. The throw escaped
  module evaluation, so **`initializeCrossoverDrag()` at the foot of the file never ran and
  crossover dragging was entirely dead**. The C++ build, `auval`, and the static check above
  all passed with the UI in that state. Tooltip init now happens at the foot of the file,
  after its state is evaluated, with a comment recording why it must stay there.
  Post-fix results: 0 console errors; 41/41 interactive controls covered by a tooltip
  (55 tip targets total); dragging crossover 1 to ~316 Hz updated LOW and LOW-MID live, and
  crossover 3 to ~3.5 kHz updated HIGH-MID and HIGH; the arrow lands within 1 px of the
  control centre; tips clamp inside the viewport at both panel edges while the arrow keeps
  tracking; tips over the analyzer flip below; and tips hide on mouse-down and stay
  suppressed for the duration of a drag.

- `node --check` clean on `app.js`; `auval -v aufx OMbc OuDv` **PASS**.
- Bundle version confirmed at the binary: `CFBundleShortVersionString` 1.4.0 and
  `AudioComponents` version `66560` (`0x010400`), up from `65536` (`0x010000` = 1.0.0).

## [1.3.0] - 2026-07-01

Transparency fix from `.planning/CODE-REVIEW.md` (WR-03). **Changes the sound** (for the
better): the plugin is now magnitude-flat at unity with all compressors bypassed.

### Fixed

- **WR-03 — Serial crossover summed with magnitude ripple even at rest.**
  Root cause: the 4-way split is serial (LOW exits at crossover 1, the remainder is
  split again at crossovers 2 and 3), so LOW never accumulated the phase rotation the
  upper bands pick up from crossovers 2/3, and LOMID never saw crossover 3's. Summing
  the bands therefore rippled up to **0.63 dB** around the crossover points with every
  compressor bypassed. The "Linkwitz-Riley guarantees flat magnitude" assumption only
  holds for a single 2-way split.
  Fix: all-pass compensation in `CrossoverNetwork` — an LR4 pair sums to a 2nd-order
  all-pass at its crossover frequency (Q = 1/√2), so LOW now passes through AP(f2)·AP(f3)
  and LOMID through AP(f3). The 4-band sum is then AP(f1)·AP(f2)·AP(f3): pure all-pass,
  flat magnitude. Costs 3 extra biquads per channel; coefficients follow the existing
  RT-safe in-place `ArrayCoefficients` pattern (CR-01) — no audio-thread allocation.
  Side benefit: bands are now phase-coherent at the sum, so per-band gain changes
  (compression, makeup) produce less phase-cancellation artifact around the crossovers.

### Verification

- **Offline A/B harness** (v1.2.2 crossover vs v1.3.0, 48 kHz, 20 Hz–20 kHz):
  - FFT of the summed impulse response (131k samples): old ripple 0.455–0.625 dB
    depending on crossover settings; new worst-case **0.014 dB** (float32 coefficient
    quantization floor, at 20 Hz with the 60/300/2.5k setting).
  - Stepped swept sine (120 log-spaced tones, whole-cycle RMS windows): old
    0.454–0.625 dB; new worst-case **0.013 dB**. Both methods, 4 crossover settings
    (default 200/2k/8k, 60/300/2.5k, 500/5k/16k, 120/800/3.5k) — PASS at ±0.02 dB.
- **pluginval** strictness 10 — PASS.
- **auval** (`aufx OMbc`) — PASS.

## [1.2.2] - 2026-07-01

Correctness + polish pass from `.planning/CODE-REVIEW.md` (WR-02, WR-04, IN-05, IN-06).

### Fixed

- **WR-02 — Mid/Side modes under-detected by −6 dB (compressed too little).**
  Root cause: the band buffers are preallocated stereo, but in mono M/S modes the
  crossover only fills channel 0 — `Compressor::processStereo` then averaged the silent
  channel 1 into the detector, halving the detected level. The active channel count is
  now threaded from `processMultiband` into `processStereo`, so detection runs over
  channels that actually carry signal. Mid/Side now apply the same gain reduction as
  Off/Both for identical threshold/ratio settings.
- **WR-04 — Attack/Release readouts didn't match the DSP value.** The APVTS ranges use
  skew 0.3 (`value = min + (max−min)·norm^(1/0.3)`) but the labels used a pure-log
  interpolation — at mid-travel the Attack label read ~4.5 ms while the DSP ran ~20 ms.
  The formatters in `app.js` now use the skew-aware mapping. Display-only; no DSP change.
- **IN-05 — Resource provider matched on basename only.** `getResource` now matches the
  full relative path via an explicit path→resource table (same pattern as O-DigiDelay),
  so same-named files in different folders can never collide.

### Changed

- **IN-06 — Spectrum analyzer now uses a log frequency axis.** The 64 UI bins are
  log-spaced 20 Hz–20 kHz (edges precomputed in `prepareToPlay`, matching the crossover
  overlay's log axis) instead of linear FFT-bin grouping that crammed everything below
  ~5 kHz into the left sliver. Each UI bin takes the peak (not average) of its FFT bins,
  so narrowband energy is no longer smeared. Cosmetic/analyzer-fidelity only.

## [1.2.1] - 2026-07-01

Real-time-safety pass from `.planning/CODE-REVIEW.md`. Removes all audio-thread
allocation, locking, and redundant work. **No intended sonic change** — the crossover
refactor is verified bit-identical to v1.2.0 (see Verification).

### Fixed (Real-Time Safety)

- **CR-01 — Crossover redesigned every block on the audio thread.**
  `CrossoverNetwork::updateCoefficients` no longer calls the heap-allocating,
  trig-heavy `FilterDesign::designIIR...ButterworthMethod` ×6 per block. It now caches
  the last `xover1/2/3` + sample rate and early-outs when unchanged (the common case),
  and when they change it designs with stack-only `IIR::ArrayCoefficients` and assigns
  into pre-allocated coefficient storage — zero heap allocation on the audio thread. The
  2nd-order Butterworth (Q = 1/√2) is numerically identical to the old order-2 design.
- **CR-02 — 48 `juce::String` allocations per block.** The per-band parameter IDs are no
  longer built as runtime strings each block. All 56 `std::atomic<float>*` pointers are
  resolved once in `prepareToPlay` into a `[band][param]` table and indexed in
  `processBlock`.
- **CR-03 — Per-block `AudioBuffer` allocation in M/S Mid/Side modes.** The mono M/S
  scratch buffer is now pre-allocated in `prepareToPlay` and reused via
  `setSize(..., avoidReallocating=true)` — no allocation on the audio thread.
- **WR-01 — `std::mutex` locked on the audio thread for the spectrum publish.** Replaced
  with a lock-free triple-buffer + atomic slot hand-off. `processBlock` never locks; the
  UI thread claims the most-recent frame without blocking the audio thread.

### Changed (Minor / Efficiency)

- **IN-01** — Crossover and compressor hot loops use cached `getReadPointer`/
  `getWritePointer` instead of per-sample bounds-checked `getSample`/`setSample`.
- **IN-02** — Attack/release ballistics coefficients are recomputed only when the
  attack/release time actually changes (was ~8 `exp()` per block, unconditionally).
- **IN-03** — Input/Output `dsp::Gain` now uses a ~20 ms ramp so gain automation no
  longer zippers.
- **IN-04** — Removed dead members (`EnvelopeDetector::peakValue`/`rmsValue`,
  `MultiBandProcessor::maxSamplesPerBlock`/`channelCount`, and the crossover's unused
  `spec` member).

### Fixed (regression caught during verification)

- The first cut of the CR-01 in-place coefficient write assumed `IIR::Coefficients`
  stores 6 taps; it actually stores the normalized 5-tap form (`{b0,b1,b2,a1,a2}`).
  Writing 6 floats overflowed the coefficient array (a heap overrun that produced NaNs
  under pluginval's parameter fuzz at strictness 10). Fixed by assigning through
  `IIR::Coefficients::operator=(std::array)`, which normalizes correctly and reuses the
  pre-allocated storage (RT-safe).

### Out of Scope (deferred — would change the sound)

- **WR-02** (M/S Mid/Side −6 dB detection), **WR-03** (serial-crossover all-pass
  compensation), **WR-04** (Attack/Release readout skew), **IN-05/06** (resource-provider
  basename match, log-frequency analyzer mapping) are intentionally *not* addressed here;
  several change audible behavior and belong in a separate MINOR release.

### Verification

- **Bit-exact A/B:** offline harness ran identical white noise + a swept crossover
  through the old (`designIIR`) and new (`ArrayCoefficients`) `CrossoverNetwork` for
  ~4.3 s; max sample difference = `0.000e+00` (bit-identical).
- **pluginval** strictness 10 — PASS (4 runs, including 3 randomized seeds); the fuzz
  test exercises M/S modes, solo, and bypass.
- **auval** (`aufx OMbc`) — PASS at 44.1/11/192 kHz, mono and 1→2-channel.

---

## [1.2.0] - 2026-01-26

### Added

- **Real-Time FFT Spectrum Analyzer:** Live frequency visualization in the spectrum display
  - 2048-sample FFT with Hann windowing (`juce::dsp::FFT`)
  - 64-bin downsampled output for efficient UI transfer
  - Mutex-protected thread-safe audio→UI communication
  - Smooth visual transitions (0.7 smoothing factor)
  - Gradient fill with olive/brown color scheme
  - Grid overlay for frequency reference

### Technical Details

- FFT computed when 2048 samples accumulated (mono sum of L/R)
- Magnitude values converted to normalized dB scale (-80 to 0 dB → 0 to 1)
- 30 Hz UI update rate with conditional send (only when new data ready)
- Error handling in JavaScript to prevent UI crashes

---

## [1.1.0] - 2026-01-25

### Added

- **Draggable Crossover Controls:** Click and drag crossover lines to adjust frequency split points directly in the UI
  - XOVER1 (Low/Low-Mid): 20-500 Hz
  - XOVER2 (Low-Mid/High-Mid): 200-5000 Hz
  - XOVER3 (High-Mid/High): 2000-16000 Hz
- Ordering constraints enforced during drag (XOVER1 < XOVER2 < XOVER3 with 100 Hz minimum gap)
- Visual feedback: hover highlights, drag state with green accent, enlarged handles
- Touch support for tablet/trackpad use
- Proper JUCE drag start/end notifications for undo/redo grouping

### Changed

- Crossover lines now have smooth hover transitions
- Disabled CSS transitions during drag for instant visual response

---

## [1.0.0] - 2026-01-25 (Stage 3 Complete)

**PRODUCTION READY:** All stages complete - build system, DSP processing, and GUI with real-time metering functional.

### Phase 5.3 - Real-Time Metering (2026-01-25) - FINAL PHASE

**Metering Infrastructure:**
- Timer callback at 30 Hz for smooth updates
- 4 per-band gain reduction meters (LOW, LOMID, HIMID, HIGH)
- GR meters display 0 to -24 dB compression activity
- Input/output level meters with stereo averaging
- Peak level detection using buffer.getMagnitude()
- Atomic floats for thread-safe communication (audio → UI)
- JavaScript meter update functions
- CSS transitions for smooth animations (30-50ms ease-out)

**Crossover Visualization:**
- Dynamic crossover line positioning
- Reads XOVER1/XOVER2/XOVER3 parameters in real-time
- Logarithmic frequency-to-position mapping (20 Hz - 20 kHz)
- Auto-updating frequency labels with Hz/kHz formatting

**Performance:**
- 30 Hz UI refresh rate (33ms interval)
- will-change CSS optimization for 60fps rendering
- No UI thread starvation
- Stable in DAW during playback

### Phase 5.2 - Parameter Binding (2026-01-25)

**Parameter Bindings:**
- 56 WebSliderParameterAttachment (8 global + 48 per-band)
- 13 WebToggleButtonParameterAttachment (1 global + 12 per-band)
- 1 WebComboBoxParameterAttachment (MS_MODE)
- All relays registered with .withOptionsFrom()
- Bidirectional sync: UI ↔ APVTS
- Automation support verified
- Preset save/load functional

**UI Controls:**
- Per-band knobs: Threshold, Ratio, Attack, Release, Knee, Makeup (24 total)
- Per-band buttons: Solo, Bypass, SC Listen (12 total)
- Global knobs: Input, Output, Mix (3 total)
- Global toggle: Auto-Makeup
- Global select: M/S Mode
- Value formatting: dB, ms, ratio, %

### Phase 5.1 - WebView Layout (2026-01-25)

**UI Structure:**
- WebView integration using juce::WebBrowserComponent
- Botanical/Ouaricon aesthetic (900x600px)
- HTML/CSS layout with 4-band sections
- Spectrum analyzer placeholder with grid
- Input/output meter placeholders
- Per-band GR meter placeholders
- Crossover visualization (3 handles)
- JUCE JavaScript bridge
- Resource provider for embedded assets
- Color-coded bands (brown, green, gold, orange)

### Phase 4.3 - Advanced Features (2026-01-25)

**Sidechain Filtering:**
- Per-band sidechain HPF (20-2000 Hz)
- Per-band sidechain LPF (500-20000 Hz)
- Filters applied to detector path only
- SC Listen mode for monitoring filtered signal

**Mid/Side Processing:**
- M/S encoding/decoding (power-preserving with sqrt(2))
- 4 processing modes: Off/Mid/Side/Both
- Both mode = 8 independent compressors (mid + side per band)

**Global Features:**
- Auto-makeup gain (80% compensation, 500ms smoothing)
- Dry/wet mixer (juce::dsp::DryWetMixer)
- Parallel compression capability
- All 56 parameters fully integrated

### Phase 4.2 - Crossover Network (2026-01-25)

**Multiband Architecture:**
- Linkwitz-Riley 4th order crossover (24 dB/oct)
- 3 crossover points with frequency validation
- Cascaded 2nd order Butterworth filters (12 IIR per channel)
- 4-band output: LOW, LOMID, HIMID, HIGH
- Flat magnitude summing (Linkwitz-Riley property)
- 4 independent compressor instances
- Per-band solo/bypass routing
- Gain reduction metering for all 4 bands

### Phase 4.1 - Compressor Foundation (2026-01-25)

**Compression Engine:**
- Feed-forward compressor topology
- Soft knee with quadratic interpolation (0-24 dB)
- Peak detector (absolute value)
- RMS detector (circular buffer, 10ms window)
- Peak/RMS blend (0-100% continuous)
- Envelope smoother with attack/release ballistics
- Input/output gain stages
- Bypass logic
- Stereo-linked compression
- Gain reduction metering (atomic float)

### Stage 1 - Foundation Complete (2026-01-25)

**Build System:**
- Created CMakeLists.txt with JUCE 8 configuration
- Plugin code: OMbc (4 chars)
- Manufacturer code: OuAu (Ouaricon Audio)
- Formats: VST3, AU, Standalone
- NEEDS_WEB_BROWSER TRUE for future WebView UI
- juce_dsp module added for DSP components

**Parameters (56 total):**
- 8 global parameters implemented (INPUT_GAIN, OUTPUT_GAIN, MIX, AUTO_MAKEUP, MS_MODE, XOVER1, XOVER2, XOVER3)
- 48 per-band parameters implemented (12 per band × 4 bands)
- Band prefixes: LOW, LOMID, HIMID, HIGH
- All parameters use JUCE 8 ParameterID format
- Logarithmic scaling for crossover frequencies (0.3 skew factor)
- State management (save/load) implemented

**Audio Processing:**
- PluginProcessor with pass-through audio (no DSP yet)
- Stereo input/output bus configuration
- prepareToPlay/releaseResources stubs ready for DSP
- Real-time safe parameter access example provided

**UI:**
- PluginEditor placeholder (900x600)
- Shows plugin name and parameter count
- WebView integration pending Stage 3

---

## Stage 0 - Research & Planning (2026-01-25)

**Research:**
- Professional multiband compressor examples studied (FabFilter Pro-MB, Waves C6, UAD Precision Multiband)
- JUCE modules identified for implementation
- DSP feasibility verified

**Architecture:**
- Linkwitz-Riley 4th order crossovers (24 dB/octave)
- Feed-forward compressor topology with soft knee
- Peak/RMS blend detection
- Mid/Side processing modes
- Per-band sidechain filtering
- Real-time FFT spectrum analyzer
- Auto-makeup gain with slow ballistics
- Global dry/wet mixer

**Complexity Assessment:**
- Score: 5.0 (Maximum complexity)
- 56 parameters
- 10 DSP components
- Phased implementation strategy defined

**Contracts Created:**
- architecture.md (complete DSP specification)
- plan.md (phase breakdown with test criteria)
- creative-brief.md (original concept)
- parameter-spec.md (56 parameter definitions)
