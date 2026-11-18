---
phase: 26-index-discovery-repair
reviewed: 2026-11-18T00:27:17Z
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
  warning: 5
  info: 6
  total: 13
  necessity: 0
status: issues_found
---

# Phase 26: Code Review Report

**Reviewed:** 2026-11-18T00:27:17Z
**Depth:** standard
**Files Reviewed:** 12
**Status:** issues_found

## Summary

This is a re-review of the whole Phase 26 scope after gap-closure plan 26-08 (commits 8910562b, 03a137eb, 9f6dcc3c). Those commits changed `research_frontmatter.py`, `generate-resource-index.py`, `regenerate-manifest.py` and `check-research-corpus.sh`, and added the fixture `invalid-date.md`. They were meant to fix CR-01 and WR-04.

I checked every previous finding against the current source and re-ran each one in the scratchpad. Nothing was written to the real tree. I did not run `check-research-corpus.sh` in default mode, because its CHECK 3 runs the generator on the real tree, and another session shares this checkout.

Results:
- **CR-01 and WR-04 are fixed.** An impossible date is now reported in the generator, the validator (CLI and hook mode) and the gate. A failing generator now makes the regen hook exit 2.
- **26-08 adds a regression (CR-03).** The new catch-all `except Exception` in `read_entry()` turns failures that hit every doc into per-doc skips. A missing PyYAML or a broken schema now overwrites the live index with `documents: []`. The generator and the regen hook both exit 0, which undoes WR-04's fix for the exact causes WR-04 named.
- **Not touched by 26-08, still reproduce:** CR-02, WR-01, WR-02, WR-03, WR-05, WR-06, IN-01 to IN-05, and IN-07. `verify-freshness.py`, `inject-context.py`, `discover-resources.py`, the schema and both test scripts are byte-identical to the previous review.

Necessity was assessed with the rubric read. No finding met the evidence rule. The `(TypeError, RecursionError)` arms of the new parser catch could be argued unreachable under `SafeLoader`, but that is not provable from the repo, so I report nothing.

Each finding says whether it was **reproduced** (run in the scratchpad, or read-only on the real tree) or **inferred** (from reading the code).

## Resolved since previous review

- **CR-01: fixed.** `research_frontmatter.py:66-68` now catches `ValueError` and reports it as `invalid YAML value: ValueError: …`. Reproduced: the generator skips `2026-02-30` and exits 0, and the index is still written. The validator reports `2026-02-30`, `2026-13-01` and `25:00:00` as three separate errors in one CLI run and exits 2. The gate covers this in CHECK 2(a-c), CHECK 4, and self-test cases S12 and S13.
- **WR-04: fixed.** `regenerate-manifest.py:64-71` checks `proc.returncode`, prints the may-be-stale warning plus the last 5 stderr lines, and exits 2. The forwarded per-doc skip lines are still exit-0 output that Claude never sees, but the docstring (lines 7-11) now states that the validator hook owns that report. The gate covers this with CHECK 4 run 2 and self-test case S14. Note: CR-03 bypasses this fix for failures that hit every doc.
- **IN-06: retired, NOT fixed; replaced by CR-03.** The generator still never checks for PyYAML. The symptom has changed: the 26-08 catch-all swallows the `ImportError`. Instead of a traceback with exit 1, the index is now wiped with exit 0, which is more severe. CR-03 tracks it.

## Critical Issues

### CR-02: verify-freshness rewrites lines outside the frontmatter and can delete a frontmatter line

**File:** `.claude/scripts/verify-freshness.py:204-219` (same pattern in `parse_last_verified`, line 111)
**Issue:** `update_verified()` runs `re.sub(r"^(last_verified:\s*).*$", …)` and the matching `juce_version` substitution over the **whole file** with `re.MULTILINE`, not just the frontmatter. `\s*` also matches `\n`, which causes two failures:
- **Empty value:** `last_verified:` followed by `juce_version: "8.0.0"`. `\s*` swallows the newline, and the `juce_version` line is replaced by the date. The result is `last_verified:` followed by a bare `2026-11-17` line, which is invalid frontmatter. The tool prints `Updated … (JUCE 8.0.15)` and exits 0.
- **Field missing from frontmatter, present in the body** (for example a fenced YAML example): the body is rewritten, the frontmatter is left unchanged, and the tool reports `Updated` with exit 0.

