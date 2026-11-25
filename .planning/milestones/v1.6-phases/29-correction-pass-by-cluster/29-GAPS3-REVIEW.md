---
phase: 29-correction-pass-by-cluster
reviewed: 2026-11-19T20:35:11Z
depth: standard
scope: "git diff 49d75a26..HEAD -- research/ .claude/scripts/tests/test-phase29-corrections.sh (gap-closure plans 29-31, 29-32)"
files_reviewed: 3
files_reviewed_list:
  - research/dynamics-processing-compression-limiting.md
  - research/ambisonics-binaural-decoding-deep-dive.md
  - .claude/scripts/tests/test-phase29-corrections.sh
findings:
  critical: 0
  warning: 4
  info: 4
  total: 8
  necessity: 1
status: issues_found
---

# Phase 29: Gap-Closure Round 3 Code Review Report

**Reviewed:** 2026-11-19T20:35:11Z
**Depth:** standard
**Files Reviewed:** 3
**Status:** issues_found

## Summary

This review covers commits `6a1487bd` .. `1fd681bb` (plans 29-31 and 29-32) at HEAD `3fd0cd8f`, limited to the two research docs and the test script listed above. Each changed hunk was read together with its whole class or function.

How the findings were confirmed:

- **JUCE facts** were read from `~/JUCE` (`JUCE_BUILDNUMBER 15`): `jmax` (`modules/juce_core/maths/juce_MathsFunctions.h:352`), `Decibels::gainToDecibels` (`modules/juce_audio_basics/utilities/juce_Decibels.h:68-73`), `nextPowerOfTwo` (`juce_MathsFunctions.h:665-674`) and `findHighestSetBit` (`modules/juce_core/maths/juce_BigInteger.cpp:45-50`).
- **Doc code** was extracted byte-identical from `HEAD` and from the base `49d75a26`, then compiled and run against JUCE module objects rebuilt from `~/JUCE` in the reviewer's scratchpad (`-O1 -DNDEBUG`, hardened libc++, plus one unhardened build). The build scripts were copied read-only from the 29-31 scratch harness. Because of `-DNDEBUG`, no `jassert` was exercised.
- **The test script** was run unmodified: 40 PASS, 50 PASS NEGCTL, 0 FAIL, last line `PASS`. Its predicates were then run in memory against deliberately broken copies of the doc text.

No tracked file was written. IDs use the `G3WR-` / `G3IN-` prefixes. The 26 deferred ledger items are not reported again. G3IN-02 touches the deferred G2IN-03 because this round's commit made it worse.

**Checked and found correct:**

- **G2CR-01 fix.** Every figure in the three new dynamics notes reproduced:
  - re-prepared `RMSDetector`: 0 NaN of 20000, last value 0.25 (base: 20000 NaN);
  - 200 fresh detectors on silence after noise: 0 NaN runs, worst 1.79e-8 (base: 109 NaN runs, worst 0.00175);
  - 0 ms window: size 1, output 0.5 (base: trap);
  - `GainSmoother` first output after a second `prepare()`: 1 (base: 0.253122091);
  - `CustomCompressor` re-prepared against fresh: largest difference 0 for RMS and peak at 0 and 5 ms (base: 0.081 to 0.221);
  - RMS compressor re-prepared: 0.125745133 at -5.969 dB (base: 0.249998212 at 0 dB);
  - single `prepare()`: peak output hash equal to base, RMS within 2.24e-7.
- **Running-sum drift.** After 10 minutes and after 1 hour of full-scale noise the `double` sum ends at about -1.5e-12 and -1.2e-12. The clamp reads that as exactly 0, so the residue does not grow into an audible floor.
- **G2WR-03 fix.** Every figure in the two new binaural notes reproduced:
  - `prepareToPlay (48000, 0)` and `(48000, -1)`: block size 0, a 256-sample block silent (base: block size 1, block left at 0.5);
  - never prepared: silent, exit 0 (base: segmentation fault);
  - 256-tap filters after a 0 prepare on base: off direct convolution by 0.422;
  - 256, run, 0, 256: silent block gives 0; 0 then 256: 1.46e-6 against direct convolution;
  - block size 1: FFT 2, 4.08e-8.
- **New negative controls.** The two pre-fix-blob controls and the ten in-memory controls (four G2CR-01, three G2WR-03, three ledger) each fail for the intended reason. This was confirmed by printing each control's problem list. The two full SHAs in the `GAP` table resolve to the two doc commits, and each commit touches only its own doc.
- **Ledger assertion.** The widened id pattern parses the `G2*` rows (41 table rows, 41 frontmatter entries), and an unknown extra id is reported.

