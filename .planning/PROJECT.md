# Plugin Freedom System Overhaul

## What This Is

A comprehensive overhaul of Ouaricon Audio's JUCE plugin development system — the agents, workflows, skills, state tracking, and module system that enable collaborative creation of professional audio plugins. This is a meta-project about improving the tooling, not building a specific plugin.

## Core Value

Reliable collaborative workflow that produces professional-quality plugins — where the user guides key decisions and agents execute quality work that doesn't require constant rework.

## Current State

**Latest shipped:** v1.6 Research Corpus Refresh (2026-11-25)
**In flight:** none. Next milestone not yet defined.

**System overview:**
- 33 phases completed across 7 milestones
- 200 plans executed
- 193 requirements satisfied
- Research corpus: 124 docs in `research/`, 130 docs in the resource index (as of 2026-11-25), every doc carrying a required `status` field; generated coverage audit covers 49/49 plugins
- Research tooling repaired: discovery and injection deliver research to stage agents again (broken ~2026-03 → 2026-11-17); one-command corpus check (`check-research-corpus.sh`)
- 8 cohort pitched plugins (O-Lyrica, O-Bells, O-Prism, O-Wind, O-IntonationPad, O-Reed, O-Bowed, O-Formant) ship with VST3 Note Expression microtonal Dorico playback via the shared `note-expression` module
- Canonical `Ouaricon-VST3-NoteExpression.doricolib` bundled in PKG (macOS) and EXE (Windows) installers; user activates via one-time Dorico Library Manager Import
- Repository: 58MB (91% reduction from 636MB)
- 64 research documents indexed with 5-field minimum YAML frontmatter
- All agents running on Opus 4.6 with effort-level tuning
- Multi-layer context persistence (compaction snapshots, DIGEST.json, agent memory with write-back)
- Agent teams available for parallel research and review
- gsd-tools CLI handles all state operations
- 4 active quality gates: SubagentStop contract validation, research frontmatter validation (schema 1.1.0), resource index auto-regeneration, strict research lint (PostToolUse) on docs touched since baseline

**Carry-forward:**
- BL-01 Windows multi-account UAC test (`.planning/milestones/v1.5-phases/25-package-docs/25-HUMAN-UAT.md`) — retest installer on non-admin Windows account with UAC elevation via separate admin credential.
- EDGE-04 — `modules/registry.yaml` note-expression patch citation (8.0.9 → 8.0.15); skipped in Phase 33 because another session held hunks in the file.
- Plugin defects surfaced by the v1.6 hubs, routed to `/improve` (not research work): O-Wind / O-Strata oversampler block overrun; O-Detune / O-Orbit IIR coefficients assigned in `processBlock`; O-Texture sidechain leak on host bypass; stock `Synthesiser` voice-steal allocation in 10 plugins; `analog-eq-unit` per-block parameter-ID string building (O-Marimba).

## Future Milestone Candidates (v1.7+)

From v1.6 (research follow-ups, `FUT-*` in `milestones/v1.6-REQUIREMENTS.md`): dynamic-EQ doc after O-ParametricEQ 0.12.0 ships (FUT-DEQ), linear/minimum-phase EQ (FUT-LPEQ), double-reed physical modelling for O-Bassoon (FUT-DREED), full accessibility doc after a VoiceOver/Narrator probe (FUT-A11Y), per-plugin market refresh (FUT-MKT).

Carried forward from v1.5:
- **Windows VST3 microtonal pipeline** beyond the installer canary (FUT-01)
- **End-user manuals/quickstart** authoring on Ouaricon Audio sales website using DOCS-01..05 as source material (FUT-06)
- **Additional NE types** beyond `kTuningTypeID` (per-note timbre, vibrato — FUT-02)
- **MTS-ESP path** for Reaper/Bitwig/non-Dorico hosts (FUT-03)
- **Cross-block `noteId → voice` map** for hosts that emit mid-note NE (FUT-04)
- **Expanded test matrix** (quarter-flat, ¾-sharp, chords with per-note inflections — FUT-05)
- **Auto-discovery v2** revisit (Wave 0 probe deferred from Phase 25)