A doc damaged this way silently drops out of the index on the next regen, because these writes do not go through the Write/Edit tools, so no hook fires.
**Reproduced (this pass):** both shapes, in a scratch tree, produced exactly the output above with rc=0.
**Fix:** limit both substitutions to the frontmatter span and keep the value on the same line:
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

### CR-03: The 26-08 per-doc catch-all turns failures that hit every doc into an empty index, with exit 0 from both the generator and the regen hook

**File:** `.claude/scripts/generate-resource-index.py:67-75` (also `:45-57` and `:180`; affects `.claude/hooks/regenerate-manifest.py:64`)
**Issue:** `read_entry()` now wraps parsing and validation in `except Exception`. That is correct for a defect in one doc. It is wrong for a failure that is a property of the environment or the schema, because that failure raises for every doc in turn:
- **PyYAML missing.** `parse_frontmatter_text()` imports `yaml` lazily, and `load_schema()` checks only `jsonschema` (the old IN-06). Every doc becomes `unexpected error: ImportError`.
- **Schema defect that `load_schema()` does not catch.** Examples: a bad regex in a `pattern` (`re.PatternError`), an unknown `type` name (`UnknownType`), or a non-integer `minLength` (`TypeError`). All of these raise inside `validator.iter_errors()`.

In both cases `documents` ends up empty. `index_unchanged()` is False, so `write_index()` atomically **replaces the good index with `documents: []`**. The generator prints `Files skipped (invalid frontmatter): N` (the label is wrong too) and exits 0. Because the exit code is 0, the regen hook's new `returncode != 0` branch never fires: it exits 0 and Claude sees nothing. Every later `discover()` and `inject_context()` call then quietly returns "No relevant research resources discovered".

Before 26-08, both causes crashed the generator with exit 1 and left the old index in place. With 03a137eb, that crash would have surfaced as hook exit 2. So 26-08 undoes its own WR-04 fix for the "missing jsonschema/PyYAML" case WR-04 named. In the schema case, the validator hook does not compensate: it also crashes with a traceback and exit 1 (`validate-research-frontmatter.py:78`, uncaught), which PostToolUse treats as non-blocking. The gate's CHECK 3 count catches the empty index only when someone runs the gate. The new CHECK 4 probe tests only a one-doc exception, so no self-test case covers this path.
**Reproduced (this pass):** in a scratch root with a good 2-doc index:
- Shadowing `yaml` with a module that raises `ImportError` gave generator rc=0, `Documents indexed: 0`, and an index with 0 documents. The regen hook gave rc=0 and the index stayed at 0 documents.
- Changing the `keywords` item pattern to `^[a-z0-9-+$` gave generator rc=0, 2 docs skipped with `unexpected error: PatternError`, and an index with 0 documents. The validator on the same tree gave a traceback with rc=1.

**Fix:** fail before the loop for anything that is not a per-doc defect, and keep the catch-all only as the per-doc backstop:
```python
def load_schema():
    try:
        import jsonschema
        import yaml  # noqa: F401
    except ImportError as e:
        print(f"Error: {e.name} is required to build the research index", file=sys.stderr)
        sys.exit(1)
    try:
        schema = research_frontmatter.load_schema(SCHEMA_PATH)
        jsonschema.Draft202012Validator.check_schema(schema)        # unknown types, bad keywords
        research_frontmatter.entry_errors({"path": "research/x.md"}, schema)  # compiles every pattern
    except Exception as e:
        print(f"Error: Cannot use schema at {SCHEMA_PATH}: {type(e).__name__}: {e}", file=sys.stderr)
        sys.exit(1)
    return schema
```
Add a backstop in `generate_manifest()`: if every doc was skipped with `unexpected error:`, exit 1 without writing. Rename the summary label to `Files skipped`. Use the same pre-flight in the validator's `validate_paths()`, so that a broken schema gives exit 2 and not a traceback. Add a self-test case (yaml shadowed via `PYTHONPATH`, or a broken schema pattern) that asserts generator exit != 0, regen hook exit 2, and an unchanged index.

## Warnings

### WR-01: Unknown frontmatter keys are dropped silently, so `plugin:` typos lose the plugin boost

