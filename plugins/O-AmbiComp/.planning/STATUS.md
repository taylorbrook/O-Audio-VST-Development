---
plugin: O-AmbiComp
stage: 4
phase: verify
status: stage_4_verify_partial_c4_c7_and_windows_dispatch_open
last_updated: 2026-12-23
complexity_score: 5.0
staged_implementation: true
orchestration_mode: true
next_action: user_runs_c4_c7_and_pushes_main_for_t20_then_publish_major
next_stage: 4
ready_for_implementation: true
contract_checksums:
  brief: sha256:3934ae5557bd79b7a66e8e73081c517b6e505584a66210dc3dfa2ec08e1e5f48
  parameter_spec: sha256:1fc357f5ad0ecbc66dba3eda739fb780e78cf7c622d9e11bc5e54e0cfba9ac75
  requirements: sha256:c3a2c9723d67c5168d7721e1649b63e1c0000c32f70d6a4187e0ff36b225c277
  architecture: sha256:af999843043bad094b6c3ac06e66443e729296807fb440224101798240e02a4d
  roadmap: sha256:612188a03571a0718781308e4bcabfd6fea99ede065180c303686575ebab782e
---

# O-AmbiComp Status

## Current Position

Stage: 4 of 4 (Polish) — verify PARTIAL: automated side complete on 0.9.0, 24 of 24 requirements complete; hands-on session passed except the preset-save items C4–C7 (and the user-preset half of B8), which were not run; T20 (Windows validate-only dispatch) waits for the user's push
Status: 0.9.1 installed (VST3 + AU, dev branding; 0.9.0 plus the AU bypass fix of 2026-12-23, stage 4 otherwise unchanged); ping variant and `build-ping/` removed; French reviewed (96 of 96); `/publish O-AmbiComp --version major` is the user's call
Progress: [###################.] 95%

## Completed So Far

**Ideation:** ✓ Complete
- Core concept defined
- Parameters specified (19, draft spec written from the brief)
- Use cases identified
- Requirements extracted with acceptance criteria

**Stage 0:** ✓ Complete
- Plugin type defined: ambisonic insert effect (compressor + true-peak limiter), AmbiX orders 1–7, in == out
- Professional examples referenced: 4 (IEM OmniCompressor / DirectionalCompressor, Blue Ripple O3A Compressor and Brickwall, Noise Makers Ambi Limiter HD, O-Comp) — from the existing deep-dive, not re-researched
- JUCE modules identified: juce_audio_processors, juce_audio_basics, juce_dsp (StateVariableTPTFilter), juce_gui_extra (WebView, Stage 3)
- DSP feasibility verified: Stage 0 numerics (rotation recursion to order 7, limiter bounds, interpolator, gain-law alignment)
- Parameter ranges fixed: ARCHITECTURE.md → Parameter Mapping (19 parameters)
- Complexity score: 5.0 (capped; raw 10.0)
- Strategy: Staged implementation (`ambi-core` first)
- ROADMAP documented
- **Stage 0:** Research & Planning complete - ARCHITECTURE.md and ROADMAP.md documented (Complexity 5.0)

## Phase Progress

### Stage 1: Foundation
| Phase | Status | Date | Skipped |
|-------|--------|------|---------|
| discuss | ✓ | 2026-12-08 | |
| research | ✓ | 2026-12-08 | |
| plan | ✓ | 2026-12-08 | |
| execute | ✓ | 2026-12-08 | |
| verify | ⚠ partial | 2026-12-08 | host checks 2–6 pending |

### Stage 2: DSP
| Phase | Status | Date | Skipped |
|-------|--------|------|---------|
| discuss | ✓ | 2026-12-08 | |
| research | ✓ | 2026-12-08 | |
| plan | ✓ | 2026-12-09 | |
| execute | ✓ | 2026-12-09 | |
| verify | ⚠ partial | 2026-12-09 | listening checklist pending |

### Stage 3: GUI
| Phase | Status | Date | Skipped |
|-------|--------|------|---------|
| discuss | ✓ | 2026-12-10 | |
| research | ✓ | 2026-12-10 | |
| plan | ✓ | 2026-12-10 | |
| execute | ✓ | 2026-12-10 | |
| verify | ⚠ partial | 2026-12-11 | hands-on checks pending |

### Stage 4: Polish
| Phase | Status | Date | Skipped |
|-------|--------|------|---------|
| discuss | ✓ | 2026-12-11 | |
| research | ✓ | 2026-12-11 | |
| plan | ✓ | 2026-12-11 | |
| execute | ✓ T1–T19 | 2026-12-11 | T20 (Windows validate-only) waits for the push |
| verify | ⚠ partial | 2026-12-12 | C4–C7 and T20 open |

## Next Steps

0. **C4–C7 (user, about two minutes in Reaper, `O-AmbiComp-dev`):** save "Test" in the User folder and delete it; save as "Parallel" (refused, silently — decided: ships as it is); save "Export" to the Desktop (WR-05); a "/" in a name shows as "_"; a user preset's name does not change with the language (B8). A failure is a 0.9.1 page or editor fix
1. **Push `main` (user), then T20:** the validate-only Windows dispatch of the release workflow for O-AmbiComp (first MSVC compile of the plugin and `ambi-core`). An MSVC failure is 0.9.1. Fill the Windows line of `stages/4-polish/RELEASE-NOTES-1.0.0.md`
2. **`/publish O-AmbiComp --version major`** with `stages/4-polish/RELEASE-NOTES-1.0.0.md` at the changes prompt

**0.9.1 (2026-12-23, /improve lane; stage, open items and next action unchanged):** AU only. Host bypass on cut Lmax samples (221 / 240 / 480 at 44.1 / 48 / 96 kHz; 4, 9 and 16 channels), because JUCE's AU wrapper calls `reset()` itself on the switch. `Source/AuBypassReset.h` recognises that one call (first reset after the Bypass parameter went on, same thread, no block between, within 100 ms) and the engine runs on; every other reset clears as before. New `tests/au_bypass_check.mm` on the installed AU: 0.9.0 59 failures, 0.9.1 none. Harness 759 / 759 (nine new P-AUBYP rows; fault 15 fails the one row it must; F1–F15 re-run on the Stage 1 rows only); the other 750 rows print the 0.9.0 figures. VST3 108 renders identical to 0.9.0. auval `[4,4] [9,9] [16,16]`, pluginval 10 VST3 + AU. **Changed with it:** the detector is no longer restarted by a host bypass in the AU, so bypass off after less than about 3 s differs from 0.9.0 (as the Bypass button and the VST3 always did). **Limit:** a host that sets the Bypass parameter on and resets back to back on one thread is taken for the wrapper. The version number 0.9.1 is taken: a fix from C4–C7 or T20 is 0.9.2. Not listened to

**Stage 4 verify (2026-12-11 / 12):** PARTIAL. Forced recompile of the 0.9.0 sources: AU binary identical to the installed one, VST3 differs by 32 bytes inside the code signature (the installed dev VST3 carries a stale seal on `moduleinfo.json`, as do other installed dev plugins; reported, not fixed). Harness 750 / 750; F1–F14 136 / 204 / 83 / 132 / 7 / 33 / 60 / 1 / 5 / 6 / 4 / 3 / 1 / 14, 0 unexpected; preset rotation error ≤ 2.25e-07, ceiling −0.016 … −0.020 dB; G-RT 0; **G-CPU 2.656 %**; G-CURVE; auval on `OuAc` and `OuAp`; pluginval 10 VST3 + AU; all 14 UI gates. **Hands-on (user):** A host matrix, B interface, C1–C3 and C8, D listening pass; French sheet accepted whole — 96 flags flipped in `js/i18n.js` (no string changed, no version change). **Found:** the first report was "all pass", but `~/Library/O-AmbiComp/Presets/User` had never been created, so no Save dialog had been opened; the user confirmed C4–C6 were not run (C7 and half of B8 depend on a saved preset). **Decisions:** IN-17 (silent refusal) ships as it is; T20 left pending. COMPAT-03 and FUNC-08 complete (24 of 24). Ping variant removed. Details in `stages/4-polish/VERIFICATION.md`

**Stage 4 execute (2026-12-11):** T1–T19, four commits (ping variant, CODE_REVIEW.md, 0.8.0, 0.9.0). **Host checks 2–4 passed** (user; Logic offers the AU only on a surround strip and needs `ping-4-quad.wav`). **Review:** five seams and a refutation pass, 0 Critical / 8 Warning / 34 Info; all eight Warnings fixed in 0.8.0 with a gate each — a NaN input no longer leaves the sidechain filters dead (fault 12), `reset()` overridden (fault 13), the 14 G-CLICK sweep rows really sweep (κ 1.00–1.11 of 2.0; fault 14), meter backlog on editor open, Save dialog folder, decimal comma, captions over the curve, settings tooltips beside the popover; ping capture compiled only into the ping variant. The 687 earlier rows unchanged. **0.9.0:** nine factory presets from `Source/FactoryPresets.h`, Makeup / Bypass / SC Listen excluded, names in three languages, harness home redirect. Harness 750 / 750; F1–F14 0 unexpected (136 / 204 / 83 / 132 / 7 / 33 / 60 / 1 / 5 / 6 / 4 / 3 / 1 / 14); preset rotation error ≤ 2.25e-07, ceiling −0.016 … −0.020 dB; G-RT 0; G-CPU 2.872 %; auval `[4,4] [9,9] [16,16]` on both variants; pluginval 10 VST3 + AU with editor tests; nine factory files with sentinel 0.9.0. Deviation: F1 fails 24 of 27 preset ROT rows ("Ceiling Only" has ratio 1). Details in `stages/4-polish/SUMMARY.md`

**Stage 4 execute, Phase 4.0 (2026-12-11):** gate 3→4 passed (build, pluginval 10; review checkpoint skipped, T4–T5 are the review). T1 `CMAKE`: with `OAMBICOMP_PING_EDITOR=ON` the plugin takes code `OuAp`, product name `O-AmbiComp-Ping`, bundle ID `com.ouaricon.O-AmbiComp-Ping`; option-off reconfigure in `build/` left ninja with no work and the VST3 / AU binaries equal to the installed 0.7.1 by SHA-256; `resolve-target.sh` prints `O-AmbiComp` twice; `build-ping/` ignored. T2: ping variant built in `build-ping/` from the 0.7.1 sources and installed beside 0.7.1; `auval -a` lists `OuAc` and `OuAp`, `auval -v` passes on both (`[4,4] [9,9] [16,16]`); seven ping files regenerated. **STOP at T3.**

**Stage 4 plan (2026-12-11):** **User decisions D1–D8:** `output_gain`, `bypass` and `sc_listen` excluded from presets; no preset sets `auto_gain`; factory names localised by a page-only ladder; host checks 2–4 on the ping variant BEFORE the review; **Stage 4 ends at 0.9.x and `/publish O-AmbiComp --version major` makes 1.0.0** (replaces CONTEXT's "1.0.0 built"; `/publish` waits for the verify session); CHANGELOG has a header only, the 1.0.0 entry text is prepared in `stages/4-polish/RELEASE-NOTES-1.0.0.md`; user pushes `main` for a validate-only Windows dispatch once 0.9.x is gated; the Public Domain Mark third-order set counts and real-material listening stops at fourth order. 20 tasks: Phase 4.0 T1–T3 (ping variant with code `OuAp` in `build-ping/`, user STOP), 4.1 T4–T7 (review in five seams, refutation pass, fixes, 0.8.0), 4.2 T8–T13 (harness home redirect, `FactoryPresets.h` with nine presets, rows G-PRESET-TABLE / FILE / ROT / CEIL, fault 11, page ladder, 0.9.0), 4.3 T14–T20 (French sheet, listening material, CHANGELOG header and notes, registry, install and sweep, verify checklist, Windows dispatch). STOP points: T3 results, a finding that needs a shared-module or audio change, a Stage 2 row changing value, G-CPU above 5 %, a preset failing ROT or CEIL, the push before T20

**Stage 4 research (2026-12-11):** read of sources, module, gates and release workflow; nothing built. **F1:** a preset load resets every parameter to its default first, Makeup, Bypass and SC Listen included — `setExcludedParameters` is the guard. **F2:** the Ceiling tooltip already has the 4× / 16× sentence in three languages (0.7.0); no page edit needed for the known limits. **F3:** `/publish` always bumps the version and writes its own CHANGELOG entry. **F4:** `~/Desktop/O-AmbiComp-ping/` is gone (regenerate with `make_ping.py`). **F5:** the harness needs a `CFFIXED_USER_HOME` redirect once factory presets exist. **F6:** `/improve-review` rejects a plugin still in development; fixes run in execute. Presets are a C++ table (plain units, shared with the harness), not files; localised names need a literal `setLabel` ladder in the page (first in the suite). The ping build can stay installed beside the release build with plugin code `OuAp`, built in its own single-plugin tree. Listening material: Karinding FOA (CC BY 4.0), IEM / sonible Zylia scenes (third order, Public Domain Mark, channel order unstated), EigenScape (fourth order, CC BY 4.0); nothing real above fourth order. Open for the user: D1–D8 in `stages/4-polish/RESEARCH.md` §10

**Stage 4 discuss (2026-12-11, user):** 8–10 factory presets by use case (none sets `makeup` / `output_gain`, each gated on G-ROT and G-CEIL); all open human lists plus COMPAT-03 in one session at Stage 4 verify; target 1.0.0 ready for `/publish` (no tag in this stage); code review to `CODE_REVIEW.md`, Critical and Warning fixed in-stage; user reviews French from a sheet, Chinese stays `mt`; research finds CC BY HOA recordings (kept outside the repo); Windows = source gate + release CI; Ceiling tooltip sentence and CHANGELOG notes for the 4× / 16× figure and the unlimited SC Listen. Details in `stages/4-polish/CONTEXT.md`

**Stage 3 verify (2026-12-11):** PARTIAL — automated side complete, hands-on pending. Pass 1 on 0.7.0: forced recompile byte-identical to the installed bundles; every gate of SUMMARY §2 re-measured and passing (harness 686/686, F1–F10 112 / 204 / 83 / 132 / 7 / 6 / 50 / 1 / 5 / 6, UI gates, validators). **Finding:** with host blocks longer than the 30 Hz timer period (2048 samples and up) the read-and-reset maxima read idle on most ticks — readouts sawtooth (In −10.0 … −11.4 at 4096), a limiter segment flickers, the GR history combs. **0.7.1 (user, same day):** per-meter fresh flags in `readAndResetUiMeters()`, `Source/UiMeterHold.h` in the editor (hold between blocks, idle after 15 ticks, which also hides the stale dot of SUMMARY §5), harness row M-BLOCK. Audio path untouched. On 0.7.1: harness 687/687, controls unchanged, G-RT 0, G-CPU 2.703 % (load ≈ 6 from other sessions), G-CURVE, auval `[4,4] [9,9] [16,16]`, pluginval 10 VST3 + AU with editor tests, binding probe 156, check-i18n 51, check-ui-labels, boot, Windows gate. UI-01…03 complete (22 of 24). Execute had left this file at "plan complete"; corrected

**Stage 3 execute (2026-12-10):** four commits — 0.4.1 `7f166c59` (meter sources), 0.5.0 `471caee1` (WebView editor, page skeleton), 0.6.0 `d28ce3bc` (binding, meters, readouts), 0.7.0 `dacc3a4e` (tooltips, preset bar, settings; installed). Fluted dial instead of the vine arc (user, T1 approval). Details in `stages/3-gui/SUMMARY.md`

**Stage 3 plan (2026-12-10):** written before the mockup by user decision; the mockup is T1 with an approval stop. **User decisions:** F1 option A (engine publishes a full-order level in and the envelope level; audio bit-identical), F2 yes (read-and-reset meter atomics in the adapter), Stage 1 editor kept as `PingEditor` behind `OAMBICOMP_PING_EDITOR` (default OFF). Claude defaults, open to change before execute: `RMS` / `Peak` / `Auto` / digits exempt and `Field energy` / `Omni (W)` translated; three languages from the first page commit (check-i18n is repo-wide); versions 0.4.1 / 0.5.0 / 0.6.0 / 0.7.0, only 0.7.0 installed. 20 tasks: Phase 3.0 T1–T4 (mockup, meters, rows M-LEVEL / M-ENV / M-HOLD, fault F10, G-CPU re-take), 3.1 T5–T9 (PingEditor, glossary, page skeleton, WebView editor, gate fixtures), 3.2 T10–T15 (knobs, toggles / selects, transport, LED columns + ballistics gate, curve + dot + history with G-CURVE against `GainComputer.h`, header readout), 3.3 T16–T20 (tooltips, preset bar, sweep, install, auval + pluginval 10). STOP points: mockup approval, a Stage 2 row changing value, G-CPU above 5 %, a control beyond the 19, a shared-module change

**Stage 3 research (2026-12-10):** run before the mockup (user). Read of the sources and gate scripts, nothing built. **F1:** `meterLevelInDb` is the peak of the detector feed (`AmbiCompEngine.cpp:521`), not the full-order input of PLAN-2 P19; it differs with a sidechain filter, Omni (W) or a detector order below the track order, and sits 3 dB off the RMS level the compressor uses. **F2:** the atomics hold the last block only; a 30 Hz timer never reads 68 % of blocks at 512 samples, 96 % at 64. **F3:** `setSize (kWidth, kHeight)` is invisible to the gates (numeric literals only). Recommended: engine publishes a true full-order level in plus the envelope (audio unchanged), four read-and-reset atomics in the adapter, meter events through `emitEventIfBrowserIsVisible` (O-ParametricEQ form). Port list from O-Comp, relay table, gate list and the four missing gate files in `stages/3-gui/RESEARCH.md`. **Open for the user:** F1 option A or B, F2, choice-face translation, ping readout

**Stage 3 discuss (2026-12-10, user):** held before the mockup, as its brief. Three sections side by side (Compressor | Detector / sidechain | Limiter), about 900 × 560, fixed size; transfer curve + GR history canvases (no DSP change, four existing meter atomics); O-Comp LED columns and plain knobs. Claude defaults: ceiling marker on the level-out meter, limiter section dimmed when off, header order readout, SC Listen tooltip says the audition is not limited. Open for the plan: the temporary editor's ping readout goes with it — run host checks 2–6 first or keep it behind a debug flag

**Stage 2 verify (2026-12-09):** PARTIAL — automated side complete, listening pending. Forced recompile; relinked VST3 / AU byte-identical to the installed 0.4.0 bundles. Harness 669/669; controls F1–F9 fail 112 / 204 / 83 / 132 / 7 / 6 / 50 / 1 / 5 rows, 0 unexpected; every thin margin of SUMMARY §4 reproduces to the digit. **G-CPU re-taken unlocked: 2.458 % of one core** (limiter off 0.533 %) — the figure is the engine, not machine load. G-ROT under F3 / F5 / F6 measured (1.14e-07 / 1.82e-07 / 3.45e-07, pass as documented). auval + pluginval 10 (VST3 + AU, editor tests) pass. FUNC-02…07, DSP-01…06, PERF-01, PERF-02, QUAL-01 complete (19 of 24). Notes for later stages: SC Listen is not limited (audition); 16× true peak reads up to +0.446 dB over the set ceiling (4× definition, user decision) — both manual material; no Stage 2 code review on record

**Stage 2 execute (2026-12-09):** three commits — 0.2.0 `203effe7` (linked compressor core, harness split), 0.3.0 `e3d7b8ff` (detector options), 0.4.0 `f72cdc32` (true-peak limiter, SUMMARY). Harness 669/669 (85 Stage 1 + 210 + 168 + 206); controls F1–F9 fail 112 / 204 / 83 / 132 / 7 / 6 / 50 / 1 / 5 rows, 0 unexpected. G-ROT max 4.57e-07; null bit-exact incl. idle limiter and recovery after a burst; G-CEIL (a) worst −0.0098 dB re the set ceiling; 16× reference +0.446 dB; G-RT 0 allocations (engine and processor); G-CPU 2.33 % of one core at 64 ch (**screen locked, load ≈ 19 — re-take in verify**); auval + pluginval 10 (VST3 + AU) pass. **User decisions during execute:** parameter ramps are a slope-continuous cubic (smoothstep from rest) instead of linear — linear read κ 2.5–5.2 on five step events against 2.0, cubic 1.01–1.93; 0.02 dB detector-side ceiling margin (one row read +0.0102 against +0.01); G-CEIL (b) limit +0.7 dB instead of +0.3 (4× definition kept, figure reported); F1 G-ROT control minimum 1e-3 instead of the predicted 1e-2. Harness finding: full-order rE is blind to an order-1 fault on a single plane wave — G-DIR b now takes the worst truncated decode order. Gate 1→2 passed; its interactive review checkpoint was skipped with a recorded justification. Thin margins: `sc_listen` on → off κ 1.93 of 2.0, threshold −60 → 0 1.74

**Stage 2 plan (2026-12-09):** R1 decided by the user: **floating detector floor** `min(−60, T − k/2)` (the fixed −120 dB of the discuss phase is dropped). R2–R7 adopted. 16 tasks: Phase 2.1 T1–T6 (headless engine in `Source/dsp/`, adapter, harness split with a job-file child protocol and two render tiers, G-ROT / G-DIR / G-PROF / G-SKEW / G-NULL / G-CAL / G-GAIN / G-BLK / G-FLOOR, faults F1–F5), Phase 2.2 T7–T10 (hand-rolled SVF, SC Listen, RMS, `d_n`; G-CLICK / G-NAN / G-RT, faults F7 / F8), Phase 2.3 T11–T16 (true-peak detector, gain law with A/B chains; G-CEIL / G-CPU, faults F6 and new F9 = lookahead warm-up of 1; install, auval, pluginval 10). All ramps built in 2.1 (ahead of ROADMAP's 2.2); `ceiling` ramped as linear gain; Quad remap not built unless host check 3 fails. STOP points with the user: `sc_listen` and `lookahead` κ above 2.0, G-CEIL (a) above +0.01 dB, G-CPU above 5 %

**Stage 2 research (2026-12-08):** seven experiments, scripts in `stages/2-dsp/research-numerics/`. Fixed −120 dB floor delays every onset from silence by 0.69 × attack against O-Comp (+6.9 ms at 10 ms); floating floor `min(−60, T − k/2)` recommended (R1, user). G-ROT float floor 5e-8…1e-7 (1e-5 has a margin of 100). JUCE's out-of-line SVF costs 2.0 % of a core at 64 channels, a hand-rolled sample-major loop 0.22 %; whole engine ≈ 1.2 % (gate 5 %). Release recursion as written never returns to 1.0f: deficit form (R3) and `req ≥ 2⁻²⁰` (R4). Warm-up `Lmax` confirmed. G-NULL needs a unity fast path (denormal × 1.0f is 0 under FTZ, R6). Ratio smoothed as `1 − 1/R` (R2; a linear ramp of R reads 59× on a 20 → 1 step). G-CLICK thresholds and faults F7 / F8 in RESEARCH.md §8 (R7)

**Stage 2 discuss (2026-12-08, user):** host checks not run, proceed (Quad remap conditional on check 3); detector level floor −120 dB instead of O-Comp's −60 dB; one cycle with three commits (0.2.0 / 0.3.0 / 0.4.0, each phase's gates pass before the next), one installed build at the end; if G-CPU misses, optimise first and keep D = 12

**Stage 1 verify (2026-12-08):** PARTIAL. Everything automated re-measured on a forced recompile (installed bundles byte-identical to the build): `ambi-core` 8/8 with 8 controls failing, harness 85/85, F2 / F4 fail as required, auval `[4,4] [9,9] [16,16]`, pluginval 10 on VST3 + AU **with GUI tests** (first editor open), even orders 2 / 4 / 6 rendered by hand at latency 240. FUNC-01, COMPAT-01, COMPAT-02, DSP-07 complete. Carried to Stage 2: add even orders to the harness; the neutral-null gate must not assume the `output_gain` default is bit-exact 0 dB (P2e: 1.5e-08 of span)

**Stage 1 execute (2026-12-08):** commit A `5af29f0c` = `ambi-core` v1.0.0 (AC-1…AC-8 pass, 8 controls fail; AC-4 at 6.0e-7 of 1e-6). Commit B = plugin shell 0.1.0 (harness 85/85, fault controls F2 / F4 fail as required, auval `[4,4] [9,9] [16,16]`, pluginval 10 VST3 + AU). Gate 0→1 bypassed with `--force` (structural; logged)

## Context to Preserve

**Key Decisions (user, 2026-12-08):**
- Plugin type: ambisonic insert effect, compressor + true-peak limiter
- Max order 7 (64 channels); Logic is first-order only (Quad track)
- Directional compression deferred to v1.1
- Name O-AmbiComp; suite prefix O-Ambi*
- New shared module `ambi-core` is built FIRST and kept minimal (weights + field-energy detector, rotation matrices orders 1–7, bus-layout helper, rotation test harness); t-design builders, lock-free matrix handoff and covariance analyser are added by later plugins
- O-simpleAmbisonics is a reference/oracle only — do not modify it

**Stage 0 decisions (2026-12-08, recommendations of the research-planning agent):**
- `detector_order`: 8-entry choice, Auto (track order) at index 0 and default; numeric entries clamp
- `lookahead`: fixed reported latency `Lmax = ceil(5 ms · fs)`; the knob does not change latency
- Rotation orders 1–7: Ivanic–Ruedenberg in double, generalised from `ShRotator.h`; 679-element layout; three independent validations
- True-peak detector: custom 4-phase polyphase interpolator per channel, detector only, D = 12, zero latency contribution; no `juce::dsp::Oversampling`
- Mix/bypass: one shared delay line + one scalar gain; bit-exact null; no `DryWetMixer`
- Default bus `ambisonic(3)`, formats VST3 + AU (no Standalone); seven host checks in Stage 1
- Limiter detector: per-order norm `max_n √P_n` (confirmed by the user 2026-12-08; √e alone bounds basic beams only)
- Gain law ported from O-Comp; `compressor-unit` is reference only, not linked

**Architecture files:**
- plugins/O-AmbiComp/.planning/research/ARCHITECTURE.md (contract; includes the `ambi-core` v1 spec and the verification gates)
- plugins/O-AmbiComp/.planning/ROADMAP.md (complexity 5.0, phased)
- plugins/O-AmbiComp/.planning/stages/0-ideation/CONTEXT.md
- plugins/O-AmbiComp/.planning/stages/1-foundation/CONTEXT.md
- plugins/O-AmbiComp/.planning/stages/1-foundation/RESEARCH.md
- plugins/O-AmbiComp/.planning/stages/1-foundation/PLAN.md
- plugins/O-AmbiComp/.planning/stages/1-foundation/SUMMARY.md
- plugins/O-AmbiComp/.planning/stages/1-foundation/VERIFICATION.md
- plugins/O-AmbiComp/.planning/stages/2-dsp/CONTEXT.md
- plugins/O-AmbiComp/.planning/stages/2-dsp/RESEARCH.md (+ `research-numerics/`)
- plugins/O-AmbiComp/.planning/stages/2-dsp/PLAN.md
- plugins/O-AmbiComp/.planning/stages/2-dsp/SUMMARY.md
- plugins/O-AmbiComp/.planning/stages/2-dsp/VERIFICATION.md
- plugins/O-AmbiComp/.planning/stages/3-gui/CONTEXT.md
- plugins/O-AmbiComp/.planning/stages/3-gui/RESEARCH.md
- plugins/O-AmbiComp/.planning/stages/3-gui/PLAN.md
- plugins/O-AmbiComp/.planning/stages/3-gui/SUMMARY.md
- plugins/O-AmbiComp/.planning/stages/3-gui/VERIFICATION.md
- plugins/O-AmbiComp/.planning/stages/4-polish/CONTEXT.md
- plugins/O-AmbiComp/.planning/stages/4-polish/RESEARCH.md
- plugins/O-AmbiComp/.planning/stages/4-polish/PLAN.md
- plugins/O-AmbiComp/.planning/stages/4-polish/SUMMARY.md
- plugins/O-AmbiComp/.planning/stages/4-polish/VERIFICATION.md

**Research (do not redo):** `research/ambisonics-processing-effects-deep-dive.md` (+ `research/ambisonics-processing-numerics/`); Stage 0 numerics in `plugins/O-AmbiComp/.planning/research/stage0-numerics/`

## Files Created
- plugins/O-AmbiComp/.planning/BRIEF.md
- plugins/O-AmbiComp/.planning/REQUIREMENTS.md
- plugins/O-AmbiComp/.planning/parameter-spec-draft.md
- plugins/O-AmbiComp/.planning/research/ARCHITECTURE.md
- plugins/O-AmbiComp/.planning/research/stage0-numerics/stage0_checks.py
- plugins/O-AmbiComp/.planning/research/stage0-numerics/output.txt
- plugins/O-AmbiComp/.planning/ROADMAP.md
- plugins/O-AmbiComp/.planning/stages/0-ideation/CONTEXT.md
- plugins/O-AmbiComp/.planning/stages/1-foundation/CONTEXT.md
- plugins/O-AmbiComp/.planning/stages/1-foundation/RESEARCH.md
- plugins/O-AmbiComp/.planning/stages/1-foundation/PLAN.md
