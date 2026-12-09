# Summary: Circuit-Level Saturation Models

**Plugin:** O-AnalogSaturation
**Milestone:** circuit-level-models
**Created:** 2026-12-08
**Phase:** Execute

---

## Implementation Summary

**Version:** 1.9.0 → 2.0.0 (MAJOR)
**Domain:** mixed (DSP + UI copy)
**Agent:** general-purpose, executed in the main session

**State at hand-off:** built, installed (dev branding, Info.plist 2.0.0), all
gates green. **Nothing is committed and nothing is tagged.** The commit waits
for the verify phase and Taylor's listening pass (CONTEXT Q8).

Five PLAN checkboxes are left unticked on purpose; see "Open for verify".

---

## Tasks Completed

### Task 0: Backup ✓
`backups/O-AnalogSaturation/v1.9.0/`, `diff -rq` clean against the plugin tree.

### Task 1: v1.9.0 baselines ✓
- `tests/render-harness/cpu-v1.9.0.tsv` captured from the untouched v1.9.0
  source (HIGH, 50 % / 0 dB, ns per frame: MAGNETIC 378, TUBE 178,
  TRANSFORMER 195, DIODE 172).
- 8x oversampler latency measured: **64.25** samples, as RESEARCH predicted.

### Task 2: ULTRA (8x) tier ✓
- QUALITY choices `LOW / MID / HIGH / ULTRA`; third oversampler (factor 3);
  per-tier coefficient sets and dry-path tiers grown from 3 to 4.
- Dry path: per-tier precomputed `DryTier` (integer delay + 32-tap Kaiser sinc
  for the fractional part), selected on the audio thread without allocation.
- Regression before the models changed: LOW / MID / HIGH harness rows
  byte-identical to `golden-v1.9.0.tsv`.

### Task 3: `Source/CircuitModels.h` ✓
Header-only, no JUCE, state in `double`, no allocation, no stability clamp.

| Model | Circuit | Solver | Iteration limit |
|---|---|---|---|
| MAGNETIC | Jiles-Atherton, Ms 1, a 0.319, alpha 0.01, k 0.230, c 0.60 | theta-method, sub-stepped along H (max 8), Newton | 3 |
| TUBE | Koren 12AX7, Rp 100k, Rk 1.2k with 22 uF, Rg 68k, Cm 150 pF, grid conduction, 8 Hz output coupling | trapezoidal, 2x2 Newton, extrapolated start, bracketed fallback | 10 |
| TRANSFORMER | `0.8 tanh` driver into a flux-domain core, leakage corner 10 Hz, saturation 120 Hz, exponent 5 | trapezoidal, Newton | 4 |
| DIODE | antiparallel Shockley pair, R 2.2k, C 4.7 nF, Is 2.4 uA, nVt 45.3 mV | trapezoidal, Newton, bracketed start | 11 |

JUCE-free driver `tests/render-harness/circuit-driver.cpp`: 16 / 16 PASS
(calibration against the research prototype within 0.01 dB per point, 18
extreme cases per model, rest state exactly 0, tolerance test).

### Task 4: Solvers wired into the processor ✓
- The four `process*Sample` bodies keep the v1.9.0 drive law and call
  `solver[channel].tick()`. Removed: TUBE presence filter, TRANSFORMER 60 Hz
  bump, DIODE ceiling, MAGNETIC clamps and Langevin code, the static curves.
- Kept: TRANSFORMER 8 kHz sheen, MAGNETIC head bump and HF roll-off.
- Solver state is prepared in `prepareToPlay` and on a QUALITY switch, reset on
  MODEL crossfade entry and in `releaseResources`. Tail 50 ms → 100 ms.
- Drive law, ramps, crossfade, DC blocker and AUTOGAIN untouched.

### Task 5: v2.0.0 harness gates ✓
`tests/render-harness/main.cpp` rewritten. **65 PASS, exit 0**, table equal to
`golden-v2.0.0.tsv` on the final build.

