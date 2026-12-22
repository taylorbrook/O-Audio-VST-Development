# O-Bass Notes

## Status
- **Current Status:** 📦 Installed
- **Version:** 1.10.0
- **Type:** Audio Effect (Bass Enhancer)

## Lifecycle Timeline

- **2026-12-22 (v1.10.0):** DSP review O-Bass-1 to O-Bass-5. Output is input + harmonics (exact null in bypass and at Enhance 0 %); FIR path removed, so both `latency_mode` choices sound the same; mono harmonics +6 dB; oversized-block and mono crashes fixed; only 1->1 and 2->2 layouts. `tests/signal-gate` and `tests/block-gate` added. Open: listening check, re-voice factory presets.
- **2026-12-12 (v1.9.0):** Enhance rebuilt. Envelope-normalised Chebyshev generator (T2/T3/T4, level-independent), harmonics band-passed crossover to 5x crossover and added on top; low band left stereo and unsaturated; Enhance 0 % is a true null. Root cause of the weak effect: the old wet path carried an inverted fundamental that cancelled the note. `tests/enhance-gate` added. Open: re-voice factory presets; High Fidelity low-band delay.
- **2026-11-02 (v1.8.4):** Moved to the preset-manager module 1.1.0 (`ouaricon_add_module`); local header and JS removed. `tests/preset-gate/gate.py` compares preset and state outcomes with the 1.8.3 header. Factory bank now has a version sentinel. An old `Aggressive Colored.json` can remain in existing banks; it is not in the factory table.
- **2026-09-26 (v1.8.0):** UI pass, design review 260924-nho Phase C (R4/R5). `:root` palette
  tokens, 0 hex outside `:root` (was 133); text on the bare paper image is `--ink`, state fills opaque
  and pre-composited, `--paper-opacity` 0.85 over `--bg-paper`; 9px floor already met; bundled EB
  Garamond by direct embed (OUT / LIMIT pins re-taken for the face). Image probe 12/22 -> 0/22 below
  AA (en/fr/zh-Hans, min 2.76 -> 5.57); census 15/22 -> 0/22; check-ui-labels + check-i18n pass.
  Knob JS untouched (R7 open). No DSP change.
- **2026-07-08 (v1.3.3):** Resolved v1.3.2 deep code-review Critical + Warning findings — CR-01 (SafePointer-guarded the FileChooser launchAsync completions, bare-return on teardown), WR-01 (factory `crossover_freq` now authored in Hz + `convertTo0to1` so the 0.5 skew is honoured), WR-02 (`latency_mode` now applied live in `processBlock` via RT-safe atomic `setMode`), WR-03 (`applyPresetJson` resets all params to default before applying — inlined preset-manager v1.0.3 fix). Build + auval PASS.
- **2026-01-28 (v1.2.1):** Increased harmonic coefficients for more dramatic bass enhancement effect
- **2026-01-28 (v1.2.0):** Code quality cleanup - removed unused code (harmonicWeights, StereoMode::MatchOriginal, envelope followers, lookahead), extracted magic numbers to constants, added documentation for disabled features
- **2026-01-27 (v1.1.1):** Performance optimizations - IIR updates every 16 samples, debug-only buffer checks
- **2026-01-27 (v1.1.0):** Removed Colored mode, fixed dead code paths, restored limit indicator
- **2026-01-27 (v1.0.2):** Renamed from OBass to O-Bass (matches Ouaricon naming convention)
- **2026-01-27 (v1.0.1):** Fixed Logic Pro crash - buffer size validation in CleanModeProcessor, HarmonicGenerator, PitchTracker
- **2026-01-27 (v1.0.0):** Registered in PLUGINS.md, initial release

## Description

Bass enhancement plugin with crossover filtering and Chebyshev harmonic generation. Features:
- Crossover filter that picks the low band for the harmonics
- Level-independent harmonic generation from the mono sum of the low band (2nd, 3rd, 4th harmonics), added on top of the untouched signal
- WebView-based UI with preset management

## DSP Components

- **CrossoverFilter** - Linkwitz-Riley lowpass that feeds the generator; the dry signal does not pass through it
- **MonoSummer** - Mono sum of the low band, the generator input
- **CleanModeProcessor** - Wraps the generator; maps Enhance to harmonic gain
- **HarmonicGenerator** - Envelope-normalised Chebyshev shaper (T2, T3, T4) with a crossover-tracking band-pass
- **EnvelopeFollower** - (Reserved for future use)
- **PitchTracker** - (Reserved for future use - disabled due to RT performance)

## Parameters

- Enhance amount
- Crossover frequency
- Output gain
- Latency mode (Low Latency / High Fidelity) - no audible effect since v1.10.0; kept for sessions and automation

## Known Issues / Limitations

- **Deferred code-review Info findings (v1.3.2 review, opt-in):** IN-01 (dead
  `calculateHighBandEnergy` path over partly-stale tail samples), IN-02 (factory presets
  rewritten on every construction — NOT the v1.0.3 `.factory-version` sentinel; only the
  v1.0.3 `applyPresetJson` reset was inlined), IN-03 (per-sample `getSample`/`setSample` in
  output-gain + IIR loops), IN-04 (JS knob readout hardcodes ranges instead of
  `getScaledValue()`), IN-05 (Bypass isn't a true passthrough; two registered native fns
  unused). None affect correctness of the shipped paths.

## Additional Notes

- Uses WebView UI with botanical/paper aesthetic
- Includes Ouaricon preset manager
- Built with JUCE 8
