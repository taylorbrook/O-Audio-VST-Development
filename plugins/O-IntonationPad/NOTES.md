# O-IntonationPad Notes

## Status
- **Current Status:** 📦 Installed
- **Version:** 2.12.0
- **Type:** Synth (Wavetable Pad)

## Lifecycle Timeline

- **2026-12-22 (v2.12.0):** General review findings 2-7. Envelope runs at the host sample rate and keeps its release rate; DC and aliasing removed from the wavetables; pitch wheel works; position LFO and gain smoothing on a fixed 32-sample grid (render no longer depends on host buffer size); 5 ms fade on stolen voices; host blocks above the prepared size are split; `.kbm` reference frequency honoured, map size limited. New `O-IntonationPad-dsp-gate` (`tests/dsp-gate`). Finding 1 (doubled intervals of 12-note scales) is left alone by decision. Not yet listened to.
- **2026-11-25 (v2.11.4):** RT: alloc-free voice steal. `IntonationPadSynthesiser.h` (WtSynthesiser / BellsSynthesiser port) replaces the stock `juce::Synthesiser`, whose `findVoiceToSteal` malloc'd on every steal past 8 voices. New `O-IntonationPad-rt-gate`: 0 allocs over 94 steals (stock control 94), 3/3 stimuli bit-identical to stock. pluginval 10 + auval pass.
- **2026-09-27 (v2.11.0):** UI pass (review 260924-nho R4/R5): 27 `:root` colour tokens + 19 rgb triples (0 hex outside `:root`); the paper JPG washed to 0.5 over `--paper` and the shell to 0.25 so ink clears AA on the real ground; 9px floor (6px key labels, 7–8px chips/tables); 5 font stacks → bundled EB Garamond. Real-ground probe below-AA 138 → 6 (the bypassed-FX captions, WCAG-exempt inactive), measure-ui 164 → 6, <9px 159 → 0; check-ui-labels / check-i18n / fr+zh lint / auval pass. Knob JS untouched — R7 (keyboard/ARIA) deferred. No DSP change.
- **2026-08-02 (v2.8.4):** Fixed the Windows CI pluginval strictness-10 failure (Automation/Fuzz Inf/NaN): `EQProcessor::updateCoefficients` copied 6 RAW ArrayCoefficients values into the 5-slot NORMALISED `IIR::Coefficients` array → unstable EQ on any EQ param change. Now assigns via `Coefficients::operator=(std::array)` (normalises by a0, still allocation-free after prepare). Reproduced + verified locally with seeded pluginval. **O-Bells has the identical bug (3 sites) — pending.**
- **2026-08-02 (v2.8.3):** Windows CI fix — hoisted `SafePointer(this)` init-captures for MSVC. (Release run failed pluginval on the pre-existing EQ bug above; fixed in v2.8.4.)
- **2026-04-26 (v2.8.0):** Added VST3 Note Expression microtonal support for Dorico; adopted shared `note-expression` module.
- **2026-07-09 (v2.8.2):** Safe INFO-tier cleanup sweep (IN-01/02/04/05/07) — extracted silence-threshold constant, removed dead voice methods + 5 unused native functions, fixed the `tuning-panel.js` docstring, dropped an unused UI parameter. No behavior change; auval PASSED.
- **2026-07-08 (v2.8.1):** Resolved all Critical + Warning findings from the v2.8.0 deep code review (`CODE_REVIEW.md`) via `/improve-review`. See CHANGELOG for per-finding root causes.
  - **Audio-thread RT-safety:** wavetable bank generation (CR-01), EQ coefficient rebuilds (CR-04), and automatable tuning-param rebuilds (CR-05) all moved off the audio callback.
  - **WebView correctness:** knob readouts now skew-aware via `getScaledValue()` (CR-02); `keyRoot` rewired to a ComboBox relay (WR-02).
  - **Crash safety:** 5 FileChooser dialogs now use `SafePointer` + bare-return (CR-03).
  - **Preset determinism:** factory presets seed from defaults (CR-06); preset names sanitized for filesystem safety (WR-04).
  - **DSP correctness:** chord generation allocation-free (WR-01), delay lines sized for >96 kHz (WR-03), chord base note clamped (WR-05), NE-consistent fallback path (WR-06).
  - Built VST3 + AU, auval `aumu OuIP OuDv` PASSED (incl. 192 kHz render test).

## Known Issues

- **Fractional wavetable partials do not sound.** Sub-octaves (0.5, 0.25), fifths (1.5), inharmonic ratios and detuned pairs (1.003) in 14 of the 20 banks cannot exist in a single-cycle table, which repeats at f. Since v2.12.0 their DC and aliasing are gone, but the partials themselves are still silent. Making them sound changes most factory presets; owner decision pending.
- **First block after construction allocates** (one small `cachedEnabledDegrees` buffer per voice), as before v2.12.0.

Info-tier findings from `CODE_REVIEW.md` still open after the v2.8.2 sweep (opt-in, low/no priority):
- **IN-06:** `tuning_temperamentPreset` has no UI control — now formally **automation-only** (its dead WebView accessors were removed in v2.8.2 / IN-04). Add a dropdown later if UI control is wanted.
- **IN-09:** torn read of the frequency table during a concurrent rebuild — benign, and moot now that CR-05 moved rebuilds off the audio thread.
- **IN-10:** reverb pre-delay not cleared on 0↔N transition; `getActiveNotes` UI race — cosmetic/low priority.
- **IN-11:** `smoothedGainA/B` never flushed to zero — mitigated by `ScopedNoDenormals` (FTZ/DAZ).

Resolved: IN-01/02/04/05/07 (v2.8.2), IN-03 folded into CR-01 + IN-08 (v2.8.1), all CR/WR (v2.8.1).

## Additional Notes

Wavetable pad synth: dual morphing-wavetable oscillators driving up to 12 chord sub-voices per note, a full microtonal `TuningEngine` (Scala/KBM + built-in temperaments + VST3 Note Expression), a chorus→delay→EQ→reverb effects chain, 12 factory presets, and a WebView UI with a shared tuning panel.

- **Build:** `./scripts/build-and-install.sh O-IntonationPad`
- **Validate (macOS):** `auval -v aumu OuIP OuDv` (dev branding) / `auval -v aumu OuIP OuAu` (release)
- **Install locations:** `~/Library/Audio/Plug-Ins/VST3/`, `~/Library/Audio/Plug-Ins/Components/`
