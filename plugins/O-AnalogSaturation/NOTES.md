# O-AnalogSaturation Notes

## Status
- **Current Status:** 📦 Installed
- **Version:** 2.0.5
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
- **2026-12-08 (v2.0.0):** Circuit-level models (complete Jiles-Atherton MAGNETIC, Koren 12AX7 TUBE, flux-domain TRANSFORMER, Shockley DIODE clipper); ULTRA 8x QUALITY tier; render harness at 70 gates with v1.9.0 baselines. Built and installed; listening pass passed 2026-12-08, no voicing changes
- **2026-12-09 (v2.0.1):** Dial restyle, looks only: fluted wheat rim, smooth cap, ink index line, dot scale on both dials; body no longer rotates (fixed lighting); DRIVE cap 34 px
- **2026-12-09 (v2.0.2):** VU meter restyle, looks only: fan-shaped cream window under a leaf outline (no plate), dot scale with rust above 0, dark-leaf hairline needle, dial-cap hub
- **2026-12-09 (v2.0.3):** Larger bottom row, looks only: DRIVE dial 50 px (was 34), QUALITY / AUTOGAIN buttons 32 px tall with 11 px lettering, captions 10 px, lower rule moved up 20 px
- **2026-12-10 (v2.0.4):** Dials drawn by the shared fluted-dial module, no visible change
- **2026-12-22 (v2.0.5):** AUTOGAIN onset gain (held in silence, then measured from the note itself), latency-matched host bypass; `tests/onset-bypass-gate`. Not yet listened to

## Features

### Saturation Models
1. **MAGNETIC** - Complete Jiles-Atherton tape hysteresis (implicit solve), 80 Hz head bump, 12 kHz roll-off
2. **TUBE** - Koren 12AX7 common-cathode stage (grid conduction, Miller roll-off, coupled output)
3. **TRANSFORMER** - tanh driver into a flux-domain core (lows saturate first), 8 kHz HF sheen
4. **DIODE** - Solved antiparallel diode clipper (series R, shunt C)

### Controls
- **Intensity** (0-100%) - Dry/wet mix with drive scaling (20 ms ramp; double-click = 50%, Shift = fine, wheel, arrow/Page/Home/End keys)
- **Drive** (0 to +36 dB) - Extra gain into the model, wet path only; same gestures as Intensity
- **Model** - Select saturation type (4 options)
- **Quality** - Oversampling: LOW (1x), MID (2x), HIGH (4x), ULTRA (8x)
- **Autogain** - Automatic output level compensation (one gain for all channels since v1.9.0)

### UI
- Vintage botanical WebView interface
- Paper texture background
- Snake illustration (changes per model, opacity tied to intensity)
- Dual VU meters with green-to-red gradient needles (peak-hold between UI ticks; needle registered to the printed scale since v1.7.0)

## Known Issues

- v2.0.0 was confirmed by ear on 2026-12-08 with no voicing changes. The LOW-tier top octave on TUBE / DIODE is not pre-warped (accepted). Voicing values that are one-line changes if a later pass asks for them: TRANSFORMER saturation frequency (120 Hz), DIODE capacitor (4.7 nF), TUBE cathode capacitor (22 uF).
- AUTOGAIN onsets are corrected after silence below -100 dBFS peak lasting 0.1 s. Over a steady noise floor (tested at -96 dBFS) there is no silence to detect, so an onset there still starts up to about 6 dB off, as in 2.0.4.
- AUTOGAIN settles up to 0.55 dB lower at 32-sample host blocks than at 1024 (envelope of per-block RMS; same in 2.0.4).
- TUBE at DRIVE 30: the first 10 ms of an onset under AUTOGAIN is 0.8 dB under the input level; within 0.15 dB after that.
- Drawn QUALITY automation from v1.9.0 and earlier lands on a different tier (four choices instead of three). Saved state is unaffected.
- The MODEL and QUALITY tooltips are unreviewed in French (`reviewed: false`) and machine draft in Chinese (`reviewed: 'mt'`).
- The two Chinese DRIVE strings are machine draft (`reviewed: 'mt'`), not yet back-translated.

## Installation Locations

- **AU:** `~/Library/Audio/Plug-Ins/Components/O-AnalogSaturation.component`
- **VST3:** `~/Library/Audio/Plug-Ins/VST3/O-AnalogSaturation.vst3`

## Git Tags

- `v1.0.0-OuariconSaturationModeling` - Original release
- `v1.1.0-O-AnalogSaturation` - Renamed release
