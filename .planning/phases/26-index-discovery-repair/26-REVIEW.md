---
phase: 26-index-discovery-repair
reviewed: 2026-11-18T01:19:08Z
depth: standard
files_reviewed: 12
files_reviewed_list:
  - .claude/resource-index.schema.json
  - .claude/scripts/research_frontmatter.py
  - .claude/scripts/generate-resource-index.py
  - .claude/scripts/discover-resources.py
  - .claude/scripts/inject-context.py
  - .claude/scripts/verify-freshness.py
  - .claude/scripts/check-research-corpus.sh
  - .claude/scripts/tests/test-schema-passthrough.sh
  - .claude/scripts/tests/test-verify-freshness.sh
  - .claude/hooks/validators/validate-research-frontmatter.py
  - .claude/hooks/regenerate-manifest.py
  - .claude/scripts/fixtures/research/invalid-date.md
findings:
  critical: 2
  warning: 6
  info: 7
  total: 15
  necessity: 0
status: issues_found
---

# Phase 26: Code Review Report

**Reviewed:** 2026-11-18T01:19:08Z
**Depth:** standard
**Files Reviewed:** 12
**Status:** issues_found

## Summary

This re-review covers the whole Phase 26 scope after gap-closure plan 26-09. Only two files changed since the previous review (`git diff 4244f71c..HEAD`):
- `generate-resource-index.py`: `preflight()`, the no-index backstop and the label rename (2268b9c4, 472ae7b0)
- `check-research-corpus.sh`: the CHECK 4 systemic sub-checks, the backstop probe, and S15/S16 (2c919ca1)

The working tree has no uncommitted change under `.claude/scripts`, `.claude/hooks` or the schema. Every other file is byte-identical to the previous review, so their findings are confirmed and carried forward, not re-derived.

All reproduction ran in two `mktemp -d` scratch copies under the session scratchpad. Nothing in the real tree was written except this file. The gate's default mode passed on the scratch copy (`PASS — 101 research docs, baseline 13, 88 indexed, 17 excluded`, 4.7 s). The full `--self-test` on the scratch copy also passed: 16 of 16 mutations caught, S0 pass, 83 s.

Results:
- **CR-03 is fixed for the two causes it named** (PyYAML unavailable, and a schema defect the metaschema rejects). The generator exits 1 before any doc is read, the index stays byte-identical, and the regen hook exits 2 with `may be stale`.
- **The pre-flight is narrower than its docstring claims (CR-04, new).** It runs `check_schema` plus a probe entry that holds only `path`. A schema that is valid JSON Schema, passes `check_schema`, and validates the full manifest can still raise for every doc that carries an optional field. Example: factoring `stages.items` into `$defs` behind a `$ref`. In that case the index shrinks from 88 to 31 docs, and the generator and the regen hook both exit 0. The backstop does not fire, because 31 docs survive. This is the same failure CR-03 described, through a cause the 26-09 fix does not reach. Root cause: `entry_errors()` roots the validator at the `DocumentEntry` subschema, so no `#/$defs/...` reference can resolve.
- **The validator pre-flight was not implemented (WR-07, new).** It was part of CR-03's fix text. With a broken schema pattern, the validator still dies with a traceback and exit 1. The regen hook now reports the defect, so this is downgraded from the CR-03 path to a warning.
- **No regression from 26-09 in the gate.**
  - The new sub-checks are non-vacuous. Each one starts from a one-doc index, and P1/P2 refuse to run unless the planted pattern replaced the expected one.
  - The shadow `yaml` rides a per-command `PYTHONPATH` prefix only.
  - All writes go under `$WORK`. The in-process backstop probe runs with `-B`, so no `__pycache__` lands in the real `.claude/scripts/`.
  - No pre-flight false positive on the current schema with jsonschema 4.26.0 / PyYAML 6.0.3 / Python 3.14.2.
  - Backstop over-firing needs a corpus where nothing indexes and at least one doc raises unexpectedly. That keeps a stale index with exit 1 (reported as may-be-stale), which is the intended trade.
- **Every earlier open finding still reproduces:** CR-02, WR-01, WR-02, WR-03, WR-05, WR-06, IN-01 to IN-05, and IN-07.

Necessity was assessed against the rubric. No finding met the evidence rule.

Each finding says whether it was **reproduced** (run in a scratch copy, or read-only on the real tree) or **inferred** (from reading the code).

