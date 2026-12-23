# O-GranulatorInstrument Changelog

## [1.3.5] - 2026-12-23

**Chord changes, long loops and Drive are cleaner. A few factory presets sound different; every stored value is unchanged.**

### Fixed

- **Changing a full chord no longer cuts voices off.** When five or more sounding voices were stolen at the same moment, only four faded out and the rest stopped dead, with a click. Now every stolen voice fades. Four or fewer stolen voices sound exactly as before.
- **Grains that run past a loop end no longer jump.** A long or high-pitched grain can cross the loop end several times, and each crossing was a hard splice. The two sides are now crossfaded over 4 ms. A loop that already matches at its ends stays as it was (difference below -66 dB).
- **Drive no longer adds false low tones to bright sounds.** The per-grain Drive is now anti-aliased. For a 5 kHz tone, the strongest false tone below 12 kHz drops from -53 to -82 dB at Drive 50 %, from -28 to -50 dB at 80 % and from -23 to -44 dB at 100 %. Drive 0 is bit-identical, and the treble does not change as the knob leaves 0.

### Changed: factory presets that sound different

- **Through the loop fix, at all pitches:** Motion · Loop Weaver, Motion · Sus Carousel, Motion · Garden Loops (fewer clicks, level within 0.1 dB).
- **Through the loop fix, only from about C6 (note 84) up:** Keys · Marimba (0.6 dB quieter at note 84, 1.3 dB at 96), Drones · Plate Gong, Motion · Plate Spin, Drones · Bassoon Pedal; and only around note 96: Keys · Glass Mallet (0.6 dB quieter), Drones · Endless Bow, Drones · Organ Loft, Expressive · Velo Glass.
- **Through Drive, clearly:** Textures · Paper Cuts (up to 1.8 dB quieter, 3.2 dB less at 10–16 kHz) and Textures · Iron Swarm (up to 1.1 dB quieter, 1.5 dB less at 10–16 kHz).
- **Through Drive, a little at the top end** (level within 0.2 dB; 10–16 kHz): Rhythmic · Bubble Seq (-1.7 dB), Rhythmic · Iron Shaker (-1.6 dB), Rhythmic · Click Hats (+1.2 dB), Textures · Cicada Night (-0.7 dB), Motion · Bubble Orbit (-0.6 dB), Textures · Rust Cloud (-0.5 dB), Textures · Breath Static (-0.4 dB), Rhythmic · Snip Claps (-0.4 dB, and -5.9 dB above 16 kHz), Expressive · Glide Bass (-0.3 dB), Textures · Broken Radio (-0.2 dB), Rhythmic · Stick Groove and Textures · Twig Storm (-0.1 dB; Stick Groove -1.5 dB above 16 kHz).
- Eleven more presets with Drive change by 0.2 dB or less in every audible band: Saw Monolith, Mono Lead, Reed Press, Bow Press, Saw Glide, Sub Legato, Wheel Organ, Soft Rhodes, FM Tines, Saw Sweeper, Sub Pump.
- Presets with 6 or 8 voices also lose the click when a whole chord is replaced at once.

### Notes

- No parameter, range, preset value or session-format change. Your own sounds change in the same ways: with Drive above 0, with grains that wrap a loop, and when five or more voices are stolen together.
- Remaining limit: at polyphony 16, three full chords within 2 ms can still cut a voice short when Attack is 0.
- CPU: the heaviest test patch (243 grains at 48 kHz, Drive and the other grain effects on every grain, reverb and feedback on all four streams) goes from 31 to 35 % of one core, and to 38 % with very short loops on every stream; the limit is 40 %.
- Shared engine: the Drive code comes from O-Granulator 1.2.2 (`be85880d`), with `kAdaaLinearRef` 0.30 instead of 0.5 to keep more treble. Both forked files are pinned to that commit.

### Testing

