---
phase: 31-dsp-technique-gap-docs
reviewed: 2026-11-21T14:24:27Z
depth: standard
files_reviewed: 12
files_reviewed_list:
  - .claude/scripts/tests/test-phase31-gap-docs.sh
  - research/linkwitz-riley-multiband-crossovers.md
  - research/sidechain-routing-and-detector-filtering.md
  - research/mid-side-processing.md
  - research/metering-ballistics-true-peak.md
  - research/analog-eq-modelling.md
  - research/virtual-analog-oscillators-polyblep.md
  - research/subtractive-filters-zdf-svf.md
  - research/additive-synthesis-partial-bank.md
  - research/karplus-strong-simple-physical-models.md
  - research/sampler-beatmaker-design.md
  - research/voice-allocation-rt-safe-stealing.md
findings:
  critical: 1
  warning: 6
  info: 6
  total: 13
  necessity: 1
status: issues_found
---

# Phase 31: Code Review Report

**Reviewed:** 2026-11-21T14:24:27Z
**Depth:** standard
**Files Reviewed:** 12
**Status:** issues_found

## Narrative Findings (AI reviewer)

## Summary

Scope: the Phase 31 gate script and the eleven as-built DSP technique docs, checked against the pinned source at `a938612e01d3`.

**What was checked mechanically:**
- The gate exits 0 on the current tree. It prints 126 PASS lines and 0 SKIP.
- Every `grep` anchor in all eleven docs (several hundred) was resolved against the file the doc cites at PIN, or against a Sources path. None missed.
- Every `Excerpt at` code block (28) matches its pinned source line for line, ignoring whitespace.
- Every intra-repo link, `#anchor`, cited section heading, memory slug and JUCE 8.0.15 path resolves.

**Derived numbers recomputed independently:**
- the LR4 group delay;
- the key-filter pole radius 1.32 at 18 kHz / 32 kHz;
- the decorrelator fold-down notch edges and the −0.38 dB noise loss;
- the ballistics-filter 47.7 ms / 187 ms;
- every per-frame lerp time constant;
- tanh THD 1.96 / 0.52 / 0.13 %;
- bell cramping +0.40 / +0.53 / +1.20 dB;
- shelf pole radii 1.50–2.05;
- the triangle BLAMP alias figures at C7 (−37.9 / −49.3 / −42.0 dB, all matching);
- the SVF damping map and curve offsets;
- the Karplus–Strong T60 and 866/N-cent bounds;
- the float-playhead and grain-increment resolution.

All matched to the stated precision. The docs are unusually well anchored.

**What failed:**
- **Gate script (most serious).** Its temp-repo `git` calls inherit the caller's `GIT_DIR` / `GIT_INDEX_FILE`. Both were reproduced: under either variable the script commits into, or stages into, a foreign repository. This breaks its "read-only on the tree" guarantee.
- **Controls.** The header says each predicate has a negative control. Mutation testing shows at least nine predicates can be deleted and the suite still prints PASS.
- **Docs.** Defects are few:
  - one misstated maximum (additive tilt);
  - one wrong sibling-link target, added by commit 100a094d;
  - one cross-doc contradiction on the polyphony cap;
  - one external citation kept out of Sources, which slips past the cap of three external sources;
  - minor wording and naming items.

Necessity was assessed with `necessity-review.md`; one Info necessity finding.

## Critical Issues

### CR-01: Temp-repo git calls inherit GIT_DIR / GIT_INDEX_FILE and write into the caller's repository or index

