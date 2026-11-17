---
phase: 26-index-discovery-repair
plan: 01
subsystem: tooling
tags: [research-corpus, json-schema, jsonschema, pyyaml, hooks, resource-index]

requires: []
provides:
  - "Schema 1.1.0 ($defs.DocumentEntry) as the single research frontmatter contract: status (D-01 enum, optional per D-02), superseded_by, stale_reason, plugins, promoted_from; domains licensing, ci, testing, i18n, accessibility, host-quirks"
  - ".claude/scripts/research_frontmatter.py: load_schema, schema_version, parse_frontmatter_text, entry_fields, entry_errors, build_entry, is_research_doc_path"
  - "Validator exits 2 with schema-derived messages; hook mode root-scoped to <root>/research/; multi-path CLI"
  - "Generator validates per doc, skips and reports, --root DIR, byte-identical no-op regeneration (index_unchanged / issues_unchanged)"
  - "regenerate-manifest hook root-scoped, forwards the edited doc's generator stderr, always exits 0"
  - "Validator fixtures .claude/scripts/fixtures/research/{invalid-multi,valid-reference}.md"
affects: [26-02, 26-03, 26-04, 26-05, 26-06, 26-07, discover-resources, inject-context, check-research-corpus]

actuals:
  tokens: 6668
  tasks: 3
  commits: 3
plan_head_before: d29a2ed50ba9d5eafb22f03cc1d1b26170aa73eb
plan_head_after: 1b3735fcb6ab223a6d7e8a3c0f00a6d72b68829c

tech-stack:
  added: []
  patterns:
    - "One shared module (research_frontmatter) is the only reader of the schema; validator and generator both call entry_errors, so they cannot drift"
    - "Root-scoped path predicate: Path.resolve() then is_relative_to(<root>/research), README.md excluded"
    - "No-op short-circuit: compare $schema/version/documents before writing; compare issues lines minus the date prefix"

key-files:
  created:
    - .claude/scripts/research_frontmatter.py
    - .claude/scripts/fixtures/research/invalid-multi.md
    - .claude/scripts/fixtures/research/valid-reference.md
  modified:
    - .claude/resource-index.schema.json
    - .claude/hooks/validators/validate-research-frontmatter.py
    - .claude/scripts/generate-resource-index.py
    - .claude/hooks/regenerate-manifest.py

key-decisions:
  - "Validator CLI mode (argv) validates any .md path it is given; only stdin hook mode is root-scoped to <root>/research/. argv presence selects CLI mode, so stdin is not read when paths are given."
  - "Hook mode with JSON but no file_path, an out-of-root path or a vanished file exits 0 silently; only no argv plus non-JSON stdin prints usage (exit 1)."
  - "Schema field shapes per the plan's flagged assumption: superseded_by is an array of research/*.md paths, plugins items match ^O-[A-Za-z][A-Za-z0-9]*$, promoted_from is path@sha (7-40 hex), stale_reason 10-300 chars."
  - "minItems/maxItems message renders an absent bound as empty (e.g. '0 items outside 1..')."

patterns-established:
  - "research_frontmatter is the import point for any future tool that reads research frontmatter (discovery, inject, lint)"
  - "Fixtures for corpus checks live in .claude/scripts/fixtures/research/, outside the generator scan"

requirements-completed: [TOOL-01, TOOL-03, TOOL-04]

