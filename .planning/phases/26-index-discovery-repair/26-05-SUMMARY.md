---
phase: 26-index-discovery-repair
plan: 05
subsystem: tooling
tags: [research-corpus, resource-discovery, inject-context, ranking, status-fence]

requires:
  - phase: 26-01
    provides: "research_frontmatter (load_schema, schema_version, entry_errors), schema 1.1.0 status/plugins fields, generator --root"
  - phase: 26-03
    provides: "17 Category 1 docs fenced status needs-fix; 88 indexed"
  - phase: 26-04
    provides: "check-research-corpus.sh CHECKs 1-5 (acceptance command)"
provides:
  - "discover-resources.py: KeyError-free (Z2), status-aware (exclude needs-fix/superseded, demote x0.5), plugin-aware (+0.3), D-07 deterministic, loud on manifest/entry failure"
  - "CLI flags --plugin NAME and --manifest PATH; result keys status, plugins, created"
  - "Five ranking fixtures rank-{0-snapshot,a-untagged,b-plugin-tagged,c-needs-fix,d-superseded}.md for Plans 26-06/26-07"
  - "Committed fenced 1.1.0 index (17 needs-fix) carried by the re-enable commit"
affects: [26-06, 26-07, inject-context, validate-resource-accountability, every stage agent prompt]

actuals:
  tokens: 21275    # chars/4 over the realized diff incl. regenerated index; 5066 for discover-resources.py + fixtures alone
  tasks: 3
  commits: 3       # MEASURED: git rev-list --count 2af11cb4..9edde1e8
plan_head_before: 2af11cb468a59b84215132292c38d011f10cf505
plan_head_after: 9edde1e8106661bbdd7e8387393aaf737409c7bb

tech-stack:
  added: []
  patterns:
    - "Safety fence and re-enable in one save: the exclusion guard and the .get defaults landed in a single Write, so no on-disk version scored unfenced docs"
    - "Loud non-fatal failure (D-12): 'Error: Resource discovery failed: ...' / 'Warning: Resource discovery failed for index entry ...' on stderr, exit 0, empty or reduced results"
    - "Relevance rounded to 4 decimals before the threshold test and the sort"

key-files:
  created:
    - .claude/scripts/fixtures/research/rank-0-snapshot.md
    - .claude/scripts/fixtures/research/rank-a-untagged.md
    - .claude/scripts/fixtures/research/rank-b-plugin-tagged.md
    - .claude/scripts/fixtures/research/rank-c-needs-fix.md
    - .claude/scripts/fixtures/research/rank-d-superseded.md
  modified:
    - .claude/scripts/discover-resources.py
    - .claude/resource-index.json
    - .claude/frontmatter-issues.txt

key-decisions:
  - "Re-enable commit 56eaa053 carries the fenced index: git show 56eaa053:.claude/resource-index.json holds version 1.1.0 and 17 needs-fix entries"
  - "Threshold test compares the rounded relevance (round(score, 4) < threshold), not the raw float, so float noise cannot drop a boundary doc; boundary stays inclusive"
  - "Per-entry validation drops an invalid entry with a warning and keeps the rest; a version mismatch fails the whole manifest closed (T-26-17)"
  - "Without jsonschema, entries that are not objects with a string path are dropped with the same loud warning"
  - "result_sort_key treats an unparseable last_verified as undated"

patterns-established:
  - "Ranking fixtures whose path order gives the wrong answer, so only the boost and demotion can produce the expected order"

requirements-completed: [TOOL-02, TOOL-05, TOOL-07]

