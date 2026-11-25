---
phase: 29-correction-pass-by-cluster
plan: 25
subsystem: research-corpus
tags: [research, gap-closure, delay, dynamics, delayline, lfo, look-ahead, juce-8.0.15]
status: complete

requires:
  - phase: 29-03
    provides: "delay-effects-comprehensive-guide and dynamics-processing-compression-limiting at status current, stamped 8.0.15"
  - phase: 29-24
    provides: "wave-3 close; 29-VERIFICATION.md gap 'every doc tells the truth' (WR-04, WR-05, IN-09)"
provides:
  - "BBDDelay (delay guide §7.3) sizes its DelayLine to one second before prepare(); behaviour-proven (4800 -> 4801, 48000 -> 48001)"
  - "TapeDelay (delay guide §15.3) with a bounded channel, advanceModulation() once per frame and process(AudioBuffer&) showing the calling order; behaviour-proven"
  - "LookAheadCompressor (dynamics guide §9.1) keeps at least one look-ahead slot; behaviour-proven"
  - "Scratch harness h25 (check.sh cases bbd, tape, look) - never committed"
affects: [29-26, 29-27, 29-28]

actuals:
  tokens: 1381
  tasks: 3
  commits: 3
plan_head_before: a736cdf74b62b791e05e6cb59896b79d8c141cf8
plan_head_after: 25def2b6f726f517c9b076d4c80a02def729ef9e

tech-stack:
  added: []
  patterns:
    - "Gap-fix notes are plain `Corrected <date>:` paragraphs directly after the fence (the blockquote callouts above the fence stay for hub-anchored traps), so nothing is inserted between an rt-iir-default-ctor callout and its filter member"
    - "Per-channel processSample() helpers that own shared modulation state split the per-frame advance into its own member and show a samples-outer, channels-inner process() loop"
    - "Behaviour proof for a doc snippet: extract byte-identical from git:HEAD, stub undeclared helpers at file scope, build with libc++ hardened mode, run fixed and base (pre-gap sha) sides, record both fence sha256s"

key-files:
  created:
    - .planning/phases/29-correction-pass-by-cluster/29-25-SUMMARY.md
  modified:
    - research/delay-effects-comprehensive-guide.md
    - research/dynamics-processing-compression-limiting.md

key-decisions:
  - "BBD note states the measured peak as 4801 (one sample past the requested 4800) and attributes the extra sample to the anti-alias low-pass, which the base run also shows (max 2 -> peak 3)"
  - "TapeDelay::process() keeps the jmin(buffer channels, filter count) bound inline in the inner loop condition, as the plan specified; processSample() also guards so a direct caller cannot index past the arrays"

requirements-completed: [FIX-01]

coverage:
  - deliverable: "WR-04 BBDDelay sized before prepare"
    human_judgment: false
    verification:
      - kind: command
        ref: "h25/check.sh bbd (PASS bbd-delay 4801, PASS bbd-max 48001, NEGCTL-CONFIRMED base 3) on HEAD 25def2b6"
        status: pass
  - deliverable: "WR-05 TapeDelay bounded channel, LFOs once per frame"
    human_judgment: false
    verification:
      - kind: command
        ref: "h25/check.sh tape (PASS tape-lfo-rate, tape-lr-identical, tape-ch-guard; 3 NEGCTL-CONFIRMED) on HEAD 25def2b6"
        status: pass
  - deliverable: "IN-09 LookAheadCompressor keeps one slot"
    human_judgment: false
    verification:
      - kind: command
        ref: "h25/check.sh look (PASS look-zero, PASS look-5ms, NEGCTL-CONFIRMED look-zero exit 133) on HEAD 25def2b6"
        status: pass
  - deliverable: "No regression in the 29-03 doc gate"
    human_judgment: false
    verification:
      - kind: command
        ref: "29-gate.py --plan 29-03 -> SUMMARY plan=29-03 docs=3 fails=0"
        status: pass

duration: 6 min
completed: 2026-11-19
---

# Phase 29 Plan 25: Runtime defects in the delay and dynamics guides Summary

**BBDDelay now sizes its DelayLine to one second before prepare (4800-sample request peaks at 4801, was clamped to 3), TapeDelay bounds its channel and steps wow/flutter once per frame through a new advanceModulation()/process() pair, and LookAheadCompressor keeps one ring slot at 0 ms, each proven by running the committed text against JUCE 8.0.15 with a failing negative control on the pre-gap sha.**

## Performance

- **Duration:** about 6 min of execution (harness start 2026-11-19T07:11:30Z, last commit 07:16Z)
- **Tasks:** 3 / 3
- **Files modified:** 2 docs

## Accomplishments

