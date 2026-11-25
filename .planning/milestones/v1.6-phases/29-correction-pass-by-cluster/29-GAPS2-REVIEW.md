---
phase: 29-correction-pass-by-cluster
reviewed: 2026-11-19T18:48:43Z
depth: standard
scope: "git diff da646617..HEAD -- research/ .claude/scripts/tests/test-phase29-corrections.sh (gap-closure plans 29-29, 29-30)"
files_reviewed: 6
files_reviewed_list:
  - research/juce8-multichannel-spatial-audio.md
  - research/ambisonics-encoding-deep-dive.md
  - research/delay-effects-comprehensive-guide.md
  - research/dynamics-processing-compression-limiting.md
  - research/ambisonics-binaural-decoding-deep-dive.md
  - .claude/scripts/tests/test-phase29-corrections.sh
findings:
  critical: 1
  warning: 3
  info: 6
  total: 10
  necessity: 0
status: issues_found
---

# Phase 29: Gap-Closure Round 2 Code Review Report

**Reviewed:** 2026-11-19T18:48:43Z
**Depth:** standard
**Files Reviewed:** 6
**Status:** issues_found

## Summary

This review covers commits `102f7d5a` .. `37629628` (plans 29-29 and 29-30), limited to the five research docs and the test script listed above. Each changed hunk was read together with its whole class or function. JUCE claims were checked against `~/JUCE` (8.0.15). The test script was run unmodified (all PASS, about 0.4 s). Its predicates were then run in memory, from a scratchpad copy, against deliberately broken versions of the doc text. No tracked file was written.

IDs use the `G2CR-` / `G2WR-` / `G2IN-` prefixes. The six deferred items (GWR-03, GWR-07, GIN-01..04) are not reported again. G2IN-01 touches the same `process()` as GIN-01, but it concerns new behaviour this round's fix chose and its note reports.

**Checked and found correct:**

- **GWR-06.** `~/JUCE/CHANGE_LIST.md` lists "Added a new juce_audio_processors_headless module" under Version 8.0.11, and 8.0.15 has no module entry. The repo agrees. `scripts/juce-patches/note-expression-juce-8.0.9.patch` targets `modules/juce_audio_processors/utilities/...`, while the 8.0.14 and 8.0.15 patches target `juce_audio_processors_headless/...`. Both cited headers exist under `~/JUCE/modules/juce_audio_processors_headless/`. One caveat: `BREAKING_CHANGES.md:376` names the headless module inside the "Version 8.0.9" section. That conflicts with the change list, but the 8.0.9 patch path settles the release question in the change list's favour.
- **GWR-01, main path.** `preparedChannels = jmin(spec.numChannels, 2)` bounds both the filter arrays and the delay line's per-channel vectors. `process()` hoists the limit out of the sample loop.
- **GWR-04.** `assign()` sizes and clears both rings. Look-ahead lengths are 240 samples at 5 ms / 48 kHz and 96 at 2 ms in both float paths (no truncation to 239). The 14.1 bypass contract at 0 ms is preserved.
- **GWR-02 / GWR-05, main path.** `jmax(1, samplesPerBlock)` gives `fftSize = 2` and order 1. The fallback FFT supports order 1 (`juce_FFT.cpp:99-104`), and so does vDSP. `prevInputBlocks[n].assign(...)` clears the history.
- **Test negative controls.** Each of the 14 new pre-fix-blob negative controls fails for the intended reason, not because a region is missing. This was confirmed by printing each control's problem list.

**What remains:**

- One correctness defect sits in the re-prepare path that this round declared safe (G2CR-01). The fix's measurements used stub detectors, which hid it.
- The 0-block clamp keeps the decoder from crashing, but it builds a decoder that cannot hold a real HRTF (G2WR-03).
- Two of the new fix-text assertions accept partial reverts of their own fix (G2WR-01).
- The negative controls depend on 14 hard-coded short SHAs, in a repo whose history has already been rewritten once (G2WR-02).

## Narrative Findings (AI reviewer)

## Critical Issues

### G2CR-01: `CustomCompressor::prepare()` is now documented as safe to call again, but a second call permanently corrupts the RMS detector (NaN level, compression stops)

**File:** `research/dynamics-processing-compression-limiting.md:1040-1049` (prepare), `:1134` (`rmsDetector.prepare`), `:191-197` and `:206` (`RMSDetector`), `:307` (`GainSmoother`)

