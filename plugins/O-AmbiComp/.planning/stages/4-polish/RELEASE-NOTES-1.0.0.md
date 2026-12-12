# O-AmbiComp 1.0.0 — release notes (prepared text)

For the changes prompt of `/publish O-AmbiComp --version major`. The figures are from the gated 0.9.0 build (2026-12-11); 1.0.0 differs from it by the version line only and is built by CI.

---

**First release. An ambisonic bus compressor and true-peak limiter for AmbiX (ACN / SN3D) tracks, orders 1 to 7.**

### Added

- **One gain for the whole sound field.** The compressor and the limiter each apply a single gain to every channel, so the spatial image does not move when they work. Measured: rotating the input and rotating the output differ by at most 4.6e-07 of the signal, at every order and for every factory preset.
- **Orders 1 to 7** (4, 9, 16, 25, 36, 49 or 64 channels), in = out. VST3 follows the track's channel count. The Audio Unit offers 4, 9 and 16 channels; in Logic it loads on a Quad surround channel strip (first order).
- **Compressor:** Threshold, Ratio, Attack, Release, Knee, Makeup, Auto Makeup, Mix. RMS or Peak detection.
- **Detector options:** Field energy or Omni (W); detector order from Auto (the track's order) down to 1; sidechain high-pass and low-pass; SC Listen to hear what the detector hears.
- **True-peak limiter** with Ceiling and Lookahead (1.5 to 5 ms). The plugin reports a fixed 5 ms of latency whatever the Lookahead setting.
- **Display:** level in and out, compressor and limiter gain reduction, the transfer curve with a live dot, and ten seconds of gain-reduction history.
- **Nine factory presets:** Default, Field Gentle, Field Firm, Bed Glue, Parallel, Ceiling Only, Omni Detector, Low-Order Detector, Peak Catch. Preset names are shown in the interface language.
- **Interface in English, French and Chinese (Simplified)**, with hover help.

### Notes

- **Ceiling.** The limiter measures true peak by 4× oversampling and holds the Ceiling within 0.01 dB on that measure. A meter that oversamples 16× can read up to about 0.45 dB above the Ceiling. Leave that margin if a delivery spec is checked with such a meter.
- **SC Listen is not limited.** It is an audition of the detector signal; turn it off before printing.
- **Presets leave Makeup, Bypass and SC Listen alone.** Loading a preset does not change them, and they are not saved in a preset. No factory preset switches Auto Makeup on.
- **Saving a preset** under the name of a factory preset is refused.
- **Processing load:** about 2.9 % of one core at 64 channels, 48 kHz (Apple M4 Max), everything on.
- **Listening tests** used real recordings at orders 1, 3 and 4 (Karinding FOA, CC BY 4.0; IEM / sonible Ambient Scene Database, Public Domain Mark; EigenScape, CC BY 4.0). No openly licensed recording above fourth order was found; orders 5 to 7 were tested with synthetic scenes.
- **Windows:** [fill from T20 — validate-only run: Windows build and pluginval 10].
- **French and Chinese:** [fill after the verify session — French reviewed by the developer; Chinese is machine translation].
