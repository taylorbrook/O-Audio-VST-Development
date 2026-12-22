# Changelog

All notable changes to O-AnalogSaturation will be documented in this file.

## [2.0.5] - 2026-12-22

**AUTOGAIN levels the first note after a silence. Host bypass keeps time.**

### Fixed

- **With AUTOGAIN on, the first note after a silence came in at the wrong
  level**, usually too loud, and took about 100 ms to settle. The same happened
  to the first note after the plugin loaded, and in part after gaps from about
  half a second. The gain is now held through silence and taken from the note
  itself from its first sample, so it no longer depends on the block size or on
  a gain learned before a DRIVE, MODEL or QUALITY change. 200 Hz at -12 dBFS,
  INTENSITY 50, first 10 ms against the input level, worst of DRIVE 0 to 30 and
  blocks of 32 to 1024:

  | Model (MID) | 2.0.4 | 2.0.5 |
  |---|---|---|
  | MAGNETIC | +9.0 dB | -0.3 dB |
  | TUBE | +9.3 dB | -0.8 dB |
  | TRANSFORMER | +9.6 dB | -0.1 dB |
  | DIODE | +11.6 dB | -0.1 dB |

- **A bypassed track played early.** Bypassing the plugin in the host now delays
  the signal by the latency the plugin reports (49, 60 and 64 samples at 48 kHz
  for MID, HIGH and ULTRA), so parallel tracks no longer comb. At LOW the
  bypassed signal is untouched. A QUALITY change made while bypassed is
  followed.
- **Un-bypassing replayed a moment of old audio.** The signal path now starts
  clean and fades in over 10 ms.

### Unchanged

- Everything with AUTOGAIN off, and AUTOGAIN from 0.2 s after a note starts, is
  sample-identical to 2.0.4. Gaps of 0.25 s and shorter were level already and
  are identical throughout.
- No parameter, state or interface change.

### Testing

- New `tests/onset-bypass-gate` (47 checks): passes here; 45 fail on 2.0.4
  source.

## [2.0.4] - 2026-12-10

**Dials now drawn by the shared fluted-dial module 1.1.0. No visible change.**

### Changed

- **INTENSITY and DRIVE load the shared dial.** The suite's fluted-dial module
  was made from this plugin's 2.0.1 dial; the two dials now load it, so later
  fixes to the suite's dial reach the plugin it came from. Colours map onto
  this page's palette and every size is set in px, so nothing moves.
- Renders are pixel-identical to 2.0.3. No parameter, DSP, state or
  interaction change: drag, wheel, arrow keys, double-click value entry and
  Alt/Option-click reset behave as before.

### Testing

- check-ui-labels 87 PASS and `tests/ui_tip_render_check.js` 35 PASS + 8
  selector checks, the same as 2.0.3; check-i18n --strict-v2 passes;
  dial-scale --selftest 4/4 (the two scales keep their reference geometry).
- Page rendered at 600 x 450, 1x and 4x, in en, fr and zh-Hans, in 2 states
  (default, settings popover), plus 4x crops of each dial and of the
  INTENSITY focus ring: 15 of 15 renders pixel-identical to 2.0.3, 0
  differing pixels. Every element box outside the dials, and both dial boxes,
  moved 0 px.
