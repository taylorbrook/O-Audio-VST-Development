# Changelog — O-simpleSubtractive

All notable changes to this plugin are documented here.
Format loosely follows [Keep a Changelog](https://keepachangelog.com/).

## [1.7.7] - 2026-12-22

**Three sound fixes. No parameter, preset, state or interface change.**

### Fixed

- **Glide keeps working after the host re-prepares the plugin.** Changing the buffer size or sample rate (and in many hosts an offline bounce) made every Mono/Legato glide instant until the Glide knob was moved. Root cause: `SubVoice::prepareToPlay` reset the pitch smoother with a zero-length ramp, and `setGlideTime` re-arms the ramp only when the time changes. Prepare now re-arms it with the glide time already in force. Acid Bass and Vibrato Lead were affected.
- **No more click when a Mono note is struck over a sounding one.** The envelope reset that makes the note re-pluck also dropped the output from its current level to 0 in one sample. The old level and the old cutoff offset now blend into the new note's envelopes over 2 ms (raised cosine). The attack still starts on the note, with no added latency, and the re-pluck is kept. This also covers the first Legato note played over a release tail.
- **Triangle aliasing is 8 to 13 dB lower.** The polyBLAMP corner correction was twice too strong: its residual is normalised to a slope change of 2, so the weight is `4 * dt`, not `8 * dt`. The fundamental gains 0.01 to 0.2 dB.

### Testing

- Render harness checks 23–25 are new. All checks pass on 1.7.7; 10 of the new checks fail on the 1.7.6 source.
  - Pitch about 60 ms into a 0.5 s glide from 440 to 880 Hz, after a second prepare: 880.8 Hz before, 478.6 Hz now (expected 478), at 44.1 and 96 kHz.
  - Largest sample step at a re-strike of a low sine: 94 to 99 % of the old level before, 1 % now.
  - Triangle alias relative to the fundamental at 48 kHz: 1070 Hz -51.9 to -60.0 dB, 2630 Hz -40.2 to -53.0 dB, 4190 Hz -33.7 to -45.9 dB.
- All 12 lesson presets rendered against 1.7.6: in Poly they match within 2.4e-7 (float rounding). On overlapped lines the three Mono presets change only at the re-strikes (level within 0.01 dB). Largest step at a strike: Acid Bass 0.143 to 0.022, Square Bass 0.477 to 0.025, Wobble Bass 0.379 to 0.005.
- rt-gate passes: 0 allocations.

## [1.7.6] — 2026-12-11

**New dials. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- All 25 dials are now the suite's fluted dial from the shared fluted-dial module 1.2.0: fluted rim, smooth cap, ink index line, printed dot scale with larger dots at minimum, centre and maximum. The rim and cap stay still; only the index turns. Replaces the segmented seed knob and its stem.
- The dials draw at 48 / 42 px at the same centres inside the unchanged 54 / 46 px click areas, so the printed scales clear the captions of the dials above them and the envelope canvases above them.
- Hovering or pressing a dial lifts its body, cap and index only; the printed scale never moves. Captions, readouts and click areas do not move.

### Testing

- check-ui-labels 172 PASS lines (unchanged from 1.7.5); check-i18n --strict-v2 passes; dial-scale selftest passes.
- Renders at the shipping frame (1180 x 1000), 1x and 4x, in en / fr / zh-Hans, at rest and in the 3 gate states: every box outside the dials moves 0 px; the closest dot sits 1.5 px from the captions of the dials above them.
- Drag, host value changes (index at -135 / -67.5 / +135 deg for 0 / 0.25 / 1), double-click, Alt-click and the wheel on cutoff and filterAttack give the same values as 1.7.5; on hover and press no dot moves (0 px).

## [1.7.5] — 2026-11-26

### Fixed

- **Voice stealing no longer allocates memory on the audio thread.** With all 16 voices sounding in Poly mode, every new note made JUCE 8.0.15's stock `Synthesiser::findVoiceToSteal` call `usableVoicesToStealArray.clear()`, which frees the array's storage, so the `add()` calls after it allocated on every steal. That risks dropouts on dense playing. The synth is now a `SubtractiveSynthesiser` (`Source/SubtractiveSynthesiser.h`), a port of O-simpleWavetable's `WtSynthesiser`. It applies the same JUCE policy (same preference order, same protection for the lowest and highest notes, oldest first) over a fixed stack array. Voice choice and sound are unchanged, and sessions and presets are unaffected. Mono/Legato never used the Synthesiser's note allocation and are untouched.

### Validation

- New `tests/rt-gate` (macOS, malloc_logger): 30/30 PASS over 4 stimuli (Saw with rising steals, Square + osc 2 + sub with released voices, noise + high resonance with repeated pitches, Triangle + LFO→cutoff with the sustain pedal). The port made 0 allocations over 192 steals; stock `juce::Synthesiser` made 384. It picked the same voice as stock on 192/192 steals, and audio was bit-identical to stock. The whole processor `processBlock` (Poly) made 0 allocations during steals. A negative control (newest-voice policy) fails both pick and audio.
- Render harness ALL PASS, pluginval strictness 10 SUCCESS, auval SUCCEEDED.

## [1.7.4] — 2026-10-20

### Fixed

- **Windows: no more "page not found" when WebView2 cannot start.** v1.7.1
  selected the WebView2 backend, but if the WebView2 environment cannot be
  created on a machine (runtime not installed, or its data folder unusable),
  JUCE silently builds the legacy IE control instead. That control has no
  resource provider, so the page still came up "not found" (reported in
  Reaper). The editor now probes with `WebBrowserComponent::areOptionsSupported`
  first; when WebView2 is unavailable it paints a native notice with a link to
  the Microsoft Edge WebView2 Runtime instead. Audio, parameters and host
  automation are unaffected.
- **WebView2 data folder moved out of `%TEMP%`.** It is now
  `%APPDATA%\Ouaricon\WebView2\O-simpleSubtractive`, created before WebView2
  starts, so temp cleaners and locked temp folders cannot stop the UI loading.
  macOS (WKWebView) and the DSP are unchanged.

## [1.7.3] — 2026-10-19

### Fixed

- **Clicking another dial now applies a typed value.** With a value-entry field open, pressing on a different dial left the field open and its readout frozen. The press now applies the typed value and closes the field before the new drag starts.

## [1.7.2] — 2026-10-19

### Changed

- **Output level now starts at −6 dB** on new instances and is the last stage of
  the chain. Lesson presets no longer set it, and loading a preset leaves it
  where you put it. Saved sessions recall their stored level unchanged.
- **Double-click a dial to type a value** — Enter or click away applies, Esc
  cancels. **Alt/Option-click resets** a control to its default. Typed values
  accept units: `1.2k` on Cutoff (a bare number is Hz), `250 ms` / `1.5 s` on
  envelope times and Glide, `ct` / `st` on LFO → Pitch (a bare number keeps the
  unit on screen), `%` on percent knobs, `-inf` for the level floor.

## [1.7.1] — 2026-10-14

### Fixed

- **Windows: the interface showed "page not found" instead of the UI.** The
  editor never chose a WebView backend, and on Windows JUCE's
  `Backend::defaultBackend` is the legacy IE control. That control ignores
  `withWinWebView2Options` and has no resource provider, so navigating to
  `https://juce.backend/` found nothing. The editor now passes
  `.withBackend (Backend::webview2)`, so the WebView2 options (temp-dir user-data
  folder, built-in error page disabled) and the resource provider take effect.
  macOS (WKWebView) and the DSP are unchanged.

## [1.7.0] — 2026-10-10

The synth grows the four things every common subtractive synth has that it
lacked: a second oscillator, a pulse-width control, velocity to the filter, and
an LFO. Eleven new parameters, 21 → 32. MINOR because it is additive: every new
parameter defaults to neutral (osc 2 level 0, width 50 %, velocity 0, all three
LFO depths 0), so a pre-1.7.0 session and all eight existing lessons render the
signal they did. No existing parameter's ID, range, type or default changed, and
the state format is the same tree with eleven more children.

### Added

- **Oscillator 2** — `osc2Wave` (Saw / Square / Triangle / Sine), `osc2Coarse`
  (−24…+24 st, an `AudioParameterInt`), `osc2Fine` (±50 ct), `osc2Level` (0–1,
  default 0). A full second PolyBLEP oscillator in `OscillatorBank`, at
  `f0 · 2^((coarse + fine/100)/12)`, summed additively like the sub and the
  noise ("Osc 2 Level", not a crossfade, so two saws at equal level are both at
  full level). Its phase always advances, so raising the level mid-note never
  jumps phase.
- **Pulse Width** — `pulseWidth` (0.05–0.95, default 0.5). Applies to a Square
  on either oscillator; the sub stays a 50 % square. The falling-edge PolyBLEP
  is evaluated at `(φ − pw) mod 1`, which at 0.5 is the former `φ + 0.5` wrap
  exactly, and the DC term `2pw − 1` is removed so a narrow pulse does not ride
  a bias into the filter or pump the level under PWM. At pw = 0.5 the square is
  bit-identical to v1.6.0's.
- **Velocity → Filter** — `velToFilter` (0–1, default 0). The filter envelope's
  depth is scaled by `1 − v + v · velocity`: 0 leaves the depth alone, 1 makes it
  proportional to velocity. Lives in the Filter Envelope group as its fifth
  knob.
- **The LFO** — `lfoShape` (Triangle / Square / Saw / S&H), `lfoRate`
  (0.02–20 Hz, skew 0.3, default 2 Hz), `lfoToCutoff` (0–1 → ±3 octaves),
  `lfoToPitch` (0–12 st, skew 0.4, readout in cents under a semitone),
  `lfoToPw` (0–1 → ±0.45 of duty, clamped 0.05–0.95). ONE global LFO for the
  whole instrument, free-running, restarted at `prepareToPlay` and never by a
  note. It is stateless on the voice side (new `Source/SubLfo.h`): the
  processor owns the phase and advances it once per block, and each voice
  evaluates the shape at `phase0 + sampleIndex · inc`, so sixteen voices read
  the same curve at the same sample without a shared buffer — and so there is
  no per-block array to size against the host's block length. S&H derives its
  held level from the absolute cycle index through an integer hash (lowbias32),
  which keeps it a pure function of (phase, cycle). A 0-depth LFO costs nothing:
  the voice skips the evaluation when all three depths are 0.
- **`SubVoiceParams`** — the per-block parameter push is one struct now instead
  of a twelve-argument `setParams`. The ADSR change-detect / never-while-
  releasing guard (v1.2.5) is unchanged inside it.
- **Four lesson presets**, one per new section: *PWM Pad* (LFO → width),
  *Vibrato Lead* (LFO → pitch, Legato), *Wobble Bass* (LFO → cutoff, Mono),
  *Detuned Saws* (osc 2 at equal level, +12 ct). Twelve buttons share the tour
  line; see Changed for the French faces.
- **Render harness** — seven new checks (16–22): pulse width (a 25 % pulse has
  the even harmonics a 50 % square lacks, and no DC), osc 2 at +12 st and at
  +50 ct, velocity → filter (depth 0 soft = hard; depth 1 soft is 20× darker),
  LFO → pitch (a Square LFO at ±12 st reads 878.7 / 219.8 Hz in its two
  halves), LFO → cutoff (HF alternates), LFO → width (the 2nd harmonic breathes),
  S&H finite + bounded, and all-neutral defaults still sound. 28 / 28 pass.

### Changed

- **The editor opens at 1180×1000** (was 820); resize ceiling 1700×1300. The
  controls are two rows now: row 1 is the signal path (the two-column
  Oscillators group, Filter, Voice / Output), row 2 the three modulators
  (Filter Envelope, Amp Envelope, LFO), each with its own canvas. The stack is
  +180 px and the headline visualization keeps its height (181 px at the new
  frame, 203 before). `.frame` scroll / client 994 / 994 in all three
  languages.
- **Signal-path diagram** — an LFO node below OSC with dashed amber routes up
  into OSC (pitch, width; weight = the larger of the two depths) and across
  into FILTER (cutoff); the node brightens with the live LFO value. The OSC
  node reads `Saw+Sqr` once osc 2 is up. A third readout line,
  `LFO · {shape} · {rate}`, is a composed template through `setLabel`
  (check-i18n assertion 12), not a raw `textContent` write.
- **`envUpdate`** carries `lfo` (−1…1) and `lfoPhase` (0…1) alongside the two
  envelope levels, for the LFO canvas playhead and the diagram node.
- **Interface copy** — 16 new tooltip entries and 22 new captions, in all
  three languages. French machine-drafted against the glossary (largeur,
  grossier, fin, vélocité, vitesse, forme, désaccord) at `reviewed: false`;
  Chinese against the zh glossary (宽度, 粗调, 微调, 力度, 速率, 形状, 失谐; LFO
  stays LFO) at `reviewed: 'mt'`. The `lang-select` body now says six
  drop-down menus. The `routing` tooltip gained the LFO sentence on all three
  arms. `i18n-fr-lint` CLEAN, `i18n-zh-lint` 0 findings, `check-i18n` ALL PASS.
- **The four French lesson faces are the bare term** — PWM / Vibrato / Wobble /
  Désaccord. The two-word drafts ran the twelve-button row to 1102 px in a
  1009 px line, dropping the whole row (and the keyboard) 25 px in French
  only; the bare faces measure 966 px. `.tour-btn` padding 11 → 10 px for
  the margin. The lesson's full French name lives in its tooltip title and
  its caption.
- **The three LFO destination captions** join the arrow to the word with
  U+00A0 (`→ Cutoff`) and sit in 60 px cells, so the arrow never wraps alone
  onto its own line. `.group-env .knob-label` reserves two lines in every
  modulator cell (VÉLOCITÉ, → COUPURE), scoped the way v1.3.0 scoped the
  Filter group's.
- **`html[lang="zh-Hans"] .osc-col-title`** line-height pinned to 1.0526 (the
  English 10 px content box): the Han caption measured 13 px and grew
  `.osc-cols` 3 px, which assertion 7 named.

### Measured (served page at 1180×1000, every state in `tests/i18n-states.json`)

| Gate | v1.7.0 |
|---|---|
| `check-ui-labels.js` (en / fr / zh-Hans) | ALL CHECKS PASSED |
| `check-i18n.js` | ALL PASS |
| `i18n-fr-lint.js` / `i18n-zh-lint.js` | CLEAN / 0 findings (40 at `mt`) |
| `boot-all-uis.js` | rendered, 0 warn, 0 failed, 0 dead tip bindings |
| render harness | 28 / 28 |
| tour row (en / fr / zh) | 960 / 966 / 875 px of 1009 |

## [1.6.0] — 2026-09-25

The UI pass from the 260924-nho design review (R4 AA text colours and the 9px
floor, R5 the bundled EB Garamond face, R7 the frame fit). MINOR because the
change is visible. No parameter, range, type or state format changed, and no DSP
or processor file was touched. The only C++ change is four `getResource()`
branches for the fonts. The editor size and resize limits are unchanged.

### Fixed

- **The whole UI now fits the shipping 1180×820 frame.** Through v1.5.0 the page
  scrolled 1118px of content inside its 814px `.frame`, so the VOICE / OUTPUT
  group and the keyboard were below the fold at the size the plugin opens at.
  - **Root cause.** The five control groups had 1190px of flex basis
    (150 / 320 / 260 / 260 / 160 plus gaps) in a 1126px line. VOICE / OUTPUT
    wrapped to a second, full-width row (+190px), and each envelope's RELEASE
    knob wrapped under the other three, making the first row 282px tall.
  - **Fix.** The five groups share one row. Oscillator, Filter and Voice/Output
    are content-sized (152 / 270 / 152px) and the two envelopes split the rest
    (276px each). Each envelope's four knobs sit on one line, spread edge to
    edge. Group padding goes from 14px to 10px, frame padding from 16×24 to
    12×12, and the frame gap from 10px to 8px. The control row goes from 472px to
    199px.
  - **The headline visualization takes the remaining height** (`flex: 1 0 auto`,
    `min-height: 170px`) instead of a fixed 220px. It is 203px at 1180×820 and
    grows when the window is resized taller.
  - Measured with every `tests/i18n-states.json` state and a second lesson
    preset, in en / fr / zh-Hans: `.frame` scrollHeight 814 / clientHeight 814,
    keyboard bottom at 801px.

### Changed

- **Text inks are AA on every paper stop.** Two text tokens are split from the
  decoration colours. `--brown-border` `#8B7355` and `--green-mid` `#6B8E4E` stay
  for rules, strokes, the knob stem and the lit states.
  - `--text-muted` `#6A5641` (the suite value from O-MicrotonalSampler) replaces
    `#8B7355` on the subtitle, the viz, routing, tour and keyboard captions, the
    envelope route labels and the white-key letters. These moved from 3.26–3.66
    to 5.06–5.68.
  - `--green-text` `#4E6839` replaces the sage on the italic hints, the routing
    meta, the group route tags and ♪. These moved from 2.53–3.19 to 4.54–5.31.
    The hints' `opacity: 0.85` is gone; it was a contrast cut.
  - The active lesson button's fill is `--green-text` (3.16 → 5.5 under its
    light face).
  - The black-key letters are opaque paper (8.87) instead of 70% paper. The key
    also carries its gradient's top stop as a `background-color`, so a contrast
    census stops measuring the letter against the page behind the key.
