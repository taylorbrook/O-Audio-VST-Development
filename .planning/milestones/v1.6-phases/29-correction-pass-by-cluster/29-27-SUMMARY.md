---
phase: 29-correction-pass-by-cluster
plan: 27
subsystem: research-corpus
tags: [juce-dsp-fft, upols, binaural, ambisonics, overlap-save, asan, gap-closure]

requires:
  - phase: 29-correction-pass-by-cluster
    provides: "29-18 binaural doc fixes (§6.3/§6.4 UPOLS packing, member work buffers) and the 29-25 harness recipe"
provides:
  - "Binaural UPOLS convolver (§6.3) sized to juce::nextPowerOfTwo (2 * blockSize), correct for any host block size"
  - "Bounded §6.3 filter load: at most blockSize + 1 taps per ear, asserted, no overrun"
  - "§4.6 snippet, §4.4 opening sentence and Appendix A row state the power-of-two FFT size"
affects: [29-28, 33]

actuals:
  tokens: 1977
  tasks: 2
  commits: 2
plan_head_before: a439fbb99e2aebbc0af5caa456e848f5761eaeb6
plan_head_after: 5352cda71eb5ff1a088a99279026811ffb0cf70f

tech-stack:
  added: []
  patterns:
    - "Scratch harness h27: three doc fences extracted byte-identical (fence.py), compiled against JUCE 8.0.15 with hardened libc++, run against direct convolution; base fences from git:<base.txt> as negative controls"

key-files:
  created:
    - .planning/phases/29-correction-pass-by-cluster/29-27-SUMMARY.md
  modified:
    - research/ambisonics-binaural-decoding-deep-dive.md

key-decisions:
  - "Filters longer than blockSize + 1 taps are cut (Release) and asserted (Debug), not supported: the doc points at the K-partition form of §4.2 instead of claiming the single-partition decoder handles them"
  - "§4.2 abstract algorithm keeps its generic 'length 2B' notation; only the JUCE-specific sizing (§4.4, §4.6, §6.3, Appendix A) changed"

requirements-completed: [FIX-01, FIX-05]

coverage:
  - id: D1
    description: "WR-07: §6.3 FFT sized to the next power of two at or above 2 * blockSize; convolution matches direct convolution at B = 256, 300, 480, 512"
    requirement: FIX-01
    verification:
      - kind: integration
        ref: "bash $S/h27/check.sh upols (HEAD 5352cda7)"
        status: pass
    human_judgment: false
  - id: D2
    description: "WR-07: §4.6 snippet FFT getSize() == nextPowerOfTwo(2B) >= 2B for B = 64..1024"
    requirement: FIX-05
    verification:
      - kind: integration
        ref: "bash $S/h27/check.sh fft46 (HEAD 5352cda7)"
        status: pass
    human_judgment: false
  - id: D3
    description: "IN-10: bounded §6.3 filter load (exact / cut / empty / overrun under ASan)"
    requirement: FIX-01
    verification:
      - kind: integration
        ref: "bash $S/h27/check.sh taps (HEAD 5352cda7)"
        status: pass
    human_judgment: false
  - id: D4
    description: "§4.4 and Appendix A prose: next power of two at or above 2 x blockSize; old forms gone; gate and lint unchanged"
    requirement: FIX-05
    verification:
      - kind: other
        ref: "grep counts 0,0,0,0,0 for the five old forms; 29-gate.py --plan 29-18 -> SUMMARY plan=29-18 docs=2 fails=0; research-lint caveat 4, error/warn 0"
        status: pass
    human_judgment: false

duration: 7min
completed: 2026-11-19
status: complete
---

# Phase 29 Plan 27: Binaural UPOLS FFT sizing and bounded filter load Summary

**The binaural UPOLS decoder now sizes its `juce::dsp::FFT` to `nextPowerOfTwo (2 * blockSize)` (exact order from `findHighestSetBit`) and copies at most blockSize + 1 taps per filter, so it matches direct convolution at 300- and 480-sample blocks (was off by 7.1 and 8.0) and can no longer overrun its work buffer.**

`$S` = `/private/tmp/claude-501/-Users-taylorbrook-Dev-VST-development/4b930e21-5a2d-4a0d-ae82-b75f8d016322/scratchpad/plan29gaps` (scratch only, nothing committed).

