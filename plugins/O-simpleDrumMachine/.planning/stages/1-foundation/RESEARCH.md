# Stage 1: Foundation - Research

**Researched:** 2026-11-19 · **Domain:** JUCE 8.0.15 instrument shell (193-param APVTS, binary ValueTree state, static WebView UI)
**Confidence:** HIGH. Every claim below was read in this session from repo files or the local JUCE 8.0.15 source (`/Users/taylorbrook/JUCE`, `juce_StandardHeader.h:42-44` = 8.0.15).
**Scope:** a light pass. ROADMAP "Stage 1: Foundation", ARCHITECTURE §8/§10/D6 and `parameter-spec.md` are authoritative and are not restated here. Contract checksums were re-verified unchanged: spec `ecd25c43…b2776d`, ARCHITECTURE `07f920d8…`, ROADMAP `214ca1b0…`, BRIEF `7d4bd653…`.

<user_constraints>
## User Constraints (from CONTEXT.md, locked)
`stages/1-foundation/CONTEXT.md` is authoritative. The load-bearing lines are:
- COMPAT-01: pluginval strictness 10 on the silent shell, all 193 params, VST3 + AU.
- Params exactly as `parameter-spec.md`. Use `ParameterID{id,1}`, 16 groups `("pad{N}", "Pad {N} · note {35+N}", " | ")` with master ungrouped, skew-only ranges, Tune/Pan interval 0, no listeners, no param writes a param, and cached `std::atomic<float>*` (16×12 + master).
- CMake per ROADMAP: two binary-data targets, `_Samples` (BinaryData) and `_UIResources` (UIBinaryData). Stereo out only, `setLatencySamples(0)` in prepareToPlay, tail 5 s.
- State: binary ValueTree, `'OSDM'` + uint32 version 1, `Pads`/`Samples`/`UI` children. `getXmlFromBinary` is a fallback. A higher version gets a best-effort parse and must never crash.
- Editor: **static v1 UI, no relays.** Start from the `mockups/v1-PluginEditor.*` template with relays and attachments stripped. Keep the destruction-order layout. Use `withBackend(webview2)` + `withUserDataFolder()`.
- FUNC-06 is implemented in 2.3, not here. Deferred: relays/attachments/natives (3.1), sample engine (2.x).
</user_constraints>

## Summary
- **AU code: use `PLUGIN_CODE OsDm`.** It is unique among all 49 plugin CMakeLists (no `PLUGIN_CODE` exists anywhere for this plugin yet) and among the 84 Ouaricon AU registrations installed on this machine. The manufacturer comes from `${OUARICON_MANUFACTURER_CODE}`: `OuDv` for dev builds, `OuAu` for release. The gate command is `auval -v aumu OsDm OuDv`.
- **Closest analogs:**
  - **O-simpleSampler** for CMake: IS_SYNTH + WebView2, and the dual `BinaryData`/`UIBinaryData` targets.
  - **O-simpleWavetable** for state (strip custom children before `replaceState`, default absent params) and for the Stage-1 `state-check` console harness.
  - **O-ParametricEQ** for a table-driven grouped layout plus a cached raw-atomic array (316 params).
  - **No plugin in the repo serialises a binary ValueTree.** The `'OSDM'` codec is new code.
- **The repo's UI gates are red on `main` right now because of this plugin.** `i18n-fr-lint` and `i18n-zh-lint` exit 2 with "O-simpleDrumMachine ERROR no i18n.js under either UI root". Copying the v1 UI fixes this. A scratch-tree probe of the unmodified mockup bundle passes `check-i18n`, `i18n-fr-lint` and `i18n-zh-lint`.
- **`webview-drop-streaming` is required in Stage 1, not 3.1.** `index.html` statically imports `./js/modules/webview-drop-streaming.js`. Without `ouaricon_add_module`, the JS is neither copied nor served, the module import fails, and the page renders blank. Do **not** add `webview-relay-manager`: it has no combo support and `used_by: []`.
- **Measured pluginval cost is small.** O-ParametricEQ (316 params) ran L10 in about 20 s per format. Use the repo-standard `--timeout-ms 600000` anyway, run it in the background, and record wall time. The first build needs a non-destructive `cmake -S . -B build`. `build-and-install.sh --reconfigure` does `rm -rf build`, which wipes the shared build of 49 plugins.

