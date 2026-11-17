---
phase: 26-index-discovery-repair
plan: 04
subsystem: tooling
tags: [research-corpus, gate-script, bash, validator-baseline, verify-freshness, juce-pin]

requires:
  - phase: 26-01
    provides: "Schema 1.1.0 validator (multi-path CLI, exit 2), generator --root and byte-identical no-op regen, fixtures invalid-multi/valid-reference, is_research_doc_path"
  - phase: 26-03
    provides: "D-10 fixes; validator failing set is exactly the 13-doc baseline; 88 indexed"
provides:
  - ".claude/scripts/check-research-corpus.sh: single corpus gate, CHECKs 1-5, PHASE 27 LINT SLOT marker, --self-test reserved for 26-07"
  - ".claude/scripts/fixtures/research-validator-baseline.txt: frozen shrink-only baseline, 13 paths"
  - ".claude/scripts/verify-freshness.py: JUCE pin read from .github/juce-version.txt (read_juce_pin), --all refused with exit 1 in every flag order"
affects: [26-05, 26-06, 26-07, 27, 29, 33, check-research-corpus]

actuals:
  tokens: 6692     # chars/4: corpus script + baseline (new) + verify-freshness diff
  tasks: 3
  commits: 4       # MEASURED rev-list d27bc040..faee2c09; 3 are this plan's, 7bd95d8d is a concurrent session's O-ParametricEQ commit
plan_head_before: d27bc040e5df80ebd69599ce9bfe24372090a4cb
plan_head_after: faee2c094fa4e9c9199e0a279bbd24109c7109d0

tech-stack:
  added: []
  patterns:
    - "Gate script copies scripts/check-juce-overrides.sh: banner with CLAIMS / DOES NOT CLAIM, fail_check accumulation, one report at the end, comm set differences over LC_ALL=C sorted files"
    - "Status lines go to stdout and only failure labels 'CHECK <n> (<name>)' go to stderr, so a grep for 'CHECK [0-9]' on stderr is a clean failure detector"
    - "Anti-vacuity control inside the gate: hook-mode silence out of root is only accepted when hook mode fires on an in-root failing doc"
    - "Dangerous CLI flag disarmed twice: raw-argv scan before argparse (abbreviations included), then a post-parse check"

key-files:
  created:
    - .claude/scripts/check-research-corpus.sh
    - .claude/scripts/fixtures/research-validator-baseline.txt
  modified:
    - .claude/scripts/verify-freshness.py

key-decisions:
  - "--all is refused on the raw argv before argparse, so even an invalid companion flag (--all --bogus) exits 1 rather than argparse's 2; --all also left the --check mutually exclusive group so --check --all reaches the refusal"
  - "CHECK 3 also asserts the generator's skipped set equals the on-disk baseline in both directions, not only the count"
  - "CHECK 4 also asserts the temp-root index holds exactly disk minus baseline docs"
  - "CHECK 5 snapshots the two tracked outputs right after CHECK 3, so a CHECK 4 --root run leaking into the real tree is caught too"
  - "--juce-version override is not format-validated (unchanged behaviour); only the pin file is"

patterns-established:
  - "Every later v1.6 plan's acceptance check: bash .claude/scripts/check-research-corpus.sh exits 0"
  - "The validator baseline only shrinks; CHECK 1 forces a removal when a listed doc starts passing"

requirements-completed: [TOOL-09, TOOL-06]