- Closest dot to anything painted: 4.3 px (DRIVE's top dot and its caption),
  unchanged.
- Interaction matches 2.0.3: a drag turns only the index; the dial and its
  cap never transform; a host value of 0.25 puts the index at -67.5 deg;
  wheel, ArrowUp, double-click entry (typing 25 gives 25 %) and Alt-click
  reset as before.

## [2.0.3] - 2026-12-09

**Larger bottom row.** Looks only: no parameter, DSP or state change.

### Also in this download (since the v2.0.1 release)

v2.0.2 was not published on its own, so this build also ships it. The full
entry is in `CHANGELOG.md`.

- **v2.0.2: new look for the two VU meters.** Each meter is a fan-shaped cream
  window under a leaf outline, with the dials' dot scale (rust above 0 dB), a
  single dark-leaf hairline needle and a dial-cap hub. The meters read the
  same levels with the same ballistics.

### Changed

- **DRIVE dial is 50 px (was 34 px)**, with a larger dot scale and index line.
- **QUALITY and AUTOGAIN buttons are larger**: 32 px tall (was 28 px) with
  11 px lettering (was 10 px), the size of the model buttons. The row now runs
  40 px in from each side of the window.
- **QUALITY and DRIVE captions are 10 px (was 9 px)**; QUALITY is centred over
  its buttons.
- **The lower rule sits 20 px higher** to make room.

### Testing

- check-ui-labels (en, fr, zh-Hans), check-i18n and
  `tests/ui_tip_render_check.js` pass. Page rendered at 600 x 450 and checked
  by eye.

## [2.0.2] - 2026-12-09

**New look for the two VU meters.** Looks only: no parameter, DSP or state
change. The meters read the same levels with the same ballistics.

### Changed

- **Fan-window meters.** The boxed sage plates are gone. Each meter is a
  fan-shaped cream window on the paper under a leaf outline, in the same
  90 x 90 px slot.
- **Dot scale.** The scale is the dials' dot scale: fourteen dots from -20 to
  +3 dB, larger at -20, 0 and +3, with numerals at 20, 10, 5, 0 and 3. The
  scale follows a VU law (wide at the top) and the needle is registered to it.
- **Rust above 0.** Dots and the numeral above 0 dB are rust (`#A23B22`). The
  needle is one dark-leaf hairline and no longer shifts from green to red.
- **Hub.** The pivot is a miniature of the dial cap.

### Testing

- check-ui-labels, check-i18n, check-ui-canon and
  `tests/ui_tip_render_check.js` pass (labels in en, fr and zh-Hans).
  Page rendered at 600 x 450 and checked by eye with the needles set to 0 and
  -10 dB: both sit on their dots.

## [2.0.1] - 2026-12-09

**New look for the two dials.** Looks only: no parameter, DSP or state change,
and drag, wheel, keyboard and double-click value entry behave as before.

### Also in this download (since the v1.8.0 release)

This is the first published build since v1.8.0, so it also ships v1.8.1 to
v2.0.0. The full entries are in `CHANGELOG.md`.

- **v2.0.0: the four models are now solved circuits.** Complete Jiles-Atherton
  hysteresis (MAGNETIC), a Koren 12AX7 stage (TUBE), a flux-domain core
  (TRANSFORMER) and a Shockley diode clipper (DIODE). **Every model sounds
  different from v1.9.0** and there is no legacy switch; sessions load with
  the settings they had.
- **v2.0.0: ULTRA quality tier (8x oversampling).** QUALITY now has four
  choices. Saved state and presets keep their tier, but a QUALITY automation
  lane lands on a different tier (the old HIGH is now ULTRA): redraw QUALITY
  lanes after updating.
- **v2.0.0: costs more CPU.** At HIGH, 1.5x to 4.3x the v1.9.0 cost per frame
  depending on model and settings; ULTRA is about twice HIGH.
- **v1.9.0: DRIVE dial**, 0 to +36 dB into the selected model, wet path only.
- **v1.9.0: fixes.** TUBE no longer leaves DC in the output and MAGNETIC no
  longer holds DC on silence (wet-path 5 Hz DC blocker); AUTOGAIN no longer
  moves the stereo image (one gain for all channels).
- **v1.8.3 (Windows):** the WebView2 data folder moved to `%APPDATA%`, and a
  notice with a download link appears when WebView2 cannot start.
- **v1.8.1, v1.8.2:** double-click a dial to type a value; Alt/Option-click
  resets it (this was double-click). Clicking another dial applies a typed
  value.

### Changed

- **Fluted wheat dials.** INTENSITY and DRIVE keep the wheat colour but lose
  the ten walnut segments and the cross-hatch: a fluted rim, a smooth cap and
  an ink index line replace them (the edge dot is gone).
- **Dot scale.** Each dial has a printed scale over its 270 degree travel, with
  larger dots at 0, 50 and 100 %: eleven dots on INTENSITY, seven on DRIVE.
- **Fixed lighting.** The dial body no longer rotates; only the index line
  turns. Until v2.0.0 the highlight and drop shadow travelled round with the
  knob.
- **DRIVE cap is 34 px (was 40 px)**, same centre, so its scale clears the
  DRIVE caption.

### Testing

- check-ui-labels, check-i18n, check-ui-canon and
  `tests/ui_tip_render_check.js` pass. Page rendered at 600 x 450 and checked
  by eye: both scales clear the snake, the VU meters and the DRIVE caption.

## [2.0.0] - 2026-12-08

**The four models are now solved circuits, and QUALITY gains an 8x tier.**
MAJOR: every model sounds different from v1.9.0. Parameter IDs, ranges, MODEL
order and the saved QUALITY tier are unchanged, so existing sessions load with
the settings they had and render with the new models. At 50 % INTENSITY each
model sits within 1 dB of its v1.9.0 level (1 kHz, -24 / -12 / 0 dBFS).

### Breaking

- **Sound.** No v1.9.0 curve is kept and there is no legacy switch.
- **QUALITY automation.** QUALITY has four choices instead of three. Saved
  state and presets keep their tier (stored by index), but an automation lane a
  host drew as a normalised value lands on a different tier: the old HIGH
  (1.0) is now ULTRA, the old MID (0.5) falls between MID and HIGH. Redraw
  QUALITY lanes after updating.

### Changed

- **MAGNETIC: complete Jiles-Atherton hysteresis.** The full differential
  equation (anhysteretic and irreversible terms with the reversible fraction),
  integrated implicitly and sub-stepped along the field. The per-sample deltaH
  clamp that kept the old forward-Euler integrator stable is gone, along with
  the magnetisation clamp. The 80 Hz head bump and the 12 kHz roll-off stay as
  filters.
- **TUBE: Koren 12AX7 common-cathode stage.** Plate load, bypassed cathode,
  grid stopper with Miller capacitance, grid conduction, and an output coupling
  capacitor, solved per sample. The asymmetry and the even harmonics come from
  grid conduction on one side and cutoff on the other. The added 3 kHz presence
  filter is removed; the stage's own response replaces it.
- **TRANSFORMER: flux-domain core.** The core saturates on flux, the integral
  of the winding voltage, so low frequencies distort first: at -24 dBFS, THD is
  2.35 % at 40 Hz against 0.93 % at 1 kHz (v1.9.0: 0.90 % and 0.93 %). The
  `0.8 * tanh` curve stays in front of the core as the driver stage, which
  holds the 1 kHz level and THD where v1.9.0 had them. The 60 Hz bump filter is
  removed (the core's magnetising inductance shapes the low end); the 8 kHz
  sheen shelf stays.
- **DIODE: solved clipper.** An antiparallel pair of Shockley diodes
  (germanium-range saturation current) behind a series resistor, across a
  capacitor. The ceiling is the diode's logarithmic law, so the v1.9.0 tanh
  ceiling is removed. Output peak at +36 dB DRIVE with a full-scale input:
  2.30.
- **Dry path alignment at ULTRA.** The 8x oversampler's delay is 64.25 samples;
  the plugin reports 64 and delays the dry signal by the exact figure, as HIGH
  already did for 59.5. Dry/wet comb error under 0.05 dB at 1, 10 and 19 kHz.
- **Tail length** reported to the host: 50 ms to 300 ms (the models now hold
  state). After a full-scale signal stops dead, the TUBE stage's cathode bias
  takes up to 269 ms to settle 60 dB down at +36 dB DRIVE; the other models
  are inside 130 ms.
- **A non-finite sample from the host no longer stays in the output.** In
  v1.9.0 a single NaN or infinity sat in the wet DC blocker until the next
  QUALITY change or restart, at any INTENSITY. The solvers and the DC blocker
  now drop it, including at INTENSITY 0 where the models pass their input.
- **Tooltips.** MODEL and QUALITY copy rewritten for the new models and the
  fourth tier, in English, French and Chinese. The French strings are new and
  unreviewed; the Chinese ones are machine draft (`reviewed: 'mt'`).

### Added

- **ULTRA quality tier (8x oversampling).** Fourth QUALITY button. The row
  keeps its 245 px span (four 56 px buttons), so nothing else on the panel
  moved. Aliasing folded below 20 kHz from a 5 kHz sine at -6 dBFS, in dB
  below the signal, LOW / MID / HIGH / ULTRA: MAGNETIC 28 / 53 / 97 / 90,
  TUBE 18 / 32 / 52 / 71, TRANSFORMER 16 / 30 / 55 / 97, DIODE 30 / 56 / 90 /
  111.
- **`Source/CircuitModels.h`**: the four solvers, header-only, no JUCE, state
  in double precision, no allocation.
- **Harness gates** (70 checks): solver convergence (no non-converged sample
  in 78 million solves, iteration caps 3 / 10 / 4 / 11), bounded output at
  +36 dB, decay inside the reported tail length, recovery from a non-finite
  host sample, tier consistency (RMS within 0.012 dB and THD within 0.01 points
  across the four tiers), TRANSFORMER frequency dependence, latency and dry/wet
  alignment per tier, v1.9.0 state reopening at its tier, click-free QUALITY
  and MODEL switches, aliasing per tier, calibration against
  `golden-v1.9.0.tsv`, and CPU against `cpu-v1.9.0.tsv`. A second, JUCE-free
  driver (`tests/render-harness/circuit-driver.cpp`) checks the solvers alone,
  including a tolerance test (output moves less than -120 dBFS when the solver
  tolerances are tightened a million-fold).

### Performance

Cost per frame at HIGH against v1.9.0 (48 kHz stereo; 50 % INTENSITY, 0 dB
DRIVE | 100 %, +36 dB): MAGNETIC 1.5x | 4.3x, TUBE 4.0x | 4.3x, TRANSFORMER
2.8x | 2.9x, DIODE 2.7x | 3.1x. ULTRA costs about twice HIGH.

### Removed

- TUBE 3 kHz presence filter, TRANSFORMER 60 Hz bump filter, the DIODE tanh
  ceiling, the MAGNETIC deltaH and magnetisation clamps, and the static curves
  of all four models.

## [1.9.0] - 2026-12-08

**DRIVE, and three fixes found reviewing the saturation stage.** MINOR: one new
parameter (default = no change); no existing parameter ID, range or state field
changed. Existing sessions load with the settings they had. They do not render
sample-identical to v1.8.3: the wet signal now passes a DC blocker, DIODE has a
ceiling, and stereo AUTOGAIN applies one gain to both channels.

### Added

- **DRIVE (0 to +36 dB, default 0).** Extra gain into the selected model, on top
  of the drive INTENSITY already applies. It touches the wet path only: the dry
  signal and the dry/wet balance still follow INTENSITY alone. At full INTENSITY
  a 1 kHz sine peaking at -24 dBFS used to reach 6 to 10 % THD; with DRIVE at
  +36 dB it reaches 39 % (MAGNETIC), 45 % (TUBE), 43 % (TRANSFORMER) and 42 %
  (DIODE). Ramped over 20 ms. A small dial in the bottom row, with the same
  gestures as INTENSITY (drag, Shift = fine, wheel, keys, double-click to type,
  Alt/Option-click = 0 dB), a tooltip, and French and Chinese copy.
- **Render harness** (`tests/render-harness/`, built with
  `-DOUARICON_BUILD_TESTS=ON`). Renders the real processor offline, writes a
  metric table (RMS, peak, DC, THD per model / quality / level / intensity /
  drive) and gates DC, the DIODE ceiling, DRIVE, linked AUTOGAIN and oversized
  host blocks. `baseline-v1.8.3.tsv` is the table from the v1.8.3 source.

### Fixed

- **TUBE left DC in the output.** The asymmetric curve produced an offset of up
  to 0.112 (about -19 dBFS) on a full-scale sine, changing sign with level, and
  nothing removed it. **MAGNETIC held DC on silence:** when the input stopped
  dead at a peak, the model's remanence stayed on the output indefinitely (0.092
  measured). Root cause for both: no stage after the nonlinearity blocked DC.
  The wet signal now passes a one-pole 5 Hz high-pass at base rate before the
  dry mix. Both read 0.00000 in the harness. Wet only, so 0 % INTENSITY is still
  sample-transparent; in a 50/50 mix the cost is about -0.2 dB at 20 Hz.
- **AUTOGAIN moved the stereo image.** Each channel had its own compensation
  gain, which undid the level difference the saturation left between them: with
  L 12 dB above R, TUBE came out 2.0 dB apart with AUTOGAIN off and 12.0 dB
  apart with it on. One gain is now computed from the summed power of all
  channels. Mono, and stereo with equal channels, are unchanged.
- **DIODE had no ceiling.** `x / (1 + |x|)^0.7` grows as x^0.3 without limit, so
  driving it harder mostly made it louder (peak 2.70 at full INTENSITY on a
  full-scale sine, THD stuck at 13.5 %). The shaped signal is untouched up to
  1.0 and bends into a tanh that lands on 1.5 above it (slope 1 at the join).
  The same case now peaks at 1.50 with 32 % THD. A driven peak below 2.3 is
  sample-identical before the DC blocker: that covers a -12 dBFS peak at the
  50 % default and a -24 dBFS peak at 100 %.
- The version label on the panel read v1.8.0.

### Testing

- Render harness: ALL PASS (19 gates). The same driver on the v1.8.3 source
  fails 6 (TUBE DC, MAGNETIC residual, AUTOGAIN link x4).
- Unchanged-case check against the v1.8.3 table, 63 cases (every non-DIODE case
  and DIODE below its knee): worst difference 0.004 dB RMS, 0.005 point THD.
- check-i18n, French lint, Chinese lint, check-ui-labels (en / fr / zh-Hans) and
  ui_tip_render_check: all pass. The two new Chinese strings are at
  `reviewed: 'mt'` (machine draft, not yet back-translated) and the two new
  French strings at `reviewed: false`.

### Not in this version

- An 8x QUALITY tier. A fourth choice would remap existing QUALITY automation
  (MID would play as HIGH); deferred to v2.0.0 with the model rewrite.

## [1.8.3] - 2026-10-26

Windows WebView2 hardening (ui-hardening-phase0). No DSP, parameter, preset or state change; macOS behaviour and look unchanged.

### Fixed

- **Windows: the WebView2 user-data folder moved out of bare `%TEMP%`** to `%APPDATA%\Ouaricon\WebView2\O-AnalogSaturation`, created before the editor opens. `%TEMP%` is wiped by cleaners and can be locked by other processes, and the folder was shared by every plugin using it.
- **Windows: when WebView2 cannot start** (runtime missing, data folder unusable) the editor now shows a native "needs Microsoft Edge WebView2" notice with a download link, instead of JUCE's silent fallback to the legacy IE control (a "page not found" window). The effect keeps working and host automation still reaches every parameter. Same convention as O-simpleSubtractive v1.7.4.

## [1.8.2] — 2026-10-19

### Fixed

- **Clicking another dial now applies a typed value.** With a value-entry field open, pressing on a different dial left the field open and its readout frozen. The press now applies the typed value and closes the field before the new drag starts.

## [1.8.1] — 2026-10-19

### Changed

- **Double-click a dial to type a value** — Enter or click away applies, Esc cancels. **Alt/Option-click resets** a control to its default (this was double-click).

## [1.8.0] - 2026-09-30

**INTENSITY pushes harder.** At full intensity the drive is now twice as strong. MINOR:
the parameter ID, its range and the saved-state format are unchanged, and at 50 % or
below (including the 50 % default) the audio is sample-identical to v1.7.0.

### Changed

- **The drive curve bends upward above 50 %.** Each model's drive was
  `1 + w * RANGE`, which capped DIODE at 7x, TRANSFORMER at 8.5x, TUBE at 5.5x and
  MAGNETIC at 4x. It is now `1 + f(w) * RANGE`. f(w) = w up to 0.5; above that,
  f(w) = w + 4(w - 0.5)^2. The slope matches at 50 %, so the knob turns with no kink,
  and f(1) = 2. Maximum drive is now DIODE 13x, TRANSFORMER 16x, TUBE 10x and
  MAGNETIC 7x. At 75 %, the drive is what 100 % was in v1.7.0.
  The dry/wet mix still follows INTENSITY linearly.
- **Existing sessions:** a setting above 50 % now sounds more saturated than it did
  in v1.7.0. With AUTO GAIN on, the level difference is compensated.

## [1.7.0] - 2026-09-30

**Code review pass.** Fixes a real-time memory overrun, a half-sample dry/wet
misalignment at HIGH quality, and the clicks on every parameter move; registers
the VU needles to their printed scale. MINOR: no parameter ID, range or state
change, and a render with no parameter moves at LOW or MID is sample-identical
to v1.6.0.

### Fixed

- **Heap overrun on a block longer than `prepareToPlay()` announced.** The
  oversamplers are sized in `initProcessing(samplesPerBlock)` and only
  `jassert` the length, so a longer host block (offline bounce, some hosts'
  first block) wrote past their buffers in Release: MID segfaulted in the
  harness, HIGH produced wrong audio (max error 0.98). The `dryBuffer` fallback
  also reallocated on the audio thread. `processBlock()` now runs the
  saturation core in chunks of at most the prepared size; no audio-thread
  allocation remains.
- **HIGH quality: dry sat half a sample early.** The 4x steep-FIR cascade's
  latency is 59.5 samples; `static_cast<int>` truncated it to 59 for both the
  dry delay and the host report, so the dry/wet sum combed (-1.14 dB at 19 kHz
  at 50 % intensity, 48 kHz). JUCE's `setUsingIntegerLatency()` was tried and
  rejected: its Thiran allpass on the wet path is only phase-exact near DC
  (still -0.79 dB). The dry path now takes the half sample from a 32-tap
  Kaiser-windowed sinc (15.5 samples of linear-phase delay, flat to 0.01 dB
  below 21 kHz) plus a 44-sample integer delay; the host is told 60. Result:
  -0.001 dB, matching MID.
- **INTENSITY zipper.** Drive and dry/wet were read once per block and applied
  flat; a 20 -> 80 % move stepped at the block edge (click ~290x the steady
  waveform curvature). Now a 20 ms per-sample ramp; the oversampled path reads
  it at `i / osFactor`. Click ratio 1.00.
- **MODEL switch click** (up to ~190x). The incoming model's filter and
  hysteresis state is cleared and it is crossfaded in over 10 ms against the
  outgoing one; a change arriving mid-fade waits for the fade. Ratio <= 1.00.
- **QUALITY switch click** (~700-1000x: two oversamplers and the dry delay
  reset mid-stream). The output ducks to silence over 5 ms, switches while
  silent, holds for the new path's latency (so the reset delay lines' zeros
  never meet the ramp), then ramps back in over 5 ms. Ratio ~4 — the corners
  of a linear fade, not a step.