## Findings

### Q1. AU manufacturer and subtype uniqueness
- **Manufacturer.** Every plugin uses `PLUGIN_MANUFACTURER_CODE ${OUARICON_MANUFACTURER_CODE}` (49/49). That variable is `OuAu` for release and `OuDv` for dev, `[VERIFIED: CMakeLists.txt:24-31]`:
  ```
  set(OUARICON_MANUFACTURER_CODE OuAu)
  set(OUARICON_MANUFACTURER_CODE OuDv)
  ```
- **No code was proposed** in the ROADMAP, the mockup CMake or STATUS. `REQUIREMENTS.md:126` leaves `<subtype> <mfr>` as placeholders.
- **Census of the 49 `PLUGIN_CODE`s** (grep `plugins/*/CMakeLists.txt`) found no duplicates. The simple family uses `OSiA OSiB OSiF OSiS OSiW OsGr OsSm OsPM OSAm OuSr`.
- **Installed AUs** (`auval -a`, 84 `OuDv`/`OuAu` rows) add the retired codes `OCb5 OCbP OuEQ`.
- `OsDm`, `OSiD`, `OsDM` and `OSDM` all hit zero in both lists. **Choose `OsDm`.** It follows the `OsSm`/`OsGr` pattern, and it differs from the `'OSDM'` state magic, so a grep never confuses the two. AU FourCCs are case-sensitive.

### Q2. Analogs to copy from
| Need | Source (read this session) | What to take |
|---|---|---|
| (a) IS_SYNTH WebView CMake | `plugins/O-simpleSampler/CMakeLists.txt:14-28` (plugin block with `${OUARICON_DEV_SUFFIX}`, `NEEDS_WEBVIEW2 TRUE`), `:54` (`ouaricon_add_module` before binary data), `:63-82` (`NAMESPACE UIBinaryData` / `HEADER_NAME UIBinaryData.h`), `:85-108` (link list + `juce_generate_juce_header`), `:121-127` (`_Samples` `NAMESPACE BinaryData`, after the header gen), `:133-139` (compile defs incl. `JUCE_VST3_CAN_REPLACE_VST2=0`) | Near drop-in. Version via a `set(OSIMPLEDRUMMACHINE_VERSION …)` single source as in `O-simpleBeatmaker/CMakeLists.txt:18,25`. Use the `VERSION` keyword, never `PLUGIN_VERSION` (MEMORY critical_plugin_version_keyword_ignored_by_juce) |
| (b) Binary state with magic + version | **No precedent** (repo grep for `.writeToStream` / `ValueTree::readFromData` over plugins/modules/tools finds 0). Restore discipline comes from `O-simpleWavetable/Source/PluginProcessor.cpp:807-850`: root-type check, detach the custom child, strip ALL copies before `replaceState`, and recreate absent `PARAM` children at their default | New `StateCodec` (see Recommendations). Child-building idiom: `O-simpleSampler/Source/PluginProcessor.cpp:1094-1104` (`getOrCreateChildWithName`) |
| (c) 16×N grouped layout + cached atomics | `O-ParametricEQ/Source/PluginProcessor.cpp:282-317` (table of defs, `"band"+NN` groups, `"|"` separator), `:334-370` (`rawValues[i] = getRawParameterValue(...)` + jasserts), `.h:454-456` (`static_assert (kNumParams == 196 …)`) | Same shape: `kPadDefs[12]`, `std::array<std::atomic<float>*, 193>` or `[16][12]` + master, and `static_assert` the counts |
| (d) State round-trip harness | `O-simpleWavetable/tests/state-check/main.cpp` (P0 param contract, P1/P5 non-default survive a fresh instance, P4 two-reopen, P7 shell identity, P8 hostile blobs), wired at `O-simpleWavetable/CMakeLists.txt:121-126` via `ouaricon_add_processor_console` (`scripts/param-dump/ParamDump.cmake:67`) | Target `O-simpleDrumMachine-state-check`. The helper compiles the processor TUs with `JUCE_WEB_BROWSER=0`, **skips `PluginEditor*`**, and drops `*UIResources` links. It keeps `_Samples`. So `createEditor()` must be guarded exactly like `O-simpleWavetable/Source/PluginProcessor.cpp:779-791` |