- **9px floor, on what renders.** The key letters go from 8px to 9px.
  - The signal-path SVG was drawn at 0.719× (viewBox 430×128 into 340×92), so its
    declared 11 / 8.5 / 8px text rendered at 7.9 / 6.1 / 5.75px.
  - The viewBox now starts at the node circles' top edge (`0 18 430 106`) and is
    drawn at 0.906× into 390×96. The node sub-labels and the envelope route
    labels are 10 viewBox units, so they render at 9.06px. The node names render
    at 9.96px.
  - The routing panel grows by 4px, from 106px to 110px.
- **One face.** EB Garamond is bundled from `modules/ui/eb-garamond` 1.0.0 by
  direct embed: 4 `SOURCES` lines, 4 `getResource()` branches, and
  `css/eb-garamond.css` linked before `styles.css`.
  - The body resolves through `--font-serif` (`'EB Garamond', 'Georgia',
    'Times New Roman'` plus the CJK tail). The bare `'Garamond'` entry is dropped
    so an Office-installed Windows Garamond cannot outrank the bundled face.
  - The spectrum canvas's axis labels use the same face.
  - CDP resolves every sampled Latin run to EB Garamond (custom) and every Han
    run to PingFang SC. Before, Latin text rendered in Times New Roman.
- **Geometry pins re-derived for the new face.**
  - `.tour-caption { min-width: 46% }` is now unscoped. The narrower face put the
    English resting caption under the 46% cap. The tour then collapsed to one
    line in English only (-26px) while French kept two, and everything below it
    moved between the two languages.
  - The zh-Hans `共振` readout trim goes from 10.5px to 9.8px. English "Res" is
    now 20.05px, and 10.5px came out 1.4px wider, which moved `#readCutoff`.
  - French envelope captions are untracked (`letter-spacing: 0`). At the house
    0.6px, MAINTIEN and RELÂCHEMENT, now side by side, cleared by 1.0px, and
    RELÂCHEMENT ran 2px past the group border. Untracked, they clear by 6.7px and
    sit 2.2px inside the border.
