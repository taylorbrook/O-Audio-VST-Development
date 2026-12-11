# Changelog

All notable changes to O-simpleReverb (formerly O-SimpleReverb, and before that OuariconSimpleReverb) will be documented in this file.

## [3.0.2] — 2026-12-11

**New dials. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- All 6 dials are now the suite's fluted dial from the shared fluted-dial module 1.2.0: fluted rim, smooth cap, ink index line, printed dot scale with larger dots at minimum, centre and maximum. The rim, cap and scale stay still; only the index turns. Replaces the segmented seed knob and its stem.
- The dials draw at 46 px at the same centres inside their unchanged 54 px click areas, so the printed scales clear the Low Cut in / out switch above Low Cut and the engine tag above Size.
- Character is bipolar: it keeps its brown centre-detent triangle, and its scale leaves out the centre dot the triangle stands for.
- Hovering or pressing a dial lifts its body, cap and index only (1.05 / 0.98); the printed scale never moves. A bypassed Low Cut dims its scale with the rest of the dial. Captions, readouts and click areas do not move.

### Testing

- check-ui-labels 1641 PASS lines (unchanged from 3.0.1); check-i18n --strict-v2 passes; dial-scale selftest passes; frame-probe 36 / 36, header-fit-probe, lesson-row-budget and tooltip-clamp-probe all pass.
- Renders at the shipping frame (1180 x 780), 1x and 4x, in en / fr / zh-Hans, at rest and in the 38 gate states (Low Cut in and out, every reverb type): every box outside the dials moves 0 px; the closest dot sits 2.0 px from the Low Cut switch (Low Cut's top dot).
- Drag, host value changes (index at -135 / -67.5 / +135 deg for 0 / 0.25 / 1), value entry, double-click, Alt-click and the wheel on Decay, Character and Low Cut give the same values as 3.0.1; on hover and press no dot moves (0 px).

## [3.0.1] — 2026-10-19

### Changed

- **Double-click a dial to type a value** — Enter or click away applies, Esc cancels. **Alt/Option-click resets** a control to its default (this was double-click). Low Cut takes Hz or `0.3k`; Character takes `dark 30`, `bright 30`, `neutral` (in any of the three languages) or a signed number, and a bare number keeps the side on screen. French decimal commas are accepted.

## [3.0.0] - 2026-10-15

**O-simple family retrofit.** MAJOR: the plugin is renamed **O-simpleReverb**
(was O-SimpleReverb) and gets the O-simple field-guide interface. The DSP is
untouched: every render nulls bit-exact against v2.0.0 (48 presets x 3 stimuli
x 44.1 / 96 kHz + an automation run, 290 buffers, on the installed VST3). No
parameter ID, range, skew, default, plugin code (`OuSr`) or state format
changed: v2.0.0 (and v1.x) sessions, automation and user presets load with
identical values.

### Changed
- **Renamed O-SimpleReverb -> O-simpleReverb** (case only), to match the
  O-simple family. Hosts identify the plugin by its codes, not its name, so
  sessions reconnect; the name a host lists changes after its plugin rescan.
- **The interface is rebuilt at 1180 x 780**, resizable 0.6x - 1.5x at a fixed
  aspect (the size is saved with the session). Four live wells, each drawn
  from the processor's own numbers: **Live Decay** (input and wet tail in
  dBFS over the last 6 s, with the RT60 slope the DSP is set to), **Early
  Reflections** (the actual taps for the type and SIZE; Spring shows its own
  echoes, Plate has none), **Tone of the Tail** (the tone stage's real
  response, Character and Low Cut as separate curves) and the **output
  meter**. A signal-path strip lights the stage each control moves.
- **Lessons:** two rows under the controls — the six Spaces (one per type)
  and Init plus four Ideas (Size ≠ Decay, Character: dark ↔ bright, Low Cut,
  Insert vs Send). A lesson resets everything to defaults and applies its
  recipe; lessons are never written to disk. The 48 utility presets stay in
  the preset browser, grouped by type.
- **◀ / ▶ walk the bank in TYPE order, then your user presets** (sorted).
  v2.0.0 walked one alphabetical list with user presets mixed in.
- **Preset bar:** Save and Delete are inline (a user preset cannot take a
  lesson or factory name in any language). **Load file…** moved to the gear
  menu. **The v2 "Save to file" dialog is gone** — user presets save into the
  plugin's preset folder.
- Every label and hover tip in English, French and Simplified Chinese; the
  type names stay English (they are the host automation names).

### Notes
- **No preset-folder migration is needed.** User presets live in
  `~/Library/O-SimpleReverb/Presets/User`; on the case-insensitive volumes
  macOS and Windows use, `O-simpleReverb` is the same folder, and the folder
  keeps its old-case name on disk. On a case-sensitive macOS volume the
  plugin renames `O-SimpleReverb` to `O-simpleReverb` the first time it loads,
  before anything reads the folder (a no-op everywhere else).
- **A user preset named like a lesson is renamed, not hidden.** v2.0.0 had no
  lessons, so a user preset could be called "Init". On first load v3 renames
  `Init.json` to `Init (user).json` (`Init (user 2)` if that is taken), so it
  stays listed, loadable and deletable. Nothing is deleted. A v2 session saved
  on that preset shows "Init (user)" when its values match the renamed file
  rather than the lesson.
- An existing O-SimpleReverb install is replaced by the installer; on macOS
  the old-case bundle folder name may remain (cosmetic).

## [2.0.0] - 2026-10-01

**Reverb engine rewrite.** MAJOR: the Freeverb core (`juce::dsp::Reverb`) is
replaced by three purpose-built engines. No parameter ID, range, skew, default
or state format changed: v1.x sessions, automation and user presets load with
the same values. **Every one of them sounds different** — that is the point of
the release, and there is no legacy mode.

### Changed
- **Booth, Room, Hall and Ambient run a 16-line feedback delay network**
  (`Source/dsp/FdnEngine.h`), each on its own delay set, with stereo early
  reflections mixed to the output (`EarlyReflections.h`). Before, all six
  types were one tank with different settings, and the early reflections
  were summed into that tank.
- **Plate runs Dattorro's plate tank** (`PlateEngine.h`). The octave-up
  shimmer sits inside the loop, so it grows over the tail. Before, it was
  added once ahead of the reverb.
- **Spring runs three dispersive springs** (`SpringEngine.h`): each echo
  arrives low frequencies first, 33 ms apart at SIZE 50, and the tank passes
  little above 4.5 kHz. Before, Spring was the same tank behind three
  allpasses and a flutter.
- **DECAY is a multiple of the type's own decay time**: 0.40 s (Booth),
  1.1 s (Room), 3.0 s (Hall), 2.5 s (Spring, Plate), 7.0 s (Ambient) at 1.0x.
  Before, 2.0x ran every type to 10-11 s, Booth included.
- **SIZE scales the space and nothing else.** The tail time holds as SIZE
  moves. The room types run x0.5 to x2.0 of their delay lengths, Plate x0.40
  to x0.80, Spring x0.75 to x1.33. Moving SIZE while sound rings glides the
  lengths, so the tail bends in pitch for a moment.
- **A TYPE change lets the old tail ring out** in a second slot, under its
  own type, size, decay and EQ. Before, the tank was ducked and swapped.
- **Wet level against SIZE and DECAY.** The slot's input gain takes back
  what the tank's level would otherwise do: across SIZE the wet level now
  moves at most 0.6 dB (the engines alone: 2.1 to 4.9 dB, small louder), and
  across DECAY 1.9 to 2.6 dB (the engines alone: 4.1 to 4.9 dB).
- **A mono bus is as loud as a stereo one**, +6.4 dB wet re input on every
  type (spread 0.07 dB on both). v1.14.0's mono wet sat at -0.1 to +0.9 dB,
  so **a mono session comes up about 6 dB wetter at the same WET**.
- **All 48 factory presets are re-voiced** for the new engines. Names, types
  and the 8-per-type layout with one Send each are unchanged. Presets named
  after real spaces now have those spaces' decay times (Vocal Booth 0.24 s,
  Concert Hall 2.0 s, Cathedral 5.4 s, Amp Spring 2.0 s, Studio Plate
  2.0 s). Insert presets span +0.2 to +2.9 dB re input (ceiling +5).
- **Hover help for Type, Decay and Size is rewritten** in English, French and
  Simplified Chinese. The new French and Chinese bodies are flagged
  unreviewed.
- `getTailLengthSeconds()` is 15 s (was 10), for Ambient at 2.0x.
- CPU is higher: about 0.6 % of one core per FDN type at 48 kHz, 0.3 % for
  Plate and 1.2 % for Spring, against 0.3-0.4 % for v1.14.0. A ring-out runs
  two engines at once. Sound quality was the stated priority.