## Performance

- **Duration:** 7 min
- **Started:** 2026-11-19T07:23:50Z
- **Completed:** 2026-11-19T07:30:13Z
- **Tasks:** 2
- **Files modified:** 1

## Accomplishments

- §6.3 `prepareToPlay`: `fftSize = juce::nextPowerOfTwo (2 * blockSize)`, `fftOrder = juce::findHighestSetBit ((juce::uint32) fftSize)`; all buffers were already sized from `fftSize`, §6.4 unchanged.
- §6.3 filter load (IN-10): `jassert` both filters <= blockSize + 1 taps; `tapsLeft` / `tapsRight` bound each copy; right-ear `std::fill` starts at `tapsRight`.
- §4.6 snippet: `const int fftSize = juce::nextPowerOfTwo (2 * blockSize);` plus the exact order; comment says the 2B samples are zero-padded up to `getSize()`.
- §4.4 opening sentence and Appendix A row rewritten; §4.4 table (power-of-two block sizes) unchanged.
- Two `Corrected 2026-11-19:` paragraphs, each after the existing `Corrected 2026-11-18:` paragraph of its fence (§4.6, §6.3), with measured values.

## Task Commits

1. **Task 1: harness h27 end to end on §6.3 FFT sizing (WR-07 core)** - `b5bd443b` (docs)
2. **Task 2: IN-10 bounded filter load, §4.6 snippet, §4.4 and Appendix A** - `5352cda7` (docs)

## Table B: run record (compiled and run, JUCE 8.0.15, 2026-11-19, hardened libc++)

| Case | Fence (locating token) | Fix | Measured on HEAD 5352cda7 | Fence sha256 at HEAD (= passing run) |
|------|------------------------|-----|---------------------------|--------------------------------------|
| upols-256 | §6.3 `void BinauralAmbisonicsDecoder::prepareToPlay` (+ §6.2, §6.4) | WR-07 | fft 512, maxerr 1.44e-6 | 1d1e1eb2fcd47718d5b3633c1b4480d0b23065a6b91c009c574a87b0e00caf17 |
| upols-300 | same | WR-07 | fft 1024, maxerr 1.22e-6 | same |
| upols-480 | same | WR-07 | fft 1024, maxerr 1.52e-6 | same |
| upols-512 | same | WR-07 | fft 1024, maxerr 1.75e-6 | same |
| order (B=256, 480) | same | ordering edge | peakL 10, peakR 15, amp 1.0 at both | same |
| taps-exact | same | IN-10 | B=256, 257 taps, maxerr 1.66e-6 | same |
| taps-cut | same | IN-10 | B=256, 300 taps: err vs first 257 taps 1.82e-6 (vs all 300: 3.23, the cut is real) | same |
| taps-empty | same | IN-10 | zero-length filters: maxabs 0, nonfinite 0 | same |
| taps-overrun | same | IN-10 | 1029 taps (2 * 512 + 5): ASan clean, exit 0 | same |
| fft46 x7 | §4.6 `JUCE FFT usage for manual UPOLS` | WR-07 | getSize 128 / 256 / 512 / 1024 / 1024 / 1024 / 2048 at B = 64 / 128 / 256 / 300 / 480 / 512 / 1024 | 473edc455d5061a33902ac14b52a7a001ff7f3cea2bf0f189d253b371b33ea26 |

Unchanged fences used by the harness: §6.2 `class BinauralAmbisonicsDecoder` a5d42eafdcc9ec4dea24d80fc1b2ea1d3bc0936fa16ef862a18007091e0b2ade, §6.4 `void BinauralAmbisonicsDecoder::processBlock` c9b866719d5df385cb8ede30715c6502692529ef973d135207f443e5be407eb1 (both equal at base and HEAD). Full record: `$S/h27/fence-sha.txt`.

## Table N: negative controls (base e86cf43e)