- The `Res` readout's hair space becomes a thin space. EB Garamond's U+200A
  collapsed "Res 0.50" into "Res0.50".

### Resize limits (verified, unchanged: 820×560 – 1700×1200)

- **1180×820 (shipping):** no scroll. The control row has about 76px of slack
  before it would wrap (~1104px window width).
- **1700×1200:** no scroll. The visualization grows to 609px. The envelope knob
  rows are capped at 272px and centred under their canvases, so four knobs do not
  spread across a 534px group.
- **820×560 (floor):** the control row wraps to two lines and the frame scrolls,
  as it did before. The content is taller than the floor.

### Measured (v1.5.0 → v1.6.0, served page at 1180×820, every state in `tests/i18n-states.json`)

| Gate | v1.5.0 | v1.6.0 |
|---|---|---|
| `measure-ui.js --contrast` (per language) | 29 / 95 below AA (30.5%), 17 under 9px, min 1.00 (black keys, a census artefact) / 2.53 real | **0 / 95** (en, zh-Hans) and **0 / 93** (fr), 0 under 9px, min 3.06 (the 26px title accent, which only needs 3:1 as large text) |
| `check-ui-labels.js` (en / fr / zh-Hans) | ALL CHECKS PASSED | ALL CHECKS PASSED |
| `check-i18n.js` | ALL PASS | ALL PASS |
| `.frame` scroll / client | 1118 / 814 | 814 / 814 |

