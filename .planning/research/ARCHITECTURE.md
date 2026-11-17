# Architecture Research

**Domain:** Research-corpus refresh for a JUCE 8 plugin suite (docs + research tooling; milestone v1.6)
**Researched:** 2026-11-17
**Confidence:** HIGH. Every integration claim below comes from reading or running the repo's own tooling (`.claude/scripts/*`, `.claude/hooks/*`, `.claude/settings.json`, the schema, the git history of `resource-index.json`). No external sources were needed.

## Headline finding (read first)

**Automated research discovery has been dead since 2026-03-06.** Running `discover-resources.py` or `inject-context.py` today stops with `KeyError: 'stages'`. `score_document()` reads `doc["stages"]`, `doc["agents"]` and `doc["summary"]` without defaults. v1.4 Phase 20 relaxed the frontmatter minimum to 5 fields, and from then on the index held docs without those keys. The git history of the index shows 0 such docs on 2026-02-06 and 24 on 2026-03-06; today 30 of 84 docs lack at least one. `inject_context()` catches the exception, writes `Warning: Context injection failed: 'stages'` to stderr and returns `""`. As a result, all 10 `inject-context.py` call sites have injected **nothing** for 8 months: plugin-workflow stages 1/2/3, plugin-planning stage 0 and improve-milestone. `validate-resource-accountability.py` imports the same `discover()` and fails the same way.

A second problem shows up once the KeyError is fixed: ranking degenerates. No caller passes `--keywords`, and `plugin_name` is "reserved for future use". Every stage-2 dsp doc therefore ties at 0.75 and the cap of 10 is filled **alphabetically**. I simulated this with `.get()` defaults: stage-2 dsp-agent gets `2d-vowel-morph-xy-pad`, `bass-synthesis`, `chorus-modulation-effects`, … for every plugin.

**Implication:** refreshing the corpus has no effect on agents unless the discovery path is repaired in the same milestone. The repair (defaults plus plugin-aware scoring) belongs in the **first** phase.

## Standard Architecture

### System Overview

```
┌──────────────────────── SOURCES OF TRUTH (never restated as authoritative) ─────────────────────┐
│ .github/juce-version.txt   plugins/*/CMakeLists.txt     modules/registry.yaml   PLUGINS.md      │
│ (JUCE pin 8.0.15)          (FetchContent dep pins)      (module versions)       (49 plugins)    │
│                                                                                                 │
│ ~/.claude/projects/…/memory/   (private, unversioned, per-machine)  = authoritative JUCE traps  │
│ plugins/<Name>/.planning/**/RESEARCH.md  (189 files, tracked)       = origin of promoted work   │
└───────────────┬───────────────────────────────┬──────────────────────────────┬──────────────────┘
                │ cited by slug / path          │ checked by lint              │ distilled into
┌───────────────▼───────────────────────────────▼──────────────────────────────▼──────────────────┐
│                         research/  (flat, public, git-tracked)                                  │
│  README.md (NEW: corpus contract, excluded from index by design)                                │
│  HUB docs (NEW): juce8-realtime-safety-traps · agpl-licensing-dependencies · host-format-quirks │
│  SPOKE docs (116 existing, ~70 modified): link to hub anchors instead of re-explaining          │
│  GAP docs (NEW): DSP techniques · promoted plugin research · infra (CI, tests, presets, i18n…)  │
│  coverage-audit.md (MODIFIED → generated output)                                                │
└───────────────┬───────────────────────────────────────────────────────────┬─────────────────────┘
                │ PostToolUse on every research/*.md Write|Edit             │ CI / manual
┌───────────────▼───────────────────────────┐   ┌───────────────────────────▼─────────────────────┐
│ validate-research-frontmatter.py (MOD)    │   │ lint-research.py (NEW) + rules yaml (NEW)       │
│ regenerate-manifest.py → generate-        │   │ generate-coverage-audit.py (NEW)                │
│   resource-index.py (MOD) → resource-     │   │ verify-freshness.py (MOD: pin from file,        │
│   index.json (tracked) + frontmatter-     │   │   no blind --all stamping)                      │
│   issues.txt (tracked)                    │   │ .github/workflows/research-gates.yml (NEW)      │
└───────────────┬───────────────────────────┘   └─────────────────────────────────────────────────┘
                │
┌───────────────▼─────────────────────────────────────────────────────────────────────────────────┐
│ discover-resources.py (MOD: .get defaults, plugin match) → inject-context.py (MOD: status tag)  │
│   → <research_context> in plugin-workflow / plugin-planning / improve-milestone agent prompts   │
│ troubleshooting/patterns/juce8-critical-patterns.md (MOD: pointer to RT hub; 14 agent/skill     │
│   files load it as Required Reading — the one channel that works even when discovery fails)     │
└─────────────────────────────────────────────────────────────────────────────────────────────────┘
```

