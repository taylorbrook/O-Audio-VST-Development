# O-Formant Changelog

All notable changes to O-Formant will be documented in this file.

## [1.36.0] - 2026-12-23

Glide reaches 7 seconds again: a new Glide Range switch, 1 s or 7 s, stands beside Topology on the Synth tab. At 1 s, the default, nothing changes.

### Added

- **Glide Range (1 s / 7 s).** At 7 s, every Glide time is seven times as long, so the knob covers 0 to 7 s. A Glide value from 1.35.0 or earlier gives its old slide back. A change applies from the next note; a slide already under way keeps its time. The Glide readout and typed values are the time in effect: with the knob at 500, the readout is 500 ms at 1 s and 3.50 s at 7 s.
- The host's own text for Pitch Glide follows the switch as well, in VST3 and AU.

### Compatibility

- The Pitch Glide parameter keeps its 0 to 1000 ms range, so sessions, presets and host automation from 1.35.1 keep their glide times. All of them open at 1 s, also when the switch was at 7 s before, and so do the 16 factory presets.
- Glide Range is a new parameter (`glideRange`) at the end of the list, with version hint 2. No other parameter changes. A session saved at 7 s and opened in 1.35.1 or earlier slides at the 1 s range.

### Changed

- The Pitch Glide help says that a chord slides from the previous note closest in pitch, and names the new range. French reviewed; Chinese awaits review.

### Testing

- `tests/voice-gate` extended with [range]: slides at 7 s at five Glide times, a switch during a slide, sessions and presets without the parameter opened at 7 s, factory presets, round trips and host text. All 107 checks pass; 1.35.1 fails at the missing parameter.
- Sessions, presets and host-set values written by 1.35.1 at seven Glide settings: all 21 renders are byte-identical.
- New `tests/ui_glide_range_check.js`: the switch, the readout, typed values, automation of both parameters, and alignment in three languages. No other element on the page moves.
- Not yet listened to.

## [1.35.1] - 2026-12-22

Glide is now the full length of the slide: at 500 ms the note reaches its pitch 500 ms after it starts. No parameter, range or state-format change.

**At the same setting, slides are seven times as fast as in 1.35.0.** For the 1.35.0 feel, multiply the Glide value by seven; a 1.35.0 slide with Glide above about 140 ms is longer than the 1000 ms range now reaches. At Glide 0, which is every factory preset and the default patch, nothing changes.

### Changed

- **The Glide time covers the whole slide.** It was the time to cover the first 63 %, and an octave took about seven times as long to arrive. When the time is up, an octave is now within 1.6 cents of its pitch and two octaves within 4.8 cents. A four-octave fall is 24 cents away, and within 1 cent half as long again later. The curve keeps its shape, fast at first and easing in, and is only quicker. As before, a note that starts during a slide begins at the last note's own pitch and takes its own full Glide time.

### Fixed

- **A slow slide now reaches its pitch exactly.** With long Glide times the last steps were lost to rounding, and the note stayed off pitch for as long as it was held: up to 4.9 cents at 48 kHz and 19.6 cents at 192 kHz, with Glide at 1000 ms.

### Testing

- `tests/voice-gate` extended: distance from the target when the time is up, for ten intervals up and down, five Glide times and four sample rates; then in the whole plugin at 500 ms, including a new note during a slide, 19-EDO, a tuning change before and during the slide, Note Expression and the pitch wheel. All 72 checks pass; 1.35.0 fails 46.
- 69 renders are byte-identical to 1.35.0: 52 at Glide 0 (the 16 factory presets, the default patch and each effect) and 17 of detached notes with Glide at 500 ms.
- `tests/rt-gate` passes: no allocation on the audio thread.
- Not yet listened to.

## [1.35.0] - 2026-12-22

Pitch Glide now works in ordinary playing, and host blocks longer than the prepared size no longer break the effects. No parameter, range or state-format change.

**Patches and sessions with Glide set above 0 will now glide.** Until now the knob was silent unless more than 16 notes sounded at once, so a value left on it had no effect. Every factory preset and the default patch have Glide at 0 and sound exactly as before.

### Fixed

- **Pitch Glide slides from the previous note.** A new note takes a free voice, and the slide started from the pitch that voice last held, which only a stolen voice still had. The synth now remembers the notes played, for all voices:
  - *Lines:* a note that overlaps the one before it, or touches it (up to 10 ms apart), slides from that note.
  - *Detached notes* start on pitch, also over the ringing release of the note before. So does the first note after a preset load or a transport start.
  - *Chords:* notes struck within 30 ms of each other count as one chord. They do not slide from each other. A chord that overlaps or touches the previous one slides voice by voice, each note from the nearest note of the previous chord, so repeated and common notes stay still.
  - *More than 16 notes:* the new note slides from the last note played, no longer from the pitch of the voice it takes over.
  - The slide runs between the tuned pitches (temperament, .scl, .kbm and Note Expression). The pitch wheel moves the whole slide. A key the .kbm leaves unmapped connects nothing. A key held only by the pedal does not count as held.
- **A host block longer than the prepared size no longer writes out of bounds.** With Chorus on, such a block (offline bounce, some hosts' first block) overran a buffer inside the chorus, which could crash the host. Chorus, Delay and Reverb also lost the dry signal past the prepared size. The effects now run in chunks of at most the prepared size.

### Changed

- The Pitch Glide help says when a note slides. The French and Chinese texts await review.

### Testing

- New `tests/voice-gate`: the pitch at which each note starts and the course of the slide (lines, touching and detached notes, chords, steals, 19-EDO, Note Expression, pitch wheel, unmapped keys, preset load, transport start), and a 1024-sample block after prepare (256), one effect at a time, under Guard Malloc. All 39 checks pass; 1.34.6 fails 19 of them, with a Guard Malloc crash in Chorus.
- At Glide 0, 52 four-second renders are byte-identical to 1.34.6: the 16 factory presets and the default patch at two block sizes, and each effect at three. With Glide at 500 ms, 17 renders of detached notes and a chord from silence are byte-identical too.
- `tests/rt-gate` also plays its seven stimuli with Glide on: no allocation on the audio thread.
- Not yet listened to.

## [1.34.6] — 2026-12-11

**New A4 REF dial. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- The Tuning tab's A4 REF knob is now the suite's fluted dial, edited in place in the plugin's own copy of the shared tuning panel to match scala-tuning-engine 3.4.0: fluted rim, smooth cap, brown ink index line and a printed 7-dot scale with larger dots at 400 Hz, 440 Hz and 480 Hz. It replaces the plain parchment knob and its indicator bar.
- Only the index turns, about the knob centre by construction, so the WR-19 pivot correction of the old bar is no longer needed. Size (50 px), position, caption, readout and drag are unchanged.

### Testing

- Gate counts equal 1.34.5: check-ui-labels 718 PASS, ui_tip_render_check 1794 PASS; check-i18n --strict-v2 passes.
- Renders at 800 x 600, 1x and 4x, in en / fr / zh-Hans, in 54 views that show the knob (every tuning gate state and each visualization mode): every box outside the knob moves 0 px; the closest dot sits 9.5 px from the A4 REF caption below it. A same-session pixel compare against the previous build differs outside the knob in two 3-pixel cells only (at most 3/255), both of which also flicker between two loads of the previous build.
- Drag gives the same values and master-tune calls as 1.34.5; host values 400 / 420 / 480 Hz put the index at -135 / -67.5 / +135 deg. Double-click, Alt-click and the wheel still do nothing on this knob, and its tooltip is unchanged.

## [1.34.5] — 2026-12-11

**New dials. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- The 45 dials are now the suite's fluted dial from the shared fluted-dial module 1.2.0: fluted rim, smooth cap, brown ink index line, printed dot scale with larger dots at minimum, centre and maximum. Only the index turns.
- They replace the seed knobs with their indicator bars and centre caps.
- They draw at 47 / 38 / 30 px (Synth and bottom row, Effects, consonant envelope) at the same centres inside the unchanged 55 / 44 / 38 px click areas, so the printed scales clear the section titles, the Effects headers and the Delay Mode select, and the readouts above the consonant envelope.
- The tuning panel and its A4 REF knob are unchanged.
- Captions, readouts and click areas do not move.
- The consonant envelope still dims its dials, scale included, when it is set to auto.

### Testing

- check-ui-labels 718 PASS and the tooltip render check (1794 passed), unchanged from 1.34.4; check-i18n --strict-v2 passes.
- Renders at the editor frame (800 x 600) with the right column scrolled to the top, a third, two thirds and the bottom, 1x and 4x, in en / fr / zh-Hans across rest and all 16 gate states plus the Effects tab again, the Synth tab again and the consonant envelope set to auto, with every keyboard focus ring near a dial: every box outside the dials moves 0 px; the closest dot sits 1.0 px from the keyboard focus ring of the Delay Mode select (Delay Mix, while that select has focus; Synth dials 1.5 px from the section titles, consonant envelope 1.4 px from its readouts).
- Drag, readout and dial double-click value entry and Alt-click on Glottal Rd, Output Gain, Chorus Rate and Consonant Attack give the same values as 1.34.4; host values put the index at -135 / -67.5 / +135 deg for 0 / 0.25 / 1; nothing lifts and no dot moves on hover or while dragging.

## [1.34.4] — 2026-11-26

Voice stealing and the held-note list no longer allocate on the audio thread. Same voice picks, same MIDI handling, bit-identical audio. No parameter, preset or state change.

### Fixed

- **Voice steal no longer allocates.** JUCE 8.0.15 `MPESynthesiser::findVoiceToSteal` clears its member `Array` (which frees the storage) and re-adds every voice, so each steal past the 16th held note did a heap allocation in `processBlock` (2 per steal in the gate). `FormantSynthesiser` (now in `FormantSynthesiser.h`) overrides it with a line-for-line port of the JUCE policy over a fixed stack array: oldest-first, lowest and highest held notes protected, same preference order. `noteOnTime` is private in JUCE, so `noteAdded` stamps each voice's onset from its own counter right before `startVoice()`. The v1.30.1 unmapped-key filter still runs first.
- **Held-note list no longer allocates.** The synth runs on `RtMPEInstrument` (copied from O-Contrabass 1.12.5), a legacy-mode port of `juce::MPEInstrument` with fixed note storage. The stock instrument's `Array<MPENote>` reallocated as notes were added and shrank on removal. `turnOffAllVoices` also releases the `RtMPEInstrument`'s notes.

**Gate:** new `tests/rt-gate` (macOS `malloc_logger`, built with `-DOUARICON_BUILD_TESTS=ON`), 7 stimuli: rising steals, steals with released voices, repeated pitches, sustain, 16-channel expression mix (pitch wheel, pressure, CC74/CC70 with LSBs, sostenuto, velocity-0 note-offs, retrigger, CC121/CC123), hold 96 / release all ×3, `turnOffAllVoices` mid-stream. Ported: 0 allocations in `findVoiceToSteal` over 648 steals and 0 across `renderNextBlock`; the v1.34.3 pipeline made 1319. Ported pick == stock JUCE pick 648/648. 2018/2018 listener callbacks match the v1.34.3 pipeline in order, and audio is bit-identical on all 7. Negative control (oldest-first sort reversed) fails pick and audio on every stimulus with steals.

## [1.34.3] — 2026-11-03

TuningEngine brought up to scala-tuning-engine 3.3.0 where the module is ahead (261029-md9 convergence step 3). O-Formant keeps its own KBM engine, which is still ahead of the module: Scala-spec unmapped keys, linear size-0 maps, a .kbm that also applies in 12-TET mode, session restore of the loaded .kbm, and the linear-mapping export. Default tuning, every temperament, tonic, master tune and stretch give the same frequency table as 1.34.2. Only malformed .scl and .kbm files behave differently. No parameter, preset or state change.

### Fixed

- **A .kbm that claims more than 128 keys is rejected** (WR-12). It used to be clamped to 128 and loaded.
- **A .kbm key that comes out non-finite, below 1 Hz or above 100 kHz plays at 12-TET.** Before, a Bohlen-Pierce top octave reached 115 kHz, a 7-key map put the bottom keys near 0.5 Hz, and an octave degree past the scale's range underflowed most keys to 0 Hz. The octave degree is now clamped to 4096, the .scl ceiling, rather than 128.
- **A .kbm with no positive reference frequency follows the master tune.** It was a fixed 440 Hz.
- **.scl degree counts outside 1–4096 are rejected**, and a tab after the count is accepted (IN-08/WR-11).
- The frequency table rebuild locks once instead of once per note (CR-05).
- Module 3.2.0/3.3.0 KBM-reference accessors added: `getKbmReferenceNote()`, `getKbmReferenceFrequency()`, `setKbmReferenceFrequency()`. Nothing in O-Formant calls them yet.

The 1c5dca67 Scala-mode fix (`setCustomIntervals()` switches to Scala mode) was already in O-Formant.

**Gate:** module parity dump, 1.34.3 tree vs module 3.3.0: 23/23 required cases equal, and the `kbm.map_huge` divergence accepted in step 1 is gone. A 1.34.2-vs-1.34.3 engine dump agrees on 143 of 149 cases: all 120 no-KBM tables (10 presets × tonic 0/2/7 × A4 440/432 × stretch 1/1.02, with the export), plus x-keys, out-of-range keys, linear size 0, the .kbm in 12-TET mode, middle-C reference, tonic rotation, short and negative maps, and reset. The 6 cases that differ are the malformed inputs above. All 13 .kbm session round-trips reproduce. Installed-binary renders are bit-identical to 1.34.2.

## [1.34.2] — 2026-10-19

### Fixed

- **Clicking another dial now applies a typed value.** With a value-entry field open, pressing on a different dial left the field open and its readout frozen. The press now applies the typed value and closes the field before the new drag starts.

## [1.34.1] — 2026-10-19

### Changed

- **Output level now starts at −6 dB** on new instances (it was 0 dB). It was already the last stage of the chain, smoothed, and left alone by presets — only the default moved. Saved sessions recall their stored level unchanged.
- **Double-click a dial to type a value** — Enter or click away applies, Esc cancels. Double-clicking a readout opens the same field. **Alt/Option-click resets** a dial to its default (new — the dials had no reset before); the defaults come from the plugin itself through a new `getParameterDefaults` native function.

## [1.34.0] - 2026-09-27

**Every caption now meets WCAG AA, nothing renders below 9px, and the house
serif actually renders.** MINOR: a UI pass (review R4/R5), per
`.planning/quick/archive/2026-Q3/260924-nho-…/260924-nho-UI-DESIGN-REVIEW.md` Phase C. No DSP,
parameter, range, state format or i18n key changed. The knob JS is untouched,
so R7 (keyboard/ARIA knobs) is deferred.

### Ships in this release

**This is the first release since v1.25.2 (2026-07-01). The download contains
every version from v1.25.3 to v1.34.0.** Each version has its own section below.
The list summarises them because they ship as one download.

- **Sound changes. Saved sessions and presets will sound different.** v1.31.0
  re-renders the voice across the pressed half of Voice Quality. v1.32.0 changes
  glide, bend, consonant bursts, the reverb away from 48 kHz, and EQ sweeps.
  v1.29.1 makes releases follow the Release knob (CR-02); before, they were cut
  off or stretched. No parameter ID, range or type changed, and older sessions
  and presets still load.
- **Lyric mode (v1.33.0, v1.33.1).** A syllable now sings the vowel written after
  its consonant. Before, an L, R, W or Y onset replaced the vowel. Consonant
  loudness now follows natural speech, and the lyric window highlights the
  syllable being sung, not the next one.
- **Code-review fixes (v1.29.1–v1.32.2).** Every Critical and Warning finding in
  the v1.29.0 review is resolved, along with most Info findings. Fixes include
  the first-echo chirp after enabling Delay or Reverb, Delay Time reaching its
  full 2 s above 96 kHz, and Partch 43-Tone now having all 43 degrees (it had 41).
- **State.** A session reloaded without opening the UI now restores its tuning
  (v1.25.3). Before, it played in 12-TET at A=440. The session state also stores
  lyric syllables and the KBM mapping (v1.30.0).
- **Interface languages.** French (v1.26.0) and Simplified Chinese (v1.29.0).
- **Hover help.** Every control has a tooltip (v1.27.0), and a settings switch
  turns hover help off (v1.28.0).
- **UI (v1.34.0).** All text meets WCAG AA contrast, nothing renders below 9px,
  and EB Garamond is bundled.

### Changed

- **Palette tokens.** The page had 8 custom properties (all
  `--tuning-*`), and the review counted 133 hex literals. The `<style>` block now has 22 `:root` colour tokens,
  8 `*-rgb` triples and 0 hex literals outside `:root`. Every rgba wash reads
  `rgba(var(--x-rgb), a)`. The tuning-panel failure message's inline
  `#8B7355` now reads `var(--text-muted)`.
- **AA inks** (from `ouaricon-naturalist-001`):
  - Walnut `#8B7355` stays for borders, rules and rings. As text it read
    3.27–3.66:1. Walnut **text** (tabs, section heads, knob readouts,
    segmented/topology captions, lyrics buttons, the gear, the tuning muted
    text) moves to `--text-muted #6A5641`, which reads 4.78–5.68:1 on every
    ground here.
  - Moss fills (topology/segmented active, lyrics Loop/Enable active, FX On)
    keep their colour and take `--moss-ink #1A2A10` (5.74:1). Cream on moss
    read 2.16:1.
  - Sage fills under light text deepen to `--sage-deep #4A6B35`: the current
    syllable chip, the pressed hover-help switch, Generate and Export HTML
    (white 3.75:1 → 6.09:1).
  - Green text (the syllable counter, the preset ‹ ›, the gear when open)
    moves to `--sage-ink #3C5C1A` (5.44–6.26:1).
  - The FX Off state has `--brown` on the seed fill (5.26:1, was 3.10:1).
  - The "Save failed" flash is `--sienna #8B3A1A` (5.64:1, was 4.10:1).
  - Lyrics help, placeholder and consonant pad captions had `#B8A590` or walnut
    at 0.6 (1.94–1.97:1). They now use `--text-muted`.
  - Past syllable chips are de-emphasised by colour (`--text-muted`), not
    `opacity: 0.5` (2.9:1).
- **Canvas text** (invisible to `measure-ui`):
  - vowel and consonant pad letters and the consonant readout: ink at
    0.4–0.5 → solid `#6A5641` (5.35:1);
  - the Lyrics caption and the F1–F5 markers: moss/sage at 0.6 → `#3C5C1A`
    (5.90:1).
  - The lyrics-mode wash is now painted on the ground before the labels,
    not over them (it faded them to ~3.7:1).
- **9px floor.** These were 8px and are now 9px: knob readouts, FX bypass
  buttons, lyrics help, consonant pad captions, matrix and rotation table
  cells, and the canvas F-markers and consonant readout. The zh `line-height`
  pins move to the 10/9 group, and the rotation-table `th` pin moves to
  9/9.
- **Bundled EB Garamond** (`modules/ui/eb-garamond`, direct embed): 4
  SOURCES, 4 `getResource()` branches, and the stylesheet linked before the
  page's `<style>`. The 15 `'Garamond', 'Times New Roman'` stacks fold into
  `--font-serif`, with the bare `'Garamond'` lead dropped. The 31 tuning-panel
  form controls leave Arial for the same stack. Courier stays for phonemes as
  `--font-mono`. The canvases ask for `'EB Garamond'` and repaint once the
  face loads (`document.fonts.load`). CDP resolves every sampled node to EB
  Garamond, where before it was Times New Roman plus Arial.
- **Re-measured pins:**
  - tonic caption 40 → 42px (TONIQUE 41.5);
  - Stretch caption 51 → 53px (ÉTIREMENT 52.02);
  - rotation `Mode` column 30.56 → 32.19px;
  - preset ‹ › 16 → 19px (EB Garamond draws the chevrons smaller).

### Testing

- `measure-ui --contrast` (en / fr / zh-Hans, 492 text nodes each):
  - below AA: 123 → 0 (25.0% → 0%);
  - under 9px: 344 → 0;
  - min ratio: 1.94 → 4.93 (median 11.82).
- `check-ui-labels`: pass (the tonic, Stretch and rotation pins were
  re-measured to get there).
- `check-i18n`, `i18n-fr-lint`, `i18n-zh-lint` and `ui_tip_render_check`
  (1794): pass.
- Headless screenshots of all four tabs reviewed before and after.
- No page errors.
- Regression surface: UI files only (`index.html`, `main.js` canvas text,
  CMake binary data, and 4 resource branches). No DSP, parameter or state
  code was touched, so no render null test was run.

## [1.33.1] - 2026-09-25

PATCH. The lyric window now highlights the syllable being sung.

### Fixed

- **The highlight ran one syllable ahead.** The page polled the engine's
  `currentIndex`, which is the syllable the next note will take (a note-on
  returns `idx` and stores `idx + 1`). After the first note the chip, the
  counter and the XY pad cursor all showed the upcoming syllable. With
  looping on, the last syllable was sung while the first was highlighted.
  The engine now records the syllable each note-on takes (`lastIndex`,
  cleared to −1 on load, edit and reset). `getLyricsPosition` reports it as
  `index`, and the next syllable as `next`. Before the first note nothing is
  highlighted and the pads preview the first syllable.
- **The highlight disappeared after a text edit** until the next note. The
  poll only re-rendered when the index changed, so it now also re-renders
  when the text changes.

## [1.33.0] - 2026-09-25

Lyric-mode accuracy. Syllables now sing the vowel you wrote after a consonant,
and consonant loudness follows natural speech. MINOR. Lyric mode only: manual
consonant/vowel controls and all presets sound exactly as before.

### Fixed

- **L, R, W and Y replaced the vowel.** An onset approximant overwrote the
  syllable's vowel for the whole note, so "L AA" held an L and "Y UW" sang
  "ee". A glide after a stop ("P L AY") was never read. Approximants are now
  onset glides: the note starts on the L/R/W/Y formants, holds 25 ms, then
  moves into the vowel (τ 20 ms).
- **Vowels between the pad anchors came out wrong.** Lyric vowels went
  through the XY inverse-distance morpher, which only has A E I O U R L as
  anchors. Measured F2 against Hillenbrand 1995 targets: IH 1093 Hz vs
  2034 Hz (the R anchor 0.08 away gave it an F3 of 1682 Hz, so it sounded
  like "er"), AE 1110 Hz vs 1952 Hz (sounded like "ah"), UH 715 Hz vs 1122 Hz.
  Lyric notes now read F1–F5 directly from a per-phoneme table
  (`dsp/ArpabetFormants.h`, Hillenbrand F1–F3). The pad cursor still moves.
- **Diphthongs were static.** AY, AW, OY, EY and OW now move from nucleus to
  offglide (starting at 90 ms, over 160 ms).
- **CMU stress digits dropped the vowel.** `AA1` or `IY0` matched no phoneme,
  so the vowel was discarded. Trailing digits are now stripped.
- **Every vowel, nasal and glide onset hissed.** The consonant burst fired on
  every note, even with no consonant: a −8 dB default-place noise burst plus
  a dip in the voice. In lyric mode the burst now fires only for an obstruent
  onset.
- **Consonant loudness was inverted.** There were two causes.
  - The page sent place values on the locus grid (S 0.33, SH 0.55). The
    frication bank reads a different grid (alveolar 0.5, post-alveolar
    0.75), so S came out half-flat and SH like S. The consonant engine's
    place band-pass also sat in series with the bank at a different centre.
  - The burst ignored the per-phoneme level.

  Measured noise-to-vowel before: F +2 dB, V 0 dB, TH −1 dB, S −8 dB,
  K −29 dB. Each consonant now sends a frication-bank place and a
  calibrated gain. Lyric noise is white into the bank (Klatt topology, no
  extra place band-pass). Levels follow Fry's phonetic power ordering,
  relative to the vowel: SH −10, CH −12, ZH −14, S −16, JH −16, T/K −17,
  Z −20, P/HH −20…−22, D/G −22, F −24, B/V −26, TH −28, DH −30 dB.
  /p t k/ aspiration is trimmed 10 dB (from −5 to −15 dB re vowel).
- **/h/ is aspiration.** HH noise now goes through the vocal-tract (cascade)
  bank, so it takes the colour of the following vowel.
- **CH/JH frication was too short.** Manner 0.15 → 0.45, which gives about
  45 ms of frication after the release.

### Notes

- Vowel Focus and MPE timbre (the vowel-Y offset) act on the XY pad, so they
  no longer affect lyric vowels. Manual mode is unchanged.
- A session saved before 1.33 plays its stored lyric schedule the old way
  until the editor is opened. The page then re-parses the text and sends the
  new targets.
- Calibration was done with an offline replica of the lyric voice chain
  (glottal source → cascade, flat noise → frication bank → tanh, AA reference,
  velocity 0.8).

## [1.32.2] - 2026-09-25

Third Info-tier sweep of the v1.29.0 `CODE_REVIEW.md` (`/improve-review-info`):
IN-17, IN-18 and IN-24 (semantics + i18n part). PATCH. Only Partch 43-Tone
changes pitch; every other tuning plays exactly as before.

### Fixed

- **Partch 43-Tone had 41 degrees (IN-17).** 11/10 (165.0 ¢) and 20/11
  (1035.0 ¢) were missing from `EmbeddedTunings.cpp`, so every degree above
  150.6 ¢ sat one or two keys lower than it should. The table now has all 43
  degrees, each within 0.05 ¢ of its exact ratio. Only O-Formant's table is
  fixed. The `scala-tuning-engine` module and the other plugins' copies are a
  separate follow-up.
- **Tabs are keyboard- and screen-reader-accessible (IN-24).** The tab bar is a
  `tablist` with `role="tab"`, `aria-selected` and `aria-controls` on each tab,
  and each tab panel has `role="tabpanel"`. Only the active tab is in the Tab
  order. Enter or Space activates a tab, and the arrow keys, Home and End move
  between tabs. The tabs are still `<div>`s and no CSS changed.
- **The gear button reports its state (IN-24).** It now carries
  `aria-controls` and an `aria-expanded` that follows the popover on every
  path: the button itself, click-away and Escape.
- **Generated scale names are localized (IN-24).** "Harmonics a-b" and
  "Rank-2 (…c, n notes)" now come from `tr()` (`js.scaleNameHarmonics`,
  `js.scaleNameRank2`; fr at `reviewed: false`, zh-Hans at `'mt'`). A stored
  name keeps the language the UI was in when the scale was generated.

### Changed

- `TuningEngine.h` now documents both meanings of the tonic (IN-18, left as is
  on purpose). Without a KBM, the tonic moves the anchor by 12-TET semitones
  and the intervals are not rotated. With a KBM, it rotates the scale by
  scale degrees.

### Verification

- Build and install passed; `auval -v aumu OuFm OuDv` passed.
- check-i18n (44 plugins), check-ui-labels, i18n-fr-lint and i18n-zh-lint all
  pass with 0 findings. `tests/ui_tip_render_check.js` passes (1794 checks).
- Live page check (serve-ui + browser). ArrowRight, ArrowLeft (wrapping),
  Home, End and Space each move `aria-selected`, the roving tabindex, the
  active panel and focus together. `aria-expanded` follows the gear toggle,
  click-away and Escape. The tuning panel loads with its new `i18n.js`
  import, and `tr()` resolves both names in en, fr and zh-Hans.

### Notes

- IN-24 still open: knob focus, mouse wheel, double-click reset and fine drag.
  Also open: IN-10 and IN-21 (category navigation).

## [1.32.1] - 2026-09-25

Finishes IN-12 from the v1.29.0 `CODE_REVIEW.md` (`/improve-review`). v1.32.0
fixed the damping and modulation halves of the finding; this fixes the
diffusion half. PATCH: output is unchanged at 44.1 kHz and above.

### Fixed

- **The reverb's first diffusion stage read the wrong delay below ~36 kHz
  (IN-12).** `process()` reads the raw `kDiffusionDelays` constant (142
  samples for stage 0), but `prepare()` sized each buffer from the
  sample-rate-scaled length. At 32 kHz and below, stage 0 got a 128-sample
  ring. `142 & 127` wrapped the read to 14 samples, so that stage acted as a
  much shorter allpass. Buffers are now sized from the larger of the scaled
  length and the raw constant, so the read never wraps. At 16 kHz, stage 2
  wrapped too, and at 11.025 kHz and below, stages 1 and 2 did as well; all
  are fixed. From 44.1 to 192 kHz every buffer is the same size as before, so
  output is bit-identical there.
- Diffusion times stay fixed in samples. Scaling them to the 48 kHz
  reference, like the tank delays, would change the reverb's colour at
  44.1 and 96 kHz. That was left out of this PATCH.

## [1.32.0] - 2026-09-25

Second Info-tier sweep of the v1.29.0 `CODE_REVIEW.md`
(`/improve-review-info`): the eight findings v1.31.1 listed as audible. MINOR,
following that note and the v1.31.0 precedent: no parameter ID, range, type
or state format changed, but glide, bend, consonant bursts, the reverb away
from 48 kHz and EQ sweeps sound different. Needs a listening pass on the
factory presets.

### Fixed

- **Pitch bend lagged behind the wheel, and a note started with the wheel
  already bent slid up to it (IN-01).** The bend was folded into the Glide
  smoother's target. It is now applied after the smoother, so the wheel is
  immediate and Glide shapes only note-to-note movement. Tuning, Note
  Expression and bend still multiply.
- **Glide started from whatever a voice last played (IN-02).** A voice that
  finished its release kept its old pitch as the glide source, so a later
  chord slid in from unrelated notes. It is now cleared when the release
  ends, and on the unmapped-note early-out. Glide still applies when a
  voice that is still sounding is retaken.
- **Switching Formant Topology clicked (IN-11).** Cascade ↔ Hybrid turns
  cascade stages 4–5 from resonators into band-passes with the old state
  still inside, and the bank Parallel skips holds stale state and targets.
  A switch now clears both banks and snaps onto the current formants.
- **High-manner consonant bursts were cut off at 13.5 % (IN-14).** The burst
  decay `exp(−rate·t)` with rate 12 − 10·manner ends at `exp(−2)` at the
  fricative end. It is now rescaled from `(e^{−rt} − e^{−r}) / (1 − e^{−r})`,
  so it still peaks at 1 and ends at exactly 0. Plosives are effectively
  unchanged (rate 12: end level 6·10⁻⁶).
- **The host tail was a fixed 5 s (IN-04), shorter than Release alone
  (up to 10 s).** Offline bounces could cut the tail. The tail is now computed
  from the current settings: release, plus the delay to −60 dB when delay is
  active, plus reverb pre-delay and RT60 when reverb is active. A constant
  would have to be ≈ 291.5 s, because 2 s of delay at 0.95 feedback alone
  takes 269.3 s to fall 60 dB.
- **Renders were not reproducible (IN-06).** Vibrato jitter and aspiration
  noise used clock-seeded `juce::Random`. Both are now seeded per voice at
  `prepare()`, with distinct constants. Seeding per note would have repeated
  the same breath noise on every note.
- **The reverb changed colour and modulation depth with sample rate
  (IN-12).** The tank damping one-pole and the 16-sample mod excursion were
  per-sample constants. Both now follow the 48 kHz reference that every
  reverb delay length already uses. Damping maps to `a^(48000/sr)` and
  excursion scales by `sr/48000`. At 48 kHz the reverb is unchanged: the
  mapping returns its input exactly for all 1,060,320,052 float damping
  values in [0, 0.7]. At 44.1 kHz, damping 0.7 becomes 0.678, and the
  excursion becomes 14.7 samples.
- **EQ sweeps zippered (IN-15).** Coefficients were recomputed once per host
  block. Gains (linear) and Mid Freq (multiplicative) now glide over 20 ms,
  and the coefficients follow in 32-sample sub-blocks while any of them
  moves. This is still allocation-free (`ArrayCoefficients`). Re-enabling
  the EQ snaps to the current settings instead of gliding from stale values.

### Testing

- Build is clean, with no new warnings. `auval -v aumu OuFm OuDv`: PASS.
- `ui_tip_render_check` (1794), check-i18n, fr-lint, zh-lint and
  check-ui-labels: all PASS.
- pluginval strictness 10 (VST3, in-process, parameter fuzz): SUCCESS.
- No render-based null or positive control: there is no render harness for
  O-Formant, and the v1.31.1 null host was not kept. The arithmetic claims
  above were checked in a standalone program. Listening pass pending.

### Notes — still open from CODE_REVIEW.md

- **Chosen resolutions, not yet applied** *(applied in v1.32.2)*:
  - IN-17: fix O-Formant's Partch 43 table only (add 11/10 = 165.0 ¢ and
    20/11 = 1035.0 ¢). The shared module and five other copies follow
    separately. This moves every degree above 11/10 onto a different key.
  - IN-18: document and leave (cross-plugin tonic semantics).
  - IN-24: semantics and i18n only. That covers tab roles and tabindex, the
    gear's `aria-expanded`, and localised generated scale names.
