# Phase 33: Close-Out & Drift-Guard Enforcement - Pattern Map

**Mapped:** 2026-11-22
**Files analyzed:** 20 (new + modified, repo-tracked; memory files excluded, they are outside git)
**Analogs found:** 18 / 20

All analog paths verified git-tracked (`git ls-files`).

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|---|---|---|---|---|
| `.claude/scripts/generate-coverage-audit.py` (NEW) | utility/generator | batch, file-I/O | `.claude/scripts/generate-resource-index.py` | exact |
| `.claude/hooks/research-lint-strict.py` (NEW) | hook | event-driven | `.claude/hooks/regenerate-manifest.py` | exact |
| `.claude/settings.json` (+1 PostToolUse entry) | config | event-driven | its own lines 46-55 (regenerate-manifest entry) | exact |
| `.claude/scripts/research-lint.py` (`--strict`, `EXIT_STRICT`, strict field, IN-02) | utility/lint engine | batch | itself: `_validate_rule` 294-340, `report` 1235-1260, `main` 1421-1471 | self |
| `.claude/scripts/research-lint-rules.yaml` (`strict:` per rule; WR-07/WR-01 fixes) | config/data | transform | its own rule blocks, e.g. `coeffs-make-rt` 571-596 | self |
| `.claude/scripts/check-research-corpus.sh` (CHECK 15, CHECK 16, S35+, build_tree, CR-04 printf) | test/gate | batch | its own CHECK 14 (1774-1860), `build_tree` 237-277, `apply_mutation`/`run_case` 330-476 | self |
| `.claude/resource-index.schema.json` (`status` required) | config/schema | — | itself line 21, 66-70 | self |
| `.claude/hooks/validators/validate-research-frontmatter.py` (docstring only) | hook/validator | event-driven | itself | self |
| `.claude/scripts/fixtures/research/invalid-multi.md` (+`status: current`) | test fixture | — | itself | self |
| `.claude/scripts/fixtures/research/strict-fail.md` (NEW) | test fixture | — | `.claude/scripts/fixtures/research/invalid-multi.md` | role-match |
| `.claude/scripts/tests/test-phase33-close-out.sh` (NEW) | test | batch | `.claude/scripts/tests/test-phase32-infra-docs.sh` | exact |
| `.claude/scripts/tests/test-phase33-close-out-mutations.sh` (NEW) | test | batch | `.claude/scripts/tests/test-phase32-infra-docs-mutations.sh` | exact |
| `research/<lofi-doc>.md` (NEW, O-Bitrot + O-Emulator) | doc | — | `research/mid-side-processing.md` (Phase 31 shape) | exact |
| `research/coverage-audit.md` (regenerated, fenced) | doc/generated | — | none in corpus (first fenced doc); frontmatter from `research/mid-side-processing.md` | partial |
| `research/reverb-comprehensive-research.md` (+`plugins: [O-simpleReverb]`) | doc | — | `research/mid-side-processing.md` line 13 (`plugins:` form) | exact |
| `research/sampler-beatmaker-design.md` or short as-built doc (O-simpleDrumMachine, verify-first) | doc | — | `research/mid-side-processing.md` `## As Built` 267-275 | exact |
| `research/README.md` (status required, strict column after Severity) | doc/contract | — | itself | self |
| `.planning/phases/33-.../33-MANIFEST.md` (NEW) | config/pin | — | `.planning/phases/32-infrastructure-docs/32-MANIFEST.md` | exact |
| `troubleshooting/patterns/juce8-critical-patterns.md` (EDGE-01, 1 line after line 5) | doc | — | — (one-line insert; text given in RESEARCH §EDGE-01) | n/a |
| `.claude/skills/spike-findings-VST-development/references/vst3-note-expression-dorico.md` (EDGE-03, lines 3/11/48/233/237/238) | doc | — | — (exact lines in RESEARCH §EDGE-03) | n/a |
| `modules/registry.yaml` (EDGE-04, token at :387, likely SKIP) | config | — | — (token swap; RESEARCH Pitfall 8) | n/a |

## Pattern Assignments

### `.claude/scripts/generate-coverage-audit.py` (generator, batch file-I/O)

**Analog:** `.claude/scripts/generate-resource-index.py`

