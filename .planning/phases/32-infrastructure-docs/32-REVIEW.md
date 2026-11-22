---
phase: 32-infrastructure-docs
reviewed: 2026-11-22T06:46:04Z
depth: standard
files_reviewed: 2
files_reviewed_list:
  - .claude/scripts/tests/test-phase32-infra-docs.sh
  - .claude/scripts/tests/test-phase32-infra-docs-mutations.sh
findings:
  critical: 0
  warning: 5
  info: 8
  total: 13
  necessity: 0
status: issues_found
---

# Phase 32: Code Review Report

**Reviewed:** 2026-11-22T06:46:04Z
**Depth:** standard
**Files Reviewed:** 2
**Status:** issues_found

## Summary

I reviewed the Phase 32 gate (a bash wrapper around embedded Python) and its mutation sweep against the 32-02 plan intent: read-only on the tree, git run with GIT_* stripped, temp files only under mkdtemp, a targeted negative control per predicate, and the mutation sweep.

**Read-only and isolation hold.**
- Every git call runs with `clean_git_env()`: `git`, `resolves`, `commit_files`, `git_tmp`, and the `nenv` add at line 1652.
- Every file the gate writes is under `tmpd`.
- A full gate run left `git status --short` unchanged and passed all six real docs (`PASS (0 skipped)`).
- No write to the working tree or the git index was found. No finding is Critical.

**Define-before-use (the CENSUS_ATTRS class).** I ran an AST scan over the extracted Python. It walked every check function and the helpers they call, transitively from `a1`-`a9`, `a9_log`, `commit_files` and `census_gaps`. None uses a module-level name that is defined after the per-doc loop starts (gate line 883), so no second instance exists today. The structure that let the first bug through is still there, though: the controls and the sweep cannot reach the per-doc loop (WR-01).

**Vacuous or porous checks.** I probed suspected gaps with a scratch extraction of the gate's helper functions, outside the repo. Each WR finding below was confirmed this way. One of them, WR-02, is live in the real docs: five memory citations are written in a form the gate never sees.

## Warnings

### WR-01: The real-doc per-doc loop and the phase-invariant block cannot be reached by any control or by the sweep (the CENSUS_ATTRS bug class)

**File:** `.claude/scripts/tests/test-phase32-infra-docs.sh:883-934`, `.claude/scripts/tests/test-phase32-infra-docs-mutations.sh:69`
**Issue:**
- **Where the code runs.** The per-doc loop (lines 886-915) and the A9 phase-invariant block (918-934) run at module level, before the controls (937+). Every positive and negative control runs after all module-level definitions.
- **Missed define-before-use.** So a check function that uses a constant defined after line 883 passes every control and every mutant, then raises `NameError` only when a real doc is present. That is exactly how CENSUS_ATTRS escaped.
- **Missed wiring.** The sweep runs only `--controls-only` (line 69), so it never reaches the loop. These edits would all survive the sweep and every control:
  - deleting `case("A4 secrets " + file, a4(t))`
  - passing `True` instead of `partial_map` to `a3`
  - calling `a8(t, False)` instead of `a8(t, full)`
  - dropping `n_docs_on_disk` from `a9_log`

  The only check on that code is the real docs, and they pass. A wiring mistake therefore shows up as a vacuous PASS, not a FAIL.

