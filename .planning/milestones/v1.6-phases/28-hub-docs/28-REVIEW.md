---
phase: 28-hub-docs
reviewed: 2026-11-18T00:00:00Z
depth: standard
files_reviewed: 7
files_reviewed_list:
  - .claude/scripts/check-research-corpus.sh
  - .claude/scripts/research-lint-rules.yaml
  - .claude/scripts/tests/test-hub-structure.sh
  - research/README.md
  - research/juce8-realtime-safety-traps.md
  - research/agpl-licensing-dependencies.md
  - research/host-format-quirks.md
findings:
  critical: 0
  warning: 2
  info: 8
  total: 10
  necessity: 1
status: issues_found
---

# Phase 28: Code Review Report

**Reviewed:** 2026-11-18
**Depth:** standard
**Files Reviewed:** 7
**Status:** issues_found

## Summary

Scope: the `44edf18a..HEAD` diff. That covers the CHECK 11 (anchor, hub file) pair comparison, CHECK 13 and self-test cases S27–S30 in `check-research-corpus.sh`, the three host anchors appended to the rules YAML and the README, the new `test-hub-structure.sh`, and the three new hubs.

Runs: the plain gate passes (CHECK 13 reports 27 anchors), and `test-hub-structure.sh` passes 22 of 22 assertions. A lint run on the three hubs reports 0 errors, 0 warnings, 10 info findings and 8 suppressions, all 8 used.

What was checked:
- **Grep citations.** Every `path` (grep `token`) citation in the three hubs was checked by script. Every file exists and every token is present.
- **JUCE claims.** Every JUCE 8.0.15 claim was checked against `~/JUCE`. The JUCE source confirms them, with the exceptions below. This covered `setLatencySamples`/`updateHostDisplay`, Oversampling latency and `processSamplesUp`, the DryWetMixer constructor and `pushDrySamples` pass-through, the IIR default constructor (1,0,1,0) and `reset` malloc, `assignImpl` storage of 8, `Array::clear` freeing storage, `SmoothedValue::reset`, `processBypassed` clearing, and `JUCE_ASIO` 0.
- **Licence facts.** These match the repo and the local JUCE checkout: SAF module headers and `SAF_LICENSE_STRING`, `FetchContent` owners, pins, 49/49 `FORMATS`, 45 eb-garamond plugins, 26 `JSON::parse` owners, and the 7 WAV/AIFF owners.

What is wrong:
- **Two warnings.**
  - One host entry gives a CoreAudio layout-tag order that contradicts the JUCE header it cites and its sibling entry.
  - One canonical "Right" snippet drops the zero-block guard that all three shipped fixes carry. Copied as written, it can spin forever on the audio thread.
- **Info findings.** The rest are small factual overstatements in the hubs, plus test and gate hygiene.

## Warnings

### WR-01: host-logic-7-1-device-order gives the wrong channel order for `kAudioChannelLayoutTag_Emagic_Default_7_1`, contradicting the cited JUCE header and the sibling entry

**File:** `research/host-format-quirks.md:121` (contradicts `research/host-format-quirks.md:96`)
**Issue:** The Cause says: "Logic's device order for that set is `kAudioChannelLayoutTag_Emagic_Default_7_1` (L R Lrs Rrs C LFE Lss Rss)". The JUCE header that line 96 cites says otherwise. `modules/juce_audio_basics/native/juce_CoreAudioLayouts_mac.h:117` in the 8.0.15 checkout defines the tag as:

```
{ kAudioChannelLayoutTag_Emagic_Default_7_1, { left, right, leftSurround, rightSurround, centre, LFE, leftCentre, rightCentre } }
```

That is L R Ls Rs C LFE Lc Rc, the SDDS membership. Line 96 of the same hub says exactly this ("the Emagic 7.1 layout tag has the SDDS membership").

"L R Lrs Rrs C LFE Lss Rss" is something else. It is the measured mapping of `create7point1()` channels onto Logic's physical outputs: the Emagic slots read positionally (`plugins/O-Octagon/Source/Data/OutputOrder.h:34-37`). It is not the tag's definition.

The derived ping order 1,2,5,6,7,8,3,4 is still right. The problem is the attribution. A reader who follows the hub's own citation finds a different list, and the two entries contradict each other on what the tag contains.

**Fix:** Separate the tag's definition from the measured positional mapping. For example:

