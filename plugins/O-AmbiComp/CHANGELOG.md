# O-AmbiComp Changelog

All notable changes to this plugin will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [0.9.1] - 2026-12-23

**AU only: switching host bypass on no longer drops 5 ms.** No parameter, preset, state-format or latency change. The VST3 renders as before.

### Fixed

- **Bypass on in the AU cut the sound for 5 ms.** Every switch-on was fully silent for the reported latency (221 / 240 / 480 samples at 44.1 / 48 / 96 kHz), then carried on correctly.
  - JUCE's AU wrapper calls `Reset()` itself when the host sets the bypass property to 1. `reset()` cleared the delay that the bypassed signal comes from.
  - The plugin now recognises that one call and leaves the engine running. The switch is the same 10 ms crossfade as the Bypass button and the VST3.
  - Stop, locate, bounce start and a re-initialise still start from silence, bypassed or not.
- **Side effect on bypass off in the AU.** The same reset also restarted the detector. It now runs on through the bypass, as with the Bypass button. After a short host bypass with the compressor working, the gain reduction therefore comes back up to 2.6 dB different from 0.9.0 (measured at 20:1 after 0.1 s of bypass) and meets it again within about half a second. After 3 s of bypass there is no difference.

### Known limit

- A host that turns the Bypass **parameter** on and resets the plugin right after it, on one thread and without rendering, looks exactly like the wrapper's own switch. The 5 ms in the delay are then kept, not cleared.

### Testing

- **New `tests/au_bypass_check.mm`** loads the installed AU, switches bypass mid-stream on 4, 9 and 16 channels, and makes 25 sequences of bypass and reset calls. 0.9.0 fails, 0.9.1 passes.
- **New P-AUBYP rows and fault 15 in the render harness** make the wrapper's calls on an AU-type instance.
