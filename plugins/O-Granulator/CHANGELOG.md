# O-Granulator Changelog

## [1.2.2] - 2026-12-22

**Per-grain Drive no longer adds inharmonic grit to bright sources.** At high settings the Drive stage folded its harmonics back into the audible range (aliasing).

### Fixed

- **Drive is anti-aliased.** A 5 kHz tone at -6 dBFS and 48 kHz, worst alias below 12 kHz against the tone: -23 to -43 dB at Drive 100 %, -28 to -50 dB at 80 %, -53 to -81 dB at 50 %. Aliases close to 24 kHz drop by about 5 dB. Drive 0 is bit-identical to 1.2.1.

### Changed

- **Four factory presets lose a little top end:** Cascade · Rust Spiral, Glitch · Drive Grit, Glitch · Broken Radio and Texture · Fur. Overall level moves by less than 0.2 dB. Above 10 kHz, on a decaying tone and on pink noise, Rust Spiral loses about 1.3 to 2.6 dB, Drive Grit up to 1.5 dB, Fur 0.8 to 1.7 dB and Broken Radio about 0.3 dB; part of that is the removed aliases. (On a bright saw Fur loses more, 4 to 10 dB, in bands already 40 to 60 dB below the rest of its sound.) Harmoniser · Fifths, the fifth preset with Drive, changes by 0.1 dB or less. The other 59 presets render bit-identically.
- Your own patches with Drive up change in the same way. The top end of quiet grains falls gradually with the setting: at 12 kHz by 0.01 dB at Drive 10 %, 0.1 dB at 20 %, 2.1 dB at 50 % and 2.9 dB at 100 %.
- Grains with Drive take slightly more CPU. The worst case for the whole plugin stays at 17 to 20 % of a core, inside the 30 % budget.

### Testing

- Six new gate rows (AA1 to AA6); 1.2.1 fails three of them. Full render harness: 553 PASS, 0 FAIL.
- Two existing rows changed: U2a tests a held value, and the freeze-release rows FZ9b / FZ9bn run with Drive off, because Drive hid the deliberate fault their control row injects.
- Not yet listened to.

## [1.2.1] - 2026-12-11

**New dials. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- All 136 dials are now the suite's fluted dial from the shared fluted-dial module 1.2.0: fluted rim, smooth cap, brown ink index line, printed dot scale with larger dots at minimum, centre and maximum. The rim and cap stay still; only the index turns. They replace the dark conic seed knobs, their bone stem and the value arc around each knob.
- The modulation ring, its moving dot and the drop ring shown while dragging a mod source are unchanged.
- Sizes: drawn 36 px at the same centres inside the unchanged 40 px click areas (the large macro dials at their full 52 px), so the printed scales clear the modulation rings.
- Bipolar dials (pan, pitch and window skew, plus envelope gain) keep their centre tick and leave out the centre dot.
- The dials keep the dark knob palette (dark flutes, bone cap). The dots print in the caption colour, which reads on the dark panels; brown dots would not. The keyboard focus ring sits 1 px further out (on the macros it hugs the dial edge).
- Hovering lifts and brightens the body, cap and index only; the printed scale never moves. Captions, readouts and click areas do not move.

### Testing

- Gate counts equal 1.2.0: check-ui-labels 466 PASS, binding probe 220 / 220 both ways, frontend check 72 PASS, preset-name fit 8 PASS; check-i18n --strict-v2 passes.
- Renders at the editor frame (1200 x 800), 1x and 4x, in en / fr / zh-Hans, at rest, in every gate state, with a mod source armed, with a routed dial at 0 / 0.5 / 1 and with each dial class keyboard-focused: every box outside the dials moves 0 px; the closest dot sits 1.5 px from the path of its own modulation ring and moving ring dot.
- Drag, fine drag, wheel, arrow keys, double-click reset, label value entry, Alt-drag route depth and dropping a mod source on a dial give the same values as 1.2.0; host values put the index at -135 / -67.5 / +135 deg for 0 / 0.25 / 1; no dot moves on hover or press.

