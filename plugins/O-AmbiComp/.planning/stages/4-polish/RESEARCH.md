# Stage 4: Polish - Research

**Date:** 2026-12-11
**Scope:** the five open questions in `CONTEXT.md`, plus what turned up while answering them.
**Method:** read of the O-AmbiComp 0.7.1 sources and harness, `modules/persistence/preset-manager` 1.1.1, O-Comp, the gate scripts under `scripts/`, the release workflow, the `/publish` and `/improve-review` definitions and JUCE 8.0.15's CMake. `check-i18n` was run. A web search located the listening material (section 6). No plugin code was written, nothing was built, no host was run.

Tags: **[src]** read in source this session, **[run]** tool run this session, **[web]** confirmed on the hosting page by the search agent, **[inferred]** reasoned, not run.

---

## Summary

| # | Question | Answer |
|---|----------|--------|
| 1 | Preset file location and format | There are no preset files in the repo. A preset-manager consumer passes a C++ table to `initializeFactoryPresets()`; the module writes `~/Library/O-AmbiComp/Presets/Factory/<name>.json` on the first construction of each plugin version. Values in the file are normalised 0–1 |
| 2 | Localised factory names | No plugin in the suite does it. The name is the file name, and `i18n.js` exempts `Default` for that reason. It can be done in the page alone (display-time mapping, file names stay English), but check-i18n [13] forces one literal `setLabel` line per preset. Section 2 |
| 3 | Preset gate in the harness | Both routes work, and the gate wants both. G-ROT and G-CEIL are engine-tier gates fed by a `ParamSet` in plain units, so the factory table should be a header in plain units that the processor and the harness both include. A processor-tier row then loads the written files and compares. That row needs a home redirect the harness does not have yet |
| 4 | Review split | For the plan. Section 5 gives the inputs: 22 authored source files plus 5 in `ambi-core` and the harness, the suite's review format, and the fact that `/improve-review` refuses a plugin that is still in development |
| 5 | Ping build beside the release build | Yes, with a second plugin code. A different bundle name alone is not enough: both builds would share the AU triple and the VST3 class ID. Section 4 has the recipe (separate single-plugin build tree) |
| 6 | CC BY recordings | First, third and fourth order are covered (Karinding FOA, IEM / sonible Zylia scenes, EigenScape). No real recording above fourth order with a passing licence was found: orders 5–7 stay with the harness stimuli. Section 6 |

**Six findings that change the plan:**

- **F1. Loading any preset resets Makeup to 0 dB.** `applyPresetJson` writes every parameter to its default before it applies the file. Leaving `output_gain` out of the factory table does not protect it. The module's `setExcludedParameters()` (v1.1.0) does. Section 1.
- **F2. The Ceiling tooltip already carries the 4× / 16× sentence** in three languages, since 0.7.0 (`tip.ceiling`, "a 16× meter can read up to about 0.45 dB above the ceiling"). `tip.scListen` already says the audition is not limited. Nothing to add to the page; the CHANGELOG notes are the only open part. Section 7.
- **F3. `/publish` always bumps the version.** It offers patch, minor or major and prepends its own CHANGELOG entry. A Stage 4 that ends at `VERSION 1.0.0` with a written `## [1.0.0]` entry does not fit it as written. Section 8.
- **F4. The ping files are gone.** `~/Desktop/O-AmbiComp-ping/` does not exist. `tests/tools/make_ping.py` regenerates them. Section 4.
- **F5. The harness will start writing into the real user library.** Its header says "the processor constructs no preset file, so no home redirection is needed". That stops being true with the first factory preset. Section 3.
- **F6. `/improve-review` rejects O-AmbiComp.** It requires a PLUGINS.md status of Working or Installed; the row reads "Stage 3". Review fixes in this stage go through `/plugin-execute`. Section 5.

Decisions for the user are collected in section 10.

---

## 1. Factory presets with preset-manager 1.1.1

**Mechanism [src]** (`modules/persistence/preset-manager/cpp/OuariconPresetManager.h`):