coverage:
  - id: D1
    description: "CHECK 1 runs the validator once over all 101 docs and matches the failing set to the 13-entry baseline in both directions; fails on unlisted failure, listed-but-passing, missing, duplicate, unsorted; empty baseline works"
    requirement: TOOL-09
    verification:
      - kind: integration
        ref: "bash .claude/scripts/check-research-corpus.sh -> rc 0, 'CHECK 1: 101 docs validated, 13 failing, baseline 13.'"
        status: pass
      - kind: integration
        ref: "scratchpad neg1.sh temp-tree controls: listed-but-passing, unlisted-failure, listed-missing, duplicate, unsorted, empty-baseline-failing -> rc 1 with CHECK 1 label; unchanged, empty-baseline-clean, CRLF baseline -> rc 0"
        status: pass
      - kind: other
        ref: "diff baseline vs validator failing set (plan Task 1 verify 2) -> no output"
        status: pass
    human_judgment: false
  - id: D2
    description: "CHECKs 2-5: fixtures and hook scope, exact indexed count (88 = 101 - 13), skip-and-report on a temp root, byte-identical no-op regen; PHASE 27 LINT SLOT marker"
    requirement: TOOL-09
    verification:
      - kind: integration
        ref: "plan Task 2 verify 1-3 -> rc 0; 'Documents indexed: 88' on stdout; no CHECK label on stderr"
        status: pass
      - kind: integration
        ref: "scratchpad neg2.sh sabotaged copies: count+1, count-1, non-integer, missing line -> CHECK 3; skip line removed -> CHECK 3+4; index_unchanged disabled -> CHECK 5; fixture down to 2 errors -> CHECK 2; hook root guard removed -> CHECK 2"
        status: pass
    human_judgment: false
  - id: D3
    description: "verify-freshness reads the pin from .github/juce-version.txt (8.0.15), refuses --all with exit 1 in every flag order, fails loud on a missing/empty/non-semver pin; no real doc stamped"
    requirement: TOOL-06
    verification:
      - kind: unit
        ref: "scratchpad test-verify-freshness.sh (TAP, 9 cases) -> 9/9 ok; RED run 0/9 with RED_EVIDENCE_OK"
        status: pass
      - kind: integration
        ref: "plan Task 3 verify 1-3 -> rc 0; git diff --quiet -- research -> 0"
        status: pass
    human_judgment: false

duration: 7min
completed: 2026-11-17
status: complete
---

# Phase 26 Plan 04: Corpus Check Command and Disarmed Freshness Tool Summary

**`bash .claude/scripts/check-research-corpus.sh` is now the one corpus gate. It validates all 101 research docs against a frozen 13-doc baseline (CHECK 1), proves the validator fixtures and hook scope (CHECK 2), requires exactly 88 indexed docs from a visible generator run (CHECK 3), proves skip-and-report on a temp root (CHECK 4), and proves a byte-identical no-op regen (CHECK 5). `verify-freshness.py` now stamps the pin from `.github/juce-version.txt` (8.0.15) and refuses `--all` with exit 1 whatever flags come with it.**

## Performance

- **Duration:** about 7 min (414 s wall clock)
- **Started:** 2026-11-17T21:31:41Z
- **Completed:** 2026-11-17T21:38:35Z
- **Tasks:** 3
- **Files:** 3 (2 created, 1 modified)

## Corpus Check Output (real tree, colour codes stripped)

```
[check-research-corpus] CHECK 1: 101 docs validated, 13 failing, baseline 13.
[check-research-corpus] CHECK 2: validator fixtures, hook scope and path predicate checked.
Resource index unchanged: /Users/taylorbrook/Dev/VST-development/.claude/resource-index.json
  Documents indexed: 88
  Files skipped (invalid frontmatter): 13
[check-research-corpus] CHECK 3: 88 indexed, expected 88.
[check-research-corpus] CHECK 4: invalid fixture skipped and reported on a temp root.
[check-research-corpus] CHECK 5: no-op regeneration compared byte for byte.
[check-research-corpus] PASS — 101 research docs, baseline 13, 88 indexed.
```

Exit 0. The generator's 13 `Warning: skipped research/...` lines go to stderr as designed. No `CHECK <n>` label appears on stderr.

## Baseline (13 paths, LC_ALL=C sorted)

```
research/O-Bowed-market-research.md
research/O-Formant-market-research.md
research/O-Reed-market-research.md
research/O-Wind-market-research.md
research/bow-string-friction-models.md
research/framework-updates-2026-07.md
research/gain-staging-metering-loudness-textbook-research.md
research/gain-staging-plugin-market-research.md
research/granular-synthesis-2026-update.md
research/o-tapestop-continuous-mode.md
research/serum-2-feature-breakdown-competitive-analysis.md
research/voice-synthesis-realism.md
research/wavetable-synthesis-3d-geometry.md
```

