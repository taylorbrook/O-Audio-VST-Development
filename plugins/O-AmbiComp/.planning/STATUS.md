---
plugin: O-AmbiComp
stage: ideation
status: creative_brief_complete
last_updated: 2026-12-08
---

# Resume Point

## Current State: Creative Brief Complete

Creative brief, requirements and draft parameters are finalized for O-AmbiComp. Ready for Stage 0 planning (`/plan O-AmbiComp`) or a UI mockup.

## Completed So Far

**Ideation:** ✓ Complete
- Core concept defined
- Parameters specified (19, draft spec written from the brief)
- Use cases identified
- Requirements extracted with acceptance criteria

## Next Steps

1. `/plan O-AmbiComp` — Stage 0 architecture and roadmap (includes the `ambi-core` module)
2. Create UI mockup (`/start O-AmbiComp` → option 3)

## Context to Preserve

**Key Decisions (user, 2026-12-08):**
- Plugin type: ambisonic insert effect, compressor + true-peak limiter
- Max order 7 (64 channels); Logic is first-order only (Quad track)
- Directional compression deferred to v1.1
- Name O-AmbiComp; suite prefix O-Ambi*
- New shared module `ambi-core` is built FIRST and kept minimal (weights + field-energy detector, rotation matrices orders 1–7, bus-layout helper, rotation test harness); t-design builders, lock-free matrix handoff and covariance analyser are added by later plugins
- O-simpleAmbisonics is a reference/oracle only — do not modify it

**Research (do not redo):** `research/ambisonics-processing-effects-deep-dive.md` (+ `research/ambisonics-processing-numerics/`)

**Files Created:**
- plugins/O-AmbiComp/.planning/BRIEF.md
- plugins/O-AmbiComp/.planning/REQUIREMENTS.md
- plugins/O-AmbiComp/.planning/parameter-spec-draft.md
