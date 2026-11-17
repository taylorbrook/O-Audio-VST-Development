# Phase 26: Index & Discovery Repair - Pattern Map

**Mapped:** 2026-11-17
**Files analyzed:** 11 (7 modified, 4 new)
**Analogs found:** 11 / 11. Most files are their own analog, since this phase repairs existing tooling. The new shell check copies `scripts/check-juce-overrides.sh`.

All analog paths below are git-tracked (`git ls-files` checked): `.claude/scripts/*.py`, `.claude/scripts/create-digest.sh`, `scripts/check-juce-overrides.sh`, `.claude/hooks/**`.

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|---|---|---|---|---|
| `.claude/scripts/generate-resource-index.py` (M) | utility/generator | batch, file-I/O | itself (lines 44-75, 136-217) | self |
| `.claude/scripts/discover-resources.py` (M) | service (library + CLI) | request-response, transform | itself (lines 110-219) | self |
| `.claude/scripts/inject-context.py` (M) | service (CLI) | request-response, transform | itself (lines 216-385) | self |
| `.claude/scripts/verify-freshness.py` (M) | utility (CLI) | file-I/O | itself (lines 20-36, 223-266) + `scripts/check-juce-overrides.sh:179-181` (pin read) | self |
| `.claude/hooks/regenerate-manifest.py` (M) | hook | event-driven | itself | self |
| `.claude/hooks/validators/validate-research-frontmatter.py` (M) | hook/validator | event-driven | itself + `.claude/hooks/validators/validate-silent-failures.py:269` (exit 2) | self |
| `.claude/resource-index.schema.json` (M → 1.1.0) | config/schema | — | itself | self |
| `.claude/settings.json` (M only if a hook entry changes) | config | — | itself lines 41-52 | self |
| `.claude/scripts/check-research-corpus.sh` (NEW) | test/gate script | batch | `scripts/check-juce-overrides.sh` | exact (gate script, same repo conventions) |
| `.claude/scripts/fixtures/research/*.md` (NEW) | test fixture | — | any valid `research/*.md` frontmatter | role-match |
| `.claude/scripts/fixtures/research-validator-baseline.txt` (NEW) | config/allowlist | — | `vendored/JUCE-overrides/MANIFEST.txt` (format, via check-juce-overrides.sh:237-263) | partial |

Also touched (content, not code): `research/i18n-zh-hans-localization.md`, `research/O-Contrabass-bass-waveguide-stability.md` (D-10 fixes), and the 17 Category 1 docs (line-level `status: needs-fix` insert). Use line-level inserts only, with zero-deletion numstat (ROADMAP Milestone Rules).

## Pattern Assignments

### `.claude/scripts/generate-resource-index.py` (generator, batch)

**Path constants to keep** (lines 28-35):
```python
SCRIPT_DIR = Path(__file__).parent
CLAUDE_DIR = SCRIPT_DIR.parent
PROJECT_ROOT = CLAUDE_DIR.parent
RESEARCH_DIR = PROJECT_ROOT / "research"
SCHEMA_PATH = CLAUDE_DIR / "resource-index.schema.json"
OUTPUT_PATH = CLAUDE_DIR / "resource-index.json"
ISSUES_PATH = CLAUDE_DIR / "frontmatter-issues.txt"
```

**What breaks today:** the whole manifest is validated once (lines 170-178), and one bad doc hits `sys.exit(1)` and blocks every doc:
```python
    if HAS_JSONSCHEMA:
        schema = load_schema()
        try:
            jsonschema.validate(manifest, schema)
        except jsonschema.ValidationError as e:
            print(f"Error: Manifest validation failed: {e.message}", file=sys.stderr)
            ...
            sys.exit(1)
```
**Change to:** validate each entry against `schema["$defs"]["DocumentEntry"]` inside the loop at lines 149-157. A failing entry goes to `skipped` with a reason and does not abort. Reuse the existing `skipped` list and `(rel_path, reason)` tuple. Keep `REQUIRED_FIELDS`/`OPTIONAL_FIELDS` (lines 38-41), but derive them from the schema (`DocumentEntry.required` / `properties`) so the schema stays the only contract. Add `status` and `plugins` to the optional copy in `build_document_entry` (lines 107-121), using the same `if "x" in frontmatter:` style.