coverage:
  - id: D1
    description: "Discovery and injection re-enabled: inject-context stage 2 / dsp-agent / O-ParametricEQ exits 0 with a MUST-READ tier and no 'failed' on stderr; discover-resources has no KeyError"
    requirement: TOOL-02
    verification:
      - kind: integration
        ref: "python3 .claude/scripts/inject-context.py --stage 2 --agent dsp-agent --plugin O-ParametricEQ (plan Task 1 verify 2) -> rc 0, <research_context> and MUST-READ (Primary Tier) present, no 'failed'"
        status: pass
      - kind: integration
        ref: "validate-resource-accountability.py discover(stage=2, agent_role='dsp-agent') -> 'consumer ok 10'"
        status: pass
    human_judgment: false
  - id: D2
    description: "needs-fix and superseded never returned; 71 of 88 returned at threshold 0; committed index at the re-enable commit is fenced"
    requirement: TOOL-07
    verification:
      - kind: integration
        ref: "discover-resources.py --stage 2 --role dsp --threshold 0 --max-results 100000 -> 'excluded 17 returned 71'"
        status: pass
      - kind: other
        ref: "git show 56eaa053:.claude/resource-index.json -> 17 needs-fix, version 1.1.0"
        status: pass
      - kind: integration
        ref: "fixture index membership (plan Task 2 verify 2) -> 'membership ok' (rank-c/rank-d absent)"
        status: pass
    human_judgment: false
  - id: D3
    description: "Plugin boost +0.3, status demotion x0.5, as-built-noted = current, D-07 sort, normalized plugin names, inclusive threshold, 4-decimal rounding"
    requirement: TOOL-05
    verification:
      - kind: unit
        ref: "scratchpad test-ranking.py (TAP, 7 cases) -> 7/7 ok; RED 0/7 with RED_EVIDENCE_OK on target 3"
        status: pass
      - kind: integration
        ref: "plan Task 3 verify 1-3 -> 'ranking ok', 'scoring ok', two real-tree runs byte-identical, corpus check rc 0"
        status: pass
    human_judgment: false
  - id: D4
    description: "Loud failure for missing, invalid-JSON, non-object, non-list documents, wrong-version manifest, and invalid entries"
    verification:
      - kind: integration
        ref: "scratchpad negative manifests via --manifest -> each prints 'Resource discovery failed', rc 0; bad-entry manifest returns 70 of 71 with the entry named"
        status: pass
    human_judgment: false

duration: 5min
completed: 2026-11-17
status: complete
---

# Phase 26 Plan 05: Discovery Re-enable with Status and Plugin Awareness Summary

**`discover-resources.py` no longer KeyErrors on optional fields, so research reaches stage agents again. needs-fix and superseded docs are excluded before scoring, and that exclusion went in with the same save as the fix. stale, historical, snapshot and plan-unbuilt docs are scored ×0.5. Docs tagged with the `--plugin` target get +0.3. Sort order is relevance, then last_verified, then path (D-07). A bad manifest or index entry prints a `Resource discovery failed` line instead of failing silently.**

## Performance

- **Duration:** about 5 min
- **Started:** 2026-11-17T21:41:33Z
- **Completed:** 2026-11-17T21:46Z
- **Tasks:** 3
- **Files:** 8 (5 created, 3 modified)

## Re-enable Commit (TOOL-07)

- **SHA:** `56eaa053`
- **Committed index at that SHA:** `git show 56eaa053:.claude/resource-index.json` → version `1.1.0`, **17** entries with `status: needs-fix`.
- **Pathspec:** `.claude/scripts/discover-resources.py`, `.claude/resource-index.json` and `.claude/frontmatter-issues.txt` only (3 files changed).
- **Precondition, checked before the edit:** the working-tree index was 1.1.0 with 17 needs-fix entries and 88 documents, and `check-research-corpus.sh` exited 0.
- **Before the edit:** `inject-context.py --stage 2 --agent dsp-agent --plugin O-ParametricEQ` printed `Warning: Context injection failed: 'stages'`.

## Observed top-10 (D-06)

Query: `discover-resources.py --stage 2 --role dsp --plugin O-ParametricEQ` on the real tree, default threshold 0.3. It returns 32 docs, 26 of them primary.

| # | path | relevance | tier | status | last_verified |
|---|---|---|---|---|---|
| 1 | `research/glitch-effects/degradation-dsp-deep-dive.md` | 0.75 | primary | current | 2026-08-15 |
| 2 | `research/glitch-effects/multi-effect-sequencer-reuse-audit.md` | 0.75 | primary | current | 2026-08-15 |
| 3 | `research/glitch-effects/spectral-glitch-datamosh.md` | 0.75 | primary | current | 2026-08-15 |
| 4 | `research/circuit-modeling-fundamentals.md` | 0.75 | primary | current | 2026-02-06 |
| 5 | `research/custom-fft-implementations.md` | 0.75 | primary | current | 2026-02-06 |
| 6 | `research/generative-audio-algorithms-reference.md` | 0.75 | primary | current | 2026-02-06 |
| 7 | `research/microtonality-comprehensive-database.md` | 0.75 | primary | current | 2026-02-06 |
| 8 | `research/microtonality-implementation-juce.md` | 0.75 | primary | current | 2026-02-06 |
| 9 | `research/microtonality-theory-formats.md` | 0.75 | primary | current | 2026-02-06 |
| 10 | `research/modal-synthesis-bells-academic-research.md` | 0.75 | primary | current | 2026-02-06 |

- **Indexed docs carrying `plugins:`:** **0** of 88. The +0.3 boost therefore cannot be observed on the real tree; it is proven on the fixture index below. Phases 29 and 33 add `plugins:` tags.
- **Status mix in the index:** 71 have no status (treated as current, D-02) and 17 are needs-fix. No demoted status exists yet, so every real result reads `current`.
- **Ordering:** all ten tie at 0.75, so the D-07 `last_verified` tiebreak is what puts the 2026-08-15 glitch-effects docs first. The old `(-relevance, path)` sort would have ordered them alphabetically.

