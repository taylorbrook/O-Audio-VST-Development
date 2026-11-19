---
phase: 29-correction-pass-by-cluster
plan: 29
subsystem: research-corpus
tags: [research, juce-8.0.15, gap-closure, harness, negative-control, delay, dynamics, ambisonics]

requires:
  - phase: 29-correction-pass-by-cluster
    provides: "29-25..29-28 gap fixes and the 29-GAPS-REVIEW.md findings GWR-01..GWR-07"
provides:
  - "GWR-06 closed: no research doc credits JUCE 8.0.15 with the headless module; three Sources lines attribute it to 8.0.11"
  - "Committed GWR-06 assertion with pre-fix-blob negative controls in test-phase29-corrections.sh"
  - "GWR-01: TapeDelay bounded by the prepared channel count (delay guide 15.3)"
  - "GWR-04: LookAheadCompressor (9.1) and CustomCompressor (14.1) assign their look-ahead ring in prepare()"
  - "GWR-02 / GWR-05: binaural decoder block size clamped to at least 1 (6.3 and 4.6); overlap-save history cleared on prepare"
affects: [29-30, phase-33-close-out]

actuals:
  tokens: 2000
  tasks: 3
  commits: 6
plan_head_before: f5e443493da0ceb2f3dba7b0eb3ec6b68792ab1e
plan_head_after: 2f2e7f6b472787f3351b8028491a8b59416f5348

tech-stack:
  added: []
  patterns:
    - "Committed doc assertion with a negative control that reads the pre-fix blob via git show <fix>^:<doc>"
    - "Scratch harness check.sh per case: fixed text vs base text, PASS/FAIL + NEGCTL-CONFIRMED/MISSED, fence sha256 ledger"

key-files:
  created: []
  modified:
    - research/juce8-multichannel-spatial-audio.md
    - research/ambisonics-encoding-deep-dive.md
    - .claude/scripts/tests/test-phase29-corrections.sh
    - research/delay-effects-comprehensive-guide.md
    - research/dynamics-processing-compression-limiting.md
    - research/ambisonics-binaural-decoding-deep-dive.md

key-decisions:
  - "GWR-06 version is 8.0.11, read from ~/JUCE/CHANGE_LIST.md only (28 D-16); the public-tag corroboration stays out of the docs"
  - "GWR-04 fixed in both named classes (9.1 and 14.1), including the 14.1 0 ms-after-positive defect, because the review text names both"
  - "cc-zero-after-5ms measures the impulse delay after a 500-sample silent flush, so the stale-ring defect (tested by cc-reprep) cannot mask the still-active-ring defect"

patterns-established:
  - "Gap fix = doc edit + Corrected note with harness-measured values + negative control on the pre-fix text"

requirements-completed: [FIX-01, FIX-02, FIX-05]

coverage:
  - id: D1
    description: "GWR-06: three Sources lines attribute juce_audio_processors_headless to JUCE 8.0.11; no research doc carries the 8.0.15 move claim"
    requirement: FIX-02
    verification:
      - kind: unit
        ref: ".claude/scripts/tests/test-phase29-corrections.sh#GWR-06 (2 cases + 2 NEGCTL gwr-06)"
        status: pass
      - kind: other
        ref: "git grep -c '8[.]0[.]15 moved it' -- research  -> 0"
        status: pass
    human_judgment: false
  - id: D2
    description: "GWR-01: TapeDelay bounds processSample()/process() by preparedChannels"
    requirement: FIX-01
    verification:
      - kind: integration
        ref: "scratch h29 check.sh tape-mono (tape-mono, tape-stereo, tape-ch3, NEGCTL base exit 133) on HEAD 2f2e7f6b"
        status: pass
    human_judgment: false
  - id: D3
    description: "GWR-04: look-ahead rings in 9.1 and 14.1 assigned (sized and cleared) on every prepare; 14.1 empty at 0 ms"
    requirement: FIX-01
    verification:
      - kind: integration
        ref: "scratch h29 check.sh look-reprep and cc-reprep on HEAD 2f2e7f6b"
        status: pass
    human_judgment: false
  - id: D4
    description: "GWR-02 / GWR-05: binaural block size at least 1 (6.3, 4.6); history cleared on prepareToPlay"
    requirement: FIX-01
    verification:
      - kind: integration
        ref: "scratch h29 check.sh bin-zero, fft46-zero, bin-reprep on HEAD 2f2e7f6b"
        status: pass
    human_judgment: false
  - id: D5
    description: "No frontmatter / stamp / banner change; shared index untouched; gates and lint counts unchanged"
    requirement: FIX-05
    verification:
      - kind: other
        ref: "29-gate.py --plan 29-16 / 29-18 / 29-03 fails=0; check-research-corpus.sh PASS; git status .claude/resource-index.json empty"
        status: pass
    human_judgment: false

