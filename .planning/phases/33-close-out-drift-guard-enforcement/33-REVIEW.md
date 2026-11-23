---
phase: 33-close-out-drift-guard-enforcement
reviewed: 2026-11-23T19:11:13Z
depth: standard
files_reviewed: 20
files_reviewed_list:
  - .claude/hooks/research-lint-strict.py
  - .claude/hooks/validators/validate-research-frontmatter.py
  - .claude/resource-index.schema.json
  - .claude/scripts/check-research-corpus.sh
  - .claude/scripts/fixtures/research/invalid-multi.md
  - .claude/scripts/fixtures/research/promoted-sha-absent.md
  - .claude/scripts/fixtures/research/strict-fail.md
  - .claude/scripts/generate-coverage-audit.py
  - .claude/scripts/research-lint-rules.yaml
  - .claude/scripts/research-lint.py
  - .claude/scripts/research-touched-docs.py
  - .claude/scripts/tests/test-hub-structure.sh
  - .claude/scripts/tests/test-phase33-close-out-mutations.sh
  - .claude/scripts/tests/test-phase33-close-out.sh
  - .claude/scripts/tests/test-research-lint-fixture-commit.sh
  - .claude/scripts/verify-freshness.py
  - .claude/settings.json
  - .claude/skills/spike-findings-VST-development/references/vst3-note-expression-dorico.md
  - .claude/skills/spike-findings-VST-development/SKILL.md
  - troubleshooting/patterns/juce8-critical-patterns.md
findings:
  critical: 0
  warning: 6
  info: 8
  total: 14
  necessity: 1
status: issues_found
---

# Phase 33: Code Review Report

**Reviewed:** 2026-11-23T19:11:13Z
**Depth:** standard
**Files Reviewed:** 20
**Status:** issues_found

## Narrative Findings (AI reviewer)

## Summary

Reviewed the diff `762c74d4..HEAD` for the 20 listed files. That covers the strict lint mode, the PostToolUse strict hook, the touched-set helper, the coverage-audit generator, CHECKs 15 and 16 of the corpus gate, the rule-registry edits, the phase test and mutation scripts, and the doc and skill edits.

Read-only runs I did:
- `test-phase33-close-out.sh --controls-only`: PASS, 162 ok.
- `test-research-lint-fixture-commit.sh`: PASS.
- `research-lint.py --strict` on the whole corpus: exit 0, 0 strict failures.
- `generate-coverage-audit.py --check`: exit 0, 50/50 mapped.
- `research-touched-docs.py`: 130 of 130 docs touched.

I did not run the full `check-research-corpus.sh` or its `--self-test`. CHECKs 3 and 5 rewrite tracked files in the shared checkout.

Doc claims I verified against the tree, all correct:
- `JUCE-NE-PATCH` gives 2 hits, one per file.
- The headless override path exists.
- `apply-juce-patches.sh` reads `.github/juce-version.txt`.
- The 8.0.15 patch exists.
- `module.yaml` is at 1.1.2.
- The `host-dorico-note-expression` anchor exists.
- The relative links resolve.
- `research/spectral-diffusion-freeze.md` is absent at `0c90353905f2` and present at HEAD.
- Every mutation token used by S38 to S41 matches exactly once.

Main concerns:
1. The strict hook tells Claude to "fix" findings that are not strict, including freshness warns. That invites unverified restamping.
2. The new `home-path-absolute` privacy rule is easy to bypass.
3. The new negation guards miss "cannot".
4. The setlatency `enclosing.ok` regex only works when the whole declaration is on one line.
5. The phase test says it is read-only, but in full mode it runs the corpus gate, which writes tracked files.
6. The touched-set helper currently selects the whole corpus, so it narrows nothing.

## Warnings

### WR-01: The strict hook relays findings that are not strict, including freshness warns, and tells Claude to fix them

**File:** `.claude/hooks/research-lint-strict.py:66-75`
**Issue:** On exit 2 the hook drops only the `  rule ` summary lines. It forwards every finding line under "strict lint failed ... fix the finding(s) below". That includes `never-verified`, `juce-version-stale` and `age-stale` warns (all `strict: false`) and caveat-downgraded info lines.