- Full render harness 593 PASS / 0 FAIL (568 in 1.3.4). New rows: SX1–SX7 (chord changes), LS1–LS8 (loop seam), AA1–AA10 (Drive). On the 1.3.4 source the seam and steal rows fail (9 FAIL); on the source just before the Drive change AA1, AA5 and AA6 fail.
- Largest click when 8 voices are replaced at once: 228 times the surrounding signal's step before, 2 times now. At the loop seam: up to 101 times before, 1.03 or less now.
- All 160 factory presets compared at five notes, before and after Drive: 135 of 160 are bit-identical, the other 25 are listed above.
- One old limit changed: FU2b allows 0.12 dB (was 0.1) of extra sample peak for a 480 Hz sine at -12 dBFS and Drive 100 %; it measures 0.113 dB. The level there is unchanged (0.0014 dB), and FU2b now also checks that.
- fork-drift-check: 13 files, 0 drift. auval PASS; pluginval strictness 10 VST3 + AU SUCCESS. Not yet listened to.

## [1.3.4] - 2026-12-11

**New dials. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- All 185 dials are now the suite's fluted dial from the shared fluted-dial module 1.2.0: fluted rim, smooth cap, brown ink index line, printed dot scale with larger dots at minimum, centre and maximum. The rim and cap stay still; only the index turns. They replace the dark conic seed knobs, their bone stem and the value arc around each knob.
- The modulation ring, its moving dot and the drop ring shown while dragging a mod source are unchanged.
- Sizes: drawn 36 px at the same centres inside the unchanged 40 px click areas (the large macro dials at their full 52 px), so the printed scales clear the modulation rings.
- Bipolar dials (pan, pitch and window skew, plus scan rate) keep their centre tick and leave out the centre dot.
- The dials keep the dark knob palette (dark flutes, bone cap). The dots print in the caption colour, which reads on the dark panels; brown dots would not. The keyboard focus ring sits 1 px further out (on the macros it hugs the dial edge).
- Hovering lifts and brightens the body, cap and index only; the printed scale never moves. Captions, readouts and click areas do not move.

### Testing

- Gate counts equal 1.3.3: check-ui-labels 2146 PASS, binding probe 293 / 293 both ways (49 PASS), frontend check 177 PASS, factory picker 23 PASS, preset menu 28 PASS, preset-name fit 12 PASS; check-i18n --strict-v2 passes.
- Renders at the editor frame (1200 x 800), 1x and 4x, in en / fr / zh-Hans, at rest, in every gate state, with a mod source armed, with a routed dial at 0 / 0.5 / 1 and with each dial class keyboard-focused: every box outside the dials moves 0 px; the closest dot sits 1.5 px from the path of its own modulation ring and moving ring dot.
- Drag, fine drag, wheel, arrow keys, double-click reset, label value entry, Alt-drag route depth and dropping a mod source on a dial give the same values as 1.3.3; host values put the index at -135 / -67.5 / +135 deg for 0 / 0.25 / 1; no dot moves on hover or press.

## [1.3.3] - 2026-12-05

### Fixed

- **A session saved while a slot was still encoding no longer loses its embedded audio.** When Embed was on (the default for recordings) and the project was saved before the slot's FLAC encode had finished, the save marked the slot as embedded but contained only the file path. Reopening the project after the file had moved or been deleted left the slot empty. Now a save finishes any pending encode first, so the audio is in the project. If a save still can't include it (the slot is still loading, or the audio is over 16 MB), the plugin tells the host the project has changed once the audio is ready, so the next save includes it.
- **Root cause:** `getStateInformation` copied the loader's cached blob and never encoded. A blob still being encoded on the worker thread was simply absent, while the slot was still written with `embed="1"`. Nothing told the host to save again once the encode finished.

### Changed

- **The Embed button shows what is actually saved.** It is lit only when the audio is in the session. It is dashed while the audio is still being encoded, and struck through in red when the audio is over 16 MB of FLAC and only the path is saved. A slot that goes over 16 MB now shows a toast the moment the encode refuses it, including a recording's first encode, instead of only when Embed is clicked again. The Embed tooltip explains the dashed and struck-through states (en / fr / zh).
- **Session format:** a `<Slot embed="1">` without `embedded` now carries `embedState="pending" | "tooLarge" | "missing"`. Older versions ignore it. A session from an earlier version that has `embed="1"` but no data reopens as before: the audio is re-encoded from its path when that file is found.

### Notes