**Fix:** Do both of these:
1. Move the "per-doc cases" and "phase invariants" blocks to just before `footer()`. That makes the CENSUS_ATTRS ordering hazard structurally impossible.
2. Factor the loop body into a function and give it a control that runs it on a faulted synthetic doc:
```python
def doc_cases(file, t, req, partial, full_mode, skip_len, unstamped):
    """Returns [(case_name, problems)] so controls can run it without printing."""
    out = [("A1 " + file, a1(t, req, unstamped))]
    p2, _ = a2(t, req, skip_len); out.append(("A2 shape " + file, p2))
    out.append(("A3 content " + file, a3(t, req, partial)))
    out.append(("A4 secrets " + file, a4(t)))
    out.append(("A5 externals " + file, a5(t, req, TODAY)))
    out.append(("A6 required citations " + file, a6(t, req)))
    if os.path.isdir(MEMDIR):
        out.append(("A7 memory " + file, a7(t, req)))
    out.append(("A8 links " + file, a8(t, full_mode)))
    return out
# control: every class name appears, and a per-class fault surfaces in its own case
for req in BY_REQ:
    names = [n.split(" research/")[0] for n, _ in doc_cases(BY_REQ[req][1], SYN[req], req, False, True, False, False)]
    posctl("per-doc wiring covers every class (%s)" % req, [] if len(names) == 8 - (not os.path.isdir(MEMDIR)) else names)
```
Then add Set B mutants for the wiring lines, such as `partial_map)` -> `True)` and `a8(t, full)` -> `a8(t, False)`.

### WR-02: A7 never sees inline memory citations; five live occurrences in the real docs are neither resolved nor copy-checked

**File:** `.claude/scripts/tests/test-phase32-infra-docs.sh:257`, `:798`
**Issue:**
- **The miss.** `MEM_CITE_RE` matches only `(memory: \`slug\`)`, with the opening parenthesis right before `memory:`. The docs also write `...(grep \`tok\`); memory: \`slug\`)`, and the gate does not match that form at all.
- **Live in the real docs.** Five such citations exist:
  - `research/preset-state-migration.md` lines 122, 132, 196 and 233 (one each)
  - `research/accessibility-webview-editors.md:102`
- **What happens to them.** They break the D6 citation form ("memory as (memory: `<slug>`)"). Even so, D-12 resolution never sees them, and neither does the PD-10 (b) no-copy check, which covers "every slug the doc cites".
- **Why it passes today.** All five slugs are also cited in the canonical form elsewhere in the same doc, so nothing is hidden right now. A new slug cited only inline would pass A7 unchecked.

Probe: `a7("Text (\`x.h\` (grep \`y\`); memory: \`pattern_invented_zz\`).", "INFRA-01")` returns `[]`.
**Fix:** Collect slugs from any `memory: \`...\`` form, and report the non-canonical form as its own problem:
```python
MEM_ANY_RE = re.compile(r"memory: \x60([A-Za-z0-9][A-Za-z0-9_-]*)\x60")
...
cited = sorted(set(MEM_ANY_RE.findall(text) + (map_slugs(text) if req == "INFRA-02" else [])))
for m in MEM_ANY_RE.finditer(text):
    if text[max(0, m.start() - 1):m.start()] != "(":
        p.append("memory citation not in the (memory: \x60<slug>\x60) form: " + m.group(1))
```
Add a NEGCTL that inserts `(\`PLUGINS.md\`; memory: \`pattern_invented_for_negctl\`)`. It should expect both `does not resolve` and `not in the (memory:` form. Then fix the five citations in the docs (Phase 33).

### WR-03: The A3 INFRA-06 census integer check passes rows that are missing cells

**File:** `.claude/scripts/tests/test-phase32-infra-docs.sh:686-692`
**Issue:**
- `for c in r[2:6]` checks only the cells that are present. A census row such as `| alt= | x |` has no number cells, so it passes the integer check.
- The attribute check (`a in " ".join(r[:2])`) also passes it.
- Probe: five 2-cell rows under `CENSUS_HEADER` produce no census problem at all.

**Fix:**
```python
for r in cen:
    if len(r) != 6:
        p.append("census row has %d cell(s): %r" % (len(r), r))
        continue
    for c in r[2:6]:
        ...
```
Add a NEGCTL `insert_row(t, CENSUS_HEADER, "| alt= | x |")` that expects `census row has 2 cell(s)`.