**Not confirmed:** the doc's statement that hosts can pass a block size of 0 before the device is known. It is a claim about hosts, not about JUCE source, and it predates this round.

**What remains:**

- One of the new fix-text predicates accepts a partial revert that brings back the never-prepared crash (G3WR-01).
- `RMSDetector` still has two ways to fail for the rest of its life or to crash, in the function this round rewrote: a single non-finite input sample (G3WR-02) and use before `prepare()` (G3WR-03). Both predate this round. Neither is a regression.
- The §6.3 clamp is now dead code, kept only because an older test predicate requires its text (G3WR-04).

## Narrative Findings (AI reviewer)

## Warnings

### G3WR-01: `g_g2wr03` passes when the `processBlock()` guard loses its `return;`, and the never-prepared crash comes back

**File:** `.claude/scripts/tests/test-phase29-corrections.sh:419` (step list), `:468` (control), `:453-454` (claim)

**Issue:** The comment at lines 453-454 says "a partial revert turns a committed check red, not only a full one". For the `processBlock()` half of G2WR-03 that is not true. The step list at line 419 is `if (blockSize == 0)`, `buffer.clear();`, the `jassert`, `fft->`. It has no `return;` step, although the `prepareToPlay` list at line 417 does.

Failure scenario, run in memory and then compiled:

1. The §6.4 guard is edited to `{ buffer.clear(); }`, with the `return;` line removed.
2. `g_g2wr03` returns an empty problem list, so the suite stays green.
3. The decoder built from that text exits 139 (segmentation fault) when it is never prepared, and again after `prepareToPlay (48000, 0)` on a fresh instance. That is the crash the §6.4 note records as fixed.

The control at line 468 is named "(processBlock early return removed)", but `drop_block` removes the whole guard, so the name claims a case the control does not test.

A smaller gap of the same kind: the new predicates match tokens inside `//` comments. Commenting out the whole §6.3 guard, the whole §6.4 guard, or the `buffer.assign(...)` line in `RMSDetector::prepare` leaves `g_g2wr03` and `g_g2cr01` green (each tried in memory).

**Fix:** Add the missing step and a control for it. The `processBlock` fence holds exactly one `return;` line, so the step is unambiguous. The predicate below returns `[]` on HEAD and `["processBlock lacks 'return;'"]` on the mutant.

```python
if not q1: q += in_order(r, "processBlock", ("if (blockSize == 0)", "buffer.clear();", "return;",
                                             "jassert (buffer.getNumSamples() == blockSize);", "fft->"))
# partial-revert control
("(processBlock guard clears but does not return)",
 t_bin.replace("        buffer.clear();\n        return;\n    }\n", "        buffer.clear();\n    }\n", 1)),
```

Rename the line 468 control to "(processBlock guard removed)". To close the comment gap, strip `//` to end of line from each region before the substring checks.

### G3WR-02: One non-finite input sample silences `RMSDetector` for the rest of its life, and the new clamp reports it as digital silence

**File:** `research/dynamics-processing-compression-limiting.md:201-206` (`process`), `:216` (note)

**Issue:** `process()` adds `input * input` to the running sum with no check. A NaN sample makes `sum` NaN, and every later `sum -= ...` / `sum += ...` keeps it NaN. An infinite sample does the same one window later, when `inf - inf` gives NaN. The new return line then evaluates `juce::jmax(0.0, sum)`. `jmax (a, b)` is `a < b ? b : a` (`juce_MathsFunctions.h:352`), so a NaN `sum` returns 0.0. The detector therefore reads exactly 0 from then on. Only a new `prepare()` recovers it.

Measured on the HEAD text at 48 kHz with a 50 ms window and a steady 0.5 input:

- one NaN sample: the next 480000 outputs (10 s) are all 0;
- one infinite sample: 2399 outputs of `inf`, then 477601 outputs of 0;
- `CustomCompressor` with RMS detection: -10.48 dB of gain reduction before the NaN sample, 0 dB ten seconds after it. The compressor has stopped compressing and gives no sign of it.

This is not a regression at the compressor level. The base text ends at the same 0 dB, because its NaN level maps to the -100 dB floor. Two things did change in this round. The detector used to return NaN, which a caller could see; it now returns a plausible 0. And the §2.2 note describes "NaN for the rest of the detector's life" as the corrected defect, while this second route to the same end state is still open.

`PeakDetector` (lines 164-174, unchanged in this round) latches the same way. The peak-mode compressor also read 0 dB ten seconds after one NaN sample.

**Fix:** Keep non-finite values out of the window, so the sum cannot be poisoned:

```cpp
float squared = input * input;
if (! std::isfinite(squared)) squared = 0.0f;   // one bad sample must not poison the running sum
```