### Removed
- `juce::dsp::Reverb`, the pre-reverb flutter (`FlutterDelay`), the Spring
  allpass chain, the one-shot shimmer and the DECAY headroom map.

### Measured: v1.14.0 against 2.0.0
Both columns are the same measurement code (`tests/render-check`,
`measure.h`), through `processBlock` at 48 kHz. The v1.14.0 column is that
version built out of tree from `git archive`.

| Reading | v1.14.0 | 2.0.0 |
|---|---|---|
| Mid RT60 at DECAY 1.0x, Booth / Room / Hall / Spring / Plate / Ambient (target 0.40 / 1.1 / 3.0 / 2.5 / 2.5 / 7.0 s) | 0.72 / 1.04 / 1.73 / 0.90 / 1.28 / 2.17 s | 0.40 / 1.10 / 3.00 / 2.51 / 2.51 / 6.98 s |
| Worst RT60 error against base x DECAY, 0.5x to 2.0x | +350 % | +2.0 % |
| RT60 at SIZE 0 and 100, worst error | -82 % | +2.8 % |
| First arrival, SIZE 0 to 100 | does not move | 1.2 ms (Booth) to 19 ms (Spring) later |
| Two room types sharing resonances (tail-spectrum correlation, worst pair) | 0.96 | -0.06 |
| Early arrivals in the first 60 ms, per side | about 100, half of them at the same time in L and R | 4 to 5, none shared |
| Late-tail L/R correlation, worst room type | +0.54 (Booth) | -0.10 |
| Old tail 200 ms after Hall to Booth | -17.4 dB, then decays at 0.73 s | -3.7 dB, decays at 3.03 s |
| Plate octave against fundamental, during a note / in its tail | -11.6 / -12.1 dB | -35.2 / -13.3 dB |
| Spring: 3 kHz behind 1 kHz in an echo | no echoes | 9.7 ms, echoes 33 ms apart |
| Spring: energy above 6 kHz re the 1 kHz octave | +5.8 dB | -30.8 dB |
| Allocations in `processBlock` over 600 blocks, oversized blocks included | 4 | 0 |
| Host block 4x the prepared size against prepared-size blocks | differs by 0.08 | identical |

### Verification
- `tests/render-check`: **126 PASS, 0 FAIL**. `--mutants`: **30 of 30** —
  each new gate is run against a build with the gated behaviour broken and
  must fail there.
- The same gates on v1.14.0, out of tree: **51 PASS, 42 FAIL**. The decay
  time, SIZE, early-reflection, resonance, stereo, ring-out, allocation,
  plate and spring gates all fail there; the state blob, the preset bank
  shape and the measurer's own checks pass on both.
- `params.tsv` is byte-identical, and a v1.14.0 state blob
  (`tests/fixtures/state-v1.14.0.bin`) loads with all eight values and the
  UI language equal.
- RT60 within 10 % of base x DECAY for all six types at 44.1, 48 and 96 kHz
  (engines driven directly, DECAY 0.5 / 1 / 2 x SIZE 0 / 50 / 100; worst
  +5.3 %, Booth at 96 kHz). Stable at 192 kHz.
- TYPE, SIZE, DECAY, CHARACTER and LOW CUT moves, rapid TYPE switching and a
  run through all 48 presets stay within the click gates.
- pluginval strictness 10 and `auval -v aufx OuSr OuDv` pass.

### Checked by ear
Listening pass in a DAW on 2026-10-01, on the installed build; it asked for
no change. The decay times, the gates above and the levels are measured;
these were set by choice, one constant each, and stand as shipped:
- early-reflection levels and spans, pre-delays and type EQs (carried from
  v1.14.0);
- the plate's shimmer amount and damping. **The plate's echo density is
  under the 0.80 aimed for from SIZE 50 up** (0.92 / 0.77 / 0.70 at SIZE 0 /
  50 / 100, 100 ms in);
- the spring's chirp length and band limit. **The chirp differs by sample
  rate** (3 kHz lags 1 kHz by 6.2 ms at 44.1 kHz and 9.8 ms at 48 kHz),
  because the dispersion filters land on whole samples;
- how much DECAY moves the level (half of the engines' own 4.5 dB is taken
  back);
- the 48 re-voiced presets.

## [1.14.0] - 2026-09-30

**Factory bank reviewed and doubled: 24 -> 48 presets.** MINOR: new presets,
three existing presets play quieter, and one is renamed. No parameter ID,
range, type or state format changed.

### Added
- **24 factory presets, for 8 per type.** Each type gains:
  - a **Send** preset (WET 100 / DRY 0) for an aux bus. Until now every
    preset carried 60-100 % dry, which doubles the dry signal on a send;
  - three voicings that use the dark and bright ends of CHARACTER. The old
    bank only used -30 .. +40.
  - Booth: Snare Ambience, Voiceover, Dark Closet. Room: Drum Room, Wood
    Room, Bright Chamber. Hall: Strings Hall, Dark Hall, Choir Loft. Spring:
    Amp Spring, Dark Tank, Bright Tank. Plate: Snare Plate, Dark Plate, Long
    Plate. Ambient: Frozen Lake, Glass Haze, Soft Halo.

### Changed
- **Insert presets now span +0.2 .. +4.7 dB re input** (K-weighted pink
  noise). Before, they spanned +0.4 .. +7.5 dB, so stepping from Booth to
  Ambient jumped about 7 dB. Infinite Drone, Ethereal and Cloud Nine scale
  WET and DRY together, so the balance is unchanged:
  - Infinite Drone: 60/60 -> 42.5/42.5;
  - Ethereal: 55/75 -> 42.2/57.5;
  - Cloud Nine: 65/70 -> 50.4/54.3.

  All three now measure +4.5 dB, down from +7.5 / +6.8 / +6.7 dB. The Send
  presets sit at +3.2 (Spring) .. +9.7 dB (Ambient) wet-only; on a bus the
  send level sets that.
- **"Spring - Dub Echo" is renamed "Spring - Dub Spring"**, because the
  plugin has no echo. Its values are the same. When the version changes, the
  processor now removes factory files that the table no longer names, so the
  old name does not stay in the installed bank. Sessions that recall it still
  load their own state.
- **The factory table is written in the parameters' own units** (%, x, Hz)
  and converted once through each range with `convertTo0to1`. Before, the
  values were hand-normalised fractions, so skewed DECAY entries needed hand
  math (0.33 meant 0.76x). The other 21 presets recall exactly as before.

### Verification
- `tests/render-check`: **32/32**. It now deletes the installed bank's
  `.factory-version` sentinel first, so it tests this build's table. New
  section 9 checks:
  - 8 presets per type;
  - one Send per type, at WET 100 / DRY 0;
  - the stale "Dub Echo" file is gone;
  - every insert preset is at or below +5 dB re input.

  It prints the full bank with each preset's level. Section 1's count went
  from 24 to 48; all 48 recall their named TYPE.
- **Not yet checked in a DAW:** the new voicings were chosen by parameter
  range and level, not by ear.

## [1.13.1] - 2026-09-30

**Info-tier review sweep (1 finding).** PATCH: dead code only; nothing the
plugin does changes.

### Removed
- **IN-01 — unused preset bridge functions:** `savePreset`, `deletePreset`
  and `isFactoryPreset` were registered on the WebView but never called by
  `index.html` (saving goes through `savePresetWithDialog`; there is no delete
  control). Registrations removed from `PluginEditor.cpp`. The
  `OuariconPresetManager` methods stay (the render check calls
  `isFactoryPreset` directly in C++).
- Untracked `Source/ui/public/modules/preset-manager.js` — a gitignored
  configure-time copy of the shared module's JS, never embedded or served,
  committed by accident. The build still regenerates it locally.

## [1.13.0] - 2026-09-30

**Flutter and shimmer made real; DECAY's top range brought back to life.**
MINOR: Spring, Hall, Ambient and Plate sound different, and so do sessions with
DECAY above 1.0x on large types. No parameter ID, range, type or state format
changed.

### Changed

- **Spring / Hall / Ambient flutter is now pitch.** Until now it was ±3 %
  amplitude modulation, ±0.26 dB before the reverb, which was effectively
  inaudible. It is now a short swept delay (`FlutterDelay`, Lagrange
  interpolation), stated as a peak pitch swing:
  - **Spring** 6 cents at 4.5 Hz;
  - **Hall** 3 cents at 0.15 Hz;
  - **Ambient** 4 cents at 0.4 Hz.

  L and R share one LFO phase. `juce::Reverb` sums its input to mono before
  the combs, so the quarter-cycle L/R offset tried first became a sweeping
  comb filter (a flanger, about −3 dB on noise).
