---
title: "O-simpleDrumMachine Stage 1 (Foundation) — Execution Plan"
created: 2026-11-19
juce_version: "8.0.15"
summary: "Six waves, serial: (W0) pre-flight, (W1) ParamIDs + StateCodec + processor shell (193 params, binary 'OSDM' state), (W2) static v1 UI tree + real WebView editor with no relays, (W3) state-check harness, (W4) CMakeLists landed LAST + one non-destructive configure + build + gate battery (state-check, pluginval L10 ×2, auval, i18n gates, Standalone render), (W5) bookkeeping + path-scoped commit."
stages: [1]
agents: [foundation-shell-agent]
requirements: [COMPAT-01]
---

# O-simpleDrumMachine — Stage 1 Execution Plan (Foundation)

## Goal

O-simpleDrumMachine 0.1.0 builds as VST3 + AU + Standalone (`aumu OsDm OuDv`), a **silent** instrument (MIDI in, stereo out, latency 0, tail 5 s). All **193** parameters are registered in exact `parameter-spec.md` order (master ungrouped, then 16 `pad{N}` groups × 12) with `ParameterID{id,1}`, skew-only ranges and the spec's text functions. State is a binary ValueTree behind `'OSDM'` + uint32 version 1, with `Pads` / `Samples` / `UI` children that round-trip with types preserved, and hostile blobs never crash. The editor is the real WebView editor serving the finalized v1 UI statically (no relays). pluginval L10 passes on VST3 + AU, `auval -v aumu OsDm OuDv` passes (COMPAT-01), and the repo i18n gates (currently red on `main` because this folder has no `i18n.js`) go green.

**Out of scope:** any sample playback or DSP (2.x), the factory kit FLACs (2.1), FUNC-06 Missing-pad behaviour (2.3), relays / attachments / native functions / `SessionManager` / activity timer (3.1), presets.

---

## Inputs (required reading for the executor)

| File | Purpose |
|---|---|
| `stages/1-foundation/CONTEXT.md` | Binding decisions. **Amended by plan decision D1 below** (UI child schema). |
| `stages/1-foundation/RESEARCH.md` | Q1–Q6, Reuse map, Pitfalls 1–14, Recommendations 1–7. Authoritative over ROADMAP/ARCHITECTURE where they differ, except where D1–D10 below override it. |
| `parameter-spec.md` (LOCKED, sha256 `ecd25c43…b2776d`) | The contract: definitions `:31-153`, choke defaults `:155`, interval decisions `:178`, non-parameter state `:188`, Full ID List `:214-410`. **Never edited.** |
| `research/ARCHITECTURE.md` §8, D6 | State tree + restore order; layout rules. |
| `mockups/v1-PluginEditor.{h,cpp}`, `v1-CMakeLists.txt`, `v1-integration-checklist.md` (processor-side contract) | Editor template, UI resource list, names Stage 3 expects. |
| `plugins/O-simpleSampler/CMakeLists.txt` | CMake base (IS_SYNTH + WebView2 + dual binary-data). |
| `plugins/O-ParametricEQ/Source/PluginProcessor.cpp:282-370`, `.h:454-456` | Table-driven grouped layout, cached atomic array, `static_assert` counts. |
| `plugins/O-simpleWavetable/Source/PluginProcessor.cpp:343-349, 779-850`, `tests/state-check/main.cpp`, `CMakeLists.txt:121-126` | Bus check, editor guard, restore discipline, state-check harness + wiring. |
| `scripts/param-dump/ParamDump.cmake:67` | `ouaricon_add_processor_console` (skips `PluginEditor*`, `JUCE_WEB_BROWSER=0`, FATALs on a missing driver). |
| `plugins/O-ParametricEQ/.planning/stages/4-polish/verify-4.2/battery.sh` | `step()` wrapper with rc + timestamps (wall time). |

---

## Plan-phase decisions