### Component Responsibilities

| Component | Owns | New / Modified | Notes |
|---|---|---|---|
| `research/README.md` | Corpus contract: frontmatter fields, `status` values, banner template, memory-citation rule, promotion rule, hub table, lint-allow syntax | **NEW** | The generator (`:144`) and both hooks skip README.md, so the contract stays out of the index without special-casing |
| Hub docs (3) | One canonical explanation per cross-cutting fact family, with stable anchor IDs | **NEW** | RT-safety traps (Gap A), AGPL licensing + permitted deps (Gap D), host/format quirks (Logic surround/sidechain, Dorico, VST3 nested param writes) |
| Spoke docs (existing) | Domain technique content; link to hub anchors for traps and licensing | **MODIFIED** (~70) | One pass per file: correction + facts + frontmatter + banner |
| Gap docs | DSP technique gaps (B), promoted plugin research (C), remaining infra (D) | **NEW** (~25) | Flat, kebab-case |
| `generate-resource-index.py` | Index build | **MODIFIED** | Add `status`, `plugins` to `OPTIONAL_FIELDS` |
| `resource-index.schema.json` | Index contract | **MODIFIED** | `DocumentEntry.additionalProperties:false`, so any field the generator copies must be added here or every regen fails validation |
| `validate-research-frontmatter.py` | Write-time check | **MODIFIED** | Its `VALID_TYPES` has 4 values; the schema has 7 (`reference`, `deep-research`, `research-synthesis` are missing). Keyword max is 15 here and 20 in the schema. A hub with `type: reference` would be flagged on every write |
| `discover-resources.py` | Ranking | **MODIFIED** | `.get()` defaults; score `plugins` match on `plugin_name`; deterministic non-alphabetical tiebreak |
| `inject-context.py` | Prompt injection | **MODIFIED** | Show `[SUPERSEDED]` / `[AS-BUILT NOTED]` / `[SNAPSHOT yyyy-mm]` from `status`; mark stale when `juce_version` ≠ pin, not only by age |
| `verify-freshness.py` | Stamping | **MODIFIED** | `DEFAULT_JUCE_VERSION = "8.0.4"` is hardcoded, so read `.github/juce-version.txt` instead. Remove or guard `--all`: blind batch-stamping is how 28 docs ended up "verified 2026-02-06 / 8.0.4" |
| `lint-research.py` + `research-lint-rules.yaml` | Deprecated-pattern, version-drift, staleness and discovery-field checks | **NEW** | Python, alongside the other research tooling in `.claude/scripts/` |
| `generate-coverage-audit.py` | Coverage matrix across the 49 plugins | **NEW** | Inputs: PLUGINS.md rows, research `plugins:` / `origin:` frontmatter, plugin-local RESEARCH.md presence |
| `research-gates.yml` | CI enforcement | **NEW** | Path-filtered `research/**`, `.claude/scripts/**`. Plain Python, no JUCE, no secrets. Same shape as `ui-static-gates.yml`, but a separate file so UI gates stay untouched |
| `juce8-critical-patterns.md` | Required Reading for 14 agents/skills (last edited 2026-01-03) | **MODIFIED** (pointer only) | Add one "Real-time safety: see research/juce8-realtime-safety-traps.md" entry. Do not copy traps in, which would create a second copy |
| Spike skill `references/vst3-note-expression-dorico.md:237` | Dorico NE guidance | **MODIFIED** | It recommends a cross-block noteId map that was never built. Single owner |
| `modules/registry.yaml:387` | 8.0.9 patch citation | **MODIFIED, deferred** | Currently dirty from another session. Do last, as its own path-scoped commit, after re-checking `git status` |
| memory `critical_anira_dylib_distribution` | 2.0.3 → 2.1.0 | **MODIFIED** (outside git) | No commit needed. Any agent can do it; give it to the ML cluster |