**Doc set** (line 206) — copy verbatim, then drop `research/coverage-audit.md`:
```python
md_files = sorted(f for f in research_dir.rglob("*.md") if f.name != "README.md")
```
Note: `rglob` includes subdirs (`research/glitch-effects/degradation-dsp-deep-dive.md` maps O-Bitrot); subdir READMEs excluded by the name filter.

**Frontmatter parse:** use `research_frontmatter.parse_frontmatter_text` (`.claude/scripts/research_frontmatter.py:43`); schema enum order via `research_frontmatter.load_schema` (:29) for the 14 domains / 8 statuses.

**Byte-identical no-op pattern** (lines 150-159, 239-243):
```python
def index_unchanged(output_path, manifest):
    """True only when the existing index has the same $schema, version and documents."""
    ...
    return all(existing.get(key) == manifest[key] for key in ("$schema", "version", "documents"))
...
    if index_unchanged(output_path, manifest):
        print(f"Resource index unchanged: {output_path}")
    else:
        write_index(output_path, manifest)
        print(f"Resource index generated: {output_path}")
```
Adapt: compare generated text with the `As of YYYY-MM-DD` normalised; if equal, keep existing date (no write). `--check` normalises the date in both texts and diffs.

**Atomic write:** reuse `write_index` (line ~171) pattern: `tempfile.mkstemp` in target dir, then rename.

**CLI shape** (lines 262-275):
```python
def parse_args(argv=None):
    parser = argparse.ArgumentParser(description="Generate the research resource index.")
    parser.add_argument("--root", type=Path, default=research_frontmatter.PROJECT_ROOT, help=...)
    return parser.parse_args(argv)

if __name__ == "__main__":
    args = parse_args()
    generate_manifest(args.root.resolve())
```
Add `--check`. Exit codes per RESEARCH Pattern 5: write 0, `--check` mismatch / unmapped plugin 1, config (no PLUGINS.md, bad fences) 2. `--root` is mandatory for self-test copies and test-phase33 temp roots.

**Error output convention** (line 201): `print(f"Error: ...", file=sys.stderr); sys.exit(1)`.

---

### `.claude/hooks/research-lint-strict.py` (hook, event-driven)

**Analog:** `.claude/hooks/regenerate-manifest.py` (86 lines) — copy whole skeleton.

**Imports + root resolution + stdin parse** (lines 14-46):
```python
import json, os, subprocess, sys
from pathlib import Path

def main():
    try:
        project_root = Path(__file__).resolve().parent.parent.parent
        scripts_dir = project_root / ".claude" / "scripts"
        generator = scripts_dir / "generate-resource-index.py"   # -> research-lint.py
        sys.path.insert(0, str(scripts_dir))
        import research_frontmatter
        file_path = ""
        if not sys.stdin.isatty():
            try:
                data = json.loads(sys.stdin.read())
                file_path = data.get("tool_input", {}).get("file_path", "")
            except (json.JSONDecodeError, ValueError, AttributeError):
                file_path = ""
        if not file_path:
            file_path = os.environ.get("FILE_PATH", "")
        if not file_path:
            sys.exit(0)
        if not research_frontmatter.is_research_doc_path(file_path, project_root):
            sys.exit(0)
```

**Subprocess + exit-2 forwarding** (lines 52-69):
```python
        proc = subprocess.run([sys.executable, str(generator)], cwd=str(project_root),
                              capture_output=True, text=True)
        if proc.returncode != 0:
            sys.stderr.write(f"Warning: regenerate-manifest: generator exited {proc.returncode}; ...\n")
            for line in (proc.stderr or "").splitlines(keepends=True)[-5:]:
                sys.stderr.write(line if line.endswith("\n") else line + "\n")
            sys.exit(2)
```
Adapt: argv `[sys.executable, lint, "--strict", file_path]`; rc 2 -> forward stdout finding lines + summary to stderr, exit 2; rc 1 -> "lint could not run" warning, exit 2; else exit 0. Docstring must state PostToolUse exit 2 reports, does not block (copy wording of lines 6-10).

**Outer catch** (line ~80): `except Exception as e: sys.stderr.write(f"Warning: ... failed: {type(e).__name__}: {e}\n")`.

---

### `.claude/settings.json` (config)

**Analog:** lines 46-55 — append a 4th block after it:
```json
      {
        "matcher": "Write|Edit",
        "hooks": [
          {
            "type": "command",
            "command": "python3 ${CLAUDE_PROJECT_DIR}/.claude/hooks/regenerate-manifest.py",
            "timeout": 10
          }
        ]
      }
```
New: command `.../.claude/hooks/research-lint-strict.py`, `timeout: 5`. Shared file: `git diff .claude/settings.json` before commit; stage only this hunk.

