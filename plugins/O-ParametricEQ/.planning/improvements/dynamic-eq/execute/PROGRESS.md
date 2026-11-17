# Execute progress: dynamic-eq (O-ParametricEQ 0.11.0 → 0.12.0)

## Wave 0–1

Run 2026-11-17, base HEAD `67150c1f` (the tree moved to `a7311da6` mid-run: another session's `.planning/research/` docs commit, no plugin path). Only Waves 0 and 1 were executed. No page or editor change.

### Taylor calls

- **S1 ≤1 ULP on skewed, 2026-11-17.** S1 is exact for linear floats, Bools and Choices. Skewed floats (freq, Q, attack, release, and any other skewed range) may differ by ≤ 1 ULP. Every miss is printed with the parameter ID, the expected and actual values, and the ULP distance. Control S1n must fail at 2 ULP.
  - **Implemented** (`sameValuesUlp`, `normValuesOf`, `ulpDistance` in the render harness; S1n). S1 stayed red, because the observed miss was **2 ULP**, not 1 (see "Correction" below). Superseded by the next call.
- **S1 ≤8 ULP on skewed, 2026-11-17 (supersedes ≤1 ULP).** Linear floats, Bools and Choices stay exact. Skewed floats may differ by ≤ 8 ULP (`kS1SkewUlp`); the replica's maximum is 6. Every miss is still printed.
  - Control S1n: 9 ULP on a skewed float fails; 1 ULP on a linear float fails; 8 ULP on a skewed float passes.
  - Results are in `w1-s1b/` (see "Status" below). **No escalation is open.**

### Status: S1 resolved by the ≤8 ULP call

The history below is kept as written. Results under the ≤ 8 ULP call, on fresh objects (`w1-s1b/`):
- render default **197 / 0** and `--long` **197 / 0**.
- S1 PASS: 315 / 316 bit-equal, with 1 skewed value within 8 ULP (b08_dyn_release, 2 ULP, printed) and 0 failing.
- S1n PASS: +9 ULP on a skewed float fails, +1 ULP on a linear float fails, +8 ULP on a skewed float passes.
- designer 150 / 0 / 18.
- I1 holds: sessions 16 / 16 against 0.5.0 (identical to the baseline), XR-lid 16 / 16, N1e HASH `6274ff9b5b0e488a`.

Waves 0 and 1 are complete. Wave 2 has not started.

The render harness first read **195 PASS / 1 FAIL**. After the call, with S1n added, it reads **196 PASS / 1 FAIL** (`w1-s1/`). The FAIL is S1, on one new parameter.

After the call, on fresh objects (`w1-s1/`):
- designer 150 / 0 / 18.
- render default 196 / 1 and `--long` 196 / 1. The only FAIL in both is S1, which is b08_dyn_release at 2 ULP.
- S1n control PASS: +2 ULP on a skewed float fails, +1 ULP on a linear float fails, +1 ULP on a skewed float passes.
- I1 holds: sessions 16 / 16 against 0.5.0, the SHA list identical to the baseline; XR-lid 16 / 16; N1e HASH `6274ff9b5b0e488a`.

The first-run record, kept as it was written:

```
S1 mismatch b08_dyn_release  expected 0.159144998  got 0.159145027  delta 2.98023224e-08
[FAIL] S1 round trip: 316 getValue() bit-equal in a fresh instance   315/316 bit-equal
```

Stage 1 PLAN P13 says: "If a float row misses by ≤ 1 ULP, do NOT loosen the row: STOP, record the IDs and the deltas, and escalate." The row is not loosened, and no seed was changed. **Taylor's call is needed before W2.**

What it is (evidence in `w1/s1-ulp-rate.{cpp,txt}`):
- It is JUCE's float `NormalisableRange` on a skewed range. A parameter stores `from(x)`; a reopen stores `from(to(from(x)))`. That is not always the same float.
- A 10⁶-draw replica of JUCE's `convertFrom0to1` / `convertTo0to1` gives the same miss rate on every skewed range: freq 2.02 %, Q 1.59 %, attack 1.76 %, release 1.75 %. The v1 freq / Q rows have the same exposure.
- S1 passed in 0.1.0 – 0.11.0 by the luck of the seed: its 48 skewed v1 draws hit no miss, which had about a 38 % chance. The 48 new attack / release draws hit one.
- `setAllRandom` keeps every v1 draw identical to 0.11.0 (see the deviations). So the v1 values still round-trip bit-equal: 196 / 196.
- The codec is right: "A → save" and "A → B → save" are byte-equal (14349 bytes), and the XML holds the same raw value.

**Correction (after the ≤1 ULP call was implemented).** The escalation above called this miss "one ULP". That was wrong: I read the absolute delta, not the float spacing. At 0.159 (in [0.125, 0.25)) one ULP is 1.49e-8, so the delta of 2.98e-8 is **2 ULP**. The new comparator prints:

```
S1 miss b08_dyn_release    expected 0.159144998  got 0.159145027  2 ULP (skewed, FAIL)
```

A 10⁶-draw histogram on the same replica (`w1-s1/s1-ulp-hist.{cpp,txt}`) shows how far misses go:

| Range | Miss | 1 ULP | 2 ULP | 3 ULP | ≥ 4 ULP | Max |
|---|---|---|---|---|---|---|
| freq | 2.02 % | 1.86 % | 0.055 % | 0.066 % | 0.039 % | 6 |
| Q | 1.59 % | 1.40 % | 0.18 % | 0.005 % | 0.0003 % | 4 |
| attack | 1.76 % | 1.50 % | 0.26 % | 0.002 % | 0 | 3 |
| release | 1.75 % | 1.60 % | 0.15 % | 0.005 % | 0.0005 % | 4 |

A ≤ 1 ULP bound leaves about 0.1 – 0.3 % of skewed draws failing, freq included. Options for the second call:
- **(a) Recommended:** keep S1 exact for linear and discrete parameters, and raise the skewed bound to **≤ 8 ULP**. The replica's maximum over 4 × 10⁶ draws is 6 ULP; 8 ULP is under 1e-6 relative on the normalised value. Every miss stays printed. S1n becomes: 9 ULP on a skewed float fails, 1 ULP on a linear float fails.
- (b) Make it a codec gate instead: compare the denormalised XML values (already byte-equal, see the "A → save" row) and drop the normalised comparison for skewed floats. I checked a "second reopen is a fixed point" variant and rejected it: the replica still drifts on 0.05 – 0.10 % of draws, max 4 ULP.
- (c) Option 2 below: draw the skewed values from fixed points of `from ∘ to`.

The original options (recommendation first):
1. **Recommended:** S1 stays bit-exact for linear and discrete parameters. Skewed floats are gated at ≤ 1 ULP of the normalised value, with every miss printed and counted. A control row (2 ULP must fail) is added. This matches what any host can restore.
2. Keep S1 exact, but draw its skewed values from the fixed points of `from ∘ to` (one reopen applied before the save). The stimulus moves instead of the tolerance.
3. Keep S1 as is and accept the red row. Not recommended: every later battery would carry a known FAIL.

### Task 0.1: backup + baseline: PASS

- Backup `backups/O-ParametricEQ/v0.11.0/`: Source, tests, CMakeLists.txt, .planning, CHANGELOG.md. `diff -rq` against the tree reports nothing for Source, tests and .planning. `cmp` reports nothing for the two files. File count 2333 / 2333. Size 2.1 GB: it includes `.planning`'s editor-bench build trees.
- `backups/` is gitignored (`.gitignore:37`), so the backup is local only. It is not in the commit.
- Baseline battery: `execute/baseline/`, using script `execute/battery-harness.sh` (the harness half of `verify-4.2/battery.sh`, on fresh objects). Every number equals VERIFICATION-4.2, so there was no drift:

| Check | Baseline | VERIFICATION-4.2 |
|---|---|---|
| designer | 150 / 0 / 18 | 150 / 0 / 18 |
| render (`--lid-dir`) | 186 / 0 | 186 / 0 |
| sessions vs 0.5.0 (`verify-4.1/sessions-0100.sha`) | 16 / 16, empty diff | 16 / 16 |
| XR-lid | 16 / 16 plain, 16 / 16 analyzer on | same |
| `--dump-params` vs golden | byte-equal (`baseline/params-dump.tsv`) | byte-equal |
| probe N1e | 16 / 16, HASH `6274ff9b5b0e488a` | same |

### Task 0.2: v1 params golden frozen: PASS

`tests/golden/params-v1.tsv` is `cmp`-equal to `params.tsv` at HEAD `67150c1f` (196 rows).

### Task 1.1: 120 hint-2 parameters: PASS

- `PluginProcessor.cpp` has a `kDynDefs` table (5 rows) after `kBandDefs`. `kBandDefs` and its `RawBand` static_assert are unchanged.
- `makeParameter (id, name, def, versionHint = 1, autoSlot = nullptr)`.
- Each `bandNN` group appends `bNN_dyn_range` (−30…30, linear, 0), `_threshold` (−60…0, linear, −30), `_auto` (bool, Off), `_attack` (0.1…500, `setSkewForCentre (7.0711)`, 10) and `_release` (5…5000, `setSkewForCentre (158.11)`, 150). All are hint 2, named "BN Dyn Range" … "BN Dyn Release", with plain start / end / skew ranges and interval 0.
- `dynRaw` (120, `[5 b + k]`) is cached by ID. `kNumParams` / `rawValues` stay at 196.
- The source comment now reads "REGISTERED, version hint 2 (0.12.0)": 316 = 74 Bool / 72 Choice / 170 Float.
- `--dump-params`: 316 rows; hints 196 × 1 / 120 × 2; 74 / 72 / 170.
- Attack default normalised 0.529277, raw 9.99999905. Release 0.494617, raw 150.000031.
- **L1v1** PASS: 196 / 196 rows byte-equal with the index column dropped. The control L1v1n fires: the mutant differs, and the rows with the index column differ, because the v1 indices moved.
- Build: no new warnings in the plugin sources. One new harness warning (a shadowed `near`) was fixed before the battery.

### Task 1.2: host text: PASS

`ParamText.h` gains `Kind::ms` and `Kind::dynThreshold`, `msToText` / `textToMs`, `dynThresholdToText` / `textToDynThreshold` and `attributesForDynThreshold`.
- **HT1d** PASS: 200 / 200 round trips (b01 and b24: attack, release, range, threshold Off, threshold On), each checked text → value → text, stable within display precision. 15 / 15 format and parse checks.
- **HT1dn** control PASS: −30 reads "0.0 dB rel" with Auto On and "-30.0 dB" with Auto Off.
- HT1 and HT1g are unchanged and PASS.
- Grep for a write path in `ParamText.h` (`setValue|.store(|beginChangeGesture|setValueNotifyingHost|exchange|fetch_`): 0 matches.

### Task 1.3: stateVersion 2: S6 / S6b PASS, S1 escalated

- `getStateInformation` writes 2. `setStateInformation` is unchanged apart from its comments.
- **S6** PASS: the 120 dyn children were removed and stateVersion set to 1. The blob was loaded over an instance with 108 non-default dyn values. Result: 120 / 120 dyn values at their defaults, bit-equal; 196 / 196 v1 values applied; the next save writes 2.
- **S6c** control PASS: the 0.12.0 blob keeps 109 / 120 dyn values non-default.
- **S6f** PASS: stateVersion 3 loads, and the next save writes 2.
- **S6b** PASS, run with `execute/s6b/run.sh` (log `s6b/s6b.log`). It builds `s6b.cpp` twice: against `backups/.../v0.11.0/Source` and against the working Source. The tools ran under `CFFIXED_USER_HOME`, and the fake home received the factory bank.
  - The 0.11.0 build (196 params) loads a 0.12.0 random blob and saves it. All 120 dyn children are kept with identical values; it writes stateVersion 1.
  - 0.12.0 → 0.11.0 → 0.12.0 equals a direct 0.12.0 reopen at 316 / 316, exactly.
  - S6bn control PASS: one dropped child fails the check.
  - This blob also showed the same one-ULP reopen drift on `b16_freq`, a v1 parameter. That is independent evidence for the S1 finding.
- **S1**: 315 / 316. See the escalation above.

### Task 1.4: gates and spec for 316: PASS, S1 aside

Render rows, all PASS:
- **L1:** 316, dump == new golden.
- **L1v1 / L1v1n:** see Task 1.1.
- **L2:** hints by suffix 196 / 120. L2n control: exactly 24 failures. 316 automatable. Types 74 / 72 / 170. 25 groups, with every `bNN_dyn_*` in `bandNN`.
- **L3:** 120 / 120 registered with hint 2 and "BN Dyn …" names; 120 `_dyn_` IDs in total. L3n lookup control passes.
- **L3au:** the AU list is recomputed as `AU_1.mm` GetParameterList does it: `hashCode` with the top bit cleared, then sort, then a stable sort by hint. The first 196 == the 0.11.0 list (from `params-v1.tsv`). The 120 hint-2 IDs come after them; there are 316 distinct AU IDs.
- **L3aun** control: with hash order alone, 65 hint-2 IDs land in the first 196.
- **L5:** amended. 122 floats at normalised exactly 0.5 (every float but attack / release). 74 linear defaults are exact (dyn_range 0 and dyn_threshold −30 added). 96 skewed defaults are within 2e-4 (attack 10 and release 150 added).

Other rows with 196 written in amended to 316 by count; no logic changed:
- S1: the label.
- S2: exactly 316 PARAM; stateVersion 2.
- S4: its "unknown" ID is now `b01_future_param`, since `b01_dyn_range` is registered.
- S7: the label.
- XR-pm / XR-pmd: 314 values.
- FP4: 314 resets + 2 = 316 gesture pairs.

Spec and tooling:
- `check_spec.py` → `OK: 316 params (74 Bool / 72 Choice / 170 Float), 25 groups`. Changes: EXPECTED_TOTAL 316, counts 74 / 72 / 170, a hint census of 196 / 120, five KINDS rows with a hint, and a computed normalised default for attack / release.
  - Controls fire: the v1 golden gives 307 FAIL; a dyn row at hint 1 gives 3 FAIL; a wrong attack skew gives 24 FAIL.
- `.planning/parameter-spec.md`:
  - "Full Registration Table (316)", generated from the golden.
  - Five definitions, including the dynThreshold host-cache note.
  - "Registered, Version Hint 2" section; totals, order, groups and relay notes updated.
- `.planning/params.tsv` was regenerated by `O-ParametricEQ-param-dump` (316 rows). The old file predated 4.1 host text, so the v1 rows' text columns change too ("10.0 Hz" … "30.0 kHz").
- STATUS.md `parameter_spec` checksum changed from `60e7cf7f…` to `983b09b8…`, with a note.

### I1 after W1: PASS

Run on fresh objects (`execute/w1/`):
- sessions vs 0.5.0: 16 / 16, empty diff; `w1/sessions.sha` is identical to the baseline.
- XR-lid: 16 / 16 plain and analyzer on.
- probe N1e: 16 / 16, HASH `6274ff9b5b0e488a`.
- FC1 / FC2 / FP5m: PASS.
- designer: 150 / 0 / 18.
- dump == golden.
- check-i18n: ALL CHECKS PASS (49 plugins). check-ui-labels: ALL CHECKS PASSED (on the regenerated `.planning/params.tsv` stub seed).

The parameters are registered but not read, so the audio is unchanged.

### Deviations

1. **`setAllRandom` (harness):** it now draws the hint-1 parameters first, in registration order, then the 120 hint-2 parameters from the same stream. Otherwise the dyn rows, which sit between the bands, would shift every v1 draw after band 1 and change the stimulus of every seeded row. This way every v1 value equals its 0.11.0 draw for the same seed.
2. **Threshold text "0.0 dB rel", not "+0.0 dB rel".** The dB kind's rule ("0.0", never signed at zero) is kept. A bare number, or "dB" without "rel", is read in the band's **current** mode, so a user types what the host shows. "rel" is always relative.
3. **The text lambda's Auto pointer:** the parameters are built before the APVTS exists. Each threshold's lambda therefore holds a pointer to a slot in `DynTextLinks` (a processor member declared before `parameters`). The constructor fills the slots after the APVTS is built; null reads as Off. It is read-only.
4. **L5 amended,** and the S2 / S4 / S7 / XR-pm / XR-pmd / FP4 counts too (listed above). The plan named only L1–L3, but these are direct consequences of 316.
5. **S6b is a script, not a render row:** it needs the frozen 0.11.0 build. S6 itself was rewritten in the harness and given an S6c control and an S6f forward-compatibility row.
6. **The backup is not in the commit:** `backups/` is gitignored.

### What Wave 2 and later need to know

- **S1 decision first** (above). Every battery from now on prints 195 / 1 until it is taken.
- **Raw values:** `dynRaw[5 b + k]` holds the dyn values, k = range, threshold, auto, attack, release (`kDynRowAuto` = 2). `kNumDynBandParams` / `kNumDynParams` are public on the processor. `rawValues` / `kNumParams` are still the v1 196.
- **Stimulus:** `setAllRandom` now randomises the dyn parameters too. The P1 / XR-lid stimuli are unaffected while the engine ignores them. Once W2 reads them, any row that draws random states and expects static audio (P1 "all random" through processBlock, for example) needs the dyn ranges zeroed, or `disableEveryBand`-style handling. Check P1's processBlock variant: it disables every band, so it is safe.
- **Editor bench pins 196:**
  - `verify-4.2/editor-bench/src/BenchScript.h` `expected: 196`;
  - `Main.cpp:1190`, `getParameters().size() == 196`;
  - `verdict33.py` E-props / E-bind-in / E-bind-out `n == 196`.

  These rows will fail against 0.12.0 until Task 4.2 adds the 120 relays and the bench counts are amended. The bench was not run in W1.
- **UI stub:** `tests/ui-stub/generic-overrides.json` has freq / Q skew entries but none for dyn attack / release. The stub parses "500 ms" as end 500 with skew 1. Regenerate it with `gen-overrides.py` in W6 (already planned).
- **Editor comments:** `PluginEditor.h/.cpp` still say "196 relays". That is correct until 4.2.
- **`pluginVersion`** in saved state still reads 0.11.0: `OPEQ_VERSION` changes in W8.
- **S6b re-run:** `bash execute/s6b/run.sh <scratch>`. It needs `backups/O-ParametricEQ/v0.11.0/Source` on disk.
- **Per-wave I1 check:** `bash execute/battery-harness.sh <evidence-dir> <scratch>`.

## Wave 2 core (2.1–2.3)

Run 2026-11-17 on HEAD `a41121b2` (W0 + W1 committed). Tasks 2.1, 2.2 and 2.3 only: no DY-* rows, mutants or `--g10` modes (2.4 / 2.5 / 3.1), no editor or page change.

### Gates (fresh objects, `execute/w2/`, `battery-harness.sh` + `--long`)

| Check | W2 | W1 (`w1-s1b/`) |
|---|---|---|
| build | rc 0; warnings identical to W1 (9 libc++ platform notes + the 5 pre-existing render-harness ones); none in Source/ or Dynamics.h. VST3 target also built clean | same |
| designer | **150 / 0 / 18** | 150 / 0 / 18 |
| render default | **197 / 0** | 197 / 0 |
| render `--long` | **197 / 0** | 197 / 0 |
| sessions vs 0.5.0 | 16 / 16, empty diff; `w2/sessions.sha` byte-identical to `baseline/` and `w1-s1b/` | same |
| XR-lid / XR-lidn | PASS / PASS | same |
| V1 (offset exactly 0.0, 24 bands, fresh + 1 s) | PASS 48 / 48 (now read from the current slot) | PASS |
| probe N1e | 16 / 16, HASH **`6274ff9b5b0e488a`** | same |
| params dump vs golden | byte-equal | same |
| listen rows (XR-lon / lchg / lref / lroute / lseed / lag / loff / lbyp / ls*) | all PASS: Listen unchanged (C4) | same |

I1 holds. The engine reads the dyn params now, and every existing row that draws random states (`setAllRandom` randomises the dyn params) still passes.

### Smoke (not a gated row; `w2-smoke/smoke.{cpp,log}`, `build.sh` = the s6b recipe)

48 kHz stereo, 512 blocks, band 1 Bell 1 kHz Q 1 0 dB, 1 kHz sine at 0.5:
- A range 0: offset exactly +0.0, not armed, after 1 s.
- B range −12, thr −30: offset −11.9833 from the first block (published on the attack, then held: −12 is within the 0.02 dB deadband of it), output −11.983 dB at 1 kHz.
- C range → 0: one block later offset **exactly 0.0**, not armed; after 200 ms the 0 dB band is asleep (`getBandRealisedDesign` false).
- D range +6: +6.0000014 (the float param); then 2 s of silence: released to **exactly 0.0** through the knee.
- E a disarm clears the auto average (NaN); re-armed with Auto On, seeded on the first tick (−30.05 dB, mid-attack), after 8 s the residual is −0.431 dB against −0.427 predicted by τ = 2 s.

### What was built

- **2.1 `Source/dsp/Dynamics.h`** (new, `eq::`, C++17, double, noexcept, no JUCE): constants `kDynKneeDb 6`, `kDynSlope 1`, `kDynDeadbandDb 0.02`, `kDynArmFloorDb 0.01`, `kAutoTauSec 2`, `kAutoFreezeDbfs −80`, plus `kDynPowerFloor 1e-30` and `kAutoRelOffsetDb 30`. `gainComputer (L, T, range, W, s)` (literal 0.0 at x ≤ −W/2, at range 0 and on NaN). `dynBallisticCoeff (ms, fs)`. `DynDetector` (prepare / configure / readsLane / run / tick / levelDb / reset (filter | envelope | all)). `AutoThreshold` (prepare (fs, K) / update / isSeeded / average / reset). Header comment states C1, C4 and the K-grid attack quantisation. Also included in the designer-harness TU (compile check only).
- **2.2** `BandInput::dynArmed = false` (default member initialiser), compared in `sameBandInput`, continuous in `classifyBandChange`. `SlotBand::setDynOffset` writes both slots (the off slot too, so any later `configure` / `snapTo` carries the live offset). `gainIsZero` = gain type && gEff == 0 && `! dynArmed` (one function, so all four call sites). `SlotBand::prepare` zeroes both slots' offsets. Header notes rewritten; `Band.h` comments only.
- **2.3** processor: `DynSnapshot` (5 floats, read per band at step 4; `BandSnapshot` / `RawBand` / memcmp untouched), `DynState[24]` (detector, auto threshold, rangeEff, threshold, auto, armed, published, Q12 key), `dynLiveDb[24]` / `dynArmedFlag[24]` relaxed atomics. Armed rule and `rangeEff = range × scale / 100` (sanitised scale, product then quotient). `tickDynamics` runs on a tick **before** the band control ticks; the detectors run read-only on `work[lane] + pos` before the band loop; Q12 resets; goIdle and step 8 reset.

### Deviations / interpretations

1. **Disarm writes 0.0 once.** "A disarmed band never calls `setDynOffset`" is kept for a band that was never armed (its offset stays the initialiser). A band that *goes* disarmed (range under the floor, gainless type, disabled, band bypass) gets one `setDynOffset (0.0)` at that block start, **before** its request, only if its published offset is not already 0. Without it the last offset would stick and the band could never sleep. goIdle does the same (`releaseDynamics`) for every band with a non-zero published offset.
2. **Any disarm resets the detector and the auto average** (Q12 lists gainless / inactive / bypass; a range taken under 0.01 dB is treated the same way). Re-arming starts from rest.
3. **A `dynArmed` change alone is a request** (`changed || armedChanged`), so arming a 0 dB sleeping band takes the existing wake path; the snapshot stays the v1 one.
4. **Extra accessors for W4:** `getBandDynLiveDb (b)` and `isBandDynArmed (b)` (the display feed). `getBandDynAutoAvgDb` returns **NaN while unseeded**.
5. **Detector self-heal:** `DynDetector::tick` resets the filter and envelope if a follower is non-finite, besides the step-8 path. `gainComputer` returns 0.0 on a NaN level.
6. **Auto Gain:** unchanged code, but `AutoGain::isDirty` uses `sameBandInput`, so an arm / disarm edge marks a band dirty once: one re-evaluation of the same design (same target, bit for bit). Detector motion never changes `desired`, so DY-ag should hold as planned.

### Notes for the rows agent (2.4 / 2.5 / 3.1)

- **Hooks** (audio-thread state, read between blocks): `getBandDynOffsetDb (b)` (current slot), `getBandDynLevelDb (b)` (level at the last tick; −300 at rest), `getBandDynAutoAvgDb (b)` (NaN unseeded), `getBandDynLiveDb (b)`, `isBandDynArmed (b)`. b is 0-based.
- **Driving it:** set `bNN_enabled` 1, a gain type, then `bNN_dyn_range` (and threshold / auto / attack / release) through the APVTS; the engine reads them at the next block start. Armed needs |range × gain_scale / 100| ≥ 0.01 dB. `w2-smoke/smoke.cpp` is a minimal working driver (`setValueNotifyingHost (convertTo0to1 (v))`).
- **Timing:** the level is formed at each tick from samples up to the tick; the offset is published at that tick and the band interpolates to it over the next K samples (16 / 32 / 64). Detector ballistics and the key filter are configured at block starts only.
- **Deadband in DY-gc:** the realised steady-state offset can sit up to 0.02 dB from the closed form (the smoke's −11.983 vs −12). Inside the 0.1 / 0.2 dB tolerances, but the closed form should not expect the cap to be hit exactly. For exactness, rows that need it can read `getBandDynLevelDb` and compare `gainComputer` against the offset ± 0.02.
- **Auto seeding:** after a reset, the first tick above −80 dBFS seeds the average, which is usually mid-attack (−30 dB vs −6.7 dB steady in the smoke). With Auto On the band then cuts hard for a few τ. That is the plan's rule; flag it for the hands-on if it reads wrong.
- **Mono layout:** the detector runs lane 0 only (effective placement Stereo).
- **Mutant hooks:** `kDynDeadbandDb`, `kDynKneeDb`, `kDynSlope` are named constants in `Dynamics.h`; the max-link is in `DynDetector::tick`; the Gain Scale product is in step 4 (`rangeProduct`); the placement reset is the `hasKey` block in step 4; the offset write before the band ticks is the first loop under `phase == 0`.
- **`setAllRandom`** draws random dyn values: any new row that expects static audio from a random state must zero `bNN_dyn_range` (or disable the bands).