## Requirements

### Validated

- ✓ JUCE 8 audio framework integration — existing
- ✓ GSD hybrid workflow (discuss→research→plan→execute→verify) — existing
- ✓ WebView-based UI architecture — existing
- ✓ Module system for code reuse — v1.0 (reliable with tracking)
- ✓ 13 specialized agents with contracts — v1.0
- ✓ State tracking via STATUS.md and registry — v1.0 (reconciliation working)
- ✓ Structured handoffs with schema validation — v1.0
- ✓ Quality gates at stage boundaries — v1.0
- ✓ Generator-critic loops — v1.0
- ✓ Domain expertise encoding (DSP, UI) — v1.0
- ✓ Repository cleanup (636MB → 58MB) — v1.1
- ✓ Comprehensive .gitignore (173 patterns) — v1.1
- ✓ Backup and recovery procedures — v1.1
- ✓ Phase 0.6 Implementation Planning workflow — v1.1
- ✓ Conditional planning for Tier 2/3 improvements — v1.1
- ✓ Express mode bypass (--no-plan flag) — v1.1
- ✓ Resource discovery system (weighted scoring, 63ms) — v1.2
- ✓ Context injection pipeline (auto-inject within 4K token budget) — v1.2
- ✓ Agent usage accountability (resources_consulted field) — v1.2
- ✓ Self-maintaining manifest (auto-regeneration, 90-day staleness) — v1.2
- ✓ 27 research documents with 10-field YAML frontmatter — v1.2
- ✓ Graceful degradation (agents proceed if discovery fails) — v1.2
- ✓ Opus 4.6 platform migration (adaptive thinking, effort-level tuning) — v1.3
- ✓ Agent teams for parallel research (debate-format conflict resolution) — v1.3
- ✓ Agent teams for cross-stage review (parallel critics, unified reporting) — v1.3
- ✓ Context persistence engine (compaction snapshots, DIGEST.json, agent memory) — v1.3
- ✓ GSD deduplication (STATE.md ops via gsd-tools CLI) — v1.3
- ✓ Context compliance verification (decision-to-task cross-referencing) — v1.3
- ✓ Plan approval gates (auto-approve/gate/escalate) — v1.3
- ✓ TaskCompleted hooks (per-task validation with 7 domain validators) — v1.3
- ✓ Configurable branching strategy (none/phase/milestone) — v1.3
- ✓ Template auto-selection (minimal/standard/complex based on task complexity) — v1.3
- ✓ Auto mode for express plugin creation (--auto flag) — v1.3
- ✓ Dead code removal (10 .sh hooks, hooks.json, 3 dead agents, deprecated registry) — v1.4
- ✓ Quality gate activation (SubagentStop, frontmatter validation, resource index regen) — v1.4
- ✓ Research governance (64 docs with standardized frontmatter, 10 gap-fill deep-dives) — v1.4
- ✓ Skill consolidation (plugin-phases merged into plugin-workflow) — v1.4
- ✓ Agent memory seed patterns (4 agents populated with production experience) — v1.4
- ✓ Agent memory write-back mechanism (persistent learning via SubagentStop) — v1.4
- ✓ Infrastructure cleanup (validation cache removed, canary-test deduplicated, doc files relocated) — v1.4
- ✓ Shared `note-expression` module extracted with header-only public API — v1.5 Phase 23
- ✓ JUCE patch tooling (named .patch artefact + idempotent apply script + module.cmake marker check) — v1.5 Phase 23
- ✓ O-Lyrica refactored as reference consumer (zero plugin-local NE code; TuningEngine composition preserved) — v1.5 Phase 23
- ✓ Per-format module-source routing convention (`cpp/<format>/` → `${TARGET}_<FORMAT>`) — v1.5 Phase 23
- ✓ Reusable `scripts/verify-au-link.sh` AU verification gate — v1.5 Phase 23
- ✓ Research tooling repair: skip-and-report index generator, crash-free discovery/injection, status- and plugin-aware ranking, schema 1.1.0 single contract — v1.6 (TOOL-01..07, 09)
- ✓ Corpus contract (`research/README.md`) and one-command corpus check — v1.6 (TOOL-08, TOOL-09)
- ✓ Drift guard: rules-as-data research lint with self-tests, citation checker, staleness rule, strict at close-out, `status` required — v1.6 (LINT-01..04)
- ✓ Generated 49/49 plugin coverage audit with `--check` mode — v1.6 (LINT-05)
- ✓ Hub docs: RT-safety traps, AGPL licensing + dependencies, host/format quirks — v1.6 (HUB)
- ✓ Correction pass over every existing doc (code, facts, banners, frontmatter) in 6 ownership clusters — v1.6 (FIX, STAT)
- ✓ Gap docs: 7 promoted plugin techniques, 11 DSP techniques, 6 infrastructure docs — v1.6 (PROM, DSP, INFRA)
- ✓ Out-of-research fixes: critical-patterns pointer, 2 memory corrections, spike-skill correction — v1.6 (EDGE-01..03)

