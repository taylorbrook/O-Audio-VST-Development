---
phase: 30-promoted-plugin-research
reviewed: 2026-11-19T00:00:00Z
depth: standard
files_reviewed: 4
files_reviewed_list:
  - .claude/scripts/check-research-corpus.sh
  - .claude/scripts/tests/test-phase30-promotions.sh
  - .claude/scripts/fixtures/research/promoted-resolves.md
  - .claude/scripts/fixtures/research/promoted-missing.md
findings:
  critical: 1
  warning: 6
  info: 8
  total: 15
  necessity: 1
status: issues_found
---

# Phase 30: Code Review Report

**Reviewed:** 2026-11-19
**Depth:** standard
**Files Reviewed:** 4
**Status:** issues_found

## Summary

Scope: the Phase 30 diff of `check-research-corpus.sh` (CHECK 14 `promoted_from` resolution, self-test cases S33/S34, the git-dir plumbing), all of the new `test-phase30-promotions.sh`, and the two CHECK 14 fixtures.

What I ran:
- `test-phase30-promotions.sh` in full mode. Everything passed, with 31 phase commits in `0c90353905f2..HEAD`.
- The corpus gate's `--self-test`. Its result is under "Self-test run" at the end.
- A rename probe in a scratch repo.
- An 8-gram overlap count between the paper and every tracked file in the `adaptive-grain-length/` improvement directory. It found 0 overlaps in every file, and no paper text was printed.

**The paper.** Neither script prints paper text. A5 prints only counts and doc line numbers. The planted negative control writes 12 paper words to a file under `mkdtemp()` (outside the repo) and deletes it right away. A UTF-8 decode error would show a byte offset, not text.

The commit path is the real exposure. The paper is untracked and **not ignored**: `git check-ignore` returns 1. The only guard is a manual, after-the-fact `git log` check (CR-01).

**Gate vacuity.** The pattern repeats across both scripts: the negative controls prove the *pure functions* can fail, but not the git-facing extraction that feeds them.
- A6 cannot see renames. A `git mv plugins/... research/...` commit passes A6 (WR-01, proven in a scratch repo).
- Every "resolves at PIN" control uses a path that is absent at *both* PIN and HEAD. So a resolver that ignored the sha would still pass every fixture, S33, S34 and the A2 NEGCTL (WR-02, WR-03).
- The A5 citation exemption skips any whole line that contains `dafx.de` (WR-05).

BSD/bash 3.2 portability is fine. `set -u` with an empty `"$@"` under `/bin/bash` 3.2.57 works, and the CHECK 14 shell uses only `sed -n`, `grep -v` and `echo -e` under bash. No GNU-only flags.

## Narrative Findings (AI reviewer)

## Critical Issues

### CR-01: The copyrighted DAFx paper is not gitignored, and the only guard runs after the commit

**File:** `.claude/scripts/tests/test-phase30-promotions.sh:489-490` (A5 never-committed); `.claude/scripts/tests/test-phase30-promotions.sh:52`
**Issue:**
- `plugins/O-GrainScatter/.planning/improvements/adaptive-grain-length/nielsen-dafx26.txt` shows as `??` in `git status`, and `git check-ignore -v` on it exits 1. It is not ignored.
- The project's own commit pattern stages whole plugin trees. A routine `git add plugins/O-GrainScatter` (an `/improve` session, or the temp-index commit flow in MEMORY) stages the paper.
- `origin` is public (since 2026-08-03).

The only protection is A5's `git log --all -- '*nielsen-dafx26.txt'`, and it has four gaps:
1. It detects the paper only *after* it is committed. It is not wired into CI or any hook (grep of `.github/`, `.claude/hooks`, `.claude/settings*.json` finds no caller), so nothing stops a push.
2. It does not look at the index, so a staged but uncommitted paper passes.
3. It matches the file name only, so a renamed copy (`paper.txt`, `nielsen.txt`) passes.
4. Its negative control (line 652) never runs the git query (see WR-06).

