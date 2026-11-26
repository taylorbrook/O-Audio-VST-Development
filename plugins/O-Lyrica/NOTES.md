# O-Lyrica Notes

## Status
- **Current Status:** 📦 Installed
- **Version:** 2.6.8
- **Type:** Synth (Physical Modeling Harp)

## Lifecycle Timeline

- **2026-04-24 (v2.3.0):** Adopted the shared `note-expression` module (VST3 Note Expression for
  Dorico microtonal playback); O-Lyrica is the reference consumer. Spike diagnostic code stripped.
- **2026-07-08 (v2.3.1):** Resolved the Critical + Warning findings (plus defense-in-depth Info
  riders) from the v2.3.0 deep code review (`CODE_REVIEW.md`) via `/improve-review`:
  - **CR-01** WebView `launchAsync` UAF → `SafePointer` + bare-`return` on all 7 file dialogs.
  - **CR-02** `loadEmbeddedTuning` dropped the period → all 24 library tunings mistuned; now appends
    `tuning->period`.
  - **CR-03…CR-06** audio-thread heap allocs on IIR coefficient rebuilds (EQ / BodyResonance /
    SympatheticResonance / PluckExciter) → `ArrayCoefficients` `operator=` into pre-seeded buffers.
  - **CR-07** `StringMaterial::name` `juce::String` off the render path (member removed).
  - **WR-01…WR-04** sample-rate stability (Nyquist cutoff clamp, waveguide finite guard + validated
    `trigger()` frequency, rail-delay floor, HF-correct delay buffer).
  - **WR-05** `sympatheticQ` factory values skew-corrected (`sqrt(old)`).
  - **WR-06** `stringCrosstalk` documented as intentionally hidden (see Known Limitations).
  - **WR-07 / WR-08** double-click reset (new `getParameterDefaults` native fn) + skew-aware knob
    readouts (`getScaledValue()`).
  - **WR-09…WR-12** cached-pointer discipline, reused MIDI buffer, on-screen-keyboard thread race,
    voice `ScopedNoDenormals`.
  - **IN-01/02/03/06/07/09** NaN guards, integrator bound, per-block hoist, EQ cache reset, acquire
    ordering.
- **2026-07-09 (v2.3.2):** Cleanup sweep closing the 12 remaining Info findings from the v2.3.0
  code review — all findings now resolved or documented:
  - **IN-04** `setFrequency` clamps instead of silently skipping out-of-range glissando targets.
  - **IN-05** glissando string-model updates decimated to every 8 samples (controller still
    advances per sample; timing unchanged).
  - **IN-08** `isRestoringState` guard extended to all four audio-thread tuning-engine mutators.
  - **IN-10** stiffness group-delay math unified into static `StiffnessFilter` helpers (was a
    hand-synced duplicate in `WaveguideString`).
  - **IN-11/12** dead `currentVelocity` / `pluckVelocity` members removed.
  - **IN-13** orphaned `Resources/ui/css/styles.css` deleted.
  - **IN-14** five never-called native functions removed.
  - **IN-16** embedded-tuning JSON now serialized via `juce::JSON` (proper escaping).
  - **IN-15/17/18** documented as intentional (temperamentPreset unbound; tonic rotation-vs-
    transposition split) / stale effects-chain comment corrected.
- **2026-09-26 (v2.6.0):** UI pass (review 260924-nho R4/R5):
  - 142 hex literals became `:root` tokens.
  - A `--paper` wash at 0.40 over `paper1.jpg`, with AA inks.
  - 9px floor.
  - Bundled EB Garamond (`modules/ui/eb-garamond`); five font stacks became one.
  - Results: census below-AA 356/387 → 6/387 (only bypassed Chorus knobs); pixel probe 0 on
    active text; `check-ui-labels` green; `auval` pass. No DSP change.
  - R7 (keyboard/ARIA on the Effects-tab SVG knobs) deferred.
- **2026-10-26 (v2.6.4):** Glissando state restore. Custom degree mask is now bound to its scale
  size and reset only by the processor on a real size change (the editor used to wipe it on open
  with non-12 tunings); the page re-reads the mask after restores/preset loads; the mask rides
  presets; the stale `<CustomState>` child is removed after `setStateFromXml` (2nd-reopen tuning
  loss). Gate: `tests/state-roundtrip/two_reopen.py` (pedalboard, installed VST3) 10/10;
  `auval` pass.
