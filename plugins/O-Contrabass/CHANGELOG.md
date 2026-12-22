# Changelog — O-Contrabass

All notable changes to the O-Contrabass physical-model bowed-contrabass synth.
Format loosely follows [Keep a Changelog]. **v1.0.0 is the first shipped product
version** — the pre-release `1.x-dev` engine track collapses into it.

## [1.13.0] - 2026-12-22

Pitch bend and string detune now hold, CC11 behaves, low notes are in tune at high sample rates, the hole in the mono sum is gone, and the pitch wheel has a range control. Every preset sounds slightly fuller around 800 Hz.

### Added

- **Bend Range** (`PITCH_BEND_RANGE`, Tuning tab header bar): ±1, 2, 3, 5, 7, 12, 24 or 48 semitones. The wheel was fixed at ±24. New instances start at ±2. Sessions saved before 1.13 load at ±24, so recorded bends play as before. Presets neither store nor change it. A change while a bent note is held re-tunes that note.

### Fixed

- **Bend and detune were cancelled by other controls.** Moving Bow Position, Brightness, the Expression Macro or CC74 rebuilt the string length from the note-on pitch. A note bent +100 cents dropped to 0 and stayed there; an A string detuned +50 cents did the same. The string now keeps the length it was last asked for and re-splits that.
- **Detuned presets were out of tune on first use.** The same fault dropped the string detune from the first note each voice played after a preset load. Just-Intoned Drone, Scordatura Bass, Quarter-Tone Drone and Warped Tape Bass now sound at their written detune from the first note.
- **Vibrato Depth turned to 0 mid-cycle left the note off pitch**, by up to the vibrato depth. It now returns to the note's pitch.
- **A held note never came back after CC11 reached 0** (bow-friction 1.0.1). A1 went from -33 dB to -75 dB and stayed there; it now returns to its level when CC11 rises.
- **CC11 sent before a note was ignored, and an old CC11 value could stick to later notes.** Each channel's last value now applies to its new notes, including the level of the note's attack. Reset All Controllers (CC121) returns it to full.
- **Low notes were out of tune at high sample rates.** The string's delay had a fixed length, too short for low notes above 48 kHz: at 192 kHz E1 was 36 cents sharp, D1 214 and B0 477. It is now sized from the sample rate, down to 4 Hz.
- **The mono sum had a deep notch at 800 Hz**, and at Width 0 both channels had it. The stereo stage built its centre signal from two versions of the string that cancel there. The centre is now flat, so the mono sum is flat at every Width, and left and right stay equally loud. In stereo this returns the missing energy: +3 dB at 800 Hz per channel at Width 1, fading to +0.3 dB at 100 Hz. Presets rise by 0.2 to 2.2 dB in stereo (E1 to E3, most on higher notes) and by 0.1 to 6.8 dB in mono.

### Testing

- New `O-Contrabass-voice-gate` (`tests/voice-gate`, `-DOUARICON_BUILD_TESTS=ON`), driving the processor through `processBlock`; `--dump` writes every factory preset for old/new comparison. 32 checks pass; 23 fail on 1.12.7.
- `O-Contrabass-rt-gate`: its stock-JUCE control now carries the same per-channel CC11 rule. 0 failures, 0 render allocations.
- All 21 render goldens re-baselined for the stereo stage (+0.35 to +2.45 dB RMS). With the old stereo stage, 16 were still byte-identical and the other five differed by -93 dBFS or less.

## [1.12.7] - 2026-12-11

**New A4 REF dial. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- The Tuning tab's A4 REF knob is now the suite's fluted dial, drawn by the shared tuning panel (scala-tuning-engine 3.4.0): fluted rim, smooth cap, brown ink index line and a printed 7-dot scale with larger dots at 400 Hz, 440 Hz and 480 Hz. It replaces the plain parchment knob and its indicator bar.
- Only the index turns, now about the knob centre (the old bar pivoted 3 px above it). Size, position, caption, readout and drag are unchanged.

### Testing

- Gate counts equal 1.12.6: check-ui-labels 172 PASS, ui_frontend_check 37 PASS; check-i18n --strict-v2 passes.
- Renders at the editor frame (1000 x 650), 1x and 4x, in en / fr / zh-Hans, in 24 views that show the knob (every gate state and each visualization mode): every box outside the knob moves 0 px; the closest dot sits 9.5 px from the A4 REF caption below it. 4x renders of state 3 (settings popover open) differ by at most 2/255 over the popover and header (x 296-784, y 40-144), far from the dial. Adding six invisible 2 px boxes inside the 1.12.6 knob reproduces exactly the same pixels, so Chromium re-rasterises that area whenever the page's paint list changes; nothing visible moved or changed. The old-vs-old control is clean. 0 px movement everywhere.
- Drag gives the same values and master-tune calls as 1.12.6; host values 400 / 420 / 480 Hz put the index at -135 / -67.5 / +135 deg. Double-click, Alt-click and the wheel still do nothing on this knob.

## [1.12.6] - 2026-12-11

**New dials. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- All 24 dials are now the suite's fluted dial from the shared fluted-dial module 1.2.0: fluted rim, smooth cap, ink index line, printed dot scale with larger dots at minimum, centre and maximum. The rim and cap stay still; only the index turns. It replaces the arc knob (track, green value arc, centre disc and indicator line).
- The dials draw at 49 px at the same centres inside the unchanged 55 px click areas, so the printed scales clear the readouts above them; the Expression macro keeps its larger 70 px dial, at its full click area, with an 11-dot scale (its green arc accent is gone).
- The index now sweeps the printed scale from 7:30 to 4:30, -135 to +135 degrees, so the gap is at the bottom (the old arc's gap was at 3 o'clock). Values and drag behaviour are unchanged.
- There is no hover lift; the printed scale never moves. Captions, readouts and click areas do not move.

### Testing

- check-ui-labels 172 PASS and ui_frontend_check (37 PASS, ALL CHECKS PASSED; its resource closure now lists 7 references including the module stylesheet), both unchanged from 1.12.5; check-i18n --strict-v2 passes.
- Renders at the editor frame (1000 x 650), 1x and 4x, in en / fr / zh-Hans, at rest and in all 4 gate states: every box outside the dials moves 0 px; the closest dot sits 2.0 px from the readout above it in the output panel (Saturation, top dot); the Expression macro keeps 5.1 px to its caption.
- Drag, wheel, double-click value entry and Alt-click on Bow Speed, Ceiling and the Expression macro give the same values as 1.12.5; host values put the index at -135 / -67.5 / +135 deg for 0 / 0.25 / 1; no dot moves on hover or press.

## [1.12.5] - 2026-11-26

Real-time safety: the held-note list no longer allocates on the audio thread. No sound, parameter, preset or state change.

### Fixed
- **Note-on and note-off could allocate.** `juce::MPEInstrument` keeps held notes in a private `Array<MPENote>`. A note-on reallocates it when more notes are held than it has room for, and a note-off can shrink it (`minimiseStorageAfterRemoval`), so the next note-on reallocates again. The synth now runs on `RtMPEInstrument` (`Source/RtMPEInstrument.h`), an `MPEInstrument` subclass handed to `MPESynthesiserBase` in place of its default instrument. It overrides `processNextMidiEvent` and the per-event handlers and keeps the notes in a fixed array with one slot per (channel, note) pair, so it can never fill. The handlers are line-for-line ports of the JUCE 8.0.15 legacy-mode paths: same list order, same listener callbacks in the same order, same pitch-bend / pressure / timbre / sustain / sostenuto / reset logic. `turnOffAllVoices` also releases this list, because the base `releaseAllNotes` it calls cannot see it.

### Testing
- `O-Contrabass-rt-gate` extended. The control is now the full v1.12.3 pipeline: stock `juce::MPESynthesiser` with its default instrument and stock steal. Three new stimuli: an expression mix across channels 1–16 (pitch wheel, channel pressure, CC74 / CC70 with LSBs, CC11, sostenuto, velocity-0 note-offs, same-note retrigger, CC121, CC123); 96 notes held on 8 channels, released and held again three times; `turnOffAllVoices` mid-stream. Over all seven stimuli: ported 0 allocations across `renderNextBlock`, stock pipeline 682. Every listener callback the synth receives matches the stock pipeline in order (1828 callbacks, all fields). Audio is bit-identical, and the steal pick matches 648/648.
- Negative control: bending the legacy pitch-bend range by one semitone in `RtMPEInstrument` fails `[trace]` and `[audio]` on the two stimuli with pitch wheel.
- 21/21 render goldens byte-identical; `--oversize-block` PASS; pluginval 10 + auval PASS.

### Notes
- `RtMPEInstrument` ports legacy mode only, which is the only mode O-Contrabass uses (the processor enables it before any MIDI). Outside legacy mode it hands MIDI to the stock JUCE code and asserts. Tracking modes stay at the JUCE defaults.

## [1.12.4] - 2026-11-26

Real-time safety: voice stealing no longer allocates on the audio thread. No sound, parameter, preset or state change.

### Fixed
- **Voice steal allocated on every steal.** Stealing is always on (a dropped note-on is worse), and with four voices every fifth overlapping note steals. JUCE 8.0.15 `MPESynthesiser::findVoiceToSteal` starts with `usableVoicesToStealArray.clear()`; `Array::clear()` frees the storage, so the `add()` after it mallocs on the audio thread on every steal. `OContrabassMPESynthesiser` now overrides `findVoiceToSteal` with a line-for-line port of the JUCE policy (oldest-first, lowest/highest held note protected, same-pitch first, then released, then not-key-down, then unprotected) over a fixed 16-slot stack array. JUCE keeps each voice's onset time private, so the synth also overrides `noteAdded` to stamp onsets from its own counter right before `startVoice` — the same order as JUCE's counter, so the sort matches. A `static_assert` ties `kNumVoices` to the array size.

### Testing
- New `O-Contrabass-rt-gate` (`tests/rt-gate`, built with `-DOUARICON_BUILD_TESTS=ON`, macOS): four `BowedContrabassVoice`s wired like the processor (legacy MPE mode, channels 1–16), filled, then malloc_logger armed around `renderNextBlock` over four stimuli (48 rising steals with note-offs, 64 steals from note 24, 40 repeated pitches, sustain pedal held). Ported steal: 0 allocations over 192 steals; stock-steal control: 192. On every steal a probe also asks the stock JUCE policy from the same voice state: same voice 192/192. Ported vs stock renders bit-identical on all four stimuli.
- 21/21 render goldens byte-identical.

### Notes
- Still open in this version: `juce::MPEInstrument::noteOn` reallocates its note list when more notes are held than it has room for (3 allocations per gate stimulus with many held keys, 0 with repeated pitches). Fixed in 1.12.5.

