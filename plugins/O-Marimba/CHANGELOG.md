# O-Marimba Changelog

All notable changes to this project will be documented in this file.

## [1.17.0] - 2026-12-23

**The HMF and HF bands of the EQ now have the right curve at every sample rate.
This changes the top end of sessions that boost or cut with them, mostly at 44.1
and 48 kHz.**

### What changes in your sessions

- **Only sessions with the EQ on and HMF or HF away from 0 dB sound different.**
  The largest possible change, for the most extreme frequency and Q:

  | Band gain | 44.1 kHz, to 10 kHz | 44.1 kHz, to 20 kHz | 48 kHz, to 10 kHz | 48 kHz, to 20 kHz |
  |---|---|---|---|---|
  | 3 dB  | 0.4 dB | 1.3 dB | 0.4 dB | 1.2 dB |
  | 6 dB  | 0.9 dB | 2.6 dB | 0.7 dB | 2.3 dB |
  | 12 dB | 1.6 dB | 5.2 dB | 1.3 dB | 4.4 dB |

  At 96 kHz it is at most 0.9 dB.
- **All 10 factory presets are bit-identical to 1.16.8.** They leave the EQ off.
- With the EQ on and HMF and HF at 0 dB, the output differs from 1.16.8 only by
  the old filters' rounding noise, about -135 dBFS on the factory presets.
- There is no switch back to the old curve. To match an old mix by ear, adjust HF
  or HMF gain slightly.

### Fixed

- **High bands cramped near the top of the spectrum.** The old filters forced the
  bell to 0 dB and the shelf to its full gain at half the sample rate. Both bands
  now use the matched filters of O-AnalogEQ 1.6.0 (analog-eq-unit 1.6.0). Worst
  error against the analog curve up to 20 kHz, HMF / HF: 5.2 / 4.1 dB before and
  0.05 / 0.12 dB now at 44.1 kHz; 4.4 / 3.2 dB before and 0.013 / 0.021 dB now at
  48 kHz.
- **Clicks when HMF or HF moves.** Their frequency and gain now glide over 30 ms
  instead of jumping. The HMF Q switch clicks much less. Switching a band on or
  off still acts at once, as before.
- **Host rates below 40 kHz.** HF set above half the sample rate could make the
  filter unstable. It now follows the right curve.

### Testing

- New `tests/eq-gate`: 82 of 82 pass, 67 of 82 fail on 1.16.8. It checks the
  response at 22.05 to 192 kHz, 0 dB transparency, allocations, clicks, stability
  under random jumps from 8 to 96 kHz, and block-size independence.
- `tests/rt-gate`: 0 failures. Its comparison with analog-eq-unit 1.4.0 now covers
  LF, LMF, saturation and output gain, all bit-identical.
- No parameter, preset value, state or interface change.
- Not yet listened to.

## [1.16.8] - 2026-12-11

**New effects-tab dials. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- The four EQ, four compressor and six reverb dials on the Effects tab are now the suite's fluted dial, drawn by analog-eq-unit 1.5.0, compressor-unit 1.5.0 and reverb-unit 1.3.0.
- Compressor and reverb dials are drawn 32 px at the same centres inside their unchanged 40 px click areas: fluted rim, smooth cap, brown ink index and a printed 7-dot scale. Hovering lifts the body only; the scale never moves.
- The EQ keeps its 46 px frequency ring, now fluted with its green marker, around a smooth gain cap with a brown index; its 11 notches become 11 printed dots.
- The printed dots read in the strips' caption colour. A bypassed strip or a disabled band still dims its dials. Captions, readouts and click areas do not move.

### Testing

- Gate counts equal 1.16.7: check-ui-labels 214 PASS; check-i18n --strict-v2 passes.
- Renders at the editor frame (600 x 400), 1x and 4x, in en / fr / zh-Hans, in 15 views that show the Effects tab (compressor, reverb, LF band and EQ bypass toggled): every box outside the dials moves 0 px. Closest dots: compressor 1.9 px and reverb 1.9 px from the strip's top border, EQ 3.5 px from the band button above it. A same-session pixel compare against the previous build is unchanged outside the dials at 1x and 4x.
- Drag, double-click value entry, Alt-click reset and host values give the same values and readouts as 1.16.7 on Threshold, Size and the LF dual dial (outer drag turns only the ring marker, inner drag only the cap index); host values put the index at -135 / -67.5 / +135 deg for 0 / 0.25 / 1.

## [1.16.7] - 2026-12-10

**Dials now drawn by the shared fluted-dial module 1.1.0. No visible change.**

### Changed

- **The nine Sound and Tuning dials load the shared dial** (MALLET, MATERIAL,
  RESONANCE, STRIKE, OVERTONE DAMPING, TONE, VELOCITY, OUTPUT and A4 REF).
  Colours map onto this page's palette and every size is set in px, so
  nothing moves. Later fixes to the suite's dial now reach this plugin.
- The dot scales stay outside the dials, so the small hover lift moves the
  rim, cap and index and never the dots.
- The Effects tab (EQ, compressor and reverb units) is unchanged.
- No parameter, DSP, state or interaction change: drag, double-click value
  entry and Alt/Option-click reset behave as before.

### Testing

- check-ui-labels 213 PASS, the same as 1.16.6; check-i18n --strict-v2
  passes; dial-scale --selftest 4/4.
- Page rendered at 600 x 400, 1x and 4x, in en, fr and zh-Hans, in 5 states
  (Sound, Tuning, Scala mode, settings popover, Effects), plus 4x crops of
  the hovered OUTPUT dial, the Sound row and A4 REF: 32 of 33 renders
  pixel-identical to 1.16.6, every Effects-tab render among them. The 33rd,
  settings popover in English at 1x, differs by 43 pixels of edge shading
  (largest channel step 13 of 255) on the OUTPUT dial rim and the language
  menu border. 1.16.6 itself varies there from load to load, and after a full
  repaint the two versions match exactly. Every element box moved 0 px.
- Closest dot to anything painted: 1.0 px (STRIKE's top dot and the MALLET
  readout), unchanged.
- Interaction matches 1.16.6: a drag turns only the index, the cap never
  transforms, a host value of 0.25 puts the index at -67.5 deg, and
  double-click entry works as before.

## [1.16.6] - 2026-12-09

**New look for the VU meter and the Sound and Tuning knobs.** Looks only: no
parameter, DSP or state change. The meter reads the same levels over the same
-60 to +3 dB range with the same ballistics; only its face is new. Drag,
double-click value entry, Alt/Option-click reset and hover help behave as
before.

### Changed

- **Fan-window meter.** The round green plate is gone. The meter is a
  fan-shaped cream window on the paper under a green outline, in the same
  80 px slot, with a dot scale from -60 to +3 dB (numerals 60, 20 and 0) and
  a rust dot at +3. The needle is one dark-green hairline and no longer shifts
  from green to red; the hub is a miniature of the knob cap.
- **Fluted knobs.** Each knob has a fluted rim in Marimba's ring colour, a
  smooth cap and an ink index line. The knob body and its lighting stay put;
  only the index line turns. A 7-dot scale around each knob prints its travel,
  larger at both ends and the centre.
- **The eight smaller knobs are 48 px (was 55 px)** at the same centres, so
  their dot scales clear the readouts above them: MALLET, MATERIAL, RESONANCE,
  STRIKE, OVERTONE DAMPING, TONE, VELOCITY and A4 REF. OUTPUT stays 60 px.
  Captions and readouts do not move.
- The EFFECTS tab is unchanged.

### Testing

- check-ui-labels (en, fr, zh-Hans) and check-i18n --strict-v2 pass. Page
  rendered at 600 x 400 and checked by eye on the SOUND and TUNING tabs: no
  dot touches a caption, readout or neighbouring control in any language.
  With the level forced to 0, -20 and -60 dB the needle sits on its dot
  (within 0.002 deg), and -100 dB rests it on the -60 dot. The EFFECTS tab
  renders byte-identical to 1.16.5 in all three languages.

## [1.16.5] - 2026-11-25

Real-time safety, compressor. No parameter, preset or state change; the compressor's output is bit-identical to 1.16.4.

### Fixed

- **The Effects-tab compressor no longer allocates on the audio thread** (shared module `compressor-unit` 1.4.0 → 1.4.1). Every block built six parameter-ID strings (`"fx_comp_" + "threshold"` …) and looked each one up in a map, which is the compressor half of CODE_REVIEW WR-07. The processor now calls `compressorUnit.bind(parameters, "fx_comp_")` once in its constructor, and `process(buffer)` reads the cached atomics.

### Testing

- `O-Marimba-rt-gate` gains two checks:
  - `[comp-alloc]`: all six compressor parameters, enable included, move every block for 180 blocks → 0 allocations. The 1.4.0 control makes 1110.
  - `[comp-bits]`: 1.4.1 output against the frozen 1.4.0 reference (`tests/rt-gate/reference/`) → 0 of 92,160 samples differ, bypass ramp and autogain included.
- 13/13 checks pass.

## [1.16.4] - 2026-11-25

Real-time safety pass. No parameter, preset or state change; the sound is unchanged (EQ output bit-identical, body resonance bit-identical at the default host block).

### Fixed

