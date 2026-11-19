# O-simpleDrumMachine - Creative Brief

## Overview

**Type:** Synth (Pedagogical Sample-Pad Drum Machine)
**Core Concept:** A simple 16-pad, MPC-style drum sampler for the education "simple" set. You load your own samples onto pads, trim where each one starts on a waveform, shape it with a few basic drum-machine controls, and sequence it from the DAW's piano roll over MIDI.
**Status:** 💡 Ideated
**Created:** 2026-11-18

## Vision

O-simpleDrumMachine belongs to the simple family (O-simpleBeatmaker, O-simpleSampler, O-simpleFM, …). It covers the other half of beatmaking. **O-simpleBeatmaker** synthesizes its drums and sequences them internally. This plugin has **no internal sequencer and no synthesis at play time**: it holds sounds and the DAW plays them. Students build the pattern in the piano roll or drum editor. That reinforces the MUSC319 point that *MIDI is control data*: a note-on is just a trigger that tells pad N to fire.

The instrument is mainly for the student's **own samples**. They drag a WAV onto a pad (a recording, a chopped break, a found sound) and play it. A synthesized factory kit is loaded at start-up so the plugin makes sound immediately. After that, the student is expected to replace it.

The teaching centers on **sample trimming and drum shaping as visible operations**:
- **Start position** is a draggable marker on the selected pad's waveform. Students see the transient and watch what happens when they cut into it, trim off silence, or start a snare mid-body. The same gesture works for chopping one hit out of a longer loop.
- **Attack/Decay** draws an amp-envelope overlay on the waveform, so tightening a boomy kick or softening a clicky hat can be seen as well as heard.
- **Tune, filter, pan, reverse and velocity sensitivity** are each a single plain-language control with a tooltip, the classic drum-machine shaping set with nothing hidden.

The goal is the same as the rest of the family. Within five minutes, with no manual, a student loads their own sound, trims its start, shapes it, programs a pattern in the DAW, and understands why each control changed what they hear.

## Architecture

```
  MIDI in (DAW piano roll / drum editor)
     │  note 36–51 → pad 1–16 (MPC 4×4 order), velocity → level (× vel sens)
     ▼
  PAD (×16) ── sample buffer (user-loaded or factory)
     │   read from Start offset → (Reverse?) → resample by Tune
     │   → SVF filter (LP/HP, cutoff, reso)
     │   → AD amp envelope (attack, decay)
     │   → level × velocity curve → pan
     ▼
  choke groups (e.g. closed hat chokes open hat)
     ▼
  stereo mix ──► Master Level ──► out
```