With this line the same test reads 0.4999 at the bad sample and 0.5 afterwards, for NaN and for infinity. The re-prepare, silence and fresh-compressor figures in the notes are unchanged (output hash equal to HEAD). Give `PeakDetector::process` the same guard on `absInput`.

### G3WR-03: A default-constructed `RMSDetector` still has an empty window, so `process()` before `prepare()` indexes an empty vector and takes a remainder by zero

**File:** `research/dynamics-processing-compression-limiting.md:202-205` (`process`), `:210` (`buffer` member), `:1062` (caller)

**Issue:** This round fixed one way to reach an empty window ("A window under one sample left the buffer empty", line 216). The other way is still there: `std::vector<float> buffer;` is empty until the first `prepare()`. `process()` then reads and writes `buffer[0]` on an empty vector and computes `% (int)buffer.size()` with a size of 0. Both are undefined behaviour.

Measured on the HEAD text: a `CustomCompressor` with `params.rmsDetection = true` whose `processSample()` runs before `prepare()` exits 139 (segmentation fault) in a plain build and 133 (trap) with hardened libc++. The base text does the same, so this predates the round.

It is reported because the round sets the standard itself. The same commit series made the binaural decoder safe when never prepared and says so in a note (§6.4). `PeakDetector` and `GainSmoother` are both safe before `prepare()`. `RMSDetector` is the one class in the compressor that is not.

**Fix:** Give the member the one-sample window that `prepare (sr, 0)` produces:

```cpp
std::vector<float> buffer = std::vector<float>(1, 0.0f);   // usable before prepare(): a one-sample window
```

With this line the never-prepared detector returns 0.5 for an input of 0.5, and the never-prepared compressor returns a finite sample and exits 0. The figures in the notes are unchanged.

### G3WR-04: Impossible-state guard: the §6.3 clamp `juce::jmax (1, samplesPerBlock)` can no longer change its argument, and it stays only because an older test predicate requires its text

**File:** `research/ambisonics-binaural-decoding-deep-dive.md:1198`; `.claude/scripts/tests/test-phase29-corrections.sh:371`, `:440`
**Category:** necessity

**Issue:** Lines 1193-1197 return whenever `samplesPerBlock <= 0`. Line 1198 is reached only with `samplesPerBlock >= 1`, where `jmax (1, samplesPerBlock)` equals `samplesPerBlock`. The line's own comment says so ("positive here (0 and below returned above)"). A decoder built with `blockSize = samplesPerBlock;` gave identical results on all eight harness cases (block 0, block -1, never prepared, 256-tap filters after a 0 prepare, prepare / 0 / prepare, block 1, fresh 256, fresh 480).

The reason it stays is in the test. `g_gwr02` (line 371) requires the literal `blockSize = juce::jmax (1, samplesPerBlock);`. Three consequences:

- Removing the dead clamp turns the suite red (confirmed: `g_gwr02` reports the literal missing). The test now dictates dead code in a public doc.
- The case at line 440 is still named "GWR-02 binaural block size clamped to at least 1". The doc's note at line 1300 says that clamping was the defect. The case passes on an expression that does nothing.
- A reader sees a guard followed by a clamp and has to work out that the second one is inert.

29-31-SUMMARY.md observation 3 records this as a note for Phase 33. It has no ledger row, so nothing tracks it.

**Fix:** Remove the clamp and point the GWR-02 predicate at what handles a 0 block now:

```cpp
blockSize = samplesPerBlock;   // positive: 0 and below returned above
```

```python
def g_gwr02(t):   # §4.6 keeps its FFT-size clamp; §6.3 handles a 0 block with the guard (G2WR-03)
    q = ["lacks %r" % s for s in ("nextPowerOfTwo (2 * juce::jmax (1, blockSize))",) if s not in t]
    r, q1 = fence_with(t, "void BinauralAmbisonicsDecoder::prepareToPlay"); q += q1
    if not q1 and "if (samplesPerBlock <= 0)" not in r: q.append("prepareToPlay lacks the non-positive block guard")
    return q
```

Rename the case to "GWR-02 binaural handles a 0 block (guard in §6.3, FFT-size clamp in §4.6)". The pre-fix blob `2f2e7f6b^` lacks both tokens, so its negative control still fails.

## Info

### G3IN-01: `CustomCompressor` applies `attackMs`, `releaseMs` and `lookAheadMs` only through `prepare()`, and that path now steps the gain to unity in one sample

**File:** `research/dynamics-processing-compression-limiting.md:299` (`smoothedGain = 1.0f`), `:1045`, `:1054`, `:1136-1140`

**Issue:** `updateCoefficients()` is private and has one caller, `prepare()` (line 1045). A user who changes `params.attackMs` must therefore call `prepare()` for it to take effect. Since this round, `prepare()` also resets the smoother to unity.

