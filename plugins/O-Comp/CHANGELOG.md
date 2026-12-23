# O-Comp Changelog

All notable changes to this plugin will be documented in this file.

## [1.12.0] - 2026-12-22

**This changes the sound of existing sessions.** Any session or preset with signal over the knee now compresses more, and usually comes out quieter, because the compressor now gives the gain reduction its curve shows. There is no switch back to the old behaviour. To get closer to an old sound, raise the threshold. Signal that stays below the knee, and anything at ratio 1:1, passes exactly as before.

No parameter, range, preset value or auto-gain formula changed.

Average gain reduction on test signals peaking at -6 dBFS, 1.11.5 -> 1.12.0:

| Preset | Drums | Bass | Sustained | Output level (RMS) |
|---|---|---|---|---|
| Mastering Touch | 0.0 -> 0.3 dB | 0.1 -> 0.8 | 0.0 -> 0.6 | 0.5 to 0.7 dB lower |
| Gentle Glue | 0.0 -> 0.6 dB | 0.4 -> 1.7 | 0.2 -> 1.5 | 0.9 to 1.5 dB lower |
| Drum Punch | 0.2 -> 0.9 dB | 1.9 -> 3.4 | 1.5 -> 3.7 | 1.5 to 2.3 dB lower |
| Natural Dynamics | 0.0 -> 1.6 dB | 1.9 -> 4.1 | 1.1 -> 3.8 | 2.3 to 2.8 dB lower |
| Vocal Smooth | 0.1 -> 2.3 dB | 3.1 -> 5.9 | 1.9 -> 5.5 | 2.8 to 3.5 dB lower |
| Bass Control | 0.8 -> 3.3 dB | 5.4 -> 8.3 | 4.6 -> 7.7 | 2.8 to 4.1 dB lower |
| Aggressive Smash | 4.7 -> 8.3 dB | 16.0 -> 18.2 | 16.2 -> 18.1 | 1.8 to 4.4 dB lower |
| Parallel Crush | 11.3 -> 15.2 dB | 26.4 -> 28.3 | 27.0 -> 28.5 | 1.2 to 4.0 dB lower |

### Fixed

- **Gain reduction matches the transfer curve at every Attack and Release setting.** A 0 dBFS tone at threshold -20 and ratio 4:1 should be reduced by 15 dB. It got 13.7 dB at 10 / 100 ms, 10.5 dB at 100 / 100 ms and between 0 and 3.8 dB at 100 / 10 ms. It now gets 15.0 dB at all of them, from 50 Hz to 5 kHz.
- **Attack and Release take the time they show.** Attack 10 ms took 27 ms to reach 63 %; it now takes 10. Release 100 ms took 22 to 57 ms, depending on how far the signal dropped; it now takes 100 whatever the drop. Release settings below 20 ms run a little long: 10 ms recovers in 15 ms.
- **Fast settings no longer distort low notes.** Attack 0.1 / Release 10 ms on a 50 Hz tone: 9.6 % distortion before, none measurable now.
- **Threshold, Ratio and Knee no longer click or zipper.** They were applied once per host block, so a threshold jump could change the gain by 17.5 dB between two samples. They now glide over 20 ms, and the auto-gain makeup glides with them.
- The gain-reduction readout no longer shows "-0.0" while a release fades out.

### Changed

- The detector holds the peak level for 10 ms and applies the curve to that; Attack and Release then act on the gain reduction instead of on the level. Still zero latency, still peak-reading and stereo-linked.
- The Envelope display shows that held level, so a steady signal's Envelope and gain-reduction readings are one point on the drawn curve.

### Testing

- New `tests/detector-gate`: 34 of 34 checks pass; 1.11.5 fails 25 of them. It also covers the external key, both sidechain filters, stereo link, mono, meters and block sizes.
- Not yet listened to.

## [1.11.5] - 2026-12-10

**New dials. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- The suite's fluted dial, from the shared fluted-dial module 1.0.0, replaces the vine arcs on all eight dials. The value arc is gone; the ink index line on the cap shows the setting, and a printed dot scale marks minimum, centre and maximum. The rim and cap stay still; only the index turns, eased as before.
- The dials draw at 46 px (main row) and 28 px (detector strip) at the same centres, inside the same 52 / 34 px click areas, so their dot scales clear the title, the preset bar and the detector strip's rule. Captions, readouts and the meters do not move.

### Testing