## Resolved since previous review

- **CR-03: fixed for the generator and regen-hook path.** `generate-resource-index.py:56-72` (`preflight`), called from `load_schema()` at line 89, and the backstop at lines 183-189. Reproduced on a scratch copy holding the real 101-doc corpus and an 88-doc index:
  - **`yaml` shadowed via `PYTHONPATH` (module raises `ModuleNotFoundError`):** generator rc=1, `Error: PyYAML is required to build the research index: ModuleNotFoundError: …`, index sha256 unchanged (88 docs). Regen hook rc=2, `generator exited 1; .claude/resource-index.json may be stale` plus the pre-flight line, index still 88.
  - **`yaml` shadowed by an empty module (import succeeds, no API):** the pre-flight passes. Every doc then fails with `unexpected error: AttributeError`, and the backstop exits 1 with `no doc indexed and 89 of 101 skipped with an unexpected error; index not written`. The index is unchanged, so the backstop covers what the import check cannot.
  - **Schema defects:** a bad `keywords` item pattern `^[a-z0-9-+$`, a bad *optional* `plugins` item pattern, `title.type: "strng"`, `title.minLength: 1.5`, and `stages.items.maximum: "4"` each gave generator rc=1 with `Cannot use schema at … SchemaError: …`, hook rc=2, and 88 docs kept. `check_schema` applies the `regex` format checker in jsonschema 4.26, so optional-field patterns are caught even though the probe entry never reaches them.
  - **Gate:** CHECK 4 sub-checks Y1/Y2/P1/P2 and the backstop probe pass in default mode on the scratch copy. S15 and S16 are wired to the two mechanisms.

  Residuals are filed separately: CR-04 (a systemic cause the pre-flight misses, which shrinks the index instead of emptying it) and WR-07 (the validator half of CR-03's fix).
- **IN-06** (retired last pass into CR-03) is now covered by the pre-flight's PyYAML import check.

## Critical Issues

### CR-02: verify-freshness rewrites lines outside the frontmatter and can delete a frontmatter line

**File:** `.claude/scripts/verify-freshness.py:204-219` (same pattern in `parse_last_verified`, line 111)
**Issue:** File unchanged since the previous review. `update_verified()` runs `re.sub(r"^(last_verified:\s*).*$", …)` and the `juce_version` twin over the whole file with `re.MULTILINE`, and `\s*` crosses `\n`. That causes two failures:
- **Empty `last_verified:` value:** the following `juce_version` line is replaced by the bare date.
- **Field missing from the frontmatter but present in the body:** the body is rewritten instead.

Both report `Updated …` with exit 0, and no hook fires, because the write does not go through Write/Edit.
**Reproduced (this pass):**
- `last_verified:` / `juce_version: "8.0.0"` became `last_verified:` / `2026-11-17`.
- A fenced YAML example in the body was restamped to `2026-11-17` / `"8.0.15"` while the frontmatter was left alone.
- Both printed `Updated`, and the run printed `2 updated, 0 skipped` with rc=0.

**Fix:** limit both substitutions to the frontmatter span, and keep the value on the same line:
```python
m = re.match(r"^---\n(.*?)\n---", content, re.DOTALL)
if not m:
    return False
fm = m.group(1)
fm = re.sub(r"^(last_verified:[ \t]*).*$", rf"\g<1>{today_str}", fm, count=1, flags=re.M)
fm = re.sub(r"^(juce_version:[ \t]*).*$", rf'\g<1>"{juce_version}"', fm, count=1, flags=re.M)
content = content[:m.start(1)] + fm + content[m.end(1):]
```
Apply the same `[ \t]*` and frontmatter scoping to `parse_last_verified`.

### CR-04: The pre-flight misses a valid-schema `$ref`, and every doc that carries the referencing field drops out of the index with exit 0

**File:** `.claude/scripts/research_frontmatter.py:148-155` (root cause), `.claude/scripts/generate-resource-index.py:64-67` (pre-flight probe), `:183-186` (backstop condition); affects `.claude/hooks/regenerate-manifest.py:64`
**Issue:** `entry_errors()` builds `jsonschema.Draft202012Validator(definition)`, where `definition` is the `DocumentEntry` subschema taken out of the file. Inside it, any `"$ref": "#/$defs/X"` resolves against `DocumentEntry`, which has no `$defs`, so it raises `PointerToNowhere` for every doc that carries the field. Factoring a property's item schema into `$defs` is the usual JSON Schema refactor, and this schema already references `#/$defs/DocumentEntry` itself. Such a change:
- passes `check_schema`;
- validates the full manifest correctly (`Draft202012Validator(full_schema)` resolves the ref);
- passes the pre-flight probe `{"path": "research/preflight.md"}`, which never visits an optional property.

The per-doc catch-all then turns it into `unexpected error:` skips. The backstop fires only when **no** doc is indexed. If the field is optional, every doc without it survives, the index is rewritten smaller, and the generator exits 0. The regen hook therefore exits 0, and Claude sees nothing. In hook mode, the validator dies with a traceback and exit 1, which is non-blocking.

This is the CR-03 failure (a schema-level cause silently removes indexed docs) through a path the 26-09 pre-flight does not cover. It also contradicts `load_schema()`'s new docstring ("exit 1 when … the schema is unusable") and the module docstring's systemic-failure paragraph. 26-09-SUMMARY lists "partial systemic failure … index shrinks and the run still exits 0" as an open assumption. This is a concrete, reproducible instance of it.

**Reproduced (this pass):** in a scratch copy with the real 101-doc corpus and an 88-doc index, I moved `stages.items` to `$defs.Stage` and replaced it with `{"$ref": "#/$defs/Stage"}`.
- `check_schema` passed, and full-manifest validation of the existing index reported no errors.
- The generator returned rc=0 with `Documents indexed: 31` and `Files skipped: 70`. 57 of those skips were `unexpected error: _WrappedReferencingError: PointerToNowhere: '/$defs/Stage' does not exist within {…entire subschema…}`, and the index was rewritten from 88 docs to 31.
- After restoring 88 docs and re-planting, the regen hook returned rc=0 with the index at 31.
- The validator CLI on a doc with `stages` returned rc=1 with a traceback.

The 57 dropped docs are exactly the stage-targeted ones that `discover()` and `inject_context()` rank by stage.

**Fix:** root the validator at the full schema so that `$defs` references resolve, and make the pre-flight probe visit every property:
```python
# research_frontmatter.entry_errors
definition = _document_entry(schema)
if not require_path:
    definition = copy.deepcopy(definition)
    definition["properties"].pop("path", None)
    definition["required"] = [r for r in definition.get("required", []) if r != "path"]
defs = {**schema.get("$defs", {}), "DocumentEntry": definition}
validator = jsonschema.Draft202012Validator({"$defs": defs, "$ref": "#/$defs/DocumentEntry"})
```
I verified this in the scratch copy: the `$defs.Stage` refactor resolves, and `stages: [1, 9]` still reports `['stages', 1] maximum`.

In `preflight()`, add a probe entry that sets **every** `DocumentEntry` property to a schema-valid value (the field set of `fixtures/research/valid-reference.md`), so that every subschema, `$ref` included, is walked once before any doc is read. Add a gate sub-check that plants the `$defs.Stage` refactor on `hookroot-systemic` (with a `stages:` doc) and asserts that the doc stays indexed.

## Warnings

### WR-01: Unknown frontmatter keys are dropped silently, so `plugin:` typos lose the plugin boost

**File:** `.claude/scripts/research_frontmatter.py:79-95` (used by `validate-research-frontmatter.py:77`, `generate-resource-index.py:104`)
**Issue:** Unchanged. `entry_fields()` copies only schema-defined keys before validation, so `additionalProperties: false` (`resource-index.schema.json:22`) never fires for frontmatter. A misspelled optional key passes the validator and the gate and is then thrown away. The same gap would let `Status: needs-fix` publish an excluded doc as current.
**Reproduced (this pass, read-only on the real tree):** these four still declare singular `plugin:`:
- `research/2d-vowel-morph-xy-pad.md`
- `research/O-Contrabass-drone-and-subharmonics.md`
- `research/O-Contrabass-research-synthesis.md`
- `research/O-Formant-deep-research.md`

The scratch index also has 0 docs with `plugins`.
**Fix:** in the validator only, report unknown keys that are near-misses of schema properties:
```python
known = set(research_frontmatter._document_entry(schema)["properties"])
for k in frontmatter:
    if k not in known and (k.lower() in known or k.rstrip("s") in known or k + "s" in known):
        errors.append(f"{k}: unknown key (did you mean a schema field?)")
```
In the four docs, rename `plugin:` to `plugins: [O-…]`.

### WR-02: verify-freshness exits 0 when nothing was stamped

**File:** `.claude/scripts/verify-freshness.py:256-276, 328-330`
**Issue:** Unchanged. A missing file, a file with no frontmatter, and a file with no `last_verified`/`juce_version` all count as "skipped", and `main()` exits 0 regardless.
**Reproduced (this pass):** `verify-freshness.py research/typo.md` printed `Warning: File not found …` and `0 updated, 1 skipped` with rc=0.
**Fix:**
```python
updated = batch_update(files=args.files, juce_version=juce_version)
sys.exit(0 if updated == len(args.files) else 1)
```

### WR-03: The `--juce-version` override is not validated

**File:** `.claude/scripts/verify-freshness.py:329`
**Issue:** Unchanged. The repo pin is checked against `JUCE_PIN_PATTERN`, but `args.juce_version` is stamped exactly as given, so the doc can silently leave the index on the next regen.
**Reproduced (this pass):** `--juce-version latest research/zz/ok.md` wrote `juce_version: "latest"`, printed `Updated … (JUCE latest)`, and returned rc=0.
**Fix:**
```python
if args.juce_version is not None and not JUCE_PIN_PATTERN.match(args.juce_version):
    print(f"Error: --juce-version {args.juce_version!r} is not MAJOR.MINOR.PATCH", file=sys.stderr)
    sys.exit(1)
```
Also restrict `JUCE_PIN_PATTERN` to `[0-9]` (or add `re.ASCII`).

### WR-05: inject-context.py exits 1 at import when PyYAML is missing

**File:** `.claude/scripts/inject-context.py:25-29` (also `39-43`)
**Issue:** Unchanged. This breaks the D-12 exit-0 contract the skill call sites rely on.
**Reproduced (this pass):** with `yaml` shadowed, `inject-context.py --stage 2 --agent dsp-agent` printed `Error: PyYAML package required…` and returned rc=1.
**Fix:** import `yaml` lazily in `extract_content()`, and fall back to the no-frontmatter title path on `ImportError`. Wrap the discover-module load in a `try` that prints `Error: Context injection failed: …` and continues with no results.

### WR-06: The hard-coded-literal check in test-verify-freshness skips any line containing `#`

**File:** `.claude/scripts/tests/test-verify-freshness.sh:65`
**Issue:** Unchanged. `grep -v '^.*#'` drops any line that contains `#` anywhere.
**Reproduced (this pass):** `PIN = "8.0.15"  # fallback` gives MISSED.
**Fix:** `grep -vE '^[0-9]+:[[:space:]]*#'`.

### WR-07: The validator still has no schema pre-flight: a broken schema crashes it with a traceback and exit 1 (CR-03 residual)

**File:** `.claude/hooks/validators/validate-research-frontmatter.py:84-100` (and `:59-62`)
**Issue:** CR-03's fix asked for "the same pre-flight in the validator's `validate_paths()`". 26-09 did not implement it (26-09-SUMMARY, key decision 3). `validate_paths()` catches only `(OSError, ValueError)` from `load_schema()`, and nothing around `validate_file()`. The defects that the generator's pre-flight now reports cleanly instead escape from `iter_errors()` as uncaught `re.PatternError`, `TypeError` or `PointerToNowhere`. In hook mode, that is exit 1, which PostToolUse treats as non-blocking: the user sees a traceback and Claude gets nothing from the validator. The regen hook now surfaces the schema defect with exit 2, which is why this is a warning and no longer part of a critical finding.

`missing_dependencies()` uses `find_spec`, so a `yaml` that is present but broken passes it and also ends in a traceback.

**Reproduced (this pass):** validator CLI on a scratch doc:
- keywords pattern `^[a-z0-9-+$`: rc=1, `re.PatternError: unterminated character set`
- `stages.items.maximum: "4"`: rc=1, `TypeError: '>' not supported between instances of 'int' and 'str'`
- `$defs.Stage` refactor (CR-04): rc=1, `PointerToNowhere`

The same schemas give the generator rc=1 with a `Cannot use schema at` message (or rc=0 for CR-04).
**Fix:** move `preflight()` into `research_frontmatter` as `check_usable(schema)`, which raises a single `SchemaUnusable` error, and call it from both the generator and `validate_paths()`:
```python
try:
    schema = research_frontmatter.load_schema()
    research_frontmatter.check_usable(schema)
except (OSError, ValueError, research_frontmatter.SchemaUnusable) as e:
    print(f"FRONTMATTER ERROR [validator]: cannot use schema: {e}", file=sys.stderr)
    return EXIT_INVALID
```
Add a gate sub-check that runs the validator in hook mode on `hookroot-systemic` after the pattern plant, and asserts rc=2 with `cannot use schema`.

## Info

### IN-01: discover-resources CLI fails with a traceback (exit 1) on a non-UTF-8 manifest

**File:** `.claude/scripts/discover-resources.py:149-155`
**Issue:** Unchanged. `UnicodeDecodeError` escapes `load_and_validate_manifest()`.
**Reproduced (this pass):** `--manifest` pointing at a file that starts with byte `0xff` gave rc=1 and a `UnicodeDecodeError` traceback.
**Fix:** catch `(json.JSONDecodeError, UnicodeDecodeError, RecursionError)` and route the error through `_fail`.

### IN-02: Neither test script is run by any runner or by the gate

**File:** `.claude/scripts/tests/test-schema-passthrough.sh`, `.claude/scripts/tests/test-verify-freshness.sh`
**Issue:** Unchanged. Outside `.planning/`, no `*.sh/*.md/*.json/*.py/*.yml` references either script. The gate is now CHECKs 1-9 with self-test cases S0-S16, and still covers neither TOOL-04 nor TOOL-06.
**Reproduced (this pass, read-only grep):** zero non-planning references.
**Fix:** call both scripts from `check-research-corpus.sh` as a new CHECK with its own self-test case.

### IN-03: The self-test summary always says "positive control passed"

**File:** `.claude/scripts/check-research-corpus.sh:300-305, 343, 361`
**Issue:** Unchanged apart from the 14 → 16 count. A failed S0 tree copy makes `run_case` return 0, so `run_case S0 … || return 1` does not stop the run, and line 361 still prints "positive control passed". Inferred.
**Fix:** return 1 from `run_case` when the S0 copy fails, and print the S0 result from a variable instead of a literal.

### IN-04: "Updated … (JUCE x)" is printed when no juce_version line exists

**File:** `.claude/scripts/verify-freshness.py:268-271`
**Issue:** Unchanged.
**Reproduced (this pass):** a doc with `last_verified` and no `juce_version` printed `Updated: research/zz/nojv.md -> 2026-11-17 (JUCE 8.0.15)`, and the file still has 0 `juce_version` lines.
**Fix:** report which fields actually changed, or insert the missing field.

### IN-05: The index `path` pattern admits `..`, and inject-context reads whatever path the index names

**File:** `.claude/resource-index.schema.json:24`, `.claude/scripts/inject-context.py:141`
**Issue:** Unchanged. `^research/.+\.md$` accepts `research/../../../x.md`, and `extract_content` resolves `Path(base) / filepath` with no containment check. Inferred.
**Fix:** use `^research/(?!.*(^|/)\.\.(/|$))[^\s]+\.md$`, or check `full_path.resolve().is_relative_to((base / "research").resolve())` before reading.

### IN-07: batch_update reads files without error handling

**File:** `.claude/scripts/verify-freshness.py:263`
**Issue:** Unchanged.
**Reproduced (this pass):** running `ok.md bad.md n2.md` (with byte `0xff` in `bad.md`) stamped `ok.md`, then raised `UnicodeDecodeError`. `n2.md` kept `last_verified: 2020-01-01`.
**Fix:** wrap the read in `try/except (OSError, UnicodeDecodeError)` and count the file as a failure.

### IN-08: `first_line()` is duplicated, and neither copy bounds the message length

**File:** `.claude/scripts/generate-resource-index.py:51-53, 106`; `.claude/scripts/research_frontmatter.py:64, 67`
**Issue:** 26-09 added `first_line()` but left `read_entry()`'s inline copy of the same expression at line 106, and the parser has two more copies. None of them caps the length. In the CR-04 reproduction, each `unexpected error:` reason carried the whole `DocumentEntry` subschema, about 2.6 KB on one line. That went into stderr, the regen hook's forwarded lines, and the tracked `.claude/frontmatter-issues.txt`, 57 times.
**Fix:** have `read_entry()` call `first_line()`, and truncate inside it (for example `[:200]`, with `…`). Optionally move the helper into `research_frontmatter` so the parser can share it.

---

_Reviewed: 2026-11-18T01:19:08Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