- **2026-10-27 (v2.6.5):** Tuning mode saved from the APVTS param (was the engine copy, stale while
  bypassed / before the first block). A restored `tuningMode` param now outranks the CustomState copy,
  healing sessions/presets saved stale by <= 2.6.4.
- **2026-10-27 (v2.6.6):** Free/Scale-Locked toggle exclusion moved from `parameterChanged()` to the
  page click handler. The nested partner write ran inside the VST3 wrapper's `inParameterChangedCallback`
  scope on host-originated changes and was never reported (host kept a stale value; pluginval
  state-restore seeds 0x69c6be7 / 0x2ed10e1). Toggles are now independent; Scale-Locked wins when both on.
- **2026-11-25 (v2.6.8):** RT: alloc-free voice steal. `Source/LyricaSynthesiser.h` (WtSynthesiser /
  BellsSynthesiser port) replaces the stock `juce::Synthesiser`, whose `findVoiceToSteal` malloc'd on
  every steal past 32 voices. New `O-Lyrica-rt-gate`: 0 allocs over 152 steals (stock control 456),
  ported pick == stock pick on 152/152 steals. pluginval 10 + auval pass.

## Known Issues / Limitations

- **`stringCrosstalk` has no UI control (by design).** It is a real, audible parameter (adjacent-string
  soundboard coupling, default 0.2) driven exclusively by factory/user presets and host automation.
  It is intentionally kept off the editor panel; the absence of a knob is not a bug (WR-06). Removing
  it would be a breaking state-format change.
- **v2.3.1 changed the sound of all 48 factory presets' sympathetic resonance (WR-05).** Sharpness was
  previously pinned near the minimum (Q≈0.13) for every preset due to a skew mismatch; presets now
  reach their intended Q (≈0.7–3.7 spread). An audition pass is recommended to confirm taste.
- **`temperamentPreset` is deliberately unbound (IN-15).** The UI drives it through the
  `setTemperamentPreset` native fn (which also mutates the TuningEngine); host automation of the
  param moves the value but does not retune the engine or the UI dropdown. Binding an attachment
  would let automation fight the engine's custom-scale state (e.g. override a loaded .scl).
- **Tonic behaves differently between mapping paths (IN-17, intentional since v1.13.0).** KBM
  path = modal rotation; default linear path = transposition (anchor shift to 60 + tonic). Tonic
  is clamped 0-11, so scales with more than 12 degrees can only take the first 12 as tonic.
- **`auval` "Meta Param Flag" assertion — RESOLVED in 2.5.1.** It was never a benign warning: from
  v1.30.0 until 2.5.1 `auval -v aumu OLyr OuDv` ended `AU VALIDATION FAILED` on a hard `* * FAIL`
  in the parameter-stability sweep (ParameterID 1275870432 = `freeToggle`). Cause: the intentional
  `freeToggle`/`scaleToggle` mutual exclusion in `parameterChanged()` writes one toggle when the
  host moves the other, so auval saw a parameter change behind its back. Fix: both toggles are now
  declared as meta parameters, which is how the AU wrapper tells the host a parameter changes other
  parameters. Keep that attribute on both if either toggle declaration is ever touched — the mutual
  exclusion is intentional and stays.

## Additional Notes

- Physical-modeling harp: digital-waveguide string with stiffness/dispersion allpass chain, plucked
  comb-filter excitation, string-material morphing, 5-mode body resonator, sympathetic-string feedback
  bank, EQ/reverb/delay/chorus, Scala/KBM microtonal tuning (VST3 Note Expression — O-Lyrica is the
  project's validated NE reference/spike), glissando controller, self-contained WebView UI.
- **Build:** target name is `OLyrica` (folder is `O-Lyrica`); build `OLyrica_VST3` / `OLyrica_AU`.
  `./scripts/build-and-install.sh O-Lyrica` WORKS — the script resolves the CMake target from
  CMakeLists.txt rather than from the folder name, and logs `CMake target: OLyrica (targets
  OLyrica_VST3, OLyrica_AU)`. (Verified 2026-09-06 during 2.5.1. This note previously claimed the
  script failed with `unknown target 'O-Lyrica_VST3'`; that was stale — the script gained target
  resolution since.) Building the `OLyrica_*` targets directly still works as a fallback, but the
  script also does the AU cache clear and the dual-variant sweep that CLAUDE.md requires.
- **AU triple:** `aumu OLyr <mfr>` (dev builds: manufacturer `OuDv`).
