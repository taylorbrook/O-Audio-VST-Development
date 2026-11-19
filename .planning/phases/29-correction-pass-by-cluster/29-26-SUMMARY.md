---
phase: 29-correction-pass-by-cluster
plan: 26
subsystem: research-corpus
tags: [research, gap-closure, microtonality, vocoder, as-built, multichannel, juce-8.0.15]
status: complete

requires:
  - phase: 29-19
    provides: "microtonality-implementation-juce at as-built-noted, with the §4.4 vocoder callout and the As Built table"
  - phase: 29-16
    provides: "juce8-multichannel-spatial-audio at status current, stamped 8.0.15"
  - phase: 29-24
    provides: "wave-3 close; 29-VERIFICATION.md gap 'every doc tells the truth' (WR-06, WR-08, WR-09)"
provides:
  - "MicrotonalVocoder::process() (microtonality §4.4) bounded by min(carriers, envelopes), silence with no carriers; behaviour-proven against JUCE 8.0.15"
  - "Voice-allocation As Built row: WtSynthesiser.h ships in O-simpleWavetable only; O-GranulatorInstrument ports the policy into VoiceAllocator.h"
  - "Multichannel Sources block cites repo-relative 8.0.15 JUCE paths (0 absolute home paths)"
  - "Scratch harness h26 (check.sh case voc) - never committed"
affects: [29-27, 29-28]

actuals:
  tokens: 590
  tasks: 3
  commits: 3
plan_head_before: be9dbdba981418ddedf2349126c4785b962bc944
plan_head_after: 0feebe0b7e5d70e890ea9e73bacb9ce594a4dc3c

tech-stack:
  added: []
  patterns:
    - "Loop bound for paired vectors sized by different setters: std::min of the two sizes, and an explicit 0.0f return when the bound is 0"
    - "Bit-identity proof that a bound changes nothing where the old code was right: FNV-1a over the output float bit patterns, fixed vs pre-gap build, same seeded juce::Random"
    - "JUCE source citations in research docs are repo-relative from modules/, checked against ~/JUCE at the pin"

key-files:
  created:
    - .planning/phases/29-correction-pass-by-cluster/29-26-SUMMARY.md
  modified:
    - research/microtonality-implementation-juce.md
    - research/juce8-multichannel-spatial-audio.md

key-decisions:
  - "voc-fewer is proven by checksum equality with the pre-gap class, whose formula (first N carriers in setter order, divided by N) is already correct when carriers <= bands"
  - "The WR-09 As Built cell states explicitly that O-GranulatorInstrument ships no copy of WtSynthesiser.h, rather than leaving its file slot blank; as-of sha 05ac0a9b (HEAD when the facts were derived)"

requirements-completed: [FIX-01, FIX-02, FIX-05, STAT-01]

coverage:
  - deliverable: "WR-06 vocoder reads only existing envelopes"
    human_judgment: false
    verification:
      - kind: command
        ref: "h26/check.sh voc on HEAD 0feebe0b: PASS voc-more, voc-zero, voc-matched, voc-fewer; NEGCTL-CONFIRMED voc-more (exit 133), voc-zero (NaN)"
        status: pass
  - deliverable: "WR-09 voice-allocation As Built row"
    human_judgment: false
    verification:
      - kind: command
        ref: "grep/git ls-files triple prints '1 0 1'; 29-gate.py --plan 29-19 -> SUMMARY plan=29-19 docs=4 fails=0"
        status: pass
  - deliverable: "WR-08 multichannel Sources paths"
    human_judgment: false
    verification:
      - kind: command
        ref: "grep -c /Users/ -> 0; path check 'paths 7 missing [] source lines 7'; 29-gate.py --plan 29-16 -> docs=5 fails=0; test-phase29-corrections.sh -> PASS"
        status: pass

duration: 3 min
completed: 2026-11-19
---

# Phase 29 Plan 26: Vocoder bound, voice-allocation As Built row, multichannel JUCE paths Summary

**MicrotonalVocoder::process() now loops over min(carriers, envelopes) and returns 0.0f with no carriers (8-over-4 stays finite, was a hardened-mode trap; 0 carriers return 0, was NaN; 4-over-4 bit-identical to before), the As Built row no longer claims WtSynthesiser.h ships in O-GranulatorInstrument, and the multichannel Sources block cites seven repo-relative paths that all exist in JUCE 8.0.15.**

## Performance

- **Duration:** about 3 min of execution (harness start 2026-11-19T07:18:43Z, last task commit 07:21Z)
- **Tasks:** 3 / 3
- **Files modified:** 2 docs

