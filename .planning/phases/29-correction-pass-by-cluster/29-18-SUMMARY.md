---
phase: 29-correction-pass-by-cluster
plan: 18
subsystem: research-corpus
tags: [research, ambisonics, binaural, hoa3, upols, juce-dsp-fft, latency, iir-filter, juce-8.0.15]

requires:
  - phase: 29-01
    provides: "29-MANIFEST.md ownership, 29-FACT-HITS.tsv, 29-gate.py, cluster protocol P0-P12"
  - phase: 28-hub-docs
    provides: "rt-latency-override, rt-iir-default-ctor, rt-oversampler-no-chunk Right forms in juce8-realtime-safety-traps.md"
provides:
  - "ambisonics-encoding-deep-dive: JUCE 8.0.15 header (current claim), host-block clamp in §4.4 / §5.3, per-instance omni limiter with correct attack / release, planar bus write in the §3.7 usage pattern, vmlaq_f32 not fused, GrainPool facts at 3.6.0, JUCE-relative paths, shipped encoders named; current, stamped"
  - "ambisonics-binaural-decoding-deep-dive: latency reported by the processor with setLatencySamples() in prepareToPlay() (rt-latency-override callout), parametric biquads seeded before prepare() (rt-iir-default-ctor callout + prose rule), §6.3 / §6.4 UPOLS rewritten to the juce::dsp::FFT real-only contract and checked against direct convolution, libmysofa / SAF / Convolution facts corrected, shipped decoders named; current, stamped"
  - "29-18-FACT-CLASS.tsv (1 row) and link-requests-4c.md (no requests)"
affects: [29-24, phase-33]

actuals:
  tokens: 9900
  tasks: 2
  commits: 3
plan_head_before: c97991a0bb762da732fea9946203c5f160678717
plan_head_after: c22da272662a9052f659051557a1ba288e1105de

tech-stack:
  added: []
  patterns:
    - "A helper class with its own latency returns it under a different name (getConvolutionLatency()), and the processor reports it in prepareToPlay(); the corrected fence carries both halves so setlatency-outside-processor sees the AudioProcessor subclass"
    - "A third-party header that is not drop-in (SAF's wrapped mysofa.h) is compile-checked through a shim of its exact prototypes copied from the vendored file"

key-files:
  created:
    - .planning/phases/29-correction-pass-by-cluster/29-18-FACT-CLASS.tsv
    - .planning/phases/29-correction-pass-by-cluster/link-requests-4c.md
  modified:
    - research/ambisonics-encoding-deep-dive.md
    - research/ambisonics-binaural-decoding-deep-dive.md

key-decisions:
  - "Binaural §6.3 / §6.4 were fixed in place (D-01 rung 1), not replaced by a pointer: the defects were line-level misuses of the juce::dsp::FFT real-only contract, and the corrected decoder matches direct convolution to 1.4e-6; O-simpleAmbisonics' BinauralConvolver.h is named as the shipped, validated implementation"
  - "§6.5 now says why a plugin needs the fixed-partition form (one partition of latency, as O-simpleAmbisonics ships with 64 samples) and that §6.4's host-block form adds none but needs exact block sizes; the harness measured zero latency for §6.4, so reporting blockSize for it would have been wrong"
  - "The libmysofa delay unit was not settled: in the vendored copy the float call returns the file's Data.Delay values unscaled (mysofa_minphase is commented out in mysofa_open), so the doc's 'in samples' comment was replaced by what the code does, marked [UNVERIFIED], rather than by a confident 'seconds'"
  - "The O-simpleAmbisonics binaural leg (SADIE II KU100 MagLS, 64-sample UPOLS on juce::dsp::FFT, ShRotator.h) was cited as the better shipped reference than O-GrainScatter's 128-tap direct FIR (D-01 rung 2 pointer, plan allowed either)"

patterns-established:
  - "Oversized host block in a doc processBlock: clamp to the prepared buffers as the shipped plugin does (O-GrainScatter WR-07), silence the unprocessed tail, and link rt-oversampler-no-chunk for the split pattern; no Corrected callout because no hub entry covers it"