```markdown
Logic presents that set in the slot order of `kAudioChannelLayoutTag_Emagic_Default_7_1`
(defined in `juce_CoreAudioLayouts_mac.h` as L R Ls Rs C LFE Lc Rc); measured on O-Octagon, a
`create7point1()` buffer lands positionally as L R Lrs Rrs C LFE Lss Rss on physical outputs 1-8
(`plugins/O-Octagon/Source/Data/OutputOrder.h`, grep `kDeviceOrder71`).
```

### WR-02: rt-oversampler-no-chunk "Right" snippet loops forever on the audio thread when `maxBlock` is 0

**File:** `research/juce8-realtime-safety-traps.md:242-261`
**Issue:**
- **Where the loop hangs.** `maxBlock` starts at `0` (line 266) and takes `samplesPerBlock` without a floor (line 244). If `processBlock` runs with `maxBlock == 0`, the loop `for (int start = 0; start < numSamples; start += maxBlock)` (line 254) never advances. That happens when a host prepares with a block size of 0, or calls `processBlock` before `prepareToPlay`. Each pass also gets an empty block from the not-ready oversampler.
- **What the shipped fixes do.** All three shipped chunked fixes clamp the size:
  - `plugins/O-Prism/Source/PluginProcessor.cpp:756`: `preparedBlockSize = juce::jmax (1, samplesPerBlock);`
  - `plugins/O-AnalogSaturation/Source/PluginProcessor.cpp:115`: `preparedBlockSize = juce::jmax(1, samplesPerBlock);`
  - `plugins/O-simpleFM/Source/PluginProcessor.cpp:150`: `maxBlockSize = juce::jmax (1, samplesPerBlock);`, with a non-zero member default
- **Why it matters.** This hub is the canonical copy source for the fix, and it drops a guard that every shipped instance has.

**Fix:**

```cpp
void prepareToPlay (double, int samplesPerBlock) override
{
    maxBlock = juce::jmax (1, samplesPerBlock);
    oversampling.initProcessing ((size_t) maxBlock);
    setLatencySamples ((int) std::round (oversampling.getLatencyInSamples()));
}
// ...
int maxBlock = 1;   // never 0: the split loop advances by maxBlock
```

Re-run the hub's compile harness afterwards so the "Compiled against" stamp still holds.

## Info

### IN-01: rt-latency-override says no C++ source declares its own `getLatencySamples()`; one does