- **VU needles read ~3 dB hot.** The seven labels are spaced evenly along a flat
  row; the needle was linear in dB over -20..+3 across +/-45 deg, so 0 dBFS
  pointed at "+3" and -10 at "-7". The page now measures each label's angle
  from the needle pivot in the live layout and interpolates between those
  points; -45 deg rest and +45 deg pin sit beyond the printed ends.
- **Meters dropped peaks.** Each block overwrote the level the 30 Hz timer
  read. The processor now holds the maximum (`compare_exchange`) and the
  editor takes it with `exchange(-100)`.
- **Double needle smoothing.** A CSS `transition` restarted on every rAF
  frame on top of the JS easing; removed. The easing is now scaled by real
  frame time, so a 120 Hz display matches 60 Hz.
- **No host gestures.** Knob drags, wheel, keys, double-click and model/quality
  clicks now send `sliderDragStarted/Ended`, so touch/latch automation records.

### Added

- **Knob:** double-click resets to 50 %; Shift-drag fine (5x); mouse wheel
  (Shift = fine); `role="slider"` + `tabindex` with Arrow (1 %, Shift 0.1 %),
  PageUp/Down (10 %), Home/End; `aria-valuenow`; localized `aria-label`
  (`label.intensity`); `:focus-visible` ring in `--leaf`.

