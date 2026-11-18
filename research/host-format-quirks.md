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

- In a JUCE VST3 plugin, a parameter written from inside a host-originated `parameterChanged()` never reaches the host; write partners from the page or re-send them from an async callback. See [host-vst3-nested-param-write](#host-vst3-nested-param-write).

## Where each quirk was observed

Each host cell reads `observed` (memory or shipped code records the behaviour in that host), `not tested` (nobody checked) or `n/a` (the format does not apply). Nothing here is claimed for a host or host version that is not recorded; a host update that changes a behaviour needs a new observation, not an edit from memory.

| Entry | Logic AU | Dorico VST3 | any VST3 host | any AU host |
|---|---|---|---|---|
| [host-vst3-nested-param-write](#host-vst3-nested-param-write) | n/a | not tested | observed | n/a |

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
