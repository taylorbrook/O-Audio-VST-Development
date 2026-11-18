---
phase: 27-corpus-contract-lint-baseline
reviewed: 2026-11-18T07:02:59Z
depth: standard
files_reviewed: 4
files_reviewed_list:
  - .claude/scripts/research-lint-rules.yaml
  - .claude/scripts/tests/test-research-lint-fixture-commit.sh
  - .claude/scripts/fixtures/research-lint-known-positives.txt
  - research/README.md
findings:
  critical: 0
  warning: 5
  info: 3
  total: 8
  necessity: 0
status: issues_found
---

# Phase 27: Code Review Report (incremental, gap plans 27-08 / 27-09)

**Reviewed:** 2026-11-18T07:02:59Z
**Depth:** standard
**Files Reviewed:** 4
**Status:** issues_found

## Summary

This is an incremental review of `git diff bf7eff6f..HEAD` on the four files changed by ea962a4c, fc621335 and 4165098d. The earlier findings are carried forward by id in `27-REVIEW-DISPOSITION.md`. New ids start at WR-05 and IN-07. WR-01 is re-reported under its original id because its rule-data half is unchanged in `research-lint-rules.yaml`.

**Runs (all read-only, temp output in the session scratchpad):**
- `research-lint.py --self-test`: 21 rules, 54 bad caught, 43 good clean, 5 caveat downgraded, 29 form samples.
- `--list-rules`: 21 ids. The severities match the README table row for row.
- `test-research-lint-fixture-commit.sh`: PASS. For `coeffs-make-rt`: `lint=22 grep=22 audit=8 negative=30`.
- HEAD corpus, `--only iir-default-ctor,coeffs-make-rt`: 41 findings, all `warn`, 0 `info`. The 30 legacy `juce::IIRCoefficients` lines are no longer reported.
- Negative controls, all of which go red as the header claims:
  - `RULES=<bf7eff6f registry>`: 5 audit rows FAIL "reported at info", and all 30 negative rows FAIL "reported".
  - `KNOWN` with no negative rows: FAIL "no negative row".
  - `KNOWN` with a `repo-path-missing` negative row: FAIL "names a rule the proof does not run".

**Status of the three fixes:**
- **CR-01 is fixed.** `(?<!Array)(?<!IIR)` exempts each legacy `juce::IIRCoefficients::make*` occurrence on its own. A line holding both the legacy call and `dsp::IIR::Coefficients<float>::make*` still reports the second one (bad sample 2). Every `dsp::IIR::Coefficients<…>::make*` in the corpus is still caught: 22 at 8f348be1, 22 at HEAD, with no spaced (`Coefficients <`) or split-line forms present. Residual: the exemption is wider than "legacy JUCE class" (WR-07).
- **CR-02 is fixed as specified.** `prepare`, `coefficients\s*=` and `ArrayCoefficients` are gone from the `iir-default-ctor` caveat, and `prepare` is gone from the `coeffs-make-rt` caveat. Step (g) now fails an audit row reported at `info`, and no audit row is at `info`.
  - The same class of defect remains in what is left. Both caveats are still text-proximity matches that can be satisfied by text describing the trap rather than its fix. I reproduced four inputs that downgrade a true defect to `info` (WR-05, WR-06). None exists in the corpus today, so these are warnings, not blockers.
- **WR-02 is fixed in substance.** The proof now asserts severity, has a negative / refuted row type that must stay unreported, guards against an empty or foreign negative set, and no longer calls (f) "independent".
  - Two residuals: the severity assertion fails open (WR-08), and the precision floor is empty for 6 of 8 rules even though the header says it "can never be vacuous" (IN-07).

**Portability:** `test-research-lint-fixture-commit.sh` runs clean on macOS (bash 3.2, BSD awk/sed/grep). There is no `timeout`, no GNU-only flag, and no `fail` inside a pipeline subshell. The script uses `set -u` without `-e`, with explicit rc checks, which is correct for a script that must keep running after a FAIL.

## Narrative Findings (AI reviewer)

## Warnings

### WR-01: `setlatency-outside-processor` enclosing `ok` is a substring match: `AudioProcessorEditor` scope downgrades a defect to `info` (re-reported, unchanged)

**File:** `.claude/scripts/research-lint-rules.yaml:410-412`
**Issue:** This is the earlier review's WR-01. The ledger defers it to Phase 33. The rule data in this file is unchanged: `ok: 'AudioProcessor'` still matches any class line containing that substring.

Re-verified at HEAD. This input is reported as `info setlatency-outside-processor … (caveat nearby)`:
```cpp
class MyEditor : public juce::AudioProcessorEditor
{
    void resized() override { setLatencySamples (64); }
};
```
An editor cannot report latency. The cross-fence and standalone-`prepareToPlay` parts of WR-01 live in `research-lint.py`, which is outside this scope.

**Fix:** At minimum, anchor the base class in the registry:
```yaml
    enclosing:
      pattern: '^\s*(class|struct)\s+\w+'
      ok: '\b(juce::)?AudioProcessor\b(?!\w)'
```
Add the editor input as a `bad` sample. The engine half stays deferred as recorded in the ledger.

