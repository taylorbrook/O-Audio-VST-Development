# Project Research Summary

**Project:** Ouaricon VST suite — milestone v1.6 Research Corpus Refresh
**Domain:** Maintenance of a 116-file technical research corpus (`research/`) for a 49-plugin JUCE 8.0.15 suite — docs + research tooling only, no plugin source changes
**Researched:** 2026-11-17
**Confidence:** HIGH (nearly all findings come from reading or running this repo's own tooling; JUCE 9/CLAP and accessibility are MEDIUM/LOW)

## Executive Summary

This is a corpus-maintenance milestone, not a product build. The corpus drifted (~60% stale) because the machinery meant to keep it honest has been silently broken for months. All four researchers independently reproduced the same finding: the resource index has been frozen since 2026-08-20 (one schema-invalid doc, `i18n-zh-hans-localization.md`, aborts the whole manifest and the hook discards stderr), and discovery/context injection has crashed with `KeyError: 'stages'` since ~2026-03 (orchestrator re-verified: `discover-resources.py --stage 2 --role dsp` raises at line 124). Net effect: no research doc has reached any stage agent prompt for ~8 months, and the frontmatter validator exits 1, which is invisible to Claude. Refreshing docs before repairing this tooling would have zero observable effect and would let new drift pass silently.

The recommended approach: (1) repair tooling and define the frontmatter/status contract first, with fixture-pinned lints; (2) write three hub docs (RT-safety traps, AGPL licensing + permitted dependencies, host/format quirks) so spoke docs link to one canonical explanation; (3) run the correction pass by file-ownership cluster, so each doc is touched once for every edit type (code fix, fact fix, frontmatter, status banner, as-built note); (4) write gap docs concurrently — distilling from memory and committed plugin-local research, not copying; (5) close out with a generated coverage audit, discovery demotion, and drift-guard enforcement. Keep `research/` flat, keep filenames stable, fix wrong code in place with a "Corrected" callout, and banner + as-built stale docs per the user's decisions.

Key risks: vacuous lints (first run must hit the audit's known positives on `8f348be1`), bulk version stamping that fakes verification (`verify-freshness.py --all` must be disarmed), fabricated citations in ~30 new gap docs, repairing discovery before Category 1 docs are fixed (it would start injecting known-wrong code into live sessions), and concurrent-session commit sweeps (`.claude/` is dirty with another session's agent-memory edits). Each has a specific mitigation below.

## Key Findings

### Recommended Stack (see STACK.md)

Nothing new to install. Python 3.14.2, PyYAML 6.0.3 and jsonschema 4.26.0 (Draft 2020-12, `if`/`then`) are already present. Extend the existing JSON Schema as the single contract and make the validator read it, rather than hand-coded enums. Authority for JUCE API claims is `~/JUCE` 8.0.15 plus the vendored overrides — never Context7, docs.juce.com or GitHub master (master is JUCE 9.0.5). Third-party pins come from `gh api ...?ref=<tag>`; Context7's ANIRA index is v3 alpha.

**Core tooling changes:**
- `generate-resource-index.py`: validate per entry, skip-and-report bad docs instead of aborting; pass new fields through; skip rewrite when `documents` is unchanged (fixes D1, avoids timestamp churn)
- `regenerate-manifest.py` + `validate-research-frontmatter.py`: exit 2 on errors so Claude sees them; validator reads the schema (currently 4 vs 7 types, 15 vs 20 keywords); anchor hook path match to `<root>/research/`
- `discover-resources.py`: `.get()` defaults for `stages`/`agents`/`summary` (fixes D2); exclude `superseded`; halve score of `stale`/`historical`; plugin-aware scoring
- `verify-freshness.py`: read pin from `.github/juce-version.txt`; remove or guard `--all`
- New: `.claude/scripts/research_corpus.py` (shared parser + `current_facts()`), `research-lint.py` + `research-lint-rules.yaml` (rules as data with bad/good self-test samples, per-line suppression with mandatory reason), `generate-coverage-audit.py` (marker-fenced generated sections, `--check` mode)
- Frontmatter contract additions: `status`, `superseded_by`, `stale_reason`, `plugins` (join key for coverage), `last_verified`, `juce_version`; schema 1.0.0 → 1.1.0
- Facts are derived live from repo sources (JUCE pin, FetchContent tags, `registry.yaml`, PLUGINS.md deduplicated) — never a hand-maintained facts file

**Version facts to record (no bumps this milestone):** JUCE pin 8.0.15 (8.0.16/8.0.17-security and 9.0.5 exist upstream); ANIRA 2.1.0 (2.3.0 not drop-in); ORT 1.19.2; umappp 3.3.2 (current); nanoflann 1.10.1 (2.0.x breaking); SAF 1.3.4; pluginval 1.0.3 in CI.

### Expected Features (see FEATURES.md)

**Must have (table stakes):**
- T6 Status-aware index/schema — unblocks everything; otherwise new fields are silently dropped
- A1 RT-safety traps reference — one entry per trap: symptom, wrong, right, detection gate, per-plugin open/fixed matrix, lint regex, memory slug
- T1 Category 1 code corrections in ~16 docs, in place, with a "Corrected" callout
- T2 Fact alignment (JUCE 8.0.15, AGPL framing, dependency pins, Logic surround, note-expression 1.1.2 / 13 consumers, `withBackend(webview2)`, pluginval 1.0.3)
- T3/T4 Status banner + "As built" section on pre-build/stale/superseded docs; market docs get `snapshot` + date stamp only
- T5 Frontmatter on 13 bare + 2 partial docs, 100% index coverage; T9 microtonality dedupe (`comprehensive-database` superseded with forward links)
- D1/D2 Lint (warn-only with baseline) + T8 scripted 49-plugin coverage audit

**Should have (differentiators):**
- D3 discovery demotion of superseded/stale; D4/D5 trap schema + plugin × open/fixed matrix
- Group C promotions C1–C7 (cheap, ~0.3–0.5 session each, high-quality sources — read SUMMARY "Deviations", not just RESEARCH, or pre-build numbers get published as fact)
- Internally sourced infra docs D-2 CI/signing, D-3 test/gate methodology (as a map), D-4 preset/state, D-5 host quirks, D-6 French i18n, D-1 AGPL licensing (higher priority: legal exposure)
- Internally sourced DSP docs B3, B4, B7, B9, B11; mixed-source B5, B6, B8, B12

**Defer / plugin-triggered:**
- B1 Dynamic EQ — blocked on O-ParametricEQ shipping dynamic-eq (0.12.0; plan just completed, nothing executed). Write nothing durable now; at most a `pre-build` stub last.
- B2 Linear-phase EQ, B10 Double reed — external research; first to drop if time is short
- D-7 Accessibility (L, no internal base, needs hands-on VoiceOver probe) — "current state + open questions" stub only
- D-8 JUCE 9/CLAP — evaluation doc only (JUCE 9 shipped 2026-07-21, no native CLAP yet); no migration

**Anti-features:** copying memory verbatim into `research/`; full rewrites or archiving; banner-only on wrong code; fresh market research; moving plugin-local RESEARCH.md; mega-docs per gap group; blocking lint on day one over 116 legacy docs; renaming/moving docs (1,380 inbound references in 529 files).

### Architecture Approach (see ARCHITECTURE.md)

Hub-and-spoke: three new hub docs own the cross-cutting facts under stable anchors; ~70 existing spoke docs fix their own code inline and link to hub anchors. `research/` stays flat (schema pattern `^research/.+\.md$` — docs elsewhere cannot be indexed). Facts derivable from code are derived, not restated. Memory is authoritative for traps and flows memory → research by slug citation (never absolute paths); promoted plugin research is distilled with forward-only provenance (`origin`/`origin_commit` or `promoted_from: path@sha`), no back-edits into `plugins/`. Status is data (frontmatter) and the banner is its rendering, placed immediately after the H1 and before the first `##`, because injection only sends the pre-`##` chunk plus `summary`.

**Major components:**
1. `research/README.md` (new, not indexed) — corpus contract, banner template, allow syntax, hub table
2. Three hub docs — `juce8-realtime-safety-traps`, `agpl-licensing-dependencies`, `host-format-quirks`
3. Tooling — schema, generator, validator hook, discovery/inject, freshness, lint, coverage generator
4. Required-Reading pointer line in `troubleshooting/patterns/juce8-critical-patterns.md` (the one channel that works even if discovery regresses; 14 agents/skills load it)
5. Optional `research-gates.yml` CI (report-only until the end; separate from `ci-tests.yml`)

### Critical Pitfalls (see PITFALLS.md)

1. **Vacuous lint passes** — pin `8f348be1` as a known-positive fixture; every lint must report ≥ the audit's counts there and agree with an independent `grep -c`; per-pattern negative controls; per-line allowlists with a reason, never per-file; coverage scan must exclude `coverage-audit.md`.
2. **Blind freshness stamping / version sweeps rewriting history** — disarm `verify-freshness.py --all` first; never bulk-replace `8.0.4`; classify each hit (historical / current claim / instruction); bump `juce_version` only on docs actually checked.
3. **Discovery reactivation injects known-wrong code** — fixing the KeyError turns injection on for every live plugin session including O-ParametricEQ. Land the repair together with a status-based exclusion (e.g. `needs-fix`) on Category 1 docs, cleared as each is corrected.
4. **Unverified "fixes" and invented citations** — prefer pointing at shipped code (path + grep token) over new snippets; compile surviving snippets in a scratch harness against 8.0.15 (note the NE patch in two VST3 files); cite symbols not line numbers; every gap-doc claim needs an anchor (resolvable repo path, existing memory slug, pin file, fetched URL with date, or `[UNVERIFIED]`); build the citation resolver before the gap-doc wave.
5. **Concurrent-session commit sweeps and silent file omission** — name files, not directories; `git add` new files explicitly (pathspec commits skip untracked files); re-check `git status` right before each commit; never commit `.claude/agent-memory/*` or `modules/registry.yaml` unless named; index and issues files are dirtied by every research edit — commit them once per wave, by the orchestrator.

Also: treat the audit as unverified (re-verify each row, record confirmed/refuted/changed; locate by token, not line); edit frontmatter by line-level insert, never YAML re-dump (zero-deletion numstat for additive sweeps); sweeps via Bash/Python bypass hooks, so call the validator and generator explicitly; no memory content or secrets (team ID, emails) in the public repo.

## Implications for Roadmap

The four researchers' build orders agree on the essentials (tooling first → hubs before spokes → per-cluster corrections → gap docs → close-out last). Reconciled into five phases plus one blocked doc:

### Phase 1: Tooling Repair & Corpus Contract
**Rationale:** Everything downstream is invisible or falsely green until this lands. Serial, single owner (shared tooling files).
**Delivers:** D1/D2/D3 fixes (per-entry index validation with skip-and-report, `.get()` defaults in discovery, validator reads schema and exits 2, hook paths anchored to `research/`); schema 1.1.0 (`status`, `superseded_by`, `stale_reason`, `plugins`, `origin`/`promoted_from`) with generator and validator changed in the same commit; `verify-freshness.py` reads the pin file, `--all` disarmed; plugin-aware discovery scoring (suggest +0.3 on `plugins` ∋ P, deterministic tiebreak) and status exclusion/demotion; `inject-context` status tag; index write short-circuit when `documents` unchanged; `research/README.md` contract; lint v1 in report mode, fixture-pinned to `8f348be1`; file-ownership manifest assigning all 116 files to exactly one cluster; one-command corpus-check (validator over all docs, generator with stderr visible, discovery smoke test `inject-context.py --stage 2 --agent dsp-agent --plugin O-ParametricEQ` non-empty with no "failed", indexed count == expected). Fix `i18n-zh-hans-localization.md` (546-char summary, `zh-Hans` keyword) and `O-Contrabass-bass-waveguide-stability` keywords so the index unfreezes. Mark audit Category 1 docs `needs-fix` (or equivalent) so reactivated discovery doesn't inject them.
**Addresses:** T6, T5 (mechanics), D3 (mechanics), D1/D2 seed. **Avoids:** Z1–Z7, pitfalls 3, 5, 6, 7, 16.

### Phase 2: Hub Docs
**Rationale:** Spokes link to hub anchors and corrections cite trap ids, so hubs must exist first. Three parallel agents on new files.
**Delivers:** `juce8-realtime-safety-traps` (A1; trap schema; per-trap verification against JUCE 8.0.15 source; open/fixed matrix; feeds lint regexes and the `juce8-critical-patterns.md` pointer line); `agpl-licensing-dependencies` (D-1; resolve SAF `saf_sofa_reader` = ISC from source header; VST3 SDK MIT; legal conclusions marked as project position, not advice); `host-format-quirks` (D-5; Logic surround, sidechain, Dorico, VST3 nested param write — after fact fixes for surround are known).
**Avoids:** pitfalls 1, 2, 4 (compile or point to shipped code; cite memory by slug only; no secrets).

### Phase 3: Corpus Correction Pass by Cluster
**Rationale:** One agent per file-ownership cluster performs every edit type in a single pass (code fix + "Corrected" callout, fact fix, frontmatter completion including `stages`/`agents`/`summary`/`plugins`, status banner + as-built note, hub links). Six disjoint clusters in parallel: (1) effects/latency/spectral/glitch/stutter; (2) synthesis/physmod/wavetable/voice; (3) platform/WebView/licensing/framework/repo-audit/i18n-zh; (4) spatial/microtonal/Dorico (+ microtonality dedupe T9); (5) ML/granular/concatenative/generative; (6) market snapshots (date-stamp + frontmatter only).
**Delivers:** T1, T2, T3/T4, T5, T9; clears `needs-fix` flags; lint report shows 0 non-allowlisted errors on owned files.
**Avoids:** pitfalls 1, 2, 3, 9, 12, 13, 14, 15 (locate by token with hit-count gate; bottom-up edits; per-row confirmed/refuted/changed; no YAML dump).

### Phase 4: Gap Docs (concurrent with Phase 3, create-only)
**Rationale:** New files only — no conflicts; depends on hubs for citations and on the citation resolver.
**Delivers (priority order):** Group C promotions C1–C7 (committed sources only, pinned SHA, distilled; nothing from `nielsen-dafx26.txt` beyond citation); internal infra docs D-2, D-3 (map), D-4, D-6; internal DSP docs B3, B4, B7, B9, B11, then B5, B6, B8, B12; stubs/evaluations for D-7 and D-8; B2/B10 only if time permits. Fixed gap-doc template, 150–400 lines (hard ceiling 600), repo paths in the first screen, theory only where a trap depends on it.
**Avoids:** pitfalls 4, 10, 11.

### Phase 5: Close-Out & Drift-Guard Enforcement
**Rationale:** Serial; needs 3 and 4 complete.
**Delivers:** apply collected cross-link requests (existing docs → new gap docs); generated `coverage-audit.md` covering 49/49 plugins (per-plugin doc lists, not name mentions); flip `status` to required in schema (lint shows 0 missing); lint to strict for docs touched after baseline, optional `research-gates.yml`; final index regen with indexed count == indexable files; staleness/age lint (suggest 180 days, juce_version drift as primary signal); pointer/memory-file fixes per the scope decision below.

### Blocked / Deferred: Dynamic-EQ Doc (B1)
Depends on O-ParametricEQ shipping 0.12.0 (not yet executed). Schedule after Phase 5 or as a follow-up milestone; if written inside v1.6 it must be `status: historical`/pre-build with an as-built TODO. Do not promote the untracked `plugins/O-ParametricEQ/.planning/improvements/dynamic-eq/RESEARCH.md` from this milestone.

### Phase Ordering Rationale

- Tooling first because every later phase's acceptance check (index count, discovery smoke test, lint) depends on it telling the truth; fixture SHA must be pinned before Phase 3 removes the positives.
- Hubs before the correction pass so corrections and lint rules cite one set of trap ids and anchors.
- Correction pass organised by file ownership, not work type, to avoid 3–4 agents editing the same doc.
- Gap docs concurrent with corrections because they only create files; the citation resolver lands in Phase 1 (or early Phase 2) so it precedes the gap wave.
- Close-out serial because it owns shared files (README hub table, coverage-audit, schema tightening, cross-links).

### Research Flags

Needs deeper research/verification during planning:
- **Phase 2 (RT hub):** per-trap verification against JUCE 8.0.15 source (not memory paraphrase); `emitEventIfBrowserIsVisible` thread-safety claim unverified — write as unverified.
- **Phase 2 (licensing hub):** read SAF and third-party licence headers directly; legal-claim wording review.
- **Phase 4:** D-7 accessibility (LOW: needs VoiceOver probe) and D-8 JUCE 9/CLAP (MEDIUM: forum sources only; web research allowed, output is an evaluation with unknowns); B2/B10 need external literature; D-1 licence verification partly external.

Standard patterns (skip `--research-phase`):
- **Phase 1:** tooling defects are reproduced and fixes specified; one weight decision only.
- **Phase 3:** mechanical per-doc work with a defined recipe; each plan must re-verify its audit rows.
- **Phase 4 (group C, D-2/D-3/D-4/D-6, B3/B4/B7/B9/B11):** internal distillation.
- **Phase 5:** standard.

## Open Decisions for the User (resolve before / during requirements)

1. **Domain enum for infra docs.** Group D docs (licensing, ci, testing, i18n, accessibility, host-quirks) need `domain` values the schema lacks; one bad value silently freezes the index (until Phase 1 skip-and-report lands). Decide once: extend the enum or map onto existing `tooling`/`architecture`/`cross-platform`. Recommendation: extend the enum in the Phase 1 schema bump (clean for coverage filtering); no ad-hoc choice by doc authors.
2. **Scope of out-of-`research/` fixes.** Candidates: spike skill reference `vst3-note-expression-dorico.md:237` (recommends a cross-block noteId map never built; also 8.0.4 ×3), `modules/registry.yaml:387` (8.0.9 patch citation; file currently dirty from another session), a pointer line in `troubleshooting/patterns/juce8-critical-patterns.md`, and memory-file fixes (`critical_anira_dylib_distribution` 2.0.3 → 2.1.0; `pattern_bulk_edit_crlf_universal_newline` "one CRLF file" vs 110). The user constraint says docs + research tooling only. Recommendation: include the critical-patterns pointer and the two memory fixes (no commit needed for memory); fix the spike skill reference in cluster 4; defer `registry.yaml:387` to its own last path-scoped commit after a `git status` re-check, or drop it if the other session is still editing.
3. **`plugins:` score boost.** Adopt plugin-aware scoring in discovery (recommended +0.3 when `plugins` contains the target plugin)? Without it, ranking among stage/role ties is alphabetical.
4. **`nielsen-dafx26.txt` must not be committed.** It is an untracked full-text third-party paper (CC BY 4.0 per one researcher, but the repo is public and it includes an author email). Cite title/authors/DOI; summarise in our own words. Confirm it stays untracked/out of every commit.
5. **JUCE 8.0.16/8.0.17-security releases (and 9.0.5).** Out of scope for v1.6; record as a fact in the licensing/state and JUCE 9 docs and keep a deferred decision (8.0.17 hardens XmlDocument, ValueTree-from-stream depth, JSON depth, WAV/AIFF parsing — relevant to preset/state docs). No version bump this milestone.
6. **Index/lint enforcement posture.** Confirm warn-only + baseline, flip to strict (and optional `research-gates.yml`) only in Phase 5, and `status` required only in the final phase.
7. **Dynamic-EQ doc timing.** Confirm deferral until O-ParametricEQ 0.12.0 ships.

## Commit / Scope Caveats (for the orchestrator)

- Never stage `.claude/` wholesale: `.claude/agent-memory/dsp-agent.md` and `gui-agent.md` hold another session's edits; `.claude/compaction-snapshot.md` and `.planning/state.json` are untracked. Name tooling files individually.
- `modules/registry.yaml` is dirty from another session — do not include unless the plan names it.
- New untracked files must be added explicitly (`git add <file>`); `git commit -- <dir>` skips untracked files. Verify with `git show --stat`. zsh does not word-split path variables.
- `.claude/resource-index.json` and `.claude/frontmatter-issues.txt` are rewritten by the hook on every research edit — commit them once per wave from the orchestrator, never from parallel agents.
- Untracked / other-session-owned, do not commit: `plugins/O-GrainScatter/.planning/improvements/adaptive-grain-length/nielsen-dafx26.txt`, `plugins/O-GranulatorInstrument/.planning/stages/3-gui/gate-report.json`, the O-ParametricEQ dynamic-eq files.
- Re-run `git branch --show-current` and `git status --short` immediately before each commit; commit on `main`; check `git log 8f348be1..HEAD -- <doc>` before editing any doc another session may touch (e.g. `parametric-eq-filter-design.md`).

## Confidence Assessment

| Area | Confidence | Notes |
|------|------------|-------|
| Stack | HIGH | Tooling defects reproduced by dry runs; JUCE claims from local 8.0.15 tree; upstream versions from GitHub release APIs. Exit-2 hook semantics rest on one docs source + repo evidence (22 committed docs fail the validator unnoticed). |
| Features | HIGH / MEDIUM / LOW | HIGH for corpus mechanics and internal sourcing; MEDIUM for JUCE 9/CLAP (forum posts); LOW for accessibility (no internal knowledge). Group C spot-check covered 5 docs. |
| Architecture | HIGH | Integration claims verified against scripts, hooks, schema and git history of the index (0 docs missing fields Feb 2026 → 24 Mar → 30 Aug). |
| Pitfalls | HIGH | Reproduced on the actual tree; mapped to project memory traps. Several audit rows spot-checked with minor divergences (O-Prism 1.30.5 vs 1.30.4; pluginval 1.0.3 confirmed only for Windows download lines). |

**Overall confidence:** HIGH for the tooling-first plan and per-cluster correction approach; MEDIUM for gap-doc scope and effort estimates.

### Gaps to Address

- **Audit is unverified in places:** ~30 "current" docs were skimmed, not line-read; the lint run on `8f348be1` will surface survivors. Re-verify each row at plan time; treat refutations as findings.
- **Hook exit-2 behaviour:** documented in one source; confirm with a fixture at the end of Phase 1.
- **Discovery ranking weights:** +0.3 plugin boost and 180-day age threshold are recommendations, not measured; validate against the smoke queries.
- **Count/version discrepancies:** O-Prism 1.30.5 (audit) vs 1.30.4 (registry); deduplicate PLUGINS.md rows (union merge) before counting; `registry.yaml used_by` drifts — count consumers by grep of CMake files (13 for note-expression).
- **`juce_AudioProcessor.h` path:** docs cite the pre-8.0.9 `juce_audio_processors/` path; real path is `juce_audio_processors_headless/processors/`. Two VST3 files are NE-patched in place — line numbers there are not stock.
- **Memory is private and per-machine:** lint checks memory slugs only when the memory dir is present; CI skips silently.
- **Effort risk:** ~30 new + ~70 modified docs; stated drop order if short: B2, B10, B12, D-7, D-8, then mixed B docs.

## Sources

### Primary (HIGH confidence)
- Repo tooling read and executed 2026-11-17: `.claude/scripts/{generate-resource-index,discover-resources,inject-context,verify-freshness}.py`, `.claude/hooks/regenerate-manifest.py`, `.claude/hooks/validators/validate-research-frontmatter.py`, `.claude/resource-index.schema.json`, `.claude/settings.json`
- `~/JUCE` 8.0.15 source (`juce_AudioProcessor.h`, `juce_DryWetMixer.h`, `juce_IIRFilter_Impl.h`, `juce_WebBrowserComponent.cpp`, `BREAKING_CHANGES.md`), `vendored/JUCE-overrides/MANIFEST.txt`, `plugins/O-Orbit/libs/SAF` headers
- GitHub release APIs for JUCE, ANIRA, umappp, nanoflann, onnxruntime, SAF, pluginval
- `.planning/research/AUDIT-2026-11-17.md`, `PLUGINS.md`, `modules/registry.yaml`, git history of `resource-index.json`
- Project memory files (trap ledger, shared-checkout patterns) — cited by name only

### Secondary (MEDIUM confidence)
- Claude Code hooks documentation (PostToolUse exit-2 semantics)
- JUCE forum: JUCE 9 release post, JUCE 9 preview branch, roadmap/CLAP posts
- ADR conventions (Nygard, GDS Way, Backstage) for the superseded-doc pattern
- Context7 `/anira-project/anira` (confirmed v3 alpha — not used for the pinned version)

### Tertiary (LOW confidence)
- JUCE accessibility docs and Pro Tools accessibility thread — WebView-in-plugin accessibility behaviour unverified; needs hands-on probe

---
*Research completed: 2026-11-17*
*Ready for roadmap: yes*