The fr row counts 93 nodes because the census caught the hover-help tooltip
open over the gear in the English pass only. That is harness mouse residue. The
tooltip is 12px `#f5e6d3` on `#2a2118` and passes.

## [1.5.0] — 2026-09-07

Simplified Chinese. The interface now offers three languages; MINOR because a
language is added and nothing existing changes behaviour, range or state format.
Bumped from the CMakeLists value 1.4.1 — the registry row read 1.4.0 and was one
patch stale, having missed the 2026-09-03 suite-wide French hover-help rename.

**This download ships two versions.** The last published tag was
`O-simpleSubtractive-v1.4.0`; the binaries here carry **1.4.1 and 1.5.0** both.
1.4.1 (2026-09-03) is the suite-wide French hover-help rename — the caption
became `Infobulles`, every sentence was re-agreed from feminine singular to
feminine plural, and the switch faces followed as `Activées` / `Désactivées`.
Its own section is below, and the release-notes extractor does not reach it.

### Added

- **A `zh-Hans` arm on all 133 rows** — 36 tooltip titles, their 36 bodies and
  61 captions. The Chinese endonym joins the language selector, `LANGUAGES` and
  `I18N_EXEMPT`; the C++ `languageCode` / `languageIndex` codec is widened to
  three-way and stays pure ASCII, because the page owns the copy and the
  processor owns only the BCP-47 identifier the page and the session agree on.
