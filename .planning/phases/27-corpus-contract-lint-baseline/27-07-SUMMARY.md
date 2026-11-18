---
phase: 27-corpus-contract-lint-baseline
plan: 07
subsystem: research-tooling
status: complete
tags: [research-corpus, research-lint, gate, self-test, baseline, sc1, sc5, tool-08]
requires:
  - "27-01: corpus gate CHECKs 1-10, self-test S1-S19, ST_TOTAL, lint slot marker"
  - "27-02..27-06: research-lint.py (21 rules), registry pins, lint fixtures, --today / --memory-dir / summary lines"
  - "27-03: research/README.md hub-anchor and lint-rules tables"
provides:
  - "CHECK 11 (contract README): README present, H1 line 1, unindexed, generator exclusion probe, anchor set = --list-anchors, (id, severity) = --list-rules"
  - "CHECK 12 (lint report): lint --self-test, report-mode corpus run (rc 0, doc count, JUCE pin, Pins unresolved 0, summary shown), six fixture expectations, run-time fresh doc"
  - "build_tree copies research-lint.py, research-lint-rules.yaml and every registry pins[].file"
  - "Self-test S20-S26 (26 of 26 caught)"
  - ".planning/research-lint-baseline.json and .txt: warn-only HEAD baseline (27b9742b, 2026-11-17)"
affects:
  - "Every later v1.6 plan: the corpus check now includes the lint (report mode) and the README contract"
  - "Phase 28: new hub anchors must be added to the registry and the README table together, or CHECK 11 fails"
  - "Phase 33 (LINT-04): goes strict against .planning/research-lint-baseline.*"
tech-stack:
  added: []
  patterns:
    - "Fixture expectations reduced to '<line> <severity> <rule-id>' and compared as sorted rule-id lists"
    - "Lint runs inside the gate are dated (--today 2026-11-17) except the run-time fresh-doc probe"
key-files:
  created:
    - .planning/research-lint-baseline.json
    - .planning/research-lint-baseline.txt
  modified:
    - .claude/scripts/check-research-corpus.sh
    - research/README.md
decisions:
  - "CHECK 12 fails only when the lint cannot run cleanly (self-test, rc, doc count, JUCE pin, unresolved pins) or a lint fixture drifts; corpus finding counts never fail it"
  - "Baseline run with --today 2026-11-17 and the derived memory dir (no --memory-dir flag); report is byte-identical with the memory dir absent because no doc uses the D-08 form yet"
  - "CHECK 11 treats README.md under any research/ subdirectory as forbidden in the index (basename check, stricter than research/README.md only)"
metrics:
  duration: "~15 min wall (two self-test runs of 140 s and 202 s)"
  completed: 2026-11-17
estimate:
  tokens: 60000
  tasks: 3
actuals:
  tokens: 52600
  tasks: 3
  commits: 3
plan_head_before: c415aa7851ba738e0fb7eb11b3a7ef5a6f0129e6
plan_head_after: 27c938cc68fa23a386ec45296d1d667d5f3b9a7f
requirements-completed: [TOOL-08, LINT-01, LINT-02, LINT-03]
---

# Phase 27 Plan 07: lint wired into the corpus check, README contract gate, HEAD baseline Summary

`check-research-corpus.sh` now runs research-lint in report mode (CHECK 12) and checks the README contract against the registry (CHECK 11). The seven new negative controls bring the self-test to 26 of 26. A dated, warn-only lint baseline for HEAD 27b9742b is committed under `.planning/`.

## Commits

| Task | Commit | Type | Files |
|------|--------|------|-------|
| 1 (tracer) CHECK 12 core, build_tree lint inputs, S26 | 1f9905d9 | test | check-research-corpus.sh |
| 2 CHECK 11, CHECK 12 fixture expectations, S20-S25, README reconciliation | 27b9742b | test | check-research-corpus.sh, research/README.md |
| 3 warn-only baseline | 27c938cc | docs | .planning/research-lint-baseline.json, .planning/research-lint-baseline.txt |

