---
phase: 26-index-discovery-repair
reviewed: 2026-11-17T22:55:28Z
depth: standard
files_reviewed: 11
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
findings:
  critical: 2
  warning: 6
  info: 7
  total: 15
  necessity: 0
status: issues_found
---

# Phase 26: Code Review Report

**Reviewed:** 2026-11-17T22:55:28Z
**Depth:** standard
**Files Reviewed:** 11
**Status:** issues_found

## Summary

I reviewed the shared frontmatter contract, the generator, discovery, injection, the freshness tool, the corpus gate, both test scripts and the two PostToolUse hooks. The gate passes on the current tree (`bash .claude/scripts/check-research-corpus.sh` exits 0: 101 docs, baseline 13, 88 indexed, 17 excluded). Tracked outputs were not modified.

Main concerns:
1. A single impossible calendar date in any research doc crashes the shared YAML parser. The generator then writes no index, the validator crashes instead of reporting, and the regen hook hides the failure.
2. `verify-freshness.py` writes files with regexes that ignore the frontmatter boundary and can match across line breaks.
3. Frontmatter keys outside the schema are dropped silently. This already affects 4 indexed docs that use `plugin:` instead of `plugins:`.

Necessity was assessed (rubric read). No finding met the evidence rule: the `--all` post-parse check is deliberate defence in depth, and `resolved != research_root` matters when `research/` is a symlink to a `*.md` directory.

Each finding says whether it was **reproduced** (run in the scratchpad or read-only on the real tree) or **inferred** (from reading the code).

## Critical Issues

### CR-01: An impossible date in any doc crashes the generator and validator, and the regen hook hides it

**File:** `.claude/scripts/research_frontmatter.py:55-59` (callers: `.claude/scripts/generate-resource-index.py:59-73`, `.claude/hooks/validators/validate-research-frontmatter.py:65-79`, `.claude/hooks/regenerate-manifest.py:51-62`)
**Issue:** `parse_frontmatter_text()` catches only `yaml.YAMLError`. PyYAML's timestamp constructor calls `datetime.date(y, m, d)`, so a value like `created: 2026-02-30` or `last_verified: 2026-13-01` raises `ValueError`. Nothing in the call chain catches it:
- **Generator:** `read_entry()` does not catch it, so the run stops with a traceback and exit 1. No index is written. This breaks the module docstring's promise that a failing doc "never blocks the rest of the index".
- **Validator, hook mode:** exits 1 with a traceback instead of 2. Claude Code treats PostToolUse exit 1 as a non-blocking error, so Claude never learns the frontmatter is bad.
- **Validator, CLI mode:** stops at the first bad doc, so later docs are never checked.
- **Regen hook:** ignores the generator's exit code (see WR-04). The real index stops updating for every doc, with no message.
- **Gate:** `check-research-corpus.sh` does catch this (CHECK 1 and CHECK 3 go red), but only when someone runs it.

**Reproduced:** in a scratch root holding one real doc plus a copy of `rank-a-untagged.md` with `created: 2026-02-30`, the generator exited 1 and `.claude/` stayed empty. The validator exited 1 with `ValueError: day 30 must be in range 1..28 for month 2 in year 2026`.
**Fix:**
```python
# research_frontmatter.py
try:
    data = yaml.safe_load(match.group(1))
except yaml.YAMLError as e:
    first = (str(e).strip().splitlines() or ["unknown error"])[0]
    return None, f"invalid YAML: {first}"
except (ValueError, TypeError, RecursionError) as e:   # bad timestamps, etc.
    return None, f"invalid YAML value: {type(e).__name__}: {e}"
```
Also make `generate-resource-index.read_entry()` turn any per-doc `Exception` into a skip reason, so one doc can never abort the corpus. Add an invalid-date fixture to CHECK 2/CHECK 4 so the gate keeps this fixed.

### CR-02: verify-freshness rewrites lines outside the frontmatter and can delete a frontmatter line