The bus-layout analog is `O-simpleWavetable/Source/PluginProcessor.cpp:343-349`: mono or stereo out, and `getMainInputChannelSet().isDisabled()`. CONTEXT says stereo only, so drop the mono arm.

### Q3. Module integration
- **`webview-drop-streaming` 1.0.0** (`modules/registry.yaml:62-80`).
  - `ouaricon_add_module(O-simpleDrumMachine webview-drop-streaming)` globs `cpp/*.h` into the target and the include path (`modules/cmake/OuariconModules.cmake:56-66`). It also `configure_file`-copies `js/webview-drop-streaming.js` to `Source/ui/public/modules/` (`:104-117`). That path is gitignored (`.gitignore:27`, `plugins/*/Source/ui/public/modules/*`).
  - CI recreates the copy with `scripts/sync-ui-modules.js` (`.github/workflows/ui-static-gates.yml:50-54`), which parses **un-commented** `ouaricon_add_module` lines. So the call must be live in Stage 1.
  - The binary-data symbol is `webviewdropstreaming_js`, because hyphens are stripped (MEMORY critical_binary_data_strips_hyphens). It is served at `/js/modules/webview-drop-streaming.js` (`mockups/v1-PluginEditor.cpp:139-142`).
  - The C++ `SessionManager` and `#include "WebViewDropStreaming.h"` are deferred to 3.1. In Stage 1 the header is only on the include path.
- **`eb-garamond` 1.0.0** (`registry.yaml:668+`) is direct-embed only. List the css + 3 woff2 from `${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/…` in `_UIResources` and serve them at `/css/eb-garamond.css` and `/fonts/*.woff2` (`mockups/v1-PluginEditor.cpp:146-160`). No `ouaricon_add_module` is needed.
- **`webview-relay-manager` 1.0.0:** do not add it.
  - `registry.yaml:48-60` shows `used_by: []`.
  - Its header has no `ComboBox` support (grep finds 0 matches), and the drum machine needs 32 combo relays.
  - The v1 template already hand-codes the order relays → SessionManager → WebView → attachments (`mockups/v1-PluginEditor.h:68-101`). ARCHITECTURE cites the module only for this pattern.
- **Registry `used_by`.** `modules/registry.yaml` is **already dirty from another session** (git status `M`). Do not stage it in Stage 1. Registering consumers is a separate path-scoped task (MEMORY project_eb_garamond_registry_used_by_drift).
- **JUCE JS frontend.** `Source/ui/public/js/juce/{index.js,check_native_interop.js}` is byte-identical to `/Users/taylorbrook/JUCE/modules/juce_gui_extra/native/javascript/` and to O-simpleSampler's copies (verified with `cmp`).