- **The CJK tail on both declared font stacks**, before the trailing generic:
  Chromium resolves a bare `serif` against the document's `lang`, so under
  `zh-Hans` the generic is already a Chinese face and a tail written after it is
  never consulted. The house stack's Latin was already safe — Times New Roman is
  its fourth member and is installed — so this is the tail half only. The symbol
  token took the tail as well, on a decision about what its consumer ANCHORS
  rather than about the glyph it paints: the gear button is the first row of
  `TIP_BINDINGS`, and a tip anchor carries Han in `data-tip` regardless of the
  character it renders.

### Changed

- **The language-selector body no longer enumerates the languages on offer**, in
  English and in French both. A body that names a fixed set is a claim the
  selector itself falsifies the moment a language is added, which is what this
  release does. The exception list stays and its count was re-verified against
  the markup before it was kept: five select elements minus the language
  selector itself is four, so *the four drop-down menus* is still true.

### Quality — the disclosed level, and it is not "native"

All 133 rows ship at `reviewed: 'bt'`: machine-drafted against
`scripts/i18n-zh-glossary.js`, then read back by a BLIND reverse pass —
two independent models with no repository access, no sight of the English, and
blinded row ids — with every returned triple read. **No native Simplified
Chinese speaker has read this copy.** `scripts/i18n-zh-lint.js` prints the level
on every run and `reviewed: 'native'` stays open.

One row was re-authored on the strength of that read. The `Sub` caption drafted
to the glossary root for the low-frequency BAND word and came back as *"Bass"* —
a caption naming a different thing from its own tooltip title, which reads
*Sub Oscillator*. It now renders the sub-oscillator term, with an entry-scoped
`termNote` recording why the root was left and what its other two corpus sites
control. A second round on a third model, with a fresh salt, corrected nothing
further.

### Geometry — pinned under `html[lang="zh-Hans"]`, and scoped for a reason

A Han line box is about 30% taller than a Latin one at the same size, and
`line-height: normal` inherits that growth into every container: with the table
landed and no pins, **162 non-label elements moved** between English and Chinese.
Ten line-box ratios brought that to 43 and a reserved flex line brought it to
**0**, green across all four walked states with the French arm untouched at every
measurement.

Every pin is scoped to the Chinese arm rather than applied globally, which is
specific to this plugin: `div.routing-label` carries a **pre-existing French
wrap** — *Signal Path* is one line and *Chaîne du signal* is two, by design and
recorded in the stylesheet — so a global `line-height` would have changed the
French box on a node the French deliberately lets wrap. That baseline was
measured on this tree before a byte of Chinese, it reads 1 rather than 0, and it
is unchanged here; the Chinese arm of the same node was measured rather than
inherited and takes one line at the English height.

Every ratio is derived from that element's own English CONTENT box — rect height
less its own padding and border, divided per line by its own font-size — never
from a table of nominal ratios. The lesson-preset buttons are the form-control
case: a nominal ratio for their size would have been 1.1666667 against a measured
1.047619, because the UA `font` shorthand resets `line-height` on a button. The
group headings are the padding case: a 19px rect over a 15px content box, because
the rect carries 3px of bottom padding and a 1px dotted border.

Two effects needed something other than a ratio:

- **A reserved flex line.** The resting tour caption is clamped to its 46% cap in
  English and French, so the caption cannot share a flex line with the label and
  the eight buttons and takes a second one. The Chinese caption is far shorter
  than the cap, so all three fitted on one line: the section lost a whole flex
  line and the button group collapsed 258.3px around its shorter faces, taking
  the entire keyboard panel up with it. Floored at the cap, in the cap's own
  unit, so the two meet exactly at any frame.
- **The one place Chinese comes out wider.** The routing readout's abbreviated
  resonance caption measures 21.00px in English and in French; Han is full-width,
  one em per glyph, and Chinese has no abbreviations, so the faithful rendering
  measured 27.53px and dragged both readout spans leftward. Trimmed to a MEASURED
  value — two full-width glyphs with the Latin letter-spacing removed land on
  21.00px exactly, the English box to the pixel.

## [1.4.1] — 2026-09-03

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
### Fixed — the switch faces now agree

- **The switch's two faces `ui.on` / `ui.off` now read `Activées` /
  `Désactivées`** — feminine PLURAL, agreeing with the noun this switch governs,
  which is `les infobulles` as of this release. They were singular because they
  agreed with the singular noun the suite used before it. That dependency is
  stated only in a source comment beside them: the two faces carry no occurrence
  of the noun, so the sweep that rewrote every string mentioning it did not reach
  them. They kept `reviewed: true` — these are the grammar-forced number of a
  word the developer read and approved, not authored wording.
- `scripts/i18n-fr-glossary.js` accepts `activées` / `désactivées` on the
  `on` / `off` rows alongside the existing renderings. The singulars stay: every
  other plugin's toggle agrees with a singular antecedent. **Positive control
  fired before the glossary moved** — the plural on an unchanged glossary made
  `i18n-fr-lint` exit **2** with two G1 findings naming both faces; with the
  glossary landed the same file exits **0**.

## [1.4.0] — 2026-09-01

### Added
- **The hover-help switch, in the settings gear beside the language selector.**
  Through v1.3.1 the gear panel held the language row alone — its comment said
  a toggle would be a control for a preference that does not exist, because the
  tooltip engine had no enabled state at all. The suite's other settings panels
  (O-simpleGrain, O-simpleSampler) offer the switch, and a panel that looks
  like theirs but lacks it reads as a missing control. Same port as O-simpleFM
  v1.4.0, same commit: a `.settings-toggle` button (`#help-toggle`,
  `aria-pressed`) whose face is written through `setLabel` (`ui.on` /
  `ui.off`, two calls behind an if/else — check-i18n assertion 13);
  `applyTipsEnabled()` / `setupTipsToggle()` in `app.js`; `show()` returns
  early when `tipsEnabled` is false, and `hideTooltip` is published so
  switching off dismisses a tip already showing. Browser-side preference under
  localStorage `ossub.tipsEnabled` (default on) — no C++ state, no bridge, no parameter.
  A `<div class="settings-row">`, not a `<label for>`: a button is labelable,
  and a label wrapping one re-dispatches the click and toggles twice.