- **D1 `UI` child schema follows the locked spec (user-confirmed 2026-11-19).** Children: `Pads`, `Samples`, `UI`. `UI` properties: `selectedPad` (int, clamped 0..15) and `uiLanguage` (string, allow-list `en`/`fr`/`zh-Hans`, unknown → `en`). **`tipsEnabled` is not persisted** — hover help stays in the page's `localStorage` (`osdm.tipsEnabled`), the family contract. CONTEXT's "bool type preserved" is satisfied by a codec-level probe (P2b) over a tree carrying int/bool/string/double/int64/MemoryBlock properties. The pool child is named `Samples` (CONTEXT/ARCHITECTURE), not the spec's prose "Pool". T2 records this amendment in CONTEXT.md.
- **D2 Version `0.1.0`**, single-sourced via `set(OSIMPLEDRUMMACHINE_VERSION 0.1.0)` and the `VERSION` keyword (never `PLUGIN_VERSION`).
- **D3 AU `PLUGIN_CODE OsDm`**, manufacturer `${OUARICON_MANUFACTURER_CODE}` (`OuDv` dev). Gate: `auval -v aumu OsDm OuDv`.
- **D4 Processor class `OSimpleDrumMachineAudioProcessor`**, editor `OSimpleDrumMachineAudioProcessorEditor` (template names). Public: `getAPVTS()`, `std::atomic<int> uiLanguage`, `static juce::String languageCode (int)`, `static int languageIndex (const juce::String&)`, `getSelectedPad()/setSelectedPad(int)`, `std::atomic<uint32> selectionEpoch` (bumped only by `setStateInformation`). APVTS state type `"OSimpleDrumMachine"`.
- **D5 Invalid / unrecognised blob → state unchanged** (suite precedent; a host handing garbage cannot wipe a session). Wrong root type → ignored. Version > 1 → best-effort parse of known children + params. XML fallback (`getXmlFromBinary`) only when the magic is absent; fallback custom props gated on `isVoid()`, never on type.
- **D6 Register no native functions** in Stage 1 (Pitfall 4). The page's calls to `getUiLanguage` etc. must degrade without a provider; if the page blanks or throws because of it, STOP and report (do not register a partial set).
- **D7 `CMakeLists.txt` is written LAST** (T7), after every file it names exists. The root globs `plugins/*`, so a broken plugin CMake breaks the shared configure for every concurrent session. One configure, non-destructive: `cmake -S . -B build` — **never** `build-and-install.sh --reconfigure` (it `rm -rf build`).
- **D8 `_Samples` placeholder** = `Source/samples/factory-kit.json` containing `{"version":1,"pads":[]}`. Not read by code in Stage 1. 2.1 appends FLACs; NAMESPACE/HEADER_NAME never change.
- **D9 `modules/registry.yaml` is not touched or staged** (dirty from another session). `used_by` registration is deferred to a separate path-scoped task; note it in SUMMARY.
- **D10 Round-trip exactness** is `get()` / `getValue()` bit-equality across all 193 on **on-grid** test values (Pitfall 8). If any row misses, do not loosen it: STOP and report the IDs + deltas.

---

## Tasks

**Roles.** **[agent]** = foundation-shell-agent writes files (no Bash). **[run]** = the execute session runs commands and commits. **BG** = `run_in_background`, log to `$S/<name>.log`. `$S` = the executing session's scratchpad, never `/tmp`. Paths are relative to `plugins/O-simpleDrumMachine/` unless they start with `scripts/`, `build/`, `modules/`, `.github/` or `~`.

### Wave 0 — pre-flight