### Q4. pluginval
- **Binary:** `/Applications/pluginval.app/Contents/MacOS/pluginval`, v1.0.4. It is not on PATH.
- **Repo convention for L10:** `--strictness-level 10 --timeout-ms 600000`. Sources: `.github/workflows/ci-tests.yml:413`, `.claude/agents/validation-agent.md:178`, and 16 plan uses. That is the most common value; the others are 120000 (×15) and 60000 (×10).
- **Measured cost:** O-ParametricEQ (196 + 120 = 316 params) ran L10 with the editor in about 20 s for VST3 and 18 s for AU. Evidence is the file mtimes in `plugins/O-ParametricEQ/.planning/stages/4-polish/execute-4.1/validators/`: install.log 19:45:18, pluginval-vst3.log 19:45:38, pluginval-au.log 19:45:56. Expect under a minute per format for 193 params plus a WebView editor. Still run it with `run_in_background` (600 s executor watchdog, MEMORY pattern_executor_watchdog_stall_run_long_commands_in_background).
- **Battery template:** `plugins/O-ParametricEQ/.planning/stages/4-polish/verify-4.2/battery.sh:17,59-61`. A `step()` wrapper logs each tool to `<step>.log` with `rc` and a timestamp, which yields the wall time for free.
- **auval:** run it after install. The first `auval -v` after the cache clear pays a registry rescan (about 83 s measured, MEMORY pattern_cold_auval_after_install_rescans_registry), so run it in the background. `auval -a` worked here this session, but gate on the targeted `-v` form.

### Q5. Repo checks Stage 1 will trip
| Check | Trigger | How to satisfy |
|---|---|---|
| `i18n-fr-lint` / `i18n-zh-lint` (CI) | **Already failing on main.** Exit 2 because `plugins/O-simpleDrumMachine/` exists with no `js/i18n.js` | Copy `v1-i18n.js` → `Source/ui/public/js/i18n.js`. The scratch probe passes: fr CLEAN, zh PASSED (95 entries at `mt`, counted, not failed) |
| `check-i18n` [8] (CI) | `scripts/check-i18n.js:1170-1190`: `js/i18n.js` must appear in a `juce_add_binary_data` block (comments stripped), **and** `PluginEditor.cpp` code must contain `"/js/i18n.js"` and `i18n_js` | Keep the resource-provider branch in the real editor (MEMORY pattern_check_i18n_rule8_fails_stage1_placeholder_editor). The scratch probe with the mockup editor and CMake prints `ALL CHECKS PASS` |
| `check-i18n` [12] | Every `.js` in SOURCES must resolve on disk | A live `ouaricon_add_module(... webview-drop-streaming)`. Locally, configure once |
| `resolve-target.sh` | The awk matches `juce_add_plugin(` **before** stripping `#` (`scripts/resolve-target.sh:37-48`) | Never write that token followed by `(` in a CMake comment. The mockup header already avoids it (`v1-CMakeLists.txt:9-11`) |
| `build-and-install.sh` | It skips configure when `build/` exists (49 plugins are already configured). The new folder is only discovered by the root `file(GLOB)` at configure time. `--reconfigure` = `rm -rf build` (`:251-257`) | Run `cmake -S . -B build` once, without deleting. The script builds only `_VST3`/`_AU`. Gate 5 needs `ninja -C build O-simpleDrumMachine_Standalone` explicitly (MEMORY pattern_build_install_skips_standalone_stale_ui) |
| `check-ui-labels`, `boot-all-uis`, `check-ui-canon` | Not CI-blocking. `check-ui-canon` is report-only (`ui-static-gates.yml:64-68`); `check-ui-labels` is a Stage 3 per-plugin gate | Optional in Stage 1 |

### Q6. JUCE 8.0.15 API pins (local source)
- **Groups.** `AudioProcessorParameterGroup (String groupID, String groupName, String subgroupSeparator)` plus a variadic-children form (`…/juce_audio_processors_headless/processors/juce_AudioProcessorParameterGroup.h:113,147`). Add parameters with `addChild (std::unique_ptr<…>)` (`:218`).
  - The headers moved to `juce_audio_processors_headless` in 8.0.15. `juce_audio_processors` depends on it (`juce_audio_processors.h:54`), so the link list is unchanged.
  - The group name contains `·`, so build it as `juce::String (juce::CharPointer_UTF8 ("Pad ")) + …` or with `<<`. Never plain-construct a non-ASCII literal (MEMORY critical_juce_string_char_ctor_is_ascii_only).