Tracer gate (Task 1): end-of-phase mode with automated verify. I re-ran it end to end: gate rc 0 with the lint summary shown, and in the self-test S0 passed and S26 was caught (20 of 20, 140 s). Execution then expanded to Task 2.

## Self-test mutation tokens (each listed on exactly one line by `grep -nF` in its target)

| Case | Target | MUT_OLD → MUT_NEW | Caught by |
|------|--------|-------------------|-----------|
| S20 | generate-resource-index.py:206 | `if f.name != "README.md"` → `if True` | CHECK 11 exclusion probe (README.md read, named on stderr) |
| S21 | research/README.md:212 | ``| `host-au-cache` |`` → ``| `host-au-cache-renamed` |`` | CHECK 11 anchor-set diff |
| S22 | research-lint-rules.yaml:363 | `      - 'getLatencySamples\(\)\s*(const\s*)?(noexcept\s*)?override'` → `      - 'zzzqqq-latency-override-broken'` | CHECK 12 lint-suppression.expected diff (lines 31/37/42/56 lose their finding) |
| S23 | research-lint.py:861 | `if valid and valid.group("reason").strip():` → `if valid:` | CHECK 12 lint self-test and suppression fixture |
| S24 | research-lint.py:904 | the `check_memory_slug` docstring → docstring + `return []` | CHECK 12 lint self-test and cite-bad (no memory-slug-missing) |
| S25 | research-lint-rules.yaml:918 | `max_age_days: 180` → `max_age_days: 100000` | CHECK 12 lint self-test and stale-age |
| S26 | research-lint.py:1457 | `return lint_run(registry, active, root, args.paths, args.json_path, ctx)` → `return 1 + lint_run(...)` | CHECK 12 corpus run rc |

## Baseline (HEAD 27b9742b, `--today 2026-11-17`)

The run lints 101 docs with 21 rules and reports 309 findings (error 42, warn 240, info 27), with 0 suppressed, `Memory dir: present`, `Pins unresolved: 0` and `JUCE pin: 8.0.15`. This matches the expected HEAD figure of 21 rules and 309 findings exactly.

Determinism checks:
- A second run gave byte-identical JSON and stdout.
- With `RESEARCH_LINT_MEMORY_DIR=/nonexistent`, the output is identical except for the `Memory dir:` line.
- Both files contain 0 occurrences of `$HOME` and of `/Users/`.

The `.txt` file has a 21-line `#` header, the 28-line summary block and 309 finding lines. Line 3 names the SHA and the date.

Linted-input precondition: `git status --porcelain` over `research`, the JUCE pin, both pin CMakeLists.txt files, the lint and its registry was empty before the run.

## Verification

| Check | Result |
|-------|--------|
| `bash .claude/scripts/check-research-corpus.sh` | rc 0 after each task and after the baseline commit. CHECK 11 and CHECK 12 are green, and the summary block is shown: `PASS — 101 research docs, baseline 13, 88 indexed, 17 excluded` |
| `--self-test` (final) | rc 0, S0 pass, `26 of 26 mutations caught`, 202 s. S20/S21 report `CHECK 11 (contract README): caught` and S22-S26 report `CHECK 12 (lint report): caught`. caught=26, bad=0 |
| `tests/test-research-lint-fixture-commit.sh` | rc 0 (`research-lint fixture-commit proof: PASS`) |
| `--help` | 5 Usage lines (header lines 3-7): `CHECKs 1-12 (~6 s)`, `~4 min` |
| `grep -c 'CHECK 12 (lint report)'` / `'PHASE 27 LINT SLOT'` / `'research-lint-rules.yaml'` | 8 / 0 / 2 |
| `grep -c 'CHECK 11 (contract README)'` / `'run_case S2[0-6] '` / `-- '--today 2026-11-17'` | 12 / 7 / 2 |
| git calls in the gate | none (the only match is the "Never calls git" comment) |
| `git status --short research/ .claude/scripts/fixtures/ .claude/resource-index.json .claude/frontmatter-issues.txt` | empty after the gate and both self-tests |
| Baseline JSON | documents 101, rules 21, findings 309. The `.txt` has 309 `^research/` lines and 21 `^  rule ` lines |
| README tables vs registry | 21 rule rows equal `--list-rules` (id, severity), and 24 anchor rows equal `--list-anchors` |

