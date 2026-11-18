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
- Logic caches an AU's I/O configuration per plugin version; a new bus needs a version bump, not a cache clear. See [host-logic-au-io-config-cache](#host-logic-au-io-config-cache).

## Where each quirk was observed

Each host cell reads `observed` (memory or shipped code records the behaviour in that host), `not tested` (nobody checked) or `n/a` (the format does not apply). Nothing here is claimed for a host or host version that is not recorded; a host update that changes a behaviour needs a new observation, not an edit from memory.

| Entry | Logic AU | Dorico VST3 | any VST3 host | any AU host |
|---|---|---|---|---|
| [host-vst3-nested-param-write](#host-vst3-nested-param-write) | n/a | not tested | observed | n/a |
| [host-logic-named-surround-formats](#host-logic-named-surround-formats) | observed | not tested | not tested | not tested |
| [host-logic-7-1-device-order](#host-logic-7-1-device-order) | observed | not tested | not tested | not tested |
| [host-au-unrouted-sidechain-silence](#host-au-unrouted-sidechain-silence) | observed | n/a | n/a | not tested |
| [host-bypass-sidechain-leak](#host-bypass-sidechain-leak) | not tested | not tested | not tested | not tested |
| [host-logic-au-io-config-cache](#host-logic-au-io-config-cache) | observed | n/a | n/a | not tested |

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

**Cause:** the plugin writes a JUCE buffer in channel-type bit order; `AudioChannelSet::create7point1` in `modules/juce_audio_basics/buffers/juce_AudioChannelSet.cpp` is L R C LFE Lss Rss Lrs Rrs. Logic's device order for that set is `kAudioChannelLayoutTag_Emagic_Default_7_1` (L R Lrs Rrs C LFE Lss Rss), and the host, not the plugin, decides which physical output each channel lands on. A bounce follows the file's layout tag, which is a third order (memory: `critical_juce_buffer_order_vs_logic_device_order`).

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

**What to do:** keep the bus checks as a prerequisite, then decide on signal presence: probe the key buffer's magnitude once while External is selected and latch the result one way, so quiet passages do not flip the detector source; re-arm in `prepareToPlay()` and when the source returns to Internal (memory: `critical_au_hands_unrouted_sidechain_silence`).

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
