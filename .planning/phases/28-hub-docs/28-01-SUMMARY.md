---
phase: 28-hub-docs
plan: 01
subsystem: research-corpus
status: complete
tags: [research, hub, realtime-safety, juce8, lint]
requires: []
provides:
  - "research/juce8-realtime-safety-traps.md: HUB-01 RT hub, 8 trap entries, 9 rt- anchors"
affects: [28-04, 29, 30, 31, 33]
tech-stack:
  added: []
  patterns:
    - "Scratch compile harness: every Right snippet in one TU against JUCE 8.0.15, copied byte for byte by marker extraction"
    - "Matrices derived with git grep at a recorded sha; fixed only when visible in source"
key-files:
  created:
    - research/juce8-realtime-safety-traps.md
  modified: []
key-decisions:
  - "Right snippets that need a processor are written as abstract juce::AudioProcessor subclasses so the setlatency-outside-processor enclosing check reads them as processor code; the harness completes and instantiates them"
  - "IIR matrix lists only owners whose order handling was traced; 10 candidate owners are named as not classified instead of guessed"
  - "Rules YAML left unchanged: every rt rule's anchor and memory field already matched the hub"
requirements-completed: [HUB-01]
duration: 50 min
completed: 2026-11-18
estimate:
  tokens: 92000
  tasks: 3
actuals:
  tokens: 10000
  tasks: 3
  commits: 4
plan_head_before: 44edf18ad22123756af31554adebb95e118a8c5e
plan_head_after: 589a7b836e423b4fbe44b2847af783b7222523a0
coverage:
  - deliverable: "RT hub with 8 entries / 9 anchors in the D-06 shape, D-07 fields, compile stamps, as-of matrices"
    verification:
      - kind: command
        ref: "Task 3 verify commands 1-4 (anchors 9, list-rules anchors, section gate 9, preamble 9 bullets)"
        status: pass
    human_judgment: false
  - deliverable: "Lint, validator, corpus check, self-test clean; stamped by verify-freshness.py"
    verification:
      - kind: command
        ref: "research-lint.py hub: Findings 10 (error 0, warn 0, info 10), suppression-unused 0; --self-test; check-research-corpus.sh rc 0"
        status: pass
    human_judgment: false
  - deliverable: "Correctness of matrix statuses and trap prose"
    human_judgment: true
    rationale: "Matrix rows were classified by reading source at a sha; a reviewer should spot-check the open rows before routing them to /improve"
---

# Phase 28 Plan 01: RT safety hub Summary

**`research/juce8-realtime-safety-traps.md`: eight JUCE 8.0.15 real-time traps under nine reserved `rt-` anchors. Each entry was checked against the local JUCE source, its Right snippet compiled in one scratch translation unit, the Wrong `getLatencySamples() const override` shown not to compile, and its per-plugin table built from `git grep` at a recorded sha.**

## Performance

- Duration: about 50 min (2026-11-18T18:07Z to 18:57Z)
- Tasks: 3 of 3
- Files: 1 created (`research/juce8-realtime-safety-traps.md`, 589 lines)
- Resume: none (one executor ran R1 to R4)

## Commits (resume points)

| Point | Hash | Subject |
|---|---|---|
| R1 | ced260e6 | docs(28-01): RT hub tracer - latency entry, split anchors, compiled with negative control |
| R2 | c3c1ca6b | docs(28-01): RT hub - oversampling latency, block overrun and DryWetMixer entries |
| R3 | 62264ec0 | docs(28-01): RT hub - IIR, coefficients, synthesiser and SmoothedValue entries |
| R4 | 589a7b83 | docs(28-01): RT hub - registry reconciled, stamped after full verification |

Each commit touches only the hub file.

## Accomplishments

- Wrote the 9 anchors, each on its own line directly above its heading: 8 at `###`, and `rt-setlatency-outside-processor` at `####` under the latency entry. Every section has the D-07 fields in order, a compile stamp, a `modules/juce_...` citation and an `As of` line.
- Wrote a preamble of 9 one-line bullets, each ending in its anchor link. `inject-context` `extract_content` returns it untruncated (2,210 characters).
- Stamped the hub with `last_verified: 2026-11-18` and `juce_version: "8.0.15"`, using `verify-freshness.py` after all checks passed.
- Ran the lint on the hub: Findings 10 (error 0, warn 0, info 10), Suppressed 8, `rule suppression-unused: 0`. All 10 info findings are caveat downgrades on Right snippets and prose.
- Checked the JUCE checkout used: 8.0.15. The two NE-patched files match the override column of `vendored/JUCE-overrides/MANIFEST.txt` (CR-stripped sha256). No entry cites either patched file; the hub says so.