- **ParameterID.** `ParameterID (StringLike&& identifier, int versionHint = 0)`, where versionHint "influences parameter ordering in Audio Unit plugins" (`juce_AudioProcessorParameterWithID.h:53-60`).
- **Float params.** `AudioParameterFloat (const ParameterID&, const String& name, NormalisableRange<float>, float defaultValue, const AudioParameterFloatAttributes& = {})` (`juce_AudioParameterFloat.h:76-80`).
  - Attributes: `.withStringFromValueFunction (std::function<String (float, int)>)`, `.withValueFromStringFunction (std::function<float (const String&)>)` and `.withLabel` (`juce_RangedAudioParameter.h:55-69`).
  - Give Level/Master/Decay a valueFromString that accepts "Full", "-inf" and "−∞" so host type-in round-trips.
- **Ranges.** Use `NormalisableRange<float> r (start, end, interval)` and then `r.setSkewForCentre (centre)` (`juce_NormalisableRange.h:63,210`). Interval 0 = continuous (spec "Interval decisions"). `convertFrom0to1` snaps every value to the interval (MEMORY pattern_stepped_range_snap_makes_zero_default_inexact). So Master/Level (−60…6, 0.1) never read exactly 0 dB: compare against the read-back value, not the literal.
- **Binary state.** `void writeToStream (OutputStream&) const`, `static ValueTree readFromStream (InputStream&)` and `static ValueTree readFromData (const void*, size_t)` (`juce_ValueTree.h:470-476`).
  - var types survive: `varMarker_Int=1, BoolTrue=2, BoolFalse=3, Double=4, String=5, Int64=6, Array=7, Binary=8` (`juce_core/containers/juce_Variant.cpp:40-48`).
  - `readFromStream` hits `jassertfalse` on a negative property count (`juce_ValueTree.cpp:1058-1061`), so a Debug harness feeding corrupt blobs will break into the debugger. Build harnesses Release or validate the header first.
- **WebView options.**
  - `Options::withBackend (Backend)` (`juce_WebBrowserComponent.h:159`) and `WinWebView2::withUserDataFolder (const File&)` (`:195`) via `withWinWebView2Options` (`:275`).
  - `withNativeIntegrationEnabled (bool = true)` (`:299`) and `withResourceProvider (ResourceProvider, std::optional<String> allowedOrigin = std::nullopt)` (`:387`), where `ResourceProvider = std::function<std::optional<Resource> (const String&)>` and `Resource { std::vector<std::byte> data; String mimeType; }` (`:107-115`).
  - Also `areOptionsSupported` (`:461`) and `getResourceProviderRoot()` (`:502`). The provider receives bare paths (`"/"`, `"/js/i18n.js"`).
- **Native functions.** JUCE creates the native-function provider only when at least one function is registered (`juce_WebBrowserComponent.cpp:508-513`). Once one exists, a page call to an **unregistered** name hits `jassertfalse` and its promise never settles (`:307-313`).

## Reuse map
| Pattern | Copy from |
|---|---|
| Plugin CMake block, link list, compile defs | `O-simpleSampler/CMakeLists.txt` (whole file, minus the render-harness block) |
| `_UIResources` SOURCES list + eb-garamond | `mockups/v1-CMakeLists.txt:24-46` |
| Grouped table-driven layout + raw atomic array | `O-ParametricEQ/Source/PluginProcessor.cpp:282-370` |
| Shared `ParamIDs` namespace (`all`, `Slot`) | `O-simpleWavetable/Source/PluginProcessor.h:99` (+ editor suffix tables `mockups/v1-PluginEditor.cpp:51-90`, which the checklist says to move into it, `v1-integration-checklist.md:95`) |
| Strip custom children + default absent params on restore | `O-simpleWavetable/Source/PluginProcessor.cpp:795-850` |
| `uiLanguage` atomic + `languageCode`/`languageIndex` | `O-simpleSampler/Source/PluginProcessor.cpp:1106-1157`; contract `mockups/v1-integration-checklist.md:90` |
| Editor-guard for console targets | `O-simpleWavetable/Source/PluginProcessor.cpp:779-791` |
| Instrument bus check | `O-simpleWavetable/Source/PluginProcessor.cpp:343-349` |
| State-check harness + CMake wiring | `O-simpleWavetable/tests/state-check/main.cpp`; `O-simpleWavetable/CMakeLists.txt:121-126` |
| Resource provider, WebView2 branch, fallback link, `setSize(1060,640)` | `mockups/v1-PluginEditor.cpp:104-161, 315-386` |
| Validator battery + wall-time logging | `O-ParametricEQ/.planning/stages/4-polish/verify-4.2/battery.sh` |