### Changed

- Parameter atomics cached in the constructor (no per-block string lookup).
- Stale comments: `languageIndex()` accepts three codes, not "anything not fr".

### Not changed (reviewed, measured)

- **Auto-gain stays per-channel.** Proposed as a stereo link in review; the
  harness showed per-channel holds a 20 dB L/R input balance exactly
  (20.00 dB out), while a link would narrow it to the saturated balance.

### Testing

- Offline harness (processor compiled headless against JUCE 8.0.15, v1.6.0
  backup vs v1.7.0): LOW/MID renders, 4 models x autogain on/off, **max
  difference 0**; HIGH differs only by the latency change (RMS within 0.014 dB).
  Oversize block 1024 on a 256 prepare = 4x256 exactly (MID and HIGH). Stress:
  4 M samples mono + stereo, random blocks 1-4096 on a 512 prepare, random
  automation of all four parameters — no assert, all finite.
- `auval -v aufx OaSa OuDv`: PASS. pluginval strictness 8 (in-process, no GUI):
  SUCCESS.
- `check-i18n`, `check-ui-labels`, `tests/ui_tip_render_check.js`: pass.
  Headless page probe: label table -20..+3 at -32.3..+32.7 deg; knob
  keyboard/double-click drive `aria-valuenow`; no page errors, no 404s.

