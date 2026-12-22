---
phase: quick-261222-bhk
plan: 01
type: review
files_modified: [".planning/quick/261222-bhk-*/**", ".planning/STATE.md"]
---
# Repo-wide DSP quality review (read-only)

<objective>
Review every plugin in `plugins/` plus the shared DSP modules for DSP quality. Output is a ranked, evidence-backed report. No plugin or module source is changed; fixes go through `/improve` afterwards.
</objective>

## Task 1: parallel family review
Ten reviewers, one per family, follow `REVIEW-BRIEF.md` and each write `findings/<batch>.md`.

| Batch | Scope |
|---|---|
| A-dynamics | O-Comp, O-MultiBandCompressor, O-Gain, O-AmbiComp; modules compressor-unit, vu-meter |
| B-eq-spectral | O-AnalogEQ, O-ParametricEQ, O-SpectralShaper, O-Freeze, O-Texture; module analog-eq-unit |
| C-colour-mod | O-AnalogSaturation, O-Emulator, O-Bitrot, O-Tremolo, O-Chorus, O-FreqPulse, O-Detune |
| D-time | O-DigiDelay, O-ReverseDelay, O-Tapestop, O-Polystutter, O-simpleReverb; module reverb-unit |
| E-granular | O-GrainScatter, O-Granulator, O-GranulatorInstrument, O-simpleGrain, O-TextureForge; module grain-engine |
| F-spatial | O-Octagon, O-Orbit, O-simpleAmbisonics; module ambi-core |
| G-strings | O-Bowed, O-Contrabass, O-Lyrica, O-simplePhysicalModelSynth; module bow-friction |
| H-winds-idiophones | O-Bassoon, O-Reed, O-Wind, O-Bells, O-Marimba |
| I-wavetable-voice | O-Prism, O-Strata, O-IntonationPad, O-simpleWavetable, O-Formant; tuning modules |
| J-synths-samplers | O-simpleAdditive, O-simpleFM, O-simpleSubtractive, O-simpleSampler, O-simpleBeatmaker, O-simpleDrumMachine, O-MicrotonalSampler, O-Bass |

verify: every directory in `plugins/` appears in exactly one batch and has a section in a findings file.

## Task 2: check and merge
Re-check every High finding against source, correct or drop what does not hold, find cross-plugin patterns, write `261222-bhk-REVIEW.md` and SUMMARY.

done: ranked report with coverage table; `git status -- plugins modules` unchanged by this task.
