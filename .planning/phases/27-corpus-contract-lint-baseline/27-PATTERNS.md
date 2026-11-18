# Phase 27: Corpus Contract & Lint Baseline - Pattern Map

**Mapped:** 2026-11-17
**Files analyzed:** 10 (5 new, 5 modified)
**Analogs found:** 9 / 10 (`research/README.md` has no in-repo analog; use CONTEXT.md D-01..D-11)

All analogs below are git-tracked (`git ls-files` verified for `.claude/scripts/*`, fixtures, baseline).

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|---|---|---|---|---|
| `.claude/scripts/research-lint.py` (new) | utility / CLI gate | batch, file-I/O, transform | `.claude/hooks/validators/validate-research-frontmatter.py` (CLI + exit codes) + `.claude/scripts/generate-resource-index.py` (rglob, `--root`, import of shared module) | role-match |
| `.claude/scripts/research-lint-rules.yaml` (new) | config (rules as data) | n/a | `.claude/resource-index.schema.json` (data contract loaded by script) | partial |
| `.claude/scripts/fixtures/research/lint-*.md`, `cite-*.md`, `stale-*.md` (new) | test fixture | n/a | `.claude/scripts/fixtures/research/rank-c-needs-fix.md` | exact |
| `.planning/research-lint-baseline.{json,md}` (new; location at discretion) | baseline report | batch output | `.claude/scripts/fixtures/research-validator-baseline.txt` | role-match |
| `research/README.md` (new) | doc / contract | n/a | none | no analog |
| `.claude/scripts/check-research-corpus.sh` (mod) | test gate | batch | itself (CHECK 9 block + S12-S16 cases) | exact |
| `.claude/scripts/research_frontmatter.py` (mod, CR-04) | utility | transform/validate | itself `entry_errors()` lines 133-155 | exact |
| `.claude/scripts/generate-resource-index.py` (mod, CR-04) | utility | batch | itself `preflight()` lines 56-72 | exact |
| `.claude/scripts/verify-freshness.py` (mod, CR-02) | utility | file-I/O rewrite | `research_frontmatter.FRONTMATTER_PATTERN` (line 24) for frontmatter confinement | exact |
| `.planning/phases/26-index-discovery-repair/26-REVIEW-DISPOSITION.md` (mod) | doc | n/a | its own CR-03 "fixed" row (line ~106) | exact |

## Pattern Assignments

### `.claude/scripts/research-lint.py` (CLI gate, batch)

**Imports / shared-module pattern** — copy `generate-resource-index.py` lines 32-46:
```python
import argparse
import json
import os
import re
import sys
from datetime import date, datetime, timezone
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
sys.path.insert(0, str(SCRIPT_DIR))
import research_frontmatter  # noqa: E402
```
Read frontmatter ONLY via `research_frontmatter.parse_frontmatter_text(content)` (returns `(mapping, None)` or `(None, reason)`, lines 43-72). Use `research_frontmatter.PROJECT_ROOT` as default root.

**Doc enumeration** — `generate-resource-index.py` line 169 (README excluded, sorted, posix rel path line 175):
```python
md_files = sorted(f for f in research_dir.rglob("*.md") if f.name != "README.md")
rel_path = md_file.relative_to(root).as_posix()
```
Lint must also accept explicit paths (fixtures live outside `research/`), like validator `cli_mode` (validator lines 117-133).

**`--root` arg** — `generate-resource-index.py` lines 225-238:
```python
parser.add_argument("--root", type=Path, default=research_frontmatter.PROJECT_ROOT, ...)
```
Needed so the self-test copy tree and the `8f348be1` fixture-commit checkout (`git worktree`/`git archive` to a temp dir) can be linted.

**Exit-code constants** — validator lines 34-36 (`EXIT_OK = 0 / EXIT_USAGE = 1 / EXIT_INVALID = 2`). Report mode always returns `EXIT_OK` (warn-only until Phase 33); a `--strict`-style path is out of scope.

**Lazy dependency import** — `research_frontmatter.py` lines 59, 140-146: import `yaml` inside the function that loads `research-lint-rules.yaml`; on ImportError print a one-line `Error: PyYAML is required ...` (generator lines 58-63) and exit 1.

**Output line** — CONTEXT: grep-friendly `path:line: severity rule-id message (memory: <slug>)`. Report-only summary goes to stdout; mirror generator's `print(f"  Documents indexed: {n}")` count lines (lines 219-220) so the corpus check can parse a count.

**First-line error helper** — generator lines 51-53 (`first_line(err)`); per-doc exceptions reported, never abort the run (generator lines 105-107).