- `FactoryPresetDef { name, std::map<String, float> parameters, var customState }`, values normalised.
- `initializeFactoryPresets()` returns at once when `Factory/.factory-version` equals `JucePlugin_VersionString`. Otherwise it writes one `.json` per definition and then the sentinel. It never deletes a file.
- `isFactoryPreset(name)` is "a file of that name exists in `Factory/`". Factory presets cannot be overwritten or deleted from the bar.
- `getPresetList()` is factory plus user names in one case-insensitive sort. Prev / next walk that order.
- The directory name is the literal passed to the constructor, `"O-AmbiComp"` (`PluginProcessor.cpp:114`). Dev and release builds share it.

O-AmbiComp constructs the manager and calls none of `initializeFactoryPresets`, `setExcludedParameters`, `setValidatedApply` **[src]**.

**F1: reset on load.** `applyPresetJson` (lines 403–411) sets every non-excluded parameter to its default, then applies the keys the file has. For this plugin that means a preset load:

- moves `output_gain` (the Makeup knob) to 0 dB,
- switches `bypass` off,
- switches `sc_listen` off (and a user preset saved with SC Listen on switches the unlimited audition on).

`setExcludedParameters ({...})` takes the listed IDs out of save, reset and apply. Session state is not affected (it goes through `replaceState`). Recommended list: `output_gain`, `bypass`, `sc_listen`. The project rule ("preset load must not touch output gain", O-Bells 4.8.0) covers the first; the other two are the same argument. This is a behaviour choice, so it is decision D1.

`tests/ui_preset_probe.js` models "a load passes EVERY relay through its default"; with exclusions the model needs the same list.

**Table form.** Two known traps in hand-typed normalised tables **[src, memory]**: a linear fraction is wrong for a skewed range (`sc_hpf`, `sc_lpf` have skew 0.3), and a choice typed as k/N instead of k/(N−1) lands one entry low. Both go away when the table is written in plain units and converted once:

```cpp
// Source/FactoryPresets.h (included by the processor AND the harness)
struct PresetValue { const char* id; float plain; };
struct FactoryPreset { const char* name; std::initializer_list<PresetValue> values; };
// processor constructor: plain -> parameters.getParameter(id)->convertTo0to1(plain)
```

A preset lists only what differs from the defaults; the reset pass supplies the rest. "Default" is then an empty list.

**A preset named "Default".** `currentPresetName` starts as `"Default"` with no such file today. With a factory file of that name the bar's start text becomes a real, loadable preset. One wrinkle stays: deleting the current user preset sets the name back to "Default" without loading it.

**Stale files.** Because the writer never deletes:

- A preset renamed between two builds of the same development cycle leaves its old file behind as an undeletable "factory" entry on this machine. Before the 1.0.0 install and the hands-on session: `rm -rf ~/Library/O-AmbiComp/Presets/Factory`.
- A table edit without a version bump is not written (the sentinel matches). Bump first, or remove the sentinel.
- The same holds for users later: a rename in 1.1 leaves the 1.0 file. Fix the names before 1.0.0.

`~/Library/O-AmbiComp` does not exist on this machine now **[run]**.

**Proposed set (sketch, values for the plan to fix) [inferred].** Nine names, none with "/", each short enough for the bar:

| Name | Differs from the defaults in |
|------|------------------------------|
| Default | nothing |
| Field Gentle | threshold −24, ratio 2, attack 30, release 300, knee 12 |
| Field Firm | threshold −28, ratio 4, attack 10, release 200, knee 6 |
| Bed Glue | threshold −20, ratio 1.5, attack 50, release 500, knee 12 |
| Parallel | threshold −40, ratio 10, attack 1, release 80, knee 0, mix 40 |
| Ceiling Only | ratio 1, ceiling −1, lookahead 5 |
| Omni Detector | detector Omni (W) |
| Low-Order Detector | detector order 1 |
| Peak Catch | detector mode Peak, attack 1, ratio 6, threshold −12 |

Every one keeps the limiter on, so G-CEIL applies to all nine. Open point: whether a preset may switch `auto_gain` on (D2). CONTEXT rules out `makeup` and `output_gain`, which are one parameter here; Auto Makeup is a second one.

---

## 2. Localised factory names