### Active

- [ ] EDGE-04 carry-over: correct `modules/registry.yaml:387` note-expression patch citation (8.0.9 → 8.0.15) in its own path-scoped commit once no other session holds hunks in the file — skipped in Phase 33
- [ ] Research follow-up docs FUT-DEQ, FUT-LPEQ, FUT-DREED, FUT-A11Y, FUT-MKT (each triggered by its plugin event)

### Shipped Milestone: v1.6 Research Corpus Refresh (2026-11-25)

Made `research/` trustworthy again: repaired the research tooling, corrected wrong code and facts, added status banners, filled the gap docs and added a drift guard. Docs and research tooling only, with no plugin source changes. Full detail in `milestones/v1.6-ROADMAP.md`.

### Deferred (v2+)

- [ ] Cross-plugin knowledge transfer (reference successful implementations)
- [ ] Decision provenance chains (trace decisions to source research docs)
- [ ] Module-research cross-referencing
- [ ] Windows installer automation (NSIS via GitHub Actions)
- [ ] Add/Remove Programs integration
- [ ] Plugin naming standardization
- [ ] CI/CD integration for plugin validation on commit
- [ ] Automatic rebuild propagation when modules update
- [ ] Automated performance benchmarking for DSP

### Out of Scope

- Building new plugins during this project — focus is on system improvement
- Changing JUCE version — staying on JUCE 8
- Abandoning GSD hybrid approach — the phase model is valuable
- Rewriting from scratch — iterative improvement of existing system
- Planning for Tier 1 fixes — adds overhead without value
- Git LFS migration — not needed after cleanup
- Agent teams for implementation stages — file conflicts with overlapping files
- 1M context for all agents — 2x cost, most agents work within 200K
- Nested agent teams — not supported by Claude Code

## Context

### Current System

The Plugin Freedom System is a JUCE 8-based audio plugin development framework with:

**Stages (5):**
- 0-ideation: Creative brief and parameter specification
- 1-foundation: CMake setup, APVTS parameters, shell plugin
- 2-dsp: Audio processing implementation
- 3-gui: WebView UI integration
- 4-polish: Testing, validation, finishing

**Phases per stage (6):**
- discuss: Gather context and clarify approach
- research: Investigate implementation patterns (parallel teams for complex plugins)
- plan: Create task breakdown (Phase 0.6 for Tier 2/3)
- execute: Run stage-specific agent (TaskCompleted hooks validate each task)
- verify: Validate goal achievement
- handoff: Stage transition with schema validation

**Agents (13 core + 3 team agents):**
- foundation-shell-agent: Stage 1 implementation
- dsp-agent: Stage 2 DSP implementation (effort: max)
- gui-agent: Stage 3 UI integration
- ui-design-agent: WebView mockup creation
- ui-finalization-agent: WebView implementation files
- research-planning-agent: Stage 0 architecture/planning (effort: max)
- validation-agent: Build and validation checks
- troubleshoot-agent: Deep research for build failures
- polish-agent: Stage 4 finishing
- critic agents: DSP/UI/Architecture quality validation
- research-lead: Orchestrates parallel research teams
- dynamic-researcher: Spawned for domain-specific parallel research
- critic-orchestrator: Manages parallel critic review with unified reporting