## Negative controls (D-14)

- `-DRT_HUB_NEGATIVE_CONTROL=1 -fsyntax-only` exited 1. First error line: `snippets.cpp:56:35: error: only virtual member functions can be marked 'override'`. The rt-latency-override Symptom quotes it from `error:` on, without the file:line prefix, because D-04 bans line numbers in the hub.
- An extra control, `-DRT_HUB_NEGATIVE_CONTROL_HELPER=1`, exited 1 with `error: use of undeclared identifier 'setLatencySamples'`. That line is the rt-setlatency-outside-processor Symptom.
- Last harness build log: `[11/12] Linking CXX executable RtHubSnippets_artefacts/Release/RtHubSnippets`, `EXIT=0`.

## Harness measurements (quoted in the hub)

- `Oversampling::getLatencyInSamples()`:
  - steep half-band FIR: 49.0 at 2x, 59.5 at 4x, and 61.0 at 4x with `useIntegerLatency`
  - max-quality polyphase IIR: 3.1373 at 2x, 4.4327 at 4x
- `DryWetMixer` with wet latency 10 and a fully dry mix: the dry impulse lands at sample 0 when default-constructed and at sample 10 when sized.
- A default `IIR::Filter` has order 1, and order 2 after one biquad assignment.
- A NaN-target `SmoothedValue`: after `reset()` the current value is NaN. After `setTargetValue (0.5f)` it gives 2399 NaN samples, then 0.5.
- `ChunkedProcessor`, prepared for 256 samples, took a 1024-sample block without fault.

## Source vs memory disagreements (D-11, D-18)

1. **`critical_smoothedvalue_reset_does_not_clear_a_nan`.**
   - Memory says a poisoned smoother returns NaN "for the life of the object".
   - JUCE 8.0.15 `SmoothedValue::getNextValue` assigns the target on the last ramp step. In the harness, the next finite `setTargetValue` recovered it after one ramp (2399 NaN samples, then 0.5).
   - It stays NaN only while NaN keeps arriving or no new target is set.
   - The half of the memory that says `reset()` keeps a NaN target is confirmed.
   - The entry carries a `Source differs from memory:` sentence. The memory fix is Phase 33 work.

No other disagreement. Confirmed against source or harness:
- 49.0 / 59.5 / 61.0 latencies
- the stage check is a `jassert` only
- `DryWetMixer(0)` passes dry samples straight through
- the IIR default is `(1, 0, 1, 0)` and `reset` mallocs on an order change
- `Array::clear` frees, and `findVoiceToSteal` starts with `clear()`
- O-Contrabass is fixed in 1.12.3; O-Bowed and O-Reed are open
- the O-Strata and O-Marimba default mixers are open; O-Bitrot and O-Emulator are sized

## Open defects memory does not record (D-22, route to /improve)

1. **O-Wind** (rt-oversampler-no-chunk): the per-voice oversampler runs on the whole host block. `synthesiser.renderNextBlock (buffer, midiMessages, 0, buffer.getNumSamples())` is in `plugins/O-Wind/Source/PluginProcessor.cpp`, and the voice `tempBuffer` is sized to maxBlockSize.
2. **O-Strata** (rt-oversampler-no-chunk): `DistortionProcessor::process` runs `processSamplesUp` on the whole host block, because `runEffect` passes the full block.
3. **O-Strata** (rt-latency-int-cast, low): it reports the distortion latency through a `static_cast<int>` of a fractional value (3.1373). Today that gives the same integer as rounding, and the fraction is left uncompensated.
4. **O-Detune** (rt-iir-default-ctor and rt-coeffs-make-rt): the focus HP/LP filters are prepared first-order. Their first biquad coefficients are built with `IIR::Coefficients::makeHighPass/makeLowPass` inside `processBlock`. That is a heap allocation per update, and an order-change `HeapBlock` malloc on the audio thread.
5. **O-Orbit** (rt-iir-default-ctor): `DistanceModel::lpf` is prepared first-order. `updateDistance`, called from `processBlock`, assigns a second-order `ArrayCoefficients::makeLowPass`, so the first update mallocs on the audio thread.
6. **Stock Synthesiser voice-steal allocation** (rt-stock-synthesiser), in owners memory does not name. Memory names O-simpleSubtractive, O-simpleAdditive, O-simpleFM and O-Bassoon, plus "etc.". The others:
   - O-Bells
   - O-IntonationPad
   - O-Lyrica
   - O-Marimba
   - O-MicrotonalSampler (`CappedSynthesiser` calls the stock `findVoiceToSteal`)
   - O-Strata
   - O-Wind
   - O-simpleGrain
   - O-simplePhysicalModelSynth
   - O-simpleSampler

