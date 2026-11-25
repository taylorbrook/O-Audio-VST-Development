# Project Retrospective

*A living document updated after each milestone. Lessons feed forward into future planning.*

## Milestone: v1.4 -- System Hygiene & Quality Gates

**Shipped:** 2026-03-07
**Phases:** 5 | **Plans:** 13 | **Tasks:** 24

### What Was Built
- Dead code purge: removed 10 .sh hooks, hooks.json, 3 dead agents, deprecated registry, __pycache__ from git
- 3 quality gates activated: SubagentStop contract validation, research frontmatter validation, resource index auto-regeneration
- Research corpus expanded from 27 to 64 documents with standardized 5-field YAML frontmatter
- Skill consolidation: plugin-phases merged into plugin-workflow
- Agent memory infrastructure: 4 agents seeded with production patterns + write-back mechanism for persistent learning
- Infrastructure cleanup: validation cache removed, canary-test deduplicated, doc files relocated

### What Worked
- Full system review (QT-14) as milestone input was highly effective -- data-driven prioritization eliminated guesswork about what to clean up
- Yolo mode for hygiene/cleanup work was appropriate -- low-risk changes with clear scope don't need confirmation gates
- Gap closure plans (18-04) caught a real miss -- hooks.json was still on disk despite Phase 18-01 declaring it absent
- Coverage audit as living document pattern -- reusable for future audits without rebuilding from scratch
- Milestone audit before completion caught no gaps -- clean execution across 23 requirements

### What Was Inefficient
- Phase 18 needed 4 plans for what should have been 2 -- the hooks.json miss (18-04) was a verification failure in 18-01
- SUMMARY.md files lack `one_liner` frontmatter field -- had to manually extract accomplishments during milestone completion
- Some plans touched only 1 file but still went through full plan/summary cycle -- overhead for trivial changes

### Patterns Established
- Full system review -> milestone requirements is a reliable pipeline for hygiene work
- 5-field minimum frontmatter standard enforced by active hook (not just documentation)
- Agent memory read/write loop: inject on start, write-back on stop, deduplication prevents bloat
- Quality gates as PostToolUse hooks (not pre-commit) for zero-friction enforcement
- Gap closure plans for audit findings -- decimal phases or additional plans to close verified gaps

### Key Lessons
1. Verify deletion claims immediately -- "file doesn't exist" assertions need `ls` confirmation, not just grep
2. Cleanup milestones benefit from deep audit before starting -- the system review identified 15 items, the milestone addressed all actionable ones
3. Agent memory files need the write-back mechanism to be useful long-term -- seed patterns alone decay without real session data
4. Research corpus governance requires active enforcement (hooks) not passive standards (documentation)

### Cost Observations
- Model mix: 100% Opus 4.6
- Sessions: ~6 sessions across 2 days
- Notable: Most plans completed in 1-5 minutes each -- cleanup work is fast when scope is clear
- 78 commits in milestone range (includes some non-milestone work interleaved)

---

## Milestone: v1.6 -- Research Corpus Refresh

**Shipped:** 2026-11-25
**Phases:** 8 | **Plans:** 120 | **Tasks:** 241

### What Was Built
- Research tooling repaired: schema 1.1.0 single contract, skip-and-report index generator, crash-free status/plugin-aware discovery and injection, one-command corpus check
- 17 known-wrong docs fenced (`needs-fix`) before injection was re-enabled
- Corpus contract (`research/README.md`) and a rules-as-data lint with self-tests, citation checker and staleness rule, pinned to fixture `8f348be1`
- 3 hub docs (RT-safety, licensing, host quirks), a correction pass over every existing doc, and 24 new gap docs (7 promoted, 11 DSP, 6 infrastructure)
- Close-out drift guard: required `status`, strict lint + PostToolUse hook, generated coverage audit (50/50 plugins), byte-identical final index (130 == 130)