requirements-completed: [FIX-01, FIX-02, STAT-03]

coverage:
  - id: D1
    description: "Binaural doc reports latency with setLatencySamples() in prepareToPlay() under an rt-latency-override callout; no getLatencySamples() declaration remains"
    requirement: FIX-01
    verification:
      - kind: other
        ref: "grep -c 'int getLatencySamples() const' research/ambisonics-binaural-decoding-deep-dive.md -> 0; grep -c '#rt-latency-override)' -> 1"
        status: pass
      - kind: other
        ref: "scratch harness h18/binaural: ProcT::prepareToPlay(48000, 256) -> getLatencySamples() 256 (compiled 8.0.15)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Binaural §7.1 biquad array seeded before prepare(); backticked IIR::Filter prose states the seeding rule"
    requirement: FIX-01
    verification:
      - kind: other
        ref: "research-lint.py: iir-default-ctor findings 3 info (caveat), 0 warn; harness: all 256 sections order 2 after prepare() and after a block (default filter order 1)"
        status: pass
    human_judgment: false
  - id: D3
    description: "Binaural §6.3 / §6.4 UPOLS decoder follows the juce::dsp::FFT real-only contract and allocates nothing in processBlock"
    requirement: FIX-01
    verification:
      - kind: other
        ref: "harness h18/binaural: impulse at 10 -> L 10, R 15 (5-sample filter); random 200-tap filters x 16 ch x 2 ears, 8 blocks of 256 vs direct convolution: max err 1.44e-06"
        status: pass
    human_judgment: false
  - id: D4
    description: "Encoding doc: JUCE 8.0.4 header reclassified as current claim and fixed; oversized-host-block overrun and limiter defects fixed; stamped"
    requirement: FIX-02
    verification:
      - kind: other
        ref: "harness h18/e44_orig vs e44_fix under ASan, prepared 256, host 4096: original heap-buffer-overflow in AudioBuffer clear, corrected clean; Appendix B vectors reproduced to 4 decimals"
        status: pass
      - kind: other
        ref: "python3 .planning/phases/29-correction-pass-by-cluster/29-gate.py --plan 29-18 -> SUMMARY plan=29-18 docs=2 fails=0"
        status: pass
    human_judgment: false
  - id: D5
    description: "Both docs carry valid frontmatter with status current, stamped 2026-11-18 / 8.0.15"
    requirement: STAT-03
    verification:
      - kind: other
        ref: "29-gate.py G1 (validator), G3, G5 PASS on both docs"
        status: pass
    human_judgment: false

duration: 17min
completed: 2026-11-18
status: complete
---

# Phase 29 Plan 18: Cluster 4c (Ambisonics Deep Dives) Summary

**The binaural deep dive no longer declares its own `getLatencySamples()`: the decoder returns its latency and the processor reports it with `setLatencySamples()` in `prepareToPlay()`. Its parametric biquad bank is seeded with second-order coefficients before `prepare()`. The claim-check also found that its UPOLS decoder fed `juce::dsp::FFT` interleaved input, wrote past a buffer half the required size and allocated 18 vectors per block. The decoder now follows the real-only FFT contract and matches direct convolution to 1.4e-6. In the encoding deep dive the 8.0.4 header now names the 8.0.15 pin. Its example `processBlock` no longer overruns its buffers on long host blocks (an ASan overflow in the original), and its limiter no longer shares state across instances or swaps attack and release. Both docs are current and stamped.**

## Performance

- **Duration:** 17 min
- **Started:** 2026-11-19T02:40:16Z
- **Completed:** 2026-11-19T02:56:57Z
- **Tasks:** 2
- **Files modified:** 4 (2 research docs, 2 phase artifacts)

## Accomplishments