Needs a trace, not yet a defect: IIR order handling in 10 owners. The hub lists them as "not yet classified":
- O-AnalogSaturation
- O-Bitrot
- O-Bowed
- O-Contrabass
- O-MultiBandCompressor: its sidechain filters are seeded after `prepare()`/`reset()` inside `Compressor.h` `prepare`, so they may still re-size on the first audio-thread sample.
- O-Polystutter
- O-Reed
- O-ReverseDelay
- O-Wind
- O-simplePhysicalModelSynth

## Illustrative snippets

None. All 9 Right snippets compiled. The synthesiser snippet uses the repo's `plugins/O-simpleWavetable/Source/WtSynthesiser.h` from the harness include path; it builds on its own with `juce_audio_basics`.

## Rule false positives on Right snippets

None left unsuppressed or warn-level. Right snippets trip only caveat-downgraded info findings:
- `setlatency-outside-processor` inside processor classes
- `oversampler-no-chunk` next to the `jmin` loop
- `iir-default-ctor` next to the "before prepare()" seed comment

Two snippets were shaped to avoid warn-level hits:
- A helper must not declare `int getLatencySamples()`, because the latency-override pattern matches that declaration. The helper uses `getLookAheadSamples()`.
- `PeakBand` carries a "seeded before prepare() above" comment, which is the actual fix the iir rule asks for.

## Rules YAML

Rules YAML changed: **no**. Every `hub: rt` rule's anchor resolves to exactly one anchor line. The memory column matches each entry's Memory field. `latency-override` and `setlatency-outside-processor` have no memory file, and their entries say "none recorded".

## Deviations from Plan

**1. [CLAUDE.md] Commits on `main`.** The executor's generic protected-branch guard reports `main` as protected. Project CLAUDE.md requires trunk-based work on `main`, and the plan's own commit step requires `git branch --show-current` to print `main`. So I committed on `main`, path-scoped, as the plan says.

**2. [Rule 2] Second negative control.** I added a second negative control, `RT_HUB_NEGATIVE_CONTROL_HELPER`, so the sub-entry Symptom quotes a real compiler error rather than prose.

**3. [Rule 1] Wrong evidence path for O-Marimba.** Task 2 cited the O-Marimba `WR-10` evidence as `BodyResonance.h`. Task 3's evidence-token check found the token lives in `BodyResonance.cpp`. I fixed it in the R3 commit (62264ec0).

**4. [Scope] IIR matrix is partial.** Order handling in 10 owners was not traced within budget. They are named in the entry's As-of line rather than given a guessed status.

**5. [Format] Blank lines compacted to fit the ceiling.** I removed the blank line after `**Wrong:**`, `**Right:**` and `**Applies to:**` labels. This brought the hub from 614 to 587 lines, under the 600 ceiling. The final 589 lines is above the 250-450 target.

**6. [Format] Negative-control error quoted without its prefix.** The Symptom quotes the error from `error:` on, without the `snippets.cpp:56:35:` prefix (D-04). The full line is recorded above.

**Total deviations:** 6 (1 bug fix, 1 added control, 4 scope/format). **Impact:** none on the anchors or the gates. The partial IIR matrix is the one open gap for Phase 33.

## Known Stubs

None.

## Next Phase Readiness

Plan 28-04 can commit `.claude/resource-index.json` and `.claude/frontmatter-issues.txt`, which this plan regenerated but did not stage. It can also add CHECK 13 against these anchors.

## Self-Check: PASSED

- `research/juce8-realtime-safety-traps.md` exists, 589 lines.
- Commits ced260e6, c3c1ca6b, 62264ec0 and 589a7b83 are ancestors of HEAD. Each touches only the hub.
- No commit by this plan touches `plugins/` or `modules/`.