## [1.6.0] - 2026-09-27

**Legibility pass (UI review 260924-nho, R4/R5).** A palette of CSS custom
properties, text that clears WCAG AA on the real paper ground, a 9 px floor,
and the bundled EB Garamond face. MINOR: no DSP, parameter, range or state
change; the knob JS is untouched.

### Changed

- **Palette tokens.** 67 hex literals become 20 `:root` tokens (15 colours,
  4 `*-rgb` triples, `--font-serif`); **0 hex and 0 raw `rgba()` remain
  outside `:root`**. Shadows and washes are `rgba(var(--x-rgb), a)`.
- **A 0.40 `--paper` wash over `paper1.jpg`**, with `--paper-ground #D8B78B`
  (the washed JPG's median) as the frame's background-color. The bare JPG
  renders at luminance 0.24 (p5) - 0.43 (p95); its stains took `--ink` under
  AA. The body behind the frame is `--paper-ground`, not `#000`.
- **Opaque plates.** Idle buttons, the gear and both VU faces are
  `--sage-plate #C1B283` (sage 0.3 pre-composited over the washed ground),
  hover `--sage-hover #B1AF7D`; the popover's select and switch are
  `--sage-control #D5D7B8`; popover and tooltip are opaque `--cream`. An
  `rgba()` plate let whatever stain sat under it set the ratio, and the snake
  showed through the output VU face at high intensity.
- **Engaged states are cream on `--leaf #3C5C1A`** (model, quality, autogain,
  open gear) — the fill the hover-help switch already used since v1.4.0 —
  instead of ink on a 0.6 olive, which read 3.36-3.77:1.
- **9 px floor.** VU dB ticks 7 → 9 px (side padding 8 → 4 px so seven ticks
  keep a gap), IN/OUT 8 → 9 px, version label 8 px ink-at-0.4 → 9 px `--ink`.
- **Bundled EB Garamond** (`modules/ui/eb-garamond`, direct embed: 4 binary-data
  SOURCES, 4 `getResource()` branches). `--font-serif` replaces all 10 font
  stacks; the bare `'Garamond'` lead is dropped. CDP resolves EB Garamond on
  every sampled node (was Times New Roman + Zapf Dingbats for the ❦).

### Fixed

- **The version label read `v1.3.1`** through v1.4.0 and v1.5.0; it now reads
  the shipping version.

### Testing

- Real-ground pixel probe (text hidden, transitions off, 2x, p5/p95 of the
  glyph band; idle at snake opacity 1, all-engaged, all-idle, popover with
  help on/off; en/fr/zh-Hans): below-AA **25/33 → 0/33**, min **1.41 → 4.59**
  (version label on the corner stain; everything else ≥ 5.78), <9 px 10 → 0.
- `measure-ui --contrast`: below-AA **29/32 → 0/32** per language, <9 px
  17 → 0, min 1.04 → 6.08 (the old figure scored text against the `#000` body
  behind the frame).
- `check-ui-labels` (en/fr/zh-Hans), `check-i18n`, fr + zh lints,
  `tests/ui_tip_render_check.js`: pass, before and after.
- Knob keyboard/ARIA (review R7) NOT ported: no knob code was touched.

## [1.5.0] - 2026-09-04

**Simplified Chinese.** The page, the hover help and every accessible name now
render in 简体中文 alongside English and French. MINOR: a language is added; no
parameter, range, type or state format changed, and the persisted language is
still a BCP-47 tag on the APVTS tree.

Wave 4a of the suite-wide zh-Hans rollout, and its TRACER — the smallest table
in the wave, taken end to end through every layer before the other five copy it.

### Added

- **`zh-Hans` on all 20 entries** — 7 hover-help entries (a title and a body
  each) and 13 labels. Twelve of the page's fourteen name strings are terms in
  `scripts/i18n-zh-glossary.js` and take that term's root rendering, which lint
  rule Z5 enforces: 输入 输出 强度 质量 自动增益 语言 悬停帮助 开 关 设置
  界面语言 开关悬停帮助. The two that are not glossary terms are `Model` (模型)
  and the snake plate's alt text (蛇形插画).
- **The endonym `简体中文` in the language selector**, written as numeric
  character references to match the `&ccedil;` already in the markup.
- **A third branch in the language codec** (`PluginProcessor.h`). The stored
  form is the BCP-47 tag, spelled identically in the C++, the `<option value>`
  and `i18n.js`. **No Han character exists anywhere under `Source/`** — the C++
  carries only the ASCII tag.

### Changed

- **The CJK font tail goes on six of the page's ten font stacks**, and it goes
  BEFORE the trailing generic rather than after it. Chromium resolves a bare
  `serif` against the document's language, so under `zh-Hans` the generic is
  already a Chinese face and a tail written after it is never consulted —
  measured with `CSS.getPlatformFontsForNode`: after the generic the Han
  rendered Songti SC, before it the same node renders the PingFang SC the stack
  names. Latin is unaffected: Times New Roman precedes the tail and answers for
  it, and the English and French geometry arms are unmoved.
- **`.vu-scale` now names its face instead of leaving it to the generic.** The
  stack read `'Garamond', serif`, Garamond is not a macOS face, so the generic
  was the only survivor — and the ASCII dB ticks therefore rendered Times under
  English and French and Songti SC under Chinese. All six ticks shrank and the
  space-between row redistributed: twelve reported movers, not one of them
  holding a translated string. This was the page's ONLY geometry failure; no
  line-height pin was needed anywhere, and the three existing min-width pins
  were re-measured against the Chinese render rather than assumed safe.
- **`tests/ui_tip_render_check.js` derives its language list** from the table's
  own `LANGUAGES` export instead of naming `fr` positionally. The old spelling
  carried no array literal, so the repo-wide inventory of two-language gate
  files reported this one clean while it was every bit as two-language as the
  twelve on that list. It ABORTS on a list it cannot read rather than looping
  zero times and printing a pass; the control was fired.

### Fixed

- **Two hover-help bodies stated things that were false**, in English and in
  French both, and both are REMOVED rather than extended. `tip.lang` counted the
  selector's options ("English and French are available") and went false the
  moment a third landed. `tip.gear` said the settings panel holds no hover-help
  switch — and v1.4.0 put one there, so that claim shipped false for a whole
  version. No gate in this repo can see either: the sentences stay grammatical
  and the tooltips still render. The selector already lists the languages in
  their endonyms, which is the one form a reader recognises without knowing the
  page language. Both edits are deletions, so the French review flags stand.
- **`偶次谐波` / `奇次谐波` for even- and odd-order harmonics**, corrected from
  the forward draft's `泛音` (the overtone series — a related but distinct
  numbering). The reverse pass could not surface this: `en'` came back
  "harmonic" either way.