**Staleness inputs** — JUCE pin read as in `verify-freshness.py` (`JUCE_PIN_REL = ".github/juce-version.txt"`, `JUCE_PIN_PATTERN = re.compile(r"^\d+\.\d+\.\d+$")`, lines 43-45). Threshold constant style `STALENESS_THRESHOLD_DAYS = 90` (line 40) — lint uses 180 (D-10). Do not change verify-freshness's own 90 in this phase unless planned.

**Memory dir** — no existing script resolves it (grep found none). Derive from env or `Path.home()/".claude/projects/<slugified PROJECT_ROOT>/memory"`; silently skip when absent (SC3). No hard-coded absolute path.

**Self-match pitfall** — D-07: scope Category 1 pattern rules to fenced code; suppression parse per D-01/D-02 (line before; covers whole fence when next line opens one).

---

### `.claude/scripts/research-lint-rules.yaml` (config)
No YAML config analog in `.claude/scripts/`. Follow the data-contract idea of `resource-index.schema.json` (script holds no rule list of its own — mirror the validator docstring promise "This file holds no field, enum or limit list of its own", validator lines 5-7). Seed rows from `.planning/research/STACK.md` §"Lint Rule Set (seed)"; fields: `id` (slug, D-03), `severity`, `scope` (fenced/body/frontmatter), `pattern`, `requires_nearby`, `memory`, `hub_anchor` (`rt-<slug>`, `lic-`, `host-`; Phase 28 owns values).

---

### Fixture docs `.claude/scripts/fixtures/research/{lint,cite,stale}-*.md`
**Analog:** `fixtures/research/rank-c-needs-fix.md` — full valid frontmatter + H1 + `## Purpose` stating which CHECK uses it and the expected result:
```markdown
---
title: "Ranking fixture C: needs-fix"
created: 2026-01-01
domain: dsp
type: reference
keywords: [...]
summary: "..."
last_verified: 2026-01-01
stages: [2]
agents: [dsp]
status: needs-fix
---

# Ranking fixture C: needs-fix

## Purpose

This is a discovery-ranking fixture for check-research-corpus.sh CHECK 9. ... Its expected rank is none ...
```
Required set: one bad + one good sample per rule; SC3 citation pair (bad: nonexistent repo path, missing memory slug, `umappp 3.2.0` vs 3.3.2 pin; clean: zero findings); suppression with/without `reason=`; stale (old `juce_version`) and `never-verified`. Note: `build_tree` copies the whole `fixtures/` dir (line ~186), so new fixtures reach the self-test automatically. Fixtures must stay valid for the validator or be named in CHECK 2 explicitly; they are outside the generator scan (26 D-13).

---

### Baseline report under `.planning/`
**Analog:** `fixtures/research-validator-baseline.txt` header (lines 1-15): purpose, "THIS LIST MAY ONLY SHRINK", what fails the check, which phases shrink it, format line (`LC_ALL=C sorted`). Copy that header style; content = per-rule counts + `path:line rule` lines, deterministic sort. Warn-only: corpus check reports, does not fail on it in Phase 27.

---

### `.claude/scripts/check-research-corpus.sh` (modified)

**Lint slot** — lines ~1155-1156:
```bash
# --- PHASE 27 LINT SLOT (report mode) ---
# Phase 27 appends `python3 .claude/scripts/research-lint.py --report` here.
```
Replace with a `CHECK 10 (lint report)` block shaped like CHECK 9 (lines 1081-1153): run into `$WORK/lint.out`/`.err` with `|| LINT_RC=$?`, `fail_check "CHECK 10 (lint report): ..."` on nonzero exit / missing count line / fixture expectations, end with `echo -e "${YELLOW}${TAG} CHECK 10: ...${NC}"`. Also assert `research/README.md` absent from `.claude/resource-index.json` (SC1).

**Self-test case** — add to `apply_mutation` (lines 229-291) using the token pattern:
```bash
S16) MUT_OLD='if not documents and unexpected:' MUT_NEW='if False:' \
        mutate "$t/$GENERATOR" ;;
```
and register in `self_test()` (lines 343-359) `run_case S17 "CHECK 4 (skip-and-report)"`; update the `of 16 mutations` count (line 361), header comments (lines 6, 69-73: "S1-S16", "CHECKs 1-9"), and the `--self-test` docs. Numbering: CR-04 → S17, CR-02 → S18, lint → S19+ (D-12 shift).

**Required build_tree edits** (lines 181-200): `for f in research_frontmatter.py generate-resource-index.py discover-resources.py inject-context.py check-research-corpus.sh` must add `research-lint.py research-lint-rules.yaml verify-freshness.py`, and copy `.github/juce-version.txt` (lint + freshness read it). Otherwise S0 fails.