| Gate | Result |
|---|---|
| FINITE | 108 table cases + 72 extreme cases, all finite |
| CONV | 78 M solves, 0 not converged, 0 fallbacks; max iterations 3 / 9 / 3 / 8 (MAGNETIC / TUBE / TRANSFORMER / DIODE) |
| DC | 0.00000 for all four; MAGNETIC after an abrupt stop 0.00000 |
| BOUND (+36 dB, 0 dBFS in) | peak 1.13 / 1.73 / 1.20 / 2.30 |
| TIER | RMS spread <= 0.012 dB, THD spread <= 0.01 points across four tiers |
| XFREQ (TRANSFORMER) | -24 dBFS: 2.35 % at 40 Hz vs 0.93 % at 1 kHz; -12 dBFS: 20.88 % vs 9.29 % |
| BLOCK | oversized host block difference 0, 4 models x 4 tiers |
| LATENCY | 0 / 49 / 60 / 64 reported; dry/wet comb 0.0000 dB at every tier |
| ZERO | sample-identical at LOW and MID; flat within 0.0025 dB and delay exact at HIGH and ULTRA |
| STATE | v1.9.0 state at LOW / MID / HIGH reopens at the same tier |
| SWITCH | QUALITY and MODEL switches within 1.5x steady 5 ms-frame curvature |
| ALIAS | see CHANGELOG; top tier 53 to 81 dB under LOW |
| LINK, DRIVE | as v1.9.0 |
| CAL (50 % INTENSITY vs v1.9.0) | level within -0.95 / +0.52 dB at every point |
| CPU | below |

CAL detail, THD % at -24 / -12 / 0 dBFS (v1.9.0 in brackets): MAGNETIC 1.39
(1.43) / 4.56 (4.88) / 11.44 (10.90); TUBE 1.87 (3.64) / 9.94 (8.42) / 16.10
(16.28); TRANSFORMER 0.93 (0.93) / 9.29 (9.28) / 17.91 (17.90); DIODE 0.50
(1.90) / 5.03 (4.70) / 11.31 (7.79). DIODE at -24 dBFS is a quarter of the
v1.9.0 figure and passes only because the gate bounds that level from above.

**Negative controls** (each followed by restore, rebuild, full green rerun):

| Fault | Gates that failed |
|---|---|
| v1.9.0 processor under the new harness | TIER MAGNETIC (THD 4.56 to 15.89 %), XFREQ (0.90 % vs 0.93 %), CONV x4 |
| `qualityDuckHold = 0` | SWITCH QUALITY x4 (curvature 5 to 11x steady) |
| ULTRA dry path without its fractional FIR | ZERO ULTRA (0.25 sample), LATENCY ULTRA (comb 0.43 dB) |

### Task 6: CPU bound ✓
Met without tabulation and without loosening accuracy; the "ask Taylor" rule
was not triggered. First measurement was TUBE 10.6x and DIODE 6.4x.

| HIGH, ns per frame | 50 % / 0 dB | vs v1.9.0 | 100 % / +36 dB | vs v1.9.0 |
|---|---|---|---|---|
| MAGNETIC | 558 | 1.48x | 1576 | 4.22x |
| TUBE | 707 | 3.97x | 764 | 4.29x |
| TRANSFORMER | 536 | 2.74x | 536 | 2.84x |
| DIODE | 462 | 2.68x | 608 | 3.09x |

ULTRA is about twice HIGH (`cpu-v2.0.0.tsv`). TUBE has the least headroom
under 5x. Tolerance test: tightening every solver tolerance a million-fold
moves the output by less than -133 dBFS (TUBE) and -148 dBFS (DIODE).

### Task 7: UI and copy ✓
- Fourth `.quality-button` (ULTRA). Row measured in the page in en / fr /
  zh-Hans: 50 to 295 px (245 px span, as v1.9.0), 4 x 56 px with 7 px gaps, 57
  px clear of the DRIVE dial, widest caption 36.2 of 52 px.
