---
phase: 27-corpus-contract-lint-baseline
reviewed: 2026-11-18T05:07:28Z
depth: standard
files_reviewed: 17
files_reviewed_list:
  - .claude/scripts/research-lint.py
  - .claude/scripts/research-lint-rules.yaml
  - .claude/scripts/check-research-corpus.sh
  - .claude/scripts/research_frontmatter.py
  - .claude/scripts/generate-resource-index.py
  - .claude/scripts/verify-freshness.py
  - .claude/scripts/tests/test-research-lint-fixture-commit.sh
  - .claude/scripts/tests/test-verify-freshness.sh
  - research/README.md
  - .claude/scripts/fixtures/research/lint-suppression.md
  - .claude/scripts/fixtures/research/lint-suppression.expected
  - .claude/scripts/fixtures/research/cite-bad.md
  - .claude/scripts/fixtures/research/cite-clean.md
  - .claude/scripts/fixtures/research/stale-age.md
  - .claude/scripts/fixtures/research/stale-juce.md
  - .claude/scripts/fixtures/research/stale-never.md
  - .claude/scripts/fixtures/research-lint-known-positives.txt
findings:
  critical: 2
  warning: 4
  info: 6
  total: 12
  necessity: 1
status: issues_found
---

# Phase 27: Code Review Report

**Reviewed:** 2026-11-18T05:07:28Z
**Depth:** standard
**Files Reviewed:** 17
**Status:** issues_found

## Summary

Scope: `git diff 3f27934a..HEAD` on the 17 listed files. The lint engine is solid. Suppressions, fences, frontmatter skipping, the citation and staleness checks, the self-test, the exit codes and the CR-02 / CR-04 fixes all held up when I traced them and ran them.

- `research-lint.py --self-test`: 21 rules, 53 bad caught, 42 good clean.
- Corpus run: 309 findings, exit 0.
- `tests/test-research-lint-fixture-commit.sh`: PASS (run into a scratch TMPDIR, repo untouched).

The defects are in the **rule data**, and the fixture-commit proof is built so it cannot see them:

- `coeffs-make-rt` reports 30 of its 52 corpus findings on JUCE's legacy `juce::IIRCoefficients`, a value type that does not allocate (CR-01).
- The `iir-default-ctor` caveat downgrades audit-confirmed positives to `info`. Its "mitigation" patterns are the trap's own trigger (CR-02).
- The proof's "independent" count reuses each rule's own regexes, and it never checks severity. It cannot catch either problem (WR-02).

The Phase 33 baseline will capture all of these as ground truth. CHECK 12 is also tied to the live JUCE and umappp pins, so an unrelated pin bump turns the corpus gate red (WR-03).

I did not run `check-research-corpus.sh` itself, because its default mode regenerates `.claude/resource-index.json` in the shared checkout. Its CHECK 10–12 logic was reviewed by reading, and I re-ran the individual lint commands it issues.

## Narrative Findings (AI reviewer)

## Critical Issues

### CR-01: `coeffs-make-rt` flags legacy `juce::IIRCoefficients::make*`, which does not allocate — 30 of 52 corpus findings are false, and the message is wrong for them

**File:** `.claude/scripts/research-lint-rules.yaml:546`
**Issue:** The pattern `(?<!Array)Coefficients(<[^>]*>)?::make\w+` only excludes `ArrayCoefficients`. It also matches `juce::IIRCoefficients::makeLowPass(...)`, because the lookbehind sees `IIR`, not `Array`.

In the pinned JUCE (8.0.15), `IIRCoefficients` is a plain value class:
- `~/JUCE/modules/juce_audio_basics/utilities/juce_IIRFilter.h:48` declares `class JUCE_API IIRCoefficients`.
- `:72-92` declares `static IIRCoefficients makeLowPass(...) noexcept`, which returns by value.
- `:156` holds the storage as `float coefficients[5];`.

There is no heap allocation and no ref-count. Even so, every hit prints "IIR::Coefficients::make*() heap-allocates a ref-counted object".

On the current corpus, 30 of the 52 `coeffs-make-rt` findings are legacy `IIRCoefficients` lines. Examples: `research/tremolo-amplitude-modulation.md:686-689`, `research/bass-synthesis.md:637,640`, `research/consonant-noise-synthesis.md` (8 lines). None of them is an audit row (all 8 confirmed rows in `research-lint-known-positives.txt` are `juce::dsp::IIR::Coefficients<float>`).

This baseline feeds Phase 29+ fixes and Phase 33 strict mode. Docs whose code is correct would either be "fixed" into `ArrayCoefficients` or get suppressions with false reasons.