### Review status

Every Chinese string is at **`reviewed: 'bt'`** — drafted, then read back
through an INDEPENDENT reverse pass, triple by triple, all 27 rows, twice.

- forward: `claude-opus-5 forward draft + round-1 correction, quick-260904-qrc
  Task 1, 2026-09-04`
- reverse round 1: `claude-sonnet-4-5 reverse pass, fresh non-interactive
  session, no tools, cwd outside the repo, 2026-09-04`
- reverse round 2: `claude-opus-5 reverse pass, SECOND fresh session, fresh
  salt, no tools, cwd outside the repo, 2026-09-04`

The English was withheld from both batches and the row ids were blinded with a
per-batch salt, so no reverse pass could recover a string's source or correlate
round 2 against round 1. Round 2 shares zero ids with round 1 and returned no
re-authors.

**The native-reader level stays OPEN, and that is disclosed rather than hidden.**
This project has no native Chinese reader; nobody who reads Chinese as a first
language has read any string in this file. Lint rule `R1` prints the count below
the bar on every run.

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

A switch for the hover help. The tooltip layer this plugin already had could
not be turned off; twenty of the suite's forty-three plugins already carried
that switch and twenty-three did not. This closes one of the twenty-three.

### Added

- **A hover-help switch in the settings popover.** `#tips-toggle`, a second
  `.settings-row` under the language selector, on the newer `#tips-toggle` /
  `label.hoverHelp` convention rather than the older `#help-toggle` spelling.
  It gates the tooltip renderer's own `show()` — a delegated renderer has no
  bindings to unbind — and persists under the localStorage key
  `oasat.tipsEnabled`.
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

- **The second row costs nothing.** With the popover forced open it occupies **y 40..104, 186 x 64 px — byte-identical in English and French** — inside a 600 x 450 frame, clearing the frame's top by 40 px. The switch face measures **42.00 x 18.00 px in both languages**: *On* and *Marche* both fit inside the 42 px floor.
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


## [1.3.1] - 2026-08-31

French copy revised. Stage N of the repo-wide i18n rollout.

### Changed
- **5 of 15 French entries revised** against the suite glossary and lint — 16 individual
  changes: 2 terminology, 8 typography, 1 grammar, 5 meaning and idiom. The visible ones:
  the clean signal is now the *signal direct* rather than the *signal propre* (the suite's
  settled word for dry); TRANSFORMER's weight and sheen sit *dans le grave* and *dans
  l'aigu* rather than *en bas* and *en haut* (band names, not directions); QUALITY no
  longer says the oversampling stops saturation *de replier du repliement* — it stops it
  *de rabattre du repliement de spectre*; TUBE's presence lift became a *relèvement* rather
  than a *relief*; DIODE's edge got its "harder" back; and AUTOGAIN's quiet passage is now
  *un passage de faible niveau* that *il relève* — the old wording hung *sans s'emballer*
  off the passage instead of off the compensation. Typography: no-break spaces before every
  `;`, `:` and `%` in the French bodies, per the suite rule.
- **`<html lang>` now follows the language selector** (canon change, all plugins), so
  assistive technology reads the page in the language it is displayed in.

## [1.3.0] - 2026-08-30

Hover-help, in both languages — and the renderer that makes it visible.

### Added
- **Hover-help on every control that has a parameter behind it**, plus the gear and the
  language selector: six tips, each with an English and a French title and body.
  `INTENSITY`, `MODEL`, `QUALITY` and `AUTOGAIN` are the plugin's whole parameter set,
  taken from a runtime dump of `AudioProcessor::getParameters()`
  (`.planning/params.tsv`) rather than from a regex over `createParameterLayout()`.
- **`.planning/params.tsv` and the `OUARICON_BUILD_TESTS` param-dump wiring.** The dump
  target builds with `JUCE_WEB_BROWSER=0` and compiles no editor TU, so
  `#include "PluginEditor.h"` moved from the top of `PluginProcessor.cpp` into a
  `#if JUCE_WEB_BROWSER` guard above `createEditor()`, with a
  `GenericAudioProcessorEditor` fallback. Under a normal build `JUCE_WEB_BROWSER=1` and
  the behaviour is byte-identical.
- **A tooltip renderer, because this page had none.** `applyI18n()` writes
  `data-tip-title` and `data-tip` attributes onto the bound anchors and stops there —
  the thing that reads them and paints a surface is per-plugin code, and this page had
  no `#tooltip` element, no `.tooltip` rule and no hover handler. Six bodies bound with
  no renderer would have shipped six invisible strings past three green gates, and that
  was *measured, not assumed*: with the `setupTooltips()` call commented out,
  `check-i18n` and `check-ui-labels` both still reported ALL CHECKS PASS.
- **`tests/ui_tip_render_check.js`** — the gate that actually hovers. It drives every
  anchor in both languages and asserts the tip becomes visible, that its rendered title
  and body are *byte-equal* (not "contains") to the table entry, and that its rectangle
  is inside the 600x450 frame on all four edges. It carries its own negative control: a
  2400-character body planted on a live attribute must be reported as overflowing, or
  the containment assertions are decoration.

### Changed
- The renderer is ported from O-simpleFM's `setupTooltips` — delegated on `document`
  (no anchor carries `data-tip` until `applyI18n()` has run), `pointerover`/`pointerout`
  and `focusin`/`focusout` because those bubble, `createElement` + `textContent` so
  localized copy never reaches a markup path — but it **clamps all four edges** where
  the original flips and then clamps only top and left. In a 450 px frame with
  `#autogainToggle` and `.quality-buttons` both at y=395, every tip they open is placed
  by the vertical flip, and French wraps taller.
- The tooltip is styled in this page's own vocabulary — the aged-paper fill over a 2 px
  `#3C5C1A` border that `.settings-popover` already uses — not in O-simpleFM's
  dark-on-cream.
- The gear popover is still one row. v1.3.0 has hover-help but no switch for it:
  a switch needs a persisted preference through C++ and a `data-tip-always` bypass so
  its own tip survives being switched off. The gear's tip says so rather than promising
  a control that is not there.