## Fixture Ranking Output

The fixture index was built with `generate-resource-index.py --root T` on the five `rank-*.md` fixtures (`Documents indexed: 5`).

| Query | Result (file, relevance, tier) |
|---|---|
| `--plugin O-ParametricEQ` | rank-b-plugin-tagged (1.05, primary), rank-a-untagged (0.75, primary), rank-0-snapshot (0.375, supplementary) |
| `--plugin o-parametriceq` | identical |
| `--plugin ParametricEQ` | identical |
| no `--plugin` | rank-a-untagged, rank-b-plugin-tagged (0.75 tie, broken by path), rank-0-snapshot (0.375) |
| `--threshold 0` (Task 2 membership) | exactly rank-0, rank-a, rank-b. rank-c-needs-fix and rank-d-superseded are absent; with `--plugin O-ParametricEQ` each would have scored 1.05 and ranked first |

## Accomplishments

- **Task 1: tracer and re-enable** (`56eaa053`)
  - `doc.get` defaults for stages, agents, keywords and summary. Title also uses `.get`.
  - Added `STATUS_EXCLUDE`, `effective_status()` and `is_excluded()`. The exclusion is the first statement in the per-doc loop.
  - `load_and_validate_manifest(manifest_path)` imports `research_frontmatter`, checks `version` against `schema_version`, validates each entry with `entry_errors(require_path=True)`, and reports every failure loudly.
  - Added `discover(manifest_path=)` and the `--manifest` flag. Result dicts carry `status`.
- **Task 2: fixtures** (`18ede9a6`)
  - Added five ranking fixtures under `.claude/scripts/fixtures/research/`.
  - All five pass the validator and are never indexed from the real tree. `rank-a-untagged.md` does not mention the plugin anywhere.
- **Task 3: ranking** (`9edde1e8`)
  - Added `WEIGHT_PLUGIN = 0.3`, `STATUS_DEMOTE`, `STATUS_DEMOTE_FACTOR`, `normalize_plugin()`, `status_factor()` and `result_sort_key()`.
  - `score_document(..., plugin_name=None)` adds the plugin term before the status multiplier and records the `plugin_match` and `status_demoted:<status>` reasons.
  - The sort line is exactly `results.sort(key=result_sort_key)`. Result dicts gain `plugins` and `created`. Added the `--plugin` CLI flag. Removed the "reserved for future use" docstring.

## Task Commits

1. **Task 1 (tracer): discovery comes back with the fence:** `56eaa053` (feat)
2. **Task 2: ranking fixtures:** `18ede9a6` (test). This is also the RED commit for Task 3.
3. **Task 3: plugin boost, status demotion, D-07 ranking:** `9edde1e8` (feat, GREEN)

## Verification Results

- **Task 1 verifies:**
  - The precondition check printed `precondition ok`.
  - The inject-context smoke test passed: rc 0, 12604 bytes of context, a MUST-READ tier, and only `Stale resource` warnings on stderr (no "failed").
  - The exclusion check printed `excluded 17 returned 71`.
  - The second consumer check printed `consumer ok 10`.
  - The corpus check exited 0.
- **Tracer gate:** re-ran the smoke test after the commit and got `Tracer verified end-to-end — expanding`.
- **Task 2 verifies:** the validator exited 0 on all 5 fixtures, the membership check printed `membership ok`, `ls research/rank-*` found nothing, and the corpus check exited 0 with 88 indexed.
- **Task 3 verifies:** `ranking ok` and `scoring ok`. Two consecutive real-tree runs produced byte-identical output, and the corpus check exited 0.
- **Regression after Task 3:** inject-context still passes, 71 of 88 are still returned with 17 excluded, and the second consumer still gets 10 results.
- **Acceptance greps after Task 3:**

  | Grep | Count |
  |---|---|
  | `doc["stages"]` | 0 |
  | `doc["agents"]` | 0 |
  | `doc["summary"]` | 0 |
  | `doc["keywords"]` | 0 |
  | `STATUS_EXCLUDE = frozenset(...)` | 1 |
  | `doc.get("stages", [])` | 1 |
  | `Resource discovery failed` | 7 |
  | `^WEIGHT_PLUGIN = 0.3$` | 1 |
  | `results.sort(key=result_sort_key)` | 1 |
  | old lambda sort | 0 |
  | `reserved for future use` | 0 |
  | `--plugin` | 1 |