The fixture-commit proof passes anyway (`lint=52 grep=52 audit=8`), because its "independent" grep uses this same regex (see WR-02).
**Fix:** Exclude the legacy class. A second fixed-width lookbehind is valid in both Python `re` and PCRE (checked against both). Then add a good sample:
```yaml
    patterns:
      # ArrayCoefficients::make*() returns a std::array and legacy
      # juce::IIRCoefficients::make*() returns a value type (float[5]);
      # neither allocates
      - '(?<!Array)(?<!IIR)Coefficients(<[^>]*>)?::make\w+'
    samples:
      good:
        - |
          ```cpp
          lowFilter.setCoefficients (juce::IIRCoefficients::makeLowPass (sampleRate, 800.0));
          ```
```

### CR-02: The `iir-default-ctor` / `coeffs-make-rt` caveats downgrade audit-confirmed defects to `info`; the caveat matches the trap's own trigger

**File:** `.claude/scripts/research-lint-rules.yaml:505-507` (also `:547-549`)
**Issue:** The `iir-default-ctor` caveat is `prepare|coefficients\s*=|ArrayCoefficients` within ±10 lines.

- **`prepare`** matches `prepareToPlay` and `filter.prepare(spec)`. Nearly every class that declares a default-constructed `IIR::Filter` member has one of those within 10 lines.
- **`coefficients\s*=`** matches the in-place biquad assignment. The rule's own message calls that assignment the trap: "the first biquad assignment changes the order and reset() mallocs".
- **Order is not checked.** A ±10-line window cannot tell "seeded before prepare()" (the fix) from "assigned after" (the trap).

Verified on HEAD, against rows the audit marks `confirmed` in `fixtures/research-lint-known-positives.txt`:
- `research/delay-effects-comprehensive-guide.md:1098`: `juce::dsp::IIR::Filter<float> feedbackFilter;` (audit row 1098). Reported as `info … (caveat nearby)`, only because `void prepareToPlay(...) override {` sits on line 1105.
- `research/O-Contrabass-body-acoustics.md:448,450`: `std::array<juce::dsp::IIR::Filter<float>, kNumModes> modes;` and `IIR::Filter<float> dryHP;` (audit rows 447/449). Downgraded by `modes[i].coefficients =` on line 440, which is the trap firing.
- `research/microtonality-implementation-juce.md:611`: downgraded by `loopFilter.prepare(spec)` on line 620.
- `coeffs-make-rt` has the same `prepare` term. `research/parametric-eq-filter-design.md:693` (audit row 692, `confirmed`) is reported at `info`.

So 6 of 19 `iir-default-ctor` findings are `info`, including at least 3 audit-confirmed defects. Once Phase 33 gates on error/warn, these escape. The fixture-commit proof only checks that `path:line` is reported, never at what severity, so it stays green (`test-research-lint-fixture-commit.sh:144-153`).
**Fix:**
1. Drop the bare `prepare` and `coefficients\s*=` alternatives from the `iir-default-ctor` caveat. Keep only evidence of the fix, e.g. `ArrayCoefficients|second-order coefficients before prepare`.
2. Drop `prepare` from the `coeffs-make-rt` caveat as well.
3. Make step (g) of the proof assert severity:
```bash
# in (g), after the path:line check
sev=$(python3 -c 'import json,sys; d=json.load(open(sys.argv[1])); print(next((f["severity"] for f in d["findings"] if f["rule"]==sys.argv[2] and f["path"]==sys.argv[3] and f["line"]==int(sys.argv[4])), ""))' "$T/lint.json" "$rule" "$path" "$line")
[ "$sev" = "info" ] && fail "known positive $status $rule $path:$line downgraded to info (caveat cleared an audit-confirmed defect)"
```

## Warnings

### WR-01: `setlatency-outside-processor` enclosing scope matches `AudioProcessorEditor`, crosses fence boundaries, and reports correct `prepareToPlay()` snippets at `warn`

**File:** `.claude/scripts/research-lint.py:807-812`, `.claude/scripts/research-lint-rules.yaml:410-412`
**Issue:** There are three defects in the `enclosing` downgrade.

1. **`ok: 'AudioProcessor'` is a substring match.** It also matches `AudioProcessorEditor`, `AudioProcessorParameter` and `AudioProcessorValueTreeState`. Probe: `class MyEditor : public juce::AudioProcessorEditor { void resized() override { setLatencySamples (64); } };` is reported at `info (caveat nearby)`, but an editor cannot report latency.
2. **The upward search ignores fences.** `_caveated` scans back to `body_start` and never stops at a fence opener. `research/dynamics-processing-compression-limiting.md:1181` (fence opens at 1172) is downgraded by `class CompressorProcessor : public juce::AudioProcessor` on line 1098, inside an earlier fence that closed at 1114. The reverse also happens: a helper struct fence after a processor fence inherits the processor's scope.
3. **No class line means full severity.** The standard correct snippet `void prepareToPlay (...) override { …; setLatencySamples (n); }` has no class line in its fence. It is reported at `warn`: `research/fft-artifact-prevention.md:648,655`, `research/saf-juce-integration-guide.md:1049`, `research/dsp-click-prevention-debugging.md:382`, `research/O-Contrabass-bass-waveguide-stability.md:477` (pseudo-`prepareToPlay`). That is 5 of the 9 `warn` findings. The real positives (`dynamics…:623,820`, `freeze…:863`) are helper `prepare()` methods.