- **Copy.** `help-toggle` (tip), `aria.helpToggle`, `ui.on`, `ui.off` — the
  French is O-simpleGrain's, byte-identical to entries already `reviewed: true`
  there, and carried as reviewed here on that basis. The `gear-btn` tip body
  now names both controls in the panel.
- **Styling** stays in this plugin's own vocabulary: the selector's box beside
  it at rest, the gear's `--btn-active` / `--btn-border-active` lit state when
  pressed.
- `tests/i18n-states.json` gains the "hover help switched OFF" state so the
  `ui.off` face is measured by check-ui-labels in both languages.

### Validation
- check-i18n: 15/15 PASS, 0 / 97 entries unreviewed (36 tooltip, 61 label).
- i18n-fr-lint: CLEAN, exit 0.
- boot-all-uis `--strict-tips`: clean, 0 dead / 0 late tip bindings.
- check-ui-labels: ALL CHECKS PASSED; every `[data-i18n]` element visible in at
  least one state.
- Built + installed (VST3 + AU). WebView-only change — no DSP, parameter, or
  state-format change.

## [1.3.1] — 2026-08-31

French copy revised. Stage N of the repo-wide i18n rollout.

### Changed
- **44 of 93 French entries revised** against the suite glossary
  (`scripts/i18n-fr-glossary.js`) and its lint: 16 terminology, 39 typography,
  3 grammar. The visible ones are **Relâche → Relâchement** on both envelope
  groups, **Glissando → Portamento** for Glide, **Enveloppe d'ampli →
  Enveloppe d'amplitude**, **Enveloppe de filtre → Enveloppe du filtre**,
  **Sous → Sub** for the sub-oscillator, straight apostrophes replaced by
  typographic ones throughout, and no-break spaces before `% : ; ?` and
  between every number and its unit. Nothing in English changed, and every
  entry still reads `reviewed: false` — no native speaker has read the French.
- **`<html lang>` now follows the language selector** (canon change, all
  plugins), so assistive technology reads the page in the language it is
  displayed in.

## [1.3.0] — 2026-08-27

**The page speaks French, not only the hover help.** Every caption, heading,
button face, hint, routing label and tooltip switches with a language selector
in a new header gear. Value readouts and the four drop-down menus stay in
English. Third of the `O-simple*` family onto canon v2 (Stage I, batch I2).

### Added
- **Interface language, English + French.** A `⚙` gear in the header opens a
  small panel holding the language selector. 93 French entries — 35 tooltip
  pairs and 58 labels — every one flagged `reviewed: false`. No native speaker
  has read them; `node scripts/check-i18n.js` prints the worklist.
- **The gear panel holds the SELECTOR ALONE.** This plugin has no tooltips
  bridge and never had a hover-help toggle — not a C++ one, not a localStorage
  one — so its help layer is always on and a toggle row would be a control for a
  preference that does not exist.
- `Source/ui/public/js/i18n.js` — the copy table for both languages, added to
  the `juce_add_binary_data` SOURCES block and served from a new
  `getResource()` branch in the same commit. A branch missing there is a BLANK
  page, not an English one: `app.js` imports the table, and an import that fails
  to resolve takes the whole module down.
- **`getUiLanguage` / `setUiLanguage` native functions.** Plain
  `withNativeFunction`, no relay: the language is not a parameter and must not
  reach a DAW automation lane, and a lesson preset must not be able to change
  which language somebody reads their interface in. Pulled once by the page at
  init; nothing pushes, and `applyFactoryPreset` sets parameters only.
- **The choice persists with the session.** `uiLanguage` rides the APVTS tree as
  a plain property, written as the STRING `"en"` / `"fr"` and restored behind an
  `isVoid()` gate — the ValueTree→XML round-trip rebuilds every property as a
  string var, so an `isInt()` predicate would never fire
  (`critical_valuetree_xml_roundtrip_loses_type`). A pre-1.3.0 session has no
  property and English stands.
- `tests/i18n-states.json` — two states the label gate cannot reach on its own:
  the gear panel open, and a lesson preset picked (the tour caption is chosen by
  a click and is never the resting string).

### Changed
- **Tooltip copy MOVED out of `js/app.js`'s `TIPS` object into `js/i18n.js`.**
  All 33 entries were extracted mechanically and compared back to v1.2.5
  byte-for-byte with entities decoded, not re-typed. The renderer now reads the
  anchor's own `data-tip-title` / `data-tip`, which `applyI18n` rewrites per
  language — one code path, and no way for a tip to be stranded in the previous
  language after the selector fires.
- **The 33 markup anchors moved off `data-tip`.** `applyI18n` WRITES `data-tip`
  as the tip BODY, so the key and the copy would have fought over one attribute.
  The 20 parameter cells gained `data-param` naming the APVTS parameter they
  drive; the three panels and two envelope canvases gained an id; the eight
  lesson buttons are addressed by the `data-preset` they already carried.