**Issue:** The 29-29 edit added this comment to `CustomCompressor::prepare()`: "assign() sizes AND clears, because prepare() can run more than once". Its note (line 1139) reports the re-prepare case as fixed. The same `prepare()` then calls `updateCoefficients()` → `rmsDetector.prepare(sr, 50.0f)`. That function has the defect GWR-04 named, in a worse form:

- `buffer.resize(windowSamples, 0.0f)` keeps the previous run's squared samples.
- `sum = 0.0f` discards their total.

Each of the first `windowSamples` calls after a re-prepare then runs `sum -= buffer[writeIndex]` on an old value that was never added to the new sum. The running sum ends up as Σ(new window) − Σ(old window) and stays offset for as long as the instance lives. When the new material is quieter than the last 50 ms before the re-prepare, `sum` goes negative and `std::sqrt(sum / size)` is NaN. `Decibels::gainToDecibels(NaN)` returns the -100 dB floor (`~/JUCE/modules/juce_audio_basics/utilities/juce_Decibels.h:71`, because `NaN > 0` is false). The detector therefore reads silence, and the compressor applies no gain reduction from then on. Louder material is under-read by a fixed amount instead.

Simulated in float32 with 5000 samples at 0.5, a re-prepare at 48 kHz, then 0.25: the detector returns NaN at samples 0, 2399, 2400 and 19999. The true RMS is 0.25. Hosts call `prepareToPlay` again on sample-rate changes and offline bounces, which is exactly the case this round targeted.

There is a second, smaller stale state. `GainSmoother::prepare` never resets `smoothedGain` (line 307), so the first few milliseconds after a re-prepare carry the previous run's gain reduction. The note's figures ("first 240 outputs ... are 0") were measured "with stub detectors and smoother", so neither defect could show.

**Fix:** Clear the detector state in its own `prepare()`, and reset the smoother:

```cpp
// RMSDetector::prepare
buffer.assign((size_t) juce::jmax(1, windowSamples), 0.0f);   // size AND clear; the sum below must match
writeIndex = 0;
sum = 0.0f;

// GainSmoother::prepare
coeff = std::exp(-1.0f / (0.001f * smoothingMs * (float)sampleRate));
smoothedGain = 1.0f;   // no stale gain reduction across a re-prepare
```

Re-run the 14.1 re-prepare measurement with the real `PeakDetector` / `RMSDetector` / `GainSmoother` and `rmsDetection = true`. Alternatively, narrow the note to the ring only.

## Warnings

### G2WR-01: Two new fix-text assertions pass when their own fix is partly reverted

**File:** `.claude/scripts/tests/test-phase29-corrections.sh:348-353` (`g_gwr01`), `:354-361` (`g_gwr04`); the claim is at `:264`

**Issue:** Line 264 says "reverting any gap fix turns a committed check red". The predicates do not support that.

- `g_gwr01` counts lines that contain `preparedChannels` (at least 5) and rejects only the literal `channel < (int) lowpassFilters.size()`. The comment line `// the delay line and filters are sized for preparedChannels` counts toward the 5, so the threshold has one line of slack. Three partial reverts were each applied in memory and all **pass**:
  1. `preparedChannels = (int) spec.numChannels;`, dropping the `jmin` that is the whole point of the fix. With three channels prepared, `lowpassFilters[2]` is then an out-of-bounds index on the audio thread.
  2. Reverting `process()` to `ch < juce::jmin (buffer.getNumChannels(), (int) lowpassFilters.size())`. In a mono-prepared Debug build every block then fires the jassert.
  3. Deleting the release-mode `if (...) return;` guard.
- `g_gwr04` checks only "exactly one `.assign(`, no `.resize(`" per class. Restoring the old `if (params.lookAheadMs > 0.0f) { delayBuffer.assign(...); ... }` form in `CustomCompressor` **passes**. That form brings back the second half of the GWR-04 fix: a 0 ms re-prepare leaves the old ring active.

The negative controls do not catch this, because the pre-fix blobs lack every token at once. They prove only that the predicate fails on the full revert.

**Fix:** Assert the load-bearing expressions inside the class region, not token counts:

