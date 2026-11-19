# Stage 1: Foundation - Verification

## Verification Date

2026-11-19

## Goal-Backward Analysis

### Original Goals (from CONTEXT.md)

1. A silent instrument shell that loads everywhere (VST3 + AU + Standalone, stereo out, MIDI in).
2. The final 193-parameter surface, exactly as the locked `parameter-spec.md`.
3. The final state format (`'OSDM'` + uint32 v1 + binary ValueTree, `Pads` / `Samples` / `UI` children).
4. A WebView editor that renders the finalized v1 UI (static, no relays).
5. COMPAT-01: pluginval L10 passes on VST3 + AU.

### Deliverables (from SUMMARY.md + code inspection)

1. `CMakeLists.txt` (IS_SYNTH, MIDI in, `PLUGIN_CODE OsDm`, VST3 AU Standalone, WebView/WebView2). `processBlock` clears the buffer. `setLatencySamples(0)` in `prepareToPlay`, tail 5 s, stereo-out-only bus layout.
2. `createParameterLayout()`: `master_level` ungrouped at index 0, then 16 `pad{N}` groups named `Pad N · note 35+N` (U+00B7 via `CharPointer_UTF8`), 12 slots in spec order, `ParameterID{id, 1}`.
3. `StateCodec` with header and full-tree pre-validation. Restore strips non-`PARAM` children, replaces non-finite values with defaults, and clamps `selectedPad`.
4. `PluginEditor` with a 9-branch resource provider. `Source/ui/public` holds byte-exact copies of the v1 mockup. WebView2 gets `withBackend(webview2)` + `withUserDataFolder()`.
5. pluginval L10 SUCCESS on VST3 and AU.

### Goal Achievement

| Goal | Status | Evidence |
|------|--------|----------|
| Silent shell, loads everywhere | ✅ Achieved | Rebuilt at HEAD 438f1f48 (`ninja: no work to do`, 0 warnings). state-check P6 silent-render PASS. auval SUCCEEDED |
| 193 params per spec | ✅ Achieved | state-check P0 param-contract PASS. Independent read of `PluginProcessor.cpp:81-101` against the spec: every range, interval, skew centre and default matches (Tune/Pan interval 0, Attack 15, Decay 300 / default 5000 Full, Cutoff 1 k / default 1 k, VelSens 75). Choke default 1 on pads 7/9/11. Slot order matches `ParamIDs.h:53-66` |
| State format | ✅ Achieved | state-check P1 roundtrip-exact, P2a ui-and-pads, P2b codec-types, P3 two-reopen, P4 hostile-blobs all PASS |
| Static v1 UI renders | ✅ Achieved (console check pending) | `gates/standalone.png`: 1060×640, EB Garamond faces, 16 pads, all panels. Knobs sit at minimum because there are no relays yet (expected, Stage 3.1) |
| COMPAT-01 | ✅ Achieved | pluginval L10 VST3 SUCCESS (17 s), AU SUCCESS (18 s), `--timeout-ms 600000` |

## Requirements Verification

**Stage:** stage-1
**Requirements for this stage:** 1 total (1 must)

| Requirement | Priority | Status | Acceptance Criteria |
|-------------|----------|--------|---------------------|
| COMPAT-01: pluginval strictness 10 (VST3 + AU) | must | ✅ Complete | L10 SUCCESS on both formats, re-run independently at verify |
| COMPAT-02: auval as aumu | must | ⏸️ Deferred (stage-4) | Early evidence: `auval -v aumu OsDm OuDv` already SUCCEEDED |

**Requirements Summary:**
- ✅ Complete: 1
- ⚠️ Partial: 0
- ⏸️ Deferred (later stage): 23
- ❌ Failed: 0

## Automated Checks

Re-run independently at verify. Logs are in `gates/verify/`, and the execute-phase logs are kept in `gates/`.

| Check | Result | Notes |
|-------|--------|-------|
| Build VST3 / AU / Standalone / state-check | ✅ Pass | Up to date at HEAD, 0 warnings in this run |
| state-check | ✅ Pass | 8/8 probes (P0–P6) |
| Install (`build-and-install.sh`) | ✅ Pass | rc 0, no alternate-variant orphan swept |
| pluginval L10 VST3 | ✅ Pass | 17 s |
| pluginval L10 AU | ✅ Pass | 18 s |
| `auval -v aumu OsDm OuDv` | ✅ Pass | AU VALIDATION SUCCEEDED |
| check-i18n | ✅ Pass | 50 localized plugins |
| fr / zh lint | ✅ Pass | exit 0 / 0 (execute-phase run) |
| Static conformance | ✅ Pass | No parameter listeners, no cross-param writes, Unicode via `CharPointer_UTF8`, no lambda ranges |

## Human Verification

- [ ] Standalone: open the Web Inspector console. Expect no thrown init error. "Unknown to the backend" warnings for unregistered natives are fine in Stage 1.
- [ ] Optional: load in a DAW and confirm the instrument instantiates silent with 16 parameter groups in the host's parameter list.

## Issues Found

- None blocking.
- Watch: the knob readouts in the static UI show minimum values (for example Level −∞, Decay 0 ms) until the 3.1 relays exist. Do not mistake this for a default bug.
- Carry-forward: the Stage 2.1 FLAC names must match `factory:v1/{kick … ride}` (SUMMARY deviation 5). The `modules/registry.yaml` `used_by` update is deferred (file dirty from another session).

## Stage Verdict

**Status:** ✅ VERIFIED

**Ready for next stage:** Yes

**Blockers:** None. The Web Inspector console check is a non-blocking human item.