**Fix:** Bound the search to the hit's own fence (or paragraph), anchor `ok` on the base class, and treat a `prepareToPlay` definition as processor scope:
```python
# research-lint.py _caveated, enclosing branch
start = max((o for o in doc.fence_close if o <= lineno <= doc.fence_close[o]), default=doc.body_start)
for n in range(lineno, start - 1, -1):
    ...
```
```yaml
    enclosing:
      pattern: '^\s*(class|struct)\s+\w+|\bprepareToPlay\s*\('
      ok: '(juce::)?AudioProcessor\b|\bprepareToPlay\s*\('
```
Add bad / caveat samples for the editor, cross-fence and standalone-`prepareToPlay` cases.

### WR-02: The fixture-commit proof's "independent" count reuses the rule's own regexes and ignores severity, so it cannot detect a wrong rule

**File:** `.claude/scripts/tests/test-research-lint-fixture-commit.sh:9-15,116,141-156`
**Issue:**
- **Step (f) is not independent.** It runs `git grep -P -f "$T/meta/$rule.pats"` with exactly the patterns the lint compiles. It proves the engine iterates lines the same way grep does. It says nothing about whether a pattern over-matches (CR-01: `lint=52 grep=52`, 30 false) or whether a caveat clears a true positive (CR-02).
- **Step (g) only checks presence.** It checks that each audit row appears among the findings, never its severity. `reported >= audit` puts no upper bound on false positives.
- **The header overclaims.** It says "a zero from the lint is only trustworthy because this test pinned the rules". With this design, a rule that matches everything also passes.

**Fix:**
- Assert severity in (g) (see CR-02).
- Add a `refuted`/negative row type that must *not* be reported. Seed it with the legacy `IIRCoefficients` lines and the standalone `prepareToPlay` lines from WR-01.
- Drop "independent" from the (f) wording, or derive the comparison from a hand-written token list, not from `patterns:`.

### WR-03: CHECK 12 fixtures are coupled to the live JUCE and umappp pins; a pin bump turns the corpus gate red

**File:** `.claude/scripts/check-research-corpus.sh` (CHECK 12 `lint_fixture` block); fixtures `cite-clean.md:12,30`, `cite-bad.md:12`, `stale-age.md:12`, `stale-never.md:11`, `lint-suppression.md:12`
**Issue:** Every lint fixture hardcodes `juce_version: "8.0.15"`, and `cite-clean.md:30` hardcodes `umappp 3.3.2`. But `lint_fixture` runs the lint with the default `--root`, so `juce-version-stale` and `dep-version-mismatch` compare against the live `.github/juce-version.txt` and `plugins/O-TextureForge/CMakeLists.txt`.

Verified with a temp root whose pin is `8.0.16`: `cite-clean.md` then gives `:12 warn juce-version-stale`, and `stale-age.md` gives two findings instead of one. The same happens to `cite-bad`, `stale-never` and `lint-suppression.expected`. A JUCE security bump (8.0.16 / 8.0.17 is a pending decision), or a umappp bump in a plugin session, fails six CHECK 12 assertions that have nothing to do with the change. `Pins unresolved: 0` similarly makes the research gate depend on two plugin CMakeLists keeping `FetchContent_Declare`.
**Fix:** Run the fixtures against a frozen root rather than the repo:
```bash
FXROOT="$WORK/fxroot"
mkdir -p "$FXROOT/research" "$FXROOT/.github" "$FXROOT/plugins/O-TextureForge" "$FXROOT/plugins/O-Texture"
echo 8.0.15 > "$FXROOT/.github/juce-version.txt"
printf 'FetchContent_Declare(\n  umappp\n  GIT_TAG v3.3.2\n)\nFetchContent_Declare(\n  nanoflann\n  GIT_TAG v1.10.1\n)\n' > "$FXROOT/plugins/O-TextureForge/CMakeLists.txt"
printf 'FetchContent_Declare(\n  anira\n  GIT_TAG v2.1.0\n)\n' > "$FXROOT/plugins/O-Texture/CMakeLists.txt"
mkdir -p "$FXROOT/.claude/scripts" && cp "$REPO_ROOT/.claude/scripts/research_frontmatter.py" "$FXROOT/.claude/scripts/"  # cite-clean's repo-path target
# lint_fixture: python3 "$LINT" --root "$FXROOT" --today "$LINT_TODAY" ...
```
Keep the live-pin check in the corpus run only (`JUCE pin:` / `Pins unresolved:` lines), where drift belongs.

