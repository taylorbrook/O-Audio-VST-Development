---
phase: 27-corpus-contract-lint-baseline
plan: 05
subsystem: research-tooling
status: complete
tags: [research-corpus, research-lint, citation, lint-02, sc3, tdd]
requires:
  - "27-04: research-lint.py engine (pattern + suppression kinds, caveat / enclosing, samples.caveat), research-lint-rules.yaml (12 rules, forms.memory_citation from 27-02)"
provides:
  - "kind: citation with check repo-path | memory-slug | memory-path | dep-version (built-in checks configured by data)"
  - "LintContext (root, memory_slugs, pins, pins_unresolved, files, path_resolves) built once per run"
  - "--memory-dir DIR / env RESEARCH_LINT_MEMORY_DIR / derived default; summary lines '  Memory dir: present|absent' and '  Pins unresolved: <n>'; JSON summary.memory_dir and summary.pins_unresolved"
  - "Registry tables repo_path_roots, repo_path_skip, dep_window, dep_unpinned_names, pins (umappp, nanoflann, anira)"
  - "Samples may be {text, context: {memory, pins, files}} for a hermetic self-test"
  - "SC3 fixtures cite-bad.md (3 findings), cite-clean.md (0), lint-memory/ stub dir"
affects:
  - "27-07: CHECK 12 parses 'Memory dir:' / 'Pins unresolved:'; README rows need the reconciliation notes below"
  - "Phases 28-32: new docs cite memory as (memory: `<slug>`) and repo paths in backticks; both are now checked"
tech-stack:
  added: []
  patterns:
    - "Citation checks read only os.listdir names of the memory dir; path never printed or serialised"
    - "Component-wise exact-case path resolution with '..' rejected before any probe outside root"
    - "Pins read from the repo's own FetchContent_Declare GIT_TAG lines at run start"
key-files:
  created:
    - .claude/scripts/fixtures/research/cite-bad.md
    - .claude/scripts/fixtures/research/cite-clean.md
    - .claude/scripts/fixtures/lint-memory/critical_iir_filter_default_ctor_is_first_order.md
    - .planning/phases/27-corpus-contract-lint-baseline/27-05-RED-T1.json
    - .planning/phases/27-corpus-contract-lint-baseline/27-05-RED-T2.json
  modified:
    - .claude/scripts/research-lint.py
    - .claude/scripts/research-lint-rules.yaml
decisions:
  - "Self-test samples carry context per sample ({text, context}); the base self-test context has no memory dir, no pins and an empty tree, so it never reads the developer's memory dir or plugin tree"
  - "dep-version attribution: nearest name before the literal on its own line, else the last name on the nearest previous line of the same paragraph (look-back stops at a blank line and after a heading / list-item / table-row line; such lines look at themselves only). Unpinned names (ORT, ONNX Runtime, onnxruntime, JUCE, CMake, pluginval, Eigen) compete and leave the literal unattributed. The pin stated on the line or on the naming line exempts it"
  - "repo_path_skip '^modules/juce_': those tokens are JUCE-tree paths, not this repo's modules/ (which holds no juce_ module)"
  - "Line-range suffix strip accepts an en dash (:67–123) as well as a hyphen"
  - "memory-path-cited patterns avoid the literal /Users/ and /home/ (any .claude/projects/<x>/memory path, or ~ / $HOME / absolute .claude/memory)"
metrics:
  duration: "~10 min (04:25-04:35 UTC)"
  completed: 2026-11-18
estimate:
  tokens: 50000
  tasks: 2
actuals:
  tokens: 16400
  tasks: 2
  commits: 4
plan_head_before: 2e15f2bfa8055b85d07ed39171528884b58fd9eb
plan_head_after: 6c353b47ea737005a7789cbdae9c6008f8b49432
requirements-completed: []
coverage:
  - deliverable: "SC3: cite-bad exactly 3 findings (repo-path, memory-slug, dep-version); absent memory dir 2, empty stderr; cite-clean 0"
    human_judgment: false
    verification:
      - kind: command
        ref: "plan Task 2 verify 1 (findings=3 path=1 mem=1 dep=1; clean_findings=0); --memory-dir <absent> cite-bad: 2 findings, stderr 0 bytes, 'Memory dir: absent'"
        status: pass
  - deliverable: "HEAD corpus: exit 0, umap :640 reported, Pins unresolved: 0, framework-updates :18/:68 not flagged"
    human_judgment: false
    verification:
      - kind: command
        ref: "plan Task 2 verify 2; framework-updates guard grep = 0; mutation (exemption removed) -> self-test 3 FAIL, guard grep 2"
        status: pass
  - deliverable: "No memory content or location leaves the machine; no absolute path written"
    human_judgment: false
    verification:
      - kind: command
        ref: "grep -cE '/Users/|/home/' script, registry, fixtures = 0; --json grep $HOME = 0; stub 1 line; self-test passes with HOME=/nonexistent"
        status: pass
  - deliverable: "TP/FP verdicts on HEAD dep-version-mismatch findings"
    human_judgment: true
    rationale: "Verdicts below are judgment; a reviewer should confirm the two framework-updates findings"