### WR-05: `coeffs-make-rt` caveat still matches the trap's own context: an "audio thread" comment inside `processBlock` downgrades the defect to `info`

**File:** `.claude/scripts/research-lint-rules.yaml:560-562`, `research/README.md:230`
**Issue:** CR-02 removed `prepare`, but the remaining caveat `(?i)audio thread|allocat|message thread` still matches text that describes the trap, not its fix.
- **`audio thread`** is where the defect lives. A `// audio thread` comment in `processBlock` is ordinary JUCE prose.
- **`allocat`** matches "allocates", which is the rule's own diagnosis, and also "no allocation", which is a false claim the rule exists to catch.

Reproducer (temp root, `--only coeffs-make-rt`). It is reported as `info coeffs-make-rt … (caveat nearby)`, although it is the rule's first bad sample plus one comment line:
```cpp
void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&) override
{
    // audio thread: update the EQ every block
    *filter.coefficients = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (fs, f, q, g);
}
```
Phase 29 correctors will be editing exactly these blocks, and Phase 33 gates on error/warn. Adding an innocuous comment is enough to clear a true positive. Step (g) only checks the 8f348be1 audit rows, so it cannot see a downgrade that a later edit introduces.

**Fix:** Keep only evidence that the call is off the audio thread, and add the reproducer as a `bad` sample:
```yaml
    caveat:
      pattern: '(?i)(on|from|to)\s+the\s+message\s+thread|off\s+the\s+audio\s+thread'
      window: 10
```
Do not add `prepareToPlay` back: that is the CR-02 term that downgraded audit row `parametric-eq-filter-design.md:692`. Then update the README row ("reported at `info` when a note that the call runs off the audio thread … is within 10 lines"), and re-run the proof to confirm all 8 audit rows stay at `warn`.

### WR-06: `iir-default-ctor` caveat is a ±10-line text match, wider than the README says: a plain hub link, a contrary comment, or another filter's callout downgrades an unfixed filter

**File:** `.claude/scripts/research-lint-rules.yaml:505-513`, `research/README.md:229`
**Issue:** The comment (`:505-510`) and the README row say that only "a note that coefficients are seeded before prepare(" or "a D-07 Corrected callout linking the rule's hub anchor" downgrades a hit. The pattern `(?i)before\s+prepare\s*\(|rt-iir-default-ctor` does not enforce either condition:
- **Any line holding `rt-iir-default-ctor`** counts: a prose link, the hub's own `<a id="rt-iir-default-ctor"></a>`, or a line below the hit. Because of `(?i)`, a mis-cased `RT-IIR-DEFAULT-CTOR` also counts, although README `:252` says anchor ids compare case-sensitively.
- **Any "before prepare("** counts, including a sentence that says the opposite.
- **The downgrade is per window, not per declaration.** One callout clears every hit within 10 lines.

Reproduced on a temp root. All three are reported at `info`:
```markdown
Trap: see [rt-iir-default-ctor](juce8-realtime-safety-traps.md#rt-iir-default-ctor).

    juce::dsp::IIR::Filter<float> lowpass;          <- info (link only; wrong code kept)
```
```cpp
juce::dsp::IIR::Filter<float> lowpass;              // <- info
// BUG: assigning biquad coefficients before prepare() still changes the order
```
```markdown
> **Corrected 2026-11-17** — the high-pass is seeded … See [rt-iir-default-ctor](…#rt-iir-default-ctor).
    juce::dsp::IIR::Filter<float> highpass;   // fixed
    juce::dsp::IIR::Filter<float> lowpass;    // never seeded   <- info
```
The first case is the risky one. D-07 says "remove the wrong code". Here, adding a hub link without fixing anything turns the finding to `info`, so a Phase 29 doc can pass the Phase 33 error/warn gate untouched.

**Fix:** Make the caveat require the callout form and a seeding statement, case-sensitive for the anchor:
```yaml
    caveat:
      pattern: '^> \*\*Corrected \d{4}-\d{2}-\d{2}\*\* — .*\(\S*#rt-iir-default-ctor\)|(?i:seed\w*\s+(real\s+)?second-order\s+coefficients[^.]*before\s+prepare\s*\()'
      window: 10
```
Add the link-only and contrary-comment inputs as `bad` samples. The per-declaration case needs an engine change (one callout covering only the next fenced block, as suppressions do). If that change is not made, document it in the README row.

### WR-07: `(?<!IIR)` exempts any `…IIRCoefficients::make*`, not only JUCE's legacy class; a user alias of `dsp::IIR::Coefficients<float>` is silently unmatched