**T1. Pre-flight** [run]
- Files: none. Save outputs to `$S/preflight.txt`.
- Depends on: none.
- Done when (any mismatch → STOP):
  - `shasum -a 256 .planning/parameter-spec.md` = `ecd25c43de443a3c5fce15d687c960fb3319fbf14038bc32d036cf3de6b2776d`; BRIEF = `7d4bd653…9fbca`.
  - `grep -h PLUGIN_CODE plugins/*/CMakeLists.txt | grep -c OsDm` = 0.
  - `cat .github/juce-version.txt` = `8.0.15`; `grep OUARICON_BUILD_TESTS build/CMakeCache.txt` = `:BOOL=ON`.
  - `ls -A plugins/O-simpleDrumMachine` = `.planning` only.
  - Baselines recorded: `node scripts/check-i18n.js | tail -1` (plan time: `ALL CHECKS PASS — 49 localized plugin(s)`); `i18n-fr-lint` and `i18n-zh-lint` exit codes (plan time: 2, "no i18n.js" for this plugin — locate the exact invocations in `.github/workflows/ui-static-gates.yml`).
  - `git branch --show-current` = `main`; `git status --short` → `$S/git-status-T1.txt`. Everything outside `plugins/O-simpleDrumMachine` is foreign (plan time: `.claude/agent-memory/*`, `.claude/compaction-snapshot.md`, `.planning/STATE.md`, `.planning/state.json`, `modules/registry.yaml`, O-GrainScatter / O-GranulatorInstrument untracked files).

### Wave 1 — processor shell (agent writes; nothing configures yet)

**T2. Record D1 in CONTEXT.md** [agent]
- Files: `.planning/stages/1-foundation/CONTEXT.md` (append an "Amendments (plan phase)" section: UI child = `selectedPad` + `uiLanguage`; `tipsEnabled` stays in localStorage; bool coverage via codec probe; pool child = `Samples`).
- Depends on: T1.

**T3. `Source/ParamIDs.h`** [agent]
- AGPL-3.0-or-later header (copy from `scripts/param-dump/main.cpp:1-18`).
- `namespace ParamIDs`: `kNumPads = 16`, `kParamsPerPad = 12`, `kNumParams = 193`; suffix table in spec order `start tune level pan attack decay filter_type cutoff reso reverse velsens choke` + display names (`Start … Choke Group`, `Resonance`, `Velocity Sensitivity`); `inline juce::String padParamId (int pad /*1..16*/, int slot)`; `masterLevel = "master_level"`; `enum Slot { Start, Tune, … Choke }`; `static_assert (1 + kNumPads * kParamsPerPad == kNumParams)`.
- The editor's suffix tables (`mockups/v1-PluginEditor.cpp:51-90`) move here per checklist `:95`; T6 references them.
- Depends on: T1.

**T4. `Source/StateCodec.h/.cpp`** [agent]
- Free functions, no processor dependency:
  - `juce::MemoryBlock encodeState (const juce::ValueTree&)` → bytes `'O','S','D','M'`, `writeInt (kStateVersion /*1*/)` (LE), `tree.writeToStream`.
  - `juce::ValueTree decodeState (const void*, size_t, uint32& versionOut)` → invalid on size < 8, magic mismatch, version 0, or `readFromData` yielding invalid. Validate header **before** calling `readFromData` (Pitfall: `jassertfalse` on corrupt counts — harness built Release anyway).
  - `bool hasMagic (const void*, size_t)`.
- Depends on: T1.

**T5. `Source/PluginProcessor.h/.cpp`** [agent]
- **Buses:** `BusesProperties().withOutput ("Output", stereo, true)`; `isBusesLayoutSupported`: main out == stereo and main input disabled (Wavetable `:343-349`, mono arm dropped). `acceptsMidi() true`, `producesMidi() false`, `isMidiEffect() false`, `getTailLengthSeconds() 5.0`, `setLatencySamples (0)` in `prepareToPlay`.
- **Layout** (`createParameterLayout`), per spec definitions `:31-153` (ranges, skew centres, intervals, defaults, units — copy from the spec, do not re-derive):
  - `master_level` first, ungrouped.
  - Pads 1..16: `std::make_unique<AudioProcessorParameterGroup> ("pad" + N, juce::String (juce::CharPointer_UTF8 ("Pad ")) + N + juce::String (juce::CharPointer_UTF8 (" \xc2\xb7 note ")) + (35 + N), " | ")`, 12 children in slot order. Host names `"Pad {N} {Name}"`, `"Master Level"`.
  - `ParameterID{id, 1}` on all 193. Skew via `setSkewForCentre` only; Tune and Pan interval 0.
  - Defaults: cutoff 1000 Hz, decay 5000 ms (top of range), choke `(N == 7 || N == 9 || N == 11) ? 1 : 0` (choice index), others per spec.
  - Text functions (all non-ASCII via `CharPointer_UTF8`): Decay ≥ 4999.5 → `"Full"`; Level/Master ≤ −59.95 → `"−∞"`; Pan → `L{n}` / `C` / `R{n}` per spec; Tune signed `"+x.xx st"` / `"−x.xx st"` per spec. valueFromString accepts `"Full"`, `"-inf"`, `"−∞"`, `"inf"` (case-insensitive) and the L/C/R forms so host type-in round-trips.
  - No parameter listeners; no parameter writes another parameter.
