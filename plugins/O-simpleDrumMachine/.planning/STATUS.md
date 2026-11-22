---
plugin: O-simpleDrumMachine
stage: 4
status: stage_4_complete_verified
gsd_phase: verify_complete
last_updated: 2026-11-22
latest_mockup_version: 1
mockup_finalized: true
finalized_version: 1
brief_updated_from_mockup: true
mockup_version_synced: 1
brief_update_timestamp: "2026-11-19T15:11:43Z"
complexity_score: 5.0
staged_implementation: true
orchestration_mode: true
next_action: install_plugin
next_stage: 4
ready_for_implementation: true
parameter_spec_final: true
ui_scaffolding_phase_complete: true
stage_0_status: ui_design_complete
version: 1.0.0
au_code: OsDm
contract_checksums:
  brief: sha256:7d4bd653beed7810c4c7e8a7e112a57114d9ab0b76a036d1b261c38c8379fbca
  parameter_spec: sha256:ecd25c43de443a3c5fce15d687c960fb3319fbf14038bc32d036cf3de6b2776d
  architecture: sha256:07f920d802f027ae38479fa99b782e84b30d25ffa863dbd307eed111974d60ee
  roadmap: sha256:214ca1b02ab1dcab63c0dc2dfbd4c10281ab9dbcea08188d77abd19118401429
---

# O-simpleDrumMachine Status

## Current Position