**File:** `.claude/scripts/tests/test-phase31-gap-docs.sh:1042-1058`
**Issue:**
- **Cause.** `git_tmp` builds `env = dict(os.environ, GIT_CONFIG_NOSYSTEM=..., GIT_CONFIG_GLOBAL=...)`. That copies every inherited `GIT_*` variable. `git -C <trepo>` does not override `GIT_DIR`, `GIT_INDEX_FILE` or `GIT_WORK_TREE`.
- **Reproduced with `GIT_DIR`.** With `GIT_DIR` pointing at a scratch repo, the rename block ran `init`, `add`, `commit`, `mv` and `commit` against that repo. It landed two commits, `docs(31-01): seed` and `docs(31-02): x`, and `research/a.md` entered that repo's HEAD tree.
- **Reproduced with `GIT_INDEX_FILE`.** With `GIT_INDEX_FILE` pointing at a scratch index, the script wrote a `research/a.md` stage entry into that index. The entry references a blob that does not exist in that repo, and the control itself FAILed (`invalid object`).
- **Why it matters here.** Both variables are set inside git hooks (`pre-commit` exports `GIT_INDEX_FILE`). The project's shared-checkout workflow also commits through a temporary `GIT_INDEX_FILE`. Run in either context, the gate corrupts the staged index, or commits phase-scoped junk onto `main`. A7 would then pick those commits up as phase commits.

The script's header promises "Read-only on the tree"; that does not hold.
**Fix:**
```python
def git_tmp(repo, *a):
    env = {k: v for k, v in os.environ.items() if not k.startswith("GIT_")}
    env.update(GIT_CONFIG_NOSYSTEM="1", GIT_CONFIG_GLOBAL=os.devnull)
    return subprocess.run(["git", "-C", repo, ...] + list(a), capture_output=True, text=True, env=env)
```
Also assert after the block that `git rev-parse --git-dir` inside `trepo` resolves under `tmpd`. Fail closed if it does not.

## Warnings

### WR-01: Negative controls are vacuous or missing for at least nine predicates; the "one NEGCTL per predicate" claim is false

**File:** `.claude/scripts/tests/test-phase31-gap-docs.sh:37-41, 78-86, 945-985, 1028-1038`
**Issue:** `negctl` passes when the mutated text produces any new problem, not the targeted one. Some predicates have no control at all.

I deleted each predicate below in a scratch copy and ran the full suite. Every run ended `PASS (0 skipped)`:
1. **Length check, 150–600 lines.** The "truncated to 100 lines" control also drops As Built, so the heading-sequence check and the missing As Built check fire instead.
2. **A4 `plugins/` path check.** The control text `plugins/O-Comp/...` also contains the plugin name `O-Comp`, so the plugin-name check fires instead.
3. **Sources external row without a fetch date or `[UNVERIFIED]`.** No control.
4. **Sources JUCE row without a backticked `modules/juce_` path.** No control.
5. **As Built Subject that starts with neither a plugin name nor `modules/`.** No control.
6. **Shipped cell must say "published" when the manifest says yes.** Only the opposite direction is controlled.
7. **A3 "the word external" in a Key numbers Source cell.** The only control uses a URL.
8. **A7 bans on `.claude/compaction-snapshot.md`, `.planning/state.json`, `nielsen-dafx26.txt` and `gate-report.json`.** No control.
9. **The `(l. 120)` line-citation form.** No control, and neither the `Foo.h, line 120` form nor the 600-line upper bound has one.

**Fix:**
- Make `negctl` take an expected-substring argument and pass only when a new problem contains it, for example `negctl(name, base, mut, expect="length ")`.
- Add one control for each uncovered predicate.
- Use a truncation that keeps every section, such as deleting filler lines from Pitfalls only.
- Use a `plugins/` path with no PLUGINS.md name in it, such as `plugins/X/y.h`.

### WR-02: Additive doc misstates the maximum spectral tilt

**File:** `research/additive-synthesis-partial-bank.md:78`
**Issue:** The doc defines r = 0.35 × (decay amount + velocity × velocity-to-decay amount), then says "at full tilt the sixteenth harmonic sits 45.6 dB under its untilted level."
- At PIN both `spectralDecay` and `velToDecay` are 0..1 (`PluginProcessor.cpp`, `unitRange()`).
- `effectiveDecayRate()` clamps only below, with `jmax(0, r)`, so r reaches 0.70 at velocity 127.
- That gives exp(−0.70 × 15) = −91.2 dB. The 45.6 dB figure is r = 0.35, the Spectral Decay knob alone.
- The doc copies the code comment's figure without its condition.

**Fix:** Write: "with Spectral Decay at 100 % and Velocity → Decay at 0, the sixteenth harmonic sits 45.6 dB under its untilted level; both at maximum and full velocity, 91.2 dB."