**File:** `.claude/scripts/verify-freshness.py:204-219` (same pattern in `parse_last_verified`, line 111)
**Issue:** `update_verified()` runs `re.sub(r"^(last_verified:\s*).*$", ...)` and the matching `juce_version` substitution with `re.MULTILINE` over the **whole file**, not just the frontmatter block. Because `\s*` also matches `\n`, there are two failure modes:
- **Empty value:** `last_verified:` followed by `juce_version: "8.0.0"` on the next line. `\s*` takes the newline, `.*` takes the next line, and the `juce_version` line is replaced by the date. The result is invalid YAML (`last_verified:` then a bare `2026-11-17`). The tool prints `Updated: ... (JUCE 8.0.15)` and exits 0.
- **Field missing from frontmatter:** if the frontmatter has no `last_verified`/`juce_version` but the body has one (for example a fenced YAML example in a tooling doc), the body example is rewritten, the frontmatter is unchanged, and the tool reports `Updated`.

Neither shape is in the corpus today (no empty values; 66 of 101 docs lack `last_verified` but none has it in the body), so this is latent. It is still a file-writing tool that can damage docs while reporting success, and a doc broken this way silently leaves the index on the next regen.
**Reproduced:** in a scratch tree, both cases stamped as described above with exit 0.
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
Apply the same `[ \t]*` and frontmatter scoping to `parse_last_verified`. Insert any missing field instead of silently skipping it (see WR-02).

## Warnings

### WR-01: Unknown frontmatter keys are dropped silently, so `plugin:` typos lose the plugin boost

**File:** `.claude/scripts/research_frontmatter.py:70-86` (used by `validate-research-frontmatter.py:77`, `generate-resource-index.py:70`)
**Issue:** `entry_fields()` copies only schema-defined keys before validation. The schema's `additionalProperties: false` (`resource-index.schema.json:22`) therefore never fires for frontmatter. A misspelled optional key passes the validator and the gate and is then discarded. This is already happening: `research/O-Formant-deep-research.md`, `research/2d-vowel-morph-xy-pad.md`, `research/O-Contrabass-drone-and-subharmonics.md` and `research/O-Contrabass-research-synthesis.md` all declare `plugin: O-…` (singular). All four are indexed with no `plugins`, so `--plugin O-Contrabass` gives them no `plugin_match`. The same gap would let `Status: needs-fix` or `staus: superseded` publish an excluded doc as current, which is the T-26-19 risk the injection fence exists for. `research/wavetable-synthesis-3d-geometry.md` similarly uses `date:`/`tags:`.
**Reproduced:** `discover-resources.py --stage 0 --role research --plugin O-Contrabass --threshold 0` returns both Contrabass docs with `plugins: []` and no `plugin_match`.
**Fix:** in the validator only, report unknown keys that are near-misses of schema properties, while keeping legitimate extras (`related`, `source_documents`, …) allowed:
```python
known = set(_document_entry(schema)["properties"])
for k in frontmatter:
    if k not in known and (k.lower() in known or k.rstrip("s") in known or k + "s" in known):
        errors.append(f"{k}: unknown key (did you mean a schema field?)")
```
Fix the four `plugin:` docs (rename the key to `plugins: [O-…]`).

### WR-02: verify-freshness exits 0 when nothing was stamped

**File:** `.claude/scripts/verify-freshness.py:256-276, 328-330`
**Issue:** `batch_update()` counts a missing file, a file without frontmatter, and a doc whose frontmatter lacks `last_verified`/`juce_version` all as "skipped", and `main()` exits 0 regardless. A typo in the path, or stamping any of the 66 of 101 docs that have no `last_verified` line, looks successful to the caller and to any skill that runs it.
**Reproduced:** `verify-freshness.py research/typo.md` printed `0 updated, 1 skipped` with rc=0.
**Fix:** return non-zero when `updated < len(files)`, and insert the missing `last_verified`/`juce_version` lines into the frontmatter instead of skipping:
```python
updated = batch_update(files=args.files, juce_version=juce_version)
sys.exit(0 if updated == len(args.files) else 1)
```