## Accomplishments

- WR-06: `process()` computes `const size_t n = std::min(carrierFrequencies.size(), envelopes.size());` with a one-line comment (one analysis band per carrier, extra carriers stay silent), loops `i < n`, returns `n > 0 ? output / static_cast<float>(n) : 0.0f`. The callout above the fence and the `analysisFilters` member are untouched (callout still within the lint caveat window). A plain `Corrected 2026-11-19:` paragraph follows the fence.
- WR-09: only the voice-allocation row's Shipped and Where-it-lives cells changed; Divergence and Open items cells, row count and row order unchanged; `## As Built` is still the last `##` heading and `Verified 2026-11-18 at `c451ee15`.` is unchanged.
- WR-08: the seven `- JUCE Source:` lines are repo-relative from `modules/`, same order; the AudioProcessor and VST3Common headers cite only `juce_audio_processors_headless/` with "(JUCE 8.0.15 moved it out of `juce_audio_processors`)", the form ambisonics-encoding-deep-dive uses. The VST3 channel-limit paragraph is byte-identical. This clears 7 of IN-01's 32 absolute home paths; the other 25 stay with 29-28.
- No frontmatter, `last_verified`, `juce_version`, status, banner or As Built `Verified` line changed in either doc (first diff hunks: microtonality line 1027, multichannel line 620).

## Task Commits

1. **Task 1 (tracer): WR-06 bound the vocoder carrier loop** - `05ac0a9b` (docs) - research/microtonality-implementation-juce.md only
2. **Task 2: WR-09 correct the voice-allocation As Built row** - `27923ee1` (docs) - research/microtonality-implementation-juce.md only
3. **Task 3: WR-08 cite JUCE 8.0.15 source paths** - `0feebe0b` (docs) - research/juce8-multichannel-spatial-audio.md only

Tracer gate: `check.sh voc` re-run on committed HEAD `05ac0a9b` passed (4 PASS, 2 NEGCTL-CONFIRMED) before task 2 started.

## Table B - run record (compiled and run, JUCE 8.0.15, 2026-11-19, libc++ hardened mode EXTENSIVE)

Final passing run on HEAD `0feebe0b7e5d70e890ea9e73bacb9ce594a4dc3c`; the fence sha256 of that run equals the sha256 `fence.py --sha` extracts from HEAD afterwards. Setup for every case: `prepare({48000, 512, 1}, {200, 400, 800, 1600})`; noise = `juce::Random(12345)`, `nextFloat()*2-1`, 4800 samples; checksum = FNV-1a 64 over the output float bit patterns. No stubs needed; the class compiles byte-identical as extracted.

| Doc | Locating token | Fix | Status | Measured | Fence sha256 at HEAD (= passing run) |
|-----|----------------|-----|--------|----------|--------------------------------------|
| microtonality-implementation-juce.md | `class MicrotonalVocoder {` | WR-06: loop bound `min(carriers, envelopes)`, 0.0f with no carriers | compiled and run (8.0.15, 2026-11-19) | voc-more (`setCarriersFromPitch(110, 8)`): 4800 samples, 0 non-finite, peak 0.042285528, exit 0; voc-zero: bits `00000000`; voc-matched ({220, 330, 440, 550}): checksum `a678e24888483c34` = base; voc-fewer ({220, 330}): 0 non-finite, peak 0.0418818481, checksum `af71d9b3dda123a2` = base | `af1c6388dae6c2ba26bf4ba412e366f75afe4082e659fd1922b14fff9362c32d` |

## Table N - negative controls (base `be9dbdba981418ddedf2349126c4785b962bc944`)

| Case | Base fence sha256 | Measured defect |
|------|-------------------|-----------------|
| voc-more | `521d2fbb35d90c7f67f5ebcb86e3e2aa4eec2c1bafdb80d2d3a054a1673a85df` | 8 carriers over 4 bands -> exit 133 (hardened `std::vector` subscript trap on `envelopes[4]`) |
| voc-zero | same | 0 carriers -> NaN (bits `7fc00000`) |

## Table C - caveat-downgraded lint findings in the microtonality guide (unchanged: 4; 0 error; warns only age-stale and juce-version-stale)