**File:** `research/juce8-realtime-safety-traps.md:83`
**Issue:** The hub says "no C++ source declares its own `getLatencySamples()`". `plugins/O-Emulator/Source/dsp/FixedChunkFeeder.h:68` declares `static constexpr int getLatencySamples() noexcept`. It is a helper, not a processor, so the trap does not apply. The parenthetical (the rule's declaration patterns have no hit) is accurate, but the main claim is not.
**Fix:** Say "no `AudioProcessor` subclass declares its own `getLatencySamples()`". Or note the helper explicitly.

### IN-02: SmoothedValue "Verified against" says the early return is on exact equality

**File:** `research/juce8-realtime-safety-traps.md:574`
**Issue:** The hub says `setTargetValue` "returns early only when the new value equals the target". In 8.0.15 the test is `approximatelyEqual (newValue, this->target)` (`juce_SmoothedValue.h:286`). For finite values that is a tolerance comparison. The NaN conclusion still holds, because `approximatelyEqual` falls back to an exact compare for non-finite values. But the stated mechanism is not what the source says.
**Fix:** "returns early when the new value is approximately equal to the target (an exact compare for non-finite values, so a NaN target never matches)".

### IN-03: Licensing opening bullet gives both security releases the parser hardening, but the hub's table says only 8.0.17 has it

**File:** `research/agpl-licensing-dependencies.md:33`, `:207-220`
**Issue:**
- The bullet says "JUCE 8.0.16 and 8.0.17 harden XML, JSON, WAV and AIFF parsing". The hub's own table gives 8.0.16 as "malformed String input" only (line 207).
- The surfaces table (lines 214-220) maps only 8.0.17 items. It has no row for the 8.0.16 String surface, which is arguably the broadest one, because every state restore parses strings.
- For a deferred-decision record, this under-reports what the bump would fix.

**Fix:** Change the bullet to "8.0.16 hardens String input; 8.0.17 hardens XML, JSON, WAV and AIFF parsing". Add a String-input row, or a sentence explaining why it has none, to the surfaces table.

### IN-04: test-hub-structure.sh has a dead helper, a stale comment, and leaks a temp dir on every run

**File:** `.claude/scripts/tests/test-hub-structure.sh:154`, `:159-165`
**Issue:**
- `must_fail` (lines 159-164) is never called, and the comment on line 165 describes a wrapping that `negctl` replaced.
- `tempfile.mkdtemp()` (line 154) is never removed, so every run leaves copies of the three hubs in `$TMPDIR`.

**Fix:** Delete `must_fail` and the line 165 comment. Use `tmpd = tempfile.TemporaryDirectory()` with `tmpd.name`, or `shutil.rmtree(tmpd)` before `sys.exit`.

### IN-05: Already-defended-elsewhere: the HUB-01 lint-rule anchor assertion duplicates CHECK 13, and only works while every rule's anchor is in the rt hub

**File:** `.claude/scripts/tests/test-hub-structure.sh:85-88`
**Category:** necessity
**Issue:**
- **Duplicated coverage.** "every lint rule anchor exists exactly once in hub" counts each `--list-rules` hub anchor in the realtime hub only. CHECK 13 already proves the general form: every reserved anchor appears exactly once, in its own hub, above a heading. The registry loader also rejects a rule whose anchor is not reserved.
- **Brittleness.** Today all 8 rule anchors are `rt-`. The first rule whose anchor is `host-` or `lic-` will fail this assertion, even though the corpus is correct. This is a judgment call, so it is Info.

**Fix:** Drop the assertion and rely on CHECK 13. Or filter `rules` to `r.startswith("rt-")` and say so in the case name.

### IN-06: CHECK 13 self-test does not cover the "wrong hub file" branch or the fence-skip branch

**File:** `.claude/scripts/check-research-corpus.sh:378-385`, `:1710-1716`
**Issue:**
- **Covered branches.** S28 covers a missing or unregistered anchor, S29 a missing heading, and S30 a duplicate.
- **Wrong-hub branch.** No case puts a registered anchor exactly once in the wrong hub. If the `rel != hub` branch were deleted, every self-test case would still pass.
- **Fence branch.** No case puts an anchor line inside a code fence, so a regression that stopped skipping fenced lines would go unseen.
- **Why it matters.** The gate's own pitfall rule is that every claim it makes must be shown able to fail. These two branches are claims in the CHECK 13 header with no negative control.

**Fix:**
- Add an S31 that moves `<a id="lic-pwyw"></a>` and its heading into `host-format-quirks.md`, so the anchor appears once but in the wrong file.
- Add an S32 that wraps one registered anchor line in a fence. It should fail as "found 0 time(s)".

### IN-07: CHECK 13 scans for fences from line 1, but the lint starts after the frontmatter

**File:** `.claude/scripts/check-research-corpus.sh:1688-1703`
**Issue:**
- **The mismatch.** The comment says fences "follow the lint's opener". `DocModel._map_fences` (`research-lint.py:751-767`) starts at `body_start`, after the closing `---` of the frontmatter. CHECK 13 starts at line 1.
- **Effect.** A frontmatter value that begins with three backticks or tildes would open a fence in CHECK 13 but not in the lint. Every anchor after it would then be skipped and reported as missing.
- **Likelihood.** This cannot happen in today's corpus.

**Fix:** Skip the frontmatter block before scanning: find the closing `---` when line 1 is `---`, and start `i` after it. Alternatively, import the lint's `DocModel` so the two can never drift.

### IN-08: rt-setlatency-outside-processor marks plugins "fixed" that never had the defect

**File:** `research/juce8-realtime-safety-traps.md:133-140`
**Issue:**
- **What the rows are.** The prose says no helper class ever calls `setLatencySamples()`. The four rows are owners whose voice helper already returns its latency to the processor, so they are examples of the right pattern.
- **Status misuse.** Every other matrix in the hub uses `fixed` for a defect that was fixed (line 43: "`fixed` needs the fix visible in source"). Here `fixed` / `unrecorded` will make Phase 33's coverage audit look for fixes that never happened.

**Fix:** Use a distinct status such as `n/a (pattern correct)`. Or drop the table and keep the prose sentence plus the four evidence paths.

---

_Reviewed: 2026-11-18_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