- **Plate shimmer is now an octave up.** Until now it was a 1.5 kHz ring
  modulator (8 %), whose sidebands are inharmonic. It is now a two-grain
  pitch shifter (`OctaveUpShifter`): 40 ms grains, sin²/cos² equal-gain
  windows, each grain's jump landing at its window's zero. It is mixed into
  the reverb input at 0.3 (about −10 dB). It is feed-forward, so output
  stays bit-identical across block sizes.
- **DECAY above 1.0x closes the headroom** to the maximum room size
  (`r + (1 − r)(d − 1)`) instead of multiplying (`r · d`), so every type
  reaches the maximum at 2.0x.
  - Before, the multiply clamped early on big rooms. With Ambient at SIZE 100
    it clamped at 1.05x, and the top ~47 % of the knob moved only damping.
    Ambient tail at 1.25x / 1.6x / 2.0x: v1.12.0 **6.01 / 6.11 / 6.11 s**, now
    **4.27 / 4.95 / 6.28 s**.
  - At and below 1.0x nothing changed, and the default is 1.0x.
  - **Sessions with DECAY above 1.0x on Hall or Ambient ring shorter at
    moderate settings**; the full length is now at the top of the knob.
- The two units live in `Source/ModulationFx.h`, so `tests/render-check`
  measures them directly.
- Factory presets now span +0.5 .. +7.7 dB re input (v1.12.0: +0.5 .. +8.4),
  mostly because the Hall and Ambient presets sit above 1.0x DECAY. Peak on the
  noise input: 0.96.

### Verification

- `tests/render-check`: **23/23**. Section 7 checks three things:
  - each flutter's output equals the ideal swept-delay sine (max error 7e-6)
    and swings exactly its stated cents;
  - the shifter puts a 1 kHz sine at 2 kHz (+103 dB over 1 kHz);
  - Plate's 600/300 Hz ratio is −11.9 dB against Room's −118.7 dB.

  Section 8 checks the Ambient tail across 1.25 / 1.6 / 2.0x. Built against
  the v1.12.0 backup (with the new header copied in so it compiles), the two
  plugin-level checks fail: Plate at −114 dB, and the tail flat at 6.11 s.
  The v1.12.0 click and level gates still pass: TYPE worst 1.26x, spread
  0.12 dB.
- A zero-crossing pitch counter was tried first for flutter. It reported
  isolated 4.5-cent spikes on the 3-cent Hall, which the ideal-sine comparison
  shows are the counter's, not the DSP's, so the gate uses that comparison.
- `auval -v aufx OuSr OuDv`: AU VALIDATION SUCCEEDED. pluginval strictness 10
  (VST3): SUCCESS.
- **Not yet checked in a DAW:** the flutter depths and the shimmer level
  are by ear.

## [1.12.0] - 2026-09-30

**Fresh audit: clicks, level match, gestures, keyboard.** MINOR: every switch
is now click-free, the six types play at one loudness, and the knobs work from
the keyboard. No parameter ID, range, type or state format changed. Two
host-visible NAMES changed (below); sessions and automation still bind by ID.

The click numbers below are **HF bursts**: the peak |x| above 3 kHz (4th-order
high-pass) in the 30 ms after a toggle, in dB re the 0.5 test sine. For scale,
a smoothed WET 20<->100 move measures -60.2 dB. The v1.11.0 render check
scored clicks by peak |second difference|, which on a reverb tracks the tail's
own build-up and can miss a real click. Two v1.11.0 claims fail under the HF
metric: LOW CUT and CHARACTER were not click-free.

### Fixed

- **LOW CUT ON/OFF clicked hard: -1.1 dB HF burst.** v1.11.0 reset the filter
  on the off->on edge, but still switched between filtered and unfiltered wet
  between one block and the next, in both directions. The filter now runs all
  the time, into its own buffer, and ON/OFF is a 20 ms crossfade:
  **-59.5 dB**.
- **LOW CUT frequency jumps clicked: -23.5 dB.** The cutoff is now smoothed
  over 50 ms and set every 32 samples on a TPT state-variable high-pass (the
  same Butterworth response as the old `makeHighPass` biquad, but safe to
  modulate): **-54.6 dB**.
- **CHARACTER still zippered on the Bright side: -46 dB (10<->60).** The 4 kHz
  shelf's coefficients stepped every 32 samples. While CHARACTER is smoothing
  they now follow every sample (once per block when settled): **-66.8 dB**.
  Crossing +0.5 also burst at -51 dB, because the shelf stepped from identity
  to +0.03 dB. Bright now rises continuously from 0: **-67.2 dB**. At +0.5 the
  shelf is +0.03 dB, so the "neutral" readout still tells the truth.
- **TYPE changes clicked: up to 5.4x the steady HF** (Hall<->Plate,
  Room<->Booth). The pre-delay, early-reflection and all-pass delay times
  jumped under signal. The chain before the reverb now ducks to silence over
  10 ms on the OLD type, swaps and clears its lines, then comes back over 10 ms.
  The reverb tail rings on through the swap. The type EQ is two instances,
  crossfaded over 30 ms. Room's EQ used to be skipped and is now an identity
  biquad, so its state is always current. Worst of six pairs: **1.48x**.
- **The six types were 7.7 dB apart** (K-weighted pink noise, WET 100 / DRY 0:
  Booth +1.5 .. Ambient +9.2 dB re input). Each type now carries a fixed trim
  that matches it to Room: Booth +4.9, Hall -2.1, Spring +2.1, Plate -2.1,
  Ambient -2.8 dB. Spread: **0.07 dB**. The trim is applied at the reverb
  INPUT, inside the TYPE duck. Applied at the output, it re-scaled the old
  type's ringing tail on a switch: Ambient -> Booth lifted it 7.7 dB, and TYPE
  measured 2.44x.
  - Factory presets now span +0.5 .. +8.4 dB re input (was +0.1 .. +11.0).
    The noise-input peak across the bank went from 1.53 to 1.12. The preset
    table itself is unchanged.
  - **Sessions change loudness:** Booth and Spring get about 2-5 dB louder,
    and Hall, Plate and Ambient about 2-3 dB quieter.
- **The knob arcs lit a quarter ring at 0 and the full ring at 100 %.** The
  dasharray was the full circle, while the JS used the 270-degree length. The
  SVG was also rotated -135 degrees, so the arc started at 10:30 with the gap
  on the left. Track and vine are now a 103.67 dash (270 degrees), rotated
  +135 degrees: 7:30 to 4:30, gap at the bottom, the way LOW CUT's 20 / 400
  labels always assumed.
- **Nested host gestures.** A wheel notch during a drag, or a double-click
  inside a wheel burst, sent begin, begin, end, end. There is now one gesture
  per parameter, shared by drag, wheel, keyboard and double-click. A drag adopts
  an open burst; a burst closes 200 ms after its last step.
- **A sideways trackpad swipe turned knobs down** (`deltaY === 0` counted as a
  downward notch). Only vertical wheel movement is taken.
- **Gestures left open.** A drag no longer starts from a non-primary button,
  and a second drag can't start while one is running. `pagehide` ends any open
  gesture when the editor closes mid-drag.
- **A failed preset load still showed the new name.** `loadPreset` returns
  false for a file removed while the list was open. The page now keeps the
  loaded preset's name and re-reads the list.
- **Preset names with two ` - ` were cut:** "Hall - Big - Wet" showed "Big".
  Everything after the first separator is now shown.
- **The VU needle was smoothed twice.** A 150 ms CSS transition sat on top of
  the per-frame JS smoothing, restarted every frame and lagged attacks. It is
  gone. The ballistics are now in time (attack ~24 ms, release ~200 ms), so a
  120 Hz display no longer releases twice as fast.

### Added

- **Keyboard and screen-reader support for the knobs and the LOW CUT switch**
  (the R7 item). Each knob is a focusable `role="slider"`, named by its
  caption through `aria-labelledby`, so no new i18n strings. It carries
  `aria-valuenow` and an `aria-valuetext` that matches the readout
  (LOW CUT: "200 Hz"). Keys: arrows 1 % (Shift 0.1 %), PageUp/PageDown 10 %,
  Home/End. The LOW CUT ON/OFF is a `role="switch"` with `aria-checked` and
  Space/Enter. Focus rings use `--leaf` and appear under `:focus-visible` only.
- **`tests/render-check` sections 5 and 6:** HF-burst gates for LOW CUT on/off,
  LOW CUT frequency, three CHARACTER moves and six TYPE pairs, plus the type
  loudness spread.

### Changed

- **Host names:** "LP Filter Freq" -> **"Low Cut Freq"**, "LP Filter On" ->
  **"Low Cut On"** (CODE_REVIEW IN-02). The filter was always a high-pass.
  The IDs `LPFREQ` / `LPON` are unchanged.
