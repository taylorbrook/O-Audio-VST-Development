# O-Bowed Changelog

All notable changes to O-Bowed will be documented in this file.

## [1.11.2] - 2026-12-22

**The tail length told to the host is now at most 30 s.** The sound is bit-identical to 1.11.1, and no parameter, range, state or preset value changes.

### Changed

- **Reported tail length capped at 30 s.** With Infinite Sustain near 1 it reached about four minutes, which a host that renders the whole tail would add to a bounce or freeze. Notes still ring as long as before, so a bounce at those settings can end before the note has died away. Values below 30 s are unchanged (13 s at the defaults).

### Testing

- `tests/voice-gate`: the tail checks now require at most 30 s, exactly 30 s at Infinite Sustain 1, and the uncapped value at 0.5.
- 10 factory presets and the default, 7 notes each: byte-identical to 1.11.1.

## [1.11.1] - 2026-12-22

**Factory presets on disk are brought up to date, hosts get a real tail length, and the Sub-Harmonics help says what the control does.** The sound engine is unchanged: renders are bit-identical to 1.11.0. No parameter, range or state change.

### Fixed

- **Factory presets are refreshed when the plugin version changes.** Every install kept the presets of its first launch. An old install can hold other values, for example Sub-Harmonics 0.8 instead of 0.35 in Impossible Strings, so those presets sound different after this update. Only the ten factory files are rewritten: user presets and any other file in the folder are left alone, including factory presets that are no longer shipped. Edits made directly to a factory preset file are lost.
- **The host is told how long notes ring** (it was told 0 s, so a bounce or freeze could cut the end). The value follows Infinite Sustain, Brightness and the sympathetic strings, and is the time a low E1 takes to fall by 60 dB: 13 s at the defaults, up to 8 s more with sympathetic strings, about four minutes at Infinite Sustain 1. Higher notes end sooner; notes below E1 can ring longer.
- **Sub-Harmonics help text** (English, French, Chinese): it adds the octave below the note. It no longer promises lower octaves or a folding pitch.

### Testing

- `tests/voice-gate` extended with the tail length (measured at 44.1 to 192 kHz, from E1 up, across bow, Brightness, Infinite Sustain and string settings) and the preset refresh, in a temporary home folder. 1.11.0 fails 31 checks, 1.11.1 passes all 73.
- 10 factory presets and the default, 7 notes each: byte-identical to 1.11.0.

## [1.11.0] - 2026-12-22

**Sympathetic strings ring, Width works without them, and Sub-Harmonics adds a real octave below the note. Existing sounds change:** all presets and the default become slightly stereo (their mono sum is unchanged), and Sarangi, Nyckelharpa and Impossible Strings also change in tone. No parameter, range or preset value changes.

### Changed

- **Sympathetic strings now ring at their own pitch.** The filter in each string's loop used to remove everything above about 38 Hz, which left a low rumble. Decay now sets the ring time: 0.5 s to 8 s (2 s in the middle) for strings up to a few hundred Hz; from about 800 Hz up they ring for up to about 1 s. While a note is held, Sarangi is 1.9 to 3.1 dB louder and Nyckelharpa 2.3 to 4.0 dB. Strings keep ringing until another note needs them, fade for 5 ms when taken over, and glide with pitch bends.
- **Width is audible with the sympathetic strings off.** The body's resonances now differ between left and right: 8 to 35 dB below the centre at the factory settings, depending on preset and note. At Width 0 the plugin is mono, as before. The mono sum is the same at every Width. With Body Amount at 0 there is no side signal.
- **Sub-Harmonics adds the octave below** (f0/2, with weaker content at 3/2 f0). It used to add nothing below the note and raise the level by up to 10 dB; at 100 % the level now rises by at most 4.5 dB. In Impossible Strings (35 %) the lower octave sits about 6 dB below the fundamental and the level moves by -0.5 to +0.2 dB.

### Testing

- `tests/voice-gate` extended: tuning, ring time and gain of the strings, stability under full-scale square, noise and DC input with settings jumping every 64 samples, take-over clicks, Width, f0/2, and every tone control at its extreme with a five-note chord, at 44.1 to 192 kHz. The 1.10.7 source fails 21 checks, 1.11.0 passes all.
- 10 factory presets and the default, 7 notes each: the mono sum of the eight presets (default included) without sympathetic strings or sub-harmonics is unchanged (differences below -140 dBFS).

## [1.10.7] - 2026-12-22

**Notes no longer drop out after eight, and a held note comes back after Expression reaches 0.** Held notes of every factory preset render bit-identical to 1.10.6. No parameter, preset or state change.

### Fixed

- **Notes were silently dropped once eight voices were busy, even when the earlier notes were released.** Voice stealing was never enabled, and a released low note could hold its voice for more than 13 s. A new note now takes over a voice (released notes first, then the oldest; the lowest and highest held notes are protected). The old note fades out over 4 ms while the new one starts on time.
- **Released voices are handed back sooner**, once the string has fallen to about -90 dBFS, with a 20 ms fade: G2 after 3.3 s (was over 13 s), A3 after 1.6 s (was 6.1 s), E5 after 0.7 s (was 2.0 s). The residual bow noise after a release (about -76 dBFS in Breath of Strings and Impossible Strings) ends with it.
- **A held note stayed silent after CC11 (Expression) reached 0**, until it was replayed. It now returns when Expression rises. Fixed in the shared bow-friction module 1.0.1.
- **Memory allocation on the audio thread**: on every 2x sample while Brightness moved, on every new note, and on the first use of each voice. All removed. The new voice stealing does not allocate either.

### Testing

- New `tests/voice-gate` (`O-Bowed-voice-gate`): 1.10.6 fails 14 checks, 1.10.7 passes all. A detached 15-note scale sounds all 15 notes at 44.1, 48 and 192 kHz (1.10.6: 8). The steal causes no step larger than the held note's own (a build without the fade: 2.6 times). MIDI handling and steal choice match stock JUCE on 5 x 6000 blocks of random MIDI.
- `voice-gate --dump` and `compare_dumps.py`: 10 factory presets and the default, 7 notes each, bit-identical while held; the release differs only below -76 dBFS (above 20 Hz).
- Canonical render unchanged (`b7b1740f…`); `--oversize-block` still passes.

## [1.10.6] - 2026-12-11

**New A4 REF dial. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- The tuning overlay's A4 REF knob is now the suite's fluted dial, drawn by the shared tuning panel (scala-tuning-engine 3.4.0): fluted rim, smooth cap, brown ink index line and a printed 7-dot scale with larger dots at 400 Hz, 440 Hz and 480 Hz. It replaces the plain parchment knob and its indicator bar.
- Only the index turns, now about the knob centre (the old bar pivoted 3 px above it). Size, position, caption, readout and drag are unchanged.

### Testing

- Gate counts equal 1.10.5: check-ui-labels 172 PASS, ui_tip_render_check 681 PASS; check-i18n --strict-v2 passes.
- Renders at the editor frame (900 x 600), 1x and 4x, in en / fr / zh-Hans, in 18 views that show the knob (every gate state and each visualization mode): every box outside the knob moves 0 px; the closest dot sits 9.5 px from the A4 REF caption below it. 1x en and zh-Hans state 7 differ by 10 / 30 px at 1/255 in the tab row, far from the dial; the old-vs-old control shows the same 1/255 flicker there (10 px), so it is render noise, not this change. 0 px movement everywhere.
- Drag gives the same values and master-tune calls as 1.10.5; host values 400 / 420 / 480 Hz put the index at -135 / -67.5 / +135 deg. Double-click, Alt-click and the wheel still do nothing on this knob.

## [1.10.5] - 2026-12-11

**New dials. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- All 28 dials are now the suite's fluted dial from the shared fluted-dial module 1.2.0: fluted rim, smooth cap, ink index line, printed dot scale with larger dots at minimum, centre and maximum. The rim and cap stay still; only the index turns. It replaces the arc knob (track, green value arc, centre disc and indicator line).
- The dials draw at 47 px at the same centres inside the unchanged 55 px click areas, and the humanize and footer dials at 28 px inside their unchanged 30 px click areas, so the printed scales clear the readouts, captions and footer rule around them.
- The index now sweeps the printed scale from 7:30 to 4:30, -135 to +135 degrees, so the gap is at the bottom (the old arc's gap was at 3 o'clock). Values and drag behaviour are unchanged.
- The four humanize Rate dials leave out the top dot of their scale: the Amt readout sits directly above each of them.
- There is no hover lift; the printed scale never moves. Captions, readouts and click areas do not move.

### Testing

- check-ui-labels 172 PASS and ui_tip_render_check (681 PASS, ALL CHECKS PASSED; its module-ran witness now counts the fluted dials), both unchanged from 1.10.4; check-i18n --strict-v2 passes.
- Renders at the editor frame (900 x 600), 1x and 4x, in en / fr / zh-Hans, at rest, with the sympathetic strings on, and in all 3 gate states, each at both ends of both side panels' scroll areas: every box outside the dials moves 0 px; the closest dot sits 1.1 px from the Speed column caption above it (humanize Speed range dial, top dot); the main dials keep 1.5 px and the footer dials 1.6 px.
- Drag, double-click value entry and Alt-click on Bow Pressure, Speed Rate and Output give the same values as 1.10.4; host values put the index at -135 / -67.5 / +135 deg for 0 / 0.25 / 1; no dot moves on hover or press.

## [1.10.4] - 2026-11-25

Real-time safety: oversized host blocks. No parameter, preset, state or UI change; blocks within the prepared size render exactly as before.

### Fixed