- check-ui-labels 171 PASS, ui_tip_render_check 312 PASS, check-i18n --strict-v2 all pass (50 plugins), dial-scale selftest 4/4.
- Rendered at 620 x 420, 1x and 4x, in English, French and Chinese. Every control group, caption, readout, meter, select and button box is identical to 1.11.4 (largest difference 0 px), and each dial is centred in its click area to within 0.01 px.
- Nearest dot to anything else: 1.1 px (detector dials to the strip's rule) and 1.5 px (OUTPUT to the preset bar).
- Drag, host-side changes (index at -135 / -67.5 / +135 degrees for 0 / 0.25 / 1 after the easing settles), double-click value entry, Alt-click reset to the default and the wheel all behave as in 1.11.4.

## [1.11.4] - 2026-11-03

O-Comp now uses the shared preset-manager module (1.1.0) instead of its own older copies. No DSP or parameter change. User presets and saved sessions load with the same values as 1.11.3.

### Fixed

- **Factory presets now reset the sidechain.** They store only the seven compressor controls. In 1.11.3, loading one left SC Source, SC HPF, SC LPF and SC Listen at whatever they were before. So a factory preset loaded with SC Listen on kept playing the detector signal, and External stayed selected. Omitted controls now return to their defaults first (Internal / Off / Off / listen off), which is what v1.10.0 said a preset without them should load as.
- **Factory presets are no longer rewritten every time the plugin opens.** Each new instance and each host scan wrote all eight files to disk, and two instances starting together could collide on them. They are now written once per plugin version.
- **The preset bar no longer waits forever if the WebView bridge is missing.** It stops after 5 seconds and logs an error.
- Preset names containing `/`, `\` or `:` are now saved under a safe file name instead of being treated as paths.

### Changed

- `OuariconPresetManager.h` and `preset-manager.js` now come from `modules/persistence/preset-manager`, which also brings its later preset fixes and API.
- **Prev** on a fresh instance (no preset picked yet) now goes to the first preset, not the last. Next is unchanged.

## [1.11.3] - 2026-10-26

Windows WebView2 hardening and locale-independent meter data (ui-hardening-phase0). No DSP, parameter, preset or state change; no visual change.

### Fixed

- **Windows: the WebView2 user-data folder moved out of bare `%TEMP%`** to `%APPDATA%\Ouaricon\WebView2\O-Comp`, created before the editor opens. `%TEMP%` is wiped by cleaners and can be locked by other processes, and the folder was shared by every plugin using it.
- **Windows: when WebView2 cannot start** (runtime missing, data folder unusable) the editor now shows a native "needs Microsoft Edge WebView2" notice with a download link, instead of JUCE's silent fallback to the legacy IE control (a "page not found" window). The effect keeps working and host automation still reaches every parameter. Same convention as O-simpleSubtractive v1.7.4.
- **Meters on comma-decimal systems.** The meter push was built with `String::formatted("%f")`, which follows the host's C locale: on a French-region system it wrote `-12,5` and the page received the wrong number of arguments. Numbers are now always written with a `.`, and a non-finite value falls back to the meter's own floor.

## [1.11.2] — 2026-10-19

### Fixed

- **Clicking another dial now applies a typed value.** With a value-entry field open, pressing on a different dial left the field open and its readout frozen. The press now applies the typed value and closes the field before the new drag starts.

## [1.11.1] — 2026-10-19

### Changed

- **Double-click a dial to type a value** — Enter or click away applies, Esc cancels. **Alt/Option-click resets** a control to its default (this was double-click).
- Double-click works on the knob or on its readout. Times take ms (or `0.05s`); the SC HPF / SC LPF fields take Hz (`1.2k` = 1200 Hz) or `off`.
- The Alt/Option-click reset is now one host gesture, so touch/latch automation records it (the old double-click reset wrote the value with no gesture).

## [1.11.0] - 2026-09-27

UI pass R4/R5 from review 260924-nho (Phase C): palette tokens, a paper wash,
AA text inks and the bundled EB Garamond face. MINOR because the colour and
face visibly change. There is no DSP, parameter, range, state-format or
i18n-key change, and no element moves. The vine-arc knob interaction JS is
untouched (its colours are CSS and moved to tokens), so keyboard/ARIA knobs
(R7) remain open.

### Changed

- **Palette tokens (R4).** The page `<style>` had 0 custom properties and 62
  hex literals. It now opens with a `:root` block, and no hex literal remains
  outside it. Palette washes use `rgba(var(--x-rgb), a)`. Black/white shadows
  and the viz panels' white plate stay literal. The canvases cannot read
  `var()`, so their colours mirror the tokens in a `CANVAS_INK` constant, and
  the empty-preset row's inline `#888` (3.0:1 on paper) is `--text-muted`.
- **Paper wash.** `body` lays `--paper` at 0.40 over `paper-bg.jpg`. The bare
  JPG's median is `#DDBF99`, but its stains sit under the knob row and the
  detector strip, where captions and readouts read 2.1-4.2:1.
  `background-color` is the washed median `--paper-ground #E7CFB0`
  (invisible under the image; it is what `measure-ui --contrast` scores).
- **AA inks** (from `ouaricon-naturalist-001`):
  - Engaged fills move to an opaque `--leaf-fill #4E6839` under cream text:
    Auto-Gain / SC Listen ON (a moss-to-sage gradient under white, 2.2-3.1:1),
    the pressed hover-help switch (3.06:1) and the open gear.
  - The preset `< > Load Save` buttons and the gear move from walnut at
    0.3 / 0.5 to opaque pre-composited `--btn-idle #D5C4AD` /
    `--btn-hover #C0AD94`, and the preset name to opaque `--paper` /
    `--cream`. Translucent fills let the stains through (3.7-4.0:1).
  - The gear is no longer dimmed with `opacity: 0.6`, which dimmed its glyph
    to 2.1:1. It is quiet by fill instead.
  - Knob readouts (`.value-display`) move from `--ink-soft` to `--ink`. At
    9px over the stains, `--ink-soft` still read 3.9-4.5:1 under the wash.
    The readout stays subordinate to its 11px caption by size.
- **9px floor.** Already met: no DOM text and no canvas label renders below
  9px, before or after.
- **Bundled EB Garamond (R5).** `modules/ui/eb-garamond` is direct-embedded:
  4 SOURCES in `O-Comp_UIResources` and 4 `getResource()` branches. The
  stylesheet is linked before the page `<style>`. `--font-serif` replaces
  the 10 declarations across the three `Garamond`/Times stacks, and the canvas
  labels take the same stack through `CANVAS_FONT`. The bare `Garamond` entry
  never resolved on macOS: CDP shows the page rendered in Times New Roman, and
  the canvas labels (`Garamond, "PingFang SC", ...`) in PingFang, a sans face.
  Both now resolve to EB Garamond. The envelope canvas repaints every frame and
  the transfer-curve canvas draws no text, so no `document.fonts.load()` repaint
  hook is needed.

### Testing

- **Pixel probe** (text and canvases hidden, transitions off, 2x screenshot,
  p5 under each glyph band, overlay-occluded boxes skipped; 4 states: default,
  Auto-Gain + SC Listen armed, settings popover, preset menu; en/fr/zh-Hans):
  before **69/108** text boxes below AA, min **2.08**. After **0/105**
  unoccluded. The last 3 rows are the `+0.0 dB` output readout while the preset
  menu is open, whose bottom edge (y 100) covers the readout's top 4px
  (p5 2.85, median 5.8). Default state clears AA. 0 under 9px before and after.
- **`measure-ui --contrast`**: 3/37 -> 0/37 below AA per language (min
  1.01 -> 4.59), 0 under the 9px floor. It is blind to the JPG ground (24 nodes
  over background-image), which is why the probe above is the real measurement.
- **CDP `getPlatformFontsForNode`**: title, readouts, strip caption and preset
  buttons resolve to EB Garamond (were Times New Roman).
- `check-ui-labels` (en/fr/zh-Hans): all checks pass, 171 PASS lines before and
  after, geometry unchanged. `check-i18n`, `i18n-fr-lint` and `i18n-zh-lint`
  pass.

## [1.10.2] - 2026-09-24

**Chinese sidechain Source caption now uses the glossary term.** PATCH: UI
string only. No parameter, range or state format changes.

### Fixed

- `label.scSource` and `tip.scSource` (zh-Hans) read `来源`, which failed
  `i18n-zh-lint` Z5: the suite glossary pins "Source" to the root `源`
  (`scripts/i18n-zh-glossary.js`), and Z5 matches whole strings, so the
  two-character word did not satisfy it. Both entries now read `源`, the same
  form O-Octagon ships for its Source control. Both entries stay
  `reviewed: 'mt'`. Found by the 260924-nho UI/design review, §4.3.

### Verified

- `node scripts/i18n-zh-lint.js` exits 0 (was exit 2, 2 findings, O-Comp only).
- `node scripts/check-i18n.js`: ALL CHECKS PASS, 44 localized plugins.

## [1.10.1] - 2026-09-14

**Four defects in the v1.10.0 sidechain, all found in verify.** PATCH: no
parameter is added, renamed or removed, no range moves, and the state format is
unchanged. A v1.10.0 preset or session restores bit-identically.

### Ships in this release

**This is the first release since v1.9.0 (2026-09-04), and the download contains
v1.10.0 as well as v1.10.1.** v1.10.0 is where the external sidechain arrives; it
has its own section immediately below, and is summarised here because the two
versions ship as one download.

- **v1.10.0 — external sidechain.** A discrete Sidechain input bus, which appears
  as Logic's Side Chain menu and as a second input pin pair in VST3 hosts; an
  Internal/External source select; detector-only high-pass and low-pass filters
  with 0 Hz = Off, leaving the audio itself untouched and adding no latency; and a
  sidechain listen toggle that keeps the gain-reduction meter reading while you
  monitor the key. Four parameter IDs are added, nothing is renamed or removed,
  and the state format is unchanged. It also fixed a defect in which a mono track
  could take 10 dB of gain reduction nothing asked for: the detector sized its
  channel loop from the whole buffer, so with the key bus enabled it read a key
  channel as a main channel. The frame grows 620x360 to 620x420 for the new
  Detector / Sidechain strip, in English, French and Simplified Chinese.

Everything below describes v1.10.1 only.

### Fixed

- **"External" with nothing routed made the compressor inert in Logic instead of
  falling back to the internal detector.** The auto-fallback tested the *bus*, not
  the *signal*. `getBus()`, `isEnabled()` and `getChannelCountOfBus()` are all
  properties of the negotiated layout, and an AU host does not disable an unrouted
  sidechain — it hands it a buffer of silence. All three therefore read true with
  nothing patched in: the detector read zeros, the envelope parked at −60 dB, and
  no gain reduction ever happened. The v1.10.0 release note promised the opposite
  of what shipped. The verdict now comes from signal presence. The key is scanned
  until it first carries anything above −140 dBFS and that result is latched, so
  the scan costs nothing once the key is live and a key with real dynamics can
  never flap back to the internal detector during a quiet bar. The bus checks
  remain as a prerequisite, which is what a VST3 host that genuinely disables the
  bus needs. The latch re-arms whenever the source returns to Internal, so a
  re-patch is picked up rather than judged against an older routing.

- **SC LPF silenced the plugin at any sample rate below 40 kHz.** The "20 kHz is
  Off" ceiling is an absolute bound; Nyquist is not. At 32 kHz Nyquist is 16 kHz, so
  anything the knob offered between 16 and 20 kHz built a detector biquad whose pole
  pair sits at |z| = 1.32 — outside the unit circle. The detector state diverged
  within a few hundred samples. What that sounds like is not a glitch: the runaway
  envelope becomes a gain-reduction figure so large that it converts to a zero
  multiplier, so the compressor slams shut and the plugin outputs digital silence
  and stays there. Measured at −120 dB where a working build reads −40 dB. JUCE
  asserts on exactly this, but the assertion is compiled out of a Release build, so
  nothing caught it in a shipped plugin. Both detector filters now clamp their
  corner to 0.45 × rate. At 44.1 kHz and above nothing changes; 0.45 rather than
  0.5 because at exactly Nyquist the poles land *on* the unit circle. The same code
  is in O-MultiBandCompressor, fixed there as v1.12.2 — where the same defect
  presents completely differently.

- **Double-clicking SC HPF or SC LPF switched the filter on instead of resetting
  it to Off.** The reset read `paramDefaults[id] || 0.5`, and the default for both
  is `0.0` — falsy, so `||` substituted 0.5. Under the 0.3 skew that is 198 Hz on
  the HPF and 1984 Hz on the LPF. The handler now tests the *type* of the stored
  default rather than its truthiness, so a legitimate 0.0 survives, and warns
  rather than guessing when a knob has no default recorded at all.

- **The first block that enabled a detector filter allocated on the audio thread.**
  `juce::dsp::IIR::Filter<float>` default-constructs from `Coefficients(1, 0, 1, 0)`
  — a *first-order* set. The first biquad assignment in `processBlock` took the
  order to 2, and the next `processSample()` saw the mismatch and called `reset()`,
  which runs `HeapBlock::malloc()`. Both filter pairs are now seeded with a real
  biquad in `prepareToPlay()`, on the host thread, so the order is already 2 and no
  later assignment can change it. O-MultiBandCompressor has carried this seed since
  its v1.6.0; O-Comp lifted the update function without it.

### Compatibility

No parameter, range, type or state-format change, so a v1.10.0 preset or session
restores exactly. Logic caches a plugin's I/O configuration against its version
number, so the new version number means a rescan on first load — expected, and the
same note as v1.10.0.

## [1.10.0] - 2026-09-14

**External sidechain.** A real key input: a discrete Sidechain bus, an
Internal/External source select, a detector high-pass and low-pass, and a
sidechain listen toggle. MINOR: four parameter IDs are added; nothing is renamed,
no range moves, nothing is removed, and the state format is unchanged.

### Added

- **A discrete Sidechain input bus.** The first plugin in this suite to negotiate
  a main bus alongside an aux bus. Appears as Logic's Side Chain menu and as a
  second input pin pair in VST3 hosts.
- **`sc_source`** — Internal or External. Selecting External with nothing routed
  falls back to the internal detector, so the compressor always works rather than
  going silent on a routing mistake.
- **`sc_hpf` / `sc_lpf`** — detector-only high-pass and low-pass, 0 Hz = Off. The
  audio itself is untouched and no latency is introduced. Keeps subsonic rumble
  from ducking the whole mix, or stops cymbals and air holding the compressor down.
- **`sc_listen`** — monitor the filtered detector signal. The gain-reduction meter
  keeps reading while you listen, so the display stays true.
- The frame grows 620x360 to 620x420 for the new Detector / Sidechain strip, in
  English, French and Simplified Chinese.

### Fixed

- **A mono track could take 10 dB of gain reduction that nothing asked for.** The
  detector sized its channel loop from the whole buffer capped at two. With a mono
  main bus and the key bus enabled the buffer carries three channels, so the second
  channel pointer became a *key* channel: the detector read it and the gain write
  landed in it. The count now comes from the main bus. Present since the aux bus
  was added and never shipped.

### Compatibility

A v1.9.0 preset or session restores its seven parameters exactly. On a fresh
instance the four new parameters sit at Internal / Off / Off / listen-off, so an
old preset reproduces v1.9.0 behaviour bit for bit.

One nuance worth stating plainly: applying a preset sets only the parameters that
preset names. So an old preset loaded *after* you have changed the sidechain
controls in the same session leaves those controls where they are, rather than
returning them to Off. That is not new here — it is how every parameter has always
behaved with a partial preset, and it is shared by the eight plugins using this
preset manager.

### Note for Logic Pro users upgrading

Logic caches a plugin's I/O configuration against its version number, so a plugin
that gains a sidechain at the same version can keep showing no Side Chain menu no
matter how many times its caches are cleared. This release carries a new version
number, which is what makes the menu appear. If you have been running a
development build, expect a rescan on first load.

## [1.9.0] - 2026-09-04

**Simplified Chinese.** Every caption, hover-help body and accessible name
renders in 简体中文 alongside English and French. MINOR: a language is added; no
parameter, range, type or state format changed.

Wave 4a of the suite-wide zh-Hans rollout.

### Ships in this release

**This is the first release since v1.5.0 (2026-07-01), and the download contains
versions 1.6.0 through 1.9.0.** The five versions between them are not described
below; each has its own section further down this file.

- **v1.6.0 — the page speaks French.** 22 label strings, 7 accessible names and
  the 3 canvas-painted captions, selectable from a gear popover at the top of the
  frame; the choice persists with the session as a non-parameter `uiLanguage`
  property on the state tree, deliberately not an automatable parameter. Also
  corrected a v1.5.0 layout defect: `.preset-action-btn` inherited the UA default
  padding, leaving an 18px content box inside a 32px button while the English
  caption "Load" renders 18.5px.
- **v1.7.0 — hover-help, in both languages.** Nine tooltips — one for each of the
  seven parameters plus the settings gear and the language selector — and the
  cursor-following renderer to show them, which the page did not previously have.
  The hover area is the whole knob-plus-caption-plus-readout column, not the 52px
  vine face.
- **v1.7.1 — French copy revised** against the suite glossary: SAUVER → ENREG.,
  RELÂCHE → RELÂCH., GENOU → COUDE, Paramètres → Réglages, plus typographic
  apostrophes, no-break spaces and true minus signs throughout. `<html lang>` now
  follows the selector, so assistive technology reads the page in the language it
  is displayed in.
- **v1.8.0 — a switch for the hover help.** A second row in the settings popover;
  the tooltip layer could not previously be turned off. Default ON, so an existing
  user's plugin behaves exactly as it did.
- **v1.8.1 — the French caption for that surface became `Infobulles`**, the noun
  French DAW and OS interfaces use, with every sentence re-agreed from feminine
  singular to feminine plural.

Everything below describes v1.9.0 only.

### Added

- **`zh-Hans` on all 39 entries.** 36 of the 39 name strings take their rendering from `scripts/i18n-zh-glossary.js`. Lint rule Z5 enforces the
  glossary renderings.
- **The endonym `简体中文`** in the language selector, as numeric character
  references.
- **A third branch in the language codec** (`PluginProcessor.h`), pure ASCII.
  **No Han character exists anywhere under `Source/`.**

### Changed

- **The CJK font tail on six measured declarations**, placed before the trailing
  generic rather than after it: Chromium resolves a bare `serif` against the
  document's language, so a tail written after the generic is never consulted.
- **AND ON THE TWO CANVAS FONT STRINGS.** The envelope display draws its
  captions with `ctx.fillText`, and canvas text is not in the DOM — no CSS rule
  reaches it and `check-ui-labels` cannot measure it, so a missing face there
  would have shipped as a silent fallback that no gate in this repo can see.
- **Four line-height pins** closed thirteen moved elements across the control
  groups. Each ratio is the element's own measured English line box over its own
  font size; the English and French arms report 0 FAIL before and after.
- **`tests/ui_tip_render_check.js` derives its language list.** It previously
  ASSERTED the pair and would have hard-failed the day a third language landed.
  It now sweeps every non-English arm and refuses a list it cannot read.

### Fixed

- **Two hover-help bodies stated things that were false**, in English and in
  French both, and both are removed rather than extended. `tip.gearBtn` said the settings panel holds nothing but the language while the hover-help switch has sat beside it since v1.6.0, and `tip.langSelect` counted the selector's options. No gate can
  see this class of defect — the sentences stay grammatical and the tooltips
  render — and both edits are deletions, so the French review flags stand.


### Review status

Every Chinese string is at **`reviewed: 'bt'`** — drafted, then read back through
an INDEPENDENT reverse pass, triple by triple, all 49 rows, twice.

- forward: `claude-opus-5 forward draft, quick-260904-qrc Task 3, 2026-09-04`
- reverse round 1: `claude-sonnet-4-5 reverse pass, fresh non-interactive
  session, no tools, cwd outside the repo, 2026-09-04`
- reverse round 2: `claude-opus-5 reverse pass, SECOND fresh session, fresh
  salt, no tools, cwd outside the repo, 2026-09-04`

The English was withheld from every batch and the row ids were blinded with a
per-batch salt, so no pass could recover a string's source or correlate one
round against another. Round 2 shares zero ids with round 1 and returned no re-authors.

**The native-reader level stays OPEN, and that is disclosed rather than hidden.**
This project has no native Chinese reader.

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
  `ocomp.tipsEnabled`.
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

- **The second row costs nothing.** With the popover forced open it occupies **y 25..87, 176 x 62 px — byte-identical in English and French** — inside a 620 x 360 frame. The header note about `#lang-select`'s tip paint order is untouched. The switch face measures **42.00 x 18.00 px in both languages**: *On* and *Marche* both fit inside the 42 px floor.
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

- **18 French entries revised** against the suite glossary (`scripts/i18n-fr-glossary.js`)
  and its lint, which went from 39 findings to 0 with `--strict` exiting 0. Eight are
  terminology, eleven typography, one an agreement error and three a change of meaning.
  The visible ones: the preset bar's **SAUVER → ENREG.** (Sauver is a calque; the
  glossary's abbreviation measures 23.75px against the button's 30px content box, which
  is *narrower* than the 25.00px the calque was chosen for), the knob captions
  **RELÂCHE → RELÂCH.** and **GENOU → COUDE**, the gear's accessible name
  **Paramètres → Réglages** — which also removes a contradiction with the gear's own
  tooltip, that already said Réglages — and, throughout the hover-help, typographic
  apostrophes for straight ones, no-break spaces before every colon and semicolon and
  between every number and its unit, and a true minus sign in "−60 à 0 dB" and
  "−12 à +24 dB". Three sentences said something the English did not and were corrected:
  a transient is masculine in French, a release time does not pump (the compressor does),
  and "boutons" alone does not say *knobs* on a page that also has buttons.