## Recommended Project Structure

```
research/
├── README.md                              # NEW — corpus contract (not indexed)
├── coverage-audit.md                      # MODIFIED — generated; "do not hand-edit" header
├── juce8-realtime-safety-traps.md         # NEW hub (Gap A)
├── agpl-licensing-dependencies.md         # NEW hub (Gap D licensing)
├── host-format-quirks.md                  # NEW hub (Gap D host/format)
├── <existing 98 flat docs>.md             # MODIFIED in place — no renames, no moves
├── <new gap docs>.md                      # NEW — flat, kebab-case, e.g. dynamic-eq.md,
│                                          #   multiband-crossovers-linkwitz-riley.md,
│                                          #   band-limited-grain-reader.md, ci-signing-notarization.md
├── glitch-effects/  stutter-effects/      # KEEP as-is (existing families; banners only)
└── wavetable-synthesis-3d-geometry-prototypes/   # KEEP (non-md prototypes)

.claude/scripts/
├── lint-research.py                       # NEW
├── research-lint-rules.yaml               # NEW — rule id, regex, severity, hub anchor, message
├── generate-coverage-audit.py             # NEW
├── discover-resources.py / inject-context.py / generate-resource-index.py / verify-freshness.py  # MODIFIED
.claude/resource-index.schema.json         # MODIFIED
.claude/hooks/validators/validate-research-frontmatter.py  # MODIFIED
.github/workflows/research-gates.yml       # NEW
```

### Structure Rationale

**(1) Cross-cutting infra docs go in `research/`, not `.claude/references/` or `docs/`.**
- The schema hard-codes `DocumentEntry.path` to `^research/.+\.md$`, and the generator only `rglob`s `research/`. A doc anywhere else **cannot be indexed or discovered**.
- `.claude/references/` holds agent operating contracts (`handoff-protocol.md`, `agent-profiles.json`). Those are procedures agents must follow, not domain knowledge.
- `docs/` holds one file (`module-system.md`), user-facing documentation of the repo's own tooling.
- CLAUDE.md says research goes in `research/`. That agrees with the tooling, so there is no tension to resolve.
- **Rule:** if content is a *procedure enforced elsewhere* (tag format, build/install sequence, signing ladder steps), the research doc **links** to the enforcing file (CLAUDE.md, a skill, a workflow) and explains the *why*. It does not restate the steps.

**(4) Keep `research/` flat; group with frontmatter, not directories.**
- Path-agnostic consumers: the generator and discovery tolerate subdirectories (`rglob`, and the schema pattern allows `/`).
- What breaks on a move is the **link graph**: 1,380 `research/<name>.md` references across 529 tracked files (plugin `.planning/`, `.claude/agents`, `coverage-audit.md`, milestone archives). Many of those files belong to plugins other sessions are actively editing.
- A move would also break the plugin-workflow's fixed-path assumptions in historical STATUS/PLAN docs.
- Grouping options instead:
  - the existing `domain` field;
  - a new `plugins:` field;
  - generated tables in `coverage-audit.md`;
  - the hub table in `research/README.md`.