### WR-04: The table parsers assume a separator row and stop at the first blank line, so malformed Sources rows escape A2 and A5

**File:** `.claude/scripts/tests/test-phase32-infra-docs.sh:387-398` (`table`), `:580-593` (`tables`)
**Issue:**
- **Separator assumed.** Both parsers skip line `k+1` without checking it is a `|---|` separator. If a doc omits the separator, its first data row is silently dropped.
  - Probe: a Sources table with no separator whose first row is `` `no/such/path.txt` `` produces no `does not resolve` problem.
- **Blank line ends the table.** Rows after a blank line inside `## Sources` are ignored. That skips A2's role, resolution and fetch-date checks, and A5's external-row count, which uses the same `table()` through `src_rows`.
  - Probe: `| \`no/such/path.txt\` | script |` and `| junk | notes |` placed after a blank line produce no problem.

**Fix:** In `table`/`tables`, require `re.match(r"^\s*\|(\s*:?-{3,}:?\s*\|)+\s*$", lines[k+1])`. When the match fails, return a sentinel that the caller reports as a problem. In `a2`, also flag any `|`-led line in the Sources section that lies outside the parsed table span:
```python
stray = [l for l in src.split("\n") if l.strip().startswith("|")]
if rows is not None and len(stray) != len(rows) + 2:
    p.append("Sources holds %d table line(s) outside its | Path | Role | table" % (len(stray) - len(rows) - 2))
```
Add one NEGCTL for each case.

### WR-05: The PD-10 window controls take their length from `NGRAM`, so "8 fails / 7 passes" is enforced only by the message text

**File:** `.claude/scripts/tests/test-phase32-infra-docs.sh:1488-1489`, `:1502`; sweep `:133`
**Issue:**
- `W8 = mem_window(A7_PROSE_SLUG, NGRAM)` and `RW = mem_window(..., NGRAM)` take their length from the constant under test.
- Under the sweep's `NGRAM = 9` mutant, the controls paste 9 words and still get a match. The mutant dies only because the problem message prints `%d` = 9 and the expect strings hardcode `"shares 8 words"`.
- No control actually shows that an 8-word run fails when the threshold drifts upward. Changing the wording of the problem message (for example, dropping the count) would let an `NGRAM = 9` regression pass.

**Fix:** Pin the spec values in the controls rather than reading the constant:
```python
W8 = mem_window(A7_PROSE_SLUG, 8)
RW = mem_window(CENSUS_ROWS[0], 8)
...
_s7 = into_section(SYN["INFRA-01"], "Body", _paste(W8[:7]))
```
Then `NGRAM = 9` is killed on behaviour: the 8-word paste raises no problem.

## Info

### IN-01: `PHASE_SUBJ_RE` misses breaking-change and revert subjects, so they bypass the A9 scope ban

**File:** `.claude/scripts/tests/test-phase32-infra-docs.sh:263`
**Issue:**
- None of these subjects matches `^\w+\(32(-\d{2})?\):`:
  - `docs(32-03)!: x`
  - `Revert "docs(32-03): x"`
  - `docs(32-03-fix): x`
- A commit with one of these subjects that touches `plugins/` is not scanned.

**Fix:** Use `^(?:Revert ")?\w+\(32(?:-\d{2})?(?:-[\w-]+)?\)!?:` and add a NEGCTL for each form.

### IN-02: `commit_files` uses the user's global git config

**File:** `.claude/scripts/tests/test-phase32-infra-docs.sh:849`
**Issue:**
- `git show` here runs without `GIT_CONFIG_GLOBAL=/dev/null` (which `git_tmp` sets), so global settings change its output:
  - `diff.renames=false` would let the sweep's `--no-renames dropped` mutant survive on that machine.
  - `log.showSignature=true` would put gpg lines into the file list, which breaks `files == [d]` on signed commits.
- The mutant's kill therefore depends on how the machine is configured.

