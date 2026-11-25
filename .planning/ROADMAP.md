# Roadmap: Plugin Freedom System

## Milestones

- ✅ **v1.0 MVP** -- Phases 1-7 (shipped 2026-02-01)
- ✅ **v1.1 Cleanup & Workflow Polish** -- Phases 8-9 (shipped 2026-02-02)
- ✅ **v1.2 Agent Intelligence & Resource Orchestration** -- Phases 10-13 (shipped 2026-02-06)
- ✅ **v1.3 System Modernization** -- Phases 14-17 (shipped 2026-02-10)
- ✅ **v1.4 System Hygiene & Quality Gates** -- Phases 18-22 (shipped 2026-03-07)
- ✅ **v1.5 Microtonal Shared Module & Suite Propagation** -- Phases 23-25 (shipped 2026-04-27)
- 🚧 **v1.6 Research Corpus Refresh** -- Phases 26-33 (in progress, started 2026-11-17)

**Previous milestones:** summaries in [MILESTONES.md](MILESTONES.md); full phase details in `milestones/vX.Y-ROADMAP.md` (e.g. [milestones/v1.5-ROADMAP.md](milestones/v1.5-ROADMAP.md)).

## Overview

Make `research/` trustworthy again. The research tooling has been silently broken for months (index frozen since 2026-08-20, discovery/injection crashing with `KeyError: 'stages'` since ~2026-03), so no research doc has reached a stage agent in ~8 months and ~60% of the corpus has drifted. The milestone repairs the tooling first, fencing known-wrong docs off before injection is switched back on. It then pins a report-only lint to fixture commit `8f348be1` and writes three hub docs. After that, every existing doc is corrected in one pass per file-ownership cluster while the gap docs (promotions, DSP, infra) are written concurrently as create-only work. Close-out generates 49/49 plugin coverage, makes `status` required and turns the lint strict. Docs and research tooling only: no plugin source changes. Inputs: `.planning/research/AUDIT-2026-11-17.md`, `.planning/research/SUMMARY.md` (+ STACK / FEATURES / ARCHITECTURE / PITFALLS).

## Phases

**Phase Numbering:**
- Integer phases (26, 27, ...): Planned milestone work (continues from v1.5, which ended at Phase 25)
- Decimal phases (26.1, 26.2): Urgent insertions (marked with INSERTED)

<details>
<summary>✅ v1.0 MVP (Phases 1-7) -- SHIPPED 2026-02-01</summary>

- [x] Phase 1: Agent Contracts (3 plans) -- completed
- [x] Phase 2: State Management (4 plans) -- completed
- [x] Phase 3: Structured Handoffs (2 plans) -- completed
- [x] Phase 4: Verification Infrastructure (2 plans) -- completed
- [x] Phase 5: Quality Gates (3 plans) -- completed
- [x] Phase 6: Domain Specialization (3 plans) -- completed
- [x] Phase 7: Module System (4 plans) -- completed

</details>

<details>
<summary>✅ v1.1 Cleanup & Workflow Polish (Phases 8-9) -- SHIPPED 2026-02-02</summary>

- [x] Phase 8: Repository Cleanup (2 plans) -- completed
- [x] Phase 9: Workflow Planning Phase (2 plans) -- completed

</details>

<details>
<summary>✅ v1.2 Agent Intelligence & Resource Orchestration (Phases 10-13) -- SHIPPED 2026-02-06</summary>

- [x] Phase 10: Resource Discovery (3 plans) -- completed
- [x] Phase 11: Context Injection (3 plans) -- completed
- [x] Phase 12: Accountability (3 plans) -- completed
- [x] Phase 13: Self-Maintenance (3 plans) -- completed

</details>

<details>
<summary>✅ v1.3 System Modernization (Phases 14-17) -- SHIPPED 2026-02-10</summary>

- [x] Phase 14: Platform Alignment (4 plans) -- completed 2026-02-08
- [x] Phase 15: Context Persistence (4 plans) -- completed 2026-02-09
- [x] Phase 16: GSD Deduplication (3 plans) -- completed 2026-02-09
- [x] Phase 17: Agent Intelligence (3 plans) -- completed 2026-02-10

</details>

<details>
<summary>✅ v1.4 System Hygiene & Quality Gates (Phases 18-22) -- SHIPPED 2026-03-07</summary>

- [x] Phase 18: Dead Code Removal (4 plans) -- completed 2026-03-06
- [x] Phase 19: Quality Gate Activation (1 plan) -- completed 2026-03-06
- [x] Phase 20: Research Governance & Review (3 plans) -- completed 2026-03-07
- [x] Phase 21: Skill & Infrastructure Consolidation (3 plans) -- completed 2026-03-07
- [x] Phase 22: Structural Improvements (2 plans) -- completed 2026-03-07

</details>

<details>
<summary>✅ v1.5 Microtonal Shared Module & Suite Propagation (Phases 23-25) -- SHIPPED 2026-04-27</summary>

- [x] Phase 23 (A): Extract -- shared `note-expression` module + O-Lyrica reference (5 plans, completed 2026-04-25)
- [x] Phase 24 (B): Propagate -- 7 cohort plugins via `/improve` (8 plans, completed 2026-04-26)
- [x] Phase 25 (C): Package & Internal Technical Notes -- canonical `.doricolib`, cross-platform installers, internal docs (3 plans, completed 2026-04-27)

See [milestones/v1.5-ROADMAP.md](milestones/v1.5-ROADMAP.md) for full details.

</details>

### 🚧 v1.6 Research Corpus Refresh (In Progress)

**Milestone Goal:** Make `research/` trustworthy again. Repair the broken research tooling, correct wrong code and facts, add status banners, fill the research gaps the 49 plugins depend on, and add a drift guard so the corpus cannot silently rot again.

- [x] **Phase 26: Index & Discovery Repair** - Index rebuilds completely, discovery/injection work again, schema 1.1.0, known-wrong docs fenced off with `needs-fix`, one-command corpus check (completed 2026-11-17)
- [x] **Phase 27: Corpus Contract & Lint Baseline** - `research/README.md` contract plus a report-only lint (patterns, citations, staleness) proven on fixture `8f348be1` (completed 2026-11-18)
- [x] **Phase 28: Hub Docs** - RT-safety traps, AGPL licensing + dependencies, host/format quirks as canonical anchored hubs (completed 2026-11-18)
- [x] **Phase 29: Correction Pass by Cluster** - Every existing doc corrected in one pass per file across 6 disjoint ownership clusters (code, facts, banners, frontmatter) (completed 2026-11-19)
- [x] **Phase 30: Promoted Plugin Research** - Seven plugin-proven techniques distilled into plugin-agnostic docs with `promoted_from` provenance (completed 2026-11-19)
- [x] **Phase 31: DSP Technique Gap Docs** - Eleven DSP technique docs covering the plugins and families with no research (completed 2026-11-21)
- [x] **Phase 32: Infrastructure Docs** - CI/signing, test-gate map, preset migration, French i18n, JUCE 9/CLAP evaluation, accessibility stub (completed 2026-11-21)
- [x] **Phase 33: Close-Out & Drift-Guard Enforcement** - Generated 49/49 coverage audit, `status` required, strict lint, final index, out-of-research fixes (registry.yaml last) (completed 2026-11-25)

