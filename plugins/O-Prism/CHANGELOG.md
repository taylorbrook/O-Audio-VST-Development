# O-Prism Changelog

## [1.32.0] - 2026-12-22

Voice fixes from the December review: glide, voice stealing, automation and Dorico tuning under the pitch wheel. No parameter, range or state-format change.

### Fixed

- **Glide starts from the previous note.** In Legato and Always, a note slid in from whatever pitch its voice had last played (A4 for a voice not used yet), and an isolated Legato note glided when it should not. Now Always and overlapping Legato notes start from the last note played, and an isolated Legato note does not glide. The oscillator, sub and noise start phases are also reset on each note in these modes, as they already were with glide Off. Cause: the "was this voice sounding" test read the note number, which JUCE sets before it starts the note, so it was always true.
- **Legato follows the order of notes inside a host block.** The "is another note held" test used the state at the end of the block. An overlap that finished inside a large block would have been missed, and a note later in the block counted as already held.
- **Stealing a voice no longer clicks.** The stolen voice's last sample now decays over 2 ms instead of dropping to 0 at once.
- **Automation no longer steps once per host block.** Position, level, pan, osc mix, warp amount, sub and noise level, cutoff, resonance, drive, filter envelope depth, mod wheel and aftertouch now ramp over 5 ms. When no voice is sounding they are set at once, so the first note after a preset load starts on the new values.
- **Bright wavetables no longer alias, and keep their top end.** A saw at 4.2 kHz had an alias 25 dB below its fundamental (44.1 kHz host). In the saw test, aliases below 18 kHz are now at least 85 dB down, and every real partial up to 17 kHz is at full level (1.31.1 lost up to 4.9 dB on some notes). Wavetables now have two band-limited copies per octave instead of one, with a short crossfade between them. In the factory bank, 32 of the 192 presets change by more than 1 dB at 10-18 kHz on at least one of 25 test notes: 12 lose aliasing (most: Solder Burn, 8.2 dB on A6), the other 20 gain real top end (most: Solar Flare, 3.0 dB on G sharp 2).
- **A pitch-wheel move keeps Note Expression tuning.** A Dorico microtonal note jumped back to its untuned pitch at the first wheel event.

### Changed

- The wavetables use twice the memory: the factory tables take 148 MB per plugin instance (74 MB before), and a full 256-frame user table 40 MB (20 MB before). Every table in the user library is loaded into each instance, as before, so a large library doubles too. Importing a 256-frame table takes about 10 ms longer.

## [1.31.1] — 2026-12-11

**New dials. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- All 67 dials are now the suite's fluted dial from the shared fluted-dial module 1.2.0: fluted rim, smooth cap, ink index line, printed dot scale with larger dots at minimum, centre and maximum. The rim and cap stay still; only the index turns. It replaces the vine value arcs.
- Each dial draws at the same centre inside its unchanged click area, sized so its printed scale clears the captions, section headers and neighbouring dials: 42 px in the 52 px standard areas; 54 px in the 64 px areas of the oscillator Position / Level and filter Cutoff dials; on the Effects tab 52 px in the 60 px areas and the four Mix dials at their full 72 px; A4 Ref at its full 64 px; the two footer dials 28 px in 44 px. O-Strata uses the same sizes, so the two pages stay identical.
- The Master and Osc Mix dials sit on the dark footer strip: their dots print in the strip's caption colour; the index stays ink on the light cap.
- Captions, readouts and click areas do not move.

### Testing

- check-ui-labels 1054 PASS (unchanged from 1.31.0); ui_tip_render_check 2851 passed (unchanged); check-i18n --strict-v2 passes.
- Renders at the shipping frame (1200 x 800), 1x and 4x, in en / fr / zh-Hans, at rest and in all 24 gate states: every box outside the dials moves 0 px; the closest dot sits 1.3 px from the Osc A section header (Osc A Position, top dot).
- Drag, double-click value entry, Alt-click, the wheel and the arrow keys on Osc A Pan, Osc A Position, Reverb Mix, Master and A4 Ref give the same values as 1.31.0; host values put the index at -135 / -67.5 / +135 deg for 0 / 0.25 / 1; no dot moves on hover or press.

## [1.31.0] — 2026-12-05

User wavetables now travel with the session. Older sessions load as before.

### Added

- **The session embeds each oscillator's user table.** Next to the existing `oscAUserTable` / `oscBUserTable` names, the `userWavetables` child now carries `osc{A,B}UserTableEncoding` = `wavgz` and `osc{A,B}UserTableData`: the library `.wav` from `~/.ouaricon/wavetables/`, byte for byte, zlib-compressed and base64-encoded with `juce::Base64`.
  - Why the file bytes and not O-simpleWavetable's int16 FLAC: O-Prism's library files are 32-bit float, and `WavetableImporter` re-analyses on every import. Int16 would be lossy, and the in-memory table would not rebuild the same table. Only the same file bytes do.
  - Size: a 16-frame table adds about 130 KB to the session. A 256-frame table adds up to about 2.5 MB per oscillator.
  - The embedded copy is encoded once, when a table is selected or an edit is saved over it. `getStateInformation` does no file or compression work.
- **Restore order, per oscillator:**
  1. If the session has an embedded copy, use the library table with the same bytes (the named one first). If there is none, write the bytes into the library and import them the same way `loadFromDisk` does.
  2. If there is no embedded copy (a pre-1.31.0 session) or it cannot be read, use the local library table by name, as before. The next save embeds it.
  3. If neither works, the table is missing (below).
- **The embedded copy wins a name clash.** If the target machine has a different table under the same name (likely with `Imported`, the drag-and-drop default), the session's table is added as `Imported 2` and the oscillator uses it. The local table is not touched. Reopening the session reuses `Imported 2` and does not add `Imported 3`.
- **Missing-table notice.** If a session names a table that neither the library nor the session can supply, the oscillator plays its factory table, as before. A "Wavetable not found" strip with the table name now shows at the bottom of the oscillator display (en/fr/zh-Hans; fr and zh drafts are unreviewed). The name stays in the session through any number of saves. Embedded data that cannot be read is re-saved unchanged. Choosing a factory table clears the notice and drops the name.
- After a session restore, the oscillator table menus re-read their state from the plugin, because a restore can add library entries and change bindings. Before this, an open editor kept showing the previous session's selection.

### Fixed

- **A moved project lost its user tables for good.** Root cause: the session stored only the table name. `selectUserWavetable` returned silently when the name was not in the local library, so the name was never set, and the next `getStateInformation` wrote it as empty.
- **A cleared override no longer keeps a stale embedded copy.** `copyState()` carries the last restored `userWavetables` child, so its properties are now cleared before they are rewritten.

### Compatibility

- No parameter, range or preset change. A session with names only restores exactly as in 1.30.6, and its render is bit-identical to the same session with the table embedded.
- 1.30.x ignores the new properties and reads only the names. If 1.30.x re-saves such a session, the embedded copy survives, because the older code only sets the name properties on the carried child. Each copy also records the name it belongs to (`osc{A,B}UserTableDataName`). If the user picked a different table in 1.30.x, the names no longer match, so the stale copy is ignored and the table resolves by name, as an old session would.

### Testing

- New `O-Prism-session-wavetable-check` (`tests/session_wavetable_check.cpp`, `-DOUARICON_BUILD_TESTS=ON`): ALL PASS, 37 checks. Each processor runs in its own child process with its own `CFFIXED_USER_HOME`, one temp home per simulated machine. Bit-identity is only valid across fresh processes because of the in-process render drift (NOTES.md). The real library is never touched: the file count was the same before and after.
  - [A] Save embeds the library `.wav` byte for byte.
  - [B] Opened on an empty machine, the render is bit-identical, the library gains A's exact bytes, and the re-save carries the same string.
  - [C] Name clash: the render matches A, the table binds as `Imported 2`, the local file is untouched, and a second open adds no `Imported 3`.
  - [D] An old-format session renders the same as an embedded one, and its re-save embeds the table.
  - [E] An old session on an empty machine: the table is missing, the factory render matches a session with no user table, the name survives two save/reopen cycles, a clear drops it, and nothing is written to the library.
  - [F] Unreadable data is missing on an empty machine and re-saved unchanged. With the table in the library, it falls back to the table by name.
  - [G] A clear drops the name, data and encoding.
  - [H] Saving an edit re-embeds the new file.
  - [I] Embedded data recorded for a different name is neither restored nor re-saved.
  - [N] The user-table render differs from the factory render, so [B], [C] and [D] cannot pass with both sides playing factory.
- Negative control: with embedding switched off in `getStateInformation`, 11 checks fail ([A], [B], [C], [F], [H]).
- UI: `check-ui-labels` ALL CHECKS PASSED, with a new last probe state `osc-table-missing` that measures the notice in all three languages. `check-i18n` has no O-Prism failure (the 5 repo failures are in other plugins). fr and zh lints: 0.
- Regression: `bend-state-check` (incl. WR-03 user-table clear), `edit-rotation-check` (REG-02), `wavetable-cow-check`, `rt-steal-check`, `lfo-subblock-check`, `dsp-quality-check`, `fx-mod-nan-check` all pass. pluginval strictness 10 SUCCESS, auval SUCCEEDED.

## [1.30.6] — 2026-11-26

Real-time safety: voice stealing no longer allocates on the audio thread. No sound, parameter, preset or state change.

### Fixed

- **Voice steal allocated on every steal.** JUCE 8.0.15 `Synthesiser::findVoiceToSteal` starts with `usableVoicesToStealArray.clear()`, and `Array::clear()` frees the storage, so the `add()` calls after it malloc on the audio thread each time a 17th note steals one of the 16 voices. `PrismSynthesiser` overrode only `renderVoices` (WR-01) and inherited that. It now derives from `PrismStealSynthesiser` (`Source/PrismStealSynthesiser.h`), the O-simpleWavetable `WtSynthesiser` port already in O-Bells, O-IntonationPad, O-Lyrica and O-MicrotonalSampler: the same JUCE steal policy (oldest-first sort, low/top note protection, same preference order) over a fixed 64-slot stack array. The WR-01 `renderVoices` override is unchanged.

### Testing

- New `O-Prism-rt-steal-check` (`tests/rt_steal_check.cpp`, `-DOUARICON_BUILD_TESTS=ON`, macOS), 25/25. Three stimuli fill all 16 voices, then force one steal per block: 48 rising steals with note-offs, 64 steals from note 24, and 40 repeated pitches. `malloc_logger` is armed from the first block after the voices are full.
  - The real `processBlock` makes 0 allocations on all three stimuli. Negative control (base switched back to `juce::Synthesiser`): 96 / 128 / 80.
  - At synth level, with 16 `PrismVoice`s wired like the processor, `PrismStealSynthesiser` makes 0 allocations. The stock `juce::Synthesiser` control makes 96 / 128 / 80.
  - The ported pick matches the stock JUCE pick on 152/152 steals.
  - Ported and stock renders are bit-identical, each rendered in a fresh child process.
- `lfo-subblock-check`, `bend-state-check` and `dsp-quality-check` pass. pluginval strictness 10 SUCCESS, auval SUCCEEDED.
- `fx-mod-nan-check` [F] Dist Mix gate fixed (test only). It failed at 0.12% (0.057072 → 0.057005), and failed the same way with the stock base, so it was not caused by this change. At the default drive 0 SoftClip is near-linear, so wet ≈ dry and a Mix route barely moves the level. The check had passed before 1.30.1 only because the undelayed dry path combed against the wet path's latency. The Dist Mix case now runs at drive 1.0 and moves the level 76.6%. Negative control (route amount 0): all five [F] routes read 0.00% and fail. The gate passes in full.
- Found while building the gate (open, not caused by this change): in a single process, synth-level renders drift from one another by about 1e-5, depending on how many processor instances were created before them. Stock and ported drift alike, and fresh processes reproduce bit-for-bit. Recorded in NOTES.md Known Issues.

## [1.30.5] — 2026-11-14

Master Volume now reads in decibels, like the output knob on the other O-* plugins.

### Changed

- **Master Volume readout is in dB** (`-inf dB` to `0.0 dB`, default `-6.0 dB`) instead of 0–100 %. This covers the footer readout, typed value entry (`-12`, `-12 dB` or `-inf`), the knob's screen-reader text, and the value the host shows in automation lanes and generic editors. The tooltip range text is updated in English, French and Chinese.
- Display only: the parameter is still stored as linear gain 0–1, so sessions, automation, presets and the MasterVol mod-matrix route behave exactly as in 1.30.4. The knob travel is unchanged (−6 dB at half travel).

## [1.30.4] — 2026-11-03

The tuning engine catches up with scala-tuning-engine 3.3.0 wherever the module was ahead. It stays an O-Prism fork, because O-Prism is ahead of the module in four places that are kept: session persistence of the tuning and .kbm state (WR-17), the 13-degree Bohlen-Pierce preset (IN-07), the atomic pitch-bend range, and the locked `isNoteMapped`. No parameter, range or UI change. Built-in presets, loaded .scl files and well-formed .kbm files sound exactly as in 1.30.3.

### Fixed

- **Malformed .kbm files can no longer produce unplayable notes.** A key whose mapped frequency is not finite, below 1 Hz or above 100 kHz now plays at 12-TET, as an unmapped key does. A 7-key map over 12 degrees used to put the bottom keys under 1 Hz and the top keys over 100 kHz.
- **A mapped degree past the end of the scale wraps into the next period** (Scala spec, IN-09). It used to clamp to the period, so two different degrees could play the same pitch.
- **.kbm reference frequency:** a reference of 0 Hz now follows the master tune instead of freezing the A4 in force when the file was loaded. A reference between 1 and 8 Hz is used as written, and one above 20 kHz is clamped to 20 kHz; both used to fall back to the A4 in force at load time.
- **Stricter .scl parsing:** only the first token of a pitch line is the pitch, a ratio with two slashes (`3/2/5`) is rejected, an over-long digit string can no longer load an infinite pitch, and a tab after the note count is accepted.
- **.kbm octave degree is clamped to 4096**, the .scl degree ceiling.

### Changed

- Adds the scala-tuning-engine 3.2.0 KBM reference API (`getKbmReferenceNote`, `getKbmReferenceFrequency`, `setKbmReferenceFrequency`), with the file's reference kept apart from the active one. The 1c5dca67 Scala-mode fix was already in O-Prism.
- Saved sessions gain `kbmActiveRefFrequency` and `kbmFileRefFrequency`. `kbmRefFrequency` keeps its old meaning, so 1.30.3 still opens a 1.30.4 session in tune. 1.30.3 sessions open unchanged.

### Testing

- Module `parity_gate.py`: prism 17/17. Module unit tests built against this tree: 29/34; all 5 failures are in ScaleGenerator, EmbeddedTunings and TuningExporter, which this release does not touch.
- 1.30.3-vs-1.30.4 engine dump: 582/600 lines equal, including all 120 preset tables (10 presets × tonic 0/2/7 × A4 440/432 × stretch 1/1.02), custom .scl files, single-interval edits, pitch bend and every well-formed .kbm case. The 18 that differ are the intended malformed-.kbm cases above (7-key map, reference 0/5 Hz/30 kHz).
- Sessions: 440/442 1.30.3 session states reopen identically in 1.30.4 (the 2 that differ are the 7-key map, now in band). 147/147 1.30.4 states reopen equal to the in-process round trip.
- Installed binaries (pedalboard, 6-note chord 36–96): 40/40 parameter renders are bit-identical to 1.30.3 (1.30.3 run-to-run 40/40). For state injection, the 147 tuning states were injected one after another into a single instance: 146/147 renders are identical. The one that differs is a 7-degree .scl that inherits the previous state's 12-key .kbm (see Known issues), so the IN-09 wrap applies. Rendered alone, it is identical in both builds.
- auval and pluginval (strictness 5) pass.

### Known issues

- Pre-existing, unchanged from 1.30.3: restoring a state with no .kbm onto an instance that already has one keeps the old mapping (`restoreStateFrom` resets the KBM only when the incoming state carries one).

## [1.30.3] — 2026-10-19

### Fixed

- **Clicking another dial now applies a typed value.** With a value-entry field open, pressing on a different dial left the field open and its readout frozen. The press now applies the typed value and closes the field before the new drag starts.

## [1.30.2] — 2026-10-19

### Changed

- **Master volume now starts at −6 dB (50%)** on new instances (it was 80%). It stays the last stage of the chain. Factory presets no longer set it, and loading or saving a preset leaves it where you put it. Saved sessions recall their stored level unchanged. Alt/Option-click on the knob now resets it to 50%.

## [1.30.1] - 2026-09-30

Three distortion-stage defects, found by a cross-plugin audit of oversampler block-size and fractional-latency handling. It is a PATCH: **no parameter, range, type or state-format change**, and no UI change. The one audible difference is intended: at a partial Dist Mix the dry signal is now time-aligned with the wet.

### Fixed

- **The distortion's dry path was never delayed.** `DistortionProcessor` used a default-constructed `juce::dsp::DryWetMixer`, whose maximum wet latency is **0**. So `setWetLatency (59.5)` did nothing and the dry copy was mixed in 59.5 samples ahead of the 4x oversampled wet. At 50 % mix and small signal this combed the sum by −2.7 dB at 1 kHz, −9.9 dB at 10 kHz and −15.8 dB at 19 kHz.
  - The dry path is now an integer delay line (44 samples) plus a 32-tap Kaiser (β = 6) windowed-sinc FIR centred on 15.5, which together give exactly 59.5 samples. This is the O-AnalogSaturation v1.7.0 recipe. `DryWetMixer` is gone from this stage; its linear law and 50 ms ramp are kept.
  - At 50 % mix the response is now flat to ±0.004 dB from 1 to 21 kHz. Delay is identical to the wet path at every mix.
- **An automated Dist Mix jumped in time.** The processor skipped the whole distortion stage whenever the mix was ≤ 0.001, and reset it on the way out. The stage's 59.5-sample latency disappeared while the host still compensated 59. So the output jumped in time whenever the mix crossed 0, with a click. With a 200 Hz sine and the mix switched 0 → 0.5 → 0, the peak second difference over the steady state was 954 / 473 (Soft Clip) and 60.5 / 21.3 (Fold).
  - The mix gate is gone from `processBlock`. The stage always runs while not bypassed. The wet path sleeps inside `DistortionProcessor` while the mix is ~0 (distMix defaults to 0, so a default patch still does not pay 4x oversampling), but the dry path keeps carrying the latency.
  - On waking, the mix is held at 0 for the oversampler's latency before ramping, so the ramp never runs over the reset filter's onset. With both changes the click ratio is 1.0 on both edges, for both modes.