---

# Phase 27 Plan 05: Citation checker (LINT-02, SC3) Summary

research-lint now checks citations against the repo. It verifies backticked repo paths (exact case, under the repo root), D-08 memory slugs (by file name only, skipped silently when the memory dir is absent) and dependency versions near umappp, nanoflann and anira (against the GIT_TAG pins in the plugin CMakeLists.txt files). It also reports the memory directory cited by path. cite-bad.md gives exactly the three SC3 findings and cite-clean.md gives none.

## Commits

| Task | Commit | Type | Files |
|------|--------|------|-------|
| 1 RED | eb24baad | test | cite-bad.md (memory claims), lint-memory stub, 27-05-RED-T1.json |
| 1 GREEN (tracer) | e2c318ec | feat | research-lint.py (citation kind, LintContext, memory dir, sample context), research-lint-rules.yaml (memory-slug-missing, memory-path-cited, memory_citation bad sample) |
| 2 RED | 505efae3 | test | cite-bad.md (repo-path + umappp claims), cite-clean.md, 27-05-RED-T2.json |
| 2 GREEN | 6c353b47 | feat | research-lint.py (repo-path, dep-version, pins, Pins unresolved), research-lint-rules.yaml (tables, 2 rules) |

`commits: 4` is the measured `rev-list --count 2e15f2bf..6c353b47`. All four commits belong to this plan.

## HEAD report

`python3 .claude/scripts/research-lint.py` exits 0. It reports 136 findings (error 25, warn 84, info 27; 125 before this plan), with `Memory dir: present` (this machine) and `Pins unresolved: 0`. The new rules report repo-path-missing 7, memory-slug-missing 0, memory-path-cited 0 and dep-version-mismatch 4. No research doc uses the D-08 form yet, and none names the memory directory.

### dep-version-mismatch (all 4 HEAD findings)

| Finding | Literal | Verdict |
|---------|---------|---------|
| umap-dimensionality-reduction-audio-plugins.md:640 | `GIT_TAG v3.2.0` (umappp on :638) | **TP**: the example pins v3.2.0; the repo pins v3.3.2 |
| umap-dimensionality-reduction-audio-plugins.md:30 | `**Latest release:** v3.2.0` (umappp in the URL on :27) | **TP (stale)**: "latest release" is out of date; the repo already pins v3.3.2 |
| framework-updates-2026-07.md:41 | `### ANIRA v2.0.3 → v2.2.1` | **TP (historical)**: the heading names the then-pin v2.0.3; the repo now pins v2.1.0. It is a dated review, so Phase 29 may suppress it with a reason rather than edit it |
| framework-updates-2026-07.md:57 | `latest ANIRA tag is **1.26.0**` | **FP**: 1.26.0 is the ORT version coupled to the tag, stated next to the ANIRA name. Proximity cannot separate them; it needs a suppression |

Tightening review: the first run, using the plan's attribution as written, gave 13 findings. 9 were removed as avoidable FPs:
- fw:19: a pluginval table row charged to umappp from the row above. Table rows are now attributed from their own line only.
- fw:48: an ANIRA tag/ORT table row, now covered by the same table-row rule.
- fw:61 and :62: nanoflann changelog versions under a heading that states the pin 1.10.1. The naming line now exempts them.
- fw:132 and :151: ORT versions. ORT now competes for attribution as an unpinned name.
- fw:140: a JUCE 8.0.11 heading after a paragraph naming umappp. The look-back stops at a blank line.
- fw:179: a header-only rollback item charged to ANIRA from the previous list item. List items now look at themselves only.

One TP is lost: fw:177. That line, "**ANIRA/ORT** — restore `GIT_TAG v2.0.3`", is a stale rollback target, but ORT is the nearest name before v2.0.3, so it wins attribution. This is recorded as a known miss.

### repo-path-missing (7)