**Skip-and-report pattern to reuse** (lines 150-154, 200-215). The issues file and stdout report already exist:
```python
        frontmatter, skip_reason = parse_frontmatter(md_file)
        if frontmatter is None:
            rel_path = str(md_file.relative_to(PROJECT_ROOT))
            skipped.append((rel_path, skip_reason))
            continue
```

**Atomic write** (lines 183-198). Keep it. For the SC3 byte-identical no-op regen, compare the new `documents` with the existing file's `documents` before writing. If they are equal, return without writing, so the `generated` timestamp at line 166 doesn't churn. Apply the same short-circuit to `ISSUES_PATH` (line 203: compare the content minus the `[{today}]` prefix, or drop the date prefix).

**Version:** line 165 `"version": "1.0.0"` → `"1.1.0"`, which must match the schema `const`.

---

### `.claude/scripts/discover-resources.py` (service, request-response)

**KeyError root cause** (lines 124, 129, 136). Hard indexing on optional fields:
```python
    if stage in doc["stages"]:
    ...
    if agent_role in doc["agents"]:
    ...
        doc_keywords = set(doc["keywords"])
```
**Change to:** `doc.get("stages", [])`, `doc.get("agents", [])`. Also line 208, `doc["summary"]` → `doc.get("summary", "")`.

**Silent manifest rejection** (lines 100-103). One invalid doc makes the whole manifest `None`, so every result list comes back empty:
```python
        try:
            jsonschema.validate(manifest, schema)
        except jsonschema.ValidationError:
            return None
```
After the generator validates per doc, either validate per entry here and drop bad entries, or print a loud stderr line on whole-manifest failure (D-12 wording). Do not return `None` silently.