- **Open:**
  - IN-10 (aspiration burst at a fixed 0.6 phase vs Te).
  - IN-21 (category and prev/next navigation).
  - IN-24 interaction work (focusable knobs, wheel, double-click reset,
    fine drag).

## [1.31.1] - 2026-09-24

Info-tier sweep of the v1.29.0 `CODE_REVIEW.md` (`/improve-review-info`):
eleven IN-* findings, in whole or in part. PATCH: no parameter ID, range, type
or state format changed. Audio is bit-identical to v1.31.0 at 44.1 and 48 kHz
(see Testing). The one audible change is intended: at 176.4 kHz and above,
Delay Time now reaches its full 2 s.

### Fixed

- **Delay Time stopped at 1 s at 192 kHz (IN-16).** Both delay lines were a
  fixed 192000 samples, so the WR-07 guard capped any longer time. `prepare()`
  now sizes them from the sample rate: 2 s plus 4 samples for the Lagrange
  taps. The guard stays in place. Measured at 192 kHz with a 1.9 s delay-only
  setting: the first echo arrives at 1.000 s in v1.31.0 and at 1.900 s now.
- **A 12-TET session reopened in Scala mode (IN-19).** Restoring the saved
  intervals always switched the tuning engine to Scala mode. The mode is not
  saved, so restore now infers it. It returns to 12-TET mode only when all
  three hold:
  - the saved preset is Equal 12-TET;
  - the saved name is the one 12-TET mode writes;
  - the intervals are still that preset's own.

  An edited 12-TET scale keeps its edits, and a 12-EDO loaded from the
  library stays a Scala scale. An out-of-range `preset` value is now read as
  Custom instead of being cast to an enumerator that does not exist. A
  restored session renders bit-identical to v1.31.0 (state round-trip test).
- **Saving a preset showed the wrong name, and a failed save said nothing
  (IN-21, save part).** The file is written under a sanitised name ("a/b" →
  "ab"), but the preset bar showed what you typed. `savePreset` now returns
  the sanitised name and the bar shows it. A failed save now shows "Save
  failed" (fr "Échec de l’enregistrement", zh-Hans "保存失败") in the name slot
  for 2.5 s, then the previous name returns. Causes include a factory name,
  an unwritable folder, or a name that sanitises to nothing. New I18N key
  `js.savePresetFailed`.
- **Tuning panel: the interval rows ignored a tonic change (IN-22a).** The
  row labels are derived from the tonic, but `setTonic` updated only the
  tonic readout. The list is now rebuilt, keeping its scroll position.
- **The XY pads and the ADSR display were blurry after moving the window to a
  display with a different pixel density (IN-22c).** Each canvas read the
  display's pixel ratio once, at start-up. A `matchMedia` watch, re-armed at
  each new ratio, and a `ResizeObserver` per canvas now re-run the setup when
  the ratio or the box size changes. A change made while a tab is hidden is
  applied when the tab is shown.
- **Consonant pad glyphs collided with the captions and the readout
  (IN-23a/b).** Measured at the shipped 800×600 frame, in all three languages:
  - p overlapped "Lab" by 34 px², and k overlapped "Vel" by 24 px². In
    zh-Hans, t also touched 齿龈 by 0.8 px².
  - The readout crossed f by 19–27 px².

  The plosive and fricative rows now each move as a unit, just far enough to
  clear the captions and the readout by 1 px. The distances come from boxes
  measured at draw time. For the readout, the box is the largest of the three
  manner words in the current language, so the row does not move as the
  cursor does. Re-measured: 0 px² overlap in en, fr and zh-Hans.
- **Lyrics playback redrew both XY pads every 80 ms, and poll ticks could
  overlap (IN-23e).** The pads are now redrawn only when the target moves,
  when animation starts, or when the Synth tab comes into view. A new tick
  waits for the previous native call to return.
- **Robustness, no audible change:**
  - The voice NaN guard now also resets the spectral-tilt filter state,
    which feeds back on itself, and snaps the Rd and coupling smoothers and
    the glide to finite values. Before, one NaN silenced the voice until the
    next note (IN-03).
  - The glottal table read is clamped at the end of the frame, so a phase
    that rounds to 1.0f no longer reads one past it (IN-07).
  - The 6 kHz frication band is clamped to 0.45·sr, a no-op at 13 333 Hz and
    above (IN-09).
  - `scaleName` reads now take the tuning lock (IN-20).
  - The tuning-library list is serialised by `juce::JSON` instead of string
    concatenation. It parses deep-equal to the old output on all 24 entries
    (IN-24k).

### Changed (comments / docs)

- Corrected stale comments:
  - The lyrics poll interval is 80 ms, not 50 (IN-23d).
  - `languageIndex()` also maps zh-Hans to 2, not only "fr" to 1 (IN-24h/i).
  - VowelData holds 7 targets, not "5 cardinal vowels": the 5 cardinal
    vowels plus the approximants /r/ and /l/ (IN-24j).
- Added I18N_EXEMPT rows, scoped to their elements, for the cents unit
  symbols `ct` (Vib Depth readout) and `c` (tuning-panel interval unit)
  (IN-24g).

### Testing

- **Null test** with a VST3 host written for this sweep, rendering a 4-note
  phrase. IN-06's clock-seeded vibrato jitter makes unmodified builds
  non-reproducible, so both sides were rebuilt out of tree with the same
  test-only fixed seed.
  - v1.31.0 against v1.31.1: **bit-identical** in six cases: defaults,
    Creature Growl, and a stress case, each at 48 and 44.1 kHz. The stress
    case is Hybrid topology, sibilance 0.95, delay at 1.9 s with 0.7
    feedback, and reverb and chorus on.
  - A state round-trip (save, restore into a fresh instance, render) is also
    bit-identical.
  - The 192 kHz delay case above is the positive control.
- check-i18n, fr-lint, zh-lint, check-ui-labels and ui_tip_render_check all
  PASS for O-Formant. boot-all-uis reports no page errors.
- auval `aumu OuFm OuDv` and pluginval 10 (VST3): see the commit record.

### Notes — still open from CODE_REVIEW.md

- **Audible, for a MINOR with a listening pass:** IN-01 (bend and glide),
  IN-02 (glide source), IN-06 (vibrato seed), IN-10 (aspiration burst vs Te),
  IN-11 (topology-switch click), IN-12 (reverb SR dependence), IN-14a (burst
  truncation), IN-15 (EQ zipper), IN-17 (Partch 43 missing 11/10 and 20/11;
  the same table is in the shared tuning module and five other plugins).
  *Resolved in v1.32.0: IN-01, IN-02, IN-06, IN-11, IN-12, IN-14a, IN-15.*
- **Needs a design decision:**
  - IN-18 (tonic semantics): cross-plugin, better fixed in the module.
  - IN-04 (tail length). *Resolved in v1.32.0.*
  - IN-21 (category and prev/next navigation).
- **Feature work (MINOR):** IN-24a–e. Covers keyboard and ARIA access for
  tabs, knobs and the gear, wheel, double-click reset and fine drag, and
  localised generated scale names.
- **Closed without change:**
  - Already fixed: IN-08 (v1.31.0), IN-13 and IN-14b (v1.30.0).
  - IN-24f: the UI already shows `ct`.
  - IN-22b: the drag listeners are already on `document`.
  - IN-23c: measured, the overlay adds 0 px to the column's 350 px of real
    overflow.

## [1.31.0] - 2026-09-24

Wave 3 of the v1.29.0 `CODE_REVIEW.md`: the timbre findings deferred from
v1.29.1 / v1.30.0 (CR-01, WR-01, WR-11, WR-15, WR-17). MINOR: the voice
re-renders across the pressed half of Voice Quality, so saved sessions and
presets sound different. No parameter ID, range, type or state format changed.
With this wave, every Critical and Warning finding in the review is resolved.

### Changed