Measured with a steady 0.5 input, one second of settling, `params.attackMs = 20` and a second `prepare()`: the output goes from 0.1495 to 0.5 in one sample, a 10.48 dB step, in both detection modes. The base text moved 0.08 dB on that sample and ramped over the 5 ms smoothing time.

The reset is right for a real re-prepare, which is what G2CR-01 asked for. The gap is that the class has no other way to apply a time-constant change, and the doc does not say that `prepare()` is a full reset.

**Fix:** Add one comment line above `prepare()`: `attackMs`, `releaseMs` and `lookAheadMs` are read only here, and `prepare()` clears all state, so it must not be used for live parameter changes. Or add a setter that recomputes the two `PeakDetector` coefficients without touching the envelope.

### G3IN-02: §4.6 still presents the clamp to a 2-point FFT as the correction for a 0 block, and §6.3 now calls that result a defect (deferred G2IN-03, made worse)

**File:** `research/ambisonics-binaural-decoding-deep-dive.md:773`, `:792`, `:1300`

**Issue:** G2IN-03 (deferred) noted that the two sections word the clamp differently. After this round they prescribe opposite handling for the same input. Line 773 says "2 for a 0 block" and its note at line 792 records the clamp as a correction. The note at line 1300 says a decoder built from a 0 block clamped to 1 "holds filters of at most 2 taps" and treats the block as unprepared instead. A reader who starts from the §4.6 sketch builds the decoder §6.3 has just retracted. 29-31-SUMMARY.md observation 4 knows the sketch still clamps.

**Fix:** When G2IN-03 is taken up, change the §4.6 comment to say the sketch assumes `blockSize >= 1` and that §6.3 treats a non-positive block as unprepared. Add one dated sentence to the note at line 792 that points to §6.3.

### G3IN-03: Four of the seven new partial-revert controls turn red, with the wrong message, on doc edits that leave the fix intact

**File:** `.claude/scripts/tests/test-phase29-corrections.sh:457-459`, `:462-463`, `:468-469`, `:421-428` (`drop_block`), `:24` (message)

**Issue:** Each control builds its mutation by exact text replacement and passes `[]` to `negctl` when the mutation did not apply. `negctl` then prints "mutation not detected: check is vacuous". That message is wrong in this case: the predicate was never asked.

Two triggers, both tried in memory:

- The "(window resized, not assigned)" and "(smoothedGain not reset in prepare)" mutations match the full line including its trailing comment. Rewording only the comment `// size AND clear: prepare() can run more than once` leaves `g_g2cr01` green on the doc, makes the mutation a no-op, and fails the control.
- `drop_block` needs its token on exactly one line of the whole doc. A future note that quotes `` `if (blockSize == 0)` `` or `` `if (samplesPerBlock <= 0)` `` in prose makes it return the text unchanged, and the control fails. The existing notes already quote code this way.

The suite fails loudly, so nothing wrong ships. The cost is a red run that points at a sound predicate.

**Fix:** Match the code part only, and report a mutation that did not apply under its own name:

```python
def mutated(name, base, m, pred):
    if m == base: case("negctl setup: mutation %s applies" % name, ["mutation did not change the text"])
    else: negctl("partial revert %s is detected" % name, pred(m))
# e.g. re.sub(r'buffer\.assign\(\(size_t\) juce::jmax\(1, windowSamples\), 0\.0f\);[^\n]*', 'buffer.resize(windowSamples, 0.0f);', t_dyn, count=1)
```

Have `drop_block` search inside the `fence_with(...)` region, not the whole doc.

### G3IN-04: The ledger case label and two section comments still describe the earlier scope

**File:** `.claude/scripts/tests/test-phase29-corrections.sh:251`, `:201-202`, `:270-272`

**Issue:** 29-32 made the ledger check count from `len(LEDGER_IDS)`, but the case label at line 251 is the literal "ledger: 41 findings dispositioned, open 0". When the ids of this review are added, the check will assert 49 ids under a label that says 41. The comment at lines 201-202 names only 29-REVIEW.md and 29-GAPS-REVIEW.md as the ledger's sources. The comment at line 270 says the predicates cover "29-25..27 and 29-29", and line 272 repeats the claim "reverting any gap fix turns a committed check red", which G2WR-01 (deferred) and G3WR-01 show is not yet true for every fix.

**Fix:** Build the label from the list, `"ledger: %d findings dispositioned, open 0" % len(LEDGER_IDS)`. Add 29-GAPS2-REVIEW.md and 29-31 to the two comments. Narrow the line 272 sentence to "a full revert of any gap fix".

---

_Reviewed: 2026-11-19T20:35:11Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
