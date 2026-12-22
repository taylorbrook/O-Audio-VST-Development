# O-Strata Changelog

## [1.2.0] - 2026-12-22

Voice fixes from the December review: pitch bend, glide, free-running LFOs, Bandlimited aliasing, voice stealing and automation. No parameter, range, preset or state-format change. The 18 factory presets render bit-identical to 1.1.6.

### Fixed

- **Pitch bend applies from the first sample of a note.** A note played while the wheel was held up or down started unbent until the wheel moved again. A key whose note had ended bent kept that bend and came back detuned.
- **Glide starts from the previous note.** In Legato and Always, a note slid in from whatever pitch its voice had last played (A4 for a voice not used yet), and an isolated Legato note glided when it should not. The start phases are now also reset on each note in these modes, as they already were with glide Off. Legato follows the order of notes inside a host block.
- **Glide runs at the same speed in every register.** It now moves in pitch, not in Hz: an octave up and an octave down take the same time.
- **Free Run LFOs no longer jump at MIDI events.** Every note, controller or wheel event inside a host block sent the free-running LFOs back to the start of the block.
- **Bandlimited follows pitch modulation and warp.** Quality = Bandlimited chose its partials from the note's pitch alone, so Pitch modulation and the Sync, Window and Bend warps folded partials back from Nyquist. High notes with strong modulation or warp are cleaner, and also softer and darker, because the partials that folded are gone. FM warp is not covered; use 2x or 4x for bright FM sounds.
- **Stealing a voice no longer clicks.** The stolen voice's last sample now decays over 2 ms instead of dropping to 0 at once.
- **Automation no longer steps once per host block.** Level, pan, osc mix, warp amount, sub and noise level, cutoff, resonance, drive and filter envelope depth now ramp over 5 ms, as the terrain and orbit controls already did. When no voice is sounding all of them are set at once, so the first note after a preset load starts on the new values.
- **A pitch-wheel move keeps Note Expression tuning.** A Dorico microtonal note jumped back to its untuned pitch at the first wheel event.

### Testing

- New `O-Strata-voice-gate-check`: 78 checks pass on 1.2.0; 49 of the same 78 fail on 1.1.6. The render harness reads 170 of 173, the same three H9 rows as 1.1.6.
- Factory presets, 12 notes each from C2 to G8 through the full signal path, 1.1.6 against 1.2.0: 18 of 18 bit-identical.
- Not yet listened to.

## [1.1.6] — 2026-12-11

**New dials. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- All 81 dials are now the suite's fluted dial from the shared fluted-dial module 1.2.0: fluted rim, smooth cap, ink index line, printed dot scale with larger dots at minimum, centre and maximum. The rim and cap stay still; only the index turns. It replaces the vine value arcs.
- Each dial draws at the same centre inside its unchanged click area, sized so its printed scale clears the captions, section headers and neighbouring dials: 42 px in the 52 px standard areas; 54 px in the 64 px areas of the oscillator Position / Level and filter Cutoff dials; on the Effects tab 52 px in the 60 px areas and the four Mix dials at their full 72 px; A4 Ref at its full 64 px; the two footer dials 28 px in 44 px. Terrain tab: 56 px in 64 px, Freq and Size 64 px in 72 px, the image row 54 px in 56 px. The shared sizes are O-Prism's, so the two pages stay identical.
- The Master and Osc Mix dials sit on the dark footer strip: their dots print in the strip's caption colour; the index stays ink on the light cap.
- Greyed terrain dials stay greyed and inactive, as before.
- Captions, readouts and click areas do not move.

### Testing

- check-ui-labels 1810 PASS (unchanged from 1.1.5); ui_tip_render_check 3215 passed (unchanged); ui_layout_check 607 passed, 0 failed; ui_shell_diff_check shows the same 4 pre-existing differences against O-Prism; check-i18n --strict-v2 passes.
- Renders at the shipping frame (1200 x 800), 1x and 4x, in en / fr / zh-Hans, at rest and in all 42 gate states: every box outside the dials moves 0 px; the closest dot sits 1.3 px from the Osc A section header (Osc A Position, top dot); the terrain Freq dial and the image row border sit at the same 1.3 px.
- Drag, double-click value entry, Alt-click, the wheel and the arrow keys on Osc A Pan, Osc A Position, Reverb Mix, Master, A4 Ref and the terrain Freq, Mod X and Image Blur dials (Freq turns through its log-scale view, as before) give the same values as 1.1.5; host values put the index at -135 / -67.5 / +135 deg for 0 / 0.25 / 1; no dot moves on hover or press.

## [1.1.5] — 2026-11-25

Real-time defects fixed in the distortion, delay and reverb stages and in the voice allocator. No parameter, range, preset, state or UI change.

### Fixed