```python
def g_gwr01(t):
    r, q = klass(t, "class TapeDelay {")
    if q: return q
    for s in ("preparedChannels = juce::jmin ((int) spec.numChannels, (int) lowpassFilters.size());",
              "if (channel < 0 || channel >= preparedChannels)",
              "const int numCh = juce::jmin (buffer.getNumChannels(), preparedChannels);",
              "for (int ch = 0; ch < numCh; ++ch)"):
        if s not in r: q.append("TapeDelay lacks %r" % s)
    return q
# g_gwr04, CustomCompressor: also require "? static_cast<int>(params.lookAheadMs * 0.001 * sr) : 0;"
# and reject "if (params.lookAheadMs > 0.0f)" inside prepare
```

Add one in-memory partial-revert negative control per predicate, like the ledger section's `m_open` / `m_drop`, so the slack itself is tested.

### G2WR-02: 14 hard-coded short SHAs feed `git show <sha>^:<path>` with `check=True`; any rewrite, rename or shallow checkout crashes the whole script

**File:** `.claude/scripts/tests/test-phase29-corrections.sh:171-172` (`blob`), `:195-197` (`GWR6_FIX`), `:370-383` (`GAP` table), `:389`

**Issue:** `blob()` runs `subprocess.run(..., check=True)` with no `try`. Any of the following raises an uncaught `CalledProcessError`:

- a SHA that no longer resolves;
- an 8-character prefix that becomes ambiguous as the object count grows (about 51k objects today);
- a doc renamed after its fix commit (`sha^:old-path` vs the current path);
- a shallow clone without the parents.

Python then prints a traceback and exits 1 partway through the script. The remaining checks never run and the `FAILED: n` summary never prints, so the user gets a stack trace instead of a named failing check. The history has already been rewritten once (2026-10-29, with a commit map), so the first trigger is a known event, not a theoretical one.

**Fix:** Catch the error per lookup, report it as a named failure, and keep going. Use full 40-character SHAs so prefixes cannot become ambiguous:

```python
def blob(rev, path):
    r = subprocess.run(["git", "show", "%s:%s" % (rev, path)], capture_output=True, text=True)
    return r.stdout if r.returncode == 0 else None

t0 = blob(sha + "^", doc)
if t0 is None:
    case("gap: pre-fix blob %s^:%s resolvable" % (sha, doc), ["git show failed (history rewritten? shallow? renamed?)"])
else:
    negctl(..., pred(t0))
```

### G2WR-03: The 0-block clamp turns a legitimate host call into a 1-sample decoder that cannot hold any real HRTF

**File:** `research/ambisonics-binaural-decoding-deep-dive.md:1193`, `:1250-1253`, `:1404`, `:1412-1413`

**Issue:** The new comment treats a 0 block as a normal host input ("hosts can pass 0 before the device is known"). Clamping it to 1 avoids the crash, but this class uses `blockSize` as its filter capacity (`blockSize + 1` taps, lines 1248-1253). The 2-point decoder that results then:

- **Debug:** fires the `jassert (... <= (size_t) blockSize + 1)` on every realistic filter. Appendix A recommends 256 taps; MagLS filters are not 2 taps. So a host sequence the doc itself calls normal breaks into the debugger.
- **Release:** silently cuts every filter to 2 taps. That is GWR-03's silent truncation (deferred), but triggered by a routine call instead of a configuration choice.
- **Latency:** in §6.5, `getConvolutionLatency()` returns `blockSize`, so the processor reports 1 sample of latency for that prepare.

The note's measurement uses "2-tap filters", the only length this state can hold, so it could not show any of this.

**Fix:** Treat a non-positive block as "not yet prepared" rather than as a 1-sample partition:

```cpp
if (samplesPerBlock <= 0)
{
    blockSize = 0;          // processBlock() must early-out while blockSize == 0
    return;                 // keep no FFT, load no filters; the host re-prepares with a real size
}
blockSize = samplesPerBlock;
```

Add `if (blockSize == 0) { buffer.clear(); return; }` at the top of §6.4. If the clamp stays, update the note to say a 0 block gives a decoder limited to 2-tap filters.

## Info

### G2IN-01: TapeDelay's mono-prepared / stereo-processed result is one-sided, and the note reports it as the pass condition

**File:** `research/delay-effects-comprehensive-guide.md:1312-1314`, `:1325`