- New families get a filename prefix only where it aids `ls`. Do not invent prefixes for the existing 98 files.
- The 3 existing subdirectories stay; moving them out is the same link-breaking churn.

## Architectural Patterns

### Pattern 1: Hub-and-spoke facts (one explanation, many links)

**What:** Each trap or fact family is explained once in a hub doc under a stable anchor (`## RT-03 IIR::Filter default ctor is first-order {#rt-iir-default-ctor}`). Spoke docs fix their own code inline (minimal correct snippet) and add `> See [RT-03](juce8-realtime-safety-traps.md#rt-iir-default-ctor)` instead of re-deriving the trap. The lint rule for the pattern names the same anchor.
**When:** Any fact that recurs in ≥2 docs: the RT traps (8+ docs), AGPL framing (6 docs), Logic surround (3 docs), WebView2 `withBackend` (2 docs + agents).
**Trade-offs:** Spokes depend on hubs existing first, which forces build order (hubs before the corpus pass). In return, a future JUCE change touches one hub section plus a lint rule instead of 8 docs.

### Pattern 2: Derive, don't restate (code is the source of truth for versions)

**What:** Facts derivable from the repo (JUCE pin, umappp/ANIRA/ORT/nanoflann pins, module versions, plugin count) are never asserted as current truth in prose. Docs either write them as dated snapshots ("as built in O-TextureForge 1.8.0, umappp 3.3.2, 2026-11") or omit them. The lint checks `juce_version` frontmatter against `.github/juce-version.txt` and named dep versions in prose against the FetchContent tags in plugin CMakeLists.
**When:** Always for version numbers and counts ("37 plugins", "7 consumers", "34 of 35 plugins": all three in the audit went stale this way).
**Trade-offs:** The lint needs a small dep → CMake-file map in `research-lint-rules.yaml`. Note that registry `used_by` is itself known to drift (memory `project_eb_garamond_registry_used_by_drift`), so consumer counts should cite "per registry.yaml on <date>", not be linted.

### Pattern 3: Memory is authoritative and private; research is the public projection

**What, for question (2):**
- Memory files (`~/.claude/projects/…/memory/`) are the **authoritative trap ledger**: discovery, evidence, session-specific line numbers. They are unversioned, per-machine, invisible to CI and the Windows box, and outside the public repo.
- Research hubs are the **versioned, public projection**: the rule, the correct code, the JUCE version it was verified against, and the JUCE source location.
- **Direction of truth:** memory → research. When they disagree, memory wins and the research doc is fixed (PROJECT.md decision). New traps are recorded in memory first (that is where sessions write). A hub section is added when a trap affects code a research doc would recommend.
- **Citation format:** cite by **slug**, never by absolute path. Absolute paths embed the username in a public repo and break on Windows. Use inline `Source: memory \`critical_iir_filter_default_ctor_is_first_order\``, plus a hub frontmatter list `memory_refs: [slug, …]`.
- **Lint:** checks that each `memory_refs` slug exists **when the memory dir is present** and skips silently in CI. A report-only "coverage" check lists `critical_*` slugs no hub cites, so new traps surface instead of drifting.
- **No duplication:** hubs carry the rule and the fix. Evidence logs, gate numbers and session narrative stay in memory, so neither copy goes stale against the other.

### Pattern 4: Promote by distillation with a forward provenance link

**What, for question (3):**
- A promoted doc is a **plugin-agnostic technique doc** (math, verified numbers, pitfalls, then a "## As built" section naming plugin + version + commit). It is not a copy of the milestone RESEARCH.md, which is scoped to that milestone's success criteria and gates.
- Frontmatter: `origin: [plugins/O-GrainScatter/.planning/improvements/band-limited-reader/RESEARCH.md]`, `origin_commit: <sha at promotion>`, `plugins: [O-GrainScatter, O-ReverseDelay]`.
- Link `research-scripts/` in place; don't copy numbers that the scripts regenerate.
- **Forward links only:** do not edit the plugin-local RESEARCH.md to add a back-pointer. That would put commits into `plugins/<Name>/` trees owned by other in-flight sessions and break the "research/ + .claude/ only" commit scope.
- Back-links are **computed**: `generate-coverage-audit.py` reverse-indexes `origin:` and lists "promoted to research/X" per plugin.