- **WebView2 user-data folder** is `%TEMP%/O-SimpleReverb_WebView`, not the
  bare temp root (CODE_REVIEW IN-03).
- **The DECAY readout reads `getScaledValue()`**, so it follows the range's own
  skew instead of a hard-coded 1.585 exponent. Knob setup is one `bindKnob()`
  for all six knobs, replacing the duplicated LOW CUT block. The unused
  `valueDisplay` animation field is removed.

### Verification

- `tests/render-check`: **16/16** on v1.12.0. The same file built against the
  v1.11.0 backup passes all 9 original checks and fails all 7 new ones: LOW CUT
  -1.1 dB, LPFREQ -23.5 dB, CHARACTER -50.7 / -46.1 / -45.9 dB, TYPE 5.38x,
  spread 7.67 dB.
- Output is still bit-identical at block sizes 64 and 512 (Spring,
  CHARACTER -40). Mono renders finite.
- Scripted Playwright pass at 500x350, **19/19**:
  - arc geometry and rotation;
  - a drag with a wheel notch in it is one gesture; wheel + double-click makes
    no nested pairs; a sideways swipe and a right-button drag do nothing;
  - 3x ArrowUp is one gesture, +0.03; Home gives `aria-valuenow` 0.0 /
    `aria-valuetext` "0%"; six knob tab stops;
  - LOW CUT Space/Enter updates `aria-checked`, as one LPON gesture;
  - `pagehide` mid-drag closes the gesture; a failed load keeps its name;
  - no page errors.
- `check-i18n` all pass; `check-ui-labels` all pass; `i18n-fr-lint` and
  `i18n-zh-lint` 0 findings for this plugin; `tests/ui_tip_render_check.js`
  all pass.
- `auval -v aufx OuSr OuDv`: AU VALIDATION SUCCEEDED. pluginval strictness 10
  (VST3, in-process, no GUI tests): SUCCESS.
- **Not yet checked in a DAW:** the listening check of TYPE / LOW CUT switching
  and the new type levels.

## [1.11.0] - 2026-09-27

**Full review: bugs, simplification, UI gestures.** MINOR: sessions and presets
now sound the way their names say, and Spring loses a +20 dB low-end boost.
No parameter ID, range, type or state format changed.

### Fixed

- **12 of 24 factory presets played the wrong reverb type.** The table stored
  TYPE as sixths (0.167, 0.333, 0.5 …) for a 6-choice parameter whose
  normalised step is 1/5. JUCE snaps the value to the nearest index, which
  saved Room and Hall, but every Spring preset ran Hall, every Plate preset
  ran Spring and every Ambient preset ran Plate, and the dropdown showed the
  wrong type too. The table is now k/5. `processBlock` also reads TYPE with
  `roundToInt` rather than `static_cast<int>`: this is defensive, since the
  snapped raw value is already an integer. A user preset saved from an affected
  factory preset keeps the type it was saved with.
- **Spring's "all-pass" chain was a comb cascade.** The feed-forward term had
  the wrong sign (`y = d + g·(x − g·d)` instead of `y = d − g·v`). Computed
  from the difference equation, the 3-stage chain was +20.5 dB at DC with
  −42 dB notches, where an all-pass is flat. It is now a true Schroeder
  all-pass (flat to ±0.00 dB): the same chirpy dispersion without the
  low-end boost or the notches. Verified analytically, not by render.
- **CHARACTER clicked on every large move, not only at centre.** One biquad
  switched family (low-pass ↔ shelf) and `reset()` at every
  Warm/Neutral/Bright crossing, and its coefficients jumped once per block
  with no smoothing. `tests/render-check` measures the peak |second
  difference| of the wet output with CHARACTER toggled every 8 blocks, against
  holding it steady: **2154×** (−80↔−10), **762×** (−80↔0) and **332×**
  (10↔60). CHARACTER is now two filters that always run and never change
  family, fed a 50 ms smoothed value and re-coefficiented every 32 samples:
  - **Warm** is a TPT state-variable low-pass (`StateVariableTPTFilter`), the
    same prewarped Butterworth magnitude as before: 2 kHz..20 kHz, clamped
    to 0.45·fs. Outside Warm it parks at 0.49·fs, which measures −0.009 dB
    at 20 kHz @ 44.1 kHz, so Neutral and Bright sound as they did bypassed.
    −0.5..0 glides between the two.
  - **Bright** is the same RBJ 4 kHz shelf, at 0 dB outside Bright.

  Now: **1.03×** on the Warm side, and **5×** (about −54 dB) on the Bright side
  under the same every-43-ms toggling. A biquad low-pass parked near Nyquist
  was tried first and was worse: its poles sit by z = −1, and its state blows
  up on the next coefficient change.
- **LOW CUT clicked when switched on.** It resumed from filter state left over
  from the last time it ran; it now resets on the off→on edge.
- **Ambient's early reflections were clamped above 156 kHz.** The fixed
  9600-sample capacity (50 ms @ 192 kHz) was shorter than Ambient's 61.5 ms.
  All delay capacities are now sized in ms at the running rate.
- **The VU meter showed only the last block.** Each block overwrote the peak,
  and the 30 Hz timer saw about 1 block in 3 at 512 samples. The audio thread
  now raises a held linear peak (`outputPeak`, CAS max) and the editor
  `exchange()`s it.

### Added

- **Double-click a knob to reset it** to its default (normalised; DECAY 1.0x = 0.5).
- **Host gestures on every UI write.** A mouse-wheel burst is one gesture,
  closed 200 ms after its last notch. The LOW CUT ON/OFF click is bracketed
  too, so hosts record automation for both.
- **`tests/render-check`** (`OUARICON_BUILD_TESTS`, target
  `O-SimpleReverb-render-check`): factory TYPE recall in DSP/host/page,
  CHARACTER click ratios, an Ambient @ 192 kHz smoke render, VU peak hold.

### Changed

- **A knob drag released outside the window no longer sticks.** The first
  button-less `mousemove`, or a window `blur`, ends it.
- **Dead code removed:** `TypePreset::modDepth` (set for six types, never
  read), the `shimmerFreq` member (now the `kShimmerFreq` constant), the
  `spec` member (now local to `prepareToPlay`), `CharacterMode`, and a
  `numSamples > 0` guard behind the early return. The "pitch modulation"
  comment now says what the code does: ±3 % amplitude modulation.

### Verification

- `tests/render-check`: 9/9 on v1.11.0. The same checks built against the
  v1.10.0 backup fail 5: 12 presets wrong, and all four click ratios.
- `check-i18n` all pass; `tests/ui_tip_render_check.js` all pass;
  `boot-all-uis` no diagnostics. A scripted Playwright pass covered
  double-click reset, a single wheel gesture, the LOW CUT gesture, stuck-drag
  release and a normal drag, with no page errors.

## [1.10.0] - 2026-09-27

**UI legibility pass** (review 260924-nho, R4 + R5). The page now reads on the
paper it is painted on: every colour is a token, text uses the
ouaricon-naturalist-001 AA variants, the 9 px floor holds, and the house serif
is actually rendered. MINOR: visible colour and face change; no parameter,
range, type, state format or DSP was touched.

### Changed

- **Palette tokens.** The 4-entry `:root` grew to the full palette, and every
  one of the 47 hex literals outside it is gone — the VU scale's SVG
  `stroke=` attributes and the inline `#8B0000` on the 0 dB label moved to
  classes, and `#TYPE`'s caret data-URI lives in `:root` as `--select-caret`.
  Washes are written `rgba(var(--x-rgb), a)`.
- **AA text colours.** Knob captions `#8B7355` -> `--ink-soft` `#5C4033`,
  readouts `#A08870` -> `--ink`, footer `--ink-soft` at opacity 0.7 -> `--ink`.
  Walnut and moss stay for borders, rings and decoration only.
- **A 0.40 `--paper` wash over `paper.jpg`.** The bare image is a mid ochre
  with stains under the knob row; `.plugin-container` carries `--paper` and
  the image draws at opacity 0.60 over it.
- **Opaque tints under text.** Nav/type/gear, SAVE/LOAD, the LOW CUT switch,
  the preset display and the VU dial were `rgba()` fills, which let the paper
  stains through. They are now the same tints pre-composited over `--paper`
  as opaque hex. The engaged hover-help switch and the open gear moved from
  cream on `#8BA870` (2.48:1) to cream on `--leaf-fill` `#4E6839`.
- **LOW CUT OFF dims the arc only.** It was an inline `opacity: 0.5` on the
  whole knob, which took the caption, the 20/400 scale and the ON/OFF switch
  to 1.0-1.3:1. The JS now toggles `.lp-off`; the CSS dims the SVG.
- **9 px floor.** `.hz-label` and `.vu-db-label` 8 -> 9 px (`.hz-label` also
  lost its 0.7 opacity). `-60` moved from top 44 to 36 px: the resting needle
  struck through it (1.67:1).