- ambisonics-encoding-deep-dive: `**JUCE Version:** 8.0.15 (.github/juce-version.txt), verified 2026-11-18` with an as-of sha. A `**Shipped:**` line names O-GrainScatter 3.6.0's `SpatialEncoder.h` and O-simpleAmbisonics 1.0.2's `ShEncoder.h`, which copies the encoder but smooths angles. §4.4 and §5.3 clamp the block to the prepared bus and stack array and silence the tail. §5.5's limiter takes per-instance state and derives 0.5 ms / 100 ms coefficients (measured 25 / 4800 samples; the old values gave 1000 / 10). The §3.7 usage pattern writes a planar bus. Also corrected: `vmlaq_f32` is not a fused FMA; the GrainPool facts are as of 3.6.0 (64 voices + 8 fade slots, six shapes); and the JUCE reference paths are JUCE-relative (`juce_AudioProcessor.h` is now in `juce_audio_processors_headless`).
- ambisonics-binaural-decoding-deep-dive: §6.5 has the rt-latency-override callout and the processor-side `setLatencySamples()` fence. The prose explains the fixed-partition form and its one partition of latency, which is what O-simpleAmbisonics ships. §7.1 has the rt-iir-default-ctor callout and a seeded `prepare()`, its sections run through `processSample`, and the prose bullet states the rule. §6.2 to §6.4 now follow the FFT contract and use member work buffers. Also corrected: the §4.6 FFT comments; the libmysofa fence (no VLA, interpolation, a delay unit marked `[UNVERIFIED]`); the SAF rotation function names, with a pointer to `ShRotator.h`; the §7.3 signatures; a §6.7 reload limitation; and the Convolution reference, which now points at the pinned header. A `**Shipped:**` line names both plugins' decoders.

## Task Commits

1. **Task 1 (tracer): ambisonics-encoding-deep-dive** - `b25f1d58` (docs)
2. **Task 2: ambisonics-binaural-decoding-deep-dive** - `123e5abb` (docs)
3. **Plan close: FACT-CLASS.tsv + link-requests-4c.md** - `c22da272` (docs)

**Plan metadata:** recorded in the final docs commit.

Tracer gate (Task 1): after commit `b25f1d58`, the `--only` gate and the `status:` count were re-run. They gave `SUMMARY plan=29-18 docs=1 fails=0` and 1, so the plan expanded to Task 2.

## P5 claim-check record

| Doc | P4 lint | JUCE symbols (8.0.15) and fence review | Repo paths / versions / counts | Plugin / module statements |
|---|---|---|---|---|
| ambisonics-encoding-deep-dive | start: never-verified only; close: 0 findings | 47 fences, 24 C++. Compiled from the doc text in one TU (h18/enc): §3.1-§3.7 and the usage pattern, §4.1, §4.3, §4.4, §5.1, the §5.2 atomics, §5.3, §5.4, §5.5 A and B, §6.2, §6.3 and the Appendix A bus setup. Symbols: `AudioBuffer` (`setSize`, `clear`, `copyFrom`, `getWritePointer`, `getReadPointer`), `FloatVectorOperations::addWithMultiply`, `MathConstants`, `MidiBuffer`, `AudioProcessor`, `BusesProperties`, `AudioChannelSet::ambisonic` / `stereo` / `getAmbisonicOrder`, `jmin`, `jassert`: all exist. No rt- hub trap pattern in any fence (G11 grep 0 for every token). Run: Appendix B vectors reproduced to 4 decimals; FOA equals the first 4 HOA3 terms; SN3D to N3D to SN3D within 6e-8; the bus setup accepts `ambisonic(3)` and rejects stereo out. §3.5 SSE was not compiled (arm64 host); §4.5 is illustrative (`azimuthRate` is not a struct member); neither was changed | header 8.0.4 was fixed to the pin; `juce_AudioChannelSet.h` path checked; `juce_AudioProcessor.h` moved to `juce_audio_processors_headless` in 8.0.15 (fixed); three absolute `/Users/...` paths made repo-relative | O-GrainScatter `GrainPool.h` (`MaxVoices = 64`, `kFadeSlots = 8`, `nextVoice` round-robin, six `GrainShape`s, Hann = 0), `SpatialEncoder.h` (`encodeSH16`, `SmoothedSHCoeffs`); O-simpleAmbisonics `ShEncoder.h` (lifted encoder, angle smoothing); versions from CMake (3.6.0, 1.0.2) |
| ambisonics-binaural-decoding-deep-dive | start: 1 error latency-override, 2 warns iir-default-ctor, never-verified; close: 0 error / 0 warn, 4 info (setlatency caveat, 3 iir caveats) | 49 fences, 16 C++. Compiled from the doc text (h18/binaural): §4.6, §5.4, §5.5 (with `juce_osc`), §6.2 to §6.5, §7.1, §7.3. Symbols: `dsp::FFT` (`performRealOnlyForwardTransform`, `performRealOnlyInverseTransform`), `AudioBuffer`, `OSCReceiver`, `OSCReceiver::Listener<MessageLoopCallback>`, `OSCMessage`, `degreesToRadians`, `MathConstants`, `IIR::Filter` (`processSample`, `coefficients`, `prepare`), `ProcessSpec`, `AudioProcessor`, `roundToInt`, `String`: all exist. dsp::Convolution prose (zero, fixed and non-uniform latency; wait-free IR loading; resampling and trimming; `ProcessContext` process) was checked against `juce_Convolution.h` / `.cpp`: correct. The libmysofa fence was syntax-checked against the vendored prototypes. §4.5 (`computeRMS` undefined), §5.6 and §6.7 call no JUCE API (D-11) | the `docs.juce.com/master` reference was replaced by the pinned header path; SAF function names checked in the v1.3.4 submodule; libmysofa behaviour read in the vendored copy | O-GrainScatter `BinauralDecoder.h` (128-tap direct FIR, "Zero latency"), `HRIRData.h` (26-node Lebedev, synthetic head); O-simpleAmbisonics `BinauralConvolver.h` (64-sample grid-synchronous UPOLS, FFT contract), `PluginProcessor.cpp` (`setLatencySamples (osa_dsp::kPartition)`), CHANGELOG 1.0.0 (SADIE II KU100 MagLS; no head tracking, no SOFA import) |