Publishing a copyrighted paper to a public repo is a legal exposure that cannot be undone once pushed. That is why this is classified Critical.
**Fix:** Prevent rather than detect. Add the path to `.gitignore`:
```gitignore
# DAFx26 paper text (copyrighted; local reference only, never commit)
plugins/O-GrainScatter/.planning/improvements/adaptive-grain-length/nielsen-dafx26.txt
```
Then make A5 assert the preventive state, with a NEGCTL for each check:
```python
ign = subprocess.run(["git", "check-ignore", "-q", PAPER]).returncode == 0
staged = git("ls-files", "--cached", "--", "*nielsen-dafx26.txt").stdout.strip()
case("A5 paper is gitignored and not in the index",
     ([] if ign else ["paper path is not gitignored"]) + (["paper is in the index"] if staged else []))
```

## Warnings

### WR-01: A6 commit-scope check cannot see renames, so `git mv plugins/... research/...` passes

**File:** `.claude/scripts/tests/test-phase30-promotions.sh:512`
**Issue:** `git show --name-only --format= <sha>` uses rename detection (`diff.renames` defaults to true). For a rename it prints only the **destination** path.

Reproduced in a scratch repo. After `git mv plugins/X/RESEARCH.md research/doc.md` committed as `docs(30-01): promote`:
- `--name-only` printed only `research/doc.md`.
- `--no-renames` printed both `plugins/X/RESEARCH.md` and `research/doc.md`.

So a commit that moves a primary out of `plugins/`, which is the obvious way to "promote" a doc, passes two checks:
- the banned-prefix check, because `plugins/` is never listed;
- the full-mode "one commit whose file list is exactly that doc" check, because the list is `[research/doc.md]`.

The current 31 phase commits are clean: I re-checked them with `--no-renames --name-status`. The gate itself cannot catch this class. Its A6 NEGCTLs (lines 654-659) feed synthetic lists to `a6()` and never exercise the extraction.
**Fix:**
```python
files = [f for f in git("show", "--name-only", "--no-renames", "--format=", sha).stdout.splitlines() if f]
```
Add a NEGCTL that runs the real extraction on a known historical rename commit, or on a temp repo built with `git init` under `tmpd`, and asserts the source path appears.

### WR-02: CHECK 14 controls cannot tell whether the sha is honoured

**File:** `.claude/scripts/check-research-corpus.sh:1818`, `.claude/scripts/fixtures/research/promoted-missing.md:11`, `.claude/scripts/check-research-corpus.sh:407-414` (S33/S34)
**Issue:** The negative fixture names `research/promoted-from-fixture-absent.md`. That path is absent at PIN *and* at HEAD: `git cat-file -e HEAD:research/promoted-from-fixture-absent.md` gives rc 128. The positive fixture names `research/README.md`, which exists at both. S33 copies the same negative fixture, and S34 stubs `rc = 0`.

Now suppose `resolve()` regressed to ignore the sha, for example `"HEAD:" + path`, or a work-tree `os.path.exists`:
- the positive fixture still resolves;
- the negative fixture still fails;
- S33 is still caught;
- S34 is still caught.

So the `@<sha>` half of the D-06 claim has no control. That half is the one that matters for promoted docs, because every one of them exists on disk at HEAD and is absent at the pin. For example, `research/spectral-diffusion-freeze.md` gives rc 128 at `0c90353905f2` and rc 0 at HEAD.
**Fix:** Add a third fixture whose path exists at HEAD and on disk but not at the named sha. The fixture must report:
```yaml
promoted_from: research/spectral-diffusion-freeze.md@0c90353905f2
```
Assert it in CHECK 14 the same way as `promoted-missing.md`. Alternatively, add self-test case S35 that mutates `sha + ":" + path` to `"HEAD:" + path` and must be caught. With the current fixtures it would **not** be caught, which proves the gap.

### WR-03: The A2 Sources-resolution negative control has the same sha blindness

**File:** `.claude/scripts/tests/test-phase30-promotions.sh:623-624`, `:179-183`
**Issue:** NEGCTL "A2 Sources row research/does-not-exist-at-pin.md" inserts a path that exists nowhere. If `resolves()` checked HEAD or the work tree instead of `PIN:path`, the control would still pass. "Every backticked path resolves at PIN" is the A2 claim (header line 15).