- **A host block longer than the prepared block no longer overruns memory in the distortion oversampler.** `Oversampling::processSamplesUp/Down` check the length only with a jassert, so in a Release build an oversized block (an offline bounce, or some hosts' first block) wrote past the stage buffers. Harness: prepare 256 + one 1024 block segfaulted in 1.1.4 (exit 139). `DistortionProcessor::process` now runs its core in chunks no longer than the prepared block.
- **Delay and Reverb keep their dry signal on an oversized host block.** Their `DryWetMixer` dry FIFO holds exactly the prepared block, and `fifo.write()` clamps silently, so in 1.1.4 everything past that point lost its dry path. At mix 0.5, prepare 256 fed 1024 blocks was off by up to 0.448. Both `process()` functions now chunk to the prepared block, as the distortion stage does.
- **Distortion Mix no longer combs.** The default-constructed `DryWetMixer` has zero delay capacity, so `setWetLatency (3.14)` did nothing and the dry signal ran about 3 samples ahead of the oversampled wet signal. At 50 % mix this read −6.0 dB at 5 kHz and −4.6 dB at 10 kHz. Sizing the mixer alone is not enough: the 2x polyphase IIR is not linear phase, so a constant dry delay still nulls near Nyquist (measured −2.0 dB at 15 kHz and −34 dB at 19 kHz). Dry and wet are now mixed in the oversampled domain, before downsampling. Both pass through the same filters, so the 50 % mix matches the fully wet response within 0.000 dB from 100 Hz to 19 kHz. The `DryWetMixer` is gone; the mix keeps its linear rule and its 50 ms smoothing.
- **Voice stealing no longer allocates on the audio thread.** JUCE 8.0.15 `Synthesiser::findVoiceToSteal` frees and reallocates its scratch array on every steal (48 allocations over 24 steals in 1.1.4). `StrataSynthesiser.h` is a verbatim port of O-simpleWavetable's `WtSynthesiser.h`: the same steal policy over a fixed array.
- **Reported latency is rounded, no longer truncated** (`juce::roundToInt`). The 2x IIR latency is 3.1373 samples, which rounds to 3, so the reported value stays 4 (distortion on) and 1 (bypassed). This only hardens the code against a future oversampler change.

### Testing

- New harness gates, all part of `--gate all`:
  - `fxblock`: DistortionProcessor, 4 shaper types at mix 0.5, prepare 256 and 100 against prepare 1024, fed 8 × 1024 blocks: bit-identical. DelayProcessor and ReverbProcessor at mix 0.5, prepare 256 and 100 against prepare 1024, 1 s in 1024 blocks: bit-identical. The whole processor with distortion, delay and reverb on, prepare 256 + 24 × 1024 blocks against prepare 1024: bit-identical.
  - `drywet`: shaper in its linear region, 50 % mix against fully wet at 100 Hz – 19 kHz: ≤ 0.01 dB (measured 0.000 dB).
  - `steal`: 24 notes over 16 voices with `malloc_logger` armed on the audio thread: 0 allocations, liveness malloc counted 1.
- Negative controls, run with the same harness on the 1.1.4 sources: `fxblock` segfaults (exit 139); with only the Delay/Reverb chunking removed, their rows read max |d| 0.448 and the processor row 0.244; `steal` counts 48 allocations, `drywet` reads 5.97 dB.
- `--gate all`: 170 / 173. The 3 failures are all H9 (block-size invariance, max |d| 3.7e-5 against 1e-5). They are **pre-existing**: the 1.1.4 sources fail H9 with identical figures in this harness. See Known issues.
- pluginval (strictness 5) SUCCESS and `auval -v aumu OuSt OuDv` SUCCEEDED on the installed `-dev` bundles (1.1.5).

### Known issues

- **H9 block-size invariance fails, unchanged from 1.1.4.** The default patch rendered at block sizes 64 / 256 / 1024 differs by up to 3.7e-5 (gate 1e-5), with the note-on at sample 0 or sample 37 and in the Bandlimited row alike. It was 162 / 162 at Stage 4 Round B (2026-09-13). The 1.1.4 release ran only `--gate tuning`, so this regression landed somewhere between Round B and 1.1.4. Not investigated here.
- Out of scope, noted: `fillRampRows` holds the last ramp sample on an oversized block (safe).

## [1.1.4] — 2026-11-03

The tuning engine catches up with scala-tuning-engine 3.3.0 wherever the module was ahead (module convergence step 3). O-Strata's `TuningEngine` is a fork of O-Prism's, so it takes O-Prism 1.30.4's engine verbatim (only the licence line differs). It stays a fork, keeping the four places where it is ahead of the module: session persistence of the tuning and .kbm state (WR-17), the 13-degree Bohlen-Pierce preset (IN-07), the atomic pitch-bend range, and the locked `isNoteMapped`. No parameter, range, preset or UI change. Built-in presets, loaded .scl files and well-formed .kbm files sound exactly as in 1.1.3.

### Fixed

- **Malformed .kbm files can no longer produce unplayable notes.** A key whose mapped frequency is not finite, below 1 Hz or above 100 kHz now plays at 12-TET, as an unmapped key does.
- **A mapped degree past the end of the scale wraps into the next period** (Scala spec, IN-09). It used to clamp to the period, so two different degrees could play the same pitch.
- **.kbm reference frequency:** a reference of 0 Hz now follows the master tune instead of freezing the A4 in force when the file was loaded. A reference between 1 and 8 Hz is used as written, and one above 20 kHz is clamped to 20 kHz; both used to fall back to the A4 in force at load time.
- **Stricter .scl parsing:** only the first token of a pitch line is the pitch, a ratio with two slashes (`3/2/5`) is rejected, an over-long digit string can no longer load an infinite pitch, and a tab after the note count is accepted.
- **.kbm octave degree is clamped to 4096**, the .scl degree ceiling.

### Changed

- Adds the scala-tuning-engine 3.2.0 KBM reference API (`getKbmReferenceNote`, `getKbmReferenceFrequency`, `setKbmReferenceFrequency`), with the file's reference kept apart from the active one. The 1c5dca67 Scala-mode fix was already in O-Strata.
- Saved sessions gain `kbmActiveRefFrequency` and `kbmFileRefFrequency`. `kbmRefFrequency` keeps its old meaning, so 1.1.3 still opens a 1.1.4 session in tune. 1.1.3 sessions open unchanged.

### Testing

- `TuningEngine.{cpp,h}` are byte-identical to O-Prism 1.30.4's apart from the licence line, and the 1.1.3 copies were byte-identical to O-Prism 1.30.3's, so O-Prism 1.30.4's engine-dump and session-reopen results carry over. `PluginProcessor` uses the same engine calls as O-Prism (`writeStateTo`/`restoreStateFrom`, the same setters).
- Module `parity_gate.py`: strata 17/17. Strata and Prism parity dumps are identical. 1.1.3-vs-1.1.4 parity dump: 43/45 equal; the 2 that differ are the intended `scl.tworatios` and `kbm.degree_wrap`.
- Module unit tests built against this tree: 29/34; all 5 failures (CR-09, IN-17 ×2, IN-07 export, WR-20) are in ScaleGenerator, EmbeddedTunings and TuningExporter, which this release does not touch. Same 5 as O-Prism 1.30.4.
- Seeded offline renders (render harness, 1.1.3 tree vs 1.1.4 tree, tuning update delivered before the note): 396/396 bit-identical — 11 tuning presets × tonic 0/2/7 × A4 440/432 × stretch 1/1.02 × notes 36/60/84, 128 distinct outputs, all finite. Harness `--gate tuning` 6/6.
- auval and pluginval (strictness 5) pass.

### Known issues

- Pre-existing, inherited from O-Prism and unchanged from 1.1.3: restoring a state with no .kbm onto an instance that already has one keeps the old mapping (`restoreStateFrom` resets the KBM only when the incoming state carries one).

## [1.1.3] - 2026-10-26

Hover-help preference no longer shared with O-Prism (ui-hardening-phase0). No DSP, parameter, preset or state change; no visual change.

### Fixed

- **The hover-help On/Off switch is O-Strata's own.** Strata inherited O-Prism's `localStorage` key (`oprism.tipsEnabled`). Both pages are served from the same WebView origin, so on macOS turning hover help off in one plugin turned it off in the other. Strata now stores it under `ostrata.tipsEnabled`.

### Note

- Strata's hover-help switch resets to its default (On) once after updating. The old value cannot be carried over: the old key belongs equally to O-Prism.

## [1.1.2] — 2026-10-19

### Fixed

- **Clicking another dial now applies a typed value.** With a value-entry field open, pressing on a different dial left the field open and its readout frozen. The press now applies the typed value and closes the field before the new drag starts.

## [1.1.1] — 2026-10-19

### Changed

- **Master volume now starts at −6 dB (50%)** on new instances (it was 80%). It stays the last stage of the chain. Factory presets no longer set it, and loading or saving a preset leaves it where you put it. Saved sessions recall their stored level unchanged. Alt/Option-click on the knob now resets it to 50%.

## [1.1.0] - 2026-09-26

This is the UI pass from the 260924-nho design review (Phase C). It adds a CSS custom-property palette, AA text colours (R4), the 9px text floor, the bundled EB Garamond face (R5) and keyboard/ARIA knobs (R7). O-Strata's page is a fork of O-Prism's, so O-Prism v1.30.0's pass was applied to it as a patch: 61 of its 66 hunks applied cleanly. The inherited shell is pixel-identical to O-Prism v1.30.0 again, and `ui_shell_diff_check` measures 0 px on all four inherited tabs. The O-Strata-only regions were tokenised and fixed by hand. The release is MINOR because the change is visible and adds keyboard access. **There is no DSP, parameter, range, type or state-format change.** No processor file was touched. The only C++ change is four `getResource()` branches for the fonts.

### Changed

- **The palette is custom properties.** The `:root` block is O-Prism's 38 tokens plus one new one, `--notice-ink`. It replaces every hex literal in the stylesheet. Before this release there were no custom properties and 208 literals. Canvas `fillStyle` and `strokeStyle` values in the script stay literal, because neither accepts `var()`. The `rgba()` alpha variants are unchanged.
- **Text tokens are AA on every paper stop.** The shared shell takes O-Prism's split:
  - Text uses `--text-muted` `#6A5641`: 5.03 on the darkest stop, 5.68 on `#F5E6D3`. That includes the knob values, which were `#A08870` at 2.57–2.91.
  - Borders and fills keep `#8B7355` as `--rule-muted`.
  - Captions on the bark strips use `--text-muted-on-dark` `#B8A08C`.
  - Fills under light text use darker tokens (`--leaf-fill`, `--slate-fill`, `--walnut-fill`).
  - Scale-deviation inks are now at full opacity.
- **O-Strata-only text:**
  - The Terrain toolbar captions, the readout, the hint line and the ⬡ / ≋ view glyphs move to `--text-muted`. The hint was `#8B7355` at 0.85 alpha.
  - The active quality segment and the Osc A/B buttons use `--slate-fill`, and the active view glyph uses `--leaf-fill`. The same colours apply on O-Prism.
  - The readout's *approx.* suffix loses its 0.8 opacity, which had put it at 3.70. The italic still sets it apart.
  - The terrain HUD stays quiet at rest and goes full on hover, as before. At rest it is now `--text-body` at 0.85 (4.83), where it was `#8B7355` at 0.72.
  - The source-missing / import notice ink moves from `#C9822B` (2.35 on its own amber wash) to `--notice-ink` `#8A4A0C` (5.14). The wash and the border keep the lighter amber.
- **9px floor.** O-Prism's 15 rules at 8px, the circle-view degree labels on the canvas, and O-Prism's four width re-pins all come across with the patch: `#lbl-filt-routing` 88px, `#select-glideMode` 68px, `.tonic-label` 32px, `.octave-stretch-label` 45px, and `.footer-param` min 46px. The O-Strata-only rules were already at 9px or above.
- **One text face, bundled.** EB Garamond comes from `modules/ui/eb-garamond` 1.0.0 by direct embed: 4 `SOURCES` lines, 4 `getResource()` branches, and `css/eb-garamond.css` linked ahead of the inline sheet. Every `font-family` resolves through `--font-serif` or `--font-mono`, including the terrain HUD, which was on a bare `'SF Mono'` stack. The bare `'Garamond'` entry is dropped, and form controls inherit the page face.
- **Keyboard and ARIA knobs.** This covers all 81 knobs, including the 14 Terrain-tab knobs bound to proxy states. It uses O-Prism's `makeKnobAccessible()`, which was ported from O-ReverseDelay.
  - `role="slider"`, `tabindex="0"`, `aria-valuenow`/`aria-valuetext` (the readout string) and `aria-labelledby` (the caption).
  - The arrow keys make one bracketed gesture per press. The step is 0.02, floored at one parameter step.
  - **Enter** opens the inline value entry.
  - A wheel scroll is bracketed as one gesture, and a horizontal-dominant wheel is ignored.
  - A window blur ends a drag.
  - A mousedown focuses the knob, and there is a dotted `:focus-visible` ring.
  - The knob-setup hunk was ported by hand. It was the only functional reject, and it failed only because O-Strata's `formatFn` takes `(norm, scaled)`.
- `tests/ui_shell_diff_check.js`: the header and the log line now name O-Prism v1.30.0 (`c9bab23b`) as the reference. The gate's logic is unchanged.
- The first launch of 1.1.0 regenerates `Factory/` once with identical content, because the bank stamp is `JucePlugin_VersionString + "+" + sha`. `User/` is never touched.

### Measured (v1.0.0 → v1.1.0, served page at the shipping 1200×800 frame, all states in `tests/i18n-states.json`)

| Gate | Before | After |
|---|---|---|
| `measure-ui.js --contrast`, per language (en = fr = zh-Hans) | 270 / 683 below AA (39.5%), 58 under 9px, min 1.36 | 73 / 683 (10.7%), **0 under 9px** |
| — of which on **active** controls | 197 (270 − the 73 inactive, all already below AA) | **0** |
| `check-ui-labels.js` (en / fr / zh-Hans) | ALL CHECKS PASSED | ALL CHECKS PASSED |
| `tests/ui_layout_check.js` | 607 / 0 | 607 / 0 |
| `tests/ui_shell_diff_check.js` | **red**: 4 tabs, 10,410–50,695 px (the O-Prism working tree had moved to v1.30.0) | **0 px** on synth / mod / tuning / effects; the planted-defect control is live |
| `tests/ui_tip_render_check.js` | ALL PASSED (3215) | ALL PASSED (3215) |
| `check-i18n.js` | ALL PASS | ALL PASS |

**The 73 that remain are all inactive controls, which WCAG exempts.** It is the same set that O-Prism v1.30.0 leaves:
- 41 are in bypassed effect sections (`opacity: 0.35; pointer-events: none`).
- 32 are in the 16 disabled mod-matrix rows (`opacity: 0.45`).

The Terrain tab has none.

A stub-page keyboard probe checked the following, with 0 page errors and 0 404s:
- 81 sliders, all tabbable, all labelled, all with valuetext.
- ArrowUp ×2 / ArrowDown moves Level 80 → 84 → 82%, and valuetext follows.
- Enter opens entry.
- A horizontal wheel leaves the value unchanged, and a vertical wheel steps it.
- A mousedown focuses the knob.
- `document.fonts.check('EB Garamond')` is true.

The stub hard-codes `interval: 0` (`serve-ui.js:324`), so it cannot show the one-step floor on Unison, and its `sliderDragStarted`/`Ended` are no-ops. Both are verified by reading the code, which is identical to O-Prism's. A hands-on DAW check is still pending.

## [1.0.0] - 2026-09-13

O-Strata is a microtonal **wave-terrain** synthesizer: two oscillators each trace an
orbit across a 2-D height field and read the surface as their waveform, with the whole
microtonal engine, preset system and UI shell inherited from O-Prism. This is the first
complete version — installed locally, not published.

### Added

- **The live wave-terrain oscillator.** Six analytic terrains (Sine Product, Radial
  Rings, Saddle, Ridged Cosines, Mitsuhashi, Cosine Wells) × eleven orbit curves
  (Ellipse, Superellipse, Limaçon, Epitrochoid 3 / 5 / 7, Hypocycloid 3 / 5 / 7,
  Butterfly, Squarcle), each with Size, Aspect, Rotation, Centre X / Y and Orbit Mod;
  Terrain Freq, Mod X, Mod Y, Saturation; **Feedback** with Damp (the scan point rides
  its own displaced trajectory); pitch tracking; per-oscillator unison 1–4 with detune
  and width. Quality is 2× (default), 4×, or **Bandlimited** — a degree-16 Chebyshev
  projection of the terrain, truncated per pitch so the orbit's own harmonic bound sits
  under Nyquist with no oversampling at all.
- **PNG terrain import.** By chooser or by dropping a greyscale PNG on the big view or
  either oscillator's mini canvas, with Blur and Edge Mode (Mirror / Window). The image
  is projected into the same Chebyshev set in Bandlimited mode, and the readout reports
  how much of the picture survives the bandlimit.
- **Imports persist in both forms.** A PNG of 2 MB or less is embedded in the session
  and in the preset; a larger one (up to 8 MB through Import… / Locate…) is stored as
  its absolute path plus SHA-256. A missing source plays **Sine Product** rather than
  silence, shows a sticky notice, and offers **Locate…**, which re-links only a file
  whose hash still matches the preset.
- **18 factory presets** across Init, Pads, Drone, Lead, Bass, Pluck, Keys, Sequence and
  FX, covering every terrain, every orbit, feedback and Bandlimited. Two notes the
  preset files cannot carry themselves: **Pierce Bell** wants the Tuning tab at
  Bohlen-Pierce, and **Your Terrain Here** is the placeholder for a dropped PNG.
- **The Terrain tab**: a real 3-D view of the surface with the orbit drawn on it, the
  scan point where the voice actually is, the amber feedback trail, drag / wheel /
  ⌥-drag gestures that edit the active oscillator, the ≋ last-cycle view, and a readout
  that says exactly what the mode is doing (`2× · 16 partials at C4`,
  `Bandlimited · … · approx.`, `image projected at F = 1 · fit N %`,
  `silent above <note>`).
- **Inherited from O-Prism v1.24.0**: the microtonal tuning engine (24+ factory tunings,
  Scala / KBM import, EDO generators), the preset system, the five effects, the
  modulation matrix (46 destinations) and the interface in **English, French and
  Simplified Chinese**.

### Behaviour to know

- **Latency** is a constant **+1 sample** on top of whatever the distortion oversampler
  reports, on every Quality setting (ARCHITECTURE Decision 5). It is reported to the
  host, so a DAW compensates it.
- **There is no wavetable mode.** O-Strata reads a live surface, not a baked table; the
  superseded baked-geometry sources ship as an O-Prism factory bank instead
  (ARCHITECTURE Decision 6). Baked sources are a v1.1 item.
- **2× is the default Quality**, and **Bandlimited is the showpiece** (ARCHITECTURE
  Decision 8) — it is the mode that makes the aliasing floor disappear, at the cost of
  Terrain Freq being fixed per set.
- The terrain oscillator's CPU cost (PERF-02) is measured as a *delta* against a
  kernel-bypass baseline, not as a total, so the figure does not move with the rest of
  the synth.

### Known limits

**Bandlimited mode.** Terrain Freq is clamped to 0.25–2 and is not a live per-voice
destination (the coefficient set is per-F, published off-thread). At the top of the
keyboard the per-pitch truncation can remove every harmonic a pair has: 17 of the 144
terrain × orbit rows measured at A6 are muted this way, all of them
Epitrochoid 5 / 7 or Hypocycloid 7. This is audible as the note going silent, so the
readout carries a **`silent above <note>`** line whenever it applies. Feedback breaks
the trigonometric-polynomial bound the truncation depends on, which is why the readout
says *approx.* once Feedback > 0.

**Persistence.** A PNG above 2 MB is linked by **absolute path** — a preset made that
way opens on another machine with the "Source missing" notice and Locate…. Drop embeds
up to 2 MB; larger PNGs go through Import…, which links them by path. A preset without
an image clears both terrain slots on load. A user preset stores normalised parameter
values, so reloading one moves a skewed-range parameter by at most one float ulp against
the live patch (render delta ≤ 5e-8) — preset storage, not the image path, which is
SHA-exact.

**Windows.** *Named deferral — owner none, blocked on hardware. No human sees the
Windows UI this milestone.* CI now builds the VST3 under MSVC with WebView2 and runs
pluginval at strictness 10, which opens the editor: that proves the code compiles, the
plugin loads, and a silently-blank WebView would surface as an Editor-Automation failure
rather than passing green. It does not prove the UI is correct.

**PERF-03 (WKWebView frame time)** has no measured figure yet. The scripted Standalone
burst could not reach the WebView without taking the screen from the user; the row is
pending and carried as `stages/4-polish/LISTENING.md` Table C row 1 (Stage 3 human
row 1). No `gl.finish()` flag was added.

**Sample & Hold LFOs** draw from a clock-seeded RNG in production, so a patch using the
S&H shape is not sample-identical between runs (it is seeded deterministically only
under the offline render harness). Every other LFO shape is bit-reproducible.

**Inherited:** `stereoWidth` has no UI binding (from O-Prism).

### Technical notes

**Harness.** `--gate all` is 162 checks, 0 failures, 111.7 s on an M4 Max. H2 passes all
20 factory-preset rows (18 presets; two of them also gate oscillator B) and is now
bit-stable across runs. H6 holds `nonharm/max ≤ −60 dB` on all 198 grid rows at 2×
(worst −70.7 dB, Mitsuhashi × Epitrochoid 7 at A2) and `≤ −90 dB` on all 127 sounding
Bandlimited rows (worst −98.4 dB). H8 counts 0 allocations across 100 Quality / terrain /
orbit changes under 16 held notes. The orbit golden holds the JS port of `Orbits.h`
within 2.93e-6 over 44 curves.

**The audio-thread Chebyshev evaluator (Stage 4 Round B, D4).** `clenshaw2D` was
replaced on the audio thread by `chebEvalPadded`, which reads a padded 17 × 20
coefficient copy (pad lanes zero, `alignas (16)`) with fixed trip counts and per-row
4-lane dot products — plain portable C, no intrinsics. Measured over 1e6
dependency-carried evaluations on an M4 Max: **83.9–95.2 ns → 28.0–30.3 ns** (2.8–3.4×),
taking the H7 Bandlimited oscillator delta from **11.69 % to 4.46–4.54 %**, level with
the 2× path's own 4.46 %. Accuracy is contracted rather than assumed: max
|`chebEvalPadded` − `clenshaw2D`| = 9.775e-06 over 100 000 uniform points on a random
coefficient set (bound 2e-5) and 2.980e-07 on a projected set (bound 1e-6); both float
forms sit within 3.4e-06 of a double reference. Regression: the 144 Bandlimited H6 rows
moved by at most **0.100 dB**, with the truncation-muted and bound-equality sets
identical and the 2× / 4× / 1× rows bit-identical. `clenshaw2D` is unchanged and still
serves the three off-thread consumers.

**CI (COMPAT-02).** `.github/workflows/ci-tests.yml` takes a `plugin` dispatch input;
`gh workflow run ci-tests.yml --ref main -f plugin=O-Strata` builds the render harness on
macOS and runs `--gate all` plus the orbit golden, and builds the VST3 under MSVC with
WebView2 on Windows and runs pluginval at strictness 10. Three dispatches were made from `origin/main`. The **Windows job passed all three times** (6m35s / 6m01s / 6m12s): MSVC compiled the plugin TUs, WebView2 linked, the VST3 loaded, and pluginval strictness 10 completed every suite including Editor, Open-editor-whilst-processing, Editor Automation and Fuzz parameters, exiting 0 under `pipefail`. The **macOS job built the harness and ran the orbit golden at 44 / 44, worst 2.93e-6 — identical to the local figure** — and ran all 162 `--gate all` checks, of which two are wall-clock rows that the runner (Apple M1 Virtual, ~2.6× slower than the dev machine at 288–304 s against 111 s) does not meet: the scheduler's publish-latency row (264 / 176 / 154 ms against a 120 ms threshold) and, on two of three runs, the H7 Bandlimited row. **The local thresholds were deliberately not loosened**; a runner-appropriate band is a v1.1 item. Latest run: <https://github.com/taylorbrook/O-Audio-VST-Development/actions/runs/34809565500> at `dcbc609a`.

**Validation.** pluginval strictness 10 `SUCCESS` on the installed VST3 **and** AU;
`auval -v aumu OuSt OuDv` → `AU VALIDATION SUCCEEDED`; `auval -a` lists the plugin once
on a cold rescan; the installed binaries are byte-identical to the build tree's. The
on-disk factory bank is 18 JSONs in 9 category folders under the content stamp
`1.0.0+18c17735821c`.

### Stage history

The per-stage entries below are the development record, kept verbatim.

**Foundation.** O-Strata is forked from O-Prism v1.24.0 (commit `e88ec412`,
2026-09-07) as a new, independent plugin: `PLUGIN_CODE OuSt`, product name
`O-Strata`, APVTS state identifier `OStrataParameters`, its own preset folder.
O-Prism is untouched and the two plugins coexist in a host.

Stage 4, Round B — audio-thread evaluator, harness determinism, CI Windows, release-ready (Phase 4.2, 2026-09-13):
- **The audio thread stopped running Clenshaw.** `chebEvalPadded` reads a padded 17 × 20
  coefficient copy (pad lanes zero, `alignas (16)`) with fixed trip counts and per-row
  4-lane dot products — portable C, no intrinsics, no architecture `#if`.
  `buildChebWeights` writes the padded layout by loop index, so DSP-05's
  branch-free-on-data property is unchanged. Measured 83.9–95.2 ns → 28.0–30.3 ns
  (2.8–3.4×); H7's Bandlimited oscillator delta 11.69 % → 4.46–4.54 %, now a **check**
  against the same run's 2× delta + 2.0 rather than a reported row, with the `machine:`
  line reading `juce::SystemStats::getCpuModel()`. `clenshaw2D` is untouched and still
  serves `ChebyshevProjector`, the `TerrainScheduler` readout and `TerrainViewFeed`.
- **Accuracy is contracted, not assumed.** `--gate clenshaw` grew three checks: both
  evaluators' ns figures (reported), `max |chebEvalPadded − clenshaw2D| ≤ 2e-5` over
  100 000 uniform points on a random set (measured 9.775e-06), the same `≤ 1e-6` on a
  `projectAnalytic` set (measured 2.980e-07), and the distance to a 17-term double
  recurrence (3.41e-06 / 2.49e-07, reported). Regression: the 144 Bandlimited H6 rows
  moved by at most 0.100 dB, with the truncation-muted (17) and bound-equality (13) sets
  identical and the 2× / 4× / 1× rows bit-identical; H1's Chebyshev identity row is
  unchanged at −128.3 dB and H9's Bandlimited row is still `0.000e+00`.
- **Harness renders are now fully deterministic.** The Sample & Hold LFO drew from a
  clock-seeded `juce::Random`, so the one preset that uses it (Squarcle Storm) reported a
  different H2 figure on every run. `LFO::seed()` is now called for the four voice LFOs
  from the harness phase seed at note-on; **production is untouched** and keeps the
  clock-seeded RNG. `--gate H2` ×3 is byte-identical, Squarcle Storm reads −3.6 dB /
  100 % every time, and all 20 preset rows pass.
- **CI covers O-Strata.** `ci-tests.yml` takes a `plugin` dispatch input; the macOS job
  builds the render harness and runs `--gate all` plus the orbit golden, the Windows job
  builds the VST3 under MSVC with WebView2 and runs pluginval at strictness 10. The
  O-Octagon steps are unchanged behind an `if:`.
- **Listening material.** New `--gate exportPresets` renders all 18 factory presets
  through the real signal path (no FX bypass) to `tests/exports/presets/`; the 198-file
  grid golden is now LF-terminated so `shasum -a 256 -c` reads it directly.
  `.planning/stages/4-polish/LISTENING.md` carries the sitting.
- **Build**: `if(OUARICON_BUILD_TESTS AND APPLE)` makes the harness's macOS-only TU an
  explicit guard rather than an omission; `logViewPerf` writes through
  `juce::FileLogger::getSystemLogFileFolder()`, unchanged on macOS and no longer a fake
  `Library/Logs` tree on Windows.

Stage 4, Round A — persistence, fallback, Locate…, factory bank (Phase 4.1, 2026-09-12):
- **The imported PNG survives the session and the preset.** The `terrainImports`
  state child carries one `<slot osc form name sha256 size data|path/>` per oscillator
  that holds an import: a PNG of **2 MB or less is embedded** as standard base64, a
  larger one is stored as its absolute **path + SHA-256 + name**; the same fields ride
  every preset as `customState`. A restore re-imports through the Stage 2 API before
  the view's re-push generation moves, so the map lands within one push interval; a
  path-form file is re-read only when its contents still hash to the slot's SHA-256.
- **A missing source is heard, not silent.** An `Imported…` oscillator with no image
  now plays **Sine Product** at the same Terrain Freq / Mod X / Mod Y (before this
  round it produced nothing), the wireframe shows the same surface, and the sticky
  "Source missing — using library fallback" notice grows a **Locate…** button. Locate…
  re-links a file only when its SHA-256 matches the preset; a different file is refused
  for 4 s with "Different file — hash does not match the preset" and the terrain is left
  alone (Import… is one click away and re-stamps by definition).
- **Two import caps.** A dropped PNG still embeds up to 2 MB (`Image over 2 MB — not
  imported` unchanged). **Import…** and Locate… now accept up to **8 MB** (`Image over
  8 MB — not imported` above that); a PNG between 2 and 8 MB is linked by path. The cap
  constants live on the processor; the editor's copy is gone.
- **Factory bank: 18 presets** (Init + 17) covering all six terrains, all eleven
  orbits, feedback (Chatter Lead, Folded Bass, Squarcle Storm), Bandlimited (Pierce
  Bell, Wells Drone, Glass Rings) and the five BRIEF use cases (Breathing Pad, Chatter
  Lead, Pierce Bell, Your Terrain Here, PD Organ). Categories Init, Pads, Drone, Lead,
  Bass, Pluck, Keys, Sequence, FX; `Init` sorts first in the dropdown. Two notes the
  preset files cannot carry: **Pierce Bell** wants the Tuning tab set to Bohlen-Pierce
  (a preset never changes the tuning); **Your Terrain Here** is the placeholder for a
  dropped greyscale PNG — a saved User preset keeps the image. The bank is stamped
  `1.0.0+<sha256(bank)[0:12]>`; on a stamp mismatch the factory folder is swept and
  regenerated, so the Stage 1 `Init`-only bank (and any future orphan) cannot survive a
  bank edit. Every preset passes H2 at C4 on oscillator A (and B where it sounds):
  Breathing Pad −1.9 dB, PD Organ −3.3 dB, Butterfly Choir −4.5 dB, Squarcle Storm
  −3.8 dB at its centre (0.23, 0.21) (the default centre read −6.9 dB / 0 %), all others
  0.0 dB with 100 % of windows.
- **preset-manager v1.0.7** (module + O-Strata's copy): `customLoad` fires with an empty
  var when a preset carries no `customState`, so an image-less preset after an image
  preset clears the terrain slots instead of leaving the image live.
- **i18n**: five new keys (`label.locate`, `label.locateMismatch`,
  `label.importTooLargeFile`, `tip.terImport`, `tip.terLocate`; fr unreviewed, zh-Hans
  at `'mt'` → 53 rows); Import… and Locate… now carry tooltips (tip gate 120 → 122).
- **Harness**: `--gate H10` grows the state round trip (bytes form), the cap form with an
  incompressible 3.6 MB fixture (present / deleted / rewritten → Sine Product + `sourceMissing`),
  the preset `customState` round trip through the public file loader, the
  no-`customState` clear, two 1.9 MB slots published under `pump` (< 1 s; measured ≈ 60 ms)
  and the UI-04 ordering row; smoke [5] asserts the 18-file bank + stamp; the H2 preset
  rows honour Coarse / Fine, gate oscillator B when it sounds, bypass the FX chain (the
  pre-filter tap is a voice tap — reverb was smearing the h1 windows) and print the
  neighbours around the preset's own centre; `--real id=eng` and `--gate h2cli` run H2 on
  any patch without a rebuild; the layout gate gains a `locate` section.

**Known limits — persistence (Round A):**
- A PNG above 2 MB is linked by **absolute path**; a preset made that way opens on
  another machine with the "Source missing" notice and Locate….
- Drop embeds up to 2 MB; larger PNGs go through Import…, which links them by path.
- A preset without an image clears both terrain slots when loaded.
- A user preset is stored as normalised parameter values; reloading it moves a
  skewed-range parameter by at most one float ulp against the live patch (render delta
  ≤ 5e-8), which is preset storage, not the image path (the image path itself is
  SHA-exact).

Stage 3, Round A — Terrain tab, oscillator panels, readout, cycle view, i18n (Phase 3.1, 2026-09-12):
- **Shell re-forked from O-Prism v1.26.0** (`4f12ef57`): the Wavetable tab, its
  editor, modal and natives are gone; the card grid, the full Tuning tab, the
  tooltip canon and the preset modal are byte-identical to O-Prism (shell-diff
  gate: 0 px outside the masks on synth / mod / tuning / effects).
- **Oscillator cards**: Terrain and Orbit dropdowns bound to the C++ choice lists
  (`WebComboBoxRelay`), Orbit Size (default 50 %), unison 1–4, ⬡ / ≋ view toggle on
  each mini canvas.
- **Terrain tab** (fifth tab): one panel for whichever oscillator is active (Osc A / B
  repoints, never copies), Terrain / Orbit / Quality / Import… toolbar, 14 knobs
  through proxies, inert rules (Blur + Edge unless Imported…, Orbit Mod on Ellipse,
  Pitch Track in Bandlimited), the readout (`2× · 16 partials at C4`,
  `Bandlimited · … · approx.`, `image projected at F = 1 · fit N %`, and the new
  **`silent above <note>`** form from the scheduler's top-note probe), the ≋
  last-cycle view fed by the display voice's ring, the botanical plate. The 3D view
  is the mockup's placeholder renderer until Round B ports `Orbits.h`.
- **Terrain Freq readout / reset are exact on the log range** (page-side adapter —
  the lambda `NormalisableRange` never reaches the JUCE JS frontend).
- **Pushes, never `evaluateJavascript`**: `heldNotes`, `terrainStatus`,
  `terrainCycle` (512 × {px, py, y}, base64 Float32, ≤ 15 Hz) through
  `emitEventIfBrowserIsVisible`; `requestTerrainRepush` handshake at boot and after
  every preset apply.
- **DSP side**: `CycleCapture` ring 2048 → 8192 (a full cycle down to 23 Hz at 2×),
  display-voice re-election at block end (the ≋ view keeps moving while older notes
  sound), `chebTopNote` (strongest harmonic of the tapered set on the base orbit,
  ≥ 2e-3 ≈ −54 dBFS, bisection over MIDI 0–127, hidden ≥ C8), `TerrainViewFeed`,
  `getTerrainStatus`. Audio unchanged: `--gate all` 139 / 139 (135 + 4 `topnote`).
- **i18n**: 32 new / changed keys + 14 Terrain tooltips (en / fr / zh-Hans; fr
  unreviewed, zh at `'mt'` pending the back-translation read); `label.oscAShort` /
  `BShort` restored, `label.position` retired.
- **Gates**: new `tests/ui_layout_check.js` (666 budget, one-row `.osc-params`,
  width pins across languages, hit tests, 46 destinations) and
  `tests/ui_shell_diff_check.js`; stub fixtures generated from the binary
  (`--dump-choices` → `tests/tools/gen-stub-overrides.mjs`); 13 Terrain states;
  tip gate over five tabs (120 bindings); CDP font probe for the Terrain tab.

Stage 3, Round B — 3D terrain view, playhead, feedback trail, preset re-push (Phase 3.2) and view interaction, PNG import via chooser and drag-and-drop (Phase 3.3), 2026-09-12:
- **The 3D view is real**: the placeholder look-alikes are gone. `js/terrain-view.js`
  (one ES module, embedded and served) carries `Orbits.h` ported verbatim — the
  33 × 129 Superellipse LUT, the Padé-tanh Squarcle, the 64-point radius
  normalisation, the oscillator's affine order — held within 1e-4 of the binary by
  a new harness dump (`O-Strata-render-test --gate orbits --out PATH` +
  `tests/orbit-golden.mjs`; measured 2.9e-6 over 44 curves, base + affine), the
  camera, the heightmap sampler, Canvas 2D and WebGL2 renderers (R32F heightmap
  texture, screen-space ribbons, one static VBO for the dashed edge, `low-power`,
  context-loss recovery) and the PERF-03 frame ring.
- **Everything the view draws is pushed from C++**, never simulated on the page:
  `terrainHeightmap` (the ACTIVE surface — analytic at Terrain Freq, the imported
  image with Blur / Edge, or the untapered Chebyshev set — sampled on the 64 × 64
  grid by `TerrainViewFeed::copyHeightmap`, ≤ 10 Hz, key-gated), `terrainState`
  (the ring's newest slot {θ, x, y, h}: the DISPLACED point after feedback and its
  saturated value, 30 Hz, change-gated — the scan point rides where the voice
  is), the Round A `terrainCycle` (now also the amber feedback trail, shown only
  while Feedback > 0) and `terrainStatus`. Until the first heightmap arrives the
  wireframe is flat.
- **Preset apply and session restore re-push**: `stateGeneration` on the processor
  is bumped at the end of `setStateInformation` and by the four preset natives; the
  editor forces all five pushes once when it moved, even when every value landed
  identical.
- **View interaction** (big view only): drag → Orbit Centre X / Y under the cursor
  (unprojection onto the ground plane), wheel → Orbit Size (≤ 5 % per notch, one
  gesture per burst), ⌥-drag → Rotation (0.5° per px), ⌥-click → Rotation 0°. One
  host undo step per gesture; the gesture is captured on the oscillator it started
  on, so an Osc A ↔ B switch mid-drag cannot straddle two parameters.
- **PNG import**: `Import…` opens a native chooser (`*.png`); a PNG dropped on the
  big view or on either oscillator's mini canvas is streamed as bytes (WKWebView
  strips file paths). Both paths cap at 2 MiB, hand the bytes to the Stage 2 import
  API and select Imported… from C++ inside one gesture (Blur / Edge un-grey). A
  file over the cap or an undecodable one shows a transient notice for 4 s
  (`label.importTooLarge` / `label.importFailed`, en / fr / zh-Hans) and leaves the
  terrain unchanged; cancel leaves the parameter alone.
- **WebGL2 unavailable** (a 10.13–11 host): the Canvas 2D path draws the same view
  and the localised badge stays visible.
- **PERF-03 instrumentation**: the page's 300-frame ring (finish-inclusive and
  submit-only) reports through the native `reportViewPerf` to
  `~/Library/Logs/O-Strata/view-perf.log`; ⌥-click on the HUD runs a 300-frame
  burst so a Release host with no inspector can be measured.
- **i18n**: two keys (`label.importTooLarge`, `label.importFailed`; fr unreviewed,
  zh at `'mt'` → 48).
- **Gates**: `tests/ui_layout_check.js` gains `webgl` (DPR 1 + DPR 2 contexts,
  backing store, NO_ERROR, lose / restore), `fallback` (forced-null WebGL2 in three
  languages), `interaction` (page.mouse gestures with a Started / Ended spy on the
  stub instances, A ↔ B repoint) and `drop` (synthetic Files through the real
  handlers, `window.__stubNativeCalls`) sections plus source greps; 8 new Terrain
  states (default + 41); stub natives regenerated from the binary; the generic
  stub records native calls (`test(ui-stub)` commit). Windows / WebView2 halves of
  UI-01 / PERF-03 / FUNC-07 → Phase 4.2; `terrainImports` persistence,
  `sourceMissing`, factory presets → Stage 4.1.

Stage 2, Round B — Bandlimited mode + PNG terrain path (Phases 2.4–2.5, 2026-09-12):
- **Bandlimited mode** (`osc?Quality` = Bandlimited): the terrain is a degree-16
  Chebyshev triangle (153 coefficients, `dsp/ChebyshevSet.h`) evaluated per sample
  by 2-D Clenshaw at 1×, truncated per voice to the diagonals D ≤ ⌊fs / (2·K·f) − 1⌋
  with a continuous raised-cosine taper (K = the orbit's trigonometric degree;
  h1 never mutes) — truncation is the mip, so nothing aliases: 127 / 127 sounding
  exact-cycle rows ≤ −90 dB nonharm/max on the eight exact orbits. Coefficient
  sets are projected off the audio thread by `dsp/TerrainScheduler` (50 ms poll,
  2-thread pool, ModWheel / Aftertouch folded into the key, keys quantised to
  1/1024), published by atomic pointer on the message thread, retired through
  the type-erased reaper and crossfaded on arrival (64 base samples, equal-gain —
  also analytic ↔ Chebyshev). The oscillator copies the tapered coefficients at
  block start and never dereferences a set inside the sample loop. Readout
  atomics for Stage 3: generation, fit %, partials at C4, approximate flag.
- **PNG terrain path (DSP side)**: `dsp/TerrainImage` decodes a PNG (box-downsampled
  to ≤ 1024², luminance → [−1, 1]), pre-blurs it (3-pass box blur, σ = Blur·W/32 px,
  mirror-padded), embeds its own Chebyshev set projected at F = 1 for Bandlimited
  mode, and is read bilinearly with **Mirror** (even reflection) or **Window**
  (raised-cosine) edge handling. Import API on the processor:
  `importTerrainImage (osc, bytes, name)` / `importTerrainFile (osc, file)` (message
  thread; never touches a parameter; missing / undecodable → false). Blur / Edge
  changes re-run the job at a 150 ms cadence.
- **Known limits — Bandlimited mode:** Terrain Freq is clamped to 0.25–2.0× in this
  mode (one coefficient set per oscillator; the F-lattice is a v1.1 candidate —
  REQUIREMENTS "Out of Scope"); Pitch Track is inert (truncation is the mip); the
  three terrain destinations follow ModWheel / Aftertouch at the 20 Hz swap
  cadence and ignore per-voice sources; Superellipse / Butterfly / Squarcle and
  any Feedback > 0 are approximate (readout says so). Above ≈ A6 with a degree-6
  or -8 orbit (Epitrochoid 5 / 7, Hypocycloid 7) only the linear diagonal survives
  the truncation law, which is zero for an even terrain — those notes are silent
  in Bandlimited mode (17 of the 144 gate rows; reported).
- Harness: `--gate H6` gains the 144 Bandlimited rows; new `clenshaw`, `scheduler`,
  `storm`, `import` gates and H10 / H11; the message loop is pumped by exactly one
  call site (`pump`); an AddressSanitizer configuration (`build-asan/`) with
  instance counters as the leak verdict — on this machine (macOS 26 / Darwin
  25.6, Xcode 26.3 clang 17) the ASan runtime hangs in its own shadow-memory
  initialisation before `main`, so the ASan rows are recorded as not runnable
  here; the instance-counter rows (storm, H8 image row) carry the verdict.
- Deviations from the plan: Cosine Wells' fit is re-measured at πF (99.99 / 98.63 %
  at F = 1 / 2; the architecture's 98 / 76 % was the 2πF form); Mitsuhashi's fit is
  98.3 / 87.6 % (its `tri()` wrap is piecewise-linear — the "≈ 100 %" was an
  estimate); the Chebyshev value is not clamped to [−1, 1] (a clamp is a hard
  nonlinearity that re-introduces the harmonics the taper removed); the scheduler
  is one class (`TerrainScheduler`, not `ChebyshevScheduler`) with throttle-plus-
  trailing debounce semantics; the blur is a 3-pass box, not a separable Gaussian.

Stage 2, Round A — live wave-terrain oscillator (Phases 2.1–2.3, 2026-09-11):
- `TerrainOscillator` replaces the wavetable oscillator in place: a closed orbit
  at the note frequency scans an analytic terrain per sample; θ is the phase
  accumulator, so Sync / Bend / Window / FM, unison (capped at 4), Phase, Coarse
  / Fine apply unchanged. Libraries: 11 orbits (`dsp/Orbits.h`, normalised to
  max radius 1 per block; Superellipse from a 33 × 129 LUT) and 6 terrains
  (`dsp/Terrains.h`, πF convention — Cosine Wells too, see below).
- Orbit Size and the 10 new per-oscillator mod destinations are read per sample
  through 5 ms base-value ramps shared across voices (24 processor ramp rows,
  read by absolute sample index); Terrain Freq ramps and modulates in log2.
- Pitch-tracked terrain frequency F_eff = F · min(1, C4 / f_note)^Track from the
  glide target (block-rate); trajectory feedback per partial (two-sample average
  + leaky integrator, damp law a = 1 − 2^(−1 − 9·Damp) rate/OS-corrected, ±0.5
  clamp, NaN scrub, displacement along the orbit's rotation vector); 5 Hz DC
  blocker per oscillator; Saturation tanh(g·y)/tanh(g), g = 1 + 4·Sat, exact
  identity at 0.
- Per-oscillator, per-partial 2× / 4× oversampling with hand-rolled polyphase-IIR
  halfband decimators (JUCE `FilterDesign` coefficients: 0.06 / −70 dB and
  0.15 / −60 dB), a 64-sample equal-gain crossfade on a Quality change mid-note,
  no allocation on any change. (In Round A `Bandlimited` ran the analytic path
  at 1×; the Chebyshev mode landed in Round B.)
- **Latency: +1 sample constant** (the decimators' 1.26 / 1.74 samples at 2× / 4×),
  added to the distortion oversampler's report in every Quality combination.
- Wavetable path deleted (`WavetableOscillator`, `WavetableData`,
  `WavetableGenerator`, `oscTablePtr` / placeholder / `getActiveOscTable`); the
  reaper is type-erased (`Retirable`); `getActiveOscFrame` / `getActiveOscInfo`
  answer `[]` / `{}` until Phase 3.1 removes them.
- Offline render harness `O-Strata-render-test` (`tests/render-harness/`,
  `OUARICON_BUILD_TESTS=ON`): gates H1–H9, tuning, smoke, centroids,
  saturation, decimator, crossfade, latency, `--gate export`.
- Deviation: Cosine Wells uses cos(πF·x)·cos(πF·(½+mx)·y) — the architecture's
  2πF form contradicts the stated πF convention and fails the symmetry gate on
  10 of 11 orbits at the locked defaults.

Stage 1 (this entry):
- Removed the wavetable library: `WavetableFactory`, `UserWavetableManager`,
  `WavetableImporter`, `WavetableEditor`, the `oscATable`/`oscBTable`
  parameters, the user-wavetable state child, 14 wavetable native functions,
  the wavetable tab/editor/selector UI and their i18n rows. Both oscillators
  read a published table pointer (`oscTablePtr[]`), initialised to the sine
  placeholder; the retire/reaper machinery stays for Phase 2.1's bake scheduler.
- Added the 48 geometry parameters of `parameter-spec.md` v1 (24 per
  oscillator: Source/Frames/Shape Drive, Mesh ×6, Volume ×5, Terrain ×10).
  Inert in Stage 1 — automatable, persisted, not mod-matrix destinations.
  219 parameters total.
- `delayDivision` gains a slider relay (it was bound in O-Prism's page but
  never followed host automation).
- Linked `juce_cryptography` (SHA-256 for Stage 4.1 path-linked imports).
- Factory presets carried over with their table entries stripped; every preset
  now plays the sine placeholder and is re-authored in Stage 4.1.

Stage 1, second pass (re-parameterise, 2026-09-10):
- The 48 baked-geometry parameters are replaced by the 34 live wave-terrain
  parameters of `parameter-spec.md` v2 (17 per oscillator: Terrain (7 surfaces),
  Terrain Freq (exact-log 0.25–8×), Terrain Mod X/Y, Pitch Track, Saturation,
  Terrain Blur, Terrain Edge, Orbit (11 shapes), Orbit Aspect, Orbit Rotation,
  Orbit Centre X/Y, Orbit Mod, Feedback, Feedback Damp, Quality (Bandlimited /
  2× / 4×, default 2×)) — **205 parameters**. Inert until Phase 2.1.
- `osc?Pos` is now **Orbit Size** (default 0.5, was 0.0); `osc?Unison` is 1–4
  (was 1–8). **This is the last free range change**: no O-Strata preset has
  shipped; from v1.0.0 every range or list change needs its own migration gate.
- Mod-matrix destinations 26 → **46**: indices 1/2 relabelled `OscA/OscB Orbit
  Size`; 20 per-oscillator destinations appended (Orbit Aspect, Orbit Rot,
  Orbit CX, Orbit CY, Orbit Mod, Terrain Freq, Terrain Mod X/Y, Feedback,
  Saturation — all A then all B). Accumulated by the matrix, not read by the
  voice until Phase 2.1.
- State child `geometryImports` → `terrainImports` (still written empty).
- Factory bank reset: the inherited O-Prism presets are removed; Stage 1 ships
  one `Init` preset at the 205-parameter defaults. The real bank is Phase 4.1.
- 8 `WebComboBoxRelay`s added for the four Choice parameters per oscillator
  (relays only — the page is unchanged until Stage 3).
