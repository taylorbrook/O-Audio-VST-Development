# Verification: Circuit-Level Saturation Models

**Plugin:** O-AnalogSaturation
**Milestone:** circuit-level-models
**Created:** 2026-12-08
**Phase:** Verify

---

## Verification Summary

**Status:** PASSED WITH NOTES. Every automated criterion holds; criterion 10
(Taylor's listening pass) passed 2026-12-08 with no voicing changes, and the
milestone is committed.
**Version:** 1.9.0 → 2.0.0

What was done here, on top of re-running the execute phase's gates:

- Both sources read in full (`CircuitModels.h`, `PluginProcessor.cpp/.h`) and
  the wet chain outside the model bodies diffed against the v1.9.0 backup.
- Plugin sources force-recompiled; harness rebuilt and re-run on that binary.
- Two probes written for this phase and kept out of the repo (scratch only):
  a JUCE-free one that compares each solver with a separately written
  fine-step reference of the stated equations, and a plugin-level one linked
  against the harness's processor object for cases the 65 gates do not reach.
- Installed VST3 and AU binaries compared byte for byte with the fresh build.

---

## Requirements Verification

### Criterion 1: all four models circuit-level; no static waveshaper as the model, no stability clamp

**Status:** ✓ PASS

- No removed constant or filter is referenced anywhere in `Source/` (grep for
  the v1.9 curve constants, the deltaH clamp, the presence and LF-bump filters:
  no hit).
- `CircuitModels.h` has no clamp on signal or state. The `min` / `max` uses
  are the sub-step count, the theta choice, Newton step limiting (TUBE) and
  bracket bounds. The only `tanh` on the signal is the approved TRANSFORMER
  driver stage.
- Independent references (not the research prototype):

  | Model | Reference | Worst error |
  |---|---|---|
  | MAGNETIC | RK4 on the full J-A equation, self-consistent M, 48 kHz 1x, H amplitude 0.16 to 7, 100 Hz and 1 kHz | -45 dB re Ms or better (-100 dB at low level) |
  | DIODE | backward Euler x64 with bisection on the R / C / diode-pair equation, 2x to 8x, drive amplitude 0.25 and 4 | -56 dB re peak or better |
  | TRANSFORMER | RK4 on the flux equation, 96 kHz, 40 Hz and 1 kHz, drive amplitude 0.3 to 8.5 | -88 dB re peak or better |
  | TUBE | operating point and small-signal gain against the textbook stage | 203.9 V, 0.961 mA, Vgk -1.47 V; gain 52 |

- MAGNETIC is hysteretic (remanence 0.081 Ms, coercive field 0.086) and never
  exceeds Ms, including at H amplitude 820.
- TUBE asymmetry is from the circuit: H2 at -30.5 dB re H1 at INTENSITY 50,
  -12 dBFS; out(x) + out(-x) is -20 dB re peak. No x² term in the code.

### Criterion 2: harness gates

**Status:** ✓ PASS

- Fresh binary: **65 PASS, exit 0**; metric table byte-identical to
  `golden-v2.0.0.tsv`. Circuit driver: 16 / 16 PASS.
- CONV: 78 M solves, 0 not converged, 0 fallbacks; max iterations 3 / 9 / 3 / 8.
- DC 0.00000 for all four; BLOCK difference 0; aliasing reported per tier.
- Not covered by the gates, checked by the plugin probe (all pass):
  silence in gives exactly 0 out at +36 dB on 16 model x tier cases; host
  blocks of 1 and 7 samples render the same audio as 512; mono equals stereo
  left; full-scale noise and a 30 Hz square at +36 dB over 44.1 to 192 kHz
  stay finite with 0 non-converged solves in 29.8 M.

### Criterion 3: level and THD at the 50 % default

**Status:** ✓ PASS

- Level within -0.95 / +0.52 dB of v1.9.0 at every point (limit ±1.25).
- THD inside 0.5x to 2x at -12 and 0 dBFS. At -24 dBFS only the upper bound is
  gated: DIODE 0.50 % against 1.90 % and TUBE 1.87 % against 3.64 % are cleaner
  at low level than the curves they replace. Listening item.

### Criterion 4: TRANSFORMER THD rises toward low frequencies

**Status:** ✓ PASS

- 2.35 % at 40 Hz against 0.93 % at 1 kHz (-24 dBFS); 20.88 % against 9.29 %
  (-12 dBFS). A constant input decays to 1e-14: no flux drift.

### Criterion 5: four tiers, state, latency

**Status:** ✓ PASS (one human check left)

- v1.9.0 state at LOW / MID / HIGH reopens at the same tier. A v2.0.0 state at
  ULTRA round-trips and reports 64 samples.
- Latency 0 / 49 / 60 / 64; dry/wet comb 0.0000 dB at 1, 10 and 19 kHz.
- pluginval's editor tests ran and passed on both formats. Reopening the
  editor at a saved ULTRA in a DAW is still a by-eye check.

### Criterion 6: CPU at HIGH within 5x

**Status:** ✓ PASS

- MAGNETIC 1.46x | 4.21x, TUBE 3.90x | 4.24x, TRANSFORMER 2.74x | 2.84x,
  DIODE 2.65x | 3.10x (50 % / 0 dB | 100 % / +36 dB). Measured with another
  process competing for a core, so these are not flattering figures.

### Criterion 7: 0 % INTENSITY transparent

**Status:** ✓ PASS, as v1.9.0

- Sample-identical at LOW and MID. HIGH and ULTRA pass the fractional-delay
  FIR (HIGH did in v1.9.0 too): flat within 0.0025 dB, delay exact.

### Criterion 8: i18n and label gates

**Status:** ✓ PASS

- `check-i18n`, `i18n-fr-lint`, `i18n-zh-lint` (4 entries at `reviewed: 'mt'`,
  counted not failed), `check-ui-labels`, `ui_tip_render_check.js`: all exit 0.

### Criterion 9: build without warnings; auval and pluginval 10

**Status:** ⚠ PARTIAL (warnings), ✓ PASS (validation)

- auval: SUCCEEDED. pluginval strictness 10, VST3 and AU: SUCCESS, editor
  tests included.
- The plugin target is not warning-free. Per target: 16 `-Wsign-conversion`
  sites and 2 deprecated `AudioParameterFloat` constructors, all on lines
  identical in the v1.9.0 backup, plus one libc++ platform notice from the
  toolchain. **None comes from `CircuitModels.h` or any line this milestone
  wrote.** SUMMARY counted 10; the count is 16.

### Criterion 10: listening pass by Taylor

**Status:** ✓ PASS (2026-12-08). Taylor listened in the DAW and asked for no
voicing changes. Issue 1 (LOW-tier top octave on TUBE / DIODE, not pre-warped)
and issue 8 (pre-existing warnings) are accepted as they stand.

### Criterion 11: all tasks completed

**Status:** ✓ PASS. The five boxes SUMMARY left unticked are answered above
(warnings, ZERO at the fractional tiers, editor reopen).

---

## Build Verification

```bash
cd build && ninja O-AnalogSaturation_VST3 O-AnalogSaturation_AU O-AnalogSaturation-render-harness
```

**Result:** Success (plugin and harness objects deleted first, so the sources
really recompiled).
**Warnings:** pre-existing only, see criterion 9.

**Installed:** VST3 and AU, dev branding, Info.plist 2.0.0. Both installed
binaries are byte-identical to the fresh build, so what was validated is what
Taylor will hear. No reinstall was needed.

---

## Functional Testing (plugin probe)

| Test | Result |
|---|---|
| INTENSITY steps 50 > 0 > 50 > 0.05 > 100 > 0 > 100 > 20, LOW / MID / ULTRA, 1 kHz and 60 Hz | worst transition 1.26x steady (limit 1.5) |
| DRIVE steps 0 > 36 > 0 > 18 > 36 > 0 | worst 1.04x |
| All 12 ordered MODEL pairs, LOW / MID / ULTRA, 60 Hz moderate and 1 kHz at +24 dB | worst 1.03x |
| AUTOGAIN at INTENSITY 100, DRIVE 0 and +24 dB | output within 0.01 dB of input, all models |
| Tail after a hot signal stops dead | silent (< 1e-9) within 0.75 s, all models |
| Non-finite host samples at INTENSITY 50 and 100 | output finite again, all models |

## Regression Check

**Backup:** `backups/O-AnalogSaturation/v1.9.0/`

`processBlock`, `processChunk`, `processWet`, `mixDryWet`, `applyAutoGain` and
`captureInputRMS` differ from the backup only by the quality clamp, the
oversampler lookup, the solver prepare / reset calls and the dry-FIR renames.
Drive law, ramps, crossfade, DC blocker and AUTOGAIN are untouched.

**Old sessions load:** ✓ **Values preserved:** ✓ (sound changes by design)

---

## Issues Found

### Critical Issues (blocking)

None.

### Non-Critical Issues (noted)

1. **LOW is darker than the other tiers in the top octave on TUBE and DIODE.**
   - Small-signal wet response at 15 kHz re 1 kHz: TUBE -3.6 dB at LOW against
     -1.5 at ULTRA; DIODE -3.9 against -2.1. At 19 kHz the gap is about 5.5 dB.
     MID is within 0.4 dB of ULTRA at 15 kHz.
   - Cause: the Miller capacitor (TUBE) and the clipper capacitor (DIODE) are
     trapezoidal companions without pre-warping, so their ~15.5 kHz corners
     land near 12 kHz at 48 kHz 1x. The TIER gate looks at 1 kHz only and does
     not see it. MAGNETIC shows the same shape, but from the unchanged 12 kHz
     low-pass (as v1.9.0).
   - Severity: Low to Medium (LOW tier only). New in v2.0.0 for these two.
   - Recommendation: Taylor's call by ear at LOW. The fix is to pre-warp the
     two capacitors; it moves the LOW rows of the golden table slightly.

2. **TUBE and DIODE now roll off the wet top end at every tier.** v1.9.0 TUBE
   had a +1.5 dB peak at 3 kHz and no roll-off; v2.0.0 has a +0.66 dB shelf by
   5 kHz, then -1.5 dB at 15 kHz. DIODE is -1.05 dB at 10 kHz and -2.1 dB at
   15 kHz. This is the circuit, not a fault. Listening item.

3. **FIXED after verify (2026-12-08).** The wet DC blocker now reads a
   non-finite sample as 0. New harness gate NAN (48 cases: INTENSITY 0 / 0.05 /
   100 x 4 models x 4 tiers, a NaN and an infinity in a running signal); it
   fails at MAGNETIC / LOW / INTENSITY 0 with the guard removed. Bit-identical
   for finite input: the metric table still equals `golden-v2.0.0.tsv`.
   Original finding: **A non-finite host sample at exactly INTENSITY 0 latches NaN.** Below
   0.1 % the wet path returns the input unguarded, the wet DC blocker keeps the
   NaN, and `0 * NaN` reaches the output until the next QUALITY change or
   `prepareToPlay`. v1.9.0 did this at every INTENSITY; v2.0.0 closes it from
   0.1 % up. Severity: Low. Fix: one guard on the bypass return or the DC
   blocker state.

4. **FIXED after verify (2026-12-08), at 0.3 s rather than the 0.15 s
   proposed below.** The new TAIL gate (full-scale 40 / 100 Hz, DRIVE 0 / +24 /
   +36 dB, both stop polarities, LOW and ULTRA) measures TUBE at 130 / 223 /
   269 ms to -60 dB, so 150 ms would still have been short with DRIVE up.
   Other models: MAGNETIC 128 ms, TRANSFORMER 107 ms, DIODE 91 ms worst.
   Original finding: **TUBE tail is longer than the reported 100 ms.** After a hot 100 Hz signal
   stops dead it is -42.7 dB at 100 ms and passes -60 dB at 123 ms. Severity:
   Low. Fix: `getTailLengthSeconds()` 0.1 → 0.15.

5. **The TUBE fallback solve does run under extreme broadband input.** 192
   fallbacks in the 64 noise / square cases at +36 dB (0 on sines, as
   SUMMARY says), worst single sample 276 Koren evaluations. Bounded and well
   inside the CONV gate's 1 in 10 000 allowance; no audible or CPU consequence
   measured. Recorded because SUMMARY and the CHANGELOG read as "never".

6. **Peaks under noise exceed the sine figures in the CHANGELOG.** +36 dB,
   INTENSITY 100, full-scale noise: 1.92 / 2.11 / 1.94 / 3.82 (CHANGELOG quotes
   DIODE 2.30 for a sine). Finite and log-bounded; only the quoted number is
   narrower than the behaviour.

7. **Accuracy at the extreme corner.** At +36 dB with a full-scale input the
   driven signal crosses the whole nonlinearity inside one sample, and the
   error against the reference rises to about -23 dB (MAGNETIC and DIODE at
   1x). Stable and bounded; expected of any one-step method there.

8. **Pre-existing compiler warnings** (criterion 9). Cast-only cleanup of the
   AUTOGAIN lines would be behaviour-neutral but touches code the plan fenced
   off.

9. **French (unreviewed) and Chinese (`mt`) copy**, 4 strings.

---

## For the listening pass

Each is a one-line change in `CircuitModels.h` unless noted.

| Listen for | Value now | If it wants changing |
|---|---|---|
| TRANSFORMER low-end saturation onset | `kSatHz` 120 Hz | lower = later, cleaner bass |
| TRANSFORMER low end without the 60 Hz bump | filter removed | restore as a filter |
| DIODE top end | C 4.7 nF | 3.3 nF is brighter |
| DIODE at low level (0.5 % THD against 1.9 %) | Is 2.4 uA | calibration, not one line |
| TUBE bias movement on hot material | Ck1 22 uF | smaller = faster recovery |
| TUBE presence (+0.66 dB shelf against the old +1.5 dB peak) | Rk2 330 Ω / Ck2 220 nF | larger Rk2 = more shelf |
| LOW tier top octave on TUBE and DIODE (issue 1) | not pre-warped | pre-warp the two capacitors |
| Editor reopened in the DAW at a saved ULTRA | | |

---

## Verification Checklist

- [x] All requirements from CONTEXT.md verified (1 to 9, 11)
- [x] Build succeeds without errors
- [x] pluginval passes strictness 10, VST3 and AU; auval passes
- [x] UI gates pass; editor opens under pluginval
- [x] Audio processes correctly (65 gates, 16 driver checks, two probes)
- [x] No regressions outside the model bodies
- [x] State compatibility confirmed
- [x] Listening pass by Taylor (criterion 10), passed 2026-12-08, no changes

---

## Final Status

### PASSED WITH NOTES ⚠

Automated verification is complete and the listening pass passed
(2026-12-08). The milestone is closed and committed; the steps below are kept
as the record of what was open at verify time.

**Next steps:**
1. Issues 3 and 4 are fixed (harness 70 PASS, auval and pluginval 10 pass on
   the reinstalled build). Issues 1 and 8 are still Taylor's call before
   listening (a fix to 1 after listening would change what was heard).
2. Listening pass in the DAW.
3. Then: commit `plugins/O-AnalogSaturation` path-scoped (the backup is
   gitignored), clear `activeMilestone`. No tag (only `/publish` tags).

---

*Generated by improve-milestone verify phase*