- **Voice steal no longer allocates on the audio thread.** JUCE 8.0.15's `Synthesiser::findVoiceToSteal` clears its scratch `Array` (which frees the storage) and then re-adds to it, so every steal past the 16th note called malloc. The synth is now `MarimbaSynthesiser` (`Source/MarimbaSynthesiser.h`): a line-for-line port of O-simpleWavetable's `WtSynthesiser.h`, the same steal policy over a fixed array.
- **The Effects-tab EQ no longer allocates on the audio thread** (shared module `analog-eq-unit` 1.4.0 → 1.4.1). Each block used to build 16 parameter-ID strings (`prefix + "lf_freq"` …) and look each one up in a map, and every EQ move called `Coefficients::make*` (`new Coefficients`). Parameter pointers are now resolved once at construction. Coefficients are computed allocation-free (`IIR::ArrayCoefficients`) into the existing filter storage, using the same formulas as before. The biquad coefficients are also installed before the filters are prepared, so the first block no longer re-mallocs the filter state. Changes are still computed only when a band moves; this is a few trig calls with no allocation, so they stay on the audio thread rather than adding a cross-thread hand-off.
- **Body resonance: the dry/wet latency compensation now takes effect, and oversized host blocks keep their dry signal.** `juce::dsp::DryWetMixer` was default-constructed (max wet latency 0), so `setWetLatency()` was a silent no-op. It is now built with a 1024-sample capacity. The convolution reports 0 latency today, and at 0 the mixer's delay line is an exact pass-through, so nothing is audible yet. Separately, the mixer's dry FIFO holds only the prepared block size, so a host block larger than announced lost its dry signal past that point. `BodyResonance::process()` now runs in prepared-size chunks.

### Testing

- New `O-Marimba-rt-gate` console target (`tests/rt-gate/`, built with `OUARICON_BUILD_TESTS=ON`; uses the libmalloc `malloc_logger` hook on the audio thread):
  - `[steal]`: 24 notes over 16 voices.
  - `[eq-alloc]`: all ten band parameters move every block for 200 blocks.
  - `[eq-bits]`: 1.4.1 output is compared with the frozen 1.4.0 reference (`tests/rt-gate/reference/`).
  - `[oversize]`: prepared at 256, one 2048-sample call must equal 8 × 256 calls.
  - Negative controls: the stock `juce::Synthesiser` and the 1.4.0 EQ must allocate.

## [1.16.3] - 2026-10-26

Windows WebView2 hardening (ui-hardening-phase0). No DSP, parameter, preset or state change; macOS behaviour and look unchanged.

### Fixed

- **Windows: the WebView2 user-data folder moved out of bare `%TEMP%`** to `%APPDATA%\Ouaricon\WebView2\O-Marimba`, created before the editor opens. `%TEMP%` is wiped by cleaners and can be locked by other processes, and the folder was shared by every plugin using it.
- **Windows: when WebView2 cannot start** (runtime missing, data folder unusable) the editor now shows a native "needs Microsoft Edge WebView2" notice with a download link, instead of JUCE's silent fallback to the legacy IE control (a "page not found" window). The synth keeps working and host automation still reaches every parameter. Same convention as O-simpleSubtractive v1.7.4.

## [1.16.2] - 2026-10-19

### Changed
- **Effects tab: double-click a dial to type a value.** EQ, compressor and reverb knobs now open the value-entry field on double-click; Enter or clicking away applies, Esc cancels. On the EQ, the outer ring types the band frequency (`1.2k` = 1200 Hz; a bare number is Hz) and the inner dial its gain in dB; reverb amounts take percent, Pre-dly takes ms. **Alt/Option-click resets** an Effects-tab knob to its default inside one host gesture (this was double-click).

### Fixed
- **Clicking another dial now applies a typed value.** With a value-entry field open, pressing on a different dial left the field open and its readout frozen. The press now applies the typed value and closes the field before the new drag starts.

### Notes
- Shared modules: `analog-eq-unit` 1.4.0, `compressor-unit` 1.4.0, `reverb-unit` 1.1.0 (O-Marimba is their only consumer).

## [1.16.1] - 2026-10-19