### WR-03: Sibling link sends "the port's 2 ms raised cosine" to the additive doc, which does not describe it

**File:** `research/voice-allocation-rt-safe-stealing.md:210`
**Issue:**
- `[the port's 2 ms raised cosine](additive-synthesis-partial-bank.md)` was added by commit 100a094d, "sibling links".
- The additive doc never mentions the `WtSynthesiser` port or a 2 ms steal tail. Its only raised cosines are the Nyquist taper and the bell attack.
- The tail is documented in this same doc (Algorithm, "WtSynthesiser: the allocation-free port").
- Related: line 268 links the same-pitch steal pitfall to the Karplus–Strong doc. That doc cites the memory slug once in passing and has no retarget-branch content, so the link is weak but not wrong.

**Fix:** Drop the link, or point it at the in-doc section. If a sibling link is wanted there, use a doc that actually covers the steal tail.

### WR-04: Sampler doc describes the voice cap as working; the voice-allocation doc records that it does not hold

**File:** `research/sampler-beatmaker-design.md:191, 283-285` (and `research/voice-allocation-rt-safe-stealing.md:197, 272, 296`)
**Issue:**
- **What the sampler doc says.** The multi-sample processor "at the cap, hard-stops the victim chosen by the stock policy (same pitch first, then the oldest released, protecting the lowest and highest held notes)".
- **What the voice-allocation doc says.** For the same plugin (O-MicrotonalSampler), the stock search counts idle voices. An idle voice becomes "low" and is protected. A cap of 14 or less does not hold, and at 15 the real lowest held note is stolen.
- **The sampler doc's As Built table.** None of its three O-MicrotonalSampler rows lists this as an open item.
- **The voice-allocation link.** Line 197 links "Two instruments add 16 voices and expose a lower polyphony cap" to the sampler doc. That doc covers only one of the two instruments (O-Bassoon is absent) and contradicts the linked claim.

**Fix:**
- In the sampler doc, qualify the sentence: "at the default cap of 16 the stock victim is used; below 15 the search returns an idle voice and the cap does not hold, see voice-allocation".
- Add the open item to the O-MicrotonalSampler loading/mapping row.
- Re-word the voice-allocation link so it does not imply the sampler doc covers both instruments.

### WR-05: Analog-EQ doc cites a fourth external source outside Sources, bypassing the three-external cap (PD-10)