A1's resolve step has the same limit. A1 resolves the **constant** `primary` from `DOCS`, not the doc's value, and has no NEGCTL of its own. The two A1 NEGCTLs (lines 615-618) are caught only by the `promoted_from` string comparison.
**Fix:** Mutate with a path that exists at HEAD but not at PIN:
```python
("A2 Sources row present at HEAD but not at PIN", "A2",
 lambda t: t.replace("| Path | Role |\n|---|---|\n",
                     "| Path | Role |\n|---|---|\n| `research/spectral-diffusion-freeze.md` | research |\n", 1)),
```

### WR-04: Many sub-assertions have no negative control, though the header claims each class can fail

**File:** `.claude/scripts/tests/test-phase30-promotions.sh:29-30`, `:614-631`, `:660-668`
**Issue:** The NEGCTL list covers one or two predicates per class. These predicates can return `[]` forever and no control would notice:
- **A1:** `plugins` empty, `status`, `stages`, `agents`, `domain`, `type`, `last_verified`, `juce_version`. The stamp checks are also never exercised by POSCTL, which calls `a1(SYN, SYN_REQ, True)` with unstamped=True.
- **A2:** As Built Status-cell validity (lines 333-335), "As Built names an unlisted plugin" (lines 336-339), exactly one primary row (line 318), and the `All paths read at` line (line 320).
- **A3:** fewer than 4 rows, and an empty Source.
- **A7:** an empty Headers cell, and a Module version mismatch (lines 455-458).

Some of these are typo-prone set or string literals: `AB_STATUS`, the `"primary" in r[1]` match, and the `last_verified` falsy test. A wrong literal would silently pass every doc. The header ("one NEGCTL per mutation proves each assertion class can fail") is true only at class level.
**Fix:** Add one mutation per predicate. Each is a one-line `replace` on the base. Examples: `juce_version: "8.0.15"` → `"8.0.14"`; the first As Built Status cell → `done`; drop the `All paths read` line; delete Key-numbers rows down to 3; an A7 row with version `1.0.9`.

### WR-05: The A5 citation exemption skips any whole line that contains `dafx.de`

**File:** `.claude/scripts/tests/test-phase30-promotions.sh:407-408`
**Issue:** `overlap()` drops every line where `"dafx.de" in line`. In Markdown a paragraph is one physical line, so any paragraph that carries the URL hides an unbounded verbatim passage from the 8-gram check. PROM-01 line 54 is already exempt and is 33 words long. The planted NEGCTL (lines 671-688) adds its line at EOF without the URL, so it never tests the exemption boundary.

Related: the paper text has 8 running page headers and form feeds. Any copied run that spans a page break in the paper is split and missed (see IN-08).
**Fix:** Exempt the citation, not the line. Remove the matched citation span and keep the rest of the line's tokens:
```python
CITE_RE = re.compile(r"https?://\S*dafx\.de\S*")
...
for t in tokens(CITE_RE.sub(" ", line)):
```
If the author and title must be exempt, exempt only 8-grams that also occur in the paper's first ~60 tokens (title block). Add a NEGCTL that plants paper words on a line that also contains `dafx.de`.

### WR-06: The A5 never-committed negative control does not test the git query

**File:** `.claude/scripts/tests/test-phase30-promotions.sh:652`, `:489`
**Issue:** `negctl("A5 non-empty paper git log is reported", a5i(""), a5i("0123...\n"))` proves only that `a5i()` formats a non-empty string. The live query `git log --all --format=%H -- "*nielsen-dafx26.txt"` is never shown to match anything. A wrong pathspec form, or a future `:(literal)` default via `GIT_LITERAL_PATHSPECS`, would leave A5 permanently green. The same applies to the A6 controls (WR-01).
**Fix:** Run the identical query shape on the basename of a file known to be committed, and require non-empty output:
```python
ctl = git("log", "--all", "--format=%H", "--", "*test-phase30-promotions.sh").stdout
negctl("A5 git-log pathspec form matches a committed file", a5i(""), a5i(ctl))
```

## Info

### IN-01: The CHECK 14 summary line claims success after a failure

**File:** `.claude/scripts/check-research-corpus.sh:1859`
**Issue:** "each resolving; positive fixture resolves, negative fixture reported" is printed even when `fail_check` just fired. CHECK 13 (line 1771) follows the same convention, but the wording here is affirmative.
**Fix:** Print it only when `C14_RC -eq 0`, or rephrase it neutrally, for example "CHECK 14: N doc(s) carry promoted_from".

### IN-02: The CHECK 14 line parser and the test script's YAML parser disagree