**Label regex trap:** `run_case` greps `'CHECK [0-9]'` and `'CHECK [0-9] ([^)]*)'` (lines ~320, 329). `CHECK 10` still matches `grep -qF "$label"` but the NOT-CAUGHT diagnostic `CHECK [0-9] (` will not; widen to `CHECK [0-9][0-9]*`.

**CR-02 check:** freshness has no CHECK today. Add a CHECK (e.g. run `verify-freshness.py` on a temp copy of a fixture with empty `last_verified:` and a body `last_verified:` line, assert only frontmatter changed) — must not write the real tree (gate rule: only CHECK 3/5 touch real outputs). Self-test mutation targets the frontmatter-confinement token.

**CR-04 check:** temp schema with `$ref` into `$defs` → generator must exit 1 in preflight (or index unshrunk). Pattern: CHECK 4's temp-root generator run (`generator --root`, lines 631-650).

---

### `.claude/scripts/research_frontmatter.py` (CR-04)
Fix site `entry_errors()` lines 148-155 — validator currently built from the bare `$defs.DocumentEntry`, so `$ref`s into `$defs` cannot resolve:
```python
definition = _document_entry(schema)
...
validator = jsonschema.Draft202012Validator(definition)
```
Build from the full schema (e.g. `{**schema, "$ref": "#/$defs/DocumentEntry"}` minus top-level `properties/required`, or a referencing registry), preserving the `require_path=False` deepcopy branch (lines 149-152). Keep stdlib-only top-level imports (docstring lines 10-12).

### `.claude/scripts/generate-resource-index.py` (CR-04)
`preflight()` line 67 probes with `{"path": "research/preflight.md"}` only, which never visits other properties. Make the probe carry a value for every `DocumentEntry` property (iterate `schema["$defs"]["DocumentEntry"]["properties"]`) so an unresolvable `$ref` raises in pre-flight → exit 1. Keep message form lines 69-71. Existing S15 token `return preflight(schema)` must stay unique.

### `.claude/scripts/verify-freshness.py` (CR-02)
Fix sites: `parse_last_verified` (line ~111) and `update_verified()` (lines ~204-219):
```python
match = re.search(r"^last_verified:\s*(.+)$", content, re.MULTILINE)
content = re.sub(r"^(last_verified:\s*).*$", f"\\g<1>{today_str}", content, count=1, flags=re.MULTILINE)
```
Confine to the frontmatter block using `research_frontmatter.FRONTMATTER_PATTERN` (`^---\n(.*?)\n---`, DOTALL, line 24): slice `match.span(1)`, substitute inside it, splice back; replace `\s*` with `[ \t]*` so an empty value cannot cross a newline. Import `research_frontmatter` via the generator's `sys.path.insert` pattern.

### `26-REVIEW-DISPOSITION.md`
Rows at lines 91-92 (`| CR-02 | critical | open | - |`) → follow the CR-03 row form: `| CR-02 | critical | fixed | 27-01: <shas> |`. Also the YAML header entries at lines 6/10.

---

## Shared Patterns

### Gate output + failure accumulation
**Source:** `check-research-corpus.sh` lines 152-156
```bash
fail_check() {
    echo -e "${RED}${TAG} $*${NC}" >&2
    FAILURES=$((FAILURES + 1))
}
```
Every new CHECK labels as `CHECK <n> (<name>): ...` — the self-test greps that label.

### Negative control / mutation rule
**Source:** header lines 63-77: S0 positive control; each new CHECK adds a case whose `MUT_OLD` token occurs exactly once; never write outside `$ST_ROOT` (`st_guard`). Apply to CR-02, CR-04, lint.

### Shrink-only baseline
**Source:** `fixtures/research-validator-baseline.txt` header + CHECK 1 parsing (lines 383-386: strip CR, drop comments/blank, `LC_ALL=C sort -u`).

### Shared frontmatter contract
**Source:** `research_frontmatter.py` — lint, validator, generator, freshness all go through it; no duplicate YAML parsing.

### bash 3.2, no git
**Source:** header NOTES lines 35-38: the corpus check never calls git. The `8f348be1` proof + independent `git grep -c` belong in a plan verification step or a lint `--root` run on an extracted tree, not inside `check-research-corpus.sh`.

## No Analog Found

| File | Role | Reason |
|---|---|---|
| `research/README.md` | contract doc | No corpus README exists; write from D-01..D-11 (suppression, anchors, banner, callout, citation, staleness, status vocab, schema 1.1.0 fields). Generator already excludes it (line 169). |
| memory-dir resolution in lint | utility | No script reads the auto-memory dir; design fresh, skip silently when absent. |

## Metadata
**Analog search scope:** `.claude/scripts/`, `.claude/hooks/validators/`, `.claude/scripts/fixtures/`, `.planning/phases/26-*`
**Files scanned:** 9
**Pattern extraction date:** 2026-11-17