- **The pressed half of Voice Quality rendered the wrong waveform (CR-01).**
  `solveAlpha` zeroed the open-phase integral alone, without normalisation.
  That function tends to 0 as α → −∞, so for every Rd ≤ ~0.8 (table steps
  0–57) Newton converged on α ≈ −4000…−7900. The open phase underflowed and
  the fallback `Ee = −1` produced a near-silent open phase with a
  positive-polarity spike, the opposite polarity to every other step. The LF
  model balances open + return phase over the whole period with α > 0. The
  table is now built from the full-period net area (Ee = 1, E0 chosen so the
  phases meet at −1 at Te, written with e^{α(t−Te)} so it cannot overflow),
  solved by bracketed bisection on α > 0. Across all 128 steps the solver
  finds exactly one root and zero mean area (checked on a float64
  prototype). Measured (parallel topology, /a/, A3): level across Rd
  0.3–0.85 went from a 21 dB slope (−49 → −28 dB) to flat within 2 dB.
  H1–H2 now rises almost steadily with Rd, from −7 dB pressed to +14 dB
  breathy. Presets that sat in the broken zone come up +11 to +19 dB (Creature
  Growl, Sci-Fi Choir, Formant Bass, Glitch Vocal, Natural Tenor, Pressed
  Baritone, Child Voice), level with the presets that were never affected.
- **The breathiest setting had the sharpest closure (WR-01).** The ad-hoc
  piecewise OQ ramp reached 0.98 at Rd 2.7 (Fant gives ~0.79), so the return
  phase was shorter than Ta and `1 − e^{−εD} = εTa` had no root. Newton
  parked on its ε = 0.1 floor, and the return phase began at 17–80 % of −Ee
  (a step at Te). Rg now comes from Fant's own regression,
  `Rg = 0.25·Rk / (0.11·Rd/(0.5+1.2·Rk) − Ra)`. Ta is clamped to 0.9·(Tc − Te)
  and ε is solved by bracketed bisection, which always has a root.
- **Every note swept Rd, and MPE expression was dropped at note-on (WR-11).**
  The running Rd target added `(pressure − 0.5)·0.8` (−0.4 with no pressure)
  while the note-on Rd left it out. Every note therefore slid Rd by
  −0.4 × Rd Mod Depth over 20 ms, and non-MPE playing sat permanently below
  the knob. The offset is now centred: `pressure · 0.4` (no pressure = no
  offset, full pressure = +0.4 as before), applied identically at note-on and
  in the running target. Note-on also seeds pressure and timbre from the note
  instead of zeroing them (JUCE starts a note at pressure 0 and timbre
  centre, so a note with no expression still seeds 0/0).
- **Shimmer pitched up +19 st instead of an octave (WR-15).** The shifter
  advanced `readPos` by 2 per sample while the write head advanced 1, so the
  read head moved at 3×. It now advances by 1 (2× read speed). The 4-head Hann
  overlap is still unity. Measured: the tail's A-series energy (octaves of the
  played A) over the +19 st E-series grows from +0.3 dB to +7.5 dB over the
  tail, where it stayed near 0 dB before. The review's second (PLAUSIBLE) claim,
  loop gain > 1 at Shimmer 1 + Size 1, did not reproduce: the tail decays in
  both builds. The old +19 st path, however, pinned at full scale indefinitely
  at Shimmer 1 + Size 0.5, and the octave path now decays to silence there. No
  injection scaling was added, because `(1 − feedbackGain)` would all but mute
  shimmer at large sizes.
- **Cascade/hybrid ignored vowel gains and the Singer's Formant boost; the
  near-Nyquist gain estimate undershot (WR-17).** `CascadeFormantBank`
  hard-coded `gain = 1`, so the hybrid topology's parallel F4/F5 sat at 0 dB
  for every vowel, and the +4 dB Singer's Formant boost reached only the
  parallel bank. `updateCoefficients` now takes the vowel gains and applies
  them to the hybrid's parallel stages. Series stages stay at unity, because in
  a Klatt cascade the resonators set the relative formant levels themselves. The
  normalisation peak is now the exact |H(e^{jθ})| of the resonator instead of
  the `2(1−r)sinθ` floor, and formants clamp to 0.45·sr instead of
  Nyquist − 100 Hz. Measured at A3: hybrid /o/ 2.4–3.3 kHz share −22.0 → −43.8 dB
  (table: −20/−40 dB). Hybrid Singer's Formant now lifts that band +6.8 dB.
  Pure cascade already lifted it +19 dB through the F3–F5 clustering and
  narrowing, so it needs no extra gain. Cascade /r/ at Shift +24 / Spread 2:
  the old estimate normalised the whole voice down to −73.6 dB RMS, and it is
  now −45.8 dB with the >18 kHz share down 13 dB.

### Testing

- Before/after renders of all 16 factory presets (PresetHost VST3 harness,
  48 kHz / 512, 4-note phrase), plus a targeted Rd sweep, shimmer, hybrid and
  near-Nyquist set. All outputs finite.
- auval `aumu OuFm OuDv` PASS; pluginval strictness 10 PASS (VST3).
- Listening pass on the 16 presets is still owed (the level change on the
  pressed presets is intended; check that each preset still reads as its
  name).

## [1.30.1] - 2026-09-24

Four regressions from v1.30.0. PATCH: no parameter ID, range, type or state
format changed.

### Fixed

- **The first echo after enabling Delay or Reverb chirped (WR-16 regression).**
  `DelayProcessor::reset()` snapped the time glide to its *previous* target,
  and the processor calls `reset()` before that block's `setTime()`. The first
  echo therefore glided over 100 ms from a stale time (or from the 375 ms
  seeded in `prepare()`), which is audible as a pitch sweep. The reverb's
  size and pre-delay glides were seeded to 0.5 / 0 ms in `prepare()` and never
  re-seeded by `reset()`. Both effects now snap to the live parameter values on
  the first block after `prepare()` or `reset()`. Knob and automation moves
  while running still glide.
- **A `.kbm` was ignored in 12-TET mode but still saved and exported.** The
  frequency table applied the keyboard mapping in Scala mode only. The KBM
  buttons show in every mode, and choosing the *Equal 12-TET* temperament
  switches to 12-TET mode, so a loaded mapping went silent while the Clear
  button, the saved session and the `.kbm` export all still reported it.
  12-TET mode now applies the mapping to a 12 × 100 c scale, so what is saved
  is what plays. The Scala path and the 12-TET path share one mapping routine
  (`calculateKBMFrequency`), which also covers Scala mode with an empty scale.
- **A key left unmapped by the `.kbm` could cut a sounding note dead (WR-03 ×
  WR-07).** With voice stealing on, an unmapped key stole a voice, and
  `noteStarted()` then released it without the 3 ms declick tail. Unmapped
  keys are now filtered in `FormantSynthesiser::noteAdded()` before a voice is
  chosen, so they never claim or steal one.
- **A `.scl` ratio could load as NaN or ±inf (WR-08 gap).** Only the cents
  branch checked that the pitch was finite. A digit string too long for a
  double parses as inf, so `inf/inf` loaded a NaN degree into the tuning
  table. Ratio pitches must now be finite, and a token with more than one `/`
  (e.g. `3/2/5`, which used to load as 3/2) is rejected, which rejects the
  whole file as for any malformed pitch line.

## [1.30.0] - 2026-09-24

Wave 2 of the v1.29.0 `CODE_REVIEW.md`: behaviour fixes that do not re-render
the voice (CR-03, CR-06, WR-03, WR-04, WR-06, WR-09, WR-14, WR-16, WR-18), plus
the four findings the review left unscheduled (WR-07, WR-08, WR-19, WR-20).
MINOR: no parameter ID, range or type changed, and older sessions and presets
still load. The session state gains two additive properties (`syllables` on
`lyricsEngine`, `kbm` on `tuningEngine`), and four `tuning_*` parameters are no
longer offered for automation (see WR-04).

### Fixed

- **CR-03 — Formant glides were cut at every block boundary.** Both formant
  banks called `setTransitionTime()` every block, and `SmoothedValue::reset()`
  snaps current = target. Every vowel glide therefore stopped at the end of the
  block: at 256 samples / 48 kHz an /a/→/i/ glide ran 5.3 ms of its ~20 ms, and
  at 64 samples it was near-instant. The Transition knob barely worked, and
  offline renders differed from realtime. The ramp is now re-armed only when
  the time changes, carrying the in-flight position. The first coefficient
  update of each note snaps onto that note's formants, so a note doesn't glide
  up from the previous note's vowel or from 0 Hz.
- **CR-06 — Lyrics only had syllables while the editor was open.** Only the
  page can parse lyric text, and the session saved the text alone, so a
  reloaded session bounced offline with the UI closed sang no syllables. The
  parsed schedule is now saved as `syllables` in the `lyricsEngine` child and
  restored without the editor. Re-sending an unchanged schedule is a no-op, so
  opening the editor no longer restarts the lyric mid-song. Empty text always
  clears the schedule on restore, so session B can't inherit session A's
  lyric. The lyric now restarts at syllable 1 whenever the host transport
  starts, so two bounces begin on the same syllable. *A session saved before
  1.30.0 has text only: open the editor once and save, and it then renders
  headless.*
- **WR-03 — The 17th note was dropped.** `MPESynthesiser` does not steal by
  default, and releases can run for up to 10 s. Voice stealing is now on
  (JUCE's heuristic: oldest released voice first, lowest and highest held
  notes protected). JUCE steals by calling `noteStarted()` on a voice that is
  still sounding, so the stolen note's last output sample decays over a 3 ms
  tail instead of stepping to 0.
- **WR-04 — Pitch-bend range was fixed at ±2 st.** Bend came from
  `getFrequencyInHertz()`, which uses the legacy-mode range. The voice now
  applies `note.pitchbend × tuning_pitchBendRange` (1–48 st). The parameter
  is read through a cached pointer, and `setLegacyModePitchbendRange()` is
  never called, because it releases every note. `tuning_masterTune`,
  `tuning_tuningMode`, `tuning_octaveStretch` and
  `tuning_temperamentPreset` are now **non-automatable**. The tuning panel
  writes the engine directly and a saved session restores the engine's own
  values over them, so a host lane on them never did anything. Their IDs are
  unchanged.
- **WR-06 — Keyboard mappings weren't saved and couldn't be cleared.** The
  loaded `.kbm` is now saved as text in the `tuningEngine` child and restored
  with the session. A session without one clears any previous mapping. A new
  **Clear .KBM** button (`clearKBMFile`) returns to linear mapping. It shows
  only while a KBM is loaded, spanning both columns of the file grid, so the
  default panel layout is unchanged.
- **WR-07 — KBM behaviour diverged from the Scala spec.**
  - `x` keys and keys outside the file's first..last range played 12-TET
    instead of staying silent. They are now 0 Hz in the tuning table, and the
    voice skips them without sounding.
  - The formal octave (octave degree) was ignored; each mapping pattern now
    steps by that degree's pitch.
  - Map size 0 is linear mapping instead of a 12-key map.
  - Degrees beyond the scale size wrap into the next period instead of being
    clamped.
- **WR-08 — The `.scl` parser misread valid files.**
  - A blank description line (legal) was skipped, so the count line became the
    name.
  - Negative-cent pitches were dropped, because −1 was the error sentinel.
  - Trailing text after a pitch was mis-parsed.
  - Short or malformed files loaded partially.

  The first non-comment line is now always the description, a stray blank line
  above a real description is still tolerated, and only the first token of a
  pitch line is read. Pitches come back as `std::optional`. A file whose pitch
  count doesn't match its declared count, or that contains a malformed pitch
  line, is rejected.
- **WR-09 — Presets carried state over and moved the output level.**
  - A preset applied only the parameters its file listed. The factory bank
    omits the effects rack, `consonantVOT`/`consonantTransition` and
    `lyricsEnabled`, so those carried over from the previous preset. Everything
    is now reset to defaults before a preset applies.
  - All 16 factory presets and every user save included `outputGain`. It is no
    longer written, and it is ignored in older files. The `tuning_*`
    parameters are session state and are likewise not saved, loaded or reset
    by presets.
  - Factory preset files were rewritten on every construction, host scans
    included. They are now written only when missing or changed.
- **WR-14 — The onset/release breath boost depended on buffer size.** The
  50 ms aspirated-onset boost and the 40 ms release breath were evaluated once
  per block, so a 2048-sample block held +4.5 dB for the whole block. Both are
  now evaluated on the voice's 32-sample update.
- **WR-16 — Delay time, reverb size and pre-delay clicked.**
  - All three stepped at block rate, which clicked on every move. Each now
    glides per sample over 100 ms: delay time tape-style, reverb size across
    all eight tank lengths plus loop gain.
  - The pre-delay line was only written while pre-delay was above 0, so
    raising it from 0 replayed old audio. It is now always written.
  - Below one sample of pre-delay the input passes straight through (the
    reviewed IN-13 blend with ~370 ms-old audio no longer occurs).
- **WR-18 — Consonant→vowel handovers stepped in one sample; ping-pong didn't
  bounce.**
  - Voiceless-fricative suppression dropped from full to zero the moment the
    consonant envelope reached Off. It now follows the envelope.
  - Aspiration's full suppression now releases over a 4 ms ramp instead of
    stepping the glottal source from 0.3 to 1.0 at an arbitrary phase.
  - Ping-pong fed L and R into their own lines, so a centred source gave
    identical taps on both sides. It now feeds the mono sum into L only.
- **WR-19 — Knob needles pivoted off-centre; readouts changed format after
  load.**
  - The page is border-box, so a needle's positioned box sits inside the 2 px
    border. Pivots moved 23.5→21.5 px (main), 19→17 px (FX), 16→14 px (small),
    and the tuning A4 knob's `bottom center` → 15 px (it pivoted 3 px high).
  - Readouts now format per unit: times show in ms below 1 s and in s above,
    FX amounts in %, dB and semitones to 1 dp, and vibrato depth in ct. The
    two placeholders that didn't match their formatted defaults were updated
    (`5.50 Hz`, `0.0 st`).
- **WR-20 — Exporters wrote wrong or unsafe output.**
  - The `.scl` description went into the HTML export's `<title>`/`<h1>`
    unescaped. It is now HTML-escaped.
  - The export forced a 1200 c period whenever the last interval was ≤ 1200,
    giving wrong ET deviations for non-octave scales. It now uses the scale's
    real period.
  - The pitch circle counted the period as a note ("13 notes" for 12-TET).
  - With no KBM loaded, the `.kbm` export wrote a 12-key map at note 69 / A4,
    while the engine anchors on 60 + tonic. It now writes what plays: map size
    0, reference = middle = 60 + tonic at its 12-TET frequency, octave degree
    = scale size.

### Added

- `tuning.clearKbm` I18N entry: en "Clear .KBM", fr "Retirer .KBM"
  (`reviewed: false`), zh-Hans "清除 .kbm" (`reviewed: 'mt'`, below the 'bt'
  ship bar until a reverse pass). `tests/i18n-states.json` gains a state that
  reveals the button, so `check-ui-labels` measures it in all three languages.

### Deferred

- **v1.31.0 (timbre re-render, listen pass on all 16 presets):** CR-01 +
  WR-01, WR-11, WR-15, WR-17.
- **Info tier:** IN-01..04, IN-06..24 (`/improve-review-info`). IN-13 is
  resolved as a side effect of WR-16. *(v1.31.1 cleared part of this list;
  see its Notes for what remains open.)*

## [1.29.1] - 2026-09-24

Wave 1 of the v1.29.0 `CODE_REVIEW.md`: the twelve findings that fix bugs
without re-rendering the voice. PATCH — no parameter ID, range, type or state
format changed. One audible change is intended: **releases now follow the
Release knob** (CR-02).

### Fixed

- **CR-02 — Releases were cut off or stretched.** `renderNextBlock` called
  `adsr.setParameters()` every block. In JUCE 8 that recomputes the release
  rate from the SUSTAIN level and overwrites the rate `noteOff()` had derived
  from the level the note was actually at. With Sustain 0, a note released
  during attack/decay stopped dead one block after note-off. With Sustain > 0,
  the tail ran far too long (released at 1.0, sustain 0.1, release 10 s gave a
  ~100 s tail). Parameters are now re-applied only when a value changes, never
  after note-off; a knob moved during a release takes effect at the next
  note-on.
- **CR-04 — Consonant Atk / Hold / Decay knobs did nothing.** The page asked
  for `consonantAttackSlider`, `consonantHoldSlider` and `consonantDecaySlider`
  relays the editor never created. The parameters and DSP were fine, but the
  knobs were unbound, and their readouts fell back to "0.00" after load. Added
  the three relays (before `webView`) and attachments (after it).
- **CR-05 — Preset Save was a no-op on macOS.** Save used `window.prompt()`,
  and JUCE's WKWebView UI delegate implements no text-input panel (checked in
  `juce_WebBrowserComponent_mac.mm`), so `prompt()` returned `null` and the
  handler returned early. Save now calls a new native function,
  `promptPresetName`, which opens a JUCE `AlertWindow` pre-filled with the
  current preset name. The caption and both button labels come from the page
  in the active language; `js.save` and `js.cancel` are new I18N entries. The
  preset bar is unchanged, so its pinned French and Chinese geometry is
  unchanged.
- **CR-07 — Loading a `.kbm` detuned everything and overwrote A4.** The file's
  reference frequency went through `setMasterTune()`, which clamps to 400–480
  Hz. A standard middle-C map (261.63 Hz) became 400 Hz, about 735 cents
  sharp, and the session then saved `masterTune=400`. The KBM reference now
  has its own member (`kbmReferenceFreq`, clamped 1–20000 Hz) used by the KBM
  lookup and the `.kbm` exporter, and A4 is left alone.
- **CR-08 — A malformed `.kbm` could crash the host.** Map size was taken from
  the file unbounded; `2000000000` meant ~2 billion `push_back`s on the
  message thread. Map size is now clamped to 0–128 and octave degree to ≤ 128.
- **CR-09 — The Rank-2 generator could hang the DAW UI.** The generator was
  clamped against the raw, unclamped period, and `reduceAndSort` reduced by
  subtracting one period per loop: ~6e9 iterations for a typed 1e13, and
  never terminating once `c - period == c` in double precision. The period is
  now clamped first and non-finite input replaced. Reduction uses `fmod`, with
  a guard for a non-positive period. The panel also clamps typed values, since
  an `<input type=number>`'s min/max never bounds what is typed.
- **WR-02 — A manner change during a burst could blast full-scale noise.**
  The burst envelope read `cachedBurstDuration` / `cachedBurstDecayRate`,
  which `updateCoefficients()` rewrites every block. A shorter duration
  mid-burst made `progress` negative and `exp()` overflow to inf, giving
  ~68 ms of full-scale noise or a NaN voice reset. Length and decay rate are
  now latched in `triggerBurst()`.
- **WR-05 — note-expression module allocated on the audio thread.**
  `updatePendingFromEvents` built a `std::map` on every block containing a
  VST3 note-on. It is replaced by a fixed 64-slot array scanned newest-first,
  keeping the map's last-NoteOn-wins behaviour; the raw-event queue was
  already capped at 64. Shared module `note-expression` bumped 1.1.1 → 1.1.2.
  The other consumers get the fix on their next rebuild.
- **WR-10 — The page went stale when the host restored state.** The preset
  name, lyrics text and loop, UI language and tuning panel were read once at
  load, so a host preset menu, A/B compare or undo with the editor open left
  them showing the old session. `setStateInformation` now bumps a generation
  counter; a 5 Hz editor timer sends `stateRestored` to the page, which
  re-reads all four. The generation is only marked seen while the WebView is
  showing, because `emitEventIfBrowserIsVisible` drops events while hidden.
  Separately, deleting all lyrics now clears the engine: `setLyrics` skipped
  an empty list, so the old syllables kept playing.
- **WR-12 — Re-enabling an effect replayed old audio.** Bypassed (or mix ≈ 0)
  effects skip processing and were never reset, so turning the delay back on
  replayed up to 2 s of old echoes, and the reverb its old tail. Chorus,
  delay, reverb and EQ now `reset()` when they switch from inactive to active.
  All four resets are allocation-free.
- **WR-13 — Output gain started at unity for 50 ms.** The smoother is
  constructed at 1.0, and `reset()` in `prepareToPlay` does not move it, so a
  −60 dB session played its first 50 ms at 0 dB. `prepareToPlay` now sets the
  smoother to the saved gain.
- **IN-05 — NaN passed through the output clipper.** `jlimit` passes NaN (all
  comparisons are false), and the reverb tank and delay feedback then keep
  recirculating it. The output stage now checks for non-finite samples; on
  one, it silences the block and resets the effects chain.

