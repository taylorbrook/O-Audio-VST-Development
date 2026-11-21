# Stage 3.1: GUI — Relays, parameter binding, selected pad — Verification

## Verification Date

2026-11-21 (HEAD 6e442aa4 = the execute commit; plugin tree unchanged since)

## Goal-Backward Analysis

### Original Goals (CONTEXT-3.1.md, PLAN-3.1.md)

Phase goal: every one of the 193 parameters is live in the finalized v1 page. The 12 editor controls follow the selected pad, host automation moves them, and the editor opens fast.

1. 193 relays + attachments, index-aligned, no proxy params, no parameter listeners.
2. Every editor control round-trips UI ↔ host on pad 1 and pad 16; one begin/end pair per gesture.
3. A mid-drag `selectPad` ends the gesture on the original pad; nothing leaks to the new pad.
4. Selected pad + language persist; `selectionEpoch` +1 only on restore.
5. Alt/Option-click resets to the C++ default from `getParameterDefaults`.
6. Every native the page calls is registered (no bridge hang); boot with 0 console errors.
7. Open-to-interactive median < 500 ms.
8. No DSP regression: render-harness 35/35, state-check P0–P11 identical.

### Deliverables (SUMMARY-3.1.md + code inspection)

1. `PluginEditor.h:98-117`: member order relays → `dropSessions` → `webView` → attachments → `webView2RuntimeLink`, as planned. 145 slider + 32 combo + 16 toggle relays from the `ParamIDs` tables; 3-arg attachments; Debug ID asserts clean (`gates/debug-asserts.txt`).
2. 12 natives: 7 full, `loadPadFromChooser` stub (3.2), 4 `dropSession*` live through the module `SessionManager` (prefix `o-simpledrummachine-drop-`, SUMMARY deviation 1).
3. `index.html:1450` `gestureEnders.push(() => onUp())` (D1).
4. Additive `SamplePool` fields (`generation`, `errorName`, peaks+gen snapshot) (D2).
5. `setSize (1060, 640)` + `setResizable (false, false)` (`PluginEditor.cpp:452-453`); no Timer, no `parameterChanged` (D5).
6. Env-gated open-time stamp (`OSDM_EDITOR_TIMING=1`).

### Goal Achievement

| Goal | Status | Evidence |
|------|--------|----------|
| 193 relays + attachments | ✅ Achieved | Code inspection (member order, counts); Debug ID asserts 0 failures; pluginval L10 with GUI tests on |
| UI ↔ host round-trip, pad 1 + 16 | ✅ Achieved | Binding probe (a)–(c) PASS on both pads, re-run at verify |
| Mid-drag rebinding | ✅ Achieved | Probe (d) PASS; negative control (pre-D1 page) fails (d) only (`gates/binding-probe-nc.txt`) |
| Persistence + epoch | ✅ Achieved | state-check P12 ui-persist PASS (non-vacuous: fails if the fresh instance already holds pad 11 / fr) |
| Alt-click default | ✅ Achieved | Probe (a) Alt-pointerdown rows |
| Natives registered, clean boot | ✅ Achieved | native-name diff 12/12, page-only empty (NC exits 1); boot-all-uis clean 1/1, 0 dead bindings |
| Open time < 500 ms | ✅ Achieved | Execute: 10 runs 198–211 ms, median ≈ 205 ms (`gates/open-time.txt`). Not re-measured at verify |
| No DSP regression | ✅ Achieved | render-harness 35/35, state-check 14/14; both line-identical to execute after masking timing fields |

## Requirements Verification

**Stage:** stage-3 (phase 3.1 subset)
**Requirements for this phase:** UI-05 (nice) + the parameter half of UI-02 (must). FUNC-02, UI-01, UI-03, UI-04 land in 3.2.

| Requirement | Priority | Status | Acceptance Criteria |
|-------------|----------|--------|---------------------|
| UI-05: Simple-family visual aesthetic | nice | ✅ Complete | Finalized v1 page ships; boot clean; check-ui-labels PASS in en/fr/zh. Editor-head pins are a recorded visual change (deviation 4) |
| UI-02: Start marker ↔ Start param | must | ⚠️ Partial | Start knob ↔ `padN_start` relay verified (probe, pad 1/16). Waveform marker drag + host-driven marker → 3.2 |

**Requirements Summary:**
- ✅ Complete: 1 (this phase), 18 overall
- ⚠️ Partial: 1 (UI-02, by design — 3.2 completes it)
- ⏸️ Deferred (3.2 / stage 4): FUNC-02, UI-01, UI-03, UI-04, COMPAT-02
- ❌ Failed: 0

## Automated Checks

Re-run independently at verify; logs in `gates/verify/` (`verify.txt` is the digest). Screen unlocked.

| Check | Result | Notes |
|-------|--------|-------|
| Build VST3 / AU / Standalone / harnesses | ✅ Pass | VST3 + AU no work to do; 0 warnings |
| render-harness | ✅ Pass | 35/0/0; identical to execute (H22/H23 timing + wall masked) |
| state-check | ✅ Pass | 14/14; P0–P11 identical to execute (P9 masked); P12 PASS |
| pluginval L10 VST3 | ✅ Pass | SUCCESS (GUI tests on) |
| pluginval L10 AU | ✅ Pass | SUCCESS (GUI tests on) |
| `auval -v aumu OsDm OuDv` | ✅ Pass | AU VALIDATION SUCCEEDED |
| Installed == build | ✅ Pass | `diff -rq` clean; only `-dev` variants installed |
| Binding probe | ✅ Pass | 0 failures, pad 1 + pad 16, (a)–(e) |
| Native-name diff | ✅ Pass | 12/12, page-only empty |
| check-i18n | ✅ Pass | 50 plugins |
| fr / zh lint | ✅ Pass | exit 0 |
| check-ui-labels | ✅ Pass | ALL CHECKS PASSED |
| boot-all-uis `--strict-tips` | ✅ Pass | clean 1/1, 0 dead bindings (all-50 run also clean 50/50) |
| Open time | ➖ Not re-run | Execute median 205 ms |

## Human Verification

- [ ] Logic/Reaper automation lane on pad 1 and pad 16 moves the editor; a UI drag writes one automation gesture.
- [ ] DAW-hosted editor opens instantly.
- [ ] Drop a WAV on pad 5 in Standalone → it plays (no badge until 3.2).
- [ ] Visual: editor head with the pinned pill + hint looks right in en, fr, zh.
- [ ] Carried from Stage 2: 2.2 audition, P14 (CC 123 after host idle), factory-kit session reopen, FUNC-05 DAW save/reopen.

None block; the automated gates cover every 3.1 criterion.

## Issues Found

- None new.
- Known limitation (SUMMARY): a state restore under an open editor doesn't refresh pad names until the next `visibilitychange`; 3.2's `uiTick` fixes it.
- Mockup drift: `index.html` no longer byte-matches `mockups/v1-ui.html` (D1 + editor-head pins). Accepted; the mockup is the frozen v1 record.

## Stage Verdict

**Status:** ✅ VERIFIED (phase 3.1)

**Ready for next phase:** Yes — Phase 3.2 (uiTick, pad info/flash/badges, waveform + Start marker + envelope, audition, chooser + drop, A10 reset link, tooltips)

**Blockers:** none