## [1.12.3] - 2026-11-03

### Fixed
- **No crash when a host sends a block longer than it announced.** Offline bounces and some hosts' first block can be longer than the size given to `prepareToPlay()`. Each voice's 2× oversampler and its scratch buffers are sized to the announced block, and `juce::dsp::Oversampling` only asserts on a longer one, so a Release build wrote past its buffers (heap overrun). `MPESynthesiser` splits blocks only at MIDI events, so nothing capped the length. `processBlock` now renders the synth and the master chain (saturator → width → limiter → output gain) in chunks no longer than the prepared block. MIDI is scoped per chunk by the synthesiser itself; the master chain runs on a non-allocating view of each chunk. A block within the prepared size is a single chunk — the same call sequence as before.

### Notes
- New harness gate `--oversize-block`: fresh instances prepared at 256 with vibrato, slow LFO and sub-harmonics on; 160 host blocks of 1024 vs the same timeline as 4 × 256, MIDI mid-chunk. Result: bit-exact (max diff 0). Control (prepared and fed at 1024) differs by 3.7e-2, so the comparison is live. Negative control: the v1.12.2 processor segfaults (exit 139) on the same gate.
- 21/21 render goldens byte-identical; PERF-02 0.62 % median.
- O-Bowed and O-Reed carry the same defect and are still open.

## [1.12.2] - 2026-10-19

### Fixed
- **Clicking another dial now applies a typed value.** With a value-entry field open, pressing on a different dial left the field open and its readout frozen. The press now applies the typed value and closes the field before the new drag starts.

## [1.12.1] - 2026-10-19

### Changed
- **Output level now starts at −6 dB** on new instances and is the last stage of the chain (after the limiter, through the existing 30 ms smoother). Factory presets no longer set it, and loading a preset leaves it where you put it. Saved sessions recall their stored level unchanged.
- **Double-click a dial to type a value** — Enter or click away applies, Esc cancels. Works on every knob and each fine-tuner fader, on the control or its readout (percent knobs take percent, Brightness takes Hz or `k`, the fine tuners take cents; `-inf` / `off` go to the bottom of the range). **Alt/Option-click resets** a control to its default (this was double-click).
- The fine-tuners' help text now says Alt-click resets and double-click types a value (fr and zh-Hans rewritten; the zh-Hans row is a machine draft pending review).

### Notes
- Fifteen factory presets carried an `OUTPUT_GAIN` value; it is removed from all of them. Ten of those were not 0 dB (Solo Arco +0.5, Pianissimo −6.0, Sub Drone −1.0, Sul Ponticello −1.0, Overpressure Scratch −2.0, Flautando +1.0, Espressivo +0.5, Glass Drone −1.5, Tectonic Sub −1.0, Whisper Pad −4.0) — a voicing follow-up, not a gain fix.
- Preset loads keep the level through the shared preset manager's migration hook: the incoming `OUTPUT_GAIN` key is pinned to the live value before the manager's reset-to-defaults pass. User presets saved by the shared manager still carry the key; it is ignored on load.
- `tests/ui_frontend_check.js` section 4 now pins the Alt-click reset (capture-phase, `paramDefaults[paramId]`, one gesture) and that every dblclick opens `attachValueEntry`.

## [1.12.0] - 2026-10-16

Two changes. The bow noise is rebuilt so it moves with the bow, and the Main
tab's Microtonal strip is retired in favour of the Tuning tab. MINOR: the sound
and the layout both change. No parameter ID, range, type or state format
changed; presets and sessions load as before.

### Changed

- **Bow noise is driven by the string's own friction.** Through v1.11 the noise
  level followed a per-block `|v_bow|·F_bow`. That value is constant through a
  sustained stroke, so the noise was a flat hiss laid over the tone. Its "slip
  bursts" were timed by a period guess, and their 21 ms decay outlasted a bass
  period, so they blurred into more hiss. A 0.85-feedback comb at 70% wet
  added a fixed ring, and a 4× makeup kept all of it loud. Now:
  - `WaveguideString` exposes `|v_bow − v_string|` at the bow point
    (`getLastRelativeVelocity()`). This is a read-only tap; the loop is
    unchanged.
  - The voice records that velocity and `F_bow` at the 2× rate, and the noise
    generator gates on the **slip excursion above the stick-phase creep floor**.
    The hyperbolic friction never fully sticks: its floor tracks force at
    ≈ 0.26·F, while the slip excursion stays ≈ 0.4 m/s at any pressure. A
    d²/(d²+k²) expander keeps the stick phase near-silent. The noise therefore
    pulses with the real Helmholtz motion and follows speed, β and the
    irregular attack.
  - Level scales with `F_bow^¼`, not `F·v²`: flautando still breathes, and a
    dug-in stroke gets grittier without a 26 dB swing.
  - A velocity-scaled onset boost (+6 dB at full velocity, τ 150 ms) gives
    the first bite of the bow its scratch.
  - Two slow random walks: level ±5 dB with new targets every 350 ms, plus
    ±1.5 dB of "grain" every 45 ms. A third walk moves the colour between a
    1.1 kHz body band and a 4.2 kHz rosin band.
  - Comb lightened to 0.60 feedback at 40% wet. Pre-body makeup 4.0 → 0.26.
- **Microtonal strip removed from the Main tab.**
  - The A4 knob and the Load .scl… button go. They duplicated the Tuning
    panel's own A4 REF and Load .SCL.
  - Tuning System and Note Expression move to a header bar at the top of the
    Tuning tab, keeping their measured caption pins. The panel container goes
    from 566 to 546 px to make room.
  - Rows 1 and 2 grow from 252 to 289 px. The Schelleng plot (186 → 223 px)
    and the body spectrum (108 → 145 px) take the extra height. The knob
    panels spread their blocks evenly instead of leaving an empty band at the
    foot.
  - The range caption ("E1–G3 · monophonic") goes. The Strings heading
    already reads E1–G3.

### Fixed

- **A Tuning-panel scale edit now sets Tuning System to Scala.** Loading a .scl,
  choosing a library tuning, generating a scale or editing an interval switched
  the engine to Scala internally, but left `TUNING_SYSTEM` at 12-TET. The select
  then read 12-TET over a live custom scale. A session reload also replayed
  12-TET after the custom state and dropped the scale. The editor now moves the
  parameter to Scala after each of these edits, as one gesture so the host
  records it (`syncTuningSystemToScala()`).

### Removed

- The `openTuningFilePicker` native function and its file chooser, which only
  the strip's button used. The bridge surface goes from 36 to 35 functions.
- i18n keys `label.secMicrotonal`, `label.loadSclFile`, `label.rangeCaption`,
  and the `REFERENCE_PITCH` and `scl-load-btn` tooltips.

### Measured

Noise layer, isolated as the render minus the same render at BOW_NOISE 0. E1 /
A1 / E2, default bow, 1–4 s of sustain:

| | v1.11.0 | v1.12.0 |
|---|---|---|
| noise / tone | −25.6 / −27.9 / −27.0 dB | −33.4 / −36.0 / −35.1 dB (≈ −8 dB) |
| noise share of 2–8 kHz | −0.4 to −0.9 dB (the noise *was* the band) | −1.8 to −3.1 dB |
| 200 ms level range | 0.7–1.0 dB | 5.3–5.6 dB |
| AM index at f0 (pitch-synchronous pulsing) | 0.06–0.10 | 0.34–0.53 |
| attack vs sustain (A1) | +3.9 dB | +3.9 dB |

- Noise / tone over BOW_PRESSURE 0.4 → 1 → 4 (A1): −36.2 / −34.7 / −26.5 dB.
  The first draft (F·v² drive) measured −48 / −36 / −22 dB.
- The noise is silent after release, as before (−55 to −58 dB under the
  decaying tone).
- **Block-size invariance:** the full render is identical at block sizes 37 and
  512 (max |Δ| = 0). The RNG draws a fixed number of values per sample.

### Testing

- **Render goldens: 21/21 re-baselined on purpose** (the noise is in every
  render). They then reproduce byte-identical on two further runs.
- The harness gains `--bow-noise <0..1>` for the isolation A/B.
- **Two response-shape floors recalibrated**, the same deviation class the
  harness already documents. In both, the old constant noise was masking a
  dip in the string itself:
  - `mpe-yz` `pass_zRmsResponse` 0.30 → 0.10. Z (pressure) moved the Z
    segment's RMS by only 1.9 dB in v1.11, and 1.3 dB now (pearson 0.160). The
    tone is set by bow speed, not pressure.
  - `microtonal-mpe` `pass_rmsContinuity` 0.20 → 0.15. The string leaves
    Helmholtz motion at the ±24-semitone bend extremes: 0.293 → 0.178.
- Three goldens were already FAIL in v1.11 and are unchanged:
  `detune-sweep-A` rmsContinuity, `macro-sweep` rmsRampDirection and
  `output-chain` risk_19.
- `tests/ui_frontend_check.js`: all checks pass (bridge surface pinned at 35).
- `check-i18n`: pass. `check-ui-labels`: all checks pass (en / fr / zh-Hans).

## [1.11.0] - 2026-09-28

UI pass under the UI design review (260924-nho), items R4 and R5. The page moves
onto the naturalist core colours with AA text, a 9px text floor, keyboard focus
styling and the bundled EB Garamond face. MINOR: the change is visible. No
parameter, range, type, state format or audio path changed.

### Changed

- **Colours now use the naturalist core.** The page carried a private set
  ("darkened ~10% from O-Bowed") that named none of ink, walnut or paper. It
  now uses the template's tokens: `--ink #3C2F2F`, `--oak #5C4033`, `--walnut
  #8B7355` (borders and decoration only), `--paper #F5E6D3` / `--paper-mid
  #EBD9C7` (the page ground), `--sage #6B8E4E` and `--green-dark #3C5C1A`. Text
  takes the Text Contrast table's AA variants: `--walnut-text #6A5641` for
  tertiary text over the graded ground, and `--sage-fill #4E6839` under paper
  text. No colour literal remains below `:root`. The canvases read the same
  tokens at startup, the whale engraving draws in `currentColor`, and the
  fine-tuner brass is kept as named material tokens.
- **Header, preset menu and settings popover sit on flat ink.** They used an
  `#4A3226 → #3E2A20` gradient. The sage accents (the `-` in the name and the
  current preset) clear AA only on ink (4.84:1). A paper lift of even 0.05
  took them to 4.43.
- **Text opacity removed.** `.brand-label` (0.55), the inactive tabs, the unlit
  gear and toggle, `.settings-label`, `.sublabel`, `.drone-caption` and
  `.range-caption` each dimmed their text with `opacity`. They now use a solid
  secondary ink: `--paper-accent` on the ink band, and walnut or oak on paper.
