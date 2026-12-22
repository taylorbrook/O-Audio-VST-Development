---
plugin: O-Reed
stage: 4
phase: verify
status: complete
gsd_phase: verified
last_updated: 2026-12-22
version: 1.8.1
complexity_score: 5.0
staged_implementation: true
orchestration_mode: true
next_action: dorico_microtonal_smoke_test
next_stage: 4
next_phase: complete
stage_4_executed: true
stage_4_verified: true
stage_4_complete: true
phase_3_4_verified: true
phase_3_5_verified: true
stage_2_complete: true
stage_3_complete: true
contract_checksums:
  brief: sha256:b7680fa2446d8bb7492435f4543b967ea6fdb63c7a450d58c24d48223b13d13b
  parameter_spec: sha256:6c6214ed0863f7b3b014c7d420f5824326289f5a4f18204c598f7f4b35c8c45f
  architecture: sha256:dbb6256bfc67595a836ede2f8db9cb11bc8083b78d566d0332948d724428e05a
  roadmap: sha256:77d8255cf4edf4ffbfd0d334ed1902d9bd1c0ee7a3b659f1f70a421797a2631f
---

# O-Reed Status

## Current Position

Stage: 3 of 4 (GUI) -- Phase 4.1 COMPLETE
Status: WebView UI integrated, 35 parameters bound, build verified
Progress: [####################] 100%

## Completed So Far

- **Stage 0:** Research & Planning complete
  - Plugin type defined: Synth (Physical Modeling Reed Wind Instrument)
  - Professional examples researched: 5 (SWAM, Respiro, Chromaphone, GeoShred/Naada, Steampipe)
  - JUCE modules identified: juce_audio_processors, juce_audio_basics, juce_dsp, juce_gui_extra, juce_gui_basics + modules/tuning/scala-tuning-engine
  - DSP feasibility verified: All components implementable with JUCE 8 + custom DSP
  - Parameter ranges researched: 35 parameters across 8 categories
  - Complexity score: 5.0 (raw 16.4, capped)
  - Strategy: Phase-based implementation (5 DSP phases + 3 GUI phases)
  - ARCHITECTURE.md documented (16 core components)
  - ROADMAP.md documented (8 implementation phases)

- **Stage 1:** Foundation execute complete
  - CMakeLists.txt with WebView2, tuning module, licensing conditional
  - PluginProcessor with all 35 APVTS parameters, MPESynthesiser (16 voices), TuningEngine
  - ReedWindVoice (MPESynthesiserVoice) with silent stubs, 35 cached parameter pointers
  - PluginEditor with 35 relays (28 slider + 6 combobox + 1 toggle), WebView, 35 attachments
  - Placeholder WebView HTML with JUCE bridge JS
  - VST3 + AU build successful (zero errors)

- **Stage 2 Phase 3.1:** Core DSP Engine implemented
  - ReedModel: mass-spring-damper ODE, symplectic Euler, Bernoulli flow (Psi=0), static reed fallback
  - BoreWaveguide: Strategy C conical, 2x Thiran delay lines, bell allpass, viscothermal loss, scale smoothing
  - BreathEnvelope: attack/sustain/release, velocity-scaled chiff overshoot
  - ReedWindVoice: full integration, 11 active parameters, MPE expression, energy-based voice cleanup
  - PluginProcessor: voice prepare() wiring
  - 3 DSP classes (header-only), ReedWindVoice + PluginProcessor modified

## Next Steps

1. ~~Stage 1: Foundation~~ -- VERIFIED (2026-04-05)
2. ~~Stage 2 Phase 3.1: Core Engine~~ -- VERIFIED (2026-04-05), zero errors, auval PASS, installed
3. ~~Stage 2 Phase 3.2: Guillemain Psi + Breath Noise + Mouthpiece Chamber~~ -- VERIFIED (2026-04-05), zero errors, auval PASS
4. ~~Stage 2 Phase 3.3: Tone Holes + Expression + Legato~~ -- VERIFIED (2026-04-05), zero errors, auval PASS, pluginval L5 PASS
5. ~~Stage 2 Phase 3.4: Impossible Physics + Dual Bore~~ -- VERIFIED (2026-04-05), zero errors, auval PASS, pluginval L5 PASS
6. ~~Stage 2 Phase 3.5: Oversampling + Tuning + MPE + Optimization~~ -- VERIFIED (2026-04-05), zero errors, auval PASS, pluginval L10 PASS
7. **Stage 2 COMPLETE** -- All 5 DSP phases verified, 33/35 params active
8. **Stage 3 Phase 4.1:** WebView UI integrated -- 28 slider knobs, 6 comboboxes, 1 toggle, XY pad, 3-tab layout, collapsible sections, tuning panel, build verified (2026-04-06)

## v1.1.0 -- Phase 24 propagation (2026-04-26)

VST3 Note Expression microtonal support adopted via the shared `modules/tuning/note-expression` module. **First MPE consumer of the shared module.** Composition strategy: NE delta applied INSIDE the existing `getBaseFrequencyFromTuning(midiNote)` helper at `Source/ReedWindVoice.cpp:121-138`, so all three call sites (noteStarted legato @ line 141, noteStarted normal @ line 202, notePitchbendChanged @ line 374) inherit the tuning delta with a single insertion. `exchange(0.0)` consume semantics correct for one-NE-per-noteOn delivery — first call consumes the slot, subsequent calls return base unchanged (NE applies once per noteStarted; MPE pitch-bend updates compose multiplicatively on top). PLUGIN_VERSION line added explicitly to `CMakeLists.txt` (was missing — same pattern as O-Wind v1.16.0). Tri-format build clean; freshly installed; AU validates via `verify-au-link.sh`. Version bump 1.0.12 → 1.1.0 (MINOR).

## v1.8.0 -- review findings O-Reed-1 to O-Reed-7 (2026-12-22)

All factory presets speak from MIDI 36 to 84. Loop voicing constants are in `Source/DSP/BoreWaveguide.h` ("Loop voicing") and `ReedModel.h`; voice allocation is in `Source/ReedSynthesiser.h`. `O-Reed-behaviour-gate` covers it (`tests/render-harness/behaviour_gate.cpp`, also `--table`, `--wav`, `--onset`, `--alias`, `--cpu`). Supersedes the Phase 24 note above: the Note Expression offset is latched per key at note-on. Open: listening pass, slow onsets of low notes, O-Reed-8 (tuning flat towards the top).

## v1.8.1 -- factory presets refreshed on update, no allocation on note-on (2026-12-22)

`initializeFactoryPresets()` leaves the once-per-version decision to the preset manager, so bump the version when a factory preset changes. Held notes live in `Source/RtMPEInstrument.h` (legacy mode only; its base note list is always empty, use `getNumRtNotes()` / `getRtNote()`). Sound identical to 1.8.0 (`O-Reed-behaviour-gate --hash`).

## Files Created
- plugins/O-Reed/.planning/research/ARCHITECTURE.md
- plugins/O-Reed/.planning/ROADMAP.md
- plugins/O-Reed/.planning/stages/0-ideation/CONTEXT.md
- plugins/O-Reed/.planning/stages/1-foundation/CONTEXT.md
- plugins/O-Reed/.planning/stages/1-foundation/RESEARCH.md
- plugins/O-Reed/.planning/stages/1-foundation/PLAN.md
- plugins/O-Reed/.planning/stages/1-foundation/SUMMARY.md
- plugins/O-Reed/CMakeLists.txt
- plugins/O-Reed/Source/PluginProcessor.h
- plugins/O-Reed/Source/PluginProcessor.cpp
- plugins/O-Reed/Source/PluginEditor.h
- plugins/O-Reed/Source/PluginEditor.cpp
- plugins/O-Reed/Source/ReedWindVoice.h
- plugins/O-Reed/Source/ReedWindVoice.cpp
- plugins/O-Reed/Source/DSP/ReedModel.h
- plugins/O-Reed/Source/DSP/BoreWaveguide.h
- plugins/O-Reed/Source/DSP/BreathEnvelope.h
- plugins/O-Reed/Resources/ui/index.html
- plugins/O-Reed/Resources/ui/js/juce/index.js
- plugins/O-Reed/Resources/ui/js/juce/check_native_interop.js
- plugins/O-Reed/.planning/STATUS.md