**Fix:** Pass `-c log.showSignature=false -c diff.renames=true` to `git show`. For `trepo`, run through `git_tmp`.

### IN-03: `LINECITE_RE` flags URL ports as line citations

**File:** `.claude/scripts/tests/test-phase32-infra-docs.sh:261`
**Issue:** `See https://example.org:443/spec` yields `line-number citation: //example.org:443`. A lane-B doc that cites a URL with a port would false-FAIL A2.
**Fix:** Add a lookbehind that excludes `//` hosts, or strip URLs (`BODY_URL_RE`) from the line before running `LINECITE_RE`.

### IN-04: A missing memory dir skips A7 silently and the gate still exits 0

**File:** `.claude/scripts/tests/test-phase32-infra-docs.sh:70-71`, `:268`, `:911-914`
**Issue:**
- `MEMDIR` is built from the logical `pwd` with only `/` replaced by `-`.
- A run through a symlinked path, or from a checkout whose path has other non-alphanumeric characters, points at a directory that does not exist.
- A7 then SKIPs across all docs, and the gate ends `PASS (n skipped)` with exit 0. The plan's acceptance checks look for `PASS (0 skipped)`, but anything that checks only the exit code accepts a run where A7 never ran.

**Fix:** Use `pwd -P` for `ROOT`, and make full mode exit 1 when MEMDIR is absent unless a `--allow-no-memory` flag is passed.

### IN-05: The temp-repo steps do not stop on failure and set no ceiling directory

**File:** `.claude/scripts/tests/test-phase32-infra-docs.sh:1558-1564`, `:1619-1624`, `:1652`
**Issue:**
- If `git init` fails in `trepo`, the later `git -C trepo add/commit/mv` calls (and the line-1652 `add`) still run.
- Git then searches upward for a repository.
- With the default macOS TMPDIR there is none, so there is no write today. It is defence in depth for the plan's "never write outside mkdtemp" rule.

**Fix:** Set `env["GIT_CEILING_DIRECTORIES"] = os.path.realpath(tmpd)` in `git_tmp` and `nenv`. Stop the step list at the first non-zero return code.

### IN-06: The `Foo.h:L120` citation form has no control

**File:** `.claude/scripts/tests/test-phase32-infra-docs.sh:259-261`
**Issue:**
- The comment lists `Foo.h:L120` as a covered form, but no NEGCTL inserts it.
- No Set B mutant removes the `L?`, so the `:L` branch is untested.

**Fix:** Add `("A2 Foo.h:L120 inserted", "INFRA-01", ..., "line-number citation: Foo.h:L120")` and a Set B pair `(':L?\d+\b', ':\d+\b')`.

### IN-07: Dead constants `NONREPO_ROLES` and `SIX_NAMES`

**File:** `.claude/scripts/tests/test-phase32-infra-docs.sh:238`, `:817`
**Issue:**
- Both names are defined and never read.
- `NONREPO_ROLES` duplicates the role literals hard-coded in `a2`'s `elif` chain (lines 515-521), so the two can drift apart.

**Fix:** Either remove both, or have `a2` check `role in NONREPO_ROLES` before branching.

### IN-08: Sweep quality nits

**File:** `.claude/scripts/tests/test-phase32-infra-docs-mutations.sh:64`, `:178`
**Issue:**
- `run()` takes a `label` parameter it never uses.
- The footer `FAILED: %d of %d mutant(s) survived or broke` also counts non-mutant failures, such as "set A too small" and "not applied", so the count can be misleading.
- A child killed on `TimeoutExpired` skips its `atexit`, leaving its mkdtemp decoy repo behind in TMPDIR. That is outside the tree.

**Fix:** Drop `label`. Count mutant failures and setup failures separately in the footer. Optionally, give each child its own `TMPDIR` under the sweep's `tmpd` so the sweep's rmtree also collects what a killed child leaves behind.

---

_Reviewed: 2026-11-22T06:46:04Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