### Deferred (CODE_REVIEW.md waves 2–3)

Still open, by design:
- **v1.30.0 (behaviour changes):** CR-03, CR-06, WR-03, WR-04, WR-06, WR-09,
  WR-14, WR-16, WR-18.
- **v1.31.0 (timbre re-render):** CR-01 + WR-01, WR-11, WR-15, WR-17.
- **Not yet scheduled:** WR-07, WR-08, WR-19, WR-20, IN-01..04, IN-06..24.

Note on WR-10 and CR-06: a restore with the editor open re-parses the lyrics
and re-sends the syllables, which restarts the lyric at syllable 1. That is
the CR-06 position behaviour, and it is fixed with CR-06.

## [1.29.0] - 2026-09-06

O-Formant speaks Simplified Chinese. Stage 4 wave 4d of the zh-Hans rollout,
the heavy plugin of the wave: **245 emitter rows** — 63 hover-help entries with
their bodies and 124 on-page labels — across the synth, lyrics, tuning and
effects tabs and this plugin's own 1068-line tuning panel. MINOR: a language is
added; no parameter, range, type or state format changed, and the English and
French pages are byte-identical in geometry to 1.28.1.

### Added

- **`zh-Hans` on every `I18N` and `LABELS` key**, and the Simplified Chinese
  endonym in the language selector, its markup copied byte-for-byte from a
  shipped wave-4c plugin rather than retyped.
- **The CJK font tail on every stack that can receive a Han codepoint**, and an
  installed face on the twelve that had none. Twelve declarations named Garamond
  and then fell straight to the serif generic; Garamond is not installed on the
  build machine, so under a Chinese document language those 21 nodes rendered
  this plugin's ENGLISH through a Chinese face. Three more named Times New
  Roman and three named Courier New — both installed — and took the tail alone.
- **A form-4 rule for the 31 form controls the tuning panel builds at runtime.**
  A `<button>`, `<input>` or `<select>` takes its face from the UA stylesheet,
  not from an ancestor, so all 31 resolved to a bare `Arial` no file in this
  plugin declares. Arial is kept FIRST in the new rule so the Latin metrics of
  the English and French arms do not move.
- **28 unitless `line-height` pins and two floors.** Each pin is the leaf's own
  measured English content line box over its own font-size, derived per line at
  the 800 x 600 shipping frame across all 15 states. The two floors are not
  line-height cases at all: `Intervals (11 notes)` wraps to two lines in English
  and to one in Chinese, and the rotation table's first column is auto-sized by
  a `Mode` header that is 3.20 px narrower in Chinese.

### Changed

- **The settings hover-help no longer says the panel holds the interface
  language and nothing else.** It has held two controls since 1.28.0 added the
  hover-help switch, so that sentence had been false for two releases — as had
  the comment above it, which said the same thing in stronger terms.
- **The language hover-help no longer names the selector's options.** A list
  written into the copy goes false every time a language is added; the body now
  says what the control does and leaves the list to the control.
- **`tests/ui_tip_render_check.js` derives its language list from the table**
  where it carried a hand-written array, and its height assertion now requires a
  DIFFERENCE rather than growth. The old form demanded that the non-English pass
  be strictly taller, which is true of French and false of Chinese — this run
  measures the tallest tip at 125.3 px in English and French and 110.0 px in
  Simplified Chinese, so the gate would have hard-failed a page on which nothing
  was wrong.

### Review level

Every Chinese row ships at **`reviewed: 'bt'`** — machine-drafted, then read
back through a blind reverse pass with the English withheld, the row ids salted,
repository access forbidden and every one of the 245 triples read. Two rows were
re-authored because the reverse read returned a NEIGHBOURING control's name: the
glottal Shimmer knob, whose first rendering came back as "Amplitude Jitter" with
the Jitter knob immediately beside it, and the consonant pad's `mixed` manner
readout, which came back as "Mix". A correction round with a fresh salt, a fresh
session and a different model returned "Amplitude Perturbation" and "Affricate"
and corrected nothing further.

`reviewed: 'native'` stays OPEN. No native Simplified Chinese reader has passed
over this copy.

### Note on Han line boxes

A Han glyph's line box under `line-height: normal` is roughly 30% taller than a
Latin one at the same font size. That is why this release carries 28 line-height
pins rather than a single global rule: every pin is a measurement of this page,
not a constant.

## [1.28.1] - 2026-09-03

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


## [1.28.0] - 2026-09-03

A switch for the hover help. The tooltip layer this plugin already had could
not be turned off; twenty of the suite's forty-three plugins already carried
that switch and twenty-three did not. This closes one of the twenty-three.

### Added

- **A hover-help switch in the settings popover.** `#tips-toggle`, a second
  `.settings-row` under the language selector, on the newer `#tips-toggle` /
  `label.hoverHelp` convention rather than the older `#help-toggle` spelling.
  It gates the tooltip renderer's own `show()` — a delegated renderer has no
  bindings to unbind — and persists under the localStorage key
  `ofmt.tipsEnabled`.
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

- **The second row costs nothing, but it had to be a SIBLING to cost nothing.** This popover is `display: block`, and the language caption and its `<select>` sit inside one `.settings-row`. Dropped in after the `</select>` the new row landed INSIDE that row, and `check-ui-labels` [7] reported four moved non-label elements — `#settings-popover` dx=-4.0 dw=+4.0 and `#lang-select` dx=-15.0 — because a French caption inside a space-between row pushed the panel's own `min-width: 168px` box wider. Reparented as a sibling with a `.settings-row + .settings-row { margin-top: 6px }` rule (a gap on the parent does nothing on a block container), the panel measures **y 34..117, 168 x 83 px — byte-identical in English and French** in an 800 x 600 frame, and [7] reports **0 moved**.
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

### Also driven

- `tests/ui_tip_render_check.js` [8] counts **eleven** non-`[data-param]` anchors,
  not ten — `#tips-toggle` joined `#gear-btn` and `#lang-select`. The number
  still names what it counts rather than being a bare literal.


## [1.27.2] - 2026-08-31

Defects found by reading the French against the code. Stage O of the repo-wide i18n rollout.

### Fixed

- **item 63 — Formant Spread tooltip:** the body said the spacing is multiplied
  "around the first one". Both filter banks scale each formant's distance from
  the MEAN of the five shifted frequencies — `Source/dsp/FormantFilterBank.h:98-107`
  and `Source/dsp/CascadeFormantBank.h:106-116` both compute
  `centerOfMass = Σ shiftedFreq / 5` and `finalFreq = centerOfMass + (shiftedFreq −
  centerOfMass) × spread`, and the pad overlay (`main.js applyShiftSpread`) does the
  same — so F1 moves too, in the opposite direction from F4/F5. The body now reads
  "Scales how far each of the five formants sits from their average frequency."
  French: *Multiplie la distance de chacun des cinq formants à leur fréquence
  moyenne.*, `reviewed: false`. Title, range sentence and the two banks unchanged.
  Tip height 94.6 px → 94.6 px in both languages (body 162 → 172 chars en,
  171 → 186 fr; still three lines at the 260 px width).
- **item 22 — A4 reference lost on session reopen (Stage M3 finding 7):** the
  tuning panel's A4 REF and Stretch knobs write the engine directly
  (`PluginEditor.cpp` `setMasterTune` / `setOctaveStretch`) and never the
  `tuning_masterTune` / `tuning_octaveStretch` parameters; `getStateInformation()`
  saved neither, and `setStateInformation()` pushed the never-updated parameters
  (440 Hz / 1.00) back into the engine. `PluginProcessor.cpp` now writes
  `masterTune` and `octaveStretch` into the existing `tuningEngine` state child and
  restores them after the parameter push, guarded with `isVoid()` and read with
  `getDoubleValue()` (a non-parameter number on this tree round-trips through XML
  as a string). Pre-1.27.2 sessions carry neither property and load exactly as
  before. Offline save/reopen probe (fresh processor, `getStateInformation` →
  `setStateInformation`): A4 442.00 / stretch 1.0500 reopened as **440.00 / 1.0000
  before**, **442.00 / 1.0500 after**, note 69 → 442.000 Hz; the untouched-default
  control arm reads 440.00 / 1.0000 both ways.
- **item 22, the half the panel owned:** the A4 REF knob had no read path, so a
  restored engine at 442 sat under a readout of *440.0 Hz*, and every drag started
  from a literal 440 — a second drag threw the first away. `PluginEditor.cpp` gains
  `getMasterTune` beside `getOctaveStretch`; `tuning-panel.js` reads it in
  `loadInitialState()` (guarded to a finite number, since the ui-stub invents a
  value for any native fn it does not know) and each drag now starts from the
  value the knob shows. This is the shape the shared `scala-tuning-engine` panel
  already carries; the vendored copy predated it.

### Notes

- Parameter IDs, preset format and state-tree keys unchanged; the two new
  properties are additive on the `tuningEngine` child. `tuning_masterTune` /
  `tuning_octaveStretch` remain host-visible parameters nothing listens to —
  automating them does nothing live, as before. Reported, not changed.
- Gates: `check-ui-labels` 0 non-label elements moved (unchanged), `check-i18n`
  ALL CHECKS PASS, `i18n-fr-lint --strict` 0, `tests/ui_tip_render_check.js`
  exit 0 (tallest 125.3 px both languages), `boot-all-uis` 43/43, 0 DEAD,
  O-Formant 0 late (unchanged), `auval -v aumu OuFm OuDv` PASS, installed
  plist 1.27.2.

## [1.27.1] - 2026-08-31

French copy revised. Stage N of the repo-wide i18n rollout.

### Changed

- **60 of 182 French entries revised** against the suite glossary
  (`scripts/i18n-fr-glossary.js`) and its lint, which went from 85 findings to 0
  under `--strict`. 29 terminology, 36 typography, 1 agreement, 4 meaning, 2
  reasoned exemptions. The most visible: **Sauver → Enreg.** on the preset bar
  and on both tuning-panel save buttons, **Relâche → Relâchement**,
  **Rétroaction → Réinjection** on the delay, **Jitter → Gigue**, **Écart →
  Étalement**, **Glissé → Portamento**, **Pente → Inclinaison**, **Ampleur du
  vibrato → Profondeur du vibrato**, **Chatoiement → Shimmer** on the reverb,
  **Harm. initiale / finale → Harmonique de départ / de fin**, and no-break
  spaces before every `:` `;` and unit (`5 dB`, `440 Hz`, `2000 ms`).
- **Two `plugiciel` became `plugin`** in the Consonant Level and Output Gain
  tooltips. The suite settled on *ce plugin*, masculine, 2026-08-31.
- **Four French sentences said something the English does not.** The Rd Mod
  tooltip's French title was the knob's caption rather than the parameter name
  and had lost "Depth"; the consonant pad's body called the corner readout an
  *affichage d'angle*, a calque; the Transition Time body had dropped "between
  vowels"; and the Pitch Glide body's *démarre juste* reads as "starts in tune"
  rather than "starts on pitch". The formant-bandwidth clause was singular where
  the English is plural. No English copy was changed.
- **`<html lang>` now follows the language selector** (canon change, all
  plugins), so assistive technology reads the page in the language it is
  displayed in.

### Notes

- **Two glossary exemptions, both the same one.** The consonant envelope's HOLD
  stage keeps *Tenue* where the glossary asks for *Maintien*, because *Maintien*
  is already this page's Sustain caption, on the same tab, three rows away. Width
  is not the reason — *Maintien* measures 32.50 px in the 42 px cell. Recorded as
  a `termNote` on `label.hold` and `tip.consonantHold`.
- **`reviewed: false` is unchanged on all 182 entries.** That flag means a native
  speaker read the string. This pass was a second machine reading against a
  glossary and a lint; the `i18n.js` header records it, the flag records them.
- No `en` value, key, `TIP_BINDINGS` row, `I18N_EXEMPT` entry, selector or CSS
  rule was touched. Verified by importing both revisions and comparing.

## [1.27.0] - 2026-08-31

### Added — Hover-help, in both languages (Stage M batch M3)

Every control on the page now has a tooltip: a title and two or three sentences saying what the control does, when to reach for it, and the range it covers. 57 entries, English and French, `reviewed: false` on every French one.

**The copy alone would have been invisible, and three green gates would have said so.** Canon v2's `applyI18n()` writes `data-tip-title` and `data-tip` **attributes** onto the anchors named in `TIP_BINDINGS` and stops there. Before v1.27.0 this page had no `#tooltip` node, no `.tooltip` rule and no hover handler, so nothing read those attributes. `check-i18n` counts bindings; `check-ui-labels` has no tooltip awareness whatsoever; `boot-all-uis` counts `aria-label` and `title` and never `data-tip`. So a renderer ships with the copy, and `tests/ui_tip_render_check.js` — the first runnable gate this plugin has ever had — is what can see the result.

- **`Source/ui/public/js/i18n.js`** — 57 `tip.*` entries and a 57-row `TIP_BINDINGS`. The five `I18N` entries inherited from v1.26.0 (`canvas.lyrics`, `canvas.plosive`, `canvas.fricative`, `canvas.mixed`, `js.savePresetAs`) are canvas prose and a `prompt` caption, not tooltips; they keep `b: ''`, were not bound and were not deleted.
- **`Source/ui/public/js/main.js`** — `setupTooltips()`, ported from `plugins/O-simpleFM/Source/ui/public/js/app.js:384-462` and styled in this page's own parchment system. Delegated on `document` (no anchor carries `data-tip` until `applyI18n()` has run), bubbling events only, `createElement` + `textContent` never `innerHTML`, flip-then-clamp on all four edges, `pointer-events: none`, hidden at rest, Escape and `pointerdown` hide it, and the focus arm latched to the keyboard. Called after `initI18n()` inside the same `try`/`catch`.
- **`Source/ui/public/index.html`** — the `.tooltip` rule and one `#tooltip` surface.
- **`plugins/O-Formant/tests/ui_tip_render_check.js` (new)** — 1360 assertions, 0 failures.
- **`plugins/O-Formant/.planning/params.tsv` (new)** plus the `ouaricon_add_param_dump()` block in `CMakeLists.txt` and the `#if JUCE_WEB_BROWSER` include guard in `PluginProcessor.cpp`. The param-dump console target builds with `JUCE_WEB_BROWSER=0` and no editor sources, so a top-of-file `#include "PluginEditor.h"` would not link. Under a normal build `JUCE_WEB_BROWSER=1` and behaviour is byte-identical to v1.26.0.

**64 parameters, 57 controls, 55 parameter tips.** Two controls carry two parameters each — the vowel pad is `vowelX` + `vowelY`, the consonant pad is `consonantTone` (Place) + `sibilance` (Manner) — so one tip on each names both of its axes. Plus two chrome tips (`#gear-btn`, `#lang-select`) makes 57.

**Titles are the parameter's full name, not the page's caption.** Every caption here that differs from its parameter name differs by truncation — `Voice Q` for Voice Quality, `Atk` for Cons Attack, `Pre-dly` for Reverb Pre-delay — and a truncation is not a disagreement. A 260 px tooltip is where the full name belongs, and it is also the name the host automation lane shows.

**Ranges come from the page's own formatter,** `updateKnobVisual()` at `js/main.js:887-911`, which prints `formatValue(getScaledValue())` and appends `props.label` **only when the parameter declares one**. 22 of the 64 parameters declare a unit; the other 42 render a bare number, so those bodies state a bare numeric range. No unit was invented for them.

**French bodies take French convention** — decimal comma, U+2212 for the minus. The readouts keep their point and their English unit; D-03 exempts the readout NODE and that has not moved. `AudioParameterChoice` option words stay English inside a French body (`Cascade` / `Parallel` / `Hybrid`, `Normal` / `PingPong`) because the control itself keeps them, and a French body naming an option the selector does not offer would be a tip that lies.

### Fixed — the language preference never reached C++ at all (v1.26.0 defect)

`js/main.js` imported four **named** bindings from `./juce/index.js` and no namespace, while the canon block reaches the language pair as `Juce.getNativeFunction`. `Juce` was therefore never bound in that module, `initI18n()`'s first statement threw `ReferenceError: Juce is not defined`, and its own `try`/`catch` degraded the throw to the `Language preference not available, session-only` console **warning** — which no gate fails on, because `boot-all-uis` fails on `console.error`. So since v1.26.0 the UI language was never read from C++ when the editor opened and never written back when the selector changed, on a plugin whose entire C++ half (`PluginEditor.cpp:167-181`, `PluginProcessor`'s `uiLanguage` atomic, the `isVoid()` restore) was correct and complete. One added `import * as Juce from './juce/index.js';` fixes it. `pattern_webview_native_fn_bridge_gap`.

Pinned as assertion `[0b]` of the new render gate, on the WARNING TEXT rather than on the presence of the import line: a static grep for `import * as Juce` would stay green if the canon were ever re-spelled.

### Found and NOT fixed

- **Three knobs on the page are wired to relays that do not exist.** `js/main.js:288-290` calls `getSliderState('consonantAttackSlider')`, `('consonantHoldSlider')` and `('consonantDecaySlider')`, and `PluginEditor.cpp` creates no such `WebSliderRelay` — it declares 54 relays and the page asks for 57 names. The three parameters themselves are live: they are declared, read by `FormantVoice.cpp:64-66` and set by all 16 consonant presets. What is dead is the page's control over them — turning `Atk`, `Hold` or `Decay` in the consonant envelope column moves nothing, and their readouts never receive a real value. The tooltip bodies describe what the parameters DO, because that is true of the parameters and of every preset that sets them; the broken bridge is a C++ change (three relays plus their `withOptionsFrom` and `withOptionsFrom`-adjacent attachments) and belongs to a decision, not to a tooltip release. `pattern_webview_native_fn_bridge_gap` again, in the other direction.
- **Seven parameters have no control on this page at all**, verified against the served root, the vendored tuning panel and the panel's native-function names: `consonantVOT`, `sourceFilterCoupling`, `tuning_masterTune`, `tuning_tuningMode`, `tuning_octaveStretch`, `tuning_pitchBendRange`, `tuning_temperamentPreset`. All seven are automatable and host-reachable. No control was added to satisfy the tip count; the absence is pinned as assertion `[0e]` of the render gate.
- **The tuning panel's A4 REF and Stretch knobs bypass their parameters.** They call the `setMasterTune` / `setOctaveStretch` native functions (`PluginEditor.cpp:327-345`), which write the `TuningEngine` directly and never touch `tuning_masterTune` or `tuning_octaveStretch`. `getStateInformation()` saves the engine's intervals, scale name, tonic and built-in preset but **not** its master tune or octave stretch, and `setStateInformation()` then pushes the (never-updated, still-default) parameters into the engine at `PluginProcessor.cpp:986-987`. A session saved with A4 at 442 Hz reopens at 440. Host-visible either way it is fixed, so it needs a decision.
- **No tip is bound into the tuning panel.** `js/tuning-panel.js` is lazy-`import()`ed on the first click of the Tuning tab (`index.html:1424`), so it is absent from the DOM when `applyI18n()` runs and any selector into it would resolve to `null` and warn on every load — O-Reed's `referencePitch` trap. The panel was not force-mounted to satisfy a count.
- **`serve-ui.js` seeds the generic stub by parameter ID, and this page asks for relay names.** `scripts/serve-ui.js:280-323` keys `stubSeed().sliders` on `params.tsv`'s `id` column, while the page calls `getSliderState('<id>Slider')`. Nothing matches, so `built.seedFrom` reports `param-dump (64 rows)` while `window.__stubReport.rangesFrom` reports `neutral-defaults` and every readout renders 0.50 in the harness. Harmless for this stage — the render gate proves layout and text, never a value — but the two fields disagreeing is the tell, and `scripts/` is the orchestrator's.

### Testing

`check-i18n --strict-v2` green (57 tips bound, canon v2, 182/182 French entries unreviewed). `check-ui-labels` green and **byte-identical** to v1.26.0 — measured by swapping the three edited files for their `HEAD` copies, re-running, and diffing; `moved=0` both ways, and the `[8b]` decoration count stayed at 61, which is how a correctly hidden surface stays out of the sweep. `boot-all-uis` 43/43 clean, native `title=` 0. `ui_tip_render_check` 1360/1360.

Five negative controls, each run and each reported:

