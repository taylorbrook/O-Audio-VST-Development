# Stage 1: Foundation - Context

## Discussion Summary

**Date:** 2026-12-08
**Participants:** User, Claude
**Mode:** manual (interactive, 4 questions)

Stage 1 has two phases (ROADMAP.md → Stage 1): Phase 1.1 builds, tests and registers the shared module `ambi-core` v1.0.0; Phase 1.2 builds the plugin shell (4…64-channel insert, 19 parameters, final latency, bit-exact pass-through) and runs the seven host checks.

## Requirements Confirmed

- **DSP-07** (moved forward from stage-2): `ambi-core` v1.0.0 exists, passes AC-1…AC-8 with every negative control failing, and is registered with `used_by: O-AmbiComp`.
- **FUNC-01, COMPAT-01, COMPAT-02:** VST3 + AU (no Standalone), in == out at 4/9/16/25/36/49/64 channels, pluginval strictness 10 on both formats.
- **Latency contract from day one:** `setLatencySamples(Lmax)`, `Lmax = ceil(5 ms · fs)` (240 at 48 kHz), set once in `prepareToPlay()`; pass-through and `processBlockBypassed` run the same delay and null bit-exactly (G-NULL, G-SKEW).
- **Parameters:** the 19 parameters exactly as ARCHITECTURE.md → Parameter Mapping. Skew factors only, `ParameterID` version hint 1, `detector_order` = Auto / 1…7 with Auto at index 0 and default, `getBypassParameter()` returns `bypass`.
- **Gates live at the end of Stage 1:** G-BUS, G-SKEW, G-NULL on the pass-through, at orders 1, 3, 5, 7 and block sizes 32 / 512 / 4096 / variable.
- **Host checklist items 1–7** recorded (ROADMAP.md → Phase 1.2 → Test Criteria); fallback default order 1 or 7 if item 2 or 4 fails.

## Constraints Identified

- Nothing under `plugins/O-simpleAmbisonics/` is edited; `ShRotator.h` is a read-only oracle for the module tests.
- `modules/registry.yaml` carries uncommitted edits from another session: re-read immediately before editing, path-scope the commit, never `git add -A`.
- Shared checkout on `main`: `git branch --show-current` and `git status --short` immediately before every commit.
- A comment-only `PluginEditor.cpp` fails repo check-i18n rule 8 at Stage 1: the resource map goes in now.
- `juce_generate_juce_header()` after `target_link_libraries()`; WebView2 static linking flags as listed in the roadmap.
- `scripts/build-and-install.sh` is unverified for a plugin without a Standalone target.
- No `parameter-spec.md` exists yet; the workflow precondition that requires it is waived for Stages 1–2 by user decision (below). It is produced at mockup finalisation, before Stage 3, and may not add parameters.

## Approach Decisions

| Decision | Choice | Rationale |
|----------|--------|-----------|
| Module category for `ambi-core` | New `spatial` category (`modules/spatial/ambi-core/`); add to `MODULE_CATEGORIES` in `modules/cmake/OuariconModules.cmake` and `categories` in `modules/registry.yaml` | User, 2026-12-08. Home for later O-Ambi* modules |
| Parameter contract for Stage 1 | ARCHITECTURE.md → Parameter Mapping (19 parameters) | User, 2026-12-08. The draft spec is superseded on the five points listed under "Changes against parameter-spec-draft.md" |
| Reported latency | Fixed `Lmax = ceil(5 ms · fs)`; the `lookahead` knob never changes it | User, 2026-12-08. FUNC-03 acceptance criterion reworded in REQUIREMENTS.md |
| Limiter detector (Phase 2.3) | Per-order norm `max_n √P_n` | User, 2026-12-08. Confirms Architecture Decision 4a; replaces the brief's "√e plus per-channel sample-peak guard". Not Stage 1 work |
| Default bus | `ambisonic(3)`, `kDefaultOrder = 3` | Stage 0 decision 6, unchanged |

All three items in ARCHITECTURE.md → Notes → Conflicts that needed the user (1, 3, and the module category) are now closed.

## Open Questions

For the research phase:

- Host bus negotiation (ARCHITECTURE.md → Implementation Risks, items 1–7): what `isBusesLayoutSupported` must accept so the AU channel-info set advertises all seven counts and Logic offers the AU on a Quad track. O-Octagon is the in-repo precedent.
- Whether `scripts/build-and-install.sh` and `resolve-target.sh` handle a plugin with no Standalone target.
- Test-app pattern for a header-only module under a new category (grain-engine is the precedent; confirm `OUARICON_BUILD_TESTS` wiring reaches `modules/spatial/`).
- `gen_rotation_goldens.py` → `RotationGoldens.h`: golden size and precision format for orders 1–7 (679 elements per rotation).

## Next Phase

Ready for: research phase