**Trade-offs:** Someone reading the plugin file won't see the promotion; the coverage audit is the lookup. That is acceptable, since plugin-local files are historical records.

**Hard rule:** `nielsen-dafx26.txt` is an untracked full-text copy of a third-party DAFx26 paper, including the author's e-mail. Never commit it or paste from it. Cite the paper (title, proceedings, year) in the promoted doc.

### Pattern 5: Status as data, banner as rendering

**What:** Frontmatter `status: current | as-built-noted | superseded | snapshot | plan-unbuilt`, plus `superseded_by:` when applicable. The banner is a 1–3 line blockquote **immediately after the H1, before the first `##`**. `inject-context.extract_content()` takes the pre-`##` preamble as the first section, so a banner placed there is injected along with the doc, and one placed lower is not. The generator copies `status` into the index, and `inject-context` prefixes supplementary mentions (which only carry title + summary) with the status tag.
**When:** Every Category 3 doc (plans and briefs), every market snapshot (`snapshot`, date in banner), superseded docs (framework-updates-2026-07, the early i18n-zh plan).
**Trade-offs:** It adds schema, generator and validator fields, but those three must be edited in Phase A anyway.

## Data Flow

### Write-time flow (every research edit, by any agent)

```
Write/Edit research/**/*.md
   ├─► validate-research-frontmatter.py   (exit 1 = non-blocking error surfaced to the agent)
   └─► regenerate-manifest.py → generate-resource-index.py (full rescan, tempfile + os.replace)
          ├─► .claude/resource-index.json      (TRACKED, timestamp changes on every run)
          └─► .claude/frontmatter-issues.txt   (TRACKED, non-atomic open('w'))
```

The full rescan makes the final index correct regardless of agent ordering, and `os.replace` makes concurrent regenerations safe from torn JSON. The cost is that **both tracked files are dirty after every research edit by every agent**. They are a shared-file hotspot (see build order).

### Read-time flow (after repair)

```
skill (plugin-workflow / plugin-planning / improve-milestone)
   → inject-context.py --stage N --agent X --plugin P
       → stage pattern file (troubleshooting/patterns/stage-N-patterns.md, ≤2,500 tokens)
       → discover(): score = stage 0.4 + role 0.35 + keyword 0.25 [+ plugins∋P boost — NEW]
       → primary: preamble (H1 + banner) or first section, ≤800 tokens each; supplementary: title + summary [+ status tag — NEW]
   → <research_context> (≤4,000 tokens) in the agent prompt
```

### Drift-guard flow (NEW)

```
lint-research.py
   reads: research/**, research-lint-rules.yaml, .github/juce-version.txt, plugin CMakeLists (dep pins),
          memory dir (optional, local only)
   checks: deprecated patterns (rule → hub anchor), juce_version ≠ pin, last_verified age,
           missing discovery fields (stages/agents/summary), memory_refs exist, frontmatter enums
   allow:  <!-- research-lint: allow RT-03 reason="❌ example" --> on the line before a fenced block
   modes:  --report (Phase A baseline, Phase C acceptance) → --strict in CI (Phase E)
generate-coverage-audit.py → research/coverage-audit.md (49 plugins × research/ + plugin-local + promoted)
```

### Key Data Flows