- **Cached atomics:** `std::array<std::array<std::atomic<float>*, 12>, 16> padRaw` + `std::atomic<float>* masterRaw`, filled from `getRawParameterValue`, each `jassert (ptr != nullptr)`. `static_assert` on counts.
- **`processBlock`:** `juce::ScopedNoDenormals`; `buffer.clear()`; ignore MIDI. (Stage 2 replaces.)
- **Stage-1 model (message thread only):** `struct PadSlot { juce::String source, name, origPath; }` × 16, defaults `factory:v1/<kit name>` + display name per spec "Choke Defaults by Pad" `:155` table; `selectedPad` (int 0..15, default 0); `uiLanguage` atomic + `languageCode`/`languageIndex` (Sampler `:1106-1157`); `selectionEpoch`.
- **`getStateInformation`:** `auto state = apvts.copyState();` remove every `Pads`/`Samples`/`UI` child (all copies), then append freshly built `Pads` (16 × `Pad index source name origPath`), empty `Samples`, `UI selectedPad=int uiLanguage=string`; `encodeState` → `destData`.
- **`setStateInformation`** (ARCHITECTURE §8 order; steps 3–4 no-ops until 2.x):
  1. `decodeState`; if invalid and no magic → `getXmlFromBinary` fallback → `ValueTree::fromXml`; if still invalid → return (D5).
  2. Root type ≠ `apvts.state.getType()` → return.
  3. Parse custom children into the model (clamp `selectedPad`, allow-list language, `uiLanguage` restored only when present, `source`/`name`/`origPath` as strings; `origPath` is metadata only and never opened).
  4. Strip **all** `Pads`/`Samples`/`UI` children from the tree (Pitfall 6); recreate any absent `PARAM` child at its default (Wavetable `:807-850`); `apvts.replaceState (tree)`.
  5. `++selectionEpoch`.
- **`createEditor`:** `#if JUCE_WEB_BROWSER` → `new OSimpleDrumMachineAudioProcessorEditor (*this)`, `#else` → `GenericAudioProcessorEditor`; `#include "PluginEditor.h"` inside the same guard (Wavetable `:779-791`).
- Depends on: T3, T4.

**T6. `Source/samples/factory-kit.json`** [agent] — `{"version":1,"pads":[]}` (D8). Depends on: T1.

### Wave 2 — static v1 UI + editor

**T7. UI tree** [agent]
- Copy verbatim: `mockups/v1-ui.html` → `Source/ui/public/index.html`; `mockups/v1-i18n.js` → `Source/ui/public/js/i18n.js`; JUCE `modules/juce_gui_extra/native/javascript/{index.js,check_native_interop.js}` → `Source/ui/public/js/juce/`. (The agent has no Bash: read + write the files; the run session then `cmp`s each against its source.)
- **Do not** create `Source/ui/public/modules/` (configure-time, gitignored).
- Depends on: T1.

