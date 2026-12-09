# Context: Circuit-Level Saturation Models

**Plugin:** O-AnalogSaturation
**Milestone:** circuit-level-models
**Created:** 2026-12-08
**Phase:** Discuss

---

## Original Request

> `/improve-milestone O-AnalogSaturation circuit-level models`

Planned in STATUS.md at v1.9.0: "v2.0.0 circuit-level models (TRANSFORMER
flux-domain, DIODE circuit solve, full Jiles-Atherton MAGNETIC, Koren TUBE)".

---

## Requirements Gathered

### Core Requirements

1. **MAGNETIC: full Jiles-Atherton hysteresis**
   - Description: Replace the current integrator (forward Euler behind a
     per-sample deltaH clamp, incomplete equation) with the complete J-A
     differential equation and a stable solver. The clamp must not be what keeps
     it stable.
   - Acceptance criteria: stable and finite at +36 dB DRIVE, 100 % INTENSITY, at
     every QUALITY tier and sample rate; no deltaH clamp shaping the audio;
     result consistent across QUALITY tiers and host block sizes.

2. **TUBE: Koren triode stage**
   - Description: Replace the static asymmetric curve with a Koren-equation
     triode (12AX7 character) solved as a circuit stage (plate load, cathode,
     grid conduction).
   - Acceptance criteria: even-harmonic asymmetry comes from the circuit, not an
     added x² term; DC handled by the circuit's coupling and/or the existing
     wet DC blocker (0.00000 residual in the harness, as in v1.9.0).

3. **TRANSFORMER: flux-domain core**
   - Description: Replace `0.8 * tanh(x / 0.8)` with a model that saturates on
     flux (the integral of the input voltage), so low frequencies saturate
     earlier than highs.
   - Acceptance criteria: THD at a fixed level rises as frequency falls
     (measured, e.g. 40 Hz vs 1 kHz); no DC drift from the integrator.

4. **DIODE: circuit solve**
   - Description: Replace `x / (1 + |x|)^0.7` plus the v1.9.0 tanh ceiling with a
     solved diode-clipper circuit (Shockley diodes, series R, shunt C).
   - Acceptance criteria: the ceiling is a property of the circuit (no bolted-on
     limiter); bounded output at +36 dB DRIVE.

5. **8x QUALITY tier**
   - Description: QUALITY becomes LOW / MID / HIGH / ULTRA (1x / 2x / 4x / 8x).
     Saved sessions keep their tier by index.
   - Acceptance criteria: a v1.9.0 session saved at LOW, MID or HIGH reopens at
     the same tier; latency reported correctly for ULTRA; dry/wet stays aligned;
     oversized host blocks stay safe (v1.7.0 behaviour).

6. **Calibration against v1.9.0**
   - Description: Each model lands near v1.9.0 in level and distortion amount at
     the same INTENSITY / DRIVE, so existing sessions change character, not
     gain staging.
   - Acceptance criteria: at the 50 % INTENSITY default, RMS within about 1 dB of
     the v1.9.0 harness table and THD in a similar band, per model. The exact
     tolerance and the THD band are set in research from the v1.9.0 table.

7. **Tone filters: circuit where it arises, otherwise keep**
   - Description: Where the new circuit produces the frequency behaviour itself
     (transformer LF from flux, tube coupling / Miller roll-off, diode clipper
     RC), the matching fixed filter goes. Tape head bump (80 Hz) and HF roll-off
     (12 kHz) stay as filters.
   - Acceptance criteria: research lists, per filter, removed or kept with the
     reason; no filter doubles an effect the circuit already produces.

### Scope Boundaries

**In scope:**
- All four models rewritten in one release (v2.0.0)
- Fourth QUALITY choice (8x) with state migration
- Render-harness gates for the new models, with the v1.9.0 table as reference
- CHANGELOG / NOTES / parameter-spec updates; tooltip and i18n copy only where
  QUALITY gains a choice or model descriptions change

**Out of scope:**
- New panel controls: the five stay (INTENSITY, DRIVE, MODEL, QUALITY,
  AUTOGAIN). Circuit values are fixed and voiced internally.
- A legacy/classic switch or keeping the v1.9 curves as extra MODEL choices
- Comparison against an offline reference solver (SPICE-style)
- Layout or artwork changes beyond the QUALITY selector gaining one choice
- Release tag (only `/publish` tags)

---

## User Preferences

### Interaction Style
- [x] Real-time parameter response
- [ ] Preset-based switching
- [x] Automation-friendly

### Quality Priorities
1. Model accuracy over CPU, within a bound: converged Newton solves with a
   fixed iteration cap, about 3 to 5x the v1.9.0 cost at HIGH, measured in the
   harness
2. Stability at every setting (no NaN, no runaway, bounded output)
3. Level continuity with v1.9.0