## Deviations from Plan

1. **[Rule 2 / dispatch carry-over] research/README.md reconciled with the shipped lint (Task 2).** The plan's step 3 said to touch the README only if the rule-table equality failed, and it did not fail. The 27-03 to 27-06 summaries had handed over reconciliation notes, and the dispatch required them, so the README was brought into line with what runs. Severity columns are unchanged.
   - **Pattern rules.** Caveated hits are downgraded to info with ` (caveat nearby)`, never cleared. Rows changed: coeffs-make-rt, oversampler-no-chunk, iir-default-ctor and setlatency-outside-processor.
   - **Pattern scope.** coeffs-make-rt exempts `ArrayCoefficients::make*`. setlatency-outside-processor matches only calls with an argument. latency-override, iir-default-ctor, stock-synthesiser and oversampler-no-chunk also match backticked prose.
   - **Citation rules.** The rows now give the exact scope of each check (repo_path_roots, skip tokens, suffix stripping, D-08 outside fences, memory-path forms, dep-version attribution window).
   - **never-verified.** The row now covers missing or invalid frontmatter and gives the report line. The Staleness section now says where each finding is reported and that `JUCE pin: unresolved` skips the version check.
   - **"Running the lint".** Now documents `--today` (YYYY-MM-DD only), `--memory-dir`, `RESEARCH_LINT_MEMORY_DIR`, the derived default (described in words, no path), the full summary block, JSON `summary` keys, CHECK 11/12 and the baseline files.
   - The "reserved" marker sentence is gone, since all 21 rules exist. The `## Running the lint` claim that the corpus check runs the lint is now true.
2. **[Rule 2] Fixture runs also assert exit 0.** cite-bad with an absent memory dir also asserts `Memory dir: absent`, and cite-clean asserts `Findings: 0`.
3. **[Rule 2] build_tree rejects absolute or `..` pin paths** before copying (st_guard on each target, as the plan requires).
4. **Baseline command adds `--today 2026-11-17`.** The plan said "real date". The dispatch required an explicit date, and it is today's date, so the counts are the same.
5. **Only the lint fixtures are linted with expectations.** Following the 27-06 warning, rank-*, valid-reference and invalid-* are not linted by CHECK 12. CHECK 11's probe copies valid-reference.md only as a generator input.

## Requirements

All four are ticked: TOOL-08, LINT-01, LINT-02 and LINT-03. Phase 27 now meets each of their success criteria as shipped:
- **TOOL-08 / SC1:** the README contract exists (27-03), and CHECK 11 now proves it is unindexed and skipped before read.
- **LINT-01 / SC2:** proven on 8f348be1 by `tests/test-research-lint-fixture-commit.sh`, which was re-run here with rc 0. Reasonless suppressions are errors, pinned by the fixture plus S23.
- **LINT-02 / SC3:** the cite-bad and cite-clean expectations are pinned in CHECK 12, and S24 proves they can fail.
- **LINT-03 / SC4:** the stale-* and fresh-doc expectations are pinned in CHECK 12, and S25 proves they can fail.

LINT-04 stays with Phase 33.

## Known Stubs

None.

## Threat Flags

None. T-27-18 is mitigated: the probe root, the fresh doc and every fixture run live under `$WORK`, self-test plants stay under st_guard, and research/ and fixtures/ stay clean. T-27-19 is mitigated: both baseline files have 0 home-path hits and report the memory dir only as present or absent. T-27-20 is mitigated: branch and status were re-checked before each commit, every commit used a path-scoped pathspec, and `git show --stat` listed only the plan's files.

## Self-Check: PASSED

- check-research-corpus.sh, research/README.md, .planning/research-lint-baseline.json and .planning/research-lint-baseline.txt exist.
- Commits 1f9905d9, 27b9742b and 27c938cc are ancestors of HEAD.
