# Changelog - O-simpleDrumMachine

All notable changes to this plugin are documented here.
Format loosely follows [Keep a Changelog](https://keepachangelog.com/).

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