Reproduced on a temp root. I used the strict-fail fixture with its `last_verified` line removed. The hook printed `warn never-verified ... stamp with verify-freshness.py` next to the one real `latency-override` error, all under "fix the finding(s) below".

`verify-freshness.py` says to stamp only files you actually verified. Prompting Claude to fix a freshness warn during an unrelated edit invites a blind restamp, which defeats the freshness signal. CHECK 15 already filters to strict rules (`check-research-corpus.sh:2034-2036`). The hook does not, so the two disagree on what a strict failure is.

The H class in `test-phase33-close-out.sh` only checks that `latency-override` is present. It never checks that freshness lines are absent, so this went unnoticed.

**Fix:** Print only the strict failures, using the same rule set CHECK 15 uses:
```python
rules = subprocess.run([sys.executable, str(lint), "--list-rules"], cwd=str(project_root),
                       capture_output=True, text=True).stdout.splitlines()
strict_ids = {c[0] for c in (l.split() for l in rules) if len(c) >= 6 and c[5] == "strict"}
finding = re.compile(r"^.+?:\d+: (error|warn) ([a-z0-9-]+) ")
keep = [l for l in out if (m := finding.match(l)) and m.group(2) in strict_ids]
keep += [l for l in out if l.startswith(("research-lint: ", "  Strict failures: "))]
```
Then add an H control that asserts `never-verified` is not on stderr.

### WR-02: `home-path-absolute` misses frontmatter, bare home dirs, and Windows and Linux homes

**File:** `.claude/scripts/research-lint-rules.yaml:863-869`
**Issue:** The rule exists because the repo is public and a home path discloses a user name (29-REVIEW IN-01). The pattern `(?<!\w)/Users/(?!Shared/)[\w.-]+/` requires a trailing slash. Pattern rules also never read frontmatter.

I probed it with a scratch doc under `--strict`. All of these passed with 0 findings:
- `/Users/alice` (no trailing slash; also `/Users/alice.` at the end of a sentence)
- `C:\Users\alice\AppData\...` (Windows builds are a supported path in this repo; see CLAUDE.md)
- `/home/alice/...`
- `summary: "Built from /Users/alice/Dev/..."` in frontmatter

The frontmatter case matters most. `summary` and `title` are copied into the tracked `.claude/resource-index.json`.

Separately, `/Users/runner/...` (the GitHub Actions macOS runner home, which names no person) is flagged as a strict error.

**Fix:**
```yaml
    patterns:
      - '(?<![\w/])/Users/(?!Shared\b|runner\b)[\w.-]+(?=/|\b)'
      - '(?i)\b[A-Z]:\\Users\\(?!Public\\)[\w.-]+'
      - '(?<![\w/])/home/(?!runner\b)[\w.-]+(?=/|\b)'
```
Also cover frontmatter: either have the validator reject these patterns in string fields, or give the rule a frontmatter scope. Add bad samples for the bare and Windows forms.

### WR-03: The negation guards miss "cannot", so a negated note still downgrades a strict defect to info

**File:** `.claude/scripts/research-lint-rules.yaml:592` (iir-default-ctor caveat), `.claude/scripts/research-lint-rules.yaml:722` (coeffs-make-rt caveat)
**Issue:** 33-15 added `(?!\b(?:not|never|no)\b|n't\b)` so a negated note no longer clears a hit (29-REVIEW WR-01). "cannot" is a single word: there is no word boundary before its `not`, and it has no `n't`. So it gets through. Probed against the registry patterns:
- `// this cannot run on the message thread`: the coeffs caveat matches, so the hit is downgraded.
- `// we cannot seed real second-order coefficients before prepare()`: the iir caveat matches, so the hit is downgraded.

A downgraded hit is info and never fails `--strict`. This reopens the exact WR-01 class for the most common English negation after "not". Negation placed after the phrase (for example `... before prepare() -- no, not yet`) also still matches.