### Breaking Changes
- [x] OK to break existing sound: sessions load with the same settings and
      render differently (MAJOR, v2.0.0)
- [x] Must maintain state compatibility: parameter IDs, MODEL order and saved
      QUALITY tier
- [ ] Must maintain automation compatibility: accepted exception, drawn
      QUALITY automation lanes shift when the fourth choice is added

---

## Plugin Context

### Current State
- **Version:** 1.9.0 (Installed, confirmed in DAW 2026-12-08; last tagged v1.8.3)
- **Stage:** 4 of 4, complete
- **Last change:** DRIVE dial, wet-path 5 Hz DC blocker, linked AUTOGAIN, DIODE
  ceiling, render harness with v1.8.3 baseline

### Relevant Existing Features
- Per-sample model functions `processDiodeSample`, `processTransformerSample`,
  `processTubeSample`, `processMagneticSample` in `Source/PluginProcessor.cpp`,
  called inside the oversampled wet path (`processWet`)
- Drive per model: `(1 + driveCurve(intensity) * <MODEL>_DRIVE_RANGE) * driveGain`
- Tone filters run inside the oversampled path with per-QUALITY coefficient
  sets (`applyQualityToneCoeffs`, 3-entry arrays that become 4)
- Oversampling: JUCE `Oversampling<float>`, half-band FIR equiripple, MID 2x and
  HIGH 4x; dry copy delayed to match; latency pushed off the audio thread
- MODEL change crossfades; QUALITY change ducks and waits out the new latency
- Wet-path DC blocker at base rate; AUTOGAIN from summed channel power
- Render harness `tests/render-harness/` (19 gates) and `baseline-v1.8.3.tsv`

### Known Limitations
- MAGNETIC: forward Euler behind clamps, incomplete equation
  (`MAGNETIC_DELTAH_CLAMP_BASE` scaled by oversampling factor)
- TRANSFORMER, TUBE, DIODE are memoryless curves
- JUCE 4x FIR oversampler latency is fractional (59.5); 8x needs the same
  treatment, and a new v1.9.0 baseline table must be captured before the models
  change
- Model state (flux, capacitor voltages, magnetisation) must reset on
  `reset()`, on MODEL crossfade entry and on QUALITY change without clicks
- AUTOGAIN and the DIODE ceiling gate were tuned to the v1.9 curves

---

## Questions Answered

**Q1: What happens to sessions saved with v1.9 and earlier?**
> Replace in place. Same MODEL names and IDs, new circuit models, v2.0.0.

**Q2: Which models does this milestone rewrite?**
> All four.

**Q3: New panel controls?**
> Keep the five.

**Q4: Add the 8x QUALITY tier?**
> Add 8x, migrate state.

**Q5: How closely matched to v1.9?**
> Match level and THD band at the same settings; harmonic character is free.

**Q6: Fixed tone filters?**
> Circuit where it arises, else keep.

**Q7: CPU ceiling?**
> Accuracy first, bounded.

**Q8: How is it judged done?**
> Harness gates plus a listening pass by Taylor in the DAW before the version
> is committed.

---

## Success Criteria

The improvement is successful when:

1. [ ] All four models are circuit-level as described above; no static
       waveshaper or stability clamp remains in the signal path
2. [ ] Harness gates pass per model: solver convergence within the iteration
       cap, finite and bounded at +36 dB DRIVE / 100 % INTENSITY, DC 0.00000,
       block-size independence, aliasing measured per QUALITY tier
3. [ ] Level and THD at the 50 % default within the tolerance research sets
       against the v1.9.0 table
4. [ ] TRANSFORMER THD rises toward low frequencies
5. [ ] QUALITY has four tiers; v1.9.0 sessions reopen at their saved tier;
       ULTRA latency reported and dry/wet aligned
6. [ ] CPU at HIGH within about 3 to 5x v1.9.0, measured
7. [ ] 0 % INTENSITY is still sample-transparent
8. [ ] check-i18n, fr / zh lint, check-ui-labels pass
9. [ ] Build without warnings; auval and pluginval 10 (VST3 + AU) pass
10. [ ] Listening pass by Taylor in the DAW

---

## Open Items for Research

- Solver per model (implicit trapezoidal + Newton, WDF, or tabulated solve) and
  the iteration cap that meets the CPU bound
- Component values / J-A parameters per model and the calibration method
  against the v1.9.0 table
- Per-filter removed / kept decision
- How the QUALITY state value is stored (index vs normalised) and whether any
  migration code is needed beyond adding the choice; factory presets, if any
- Whether AUTOGAIN needs retuning for models with memory
- float vs double for solver state

---

## Next Phase

This context document feeds into the **Research** phase.

---

*Generated by improve-milestone discuss phase*