**File:** `.claude/scripts/research-lint-rules.yaml:559`
**Issue:** The exemption is justified only for `juce::IIRCoefficients`, a value type (`juce_IIRFilter.h:156`). The lookbehind is unqualified, so it also hides the allocating call behind an alias with that name. On a temp root, this input produces **no finding at all**, not even `info`:
```cpp
using IIRCoefficients = juce::dsp::IIR::Coefficients<float>;
void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&) override
{
    *filter.coefficients = *IIRCoefficients::makePeakFilter (fs, f, q, g);
}
```
All 30 legacy occurrences in the corpus (at 8f348be1 and at HEAD) are written `juce::IIRCoefficients::`, so the qualified exemption costs nothing. I checked `(?<!Array)(?<!juce::IIR)Coefficients(<[^>]*>)?::make\w+` with `git grep -P`: 22 hits at 8f348be1 and 22 at HEAD, identical to the current pattern. In Python `re` it rejects `juce::IIRCoefficients::make…` and accepts a bare `IIRCoefficients::make…`. A fixed-width lookbehind is valid in both engines, as the category-1 contract requires.
**Fix:**
```yaml
      - '(?<!Array)(?<!juce::IIR)Coefficients(<[^>]*>)?::make\w+'
```
Add the alias snippet as a `bad` sample. A bare legacy call under `using namespace juce;` then reports a false `warn`. That is the safe direction, and a suppression with a reason handles it.

### WR-08: Step (g)'s severity assertion fails open: only the literal `info` fails, so an empty or unknown severity passes as "error / warn"

**File:** `.claude/scripts/tests/test-research-lint-fixture-commit.sh:121-135,197-206`
**Issue:**
- `lint_sev` ranks an unknown severity highest (`rank.get(…, 3)`).
- (g) fails a row only when `[ "$sev" = "info" ]`.
- If `lint_sev` dies (for example a `KeyError` because the JSON finding key is renamed), `$T/sev.$rule` is empty and every `sev` is `""`. The script has no `set -e` and does not check `lint_sev`'s exit status.

In any of these cases every audit row passes, and the script prints `PASS rule <id>: all N audit rows reported at error / warn`. If the engine renames its downgraded level (`note`, `information`), the same happens. This is the Pitfall-5 failure mode the header warns about: the check reads green because it cannot fail.
**Fix:** Assert membership, and fail on an unreadable severity file:
```bash
  if ! lint_sev "$rule" > "$T/sev.$rule"; then fail "rule $rule: cannot read finding severities from lint JSON"; fi
  ...
      case "$sev" in
        warn|error) ;;
        info) g_info=$((g_info+1)); fail "known positive $status $rule $path:$line reported at info (a caveat cleared an audit-confirmed defect)";;
        *)    g_info=$((g_info+1)); fail "known positive $status $rule $path:$line has severity '$sev' (expected error / warn)";;
      esac
```
In `lint_sev`, rank an unknown severity below `info` (`rank.get(..., -1)`), so it can never shadow a known level.

## Info

### IN-07: The header says the precision floor "can never be vacuous", but 6 of 8 category-1 rules have no negative or refuted row

**File:** `.claude/scripts/tests/test-research-lint-fixture-commit.sh:25-30,145-155,226-228`
**Issue:**
- **The guard is global.** It only requires at least one negative row somewhere.
- **The current run shows the gap.** Its output has `negative=0` for `latency-override`, `setlatency-outside-processor`, `latency-int-cast`, `drywet-default-ctor`, `iir-default-ctor` and `oversampler-no-chunk`.
- **Those rules get no check.** They get no (g2) PASS line and no FAIL, so their precision is unchecked.

The ledger already plans to add WR-01's `prepareToPlay` rows once WR-01 is fixed. The header overstates what is proved today.
**Fix:** Say "the floor is non-empty overall; rules with `negative=0` have no precision check". Optionally, print a `NOTE rule <id>: no precision rows` line, so the gap shows in the output and not only in the counts.

### IN-08: Step (g) prints "all N audit rows reported at error / warn" even when some rows were not reported or their token check failed

**File:** `.claude/scripts/tests/test-research-lint-fixture-commit.sh:204-206`
**Issue:** The PASS condition is `audit >= 1 && g_info == 0`. A row that is missing from the lint, or whose token is not on its SHA line, raises `FAILED` but not `g_info`. The run then prints that FAIL and also a PASS line claiming every row was reported. The exit code is still correct, so this is misleading output, not a wrong verdict.
**Fix:** Use the same pattern as (g2): snapshot `gfail=$FAILED` before the loop, and print the PASS only when `[ "$FAILED" -eq "$gfail" ]`.

### IN-09: A refuted row whose rule is not a category-1 rule is silently never checked

**File:** `.claude/scripts/tests/test-research-lint-fixture-commit.sh:147-155,210`
**Issue:** The foreign-rule guard covers `negative` rows only. (g2) selects numeric-line `refuted` rows per category-1 rule, so a refuted row for any other rule id, or for a misspelled one, matches no loop iteration and is skipped without output. Today's single refuted row is `stock-synthesiser`, so nothing is lost yet.
**Fix:** Extend the guard's awk selector to `$1 == "negative" || ($1 == "refuted" && $4 ~ /^[0-9]+$/)` and keep the same "names a rule the proof does not run" FAIL.

---

_Reviewed: 2026-11-18T07:02:59Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
