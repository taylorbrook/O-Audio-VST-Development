# Changelog — O-simpleGrain

All notable changes to this plugin are documented here.
Format loosely follows [Keep a Changelog](https://keepachangelog.com/).

## [2.1.2] - 2026-12-22

### Fixed

- **Stealing a voice no longer clicks.** With all eight notes sounding or releasing, the next note cut the stolen note's whole cloud in one sample. The old cloud now fades out over 5 ms under the new note, with its own envelope and velocity. This covers Cloud and Pulsar mode, the envelope switched off, and a voice stolen again while the last cloud is still fading. The new note itself, its level and the grain count are the same as in 2.1.1. Nothing is allocated on the audio thread.
- **Sounds keep their quality when the session rate differs from the file's.** A file was converted to the session rate without a filter. A 44.1 kHz sound in a 48 kHz session gained false tones (a 15 kHz partial came with one at 18.9 kHz, 19 dB down) and lost treble (−2.8 dB at 18 kHz), and a 96 kHz file in a 48 kHz session folded everything above 24 kHz back at full level. Files now go through the band-limited converter from O-GranulatorInstrument (own copy, `Source/dsp/KaiserResampler.h`): false tones and folded content are below −97 dB, and the treble is flat to 0.9 of the lower Nyquist.
- A file that is still converting when the host changes the sample rate is converted again at the new rate, and the host's reload can no longer put the previous built-in back over it.
- One invalid (NaN) sample in a float file no longer reaches the converted source.

### What you may hear

- In sessions at 44.1 kHz, nothing changes in the built-in sounds and factory lessons: they are bit-identical to 2.1.1 as long as no voice is stolen.
- At 48 and 96 kHz the lessons keep their level (within 0.01 dB) and everything below 8 kHz (within 0.1 dB). The only differences are more treble in the source (+0.1 dB at 8–12 kHz, +0.7 dB at 12–16 kHz, +1.5 to +2.1 dB at 16–20 kHz) and the missing false tones.
- Loading takes a little longer: about 25–40 ms for a built-in at 48 or 96 kHz (was 3–5 ms), about 0.07 s for 10 s at 44.1 kHz and 0.3 s for 10 s at 192 kHz (CPU time, Apple silicon). A sound already at the session rate is not converted and loads as fast as before.

### Unchanged

- Parameters, presets, saved sessions, source length, and the position each grain reads from (including the 2-sample lag the old converter had).

### Testing

- New `tests/steal-resample-gate`: 82 checks, 0 failures; the same gate against 2.1.1 fails 41. Its render dump and `compare.py` compare every lesson with every built-in sound at 44.1, 48 and 96 kHz, and eight steal cases, between two versions.
- Clicks at a steal, measured above 4 kHz against the level before it: −18.4 dB before, −97.1 dB now (held notes); −25.6 before, −86.8 now (releasing notes); −59.6 before, −74.0 now (Pulsar).
- rt-gate: 0 allocations in processBlock over all steal runs. preset-library-gate: 0 FAIL. render-harness: the same 2 failures as 2.1.1 (`window-rect-clicks`, `tukey-between-rect-hann`); `noteoff-click` depends on that harness's random seed (5 of 25 runs fail on 2.1.1, 2 of 25 on 2.1.2).
- Not yet listened to.

## [2.1.1] — 2026-12-11

**New dials. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- All 22 dials are now the suite's fluted dial from the shared fluted-dial module 1.2.0: fluted rim, smooth cap, ink index line, printed dot scale with larger dots at minimum, centre and maximum. The rim and cap stay still; only the index turns. Replaces the segmented seed knob and its stem.
- The dials draw at 50 / 42 px at the same centres inside the unchanged 56 / 48 px click areas, so the printed scales clear the dotted group-title rules and, for Tilt, the Taper readout above it.
- The amp envelope's Attack dial sits directly under the ADSR toggle: it keeps its class size and leaves out only the centre (top) dot of its scale, which would sit under the toggle.
- Hovering or pressing a dial lifts its body, cap and index only; the printed scale never moves. Captions, readouts and click areas do not move.

### Testing

- check-ui-labels 424 PASS lines (unchanged from 2.1.0); check-i18n --strict-v2 passes; dial-scale selftest passes.
- Renders at the shipping frame (900 x 760), 1x and 4x, in en / fr / zh-Hans, at rest and in the 9 gate states: every box outside the dials moves 0 px; the closest dot sits 1.0 px from the Taper readout (Tilt's top dot).
- Drag, host value changes (index at -135 / -67.5 / +135 deg for 0 / 0.25 / 1), double-click, Alt-click and the wheel on grainSize and pitchSpray give the same values as 2.1.0; on hover and press no dot moves (0 px).

## [2.1.0] — 2026-12-05

### Added

- **Share a preset with its sound.** A user preset stores only a reference to its library sample (name, hash and size), so a preset sent to another computer reported the sample as missing. The new **⋯** button at the end of the preset row opens a small menu with two actions:
  - **Export with sample…** writes the current preset to a file you choose, with the library sample embedded as `customState.sample.data` (base64 of the library's FLAC or float-WAV copy, ≤ 10 s). The `hash` and `size` are taken from the embedded bytes. Your Presets folder and the current preset name are not changed. A built-in sound exports as a plain reference.
  - **Import preset…** reads an O-simpleGrain preset file. When the embedded bytes match the stored size and hash, they are added to the sample library, de-duplicated by content: importing the same file again adds nothing, and a different sound with the same name gets " 2". The copy kept in `Presets/User/` is **reference-only** (no audio), and that copy is loaded. Re-importing the same file reuses its copy. A different preset with the same name gets " 2". Damaged data is not added and the sample is reported missing. A file from another plugin is refused.
- An embedded preset placed in `Presets/User/` by hand also imports its sample when you load it from the list. The file is left as it is.
- English, French and Simplified Chinese strings and hover help for the menu and its notices.

### Unchanged

- Ordinary **Save** still writes a reference only (about 800 bytes), so the Presets folder stays small.
- **Sample Lock** still keeps a preset load from changing the sound. The embedded sample is still added to the library, because that never changes what plays.
- Presets without `data` (every preset before 2.1.0) load through the same path as before. Older versions ignore `data` in an exported file and report the sample missing, as they do today.

### Validation

- `tests/preset-library-gate` section G, 20 checks, in a throwaway `CFFIXED_USER_HOME`:
  - the export embeds bytes identical to the library file, and leaves the Presets folder and the current preset name unchanged; an ordinary save of the same state stays reference-only
  - on a library without the sample, import restores it byte-identical and plays it with the preset's controls, and the kept copy has no `data`
  - a second import adds no sample and no preset
  - a damaged embed is rejected, reported missing, and the sound is kept
  - under Sample Lock the controls apply, the sound is kept, and the sample still joins the library
  - an embedded preset loaded from the list imports its sample
  - name clashes give "Share Me 2" and "share 2.flac"
  - notPreset and noFile are refused
  - a built-in export has no data
- Gate total: 0 FAIL. Sections A–F are unchanged. Negative control: with the embedded import disabled, G fails 7.
- UI: check-i18n has no O-simpleGrain findings; the fr and zh lints report 0 findings. check-ui-labels: ALL CHECKS PASSED, with a new state for the open share menu, and the menu pinned at its French width (170 px) and a fixed 23 px item height. A first design used a visible share row; it made the scrolling side rail 31 px taller and failed [8b] in French, so the actions moved into the floating menu. Trade-off: the preset select is 29 px narrower, and the French placeholder now shows as "Aucun prér…".
- `tests/state-persistence/persist_test.py` 0 FAIL against the installed VST3. render-harness: Pulsar ALL PASS. Core still has the same 2 failures as in 2.0.3 (`window-rect-clicks`, `tukey-between-rect-hann`, ratio 1.01), with the same figures. pluginval strictness 10 SUCCESS, auval SUCCEEDED.

## [2.0.3] — 2026-12-05

### Fixed

- **A different file at a saved sound's path no longer replaces the sound saved in the session.** When a project was reopened, a picker or library sound was always read from its path first, and the copy stored in the session was used only if that file was missing. If you opened the project on another computer, or had replaced the file, whatever file now sat at that path played instead, with no warning. The session now also stores the file's size and a content hash (FNV-1a 64, the same hash the sample library uses), written next to the source identity as `fileSize` and `fileHash`. On restore the path is used only while the file there has that size and hash. Otherwise the copy stored in the session plays. If a session has no stored copy, the plugin falls back to Fire and shows the usual "could not restore" notice. `prepareToPlay` uses the same check when it re-reads a path. A re-saved session keeps the original fingerprint, so the original sound keeps playing in later saves.
- Sessions saved before 2.0.3 have no fingerprint and restore as before, path first. After one save they gain the fingerprint of the file that was read.

### Validation

- `tests/state-persistence/persist_test.py` cases 5a–5g. Gate 5c: save a picker session, put a different file at the same path (550 Hz, the **same byte size** as the 330 Hz original, so only the hash can tell them apart), and restore in a fresh instance. The embedded 330 Hz sound plays and the 550 Hz file does not. It still plays on a second save. Also covered: a file of a different size is rejected on size alone, the unchanged file is read from the path, a pre-2.0.3 session still reads the path first, and a fingerprinted session with no stored copy falls back to Fire instead of playing the other file. Full suite: 0 FAIL against the installed VST3. In 2.0.2 the same 5c assertion, inverted, passed: the swapped file won.
- render-harness: Pulsar ALL PASS. Core has the same 2 failures as before (`window-rect-clicks`, `tukey-between-rect-hann`, ratio 1.01), with the same figures as in 2.0.2. pluginval strictness 10 SUCCESS, auval SUCCEEDED.

## [2.0.2] — 2026-11-26

### Fixed

- **Voice stealing no longer allocates memory on the audio thread.** With all 8 voices sounding, every new note made JUCE 8.0.15's stock `Synthesiser::findVoiceToSteal` call `usableVoicesToStealArray.clear()`, which frees the array's storage, so the `add()` calls after it allocated on every steal. That risks dropouts on dense playing. The synth is now a `GrainSynthesiser` (`Source/GrainSynthesiser.h`), a port of O-simpleWavetable's `WtSynthesiser`. It applies the same JUCE policy (same preference order, same protection for the lowest and highest notes, oldest first) over a fixed stack array. Voice choice and sound are unchanged, and sessions and presets are unaffected.
- `OSIMPLEGRAIN_VERSION_CODE` was left at 0x020000 by 2.0.1; it now tracks the version (0x020002).

### Validation

- New `tests/rt-gate` (macOS, malloc_logger): 37/37 PASS over 5 stimuli (rising steals, steals with released voices, repeated pitches, sustain pedal, and rising steals in Pulsar mode), with a spray-heavy patch so every per-grain RNG slot draws. The port made 0 allocations over 240 steals; stock `juce::Synthesiser` made 240. It picked the same voice as stock on 240/240 steals, and audio was bit-identical to stock (the grain RNG is seeded per note-on index). The whole processor `processBlock` made 0 allocations during steals. A negative control (newest-voice policy) fails both pick and audio.
- render-harness: 13/15 core + Pulsar P1–P7 ALL PASS. The 2 failures (`window-rect-clicks`, `tukey-between-rect-hann`, ratio 1.01) are pre-existing: a 2.0.1-equivalent build (stock `juce::Synthesiser` member) prints the same numbers to every digit. Not touched here.
- blocksize-null GATE PASS, state persistence 34 PASS / 0 FAIL, pluginval strictness 10 SUCCESS, auval SUCCEEDED.

## [2.0.1] — 2026-11-03

### Changed

- **CounterRng is now the grain-engine module copy** (`ouaricon::grain::CounterRng`, `modules/synthesis/grain-engine/cpp/CounterRng.h`). The local `Source/dsp/CounterRng.h` was the pre-extraction origin copy; its `mix`/`hash`/`uniform` core was already bit-identical to the module's, so only the namespace changes. The five draw sites in `GrainVoice.h` (note seed, cloud tick draws and skip, pulse draws and skip) are repointed. grain-engine was already linked for `BandlimitedReader.h` since 1.7.0, so CMake drops only the header from the source list. Convergence step 5 (quick 261029-md9).

### Validation

- Old-vs-new null, 2.0.0 build vs 2.0.1 build: 72/72 render pairs byte-identical. All 6 blocksize-null configs (3 Cloud + 3 Pulsar) × 3 seeded templates made on 2.0.0 × blocks 512/32/441/7. Every render is non-vacuous (−63.8 to −40.5 dBFS RMS), and seed liveness is 5/5 (the 5 randomised configs render pairwise distinct across seeds). `ninja -t deps`: `PluginProcessor.cpp.o` resolves `CounterRng.h` to the module copy.
- On 2.0.1: blocksize-null 45 PASS / 0 FAIL, state persistence 34 PASS / 0 FAIL, pluginval 10 SUCCESS, auval SUCCEEDED. The pulsar gate was not re-run, because it needs control builds; the byte-identical null covers all 3 Pulsar configs.

## [2.0.0] — 2026-10-29

**Pulsar mode**, a second synthesis engine beside the grain cloud (Roads, *Microsound*; research/granular-synthesis-2026-update.md §3.1, §3.6). The key sets the pulse rate f_p, and each pulse fires one short pulsaret whose length sets the formant, so pitch and formant move independently. MAJOR by choice for a headline mode; the change is additive. Seven parameters are appended and nothing is removed or rescaled. Cloud mode, and every session or preset saved before 2.0.0, renders bit-identically to 1.9.0.

### Added
- **Grain Mode** (`grainMode`, Cloud / Pulsar, default Cloud). Pulsar replaces the Cloud scheduler with a per-sample pulse clock (double precision) at the key's pitch × Grain Pitch. The grain pool is shared, so after a mid-note switch the other mode's grains window out instead of being cut. Pulsarets render on their own bus with the output trim alone, while Cloud grains keep the density normalisation in both modes, so neither kind's draining grains change level at a switch.
- **Formant** (`formant`, 1–32×, default 4×, skew centre √32): f_formant / f_p, i.e. 1 / duty. Smoothed per sample. No duty compensation: a narrow pulse is thinner and quieter (Formant 32× sits 9.6–15 dB under 1×, depending on the key), which is the pulsar character.
- **Pulsaret** (`pulsaretSource`, Sine / Sample, default Sine): one sine cycle (trimmed by 2⁻⁴, −24.1 dB, to sit near the Cloud level), or one root-key (MIDI 60) period of the loaded sound squeezed into the pulsaret; Position, Position Spray, Scan and Freeze choose where it is read. Latched per pulsaret. Sine never reads the source.
- **Pulse Mask** (`pulseMask`, Off / 2…8): mutes 1 of every N pulses (pulse k when k mod N = N − 1), a stable f_p / N subharmonic.
- **FM Depth** (`fmDepth`, 0–100 %, linear deviation 0…0.95) and **FM Ratio** (`fmRatio`, 0.25–8×, skew centre 1, **default 0.5**): sine FM of the pulse rate, integrated exactly per sample with a sub-sample crossing solve (bracketed Newton, accurate to 1e-9 sample at any modulator rate); the mean rate stays f_p. Whole-number ratios are inert by construction (onsets stay 1/f_p apart), which is why the default is 0.5.
- **Glisson** (`glisson`, −24…+24 st): each pulsaret's content glides geometrically across its own length.
- Grain Skip, Pan Spray and Pitch Spray act per pulse, on the existing RNG slots with the pulse index as the tick.
- **Anti-aliasing:** the formant's top rate (× the Glisson end × the Pitch Spray ceiling) is held under **0.10 · fs** (4.41 kHz at 44.1 kHz, 9.6 kHz at 96 kHz) by clamping the duty, and f_p itself when a top key alone would pass it (at Glisson +24, top keys stop rising above ~1.1 kHz at 44.1 kHz). Pulsarets under 1.25 ms crossfade to an internal Blackman-Harris window (fully BH under 0.75 ms) with per-window power gains, so the crossover has no level step. Onsets are fractional (sub-sample). Sample content reads through the band-limited mipmap with an over-filtered cutoff for short pulsarets.
- **UI:** a Mode select on the Freeze row and a Pulsar group under Grain (Formant, FM Depth, FM Ratio and Glisson knobs; Pulsaret and Mask selects). In Pulsar, Grain Size, Density, Scatter, Vel → Density and Grain Tilt are dimmed; in Cloud the Pulsar controls are. Dimming follows the Mode parameter, so it holds for automation, lessons, presets and session restore. Hover help in English, French and Simplified Chinese (French `reviewed: false`, Chinese `reviewed: 'mt'`); the choice menus stay English, like the plugin's other menus.
- **Two lessons:** "Pulsar Vowel" (Sine, Formant 5×) and "Subharmonic Mask" (Formant 3×, Mask 3). The lesson grid is now 5 × 2 (10 lessons).

### Changed
- `setStateInformation` gives the 7 new parameters their defaults when a session predates them, so an old session loaded into an instance left in Pulsar comes back as Cloud.
- Pulsar grain events reach the grain-cloud view at most once per ~10 ms per voice; Cloud events are published as before.

### Known / open
- **v2.1 candidate: multi-cycle pulsarets.** The 0.10 · fs formant ceiling comes from a one-cycle pulsaret's window spread. Pulsarets carrying several content cycles would lift it (more formant headroom at the top of the keyboard); not in 2.0.0.
- **Voice steal allocates (pre-existing, both modes).** A 9th note steals a voice inside `juce::Synthesiser::findVoiceToSteal`, which allocates. It is unchanged from 1.x; fixing it would change Cloud's voice choice, so it is out of scope here.
- A Sine → Sample switch mid-note is a +2.1 dB step (fire source, Formant 1.25×), click-free. The steady Cloud ↔ Pulsar level difference is not equalised (Pulsar Sine ×4 sits +1 to +12 dB over Cloud depending on the key).

### Testing
- **Cloud null vs 1.9.0** (`tests/pulsar-gate/null_v190.py`, installed VST3 vs an out-of-tree 1.9.0 build): 21 PASS — 19 Cloud renders bit-exact (blocksize-null configs at blocks 512 and 441, the 1.8.0 null configs, old states loaded into an instance pre-set to Pulsar, new states with every Pulsar control moved but Mode = Cloud), plus 2 Pulsar-differs liveness checks. A +1 ULP Cloud build fails 19.
- **Pulsar gate** (`tests/pulsar-gate/gate.py`, installed VST3, each check with a negative control that fails): f_p −0.0001 cent at 44.1 / 48 / 96 kHz (bound 0.1; +1 cent reads +0.9999); centroid 518 < 776 < 1058 < 1914 < 2552 Hz for Formant 2–8× with f_p fixed; alias ≤ −76.4 dB over Sine and Sample (fire / voice / piano) up to C8 × 32, the FM 100 % × Glisson +24 sweep and Pitch Spray 12 (bound −60; a 0.45 · fs-ceiling build reads +0.4 / −5.3 / −7.1 dB); BH band level spread 0.094 dB (bound 0.5; no power gains 3.34 dB); 0.3 ms pulsaret at 96 kHz, harmonics ≥ 5 f_form −85.2 dB (bound −60; Hann −51.9 dB, 33.3 dB better); fractional onsets at a 5 kHz formant (96 kHz) −92.9 dB off-comb vs −20.8 dB with integer onsets; Mask 3 line −24.2 dB at 73.3333 Hz; Skip 25 / 50 / 75 % within 4σ on Skip-0 onsets; FM ratio 0.5 / 1.5 line −20.8 / −30.9 dB at 110.0000 Hz, ratio 1 / 2 inert at −106.9 / −105.4 dB (bound −100; ratio 1.01 −0.7 dB); Glisson half-cycle 0.4303 / 0.6119 L (theory 0.4293 / 0.6139); Sine renders bit-identically over a silent source and over Fire (Sample differs). Mid-note mode switch, harness-side (pedalboard cannot move a parameter inside a render): Cloud → Pulsar and Pulsar → Cloud match the same-motion model (old-mode tail + new-mode note started at the switch, each on its own bus gain) to −600 (exact) / −159.7 dB, curvature ratio 1.0000, with the two kinds' gains 6 dB apart; a build that cuts the other mode's grains reads −17.2 / +16.3 dB, and one that ramps a single shared output gain across the switch (the pre-release design, which swelled a draining dense cloud by up to 1 / normGain) reads −8.6 / −30.1 dB. FM onset solve (harness P7): within 1e-9 sample of a 200-step bisection over 52 246 seeded cases (modulator step 0.005–1 per sample, bound 1e-7); plain 3-step Newton is off by up to 0.70 sample.
- **Block-size null** (`tests/blocksize-null/gate.py`, + 3 Pulsar configs): 45 PASS, blocks 32 / 441 / 7 bit-exact vs 512; reaper +0.0 MiB.
- **Render harness** (`--pulsar`): BH table moments, Sine over a NaN-poisoned source, Sine → Sample switch (curvature 0.987), viz decimation, 0 allocations in processBlock with every Pulsar feature on (no-steal scenario), mode switch (P6). CPU at 8 voices, MIDI 101–108, 48 kHz / 512: Pulsar Sample ×32 with FM + Glisson + spray 1.10–1.19 %, Cloud defaults 0.77–0.88 %.
- **State persistence:** 34 PASS, including all 7 new parameters at non-default values round-tripping into a fresh instance (decoded values, and a bit-identical render).
- Existing gates (run during Waves A/B on the same source): alias-gate 18 PASS, skip-tilt 56 PASS, preset-library 0 FAIL; UI `check-i18n`, `i18n-fr-lint`, `i18n-zh-lint`, `check-ui-labels` (8 states) PASS. On the final install: pluginval strictness 10 SUCCESS (`--skip-gui-tests`), auval SUCCEEDED.

## [1.9.0] — 2026-10-28

User presets and a sample library, kept separate in the style of FRCTL GRN 3 (research/granular-synthesis-2026-update.md §5, item 10). A preset holds the sound-shaping controls plus a *reference* to a sample; the sounds themselves live in a library folder, so presets stay small and one sample can serve many presets. MINOR: nothing is removed or rescaled, no parameter is added, and the audio engine is untouched (renders are bit-identical to 1.8.0). The session gains two root properties.

### Added
- **User presets** through the preset-manager module (now 1.1.0): a Presets group at the top of the side rail with previous / next, a preset menu, Save (an inline name field — Enter saves, Esc cancels) and Delete (click once to arm, again within 3 s to confirm). Files go to `~/Library/O-simpleGrain/Presets/User/<name>.json`. No factory presets are written; the eight concept lessons stay as they are, and pressing one clears the preset name.
- **What a preset holds.** Every parameter except Source Sample (the built-in choice) and Output Level (user-owned since 1.5.2). Both are excluded through the module's new `setExcludedParameters`, so a preset load never resets them either. The sample rides `customState` as `{ kind: "builtin", name }` or `{ kind: "library", name, hash, size }` (FNV-1a 64 of the library file, size as a string).
- **Sample library** at `~/Library/O-simpleGrain/Samples/`, beside the Presets folder (`Source/SampleLibrary.h`). Every dropped or picked sound is copied in — the decoded, 10 s-capped copy the session already embeds (FLAC for integer sources, float WAV otherwise) — and de-duplicated by content: the same sound dropped twice is one entry; a different sound with a taken name becomes `name 2`. A library menu in the Source group loads an entry; × removes one (armed like Delete); ↗ opens the folder, where files can also be added by hand. A user sound restored from an older session that is not in the library is added the first time a preset is saved with it.
- **Resolving a preset's sample**: the named entry if its content matches; otherwise the same content under any name (a renamed file); otherwise the named entry as it is now (edited in place). If none exists, the controls still apply, the current sound is kept, and a notice names the missing sample. A built-in reference loads the built-in directly and moves the Source Sample choice with it (no reload when it is already playing).
- **Sample Lock** (Source group): when on, a preset load changes the controls and never the sound. Saved with the session.
- Hover help and captions for all of the above in English, French and Simplified Chinese (French `reviewed: false`, Chinese `reviewed: 'mt'`). The Save, Cancel and Sample Lock boxes are pinned to their widest language so nothing beside them moves.

### Changed
- The session stores the loaded preset's name (`presetName`) and Sample Lock (`sampleLock`, "1"/"0") as root properties. A session saved before 1.9.0 has neither: no preset named, lock off. The sample itself is still embedded in the session as in 1.5.6, so a project never depends on the library being present: a library sound reopens from the library, and from the embedded copy if the entry is gone.
- The Language hover help no longer says "the two drop-down menus stay in English" (the page now has two more menus, holding your own names); it names the Source and Shape menus.
- **preset-manager 1.1.0** (module): `setExcludedParameters(juce::StringArray)` — excluded IDs are skipped by save, by the reset-to-defaults pass and by apply. Empty by default; no other consumer changes behaviour.

### Notes
- Library and presets are per user, shared by every instance and session. Removing a library entry never affects a playing sound or a saved session; presets that used it report it missing.
- The library is not touched at construction or by a session restore, so auval/pluginval scans and opening a project write nothing to disk. Files are written only by a drop, a Load…, or a preset save.

### Testing
- New `tests/preset-library-gate/` (console app `O-simpleGrain-library-gate`, run with `CFFIXED_USER_HOME` set to a throwaway folder; it refuses to run against the real home): **40/40 PASS**. Library add, de-dup and `name 2` collision; the preset JSON has no `sourceSample` / `outputLevel`, its reference carries the entry's hash and size, and it is 651 bytes; load restores the controls (and resets a control moved after the save), keeps Output Level at −3 dB and the built-in choice, and fetches the sample from the library; Sample Lock holds the sound for both a library and a built-in reference; a built-in reference moves the choice; rename found by content; deletion keeps the sound, applies the controls and names `tone.flac`; stray excluded keys in a hand-edited file ignored; a pre-1.9.0 session with a dropped sound restores it (no fallback) with lock off and no preset name; a library sound restores from the library and, with the entry deleted, from the embedded copy; construction creates no folder. **Negative control:** the same gate with `setExcludedParameters` removed fails 8 (Output Level reset to −20 dB, the sample replaced by Fire through the reset choice, Sample Lock defeated, stray keys applied).
- New `tests/preset-library-gate/null_v180.py`: states written by v1.8.0, rendered by v1.8.0 and v1.9.0 — Fire defaults; sprays + Scan + Grain Pitch +7 on Tukey with Skip 35 / Tilt −60; rect past the cap with Tilt +80; a dropped source embedded in the session with Skip 20. All bit-exact. `tests/alias-gate/unity_null.py` against v1.8.0: all three configurations bit-exact (its "up must differ" case is a 1.6 → 1.7 check and correctly reports no change here).
- Regression on the installed VST3: `tests/skip-tilt-gate/gate.py` B–E 45 PASS / 0 FAIL (A needs a v1.7.0 reference binary), `tests/blocksize-null/gate.py` PASS (reaper +2.0 MiB over 400 idle loads), `tests/alias-gate/gate.py` PASS, `tests/state-persistence/persist_test.py` 0 fails.
- UI: `check-i18n`, `i18n-fr-lint`, `i18n-zh-lint` and `check-ui-labels --plugin O-simpleGrain` (6 states, a new one with the save row open) pass.

## [1.8.0] — 2026-10-28

Two new grain controls in the style of Tempera 2.3 (research/granular-synthesis-2026-update.md §5, item 6): **Grain Skip** drops a random share of grains, and **Grain Tilt** moves each grain's peak from a plucked attack to a reverse swell. MINOR: two parameters are added and nothing is removed or rescaled. Both default to the 1.7.0 sound (Skip 0 %, Tilt 0 %), and sessions and presets saved before 1.8.0 render bit-identically.

### Added
- **Grain Skip** (`grainSkip`, 0–100 %, default 0). This is the chance that each scheduled grain is dropped. The grain clock keeps running, so a skipped grain leaves a gap in the pattern and the next grain still lands on time. A little skip makes a steady cloud stutter; a lot turns it into a sparse random rhythm, and 100 % is silence. Each grain's skip is decided when it would spawn, from its own slot of the seeded counter RNG (seed, note, tick, slot 4). It is therefore block-size independent and never shifts the position, pitch, pan or scatter draws of the grains that do play. At 0 % no draw is made. The density normalization counts only the (1 − skip) share of grains that sound.
- **Grain Tilt** (`grainTilt`, −100…+100 %, default 0). This moves the peak of every grain's window. At −100 the window is plucked: the peak sits near the start, with a fast attack and a long fall. At +100 it is a reverse swell, peaking near the end with a long rise and a quick cut. The peak is at 0.5 + 0.48·tilt, clamped by the click floor below (3 % to 97 % of a 100 ms grain, 30 % to 70 % of a 10 ms grain). 0 leaves the symmetric window untouched. Triangular, Welch, Gaussian and Hann are phase-warped: the rise half plays over [0, peak] and the fall half over [peak, 1]. That keeps the peak at 1.0 and keeps the window power μ₂ exactly, so the cloud level holds. Rectangular and Tukey split their fade between the two edges (2·peak·taper for the attack, the rest for the release). For Tukey 100 % that is the same warp as Hann.
- **Click floor: 3 ms**, matching O-GrainScatter 3.4.0. A tilted window's steep side is never shorter than 3 ms, whatever the grain size, so a tilted extreme is never steeper than the same window's symmetric 6 ms grain (3 ms halves). Grains of 6 ms or less therefore cannot tilt the smooth windows: Tilt renders bit-identically to Tilt 0 there. For Rectangular and Tukey the floor is the smaller of 3 ms and the untilted taper, so tilt never steepens an edge and never softens a short one. Rectangular keeps its 1 ms guard and barely changes. (The pre-release build used a 1 ms floor; the gate's negative control keeps that build as proof the tighter bound is enforced.)
- **UI.** Tilt sits under Taper in the Window group, beside the Envelope inset, which now draws the tilted window. Skip joins Spray & Scatter. Both have hover help and captions in English, French and Simplified Chinese (French `reviewed: false`, Chinese `reviewed: 'mt'`). The Tilt caption's box is pinned to its French width ("INCLINAISON", 67.83 px).

### Changed
- `setStateInformation` gives `grainSkip` and `grainTilt` their defaults when a session predates them. Without this, an older session loaded into an instance where they had been moved kept those values.
- `OSIMPLEGRAIN_VERSION_CODE` was still 0x010600 at 1.7.0. It is now 0x010800.

### Notes
- Past the 24-grain cap, a reverse swell is stolen before it reaches its peak (at 500 ms × 200 g/s each grain sounds only its first 24 %). It really is quieter, 6.1 dB below Tilt 0 in the level test. The normalization never boosts, by design, so the level is not lifted to compensate. Under the cap, Tilt ±100 holds the level to within 0.3 dB.

### Testing
- New `tests/skip-tilt-gate/gate.py`, run against the installed VST3 with the v1.7.0 binary as the reference. It reports 56 PASS and 0 FAIL.
  - **A: defaults.** States written by v1.7.0 were rendered by v1.7.0, by a fresh v1.8.0 instance, and by a v1.8.0 instance set to Skip 60 / Tilt −70 before the state loaded. Three configurations were used: built-in Fire at defaults; every spray plus Scan, Grain Pitch +7 (band-limited path) and Tukey; and Rectangular past the cap. All are bit-exact. Live controls: Skip 30 and Tilt +50 each differ (−19.6 / −25.0 dBFS).
  - **B: Skip** (DC source, isolated grains, so each grain can be counted). Skip 0 gives 376 grains. Skip 25/50/75 gives 285/179/90 against an expected 282/188/94 ± 4σ. Every surviving grain starts on a Skip-0 onset with the identical pan (difference 0). Skip 100 is exactly silent. Skip 50 is bit-exact at blocks 37 and 1024 against 512, and a different instance seed skips a different set.
  - **C: Tilt shape** (Hann; target clamp(0.5 + 0.48 t, g, 1 − g), g = 3 ms / size). At 100 ms the peak lands at 0.0298 / 0.2598 / 0.4996 / 0.7396 / 0.9694 for −100 / −50 / 0 / +50 / +100. At 10 ms it lands at 0.298 / 0.298 / 0.498 / 0.698 / 0.698. At 6 ms, Tilt ±100 is bit-identical to Tilt 0. Tilt +t is the time reverse of −t to within 9.3e-4.
  - **D: click floor.** All six windows at Tilt ±100 and grain sizes 2 / 5 / 10 / 30 / 200 / 500 ms were checked. The steepest per-sample envelope step must be at most 1.05× the larger of the window's symmetric 6 ms step and its own untilted step. Worst case: 1.043 (Gaussian +100 at 30 ms, from its existing 0.021 edge step). **Negative control:** the 1 ms-floor build fails the same bound at 3.000× (Triangular +100 at 10 and 30 ms, 2.5× at 5 ms).
  - **E: level** (white noise source, incoherent cloud). Tilt ±100 against Tilt 0: Hann −0.27 / −0.20 dB, Tukey +0.10 / −0.02 dB, Hann past the cap −0.56 dB plucked (swell: see Notes). Skip 50 against Skip 0 on a dense cloud: +0.28 dB.
- Regression: `tests/blocksize-null/gate.py` 21 PASS (reaper +1.3 MiB over 400 idle loads, limit 20), `tests/alias-gate/gate.py` 18/18 PASS, `tests/state-persistence/persist_test.py` 0 fails. pluginval strictness 10 SUCCESS, auval SUCCEEDED.
- UI: `check-i18n` passes on all 46 plugins, `i18n-fr-lint` is clean, `i18n-zh-lint` passes, and `check-ui-labels --plugin O-simpleGrain` passes all checks in 5 states.

## [1.7.0] — 2026-10-28

Pitched-up grains no longer alias. A grain played above its recorded pitch now reads a band-limited copy of the source, built when the sound loads, instead of passing a 4-point read through a one-pole filter. MINOR because grains that play above the source's pitch sound different: the folded-back tones are gone, and the top octave is brighter at most rates. There is no parameter, range, state, UI or i18n change. Grains at or below the recorded pitch render bit-identically to 1.6.0.

### Changed
- **Band-limited reads for up-transposed grains (grain-engine 1.1.0 BandlimitedReader).** The 1.6.0 anti-aliasing filter was a one-pole at fs / 2·rate. At 6 dB/oct it left aliases at −2.5 to −37 dB and still dulled the top end (an 8 kHz output at +48 st came out 14 dB down, 33 dB down at +84 st). Each source is now stored with six half-band octave levels (`dsp/GrainSource.h`: buffer plus `MipSnapshot<6>`). A grain with rate > 1 latches its octave level from its rate when it spawns, plus the 16-tap sinc set for the residual rate on that level. Both are fixed for the grain's life, so the render loop does one 16-tap read per grain and nothing else per sample. Grains at rate ≤ 1 keep the Lagrange read, since they cannot alias.
- **The mipmap is built when the source loads, never on the audio thread.** `resampleToEngineRate` builds it on the thread that decodes the sound. The buffer and its levels are published as one immutable object behind the existing atomic pointer and retired/reaped exactly as before, so a new buffer can never pair with an old mipmap. The levels are padded with copies of the first and last sample, so a grain that runs off either end of the source holds the edge value, as the Lagrange clamp does.

### Notes
- Top-octave trade-off of the 16-tap kernels. Just above an octave (sinc set S1) the response is flat to 16 kHz (−1.7 dB at 48 kHz). Just below the next octave (S6, the narrowest set) 16 kHz is −7.9 dB, against −3.1 dB for the old one-pole, which let the aliases through. Up to 9 kHz every rate is within 1 dB.
- Memory: the mipmap holds about 2× the source, and two channels, because the module's snapshot is stereo and the engine reads channel 0. That is about 7.7 MB for a 10 s source at 48 kHz (about 15 MB at 96 kHz). Loading a 10 s source takes 14 ms longer at 48 kHz (24 → 38 ms) and 26 ms longer at 96 kHz.
- Six octave levels: alias rejection holds to about +84 st (rate 128). The keyboard alone reaches +67 st from C3, before Grain Pitch and Pitch Spray.

### Testing
- New `tests/alias-gate/gate.py`, on the installed VST3 in pedalboard. A 10 s sine is injected through the session's embedded source copy, then played as isolated frozen 60 ms grains. Twelve alias cases cover levels 0 to 6, with each octave edge tested from both sides (+0.1 st reads S1 on level l, −0.1 st reads S6 on level l − 1). Each folds to an audible frequency, and audible energy must be ≤ −60 dB against the same sine at rate 1. Six in-band cases at about 9 kHz must stay within ±1.5 dB.
  - v1.7.0: all 18 pass. Alias −64.6 to −112.3 dB, in-band −0.96 to +0.01 dB.
  - v1.6.0 (positive control): all 12 alias cases fail (−2.5 to −37.0 dB), and 4 of the 6 in-band cases fail (down to −33.0 dB).
- New `tests/alias-gate/unity_null.py`, comparing v1.6.0 and v1.7.0 on the same state. Grain Pitch −12 with Pitch Spray 5 and every other spray and Scan, and unity pitch: both bit-exact. Grain Pitch +7 differs, so the gate is live.
- `tests/blocksize-null/gate.py`: 18/18 bit-exact, seeds live, reaper +4.5 MiB over 400 idle loads (limit 20).
- `tests/state-persistence/persist_test.py`: 0 fails. pluginval strictness 10 SUCCESS, auval SUCCEEDED.

## [1.6.0] — 2026-10-27

Renders no longer depend on the host's buffer size, and a session renders the same grains every time it is bounced. MINOR because the grain texture changes (new random sequence) and grains now follow a moving playhead within each block. There is no parameter, range, UI or i18n change. The state gains one property.

### Changed
- **Seeded, reproducible randomness.** Position, pitch and pan spray and the Scatter jitter came from a clock-seeded `juce::Random` per voice, so no two bounces matched, and which voice slot a note landed in changed its grains. Each draw is now a fixed function of a seed, the note and the grain (`dsp/CounterRng.h`, the scheme from O-Freeze v2.8.0). The seed is chosen at random for each new instance and saved with the session as `rngSeed`, so a reopened project sounds the same. Sessions saved before 1.6.0 have no seed and get a new random one when they open.
- **Grains start where the playhead is on their own sample.** Every grain spawned in a block read from the playhead's position at the start of that block. With Scan away from 0, where grains started therefore depended on the buffer size. Each grain now reads the playhead on the sample it starts.

### Fixed
- **The block size changed the sound.** Besides the two items above, two more things shifted with the buffer size. A note event less than 32 samples after another was moved to the start of that render slice, and slice boundaries depend on the host block. Note events are now sample-exact. The output level's 20 ms ramp was drawn as one straight line per block, so the gain around a note near the ramp's end depended on where the block ended. It is now stepped per sample while it ramps.
- **Swapping sources on a stopped transport leaked memory.** An outgoing source was freed only after two more audio blocks had run. With the transport stopped and the host not processing, each source change or session reload kept another buffer for as long as the transport stayed stopped (400 reloads: +159 MiB). A second rule now frees it whenever no audio block is in progress.

### Testing
- `tests/blocksize-null/gate.py`, on the installed VST3 in pedalboard. Every render runs on a fresh instance that has loaded one template instance's state (parameters and seed). Three configurations: Scan 73 % with every spray and Scatter; reverse Scan −137 % at 211 ms × 170 grains/s (over the grain cap, so grains are stolen) with ADSR off; and Scan −61 % with no randomness at all. Two seeds each, blocks 32, 441 and 7 against 512, limit −120 dBFS on the peak difference. The MIDI includes note-ons 5 and 13 samples apart.
  - v1.5.6 (positive control): all 18 fail, including scan-only from the block-start playhead alone (−11 to −18 dBFS).
  - v1.6.0: all 18 bit-exact. Five seeds per random configuration render pairwise distinct.
  - Reaper: 400 state reloads with no processing, RSS +0.0 MiB (v1.5.6: +158.9 MiB).
- pluginval strictness 10 passes; `tests/state-persistence/persist_test.py` passes all 15 cases.

## [1.5.6] — 2026-10-27

### Fixed
- **Dropped sounds now come back when a project reopens.** A file dragged onto the plugin was saved only by name, because the WebView doesn't pass the file's location. After a DAW restart or project reopen the plugin silently went back to Fire. The session now stores the sound itself.
- **A loaded file that moved or was deleted no longer breaks the session.** Files from Load… are still re-read from their path first. If the file is gone, the stored copy is used instead, which also covers opening the project on another machine.
- **The status line names the loaded file.** It now shows when the editor opens (it used to appear only right after a load), names files loaded with Load… (they used to show only "Source loaded"), and clears when you switch to a built-in sound (the old file's name used to stay).
- **A sound that can't be restored is reported.** Older sessions only have the name of a dropped file, so they still can't recover it. When that happens, or the stored copy is missing, a notice names the file and says the default source is playing instead.

### Notes
- The stored copy is the audio the plugin actually uses (up to 10 s) at the file's own sample rate. Integer files are stored as lossless FLAC, float files as 32-bit float WAV so peaks above 0 dBFS aren't clipped. That adds roughly 0.5–3 MB per instance to a session, however long the dropped file was.
- A change of sample rate now re-decodes the stored copy instead of re-reading the Load… file from disk on every prepare.

## [1.5.5] — 2026-10-26

### Fixed
- **Dense clouds were too quiet.** The automatic level trim assumed every requested grain was sounding, but a voice holds at most 24 and steals the oldest. Past that cap it attenuated as if all of them played: 500 ms × 200 grains/s came out 14.7 dB quieter than a 500 ms × 10/s cloud. The trim now counts only the grains that can actually sound, and the part of each window they reach before they are stolen. Level now stays within 0.5 dB from 10 to 200 grains/s at 500 ms (measured, fire source, Position Spray 100 %).
- **Changing the window changed the level.** The trim ignored window shape, so Rectangular clouds played 4.2 dB louder than Hann and Tukey 2.7 dB louder. It now weights the overlap by each window's power relative to Hann. At 100 ms × 100/s the spread across all six windows dropped from 5.0 dB to 0.3 dB.

Hann patches at or below 24 overlapping grains are bit-identical to v1.5.4. Patches using other windows, or denser than the cap, change level: Rectangular, Welch and Tukey get quieter, Triangular and Gaussian slightly louder, and over-cap patches louder.

## [1.5.4] — 2026-10-26

### Fixed
- **Grain steals clicked.** When all 24 of a voice's grain slots were full, the oldest grain was cut off mid-window to make room. The stolen grain now moves to one of 4 spare slots per voice and fades out over 5 ms while the new grain starts in the slot it always took. Steal-free renders are bit-identical to v1.5.3. A steal happens whenever grain size × density goes past 24 overlapping grains (for example 200 ms at 120 grains/s).

## [1.5.3] — 2026-10-19

### Fixed

- **Clicking another dial now applies a typed value.** With a value-entry field open, pressing on a different dial left the field open and its readout frozen. The press now applies the typed value and closes the field before the new drag starts.

## [1.5.2] — 2026-10-19

### Changed

- **Output level now starts at −6 dB** on new instances and is the last stage of
  the chain. Lesson presets no longer set it, and loading a preset leaves it
  where you put it. Saved sessions recall their stored level unchanged.
- **Double-click a dial to type a value** — Enter or click away applies, Esc
  cancels. **Alt/Option-click resets** a control to its default. Typed values
  accept units: `250 ms` / `1.5 s` on envelope times (a bare number keeps the
  unit on screen), `%` where the readout shows it, `-inf` for the level floor.

### Fixed

- `OSIMPLEGRAIN_VERSION_CODE` in CMakeLists.txt had stayed at 1.5.0
  (`0x010500`) through 1.5.1; it now matches the version (`0x010502`).

## [1.5.1] — 2026-10-14

### Fixed

- **Windows: the interface showed "page not found" instead of the UI.** The
  editor never chose a WebView backend, and on Windows JUCE's
  `Backend::defaultBackend` is the legacy IE control. That control ignores
  `withWinWebView2Options` and has no resource provider, so navigating to
  `https://juce.backend/` found nothing. The editor now passes
  `.withBackend (Backend::webview2)`. macOS (WKWebView) and the DSP are
  unchanged.

## [1.5.0] — 2026-09-07

Simplified Chinese. The interface now offers English, French and 简体中文, on a
153-row table. MINOR: new language, no parameter, range, type or state format
changed, and no English or French rendering moved except the one deletion
recorded below. Wave 4g of the zh-Hans rollout (task 260907-qda).

**This download ships two versions — 1.4.3 and 1.5.0.** The last tagged release
was v1.4.2, so 1.4.3 rides along in the same binaries: the French caption for
the hover-help surface became `Infobulles`, the noun French DAW and OS
interfaces use for the surface itself, and every sentence around it was
re-agreed from feminine singular to feminine plural rather than substituted —
including the bare back-references a regex pass would have left pointing at an
antecedent that no longer exists. The `OSIMPLEGRAIN_VERSION_CODE` hex mirror
moved with it. Full detail in the [1.4.3] section below.

### Added

- **153 rows of Simplified Chinese** — 38 tooltip titles, 38 tooltip bodies and
  77 captions, every one at `reviewed: 'bt'`. **The disclosed quality level is
  `'bt'`, not `'native'`:** each row was machine-drafted, then read back by an
  INDEPENDENT blind reverse pass — a different model, in a fresh session, from a
  working directory outside this repository, with no tools and with the English
  and the key names withheld — and the resulting en → zh → en′ triple was read
  against the English source. No native Simplified Chinese reader has seen it.
  `'native'` stays open as a later upgrade and blocks nothing; lint rule R1
  prints the level on every run.
- **The Chinese endonym in the language selector**, byte-copied from the
  shipped markup rather than retyped, and exempted from the coverage scan with
  a reason: a language name is written in its own language.
- **The CJK tail on both font declarations that reach text** — the house stack
  and the `--symbol-font` token, in `css/styles.css`. It goes BEFORE the
  trailing generic: Chromium resolves a bare `serif` against the document's
  `lang`, so under `zh-Hans` the generic is already a Chinese face and a tail
  written after it is never consulted. The absent Garamond members are KEPT —
  they are the Windows and print intent, and Times New Roman, which is
  installed, already makes the Latin arm safe. `--symbol-font` takes the tail
  because `.gear-btn` is a tooltip anchor: the test is whether a node anchors a
  tip whose text can carry Han, never which glyph the node paints.

### Changed

- **`languageCode` / `languageIndex` widened from two-way to three-way**, pure
  ASCII on both lines. Persistence is unchanged — the code still round-trips
  through the same ValueTree property, and anything unrecognised still degrades
  to English rather than being stored unvalidated. **No Chinese character
  exists anywhere under `Source/`**, proved by a comment-stripped negative grep
  fired beside a positive control on the same run.
- **The language tooltip no longer enumerates the languages on offer.** Its body
  named a fixed pair, which was true for exactly as long as the selector held
  two entries and became false the moment this version added a third. The
  selector already lists them in their own endonyms — the one place the list
  cannot go stale — so the clause is deleted in English AND French rather than
  extended. **The exception list stays and its numeric claim was re-verified at
  this version:** `index.html` carries 3 `<select>` elements, and subtracting
  the language selector itself leaves 2, so "the two drop-down menus" is still
  true. The superseded phrasings are recorded here and deliberately not
  respelled in any source comment, so a repo grep for either stays at zero. For
  the record, the deleted English clause read *English and French are
  available*, and the French *L'anglais et le français sont disponibles*.
- **The `OSIMPLEGRAIN_VERSION_CODE` hex mirror moved with the version**,
  `0x010403` → `0x010500`. It is compiled into
  `tests/render-harness/CMakeLists.txt` as `JucePlugin_VersionCode` and no gate
  in this repo reads it, so a bump that edited only the string would ship a
  harness built against a stale code and nothing would catch it. The new value
  was DERIVED from the `0x00MMmmpp` encoding rather than transcribed, and the
  old one was verified to actually mirror 1.4.3 before it was moved.
- **The Grains readout key is qualified as a count** — the bare glossary root is
  also this page's Grain group heading, so the unqualified form would paint the
  same two characters twice for two different things. It is trimmed to three
  characters rather than four because the four-character form measured 42.84 px
  against the English key's 41.38 px and pushed the Overlap item and the CPU bar
  1.5 px right; a width floor at the exact measured English box now holds the
  strip still, the way the Overlap key's French-era floor already does.
- **Scatter is qualified as the timing one.** The three Spray knobs beside it
  carry the same glossary root as their tail morpheme and the bare root is the
  group heading directly above them, so the unqualified caption would read as a
  fourth spray. Two independent blind readers, on different models and different
  salts, returned it as *Time Spread* and *Time Scatter* — distinct from
  *Position Spread* on the same page, which is what the qualification was for.
- **The Granular Fire lesson names the flame, not the verb.** The corpus
  glossary root for that English reads Fire as *to trigger*; this preset is the
  worked example on the crackling-fire recording, and the root had exactly one
  site — this page — and is shipped nowhere, so it was derived from a single
  caption with no second site to check it against. Corrected per entry with a
  reasoned note and flagged for the glossary rather than forked silently. Both
  blind readers returned the flame.

### Geometry

- **Nine line-box pins and three floors.** A Han line box under
  `line-height: normal` is roughly 30% taller than the Latin one at the same
  font-size, so every node that inherited `normal` grew and pushed its
  neighbours down: 152 non-label elements moved on the Chinese arm before the
  pins. Each ratio is derived from THAT element's own English CONTENT box — rect
  height less its own padding and border, divided by its own font-size, line
  count verified as exactly one — never from a shared table, because `#btnLoad`
  and the tour buttons are form controls whose UA `font` shorthand resets
  `line-height`, and `.group-title` carries a bottom padding and a border its
  rect includes. Every ratio equals what English already computed, so **no Latin
  arm moved at any point**.
- **A reserved second caption line on three of the four visualization cells.**
  Chinese is shorter, so each of those hints fits on one line where the English
  takes two; the label row lost a line and the canvas below it grew 8 px into
  the space. A floor at the exact measured English box restores the wrap. The
  Output Scope cell is deliberately excluded — its English pair is one line by
  design, and a floor there would have moved the Latin arms.
- **Result: 0 non-label elements moved on the Chinese arm and on the French
  arm, across all four interaction states**, at the 900 × 760 shipping frame.
  Two `line-height: normal` residuals remain and both are named with their
  measurement: `p.subtitle` and `#help-toggle` each measure identical heights
  in English and Chinese, so neither can move and neither can be pinned to any
  effect.

### Verified

- `check-i18n` exit 0 — three languages, 38 I18N + 77 LABELS unchanged, 38 tips
  bound. `i18n-zh-lint` 0 findings on 115 entries, self-test 10/10.
  `check-ui-labels` all checks passed. `boot-all-uis --strict-tips` clean, 0
  dead and 0 late bindings. The French arm was green at every measurement and no
  French rendering changed.
- The French figure written into `tests/i18n-states.json` for the Pitched Buzz
  caption is a pre-1.4.2 measurement and was **re-measured rather than
  inherited**: the caption's natural nowrap width today is 813.31 px in the
  846 px box, one line, against the 997.22 px the fixture's own state name
  records. English is 606.84 px and Chinese 656.08 px.

### Known, reported and deliberately not fixed

`Source/ui/public/modules/webview-drop-streaming.js` carries **17 distinct
English strings across 22 `showToast` call sites** and they render English on
the Chinese page — and on the French page today, so this is not a regression
this release introduces. **No gate in this repo can see them:** `check-i18n`'s
module clause scans `js/app.js` only, the discriminator being the directory, so
its PASS is a claim about the scan and not about the page; the strings are not
`[data-i18n]` elements; and no interaction state fires a drop event. The file is
byte-identical to O-simpleSampler's copy, so keying it is a two-plugin change to
an unkeyed toast layer with no calibrated gate, inside a release whose subject
is a caption table. Reported here and carried forward. A half-keyed toast layer
would be worse than an unkeyed one, because it would look done.


## [1.4.3] — 2026-09-03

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
- **The `OSIMPLEGRAIN_VERSION_CODE` hex mirror moved with the version**,
  `0x010402` → `0x010403`. It is the only such mirror in the suite; it was
  verified to actually mirror the old version before being touched, rather than
  assumed.
- Two Stage-N history notes in `js/i18n.js` reworded so the source states the
  current term and the CHANGELOG carries what it replaced. Worth recording: one
  of them shows this page's `aria.helpToggle` ORIGINALLY said *les infobulles*
  and the Stage-N pass replaced it. This release restores the plugin's own
  wording.


## [1.4.2] — 2026-08-31

Defects found by reading the French against the code. Stage O of the repo-wide i18n rollout.

### Fixed
- **item 57 — Pitched Buzz tour caption (`label.captionPitchedBuzz`):** the
  French caption wrapped and moved the whole rack down one line, in a state no
  gate drove. Measured NOWRAP on the live `#tourCaption` at the 900 × 760 frame:
  997.22 px natural in the 846 px box (the 838.58 px Stage N reported was the
  wrapped Range box — the widest LINE, not the string), English 693.00. Wrapped,
  the caption stood 26.38 px tall instead of 13.19, the header grew 80.38 →
  93.56 and `.workspace` (the rack) moved y 109.38 → 122.56 — 13.19 px, French
  only. `tests/i18n-states.json` named `captionAsyncCloud` as the longest
  caption and never picked Pitched Buzz, so `check-ui-labels` reported 0
  moved. The Pitched Buzz state is now in `tests/i18n-states.json`; with it
  and the OLD caption, assertion 7 fails with 159 non-label elements moved
  (`.header` dh +13.2, `.workspace` and everything under it dy +13.2) — the
  proof the state is driven. Caption reworded shorter, same claim, both
  languages (correction 43): en "Pitched Buzz — tiny grains fired fast and in
  sync. Their rate becomes an audible pitch (a comb): granular can make tone,
  not just texture." 606.84 px; fr "Bourdon harmonique — grains minuscules,
  déclenchés vite et en phase. Leur cadence devient une hauteur audible
  (un peigne) : le granulaire peut faire du timbre, pas que de la texture."
  813.31 px, 32.69 px of slack. After: caption 13.19 px tall, header 80.38,
  `.workspace` y 109.38 in both languages; `check-ui-labels` 0 moved across
  default + 4 states. The lesson tip body (`lessonPitchedBuzz`) keeps the full
  wording — a tip has no line budget. French `reviewed: false`.
- **item 54 — hover-help switch accessible name (`aria.helpToggle`):** English
  "Toggle tooltips" → "Toggle hover help" (`i18n.js`). The switch's own tip
  title is "Hover help" and the French already read *Activer ou désactiver
  l’aide au survol* — one name per control, settled for the whole family.
  French unchanged, `reviewed: true` kept.
- **item 58 — focus latch (`js/app.js` `setupTooltips`):** a pointer click on
  any anchor that takes focus (the eight `.tour-btn` lesson buttons, the gear,
  the language select) hid the hover tip on `pointerdown` and then re-opened
  it from `focusin`, so the tip came straight back under the pointer. Ported
  the Stage M `lastInputWasPointer` latch (O-Comp v1.7.0): `pointerdown`
  latches, any `keydown` releases, `focusin` opens only while released,
  `focusout` hides, Escape hides. The page's one programmatic `.focus()`
  (popover Escape → gear) follows a keydown, so the gear's tip still opens —
  keyboard-driven. Probe with real events, hover-help driven on through the
  page's own toggle, both languages: click `.tour-btn[Fragments]` → tip
  "Fragments" shown BEFORE (FAIL), hidden AFTER; Tab → "Smooth Cloud" /
  *Nuage lisse* shown before and after; Escape hides; Tab again → tip; click
  on a knob → no tip both ways (knobs never took focus from a click). 2 of 12
  checks failed before, 12 of 12 pass after, 0 page errors.

### Changed
- `tests/i18n-states.json` gains the Pitched Buzz state (5 states driven).

No DSP change: nothing under `Source/` outside `ui/public/` changed. The
render harness passes 15/15 before and after; its printed rms/peak fields are
NOT byte-comparable run to run — each voice's `juce::Random` (`GrainVoice.h:541`)
is default-constructed, i.e. time-seeded, so two runs of the SAME binary differ
(reported, not fixed: not a Stage O item). No parameter, preset or state-tree
change.

## [1.4.1] — 2026-08-31

French copy revised. Stage N of the repo-wide i18n rollout.

### Changed
- **59 French entries revised** (of 115) against the suite glossary
  (`scripts/i18n-fr-glossary.js`) and its lint (`scripts/i18n-fr-lint.js`):
  92 findings to 0, `--strict` exit 0. 13 terminology, 36 typography,
  10 meaning, 0 grammar. The visible ones:
  - **Scatter is now *Dispersion*** on the knob and in its tooltip title (it
    read *Étalement* / *Étalement temporel*, which the glossary settles on
    *spread*). The group heading follows: *Spray & Scatter* is **Dispersions**.
  - **Ten tooltip bodies now name the FRENCH control faces.** They referred to
    *Scan*, *Freeze*, *Pitch Spray*, *Scatter*, *Overlap* and *Taper* — English
    captions that do not appear anywhere on the French page, which shows
    *Balayage*, *Gel*, *Dispersion hauteur*, *Dispersion*, *Recouvrement* and
    *Fondu*. The window-shape names (*Rectangular*, *Hann*, *Gauss*, *Tukey*)
    still stay English in both languages: they are the host automation contract
    and the user reads them on the combo.
  - **One French name per control.** The Rect Click lesson button reads
    *Clic rectangulaire* rather than *Clic rect.* (its own tooltip already said
    so, and the fixed 110.5 px tour grid had 32 px to spare); the two spray
    tooltips now use their own captions' wording; the hover-help switch's
    accessible name is *Activer ou désactiver l'aide au survol*, the same words
    as its tooltip title.
  - **Typography:** straight apostrophes to typographic ones throughout (50),
    no-break spaces before `:` and `;` (35) and between a number and its unit
    (2). The on-screen-keyboard hint got back the hair spaces between the key
    letters that the English has and the French draft had dropped.
  - *Préréglages conceptuels* to *Préréglages pédagogiques*, and *Taille du
    grain* to *Taille de grain*, both suite-settled terms.
- **`<html lang>` now follows the language selector** (canon change, all
  plugins), so assistive technology reads the page in the language it is
  displayed in.

No English copy, key, tooltip binding, selector or CSS rule changed; no DSP
change. The French remains `reviewed: false` — no native speaker has read it.

## [1.4.0] — 2026-08-28

**Longer grains, a Tukey window with a Taper knob, the envelope beside the
control it explains, and a rectangular window that no longer clicks.**
Parameter set grows by one (`windowTaper`); the `windowShape` choice gains
"Tukey" as index 5. Both additions are backward compatible: the APVTS stores
denormalised values, so pre-1.4.0 sessions and factory presets restore the
same grain size and window they saved.

### Added
- **Tukey window** (`windowShape` = 5) — a flat top with a Hann-shaped fade at
  each edge, the fade length set by the new **Taper** knob (`windowTaper`,
  0–100 %, default 50 %). 0 % is the flat rectangular window, 100 % is a full
  Hann. Not a sixth LUT: the taper IS a Hann half, so the window is one phase
  remap into the existing Hann table (`WindowLuts::read` with a per-grain
  `taperEnd`, fixed at spawn by `WindowLuts::taperEndFor`). No transcendental
  in the grain loop. The Taper cell dims and locks for every other shape.
- **Envelope inset beside the Shape combo.** The UI-03 window inset moved from
  the waveform's corner into the Window group, between the Shape combo and the
  Taper knob, and now redraws on shape, taper AND grain-size changes (the rect
  guard is a fixed time, so its footprint depends on the grain length). Row
  budget measured at 270 px: combo 104 + inset 84 + knob 56 + 2 × 12 gap, all
  overrides scoped to `.group-window` — the shared combo min-width (132 px)
  wrapped the knob onto a second row.
- Render-harness gates `rect-guard-is-a-ramp` (direct `WindowLuts` probe;
  negative control with `kRectGuardMs = 0` FAILS it — verified),
  `tukey-between-rect-hann` (α = 30 % sits between rect and Hann in top-octave
  energy; α = 100 % lands within 15 % of Hann) and `grain-500ms-bounded`
  (500 ms × 200 g/s renders finite, peak 0.51). 15/15 PASS.

### Changed
- **Grain Size ceiling 200 → 500 ms.** Skew 0.35 (was 0.4) keeps the fine low
  end; the knob's midpoint now sits near 70 ms. Tooltips updated (EN/FR).
- **Rectangular window rounded off.** Root cause of the clicks: the rect LUT
  was flat 1.0 to the very first and last sample, so every grain edge was a
  full-scale step. It now carries a fixed **1 ms guard fade** at each edge
  (`WindowLuts::kRectGuardMs`), applied through the same Tukey remap — a time,
  not a phase fraction, so it stays inaudible at 500 ms and clamps to a full
  Hann inside a 2 ms grain. The pedagogical contrast survives: rect still
  carries 2.45× Hann's >12 kHz energy in the `window-rect-clicks` gate (unchanged
  numbers), and the "Rect Click" preset still selects it. Tooltip and preset
  captions reworded from "has no fade / clicks" to "flat with a 1 ms guard /
  starts and stops abruptly" (EN/FR, FR flagged `reviewed: false`).
- Inset caption "Window" → "Envelope" (it now lives inside the Window group).

### Testing
- Render harness 15/15 PASS (12 existing gates unchanged, incl.
  `window-rect-clicks` ratio 2.45 and `noteoff-click`). Negative control:
  `kRectGuardMs = 0` fails `rect-guard-is-a-ramp` AND the pre-existing
  `noteoff-click` gate — the guard is load-bearing for both.
- Headless UI render (scripts/serve-ui.js + Playwright): Window group lays out
  on one row at the 900 × 760 editor size; no console errors.
- auval + install (VST3 + AU) — see NOTES.md.


**The PAGE speaks French, not only the hover help** (Stage I batch I2, canon v2).
Every caption, heading, button face, hint, readout key, status line and tooltip
switches with a language selector in a new header gear. Value readouts and the
two drop-down menus stay English by decision (D-03 / D-01). No parameter, DSP or
audio change; the state format gains one optional property and stays backward
compatible in both directions.

### Added
- **Interface language, English + French, with no reload.** A gear at the right
  of the header opens a settings panel holding the language selector. 113 French
  entries (37 tooltip, 76 label), all machine-drafted and flagged
  `reviewed: false` — no native speaker has read them.
- `Source/ui/public/js/i18n.js`: `LANGUAGES`, `I18N` (37 tooltip pairs),
  `LABELS` (76 single strings), `I18N_EXEMPT` (4 reasoned exclusions),
  `TIP_BINDINGS` (37 anchors) and `tr()`. Embedded as `UIBinaryData::i18n_js`
  and served at `/js/i18n.js`.
- C++ language pair `getUiLanguage` / `setUiLanguage` over a
  `std::atomic<int> uiLanguage`, persisted as a plain `uiLanguage` property on
  the APVTS root — the string `"en"`/`"fr"`, restored behind an `isVoid()` gate
  because the ValueTree/XML round-trip rebuilds every property as a string var.
  A pre-1.3.0 session has no property and stays English; a 1.3.0 session opened
  by an older build ignores the property.
- `tests/i18n-states.json` drives the three states the gate cannot reach on its
  own: the popover open, the hover-help switch in its Off position, and a lesson
  preset picked. Coverage went 50/53 to 53/53 labels measured.

### Changed
- **The hover-help "?" chip MOVED into the settings panel.** It was a lone chip
  at the end of the preset bar; a plugin should not grow a second settings
  surface, and the two settings that decide what the hover help says and whether
  it says it belong together. Its storage is untouched — still `localStorage`
  under `osg.tipsEnabled` — so a preference set before this version survives the
  move. Its face is now written as "On"/"Off" through `setLabel()` behind an
  if/else, never a ternary in the argument.
- Tooltip copy moved out of `js/app.js`'s `TIPS` object into `js/i18n.js`; the
  renderer reads the anchor's own `data-tip-title` / `data-tip`, which
  `applyI18n` rewrites per language. All 34 entries plus the 8 lesson captions
  and the 12 toast / status strings were compared back to v1.2.1 byte-for-byte
  with entities decoded rather than re-typed — **141 English strings, 0
  mismatches**.
- The 34 markup anchors moved off `data-tip` (which now carries the tip BODY):
  the 15 knob cells and 2 select cells to `data-param`, moved up from the inner
  `.knob` div where nothing read it; the 2 toggles to a new `data-param`; the 4
  visualization cells and the readout strip to an id; the 8 lesson buttons to
  the `data-preset` they already carried. Tooltip listeners are delegated on the
  document, because no anchor carries `data-tip` until the first sweep runs.
- Tip bodies lost their `strong`/`em`/`code` emphasis tags. The words are
  unchanged; the renderer builds with `createElement` + `textContent` now rather
  than `innerHTML`.
- The 8 lesson captions were a `LESSONS` table written with a raw `textContent`
  assignment; they are table entries written through `setLabel()` now,
  dispatched from the C++ preset name so every key is a plain string literal.
- The toast and the source-status line were raw `textContent` writes of finished
  English; each call site names its own key now, so both elements join the
  language sweep instead of being stranded in whichever language raised them.
- **The lesson caption is the header's own full-width row.** It always was a
  `flex-basis:100%` row — it was just 100% of the 571px preset bar rather than
  100% of the 846px header. Costs nothing and removes a narrow box that both
  languages were fighting.
- **The 8 concept-preset chips are a fixed 4x2 grid, not a wrapping flex row.**
  See the geometry note below.

### Fixed
- **Pre-existing: 15 knobs and 2 combos carried `role="slider"` / `tabindex` (or
  a focusable select) with an accessible name that only existed if the tooltip
  loop happened to run.** They are named by `data-i18n-aria` now, resolving to
  the control's own tooltip title — 26 keyed attributes, 25 of 26 confirmed
  switching language by the gate (the 26th is `aria.langSelect`, whose English
  and French differ but which the vacuity counter reads once).

### Geometry (D-04) — six rules, each measured, each reverted alone
Every rule below was reverted on its own from an in-memory copy and the gate
re-run; all six re-break, so none is decoration. The two French copy
shortenings are an OR rather than an AND and are labelled as such.

1. `.title-block { flex: 1 1 0; min-width: 0 }` (was `flex-shrink: 0`). The
   block shrink-wrapped its widest child, the strapline: French made it 73.8px
   wider (275.0 -> 348.8) and, at 348.8 + the 481.7px preset bar + the 32px gear
   cluster = 862.5 in an 846px header, **the gear wrapped onto a second row and
   took 22px of header height with it** — pushing the workspace, the readout,
   the rail and the keyboard down 22px in French only. 156 elements moved.
   `flex: 1 1 auto` was the first attempt and changed nothing: flex line-breaking
   runs on the hypothetical main size before any shrink is applied. At basis 0
   the row measures 513.7 in both languages.
2. `.subtitle { min-height: 2.2em }`. Pinned to 332.3px by rule 1, the English
   strapline is one line and the French is two. Reserving the line is D-04's
   "let it wrap where the row can afford the height"; a shorter French strapline
   is the short-variant answer D-04 rules out.
3. `.group-spray .knob-label { min-height: 2.2em }`. Two of the six Spray &
   Scatter captions wrap in French and not in English ("Pos Spray" 1 line vs
   "Dispersion position" 2; "Pan Spray" 1 vs "Dispersion stéréo" 2), each
   pushing its own `#val-` readout down one line-height. Scoped to that group
   rather than all seventeen knob labels; the group already carries two 2-line
   captions in English, so the wrapped line they sit on costs nothing.
4. `#toggle-freeze { min-width: 78px }`. **French is SHORTER here** — "Gel"
   57.8px against "Freeze" 77.5px — so the button shrank 19.6px and the corner
   fleuron moved with it. 78px is the English width rounded up: English moves
   0.5px. Not applied to the other toggle, which reads "ADSR" in both languages.
5. `.grain-readout .readout-key[data-i18n="label.readoutOverlap"]
   { min-width: 91px }`. The three readout keys sit in one left-aligned strip,
   so any key's width positions everything to its right: "OVERLAP" is 50.8px and
   "RECOUVREMENT" is 90.1px, moving `#readoutOverlap`, the whole CPU item and
   `#cpuBar` 39.3px right in French. **The cost is paid in English and is
   visible**: a 40px gap opens between OVERLAP and its `×0.0`. The strip can
   afford it — content ended at x=411 in a 532px box — and "recouvrement" is the
   term the French granular literature uses, so shortening it would be the
   short-variant answer D-04 rules out. The other two keys are `sameAsEn` and
   need no pin.
6. `.preset-bar-tour` is a fixed 4x2 grid. As a wrapping flex row the eight
   chips shrink-wrapped their captions and **re-wrapped when the language
   changed**: "Async Cloud" sat on row 1 in English and "Nuage async" fell to
   row 2 in French, where the settings panel hanging from the gear above covered
   it. Four equal columns give every chip the same box in both languages, so the
   bar cannot reflow at all. The chips are 110.5px each now rather than 60–90px
   of shrink-wrap; the block is the same 460px wide and the same two rows tall.

**One French string was shortened rather than fitted, and is flagged for the
reviewer.** `label.vizScope` + `label.vizScopeHint`: the scope caption box is
261px, the English pair is one line (11.0px) and "Oscilloscope de sortie ·" +
"la forme d'onde après gain" was two (22.0px), which shrank the scope canvas
11px in French only and made the two spans' union rects intersect where they are
disjoint in English. The other three visualization cells are two lines in BOTH
languages already, so only this one flagged. It now reads "Oscilloscope ·" +
"l'onde après le gain". Reverting either half alone still passes; reverting both
fails. A reviewer may prefer the longer pair at a cost of 11px of scope canvas.

**Frame cost: 0.2px.** The keyboard panel's bottom edge is 716.2px at v1.2.1 and
716.4px at v1.3.0 inside the 754px client area, and identical in both languages;
the frame does not scroll in either version or either language. The header is
80.2px at v1.2.1 and 80.4px here — moving the lesson caption onto its own row
paid for the reserved strapline line almost exactly. **The 900x760 frame is
untouched.**

### Testing
- `check-i18n.js --plugin O-simpleGrain`: exit 0, all 15 assertions, canon v2.
- `check-i18n.js --strict-v2`: exit 0 — 11 plugins on canon v2, 0 on v1.
- `check-ui-labels.js --plugin O-simpleGrain`: **ALL CHECKS PASSED** across four
  states with **zero** non-label elements moved between English and French;
  vacuity 46/53 labels and 25/26 attributes confirmed switching;
  `dataset.label === textContent` after init, after the switch and after a state
  pass in both languages; 53/53 labels measured; no page error; every resource
  served.
- `boot-all-uis.js`: O-simpleGrain clean — 64 text, 26 aria, 0 title, 53 i18n.
  (O-Bowed and O-Reed still fail repo-wide with `Unexpected token 'export'`;
  pre-existing and out of scope.)
- Render harness: **ALL PASS, 12 probes**, at both v1.2.1 and v1.3.0.
  **The harness is NOT deterministic** — two consecutive runs of the same binary
  give `makes-sound` rms 0.0119 and 0.0121, `stress-bounded` peakGrains 158 and
  144, `uptranspose-stable` peak 2.187 and 2.084. Its printed numbers cannot be
  compared digit-for-digit across versions; the comparable quantity is the
  verdict, and that is 12/12 PASS in both. No DSP source was touched.
- `auval -a` lists `aumu OsGr OuDv`.

### Not verified
- The C++ persistence round-trip has never been executed by hand on this plugin:
  pick Français, save, quit the DAW, reopen, confirm the choice held, and confirm
  a fresh instance opens in English.
- Windows/WebView2 font metrics remain a named deferral — a French label measured
  as fitting on macOS could clip there.

## [1.2.1] — 2026-08-25

### Fixed
- **Clicks on note-off, at any settings** (ported from O-simpleFM v1.2.5; found
  by a suite-wide sweep of the per-block ADSR push pattern). Root cause: the
  processor pushed ADSR parameters into the live `juce::ADSR` amp envelope every
  block via `setParameters()`, whose `recalculateRates()` recomputes the release
  slope from the SUSTAIN level — clobbering the envelope-value-based rate that
  `noteOff()` had just computed. With sustain = 0 the recomputed rate is 0, and
  `recalculateRates()` treats a zero-rate release as finished: it hard-resets the
  envelope one block after every note-off, truncating the ringing tail to
  silence instantly — the click. (JUCE's ADSR docs explicitly forbid changing
  parameters during playback.)
  Fix in `GrainVoice.h`: envelope params are cached each block but only pushed to
  the live envelope(s) when their values actually change AND the voice is not in
  its release phase; changes made mid-release apply at the next note-on. The
  release therefore always completes at the rate captured at note-off.
- Render-harness: new `noteoff-click` probe (sustain 0, slow decay, note-off
  mid-decay) asserting the release tail still rings after note-off.

### Testing
- Render harness: ALL PASS including the new probe (preRms 0.0068 / tailRms 0.0047).
- Negative control: probe re-run against v1.2.0 voice code fails as expected
  (preRms 0.0051 / tailRms 0.0000 — the tail is truncated to exact silence one block after note-off).

## [1.2.0] — 2026-08-09

Header layout fix and a tooltip on/off toggle. UI-only — no parameter, DSP, or
state-format changes (sessions/presets load unchanged).

### Added
- **"?" button in the header toggles tooltips on/off.** Sits at the end of the
  concept-preset tour bar; state persists across editor opens (localStorage,
  default on). Disabling also hides any tooltip currently showing.

### Fixed
- **Title "O–simpleGrain" wrapped across three lines.** The header's flex layout
  let the wide preset bar squeeze the title block. The title block no longer
  shrinks (`flex-shrink: 0`, `white-space: nowrap`) and the preset bar is pushed
  to the right edge (`margin-left: auto`), so all slack goes to the title.
- **Tooltips appeared in duplicate.** `setupTooltips()` set a native `title=`
  attribute as a fallback on every `data-tip` element, so hovering showed both
  the OS-native tooltip and the custom floating one. The copy now goes into
  `aria-label` (assistive tech keeps it; no native popup) and any stale `title`
  attributes are stripped.

## [1.1.3] — 2026-08-08

First published release (version aligned with the O-simple pedagogical suite).

### Changed
- Cross-platform release builds (macOS VST3+AU, Windows VST3, Linux VST3) via GitHub Actions
- AGPL-3.0 notice headers added to all Ouaricon-authored sources

## [1.1.2] — 2026-07-16

Resolves the nine deferred Info findings from the 2026-07-15 CODE_REVIEW.md
(IN-01..IN-09). Internal quality: no parameter IDs, ranges, or state format
changed (sessions/presets load unchanged).

### Fixed
- **IN-07: grains sprayed out of range emitted constant-value (windowed DC)
  thumps.** A spawn at `playhead ± up to 100%` of the source length could start
  outside `[0, sourceLen)`, where the clamped Lagrange taps all read the edge
  sample — at 100% position spray up to half the spawns were affected. Spawn
  positions now wrap into range, consistent with the playhead's own wrap. (Under
  heavy spray the cloud now carries real signal where the thumps were.)
- **IN-03: Position-knob glide speed depended on the sample rate.** The rest-
  ease was a fixed 0.0008/sample, ~2× faster at 96 kHz than 44.1 kHz. Now derived
  in `prepareToPlay` from a τ ≈ 28.3 ms time constant (`1 − exp(−1/(τ·fs))`),
  reproducing the shipped 44.1 kHz feel at every rate.
- **IN-04: float read positions quantized near the tail of long sources.** At
  96 kHz a 10 s source spans 960k samples where float ULP is 0.0625 samples —
  fractional increments jittered pitch/interpolation for late-reading grains.
  `Grain::readPos`, the voice playhead, and the processor→voice handoff are now
  double end-to-end.
- **IN-08: source status/thumbnail refreshed on fixed timers that raced the
  decode.** The Load… flow polled 1.2 s after the *click* (stale after a longer
  browse); combo switches polled 300 ms after the change. The processor now bumps
  a source-version counter on every successful publish; the editor timer emits a
  `sourceChanged` WebView event on change, and the JS drives the thumbnail +
  truncation status from that (a pending-label handoff keeps the drop's filename
  in the status line).

### Changed (performance / internal)
- **IN-02:** the audio thread no longer runs 2×8 RTTI `dynamic_cast`s per block
  (plus more in `prepareToPlay`) — voices are cached as typed pointers at
  construction (synth-owned for the processor's lifetime).
- **IN-09:** `prepareToPlay` skips the built-in re-decode + resample when the
  published source is already at the engine rate (hosts re-prepare on every
  buffer-size change; decoding 10 s of audio each time was a pointless stall).
  The dropped/user path already skipped via the v1.1.1 CR-01 fix.
- **IN-01:** deleted the editor's dead "reserved" `fileChooser` member (all
  picking goes through the processor's own chooser).
- **IN-05:** the JS grain meter reads `kGlobalGrainCap` pushed once via WebView
  initialisation data instead of a hardcoded 192; the window-formula/σ JS
  re-implementation is pinned by explicit CONTRACT cross-references in both
  WindowLuts.h and app.js.
- **IN-06:** `applyFactoryPreset`'s 19 parameter writes are wrapped in
  begin/endChangeGesture pairs (hosts recording automation logged the ungestured
  writes oddly; strict hosts warn).

### Tests
- All 11 render-harness gates PASS; `auval` SUCCEEDED;
  `pluginval --strictness-level 10` SUCCESS.

## [1.1.1] — 2026-07-16

Resolves the 2026-07-15 CODE_REVIEW.md findings CR-01, CR-02, WR-02, WR-03,
WR-04, WR-05 (WR-01 was already fixed in v1.0.2 — see the v1.1.0 recovery note
below). No parameter IDs, ranges, or state format changed; the `adsrEnabled`
param recovered in v1.1.0 is unchanged.

### Fixed
- **CR-01: a dropped source was silently replaced by the "fire" built-in on
  every host re-prepare.** `prepareToPlay` only special-cased `embedded:`
  identities; a `dropped:<name>` identity (no disk path — WKWebView strips it)
  fell through to the missing-file fallback, so any buffer-size change, engine
  stop/start, or offline bounce discarded the user's live sound mid-session
  (and `juce::File("dropped:…")` fired a debug `jassert`). Now: the raw dropped
  bytes are retained (≤32 MB cap) and re-decoded at a new engine rate; with the
  rate unchanged the published buffer is kept as-is; with the bytes gone the
  live buffer is kept (transposed at worst) — the built-in fallback only runs
  when nothing is realisable (fresh-instance restore of a name-only identity).
  A vanished picker-file path likewise keeps the live buffer instead of
  clobbering. `setStateInformation` got the same identity guards (no
  `juce::File` on non-path strings; same-instance restores reuse the retained
  bytes). *Root cause: the state-restore fallback ran on the live-session
  re-prepare path, where the source it discarded was still published.*
- **CR-02: data race on `currentSourceIdentity` / `currentSampleRate`.** The
  COW `juce::String` identity was written from host-controlled threads
  (`prepareToPlay`, `set/getStateInformation` — VST3 hosts may call these off
  the message thread) and the message thread (drop/picker/preset callbacks)
  with no synchronization — two unsynchronized ref-count ops on one String can
  double-release (UAF). Every access now goes through a `sourceStateLock`
  CriticalSection (never taken on the audio thread); the identity accessor
  returns by value. `currentSampleRate` (plain double, same multi-thread
  pattern) is now `std::atomic<double>`. *Root cause: the sibling state on the
  atomic-publish path was never given the same care as the buffer pointer.*
- **WR-02: whole file decoded before the 10 s cap was applied.** The cap lived
  in the resampler, after a full-file allocation + decode — a 45-min WAV cost a
  ~500 MB spike and a multi-second stall, and `lengthInSamples` (int64) was
  truncated straight to `int`, so a hostile header near INT32_MAX drove a
  multi-GB allocation (`std::bad_alloc`). The decode length is now clamped to
  the cap *before* allocating (int64 math), and the truncation notice fires for
  pre-truncated files too.
- **WR-03: lesson presets randomly kept or discarded a user-loaded source.**
  `applyFactoryPreset` reset `sourceSample` to its default with everything
  else, so pressing any concept button discarded a dropped/picked source *iff*
  the last built-in choice differed from fire — invisible state deciding
  whether your sound survived. Contract now explicit: **presets keep the
  current source** (`sourceSample` is skipped in the reset); **"Granular Fire"
  alone force-loads fire** via `loadBuiltInSource` (the old `setChoice` was
  silently suppressed by the APVTS when the choice already read fire, so the
  preset didn't actually load fire either).
- **WR-04: version drift.** Sources said 1.0.1, the harness said 1.0.1, the
  installed binary said 1.1.0, PLUGINS.md said 1.1.0 (see the v1.1.0 recovery
  note). All version sources now derive from one `OSIMPLEGRAIN_VERSION`
  variable in CMakeLists.txt (the harness's hand-rolled
  `JucePlugin_VersionString/Code` included) — reconciled at 1.1.1.

### Changed (performance / internal)
- **WR-05: the audio thread no longer takes a hidden mutex per block.**
  `std::atomic_load/store(shared_ptr&)` is not lock-free (libc++ backs it with
  a global mutex pool shared across the process) — a real priority-inversion
  risk on the RT path. The audio thread now reads one genuinely lock-free
  `std::atomic<AudioBuffer*>` view per block; shared_ptr ownership stays on the
  message/host side under `sourceStateLock`, and an outgoing source is parked
  in a retired list, freed only once ≥2 audio blocks have completed since the
  swap (per the O-MicrotonalSampler v1.24.0 pattern). Behaviour identical;
  memory bound: at most one parked 10 s buffer between publishes.

### Tests
- Added render-harness gate **11 (`adsr-bypass`)** — guards the reconstructed
  v1.1.0 feature: bypass ignores a 1.5 s attack (flat velocity level at once)
  and drains within ~a grain length of note-off, while the enabled envelope
  still ramps in and tails out. All 11 gates PASS; `auval` SUCCEEDED;
  `pluginval --strictness-level 10` SUCCESS.

## [1.1.0] — 2026-06-25 (source reconstructed 2026-07-16)

**Recovery note:** v1.0.2 and v1.1.0 were built, installed, and recorded in
PLUGINS.md but their source was never committed, and the working tree was later
reverted to v1.0.1 — the 2026-07-15 code review unknowingly reviewed the
regressed tree (its WR-01 "dead keyboard" finding was the already-fixed v1.0.2
bug resurfacing). v1.0.2 was restored from `backups/O-simpleGrain/v1.0.2/`;
v1.1.0's UI delta was recovered byte-exact from the installed binary's embedded
resources and its C++ side re-implemented from the recovered spec below.

### Added
- **`adsrEnabled` parameter (19th param, bool, default ON)** — an "ADSR" toggle
  in the envelope panel. **On** = the v1.0.x per-voice A/D/S/R behaviour,
  unchanged. **Off** bypasses the envelope: each note plays at a flat velocity
  level while held and, on release, the voice simply stops launching new grains
  so the cloud fades out over one grain length through the *Window* envelopes
  (no click) — a raw, immediate gate for the pedagogical "hear the grains
  themselves" use. The A/D/S/R knobs dim + lock while bypassed
  (`.env-bypassed`); the envelope still ticks internally so a mid-note toggle
  lands on a coherent state.

## [1.0.2] — 2026-06-25

Three user-reported bugs: a dead on-screen keyboard, a dead output scope, and an
overall-too-quiet output. No parameters, IDs, ranges, or state format changed
(sessions/presets load unchanged).

### Fixed
- **On-screen keyboard produced no notes.** The WebView keyboard calls the
  `uiMidi` native function on every key, but it was never registered on the C++
  side — and the processor had no `MidiMessageCollector` and no merge of UI notes
  into `processBlock`, so the entire UI-MIDI bridge (present in O-simpleFM) was
  missing. Keys highlighted but emitted nothing. Ported the proven O-simpleFM
  pattern: `midiCollector` member + `reset()` in `prepareToPlay` +
  `removeNextBlockOfMessages()` in `processBlock` + `handleUiMidi()` +
  `withNativeFunction("uiMidi", …)` in the editor. External MIDI was unaffected
  and still works. *Root cause: the Stage-3 UI-MIDI bridge was never wired; no
  automated gate exercised it because the render-harness injects MIDI directly.*
- **Output was ~6–12 dB too quiet on sparse/single-grain patches.** The master
  stage applied a *fixed* `kHeadroom = 0.5f` (−6 dB) sized to stop dense clouds
  clipping. But a single grain peaks near the source level, so that fixed cut —
  stacked on the equal-power pan and amp envelope — left sparse patches far too
  quiet (the deferred "overlap-aware normalization" the code comment promised
  never landed; nor did the "headroom normalisation upstream" the tooltip claims).
  Replaced it with overlap-aware normalization: `normGain = 1 / max(1, overlap×0.5)`
  where `overlap = grainSize × density`. Sparse/single grains now play at full
  level; dense clouds stay tamed below clip. Smoothed via the existing `outputGain`
  ramp (click-free). *Root cause: a fixed headroom factor cannot serve both the
  sparse and dense ends of the density axis.*
- **Output scope showed nothing.** A downstream symptom of the two bugs above —
  the scope data path (post-gain ring → analyzer → `scopeUpdate` → `drawScope`)
  was correct, but with the keyboard dead and the output very quiet there was
  nothing to draw. Restored by the keyboard + loudness fixes; no scope code changed.

### Tests
- Added render-harness gate **10 (`ui-midi-keyboard`)**: injects a held note via
  `handleUiMidi` and renders with an **empty host MIDI buffer**, asserting the
  collector drains the note and the synth sustains audible output — guards the
  UI-MIDI bridge that had no coverage and shipped silent in v1.0.1.

## [1.0.1] — 2026-06-25

Code-review fixes — two correctness bugs, two real-time hot-path simplifications,
and test coverage for the bug that had none. No parameters, IDs, ranges, or state
format changed (sessions/presets load unchanged).

### Fixed
- **Velocity → Density was 100× over-scaled** — a hard switch instead of a graded
  depth. The `velToDensity` parameter is stored 0–100 (%), but `GrainVoice` consumes
  it as a 0..1 depth; the processor pushed the raw 0–100 value, so any setting above
  ~1 % slammed the effective density to its rail (1 or 200) for any non-mid velocity.
  Now scaled ×0.01 at the push site (`PluginProcessor::processBlock`). The control is
  smooth across its full travel again. *Root cause: missing unit conversion between
  the 0–100 % param range and the voice's documented 0..1 depth contract; it escaped
  Stage-2 validation because the render-harness pinned `velToDensity` to 0.*
- **Restored "load-your-own" source could be clobbered on session reload.** A
  user/dropped source restored in `setStateInformation` could be overwritten by the
  built-in chosen by `sourceSample`, because `replaceState()` queues a deferred
  `AsyncUpdater` rebuild that ran *after* the synchronous `suppressChoiceRebuild`
  guard had already been cleared. Now the restore publishes the correct source and
  then `cancelPendingUpdate()`s the queued rebuild; the ineffective guard flag was
  removed. *Root cause: a synchronous flag cannot gate a deferred async callback.*

### Changed (performance / internal)
- **No transcendentals in the per-sample grain render loop.** Equal-power pan gains
  (`cos`/`sin`) and the anti-aliasing one-pole coefficient (`exp`) are constant for a
  grain's life but were recomputed every sample for every active grain (up to 192).
  They are now computed once on spawn and stored on `Grain` (`panL`/`panR`,
  `aaCoeff`/`aaEngaged`); the inner loop is a multiply / branch + multiply-add.
  Behaviour is equivalent — purely a hot-loop hoist (CPU win scales with cloud
  density). The AA bypass edge (`state = x` at rate ≤ 1) is preserved.

### Tests
- Added render-harness gate **9 (`velToDensity-depth`)**: asserts the grain count is
  velocity-independent at depth 0 and tracks velocity at full depth — guards the
  scaling fix above from regressing (the param was previously exercised by no gate).

## [1.0.0] — 2026-06-25

First release. A pedagogical **granular synthesizer** with a field-guide "Naturalist"
WebView UI, built to make *"oh, THAT's what granular synthesis is"* land in a few
minutes — single grains, grain clouds, freeze, and the sync→async axis, each made
visible and audible.

### Synth engine (DSP)
- 8-voice polyphonic **granular** instrument. Each `GrainVoice` schedules grains from a
  preallocated `std::array<Grain, 24>` (steal-oldest when full) against a global cap of
  **192 grains** — no allocation or locks in `processBlock`, no xruns under stress.
- **Density** scheduler (1–200 grains/s) with a derived live **overlap** readout
  (`grainSize × density`); **Grain Size** 2–200 ms is the buzz↔fragments control.
- Five precomputed 2048-pt **window** LUTs (Rect / Tri / Welch / Gauss / Hann). The
  rectangular window intentionally **clicks** — a teaching artifact, not a bug.
- 4-point **Lagrange** interpolated read + overlap-add; **key-tracked resample**
  (root C3 / note 60) combined multiplicatively with Grain Pitch (±24 st) and per-grain
  Pitch Spray (0–12 st); per-grain **rate-tracking one-pole** anti-aliasing.
- **Read head**: Position (0–100%), Scan / time-stretch (±200%, reverse), and **Freeze**
  — pins the read head on one instant and sustains indefinitely, with a smoothed,
  click-free crossfade on toggle (zipper-free).
- **Spray & scatter**: Position Spray, Pan Spray (equal-power), Pitch Spray, and
  **Scatter** (0–100%) — the sync→async axis that dissolves the discrete grain-rate comb
  into broadband noise. Velocity → Density (opt-in) and velocity → amp (always-on).
- Per-voice amplitude **ADSR**; 20 ms-smoothed **Output Level** trim with overlap-aware
  headroom. `setLatencySamples(0)`.
- **Sources**: 4 embedded built-ins (fire / voice / water / piano) via
  `juce_add_binary_data`, hot-swapped on an atomic source pointer. **Load-your-own**
  short source (≤10 s) by macOS WebView content-streaming drag-drop
  (`juce::Base64::convertFromBase64`) or file-picker fallback; loaded-source identity
  persisted as custom (non-APVTS) ValueTree state.

### Interface (WebView)
- Single-page Ouaricon-Naturalist UI; all **18 parameters** two-way bound (relative-drag
  knobs, wheel, keyboard arrow-keys; two combo boxes + Freeze toggle).
- **Four live visualizations**, pushed at 30 Hz off lock-free audio-thread taps
  (`TripleBuffer` grain events + `VizRing` samples + atomic count; FFT on the message
  thread, never the audio thread):
  - **Grain cloud** — scatter accumulates as density thickens and spray widens it.
  - **Source waveform** — live per-grain read playheads, the ❄ freeze pin, and a shaded
    spray band.
  - **Oscilloscope** + **spectrum** — discrete sidebands at scatter=0 smearing to noise.
- **Window-envelope inset** that redraws on Window-shape change, and a live
  **grain / overlap / CPU** readout counting `N / 192`.
- Plain-language **tooltips** on every control, reachable by mouse *and* keyboard focus.
- **Source loading** by drag-drop or Load… picker, both granulating a user file.

### Presets
- 8 factory **concept presets**, each isolating one granular idea — knobs, combos, and
  toggle snap together with a caption and active-state, written through the APVTS:
  **Single Grain · Pitched Buzz · Fragments · Smooth Cloud · Frozen Pad ·
  Asynchronous Cloud · Granular Fire · Rect Click**.

### Validation
- `auval -v aumu OsGr OuDv` → **AU VALIDATION SUCCEEDED** (AU).
- `pluginval --skip-gui-tests --strictness-level 10` → **SUCCESS** on the installed VST3
  (parameter automation, thread-safety, state, bus layouts, fuzz). GUI-open suite folds
  into the DAW listen.
- Offline render harness **8/8** — makes-sound, density→continuity, pitch-tracks-MIDI
  (C2/C3/C4 exact), window-rect-clicks, freeze-sustains, scatter sync→async,
  stress-bounded (≤192 grains), up-transposition stable.
- 8 factory presets desk-checked against `parameter-spec.md` — all write in-range,
  finite, denormal-free APVTS state.
- Live viz animation, audible preset character, drag-drop, and host-automation→UI
  round-trip are confirmed by a DAW listen (handed over at Stage-4 close).

### Internal
- Render-harness CMake now links `O-simpleGrain_UIResources` (NAMESPACE `UIBinaryData`),
  which the Stage-3 `PluginEditor.cpp` `getResource()` requires — fixes a test-harness
  link regression surfaced when the offline harness was re-run against the Stage-3 editor.
  No product DSP, parameter, or UI change.

### Platforms
- macOS: VST3 + AU + Standalone. Windows VST3 cross-platform flags in place
  (`NEEDS_WEBVIEW2 TRUE` + `JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1` +
  `withUserDataFolder`), statically verified; Windows build **deferred to publish/CI**.