**Execution order:** 26 → 27 → 28 → {29 ∥ 30 ∥ 31 ∥ 32} → 33. Phases 29–32 may run concurrently: 29 edits existing docs within disjoint clusters, and 30–32 only create new files.

#### Milestone Rules (apply to every v1.6 phase)

These constraints are part of every phase's definition of done. Plans restate the ones they touch.

**Commit discipline (shared checkout, trunk-based on `main`):**
- Re-run `git branch --show-current && git status --short` immediately before every commit. Do not rely on a snapshot taken at session start.
- Path-scoped commits only, naming files explicitly: `git commit -- research/<file>.md .claude/scripts/<file>.py`. Never `git add -A` / `git commit -a`. Never use a directory pathspec (`research/`, `.claude/`).
- **Never stage `.claude/` wholesale.** `.claude/agent-memory/*` holds another session's edits. `.claude/compaction-snapshot.md` and `.planning/state.json` are untracked and not ours.
- New files must be `git add`ed explicitly, because pathspec commits skip untracked files. Confirm every new file appears in `git show --stat`.
- `.claude/resource-index.json` and `.claude/frontmatter-issues.txt` are rewritten by the hook on every research edit. Parallel agents never stage them. The **orchestrator** regenerates them (full rescan, order-independent) and commits them **once per wave**.
- Never commit: `modules/registry.yaml` (except EDGE-04's own commit), `plugins/O-GrainScatter/.planning/improvements/adaptive-grain-length/nielsen-dafx26.txt`, `plugins/O-GranulatorInstrument/.planning/stages/3-gui/gate-report.json`, the O-ParametricEQ dynamic-eq files, or any other `plugins/` path.
- Before editing an existing doc, run `git log 8f348be1..HEAD -- <doc>` to detect edits by another session.

**Content discipline:**
- No plugin source changes. No renaming or moving research docs (~1,380 inbound links). Keep `research/` flat.
- Frontmatter edits are line-level inserts, never a YAML re-dump. Additive sweeps must show zero-deletion `git diff --numstat`.
- Bash/Python sweeps bypass the PostToolUse hooks, so **every plan ends by running the corpus-check command** (TOOL-09; Phase 27 adds the lint to it).
- Never run `verify-freshness.py --all`. Set `last_verified` / `juce_version` only on docs actually verified this milestone.
- Derive versions and counts from repo sources (`.github/juce-version.txt`, CMake FetchContent tags, `modules/registry.yaml`, deduplicated PLUGINS.md) and write them with an as-of date.
- Cite memory by slug, never by absolute path. Never copy memory text verbatim. No secrets (team ID, signing identity, emails) in the public repo.
- Re-verify every audit row before acting on it and record it as confirmed / refuted / changed. Locate text by token with a hit-count gate, not by line number.

### Phase 26: Index & Discovery Repair
**Goal**: Stage agents receive research again. The index rebuilds completely, discovery and injection return ranked results without crashing, and known-wrong docs are fenced off before injection switches back on.
**Depends on**: Nothing (first v1.6 phase; v1.5 shipped)
**Requirements**: TOOL-01, TOOL-02, TOOL-03, TOOL-04, TOOL-05, TOOL-06, TOOL-07, TOOL-09
**Success Criteria** (what must be TRUE):
  1. `inject-context.py --stage 2 --agent dsp-agent --plugin O-ParametricEQ` exits 0 with a non-empty `<research_context>` and no "Context injection failed" on stderr. `discover-resources.py --stage 2 --role dsp` no longer raises `KeyError`. A doc whose `plugins:` lists the target plugin outranks an otherwise-tied doc, and two consecutive runs return the same order.
  2. All 17 docs in the audit's Category 1 table carry `status: needs-fix`, landed in the same commit that re-enables discovery or earlier. None appears in any discovery output. `superseded` docs are excluded, and `stale` / `historical` / `snapshot` docs rank below otherwise-equal `current` docs.
  3. With a deliberately invalid fixture doc present, the generator skips it, names it on stderr and still writes the index. On the real tree, the indexed count equals the number of indexable `research/` docs (`i18n-zh-hans-localization` and `O-Contrabass-bass-waveguide-stability` fixed). A no-op regeneration leaves `.claude/resource-index.json` byte-identical.
  4. Schema 1.1.0 (`status`, `superseded_by`, `stale_reason`, `plugins`, `promoted_from`, `last_verified`, `juce_version`, plus domains licensing / ci / testing / i18n / accessibility / host-quirks) is the validator's only contract. The validator exits 2 on a fixture with a bad domain, a 501-character summary and a mixed-case keyword. It accepts `type: reference` and `domain: licensing`. The generator copies the new fields into the index. Writes to `.md` files outside `<root>/research/` trigger no research hook.
  5. `verify-freshness.py` reports 8.0.15, read from `.github/juce-version.txt`, and `--all` refuses to stamp. The single corpus-check command exits 0 on the tree and non-zero when any one of its checks is broken. It runs the validator over all docs, runs the generator with stderr visible, runs the discovery smoke test and asserts the indexed count.
**Plans:** 9/9 plans complete (serial, waves 1–9; 26-08 and 26-09 are gap closure)

Plans:
**Wave 1**
- [x] 26-01-PLAN.md — Schema 1.1.0 single contract: shared `research_frontmatter.py`, schema-driven validator (exit 2, root-scoped hook), per-doc skip-and-report generator (`--root`, byte-identical no-op), fixtures

**Wave 2** *(blocked on Wave 1 completion)*
- [x] 26-02-PLAN.md — Fence part 1: `status: needs-fix` on 15 Category 1 docs (4 replace `stale`, 11 insert), each audit row re-verified

**Wave 3** *(blocked on Wave 2 completion)*
- [x] 26-03-PLAN.md — Fence part 2 + D-10: fix `i18n-zh-hans-localization` and `O-Contrabass-bass-waveguide-stability`, flag the last 2 Category 1 docs (17/17, 88 indexed)

**Wave 4** *(blocked on Wave 3 completion)*
- [x] 26-04-PLAN.md — Corpus check v1 (`check-research-corpus.sh` CHECKs 1–5 + frozen 13-entry baseline) and `verify-freshness.py` pin-from-file with `--all` disarmed

**Wave 5** *(blocked on Wave 4 completion)*
- [x] 26-05-PLAN.md — Discovery re-enabled: `.get` defaults + needs-fix/superseded exclusion in one edit, plugin boost +0.3, demotion ×0.5, D-07 sort, ranking fixtures

**Wave 6** *(blocked on Wave 5 completion)*
- [x] 26-06-PLAN.md — Injection: D-11 status tags, second exclusion fence, `--root`, D-12 loud per-doc skip with exit 0

**Wave 7** *(blocked on Wave 6 completion)*
- [x] 26-07-PLAN.md — Corpus check v2 (smoke, 20-query exclusion sweep, determinism, fixture ranking + tags) and `--self-test` negative controls

**Wave 8** *(gap closure, blocked on Wave 7 completion)*
- [x] 26-08-PLAN.md — Gap closure (CR-01, WR-04): impossible frontmatter date skipped and named instead of crashing the generator and validator, regen hook exits 2 on generator failure, gate CHECK 2/4 coverage + self-test S12–S14

**Wave 9** *(gap closure, blocked on Wave 8 completion)*
- [x] 26-09-PLAN.md — Gap closure (CR-03): generator pre-flight (PyYAML import, schema `check_schema`) and a no-doc-indexed backstop exit 1 and keep the index, so a systemic failure reaches Claude through the regen hook's exit 2; `Files skipped` label; gate CHECK 4 coverage + self-test S15–S16

**Cross-cutting constraints:** <!-- gsd:generated -->
- discover-resources.py is not touched by this plan and still exits non-zero with KeyError: 'stages'.

**Parallelism**: Serial, single owner. Every file is shared tooling: `.claude/scripts/{generate-resource-index,discover-resources,inject-context,verify-freshness}.py`, `.claude/hooks/regenerate-manifest.py`, `.claude/hooks/validators/validate-research-frontmatter.py`, `.claude/resource-index.schema.json`. Schema, validator and generator change in the same commit.
**Commit notes**: Name each tooling file in the pathspec. Include `.claude/settings.json` only if a hook entry actually changes. Insert the `needs-fix` flags line by line into the 17 Category 1 docs (zero-deletion numstat), in or before the discovery re-enable commit. Keep fixture docs where the generator does not scan them, so they are never indexed or committed into `research/`.

### Phase 27: Corpus Contract & Lint Baseline
**Goal**: The corpus has a written contract and a report-only drift-guard lint that provably catches the audit's known defects. Every later wave then has a trustworthy acceptance check, pinned before any positives are removed.
**Depends on**: Phase 26 (schema 1.1.0 fields, shared parsing, corpus-check command)
**Requirements**: TOOL-08, LINT-01, LINT-02, LINT-03
**Success Criteria** (what must be TRUE):
  1. `research/README.md` exists and stays out of the index. It documents the frontmatter fields and `status` values. It gives the banner template (directly under the H1, before the first `##`), the "Corrected" callout and the per-line suppression syntax (mandatory reason). It sets the citation rules: memory by slug and never absolute paths, repo paths, pin files, external URL + fetch date or `[UNVERIFIED]`. Its hub table reserves anchor IDs for the three Phase 28 hubs.
  2. `research-lint.py` (rules as data in `research-lint-rules.yaml`), run against fixture commit `8f348be1`, reports at least the audit's known-positive count for every Category 1 pattern rule (e.g. `getLatencySamples` override, default `DryWetMixer`, default-ctor `IIR::Filter`, audio-thread `Coefficients::make*`, stock `Synthesiser`, unchunked oversampler). Each count matches an independent `git grep -c` on that commit. `--self-test` passes every rule's bad and good sample, and a suppression without a reason is itself reported as an error.
  3. The citation checker reports all three defects in a fixture doc: a nonexistent repo path, a missing memory slug, and `umappp 3.2.0` against the 3.3.2 pin. It reports zero on a clean doc and skips the memory-slug check silently when the memory directory is absent.
  4. The staleness rule flags a doc whose `juce_version` differs from `.github/juce-version.txt` and a doc whose `last_verified` is older than the threshold. It stays quiet on a doc verified today against 8.0.15.
  5. A warn-only baseline lint report for HEAD is saved under `.planning/`, and the lint exits 0 in report mode. The corpus-check command now runs the lint in report mode.
**Plans:** 9/9 plans complete (8 waves; 27-03 and 27-04 run in parallel in wave 3; 27-08 and 27-09 are gap closure)

Plans:
**Wave 1**
- [x] 27-01-PLAN.md — Phase 26 carry-over (D-12): CR-04 (`entry_errors()` resolves `$defs` refs, pre-flight probes every property) and CR-02 (`verify-freshness.py` edits confined to the frontmatter); CHECK 4 R1/R2, CHECK 10, self-test S17–S19; disposition rows updated

**Wave 2** *(blocked on Wave 1 completion)*
- [x] 27-02-PLAN.md — Lint skeleton with rules as data: `latency-override` end to end, D-01/D-02 suppression rules, banner / callout / anchor / memory-citation forms, reserved hub anchor registry

**Wave 3** *(blocked on Wave 2 completion)*
- [x] 27-03-PLAN.md — `research/README.md` corpus contract (TOOL-08), checked against the lint's `--list-anchors` and `--list-rules`
- [x] 27-04-PLAN.md — The other seven Category 1 pattern rules and the `8f348be1` fixture-commit test (counts ≥ audit and equal to an independent `git grep`, negative controls)

**Wave 4** *(blocked on Wave 3 completion)*
- [x] 27-05-PLAN.md — Citation checker (LINT-02): repo paths, memory slugs (silent skip when the memory directory is absent), dependency versions against pins; SC3 fixtures

**Wave 5** *(blocked on Wave 4 completion)*
- [x] 27-06-PLAN.md — Staleness rules (LINT-03): `juce-version-stale`, `age-stale` (180 days), `never-verified`, plus `banner-mismatch` and `superseded-target-missing`; SC4 fixtures

**Wave 6** *(blocked on Wave 5 completion)*
- [x] 27-07-PLAN.md — Corpus check CHECK 11 (README contract) and CHECK 12 (lint in report mode), self-test S20–S26, warn-only HEAD baseline under `.planning/`

**Wave 7** *(blocked on Wave 6 completion)*
- [x] 27-08-PLAN.md — Gap closure: CR-01 (`coeffs-make-rt` exempts legacy `IIRCoefficients`), CR-02 (caveats accept only fix evidence), WR-02 (fixture-commit proof asserts severity and negative rows); README rule rows updated

**Wave 8** *(blocked on Wave 7 completion)*
- [x] 27-09-PLAN.md — Gap closure: re-run the HEAD baseline with its delta pinned to the rule fix, record dispositions for all 12 review findings, full regression
**Parallelism**: The first plan fixes the suppression and anchor-ID syntax. After that, two plans may run in parallel on disjoint new files: (a) the README contract, and (b) `.claude/scripts/research-lint.py` + `research-lint-rules.yaml` + citation and staleness rules. The corpus-check update lands after (b).
**Commit notes**: `git add` each new file explicitly (README, lint script, rules YAML, test fixtures) and confirm with `git show --stat`. Name the corpus-check script change individually.

### Phase 28: Hub Docs
**Goal**: RT-safety traps, AGPL licensing and dependencies, and host/format quirks each have one canonical, source-verified home with stable anchors. Corrections and gap docs link to it instead of re-explaining.
**Depends on**: Phase 27 (contract, anchor scheme, citation checker, lint rule IDs)
**Requirements**: HUB-01, HUB-02, HUB-03
**Success Criteria** (what must be TRUE):
  1. `research/juce8-realtime-safety-traps.md` has one anchored entry per HUB-01 trap (8 entries). Each entry has symptom, wrong, right, detection gate, per-plugin open/fixed matrix, lint regex and memory slug. Each cites the JUCE 8.0.15 symbol and file in `~/JUCE` it was verified against, noting the two NE-patched VST3 files. Every rule in `research-lint-rules.yaml` points at an existing hub anchor.
  2. `research/agpl-licensing-dependencies.md` states the AGPL-3.0 position and PWYW context. It lists permitted dependencies: SAF per-module licences read from source headers (resolving the `saf_sofa_reader` ISC vs GPLv2 disagreement), VST3 SDK MIT, JUCE licence tiers, and Essentia/IEM as now usable. It records JUCE 8.0.16/8.0.17 as a deferred decision and labels legal conclusions as project position, not advice.
  3. `research/host-format-quirks.md` covers Logic surround (named formats only, 7.1 device order vs buffer order), sidechain (AU unrouted key bus = silence, base-bypass leak), Dorico keyswitch / NE behaviour (including live mid-note NE dropped), VST3 nested parameter writes and AU cache behaviour. Every entry carries a memory slug or repo-path citation.
  4. All three hubs pass the validator, citation checker and lint with 0 errors. The README hub table lists their final anchors, and the corpus-check command exits 0.
**Plans**: 4/4 plans complete
- [x] 28-01-PLAN.md
- [x] 28-02-PLAN.md
- [x] 28-03-PLAN.md
- [x] 28-04-PLAN.md
**Parallelism**: Three agents in parallel, one new hub file each. The RT-hub agent also owns the hub-anchor fields of `research-lint-rules.yaml`. Only the orchestrator edits the README hub table, after all three hubs land.
**Commit notes**: Each agent adds and commits only its own hub file. At wave close the orchestrator commits README + rules YAML + `resource-index.json` / `frontmatter-issues.txt`. Hubs carry rules and fixes only. Evidence logs stay in memory.

### Phase 29: Correction Pass by Cluster
**Goal**: Every existing research doc tells the truth: wrong code fixed in place, facts aligned with the repo, stale and pre-build docs bannered with what actually shipped, and every doc carrying valid frontmatter. Each file gets a single pass.
**Depends on**: Phase 27 (fixture-pinned lint baseline recorded before positives are removed), Phase 28 (hub anchors to link to)
**Concurrency**: May run concurrently with Phases 30, 31 and 32. They only create new files and never edit existing docs.
**Requirements**: FIX-01, FIX-02, FIX-03, FIX-04, FIX-05, FIX-06, STAT-01, STAT-02, STAT-03
**Success Criteria** (what must be TRUE):
  1. No doc still carries `status: needs-fix`. Every Category 1 snippet is either corrected in place under a "Corrected" callout, with a record of compiled-against-8.0.15 vs illustrative, or replaced by a pointer to shipped code (path + grep token). `research-lint.py --report` shows 0 non-allowlisted errors on every corrected doc.
  2. Every JUCE-version, pluginval, dependency-pin, module-version and plugin-count hit is classified in the plan summaries as historical / current claim / instruction, with no bulk replace. `git diff 8f348be1 -- research | grep '^-.*8\.0\.4'` lists only lines reclassified as current claims.
  3. All domain corrections are in place, and the citation checker is green on every touched doc:
     - Licensing docs (flucoma, SAF, spatial, per-grain, plugin-development-without-juce, licensing-distribution) drop pre-AGPL advice and link to HUB-02 anchors.
     - ML docs state umappp 3.3.2, ANIRA 2.1.0 FetchContent + ORT 1.19.2 with Contents/Frameworks embedding, and the real O-Texture inference path.
     - The Dorico doc states note-expression 1.1.2 with 13 consumers and the mid-note NE limitation.
     - Spatial docs carry the Logic 7.1 / device-order measurements and DBAP for irregular arrays.
     - The WebView canonical example shows `withBackend(webview2)` + `withUserDataFolder()`, with the `emitEventIfBrowserIsVisible` thread-safety claim marked unverified.
  4. Every pre-build, superseded or stale doc has a `status` value, a banner directly under the H1 and an "As built" section. `microtonality-comprehensive-database` is `superseded`, with forward links. Every market/competitor doc is `status: snapshot` with an as-of date and no new market content.
  5. Every research doc passes the validator, including the 13 with no frontmatter and the 2 partial ones. The regenerated index covers 100% of indexable docs, and the corpus-check command exits 0.
**Plans:** 32/32 plans complete (wave 1: 29-01; wave 2: 29-02..29-23 in parallel, 22 sub-cluster plans; wave 3: 29-24; gap closure 29-25..29-28; gap closure 2: 29-29, then 29-30; gap closure 3: 29-31, then 29-32 — planned)

Plans:
- [x] 29-25-PLAN.md
- [x] 29-26-PLAN.md
- [x] 29-27-PLAN.md
- [x] 29-28-PLAN.md
- [x] 29-29-PLAN.md — Gap closure 2: GWR-06 version attribution (8.0.11), GWR-01/02/04/05 hardening fixes, each run against JUCE 8.0.15 with negative controls
- [x] 29-30-PLAN.md — Gap closure 2: 11 gap-review dispositions (open: 0), committed fix-text assertions for every gap fix, phase gates re-run
- [x] 29-31-PLAN.md — Gap closure 3: G2CR-01 (RMSDetector / GainSmoother re-prepare NaN) and G2WR-03 (non-positive block size), each run against JUCE 8.0.15 on the real fences with negative controls
- [x] 29-32-PLAN.md — Gap closure 3: 10 round-2 review dispositions (41 findings, open: 0), widened ledger id pattern, phase gates re-run

**Wave 1**
- [x] 29-01-PLAN.md — Carry-over fixes (WR-05/WR-06 caveats + stricter self-test + S31/S32, IN-03/IN-08 hub rows, dispositions), then frozen manifest, D-32 fact hit list and the shared per-plan gate

**Wave 2** *(blocked on Wave 1 completion; disjoint files per the manifest)*
- [x] 29-02-PLAN.md — 1a: fft-artifact, fft-processing, spectral-sequencer, spectral-toolbox (latency overrides, FreqPulse as-built)
- [x] 29-03-PLAN.md — 1b: delay, dynamics, parametric EQ (DryWetMixer, IIR, latency, oversampler, coefficients, biquad trap)
- [x] 29-04-PLAN.md — 1c: click prevention, reverb, custom FFT, freeze (D-09 checks, D-29 traps, reverb-unit pointer)
- [x] 29-05-PLAN.md — 1d: chorus, tremolo, detuning, spectral transient shaper (full claim-check)
- [x] 29-06-PLAN.md — 1e: glitch family, tape-stop plan, circuit modelling, gain-staging textbook
- [x] 29-07-PLAN.md — 1f: stutter family (dead paths, coefficient dispositions, README frontmatter)
- [x] 29-08-PLAN.md — 2a: O-Contrabass stability + body acoustics, flute waveguide (shipped-code pointers)
- [x] 29-09-PLAN.md — 2b: bass, FM (O-simpleFM as-built), mallet, commercial physical modelling
- [x] 29-10-PLAN.md — 2c: wavetable family (ADSR trap, 3D-geometry frontmatter, O-Prism / O-IntonationPad as-built)
- [x] 29-11-PLAN.md — 2d: O-Bowed / O-Reed / O-Contrabass syntheses, bow-friction model, acoustics docs
- [x] 29-12-PLAN.md — 2e: physical-modelling theory docs (bounded claim-check)
- [x] 29-13-PLAN.md — 2f: voice / formant docs (voice-realism frontmatter, JUCE-heavy claim-check)
- [x] 29-14-PLAN.md — 3a: WebView (canonical example, Known traps, count, emitEvent [UNVERIFIED])
- [x] 29-15-PLAN.md — 3b: licensing spokes, framework-updates + repo audit (historical), zh-Hans, coverage-audit snapshot
- [x] 29-16-PLAN.md — 4a: Dorico doc, Logic 7.1 / named formats, DBAP, spatial briefs as-built
- [x] 29-17-PLAN.md — 4b: SAF / per-grain licences via the hub, spatial granular, spatial market snapshot
- [x] 29-18-PLAN.md — 4c: ambisonics encoding + binaural deep dives
- [x] 29-19-PLAN.md — 4d: microtonality dedupe (database superseded), implementation-juce, theory, commercial snapshot
- [x] 29-20-PLAN.md — 5a: ML pins (umappp 3.3.2, ANIRA 2.1.0 + ORT 1.19.2 + Frameworks), O-Texture path, ML briefs
- [x] 29-21-PLAN.md — 5b: FluCoMa (Essentia, nanoflann), concatenative docs as-built, neural survey
- [x] 29-22-PLAN.md — 5c: generative plan-unbuilt, granular update frontmatter + as-built, granular survey, generative reference
- [x] 29-23-PLAN.md — 6: nine market snapshots (six new frontmatter blocks)

**Wave 3** *(blocked on Wave 2 completion)*
- [x] 29-24-PLAN.md — Orchestrator: baseline shrink, one index regeneration, full corpus check, SC2 diff mapping, commit-ownership check, merged tables, SC1-SC5 evidence
**Parallelism**: Plan 01 writes an ownership manifest under `.planning/` that assigns every existing `research/` file to exactly one cluster. Then six agents run in parallel on disjoint clusters:
  1. effects / latency / spectral / glitch / stutter
  2. synthesis / physmod / wavetable / voice
  3. platform / WebView / licensing / framework / repo-audit / i18n-zh
  4. spatial / microtonal / Dorico, including the microtonality dedupe
  5. ML / granular / concatenative / generative
  6. market snapshots (date stamp + frontmatter only)

  Each agent does every edit type for its own files in one pass. See-also links into another cluster's doc, or into a new gap doc, go to that cluster's link-request list under `.planning/` for Phase 33 to apply.
**Commit notes**: Each cluster commits `git commit -- research/<named files>` with only its manifest files. Verify with `git show --stat` against the manifest. The orchestrator commits the index/issues files once per wave.

### Phase 30: Promoted Plugin Research
**Goal**: Seven techniques proven in shipped plugins exist as plugin-agnostic research docs, with traceable provenance and as-built rather than pre-build numbers.
**Depends on**: Phase 27 (citation checker), Phase 28 (hub anchors)
**Concurrency**: May run concurrently with Phases 29, 31 and 32 (create-only).
**Requirements**: PROM-01, PROM-02, PROM-03, PROM-04, PROM-05, PROM-06, PROM-07
**Success Criteria** (what must be TRUE):
  1. Seven new docs exist: adaptive grain length, band-limited mipmap + polyphase reader, spectral diffusion freeze, audio-rate pulsar grains, generative spatial trajectories, `grain-engine` as built, and live-input + sample-based polyphonic granular. Each has `plugins:`, `status` and a `promoted_from: <path>@<sha>` for which `git cat-file -e <sha>:<path>` succeeds.
  2. Each doc's numbers and "As built" section come from the source SUMMARY's Deviations, naming plugin + version, not from pre-build RESEARCH targets. The `grain-engine` doc records actual per-consumer adoption verified against plugin CMake/source.
  3. The adaptive-grain-length doc cites Nielsen (DAFx26) by title, authors and DOI. `git log --all -- '*nielsen-dafx26.txt'` is empty, and no passage is copied from the paper.
  4. No commit in this phase touches `plugins/`, so the plugin-local originals are unchanged. All seven docs pass the validator, citation checker and lint with 0 errors, and each runs 150–400 lines (hard ceiling 600).
**Plans:** 12/12 plans complete in D-36's three waves. D-36 wave 1 = execution wave 1 (30-01). D-36 wave 2 = execution waves 2-5: batches of at most 3 agents (D-36 concurrency cap), enforced by `depends_on` batch edges so `/gsd-execute-phase` honours the cap. D-36 wave 3 = execution wave 6 (30-12). PROM-07 is read by three source-digest plans (30-08..30-10) and written by one doc plan (30-11); the user accepted that plan count on 2026-11-19 as an amendment to the 30-CONTEXT discretion clause.

Plans:
**Execution wave 1 — D-36 wave 1**
- [x] 30-01-PLAN.md — Pin, CHECK 14 (`promoted_from` resolves) + S33/S34, source manifest, phase test script; shared doc protocol

**Execution wave 2 — D-36 wave 2, batch 2a** *(blocked on 30-01; max 3 agents)*
- [x] 30-02-PLAN.md — PROM-01 adaptive grain length via extrema sampling (DAFx26 citation, no paper text)
- [x] 30-03-PLAN.md — PROM-02 band-limited mipmap + polyphase reader
- [x] 30-07-PLAN.md — PROM-06 `grain-engine` module as built, adoption re-derived from CMake at the pin

**Execution wave 3 — D-36 wave 2, batch 2b** *(batch edges on 30-02, 30-03, 30-07; max 3 agents)*
- [x] 30-04-PLAN.md — PROM-03 spectral diffusion freeze
- [x] 30-05-PLAN.md — PROM-04 audio-rate pulsar grains
- [x] 30-06-PLAN.md — PROM-05 generative spatial trajectories

**Execution wave 4 — D-36 wave 2, batch 2c** *(batch edges on 30-04, 30-05, 30-06; max 3 agents)*
- [x] 30-08-PLAN.md — PROM-07 digest A: live-input engine design and stage 2
- [x] 30-09-PLAN.md — PROM-07 digest B: sample-based instrument design and stage 2
- [x] 30-10-PLAN.md — PROM-07 digest C: stage 4 DSP changes and as-built facts

**Execution wave 5 — D-36 wave 2, batch 2d** *(data dependencies on 30-03, 30-07 and the three digests)*
- [x] 30-11-PLAN.md — PROM-07 live-input and sample-based polyphonic granular design doc, from the three digests (sibling links requested for 30-12, D-37)

**Execution wave 6 — D-36 wave 3** *(blocked on every doc plan)*
- [x] 30-12-PLAN.md — Orchestrator: sibling links, 30-LINK-REQUESTS.md, one index commit, full phase gates, SC1-SC4 evidence
**Parallelism**: 2–3 agents split the seven docs, e.g. granular family (PROM-01, -02, -04, -06, -07) and spectral/spatial (PROM-03, -05). Create-only: agents never edit existing docs. Cross-links go to the link-request list for Phase 33.
**Commit notes**: `git add research/<new-file>.md` explicitly for each doc. Never stage the untracked plugin files (`nielsen-dafx26.txt`, the O-GranulatorInstrument `gate-report.json`). Read plugin-local sources at a pinned SHA. Never write back-links into `plugins/`.

### Phase 31: DSP Technique Gap Docs
**Goal**: The DSP families the suite relies on, and the plugins that have no research anywhere, get grounded technique docs distilled from shipped code, modules and memory.
**Depends on**: Phase 27 (citation checker), Phase 28 (RT-safety and host-quirks hub anchors)
**Concurrency**: May run concurrently with Phases 29, 30 and 32 (create-only).
**Requirements**: DSP-01, DSP-02, DSP-03, DSP-04, DSP-05, DSP-06, DSP-07, DSP-08, DSP-09
**Success Criteria** (what must be TRUE):
  1. New docs cover all nine DSP topics. DSP-01 may span up to three docs (mid/side, sidechain, Linkwitz-Riley multiband). Each doc's `plugins:` names the suite plugins it covers. Together they cover O-Comp, O-MultiBandCompressor, O-AnalogEQ, O-MicrotonalSampler, O-simpleSubtractive, O-simpleAdditive, O-simpleSampler, O-simpleBeatmaker and O-simplePhysicalModelSynth.
  2. Each doc names its repo sources (module / plugin source paths) on the first screen. The citation checker is green: every repo path resolves, every memory slug exists, every version matches its pin, and every external fact carries a URL + fetch date or `[UNVERIFIED]`.
  3. RT traps are linked to hub anchors, not re-explained. The voice-allocation doc links the `Synthesiser` voice-steal entry and describes the WtSynthesiser port. The sidechain material links the host-format-quirks sidechain anchor. The lint reports 0 errors.
  4. Each doc runs 150–400 lines (hard ceiling 600) and passes the validator, and the corpus-check command exits 0.
**Plans:** 19/19 plans complete: 17 executed in D-25's three waves, plus 2 gap-closure plans (31-17, 31-18) from 31-VERIFICATION.md (gaps_found 8/11). D-25 wave 1 = execution waves 1-2 (31-01, then 31-01b; split for the context budget). D-25 wave 2 = execution waves 3-7: batches of at most 3 agents, enforced by `depends_on` batch edges. D-25 wave 3 = execution wave 8 (31-16). DSP-05 is read by three source-digest plans (31-07, 31-12, 31-13) and written by one doc plan (31-14), under the 31-CONTEXT discretion clause.

Plans:
**Execution wave 1 — D-25 wave 1**
- [x] 31-01-PLAN.md — Pin, versions and tags at the pin, phase test script; shared doc protocol and planner decisions PD-1..PD-14

**Execution wave 2 — D-25 wave 1, continued** *(blocked on 31-01)*
- [x] 31-01b-PLAN.md — Source manifest at the pin: candidates verified/dropped, per-doc sources, lead corrections, technique introductions, DSP-05 digest split

**Execution wave 3 — batch 2a, dynamics / stereo** *(blocked on 31-01 and 31-01b; max 3 agents)*
- [x] 31-02-PLAN.md — DSP-01a Linkwitz-Riley multiband crossovers
- [x] 31-03-PLAN.md — DSP-01b sidechain routing and detector filtering (host- sidechain anchors)
- [x] 31-04-PLAN.md — DSP-01c mid/side processing (sixteen candidates, gain-law survey)

**Execution wave 4 — batch 2b** *(batch edges on 31-02..31-04; max 3 agents)*
- [x] 31-05-PLAN.md — DSP-07 metering ballistics (as-built survey; true-peak and LUFS not built)
- [x] 31-06-PLAN.md — DSP-08 analog EQ modelling (module variant, analog-eq-unit RT defect)
- [x] 31-07-PLAN.md — DSP-05 digest A: O-MicrotonalSampler

**Execution wave 5 — batch 2c, synthesis** *(batch edges on 31-05..31-07; max 3 agents)*
- [x] 31-08-PLAN.md — DSP-02 virtual-analog oscillators (PolyBLEP)
- [x] 31-09-PLAN.md — DSP-03 ZDF/TPT SVF with bounded self-oscillation (ladder not built)
- [x] 31-10-PLAN.md — DSP-04 additive partial bank

**Execution wave 6 — batch 2d** *(batch edges on 31-08..31-10; max 3 agents)*
- [x] 31-11-PLAN.md — DSP-09 Karplus-Strong and simple physical models
- [x] 31-12-PLAN.md — DSP-05 digest B: O-simpleSampler
- [x] 31-13-PLAN.md — DSP-05 digest C: O-simpleBeatmaker

**Execution wave 7 — batch 2e, instruments / voicing** *(data dependencies on the three digests; batch edges on 31-11..31-13)*
- [x] 31-14-PLAN.md — DSP-05 sampler / beatmaker design doc from the three digests (DSP-05 boundary and precision edges authored)
- [x] 31-15-PLAN.md — DSP-06 voice allocation, WtSynthesiser port, per-note control comparison (rt-stock-synthesiser link)

**Execution wave 8 — D-25 wave 3** *(blocked on every plan)*
- [x] 31-16-PLAN.md — Orchestrator: sibling links, 31-LINK-REQUESTS.md, one index commit, full phase gates, SC1-SC4 evidence, closed ledgers

**Gap closure, execution wave 1**
- [x] 31-17-PLAN.md — Doc fixes: additive tilt maximum (91.2 dB), sampler polyphony-cap boundary plus open item, voice-allocation links, analog-EQ citation inside Sources, IN-01..IN-03 (WR-02..WR-05)

**Gap closure, execution wave 2** *(blocked on 31-17)*
- [x] 31-18-PLAN.md — Gate hardening: GIT_* stripped with decoy isolation case (CR-01), targeted negctl plus a control per predicate and a mutation sweep (WR-01), body-URL-in-Sources (WR-05), git-log checks (WR-06), dispositions
**Parallelism**: 2–3 agents by family. Create-only.
  - dynamics / stereo / metering: DSP-01, DSP-07, DSP-08
  - synthesis: DSP-02, DSP-03, DSP-04, DSP-09
  - instruments / voicing: DSP-05, DSP-06
**Commit notes**: `git add` each new doc explicitly. Do not edit existing docs. Queue see-also requests for Phase 33.

### Phase 32: Infrastructure Docs
**Goal**: Cross-cutting engineering knowledge (CI/signing, test gates, preset migration, French i18n, JUCE 9/CLAP, accessibility) lives in `research/` as a public, linkable projection of memory and the enforcing files.
**Depends on**: Phase 26 (new `domain` values), Phase 27 (citation checker), Phase 28 (licensing and host-quirks hubs)
**Concurrency**: May run concurrently with Phases 29, 30 and 31 (create-only).
**Requirements**: INFRA-01, INFRA-02, INFRA-03, INFRA-04, INFRA-05, INFRA-06
**Success Criteria** (what must be TRUE):
  1. Six new docs exist, using the new `domain` values (ci, testing, i18n, accessibility, ...). All are indexed and pass the validator, citation checker and lint with 0 errors.
  2. The CI/signing doc links the enforcing files (`.github/workflows/*`, CLAUDE.md, the publish skill) for tag glob, runner image, signing ladder and notary failures instead of restating their steps. A grep of the doc finds no team ID, signing identity or email address.
  3. The test/gate methodology doc is a map in which every row is gate type → one-line rule → memory slug. Every slug resolves, and no memory paragraph is copied.
  4. The preset/state doc covers preset-manager hooks, per-param version gates, ValueTree type loss and skew, with module/file citations. The French i18n doc covers lint, glossary and width budgets and links its zh-Hans counterpart.
  5. The JUCE 9/CLAP doc is an evaluation only: what shipped, what is missing, migration cost and unknowns, each external fact with URL + fetch date. It recommends no migration this milestone. The accessibility doc is a bannered stub with the current state of WebView plugin editors and open questions, naming the VoiceOver/Narrator probe as the next step.
**Plans:** 9/9 plans complete. D-28 wave 1 = execution waves 1-2 (32-01, then 32-02; split for the context budget). D-28 wave 2 = execution waves 3-6 in two lanes, at most two doc plans at once: lane A (no web) 32-03 → 32-04 → 32-05 → 32-06; lane B (web) 32-07 → 32-08. D-28 wave 3 = execution wave 7 (32-09).

Plans:
**Execution wave 1 — D-28 wave 1**
- [x] 32-01-PLAN.md — Pin, manifest (Docs, per-doc Sources, INFRA-02 slug census, Skipped), COVERAGE.md, phase gate skeleton; planner decisions PD-1..PD-16 and the shared doc protocol

**Execution wave 2 — D-28 wave 1, continued** *(blocked on 32-01)*
- [x] 32-02-PLAN.md — Phase gate complete (A2-A8, POSCTL per doc, targeted NEGCTL per predicate) and its mutation sweep

**Execution wave 3 — lane A ∥ lane B** *(blocked on 32-01, 32-02)*
- [x] 32-03-PLAN.md — INFRA-01 CI / signing / notarization link map (lane A)
- [x] 32-07-PLAN.md — INFRA-05 JUCE 9 / CLAP evaluation, no-migration verdict (lane B, web)

**Execution wave 4** *(lane edges on 32-03 and 32-07)*
- [x] 32-04-PLAN.md — INFRA-02 test-gate map, one row per census slug (lane A)
- [x] 32-08-PLAN.md — INFRA-06 accessibility stub: census, JUCE WebView path, probe protocol (lane B, web)

**Execution wave 5** *(lane edge on 32-04)*
- [x] 32-05-PLAN.md — INFRA-03 preset / state / migration with As Built (lane A)

**Execution wave 6** *(lane edge on 32-05)*
- [x] 32-06-PLAN.md — INFRA-04 French i18n with As Built, zh-Hans counterpart (lane A)

**Execution wave 7 — D-28 wave 3** *(blocked on every plan)*
- [x] 32-09-PLAN.md — Orchestrator: full gate, one index commit, 32-LINK-REQUESTS.md, sweep and corpus self-test, SC1-SC5 evidence, closed ledgers
**Parallelism**: 2 agents. One writes internally sourced docs (INFRA-01..04). The other writes external-research docs (INFRA-05, INFRA-06), where web research is allowed and the output is an evaluation or stub. Create-only.
**Commit notes**: `git add` each new doc explicitly. Do not edit existing docs. The orchestrator commits the index/issues files once per wave.

### Phase 33: Close-Out & Drift-Guard Enforcement
**Goal**: The refreshed corpus is locked in. Coverage of all 49 plugins is generated and checkable, `status` is required, the lint is strict for every touched doc, and the out-of-research pointers and memory files agree with the corpus.
**Depends on**: Phase 29, Phase 30, Phase 31, Phase 32 (all complete)
**Requirements**: LINT-04, LINT-05, STAT-04, EDGE-01, EDGE-02, EDGE-03, EDGE-04
**Success Criteria** (what must be TRUE):
  1. `generate-coverage-audit.py` regenerates `research/coverage-audit.md` with marker-fenced generated sections; hand-written parts stay byte-identical. It lists 49/49 deduplicated PLUGINS.md plugins, each mapped to ≥ 1 research doc via `plugins:`, with promoted docs reverse-linked via `promoted_from`, and it excludes itself from its own scan. `--check` exits 0 on the committed file and non-zero after a hand edit inside a fenced section.
  2. `status` is required in the schema and validator, and 0 docs are missing it. `research-lint.py --strict` exits 0 for every doc touched since `8f348be1`. The final index regeneration gives indexed count == indexable docs, and the corpus-check command exits 0.
  3. `troubleshooting/patterns/juce8-critical-patterns.md` has one pointer line to the RT-safety hub, with no traps copied in. The spike skill reference `.claude/skills/spike-findings-VST-development/references/vst3-note-expression-dorico.md` no longer presents the cross-block noteId map as built, and its JUCE 8.0.4 references are corrected or marked historical.
  4. Memory files `critical_anira_dylib_distribution` (2.0.3 → 2.1.0) and `pattern_bulk_edit_crlf_universal_newline` (actual CRLF file count) are corrected in place outside git, and nothing from memory is committed.
  5. The `modules/registry.yaml:387` patch citation (8.0.9 → the current note-expression patch) is corrected in the milestone's final commit, which contains only that file and follows a fresh `git status` / `git diff modules/registry.yaml` re-check. If another session still has the file dirty, the fix is recorded as skipped.
**Plans:** 26/26 plans complete, strictly serial (one plan per execution wave, each depending on the one before), grouped by D-18's ten logical waves. 33-12b was split from 33-12 for the context budget and runs as execution wave 13. Work that CONTEXT does not name is listed as scope additions SA-1..SA-3 in 33-MANIFEST `## Scope additions`.

Plans:
**D-18 wave 1 — pin and manifest**
- [x] 33-01-PLAN.md — Pin, Planner decisions PD-1..PD-20, scope additions SA-1..SA-3, phase test harness (classes K, B), census of every queued link request
- [x] 33-02-PLAN.md — Census of the review / memory / drift backlog (PD-17 classification; SA-1 rows tagged), User actions UA-1..UA-6

**D-18 wave 2 — content**
- [x] 33-03-PLAN.md — Lo-fi digest of O-Bitrot and O-Emulator at the pin
- [x] 33-04-PLAN.md — `research/lofi-degradation-console-emulation.md` (D-03), claim-checked and stamped
- [x] 33-05-PLAN.md — D-04 verdict for O-simpleDrumMachine; `research/sample-pad-drum-machine.md` on fail
- [x] 33-06-PLAN.md — Link requests: core granular docs (title fix included)
- [x] 33-07-PLAN.md — Link requests: concatenative, ML, freeze and Phase 30/31 granular docs
- [x] 33-08-PLAN.md — Link requests: instrument physical-modelling and voice docs
- [x] 33-09-PLAN.md — Link requests: synthesis, percussion, envelope, microtonal docs (PolyBLEP correction)
- [x] 33-10-PLAN.md — O-simpleReverb mapping (D-04); dynamics / EQ / mixing links and corrections
- [x] 33-11-PLAN.md — Hub and infrastructure links; RT hub matrix corrections; STACK.md
- [x] 33-12-PLAN.md — D-06 oversampler triage ledger (17 hits)
- [x] 33-12b-PLAN.md — 25 home paths removed from research/ (29 IN-01 content half; scope addition SA-2)
- [x] 33-13-PLAN.md — Review-finding doc fixes; content-wave close and index commit

**D-18 wave 3 — lint fixes that block strict**
- [x] 33-14-PLAN.md — 27 IN-02 banner scope, 27 WR-07 alias, caveat-window residual; deltas triaged
- [x] 33-15-PLAN.md — home-path-absolute rule (SA-3), caveat / ok tightening, fixture-commit proof fails closed

**D-18 wave 4 — status required**
- [x] 33-16-PLAN.md — `status` required in schema and validator (D-09), CHECK 2 / S35, class R

**D-18 wave 5 — strict on**
- [x] 33-17-PLAN.md — `research-lint.py --strict` from rule data (D-05), strict-fail fixture, class S
- [x] 33-18-PLAN.md — CHECK 15 over docs touched since 8f348be1, S36 / S37, strict PostToolUse hook, class H

**D-18 wave 6 — coverage audit**
- [x] 33-19-PLAN.md — `generate-coverage-audit.py` and the regenerated `research/coverage-audit.md` (LINT-05, STAT-04), class C
- [x] 33-20-PLAN.md — CHECK 16, S38 / S39, S7 fixture, README pointer

**D-18 wave 7 — final index and corpus check**
- [x] 33-21-PLAN.md — Final index regeneration and commit; full gate suite; SC1 / SC2 evidence

**D-18 wave 8 — EDGE-01 and EDGE-03**
- [x] 33-22-PLAN.md — RT-hub pointer line; spike reference and SKILL.md corrected; classes E1 / E3; full harness

**D-18 wave 9 — EDGE-02 and memory (no commit of memory)**
- [x] 33-23-PLAN.md — EDGE-02 memories and the six D-16 memories corrected in place
- [x] 33-24-PLAN.md — 32 Part 4 memory rows 1-16; census closed (`--final`)

**D-18 wave 10 — EDGE-04, alone and last**
- [x] 33-25-PLAN.md — registry.yaml patch citation committed alone, or skipped per D-19; closing ledgers
**Parallelism**: Serial, single owner. It touches shared files: schema, validator, lint config, `coverage-audit.md`, the README hub table and cross-cluster see-also edits. This phase also applies the queued link requests from Phases 29–32.
**Commit notes**: Name the spike-skill file and `juce8-critical-patterns.md` individually; never stage `.claude/` wholesale. Memory edits need no commit. EDGE-04 is last and alone: `git commit -- modules/registry.yaml`, only after confirming the diff contains no foreign hunks.

## Progress

**Execution Order:**
26 → 27 → 28 → {29 ∥ 30 ∥ 31 ∥ 32} → 33. Decimal insertions run between their surrounding integers.

| Phase | Milestone | Plans Complete | Status | Completed |
|-------|-----------|----------------|--------|-----------|
| 1-7 | v1.0 | 21/21 | Complete | 2026-02-01 |
| 8-9 | v1.1 | 4/4 | Complete | 2026-02-02 |
| 10-13 | v1.2 | 12/12 | Complete | 2026-02-06 |
| 14-17 | v1.3 | 14/14 | Complete | 2026-02-10 |
| 18-22 | v1.4 | 13/13 | Complete | 2026-03-07 |
| 23-25 | v1.5 | 16/16 | Complete | 2026-04-27 |
| 26. Index & Discovery Repair | v1.6 | 9/9 | Complete    | 2026-11-17 |
| 27. Corpus Contract & Lint Baseline | v1.6 | 9/9 | Complete    | 2026-11-18 |
| 28. Hub Docs | v1.6 | 4/4 | Complete    | 2026-11-18 |
| 29. Correction Pass by Cluster | v1.6 | 32/32 | Complete    | 2026-11-19 |
| 30. Promoted Plugin Research | v1.6 | 12/12 | Complete    | 2026-11-19 |
| 31. DSP Technique Gap Docs | v1.6 | 19/19 | Complete    | 2026-11-21 |
| 32. Infrastructure Docs | v1.6 | 9/9 | Complete    | 2026-11-21 |
| 33. Close-Out & Drift-Guard Enforcement | v1.6 | 26/26 | Complete    | 2026-11-25 |

**Cumulative:** 25 phases complete, 80 plans complete, 6 milestones shipped. v1.6 adds 8 phases (26-33) and 53 requirements.

---
*Roadmap created: 2026-01-30*
*Last updated: 2026-11-17 -- v1.6 Research Corpus Refresh roadmap created (Phases 26-33, 53/53 requirements mapped)*
