# Stage 2.1: DSP — Engine core + factory kit — Verification

## Verification Date

2026-11-19

## Goal-Backward Analysis

### Original Goals (CONTEXT-2.1.md, ROADMAP Phase 2.1)

1. All 16 pads play the factory kit from MIDI 36–51. Note-off and vel-0 are ignored, CC 120/123 is a hard-stop stub, and events are sliced sample-accurately.
2. Start, Tune, Reverse, Level, Pan and Vel Sens per pad, plus Master. The reader follows ARCHITECTURE 1–5 as amended by A1 (floor mip + 4 quarter-octave kernels), A2 (SPSC UI FIFO) and A3 (odd-tap mip FIR).
3. A lean-808 factory kit rendered offline by a tool-only target, approved by ear, committed as FLACs (≤ 1.5 MB), and named `factory:v1/{kick … ride}`.
4. A synchronous loader subset: decode → 12 s cap → sinc rate convert → mips → peaks.
5. Real-time discipline: no allocations on the audio thread, and oversized host blocks are sub-divided.

### Deliverables (SUMMARY-2.1.md + code inspection)

1. `PluginProcessor::processBlock` (`Source/PluginProcessor.cpp:533`). It clears the buffer and slices at min(next event, cursor + maxBlock). The UI FIFO drains at offset 0. MIDI is parsed from raw bytes.
2. `Source/dsp/DrumEngine.*`: 48-slot voice ring, mip/kernel latch, pad strip. `Source/dsp/SincTables.*`: Kaiser tables normalised to unity per row.
3. `tools/render-factory-kit/` with RimVoice and CymbalVoice. 16 FLACs, 986,563 bytes. Ear check approved first listen.
4. `Source/dsp/SampleData.*`: decode, cap, convert, L1/L2 mips, peaks, FNV-1a hash.
5. H12 allocation gate. H10 host blocks 1..4095 against a 512 prepare.

### Goal Achievement

| Goal | Status | Evidence |
|------|--------|----------|
| MIDI → 16 pads, one-shot | ✅ Achieved | H1, H1b and H1c re-run PASS: 16/16 routed, 35/52 exactly 0, note-off at +1 ms and vel-0 bit-identical |
| Start / Tune / Reverse / Level / Pan / VelSens | ✅ Achieved | H3, H4, H6 and H7 PASS. Tune 0 is bit-identical, including with ±1-ulp dust. Reverse correlation is 1.000000 |
| Mip quality (A1) | ✅ Achieved | H5: +24 st spur −108.4 dB, −24 st spur −82.7 dB. H9: +1 st keeps −4.22 dB at 0.4·fs |
| Factory kit | ✅ Achieved | H2 PASS: 16/16 lengths match the json, min peak −1.00 dB, no placeholder. User approved by ear |
| Loader + rate conversion | ✅ Achieved | H8: 0.0000 % pitch error for 44.1 k→48 k and 96 k→44.1 k. H11: one rebuild per rate change |
| RT discipline | ✅ Achieved | H12: 0 allocations in 199 dense blocks, hook liveness confirmed. H10 bit-identical across block sizes. Inspection: no locks in the audio path (`modelLock` is message-thread only) |

## Requirements Verification

**Stage:** stage-2 (phase 2.1 subset)
**Requirements for this phase:** 7 total (6 must, 1 should)

| Requirement | Priority | Status | Acceptance Criteria |
|-------------|----------|--------|---------------------|
| FUNC-01: MIDI pad triggering | must | ✅ Complete | H1 routing and out-of-range silence. H6: velocity reaches the level stage (vel 1 −90 dB vs vel 127 −6 dB at VelSens 100) |
| FUNC-03: Factory kit | must | ✅ Complete | H1/H2: a fresh instance makes sound on all 16 pads |
| FUNC-04: One-shot | must | ✅ Complete | H1: note-off at +1 ms is bit-identical to no note-off |
| DSP-01: Start | must | ✅ Complete | H3: lag 23999 (midpoint ±1); a mid-voice move leaves the current voice bit-unchanged |
| DSP-02: Tune | must | ✅ Complete | H4: +12 → 12000, −12 → 48000 (±1) |
| DSP-04: Level / Pan / VelSens | must | ✅ Complete | H6: VelSens 0 gives equal levels; Pan −100 gives R = 0 (set before prepare, after prepare, and on re-prepare) |
| DSP-06: Reverse | should | ✅ Complete | H7: correlation 1.000000; Reverse + Start 25 % lands on frame 35999 |

The other stage-2 requirements (DSP-03, DSP-05, FUNC-05/06/07, PERF-01/02, QUAL-01/02) belong to phases 2.2 and 2.3. PERF-01 already has early evidence from H12.

**Requirements Summary:**
- ✅ Complete: 7 (this phase), 8 overall including COMPAT-01
- ⚠️ Partial: 0
- ⏸️ Deferred (2.2 / 2.3 / stage 3–4): 16
- ❌ Failed: 0

## Automated Checks

Re-run independently at verify; logs are in `gates/verify/`. Execute-phase logs stay in `gates/`.

| Check | Result | Notes |
|-------|--------|-------|
| Build VST3 / AU / Standalone / harnesses | ✅ Pass | Up to date at HEAD c2e81751 (`ninja: no work to do`), 0 warnings |
| render-harness | ✅ Pass | 14 pass / 0 fail / 0 warn. Numbers match the execute run exactly (deterministic) |
| state-check | ✅ Pass | 8/8 (P6 render-sanity) |
| Installed == build | ✅ Pass | `diff -rq` is clean for the -dev VST3 and component |
| pluginval L10 VST3 | ✅ Pass | SUCCESS, `--timeout-ms 600000` |
| pluginval L10 AU | ✅ Pass | SUCCESS |
| `auval -v aumu OsDm OuDv` | ✅ Pass | AU VALIDATION SUCCEEDED |
| check-i18n | ✅ Pass | Execute-phase run. No UI files changed in 2.1 |
| Static RT inspection | ✅ Pass | `processBlock` path: no locks, no containers growing, sub-slice bound correct. `publish` (message thread) retires the old sample rather than freeing it |

## Human Verification

- [ ] DAW: load the -dev instrument, play notes 36–51, and listen to the kit. Expect no clicks except retriggers, which have no fade until 2.2. Then sweep Tune, Pan, Start and Reverse on a pad.
- [ ] Carried from Stage 1: Standalone Web Inspector console shows no thrown init error.

## Issues Found

None blocking. Known 2.1-scope limits, all planned:

- **Retrigger, choke and CC 120/123 are hard cuts.** Expect clicks on fast repeats of long pads until the 3 ms fades land in 2.2 (QUAL-02). This is not a defect for 2.1.
- **The retire list grows on each load until the next `prepare`.** The reaper lands in 2.3.
- **The factory slug/name table is duplicated** (`DrumEngine.cpp` and `kFactoryKit` in `PluginProcessor.cpp`). H2 guards against drift; fold it into one table in 2.3 or 3.1.
- **Unused `paramAt` warning in state-check.** Pre-existing from Stage 1; it did not appear in this up-to-date build.

## Stage Verdict

**Status:** ✅ VERIFIED (phase 2.1 of 3)

**Ready for next phase:** Yes, Phase 2.2 (AD envelope, Decay/Attack, 3 ms retrigger, choke and CC fades, SVF filter)

**Blockers:** None