coverage:
  - id: D1
    description: "Schema 1.1.0 is the only contract; validator and generator hold no hard-coded field, enum or limit lists"
    requirement: TOOL-03
    verification:
      - kind: other
        ref: "Task 1 acceptance greps (REQUIRED_FIELDS/VALID_*/OPTIONAL_FIELDS == 0, import research_frontmatter >= 1 in both, status enum exact order, status not required)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Schema 1.1.0 adds status, superseded_by, stale_reason, plugins, promoted_from and six domains; the positive fixture with every field validates and passes through the generator"
    requirement: TOOL-04
    verification:
      - kind: integration
        ref: "validate-research-frontmatter.py .claude/scripts/fixtures/research/valid-reference.md -> exit 0, empty stderr"
        status: pass
      - kind: integration
        ref: "generate-resource-index.py --root T (valid-reference.md only) -> entry carries all 7 fields"
        status: pass
    human_judgment: false
  - id: D3
    description: "Validator exits 2 with exactly three named errors on the negative fixture; exit 2 on i18n-zh-hans-localization (546 chars, zh-Hans)"
    requirement: TOOL-03
    verification:
      - kind: integration
        ref: "validate-research-frontmatter.py .claude/scripts/fixtures/research/invalid-multi.md -> rc 2, 3 FRONTMATTER ERROR lines"
        status: pass
    human_judgment: false
  - id: D4
    description: "Generator skips and reports a bad doc, still writes the index (86 indexed, 15 skipped), handles an empty research/, and a no-op regen is byte-identical"
    requirement: TOOL-01
    verification:
      - kind: integration
        ref: "Task 1 V3 + Task 3 V1/V2/V3 automated checks"
        status: pass
    human_judgment: false
  - id: D5
    description: "Validator hook mode and regenerate-manifest hook fire only for <root>/research/ docs; regen hook forwards the edited doc's skip line"
    requirement: TOOL-03
    verification:
      - kind: integration
        ref: "Task 2 V3 + V4 predicate check; Task 3 V4 hook check"
        status: pass
    human_judgment: false
  - id: D6
    description: "Flagged assumption (EDGE TOOL-03): CLI argv mode validates any .md path; only stdin hook mode is root-scoped"
    verification: []
    human_judgment: true
    rationale: "The plan carries this reading as an unclassified edge-probe assumption and asks a human to confirm it"

duration: 5min
completed: 2026-11-17
status: complete
---

# Phase 26 Plan 01: One Frontmatter Contract Summary

**Schema 1.1.0 is now the single research frontmatter contract. A shared `research_frontmatter` module carries it. The validator (exit 2, root-scoped hook mode) and the generator (per-doc skip and report, `--root`, byte-identical no-op regen) both call that module, so they can no longer disagree.**

## Performance

- **Duration:** about 5 min
- **Started:** 2026-11-17T21:16:51Z
- **Completed:** 2026-11-17T21:21:36Z
- **Tasks:** 3
- **Files modified:** 7 (3 created, 4 modified)

## Accomplishments

- `.claude/resource-index.schema.json` 1.1.0:
  - `status` enum exactly matches D-01. It is optional per D-02.
  - Adds `superseded_by`, `stale_reason`, `plugins` and `promoted_from`.
  - Adds six domains: licensing, ci, testing, i18n, accessibility and host-quirks.
  - Adds nothing else (D-08).
- New `.claude/scripts/research_frontmatter.py` (stdlib at import time):
  - `parse_frontmatter_text` uses `yaml.safe_load` only.
  - `entry_errors` runs Draft202012Validator over DocumentEntry and returns formatted, sorted messages.
  - `is_research_doc_path` resolves the path first, which defeats traversal.
- Validator:
  - No hard-coded lists remain.
  - Constants: `EXIT_OK=0`, `EXIT_USAGE=1`, `EXIT_INVALID=2`.
  - Hook mode returns 0 silently for anything outside `<root>/research/`, before any PyYAML or jsonschema work.
  - CLI mode takes several paths.
  - If a dependency is missing, it fails loudly with exit 2.
- Generator:
  - Validates each doc on its own and skips a failing doc with a stderr line and an issues-file line.
  - The index version comes from the schema.
  - `--root DIR` is supported.
  - `index_unchanged` / `issues_unchanged` keep a no-op regeneration byte-identical.
  - An empty `research/` produces `documents: []`.
- `regenerate-manifest.py`:
  - Root-scoped through the shared predicate.
  - Runs the generator with `capture_output=True` and forwards the stderr lines that name the edited doc.
  - Exceptions are reported as `Warning: regenerate-manifest failed: <Type>: <msg>`.
  - Always exits 0.