Lines on HEAD with a backticked token under a known root: 95 at plan time. After a first run, 6 FPs were removed:
- 5 `modules/juce_*` tokens: JUCE-tree paths at framework-updates :111, :112 and repo-modernization :43, :45, :47. These are now skipped by `repo_path_skip`.
- 1 en-dash range: multi-effect-sequencer-reuse-audit.md:69 `plugins/O-Freeze/Source/PluginProcessor.h:67–123`. The strip now accepts an en dash.

All 7 remaining findings are TP stale paths:
- framework-updates :127 and microtonal-dorico-integration :104: `scripts/juce-patches/note-expression-juce-8.0.4.patch`. Only the 8.0.9, 8.0.14 and 8.0.15 patches exist.
- generative-plugins-research-synthesis :276: `docs/generative-audio-algorithms-reference.md`. The file now lives in research/.
- repo-modernization-audit :88: `.claude/skills/plugin-planning/references/stage-0-research.md`. The file is absent.
- stutter-effects-research-findings :46, :48, :49: `plugins/tache_plugins/Scatter/...`. The tree was removed.

## TDD record

- **Task 1 RED (eb24baad):** the `27-05-red_t1.py` probe (session scratchpad, 9 unittest tests) ran against the 27-04 engine. Its target, `test_missing_slug_reported_with_fixture_dir`, failed: the finding lines were `[] != ['28']`, because there was no citation kind. Six more tests failed for the same missing feature: the flag, the absent-dir summary, wrong case, memory-path, the JSON summary and the absolute-path test. The absolute-path test also caught the 27-02 memory_citation bad sample at registry :145. 2 guard tests passed. `gsd_run check tdd-red-evidence` returned `RED_EVIDENCE_OK`.
- **Task 1 GREEN (e2c318ec):** 9 of 9 pass. Tracer gate: end-of-phase mode with automated-only verify. The plan's verify was re-run after the commit (`present=1 absent=0 stderr_bytes=0`, self-test rc 0), so execution expanded to Task 2.
- **Task 2 RED (505efae3):** the `27-05-red_t2.py` probe (11 tests) ran against e2c318ec. Its target, `test_cite_bad_exactly_three`, failed: only (28, memory-slug-missing) was reported. 6 tests failed and 5 passed. The 5 are no-finding guards that a missing check satisfies vacuously; at GREEN they are paired with the bad-side tests. `RED_EVIDENCE_OK`.
- **Task 2 GREEN (6c353b47):** 11 of 11 pass, and the Task 1 probe still passes 9 of 9.
- **REFACTOR:** none.

## Verification

| Check | Result |
|-------|--------|
| Task 1 verify | `present=1 absent=0 stderr_bytes=0`, rc 0 |
| Task 2 verify 1 | `findings=3 path=1 mem=1 dep=1`, `clean_findings=0`, rc 0 |
| Task 2 verify 2 | umap :640 reported (1), `  Pins unresolved: 0`, lint rc 0 |
| cite-bad, absent memory dir | 2 findings, stderr 0 bytes, `  Memory dir: absent` |
| `--self-test` | rc 0: 16 rules, 34 bad caught, 29 good clean, 4 caveat downgraded, 29 form samples |
| Self-test with `HOME=/nonexistent RESEARCH_LINT_MEMORY_DIR=/nonexistent` | same line, rc 0 (hermetic) |
| `RESEARCH_LINT_MEMORY_DIR` in script | 3 |
| `/Users/` or `/home/` in script, registry, cite-*.md, stub | 0 / 0 / 0 / 0 / 0 |
| Stub line count | 1 |
| `--json` grep `$HOME` | 0. The summary adds `memory_dir: present`, `pins_unresolved: 0` |
| `name: umappp` / `repo_path_roots` in registry | 1 / 3 |
| framework-updates :18 / :68 dep-version-mismatch on HEAD | 0. Mutation with the exemption removed: self-test 3 FAIL, grep 2 |
| `--root <tmp>` with no plugin tree | `Pins unresolved: 3`, no dep finding, rc 0 |
| Suppression fixture diff | empty |
| `test-research-lint-fixture-commit.sh` | rc 0, PASS |
| `check-research-corpus.sh` | rc 0: PASS, 101 research docs, baseline 13, 88 indexed, 17 excluded |
| test-verify-freshness.sh / test-schema-passthrough.sh | rc 0 / rc 0 |

## Deviations from Plan