- WR-04: one line in `BBDDelay::prepare()` (`setMaximumDelayInSamples((int) std::ceil(spec.sampleRate * 1.0))` before `delayLine.prepare(spec)`), plus a `Corrected 2026-11-19:` paragraph after the fence with the measured peaks.
- WR-05: `TapeDelay::processSample()` asserts and early-returns on a channel outside `lowpassFilters.size()`; the four LFO lines moved unchanged into `advanceModulation()`; new `process (juce::AudioBuffer<float>& buffer)` runs samples outer, channels inner (`jmin` with the filter count), then one LFO step. Nothing above `public:` moved.
- IN-09: `delaySamples = juce::jmax(1, ...)` in `LookAheadCompressor::prepare`, one line changed, plus a `Corrected 2026-11-19:` paragraph after the existing Note paragraph.
- No frontmatter, `last_verified`, `juce_version`, status or banner line changed (frontmatter byte-identical to base for both docs).

## Task Commits

1. **Task 1 (tracer): WR-04 BBDDelay sized before prepare** - `8c7d60c9` (docs) - research/delay-effects-comprehensive-guide.md only
2. **Task 2: WR-05 TapeDelay bounded channel, LFOs once per frame** - `1869415e` (docs) - research/delay-effects-comprehensive-guide.md only
3. **Task 3: IN-09 LookAheadCompressor keeps one slot** - `25def2b6` (docs) - research/dynamics-processing-compression-limiting.md only

Tracer gate: `check.sh bbd` re-run on committed HEAD `8c7d60c9` passed before task 2 started.

## Table B - run record (compiled and run, JUCE 8.0.15, 2026-11-19, libc++ hardened mode EXTENSIVE)

Final passing run on HEAD `25def2b6f726f517c9b076d4c80a02def729ef9e`; the fence sha256 of that run equals the sha256 extracted from HEAD by `fence.py --sha` afterwards.

| Doc | Locating token | Fix | Status | Measured | Fence sha256 at HEAD (= passing run) |
|-----|----------------|-----|--------|----------|--------------------------------------|
| delay-effects-comprehensive-guide.md | `class BBDDelay {` | WR-04: 1 s maximum set before `delayLine.prepare` | compiled and run (8.0.15, 2026-11-19) | 4800 req -> peak 4801; 48000 req -> peak 48001; exit 0 | `bb43e64c9fb4338136eb3622f94133242075520b5b856346ca645bd4dbbc9705` |
| delay-effects-comprehensive-guide.md | `class TapeDelay {` | WR-05: bounded channel, `advanceModulation()`, `process()` | compiled and run (8.0.15, 2026-11-19) | 12000 frames: wow 1.57072306 (pi/2), flutter 3.14116716 (pi); 48000 frames identical noise: max abs(L-R) 0 (max abs(L) 0.647); 3-ch prepare: ch 2 returns s = 0.5, exit 0 | `c1a44a070d7067cf91a90b59e00816ee25d2d2549a3d09bb0a3605ddca74913d` |
| dynamics-processing-compression-limiting.md | `class LookAheadCompressor` | IN-09: `jmax(1, ...)` | compiled and run (8.0.15, 2026-11-19) | 0 ms: look-ahead 1, impulse at 1, exit 0; 5 ms: look-ahead 240, impulse at 240 | `37f94497b6aed077d79966799feed5d96187a0cd95acc1ceef98a82c40aa9a90` |

Stubs used (file scope, snippet byte-identical): BBD `float delaySamples`, `float noiseAmount = 0`, identity `compress`/`expand`; look-ahead `EnvelopeDetector::process` = abs, `GainComputer::compute` = 0 dB. TapeDelay included under `#define class struct` (default-private members read for the phase assertions).

## Table N - negative controls (base `a736cdf74b62b791e05e6cb59896b79d8c141cf8`)

| Case | Base fence sha256 | Measured defect |
|------|-------------------|-----------------|
| bbd-delay | `a5a4c694c74ff3c319a7195feff361d372dfa5408eec3d8e2a322efc96ddd47e` | 4800 req -> peak 3 (clamped to the 2-sample max of a default DelayLine) |
| tape-lfo-rate | `2f5088c27473533b31c4e7af8ab3a043642e57974a0e73c58ad62cb88de65078` | per-channel driver, 12000 frames: wow 3.14142466, flutter 6.2822628 (2x rate) |
| tape-lr-identical | same | max abs(L-R) 0.460648358 |
| tape-ch-guard | same | `processSample(2, s)` -> exit 133 (hardened std::array trap) |
| look-zero | `9c7987dafe9947bd18587b0b4da2837ee06efe0807fe4ab603a9e38e8eaaaa05` | 0 ms -> look-ahead 0, exit 133 (empty-vector subscript) |