duration: 13min
completed: 2026-11-19
status: complete
---

# Phase 29 Plan 29: Gap Closure 2 (GWR-06 + GWR-01/02/04/05) Summary

**GWR-06 corrected to "since the module was added in JUCE 8.0.11" on three Sources lines with a committed, negative-controlled assertion; TapeDelay bounded by its prepared channel count, both look-ahead rings and the binaural overlap-save history cleared on every prepare, and the binaural block size clamped to at least 1, each run against JUCE 8.0.15 with a failing control on the pre-fix text.**

## Performance

- **Duration:** about 13 min (wall clock 18:17:51Z to 18:31Z)
- **Started:** 2026-11-19T18:17:51Z
- **Completed:** 2026-11-19
- **Tasks:** 3 (1 tracer, 2 TDD)
- **Files modified:** 6

## Accomplishments

- GWR-06 (the recorded gap) closed: 0 lines in research/ carry the 8.0.15 move attribution (3 at base `da646617`); both spatial docs say "since the module was added in JUCE 8.0.11"; the multichannel VST3Common line ends "(same module)". Only the parentheticals changed; the backticked paths are byte-identical and exist under `~/JUCE`.
- `test-phase29-corrections.sh` carries two `GWR-06` cases over all 107 `research/**/*.md` files (root README included) and two negative controls that run the same predicates on `git show <fix>^:<doc>` and must fail. Every one of the 45 earlier PASS lines still prints; the script ends `PASS` (49 PASS lines).
- GWR-01, GWR-04 (both classes), GWR-02 (6.3 and 4.6) and GWR-05 fixed with five `Corrected 2026-11-19:` notes, values taken from the h29 runs on the committed text.

## GWR-06 evidence

`~/JUCE/CHANGE_LIST.md` (JUCE_BUILDNUMBER 15, `.github/juce-version.txt` 8.0.15), re-read before editing:

```
## Version 8.0.15
  - Fixed the behaviour of loadFromHexString
  - Fixed multiple Windows GUI scaling issues
  - Updated Oboe to 1.10.0
  - Improved handling of OpenGL textures
  - Fixed a DropShadow issue with a tiny radius

## Version 8.0.11
  ...
  - Added a new juce_audio_processors_headless module
```

Both headers exist at `~/JUCE/modules/juce_audio_processors_headless/processors/juce_AudioProcessor.h` and `.../format_types/juce_VST3Common.h`.

RED (script run with the GWR-06 cases added, docs still equal to HEAD `da646617`):

```
FAIL GWR-06 no research doc credits JUCE 8.0.15 with the headless module move  ['research/ambisonics-encoding-deep-dive.md', 'research/juce8-multichannel-spatial-audio.md']
FAIL GWR-06 both spatial docs attribute the headless module to JUCE 8.0.11  ["research/juce8-multichannel-spatial-audio.md: no 'since the module was added in JUCE 8.0.11'", ...VST3Common Sources line...]
FAILED: 2 assertion(s)
```

Semantic assessment: the two target assertions fail on their planned predicates (the false attribution present, the 8.0.11 attribution absent); no other line failed.

GREEN (committed text, HEAD after `76636742`):

```
PASS GWR-06 no research doc credits JUCE 8.0.15 with the headless module move
PASS GWR-06 both spatial docs attribute the headless module to JUCE 8.0.11
PASS NEGCTL gwr-06: pre-fix blob of research/juce8-multichannel-spatial-audio.md (102f7d5a^) is detected
PASS NEGCTL gwr-06: pre-fix blob of research/ambisonics-encoding-deep-dive.md (198a515b^) is detected
PASS
```

## Table B: run record (h29, compiled and run against JUCE 8.0.15, 2026-11-19)

Hardened libc++ (`_LIBCPP_HARDENING_MODE_EXTENSIVE`) in every test unit; `tape-mono` also links the hardened juce_dsp unit. Doc text extracted byte-identical by `fence.py`; all six cases exit 0 on HEAD `2f2e7f6b`.