**Fix:** Add `cannot` to both guards, and update the S31 and S32 `MUT_OLD` strings in `check-research-corpus.sh` in the same change, or those self-test cases report MUTATION NOT APPLIED:
```yaml
(?!\b(?:not|never|no|cannot)\b|n''t\b)
```
Add a `cannot` bad sample to each rule.

### WR-04: The setlatency `enclosing.ok` regex only matches a one-line declaration, causing false strict failures and one false clear

**File:** `.claude/scripts/research-lint-rules.yaml:453`
**Issue:** `ok: '^\s*(class|struct)\s+\w+[^:{;]*:[^{;]*\bAudioProcessor\b'` is tested only against the nearest `class`/`struct` line.

A processor whose base list wraps onto the next line (`class FooAudioProcessor final` followed by `    : public juce::AudioProcessor`) does not match `ok`. A correct `setLatencySamples (n)` inside its `prepareToPlay` then stays a strict warn, which fails the hook and CHECK 15. The good sample at lines 493-500 keeps `: public juce::AudioProcessor,` on the class line, so this case is untested.

In the other direction, an editor declared `: public juce::AudioProcessorEditor, private juce::AudioProcessor::Listener` matches `\bAudioProcessor\b` and is cleared (probed).

**Fix:** Have the enclosing check join the declaration lines up to the first `{` before testing `ok`, or match the base list across lines. Exclude `AudioProcessor::` with `\bAudioProcessor\b(?!::)`. Add a good sample with the wrapped base list and a bad sample with `AudioProcessor::Listener`.

### WR-05: The phase test says it is read-only, but full mode runs the corpus gate, which rewrites tracked files

**File:** `.claude/scripts/tests/test-phase33-close-out.sh:136` and `:1625`
**Issue:** The header says "Read-only on the tree". Full mode then runs `subprocess.run(["bash", S_CHECK], cwd=root, ...)` on the real tree.

`check-research-corpus.sh` says in its own NOTES (lines 168-171) that CHECKs 3 and 5 "rewrite the two tracked outputs .claude/resource-index.json and .claude/frontmatter-issues.txt when the corpus changed". This checkout is shared by concurrent sessions (CLAUDE.md). Running the phase test can therefore dirty a tracked file that another session's commit picks up. Class K of this same test bans `.claude/frontmatter-issues.txt` and restricts `resource-index.json` to being the sole file of a commit.

**Fix:** Snapshot `git status --porcelain -- .claude/resource-index.json .claude/frontmatter-issues.txt` before and after the gate run, and FAIL (or restore) if it changed. The alternative is to run the gate in a `build_tree`-style copy, as `--self-test` does. Either way, correct the header claim.

### WR-06: Phantom requirement: the touched-set baseline currently selects the whole corpus

**File:** `.claude/scripts/research-touched-docs.py:35`, `.claude/scripts/check-research-corpus.sh:2016-2040`
**Category:** necessity
**Issue:** The helper and CHECK 15's set logic exist to exempt docs left untouched since `8f348be1` from strict mode. That premise does not hold in this repo today:
- `research-touched-docs.py <repo> <gitdir>` prints 130 docs, and `research-lint.py --strict` lints 130 docs, so every doc on disk is touched.
- The whole corpus is strict-clean. `research-lint.py --strict` with no paths exits 0, and the S class in full mode asserts it (`test-phase33-close-out.sh:1084-1087`).

A doc only leaves the set if its bytes revert exactly to the 2026 baseline. So the blob diff, the `C15_N` guard, the `RESEARCH_CORPUS_LINT_ROOT` plumbing and their test controls add work without narrowing anything.

**Fix:** Have CHECK 15 run `research-lint.py --strict` on the whole corpus and drop the touched-set helper. If the grandfathering is kept on purpose for future docs, record that in the CHECK 15 comment and print the touched/total ratio, so it is visible that the set is not narrowing.

## Info

### IN-01: CHECK 15's failure listing uses `NR == FNR`, which swallows every line if `--list-rules` printed nothing