## [1.2.0] - 2026-11-07

Every knob can now be set by typing a value.

### Added

- **Click a knob's name to type a value.** The readout under the knob becomes a text field holding the current value, with the text selected. Press Enter to apply it, or Esc to cancel. Clicking anywhere else, including another knob, also applies it. This works on every knob, including the header knobs (Input, Mix, Output) and the tempo-synced Size, Density and LFO Rate.
  - Units are optional: `25` on Density means 25 gr/s, and `80` on Size means 80 ms. `1.5 s` on Size and `2.5k` on a cutoff are converted.
  - Pan takes `C`, `L 40`, `R 40` or a signed number. Level takes `-inf`. Shape takes the window name (`hann`, `tukey`, `trapez`, `expon`; the first two letters are enough). Tempo divisions take `1/8 T`, `8t`, `16d`, `2 bars` and similar.
  - A value outside the range is clamped to the nearest end. Text that isn't a value is ignored and the parameter is left as it was. If you apply the text unchanged, nothing is written, so a rounded readout never moves the parameter.
  - Each typed value is written as a single automation gesture.
- Names light up on hover to show they can be clicked.

## [1.1.0] - 2026-11-07

The factory bank grows from 16 to 64 presets, eight in each of eight categories, and every factory preset now runs fully wet.

### Changed

- **Every factory preset is at Mix 100 %.** The 16 presets from 1.0.0 now play only the processed signal. Stream levels were re-voiced so the bank stays within 9 dB of itself (the 64 presets span about 7 dB on the reference stimulus). No preset sets Output Gain.
- **Harmoniser presets keep the played note.** At 100 % wet the dry note no longer comes through, so each Harmoniser preset adds an un-followed stream at the original pitch under its harmony voices.
- **The preset menu opens at the current preset.** With 64 entries the list scrolls, so it now opens with the loaded preset in view.

### Added