- Clicks set QUALITY to 0 / 0.333 / 0.667 / 1.0; a host value lights the
  matching button.
- `tip.model` and `tip.quality` rewritten in all three languages; ULTRA added
  to the exempt option words. New French is `reviewed: false`, new Chinese
  `reviewed: 'mt'` (4 entries below the ship bar, with the two DRIVE strings).
- Panel version label was hard-coded `v1.9.0`; now `v2.0.0`.
- `check-i18n`, fr lint, zh lint, `check-ui-labels`, `ui_tip_render_check.js`:
  all PASS.

### Task 8: Version and documents ✓
`CMakeLists.txt` 2.0.0; `CHANGELOG.md` `## [2.0.0] - 2026-12-08`; `NOTES.md`;
`.planning/parameter-spec.md`; `.planning/params.tsv` regenerated from the
param-dump tool (QUALITY 4 steps, default norm 0.333333); `.planning/STATUS.md`.

### Task 9: Build, install, validate ✓
- `./scripts/build-and-install.sh O-AnalogSaturation`: VST3 + AU installed,
  both Info.plist 2.0.0.
- `auval -v aufx OaSa OuDv`: SUCCEEDED. pluginval strictness 10, VST3 and AU:
  SUCCESS (GUI tests skipped).

---

## Deviations from the plan

1. **ALIAS gate measures folded energy below 20 kHz, not all non-harmonic
   energy.** From MID up, the total is dominated by the 25 kHz harmonic of the
   5 kHz probe folding to 23 kHz inside the last half-band filter's transition
   band, which no tier removes. The total is printed beside each figure.
2. **ZERO is sample-identical at LOW and MID only.** At HIGH and ULTRA the dry
   signal passes the fractional-delay FIR (as HIGH did in v1.9.0), so the gate
   checks flatness (0.0025 dB) and exact delay instead.
3. **CONV gates on "no non-converged sample", not on the iteration count**,
   which cannot exceed its cap by construction.
4. **`finiteOrZero()` guard** on the solver input: a non-finite host sample is
   replaced by 0 before it reaches solver state. Not a stability clamp.
5. **TUBE `atRest` flag** so reset plus silence returns exactly 0.
6. **TRANSFORMER matches v1.9.0 at 1 kHz almost exactly** (-0.01 dB, same THD)
   because the approved driver stage is the old curve; the change is below
   about 200 Hz.

## Open for verify

- **Warnings.** The plugin target still prints 10 `-Wsign-conversion` warnings,
  all on v1.9.0 AUTOGAIN lines (`PluginProcessor.cpp` 186-187, 570-573,
  818-824) that this milestone was told not to touch. None from
  `CircuitModels.h` or any new code. A cast-only cleanup is safe but was left
  for a decision.
- **Editor reopen** at a saved ULTRA tier was checked in the page stub and by
  the STATE gate, not in a host.
- **DIODE low-level THD** (0.50 % vs 1.90 % at -24 dBFS) is the largest
  calibration gap; a listening item.
- **By ear, each a one-line change in `CircuitModels.h`:** TRANSFORMER
  saturation frequency (`kSatHz`, 120 Hz); TRANSFORMER low end without the
  60 Hz bump; DIODE capacitor (4.7 nF; 3.3 nF is brighter); TUBE cathode
  capacitor (22 uF).
- French and Chinese copy review (4 strings).

## Files

New: `Source/CircuitModels.h`, `tests/render-harness/circuit-driver.cpp`,
`cpu-v1.9.0.tsv`, `cpu-v2.0.0.tsv`, `golden-v2.0.0.tsv`.
Modified: `Source/PluginProcessor.{h,cpp}`, `Source/ui/public/index.html`,
`Source/ui/public/js/i18n.js`, `tests/render-harness/main.cpp`,
`CMakeLists.txt`, `CHANGELOG.md`, `NOTES.md`, `.planning/parameter-spec.md`,
`.planning/params.tsv`, `.planning/STATUS.md`.

---

*Generated by improve-milestone execute phase*