## Table C - caveat-downgraded lint findings (unchanged: delay 5, dynamics 5; 0 error, 0 warn)

| Doc:line (HEAD) | Rule | Why the code is correct |
|-----------------|------|-------------------------|
| delay:423 | iir-default-ctor | `antiAliasFilter` gets `ArrayCoefficients::makeLowPass` assigned in `prepare()` before its own `prepare()` |
| delay:1113 | iir-default-ctor | `feedbackFilters` seeded per channel in `prepareToPlay()` before `prepare()` (callout above the fence) |
| delay:1227 | iir-default-ctor | `lowpassFilters` seeded with `makeLowPass` in `TapeDelay::prepare()` before each `prepare()` |
| delay:1228 | iir-default-ctor | `headBumpFilters` seeded with `makePeakFilter` in `TapeDelay::prepare()` before each `prepare()` |
| delay:1379 | setlatency-outside-processor | call is inside `DelayProcessor : public juce::AudioProcessor::prepareToPlay` |
| dynamics:658 | setlatency-outside-processor | call is inside `LookAheadProcessor : public juce::AudioProcessor::prepareToPlay` |
| dynamics:856 | oversampler-no-chunk | `processSamplesUp(sub)` runs on a `jmin(maxBlock, ...)` sub-block inside the chunk loop |
| dynamics:895 | setlatency-outside-processor | call is inside `LimiterProcessor : public juce::AudioProcessor::prepareToPlay`, rounded with `roundToInt` |
| dynamics:1234 | setlatency-outside-processor | call is inside a `prepareToPlay(...) override`, the processor's own member |
| dynamics:1276 | oversampler-no-chunk | prose resource bullet that already tells the reader to chunk; no code |

## RED outputs (before each edit, working tree = base text)

- `check.sh bbd wt`: `FAIL bbd-delay peak=3`, `FAIL bbd-max peak=3`, `NEGCTL-CONFIRMED bbd-delay base peak=3`
- `check.sh tape wt`: fixed side did not compile (`no member named 'process' in 'TapeDelay'`) -> `FAIL tape-lfo-rate`, `FAIL tape-lr-identical`, `FAIL tape-ch-guard` (all `exit=compile-fail`); base controls confirmed as in Table N
- `check.sh look wt`: `FAIL look-zero lookahead=none impulse-at=none exit=133`, `PASS look-5ms lookahead=240 impulse-at=240`, `NEGCTL-CONFIRMED look-zero base exit=133`

## Verification

- `for c in bbd tape look; do check.sh $c; done` on HEAD `25def2b6`: all exit 0, 7 PASS, 5 NEGCTL-CONFIRMED, 0 FAIL, 0 NEGCTL-MISSED
- awk counts: `setMaximumDelayInSamples` in BBDDelay = 1; `advanceModulation` in TapeDelay = 2; `jmax` in LookAheadCompressor = 1
- `29-gate.py --plan 29-03` -> `SUMMARY plan=29-03 docs=3 fails=0`
- `git diff a736cdf7 --numstat -- research/dynamics-processing-compression-limiting.md` -> `3 1` (one changed line + note); frontmatter of both docs byte-identical to base

## Decisions Made

- Measured peaks are stated exactly (4801, 48001), not rounded to the request; the note says the extra sample comes from the anti-alias low-pass, consistent with the base run (2-sample max -> peak 3).
- The TapeDelay note gives both measured phases (wow 1.5707, flutter 3.1412) and the base wow (3.1414) since both came from the same harness.

## Deviations from Plan

None - plan executed exactly as written. (The harness path `$S` is the planning session's scratchpad named in the plan; the kit there was intact, so it was copied, not rebuilt.)

## Issues Encountered

None.

## Known Stubs

None in the docs. The BBD snippet still relies on the doc's undeclared helpers (`compress`, `expand`, `delaySamples`, `noiseAmount`), as 29-03 recorded and the plan's flagged assumptions keep out of scope; the new note names them as stubbed in the run. TapeDelay's `mixer` stays prepared and unused (out of scope, per plan).

## Next Phase Readiness

Ready for 29-26 / 29-27 (same harness recipe) and 29-28, which re-extracts the locating tokens `class BBDDelay {`, `class TapeDelay {`, `class LookAheadCompressor` (all unchanged) from HEAD.

## Self-Check: PASSED

- FOUND: research/delay-effects-comprehensive-guide.md, research/dynamics-processing-compression-limiting.md
- FOUND (ancestors of HEAD): 8c7d60c9, 1869415e, 25def2b6
- Each task commit names exactly one doc; no harness code, scratch output or home path committed