**Module System:**
- Reusable components: preset-manager, webview-relay-manager, tuning engines, etc.
- CMake integration via OuariconModules.cmake
- Commands: /modules (list, add, remove, create, upgrade, info)
- Semver versioning with customization detection

### Progress Summary

**v1.0 — Foundation (Phases 1-7):**
- 13 specialized agents with JSON Schema contracts
- State tracking with checkpoints and recovery
- Quality gates and structured handoffs
- Module system with semver and dependency tracking

**v1.1 — Cleanup (Phases 8-9):**
- Repository 636MB → 58MB (91% reduction)
- Planning workflow for complex improvements

**v1.2 — Intelligence (Phases 10-13):**
- Resource discovery with weighted scoring (63ms)
- Auto-injection of research context to agents (4K token budget)
- Accountability tracking across 11 agents
- Self-maintaining manifest with staleness detection

**v1.3 — System Modernization (Phases 14-17):**
- Opus 4.6 platform migration (effort-level tuning, adaptive thinking)
- Multi-layer context persistence (compaction snapshots, DIGEST.json, agent memory)
- GSD state deduplication (8 workflows migrated to gsd-tools CLI)
- Agent teams for parallel research and critic review
- Context compliance verification and TaskCompleted hooks

**v1.4 — System Hygiene & Quality Gates (Phases 18-22):**
- Dead code purge: 10 .sh hooks, hooks.json, 3 dead agents, deprecated registry, __pycache__
- 3 quality gates activated: SubagentStop, research frontmatter, resource index regen
- Research corpus standardized (64 docs, 5-field frontmatter) with 10 gap-fill deep-dives
- Skill consolidation (plugin-phases -> plugin-workflow) and agent memory seed patterns
- Agent memory write-back mechanism with deduplication and 10KB cap

**v1.5 — Microtonal Shared Module & Suite Propagation (Phases 23-25):**
- Shared `note-expression` module extracted from O-Lyrica, propagated to 7 cohort plugins
- Canonical Dorico `.doricolib` bundled in PKG + EXE installers

**v1.6 — Research Corpus Refresh (Phases 26-33):**
- Research tooling repaired (index generator, discovery, injection, schema 1.1.0, corpus check)
- Every existing doc corrected; 3 hubs and 24 gap docs written
- Drift guard: strict research lint, required `status`, generated 49/49 coverage audit

### Remaining Concerns

**Deployment:**
- Windows installer automation not yet implemented
- Cross-platform CI/CD incomplete

**Intelligence:**
- No cross-plugin knowledge transfer yet
- Decision provenance chains not implemented

## Constraints

- **Framework**: JUCE 8 — proven foundation, not changing
- **Workflow**: GSD hybrid approach — discuss→research→plan→execute→verify phase model is valuable
- **Platform**: macOS primary, cross-platform via GitHub Actions CI/CD
- **UI Tech**: WebView-based (open to alternatives but working)
- **Tooling**: Claude Code with slash commands and specialized agents
- **Model**: Claude Opus 4.6 — primary model for all agents
- **Agent Teams**: Read-heavy work only (research, review) — no implementation parallelization

## Key Decisions

