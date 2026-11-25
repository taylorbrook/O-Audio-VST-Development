# Phase 26: Index & Discovery Repair - Context

**Gathered:** 2026-11-17
**Status:** Ready for planning

<domain>
## Phase Boundary

Stage agents receive research again. The index generator validates each doc on its own and skips bad docs instead of aborting. Discovery and injection stop crashing (`KeyError: 'stages'`) and rank by status and plugin. Schema 1.1.0 becomes the validator's only contract. `verify-freshness.py` reads the pin file and refuses `--all`. The 17 audit Category 1 docs are fenced off with `status: needs-fix` in or before the commit that re-enables discovery. One command (`check-research-corpus.sh`) runs the whole check.

Requirements: TOOL-01..07, TOOL-09. TOOL-08 (`research/README.md` contract) belongs to Phase 27. Lint, hub docs, doc corrections and gap docs belong to Phases 27–33.

</domain>

<decisions>
## Implementation Decisions

### Status vocabulary (schema 1.1.0)
- **D-01:** The `status` enum is the union of the REQUIREMENTS and ARCHITECTURE vocabularies: `current`, `needs-fix`, `as-built-noted`, `plan-unbuilt`, `stale`, `historical`, `snapshot`, `superseded`. This lets Phase 29 banner types and the Phase 26 discovery rules share one schema without a later bump. — **Reversibility:** costly — removing a value later means re-tagging every doc that uses it and bumping the schema again.
- **D-02:** `status` stays **optional** until Phase 33. A doc with no `status` is treated as `current` by discovery and injection. The 17 `needs-fix` flags are the safety fence, not the default.

### Discovery status handling
- **D-03:** **Exclude** `needs-fix` and `superseded`; they never appear in any discovery output.
- **D-04:** **Demote** `stale`, `historical`, `snapshot` and `plan-unbuilt` by multiplying their score by **×0.5**. A demoted full match (0.75 → 0.375) falls out of the primary tier and ranks below any current stage match (0.4). This is intended.
- **D-05:** `as-built-noted` ranks like `current`, because its banner already explains the drift.

### Ranking
- **D-06:** Plugin boost is **+0.3 additive** when the doc's `plugins:` list contains the `--plugin` target. This applies before the status multiplier. It is a research recommendation, not a measured value: validate it against the smoke queries and record the observed top-10 for O-ParametricEQ stage 2 / dsp-agent.
- **D-07:** Deterministic sort order is: score desc → `last_verified` desc (undated docs after dated ones) → `path` asc. This replaces the current `(-relevance, path)` sort. Two consecutive runs must return identical order.
- **D-08:** No hub-priority field in Phase 26. If one is wanted, Phase 28 can add it.

### Validator baseline (the 22 currently failing docs)
- **D-09:** The corpus check uses a **committed frozen baseline allowlist** of docs that currently fail the validator. 22 of 103 `research/**/*.md` fail today, 13 of them with no frontmatter. The check fails (a) on any failure not in the list, and (b) when a listed doc now passes but is still in the list, which forces the list to shrink. Phases 29 and 33 shrink it; Phase 33 empties it.
- **D-10:** The two docs named in SC3, `i18n-zh-hans-localization.md` (546-char summary, mixed-case `zh-Hans` keyword) and `O-Contrabass-bass-waveguide-stability.md` (missing field), are **fixed in Phase 26**, not allowlisted. Recount the allowlist on the tree at plan time; don't trust the number 22.

### Injection output
- **D-11:** `inject-context.py` puts a short bracket tag on every non-current doc, both primary and supplementary: `[AS-BUILT NOTED]`, `[PLAN-UNBUILT]`, `[STALE]`, `[HISTORICAL]`, `[SNAPSHOT yyyy-mm]`. Untagged and `current` docs get no tag. The tag matters most on supplementary entries, which only carry title and summary.
- **D-12:** On failure, keep graceful degradation: **exit code stays 0**, but stderr gets a loud line naming the exception type and the doc path. The corpus-check smoke test fails on any `failed` text on stderr. The fix for the 8-month silent outage is the check, not a non-zero exit at the 10 skill call sites.

### Corpus check command
- **D-13:** One entry point: `.claude/scripts/check-research-corpus.sh`. It runs the validator over all docs against the baseline allowlist, runs the generator with stderr visible, runs the discovery smoke test, and asserts the indexed count. Phase 27 appends the lint step to it. Fixture docs live in `.claude/scripts/fixtures/research/`, outside the generator's scan, so they are never indexed and never committed into `research/`.

### Claude's Discretion
- Where the allowlist file lives and its format (suggested: `.claude/scripts/fixtures/research-validator-baseline.txt`, one path per line).
- Whether injection also skips a single bad doc and injects the rest. Suggested yes, combined with D-12.
- How `--plugin` matching normalizes names (case, `O-` prefix).
- Exact wording of the stderr messages and the tag format for `[SNAPSHOT yyyy-mm]` (date source: `created` or `last_verified`).
- How the index-write short-circuit gets a byte-identical no-op regen (SC3).