1. **[TDD split] Each task is two commits.** The fixtures and the RED record went in a `test` commit, and the engine and registry in a `feat` commit with the plan's message. Task 1's registry rules could not go in the RED commit as 27-04's did: the old engine rejects `kind: citation` at load, which is a load failure (INVALID_RED). The 27-05-RED-T*.json files are outside `files_modified`, following the 27-02 and 27-04 precedent.
2. **[Rule 3] The forms.memory_citation bad sample was rewritten.** The `(memory: \`/Users/me/.claude/memory/...\`)` sample from 27-02 failed the plan's acceptance criterion (no `/Users/` in the registry). It now holds a `~/.claude/projects/-x-.../memory/...md` path. It is still a non-matching bad sample.
3. **[Rule 1] dep-version attribution was tightened beyond "same line or the previous 3 lines".** The plan asks for this when an FP is avoidable. The changes are paragraph-bounded look-back, nearest-name attribution, block-start lines looking at themselves only, unpinned competitor names (new registry key `dep_unpinned_names`) and the naming-line pin exemption. Net result on HEAD: 13 → 4. One TP was lost (fw:177).
4. **[Rule 1] Two repo-path additions.** The new registry key `repo_path_skip` (`^modules/juce_`) removed 5 FPs. The suffix strip now accepts an en dash, which removed 1 FP.
5. **[Rule 2] Config validation for the new tables.** pins are checked for one capture group, a repo-relative file and unique names. Sample contexts are checked for known keys and x.y.z versions. A defect is a ConfigError (exit 1), consistent with the existing registry validation.
6. **Interface choice: a sample may be a `{text, context}` mapping.** The plan named a `context:` field without fixing where it sits. A per-sample mapping lets the bad and good samples of one rule use different contexts (for example memory null versus present). Forms samples stay plain strings.

**Total deviations:** 6 (2 Rule 1, 1 Rule 2, 1 Rule 3, 2 process / interface notes). **Impact:** none on SC3. The fixture checks pass with exact counts.

## Notes for 27-07 (README reconciliation; research/README.md not edited here)

- The rule ids and severities in README rows :236-239 match the shipped rules (`repo-path-missing` error, `memory-slug-missing` error, `memory-path-cited` error, `dep-version-mismatch` warn).
- **repo-path-missing (:236):** the README says "a backticked repo-relative path". The check covers only tokens starting with one of the `repo_path_roots` (11 top-level dirs, case-sensitive). It skips tokens holding `* ? { < $` and `modules/juce_*` tokens (`repo_path_skip`). It strips `:<line>[-–<line>]` and `#anchor`, and a path whose `..` leaves the root is missing. It checks prose and fences.
- **memory-slug-missing (:237):** only the D-08 backticked form, and only outside fences. Comparison is exact case against file names.
- **memory-path-cited (:238):** matches `.claude/projects/<x>/memory` with any prefix, and `~`, `$HOME` or absolute `.../.claude/memory`, in prose and fences.
- **dep-version-mismatch (:239):** "next to" means the nearest name on the line, or within 3 previous lines of the same paragraph. Heading, list-item and table-row lines are attributed from their own line only. The unpinned names ORT, ONNX Runtime, onnxruntime, JUCE, CMake, pluginval and Eigen compete. The pin stated on the line or on the naming line exempts the literal.
- **Missing from the README:** `--memory-dir DIR`, env `RESEARCH_LINT_MEMORY_DIR` and the derived default (`~/.claude/projects/<repo path with non-alphanumerics as ->/memory`). Also missing are the summary lines `  Memory dir: present|absent` and `  Pins unresolved: <n>`, and the JSON `summary.memory_dir` / `summary.pins_unresolved`.
- The Edge LINT-02 flagged assumption still stands. Markdown link targets, bare unbackticked paths, URL fetch dates and `[UNVERIFIED]` tags are not checked.

## Requirements

LINT-02 is **not** ticked. 27-07 also declares it and has no SUMMARY yet, so the requirement is not fully delivered by this plan alone.

## Known Stubs

None. The lint-memory stub is an intentional fixture: only its file name is used.

## Threat Flags

None beyond the plan's register:
- T-27-13 is mitigated. The memory path is derived at run time, the summary and JSON say only present/absent, and the greps show 0.
- T-27-14 is mitigated. Only `os.listdir` names are read, and the stub is 1 line.
- T-27-15 is mitigated. Paths are resolved component by component through `os.listdir` under --root, and a `..` that would leave the root returns missing before any lookup.

## Self-Check: PASSED

- Created files exist: cite-bad.md, cite-clean.md, lint-memory stub, 27-05-RED-T1.json, 27-05-RED-T2.json.
- Commits eb24baad, e2c318ec, 505efae3 and 6c353b47 are ancestors of HEAD.