- **48 new factory presets** in four new categories (Texture, Pitch FX, Glitch, Drone, eight each) and four more in each of the original categories. The name prefix groups them in the preset menu. The Drone presets leave Freeze off: a preset that turned it on would freeze an empty buffer when the plugin is first inserted. Let the drone build, then press Freeze.
  - **Texture · Granite** — Short, dense, fully sprayed grains with random gain: a coarse, stony grain cloud.
  - **Texture · Swarm** — Three streams of small, slightly scattered grains: a busy, buzzing swarm around the source.
  - **Texture · Rain Glass** — Tiny, high-passed pentatonic droplets scattered an octave up across the stereo field.
  - **Texture · Sand Drift** — Half-reversed grains through a randomised band-pass, drifting slowly through the buffer.
  - **Texture · Velvet** — Overlapping, low-passed Hann grains: a soft, smeared copy of the input.
  - **Texture · Bubbles** — Small, resonant band-passed grains with random cutoff and pitch: bubbling, liquid blips.
  - **Texture · Fur** — Dense, lightly driven short grains, low-passed and spread wide: a warm, fuzzy surface.
  - **Texture · Static Bloom** — Very short, dense grains with occasional crushed hits, blooming into a diffused room.
  - **Pitch FX · Octave Up** — A clean octave-up shift: short, tightly overlapped grains with almost no spray.
  - **Pitch FX · Octave Down** — A clean octave-down shift with longer grains for a smooth low end.
  - **Pitch FX · Sub Octaver** — The source at pitch with one and two octaves below, the lowest low-passed: a heavy sub-octave thickener.
  - **Pitch FX · Fifth Up** — A fifth above the source, with the source itself underneath: an open, power-chord shift.
  - **Pitch FX · Detune Wide** — Three copies a few cents apart, panned left, centre and right: a wide, chorus-like doubler.
  - **Pitch FX · Shimmer Verb** — Octave and two-octave grains into a big, bright reverb with a little feedback: a shimmer reverb.
  - **Pitch FX · Random Steps** — Each grain jumps to a random chromatic step within an octave either way.
  - **Pitch FX · Whole Tone** — Grains scattered across a whole-tone scale on C: dreamy, unresolved pitch clouds.
  - **Glitch · Bitcrush Spray** — Sprayed grains, most of them bit-crushed: a gritty, broken scatter.
  - **Glitch · Ring Tones** — Ring-modulated grains with a randomised carrier: metallic, bell-like glitches.
  - **Glitch · Reverse Scatter** — Mostly reversed grains thrown across the whole buffer at random levels.
  - **Glitch · Stutter Crush** — Tempo-locked 1/32 grains on a sixteenth grid, crushed, with a stepped filter jumping every sixteenth.
  - **Glitch · Broken Radio** — Narrow, resonant band-passed grains, driven, crushed and ring-modulated: a detuned transistor radio.
  - **Glitch · Pitch Chaos** — Unquantised random pitch across two octaves either way, with some grains reversed.
  - **Glitch · Micro Cuts** — Very short, percussive slices with a decaying window and random gain: clicks and ticks cut from the input.
  - **Glitch · Drive Grit** — Hard-driven grains with a touch of crush, low-passed to keep the fizz in check.
  - **Drone · Endless Root** — Two-second grains sprayed far back into the buffer, held up by a diffused loop and a large hall.
  - **Drone · Low Fifths** — An octave-down and a fifth-below-root drone of long grains, dark and steady.
  - **Drone · Organ Pipes** — Sub-octave, root, octave and twelfth streams of long, flat-topped grains: a pipe-organ drone.
  - **Drone · Dark Matter** — Two octaves down, heavily low-passed, in a damped hall: a sub-heavy rumble.
  - **Drone · Bowed Air** — Long band-passed grains with a slowly sweeping centre: a breathy, bowed drone.
  - **Drone · Overtone Hum** — Long grains scattered over the harmonic series 8-16 on C: a hovering overtone chord.
  - **Drone · Buffer Ghost** — Thirty seconds of buffer, read from far back: the drone keeps returning what you played long ago.
  - **Drone · Choir Pad** — Root, fifth and octave streams with a slow cents-wide drift, through a soft vocal band-pass.
  - **Ambient · Glass Garden** — Bright octave grains through a high-pass, with a quiet octave-and-fifth sparkle above, into a wide room.
  - **Ambient · Tidal Wash** — Long grains that swell and recede: a slow sine LFO moves the level and the read position together.
  - **Ambient · Night Field** — Dark, low-passed grains and an octave-down bed in a damped hall; quiet and distant.
  - **Ambient · Wide Mist** — Two slightly detuned streams panned hard apart: a wide, chorused haze around a sprayed centre.
  - **Harmoniser · Minor Triad** — Minor third and fifth above the tracked note, with an octave below, snapped to A minor.
  - **Harmoniser · Dorian Wash** — Stacked fourths in D Dorian, washed through a diffused feedback loop and a long room.
  - **Harmoniser · Octave Pair** — Followed octaves above and below the tracked note, snapped to Octaves; a clean, organ-like doubling.
  - **Harmoniser · Rast Voices** — Neutral-third and fifth voices snapped to Maqam Rast on D, with gentle pitch scatter on the same degrees.
  - **Rhythmic · Dotted Echo** — Sixteenth-note grains on a dotted-eighth grid, fed back into the buffer for a rhythmic echo.
  - **Rhythmic · Octave Hops** — Sixteenth-note grains that leap between octaves at random, quantised to Octaves.
  - **Rhythmic · Half-Time** — Heavy quarter-note grains with a low-passed half-note octave-down stream underneath.
  - **Rhythmic · Reverse 8ths** — Eighth-note reversed grains with a decaying window: every slice swells in backwards.
  - **Cascade · Down Spiral** — Every generation falls a fourth: grains a fourth down in a long, warm feedback loop.
  - **Cascade · Shimmer Loop** — Octave-up grains in a bright, diffused loop: each pass climbs another octave and fades into air.
  - **Cascade · Glass Tower** — Fifth and octave streams feed back together into a bright, ringing stack.
  - **Cascade · Tape Ghost** — Half-reversed grains in a saturated, dark loop with a wandering read position, like a worn tape echo.