## Table A: Audit-row re-verification

| Doc | Audit row (AUDIT-2026-11-17) | Token / hits at start | Verdict |
|---|---|---|---|
| ambisonics-encoding-deep-dive | Current list (:69, "ambisonics-encoding/binaural deep dives", skimmed, not line-read) | `JUCE Version:** 8.0.4` 1 | changed: not current as written. The header fact was stale, and the full read found three code defects (table G) |
| ambisonics-binaural-decoding-deep-dive | Current list (:69, same row) | `int getLatencySamples() const` 1; `IIR::Filter` 3 (2 linted) | changed: the doc carried 1 lint error and 2 lint warns the audit's skim missed, plus the FFT-contract defects (table G) |

## Table B: Snippet compile record (D-03)

Harness: `h18` in the session scratchpad. It has one unity TU per JUCE module (core, events, data_structures, audio_basics, audio_formats, audio_processors_headless, dsp, osc), built with plain clang 21.0.0 against `~/JUCE` 8.0.15. Each fence was pulled from the doc file by a generator, not retyped. Nothing from the harness is committed.

| Doc | Locating token | Fix type | Record |
|---|---|---|---|
| encoding §3.7 usage | `hoaSample[kHOA3Channels]` | in place | compiled (8.0.15, 2026-11-18) |
| encoding §4.4 | `juce::jmin (buffer.getNumSamples(), ambiBus.getNumSamples(), 2048)` | in place | compiled (8.0.15, 2026-11-18); ASan, prepared 256 and host 4096: original overflows `ambiBus`, corrected clean, tail 0 |
| encoding §5.3 | `juce::jmin (buffer.getNumSamples(), ambiBus.getNumSamples())` | in place | compiled (8.0.15, 2026-11-18); run at host 1024, tail 0 |
| encoding §5.5 B | `float& envelope` | in place | compiled (8.0.15, 2026-11-18); measured 25 / 4800 samples at 48 kHz |
| binaural §3.2 | `std::vector<float> irLeft` | in place | syntax-checked against the vendored libmysofa prototypes (the SAF-wrapped header is not drop-in from C++); not run: no SOFA file in the repo. Original: 2 `-Wvla-cxx-extension` warnings |
| binaural §4.6 | `juce::roundToInt (std::log2 (2 * blockSize))` | in place | compiled (8.0.15, 2026-11-18) |
| binaural §6.2 / §6.3 / §6.4 | `fftScratch`, `paddedFilter(fftSize * 2` | in place | compiled (8.0.15, 2026-11-18), libmysofa calls stubbed; run: impulse alignment and 1.44e-06 against direct convolution |
| binaural §6.5 | `getConvolutionLatency` | in place (rt-latency-override Right form) | compiled (8.0.15, 2026-11-18); run: `getLatencySamples()` 256 after `prepareToPlay (48000, 256)` |
| binaural §7.1 | `std::array<float, 6> { c.b0, c.b1, c.b2, 1.0f, c.a1, c.a2 }` | in place (rt-iir-default-ctor Right form) | compiled (8.0.15, 2026-11-18); run: 256 sections order 2 after prepare and after a block |
| binaural §7.3 | `const float* const* ambiInput` | in place | compiled (8.0.15 harness, no JUCE call), run |