- **Lit states keep their sage border and wash, but the text is paper.** Sage
  text on its own wash measured 3.5:1 (gear ⚙, hover-help "On"). The pressed
  Active Strings cell uses the template's sage fill: 5.10:1, up from 3.68.
- **Drone panel.** Its gold heading (`#B08F5E`, 1.64:1) is now oak, and the
  numeral goes one green deeper. The panel still stands apart through its oak
  wash and border.
- **9px floor.** `.knob-label`, `.stepper-label` and `.finetuner-title` go from
  8px to 9px, and `.viz-caption` from 8.5px to 9px. The canvas text moves too:
  Schelleng ticks 8 → 9, spectrum axis 7.5 → 9 and VU scale 6.5 → 9. At 9px
  the VU's −1 and 0 numerals, one dB apart, would collide (they already touched
  at 6.5px), so −1 keeps its tick and drops its numeral. The line-height
  ratios are re-set for 9px. `.viz-caption` keeps its 10px box. The stepper
  and fine-tuner captions grow from a 9px box to 10px.
- **`.knob-label` max-width 62 → 66px.** At 9px the widest caption, French
  "Entrée vibr.", measures 63.1px. The column stays 62px wide, so a centred
  label runs at most 2px into each 11px gap.
- **Tuning panel accent → sage fill.** The module also fills its primary
  buttons with the accent under white text. That read 4.46:1 on `#5F8143` and
  reads 6.3:1 now. Muted text moves to `--walnut-text`.

### Added

- **`:focus-visible` styling.** The page had no focus rule at all, and four
  controls set `outline: none`. The ring is 2px green-dark on paper and
  sage-light on the ink band and the menu. In the Active Strings stepper,
  whose `overflow: hidden` would clip an outer ring, the ring is inset.
- **Bundled EB Garamond** (`modules/ui/eb-garamond`, direct embed). There are 4
  new binary-data SOURCES and 4 new `getResource()` branches, and the
  stylesheet loads before `tuning-panel.css`. The four font stacks become one
  `--serif` token, and the bare `'Garamond'` entry is gone. The canvases load
  the face and repaint the spectrum once it arrives: canvas text never
  repaints on its own.
- The whale engraving SVG is `aria-hidden="true"`. It is a 0.13-opacity
  watermark, and its plate caption is decoration.

### Measured

| Gate | Before | After |
|---|---|---|
| Real-pixel probe¹, 7 states × en/fr/zh-Hans, rows below AA (per language) | 32 / 148 (min 1.23) | 1 / 148 (the aria-hidden plate caption; min real text 4.84) |
| Real-pixel probe, rows under 9px | 26 | 0 |
| `measure-ui --contrast`, below AA (per language) | 39 / 169 | 1 / 169 (the plate) |
| `measure-ui --contrast`, under 9px floor | 26 | 0 |
| `check-ui-labels` (en/fr/zh-Hans) | 172 PASS | 172 PASS |
| `ui_frontend_check` | 31 PASS | 31 PASS |
| CDP resolved face (en/fr, Main) | Georgia | EB Garamond 1489 / 1619 glyphs (◀ ▶ ⚙ fall to Georgia) |

¹ The census scores against the nearest opaque colour and flags every
gradient as a background image, which is everything on this page. So its
header rows read 1.00, and its body rows read against a flat `#EDD9BE` the
text never sits on. The probe hides text (with transitions off), takes a 2×
screenshot and composites the foreground, including its opacity chain, over
the p5 and p95 of the glyph band.

Canvas text is outside both tools, so it was sampled from the 2× screenshot
(glyph-free ground, p5 and max). Schelleng ticks read 5.43, "raucous" 5.25,
"Helmholtz regime" 4.65 (in the wedge fill), spectrum axis 5.33, VU scale 6.95,
and the VU's +3 / 0 in rust 4.78. "surface / slipping" sits inside the wedge
fill, where `--walnut-text` read 4.23; it takes oak there, at 5.71.

### Not changed

- **R7 is still open.** Knob interaction (keyboard, ARIA) was not touched:
  only knob colours changed, through CSS classes. The same applies to the
  Note Expression toggle, a non-focusable `<div>`.
- No DSP, parameter or state change.

## [1.10.0] - 2026-09-07

Simplified Chinese joins English and French (wave 4f, task 260907-ja8). MINOR:
the interface gains a third language and the copy table gains a column. No
parameter, range, type or state format changed, and no audio path was touched.

### Added

- **186 Simplified Chinese rows** — every `I18N` title and body (46 entries) and
  every `LABELS` caption (94), covering the whole page in all three states.
  The corpus goes 4292 → 4478 rows of 5441.
- **`简体中文` in the language selector**, copied byte-for-byte from the shipped
  endonym and exempted from translation the way `English` and `Français` are: a
  reader looking for their own language looks for its own name.
- **The 37 shared `scala-tuning-engine` captions gain their Chinese column** in
  the same change as the language flip. They are byte-for-byte copies of
  O-Bassoon's, which have already been through a blind reverse read on that
  plugin — re-authoring them would have created the first divergence on a
  surface proved byte-identical across all five consumers.
- **A CJK tail on every font stack the page resolves**, before the trailing
  generic rather than after it: Chromium resolves a bare `serif` against the
  document's language, so under `lang="zh-Hans"` the generic is already a
  Chinese face and anything written after it is never consulted. Four sites —
  the house stack, the tuning-panel override, a new five-selector rule over the
  panel's own form controls, and the SVG `font-family` **presentation
  attribute** on the plate line, where the tail has to go inside the attribute
  because a CSS rule does not win against one.
- **A three-way interface-language codec** in `PluginProcessor.h`, pure ASCII on
  both the encode and the decode line. The choice rides the session as a root
  XML attribute, never a parameter, so it stays out of automation lanes and out
  of presets.

### Fixed

- **The language tooltip no longer counts the selector's options.** It said
  "English and French are available", in both languages, which stops being true
  the day the selector grows. The clause is gone; the exception list beside it —
  value readouts, note names and preset names stay English — is true and stays.
- **`tests/ui_frontend_check.js` now checks every declared language.** It read
  `.en` and `.fr` off each table entry by name and asserted nothing whatever
  about a third, so it would have certified a page whose Chinese column was half
  missing rather than going red. It now derives the list from the table's own
  export, asserts its shape, refuses rather than guessing, and iterates whatever
  the page actually offers.
- **Chinese line boxes and captions no longer move the page.** PingFang SC's
  ascent and descent are taller than the Garamond/Georgia/Times New Roman
  stack's, so keyed captions grew roughly 3px each — about 30% of a 10px line
  box — and Chinese captions are also SHORTER, which drags flex siblings the
  other way. Twenty-nine line-box ratios and two width floors, every one derived
  from this page's own measured English box. Geometry is now identical in
  English, French and Chinese across all three states.

### Quality of the Chinese

`reviewed: 'bt'` on all 186 rows — machine-drafted, then read back by an
independent blind reverse pass that was given the Chinese alone, with the
English, the key names and the plugin identity all withheld and the row ids
salted so the batch could not be cross-referenced. 149 rows were sent in two
independently-salted chunks to two separate readers, with every caption and its
own tooltip title deliberately split between them; 90 round-tripped word for
word and every remaining triple was read and adjudicated on whether a reader
could confuse it with another control on the same page. No row needed
re-authoring, so there was no second round. The 37 shared-module rows carry
O-Bassoon's already-reviewed Chinese unchanged.

**`reviewed: 'native'` remains open.** No native Chinese reader has checked this
copy, and the level is disclosed rather than implied.

## [1.9.0] - 2026-09-06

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
- **A key collision that would have silently changed a shipping button.** This
  plugin already owned `label.loadScl` for its own `#scl-load-btn`
  (*Load .scl…* / *Charger .scl…*). The module's row of the same name, added
  later in the same object literal, overwrote it — duplicate object key, last one
  wins — which would have shipped *Ouvrir .SCL* on that button and lost the
  ellipsis. The plugin-local key is renamed **`label.loadSclFile`**; the shared
  module vocabulary keeps `label.loadScl`. The caption text is unchanged, so no
  geometry moved.
- **A French geometry regression on the tuning tab.** `Intervals · notes: 11`
  wraps to two lines in the 122 px interval column and the French rendering does
  not, so 53 elements below the header rose 11 px. Floored with
  `min-height: 22px` on `.interval-list-header` at its own measured English box —
  in this plugin's own `#tuning-container`-scoped CSS, never in the shared
  `modules/tuning/scala-tuning-engine/snippets/tuning-panel.css`, which has five
  consumers.
- **`min-width` floors on `.tonic-label` (42.06 px) and `.octave-stretch-label`
  (53.86 px)**, each at its widest arm, because both share a flex row with a
  non-caption that absorbs the slack.

### Notes

- The 37 French strings are copied byte-for-byte from an already-reviewed table
  and ship `reviewed: true`.
- Simplified Chinese is **not** added here: this plugin declares `en, fr`, and
  `check-i18n` requires every key in every declared language and no others.
- `check-i18n` now scans the module JS this plugin's `CMakeLists.txt` embeds.
  Its `preset-manager.js` reference is still outside that scan by decision —
  keying that module is an eighteen-consumer rollout and does not belong in a
  tuning-panel change.

## [1.8.3] - 2026-09-03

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


## [1.8.2] — 2026-08-31 — Note Expression tip title matches the caption

Defects found by reading the French against the code. Stage O of the repo-wide
i18n rollout (quick task 260826-ieq, batch O4).

### Fixed

- **item 61 — `note-expression-toggle` hover-help title:** the tip opened as
  "Note expression" while the caption under the toggle (`label.noteExpression`),
  the host-visible parameter name (`PluginProcessor.cpp` `"Note Expression"`)
  and the VST3 feature itself are "Note Expression" — one control, two
  renderings. The title is now "Note Expression" (`i18n.js`,
  `'note-expression-toggle'.en.t`). The French title and caption already agreed
  with each other (both "Note Expression"), so no French byte changed and
  `reviewed: true` stands. English copy changed: 1 title. No DSP, CSS, key,
  binding or parameter changed — the 21 render-harness goldens reproduce
  byte-identical.

## [1.8.1] — 2026-08-31 — French copy revised

French copy revised. Stage N of the repo-wide i18n rollout (quick task
260826-ieq) — a second reading of every French entry against the suite glossary
(`scripts/i18n-fr-glossary.js`) and the ten mechanical checks in
`scripts/i18n-fr-lint.js`. No English copy, key, binding, selector or exemption
changed; `reviewed: false` still stands on all 103 entries, because that flag
means a native speaker read them and none has.

### Changed