**T8. `Source/PluginEditor.h/.cpp`** [agent]
- Start from `mockups/v1-PluginEditor.{h,cpp}`. Keep: member declaration **order** (relays → `SessionManager` → WebView → attachments) with the relay / attachment / `dropSessions` / timer members commented out as `// Stage 3.1`; `getResource()` with **all 9 branches** (index, i18n, juce js ×2, webview-drop-streaming JS, eb-garamond css + 3 woff2) — this satisfies check-i18n [8] (`"/js/i18n.js"` and `i18n_js` in code); WebView options with `withBackend(webview2)` + `withWinWebView2Options(...withUserDataFolder(...))` + `areOptionsSupported` probe + fallback link; `withNativeIntegrationEnabled()`; `withResourceProvider`; `setSize (1060, 640)`; `setResizable (false, false)`.
- Remove: relays, attachments, native-function registrations (D6), `Timer`, `#include "WebViewDropStreaming.h"` usage (keep it commented `// Stage 3.1`). Suffix tables come from `ParamIDs.h`.
- Must compile with `JUCE_WEB_BROWSER=1` and not be referenced by the console target (filename `PluginEditor*` is skipped by `ouaricon_add_processor_console`).
- Depends on: T3, T5, T7.

### Wave 3 — state-check harness

**T9. `tests/state-check/main.cpp`** [agent]
- Shape from `O-simpleWavetable/tests/state-check/main.cpp` (`row()` / tally, nonzero exit on any FAIL). Probes:
  - **P0 contract:** 193 params in Full ID List order (`:214-410`): exact IDs, host names, types (Float/Choice/Bool), version hint 1; 16 groups with byte-exact UTF-8 names `Pad N · note 35+N` and separator `" | "`; master ungrouped; defaults (cutoff 1000, decay 5000 → text `"Full"`, choke 7/9/11 = 1 else 0, Level at −60 → `"−∞"` byte-exact, pan 0 → `"C"`); each param's range start/end/interval/skew equals the spec value.
  - **P1:** all 193 set to distinct on-grid non-defaults (host-normalised `setValueNotifyingHost`) survive save → fresh instance → load, `getValue()` bit-equal (D10).
  - **P2a:** plugin `UI` child types: `selectedPad` isInt, `uiLanguage` isString; values survive (e.g. 11, `"zh-Hans"`); custom `Pads` source/name/origPath strings survive.
  - **P2b:** `StateCodec` round-trip of a synthetic tree with int, bool true/false, string, double, int64, MemoryBlock props — every type and value preserved.
  - **P3:** two reopen cycles → exactly one `Pads`/`Samples`/`UI` in the saved tree, and the live `apvts.state` holds none of them.
  - **P4 hostile blobs** (no crash, state unchanged where D5 says): empty, 3 bytes, random 4 KB, `OSDM` + truncated, `OSDM` + version 0, wrong root type, version 2 with known children + an unknown child (best-effort: known values restored), legacy `copyXmlToBinary` of a valid tree (fallback restores params), out-of-range `selectedPad` (99 → clamped) and unknown language (→ `en`).
  - **P5 shell identity:** `acceptsMidi`, 0 in / 2 out, latency 0, tail 5.0, mono-out and 5.1-out layouts rejected, stereo-in rejected.
  - **P6 silent render:** prepare 48 k / 512, 50 blocks with note-ons 36–51 and random block sizes 1..2048 → every sample == 0 and finite.
- Depends on: T5.

### Wave 4 — CMake LAST, configure, build, gates