**Ranking additions** go in `score_document` (lines 110-144) and `discover` (lines 196-219):
- Add the plugin boost `+0.3` when the normalized `plugin_name` is in `doc.get("plugins", [])`. `plugin_name` is already a `discover()` parameter at line 165 ("reserved for future use"). Add a `match_reasons.append("plugin_match")` in the same style as lines 126/131. Apply the boost before the status multiplier (D-06).
- Status: `status = doc.get("status", "current")`. `needs-fix`/`superseded` → `continue` before scoring. `stale|historical|snapshot|plan-unbuilt` → `score *= 0.5`. Define the constants next to the weights at lines 51-58 (`WEIGHT_PLUGIN = 0.3`, `STATUS_EXCLUDE`, `STATUS_DEMOTE`, `STATUS_DEMOTE_FACTOR = 0.5`).
- Add `"status"` and `"plugins"` to the result dict at lines 205-213, so inject-context can tag entries.
- Replace the sort at line 216 (D-07):
```python
results.sort(key=lambda r: (-r["relevance"], 0 if r["last_verified"] else 1, _neg_date(r["last_verified"]), r["path"]))
```
(`last_verified` desc, undated docs last. ISO strings can't be negated, so sort in two stable passes or map to `-date.toordinal()`.)
- CLI (lines 227-246): add `--plugin`, following the `--role` add_argument style, and pass it at line 250.

---

### `.claude/scripts/inject-context.py` (service, request-response)

**Imports discover via importlib** (lines 35-44). Keep this. New result fields arrive automatically.

**Tag insertion points:** the primary title line (line ~238) and the supplementary mention line (line ~258) inside `format_context_block`, plus the budget estimate string in step 7 (line ~343) so token accounting stays right:
```python
            title_line = f"**{result['title']}** (relevance: {result['relevance']})"
    ...
            mention_line = f"- **{result['title']}**: {result['summary']}"
```
Add a helper `status_tag(result)` that returns `""` for `current`/missing and `"[AS-BUILT NOTED] "` etc. otherwise. `[SNAPSHOT yyyy-mm]` takes its date from `created[:7]` (Claude's discretion).

**Silent-failure path to make loud** (lines 383-385):
```python
    except Exception as e:
        print(f"Warning: Context injection failed: {e}", file=sys.stderr)
        return ""
```
D-12: keep `return ""` and exit 0, but print `type(e).__name__` and the doc path being processed. Wrap the per-result `extract_content` call (step 6, line ~322) in its own try/except. A bad doc is then skipped with a loud stderr line and the rest are still injected. The corpus check greps stderr for `failed`. Stale warnings (lines 248/251) do not contain "failed", so keep it that way.

---

### `.claude/scripts/verify-freshness.py` (utility CLI)

**Hard-coded pin to replace** (line 35): `DEFAULT_JUCE_VERSION = "8.0.4"`. Read `PROJECT_ROOT / ".github" / "juce-version.txt"` (contains `8.0.15`). Mirror the shell gate's pin read, `scripts/check-juce-overrides.sh:179-181`:
```bash
[ -f "$VERSION_FILE" ] || die "pinned version file not found: .github/juce-version.txt"
PINNED_VERSION="$(tr -d '[:space:]' < "$VERSION_FILE")"
[ -n "$PINNED_VERSION" ] || die ".github/juce-version.txt is empty ..."
```
Python equivalent: `.read_text().strip()`. On a missing or empty file, print to stderr and `sys.exit(1)`.

**Refuse `--all`** (lines 234-237 define it, 260-261 dispatch it). Keep the flag so old callers get a clear message. In the dispatch, print a refusal to stderr and `sys.exit(1)`, and never call `batch_update()` with no files. Same `print(..., file=sys.stderr)` style as lines 91/144.

---

### `.claude/hooks/regenerate-manifest.py` (hook, event-driven)

Whole file, 73 lines. stdin-JSON → `tool_input.file_path` parse (lines 17-30) is the canonical hook input pattern. Keep it. **Change:** lines 58-64 swallow the generator's stderr:
```python
        subprocess.run(
            [sys.executable, str(generator)],
            cwd=str(project_root),
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
        )
```
Forward the stderr (e.g. `capture_output=True`, then write `proc.stderr` to `sys.stderr` when the doc being edited was skipped). Keep `sys.exit(0)` and the outer `except Exception: pass` (lines 66-69). The hook must never block an edit.

---

### `.claude/hooks/validators/validate-research-frontmatter.py` (validator hook)

**Constants to delete** (lines 35-44): `REQUIRED_FIELDS`, `VALID_DOMAINS` (8 values, no `licensing`), `VALID_TYPES` (no `reference`), `VALID_AGENTS`. Replace them with a schema load. The path idiom matches discover-resources.py lines 29-33. The hook sits in `.claude/hooks/validators/`, so `CLAUDE_DIR = Path(__file__).resolve().parent.parent.parent / ".claude"`, or simply `parents[2]`.

**Approach:** keep `parse_frontmatter` (71-80) and the date/juce helpers (83-109). They normalize PyYAML `date` objects into the string form the schema expects, the same as generator `_date_to_str` (lines 78-82). Then build the entry the same way the generator does, call `jsonschema.Draft202012Validator(defs["DocumentEntry"]).iter_errors(entry)`, and turn each error into a string in `result.errors`. Better still, share one function so the generator and validator cannot drift (Pitfall 6).

**Exit-code change** (`ValidationResult.report`, lines 58-64): `return 1` → `return 2`, and update the docstring at lines 8-11. The repo precedent for exit 2 from a validator is `.claude/hooks/validators/validate-silent-failures.py:269` (`sys.exit(2)`). Also lines 26-28 and 257-259 exit 1 on missing PyYAML / no args. Decide deliberately: missing args stays 1.

**Keep the CLI arg path** (lines 253-255). The corpus check calls it with argv. Note the guard at lines 272-277: a file is skipped unless a path part is `research`. Fixtures in `.claude/scripts/fixtures/research/` do have a `research` part, so they WILL be validated. That is good for the exit-2 fixture test, but confirm it at plan time.

---

### `.claude/resource-index.schema.json` (schema)

Whole file, 69 lines. Edits:
- line 11 `"const": "1.0.0"` → `"1.1.0"`
- line 44 domain enum: add the values the corpus actually uses (at least `licensing`, per the fixture spec). Recount at plan time.
- line 48 type enum already has `reference`. Keep it.
- line 54 `maxItems: 20` vs validator 15 (line 171). That is a drift: the schema wins.
- add `"status": {"type":"string","enum":["current","needs-fix","as-built-noted","plan-unbuilt","stale","historical","snapshot","superseded"]}` (D-01). Keep it out of `required` (D-02).
- add `"plugins": {"type":"array","items":{"type":"string"}}`. `additionalProperties: false` (line 22) would otherwise reject it.

---

### `.claude/settings.json` (config)

Lines 41 and 51 are the hook commands (`timeout` 5 and 10). Leave them unchanged unless a timeout or command really changes. Stage the file only then (CONTEXT).

---

### `.claude/scripts/check-research-corpus.sh` (NEW, gate script)

**Analog:** `scripts/check-juce-overrides.sh` (tracked).

**Header/usage block** (lines 1-49): a `# ===` banner with Usage, WHAT THIS GATE CLAIMS, WHAT THIS GATE DOES NOT CLAIM, and NOTES (bash 3.2). `usage()` prints the header with `sed -n '3,9p' "$0"`.

**Prologue** (lines 51-70):
```bash
set -euo pipefail

GREEN='\033[0;32m'
YELLOW='\033[1;33m'
RED='\033[0;31m'
NC='\033[0m'

REPO_ROOT="$(cd "$(dirname "$0")/.." && pwd)"   # this file lives in .claude/scripts → use "/../.."
TAG="[check-research-corpus]"

die() {
    echo -e "${RED}${TAG} $*${NC}" >&2
    exit 1
}
```

**Failure accumulation** (lines 285-289, 368-375). Run every step and report once at the end:
```bash
FAILURES=0
fail_check() {
    echo -e "${RED}${TAG} $*${NC}" >&2
    FAILURES=$((FAILURES + 1))
}
...
if [ "$FAILURES" -ne 0 ]; then
    echo -e "${RED}${TAG} FAILED — $FAILURES check(s) did not pass.${NC}" >&2
    exit 1
fi
echo -e "${GREEN}${TAG} PASS — ...${NC}"
exit 0
```
Use step labels like `CHECK 1 (validator baseline)`, the same as lines 294/308.

**Set-difference for the allowlist** (lines 305-314). Use `comm` on sorted lists, which maps directly onto D-09 (a) new failures and (b) passing-but-listed:
```bash
MANIFEST_FILES="$(... | LC_ALL=C sort || true)"
if [ "$MANIFEST_FILES" != "$DISK_FILES" ]; then
    fail_check "CHECK 4 (inventory): ...
  Only in manifest:
$(comm -23 <(printf '%s\n' "$MANIFEST_FILES") <(printf '%s\n' "$DISK_FILES") | sed 's/^/    /')
  Only on disk:
$(comm -13 <(printf '%s\n' "$MANIFEST_FILES") <(printf '%s\n' "$DISK_FILES") | sed 's/^/    /')"
fi
```
Strip CR from the baseline file before reading it (lines 277-283), for Windows checkouts. The green "OK" line is printed only after every per-item check passes (lines 359-365).

**Steps (D-13):**
1. For every `research/**/*.md` except README.md, run `python3 .claude/hooks/validators/validate-research-frontmatter.py "$f"`. Exit 2 means a fail. Compare the fail set with the baseline using `comm`.
2. Fixture checks. `fixtures/research/invalid-*.md` must exit 2 and stderr must name the bad domain, the 501-char summary and the mixed-case keyword. `fixtures/research/valid-*.md` (`type: reference`, `domain: licensing`) must exit 0.
3. Run `python3 .claude/scripts/generate-resource-index.py 2>&1` with output visible, and parse `Documents indexed: N`. Assert N equals the corpus count minus the baseline count.
4. Smoke test: `python3 .claude/scripts/inject-context.py --stage 2 --agent dsp-agent --plugin O-ParametricEQ`. stdout must be non-empty, and `grep -i failed` on stderr must be empty.
5. Optional determinism check: run discover twice and `diff`.
6. Write the generator and inject output to `mktemp` files, the same as lines 210-219.

Leave a marked slot for the Phase 27 lint step.

---

### `.claude/scripts/fixtures/research/*.md` (NEW fixtures)

Copy the frontmatter shape the generator expects (`^---\n...\n---`, generator line 56). Required fields are `title, created, domain, type, keywords` (generator line 38). Two files:
- `valid-reference.md`: `type: reference`, `domain: licensing`, at least 3 lowercase keywords, summary 10-500 chars.
- `invalid-multi.md`: a bad domain, a 501-char summary, and a keyword like `zh-Hans`, all in one file.

They sit outside `research/`, so the generator's `RESEARCH_DIR.rglob` (generator line 143) never sees them.

### `.claude/scripts/fixtures/research-validator-baseline.txt` (NEW allowlist)

One repo-relative path per line, `LC_ALL=C` sorted, with `#` comment header lines in the style of MANIFEST.txt (check-juce-overrides.sh lines 239-253): what it is, that it may only shrink, and that Phase 33 empties it. Read it with `grep -v '^#' | tr -d '\r'`. Recount on the tree at plan time, excluding the two D-10 docs.

## Shared Patterns

### Path resolution (all Python scripts)
**Source:** `.claude/scripts/discover-resources.py:29-33`. The same idiom appears in generator 29-35, inject 31-33 and verify-freshness 30-33.
```python
SCRIPT_DIR = Path(__file__).parent
CLAUDE_DIR = SCRIPT_DIR.parent
PROJECT_ROOT = CLAUDE_DIR.parent
```

### Optional jsonschema import
**Source:** generator 22-26 / discover 22-26:
```python
try:
    import jsonschema
    HAS_JSONSCHEMA = True
except ImportError:
    HAS_JSONSCHEMA = False
```
Per-doc validation needs `jsonschema`. The validator hook should fail loud, not degrade, if it is missing. That is a planner decision.

### Stderr message style
Python uses `print(f"Warning: ... {path}: {e}", file=sys.stderr)` (generator 53/63/72, inject 115/121). D-12 lines should keep the `Warning:`/`Error:` prefix and add `{type(e).__name__}` and the doc path. Shell uses `echo -e "${RED}${TAG} ...${NC}" >&2`.

### Hook stdin contract
**Source:** `regenerate-manifest.py:17-30`, duplicated in `validate-research-frontmatter.py:243-255`. Read stdin JSON → `tool_input.file_path`, with an argv/env fallback.

### Deterministic ordering
The generator sorts docs by path (line 160). Discovery sorts with the D-07 tuple. The shell side uses `LC_ALL=C sort` (check-juce-overrides.sh:187).

## No Analog Found

None. Fixtures are the only new artifact type with no in-repo precedent for research docs. Use the specs in CONTEXT §Specifics.

## Metadata

**Analog search scope:** `.claude/scripts/`, `.claude/hooks/`, `.claude/hooks/validators/`, `scripts/*.sh`
**Files scanned:** 12
**Pattern extraction date:** 2026-11-17