**Issue:** The note's motivating case is "a mono-in / stereo-out bus". Its success criterion is that "channel 1 returns bit-identical to its input". On that bus, the left channel comes out 100 % wet (`sample = delayed`) and the right stays fully dry, so the echo appears on one side only. The out-of-bounds read is fixed. But a reader who wires the class as the note describes gets a lopsided effect, and the note presents that as correct.

**Fix:** Say in the note that channels at or above `preparedChannels` pass through dry. Better, recommend preparing with the output bus width so that both channels are processed.

### G2IN-02: TapeDelay reads an uninitialised `sampleRate` when `process()` runs before `prepare()`

**File:** `research/delay-effects-comprehensive-guide.md:1242`, `:1302-1305`, `:1317`

**Issue:** The new `preparedChannels = 0` default makes the unprepared state look safe, and `process()` does skip every channel. But it still calls `advanceModulation()` every frame, and that function divides by `double sampleRate;`, which is never initialised. That is undefined behaviour. In practice a 0 makes the phases `inf`. `prepare()` never resets `wowPhase` / `flutterPhase`, so the later `std::sin(inf)` is NaN, and a NaN delay reaches `popSample`.

**Fix:** `double sampleRate = 44100.0;`, reset both phases in `prepare()`, and return early from `process()` when `preparedChannels == 0`.

### G2IN-03: The §4.6 note says the block size is clamped, but the snippet clamps only the FFT-size expression

**File:** `research/ambisonics-binaural-decoding-deep-dive.md:773`, `:792`

**Issue:** `nextPowerOfTwo (2 * juce::jmax (1, blockSize))` leaves `blockSize` itself at 0 for whatever the reader writes next, such as the "2B input samples" packing that the following comment describes. §6.3 clamps the variable. The two sections now differ, and the note's wording ("the block size is clamped to at least 1") matches §6.3, not §4.6.

**Fix:** Clamp the variable once, `const int B = juce::jmax (1, blockSize);`, and use `B` in both the size and the comments. Or reword the note to "the FFT size is computed from at least 1".

### G2IN-04: The GWR-06 corpus assertion matches only one phrasing, while its case name claims the whole class

**File:** `.claude/scripts/tests/test-phase29-corrections.sh:175-176`, `:191`

**Issue:** `gwr6_a` searches for the literal `8\.0\.15 moved it`. The case name is "no research doc credits JUCE 8.0.15 with the headless module move", but "moved in JUCE 8.0.15", "8.0.15 relocated" or "new in 8.0.15" would all pass. The corpus is clean today: a grep for `headless` near any version gives no other claim. So this is a scope gap, not a live miss.

**Fix:** Match any line that contains `headless` and `8.0.15` together with `mov|relocat|added|introduc|new`, and keep the current literal as one of the negative-control inputs.

### G2IN-05: The ledger table regex cannot parse the digit-bearing `G2*` ids this round introduces

**File:** `.claude/scripts/tests/test-phase29-corrections.sh:227`, `:249`

**Issue:** `^\| ([A-Z]+-\d+) \|` does not match `| G2WR-01 |`, because `[A-Z]+` stops at the `2`. This was verified on a sample row. The block exists, per its own comment at line 202, to catch a regenerator that drops gap rows. Its table parser has the same blind spot for the next id family. When the G2 findings join the ledger, a G2 table row that is dropped or left open is invisible to the table half of the check, and the `INFO ledger rows` count under-reports. The frontmatter regex `(\S+)` does see them, so the hard-coded 31 / `LEDGER_IDS` will fail loudly and force an edit. The risk is that whoever edits it widens only the id list.

**Fix:** `^\| ([A-Z][A-Z0-9]*-\d+) \|` in both places, and derive `LEDGER_IDS` from the review files' `### <ID>:` headings instead of hard-coding the list.

### G2IN-06: "fixed with a commit sha" accepts any commit in the repository

**File:** `.claude/scripts/tests/test-phase29-corrections.sh:210-214`, `:242-245`

**Issue:** A fixed row passes if any 7-40 hex token in its source cell resolves to any commit. Several rows also cite verification HEADs ("PASS on HEAD 25def2b6"), so a row whose fix SHA is wrong or missing still passes on its HEAD reference.

**Fix:** Require the first SHA-like token after the plan id (`29-NN <sha>`) to resolve. For the gap rows, also check that it equals the SHA in the `GAP` / `GWR6_FIX` tables.

---

_Reviewed: 2026-11-19T18:48:43Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
