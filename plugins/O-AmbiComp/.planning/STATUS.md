---
plugin: O-AmbiComp
stage: 1
phase: execute
status: stage_1_execute_complete_host_checks_pending
last_updated: 2026-12-08
complexity_score: 5.0
staged_implementation: true
orchestration_mode: true
next_action: plugin_verify_1_foundation
next_stage: 1
ready_for_implementation: true
contract_checksums:
  brief: sha256:3934ae5557bd79b7a66e8e73081c517b6e505584a66210dc3dfa2ec08e1e5f48
  parameter_spec: sha256:b20782cd8f6705b03e48c533f245048f58dc41b54b56774e17f21ee00f16da89
  requirements: sha256:0d335ccfa81e7ccd74634dfd897eee832b01b9259c18b0c670d587b59da3e242
  architecture: sha256:af999843043bad094b6c3ac06e66443e729296807fb440224101798240e02a4d
  roadmap: sha256:612188a03571a0718781308e4bcabfd6fea99ede065180c303686575ebab782e
---

# O-AmbiComp Status

## Current Position

Stage: 0 of 4 (Ideation / Research & Planning) — complete
Status: Research & Planning complete, ready for implementation
Progress: [##..................] 10%

## Completed So Far

**Ideation:** ✓ Complete
- Core concept defined
- Parameters specified (19, draft spec written from the brief)
- Use cases identified
- Requirements extracted with acceptance criteria

**Stage 0:** ✓ Complete
- Plugin type defined: ambisonic insert effect (compressor + true-peak limiter), AmbiX orders 1–7, in == out
- Professional examples referenced: 4 (IEM OmniCompressor / DirectionalCompressor, Blue Ripple O3A Compressor and Brickwall, Noise Makers Ambi Limiter HD, O-Comp) — from the existing deep-dive, not re-researched
- JUCE modules identified: juce_audio_processors, juce_audio_basics, juce_dsp (StateVariableTPTFilter), juce_gui_extra (WebView, Stage 3)
- DSP feasibility verified: Stage 0 numerics (rotation recursion to order 7, limiter bounds, interpolator, gain-law alignment)
- Parameter ranges fixed: ARCHITECTURE.md → Parameter Mapping (19 parameters)
- Complexity score: 5.0 (capped; raw 10.0)
- Strategy: Staged implementation (`ambi-core` first)
- ROADMAP documented
- **Stage 0:** Research & Planning complete - ARCHITECTURE.md and ROADMAP.md documented (Complexity 5.0)

## Phase Progress

### Stage 1: Foundation
| Phase | Status | Date | Skipped |
|-------|--------|------|---------|
| discuss | ✓ | 2026-12-08 | |
| research | ✓ | 2026-12-08 | |
| plan | ✓ | 2026-12-08 | |
| execute | ✓ | 2026-12-08 | |
| verify | → | | |

## Next Steps

1. **Host checks 2–6 (user, before or during verify):** Logic Quad track (2, 3) and Reaper at 4…64 channels (4, 5, 6). Procedure and tick list in `stages/1-foundation/SUMMARY.md` → Host checklist; ping files in `~/Desktop/O-AmbiComp-ping/`. Installed build: `O-AmbiComp-dev` 0.1.0 (VST3 + AU)
2. `/plugin-verify O-AmbiComp 1-foundation`
3. UI mockup (`/start O-AmbiComp` → option 3) before Stage 3; it produces the final `parameter-spec.md`

**Stage 1 execute (2026-12-08):** commit A `5af29f0c` = `ambi-core` v1.0.0 (AC-1…AC-8 pass, 8 controls fail; AC-4 at 6.0e-7 of 1e-6). Commit B = plugin shell 0.1.0 (harness 85/85, fault controls F2 / F4 fail as required, auval `[4,4] [9,9] [16,16]`, pluginval 10 VST3 + AU). Gate 0→1 bypassed with `--force` (structural; logged)

## Context to Preserve

**Key Decisions (user, 2026-12-08):**
- Plugin type: ambisonic insert effect, compressor + true-peak limiter
- Max order 7 (64 channels); Logic is first-order only (Quad track)
- Directional compression deferred to v1.1
- Name O-AmbiComp; suite prefix O-Ambi*
- New shared module `ambi-core` is built FIRST and kept minimal (weights + field-energy detector, rotation matrices orders 1–7, bus-layout helper, rotation test harness); t-design builders, lock-free matrix handoff and covariance analyser are added by later plugins
- O-simpleAmbisonics is a reference/oracle only — do not modify it

**Stage 0 decisions (2026-12-08, recommendations of the research-planning agent):**
- `detector_order`: 8-entry choice, Auto (track order) at index 0 and default; numeric entries clamp
- `lookahead`: fixed reported latency `Lmax = ceil(5 ms · fs)`; the knob does not change latency
- Rotation orders 1–7: Ivanic–Ruedenberg in double, generalised from `ShRotator.h`; 679-element layout; three independent validations
- True-peak detector: custom 4-phase polyphase interpolator per channel, detector only, D = 12, zero latency contribution; no `juce::dsp::Oversampling`
- Mix/bypass: one shared delay line + one scalar gain; bit-exact null; no `DryWetMixer`
- Default bus `ambisonic(3)`, formats VST3 + AU (no Standalone); seven host checks in Stage 1
- Limiter detector: per-order norm `max_n √P_n` (confirmed by the user 2026-12-08; √e alone bounds basic beams only)
- Gain law ported from O-Comp; `compressor-unit` is reference only, not linked

**Architecture files:**
- plugins/O-AmbiComp/.planning/research/ARCHITECTURE.md (contract; includes the `ambi-core` v1 spec and the verification gates)
- plugins/O-AmbiComp/.planning/ROADMAP.md (complexity 5.0, phased)
- plugins/O-AmbiComp/.planning/stages/0-ideation/CONTEXT.md
- plugins/O-AmbiComp/.planning/stages/1-foundation/CONTEXT.md
- plugins/O-AmbiComp/.planning/stages/1-foundation/RESEARCH.md
- plugins/O-AmbiComp/.planning/stages/1-foundation/PLAN.md
- plugins/O-AmbiComp/.planning/stages/1-foundation/SUMMARY.md

**Research (do not redo):** `research/ambisonics-processing-effects-deep-dive.md` (+ `research/ambisonics-processing-numerics/`); Stage 0 numerics in `plugins/O-AmbiComp/.planning/research/stage0-numerics/`

## Files Created
- plugins/O-AmbiComp/.planning/BRIEF.md
- plugins/O-AmbiComp/.planning/REQUIREMENTS.md
- plugins/O-AmbiComp/.planning/parameter-spec-draft.md
- plugins/O-AmbiComp/.planning/research/ARCHITECTURE.md
- plugins/O-AmbiComp/.planning/research/stage0-numerics/stage0_checks.py
- plugins/O-AmbiComp/.planning/research/stage0-numerics/output.txt
- plugins/O-AmbiComp/.planning/ROADMAP.md
- plugins/O-AmbiComp/.planning/stages/0-ideation/CONTEXT.md
- plugins/O-AmbiComp/.planning/stages/1-foundation/CONTEXT.md
- plugins/O-AmbiComp/.planning/stages/1-foundation/RESEARCH.md
- plugins/O-AmbiComp/.planning/stages/1-foundation/PLAN.md
