# Stage 1 (Foundation) — Execution Summary

**Plugin:** O-simpleDrumMachine 0.1.0 · AU `aumu OsDm OuDv` · executed 2026-11-19
**Plan:** `PLAN.md` (15 tasks, 6 waves) · Agent: foundation-shell-agent (T2–T10), execute session (T1, T11–T15)
**Gate 0→1:** bypassed with `--force --skip-review` (build check cannot pass before CMakeLists.txt exists — logged in `.planning/gate-bypasses.log`).

## What was built

| File | Content |
|---|---|
| `CMakeLists.txt` | VST3 + AU + Standalone, IS_SYNTH, MIDI in, WebView/WebView2 static, `_UIResources` (UIBinaryData) + `_Samples` placeholder (BinaryData), `webview-drop-streaming` module, state-check console target under `OUARICON_BUILD_TESTS AND APPLE` |
| `Source/ParamIDs.h` | 193-param ID scheme, slot enum, suffix + display-name tables (moved from the mockup editor) |
| `Source/StateCodec.h/.cpp` | `'OSDM'` + uint32 v1 + binary ValueTree; header and full-tree pre-validation before `readFromData` |
| `Source/PluginProcessor.h/.cpp` | Silent instrument shell, 193 params in spec order (master ungrouped, 16 `pad{N}` groups), text functions, cached atomics, Pads/Samples/UI state, restore discipline |
| `Source/PluginEditor.h/.cpp` | Real WebView editor, 9-branch resource provider, no relays / attachments / native functions (D6), 1060×640 fixed |
| `Source/ui/public/**` | Byte-exact copies of `v1-ui.html`, `v1-i18n.js`, JUCE `index.js` + `check_native_interop.js` |
| `Source/samples/factory-kit.json` | `{"version":1,"pads":[]}` placeholder (D8) |
| `tests/state-check/main.cpp` | Probes P0–P6 |

## Gates

All logs in `stages/1-foundation/gates/`, run by `battery.sh`.

| Gate | Result | Wall |
|---|---|---|
| Build VST3 / AU / Standalone / state-check | PASS. Our only warning is an unused `paramAt` helper in the harness | — |
| state-check | **8/8 PASS** (P0 param-contract, P1 roundtrip-exact, P2a ui-and-pads, P2b codec-types, P3 two-reopen, P4 hostile-blobs, P5 shell-identity, P6 silent-render) | 1 s |
| install (`build-and-install.sh`, cache clear + dual-variant sweep) | PASS; installed bundles `diff -rq` identical to artefacts | 0 s (already built) |
| pluginval L10 VST3 (`--timeout-ms 600000`) | **SUCCESS** | 17 s |
| pluginval L10 AU | **SUCCESS** | 18 s |
| `auval -v aumu OsDm OuDv` | **AU VALIDATION SUCCEEDED** | <1 s |
| `check-i18n` | ALL CHECKS PASS — **50** localized plugins (baseline 49) | 1 s |
| `i18n-fr-lint` / `i18n-zh-lint` | exit **0** / **0** (baseline 2 / 2; red-on-main fixed) | <1 s |
| Standalone render (T13) | v1 layout renders at 1060×640, EB Garamond faces, 16 pads, no blank page → `gates/standalone.png`. The Web Inspector console was **not read** (no headless access). Logged as a human check for verify. | — |

COMPAT-01 met: pluginval L10 passes on VST3 and AU with all 193 params.

## Deviations

From CONTEXT / plan (D1 and D5 already recorded in CONTEXT.md amendments):
1. **StateCodec pre-walks the whole tree** before `readFromData` and rejects counts/lengths exceeding the remaining bytes, truncation, or depth > 64. Without this, a crafted blob could force a multi-GB allocation. A truncated `OSDM` blob therefore leaves state unchanged instead of half-loading it.
2. **Restore strips every non-`PARAM` child**, not only Pads/Samples/UI (unknown v2 children don't linger).
3. **Non-finite `PARAM` values are replaced by the param default** on restore.
4. **Pad slots reset to factory defaults** before the `Pads` overlay; `selectedPad` → 0 when absent.
5. **Factory sample IDs** chosen by the agent: `factory:v1/{kick, sidestick, snare, clap, snare2, lowfloortom, closedhat, highfloortom, pedalhat, lowtom, openhat, lowmidtom, himidtom, crash, hightom, ride}`. **Stage 2.1 FLAC names must match.**
6. **Tune text:** within 0.005 of an integer shows as a whole semitone (matches the page).
7. **Pan text has no space** (`L50`, `R100`), matching the page; type-in accepts both forms.
8. No parameter unit labels (text functions carry units).
9. Tests block is `if(OUARICON_BUILD_TESTS AND APPLE)` (O-simpleWavetable precedent).
10. P1 "on-grid" = values that survive JUCE's own normalise/denormalise unchanged. The comparison is still bit-exact (D10 not loosened).
11. **Execute-session fixes:**
    - The agent had retyped the four T7 UI copies; all four failed `cmp`, so they were replaced by shell `cp`. They are now byte-identical to their sources.
    - In the harness, `AudioParameterChoice::getDefaultValue()` is private, so it is now called through the `AudioProcessorParameter*` base.

## Environment incident (not plugin code)

- **What broke:** the first configure failed in the FetchContent dependency `sanisizer`. It is pulled at `master` by umappp (O-TextureForge), and upstream rewrote its history, so the update rebase conflicted.
- **Fix:** `git reset --hard origin/master` in `build/_deps/sanisizer-src`. This is a third-party cache clone with no local edits, and the reset gives the same state a fresh clone or CI would get. Configure is then clean.
- **Note:** the cache var `FETCHCONTENT_UPDATES_DISCONNECTED_SANISIZER` was briefly set ON, then restored to OFF.
- **Watch:** O-TextureForge now compiles against the newer sanisizer (691cecd) on its next build.

## Deferred

- `modules/registry.yaml` `used_by` for webview-drop-streaming + eb-garamond (D9 — file is dirty from another session).
- 2.1 replaces the `_Samples` placeholder with the factory kit FLACs.
- 3.1 relays, attachments, native functions, `SessionManager`, activity timer.
- Human check: Standalone Web Inspector console. Expect only "unknown to the backend" warnings for unregistered natives, and no thrown init error.
