---
title: "Host and format quirks"
created: 2026-11-18
domain: host-quirks
type: reference
keywords:
  - host-quirks
  - logic-pro
  - dorico
  - audio-unit
  - vst3
  - sidechain
  - surround
  - bypass
  - note-expression
  - keyswitch
  - au-cache
summary: "Canonical record of host and plugin-format behaviour the suite depends on: Logic surround formats and 7.1 channel order, AU sidechain and bypass behaviour, Logic's per-version I/O cache, Dorico keyswitches, Note Expression and Playback Templates, VST3 nested parameter writes, and the macOS AU cache. Projected from memory and shipped code, with no new host testing."
last_verified: 2026-11-18
juce_version: "8.0.15"
stages: [1, 2, 4]
agents: [dsp, build]
status: current
---

# Host and format quirks

- In a JUCE VST3 plugin, a parameter written from inside a host-originated `parameterChanged()` never reaches the host; write partners from the page or re-send them async. See [host-vst3-nested-param-write](#host-vst3-nested-param-write).
- Logic offers only its ten named surround formats, no discrete N-channel bus; an 8-channel plugin must accept 7.1, 7.1 SDDS and 5.1.2. See [host-logic-named-surround-formats](#host-logic-named-surround-formats).
- Logic's 7.1 physical output order is not JUCE's buffer order; keep an identity speaker-to-buffer map and never assert a 1..8 ping order. See [host-logic-7-1-device-order](#host-logic-7-1-device-order).
- An AU host hands an unrouted sidechain bus silence with the bus enabled; decide external keying on signal presence, not bus state. See [host-au-unrouted-sidechain-silence](#host-au-unrouted-sidechain-silence).
- JUCE's base bypass passes a sidechain that is the main input bus straight to the output; override `processBlockBypassed()` to clear every channel. See [host-bypass-sidechain-leak](#host-bypass-sidechain-leak).
- After an AU reinstall, kill the registrar and clear the AU caches; Logic's per-version I/O cache survives that and needs a version bump. See [host-au-cache](#host-au-cache) and [host-logic-au-io-config-cache](#host-logic-au-io-config-cache).
- Two dev-branded bundles of one plugin share an AU triple, and the first installed pins the registry slot; sweep the alternate variant on install. See [host-au-variant-shadowing](#host-au-variant-shadowing).
- Dorico keyswitches fail silently at three layers: the expression map's schema, the plugin's trigger defaults and the project's saved instance. See [host-dorico-keyswitch-routing](#host-dorico-keyswitch-routing).
- The note-expression module applies Dorico's per-note tuning at note-on only; a live mid-note Note Expression change is dropped. See [host-dorico-note-expression](#host-dorico-note-expression).
- Dorico ignores a standalone expression-map drop-in; ship a Playback Template or `.doricolib` library, then apply it to the project. See [host-dorico-playback-template](#host-dorico-playback-template).

## Where each quirk was observed

Each host cell reads `observed` (memory or shipped code records the behaviour in that host), `not tested` (nobody checked) or `n/a` (the format, or the host feature the entry is about, does not apply there). `any AU host` counts `auval` as an AU host. Nothing here is claimed for a host or host version that is not recorded; a host update that changes a behaviour needs a new observation, not an edit from memory.

| Entry | Logic AU | Dorico VST3 | any VST3 host | any AU host |
|---|---|---|---|---|
| [host-vst3-nested-param-write](#host-vst3-nested-param-write) | n/a | not tested | observed | n/a |
| [host-logic-named-surround-formats](#host-logic-named-surround-formats) | observed | not tested | not tested | not tested |
| [host-logic-7-1-device-order](#host-logic-7-1-device-order) | observed | not tested | not tested | not tested |
| [host-au-unrouted-sidechain-silence](#host-au-unrouted-sidechain-silence) | observed | n/a | n/a | not tested |
| [host-bypass-sidechain-leak](#host-bypass-sidechain-leak) | not tested | not tested | not tested | not tested |
| [host-logic-au-io-config-cache](#host-logic-au-io-config-cache) | observed | n/a | n/a | not tested |
| [host-au-cache](#host-au-cache) | observed | n/a | n/a | observed |
| [host-au-variant-shadowing](#host-au-variant-shadowing) | observed | not tested | not tested | observed |
| [host-dorico-keyswitch-routing](#host-dorico-keyswitch-routing) | n/a | observed | n/a | n/a |
| [host-dorico-note-expression](#host-dorico-note-expression) | n/a | observed | not tested | not tested |
| [host-dorico-playback-template](#host-dorico-playback-template) | n/a | observed | n/a | n/a |

The bypass row reads `not tested` everywhere because that entry comes from the JUCE wrapper source and a render-harness gate, not from a host session. A JUCE behaviour an entry states was read in the local JUCE 8.0.15 checkout (the pin in `.github/juce-version.txt`) and is cited by JUCE-relative path and symbol.

## VST3 parameters

<a id="host-vst3-nested-param-write"></a>
### A parameter written inside a host-originated parameter change never reaches the host

**Host and format:** any VST3 host, JUCE 8.0.15 VST3 wrapper. Observed with pluginval's state-restoration test and with automation and host parameter-view writes; no host version is recorded (memory: `critical_vst3_nested_param_write_in_listener_never_reaches_host`). AU is not part of this record.

**Symptom:** a listener that switches or derives a partner parameter works inside the plugin, but the host keeps showing the partner's old value, and on the next process call the host can send that stale value back and undo the change. pluginval's "Plugin state restoration" test fails with "<Param> not restored on setStateInformation", seed-dependent; the plugin's own value is correct (memory: `critical_vst3_nested_param_write_in_listener_never_reaches_host`). Changes made from the editor through a parameter attachment are not affected.

**Cause:** the VST3 wrapper applies every host-originated change through a helper that sets a thread-local flag around the parameter write, and the controller's change-report path returns early while that flag is set. An `AudioProcessorValueTreeState` listener runs synchronously inside that write, so a `setValueNotifyingHost()` it makes on another parameter is applied in the plugin and never reported to the host. Read in the override copy `vendored/JUCE-overrides/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp`: grep `inParameterChangedCallback` for the flag, `setValueAndNotifyIfChanged` for the scoped write, and `void paramChanged` for the early return. This file is one of the two NE-patched JUCE files; the repo copy differs from pristine JUCE 8.0.15 (grep `JUCE-NE-PATCH`; fingerprints in `vendored/JUCE-overrides/MANIFEST.txt`); the patched region is the raw input-event path, not the parameter-change path.

**What to do:** never write another parameter synchronously from `parameterChanged()`. Put mutual exclusion in the page's click handler, or derive the effective state in the processor without writing the partner (O-Lyrica 2.6.6). Where a preset load depends on the synchronous order, keep the synchronous apply and add an async re-send of the partners' current values from `handleAsyncUpdate()`, which runs outside the wrapper's scope (O-simplePhysicalModelSynth 1.4.4). A plain deferral of the write breaks such preset loads, and a parameter's META flag does not help (memory: `critical_vst3_nested_param_write_in_listener_never_reaches_host`).

**How to detect:** pluginval's state-restoration test catches the host-automation case, but only for some seeds, and it does not catch a write made on the message thread. The reliable probe is a pedalboard harness that sets the source parameter's raw value, pumps the CoreFoundation run loop so async callbacks run, and reads the partner's raw value from the host side (memory: `critical_vst3_nested_param_write_in_listener_never_reaches_host`).

**Applies to:**

As of `1bf1f3da` (`2026-11-18`), from `git grep` over `plugins/` and `modules/`: rows are the owners whose `parameterChanged()` writes another parameter, directly or through a helper. The other listeners at this sha (O-Bells, O-Bowed, O-Contrabass, O-Gain, O-IntonationPad, O-simpleGrain, O-simpleSampler, O-Wind and the scala-tuning-engine snippet) write no parameter, synchronously or from their async callback.

| Plugin / module | Status | Fixed in | Evidence |
|---|---|---|---|
| O-Lyrica | fixed | 2.6.6 | `plugins/O-Lyrica/Source/PluginProcessor.cpp` (grep `updateActiveGlissandoMode`) |
| O-simplePhysicalModelSynth | fixed | 1.4.4 | `plugins/O-simplePhysicalModelSynth/Source/PluginProcessor.cpp` (grep `Re-send the current values`) |

The lint does not check this matrix; Phase 33's coverage audit is the next refresh.

**Source:** (memory: `critical_vst3_nested_param_write_in_listener_never_reaches_host`); `vendored/JUCE-overrides/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp` (grep `inParameterChangedCallback`); `plugins/O-Lyrica/CHANGELOG.md` (grep `## [2.6.6]`); `plugins/O-simplePhysicalModelSynth/CHANGELOG.md` (grep `## [1.4.4]`).

## Logic surround

<a id="host-logic-named-surround-formats"></a>
### Logic offers only its named surround formats

**Host and format:** Logic Pro, AU. Recorded 2026-08-11 on O-Octagon; no Logic version is recorded (memory: `critical_logic_only_named_surround_formats`).

**Symptom:** a plugin that asks for a discrete 8-channel bus, or for JUCE's `octagonal()` layout, is never offered that bus in Logic, although the AU wrapper advertises both. An AU effect gets one output bus; only an instrument can have several (memory: `critical_logic_only_named_surround_formats`).

**Cause:** Logic exposes exactly ten named surround formats (Quadraphonic, LCRS, 5.1, 6.1, 7.1, 7.1 SDDS, 5.1.2, 5.1.4, 7.1.2, 7.1.4) and no arbitrary N-channel bus, so the only 8-channel containers are 7.1, 7.1 SDDS and 5.1.2. JUCE derives the whole AU channel-configuration set from `isBusesLayoutSupported()`. Logic negotiated `create7point1()`, not the SDDS set, although the Emagic 7.1 layout tag has the SDDS membership: compare `AudioChannelSet::create7point1SDDS` in `modules/juce_audio_basics/buffers/juce_AudioChannelSet.cpp` with `kAudioChannelLayoutTag_Emagic_Default_7_1` in `modules/juce_audio_basics/native/juce_CoreAudioLayouts_mac.h` (memory: `critical_logic_only_named_surround_formats`). This is a Logic limitation, not a JUCE one.

**What to do:** use a named format as an 8-channel transport container, with the real geometry in the DSP and the channel names as routing labels. Accept all three 8-channel containers in `isBusesLayoutSupported()` and test 7.1 first. Do not design an AU effect around multiple output buses (memory: `critical_logic_only_named_surround_formats`).

**How to detect:** in Logic, set the project's surround format and check which layouts the plugin's channel menu offers; `auval` shows the channel configurations the AU publishes. A layout missing from Logic's list will never be negotiated, however correct the plugin's predicate.

**Applies to:**

As of `1bf1f3da` (`2026-11-18`), from `git grep` over `plugins/` and `modules/`: rows are the owners that declare an output bus wider than stereo.

| Plugin / module | Status | Fixed in | Evidence |
|---|---|---|---|
| O-Octagon | fixed | unrecorded | `plugins/O-Octagon/Source/Data/RigPolicy.h` (grep `create5point1point2`) |

The lint does not check this matrix; Phase 33's coverage audit is the next refresh.

**Source:** (memory: `critical_logic_only_named_surround_formats`); `plugins/O-Octagon/Source/PluginProcessor.cpp` (grep `isBusesLayoutSupported`); `research/logic-pro-multichannel-octaphonic-dbap.md`.

<a id="host-logic-7-1-device-order"></a>
### Logic's 7.1 device order differs from JUCE's buffer order

**Host and format:** Logic Pro, AU, and other CoreAudio playback of a 7.1 layout (O-Octagon's Standalone). Measured 2026-08-14 on O-Octagon; no Logic version is recorded (memory: `critical_juce_buffer_order_vs_logic_device_order`).

**Symptom:** a correct plugin playing a ping on speakers 1 to 8 comes out of physical outputs in the order 1, 2, 5, 6, 7, 8, 3, 4. A test that expects the ping sequence back as 1..8 fails, and a per-channel measurement aimed at "channel 4" for the LFE reads the right rear surround instead (memory: `critical_juce_buffer_order_vs_logic_device_order`).

**Cause:** the plugin writes a JUCE buffer in channel-type bit order; `AudioChannelSet::create7point1` in `modules/juce_audio_basics/buffers/juce_AudioChannelSet.cpp` is L R C LFE Lss Rss Lrs Rrs. Logic presents that set in the slot order of `kAudioChannelLayoutTag_Emagic_Default_7_1`, which `modules/juce_audio_basics/native/juce_CoreAudioLayouts_mac.h` defines as L R Ls Rs C LFE Lc Rc; measured on O-Octagon, a `create7point1()` buffer lands positionally as L R Lrs Rrs C LFE Lss Rss on physical outputs 1 to 8 (`plugins/O-Octagon/Source/Data/OutputOrder.h`, grep `kDeviceOrder71`), and the host, not the plugin, decides which physical output each channel lands on. A bounce follows the file's layout tag, which is a third order (memory: `critical_juce_buffer_order_vs_logic_device_order`).

**What to do:** keep an identity speaker-to-buffer map; never hard-code a Logic permutation, which would misroute in every other host. Let the user assign speakers to physical outputs as a label edit, and give every ping or loopback test an explicit expected order, re-derived separately for the live path and the bounce path (memory: `critical_juce_buffer_order_vs_logic_device_order`; memory: `project_o_octagon_output_assignment_v110`).

**How to detect:** a verify ping through the real interface shows the permutation directly; that is what O-Octagon's verify ping is for. A loopback test with a defaulted 1..8 expectation fails on a correct plugin.

**Applies to:**

As of `1bf1f3da` (`2026-11-18`), from `git grep` over `plugins/` and `modules/`: rows are the owners that publish a 7.1 output layout.

| Plugin / module | Status | Fixed in | Evidence |
|---|---|---|---|
| O-Octagon | fixed | 1.1.0 | `plugins/O-Octagon/Source/Data/OutputOrder.h` (grep `kDeviceOrder71`) |

The lint does not check this matrix; Phase 33's coverage audit is the next refresh.

**Source:** (memory: `critical_juce_buffer_order_vs_logic_device_order`); `plugins/O-Octagon/Source/Data/OutputOrder.h` (grep `Emagic_Default_7_1`); `plugins/O-Octagon/CHANGELOG.md` (grep `## [1.1.0]`).

## Sidechain and bypass

<a id="host-au-unrouted-sidechain-silence"></a>
### An unrouted AU sidechain bus delivers silence

**Host and format:** Logic Pro, AU. Recorded on O-Comp 1.10.0; no Logic version is recorded. VST3 hosts that disable an unrouted bus did not show it (memory: `critical_au_hands_unrouted_sidechain_silence`).

**Symptom:** with External keying selected and nothing patched into the Side Chain menu, a compressor that was meant to fall back to its internal detector reads a silent key and applies no gain reduction at all (memory: `critical_au_hands_unrouted_sidechain_silence`).

**Cause:** `getBus (true, 1)`, `Bus::isEnabled()` and `getChannelCountOfBus (true, 1)` describe the negotiated layout, not the routing. The AU host negotiates the sidechain bus, reports it enabled and passes a buffer of zeros when nothing is routed, so every bus-state test reads true. The bus is declared active by default on purpose: Logic offers no Side Chain menu for an inactive bus (memory: `critical_au_hands_unrouted_sidechain_silence`; `plugins/O-Comp/Source/PluginProcessor.cpp`, grep `withInput("Sidechain"`).

**What to do:** keep the bus checks as a prerequisite, then decide on signal presence: probe the key buffer's magnitude once while External is selected and latch the result one way, so quiet passages do not flip the detector source; re-arm in `prepareToPlay()` and when the source returns to Internal (memory: `critical_au_hands_unrouted_sidechain_silence`). The detector side as O-Comp builds it (a key-presence threshold of 1.0e-7, about −140 dBFS, latched once exceeded, then the key filters and the stereo link) is in [sidechain-routing-and-detector-filtering](sidechain-routing-and-detector-filtering.md).

**How to detect:** in Logic, select External with an empty Side Chain menu and play a loud signal; the plugin must still act on its internal key. An offline gate needs a key buffer of exact zeros on an enabled bus, which a VST3 test host that disables the bus never produces.

**Applies to:**

As of `1bf1f3da` (`2026-11-18`), from `git grep` over `plugins/` and `modules/`: rows are the owners that choose between an external and an internal key from the sidechain bus. O-GranulatorInstrument reads its sidechain bus state only to size its recording input, and O-Texture declares a sidechain bus it never reads; neither makes that choice.

| Plugin / module | Status | Fixed in | Evidence |
|---|---|---|---|
| O-Comp | fixed | 1.10.1 | `plugins/O-Comp/Source/PluginProcessor.cpp` (grep `keySignalSeen`) |

The lint does not check this matrix; Phase 33's coverage audit is the next refresh.

**Source:** (memory: `critical_au_hands_unrouted_sidechain_silence`); `plugins/O-Comp/CHANGELOG.md` (grep `## [1.10.1]`).

<a id="host-bypass-sidechain-leak"></a>
### Base-class bypass passes a main-input sidechain to the output

**Host and format:** any VST3 or AU host that bypasses a JUCE plugin with no bypass parameter, JUCE 8.0.15. Found by a render-harness gate on O-GranulatorInstrument, not in a host session (memory: `critical_juce_base_bypass_leaks_sidechain_main_input`).

**Symptom:** host bypass on an instrument whose only input bus is a sidechain sends the sidechain audio to the plugin's output: all of a stereo sidechain, or channel 0 of a mono one (memory: `critical_juce_base_bypass_leaks_sidechain_main_input`).

**Cause:** `AudioProcessor::processBypassed` in `modules/juce_audio_processors_headless/processors/juce_AudioProcessor.cpp` clears only the channels from `getMainBusNumInputChannels()` up to `getTotalNumOutputChannels()`, leaving the main input in place as the bypassed signal. JUCE treats an instrument's only input bus as bus 0, the main input, so a sidechain there is never cleared. Both wrappers call `processBlockBypassed()` when the host bypasses and `getBypassParameter()` returns null: grep `processBlockBypassed` in `modules/juce_audio_plugin_client/juce_audio_plugin_client_AU_1.mm` and in the override copy `vendored/JUCE-overrides/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp` (NE-patched, differs from pristine JUCE 8.0.15; grep `JUCE-NE-PATCH`). An effect whose sidechain is bus 1 is not affected: its main input is the real input.

**What to do:** in any plugin with an input bus that must never reach the output, override `processBlockBypassed()` to clear every channel and never call the base, and add a bypass gate driven by a loud sidechain (memory: `critical_juce_base_bypass_leaks_sidechain_main_input`).

**How to detect:** render a bypassed block with a loud signal on the sidechain and check the output is silent. No ordinary render exercises the bypass path with a loud sidechain, so the leak can hide for a whole stage.

**Applies to:**

As of `1bf1f3da` (`2026-11-18`), from `git grep` over `plugins/` and `modules/`: rows are the owners whose main input bus is a sidechain. The other owners that override `processBlockBypassed()` (O-Bitrot, O-DigiDelay, O-Octagon, O-ParametricEQ) have a real main input and are not affected.

| Plugin / module | Status | Fixed in | Evidence |
|---|---|---|---|
| O-GranulatorInstrument | fixed | unrecorded | `plugins/O-GranulatorInstrument/Source/PluginProcessor.cpp` (grep `RS1 leak fix`) |
| O-Texture | open | unrecorded | `plugins/O-Texture/Source/PluginProcessor.cpp` (grep `withInput("Sidechain"`; no `processBlockBypassed` override, no bypass parameter) |

The lint does not check this matrix; Phase 33's coverage audit is the next refresh.

**Source:** (memory: `critical_juce_base_bypass_leaks_sidechain_main_input`); `plugins/O-GranulatorInstrument/Source/PluginProcessor.cpp` (grep `void GranulatorInstrumentProcessor::processBlockBypassed`).

## AU caches and registration

<a id="host-logic-au-io-config-cache"></a>
### Logic caches each AU's I/O configuration per plugin version

**Host and format:** Logic Pro, AU. Recorded 2026-09-14 on O-Comp 1.10.0; no Logic version is recorded. VST3 is not affected: REAPER reported the new input pins throughout (memory: `critical_logic_caches_au_io_config_per_version`).

**Symptom:** after a sidechain or other bus is added to a plugin Logic has already scanned at that version, Logic keeps the old configuration and the Side Chain menu never appears in the plugin header. Every AU property, `auval` and pluginval read correct, because the plugin is not what is wrong (memory: `critical_logic_caches_au_io_config_per_version`).

**Cause:** Logic keys its cached I/O configuration to the plugin's identity and version number. Clearing the macOS AU cache, killing `AudioComponentRegistrar`, Logic's Reset & Rescan, relaunching Logic and rebooting all failed to refresh it (memory: `critical_logic_caches_au_io_config_per_version`). This cache is separate from the system AU cache; see [host-au-cache](#host-au-cache).

**What to do:** bump the plugin version in `juce_add_plugin(... VERSION x.y.z)` whenever a bus is added or changed (renaming the bundle also works), then confirm the AU Info.plist `AudioComponents` version changed (memory: `critical_logic_caches_au_io_config_per_version`).

**How to detect:** build a throwaway sidechain plugin with a new plugin code and load it in Logic. If the new identity shows its Side Chain menu and the real plugin does not, the cause is this cache, not the plugin's bus code (memory: `critical_logic_caches_au_io_config_per_version`).

**Applies to:** any AU plugin whose bus layout changes after Logic has scanned it at the same version; recorded for O-Comp when its sidechain bus was added at 1.10.0 (memory: `critical_logic_caches_au_io_config_per_version`). As of `1bf1f3da` (`2026-11-18`). The workaround is a release step, not plugin code, so there is no matrix.

**Source:** (memory: `critical_logic_caches_au_io_config_per_version`); `plugins/O-Comp/CHANGELOG.md` (grep `## [1.10.1]`).

<a id="host-au-cache"></a>
### The macOS AU cache and registrar keep serving the old plugin

**Host and format:** macOS AU, every AU host on the machine, including Logic Pro and `auval`. The clear-and-reinstall sequence is the project rule in `CLAUDE.md`, section "Plugin Cache Clearing"; no macOS or host version is recorded.

**Symptom:** after a rebuild and reinstall, a host or `auval` still finds the previous build: an old version, old behaviour or a missing plugin. The first `auval` after a cache clear is slow because it rescans every AU on the machine: 17 minutes once, 83 seconds in two later runs (memory: `pattern_cold_auval_after_install_rescans_registry`).

**Cause:** macOS keeps AU component registrations in user cache directories and in the memory of the `AudioComponentRegistrar` daemon. Killing the daemon discards its whole scan, not one plugin's entry, so the next lookup rebuilds the registry (memory: `pattern_cold_auval_after_install_rescans_registry`). Two caches sit outside this one: Logic's per-version I/O configuration cache (see [host-logic-au-io-config-cache](#host-logic-au-io-config-cache)) and an alternate-variant bundle left on disk (see [host-au-variant-shadowing](#host-au-variant-shadowing)).

**What to do:** after every AU build, kill `AudioComponentRegistrar`, clear the AU caches, remove the old and alternate-variant bundles, then install fresh, as `CLAUDE.md` section "Plugin Cache Clearing" sets out. Prefer `./scripts/build-and-install.sh <PluginName>`: its Phase 4 removes the old and alternate-variant bundles and its Phase 6 clears `~/Library/Caches/AudioUnitCache` and kills the registrar (`scripts/build-and-install.sh`, grep `AudioComponentRegistrar`). The `CLAUDE.md` sequence also removes `~/Library/Caches/com.apple.audiounits.cache`, which the script's Phase 6 does not, as of `1bf1f3da` (`2026-11-18`). If the host still shows stale behaviour, quit it completely and restart it (`CLAUDE.md`, section Testing Requirements).

**How to detect:** validate the one plugin with a targeted `auval -v <type> <subtype> <manufacturer>`, run in the background after the last install of a batch and budgeted at about two minutes (memory: `pattern_cold_auval_after_install_rescans_registry`). `auval -a` aborts on the maintainer's machine before listing any of the suite's AUs (memory: `pattern_auval_a_sigabrt_native_instruments_tcc`). A bug that reproduces in Logic but not offline or in the Standalone points at a stale host instance before a code defect (memory: `pattern_stale_host_instance_vs_offline_repro`); [test-gate-map](test-gate-map.md) lists that check in its "Block-size / host-shape" group.

**Applies to:** every plugin built with an AU target on macOS. The workaround lives in `scripts/build-and-install.sh` and `CLAUDE.md`, not in plugin code, so there is no matrix (as of `1bf1f3da`, `2026-11-18`).

**Source:** `CLAUDE.md` (section "Plugin Cache Clearing"); `scripts/build-and-install.sh` (grep `phase_6_clear_daw_caches`); (memory: `pattern_cold_auval_after_install_rescans_registry`).

<a id="host-au-variant-shadowing"></a>
### Two dev-branded bundles of one plugin shadow each other in the AU registry

**Host and format:** macOS AU registry, seen in Logic Pro and `auval`. Recorded on O-Prism 1.17.4 (2026-05-06); no Logic version is recorded (memory: `critical_dev_release_variant_shadowing`).

**Symptom:** Logic shows the older bundle's version, and the newer bundle never appears as a separate entry; `auval -a` lists the same AU triple twice (memory: `critical_dev_release_variant_shadowing`).

**Cause:** a local build uses dev branding: manufacturer code `OuDv` and the product-name suffix `-dev` (`CMakeLists.txt`, grep `OUARICON_DEV_SUFFIX`). The suffix changes the bundle and display name but not the AU type, subtype or manufacturer code, so an unsuffixed bundle left from a local build made before the suffix existed and a current `-dev` bundle register under one triple, and the one installed first holds the registry slot (memory: `critical_dev_release_variant_shadowing`). A CI release build uses manufacturer code `OuAu` (`CMakeLists.txt`, grep `OuAu`), so at `1bf1f3da` a release bundle and a dev bundle do not share a triple, although the note in `CLAUDE.md` says they do. Release bundles are built, signed and notarized by the release workflow on a CI runner, not by this local install sequence (that workflow runs no `auval`); that workflow and its failure families are mapped in [ci-signing-notarization](ci-signing-notarization.md).

**What to do:** before installing, remove both `<Name>` and `<Name>-dev` bundles from the VST3 and Components folders, as `CLAUDE.md` section "Plugin Cache Clearing" shows, or run `./scripts/build-and-install.sh <PluginName>`, whose Phase 4 sweeps the alternate variant and warns when it finds one (`scripts/build-and-install.sh`, grep `ALTERNATE-variant`). Then clear the AU cache (see [host-au-cache](#host-au-cache)).

**How to detect:** list the Components folder for both bundle names and compare their `CFBundleShortVersionString`; a duplicate triple in `auval` output is the registry-side sign. An `ALTERNATE-variant` warning from the install script for a plugin you did not expect means that plugin was shadowed too (memory: `critical_dev_release_variant_shadowing`).

**Applies to:** any plugin installed locally both before and after the `-dev` suffix was introduced; recorded for O-Prism, whose 1.17.4 release added the alternate-variant sweep (`plugins/O-Prism/CHANGELOG.md`, grep `## [1.17.4]`). The fix lives in the install script, not plugin code, so there is no matrix (as of `1bf1f3da`, `2026-11-18`).

**Source:** (memory: `critical_dev_release_variant_shadowing`); `scripts/build-and-install.sh` (grep `ALTERNATE-variant`); `CMakeLists.txt` (grep `OUARICON_MANUFACTURER_CODE`); `CLAUDE.md` (section "Plugin Cache Clearing").

## Dorico

<a id="host-dorico-keyswitch-routing"></a>
### Dorico keyswitches fail silently at three layers

**Host and format:** Dorico 6, VST3, an expression map whose techniques switch with `kKeySwitch` actions. Recorded on O-MicrotonalSampler 1.16.0 to 1.16.2 (memory: `critical_dorico_keyswitch_routing`).

**Symptom:** Dorico plays the part, but the plugin never changes technique on a keyswitch, and no layer logs an error (memory: `critical_dorico_keyswitch_routing`).

**Cause:** each of three layers can absorb the keyswitch on its own (memory: `critical_dorico_keyswitch_routing`):

1. The library file. Each playing-technique combination in `playbacktemplatedeps.doricolib` needs `<exclusionGroup>1</exclusionGroup>`, or Dorico's mutual exclusion never fires the switch out of the default technique. The top-level microtonal fields must stay top-level (memory: `critical_dorico_microtonal_top_level_fields`).
2. The plugin's trigger defaults. A keyswitch gate that defaults off, or a technique count that defaults to 1 and clamps every keyswitch to slot 0, absorbs a correctly routed keyswitch.
3. The project. Dorico saves each instance's parameter values in the project and restores them over the plugin's defaults, so a changed default reaches only fresh instances. A Playback Template can also be loaded into Dorico's library but never applied to the open project; staves left on a template whose maps switch by controller change never emit a keyswitch.

**What to do:** check all three layers together, not one at a time: compare the map's schema with a factory map that uses keyswitches, check every trigger parameter's default, and test in a fresh instance by applying the plugin's Playback Template to the project, which also re-creates the endpoint (memory: `critical_dorico_keyswitch_routing`).

**How to detect:** Dorico's `application.log` records which template was applied ("Applying playback template"), separately from the "Loading" lines of a template that was only ingested; if it names another template, the plugin's was never applied (memory: `critical_dorico_keyswitch_routing`).

**Applies to:** O-MicrotonalSampler, the only plugin at `1bf1f3da` (`2026-11-18`) whose Dorico map switches by keyswitch: `plugins/O-MicrotonalSampler/Resources/dorico/EndpointConfigs/O-MicrotonalSampler/playbacktemplatedeps.doricolib` (grep `kKeySwitch`), with an exclusion group on every combination (grep `<exclusionGroup>1</exclusionGroup>`). Since 1.23.3 its keyswitches are opt-in: `kDefaultKsEnabled` is false in `plugins/O-MicrotonalSampler/Source/TechniqueDefaults.h`, so a fresh instance ignores Dorico keyswitches until Keyswitch Enabled is turned on (memory: `project_o_microtonalsampler_keyswitch_optin_default`). That default is deliberate and supersedes the older advice to default the gate on.

**Source:** (memory: `critical_dorico_keyswitch_routing`); (memory: `project_o_microtonalsampler_keyswitch_optin_default`); `plugins/O-MicrotonalSampler/CHANGELOG.md` (grep `## [1.23.3]`).

<a id="host-dorico-note-expression"></a>
### Dorico's per-note tuning reaches the plugin at note-on only

**Host and format:** Dorico, VST3 Note Expression (`kTuningTypeID`), through the suite's patched JUCE 8.0.15 VST3 wrapper and the `note-expression` module 1.1.2. Dorico microtonal playback passed its smoke tests on O-Lyrica, the module's reference plugin (memory: `project_o_lyrica_spike_reference`).

**Symptom:** a tuning that Dorico sends with the note-on plays correctly, but a Note Expression change for a note that started in an earlier block is dropped, and two sounding notes on one MIDI pitch share one tuning (memory: `pattern_note_expression_module_same_block_pitch_keyed`).

**Cause:** upstream JUCE drops Note Expression events and note ids when it converts VST3 events to MIDI. The suite's patch forwards the raw events to `VST3ClientExtensions::onVst3RawEvent` first; it lives in the override copies `vendored/JUCE-overrides/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp` and `vendored/JUCE-overrides/modules/juce_audio_processors_headless/utilities/juce_VST3ClientExtensions.h`, which differ from pristine JUCE 8.0.15 (grep `JUCE-NE-PATCH`). The module then keys its pending-tuning table by MIDI pitch (`modules/tuning/note-expression/cpp/NoteExpression.h`, grep `using PendingTuningTable`), maps note ids to pitches from the current block's note-ons only (`modules/tuning/note-expression/cpp/vst3/NoteExpression_VST3.cpp`, grep `noteIdToPitch`), and consumes each entry once at note-on (grep `exchange (0.0` in `NoteExpression.h`). Dorico sends a quarter-sharp C4 as pitch C#4 with a negative tuning offset, so correlation must go through the note id (`modules/tuning/note-expression/README.md`, grep `never by pitch`).

**What to do:** for note-on tuning, which is what Dorico playback needs, use the module as it is. A plugin that needs live mid-note changes, or per-note-id rather than per-pitch tuning, overrides `onVst3RawEvent`, calls the base, and copies each event into a fixed array it reads in the same block; clear that copy in `processBlockBypassed()` too (memory: `pattern_note_expression_module_same_block_pitch_keyed`).

**How to detect:** render-harness rows that change a note's tuning in a later block, and that play two note ids on one pitch, expose the module-table path (memory: `pattern_note_expression_module_same_block_pitch_keyed`).

**Open question:** how Dorico delivers microtonal playback to a plugin hosted as AU, which has no VST3 Note Expression, is open: `.planning/research/questions.md`, Q1. [UNVERIFIED] No Dorico experiment was run for this hub.

**Applies to:**

As of `1bf1f3da` (`2026-11-18`), from `git grep` over `plugins/` and `modules/`: the module row covers its consumers (O-Bassoon, O-Bells, O-Bowed, O-Contrabass, O-Formant, O-IntonationPad, O-Lyrica, O-MicrotonalSampler, O-Prism, O-Reed, O-Strata, O-Wind); a plugin row is an owner that adds the stamped path.

| Plugin / module | Status | Fixed in | Evidence |
|---|---|---|---|
| modules/tuning/note-expression | open | unrecorded | `modules/tuning/note-expression/cpp/NoteExpression.h` (grep `using PendingTuningTable`) |
| O-GranulatorInstrument | fixed | unrecorded | `plugins/O-GranulatorInstrument/Source/PluginProcessor.h` (grep `the stamped NE path`) |

The lint does not check this matrix; Phase 33's coverage audit is the next refresh.

Related: this path is compared with the per-note control of the stock and MPE synthesiser classes (what reaches a voice, and when) in [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md); CLAP's per-note tuning event, addressed by note id, is compared with it in [juce9-clap-evaluation](juce9-clap-evaluation.md), where no JUCE tag up to 9.0.6 ships a CLAP plugin format.

**Source:** (memory: `pattern_note_expression_module_same_block_pitch_keyed`); `modules/tuning/note-expression/cpp/vst3/NoteExpression_VST3.cpp` (grep `updatePendingFromEvents`); `vendored/JUCE-overrides/MANIFEST.txt`; `.planning/research/questions.md` (Q1).

<a id="host-dorico-playback-template"></a>
### Dorico ignores a standalone expression map; ship a Playback Template

**Host and format:** Dorico 6, VST3 plugins that ship Dorico configuration. Recorded 2026-04-26 (memory: `critical_dorico_distribution_mechanism`).

**Symptom:** a schema-valid `.doricoexpmap` file dropped into Dorico's user expression-map folder never appears in Dorico, and nothing is logged (memory: `critical_dorico_distribution_mechanism`).

**Cause:** Dorico's score library does not ingest standalone expression-map drop-ins, and its UI imports only `.doricolib` libraries and Cubase expression maps. A Playback Template bundles the plugin (by VST3 class id), channel assignment, embedded expression maps and microtonal routing into one importable artefact (memory: `critical_dorico_distribution_mechanism`).

**What to do:** ship a Playback Template (a template spec plus its `playbacktemplatedeps.doricolib`) or a `.doricolib` library. Keep the top-level microtonal fields in every expression-map definition, and bump a definition's version after editing it, because Dorico caches by entity id and version (memory: `critical_dorico_microtonal_top_level_fields`). After importing, apply the template to the project; loaded is not applied (see [host-dorico-keyswitch-routing](#host-dorico-keyswitch-routing)).

**How to detect:** Dorico's `application.log` shows "Loading Extra Library" when a library was read after a full restart, and "Applying playback template" when a template was applied (memory: `critical_dorico_microtonal_top_level_fields`; memory: `critical_dorico_keyswitch_routing`).

**Applies to:** as of `1bf1f3da` (`2026-11-18`), O-Contrabass and O-MicrotonalSampler ship a Playback Template (`plugins/O-Contrabass/Resources/dorico/PlaybackTemplateSpecs/O-Contrabass/playbacktemplatespec.xml`, `plugins/O-MicrotonalSampler/Resources/dorico/PlaybackTemplateSpecs/O-MicrotonalSampler/playbacktemplatespec.xml`), and the note-expression module ships a library for its consumers (`modules/tuning/note-expression/resources/library/Ouaricon-VST3-NoteExpression.doricolib`, grep `kVST3NoteExpression`). No tracked file is a standalone `.doricoexpmap`. The workaround is a shipped resource, not plugin code, so there is no matrix.

**Source:** (memory: `critical_dorico_distribution_mechanism`); `modules/tuning/note-expression/install-microtonal-suite.cmake.in`; `modules/tuning/note-expression/resources/README-microtonal-suite.txt`.

## Related traps (memory only)

Further host- and format-facing traps, cited by slug only; read the memory file for the detail.

- A bug seen in Logic but not offline or in the Standalone is usually a stale host instance (memory: `pattern_stale_host_instance_vs_offline_repro`).
- A retire queue that counts process calls never drains while the host stops calling the audio thread (memory: `pattern_generation_reaper_freezes_when_host_idles_audio_thread`).
- Dorico drops microtonal pitch to 12-TET when an expression map loses its top-level microtonal fields (memory: `critical_dorico_microtonal_top_level_fields`).
- The first `auval` after an install rescans the whole AU registry (memory: `pattern_cold_auval_after_install_rescans_registry`).
- `auval -a` aborts on the maintainer's machine; validate with a targeted `auval -v` (memory: `pattern_auval_a_sigabrt_native_instruments_tcc`).
- Engine state pushed only in the process call is lost when it changes while the host has the plugin bypassed (memory: `pattern_engine_state_synced_only_in_processblock_lost_when_bypassed`).
- A VST3 raw parameter value read back after a host write is JUCE's cached, unsnapped value (memory: `pattern_vst3_raw_value_is_cached_unsnapped_host_value_gate_roundtrip_on_decoded`).
- A plugin's session chunk inside a pedalboard VST3 raw state has its own framing (memory: `pattern_pedalboard_vst3_raw_state_framing`).
- Multichannel buffer order is channel-type bit order, not the initializer order or the CoreAudio order (memory: `critical_audiochannelset_is_a_bitset_not_an_order`).
- A multichannel plugin in the Standalone on a 3- to 7-channel interface keeps a wide layout over a narrow buffer (memory: `pattern_standalone_canonical_channelset_oob`).
- `auval`'s stereo-in, mono-out configuration hands a mono output bus a 2-channel buffer (memory: `pattern_stereo_in_mono_out_buffer_width_lies`).
- A host block larger than the prepared size overruns an oversampler (memory: `pattern_oversampler_overruns_on_oversized_host_block`); see [rt-oversampler-no-chunk](juce8-realtime-safety-traps.md#rt-oversampler-no-chunk).
- The install script builds only the VST3 and AU targets, so the Standalone can show an old UI (memory: `pattern_build_install_skips_standalone_stale_ui`).