## Table C: Finding dispositions (D-05, D-07)

| Doc | Finding at start | Disposition |
|---|---|---|
| binaural | error latency-override (§6.5 `int getLatencySamples() const`) | fixed (callout + processor `setLatencySamples()`) |
| binaural | warn iir-default-ctor (§7.1 prose `juce::dsp::IIR::Filter`) | fixed: seeding sentence + hub link (P4); now info, reviewed (caveat) |
| binaural | warn iir-default-ctor (§7.1 `biquads[16][2][8]`) | fixed: seeded in `prepare()` under a callout; now info, reviewed (caveat) |
| binaural | warn never-verified | fixed by the stamp |
| encoding | warn never-verified | fixed by the stamp |
| binaural (close) | info setlatency-outside-processor (§6.5 fence, inside the AudioProcessor subclass) | info, reviewed |
| binaural (close) | info iir-default-ctor (the correction sentence after §7.1 names the class in backticks) | info, reviewed |

No suppressions were written.

## Table D: Fact classification (D-33)

| Path | Line (8f348be1) | Col | Type | Match | Class | Action |
|---|---|---|---|---|---|---|
| `research/ambisonics-encoding-deep-dive.md` | 17 | 19 | juce-version | `8.0.4` | current claim | fixed: header now reads JUCE Version 8.0.15 (.github/juce-version.txt), verified 2026-11-18, as of c97991a0, first written against 8.0.4; doc claim-checked (all JUCE-calling fences compiled against 8.0.15) and stamped by verify-freshness.py |

Counts: current claim 1; total 1. SC2 check: `git diff 8f348be1 -- <the two docs> | grep '^-.*8\.0\.4'` lists 1 line (`-**JUCE Version:** 8.0.4`), classed current claim.

## Table E: D-08 scan (gate SCAN lines)

| Rule | grep | lint | suppressed | unexplained | Explanation |
|---|---|---|---|---|---|
| latency-override | 2 | 0 | 0 | binaural :1383, :1395 | :1383 is the Corrected callout line, which the lint never matches by design. :1395 is the comment `// the host reads getLatencySamples()` copied from the hub's Right form. Neither declares the method |
| setlatency-outside-processor | 2 | 1 | 0 | binaural :13 | frontmatter `summary` prose naming `setLatencySamples()`; the fence call at :1395 is the linted one (info, inside the processor class) |
| iir-default-ctor | 4 | 3 | 0 | binaural :1755 | Appendix B dependency table cell `**juce::dsp::IIR::Filter**` (bold, not backticked, no code); the §7.1 rule is two sections up |
| latency-int-cast, drywet-default-ctor, coeffs-make-rt, stock-synthesiser, oversampler-no-chunk | 0 | 0 | 0 | - | - |

The encoding doc has 0 grep hits for every token.

## Table F: Status vs manifest

| Doc | Proposed | Actual | Note |
|---|---|---|---|
| ambisonics-encoding-deep-dive | current | current | matches; stamped 2026-11-18 / 8.0.15 |
| ambisonics-binaural-decoding-deep-dive | current | current | matches; stamped 2026-11-18 / 8.0.15 |

Frontmatter edits are line-level inserts: `summary`, `stages`, `agents`, `status`, `plugins` (O-GrainScatter, O-simpleAmbisonics), `last_verified`, `juce_version`. No existing frontmatter line was rewritten.