- **Bundled EB Garamond** (`modules/ui/eb-garamond`, direct embed: 4 binary-data
  SOURCES, 4 `getResource` branches, `<link>` ahead of the page style).
  `--font-serif` replaces the 11 `'Garamond', 'Times New Roman', …` stacks;
  bare `'Garamond'` had resolved to Times.
- **CHARACTER pin 62 -> 64 px.** The new face measures CHARACTER 63.77 /
  CARACTÈRE 61.55 / 特性 20.00; 62 left English 1.77 px over its box. Every
  other caption is still under the 52 px cliff in all three languages.

### Verification

- **Real-ground pixel probe** (text hidden, transitions off, 2x, worse of
  p5/p95 under each glyph band; en/fr/zh-Hans x default, LOW CUT on, preset
  menu, settings, tooltip, tips off): **416/552 below AA, min 1.02 -> 3/503,
  min 2.93**. The 3 rows are `400` sitting in the open preset menu's drop
  shadow (menu-open only). The after count excludes text under the tooltip box
  itself; without that exclusion it is 45, all of them tip-covered.
- `measure-ui --contrast`: 28/31 below AA per language, 7 under 9 px ->
  **0/31, 0 under 9 px, min 4.70**. (Its baseline scored against the
  `#2A2A2A` host colour because the ground is an `<img>`; the pixel probe is
  the honest number.)
- `check-ui-labels` ALL PASS (130 PASS before and after, en/fr/zh-Hans);
  `check-i18n` pass; `i18n-fr-lint` clean; `i18n-zh-lint` 0 findings;
  `tests/ui_tip_render_check.js` pass; 0 404s (fonts served).
- Knob interaction JS untouched, so the O-ReverseDelay keyboard/ARIA port (R7)
  is still open for this plugin.

## [1.9.0] - 2026-09-05

**Simplified Chinese.** Every caption, hover-help body and accessible name now
renders in `zh-Hans` alongside English and French — 32 entries, 43 emitter rows.
MINOR: a language is added and two English hover-help bodies are corrected; no
parameter, range, type or state format changed, and no DSP was touched.

### Added

- **`zh-Hans` on all 32 entries.** `LANGUAGES` reads three, the selector carries
  a third `<option>` written as numeric character references, and the
  `languageCode` / `languageIndex` codec is three-way and pure ASCII. The six
  reverb type names — Booth, Room, Hall, Spring, Plate, Ambient — and the
  `neutral` readout word stay English inside the Chinese bodies: they are
  `AudioParameterChoice` strings and readout text, and they are what the page
  itself says in every language.

  **DISCLOSED QUALITY LEVEL: `reviewed: 'bt'`, not `'native'`.** This project
  has no native Chinese reader, so the ship bar is a BACK-TRANSLATION: an
  independent pass that has never seen the English renders the shipped Chinese
  back into English, and the drift is read in a language this project can read.
  All 43 rows were carried through that pass, twice — the second round with a
  fresh salt and a **different model**, because a fresh session of the same
  model guards against correlation but not against self-agreement.

      forward   claude-opus-5 forward draft + round-1 correction, 2026-09-05
      reverse 1 claude-sonnet-4-5, fresh non-interactive session, no tools,
                cwd outside the repo
      reverse 2 claude-opus-4-1, second fresh session, fresh salt, no tools,
                cwd outside the repo

  `reviewed: 'native'` stays OPEN and is printed by the lint's R1 rule on every
  run. Nothing here has been read by a native speaker.

  **One row failed the first read and was re-authored, and the failure is worth
  recording because it is a shape any localization wave can repeat silently.**
  Two edits landed together: the English and French gear bodies had their
  exclusivity clause deleted, and the Chinese row for that same body was
  authored — from the text as it stood BEFORE the deletion. So the Chinese went
  on asserting that the panel holds only one row after the English had stopped,
  and **every automated gate was green**: `check-i18n` only asks that the key
  resolves, the lint only checks typography and terminology, and no tool in this
  repo compares a `zh` body against its own `en`. The reverse reader returned
  the deleted sentence, in the language it had been deleted from. Round 2
  returned the corrected English byte-for-byte.

- **A CJK font tail before the trailing generic on every stack that can render
  a Han glyph.** Chromium resolves a bare generic against the document's `lang`,
  so under `zh-Hans` it is already a Chinese face and a tail written after it is
  never consulted. Verified by computed style: 13 Han-bearing nodes of 62
  visible, all 13 through a PingFang SC stack.

### Fixed

- **Five font stacks named no face this machine has.** Six of the eleven already
  named `'Times New Roman'`; the other five read `'Garamond', serif` and nothing
  else. Garamond is absent here (0 family matches against 4 for Times New
  Roman), so those five reached their trailing generic for every codepoint they
  rendered — Latin included — and a bare generic resolves against the DOCUMENT
  language, so their ASCII changed face the moment the page language did, with
  no translated string anywhere near it.

- **The language hover-help STATED A COUNT as well as naming the pair**, in one
  sentence, and the gear body separately asserted that nothing besides the
  language lives in the settings panel — false since the hover-help switch
  landed there. The count is the form that reads most obviously wrong the moment
  a third option is in the selector. All of it deleted, English and French, not
  extended into a three-item list.

- **Four elements grew 3 px on the Chinese arm** from `line-height: normal`
  resolving against a taller Chinese face. Pinned to their own measured English
  boxes, unitless and scoped, no-ops in English and French.

- **`tests/ui_tip_render_check.js` asserted `LANGUAGES.join(',') === 'en,fr'`.**
  That is the worse of the two ways a gate can name its own languages: it does
  not merely fail to notice a third, it **hard-fails the day one arrives, on a
  table that is correct**. Replaced with a derive-or-abort check that the list
  is usable — an array, English present, more than one entry — because an empty
  or single-entry list would let every language-driven assertion pass vacuously.
  A planted empty export was observed to trip it.

### Verification

`check-i18n` exit 0; `check-ui-labels` exit 0, 0 FAIL on all three arms;
`i18n-zh-lint` 0 findings, `BELOW SHIP BAR 0`; `i18n-fr-lint` exit 0; the tip
gate passes with a real Chinese arm. Zero Han under `Source/**` with the
positive control fired. `auval -v aufx OuSr OuDv` AU VALIDATION SUCCEEDED.

## [1.8.1] - 2026-09-03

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


## [1.8.0] - 2026-09-03

A switch for the hover help. The tooltip layer this plugin already had could
not be turned off; twenty of the suite's forty-three plugins already carried
that switch and twenty-three did not. This closes one of the twenty-three.

### Added

- **A hover-help switch in the settings popover.** `#tips-toggle`, a second
  `.settings-row` under the language selector, on the newer `#tips-toggle` /
  `label.hoverHelp` convention rather than the older `#help-toggle` spelling.
  It gates the tooltip renderer's own `show()` — a delegated renderer has no
  bindings to unbind — and persists under the localStorage key
  `osrv.tipsEnabled`.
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

- **The second row costs nothing.** With the popover forced open it occupies **y 256..313, 170 x 57 px — byte-identical in English and French** — inside a 500 x 350 frame. The switch face measures **42.00 x 16.00 px in both languages**.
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

### Reused, not duplicated

- **This plugin already declared `ui.on` and `ui.off`**, in its own casing and
  with its own French abbreviations — *ON / OFF* and *ACT. / DÉS.* The switch
  binds those existing keys rather than adding a second pair. A duplicate key in
  the same frozen object is a silent last-wins overwrite that no assertion in
  `check-i18n` can see, and the shorter French faces are the ones this page's
  geometry was already measured against.


## [1.7.2] - 2026-08-31

Defects found by reading the French against the code. Stage O of the repo-wide i18n rollout.

### Fixed

- **item 47 — footer wordmark and console banner:** both hard-coded `v1.5.5` (`index.html:932` and `:1866`) on a plugin at 1.7.1, four versions stale since v1.5.7, inside an `I18N_EXEMPT` entry that matched the literal text → the version now lives in an empty `<span id="versionLabel">` that the page fills at runtime from a new `getPluginVersion()` native function (`PluginEditor.cpp`, `JucePlugin_VersionString`, i.e. the CMake `VERSION`) — the O-DigiDelay / O-Tremolo shape — and the banner reads the same value. The exemption is now `"Ouaricon Audio"` scoped to `.footer` (by element, not by matching a value that changes every release); the span is empty in the markup, so it is no text node a static scan can see, and what it holds at runtime is a readout (D-03). **Fallback is the empty string:** if the native function is missing, throws, rejects or returns nothing, the wordmark reads `Ouaricon Audio` alone and the banner says `UI initialized (version unavailable)` — no invented number. Under the shared ui-stub the span shows the stub's own `v0.0.0-stub`.

