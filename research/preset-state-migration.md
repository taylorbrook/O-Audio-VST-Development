---
title: "Preset, state and migration reference"
created: 2026-11-21
last_verified: 2026-11-21
juce_version: "8.0.15"
summary: "Preset files store normalised 0..1 parameter values and DAW sessions store denormalised ones, so a parameter-range change migrates preset files and never rescales a session; this reference ties each preset-manager hook, ValueTree or APVTS value trap and apply-order rule to the module or plugin code that ships it."
domain: architecture
type: reference
keywords:
  - presets
  - preset-manager
  - plugin-state
  - migration
  - valuetree
  - apvts
  - normalisable-range
  - factory-presets
stages: [1, 3, 4]
agents: [dsp, ui, research]
status: current
plugins: [O-Bells, O-Bowed, O-Contrabass, O-Lyrica, O-SpectralShaper, O-Wind, O-Strata, O-Tapestop, O-ReverseDelay, O-DigiDelay, O-ParametricEQ, O-AnalogEQ, O-Polystutter, O-Formant, O-MultiBandCompressor, O-simpleAmbisonics, O-simplePhysicalModelSynth]
---

# Preset, state and migration reference

This reference tells you where each preset and plugin-state rule lives in the shared preset-manager module or in a plugin, so a change to a parameter range, a factory table or the session format starts from the code that ships it.