| Doc | Locating token | Fix | Status | Measured (HEAD) | Fence sha256 at HEAD (= passing run) |
|-----|----------------|-----|--------|-----------------|--------------------------------------|
| delay 15.3 | `class TapeDelay {` | GWR-01 preparedChannels | compiled and run (8.0.15, 2026-11-19) | mono prep + 2-ch buffer: exit 0, ch1 max abs(out-in) = 0, ch0 0.4998; stereo checksum 7a83bc47b8448383 = base; 3 ch prepared: processSample(2, 0.5) -> 0.5 | 477eb72d89a726373d0e1f296e512f18816a88b4e3c22d096c8dc7f05627d903 |
| dynamics 9.1 | `class LookAheadCompressor` | GWR-04 assign | compiled and run (8.0.15, 2026-11-19) | 5 ms run, 5 ms re-prepare: 240 zeros (max abs 0); 5 then 2 ms: 96 zeros; single 0 ms: lah 1, impulse at 1; single 5 ms: lah 240, impulse at 240 | 48c158dd3b0a842585364339a88d60a39a203db2643b3b637255d7a0ee8f4c0b |
| dynamics 14.1 | `class CustomCompressor` | GWR-04 sibling, 0 ms empty ring | compiled and run (8.0.15, 2026-11-19) | 5 ms run, re-prepare: 240 zeros; 5 ms run then 0 ms prepare: impulse at 0; fresh 5 ms: impulse at 240 | f639266c22687cbe1c1a8be9ab92eb11f20fa05bc09a6938510678f3cbf95512 |
| binaural 6.3 | `void BinauralAmbisonicsDecoder::prepareToPlay` | GWR-02 jmax(1), GWR-05 assign | compiled and run (8.0.15, 2026-11-19) | prepareToPlay(48000, 0): block 1, fft 2, exit 0, 8 one-sample blocks vs direct 2-tap max err 4.08e-8; prepareToPlay(48000, 1) same; re-prepare 256->256 and 256->480: silent block max abs 0; fresh 256 / 480 vs direct 1.46e-6 / 1.7e-6 | 973f0811bfd18c74bb67f7071bf8c52f76b05f5df3898737cd036563e757fefb |
| binaural 6.2 / 6.4 | `class BinauralAmbisonicsDecoder` / `void BinauralAmbisonicsDecoder::processBlock` | unchanged (compiled with 6.3) | compiled and run | as above | a5d42eafdcc9ec4dea24d80fc1b2ea1d3bc0936fa16ef862a18007091e0b2ade / c9b866719d5df385cb8ede30715c6502692529ef973d135207f443e5be407eb1 (= base) |
| binaural 4.6 | `JUCE FFT usage for manual UPOLS` | GWR-02 jmax(1) | compiled and run (8.0.15, 2026-11-19) | block 0: getSize 2; 64..1024: 128 256 512 1024 1024 1024 2048 | ecea6519083daba850f17dcc738af8ddab29f83c7fc9a12aaf5e2b0902e9277e |

RED (fixed side read from the working tree before any code-doc edit, so it equals the base text): `tape-mono` FAIL exit 133; `look-reprep` FAIL stale 0.5 (both variants); `cc-reprep` FAIL stale 0.00999999978, `cc-zero-after-5ms` FAIL delay 240; `bin-zero` FAIL exit 138; `fft46-zero` FAIL exit 138; `bin-reprep` FAIL stale 4.136 (256) and 6.6e-7 (480). Adjacency cases (tape-stereo, tape-ch3, look-zero, look-5ms, cc-5ms, bin-one, fft46-sizes, upols-fresh-256/480) already passed on the base text, as intended.

## Table N: negative controls (base `da646617`, pre-fix text)

| Case | Measured defect on base |
|------|-------------------------|
| tape-mono | exit 133 (hardened bounds trap: channel 1 of a one-channel DelayLine) |
| look-reprep | first 240 outputs for silence: max abs 0.5 (stale) |
| look-reprep-smaller | first 96 outputs: max abs 0.5 |
| cc-reprep | first 240 outputs: max abs 0.00999999978 |
| cc-zero-after-5ms | impulse delayed by 240 (old ring still active at 0 ms) |
| cc-5ms (CONTROL) | 240, unchanged |
| bin-zero | exit 138 (bus error) |
| fft46-zero | no size printed, exit 138 / 139 across runs |
| bin-reprep | silent block after re-prepare: max abs 4.136 |
| bin-reprep-480 | max abs 6.6e-7 (see note below) |
| GWR-06 | both pre-fix blobs (`102f7d5a^`, `198a515b^`) fail predicates A and B |