| Control | Result |
|---|---|
| Focus latch removed, blur kept | `[7]` FAILS — the gear tip covers the settings popover by **7114 px²** |
| Focus latch removed, blur also removed | `[7]` still FAILS, 7114 px² — so on this page the blur is an accident of section order, kept because it is one edit from load-bearing |
| Latch kept, blur removed | PASSES 1360 — the fourth cell of the 2×2 |
| One binding's wrapper broken | exactly ONE failure, `[1]`; `[2]`, `[3]` and `[4]` all pass at that anchor in both languages, because `applyI18n` falls back `closest(w) \|\| el` |
| Post-flip clamp changed to the conditional form | `[6b]` FAILS at top **−367.61** — 368 px off the page — while all 171 shipped `[4]` assertions stay green |

The negative-control plant was **searched for, not guessed**. On this 800×600 frame with a 260 px cap, a habitual 40× plant (640 chars) renders 248 px tall, fits, and reports nothing; break-even is between 1600 and 1920 characters. The shipped plant is 4800 chars and 1572 px tall, and the assertion under it confirms the overflow rather than assuming it.

Deleting only `if (lastInputWasPointer) return;` leaves `grep -c lastInputWasPointer` at 3 rather than 0, so a static check for the latch would have stayed green through the whole failing run.

**Not verified:** no DAW test — `auval` and headless Chromium only, never a real `WKWebView`. The Standalone `.app` is stale (`build-and-install.sh` builds VST3 + AU). Windows/WebView2 font metrics remain hardware-blocked, and tooltips are new surface for that: French wraps taller inside a fixed `max-width`, so a wider face shows there first.

## [1.26.0] - 2026-08-30

### Added — The PAGE speaks French (Stage K batch K4, canon v2)

Every visible string on the interface is now owned by a key table with an English and a French rendering, selectable from a new gear popover in the header and remembered with the session. This localizes the plugin's EXISTING text; it does **not** author hover-help prose (`TIP_BINDINGS` is `[]`, and hover help is a later stage).

**What was localized — measured, not estimated.** 94 LABEL text nodes and 5 attributes from `node scripts/i18n-extract.js --plugin O-Formant`, plus 4 JS-written strings, plus 35 strings in `js/tuning-panel.js` that the extractor never reports (`scripts/i18n-extract.js:442` skips that filename unconditionally, with no ownership test). 119 `LABELS` keys and 5 `I18N` keys in total, every French entry `reviewed: false` — no native speaker has read it.

- **`Source/ui/public/js/i18n.js` (new)** — `LANGUAGES`, `I18N`, `LABELS`, `I18N_EXEMPT`, `TIP_BINDINGS`, `tr()`. Embedded in `juce_add_binary_data` SOURCES **and** served from a `getResource()` branch in `PluginEditor.cpp`; a file embedded but not served is a 404 that presents as a blank panel and nothing else.
- **The canon v2 runtime block** copied verbatim from `scripts/i18n-canon.js` into `js/main.js`, called from the existing `DOMContentLoaded` handler inside `try`/`catch`.
- **C++ language pair** — `getUiLanguage` / `setUiLanguage` native functions and a `std::atomic<int> uiLanguage` riding the APVTS state tree as a plain `"uiLanguage"` property, saved as `"en"`/`"fr"`. Deliberately not an `AudioParameterChoice`: it must not appear in a DAW automation lane, and a preset must not change which language somebody reads. Restored with an `isVoid()` guard and `toString()`, because a non-parameter property round-trips through XML as a **string** `var`.
- **`plugins/O-Formant/tests/i18n-states.json` (new)** — 15 states so the label gate can reach the effects, lyrics and tuning tabs, the popover, the five visualisation modes and the three generator forms.

**The tuning panel is IN SCOPE, and that widens a divergence on purpose.** `Source/ui/public/js/tuning-panel.js` is O-Formant's own copy — its header says so, and it is 45 lines diverged from `modules/tuning/scala-tuning-engine/js/tuning-panel.js`. O-Formant has no `dependencies.json` listing that module, so `/module-upgrade` will not revert this. Its ~35 captions are now keyed inside the templates that inject them, re-swept by a `localize()` method after every `innerHTML` rebuild. **The module's own copy is untouched**; this deliberately widens the divergence rather than leaving the Tuning tab speaking English inside a French plugin.

**Canvas text.** Five `ctx.fillText` sites. Two paint prose and are localized through `I18N` (the `LYRICS` badge on the vowel pad, and `plosive`/`fricative`/`mixed` in the consonant pad readout); three paint notation and are exempt — the IPA vowel and consonant glyphs and the `F1`..`F5` formant markers. **No gate can see any of this**: assertion 10 walks text nodes, assertion 12 scans `textContent` writes, and `fillText` is neither, so leaving them in English passes green. Verified with a `fillText`-recording probe, en→fr→en, at three consonant-pad positions; negative-controlled by restoring one hard-coded English literal, which the probe caught and `check-i18n --strict-v2` did not.

**D-01 arm 1, verified verbatim against the parameter layout.** `Cascade` / `Parallel` / `Hybrid` are `formantTopology` `AudioParameterChoice` options and `Normal` / `PingPong` are `delayMode` options, byte-identical on the page. All five stay English so the page and the host automation lane agree.

### Fixed — a pre-existing ENGLISH layout defect, exposed by keying the tuning panel

The octave-stretch readout in the Tuning tab rendered **nine pixels past the right edge of the 800 px plugin frame** and was clipped, in English, in every shipped build up to and including v1.25.4. `.octave-stretch-slider` used `flex: 1`, which leaves `min-width` at `auto`, and an `<input type=range>`'s intrinsic minimum is 129 px; the row's content box is 184 px and its content summed to 215 px, so the row overflowed and `#octave-stretch-value` landed at x=779..809. Measured at v1.25.4 before any French existed. `min-width: 0` lets the slider absorb the slack; the readout now sits at x=748..778 in both languages.

### Fixed — the syllable-count caption was about to be repainted in the counter's font

Splitting `Syllables <span id="lyrics-counter">` into two spans (contract §5) brought the caption under the loose `.lyrics-syllable-label span` rule, which is the counter's Courier-green styling. The rule is now scoped to `#lyrics-counter`.

### Changed — five geometry pins, each negative-controlled

French moved geometry in five places; each pin was removed alone and confirmed to re-break assertion 7 on exactly the elements it holds. None is decoration.

| Pin | What moved without it | Delta |
|---|---|---|
| `.preset-save-btn { min-width: 65px }` | `#preset-category`, `#preset-prev`, `#preset-name`, `#preset-next` — the bar is `justify-content: center` | dx −8.6 |
| `.tonic-label { min-width: 40px }` (+ row gap 8→4 px to return the space) | `#tonic-down`, `#tonic-value`, `#tonic-up` | dx +6.3 |

| `.octave-stretch-label { min-width: 51px }` | `#octave-stretch` | dx +11.0, dw −11.0 |
| `.lyrics-btn { min-width: 66px }` | `.lyrics-controls`, the Enable toggle and its thumb — `.lyrics-header` is `justify-content: space-between` | dx −20.0 |
| `.lyrics-syllable-label span[data-i18n] { min-width: 75px }` | `#lyrics-counter` — the one site where **French is SHORTER** | dx −8.1 |

Two French captions were shortened rather than pinned, because pinning them would have moved English much further: the preset button reads `Sauver` (not `Enregistrer`, which moved four siblings 25 px) and the lyrics reset button reads `Réinit.` (not `Réinitialiser`, which moved four elements 59 px). The full phrasing survives on the accessible names and in the Save prompt, neither of which has a box to fit.

### Changed — native `title=` deleted (contract §4)

A native `title` renders a second, untranslated OS tooltip. Four markup attributes moved their text verbatim to `data-i18n-aria` (`Previous preset`, `Next preset`, `Toggle loop`, `Reset to first syllable`). The fifth, a per-chip `chip.title = 'Syllable N: ...'` written from `renderSyllables()`, was **deleted outright rather than moved**: the chip's own text already reads the phonemes and `#lyrics-counter` already reads the index, so it carried nothing new, and an `aria-label` would have overridden the phonemes a screen reader otherwise reads straight off the chip. `boot-all-uis` now reports `title= 0` for this plugin.

### Not fixed, deliberately

- **`prompt('Save preset as:')`** is localized but the call itself is left alone. JUCE's `WebBrowserComponent` does not implement the WebKit text-input-panel delegate on macOS, so `window.prompt` is likely to return `null` in the plugin and Save may never have worked outside the browser harness. That is a functional defect, not an i18n one, and replacing it needs a native dialog.
- **Note names (`C`, `C#`, …) and embedded tuning names** stay English. They are pitch-class notation and engine data respectively; the French octave numbering for A4 is La3, so renaming them would silently change what the `.scl`/`.kbm` files are written against.
- **`#tonic-value` renders `undefined`** in the headless harness because the generic stub answers `getTonicNote` with a shape `noteNames[]` cannot index. Harness artefact; the plugin returns an int.

**Testing:** `check-i18n --strict-v2` and `check-ui-labels` both green, `boot-all-uis` 43/43 clean, build (VST3 + AU) + `auval`. The `fillText` probe and all six negative controls are described above.

## [1.25.4] - 2026-07-01

### Changed — Low-risk Info-item sweep from REVIEW.md (IN-01, IN-04, IN-05, IN-09, IN-11, IN-12, IN-13, IN-14, IN-15, IN-16, IN-17, IN-18, IN-19)

Mechanical, non-behavioral cleanup pass over the code-review Info items. No change to the emitted audio on valid input; the audio-path items whose "fix" would alter the sound are documented in-place rather than changed (flagged below).

**Applied (mechanical / dead-code / non-behavioral):**

- **IN-04 — include-path casing (Linux/CI safety).** `PluginProcessor.h` included `"DSP/DelayProcessor.h"` / `"DSP/EQProcessor.h"` / `"DSP/ReverbProcessor.h"` (uppercase) while the git-tracked files live under `Source/dsp/`; `CMakeLists.txt` listed the same three sources as `Source/DSP/*.cpp`. Both compile on case-insensitive macOS/Windows but fail to resolve on a case-sensitive filesystem. Normalized to lowercase `dsp/` in both the header includes and the CMake source list, matching every other include.
- **IN-16 / IN-15 — removed duplicate + unused native-fn registrations.** Deleted the byte-identical `setSingleIntervalEncoded` duplicate of `setSingleInterval` (IN-16) and five further `withNativeFunction` registrations with no JS caller (verified against all `getNativeFunction` sites): `setTuningIntervals`, `getMasterTune`, `setTemperamentPreset`, `getTemperamentPreset`, `getEmbeddedTuningCategories`. No control is affected (the dangerous gap is the reverse — a JS call with no C++ backing — and every JS-called native remains registered).
- **IN-11 — removed dead `ReverbProcessor` members.** `tankState` (zeroed in prepare/reset, never read), `prevSize` and `prevDamping` (set to `-999` in prepare, never compared — damping recomputes unconditionally; size is gated by the separate `prevSizeForDelays`). `prevMix` is genuinely used and kept.
- **IN-19 — removed dead `TuningEngine` "future expansion" flags.** `mtsSynthClientConnected` (never written or read) and `scalaFileLoaded` (written in three places, never read), plus the three now-dead assignments.
- **IN-01 — renamed shadowed local.** In `FormantVoice::noteStarted`, the inner `float midiNote` in the Rd-init block shadowed the outer `int midiNote`; renamed to `midiNoteF` (both held the same note number — behavior unchanged).
- **IN-13 — corrected a misleading thread comment.** `LyricsEngine::peekCurrent` was labelled "Called from audio thread"; its sole caller is the editor lyrics-poll on the **message thread**. Comment now documents the message-thread-only invariant that makes the lock-free read safe.
- **IN-14 — guarded the mono delay double-write.** In a mono block `rightData` aliases `leftData`, so `leftData[i]=wetL; rightData[i]=wetR;` clobbered left with the right line's output. Guarded the second write with `getNumChannels() > 1`. Provably non-behavioral today (both lines get identical input/time → `wetL == wetR`); makes the intent explicit.

**Documented in place (behavioral fix deferred to preserve the sound; say the word to apply):**

- **IN-05** — `LFGlottalSource` mipmap uses `floor` + crossfade, leaking mild residual aliasing above Nyquist. Biasing to the safe level would change the source timbre.
- **IN-09** — `AspirationNoise::reset` seeds breath to `0.1`, so breath ramps `0.1 → target` at every note-on (small attack-time sweep). Resetting to the current target would remove it but alters the onset.
- **IN-12** — reverb input-diffusion read uses the raw sample constant (fixed in samples, not SR-scaled like the tank delays); SR-scaling it would shift the diffusion colour at non-44.1 kHz rates.
- **IN-17** — `pitchBendRange` / `a4Frequency` / `octaveStretch` are plain scalars with a benign message↔audio read race (no torn read on target ISAs; worst case one-block-stale). Left non-atomic.
- **IN-18** — `rebuildFrequencyTable` stores its 128 entries individually, so a note started mid-rebuild can read a transiently mixed table — momentary and self-correcting.

**Testing:** Build (VST3 + AU) + auval + pluginval. All changes are mechanical (casing, dead-code removal, rename, comments) or a provably non-behavioral guard (IN-14); no DSP behavior changes.

## [1.25.3] - 2026-07-01

### Fixed — State round-trip + delay buffer sizing (REVIEW.md WR-01, WR-07)

- **Headless reload rendered in default 12-TET at A=440 (WR-01).** `getStateInformation` persisted the built-in temperament (`"preset"`) and the master-tune / octave-stretch / pitch-bend-range APVTS values, but `setStateInformation` never pushed any of them into `TuningEngine` — they only reached the engine through editor-only WebView native-function callbacks (`PluginEditor.cpp:314-353`). Reloading a session and bouncing offline **without opening the UI** left the engine at its construction defaults (A=440, stretch=1.0, Equal 12-TET), so a project saved with e.g. Werckmeister III at A=442 rendered mistuned. Fix: in `setStateInformation`, after `replaceState`, push the restored `tuning_masterTune` / `tuning_octaveStretch` / `tuning_pitchBendRange` values and the saved built-in preset straight into the engine. The built-in preset is applied **before** the saved custom intervals so a custom `.scl` still wins when one was loaded (`setBuiltInPreset(Custom)` is a no-op on intervals, so the custom-scale path is unaffected). Tuning mode is a derived side effect of the interval/preset setters (the `tuning_tuningMode` param is never wired to `setMode`), so it is restored implicitly — matching the editor-open behaviour exactly.
- **Delay buffer under-sized for 2.0 s above 96 kHz (WR-07).** `DelayProcessor`'s lines are fixed at 192000 samples but `delayTime` allows up to 2.0 s and `setTime` never clamped, so `seconds * sampleRate` exceeded the buffer above 96 kHz (2.0 s = 211680 samples at 105.84 kHz, > 192000 at 176.4/192 kHz for times above ~1.09/~1.0 s). In JUCE 8.0.9 Release `popSample` masks the read index by `% totalSize` (no OOB read) but the delay **silently aliases to a wrong, much shorter time**, and a Debug `jassert` fires. Fix: `setTime` now clamps the requested delay to `delayL.getMaximumDelayInSamples()`. No change at ≤96 kHz where 2.0 s already fits.

**Testing:** Build (VST3 + AU) + pluginval. The delay clamp is a no-op below 96 kHz; the state fix is only observable on headless/offline reload (no behavioural change when the editor is open, which already pushed these values).

## [1.25.2] - 2026-07-01

### Fixed — NaN / denormal robustness in the formant DSP (REVIEW.md WR-03, WR-04, WR-05, WR-06, IN-03, IN-06)

This closes the NaN/denormal robustness chain flagged in the code review (fix-ordering item 6). None of these change the sound on valid input — they harden the voice against the poisoned-state cascade where one bad value silences a formant (or the whole voice) until the next block-rate update.