- Discovery is still dark: `discover-resources.py` is untouched and still exits 1 with `KeyError: 'stages'`.

## Observed corpus result

- **Indexed: 86** (101 non-README candidates minus 15 skipped). Index `version` is `1.1.0`.
- The 4 docs that already carried `status: stale` keep it in the index: delay-effects-comprehensive-guide, fft-artifact-prevention, fft-processing-best-practices, spectral-sequencer-research.
- The 7 docs that failed only because of validator/schema drift now pass. The plan-verify sample of 4 exited 0.
- **15 skipped, with reasons:**

| Doc | Reason |
|---|---|
| research/O-Bowed-market-research.md | no frontmatter |
| research/O-Formant-market-research.md | no frontmatter |
| research/O-Reed-market-research.md | no frontmatter |
| research/O-Wind-market-research.md | no frontmatter |
| research/bow-string-friction-models.md | no frontmatter |
| research/framework-updates-2026-07.md | no frontmatter |
| research/gain-staging-metering-loudness-textbook-research.md | no frontmatter |
| research/gain-staging-plugin-market-research.md | no frontmatter |
| research/granular-synthesis-2026-update.md | no frontmatter |
| research/o-tapestop-continuous-mode.md | no frontmatter |
| research/serum-2-feature-breakdown-competitive-analysis.md | no frontmatter |
| research/voice-synthesis-realism.md | no frontmatter |
| research/O-Contrabass-bass-waveguide-stability.md | domain: missing required field; 9 keywords fail `^[a-z0-9-]+$` (`digital waveguide`, `bowed string`, `dispersion filter`, `allpass cascade`, `Thiran allpass`, `Lagrange interpolation`, `denormal prevention`, `bass register`, `O-Contrabass`) |
| research/i18n-zh-hans-localization.md | keywords[3]: 'zh-Hans' does not match `^[a-z0-9-]+$`; summary: 546 chars exceeds maxLength 500 |
| research/wavetable-synthesis-3d-geometry.md | created, domain, keywords, type: missing required field |

The regenerated `.claude/resource-index.json` and `.claude/frontmatter-issues.txt` are modified in the working tree but **not staged**. The orchestrator commits them at wave close.

## Task Commits

1. **Task 1 (tracer): schema 1.1.0, shared module, validator and generator in one commit**: `cfd69eb8` (feat)
2. **Task 2: validator fixtures and root-scoped hook mode proven**: `cff81667` (test)
3. **Task 3: generator --root, byte-identical no-op regen, root-scoped regen hook forwarding stderr**: `1b3735fc` (feat)

**Tracer gate:** the interactive run uses `end-of-phase` and the tracer has automated-only verify. All 4 Task 1 checks were re-run on the committed code and passed, so expansion continued without a checkpoint.

## TDD Evidence

- **Task 2:** this is a declared, plan-intended GREEN-first case. Task 1 (the tracer) already built the validator behavior, and Task 2's action says "run them against the Task 1 validator. Fix whatever fails". The fixtures passed all 4 checks on the first run, so no validator or module change was needed. To show the fixtures have teeth, the same checks were run as a negative control against the pre-plan validator (`git show d29a2ed5:...validate-research-frontmatter.py`):
  - The invalid fixture gave rc 1, not 2, and 4 errors, not 3.
  - The valid fixture was rejected (domain licensing, type reference).
  - Hook mode fired on the out-of-root fixture.
  - Semantic assessment: every check fails for the intended reason on the old code.
- **Task 3, RED:** run against the Task 1 generator.
  - `--root` was ignored, because the script had no argparse. No temp index was written, and stderr never named `research/invalid-multi.md`.
  - The no-op sha256 check failed (rc 1) because the `generated` timestamp churned.
  - The hook forwarded 0 lines for `wavetable-synthesis-3d-geometry`.
  - All three failures were on the planned behavior, not on load or syntax errors.