- **`<html lang>` now follows the language selector** (canon change, all plugins), so
  assistive technology reads the page in the language it is displayed in.

### Not changed

- **`reviewed: false` on all 34 French entries.** That flag records a *native speaker*
  reading the copy, and this pass is a second machine reading against a glossary and a
  lint. The `i18n.js` header records the pass; the flag still records the human, and
  `node scripts/check-i18n.js` still prints the 34-entry worklist.
- **No English copy, no keys, no bindings, no CSS.** The English strings are byte-identical
  to v1.7.0, proven by importing both revisions and comparing every `en` value.

## [1.7.0] - 2026-08-30

Hover-help, in both languages. Stage M batch M1 of the repo-wide i18n rollout.

### Added

- **Nine tooltips, English and French** — one for each of the seven APVTS parameters plus
  the settings gear and the language selector. The dump and the page reconcile exactly:
  `.planning/params.tsv` lists seven parameters and every one of them has a control here,
  so nothing is host-reachable but page-unreachable and nothing on the page is unbacked.
  Bound through `TIP_BINDINGS`, which walks `closest('.control-group')` so the hover area
  is the whole knob-plus-caption-plus-readout column rather than the 52px vine face.
- **A renderer, because the page had no way to show one.** Canon v2's `applyI18n()` writes
  `data-tip-title` and `data-tip` onto the anchors and stops; at v1.6.0 there was no
  `#tooltip` element, no `.tooltip` rule and no hover handler on this page. Authoring the
  copy alone would have shipped nine invisible strings past three green gates —
  `check-i18n` only counts bindings, `check-ui-labels` has no tooltip awareness at all, and
  `boot-all-uis` counts `aria-label` and `title` and never `data-tip`. `setupTooltips()` is
  ported from O-simpleFM's delegated cursor-following renderer and styled in this page's own
  paper plate: `#F5E6D3`, a 1px `#8B7355` rule and `.settings-popover`'s 2/2/6 shadow.
