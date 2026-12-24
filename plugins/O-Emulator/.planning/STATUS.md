---
version: 1.12.4
plugin: O-Emulator
stage: 4
phase: verify
status: stage_4_polish_verify_partial_human_gates_pending
last_updated: 2026-12-23
complexity_score: 5.0
staged_implementation: true
orchestration_mode: true
next_action: stage_4_human_gates_logic_pro
next_stage: 4
ready_for_implementation: true
contract_checksums:
  brief: sha256:334b83d216a014678702b5cc20f08a84029b540f7c81e92e94df980e696ea01a
  parameter_spec_draft: sha256:6b6abad34dd0640ab4ba554a710342d8a9fdb7e05e4fc6cbaf4fa32ec7b9f5d5
  parameter_spec: sha256:b38a4b91ebd4b3118f6556869e151332f8670f0dc10b9ee6ed8ee4708a22d770
  architecture: sha256:afa8e778cd9beef0ed6b227d5b45ef1325c1d4e236c2c80da86aeb47bcac7a67
  roadmap: sha256:14000c30527a64adac26a98686d567c86955951012909d33b31ae63df0612402
---

# O-Emulator Status

## Current Position

Stage: 4 (Polish) — verify ⚠ PARTIAL (2026-08-21): automated ✓, human gates pending
Phase: verify (automated) complete → next: 6 human gates in Logic Pro + factory-preset audition
Status: VERIFICATION.md written — independent re-run all green: harness ALL PASS digest-identical (9cf6baa8d3b61b14 / b23fe10b74526fab / dad157a01f7c393f), pluginval 10 VST3+AU SUCCESS, auval PASS, bridge audit 10↔10 (name sets match exactly, index.html 0 direct), one binary-data target, 16 factory presets + sentinel 1.0.0, install clean; REQUIREMENTS 14/15 complete, UI-01 stays partial until the Logic Pro pass flips it
Progress: [###################.] 98%

## Phase Progress

### Stage 1: Foundation
| Phase | Status | Date | Skipped |
|-------|--------|------|---------|
| discuss | ✓ | 2026-08-20 | |
| research | ✓ | 2026-08-20 | (ran in main checkout; RESEARCH.md copied here) |
| plan | ✓ | 2026-08-20 | (ran in main checkout; PLAN.md copied here) |
| execute | ✓ | 2026-08-20 | |
| verify | ✓ | 2026-08-20 | |

### Stage 2: DSP
| Phase | Status | Date | Skipped |
|-------|--------|------|---------|
| discuss | ✓ | 2026-08-20 | (ran in main checkout; CONTEXT.md moved here) |
| research | ✓ | 2026-08-20 | (ran in main checkout; RESEARCH.md moved here) |
| plan | ✓ | 2026-08-20 | (ran in main checkout; PLAN.md moved here) |
| execute | ✓ | 2026-08-20 | |
| verify | ✓ | 2026-08-20 | |

### Stage 3: GUI
| Phase | Status | Date | Skipped |
|-------|--------|------|---------|
| discuss | ✓ | 2026-08-21 | |
| research | ✓ | 2026-08-21 | |
| plan | ✓ | 2026-08-21 | |
| execute | ✓ | 2026-08-21 | |
| verify | ⚠ | 2026-08-21 | (automated ✓; human gates → Stage 4) |

### Stage 4: Polish
| Phase | Status | Date | Skipped |
|-------|--------|------|---------|
| discuss | ✓ | 2026-08-21 | |
| research | ✓ | 2026-08-21 | |
| plan | ✓ | 2026-08-21 | |
| execute | ✓ | 2026-08-21 | (automated tasks 1–7 + 9 done; task 8 human gates → verify) |
| verify | ⚠ | 2026-08-21 | (automated ✓ independently re-run; 6 human gates in Logic Pro pending) |

## Completed So Far

**Ideation:** ✓ Complete
- Creative brief, requirements (15), draft parameters (5)

**Stage 2 discuss phase:** ✓ Complete (2026-08-20)
- `stages/2-dsp/CONTEXT.md`: reverb register-model-first, closed-loop encoders, harness gate per phase + one /plugin-verify, internal-probe validation

**Stage 2 research phase:** ✓ Complete (2026-08-20)
- `stages/2-dsp/RESEARCH.md`: JUCE 8.0.14 APIs verified from source (DryWetMixer ctor-sizing gotcha, Interpolators consumed-count semantics, Butterworth Q table for 8th-order AA); O-Bitrot harness identified as primary template with exact files/probe bodies to copy; fixed-chunk FIFO precedents (O-Octagon GainStage counter, O-Texture OverlapAddProcessor, O-Bitrot CodecStage); no reusable DSP modules — all codec/resampler/reverb code net-new; dsp-agent.md pitfalls mapped to phases

**Stage 2 plan phase:** ✓ Complete (2026-08-20)
- `stages/2-dsp/PLAN.md`: 20 tasks across the 4 ROADMAP phases (2.1 SNES end-to-end 8 tasks, 2.2 PS1+reverb 3, 2.3 quantizers+switching 4, 2.4 age+polish 5); resolves research open items (per-phase digest anchors with re-anchor discipline, kMaxWetLatencySamples=1024, Butterworth Q table, 5 ms crush micro-fades); two `⟨STAGE-1⟩` placeholders (harness CMake target name, final param IDs) — resolve against Stage 1 artifacts before execution

**Stage 0:** ✓ Complete
- Plugin type: Audio Effect (retro console emulation, stereo in/out)
- Complexity tier 3, research depth DEEP
- 9 features researched and documented (5 codecs, resampling, output stages, SPU reverb, age model, crush macro, mix, switching, invariance infra)
- Professional examples researched: 5 (Plogue Chipcrusher, D16 Decimort 2, Inphonik RX950, C700/SnesPass, psx-reverb ports)
- JUCE classes verified against local 8.0.14 source: Interpolators::Lagrange/WindowedSinc, dsp::DryWetMixer (+setWetLatency), dsp::IIR ArrayCoefficients, dsp::FirstOrderTPTFilter; dsp::Oversampling rejected (2^N only)
- All HIGH/MEDIUM risks have documented fallbacks (SPU reverb → tuned Schroeder; closed-loop → open-loop encoders; arbitrary-ratio → integer-divisor rates)
- Complexity score: 5.0 (capped) — Staged implementation (DSP 4 phases, GUI 2 phases)
- ARCHITECTURE.md + ROADMAP.md documented

## Completed — Stage 1 Execute (2026-08-20)

- CMake target `OEmulator` (PLUGIN_CODE OEmu), APVTS 5 binding params, stereo passthrough shell, GenericAudioProcessorEditor
- Render harness scaffolded (P0 contract / P1 passthrough / P2 ragged invariance) — ALL PASS, baseline digest `fnv1a64=28e7675cdbec475c`
- Installed `O-Emulator-dev.{vst3,component}`; auval registered; **pluginval strictness 10 SUCCESS VST3+AU (COMPAT-01)**
- PLUGINS.md own row → 🚧 Stage 1
- Details: `stages/1-foundation/SUMMARY.md` (incl. reconciliation of discuss-worktree + plan-main-checkout strands)

## Stage 1 Verification (2026-08-20)

- ✅ VERIFIED — `stages/1-foundation/VERIFICATION.md`
- COMPAT-01 → complete (pluginval strictness 10 SUCCESS VST3+AU, independently re-run)
- Harness re-run ALL PASS (18 checks), digest matches baseline `28e7675cdbec475c`
- REQUIREMENTS.md updated: 1 complete, 14 deferred to stage-2/3

## Completed — Stage 2 Execute (2026-08-20)

- Full DSP engine: 5 codec round-trips (BRR, SPU-ADPCM, DPCM, GB 4-bit, Genesis 8-bit+ladder), console-domain resampling (Gaussian/ZOH), psx-spx SPU reverb @ 22.05 kHz, per-console output stages, age model (bed/hum/dulling/drift), crush macro with 5 ms micro-fades, 30 ms equal-power console crossfade, DryWetMixer latency-paired mix (116 samples @ 48 kHz, constant across modes)
- Harness: 52 checks ALL PASS; digest anchors re-anchored per discipline (active: 9cf6baa8d3b61b14 / b23fe10b74526fab / dad157a01f7c393f); CPU ratio 0.017; offline==realtime bit-identical
- PERF-01 audit clean; installed `O-Emulator-dev.{vst3,component}`; auval registered
- Details + deviations: `stages/2-dsp/SUMMARY.md`

## Stage 2 Verification (2026-08-20)

- ✅ VERIFIED — `stages/2-dsp/VERIFICATION.md`
- Harness independently re-run: 52 checks ALL PASS; digest anchors match (9cf6baa8d3b61b14 / b23fe10b74526fab / dad157a01f7c393f)
- pluginval strictness 10 re-run post-Stage-2: SUCCESS VST3 + AU; auval SUCCEEDED (aufx OEmu OuDv)
- REQUIREMENTS.md: 12 stage-2 requirements pending → complete (13/15 total complete; UI-01/UI-02 remain for stage-3)
- RT-safety spot-check: allocation sites confirmed prepare-path only

## Completed — Stage 3 Discuss (2026-08-21)

- `stages/3-gui/CONTEXT.md`: Ouaricon Naturalist aesthetic (dino-skeleton specimen, unused elsewhere); segmented console selector top + info readout (`BRR 4-bit · 32 kHz · Gaussian` style, static JS table) + single row of 4 knobs, ~620×400; per-console accent color within the earth-tone palette; drag + double-click value entry (O-ReverseDelay + O-Prism families); preset-manager deferred to Stage 4 (header reserves space)
- Constraints noted: parameter-spec frozen; avoid the watermarked Adobe Stock paper texture; segmented control is a deliberate deviation from the template's 4+-choice dropdown default

## Completed — Stage 3 Research (2026-08-21)

- `stages/3-gui/RESEARCH.md`: O-Bitrot identified as primary template (same aesthetic, proven `.seg` segmented combos via `getComboBoxState`, WebView+harness coexistence, clean paper.jpg md5-verified); 5 per-console accent hexes designed with contrast numbers (plum/slate/brick/olive/teal, all ≥3.66:1 vs paper); dino PNG verified (1007×665 RGBA, real alpha, wide 1.96:1 content bbox → crop+WebP, right-bleed placement numbers); knob = O-Bitrot setupKnob base + O-Prism attachValueEntry on dblclick (reset → Alt-click); window 620×430; preset-load freshness needs NO revision counter (zero native fns, relay listeners fire on preset load); CMake needs only binary-data target + editor sources (WebView flags pre-planted Stage 1)

## Completed — Stage 3 Execute (2026-08-21)

- WebView GUI: Naturalist frame 620×430, 5-segment console selector + per-console accents + static info readout, 4×60px knobs (drag/shift/wheel/dblclick entry/Alt-reset), dino specimen overlay; 5 relays + 5 three-arg attachments, zero native fns
- Details + deviations: `stages/3-gui/SUMMARY.md`

## Stage 3 Verification (2026-08-21)

- ⚠ PARTIAL (automated ✓) — `stages/3-gui/VERIFICATION.md`
- Independently re-run: harness ALL PASS, digest anchors identical to Stage-2 baseline; pluginval strictness 10 SUCCESS VST3+AU; auval `* * PASS`
- Audits: bridge 0↔0, `window.__JUCE__` 0 authored, param IDs = binding spec, paper.jpg md5 clean, one binary-data target, no hyphenated resources, harness CMake untouched
- REQUIREMENTS.md: UI-01 → partial (human gates only); UI-02 → deferred to stage-4 (preset manager lands there)
- 6 human DAW checks pending (visual pass, crossfade audibility, knob feel, automation refresh, preset reload, console errors) — fold into Stage 4

## Completed — Stage 4 Discuss (2026-08-21)

- `stages/4-polish/CONTEXT.md`: preset-manager v1.0.6 vendored + 15+ factory presets (2 per-console signatures ×5 + ~5–8 cross-console utility), flat alphabetical, authored in denormalized values; 6 inherited human gates run in Logic Pro (inspector check via dev Standalone); final validation (pluginval 10, auval, harness digests unchanged, CHANGELOG, docs); release target = local install only
- Constraints: bridge audit counts change when preset-manager adds native fns (re-anchor the grep-diff), applyPresetJson resets to defaults first, no "/" in preset names, harness must stay digest-identical (UI-layer-only change)

## Completed — Stage 4 Research (2026-08-21)

- `stages/4-polish/RESEARCH.md`: O-Bitrot v1.13.0 confirmed reference (newest preset work, same aesthetic); house pattern is `ouaricon_add_module(OEmulator preset-manager)` — canonical header via include dir + JS configure-copied to `Source/ui/public/modules/` (gitignored), NOT vendoring; module already carries WR-01 reset-to-defaults, sentinel-gated factory writes, name sanitization, migration hook (unused at v1.0.0); editor registers 10 native fns (dialog fns: hoisted SafePointer, bare-return on dead editor, `{success,name}` DynamicObject); bridge audit re-anchors 10↔10 with JS hits in the generated module file, index.html stays 0; factory presets authored denormalized in C++ + one `convertTo0to1` batch pass, all 5 IDs per preset; flat list ⇒ pass prev/next straight to the JS module (no walker override); harness compiles the new processor member cleanly and digests must stay identical

## Completed — Stage 4 Plan (2026-08-21)

- `stages/4-polish/PLAN.md`: 9 tasks — (1) CMake `ouaricon_add_module` + UIResources JS, (2) processor member + state-fn delegation w/ pluginVersion attribute, (3) factory bank: 16 presets with exact denormalized values (10 console signatures + 6 utility, all 5 IDs each, convertTo0to1 batch), (4) 10 native fns (SafePointer-local, bare-return on dead editor, `{success,name}`), (5) preset-band UI (module prev/next, armed delete confirm, mount last, no menu), (6) automated gates — harness digests must stay identical, pluginval 10, auval, bridge audit 10↔10, (7) install, (8) 6 Logic Pro human gates + preset audition, (9) CHANGELOG/PLUGINS.md/REQUIREMENTS.md closure
- Research open items resolved: no click-menu in v1.0; CHANGELOG single 1.0.0 section; band width settled at visual gate

## Stage 4 Verification (2026-08-21)

- ⚠ PARTIAL (automated ✓) — `stages/4-polish/VERIFICATION.md`
- Independently re-run: harness ALL PASS, digest anchors identical (preset-manager confirmed UI/state-layer only); pluginval strictness 10 SUCCESS VST3+AU; auval `* * PASS`
- Audits: bridge 10↔10 with exact name-set match, index.html 0 direct calls, `__JUCE__` 0 authored, one binary-data target, 16 factory JSON + sentinel 1.0.0, install clean (no alternate-variant orphans), PLUGINS.md single row
- 6 human gates + factory-preset audition pending in Logic Pro; UI-01 flips to complete when they pass

## Improvement — v1.12.4 (2026-12-23)

- The first block after `prepareToPlay` snaps the dry/wet mixer to the Mix setting (`firstBlockSincePrepare`); it used to fade in from fully wet over 50 ms. Done in `processBlock`, not in `prepareToPlay`, so a session restored between the two is covered. Later Mix moves and preset loads ramp as before.
- Changed renders: first 50 ms of Parallel Grit, Subtle Glue and Tape Wash (the presets with Mix below 100 %). Everything from 50 ms on, and everything at Mix 100, is bit-identical to 1.12.3.
- Gate: `tests/bypass-gate` M1-M5; `--hashes` prints a second hash from 50 ms on.
- Listening check pending: start of playback with those three presets.

## Improvement — v1.12.3 (2026-12-23)

- `processBlock` runs the dry/wet mixer and the engine in pieces of at most the prepared block size (`preparedBlockSize`). `DryWetMixer` keeps only nextPowerOfTwo(prepared) dry samples and dropped the rest of a longer host block, so with Mix below 100 % the dry signal was lost.
- Gate: `tests/bypass-gate` L1-L6; `--hashes` compares two builds at normal block sizes (3840 renders identical to 1.12.2).
- Listening check pending: offline bounce with Mix below 100 %.

## Improvement — v1.12.2 (2026-12-22)

- Host bypass holds the reported latency (`processBlockBypassed`, `Source/dsp/HostBypass.h`); it was undelayed, 7.5 ms early at 48 kHz (review finding O-Emulator-1). On return the engine and mixer are reset and the output stays on the bypass path for one latency, then crossfades over 10 ms.
- Gate: `tests/bypass-gate` (`-DOUARICON_BUILD_TESTS=ON`, target `O-Emulator-bypass-gate`; `--dump <file>` for old/new preset comparison). Active renders bit-identical to 1.12.1.
- Open: O-Emulator-2 (stop / locate does not clear the engine).
- Listening check pending: toggle bypass in Logic on a playing track.

## Improvement — v1.6.0 (2026-12-14)

- Band-limited zero-order hold for NES / GB / Genesis (`Source/dsp/BandLimitedHold.h`, `ConsoleResampler::upsampleZohBandLimited`): fixed 21 kHz linear-phase kernel at the exact console-edge times, so the hold images no longer fold around the host Nyquist. Latency, priming and wet/dry alignment unchanged; SNES/PS1 bit-identical.
- Harness gates ZR1 (upsampler alone, 0.00 dB across 44.1/48/96 k; legacy control 24-34 dB), ZR2 (end to end, ≤ 1.92 dB, floor −30 dB; Genesis control 8.5 dB), ZR-S (look-ahead starvation 0 at age 100). Switch-matrix anchor re-recorded (eb4459b6e36815ea).
- Built + installed; listening check in a DAW (NES/GB/Genesis at 44.1 k vs 96 k) pending.

## Improvement — v1.6.1 (2026-12-14)

- Exact silence: NES DPCM hold-on-silence (counter parks on 64 after 10 ms of sub-LSB input; pre-parked from reset; resume = ordinary ±2 step), GB `WaveQuantizer` and `GenesisDac` decode relative to their zero code (start/reset thump removed), `OutputStage::settleIfSilent` clears LP/DC states on an all-zero chunk with residue < −240 dB (JUCE snapToZero is a no-op on arm64).
- Harness gates SG1 (5 consoles × crush 0/50/100, bit-zero from sample 0) and SG2 (NES post-burst tail bit-zero, codec resume ≤ 2/64). ZR2 NES floor −20 dB (DPCM intermod bands are a chaotic realization; ZR1 stays the exact NES gate). Switch-matrix anchor re-recorded (9e1cd4dee30f8849); SNES/PS1 anchors bit-identical.
- Listening check pending: NES idle silence at Crush 0/100, resume on a quiet fade-in, GB/Genesis no thump on insert or console switch.

## Improvement — v1.12.0 (2026-12-15)

- Age bed: 60/120/180 Hz mains hum → video buzz (band-limited 59.94 Hz frame pulse, closed-form r^k harmonic sum, N 125 / 7.49 kHz, + 15.734 kHz line whine −15 dB re pulse), same −80 → −54 dB map and program gating. Pitch drift retired (crystal clock); drift code kept only behind `legacyAgeForTest`. Drift-headroom latency term dropped — reported latency identical at 13 rates (L12).
- Harness: G4 → crystal clock, VB1–VB5 + L12 new; anchors 185233f8 / 9acf02b2 / e5719e62; `LegacyAgeScope` reproduces 1.11.0 bit-exact.
- Listening check pending: high-Age presets (NES Basement 70, Tape Wash 65, SNES Worn Cart 60, GB Pocket Speaker 55, PS1 Demo Disc 45). FR/zh tooltip copy for Age/Mix awaiting review.

## Improvement — v1.11.0 (2026-12-15)

- SNES / PS1 Crush rebuilt around the SOURCE SAMPLE RATE (`Source/dsp/SourceRatePath.h`): AA sinc at the source Nyquist → 32→8 kHz (SNES) / 22.05→8 kHz (PS1) → codec → Gaussian on the chip's pitch counter → 32 k / 44.1 k mixer → clean sinc to host. Shift floor + AA-open retired on these two; drive kept. Shared counter = constant delay, click-free glides.
- Latency 140 → 362 at 48 kHz (7.5 ms; PS1 28-sample block at 8 kHz). Harness SR1–SR6 + PV gates; anchors fd6fd0ab / 8da90ea0 / 77eb0d3b; `LegacyCrushScope` reproduces 1.10.0 bit-exact. 8 SNES/PS1 presets re-voiced (4 values changed).
- Listening check pending: Crush sweep on SNES / PS1 (glide, darkness at 8 kHz), re-voiced presets, PDC in Logic with the larger latency.

1. Run the 6 human gates in Logic Pro (checklist in `stages/4-polish/VERIFICATION.md`) + audition the 16 factory presets
2. Report results — pass flips UI-01 → complete, stage 4 → ✅ VERIFIED, plugin complete

**Note:** UI mockup phase skipped (user decision, 2026-08-20). parameter-spec.md was promoted directly from parameter-spec-draft.md + ARCHITECTURE.md Parameter Mapping and is the BINDING Stage 1+ contract. Stage 3 (GUI) will design the UI from the brief's UI Concept (console selector focal + 4 macro knobs) without a pre-existing mockup.

## Context to Preserve

- Architecture: `plugins/O-Emulator/.planning/research/ARCHITECTURE.md`
- Roadmap: `plugins/O-Emulator/.planning/ROADMAP.md`
- Stage 0 context: `plugins/O-Emulator/.planning/stages/0-ideation/CONTEXT.md`
- Complexity 5.0, staged; highest risk = SPU reverb register-model port
- Constant worst-case latency across console modes; mix path uses exact setWetLatency pairing
- GPL hygiene: implement codecs from specs, never port blargg/Nuked GPL code

## Files Created

- plugins/O-Emulator/.planning/research/ARCHITECTURE.md
- plugins/O-Emulator/.planning/ROADMAP.md
- plugins/O-Emulator/.planning/stages/0-ideation/CONTEXT.md
- plugins/O-Emulator/.planning/parameter-spec.md (promoted from draft 2026-08-20, mockup skipped)
