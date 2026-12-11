# O-ParametricEQ Changelog

## [0.12.2] - 2026-12-11

**New dials. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- Both dials are now the suite's fluted dial from the shared fluted-dial module 1.2.0: fluted rim, smooth cap, ink index line, printed dot scale with larger dots at minimum, centre and maximum. The rim and cap stay still; only the index turns. It replaces the seed knob and its turning stem.
- Both dials draw at 34 px at the same centres inside the unchanged 40 px click areas, so the printed scales clear the captions above them.
- The keyboard focus ring sits 1 px further out (offset 4 px instead of 3) so it clears the printed scale; its colour and dotted style are unchanged.
- The index and the dots are the page's brown ink (#3C2F2F) instead of the old stem's frame brown (#5C4033).
- Hovering lifts the body, cap and index only (1.05; 0.98 while pressed); the printed scale never moves. Captions, readouts and click areas do not move.

### Testing

- check-ui-labels 382 PASS, meter ballistics, preset-name fit, G9 (b) and the WebView2 gate all pass, unchanged from 0.12.1; check-i18n --strict-v2 passes.
- Renders at both editor frames (960 x 600 and the 800 x 500 minimum), 1x and 4x, in en / fr / zh-Hans, at rest, in all 8 gate states and with each ring dial keyboard-focused: every box outside the dials moves 0 px; the closest dot sits 1.9 px from the caption above (Output gain, top dot).
- Drag, readout value entry, double-click, Alt-click, the wheel and the arrow keys on Output gain and Gain scale give the same values as 0.12.1; host values put the index at -135 / -67.5 / +135 deg for 0 / 0.25 / 1; no dot moves on hover or press.
- Keyboard focus rings: the dial ring offset 4 px, 1.9 px outside its own dots.

## [0.12.1] - 2026-11-18

Two items left open by the dynamic-eq verification.

### Fixed
- A dynamic band switched from Stereo to Left, Right, Mid or Side and later back to Stereo could dip (or lift) by up to its full range for one release time, with nothing in the input to explain it. On Stereo the detector follows left and right separately and takes the louder; the right follower only runs on Stereo, so it kept the level it held when the band left Stereo and read it again on the way back. It now starts from the band's current envelope when the band returns to Stereo.

### Testing
- DY-xr gained a Stereo → Left → Stereo check with a level history on the right lane only (before the fix: −6.72 dB read after 3 s of silence; now −300 dB, offset +0.0).
- DY-xr now gates the reset at the end of the fade to bypass: 100 ms into a bypass the offset is +0.0, the detector is at rest and the Auto average is unseeded, and the first block after un-bypass starts from rest. The code was already right; nothing checked it (verify mutant V10 survived). V10 and a mutant that removes the fix above now both fail DY-xr.
- Sessions and presets are unaffected: the audio at range 0 and on bands that never change placement is bit-identical to 0.12.0.

## [0.12.0] - 2026-11-17

Dynamic EQ on the Bell, Low Shelf, High Shelf and Tilt Shelf bands (improvement milestone dynamic-eq).

### Added
- Five new parameters per band, 120 in all, every one automatable: Range (−30 to +30 dB), Threshold (−60 to 0 dB), Auto threshold (on / off), Attack (0.1 to 500 ms) and Release (5 to 5000 ms). Above the threshold, the band's gain moves toward gain + range, dB for dB, through a 6 dB soft knee. A negative range cuts more as the level rises; a positive range boosts more. At range 0 the band is static.
- The detector hears the band's own region of the input, before the equalizer, on the band's own placement. A Stereo band follows the louder of left and right. There is no lookahead, so the latency stays 0.
- Auto threshold: the threshold follows the band's own average level (about 2 s), and Threshold reads relative to it, as "dB rel" in the strip and in the host. The average holds through silence. For the first half second after a band is armed it settles fast (0.1 s), so a new band is useful at once.
- A second strip row, "Dynamics", under the band row: the Auto threshold toggle, Threshold, Range, Attack and Release, each lined up with the column above it. On Low Cut, High Cut, Notch and Band Pass the row is shown hatched and disabled, not hidden.
- The display shows a dynamic band's reach and its motion: a shaded span from the static curve to gain + range, and the live curve at 60 Hz with a thin line of the static curve under it. A dynamic band's node gets a ring (solid while the band moves, dashed while idle), drawn above the listen halo and set further out on the selected node. A small hollow node marks the live gain, and the readout adds the live offset ("−5.2 dB dyn").
- Factory preset "De-ess" (#14): a 0 dB Bell at 6.5 kHz, Q 2, with range −8 dB, Auto threshold at 0 dB rel, attack 1 ms and release 80 ms. It cuts sibilance by about 5 dB and leaves the rest of the voice within 0.5 dB, even when the sibilance is dense. The 13 existing presets are unchanged.
- English, French and Chinese text for the new controls. The suite glossaries gained Dynamics, Range and Auto threshold.

### Changed
- An edit never jumps the dynamic gain. Changing range, threshold, Auto, placement or Gain scale, or arming or disarming a band, moves it over 5 ms. The detector's own attack and release are not smoothed.
- Listen still plays the band's region without its gain. On a dynamic band, that is what the detector hears. The Threshold tooltip says so.
- Auto gain compensates the static curve only. The dynamic motion is not compensated, so the output does not pump.
- Gain scale scales the range along with the gain.
- Loading any preset returns every band's dynamics to their defaults, except what the preset sets.
- De-ess threshold 0 dB rel (Taylor, 2026-11-17). Auto threshold averages the band's own level, sibilance included, so at +6 dB rel dense sibilance raised the average above most of it.
- Sessions and presets from 0.11.0 and earlier load with every range at 0: their audio is bit-identical to 0.11.0. The saved state is version 2, and 0.11.0 keeps the new values through its own save.

### Known in this build
- The dynamic gain moves on the band's control grid (16, 32 or 64 samples, by sample rate), so it follows the detector 0.33 to 0.67 ms late at 48 kHz. Attack times below about 1 ms are rounded to that grid.
- With an attack shorter than the release, the detector reads a steady tone about 2.3 dB above its RMS level, so on tones the threshold acts about 2.3 dB lower than it reads. Auto threshold uses the same detector for its average, so a relative threshold is not shifted by it.
- A band that is re-enabled, un-bypassed or switched back to a gain type starts its detector from rest.
- The French for the new controls is not yet marked as reviewed. The Chinese stays a machine draft.
- Range and threshold edits on low tones are a 5 ms move. Listen for it when you automate them on bass.

## [0.11.0] - 2026-11-16

Stage 4, Phase 4.2 (polish validate). The hands-on pass in Logic and Reaper.

### Changed
- Listen on a node now needs Shift. Clicking or dragging a node in the display no longer solos its band. Hold Shift as you press a node, or press Shift while you hold one, to hear its band; let go of Shift or the mouse to stop. The strip's Listen button works as before. The Listen tooltip says so.
- The French text has been read and marked as reviewed, including the new Shift-to-listen sentences. The Chinese stays a machine draft.
- The 13 factory presets are unchanged after the listening pass.
- Typing a comma in a host's value field still reads it as a decimal point (`0,7` is 0.7), as JUCE and the plugin's own fields do. `1,200` therefore reads 1.2.
- Nothing audible: the audio is bit-identical to 0.10.0.

### Tested
- Logic (AU) and Reaper (VST3), on mono and stereo tracks: load, every factory preset, save and reopen the session; Reaper offline render at 96 kHz.
- Windows: the VST3 builds with MSVC and passes pluginval at strictness 10 on windows-latest.

## [0.10.0] - 2026-11-16

Stage 4, Phase 4.1 (polish build). Factory presets, host text, and the French and Chinese revision.

### Added
- 13 factory presets: Default, Vocal Presence, Kick Tighten, De-Mud, Air Shelf, Rumble Cut, Telephone, Hum Notch 50 Hz, Hum Notch 60 Hz, Gentle Master Tilt, Mono Low End, Side Air and L-R Pair Match. Loading one resets every other band to its default, and never changes the output gain or the bypass.
- An edited or renamed factory preset now reaches your presets folder without a version change, and leaves no stale copy behind. User presets are never touched.
- Host text in units: a host shows `1.20 kHz`, `+3.0 dB`, `0.71` and `100 %` instead of seven decimals. Typed values accept `1k`, `1.2 kHz`, `-3 dB`, `+3` or `150%`; text with no number keeps the parameter's default.

### Fixed
- Deleting the band you are listening to ends listen at once, instead of up to 130 ms later.
- The "All 24 bands are in use" tip keeps its size while it fades out.
- The output meter no longer dips for a frame at large host buffers (2048 samples and up) when the host's block timing jitters.
- At the smallest window size (800 × 500), the preset bar now has room for every factory name. Below 960 px wide, the header closes up and drops the "Analyzer" caption; the segment keeps its tooltip.

### Changed
- French and Chinese text revised against the suite glossaries, which now cover the EQ vocabulary. In Chinese the analyzer is 频谱分析仪 and its segments read 处理前 / 处理后; in French the mid signal is « signal central ».
- Nothing audible: the audio is bit-identical to 0.9.0.

### Known in this build
- "Mono Low End" cuts the low end of the side signal. On a mono track, every placement processes the one channel, so it becomes a 120 Hz low cut on the whole signal.
- The French is not yet marked as reviewed; the Chinese stays a machine draft.

## [0.9.0] - 2026-11-16

Stage 3, Phase 3.3 (analyzer, meter, fills, listen). The display now shows what is playing.

### Added
- Analyzer: Off, Pre, Post or Pre+Post spectrum behind the curve, with a 20 dB/s fall. Off stops the analysis entirely. Nothing is drawn above the session's Nyquist frequency.
- Output meter: two bars from −60 to +6 dB with a ruler, fixed green / ochre / red zones, and a peak line that holds for one second. It moves at the same speed on 60 Hz and 120 Hz displays, and stays steady at large host buffer sizes.
- Listen on drag: dragging a node solos that band while the drag lasts, then returns to the latched band (or to off). The strip's Listen button latches the selected band. Disabling or deleting the listened band, from the page, host automation or a preset load, ends listen.

### Fixed
- A NaN arriving while listen fades in, with no band running, is now cleared at its own block instead of a few blocks later.

### Changed
- Nothing else audible: with listen off, the output is bit-identical to 0.8.0.
- The shared `vu-meter` module is no longer used; the meter is drawn by the page.

### Known in this build
- The French and Chinese text are machine drafts, reviewed in Stage 4.

## [0.8.0] - 2026-11-15

Stage 3, Phase 3.2 (interactive response display). The curve is drawn, and the nodes are live.

### Added
- Response curve: the summed curve and each band's coloured wash, drawn from the plugin's own filter designs at the session's sample rate. It follows automation and preset loads, also with the transport stopped.
- Nodes: click the empty display to add a band there, drag a node for frequency and gain, scroll on it for Q, double-click it to reset its gain, and press Delete to remove it. Each drag, scroll and reset records as one automation gesture per parameter it changes.
- With all 24 bands in use, a click on the display shows "All 24 bands are in use" at the pointer, in English, French and Chinese.

### Fixed
- On a mono track, the curve now shows what the plugin plays (every band as Stereo), not the Left / Right / Mid / Side placement set on the band.
- Dragging a node whose type has no gain (Low Cut, High Cut, Notch, Band Pass), or with Gain scale at 0 %, no longer opens a gain automation gesture, so it no longer overwrites that band's gain automation in Touch or Latch.

### Changed
- Nothing audible: the output is bit-identical to 0.7.0.

### Known in this build
- No analyzer or output meter yet, and listen does not follow a node drag (Phase 3.3).
- The French and Chinese text are machine drafts, reviewed in Stage 4.

## [0.7.0] - 2026-11-15

Stage 3, Phase 3.1 (layout, bindings, scale check). The plugin now has its own editor.

### Added
- Editor: the v1 page at 960 × 600 (resizable 800 × 500 to 1600 × 1000), with the dragonfly plate behind the plot. Every band control, the header and the output section follow automation and preset loads, and edits on the page reach the host. Controls that do nothing for a band's type or slope are disabled.
- Presets: save and load user presets from the header. A preset never changes output gain or bypass. Factory preset names can't be overwritten.
- The editor opens in about a quarter of a second.

### Changed
- Nothing audible: the output is bit-identical to 0.6.0.

### Known in this build
- No response curve, analyzer or output meter yet, and nodes can't be dragged (Phases 3.2 and 3.3).
- The preset name shown after reopening a session is "Default".

## [0.6.0] - 2026-11-15

Stage 2, Phase 2.6 (analyzer taps, display model, listen). The engine side of the editor's band listen, analyzer and response curve; the editor itself comes in Stage 3.

### Added
- Band listen engine: solos the region of the input the listened band works on (a bell's band, a shelf's or cut's side of the spectrum), after auto gain and before output gain, so the solo plays at the input's level whatever auto gain is doing. It engages, changes band and lets go in 50 ms without a burst, even on a narrow band under heavy bass.
- Analyzer engine: pre and post spectra, calibrated (a −12 dBFS sine reads −12 dB at every rate). It costs the audio thread nothing while no analyzer is open or the analyzer is off.
- Display model: the response curve is drawn from the plugin's own filter designs at the session's sample rate, so the drawn curve is the plugin's exact response.

### Changed
- Nothing audible changes with listen off: the output is bit-identical to 0.5.0.

### Known in this build
- A steep low cut switched in under sustained bass can thump at a slope change (under listening).

## [0.5.0] - 2026-11-14

Stage 2, Phase 2.5 (output stage and auto gain).

### Added
- `output_gain` (±36 dB) and `auto_gain` work. Both move without clicks, and both are in effect from the first sample of a session and from the first sample after un-bypass. Nothing fades in.
- Auto gain follows the EQ curve, not the programme: it pulls the level back by the curve's average boost (or cut) over 40 Hz – 16 kHz, within −18 … +12 dB. Renders and null tests repeat exactly, offline or in real time.

### Changed
- Global bypass now crossfades whenever the output gain or auto gain is doing something, also with no band on.

### Known in this build
- A steep low cut switched in under sustained bass can thump at a slope change (under listening).

## [0.4.0] - 2026-11-14

Stage 2, Phase 2.4 (structural crossfades and bypass). Switching things no longer clicks.

### Changed
- Type, slope, placement, enable and band bypass changes crossfade over 20 ms and no longer click. A change made during a crossfade waits for it to end; the latest one wins.
- Global `bypass` crossfades to the dry signal over 20 ms, and the engine rests while bypassed. The host's own bypass route takes the same path.
- A band at exactly 0 dB costs nothing and leaves the signal bit-identical: 50 ms after its gain arrives at 0 dB it drops out of the processing, and with all bands at 0 dB (or `gain_scale` at 0 %) the output equals the input.

### Fixed
- An edit made while bypassed is in effect, settled, at un-bypass. Before, a frequency, gain or Q edit made during bypass ramped in for 20 ms afterwards.

### Known in this build
- `output_gain` and `auto_gain` do nothing yet.
- A steep low cut switched in under sustained bass dips for a few milliseconds.

## [0.3.0] - 2026-11-13

Stage 2, Phase 2.3 (continuous modulation). Parameter moves are smoothed.

### Changed
- Frequency, gain, Q and `gain_scale` moves are smoothed over 20 ms and no longer step. The filter keeps ringing through the move; a band that has arrived is bit-identical to one set there directly.
- The smoothing runs on a fixed grid counted from the start of playback (16, 32 or 64 samples by sample rate), so a move renders the same whatever the host's block size.
- A gain or `gain_scale` edit on a Low Cut, High Cut, Notch or Band Pass does no work.

### Fixed
- A non-finite input sample (NaN or infinity) no longer leaves the filters stuck: they are cleared at the end of the block and the output recovers from the next one.

### Known in this build
- Type, slope, placement and enable changes click: the band restarts from rest.
- Global `bypass` is a hard switch.
- `output_gain` and `auto_gain` do nothing yet.

## [0.2.0] - 2026-11-13

Stage 2, Phase 2.2 (static engine). The plugin equalises; parameter changes are not smoothed yet.

### Added
- The 24-band engine: eight types (Bell, Low Shelf, High Shelf, Low Cut, High Cut, Notch, Band Pass, Tilt Shelf), slopes from 6 to 96 dB/oct on cuts, shelves and tilt, five placements (Stereo, Left, Right, Mid, Side), `gain_scale` applied per band. Zero latency.
- Bit-exact output with no active band. A Left or Right band leaves the other channel bit-exact.
- 2 s tail reported to the host.

### Known in this build
- Parameter moves step: a band is redesigned at the next block start, with no ramp.
- Type, slope, placement and enable changes click: the band restarts from rest.
- Global `bypass` is a hard switch.
- `output_gain` and `auto_gain` do nothing yet.

## [0.1.0] - 2026-11-12

Stage 1 (Foundation). The plugin builds, loads and saves; it does not equalise yet.

### Added
- VST3, AU and Standalone targets (`aufx OuPQ OuDv`), mono and stereo layouts, zero latency.
- 196 host parameters in 25 groups: a global block (`bypass`, `output_gain`, `gain_scale`, `auto_gain`) and 24 bands (`b01_…` to `b24_…`: enabled, bypass, type, freq, gain, Q, slope, placement). Every parameter carries version hint 1. The 72 dynamic-EQ IDs (`bNN_dyn_*`) are reserved and not registered.
- `bypass` is the host bypass parameter.
- State format v1: `stateVersion`, `pluginVersion` and `uiLanguage` on the root, one `UI` child (analyzer mode, display range, selected band, editor size). A state with an unknown parameter, a missing parameter or a later `stateVersion` loads; a blob that is not ours changes nothing.
- Render harness (`tests/render-harness`) and a committed parameter-layout golden (`tests/golden/params.tsv`), tied to `parameter-spec.md` by `tests/golden/check_spec.py`.

### Notes
- Audio passes through bit-exact. DSP arrives in Stage 2.
- The editor is JUCE's generic parameter list until Stage 3.
