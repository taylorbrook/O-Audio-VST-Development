---
plugin: O-simpleDrumMachine
stage: 0
status: complete
last_updated: 2026-11-19
latest_mockup_version: 1
mockup_finalized: true
finalized_version: 1
brief_updated_from_mockup: true
mockup_version_synced: 1
brief_update_timestamp: "2026-11-19T15:11:43Z"
complexity_score: 5.0
staged_implementation: true
orchestration_mode: true
next_action: create_ui_mockup_then_invoke_foundation_shell_agent
next_stage: 1
ready_for_implementation: true
parameter_spec_final: false
contract_checksums:
  brief: sha256:c882890f2a7520689fc6dde9a52d5a28e9cab2a8ee33d57a51524daceb5a010c
  parameter_spec: sha256:a755f0234fac4d4c94462b5dc5c49bda5d15263dbfe852b8fa4a86a442eb4457
  architecture: sha256:07f920d802f027ae38479fa99b782e84b30d25ffa863dbd307eed111974d60ee
  roadmap: sha256:214ca1b02ab1dcab63c0dc2dfbd4c10281ab9dbcea08188d77abd19118401429
---

# O-simpleDrumMachine Status

## Current Position

Stage: 0 of 4 (Ideation / Research & Planning) — complete
Status: Research & Planning complete. **A full `parameter-spec.md` from a UI mockup is still required before Stage 1** (only `parameter-spec-draft.md` exists; parameter_spec checksum above is the draft).
Progress: [##..................] 10%

## Completed So Far

**Ideation:** ✓ Complete (BRIEF.md, REQUIREMENTS.md — 24 reqs, parameter-spec-draft.md — 193 params)

- **Stage 0:** Research & Planning complete - ARCHITECTURE.md and ROADMAP.md documented (Complexity 5.0)
  - Plugin type: Synth (pedagogical 16-pad one-shot drum sampler), aumu, stereo out, MIDI 36–51
  - References: Akai MPC (mono/mute groups/one-shot), Ableton Drum Rack + Simpler 1-Shot, Elektron Digitakt, TR-808/909 hats/cymbal
  - JUCE modules: audio_basics/devices/formats/plugin_client/processors/utils, core, data_structures, dsp, events, graphics, gui_basics, gui_extra
  - Shared modules: webview-drop-streaming 1.0.0, webview-relay-manager 1.0.0, eb-garamond 1.0.0 (preset-manager not used in v1.0)
  - Strategy: phased (Stage 2 ×3, Stage 3 ×3)

## Next Steps

1. **UI mockup** (v1 in iteration: `.planning/mockups/v1-ui.yaml` + `v1-ui-test.html`, 1060x640) for O-simpleDrumMachine → finalize `parameter-spec.md`, adopting the ARCHITECTURE "Contract flags" (cutoff default 1 kHz, Decay Full = top of range, pads 7/9/11 choke = 1, mirrored waveform on Reverse, reword FUNC-06, cowbell dropped)
2. Stage 1: Foundation (CMake, 193 grouped params, binary-ValueTree state, pluginval L10)
3. Stage 2.1 → 2.3 DSP, Stage 3.1 → 3.3 GUI, Stage 4 polish

## Context to Preserve

- Architecture: `plugins/O-simpleDrumMachine/.planning/research/ARCHITECTURE.md`
- Roadmap: `plugins/O-simpleDrumMachine/.planning/ROADMAP.md`
- Stage 0 context: `plugins/O-simpleDrumMachine/.planning/stages/0-ideation/CONTEXT.md`
- Complexity 5.0 (raw 14.0), staged implementation
- Key decisions:
  - D1 embed user samples (dedupe hash, FLAC/WAV, 12 s cap, binary ValueTree)
  - D2 mono-retrigger 3 ms fade (3-slot ring per pad, no juce::Synthesiser)
  - D3 octave mip + 16-tap polyphase sinc, Tune 0 bit-exact
  - D4 Decay Full = top of range; Filter Off = neutral, cutoff default 1 kHz
  - D5 factory kit offline-rendered from Beatmaker DrumVoiceEngine, GM 36–51, ≤ 1.5 MB FLAC
  - D6 193 params: master first, 16 groups, versionHint 1, no param listeners
- Highest risk: sample lifetime across blocks (voiceRefs + generation/entry-counter reaper; fallback fade-on-swap + per-pad ack)

## Files Created

- plugins/O-simpleDrumMachine/.planning/research/ARCHITECTURE.md
- plugins/O-simpleDrumMachine/.planning/ROADMAP.md
- plugins/O-simpleDrumMachine/.planning/stages/0-ideation/CONTEXT.md
