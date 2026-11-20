---
plugin: O-simpleDrumMachine
stage: 2
phase: "2.1"
title: "Engine core + factory kit — execute summary"
date: 2026-11-19
status: execute_complete
requirements: [FUNC-01, FUNC-03, FUNC-04, DSP-01, DSP-02, DSP-04, DSP-06]
---

# Stage 2.1 SUMMARY — engine core + factory kit

All 16 pads play the committed lean-808 factory kit from MIDI 36–51. Start, Tune, Reverse, Level, Pan, Vel Sens and Master all work. All 13 PLAN tasks are done, and every gate passes.

## Tasks

| Task | Result |
|---|---|
| T1 pre-flight | Checksums matched: parameter-spec `ecd25c43…`, ARCHITECTURE `07f920d8…`. Beatmaker is at 1.6.0 and clean. Baseline: state-check 8/8, pluginval L10 VST3 0.90 s (in-process, `--skip-gui-tests`). |
| T2 | CONTEXT-2.1.md gained an "Amendments (plan phase)" section covering D1, D2 and the D3 tap count. ARCHITECTURE.md is unchanged. |
| T3 | New tool in `tools/render-factory-kit/`: `main.cpp`, `ToolVoices.h` (RimVoice, CymbalVoice) and a CMake file that also works as a top-level project. It has `--audition-only`, `--write` and `--placeholder` modes, a size gate (more than 1.5 MB exits 2), and an in-memory encode with a round-trip check. |
| T4 | Plugin CMake: the `OSDM_BUILD_KIT_TOOL` option, the 16 FLACs added to `_Samples`, the engine TUs, and the render-harness console target. |
| T5 | Placeholder pass, then the lean-808 audition (`$S/kit-table-v0.txt`). |
| T6 | ⏸ Ear check: **the user approved the lean-808 kit on the first listen, with no tweaks.** `--write` ran, size gate exit 0. Table in `gates/kit-table.txt`. |
| T7 | `Source/dsp/SincTables.*`: own Kaiser I0 tables, rows normalised to unity, guard phase; 4 reader kernels (16 taps) plus the resampler kernel (32 taps). |
| T8 | `Source/dsp/SampleData.*`: decode from memory, mono, 12 s cap with a 1 ms truncation fade, rate conversion (a copy when the rates match), L1/L2 mips, 2048 peak pairs, `needsEndFade`, FNV-1a hash. |
| T9 | `Source/dsp/DrumEngine.*`: atomic per-pad pool plus a retire list, a 48-slot ring (immediate replace, D5), D1 mip/kernel selection, D7 tune snap, pad strip (Level/Pan/Master, 20 ms smoothing, P3 snap), rebuild only when the sample rate changes (P5), `allStop()` stub. |
| T10 | Processor: AbstractFifo UI queue (256 entries) drained at offset 0, raw-byte MIDI parsing, CC 120/123 → `allStop`, sub-slicing at min(next event, cursor + maxBlock), and test hooks for the harness. |
| T11 | `tests/render-harness/main.cpp`: 14 rows, H1–H12 plus H1b/H1c. |
| T12 | Build, install (`build-and-install.sh`) and gates; all pass. |
| T13 | This summary, the STATUS update and a path-scoped commit. |

## Factory kit (approved)

16 FLACs at 48 kHz, 24-bit, mono. Total length 13.79 s, **986,563 bytes (0.987 MB)**: 82 % of the 1.2 MB target, under the 1.5 MB cap.

The kick, both snares, clap, the toms, open hat, crash and ride all hit their length caps and end with an 80 ms raised-cosine fade. Kick 1.2 s, toms 0.8 s, crash 2.5 s, ride 2.0 s. Full table: `gates/kit-table.txt`.

## Gate results (`gates/`)

| Gate | Result |
|---|---|
| render-harness | **14 pass / 0 fail / 0 warn** |
| state-check | **8/8** (P6 rewritten, see deviation 1) |
| pluginval L10 VST3 | SUCCESS, 1.19 s (baseline 0.90 s, 1.3×, under the 2× P5 flag) |
| pluginval L10 AU | SUCCESS, 1.94 s |
| auval `aumu OsDm OuDv` | AU VALIDATION SUCCEEDED |
| check-i18n | ALL CHECKS PASS |

Key measurements from the harness:
- **H4:** Tune 0 is bit-identical to the source for a generated pad and for the factory kick, and stays bit-identical under ±1-ulp and 1e-7 st parameter noise.
- **H5:** at +24 st the largest spur is −108.4 dB (input reference). At −24 st it is −82.7 dB (output-tone reference, below 15 kHz).
- **H8:** rate-conversion pitch error is 0.0000 % both ways (44.1 k→48 k and 96 k→44.1 k).
- **H9:** at +1 st, 0.4·fs sits at −4.22 dB (limit −6 dB).
- **H10:** random host blocks of 1..4095 give output bit-identical to the 512-block render.
- **H11:** one rebuild per sample-rate change, none when the rate repeats.
- **H12:** **0 allocations** in 199 dense blocks, with a liveness check confirming the counter works.

## Deviations

1. **state-check P6 changed from `silent-render` to `render-sanity`.** The Stage 1 contract ("exact zero with note-ons") no longer holds now that the engine sounds. The new P6 checks three things: an idle block clears garbage input to exactly 0; dense random triggering stays finite with |x| < 32; and the kit is audible.
2. **The kit tool's size gate encodes in memory first and writes nothing over the cap.** The PLAN said "delete what it wrote". The outcome is the same, and the previous FLACs are never missing.
3. **The tool option sits near the top of the plugin CMake and calls `return()` before the plugin target.** Placed last, as the PLAN had it, the tool's own configure would fail on missing FLACs. The tool was built standalone in `$S/kit-build`.
4. **The tool renders max(cap + 0.5 s, 12 s)** so the natural −72 dB length can be measured. Output is still fixed-length and deterministic. The tool adds a per-pad `oversample` field (unused, all set to 1) and a ride "ping" layer.
5. **Mip FIR:** JUCE's design for the D3 spec comes out at even order 105. It is redesigned at order 106 (107 taps, odd) with the same β, then normalised to DC 1.
6. **Engine extras:**
   - Level and Master snap |dB| < 0.005 to unity gain.
   - Empty pads still increment `triggerCount` (ARCHITECTURE §7: they still flash).
   - Idle pads `skip()` their smoothers, which keeps output identical across block sizes.
   - MIDI is parsed from raw bytes, so sysex can't allocate.
7. **H4 noise test:** a 1e-7 st value sent through the host-normalised path rounds to exactly 0.5, which would prove nothing. The harness instead uses ±1 float ulp around 0.5 (about ±2e-6 st), plus a raw write of 1e-7 st.
8. **Scratch verification build:** a full-repo scratch configure tries to fetch another plugin's ONNX dependency. The scratch build used `SKIP_PLUGINS` = every plugin except this one. The shared `build/` was configured only after the approved FLACs existed.

## Known follow-ups

- The factory slug and name table is duplicated in `DrumEngine.cpp` and in Stage 1's `kFactoryKit` (`PluginProcessor.cpp`). H2 catches drift; fold them into one table in 2.3 or 3.1.
- The retire list grows with each load until the next `prepare`. The reaper that replaces it is 2.3 scope.
- The `paramAt` unused-function warning in state-check predates this stage (Stage 1).
- `.claude/agent-memory/dsp-agent.md` is over its line budget (the dsp-agents appended entries without trimming). Not committed here because it is a foreign path.

## Next

2.2: AD envelope, Decay/Attack, the 3 ms retrigger, choke and CC 120/123 fades, and the SVF filter.