### Geometry

- **Zero movement.** `check-ui-labels --plugin O-SimpleReverb` `moved=0` before and after in all three driven states, `[8b]` still 1. The wordmark (Range over `.footer` contents, 500 x 350, identical in both languages): `Ouaricon Audio v1.5.5` (one span) 91.66 px → `Ouaricon Audio v1.7.2` (two spans; the inter-span space adds 1.50) 93.16 px; the fallback `Ouaricon Audio` 64.16 px; the ui-stub's `v0.0.0-stub` face 113.16 px. The footer is `text-align: center` with nothing beside it, so no other element moves. `tests/ui_tip_render_check.js` 169/169 unchanged.
- After this release the wordmark and the banner are no longer version sites: a bump touches `CMakeLists.txt` `VERSION` and the `i18n.js` header line only.

## [1.7.1] - 2026-08-31

French copy revised. Stage N of the repo-wide i18n rollout.

### Changed

- **14 of 29 French entries revised** against the suite glossary (`scripts/i18n-fr-glossary.js`) and its lint, which went 35 findings to 0 with `--strict` exiting 0. Terminology: **LIRE → OUV** on the preset Load button and *Lire un préréglage* → **Ouvrir un préréglage** on its accessible name (*lire* means to read or to play, never to load); **EFFET → TRAITÉ** on the Wet knob and in its tooltip title, which makes the pair **Traité / Direct** the glossary's settled wet/dry; *Enregistrer un préréglage* → *Enregistrer **le** préréglage*; *un filtre de voicing* → *un filtre de **coloration*** (the anglicism named no on-screen face — it is the type-specific EQ at `PluginProcessor.h:162`); *un fondu* → *un fondu **enchaîné*** for a crossfade; *aide contextuelle* → *aide au survol*. Typography: straight `'` → typographic `’` throughout — the file had been drafted with the straight form, so every body changed — plus U+00A0 before `%`, `:` and `;` and between a number and its unit. Grammar: a missing comma after *Tant qu'il affiche DÉS.*. Meaning: *at all* restored to `tip.lowCut`, and the calque *elle ne déplace que l'espace* replaced by *elle n'agit que sur l'espace*.
- **`<html lang>` now follows the language selector** (canon change, all plugins), so assistive technology reads the page in the language it is displayed in.

### Geometry

- **Zero movement, and zero height movement.** `check-ui-labels --plugin O-SimpleReverb` is BYTE-IDENTICAL to the pre-change baseline — `moved=0` in the geometry diff, the same 10 of 10 `[data-i18n]` elements, `[8b]` still 1. **OUV** measures 23.17 px in a 30.00 px content box (CHARGER 51.30, OUVRIR 41.34 and CHARG. 40.52 are all past the pin) and **TRAITÉ** 36.80 px against cliff A's 52.00, so both are inert. `tests/ui_tip_render_check.js` 169/169: all ten French tooltip rectangles are identical before and after, tightest bottom clearance still 21.9 px on `tip.lowCut`, despite the no-break spaces and three grown bodies.
- The v1.7.0 header's width table was re-measured with the gates' own method and holds to the hundredth on all twelve strings.

### Known

- `reviewed: false` is unchanged on all 29 entries. This pass is a second machine reading against a glossary and a lint; the flag records a native speaker, and none has read this file.
- **OUV and ENR carry no period on purpose.** Label-in-name (WCAG 2.5.3) matches case-insensitively: *ouv* is a substring of *Ouvrir un préréglage* and *ouv.* is not.
- The footer wordmark and the console banner still hard-code `v1.5.5` and are stale by four versions. The footer string is an `I18N_EXEMPT` entry matched by TEXT and Stage N does not re-open exemptions; the repair that exemption already names — an `id="versionLabel"` span filled at runtime — remains the right one.

## [1.7.0] - 2026-08-30

### Added

- **Hover-help, in both languages.** Ten tooltips — the eight APVTS parameters plus the gear button and the language selector — authored in English and French in `Source/ui/public/js/i18n.js` and bound in `TIP_BINDINGS`. Each body says what the control does, when to reach for it, and ends with its range and unit. All French is machine-drafted and flagged `reviewed: false`; the native-speaker worklist for this plugin is now 29 entries (10 tooltip, 19 label).
- **A renderer, because the page had no way to show one.** v1.6.0 had no `#tooltip` element, no `.tooltip` rule and no hover handler; canon v2's `applyI18n()` only writes `data-tip-title` and `data-tip` onto the anchors and stops. Authoring the copy alone would have shipped ten INVISIBLE strings past three green gates — `check-i18n` only counts bindings, `check-ui-labels` has no tooltip awareness, and `boot-all-uis` counts `aria-label` and `title` and never `data-tip`. So `setupTooltips()` lands in the same commit: the delegated, cursor-following family ported from O-simpleFM, clamped on all four edges at an 8 px margin, styled in this page's own cream-and-brown-ink vocabulary with the title line in the olive `#3C5C1A` the VU bezel and the active toggle already use.
- **`tests/ui_tip_render_check.js`** — 169 assertions, the evidence seat no shipped gate can provide. Drives the real page at the shipping 500 x 350, hovers all ten anchors in English and French and back, asserts the rendered title and body are BYTE-EQUAL to the table (not "contains" — a stale title passes a contains check) and that the tip rectangle is inside the frame on all four edges. `TIP_BINDINGS`, the `max-width` cap, the clamp margin and `setSize` are all PARSED out of the shipped files, never retyped.
- **Runtime parameter inventory.** `.planning/params.tsv` plus the `OUARICON_BUILD_TESTS` / `ouaricon_add_param_dump()` wiring in `CMakeLists.txt`. A regex over `createParameterLayout()` is not authoritative; only a walk of `getParameters()` on a constructed processor is.

### Changed

- **The focus arm is latched to the keyboard.** A mouse click on a `<button>` focuses it, so the reference renderer's unconditional `focusin` rule re-opens the tip `pointerdown` just hid and parks it over whatever the click opened — measured at 5110 px² across this plugin's own settings popover with the latch removed. `:focus-visible` is deliberately not the discriminator: Chromium reports it false for a programmatic `.focus()` following a click, so a gate driving focus directly would measure "no tip" and record that as correct. A `lastInputWasPointer` latch cleared by any keydown gates the arm, and the render gate asserts BOTH halves separately — a click opens no tip, AND a real tab-ring walk still does.
- **The opacity transition moved onto `.tooltip.show`**, so the surface fades in and SNAPS out. `check-ui-labels`' state driver clicks `#gear-btn` and `#LPFREQ-value`, both of which are anchors; a two-way transition would leave the surface at an intermediate opacity for 120 ms after each click, and a sweep measuring English inside that window and French outside it would see two different visible element sets.

### Geometry

- **Zero movement.** `check-ui-labels --plugin O-SimpleReverb` is BYTE-IDENTICAL to the pre-change baseline in all three driven states — `moved=0` before and after, the same 10 of 10 `[data-i18n]` elements, and the `[8b]` non-label count unchanged at 1 (the botanical overlay). The hidden surface enters neither the label sweep nor the geometry diff. **No pin was added, so none is claimed and none is owed a negative control.**
- `boot-all-uis`: `text=26 aria=7 title=0 i18n=10`, identical to v1.6.0. An empty hidden surface adds nothing to the text count.

### Known

- **`LPFREQ` / `LPON` are named "LP Filter Freq" / "LP Filter On" and the DSP is a HIGH-pass** (`makeHighPass`, `PluginProcessor.cpp:603`). The page's `LOW CUT` caption is the half that is right, and the tips follow the caption. Deliberately NOT repaired: renaming an `AudioParameterFloat` changes what every host shows in its automation lane.
- All eight parameters declare no `withLabel()`, so every unit in the tooltip copy was recovered from the page's own formatter rather than from the dump.
- The footer wordmark still reads a hard-coded `Ouaricon Audio v1.5.5` and is stale against this version, for the same reason recorded at v1.6.0.

### Changed
- **The French decimal separator is a comma.** Settled by the developer,
  2026-08-30, after two plugins in the same Stage M batch shipped opposite
  answers. `tip.decay`'s `1.0x` and `De 0.5x à 2.0x` now reads `1,0x` and `De 0,5x à 2,0x`.

  The reasoning that produced the point was that the readout formats with a
  point in both languages under D-03, so a body saying `0,1` beside a readout
  saying `0.1` names a control the page does not have. The decision went the
  other way: the comma is correct French and it is what all 21 already-shipped
  tooltip plugins write. **The readout keeps its point** — D-03 exempts the
  readout NODE and that has not moved — because a readout is a
  machine-formatted value and a tooltip body is prose.

## [1.6.0] - 2026-08-29

