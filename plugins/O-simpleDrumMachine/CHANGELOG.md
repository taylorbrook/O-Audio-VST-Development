# Changelog - O-simpleDrumMachine

All notable changes to this plugin are documented here.
Format loosely follows [Keep a Changelog](https://keepachangelog.com/).

## [1.0.1] — 2026-12-11

**New dials. Looks only: no parameter, DSP, state or interaction change.**

### Changed

- All 10 dials are now the suite's fluted dial from the shared fluted-dial module 1.2.0: fluted rim, smooth cap, ink index line, printed dot scale with larger dots at minimum, centre and maximum. The rim, cap and scale stay still; only the index turns. Replaces the segmented seed knob and its stem.
- The nine pad-editor dials draw at 46 px at the same centres inside their unchanged 48 px click areas, so the printed scales clear the dotted section-title rules above them. Master keeps its full 40 px.
- Hovering or pressing a dial lifts its body, cap and index only (1.05 / 0.98); the printed scale never moves. Captions, readouts and click areas do not move.

### Testing

- check-ui-labels 213 PASS lines (unchanged from 1.0.0); check-i18n --strict-v2 passes; dial-scale selftest passes; binding, live and tooltip probes pass with 0 failures (binding-probe now reads the index angle from the knob's --fd-rot); native-name-diff and uitick-key-diff pass.
- Renders at the shipping frame (1060 x 640), 1x and 4x, in en / fr / zh-Hans, at rest, in the 4 gate states and with pad 5 selected: every box outside the dials moves 0 px; the closest dot sits 2.5 px from the Sample title rule (Start's top dot); Master's scale clears by 4.8 px.
- Drag, host value changes (index at -135 / -67.5 / +135 deg for 0 / 0.25 / 1), value entry, double-click, Alt-click and the wheel on Tune and Master give the same values as 1.0.0; on hover and press no dot moves (0 px).

## [1.0.0] — 2026-11-21

First release. A simple 16-pad, MPC-style one-shot drum sampler for the education
"simple" set. It has no internal sequencer and no synthesis at play time: it holds
sounds and the DAW plays them. Students build the pattern in the piano roll or drum
editor, which makes the point that *MIDI is control data*: a note-on is only a
trigger that tells pad N to fire.

Built in four staged passes (Foundation → DSP → GUI → Polish), each gated by an
offline render harness, a state check and pluginval/auval.

### Added

- **16 pads on the GM drum map** (notes 36–51, pad 1 = note 36). A factory kit
  loads at start-up so the plugin makes sound immediately: Kick, Side Stick, Snare,
  Clap, Snare 2, Low Floor Tom, Closed Hat, High Floor Tom, Pedal Hat, Low Tom,
  Open Hat, Low-Mid Tom, Hi-Mid Tom, Crash, High Tom, Ride. The hats share choke
  group 1, so an open hat is cut by a closed or pedal hat.
- **Per-pad controls**, each a single plain-language control with a tooltip:
  Start, Tune, Level, Pan, Attack, Decay, Filter (Off / LP / HP) with Cutoff and
  Reso, Reverse, Vel Sens and Choke Group.
- **Your own samples.** Drop a WAV, AIFF or FLAC onto a pad or the waveform well,
  or use **Load…**. User samples are embedded losslessly in the session, so a
  project still plays when the original file has moved or is on another machine.
  A sample that can't be found shows as **Missing**, with a one-click
  "Restore factory sample".
- **Waveform view** for the selected pad: drag the start marker to trim, see the
  Attack/Decay envelope drawn over the sample, and watch a play cursor run across
  it (left to right over the mirrored waveform when Reverse is on).
- **Activity feedback:** pads flash on incoming notes and on click, and a MIDI-in
  readout shows the last note and velocity.
- **Languages:** English, français, 简体中文.
- **Host note names (VST3).** Hosts that read plugin pitch names (Reaper, Cubase)
  label notes 36–51 with the pad names above. The names are in English and fixed to
  the GM slots. AU hosts such as Logic use their own GM drum map, which matches.