- No parameter, range or preset change. Presets never carry audio, so they are unchanged.
- The pending encode is finished on the host's save thread. Its cost is bounded by the 30 s / 2.88 M-frame slot cap and is paid only once per slot (the blob is then cached).
- Testing: new render-harness rows EP1–EP4. EP1 is the requested gate: a save during a held worker encode carries the blob, and a fresh instance restores it from the blob (rung 2, hash equal, 0 sample mismatches) after the take's WAV is deleted. Control EP1n, the 1.3.2 save, has no data and restores as missing. EP2: a worker-installed blob sends one nonParameterStateChanged; reopening a clean session sends none (control: unhooked → 0). EP3: a 1.3.2-style `embed="1"` without data is re-encoded from its path; 9 saves taken during the resolve were all honest; the next hop restores from the blob. EP4: a refused encode gives slot JSON `tooLarge`, `<Slot embedState="tooLarge">` and no host notify. SS1–SS7 still pass, including SS3 byte-identical save → load → save. Full harness 568 PASS / 0 FAIL (564 + EP1–EP4). `ui_frontend_check.js` ALL PASS, with new rows for embedState and toast.tooLarge. fr / zh lint clean. auval PASS; pluginval 10 VST3 + AU SUCCESS.

## [1.3.2] - 2026-11-14

### Changed

- **Less reverb across the factory bank.** Every factory preset that uses reverb has a lower Reverb Mix on every stream that sets it: 10 points lower, or half for light settings (under 20 %), so a light touch is halved rather than removed. For example 40 % → 30 %, 60 % → 50 %, 15 % → 8 %. That is 163 values in all. Reverb Size, Damp and Position, and the three mod routes that move Reverb Mix, are unchanged.

### Notes

- Only factory preset values change; no parameter, range or session-format change. Saved sessions keep their own reverb settings.
- The factory preset files are rewritten once on first launch of 1.3.2; your own presets are not touched.
- Testing: render harness 564 PASS / 0 FAIL. The Pads reverb rule in FP0 moves from 30–60 % to 20–50 %. FP2 loudness spread is 7.22 dB, up from 6.04 and within the 9 dB limit. auval PASS.

## [1.3.1] - 2026-11-14

### Changed

- **All 20 Drones now follow the keyboard (Key Track 100 % on every stream).** They tracked only 0–50 %, so most keys played nearly the same pitch. Every Keys and Pads preset already tracked fully; that is now enforced by a test across all three categories.
- **Drones · Bassoon Pedal** was a fixed C1 pedal. It now sits two octaves under the played note, with its reed line an octave under; played at C3 it sounds as before. Its description and Wind Tunnel's are updated to match.

### Notes

- Only the 20 Drones presets change; no parameter, range or session-format change. Sessions that use a Drones preset keep their saved values.
- The factory preset files are rewritten once on first launch of 1.3.1; your own presets are not touched.

## [1.3.0] - 2026-11-14

### Added

- **96 new factory presets, 160 in all.** Drones, Expressive, Keys, Motion, Pads, Rhythmic and Textures each gain 12 and now hold 20; Live keeps its 8 templates. Every one of the 41 built-in sources is now played by at least two presets.
  - Keys: Marimba, Kalimba Hall, FM Tines, Ice Bells, Crystal Bowl, Chapel Organ, Gamelan Plate, Drift Guitar, Guitar Harmonics, Sus Chords, Poly Saw, Bowed Stroke.
  - Pads: Cathedral Choir, Low Strings, Organ Swell, Minor Haze, Sus Horizon, Analog Sweep, Shimmer Veil, Reed Consort, Crystal Halo, Breath Cloud, Overtone Glow, Deep Floor.
  - Drones: Sub Pressure, Bassoon Pedal, Organ Fifths, Endless Bow, Saw Monolith, Shimmer Rise, Wind Tunnel, Minor Shroud, Plate Gong, Long Exhale, Hearth Glow, Undertow.
  - Textures: Gravel Rain, Bubble Drift, Iron Swarm, Scrap Yard, Paper Cuts, Twig Storm, Geiger Dust, Cicada Night, Breath Static, Ice Shards, Crystal Rain, Gale Shimmer.
  - Rhythmic: Shuffle Loop, Triplet Chop, Click Hats, Stick Groove, Snip Claps, Iron Shaker, Marimba Pulse, Kalimba Steps, Bubble Seq, Sub Pump, Bell Dots, Minor Chop.
  - Motion: Saw Sweeper, Sus Carousel, Shimmer Spiral, Drift Warble, Reed Pulsar, Bubble Orbit, Plate Spin, Crystal Phase, Vowel Wander, Tide Machine, Garden Loops, Bell Scatter.
  - Expressive: Reed Press, Bow Press, Slide Vox, MPE Shimmer (MPE); Saw Glide, Sub Legato, Deep Slur, Drift Slide (mono with glide); Wheel Organ, Velo Glass, Key Breath, Wheel Gust (velocity, key and mod wheel).