### Added

- **The page speaks French.** Nineteen keys in a new `Source/ui/public/js/i18n.js` — eleven visible captions and eight accessible names — plus a settings popover in the bottom-left page margin carrying the language selector, a `getUiLanguage` / `setUiLanguage` native-function pair, and session persistence through a non-parameter `uiLanguage` property on the APVTS state tree. All French is machine-drafted and flagged `reviewed: false`; no native speaker has read it.
- **No hover-help was authored.** v1.5.7 carried no `data-tip` anywhere, so `I18N` and `TIP_BINDINGS` are both empty — this plugin's correct state, which `check-i18n` assertion 2 reports as "0 tip(s) bound". Tooltip copy is a later stage's job.

### Changed

- **Four native `title=` attributes DELETED, not localized.** `Previous preset`, `Next preset`, `Save preset` and `Load preset` moved verbatim into `data-i18n-aria` accessible names; a native `title` renders a second, untranslated OS tooltip. The plugin's own wording was kept rather than harmonised with its siblings'. `#preset-display` gets no accessible name, because v1.5.7 gave it no `title` and inventing one is not this change's job.
- **Both `alt` attributes keyed** through `data-i18n-alt` rather than emptied.
- **The low-cut ON/OFF toggle is now a localized label.** `#LPFREQ-value` carries the readout class but never holds a number and is a clickable control, so D-01 arm 3 was overruled with reasons recorded in `js/i18n.js`. It reads `ACT.` / `DÉS.` in French; `MARCHE` was rejected on measurement (it would move the whole low-cut knob 4.40 px).
- **Three geometry pins, all load-bearing.** `#preset-save` 41 px and `#preset-load` 44 px (the header is `space-between` with 163.58 + 290.42 = 454.00 px of content and therefore ZERO slack; the French captions SHRINK and would re-centre the whole bar), and `#CHARACTER-knob > .knob-label` 62 px (the only caption on the page past the 52 px knob floor in English). Each was removed alone and re-broke the gate. `.settings-label { white-space: nowrap }` ships as a declared GUARD, not a pin: its negative control passes.

### Geometry

- English v1.5.7 → v1.6.0: **zero of 96 elements moved** at the 0.5 px gate tolerance; at 0.01 px, ten moved by at most 0.39 px, every one attributable to a named pin, and nothing moved vertically. Document scroll extent unchanged at 500 x 350.
- French vs English at v1.6.0: **zero non-label elements moved** — in the default state, with the settings popover open, and with the preset dropdown open. The only boxes that differ are the five keyed captions that changed width.
- **No layout change was needed and French caused nothing.** Six of eleven French strings are the same width or narrower than their English.

### Known

- The footer wordmark is a hard-coded `Ouaricon Audio v1.5.5` and is STALE against this version. Deliberately not repaired here: it is a user-visible change unrelated to localization, and the right fix is the runtime-filled `id="versionLabel"` span two sibling plugins already use.

## [1.5.7] - 2026-08-02

### Changed

- **License headers:** Added AGPL-3.0 notice headers to all Ouaricon-authored source files (repo-wide licensing sweep). No functional changes.

## [1.5.6] - 2026-07-07

Resolves all Critical and Warning findings from the 2026-07-05 code review (CODE_REVIEW.md).

### Fixed

- **CR-01 — FileChooser use-after-free:** Both `savePresetWithDialog` and `loadPresetFromFile` completions captured raw `this` and the WebView-owned `complete` callback; closing the plugin window while the dialog was open could crash the host. Completions now capture a `Component::SafePointer` and bail with a bare return after editor teardown (calling `complete()` there would itself be a UAF — same fix class as O-MicrotonalSampler v1.23.5 W12).
- **CR-02 — Inverted DECAY skew:** Skew was 1.585 (the reciprocal of the intended value), putting 1.47x at knob center while the UI readout and all 24 factory presets were authored against the intended 0.6309 curve. Skew corrected to 0.6309: the plugin UI, the DAW generic parameter view, and the factory presets now all agree, and "short decay" presets are actually short. **Note:** saved sessions are unaffected (normalized values reinterpret), but user presets saved under ≤ v1.5.5 will load with a different — now correct — audible decay.
- **CR-03 — Audio-thread heap allocation (filter coefficients):** All `IIR::Coefficients::makeXXX` calls reachable from `processBlock` (character warm/bright, low-cut frequency, type-EQ on type change) replaced with stack-based `ArrayCoefficients` assignments (identical math, no allocation). `prepareToPlay` primes each filter state through the same path so audio-thread assigns never reallocate.
- **CR-04 — First-callback buffer allocation:** `dryBuffer`/`wetBuffer` are now pre-allocated in `prepareToPlay`; the `setSize` calls in `processBlock` are no-op reuse instead of a guaranteed allocation on the first audio callback (and on every block-size increase in variable-block hosts).
- **WR-01 — Preset stale-state inheritance (preset-manager v1.0.3):** `applyPresetJson` resets every parameter to its default before applying, so presets missing a key (e.g. saves from builds predating LPFREQ/LPON) no longer inherit whatever LP state was live.
- **WR-02 — CHARACTER readout mismatch:** The UI labeled the middle half of the range "neutral" while the DSP engages filtering outside ±0.5. Readout now mirrors the DSP threshold and shows a continuous amount ("warm 62%", "bright 30%", "neutral" only in the true dead zone).
- **WR-03 — Wet/dry zipper noise:** Wet and Dry gains were raw per-block values; knob drags and automation stepped at block rate. Both gains now run through 20ms `SmoothedValue` ramps applied per-sample in the mix loop.
- **WR-04 — Factory presets rewritten on every instantiation (preset-manager v1.0.3):** `initializeFactoryPresets` now checks a version-stamped `.factory-version` sentinel and only rewrites the 24 factory `.json` files when the plugin version changes — removing 24 synchronous message-thread file writes per instance/scan pass and the concurrent-construction file race.
- **WR-05 — Unconstrained bus layouts:** Added `isBusesLayoutSupported` limiting the plugin to matched mono/stereo. Previously surround hosts could negotiate 4/6-channel layouts on which channels ≥ 2 silently received dry-only output.

### Testing

- Built Release (VST3 + AU + Standalone), auval validation, installed to system folders.

## [1.5.5] - 2026-02-15

### Added

- **Version footer:** Added "Ouaricon Audio" version label in the plugin UI footer

## [1.5.4] - 2026-02-08

### Changed

- **VU meter size:** Enlarged from 80px to 100px diameter (1.25x scale) for better readability. Needle, pivot, arc, tick marks, and dB labels all scaled proportionally.
- **VU meter dB labels:** Repositioned inward along the arc and increased font from 7px to 8px for legibility.

## [1.5.3] - 2026-02-08

### Changed

- **VU meter size:** Enlarged from 80px to 100px diameter (1.25x scale) for better readability. Needle, pivot, arc, tick marks, and dB labels all scaled proportionally.
- **VU meter dB labels:** Repositioned inward along the arc and increased font from 7px to 8px for legibility.

## [1.5.2] - 2026-02-07

### Fixed

- **VU meter dB label accuracy:** Tick marks and dB labels (-60, -30, -12, -6, 0) repositioned to mathematically correct angles on the arc for the linear dB scale. Previous positions were hand-placed for visual spacing and were up to 61° off from actual dB values.

## [1.5.1] - 2026-02-04

### Fixed

- **Real-time safety:** Pre-allocate dry/wet buffers as persistent members instead of allocating on the audio thread every processBlock call
- **Dead code removed:** Unused `allPassStateL/R` arrays (declared but never read in all-pass processing), unused `modDelaySamples` variable
- **Cached parameter pointers:** `getRawParameterValue()` results cached in constructor instead of looked up every processBlock
- **Cleaner initialization:** `shimmerFreq` initialized at declaration to `kDefaultShimmerFreq`, destructor defaulted

## [1.5.0] - 2026-01-24

### Changed

- **Plugin renamed:** OuariconSimpleReverb → O-SimpleReverb
- **Display name:** Now shows "O-SimpleReverb" in DAWs and plugin lists
- **Preset location:** Migrated from `~/Library/Ouaricon Simple Reverb/` to `~/Library/O-SimpleReverb/`
- **UI header:** Updated title display

### Technical Notes

- Folder renamed from `plugins/OuariconSimpleReverb` to `plugins/O-SimpleReverb`
- CMake target renamed to O-SimpleReverb
- Class names updated: OSimpleReverbAudioProcessor, OSimpleReverbAudioProcessorEditor
- Plugin code (OuSr) preserved for parameter compatibility
- Existing presets will be migrated automatically

### Migration Notes

- DAW sessions using the old plugin name will need to reload the plugin
- User presets will be migrated from old location to new location

## [1.4.1] - 2026-01-13