| Decision | Rationale | Outcome |
|----------|-----------|---------|
| Agents-first approach | Fix the foundation before workflow details | ✓ Good — 13 agents with contracts |
| Full system scope | Holistic improvements vs. piecemeal fixes | ✓ Good — 85+ requirements across 4 milestones |
| Collaborative workflow model | User guides, agents execute | ✓ Good — GSD phases working well |
| JSON Schema draft 2020-12 | Modern schema with strict validation | ✓ Good — adopted in v1.0 |
| git-filter-repo over BFG | Path filtering required for plugin builds | ✓ Good — 91% size reduction |
| Phase 0.6 for Tier 2/3 only | Preserve fast path for simple fixes | ✓ Good — no overhead for Tier 1 |
| Outcome-focused planning tasks | Resilient to code restructuring | ✓ Good — adopted in v1.1 |
| Static manifest + keyword matching | Faster, simpler, more reliable than vector search for 27 docs | ✓ Good — 63ms discovery |
| Warning-level accountability | False positives would block valid work | ✓ Good — no workflow interruption |
| Orchestrator-level discovery | Avoids hook timeout constraints | ✓ Good — integrated in 8 skill files |
| 4,000 token budget cap | Prevent context window exhaustion | ✓ Good — max observed 3,478 tokens |
| Co-located schema at .claude/ | Discovery system is a .claude concern, not .planning/ | ✓ Good — clean separation |
| PostToolUse hook for manifest | Auto-regeneration on research file writes | ✓ Good — zero manual maintenance |
| Effort profiles as convention doc | Claude Code has no per-agent effort API at runtime | ✓ Good — clear guidance without false infrastructure |
| Agent teams for read-only work only | File conflicts make parallel implementation unsafe | ✓ Good — research/review parallelized safely |
| Subagents for critics (not teams) | Critics are independent read-only reviewers | ✓ Good — simpler than full team orchestration |
| gsd-tools for all state operations | Eliminates manual STATE.md parsing errors | ✓ Good — 8 workflows migrated |
| Tokenized keyword matching for context compliance | Semantic analysis would be too slow for CLI pre-check | ✓ Good — fast deterministic layer + agent override |
| Canary plugin testing after every change | 35+ production plugins depend on system stability | ✓ Good — O-SimpleReverb confirmed no regressions |
| Full system review before cleanup milestone | Data-driven prioritization of hygiene work | ✓ Good — 632K token review found 15 recommendations, 9 quick wins |
| Remove validation cache rather than activate | Dead infrastructure adds confusion; validation runs fast enough | ✓ Good — clean deletion, no perf regression |
| 10KB cap on agent memory files | Prevent unbounded growth, force manual curation | ✓ Good — sustainable long-term pattern |
| Write-back deduplication via key phrases | Avoid re-appending known patterns to memory files | ✓ Good — prevents memory bloat across sessions |
| 5-field minimum frontmatter standard | Consistent metadata across all 64 research docs | ✓ Good — validator hook enforces going forward |
| Fence known-wrong docs (`needs-fix`) before re-enabling discovery | Never inject known-wrong code once injection works again | ✓ Good — 17/17 fenced in or before the re-enable commit (v1.6) |
| Lint report-only against pinned fixture `8f348be1`, strict only at close-out | Prove rules on known positives without blocking parallel correction work | ✓ Good — strict lint + hook shipped in Phase 33 |
| Stale docs get banner + as-built notes, not rewrites or archiving | Keep history and ~1,380 inbound links intact | ✓ Good — 32 docs `as-built-noted` |
| Parallel correction by disjoint file-ownership cluster; gap docs create-only | Concurrent agents without edit conflicts | ✓ Good — phases 29–32 ran in parallel |
| Orchestrator alone regenerates and commits the resource index once per wave | Hook rewrites index on every edit; parallel staging would collide | ✓ Good |
| Memory is authoritative for JUCE traps; docs cite it by slug | One source of truth, no absolute paths in a public repo | ✓ Good — citation lint enforces slugs |
| Skip a commit when another session holds hunks in the file (EDGE-04) | Shared trunk checkout; never commit foreign hunks | ⚠️ Revisit — EDGE-04 carried |

## Evolution

This document evolves at phase transitions and milestone boundaries.

**After each phase transition** (via `/gsd-transition`):
1. Requirements invalidated? → Move to Out of Scope with reason
2. Requirements validated? → Move to Validated with phase reference
3. New requirements emerged? → Add to Active
4. Decisions to log? → Add to Key Decisions
5. "What This Is" still accurate? → Update if drifted

**After each milestone** (via `/gsd-complete-milestone`):
1. Full review of all sections
2. Core Value check — still the right priority?
3. Audit Out of Scope — reasons still valid?
4. Update Context with current state

---
*Last updated: 2026-11-25 after v1.6 milestone (Research Corpus Refresh shipped)*