---

### `.claude/scripts/research-lint.py` (lint engine)

**Exit constants** (lines 114-115): add `EXIT_STRICT = 2` beside `EXIT_OK = 0` / `EXIT_CONFIG = 1`. Update docstring block lines 70-78 ("strict mode is ...").

**Field validation pattern** (`_validate_rule`, lines 294-322) — add `strict` the same way as `severity`:
```python
    severity = raw.get("severity")
    if severity not in SEVERITIES:
        raise ConfigError(f"{where}: unknown severity {severity!r} (known: {', '.join(SEVERITIES)})")
    ...
    rule = {"id": rule_id, "kind": kind, "severity": severity, "message": message,
            "memory": memory, "hub": hub, "samples": _samples(raw, where)}
```
New: `strict = raw.get("strict")`; `if not isinstance(strict, bool): raise ConfigError(...)`; reject `severity == "error" and strict is False`; add `"strict": strict` to the dict.

**Report mode line** (line 1247): `out.append("research-lint: report mode (warn-only, exit 0)")` -> conditional `research-lint: strict mode (<k> strict failure(s), exit <rc>)` plus `Strict failures:` and `Caveat-downgraded:` lines. Keep `Documents linted:` / `JUCE pin:` lines byte-stable (CHECK 12 seds them, check-research-corpus.sh:1583-1585).

**argparse** (lines 1423-1436): add `parser.add_argument("--strict", action="store_true", ...)` in same style; thread into `lint_run`.

**`--list-rules`:** strict as 6th column only (CHECK 11 uses `awk '{print $1, $3}'`).

---

### `.claude/scripts/research-lint-rules.yaml` (data)

**Analog block** (lines 571-583, `coeffs-make-rt`):
```yaml
  - id: coeffs-make-rt
    kind: pattern
    severity: warn
    audit: category-1
    hub: rt
    memory: pattern_arraycoefficients_rt_safe_iir
    message: "..."
    patterns:
      - '(?<!Array)(?<!IIR)Coefficients(<[^>]*>)?::make\w+'
```
Add `strict: true` after `severity:` on every rule; `strict: false` only on `juce-version-stale`, `age-stale`, `never-verified`. WR-07 fix: pattern -> `(?<!Array)(?<!juce::IIR)Coefficients(<[^>]*>)?::make\w+`, together with qualifying `research/tremolo-amplitude-modulation.md:467` and `research/vocal-formant-synthesis.md:875` to `juce::IIRCoefficients::make…` in the same plan (Pitfall 3).

---

### `.claude/scripts/check-research-corpus.sh` (gate)