- **A new category, Field (12 presets),** built on the five field recordings: Brook Bank, Rain on Stream, Stream Bed, Park Morning, Distant Park, Park Memory, Shoreline, Sea Cave, Forest Walk, Campfire, Garden Rain, Garden Dusk.
- **A two-pane preset menu.** The groups on the left (Drones, Expressive, Field, Keys, Live, Motion, Pads, Rhythmic, Textures, then User), the presets of the selected group on the right, by short name; the preset bar keeps the full name. Hovering a group shows its presets. Up and Down move within a pane, Left and Right between panes, Home and End jump, Enter loads, Escape or Tab closes. "Load from file…" sits at the foot of the group list. Opening the menu selects the current preset. Group names are in English, French and Chinese.
- **Your own presets have their own group, User,** listed last. A user preset never lands in a factory group, even when its name starts like one.

### Changed

- **Eight factory presets re-voiced on a better-fitting source:** Keys · Kalimba (now the Kalimba source), Keys · Glass Mallet (Glass, with a lower sustain so a held note does not re-strike), Drones · Organ Loft (Organ), Drones · Hollow Wind (Wind), Pads · Warm Choir (Choir), Pads · Velvet Strings (Bowed, and the two streams no longer detuned against each other), Textures · Ember Field (Fire), Textures · Rain Glass (Rain for the first stream). Their levels were matched to 1.2.0 within 1.4 dB.
- Descriptions corrected where they did not match the sound: Glass Mallet, Orbit Lines, Crush Tides, Rust Cloud, Gated Pad.
- The other 56 factory presets from 1.0.0 are unchanged; they render bit for bit as in 1.2.0.

### Notes

- No parameter, range or session-format change. Sessions and presets from 1.0.0, 1.1.0 and 1.2.0 load unchanged.
- The factory preset files are rewritten once on first launch of 1.3.0 (the bank changed); your own presets are not touched.
- A preset that uses an off-C3 source (Crystal, Guitar Overtones, Guitar Drift, Contrabassoon, Sub) sets that stream's Root Note and Root Fine itself, so it plays in tune.
- The bank's loudness spread is 6.0 dB (gated), down from 7.0 dB in 1.2.0; the new presets sit within 2 dB of each other.
- Preset names are not translated.

## [1.2.0] - 2026-11-13

### Added

- **33 more built-in sources, 41 in all.** 14 are recordings: Guitar Overtones, Guitar Drift, Crystal, Contrabassoon, Fire, Bubbles, Metal Grate, Stick Snaps, Scissors, and five field recordings (Stream, Park, Waves, Woods, Garden). 19 are new generated sources: Bowed, Reed, Organ, Saw Stack, Chord Minor, Chord Sus, Choir, FM Bell, Glass, Kalimba, Marimba Bar, Metal Plate, Wind, Rain, Breath, Shimmer, Sub, Clicks and Pulse Triplet.
- **The Factory list is grouped.** Seven groups in four columns: Tonal, Voice, Plucked / Struck, Texture, Drone, Rhythmic, Field. Arrow keys move through it (Left and Right change column), typing a name jumps to it, Enter picks, Escape closes.
- **A picked source plays in tune.** Picking a source from the Factory list sets that stream's Root Note and Root Fine to the source's own pitch, so the key you play is the pitch you hear. Most sources sit at C3. Crystal is Db5 +17 cents, Guitar Overtones (one harmonic note) is C5 −32 cents, Guitar Drift is D2 −10 cents, Contrabassoon is G#0 −19 cents and Sub is C1.
- **The long textures loop without a gap.** Stream, Park, Waves, Woods, Garden, Fire and Bubbles are cut so that their end runs into their start.