## Pitfalls
1. **Empty `_Samples` target is a configure FATAL_ERROR.** `juce_add_binary_data must be passed at least one file to encode` (`JUCE/extras/Build/CMake/JUCEUtils.cmake:464-468`). Stage 1 needs one placeholder source, e.g. `Source/samples/factory-kit.json` with `{"version":1,"pads":[]}`. Phase 2.1 appends the FLACs to it. Never touch NAMESPACE/HEADER_NAME.
2. **Two binary-data targets in one namespace** cause duplicate `getNamedResource` symbols. Both NAMESPACE and HEADER_NAME must differ (MEMORY critical_dual_binary_data_namespace_collision).
3. **Blank page from a missing module JS.** The static import of `webview-drop-streaming.js` fails and takes down the whole inline controller (see Q3).
4. **Partially registered native functions.** If Stage 1 registers some but not all of `getUiLanguage`/`setUiLanguage`/`getParameterDefaults`/`getPadInfo`, every boot-time call to a missing name trips `jassertfalse` in Debug (Q6). Register none (recommended) or all four.
5. **WebView2 silently falls back to IE** without `withBackend(webview2)`: "page not found" on Windows only, invisible to every Mac gate (MEMORY critical_webview2_runtime_gotchas_windows). The template already handles it (`v1-PluginEditor.cpp:315-336`). Keep the `areOptionsSupported` probe.
6. **Stale custom children.** `replaceState` puts `Pads`/`Samples`/`UI` into the live tree. A later `copyState()` then carries the old ones plus fresh ones, and the next restore reads the stale first copy. Strip all copies before `replaceState` and rebuild from the processor model in `getStateInformation`. Test with two reopens (MEMORY critical_preset_manager_stale_customstate_child).
7. **Non-ASCII literals mangled.** `−∞`, `·` and `−` must be built via `CharPointer_UTF8` or `<<` (MEMORY critical_juce_string_char_ctor_is_ascii_only). Harness P0 should compare the group name and the "−∞" text byte-for-byte.
8. **Stepped-range snap.** `master_level` and `padN_level` defaults are not bit-exact 0 dB (MEMORY pattern_stepped_range_snap_makes_zero_default_inexact). Round-trip assertions compare the post-save `get()` to the pre-save `get()`, and test values must be on-grid.
9. **XML fallback loses types.** Only the legacy `getXmlFromBinary` path rebuilds props as strings (MEMORY critical_valuetree_xml_roundtrip_loses_type). Gate fallback properties on `isVoid()`, never `isInt()`/`isBool()`.
10. **Comment token breaks the build script.** `juce_add_plugin(` inside a CMake comment breaks `resolve-target.sh` (MEMORY pattern_resolve_target_matches_juce_add_plugin_in_comment).
11. **Console harness pulls in the editor.** It fails to link if `createEditor()` or `#include "PluginEditor.h"` is unguarded (MEMORY pattern_render_harness_breaks_on_webview_editor).
12. **Silent shell must clear its output.** `processBlock` must `buffer.clear()` and touch no uninitialised data. pluginval L10 fuzz/automation flags NaN in buffers (MEMORY pattern_ci_pluginval10_catches_latent_nan). `ScopedNoDenormals`, and `isfinite` on every cached read once DSP lands (spec "Sanitize").
13. **Long foreground commands get killed.** The 600 s watchdog kills executors on a foreground build, pluginval or cold auval. Background all of them and log to the scratchpad.
14. **Logic caches AU I/O per version.** Set the stereo-out bus correctly at Stage 1. Changing it later requires a version bump, not just a cache clear (MEMORY critical_logic_caches_au_io_config_per_version).