**CHECK 15 / CHECK 16 analog:** CHECK 14 (lines 1774-1860). Copy the git-dir resolution verbatim:
```bash
C14_GITDIR="${RESEARCH_CORPUS_GIT_DIR:-}"
if [ -z "$C14_GITDIR" ]; then
    C14_GITDIR="$(git -C "$REPO_ROOT" rev-parse --absolute-git-dir 2>/dev/null || true)"
fi
C14_RC=0
if [ -z "$C14_GITDIR" ] || [ ! -d "$C14_GITDIR" ]; then
    echo "cannot resolve a git dir (...)" > "$WORK/c14.out"
    C14_RC=1
else
    python3 - "$REPO_ROOT" "$C14_GITDIR" "$FIXTURES" > "$WORK/c14.out" 2>&1 <<'PY' || C14_RC=$?
...
PY
fi
if [ "$C14_RC" -ne 0 ]; then
    fail_check "CHECK 14 (promoted_from resolves): ... Problems:
$(grep -v '^checked ' "$WORK/c14.out" | sed 's/^/    /')"
fi
echo -e "${YELLOW}${TAG} CHECK 14: ...${NC}"
```
CHECK 15 heredoc body = RESEARCH "Touched set for CHECK 15" code (ls-tree baseline vs `git hash-object --no-filters`), then `python3 "$LINT" --strict <touched…>`; also run against `fixtures/research/strict-fail.md` expecting exit 2 (in-check negative control, like CHECK 14's fixtures). Constant `LINT_BASELINE=8f348be1`. CHECK 16 = `python3 .claude/scripts/generate-coverage-audit.py --root "$REPO_ROOT" --check`. Labels must be exact strings `CHECK 15 (strict lint)` / `CHECK 16 (coverage audit)` — `run_case` greps the label.

**CHECK 12 comment** (lines 1569-1573, "warn-only until Phase 33 (LINT-04)") — update text.

**build_tree** (lines 237-277): append `generate-coverage-audit.py` to the `for f in research_frontmatter.py generate-resource-index.py ...` list (line 241); add `cp "$REPO_ROOT/PLUGINS.md" "$dest/PLUGINS.md" || return 1` beside the `.github/juce-version.txt` copy; copy the new hook beside `cp "$REPO_ROOT/$REGEN_HOOK" ...`. Also add both to the `[ -f … ] || die` preflight.

**S-cases** (`apply_mutation` lines ~330-420, registry lines 477-511):
```bash
        S3) MUT_OLD='EXIT_INVALID = 2' MUT_NEW='EXIT_INVALID = 0' \
                mutate "$t/$VALIDATOR" ;;
...
    run_case S34 "CHECK 14 (promoted_from resolves)"
```
New: S35 `MUT_OLD='EXIT_STRICT = 2' MUT_NEW='EXIT_STRICT = 0'` on `$t/.claude/scripts/research-lint.py`; S36 copy strict-fail fixture into `$t/research/`; S37 mutate a token inside a generated fence of `$t/research/coverage-audit.md`; S38 append a `| O-Zzz |` row to `$t/PLUGINS.md` under `## Plugin Registry`. `mutate()` enforces exactly-one-token.

**Pitfall 2 fix:** CR-04 probe printf at line ~990 — insert `status: current\n` after `type: reference\n`.

---

### `.claude/resource-index.schema.json`

Line 21: `"required": ["path", "title", "created", "domain", "type", "keywords"],` -> append `"status"`. Lines 66-70 description `"Content status; optional, absent means current (...)"` -> required wording. Leave `version` const `1.1.0`. Same commit: `invalid-multi.md` + CR-04 printf + validator docstring.

---

### `.claude/scripts/fixtures/research/invalid-multi.md` / `strict-fail.md` (NEW)

**Analog frontmatter** (`invalid-multi.md` lines 1-10):
```yaml
---
title: "Validator negative fixture: three defects"
created: 2026-11-17
domain: not-a-domain
type: reference
keywords:
  - validator-fixture
  ...
summary: "..."
---
```
`invalid-multi.md`: line-level insert `status: current` after `type: reference` (keep exactly 3 defects). `strict-fail.md`: same layout with a valid domain, `status: current`, a body sentence "This is a test fixture for `check-research-corpus.sh` CHECK 15 ..." (mirror line 14), plus one fenced `getLatencySamples() const override` (rule `latency-override`, error).

---

### `.claude/scripts/tests/test-phase33-close-out.sh` (+ `-mutations.sh`)

**Analog:** `.claude/scripts/tests/test-phase32-infra-docs.sh` (header lines 1-60) and `-mutations.sh`.
- Header shape: purpose line, Usage block with flags (`--controls-only`), `WHAT IT CLAIMS` (A1..An per D-22 class), `WHAT IT DOES NOT CLAIM`.
- Controls: `neg_a1 = [...]` lists (line 1159) and `negctl(label, ok_result, mutated_result, expected_substring)` (lines 1520-1553) — each NEGCTL mutates a synthetic/temp copy, never a real doc.
- Temp-repo isolation (CR-01, lines ~1646-1657): unset/override `GIT_DIR`, `GIT_INDEX_FILE`, `GIT_WORK_TREE` for any git use.
- Assertion classes per D-22: coverage N/N; `--check` clean / fenced edit fails / new PLUGINS.md row fails; strict 0 on touched set / 2 on fixture; status-required fixture; hook rc 2 in-root, 0 out-of-root; EDGE-01 `grep -c 'juce8-realtime-safety-traps.md' == 1` + banned tokens absent from added lines; EDGE-03 no persistent-map-as-built text.

---

### `research/<lofi-doc>.md` (NEW) and As Built rows

**Analog:** `research/mid-side-processing.md` (287 lines, Phase 31 shape).

**Frontmatter** (lines 1-15):
```yaml
---
title: "Mid/side processing: ..."
created: 2026-11-20
last_verified: 2026-11-20
juce_version: "8.0.15"
summary: "..."
domain: dsp
type: algorithm
keywords: [mid-side, stereo, ...]
stages: [2]
agents: [dsp, research]
status: current
plugins: [O-Bowed, O-Contrabass, ...]
---
```
`last_verified` only after the claim-check (`verify-freshness.py`, never `--all`). `plugins: [O-Bitrot, O-Emulator]`.

**Section order** (grep `^## `): H1, one-paragraph intro, 4-8 rule bullets, `## Sources` (`| Path | Role |` table, `All repo paths read at` line), `## Problem`, `## Algorithm`, `## Key numbers`, `## How it was verified`, `## Pitfalls`, `## As Built`.

**As Built** (lines 267-273):
```markdown
## As Built

Verified 2026-11-20 at `a938612e01d3`.

O-Bowed is 1.10.3 in `plugins/O-Bowed/CMakeLists.txt`; there is no release tag, so 1.10.3 is installed, not published. ...
```
Link `research/glitch-effects/degradation-dsp-deep-dive.md` for theory (O-Bitrot already mapped there) rather than restating.

**O-simpleReverb mapping:** `research/reverb-comprehensive-research.md` has `status: as-built-noted` (line 21), no `plugins:` line — line-level insert `plugins: [O-simpleReverb]` after re-verifying `kLines = 16` at `FdnEngine.h`.

---

### `33-MANIFEST.md`

**Analog:** `.planning/phases/32-infrastructure-docs/32-MANIFEST.md` lines 1-25: `PIN: \`<12-hex>\``, "Pinned <date> with `git rev-parse --short=12 HEAD`...", `## Docs` table (`| Req | File | Domain | Type | Status | JUCE stamp | Lines | Plan | Lane |`), per-doc `## Sources:` tables with `At PIN` column, and a Skipped section from `git status --porcelain`.

## Shared Patterns

### Root guard (hooks)
**Source:** `research_frontmatter.is_research_doc_path` (`.claude/scripts/research_frontmatter.py:169`), used at `regenerate-manifest.py:47`. Apply to the new strict hook; never string-match paths.

### Subprocess discipline
argv lists with `sys.executable`, `capture_output=True, text=True`, never `shell=True` (`regenerate-manifest.py:52-57`; CHECK 14 `subprocess.run(["git", "--git-dir", gitdir, ...])`).

### Gate check shape
`fail_check "CHECK N (label): ... Problems:\n$(... | sed 's/^/    /')"` then a `${YELLOW}${TAG} CHECK N: ...${NC}` summary line; every new CHECK gets an S-case whose label string matches exactly (`run_case`, check-research-corpus.sh:425-460).

### Fixture controls inside a check
CHECK 14 asserts a positive fixture passes and a negative fixture fails within the same check ("the check is vacuous" message). Apply to CHECK 15 (strict-fail fixture) and CHECK 16 (temp PLUGINS.md row or in-memory unmapped case).

### Commit discipline
Path-scoped `git commit -- <file> ...`; fresh `git branch --show-current && git status --short` and `git diff <shared file>` before staging `.claude/settings.json`, `check-research-corpus.sh`, `modules/registry.yaml`. Orchestrator alone commits `.claude/resource-index.json`.

### Long runs
`check-research-corpus.sh --self-test` (~5 min+) via `run_in_background`.

## No Analog Found

| File | Role | Reason |
|---|---|---|
| `research/coverage-audit.md` fenced layout | generated doc | No existing corpus doc uses `<!-- BEGIN GENERATED: <id> -->` fences; use RESEARCH Pattern 5 (ids `stamp`, `plugin-matrix`, `promoted-from`, `domain-status`, `doc-plugins`). Remove `stale_reason` and the `> **Status: Snapshot**` banner (line 22); History line cites `237f52e9`. |
| EDGE-01/03/04 single-line edits | doc/config | Text-level edits; exact before/after text is in RESEARCH §EDGE-01, §EDGE-03, §EDGE-04 / Pitfall 8. |

## Metadata

**Analog search scope:** `.claude/hooks/`, `.claude/scripts/` (+ `tests/`, `fixtures/research/`), `.claude/settings.json`, `research/`, `.planning/phases/31-*`, `.planning/phases/32-*`
**Files scanned:** ~16
**Pattern extraction date:** 2026-11-22