- **Task 3, GREEN:** all 4 Task 3 checks pass.
- The project has no `workflow.tdd_mode`, and the plan prescribes one commit per task, so there is no separate `test(...)` commit for Task 3. The RED evidence above stands in for it.

## Files Created/Modified

- `.claude/resource-index.schema.json`: schema 1.1.0, the only contract
- `.claude/scripts/research_frontmatter.py`: shared parse, entry build, validation and path predicate
- `.claude/hooks/validators/validate-research-frontmatter.py`: schema-driven validator, exit 2, root-scoped hook mode, multi-path CLI
- `.claude/scripts/generate-resource-index.py`: per-doc skip and report, `--root`, no-op short-circuit
- `.claude/hooks/regenerate-manifest.py`: root-scoped regen hook that forwards stderr
- `.claude/scripts/fixtures/research/invalid-multi.md`: negative fixture with 3 defects
- `.claude/scripts/fixtures/research/valid-reference.md`: positive fixture covering every 1.1.0 field

## Decisions Made

- When argv paths are present, the validator runs in CLI mode and never reads stdin. That avoids a block on an open pipe. The Claude Code hook entry passes no argv, so hook mode is unaffected.
- When a hook payload has no `file_path`, or names a vanished file, the validator exits 0 silently.
- New field shapes follow the plan's flagged assumption exactly (see key-decisions).

## Deviations from Plan

**1. [CLAUDE.md precedence] Committed on `main` although gsd-tools reports it as protected**
- **Found during:** Task 1 commit guard
- **Issue:** `git.base-branch --is-protected main` returns `true`, and the executor's Step 0 guard would refuse the commit.
- **Fix:** The project CLAUDE.md says the project is trunk-based ("all plugin work happens on `main`") and forbids feature branches for this kind of work. The orchestrator also directed commits on `main`. So CLAUDE.md takes precedence. Every commit was path-scoped (`git commit -- <paths>`), with `git branch --show-current` and `git status --short` run immediately before it.
- **Commits:** cfd69eb8, cff81667, 1b3735fc

**2. [Plan-intended] Task 2 needed no validator or module change**
- The fixtures passed against the Task 1 code. Only the two fixtures were committed, as the plan allows ("List only the files that actually changed").

**Total deviations:** 1 process deviation (CLAUDE.md-driven) and 1 plan-anticipated no-op. **Impact:** none on scope or behavior.

## Issues Encountered

- During the Task 3 RED run, the pre-`--root` generator ignored the flag and regenerated the real index. The output was identical in content, and the later runs settled the files.

## Flagged Assumptions (carried from plan, need human confirmation)

- EDGE TOOL-03: explicit CLI argv validation of any `.md` path stays allowed. Only stdin hook mode is limited to `<root>/research/`.
- EDGE TOOL-04: `superseded_by` is an array, the `plugins` pattern is `^O-[A-Za-z][A-Za-z0-9]*$`, `promoted_from` is `path@sha`, and `stale_reason` is 10–300 chars.

## User Setup Required

None. No external service configuration is required.

## Next Phase Readiness

- Plans 02–07 can write frontmatter against schema 1.1.0 and import `research_frontmatter`.
- Discovery stays dark until the needs-fix fence and the discovery fix land (Plans 05/06).
- The corpus check (Plan 04) can call the validator CLI with several paths and use the two fixtures.

## Self-Check: PASSED

- All 7 key files exist on disk.
- Commits cfd69eb8, cff81667 and 1b3735fc are ancestors of HEAD (`git rev-list --count d29a2ed5..HEAD` = 3).
- Every acceptance criterion in Tasks 1–3 was re-run and passed.
- Plan-level verification:
  - The validator over all 101 docs reports 15 distinct failing paths.
  - discover exits 1 with `KeyError: 'stages'`.
  - `git log` shows cfd69eb8 touching both the schema and the shared module.
  - `.claude/settings.json` and `discover-resources.py` are unchanged.

---
*Phase: 26-index-discovery-repair*
*Completed: 2026-11-17*