- **Host blocks longer than the prepared block.** The FX chain ran on the whole host block. `juce::dsp::Oversampling` only jasserts the length, so in Release a longer block (offline bounce, some hosts' first block) overran the stage buffers and returned wrong audio. Prepared at 256 and fed 1024, the max error was 1.3–1.9 against a 1024-prepared instance, in every mode. The Delay and Reverb `DryWetMixer` FIFOs hold one prepared block, so they also silently dropped their dry signal past that point.
  - `processBlock` now runs the five FX stages in sub-blocks no longer than the prepared block. `DistortionProcessor::process` chunks on its own as well. The synth render and the width/volume stage are unchanged.
  - Prepared 256 / fed 1024 is now **bit-identical** to prepared 1024, in all four modes.
- **Reported latency is rounded, not truncated.** It is `lround (59.5)` = 60 where it had been `static_cast<int>` = 59, both in `prepareToPlay` and in the bypass-tracking `timerCallback`. The dry path is aligned to the exact figure internally, so only PDC sees the rounding.

### Testing

- A scratch harness (`DistortionProcessor` against the v1.30.0 backup) ran the size gate (prepared 256 vs 1024, fed 1024), the tone gate (1 / 10 / 19 / 21 kHz at mix 0 / 0.5 / 1, 0.001 amplitude) and the automation click gate (mix 0 → 0.5 → 0, Soft Clip and Fold). Every figure above comes from it. v1.30.0 fails all three; v1.30.1 passes all three.
- Not re-run: `tests/distortion_alias_check.cpp`, because it is only built in the ASan tree and ASan hangs at init on macOS 26. At mix 1.0 the new mix computes `0·dry + 1·wet`, bit-identical to the old `DryWetMixer` output, so its fully-wet measurements are unaffected.
- Known and unchanged: un-bypassing the distortion still starts from reset delay lines (up to 60 samples of silence on the dry path). This dates from IN-04; bypass is a latency change the host is told about.

## [1.30.0] - 2026-09-25

The UI pass from the 260924-nho design review (Phase C). It covers AA text colours (R4), the 9px text floor, the bundled EB Garamond face (R5), a CSS custom-property palette, and keyboard/ARIA on the Family B knobs (R7). It is MINOR because the change is visible and adds keyboard access. **No DSP, parameter, range, type or state-format change.** No processor file was touched. The only C++ change is four `getResource()` branches for the fonts.

### Changed

- **The palette is custom properties.** A `:root` block of 38 tokens replaces every hex literal in the inline stylesheet (179) and in `css/wavetable-editor.css` (37). That includes the two inline `style=""` Save buttons. Before any colour moved, this was landed as a pure refactor: the contrast census came out identical, apart from 4 rows of 1-LSB alpha-compositing noise from a mid-transition sample. Canvas `fillStyle`/`strokeStyle` and SVG presentation-attribute literals in the script stay as literals, because neither accepts `var()`. `rgba()` alpha variants are unchanged.
- **Text tokens are AA on every paper stop.**
  - `--text-muted` moves `#8B7355 → #6A5641`. That is 5.03 on the darkest stop (`#EDD8C0`, the mod rows) and 5.68 on `#F5E6D3`. `#8B7355` is kept as `--rule-muted` for borders, strokes and fills. The split follows the property: `color:` takes the text token, and everything else takes the rule token.
  - **Knob values** (`#A08870`, 2.57–2.91 at 10px, the review's headline defect) now use `--text-muted`.
  - **On the bark strips** the same role is `--text-muted-on-dark` `#B8A08C`: 5.15 on `#3C2F2F`, and 6.37 on `#2A2020`. That covers the subtitle, the settings captions, the preset category, the footer captions and the waveform-preview caption.
  - **Fills under light text** get their own tokens. `--leaf-fill` covers the LFO Sync/Retrig active pill, 3.3 → 4.97. `--slate-fill` covers the active osc/bin buttons, both Save buttons and the primary wavetable op, 3.87 → 4.90. `--walnut-fill` covers the modal Close and the active preset-menu item, 3.4 → 5.68 / 6.95. The lighter originals stay for borders, arcs and hovers.
  - **Scale-deviation inks** drop `opacity: 0.8` and move to `#2A6E2E` / `#9A4F00` / `#1A65A6` (pure / sharp / flat). These were 1.9–2.6 and are now ≥ 4.58.
  - **Held-note interval names** go from 0.6 to 0.85 alpha, 3.81 → 5.91.
- **9px floor.** 15 rules at 8px move to 9px: the dropdown captions, deviation readouts, bypass pills, tonic caption and arrows, stretch caption, library info/description and footer captions. The circle-view degree labels on the canvas move from 8px to 9px as well. The bigger captions outgrew four geometry pins, so each was re-pinned at the widest language (measured at 9px in EB Garamond):
  - `#lbl-filt-routing` 82.08 → 88px ("FILTER ROUTING" is 87.88 and had wrapped to two lines in English only).
  - `#select-glideMode` 64 → 68px ("Mode porta" 67.48).
  - `.tonic-label` 27.8 → 32px ("TONIC:" 31.53).
  - `.octave-stretch-label` becomes a fixed 45px column ("STRETCH" 44.75).
  - `.footer-param` gets `min-width: 46px` (振荡器混合 46.0 against "OSC MIX" 45.19).
- **One text face, bundled.** EB Garamond comes from `modules/ui/eb-garamond` 1.0.0 by direct embed: 4 `SOURCES` lines, 4 `getResource()` branches, and `css/eb-garamond.css` linked ahead of the inline sheet. Every `font-family` resolves through `--font-serif` (`'EB Garamond', 'Georgia', 'Times New Roman'` + CJK tail) or `--font-mono` (`ui-monospace` stack, which replaces 7 bare `monospace`).
  - The bare `'Garamond'` entry is dropped, so an Office-installed Windows Garamond can no longer outrank the bundled face.
  - Form controls `inherit` the page face.
  - The v1.2x "Arial stays FIRST" pin on the wavetable delete button is retired on purpose, and its comment says so.
  - Both canvas `ctx.font` strings name `'EB Garamond'`.
- **Keyboard and ARIA knobs.** This covers all 67 knobs: the 64 generated ones, the two footer knobs and A4 Ref. It is ported from O-ReverseDelay through one helper, `makeKnobAccessible()`.
  - The knob root is `role="slider"` with `tabindex="0"`. It has `aria-valuenow` and `aria-valuetext`, the latter the same string as the readout. `aria-labelledby` points at its caption (`knob-label-<id>` / the footer caption). The readout is `aria-hidden` so it isn't read twice.
  - The arrow keys make one bracketed gesture per press. The step is 0.02, floored at one parameter step, so Unison (1–16) now moves by keyboard and by wheel. **Enter** opens the same inline value entry as a double-click.
  - The wheel is bracketed as one gesture (opened on the first tick, closed after 250ms idle), so automation-write hosts record it the way they record drags. It is ignored mid-drag, and a horizontal-dominant wheel (a sideways trackpad swipe, which used to read as "down") is left alone.
  - A **window blur ends a drag.** This drag runs on document mouse events, not pointer capture, so the capture-loss case arrives as a blur and the mouseup never comes. Before, the knob kept following the cursor with no button held. The refPitch cleanup registry removes the new listener too.
  - A mousedown now focuses the knob, so arrow keys act on the knob you just touched. There is a dotted `:focus-visible` ring (`.knob:focus` has no outline, so mouse focus shows none).

### Measured (v1.29.0 → v1.30.0, served page at the shipping 1200×800 frame, all 24 states in `tests/i18n-states.json`)

| Gate | Before | After |
|---|---|---|
| `measure-ui.js --contrast`, per language (en = fr = zh-Hans) | 230 / 652 below AA (35.3%), 55 under 9px, min 1.36 | 75 / 652 (11.5%), **0 under 9px** |
| — of which on **active** controls | 120 | **0** |
| `check-ui-labels.js` (en / fr / zh-Hans) | ALL CHECKS PASSED | ALL CHECKS PASSED |
| `tests/ui_tip_render_check.js` | ALL PASSED | ALL PASSED (2851) |
| `check-i18n.js` | ALL PASS | ALL PASS |
| CDP resolved face (section header, knob caption, readout, title, button) | Georgia / system | **EB Garamond (custom)** |
| auval (`aumu OuPr OuDv`) | — | AU VALIDATION SUCCEEDED |

**The 75 that remain are all inactive controls, which WCAG exempts:**
- 41 in a bypassed effect section. Its param row is `opacity: 0.35; pointer-events: none`.
- 32 in the 16 disabled mod-matrix rows (`.mod-row.disabled`, `opacity: 0.45`).
- The 2 wavetable undo/redo buttons while `disabled`.

The same rule was used in O-MicrotonalSampler v1.28.0 for its disabled `#technique-add`.

A stub-page keyboard probe checked the following:
- 67 sliders, all tabbable, all labelled, all with valuetext.
- ArrowUp/Down move the readout, and valuetext follows it.
- Enter opens entry.
- A horizontal wheel leaves the value unchanged, and a vertical wheel steps it.
- A mousedown focuses the knob.
- The A4 Ref arrows go 440.0 → 440.8 Hz.
- 0 page errors.

The stub's `sliderDragStarted`/`Ended` are no-ops, so it cannot observe gesture bracketing. That is verified by reading the code. The hands-on DAW check is still pending.

## [1.29.0] - 2026-09-24

Closes **IN-09**, the one finding `CODE_REVIEW.md` still had open — the Fold
distortion mode aliasing at 2× oversampling — which v1.28.1 deferred to its own
MINOR because neither prescribed fix was PATCH-shaped. `CODE_REVIEW.md` now has
no open findings.

MINOR, not PATCH: **Fold sounds different at every setting**, and reported
latency changes for all four distortion modes. No parameter ID, range, type or
state-format change, and no preset migration — a saved patch's stored values
still mean exactly what they meant.

Every figure below is measured against the real processor by the new
`distortion-alias-check` gate (91 assertions). The metric throughout is
alias-to-signal ratio in dB: a band-limited saw whose partials all sit under
Nyquist is driven through the stage, and energy returning at frequencies that
are *not* integer multiples of the fundamental is alias by construction, since a
memoryless shaper can only make harmonics.

### Both of the review's prescribed fixes were refuted — one on effectiveness

v1.28.1 rejected both prescriptions as non-PATCH-shaped. That was right, but it
was not the binding objection for either.

**Raising the oversampling factor does not work.** Not "is too expensive" —
does not work. The review's premise was that 2× cannot contain Fold's harmonic
order, which is true: `sin (πx)` at drive 1.0's 10× pre-gain reaches order ~37
*per input partial*, and against a saw carrying tens of partials the product
needs roughly 36× to contain. But the fix does not follow. With Fold
antialiased, alias-to-signal at 110 Hz / drive 1.0 measures 2× −29.2 dB, 4×
−27.3 dB, 8× −25.9 dB — the bigger factors are marginally **worse**. What
remains at that point is not content far above Nyquist that a larger factor
would push away; it is content sitting in the polyphase IIR decimator's wide
transition band, which no factor reaches.

**A bounded triangle fold is not bounded either.** Its corners are
derivative-discontinuous, so harmonic order is still infinite — 1/n² decay
instead of Bessel. It trades a full rewrite of Fold's timbre for a partial
improvement, which is the worse half of the deal.

### Fold is antialiased directly, and the decimator was the real bottleneck

`Source/dsp/DistortionProcessor.cpp`

**First-order antiderivative antialiasing on Fold** (Parker, Zavalishin &
D'Angelo 2016). `sin (πu)` has the closed-form antiderivative `F(u) = −cos (πu)/π`,
so the difference quotient `y[n] = (F(u[n]) − F(u[n−1])) / (u[n] − u[n−1])` is
*exact* — the shaper is not approximated. It evaluates the average of `f` over
the segment the input travelled during the sample, which is precisely the
band-limiting the naive point evaluation omits.

**Then the decimator, which turned out to matter more than the factor.** The two
JUCE half-band filters fail in complementary places:

- `filterHalfBandPolyphaseIIR` at max quality has the **deeper stopband** but a
  **wide transition band**, so alias just above the base Nyquist returns barely
  attenuated.
- `filterHalfBandFIREquiripple` has the **narrow transition** but a shallower
  stopband, so it catches that near-Nyquist content and misses a little of what
  lands far above.

Low fundamentals scatter alias widely, mostly deep in the stopband, where IIR
wins. High fundamentals pile it just above Nyquist, where FIR wins — and by far
more: Fold at 4 kHz / drive 1.0 measured −7.2 dB under IIR against −21.7 dB
under FIR, a 17 dB difference, in the octave where Fold was genuinely unusable.

Shipped: **4× FIR equiripple**, factor and filter both moved. Fold:

| f0 | drive 0.5 → | drive 1.0 → |
|---|---|---|
| 110.7 Hz | −23.8 → **−39.7** (+15.9) | −19.9 → **−30.8** (+10.9) |
| 440.7 Hz | −17.9 → **−28.4** (+10.5) | −13.6 → **−23.6** (+9.9) |
| 1000.7 Hz | −14.5 → **−31.8** (+17.3) | −9.7 → **−28.3** (+18.6) |
| 4000.7 Hz | −0.3 → **−10.5** (+10.2) | −5.2 → **−24.5** (+19.3) |

At 4 kHz / drive 0.5 the alias was *louder than the signal* (−0.3 dB). It still
is not good there (−10.5 dB, against the saturators' −33), and that is stated
rather than papered over: the top octave at moderate drive is Fold's remaining
weak point, improved by 10 dB but not resolved.

### The factor had to move because FIR alone regressed the other three modes

This is the part the gate caught and a source reading would not have. The
decimator is not Fold-scoped — it moves Soft Clip, Hard Clip and Tube too, none
of which touch the ADAA branch. **FIR at 2×, the obvious cheaper answer, made
all three worse by 0.6 to 2.9 dB at 110 and 440 Hz**, because IIR's deeper
stopband had been carrying the low fundamentals:

| | pre-fix 2× IIR | 2× FIR (rejected) | 4× FIR (shipped) |
|---|---|---|---|
| Soft Clip 110 Hz d0.5 | −46.0 | −43.1 ✗ | **−52.2** |
| Hard Clip 110 Hz d0.5 | −43.2 | −40.9 ✗ | **−52.0** |
| Tube 440 Hz d0.5 | −38.1 | −36.5 ✗ | **−45.1** |
| Soft Clip 4 kHz d1.0 | −21.3 | −31.3 | **−34.5** |

Raising to 4× recovers the stopband depth FIR gives up. 4× FIR then beats the
pre-fix path at **every one of the 24 saturator measurements**, by 6.3 to
13.9 dB, and at every Fold measurement by 9.9 to 19.3 dB. It is the only
configuration tested that regresses nothing, which is why it is shipped over the
cheaper 2× FIR.

### The trade, stated plainly: Fold's timbre moves everywhere

ADAA band-limits by averaging `f` over each sample's excursion, and that average
attenuates genuine high harmonics along with the alias. Fold is duller than it
was. Measured as partial-spectrum deviation from the pre-fix path — off-harmonic
bins excluded, so alias removal does not inflate it:

| f0 | drive 0.5 | drive 1.0 |
|---|---|---|
| 110.7 Hz | −20.1 dB | −18.8 dB |
| 440.7 Hz | −11.2 dB | −14.9 dB |
| 1000.7 Hz | −13.1 dB | −11.4 dB |
| 4000.7 Hz | −4.1 dB | −5.6 dB |

−11 dB is roughly a 28 % change in partial magnitudes; −4 dB is a different
spectrum. So this is not a subtle correction at the extremes — **any patch on
Fold will sound different**, most so at high pitch, where the old output was
predominantly alias and the change therefore runs *towards* a true Fold rather
than away from it. Exactly one factory preset selects the mode — **"Fold
Engine"**, at drive 0.5, mix 0.25, filter at 900 Hz — so the factory bank is
affected at the mild end. User patches on Fold will shift.

### The two costs: reported latency, and ×7 CPU

**CPU: ×6.7 to ×8.5.** Measured, not estimated — this was the cost that came in
worst against expectation, and the figure is recorded here because "roughly
double the oversampling work" was wrong by a factor of three. Per 512-sample
stereo stage at drive 1.0, where one block is 10.67 ms of audio:

| mode | pre-fix | shipped | | of one core |
|---|---|---|---|---|
| Soft Clip | 9.92 µs | 66.94 µs | ×6.8 | 0.63 % |
| Hard Clip | 7.00 µs | 59.49 µs | ×8.5 | 0.56 % |
| Tube | 8.90 µs | 64.01 µs | ×7.2 | 0.60 % |
| Fold | 12.45 µs | 83.09 µs | ×6.7 | 0.78 % |

JUCE's equiripple half-band FIR at max quality is simply far more work than the
polyphase IIR — the ~120 taps per stage that buy the narrow transition band are
the same taps that account for the latency — and 4× runs two such stages. In
absolute terms the stage goes from 0.12 % to 0.78 % of one core, which on a
16-voice wavetable synth is small beside the voices; it is nonetheless a real
increase paid on every instance by default.

For the record, the candidate sweep this was chosen from (Fold with ADAA, µs per
block, against the 12.45 µs pre-fix path):

| config | µs | ×pre-fix | latency | alias @ drive 1.0, 110/440/1k/4k Hz |
|---|---|---|---|---|
| 2× IIR | 20.05 | ×1.7 | 3.1 | −29.2 / −22.9 / −25.3 / −9.3 |
| 4× IIR | 51.84 | ×4.3 | 4.4 | −27.3 / −22.1 / −32.3 / −7.2 |
| 2× FIR | 46.37 | ×3.9 | 49.0 | −31.5 / −24.6 / −25.2 / −21.7 |
| **4× FIR** | **83.48** | **×7.0** | **59.5** | **−30.8 / −23.6 / −28.3 / −24.5** |

Plain ADAA at the existing 2× IIR lands within about 1 dB of the shipped build at
110, 440 and 1000 Hz for ×1.7 and no latency change at all. The whole of the
remaining cost buys one thing: the top octave, −9.3 → −24.5 dB. That is the case
that made IN-09 a defect rather than a character quirk — at 4 kHz / drive 0.5 the
alias was *louder than the signal* — so it is bought deliberately.

### Reported latency: 3.1 → 59.5 samples at 48 kHz

Paid by all four modes, not just Fold, and paid by **default**: `distBypass`
defaults to `false`, so the stage is active on a fresh instance even though
`distMix` defaults to `0.0`. ~1.2 ms, host-compensated, and fixed for the
session — neither the filter nor the factor follows a parameter, because
`initProcessing` allocates and because this is the plugin's only latency source
with its latency reported to the host (`PluginProcessor.cpp:765, 1151`); making
either follow `distType` would move reported latency whenever the user changed
distortion type.

One consequence worth recording: the IN-04 behaviour of following `distBypass`
with the reported latency now swings 0 ↔ 59 samples instead of 0 ↔ 3. Hosts that
re-negotiate delay compensation on a latency change will do more work when the
bypass is toggled. Unchanged in design, 16× larger in magnitude.

### Added — `distortion-alias-check`, the eighth gate

`plugins/O-Prism/tests/distortion_alias_check.cpp`, wired behind
`OUARICON_BUILD_TESTS`. The distortion stage had **no coverage of any kind**
before this: seven gates and not one drove `DistortionProcessor`. 91 assertions.

- **[A]** Sanity, including the excitation's own alias floor (−83 to −86 dB), so
  the ratios cannot be measuring the input.
- **[B]** The finding, as ≥ 8 dB improvement over the pre-fix path — **not** as
  parity with the sibling modes. Parity was tried first and is the wrong bar:
  `tanh` is intrinsically gentle and `sin (πu)` is not, so demanding equal
  aliasing demands something the arithmetic does not grant. Fold remains behind
  the saturators in the top octave and no decimator closes that.
- **[C]** The in-gate replica must reproduce `DistortionProcessor` bit-for-bit at
  the shipped configuration. This is what stops [B] measuring a straw man if the
  replica drifts from the code it mirrors.
- **[D]** Soft Clip, Hard Clip and Tube bit-identical to their naive arithmetic —
  the ADAA branch is reached only by `case 3`.
- **[E]** The ill-conditioned branch. Below `kAdaaEpsilon` the 0/0 quotient falls
  back to the midpoint; silence, DC, a full-scale step and a full-scale square
  all render finite, and silence is *exactly* silent. The trap is armed: the same
  path without the guard renders non-finite, so the guard is proven load-bearing.
- **[F]** `reset()` clears the ADAA history.
- **[G]** Diagnostic sweep over (factor × decimation filter) with reported
  latency, kept so the shipped configuration can be re-derived rather than taken
  on trust.
- **[H]** Diagnostic: partial-spectrum movement, the table above.
- **[J]** Diagnostic: CPU per block per mode, plus the four-candidate sweep — the
  tables above. Timed with the excitation generated outside the timed region, so
  only `process()` is measured.
- **[I]** Non-regression for the three saturators, at **zero** tolerance, each
  also printing what 2× FIR would have scored. This is the assertion that caught
  the 2× FIR regression.

The negative control is built in ([B] and [C] together), so nothing needs
reverting in the source for the gate to be falsifiable.

### Note — O-Strata carries the same defect

`plugins/O-Strata/Source/dsp/DistortionProcessor.cpp` is byte-identical to
O-Prism's pre-fix file apart from two comment lines. It has IN-09 in full, is
not a tracked shared module (each plugin holds its own copy), and is **not**
touched here — it belongs to its own `/improve`.

## [1.28.1] - 2026-09-24

Closes the **Info tier** of `CODE_REVIEW.md` — the eight findings `/improve-review`
leaves behind by design. PATCH: no parameter ID, range, type or state-format
change, no preset migration, and **no audio change anywhere**. Every item is
either comment/doc work, a refactor proven bit-identical, or a bounds guard on a
path that was already value-correct.

Two of the ten Info findings did not survive verification as written, and one was
deferred on its merits. Those three are dispositioned below rather than silently
dropped.

### IN-01: REFUTED — the "dead" WavetableGenerator API is live

The review reported `generateProceduralTable`, `generateSaw/Square/Triangle/Sine`
and the `WaveShape` enum as ~105 LOC with no callers anywhere, on the premise that
"`WavetableFactory` owns every factory table". That premise is false.
`WavetableFactory::createFactoryLibrary()` (`WavetableFactory.cpp:178`) *delegates*
factory tables 0–3 to exactly those functions at `:184-187`, and it is called from
`PluginProcessor.cpp:560` and from `tests/dsp_quality_check.cpp:434,487`. Deleting
any of it would have removed the Saw, Square, Triangle and Sine factory
wavetables. Nothing changed.

The finding's secondary observation stands and is *not* acted on here: the three
additive generators are O(N²) (2048 harmonics × 2048 samples ≈ 4.2M `std::sin`
each). That is live construction-time cost, not dead cost, and reducing it would
change the tables' contents — a DSP change, not an Info sweep.

### IN-03c: SKIPPED — `TuningEngine::getScaleFrequencies` is module-owned

Genuinely uncalled, but `Source/TuningEngine.{h,cpp}` is a vendored copy of
`modules/tuning/scala-tuning-engine`, where the identical method sits at
`cpp/TuningEngine.cpp:793`. Deleting it from one consumer makes O-Prism a
customized divergence that the next `/module-upgrade` would fight, and would not
help the other consumers. It belongs to a module change, not to this sweep.

### IN-09: DEFERRED — Fold's aliasing is not patch-shaped

Real: `DistortionProcessor` runs at 2× (`:34`, factor `1`) and Fold is
`std::sin (x * kPi)` (`:95`), whose harmonic order is unbounded — at drive 1.0 the
10× pre-gain puts components an order of magnitude above what 2× can contain.
Neither prescribed fix fits a PATCH:

- **Raise oversampling for this mode.** The factor is fixed in the constructor and
  `initProcessing` allocates, so it cannot follow a parameter on the audio thread.
  Worse, the distortion is the plugin's only latency source and its latency *is*
  reported to the host (`PluginProcessor.cpp:765, 1151`) — reported latency would
  start moving when the user changes distortion type.
- **Swap to a bounded triangle fold.** Changes Fold's timbre for every existing
  patch and preset.

Left open for its own MINOR. It is now the only open finding in the report.

### Changed — comments and docs (IN-10)

- `.planning/IMPROVE-STATE.md` still described the v1.8.0 → v1.9.0 cycle as in
  progress ("Completed Fixes (3/40)") against a plugin shipping 1.28.0, and three
  items it listed as open were re-found by the 2026-09-22 review as IN-04/IN-05.
  Moved to `.planning/archive/` with an explicit ARCHIVED header.
- `.planning/CODE-REVIEW.md` (the resolved v1.18.1 review) now carries a
  `superseded_by` front-matter key. Its numbering is its own — its IN-08 is not
  this report's IN-08, which is exactly the confusion the key prevents.
- `.planning/SIMPLIFICATION-AUDIT.md` now states that it was audited against
  v1.17.0 and that its line numbers have drifted. Phase 3 (MEDIUM-01..07 +
  LOW-01..05) is still genuinely open, so the `/simplify-phase3` pointer at the
  v1.17.1 entry below remains accurate and was left alone.

### Changed — refactors, all bit-identical (IN-02, IN-04, IN-05, IN-07)

- **IN-02: the two mipmap builders were ~55 lines of verbatim duplication.**
  `generateMipmaps` and `generateMipmapsForFrame` had identical FFT setup, bin
  zeroing, negative-frequency mirror loop, IFFT and copy. Extracted to one
  file-static `buildFrameMipmaps`; both callers own their FFT and scratch buffers
  and pass them in, so the whole-table path keeps its allocate-once property.
  The guard-sample write is deliberately **not** in the helper — that is the one
  place the two paths differ (whole-table sweeps every guard once at the end;
  single-frame sets only its own frame's, per level) and folding it in would end
  the equivalence. Side effect: the duplicated `bin * 2` indexing was the source
  of 8 `-Wsign-conversion` warnings; there are now 4.
- **IN-04: the 24 dB cascade recomputed its Butterworth `h` every sample** from a
  literal `0.707`, and `processSingleSVF` recomputed its own `h` every sample too.
  All four coefficients (`g`, `R2`, `h`, `butterR2`/`butterH`) are pure functions
  of cutoff, resonance and sample rate, so they now live in
  `updateCoefficients()`. `processSingleSVF` takes its coefficient pair as
  arguments, which lets the second stage run the shared core instead of
  open-coding it.

  **The literal `0.707` is preserved exactly and must not be "corrected".** It
  sits 1.510e-4 relative below true Butterworth (`2*0.707 = 1.414` against
  `sqrt(2) = 1.4142135623730951`, measured, not estimated). The old comment
  claimed `R2 = sqrt(2)`, which was simply wrong; the comment now states the
  literal, the measured gap, and why substituting the exact value is not on the
  table — it changes rendered output for every existing patch on LP24/HP24/BP24.
- **IN-05: `processNotch` was `processSingleSVF`'s core plus one line.** Folded in
  as `case 6: return yLP + yHP;`. Same operations in the same order.

  One nuance preserved deliberately: for an out-of-range `filterType` the pre-fix
  24 dB path ran the second stage's integrators and then returned *stage 1*.
  `filterType` is an APVTS Choice over 0–6 so this is unreachable, but it is
  reproduced verbatim rather than tidied away, so the refactor is bit-identical
  even on the branch that cannot execute.
- **IN-07: `getFrameHarmonics` built a `juce::dsp::FFT` on every call** — 2048-point
  twiddle tables allocated per harmonic-editor refresh — purely because the method
  is `const` and the `fft` member was not `mutable`. It is now. Safe to share:
  all five uses (`:213, 254, 305, 527, 545`) are message-thread, reached only from
  the WebView native functions in `PluginEditor.cpp`; the audio thread never
  touches the object.

### Fixed — IN-06: the mod matrix rescanned all 16 slots every sample

`ModulationMatrix::evaluate()` is called per sample per voice
(`PrismVoice.cpp:627`). It zeroed all 26 destinations and walked all 16 slots
regardless of how many were enabled — at 16 voices and 48 kHz, tens of millions of
operations a second to service the two or three routes a typical patch uses.

`updateFromAPVTS()` (already once per block) now compacts the passing slots into
`activeSlots` and records the destinations they reach; `evaluate()` walks and
clears only those. Half of this already existed: `destRouted` /
`isDestinationRouted()` were added for REG-03 in v1.27.0 and already computed the
routed-destination set using the same predicate, so that set is reused rather than
recomputed. Both bounds checks `evaluate()` performed per sample are hoisted too —
a slot that would fail either can never contribute, so it never enters the list.

**The trap this change walks into, and what stops it.** If `evaluate()` clears only
the currently-routed destinations, a destination that was routed last block and is
not routed now keeps the offset it last accumulated — permanently, because nothing
would ever zero it again. A stuck modulation offset on a route the user just turned
off. The old code was safe only because it wiped all 26 every sample.
`updateFromAPVTS()` now snapshots the previous routing and zeroes exactly the
destinations that just left the set — a **transition clear**, once per transition.

**The first attempt at this was a blanket `destOffsets.fill (0.0f)` in
`updateFromAPVTS()`, and it was wrong.** `updateFromAPVTS()` runs once per MIDI
**sub-block**, not once per block, and `PrismVoice` reads `ModDest::Pitch` at the
*top* of the sample loop (`PrismVoice.cpp:599`) — one sample late, using whatever
the previous iteration's `evaluate()` left behind. Wiping a still-routed
destination at a sub-block boundary therefore changed the rendered pitch on the
first sample after every MIDI event, making the render density-sensitive: max
\|diff\| **0.380141199** at 15 CC/block against the undivided block. `FiltACutoff`
was unaffected because it is read at `:756`, *after* `evaluate()`. Caught by
`lfo-subblock-check` `[A]`/`[D]`, which failed 3/21; the transition clear restores
21/21. Destinations that stay routed carry across a sub-block boundary exactly as
they did before IN-06.

Accumulation order is unchanged: `activeSlots` is filled in ascending slot index,
so two routes onto one destination still sum in the same order. Float addition is
not associative, so this is a real constraint rather than a formality, and `[N4]`
asserts it bit-exactly.

### Removed — IN-03b: dead `ModulationMatrix::clearOffsets`

Deleted, as the review prescribed. It had no callers and `evaluate()` already
filled zero.

Recorded because the intermediate state is instructive: this sweep first tried to
resolve IN-03b *by making the function live*, as IN-06's per-block wipe. That wipe
turned out to be the density-sensitivity bug above, so the function went back to
having no caller and the finding resolves by deletion after all. The clean-looking
pairing of two findings was the wrong answer, and only the sub-block gate
distinguished it from the right one.

### Fixed — IN-03a: `SVFFilter::setKeyTrack` removed

Zero callers (`PrismVoice` computes key tracking itself and calls `setCutoff`), and
wrong as written: it multiplied `cutoffHz` into itself cumulatively on every call.
Deleted from both header and implementation.

### Fixed — IN-08: `readSample` could index one past the frame

`phase -= std::floor (phase)` does not guarantee `phase < 1.0`. For a tiny negative
phase such as `-1e-20` it evaluates `1.0 - 1e-20`, which rounds to **exactly 1.0**
in double (eps at 1.0 is ~2.2e-16). That puts `samplePos` at 2048.0 and `idx0` at
2048, so the eight trilinear `idx0 + 1` lookups read sample index 2049 of a
2049-element frame — past its end, and past the end of the whole buffer for the last
frame at the last mipmap level. `WavetableData::getSample` is a bare vector index
with no bounds check, so that is an unchecked heap read.

Closed with `idx0 = std::min (idx0, WavetableData::kTableSize - 1)`.

Not reachable from the plugin: every internal caller wraps first (Bend returns
`pow(p, e)` with `p >= 0`, FM wraps, Sync/Off read a wrapped accumulator), and the
`oscAPhase`/`oscBPhase` parameters that feed `resetWithPhase` are non-negative. It
*is* reachable through the class's public API, since `resetWithPhase` takes an
unvalidated phase — which is how the gate reaches it.

**Audio-neutral, and that is why it sat latent.** Without the clamp, `frac` is
exactly 0.0, so the interpolation is `a + 0.0 * (b - a)` and the out-of-bounds `b`
is multiplied away: the read happens, the value does not change. With the clamp,
`idx0` is 2047 and `frac` is exactly 1.0, landing on the guard sample — which
`setGuardSamples()` holds equal to sample 0, the same value. `[X6]` asserts the two
render bit-identically.

### Notes

`O-Prism-dsp-quality-check` grew from 64 to **79 checks, 0 failed**, covering the
four behaviour-adjacent findings. `-Wfloat-equal` is avoided throughout by the
`! (std::abs (d) > 0)` form the file already used for `[D]`, so the sweep adds no
compiler warnings; the only warning delta in the whole plugin is IN-02's 8 → 4.

**IN-04 / IN-05 — negative control by reproduction, not by golden.** `LegacySVF` in
the gate is v1.28.0's arithmetic copied verbatim — per-sample `h`, duplicated notch
body, `0.707` inlined twice — and `[S1]` requires the two to agree to the bit over
483,840 samples (3 rates × 7 types × 6 cutoffs × 5 resonances × 3 drives). A
hardcoded digest would not do: the gate builds at `-O3`, where arm64 FMA
contraction can legitimately move the last bits of an expression a `-O0` capture
would not, so a fixed hash would fail for reasons unrelated to the refactor.
Confirmed to fail on a real break — setting `butterR2` to exact `sqrt(2)` gives
**207,360 mismatches, worst |diff| 3.186e-4**, and 207,360 is exactly the 24 dB
cascade's sample count reported by `[S2]`, i.e. every cascade sample and no others.
Corroborated independently: `SVFFilter.cpp` has no JUCE dependency, so the same
sweep compiled standalone at `-O0` hashes to `0x3C9207A97B1E76E5` both before and
after the refactor, and to `0xDE950D98FD065DDF` under the `sqrt(2)` break.

**IN-06 — two negative controls, and they are complementary.** Removing the
transition clear entirely fails `[N2]` with the offset frozen at **0.999999940**
(it had been 1.000000) and fails `[N3]`. Replacing it with the blanket wipe instead
passes `dsp-quality-check` with **0 failures** while failing `lfo-subblock-check`
3/21 on the Pitch density assertions. So neither gate alone is sufficient for this
change: the mod-matrix assertions see the stale-offset half, the sub-block gate sees
the carry-across-boundary half, and a fix has to satisfy both. Both breaks restored
and SHA-256 verified. `edit_rotation_check`'s existing 200-configuration unrouted
sweep asserts the stale-offset property independently and also still passes.

**IN-08 — the honest position on what is gated.** `[X1]`–`[X3]` pin the arithmetic
(the wrap really does reach exactly 1.0; the unclamped index really is 2048) and
`[X6]` pins audio-neutrality, but **none of them can fail if the clamp is removed** —
the defect is an invisible read, not a wrong value. `[X7]` is the assertion that
can. It plants an infinity at frame 1 sample 0, which is byte-for-byte where an
overflowing read of frame 0 lands and nowhere a legitimate read reaches, exploiting
`0.0 * inf == NaN` to make the invisible read visible. Removing the clamp fails
`[X7]` with a rendered `nan`; `[X7-nv]` proves the trap is armed by reaching the
same infinity through an in-bounds read and getting `nan` on purpose. Three frames
rather than two, so the test does not itself depend on an out-of-bounds read.

### Still open

**IN-09 only** (Fold aliases at 2× oversampling — see above). All Critical and
Warning findings were dispositioned in v1.26.1 through v1.28.0; the Info tier is
closed apart from IN-09's deferral and IN-03c's referral to the module.

## [1.28.0] - 2026-09-24

Closes the Warning tier of `CODE_REVIEW.md`. Three findings were real and are
fixed — **WR-06** (renders were not reproducible), **WR-02** (Sync and Bend
aliased) and **WR-08** (glide ran in the wrong domain). Two did not survive
verification and are **retracted with evidence**: **WR-04** is inert and
**WR-05** is a misdiagnosis whose prescribed fix measurably makes things worse.

MINOR: no parameter ID, range, type or state-format change, and no preset
migration — but WR-02 and WR-08 change rendered output for existing patches,
and WR-06 threads a voice index through voice construction, so this is more
than a patch.

### WR-06: two clock-seeded RNGs made any render non-reproducible — FIXED

`LFO::random` (Sample & Hold) and `NoiseGenerator::randomL/randomR` were
default-constructed `juce::Random`, and that constructor calls
`setSeedRandomly()` — high-resolution ticks, wall clock and the object address.
Every instantiation drew a different stream, so two bounces of the same project
with S&H on an LFO or any noise level above zero differed sample-for-sample, and
O-Prism could not have a byte-stable offline render gate at all.
`WavetableOscillator::resetWithRandomPhases` was the milder third case: an LCG
seeded from `this`, stable within a process but moving with the heap layout, so
it varied across runs and builds.

**Fix.** `PrismVoice::setVoiceIndex (i)`, called once per voice from the
processor's construction loop before `prepare()`, hands every RNG the voice owns
a distinct deterministic seed: the index is mixed by Knuth's 2654435761, then
each component is offset by the golden-ratio constant `0x9E3779B9` — separation
in the high bits, which an LCG propagates, unlike the low bits a small XOR
would have varied. The four processor-level `fxLfo[]` are seeded on the same
terms in `prepareToPlay`. `prepare()` rewinds each stream to its seed, which is
what makes a *render* reproducible: the host calls it once per bounce.

Two deliberate non-choices, both commented at the source:

- `NoiseGenerator::reset()` does **not** re-seed. It fires on every note-on, and
  re-seeding there would restart the same noise burst on each note — which reads
  as a pitched artefact, not as noise.
- The per-voice seeds must stay **distinct**. `resetWithRandomPhases` gave the
  same phase set on every note of a given voice and a different set per voice;
  collapsing that to one shared seed would make all 16 voices phase-coherent and
  change the level.

### WR-02: mipmap level was chosen from the un-warped frequency — FIXED

`readSample` picked its level from the member `frequency`, but Sync runs the
slave accumulator at `phaseIncrement * (1 + 3*warpAmount)` — up to 4x — and Bend
applies `pow(phase, 1 + 3*warpAmount)`, compressing the cycle into its head.
Both generate harmonics far above the unwarped spectrum while reading a table
band-limited for the base pitch, so the surplus folded: Sync at warp 1.0 around
C6 aliased audibly and cleaned up as warp swept back to 0.

**Fix.** A cached `warpHarmonicScale`, recomputed by both `setWarpType` and
`setWarpAmount`, scales the frequency the level selector sees;
`getLevelSelectFrequency()` exposes the product. Sync and Window take
`1 + 3*warpAmount`, Bend takes the same value as a proxy for its exponent, and
Off and FM stay at 1.0 — FM's index is `fmInput`, which moves every sample, so no
cached scale describes it.

Two details that are easy to get wrong:

- The Sync predicate mirrors `getNextSampleStereo`'s `isSyncMode` **exactly**,
  `0.001f` floor included. Below the floor the sync branch is not taken and the
  accumulator runs at the base rate, so scaling the level there would
  band-limit a spectrum nothing had widened.
- The recompute sits **outside** `setWarpType`'s change guard, so it cannot
  leave a stale scale behind (`pattern_conditional_coeff_update_leaks_enabled_flag`).

Expect Sync and Bend patches at high warp to sound duller and cleaner. That is
the trade the fix makes.

### WR-08: glide interpolated in linear Hz, not in pitch — FIXED

`currentFreq = currentFreq*c + targetFreq*(1-c)` is a one-pole on **frequency**.
Perceived pitch is logarithmic, so a C2 to C5 glide crawled through the bottom
octave and crossed the top one in a fraction of the time. For a plugin whose
premise is microtonal pitch accuracy that is the wrong domain.

**Fix.** The one-pole runs on `log2(frequency)`; `currentLog`/`targetLog` are
kept in step with `currentFreq`/`targetFreq` at every mutation, and
`getNextFrequency` returns `exp2(currentLog)`. The one-pole *shape* is unchanged
— same coefficient, same asymptotic approach — only the domain moves. `toLog`
floors at 1e-6 Hz so a zero target cannot poison `currentLog` with `-inf`. Cost
is one `exp2` per sample and only while a glide is running: the convergence
early-out returns before it once the note has arrived.

Measured: the glide now covers equal cents per sample rather than equal hertz,
so at the halfway point in pitch the frequency is the geometric mean
185.0010 Hz (exact 184.9972 Hz) where the old code passed 294.33 Hz.

### WR-04: mono output dropped the left delay line — RETRACTED (guard applied)

`rightData` aliases `leftData` on a one-channel block, so `rightData[i] = wetR`
overwrote `leftData[i] = wetL`. The review concluded that "in PingPong mode the
two lines carry genuinely different signal, so mono ping-pong is the right line
only". True in stereo, **false in mono** — and mono is the only case where the
aliasing happens.

In mono `rightData` aliases `leftData` for *reading* too, so `inputL == inputR`.
`DelayProcessor` is symmetric end to end — same maximum delay, same lowpass type
and 8 kHz cutoff on both feedback filters, one *shared* `delaySamples` smoother
driving both reads, both feedback states reset to 0 — and PingPong's
cross-feedback is itself symmetric. Nothing ever breaks the symmetry, so
`wetL == wetR` for all time and the overwritten store held a bit-identical
value. Measured: max |L-R| is exactly 0.0.

The prescribed guard is applied anyway — it is free, it makes the mono intent
explicit, and it is the correct arithmetic if an asymmetric mono path is ever
added — but **it fixes no live defect and changes no audio**, which the gate
asserts directly.

### WR-05: pink noise had no rate correction — RETRACTED, no change made

The three Paul Kellet poles are published for 44.1 kHz, and Brown, Vinyl and
Wind all scale their coefficients by the rate while Pink does not. The mechanism
is real for a pole in isolation. The conclusion — "measurably brighter at 48 kHz
and noticeably so at 96 kHz" — does not survive measurement.

Worst octave-band deviation from the 44.1 kHz reference, 125 Hz to 16 kHz,
measured as power per Hz (Welch-averaged, 8 s per rate):

| coefficients | 48 kHz | 96 kHz |
|---|---|---|
| **as shipped (unchanged)** | **0.160 dB** | **0.631 dB** |
| poles warped `a' = a^(44100/fs)` | 0.650 dB | 5.010 dB |
| that plus the white-noise PSD rescale | 0.282 dB | 1.632 dB |

Every correction is worse than doing nothing, and 0.160 dB at 48 kHz is not
"measurably brighter" by any standard. The reason both corrections fail is that
preserving each pole's frequency and each section's DC gain is not the same as
preserving the **summed** response — and the sum is what is audible. The three
sections plus the flat direct term happen to combine into a magnitude that is
already nearly rate-invariant, because the frequency-axis compression at a
higher rate offsets the 1/fs fall in white-noise power per Hz almost exactly.

The coefficients are unchanged. A retraction note sits at the constants, and the
gate runs both prescribed corrections through the same measurement so
re-applying either one fails.

**Separate observation, not fixed and not a WR-05 restatement:** a `±1` white
sequence has fs-independent *total* power, so its power per Hz falls as `1/fs`.
White and Digital noise are therefore ~3.4 dB quieter in the audio band at
96 kHz than at 44.1 kHz for the same `noiseLevel`. Pink escapes this only by the
coincidence above. Recorded in NOTES.md under Known Limitations rather than
fixed here — it is a new finding, not part of this batch's scope.

### Testing

New gate `O-Prism-dsp-quality-check`, **64/64**. Three of the five findings
carry a **built-in negative control** — the pre-fix arithmetic is reproduced
inside the gate, so they are falsifiable without touching a source file:

- **WR-08**: the linear-Hz one-pole is re-implemented in the gate and must fail
  both pitch-domain assertions. It does: pitch half-life spread 39.113 % against
  0.0000 % for the fix, and up/down asymmetry 0.4466 against 0.000000000.
- **WR-05**: both prescribed coefficient sets are run through the identical
  measurement and must each be worse than shipped. Numbers in the table above.
- **WR-04**: `[M1]`/`[M2]` prove the inertness directly (max |L-R| = 0.0, mono
  output bit-identical to both the sum and the right line alone), and `[M3]`
  pins the arithmetic that would matter if the lines ever diverged.

**WR-06 and WR-02 negative control, run with a source revert** (six files
snapshotted, reverted, gate-only rebuild, restored and SHA-256 verified against
the snapshot): **16/64 fail, exactly the expected set** — the four `[D]`
bit-identity renders (max |diff| 0.835518658 / 0.693961382 / 0.707067966 /
1.222041726), the four `[D-lfo]`/`[D-noise]` same-seed and prepare-rewind
assertions, `[D-osc]` different-seeds, and the seven `[W]` scale assertions that
are not 1x. Everything else stayed green.

One nuance in that result, noted at the assertion: `[D-osc]` *equal* seeds
passes pre-fix, because each oscillator in the helper is built and destroyed on
the same stack address, so the `this`-seeded LCG produced identical phases every
time. The pre-fix failure lands entirely on the different-seeds assertion. The
processor-level `[D]` checks hold two instances **alive at once** for the same
reason — sequentially created instances can be handed the same heap address, and
the comparison would then pass on pre-fix code for the wrong reason
(`pattern_distinct_buffer_addresses_are_not_an_allocation_bound`).

WR-02 has no built-in control: pre-fix `getLevelSelectFrequency()` returns
`frequency` unconditionally, so the contract can only be falsified by reverting.

Regression: `lfo-subblock-check` 21/21, `fx-mod-nan-check` 159/159,
`edit-rotation-check`, `wavetable-cow-check`, `bend-state-check` and
`geometry-check` all 0-failed. `auval -v aumu OuPr OuDv` and pluginval
strictness 10 both SUCCEED on the installed 1.28.0 bundles.

Not gated, deliberately: WR-02's audible improvement. Aliasing in a sync'd or
phase-distorted oscillator is periodic at the master f0, so it lands *on* the
harmonics rather than between them and no inharmonic-energy metric separates it.
The gate pins the level-selection contract exactly instead, and the listening
check is a human row.

## [1.27.2] - 2026-09-24

**WR-01: free-running LFOs replayed the same phase in every MIDI sub-block.**
Under continuous controller traffic — aftertouch, CC1, or any CC at all — a
free-running LFO advanced a fraction of the distance it should and audibly
stuttered. Tempo-synced and per-note LFOs were never affected.

PATCH: no parameter ID, range, type or state-format change, no preset
migration, and no change to any rendered value in the absence of dense MIDI.

### Root cause

`juce::Synthesiser::renderNextBlock` splits the buffer at MIDI events whenever
the gap is at least `minimumSubBlockSize` (default 32; O-Prism never calls
`setMinimumRenderingSubdivisionSize`), and calls `renderVoices` — hence
`PrismVoice::renderNextBlock` — once per sub-block. The voice seeds
`lfoN.setPhase (processor->getGlobalLfoPhase (n))` at the top of **every** one
of those calls.

`advanceGlobalLfoPhases` ran once per `processBlock`, *after*
`renderNextBlock` returned. So with k sub-blocks the free-running LFO was
rewound to the same start phase k times and only ever advanced through the
last sub-block's worth of samples. At ~30 events per block it covered roughly
1/30th of the ground it should.

The global phase itself was never wrong — it advanced by the full block length
exactly as intended, which is why `fxLfo[]` and anything reading
`getGlobalLfoPhase()` after the block looked correct. The damage was entirely
in what the *voices* sampled on the way through.

### The fix

`PrismSynthesiser`, a `juce::Synthesiser` subclass, overrides `renderVoices`
and advances the global phase by **that sub-block's** length, immediately after
the voices have seeded from it. `processBlock` no longer advances at all.

The sub-block lengths sum to the block length, so this redistributes the
advance rather than adding to it: the end-of-block phase is unchanged to the
last bit, which is what lets `fxLfo[]` keep reading `globalLfoPhase` after
`renderNextBlock` exactly as before. Measured identical at 0.768000000000 in
both the undivided and the 16-sub-block case.

Two coupling notes, both recorded at the declaration:

- `juce::Synthesiser` skips `renderVoices` entirely when the output has no
  channels, so the advance would be skipped with it. `processBlock` returns on
  a zero-channel block before it ever reaches the synthesiser (WR-09), so the
  two agree today — but they now have to be changed together.
- `globalLfoPhase` is no longer merely a block-boundary value. It is the
  free-run phase at the current render position, everywhere.

### Testing

New gate `O-Prism-lfo-subblock-check`, **21/21**. The observable is that MIDI
carrying no modulation must not change the sound: CC#20 is inert on both paths
(`processBlock`'s scan reads only note on/off, All Notes/Sound Off, CC#1 and
channel pressure; `PrismVoice::controllerMoved` is empty), so all it does is
force a sub-block boundary.

- **[A0]** baseline reproducibility — two instances render bit-identically
  (max |diff| 0.0). WR-06's clock- and address-seeded RNGs are kept out of the
  path by construction rather than by hoping: Sine shape (not S&H), noise and
  sub at their 0.0 defaults, and osc A/B Phase set above zero so `startNote`
  takes the `resetWithPhase` branch instead of `resetWithRandomPhases`.
- **[A]** the finding: 15 CC#20 per block 32 samples apart (16 sub-blocks) and
  3 per block (4 sub-blocks) each render bit-identically to the undivided
  block, for LFO1 → Pitch and LFO1 → FiltA Cutoff. Pitch integrates the LFO
  error and the filter does not, so a pass on both rules out either one's
  sensitivity carrying the result.
- **[B]** non-vacuity: at amount 1 the route moves the audio by 0.348 (Pitch)
  and 0.337 (FiltA Cut) against amount 0 — [A] is not comparing two dead
  renders.
- **[C]** traversal: the window is 0.768 of a cycle by construction, so the
  comparison cannot alias back onto its own start, and the global phase lands
  on the analytic `rate × samples / sampleRate` to 1e-9.
- **[D]** the control that proves the CC events are inert: with free-run
  **off**, a per-note LFO never reads the global phase, so density must not
  matter either before or after the fix — and it does not (max |diff| 0.0).
  Without this, [A]'s pre-fix failure could have been the CC traffic itself.
- **[E]** the end-of-block phase is unchanged by the redistribution, at both
  densities, to 0.0.

Negative control — restore the single `processBlock` advance and delete the
`PrismSynthesiser` override: **4 of 21 fail, and they are exactly the four [A]
assertions** (max |diff| 0.359 and 0.345 on Pitch, 0.251 and 0.067 on FiltA
Cut). [A0], [B], [C], [D] and [E] all stay green — including [C] and [E],
because the *global* phase was already correct pre-fix. The gate isolates what
the voices see and nothing else.

Regression: `fx-mod-nan-check` 159/159, `edit-rotation-check` 28/28,
`wavetable-cow-check` 41/41, `bend-state-check` 15/15, `geometry-check` PASS
(0 failed). `auval -v aumu OuPr OuDv` and pluginval strictness 10 both SUCCEED
on the installed bundles.

### Still open

Unchanged from v1.27.1 apart from WR-01 closing: the DSP-quality tier (WR-02,
WR-04, WR-05, WR-06, WR-08, IN-09) and the IN-* cleanup sweep.

## [1.27.1] - 2026-09-23

**Retraction and guard: the v1.27.0 "FX mod NaN" was a test-harness artifact.**
The v1.27.0 entry left an open finding — routing any source to `Reverb Mix`,
`Delay Mix`, `Chorus Mix`, `Dist Mix` or `Master Vol` rendered NaN on the first
block — and blamed `juce::jlimit` for passing a NaN offset through. Measuring
it properly showed both halves of that to be wrong. **No released build was
ever affected and no DAW can reach the failure**, but two real defects sat
underneath it, and both are fixed here.

PATCH: no parameter ID, range, type or state-format change, no preset
migration, and no change to any value a conforming host ever computes.

### Root cause

`AudioProcessor::getSampleRate()` is set by `setPlayConfigDetails`, **not** by
`prepareToPlay`. It is read in exactly **one** place in the entire plugin —
`processBlock`, line 829, feeding `advanceGlobalLfoPhases`. Two of O-Prism's
four console gates (`edit_rotation_check`, `wavetable_cow_check`) called only
`prepareToPlay`, so every block they rendered ran with `getSampleRate() == 0`.

`rateHz / 0.0` is infinity, and the wrap on the next line —
`phase -= std::floor (phase)` — turns that into a **NaN**, because
`inf - floor(inf)` is NaN. It is then permanent: every later block does
`phase += increment` onto a NaN.

`globalLfoPhase` feeds `fxLfo[]`, whose output is the LFO1–4 source of the
**processor-level** matrix, and those five destinations are precisely the ones
consumed from `fxModMatrix` in `processBlock`. The other twenty are voice-level
— read from the voice's own matrix, driven by the voice's own LFOs, which are
prepared from `prepareToPlay`'s *argument* and so never saw a zero rate. That
is the whole of "only these five". `jlimit` was a bystander: it never had a
finite value to clamp, and clamping it would have masked the cause.

Measured, with the host contract honoured (`setPlayConfigDetails` first): all
25 destinations render finite and audible, all 10 sources into all 5
processor-level destinations render finite, and all 18 tempo-sync divisions
render finite. Every JUCE wrapper publishes the rate before the first block, so
the configuration that failed is one no host produces.

### Fixed

- **`advanceGlobalLfoPhases` can no longer manufacture a permanent NaN.** A
  non-positive or non-finite sample rate, a zero block, or a non-finite
  increment now skip the advance instead of poisoning the phase, and a phase
  that is *already* non-finite restarts at 0 rather than staying poisoned. Cost
  is one compare per block. The reason this is worth fixing even though no host
  reaches it is the failure mode, not the likelihood: the NaN is unrecoverable.
  `prepareToPlay` refills `globalLfoPhase` with 0, so the phases *look* clean
  after a re-prepare while the output does not — by then the NaN has reached
  `masterVolSmoothed` and the effect tails, and neither is cleared there. One
  bad block silenced the instrument for the life of the instance. Same family
  as the SVF's `flushIfNonFinite`.

- **Two gates rendered audio in a state no host produces.**
  `edit_rotation_check` (three instances) and `wavetable_cow_check` now call
  `setPlayConfigDetails (0, 2, kSampleRate, kBlockSize)` before
  `prepareToPlay`, as `geometry_check` and `bend_state_check` already did —
  which is exactly why only the first two ever saw the NaN. Both still pass at
  a real sample rate: `edit-rotation-check` 28/28, `wavetable-cow-check` 41/41.
  This omission is what produced the bogus v1.27.0 finding, so it is fixed at
  the harness rather than papered over in the plugin.

- **The v1.27.0 "Still open" note is retracted in place** rather than deleted,
  with a pointer here. It asserted a user-reachable NaN and a wrong mechanism;
  leaving it standing would have sent the next reader after `jlimit`.

### Testing

New gate `O-Prism-fx-mod-nan-check`, **159/159**:

- **[A]** all 25 destinations, source LFO1 at full amount — finite, still
  audible, global LFO phases still finite.
- **[B]** all 10 sources into each of the 5 processor-level destinations — 50
  combinations, finite. [A] fixes the source and sweeps destinations; [B] fixes
  the destination and sweeps sources, so neither axis is assumed.
- **[C]** the negative control, built in: an instance that never declares its
  rate must still render finite. This fails on pre-fix code **without reverting
  a file** — it is the guard's own contract, not an experiment someone has to
  remember to run.
- **[D1]** the rate published late with nothing else re-initialised: phases
  must become finite *and advance*. **[D2]** the same with a full re-prepare,
  which is what shows the poison outliving the phases themselves.
- **[E]** all 18 tempo-sync divisions finite — the sync arm has its own
  division, `1/(beats*60/bpm)`.
- **[F]** non-vacuity: each of the five routes must actually change the
  rendered level (54.1%, 53.6%, 16.8%, 2.8%, 18.9%). Without this, [A] and [B]
  would pass just as happily on a build where `fxModMatrix` was dead and every
  offset was a hard zero — the one other way to make a NaN go away.

Negative control, by reverting `advanceGlobalLfoPhases` to the v1.27.0 form:
**9 of 159 fail**, and they are exactly [C] and [D] — [A], [B], [E] and [F]
still pass, because they run under the host contract where the pre-fix code was
already correct. The gate isolates the guard and nothing else.

Regression: `edit-rotation-check` 28/28, `wavetable-cow-check` 41/41,
`bend-state-check` 15/15, `geometry-check` PASS (0 failed). `auval -v aumu OuPr
OuDv` and pluginval strictness 10 both SUCCEED on the installed bundles.

### Still open

Unchanged from v1.27.0: WR-01 (free-run LFOs replay the same phase in every
MIDI sub-block), the DSP-quality tier (WR-02, WR-04, WR-05, WR-06, WR-08,
IN-09) and the IN-* cleanup sweep.

## [1.27.0] - 2026-09-23

**Code-review batch 2: the wavetable publish path.** Resolves CR-01 and CR-02
from `CODE_REVIEW.md` (v1.26.0) — the two halves of the wavetable lifetime
problem that v1.19.0 left open. v1.19.0 solved *freeing* a table the audio
thread might read; it did not solve *mutating* one (CR-01), and every pointer
publish crossed threads with no ordering (CR-02).

Also folded in: REG-01 … REG-04, four regressions introduced by this batch and
by v1.26.1 and caught before either was committed. Neither version shipped, so
they are corrected here rather than tracked as a follow-up release.

MINOR rather than PATCH: no parameter ID, range, type or state-format change
and no preset migration — sessions and presets round-trip identically — but
the editor's mutation path is restructured, which is the batching the review
itself prescribed for these two.

### Fixed

- **The wavetable editor no longer mutates the table the audio thread is
  reading (CR-01).** `startEditing()` stores `wavetableEditor.getWorkingTable()`
  into `userTablePtrA/B`, so from that moment the voices read that exact buffer
  every block for live preview. Every editor operation then wrote straight into
  it from the message thread: level 0 overwritten via `std::copy`, then
  `generateMipmapsForFrame` rewriting all 10 mipmap levels and the guard sample
  for that frame — with no synchronisation of the *contents* between the two
  threads.

  Holding a pad chord, opening the wavetable editor on that oscillator and
  dragging a harmonic bin made the audio thread read level-0 samples and mipmap
  levels that were half-old and half-new: torn floats, i.e. audible garbage,
  and formally UB. Every ops-bar button (Normalize, Fade, Reverse, Reverse
  Order, Smooth) was the same path, as was the harmonic editor.

  All seven mutating operations are now copy-on-write, via a two-buffer publish
  rotation in `WavetableEditor`. `workingTable` is LIVE — the buffer
  `startEditing()` published, read by the voices every block. `shadowTable` is
  PRIVATE, and every operation writes into it through `acquireShadow()`, so no
  operation ever touches a buffer another thread holds.

  A publish is a swap, not a copy: `commitPendingEdits()` makes the shadow live
  and hands back the buffer it displaced, which the processor holds in a single
  `coolingEditBuffer` slot until the audio thread can no longer reach it and
  then returns to the editor as the next shadow.

  The publish order is load-bearing: the new pointer is stored *before* the old
  buffer starts cooling. The stamp is the current block generation and the
  reaper's `+2` rule guarantees a full `processBlock` has both started and
  finished since; every block starting after the store runs
  `updateWavetableAssignments` first and so repoints its voices at the new
  table, which is what makes the old one safe to reuse.

  Mutating calls route through a new `OPrismAudioProcessor::editWavetable()`
  wrapper rather than the editor directly, so a future call site cannot publish
  a table without cycling the one it replaced.

- **Wavetable pointers are published with release/acquire, not relaxed
  (CR-02).** `userTablePtrA/B` are `std::atomic<const WavetableData*>` and every
  store and load used `std::memory_order_relaxed`. The message thread fully
  constructs a `WavetableData` — up to ~21 MB of floats for a 256-frame table —
  and then publishes the pointer; the audio thread loads it in
  `resolveActiveTable` and dereferences it in the same block.

  A relaxed store/load pair creates no synchronizes-with edge, so nothing
  ordered the buffer writes before the pointer store. Not theoretical here: the
  primary target is Apple Silicon, and arm64 is weakly ordered — the audio
  thread was permitted to observe the new pointer while the sample data was
  still in the writer's store buffer. Importing a wavetable or selecting a user
  table mid-playback could read uninitialised heap for the first blocks after
  the swap: intermittent, hardware-dependent, and exactly the kind of bug that
  never reproduces on x86 CI.

  All 13 stores are now `memory_order_release` and all 3 loads
  `memory_order_acquire` (11 stores and 3 loads pre-existing, plus the 2 new
  ones in `publishEditedWorkingTable`). No structural change and no cost on
  x86; one `dmb ish` per publish on the message thread and a cheap acquire on
  the audio side. The invariant is documented at the member declaration in
  `PluginProcessor.h` — these must never be weakened back.

### Fixed — regressions in this batch

These four were introduced by the CR-01/CR-02 work above and by v1.26.1, and
found before either was committed. Numbered REG-* to keep them distinct from
the `CODE_REVIEW.md` findings, which are all pre-existing.

- **A harmonic drag no longer clones 20 MiB per display frame, and the retire
  queue is bounded (REG-01).** The first shape of the CR-01 fix cloned the
  whole table per operation: 10 mipmap levels x 256 frames x 2049 floats =
  **20.0 MiB**. The harmonic editor drives operations from
  `requestAnimationFrame` (`wavetable-editor.js`, `scheduleHarmonicUpdate`), so
  a single drag ran that at 60 Hz — ~1.2 GB/s of allocation for an edit that
  touches **one** frame, i.e. 255/256 of every copy was waste.

  The displaced tables went to `retiredTables`, which had no cap and was swept
  only by the 500 ms timer, so ~30 of them (630 MB) accumulated before the
  first sweep even ran. Worse, the reaper's `+2`-generation rule keys off
  `processBlock`: with the transport stopped — exactly when a user opens the
  wavetable editor — the counter never advanced and **nothing was ever freed**.
  The growth was unbounded, not merely large.

  Three changes, each closing a different half:

  1. *Coalesced publish.* Edits land in the private shadow buffer and publish
     only when the rotation is free. An edit arriving while the previous buffer
     is still cooling costs **nothing** — it accumulates in the shadow and
     rides out on the next publish. Publishing faster than the audio thread can
     observe a change is pure waste, so this loses no fidelity: the preview
     tracks the block rate, which is the only rate a change can be heard at.
     The 30 ms timer (was 500 ms) re-tries the publish, which bounds how long a
     gesture's final value can sit unpublished.

  2. *Recycled buffers.* A cooled buffer is returned to the editor as the next
     shadow rather than freed, and repaired on only the frames that diverged —
     ~82 KB for a harmonic drag against a 20.0 MiB whole-table copy. After the
     first allocation an entire drag allocates nothing.

  3. *Two expiry rules, and a sweep that actually runs.* `sweepRetiredTables()`
     is called from `retireTable()` and from `editWavetable()`, not just the
     timer, so the queue drains at the rate tables are produced. And a table is
     now freeable under **either** the `+2` rule **or** a new quiescence rule:
     `blockEntries == blockGeneration` means no block is in flight at all.
     Voices hold raw table pointers between blocks but only dereference them
     inside `renderNextBlock`, i.e. inside `processBlock` — so with nothing in
     flight, nothing can be reading. `blockEntries` is incremented at the top
     of `processBlock` on every path out, including the WR-09 zero-channel
     return, so the two counters stay paired. This is the rule that fixes the
     idle-host case; `+2` alone freezes with the audio thread.

  Measured, 200 edits with the audio thread idle: **2** tables held and **1**
  shadow allocation, against **201** and **200** for the pre-fix shape.

- **A host state restore no longer kills live preview, and a stale editor
  operation can no longer overwrite it (REG-02).** `setStateInformation` never
  called `stopEditing`. `editingOscIndex` and the editor's buffers are
  processor members that `replaceState` does not reset, so an open session
  outlived the restore twice over: the oscillator kept pointing at the working
  table, making the restored selection inaudible and playing a preview
  belonging to the *old* session instead; and the next editor operation called
  `publishEditedWorkingTable()`, which stored the working-table pointer straight
  back over whatever `selectUserWavetable` had just restored.

  The restore now closes the session first, ahead of `replaceState` and ahead
  of the `clearUserWavetableOverride` calls, so the teardown cannot be undone
  by the restore it precedes. With no working table every editor operation
  early-returns, so a UI panel still showing the editor is inert rather than
  destructive until the user re-opens it.

  Unchanged assumption: `setStateInformation` is treated as message-thread, as
  it already was — it mutates `userTableNameA/B` directly.

- **`std::exp2` is out of the per-sample voice loop again (REG-03).** Removing
  WR-07's dead-band guard left four `std::exp2` calls running unconditionally
  for every sample of every voice — roughly 1% of a core at 48 kHz on a full
  pool, paid by every patch whether or not it modulates an LFO rate.

  The guard is not restored. The skip is now **structural and block-constant**:
  `ModulationMatrix::isDestinationRouted()`, computed once in
  `updateFromAPVTS()` from evaluate()'s own skip conditions, hoisted into four
  locals above the sample loop alongside the existing `keytrackMultiplierA/B`.

  This is why it does not reintroduce WR-07. That guard tested the modulator's
  **instantaneous value**, so crossing zero left the last modulated rate latched
  for the rest of the sub-block, notching the rate instead of returning it to
  base. The routing test never reads a modulator value, a destination cannot
  become routed part-way through a block, and an unrouted destination
  accumulates exactly `0.0f` for every sample — for which `setRate (base)` is
  already in force from the block prologue. There is nothing to latch.

- **A Note Expression tuning delta is no longer stranded by a zero-channel
  block (REG-04).** WR-09's early return was placed **above**
  `vst3Extensions.drainAndUpdate()`, so a zero-channel block skipped the drain.
  The drain is bookkeeping, not rendering — it empties a queue the patched JUCE
  wrapper pushes into from the same thread moments earlier and writes the
  per-pitch `PendingTuningTable`, touching no channel. Skipping it stranded
  that block's raw events in `blockEvents`, where the *next* block's drain
  correlated them against the wrong NoteOns: a Dorico tuning delta landing on a
  later note, detuned. `onVst3RawEvent` also drops pushes past its 64-slot
  capacity, so under a dense divisi a skipped drain could lose the deltas
  outright.

  The drain now runs above the return, which still publishes `blockGeneration`
  exactly as before.

### Testing

New gate `tests/wavetable_cow_check.cpp` (`O-Prism-wavetable-cow-check`), 41/41.
It drives the real processor and, for each of the seven mutating operations,
asserts that the edit publishes a *new* table, that the displaced buffer is
byte-identical to a snapshot taken before the call (the CR-01 assertion proper —
in-place mutation is exactly what makes it differ), that the new buffer
nonetheless *differs* from that snapshot so the check cannot pass vacuously, and
that frame count and finiteness are preserved. Osc A is first parked on a
multi-frame factory table by walking the bank for one with ≥ 2 frames: the
default table has a single frame, which silently skips `reverseOrder` and the
global normalize — the two frame-swapping ops.

Negative control: reverting `WavetableEditor.cpp` to its v1.26.1 in-place form
fails 14/14 — the two CR-01 assertions across all seven ops — while the
non-vacuity and shape checks still pass, confirming the gate isolates the race
and not the edit.

A render thread holding a chord through 60 rounds of hammered edits is included
as a smoke test over the retire path under contention, not as a verdict: it does
*not* fail on pre-fix code, because a weak-ordering race does not reproduce on
demand.

CR-02 has no single-threaded observable and the window it closes is an arm64
store-buffer visibility gap that no stress loop reproduces on demand, so it is
verified statically — this must return nothing:

```bash
grep -n "userTablePtr.*memory_order_relaxed\|userPtr.load (std::memory_order_relaxed)" \
  plugins/O-Prism/Source/PluginProcessor.cpp
```

Second new gate `tests/edit_rotation_check.cpp` (`O-Prism-edit-rotation-check`),
28/28, covering the three regressions with a deterministic single-threaded
observable, plus two sections added after a false alarm in the DAW (see below):

- **[A] REG-01, bounded.** 200 sequential edits with `processBlock` never
  called — the frozen-generation case — must leave at most 3 tables held
  (`getHeldTableCount()`: live + shadow + cooling + the retire queue) and cost
  at most 2 shadow allocations (`getShadowAllocationCount()`). Measured: 2 and
  1.

  Deliberately **not** gated on buffer addresses. An earlier draft counted
  distinct published pointers and was unsound: with recycling disabled the
  allocator handed the same freed 20 MiB block straight back, so 200 real
  allocations still read as 2 addresses. The two counters separate the memory
  bound from the allocation bound, which addresses cannot.

- **[B] REG-01, lossless.** The dirty-frame resync is what makes the rotation
  cheap, and a missed frame or a missed mipmap level would silently revert an
  edit two publishes later. 8 distinct frames are edited one publish apart and
  must all survive ([B1]), and all 9 upper mipmap levels must agree with a full
  regeneration from level 0 ([B2]) — a resync that repaired level 0 only passes
  [B1] and still detunes the top two octaves.

- **[C] REG-02.** Open a session, edit, restore a blob captured before editing:
  the session must close, osc A must resolve to the restored table, and a
  further editor operation must publish nothing.

- **[D] REG-03.** The implication the hoist rests on — *not routed ⇒ offset is
  exactly 0* — over 200 randomised 16-slot configurations with every source
  driven to 1.0. 1260 routed destinations observed, so the pass is not vacuous.

Negative controls, each reverting one mechanism and rebuilding:

| Control | Expected | Result |
|---------|----------|--------|
| Cooled buffer freed instead of recycled | [A2] fails | 200 allocations |
| Resync repairs level 0 only | [B2] fails | 9 levels diverged |
| Resync removed | [B1] fails | 4 of 8 frames reverted |
| `stopEditing` removed from the restore | [C] fails | 2 checks |
| Routed scan misses slots 8–15 | [D] fails | 578 violations |
| Full pre-REG-01 shape (publish every edit, retire the displaced, timer-only sweep, no quiescence) | [A1]+[A2] fail | **201 held, 200 allocations** — the predicted pre-fix numbers exactly |

REG-04 has no console observable: `drainAndUpdate` dispatches through a slot
only the VST3 translation unit populates, so in a console build it is a
pass-through. Verified statically — the drain must precede the zero-channel
return, and `blockEntries` must precede both:

```bash
python3 - <<'EOF'
s = open('plugins/O-Prism/Source/PluginProcessor.cpp').read()
b = s.index('void OPrismAudioProcessor::processBlock')
assert s.index('blockEntries.fetch_add', b) \
     < s.index('vst3Extensions.drainAndUpdate();', b) \
     < s.index('if (buffer.getNumChannels() == 0)', b)
EOF
```

Its behavioural half — a zero-channel block, then a normal block still
rendering at pitch — is already gated in `bend-state-check` [D].

- **[E] The edit is AUDIBLE.** [A]-[D] all prove the POINTER moves; none of
  them proves a voice rendering audio reads the new buffer. That gap is how a
  copy-on-write fix regresses — in-place mutation was audible to a held voice
  for free (that *was* the CR-01 race), whereas a swap is audible only if
  `updateWavetableAssignments` repoints the voices. Three edits with real
  blocks rendered in between, each of which must change the rendered output.

  Added after the fix was reported inaudible in a DAW. It was not: the DAW had
  a stale in-memory copy of the plugin and a full restart resolved it. But the
  gate that would have shown this immediately did not exist, so it does now.
  Confirmed in-host with temporary instrumentation: 129 publishes, **zero**
  blocked on the cooling slot, exactly 2 rotating table addresses,
  `userTablePtrA` == `resolveActiveTable(0)` on 129/129, and voice repoints
  tracking publishes 1:1.

- **[F] Repeated edits must not compound in gain.** `setFrameHarmonics`
  rescales the user's 0..1 magnitudes by the frame's own current peak, so 250
  successive edits must leave the level where they found it. Measured 1.0 ->
  0.540 on the first edit, then flat to 250.

Regression: `O-Prism-bend-state-check` (15/15) and `O-Prism-geometry-check`
(166 ok, 0 failed) both still pass. `auval -v aumu OuPr OuDv` and pluginval
strictness 10 both SUCCEED on the installed bundles.

### Still open

WR-01 (free-run LFOs replay the same phase in every MIDI sub-block), the
DSP-quality tier (WR-02, WR-04, WR-05, WR-06, WR-08, IN-09) and the IN-*
cleanup sweep.

~~**New, unrelated to this batch — processor-level mod destinations render
non-finite.**~~ **RETRACTED in v1.27.1 — this was a harness artifact, not a
plugin bug, and the diagnosis recorded here was wrong.** The symptom was real
(those five destinations did render NaN), but it was reachable only from a
gate that never declared its sample rate, and `juce::jlimit` had nothing to do
with it. `getSampleRate()` returns 0 unless `setPlayConfigDetails` is called,
and `processBlock` divides by it in `advanceGlobalLfoPhases`; the resulting
infinity became a sticky NaN in the phase wrap, poisoning the global LFOs that
feed those five destinations and only those five. The "pre-existing on
`018ca3ef`" observation was correct and consistent — the harness omission
predates that commit too. See the v1.27.1 entry for the measurement, the fix
and the `O-Prism-fx-mod-nan-check` gate that now covers all 25 destinations.

## [1.26.1] - 2026-09-23

**Code-review batch 1: contained correctness.** Resolves CR-03, WR-03, WR-07 and
WR-09 from `CODE_REVIEW.md` (v1.26.0, 22 findings), plus one unnumbered bend bug
found while fixing CR-03 — `startNote` discarded `currentPitchWheelPosition`.
PATCH: no parameter ID, range, type or state-format change, and no preset
migration. The remaining findings — the wavetable publish/mutation races
(CR-01, CR-02), the sub-block LFO (WR-01) and the DSP-quality tier — are
untouched and still open.

### Fixed

- **A released note no longer re-strikes detuned (CR-03).** `pitchWheelMoved`
  wrote the wheel into `TuningEngine::notePitchBends[note]`, but nothing ever
  cleared it: `clearPitchBend` and `clearAllPitchBends` were fully implemented
  with zero callers. JUCE only delivers wheel messages to voices whose
  `isPlayingChannel()` is true, so once a note was released its entry froze at
  the last bend it saw. `startNote` reads `getFrequency(note)`, so playing C4
  after bending and releasing C4 sounded up to a full pitch-bend range sharp
  (default 2 semitones, up to 48) with the wheel visibly centred — and each note
  carried its own stale offset, so a passage could return in several wrong
  tunings at once. The Tuning tab's held-note readout showed the same wrong Hz.

  The bend is now released at the two points a note actually ends — the
  immediate branch of `PrismVoice::stopNote` and the tail-off completion in
  `renderNextBlock` — via a new `PrismVoice::releaseNotePitchBend()`, and
  `clearAllPitchBends()` runs on All Notes Off / All Sound Off.

  *Not* at note-off itself, which is where the obvious fix goes and where it
  breaks: `Synthesiser::noteOn` tail-offs the existing voice for a re-struck
  note *before* the replacement voice runs `startNote`, so clearing on note-off
  would strip the bend from a note being re-struck under a held wheel. The
  helper additionally skips any note `noteStates` still reports as down, which
  covers the same collision when the outgoing tail outlives the re-strike. The
  release tail itself is unaffected either way — the render path runs on the
  cached `currentFrequency`, and `getFrequency` is only read at `startNote` and
  `pitchWheelMoved`.

- **A note struck under a held wheel now plays bent.** `PrismVoice::startNote`
  took `currentPitchWheelPosition` and discarded it — the parameter was
  commented out in the signature. `TuningEngine`'s bend table is keyed per
  note and JUCE only delivers `pitchWheelMoved` to voices that are already
  sounding, so a note whose entry was `NO_BEND` read its unbent frequency and
  stayed there until the wheel next moved. Holding the wheel at +2 semitones
  and playing C4 sounded 261.626 Hz instead of 293.661 Hz.

  This is the mirror image of CR-03 and the same edit closes both directions:
  `startNote` now seeds the note's entry from `currentPitchWheelPosition` with
  the same normalisation `pitchWheelMoved` uses, before it reads
  `getFrequency`. It is inert when the wheel is centred — the seed is `0.0f`
  and `applyPitchBend(f, 0.0f)` is `f * pow(2, 0.0)`, exactly `f` — so hosts
  that never send a wheel are bit-identical.

  The seed also retires CR-03's one residual. `releaseNotePitchBend` skips any
  note `noteStates` still reports as down, so a *held* note whose voice is
  stolen never reaches either clear site and strands its entry for the life of
  the instance. That entry is now overwritten at the next strike rather than
  inherited, which makes the residual unobservable without reintroducing the
  re-strike collision that the skip exists to avoid.

- **A restored session no longer inherits the previous session's user wavetable
  (WR-03).** `setStateInformation` only *applied* an override, under
  `if (name.isNotEmpty())`, with no `else` and no unconditional clear.
  `userTableNameA/B` and `userTablePtrA/B` are processor members that survive
  the state swap, and `resolveActiveTable` gives the user pointer priority over
  the factory index unconditionally. Loading session A (Osc A → user table
  "Alpha") then session B (Osc A → factory "Vowel Morph") in the same instance
  played "Alpha"; the UI reads the same resolver, so it agreed with the wrong
  answer, and only deleting the table from disk or reselecting by hand
  recovered. Both overrides are now cleared unconditionally before the restore,
  which also covers legacy states carrying no `userWavetables` child.

- **LFO-rate modulation no longer sticks inside its dead band (WR-07).** The
  per-sample rate update was guarded by `if (std::abs (offset) > 0.0001f)`,
  and the base rate is only applied once per sub-block. Once the modulator
  entered the dead band the LFO kept the *last modulated* rate for the rest of
  the sub-block instead of returning to base, so a slow modulator crossing zero
  left a short rate notch at every zero crossing. The guard is gone and
  `setRate` (one divide) is called unconditionally for all four LFOs.

  *Superseded by REG-03 in v1.27.0*, which keeps the fix — no value-based dead
  band — but skips the four `std::exp2` for LFO-rate destinations no slot is
  routed to, a block-constant test that cannot latch.

- **Zero-channel blocks no longer dereference a null pointer (WR-09).** The
  mono branch of the width/volume stage called `buffer.getSample (0, …)` /
  `setSample (0, …)` unguarded and `PrismVoice::renderNextBlock` called
  `outputBuffer.getWritePointer (0)` with no check, so a zero-channel block —
  which some hosts pass while probing and which pluginval exercises — crashed.
  `processBlock` now returns early on `getNumChannels() == 0`, which is the
  single chokepoint covering both sites. The early return still publishes
  `blockGeneration`, since the block genuinely read no wavetables and the
  retired-table reaper waits on that counter.

### Notes

- Tested: `auval -v aumu OuPr OuDv` (dev branding; release builds are
  `aumu OuPr OuAu`) and pluginval strictness 10.
- Not covered by an automated gate: the bend paths (CR-03's release/re-strike,
  the `startNote` seed, the stolen-held-note residual) and WR-03's two-session
  restore are all host-interaction sequences — they need a wheel held across a
  note-on, or two `setStateInformation` calls into one instance. Verified by
  reasoning against the JUCE `Synthesiser` call order (documented above) and by
  DAW check. The seed's centred-wheel no-op is exact by construction
  (`pow(2, 0.0) == 1.0`), not measured.

## [1.26.0] - 2026-09-08

**UI restructure: cards, tab grids, custom selects.** The Synth, Effects and
Wavetable tabs are rebuilt on a 12-column card grid inside the existing
cream/serif/sage system; the Tuning tab moves from four absolutely positioned
children to a 3-column grid. MINOR: markup and CSS only. Every element id,
`data-knob`, `data-i18n` key, JS binding and the en/fr/zh-Hans tables are
byte-identical to v1.25.0 (asserted by the splice script as a multiset diff);
no parameter, DSP or state-format change.

### Changed

- **Synth tab fits the 1200x800 frame with no scroll.** v1.25.0 stacked nine
  sections to ~700 px in a 650 px content area and clipped the LFO row below
  the fold. Now five card rows: Osc A / Osc B full width; Sub Osc | Noise |
  Performance; Filters (A | routing | B in one card) | Amp Env; Filter Env |
  LFO 1-4. Measured `scrollHeight === clientHeight` in en, fr and zh-Hans,
  default and all-LFOs-synced. The budget is held by `.card` padding
  (5/10/5), a 4 px title margin and `.card .knob-container { margin: 0 2px }`;
  the CSS comment records the arithmetic.
- **Primary knob size.** `.knob-container.primary` renders the knob a card is
  about at 64 px (Osc Position/Level, Cutoff, every effect Mix) against the
  52 px default. SVG is viewBox-scaled so the vine dasharray is unchanged.
- **Effects tab: five cards in DSP chain order** — Distortion | Chorus |
  Delay on the first row, Reverb | 3-Band EQ on the second, the order
  `processBlock` runs them (it listed Delay first before). 60 px knobs, 72 px
  Mix, pedal-sized padding. The bypass button is a pill with a lit dot at the
  right end of the title row; a bypassed card dims as a whole and its border
  goes dashed. `bindBypassToggle()` is unchanged — it still toggles
  `bypassed` on the section and `off` on the button.
- **Wavetable tab: three rows.** Osc A/B is a column beside the frame strip;
  the strip is now only as wide as its frames (`drawFrameStrip()` sizes the
  canvas to `numFrames * 54` instead of stretching to the row, and the
  container caps at 60% and scrolls for 32-frame Geometry tables); the
  waveform preview moved up from a 180x470 column beside the harmonic editor
  to the wide 80 px box the rest of that row offers. The harmonic editor is a
  card whose title row is the Harmonics bin toolbar and owns the full width.
  The ops bar groups Normalize/Normalize Global and Fade/Reverse/Reverse
  Order/Smooth into trays, Save is pushed right in sage, undo/redo last.
  The v1.21.0 per-button width pins are untouched and still hold.
- **Tuning tab: CSS grid** `130px | 1fr | 210px`, two rows (mode toggle,
  viz). `.viz-container` is `position: relative` so the held-notes bar keeps
  its containing block. Retires `BUG-tuning-tab-cutoff.md` (v0.10.0), which
  recorded the all-absolute layout collapsing in the plugin WebView and
  suggested this grid as the fix; the file is removed.
- **Custom-styled selects.** All 29 `<select>` elements drop the UA widget
  (`appearance: none`) for the page's own chevron, an input-well fill and a
  hover border. The element stays a `<select>`: option lists, ids and the
  comboBox attachments are untouched. The settings popover gets a tan
  chevron on its dark plate.
- `select-glideMode` is 64 px wide (was 60): the "Glide Mode" caption is
  61.48 px and "Mode porta" 63.28, so once the UA arrow went the
  shrink-wrapping group took the caption's width and the Glide knob moved
  1.8 px in French. A caption pin at the English box wrapped the French onto
  two lines instead; sizing the select past every caption pins nothing.
- LFO card title row has 8 px bottom margin (cards default to 4): the rate
  knob's SVG is rotated -135° and its bounding box reaches 10.77 px above the
  knob, so the wider French "Libre" button intersected it (check-ui-labels
  [8b]). Effect card title rows get 12 px for the same reason under the 72 px
  Mix knob.

### Removed

- `.inline-sections`, `.inline-section`, `.section` rules and the
  `.wt-op-separator` elements — superseded by cards and trays.
- `plugins/O-Prism/BUG-tuning-tab-cutoff.md` — see Tuning above.

### Verification

- `check-ui-labels --plugin O-Prism`: ALL CHECKS PASSED, 23 states + default,
  en/fr/zh-Hans, at the parsed 1200x800 frame. Two rounds of real findings
  fixed on the way (the Glide Mode caption and the LFO header clearance
  above); the third run is clean.
- `check-i18n --plugin O-Prism`: ALL CHECKS PASS (canon block untouched).
- Headless render of all five tabs plus synced-LFO, all-bypassed and
  held-notes states in three languages: no tab overflows its content area,
  no page errors.
- Release build via `scripts/build-and-install.sh O-Prism` (VST3 + AU),
  AU cache cleared, installed. See NOTES.md for the DAW check.

## [1.25.0] - 2026-09-08

**Geometry wavetable bank.** Eight factory wavetables baked offline from the
3D-geometry research prototype — sliced meshes and orbits through signed
distance fields — appended as a sixth category at indices 28–35. MINOR: factory
content is added and the two table parameters widen; no DSP path, parameter ID
or state format changes. The O-Strata critique of 2026-09-08 decided these tables
belong here rather than in a separate plugin.

### Added

- **Eight "Geometry" tables, 32 frames each** (`Source/dsp/GeometryTablesData.h`,
  generated): Star Tilt (twisted five-point star, XY projection, tilt and slice
  height swept together), Star Points (sharper star, Y projection, tilt about Y),
  Blob Orbit (orbit through the distance field of an fBm-displaced sphere),
  Knot Torus, Knot Box, Gyroid Orbit, Noise Knot (orbits through torus, box,
  gyroid and fBm fields), Terrain Rings (growing ellipse over a sine-sum
  terrain). Embedded as plain `constexpr int16_t` arrays — no
  `juce_add_binary_data`, so no hyphen stripping and no namespace collision.
- **Baker with gates** (`scripts/geometry-wavetables/bake_geometry_tables.py`):
  imports the committed research prototype rather than copying its maths; adds
  the box and gyroid fields, mesh tilt, orbit offset and the off-centre terrain
  ellipse. Conditioning mirrors the importer and the O-Strata DSP-04/05 contract:
  per-frame DC removal, frame 0 anchored to its steepest rising zero crossing,
  chained FFT cross-correlation alignment with polarity test, then ONE global peak
  across all frames — never per frame. Four gates, exit non-zero on any failure:
  harmonic 1 strongest or within 6 dB in ≥ 95 % of frames; end-to-end travel RMS
  ≥ 0.3 or centroid ratio ≥ 2; adjacent-frame RMS ≤ 0.05; finite with int16 peak
  exactly 32767. `manifest.json` records a SHA-256 per table; `--verify` re-bakes
  and proves the committed header byte-identical.
- **Geometry-check harness** (`tests/geometry_check.cpp`, target
  `O-Prism-geometry-check` under `OUARICON_BUILD_TESTS`): drives the real
  processor and checks the catalogue, the embed round-trip against the manifest
  SHA-256, a rendered C4 on every Geometry table at 261.63 Hz ± 1 cent with
  harmonic 1 within 6 dB, the preset migration below (with a negative control),
  and that every factory preset loads with its authored tables. 0 failures.
  `scripts/param-dump/ParamDump.cmake` gained `ouaricon_add_processor_console()`
  so this second driver reuses the derived-identity console rather than copying it.
- **Preset migration hook** ported into the vendored `OuariconPresetManager.h`
  from preset-manager v1.0.6 — `setMigrationCallback()`, invoked before the
  reset/apply passes. Preset JSON now stamps the real plugin version instead of
  the constant `"1.0.0"` it wrote before.

### Changed

- **`oscATable` / `oscBTable` range 0–27 → 0–35.** Presets store the NORMALISED
  value, so a table saved under 1.24.0 or earlier would otherwise re-decode to a
  different table (Vowel Morph at 12/27 lands on index 16). The migration hook
  re-encodes both parameters for any preset whose version is below 1.25.0 —
  which includes every preset written before this release, since they all say
  `"1.0.0"` or carry no version. DAW sessions are unaffected: APVTS state holds
  the denormalised index. **Not migratable:** a VST3/AU automation lane on the
  table parameter recorded before 1.25.0 now points 27/35 of the way along the
  new range; re-record it.
- **Factory presets regenerate** at the version bump (existing sentinel) and are
  written from `WT_` indices, so all 192 land on their authored tables — verified
  for every preset by the harness, not spot-checked.
- **Both oscillator dropdowns** gain a "Geometry" group in index order;
  `WavetableSelector.factoryCount` 28 → 36. The hover-help for both table
  parameters now says 36 tables in six groups, in all three languages; the i18n
  exemption list of C++-owned table names carries the eight new names.
- `getTableInfoList()` builds the Geometry rows from the baked header's table
  of names, so the C++ side has one source of truth; the HTML dropdowns and the
  i18n exemption list remain hand mirrors, extended in the same commit.

### Notes from the bake

- The research default — a (2,3) torus-knot orbit — fails the pitch gate at
  every offset tried: p = 2 folds the period, so harmonics 2 and 3 carry the
  energy and the table plays a fifth or a twelfth up. Every orbit table rides a
  (1,q) path with an asymmetric offset instead; that is what puts harmonic 1 on
  top. Centred orbits and centred terrain ellipses play an octave up.
- "Star Hollow" (centroid-distance readout, h5 dominant by construction) and
  "Blob" (XY slices of a blob are near-circles, so every frame is a sine) could
  not pass the gates as briefed and were replaced by Star Points and Blob Orbit.
- Gate results per table (h1 within 6 dB / end-to-end RMS / adjacent max):
  Star Tilt 100 % / 0.47 / 0.032 · Star Points 100 % / 0.33 / 0.018 ·
  Blob Orbit 100 % / 0.46 / 0.030 · Knot Torus 100 % / 0.60 / 0.036 ·
  Knot Box 100 % / 0.27 (centroid ×2.7) / 0.018 · Gyroid Orbit 100 % / 0.72 / 0.043 ·
  Noise Knot 100 % / 0.40 / 0.036 · Terrain Rings 100 % / 0.53 / 0.045.

## [1.24.0] - 2026-09-04

**Simplified Chinese.** Every caption, section heading, tab, hover-help body and
accessible name renders in 简体中文 alongside English and French. MINOR: a
language is added; no parameter, range, type or state format changed.

Wave 4a of the suite-wide zh-Hans rollout, and the largest table in that wave —
267 entries, 375 rows, 23 UI states.

### Added

- **`zh-Hans` on all 267 entries** — 159 labels and 108 hover-help entries.
  150 of the name strings take their rendering from
  `scripts/i18n-zh-glossary.js`, which lint rule Z5 enforces; the other 117 are
  authored, nearly all as compounds of roots the glossary does settle
  (振荡器 A 截止, 滤波器 B 共振), so the page reads as one vocabulary.
- **The endonym `简体中文`** in the language selector, as numeric character
  references.
- **A third branch in the language codec** (`PluginProcessor.h`), pure ASCII.
  **No Han character exists anywhere under `Source/`.**

### Changed

- **`Division` and `Divisions` no longer collide.** Both root on 分割, and this
  page carries both: the LFO and delay tempo-sync note value, and the count of
  equal divisions of the period in the scale generator. Nothing automated can
  see this — 分割 is exactly what the glossary asks on both keys, so Z5, F1 and
  `check-ui-labels` are all silent. **Both** sides are qualified, never one:
  节拍分割 and 等分数, each carrying a `termNote`. 等分数 is the rendering
  Stage 3 settled on O-MicrotonalSampler's identical control, and it now reads
  as one vocabulary with 等分 and 等分八度 beside it in the same panel.
- **The CJK font tail on 18 measured stacks** across `index.html` and
  `css/wavetable-editor.css`, plus one bare-Arial UA default that carries a
  visible caption and takes the tail with Arial kept first. Stacks that render
  no Han — the gear and preset glyphs, the preset names, the numeric readouts —
  are deliberately untouched.
- **Geometry pinned for Chinese without moving English or French.** 33
  `check-ui-labels` failures to zero across all 23 states, in four distinct
  shapes: line-height inheritance (64 of 76 node shapes); the subtitle
  *shrinking* 109 px and dragging the preset browser sideways as the third of
  four `space-between` children; the auto-sized rotation table, where a Han
  run's minimum width is one character and 模式 was squeezed *narrower* than the
  "Mode" it replaced; and Latin display conventions applied to Han — letter
  spacing on a footer caption and button padding sized for "Osc A" — both
  corrected under `html[lang="zh-Hans"]`, which the English and French arms
  cannot see. Every ratio is the element's own measured English line box over
  its own font size.
- **`tests/ui_tip_render_check.js` derives its language list** from the table's
  own `LANGUAGES` export and asserts that a non-English pass *differs* from
  English rather than that it *grows*. Measured here, French grows a tip to
  139.3 px and Chinese shrinks it to 108.5 against English's 123.9, so the old
  assertion would have hard-failed on Chinese. It aborts on a list it cannot
  read rather than looping zero times and printing a pass.

### Fixed

- **Two hover-help bodies stated things that were false**, in English and in
  French both, and both are removed rather than extended. `tip.language`
  enumerated the available languages twice — in its prose and again in its range
  clause — and went stale the moment a third arrived. `tip.gear` said the
  settings panel "holds one control, the interface language"; v1.23.0 added the
  hover-help switch beside it, so that claim shipped false for four versions.
  No gate can see either: both sentences stay grammatical and both tooltips
  render.
- **Seventeen Chinese bodies named the wrong kind of button.** A word that is an
  `AudioParameterChoice` option string stays English in every language, because
  it is what the button says; a word that is a localized caption must be in
  Chinese, or the body sends a reader looking for a control that is not on the
  page. `Serial` and `Parallel` had been translated and are restored; the LFO
  sync, free-run and effect bypass captions had been left in English and now
  read 自由 / 同步 / 重触发 / 自由运行 / 开 / 关, matching the buttons.
- **Five range clauses now name the unit the readout prints** — ` st` and ` ct`
  rather than 半音 and 音分, so the tooltip and the knob agree.

### Review status

Every Chinese string is at **`reviewed: 'bt'`** — drafted, then read back through
an INDEPENDENT reverse pass, triple by triple, all 375 rows, twice.

- forward: `claude-opus-5 forward draft + round-1 corrections, quick-260904-qrc
  Task 2, 2026-09-04`
- reverse round 1: `claude-sonnet-4-5 reverse pass, four fresh non-interactive
  sessions, no tools, cwd outside the repo, 2026-09-04`
- reverse round 2: `claude-opus-5 reverse pass, four SECOND fresh sessions,
  fresh salt, no tools, cwd outside the repo, 2026-09-04`

The English was withheld from both batches and the row ids were blinded with a
per-batch salt; round 2 shares zero ids with round 1 and returned no re-authors.

**The native-reader level stays OPEN, and that is disclosed rather than hidden.**
This project has no native Chinese reader.

One rendering is recorded as a concern rather than changed: `label.genRank2`
ships 二阶音律, the glossary's settled root, which back-translates as
"second-order temperament". In regular-temperament theory a rank is the number
of independent generators — 秩 in Chinese mathematics, not 阶. Stage 3 hit this
on O-MicrotonalSampler and reverted the same change for the same reason: there
is no page collision here and no native reader to adjudicate it, so overriding a
settled glossary root on one executor's judgement is exactly what the glossary
exists to prevent.

## [1.23.1] - 2026-09-03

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
- **§5 fold-in.** `tip.language` rendered this same concept as *aide
  contextuelle*, split across a `+` continuation so that no single-line grep
  reached it: `'… et toute l’aide ' + 'contextuelle de cette page …'`. It now
  reads `'… et toutes les ' + 'infobulles de cette page …'`. It was found by
  splicing concat boundaries out before matching — a line-oriented sweep would
  have shipped a third French name for the surface in the one plugin whose
  width comment is about exactly that caption.
- **The `.settings-popover` width justification comment re-measured, and THE
  PIN STAYS.** `Infobulles` renders **68.98 px** — narrower than the caption it
  replaces, but still 9.21 px past the 59.77 px LANGUAGE box the retired
  per-caption pin was set against, and 1.55 px under English `Hover help`
  (70.53). The comment's example changed; its rule did not. The pin exists so
  this `right: 0` panel's rect cannot move with language in EITHER direction —
  assertion 7 reports any language-driven resize as a failure whichever way it
  goes — and a caption that happens to fit today is not a reason to retire it.
  That is the same reasoning that retired the per-caption pin in the first
  place.


## [1.23.0] - 2026-09-03

A switch for the hover help, and the settings popover becomes two rows to hold it.

### Added

- **A hover-help switch in the settings popover.** `#tips-toggle`, a second
  `.settings-row` under the language selector, on the newer `#tips-toggle` /
  `label.hoverHelp` convention rather than the older `#help-toggle` spelling. It
  gates the tooltip renderer's own show path — a delegated renderer has no
  bindings to unbind — and persists under the localStorage key `oprism.tipsEnabled`.
- **`data-tip-always` on `#gear-btn` and on `#tips-toggle`, and on nothing
  else.** Those two controls are the ones that REACH and RESTORE the help layer,
  so they keep explaining themselves while it is off. `#lang-select`
  deliberately does not carry it: it is only reachable through the gear, which
  already explained itself on the way in.
- **Five i18n keys, four of them settled roots copied rather than authored.**
  `label.hoverHelp`, `ui.on`, `ui.off` and `aria.helpToggle` take the French
  glossary roots verbatim from `scripts/i18n-fr-glossary.js` — *Aide au survol /
  Marche / Arrêt / Activer ou désactiver l'aide au survol*. The fifth,
  `tip.tipsToggle`, is the tooltip's own title and body.

### Changed — the popover is now a COLUMN, and the pin moved with it

- Until this version the popover was a **single flat flex row**: the caption and
  the `<select>` were direct children and there was no `.settings-row` wrapper
  anywhere on the page. A second control could have been appended flat, making
  one four-item row, but that puts both captions on the same baseline and makes
  the panel's width the sum of two captions that change length independently
  with the language. It is a two-row `flex-direction: column` now, with a
  `.settings-row` wrapper that this page did not previously have.
- **The `width: 59.77px` pin on `.settings-label` is GONE, replaced by a hard
  `width: 168px` on `.settings-popover`.** Both existed for the same reason —
  the panel is `right: 0`, so anything that changes its width moves its LEFT
  edge — but a caption pin only covers the captions it was measured against.
  MEASURED: the French *AIDE AU SURVOL* renders at **92.45 px**, half again the
  59.77 px English *LANGUAGE* box the pin was set to; under the old pin it would
  have overflowed silently. The panel pin makes the rectangle language-invariant
  by construction and lets every caption inside it size itself honestly —
  English *HOVER HELP* 70.53 px, French *LANGUE* 44.80 px, all inside 168 px.

### Measured

- The panel occupies **y 32..92, 168 x 60 px — byte-identical in English and
  French** — inside a 1200 x 800 frame. The switch face grows 42.00 -> 43.61 px
  for *Marche*, leftward into the panel's own slack. `check-ui-labels` [7]
  reports **0 non-label elements displaced** and the visible element set
  identical in both languages.

### Also driven

- `tests/ui_tip_render_check.js` now counts **three** chrome tips (108 bindings,
  not 107) and drives `#tips-toggle` through the popover-open state its sibling
  `#lang-select` already used — an anchor inside a `display: none` panel measures
  0 x 0 and would have been reported unhoverable.

### Decided

- **Default is ON.** v1.22.1 showed hover help unconditionally, so ON is the
  setting that leaves an existing user's plugin behaving exactly as it did.

## [1.22.1] - 2026-08-31

French copy revised. Stage N of the repo-wide i18n rollout.

### Changed
- **148 French rows revised across 125 of the 262 entries**, against the suite glossary (`scripts/i18n-fr-glossary.js`) and its lint. 43 terminology, 91 typography, 10 caption cross-references (2 of which also carried a gender/agreement fix) and 4 restored meanings. The most visible: **Chute → Déclin**, **Tenue → Maint.**, **Relâche → Relâch.**, **Réaction → Réinj.**, **Réverbe → Réverbération** in seven reverb tips, **Dosage → Mix** in four, **Ampl. PB → Plage PB**, **ÉG 3 bandes → EQ 3 bandes**, **Enveloppe ampli → Enveloppe d'amplitude**, **Touches → Touches réelles**, and no-break spaces before every `%`, `:`, `;` and unit (161 of them).
- **`<html lang>` now follows the language selector** (canon change, all plugins), so assistive technology reads the page in the language it is displayed in.
- Two French bodies had lost a clause the English carries, and got it back: the mod-matrix line now says the 16 slots are *disponibles*, and the empty wavetable manager says *pour l'instant*. One named the wrong thing — a pan was described with *étaler*, the verb of Étalement — and one called the product a *greffon*; the suite settled on *ce plugin*, masculine.

### Not fixed — reported instead
- **Five captions cannot carry their settled French at this frame**, each measured NOWRAP with the caption's own font at 1200×800 and re-run through `check-ui-labels`: `Portamento` is 71.52 px in a 52.00 px `.knob-container` (7 elements move) and `Mode de portamento` 114.13 px in a 66.00 px `.dropdown-group` (9 move), so **Glissé / Mode glissé stay**; `Général` is 46.61 px against a 44.01 px `.footer-param` and shifts the footer 2.6 px in all thirteen gate states, so **Maître stays**; `Fréq. méd.` widens `#knob-eqMidFreq` by 8.3 px, so **Fq. méd stays**; and `Amort.` at 40.20 px fits the container but crosses the ROTATED svg box of two neighbouring knobs (assertion [8b], painted rects), so **Amor. stays**. The glossary lists no abbreviation for `glide` or for `master` — that is the gap, and it is reported rather than invented around.
- **`Écart` keeps `Span`** under a `termNote`: the glossary's own carve-out is "Écart total stays for span", this page spends `Désacc.` on detune and `Larg.` on spread, and the sibling caption is `Écart total`.
- **`tip.language` keeps one decimal point and one missing number–unit space.** It QUOTES the readouts `375ms` and `1.2kHz`, in a sentence whose whole point is that a readout does not follow French convention (D-03 exempts the readout node). The lint reads them as T2 and T7; a typography code is not `termNote`-able.

## [1.22.0] - 2026-08-31

### Added
- **Hover-help, in both languages.** 107 tooltips — 105 parameter tips and 2 chrome tips — each with a title and a two-or-three-sentence body ending in the control's range and unit. Every French string is machine-drafted and flagged `reviewed: false`; no native speaker has read any of it. The page's 262 unreviewed entries are now the largest single block in the repo's native-speaker worklist.
- **A tooltip renderer, because the canon does not paint anything.** `applyI18n()` writes `data-tip-title` and `data-tip` ATTRIBUTES onto the anchors named in `TIP_BINDINGS` and stops there; the surface that reads them is per-plugin page code, and v1.21.0 had none — no `#tooltip` node, no `.tooltip` rule, no hover handler. Authoring 107 bodies without it would have shipped 107 invisible strings past three green gates: `check-i18n` counts table rows statically, `check-ui-labels` has no tooltip awareness at all, and `boot-all-uis` counts `aria-label` and `title` and never `data-tip`. `setupTooltips()` is delegated on `document`, flips then clamps on all four edges at an 8 px margin, builds its content with `createElement` + `textContent` and never `innerHTML`, latches the focus arm to the keyboard, and guards against a mid-drag neighbour opening its own tip. It is called after `initI18n()` inside the same `try/catch`.
- **`tests/ui_tip_render_check.js` — the first runnable gate this plugin has ever had.** `tests/` previously held `i18n-states.json` and `ui-stub/generic-overrides.json`: data, both of them. 2180 assertions at the shipping 1200×800 frame, in `en` → `fr` → `en`, driving all five tabs and the four sync-gated dropdowns through the page's own clicks.

### Changed
- **All 173 parameter units were recovered from the page's own formatters.** O-Prism is the only plugin in the suite whose parameter dump carries an empty `label` column for **every** parameter — 0 %, against O-Bells' 69 % — so there was no unit to inherit and inventing one is forbidden. Each of the 21 formatters is cited by `index.html` line in `js/i18n.js`.
- Two readout quirks are stated in the copy rather than rounded away: `delayFeedback` tops out at **95 %** and not 100, and `lfoNRate`'s one-decimal readout renders the bottom of its 0.01–20 Hz range as **`0.0 Hz`**.
- The five bypass buttons read the **inverse** of their parameter — the face is `ON` while the effect is running, but the parameter is named `<fx>Bypass` and its host text is `Off`/`On`, so the automation lane's `On` is the button's `OFF`. Each of the five tips says so. A tip that hid it would be a tip that lies.

### Not fixed — reported instead
- **64 of the 173 parameters cannot be reached by `TIP_BINDINGS` at all.** `#mod-matrix-rows` is empty in the static markup (`index.html:1599`); an `async` IIFE at `:2989` awaits `getModSourceNames()`/`getModDestNames()` and only then builds 16 rows with `const prefix = 'modSlot' + i`. Because of the `await`, all 64 anchors are absent from the DOM when `applyI18n()` runs, so a binding for any of them resolves to null and warns. Measurable statically: **0 of the 64 `modSlot*` IDs appear as a whole string literal anywhere in the served root.** The page's own injected-subtree hook, `localizeSubtree()` (`:1905`), does **not** solve it — it loops `applyLabel` over `[data-i18n]` and `applyI18nAttributes` over aria/placeholder/alt, writes no tip attributes, and the mod-matrix builder never calls it. Extending it is a canon-shaped change and needs a decision, not a one-plugin workaround.
- **`tonic` is in the same class.** It HAS a control — the `.tonic-selector` arrows — but that markup is injected by `updateIntervalListUI()` (`:3918`) after `await getTonicNote()`, from an IIFE that starts on `setTimeout(tryInit, 300)`.
- **Three parameters have no control at all.** `tuningPreset` — the page takes a slider state for it (`:3017`) only to LISTEN; the library loads a tuning through the `loadEmbeddedTuning` native fn and `PluginEditor.cpp:167` forces the parameter to Custom on a hand edit. `stereoWidth` and `velocityCurve` — zero occurrences anywhere in the served root, both live DSP (`PluginProcessor.cpp:889-902`, `PrismVoice.cpp:131`), both set by factory presets. A DAW can automate a stereo width and a velocity response the user cannot see. **No control was added to satisfy a count.**
- **Two dead `bindKnob()` calls.** `bindKnob('masterTune', …)` at `index.html:2721` and `bindKnob('octaveStretch', …)` at `:2722` look for `#knob-masterTune` and `#knob-octaveStretch`, neither of which exists, and return at the first guard. Both parameters have working bespoke controls elsewhere (`#ref-pitch-knob` at `:4038`, `#octave-stretch` at `:4110`), so nothing is broken — but `octStretchFmt`'s three-decimal formatter is passed to a call that never runs, while the readout the user actually sees prints two decimals from a different line. Harmless today, and a trap for whoever next edits either. Left alone: deleting a call is a behaviour change this dispatch has no mandate for.

### Fixed
- Nothing. No pre-existing defect was exposed by authoring this copy, which makes O-Prism the exception in a stage that has now found five.

## [1.21.0] - 2026-08-30

### Added
- **The page speaks French.** A gear in the header opens a settings popover with a language selector; the choice rides the APVTS state tree as a non-parameter property, so it is remembered with the session and never appears in a DAW automation lane. 155 label keys, every French string machine-drafted and flagged `reviewed: false` — no native speaker has read any of it yet. Canon v2 (`scripts/i18n-canon.js`), the same runtime block all 43 plugins now carry.
- `Source/ui/public/js/i18n.js` — the table. Embedded in `juce_add_binary_data` **and** served from a `getResource()` branch, both halves verified independently: a file that is one but not the other is a 404 that presents as a missing panel and nothing else.
- `tests/i18n-states.json` — 23 UI states for `scripts/check-ui-labels.js`, so the four non-default tabs, the six viz modes, the four dialogs, the preset menu and the settings popover are all measured in both languages instead of certified by never being rendered.

### Changed
- **The 64 knob captions are keyed on their static container, not on the generated span.** `expandKnobMarkup()` builds each knob's caption from `data-label`, a text node that exists in no static parse — `i18n-extract` does not scan `data-label`, `check-i18n` assertion 10 reads index.html's static parse, assertion 12 finds no English literal because the caption half of the concatenation is a variable, and `check-ui-labels` only collects `[data-i18n]`. All 64 could have shipped in English with ALL CHECKS PASS on both gates. The key is now declared on the `div.knob-container` and MOVED onto the generated `.knob-label`, with `removeAttribute('data-i18n')` on the container — without which the language sweep writes `textContent` on the container and deletes the entire expanded knob, svg and readout included, on the first switch.
- **The four LFO section headers were split.** Each held a text node beside two buttons; writing `textContent` on the header would have deleted the buttons, so the caption moved into its own `<span>` (contract §5).
- **Six visible strings changed in ENGLISH too**, all recorded here because they are user-visible:
  - `Intervals (12 notes)` → `Intervals (12)`. French pluralizes zero as singular where English does not, and the existing English already read `Intervals (1 notes)` on a one-degree scale. The count sits in a panel captioned "Intervals" and needs no noun (contract §6).
  - The eight native `title=` attributes are gone (contract §4). Six carried real prose and moved verbatim to `data-i18n-aria`: Previous/Next/Save Preset, Click to browse presets, Undo (Ctrl+Z), Redo (Ctrl+Shift+Z).
  - The two remaining ones were `title="${interval.toFixed(1)}¢"` inside the interval-matrix and modal-rotation templates. **Deleted, not localized.** They carried a pure numeric readout — cents to one decimal, beside a cell already showing the rounded integer — so there is no prose to move to `data-i18n-aria`, and inventing some is Stage M's job. This does remove a value a user could previously read on hover. It also removes a great deal more than the markup suggested: the page rendered **six** native titles at load and **248** once the Matrix and Rotation views had been opened, and every gate in the repo saw only the six.

### Fixed
- Nothing. No pre-existing English defect was exposed by keying this page — the first plugin in seven batches of this rollout where that is true.

### Technical Notes
- **Geometry: zero non-label elements move between English and French**, at a fixed 1200x800 frame, across all 23 states, measured at 180 ms and 1.7 s. The page is pixel-identical at the two settle times in both languages, so no CSS transition is in flight behind the numbers.
- **Nine geometry pins ship, each pinned to a MEASURED English box and each reverted alone to confirm it re-breaks the gate**: `.settings-label` (1 failure), `.hn-label` (7), `.tonic-label` (13), `#lbl-filt-routing` (2), `.hn-span` (7), the `delayFeedback` knob column (2), the two `WarpAmt` knob columns (2), `.wt-label` (6) and the seven `#wt-op-*` buttons (6). A tenth, on `.subtitle`, was measured as DECORATION — removed, with the constraint recorded on `label.subtitle` instead.
- **`.hn-span` is the only French-sized pin on the page**, and it moves one `.hn-cents` readout 1.53 px in English. There is no French word for "Span" at the English width.
- **The knob columns cap a caption at 38.45 px, and the cause is a bounding box rather than a design.** `.knob-visual svg` carries `transform: rotate(-135deg)`, so its `getBoundingClientRect` is the axis-aligned box of the ROTATED square — 73.5 px for a 52 px knob — reaching 10.75 px past the visual on every side. Six French captions crossed that line and were shortened for it: `Niv.`, `Larg.`, `Chute`, `Vit.`, `Amor.`, `Méd.`. `Gross.` was shortened for a tighter variant of the same rule (49.8 px, set by the neighbour's rotated `circle`). None of these are preferred vocabulary; a reviewer should read them as layout constraints.
- **The seven wavetable ops-bar buttons are width-pinned to their English boxes** so the row's three separators and its undo/redo pair hold still, and each French caption is the longest form that fits its own button. `Enregistrer` is 60.72 px in a 24.50 px box, which is why the ops-bar Save carries its own key (`label.saveShort` → `Enr.`) while the two dialog Save buttons keep `Enregistrer`.
- **The delay Sync toggle face is EXEMPT, not keyed.** `On`/`Off` there is byte-identical to what the `delaySync` parameter reports to the host (verified in the runtime parameter dump: 173 parameters, `textAtMin` "Off", `textAtMax` "On") — D-01 arm 1. The five BYPASS buttons are keyed instead, because their faces are `ON`/`OFF` in the markup's own upper case, which is byte-identical to nothing. Geometry made the call unambiguous either way: the sync button and its caption share a 44.44 px cell in the middle of the delay row, and a French word there pushes every control to its right by 16 px.
- **103 `I18N_EXEMPT` entries, 100 of them scoped.** The 61 parameter-dropdown option strings and the 28 wavetable catalogue names are scoped to `.param-select`, the class the 23 parameter dropdowns carry and the library filter and the scale generator do not — without which `Sine`, `Square`, `Triangle`, `Saw`, `Harmonic Series`, `Off`, `Sync`, `Wind` and `Digital` would each silence a caption elsewhere on the page that must translate. The 36 modulation source/destination names are scoped to `#mod-matrix-rows` for the same reason: `Osc Mix` is also the footer caption.
- **Canvas text was probed, not reasoned about.** Both `fillText` sites paint numbers only — the wavetable frame index and the pitch-circle degree label — and a recording probe confirmed it en→fr→en, with a negative control (a planted English canvas string) that the probe reports and `check-i18n` does not.
- The controller is an inline `<script type="module">`, and the canon block sits at the TOP of it. `expandKnobMarkup()` runs during module evaluation, so anything reaching a `let` declared further down would be a TDZ ReferenceError that silently kills every later initializer. `initI18n()` is still called last, after every panel exists.

### Testing
- `node scripts/check-ui-labels.js --plugin O-Prism` — ALL CHECKS PASSED, 198 of 201 `[data-i18n]` elements measured across 23 states in both languages.
- `node scripts/boot-all-uis.js` — 43/43 clean, 0 warn, 0 failed. O-Prism: 940 text-bearing elements, 7 aria-label, **0 native title=** (was 6), 189 `[data-i18n]`.
- `./scripts/build-and-install.sh O-Prism` — VST3 + AU, `auval -v aumu OuPr OuDv` PASSES. The binary carries the embedded table (a French string only `i18n.js` holds is present) and both language native functions.
- Not verified: no human has seen the French UI, no DAW session was saved and reopened, and every French string is a machine draft.

## [1.20.0] - 2026-08-20

### Added
- **Double-click any control to type a value.** Double-clicking a knob, a mod-matrix amount slider, or the A4 Ref knob now opens an inline entry field on the value readout, pre-filled with the current reading and text-selected. Enter (or clicking away) commits, Esc cancels. Covers all 84 controls: 67 `bindKnob()` knobs, 16 mod-matrix amount sliders, and the bespoke A4 Ref knob.
  - Values are typed in the units shown. Explicit units are honoured — `1.2k`/`1.2kHz` on a frequency knob, `500ms` or `2s` on a time knob, `30L`/`C`/`30R` on a pan knob.
  - A **bare** number on a *time* knob inherits the unit currently displayed (`2` reads as 2 ms on a knob showing `30ms`, as 2 s on one showing `1.4s`), because those readouts flip between ms and s mid-range and bare seconds would make every sub-second value unenterable. A bare number on a *frequency* knob is always Hz — the full range is expressible in Hz, and on a knob reading `1.2kHz` someone typing `440` means 440 Hz.
  - Unparseable input is discarded without writing the parameter. Out-of-range input clamps to the parameter's limits.
  - Commits are wrapped in `sliderDragStarted()`/`sliderDragEnded()`, so a typed value records as one clean automation gesture in the host.

### Changed
- **Reset-to-default moved from double-click to Alt/Option-click** on all the same controls, freeing double-click for value entry. Matches the Serum/Vital/Ableton convention.

### Fixed
- **Reset-to-default went to the wrong value on 11 skewed knobs.** Long-standing, present since these knobs were introduced. `bindKnob()`'s third argument is a **normalised** [0,1] reset target, but 11 call sites passed the parameter's **scaled** default instead — which is only the same number when the range is 0–1 and unskewed. That is exactly why it survived ~20 versions: every linear parameter was correct, and only skewed ones were off. Now corrected and verified against `createParameterLayout()`:

| Parameter | Used to reset to | Now resets to |
|---|---|---|
| Amp / Filter Attack | 1 ms | 10 ms |
| Amp Decay | 1.4 ms | 300 ms |
| Amp / Filter Release | 1.1 ms | 500 ms |
| Filter Decay | 2.9 ms | 500 ms |
| Glide Time | 1.1 ms | 100 ms |
| Delay Time | 17.6 ms | 375 ms |
| Reverb Predelay | 2 ms | 20 ms |
| Chorus Rate | 0.125 Hz | 1 Hz |
| EQ Mid Freq | 211 Hz | 1 kHz |

- **A4 Ref knob displayed the wrong frequency.** Its readout used an inline `415 + norm * 50` mapping (415–465 Hz) while the `masterTune` parameter is 420–460 Hz — correct only at centre and 5 Hz out at both ends of the range. It now renders through `masterTuneFmt`, which uses the parameter's real range. Found while making the readout editable; the audible tuning was always correct, only the number shown was wrong.

### Technical Notes
- Value entry converts typed text to the parameter's **scaled** value, then normalises through `state.properties` — the live `start`/`end`/`skew`/`interval` the `WebSliderRelay` pushes up from C++ — rather than the range constants the JS format helpers mirror by hand. The entry path therefore cannot drift from C++ even if one of those mirrors does. (The A4 Ref bug above was exactly such a drift.)
- Each of the 21 format helpers gained a matching `.parse`, so all 70 `bindKnob()` call sites are unchanged. Display units are not always scaled units: `pct` knobs are 0–1 in C++ but read 0–100%, `delayFeedback` tops out at 0.95 while reading 95%, pan is −1…1 shown as `30L`/`C`/`30R`, and `reverbPredelay` is scaled in **milliseconds** (0–200) so it is a direct readout rather than a seconds param.
- `scaledToNorm()` clamps before its `Math.pow()`. This is load-bearing, not cosmetic: a scaled value below `start` gives a negative base, and a negative base raised to a fractional skew is `NaN` — which would pass straight through `setNormalisedValue()` into the parameter and stick.
- Text that has not been edited is never written back. Readouts are rounded (LFO Rate shows whole Hz above 10, so 19.43 reads `19 Hz`), so without that guard merely opening the field and pressing Enter would quantise the parameter to the rounded reading.
- Readout updates are suppressed while an entry field is open — the `valueChanged` listeners assign `textContent`, which would wipe out the `<input>` living inside that span.
- The Alt-click reset handlers are ordered deliberately. On the knobs and mod-matrix rows the reset binds to an **ancestor** in the capture phase so it lands ahead of the drag handler; on the A4 Ref knob both handlers sit on the *same* element, where at-target listeners fire in registration order regardless of the capture flag, so that one is registered first and uses `stopImmediatePropagation()`. Without this the control would reset and then immediately begin dragging from the same click.

### Testing
- Every one of the 68 `bindKnob()` reset targets is now checked against the C++ `NormalisableRange` by script (`defaultNorm` vs `((default−start)/(end−start))^skew`), which is how the 11 wrong ones surfaced. 58 match a parsed C++ declaration directly; the remaining 10 use helper-supplied defaults (`levelDefault`, the filter-prefix helper) and were confirmed by hand — both cutoffs default to 20 kHz → norm 1.0, the rest are linear 0–1.
- 354-check format→parse→normalise round-trip harness across all 21 formatters at 12 points each, run against code extracted from the live `index.html` rather than a retyped copy. All pass. Four negative controls (dropping the `/100` in `parsePercent`, removing the `scaledToNorm` clamp, testing `/s/` before `/ms/`, routing predelay through `parseSeconds`) each fail the harness, confirming it discriminates.
- 27 browser-driven DOM interaction checks against a faithful `SliderState` mock: entry opens pre-filled and selected, zero layout shift, input survives a `valueChanged` mid-edit, Esc cancels without writing, Enter commits wrapped in drag start/end, unedited Enter and garbage both write nothing, out-of-range clamps without `NaN`, Alt-click resets without starting a drag, plain mousedown still drags, and a second double-click while open is a no-op.

## [1.19.3] - 2026-08-02

### Fixed
- **Windows CI build failure (v1.19.2 tag never released).** Same latent MSVC break as O-Lyrica v2.3.3 / O-IntonationPad v2.8.3: MSVC rejects `SafePointer(this)` init-captures in nested lambdas (C2440/C2119 cascade). Hoisted the SafePointer to a local and captured by value in all six FileChooser `launchAsync` callbacks in `PluginEditor.cpp`. No behavior change.

### Technical Notes
- v1.19.2 binaries were never published — the Windows job failed at compile, so `create-release` never ran. This release ships the v1.19.2 content (license headers) plus the MSVC fix.

## [1.19.2] - 2026-08-02

### Changed
- Added AGPL-3.0 license notice headers to all Ouaricon-authored source files (repo relicensed to AGPL-3.0). No functional change.

### Technical Notes
- First tagged release since v1.18.1 — these binaries are the first to ship the full v1.18.2–v1.19.1 code-review remediation (47 findings, see entries below) and the dead licensing-integration removal.
- Version bump rationale: PATCH — license headers only; no parameter, preset, or state-format changes.

## [1.19.1] - 2026-07-02

Code-review batch 3 (final) — the 17 Info findings from `.planning/CODE-REVIEW.md` (2026-07-02 deep review). Re-verified against the post-v1.19.0 tree first: IN-08 (Zarlino/JI "byte-identical") turned out to be a reviewer error — the arrays already differ at degree 10 (9/5 vs 16/9 minor seventh), no change made.

### Fixed — DSP / RT
- **IN-01 (completion): last uncached per-block APVTS lookups.** `resolveActiveTable` string-looked-up `oscATable`/`oscBTable` every block via `updateWavetableAssignments`; both pointers now cached in the constructor with the rest of the block.
- **IN-03: delay time changes zippered.** `delaySamples` is now a `SmoothedValue` (50 ms ramp) read per-sample — automation glides the read position (tape-style pitch bend through the Lagrange interpolator) instead of stepping.
- **IN-04: latency was reported even with distortion (the only latency source) bypassed** — hosts over-compensated the default configuration. Reported latency now follows `distBypass` (0 when bypassed), updated from the message-thread timer.
- **IN-06: sub-osc/noise reset unconditionally in startNote** — clicked on legato/glide retrigger. Now gated by the same `(!wasActive || glideMode == 0)` condition as the main oscillators.

### Fixed — tuning correctness
- **IN-07: built-in Bohlen-Pierce preset omitted the 13th degree** (1755.6¢) — the top step double-jumped to the tritave and diverged from the embedded `nonoctave/bohlenpierceET`. All 13 degrees present now.
- **IN-10: `generateRank2` clamped the generator against the unclamped period.** Period is clamped first.
- **IN-11: KBM formal octave degree now used in frequency math** (Scala spec compliance — the per-pattern-repetition pitch jump honors a non-default formal octave instead of always using the scale period); the exporter pitch circle no longer double-draws the unison when the interval list includes the closing period (ET spokes now match the scale size too).
- **IN-09: `isNoteMapped` read KBM state without `intervalMutex`** (latent — no callers yet). Locks now.

### Fixed — UI / bridge
- **IN-14: `applyGeneratedScale` ignored the scale-name argument** — generator names reverted to "Generated" on reopen. `args[1]` is used when present.
- **IN-16 (completion): `toJsonFloatArray` clamps non-finite floats to 0** (a NaN froze the waveform display via a JS `JSON.parse` throw); the `getActiveOscInfo` factory branch routes the table name through `juce::JSON::toString` like the user branch.
- **IN-17: tonic arrows updated UI state even when the bridge call failed** (silent UI/DSP desync). Failures now log to console and revert `currentTonic`; the `getTonicNote` fetch failure logs too.
- **IN-12: `smoothFrames` strength semantics un-inverted** (1.0 = max smoothing). Latent — the only caller passes the symmetric 0.5, so no behavior change today.

### Removed — dead code (IN-02, IN-05, IN-13, IN-15)
- **IN-02:** `WavetableOscillator::getNextSample()` (mono path, zero callers) deleted — it duplicated the sync/warp logic and had to be kept in sync with every CR-01-class fix.
- **IN-05:** the duplicated `kDivBeats` tables (processor + voice) consolidated into `Source/NoteDivisions.h` — divergence would have silently desynced global vs per-voice LFO rates.
- **IN-13:** 11 registered-but-never-called native functions removed (`setTuningIntervals`, `getMasterTune`, `setMasterTune`, `setOctaveStretch`, `setTemperamentPreset`, `getTemperamentPreset`, `getEmbeddedTuningCategories`, `getWavetableFrame`, `getWavetableInfo`, `getWavetableFrameForPosition`, `deletePreset`). Relays and the remaining fns are the live paths; grep-verified zero JS references.
- **IN-15:** unused `webview-relay-manager` module link removed from CMakeLists (no source ever included it; the editor uses its own relay helpers). Registry never tracked the dependency, so no registry change.

### Technical Notes
- **Version bump rationale:** PATCH (1.19.0 → 1.19.1) — bug fixes and dead-code removal only; no parameter, preset, or state-format changes.
- **Root cause source:** `.planning/CODE-REVIEW.md` (2026-07-02 deep review), Info batch. All 17 findings now dispositioned; review complete.
- **Behavior note:** hosts now see latency change when toggling distortion bypass; delay-time automation sounds like tape pitch-glide instead of zipper.
- **Files changed:** `Source/PluginProcessor.{h,cpp}`, `Source/PluginEditor.cpp`, `Source/PrismVoice.cpp`, `Source/TuningEngine.cpp`, `Source/ScaleGenerator.cpp`, `Source/TuningExporter.cpp`, `Source/NoteDivisions.h` (new), `Source/dsp/{WavetableOscillator.{h,cpp},DelayProcessor.{h,cpp},WavetableEditor.cpp}`, `Source/ui/public/index.html`, `CMakeLists.txt`.

## [1.19.0] - 2026-07-02

Code-review batch 2 — all remaining Critical and Warning findings from `.planning/CODE-REVIEW.md` (2026-07-02 deep review). 25 findings: CR-04..CR-07, CR-10, WR-01..WR-20.

### Fixed — RT safety (CR-04, CR-05, CR-06, WR-01)
- **CR-04: EQProcessor heap-allocated IIR coefficients on the audio thread every block.** `Coefficients::makeLowShelf/makePeakFilter/makeHighShelf` each `new` a ref-counted object, four setters ran unconditionally per callback. Ported the O-Formant v1.25.1 pattern verbatim: `ArrayCoefficients<float>::makeXXX` assigned in place into pre-grown `*state` storage, atomics for target values, change-detection to skip the no-change case.
- **CR-05: TuningEngine was mutated from processBlock — mutex (×128 per rebuild) + heap allocation on the audio thread; message-thread getters raced shared Strings.** processBlock now only change-detects the five tuning params (cached pointers) and defers all engine mutation to the message thread via `AsyncUpdater`. The preset is applied only when the `tuningPreset` param actually changed (a scalar-only update must not clobber a user-loaded .scl). `pitchBendRange` is now atomic (the one engine scalar read per-note on the audio thread); `rebuildFrequencyTable` locks `intervalMutex` once instead of per MIDI note. With mutation now message-thread-only, `getActiveTuningName`/`getMasterTune`/`getBuiltInPreset` no longer race.
- **CR-06: `advanceGlobalLfoPhases` built ~28 `juce::String`s + 12 APVTS map lookups per block.** All lfoN Sync/Rate/Division/Shape pointers cached in the constructor alongside the FX block. Also cached: masterTune, octaveStretch, pitchBendRange, tuningPreset, tonic, stereoWidth, masterVol (IN-01 partial).
- **WR-01: SVF cutoff not clamped below Nyquist — unstable filter and sticky NaN at fs < 40 kHz.** Cutoff now clamps to `min(20 kHz, 0.49·fs)`; added a non-finite output guard that flushes integrator state to silence instead of recirculating NaN into the delay/reverb tanks forever.

### Fixed — tuning & file-format correctness (CR-07, WR-11..WR-15, WR-17)
- **CR-07: `.kbm` reference frequency was clamped through the 400–480 Hz A4 master-tune clamp** — a standard middle-C-referenced KBM (261.63 Hz) mistuned the whole instrument ~7 semitones sharp, silently. The KBM ref freq now lives in its own member (validated 8–20000 Hz) and drives the KBM branch of `calculateCustomFrequency` directly.
- **WR-11: `.scl` parser broke on blank description lines and silently dropped negative-cents pitches.** The description is now consumed positionally (spec allows it to be blank); `parseScalaPitch` returns NaN on error instead of −1 so legal negative cents parse; loads now fail loudly on malformed pitch lines, invalid degree counts (≤ 0), and count mismatches instead of "succeeding" truncated.
- **WR-12: `loadKBMFile` trusted the header-claimed map size** (a hostile file claiming 2×10⁹ attempted an ~8 GB vector). Sizes outside 0–128 are rejected.
- **WR-13: `WavetableImporter` trusted audio headers** — int overflow in the 30 s cap and unclamped channel counts allowed multi-GB allocations. Cap computed in int64 with an absolute 8M-sample ceiling, channels clamped to 2, non-finite/≤0 sample rates rejected. Applied to both file and memory import paths.
- **WR-14: `setSingleInterval` wiped any legitimate 11-degree scale (12 interval entries) to 12-TET.** Removed the `size() == 12` clause — only genuinely empty interval sets initialize to 12-TET.
- **WR-15: `TuningExporter::toHTML` ignored periods ≤ 1200¢** — Carlos Gamma (737.1¢) exported with a 1200¢ period and wrong deviations/pitch circle. The last interval is now the period whenever positive.
- **WR-17: session state omitted KBM mapping, engine mode, and current preset** — `.kbm` silently lost on reload, `getTemperamentPreset` reported 12-TET after every reload. New `TuningEngine::writeStateTo/restoreStateFrom` persist intervals, name, tonic, mode, preset, and the full KBM block (incl. ref freq); legacy session trees still restore.

### Fixed — preset & file safety (CR-10, WR-08, WR-09, WR-10, WR-16)
- **CR-10: Preset Save button was dead on macOS** — `window.prompt()` always returns null under JUCE's WKWebView (no text-input panel delegate). Replaced with an in-DOM save modal (same pattern as the wavetable editor's), with Enter/Escape and click-outside handling.
- **WR-08: `applyPresetJson` didn't reset params to defaults first, and on-disk factory JSON never regenerated.** All non-excluded params now reset to defaults before a preset applies (partial/old presets no longer inherit stale state — known suite bug, O-Polystutter v1.12.3). Factory presets are version-stamped (`.factory-version`) and regenerate whenever the plugin version changes.
- **WR-09: preset names were used verbatim as file paths** — "/" silently broke save/list, "../" escaped the preset dir. Names are sanitized via `File::createLegalFileName` (+ explicit separator strip, leading-dot strip) in save and delete.
- **WR-10: user wavetable names from the WebView were unsanitized file paths** — `saveEditedWavetable("../../Desktop/x")` wrote to the Desktop; delete was a relative-path deletion primitive. Names sanitized at both entry points; deletion additionally verifies `isAChildOf(wavetableDir)`.
- **WR-16: `setMasterTune`/`setOctaveStretch` native fns were silently reverted within one block** by the APVTS→engine sync. They now write the APVTS parameter (`setValueNotifyingHost`), mirroring `setTemperamentPreset`.

### Added — dead features now implemented (WR-02, WR-03, WR-04, WR-06)
- **WR-03: delay tempo-sync is live.** New `delayDivision` parameter (18 divisions, same table as the LFOs) + Division dropdown in the Effects tab; when Sync is on the delay time follows host BPM. **The ~20 factory presets authored with `delaySync`/`delayDivision` now sound as designed** (factory JSON regenerates via the WR-08 version stamp, so the new parameter reaches existing installs). Dead `setSync`/`setPlayHead`/`tempoSync` plumbing removed from DelayProcessor.
- **WR-02: all nine previously-silent mod-matrix destinations now work.** LFO1–4 Rate (±2 octaves at full offset, per-sample in the voice); OscA/B Detune (block-rate; unison/detune/width are now also live under automation instead of note-start-only); Reverb/Delay/Chorus/Dist Mix and Master Vol via a new processor-level matrix evaluated once per block, driven by the global LFOs, mod wheel, and aftertouch (per-voice sources read as 0 for global destinations).
- **WR-04: Phase knobs are live.** Phase = 0 keeps the classic random-phase start; Phase > 0 gives a deterministic oscillator start phase via the previously-dead `resetWithPhase()`.
- **WR-06: glide modes actually differ, and glide is audible polyphonically.** "Legato" glides only while another note is held (or on a stolen voice); "Always" glides on every note, seeding fresh voices from a processor-level last-played-frequency atomic. GlideProcessor's `setTarget` now takes an explicit glide-in flag (the old `wasActive` heuristic snapped on almost every fresh poly voice).

### Fixed — FX & UI (WR-05, WR-07, WR-18, WR-19, WR-20)
- **WR-05: hard-coded delay-line capacities clamped at high sample rates** (2 s delay needs 384k samples at 192 kHz vs 192k capacity; 200 ms predelay needs 38.4k vs 19.2k). Both now size from `spec.sampleRate` in `prepare()`, with input clamps in `setTime`/`setPredelay`.
- **WR-07: FX mix≈0/bypass gate left stale delay/reverb/chorus buffers that replayed as a "ghost echo" when the mix rose.** Each effect now resets once on its active→inactive transition (covers both the mix gate and bypass).
- **WR-18: Redo (Ctrl/Cmd+Shift+Z) could never fire** — `e.key` is `'Z'` when Shift is held. Compared case-insensitively; Ctrl/Cmd+Y also redoes.
- **WR-19: preset loads never refreshed the native-fn-backed tuning UI.** `window.__refreshAllControls` is now defined (calls `refreshTuningState`), and the `tuningPreset`/`tonic` relay listeners trigger a debounced refresh on host automation.
- **WR-20: mod-matrix source/dest names were hard-coded in JS** while the registered `getModSourceNames`/`getModDestNames` native fns went uncalled — any future C++ enum change would silently misroute modulation. The dropdowns now populate from the native fns at startup (hard-coded lists remain only as a fallback).

### Technical Notes
- **Version bump rationale:** MINOR (1.18.2 → 1.19.0) — new `delayDivision` parameter and newly functional features (mod destinations, Phase knobs, glide modes, tempo-synced delay). No parameter IDs changed or removed; v1.18.x sessions and presets load identically (delayDivision defaults to 1/4).
- **Behavior notes:** unison count/detune/width now respond to automation at block rate (previously note-start-only). Factory preset JSON on disk regenerates once on first load of v1.19.0 (user presets untouched).
- **Files changed:** `Source/PluginProcessor.{h,cpp}`, `Source/PluginEditor.cpp`, `Source/TuningEngine.{h,cpp}`, `Source/TuningExporter.cpp`, `Source/OuariconPresetManager.h`, `Source/PrismVoice.{h,cpp}`, `Source/dsp/{EQProcessor,SVFFilter,DelayProcessor,ReverbProcessor,GlideProcessor,UserWavetableManager,WavetableEditor,WavetableImporter}.{h,cpp}`, `Source/ui/public/index.html`, `Source/ui/public/js/wavetable-editor.js`, `CMakeLists.txt`.
- **Deferred:** the 17 Info findings (IN-01 partially done via pointer caching) remain in `.planning/CODE-REVIEW.md` for a later cleanup pass.

## [1.18.2] - 2026-07-02

### Fixed
- **CR-01: Out-of-bounds wavetable read at high pitch (host crash).** `phaseIncrement` had no upper bound and the render wrap subtracted 1.0 exactly once, so any frequency above the sample rate (e.g. MIDI 127 + `oscACoarse +24` at 44.1 kHz) grew the phase accumulator without bound and `readSample()` walked off the end of the wavetable buffer. Fixed with floor-based wrapping in all four advance paths (sync + non-sync, mono + stereo), a wrap after the hard-sync re-seed (which could land ≥ 1.0 at `syncRatio` up to 4), a defensive wrap + non-finite guard at the top of `readSample()`, and a Nyquist clamp in `setFrequency()`.
- **CR-02: Use-after-free on wavetable editor close / user-table delete.** Voices hold raw `const WavetableData*` refreshed only at the top of the next `processBlock`, but `stopEditing()` freed the working table immediately and `deleteWavetable()` freed the entry in place. Closing the editor or deleting a table while a chord sustained dereferenced freed heap on the audio thread. Fixed with a retired-table reaper: tables are parked with the current block-generation stamp and freed on a 500 ms message-thread timer only after the generation has advanced ≥ 2 (same class of fix as O-MicrotonalSampler v1.23.2).
- **CR-03: Saving an edited wavetable dangled the other oscillator permanently.** `saveAsUserWavetable()` ended with `manager.loadFromDisk()`, which destroyed **every** user `WavetableData` and re-imported fresh objects with nothing re-syncing the osc pointers. Now only the saved entry is inserted/replaced (`replaceOrInsertFromFile`), the replaced table is retired via the reaper, and both osc pointers are re-resolved by name before retirement (the editing osc keeps its working-table preview).
- **CR-09: All 6 `FileChooser::launchAsync` completions captured raw `this` — UAF on editor teardown.** Known suite bug (O-MicrotonalSampler v1.23.5 W12). All six sites (loadScalaFile, loadKBMFile, saveScalaFile, saveKBMFile, exportTuningHTML, importUserWavetable) now capture `juce::Component::SafePointer` and bail with a bare `return` when the editor is gone — never calling `complete()` on the dead path, since that callback is owned by the destroyed WebView.
- **CR-08 (partial, pulled forward): WAV overwrite appended instead of replacing.** `FileOutputStream` positions at end-of-file, so re-saving under an existing name appended a second WAV and the next import read the stale original header. Both save paths now `deleteFile()` first. Pulled into this batch because the CR-03 fix re-imports the just-written file and would otherwise import stale data.

### Technical Notes
- **Version bump rationale:** PATCH (1.18.1 → 1.18.2) — crash/UAF bug fixes only; no parameter, preset, or UI changes.
- **Root cause source:** `.planning/CODE-REVIEW.md` (2026-07-02 deep review), criticals batch 1.
- **Files changed:** `Source/dsp/WavetableOscillator.cpp`, `Source/dsp/WavetableEditor.{h,cpp}`, `Source/dsp/UserWavetableManager.{h,cpp}`, `Source/PluginProcessor.{h,cpp}`, `Source/PluginEditor.cpp`.
- **New mechanism:** `OPrismAudioProcessor` now inherits `juce::Timer`; `processBlock` publishes a `blockGeneration` counter; retired tables freed only after two generations pass. If the host stops calling `processBlock`, retired tables are held (never freed unsafely).
- **API changes (internal):** `UserWavetableManager::deleteWavetable` → `removeWavetable` (returns the removed table for retirement); `saveAsUserWavetable` gains a `replacedOut` out-param; new processor entry points `deleteUserWavetable()` / `saveEditedWavetable()` used by the WebView native fns.

## [1.18.1] - 2026-05-06

### Added
- **Ouaricon licensing overlay (compile-flag gated, OFF by default in shipped builds).** Wires `OuariconLicense` + `OuariconLicenseOverlay` into the editor; license manager owned by the processor (persists across editor open/close). When licensing is enabled at build time, the overlay hides the WebView until the plugin is activated. Released builds ship with `OUARICON_LICENSING=OFF` — **no user-facing change vs v1.18.0**.

### Technical Notes
- **Version bump rationale:** PATCH (1.18.0 → 1.18.1) — integration plumbing only, no behavior change in shipped artifacts.
- **Files changed:** `CMakeLists.txt` (licensing block + cryptography link), `Source/PluginEditor.{cpp,h}`, `Source/PluginProcessor.{cpp,h}`.
- **No DSP, UI, parameter, or preset changes.**

## [1.18.0] - 2026-05-06

### Added
- **Factory preset library doubled — 96 → 192 presets.** All 96 new presets are hand-authored, each a deliberate parameter snapshot exploring an idea distinct from the existing library. New per-category counts:
  - Pads 18 → 26 (+8): Glass Curtain, Stratosphere, Bone Cathedral, Lichen Drift, Hollow Star, Salt Air, Lithium Glow, Snowmelt
  - Drone 12 → 22 (+10): Continental Plate, Glacier Breath, Stone Choir, Salt Ocean, Bell Forest, Iron Hum, Cathedral Furnace, Coral Tide, Volcanic Throat, Fossil Bell
  - Lead 15 → 24 (+9): Glass Throat, Phantom Choir, Ember Tongue, Static Halo, Iron Howl, Mantis Cry, Velvet Razor, Solder Burn, Magma Wire
  - Bass 10 → 20 (+10): Iron Wolf, Tar Pit, Magnet Bass, Bone Saw, Black Tide, Stutter Gut, Velvet Floor, Plasma Trench, Coral Reese, Glass Hammer
  - Pluck 10 → 20 (+10): Brass Bell, Wire Fence, Gut String, Comb Drop, Solder Drop, Vellum Harp, Shell Click, Frost Bell, Wax Pluck, Spectral Spark
  - Keys 8 → 20 (+12): Cathedral Pipe, Reed Organ, Vibraphone Cold, Mbira, Music Box, Harmonium, Wood Rhodes, Vox Continental, Toy Piano, Gamelan, Glass Marimba, Choir Organ
  - Sequence 12 → 22 (+10): Crystal Gate, Mantra Arp, Beam Walk, Marble Step, Solder Loop, Vowel Drift, Strobe Forest, Liquid Counter, Glass Telegraph, Steam Cycle
  - FX 8 → 20 (+12): Reverse Surge, Solar Flare, Atom Split, Comet Tail, Storm Approach, Bell Rain Backwards, Vapor Trail, Mech Bloom, Pressure Vent, Spectral Fold, Subspace Echo, Static Bloom
  - Percussion 3 → 18 (+15): Sub Boom, Glass Hat, Wood Knock, FM Tom, Click Snap, Ride Cymbal, Bell Tap, Snare Shimmer, Bongo, Tribal Drum, Synthetic Conga, Glitch Hit, Wind Burst, Tom Floor, Synth Clave

### Wavetable Coverage Improved
- Filled CRITICAL gaps in the previous library:
  - `WT_VocalLead`: 1 → 3 osc-A primary uses (Glass Throat, Phantom Choir + existing Phantom Vocal)
  - `WT_SpectralTilt`: 1 → 3 osc-A primary uses (Stratosphere, Glacier Breath + existing Frozen Drift)
  - `WT_FormantFilter`: 0 → 8 osc-A primary uses (was osc-B-only)
  - `WT_OddHarmonics`: 0 → 5 osc-A primary uses (was osc-B-only)
  - `WT_HarmonicStretch`: 0 → 6 osc-A primary uses (was osc-B-only)
- All 27 wavetables now have ≥2 osc-A uses across the full 192-preset library; 26/27 have ≥3.

### Tuning Persistence (Hard Constraint)
- Stepping through any of the 192 presets does **not** modify the user's active tuning. The 7 tuning-related parameters (`tuningPreset`, `tonic`, `masterTune`, `octaveStretch`, `pitchBendRange`, `glideMode`, `glideTime`) remain in `excludedParameterIds` (`PluginProcessor.cpp:474-477`) and are skipped on save / load / applyFactoryDefinition. **No new code touches tuning state** — verified by `grep -cE` against the 7 IDs in `FactoryPresets.cpp` returning 0.

### Technical Notes
- **Version bump rationale:** MINOR (1.17.4 → 1.18.0) — new feature content, no parameter schema changes, no breaking changes. User-saved presets from v1.17.x load identically.
- **Files changed:** `Source/FactoryPresets.cpp` (1225 → 2335 lines, +1110), `CMakeLists.txt` (version), `CHANGELOG.md`, `PLUGINS.md`.
- **No DSP, UI, or parameter changes.** Only preset content was added.
- **Build:** Clean Release build (macOS VST3 + AU). No new warnings.

## [1.17.4] - 2026-05-06

### Fixed
- **AU registry stuck on v1.17.0 in Logic Pro:** A stale non-suffixed `O-Prism.component` (dev build, v1.17.0, installed Apr 26) was shadowing the current `O-Prism-dev.component` (v1.17.3) in `~/Library/Audio/Plug-Ins/Components/`. Both bundles registered with the same AU triple `aumu OuPr OuDv`, so Logic's plugin scanner pinned the slot to whichever was installed first — the older v1.17.0. Symptom: Logic showed v1.17.0 in the plugin registry; "O-Prism-dev" never appeared as a separate entry. Same shadowing on VST3 (`O-Prism.vst3` v1.17.0 vs `O-Prism-dev.vst3` v1.17.3).

### Changed (project-wide)
- **`scripts/build-and-install.sh` — Phase 4 hardening (variant-suffix sweep):** The install pipeline now sweeps both the current `PRODUCT_NAME` *and* its dev/release counterpart bundle (`-dev` ↔ unsuffixed). Prevents legacy bundles from a prior branding configuration from pinning the AU registry slot. Emits a `⚠ Sweeping ALTERNATE-variant` warning when an alternate-variant orphan is found, so the cleanup is visible in build logs. Applies to all 35 plugins, not just O-Prism.
- **`scripts/build-and-install.sh` — Phase 3 fix (un-expanded CMake variables in PRODUCT_NAME):** The previous Phase 3 grepped `PRODUCT_NAME` from CMakeLists.txt as a literal string, which returned `O-Prism${OUARICON_DEV_SUFFIX}` un-expanded for any plugin using the suffix system. Phases 4–7 then operated on a non-existent path and silently no-op'd (Phase 4 found no old AU/VST3 to remove → orphan accumulation; Phase 5 fell through to a hard error on a literal-`${...}` artefact path). Phase 3 now reads the bare `PRODUCT_NAME` from the actual `*.component` / `*.vst3` filename in `build/plugins/<P>/<P>_artefacts/Release/{AU,VST3}/`, with a CMakeLists.txt fallback that errors out cleanly if it sees an un-expanded variable. The build artefact is the authoritative source of truth. This is the *primary* mechanism that allowed the legacy `O-Prism.component` orphan to survive — Phase 4 was looking for the wrong filename for months.

### Root Cause
- The `OUARICON_DEV_SUFFIX` system (root `CMakeLists.txt:30-40`) appends `-dev` to `PRODUCT_NAME` only when `OUARICON_RELEASE=OFF` (the local default). Bundles built **before** this suffix existed were installed without the suffix and persisted across the dev-branding transition. The previous Phase 4 (`build-and-install.sh:253-292`) only removed the bundle matching the *current* `PRODUCT_NAME`, never the alternate-variant counterpart. Once the suffix activated, every dev rebuild went to `<Name>-dev.component` while the legacy `<Name>.component` sat undisturbed and continued to claim the `aumu/OuPr/OuDv` registry slot.

### Verification
- Pre-fix state: `auval -a | grep -i prism` showed two entries with the same `aumu OuPr OuDv` triple, both labeled "O-Prism-dev" — confirming registry collision.
- Pre-fix `Info.plist` versions: `O-Prism.component` = 1.17.0 (Apr 26), `O-Prism-dev.component` = 1.17.3 (May 6). Identical CFBundleIdentifier `com.Ouaricon Audio Development.O-Prism`, identical factory function `O_Prism_devAUFactory` — i.e. both were dev builds, just from different points in time.
- Post-fix: `./scripts/build-and-install.sh O-Prism` rebuilds at v1.17.4, sweeps the legacy `O-Prism.{vst3,component}` orphan via the new alternate-variant pass, installs `O-Prism-dev.{vst3,component}` v1.17.4, clears AU cache + kills `AudioComponentRegistrar`. Single clean registry entry remains.
- No plugin source changes — DSP, parameter schema, preset format, and UI are byte-identical to v1.17.3.

### Technical Notes
- **Version bump rationale:** PATCH (1.17.3 → 1.17.4) — distribution/install hardening only. Plugin code unchanged. The bump exists to give the install pipeline change a verifiable through-line and a fresh CHANGELOG anchor; existing v1.17.3 sessions and presets load identically.
- **Manual cleanup template** in root `CLAUDE.md` updated to mirror the dual-removal pattern (sweeps both `<Name>.component` and `<Name>-dev.component` before install), so manual installs follow the same hardened path as the script.
- **Generalizable to all plugins:** any plugin built locally before the `OUARICON_DEV_SUFFIX` system landed may have an orphan non-suffixed bundle in `~/Library/Audio/Plug-Ins/{VST3,Components}/`. Running `./scripts/build-and-install.sh <PluginName>` once will sweep them as a side effect.

## [1.17.3] - 2026-05-06

### Changed
- Phase 3 sweep — 5 MEDIUM/LOW simplification candidates from `plugins/O-Prism/.planning/SIMPLIFICATION-AUDIT.md` applied:
  - **MEDIUM-01:** Replaced 4 ad-hoc JSON-array build loops in `Source/PluginEditor.cpp` with the existing `toJsonArray` helper (covers MEDIUM-04 nested 2D case). Sites: `startWavetableEditor` harmonics, `getFrameHarmonics`, `getAllEditorFrameWaveforms` (composed nested call), and the inner names array of `getPresetListWithCategories`. The outer object structure of `getPresetListWithCategories` (per-category `firstCat` flag) is preserved since it emits a JSON object, not array. ~25 LOC saved.
  - **MEDIUM-02:** `getEmbeddedTuningList` now emits the `period` field; non-octave tunings (Bohlen-Pierce, Carlos α/β/γ) now correctly display "(NNNN¢ period)" in the library list. The dead JS branch at `Source/ui/public/index.html:3304` (`tuning.period && tuning.period !== 1200 ? ...`) is now reachable.
  - **MEDIUM-07:** Extracted `OPrismAudioProcessor::resolveActiveTable (int oscIndex) const` private helper. `updateWavetableAssignments` (audio-thread voice-assignment path) and `getActiveOscTable` (public accessor) now share a single source of truth for the "user pointer takes priority over factory index" lookup. `std::memory_order_relaxed` and `juce::jlimit (0, factoryTables.size() - 1, ...)` clamping preserved verbatim per audit's "Skipped — factoryTables atomic ownership is intentional" caveat.
  - **LOW-01:** Corrected stale "60 Hz is plenty" comment to match the actual `startTimerHz (30)` call in `PluginEditor.cpp`.
  - **LOW-02:** Removed dead `currentPitchWheel` member from `PrismVoice` (covers LOW-05). Member was set in `startNote` and `pitchWheelMoved` but never read. The JUCE-mandated `currentPitchWheelPosition` parameter on the `startNote` override stays in the signature (now `/*currentPitchWheelPosition*/` to silence unused-param warning).

### Skipped (audit candidate not applied)
- **LOW-04 — inline `canPlaySound` into header:** Audit underestimated this one. `PrismSound` is forward-declared in `PrismVoice.h` (line 23); inlining `canPlaySound` requires the full type for `dynamic_cast`. Adding `#include "PrismSound.h"` to `PrismVoice.h` would tighten compile coupling without a clear win. Left as-is in `PrismVoice.cpp:142-145`.

### Verification
- Clean Release build (macOS VST3 + AU) — no new warnings introduced (pre-existing `[this]`-capture and unused-include hints unchanged).
- AU validation passed (`auval -v aumu OuPr OuDv`).
- AU cache cleared and fresh binaries installed to `~/Library/Audio/Plug-Ins/{VST3,Components}/` per project CLAUDE.md.
- Spot-check greps:
  - `grep -rn "currentPitchWheel\b" plugins/O-Prism/Source/` — only the JUCE override-signature occurrences remain (zero bare-member references).
  - `grep -n "60 Hz is plenty" plugins/O-Prism/Source/` — zero matches.
  - 4 ad-hoc `if (i > 0) json` / `if (f > 0) json` / `if (s > 0) json` / `if (! firstCat) ... [...]` patterns reduced to just the helper-internal occurrences in `toJsonArray` / `toJsonFloatArray` plus the outer object iteration in `getPresetListWithCategories`.
- Visual smoke: tuning library now shows period for Bohlen-Pierce; wavetable editor harmonic bars + frame waveforms render correctly; A/B oscillator user-vs-factory swap works in both directions; LFO sync/free-run toggles unchanged.
- No APVTS schema, preset, or persistence-format changes.

### Technical Notes
- Phase 3 of the `/simplify` workflow audit (see `plugins/O-Prism/.planning/SIMPLIFICATION-AUDIT.md`). Phase 1 (HIGH-01..03) shipped in v1.17.1; Phase 2 (HIGH-04..07) shipped in v1.17.2. The audit's MEDIUM-03 (per-FX param atomic caching) was already resolved as a side effect of HIGH-05 in Phase 2. No-op MEDIUM-05 / MEDIUM-06 / LOW-03 entries are explicit "keep" notes from the audit.
- Version bump rationale: PATCH (1.17.2 → 1.17.3) — internal refactor + 1 visible fix (period emission for non-octave tunings); no parameter, preset, or feature changes.

## [1.17.2] - 2026-05-06

### Changed
- **HIGH-04:** Replaced 64 inline SVG knob HTML scaffolds in `Source/ui/public/index.html` with `data-knob` placeholders + a single `expandKnobMarkup()` JS pass at script start. ~30 KB reduction in the index.html binary blob and ~15× DOM verbosity reduction. The large refPitch knob (l1351) and the 2 small footer knobs use bespoke markup and remain untouched. The `vine-<paramId>` and `val-<paramId>` IDs emitted by the expander match the originals exactly so existing `bindKnob` and `valueChangedEvent` handlers continue to work unchanged.
- **HIGH-05:** Cached the 5 FX bypass + per-FX config param atomics (25 `std::atomic<float>*` total) as members in `OPrismAudioProcessor`. Extracted a `runEffect()` template helper for the bypass-and-process pattern across Distortion, Chorus, Delay, Reverb, EQ. Eliminates ~30 hash-map lookups per audio block. The per-FX `mix > 0.001f` short-circuit is preserved inside each configure callback (load-bearing — not every FX `process()` is RT-safe at mix=0).
- **HIGH-06:** Extracted a `buildTable()` template helper across 17 of 20 `WavetableFactory::generate*` functions (the static `generateFormantTable` helper plus 16 public generators). Each generator collapses to its per-frame body. The 3 generators with non-standard skeletons keep their current shape: `generateBitcrush` (pre-loop sawBuf setup), `generateFM` (writes every sample with `=` and takes `cmRatio/minIndex/maxIndex` params), `generateChurchBell` (audit caveat — keep as-is for safety). For the `generateBreath`, `generateWind`, `generateFilteredNoise` generators, `std::mt19937 rng` and `phaseDist` are captured by reference into the per-frame lambda so the cross-frame draw sequence stays deterministic (seeds 42, 99, 77).
- **HIGH-07:** Consolidated 4 LFO sync + free-run toggle-relay/attachment loops into 3 file-static helpers: `createToggleRelays`, `addRelayOptions`, `attachToggleRelays`. The `lfoSyncRelays` and `lfoFreeRunRelays` vectors stay separate (preserves member-declaration destruction order from `PluginEditor.h:30-35`: relays last, WebView middle, attachments first). The `bypassRelays` / `modSlotToggleRelays` / `delaySyncRelay` groups follow the same shape and could fold in here in a future pass — out of scope for this commit.

### Verification
- Release build: `ninja O-Prism_VST3 O-Prism_AU` clean.
- AU validation: `auval -v aumu OuPr OuDv` — PASSED.
- AU cache cleared and fresh binaries installed to `~/Library/Audio/Plug-Ins/{VST3,Components}/` per project CLAUDE.md.
- No APVTS schema, preset, or persistence-format changes — existing sessions/presets load unchanged.
- Render-harness identity: WavetableFactory output is bit-identical for the 17 extracted generators (no-op `std::fill` for `generateWavefold` does not alter output because every sample is `=`-assigned). The 3 deferred generators (Bitcrush, FM, ChurchBell) are byte-identical to v1.17.1 because their bodies were not touched.
- Visual smoke: 64 knobs render with correct labels and initial values; refPitch large knob unchanged; 5 FX bypass + process correctly with mix=0 short-circuit; 4 LFO sync + free-run toggles bidirectional with APVTS.

### Technical Notes
- Phase 2 of the `/simplify` workflow audit (see `plugins/O-Prism/.planning/SIMPLIFICATION-AUDIT.md`). Phase 3 (MEDIUM-01..07 + LOW-01..05) remains; run `/simplify-phase3 O-Prism` for the deferred low-risk sweep.
- Version bump rationale: PATCH (1.17.1 → 1.17.2) — internal refactor only, no parameter, preset, or feature changes.

## [1.17.1] - 2026-05-05

### Changed
- **HIGH-01:** Removed three completely-unused WebView resource files (`Source/ui/public/js/tuning-panel.js`, `Source/ui/public/css/tuning-panel.css`, `Source/ui/public/modules/preset-manager.js` — ~1918 LOC) plus their `juce_add_binary_data` SOURCES entries in `CMakeLists.txt` and their `getResource` URL handlers in `PluginEditor.cpp`. The runtime tuning UI is implemented inline in `index.html`; the bundled files were never `<link>`-ed or `<script>`-ed by any HTML or imported by any JS module. Removes ~30 KB from the plugin binary and eliminates a recurring footgun where editors of `tuning-panel.js` would silently modify dead code.
- **HIGH-02:** Added a `syncTuningPresetToCustom (juce::AudioProcessorValueTreeState&)` helper near the JSON array helpers and replaced 5 verbatim copies of the `setValueNotifyingHost(... kCustomTuningPresetIndex ...)` block in `PluginEditor.cpp` (`setTuningIntervals`, `setSingleInterval`, `loadScalaFile` success branch, `loadEmbeddedTuning`, `applyGeneratedScale`). One source of truth for the "force `tuningPreset` to Custom for persistence" idiom.
- **HIGH-03:** Replaced 5 ad-hoc `name.replace("\"", "\\\"")` JSON-string-escapes in `PluginEditor.cpp` (`getUserWavetableList`, `importUserWavetable`, `importUserWavetableData`, `getActiveOscInfo`, `saveEditedWavetable`) with `juce::JSON::toString` calls. Also fixes a latent bug where wavetable names containing backslashes, tabs, or control characters would produce malformed JSON.

### Verification
- Release build: `ninja O-Prism_VST3 O-Prism_AU` clean.
- AU validation: `auval -v aumu OuPr OuDv` — PASSED.
- AU cache cleared and fresh binaries installed to `~/Library/Audio/Plug-Ins/{VST3,Components}/` per project CLAUDE.md.
- Visual smoke: tuning tab renders, library list, generators, custom-cents editor, Scala load — all functional after dead-WebView purge. Wavetable name display unchanged in dropdown.
- No APVTS schema changes — existing sessions/presets load unchanged.

### Technical Notes
- Phase 1 of `/simplify` workflow audit (see `plugins/O-Prism/.planning/SIMPLIFICATION-AUDIT.md`). Phase 2 (HIGH-04..07, MEDIUM-risk) and Phase 3 (MEDIUM/LOW) candidates remain; run `/simplify-phase2 O-Prism` and `/simplify-phase3 O-Prism` for the deferred sweeps.
- Version bump rationale: PATCH (1.17.0 → 1.17.1) — internal refactor + dead-code purge, no parameter or feature changes.

## [1.17.0] - 2026-04-26

### Added
- **adds VST3 Note Expression microtonal support for Dorico** (per O-Lyrica 2.3.0 reference shape). O-Prism now responds to Dorico's per-note tuning messages (`kTuningTypeID` Note Expression events), enabling correct microtonal playback of quarter-tones, third-tones, and arbitrary tuning deltas authored in Dorico's tonality system. End users must set Microtonality to "VST3 Note Expression" on the assigned Dorico expression map.
- **Shared `note-expression` module adoption** (`modules/tuning/note-expression` v1.0.0).

### Technical Notes
- **Composition with TuningEngine:** `PrismVoice::startNote` queries `TuningEngine::getFrequency(midi)`, then composes Dorico's NE delta via `applyPendingTuning(table, midi, freq)` before `glide.setTarget()` and per-oscillator `setFrequency()` calls. `currentFrequency` is the multiplicative root for `freqA = currentFrequency * pow(2, ...)`, `freqB = currentFrequency * pow(2, ...)`, and `subOsc.setFrequency(currentFrequency)` — applying NE before these multiplications is mathematically correct (D-10).
- **Files modified:** `Source/PluginProcessor.{h,cpp}`, `Source/PrismVoice.{h,cpp}`, `CMakeLists.txt`.
- **Version bump rationale:** MINOR (1.16.1 → 1.17.0) — new user-visible feature, backward compatible, no preset impact.

## [1.16.0] - 2026-04-11

### Added
- **Factory preset library: 96 presets across 10 categories** (`OuariconPresetManager.h`, `FactoryPresets.h/cpp`, `PluginProcessor.h/cpp`, `PluginEditor.cpp`, `index.html`). Full preset system with persistent in-plugin browser. Categories: Pads (18), Drone (12), Lead (12), Bass (10), Pluck (10), Harmonic (10), Keys (8), Sequence (8), FX (5), Percussion (3). Presets stored as JSON under `~/Library/O-Prism/Presets/Factory/{Category}/` on first run; user presets go in `User/`. Preset browser lives in the header bar (centered between the title and subtitle) so it's accessible from every tab — click the preset display to open a 2-column categorized picker; prev/next arrows step through the flat list; ★ saves a user preset.
- **Tuning preservation across preset switches**. New `excludedParameterIds` list on `OuariconPresetManager` — parameters in the list are never written to preset JSON and never overwritten on load. O-Prism excludes all 7 tuning parameters (`tuningPreset`, `tonic`, `masterTune`, `octaveStretch`, `pitchBendRange`, `glideMode`, `glideTime`), so switching presets leaves the active tuning/tonic/scale intact. This matches the requirement that tuning is a global setting, independent from sound design.

### Technical Notes
- Domain: Persistence + UI (new subsystem)
- Preset format: JSON with `parameters` (normalized APVTS values), `category`, `name`, `plugin`, `factory`, `version`. Factory presets are written once on first construction (`factoryPresetsExist()` guards re-initialization).
- Preset completeness: every factory preset writes every non-excluded parameter (built via `completeBase()` → category archetype → per-preset overrides), so switching presets is fully deterministic — no leftover state from the previous patch.
- Mod matrix authoring: each preset uses 2–3 mod slots minimum so nothing is a static snapshot. Common routings: velocity→filter cutoff, LFO1→OscA position (pads), AmpEnv→pitch (FX), mod wheel→LFO1 rate (leads).
- Archetypes per category share a parameter signature but each preset overrides ~10–15 distinctive params (wavetable pick, filter shape, envelope timing, FX mix). The archetype+override pattern keeps the 96 definitions maintainable in ~1500 lines of data.
- Header-bar UI: `position: absolute` preset menu floats over tab content at `top: 34px` with a fixed 540px width — survives tab switches without re-rendering. Uses the same `Juce.getNativeFunction` plumbing as the tuning panel.
- Category taxonomy and preset count sourced from cross-synth research (Serum, Vital, Pigments, Surge XT, Ableton Wavetable). 96 sits in the boutique-synth sweet spot — more than Vital's free tier (~75) and Ableton Wavetable (~130), less than Serum/Pigments (~500+).

## [1.15.0] - 2026-04-11

### Changed
- **Independent per-filter envelope depth** (`PluginProcessor.cpp`, `PrismVoice.cpp/h`, `PrismParamIds.h`, `index.html`). Split the shared `filtEnvDepth` parameter into two independent parameters, `filtAEnvDepth` and `filtBEnvDepth`, so Filter A and Filter B can be modulated by the filter envelope with their own depth/polarity. Both parameters keep the original range (-1..1, default 0). UI replaces the single "Depth" knob in the Filter Envelope section with two knobs labelled "Dep A" and "Dep B".

### Technical Notes
- Domain: DSP + UI (parameter split)
- Motivation: previous behavior forced both filters to track the filter envelope with the same depth and sign, preventing common patches like envelope-opening LP on Filter A while Filter B stays static (or moves inversely). Two depths give the standard Serum/Vital dual-filter modulation flexibility.
- DSP change at `PrismVoice.cpp` cutoff computation: `modulatedCutoffA = baseCutoffA * pow(2, filtEnvVal * filtAEnvDepth * 4)` and `modulatedCutoffB = baseCutoffB * pow(2, filtEnvVal * filtBEnvDepth * 4)`. Previously both used the single `filtEnvDepth`.
- Breaking for existing sessions: the `filtEnvDepth` parameter ID has been removed. Sessions/presets that stored a non-zero value will reset both new params to their default 0 on load (APVTS silently ignores the unknown key). To preserve the old patch, set `filtAEnvDepth` and `filtBEnvDepth` to the previous depth value.
- `allSliderIds` in `PrismParamIds.h` now lists 6 filter-envelope params instead of 5 (auto-attach stays correct — no editor code changes needed).

## [1.14.0] - 2026-04-11

### Added
- **Per-LFO free-running mode** (`PluginProcessor.cpp`, `PrismVoice.cpp`, `index.html`). New `lfo1FreeRun`..`lfo4FreeRun` bool parameters (default `false`). When enabled, an LFO's phase continues across note boundaries instead of resetting on note-on. Each LFO gains a "Retrig / Free Run" toggle button in its section header (adjacent to the existing Free/Sync rate-mode toggle).

### Technical Notes
- Domain: DSP + UI (feature addition)
- Architecture: 4 shared phase accumulators (`OPrismAudioProcessor::globalLfoPhase`) advance once per block in `processBlock` after `renderNextBlock`, using the same sync-aware rate calculation as voices. Each voice queries `getGlobalLfoPhase(i)` at the start of its sample loop and, when that LFO's `FreeRun` is enabled, copies the global phase into its local `LFO` via the new `setPhase()` accessor. All 16 voices read the same global phase → phase-locked across the voice pool, which means free-running is coherent under polyphony (not just for held monophonic notes). Without this, newly-allocated or stolen voices would start at phase 0 even when other voices are mid-cycle.
- Voice also skips `lfo[N].reset()` in `startNote` when `lfoNFreeRun` is on, so retriggered voices preserve their local state between the block-start sync writes.
- Default `false` = zero behavior change for existing presets/sessions.
- Tempo-sync compatible: the global phase advance uses the same `kDivBeats` table and `Sync`/`Division` params as `PrismVoice::renderNextBlock`, so switching between Free/Sync rate modes while Free Run is active doesn't break phase continuity.
- UI labels deliberately chosen to avoid collision with the pre-existing "Free"/"Sync" rate-mode toggle: "Retrig" (default, phase resets on note-on) vs "Free Run" (active, phase continues).

## [1.13.5] - 2026-04-11

### Changed
- **Code quality: extracted custom tuning preset index magic number** (`PrismParamIds.h`, `PluginEditor.cpp`). Introduced `PrismParamIds::kCustomTuningPresetIndex = 10` to replace the hardcoded `10.0f` literal used in 5 `setValueNotifyingHost` call sites that sync APVTS to the Custom tuning slot (setCustomTuning, setSingleInterval, loadScalaFile, applyTuningByName, applyGeneratedScale). The constant documents its coupling to the `tuningPreset` choice StringArray in `PluginProcessor::createParameterLayout()`, reducing the risk of silent drift if preset ordering ever changes.

### Technical Notes
- Domain: Code quality (refactoring)
- Root cause: Magic number repeated across 5 call sites with no named reference to the `tuningPreset` choice array. If a new built-in tuning were inserted before "Custom" in the StringArray, every site would need manual updating — the constant centralizes that coupling.
- Zero behavior change. `static_cast<float>(10)` is bit-identical to `10.0f`.
- Note: user request specified "3 locations" but code inspection found 5 — all 5 were updated for consistency.

## [1.13.4] - 2026-04-11

### Changed
- **DSP perf: hoisted key tracking `std::pow` out of sample loop** (`PrismVoice.cpp`). Filter A and B key-tracking were calling `std::pow(2.0, (filtKeyTrack * (currentMidiNote - 60)) / 12.0)` on every sample, even though `currentMidiNote`, `filtAKeyTrack`, and `filtBKeyTrack` are all constant within a render block. Replaced with two block-scoped `const double` multipliers (`keytrackMultiplierA`/`keytrackMultiplierB`) computed once before the sample loop, then applied per-sample as simple multiplications. Gated on `> 0.001f` (skips `pow` entirely when key tracking is disabled, resolving to multiply-by-1.0).

### Technical Notes
- Domain: DSP (performance)
- Root cause: Per-sample `std::pow` call on values that never change within a block. At typical buffer sizes (128–512 samples) this is 2 redundant transcendentals × buffer_size × active_voices every processBlock.
- Zero audible change — algebraic identity. Output is bit-identical to v1.13.3 (multiplication is commutative/associative for the same operand).
- Parallels the same-block hoisting pattern used for `filtEnvVal * filtEnvDepth` cutoff modulation, which remains per-sample (correctly — filter envelope is sample-varying).

## [1.13.3] - 2026-04-10

### Fixed
- **WebView event listener leaks**: Document- and window-level listeners were being attached without cleanup paths, so they persisted for the lifetime of the page and could accumulate if their host scopes ever re-ran.
  - **`wavetable-editor.js`**: `document.keydown`, `window.resize`, and `window.mouseup` (harmonic mouse-up) were bound inside `bindEvents()` as anonymous handlers and never removed. Moved them into new `bindGlobalListeners()` / `unbindGlobalListeners()` functions that run on `onTabActivated()` / `onTabDeactivated()`, guarded by a `globalListenersBound` flag. Handlers are now stored as module-level refs so they can be removed by identity.
  - **`tuning-panel.js`**: `setupRefPitchKnob()` attached `document.mousemove` and `document.mouseup` as inline anonymous arrows. Converted to instance-stored refs (`_refPitchMouseMove`, `_refPitchMouseUp`) and added a `destroy()` method that detaches them for clean teardown when the panel is replaced.
  - **`index.html` (inline tuning IIFE, ~line 2823)**: `document.mousemove` and `document.mouseup` on the A4 reference-pitch knob were anonymous. Converted to named handlers (`refPitchMouseMoveHandler`, `refPitchMouseUpHandler`) and registered a `window.__prismTuningCleanup()` hook that detaches them, giving any future teardown path a way to prevent accumulation across re-inits.

### Technical Notes
- Domain: UI (WebView)
- Root cause: Global-scope (`document`/`window`) listeners attached as anonymous functions with no removal path. While the JUCE WebView reloads fresh on each editor open (so leaks don't currently persist across plugin instances), the pattern was fragile — any future re-activation logic or UI rebuild would have caused real accumulation. This change makes every such listener removable by identity.
- No parameter changes, no DSP changes — behavior is byte-identical. Element-scoped listeners (on knob/canvas nodes inside the container) are left untouched since they die with their DOM nodes when the container is cleared.
- Note: `tuning-panel.js` is not currently imported by `index.html` (the live tuning UI is inlined), but was fixed preemptively so the pattern is correct if the module is wired in later.

## [1.13.2] - 2026-04-10

### Fixed
- **Reference pitch (A4) knob sync**: The tuning panel's reference pitch knob was desynced from the backend master tune parameter in two ways:
  1. On init, the knob hardcoded 440 Hz instead of fetching the actual `masterTune` value from the backend — the UI showed 440 even when a saved session had a different value.
  2. On mousedown, the drag baseline (`startValue`) was captured once at setup and never refreshed, so after any external parameter change (preset load, automation, undo) subsequent drags jumped relative to a stale baseline.

  Fix: `loadInitialState()` now calls `getMasterTune` and updates the knob UI via a new `updateRefPitchKnobUI()` method. The current value is mirrored on `this.masterTune`, which `mousedown` reads to set a fresh `startValue` on every drag (`tuning-panel.js`).

### Technical Notes
- Domain: UI (WebView)
- Root cause: Drag-baseline closure captured once at `setupRefPitchKnob()` time and UI init didn't query backend state
- No parameter changes — full backward compatibility

## [1.13.1] - 2026-04-10

### Fixed
- **Parallel filter routing +6dB gain inflation**: Parallel mode (Filter A + B) summed both filters at unity, producing ~2x the level of serial mode (A → B). Added 0.5x scaling to the parallel sum so both routing modes output at matched levels.

### Changed
- **Pitch mod cleanup**: Removed redundant `* 12.0 / 12.0` no-op from `pitchModRatio` calculation and replaced `std::pow(2.0, x)` with `std::exp2(x)` for clarity (`PrismVoice.cpp:429`). Zero behavior change — algebraic identity.

### Technical Notes
- Domain: DSP
- Root cause: Uncompensated additive sum in parallel filter path (`PrismVoice.cpp:601-602`)
- No parameter changes — full backward compatibility

## [1.13.0] - 2026-04-09

### Changed
- **Reorder FX chain**: Moved reverb from last to second-last position in the effects chain. New order: Distortion → Chorus → Delay → Reverb → EQ. EQ is now the final stage for post-reverb tonal shaping.
- **Effects tab UI**: Reordered to match signal chain — reverb now appears directly above EQ at bottom of effects tab.

### Technical Notes
- Domain: DSP + GUI
- No parameter changes — full backward compatibility
- Presets load identically; only processing order changed

## [1.12.1] - 2026-04-09

### Fixed
- **Reverb buzzing**: `tankFeedbackA`/`tankFeedbackB` were local variables in `process()`, reset to zero every buffer call. The Dattorro figure-8 cross-feedback was broken at buffer boundaries (~86 Hz discontinuity at 512-sample buffers). Moved to member variables for correct inter-buffer persistence.
- **Incorrect output tap formula**: Only 5 taps per channel with wrong delay line sources and reused tap positions. Replaced with full Dattorro Table 1 output: 7 taps per channel from correct delay lines and allpass diffuser nodes. Added `read()` method to `Allpass` struct for diffuser taps.
- **Static decay diffusion 2 coefficient**: Second decay diffuser used fixed `0.7f` instead of the Dattorro decay-dependent formula `decay² × 0.5 + 0.15`. Now updates dynamically with the Size parameter for natural decay character.
- **Per-sample `scaledDelay()` in audio loop**: `tankDelayA2` and `tankDelayB2` read positions were recomputed every sample via float division. Precomputed as `delayA2len`/`delayB2len` in `prepare()`.

### Technical Notes
- Domain: DSP
- Root cause: v1.12.0 Dattorro implementation had local feedback state and incomplete output tap network
- No parameter changes — full backward compatibility

## [1.12.0] - 2026-04-08

### Changed
- **Dattorro plate reverb**: Replaced stock `juce::dsp::Reverb` (Freeverb/Schroeder-Moorer) with a full Dattorro plate reverb implementation. Figure-8 tank topology with 4-stage input diffusion, cross-fed parallel decay paths, one-pole damping filters, and multi-tap stereo output. All delay lengths scaled from the original 29761 Hz reference rate.

### Added
- **Reverb modulation controls**: Two new parameters — `reverbModDepth` (0-100%, default 30%) and `reverbModRate` (0.1-5.0 Hz, default 1.0 Hz). LFO modulates tank delay lines with 90-degree phase offset between left and right paths for lush stereo movement characteristic of plate reverbs.

### Technical Notes
- Domain: DSP + GUI
- Dattorro reference: "Effect Design Part 1: Reverberator and Other Filters", J. Audio Eng. Soc., 1997
- Custom allpass, delay line, and one-pole filter structs (no heap allocation in audio thread)
- Existing parameters (Size, Damp, Pre-Dly, Mix) preserved with same IDs — full backward compatibility
- Size maps to tank decay coefficient (0.0-0.98), Damp maps to one-pole LPF coefficient
- No breaking parameter changes — existing presets load without issue

## [1.11.0] - 2026-03-09

### Added
- **Oscillator warp modes**: 4 post-wavetable-lookup warp algorithms applied per-unison-voice for maximum richness:
  - **Sync** — Hard self-sync with dual phase accumulators. Slave runs at up to 4x master frequency, hard-resets on master wrap. Creates classic formant-shifting buzz.
  - **Bend** — Asymmetric phase distortion via `pow(phase, exponent)` where exponent ranges 1-4. Shifts harmonics through nonlinear phase remapping (Casio CZ-style).
  - **FM** — Phase modulation from the other oscillator's previous sample output. Safe cross-routing allows mutual FM without ordering dependency.
  - **Window** — Windowed sync: same as Sync but with `sin(pi * masterPhase)` amplitude envelope per cycle, smoothing reset discontinuities for cleaner formant character.
- **New parameters**: `oscAWarpType` / `oscBWarpType` (Choice: Off, Sync, Bend, FM, Window) and `oscAWarpAmt` / `oscBWarpAmt` (Float 0-1) per oscillator.
- **Mod matrix destinations**: `OscA Warp` and `OscB Warp` added as modulation targets, enabling LFO/envelope-driven warp amount sweeps.

### Technical Notes
- Domain: DSP + GUI
- Per-voice FM cross-routing uses 1-sample delay (mono sum of other osc's stereo output) for stable mutual modulation
- Sync ratio range: 1x-4x (warp amount 0-100%)
- Bend exponent range: 1.0-4.0
- No breaking parameter changes — full backward compatibility with existing presets

## [1.10.0] - 2026-03-08

### Added
- **Wavetable Editor** (5th tab): Per-frame harmonic bar editing with real-time iFFT preview. Canvas-based frame strip with click/shift+click/ctrl+click multi-selection. Osc A/B toggle to edit either oscillator's table. Configurable bin count (32/64/128/256). Frame operations: Normalize (per-frame/global), Fade Edges, Reverse Audio, Reverse Order, Smooth (6dB/oct spectral rolloff). Save edited tables as new user wavetables. Undo/redo support (Ctrl+Z / Ctrl+Shift+Z, max 50 entries). DPR-aware canvas rendering for Retina displays.
- **Per-frame mipmap regeneration**: `WavetableGenerator::generateMipmapsForFrame()` regenerates all 10 mipmap levels for a single frame (~0.05ms vs ~12ms for full table), enabling real-time harmonic editing without audio glitches.
- **WavetableEditor C++ class**: Deep-copy working table management, FFT-based harmonic analysis with phase preservation, and 5 frame operations. Editor points oscillator at working copy via atomic pointer for live preview.
- 8 new native functions for WebView ↔ C++ communication: `startWavetableEditor`, `stopWavetableEditor`, `getEditorFrameWaveform`, `getFrameHarmonics`, `setFrameHarmonics`, `applyFrameOperation`, `saveEditedWavetable`, `getAllEditorFrameWaveforms`.

### Technical Notes
- Domain: Mixed (DSP + GUI)
- Milestone: add-wavetable-editor
- No new APVTS parameters — editor uses native functions for all state
- Full backward compatibility — no preset or parameter changes

## [1.9.0] - 2026-03-08

### Added
- **Custom wavetable import from .wav files**: FFT-based analysis slices audio into 2048-sample frames (up to 256 frames), builds band-limited mipmap hierarchy, and registers as a selectable user wavetable. Follows Serum's FFT 2048 import standard — short files produce fewer frames, long files truncate at 256 frames. Supports WAV, AIFF, FLAC via JUCE AudioFormatManager.
- **Drag-and-drop .wav import**: Drop audio files directly onto oscillator A or B canvas in the WebView UI. Files are read via HTML5 FileReader, base64-encoded, and decoded in C++ for FFT processing.
- **Persistent user wavetable storage**: Imported wavetables saved as 32-bit float WAV files in `~/.ouaricon/wavetables/` — survive sessions and plugin restarts. Loaded on plugin construction.
- **User wavetable management modal**: View and delete imported wavetables from the UI. Deletions auto-clear any active oscillator overrides.
- **User wavetable state persistence**: Active user table selections saved/restored in plugin state via `getStateInformation`/`setStateInformation` (backward compatible — old presets load without user tables).
- **New C++ classes**: `WavetableImporter` (FFT import pipeline), `UserWavetableManager` (persistent storage + registry). Non-APVTS override architecture preserves factory parameter range (0-27) for full backward compatibility.

## [1.8.1] - 2026-03-06

### Fixed
- **Broken oscillator & tuning visualizations**: `bindLfoSync()` used the old JUCE API `syncState.addListener({handleToggleStateChange})` instead of JUCE 8's `syncState.valueChangedEvent.addListener()`. The `TypeError` halted the ES module, preventing all subsequent code (WavetableDisplay, tuning system) from initializing. Introduced in v1.4.0 when tempo-synced LFO rates were added. Also fixes LFO sync toggle not reflecting state changes from DAW automation.

## [1.8.0] - 2026-03-05

### Added
- **Master stereo width control**: New `stereoWidth` parameter (0.0–2.0, default 1.0) applies mid-side processing after the effects chain and before master volume. 0.0 = mono, 1.0 = normal stereo, 2.0 = extra wide. Formula: `mid = (L+R)*0.5, side = (L-R)*0.5, L = mid + side*width, R = mid - side*width`. Uses per-sample smoothing to prevent zipper noise. Mono buffer fallback for single-channel hosts.

## [1.7.0] - 2026-03-05

### Changed
- **3-voice ensemble chorus**: Replaced `juce::dsp::Chorus` (single-voice) with custom `EnsembleChorus` engine. Three independent delay lines with staggered center delays (5ms, 7ms, 9ms), each modulated by sine LFOs at slightly different rates (1.0x, 0.93x, 1.07x) with 120-degree phase offsets. Equal-power stereo panning spreads voices across the stereo field (L/C/R at -0.6/0.0/+0.6). Max LFO modulation depth of 2ms. Wet gain normalized by 1/sqrt(3) for consistent output level. Same `chorusRate`, `chorusDepth`, `chorusMix` parameters — no preset breakage.

## [1.6.0] - 2026-03-05

### Added
- **Velocity curve parameter**: New `velocityCurve` choice parameter with 4 modes — Linear (default, unchanged behavior), Soft (sqrt curve, more dynamic range at low velocities), Hard (squared curve, requires harder hits), and Fixed (always full velocity regardless of key strike). Curve transformation applied in `startNote()` so `noteVelocity` is already curved before use in `renderNextBlock()`. Fully DAW-automatable.

## [1.5.0] - 2026-03-05

### Changed
- **Stereo noise generator**: `NoiseGenerator` now produces independent noise per channel via `getNextSampleStereo()`. White and Digital types use separate PRNG instances (randomL/randomR). Pink noise has independent Paul Kellet filter states per channel (b0L/b1L/b2L, b0R/b1R/b2R). Brown noise has independent integrator states. Vinyl has independent bandpass filters and crackle events per channel. Wind shares the LFO (coherent spectral sweep) but uses independent brown noise sources and lowpass filter states per channel. Previously a single mono sample was added identically to both L and R — now decorrelated noise provides true stereo width.

## [1.4.0] - 2026-03-05

### Added
- **Tempo-synced LFO rates**: Each of the 4 LFOs now has a Sync toggle and note Division selector. When Sync is enabled, LFO rate is calculated from host BPM instead of the free-running Hz knob. 18 note divisions available: straight (1/1 through 1/32), dotted (1/1D through 1/32D), and triplet (1/1T through 1/32T). BPM is read from the DAW transport via `getPlayHead()->getPosition()->getBpm()`. 8 new APVTS parameters: `lfo1Sync`, `lfo1Division`, `lfo2Sync`, `lfo2Division`, `lfo3Sync`, `lfo3Division`, `lfo4Sync`, `lfo4Division`. UI shows Free/Sync toggle per LFO — when synced, the rate knob hides and division dropdown appears.

## [1.3.0] - 2026-03-05

### Added
- **Pitch modulation destination**: Added "Pitch" as the 23rd mod destination in the modulation matrix. Routes any source (LFO, envelope, velocity, mod wheel, etc.) to pitch for vibrato, pitch envelopes, and velocity-to-pitch effects. Applied as a semitone offset (±12 semitones at full modulation) multiplied into oscillator and sub-oscillator frequency calculations.

## [1.2.2] - 2026-03-05

### Changed
- **Cached PrismVoice APVTS pointers**: Cache all 50 `std::atomic<float>*` parameter pointers once in `setAPVTS()` instead of performing string-based hash map lookups via `getRawParameterValue()` every audio block. `renderNextBlock()` (44 reads) and `startNote()` (24 reads) now do direct atomic loads. At 8 voices, eliminates ~352 hash map lookups per block.

## [1.2.1] - 2026-03-05

### Fixed
- **Report correct latency from distortion oversampling**: `DistortionProcessor` uses 2x oversampling which introduces latency, but `prepareToPlay()` called `setLatencySamples(0)`. Now reads `oversampling.getLatencyInSamples()` after preparing the distortion processor and reports it to the host so DAWs can apply proper delay compensation.

## [1.2.0] - 2026-03-05

### Changed
- **Cached ModulationMatrix APVTS pointers**: Cache all 64 `std::atomic<float>*` parameter pointers once in `setAPVTS()` instead of constructing 16 prefix strings and performing 64 hash map lookups every `processBlock` call. `updateFromAPVTS()` now does 64 direct atomic loads with zero string allocation or map traversal.

## [1.1.9] - 2026-03-04

### Changed
- **Per-block oscillator tuning reads**: Moved `oscACoarse`, `oscAFine`, `oscBCoarse`, `oscBFine` APVTS reads from per-sample to per-block in `PrismVoice::renderNextBlock`. Precompute pitch ratios (`std::pow`) once per block instead of every sample — eliminates 4 atomic loads and 2 `std::pow` calls per sample per voice.

## [1.1.8] - 2026-03-04

### Changed
- **SVFFilter coefficient caching**: Added dirty-flag to `SVFFilter` so `updateCoefficients()` (which computes `std::tan()`) only runs when cutoff or resonance actually change. Previously `setCutoff()` and `setResonance()` each triggered a full recompute — 8 `std::tan()` calls per sample per voice. Now deferred to `processSample()` with value-change detection: 2x reduction when modulated, zero cost when static.

## [1.1.7] - 2026-03-04

### Removed
- **Deprecated compatibility stubs**: Removed `connectMTSClient()` (always returned false with a DBG message) and dual-arg `loadScalaFile(File&, File&)` (ignored second argument, delegated to single-arg overload). Neither had any callers.

## [1.1.6] - 2026-03-04

### Changed
- **JSON array helpers**: Extracted `toJsonArray` (template with lambda) and `toJsonFloatArray` (strided raw pointer) helpers in PluginEditor.cpp — replaced 11 instances of manual `"[" + for-loop + "]"` JSON string building across `addNativeFunctions()` and `timerCallback()`

## [1.1.5] - 2026-03-04

### Changed
- **Shared math constants**: Consolidated `kPi`, `kTwoPi`, `kHalfPi` definitions from 8 source files into a single `dsp/MathConstants.h` header. Removed 10 duplicate `static constexpr` locals across WavetableOscillator, SubOscillator, NoiseGenerator, DistortionProcessor, PrismVoice, SVFFilter, WavetableFactory, and WavetableGenerator.

## [1.1.4] - 2026-03-04

### Removed
- **Dead parameter**: Removed unused `polyphony` APVTS parameter — was defined in `createGlobalParameters()` and bound in UI footer but never read by processBlock or voice management. Synth always uses 16 voices. Removed from PluginProcessor.cpp, PrismParamIds.h, and WebView UI footer.

## [1.1.3] - 2026-03-04

### Removed
- **Dead code**: Removed unused `prevPhase` variable in LFO.cpp — was assigned from `phase` but never read

## [1.1.2] - 2026-03-04

### Removed
- **Dead code**: Removed unused `activeNotesMutex` from PluginProcessor — note tracking already uses lock-free `std::atomic<bool>` array, the mutex was declared but never locked anywhere

## [1.1.1] - 2026-03-04

### Changed
- **Knob visual overhaul**: Replaced all 63 knobs from CSS conic-gradient rotary style to SVG vine-arc style (matching O-Detune). Green vine stroke (#5a7a6a) animates around a tan track with smooth requestAnimationFrame interpolation. Three sizes: standard (52px), small (44px, footer), large (64px, A4 ref pitch). Added mouse wheel support and double-click reset to all knobs.

## [1.0.1] - 2026-03-03

### Fixed
- **Sticky unison knobs**: Osc A/B Unison knobs required ~25px of drag to change by one step, making them feel stuck. Added adaptive drag sensitivity — discrete parameters (≤16 steps) now require ~8px per step instead. Continuous knobs are unaffected.

## [1.0.0] - 2026-02-23

### Breaking Changes
- Removed `lfo1Depth`, `lfo2Depth`, `lfo1Dest`, `lfo2Dest` APVTS parameters (replaced by modulation matrix)
- Presets saved with v0.12.0 will lose LFO depth/destination settings on load; re-create them as mod matrix routes

### Added
- **16-slot modulation matrix** with per-sample evaluation in each voice
- 9 modulation sources: None, LFO1, LFO2, AmpEnv, FilterEnv, Velocity, NoteNum, ModWheel, Aftertouch
- 21 modulation destinations: None, OscA/B Position, FiltA/B Cutoff, FiltA/B Resonance, Osc Mix, Sub Level, Noise Level, LFO1/2 Rate, OscA/B Detune, OscA/B Pan, Reverb/Delay/Chorus/Dist Mix, Master Vol
- Each slot has: source selector, destination selector, bipolar amount (-100% to +100%), on/off toggle
- 64 new APVTS parameters (4 per slot x 16 slots), all fully DAW-automatable
- MIDI ModWheel (CC1) and Channel Aftertouch captured as global mod sources
- New "Mod" tab in WebView UI with interactive routing list (dropdowns + sliders)
- `ModulationMatrix` DSP class (`Source/dsp/ModulationMatrix.h/.cpp`) with fixed-size arrays for zero-allocation audio-thread operation

### Changed
- LFO sections in Synth tab now show Rate + Shape only (routing moved to Mod tab)
- Filter resonance now modulatable per-sample via mod matrix (previously static per-block)
- Pan modulation now computed per-sample when mod routes target OscA/B Pan

### Technical Notes
- Mod matrix routes evaluated per-sample inside `PrismVoice::renderNextBlock` for click-free modulation
- Source values computed once per sample, then all 16 slots iterated (early-out for disabled/None slots)
- Cutoff modulation uses multiplicative octave-scaling: `cutoff * pow(2, modOffset * 4)` matching the filter envelope pattern
- Additive modulation for position/level/pan destinations, clamped to valid ranges
- Processor stores ModWheel/Aftertouch as `std::atomic<float>`, read by voices each sample

## [0.12.0] - 2026-02-24

### Added
- **LFO system** with 2 independent per-voice LFOs for smooth per-sample modulation
- LFO1 hardcoded to modulate Osc A wavetable position, LFO2 hardcoded to modulate Filter A cutoff
- Each LFO has Rate (0.01–20 Hz, skewed), Shape (Sine/Triangle/Saw/Square/S&H), Depth (0–100%), and Dest selector
- 8 new APVTS parameters: `lfo1Rate`, `lfo1Shape`, `lfo1Depth`, `lfo1Dest`, `lfo2Rate`, `lfo2Shape`, `lfo2Depth`, `lfo2Dest`
- Generic reusable `LFO` DSP class (`Source/dsp/LFO.h/.cpp`) with phase accumulator design — ready for future modulation matrix
- Dest parameters included as Choice params (Osc A Pos / Osc B Pos / Filt A Cut / Filt B Cut / Pitch) for future routing
- WebView UI: LFO 1 and LFO 2 sections in Synth tab with rate knobs, shape/dest dropdowns, and depth knobs

### Technical Notes
- LFO modulation applied per-sample inside `PrismVoice::renderNextBlock` for click-free smooth modulation
- LFO1 applies additive modulation to wavetable position: `pos + lfoVal * depth`, clamped [0,1]
- LFO2 applies multiplicative modulation to filter cutoff: `cutoff * pow(2, lfoVal * depth * 4)` — same pattern as filter envelope
- LFOs reset phase on note-on for consistent attack character
- S&H shape triggers new random value on phase wrap

## [0.11.0] - 2026-02-23

### Added
- Expanded factory wavetable library from 4 single-frame tables to 28 multi-frame wavetables across 5 categories
- **Analog** (3 new): PWM Sweep, Supersaw, Sync Sweep (32 frames each)
- **Digital** (5 new): FM E.Piano, FM Bell, FM Metallic, Wavefold, Bitcrush (32 frames each)
- **Formant** (4 new): Vowel Morph (64 frames), Choir Pad (48 frames), Vocal Lead (32 frames), Formant Filter (32 frames)
- **Spectral** (6 new): Harmonic Series, Spectral Tilt, Odd Harmonics, Harmonic Stretch, Comb Sweep, Prism Spectrum (32 frames each)
- **Organic** (6 new): Breath, Plucked String, Church Bell, Organ Sweep, Wind, Filtered Noise (16-32 frames each)
- Categorized wavetable dropdown menus with optgroup sections
- WavetableFactory class for procedural multi-frame table generation
- All tables generated procedurally with deterministic RNG seeds

### Changed
- Wavetable selector range expanded from 0-3 to 0-27
- Position knob now sweeps through multiple frames per table for musically useful morphing
- Original 4 tables (Saw, Square, Triangle, Sine) preserved at indices 0-3 for preset compatibility

## [0.9.2] - 2026-02-18

### Fixed
- **Stereo filter distortion**: Mono filter + stereo balance reconstruction caused full-wave rectification on left channel and 3x amplification on right channel during negative signal excursions. All waveforms were severely distorted (sine sounded like square). Replaced with true stereo filter processing using independent L/R filter instances.
- **Wavetable selection mapping**: oscATable/oscBTable parameter range was [0, 15] but only 4 factory tables exist. UI dropdown normalized values mapped incorrectly — selecting Square or Triangle both loaded the Sine table. Fixed parameter range to [0, 3] matching the 4 factory waveforms.

## [0.9.1] - 2026-02-18

- Initial release with tuning panel v2.0.0