### Added

- **Save button:** Opens system save dialog to save current settings as a user preset
- **Load button:** Opens system file picker to load a preset from any location

### Changed

- **Title:** Restored "Ouaricon Simple Reverb" with line break after "Ouaricon"

### Technical Notes

- Added `savePresetWithDialog` and `loadPresetFromFile` native functions
- Uses JUCE FileChooser for async file dialogs
- Save targets User presets directory, Load can browse anywhere

## [1.4.0] - 2026-01-13

### Added

- **Preset system:** Integrated OuariconPresetManager module for preset persistence
- **24 factory presets:** 4 presets per reverb type (Booth, Room, Hall, Spring, Plate, Ambient)
  - **Booth:** Vocal Booth, Drum Close, Tight Room, Whisper
  - **Room:** Small Room, Live Room, Studio A, Jazz Club
  - **Hall:** Concert Hall, Cathedral, Theater, Ballroom
  - **Spring:** Vintage Spring, Surf Guitar, Dub Echo, Twang
  - **Plate:** Studio Plate, Shimmer Plate, Vocal Plate, Lush Plate
  - **Ambient:** Pad Wash, Infinite Drone, Ethereal, Cloud Nine
- **Preset navigation:** Previous/Next buttons for quick preset browsing
- **Preset dropdown menu:** Click preset name to see categorized list of all presets

### Changed

- **Header layout:** Title shifted left, preset bar positioned on the right
- **Title:** Shortened from "Ouaricon Simple Reverb" to "Simple Reverb" for space

### Technical Notes

- Uses Ouaricon Module System (`ouaricon_add_module`)
- Presets stored in `~/Library/Ouaricon Simple Reverb/Presets/`
- Factory presets in `Factory/` subdirectory, user presets in `User/`
- Native functions registered: savePreset, loadPreset, getPresetList, getCurrentPreset, selectNextPreset, selectPreviousPreset, deletePreset, isFactoryPreset
- No parameter changes - fully compatible with v1.3.x sessions

## [1.3.2] - 2026-01-13

### Changed

- **Decay dial:** Now properly centered at 1.0x (0.5x left, 1.0x center, 2.0x right)
- **Low Cut dial:** Added Hz indicators (20 / 400) on left and right sides
- **Footer:** Removed "Ouaricon Audio | v1.3.x" label for cleaner look

## [1.3.1] - 2026-01-13

### Changed

- **Low Cut filter:** Renamed from "LP Filter" to "Low Cut" - now a high-pass filter (cuts low frequencies from reverb)
- **Filter toggle:** Changed from double-click on knob to clickable OFF/ON button below the dial
- **Decay control:** Now a multiplier (0.5x to 2.0x) that scales reverb tail length relative to each type's base decay
  - 0.5x = shorter, tighter reverb
  - 1.0x = default (unchanged)
  - 2.0x = longer, more sustained reverb

### Fixed

- **Decay not affecting reverb:** Decay now properly scales both room size and damping for audible difference

## [1.3.0] - 2026-01-13

### Added

- **Lowpass filter:** New LP Filter control (20-400Hz) with on/off toggle applied to wet signal
  - Double-click knob to toggle on/off
  - Dragging automatically enables the filter
  - Useful for creating darker, more muffled reverb tails
- **VU meter dB indicators:** Added tick marks and labels at -60, -30, -12, -6, and 0 dB
- **VU meter color gradient:** Needle now transitions from green (quiet) through yellow to red (loud)

### Changed

- **VU meter rotation range:** Expanded from ±45° to ±90° (180° total sweep) for better visual feedback
- **Flora background:** Increased botanical overlay size from 75% to 150% height (2x larger)
- **Top row layout:** Now 4 columns to accommodate LP Filter dial (Character, LP Filter, Wet, Dry)

### Technical Notes

- New parameters: LPFREQ (20-400Hz), LPON (toggle)
- Lowpass filter uses IIR coefficients, updated only when frequency changes
- VU meter color calculated per-frame based on normalized position

## [1.2.1] - 2026-01-13

### Changed

- **Dial alignment:** Decay now aligned beneath Character (left column), Size beneath Dry (right column)
- **VU meter size:** Enlarged from 50px to 75px diameter for better visibility
- **Layout:** Bottom row now uses 3-column grid matching top row for consistent alignment

### Fixed

- **VU meter functionality:** Connected VU meter to audio output level via C++ backend timer (30Hz updates)
- **Needle size:** Increased needle height to 30px to match larger meter

### Technical Notes

- Added `outputLevelDB` atomic in PluginProcessor for thread-safe level metering
- Added Timer inheritance to PluginEditor, emitting "outputLevel" events at 30Hz
- VU meter responds to actual audio signal with attack/decay smoothing

## [1.2.0] - 2026-01-13

### Changed

- **Knob design:** Replaced simple gradient knobs with Ouaricon aesthetic botanical seed cross-section style (matching Ouaricon Tremolo)
- **Type dropdown:** Removed "Type" label, centered text inside dropdown menu
- **Dial layout:** Moved dial labels above dials, keeping value readings below
- **Character display:** Now shows "warm" (0-25%), "neutral" (25-75%), "bright" (75-100%) instead of percentage
- **Background image:** Changed to full-size centered positioning (no scaling/cropping)
- **Bottom row layout:** Reorganized with Decay and Size dials flanking central VU meter

### Added

- **VU meter:** Small circular level meter (50px) positioned between Decay and Size dials, matches Ouaricon Analog EQ style
- **Knob indicators:** Triangle-style position indicators on each dial

### Technical Notes

- UI-only changes, no DSP modifications
- No parameter changes - fully compatible with v1.1.x presets
- VU meter listens for `outputLevel` events from JUCE backend

## [1.1.0] - 2026-01-13

### Added

- **Type-specific DSP processing:** Each reverb type now has distinct sonic character through dedicated DSP chains:
  - **Booth:** Very short pre-delay (3ms), minimal early reflections, narrow stereo, high-pass EQ at 150Hz
  - **Room:** Natural 15ms pre-delay, balanced early reflections, full stereo width, neutral EQ
  - **Hall:** Long 50ms pre-delay, spacious spread-out reflections, subtle modulation, gentle high roll-off
  - **Spring:** 20ms pre-delay, all-pass dispersion chain for metallic chirp, 4.5Hz flutter modulation, resonant mid peak at 800Hz
  - **Plate:** Short 8ms pre-delay, dense early reflections, ring modulation shimmer effect, bright high shelf at 5kHz
  - **Ambient:** 35ms pre-delay, maximum diffusion, slow 0.4Hz dreamy modulation, softened highs for washy ethereal sound

- **Pre-delay lines:** Type-specific pre-delay times (3-50ms) create distinct spatial separation
- **Early reflection network:** 4 comb filters per channel with prime-number delay times, scaled per type
- **All-pass dispersion:** 3-stage all-pass chain for Spring's characteristic metallic chirp
- **Modulation LFO:** Configurable rate/depth for Spring flutter and Ambient movement
- **Plate shimmer:** Subtle ring modulation effect for Plate's bright shimmering character
- **Type-specific EQ:** Each type has tailored frequency shaping (high-pass, shelves, peak filters)

### Fixed

- **Root cause:** All six reverb types previously used identical Freeverb algorithm with only subtle parameter differences. Types are now dramatically different through dedicated DSP processing chains.

### Technical Notes

- Sample-by-sample processing for pre-delay, early reflections, all-pass, and modulation
- Block processing for main reverb, type EQ, and character filter
- Tail length updated to 10.0 seconds for proper DAW handling
- No breaking changes - all parameters remain compatible with v1.0.x presets

## [1.0.1] - 2026-01-13

### Fixed

- **Missing check_native_interop.js:** Added required JUCE WebView interop file that was missing from resource provider. This was the root cause of all WebView parameter binding failures.
- **JavaScript rewrite:** Rewrote parameter binding to match working DriveVerb pattern - removed DOMContentLoaded wrapper, use lastY tracking instead of startValue pattern.
- **Knobs not interactable:** Fixed by adding check_native_interop.js and correcting JS API usage.
- **Reverb type switching had no effect:** Fixed by proper ComboBox state binding with getChoiceIndex/setChoiceIndex methods.

### Changed

- **Title:** Changed from "Simple Reverb" to "Ouaricon Simple Reverb" for brand consistency.

## [1.0.0] - 2026-01-13

### Added

- Initial release
- 6 reverb types: Booth, Room, Hall, Spring, Plate, Ambient
- Character control (Warm/Neutral/Bright tonal shaping)
- Independent Wet and Dry level controls
- Decay time control (0.1s to 10s)
- Room Size control
- Ouaricon Naturalist aesthetic (botanical theme)
- WebView-based GUI with custom knob interactions