**State today [src].** The module's bar writes `displayElement.textContent = currentPreset`. The page's `buildPresetList` writes `item.textContent = name`, with the comment "Preset names are file names … never translated". `I18N_EXEMPT` has `['Default', 'the preset name placeholder: a preset name IS its JSON filename, so translating it breaks recall']`. No plugin in the suite maps a factory name to a translated label **[run: grep over all pages]**.

**A page-only route exists [inferred from src]:**

- File names, `currentPreset` in the session state and the Save dialog stay English. Only the shown text changes.
- `PresetManager` touches its `displayElement` only through `.textContent =`. The page can pass an adapter object whose `textContent` setter calls a page function. No module change.
- check-i18n [13] rejects a computed `setLabel` key, and [15] rejects a LABELS key that no literal call references. So the page function is a ladder with one literal line per factory name:

```js
function labelPreset(el, name) {
  if (name === 'Field Gentle') setLabel(el, 'preset.fieldGentle');
  else if (name === 'Field Firm') setLabel(el, 'preset.fieldFirm');
  // ... one line per factory preset
  else { delete el.dataset.i18n; el.textContent = name; }
}
```

- The last branch matters: `setLabel` leaves `data-i18n` on the element, and `applyI18n` rewrites every keyed element on a language change. The bar's name element is reused, so a user preset shown after a factory one would be overwritten with the old factory label unless the key is removed.
- The `Default` exemption is unscoped; rule [14] fails an unscoped exemption that is also keyed on the page. Keying Default means removing the exemption.
- A user preset cannot take a factory name (`savePreset` refuses), so the ladder never mislabels a user file.

**Costs.** The list stays sorted by the English file name, so the French and Chinese lists are not alphabetical. The ladder repeats the names of `FactoryPresets.h` by hand; a gate row should compare the two sets. `check-ui-labels` needs the factory names in the stub's preset list to measure the widest language in the bar; a new entry in `tests/i18n-states.json` goes last, and the state-count pin moves with it. `ui_preset_probe.js` gains factory rows (no delete row on a factory preset, translated face, English `data-preset`).

This is the first of its kind in the suite and contradicts a written exemption, so it is decision D3. The alternative is the suite's convention: English names in every language.

---

## 3. The preset gate

**What the harness offers [src]** (`tests/render-harness/`, 9 066 lines, one TU):

- `ParamSet`: 19 values in plain units, by ID. `toEngineParams()` feeds the engine tier; `applyToProcessor()` feeds the processor tier through `convertTo0to1`.
- `settingParams (name)` returns the named settings (`neutral`, `typical`, `heavy`, `limit`). A factory preset is one more `ParamSet`.
- G-ROT (`gates_21.h:505`, `gates_23.h:491`) and G-CEIL a (`gates_23.h:157`) are engine-tier rows that take a setting. G-CEIL-MIX already shows the ceiling holds at mix 50 %, so the Parallel preset is a valid G-CEIL subject.
- Negative controls are compiled into this binary only (`OAMBICOMP_TEST_FAULTS`), selected with `--fault N`, and `expectFor()` lists which rows each fault must fail.

**Recommended rows [inferred]:**

| Row | Tier | Checks |
|-----|------|--------|
| G-PRESET-TABLE | none | every ID exists; no `output_gain` (or any excluded ID); no "/", "\\" or ":" in a name; names unique without regard to case; every plain value inside its range and on its step; 8 ≤ count ≤ 10 |
| G-PRESET-FILE | processor | under a redirected home: construct, `loadPreset (name)` for each, read the 19 parameters back and compare with defaults + table. Also: `output_gain` set to +6 dB before the load still reads +6 dB after (F1) |
| G-PRESET-ROT | engine | G-ROT per preset, orders 1, 3, 7 |
| G-PRESET-CEIL | engine | G-CEIL a per preset at +12 dB drive, measured against the preset's own ceiling |

Controls: fault F1 (per-channel compressor) and F6 (limiter detector √e) should fail the ROT and CEIL rows, which shows they are live. The table and file rows need a new fault 11: a bad table (an `output_gain` key, a "/" in a name, a choice value off its step) compiled under `OAMBICOMP_TEST_FAULTS`.

Harness run time with the new rows was not measured; the plan should take the figure from the first run and keep the long command in the background (600 s watchdog).