**T10. `CMakeLists.txt`** [agent]
- From `O-simpleSampler/CMakeLists.txt` minus its render-harness block:
  - `include(${CMAKE_SOURCE_DIR}/modules/cmake/OuariconModules.cmake)` at the top; `set(OSIMPLEDRUMMACHINE_VERSION 0.1.0)`.
  - Plugin block: `VERSION "${OSIMPLEDRUMMACHINE_VERSION}"`, `PRODUCT_NAME "O-simpleDrumMachine${OUARICON_DEV_SUFFIX}"`, `PLUGIN_MANUFACTURER_CODE ${OUARICON_MANUFACTURER_CODE}`, `PLUGIN_CODE OsDm`, `IS_SYNTH TRUE`, `NEEDS_MIDI_INPUT TRUE`, `NEEDS_MIDI_OUTPUT FALSE`, `NEEDS_WEB_BROWSER TRUE`, `NEEDS_WEBVIEW2 TRUE`, `EDITOR_WANTS_KEYBOARD_FOCUS FALSE`, `FORMATS VST3 AU Standalone`.
  - `target_sources`: `PluginProcessor.cpp`, `PluginEditor.cpp`, `StateCodec.cpp`.
  - `ouaricon_add_module(O-simpleDrumMachine webview-drop-streaming)` **live** and **before** `_UIResources`. No `webview-relay-manager`.
  - `_UIResources` exactly as `mockups/v1-CMakeLists.txt:24-46` (NAMESPACE `UIBinaryData`, HEADER_NAME `UIBinaryData.h`).
  - Link list per ARCHITECTURE; `juce_generate_juce_header` after `target_link_libraries`.
  - `_Samples` **after** the header gen: NAMESPACE `BinaryData`, SOURCES `Source/samples/factory-kit.json`.
  - Compile defs: `JUCE_WEB_BROWSER=1`, `JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1`, `JUCE_USE_CURL=0`, `JUCE_VST3_CAN_REPLACE_VST2=0`, `JUCE_DISPLAY_SPLASH_SCREEN=0`, plus the Sampler's remaining defs.
  - `if (OUARICON_BUILD_TESTS)` → `ouaricon_add_processor_console(O-simpleDrumMachine-state-check …tests/state-check/main.cpp)` as in Wavetable `:121-126`.
  - **No comment may contain the JUCE plugin-target macro name followed by `(`** (Pitfall 10).
- Depends on: T3–T9 (every file it names exists).

**T11. Configure + build** [run, BG]
- `cmake -S . -B build > $S/configure.log 2>&1` (non-destructive, D7). Confirm `Source/ui/public/modules/webview-drop-streaming.js` now exists and is untracked-ignored (`git check-ignore`).
- `scripts/resolve-target.sh cmake-target O-simpleDrumMachine` → `O-simpleDrumMachine`.
- `ninja -C build O-simpleDrumMachine_VST3 O-simpleDrumMachine_AU O-simpleDrumMachine_Standalone O-simpleDrumMachine-state-check > $S/build.log 2>&1` (BG). Zero errors; new warnings in our sources listed in SUMMARY.
- `cmp` each T7 copy against its source (4 files) → identical.
- On failure: fix in our files only, re-run the failing target; never `rm -rf build`.
- Depends on: T10.

**T12. Gate battery** [run, BG] — `stages/1-foundation/battery.sh` modelled on O-ParametricEQ `verify-4.2/battery.sh` (`step()` wrapper: `<step>.log`, rc, start/end timestamps → wall time), logs under `stages/1-foundation/gates/`:
  1. `state-check` → rc 0, all P0–P6 PASS (paste the tally).
  2. `./scripts/build-and-install.sh O-simpleDrumMachine` (cache clear + dual-variant sweep + install `-dev` bundles).
  3. pluginval VST3: `/Applications/pluginval.app/Contents/MacOS/pluginval --strictness-level 10 --timeout-ms 600000 --validate ~/Library/Audio/Plug-Ins/VST3/O-simpleDrumMachine-dev.vst3` → `SUCCESS`; record wall time.
  4. pluginval AU (same flags, the `.component`) → `SUCCESS`; wall time.
  5. `auval -v aumu OsDm OuDv` → `AU VALIDATION SUCCEEDED` (cold first run ~80 s is expected).
  6. `node scripts/check-i18n.js` → `ALL CHECKS PASS — 50 localized plugin(s)` (baseline 49 + this plugin).
  7. `i18n-fr-lint` and `i18n-zh-lint` (CI invocations from `ui-static-gates.yml`) → exit 0 (baseline 2).