**File:** `.claude/scripts/check-research-corpus.sh:1807-1808`
**Issue:**
- A quoted key (`"promoted_from": ...`) or `promoted_from :` is silently skipped, and `checked` drops with no assertion on it.
- A trailing YAML comment (`... # note`) is reported as malformed by CHECK 14, while `test-phase30-promotions.sh` (`yaml.safe_load`) accepts it.

**Fix:** Parse the frontmatter with `yaml.safe_load`, since PyYAML is already a gate dependency. Or assert that `checked` equals the count of docs whose frontmatter contains the substring `promoted_from`.

### IN-03: Fixtures and the corpus are tied to one short sha that a history rewrite would break

**File:** `.claude/scripts/fixtures/research/promoted-resolves.md:11`, `.claude/scripts/check-research-corpus.sh:1795`
**Issue:** The repo history was rewritten on 2026-10-29. Another rewrite turns CHECK 14 red for all 7 docs and the positive fixture. It fails closed, which is correct, but nothing tells the reader why. `value_re` also accepts 7-hex shas, which can become ambiguous as the repo grows: `cat-file` would fail with "ambiguous".
**Fix:** Note the rewrite dependency in the CHECK 14 header. Consider requiring at least 12 hex characters.

### IN-04: The `check_resolve` parameter is dead

**File:** `.claude/scripts/tests/test-phase30-promotions.sh:255`, `:277`
**Issue:** No caller ever passes `check_resolve=False`.
**Fix:** Remove the parameter.

### IN-05: The A7 consumer derivation is loose, and its positive control is circular

**File:** `.claude/scripts/tests/test-phase30-promotions.sh:186-187`, `:661-668`
**Issue:**
- The `git grep` matches any mention of the module, including comments.
- The pathspec `plugins/*/CMakeLists.txt` also matches nested files, because `*` crosses `/`. There are 10 nested `CMakeLists.txt` at PIN, such as `tests/render-harness/`. A match there would produce duplicate consumer names.
- POSCTL builds its table from `CONSUMERS`, so it cannot catch a bad derivation.

This is harmless at today's frozen PIN.
**Fix:** Use `-E 'ouaricon_add_module\([^)]*grain-engine'` with `':(glob)plugins/*/CMakeLists.txt'`, then de-duplicate.

### IN-06: The overall verdict prints `PASS` while the paper-dependent checks SKIP

**File:** `.claude/scripts/tests/test-phase30-promotions.sh:504`, `:690`, `:692`
**Issue:** On any machine without the local paper, which includes every fresh clone, A5 overlap and its NEGCTL are skipped and the last line still reads `PASS`.
**Fix:** Count skips and print, for example, `PASS (2 skipped: paper text not present)`.

### IN-07: The line-citation regex misses common citation forms

**File:** `.claude/scripts/tests/test-phase30-promotions.sh:133`
**Issue:** These forms all pass A2 undetected:
- `Foo.cpp#L120`
- `Foo.cpp:L120`
- `Foo.cpp line 120`
- `Foo.cpp (l. 120)`

**Fix:** Widen the regex, or list the covered forms under "WHAT IT DOES NOT CLAIM".

### IN-08: Cargo-culted pattern: `del ptext` / `del planted_line, words` scrub nothing

**File:** `.claude/scripts/tests/test-phase30-promotions.sh:496`, `:680`
**Category:** necessity
**Issue:** These `del` statements read as paper-text hygiene but give no protection:
- `paper_raw_tokens` (line 495) keeps every word of the paper alive for the rest of the run anyway.
- CPython's `del` does not zero memory.
- The process is short-lived.

The actual protection is that nothing prints these values, and that already holds. This rests on judgment, so it is Info.
**Fix:** Drop the `del` statements, or replace them with a comment that states the real invariant: paper-derived values are never passed to `print` or `case`.

---

## Self-test run

`bash .claude/scripts/check-research-corpus.sh --self-test` ran during this review. It took 267 s and exited 0: S0 passed, 34 of 34 mutations were caught, and S33 and S34 were both caught. That confirms CHECK 14 can go red for an unresolvable path, and when `cat-file` is stubbed to pass. It does **not** confirm that the sha is honoured: no fixture or mutation exercises that (WR-02).

_Reviewed: 2026-11-19_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