**F5: home redirect.** `juce::File::userHomeDirectory` on macOS is `NSHomeDirectory()`, which ignores `setenv ("HOME")`. The working form (O-Granulator's harness): on entry, if a marker variable is absent, make a directory under `$TMPDIR`, set `CFFIXED_USER_HOME`, `HOME` and the marker, and `execv` the binary again; then check `userHomeDirectory` equals that directory before any processor is constructed, and exit 3 if not. The child jobs inherit the environment. The header comment at `main.cpp:112` is to be corrected in the same commit.

Not redirected, and so writing the real bank: `param-dump`, auval, pluginval, the hosts. That is the intended behaviour for the installed plugin; it is the reason for the `rm -rf` in section 1.

---

## 4. The ping build beside the release build

**Why a name is not enough [src: JUCE CMake].** The AU is registered by type / subtype / manufacturer (`aufx` / `OuAc` / `OuDv`), the VST3 class ID is derived from the same two codes, and the default bundle ID is `com.<company>.<target>`. Two bundles that differ only in file name collide in all three; the project's own install rule exists because of that.

**What makes them coexist:** a different `PLUGIN_CODE`, a different `PRODUCT_NAME` and a different `BUNDLE_ID` when `OAMBICOMP_PING_EDITOR` is on. `OuAp` is free (`OuAc` is the only `OuA?` code in the repo **[run]**).

```cmake
option(OAMBICOMP_PING_EDITOR "..." OFF)          # moved ABOVE juce_add_plugin
if(OAMBICOMP_PING_EDITOR)
    set(_OAC_CODE OuAp)  set(_OAC_PING "-Ping")
else()
    set(_OAC_CODE OuAc)  set(_OAC_PING "")
endif()
# in juce_add_plugin:  PLUGIN_CODE ${_OAC_CODE}
#                      (product name) "O-AmbiComp${_OAC_PING}${OUARICON_DEV_SUFFIX}"
#                      BUNDLE_ID com.ouaricon.O-AmbiComp${_OAC_PING}
```

**Build it in its own tree.** In the shared `build/` the artefact directory would hold both products after a toggle, and `build-and-install.sh` Phase 3 takes the first `*.component` it finds. The root CMake has `SKIP_PLUGINS`, which the release CI uses to configure one plugin:

```bash
SKIP=$(ls plugins | grep -v '^O-AmbiComp$' | tr '\n' ';')
cmake -B build-ping -G Ninja -DCMAKE_BUILD_TYPE=Release -DSKIP_PLUGINS="$SKIP" -DOAMBICOMP_PING_EDITOR=ON
ninja -C build-ping O-AmbiComp_VST3 O-AmbiComp_AU
```

`build-ping/` is not in `.gitignore` (`build/`, `build-release/`, `build-asan/` are) **[run]**; add it or place the tree in the scratch directory. Install the two `O-AmbiComp-Ping-dev` bundles by hand with the cache-clear sequence, and remove them after the session.

The release CI reads the product name by source parse **[src, run]**: `resolve-target.sh product-name` takes the FIRST line of the CMake file that contains the word `PRODUCT_NAME`, takes its quoted value and strips every `${...}`. It returns `O-AmbiComp` today. Two consequences for the edit: keep the literal `O-AmbiComp` in the quoted value (as above), and put no comment containing that word above the real line. To verify at execute: the parse still prints `O-AmbiComp`, and the build with the option off is byte-identical to one made before the CMake edit.

**What the evidence covers.** The ping variant is the same processor under another ID, so it answers channel order, channel count and latency (checks 2–6, COMPAT-03). "The release build appears and loads" is answered by the Stage 3 hands-on items on the installed build.

**F4.** `~/Desktop/O-AmbiComp-ping/` is missing **[run]**. Regenerate the seven files with `tests/tools/make_ping.py --channels N --rate 48000 --out ping-N.wav` (N = 4, 9, 16, 25, 36, 49, 64).

**Order of the session.** Checks 2–4 are the only open items whose failure changes code outside the page: the recorded fallbacks are `kDefaultOrder`, a Quad remap, or the VST3-only relaxation, and an AU I/O change needs a version bump before Logic sees it. The user has placed all hands-on work in one session at verify. Decision D4 asks whether the ping checks alone move to the front; they need only the ping build, which can be made from today's 0.7.1.

**Ping capture in the shipped build [src].** `capturePing()` runs in `runEngine` in every build (`PluginProcessor.cpp:258`). A channel that never passes 0.25 is scanned on every block, up to 16 channels. Output is not affected. It is a candidate review finding (compile it only with the ping editor); G-CPU would be re-taken.

---

## 5. Code review

- **Format [src].** `plugins/<Name>/CODE_REVIEW.md` with YAML front matter (`version_reviewed`, `depth`, `method`, `findings` counts, `status`) and IDs `CR-nn` / `WR-nn` / `IN-nn`. O-Octagon's 1.8.0 review is the fullest example: parallel subsystem reviewers, then every Warning re-read by an agent told to refute it, gates run rather than read.
- **F6.** `/improve-review` checks PLUGINS.md for Working or Installed and rejects anything else. The row is `🚧 Stage 3 | 0.7.1`. Fixes are tasks of this stage's execute.
- **Size [run].** 22 authored files under `Source/`: processor, editor, ping editor, 9 files in `dsp/`, `UiMeterHold.h`, the page (`index.html`, `app.js`, `curve.js`, `meters.js`, `i18n.js`). Plus 5 files in `modules/spatial/ambi-core` (origin O-AmbiComp, never reviewed) and the 9 066-line harness.
- **Inputs for the split (plan decides).** Natural seams: (a) engine and `ambi-core`, (b) adapter: processor, state, meters, bus logic, (c) editor and bridge, (d) page, (e) gate validity. Seam (e) is worth its own pass here: the harness is larger than the plugin, and the release claims quote its figures.
- **Known candidates to hand the reviewers:** `capturePing` in release builds (section 4); the live dot's last position when the host stops calling (Stage 3 open item, closed by 0.7.1's idle rule, to confirm); `envDb` as a plain store; the sentinel write in the constructor once factory presets exist.
- **Ordering.** Review before presets, as CONTEXT has it, so the preset gate runs on the final engine. A fix under `Source/dsp` re-runs the full harness and all ten controls; a changed Stage 2 figure is a STOP.