**File:** `.claude/scripts/research_frontmatter.py:79-95` (used by `validate-research-frontmatter.py:77`, `generate-resource-index.py:72`)
**Issue:** `entry_fields()` copies only the keys the schema defines, before validation. The schema's `additionalProperties: false` (`resource-index.schema.json:22`) therefore never fires for frontmatter, and a misspelled optional key passes the validator and the gate and is then thrown away. The same gap would let `Status: needs-fix` publish an excluded doc as current, which is the risk the T-26-19 injection fence exists for.
**Reproduced (this pass, read-only on the real tree):** the following still declare singular `plugin:`:
- `research/2d-vowel-morph-xy-pad.md`
- `research/O-Contrabass-drone-and-subharmonics.md`
- `research/O-Contrabass-research-synthesis.md`
- `research/O-Formant-deep-research.md`

`discover-resources.py --stage 0 --role research --plugin O-Contrabass --threshold 0 --max-results 500` returns all four with `plugins: []` and no `plugin_match`.
**Fix:** in the validator only, report unknown keys that are near-misses of schema properties, and keep legitimate extras allowed:
```python
known = set(research_frontmatter._document_entry(schema)["properties"])
for k in frontmatter:
    if k not in known and (k.lower() in known or k.rstrip("s") in known or k + "s" in known):
        errors.append(f"{k}: unknown key (did you mean a schema field?)")
```
In the four docs, rename `plugin:` to `plugins: [O-…]`.

### WR-02: verify-freshness exits 0 when nothing was stamped

**File:** `.claude/scripts/verify-freshness.py:256-276, 328-330`
**Issue:** `batch_update()` counts a missing file, a file with no frontmatter, and frontmatter with no `last_verified`/`juce_version` as "skipped". `main()` exits 0 regardless. A path typo looks successful to the caller and to any skill that runs this.
**Reproduced (this pass):** `verify-freshness.py research/typo.md` printed `0 updated, 1 skipped` and returned rc=0.
**Fix:**
```python
updated = batch_update(files=args.files, juce_version=juce_version)
sys.exit(0 if updated == len(args.files) else 1)
```
Also insert missing `last_verified`/`juce_version` lines instead of skipping the doc.

### WR-03: The `--juce-version` override is not validated

**File:** `.claude/scripts/verify-freshness.py:329`
**Issue:** The repo pin is checked against `JUCE_PIN_PATTERN`; `args.juce_version` is stamped exactly as given. Values such as `latest` or `8.0`, or one containing `"`, produce a `juce_version` that fails the schema or breaks the YAML quoting, and the doc silently leaves the index on the next regen. `--juce-version ""` falls back to the pin instead of erroring.
**Reproduced (this pass):** `--juce-version latest research/ok.md` wrote `juce_version: "latest"`, printed `Updated … (JUCE latest)`, and returned rc=0.
**Fix:**
```python
if args.juce_version is not None and not JUCE_PIN_PATTERN.match(args.juce_version):
    print(f"Error: --juce-version {args.juce_version!r} is not MAJOR.MINOR.PATCH", file=sys.stderr)
    sys.exit(1)
```
Also change `JUCE_PIN_PATTERN` to `[0-9]` (or add `re.ASCII`), so that Unicode digits cannot pass.

### WR-05: inject-context.py exits 1 at import when PyYAML is missing

**File:** `.claude/scripts/inject-context.py:25-29` (also `39-43`: the discover module is executed outside any `try`)
**Issue:** The D-12 contract in `inject_context()`'s docstring, and the skill call sites, rely on exit 0. The module instead calls `sys.exit(1)` at import when `yaml` is absent. An exception while executing `discover-resources.py` at import time also escapes as a traceback.
**Reproduced (this pass):** with `yaml` shadowed, `inject-context.py --stage 2 --agent dsp-agent` printed the PyYAML error and returned rc=1.
**Fix:** import `yaml` lazily inside `extract_content()`; on `ImportError`, fall back to the no-frontmatter title path. Wrap the discover module load in a `try` that prints `Error: Context injection failed: …` and continues with no results.

### WR-06: The hard-coded-literal check in test-verify-freshness skips any line containing `#`