1. **Trap knowledge:** session discovers trap → memory file → (if it affects recommended code) hub section + lint rule → spokes link the anchor → lint keeps spokes from regressing.
2. **Version facts:** CMake/pin file changes → lint flags docs whose prose or `juce_version` disagree → doc updated or banner marks it a snapshot.
3. **Promotion:** plugin-local RESEARCH.md (stays put) → distilled research doc with `origin:` → coverage audit computes the back-link.

## Scaling Considerations

| Scale | Adjustment |
|---|---|
| 116 → ~150 docs (this milestone) | Static index + keyword scoring is still fine (an earlier milestone measured 63 ms). The bottleneck is **ranking quality**, not speed |
| ~150 docs × 49 plugins | Plugin-aware scoring (`plugins:` field) is required. Without it, top-10 by stage + role is an arbitrary alphabetical slice |
| ≥200 docs | Consider `summary`-based keyword extraction from the plugin brief at call sites (callers currently pass no keywords). Not needed this milestone |

### Scaling Priorities

1. **First bottleneck:** discovery ties, which are already broken. Fix in Phase A with `plugins` matching and a tiebreak on `last_verified` recency or hub priority.
2. **Second bottleneck:** lint false positives on intentional ❌ examples and banner quotes. Fix with the allow-comment syntax plus banner-region exemption, both defined in the README contract before the corpus pass.

## Anti-Patterns

### Anti-Pattern 1: Organizing parallel work by work type
**What people do:** Separate phases or agents for "corrections", "frontmatter hygiene", "banners", each sweeping the corpus.
**Why it's wrong:** The same doc (e.g. `delay-effects-comprehensive-guide`: 3 correction items + `juce_version` + `stages/agents` + see-also) gets touched by 3–4 agents. That means edit conflicts, redundant hook regenerations, and three reviews of one file.
**Do this instead:** Assign **file ownership by cluster**. One agent does every edit type for its files in a single pass.

### Anti-Pattern 2: Blind freshness stamping
**What people do:** `verify-freshness.py --all` to make the staleness check go green.
**Why it's wrong:** That is how 28 docs claim "verified 2026-02-06, JUCE 8.0.4" while containing code that won't compile on 8.0.15. A stamp without verification is worse than no stamp.
**Do this instead:** Set `last_verified` / `juce_version` only on docs an agent actually checked in this milestone. Unverified docs keep the old value and the lint reports them.

### Anti-Pattern 3: Copying memory or plugin-local text into research
**What people do:** Paste a memory file or a milestone RESEARCH.md into `research/`.
**Why it's wrong:** It creates two copies that drift, leaks session evidence and private paths into a public repo, and imports milestone-scoped success criteria as if they were general guidance.
**Do this instead:** Distill (Patterns 3 and 4) and cite by slug or origin path.

### Anti-Pattern 4: Fixing discovery data without fixing discovery code
**What people do:** Add frontmatter to all 116 docs and declare discovery fixed.
**Why it's wrong:** `discover()` still crashes on any doc missing `stages`, `agents` or `summary`, and the validator doesn't require them. One new market doc re-kills injection silently.
**Do this instead:** Use `.get()` defaults in `discover()`, have the lint error on missing discovery fields for non-snapshot docs, and add a smoke test: `inject-context.py --stage 2 --agent dsp-agent --plugin O-ParametricEQ` must return non-empty output and must not print `Context injection failed` to stderr.

### Anti-Pattern 5: Reorganizing into domain subdirectories
**What people do:** Move docs into `research/dsp/`, `research/infra/`, and so on.
**Why it's wrong:** It breaks 1,380 inbound references in 529 files, many inside other sessions' plugin trees, for zero discovery gain.
**Do this instead:** Stay flat and group with `domain` / `plugins` frontmatter and generated tables.

## Integration Points

### Internal Boundaries