</decisions>

<canonical_refs>
## Canonical References

**Downstream agents MUST read these before planning or implementing.**

### Milestone scope and rules
- `.planning/ROADMAP.md` §"Phase 26" and §"Milestone Rules" — success criteria, commit discipline, content discipline (never run `verify-freshness.py --all`, line-level frontmatter inserts, zero-deletion numstat).
- `.planning/REQUIREMENTS.md` — TOOL-01..07, TOOL-09; Out of Scope table.

### Audit and research
- `.planning/research/AUDIT-2026-11-17.md` §"Category 1" — the 17 docs that get `needs-fix` (re-verify each row before flagging); §"User decisions".
- `.planning/research/ARCHITECTURE.md` — KeyError root cause (`discover-resources.py:124/129/208`), ranking degeneration, component table, Anti-Pattern 4.
- `.planning/research/PITFALLS.md` — Z1/Z2 reproductions, Pitfall 6 (frontmatter changes breaking index/validator/discovery).
- `.planning/research/SUMMARY.md` §"Phase 1" deliverables and §"Open Decisions" (items 1, 3, 6 resolved by this CONTEXT and the roadmap).
- `.planning/research/STACK.md` — hook exit-2 semantics evidence.

### Tooling under change
- `.claude/scripts/generate-resource-index.py`, `.claude/scripts/discover-resources.py`, `.claude/scripts/inject-context.py`, `.claude/scripts/verify-freshness.py`
- `.claude/hooks/regenerate-manifest.py`, `.claude/hooks/validators/validate-research-frontmatter.py`
- `.claude/resource-index.schema.json` — becomes 1.1.0 and the validator's single contract.
- `.claude/settings.json` lines ~41/51 — the hook entries. Stage this file only if a hook entry actually changes.
- `.github/juce-version.txt` — JUCE pin source (8.0.15).

</canonical_refs>

<code_context>
## Existing Code Insights

### Reusable Assets
- `discover-resources.py` weights: `WEIGHT_STAGE=0.4`, `WEIGHT_ROLE=0.35`, `WEIGHT_KEYWORD=0.25` (:52–54). `determine_tier()` sets primary only when stage + role match with score ≥ 0.75. Sort is at :216 (`(-relevance, path)`) and the cap at :219 (`max_results=10`).
- `validate-research-frontmatter.py` currently hard-codes `REQUIRED_FIELDS`, `VALID_DOMAINS` (8 values), `VALID_TYPES` (no `reference`), `VALID_AGENTS`, and exits 1. Replace all of these with reads from the schema, and exit 2.

### Established Patterns
- The generator `rglob`s `research/` and excludes `README.md` by design. The schema path pattern is `^research/.+\.md$`. Keep `research/` flat and don't move files.
- `inject_context()` catches every exception and returns `""` with a warning. That is the silent-failure path D-12 makes loud.
- `extract_content()` sends only the pre-`##` preamble as the first section. This matters for Phase 29 banners and doesn't change here.

### Integration Points
- 10 `inject-context.py` call sites (plugin-workflow stages 1/2/3, plugin-planning stage 0, improve-milestone) and `validate-resource-accountability.py`, which imports `discover()`. All of them start receiving output once the fix lands. That is why `needs-fix` must land in or before that commit.
- The PostToolUse hooks rewrite `.claude/resource-index.json` and `.claude/frontmatter-issues.txt` on every research edit. The orchestrator commits them once per wave.

</code_context>

<specifics>
## Specific Ideas

- Smoke query of record: `inject-context.py --stage 2 --agent dsp-agent --plugin O-ParametricEQ`. Its output must be non-empty with no "failed" text, and should show a plugin-tagged doc ranking above an otherwise-tied one.
- Invalid-doc fixture for the validator exit-2 check: a bad domain, a 501-char summary and a mixed-case keyword, all in one file. Also a fixture that passes, using `type: reference` and `domain: licensing`.

</specifics>

<deferred>
## Deferred Ideas

- Hub-priority flag for ranking: Phase 28, if the hubs need to win ties.
- Making `status` required, emptying the validator allowlist, strict lint: Phase 33.
- Staleness from `juce_version` ≠ pin (ARCHITECTURE suggestion for inject tags): Phase 27 lint / Phase 33, not Phase 26.

### Reviewed Todos (not folded)
- "Add NSIS Windows installer to GitHub Actions": packaging, unrelated (keyword-only match).
- "Repository cleanup and efficiency improvements": general repo hygiene, unrelated.
- "Secrets-free push/PR workflow that builds and runs the test targets": CI. A CI corpus gate is an optional Phase 33 item at most.

</deferred>

---

*Phase: 26-index-discovery-repair*
*Context gathered: 2026-11-17*
