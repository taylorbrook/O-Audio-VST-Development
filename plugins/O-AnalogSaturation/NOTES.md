# O-AnalogSaturation Notes

## Status
- **Current Status:** 📦 Installed
- **Version:** 1.9.0
- **Type:** Audio Effect (Saturation)

## Lifecycle Timeline

- **2026-01-09:** Creative brief and UI mockup created
- **2026-01-09 (Stage 1-3):** Full implementation completed
- **2026-01-09 (v1.0.0):** First release - VST3 and AU installed
- **2026-01-14 (v1.0.1):** Fixed snake PNG opacity - now transitions smoothly with knob, no snap-back on release
- **2026-01-24 (v1.1.0):** Renamed from OuariconSaturationModeling to O-AnalogSaturation
- **2026-09-30 (v1.7.0):** Code review pass — oversize-block overrun fixed, HIGH dry/wet half-sample alignment, INTENSITY smoothing, MODEL crossfade, QUALITY duck, VU scale registration, host gestures, knob keyboard/ARIA
- **2026-09-30 (v1.8.0):** INTENSITY pushes harder — 0–50% unchanged, drive curve bends up above 50% to 2× the old extra drive at 100%
- **2026-12-08 (v1.9.0):** DRIVE dial (0 to +36 dB into the model); wet-path DC blocker (TUBE offset, MAGNETIC remanence); AUTOGAIN linked across channels; DIODE ceiling at 1.5; render harness with v1.8.3 baseline

## Features

### Saturation Models
1. **MAGNETIC** - Jiles-Atherton tape hysteresis simulation
2. **TUBE** - Asymmetric soft saturation (12AX7 character)
3. **TRANSFORMER** - Core saturation with 60Hz LF bump and 8kHz HF sheen
4. **DIODE** - Symmetric soft clipping waveshaper

### Controls
- **Intensity** (0-100%) - Dry/wet mix with drive scaling (20 ms ramp; double-click = 50%, Shift = fine, wheel, arrow/Page/Home/End keys)
- **Drive** (0 to +36 dB) - Extra gain into the model, wet path only; same gestures as Intensity
- **Model** - Select saturation type (4 options)
- **Quality** - Oversampling: LOW (1x), MID (2x), HIGH (4x)
- **Autogain** - Automatic output level compensation (one gain for all channels since v1.9.0)

### UI
- Vintage botanical WebView interface
- Paper texture background
- Snake illustration (changes per model, opacity tied to intensity)
- Dual VU meters with green-to-red gradient needles (peak-hold between UI ticks; needle registered to the printed scale since v1.7.0)

## Known Issues

- MAGNETIC's Jiles-Atherton integrator is forward Euler behind clamps and its equation is incomplete; TRANSFORMER, TUBE and DIODE are static curves. Circuit-level replacements are planned for v2.0.0.
- No 8x QUALITY tier (deferred to v2.0.0: a fourth choice would remap QUALITY automation).
- The two Chinese DRIVE strings are machine draft (`reviewed: 'mt'`), not yet back-translated.

## Installation Locations

- **AU:** `~/Library/Audio/Plug-Ins/Components/O-AnalogSaturation.component`
- **VST3:** `~/Library/Audio/Plug-Ins/VST3/O-AnalogSaturation.vst3`

## Git Tags

- `v1.0.0-OuariconSaturationModeling` - Original release
- `v1.1.0-O-AnalogSaturation` - Renamed release