### WR-03: `--juce-version` override is not validated

**File:** `.claude/scripts/verify-freshness.py:329`
**Issue:** the repo pin goes through `JUCE_PIN_PATTERN`, but `args.juce_version` is stamped as given. `--juce-version latest`, `8.0`, or a value containing `"` writes a `juce_version` that fails the schema pattern (or breaks the YAML quoting). These writes don't go through Claude's Write/Edit tools, so the validator hook never fires. The doc is then silently skipped from the index on the next regen. `--juce-version ""` falls back to the pin instead of erroring.
**Reproduced:** `--juce-version latest research/ov.md` wrote `juce_version: "latest"` and reported `Updated … (JUCE latest)` with rc=0.
**Fix:**
```python
if args.juce_version is not None and not JUCE_PIN_PATTERN.match(args.juce_version):
    print(f"Error: --juce-version {args.juce_version!r} is not MAJOR.MINOR.PATCH", file=sys.stderr)
    sys.exit(1)
```
Also use `re.ASCII` (or `[0-9]`) in `JUCE_PIN_PATTERN`, so Unicode digits cannot pass.

### WR-04: Regen hook ignores the generator's exit code

**File:** `.claude/hooks/regenerate-manifest.py:51-62`
**Issue:** `proc.returncode` is never checked, and only stderr lines containing the edited doc's path are forwarded. When the generator fails (missing jsonschema/PyYAML, unreadable schema, CR-01's crash), every research edit leaves `resource-index.json` stale and the hook prints nothing. Separately, the hook always exits 0, and Claude Code does not show stderr from an exit-0 PostToolUse hook to the model, so the forwarded skip reasons reach Claude only through the validator hook anyway.
**Reproduced:** in a scratch tree without the schema file, the hook exited 0 with empty stderr, while the generator run directly exited 1 (`Cannot load schema`).
**Fix:**
```python
if proc.returncode != 0:
    sys.stderr.write(f"Warning: regenerate-manifest: generator exited {proc.returncode}; "
                     f"resource-index.json NOT updated\n")
    sys.stderr.write("".join(proc.stderr.splitlines(keepends=True)[-5:]))
```
To surface the failure to Claude, exit 2 on generator failure (PostToolUse exit 2 shows stderr to Claude without blocking the edit).

### WR-05: inject-context.py exits 1 at import when PyYAML is missing

**File:** `.claude/scripts/inject-context.py:25-29` (also 39-43: discover module exec outside any try)
**Issue:** the D-12 contract in `inject_context()`'s docstring, and the 10 skill call sites, rely on exit 0. But the module calls `sys.exit(1)` at import time when `yaml` is absent, and an exception while executing `discover-resources.py` at import also escapes as a traceback. This was not introduced in Phase 26 (the line exists at `d29a2ed5`), but Phase 26 states the exit-0 guarantee and the gate never tests it.
**Reproduced:** with `sys.modules["yaml"] = None`, `inject-context.py --stage 2 --agent dsp-agent` printed the PyYAML error and exited 1.
**Fix:** import `yaml` lazily inside `extract_content()` (on ImportError, fall back to the no-frontmatter title path), wrap the discover module load in a try that prints `Error: Context injection failed: …`, and exit 0 from `main()`.

### WR-06: Hard-coded-literal check in test-verify-freshness skips any line containing `#`

**File:** `.claude/scripts/tests/test-verify-freshness.sh:65`
**Issue:** `grep -v '^.*#'` was meant to drop comment lines, but it drops every line that contains `#` anywhere. A regression like `PIN = "8.0.15"  # fallback` passes the "no hard-coded MAJOR.MINOR.PATCH literal" case. That makes the TOOL-06 guarantee vacuous for exactly the likely regression (a fallback default with a comment).
**Reproduced:** `printf 'PIN = "8.0.15"  # fallback\n' | grep -nE … | grep -v '^.*#' | grep -q .` prints MISSED.
**Fix:** filter only lines whose code part is a comment, e.g. `grep -vE '^[0-9]+:[[:space:]]*#'` (the input carries `grep -n` prefixes), or strip trailing comments before matching.