### WR-04: Impossible-state guards — `lint_doc(ctx=None)`, `run_pattern(ctx=None)`, `read_juce_pin(None)`

**File:** `.claude/scripts/research-lint.py:631-635,816,1173-1175`
**Category:** necessity
**Issue:** The guarded states never occur:
- Every caller of `lint_doc` passes a context: `:1309` and `:1322` pass `base.for_sample(...)`, and `:1400` passes `ctx`. So the `ctx = ctx or LintContext()` fallback never runs.
- `run_pattern` takes `ctx` but never reads it, and `lint_doc:1181` calls it without one.
- `read_juce_pin`'s only caller (`:1456`) passes `Path(args.root)`, so `if root is None: return None` never fires.
- The script name contains a hyphen, so it cannot be imported as a module by another caller.

The fallback also hides real breakage: a future caller that forgets `ctx` gets an empty context (no pins, no today, no pin), and staleness and citation checks silently go quiet.
**Fix:** Make `ctx` a required positional parameter of `lint_doc`, drop the unused `run_pattern` parameter, and remove the `root is None` branch.

## Info

### IN-01: `dep-version-mismatch` charges an ORT version to anira

**File:** `research/framework-updates-2026-07.md:57` (rule logic `research-lint.py:980-997`)
**Issue:** "…the *coupled* number for the latest ANIRA tag is **1.26.0**" is reported as `anira 1.26.0 differs from the pin 2.1.0`. The nearest name before the literal is ANIRA, but the number is ORT's (the same coupling the rule's own good sample at `research-lint-rules.yaml:835-838` covers). This is a heuristic limit, and it lands in the baseline.
**Fix:** Add this line as a good sample and either suppress it with a reason, or skip a literal whose window names an unpinned name together with "coupled" / "dylib".

### IN-02: Banner-shaped lines anywhere in the body are exempt from every pattern rule

**File:** `.claude/scripts/research-lint.py:876-884`
**Issue:** `classify_forms` excludes any line matching `forms.banner` outside fences, not just the line under the H1. A mid-doc `> **Status: Stale** — int getLatencySamples() const override …` matches no pattern rule. `banner-mismatch` doesn't see it either, because it only inspects the post-H1 candidate. D-07 justifies the exemption for the real banner only.
**Fix:** Exclude the banner only at the `check_banner` candidate line (first non-blank after the H1). Keep the callout exemption as is.

### IN-03: `--only ""` silently runs every rule

**File:** `.claude/scripts/research-lint.py:1446`
**Issue:** `if args.only:` is false for an empty string, so `--only ""` (for example, from an unset shell variable) lints with all rules instead of failing with exit 1. `--only ,` does fail.
**Fix:** `if args.only is not None:`.

### IN-04: A future-dated `last_verified` is never reported

**File:** `.claude/scripts/research-lint.py:1063-1066`
**Issue:** `days` is negative for a typo like `last_verified: 2062-11-17`. `days <= limit` then returns no finding, and `never-verified` accepts any parseable date, so the doc reads as fresh indefinitely.
**Fix:** Report `days < 0` (in `age-stale` with its own message, or in `never-verified` as "last_verified in the future").

### IN-05: Two staleness thresholds: `verify-freshness.py --check` uses 90 days, the lint and README use 180

**File:** `.claude/scripts/verify-freshness.py:44`, `.claude/scripts/research-lint-rules.yaml:918`, `research/README.md:155`
**Issue:** `verify-freshness.py --check` exits 1 for docs 91–180 days old. The contract README and `age-stale` call those fresh. Two tools in the same workflow disagree about what is stale.
**Fix:** Set `STALENESS_THRESHOLD_DAYS = 180`, or have `--check` defer to the lint's registry value.

### IN-06: CHECK 11 compares only anchor ids, not each anchor's hub file

**File:** `.claude/scripts/check-research-corpus.sh` (CHECK 11: `sed -E -n 's/^\| \`((rt|lic|host)-[^\`]*)\`.*/\1/p'` and `awk '{print $1}' lint-anchors.out`)
**Issue:** `--list-anchors` prints `<anchor> <hub file>`, but awk keeps only `$1`, and the README sed drops the Hub file column. A README row mapping `rt-iir-default-ctor` to `host-format-quirks.md` passes CHECK 11.
**Fix:** Extract `anchor basename(hub)` pairs from both sides (`awk '{n=split($2,a,"/"); print $1, a[n]}'`) and diff the pairs.

---

_Reviewed: 2026-11-18T05:07:28Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