---

## 6. Listening material

Found by a web search agent. **[web]** means the agent read it on the hosting record, its README or the WAV header; no audio was downloaded, and none of it was re-checked in this session. The files stay outside the repo.

| Order | Set | Licence | Format | Size | Content |
|-------|-----|---------|--------|------|---------|
| 1 | Karinding FOA recordings, Zenodo record 24384943 (Midyanti et al., DOI 10.5281/zenodo.24384943) | CC BY 4.0 **[web]** | AmbiX ACN / SN3D, 48 kHz / 24-bit, 8 takes of 28–38 s **[web]** | 16–22 MB per file, single files downloadable | Solo bamboo jaw harp at 30 cm, still and circling: plucked transients |
| 1 | Urban Soundscapes of the World, Zenodo record 10106181 (De Coensel et al., DOI 10.5281/zenodo.10106181) | CC BY 4.0 **[web]** | FOA ACN / SN3D, 48 kHz / 24-bit, 60 s clips **[web]** | zips of 0.9–1.65 GB | Urban ambience, level-calibrated |
| 3 | IEM / sonible Ambient Scene Database (E. Frauscher), `phaidra.kug.ac.at/o:104735` (train station), `o:104732`, `o:104731` | Public Domain Mark 1.0 **[web]** | Encoded Zylia ZM-1, 16 ch, 48 kHz / 24-bit, 40–82 s **[web]**. Channel order and normalisation are **not stated** | 200–820 MB per scene | Announcements, trains, traffic: good level variation |
| 4 | EigenScape, Zenodo record 2628463 (Green & Murphy, DOI 10.5281/zenodo.2628463) | CC BY 4.0 **[web]** | Fourth order, ACN / SN3D, 25 ch, 48 kHz / 24-bit, 600 s per file **[web]** | 2.16 GB per file, class zips of 13–15 GB | Busy street, train station, beach, park and four more |

**Recommended three:**