- **`tests/ui_tip_render_check.js`** — 156 assertions against the real page at the shipping
  620 x 360, in English and again in French and back. Every binding resolves; every anchor
  SHOWS a tip; the rendered title and body are BYTE-EQUAL to the table (not "contains" — a
  `.tip-title` that kept the previous anchor's text passes a contains check); every tip
  rectangle is inside all four frame edges. `TIP_BINDINGS`, the `max-width` cap, the clamp
  margin and `setSize` are all PARSED out of the shipped files, never retyped.

### Changed

- **The focus arm is latched to the keyboard.** The reference renderer opens a tip on any
  `focusin`, and a mouse click on a `<button>` focuses it — so the tip `pointerdown` had
  just hidden reopened on top of whatever the click opened. Measured here with the latch
  removed: clicking `#gear-btn` pins a 250 x 115 tip at (236, 37) covering the settings
  popover it had just opened by **3800 px²**. `:focus-visible` is deliberately not the
  discriminator — Chromium reports it false for a programmatic `.focus()` after a click, so
  a gate driving focus directly would measure "no tip" and record that as correct. An
  explicit `lastInputWasPointer` latch, cleared by any keydown, is the same rule and is
  drivable with real events.
- The console banner and the `i18n.js` header now say v1.7.0, and the settings-popover
  comment no longer claims this plugin has no hover-help.

### Notes

- **All nine French bodies are machine drafts, `reviewed: false`.** The native-speaker
  worklist for this plugin is now 34 entries (9 tooltip bodies + 3 canvas captions + 22
  labels). No native speaker has read any of it.
- **Ranges keep the readout's decimal point, not French convention.** The bodies say
  "0.1 à 100 ms", not "0,1", because `.value-display` formats "0.1 ms" and "4.0:1" with a
  point in both languages and a tip that spells a number differently from the readout beside
  it describes a control the page does not have. Flagged in `i18n.js` so a reviewer changes
  both or neither.
- **`auto_gain` names its two faces in French inside the body** (ARRÊT / MARCHE). That is not
  a D-01 arm-1 problem: arm 1 exempts an `AudioParameterChoice` OPTION so the page and the
  host automation lane agree, and this plugin has no choice parameter at all — six floats and
  one bool. ARRÊT and MARCHE are the button's own French faces.
- **The three `canvas.*` entries keep their empty bodies and stay unbound.** They are
  `fillText` strings painted into `#envelopeCanvas`; they are captions with nowhere to live,
  not tips. The render gate asserts no empty-body entry is bound.
- No hover-help on/off toggle (an M1-wide decision), and no tips on the preset bar (out of
  M1 scope — those four controls took accessible names from their deleted `title=` at
  v1.6.0). No `tabindex` was added to `.control-group`: these knobs are mouse-drag,
  wheel and double-click-reset only, so a tab stop would add tab-order noise for a control
  the keyboard still could not turn.
- Geometry: **nothing moved.** `check-ui-labels --plugin O-Comp` is BYTE-IDENTICAL to the
  v1.6.0 baseline across all three driven states, `moved=0` before and after, and the `[8b]`
  inert-element count stays at 1. `boot-all-uis` counts are identical measured against HEAD
  and the working tree: text 25, aria-label 8, title 0, `[data-i18n]` 13. No pin was added,
  so none is claimed and none is owed a negative control.

### Changed
- **The French decimal separator is a comma.** Settled by the developer,
  2026-08-30, after two plugins in the same Stage M batch shipped opposite
  answers. `tip.attack`'s `0.1 à 100 ms` now reads `0,1 à 100 ms`.

  The reasoning that produced the point was that the readout formats with a
  point in both languages under D-03, so a body saying `0,1` beside a readout
  saying `0.1` names a control the page does not have. The decision went the
  other way: the comma is correct French and it is what all 21 already-shipped
  tooltip plugins write. **The readout keeps its point** — D-03 exempts the
  readout NODE and that has not moved — because a readout is a
  machine-formatted value and a tooltip body is prose.

## [1.6.0] - 2026-08-29

The page speaks French. Stage K batch K3 of the repo-wide i18n rollout, canon v2.

### Added

- **A French UI, selectable from a gear popover at the top of the frame.** 22 label
  strings, 7 accessible names and the 3 canvas-painted captions. `Source/ui/public/js/i18n.js`
  holds both languages; the canon v2 runtime block in `index.html` is byte-identical to
  `scripts/i18n-canon.js` and gated by `check-i18n` assertion 6.
- **The language choice persists with the session.** `getUiLanguage` / `setUiLanguage`
  native functions, and a non-parameter `uiLanguage` property on the APVTS state tree —
  read back with `isVoid()`, never `isBool()`, because the XML round-trip rebuilds every
  property as a string `var` (`critical_valuetree_xml_roundtrip_loses_type`). Deliberately
  not an `AudioParameterChoice`: it must not appear in an automation lane, and a preset
  must not be able to change which language somebody reads their plugin in.
- **The three strings painted into `#envelopeCanvas` are localized too** — `Envelope`,
  `Gain Reduction` and the live `GR:` readout. A canvas string has no element, so it is
  invisible to both gates: `check-i18n` walks text nodes and `textContent` writes and
  reaches `fillText` through neither. They are housed in `I18N` with an empty body (the
  O-Polystutter shape for a homeless string) and read through `trLabel()` inside the render
  loop, so they follow the selector on the next animation frame.

### Changed

- **`.preset-action-btn` now declares `padding: 0`.** These are `<button>`s with no padding
  declared, so they inherited the UA default `1px 6px`; under the universal
  `box-sizing: border-box` that left an **18px content box inside a 32px button**, and the
  English caption "Load" renders 18.5px of text. The shipped v1.5.0 button was already over
  its own content box in English. Nothing moves: border-box with a pinned width, and the
  caption is centred by `justify-content` rather than by the padding.
- The five native `title=` attributes on the preset bar are **deleted**, per the i18n
  contract §4 — a native title renders a second, untranslated OS tooltip. Their text moved
  to `data-i18n-aria`; no new prose was invented. Label-in-name (WCAG 2.5.3) now holds in
  both languages: "Ouvrir" inside "Ouvrir un préréglage", "Sauver" inside "Sauver un
  préréglage".
- The console banner said `v1.4.0` on a v1.5.0 build. It now says v1.6.0.

### Notes

- **All French is a machine draft; every entry is flagged `reviewed: false`.** No native
  speaker has read it. `label.release` in particular ships as "Relâche" rather than the
  fuller "Relâchement", because the latter measures 62.92px into a 52px knob column and
  slides that knob 5.45px out of line with the other five — proven by reverting to it and
  watching `check-ui-labels` assertion 7 name the knob, the vine arc and the value readout.
- Geometry: **zero existing elements moved** between v1.5.0 English and v1.6.0 English, and
  **zero non-label elements moved** between English and French. French SHRANK on three of
  the seven knob captions.

## [1.5.0] - 2026-07-01

Bundled resolution of code-review findings CR-01 and WR-01/02/03 (see `.planning/REVIEW.md`).

### Fixed

- **CR-01 (critical): Divide-by-zero → NaN in the soft-knee gain formula when `knee == 0`.**
  `calculateGainReduction()` divided by `2 * kneeDB` in the inside-knee branch. With a
  zero/near-zero knee — including the shipped **"Parallel Crush"** factory preset — an
  envelope landing exactly on the threshold evaluated `0/0` → NaN, which flowed into the
  output buffer (audible click at best, latched-NaN channel at worst). Root cause: the two
  guard branches (`x < 0`, `x > 0`) leave the else branch reachable at `x == 0` when the
  knee is zero. Fix: early-return a hard-knee result when `kneeDB <= 1e-6f`.
- **WR-01: Latent out-of-bounds / null-pointer deref on >2-channel layouts.** The
  channel-pointer array is sized 2, but the detection and gain-apply loops iterated the raw
  `getNumChannels()` with no cap. Fix: cap the working channel count to
  `jmin(getNumChannels(), 2)` and add an `isBusesLayoutSupported()` override that accepts
  only mono/stereo main I/O (input must match output), so a wider layout can never be
  negotiated.

### Changed

- **WR-02: Makeup/output gain is now smoothed to remove zipper noise on automation.**
  Auto-gain + `output_gain` were computed once per block and hard-multiplied per sample, so
  automating `output_gain` / toggling `auto_gain` / sweeping `threshold`/`ratio` stepped the
  gain discontinuously at block boundaries. Now wrapped in a `juce::SmoothedValue` (20 ms
  ramp), initialized in `prepareToPlay()` and advanced per sample. Shared computation
  factored into `computeMakeupGainLinear()`.
- **WR-03: Preset Prev/Next no longer jumps to the alphabetically-first preset after loading
  an imported (or deleted) preset that isn't in the Factory/User list.** When the current
  name resolves to index -1, `getPreviousPreset()` now returns the last entry (treating the
  unknown preset as "before the list") instead of the first, matching `getNextPreset()`'s
  wrap semantics. Note: fix applied to O-Comp's local copy of the shared `preset-manager`
  module — the module master carries the same latent behavior and can be updated suite-wide
  via `/modules` separately.

### Testing

- Release build + `pluginval` (strictness 8) via build-and-install; installed to system
  VST3/AU with cache clear and dual-variant sweep. Verified AU registers via `auval`.

## [1.4.3] - 2026-03-06

### Fixed

- Fixed auto-gain overcompensation making output significantly louder than input - applied 50% scaling factor to theoretical makeup gain formula (industry standard approach)

## [1.4.2] - 2026-02-13

### Fixed

- Fixed license overlay blink on plugin open - overlay now uses `addChildComponent` (hidden by default) instead of `addAndMakeVisible`, preventing brief flash before license check completes

## [1.4.1] - 2026-02-07

### Changed

- **Replaced seed-knob dials with SVG vine-arc knobs** matching O-Detune's style
  - Knobs now render as animated SVG circular arcs instead of CSS radial-gradient circles
  - Smooth `requestAnimationFrame` interpolation for vine fill animation
  - Added mouse wheel support for fine control
  - Knob size increased from 40px to 52px for better visibility
  - Colors: walnut track (`rgba(139,115,85,0.3)`) with accent green vine (`#5a7a6a`)

## [1.3.0] - 2026-02-07

### Added

- **8 Factory presets** initialized on startup via `initializeFactoryPresets()`:
  - Gentle Glue - subtle bus compression with soft knee
  - Vocal Smooth - medium vocal compression with auto-gain
  - Drum Punch - punchy drums with fast release
  - Bass Control - tight bass control with moderate ratio
  - Mastering Touch - light mastering-style compression
  - Aggressive Smash - heavy limiting-style compression
  - Natural Dynamics - transparent compression for natural sources
  - Parallel Crush - heavy compression for parallel processing (no auto-gain, +12 dB output)

### Technical Details

- Factory presets written to `~/Library/O-Comp/Presets/Factory/` as JSON files
- All presets use auto-gain except Parallel Crush (designed for parallel mix blending)
- Preset values stored as normalized (0.0-1.0) per APVTS convention

## [1.2.0] - 2026-01-24

### Changed

- **Renamed plugin** from "OuariconComp" to "O-Comp"
  - Short name "O-Comp" now appears in DAW, file system, and plugin identifiers
  - Full name "Ouaricon Compressor" remains in the UI header
  - Source folder renamed from `plugins/OuariconComp/` to `plugins/O-Comp/`
  - Preset folder changed from `~/Library/OuariconComp/Presets/` to `~/Library/O-Comp/Presets/`

### Migration Notes

- Existing presets need to be moved manually from `~/Library/OuariconComp/Presets/` to `~/Library/O-Comp/Presets/`
- DAW sessions using "OuariconComp" will need to re-add the plugin as "O-Comp"

## [1.1.1] - 2026-01-12

### Added

- **Preset dropdown menu**: Click on preset name to show dropdown list of all available presets
- Factory presets appear in dropdown with visual highlight for current preset
- Dropdown closes automatically when clicking outside or selecting a preset

## [1.1.0] - 2026-01-12

### Added

- **Preset Manager integration**: Full preset save/load functionality using the Ouaricon preset module
  - Previous/Next navigation buttons for browsing presets
  - Save button opens native file dialog to save user presets
  - Load button opens native file dialog to import presets
  - Current preset name displayed in header bar

- **8 Factory presets** covering common compression use cases:
  - Gentle Glue - subtle bus compression with soft knee
  - Vocal Smooth - medium vocal compression with auto-gain
  - Drum Punch - punchy drums with fast release
  - Bass Control - tight bass control with moderate ratio
  - Mastering Touch - light mastering-style compression
  - Aggressive Smash - heavy limiting-style compression
  - Natural Dynamics - transparent compression for natural sources
  - Parallel Crush - heavy compression for parallel processing

### Changed

- **UI layout updated**: Title shifted left, preset bar positioned alongside to the right
- Header row now uses flexbox for proper alignment between title and preset controls

### Technical Details

- Integrated `OuariconPresetManager` module for preset persistence
- Added 10 native WebView functions for preset operations
- Updated `parentHierarchyChanged()` pattern for safe WebView navigation
- Presets stored in `~/Library/OuariconComp/Presets/` (Factory and User subdirectories)
- State information now includes current preset name for session recall

## [1.0.2] - 2026-01-11

### Changed

- Default ratio changed from 4:1 to 2:1 for gentler compression out of the box
- Double-click on any knob now resets to its correct default value (not just 50%)

## [1.0.1] - 2026-01-11

### Fixed

- **Attack, Release, Output knobs not responding**: Fixed JavaScript ID mapping in WebView UI. The `updateKnob` function was incorrectly converting parameter IDs (e.g., `attack_time` → `attack-time-indicator`) when the actual element IDs used a different pattern (`attack-indicator`). Added explicit parameter-to-element ID mapping.

- **Envelope and Gain Reduction display showing fake animation**: Replaced placeholder animation (using `Math.sin()` and `Date.now()`) with real-time metering data from the DSP. The envelope display now shows actual signal envelope history as a scrolling waveform, and gain reduction is displayed as a histogram with current GR value.

- **Input/Output meters showing random animation**: Replaced `Math.random()` placeholder animation with actual input and output level monitoring. Added atomic metering variables to the processor, timer-based polling in the editor, and JavaScript-C++ bridge via `evaluateJavascript`.

### Technical Details

- Added atomic metering variables to `PluginProcessor`: `inputLevelDB`, `outputLevelDB`, `currentGainReductionDB`, `currentEnvelopeDB`
- Added 30Hz timer in `PluginEditor` to push meter data to WebView
- Added `updateMeters()` JavaScript function callable from C++
- Added rolling history buffers (300 samples) for envelope and GR visualization

## [1.0.0] - 2026-01-11

### Added

- Initial release
- WebView UI with Ouaricon Naturalist aesthetic
- Parameters: Threshold, Ratio, Attack, Release, Knee, Output Gain, Auto-Gain
- Soft-knee compression algorithm with accurate envelope following
- Transfer curve visualization
- Stereo-linked detection