This list is identical to the live validator failing set (the plan's diff check printed nothing). Neither D-10 doc is listed.

## Accomplishments

- **CHECK 1 (validator baseline):**
  - One validator call covers every disk doc, with stdin from `/dev/null`. Exit 2 is tolerated. Any other non-zero exit, or exit 2 with no named doc, fails.
  - The failing set is parsed from `FRONTMATTER ERROR [path]` lines and compared with `comm` both ways.
  - Missing, duplicate and unsorted entries fail.
  - CR is stripped from the baseline.
  - The validator's reasons are printed for any new failure.
- **CHECK 2 (validator fixtures):**
  - `invalid-multi.md` exits 2 with exactly 3 errors, naming `'not-a-domain'`, `501 chars exceeds maxLength 500` and `'zh-Hans'`.
  - `valid-reference.md` exits 0 with empty stderr.
  - Hook mode on the out-of-root fixture exits 0 silently. A control run shows hook mode does fire (exit 2) on an in-root baseline doc.
  - `is_research_doc_path` is False for `.planning/research/x.md` and True for `research/x.md`.
- **CHECK 3 (generator count):**
  - The generator runs on the real tree and its output stays visible.
  - It must exit 0.
  - `Documents indexed: N` must equal disk docs minus baseline entries. A missing line or a non-integer value fails.
  - The skipped set must equal the on-disk baseline.
- **CHECK 4 (skip-and-report):**
  - Runs `--root` on `$WORK/skiproot`: a research copy plus the invalid fixture.
  - The generator must exit 0 and name the fixture on stderr.
  - It must still write the index, without the fixture and holding exactly 88 docs.
- **CHECK 5 (no-op regen):**
  - The sha256 of the index and the issues file is taken after CHECK 3. After `sleep 1` and a re-run, both must be unchanged.
- `# --- PHASE 27 LINT SLOT (report mode) ---` sits before the final report. `--self-test` prints "not implemented" and exits 1 (Plan 26-07).
- The script never calls git (acceptance grep = 0) and runs on bash 3.2.57. All scratch output goes under `mktemp -d` with `trap cleanup EXIT`. Afterwards, `git status --untracked-files=all -- research .claude/scripts` showed no stray files.
- **verify-freshness.py:**
  - `DEFAULT_JUCE_VERSION = "8.0.4"` is gone.
  - `read_juce_pin()` strips the file and requires `^\d+\.\d+\.\d+$`. Otherwise it prints `Error: cannot read JUCE pin from .github/juce-version.txt: <reason>` and exits 1.
  - `--check` prints `JUCE pin: 8.0.15 (.github/juce-version.txt)` first.
  - `--all` is refused before argparse runs (raw argv, abbreviations `--al`/`--a` included) and again after it.
  - `batch_update` refuses an empty file list.

## verify-freshness Temp-Copy Test Results

Every write happened in a `mktemp -d` copy holding the script, one copied doc and a pin file. `git diff --quiet -- research` was 0 before and after every run.

| # | Case | RED (pre-change) | GREEN |
|---|---|---|---|
| 1 | `--check` (real tree, read-only) prints `JUCE pin: 8.0.15` | not ok: first line was `Freshness check ...` | ok |
| 2 | `--all` exits 1, stderr `--all is disabled`, doc unchanged | not ok: rc 0, doc stamped | ok |
| 3 | `--all research/d.md` | not ok: rc 0, doc stamped | ok |
| 4 | `--juce-version 9.9.9 --all` | not ok: rc 0, doc stamped | ok |
| 5 | explicit file stamps `juce_version: "8.0.15"` and today | not ok: stamped `"8.0.4"` | ok |
| 6 | pin `  8.0.15  \n\n` yields 8.0.15 | not ok: `"8.0.4"` | ok |
| 7 | empty pin: exit 1, names `.github/juce-version.txt`, doc unchanged | not ok: rc 0, stamped | ok |
| 8 | missing pin | not ok: rc 0, stamped | ok |
| 9 | non-semver pin `8.0` | not ok: rc 0, stamped | ok |

Extra flag-order probes (bash, temp copy), each exit 1 with the doc unchanged: `--check --all`, `--al`, `--a`, `--all --bogus`, `--juce-version --all`, `--threshold x --all`, `research/d.md --all`. With no args the tool still prints help and exits 1. `--juce-version 8.1.0 research/d.md` still overrides the pin.

The plan's three Task 3 `<automated>` checks all returned rc 0.

## TDD Evidence (Task 3, tdd="true")

- **RED:**
  - `test-verify-freshness.sh` is a TAP script in the session scratchpad, not committed. Against the unmodified tool it reported 0/9 ok, exit 1.
  - The `gsd-tools check tdd-red-evidence` record for target `'--all' refused with exit 1, doc unchanged` returned `RED_EVIDENCE_OK` (format tap, 9 tests, 9 fail, no report errors).
  - Semantic assessment: every case ran and failed on its planned assertion (exit code, stamped value, missing pin line, doc hash). None failed on load, syntax or a fixture fault.
- **GREEN:** the same script reported 9/9 ok, exit 0.
- **REFACTOR:** no separate step. The raw-argv pre-scan was added inside GREEN (see Deviations).
- No `test(...)` commit. The project has no `workflow.tdd_mode`, the plan prescribes one path-scoped commit per task, and the test writes only to `mktemp -d` copies. This matches how Plan 26-01 recorded its TDD evidence.

## Task Commits

1. **Task 1 (tracer): corpus check CHECK 1 and the 13-path baseline:** `186be775` (feat)
2. **Task 2: CHECKs 2–5 and the Phase 27 slot:** `f938eccd` (feat)
3. **Task 3: verify-freshness pin from file, --all refused:** `faee2c09` (feat)

**Tracer gate:** the run is interactive (`_auto_chain_active: false`, no `auto_advance`), `human_verify_mode` defaults to `end-of-phase`, and the tracer's verify is automated-only. The committed tree was confirmed identical to HEAD and the corpus check was re-run: exit 0, PASS. Expansion continued without a checkpoint.

**Commit hygiene:** before each commit:
- The root-pin guard ran (rc 0).
- `git branch --show-current` (main) and `git status --short` were checked.
- Nothing else was staged.

Every commit was path-scoped (`git commit -- <paths>`). Each `git show --stat HEAD` listed only the task's files, with no deletions. `.claude/resource-index.json` and `.claude/frontmatter-issues.txt` were left unstaged for Plan 26-05 (the generator reported "unchanged" on every run).

**Ledger:** `git rev-list --count d27bc040..faee2c09` = 4. Three of those commits are this plan's. `7bd95d8d` is another session's O-ParametricEQ commit that landed between Task 2 and Task 3, and it touches none of this plan's files.

## Files Created/Modified

- `.claude/scripts/check-research-corpus.sh` (new, 384 lines, executable): the corpus gate.
- `.claude/scripts/fixtures/research-validator-baseline.txt` (new): a 16-line `#` header plus 13 paths.
- `.claude/scripts/verify-freshness.py` (+92/−25): pin from file, `--all` disarmed.

## Decisions Made

See `key-decisions` in the frontmatter. The main ones:
- `--all` is checked on the raw argv before argparse.
- CHECK 3 compares the skipped set as well as the count.
- CHECK 5's snapshot is taken before CHECK 4.

## Deviations from Plan

**1. [CLAUDE.md precedence] Committed on `main` although gsd-tools reports it as protected**
- **Found during:** Task 1 commit
- **Resolution:** the project is trunk-based and the orchestrator directed commits on `main`. Every commit was path-scoped, with fresh branch and status checks. This is the same handling as Plans 26-01 to 26-03.
- **Commits:** 186be775, f938eccd, faee2c09

**2. [Rule 2 - Missing critical] `--all` refused before argparse, not only after**
- **Found during:** Task 3 GREEN probes
- **Issue:** with only the post-parse check, `--all --bogus` exited 2 (an argparse usage error) instead of 1. `--check --all` also hit the old mutually exclusive group. Neither stamped anything, but the must-have requires exit 1 regardless of other flags.
- **Fix:** `_argv_requests_all()` scans the raw argv up to a bare `--`, catching `--all` and its abbreviations. `--all` was also moved out of the mutually exclusive group. The post-parse check stays as a second line of defence.
- **Verification:** 7 extra flag-order probes all exit 1 with the doc unchanged.
- **Commit:** faee2c09

**3. [Rule 2 - Anti-vacuity] Extra assertions beyond the plan's minimum**
- CHECK 2 adds a hook-mode firing control on an in-root baseline doc.
- CHECK 3 checks the skipped set in both directions.
- CHECK 4 checks the temp index doc count.
- Each was negative-controlled (neg2.sh), and each only adds failure conditions.
- **Commit:** f938eccd

**4. [Process] Verify scratch files moved to the session scratchpad**
- Task 2 verify 1 writes `cc-err.txt` to the repo root. It was run against the scratchpad instead, so nothing transient landed in the shared checkout. The assertions are the same.

**Total deviations:** 1 CLAUDE.md-driven process deviation, 2 Rule 2 hardenings and 1 scratch-path relocation. **Impact:** no scope change. The checks are only stricter.

## Issues Encountered

- During the GREEN probes, three probes appeared to stamp a file. The cause was the harness, not the tool: the Bash tool's shell is zsh, so an unquoted `$v` stayed one argv word, and argparse treated `--check --all` as a positional filename. Re-run under `bash -c`, all probes exit 1. The TAP suite always ran under bash and was unaffected.

## Known Stubs

- `.claude/scripts/check-research-corpus.sh` `--self-test` branch prints "not implemented yet (Plan 26-07)" and exits 1. This is intentional and plan-mandated. Plan 26-07 implements it.

## User Setup Required

None.

## Next Phase Readiness

- Plan 26-05 (discovery re-enable) and every later plan can use `bash .claude/scripts/check-research-corpus.sh` as its acceptance check.
- Plan 26-07 adds the discovery smoke, exclusion and determinism checks as CHECKs 6–9 above the PHASE 27 LINT SLOT marker. It also implements `--self-test`. The `CHECK <n> (<name>)` labels are on stderr, ready for its greps.
- `discover-resources.py --stage 2 --role dsp` still exits 1 with `KeyError: 'stages'`. This plan did not touch it.

## Self-Check: PASSED

- Created files exist:
  - `.claude/scripts/check-research-corpus.sh` (executable)
  - `.claude/scripts/fixtures/research-validator-baseline.txt`
- Commits 186be775, f938eccd and faee2c09 are ancestors of HEAD.
- Task 1 acceptance criteria:
  - 13 baseline paths.
  - 0 D-10 docs listed.
  - CHECK 1 label count 9.
  - 0 `git ` outside comments.
  - The script is executable.
  - The corpus check exits 0.
  - stat lists 2 files.
- Task 2 acceptance criteria:
  - CHECK 5 label count 4, `sleep 1` count 1, `--root` count 2, `mktemp -d` count 2, `trap ` count 1.
  - The corpus check exits 0.
  - No stray files.
  - stat lists 1 file.
- Task 3 acceptance criteria:
  - `DEFAULT_JUCE_VERSION = "8.0.4"` count 0.
  - `juce-version.txt` count 3, `is disabled` count 2, `def read_juce_pin` count 1.
  - `git diff --quiet -- research` exits 0.
  - The corpus check exits 0.
  - stat lists 1 file.
- Plan-level verification:
  - The corpus check exits 0 and prints `Documents indexed: 88`.
  - `--check` prints `JUCE pin: 8.0.15`.
  - `git diff --quiet -- research` exits 0.
  - discover exits 1 with `KeyError: 'stages'`.
  - discover-resources.py has no commits since d27bc040.

---
*Phase: 26-index-discovery-repair*
*Completed: 2026-11-17*