## Table G: Audit misses (D-12, claim-check findings the audit did not list)

| Doc | Finding | Action |
|---|---|---|
| encoding §4.4 / §5.3 | `jassert (blockSize <= 2048)` was the only guard: a host block longer than prepared overruns `ambiBus` (ASan heap-buffer-overflow, measured) and the stack array. This is the class O-GrainScatter fixed (CHANGELOG WR-07) | clamp + silent tail; split pattern linked (rt-oversampler-no-chunk) |
| encoding §5.5 B | function-local `static float envelope` shared across plugin instances; coefficients reversed (0.001 "instant attack" = 21 ms, 0.1 "100ms release" = 0.2 ms) | per-instance state, coefficients derived from times, measured |
| encoding §3.7 | the per-sample usage wrote 16 interleaved floats through one pointer into a planar `AudioBuffer` bus | scratch array + per-channel add |
| encoding §3.5 | "`vmlaq_f32` is a fused multiply-accumulate (FMA)"; clang's `arm_neon.h` defines it as plain `a + b * c` | corrected; `vfmaq_f32` named as the fused form |
| encoding §4.1, Sources | GrainPool described without the 8 fade slots and with a single envelope shape; `juce_AudioProcessor.h` path predates 8.0.15; absolute `/Users/...` paths | corrected |
| binaural §4.6 / §6.4 | input packed interleaved for `performRealOnlyForwardTransform`, output read from every second float; the JUCE 8.0.15 contract is contiguous real samples in the first half of a `2 * getSize()` buffer | corrected; checked against direct convolution |
| binaural §6.3 | `paddedFilter` held `fftSize` floats, but the transform writes `2 * fftSize`; filter spectra written before being sized | corrected |
| binaural §6.4 | 18 `std::vector` allocations per block on the audio thread | member work buffers sized in `prepareToPlay()` |
| binaural §6.2 | no member declarations for the out-of-line `prepareToPlay` / `processBlock` / filters / SOFA path, so §6.3 / §6.4 did not compile | declarations added |
| binaural §6.5 prose | "UPOLS adds exactly blockSize samples" was stated for the §6.4 code, which the harness measured at zero latency (exact host block sizes) | reworded: the fixed-partition form a plugin needs has one partition of latency (O-simpleAmbisonics: 64) |
| binaural §7.1 | `IIR::Filter::process (const float*, float*, int)` does not exist; `B` undeclared | `processSample` in the accumulate loop, named constant |
| binaural §7.3 | parameters `float [16][B]` with `B` declared after them; not C++ | pointer-array parameters |
| binaural §3.2 | VLAs (MSVC rejects them); "nearest measured direction" (the float call interpolates); delays "in samples" (the vendored code copies `Data.Delay` unscaled, and only the short call multiplies by the rate) | `std::vector`; interpolation stated; unit `[UNVERIFIED]` |
| binaural §5.4 | `saf_sh_rotation()` does not exist in SAF; `rotateAxisCoeffs()` rotates axis-symmetric patterns only | `getSHrotMtxReal()`; ShRotator.h pointer |
| binaural §6.7 | the double-buffer swap is unsafe for two reloads in quick succession | limitation sentence; no JUCE API, so no code change |
| binaural ref 18 | docs.juce.com master link (newer major version; 28 D-16) | pinned header path |

## Table H: Memory-vs-source disagreements and open plugin defects

| Item | Source of truth | Note |
|---|---|---|
| O-GrainScatter 3.6.0 clamps an oversized host block (`jmin` on `numSamples`, WR-07) instead of splitting it, so samples past the prepared size are dropped | `plugins/O-GrainScatter/Source/PluginProcessor.cpp` (grep `WR-07`) | documented trade-off in the plugin; a split loop would keep every sample. For /improve if it matters |
| O-GrainScatter 3.6.0's binaural decode is a 128-tap direct-form FIR from a synthetic head model, not MagLS / SOFA | `plugins/O-GrainScatter/Source/dsp/BinauralDecoder.h`, `HRIRData.h` | consistent with 29-17's as-built note on spatial-audio-per-grain-spatialization; not a disagreement |
| O-simpleAmbisonics 1.0.2 is installed; the newest release tag is `O-simpleAmbisonics-v1.0.1` | `git tag -l 'O-simpleAmbisonics-v*'` | the docs name 1.0.2 as the source version only; no published claim was written |