**File:** `research/analog-eq-modelling.md:164`
**Issue:**
- The transformer alternative cites Paiva, Pakarinen, Välimäki and Tikander (https://doi.org/10.1155/2011/347645) inline.
- The Sources table already holds three external rows, the PD-10 maximum (W3C cookbook, Vicanek, Yeh and Smith), and does not list this one.
- It is the only body URL in the eleven docs that is missing from Sources.
- The gate cannot see this. A5 counts only external rows in Sources, and the per-line check needs only a fetch date.

**Fix:** Replace one existing external row with Paiva et al., or drop the citation and state the transformer behaviour as background without a URL. In the script, also count distinct non-fence body URLs that are absent from Sources, and fail when any exists.

### WR-06: A7 commit-scope check passes vacuously when `git log` fails in `--doc` mode

**File:** `.claude/scripts/tests/test-phase31-gap-docs.sh:622-629`
**Issue:**
- The `git log PIN..HEAD` return code is never checked.
- If the log fails (shallow clone, PIN unreachable, or an object-store error), `commits` is `[]`.
- In `--doc` mode, `on_disk` is empty, so `A7 commit scope` prints PASS having inspected nothing.
- The INFO line "0 phase commit(s)" is the only hint.

**Fix:**
```python
r = git("log", "--format=%H%x09%s", PIN + "..HEAD")
if r.returncode != 0:
    case("A7 git log " + PIN + "..HEAD", [r.stderr.strip()[:300]])
```
Also treat zero phase commits as a FAIL once any of the eleven docs exists on disk.

## Info

### IN-01: Additive doc simplifies the stock steal order to "stops the oldest voice"

**File:** `research/additive-synthesis-partial-bank.md:144`
**Issue:** "When all voices are busy, the stock JUCE synthesiser class stops the oldest voice". The sibling voice-allocation doc, lines 154-160, gives the real five-rule order: same pitch first, then released, and so on, with low and top protected.
**Fix:** "stops the voice its steal search picks (see voice-allocation-rt-safe-stealing)".

### IN-02: Sampler doc links the anti-alias one-pole to the SVF doc, which describes a different filter for that plugin

**File:** `research/sampler-beatmaker-design.md:161`
**Issue:** `[first-order one-pole](subtractive-filters-zdf-svf.md)` points the reader to a doc whose O-simpleSampler row (line 211) describes the stock JUCE TPT state-variable low-pass, not the rate-dependent first-order anti-alias filter. The SVF doc's one-pole is the subtractive voice's 6 dB stage.
**Fix:** Drop the link, or say "(the voice low-pass is a separate state-variable filter, see subtractive-filters-zdf-svf)".

### IN-03: Karplus–Strong modal clamp onset names Bb6 where the first clamped note is B6

**File:** `research/karplus-strong-simple-physical-models.md:152, 176, 215`
**Issue:**
- At full inharmonicity (B = 0.012) the eighth mode is 10.637 × f0.
- The 0.45 fs clamp at 44.1 kHz is 19 845 Hz, which needs f0 ≥ 1865.6 Hz. The 1866 Hz threshold in the doc is right.
- But Bb6 (1864.66 Hz) puts the mode at 19 834.6 Hz, under the clamp. The first clamped note is B6 (1975.5 Hz).
- The D#7 naming for the zero-inharmonicity case is correct: it is the first note above that threshold.

**Fix:** Replace "Bb6" with "B6", or "just above Bb6", in all three places.

### IN-04: Smaller gate-script robustness gaps

**File:** `.claude/scripts/tests/test-phase31-gap-docs.sh:177, 185, 554, 78-86`
**Issue:**
- **`DECISION_RE`.** The `(?<![\w-])[DQ]-\d+` lookbehind skips prefixed ids such as `PD-7`, `WR-03` and `SC1`. Today those occur only in verbatim code excerpts (`linkwitz-riley-multiband-crossovers.md:99,113`), but a planner id in prose would pass.
- **A5 fetch-date check.** It is per line, so one `fetched` date covers every URL on that line.
- **`negctl` comparison.** It compares full problem strings that embed doc line numbers ("at doc line %d"). On a base doc that already has such a problem, a mutation that shifts lines makes the same problem look "new" and the control passes vacuously.

**Fix:**
- Widen the id pattern deliberately, or document the scope.
- Require a fetch date per URL.
- Compare problems with line numbers stripped.

### IN-05: `python3 -I` hides a user-site PyYAML; the import failure exits 1, which the contract reserves for "a FAIL"

**File:** `.claude/scripts/tests/test-phase31-gap-docs.sh:51, 56-58`
**Issue:** `-I` implies `-s`, so a PyYAML installed with `pip install --user` is invisible. The resulting traceback exits 1. The header says "Exit 0 = no FAIL, 1 = a FAIL, 2 = usage error", so an environment problem reads as a content failure.
**Fix:** Wrap `import yaml` in `try/except ImportError` and print a setup message, then `sys.exit(2)` (or a distinct code).

### IN-06: Cargo-culted pattern — `scratch()` round-trips each mutation through a temp file and guards nothing

**File:** `.claude/scripts/tests/test-phase31-gap-docs.sh:746-751`
**Category:** necessity
**Issue:**
- `scratch(text)` writes `text` to `tmpd/negctl.md` and returns `read()` of the same file.
- No assertion ever reads that file, and no other code reads it. Mutations are pure string transforms, and every check function takes a string.
- So the round trip never protects the tree.
- It is also not a reliable identity. Text-mode reading applies universal newlines, so a CRLF base would come back changed. `run_neg`'s `m == base` "mutation not applied" test would then see a change that the mutation never made.

**Fix:** Delete `scratch()` and use the mutated string directly. Tree isolation already comes from never opening repo paths for writing.

---

_Reviewed: 2026-11-21T14:24:27Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