- **47 of 103 French entries revised** against the suite glossary and lint,
  taking this plugin from 70 lint findings to 0 under `--strict`. 17
  terminology, 22 typography, 4 grammar/agreement, 3 meaning, 1 flag. The
  visible ones: **Extinction / Chute → Relâchement / Relâch.** (one control had
  two French names, and the glossary forbids both words), **Dosage → Mix** on
  the body-mix knob and its tip, **Fréquence → Vitesse** and **Ampleur →
  Profondeur** on the vibrato and LFO pairs, **Satur. → Saturation** (the root
  fits — the file's own 66 px claim measured 55.00 in a 62 px cell), and the
  shared tuning-panel notice moved to **Échec du chargement du panneau
  d’accord.**, the form O-Bassoon, O-Bowed, O-Reed and O-Wind already ship.
- **Typography throughout the French**: straight apostrophes → typographic
  (`l'archet` → `l’archet`, 48 of them), and a no-break space before every `;`
  and between every number and its unit (`1,5 m/s`, `880 Hz`, `−60 à +12 dB`).
- **Four sentences corrected against their English**: a dangling modifier in the
  bow-pressure tip, an intransitive *replier* in the stereo-width tip, *plus de
  poitrine* → *plus de coffre* for "more chest", and the bow-noise bed now
  *court sous le son* rather than merely accompanying it.
- **`<html lang>` now follows the language selector** (canon change, all
  plugins), so assistive technology reads the page in the language it is
  displayed in.

## [1.8.0] — 2026-08-27 — The PAGE speaks French, not only the hover help

Canon v2 of the suite-wide i18n retrofit (quick task 260826-ieq, Stage I).
O-Contrabass is the sixth plugin on canon v2 and the first outside the five
that already shipped tooltips. It gains BOTH halves in one release: its 44
hover-help tips move out of the markup into a copy table, and its 52 page
labels, 6 accessible names and 2 script-written captions are localized with
them. Splitting them would have shipped a half-localized plugin twice.

### Added

- **`Source/ui/public/js/i18n.js`** — 46 tooltip entries (44 moved verbatim
  from `index.html`, plus the two new settings controls), 57 LABELS keys,
  46 TIP_BINDINGS and a 30-entry reasoned `I18N_EXEMPT`. English was MOVED,
  not rewritten: every `en` string was extracted mechanically and compared
  back byte-for-byte, with HTML entities decoded to the characters they named
  (`&beta;` → β, `&mdash;` → —) because `setAttribute` and `textContent` do
  not decode entities. **All 103 French entries are machine drafts flagged
  `reviewed: false`. No native speaker has read one.**
- **A settings gear in the header**, replacing the v1.7.0 "?" in the same slot
  and inheriting its 26 px circle, so the header silhouette is unchanged. It
  opens a popover written in the preset menu's own dark vocabulary — the same
  `#4A3226 → #3E2A20` gradient, rule and radius — carrying a language selector
  and the hover-help toggle, which MOVED in rather than being duplicated.
- **Interface-language persistence.** `getUiLanguage` / `setUiLanguage` take
  the native-fn bridge from 34 to 36. The choice rides the session as a root
  XML attribute beside `tooltipsEnabled`, deliberately NOT as an
  `AudioParameterChoice`: it must not appear in an automation lane and a preset
  must not be able to change which language somebody reads.
- **`tests/i18n-states.json`** — drives the settings popover open and the
  hover-help toggle lit, which is what takes the label gate's measured coverage
  to 52 of 52.

### Fixed

- **The header row had NO slack, in English, since the tab strip was added.**
  `.header-spacer` rendered 0 px wide and the 300 px preset readout was being
  flex-shrunk to 250.2 — it had never once rendered at its authored width.
  French did not cause that; French exposed it, by needing 35.3 px more for
  PRINCIPAL/ACCORD and taking it out of the readout, both nav arrows, the whale
  and the brand line. The readout is pinned at 180 px and the tab buttons at
  100 px, so the row now has real slack in both languages. The longest factory
  preset name, "Cinematic Bass Sustain", measures 135 px inside it.
- **`ui_frontend_check.js` §6 certified a silent 404.** Its resource-provider
  scan enumerated three import SHAPES — a double-quoted `src=`/`href=`, a
  dynamic `import()` and a namespace `import * as`. A NAMED import is a fourth,
  so it counted 4 references where the page has 5 and reported PASS over a file
  with no `getResource()` branch — the blank-UI failure the assertion exists to
  prevent. It now matches any module specifier in either quote style, and
  asserts the derived set is non-empty. Proven both ways: with the old scan
  restored AND the branch deleted, it goes silent.
- **The Active Strings readout said "4 of 4" in French.** "of" is a connective
  word, not a unit symbol, so D-03 does not cover it. The number stays a number
  and is substituted as `{n}`; only the connective is localized.
- **The Tuning tab's load-failure notice was an untranslated `innerHTML`
  string literal** with an inline style. It is a keyed element built with
  `createElement` + `setLabel` now, and its presentation moved to
  `.tuning-load-error`.

### Changed

- Six panel captions were split into their own `<span>` beside the Roman
  numeral, and the drone caption into two spans either side of its authored
  `<br>`: `applyLabel()` writes `textContent`, which would delete an element
  child — silently, and in English too.
- Ten containers pinned to the wider language, every one measured rather than
  guessed: `.tab-btn` 100 px (MAIN 64.3 / PRINCIPAL 98.2), `.preset-save-btn`
  66 (SAVE 52.5 / ENREG. 64), `.strip-field > .strip-field-label` 98 (Tuning
  System 80.3 / Système d'accord 97.5), `.scl-btn` 98 (81.8 / 97.5),
  `.sec-body .sublabel` 93, `.sec-expression .sublabel` 108, and
  `.panel-label > span:first-child` given the remaining space instead of being
  shrink-to-fit. Nine of these change English geometry too — D-04 sizes French
  rather than shrinking it, and the only box two languages can share is the
  wider one.
- **One French string was SIZED**, recorded at its entry: the Schelleng
  sublabel is `point de fonctionnement`, not `point de fonctionnement de
  l'archet`. The full form is 156.3 px beside a 167.4 px title in a 314 px
  panel head, which wrapped to two lines and pushed the canvas down 11 px. The
  panel is already titled "Diagramme de Schelleng", so "de l'archet" said twice
  what the title says once.
- Native `title=` attributes: there were none to delete. The page had zero.

### Verified

- `check-i18n --strict-v2` passes repo-wide — **6 canon v2, 0 canon v1**.
- `check-ui-labels` — 52/52 labels measured across 3 states, **zero non-label
  geometry shifts**, 6/6 keyed attributes change language.
- `ui_frontend_check` — all checks pass, bridge 36 ↔ 36.
- `boot-all-uis` — 41/43 clean, unchanged; O-Contrabass `title=0 aria=6 i18n=52`.
- **All 21 render goldens byte-identical.** No DSP was touched.
- `auval -v aumu OCbs OuDv` — AU VALIDATION SUCCEEDED. Bundle reports 1.8.0.
- `i18n_jsSize` 43114 == `wc -c` — the retrofit reached the binary.
- 29 negative controls, 29 fired.

### NOT verified

- **The C++ language round-trip has not been run in a DAW.** It is reasoned
  from source, exactly as on the five plugins before it. Same for the
  hover-help toggle it sits beside.
- No human has seen the French UI. All geometry is headless Chromium on macOS;
  Windows/WebView2 font metrics remain a named deferral, blocked on hardware.
- The Tuning tab is rendered by the shared `scala-tuning-engine` module and is
  **NOT localized** by this release. Its panel is English in both languages.
- The Standalone `.app` is stale — `build-and-install.sh` builds VST3 + AU only.

## [1.7.2] — 2026-08-20 — Tuning tab restored to the 3-column layout

### Fixed

- **Tuning tab layout was scrambled**: the Circle/Polar/Matrix/True Keys/
  Rotation buttons rendered as five page-height columns across the middle of
  the tab, the scale visualization was squeezed into a small card at the far
  right, and the Tuning Library / A4 REF / Stretch / file-button stack wrapped
  onto a second row down the left edge. Root cause: shared-module bug, not
  plugin code. `scala-tuning-engine` v3.0.0 (`js/tuning-panel.js` +
  `snippets/tuning-panel.css`) emits **four** direct children under the
  3-column `.tuning-panel` grid — the O-Bells `.tuning-center-column` wrapper
  that groups the viz-mode toggle with the viz container was never backported,
  and the CSS has no grid-placement rules, so grid auto-placement scattered
  the children (toggle → 1fr center cell stretched to row height, viz → 200px
  right cell, controls panel → row 2 left cell).
  - Fix (module v3.0.1, propagates to every consumer at its next rebuild —
    O-Wind, O-Bowed, O-Reed, O-Bassoon reference the same canonical files):
    the JS template now matches O-Bells' proven structure — exactly three
    grid children (`.tuning-intervals-column`, `.tuning-center-column`,
    `.tuning-controls-panel`) — and the CSS gains the two column-wrapper
    rules. The former `.tuning-viz-container` wrapper class (referenced by
    no stylesheet) is renamed `.tuning-intervals-column`.
  - No C++, DSP, or parameter change — UI resources only; the plugin
    rebuild re-embeds the corrected module files via BinaryData.

## [1.7.1] — 2026-08-20 — VU meter reads program level (0 VU = −18 dBFS)

### Fixed

- **Output-section VU meter never moved.** Root cause: calibration, not
  wiring. The C++ → JS `vuLevel` feed (post-limiter/post-gain RMS in true
  dBFS) and the JS listener were both correct — verified end-to-end against
  the browser shim — but the face maps −20..+3 dB directly onto dBFS, and the
  instrument's real program level never reaches that window: the max-sustain
  reference render (`e1-max-sustain.wav`, velocity 0.7, OUTPUT_GAIN 0 dB)
  peaks at −23.3 dBFS with −29 dBFS RMS, so the needle sat pinned at the
  −20 rest stop for everything the synth can produce.
  - Fix (UI-only, `index.html`): 0 VU is now referenced to **−18 dBFS RMS**
    (EBU R68 alignment level) — `VU_REF_DBFS = -18` applied at event receive.
    Max-sustain now reads ≈ −11 VU, multi-string fortissimo approaches 0 VU,
    and +12 dB of OUTPUT_GAIN can push into the red — the face finally spans
    the instrument's usable range.
  - Receive-side clamp at the −20 face floor: silence is −80 dBFS, and
    without the clamp the needle ballistics ease toward −62 VU off-face,
    making the next note's rise start seconds late.
  - VU tooltip now states the reference ("0 VU = −18 dBFS RMS").
  - No DSP or bridge change — goldens-safe; the payload stays true dBFS.

## [1.7.0] — 2026-08-20 — hover-help tooltips ("?" toggle) + one-line title

### Added

- **Hover help with a "?" toggle** (header, right of the tab strip). Ported
  from O-Bitrot v1.12.0 — the verified measure-then-pin tooltip placement
  (`pattern_fixed_tooltip_shrink_to_fit_edge`). Every control on the Main tab
  and the header carries a `data-tip-title`/`data-tip` pair; tips show after a
  350 ms dwell, prefer above the control, clamp to the viewport with the arrow
  still tracking the anchor, and hide on any pointer-down so they never hang
  over a knob mid-drag.
  - The toggle's own tip is `data-tip-always` so the control that turns help
    back on can always explain itself.
  - Preference persists with the session: `setTooltipsEnabled` /
    `getTooltipsEnabled` native fns (bridge surface 32 → 34, parity gate in
    `tests/ui_frontend_check.js` updated) → `std::atomic<bool>` on the
    processor → root XML **attribute** in get/setStateInformation. An
    attribute, not a ValueTree property, because the ValueTree XML round-trip
    rebuilds properties as strings and a typed guard on restore would never
    fire (`critical_valuetree_xml_roundtrip_loses_type`). The page PULLS the
    value at init (never pushed — the O-FreqPulse WR-01 race).
  - The five old native `title=` attributes (preset bar, Load .scl) were
    converted to `data-tip` so no control shows two competing tooltips.

### Fixed

- **Header title wrapped to two lines** ("O-" / "CONTRABASS"). Root cause:
  `.plugin-name` is a flex item of `.preset-bar` with no `white-space` rule,
  so flex shrink-to-fit took it to min-content and the browser broke the line
  at the hyphen. Now `white-space: nowrap` + `flex-shrink: 0`; the header's
  `flex: 1` spacer absorbs the reclaimed width, so nothing else moves.

## [1.6.0] — 2026-08-20 — 10 new factory presets + preset browser dropdown

### Added

- **Two new 5-preset factory banks** (20 factory presets total):
  - *Expressive* (bowing techniques): Sul Ponticello Bass, Sul Tasto Bass,
    Overpressure Scratch, Flautando Bass, Espressivo Bass.
  - *Texture* (sound design): Glass Drone, Quarter-Tone Drone, Tectonic Sub,
    Warped Tape Bass, Whisper Pad.
  - Authored in engineering units and converted through each param's
    `NormalisableRange` (skew-safe, same path as the v1.0 banks). Texture-bank
    presets carry explicit `TUNING_SYSTEM`/`NOTE_EXPRESSION` like the Drone
    bank; `STRING_TENSION` remains omitted (v1.1 deferral). All names sort
    after "Cinematic Bass Sustain", so the default landing preset is unchanged.
    The version bump re-seeds factory presets on first instantiation
    (`.factory-version` sentinel).
- **Preset browser dropdown** — clicking the preset-name display (which was
  already titled "Preset browser" but did nothing) now opens a styled dropdown
  of all presets (factory + user); clicking an entry loads it. The list is
  rebuilt from the preset-manager module on every open, rendered as ONE FLAT
  LIST in the C++ order — the ◀/▶ buttons walk that same flat list, so
  grouping/sorting in the menu would desync them (known regression pattern).
  Frontend-only: uses existing module methods, native-fn bridge surface
  unchanged at 32.

### Testing

- DSP untouched — 19 render goldens must remain byte-identical.
- `ui_frontend_check` bridge-surface gate (32 = 32).
- Build + auval + install via build-and-install.sh.

## [1.5.0] — 2026-08-19 — bow noise made realistic (pitched, jittered, body-colored)

User report: "the noise part of the sound doesn't come off as realistic sounding."

### Root cause

The bow noise never touched the instrument. It was band-passed white noise
(700/1500/3000 Hz) summed into the output **after** both the waveguide string and
the body resonator — an uncorrelated hiss layer pasted on top of the tone. Real
bow noise originates at the bow-string contact and is comb-filtered by the string
(pitched at f0 harmonics) and colored by the body. Two secondary defects: the
slip-burst envelope retriggered *exactly* every period at *identical* amplitude
(a metronomic buzz), and the static noise spectrum ignored the played note.

### Changed — `BowNoiseGenerator` (Source/DSP/BowNoiseGenerator.h)

- **Pitch-synchronous comb filter**: feedback comb tuned to the tracked
  fundamental (loop gain 0.85, one-pole ~4 kHz damping in the loop,
  ≈ unity-RMS normalisation, 70/30 pitched/raw blend). The hiss now sings at
  harmonics of the played note.
- **Jittered slip bursts**: re-trigger period wanders ±4% and burst amplitude
  ±30% per event, from a *second* deterministic RNG stream (event-rate draws,
  sample-position determined — block-size invariance preserved; one stream per
  phase per pattern_rng_stream_interleave_blocksize).
- `prepare()` is no longer `noexcept` (allocates the comb delay buffer;
  prepare-time only, never on the audio thread).

### Changed — noise routing (Source/BowedContrabassVoice.cpp)

- Noise now sums **before** the body resonator (Step 8/9 swapped), so it picks
  up the same body coloration as the string signal.
- +12 dB (`4.0×`) pre-body makeup at the sum site: the body's wet bank tops out
  at 1.2 kHz, so the noise bands survive mainly via the `(1−mix)·dry` path — a
  −14 dB hit at default MIX=0.80 the old post-body sum never saw. Measured on
  the string-A render: 700–3000 Hz restored to within +0.8 dB of v1.4.0;
  3–6 kHz −3.0 dB / 6–12 kHz −4.8 dB remain by design (comb damping taming the
  formerly over-bright hiss). Overall RMS unchanged (−26.4 dBFS both).

### Compatibility

No parameter, state, or preset format changes — `BOW_NOISE` range and preset
values unchanged; sessions and presets load as-is. **All 20 render goldens
re-baselined** (`reproduce-goldens.sh --regenerate`) — the noise path is audible
in every render at the default BOW_NOISE=0.35, so byte-drift is the intended
outcome of this change, not a regression.

## [1.4.0] — 2026-08-13 — legato string changes speak too (crossfade-seed carve-out removed)

Removes the v1.2.0 "don't seed across a string crossfade" carve-out. Notes that land
on a freshly-crossfaded string are now **13.2 dB louder** and their own fundamental
**26.0 dB louder**, and they are *better* in tune, not worse. **All 20 pre-existing
render goldens are byte-identical** — the carve-out was unreachable in every one of
them, which is the whole story.

### Fixed — a carve-out justified by a measurement that never ran

`noteStarted()` skipped `seedFundamental()` whenever `needsCrossfade` was true. The
stated reason was that seeding into a crossfade window "superimposes a fresh
full-amplitude fundamental on a decaying neighbour a few semitones away", citing a
`microtonal-scala` segment that read 230 cents. Both halves were wrong:

1. **The calibrating probe never executed the branch.** `needsCrossfade` requires
   `activeStringIndex >= 0`, and every note-on in `28:1.5,33:1.5,38:1.5,43:1.5,28:1.5`
   landed on a *fresh* voice. Instrumented with the new liveness counter, that
   sequence reports **0 crossfades across 5 note-ons** — and under v1.2.0 its 5th
   note-on was dropped outright by the voice-allocation bug fixed in 1.3.0. What the
   230 cents actually measured was four ringing strings summing, not a retrigger.
2. **The 230 cents was an estimator artifact.** Autocorrelation on a harmonic bowed
   string peaks nearly as strongly at `2T` as at `T`; an unconstrained search reports
   a spurious ≈−1200 cents. It reproduces in *both* arms of the A/B and vanishes once
   the search is constrained to ±6 semitones.

Reaching the path at all is subtle: JUCE's voice-stealing heuristic hands a recycled
voice back the pitch it last played, so any repeating passage yields
`newStringIndex == activeStringIndex` and no crossfade. It takes filling the 4-voice
pool on one string and then leaping to another.

Measured that way, over 5 string pairs (E→G, G→E, E→D, D→A, A→G):

| crossfaded note | carve-out (v1.3.0) | seeded (v1.4.0) |
|---|---|---|
| RMS | −43.1 dBFS | **−29.9 dBFS** |
| level at own f0 | −60.8 dBFS | **−34.8 dBFS** |
| max pitch error | 6.7 ¢ | **1.1 ¢** |

Unseeded, the new string is so quiet that the segment's pitch tracks the *outgoing*
string — segment 5 of the first probe measured 49.03 Hz for a note played at 98 Hz,
which is the previous note (MIDI 31 = 49.00 Hz) still ringing. That is the actual
audible defect the carve-out caused: a legato string change did not speak.

- `BowedContrabassVoice::noteStarted()` — seeds **every** note-on; the
  `if (! needsCrossfade)` guard is gone.

### Added — `--crossfade-seed` render golden (21st)

A probe that genuinely reaches the legato string-change path, with a **liveness gate**:
it FAILS if `crossfade_note_ons < 5` rather than reporting a confident PASS over a
branch that never ran. Also gates the crossfaded notes at ≥ −36 dBFS RMS, a floor
sitting between the seeded (−29.9) and carve-out (−43.1) populations. Verified
discriminating by negative control: reinstating the carve-out fails the level gate
(0.0088 vs 0.0158) while liveness stays green, so it fails for the right reason.

- New voice counters `seed_applied` / `crossfade_note_ons` are emitted in every
  harness JSON. `note-sequence` and `voice-recycling` both report
  `crossfade_note_ons = 0`, confirming neither ever covered this path.
- `reproduce-goldens.sh` now **hard-fails** on a golden listed in `NAMES` with no
  committed baseline. Previously such an entry was silently skipped while the summary
  still read "all N reproduce byte-identical" — a new golden could look covered while
  contributing nothing.

## [1.3.0] — 2026-08-13 — the instrument keeps speaking (voice release + stealing)

Fixes the plugin going **completely silent after four note-ons** and staying silent for
minutes. Adds a `RELEASE` parameter. Sustain-phase audio is **bit-identical** to 1.2.0;
only post-note-off tails change.

### Fixed — every note-on past the fourth was silently discarded

Two defects compounded, both in voice allocation rather than the DSP:

1. **Voice stealing was never enabled.** `juce::MPESynthesiser` defaults
   `shouldStealVoices` to `false` (`juce_MPESynthesiser.h:317`), and the processor never
   called `setVoiceStealingEnabled`. `noteAdded()` therefore ran
   `findFreeVoice(note, false)`, which returns `nullptr` once all voices are busy — and
   there is no fallback path, so the note-on was **dropped without a trace**.
2. **A voice was never freed.** `renderNextBlock` releases a slot only when the bow is
   inactive and all four strings sit under a `1e-7` energy floor (−140 dBFS). Lifting the
   bow removes the energy *source* but left the loop gain untouched, and that gain floors
   at 0.997 per round trip — about **0.2 dB/s** at E1.

Measured on a single 0.5 s note with a 180 s tail: the string was still ringing at
**−68.5 dBFS after three minutes** and had not freed its voice. With `kNumVoices = 4`,
four note-ons took every slot and the instrument went dead.

Eight repeated E2 notes, per-note RMS:

| note | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| v1.2.0 | .0387 | .0399 | .0304 | .0342 | **.0139** | **.0087** | **.0085** | **.0084** |
| v1.3.0 | .0387 | .0389 | .0381 | .0382 | .0373 | .0410 | .0412 | .0410 |

Notes 5–8 in v1.2.0 are not quiet notes — they are the *decaying tail of voices 1–4*.

- `synth.setVoiceStealingEnabled(true)` — a note-on can no longer be discarded.
- `WaveguideString::startRelease()` / `cancelRelease()` scale the loop gain on note-off
  so the string reaches −60 dB in the configured time. The target is derived from the
  **played frequency** (`g = 10^(-3/(f0·T60))`), because round trips per second scale
  with f0 — a fixed per-round-trip gain would make an E1 release last 2.4× a G2 one.
  Ramped over 30 ms so the bow-lift reads as a gesture. The multiplier is exactly `1.0f`
  while not releasing, which is what keeps sustain bit-identical.
- All four strings are released, not just the active one — a voice that changed string
  mid-phrase leaves the previous one ringing, and one un-damped string pins the slot.

### Added

- **`RELEASE`** (0.05–20 s, skew 0.35, default **2.0 s**) — T60 of the string after the
  bow lifts. Pairs with `INFINITE_SUSTAIN`, which governs decay while the bow is *down*.
  New knob in the **Bow** panel's existing third slot; no panel geometry changed.
  The default is deliberately **not** a no-op: the behaviour it replaces is the defect,
  so sessions and presets saved before 1.3.0 adopt 2.0 s on load.

### Changed — test harness

- **New gate `pass_segmentLevelConsistency`** (min/median segment RMS ≥ 0.50).
  `pass_allSegmentsAudible` was vacuous for this failure: a dropped note still measures
  above its −60 dBFS floor because the previous notes are still ringing, so it returned
  `true` while half the sequence never sounded. Verified in both directions against the
  same binary — v1.2.0 scores **0.2748 (fail)**, v1.3.0 **0.9589 (pass)**.
- **New golden `voice-recycling`** — 8× the same note into a 4-voice pool, so note-ons
  past the fourth must recycle a voice. The existing `note-sequence` golden *cannot* see
  this bug: it plays one note per string, so only its final note-on is dropped and four
  ringing voices mask it (0.671 consistency — a pass). The two scenarios are not
  interchangeable.
- `pass_rmsContinuityAtTransitions` relaxed 0.50 → 0.35. Not a concession: the two
  transitions that were real articulations under *both* versions are unchanged to three
  decimals (1→2: 0.541→0.540, 3→4: 0.571→0.568). Every transition that "worsened" is one
  that previously produced no note at all, so the old bar was set partly by non-events.

### Validation

- **20/20 render goldens** reproduce byte-identical (19 re-baselined + 1 new).
- **Sustain phase provably untouched:** on `string-A` (60 s sustain, 5 s release) the
  first differing sample vs the v1.2.0 golden is **2646002**, and note-off is at sample
  2646000 — the entire sustain phase is bit-identical, with the change beginning two
  samples later (oversampler latency).
- `auval -v aumu OCbs OuDv` **SUCCEEDED**; pluginval `--strictness-level 10` **SUCCESS**
  on 3 consecutive runs of the same binary.

### Known gaps

- Not yet re-checked in Logic or Dorico — the four human gates carried forward from
  Stage 4 still stand.
- The v1.2.0 "don't seed across a crossfade" carve-out was calibrated on the 5th segment
  of the `microtonal-scala` probe. On a *fresh* voice `activeStringIndex < 0`, so
  `needsCrossfade` is false — that segment was a dropped note-on, not a retrigger. The
  carve-out was inert in practice before this release and becomes live now that voices
  are recycled. Worth revisiting on its own; deliberately left alone here.

## [1.2.0] — 2026-08-13 — the instrument speaks (note-on string seed)

Fixes the long-standing "sometimes it sounds, sometimes it's silent" behaviour.
**This is the first release since 1.0.0 that changes audio** — all 19 render goldens
are re-baselined.

### Fixed — notes never spoke at playable lengths

`WaveguideString::trigger()` zeroed both delay rails and seeded nothing, so the
string had to accumulate to Helmholtz motion purely through friction in a loop whose
gain floor is 0.997. Loudness therefore tracked **how long the key was held**, not how
it was played:

| hold | v1.1 | v1.2 |
|---|---|---|
| 0.1 s | −38.7 dBFS (inaudible) | speaks immediately |
| 8.0 s | −22.1 dBFS | — |
| **spread** | **17.6 dB** | **3.1 dB** |

On a real phrase of 0.35 s notes the plugin peaked at **−36.4 dBFS**; it now reaches
**−18.7 dBFS (+17.7 dB)**. Velocity was also nearly inert (1.6× across its whole
range) because it only trimmed bow force into a loop that was still climbing; the
seed is velocity-scaled, so key velocity now sets initial amplitude directly.

- `WaveguideString::seedFundamental()` lays one period of the fundamental across the
  round trip at note-on, amplitude `kSeedGain · velocity · bowSpeed` (`kSeedGain = 1.5`,
  chosen by ear from a rendered A/B set). Deterministic single period rather than a
  noise burst: noise needs an audio-thread RNG (breaks block-size invariance) and adds
  a chiff a bow attack should not have. Endpoints are zero-valued, so no click.
  Attack transient is 2.08× peak-over-sustain vs 1.95× unseeded — essentially
  unchanged, while hold-dependence drops 17.6 dB → 3.1 dB.
- **Rails are pushed AND popped in lockstep.** `juce::dsp::DelayLine` keeps
  independent read/write pointers and `pushSample()` advances only the write pointer,
  so filling a rail with bare pushes adds N samples to the effective delay. That
  detuned the string 2–3 semitones and broke every pitch gate (vibrato read 306¢ and
  20.4 Hz). Popping in lockstep preserves the configured delay.
- Measured DSP stability **improves**: 66/108 → 88/108 matrix cells. The unseeded
  build failed 42 cells because notes never settled — the same defect users heard.
  All 108 cells are NaN-free and peak-clean; the 20 remaining failures are
  `clickFree` at BOW_PRESSURE = 7.0, where a real string goes raucous above
  Schelleng's maximum bow force.

### Fixed — the stability matrix could not detect a stability regression

Each of the 108 cells computed `pass_combo = … && pass_blockTime`, putting **wall-clock
timing inside the DSP stability verdict**. Three consecutive runs of the same binary
returned passCount **97 / 102 / 98**. R36b had already relaxed the threshold 5.0× →
50.0× on the stated grounds that btRatio "is dominated by OS scheduling noise, not DSP
stability"; this completes that reasoning by removing it from the verdict entirely.
Stability is now deterministic (102/102/102 on repeat runs); timing is still measured
and reported as `blockTimePassCount`, explicitly outside the verdict. Applied to the
36-cell sub-harmonics matrix for the same reason.

### Fixed — `pass_rms` compared sustain against the release tail

`rmsFinal` used `totalSeconds`, which on a 60 s sustain + 5 s release lands **inside
the release tail**, so the ratio compared mid-sustain against a decaying tail. It
passed in v1.1 only because the instrument was broken — notes were still ramping at
s5–s6, so `rmsMid` was as anemic as the tail. Once notes speak, a released string is
legitimately ~15 dB down (string-A: mid 0.0535, tail 0.0093 → ratio 0.17), tripping
`pass_rms` across nearly every sustained mode. Now measured sustain-to-sustain.

### Added — harness bow-operating-point overrides

`--bow-speed` / `--bow-pressure` / `--bow-position` in engineering units, converted
through each parameter's own `NormalisableRange` so the 0.5 skews are handled by the
range rather than re-derived. Added because the Schelleng playable region
(`F_min ∝ v_b / β²`) was unmappable without them. Also `reproduce-goldens.sh
--regenerate`, driven from the same NAMES/INVOCS arrays as verification so a
re-baseline can never drift from the invocations it verifies.

### Known issues

- **The microtonal probe's final segment is unreliable, in both tunings.** v1.0
  shipped `microtonal-12tet` segment 5 at **386.8¢** and called it PASS — the
  tolerance is only enforced when `tuningSystemArg == "scala"`, so 12tet could never
  fail on pitch. v1.2 reads 344.77¢ there (improved) and 230.49¢ on scala (v1.0:
  26.42¢, itself already past the 10¢ tolerance while its golden recorded
  `pass_pitchAccuracy: true`). Pre-existing probe defect, magnitude shifted by the
  seed; almost certainly the analysis window running past the sequence end, the same
  out-of-domain class as the `rmsMid` bug. **Not root-caused — the instrument is in
  tune on segments 1–4 (≤0.5¢) and `microtonal-12tet` / `microtonal-mpe` /
  `note-expression` all pass.**
- Legato string changes are **not** seeded (`needsCrossfade`), so they keep the v1.1
  onset; the outgoing string covers the transition.

## [1.1.0] — 2026-08-12 — v1.1 measurement correction (DSP-07/08/09)

Closes the three v1.1 DSP deferrals — **by fixing the measurements, not the DSP.**
Investigation established that two of the three "DSP defects" were harness bugs and
the third had an unreachable acceptance bar. **No audio-path source changed: all 19
render goldens remain byte-identical** and the frozen-DSP invariant holds end to end.

### Fixed — DSP-09: vibrato depth was a meter artifact, not a transfer deficit

`peakDepthCents` read 7.42¢ against a 12¢ setting, and `NOTES.md` prescribed
"tune the VIBRATO_DEPTH→peakDepthCents transfer" to land in `[10,14]`. That would
have driven **real vibrato to ~19.4¢ to satisfy a broken meter.** The DSP was correct
throughout — `kVibFactorScale = -ln(2)/1200` is exact.

- `kAcWindowSize` **4096 → 1024**. Autocorrelation correlates `[s, s+N)` against
  `[s+tau, s+tau+N)`, spanning `N + tau ≈ 5166` samples = **117 ms**, against a
  200 ms vibrato cycle — averaging pitch over 58.6% of a cycle. Proven by holding
  the stimulus at 5 Hz and sweeping only this constant: **4096→7.42¢, 2048→10.70¢,
  1024→11.18¢**, converging on the true 12¢ as the span → 0.
- `perCycleDeltaCents` stride **28 → derived** (`kHopsPerVibCycle`). 28 hops is
  162.5 ms against a 200 ms cycle, so it walked through the vibrato phase and emitted
  sign-flipped values (v1.0 golden: `+7.07, +7.05, −0.76, −6.50, −3.44`) that read as
  instability but were pure aliasing. Now reads `7.53, 9.87, 9.97, 9.88, 6.79, 5.08`.
- Peak-swing window **36 hops → `kHopsPerVibCycle + 2`**. The old comment claimed
  "≈3 vibrato cycles (600 ms)"; 36 hops is actually 209 ms ≈ **one** cycle.

`pass_vibratoDepthInRange` now **true** at 11.18¢; mode status FAIL → PASS.

### Fixed — DSP-08: breathing metric could not see the LFO it gated on

`pass_breathingAudible` gated on `rmsByDecadePeakToPeakPct`, which buckets a 60 s
sustain into 10 decades — **6 s per bucket against a 3.33 s LFO period**, averaging
~1.8 full cycles so the modulation cancels. Its 0.694 was the drone's monotonic
build-up (decades rise 0.0263→0.0602 strictly), so the gate passed **without ever
measuring breathing.** The documented symptom ("15.7% vs 20% target") does not
reproduce at all.

- Added `lfoBreathingDepthPct` — windows of ⅛ LFO period, depth per period as
  `(max−min)/max`, reduced by **median** across periods so build-up cannot inflate it.
- Gate moved onto it at the unchanged 0.15 bar. **Real breathing measures 0.4524**,
  comfortably past the 20% architectural calibration target the LFO was assumed to miss.

### Changed — DSP-07: acceptance re-specified to a reachable metric

`subharmEnergyRatio ≥ 0.40` is **not reachable at the plugin output** and was never
a retune problem. The 0.40/0.358/0.241 figures come from RESEARCH §18.3/§18.5, which
measured **pre-port and pre-body**; the gate evaluates **post-body**, downstream of a
resonator whose lowest mode is 60 Hz (`BodyResonator.h:85`) plus a 35 Hz one-pole HP
(`BodyResonator.cpp:62`) — together attenuating 20.60 Hz by ~13 dB relative to
41.20 Hz before measurement. Coefficient sweeps confirm a reachable maximum of
**~2e-04, three orders of magnitude short**:

| coefficient | swept | result |
|---|---|---|
| `kForceBoost` | 0.8 → 12.0 | **bit-identical** — Schelleng ceiling pins `F_bow`; a dead knob |
| `kV0Reduction` | 0.5 → 0.95 | **bit-identical** — `kV0Floor=0.005` clamp binds; a dead knob |
| `kFmaxScalar` | 0.95 → 20.0 | saturates at 1.99e-04 by ~3.0; degrades `peakOverFloor` 3.02→1.61 |

The committed baseline note claiming `0.241 at SUB_HARMONICS=0` also does not
reproduce — measured directly it is **6.38e-05**, the same order as the engaged
value, which is precisely why the ratio cannot discriminate.

- Acceptance moved to **`subharmPeakOverFloor ≥ 2.5`** (soft band 2.0–2.5), a local
  signal-to-floor measure at f0/2 so the shared output-chain attenuation divides out.
  It tracks the feature properly: **1.888 disengaged → 3.019 engaged.**
- **No DSP coefficients changed.** A `kGapWiden` sweep on the corrected metric shows
  the shipped 0.25 already at the optimum (0.0→1.367, 0.10→1.506, **0.25→3.019**,
  0.50→2.001); response near it is chaotic (0.22→3.367, 0.28→2.025), so chasing
  ~12% would overfit one note and one operating point.

`pass_subharmAudible` now **true** at 3.019; mode status FAIL → PASS.

### Fixed — mis-scoped and stale-documented gates

- **`rmsContinuity` per-mode thresholds.** A minimum-adjacent-window-ratio gate at
  ≥0.90 is a steady-state measure; it was applied to modes that modulate amplitude by
  design. slow-lfo **0.85** (92.9 ms window = 2.79% of a 3.33 s cycle, so ±60% bow-speed
  modulation moves ~10.5% between adjacent windows), vibrato **0.75** (92.9 ms against a
  200 ms cycle = 46.4%, so adjacent windows sample near-opposite phases). v1.0 already
  shipped 0.85 for macro-sweep on this exact reasoning. Real dropouts drive the ratio
  toward 0, so click detection is preserved.
- **`rmsMid` domain guard.** The window was hard-coded to seconds 5–6; `--vibrato`
  renders 3 s total, so it clamped to an empty span, returned 0, and tripped the
  "engine never started" branch on a healthy render. Falls back to the middle second
  of the actual render below 6 s; longer renders are untouched.
- **Header pass-condition block corrected** to match the enforced code: depth band is
  `[9,14]` not `[10,14]`, onset `[800,1200] ms` not `[800,1000]`. This drift is what
  sent the v1.1 plan chasing phantoms in the first place.

### Fixed — build: plugin version never reached the bundle

`juce_add_plugin` carried **no `VERSION` keyword**, so the artefact reported JUCE's
1.0.0 default — v1.0.0 was correct only by coincidence and any bump would have been
silently discarded. (`PLUGIN_VERSION` is *not* a JUCE keyword.) Added `VERSION 1.1.0`;
verified `CFBundleShortVersionString` = **1.1.0** in both the VST3 and AU bundles.

## [1.0.0] — 2026-07-15 — first release (engine + WebView editor + polish)

First shipped product version. Stage 4 (Polish) adds factory presets, the Dorico
distribution bundle, the Windows/pluginval CI gate, and the PERF-02 benchmark on top
of the Stage-2 DSP engine and Stage-3 WebView editor. **DSP is frozen** — Stage 4
wrote parameter state + docs + distribution artifacts + tooling only. Validated:
**19/19 render goldens byte-identical**, `auval -v aumu OCbs OuDv` **SUCCEEDED**,
pluginval `--strictness-level 10` **SUCCESS** (macOS), **PERF-02 0.59% / 0.65%
CPU/voice** (44.1 / 48 kHz, 256-block, defaults; budget 5%).

### Added — Stage 4: Polish

- **Factory presets (FUNC-04):** 10 presets seeded to
  `~/Library/O-Contrabass/Presets/Factory/` on first run, authored in engineering
  units and converted skew-safe through each param's `NormalisableRange`
  (`convertTo0to1` — BOW_SPEED / BOW_PRESSURE / BRIGHTNESS / VIBRATO_ONSET are
  skewed). Orchestral bank — **Cinematic Bass Sustain** (default landing preset),
  Section Bass, Solo Arco Bass, Pianissimo Bass, Forte Bass. Drone bank — Infinite
  Drone, **Just-Intoned Drone** (7-limit `DETUNE_A=+204 / D=−14 / G=+182`),
  Scordatura Bass (C–G–D–A fifths), Sub Drone, Dark Pad Bass. Drone presets carry
  explicit `TUNING_SYSTEM`(12-TET) / `NOTE_EXPRESSION` so the preset-load tuning
  reset can't clobber intent; per-string pitch rides the independent `DETUNE_*`
  params. `STRING_TENSION` intentionally left at its inert 0.5 default (v1.1).
- **Dorico Playback Template bundle (COMPAT-02):** `Resources/dorico/` — single-
  family `.doricolib` + `endpointconfig.xml` + `playbacktemplatespec.xml` for
  microtonal VST3 Note Expression playback (one sustained-arco `pt.natural`
  technique; **load-bearing** top-level `<pitchBendRange>2` +
  `<microtonalPlaybackMethod>kVST3NoteExpression`; `kNoteVelocity` dynamics) plus
  `INSTALL-DORICO.md` / `SMOKE-TEST.md` (P0 = TC-4 24-EDO quarter-sharp) and a CMake
  `install(DIRECTORY …)` rule. Ships dev-branded (`OuDv` / `-dev`); release-GUID
  swap documented.
- **Windows cross-platform gate (COMPAT-01):** `workflow_dispatch` validate-only
  path in `.github/workflows/build-and-release.yml` builds a single plugin and runs
  `pluginval --strictness-level 10` on `windows-latest` **without publishing a
  Release** (log uploaded as an artifact; skips macOS + release jobs on that path).
- **PERF-02 benchmark:** isolated `--perf` render-harness mode
  (`--sample-rate` / `--block-size`, RTF + CPU%/voice); measured **0.587% @44.1 kHz,
  0.652% @48 kHz** (256-block, defaults). The golden gate is WAV-sha256-only, so the
  timing additions cannot perturb the 19/19 invariant.

### Stage 3: WebView GUI

Full WebView editor from finalized mockup v1 (1000×650 fixed, parchment/naturalist
house style). Validated: **19/19 render goldens byte-identical** (GUI touched zero
signal-path arithmetic), `auval -v aumu OCbs OuDv` **SUCCEEDED**, pluginval
`--strictness-level 10` **SUCCESS**, native-fn bridge gate clean (32 JS = 32 C++,
`tests/ui_frontend_check.js` 14/14 PASS).

### Added

- **WebView editor (Phase 3.1):** 31 parameter bindings (29 WebSliderRelay +
  WebComboBoxRelay + WebToggleButtonRelay) with locked member order
  relays → webView → attachments; bare-path resource provider; skew-correct
  dblclick-reset via `getParameterDefaults`; readouts from `getScaledValue()`.
- **Preset bar (D6):** preset-manager v1.0.4 via canonical CMake include +
  canonical `js/preset-manager.js` (10 native fns). Tuning-engine state (intervals,
  scale name, tonic, octave stretch) round-trips through user presets AND DAW session
  state (`getStateInformation` now routes through `OuariconPresetManager::getStateAsXml`;
  backward compatible with pre-Stage-3 plain-APVTS session XML).
- **Full Tuning tab (D3 — user scope expansion):** shared `tuning-panel.js` v3.0.0
  behind a Main/Tuning tab bar in the 42 px header — intervals table, embedded tuning
  library (period-intact loads), scale generators (EDO / harmonic series / rank-2),
  .scl/.kbm round-trip, octave stretch, HTML export; 20 native fns. Panel receives the
  `Juce` ES-module namespace (never `window.__JUCE__`). REFERENCE_PITCH ↔ panel
  masterTune coherence: the APVTS param is the single source of truth (`setMasterTune`
  routes through the param; the engine's own masterTune stays 440 by design — the
  voice applies the refPitch/440 ratio itself).
- **Real visualization feeds (Phase 3.3):**
  - `vuLevel` — post-limiter/post-gain RMS dB from a read-only relaxed atomic stored
    at the END of `processBlock`.
  - `bowState` (D5) — DSP-true effective bow speed/pressure/β (post-LFO/macro/MPE)
    via per-voice relaxed viz atomics; the processor publishes the most-recently-
    started ACTIVE voice (fixes the voice-0 hardcode for viz). JS dot eases to the
    feed when active, falls back to knob values at silence.
  - Body spectrum (R1/D7) — mockup mode table replaced with the BodyResonator truth:
    freqs {60,98,115,175,235,340,700,1200} Hz, Q {14,11,9,8,7,6,5,2.5}, gains
    {−2,0,−1,−3,−4,−5,−7,−6} dB + the exact `recomputeCoefficients()` formulas; pure
    JS recompute, no data feed (reserved `bodyModes` event intentionally unused).
- **Render-harness protection:** `createEditor()` guarded `#if JUCE_WEB_BROWSER`;
  `PluginEditor.cpp` removed from harness sources
  (`pattern_render_harness_breaks_on_webview_editor`). Goldens re-baselined at execute
  START and re-verified at stage exit — byte-identical both times.
- **`tests/ui_frontend_check.js`:** ported from O-MicrotonalSampler v1.23.7 —
  inline-module syntax, bridge closure (32-fn surface), getScaledValue/paramDefaults
  pins, window.confirm ban, resource-provider closure.

### Changed

- **TUNING_SYSTEM choice label "Scala/TUN" → "Scala" (D1):** no TUN parser exists in
  TuningEngine 2.1.0; the picker filter and all UI labels are `.scl`-only for v1.0.
  Choice index mapping frozen (0=Scala, 1=MTS-ESP, 2=12-TET); label is cosmetic.
  AnaMark TUN parser → v1.1 backlog (shared-module upgrade).

### Known-inert

- **STRING_TENSION ships bound but inert (D2, user-confirmed):** state round-trips but
  no DSP consumer. Wiring deferred to v1.1 (activating it changes the default timbre —
  default 0.5 is not a no-op; needs its own goldens re-baseline). See NOTES.md.

### Deferred

- Dorico distribution artifacts (Playback Template / EndpointConfig / .doricolib) →
  Stage 4 packaging (D4). `registry.yaml` module-version refresh (R5) — trust
  per-module `module.yaml` (preset-manager 1.0.4, scala-tuning-engine 2.1.0/js 3.0.0).

## [1.0.0-dev] — 2026-07-08 — Stage-2 DSP code-review resolution

Resolution of `CODE_REVIEW.md` (deep three-subsystem review, 2026-07-08). All
**Critical** and **Warning** findings resolved (16 of 16); Info findings (IN-01..16)
deferred as opt-in cleanups. Validated: 17/17 render-harness goldens reproduce
byte-identical (10 baselines intentionally refreshed for the corrected paths — see
below), `auval -v aumu OCbs OuDv` SUCCEEDED, `pluginval --strictness-level 10`
SUCCESS (Parameter thread safety + Fuzz parameters).

### Fixed — Critical (must-fix tier; applied earlier this session, now recorded)

- **CR-01 — Per-block heap allocation in body resonator (RT-safety).**
  `BodyResonator.cpp` recomputed coefficients every block via the `Ptr`-returning
  `Coefficients::makeBandPass` (heap `new`, 8× per block per voice). Switched to the
  allocation-free `ArrayCoefficients::makeBandPass` `std::array` overload; warm-up
  assignment lands in `prepare()`.
- **CR-02 — Legacy-mode channel range dropped MIDI channel 16 (off-by-one).**
  `juce::Range<int>` is end-exclusive; `Range(1,16)` covered channels 1–15 only.
  Changed to `Range(1,17)` (channels 1–16). `PluginProcessor.cpp`.
- **CR-03 / WR-01 — `MessageManager::callAsync` on the audio thread (RT-safety +
  teardown UAF).** APVTS `parameterChanged` fires synchronously on the setter's
  thread (the audio thread under host automation); `callAsync` heap-allocates a
  message and the captured `this` had no lifetime guard. Replaced with an
  `AsyncUpdater` + `std::atomic<int> pendingTuningChoice`: `parameterChanged` stores
  the choice and `triggerAsyncUpdate()` (RT-safe, preallocated message);
  `handleAsyncUpdate()` applies `setMode` on the message thread; the destructor
  `cancelPendingUpdate()`s. Constructor seeds the initial mode synchronously.

### Fixed — Warning (this pass: WR-02..WR-13)

- **WR-02 — Uncached per-block APVTS lookups.** `processBlock` walked the APVTS
  `std::map` 4× per block for MASTER_SAT_AMOUNT / LIMITER_CEILING_DB / WIDTH /
  OUTPUT_GAIN. Cached the four `std::atomic<float>*` as members, resolved once in the
  constructor. (Numerically identical → golden-neutral.)
- **WR-03 — Master saturator fold-back for |in| > 1.0.** `f(x)=x−x³/3` has
  `f'(x)=1−x²` ≤ 0 for `|x|>1`; the ±1.5 clamp admitted the fold-back region where a
  louder input produced a *quieter*, distorted output. Clamped to ±1.0 (output
  plateaus at ±2/3, monotonic). `MasterSaturator.h`. Golden-neutral for single-voice
  renders (per-voice output is already clamped to ±1.0 upstream).
- **WR-04 — Width > 1 defeated the limiter ceiling.** The chain ran Sat → Limiter →
  Width, so the unbounded M/S side gain (width up to 2.0) pushed peaks back above the
  ceiling the limiter had just enforced (+2·ceiling ≈ +5.7 dBFS at width=2). Reordered
  to **Sat → Width → Limiter → OUTPUT_GAIN** so the limiter is the last dynamics stage
  and genuinely bounds the widened output. `PluginProcessor.cpp`.
- **WR-05 — `mu_s` (static friction) leaked after SUB_HARMONICS returned to 0.** The
  sub-harmonic bias branch widened `mu_s` but only restored it while active; once
  SUB_HARMONICS returned to 0 the branch was skipped and `mu_s` stayed elevated
  (harsher tone) for every subsequent note until `prepareToPlay`. Now reset to the
  bass default (0.85) unconditionally each block, mirroring the unconditional
  `setRosin`. `BowedContrabassVoice.cpp`. Idempotent at the default → golden-neutral.
- **WR-06 — Dispersion coefficient sign-flipped on deeply-bent low notes.**
  `k = k1 + k2·I + k3·I²` has a real zero near I ≈ 2.33 (f0 ≈ 30 Hz), inside the
  playable range; bending the E string toward ~30 Hz drove `−C/k` through a divergence
  → coefficient snapped ±0.99 across blocks → click. Floored `I` at 8 (E1, the
  formula's validity envelope); sub-E1 pitches reuse E1's coefficient.
  `DispersionFilter.h`. No-op at/above E1 → golden-neutral.
- **WR-07 — Pitch drifted sharp at low BRIGHTNESS.** `filterGroupDelay = sr/(2π·f)`
  grew unbounded as brightness dropped, but the bridge-LP pole is clamped to ≤ 0.95,
  so the real group delay saturates at ~19 samples below ~720 Hz — the loop was
  over-compensated (too short) → pitch sharp (~1.3 semitones at BRIGHTNESS=80 Hz on
  E1). Floored the brightness used for group-delay compensation at the pole-clamp
  frequency. `WaveguideString.cpp` (new `bridgeGroupDelaySamples()` shared by both
  compute sites). No-op for brightness ≥ ~720 Hz (incl. 4500 Hz default) → golden-neutral.
- **WR-08 — Slow-bow LFO ran at half the set rate.** The per-block phase delta divided
  the host-rate `numSamples` by the 2× internal rate, halving the increment
  (SLOW_LFO_RATE=0.3 Hz → 0.15 Hz). Now divides by the host rate.
  `BowedContrabassVoice.cpp`.
- **WR-09 — Per-block smoothers ramped 2× too slowly.** `macroSmoothed` and
  `subHarmonicsSmoothed` (voice) and `stiffnessSmoothed` (waveguide) were `reset()` at
  the 2× internal rate but advanced by host-rate step counts, so their 20/30 ms ramps
  took 40/60 ms. Reset all three at the host rate. `BowedContrabassVoice.cpp`,
  `WaveguideString.cpp`. Default-state (macro=0 / sub=0 / stiffness steady) →
  golden-neutral.
- **WR-10 — Effectively monophonic → 4-voice polyphony.** Only one voice was added, so
  a second note-on stole the first — breaking the double-stop drone use case the
  ACTIVE_STRINGS / DETUNE_* / INFINITE_SUSTAIN parameter set is built for. Added 4
  voices (one per EADG string). `PluginProcessor.cpp`. (Improved the `note-sequence`
  acceptance test: transition continuity FAIL→PASS.)
- **WR-11 — MPE legacy-mode-only: documented (no code change).** Decision: keep legacy
  mode for this Stage-2 build; a full MPE zone layout is deferred to Stage 3 when the
  editor can expose MPE configuration. See NOTES.md → Known Limitations.
- **WR-12 — `StereoWidth::reset()` wrong `SmoothedValue` overload.** `reset(1.0f)` bound
  `reset(int numSteps)` (1.0f → int 1), destroying the 20 ms ramp instead of seeding
  width=1.0. Changed to `setCurrentAndTargetValue(1.0f)`. `StereoWidth.h`.
- **WR-13 — `MasterSaturator::reset()` clobbered the 30 ms ramp.** `reset(0)` set
  `stepsToTarget=0`. Changed to `setCurrentAndTargetValue(0.0f)`. `MasterSaturator.h`.

### Test baselines

- 7 render goldens byte-identical, unchanged (string-A/D/G, detune-sweep-A, vibrato,
  saturator-tail-comparison, microtonal-mpe) — confirms no collateral drift on paths
  the fixes don't touch at default settings.
- 10 goldens intentionally refreshed to capture the corrected DSP (stiffness-zero-pre,
  note-sequence, macro-sweep, slow-lfo, schelleng-stress, sub-harmonics,
  sub-harmonics-stability, output-chain, microtonal-12tet, microtonal-scala). Each
  drift maps to a specific fix (WR-04/05/06/08/09/10); acceptance-criteria pass/fail
  flags are unchanged vs the prior baseline except note-sequence (FAIL→PASS). No
  stability gate (NaN/peak/blockTime/clickFree) regressed on any mode.

### Deferred (opt-in)

- IN-01..IN-16 (info/nitpick): dead members, stale doc comments, duplicated friction
  constants, mono-bus width collapse, limiter transient overshoot, saturator
  oversampling, etc. See CODE_REVIEW.md. IN-01 (`outputGainSmoothed.reset(1.0f)` wrong
  overload) is the same class as WR-12/13 and a trivial follow-up.