- Run with `run_in_background`; never in the foreground (600 s watchdog).
- Depends on: T11.

**T13. Standalone render (gate 5)** [run]
- Launch `build/plugins/O-simpleDrumMachine/O-simpleDrumMachine_artefacts/Release/Standalone/O-simpleDrumMachine-dev.app` (or `/show-standalone`); screenshot to `stages/1-foundation/gates/standalone.png`.
- Done when: the v1 layout renders at 1060×640 (16 pads, editor strip, EB Garamond faces — not the system serif fallback), no blank page, no Web Inspector console errors other than expected unregistered-native-function warnings (D6 — list any verbatim in SUMMARY; a thrown error that halts init = FAIL).
- If the screen is locked, record "deferred to human check" rather than a vacuous pass (MEMORY locked-screen throttle).
- Depends on: T11.

### Wave 5 — bookkeeping + commit

**T14. SUMMARY + STATUS** [run]
- `stages/1-foundation/SUMMARY.md`: what was built, gate table with wall times, the state-check tally, D1/D5 deviations from CONTEXT/ARCHITECTURE, deferred items (registry `used_by` for webview-drop-streaming + eb-garamond, 2.1 replaces the `_Samples` placeholder, 3.1 relays/natives).
- `STATUS.md`: `gsd_phase: execute_complete`, `next_action: plugin_verify_stage_1`, version 0.1.0, AU code `OsDm`. Contract checksums unchanged.
- `PLUGINS.md`: update this plugin's row only if one exists / the convention requires it at Stage 1; then run the duplicate check.

**T15. Path-scoped commit** [run]
- Immediately before: `git branch --show-current` = `main`; `git status --short` — nothing staged from foreign paths.
- `git add plugins/O-simpleDrumMachine` (gitignored `Source/ui/public/modules/*` must NOT appear — never `-f`), then `git commit -m "feat(O-simpleDrumMachine): Stage 1 foundation — 193-param shell, OSDM state codec, static v1 UI" -- plugins/O-simpleDrumMachine [PLUGINS.md]`.
- Never stage `modules/registry.yaml`. Never tag.
- Depends on: T14.

---

## Dependency graph

```
T1 ─┬─ T2
    ├─ T3 ─┐
    ├─ T4 ─┼─ T5 ─┬─ T8 ─┐
    ├─ T6  │      └─ T9 ─┤
    └─ T7 ─┴──────── T8  ├─ T10 ─ T11 ─┬─ T12 ─┐
                         │             └─ T13 ─┴─ T14 ─ T15
```

---

## Success Criteria

- [ ] VST3, AU and Standalone build from a non-destructive reconfigure; no other plugin's build broken.
- [ ] 193 params in exact spec order/IDs/names/ranges/defaults, 16 groups with UTF-8 names, master ungrouped, version hint 1 (state-check P0).
- [ ] Text functions: `"Full"`, `"−∞"`, `L/C/R`, signed st — byte-exact, and host type-in round-trips.
- [ ] Binary `'OSDM'` v1 state: all 193 params + `Pads`/`Samples`/`UI` round-trip bit-exact with types preserved (P1, P2a, P2b); no duplicate custom children after two reopens (P3).
- [ ] Hostile blobs never crash; invalid → unchanged, v2 → best-effort, XML legacy → restored (P4).
- [ ] Shell identity: MIDI in, 0/2 ch, latency 0, tail 5 s, only stereo-out accepted (P5); silent, finite output (P6).
- [ ] pluginval L10 SUCCESS on VST3 and AU, wall times recorded (COMPAT-01).
- [ ] `auval -v aumu OsDm OuDv` SUCCEEDED.
- [ ] `check-i18n` ALL PASS (50 plugins); `i18n-fr-lint` / `i18n-zh-lint` exit 0 (fixes the red-on-main gates).
- [ ] Standalone renders the static v1 UI with EB Garamond, no blocking console errors.
- [ ] One path-scoped commit; `modules/registry.yaml` and gitignored module copies unstaged.