- **VowelMorpher IDW weight could overflow to Inf → NaN formant frequencies (WR-03).** `compute` did `1.0f / std::pow(dist, focus)` with no lower bound on `dist` and no cap on the weight. Just above the `1e-6` snap epsilon with a large focus, `pow` can underflow toward 0 → weight `Inf` → `weightSum Inf` → `invSum 0` → `weight = Inf*0 = NaN` → NaN formant frequencies, which then poison the biquads (WR-05). Fix: floor `dist` to `1e-3f`, cap each weight to `1e12f`, and guard `weightSum` finite/`> 0` before dividing (equal-blend fallback otherwise). The vowel nearest the cursor still dominates, so near-snap morphing is audibly unchanged.
- **VowelMorpher assumed a pre-clamped cursor (IN-06).** `compute` now clamps `cursorX`/`cursorY` to `[0,1]` on entry. Lyric syllable targets and the MPE-timbre `vowelY` offset are not guaranteed to pre-clamp, and an out-of-range cursor skews the weights.
- **LFGlottalSource phase wrap was a single `if` → out-of-bounds wavetable read (WR-04).** `getNextSample` corrected only `[1.0, 2.0)`; if one increment advanced phase ≥ 2.0 (`f0 ≥ sampleRate`, reachable at low sample rates with high notes) the post-wrap phase stayed ≥ 1.0 and `samplePos` over-read the 2049-sample frame. Fix: `while`-loop the wrap **and** clamp `phaseIncrement` to `≤ 0.5` (the wavetable's Nyquist) in `setFrequency` — phase is now guaranteed to stay in `[0,1)`.
- **FormantBiquad NaN guard left poisoned coefficients → sticky silence (WR-05).** The `processSample` guard reset the state (`z1=z2=0`) but not the coefficients; NaN/Inf `b0..a2` (e.g. from WR-03) re-tripped the guard on every subsequent sample, turning a one-sample transient into a persistent per-formant dropout until the next valid update. Fix: `setCoefficients` now validates all six incoming coefficients with `std::isfinite` and keeps the last-known-good set if any is non-finite.
- **No denormal flushing in the per-voice feedback state (WR-06).** The resonator tails (`r` up to ~0.9999 in the cascade / nasal banks) relied entirely on the caller's `ScopedNoDenormals`; if a voice ever renders outside that scope, x86 traps on denormals → CPU spike. Fix: documented the guarantee (`juce::ScopedNoDenormals` in `PluginProcessor::processBlock` wraps every `renderNextBlock`; a note at the voice entry warns any future direct caller), and added a cheap add-then-subtract denormal flush to `FormantBiquad::processSample` (covers all five formant banks + nasal pole-zero) and to the `AspirationNoise` tilt one-pole. Normal-range state is unchanged; subnormals round to exactly 0.
- **Voice NaN guard reset the filters but not the excitation sources (IN-03).** The `renderNextBlock` NaN/Inf guard reset the filter banks but left `glottalSource`/`aspirationNoise` running, so a NaN originating in the source kept re-injecting garbage and the guard never cleared. Fix: the guard now also resets `glottalSource`, `aspirationNoise`, and `fricationBank`.

## [1.25.1] - 2026-07-01

### Fixed — Tuning correctness (REVIEW.md CR-03, CR-05)

- **All 24 embedded factory tunings loaded mistuned (CR-03).** `loadEmbeddedTuning` (PluginEditor.cpp) passed `EmbeddedTuning::intervals` straight to `setCustomIntervals`, but that field *excludes* the period (which lives in the separate `->period` member). `setCustomIntervals` derives `scaleDegrees = size() - 1` and treats the last element as the period, so every embedded tuning was off by one degree — the period was silently dropped and the top interval was reinterpreted as the octave. Fix: append `tuningData->period` to a local copy before the call, matching the built-in-preset path in `TuningEngine::setBuiltInPreset` (TuningEngine.cpp:172-178).
- **Editing any 12-value scale silently reset it to 12-TET (CR-05).** `TuningEngine::setSingleInterval` gated its "initialize to 12-TET" branch on `scaleIntervals.size() < 2 || scaleIntervals.size() == 12`. The `== 12` arm wiped real 12-value scales (11-EDO, embedded 12-note tunings — all of which store exactly 12 entries) to 12-TET on the very first interval edit. Fix: gate on `size() < 2` only, so the reset fires solely for effectively-empty (unison-only) scales.

### Fixed — Preset name sanitization / path traversal (REVIEW.md CR-04)

- **Preset name used verbatim as a filename (CR-04).** `OuariconPresetManager` built every preset path as `getChildFile(name + ".json")` with no sanitization, so a user-supplied name flowed straight into the filesystem. Two failure modes: a `/` in the name ("Koto / Harp") was treated as a subdirectory separator — the save silently failed while the UI still showed the preset as saved (the documented `critical_preset_name_slash_path_separator` gotcha); and a `..`-bearing name was an arbitrary-path **write** (`savePreset`), **read** (`loadPreset` / `loadPresetFromCategory`), and **delete** (`deletePreset`) primitive that also bypassed the `isFactoryPreset` overwrite guard. Fix: added a `sanitizePresetName` helper (`juce::File::createLegalFileName().trim()`) that strips path separators and other illegal filename characters — collapsing any traversal attempt into one harmless literal segment — and bails on an empty result. Applied to the preset name (and the `category` argument) across `savePreset`, `loadPreset`, `loadPresetFromCategory`, `deletePreset`, and `isFactoryPreset`. `currentPresetName` is now tracked as the sanitized name so it stays consistent with the on-disk filename that `getPresetList` reports.

### Fixed — Pitch bend / MPE per-note pitch was dead (REVIEW.md CR-01)

- **Pitch bend and MPE per-note pitch produced zero pitch change (CR-01).** `FormantVoice::notePitchbendChanged` was an empty stub whose comment claimed pitch bend was "handled per-sample via `getCurrentlyPlayingNote().getFrequencyInHertz()`" — but `renderNextBlock` never read per-sample note pitch. Sounding pitch came solely from `pitchGlide.getNextFrequency()`, whose target is set once at note-on, and `PitchGlide` has no bend input; the wheel and MPE per-note pitch (legacy MPE, ±2 st) moved nothing. The primary microtonal path (`TuningEngine` + Dorico Note-Expression) was unaffected — only bend was dead. Fix: `renderNextBlock` now computes a live bend ratio once per block — `getCurrentlyPlayingNote().getFrequencyInHertz()` (which folds in channel/master + per-note pitchbend) divided by the bend-free reference (`440·2^((initialNote−69)/12)`; the A=440 basis cancels in the ratio) — and folds it into the glide target as `pitchGlide.setTarget(tunedF0 · bendRatio)`. Because `tunedF0` already carries tuning + NE, the three now stack multiplicatively; `bendRatio == 1.0` when the wheel is centred, so the tuning/NE/glide path is unchanged bit-for-bit. Computing once per `renderNextBlock` is exact (not coarse): `MPESynthesiser` sub-block-splits the buffer at each bend event, so the note's pitchbend is constant within a single call. This makes the v1.25.0 "MPE pitch-bend stacks on top" changelog note actually true. The `notePitchbendChanged` stub comment was corrected.

### Fixed — Real-time safety (REVIEW.md WR-08, WR-02, IN-02)

- **EQ recomputed IIR coefficients with a heap allocation on the audio thread (WR-08).** `EQProcessor::process` called `juce::dsp::IIR::Coefficients::makeLowShelf` / `makePeakFilter` / `makeHighShelf` on every changed block (i.e. most blocks while an EQ knob is automated). Each of those factories does `*new Coefficients(...)` — a ref-counted heap allocation on the RT thread, a priority-inversion / dropout risk. Fix: switched to the sibling `juce::dsp::IIR::ArrayCoefficients::makeXXX` factories, which return a stack `std::array<float,6>` (identical coefficient math, zero heap), and assign it into the existing `*state` in place. `prepare()` uses the same array path so each `Coefficients` array reaches full storage on the message thread; the in-place assignments in `process()` then reuse that storage and never reallocate. Bit-for-bit identical filter response — only the allocation is removed. See `critical_oversampled_path_filter_rate`.
- **Note-Expression raw-event buffer could reallocate on the audio thread (WR-02).** `Ouaricon::NoteExpression::VST3Extensions::onVst3RawEvent` (shared `note-expression` module) `push_back`ed into a `reserve(64)`'d vector; a block carrying >64 raw NE events (dense Dorico divisi at tiny buffers) would grow the vector — a heap allocation on the RT thread. Fix (upstream, in `modules/tuning/note-expression`): push only while `size() < capacity()`, dropping the overflow instead of reallocating. Dropped deltas fall back to the previous per-pitch offset for that block. Module bumped **1.1.0 → 1.1.1**; header-only, no API/ABI change, benefits all 8 consumer plugins on their next build.
- **~22 string-keyed APVTS lookups per block in the effects chain (IN-02).** `processBlock` fetched every chorus/delay/reverb/EQ/output parameter via `parameters.getRawParameterValue("id")` (a hashed name lookup) on every block. Fix: cache the `std::atomic<float>*` pointers once in `prepareToPlay` (`cacheParamPointers()` → `fxParams` struct) and read `->load()` directly in `processBlock`, matching how the voice already caches its pointers. Not an RT-safety violation on its own (no allocation), but removes ~22 hash lookups per block.

### Technical Notes
- **Non-breaking.** No parameter IDs, ranges, defaults, or state format changed. Existing presets, sessions, and automation load identically. Preset names that were already legal filenames (all normal names — spaces are legal) sanitize to themselves, so existing user presets remain loadable.
- The tuning bugs originate in the shared `scala-tuning-engine` embedded-tuning path; CR-03 is the documented recurring "embedded tunings load without their period" pattern.
- CR-04 fix lives in `Source/OuariconPresetManager.h` (O-Formant's local copy). `loadPresetFromFile` is unaffected — its name is derived from an already-resolved `juce::File`, not a user string.
- CR-01 fix is confined to `Source/FormantVoice.cpp` (`renderNextBlock` + `notePitchbendChanged`). Spectral tilt and source-filter-coupling still key off the unbent `tunedF0` (bend's effect on a 2·f0 tilt cutoff and harmonic-proximity is negligible) — deliberately out of scope to avoid touching the NE path.
- The WR-02 fix is in the shared `note-expression` module, not O-Formant's tree. The other 7 consumer plugins (O-Lyrica, O-Bells, O-Prism, O-Wind, O-IntonationPad, O-Reed, O-Bowed) reference the module directly and pick up the fix on their next rebuild; their installed binaries are unchanged until then.

## [1.25.0] - 2026-04-26

### Added — VST3 Note Expression Microtonal Support for Dorico

adds VST3 Note Expression microtonal support for Dorico. O-Formant responds to Dorico's per-note tuning messages (`kTuningTypeID` Note Expression events). The voice's cached `tunedF0` composes Dorico's NE delta multiplicatively after `TuningEngine::getFrequency` and before `PitchGlide` / glottal source frequency assignment, so the glottal source `LFGlottalSource` samples the correct fundamental from sample 0 (no attack zipper). Downstream consumers of `tunedF0` in `renderNextBlock` — spectral tilt (line ~488) and source-filter coupling (line ~616) — all see the tuned value. ConsonantEngine articulation is independent of pitched fundamental and remains intelligible at microtonal shifts. MPE pitch-bend stacks on top via `getCurrentlyPlayingNote().getFrequencyInHertz()` (per-sample lookup unaffected by NE). End users must set Microtonality to "VST3 Note Expression" on the Dorico expression map.

### Technical Notes

- **Composition order** (D-10 with MPE): `TuningEngine::getFrequency(midi)` → `applyPendingTuning(table, midi, tunedF0)` → `pitchGlide.snapTo/setTarget(f0)` → glottal source uses `pitchGlide.processSample()` per-sample. NE applies once per `noteStarted` (slot consumed via `exchange(0.0)` semantics); MPE pitch-bend updates compose multiplicatively per-sample on top via the existing pitchGlide / vibrato / jitter chain.
- **MPE pitch source for NE correlation**: `int midiNote = currentlyPlayingNote.initialNote` (the noteOn MIDI pitch). The shared module's `updatePendingFromEvents` correlates by `noteId` regardless of MPE channel.
- **Per-call-site composition** (vs helper-based in O-Reed/O-Bowed): `FormantVoice` has no `getBaseFrequencyFromTuning` helper to wrap. The `tunedF0` cached field is assigned in `noteStarted()` and consumed by the per-sample `pitchGlide`. NE is applied at the single assignment site in `noteStarted()` immediately after the `TuningEngine` query and before `pitchGlide.snapTo/setTarget`.
- **Files Modified:** `CMakeLists.txt` (added `include(OuariconModules.cmake)` + `ouaricon_add_module(O-Formant note-expression)` — note: O-Formant was the only Phase 24 plugin missing the module-system include), `Source/PluginProcessor.{h,cpp}`, `Source/FormantVoice.{h,cpp}`. Version: 1.24.2 → 1.25.0.

### Based On

- Phase 23 textbook reference (O-Lyrica v2.3.0 module extraction).
- Phase 24 patterns 24-01..24-06 (canary + 6 propagation waves established the 8-file atomic-commit playbook + composition order conventions).

## [1.24.2] - 2026-04-19

### Fixed
- **Lyrics mode: fricative consonants (/sh f s th hh/) now sound at note-on instead of mid-note.** Previously, in syllables like "SH IY", the SH was perceived as triggering at the *end* of the note rather than the beginning. Plosives were unaffected (their 1 ms attack already produced sharp onsets); the bug was specific to fricatives.
- **Root cause:** Two compounding issues in `ConsonantEngine::getNextSample`:
  1. The Klatt-style consonant envelope's attack scaled steeply with manner — `1 + manner * 39` ms — so for fricatives (manner=1.0) the envelope took 40 ms to ramp from 0 to 1.0. With a 140 ms total envelope (40 attack / 60 hold / 40 decay), the perceived energy peak landed at 40–100 ms after note-on.
  2. The output multiplier `output *= advanceEnvelope()` applied the envelope to *both* the continuous frication noise *and* the burst transient. The burst (which represents the immediate aerodynamic onset and starts at full amplitude at sample 0) was therefore silenced by the envelope=0 ramp at note-on, eliminating the only fast cue that could have signaled "consonant happens here".
- For notes shorter than ~150 ms, the consonant peak fell at or after note-off — exactly matching the user-reported "SH at the end" perception.

### Technical Notes
- **Non-breaking.** No parameter IDs, ranges, or defaults changed. Existing presets and automation load identically.
- `envAttackMs` slope reduced from `1 + manner*39` to `1 + manner*7` (Stevens 1998: natural fricative onsets reach plateau in 5–15 ms; 8 ms attack at manner=1.0 matches that range while preserving a click-free ramp).
- `envHoldMs` lengthened from `manner*60` to `manner*90` to keep the total fricative duration close to the previous ~140 ms (now ~138 ms) so the consonant doesn't perceptually shorten.
- Burst component moved *outside* the envelope multiplier — applied directly to `output` after the continuous component is enveloped. The burst already has its own intrinsic decay (`exp(-cachedBurstDecayRate * progress)`) that shapes its amplitude.
- Plosives unaffected: their attack was already 1 ms, and the burst-bypass change only matters when the envelope is non-1.0 in the first ~8 ms (which it now isn't for fricatives either).

### Based On
- Stevens, K. N. (1998). *Acoustic Phonetics*, MIT Press — fricative amplitude rise times.
- Code-trace investigation (Tier 2). No new literature beyond reference confirmation.

## [1.24.1] - 2026-04-17

### Fixed
- **Plosive consonants (/k/, /t/, /p/) now trigger consistently on note-on** — previously inconsistent, especially after fricatives like /s/. Fricative consonants were unaffected because their dominant sustained-noise component used updated coefficients; plosives rely entirely on the 8 ms burst which used stale values.
- **Root cause:** In `FormantVoice::noteStarted()`, `consonantEngine.triggerBurst()` and `fricationBank.snapToTargets()` ran BEFORE `renderNextBlock()` could update coefficients with the new note's parameters. This caused three stale-cache failures:
  1. `burstSamplesRemaining = cachedBurstDuration` was set from the previous syllable. After fricative (80 ms, manner=1) → plosive (8 ms, manner=0), the first-sample progress calculation became `1 - 3528/353 = -9.0`, causing `exp(-12 × -9) = exp(108)` overflow — the burst envelope clipped to max amplitude for ~72 ms, masking the plosive character.
  2. The VOT/aspiration trigger condition `cachedVoicing < 0.5 && cachedManner < 0.3` was evaluated against stale values, so voiceless plosives following fricatives never got their aspiration phase (the 40–80 ms noise through the cascade bank that makes /k t p/ sound distinctly plosive).
  3. `fricationBank.snapToTargets()` snapped smoothed amplitudes to the previous syllable's place target, so the 8 ms burst was filtered by ~"s"-like F6F @ 6 kHz amplitudes instead of the current consonant's target.

### Technical Notes
- **Non-breaking.** No parameter IDs, ranges, or defaults changed. Existing presets and automation load identically.
- Fix is ~35 LOC in `FormantVoice::noteStarted()`: priming block reads the new syllable's consonant parameters (from `currentSyllable` in lyrics mode or APVTS otherwise) and calls `consonantEngine.updateCoefficients()`, `setVOTScale()`, `setManualEnvelope()` (when auto off), and `fricationBank.setPlace()` BEFORE `snapToTargets()` and `triggerBurst()`.
- The existing `renderNextBlock()` block-rate updates at lines 415–426 are still in place; they're now redundant for the first block after note-on but remain necessary for subsequent blocks when parameters change mid-note.

### Based On
- Investigation via root-cause code trace (Tier 2). No new literature.

## [1.24.0] - 2026-04-16

### Added
- **Locus-based F2/F3 formant transitions** (Delattre-Liberman-Cooper 1955) — for 40–50 ms after note onset, when a consonant is active (consonantLevel > 0.1 at onset), F2 and F3 are biased toward place-specific loci and decay exponentially (τ=15 ms per Kewley-Port 1982) toward the vowel morpher target. This provides the dominant place-of-articulation cue that listeners use when bursts are masked or ambiguous, and was previously missing entirely.
  - F2 locus table: Labial 720 Hz → Alveolar 1800 Hz → Palatal 2200 Hz → Velar back-V pinch 1200 Hz (continuous piecewise-linear interpolation across the place axis).
  - F3 locus table: Labial 2000 Hz, Alveolar 2700 Hz, Palatal 3000 Hz, Velar 2200 Hz.
  - Block-rate application (every 32 samples) inside `FormantVoice::renderNextBlock` immediately after `vowelMorpher.compute()` — so existing per-formant smoothing (`transitionTime`), Singer's Formant clustering, breathiness/nasal BW scaling, and source-filter coupling all ride naturally on top of the post-biased frequencies.
- **`consonantTransition` parameter** (0–1, default 0.5) — user scale on the locus pull. 0.0 = legacy behavior (no locus bias, equivalent to v1.23.0). 0.5 = half-strength DLC locus. 1.0 = full Delattre-Liberman-Cooper locus at onset.
- **Transition knob in UI** — added to the consonant envelope controls row next to Atk/Hold/Decay.

### Technical Notes
- **Non-breaking, additive.** All existing APVTS parameter IDs, ranges, and defaults are unchanged. Existing presets and automation load identically. The default 0.5 produces audible but subtle locus onsets; users set to 0.0 to restore exact v1.23.0 formant trajectories.
- Trigger decision is made once at `noteStarted()` (reads `consonantLevel` and `consonantTone` via lyrics-aware priority). The transition does not retrigger mid-note.
- Effective weight `w = exp(-t/τ) * consonantTransition` interpolates `formantFreqs[1]` and `formantFreqs[2]` from their post-vowel-morph values toward the loci. At `t=50 ms`, `exp(-50/15) ≈ 0.036`, contributing <2% pull even at full amount, so the transition naturally fades into the standard vowel formant path.
- Implementation is entirely inside `FormantVoice` (no new files) plus one APVTS entry and one WebView relay/attachment pair. ~110 LOC C++, ~6 LOC UI wiring.
- No interaction hazards verified for `transitionTime` (per-formant SmoothedValue — still smooths toward the biased target) or Singer's Formant (clustering runs on post-locus F3 frequency so the effect is preserved relative to wherever F3 currently sits).

### Based On
- Research doc: `improvements/consonant-realism-research.md` Item 5
- Delattre, Liberman & Cooper (1955). Acoustic loci and transitional cues for consonants. JASA 27:769.
- Kewley-Port (1982). Measurement of formant transitions in naturally produced stop CV syllables. JASA 72:379.

## [1.23.0] - 2026-04-16

### Added
- **Klatt frication formant bank** (`dsp/FricationFormantBank.h`) — 3 parallel BPFs at fixed Klatt frequencies (F3F=2500 Hz Q=2.0, F4F=3500 Hz Q=1.8, F6F=6000 Hz Q=2.5) plus a flat bypass path for weak fricatives /f v θ ð/. Uses eSpeak-NG alternating-sign summation for inter-formant notches without explicit anti-resonators. Continuous place axis drives a 5-anchor piecewise-linear amplitude table (Labial=bypass / Alveolar=F6F dominant / Post-alveolar=F3F dominant / Velar=F3F+F4F mid).
- **Stevens-Blumstein plosive burst spectral templates** (in `ConsonantEngine::applyBurstTemplate`) — place-dependent burst coloration via LP@800Hz (labial /p b/ diffuse-falling), HP@3.5kHz (alveolar /t d/ diffuse-rising), and BP Q=3 @2kHz (velar /k g/ compact). Crossfaded along the place axis; activates only for plosives (manner<0.3) with smooth blend to the generic shape at higher manner values.
- **VOT / aspiration phase** for voiceless stops — when voicing<0.5 AND manner<0.3, an aspiration window of `(1-voicing)*80+5 ms` is inserted between the burst and voice onset. Aspiration noise is routed through the cascade bank (not the frication bank) so it is shaped by the opening vocal tract toward the following vowel (Klatt AH behavior). Glottal source is fully suppressed during aspiration.
- **Klatt MOD voiced-fricative noise gating** — when voicing>0.5 AND manner>0.3, noise is multiplied by a 50% square gate synced to F0 (`phase<0.5 ? 1.0 : 0.5`). Makes /z/, /ʒ/, /v/, /ð/ distinct from voiceless + voice-bar bleed.
- **`consonantVOT` parameter** (0–1, default 0.5) — user scale for aspiration duration. 0.0 = no aspiration (suppresses VOT phase entirely), 0.5 = nominal Klatt VOT, 1.0 = 2× nominal.

### Technical Notes
- **Non-breaking:** all existing parameter IDs and ranges are unchanged. Existing presets and automation continue to load identically. New `consonantVOT` defaults to 0.5 (nominal VOT) which matches the prior fixed 25 ms onset behavior closely enough that preset character is preserved while adding the new realism when voicing/manner enter voiceless-plosive territory.
- Aspiration noise routing uses the existing `AspirationNoise` module's pipeline (aspiration injected before cascade-bank processing), avoiding a separate noise generator.
- `FricationFormantBank` replaces `filterBank.process()` for consonant noise in Cascade (topology 0) and Hybrid (topology 2) branches of `FormantVoice::renderNextBlock` (lines 570-580). Parallel legacy topology (1) is unchanged for back-compat.
- ~360 LOC total, 1 new file. No new dependencies.

### Based On
- Research doc: `improvements/consonant-realism-research.md` (Klatt 1980; Stevens & Blumstein 1978/79; Lisker & Abramson 1964; KlattGrid; eSpeak NG klatt.c)

## [1.22.0] - 2026-04-13

### Improved
- **Lyrics mode XY pad animation** — When lyrics mode is active, vowel and consonant XY pads on the Synth tab now show the dot moving to each syllable's target position as notes are played
- **XY pads disabled during lyrics mode** — Pointer interaction is blocked on both pads when lyrics are driving articulation, preventing accidental overrides
- **Visual lyrics mode indicator** — XY pads show "LYRICS" label, dimmed overlay, and deeper green dot/crosshair color when in lyrics-driven mode
- **Extended `getLyricsPosition()`** — Native function now returns current syllable's vowelX, vowelY, consonantTone, and sibilance for UI animation

## [1.21.0] - 2026-04-13

### Added
- **Lyrics Engine (MVP)** — New "Lyrics" tab for phoneme-driven vocal articulation
  - ARPABET phonetic input: type phoneme sequences and the synth performs them one syllable per MIDI note
  - Automatic syllabification via Maximum Onset Principle (MOP) algorithm
  - Global syllable stepping: each note-on advances to the next syllable
  - Loop mode (default on) with Reset button
  - Per-syllable parameter automation: vowelX/Y, consonant place/manner/voicing/level, nasal coupling/place
  - Phoneme-to-parameter mapping for all English ARPABET phonemes (15 vowels + 24 consonants)
  - Visual syllable display with real-time position highlighting
  - Lyrics text persists across DAW save/load
- **`lyricsEnabled` parameter** — Toggle to activate/deactivate lyrics-driven articulation
- **7 new native functions** for WebView-C++ lyrics communication

### Technical Notes
- New DSP file: `dsp/LyricsEngine.h` — Thread-safe syllable queue with SpinLock, atomic index
- LyricsEngine acts as parameter overlay: when enabled, overrides vowelX/Y and consonant params at note-on
- When disabled, all existing parameters and presets work exactly as before

## [1.20.0] - 2026-04-12

### Added
- **Consonant voicing parameter** (`consonantVoicing`, 0–1, default 0.5) — Distinguishes voiced consonants (B, D, G, V, Z) from voiceless (P, T, K, F, S, SH, TH) independently from manner
- **Voicing-aware onset suppression** — Formula: `voicelessFactor = 1 - voicing * (0.3 + 0.7 * manner)`. Voiced plosives retain 30% voice bar; voiceless fricatives get full suppression
- **Continuous voiceless fricative suppression** — New `getContinuousSuppression()` suppresses glottal source for the full consonant envelope duration (not just the 25ms onset window), scaled by fricative-ness and voicelessness
- **Voicing knob in UI** — Added to consonant controls section alongside Level and Auto toggle

### Notes
- Default 0.5 preserves existing patch sound — no breaking changes
- All 16 factory presets updated with `consonantVoicing: 0.5`

## [1.19.0] - 2026-04-11

### Added
- **Effects tab** — New dedicated Effects tab with four signal processors matching O-Lyrica's effects chain:
  - **Chorus** — JUCE built-in chorus with Rate (0.1–10 Hz), Depth, and Mix controls
  - **Delay** — Stereo delay with Lagrange interpolation, 8 kHz feedback filter, Normal/PingPong modes, Time (1ms–2s), Feedback (0–95%), and Mix
  - **Reverb** — 8-channel FDN plate reverb with input diffusion, Householder feedback matrix, multi-LFO modulation, shimmer (octave-up pitch shifter with HP filter), configurable pre-delay (0–200ms), Size, Damping, Mod, Shimmer, and Mix
  - **EQ** — 3-band parametric EQ with Low Shelf (200 Hz), Mid Peak (200–8000 Hz), High Shelf (8 kHz), all ±12 dB
- **Per-effect bypass buttons** — Each effect section has an On/Off toggle
- **22 new APVTS parameters** for full effects control and automation
- Effects chain order: Chorus → Delay → Reverb → EQ → Output Gain

### Technical Notes
- New DSP files: `DSP/DelayProcessor.cpp`, `DSP/EQProcessor.cpp`, `DSP/ReverbProcessor.cpp`
- Effects processing inserted between synthesiser output and output gain stage
- All effects use thread-safe atomic parameter targets with dirty-flag coefficient updates
- Tail length updated to 5.0s to account for reverb/delay tails
- No existing parameter IDs changed — existing presets and automation unaffected

## [1.18.0] - 2026-04-11

### Added
- **Tuning module with dedicated tab** — Full microtonal tuning system integrated via the scala-tuning-engine module v2.0.0. UI converted from single-page to tabbed layout (Synth + Tuning tabs). Tuning tab provides interval editing, pitch circle/polar/matrix/TrueKeys visualizations, embedded tuning library (24+ scales across Historical, Just Intonation, EDO, Non-Octave, and World categories), scale generator (EDO, Harmonic Series, Rank-2), Scala file I/O (.scl/.kbm), adjustable master tune (A4 reference), octave stretch for physical modeling, and tonic selection.
- **5 new APVTS parameters:** `tuning_masterTune` (400–480 Hz), `tuning_tuningMode` (12-TET/Custom/MTS-ESP), `tuning_octaveStretch` (0.95–1.25), `tuning_pitchBendRange` (1–48 st), `tuning_temperamentPreset` (11 built-in temperaments + Custom).
- **Tuning state persistence** — Custom intervals, scale name, and tonic are saved/restored with DAW sessions via ValueTree child node.

### Changed
- FormantVoice now uses TuningEngine for MIDI-to-frequency conversion instead of standard 12-TET `getFrequencyInHertz()`. Affects note onset frequency, spectral tilt reference, and source-filter coupling estimation.

### Technical Notes
- New C++ files: `TuningEngine.cpp`, `ScaleGenerator.cpp`, `TuningExporter.cpp`, `EmbeddedTunings.cpp` (from scala-tuning-engine module)
- New JS: `tuning-panel.js` (self-contained TuningPanel component)
- 25 native functions registered for C++ ↔ JS tuning bridge
- No existing parameter IDs changed — existing presets and automation unaffected.

## [1.17.0] - 2026-04-11

### Added
- **Velocity-to-amplitude dynamics** — Voice output now scales with MIDI velocity (~12 dB dynamic range). Low velocity produces softer notes, high velocity produces full amplitude. Previously velocity only affected glottal Rd (timbral character) with no amplitude response, making soft playing nearly silent.

### Fixed
- **Cascade normalization too aggressive** — Relaxed formant cascade gain compensation from `1/maxPeakGain` to `1/sqrt(maxPeakGain)`, recovering ~12 dB of headroom. The v1.14.1 normalization prevented clipping but over-attenuated the signal, making `tanh()` soft-clipper a no-op instead of providing gentle saturation. Peaks now reach 2–4× into tanh for natural warmth.
- **Nasality amplitude compensation** — Reduced excessive volume drop when `nasalCoupling` is active. Direct attenuation reduced from -8 dB to -3 dB at full coupling; formant bandwidth widening scaled from 2× max to 1.6× max; aspiration suppression reduced from 80% to 50%.

### Technical Notes
- `FormantVoice.cpp`: block-rate `velocityGain = 0.25 + 0.75 * noteVelocity` applied to both voiced source and consonant noise before formant filters
- `CascadeFormantBank.h` line 139: normalization changed from `1.0f / maxPeakGain` to `1.0f / std::sqrt(maxPeakGain)`
- `FormantVoice.cpp` line 236: `nasalAmpGain` changed from `-8.0f * nasalCouplingVal` to `-3.0f * nasalCouplingVal`
- `FormantVoice.cpp` line 243: aspiration suppression coefficient changed from `0.8f` to `0.5f`
- `FormantVoice.cpp` line 392: `nasalBWScale` changed from `1.0f + nasalCouplingVal` to `1.0f + nasalCouplingVal * 0.6f`
- No parameter ID changes — existing presets and automation unaffected.

## [1.16.0] - 2026-04-11

### Added
- **Nasal consonant support (/m/, /n/, /ŋ/)** — Klatt-style pole-zero filter added to the voice signal chain with two new parameters: `nasalCoupling` (0–1 velum opening) and `nasalPlace` (0=bilabial /m/, 0.5=alveolar /n/, 1.0=velar /ŋ/). The pole-zero chain consists of a fixed nasal-cavity resonator at 270 Hz and two anti-formant notches whose center frequencies interpolate across the place axis (/m/ 800/2700 Hz → /n/ 1700/3500 Hz → /ŋ/ 3200/4800 Hz). Two new knobs labeled **Nasality** and **Nasal Place** added to the Voice Character section of the UI. Default `nasalCoupling = 0` means existing presets are unaffected.
- **Nasal-aware voice shaping** — When `nasalCoupling > 0`, aspiration noise is suppressed (up to 80% at full coupling, since nasals are purely voiced), formant bandwidths widen up to 2× (nasal-cavity wall damping), and overall amplitude is reduced by up to 8 dB (nasals are ~6–10 dB quieter than vowels). All scaled linearly with coupling.

### Technical Notes
- New file `Source/dsp/NasalPoleZero.h` — three `FormantBiquad` stages in series (fixed-frequency nasal pole via `makeResonator` + two `juce::dsp::IIR::ArrayCoefficients<float>::makeNotch` anti-formants). `SmoothedValue` ramps for coupling (20 ms) and place sweeps (50 ms).
- **Transparency at coupling=0 via wet/dry mix**, not pole/zero cancellation: `output = input + mix * (wet - input)` where `mix = smoothedCoupling`. Guarantees bit-exact passthrough when the parameter is at default and eliminates the risk of imperfect cancellation in the filter chain. Cost: ~1 multiply-add per sample beyond the 3 biquads.
- **Integration at FormantVoice layer, not CascadeFormantBank** (deviation from original plan): the nasal stage runs on the final filter output after either the cascade or parallel path completes, so all three topologies (Cascade / Parallel / Hybrid) are handled uniformly without requiring a duplicate NasalPoleZero instance for the parallel path. Cleaner than dual-instance routing.
- APVTS: two new `AudioParameterFloat`s in a new "Nasal (2)" section of `createParameterLayout`; plugin now has 34 parameters (up from 32). No breaking changes — existing presets load with defaults (`nasalCoupling=0`, `nasalPlace=0.5`).
- WebView bindings: `nasalCouplingRelay` + `nasalPlaceRelay` in PluginEditor, matching JS relays in `main.js`, two new `knob-wrap` elements in `index.html` Voice Character section.
- `noteStarted()` calls `nasalPoleZero.reset()` and `snapToTargets()` for click-free onset.
- CPU: ~15 FLOPS/sample/voice (3 biquads + wet/dry mix), ≈0.3% single-core at 16 voices/48 kHz — negligible.
- CMakeLists VERSION 1.15.0 → 1.16.0.

## [1.15.0] - 2026-04-11

### Added
- **Liquid consonants /r/ and /l/ as morph targets** — Extended the 2D vowel morph space from 5 to 7 anchor points. Retroflex /r/ placed at (0.12, 0.72) with its characteristic very-low F3 (1600 Hz) signature, and dark (velarized) /l/ at (0.55, 0.85) with low F2 (900 Hz) and raised F3. Both are sonorants driven by the glottal source — no new DSP filters or parameters needed. Shepard IDW interpolation in `VowelMorpher` auto-adapts via `kNumVowels`, so sweeping the XY pad now smoothly transitions between vowels and liquid consonants.

### Technical Notes
- `VowelData.h`: `kNumVowels` 5→7, added R and L VowelEntry structs. /r/ formants F1=340, F2=1050, F3=1600, F4=3500, F5=4300 Hz (BW 60/90/130/250/280, gains 0/-8/-14/-24/-30 dB from Espy-Wilson 1992). /l/ dark F1=400, F2=900, F3=2600, F4=3400, F5=4200 Hz (BW 80/120/150/250/280, gains 0/-6/-16/-22/-28 dB from Stevens 1998).
- `VowelMorpher.h`: unchanged — already iterates over `VowelData::kNumVowels`.
- `Source/ui/public/js/main.js`: added 'r' and 'l' labels to `vowelLabels` array (XY pad rendering) and matching R/L entries to the `VOWELS` JS mirror array (spectrum display).
- No APVTS changes (32 params unchanged), existing presets load unaffected.
- CPU impact: negligible — Shepard IDW is O(N) over vowels (7 vs 5) at block rate.
- CMakeLists VERSION bumped 1.12.2 → 1.15.0 (CMake version field had drifted from CHANGELOG — aligning it).

## [1.14.1] - 2026-04-10

### Fixed
- **Cascade formant bank clipping** — Added dynamic gain normalization to the cascade (series) resonator bank. All-pole resonators with narrow bandwidths produced peak gains of 10–20× at formant frequencies, driving the per-voice `tanh()` soft-clipper into heavy saturation that sounded like hard clipping. The normalization estimates each resonator's peak gain from its bandwidth/frequency ratio and scales the cascade output by the inverse of the maximum, keeping levels in a range where `tanh()` provides gentle limiting rather than audible distortion. Smoothed over 10ms to prevent clicks during vowel transitions.

### Technical Notes
- Root cause: `makeResonator()` uses unity DC gain (`A = 1 − 2r·cos(θ) + r²`), but peak gain at resonance ≈ `A / (2(1−r)|sin(θ)|)` — ranges from 9× (F1, BW=60Hz) to 20× (F3–F5, BW=100–130Hz). Singer's Formant narrowing BW by 40% pushed peak gains to ~33×
- Fix in `CascadeFormantBank::updateCoefficients()`: computes `maxPeakGain` across all cascade stages, sets `normGainSmoothed` target to `1/maxPeakGain`
- Fix in `CascadeFormantBank::process()`: multiplies cascade output by `normGainSmoothed.getNextValue()`
- `normGainSmoothed`: 10ms ramp, snapped on note onset via `snapToTargets()`
- No new APVTS parameters (32 total unchanged), no breaking changes

## [1.14.0] - 2026-04-10

### Changed
- **Asymmetric triangular glottal noise envelope** — Replaced symmetric cosine window with a piecewise linear envelope matching real dual-peak glottal noise patterns. Linear ramp from 30% floor to peak over the open phase (0–0.6), brief noise burst at the glottal closure instant (0.6–0.65 rapid decay), then floor during closed phase. Produces more realistic aspirated-to-closed transitions than the previous smooth cosine.
- **Breathiness-dependent spectral tilt filter** — Added one-pole lowpass on aspiration noise output whose cutoff varies with the breathiness parameter: high breathiness → 2kHz cutoff (warm, airy turbulence), low breathiness → 6kHz cutoff (hissy, pressed character). Previously the noise was spectrally flat (white) before reaching the formant bank.
- **Stochastic breath drift** — Added slow random walk (~75ms update interval) that modulates noise amplitude by ±1–2dB and spectral tilt cutoff by ±200Hz. Two independent walks with SmoothedValue interpolation prevent the frozen-noise quality of deterministic envelopes. Real breath turbulence is non-stationary — this models that.

### Technical Notes
- All changes contained in `AspirationNoise.h` — no interface changes, `FormantVoice.cpp` unmodified
- Triangular envelope: `noiseFloor=0.3`, `openPhaseEnd=0.6`, `burstWidth=0.05` (5% of cycle)
- Spectral tilt: `cutoff = 6000 - breath * 4000 + driftHz`, one-pole α from `exp(-2πf/sr)`
- Drift: independent Xorshift random walks — amplitude (±0.5dB steps, ±2dB clamp), tilt (±50Hz steps, ±200Hz clamp), SmoothedValue ramps (50ms) for click-free interpolation
- No new APVTS parameters (32 total unchanged), no breaking changes

## [1.13.0] - 2026-04-10

### Added
- **Envelope-aware breath amplitude modulation** — Aspiration noise now varies by ADSR phase to model realistic vocal onset and release behavior:
  - **Attack onset (0–50ms):** Breath boosted +4.5dB (exponential decay, τ=15ms) simulating aspirated vocal fold engagement
  - **Sustain:** Breath at user-set level (unchanged behavior)
  - **Release onset (0–40ms):** Breath boosted +3dB (exponential decay, τ=12ms) simulating vocal fold disengagement, then fades with main envelope

### Technical Notes
- New `releaseSampleCount` member tracks ADSR phase (noteOn resets to -1, noteOff sets to 0)
- `breathEnvMul` computed per-block from elapsed time, applied to `effectiveBreath` before `setBreathiness()`
- Clamped to [0, 1] after multiplication — high breathiness settings saturate naturally at pure noise during onset
- No new APVTS parameters (32 total unchanged), no breaking changes

## [1.12.1] - 2026-04-07

### Changed
- **Consonant Level parameter range doubled** — Extended from 0.0–1.0 to 0.0–2.0 so consonants can be mixed louder. At max (2.0), consonant noise is twice the previous maximum amplitude. Existing presets (all ≤ 0.8) load unchanged. Signal path protected by per-voice `tanh()` soft-clip and brickwall limiter.

### Technical Notes
- `consonantLevel` NormalisableRange max changed from 1.0f to 2.0f in APVTS layout
- No new parameters (32 total unchanged), no breaking changes — stored parameter values remain valid

## [1.12.0] - 2026-04-07

### Added
- **Singer's Formant control** — Models the trained operatic singing voice phenomenon (Sundberg) where the pharynx-to-epilarynx tube ratio causes F3, F4, and F5 to cluster into a single reinforced spectral peak around 2.5-3.5 kHz, enabling vocal projection over orchestral accompaniment.
- **New APVTS parameter: `singersFormant`** (float 0-1, default 0) — At 0 no effect. At 1.0, F3/F4/F5 frequencies are pulled toward 3000 Hz with per-formant cluster strengths (F3: 0.7, F4: 0.8, F5: 0.6 — F4 clusters most strongly as the primary contributor). Bandwidths of F3-F5 narrow by up to 40% to sharpen the cluster peak. Gains of F3-F5 boosted by up to +4 dB to model acoustic reinforcement.
- **UI: Singer's F knob** — Added to the Character parameter group in the WebView UI.
- **Factory presets updated** — 5 presets include characterful singer's formant values: Overtone Chant=0.7, Pressed Baritone=0.7, Natural Tenor=0.5, Sci-Fi Choir=0.4, Breathy Soprano=0.3. Remaining presets default to 0 (speech-like character).

### Technical Notes
- Clustering applied in FormantVoice::renderNextBlock at block rate (every 32 samples) AFTER vowel morph + dynamic bandwidth variation, BEFORE passing to filter banks — both parallel and cascade topologies benefit
- Formula: `F_clustered = F_base + singersFormant * (3000 - F_base) * clusterStrength[i]`
- Bandwidth narrowing: `BW *= (1.0 - singersFormant * 0.4)`
- Gain boost: `gain *= dB_to_linear(4.0 * singersFormant)`
- 1 new APVTS parameter (32 total), no breaking changes

## [1.11.1] - 2026-04-07

### Fixed
- **Held tone now audible in Cascade/Hybrid topology** — The cascade formant bank was using `makeBandPass` (zero-pole BPF) instead of all-pole resonators for series-chained filters. Bandpass filters at different center frequencies (F1=700Hz, F2=1200Hz, etc.) have non-overlapping passbands, so cascading them produced ~60+ dB cumulative attenuation — effectively silence for the voiced path. Consonant attack was still audible because consonants route through the parallel bank, which sums BPF outputs correctly.
- **Root cause:** `CascadeFormantBank` used `juce::dsp::IIR::ArrayCoefficients::makeBandPass` which creates a filter with zeros at DC and Nyquist, explicitly cutting frequencies outside the passband. Klatt cascade synthesis requires all-pole resonators that add peaks without cutting other frequencies.
- **Fix:** Replaced `makeBandPass` with custom `makeResonator()` — all-pole second-order resonator with unity DC gain normalization (`A = 1 - 2r·cos(θ) + r²`). Cascade filters now correctly shape the broadband glottal excitation into vowel spectra. Hybrid mode parallel filters (F4-F5) retain BPF for proper band isolation.
- **Removed 12 dB compensation gain** — No longer needed since resonators don't attenuate the signal like bandpass filters did.

### Technical Notes
- `CascadeFormantBank::makeResonator(sr, freq, bw)` — static method computing all-pole resonator coefficients: `r = exp(-π·BW/Fs)`, `θ = 2π·F/Fs`, feedback coeffs `a1 = -2r·cos(θ)`, `a2 = r²`, feedforward `b0 = A, b1 = b2 = 0`
- Pole radius clamped to r ≤ 0.9999 for stability; frequency and bandwidth clamped to safe ranges
- Both `updateCoefficients()` and `process()` (smoothing path) use resonators for cascade indices and BPF for parallel indices
- Existing `tanh()` soft-clip in FormantVoice handles resonator peak amplitudes
- No parameter changes (31 total unchanged), no breaking changes

## [1.11.0] - 2026-04-07

### Added
- **Source-filter coupling** — Subtle harmonic reinforcement approximation inspired by Titze (2008, JASA). At block rate, checks if harmonics 2f0–4f0 fall within ±bandwidth of F1 or F2. When a harmonic is near a formant peak, applies a smoothed gain boost (up to +2 dB) scaled by proximity: `boost = 2dB * (1 - |harmonic - formantFreq| / bandwidth) * coupling`. Also increases pitch jitter by up to +0.3% when harmonics cross formant boundaries, simulating the f0 instabilities documented in source-filter interaction research.
- **New APVTS parameter: `sourceFilterCoupling`** (float 0-1, default 0.3) — Scales both the harmonic reinforcement gain and the jitter modulation. At 0 the effect is disabled (pure linear source-filter model). At 1 full +2 dB boost and +0.3% jitter when harmonics align with formants.
- **Factory presets updated** — All 16 presets include characterful coupling values (e.g., Robotic Speech=0.0 disabled, Overtone Chant=0.7 strong reinforcement, Formant Bass=0.6, Glitch Vocal=0.1 minimal).

### Technical Notes
- FormantVoice: block-rate proximity detection (every 32 samples) scans harmonics 2-4 against F1/F2 using `formantFreqs[]`/`formantBWs[]`; best proximity across all pairs drives both gain and jitter
- Gain applied via `SmoothedValue<float>` (10ms ramp) between formant filter output and `tanh()` soft-clip
- Jitter boost additive to existing VibratoLFO micro-jitter offset in per-sample pitch computation
- F0 estimate for block-rate check uses `currentlyPlayingNote.getFrequencyInHertz()` (MIDI note frequency, adequate accuracy for proximity detection)
- 1 new APVTS parameter (31 total), no breaking changes

## [1.10.0] - 2026-04-07

### Changed
- **Pitch-synchronous aspiration noise** — Breathiness is no longer constant white noise. Aspiration amplitude is now modulated by the glottal cycle phase, peaking during the open phase (~0.0–0.6) and dipping during the closed phase (~0.6–1.0). Uses a cosine window centered at phase=0.3 with a 30% floor: `noiseGain = 0.3 + 0.7 * (0.5 + 0.5 * cos(2π(phase - 0.3)))`. This makes breathiness sound throaty and organic rather than like added static.
- **Upgraded aspiration noise filter** — Replaced single-pole IIR lowpass at 4kHz with a biquad bandpass filter centered at 3kHz (Q=1.0, ~3kHz bandwidth) to better match real aspiration spectra. Uses transposed direct form II for numerical stability.

### Technical Notes
- LFGlottalSource: added `getPhase()` public getter exposing the [0,1) phase accumulator
- AspirationNoise: added `setGlottalPhase(float)` for per-sample phase injection; replaced `lpCoeff`/`prevFilterOutput` with biquad state (`bpB0/B1/B2`, `bpA1/A2`, `bpZ1/Z2`); `computeBandpassCoeffs()` derives coefficients from Audio EQ Cookbook BPF formula
- FormantVoice: calls `aspirationNoise.setGlottalPhase(glottalSource.getPhase())` each sample after `getNextSample()`
- No new parameters (30 total unchanged), no breaking changes

## [1.9.0] - 2026-04-07

### Added
- **Smooth formant transitions with configurable timing** — Per-formant `SmoothedValue<float>` objects (5 frequencies + 5 bandwidths = 10 total) provide sample-rate interpolation when vowel morph position changes. Eliminates step-function jumps from the previous 32-sample block-rate updates. Transition times differ per formant to mimic real articulatory dynamics:
  - F1: up to 50ms (jaw — fastest articulator)
  - F2-F3: up to 80ms (tongue body — medium)
  - F4-F5: up to 120ms (slowest articulatory gestures)
- **New APVTS parameter: `transitionTime`** (float 0-1, default 0.4) — Scales per-formant ramp durations. At 0 = instant transitions (backward compatible with previous behavior). At 1 = maximum transition times (F1: 50ms, F2-F3: 80ms, F4-F5: 120ms). The formula: `rampTime = transitionTime * perFormantMaxTime`.
- **Zero-overhead steady state** — Biquad coefficients are only recomputed per-sample when `SmoothedValue::isSmoothing()` returns true. When formants are stable, processing cost is identical to previous version.
- **Click-free note onset** — SmoothedValues snap to current targets via `setCurrentAndTargetValue()` on `noteStarted()`, preventing formant smearing at note attack.
- **Both filter topologies supported** — Smoothing applied to both `FormantFilterBank` (parallel) and `CascadeFormantBank` (cascade/hybrid) with identical per-formant timing schedules.
- **UI: Transition knob** — Added to the Character parameter group in the WebView UI.
- **Factory presets updated** — All 16 presets include characterful `transitionTime` values (e.g., Robotic Speech=0.0 instant, Ethereal Drone=0.8 slow morph, Glitch Vocal=0.1 near-instant).

### Technical Notes
- FormantFilterBank: `setTransitionTime(float)` configures 10 SmoothedValues with per-formant ramp durations; `snapToTargets()` for note onset; `updateCoefficients()` sets targets instead of direct application; `process()` advances smoothing and recomputes biquad coefficients per-sample only during active transitions
- CascadeFormantBank: identical smoothing treatment for cascade/hybrid topologies
- FormantVoice: reads `transitionTime` at block rate, calls `setTransitionTime()` on both banks each block, snaps on noteStarted
- 1 new APVTS parameter (30 total), with WebView relay + attachment, pluginval pending

## [1.8.0] - 2026-04-07

### Added
- **Cascade formant filter topology** — Klatt-style series resonator bank as alternative to existing parallel topology. Cascade chains 5 bandpass filters in series (F1→F2→F3→F4→F5), automatically producing correct relative formant amplitudes without per-formant gain control (Klatt, 1980). This is the most physically accurate model for vowel synthesis.
- **New APVTS parameter: `formantTopology`** (Choice: Cascade/Parallel/Hybrid, default Cascade) — Three topology modes:
  - *Cascade* (0): All 5 formants in series for voiced path. Correct 1/f spectral envelope slope, natural amplitude relationships. Consonant noise routed through parallel bank.
  - *Parallel* (1): Legacy behavior — voice and consonant mixed through 5 parallel bandpass filters with explicit per-formant gains. Preserves backward compatibility with existing presets.
  - *Hybrid* (2): F1-F3 in cascade (low formants benefit most from series topology), F4-F5 in parallel. Best of both worlds.
- **Split voiced/consonant signal paths** — In Cascade and Hybrid modes, glottal source routes through cascade bank while consonant noise routes independently through parallel bank. Consonants need per-formant gain control that parallel provides. Spectral tilt applied only to voiced path (physically correct — models glottal spectral slope, not vocal tract).
- **Gain compensation** — Cascade output boosted ~12 dB (5 stages) or ~7 dB (3 stages in hybrid) to compensate for series filter attenuation. Uses `2^(numStages * 0.4)` scaling.
- **UI: Topology selector** — Segmented control (Cascade/Parallel/Hybrid) in the Character parameter group.
- **Factory presets updated** — All 16 presets include `formantTopology` set to Cascade for improved vowel naturalness.

### Technical Notes
- New class `CascadeFormantBank` in `Source/dsp/CascadeFormantBank.h` — reuses `FormantBiquad` struct, shares coefficient computation with `FormantFilterBank` but sets per-filter gain to unity
- `CascadeFormantBank::process()` chains first N filters in series, sums remaining in parallel (supports both full cascade and hybrid)
- `setNumCascadeStages(n)` configures cascade/hybrid split and auto-computes compensation gain
- FormantVoice topology routing: block-rate parameter read, per-sample branched signal flow
- Topology=1 (Parallel) uses exact legacy code path for backward compatibility
- WebView: `WebComboBoxRelay` + `WebComboBoxParameterAttachment` for topology selector
- 1 new APVTS parameter (29 total), pluginval validated at strictness 5

## [1.7.0] - 2026-04-06

### Added
- **Spectral tilt filter** — Independent voice brightness/darkness control decoupled from Rd voice quality. One-pole IIR filter between source and formant filter bank shapes the H1-H2 balance (the #1 perceptual correlate of phonation type per Kreiman et al., 2015).
- **New APVTS parameter: `spectralTilt`** (float -12 to +12 dB, default 0, label "Spectral Tilt") — Positive values attenuate upper harmonics (darker/breathier), negative values boost upper harmonics relative to fundamental (brighter/more pressed). Enables combinations like "breathy but bright" or "pressed but dark" that the Rd parameter alone cannot produce.
- **UI: Tilt knob** — Added to the Glottal Source parameter group in the WebView UI.
- **Factory presets updated** — All 16 presets include characterful spectralTilt values (e.g., Creature Growl=-3dB bright+pressed, Alien Whisper=+4dB dark+breathy, Breath Texture=+5dB very dark).

### Technical Notes
- One-pole lowpass: `lp = (1-alpha)*x + alpha*prev`, cutoff at 2*f0, alpha updated at block rate from current pitch
- Unified tilt formula: `output = x - tiltNorm * (x - lp)` handles both positive (blend toward lowpass) and negative (boost highpass complement) in a single expression
- tiltNorm = tiltDdB / 12.0 normalizes range to [-1, +1]; at 0 the filter is transparent (output = input)
- Filter state reset on noteStarted() for click-free onset
- 1 new APVTS parameter (28 total), with WebView relay + attachment

## [1.6.0] - 2026-04-06

### Added
- **Dynamic formant bandwidth variation** — Bandwidths now modulate based on vowel openness and breathiness instead of remaining fixed from VowelData interpolation. Two modulation sources applied at block rate after Shepard interpolation:
  - *Vowel openness:* F1 frequency used as proxy for jaw opening. B1 scaled by `(1.0 + 0.4 * (F1 - 400) / 800)`, clamped to [40, 200] Hz. B2-B5 receive 30% of B1's scaling. Open vowels (/a/) get wider B1 (~+12%), closed vowels (/i/) slightly narrower (~-4%).
  - *Breathiness coupling:* All BW1-BW5 scaled by `(1.0 + breathiness * 0.5)`, giving breathy voices up to 50% wider bandwidths for a more diffuse, airy resonance.

### Technical Notes
- No new parameters — uses existing `breathiness` (0-1) and derived F1 from vowel morpher output
- Modulation inserted in FormantVoice::renderNextBlock between vowelMorpher.compute() and filterBank.updateCoefficients(), preserving existing shift/spread/Q pipeline
- Perceptual effect: breathy voices sound more diffuse; open vowels have warmer, less resonant quality (ref: Fleischer et al., 2015 vocal tract measurements)
- 27 APVTS parameters unchanged

## [1.5.0] - 2026-04-06

### Added
- **Dynamic Rd (vocal effort) modulation** — Glottal source Rd now responds automatically to pitch, velocity, and expression instead of remaining static per voice. Three modulation sources combined at block rate:
  - *Pitch tracking:* -0.3 Rd per octave above middle C (higher pitch = more pressed voice)
  - *Velocity mapping:* MIDI velocity 0-127 scales to 0 to -0.5 Rd offset (harder attack = more effort)
  - *Expression:* MPE pressure / aftertouch maps 0-1 to +/-0.4 Rd offset (continuous effort control)
- **New APVTS parameter: `rdModDepth`** (float 0-1, default 0.5) — Master depth control that scales all three Rd modulation sources. At 0 the voice quality knob behaves exactly as before (static Rd). At 1 full dynamic modulation is applied.
- **20ms SmoothedValue ramp** — Per-sample linear smoothing on the effective Rd prevents clicks during rapid modulation changes.
- **UI: Rd Mod knob** — Added to the Glottal Source parameter group in the WebView UI.
- **Factory presets updated** — All 16 presets include characterful rdModDepth values (e.g., Robotic Speech=0.0, Natural Tenor=0.6, Pressed Baritone=0.7).

### Technical Notes
- FormantVoice: effective Rd computed at block rate from base knob + modDepth * (pitch + velocity + expression offsets), clamped to valid LF model range [0.3, 2.7]
- Per-sample `glottalSource.setRd(rdSmoothed.getNextValue())` replaces previous block-rate static setRd
- Note onset initializes rdSmoothed with `setCurrentAndTargetValue()` for click-free first block
- 1 new APVTS parameter (27 total), with WebView relay + attachment

## [1.4.0] - 2026-04-06

### Added
- **Jitter and shimmer modeling** — Per-cycle random perturbation of f0 (jitter) and amplitude (shimmer) in the LF glottal source for vocal naturalness. Uses 1/f noise approximation via EMA-filtered random values (~50ms time constant). Perturbations applied once per glottal cycle at phase wrap, not per-sample.
- **Inverse scaling** — Both jitter and shimmer scale inversely with pitch (more perturbation at low f0, ref 200Hz) and inversely with velocity (controlled singing = less perturbation).
- **Two new APVTS parameters** — `jitter` (0-1, default 0.15, maps to 0-2% relative f0 perturbation) and `shimmer` (0-1, default 0.1, maps to 0-5% relative amplitude perturbation). Defaults sit within healthy voice norms (<1% jitter, <3% shimmer).
- **Per-voice RNG seeding** — Each voice gets a unique Xorshift32 seed for uncorrelated perturbation patterns across polyphonic notes.
- **UI: Jitter and Shimmer knobs** — Added to the Glottal Source parameter group.
- **Factory presets updated** — All 16 presets now include characterful jitter/shimmer values (e.g., Robotic Speech=0/0, Creature Growl=0.3/0.3, Natural Tenor=0.15/0.1).

### Technical Notes
- LFGlottalSource: `setJitterShimmer()` and `setSeed()` methods, cycle detection via phase accumulator wrap
- Jitter modifies `phaseIncrement` multiplier per cycle; shimmer modifies output gain multiplier per cycle
- EMA alpha computed from cycle period: `alpha = 1 - exp(-cyclePeriod / 0.050)`
- 2 new APVTS parameters (26 total), with WebView relays + attachments

## [1.3.0] - 2026-04-06

### Added
- **Manual consonant envelope parameters** — Three new knobs (Cons Attack 1-100ms, Cons Hold 0-200ms, Cons Decay 5-200ms) for user control of the consonant envelope when Auto is off. When Auto is on, timing is derived from manner parameter as before.
- **Consonant envelope always triggers at note onset** — Both auto and manual modes now trigger the consonant envelope on every note. Auto toggle switches between manner-derived timing and user knob timing.
- **UI: consonant envelope knobs** — Three small knobs appear in the consonant section, dimmed when Auto is active (timing from manner), fully interactive when Auto is off.

### Changed
- **autoConsonant parameter behavior** — Now toggles between auto-derived envelope timing (from manner) and manual envelope timing (from knobs). Both modes have transient consonant behavior. Previously, turning auto off meant continuous noise with no independent envelope.

### Technical Notes
- ConsonantEngine: new `setManualEnvelope()` overrides cached attack/hold/decay sample counts
- `getNextSample()` signature simplified — removed `autoConsonant` parameter, envelope always applied
- `triggerBurst()` always called at note onset regardless of auto setting
- 3 new APVTS parameters: consonantAttack, consonantHold, consonantDecay (24 total)

## [1.2.0] - 2026-04-06

### Changed
- **Dedicated consonant envelope independent of main ADSR** — Consonants now have their own 3-phase envelope (Attack/Hold/Decay) triggered at note onset, with timing derived from manner parameter. Plosives: 1ms attack, 0ms hold, 15ms decay (~16ms total). Fricatives: 40ms attack, 60ms hold, 40ms decay (~140ms total). Values informed by Klatt synthesis research and measured speech data.
- **Split voice/consonant envelope paths** — Main ADSR envelope now applies only to the voiced glottal source. Consonant noise uses its own internal envelope when autoConsonant is enabled, preventing slow ADSR attacks from destroying consonant transients. When autoConsonant is off, consonant noise still follows the main ADSR for continuous texture use.
- **Consonants are now transient speech events** — With autoConsonant enabled, consonant output decays to zero after the envelope completes (16-140ms depending on manner), matching natural speech consonant durations instead of sustaining indefinitely.

### Technical Notes
- ConsonantEngine: new `EnvPhase` state machine (Off/Attack/Hold/Decay) with `advanceEnvelope()` per-sample processing
- Envelope timing computed in `updateCoefficients()` from manner parameter, cached as sample counts
- FormantVoice signal path: ADSR applied to voiceSource before mixing with consonant, both still routed through shared formant filter bank for vocal tract resonance
- ADSR before filter is more physically accurate — models glottal amplitude variation feeding into vocal tract resonator

## [1.1.1] - 2026-04-05

### Fixed
- **Output safety: Q clamping + bandwidth scaling** — Formant filter Q was unbounded (reaching 549 at extreme shift/spread), producing ~148 dB above 0dBFS. Bandwidth now scales proportionally with shift factor, Q clamped to [0.5, 25].
- **Per-voice soft clip** — Added `tanh()` saturation after formant filtering to prevent extreme amplitudes from resonant filters. Transparent at normal levels.
- **Consonant output hard clamp** — ConsonantEngine output now clamped to [-1, 1] before entering formant filter bank.
- **Brickwall limiter in processBlock** — Final hard clip at 0 dBFS after output gain as last line of defense against dangerous levels.

## [1.1.0] - 2026-04-05

### Changed
- **Consonant engine replaced with place/manner articulation model** — Previous LP/HP crossfade + sibilance bandpass produced indistinct continuous noise. New engine uses dual resonant bandpass filters shaped by place-of-articulation (X axis: Labial 500Hz -> Alveolar 3kHz -> Palatal 6kHz -> Velar 2kHz) with manner-dependent temporal profiles (Y axis: Plosive short burst with glottal mute -> Fricative sustained noise). Root cause: old architecture had no spectral place modeling and fixed temporal shape regardless of consonant type.
- **Consonant XY pad replaces Tone/Sibilance knobs** — New interactive 2D pad for place (X) and manner (Y) control with frequency readout, place labels (Lab/Alv/Pal/Vel), and manner labels (Plos/Fric). Matches vowel XY pad visual style.
- **Parameter display names updated** — "Consonant Tone" -> "Place", "Sibilance" -> "Manner" (APVTS IDs unchanged, existing automation compatible)
- **All 16 factory presets updated** — Each preset now has meaningful place/manner values matching its character (e.g., Creature Growl = velar plosive, Robotic Speech = alveolar fricative)
- **Default sibilance (manner) changed from 0.0 to 0.5** — Mid-manner default produces a balanced blend of burst and sustained noise instead of pure plosive

### Technical Notes
- Onset suppression now scales with (1 - manner): full glottal mute for plosives, none for fricatives
- Burst duration varies with manner: 8ms (plosive) to 80ms (fricative)
- Burst decay rate varies with manner: exp(-12t) (plosive, sharp) to exp(-2t) (fricative, gentle)
- Place Q varies: Labial Q=1.5 (broad) -> Alveolar Q=4.0 (tight) -> Palatal Q=3.0 -> Velar Q=2.0
- Preserves v1.0.1 consonant-through-formant routing and onset suppression architecture

## [1.0.1] - 2026-04-05

### Fixed
- **Consonant noise now routed through formant filter bank** — Previously consonant noise bypassed the vocal tract model and was mixed directly into the output, producing raw noise instead of speech-like consonants. Now passes through the same 5-formant parallel BPFs as the glottal source, giving consonants proper vocal tract resonance.
- **Plosive burst sharpened** — Reduced burst duration from 15ms to 8ms with faster exponential decay (exp(-10t) vs exp(-5t)) for more realistic plosive transients.
- **Glottal source suppression during plosive onset** — Added 25ms onset envelope that briefly suppresses the glottal source (70% at peak) during auto-consonant bursts, letting noise dominate at attack before voice takes over. Simulates vocal fold closure during /p/, /t/, /k/ consonants.

## [1.0.0] - 2026-04-05

### Added
- **Physical model vocal synthesizer** - LF glottal pulse model with Fant 1995 Rd voice quality control (0.3-2.7)
- **5-formant parallel bandpass filter bank** - Vocal tract modeling with per-formant frequency, bandwidth, and gain
- **2D vowel morph pad** - XY cursor with 5 cardinal vowels at acoustic positions, Shepard IDW interpolation
- **Consonant noise engine** - KLATT dual-branch topology with tone shaping, sibilance, and auto-consonant plosive burst
- **Vibrato system** - Per-voice sine LFO with rate, depth, onset delay, and micro-jitter
- **Pitch glide** - Exponential portamento between notes (0-1000ms)
- **ADSR envelope** - Per-voice amplitude envelope with full parameter automation
- **16-voice polyphony** - MPE-ready via juce::MPESynthesiser with legacy MIDI fallback
- **MPE support** - Pressure->breathiness, slide->vowel Y, velocity->attack character
- **Formant shift and spread** - Semitone-based frequency shifting and center-of-mass spacing control
- **Output stage** - Smoothed output gain (dB) and per-voice stereo width (equal-power pan by MIDI note)
- **WebView UI** - Naturalist aesthetic with XY vowel pad, formant overlay, organized parameter sections
- **16 factory presets** - 4 categories (Cinematic, Electronic, Ambient, Speech), 4 presets each
- **Preset browser** - OuariconPresetManager with prev/next, category dropdown, save/load
- **Mipmapped glottal wavetable** - 128 Rd steps x 10 mipmap levels, FFT-based anti-aliasing

### Technical Notes
- Domain: C++ DSP + WebView UI
- 21 parameters across 7 groups (Vowel, Glottal, Consonant, Envelope, Character, Output, Control)
- JUCE 8.0.4, CMake + Ninja build system
- VST3 + AU formats, macOS
- Pluginval validated at strictness level 10