- **First order:** one or two Karinding takes. Smallest, AmbiX as delivered, real transients.
- **Third order:** the Phaidra train station scene, after a channel-order check on a decoder. If the order cannot be settled, use the first 16 channels of the EigenScape file instead (truncating an ACN / SN3D file gives the lower order; the page does not say so, it follows from the convention).
- **Fourth order:** one EigenScape file, BusyStreet or TrainStation.

Both hosts answered HTTP range requests, so one file can be taken from a zip without the whole archive; the agent tried that on zip directories and headers only.

**Limits of what was found:**

- **Orders 5–7:** no real recording with a passing licence. The em64 sets located are impulse responses. The listening check above fourth order has to use synthetic encodes, or be recorded as not done on real material.
- The Public Domain Mark is a label put on the work by the host, not a CC0 dedication by the author. It is more permissive than CC BY in effect; the roadmap's wording is "CC BY sets only", so whether it counts is the user's reading (D8). Attribution is not required; credit "Elisabeth Frauscher, sonible GmbH / IEM" anyway.
- A second third-order set (Zylia recordings, Zenodo record 13157933, CC BY 4.0) is in Furse-Malham channel order and needs a reorder first; woodland with little dynamic range. Fallback only.

**Rejected, with the reason:** ARTE (tagged CC BY 4.0, but its description restricts use to non-commercial), 3D-MARCo (CC BY-NC 3.0), TAU-NIGENS (CC BY-NC 4.0, synthetic), Freesound third-order forest 692766 (CC BY-NC 4.0), PAN-AR (CC BY-SA 4.0), LOCATA (raw capsules), Zylia demo tracks (non-commercial terms), HOAST (streaming only, no licence), SADIE and OpenAIR (impulse responses). STARSS23 is MIT-licensed first order but limited to 12 kHz; not needed.

---

## 7. Copy and translations

- **F2 [src].** `tip.ceiling` and `tip.scListen` already state both limits in en, fr and zh-Hans (`i18n.js:214`, `:196`). The measured figure is +0.446 dB; the tooltip says "about 0.45". No page edit is needed for the known limits. If D3 is declined as well, the page does not change in this stage, apart from review fixes.
- **French [run].** check-i18n reports 87 of 87 entries unreviewed (31 tooltip, 56 label). The file has 88 `reviewed: false` strings because one sits in a comment; flip flags by key, not by a global replace.
- **Review sheet.** No generator exists. `i18n.js` is an ES module exporting `I18N`, `LABELS` and `TIP_BINDINGS`, so a short node script can print key, context (the bound selector or the label's element), English and French to a markdown table outside the repo. After the user's read, entries flip to `reviewed: true`; changed wording passes `node scripts/i18n-fr-lint.js --plugin O-AmbiComp` first.
- **Chinese.** Stays `'mt'`; new strings pass `scripts/i18n-zh-lint.js`.
- **Gates after any copy change:** check-i18n (51 plugins pass today **[run]**), both lints, check-ui-labels, the tooltip clamp check, boot-all-uis.

---

## 8. Release mechanics

- **F3 [src].** `/publish` step 2 reads `VERSION` and offers patch / minor / major; step 3 asks for the changes and prepends a `## [X.Y.Z]` entry; step 4 rewrites `VERSION`. Two shapes fit the user's target:
  - **A.** Stage 4 ends at 1.0.0, built, installed and gated, with the `## [1.0.0]` entry written. At `/publish` the user says "tag the current 1.0.0, no bump". The gated version is the tagged version. Needs that one instruction at publish time; STATUS.md should carry it.
  - **B.** Stage 4 ends at 0.9.x and `/publish --version major` makes 1.0.0. Fits the skill as written. The gated build then carries another version string than the release, and the Notes block has to be handed to `/publish` as its change text.
  Recommended: A. Decision D5.
- **PLUGINS.md.** `/publish` needs `📦 Installed` or `✅ Working`. Stage 4 moves the row from `🚧 Stage 3`.
- **CHANGELOG.** `plugins/O-AmbiComp/CHANGELOG.md` does not exist **[run]**. Header as O-Comp's; headings exactly `## [X.Y.Z] - YYYY-MM-DD` (the release-notes extractor takes the tagged version's section and a wrong heading form swallows the file). Earlier versions 0.1.0–0.7.1 can be reconstructed from the commit subjects, or the file can start at 1.0.0 (D6).
- **Windows before the tag.** The release workflow has a `workflow_dispatch` path with `validate_only` (default true): Windows build plus pluginval 10, no Release published. `ci-tests.yml` has a `windows-vst3` dispatch as well. Either gives the first MSVC compile of this plugin and of `ambi-core` without a tag. Both need `main` pushed (66 commits ahead of origin today), which is the user's step. The editor's file-dialog lambdas use the local-`SafePointer` form, not the nested init-capture that MSVC rejects **[src]**; C++20 engine code has never met MSVC.
- **Release CI facts.** It configures only the tagged plugin (`SKIP_PLUGINS`), resolves the target with `resolve-target.sh` (first `juce_add_plugin(` token, comments included) and the product name by source parse; see the verification note in section 4.
- **Registry.** `modules/registry.yaml` has four `used_by` rows for O-AmbiComp (preset-manager and ambi-core at 0.4.0, eb-garamond and fluted-dial at 0.7.0) **[run]**. The fluted-dial row that CONTEXT lists as missing is present. Update the four versions by hand; `regen-registry-used-by.sh` rewrites about 100 foreign rows, and the file carries other sessions' edits.