- **16 pads, 4×4 grid**, mapped in MPC order to MIDI notes 36–51 (C1–D#2; pad 1 = bottom-left = 36). A pad lights when its note arrives, so the student can see MIDI triggering it.
- **Sample loading:** drag-and-drop onto a pad, or a load button (file chooser) on the selected pad. Supports WAV/AIFF/FLAC (plus whatever JUCE's basic formats cover). Samples are resampled to the host rate at load time, on a background thread, never on the audio thread.
- **Selected-pad editor:** a large waveform with a draggable **Start** marker and the AD envelope overlay. All shaping knobs live in this editor and act on the selected pad.
- **Factory kit:** 16 one-shots rendered offline from O-simpleBeatmaker-style 808/909 synthesis (kick, snare, clap, closed/open hat, toms, rim, cowbell, cymbal, …) and embedded as binary data. No third-party licensing.
- **Playback:** one-shot. A note-off is ignored and the sound plays until decay or the end of the sample. Retriggering a pad gives a short fade on the outgoing voice (or a small per-pad voice pool; Stage 0 decides), so there are no clicks.

## Parameters

*16 pads × the per-pad set below (~12 params × 16 ≈ 192 automatable params) plus master. Ranges are starting proposals for Stage 0 to confirm.*

### Per pad (×16)

| Parameter | Range | Default | Description |
|-----------|-------|---------|-------------|
| Start | 0–100% of sample length | 0% | Where playback begins. Draggable marker on the waveform. Cut into the transient, skip silence, or chop a hit from a loop. |
| Tune | −24 to +24 semitones | 0 | Pitch by resampling. Also changes length, the classic sampler behavior. |
| Level | −inf to +6 dB | 0 dB | Pad gain. |
| Pan | L100–R100 | C | Stereo position. |
| Attack | 0–100 ms | 0 ms | Amp-envelope fade-in. Softens a clicky transient. |
| Decay | 10 ms–5 s (+ "Full" = no truncation) | Full | Amp-envelope fade-out length. Tightens a boomy kick or cuts a long tail. |
| Filter Type | Off / LP / HP | Off | One state-variable filter per pad. |
| Cutoff | 20 Hz–20 kHz (log) | 20 kHz (LP) / 20 Hz (HP) | Filter cutoff. |
| Resonance | 0–100% | 0% | Filter emphasis at cutoff. |
| Reverse | on/off | off | Plays the sample backwards. Start is still measured from the displayed start. |
| Velocity Sensitivity | 0–100% | 75% | How much MIDI velocity changes level (0% = every hit is full level). |
| Choke Group | Off / 1–4 | Off (factory hats share group 1) | A pad cuts off any other pad in the same group, e.g. closed hat chokes open hat. |

### Master

| Parameter | Range | Default | Description |
|-----------|-------|---------|-------------|
| Master Level | −inf to +6 dB | 0 dB | Output gain. |

*Non-parameter state:* per-pad sample (file path + embedded fallback / factory ID), pad name, and the selected pad. All are saved in plugin state.

## UI Concept

*Synced from finalized mockup v1 (`.planning/mockups/v1-ui.yaml`, 2026-11-19). The mockup is the source of truth for UI.*

**Window:** 1060×640, fixed size. Ouaricon Naturalist aesthetic in the simple-family style: paper ground, EB Garamond, seed cross-section knobs and hover help on every control. No botanical image, following the family convention.
**Layout:** MPC-style. 4×4 pad grid on the left (pad 1 = bottom-left = note 36, top-right = pad 16 = note 51). Selected-pad editor on the right: a header with "Pad N · Note M · name", a drop hint and Load…, then a waveform well, then the control rack.
**Header:** title, a MIDI-in readout (last note and velocity), the Master Level knob and the family settings gear (language, hover help).
**Pads:** note number + note name, a mini waveform (trimmed head dimmed, gold start tick), the sample name and a choke-group chip. States: selected (sage border/halo), missing sample (dashed, hatched, amber MISSING badge), loading (sweep), truncated (amber length-cap badge) and drag-over drop target. Note-on flash: an ink fill with opacity 0.10 + 0.55·vel/127 that fades over 150 ms.
**Waveform:** dark ink well. The full file is a faint fill; the audible region (after Start and the envelope) is a bright fill; the trimmed head is hatched. A gold draggable Start marker carries a "START n%" tab. The AD envelope is drawn as a mirrored green outline with A/D handles ("Full" is flat to the end of the sample). Time is in sample time, so Tune visibly stretches the envelope. Reverse mirrors the waveform. A playhead runs while the selected pad sounds.
**Control rack (signal-flow order):** i. Sample (Start, Tune, Reverse) → ii. Filter (Off/LP/HP segmented, Cutoff, Reso, with a plain-language caption) → iii. Amp (Attack, Decay, Level, Pan, Vel Sens) → iv. Choke (Off/1–4; the caption lists the pads that share the group).
**Factory kit layout:** strict GM 36–51 (per ARCHITECTURE.md). Cowbell is dropped because it is GM note 56. Hats sit on pads 7/9/11 (notes 42/44/46) in choke group 1.

## Use Cases

- A3 / MUSC319: load your own recorded or found sounds as a kit and program a groove in the DAW piano roll.
- Chopping: load a break or a longer recording on several pads with a different Start on each to pull out separate hits.
- Teaching trimming and envelopes: show the transient being cut and the decay tightening a sound, live on the waveform.
- A quick sketch kit from the factory sounds before swapping in your own.

## Inspirations

- Akai MPC 4×4 pad workflow (pad → note mapping)
- Ableton Drum Rack / Simpler one-shot mode (start trim, AD envelope)
- Elektron Digitakt sample-start and per-sample shaping
- Siblings: O-simpleBeatmaker (synth voices; source of the factory kit), O-simpleSampler (shared sample-loading patterns)

## Technical Notes

- Reuse O-simpleSampler's file loading, drag-drop, and state-save patterns where possible (check for a shared module first).
- Load and resample samples off the audio thread. Swap the buffer into a pad atomically (no locks or allocation in processBlock).
- Choose a resampling interpolator with Tune in mind (at least cubic/Hermite; Stage 0 decides).
- Per-pad SVF: use TPT SVF and avoid parking a biquad near Nyquist (see memory pattern: biquad family switch click).
- Retrigger/choke fades must be click-free (~2–5 ms).
- State must survive a missing user file: show a "missing sample" pad state and do not crash. Stage 0 decides whether to embed sample data in plugin state. This is a size vs. portability tradeoff, and class projects move between machines.
- 192 automatable params: pluginval strictness 10 and preset load cost need checking.
- Multi-out (separate outputs per pad) is out of scope for v1.0 (stereo only).

## Next Steps

- [ ] Create UI mockup (`/start O-simpleDrumMachine` → option 3)
- [ ] Start planning (`/plan O-simpleDrumMachine`)