Note on bin-reprep-480: with 200-tap filters the 256 retained history samples fall outside the filter's reach at B = 480, so the base value there is FFT round-off leakage from the stale data, not a full stale replay. The 256 -> 256 case (4.136) is the substantive control; the 480 case still separates exactly 0 from non-zero.

## Table R: regression re-run (copies of O/h25 and O/h27 into $S/r25, $S/r27; base shas unchanged: a736cdf7, e86cf43e)

| Harness | Case | Result on HEAD 2f2e7f6b |
|---------|------|-------------------------|
| r25 | bbd | PASS bbd-delay 4801, bbd-max 48001; NEGCTL-CONFIRMED base peak 3 |
| r25 | tape | PASS tape-lfo-rate (1.5707 / 3.1412), tape-lr-identical (0), tape-ch-guard (0.5); NEGCTL-CONFIRMED x3 (2x rate, L-R 0.46, exit 133) |
| r25 | look | PASS look-zero (1 / 1), look-5ms (240 / 240); NEGCTL-CONFIRMED base exit 133 |
| r27 | upols | PASS 256 / 300 / 480 / 512 (max err <= 1.75e-6), order B=256 and 480 (10 / 15); NEGCTL-CONFIRMED 300 (7.12), 480 (8.02); CONTROL 256, 512 |
| r27 | fft46 | PASS 64..1024; NEGCTL-CONFIRMED base 300 -> 512 |
| r27 | taps | PASS exact 1.66e-6, cut 1.82e-6, empty 0, overrun ASan clean; NEGCTL-CONFIRMED base heap-buffer-overflow |

## Table C: caveat-downgraded lint findings (unchanged counts, 0 error, 0 warn per touched doc)

| Doc | Count | Lines (rule) |
|-----|-------|--------------|
| delay-effects-comprehensive-guide | 5 (was 5) | 423, 1113, 1227, 1228 (iir-default-ctor); 1384 (setlatency-outside-processor) |
| dynamics-processing-compression-limiting | 5 (was 5) | 658, 897, 1238 (setlatency-outside-processor); 858, 1280 (oversampler-no-chunk) |
| ambisonics-binaural-decoding-deep-dive | 4 (was 4) | 1413 (setlatency-outside-processor); 1499, 1571, 1575 (iir-default-ctor) |
| juce8-multichannel-spatial-audio | 0 | none |
| ambisonics-encoding-deep-dive | 0 | none |

The TapeDelay filter members (1227, 1228) keep their distance to the rt-iir-default-ctor callout: the only line added above `public:` is the member below `double sampleRate;`. `29-gate.py --plan 29-03` prints `SUMMARY plan=29-03 docs=3 fails=0`, `--plan 29-16` `docs=5 fails=0`, `--plan 29-18` `docs=2 fails=0`.

## Task Commits

1. **Task 1 (tracer): GWR-06**
   - `102f7d5a` docs(29-29): juce8-multichannel-spatial-audio - attribute the headless module to JUCE 8.0.11 (GWR-06)
   - `198a515b` docs(29-29): ambisonics-encoding-deep-dive - attribute the headless module to JUCE 8.0.11 (GWR-06)
   - `76636742` test(29-29): assert no research doc credits JUCE 8.0.15 with the headless move (GWR-06)
2. **Task 2: GWR-01, GWR-04**
   - `916a09d3` docs(29-29): delay-effects-comprehensive-guide - bound TapeDelay by the prepared channel count (GWR-01)
   - `315e8ac9` docs(29-29): dynamics-processing-compression-limiting - clear the look-ahead rings on every prepare (GWR-04)
3. **Task 3: GWR-02, GWR-05**
   - `2f2e7f6b` docs(29-29): ambisonics-binaural-decoding-deep-dive - block size at least 1, clear the history on prepare (GWR-02, GWR-05)