- **Loud-failure negatives**, each run through `--manifest` with exit code 0:

  | Manifest | stderr / result |
  |---|---|
  | missing | `Error: Resource discovery failed: manifest not found (...)` |
  | bad JSON | `... manifest is not valid JSON: ...` |
  | top-level array | `... manifest is not a JSON object` |
  | `documents` not a list | `... manifest 'documents' is not a list` |
  | version 1.0.0 | `Error: Resource discovery failed: index version 1.0.0 != schema 1.1.0; regenerate with generate-resource-index.py` |
  | one entry with domain `nope` | `Warning: Resource discovery failed for index entry research/2d-scatter-plot-concatenative-synthesis.md: domain: 'nope' is not one of: ... — entry skipped`; 70 results returned |

## TDD Evidence (Task 3)

- **RED:**
  - Test file: `test-ranking.py` in the session scratchpad. It is a 7-case TAP script and is not committed.
  - Ran against the Task 1 code: 0/7 ok, exit 1.
  - Target test: "without --plugin, a and b tie and break by path; snapshot demoted last". It failed its assertion with actual `['rank-0-snapshot.md', 'rank-a-untagged.md', 'rank-b-plugin-tagged.md']`.
  - `gsd-tools check tdd-red-evidence` returned `RED_EVIDENCE_OK` (`target_test_failed`).
  - Semantic assessment: the target ran and failed on the planned ordering assertion. Without demotion all three fixtures score 0.75, so path order puts the snapshot first. This was not a load or syntax failure.
  - The first classifier attempt returned `INVALID_RED (invalid_record)` because the YAML diagnostic blocks were malformed TAP. After switching to `#` comment diagnostics it passed. No result was edited.
- **GREEN:** 7/7 ok after `9edde1e8`.
- **REFACTOR:** none.
- **Task 2 had no RED by design.** It ships test fixtures only, and its membership and exclusion assertion passed on first run because the exclusion had to ship in Task 1 (Pitfall 16). Task 2's `test(26-05)` commit precedes Task 3's `feat(26-05)` commit.

## Decisions Made

See `key-decisions` in the frontmatter. The main judgment call is that the threshold compares the rounded relevance (see the deviation below).

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Threshold test uses the rounded relevance**
- **Found during:** Task 3
- **Issue:** The plan said to keep `score < threshold` on the raw float while rounding relevance before the sort. A raw sum one ulp below the threshold would then be dropped even though its reported relevance equals the threshold. That contradicts the inclusive-boundary and precision truths.
- **Fix:** `relevance = round(score, 4)` is computed first, and `if relevance < threshold: continue` follows. The boundary stays inclusive and tier assignment uses the same rounded value.
- **Files modified:** `.claude/scripts/discover-resources.py`
- **Verification:** TAP case 6 shows a plugin-only match (0.3) is kept as supplementary and a demoted stage-only match (0.2) is dropped. Plan Task 3 verifies pass.
- **Committed in:** `9edde1e8`

**2. [Rule 2 - Missing critical] Validation without jsonschema stays loud**
- **Found during:** Task 1
- **Issue:** The plan's no-jsonschema path only kept the existing warning, so a malformed entry would raise a KeyError at `doc["path"]`.
- **Fix:** Without jsonschema, any entry that is not an object with a string path is dropped with the same `Resource discovery failed for index entry` warning.
- **Committed in:** `56eaa053`

**3. [Note] Commit guard on a protected branch.** Commits went to `main` as the orchestrator required (trunk-based project, shared checkout). The protected-branch FATAL in the generic step-0 guard was not applied. Each commit was preceded by the root-pin guard, `git branch --show-current` and `git status --short`, used an exact pathspec, and was followed by `git show --stat HEAD`, which listed only that task's files every time.

**Total deviations:** 2 auto-fixed (1 Rule 1, 1 Rule 2) and 1 process note.
**Impact:** Both fixes harden the stated truths and add no scope.

## Issues Encountered

- zsh does not word-split `$P`, so the first `git add $P` for Task 2 failed with a pathspec error. Nothing was staged or committed by it. The retry listed the paths explicitly.

## Known Stubs

None.

## Threat Flags

None. `--manifest` reading a local path is T-26-18, which the plan accepts.

## User Setup Required

None.

## Next Phase Readiness

Ready for 26-06:
- inject-context can tag results using the `status`, `plugins` and `created` result keys.
- It can import `STATUS_EXCLUDE`.
- The fixtures are available for CHECK 9 in 26-07.

## Self-Check: PASSED

- FOUND: discover-resources.py and all 5 fixtures.
- FOUND commits: 56eaa053, 18ede9a6 and 9edde1e8 are all ancestors of HEAD.
- The committed index at 56eaa053 holds 17 needs-fix entries.