## Info

### IN-01: discover-resources CLI tracebacks (exit 1) on a non-UTF-8 manifest

**File:** `.claude/scripts/discover-resources.py:149-155`
**Issue:** `json.load` on an `encoding="utf-8"` handle raises `UnicodeDecodeError`, which is a `ValueError`, not a `JSONDecodeError` or `OSError`. It escapes, and the CLI exits 1, contradicting the module docstring ("The CLI still exits 0"). Through inject-context it is caught by the outer handler.
**Reproduced:** a manifest containing byte `0xff` gives a traceback and rc=1.
**Fix:** catch `(json.JSONDecodeError, UnicodeDecodeError, RecursionError)` and route through `_fail`.

### IN-02: Neither test script is run by any runner or by the gate

**File:** `.claude/scripts/tests/test-schema-passthrough.sh`, `.claude/scripts/tests/test-verify-freshness.sh`
**Issue:** outside `.planning/`, nothing references either script (grep over `*.sh/*.md/*.json/*.py/*.yml`). `check-research-corpus.sh` covers neither TOOL-04 passthrough nor TOOL-06, so a regression shows up only if someone remembers to run them. Inferred.
**Fix:** call both from `check-research-corpus.sh` as a CHECK 10, with a matching self-test case, or document the runner.

### IN-03: Self-test summary always says "positive control passed"

**File:** `.claude/scripts/check-research-corpus.sh:269-273, 311, 324`
**Issue:** if `build_tree` fails for S0, `run_case` returns 0, so `run_case S0 … || return 1` does not stop the run and the "SELF-TEST INVALID" path is skipped. Line 324 then prints "positive control passed" unconditionally. The final verdict is still FAILED (ST_BAD > 0), but the summary contradicts it. Inferred.
**Fix:** return 1 from `run_case` when the S0 tree copy fails, and print the S0 result from a variable rather than a literal.

### IN-04: "Updated … (JUCE x)" printed when no juce_version line exists

**File:** `.claude/scripts/verify-freshness.py:268-271`
**Issue:** if only `last_verified` matched, the message still claims the JUCE version was stamped. This applies today to `research/i18n-zh-hans-localization.md` (has `last_verified`, no `juce_version`). Inferred, with the corpus count checked.
**Fix:** report which fields changed, or insert the missing field (see WR-02).

### IN-05: Index `path` pattern admits `..`, and inject-context reads whatever the index names

**File:** `.claude/resource-index.schema.json:24`, `.claude/scripts/inject-context.py:141`
**Issue:** `^research/.+\.md$` accepts `research/../../../x.md`. `extract_content` resolves `base / filepath` with no containment check, so a hand-edited or tampered index (the repo is public) could inject any readable `.md` into agent prompts. The generator never produces such paths. Inferred.
**Fix:** use `^research/(?!.*(^|/)\.\.(/|$))[^\s]+\.md$`, or check `full_path.resolve().is_relative_to((base/"research").resolve())` before reading.

### IN-06: Generator checks for jsonschema but not PyYAML

**File:** `.claude/scripts/generate-resource-index.py:44-51`
**Issue:** without PyYAML the first doc raises `ModuleNotFoundError` from `parse_frontmatter_text` as a traceback, instead of the clean "Error: … required" exit used for jsonschema. Inferred.
**Fix:** check `import yaml` in `load_schema()` next to jsonschema.

### IN-07: batch_update reads files without error handling

**File:** `.claude/scripts/verify-freshness.py:263`
**Issue:** `filepath.read_text()` is not wrapped. A non-UTF-8 file or a directory path aborts the batch with a traceback after earlier files have already been stamped (`update_verified` does guard its own read). Inferred.
**Fix:** wrap it in `try/except (OSError, UnicodeDecodeError)` and count the file as a failure (see WR-02's exit code).

---

_Reviewed: 2026-11-17T22:55:28Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