| Boundary | Communication | Notes |
|---|---|---|
| research doc ↔ index | PostToolUse hook → generator | Schema, validator and generator must change **together** (three places, enums currently out of sync) |
| index ↔ agents | `inject-context.py` from 10 skill call sites | Broken today. The smoke test is the acceptance check |
| research ↔ memory | Slug citation + `memory_refs` | Lint checks existence locally only |
| research ↔ plugin-local research | `origin:` forward link | No back-edits into `plugins/` |
| research ↔ code pins | Lint reads `.github/juce-version.txt` + CMake FetchContent | Docs never authoritative on versions |
| research ↔ Required Reading | One pointer line in `juce8-critical-patterns.md` (+ optional dsp-agent `<required_reading>` line) | Works even if discovery regresses. The gui-agent already hard-links `cross-platform-webview-best-practices.md`, so keep that filename |
| research ↔ agent prompt examples | Hard-coded paths in agents | Only 3 real targets (`dsp-click-prevention-debugging` ×11, `circuit-modeling-fundamentals` ×10, `cross-platform-webview-best-practices` ×2). **Do not rename these.** The 5 missing targets (`juce-plugin-architecture-guide`, `parameter-design-best-practices`, `reverb-algorithm-comparison`, `ui-performance-optimization`, `fft-best-practices`) are illustrative `resources_consulted` examples, not real dependencies |
| CI | New `research-gates.yml` | Report-only until Phase E; does not touch `ci-tests.yml` / release CI |

## Suggested Build Order (question 5)

This differs from the corrections → hygiene → banners → gaps → drift guard sequence in four ways:
- tooling and the lint come **first**, in report mode;
- hubs come **before** corrections;
- corrections, hygiene and banners merge into **one per-file pass**;
- gap docs run **concurrently** with that pass.

| Phase | Work | Parallelism | Depends on | Exit check |
|---|---|---|---|---|
| **A. Contract + tooling repair** | `research/README.md` contract (fields: `status`, `superseded_by`, `plugins`, `origin`, `origin_commit`, `memory_refs`; banner template; allow syntax; hub anchor-ID scheme); schema + validator + generator sync; `discover()` defaults + plugin scoring; `inject-context` status tag; `verify-freshness` pin from file, `--all` guarded; `lint-research.py --report` baseline; `generate-coverage-audit.py --report`; **file-ownership manifest** (every one of 116 files → exactly one cluster) in `.planning/` | **Serial, 1 agent.** Touches shared tooling files | — | Smoke test non-empty; validator accepts `type: reference`; lint baseline saved; ownership manifest covers 116/116 |
| **B. Hubs** | RT-safety traps, AGPL licensing + permitted deps, host/format quirks; pointer line in `juce8-critical-patterns.md` | **3 agents**, each on a new file. The pointer is owned by the RT agent | A (contract, anchor scheme) | Anchors published in README hub table (orchestrator edits README) |
| **C. Corpus pass by cluster** | Per owned file, in one pass: Category 1 fixes, Category 2 facts, frontmatter completion (incl. `stages/agents/summary/plugins`), `status` + banner + as-built note, link to hub anchors | **6 agents**, disjoint files: (1) effects/latency/spectral/glitch/stutter, (2) synthesis/physmod/wavetable/voice, (3) platform/WebView/licensing/framework/repo-audit/i18n-zh, (4) spatial/microtonal/Dorico (+ microtonality-database dedupe, spike skill ref), (5) ML/granular/concatenative/generative (+ memory anira fix), (6) market snapshots (date-stamp + frontmatter only) | A, B | Lint `--report` shows 0 non-allowlisted errors for owned files; validator clean |
| **D. Gap docs** | B: DSP technique gaps (split by family, 2–3 agents); C: promoted plugin research (1–2 agents); D: CI/signing, test/gate methodology, preset/state migration, French i18n, accessibility, JUCE 9/CLAP | **Concurrent with C.** All new files, so no conflicts. Each agent may only *create* files | A, B (cite hubs) | Validator clean; every promoted doc has `origin` + `origin_commit` |
| **E. Close-out + drift guard** | Apply collected cross-link requests (existing → new gap docs); regenerate `coverage-audit.md` (49 plugins); final index regen + commit; flip lint to `--strict` in `research-gates.yml`; `registry.yaml:387` fix as its own commit after `git status` re-check | **Serial, 1 agent** | C, D | CI green strict; coverage 49/49; index count = indexable research files |