## Recommendations for the planner
1. **CMake.**
   - Copy O-simpleSampler's structure. Use `PLUGIN_CODE OsDm`, `VERSION "${OSIMPLEDRUMMACHINE_VERSION}"` (suggest `0.1.0`), `EDITOR_WANTS_KEYBOARD_FOCUS FALSE`, and `include(${CMAKE_SOURCE_DIR}/modules/cmake/OuariconModules.cmake)` at the top.
   - Put `ouaricon_add_module(... webview-drop-streaming)` before `_UIResources`.
   - `_Samples` comes after `juce_generate_juce_header`, with one placeholder file.
   - Add `option(OUARICON_BUILD_TESTS …)` with a `state-check` console target (and optionally `ouaricon_add_param_dump`). `OUARICON_BUILD_TESTS` is already `ON` in `build/CMakeCache.txt:637`.
2. **Source layout.**
   - `ParamIDs.h`: suffix tables, `all[193]`, `padParamId()`, and `static_assert`s.
   - `StateCodec.{h,cpp}`: free functions `juce::MemoryBlock encodeState (const ValueTree&)` and `ValueTree decodeState (const void*, size_t, uint32& versionOut)`. These are testable without a processor. Format: 4 raw bytes `'O','S','D','M'`, then `writeInt (version)` (little-endian), then `tree.writeToStream`.
     - Decode returns invalid on size < 8 or a magic mismatch. Callers then try `getXmlFromBinary`.
     - Version > 1 parses the known children best-effort.
     - Root type must equal `apvts.state.getType()`, otherwise ignore the blob.
3. **Processor.**
   - Build the layout from a 12-row def table, looping pads 1..16, with choke default `(pad == 7 || pad == 9 || pad == 11) ? 1 : 0`.
   - Cache `getRawParameterValue` into `[16][12]` + master, with jasserts.
   - Stage-1 model: `PadSlot[16] {source, name, origPath}` (defaults `factory:v1/<kit name>` per spec "Choke Defaults by Pad"), an empty `Samples`, `selectedPad`, and the `uiLanguage` atomic.
   - Follow ARCHITECTURE §8's restore order; steps 3–4 are no-ops until 2.x.
4. **Editor.**
   - Strip the template's relays, attachments, `dropSessions`, natives and timer, keeping their member slots commented as `// Stage 3.1` in the same order.
   - Keep `getResource()` (all 9 branches), the WebView2 options and the fallback link, and `setSize(1060,640)` / `setResizable(false,false)`.
   - Register no native functions.
   - Copy `v1-ui.html` → `index.html` and `v1-i18n.js` → `js/i18n.js` verbatim, plus the JUCE `js/juce/*.js`.
5. **Gate script.** Write a single `battery.sh`, modelled on O-ParametricEQ, under `stages/1-foundation/`:
   - `cmake -S . -B build` (first time), then `build-and-install.sh O-simpleDrumMachine`, then `ninja -C build O-simpleDrumMachine_Standalone O-simpleDrumMachine-state-check`.
   - Then the state-check, pluginval VST3 and AU (`--strictness-level 10 --timeout-ms 600000`), `auval -v aumu OsDm OuDv`, `node scripts/check-i18n.js`, `i18n-fr-lint` and `i18n-zh-lint`.
   - Run it with `run_in_background`; its timestamps are the recorded wall time.