**File:** `.claude/scripts/tests/test-verify-freshness.sh:65`
**Issue:** `grep -v '^.*#'` drops every line containing a `#` anywhere, not only comment lines. A likely regression, `PIN = "8.0.15"  # fallback`, therefore passes the TOOL-06 "no hard-coded MAJOR.MINOR.PATCH literal" case.
**Reproduced (this pass):** `printf 'PIN = "8.0.15"  # fallback\n' | grep -nE … | grep -v '^.*#' | grep -q .` prints MISSED.
**Fix:** filter only lines whose code part is a comment: `grep -vE '^[0-9]+:[[:space:]]*#'` (the input carries `grep -n` prefixes).

## Info

### IN-01: discover-resources CLI fails with a traceback (exit 1) on a non-UTF-8 manifest

**File:** `.claude/scripts/discover-resources.py:149-155`
**Issue:** `UnicodeDecodeError` is a `ValueError`, not a `JSONDecodeError` or an `OSError`. It escapes `load_and_validate_manifest()`, which contradicts the docstring's "The CLI still exits 0".
**Reproduced (this pass):** `--manifest` pointing at a file containing byte `0xff` gives a traceback and rc=1.
**Fix:** catch `(json.JSONDecodeError, UnicodeDecodeError, RecursionError)` and route the error through `_fail`.

### IN-02: Neither test script is run by any runner or by the gate

**File:** `.claude/scripts/tests/test-schema-passthrough.sh`, `.claude/scripts/tests/test-verify-freshness.sh`
**Issue:** Only `.planning/` documents reference either script; no `*.sh/*.md/*.json/*.py/*.yml` outside `.planning/` does. `check-research-corpus.sh` (now CHECKs 1-9 and S0-S14) still covers neither TOOL-04 nor TOOL-06.
**Reproduced (this pass, read-only grep).**
**Fix:** call both scripts from `check-research-corpus.sh` as a new CHECK with its own self-test case, or document the runner.

### IN-03: The self-test summary always says "positive control passed"

**File:** `.claude/scripts/check-research-corpus.sh:289-293, 331, 347`
**Issue:** If `build_tree` fails for S0, `run_case` returns 0, so `run_case S0 … || return 1` does not stop the run. Line 347 then prints "positive control passed" unconditionally. The verdict is still FAILED (`ST_BAD > 0`), but the summary line contradicts it. Inferred; the code is unchanged apart from the 11 → 14 count.
**Fix:** return 1 from `run_case` when the S0 tree copy fails, and print the S0 result from a variable instead of a literal.

### IN-04: "Updated … (JUCE x)" is printed when no juce_version line exists

**File:** `.claude/scripts/verify-freshness.py:268-271`
**Issue:** If only `last_verified` matched, the message still claims the JUCE version was stamped.
**Reproduced (this pass):** a doc with `last_verified` and no `juce_version` printed `Updated: research/nojv.md -> 2026-11-17 (JUCE 8.0.15)`, and the file still has no `juce_version`.
**Fix:** report which fields actually changed, or insert the missing field (see WR-02).

### IN-05: The index `path` pattern admits `..`, and inject-context reads whatever path the index names

**File:** `.claude/resource-index.schema.json:24`, `.claude/scripts/inject-context.py:141`
**Issue:** `^research/.+\.md$` accepts `research/../../../x.md`. `extract_content` resolves `base / filepath` with no containment check, so a hand-edited or tampered index could inject any readable `.md` into agent prompts. The generator never produces such paths. Inferred; both lines are unchanged.
**Fix:** use `^research/(?!.*(^|/)\.\.(/|$))[^\s]+\.md$`, or check `full_path.resolve().is_relative_to((base / "research").resolve())` before reading.

### IN-07: batch_update reads files without error handling

**File:** `.claude/scripts/verify-freshness.py:263`
**Issue:** `filepath.read_text()` has no error handling. A non-UTF-8 file, or a directory path, aborts the batch with a traceback after earlier files have already been stamped. `update_verified` guards its own read, but this read comes first.
**Reproduced (this pass):** running `ok.md bad.md nojv.md` (with byte `0xff` in `bad.md`) stamped `ok.md`, then raised `UnicodeDecodeError`, and `nojv.md` was never reached.
**Fix:** wrap the read in `try/except (OSError, UnicodeDecodeError)` and count the file as a failure (see WR-02's exit code).

---

_Reviewed: 2026-11-18T00:27:17Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