## [1.0.0] - 2026-11-07

First release. O-Granulator is a live-input granular effect: four grain streams read one continuously recording buffer (up to 30 s), each with its own position, pitch, density, size, window, direction, spray and per-grain filter, drive, crush and ring modulation. A feedback network (tone filters, saturation, diffuser and a loop AGC) returns the grains to the buffer, Freeze holds it, and a 16-slot modulation matrix routes 4 LFOs, an envelope follower, pitch and onset followers and 4 macros to 112 destinations. VST3, AU and Standalone; English, French and Simplified Chinese UI.

### Added

- **Four grain streams** with level, pan, mute and solo, Free (Hz / ms) or Tempo (note divisions) timing, window shape and skew, reverse probability, stereo spread and gain / pitch / size / filter / ring randomisation.
- **Scales and pitch follow:** 30 built-in pitch collections (12-TET modes, EDOs, just, Bohlen-Pierce, gamelan, maqam) plus one custom scale (cents, ratios or `edo N`), per-degree masks, Scale Root, and per-stream Pitch Follow that snaps the tracked input note to the scale.
- **Onset triggers:** grain bursts fired by transients in the input.
- **Feedback network:** low / high cut, saturation, diffusion and a loop AGC, with a loop-gain readout.
- **Freeze** with a click-free release, and an output reverb.
- **Modulation matrix:** 16 routes from LFO 1–4, Env, Pitch, Onset and Macro 1–4.
- **16 factory presets**, four per use case. The name prefix groups them in the preset menu. No preset sets Output Gain.
  - **Ambient · Cloud Drift** — Long, sprayed Hann grains with an octave-up second stream; a slow LFO walks the read position through the buffer.
  - **Ambient · Frozen Halo** — A three-voice root / fifth / octave halo of very long grains into a large diffused room.
  - **Ambient · Slow Shimmer** — Octave and two-octave grains recirculate through a bright, diffused loop; smooth random panning keeps it moving.
  - **Ambient · Dust Bloom** — Dense, jittered grains through a randomised low-pass with a reversed octave-down bed.
  - **Harmoniser · Major Choir** — Three followed voices a third, a fifth and an octave above the tracked note, snapped to C major.
  - **Harmoniser · Fifths** — Power-chord harmoniser: fifth and octave voices snapped to Fifths + Octaves in D.
  - **Harmoniser · Just Halo** — Pure-interval harmony: thirds and fifths snapped to 5-limit just intonation in A, with a soft halo.
  - **Harmoniser · 19-EDO Haze** — Followed voices snapped to a masked 19-EDO custom scale in E, with random pitch scatter on the same degrees.
  - **Rhythmic · Stutter 16** — Sixteenth-note grains locked to the host tempo; a square LFO at 1/8 gates the level.
  - **Rhythmic · Triplet Dust** — Eighth-note triplet bursts with random reverse and crushed accents, panned by a stepped LFO.
  - **Rhythmic · Gate Pulse** — Quarter-note pulses of two streams an octave apart; a saw LFO at one bar sweeps the band-pass.
  - **Rhythmic · Onset Spray** — Grain bursts fired by the input's transients, with tempo-synced sixteenth-note tails.
  - **Cascade · Infinite** — Near-unity feedback through a gentle diffuser: an endless, slowly evolving tail.
  - **Cascade · Rust Spiral** — Hot, saturated feedback with driven grains; the AGC holds the spiral at the saturation ceiling.
  - **Cascade · Pitch Ladder** — Every generation climbs a fifth: pitched grains in a long feedback loop build a rising ladder.
  - **Cascade · Dark Bloom** — Octave-down grains in a dark, heavily diffused loop; a slow LFO breathes the feedback amount.

### Changed

- **Feedback AGC now tracks the saturation setting.** The loop AGC follows the saturator's normalised output, so it engages at the same loop excess at every Saturation value. Before, it never engaged above about 6 % Saturation (the default is 20 %). Saturation 0 % is unchanged, bit for bit.