| Doc:line (HEAD) | Rule | Why the code is correct |
|-----------------|------|-------------------------|
| microtonality:357 | iir-default-ctor | `lowpassFilter` gets `ArrayCoefficients::makeLowPass` assigned (line 366) before its `prepare()` (368) |
| microtonality:629 | iir-default-ctor | `loopFilter` gets `makeLowPass` (639) before its `prepare()` (641) |
| microtonality:741 | iir-default-ctor | `bridgeFilter` / `nutFilter` seeded from the `lossFilter` low-pass (752) before `prepare()` (756) |
| microtonality:979 | iir-default-ctor | each `analysisFilters[i]` gets `makeBandPass` (992) before its `prepare()` (994), on the host thread in `prepare()` |

## RED output (before the edit, working tree = base text)

- `check.sh voc wt`: `FAIL voc-more nonfinite=none exit=133`, `FAIL voc-zero bits=7fc00000 exit=0`, `PASS voc-matched`, `PASS voc-fewer` (base already correct there), `NEGCTL-CONFIRMED voc-more base exit=133`, `NEGCTL-CONFIRMED voc-zero base NaN`

## WR-09 fact derivation (at `05ac0a9b`, all match `<gap_scope>`)

```
$ git ls-files | grep -i WtSynthesiser
plugins/O-simpleWavetable/.planning/stages/4-polish/research-probes/B/src-fix/WtSynthesiser.h
plugins/O-simpleWavetable/.planning/stages/4-polish/research-probes/B/undef/t_WtSynthesiser.cpp
plugins/O-simpleWavetable/Source/WtSynthesiser.h
$ git grep -n "struct VoiceAllocator" -- plugins/O-GranulatorInstrument/Source
plugins/O-GranulatorInstrument/Source/dsp/VoiceAllocator.h:99:    struct VoiceAllocator
$ git grep -n "kVoiceSlots *=" -- plugins/O-GranulatorInstrument/Source
plugins/O-GranulatorInstrument/Source/dsp/GiConstants.h:33:    inline constexpr int kVoiceSlots       = 20;   // <= 16 counted + 4 steal spares
$ CHANGELOG tops
## [1.3.2] - 2026-11-14        (O-GranulatorInstrument)
## [1.0.4] — 2026-10-19        (O-simpleWavetable)
```

Steal policy wording (oldest first, protect the lowest and highest held notes, prefer released voices) is taken from the VoiceAllocator.h header comment (lines 35-43). Verify triple: `1 0 1`.

## WR-08 path check (~/JUCE, JUCE_BUILDNUMBER 15, pin `.github/juce-version.txt` = 8.0.15)

```
EXISTS modules/juce_audio_basics/buffers/juce_AudioChannelSet.h
EXISTS modules/juce_audio_basics/buffers/juce_AudioChannelSet.cpp
EXISTS modules/juce_audio_processors_headless/processors/juce_AudioProcessor.h
EXISTS modules/juce_audio_processors_headless/format_types/juce_VST3Common.h
EXISTS modules/juce_audio_plugin_client/juce_audio_plugin_client_AAX.cpp
EXISTS modules/juce_audio_basics/native/juce_CoreAudioLayouts_mac.h
EXISTS modules/juce_dsp/processors/juce_Panner.h
MISSING modules/juce_audio_processors/processors/juce_AudioProcessor.h      (old citation)
MISSING modules/juce_audio_processors/format_types/juce_VST3Common.h        (old citation)
after edit: paths 7 missing [] source lines 7; grep -c /Users/ -> 0 (was 7)
```

## Verification

- `check.sh voc` on HEAD `0feebe0b`: exit 0, 4 PASS, 2 NEGCTL-CONFIRMED, 0 FAIL, 0 NEGCTL-MISSED
- awk count of `envelopes.size()` in the vocoder class: 1
- `29-gate.py --plan 29-19` -> `SUMMARY plan=29-19 docs=4 fails=0`; `--plan 29-16` -> `SUMMARY plan=29-16 docs=5 fails=0`
- `test-phase29-corrections.sh` last line `PASS` (SC3 content assertions intact; host-logic-7-1-device-order and host-logic-named-surround-formats links kept)
- As Built table: row count and order hash identical to base; `## As Built` last `##` heading (line 2415)

## Deviations from Plan

None - plan executed exactly as written.

## Known Stubs

None.

## Next Phase Readiness

29-27 and 29-28 can proceed; the remaining 25 IN-01 absolute paths are 29-28's.

## Self-Check: PASSED

- FOUND: research/microtonality-implementation-juce.md, research/juce8-multichannel-spatial-audio.md, this SUMMARY
- FOUND commits: 05ac0a9b, 27923ee1, 0feebe0b (ancestors of HEAD)