### Notes
- **Two of the four parameters have no `id` anywhere near them.** `MODEL` and `QUALITY`
  are rows of buttons, and the parameter is the row — `TIP_BINDINGS` uses the wrapper
  form (`['.model-button', 'tip.model', '.model-buttons']`) so the whole row, including
  the flex gaps, is the hover target. Binding one button would have left three quarters
  of it dead.
- **The seven option words stay English inside the French bodies.** MAGNETIC, TUBE,
  TRANSFORMER, DIODE, LOW, MID and HIGH are `AudioParameterChoice` options and are what
  the buttons say in both languages; a French body that translated them would send a
  reader looking for a button that is not on the page. `AUTOGAIN`'s Off/On is an
  `AudioParameterBool`'s default text, appears on no button, and *is* localized.
  `tip.lang`'s body tells the user why, so the model and quality rows do not read as a
  missed translation.
- `INTENSITY`'s unit came from the dump's `label` column (`%`). It did not have to be
  recovered from a formatter: this page renders no numeric readout for the knob at all.
- All French is a machine draft, every entry `reviewed: false`. The worklist for this
  plugin is now 15 entries — 6 tooltip, 9 label. No native speaker has read any of it.
- Zero geometry movement, before and after: `check-ui-labels` assertion 7 reports no
  non-label element moving between English and French in either driven state. The idle
  tip is `visibility: hidden`, so it enters neither the label sweep nor the geometry
  diff. No pin was needed, so none was added.
- **Known, and not this plugin's to fix: a tip that is already open does not re-render
  on a language change.** `applyI18n()` rewrites the anchors' attributes; nothing
  re-reads them for the surface currently on screen, so switching language with the
  pointer resting on `#lang-select` leaves that one tip in the old language until the
  pointer leaves and returns. That is canon behaviour, shared with all 21 already-shipped
  tooltip plugins, and a per-plugin workaround here would hide it.

### Fixed
- **A pointer click no longer leaves the tip parked over what the click just opened.**
  The renderer this stage ported opens a tip on any `focusin`, and a mouse click on a
  `<button>` focuses it — so the tip that `pointerdown` had just hidden reopened
  immediately, with the pointer still on the anchor and no further `pointerover` coming.
  Measured here: clicking the gear left its own tip covering the settings popover by
  **161 x 29 px**. Both gates stayed green throughout; `check-ui-labels` classes the surface
  as `pointer-events: none` decoration and never as a label.

  The fix is an explicit last-input-device latch cleared by any keydown.
  **`:focus-visible` is deliberately not the discriminator** — Chromium reports it false
  for a programmatic `.focus()` following a click, so a gate driving focus directly would
  measure "no tip" and record that as correct.

  `tests/ui_tip_render_check.js` now asserts **both halves separately**: a pointer click
  opens no tip, *and* a real tab-ring walk still does. Asserting only the first would let
  the feature decay into "focus never shows a tip", which passes it perfectly while
  silently removing the keyboard half of hover-help.

  **The first version of that assertion was decoration, and its negative control is what
  said so.** An earlier section of the gate leaves focus on `#gear-btn`, and clicking an
  already-focused element fires no `focusin` at all — so with the latch removed the check
  still passed. It now blurs first, and with the latch removed it fails by
  4669 px².

## [1.2.0] - 2026-08-29

The PAGE speaks French, not only a tooltip — because this plugin never had a tooltip.

### Added
- **Language selector, in a gear popover top-right.** Styled in this page's own
  vocabulary (olive fill over the `#3C5C1A` border, Garamond, uppercase) rather than
  pasted in from another plugin. Opens downwards: the gear is 12 px from the top of a
  450 px frame. One row, because there is no hover-help to switch on or off.
- **`Source/ui/public/js/i18n.js`** — the label table, English + French, on canon v2.
  Embedded in `juce_add_binary_data` SOURCES *and* served from a `getResource()` branch
  in the same commit: a file embedded but not served is a 404 that presents as a page
  stuck in English and nothing else.
- **The UI language persists with the session.** A non-parameter `uiLanguage` property on
  the APVTS state tree, saved as `"en"`/`"fr"` and read back through an `isVoid()` guard —
  the XML round-trip rebuilds every property as a var over the attribute STRING, so an
  `isBool()`/`isInt()` test would be false for every saved session. Deliberately not an
  `AudioParameterChoice`: the language must not appear in a DAW automation lane and a
  preset must not be able to change which language somebody reads their plugin in.
- The snake illustration's `alt` text is keyed rather than left English.

### Changed
- Six visible strings localize: IN, OUT, INTENSITY, QUALITY, AUTOGAIN and the popover's
  own Language caption. **Seven do not, and each says why in `I18N_EXEMPT`:** the four
  model captions and the three quality captions are the `AudioParameterChoice` option
  strings byte for byte, so translating the caption alone would make the page and the
  host automation lane disagree about the same setting. The title is a product name.
- The version label in the page read **v1.1.5** while `CMakeLists.txt` declared 1.1.6 —
  it had not been bumped with the v1.1.6 licensing pass. Now v1.2.0, matching.

### Notes
- All French is a machine draft, every entry flagged `reviewed: false`. No native speaker
  has read it.
- No hover-help copy was authored: `TIP_BINDINGS` and `I18N` are both empty, which is this
  plugin's correct state rather than a gap. Authoring that prose is a later stage's job.
- Zero geometry movement. The English page is byte-for-byte where it was — 0 of 48
  elements moved, 8 added (the gear cluster) — and no non-label element moves between
  English and French. Two of the five page labels get SHORTER in French, not longer.

## [1.1.6] - 2026-08-02

### Changed
- Source files now carry AGPL-3.0 license notice headers (repo-wide licensing pass;
  no functional changes).

## [1.1.5] - 2026-06-30

Resolves the remaining open findings from the v1.1.3 deep code review (WR-01…WR-05,
IN-02, IN-03) plus the MAGNETIC rate-consistency note under CR-01.

### Fixed
- **WR-01 — Latency reported off the audio thread.** `setLatencySamples()` (which calls
  `updateHostDisplay()` and can lock/reallocate in the host) was invoked from `processBlock`
  on a Quality change. The audio thread now stores the new latency and triggers an
  `AsyncUpdater`; the host notification happens on the message thread in `handleAsyncUpdate()`.