### Changed
- **Output gain now starts at −6 dB** on new instances and is the last stage of the chain (after EQ, compressor and reverb; only the NaN/ceiling safety net follows). Factory presets no longer set it, loading a preset leaves it where you put it, and saving a user preset no longer stores it. Saved sessions recall their stored level unchanged.
- **Output gain changes are now smoothed** — a ~20 ms linear ramp replaces the per-block gain step, so moving or automating Output no longer zippers.
- **Double-click a dial to type a value** — Enter or click away applies, Esc cancels. Works on every Sound-tab knob and the A4 reference knob, on the knob or its readout (percent knobs take percent; Strike takes `center`, Damping `shimmer` / `focused`, Tone `warm` / `bright`; `-inf` / `off` go to the bottom of the range). **Alt/Option-click resets** a control to its default (the A4 knob's double-click used to reset; it now uses Alt-click too, inside one host gesture).

### Notes
- New `getParameterDefaults` native function serves the C++ normalised defaults for the Alt-click reset.
- `PresetManager::isUserOwnedParameter()` (OUTPUT_GAIN) is consulted by the reset-to-defaults pass, the apply loop and the user-preset save. The factory preset struct loses its `outputGain` field (all ten presets had 0 dB).
- The Effects-tab EQ, compressor and reverb strips are shared modules and keep their own knob handling for now.

## [1.16.0] - 2026-10-16

The Effects tab gets a reverb: the new shared `modules/effects/reverb-unit` 1.0.0, mounted under the compressor. The EQ and compressor strips are restyled to match it (`analog-eq-unit` and `compressor-unit` 1.3.0; O-Marimba is their only consumer). The release also carries two fixes from a UI review. MINOR: 7 parameters are added, and none is renamed, re-ranged or removed. **The reverb is OFF by default.** Preset loading resets every parameter to its default before applying the stored subset (WR-01), so existing presets and sessions render exactly as before. Harness check: with the unit OFF, the output is bit-identical to the input.

### Added

- **Reverb unit (Effects tab, third strip).** The tank is the 8-channel FDN plate from O-Formant v1.32's `ReverbProcessor`, the same design O-Bells and O-Lyrica use. Formant's copy was chosen because it carries the WR-16 per-sample size and pre-delay smoothing and the IN-12 sample-rate fixes.
  - **Controls:** REVERB (bypass), Size, Damp, Pre-dly, Mod, Shimmer and Mix.
  - **Parameters:**

    | ID | Range | Default |
    |---|---|---|
    | `fx_rev_enabled` | on/off | off |
    | `fx_rev_size` | 0–1 | 0.5 |
    | `fx_rev_damp` | 0–1 | 0.5 |
    | `fx_rev_predelay` | 0–200 ms | 20 ms |
    | `fx_rev_mix` | 0–1 | 0.25 |
    | `fx_rev_mod` | 0–1 | 0.2 |
    | `fx_rev_shimmer` | 0–1 | 0 |

  - **Chain:** Synth → Body → EQ → Comp → **Reverb** → Output Gain. The reverb sits after the compressor so the tail is not pumped.
- **Three changes from the plugin copies of the tank, made in the module:**
  - Turning the unit off, or Mix to 0, ramps the wet path down over 50 ms. The tank idles only once the fade lands on zero. The plugin copies stopped processing on the same block and cut the tail with a step.
  - On a mono output bus the unit outputs (L + R) / 2 of the tank. The plugin copies aliased the right channel onto the left and kept only R.
  - Mod and Shimmer are smoothed per sample. Parameters are read from cached APVTS atomics.
- **`getTailLengthSeconds()`** now reports pre-delay + RT60 (0.2 s + size² × 11.8 s) while the reverb is on. It was a constant 0 and still is when the reverb is off.
- **Captions are localized** in EN, FR and zh-Hans using O-Formant's reviewed strings. `app.js` keys them with literal `dataset.i18n` assignments, the form `check-i18n` [15] reads. Shimmer zh-Hans `微光` is `reviewed: 'mt'`.
- **Strip geometry:** 505 × 71 px, the same as COMP, at top 189 with 4 px gaps. Its right edge clears the gear by 10 px.

### Changed

- **The three Effects strips share one contract.** It lives in `analog-eq-unit` 1.3.0, `compressor-unit` 1.3.0 and `reverb-unit` 1.0.0:
  - **One face.** Every strip uses `var(--font-serif)`, which is EB Garamond with the page's CJK fallbacks, and buttons inherit it. The modules declared `Garamond`, which isn't installed, so the EQ and COMP rendered in Times. Under zh-Hans the stack also resolved differently and grew the EQ by 2 px, moving 135 nodes.
  - **The same box.** Each strip is 505 px wide with 21 px side padding and a 76 px bypass button (EQ / COMP / REVERB). Line-heights are fixed, so nothing changes height between Latin and CJK. Before: EQ 503.4 / COMP 505.5 wide; bypass buttons 45.9 / 61.6 / 80 px; buttons 23 → 26 px tall in zh-Hans.
  - **One column grid.** EQ bands are 60 px with a 4 px gap. COMP and REVERB knob groups are 48 px with a 16 px gap and a 6 px lead-in. All three sit on a 64 px pitch, so the knob centres at x = 185.5 / 249.5 / 313.5 / 377.5 line up through all three strips. Before, the EQ had a 64 px pitch starting at 195, and COMP and REVERB a 61 px pitch starting at 202 and 192.5. ANALOG and the AUTO + GR cluster both end at x = 530.5.
  - **9 px floor.** EQ band labels move up from 8 px. W/M/T, the EQ value tooltip and the GR label move up from 7 px. The COMP readouts move up from 8 px.
  - **AA fills.** On is `#4E6839` with `#FFF` (6.24:1; it was `#6B8E4E`, 3.75:1). Off is `#6B5040` with `#E8D5B7` (5.14:1; it was `#8B7355` with `#DDD`, 3.30:1). Captions are `#B8A08C`.
  - **Off states use colour, not opacity.** Only the knob graphics fade, to 0.4. A disabled band's on/off label and Q row, and a bypassed strip's text controls (band labels, W/M/T, ANALOG, AUTO), take a muted `#3A2E24` / `#B8A08C` fill (5.29:1). At opacity they measured 1.37–2.12:1. A disabled band's own on/off label, the control that turns the band back on, sat at 0.14 effective opacity inside the bypassed EQ, which is the default view. The EQ value tooltip stays opaque over the Q row in a dimmed band.
  - **A declared ground.** Each strip has a solid `#221C14` under its gradient. This is the census-ground issue v1.15.0 fixed for the page.

### Fixed

- **EQ and COMP strips touched.** The EQ strip is 100 px tall at 1.3.0 (99 before), so COMP's top edge sat on the EQ's bottom edge. COMP moves from 109 to 114, restoring the 4 px gap the v1.9.9 comment intended.
- **Strike Position tooltip contradicted the DSP.** The tooltip said "Center (0%) … edge (100%)". `MarimbaVoice::getStrikePositionMultiplier` treats 0 and 1 as the two edges and 0.5 as the centre, and the readout shows Edge / Center the same way. The tooltip now says "Center (50%) … either edge (0% or 100%)". The French text is redrafted (`reviewed: false`) and the zh-Hans text is re-authored (`reviewed: 'mt'`).

### Removed

- `#effects-future`, an empty, inline-styled placeholder at 0.3 opacity.

### Not changed

- **`.tab-content` height stays 326.** 74 + 326 runs 6 px past the 394 px content box. A trial at 320 lifted every bottom-anchored row by 6 px: velocity and output, the TUNING keyboard, and its 10 px gap to the Scala grid. Those rows were placed against the 326 frame, and the 6 px it clips holds nothing. A comment now records why.

### Known: inherited from the tank, not changed here

- **The wet signal is strongly correlated.** All 8 channels are fed the same mono input, and the tail's L/R correlation is 0.93. With sustained tonal input the early wet comb-filters against the dry signal. At the defaults (mix 0.25, size 0.5), switching the reverb on changes the level of real notes by −4 to +4 dB depending on pitch: 6 renders averaged per point, at notes 48, 60 and 72.
- **Wet level grows with Size**, because RT60 grows as size² and there is no wet normalisation. On a 523 Hz decaying burst at mix 0.25, size 0.5 measures −4.6 dB and size 0.8 measures +6.8 dB.
- **Mix is a linear law**, as in `DryWetMixer`'s default: the dry signal drops 2.5 dB at 25 %. The same tank in O-Formant, O-Bells and O-Lyrica behaves identically.

### Verified

| Check | Result |
|---|---|
| Offline `ReverbUnit` harness, 12 checks | ALL PASS. OFF is bit-identical; tail present; switch-off step 9.4e-4 ≤ the tail's own 1.17e-3; gone within 100 ms; exact silence once idle; mono = (L+R)/2; tail formula; finite at 22.05/44.1/96/192 kHz with max shimmer, mod and size |
| Negative control (ramp set to 0) | The switch-off check FAILS (step 4.46e-3), so the gate is not vacuous |
| `check-i18n.js` | ALL PASS. Before the keys were literal it failed [15] with 7 dead keys |
| `check-ui-labels.js` (now including the new `effects tab` state) | ALL CHECKS PASSED. v1.15.0 on the same state: 135 EQ/COMP nodes moved in zh-Hans |
| `measure-ui.js --contrast` | **0 / 124 below AA** in each language, 0 under 9 px, min 5.14, median 8.56. v1.15.0: 0 / 88 on SOUND and TUNING with the Effects-tab module text excluded, 20 / 20 of which was below AA |
| Effects-tab geometry (en / fr / zh-Hans) | Identical in all three languages: strips at x 47.5 and 505 wide; bypass buttons 76 × 23; knob centres on one grid |
| Served page, 600 × 400, en/fr/zh-Hans | SOUND and TUNING are pixel-identical to v1.15.0 (transitions settled). No page errors, no 404s |
| Installed VST3 (pedalboard) | 7 reverb parameters exposed; finite output; tail at 2–3 s is 0 when OFF and 8.8e-3 when ON |
| auval | AU VALIDATION SUCCEEDED |
| pluginval, strictness 5 | SUCCESS |

## [1.15.0] - 2026-09-26

This is the UI pass from the 260924-nho design review, Phase C: palette custom properties, AA text colours (R4), the 9px text floor, and the bundled EB Garamond face (R5). The change touches page CSS, markup SVG, two small spots in `app.js`, the CMake resource list and four `getResource()` branches. **There is no DSP, parameter, range, type or state-format change.** The release is MINOR because the page looks visibly different and ships a new font.

### Root cause

`measure-ui --contrast` reported 70 of 90 text nodes below AA, with a median of 1.53. Most of that was a census artefact. `.plugin-container` declared its paper as `background: url(...)` with no colour, so the census composited every translucent fill over the body's `#2A2A2A`. The real defect was the paper itself. Sampled under the text with the text hidden, `paper1.jpg` renders at relative luminance 0.19–0.45, not the 0.80 of `#F5E6D3`. Measured on those real pixels:
- `#3C2F2F` knob captions read 2.9–4.5:1 on it, and the `#5C4033` readouts read 2.8–3.9:1.
- The translucent sage fills let the stain through. The tuning-mode and Scala buttons read 3.6–4.0:1.

### Changed

- **The palette is custom properties.** There are 35 tokens on `:root`, named after `ouaricon-naturalist-001` and O-Gain, which uses the same paper. **0 hex literals remain outside `:root`.** Before this release the page had 121 in the stylesheet and markup and 3 in `app.js`.
  - The inline SVG strokes and fills use `style="…var()"`.
  - The pitch circle reads `--green-mid` and `--ink` once through `getComputedStyle`. They are set as attributes, not inline style, so `activateIntervalLine()` can still override a line's stroke per note.
- **The census ground is declared.** `.plugin-container` now has a `var(--bg-paper)` fallback colour under the JPG.
- **Text on the bare paper image is `--ink` (black):**
  - knob captions and readouts;
  - the VU, response-graph and pitch-circle captions;
  - the VU numerals and the degree labels;
  - the MTS status line.
- **"Click to play" also gets a paper chip** (`--chip-paper`, padding on the sides only). It sits over the darkest part of the stain (p5 luminance 0.117), where black alone reads 3.3:1.
- **State fills are opaque.** Each is pre-composited over `--bg-paper-mid`, or over `--bg-accent` for the gear. This covers the `.btn` rest, hover and active states, the tonic row, the gear hover and open states, and the preset dropdown header.
  - The interval list and the scale-name box move from 60–70% paper to opaque `--bg-paper-mid`.
  - Interval cents move from `#6B8E4E` (2.73) to `--text-sage-mid` `#4E6839` (4.54).
  - The dropdown header moves from `#8B7355` to `--brown-frame`.
  - The disabled interval input moves from `#888` to `--text-walnut-mid`.
  - The gear glyph moves from 4.04 to 5.51 at rest.
- **9px floor.** Fourteen rules move up to 9px: the knob readouts, the interval header, cents and inputs, the pitch-circle and keyboard captions, and the dropdown header (all 8px); the response title, VU label, tonic label, Scala buttons and key letters (all 7px); and the In/Out axis labels (6px). The degree labels move from 5/7 to 9. The line-height pins fold into the 9px row (10 / 9). The ▼ after the preset name stays at 7px, because it is an icon.
- **VU scale redrawn at 1:1.** The viewBox is now the meter's 76 × 38 content box, so `font-size="9"` renders at 9 CSS px. It was 4 units, which rendered at about 4.6px. The scale shows three numerals, **-60 / -20 / 0**, because -40 and +3 collide at 9px. -60 sits above the needle's rest line so that the silent needle does not cover it.
- **The Scala buttons form a 2 × 2 grid.** At 9px the single row of four measured 231.8px in French, in a 200px panel. Each button is now 97 × 18px with its caption on one line in every language. The grid ends 10px above the keyboard. `updateTuningModeUI()` shows the row as `grid`, where it used `flex`.
- **The tonic row is re-pinned.** The label is 46px, French's 45.5px rounded up. The readout's min-width goes from 20 to 16px and the arrow side padding from 4 to 3px. The total is 90 of the row's 91px.
- **One text face, bundled.** EB Garamond comes from `modules/ui/eb-garamond` 1.0.0 by direct embed: 4 `SOURCES` lines, 4 `getResource()` branches, and `css/eb-garamond.css` linked ahead of the inline sheet. Every serif stack is `--font-serif`, including the gear, which was on a Georgia stack. The mono stack is `--font-mono`. The bare `'Garamond'` entry is dropped. The resolved face is verified as EB Garamond.
- **Width re-pins for the new face:**
  - LOAD/SAVE go from 52 to 53px. CHARG. measures 52.97px and moved the French preset arrows by 1px.
  - The RESONANCE column goes from 69.02 to 70px, because its caption measures 69.56px.
  - The other four column pins still clear.

### Not changed

- **The Effects tab panels.** The EQ and compressor come from the shared `analog-eq-unit` / `compressor-unit` modules. They still carry 20 below-AA text nodes on their dark panels (1.43–3.30:1, with 7–8px captions). These are left for a module-level fix that reaches every consumer. The page does not override them.
- **Knob interaction.** No knob code was touched, so the O-ReverseDelay keyboard/ARIA port (R7) stays out of scope.

### Measured (v1.14.0 → v1.15.0, served page at the shipping 600×400 frame, default + all `tests/i18n-states.json` states)

| Gate | v1.14.0 | v1.15.0 |
|---|---|---|
| `measure-ui.js --contrast`, per language (en = fr = zh-Hans) | 70 / 90 below AA, 45 under 9px, min 1.09 (census artefact: `#2A2A2A` ground) | **0 / 88**, **0 under 9px**, min 5.21 |
| Image-aware probe, page-owned text (p5/p95 of the real pixels under each node, text hidden, transitions off, occluded nodes skipped) | 33 / 81 en, 34 fr, 31 zh-Hans; min 1.34 | **0 / 79** in each language, min 4.68 |
| Image-aware probe, Effects-tab module text | 20 / 20 | 20 / 20 (unchanged, not in scope) |
| `check-ui-labels.js` (en / fr / zh-Hans) | ALL CHECKS PASSED | ALL CHECKS PASSED |
| `check-i18n.js` | ALL PASS | ALL PASS |

## [1.14.0] - 2026-09-06

O-Marimba speaks Simplified Chinese. Stage 4 wave 4d of the zh-Hans rollout:
**87 emitter rows** — 18 hover-help entries with their bodies and 51 on-page
labels, covering the sound tab, the tuning tab and Scala mode. MINOR: a language
is added; no parameter, range, type or state format changed, and the English and
French pages are byte-identical in geometry to 1.13.2.

### Added

- **`zh-Hans` on every `I18N` and `LABELS` key**, and the Simplified Chinese
  endonym in the language selector, its markup copied byte-for-byte from a
  shipped wave-4c plugin rather than retyped and exempted beside the two
  endonyms already in `I18N_EXEMPT`.
- **A named face on the two NAKED GENERICS.** `index.html` L755 and L765
  declared `font-family: monospace` and named no family at all, reaching 12
  nodes — the purest form of the defect in the whole rollout. Under a Chinese
  document language even a digit readout there resolves through the
  document-language mono face and changes metrics with no translated string near
  it. Both now name Courier New, which is installed, with the CJK tail before
  their own mono generic. One further declaration named Garamond and fell
  straight to the serif generic (7 nodes); Garamond is not installed here, so its
  only survivor WAS the generic. Six more already named Times New Roman or
  Georgia and took the tail alone.
- **Fourteen unitless `line-height` pins across five font sizes**, each the
  leaf's own measured English content line box over its own font-size at the
  600 x 400 shipping frame. `.settings-label`'s existing `line-height: 1.2` is
  REPLACED rather than duplicated: 1.2 was a round number and the leaf's own
  English line box is 11px at 10px, so 1.1 is what the en and fr arms already
  render and neither moves.
- **A fifth knob-column width pin.** Four columns were pinned at 1.13.0 and
  1.13.1 because their French caption measured differently; RESONANCE was
  explicitly left out because RÉSONANCE measures the same column. The Chinese
  does not — it is 14.02 px narrower, so the shrink-to-fit column collapsed onto
  the 55 px knob and dragged the knob, its indicator and its readout 7 px
  sideways. Pinned to the EXACT measured English border box, 69.02 px, rather
  than rounded up, so neither Latin arm moves at all.

### Changed

- **The language hover-help no longer names the selector's options.** A list
  written into the copy goes false every time a language is added.
- **The settings hover-help was READ AND LEFT.** It already names both of the
  popover's controls, which is what the live panel holds. Recorded as a checked
  non-defect rather than inferred from a zero — four waves of mechanical
  deletion have made deletion the reflex, and here the reflex is wrong.

### Review level

Every Chinese row ships at **`reviewed: 'bt'`** — machine-drafted, then read back
through a blind reverse pass with the English withheld, the row ids salted,
repository access forbidden and all 87 triples read. NO ROW WAS RE-AUTHORED: every
recovered English named the same control, and the rows that scored lowest are the
reverse read working rather than drifting — an uppercase two-line caption comes
back as its ordinary-case word, and a glossary root comes back as a synonym of the
English it stands for. A round that corrects nothing needs no second round, so
there was none.

`reviewed: 'native'` stays OPEN. No native Simplified Chinese reader has passed
over this copy.

### Note on Han line boxes

A Han glyph's line box under `line-height: normal` is roughly 30% taller than a
Latin one at the same font size, which is why this release carries fourteen
measured pins rather than one global rule.


## [1.13.2] - 2026-09-03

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


## [1.13.1] - 2026-08-31

French copy revised. Stage N of the repo-wide i18n rollout: every French entry
read against its English and against the suite glossary
(`scripts/i18n-fr-glossary.js`) and the French lint
(`scripts/i18n-fr-lint.js`). PATCH: no parameter, no DSP, no layout and no CSS
rule changed — 24 French strings, a header comment and two version sites.

### Changed
- **24 French entries revised** against the suite glossary and lint — 9
  terminology, 12 typography, 2 meaning, 1 register — taking the lint from 31
  findings to 0 (`--strict` exit 0). The visible ones: the TUNING tab reads
  **ACCORD** rather than GAMME, so it agrees with its own tooltip "Mode
  d'accord"; the material knob reads **DURETÉ / MATÉRIAU** rather than DURETÉ /
  MATIÈRE, with the tooltip following it; the hover-help row in the settings
  popover reads **Aide au survol** rather than "Aide"; the scale circle reads
  **Intervalles de la gamme**, the settled suite form, rather than "Intervalles
  de gamme"; and straight spaces before `%`, `:` and `;` and between a number
  and its unit became **no-break spaces**, so "0 %", "440 Hz" and "Tonique :"
  can no longer break across a line.
- **Two French tooltips named a button that does not exist in French.** The
  interval-list and tuning-mode bodies said "En mode CUSTOM"; the button is
  captioned **PERSO** in French. 12-TET and MTS-ESP are unchanged — those two
  are the parameter's own option strings and stay English in both languages.
- **The A4 tooltip said *accords historiques***, which reads as historical
  *chords* in a sentence about 415 Hz and 432 Hz. It now says *accordages
  historiques*.
- **`<html lang>` now follows the language selector** (canon change, all
  plugins), so assistive technology reads the page in the language it is
  displayed in.

### Notes
- `reviewed: false` is unchanged on all 69 entries. That flag records a native
  speaker's reading; this pass is a second machine reading against a glossary
  and a lint, and it is recorded in the `i18n.js` header instead.
- Nine entries carry a new `termNote` — a reasoned glossary exemption. Seven of
  them are the four two-line knob captions, where French inverts head and
  modifier so the caption is the PAIR and not the row; two are the .SCL/.KBM
  load buttons, where the glossary's `charger .scl` overflows the button row by
  15.91 px and `ouvrir .scl` moves five elements on the page.

## [1.13.0] - 2026-08-28

The page speaks French, not only the hover help — and the tooltip renderer is
replaced rather than translated. Stage J of the repo-wide i18n task (canon v2).
MINOR: no parameter IDs, ranges or state format changed; existing sessions and
presets load unchanged, and a session saved before this version simply opens in
English.

### Added
- **English + French across every visible string on the page.** 51 label keys
  and 18 tooltip keys in a new `Source/ui/public/js/i18n.js`. Labels, tab
  captions, knob captions, button faces, the MTS status line, the interval
  header, the preset-dropdown group headings and eleven accessible names all
  switch language with no reload and no English survivor.
- **A settings popover with the language selector**, in the exact absolute slot
  the floating "?" occupied through v1.12.1 (`bottom: 50px; right: 15px`), so
  nothing on a packed 600 x 400 layout had to move to make room for it. The
  hover-help switch moves inside it. Every colour, border, radius and transition
  on the gear is the "?" button's own, carried across unchanged.
- **`getUiLanguage` / `setUiLanguage` native functions and session
  persistence.** The choice rides the session XML as a plain `uiLanguage`
  attribute — deliberately NOT an `AudioParameterChoice`, so it never appears in
  a host automation lane and no preset can change which language somebody reads
  their interface in. The JSON preset path is untouched.

### Changed
- **The tooltip renderer is the measure-then-pin one, ported from
  O-ReverseDelay. There is now ONE renderer repo-wide.** v1.12.1's positioner
  never measured: it fell back to `tooltip.offsetWidth || 200` and
  `tooltip.offsetHeight || 40` on every first hover and clamped against
  `.plugin-container` rather than the viewport. The port brings a title/body
  pair, a 120 ms dwell delay, a width RELEASED then MEASURED then PINNED before
  `left` is applied, a vertical flip, a horizontal clamp, and an arrow offset
  recomputed AFTER the clamp so a clamped tip still points at its control.
  The old positioner and its two hard-coded literals are DELETED, not disabled —
  `grep -rn 'tooltipHeight\|tooltipWidth\|data-tooltip' Source/ui/public/`
  returns nothing outside comments.
- **The 1,247-line inline `<script type="module">` is extracted to
  `js/app.js`.** Behaviour moved, not rewritten: the same listeners in the same
  order. Only the import specifiers changed, and only because the module's depth
  did — `./js/juce/index.js` became `./juce/index.js` and `./modules/…` became
  `../modules/…`.
- **`Intervals (12 notes)` is now `Intervals: 12`.** The old form inflected a
  noun on a count, and `total` is `currentIntervals.length`, which a degenerate
  one-line `.scl` makes 1. French pluralises one AND zero as singular where
  English pluralises only one, so the two languages disagree at n = 0. The noun
  is dropped rather than a plural engine built. The English loses the word
  "notes"; that is the visible cost and it is recorded rather than hidden.
- **The three tuning-mode buttons are now three EQUAL columns** (`flex: 1 1 0`
  with `min-width: 0`, in a `width: 100%` row). CUSTOM measures 78.31 px and
  PERSO 67.13 px, and it is the MIDDLE button, so its width moved 12-TET and
  MTS-ESP in opposite directions. A width pin on `#btn-scala` alone did not fix
  it — the row is a flex item floored by its own min-content and the three used
  widths came out 53.27 / 78.31 / 59.25 in English against 58.17 / 67.13 / 65.53
  in French. Side effect: the row now FITS its 200 px panel, where it previously
  overhung it by 10.83 px in English.
- **The four Scala file buttons lose 6 px of horizontal padding each side**
  (`.btn.btn-small` 10px -> 4px), uniformly in both languages. Their row measured
  212.78 px in a 200 px panel in English — already overflowing before this work —
  and 247.91 px in French. It is now 164.78 px and 199.91 px, so both fit and the
  pre-existing English overflow is gone too.

### Fixed
- **The hover-help toggle's persistence call had never worked.** v1.12.1 called
  `window.JuceAPI.getNativeFunction('setTooltipsEnabled')(...)` inside a
  try/catch. `window.JuceAPI` has never existed on this page — the bridge
  namespace is the imported `Juce` module and the global is `window.__JUCE__` —
  and there is no `setTooltipsEnabled` native function in `PluginEditor.cpp` to
  reach. The call threw on every toggle and the catch swallowed it. The dead call
  is REMOVED rather than repaired: adding a real tooltips bridge is a
  processor-state change that does not belong in a commit about language, and
  repairing it in place would have shipped a new persisted preference under cover
  of a rename. The toggle stays session-only, which is v1.12.1's observable
  behaviour unchanged.
- **Eight native `title=` attributes are gone** (contract §4): five authored in
  `index.html` and three injected by the tonic selector. A native title renders a
  second, untranslated OS tooltip competing with the measure-then-pin renderer.
  Each one's text moved to a keyed `data-i18n-aria`; no new prose was invented.

### The counts, parsed rather than grepped
Rendered headless through `scripts/serve-ui.js` and walked with a TreeWalker:

| | |
|---|---|
| `data-tooltip` live anchors | **15** (unique strings: **15**) |
| `index.html` text nodes | 39 |
| text nodes the page injects | 2 |
| text nodes from the two SHARED FX modules | 20 |
| **rendered text nodes** | **61** |
| native `title=` | 8 (5 authored, 3 injected) |
| `aria-label` / `alt` / `placeholder` | 0 / 1 / 12 (all 12 numeric) |
| `[data-i18n]` elements after the retrofit | **36**, all 36 measured by the gate |

The plan's "15 tips" is the first figure in this task to survive being parsed.
Its "~40 static text nodes" did not: 61 render, and the 20-node difference is the
Effects tab, built by two shared registry modules this commit does not edit.

### The tooltip split: 15 clean, 0 hand-split
The plan expects copy authored as `"Label: sentence."` and warns the shape
usually does not hold — on O-IntonationPad it held on 14 of 77. Here it holds on
ALL FIFTEEN. Every string contains exactly one `": "` and in every case it is the
title separator, so the split is mechanical and the bodies are byte-identical to
v1.12.1's attribute values.

### The seven JS-written "mode names" all stay English — `I18N_EXEMPT`
The plan says they are mode names needing `setLabel`. Parsed, they are
`Edge`, `Center`, `Shimmer`, `Focused`, `Warm`, `Bright` and `MTS-ESP (stub)`,
and none is a caption. `STRIKE_POSITION`, `OVERTONE_DAMPING` and `TONE` are all
`AudioParameterFloat` in `createParameterLayout()`, so the plan's
choice-parameter test says "localize" — but the test has a third arm it does not
name: the six words are written into a `.knob-sublabel` whose id ends in
`-value`, the SAME node that shows `Math.round(v * 100) + "%"` everywhere else in
its range. They are the knob's READOUT wearing a word instead of a number at the
ends of its travel, and contract §5 is explicit that a readout is never a
`[data-i18n]` element. Keying one would also make the element enter and leave the
sweep as the knob turns, so a later language change would repaint "Chaud" over
"62%". The seventh is written to `#scale-name`, which also receives
`getActiveTuningName()` and a loaded preset's `scaleName` — a data mirror.
Reasons are recorded per entry in `I18N_EXEMPT`.

`12-TET` and `MTS-ESP` are exempt for the plan's own reason: they are the
`TUNING_MODE` `AudioParameterChoice` option strings VERBATIM. `CUSTOM` is not
(the option is `Scala`), so it is a plain caption and it localizes.

### The two shared Effects-tab modules are deliberately NOT localized
`modules/effects/analog-eq-unit` (1.2.0) and `modules/effects/compressor-unit`
(1.2.1) are registry-tracked and embedded from `${CMAKE_SOURCE_DIR}`. Localizing
them is a cross-plugin change that does not belong in a per-plugin commit, and a
local edit would be silently reverted by `/module-upgrade`. Of their 20 rendered
text nodes the genuinely English words are ANALOG, Thresh, Attack and Release;
the rest are acronyms or spelled identically in French. Recorded in
`I18N_EXEMPT` rather than left silent: a French user sees those four in English
on the Effects tab.

### Verification
- `node scripts/check-i18n.js --strict-v2` — all checks pass, 20 localized plugins.
- `node scripts/check-ui-labels.js --plugin O-Marimba` — ALL CHECKS PASSED across
  four states (default, tuning tab, Custom mode, settings popover), 36 of 36
  `[data-i18n]` elements visible in at least one state. `tests/i18n-states.json`
  is added to drive the three non-default states.
- **Tooltip sweep, both tabs and both languages, 26 rendered tips: none leaves
  the 600 x 400 frame.** The vertical clamp is carried in from O-FreqPulse but is
  **NOT independently reproducible here** — deleting it puts nothing off-frame,
  same as O-Polystutter, O-Lyrica and O-SpectralShaper. The sweep is not blind:
  re-run with the HORIZONTAL clamp deleted instead, it reports ten off-frame tips
  in both languages, worst `#gear-btn` at 72.0 px past the right edge.
- **The language round-trip is MEASURED on both halves, not reasoned.**
  A compiled JUCE probe drives the exact three code paths added here and asserts
  the `uiLanguage` attribute survives the XML round-trip, comes back a STRING
  `var` (`critical_valuetree_xml_roundtrip_loses_type`), is absent on a
  pre-v1.13.0 session so English stands, and that an unknown code degrades to
  English. In the headless page, picking Français in the gear popover sends
  `setUiLanguage('fr')`, and a reloaded page calls only `getUiLanguage`, receives
  `fr` and paints French (SOUND -> SON, MALLET/HARDNESS -> DURETÉ/MAILLET) with
  no English survivor. `auval -v aumu OuMa OuDv` passes, including VERIFYING
  CLASS INFO, which exercises `get/setStateInformation` with the new attribute.

### Not verified
- **No human has seen this French UI in a DAW.** The round-trip is measured in a
  probe and in the headless harness, not by a person picking Français in a host,
  closing the session and reopening it.
- **All 69 French strings are machine drafts, every one `reviewed: false`.**
  No native speaker has read them.
- **Windows / WebView2 font metrics** remain the named hardware-blocked
  deferral. The tightest French margin measured here is 1.69 px, on CUSTOM inside
  its 48 px content box.

### Known pre-existing issue, deliberately NOT fixed here
`CMakeLists.txt:8` declares `PLUGIN_VERSION 1.13.0` inside `juce_add_plugin`.
**`PLUGIN_VERSION` is not a JUCE keyword** — JUCE reads `VERSION` — so the
unrecognised keyword is silently ignored and the plugin ships reporting **1.0.0**
to the host, whatever that line says
(`critical_plugin_version_keyword_ignored_by_juce`). The line already read
`PLUGIN_VERSION 1.12.1` before this work; the bump preserves the file's existing
pattern rather than changing host-visible behaviour inside a language commit.
Repo-wide it affects seven plugins — O-Contrabass, O-Marimba, O-Octagon, O-Reed,
O-ReverseDelay, O-MicrotonalSampler, O-Tapestop — and correcting it moves the
host-visible version from 1.0.0 to the real number, which is a session- and
host-compatibility change and the user's call across all seven at once.

## [1.12.1] - 2026-07-08

Resolves all 13 Critical + Warning findings from the v1.12.0 deep code review
(`CODE_REVIEW.md`). Info-tier findings (IN-01..16) are deferred. PATCH: no parameter
IDs, ranges, or state format changed; existing sessions and presets load unchanged.

### Fixed — Critical
- **CR-01 — Microtonal tuning mistuned across octaves.** The JS scale model sends its
  intervals without the octave period (`applyTuning` sends `currentIntervals.slice(1)`,
  ending at the 11th degree, never 1200¢), and factory/user presets send a leading unison
  but no period. `TuningEngine::setCustomIntervals` prepended a unison but never appended
  the equave, so `scaleDegrees` counted 11 (not 12) and `back()` was the 11th degree — a
  12-key octave was folded onto an 11-degree cycle with a compressed equave. Every
  non-12-TET scale drifted ~one step per octave (e.g. Just-Intonation C#5 played 1292¢
  instead of 1312¢, 20¢ flat); 12-TET survived only by arithmetic accident. **Fix:**
  `setCustomIntervals` now normalizes any input into canonical `[0, …degrees…, 1200]`
  form — dropping duplicate unisons and appending the octave period unless already present.
  Idempotent across the JS live-edit, preset, and state-restore paths. Real `.scl` loads
  (which carry their own period) are unaffected. C#5 in Just Intonation now plays 1312¢.
- **CR-02 — Editor-teardown use-after-free.** All six `FileChooser::launchAsync`
  completions (load/save Scala, load/save KBM, save/load preset) captured a bare `this`
  and dereferenced `processorRef`/`webView`/editor members. Closing the plugin window while
  a native file dialog was open ran the lambda after `~Editor` → UAF/host crash. **Fix:**
  each completion now captures a `juce::Component::SafePointer` and bails with a bare
  `return` when the editor is gone (no `complete()` on the dead path).
- **CR-03 — Preset name with "/" silently lost.** The preset name was used verbatim as the
  `.json` filename; `getChildFile` treats "/" as a path separator, so `"Warm / Bright"`
  was written into an absent subdirectory and never reappeared in the (non-recursive)
  preset list — silent data loss. **Fix:** filenames are sanitized with
  `juce::File::createLegalFileName` in save/load/delete/isFactory/init (display name kept).

### Fixed — Warning
- **WR-01 — Stale FX on preset recall.** `applyPresetJson` only wrote the keys present in
  the preset and never reset omitted params first; factory presets serialize just the 10
  synth params (no `fx_eq_*`/`fx_comp_*`). Selecting a clean preset while EQ + compression
  were engaged left the FX on. **Fix:** reset every APVTS param to its default before
  applying the stored subset.
- **WR-02 — Tuning data race.** `scaleIntervals`/`scaleDegrees` were read on the audio
  thread (via `rebuildFrequencyTable`, triggered every block by `setMode`/`setReferencePitch`)
  while mutated on the message thread with no lock → torn read / OOB. **Fix:** a
  `CriticalSection` now serializes access; message-thread mutators take the full lock, the
  audio thread only ever tries the lock and defers a missed rebuild via a dirty flag
  serviced next block (`serviceRebuild`). `getFrequency` still reads the lock-free atomic table.
- **WR-03 — Nyquist fold-back on high notes.** Modal frequencies (`baseFreq × ratio`, ratios
  up to 54×) had no Nyquist check; upper modes on high notes aliased back into the audible
  band as inharmonic partials. **Fix:** any mode at/above `0.45·fs` is silenced.
- **WR-04 — Click on every note.** The voice hard-terminated at 1.5× decay time (~−13 dB)
  with an abrupt `clearCurrentNote()`, clicking on every note. **Fix:** a 5 ms linear
  tail fade ramps the final samples to zero; total voice lifetime is unchanged.
- **WR-05 — Latent sticky-silence.** `ModalMode::processSample` had a denormal flush but no
  NaN guard (`std::abs(NaN) < 1e-8f` is false), so a non-finite value could latch
  permanently into the biquad state. **Fix:** reset the biquad state on any non-finite output.
- **WR-06 — No master output safety net.** **Fix:** a final pass replaces non-finite
  samples with 0 and clamps to ±2 before the waveform FIFO / VU calc, so a DSP blow-up
  can't corrupt the meters or reach the host. Transparent for normal-level audio.
- **WR-07 — Per-block string-keyed param lookups.** processBlock did 11
  `getRawParameterValue("id")` hashed-string lookups per callback. **Fix:** atomic pointers
  are cached once in `prepareToPlay`. No functional change.
- **WR-08 — Unguarded channel layout.** **Fix:** added `isBusesLayoutSupported` accepting
  only mono/stereo output (auval verifies both).
- **WR-09 — EQ frequency readouts ~3.5× wrong (shared `analog-eq-unit` module).** The
  band tooltips formatted the normalised value linearly, but the freq params are skewed 0.3,
  so a filter at ~77 Hz displayed 265 Hz; double-click reset also landed off the C++ default.
  **Fix (module v1.1.1):** readouts use `SliderState.getScaledValue()` (true Hz/dB) and
  reset targets each band's skew-aware default. Benefits every `analog-eq-unit` dependent on
  their next rebuild.
- **WR-10 — Convolution dry/wet latency.** Verified: the default `juce::dsp::Convolution`
  runs the zero-latency algorithm (`getLatency()` == 0), so no comb exists today. Added a
  defensive `dryWetMixer.setWetLatency(convolution.getLatency())` to stay correct if the
  engine ever reports latency.

### Note
- CMakeLists `PLUGIN_VERSION` and this changelog had drifted to 1.11.0 while the plugin
  shipped 1.12.0 (tag `O-Marimba-v1.12.0`, +6 dB synthesis gain + wider velocity dynamics);
  both are reconciled to 1.12.1 here.

## [1.11.0] - 2026-01-26

### Added
- **Tooltip system** - Click the "?" button (bottom-right) to enable tooltips
  - Hover over any control to see a detailed description of its function
  - Tooltips explain each parameter's musical effect
  - Visual indicator (dashed outline) shows which elements have tooltips
  - Tooltip state can be persisted via JUCE native function

### Tooltips Added For
- **Sound tab**: Mallet Hardness, Material Hardness, Resonance, Strike Position, Overtone Damping, Tone, Velocity, Output, VU Meter, Waveform Display
- **Tuning tab**: Tuning Mode, A4 Reference, Interval List, Pitch Circle

## [1.10.0] - 2026-01-25

### Changed
- **Renamed plugin from "Ouaricon Marimba" to "O-Marimba"**
  - Plugin display name changed to "O-Marimba"
  - Folder renamed from `OuariconMarimba` to `O-Marimba`
  - CMake target renamed from `OuariconMarimba` to `OMarimba`
  - Class names updated: `OMarimbaAudioProcessor`, `OMarimbaAudioProcessorEditor`
  - Preset folder path updated to `~/Library/Application Support/O-Marimba/Presets/`

### Migration Notes
- Existing DAW sessions using "Ouaricon Marimba" will need to re-load the plugin manually
- User presets stored in the old location (`~/Library/Application Support/Ouaricon Marimba/`) can be copied to the new location

## [1.9.9] - 2026-01-14

### Fixed
- **Effects tab layout: Compressor module no longer overlaps EQ module**
  - Moved compressor panel from `top: 95px` to `top: 109px`
  - Now has proper 4px gap between EQ and Compressor modules

## [1.9.8] - 2026-01-14

### Fixed
- **Output gain and VU meter moved to end of processing chain**
  - Root cause: Output gain was applied twice - once per-voice during synthesis, then again after effects
  - Fix: Removed gain application from `MarimbaVoice::renderNextBlock`; now applied only once after EQ/Compressor
  - VU meter now shows true final output level after all processing

### Changed
- **Signal chain clarified and documented**:
  ```
  Synth → Body Resonance → EQ (if enabled) → Compressor (if enabled) → Output Gain → VU Meter
  ```

### Technical Details
- MarimbaVoice.cpp: Removed `* outputGain` from finalSample calculation (line 131)
- PluginProcessor.cpp: Removed `voice->setOutputGain()` call; gain applied once via `buffer.applyGain()`
- No change to parameter behavior - output knob works identically, just applied at correct point in chain

## [1.9.7] - 2026-01-14

### Fixed
- **Compressor attack clicking eliminated** - Added 3ms look-ahead buffer
  - Root cause: Gain was applied to same sample that triggered detection
  - Transient leading edge passed through at full level, then suddenly attenuated
  - Fix: Audio delayed by 3ms; detection runs on current input, gain applied to delayed audio
  - Gain changes now happen BEFORE transients arrive, eliminating discontinuities
- **Autogain now matches OuariconComp standalone** - Theoretical formula replaces slow tracking
  - Root cause: Old autogain used measured GR × 0.6 with extremely slow smoothing (0.0005 coeff)
  - Fix: Now uses `autoGainDB = -threshold × (1 - 1/ratio)` - same as standalone compressor
  - Result: Full loudness compensation, instant response

### Technical Details
- Compressor module updated to v1.3.0 (`modules/effects/compressor-unit/cpp/`)
- Look-ahead implemented via circular delay buffer (stereo, sized for block + lookahead)
- Bypass mode also uses delay buffer to maintain consistent latency
- Autogain formula: at -20dB threshold, 4:1 ratio = 15dB makeup (was ~6dB × slow ramp)

## [1.9.6] - 2026-01-14

### Changed
- **Compressor module updated** - Synced with module system v1.2.3 cleanup
  - Added named constants for magic numbers (MIN_DB, AUTOGAIN_COEFF, etc.)
  - Moved version history from headers to module CHANGELOG
  - Code condensed and formatting improved (no DSP changes)
- **Added PLUGIN_VERSION** to CMakeLists.txt for proper version tracking

### Technical Details
- CompressorUnit.h: Named constants, cleaner code structure
- compressor-unit.js: Constants for UI values, CSS compacted, template-generated meter segments
- No functional changes - identical audio behavior to v1.9.5

## [1.9.5] - 2026-01-14

### Fixed
- **Compressor clicking on enable** - Smooth bypass-to-enabled transition
  - Root cause: `smoothedGainDB` retained stale value during bypass, causing gain jump when re-enabled
  - Fix: Bypass now smoothly ramps gain toward unity (0 dB) each block
  - Envelope also resets during bypass so compression starts fresh
- **GR meter now correctly shows 0 when bypassed** - Verified meter behavior
- **Increased minimum smoothing time** from 5ms to 10ms for better click prevention

### Technical Details
- Compressor module DSP updated to v1.2.3 (`modules/effects/compressor-unit/cpp/`)
- Bypass handling: iterates through buffer samples ramping `smoothedGainDB` toward 0
- When enabled, gain is already near unity - no discontinuity

## [1.9.4] - 2026-01-14

### Fixed
- **Compressor clicking fully resolved** - Complete overhaul of gain smoothing DSP
  - Root cause 1: Smoothing coefficient was sample-rate independent (faster at higher rates)
  - Root cause 2: Smoothing in linear domain caused non-uniform perceptual response
  - Root cause 3: Gain smoother ignored attack/release settings

### Technical Details
- Compressor module DSP updated to v1.2.2 (`modules/effects/compressor-unit/cpp/`)
- **Sample-rate independent smoothing:** Coefficient now calculated in `prepare()` using:
  `gainSmoothCoeff = 1 - exp(-1000 / (5ms × sampleRate))` - consistent ~5ms at any rate
- **dB domain smoothing:** `smoothedGainDB` replaces `smoothedGainLinear` for perceptually
  uniform response across all gain reduction levels
- **Attack/release-aware gain changes:**
  - Gain decreasing (compression engaging) → uses attack coefficient
  - Gain increasing (compression releasing) → uses release coefficient
  - Minimum 5ms smoothing always applied to prevent clicks

## [1.9.3] - 2026-01-14

### Fixed
- **Compressor clicking at high gain reduction** - DSP clicking/popping eliminated
  - Root cause: Gain was applied sample-by-sample without smoothing
  - Fix: Added gain coefficient smoothing (`GAIN_SMOOTH_COEFF = 0.005`)
  - Smoothed gain interpolates toward target to prevent abrupt discontinuities

### Technical Details
- Compressor module DSP updated to v1.2.1 (`modules/effects/compressor-unit/cpp/`)
- New member: `smoothedGainLinear` - tracks smoothed gain coefficient
- Smoothing preserves transient response while eliminating audible artifacts

## [1.9.2] - 2026-01-14

### Changed
- **Effects tab module dimensions** - Both EQ and Compressor modules resized
  - 10px shorter vertically (padding reduced from 8px to 3px)
  - 100px wider (horizontal padding increased from 10px to 60px)
- **Compressor knobs updated** to canonical 10-segment Ouaricon seed cross-section
  - Pattern now matches EQ inner dial and official Ouaricon naturalist aesthetic
  - 36° segments with 1° brown dividers (was 17° segments with 20 divisions)

### Technical Details
- EQ module updated to v1.2.0 (`modules/effects/analog-eq-unit/`)
- Compressor module updated to v1.2.0 (`modules/effects/compressor-unit/`)
- CSS padding changed: `.eq-unit-compact` and `.comp-unit-compact` now use `3px 60px`

## [1.9.1] - 2026-01-14

### Changed
- **Compressor UI redesigned** - Compact single-row layout matching EQ module
  - **COMP button** (left) - Title/bypass toggle (green when ON)
  - **Centered knobs** - 4 knobs aligned with EQ bands above
  - **AUTO button** (right) - Autogain toggle for automatic makeup gain
  - **GR meter** (far right) - Vertical LED meter
- Layout: `[COMP] | [Thresh] [Ratio] [Attack] [Release] | [AUTO] | [GR]`

### Added
- **Autogain feature** - Automatic makeup gain compensates for compression
  - When enabled, applies makeup gain equal to peak gain reduction
  - Maintains perceived loudness while compressing
- New parameter: `fx_comp_autogain` (boolean, default OFF)

### Technical Details
- Compressor module now uses same dark background as EQ (`#2a2318`)
- UI height reduced from 100px to ~80px (compact row)
- Button styles match EQ module toggles

## [1.9.0] - 2026-01-14

### Added
- **Compressor Module** in Effects tab - Compact dynamics processor below EQ
  - **Threshold** (-60 to 0 dB) - Input level where compression starts
  - **Ratio** (1:1 to 20:1) - Amount of gain reduction applied
  - **Attack** (0.1-100 ms) - How quickly compression engages
  - **Release** (10-1000 ms) - How quickly compression releases
  - **Fixed 6dB soft knee** for musical response
  - **Clickable title** for bypass toggle (ON by default)
  - **Vertical GR LED meter** showing real-time gain reduction
- Naturalist seed-knob aesthetic matching plugin visual design
- Module uses Ouaricon Module System (`modules/effects/compressor-unit/`)

### Technical Details
- Compressor processes audio after EQ: Synth → Body Resonance → EQ → **Compressor** → Output Gain
- 5 new parameters with `fx_comp_` prefix for DAW automation:
  - `fx_comp_enabled` (bool, default ON)
  - `fx_comp_threshold` (float, -60 to 0 dB, default -20)
  - `fx_comp_ratio` (float, 1 to 20, default 2)
  - `fx_comp_attack` (float, 0.1-100 ms, default 10)
  - `fx_comp_release` (float, 10-1000 ms, default 100)
- WebView relays: 4 slider, 1 toggle
- GR meter updates via `compressorGR` event at 30Hz
- UI positioned at top: 130px in Effects tab (below EQ at top: 10px)

### Signal Flow
```
Input → LF Shelf → LMF Bell → HMF Bell → HF Shelf → Saturation → Compressor → Output Gain → Output
        (if on)    (if on)    (if on)    (if on)    (if on)      (if on)
```

## [1.8.1] - 2026-01-14

### Changed
- **Compact EQ module** - Redesigned to half height for better UI space efficiency
  - Single-row layout: [EQ bypass] | [LF] [LMF] [HMF] [HF] | [ANALOG]
  - Removed header section and footer (output knob)
  - Smaller dual-ring knobs (60px → 46px) with proportionally scaled SVG notches

### Added
- **EQ bypass toggle** - "EQ" button on left side serves as:
  - Module title/label
  - Master EQ on/off switch (OFF by default = bypassed)
  - When OFF, bands and analog toggle are dimmed and non-interactive
- New parameter: `fx_eq_enabled` (boolean, default OFF)

### Removed
- Output gain knob from EQ module (DSP parameter still exists for preset compatibility)
- EQ header section with "ANALOG EQ" title

### Technical Details
- Analog toggle moved inline with band knobs (right side)
- EQ module uses `eq-unit-compact` CSS class with `.bypassed` state
- WebView relay added: `eqEnabledRelay` with attachment to `fx_eq_enabled`
- DSP: `eqUnit.process()` only called when `fx_eq_enabled` is true

## [1.8.0] - 2026-01-13

### Added
- **Analog EQ Module** in Effects tab - 4-band analog-style parametric EQ
  - **LF Shelf** (30-500 Hz) - Low frequency boost/cut
  - **LMF Bell** (100-2000 Hz) - Low-mid parametric with WIDE/MED/TIGHT Q selection
  - **HMF Bell** (500-8000 Hz) - High-mid parametric with WIDE/MED/TIGHT Q selection
  - **HF Shelf** (2000-20000 Hz) - High frequency boost/cut
  - **Analog saturation** circuit for subtle warmth (toggleable)
  - **Output gain** trim (±12 dB)
- **Dual-ring knob design** - Outer ring controls frequency, inner dial controls gain
  - Click position determines which parameter is adjusted
  - Double-click to reset to center (0 dB gain, center frequency)
  - Drag vertically to adjust values
  - Tooltip shows both values on hover
- Module uses Ouaricon Module System (first effects module integration)

### Technical Details
- EQ processes audio at end of chain: Synth → Body Resonance → **Analog EQ** → Output Gain
- 16 new parameters with `fx_eq_` prefix for DAW automation
- Uses AnalogEQUnit from `modules/effects/analog-eq-unit/`
- WebView relays: 9 slider, 5 toggle, 2 combobox
- UI positioned in top 1/4 of Effects tab (80px), leaving room for future modules

### Signal Flow
```
Input → LF Shelf → LMF Bell → HMF Bell → HF Shelf → Saturation → Output Gain → Output
        (if on)    (if on)    (if on)    (if on)    (if on)
```

## [1.7.0] - 2026-01-13

### Added
- **New EFFECTS tab** - Third tab in the UI for future effects controls
  - Empty placeholder tab ready for effects implementation
  - Parallax tree background shifts further left when navigating to Effects tab
  - Consistent visual transition behavior matching Sound → Tuning navigation

### Technical Details
- Added `.botanical-overlay.effects-position` CSS class (right: -180px, opacity: 0.12)
- Added `#effects-tab` content container
- Updated tab switching JavaScript to handle three-tab navigation
- Tree parallax progression: Sound (-60px) → Tuning (-120px) → Effects (-180px)

## [1.6.2] - 2026-01-11

### Changed
- **UI refinements:**
  - Velocity knob now same size as other control knobs (small class)
  - Velocity curve display scaled to 75% (105x75px)
  - Tone dial verified aligned with Resonance dial above (left: 200px)
- **Preset system updated:**
  - Added STRIKE_POSITION, OVERTONE_DAMPING, TONE to preset format
  - Updated all 10 factory presets with new parameter values
  - Added 2 new presets: "Pad Marimba" and "Staccato Marimba"
  - Factory presets now regenerate on plugin load to include new parameters

### Factory Presets (v1.6.2)
| Preset | Strike | Damping | Tone | Character |
|--------|--------|---------|------|-----------|
| Default Marimba | 0.5 | 0.5 | 0.75 | Natural, balanced |
| Bright Marimba | 0.15 | 0.3 | 0.95 | Edge strike, shimmery |
| Soft Marimba | 0.5 | 0.6 | 0.5 | Center, warm |
| Pad Marimba | 0.5 | 0.1 | 0.7 | Long sustain, shimmer |
| Staccato Marimba | 0.5 | 0.9 | 0.6 | Tight, focused |

## [1.6.1] - 2026-01-11

### Changed
- **UI refinement:** Made all 6 Sound panel knobs the same size (small) and shifted both rows up to prevent label overlap with lower GUI elements
- **2x more extreme parameter ranges** for all 6 timbre controls:
  - **Mallet Hardness:** Duration 2-25ms (was 5-20ms), filter 800Hz-14kHz (was 2-8kHz)
  - **Bar Material:** Mode boost 0.4x-4.0x (was 1.0x-2.0x) - now can attenuate or strongly boost
  - **Resonance:** Decay 0.15-10s (was 0.5-5s) - staccato to pad-like sustain
  - **Strike Position:** Mode multipliers doubled - much stronger edge/center contrast
  - **Overtone Damping:** Factor 0.02-0.9 (was 0.1-0.5) - from shimmering to very tight
  - **Tone:** Cutoff 400Hz-20kHz (was 2kHz-20kHz) - much darker low end possible

## [1.6.0] - 2026-01-11

### Added
- **Three new timbre refinement controls** in Sound panel for deeper sound shaping:
  - **Strike Position** (0-100%, default 50%) - Simulates mallet strike location on the bar
    - Center strikes emphasize fundamental and double-octave (modes 0 & 1)
    - Edge strikes bring out higher partials (modes 2-7)
    - Based on physical nodal point modeling
  - **Overtone Damping** (0-100%, default 50%) - Controls upper harmonic decay rate
    - Low (Shimmer): All modes sustain similarly for bell-like overtones
    - High (Focused): Upper partials decay quickly for tight, woody tone
    - Adjusts damping factor from 0.1 to 0.5 per mode index
  - **Tone** (0-100%, default 75%) - Post-synthesis brightness control
    - One-pole lowpass filter on final output (2kHz–20kHz cutoff)
    - Shapes sustained sound without affecting attack character
    - "Warm" label at low values, "Bright" at high values

### Technical Notes
- New parameters: STRIKE_POSITION, OVERTONE_DAMPING, TONE (all float 0-1)
- Strike position uses mode-specific amplitude multipliers based on nodal patterns
- Overtone damping modifies getDecayTime() modeFactor (0.1–0.5 range)
- Tone filter: toneFilterCoeff = ω/(ω+1) where ω = 2π·fc/fs
- UI: 3 new small knobs added below existing Sound panel row
- All parameters integrated with APVTS, preset system, and DAW automation

## [1.5.0] - 2026-01-11

### Changed
- **Improved physical model realism** - Major overhaul of modal synthesis for more authentic marimba sound
  - **Corrected modal frequency ratios** from acoustic research measurements (Euphonics/ISMA2019)
    - Mode 2 now tuned to exactly 4.0x fundamental (double octave) - the signature of professional marimbas
    - Higher modes corrected: was [26.3, 38.2, 52.4, 68.9], now [24.22, 33.54, 42.97, 54.0]
    - Root cause: Original ratios were approximations; higher modes were 8-22% off measured values
  - **Improved mode amplitude distribution** based on spectral analysis
    - Strong fundamental + strong mode 2 (double octave) for characteristic marimba timbre
    - Faster exponential rolloff for higher modes (more natural overtone balance)
    - Material parameter now only affects modes 3+ (preserves marimba character at all settings)
  - **Enhanced body resonance** with wood-like characteristics
    - Extended IR from 75ms to 100ms for richer sustain
    - 6 resonant modes (was 3) across 180-1100 Hz range
    - Multi-stage decay envelope: quick attack, fast initial decay, slow tail
    - Individual decay rates per mode (higher frequencies decay faster)
    - Subtle early reflections for wood diffusion character

### Technical Notes
- Research sources: Euphonics.org marimba acoustics, ISMA2019 modal measurement studies
- Modal ratios now match measured professional marimba bar spectra
- Body IR now simulates resonator tube coupling more accurately

## [1.4.0] - 2026-01-11

### Added
- **Export tuning files** - Save current tuning as Scala (.scl) and keyboard mapping (.kbm) files
  - SAVE .SCL and SAVE .KBM buttons in Custom tuning mode
  - Remembers last-used export directory for convenience
  - Standard Scala format compatible with other microtonal software

### Changed
- Renamed "SCALA" button to "CUSTOM" for clarity (Custom mode allows editing intervals)
- Interval table is now **non-editable in 12-TET mode**
  - Root cause: Table was editable but changes had no effect (12-TET ignores custom intervals)
  - All inputs disabled when 12-TET is selected, editable only in Custom mode
  - Prevents user confusion about why edits don't affect tuning

## [1.3.1] - 2026-01-10

### Added
- **LOAD button** - Opens file dialog to load preset files directly
- **Preset dropdown menu** - Click preset name to show dropdown with all presets
  - Separate sections for Factory and User presets
  - Currently active preset highlighted
  - Click to instantly load any preset

### Changed
- Preset name display now shows dropdown indicator (▼)
- Improved preset browser UX with direct selection

## [1.3.0] - 2026-01-10

### Added
- **Preset System** - Save and load complete patch states including tuning
  - Factory presets: Default Marimba, Bright Marimba, Soft Marimba, Just Intonation, Pythagorean, Quarter-Comma Meantone, Baroque A=415, Concert A=442
  - User presets saved to `~/Library/Application Support/Ouaricon Marimba/Presets/User/`
  - JSON format for easy editing and sharing
  - Preset browser in header: ◀ ▶ navigation, SAVE button with file dialog
  - Each preset stores: all 7 APVTS parameters, tuning intervals (any scale size), scale name, tonic note
- **DAW Session State** now includes tuning configuration
  - Custom tuning intervals persist when saving/reloading DAW projects
  - Tonic note (transposition) is preserved
  - Scale name is restored
- New C++ PresetManager class for save/load/list operations
- Native functions for WebView: savePreset, loadPreset, getPresetList, getCurrentPreset, selectNextPreset, selectPreviousPreset, deletePreset

### Changed
- getStateInformation/setStateInformation now serialize complete tuning state (not just APVTS parameters)
- Preset name display in header updates dynamically when navigating or loading presets

## [1.2.6] - 2026-01-10

### Fixed
- Circular scale interval indicators now highlight polyphonically
  - Root cause: Only one note was tracked at a time (single atomic variable)
  - Added lock-free MIDI event queue to track all note-on AND note-off events
  - All held notes now highlight red simultaneously when playing chords
  - Velocity-based intensity: harder hits show brighter red (rgb(220,0,0)), softer hits show darker red (rgb(120,40,40))
  - Proper note-off handling ensures highlights clear when keys are released
  - Octave stacking support: multiple notes on same scale degree correctly tracked

## [1.2.5] - 2026-01-10

### Added
- Live VU meter in Sound tab now responds to audio output
  - Peak level measurement after all processing (synth + body resonance + output gain)
  - Ballistic needle motion: fast attack (0.5), slow decay (0.08)
  - Scale: -60dB to +3dB with full semicircle sweep (-90° to +90°)
  - Dynamic needle color: green (quiet) → red (loud) gradient
  - 30 FPS update rate via C++ timer and WebView events

## [1.2.4] - 2026-01-10

### Changed
- Increased dynamic range of velocity response (+6dB at max velocity)
  - Low velocity (1) remains unchanged
  - High velocity (127) now +6dB louder than before
  - Smooth linear scaling in dB between extremes
  - Independent of VEL_CURVE parameter (applied on top of curve shaping)
  - Makes the instrument more dynamically expressive

## [1.2.3] - 2026-01-10

### Fixed
- Waveform display in Sound tab now functions as a live oscilloscope
  - Root cause: Display was static (flat line), no audio data was being sent to WebView
  - Added lock-free WaveformFifo in PluginProcessor to capture audio samples
  - Added getWaveformData native function to provide 128-point downsampled waveform
  - WebView polls at 60fps using requestAnimationFrame for smooth display

### Changed
- Renamed "MALLET" knob label to "MALLET HARDNESS" for clarity
- Renamed "MATERIAL" knob label to "MATERIAL HARDNESS" for clarity
- Adjusted knob positions slightly to accommodate longer labels

## [1.2.2] - 2026-01-10

### Fixed
- Tonic now correctly sets the root note for interval calculations (not transposition)
  - In 12-TET: Tonic has no audible effect (all semitones equal)
  - In Just Intonation/Scala: Intervals are calculated FROM the tonic note
  - When tonic = D, D is the 1/1 reference; other notes tuned relative to D
  - C still plays as C, but tuned as an interval from D
- Frequency table now rebuilds when tonic changes

## [1.2.1] - 2026-01-10

### Fixed
- Tonic selector now has bi-directional navigation
  - Left arrow (◀) moves down: C → B → A# → ... → C# → C
  - Right arrow (▶) moves up: C → C# → D → ... → B → C
- Keyboard always shows C-D-E-F-G-A-B (physical layout, not relabeled)

## [1.2.0] - 2026-01-10

### Added
- Tonic note selection in Tuning tab
  - Click the "Tonic" selector to cycle through C, C#, D, ... B
  - Updates interval list labels, pitch circle, and keyboard key labels
  - Only available for 12-tone scales

### Fixed
- Scale interval indicator flash bug: UI keyboard no longer causes permanent red lines
  - Root cause: Race condition when both UI and C++ timer called flashIntervalLine()
  - The second call captured already-red color as "original", restoring to red after timeout
  - Solution: Removed direct flashIntervalLine() call from UI keyboard handler
  - C++ timer now handles all note visualization uniformly (external MIDI + UI keyboard)

## [1.1.0] - 2026-01-10

### Added
- Circular scale indicator flashes red when ANY note is played (GUI keyboard, external MIDI, or DAW)
  - C++ Timer polls processor for note-on events and calls WebView via evaluateJavascript
  - Function exported to window scope for cross-thread communication
- A4 reference pitch dial resets to 440 Hz on double-click

### Fixed
- Keyboard animation bug: adjacent black key no longer depresses when white key is clicked
  - Root cause: Black keys were children of white keys, inheriting parent transform
  - Solution: Restructured HTML so black keys are siblings, positioned absolutely
- Black key click detection: right half of black keys now responds correctly
  - Root cause: Black keys extended outside parent container, clicks hit adjacent white key
  - Solution: Black keys as siblings with explicit left positioning (not right: -11px on parent)

## [1.0.0] - 2026-01-09

### Added
- Initial release
- Physically modeled marimba synthesis with bar/mallet interaction
- Microtonality support: 12-TET, Scala file loading, MTS-ESP stub
- WebView UI with botanical paper aesthetic
- Parameters: Mallet Hardness, Bar Material, Resonance, Velocity Curve, Output Gain
- Tuning parameters: Mode selection, A4 reference pitch (400-480 Hz)
- Body resonance via convolution IR
- Playable on-screen keyboard with MIDI output