- A preset file holds each parameter's normalised 0..1 value and a DAW session holds the denormalised value, so a range change migrates preset files and leaves sessions alone. See [Normalised presets, denormalised sessions](#normalised-presets-denormalised-sessions).
- Migrate old preset values in the module's migration hook, with one version gate for each parameter whose range moved. See [Migration and per-parameter version gates](#migration-and-per-parameter-version-gates).
- Write factory tables in engineering units and convert each value through its own parameter's range before the module stores it. See [Factory presets and skew](#factory-presets-and-skew).
- A plain property on the state tree comes back from XML as a string; test it with `isVoid()`, never with `isBool()` or `isInt()`. See [ValueTree XML type loss](#valuetree-xml-type-loss).
- After `setStateFromXml`, a consumer with custom-state callbacks removes the `<CustomState>` child from the live tree, or the second reopen restores stale custom state. See [The stale CustomState child](#the-stale-customstate-child).
- `savePresetToFile` writes wherever it is pointed; a Save As dialog needs its own location-aware factory guard. See [Factory guard](#factory-guard).
- Keep `/`, `\` and `:` out of preset names: the module turns each into `_` in the file stem that the preset bar shows. See [Preset names](#preset-names).

## Sources

| Path | Role |
|---|---|
| `modules/persistence/preset-manager/README.md` | module |
| `modules/persistence/preset-manager/module.yaml` | module (version source) |
| `modules/persistence/preset-manager/cpp/OuariconPresetManager.h` | module |
| `modules/persistence/preset-manager/js/preset-manager.js` | module |
| `modules/cmake/OuariconModules.cmake` | cmake (ouaricon_add_module include path) |
| `plugins/O-Lyrica/Source/PluginProcessor.cpp` | shipped code (stale-child strip) |
| `plugins/O-Lyrica/tests/state-roundtrip/two_reopen.py` | enforcing file (two-reopen state gate) |
| `plugins/O-Bowed/Source/PluginProcessor.cpp` | shipped code (stale-child strip) |
| `plugins/O-Bells/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Bells/Source/OuariconPresetManager.h` | shipped code (local copy) |
| `plugins/O-Bells/tests/render-harness/report.py` | enforcing file (factory sentinel removal) |
| `plugins/O-Contrabass/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-SpectralShaper/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Wind/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Strata/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Tapestop/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-ReverseDelay/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-DigiDelay/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-Polystutter/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-simpleAmbisonics/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-simplePhysicalModelSynth/Source/PluginProcessor.cpp` | shipped code |
| `plugins/O-AnalogEQ/Source/PresetSaveGuard.h` | shipped code |
| `plugins/O-ParametricEQ/Source/ui/public/index.html` | shipped code |
| `plugins/O-ParametricEQ/Source/FactoryPresets.h` | shipped code |
| `plugins/O-Formant/Source/OuariconPresetManager.h` | shipped code (local copy) |
| `plugins/O-MultiBandCompressor/Source/ui/public/js/app.js` | shipped code |
| `research/agpl-licensing-dependencies.md` | research doc (lic-juce-security-releases) |
| `modules/juce_data_structures/values/juce_ValueTree.h` | JUCE 8.0.15 source |
| `modules/juce_data_structures/values/juce_ValueTree.cpp` | JUCE 8.0.15 source |
| `modules/juce_core/containers/juce_NamedValueSet.cpp` | JUCE 8.0.15 source |
| `modules/juce_core/xml/juce_XmlDocument.h` | JUCE 8.0.15 source |
| `modules/juce_audio_processors/utilities/juce_AudioProcessorValueTreeState.h` | JUCE 8.0.15 source |
| `modules/juce_audio_processors/utilities/juce_AudioProcessorValueTreeState.cpp` | JUCE 8.0.15 source |
| `modules/juce_core/maths/juce_NormalisableRange.h` | JUCE 8.0.15 source |
| `modules/juce_audio_processors_headless/utilities/juce_RangedAudioParameter.cpp` | JUCE 8.0.15 source |
| `modules/juce_audio_processors_headless/utilities/juce_AudioParameterChoice.cpp` | JUCE 8.0.15 source |
| `modules/juce_core/text/juce_CharPointer_UTF8.h` | JUCE 8.0.15 source |
| `modules/juce_core/files/juce_File.cpp` | JUCE 8.0.15 source |
| (memory: `project_preset_manager_v102_rollout`) | memory slug |
| (memory: `critical_preset_manager_stale_customstate_child`) | memory slug |
| (memory: `pattern_preset_migration_per_param_version_gate`) | memory slug |
| (memory: `critical_apvts_denormalised_vs_preset_normalised`) | memory slug |
| (memory: `critical_valuetree_xml_roundtrip_loses_type`) | memory slug |
| (memory: `pattern_factory_preset_normalized_ignores_skew`) | memory slug |
| (memory: `pattern_stepped_range_snap_makes_zero_default_inexact`) | memory slug |
| (memory: `critical_juce_getlargeintvalue_clamps_unsigned_64`) | memory slug |
| (memory: `pattern_preset_apply_needs_reset_to_defaults`) | memory slug |
| (memory: `pattern_preset_load_passes_through_defaults_page_hooks`) | memory slug |
| (memory: `pattern_webview_one_shot_state_push_stale_on_preset_load`) | memory slug |
| (memory: `pattern_asyncupdater_guard_flag_needs_cancel`) | memory slug |
| (memory: `pattern_savepresettofile_has_no_factory_guard`) | memory slug |
| (memory: `pattern_preset_name_slash_becomes_underscore`) | memory slug |
| (memory: `critical_preset_name_slash_path_separator`) | memory slug |
| (memory: `pattern_factory_bank_sentinel_makes_preset_gates_read_stale_bank`) | memory slug |
| (memory: `pattern_grouping_preset_dropdown_breaks_prev_next`) | memory slug |
| (memory: `pattern_fork_review_drift_label_can_hide_local_fix`) | memory slug |

All repo paths read at `f72c54ab11ad`.

## Preset-manager module hooks

The module is one header, `modules/persistence/preset-manager/cpp/OuariconPresetManager.h`, plus the WebView side in `modules/persistence/preset-manager/js/preset-manager.js`. A plugin gets the header either through `ouaricon_add_module(<target> preset-manager)`, which adds the module's `cpp/` folder to the include path (`modules/cmake/OuariconModules.cmake` (grep `target_include_directories(${TARGET_NAME} PRIVATE "${MODULE_DIR}/cpp")`)), or by naming that folder in its own CMake. Both forms compile the one canonical header; a plugin with a local copy of the header does not get module fixes (see [As Built](#as-built)). The version lives in `modules/persistence/preset-manager/module.yaml` (grep `version: 1.1.1`); the registry's `used_by` list is not a consumer count (memory: `project_preset_manager_v102_rollout`).

Files sit under `~/Library/<plugin>/Presets/Factory/` and `.../User/` (`OuariconPresetManager.h` (grep `.getChildFile("Presets");`)). A preset file is JSON with four keys: `parameters` (every ranged parameter's `getValue()`), `customState` (whatever the custom-save callback returns), `version` (`JucePlugin_VersionString` at save time) and `plugin`; a factory file adds `factory: true`.

`applyPresetJson` runs one fixed pipeline for every load, file import, A/B recall and factory recall:

1. The migration hook, if set, gets the file's `parameters` object and its saved `version` string, before anything is applied. Values are still the raw fractions from the file.
2. The reset pass sets every parameter that is not excluded back to its default, meta parameters first.
3. The value pass applies each key in the file, meta parameters first, so a macro's listener cannot overwrite values the file states.
4. The custom-load callback fires on every apply, with an empty `juce::var` when the file has no `customState` (since 1.0.7), so a callback can clear state that the previous preset left live.

| Hook | Since | What it changes | Where it lives |
|---|---|---|---|
| `setCustomStateCallbacks` | 1.0.0 | adds `customState` to preset JSON and a `<CustomState>` child to session XML | `OuariconPresetManager.h` (grep `void setCustomStateCallbacks(CustomSaveCallback saveCallback,`) |
| `setMigrationCallback` | 1.0.6 | step 1 above; never called when unset | `OuariconPresetManager.h` (grep `void setMigrationCallback(MigrationCallback migrationCallback)`) |
| `capturePresetData` / `applyPresetData` | 1.0.8 | in-memory snapshot through the same pipeline; the current preset name is left alone | `OuariconPresetManager.h` (grep `bool applyPresetData(const juce::var& presetData) { return applyPresetJson(presetData); }`) |
| `setExcludedParameters` | 1.1.0 | an excluded ID is never saved, reset or applied, so it keeps its live value across loads | `OuariconPresetManager.h` (grep `void setExcludedParameters(const juce::StringArray& parameterIDs)`) |
| `setValidatedApply` | 1.1.1 | each set in steps 2 and 3 gets its own begin and end gesture, values clamp to 0..1, a value that is not a number or bool counts as absent | `OuariconPresetManager.h` (grep `void setValidatedApply(bool shouldValidate)`) |

### setValidatedApply and the drift that hid it

Validated apply first shipped only in O-DigiDelay's own copy of the header. A module convergence review labelled that copy as drift and listed a different local change as its only caveat, so a plain convergence would have deleted the fix. A full diff found it, and module 1.1.1 took it upstream as an opt-in that is off by default, which keeps the call sequence of every other consumer unchanged (`modules/persistence/preset-manager/module.yaml` (grep `upstreams its v1.8.0 IN-07 apply`); memory: `pattern_fork_review_drift_label_can_hide_local_fix`). Before converging any local copy, diff it against the module and account for each hunk that changes behaviour. Because the reset pass and the value pass both set each parameter, a gate on this path checks that gestures balance, not how many there are. O-DigiDelay turns it on beside an excluded bypass (`plugins/O-DigiDelay/Source/PluginProcessor.cpp` (grep `presetManager.setValidatedApply(true);`)).

### Factory guard

`savePreset(name)` and `deletePreset(name)` refuse a name that `isFactoryPreset` finds in the factory folder (`OuariconPresetManager.h` (grep `// Don't allow overwriting factory presets`)). `savePresetToFile(file)` has no such check (grep `inline bool OuariconPresetManager::savePresetToFile(const juce::File& file)`), so swapping one for the other to honour a Save As folder removes the protection. Two failures follow: a user file named like a factory preset is saved but never loads, because `loadPreset` searches the factory folder first; and a dialog pointed into the factory folder overwrites a factory file that the version sentinel will not restore until the next version bump (memory: `pattern_savepresettofile_has_no_factory_guard`). A name-only guard is wrong too, since a copy exported to another folder shadows nothing. The guard that ships refuses anything under the factory folder, and a factory name in the user folder, after the `.json` fix-up (`plugins/O-AnalogEQ/Source/PresetSaveGuard.h` (grep `if (target.isAChildOf (pm.getFactoryPresetsDirectory()))`)).

## Migration and per-parameter version gates

Range changes, choice lists that gain an entry and moved skew centres all change what a stored fraction means; see [Normalised presets, denormalised sessions](#normalised-presets-denormalised-sessions) for why only preset files need work. A preset still loads after such a change, it just recalls the wrong value, so nothing fails loudly.

**The hook.** The module's migration hook is the sanctioned place, because it runs on every path that applies a preset (named load, file import, A/B recall) before the reset pass. O-Tapestop's MODE choice gained a third entry at 1.1.0, so a stored fraction that meant the second of two choices would now decode as the third of three; its hook re-decodes the old fraction against two choices and re-encodes it against three, only for files whose version is below 1.1.0 (`plugins/O-Tapestop/Source/PluginProcessor.cpp` (grep `params.setProperty("MODE", std::round(juce::jlimit(0.0, 1.0, nOld)) * 0.5);`); memory: `project_preset_manager_v102_rollout`). At the pin nine plugins set the hook: O-Bitrot, O-Bowed, O-Contrabass, O-Lyrica, O-Octagon, O-Prism, O-Tapestop, O-Wind and O-simplePhysicalModelSynth (`git grep -l -F 'setMigrationCallback' f72c54ab11ad -- 'plugins/*/Source/*.cpp'`). The hook rewrites values in memory only; the file on disk keeps its old version, so the hook runs again on every load of it.

**One gate per parameter.** A migration arm's version gate belongs to the release in which that parameter moved, not to the first migration the plugin wrote (memory: `pattern_preset_migration_per_param_version_gate`). O-ReverseDelay widened `delayTime` at 1.0.1 and `grainSize` at 1.5.0; reusing the first arm's gate for the second would have migrated only 1.0.0 files and left every file from 1.1 to 1.4 on the old curve. Its migration packs the version string into a comparable integer and gates each arm on its own release (`plugins/O-ReverseDelay/Source/PluginProcessor.cpp` (grep `if (fileVersion < packVersion("1.5.0"))`)). A file without a `version` key is treated as the first release.

**Rebuild the old range, do not scale.** A move of the maximum alone already changes a skewed mapping: in JUCE 8.0.15 `setSkewForCentre` computes the skew from the centre's position relative to the start and the end, so a new end gives a new exponent (`modules/juce_core/maths/juce_NormalisableRange.h`). Reconstruct the old `NormalisableRange` exactly (start, old end, old interval, old skew centre), convert the stored fraction to engineering units with it, and convert those units back to 0..1 with the parameter's current range. O-ReverseDelay's `grainSize` moved both its maximum and its centre, and keeps the old centre as its own constant (`plugins/O-ReverseDelay/Source/PluginProcessor.cpp` (grep `legacyGrainRange.setSkewForCentre(kLegacyGrainSizeSkewCentreMs);`)).

**Rewriting files on disk.** O-ReverseDelay predates the hook and rewrites user preset files once, guarded by a `.user-migration-version` sentinel beside the factory one, then stamps each changed file with the current version (`plugins/O-ReverseDelay/Source/PluginProcessor.cpp` (grep `getChildFile(".user-migration-version")`)). The per-file version gate is what makes the pass safe to repeat if it is interrupted; the sentinel alone only saves the work of reading every file at every processor construction.

**Range widening checklist.**

- Migrate user presets (hook or one-time rewrite) and leave session state alone; host automation lanes hold normalised values that no plugin hook can reach.
- Factory presets written in engineering units need no migration, but the plugin version must change, or the factory sentinel keeps the old files (see [Factory bank sentinel](#factory-bank-sentinel)).
- Test the transform function, not a pass over the real library: a harness that writes into `~/Library/<plugin>/Presets/User` damages the user's presets and spends the one-shot sentinel. Assert both that the migrated value is exact and that the unmigrated value is materially wrong, and leave the range minimum out of the second check, because a fraction of 0 maps to the start under any skew.

## Value representation

### Normalised presets, denormalised sessions

The two persistence formats store different numbers, so a range change affects them in opposite ways (memory: `critical_apvts_denormalised_vs_preset_normalised`).

- Preset JSON is normalised. `createPresetJson` writes each ranged parameter's `getValue()` (`OuariconPresetManager.h` (grep `paramWithID->getValue());`)), and the value pass hands the number straight back to `setValueNotifyingHost`. The same fraction read under a new range recalls a different value.
- Session state is denormalised. The module's `getStateAsXml` starts from the APVTS `copyState()`. In JUCE 8.0.15 the APVTS parameter adapter's `flushToTree` writes the unnormalised value into the tree, and `setNewState` restores it through `setDenormalisedValue`, which normalises against the range the plugin has now (`modules/juce_audio_processors/utilities/juce_AudioProcessorValueTreeState.cpp`). A session saved at 1400 ms reopens at 1400 ms after the range grows, so rescaling session values corrupts them.

### Factory presets and skew

`initializeFactoryPresets` copies each def's numbers into the JSON as they are (`OuariconPresetManager.h` (grep `paramsObj->setProperty(paramId, value);`)), and the value pass applies them as 0..1 fractions, so a factory table holds normalised values whether or not its author meant it to (memory: `pattern_factory_preset_normalized_ignores_skew`). Three ways to get it wrong:

- **Linear fractions on a skewed range.** `(target − start) / (end − start)` equals the normalised value only when the skew is 1. In JUCE 8.0.15 `convertFrom0to1` raises the proportion to the power 1/skew first (`modules/juce_core/maths/juce_NormalisableRange.h`), so on a skewed time or frequency range a hand-written fraction recalls a value that can be an order of magnitude off, while the unskewed columns of the same table look right.
- **Raw engineering units.** A table of milliseconds or hertz handed straight to the module clamps every value above 1 to the maximum and every negative value to the minimum. User presets hide this, because they are saved from `getValue()` and are normalised already. O-Bells shipped that once and its local copy now converts at write time (`plugins/O-Bells/Source/OuariconPresetManager.h` (grep `stored = rp->getNormalisableRange().convertTo0to1(value);`)).
- **Choice indices over N.** In JUCE 8.0.15 a choice parameter's range runs from 0 to N − 1 with an interval of 1 and rounds to the nearest index (`modules/juce_audio_processors_headless/utilities/juce_AudioParameterChoice.cpp`). Author index k as k / (N − 1); k / N lands on the wrong choice for every index past the midpoint, and the dropdown agrees with the DSP, so it looks consistent.

The fix is one convention: author the table in engineering units (and choice indices as indices) and convert each value once through its own parameter, either before `initializeFactoryPresets` or inside it, never in both places. O-SpectralShaper converts the whole table before handing it over (`plugins/O-SpectralShaper/Source/PluginProcessor.cpp` (grep `value = p->convertTo0to1(value);`)). A gate loads each factory preset and compares the recalled engineering value, or `getIndex()` for a choice, with the authored one.

### ValueTree XML type loss

In JUCE 8.0.15 `ValueTree::createXml` writes each property as an XML attribute, and `ValueTree::fromXml` rebuilds them through `NamedValueSet::setFromXmlAttributes`, which makes every value a `var` holding the attribute string (`modules/juce_core/containers/juce_NamedValueSet.cpp`; `modules/juce_data_structures/values/juce_ValueTree.h`). A bool or int property written by `getStateInformation` returns as a string, so an `isBool()` or `isInt()` test fails on every saved session and the value silently stays at its default (memory: `critical_valuetree_xml_roundtrip_loses_type`).

- APVTS parameters are not affected: the restore reads them through the `var` float conversion, which parses the string.
- Hand-added properties are: a UI preference, a mode flag, a language code, anything set with `state.setProperty` that is not a parameter. The save leg and the XML on disk look correct; only the restore is wrong.
- Test presence with `isVoid()` and let the `var` bool or int conversion read the string. O-Tapestop does this for its hover-help flag (`plugins/O-Tapestop/Source/PluginProcessor.cpp` (grep `if (! tips.isVoid())`)). The other shipped form writes the flag as a root XML attribute and reads it with `getBoolAttribute`, which sidesteps the tree (`plugins/O-Contrabass/Source/PluginProcessor.cpp` (grep `tooltipsEnabled.store(xml->getBoolAttribute("tooltipsEnabled"),`)).
- Read such a property after `setStateFromXml`, never before: the restore replaces the whole tree, so a read before it sees the tree being discarded.
- Preset JSON is a different format and keeps number and bool types, which is why validated apply can accept a JSON bool.

A build, `auval` and pluginval pass either way. The gate builds two processors, saves state from one, restores it into the other and asserts the property both ways, plus the case of an older session without the property, which must leave the default standing.

### Stepped-range zero snap

In JUCE 8.0.15 a ranged parameter's `convertFrom0to1` passes the converted value through `snapToLegalValue` (`modules/juce_audio_processors_headless/utilities/juce_RangedAudioParameter.cpp`), and the snap computes `start + interval * floor((v - start) / interval + 0.5)` in the range's float type (`modules/juce_core/maths/juce_NormalisableRange.h`). For a range of −180 to 180 with an interval of 0.01, a default of 0 becomes about −4e-06, because 0.01 times 18000 is not exact in float; the APVTS seeds its own default through the same path, so the parameter never reads exactly 0 (memory: `pattern_stepped_range_snap_makes_zero_default_inexact`). Only the two endpoints survive exactly, since the final clamp returns `start` or `end` themselves.

- Where an exact value matters (an angle where 0 means front, an offset, a null test), declare the range with interval 0 and leave the step to the editor. O-simpleAmbisonics does this for its angle ranges (`plugins/O-simpleAmbisonics/Source/PluginProcessor.cpp` (grep `CONTINUOUS (interval 0)`)).
- A stepped interval is fine where the DSP ignores the last bit (a dB trim, a percentage).
- A gate comparing `get()` with a literal uses an explicit absolute tolerance, or it fails on the snap rather than on the plugin.

### 64-bit integers in state

`String::getLargeIntValue` returns a signed 64-bit value, so an unsigned seed above 2^63 does not round-trip through it (memory: `critical_juce_getlargeintvalue_clamps_unsigned_64`). In JUCE 8.0.15 the UTF-8 string parses with the C library's `atoll` (`_atoi64` on Windows) (`modules/juce_core/text/juce_CharPointer_UTF8.h`); the C standard leaves an out-of-range result undefined, and on macOS it came back as the largest signed value for half of all seeds, which only a state round trip of the installed plugin showed.

- Write the value as a signed decimal and cast back on restore. O-Polystutter writes `juce::String(static_cast<juce::int64>(...))` and reads it into its unsigned atomic with a cast (`plugins/O-Polystutter/Source/PluginProcessor.cpp` (grep `rngSeed.store(static_cast<juce::uint64>(seed.toString().getLargeIntValue()), std::memory_order_relaxed);`)).
- Gate a new persisted 64-bit value with a round trip of the real binary, using values above 2^63; a DSP harness that never touches state cannot see it.

## Apply ordering

### Reset to defaults first

Since module 1.0.3 the reset pass sets every parameter that is not excluded back to its default before the value pass applies the file (`OuariconPresetManager.h` (grep `setParam(*rangedParam, rangedParam->getDefaultValue());`); memory: `pattern_preset_apply_needs_reset_to_defaults`). Without it, a preset that omits keys (a hand-written factory def, a file saved by an older version with fewer parameters) keeps whatever the previous preset or session left live, and sounds unlike its authoring. Two consequences follow:

- Defaults plus a partial set of overrides is exactly what a preset load produces, so a harness can audition a preset as overrides on a fresh processor and get the same result as the real load.
- An excluded parameter (an output trim, a bypass, a sample selector) is the only way to keep a live value across loads; anything else is reset.

### A load passes every relay through its default

Because of the reset pass, each parameter that a preset keeps away from its default changes twice per load: to the default, then to the preset value. The WebView relays and any page code listening to them see both changes (memory: `pattern_preset_load_passes_through_defaults_page_hooks`). A page reaction with a side effect (ending a listen mode, dropping a solo, closing a panel) therefore fires on a preset that keeps the band enabled. O-ParametricEQ waits and re-reads before acting on a disable (`plugins/O-ParametricEQ/Source/ui/public/index.html` (grep `if (!st.getValue()) setTimeout(() => { if (!st.getValue()) endListenOn(b); }, LISTEN_DISABLE_SETTLE_MS);`)), with the settle time set to 80 ms (grep `const LISTEN_DISABLE_SETTLE_MS = 80;`). The host sees the pair too, which is why validated apply wraps each of the two sets in its own gesture.

### The WebView one-shot push goes stale

The module has no path from the custom-load callback to the editor. State that lives outside the APVTS (curves, envelopes, tuning tables) and is pushed to the page once when the editor opens is not refreshed by a preset load, so the DSP changes while the page keeps drawing the old state, and users report the preset as missing that state (memory: `pattern_webview_one_shot_state_push_stale_on_preset_load`). O-SpectralShaper bumps an atomic revision counter only inside its custom-load callback (`plugins/O-SpectralShaper/Source/PluginProcessor.cpp` (grep `curvesRevision.fetch_add(1, std::memory_order_release);`)), and the editor's timer re-sends the curves when the revision moves. Bumping it in the plain setters as well would echo the page's own drags back to it on every timer tick. The same counter covers named loads, prev and next, file imports and a session restore with the editor open.

### An AsyncUpdater guard needs a cancel

A flag raised around `setStateFromXml` to ignore parameter callbacks protects only the synchronous restore. An async update queued before the restore runs after `setStateInformation` returns, when the flag is already down, and applies stale deferred targets over the restored values (memory: `pattern_asyncupdater_guard_flag_needs_cancel`). Cancel pending updates inside the restore while the flag is still up, as O-simplePhysicalModelSynth does after raising its flag (`plugins/O-simplePhysicalModelSynth/Source/PluginProcessor.cpp` (grep `restoringState = true;`)). Build, `auval` and render harnesses do not exercise this message-loop race; code reading finds it.

## The stale CustomState child

The module's session format is the APVTS tree as XML, plus a `currentPreset` attribute and, when custom-state callbacks are set and the save callback returns something, one `<CustomState>` child holding the JSON. The restore path keeps that child by mistake (memory: `critical_preset_manager_stale_customstate_child`):

1. `setStateFromXml` passes the whole session element to `replaceState` (`OuariconPresetManager.h` (grep `parameters.replaceState(juce::ValueTree::fromXml(*xml));`)). In JUCE 8.0.15 `ValueTree::fromXml` appends every child element to the new tree (`modules/juce_data_structures/values/juce_ValueTree.cpp`), so the `<CustomState>` child now sits in the live APVTS state.
2. `getStateAsXml` starts from `copyState()`, which still holds that child, and adds a fresh one (`OuariconPresetManager.h` (grep `auto* customXml = xml->createNewChildElement("CustomState");`)). The saved session now carries two.
3. The next restore reads `getChildByName("CustomState")`, which returns the first, older child.

So any custom-state change made after one reopen (a tuning table, an image, a curve) is lost at the following reopen. A test with one reopen passes; the defect needs two reopens with a custom-state change saved between them. O-Lyrica's two-reopen probe drives the installed VST3 through that sequence (`plugins/O-Lyrica/tests/state-roundtrip/two_reopen.py`).

**Fix.** The consumer fix removes every `<CustomState>` child from the live tree right after `setStateFromXml` returns, in a loop because an affected session already carries more than one (`plugins/O-Bowed/Source/PluginProcessor.cpp` (grep `auto stale = parameters.state.getChildWithName ("CustomState");`)). The root fix belongs in the module's `setStateFromXml`, after which every canonical-header consumer gets it from the same build; local copies of the header need the edit by hand.

**Who is exposed.** A plugin is exposed only if its session path calls `getStateAsXml` and `setStateFromXml` and it sets custom-state callbacks. Check those calls before counting a consumer. Plugins that build their session tree themselves are not exposed even when they set custom-state callbacks for presets: O-Strata saves from `copyState()` and replaces its own child instead of appending one (`plugins/O-Strata/Source/PluginProcessor.cpp` (grep `state.removeChild (state.getChildWithName ("terrainImports"), nullptr);`)), and O-Tapestop keeps its envelope as one plain property on its own tree (`plugins/O-Tapestop/Source/PluginProcessor.cpp` (grep `state.setProperty("scratchEnvelopeJson", scratchEnvelope.toJson(), nullptr);`)). O-ReverseDelay goes through the module's session path but sets no callbacks, so no child is ever written (`plugins/O-ReverseDelay/Source/PluginProcessor.cpp` (grep `No setCustomStateCallbacks`)). The open consumers at the pin are listed in [As Built](#as-built).

## Preset names

The name in the preset bar is the file stem: `getPresetList` lists the `*.json` files of the two folders, non-recursively, and returns each name without its extension. There is no separate display name.

### The "/" sanitisation

`sanitizePresetName` turns `/`, `\` and `:` into `_` wherever the module makes a name into a file name: save, load, delete, the factory check and, since 1.0.4, factory initialisation (`OuariconPresetManager.h` (grep `return name.replaceCharacters("/\\:", "___");`)). The current preset name tracks the sanitised stem, so it matches the list and navigation works after a save. So a factory entry called "L/R Pair Match" is listed as "L_R Pair Match"; O-ParametricEQ renamed it (`plugins/O-ParametricEQ/Source/FactoryPresets.h` (grep `preset ("L-R Pair Match")`); memory: `pattern_preset_name_slash_becomes_underscore`). Name-fit gates that parse the source table never see the stem, so keep these three characters out of factory names.

Before sanitisation, `getChildFile` read a `/` as a folder separator: the write went to a file inside a folder that did not exist, failed without an error, and the preset never appeared (memory: `critical_preset_name_slash_path_separator`). That is still the behaviour of any local copy that builds paths from the raw name. O-Formant's copy uses JUCE's `createLegalFileName` instead, which in JUCE 8.0.15 removes the separators and other reserved characters but not dots, so a `..` name collapses to one harmless segment (`plugins/O-Formant/Source/OuariconPresetManager.h` (grep `return juce::File::createLegalFileName(name).trim();`); `modules/juce_core/files/juce_File.cpp`).

### Factory bank sentinel

`initializeFactoryPresets` returns at once while the `.factory-version` file in the factory folder matches `JucePlugin_VersionString` (`OuariconPresetManager.h` (grep `auto sentinel = factoryDir.getChildFile(".factory-version");`)). Two things follow (memory: `pattern_factory_bank_sentinel_makes_preset_gates_read_stale_bank`):

- An edit to a factory table reaches disk only after a version bump; until then the plugin, the Standalone and any gate keep reading the old files. A renamed preset also leaves its old file in the folder, so the bank lists both.
- A harness that builds the real processor reads the installed plugin's factory folder, shared with the DAW, so a second run under the same version reads the bank the first run wrote. O-Bells keeps its own sentinel name and version string (`plugins/O-Bells/Source/PluginProcessor.cpp` (grep `const juce::String factoryVersion = "4.8.0";`)), and its report script deletes the sentinel before every run (`plugins/O-Bells/tests/render-harness/report.py` (grep `FACTORY_SENTINEL = os.path.expanduser('~/Library/O-Bells/Presets/Factory/.factory_version')`)).

### Grouped dropdowns break prev and next

`getNextPreset` and `getPreviousPreset` step through `getPresetList`, a single list sorted without regard to case, in which factory and user presets interleave (`OuariconPresetManager.h` (grep `presets.sort(true);  // Case-insensitive sort`)), and the WebView module binds the ◀ and ▶ buttons to those native functions (`modules/persistence/preset-manager/js/preset-manager.js` (grep `this.prevButton.addEventListener('click', () => this.selectPrevious());`)). A flat dropdown shows the same order, so the buttons and the list agree by coincidence. Group the dropdown (by category, by factory and user) and ▶ jumps across groups (memory: `pattern_grouping_preset_dropdown_breaks_prev_next`). O-MultiBandCompressor flattens its groups into its own walk order and drives prev and next from it, without passing its buttons to the module (`plugins/O-MultiBandCompressor/Source/ui/public/js/app.js` (grep `presetWalkOrder = presetGroups.flatMap((group) => group.names);`)). Keep a category in the plugin's own table, looked up by name, rather than in the factory JSON, and read a name-keyed map with an own-property check, so a user preset called `constructor` stays in its group.

## JUCE 8.0.17 hardening

JUCE 8.0.17 limits nesting depth for ValueTrees read from a stream and hardens XmlDocument, and the suite's response to those releases is tracked in the licensing hub, not here: [lic-juce-security-releases](agpl-licensing-dependencies.md#lic-juce-security-releases).

## As Built

Verified 2026-11-21 at `f72c54ab11ad`.

The module is version 1.1.1 in `modules/persistence/preset-manager/module.yaml` (grep `version: 1.1.1`).

Consumers, counted with `git grep -l -F '<token>' f72c54ab11ad -- ':(glob)plugins/*/CMakeLists.txt'`: 9 CMakeLists name the include folder (token `modules/persistence/preset-manager/cpp`), 23 call the module function (token `preset-manager)`), and the two sets do not overlap, so 32 plugins compile the canonical header; 26 of those 32 also ship the WebView module (token `preset-manager.js`); the union token `preset-manager` hits 33, the 33rd (O-simpleAdditive) naming it only in comments. Five plugins carry their own copy of the class instead, so module fixes do not reach them: O-Bells, O-Formant, O-Prism and O-Strata in `Source/OuariconPresetManager.h`, and O-Polystutter in `Source/OPolystutterPresetManager.h` (`git grep -l -E '^class OuariconPresetManager$' f72c54ab11ad -- 'plugins/*/Source/*'`).

Stale `<CustomState>` child, derived from source at the pin: the plugins whose session path calls `setStateFromXml` and that set custom-state callbacks (the intersection of `git grep -l -E 'presetManager\.setStateFromXml ?\('` and `git grep -l -E 'presetManager\.setCustomStateCallbacks ?\('` over `'plugins/*/Source/*'` at `f72c54ab11ad`) are O-Bells, O-Bowed, O-Contrabass, O-Lyrica, O-SpectralShaper and O-Wind. Two of them strip the child after the restore, O-Bowed 1.10.3 and O-Lyrica 2.6.7 (`git grep -l -E 'getChildWithName ?\("CustomState"\)' f72c54ab11ad -- 'plugins/*/Source/*'` hits exactly their two `PluginProcessor.cpp` files); the other four are the open rows below. Validated apply is on in four plugins, O-DigiDelay, O-Granulator, O-GranulatorInstrument and O-ParametricEQ (`git grep -l -E 'setValidatedApply ?\(true\)' f72c54ab11ad -- 'plugins/*/Source/*.cpp'`).

| Subject | Status | Shipped | Divergence from this doc | Where it lives | Open items |
|---|---|---|---|---|---|
| `modules/persistence/preset-manager` | shipped | 1.1.1 | none: hooks, apply pipeline, sanitisation, sentinel and the save guard gap as described | `modules/persistence/preset-manager/cpp/OuariconPresetManager.h` (grep `void setValidatedApply(bool shouldValidate)`) | `setStateFromXml` still leaves the `<CustomState>` child in the live tree (root fix belongs here); `savePresetToFile` has no factory guard; the `module.yaml` config text names a preset folder under Application Support while the code uses `~/Library/<plugin>/Presets` |
| O-Bells (session custom state, local header copy) | shipped differently | 4.9.4 | local copy of the header with the same restore path; custom-state callbacks set and no strip after `setStateFromXml` | `plugins/O-Bells/Source/OuariconPresetManager.h` (grep `parameters.replaceState(juce::ValueTree::fromXml(*xml));`) | open stale-`<CustomState>` defect for `/improve`: tuning changes made after one reopen are lost at the next; the copy also builds factory, load and delete paths from the raw name |
| O-Contrabass (session custom state) | shipped differently | 1.12.3 | canonical header; tuning custom state set, restore through `setStateFromXml` with no strip | `plugins/O-Contrabass/Source/PluginProcessor.cpp` (grep `presetManager.setStateFromXml(xml.get());`) | open stale-`<CustomState>` defect for `/improve` |
| O-SpectralShaper (session custom state) | shipped differently | 1.10.3 | canonical header; curve custom state set, restore through `setStateFromXml` with no strip | `plugins/O-SpectralShaper/Source/PluginProcessor.cpp` (grep `presetManager.setStateFromXml(xml.get());`) | open stale-`<CustomState>` defect for `/improve`: curve edits made after one reopen are lost at the next |
| O-Wind (session custom state) | shipped differently | 1.22.2 | canonical header; tuning custom state set, restore through `setStateFromXml` with no strip | `plugins/O-Wind/Source/PluginProcessor.cpp` (grep `presetManager.setStateFromXml(xmlState.get());`) | open stale-`<CustomState>` defect for `/improve` |