---

## 9. Pitfalls

| Pitfall | Where it bites | Guard |
|---------|----------------|-------|
| Preset load resets Makeup, Bypass, SC Listen | every preset load | `setExcludedParameters`; G-PRESET-FILE row (F1) |
| Normalised table typed by hand | `sc_hpf` / `sc_lpf` (skew 0.3), the three choices | plain-unit table, `convertTo0to1` |
| Sentinel hides a table edit | same version, edited table | bump first or delete `.factory-version` |
| Renamed preset leaves a ghost factory file | dev machine, and users after an update | settle names before 1.0.0; clear `Factory/` before install |
| Harness writes the real bank | from the first factory preset | `CFFIXED_USER_HOME` re-exec and verify (F5) |
| `data-i18n` left on the reused name element | factory → user preset, then a language change | delete the key in the fallback branch |
| New i18n state not last | check-ui-labels flips every toggle after each state | append last, move the state-count pin |
| Preset load passes relays through defaults | page hooks on transients | existing 80 ms re-check; probe rows for factory loads |
| Two products in one artefact directory | `build-and-install.sh` picks the first | ping build in its own tree |
| AU I/O change after a failed host check | Logic keeps the old I/O for the version | version bump; ping checks early (D4) |
| CHANGELOG heading not `## [X.Y.Z]` | release notes | bracket form from the first entry |
| Shared checkout | `modules/registry.yaml`, PLUGINS.md | path-scoped commits, own hunks only |

---

## 10. Decisions for the user

| # | Decision | Recommendation |
|---|----------|----------------|
| D1 | Exclude `output_gain`, `bypass` and `sc_listen` from presets (not saved, not reset, not applied) | Yes, all three |
| D2 | May a factory preset switch Auto Makeup on? | No: level compensation stays with the user, and the gate treats `auto_gain` like `output_gain` |
| D3 | Localised factory names, as CONTEXT asks, by a page-only mapping (first in the suite; removes the `Default` exemption), or English names in all languages (suite convention) | Localise, by the ladder of section 2 |
| D4 | Run host checks 2–4 on the ping build before the rest of Stage 4, instead of at verify | Yes: 15 minutes, and a failure changes the adapter |
| D5 | Stage 4 ends at 1.0.0 and `/publish` tags it without a bump (A), or ends at 0.9.x and `/publish --version major` (B) | A |
| D6 | CHANGELOG starts at 1.0.0, or carries 0.1.0–0.7.1 from the commit subjects | Start at 1.0.0 with the Notes block |
| D7 | Push `main` and run the validate-only Windows dispatch before `/publish` | Yes, once 1.0.0 is gated locally |
| D8 | Does the Public Domain Mark third-order set count under "CC BY sets only", and is a listening check that stops at fourth order on real material enough? | Yes to both; say so in the CHANGELOG notes |

## Next Phase

Ready for: plan phase