- **WR-02 — Dry path no longer colored/delayed by the oversampler.** Previously the whole
  buffer (dry + wet) was up/down-sampled, so the "dry" component picked up the oversampler's
  FIR anti-imaging/anti-aliasing coloration and latency, and LOW vs MID/HIGH sounded
  different at low Intensity. The models now output the pure wet signal; a clean base-rate
  dry copy is kept and mixed back in *after* downsampling, delayed by the oversampler
  latency (`juce::dsp::DelayLine`) so dry and wet stay phase-aligned. LOW quality (0 latency)
  bypasses the delay and stays sample-exact.
- **WR-03 — Auto-gain compensation is smoothed.** The per-block compensation gain was applied
  as a flat multiply, stepping (zipper/click) at block boundaries once CR-02 made the envelope
  actually track. It now ramps per sample toward the block target via a per-channel
  `juce::SmoothedValue` (20 ms), holding unity while disabled so re-enabling ramps cleanly.
- **WR-04 — Added `isBusesLayoutSupported`.** Accepts only mono or stereo with matching
  input/output channel sets, instead of relying on the permissive `AudioProcessor` default.
- **WR-05 — Non-zero tail length.** `getTailLengthSeconds()` now returns 0.05 s (was 0) so
  hosts don't truncate the IIR ring / hysteresis decay on offline bounce/freeze.
- **CR-01 addendum — MAGNETIC consistent across Quality.** The Jiles-Atherton `deltaH` clamp
  was an absolute per-sample limit (±0.3), so a transient split across more oversampled steps
  was clamped less — MAGNETIC changed character with Quality. The clamp is now scaled by the
  oversampling factor (±0.3 / 1·2·4) so the realized field slew limit is identical at
  LOW/MID/HIGH. (The tone-filter half of CR-01 was fixed in v1.1.4.)

### Changed (internal)
- **IN-02 — Shared Langevin small-argument threshold.** `langevinFunction` and its derivative
  branch in the magnetic model now use one `LANGEVIN_TAYLOR_THRESHOLD` (1e-4) so L and L′ use
  matching series/limit forms in the crossover window (also dodges catastrophic cancellation
  in `coth(x) - 1/x` for small x).
- **IN-03 — Named tuning constants.** Per-model drive ranges (6.0 / 7.5 / 4.5 / 3.0), diode
  hardness (0.7) and tube output normalization (1.2) are now named `static constexpr` members;
  the stale "(was X)" development comments were removed.

## [1.1.4] - 2026-06-30

### Fixed
- **CR-01 — Tone filters now track Quality correctly.** Every model's tone-shaping
  filters (TRANSFORMER LF bump/HF sheen, TUBE presence, MAGNETIC head bump/HF rolloff)
  run *inside* the oversampled nonlinear path, but were designed against the base sample
  rate — so at the default MID (2x) quality every EQ corner sat an octave low, and two
  octaves low at HIGH (4x). Coefficients are now designed per Quality at the rate the
  path actually executes (base·1x/2x/4x) and the active set is swapped on Quality change
  (RT-safe `Coefficients::Ptr` swap, biquad state preserved). **Note:** this corrects the
  shipped default tonal character — MID/HIGH now sound as intended, LOW is unchanged.
- **CR-02 — Auto-gain now tracks program material.** The RMS envelope coefficient was a
  per-*sample* one-pole applied once per *block*, giving a realized time constant of ~50s
  (and drifting with host block size) instead of the intended 100 ms. The coefficient is
  now derived per block from the actual block length — `exp(-N / (0.1·fs))` — so the
  100 ms tracking holds at any block size or sample rate.
- **CR-03 — Zero-length blocks no longer corrupt output.** Both RMS routines divided by
  the sample count with no guard; a `processBlock` call with `numSamples == 0` (which some
  hosts issue) produced `0/0 = NaN`, which the `< 1e-8f` flush never cleared and which then
  poisoned every subsequent block (NaN output, no recovery until re-prepare). Added an
  early-out for empty blocks and hardened the envelope flush to catch non-finite state
  (`!std::isfinite(env) || env < 1e-8f`).
- UI footer version label corrected (was stale `v1.1.2`).

### Known follow-ups (not addressed in this release)
- WR-02 (dry signal colored/delayed by the oversampler in MID/HIGH) and WR-03 (auto-gain
  applied as a block-constant multiplier — CR-02 makes its per-block stepping more
  audible when Auto Gain is enabled) remain open warnings from the same review.
- The MAGNETIC Jiles-Atherton integrator and its `deltaH` clamp are per-sample and thus
  still rate-sensitive across Quality; the CR-01 fix corrects the tone filters only.

## [1.1.3] - 2026-02-25

### Added
- Ouaricon licensing module integration (compile-flag gated, zero impact on local builds)

## [1.1.2] - 2026-02-25

### Added
- Version number displayed in bottom-right corner of UI

## [1.1.1] - 2026-02-07

### Changed
- Removed dead state variables: `diodePrevVoltage`, `tubePrevPlateVoltage`, `TUBE_VSUPPLY`, `oversamplingLow`, `spec`
- Removed unused `iterations` parameter threading through DSP functions
- Cleaned function signatures to match actual usage
- Removed stale phase comments from implementation era

### Fixed
- Added `NEEDS_WEBVIEW2 TRUE` and `JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1` for Windows WebView2 support

## [1.1.0] - 2026-01-24

### Changed
- Renamed plugin from "OuariconSaturationModeling" to "O-AnalogSaturation"
- Updated class names: `OuariconSaturationModelingAudioProcessor` → `OAnalogSaturationAudioProcessor`
- New plugin code: OaSa (was OsSM)
- Consistent branding with O-series plugins (O-Tremolo, O-Comp, O-AnalogEQ, O-DigiDelay)

**Note:** Parameter IDs unchanged - existing presets and automation compatible.

## [1.0.1] - 2026-01-14

### Fixed
- Snake PNG opacity now transitions smoothly with intensity knob movement
- Opacity no longer snaps back when releasing the knob

**Root Cause:** Visual updates were triggered twice per frame during drag - once directly in the mousemove handler and once via the `valueChangedEvent` listener. When the two values differed slightly, it caused jitter and snap-back on release.

**Fix:** Removed direct `updateKnobVisual()` call from mousemove handler. The `valueChangedEvent` listener is now the single source of truth for visual updates, allowing the CSS transition to work properly.

## [1.0.0] - 2026-01-09

### Added
- Initial release
- Four saturation models: Magnetic, Tube, Transformer, Diode
- Intensity knob with visual feedback
- Input/Output VU meters
- Quality settings (Low, Mid, High)
- Autogain toggle
- Vintage botanical illustration theme with snake imagery