Stage: 4 of 4 (Validation / Polish) — ✅ VERIFIED 2026-11-22 (1.0.0, 24/24 requirements, full gate re-run in `stages/4-polish/gates/verify/`); plugin complete
Status: Research & Planning complete. UI mockup v1 is finalized and the Phase-B scaffolding is generated. `parameter-spec.md` is LOCKED (193 params; checksum above). Ready for Stage 1 (Foundation).
Progress: [####################] 100%

## Completed So Far

**Ideation:** ✓ Complete (BRIEF.md, REQUIREMENTS.md — 24 reqs, parameter-spec-draft.md — 193 params)

- **Stage 0:** Research & Planning complete - ARCHITECTURE.md and ROADMAP.md documented (Complexity 5.0)
  - Plugin type: Synth (pedagogical 16-pad one-shot drum sampler), aumu, stereo out, MIDI 36–51
  - References: Akai MPC (mono/mute groups/one-shot), Ableton Drum Rack + Simpler 1-Shot, Elektron Digitakt, TR-808/909 hats/cymbal
  - JUCE modules: audio_basics/devices/formats/plugin_client/processors/utils, core, data_structures, dsp, events, graphics, gui_basics, gui_extra
  - Shared modules: webview-drop-streaming 1.0.0, webview-relay-manager 1.0.0, eb-garamond 1.0.0 (preset-manager not used in v1.0)
  - Strategy: phased (Stage 2 ×3, Stage 3 ×3)

## Stage 1 (Foundation) — discuss complete 2026-11-19

- CONTEXT: `plugins/O-simpleDrumMachine/.planning/stages/1-foundation/CONTEXT.md`
- FUNC-06 reworded in REQUIREMENTS.md (embedded-data-absent + path-gone → Missing; moved file plays from embed). Resolves parameter-spec Flag 1.
- Stage 1 editor: static v1 UI served from Source/ui, no relays (relays in 3.1).

## Stage 1 (Foundation) — research complete 2026-11-19

- RESEARCH: `plugins/O-simpleDrumMachine/.planning/stages/1-foundation/RESEARCH.md`
- AU code `OsDm` (unique; dev auval: `auval -v aumu OsDm OuDv`)
- webview-drop-streaming CMake + JS needed in Stage 1 (page imports it); webview-relay-manager not recommended
- Placeholder file for `_Samples` binary-data target; plain `cmake -S . -B build` reconfigure
- OPEN: UI child keys — spec uses `selectedPad` + `uiLanguage` (tips in localStorage) vs CONTEXT `tipsEnabled`/`language`; recommendation follows spec, needs user OK

## Stage 2.1 (DSP core + factory kit) — research complete 2026-11-19

- RESEARCH: `plugins/O-simpleDrumMachine/.planning/stages/2-dsp/RESEARCH-2.1.md`
- Beatmaker decay01 = 1/e time constant (−72 trim at 8.3τ) → tool needs per-pad max length + raised-cosine fade; lean-808 starting table in Q1
- Prototype kit 13.8 s → 1.09 MB FLAC (fits 1.2 MB target; cymbals/open hat dominate)
- OPEN for plan: F4 mip `ceil` rule darkens any Tune > 0 (~10 kHz at +1 st) — proposed floor + 4 quarter-octave kernels; F5 MidiMessageCollector (lock + wall-clock retiming) vs AbstractFifo

## Stage 2.2 (Shaping, retrigger, choke) — verified 2026-11-20

- VERIFICATION: `plugins/O-simpleDrumMachine/.planning/stages/2-dsp/VERIFICATION-2.2.md` — ✅ VERIFIED
- Re-run at 537782f3: render-harness 27/27 (deterministic vs execute), state-check 8/8, pluginval L10 VST3 + AU, auval
- Complete: DSP-03, DSP-05, FUNC-07, QUAL-01, QUAL-02. PERF-01 pending (loads → 2.3)
- Human (non-blocking): audition ear check (`tests/render-harness/out/audition-2.2.wav`), P14 CC 123 after host idle

## Stage 2.3 (User samples, lifetime, persistence) — research complete 2026-11-20

- RESEARCH: `plugins/O-simpleDrumMachine/.planning/stages/2-dsp/RESEARCH-2.3.md`
- User decisions: D-S1 add stereo SampleData (mono path untouched); D-S2 lossless embed, size gate = Σ embeds + ≤ 64 KB (40 MB dropped; worst case ≈ 46.5 MB)
- Worst-case restore 1.65 s serial → ≈ 450 ms with a 4-thread blocking parallel rebuild
- Hash = FNV over encoded bytes (FLAC deterministic), verified on restore; voiceRefs fetch_sub → release, seq_cst counters/pointer
- ASan works again (clang 21); poison-quarantine UAF row added as primary verdict

## Stage 2.3 (User samples, lifetime, persistence) — verified 2026-11-20

- VERIFICATION: `plugins/O-simpleDrumMachine/.planning/stages/2-dsp/VERIFICATION-2.3.md` — ✅ VERIFIED; Stage 2 complete
- Re-run (plugin tree 12facd5f): render-harness 35/35, state-check 13/13, ASan H23a clean + NC live, pluginval L10 VST3 + AU, auval, check-i18n
- Complete: FUNC-05, FUNC-06, PERF-01, PERF-02 (all stage-2 reqs done)
- Human (non-blocking): factory-session reopen in DAW, FUNC-05 DAW save/reopen, 2.2 audition + P14

## Next Steps

1. ~~UI mockup~~ Done: v1 finalized (1060x640), plus implementation scaffolding in `mockups/` (v1-ui.html, v1-i18n.js, v1-PluginEditor.h/.cpp, v1-CMakeLists.txt, v1-integration-checklist.md). `parameter-spec.md` is locked with the ARCHITECTURE contract flags adopted.
2. Stage 1: Foundation (CMake, 193 grouped params, binary-ValueTree state, pluginval L10). Open item for Stage 1 planning: reword the REQUIREMENTS FUNC-06 acceptance for embedded state (parameter-spec.md, section Flags).
3. Stage 2.1 → 2.3 DSP, Stage 3.1 → 3.3 GUI, Stage 4 polish

## Context to Preserve

- Architecture: `plugins/O-simpleDrumMachine/.planning/research/ARCHITECTURE.md`
- Roadmap: `plugins/O-simpleDrumMachine/.planning/ROADMAP.md`
- Stage 0 context: `plugins/O-simpleDrumMachine/.planning/stages/0-ideation/CONTEXT.md`
- Complexity 5.0 (raw 14.0), staged implementation
- Key decisions:
  - D1 embed user samples (dedupe hash, FLAC/WAV, 12 s cap, binary ValueTree)
  - D2 mono-retrigger 3 ms fade (3-slot ring per pad, no juce::Synthesiser)
  - D3 octave mip + 16-tap polyphase sinc, Tune 0 bit-exact
  - D4 Decay Full = top of range; Filter Off = neutral, cutoff default 1 kHz
  - D5 factory kit offline-rendered from Beatmaker DrumVoiceEngine, GM 36–51, ≤ 1.5 MB FLAC
  - D6 193 params: master first, 16 groups, versionHint 1, no param listeners
- Highest risk: sample lifetime across blocks (voiceRefs + generation/entry-counter reaper; fallback fade-on-swap + per-pad ack)

## Files Created

- plugins/O-simpleDrumMachine/.planning/parameter-spec.md (locked, 193 params)
- plugins/O-simpleDrumMachine/.planning/mockups/v1-ui.html, v1-i18n.js, v1-PluginEditor.h, v1-PluginEditor.cpp, v1-CMakeLists.txt, v1-integration-checklist.md

- plugins/O-simpleDrumMachine/.planning/research/ARCHITECTURE.md
- plugins/O-simpleDrumMachine/.planning/ROADMAP.md
- plugins/O-simpleDrumMachine/.planning/stages/0-ideation/CONTEXT.md

## Stage 1 (Foundation) — plan complete 2026-11-19

- PLAN: `plugins/O-simpleDrumMachine/.planning/stages/1-foundation/PLAN.md` (15 tasks, 6 waves; CMake written last, non-destructive reconfigure)
- RESOLVED (user): UI child follows the spec — `selectedPad` (int) + `uiLanguage` (string); `tipsEnabled` stays in page localStorage; bool type coverage via StateCodec probe. Pool child = `Samples`.
- Version 0.1.0, AU `aumu OsDm OuDv`

## Stage 1 (Foundation) — execute complete 2026-11-19

- SUMMARY: `plugins/O-simpleDrumMachine/.planning/stages/1-foundation/SUMMARY.md`
- Builds VST3 + AU + Standalone (0.1.0, `aumu OsDm OuDv`), silent shell, 193 params, `'OSDM'` v1 binary state
- state-check 8/8, pluginval L10 VST3 + AU SUCCESS, auval SUCCEEDED, check-i18n 50 PASS, fr/zh lint exit 0
- Standalone renders the static v1 UI. Human check pending: Web Inspector console
- Stage 2.1 must name factory samples `factory:v1/{kick … ride}` (SUMMARY deviation 5)

## Stage 1 (Foundation) — verify complete 2026-11-19

- VERIFICATION: `plugins/O-simpleDrumMachine/.planning/stages/1-foundation/VERIFICATION.md` — ✅ VERIFIED
- Independent re-run (`gates/verify/`): state-check 8/8, pluginval L10 VST3 + AU SUCCESS, auval SUCCEEDED, check-i18n PASS
- COMPAT-01 complete. Human item open (non-blocking): Standalone Web Inspector console
- Next: Stage 2.1 (DSP — factory kit + voice engine)

## Stage 2.1 (DSP — engine core + factory kit) — discuss complete 2026-11-19

- CONTEXT: `plugins/O-simpleDrumMachine/.planning/stages/2-dsp/CONTEXT-2.1.md`
- Factory kit: **lean 808** voicing; build new tool-only RimVoice + CymbalVoice (crash/ride); **listen checkpoint**: execute pauses for the user's ear check before committing the FLACs (one tweak round)
- Engine per ARCHITECTURE 1–5; CC 120/123 is a hard-stop stub until 2.2; simple retire list until 2.3

## Stage 2.1 (DSP — engine core + factory kit) — plan complete 2026-11-19

- PLAN: `plugins/O-simpleDrumMachine/.planning/stages/2-dsp/PLAN-2.1.md` (13 tasks, 5 waves; listen checkpoint T6 blocks W4)
- RESOLVED (user): F4 → mip `floor` + 4 quarter-octave kernels (amends ARCHITECTURE D3); F5 → AbstractFifo SPSC UI trigger queue (amends §1). Recorded in CONTEXT-2.1.md by T2; ARCHITECTURE.md not edited.
- Kit tool opt-in (`OSDM_BUILD_KIT_TOOL`, built in a scratch dir); placeholder sine kit unblocks engine work during the ear check, never committed

## Stage 2.1 (DSP — engine core + factory kit) — execute complete 2026-11-19

- SUMMARY: `plugins/O-simpleDrumMachine/.planning/stages/2-dsp/SUMMARY-2.1.md`
- Lean-808 kit approved by the user at the listen checkpoint (no tweaks): 16 FLACs, 0.987 MB
- Gates (`stages/2-dsp/gates/`): render-harness 14/14, state-check 8/8 (P6 → render-sanity), pluginval L10 VST3 + AU SUCCESS (VST3 1.19 s vs 0.90 s baseline), auval SUCCEEDED, check-i18n PASS; 0 audio-thread allocations
- Installed (dev). Next: `/plugin-verify O-simpleDrumMachine 2-dsp`

## Stage 2.1 (DSP — engine core + factory kit) — verify complete 2026-11-19

- VERIFICATION: `plugins/O-simpleDrumMachine/.planning/stages/2-dsp/VERIFICATION-2.1.md` — ✅ VERIFIED
- Independent re-run (`stages/2-dsp/gates/verify/`): render-harness 14/14 (identical numbers), state-check 8/8, pluginval L10 VST3 + AU SUCCESS, auval SUCCEEDED, installed == build
- Requirements complete: FUNC-01, FUNC-03, FUNC-04, DSP-01, DSP-02, DSP-04, DSP-06
- Human (non-blocking): DAW listen pass; retrigger/choke still hard cuts until 2.2
- Next: Phase 2.2 (AD envelope, 3 ms retrigger, choke + CC fades, SVF)

## Stage 2.2 (DSP — shaping, retrigger, choke) — discuss complete 2026-11-19

- CONTEXT: `plugins/O-simpleDrumMachine/.planning/stages/2-dsp/CONTEXT-2.2.md`
- Engine per ARCHITECTURE §2/§4/§5; one `kFadeMs = 3.0` for retrigger, choke, and CC 120/123
- RESOLVED (user): CC 123 = CC 120 = 3 ms fade-all (Stop means silence)
- RESOLVED (user): audition WAV rendered, **no pause**; ear check is a non-blocking verify item
- Wire the 2.1 `needsEndFade` flags; the SVF is not reset on choke (natural ring-out)
- OPEN for research: Off bit-identity fast path, tap crossfade law at high Reso, Start>0 floor re-baselining 2.1 probes

## Stage 2.2 (DSP — shaping, retrigger, choke) — research complete 2026-11-20

- RESEARCH: `plugins/O-simpleDrumMachine/.planning/stages/2-dsp/RESEARCH-2.2.md`
- Contract `k = 2(1−0.95·res)` gives Q 0.5 at Reso 0 → LP/HP −6.02 dB at fc; ROADMAP "−3 dB ±0.5" fails by construction. Proposed `k = √2 + (0.1−√2)·res` (Q 0.707→10) — needs user OK, record as A4
- Off bit-identity holds arithmetically; add settled-Off fast path (dry copy, SVF keeps updating); 16-sample coef counter persists across chunks
- Linear tap crossfade (LP+HP notches at fc at all Reso; mid LP↔HP dip −0.7/−1.3/−5.6 dB for ~10 ms)
- Choke already sample-exact (`PluginProcessor.cpp:575-593`); no per-sample denormal flush needed; integer fade countdown, never restart a fade
- H4 needs a 2 ms tail on its test noise (1 ms end fade breaks bit compare); H3a/b, H7b only shift printed correlation
- Click gate H19: tone at fs/48, events on peaks; new probes H13–H20
- OPEN for plan: reso formula (A4), choke from empty pad (rec: still chokes), filter-flip margin (compare both held states)

## Stage 2.2 (DSP — shaping, retrigger, choke) — plan complete 2026-11-20

- PLAN: `plugins/O-simpleDrumMachine/.planning/stages/2-dsp/PLAN-2.2.md` (12 tasks, 4 waves; audition WAV, no listen pause)
- RESOLVED (user): reso map Fix A `k = √2 + (0.1−√2)·res` (Q 0.707→10) → amendment A4; empty pad still chokes (dispatch before empty return) → A5; Type-flip κ 2.0–2.5× → compare vs both held states, limit stays 2.0×
- New harness rows H13–H20 (H18 = ring/wake); H4 re-baselined (2 ms tail on test noise); H10/H12 extended

## Stage 2.2 (DSP) — execute complete 2026-11-20

- SUMMARY: `plugins/O-simpleDrumMachine/.planning/stages/2-dsp/SUMMARY-2.2.md`
- AD envelope + end fade, 3 ms retrigger/choke/CC 120+123 fade-all, pad-bus TPT SVF (A4 k map), A5 empty-pad choke
- Gates: render-harness 27/27, state-check 8/8, pluginval L10 VST3+AU, auval, check-i18n
- H19 cutoff NC gated at Reso 0 only (user-approved); H14 factory row uses pad 6
- Human items: audition ear check (`tests/render-harness/out/audition-2.2.wav`), P14 CC 123 after host idle

## Stage 2.3 (DSP — user samples, lifetime, persistence) — discuss complete 2026-11-20

- CONTEXT: `plugins/O-simpleDrumMachine/.planning/stages/2-dsp/CONTEXT-2.3.md`
- Engine per ARCHITECTURE §6/§7/§8. Pool + de-dupe replaces the 2.1 retire list, using the voiceRefs + entry-counter reaper
- RESOLVED (user): on a swap the old tail rings on (no cut). Fade-on-swap fallback is pre-approved if the ASan or lifetime gate fails
- RESOLVED (user): add `resetPadToFactory(pad)`, no `clearPad`. Formats are WAV/AIFF/FLAC only (explicit format manager)
- OPEN for research: hash basis (input vs embed bytes), worst-case set < 1.5 s, drop-module `onCommitFile` contract, voiceRefs end-path coverage

## Stage 2.3 (DSP — user samples, lifetime, persistence) — execute complete 2026-11-20

- SUMMARY: `plugins/O-simpleDrumMachine/.planning/stages/2-dsp/SUMMARY-2.3.md`
- New SamplePool (deleter-retire A6, weak de-dupe index, 1-thread loader, 4-worker parallel restore), stereo user samples, fresh loads build from their embed (A7), Missing round trip; D13 fallback NOT triggered (A8 unused)
- Gates: render-harness 35/35 (27 regression rows identical), state-check 13/13, ASan H23a clean + NC live, pluginval L10 VST3+AU, auval, check-i18n, installed == build
- H21 0 audio-thread allocs (200 swaps × 2 arms); H22 0 overruns, max 91.7 µs / 2666.7 µs; H23 0 poisoned, idle-host live ≤ 18
- P9 worst-case set 422 ms (4 workers), get 4.6 ms; worst-case state 48.8 MB, overhead 11 KB
- Human (non-blocking): 2.2 audition + P14 carried; reopen a factory-kit session in a DAW, no audible change

## Stage 3.1 (GUI — relays, parameter binding, selected pad) — discuss complete 2026-11-21

- CONTEXT: `plugins/O-simpleDrumMachine/.planning/stages/3-gui/CONTEXT-3.1.md`
- A9 (user): Stage 3 = **2 phases**. 3.1 relays/attachments/selectPad/language/defaults; 3.2 uiTick, pad info/peaks/playhead, audition, chooser + drop, waveform/Start/envelope, tooltips
- A10 (user): "Restore factory sample" link inside the waveform Missing panel → `resetPadToFactory` (3.2; new i18n keys)
- Open-time > 500 ms fallback pre-approved (measure first); hands-on check non-blocking
- Audition uses the existing `enqueueUiTrigger` FIFO (checklist's MidiMessageCollector line is stale)
- OPEN for research: PadInfo contract gap (revision/generation/kind/errorSeq), open-time measurement method, 193-relay cost

## Stage 3.1 (GUI — relays, binding, selected pad) — research complete 2026-11-21

- RESEARCH: `plugins/O-simpleDrumMachine/.planning/stages/3-gui/RESEARCH-3.1.md`
- CMake WebView merge, resource map and WebView2 block are ALREADY DONE (Stage 1). 3.1 = editor only, plus additive SamplePool fields
- Template API names don't exist: getPadInfo/getPadPeaks are built in the editor; auditionPad → enqueueUiTrigger; drop → p.onCommitFile
- 12 page natives: 7 full, loadPadFromChooser stub (3.2), 4 dropSession* live via the module SessionManager
- PadInfo gap: add `generation` + `errorName` to SamplePool::PadInfo, plus a peaks+gen snapshot; revision = editor-derived hash; lastError → notAudio/unreadable
- Open time: stamp at ctor → first getPadInfo call (last line of page init()), env `OSDM_EDITOR_TIMING=1`, Release Standalone, screen unlocked
- Page gap: selectPad doesn't end an in-flight knob drag (wrong-pad visual) → one-line gestureEnders.push(onUp)
- No lastNote/lastSeq anywhere yet → 3.2 adds them
- OPEN for plan (user OK): knob-drag ender, additive SamplePool fields, live dropSession*

## Stage 3.1 (GUI — relays, binding, selected pad) — plan complete 2026-11-21

- PLAN: `plugins/O-simpleDrumMachine/.planning/stages/3-gui/PLAN-3.1.md` — 13 tasks, 4 waves
- User OK (D1–D3): knob-drag ender in index.html (mockup now frozen record), additive SamplePool fields (generation, errorName, peaks+gen snapshot), dropSession* live
- New gates: state-check P12 ui-persist (→ 14/14), tests/ui-probes/binding-probe.mjs (+ negative control), native-name-diff.sh, ui-stub overrides, i18n-states.json

## Stage 3.1 (GUI — relays, binding, selected pad) — execute complete 2026-11-21

- SUMMARY: `plugins/O-simpleDrumMachine/.planning/stages/3-gui/SUMMARY-3.1.md`
- 193 relays + attachments, 12 natives (loadPadFromChooser stub until 3.2, dropSession* live), PadInfo generation/errorName + peaks snapshot, D1 knob-drag ender
- Gates: render-harness 35/35 + state-check P0–P11 identical to baseline, P12 new (14/14), pluginval L10 VST3+AU, auval, check-i18n, fr/zh lint, check-ui-labels, boot-all-uis, binding probe 125/125 (NC fails (d)), native-name diff
- Open-to-interactive ≈ 205 ms median (< 500 ms; no A11)
- User decision: pinned `.pad-pill` 135 px + `.ed-hint` 131 px so `#ed-name` holds 166 px in en/fr/zh (check-ui-labels 8 FAIL → 0); index.html no longer byte-matches the mockup
- Human (non-blocking): DAW automation pad 1/16, editor open feel, WAV drop on pad 5, editor-head look in 3 languages

## Stage 3.1 (GUI — relays, binding, selected pad) — verify complete 2026-11-21

- VERIFICATION: `plugins/O-simpleDrumMachine/.planning/stages/3-gui/VERIFICATION-3.1.md` — ✅ VERIFIED
- Independent re-run (`stages/3-gui/gates/verify/`, @ 6e442aa4): render-harness 35/35 + state-check 14/14 identical to execute, pluginval L10 VST3 + AU (GUI tests on), auval, binding probe 0 failures, native-name diff 12/12, check-i18n, fr/zh lint, check-ui-labels, boot-all-uis clean, installed == build
- Requirements: UI-05 complete; UI-02 partial (Start knob ↔ param done; waveform marker in 3.2)
- Human (non-blocking): DAW automation pad 1/16, editor open feel, WAV drop on pad 5, editor head in en/fr/zh; Stage-2 carries
- Next: Phase 3.2 (uiTick, pad info/flash/badges, waveform + Start marker + envelope, audition, chooser + drop, A10 reset link, tooltips)

## Stage 3.2 (GUI — live activity, pad grid, waveform, loading, tooltips) — discuss complete 2026-11-21

- CONTEXT: `plugins/O-simpleDrumMachine/.planning/stages/3-gui/CONTEXT-3.2.md`
- Page front end already complete; 3.2 = uiTick emitter (30 Hz, level-triggered), per-pad velocity + lastNote/lastSeq, real chooser, `resetPadToFactory` native (A10 link + i18n), tooltip gates
- User: audition stamps the MIDI-in readout via the same path; chooser opens in the last-used folder (per machine, fallback ~/Music); playhead follows the newest voice; tooltip gate = census + edge clamp in en/fr/zh
- OPEN for research: getPadPlayhead newest-voice, stamp location, computeInfoRevision cost at 30 Hz, well-drop → selected-pad mapping, last-folder storage

## Stage 3.2 (GUI — live activity, pad grid, waveform, loading, tooltips) — research complete 2026-11-21

- RESEARCH: `plugins/O-simpleDrumMachine/.planning/stages/3-gui/RESEARCH-3.2.md`
- Playhead already follows the newest voice (leadSlot); editor flips it for Reverse with the CURRENT param (storage → displayed coords)
- Activity stamps: processor `noteActivity()` at the 3 trigger sites, packed uint64 seq|note|vel + per-pad velocity; DrumEngine/SamplePool untouched
- infoRevision at 30 Hz costs µs (no cache; a pool counter would miss mutation sites). Well drop already maps in the page
- Chooser: family prefs file `Ouaricon/O-simpleDrumMachine.settings` key `lastSampleFolder` (fallback Music); complete() up front, SafePointer callback
- Tooltips: census 100 % (37 rows) + 1 for the A10 link; renderer lacks a bottom clamp; wave canvas lacks the fonts.load repaint; A10 link needs pointer-events:auto
- OPEN for plan (user OK): O1 trim AUDIO_EXT_RE (mp3/ogg), O2 tooltip bottom clamp, O3 English chooser title

## Stage 3.2 — plan complete 2026-11-21

- PLAN: `plugins/O-simpleDrumMachine/.planning/stages/3-gui/PLAN-3.2.md` (16 tasks, 4 waves)
- Approved: O1 trim AUDIO_EXT_RE to wav/aif/flac; O2 tooltip bottom clamp; O3 chooser title English "Load sample"
- Planner: P1 computeInfoRevision → pure `Source/InfoRevision.h`; P2 activity-stamp test = state-check P13 (+ P14 restore-revision) → 16/16

## Stage 3.2 (GUI — live activity, pad grid, waveform, loading, tooltips) — verify complete 2026-11-21 → STAGE 3 COMPLETE

- VERIFICATION: `plugins/O-simpleDrumMachine/.planning/stages/3-gui/VERIFICATION-3.2.md` — ✅ VERIFIED
- Independent re-run (`stages/3-gui/gates/verify-3.2/`, @ 9b267065): render-harness 35/35 + state-check P0–P12 identical to baseline-3.2 (P13/P14 PASS, 16/16), H21 alloc 0, uiTick key diff 8=8, native diff 13/13, live-probe + tooltip-probe 0 failures (both NCs bite), binding probe 0 failures, chooser prefs 11 PASS, pluginval L10 VST3 + AU, auval, check-i18n, fr/zh lint, check-ui-labels, boot-all-uis clean, installed == build, checksums unchanged
- Requirements: FUNC-02, UI-01, UI-02, UI-03, UI-04 complete → all Stage 3 requirements complete
- Human (non-blocking): flashes on 36/51 + click audition, Finder drop pad 5 / well, Load… folder memory, Reverse cursor, Missing → Restore factory, DAW restore refresh, reset link in en/fr/zh; 3.1 / Stage 2 carries
- Next: Stage 4 (Validation / Polish) — `/plugin-discuss O-simpleDrumMachine 4-polish`

## Stage 4 (Validation / Polish) — discuss complete 2026-11-21

- CONTEXT: `plugins/O-simpleDrumMachine/.planning/stages/4-polish/CONTEXT.md`
- User: pure validation (no presets/kits/params); 1.0.0 local (CHANGELOG, PLUGINS.md → Working), `/publish` later
- User: ONE consolidated **blocking** hands-on checklist (all Stage 2/3 carries + ROADMAP DAW pass) in Logic, Ableton, Reaper; execute pauses for it
- Regression baseline = `stages/3-gui/gates/verify-3.2/`; COMPAT-02 closes on the 1.0.0 build
- OPEN for research: GM drum-editor note names (host map vs plugin hook), offline bounce right after reopen vs async restore, session-move test method, Windows WebView2 check

## Stage 4 (Validation / Polish) — research complete 2026-11-21

- RESEARCH: `plugins/O-simpleDrumMachine/.planning/stages/4-polish/RESEARCH.md`
- GM labels: recommend static `getNameForMidiNoteNumber` override (VST3 IUnitInfo pitch names; AU has none in JUCE) + state-check P15 — pending user OK at plan
- Offline bounce: restore is already synchronous (pool.restore joins before setState returns; H28 pre-prepare) — no code change
- Session move: rename-folder simulation suffices; Windows: code audit passes, real check at /publish CI

## Stage 4 (Validation / Polish) — plan complete 2026-11-21

- PLAN: `plugins/O-simpleDrumMachine/.planning/stages/4-polish/PLAN.md` (9 tasks, 5 waves)
- D1 approved: static `getNameForMidiNoteNumber` (36–51 GM names, English) + state-check P15 (appended last, NC)
- T8 = blocking hands-on checklist (Logic / Ableton / Reaper); execute pauses there

## Stage 4 (Validation / Polish) — execute complete 2026-11-21

- 1.0.0: VST3 note names (`getNameForMidiNoteNumber`, 36–51) + state-check P15 (NC bites); CHANGELOG `## [1.0.0]`
- Regression `stages/4-polish/gates/verify-4/`: render-harness 35/35, state-check 17/17 (P0–P14 identical), ASan clean, pluginval L10 VST3+AU, auval SUCCEEDED (COMPAT-02 closed), UI probes + NCs, i18n gates, installed == build, checksums unchanged
- Hands-on checklist (Logic / Ableton / Reaper) passed — `HANDS-ON.md`; Windows = code audit only
- SUMMARY: `stages/4-polish/SUMMARY.md`. No tag.

## Stage 4 (Validation / Polish) — verified 2026-11-22

- VERIFICATION: `plugins/O-simpleDrumMachine/.planning/stages/4-polish/VERIFICATION.md` — ✅ VERIFIED, plugin complete at local 1.0.0
- Independent re-run in `gates/verify/`: render-harness 35/35, state-check 17/17 (P15 NC bites), pluginval L10 VST3 + AU, auval, all UI / i18n gates, installed == build
- COMPAT-02 complete → 24/24. No tag. Open: Windows untested beyond the code audit (first build = `/publish` CI)