**File:** `.claude/scripts/check-research-corpus.sh:2034-2036`
**Issue:** `--list-rules` failures are hidden by `2>/dev/null ... || true`. If `c15.report-rules` is empty, `NR == FNR` holds for every line of `c15.out`, so every finding goes into `skip` and the strict-failure listing prints nothing.
**Fix:** Use `FILENAME == ARGV[1]` instead of `NR == FNR`, or fail the check when `c15.report-rules` is empty.

### IN-02: The staleness threshold is defined in two places

**File:** `.claude/scripts/verify-freshness.py:44`
**Issue:** `STALENESS_THRESHOLD_DAYS = 180` repeats the registry's `params.max_age_days: 180`. The 90-to-180 drift this phase fixed can come back.
**Fix:** Read `max_age_days` from the `age-stale` rule in `research-lint-rules.yaml`.

### IN-03: `memory-slug-missing` is now strict but depends on a machine-local directory

**File:** `.claude/scripts/research-lint-rules.yaml:960-964`
**Issue:** The memory dir lives under `~/.claude/projects/.../memory`.
- Curating memory (renaming or merging slugs, which this repo does often) turns CHECK 15 and the hook red with no doc edit.
- On a machine without the dir, the check is skipped silently ("Memory dir: absent").

The same tree can therefore pass strict on one machine and fail on another.
**Fix:** Record this in the CHECK 15 "DOES NOT CLAIM" block, or keep this rule out of strict mode.

### IN-04: The `promoted-sha-absent.md` fixture depends on a live corpus doc

**File:** `.claude/scripts/fixtures/research/promoted-sha-absent.md:12`
**Issue:** The fixture needs `research/spectral-diffusion-freeze.md` to stay on disk. If that doc is renamed or removed, CHECK 14 fails with "sha fixture resolved or its path is not on disk: the sha is not honoured", which does not point at the real cause.
**Fix:** Point at a fixture-owned file that is present at HEAD but absent at the sha, or make the message name both possible causes.

### IN-05: Nothing regenerates the coverage audit after a research-doc edit

**File:** `.claude/scripts/generate-coverage-audit.py`
**Issue:** The doc-plugins and domain-status fences list every doc. Adding a doc, or changing a doc's `status:`, `domain:` or `plugins:`, therefore turns CHECK 16 red until someone runs the generator by hand. `regenerate-manifest.py` keeps the resource index current but does not call this generator. Only the README, the gate and the test reference it.
**Fix:** Call `generate-coverage-audit.py` (write mode) from `regenerate-manifest.py` for in-root research writes. Write mode already leaves the file untouched when nothing but the date changed.

### IN-06: The fixture-commit proof treats "rule matched nothing" as "extraction broken"

**File:** `.claude/scripts/tests/test-research-lint-fixture-commit.sh:184-188`
**Issue:** The new "severity extraction read no finding" guard fails any category-1 rule that has zero hits at `8f348be1`, even if the lint and `git grep` both correctly report 0. All 8 current rules have hits, so nothing fails today. A future category-1 rule with no hits at the baseline would fail with a misleading message.
**Fix:** Apply the empty check only when `matched > 0`.

### IN-07: The spike reference hard-codes the module version

**File:** `.claude/skills/spike-findings-VST-development/references/vst3-note-expression-dorico.md:238`
**Issue:** "(version 1.1.2 in its `module.yaml`)" goes stale on the next module bump.
**Fix:** Drop the version, or say "see its `module.yaml`".

### IN-08: Hashing with `--no-filters` marks every doc touched on CRLF checkouts

**File:** `.claude/scripts/research-touched-docs.py:99`
**Issue:** On a Windows clone with `core.autocrlf=true` (a supported platform), the on-disk bytes use CRLF while the baseline blobs use LF. Every doc then hashes as touched. The effect is harmless today (see WR-06), but it contradicts the docstring's statement that "a doc whose bytes equal its baseline bytes is not touched".
**Fix:** Drop `--no-filters` so `hash-object` applies the same eol conversion `git add` would. Otherwise, record the platform limit in the docstring.

---

_Reviewed: 2026-11-23T19:11:13Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