### Parallel-safety rules (all phases)

1. **Never stage `.claude/resource-index.json` or `.claude/frontmatter-issues.txt` from a parallel agent.** The hook rewrites them on every research edit by every agent. The orchestrator regenerates and commits them **once per wave**. Correctness is order-independent because the generator does a full rescan.
2. **Edit only owned files.** A cluster agent that wants a see-also into another cluster's doc (or into a Phase D doc) writes the request to its own `.planning/` link-request list. Phase E applies them all.
3. **Single owners:** `research/README.md` (A, then orchestrator), `coverage-audit.md` (E), the spike skill reference (cluster 4), `juce8-critical-patterns.md` (RT hub agent), `registry.yaml` (E, deferred).
4. **Shared checkout:** other sessions are live in this checkout (`modules/registry.yaml`, `.claude/agent-memory/*`, O-ParametricEQ dynamic-eq are dirty right now). Follow CLAUDE.md: path-scoped `git commit -- research/<files>`, and re-run `git branch --show-current && git status --short` immediately before each commit. Never `-A` / `-a`.
5. **Hook noise before Phase A lands:** until the validator enums are synced, writing `type: reference` / `research-synthesis` produces validator errors. That is another reason Phase A is strictly first.

### Research flags for phases

- **A:** Standard patterns. One decision is needed: the plugin-scoring weight (suggest +0.3 on `plugins ∋ P`, so a plugin-specific doc outranks generic stage/role ties).
- **B:** The RT hub needs per-trap verification against JUCE 8.0.15 source, not just memory paraphrase. The `emitEventIfBrowserIsVisible` thread-safety claim is explicitly unverified in the audit.
- **D:** JUCE 9 / CLAP and accessibility have no in-repo material at all and need genuine external research. Every other gap doc has repo or memory sources to distill.

## Sources

- `.claude/scripts/discover-resources.py:124` (`doc["stages"]`), `:129` (`doc["agents"]`), `:208` (`doc["summary"]`); `inject-context.py` broad `except` returning `""`; CLI run output `KeyError: 'stages'` / `Warning: Context injection failed: 'stages'`
- Git history of `.claude/resource-index.json`: 0 entries missing discovery fields at `00c24374` (2026-02-06), 24 at `0c46c5da` (2026-03-06), 30 at `09bdd990` (2026-08-31)
- Simulated ranking with defaults: alphabetical top-10 for stage 2 / dsp-agent
- `.claude/resource-index.schema.json` (path pattern `^research/.+\.md$`, `additionalProperties:false`, 7 types, 20 keywords) vs `validate-research-frontmatter.py` (4 types, 15 keywords)
- `.claude/hooks/regenerate-manifest.py`, `.claude/settings.json:38–55` (PostToolUse Write|Edit hooks)
- `.claude/scripts/verify-freshness.py` (`DEFAULT_JUCE_VERSION = "8.0.4"`, `--all`); index stamps: 28 × `2026-02-06`, 53 × `8.0.4`
- grep: 1,380 `research/<name>.md` references in 529 files; agent hard-links listed above; 10 `inject-context.py` call sites in plugin-workflow, plugin-planning, improve-milestone
- `troubleshooting/patterns/juce8-critical-patterns.md` (19 sections, no RT-safety coverage, last commit `bf457223` 2026-01-03; 14 agent/skill references)
- `.planning/research/AUDIT-2026-11-17.md`, `.planning/PROJECT.md`, `CLAUDE.md` (trunk-based, path-scoped commits)

---
*Architecture research for: research-corpus refresh (v1.6)*
*Researched: 2026-11-17*