Each commit names one path. An unrelated session committed `f5e44349` (O-simpleDrumMachine plan) between this plan's base and its first commit; it touches only `plugins/O-simpleDrumMachine/`, so the plan ledger starts at `f5e44349` and the doc base text stays `da646617`.

## Files Created/Modified

- `research/juce8-multichannel-spatial-audio.md` - two Sources parentheticals (8.0.11 attribution, "(same module)")
- `research/ambisonics-encoding-deep-dive.md` - one Sources parenthetical (8.0.11 attribution)
- `.claude/scripts/tests/test-phase29-corrections.sh` - GWR-06 block: `blob()` helper, two cases, two pre-fix-blob negative controls
- `research/delay-effects-comprehensive-guide.md` - TapeDelay `preparedChannels` (member, prepare, jassert, early return, process) + Corrected note
- `research/dynamics-processing-compression-limiting.md` - `delayLine.assign` (9.1), six-line look-ahead block (14.1, same fence length 116) + two Corrected notes
- `research/ambisonics-binaural-decoding-deep-dive.md` - `jmax (1, samplesPerBlock)`, `prevInputBlocks[n].assign`, 4.6 `jmax (1, blockSize)` (fence lengths unchanged: 14 / 60 / 96 / 95) + two Corrected notes

## Decisions Made

- GWR-06 wording follows the review's fix text; the version comes from `~/JUCE/CHANGE_LIST.md` only. Neither 8.0.10 nor 8.0.12 appears in the corrected lines, and the 8.0.15 pin strings elsewhere in both docs are untouched.
- The §14.1 sibling was fixed in this plan because the GWR-04 text names it and its 0 ms defect (scope note for the user).

## Deviations from Plan

None in scope or files. Two harness-level details, recorded for the verifier:

- `cc-zero-after-5ms` flushes 500 silent samples after the 0 ms prepare before the impulse. Without the flush, the base class's stale 0.01 ring (the cc-reprep defect) would come out at sample 0 and hide the still-active ring; with it, the base delay of 240 is measured directly. Fixed side: 0.
- `bin-zero` also runs `prepareToPlay (48000, 1)` as `bin-one` (the block size one step above the failure, a must-have truth); it passes on both base and fixed text.

**Total deviations:** 0 auto-fixed. **Impact on plan:** none.

## Issues Encountered

- zsh's `$VAR:path` modifier swallowed one ad-hoc `git show $B:research/...` probe (known trap); re-run with `${B}`. No committed file affected.

## Observations for the user

1. `.planning/research/PITFALLS.md` line 40 still says "JUCE 8.0.15 moved `juce_AudioProcessor.h` into `juce_audio_processors_headless/processors/`", the origin of the GWR-06 wording. It is outside research/ and outside this gap, so it was not edited.
2. Class residuals the review did not name (resize-in-prepare sites, not edited here; 29-30 records them for Phase 33): delay guide `CircularDelayBuffer`, `DualBufferReverseDelay`, `SingleBufferReverseDelay`; dynamics `RMSDetector`.
3. Deferred findings untouched: GWR-03, GWR-07, GIN-01..04.

## Verification

- `git grep -c '8[.]0[.]15 moved it' -- research` sums to 0; both docs carry the 8.0.11 attribution once; 7 `- JUCE Source` lines in order, every cited path exists under `~/JUCE`.
- Frontmatter of all five docs byte-identical to `da646617`; `git status --porcelain -- .claude/resource-index.json` empty; `git grep -c /Users/` on the five docs 0 (base 0).
- `test-phase29-corrections.sh` PASS (49 PASS lines, all 45 earlier lines kept); `check-research-corpus.sh` PASS (104 docs, 104 indexed).
- All six h29 cases exit 0 on HEAD with every negative control NEGCTL-CONFIRMED; r25 / r27 cases PASS on HEAD.
- Requirements FIX-01, FIX-02, FIX-05 are shared with 29-30, so `requirements.ready-ids` holds them until 29-30's SUMMARY exists; they were not marked here.

## User Setup Required

None.

## Next Phase Readiness

Ready for 29-30 (gap-review dispositions, fix-text assertions, phase gates re-run).

## Self-Check: PASSED

- FOUND: all six modified files
- FOUND: 102f7d5a, 198a515b, 76636742, 916a09d3, 315e8ac9, 2f2e7f6b (ancestors of HEAD); no deletions in any commit

---
*Phase: 29-correction-pass-by-cluster*
*Completed: 2026-11-19*