### What Worked
- Fence-before-re-enable ordering: no known-wrong code reached an agent while discovery came back
- Report-only lint against a pinned fixture, then strict at close-out: rules were proven on known positives without blocking parallel correction work
- Disjoint file-ownership clusters let phases 29–32 run concurrently on a shared trunk with no edit conflicts
- Orchestrator-only index regeneration (once per wave) avoided collisions on the hook-rewritten index
- Mutation sweeps and negative controls on gates (58–60 mutants killed) caught vacuous checks

### What Was Inefficient
- Plan count ran far above estimate (120 plans; Phase 29 alone 32, Phase 33 26 strictly serial); several plans were split only for the context budget
- Gap-closure rounds recurred: 26-08/09, 27-08/09, three rounds in Phase 29 (29-25..29-32), 31-17/18 after a gaps_found 8/11 verification
- Verification reports for phases 26–32 went `stale` because later phases edited the shared tooling they cover, forcing an override close
- EDGE-04 couldn't land because another session held hunks in `modules/registry.yaml`; shared-checkout contention blocked a one-line fix
- SUMMARY one-liners are long multi-sentence paragraphs, so the auto-generated MILESTONES entry (120 bullets) needed a hand rewrite

### Patterns Established
- Corpus doc `status` lifecycle (current / as-built-noted / snapshot / historical / stale / superseded / needs-fix) with discovery ranking keyed on it
- Banner + as-built notes instead of rewriting or moving stale docs (inbound links preserved)
- Memory cited by slug only; citation lint enforces it and forbids absolute home paths
- Census ledgers per phase with every row closed or owned before verification

### Key Lessons
1. Repair the delivery path first, but fence bad content before turning it back on -- a working injector amplifies wrong docs
2. Phase verification digests over shared tooling go stale by design in sequential milestones; re-verify at close-out rather than per phase
3. On a shared trunk, edits to files other sessions touch (registry.yaml) need a scheduled window, not an opportunistic last commit
4. Keep SUMMARY one-liners to one sentence so milestone close can use them directly

### Cost Observations
- Model mix: not tracked this milestone
- Sessions: many (120 plans across 9 days, phases 29–32 in parallel)
- Notable: 777 milestone-scoped commits; docs-only scope kept risk low despite volume

---

## Cross-Milestone Trends

### Process Evolution

| Milestone | Phases | Plans | Key Change |
|-----------|--------|-------|------------|
| v1.0 | 7 | 21 | Foundation -- agents, contracts, quality gates |
| v1.1 | 2 | 4 | Cleanup -- repo size, planning workflow |
| v1.2 | 4 | 12 | Intelligence -- resource discovery, context injection |
| v1.3 | 4 | 14 | Modernization -- Opus 4.6, persistence, deduplication |
| v1.4 | 5 | 13 | Hygiene -- dead code, quality gates, research governance |
| v1.5 | 3 | 16 | Microtonal -- shared note-expression module, Dorico packaging |
| v1.6 | 8 | 120 | Research corpus -- tooling repair, corrections, drift guard |

### Cumulative Stats

| Milestone | Phases | Plans | Requirements | Timeline |
|-----------|--------|-------|--------------|----------|
| v1.0 | 7 | 21 | 35 | 2 days |
| v1.1 | 2 | 4 | 13 | 2 days |
| v1.2 | 4 | 12 | 15 | 2 days |
| v1.3 | 4 | 14 | 22 | 3 days |
| v1.4 | 5 | 13 | 23 | 2 days |
| v1.5 | 3 | 16 | 33 | 4 days |
| v1.6 | 8 | 120 | 52/53 | 9 days |
| **Total** | **33** | **200** | **193** | **24 days** |

### Top Lessons (Verified Across Milestones)

1. Data-driven prioritization beats guesswork -- system reviews, coverage audits, and milestone audits consistently produce better outcomes than intuition-based planning
2. Active enforcement > passive documentation -- hooks that block bad input are more reliable than README instructions (validated in v1.2 resource discovery, v1.4 frontmatter validation)
3. Archive before delete -- always create milestone archives before removing files (consistent pattern since v1.1)
4. Small cleanup milestones are fast -- hygiene work with clear scope completes in 2-3 days vs. 3+ for feature milestones
5. Fence before enabling -- when restoring a broken pipeline, quarantine known-bad inputs first (v1.6 research injection)