- **The tooltip listeners are DELEGATED on the document.** The old setup-time
  `document.querySelectorAll("[data-tip]")` would now bind nothing at all — no
  anchor carries `data-tip` until the first sweep runs. `pointerover` /
  `pointerout` / `focusin` / `focusout` are used because, unlike
  `pointerenter` / `pointerleave` and `focus` / `blur`, they bubble; a
  `pointerout` whose `relatedTarget` is inside the same anchor is ignored or the
  tip flickers on every child boundary.
- **The tip bodies lost their `<strong>` / `<em>` emphasis tags.** The WORDS are
  unchanged. The renderer builds the tip with `createElement` + `textContent`
  now rather than `innerHTML`, because the copy is table-sourced and localized
  rather than a fixed literal, and localized copy must never reach a markup
  path. `check-i18n` assertion 9 rejects an angle bracket in an `i18n.js` string
  literal for the same reason.
- **The eight lesson captions are table entries, written through `setLabel`.**
  Through v1.2.5 a `LESSONS` table in `app.js` held them and `applyLesson` wrote
  one with a raw `cap.textContent =`. A string written that way is stranded in
  the language it was picked in the instant the selector fires — and it is the
  one string on this page chosen by a click. What is left in `app.js` is a
  dispatch from the C++ preset name to a writer naming its key as a plain string
  literal: a `KEYS[name] || "…"` map reads better and `check-i18n` assertion 13
  rejects it twice over, correctly.
- **Four text nodes were split into their own spans** so `applyLabel`'s
  `textContent` write cannot delete a sibling: the two `.viz-label` captions
  beside their hint spans, the two `.group-title` captions beside their
  `.group-route` suffix, the `Play ·` caption beside the keyboard hint, and the
  `Res` abbreviation between the two routing readouts.
- The keyboard hint's HAIR SPACES (U+200A) are carried as `\u200a` escapes in
  the table. `applyLabel` writes the table string over the authored markup, so a
  plain space there would have silently widened the QWERTY key run in BOTH
  languages — invisible to an English-vs-French geometry diff, and a change to
  the shipped English nobody asked for.

### Fixed
- **16 knobs, 4 combos and 2 focusable canvases had `role="slider"` /
  `tabindex="0"` and no accessible name at all** — pre-existing since the UI
  shipped, and audible to a screen reader as an unnamed control. `data-i18n-aria`
  on each one resolves through `trLabel`'s I18N fallback to the control's own
  tooltip title, which fixes it in both languages for free. 26 keyed attributes
  now, all 26 confirmed changing language by the gate.

### Geometry — four fixes, each measured, each reverted ALONE to confirm the gate re-breaks
D-04 forbids auto-shrink fonts and short-variant fallbacks; every move below is
a widened container, a pinned box, or a reserved line.

| Fix | Measured cause | Effect |
|---|---|---|
| `.title-block { flex: 1 1 auto; min-width: 0 }` | the block shrink-wrapped its widest child, the subtitle: **445.9 → 518.3px** in French | the block and the `<h1>` inside it stopped moving; the gear stays at x=1131 w=22 in both |
| `.routing-label { flex: 0 0 77px }` (was `min-width: 70px`) | the caption's own max-content width, **76.1px** English vs **113.1px** French, is what positions `#routingSvg` — the whole diagram and its **eleven** children moved **37.0px** right | pinned; "CHAÎNE DU SIGNAL" wraps to two lines inside the box, which the row affords at zero cost (`.routing-panel` is 106px in both because `#routingSvg` is a fixed 92px and `align-items:center` re-centres) |
| `.tour-label { flex: 0 0 99px }` + `.tour-buttons { flex: 1 1 auto; min-width: 0 }` | French is **SHORTER** here — 98.8px → 46.1px — so `.tour-buttons` started **52.7px further left** and shrink-wrapped **89.1px wider** around its French captions | both boxes pinned; 99px is the English caption's own measured width, so the English row is unchanged to within 0.2px |
| `.group-filter .knob-label { min-height: 2.2em }` | exactly **one** caption of the twenty wraps: "KEY TRACK" is 59.0px on one line, "SUIVI CLAVIER" is 60.0px in a 60px cell, so that cell grew 10.4px and pushed `#val-keyTrack` down by one line-height | the line is reserved in both languages. SCOPED to the Filter group rather than all twenty cells — the whole-rack version would charge every group for one cell's wrap |

**Frame cost: zero.** The scroll extent inside the 1180 x 820 editor is
**1118px in an 814px client area — identical at v1.2.5 and v1.3.0, and
identical in both languages.** The frame has scrolled since the UI shipped;
nothing here made that worse. Row 1 of `.controls` is 281.9px and the keyboard
bottom is 1100.8px in every combination measured.

**The 1180 x 820 frame is a Locked Decision. Nothing here moves it.**

### Testing
- `check-i18n.js --plugin O-simpleSubtractive`: exit 0, on **canon v2**.
- `check-i18n.js --strict-v2`: exit 0 repo-wide — **10 canon v2, 0 canon v1**.
- `check-ui-labels.js --plugin O-simpleSubtractive`: **ALL CHECKS PASSED**
  across three states (default, gear panel open, lesson preset picked) with
  **ZERO** non-label elements moved between English and French; vacuity
  48/52 labels (92%) and 26/26 attributes confirmed actually switching;
  `dataset.label === textContent` holding after init, after the switch and
  after a state pass in both languages; 53 of 52 `[data-i18n]` elements visible
  in at least one state; no uncaught page error; every resource served.
- Negative controls: each of the five CSS rules above reverted ALONE re-breaks
  assertion 7 with the exact deltas tabled — none of them is decoration.
- `boot-all-uis.js`: clean, 52 i18n elements, 0 native `title=`.
- Render harness: **ALL PASS, 19 probes**, with v1.2.5's numbers unchanged
  (`noteoff-click` preRms 0.1555 / tailRms 0.1058, `curve-vs-measured`
  maxErrDb 0.00, `self-osc-in-tune` ratio 2.016).