| Case | Base fence sha256 | Measured defect |
|------|-------------------|-----------------|
| upols-300 | §6.3 fc573314b09e1808629151051d0836bb4bc68825539714dcd8e6b37f62505ee7 | fftSize 600 (512-point FFT), maxerr 7.12 |
| upols-480 | same | fftSize 960 (512-point FFT), maxerr 8.02 |
| upols-256 / 512 (CONTROL) | same | exact: 1.44e-6 / 1.75e-6 (power-of-two blocks were never affected) |
| fft46-300 | §4.6 6d4017b71f42f7596cc2e4f6495afce5b4517cf32d4159a05ecfecb942571aa8 | getSize 512 < 600 |
| taps-overrun | §6.3 fc573314... | AddressSanitizer: heap-buffer-overflow |
| taps-cut (info) | §6.3 fc573314... | uncut 300 taps: off by 3.23 vs the first 257 taps, 3.53 vs all 300 (time aliasing) |

RED runs before each edit: `$S/h27/red-upols.txt` (FAIL upols-300 / 480), `$S/h27/red-fft46.txt` (FAIL fft46-300), `$S/h27/red-taps.txt` (FAIL taps-cut, FAIL taps-overrun).

**ASan availability:** available. Both ASan binaries ran to completion within the 60 s watchdog (Apple clang, macOS 26); no SKIP.

## Table C: caveat-downgraded lint findings (4, unchanged; 0 error, 0 warn)

| Line | Rule | Why the code is correct |
|------|------|-------------------------|
| 1409 | setlatency-outside-processor | The call sits in the processor's own `prepareToPlay()` override (§6.5 processor fence), which is an AudioProcessor; the decoder helper only returns the value. |
| 1495 | iir-default-ctor | Prose bullet: it tells the reader to seed real second-order coefficients before `prepare()` and links rt-iir-default-ctor. |
| 1567 | iir-default-ctor | Comment above the biquad array states each section is seeded with second-order coefficients before `prepare()` (29-18 fix, run-verified order 2). |
| 1571 | iir-default-ctor | The `biquads[16][2][8]` member itself; seeded in `prepare()` above before `IIR::Filter::prepare` (order 2 after prepare and after a block, 29-18 run). |

## Files Created/Modified

- `research/ambisonics-binaural-decoding-deep-dive.md` - §4.4 sentence, §4.6 fence + Corrected note, §6.3 fence (FFT size, bounded load) + Corrected note, Appendix A row. Frontmatter byte-identical to base; status / last_verified / juce_version / summary untouched (D-14).

## Decisions Made

- Longer-than-blockSize+1 filters are cut and asserted, with the doc pointing at the K-partition form of §4.2; implementing K partitions in §6.4 is new design, not a gap fix.
- §4.2's abstract algorithm keeps "length 2B" (generic FFT notation, not a `juce::dsp::FFT` claim).

## Deviations from Plan

None - plan executed exactly as written. Harness detail beyond the plan text: `order` also runs at B = 256 (the plan names 480 "as at 256"), and an informational `taps-cut` base line is printed.

## Issues Encountered

- Another session committed `a439fbb9` (O-simpleDrumMachine, not this doc) between base capture and the first task commit; the P1 foreign-edit check stayed clean and the plan ledger starts at `a439fbb9`, so `commits: 2` counts only this plan's commits.

## Verification

- `for c in upols fft46 taps; do bash $S/h27/check.sh $c; done` on HEAD 5352cda7: all exit 0, no FAIL / NEGCTL-MISSED.
- Old-form greps: `static_cast<int>(std::log2(fftSize))` 0, `fftSize = blockSize * 2;` 0, `roundToInt (std::log2 (2 * blockSize))` 0, `must be exactly 2 * blockSize` 0, `| FFT size for UPOLS | 2 x blockSize |` 0.
- `29-gate.py --plan 29-18`: `SUMMARY plan=29-18 docs=2 fails=0`.
- Lint: caveat 4, error/warn 0.

## Next Phase Readiness

- 29-28 can re-extract the same locating tokens from HEAD; all four (`class BinauralAmbisonicsDecoder`, the two member definitions, `JUCE FFT usage for manual UPOLS`) are unchanged.
- Nothing left uncommitted from this plan; harness files stay in `$S/h27`.

## Self-Check: PASSED

- FOUND: research/ambisonics-binaural-decoding-deep-dive.md
- FOUND: b5bd443b (ancestor of HEAD)
- FOUND: 5352cda7 (ancestor of HEAD)

---
*Phase: 29-correction-pass-by-cluster*
*Completed: 2026-11-19*