### Changed

- The eight sources from 1.0.0 are unchanged, and so are the 64 factory presets.

### Notes

- Picking a source changes Root Note and Root Fine only on the lane you picked it for. Loading a preset or a session, dropping a file, Browse, Record and Clear do not touch the root.
- No parameter or session-format change. Sessions and presets from 1.0.0 and 1.1.0 load unchanged.
- A session or preset saved in 1.2.0 that uses one of the 33 new sources opens in 1.1.0 or 1.0.0 with that lane shown as missing. The rest of the session loads.
- The plugin is about 16 MB larger.

## [1.1.0] - 2026-11-13

### Added

- **Pick a built-in source from an empty lane.** An empty lane now reads "Drop a file or Record or Factory". Factory opens a list of the 8 built-in sources (Harmonic, Pluck, Bell, Vowel, Noise Bed, Dust, Drone, Pulse); pick one and it loads into that lane. To change a lane that already holds audio, clear it first. Until now the built-in sources could only arrive with a preset.

### Notes

- No parameter or session-format change: a lane loaded this way is saved exactly like one a factory preset loaded, so sessions and presets from 1.0.0 load unchanged, and a 1.1.0 session opens in 1.0.0.
- A built-in source cannot be picked for a lane while a recording is running into it.

## [1.0.0] - 2026-11-13

The first release: a polyphonic granular instrument that plays four lanes of audio — your files, recordings from the sidechain, or the built-in sources — as up to four grain streams per voice.

### Added

- **Four lanes, four streams.** Drop an audio file on a lane, browse for one, or record into it. Each stream reads its own lane with its own position, scan, loop region, size, density, pitch, window, filter, drive, crush and ring modulator.
- **Record-in.** Record the sidechain into any lane with a Manual, Threshold or Next Note trigger, in seconds or in bars. A take plays at once, and Arm switches off when a take ends, so one click starts the next. Save Recording writes a take as a 24-bit WAV. With no sidechain routed, the status reads "Select a sidechain input".
- **Play it like an instrument.** Poly, Mono and Legato with glide; key tracking per stream with a root note; MPE and VST3 note expression; velocity, key, note random, mod wheel, pressure, slide and bend as modulation sources.
- **Modulation.** Four LFOs (global or per voice, free or tempo-synced), two modulation envelopes, four macros and a 16-slot matrix with 150 destinations, each stream's feedback and reverb among them. Drag a source onto any knob to route it.
- **Feedback and space.** Each stream has its own feedback, which rewrites its lane (Amount, Low Cut, High Cut, Saturate, Diffuse, and an on / off switch), and its own reverb (Mix, Size, Damp), placed before or after the feedback loop. A lane keeps its level while its stream's feedback rewrites it: it changes character lap after lap, but it does not fade. With all keys released the lane is left as it is. Freeze and Reset All act on all four lanes.
- **Scales.** 32 pitch collections plus a custom scale (Scala or `edo N`), with per-stream degree masks for the pitch randomiser.
- **8 built-in sources** (harmonic, pluck, bell, vowel, noise bed, dust, drone, pulse), generated in-house, pitched at C3.
- **64 factory presets** in eight groups: Drones, Expressive, Keys, Live, Motion, Pads, Rhythmic, Textures. Presets load their lanes from the built-in sources; the Live templates keep your own lanes and set up Record-in.
- **Interface** in English, French and Simplified Chinese.

### Known issues

- MPE controllers and Dorico note-expression playback are proven in automated tests only; they have not been tried in a DAW yet.
- The Windows build is checked in CI, but the interface has not been tested by hand on Windows (file drop and browse included).
- Reaper has not been tested.
- Closing the plugin while a lane's take is still being written to an unresponsive disk can delay the close by up to 10 s.
- A recording save still writing when the host unloads the plugin's code entirely could crash; hosts on macOS do not normally unload plugin code.

### Known validator notes

- auval reports "Parameter did not retain default value" for the four LFO Rate parameters. This is a one-in-ten-million rounding difference in the normalised default (0.5 Hz stays 0.5 Hz); validation still passes, and nothing is audible.