No memory slug was found to disagree with source.

## Table I: Link requests

0 requests (`link-requests-4c.md`). Hub links written directly: rt-latency-override (1), rt-iir-default-ctor (2: prose and callout), rt-oversampler-no-chunk (1, encoding §4.4).

## Table J: Traps written or not written

| Trap | Doc | Form | Written |
|---|---|---|---|
| rt-latency-override (P3) | binaural §6.5 | Corrected callout + Right-form fence | yes |
| rt-iir-default-ctor (P3 / P4) | binaural §7.1 | callout + seeded `prepare()`; prose sentence with link | yes |
| oversized host block (no hub entry for a plain `AudioBuffer` bus) | encoding §4.4 / §5.3 | fence correction + plain sentence, linking rt-oversampler-no-chunk for the split pattern | yes, as a correction, not as a P7 trap entry |

## Files Created/Modified

- `research/ambisonics-encoding-deep-dive.md` - header pin, shipped line, §3.5 / §3.7 / §4.1 / §4.4 / §5.3 / §5.5 corrections, reference paths, frontmatter, stamp
- `research/ambisonics-binaural-decoding-deep-dive.md` - shipped line, §3.2 / §4.6 / §5.4 / §6.2-§6.5 / §6.7 / §7.1 / §7.3 corrections, reference 18, frontmatter, stamp
- `.planning/phases/29-correction-pass-by-cluster/29-18-FACT-CLASS.tsv` - 1 row
- `.planning/phases/29-correction-pass-by-cluster/link-requests-4c.md` - no requests

## Decisions Made

See key-decisions in the frontmatter.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Claim-check defects beyond the lint findings (both docs)**
- **Found during:** Tasks 1 and 2 (P5)
- **Issue:** the code and fact defects in table G. The audit listed both docs as current after a skim.
- **Fix:** minimal in-place corrections (D-01 rung 1), each compiled and, where it has behaviour, run against JUCE 8.0.15; plain dated sentences after fences no hub anchor covers
- **Committed in:** b25f1d58, 123e5abb

**2. [Scope note] The libmysofa delay unit is marked [UNVERIFIED]**
- The vendored source does not settle it: `mysofa_minphase` is commented out in `mysofa_open`, so the float call returns the file's own `Data.Delay` values. The doc now says what the code does and does not assert a unit.

---

**Total deviations:** 1 auto-fixed group (Rule 1), 1 scope note
**Impact on plan:** all edits are inside the two owned docs; no hub, module or plugin file touched.

## Issues Encountered

- SAF's vendored `mysofa.h` is wrapped (`SAF_ENABLE_SOFA_READER_MODULE`, C++ headers inside `extern "C"`) and cannot be included from C++ on its own. The §3.2 fence was syntax-checked against a shim holding the exact prototypes copied from that header.
- The PostToolUse validator hook reported `last_verified` / `juce_version` as null while the empty stamp lines waited for `verify-freshness.py`. This is expected per P9 and cleared at the stamp.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- Cluster 4c is gated: `29-gate.py --plan 29-18` prints `SUMMARY plan=29-18 docs=2 fails=0`.
- For 29-24: 1 fact row (current claim), no link requests; `.claude/resource-index.json` and `.claude/frontmatter-issues.txt` were left unstaged.

---
*Phase: 29-correction-pass-by-cluster*
*Completed: 2026-11-18*

## Self-Check: PASSED

- FOUND: both research docs, `29-18-FACT-CLASS.tsv`, `link-requests-4c.md`
- FOUND commits: b25f1d58, 123e5abb, c22da272 (ancestors of HEAD)
- Acceptance: `int getLatencySamples() const` 0; `#rt-latency-override)` 1; encoding `^status:` 1; gate `SUMMARY plan=29-18 docs=2 fails=0`