- `auval -a` lists `aumu OSiS OuDv`.

### Not verified
- **The C++ persistence round-trip has not been executed by hand on this
  plugin.** That a language choice survives a session save/quit/reopen is
  reasoned from `getStateAsXml()`/`setStateFromXml()` and the `isVoid()` guard,
  not measured.
- **Windows / WebView2.** WebView2 font metrics differ from WebKit's, so a
  French label measured as fitting on macOS could clip on Windows. Carried as a
  named deferral, blocked on hardware — the same one
  `.github/workflows/ci-tests.yml` already records.

## [1.2.5] — 2026-08-25

### Fixed
- **Clicks on note-off, at any settings** (ported from O-simpleFM v1.2.5; found
  by a suite-wide sweep of the per-block ADSR push pattern). Root cause: the
  processor pushed ADSR parameters into the live `juce::ADSR` amp + filter envelopes every
  block via `setParameters()`, whose `recalculateRates()` recomputes the release
  slope from the SUSTAIN level — clobbering the envelope-value-based rate that
  `noteOff()` had just computed. With sustain = 0 the recomputed rate is 0, and
  `recalculateRates()` treats a zero-rate release as finished: it hard-resets the
  envelope one block after every note-off, truncating the ringing tail to
  silence instantly — the click. (JUCE's ADSR docs explicitly forbid changing
  parameters during playback.)
  Fix in `SubVoice.h`: envelope params are cached each block but only pushed to
  the live envelope(s) when their values actually change AND the voice is not in
  its release phase; changes made mid-release apply at the next note-on. The
  release therefore always completes at the rate captured at note-off.
- Render-harness: new `noteoff-click` probe (sustain 0, slow decay, note-off
  mid-decay) asserting the release tail still rings after note-off.

### Testing
- Render harness: ALL PASS including the new probe (preRms 0.1555 / tailRms 0.1058).
- Negative control: probe re-run against v1.2.4 voice code fails as expected
  (preRms 0.1555 / tailRms 0.0000 — the tail is truncated to exact silence one block after note-off).

## [1.2.4] — 2026-08-08

First published release (version aligned with the O-simple pedagogical suite).

### Changed
- Cross-platform release builds (macOS VST3+AU, Windows VST3, Linux VST3) via GitHub Actions
- AGPL-3.0 notice headers added to all Ouaricon-authored sources

## [1.0.0] — 2026-06-25

First release. A teaching subtractive synth for the Ouaricon pedagogical suite:
the canonical **oscillator → filter → VCA** voice with two independent ADSR
envelopes, built around the O-simpleFM / O-simpleAdditive north star — a tight
loop between gesture and *visible* consequence. Lower the cutoff and watch the
upper harmonics fall away under the live filter curve; push resonance to
self-oscillation and hear the filter whistle on its own.

### Synth engine
- **Source:** one waveform-selectable oscillator — Saw / Square / Triangle / Sine
  — band-limited (PolyBLEP saw & square, polyBLAMP triangle, LUT sine) so it never
  buzzes at high notes. Plus a sub-oscillator (square, −1 octave) and a white-noise
  source, each with its own level.
- **Filter:** a zero-delay-feedback state-variable filter — **LP / HP / BP / Notch**
  at **6 / 12 / 24 dB/oct** — with cutoff, resonance, bipolar filter-envelope amount
  (octaves) and cutoff key-tracking. Pushed to max resonance it **self-oscillates**
  into a clean, bounded sine that plays in tune with key-track (soft-knee limiter +
  resonance-dependent make-up). Zero added latency (no oversampling).
- **Envelopes:** two independent `juce::ADSR` envelopes — one sweeps the cutoff, one
  shapes the VCA and voice lifetime — so brightness and loudness move separately.
- **Voicing:** 16-voice **Poly**, plus **Mono** and **Legato** modes with **glide**
  (portamento) — the same voice serves the classic monosynth and the polysynth.

### Live teaching UI (JUCE 8 WebView)
- Headline **filter-response-over-spectrum** visual: the closed-form filter magnitude
  curve overlaid on the live output spectrum on one shared log-frequency axis — you
  watch the curve subtract harmonics in real time (matches the audio filter to 0.00 dB
  by construction).
- Output **scope**, a **dual-ADSR** display with live envelope markers, an
  **oscillator → filter → amplifier** signal-path diagram that highlights the active
  stage, **30 hover tooltips**, and an on-screen QWERTY/click keyboard.

### Concept-preset tour (FUNC-06)
- Eight named factory patches, each isolating ONE idea, loadable from the UI:
  **Saw Sweep**, **Pluck**, **Brass Stab**, **Sweep Pad**, **Acid Bass** (303),
  **Square Bass** (hollow), **Noise Wind** (filtered noise), **Self-Oscillation**
  (the in-tune whistle). Selecting a preset writes the whole APVTS through the host
  API, so every on-screen control and visual snaps to the new patch automatically.
- Playable enough (FUNC-07) to double as a simple subtractive instrument — bass,
  lead, pluck and pad starting points are one click away.

### Platform / packaging
- VST3 + AU (macOS); Windows WebView2 flags set (`NEEDS_WEBVIEW2 TRUE` +
  `JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1`).
- Full APVTS state persistence (20 parameters round-trip).

### Validation
- **auval: AU VALIDATION SUCCEEDED.**
- **pluginval strictness-level 10: ALL TESTS PASSED (SUCCESS).**
- Stage-2 offline render-harness gate green (band-limiting / self-oscillation-in-tune /
  closed-form-curve-vs-measured-response).