6. **State-check probes** (O-simpleWavetable P-numbering):
   - **P0 contract:** 193 params in spec order, exact IDs and names, 16 groups with the UTF-8 name, master ungrouped, defaults (cutoff 1000, decay 5000 → text "Full", choke 7/9/11 = 1, Level −60 → "−∞", pan 0 → "C").
   - **P1:** all 193 at on-grid non-defaults survive a fresh instance.
   - **P2:** `UI` types are int `selectedPad` and string `uiLanguage`, plus the codec-level type probe (see Open item 1).
   - **P3:** two-reopen gives exactly one of each child, and the live tree holds no custom children.
   - **P4:** hostile blobs (empty, garbage, `OSDM` + truncated, wrong root, version 2 with known children, legacy `copyXmlToBinary`) do not crash.
   - **P5:** shell identity: `acceptsMidi`, 0 in / 2 out, latency 0, tail 5.0, mono/5.1 out rejected.
   - **P6:** silent render with MIDI is all zeros and finite.
7. **Commit discipline.** Path-scope to `plugins/O-simpleDrumMachine` (+ `PLUGINS.md` if the row changes). Never stage `modules/registry.yaml`. The `Source/ui/public/modules/*` copies are gitignored, so do not force-add them.

## Open items
1. **The `UI` child schema conflicts across the docs.**
   - ARCHITECTURE §8 and CONTEXT name the properties `selectedPad`, `tipsEnabled` and `language`.
   - The locked spec ("Non-Parameter State") and `v1-integration-checklist.md:90` name the property `uiLanguage` and put hover-help in the page's `localStorage` (`osdm.tipsEnabled`). The page confirms this at `v1-ui.html:2609`.
   - The spec also calls the pool child "Pool", while CONTEXT and ARCHITECTURE call it `Samples`.
   - **Recommendation:**
     - Children: `Pads`, `Samples`, `UI`.
     - `UI` properties: `selectedPad` (int) and `uiLanguage` (string, which matches the spec and the editor template's `audioProcessor.uiLanguage`).
     - Do **not** persist `tipsEnabled`: the page never reads it from plugin state.
     - Satisfy CONTEXT's "bool type preserved" via a `StateCodec` round-trip probe over a tree carrying int, bool, string, double and MemoryBlock properties. Plugin-level bool coverage arrives with `Sample.truncated` in 2.3.
   - [ASSUMED: needs a user nod, because it deviates from CONTEXT's literal "bool tipsEnabled".]
2. **pluginval timeout.** CONTEXT asks to pick it from a measured first run. The analog says about 20 s. Keep 600000 ms (repo standard; it is a per-test ceiling) and record the measured wall time in the gate report.
3. **Version string.** `0.1.0` is a suggestion [ASSUMED]. The ROADMAP does not specify one.

## Environment
JUCE 8.0.15 at `/Users/taylorbrook/JUCE` ✓, cmake 4.2.1 ✓, ninja 1.13.2 ✓, node v24.19.0 ✓, pluginval 1.0.4 (`/Applications/pluginval.app`) ✓, auval ✓. `build/` exists (49 plugins configured): reconfigure in place, not with `--reconfigure`. No external packages, so no legitimacy audit applies.

## Security (ASVS V5, input validation)
The state blob is untrusted: hosts, presets and shared sessions all feed it. Required controls:
- Bounds-check before reading (size ≥ 8, magic, version).
- Root-type check.
- Clamp `selectedPad` to 0..15 and allow-list `uiLanguage` (unknown → en).
- Treat `origPath` as metadata only. It is never opened in Stage 1.

The P4 hostile-blob probe is the gate. No other ASVS category applies to a local shell.

## Sources
Repo files and line ranges cited inline (all read this session); local JUCE 8.0.15 source; MEMORY files under `~/.claude/projects/-Users-taylorbrook-Dev-VST-development/memory/` (named inline). Probes run this session: the AU code census (CMake + `auval -a`), and a scratch-tree run of `check-i18n` / `i18n-fr-lint` / `i18n-zh-lint` on the unmodified v1 bundle (all pass), with the baseline lints on `main` both exiting 2. No web or Context7 lookups were needed: the local framework source is authoritative for the pinned version.