- **Crash on host blocks larger than the prepared size.** Each voice's 2x oversampler and its mono `voiceBuffer` are sized to `prepareToPlay`'s `samplesPerBlock`, and the MPE synthesiser splits a block only at MIDI events — so a host block longer than that (offline bounce, some hosts' first block) ran past the oversampler's stage buffers (a `jassert` in Debug, a heap overrun in Release). `processBlock` now renders in chunks no longer than the prepared block: synthesiser, body / sympathetic / DC / width / output gain / clip on a non-allocating view of each chunk. MIDI is passed whole — `MPESynthesiserBase::renderNextBlock` dispatches only the events inside the rendered range. Port of the O-Contrabass 1.12.3 fix.

### Testing

- Render harness `--oversize-block` gate (new): prepared at 256, 1x1024 host blocks == 4x256 bit-exact, peak 0.144, all finite; control (prepared and fed at 1024) differs by 2.2e-3, so the comparison sees block structure. The v1.10.3 source exits 139 (segfault) on the same gate.
- Canonical render bit-identical before and after the fix (sha256 `b7b1740f…`). The checked-in `golden/canonical-preset.wav.sha256` predates v1.10.1's −6 dB output default and was already stale; left unchanged.

## [1.10.3] - 2026-10-26

Locale-independent visualization data (ui-hardening-phase0). No DSP, parameter, preset or state change; no visual change.

### Fixed

- **Visualization on comma-decimal systems.** `getVisualizationState` built its JSON with `String::formatted("%.4f")`, which follows the host's C locale: on a French-region system it wrote `"bowSpeed":0,5000`, the page's `JSON.parse` threw, and the bow / body visualization stopped following the parameters. Numbers are now always written with a `.`.

## [1.10.2] - 2026-10-19

### Fixed

- **Clicking another dial now applies a typed value.** With a value-entry field open, pressing on a different dial left the field open and its readout frozen. The press now applies the typed value and closes the field before the new drag starts.

## [1.10.1] - 2026-10-19

### Changed
- **Output level now starts at −6 dB** on new instances and is the last stage of the chain (ahead of the ±2.0 safety clip only). Factory presets no longer set it, and loading a preset leaves it where you put it. Saved sessions recall their stored level unchanged.
- **Output level changes are now smoothed** — a ~20 ms linear ramp replaces the per-block gain step, so moving or automating Output no longer zippers.
- **Double-click a dial to type a value** — Enter or click away applies, Esc cancels. Double-click works on the knob or its readout; `-inf` / `off` go to the bottom of the range. **Alt/Option-click resets** a control to its default (this was double-click).

### Notes
- Preset loads keep the level through the shared preset manager's migration hook: the incoming `outputLevel` key is pinned to the live value before the manager's reset-to-defaults pass. User presets saved by the shared manager still carry the key; it is ignored on load.

## [1.10.0] - 2026-09-27

The UI pass from design review 260924-nho: AA text colours from `ouaricon-naturalist-001` (R4), the template's 9px floor, and the bundled EB Garamond face (R5). It is MINOR because the change is visible. No parameter, range, type or state format changed, and no DSP or processor file was touched. The only C++ change is four `getResource()` branches for the font files. The knob interaction JS is untouched, so R7 (keyboard/ARIA knobs from O-ReverseDelay) stays open for this plugin.

### Changed
- **Text colours are AA** (tokens in `:root`):
  - **Section, settings, Impossible and humanize-column captions:** `--brown-text-lighter` moves `#8B7B6F → #715D45`, the template's walnut that is safe on either paper tone. It read 3.32 on the paper and 3.10 on the right panel's real ground, where the section boxes sit over the botanical plate. It now reads 5.11 / 5.38.
  - **Active viz tab:** new `--green-text` `#476733` (4.53 on `--bg-paper-dark`, was 4.26). `--green-dark` stays for fills and borders.
  - **Hover-help On:** the fill is `--leaf-fill` `#4E6839`. Paper text on it reads 5.10, up from 3.06.
  - **"Ouaricon" in the header:** a solid `--brand-ink` `#C7B4A3` (4.69) replaces `opacity: 0.5` (3.21).
  - **Tuning panel,** page-local under `#tuning-container` because the shared `tuning-panel.css` has five consumers and stays byte-frozen. The values are O-MicrotonalSampler v1.28.0's. `--tuning-text-muted` `#8B7355 → #6A5641` (2.19–4.14 → 5.68 on paper). The Generate and Export HTML buttons move to white on `#4E6839` (6.24, was 1.43 / 2.10 on `#8BC34A`). The panel's load-error message moves to the same ink.
- **9px floor.** Knob captions, humanize column heads and the tuning Matrix and Rotation tables move from 8px to 9px.
  - **Humanize column heads are now sentence case.** The four columns are 39.75px wide with a 1px gap, and the uppercase heads never fitted them. "PRESSURE" and "POSITION" already ran together in English at 8px. At 9px French added "PRESSIONPOSITIONCOLOPH.". Sentence case fits every head in all three languages.
  - **The Impossible row's three controls are 72px wide** (were 62px). At 9px "Rev. Friction" is 68px and would have ellipsized under the 64px caption cap. The row is centred with about 250px of slack.
- **Bundled EB Garamond** from `modules/ui/eb-garamond`, by direct embed: 4 `SOURCES` lines, 4 `getResource()` branches, and `/css/eb-garamond.css` linked before `tuning-panel.css`. `--font-serif` replaces the three hand-written stacks. The bare `'Garamond'` entry is dropped so an Office-installed Windows Garamond cannot outrank the bundled face. Before, the page resolved to Georgia.
  - **Readouts go from 9px to 10px** (knob, humanize and footer). EB Garamond's x-height is smaller than Georgia's, so at one size the italic readouts drew about 22% narrower than at v1.9.4. The 12px min-height already holds the 10px line box, so no row grows.
  - **The preset ◀ ▶ go from 14px to 17px.** EB Garamond draws the triangles about 25% smaller. The 28×28 buttons are fixed, so nothing moves.
- **Canvases** (none of this is visible to measure-ui; the ratios are computed against the opaque `#F5E6D3` each canvas paints first):
  - **Face.** Every `ctx.font` uses the bundled face through `canvasFont()`. The two on-demand canvases repaint after `document.fonts.load("10px 'EB Garamond'")`. The bow-string canvas repaints every frame anyway.
  - **Sizes.** Tick labels go from 8px to 9px. Readouts and axis titles go from 10px to 11px, for the same x-height reason as the DOM readouts.
  - **Inks.** Tick labels and Bridge / Nut take `#715D45` (was `#8B7B6F`, 3.32).
  - **Material name** (Body Spectrum) is drawn in its curve's hue, darkened to 4.75: amber `#835F08`, wood `#526D3C`, metal `#396992`, glass `#656565`. As text, the curve colours read 2.73 / 3.06 / 3.66 / 1.36. The curves keep their colours.
  - **Schelleng legend.** P_min moves to `#586B47` (was `#8BA870`, 2.16). Both boundary names are now close sages, so the key moves into a solid and a dashed line sample in each boundary's own stroke, beside the Helmholtz swatch.

### Measured (v1.9.4 → v1.10.0, served page at the shipping 900×600 frame, en / fr / zh-Hans)

| Gate | Before | After |
|---|---|---|
| `measure-ui.js --contrast`, per language | 49 / 140 below AA (35%), 35 under 9px, min 2.10 | 0 / 140, 0 under 9px, min 4.51 |
| Real-ground pixel probe (text hidden, 2× capture, p5/p95 under each glyph band; 7 states × 3 languages) | 330 / 1611 below AA, min 1.43 | 9 / 1612, all clip artefacts (below); min 4.51 without them |
| `check-ui-labels.js` | ALL PASSED (172) | ALL PASSED (172) |
| `check-i18n.js`, `i18n-fr-lint.js`, `i18n-zh-lint.js` | pass | pass |
| `tests/ui_tip_render_check.js` | FAIL (stale anchor count, hidden anchor) | ALL CHECKS PASSED (680) |

- **The 9 probe residues are never painted.** In each of the three languages there are three: `#btn-generate` sits inside the collapsed generator section and below the overlay's clip edge, and interval row 8's degree and unit straddle the interval list's scroll edge (text 391–401, list clips at 397). Both are sampled over whatever is behind the clip. On their real grounds the new inks read 6.24 and 5.72–6.31.
- **`tests/ui_tip_render_check.js` was red since v1.9.3, and it is fixed here.** v1.9.3 (CR-03) bound a tip to `#tuning-system-select`, but the gate kept expecting 31 anchors and tried to hover the selector inside the closed tuning overlay (`page.hover: Element is not visible`). A clean v1.9.4 tree fails the same way, which is the negative control. The gate now expects 32 anchors. It opens the overlay for that anchor (the last binding, so it covers nothing still to be hovered) and closes it before the next language. Result: ALL CHECKS PASSED (680), and the Tuning System tip is byte-compared and rect-checked in en, fr and zh-Hans.
- **Not changed:** the shared `tuning-panel.js` polar canvas still draws its dots with `#8B7355`. That is module code with five consumers, and the dots are marks, not text.

## [1.9.4] - 2026-09-24

KBM reference note. PATCH. No parameter ID, range or type changed. The default
A4 render is still `c8aa14d6…` (byte-identical to v1.9.3).

### Fixed
- **A loaded `.kbm` played its reference note at the wrong pitch.** A `.kbm`
  names a reference note and that note's frequency. The common form is
  `60 @ 261.6256`, i.e. middle C. The shared engine's `loadKBMFile()` passed the
  frequency to `setMasterTune()`, which clamps to 400–480 Hz. v1.9.3 then read
  the clamped value back and stored it in `referencePitch` as A4. Loading that
  file set Ref Pitch to 400 Hz and played middle C at 400 Hz. Plain 12-TET notes
  and any notes the file leaves unmapped got A4 = 400.
  - **Root cause:** the engine uses one field for two things. It is A4 for
    12-TET and unmapped notes, and the reference-note frequency for mapped
    notes. The clamp makes any reference far from A4 impossible.
  - **Fix:** `loadKbmFile()` now derives A4 = f_ref · 2^((69 − refNote)/12)
    and writes it to `referencePitch` (60 @ 261.6256 → 440.0, 60 @ 256 →
    430.5, 69 @ 432 → 432). The engine stays at A4 = 440 and holds the
    reference note at its 12-TET frequency for that A4, through the new
    scala-tuning-engine 3.2.0 `setKbmReferenceFrequency()`. That call has no
    clamp. The voice's existing `referencePitch / 440` ratio then lands the
    reference note on the file's frequency. The Ref Pitch knob still moves the
    whole mapping, and 12-TET and unmapped notes agree with it. Session restore
    re-anchors the engine in the same way.
- **Save .kbm wrote 440 as the reference frequency** (the engine's held master
  tune), so loading and then saving a file lost its reference. The frequency
  line now carries what the reference note actually plays at the current Ref
  Pitch (`generateKbmFileContent()`).

### Notes
- Ref Pitch has a 0.1 Hz step. A derived A4 is stored to 0.1 Hz, so the
  reference note can land up to about 0.2 cents from the file (60 @ 256 plays
  255.977 Hz). A derived A4 outside 220–880 Hz is limited to that range.
- A session saved in v1.9.3 with a `.kbm` loaded restores the clamped Ref Pitch
  it stored. Reload the `.kbm` to re-derive A4.

### Testing
- Harness `--kbm` / `--kbm-roundtrip` / `--save-kbm`. Base-frequency checks
  (60 @ 261.6256, 69 @ 432, 60 @ 256, including a reopen) are exact at the
  reference note and at A4. Rendered f0: C4 261.72 Hz (identical to a plain
  12-TET C4 render), 60 @ 256 → 256.04 Hz after reopen, 69 @ 432 → 432.14 Hz.
  A saved .kbm carries `255.976832` for 60 @ 256.
- Canonical render sha256 `c8aa14d6…` unchanged.

## [1.9.3] - 2026-09-24

Tuning ownership: CR-03, CR-04, WR-07 and WR-10 from the v1.9.0 deep review
(`CODE_REVIEW.md`, 2026-09-23), resolved through `/improve-review`. PATCH. No
parameter ID, range or type changed. The session format only gains a
`CustomState` child; older sessions and presets load unchanged. The default A4
render is still `c8aa14d6…` (byte-identical to v1.9.1/v1.9.2). The four fixes
port the tested O-Contrabass design.

### Fixed

- **CR-03: tuning-panel scales are heard.** Loading a .scl, a library tuning, a
  generated scale, a temperament, or editing an interval showed the scale but
  every note played 12-TET. **Root cause:** `processBlock` called
  `tuningEngine.setMode()` from the `tuningSystem` parameter on every block.
  That parameter defaults to 12-TET, every factory preset stores 12-TET, and
  nothing in the UI could change it. **Fix:** `tuningSystem` owns the mode.
  Every panel action that loads a scale selects Scala through the host
  (`selectTuningSystem`); Equal 12-TET selects 12-TET. A **Tuning System**
  select (Scala / MTS-ESP (disabled, no client yet) / 12-TET) now sits at the
  top of the tuning overlay, with a tooltip in all three languages. Presets
  carry the choice: user presets store it with the scale, and factory presets
  select 12-TET but leave the loaded scale in the engine, so choosing Scala
  again brings it back.
- **CR-04: Ref Pitch works across its whole 220–880 Hz range, and the panel's
  reference knob sticks.** **Root cause:** the engine clamps A4 to 400–480 Hz,
  so the knob played A=400 at 220 and A=480 at 880. The tuning panel's own
  reference knob wrote the engine directly and `processBlock` overwrote it on
  the next block. Both threads also wrote a plain `double`. **Fix:** the voice
  applies `referencePitch / 440` as a ratio over an engine held at A4 = 440
  (exactly 1.0 at the default). The panel knob's `get/setMasterTune` read and
  write the `referencePitch` parameter, so there is one owner. A loaded .kbm's
  reference frequency moves into the parameter too, instead of stacking.
  Measured: 392 Hz → 392.10, 220 → 220.03, 880 (A3) → 440.14 (v1.9.2: 400, 400,
  480).
- **WR-07: no engine writes from the audio thread.** **Root cause:** the audio
  thread rebuilt the frequency table in `setMasterTune` and `setMode`, and took
  `intervalMutex`, while the editor rebuilt the same table and held the mutex
  copying vectors. **Fix:** `processBlock` no longer touches the engine. A
  `tuningSystem` change (including host automation on the audio thread) only
  triggers an `AsyncUpdater`, and `handleAsyncUpdate` applies the mode on the
  message thread. The audio thread only reads the atomic frequency table.
- **WR-10: the tuning is saved with the session and in user presets.**
  **Root cause:** the state held only the APVTS tree and the UI language.
  **Fix:** intervals, scale name, temperament, tonic, octave stretch and any
  loaded .kbm ride the preset manager's `customState`. **Also fixed:**
  `OuariconPresetManager::setStateFromXml` passes the whole element to
  `replaceState`, so the restored `<CustomState>` child stayed inside the live
  tree. The next save wrote the stale child first and the restore read it, so
  any tuning change made after one reopen was lost at the next.
  `setStateInformation` now strips it. Harness negative control: without the
  strip, save → reopen → change to 31-EDO → reopen plays 19-EDO; with it, 31-EDO.

### Testing

- Render harness gained `--edo N` (applies a scale through the panel's own path)
  and `--roundtrip-edo M` (save, reopen, apply M-EDO, save, reopen), and
  reports `tuningSystem`, `engineHz` and `expectedHz` in its JSON. Measured f0
  (autocorrelation, 1.5–3.5 s) is within +0.6 c of expected for Ref Pitch
  220/392/880, 19-EDO, 19-EDO at 392 Hz, and the 19→31-EDO double reopen.
- check-i18n, check-ui-labels (en/fr/zh-Hans geometry), fr-lint and zh-lint
  pass. auval SUCCEEDED.

## [1.9.2] - 2026-09-24

The upper register: CR-01 from the v1.9.0 deep review (`CODE_REVIEW.md`,
2026-09-23), resolved through `/improve-review`. PATCH. No parameter, range, type
or state format changed. Notes at or below C#5 (MIDI 73) render byte-identically
to v1.9.1. The default A4 render is still `c8aa14d6…`.

### Fixed

- **CR-01: the upper register plays its fundamental.** At the factory bow
  position (β 0.12, used by Violin, Erhu, Sarangi and Nyckelharpa) the string
  locked to H3 from about G5, to H2 at C6, and went silent from D6 up. Cello,
  Viola and Double Bass failed the same way a few semitones lower. **Root cause:**
  at a small β the bow–bridge segment is too short for this junction to hold
  Helmholtz motion. A 936-cell render grid (MIDI 60–96 × β × bow speed) put the
  silence edge at a bridge rail of about 10 samples, and found H2/H3 lock-in
  islands at β 0.10–0.22 through the upper register. β 0.30 spoke the
  fundamental on every note to C7. **Fix:** `WaveguideString` raises the split
  to a register floor, `β_eff = max(knob, floor(f0))`. The floor is 0 up to C#5
  and 0.30 (the Bow Position maximum) from D5. Between them it is interpolated
  over one semitone, so it steps past the lock-in islands instead of ramping
  through them. Physically, the bow keeps its distance from the bridge while the
  stopped string shortens, so β grows with pitch. The floor is in Hz, so it
  follows pitch bends and Note Expression, and doesn't depend on the sample rate.
  From D5 up the Bow Position knob (and MPE timbre) now only matters above 0.30.
  In practice it has no effect there.
- The review's fix item 1 ("subtract the extra sample per rail") was already
  disproven in v1.9.1 and was not applied. Item 2 (bridge rail from the
  post-compensation loop length) was already in place.

### Changed (flagged)

- **Impossible Strings, MIDI 74–86: +14 to +24 c sharp.** v1.9.1 was in tune at
  75–78 and near-silent (rms ≈ 0.0015) from 81. The string now speaks there, but
  its Reversed Friction (0.3) sharpens pitch as β grows. The pitch pull comes
  from Reversed Friction, not the floor: C4 at Bow Position max is +48 c in v1.9.1
  too. Logged in NOTES.md Known Issues.

### Testing

- New `tests/register_gate.py`: renders all 10 factory presets over MIDI 45–96.
  It requires the fundamental (rms ≥ 5e-3, harmonics within 30 dB sharing
  gcd 1, H1 within ±10 c) from MIDI 74 up, with Impossible Strings and Double
  Bass reported but not gated. **PASS** at 44.1, 48 and 96 kHz. v1.9.1 fails it
  (Violin H3 at 84, silent at 93; 55 non-ok cells).
- Render harness: new `--sample-rate <hz>` and repeatable `--param <id>=<norm>`
  flags. With neither set it is byte-identical to before.
- Byte identity below the threshold: 70/70 preset renders at MIDI 45–72 match
  v1.9.1. A pitch-wheel vibrato on MIDI 73 (±1 st, crossing the C#5→D5 step):
  no click (max |Δx| 0.0155 vs 0.0126 steady).
- `auval -v aumu OBwd OuDv` PASS (only the pre-existing Bow Position max-value
  warning); pluginval (strictness 5) SUCCESS.

## [1.9.1] - 2026-09-23

The pitch path: three findings from the v1.9.0 deep review (`CODE_REVIEW.md`,
2026-09-23), resolved through `/improve-review`. PATCH. No parameter, range, type
or state format changed. Pitch moves slightly at every note by design (WR-05), so
every render differs from v1.9.0 by a few cents.

### Fixed

- **CR-02: pitch bend no longer empties the string.** `notePitchbendChanged()`
  called `WaveguideString::trigger()`, which calls `reset()` and clears both rails,
  the bridge-filter state and the energy estimate, so every bend message restarted
  the note from silence. **Root cause:** `trigger()` did two jobs, starting a note
  and retuning a held one. **Fix:** a new `WaveguideString::setFrequency()` retunes
  the rails without resetting them. The voice glides to the bent frequency with a
  5 ms multiplicative `frequencySmoothed`, advanced per sample at 2×, so 14-bit bend
  streams don't step the Thiran delays. `trigger()` is now for note-on only.
  Measured with a 6 Hz, ±1 st pitch-wheel vibrato on A4: v1.9.0 dipped to **27 %**
  of the pre-bend RMS; v1.9.1 holds **100 %** and tracks the bend (±~80 c in 46 ms
  windows), returning to +0.4 c.
- **WR-01: Dorico microtonal offsets survive pitch bend.** `applyPendingTuning()`
  consumes the Note Expression slot (`exchange(0.0)`) in `noteStarted()`, and
  `notePitchbendChanged()` rebuilt the frequency through the same helper, found the
  slot empty and dropped the offset. **Fix:** `noteStarted()` stores the offset as
  `noteTuningRatio` over the tuning-engine base, and pitch bends compose
  `engine × ratio × bend`. Re-reading the engine on a bend keeps the previous
  MTS-ESP/Scala behaviour. `getBaseFrequencyFromTuning()` is now engine-only, and its
  comment claiming the drop was correct is gone. Measured: a +50 c NE note snapped
  to **+4.1 c** after a bend in v1.9.0 and holds **+50.4 c** in v1.9.1.
- **WR-05: bridge-filter delay compensated at f0.** `updateDelayLengths()`
  subtracted `sr / (2π·fc)`, roughly the one-pole's low-frequency delay, which
  over-compensated whenever the corner sat near f0. **Fix:** subtract the phase
  delay at the note, `atan2(p·sin ω, 1 − p·cos ω) / ω`. At the default Brightness
  8 kHz: A4 **+4.2 c → +0.3 c**, A3 **+2.6 c → +0.6 c**; at 3 kHz, A3
  **+3.7 c → +1.6 c**. This only runs when the frequency, bow position or
  brightness moves.

### Not applied (review claim rejected by measurement)

- The review's "+1 sample per rail from popping before pushing" (half of WR-05,
  and CR-01 fix item 1) is **wrong**. JUCE `DelayLine`'s read and write pointers
  advance in lockstep, so pop-then-push delays by exactly `setDelay`. It is a *bare*
  push with no pop that shifts the delay. Subtracting 1 per rail put A4 at
  **+17.6 c**; without it A4 is +0.3 c. Don't apply CR-01's item 1.

### Testing

- Render harness: new `--brightness <norm>`, `--ne-semis <st>` (seeds the NE
  pending slot) and `--bend-vibrato <sec>` flags. With none of them set, the
  harness is byte-identical to before: a v1.9.0 build still reproduces
  `golden/canonical-preset.wav.sha256`. That checksum stays as the **v1.9.0
  anchor**. It was deliberately not re-recorded, because WR-05 moves the default
  render. The v1.9.1 default render is `c8aa14d6…44079e8`.
- Before/after pairs came from a v1.9.0 harness built from `HEAD` sources.
- `auval -v aumu OBwd OuDv` PASS; pluginval (strictness 5) SUCCESS.
- **Found, not fixed (pre-existing):** at default bow settings the string doesn't
  speak at Brightness 300/1000 Hz (A3–A5), or at 3 kHz for A4/A5. This is the same
  in v1.9.0. See NOTES.md Known Issues.

## [1.9.0] - 2026-09-07

Simplified Chinese, at the same bar as English and French (wave 4f of the
zh-Hans rollout, task 260907-ja8). MINOR: 161 new table rows and a third member
of the interface-language selector. **No parameter, range, type, state format
or audio path was touched** — which is also why O-Bowed's long-standing
`Bow Position` auval WARNING (`retrievedValue = 1.000000 … Parameter did not
retain maximum value when set`, an artefact of a 0.02–0.30 declared range read
back through the AU's normalized 0–1 boundary) predates this release and is not
attributable to it.

### Added

- **Simplified Chinese on all 161 rows** — 48 tooltip titles, 31 tooltip
  bodies, 45 on-page captions and accessible names, and the 37 captions of the
  shared `scala-tuning-engine` tuning overlay. `简体中文` joins English and
  Français in the settings selector, and the choice is saved with the plugin
  exactly as the other two are.
- **A CJK font stack on every surface that can render a Han glyph.** The page's
  own stack gains `'PingFang SC', 'Microsoft YaHei'` before its trailing
  generic; the tuning overlay — 116 nodes that had been rendering through the
  shared module's `-apple-system` stack, which names no Chinese face — gains
  its own `#tuning-container .tuning-panel` rule; and the overlay's eleven
  buttons and two dropdowns, which as form controls inherit no font at all,
  gain a five-selector rule of their own.

### Quality level, stated plainly

Every Chinese row ships at `reviewed: 'bt'`: an **independent back-translation**
— the Chinese was sent to a separate agent that never saw the English, its
English return was read against the English source, and every drift was
adjudicated on whether a reader could confuse the string with another control
on the same page. One row was re-authored on that test and re-read by a second,
different model. `reviewed: 'native'` — a native Chinese speaker's reading —
remains open on all 161 rows and is a blocker for nothing.

The 37 shared-module captions are byte-identical copies of O-Bassoon's, which
had already been through the same pass; they are not re-authored here, so that
one surface reads the same on all five plugins that embed the module.

### Changed

- **Three hover-help clauses that were false before a byte of Chinese.**
  `tip.language` said the Tuning page stays English — true through v1.7.0,
  false since v1.8.0 localized all 37 of its captions, and shipped that way in
  French as well as English. The same body listed the selector's options as a
  fixed pair. `tip.settings` said the settings panel holds the interface
  language and nothing further — false since v1.7.0 put the hover-help switch
  inside it. All corrected in both languages, with the source comments that
  asserted them.
- **Geometry pinned for a third language.** Chinese line boxes run about 3px
  taller than the Latin ones at these sizes, so seventeen captions gained a
  `line-height` RATIO derived from this plugin's own measured English content
  box, per line and per size. The three width and height floors s71 landed on
  the tuning overlay were re-measured — all three moved when the overlay left
  the system UI face — and now read `.tonic-label` 42.06px,
  `.octave-stretch-label` 53.86px and `.interval-list-header` 22px.
  `check-ui-labels` reports no non-label element moving on the French **or**
  Chinese arm, in any of the four measured states.

### Fixed

- `tests/ui_tip_render_check.js` asserted a two-member language list and swept
  exactly two languages by name. It now derives the list from the table's own
  export, refuses rather than guessing if that list is empty or names only the
  source language, and sweeps and byte-compares **every** non-English language.

## [1.8.0] - 2026-09-06

The tuning overlay is localized — English and French (task 260906-s71). MINOR:
the shared `scala-tuning-engine` module moves to **v3.1.0** and brings 37 new
caption keys with it. No parameter, range, type or state format changed, and no
audio path was touched.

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
- **A French geometry regression on the tuning overlay, caught before it
  shipped.** `Intervals · notes: 11` wraps to two lines in this plugin's 122 px
  interval column; the French `Interv. · notes : 11` does not, so the header gave
  back a line and 53 elements below it rose 12 px. Floored with
  `min-height: 24px` on `.interval-list-header` at its own measured English box —
  in this plugin's own `#tuning-container`-scoped CSS, never in the shared
  `modules/tuning/scala-tuning-engine/snippets/tuning-panel.css`, which has five
  consumers.
- **`min-width` floors on `.tonic-label` (41.59 px) and `.octave-stretch-label`
  (51.84 px)**, each at its widest arm, because both share a flex row with a
  non-caption that absorbs the slack.

### Notes

- The 37 French strings are copied byte-for-byte from an already-reviewed table
  (O-Bells v4.2.0 by way of O-MicrotonalSampler) and ship `reviewed: true`.
- Simplified Chinese is **not** added here: this plugin declares `en, fr`, and
  `check-i18n` requires every key in every declared language and no others. The
  `zh-Hans` column arrives with the rest of this plugin's table in the Chinese
  rollout's wave 4f.
- `check-i18n` now scans the module file itself, reading every
  `${CMAKE_SOURCE_DIR}/modules/**.js` this plugin's `CMakeLists.txt` embeds.

## [1.7.1] - 2026-09-03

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


## [1.7.0] - 2026-09-03

A switch for the hover help. The tooltip layer this plugin already had could
not be turned off; twenty of the suite's forty-three plugins already carried
that switch and twenty-three did not. This closes one of the twenty-three.

### Added

- **A hover-help switch in the settings popover.** `#tips-toggle`, a second
  `.settings-row` under the language selector, on the newer `#tips-toggle` /
  `label.hoverHelp` convention rather than the older `#help-toggle` spelling.
  It gates the tooltip renderer's own `show()` — a delegated renderer has no
  bindings to unbind — and persists under the localStorage key
  `obow.tipsEnabled`.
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

- **The second row costs nothing.** With the popover forced open it occupies **y 42..109.19, 200 x 67.19 px — byte-identical in English and French** — inside a 900 x 600 frame. The switch face grows 42.00 -> 46.97 px for *Marche*, leftward into the panel's own slack; `check-ui-labels` [7] reports 0 non-label elements displaced.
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


## [1.6.2] - 2026-08-31

Defects found by reading the French against the code. Stage O of the repo-wide i18n rollout.
PATCH: two UI defects, no param IDs, ranges, defaults, presets or DSP changed — the render
harness renders the canonical preset bit-identical to the committed golden.

### Fixed

- **item 41 — the three visualisation canvases:** 17 English strings at 13 `ctx.fillText`
  sites (`index.html` v1.6.1:1468-1866 — *Bridge*, *Nut*, *Speed: 0.20 m/s*, *Pressure: 0.50 N*,
  *Position: 12%*, *Playing*, *Silent*, *Frequency*, *Membrane*/*Wood*/*Metal*/*Glass*,
  *Bow Position (β)*, *Bow Pressure (N)*, *P_max (raucous)*, *P_min (slip)*, *Helmholtz*)
  painted in English on the French page. They are now 17 `I18N` entries with an empty body
  (`canvas.*`, the O-Comp shape), read through `tr()` at paint time, so the French page
  paints *Chevalet*, *Sillet*, *Vitesse : 0.20 m/s* (the number keeps its point, as every
  readout on this page does — only the label and the unit are localized), *En jeu*, *Au repos*,
  *Fréquence*, *Bois*/*Métal*/*Verre*, *Position d’archet (β)*, *Pression d’archet (N)*,
  *P_max (rauque)*, *P_min (glissement)*. *Membrane* and *Helmholtz* (a name) stay. The
  spectrum and Schelleng canvases paint on demand, so a `MutationObserver` on `<html lang>`
  — the attribute the i18n canon writes on every switch — now redraws them; the bow-string
  canvas repaints every frame and follows by itself. Every French string was measured with
  `measureText` at its canvas font, in this page, against the space the English occupied
  (498 × 398 canvas): the widest are *Pression d’archet (N)* 93.69 px (English 77.65)
  rotated on a 338 px plot height, *P_min (glissement)* 78.71 px (50.32) in a 120 px legend
  slot, and *Chevalet* 34.40 px centred on the canvas edge (half-width 17.20 in 40). No
  abbreviation, no font change. A `fillText`-recording probe driven en → fr → en confirms
  every keyed string paints French under `fr` and English under `en`, and that no English
  literal from the list paints under `fr`.
- **item 42 — Sympathetic Decay at Count 0:** `updateSympVisibility()` (`index.html:1395`)
  hid `#sympAmount-ctrl` only, so Decay stayed on screen at Count 0 where the engine has zero
  strings and the knob does nothing. Both knobs now hide and show together; `tip.count` says
  "its Amount and Decay knobs are hidden" and `tip.decay` says the knob is only on screen while
  Count is above 0 (both French bodies follow and are `reviewed: false` again). Probed: at
  Count 0 both controls have a null `offsetParent` and a 0 × 0 rect; at Count 1 both are
  62 × 80.6. `tests/i18n-states.json` gains a state that drives Count to 0 through the stub,
  so `check-ui-labels` measures that state explicitly.

### Not changed

- The 19 unreviewed French entries (17 new, 2 rewritten) are the developer's worklist
  (`node scripts/check-i18n.js --plugin O-Bowed`).
- `tests/render-harness/CMakeLists.txt` still hardcodes `JucePlugin_VersionString="1.3.0"`;
  it names the harness binary, not the plugin, and has been stale since 1.4.0.

## [1.6.1] - 2026-08-31

French copy revised. Stage N of the repo-wide i18n rollout — Checkpoint 5 run as a QA
pass against a suite glossary and a lint, not as a re-translation. PATCH: copy and one
canon behaviour only. No param IDs, ranges, defaults, English copy, keys or DSP changed.

### Changed

- **24 French entries of 71 revised** against `scripts/i18n-fr-glossary.js` and
  `scripts/i18n-fr-lint.js` — 7 terminology, 8 typography, 8 grammar/agreement, 1 meaning.
  The lint went 27 findings → 0 (`--strict` exits 0). The visible ones:
  - **Matière → Matériau** on the Body section's caption and its tooltip title, the
    suite's settled word for what a resonator is made of.
  - **"la corde archetée" → "la corde frottée"**, and "une note archetée" → "une note
    jouée à l'archet": *archeté* is not a French word, while *cordes frottées* is the
    organology term for bowed strings.
  - **No-break spaces** before every `:` and `;` and between every number and its unit —
    *8 Hz*, *220,0 à 880,0 Hz*, *−60,0 à +12,0 dB*, and also *2,00 m/s* and *5,00 N*,
    which the lint's unit list does not yet carry.
  - **A dropped clause restored** in Sub-Harmonics: the French said "an octave lower and
    below" with nothing for *lower* to be lower than; it now says *une octave sous la note
    jouée*, which is what the English says.
  - Four calques and dangling referents rewritten — *Un peu redonne / beaucoup pousse*,
    *une houle lente*, *le bouton est incurvé*, *Elle change la part d'énergie*.
- **`<html lang>` now follows the language selector** (canon change, all plugins), so
  assistive technology reads the page in the language it is displayed in.
- **Two glossary terms kept against the lint, with a recorded reason** (`termNote`), and
  both alternatives measured rather than argued: **Fréq.** for the Humanize Rate knobs
  (`HumanizeEngine.h:83` maps them to a 0.15–8 Hz corner, so it really is a frequency, and
  they sit under a column captioned *Vitesse*), and **Tenue** for Infinite Sustain (this
  page carries no envelope, so the glossary's *Maintien* — which settles the ADSR sustain
  segment — names something that does not exist here).
- **A stale width number corrected in `js/i18n.js`'s header.** It still described
  `.knob-label` as a 62 px cap; `index.html:463` raised `max-width` to 64 px at v1.5.0.

### Not changed

- `reviewed: false` on all 71 entries. The flag means a native speaker has read the
  string; this pass was a second machine reading against a glossary, and the header
  records it instead.
- The 15 English strings the three visualisation canvases paint with `ctx.fillText`
  (*Bridge*, *Nut*, *Frequency*, *Playing*, *Silent*, *Helmholtz*, the four material
  names, …). They were reported at Stage K3 and named a Stage-M backlog; they are still
  hardcoded in `index.html` and have no French value to review.

## [1.6.0] - 2026-08-30

Hover-help, in both languages. Stage M batch M2 of the suite-wide i18n rollout.
MINOR — a user-visible feature arrives. No param IDs/ranges/defaults changed and no DSP:
the render harness renders the canonical preset bit-identical to the committed golden
before and after.

### Added

- **Hover-help on 30 controls, English and French.** Every one of the 28 parameters that
  has a control on the page, plus the gear and the language selector. Each entry is a
  TITLE and a body of at most three sentences ending in the range and unit. All French is
  a MACHINE DRAFT flagged `reviewed: false` — no native speaker has read it.
- **A tooltip renderer, because the table alone shows nothing.** Canon v2's `applyI18n()`
  writes `data-tip-title` and `data-tip` onto each bound anchor and stops there; the code
  that reads those attributes and paints a surface is per-plugin and did not exist here.
  Measured across all 22 bare plugins before this stage: `id="tooltip"` 0, `.tooltip {` 0,
  `closest("[data-tip]")` 0. Ported from O-simpleFM's delegated, cursor-following family
  (~80 lines) rather than O-Tapestop's measure-then-pin engine (~180), which exists to
  serve a flip-above/below design with an arrow this page does not have.
  - Delegated on `document`, not `querySelectorAll('[data-tip]')` at setup: no anchor
    carries `data-tip` until `applyI18n()` has run, so a setup-time query binds nothing.
  - Built with `createElement` + `textContent`, never `innerHTML` — localized copy must
    not reach a markup path.
  - Flip THEN clamp again, on both axes, 8 px margin. Measured over 60 hovers across both
    languages on this 900 x 600 frame: 20 tips placed left of the cursor, 30 above it.
  - **A last-input-device focus latch.** A mouse click on a `<button>` focuses it, so the
    reference implementation's unconditional `focusin` rule reopens the tip `pointerdown`
    just hid and parks it over whatever the click opened. `:focus-visible` is not the
    discriminator — Chromium reports it false for a programmatic `.focus()` after a click.
  - **A mid-drag guard.** A knob drag begins on `mousedown` and is tracked on `document`
    mousemove, so a drag crossing into a neighbouring cell would otherwise open that
    neighbour's tip mid-gesture. `pointerdown` alone cannot cover it: `pointerover`
    arrives after it.
  - Styled in this page's own vocabulary — `--brown-frame` on `--bg-paper` is `.preset-bar`
    inverted, with `.settings-popover`'s 6 px radius and 1 px border, and `--green-accent`
    on the title.
- **`tests/ui_tip_render_check.js`** — 457 assertions, the gate that can see a rendered
  tooltip, because no gate in this repo could. It drives the real page at the shipping
  900 x 600, hovers a DESCENDANT of every anchor in both languages, byte-compares the
  rendered title and body against the table, and measures all four edge clearances.
  **Measured, not asserted: with `setupTooltips()` disabled, `check-i18n` and
  `check-ui-labels` both print ALL CHECKS PASS while this gate fails 70.**
- **`.planning/params.tsv`** — the runtime parameter inventory, from a walk of
  `AudioProcessor::getParameters()` on a constructed processor. A regex over
  `createParameterLayout()` is not authoritative: eight of this plugin's parameters come
  from a factory lambda that CONCATENATES their IDs (`humanizeSpeed` + `Range`), which is
  exactly the case static parsing cannot see. The `ouaricon_add_param_dump()` call joins
  the render harness inside the existing `OUARICON_BUILD_TESTS` block rather than
  declaring a second `option()`.

### Changed

- `PluginProcessor.cpp` no longer includes `PluginEditor.h` at the top of the translation
  unit. The include moved behind `#if JUCE_WEB_BROWSER` directly above `createEditor()`,
  with a `GenericAudioProcessorEditor` fallback, so the param-dump console target — which
  builds this TU with `JUCE_WEB_BROWSER=0` and no editor sources — links. Under a normal
  build `JUCE_WEB_BROWSER=1` and behaviour is byte-identical to v1.5.0. The render harness
  also compiles with `JUCE_WEB_BROWSER=1` and is unaffected.

### Findings, recorded and deliberately NOT fixed

- **`tuningSystem` has no control anywhere in the WebView.** It is a real
  `AudioParameterChoice` with three options, it is automatable and host-reachable, and
  `PluginEditor.cpp:78` even builds a `WebComboBoxRelay` for it — but no `<select>` on the
  page is bound to it, the page's own `bindComboBox()` helper is never called, and the
  shared tuning panel does not carry one either. So 29 dumped parameters produce 28
  controls and 28 parameter tips. Adding a selector is a feature change with a geometry
  cost and a host-visible surface; authoring a body for it without a control would be an
  ORPHAN that `check-i18n` assertion 2 fails by design.
- **`tests/render-harness/CMakeLists.txt` still hardcodes `JucePlugin_VersionString="1.3.0"`
  and `JucePlugin_VersionCode=0x10300`**, three minors stale. Reported in Stage K and still
  a standing decision item; the harness is a console binary and nothing shipped reads it.
- **The Tuning page is English in both languages.** It is the shared
  `scala-tuning-engine` module consumed by reference, the same verdict Stage K recorded for
  O-Wind. `tip.language`'s body says so rather than overpromising.

## [1.5.0] - 2026-08-29

The page speaks French. Stage K batch K3 of the suite-wide i18n rollout, canon v2.
MINOR — no param IDs/ranges/defaults changed, and no DSP: the render harness renders
the canonical preset bit-identical to the committed golden before and after.

### Added

- **French UI, 41 keyed strings.** Every visible caption on the page is now owned by its
  element through `data-i18n` and rendered from `Resources/ui/js/i18n.js`: the six Bow
  knobs, the Humanize grid, the three visualisation tabs, the Impossible row, Body,
  String, Sympathetic, the footer, and the two header buttons. All French is a MACHINE
  DRAFT flagged `reviewed: false` — no native speaker has read it.
- **A language selector**, in a gear popover at the end of the preset bar, styled in this
  plugin's own header vocabulary (28 px, 4 px radius, the translucent border its two
  preset-nav siblings already use). The two options are ENDONYMS and are never translated.
- **The language persists with the session.** `uiLanguage` is a non-parameter property on
  the APVTS state tree — deliberately NOT an `AudioParameterChoice`, so it cannot appear
  in a DAW automation lane and no preset can change which language somebody reads their
  plugin in. It rides through `OuariconPresetManager::getStateAsXml()`'s `copyState()`,
  the idiom this processor already uses. Read back with `isVoid()`, because the XML
  round-trip rebuilds every property as a string `var`
  (`critical_valuetree_xml_roundtrip_loses_type`).
- **Accessible names for the three header controls.** The text is the text v1.4.1 carried
  in its native `title=` attributes, MOVED not rewritten. No hover-help prose is invented
  here; that is a later stage.

### Fixed

- **The page threw `SyntaxError: Unexpected token 'export'` on every load, in English, at
  rest, in the plugin as shipped.** `js/juce/index.js` is an ES module and was ALSO being
  loaded by a second, CLASSIC `<script src>` tag. The UI still worked — the module
  `<script>` below it imports the same file correctly — so nothing surfaced it until the
  repo-wide boot sweep counted O-Bowed as a failed boot. The redundant tag is deleted.
  `check_native_interop.js` stays a classic script, which is what it is.
- **`Rev. Friction` has been rendering with an ellipsis.** `.knob-label`'s `max-width` was
  62 px, the same number as `.knob-control`'s width, and that caption needs 63.0. A
  clipped caption pushes nothing, so no layout check could see it; the label gate's own
  per-string measurement is what named it. The cap is now 64 px, which touches no other
  caption — the widest French string on the page is `Colophane` at 52.70.

### Changed

- **Three geometry pins, so that no non-label element moves between the two languages.**
  Each was reverted alone and confirmed to re-break the gate; none is decoration.
  - `.humanize-grid` is `repeat(4, minmax(0, 1fr))` and `.humanize-col` is `width: 100%`.
    `repeat(4, 1fr)` means `minmax(auto, 1fr)`, so the four tracks were content-sized at
    38 / 44 / 41 / 38 and summed to 164 inside a 162 px box. `Pressure` -> `Pression`
    SHRINKS 1.69 px, which moved the column and everything in it.
  - `.preset-save-btn` is pinned to 54 px and `.tuning-btn` to 62 px, both the English box
    rounded up. `.preset-name-display` is `flex: 1`, so every pixel either button gained
    was taken from it and moved all four elements to its right.
- **English geometry moves once, for the gear.** The settings cluster costs
  `.preset-name-display` 36 px, so `#preset-next`, `#preset-save`, `#tuning-toggle` and
  the maker's name sit ~39 px further left than in v1.4.1. That is a markup change, not a
  language one.

### Known Limitations

- **The three visualisation canvases still draw ENGLISH.** ~15 prose strings are painted
  with `ctx.fillText` — `Bridge`, `Nut`, `Playing`/`Silent`, `Frequency`, `Membrane` /
  `Wood` / `Metal` / `Glass`, `Bow Position`, `Bow Pressure`, `P_max (raucous)`,
  `P_min (slip)`, `Helmholtz`, and the three `Speed:` / `Pressure:` / `Position:` readout
  prefixes. Canvas text is not a DOM node, so no scanner in this repo reports it and no
  geometry check can measure whether a longer French string would clip. Deliberately left
  English: canon v2 has no mechanism for it, and the obvious one (a `LABELS` key read
  through `trLabel()`) is rejected by `check-i18n` assertion 15 as a dead key.
- **The tuning panel is module-owned** (`modules/tuning/scala-tuning-engine`) and stays
  English. Localizing it is cross-plugin work and a local edit would be reverted by
  `/module-upgrade`.
- **All French is unreviewed.** `node scripts/check-i18n.js` prints the worklist.

## [1.4.1] - 2026-07-08

Resolves the three runtime-affecting Info findings from the v1.3.0 review (`CODE_REVIEW.md`).
PATCH — no param IDs/ranges/defaults/state format changed.

### Fixed

- **IN-06 — BodyResonator biquad bank now NaN-guarded.** A transient non-finite sample reaching the
  8-mode parallel bank would latch every biquad state to NaN permanently (sticky silence,
  `pattern_biquad_nan_guard_sticky_silence`). `processStereo` now checks the accumulated resonance
  with `std::isfinite`, and on failure `reset()`s the bank and drops the sample. Complements the
  v1.4.0 WR-01 source reset on the voice path.
- **IN-07 — Humanize drift rate now uses the actual block size.** `HumanizeEngine` derived its
  update rate (`sampleRate / blockSize`) from the *max* block size in `prepare()`, so under smaller
  host buffers (e.g. 64 vs a 512 max) the random walk advanced faster than its labeled 0.15–8 Hz
  (~8× at that ratio). `update()` now takes the real `numSamples` and computes the rate per callback.
- **IN-09 — Master-path state cleared on (re-)prepare.** `dcBlockX/Y` persisted across
  `prepareToPlay` calls (and `releaseResources` is a no-op), leaking a startup transient on
  sample-rate changes. `prepareToPlay` now zeroes the DC-blocker state and resets the body /
  sympathetic engines.

### Build

- **CMake `VERSION` keyword corrected.** `juce_add_plugin` was given `PLUGIN_VERSION "1.4.1"`, which
  JUCE does not recognize — the keyword was silently ignored and every bundle shipped
  `CFBundleShortVersionString`/`CFBundleVersion` `1.0.0` instead of `1.4.1`. Renamed to the correct
  `VERSION "1.4.1"` so the built VST3/AU bundles now report `1.4.1`. Build metadata only; no code,
  param, or state change.

### Known Limitations

- Remaining Info findings IN-02, IN-04, IN-05, IN-08, IN-10, IN-11, IN-12, IN-13 (dead code, comment
  fix, dead UI/native-fn cruft, unconditional viz poll) remain deferred — cosmetic / non-behavioral.
  See NOTES.md Known Issues.

## [1.4.0] - 2026-07-08

Resolves the Critical + Warning findings from the v1.3.0 deep code review (`CODE_REVIEW.md`).
MINOR bump: `bowHairStiffness` becomes an audible control (new behavior), backward compatible
(no param IDs/ranges/state format changed; presets load unchanged).

### Added

- **`bowHairStiffness` now does something (WR-02 + CR-04).** The elasto-plastic bristle friction
  model was fully wired but never evaluated, and `bristleBlend` (= `bowHairStiffness`) was never
  read — the knob was doubly dead (no UI binding *and* no DSP effect). The render loop now blends
  the Hyperbolic (Core) and elasto-plastic (bristle) reflection coefficients:
  `rho = (1-blend)*core + blend*bristle`, with the bristle model receiving the sample period `dt`
  it needs. The bristle displacement state `z` is reset on every note-on and `R_s` is floored
  away from zero (IN-03, required companions so activating the path can't emit NaN).
  **The default was changed 0.5 → 0.0** so new instances and factory presets (which don't set
  this param) keep the pre-v1.4.0 timbre (pure Core friction); the bristle character is now an
  additive enhancement as the knob is raised. (Note: sessions saved under ≤1.3.0 that stored the
  old 0.5 default will now play with 50% bristle — unavoidable when activating a previously-inert
  parameter.)
- **Four previously-uncontrollable parameters are now bound to their UI knobs (CR-04):**
  `sympatheticDecay`, `bodyAmount`, `stringGauge`, `bowHairStiffness`. They had real
  `NormalisableRange`s and (three of them) drove DSP, but the editor created no
  `WebSliderRelay`/`WebSliderParameterAttachment` and the JS `PARAMS` table omitted them, so the
  knobs rendered frozen. Added relays, attachments, `withOptionsFrom`, and `PARAMS` entries.
- **Tuning panel is fully functional (CR-03).** Registered the eight native functions the shared
  `tuning-panel.js` calls that O-Bowed's editor was missing: `getEmbeddedTuningList`,
  `loadEmbeddedTuning`, `generateHarmonicSeries`, `generateRank2`, `applyGeneratedScale`,
  `saveScalaFile`, `saveKBMFile`, and `exportTuningHTML` (the last renamed from the drifted
  `getTuningHTML`). Previously the factory-tuning library was empty, every generator was dead
  (all funnel through the missing `applyGeneratedScale`), and Save .scl / .kbm / Export HTML did
  nothing — all failures swallowed by the panel's try/catch. `loadEmbeddedTuning` appends the
  tuning period before `setCustomIntervals` (guards `pattern_embedded_tuning_period_dropped`).
- **Skew-correct knob readouts + double-click reset (WR-07).** Added a `getParameterDefaults`
  native function; the UI now reads displayed values from `SliderState.getScaledValue()` (honors
  the real C++ `NormalisableRange` incl. skew) and resets to the true normalized default. The old
  hardcoded linear map read skewed params wrong — `brightness` ~8× off at mid-travel,
  `bowSpeed`/`bowPressure`/`stringGauge` ~2× off — and reset landed off-default.

### Fixed

- **No audio-thread heap allocation on bridge loss-filter updates (CR-01).** `updateBridgeFilterCoeffs`
  constructed a temporary `Coefficients<float>` (heap-allocating its internal array, then copy-
  assigning it — a second alloc + free) on **every note-on** and on **every Brightness / Infinite-
  Sustain** change. Now the coefficient storage is seeded once in `prepare()` and the update assigns
  a stack `std::array` in place, reusing the storage (verified against JUCE `assignImpl`:
  `clearQuick` + `ensureStorageAllocated(>=8)` → no realloc). Root cause: fresh `Coefficients`
  object instead of writing into the pre-allocated storage.
- **No audio-thread heap allocation on body Material/Size automation (CR-02).** `BodyResonator::
  updateCoefficients` rebuilt 8 `Coefficients::makePeakFilter` reference-counted objects (8 `new`
  + up to 16 `delete`) inside `processBlock` on any live Material/Size move. Now one shared
  coefficient object per mode is pre-allocated in `prepare()` and mutated in place from
  `ArrayCoefficients::makePeakFilter` (a stack `std::array`); JUCE only reallocs filter state on an
  order *change*, which no longer happens. (`pattern_arraycoefficients_rt_safe_iir`, same class as
  the O-Formant EQ regression.)
- **FileChooser completions no longer use-after-free on editor teardown (CR-05).** All six
  `launchAsync` completions (`savePresetWithDialog`, `loadScalaFile`, `loadKBMFile`, and the new
  `saveScalaFile`/`saveKBMFile`/`exportTuningHTML`) captured `this` + the WebView `complete`
  callback with no liveness guard. Closing the plugin window while a native dialog was open would
  run the lambda after `~OBowedAudioProcessorEditor`, touching a destroyed WebView-owned
  `complete` → host crash. Now each captures a `Component::SafePointer` and bails with a bare
  `return` on the null path (does NOT call `complete()` — that is itself a UAF, per the
  O-MicrotonalSampler W12 fix).
- **A single non-finite excitation no longer silences a note mid-sustain (WR-01).** The `std::min`
  rho clamps don't filter NaN (`min(NaN,x)==NaN`) and `tanh` preserves it, so one bad sample would
  poison the delay line and drive `energyEstimate` to NaN → `clearCurrentNote()`. Added an
  `std::isfinite` guard at the write boundary that resets the *source* (waveguide + both friction
  models), not just the sample.
- **Sympathetic "Decay" knob now actually controls ring time (WR-05).** `lossCoeff` was used as the
  pole of a one-pole lowpass (DC gain = 1) instead of a sub-unity loop gain, so the fundamental rang
  ~forever regardless of the knob and any loop DC never drained. Split into a fixed-pole damping
  lowpass (tone) plus an explicit sub-unity feedback `decayGain` (0.990–0.9995) derived from the
  Decay param — guarantees exponential decay and drains DC.
- **No zipper on continuous MPE-timbre / Brightness moves (WR-04).** `bowPosition` (driven by CC74)
  and `brightness` were pushed to the waveguide once per block, stepping the fractional delay
  lengths and one-pole corner at block boundaries. Both are now advanced per sample via
  `SmoothedValue` (15 ms), primed to the actual value on note-on so the attack doesn't sweep.
- **Belt-and-suspenders denormal protection on the voice render path (WR-03).** Added
  `ScopedNoDenormals` to `renderNextBlock` (the bridge loss-filter's ~15 s tail decays through the
  denormal range; the processor's master guard covers the plugin but the voice runs unprotected in
  the render harness).

### Changed

- **`processBlock` reads parameters via cached atomic pointers (WR-06).** Replaced ~25 per-callback
  `getRawParameterValue("id")->load()` string-keyed map lookups with `std::atomic<float>*` members
  resolved once in `prepareToPlay`. Also removed 8 dead reads (bowSpeed/bowPressure/bowPosition/
  rosin/brightness/infiniteSustain/stringGauge/bowHairStiffness were read on the processor thread
  but only ever used inside the voice).

### Known Limitations

- Info-level findings IN-02, IN-04, IN-05, IN-06, IN-07, IN-08, IN-09, IN-10, IN-11, IN-12, IN-13
  were out of scope for this pass (Critical + Warning only). IN-01 and IN-03 were resolved as
  required companions to WR-02. Notably IN-06 (BodyResonator biquad NaN guard) complements WR-01
  and remains a recommended follow-up. The per-voice `updateParametersFromAPVTS` still uses string
  lookups (WR-06 only covered the processor as flagged).

## [1.3.0] - 2026-04-26

### Added

- **adds VST3 Note Expression microtonal support for Dorico.** O-Bowed responds to Dorico's per-note tuning messages (`kTuningTypeID` Note Expression events), enabling microtonal playback of quarter-tones and arbitrary tuning deltas authored in Dorico's tonality system. End users must set Microtonality to "VST3 Note Expression" on the assigned expression map (see O-Lyrica 2.3.0 for procedure).
- **Shared `note-expression` module adoption.** O-Bowed consumes the Ouaricon module at `modules/tuning/note-expression` (v1.0.0), same shape as O-Lyrica v2.3.0 / O-Bells v4.1.0 / O-Prism v1.17.0 / O-Wind v1.16.0 / O-IntonationPad v2.8.0 / O-Reed v1.1.0.

### Technical Notes

- **Second MPE consumer of the shared note-expression module.** `BowedStringVoice` extends `juce::MPESynthesiserVoice` (via `BowedMPESynthesiser`) and reads MIDI pitch via `getCurrentlyPlayingNote().initialNote` from `noteStarted()` and `notePitchbendChanged()` (no parameter form). Pattern 1 (`noteId` correlation in the shared module's `updatePendingFromEvents`) holds regardless of MPE channel — same as O-Reed v1.1.0.
- **Helper-based composition (single source of truth).** `applyPendingTuning` is invoked INSIDE `getBaseFrequencyFromTuning(midiNote)` so BOTH call sites — `noteStarted()` (line 32) and `notePitchbendChanged()` (line 71) — inherit the NE delta with one insertion. `exchange(0.0)` consume semantics correct for one-NE-per-noteOn delivery: first call (in `noteStarted`) consumes the slot; the `notePitchbendChanged` call during a held note returns base unchanged (NE applies once per noteStarted; MPE pitch-bend updates per-block on top).
- **Composition order:** tuning engine → NE delta → MPE pitch-bend → `waveguideString.trigger(currentFrequency)` (waveguide string period sized to the final tuned frequency on sample 0; Pattern 2 satisfied — first sample at tuned pitch, no attack zipper).
- **Files modified:** `Source/PluginProcessor.{h,cpp}`, `Source/BowedStringVoice.{h,cpp}`, `CMakeLists.txt` (added `PLUGIN_VERSION "1.3.0"` line + `ouaricon_add_module(O-Bowed note-expression)`).
- **Version:** 1.2.1 → 1.3.0 (MINOR — new user-visible feature, backward compatible, no preset impact).

## [1.2.1] - 2026-04-19

### Fixed
- **Humanize panel layout** — column labels (Speed/Pressure/Position/Rosin) were overflowing their 42px-wide dial cells in the 200px-wide left panel, causing visual crowding. Reduced column-label font from 9px → 8px, tightened letter-spacing from 0.5px → 0.3px, narrowed dial cells from 42px → 38px, and reduced grid gap from 4px → 1px so all four labels and their dial pairs fit cleanly within the section box

## [1.2.0] - 2026-04-17

### Added
- **Humanize** section with per-parameter random-walk variation on the four primary bow controls (Speed, Pressure, Position, Rosin). Each parameter exposes two dials:
  - **Amt** (range) — peak deviation. At 0 the walk is inactive; at 1 the parameter drifts across its full musically-tuned deviation (speed ±0.30 m/s, pressure ±0.60 N, position ±0.05, rosin ±0.20).
  - **Rate** — drift speed, mapped 0→0.15 Hz to 1→8 Hz as the corner frequency of a 1-pole smoother fed with uniform-noise targets (sum of 3 uniforms for a Gaussian-ish distribution).
- The walk state lives in a new processor-level `HumanizeEngine` (`Source/DSP/HumanizeEngine.h`), updated once per `processBlock` and shared across all 8 voices so the instrument breathes coherently. State is continuous — never reset on note-on — matching the natural drift of a live player
- Default Rate values (0.20–0.35) chosen to feel like subtle natural bow fluctuation (≈2–3 Hz). All Amt dials default to 0 so existing presets are unchanged

## [1.1.2] - 2026-04-16

### Fixed
- Audible thump at the start of every new note whenever Reversed Friction was non-zero. Root cause: the reversal formula `rho = rho + reversedAmount * (1 - 2*rho)` evaluates to `reversedAmount` when base `rho ≈ 0` (which it is while `F_bow` is still ramping through the attack envelope). That pinned `rho` from the very first sample of the note, making `frictionVelocity = 2ρ/(1-ρ)` large enough for the sticking branch (`|v_delta| < frictionVelocity`) to always hold — so the bow-velocity attack ramp was injected directly into a freshly reset waveguide as a velocity step, producing a broadband click. Fixed with a per-voice one-pole smoother on `reversedAmount` that resets to 0 on `noteStarted()` and ramps to the knob value over ~25 ms at the oversampled rate, letting physical friction build up first before the reversal takes effect. Sustain-time character is unchanged
- `BowModel::startBow()` now zeros `v_bow`/`F_bow` before setting new targets, so retriggering a note while a previous note's release envelope is still decaying no longer carries residual bow state into the new attack

## [1.1.1] - 2026-04-11

### Fixed
- Enhanced (elasto-plastic) and Quality (thermal) friction models produced no sustained tones. Root cause: bristle stick-slip thresholds (`z_ss`, `z_ba`) were hardcoded constants that didn't scale with bristle stiffness (`sigma_0`). The steady-state bristle displacement (`mu*F_bow/sigma_0 ≈ 6.7e-5`) fell far below the stick threshold (`z_ss = 5e-4`), trapping the model in the elastic region where no stable equilibrium exists — bristle state oscillated erratically instead of converging. Fixed by making thresholds scale inversely with `sigma_0` so the transition zone always surrounds the physical equilibrium point
- Friction state now resets on note-on to prevent stale bristle displacement from previous notes affecting attack

## [1.1.0] - 2026-04-11

### Removed
- Drone string functionality entirely — removed `stringCount`, `stringTuning1-4` parameters, `DroneStringEngine` class, and all associated DSP/UI code. Drone strings were a persistent source of bugs (v1.0.3, v1.0.4, v1.0.7) and redundant with simply playing the desired note
- "Metal Drone" factory preset (drone-dependent)

### Changed
- Factory presets reduced from 11 to 10 (7 realistic + 3 sound design)
- Nyckelharpa preset: removed drone string, retains sympathetic strings for authentic character
- Impossible Strings preset: removed drone dependency, retains sympathetic strings + impossible physics
- Full 8-voice polyphony always available (no longer dynamically capped based on drone count)

## [1.0.7] - 2026-04-11

### Fixed
- Phantom second note playing in harmony alongside every MIDI note. Root cause: `stringCount` parameter range was 1-4 (minimum 1), forcing at least one drone string to always be active. Drone strings play at the fixed reference pitch (440Hz default), not the MIDI note frequency, producing an audible second tone at a different pitch from the played note. The drone persisted beyond note-off due to natural waveguide energy decay
  - Changed `stringCount` range from 1-4 to 0-4 with default 0 (no drones)
  - Updated `DroneStringEngine::setStringCount()` to accept 0
  - Recalculated all factory preset drone counts: realistic instruments (Violin, Cello, Viola, Double Bass, Erhu, Sarangi) now default to 0 drones; Nyckelharpa keeps 1 drone (authentic); Metal Drone and Impossible Strings keep 2 drones (intentional)

## [1.0.6] - 2026-04-11

### Fixed
- Sound design presets (Glass Bow, Metal Drone, Impossible Strings, Breath of Strings) produced saturated infinite tones with overtone dominance instead of musical bowed sounds. Three root causes:
  1. Loop gain reached 1.0 at high `infiniteSustain` (zero energy loss), causing waveguide saturation and harmonic distortion from tanh limiter. Capped max loop gain at 0.9995 (~15s decay at 440Hz)
  2. No feedback mechanism to reduce bow excitation at high waveguide energy. Added energy-aware excitation limiting: automatically scales down reflection coefficient when waveguide energy exceeds a sustain-dependent threshold (physically motivated — bow loses grip on strongly oscillating string). Zero effect when `infiniteSustain` = 0
  3. Reversed friction could push rho beyond stable range, causing excessive velocity injection. Clamped post-reversal rho to max 0.85
- Retuned all 4 sound design preset values for stability: Glass Bow (infSustain 0.8→0.45), Metal Drone (infSustain 0.5→0.3, reversed 0.4→0.2, subHarm 0.6→0.3), Impossible Strings (infSustain 0.7→0.4, reversed 0.6→0.3, subHarm 0.8→0.35), Breath of Strings (infSustain 0.3→0.15)

## [1.0.5] - 2026-04-09

### Fixed
- Output clipping at +6dB even with quiet settings. Root cause: `BodyResonator::processStereo()` summed 8 parallel peaking EQ filters without averaging — each filter outputs ~unity at non-peak frequencies, inflating the baseline by 8x (~+18dB). Fixed by dividing the parallel sum by `NUM_MODES`, restoring unity baseline gain while preserving relative resonant peak character

## [1.0.4] - 2026-04-09

### Fixed
- Drone strings produced continuous sound even with no MIDI notes held. Root cause: `DroneStringEngine::setStringCount()` unconditionally called `startBow()` on activation and never stopped bowing. Added MIDI note-activity gating via `setNotesActive()` — drones now only bow while at least one synth voice is active, with natural release decay when all notes are released

## [1.0.3] - 2026-04-09

### Fixed
- No sustained tone: `newVelocity = rho * v_delta` produced a monotonically increasing effective friction curve (no negative slope), making Helmholtz self-excitation impossible. Replaced with stick-slip injection model: reconstruct friction velocity from rho (`2*rho/(1-rho)`), clamp to `|v_delta|` for sticking limit. Creates the required friction peak + negative slope for sustained oscillation
- One-sided bow injection (bridge-only) starved the nut-bound wave of energy. Restored symmetric injection to both outgoing waves per standard scattering junction
- Hard clipping (`jlimit ±1.5`) inside the waveguide feedback loop generated DC offset. Replaced with `tanh` soft saturation at ±4.0 (odd-symmetric, no DC generation)

## [1.0.2] - 2026-04-06

### Fixed
- Critical waveguide scattering junction bug: outgoing waves were pushed back into the same delay line they came from instead of crossing to the opposite side, causing incorrect wave propagation in both `processSample()` and `writeJunction()`
- Bridge output now correctly reads from nut reflection (wave traveling toward bridge)
- Critical sustained oscillation failure: bow injection was added to BOTH outgoing delay lines (common-mode), causing the termination reflections to cancel the injection after each round trip — only a transient click was audible. Fixed by injecting only into the bridge delay line (one-sided injection), which breaks the cancellation and allows energy to accumulate across round trips

## [1.0.1] - 2026-04-06

### Fixed
- All 11 factory presets produced near-silent output due to inverted skew normalization formula for bowSpeed and bowPressure parameters (used `pow(proportion, 1/skew)` instead of `pow(proportion, skew)`)
- Presets now produce correct bow speed (e.g., Violin: 0.2 m/s instead of 0.02 m/s) and pressure values

## [1.0.0] - 2026-04-05

### Added
- Initial release
- Physical modeling bowed string synthesis via digital waveguide + nonlinear friction junction
- Tiered friction model: Core (hyperbolic), Enhanced (elasto-plastic), Quality (thermal)
- Morphable body resonator with Material and Size controls (membrane/wood/metal/glass)
- 1-4 active bowed strings with per-string tuning offsets
- Sympathetic string coupling (0-12 passive waveguide strings)
- Impossible physics: Infinite Sustain, Reversed Friction, Sub-Harmonics
- MPE support (per-note pitch bend, pressure, slide)
- Microtonal tuning: Scala/TUN import, MTS-ESP, 12-TET
- WebView UI with Naturalist aesthetic
- 11 factory presets (7 realistic instruments + 4 sound design)
- Passes pluginval level 10 (VST3 + AU)

### Technical Notes
- 2x oversampling on friction junction
- 8-mode parallel biquad body resonator
- Zero algorithmic latency (waveguide is causal)
