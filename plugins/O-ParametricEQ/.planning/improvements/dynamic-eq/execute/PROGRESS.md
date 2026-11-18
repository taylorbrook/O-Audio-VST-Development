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

## Wave 2 rows + Wave 3

Run 2026-11-17 on HEAD `aa77760d`. Tasks 2.4 (DY rows), 2.5 (mutants), 3.1 (CPU early reading). No design path changed. The only Source change is three read-only test accessors on the processor (`getBandSleepCount`, `getBandWakeCount`, `getBandStructureMismatchCount`) for DY-s / DY-z.

### Gates (fresh objects, `w2-rows/`, `battery-harness.sh` + `--long`)

| Check | Result |
|---|---|
| build | rc 0; harness warnings = the 5 pre-existing ones; none new in Source |
| designer | 150 / 0 / 18 |
| render default | **217 PASS / 2 FAIL** (197 + 22 new rows; FAIL = DY-xg, DY-xp, see "Open finding") |
| render `--long` | **217 / 2**, the same two |
| I1 | sessions 16 / 16 vs 0.5.0, `sessions.sha` byte-identical to `w2/`; XR-lid / XR-lidn PASS; V1 48 / 48; N1e HASH `6274ff9b5b0e488a` |
| params dump vs golden | byte-equal |

### DY rows (`--rowsdy` runs only these)

Closed forms re-stated in the harness (`dyOver`, `dyOffset`, `dyGain`, `dyToneLevelDb`); key filter = `lrMap`. `dynRefRender` = the band's own offset trajectory (hook read in blocks of K) designed on every sample with the one-interval lag; hard = each tick's design at once.

| Row | Result | Control |
|---|---|---|
| DY-0 | 200 states x 3 renders memcmp-equal; 600 / 600 offset reads +0.0 by bit pattern, none armed | DY-0n 189 / 189 eligible states differ at range -1 |
| DY-gc | 1008 / 1008 (4 types x 5 placements + mono x +-12 x 21 levels); worst 0.016 dB outside the knee, 0.012 inside (tolerance 0.1 / 0.2 + deadband) | DY-gcn (s = 0.9) 48 / 48 cases miss, 180 readings out |
| DY-gs | 50 / 200 / 25 % scale the range; 0 % disarms | (mutant W10) |
| DY-ta / DY-tr | 1 / 10 / 100 ms -> 1.016 / 10.01 / 100 ms; 50 / 150 / 1000 -> 50.01 / 150 / 1000 ms | (mutant W13) |
| DY-auto | tau 2.00 s; raw -36 -> -6.015 dB; 5 s silence bit-equal; unseeded +0.0; placement unseeds | (W09, W11, W16) |
| DY-k | 500 / 500, worst 1.13x; stimulus live (span >= 11 dB, offset moving on >= 35.5 % of ticks) | DY-kh 500 / 500 >= 10x, least 11.6x |
| DY-kerr | 500 / 500 <= -60 dB re peak, worst -75.8 dB | (mutant W02b) |
| DY-z | Bell / LS / HS / Tilt 96: 0 structure mismatches, ~1.0x, 6 - 12 crossings of 0 dB | crossings >= 4 |
| DY-x (Bell <> High Shelf) | d2 1.0 - 1.2x, kappa 1.02x, level within 0.1 dB | hard 113x / 4.4e4x |
| **DY-xg (Bell <> Low Cut)** | **FAIL** d2 9x (1 kHz) / 1260 - 2070x (50 Hz); kappa 5.3 - 9.2x | hard 129x / 5.6e4x |
| **DY-xp (Stereo <> Mid)** | **FAIL** d2 9.2x / 1280 - 2100x; kappa 6.8 - 9.2x | hard 77x / 3.2e4x |
| DY-xr | Q12 through the hooks 4 / 4 (gainless: +0.0, -300, NaN, disarmed; type: envelope kept; placement: reset; re-arm from rest) | (W11, W15) |
| DY-s | asleep at range 0; wakes 1, acts -6 dB; armed silence +0.0 and awake; disarm: asleep, 1 sleep, memcmp pass-through | (W04) |
| DY-nan | NaN / +inf finite from the next block; 60 s silence 24 / 24 offsets +0.0; denormal tail; recovers | (W06) |
| DY-blk | blocks 32 / 64 / 512 / 2048 / 1 / random bit-identical, 12 bands acting | differs from range 0 |
| DY-ag | worst 1.6e-6 dB over 130 k samples, AG -1.63 dB | (W12) |
| DY-a | 0 allocations / 0 frees in 420 windows | DY-an planted 1 / 1 |

### Open finding (Taylor call): DY-xg, DY-xp

Rows kept strict and red (S1 precedent), not loosened. Both are consequences of accepted design, not of a bug:
- **DY-xg, Bell -> Low Cut (A -> B):** deviation 1 writes the offset 0.0 to both slots before the request, so the OUTGOING Bell slot jumps from -12 to 0 within one K interval (0.33 ms) at fade weight ~1. d2 by direction: A -> B 9x (1 kHz) / 1260 - 2070x (50 Hz); B -> A (re-arm from rest, attack 10 ms) 1x / 8 - 36x.
- **DY-xp, Stereo <> Mid:** the Q12 placement reset zeroes the envelope, the offset goes to 0 at the next tick, then re-attacks to -12 in about 1 ms: both directions 6 - 9x (1 kHz), ~1000 - 2100x (50 Hz).
- Same mechanism, not gated: band enable / band bypass disarm (fade to off with the outgoing slot jumping), and any range / threshold / Auto edit (the gain computer caps at once: the offset moves in one interval, no ramp).
- Options for Taylor: (a) on a disarm to a gainless / inactive state, freeze the outgoing slot's offset for the fade and write 0.0 at the fade end; (b) placement change: reset the key filter only, keep the envelope (as a type change does); (c) a short offset slew (a few ms) on the reset / disarm / edit paths. Each changes the design path, so none was done.
- DYN-04 ("type switches with dynamics active stay click-free") is not met until one is taken.

### DY-autoseed (INFO, for the hands-on)

Bell 1 kHz, Auto On, thr raw -30 (at the average), range -12, 10 / 150 ms, steady tone:
- The average seeds on tick 1 after a reset, mid-attack: **21 dB under** the closed-form level (23.4 dB under the measured steady level).
- Offset at 0.1 / 0.5 / 1 / 2 / 5 s: -12 / -12 / -12 / -8.65 / -2.02 dB; steady -0.75 dB. Largest excess -11.25 dB.
- Within 1 / 0.5 / 0.1 dB of steady after 5.4 / 6.6 / 10.0 s.
- Identical for "tone starts on an armed band" and "armed while the tone plays" (arming resets), and at -10 or -30 dB (it is relative).
- Resets that re-seed: prepareToPlay (some hosts call it at every transport start), disarm, placement change, global bypass (goIdle), the non-finite path. A pause in playback (silence) does not: the average freezes.

### Other findings (INFO)

- **Follower bias:** with attack < release the branching power follower rides a tone's peaks. At 10 / 150 ms a steady tone reads **+2.3 dB** over its RMS (40 Hz and 1 kHz alike), so the effective threshold sits 2.3 dB lower than the dial for tones. With attack == release the bias is 0 (DY-gc runs symmetric for that reason).
- **Ripple:** offset ripple 0.15 - 0.16 dB p-p at 40 Hz (x = 10 dB, either ballistics), 0 at 1 kHz (inside the deadband).
- **Deadband swallows small ranges:** an armed band whose whole offset is under 0.02 dB never publishes (DY-0n state 86: gain_scale 1.53 %, range -1 -> -0.015 dB). Harmless; DY-0n eligibility is gain_scale >= 5 %.

### Mutants (Task 2.5, `mutants-w2/`)

`mutants-w2.py` (shape of verify-4.1/mutants41v.py; scratch tree + execute-4.1's build-scratch-harness.sh, `--rowsdy`; a catch counts only by a row that PASSes in the control). Control: 22 rows, FAIL DY-xg / DY-xp only. **17 / 19 caught**, 2 argued equivalent:

| Id | Mutant | Caught by |
|---|---|---|
| W01 | disarmed offset `0.0 * x` (-0.0) | DY-0 |
| W02a | configured slot designed without the offset | SURVIVED (equivalent, below) |
| W02b | setDynOffset after the bands' control ticks | DY-kerr |
| W03 | setDynOffset current slot only | DY-x |
| W04 | gainIsZero without `! dynArmed` | DY-s |
| W05 | knee W = 0 | DY-gc |
| W06 | no exact-0 publish | DY-nan, DY-s |
| W07 | Stereo sum-link | DY-gc |
| W08 | detector post-EQ | DY-gc |
| W09 | auto unfrozen in silence | DY-auto |
| W10 | range not scaled by gain_scale | DY-gs |
| W11 | no reset on placement change | DY-xr, DY-auto |
| W12 | Auto Gain fed the live curve | DY-ag |
| W13 | attack / release swapped | DY-ta, DY-tr |
| W14 | slope 0.9 | DY-gc |
| W15 | disarm does not write 0.0 | DY-s, DY-xr |
| W16 | Auto mapping without + 30 | DY-auto |
| W17 | no arm floor | DY-0 |
| W18 | detector self-heal removed | SURVIVED (equivalent, below) |

- **W02a equivalent (bounded):** every `configure` that runs at full weight sees an offset of 0 anyway (startSettled after goIdle released it; a wake: only unarmed bands sleep). Otherwise it is the incoming slot of a structural fade, whose offset arrives at its first tick, K samples in, at a fade weight <= 7e-4 (-63 dB).
- **W18 equivalent (defence in depth):** with float input a follower can go non-finite only from a non-finite input sample. That sample also reaches the armed band on the same lane, whose state then stays non-finite to the chunk end, so step 8 resets every armed detector in the same chunk.
- Source restored: the mutants ran on scratch copies; `cmp` of PluginProcessor.cpp before / after is equal, and `git diff -- Source` shows only the three accessors.

### Wave 3: CPU (Task 3.1, `w3-g10/`)

`--g10` alone, Release, QoS USER_INTERACTIVE, 60 s x 3, median. Load average 3.65 before, 3.75 after: no build or harness running; user apps idle (Chrome, Unreal Editor, Finale, Max at 2 - 6 % each). M4 Max, 16 cores (the timing thread is single).

| Mode | Median | Line (C3) | |
|---|---|---|---|
| G10a (ref) | 2.796 % | <= 10 % | PASS |
| G10b (ref) | 5.318 % | <= 35 % | PASS |
| G10j 24 HS 96, all armed and moving | **17.56 %** | <= 35 % | PASS |
| G10k 24 Bells, all moving | **3.415 %** | <= 10 % | PASS |
| G10l 24 armed Bells below threshold | **1.302 %** | <= G10a + 5 = 7.80 % | PASS |

G10c / G10d / G10d0 PASS; G10i 28.0 % INFO (unchanged). First measurement passed, so no re-measure and no deadband ladder: **`kDynDeadbandDb` stays 0.02 dB.** G10j / k: Auto On at the average, range -24, 1 / 20 ms, AM noise (+-20 dB, 3.9 Hz, looped).

### Deviations

1. **DY-k stimulus:** a 4 Hz AM **tone** (100 Hz), no noise, and **2 / 20 ms** ballistics.
   - White noise's own second difference (~2.4x its RMS per sample) hides any coefficient step.
   - At 10 / 150 ms the follower rides the AM's peaks and pins the offset at the range. The first run's hard control read 1x (vacuous); fixed before gating.
   - At 200 Hz the first-order Tilt's hard control read 6.8x, so the tone is 100 Hz (least hard 11.6x).
   - Band frequencies: Bell 100, LS 200, HS 50, Tilt 800 Hz.
2. **DY-gc:** attack = release = 100 ms (the closed form is exact only for a symmetric follower; the bias is reported as INFO). The gain is read at an acting frequency: Bell f, LS f / 10, HS and Tilt 10 f. A Tilt's gain at its pivot is ~0 dB whatever the offset. Tolerance = 0.1 / 0.2 dB + `eq::kDynDeadbandDb`.
3. **DY-ta / tr / auto:** a DC level through the Low Shelf's key (a 12 dB/oct low-pass at 10 kHz), so the follower is a pure one-pole.
4. **DY-x split** into DY-x / DY-xg / DY-xp so a mutant can be scored against the passing transition. Added DY-xr (Q12 hooks), DY-kerr (catches a one-tick lag: kappa cannot), DY-gs (gain_scale; W10 had no row) and DY-auto's mapping check (W16 had no row).
5. **Processor:** three read-only test accessors (sleep / wake / structure-mismatch counts). They do not affect audio: I1 holds.

### Next

- Taylor's call on DY-xg / DY-xp (options a - c above), and on the autoseed behaviour.
- Then W4.

## Taylor calls (W2): click fix targeted + edit slew; auto fast-start, 2026-11-17

Design-path changes authorised for exactly these two items. Evidence is in `w2-fix/` (battery), `w3-g10-fix/` (CPU) and `mutants-w2/` (re-run).

### What changed (RESEARCH conformance)

1. **Click fix (a), outgoing freeze.** Amends RESEARCH Q12 "Crossfades: both slots receive the same offset every tick".
   - `SlotBand` keeps `dynTarget`, the latest offset.
   - During a crossfade `setDynOffset` writes only the incoming slot. The outgoing slot keeps its offset until it is retired; `finishFade` then gives it `dynTarget`.
   - `configure` writes `dynTarget` before `snapTo`.
   - A never-armed band is never written: `dynTarget` stays the initialiser 0.0. DY-0 is memcmp-equal and +0.0 by bit pattern.
2. **Click fix (b), placement change.** Amends Q12 "placement change: reset all".
   - The key filter resets; the envelope is kept.
   - The auto average keeps the existing rule (reset), so it re-seeds at the next tick on the kept envelope's level. No row broke on that.
   - The step counts as an edit (slewed).
3. **Click fix (c), edit slew.**
   - `kDynEditSlewMs` = 5 ms, a raised cosine over `dynEditSlewTicks` (15 ticks at 48 / 96 / 192 kHz).
   - Edits of range / gain_scale (rangeEff), threshold, Auto and placement: the residual (old output minus new target) slews to 0.
   - Disarm: the detector and average reset at once (accepted deviation 2). The published offset then slews to exactly 0.0 (`releasing`, `beginRelease`), and the band may sleep after that (DY-s).
   - Arm: the target is scaled in from 0 over the slew.
   - Detector-driven motion is not slewed (DY-kgc: every tick equals the gain computer of its own level, within the deadband).
   - Supersedes deviation 1 ("a disarm writes 0.0 once").
4. **Auto fast-start.** Amends RESEARCH Q5.
   - After a seed, `AutoThreshold` runs at `kAutoFastTauSec` 0.1 s for `kAutoFastWindowSec` 0.5 s of updates, then at 2 s.
   - Frozen in silence and unseeded behaviour are unchanged. DY-auto still reads tau 2.00 s (it measures after the window).

The `Dynamics.h` header comment and the `SlotBand.h` offset note are rewritten for this.

### Rows

- **New:**
  - DY-xe (edit steps).
  - DY-kgc (detector motion unslewed).
  - DY-autoseed is now a gated row, with control DY-autoseedn.
- **Amended:**
  - DY-xr: the outgoing slot is frozen through the fade and reads +0.0 after it; a placement change keeps the envelope and re-seeds the average.
  - DY-auto: a placement change re-seeds the average on the kept level.
  - DY-s: the offset reaches +0.0 within 10 ms (the 5 ms slew).

| Row | Result |
|---|---|
| DY-xg A -> B (Bell -> Low Cut, disarm) | **d2 1.10 / 1.18x** (was 1260 / 2070x); 1 kHz 1x |
| DY-xp | **PASS**: d2 1.04 - 1.07x, kappa 1.06x (was 1280 - 2100x) |
| DY-xe | **PASS**: 1 kHz kappa 1.13 - 1.85x; level within 0.1 dB; enable / bypass disarm d2 1.0 - 1.06x at both tones; hard 27.8 - 202x |
| DY-kgc | PASS 500 / 500, worst 0.01995 dB (deadband 0.02) |
| DY-autoseed | **PASS** 4 / 4; the re-stated average matches the engine to 1e-6 dB |
| DY-autoseedn | control fires 4 / 4: without the fast window, 6.54 s to within 0.5 dB |
| **DY-xg B -> A (Low Cut -> Bell, re-arm)** | **still FAIL at 50 Hz: d2 8.4x (block 32) / 36.6x (block 512)**; 1 kHz 1x |

### Open: the re-arm onset (DY-xg B -> A), Taylor call

What it is:
- Not the slew and not the crossfade machinery: the figures are identical with and without the click fix (8.4 / 36.1x before).
- The re-arm starts the detector from a reset envelope (deviation 2: any disarm resets). A 50 Hz Bell's band-pass key rings up over several ms, so the offset's 0 -> -12 onset lands 6 - 9 ms into the incoming slot's 20 ms fade-in.
- It depends on the tone's phase, not on the block size. Aligning block-32 edits to the 512 grid reproduces 36.6x.

What was tried:
- A 20 ms arm slew (experiment only, reverted): 2.3x / 15x. It still fails, because a multiplicative ramp over a step-like target is still a step.
- Arithmetic: any 12 dB gain motion faster than about 30 ms at full weight exceeds 2x d2 on a 50 Hz tone (the corners of the per-K-tick interpolation).

Taylor's options:
- (i) Keep the envelope across a disarm to a gainless / inactive state (amends deviation 2), so a re-arm resumes instead of re-attacking.
- (ii) Hold the offset at 0 for an arm through a fade, then a ~30 - 40 ms raised-cosine arm ramp.
- (iii) Accept the re-arm onset as detector motion and score DY-xg B -> A against a same-trajectory reference (as DY-k), keeping d2 <= 2x for A -> B.

The same re-arm onset shows on re-enable / band un-bypass at 50 Hz: 5.9x / 24.6x, printed in DY-xe, which gates the disarm direction as specified.

### DY-autoseed numbers (fast-start)

Bell 1 kHz, Auto On at the average, range -12, 10 / 150 ms; the same in all 4 cases:
- Seeded 21 dB under the closed-form level (tick 1).
- Offset at 0.1 / 0.25 / 0.5 / 1 / 2 s: -9.21 / -2.16 / -0.84 / -0.82 / -0.80 dB; steady -0.76 dB.
- Within 1 / 0.5 / 0.1 dB of steady after **0.28 / 0.34 / 0.49 s** (was 5.4 / 6.6 / 10.0 s).

### Mutants (re-run, 24)

The control fails DY-xg only. **22 / 24 caught**:
- New: W19 (no outgoing freeze) by DY-xr, DY-xe; W20 (full reset on placement) by DY-xp, DY-xr, DY-auto; W21 (no edit slew) by DY-xe; W22 (slew applied to detector motion) by DY-kgc; W23 (fast window off) by DY-autoseed.
- The earlier 17 re-anchored to the new code: W03 is now caught by DY-xr; the rest as before.
- **W02a** (configure without the `dynTarget` write) is now an exact redundancy. Every path keeps an off slot's offset equal to `dynTarget`: non-fading writes go to both slots, fading writes go to the incoming one, and `finishFade` writes the retired one. The latched-request configure at a fade's end therefore already sees `dynTarget`.
- **W18** is equivalent as argued before.
- Source was verified unchanged after the run (`cmp`).

### Gates after the Taylor calls (fresh objects, `w2-fix/`, `w3-g10-fix/`)

- Build: rc 0. The harness warnings are the pre-existing ones; none in Source.
- **Render: default 222 PASS / 1 FAIL, `--long` 222 / 1.** 197 + 26 DY rows; the one FAIL is DY-xg (the re-arm onset above).
- Designer: 150 / 0 / 18.
- I1 holds: sessions 16 / 16 against 0.5.0, `sessions.sha` byte-identical to `w2/`; XR-lid PASS; V1 PASS; N1e HASH `6274ff9b5b0e488a`.
- `--g10` alone (load average 2.76 before, 3.56 after; Unreal Editor idle at about 12 %). All C3 lines PASS, the deadband stays 0.02 dB:

| Mode | Median |
|---|---|
| G10a | 2.789 % |
| G10b | 5.519 % |
| G10j | 17.43 % |
| G10k | 3.375 % |
| G10l | 1.237 % |

### Taylor call (W2): re-arm onset scored as detector motion, 2026-11-17

No DSP change. A band that arms through a crossfade (Low Cut -> Bell, re-enable, band un-bypass) starts its detector from rest, so the offset's onset during the fade-in is detector motion. It is now scored like DY-k.

- **DY-xg** keeps the 2.0x d2 limit on the disarm step only (A -> B, 1.10 / 1.18x). The B -> A figures stay printed: 8.4 / 36.6x at 50 Hz.
- **DY-xga** (new): `fadeDynRefRender`.
  - The reference: the outgoing side is static (`refApply`, or the dry input). The incoming Bell is designed on every sample along the band's own offset trajectory (`getBandDynLiveDb`, read per K block from the onset), from rest at the fade's first sample, and mixed by `refFadeWeight`.
  - Scope: 3 kinds x 50 Hz / 1 kHz x 8 onset phases over one 50 Hz period.
  - Gate: local 5 ms-frame kappa <= 4.0x the reference, and <= -80 dB re peak from it.
  - Result: **48 / 48, worst 1.01x, worst error -89.3 dB.**
- **DY-xgan** (control): the hard step, the same trajectory with each tick's design applied at once, must read > 4.0x on every 50 Hz onset: **24 / 24, least 13.6x.**
  - The reference fed a wrong trajectory (offset held at 0.0) reads 1.3 - 21x depending on onset phase, so it is printed, not gated.
  - At 1 kHz the onset is invisible against a static fade (about 1x either way), so the control is the 50 Hz set.
- DY-xe's re-enable / un-bypass onsets (5.9 / 24.6x d2 at 50 Hz) are covered by DY-xga. DY-xe keeps gating the disarm direction.

### Hands-on list (from W2)

- The 50 Hz **range / threshold edit steps** read **4 - 66x d2** against the held renders: range -12 <> 0 is 21 - 66x, threshold -30 <> -10 is 3.7 - 5.1x. They are **ungated by spec**: DY-xe scores edits by local kappa at 1 kHz (1.5 - 1.9x). This is a 5 ms raised-cosine move of up to 12 dB on a low tone. Listen for it on bass material when automating range or threshold.
- Auto Threshold after a reset: now within 0.5 dB of steady after 0.34 s. Check the feel on vocals (De-ess) at transport start.

### Gates after the re-arm call (fresh objects, `w2-rearm/`)

- **Render: default 225 PASS / 0 FAIL, `--long` 225 / 0.** That is 197 + 28 DY rows.
- Designer: 150 / 0 / 18.
- I1 holds: sessions 16 / 16 against 0.5.0, `sessions.sha` byte-identical to `w2/`; XR-lid PASS; V1 PASS; N1e HASH `6274ff9b5b0e488a`.
- No DSP change since `c70d8665`, so the G10 readings in `w3-g10-fix/` stand.

## Wave 4 (4.1–4.2)

Run 2026-11-17 on HEAD `7bd95d8d` (tree moved to `65bca981` mid-run: other sessions' phase-26 docs and tooling, no O-ParametricEQ path). Tasks 4.1 and 4.2 only. Wave 5 has not started. Evidence: `execute/w4/`, bench copy `execute/editor-bench/`.

### Gates

| Check | Result |
|---|---|
| Native-function diff (page + preset-manager.js vs PluginEditor.cpp) | identical, **19 / 19** |
| render default | **229 PASS / 0 FAIL** (225 + DM-v1, DM-v1n, DM-dyn, DM-dynn) |
| render `--long` | **229 / 0** |
| designer | 150 / 0 / 18 |
| I1 | `w4/sessions.sha` byte-identical to `w2-rearm/`; sessions 16 / 16 vs 0.5.0; XR-lid / XR-lidn PASS; V1 PASS; N1e HASH `6274ff9b5b0e488a` |
| params dump vs golden | byte-equal |
| G9 (b) | PASS (static packets unchanged; live / span scoring is Task 4.3) |
| editor bench Release (`rel-1`) | 3.3 **ALL-PASS** / 4.1 ALL-PASS / 4.2 ALL-PASS; cold 258.5 ms; E-props 316; E-bind-in / -out n 316 |
| editor bench Debug `--live` | 3.3 / 4.1 / 4.2 ALL-PASS; **0 assertions, 0 leak lines** |
| lockstate | 0 before, 0 after both runs |
| UI gates | check-i18n ALL CHECKS PASS (49); fr-lint CLEAN; zh-lint 0 findings; check-ui-labels ALL CHECKS PASSED; boot-all-uis rc 0, O-ParametricEQ line identical to verify-4.2 |
| build | VST3 / AU / harnesses / bench rc 0; no new warnings (harness: the 5 pre-existing) |

### Task 4.1: DisplayModel

- The change test per band: the 9-float snapshot (unchanged) + `DynSnapshot` (5 raw floats, bit pattern) + `liveTenths` = `lround (liveDb × 10)` while armed, else 0.
- Static input / design are re-made only when the 9-float snapshot changes (the 0.11.0 code path). A dyn-only change re-sends the band without a static design (`getDesignCount` unchanged; span / live designs are counted separately in `getDynDesignCount`).
- `armed` comes from the parameters, not the audio thread's flag: input active && gain type && |rangeEff| ≥ `kDynArmFloorDb`. So it is right with the transport stopped. `rangeEff` comes from a new private processor helper `readDynDisplay (DynSnapshot, gainScaleRaw)`: step 4's statements restated. It is never called on the audio path, and step 4 is untouched.
- `liveDb` = `getBandDynLiveDb (b)`, read only while armed (non-finite → 0).
- span = design at `offsetGainDb (gEff, rangeEff)`; live = design at `offsetGainDb (gEff, liveDb)` when |liveDb| ≥ 0.05 (`DisplayModel::liveDesignFloorDb`).
- `sleeps()` now has `&& ! input.dynArmed`, and `e.input.dynArmed` is set from the armed rule. An armed 0 dB band is `active: true`.
- New read accessors: `isBandDynArmed`, `getBandDynRangeDb`, `getBandDynLiveDb`, `hasLiveDesign`, `getSpanDesign`, `getLiveDesign`, `getDynDesignCount`.

### Packet schema (for the Wave 5 page agent)

Unarmed band: exactly the 0.11.0 packet, byte for byte:
```
{ band, type, placement, active, sections: [[g,k,mL,mB,mH]...], onePoles: [[G,cL,cH]...] }
```
(The editor overwrites `band` with the 1-based index, as before.)

Armed band: the same six keys first, then in this order:
```
dyn:          { armed: true, rangeDb, liveDb, auto }
spanSections: [[g,k,mL,mB,mH]...],  spanOnePoles: [[G,cL,cH]...]
liveSections: [...],                liveOnePoles: [...]     // only while |liveDb| >= 0.05
```
- `dyn` is **absent** (not `armed: false`) for an unarmed band. Absent `dyn` = unarmed.
- `rangeDb` is the EFFECTIVE range (range × gain_scale / 100), the span's offset. The raw range is on the relay.
- `liveDb` is the engine's latest published offset (float → double), 0 at rest. Ring rule: solid at |liveDb| ≥ 0.1.
- `auto` is the sanitised Auto toggle.
- span / live arrays have the same shape and neutral-half rule as `sections` / `onePoles`, so `evalBand` reads them unchanged (wrap them as `{sections: pk.spanSections, onePoles: pk.spanOnePoles}`).
- The span offset is clamped by `offsetGainDb` at ±60 (DM-dyn checks the +60 case).
- No live keys ⇒ draw the composite from `sections` (static).
- A packet replaces the band's previous one entirely: when live keys vanish (release to 0), the page must drop its live curve. `bandPackets[b] = pk` already does that.

### Task 4.2: editor

- `BandRelays` / `BandAttachments` gained `dyn_range`, `dyn_threshold` (slider), `dyn_auto` (toggle), `dyn_attack`, `dyn_release` (slider), in parameter-spec order. The relays are members of `BandRelays` (declared before the WebView and the attachments), registered in `addTo`. The totals are 316 relays + 316 attachments: 170 slider / 74 toggle / 72 combo.
- `getParameterDefaults` now includes the 96 dyn slider IDs (170 total), for Wave 5's double-click reset.
- Timer: no new code path. `poll()`'s change test now includes the live offset and armed state, so the 60 Hz timer emits `eqSections` for those bands. It uses the latest value (no PeakHold), as planned. At rest nothing is emitted: E-idle / E-eq-idle / E-idle33 stay 0.
- **Page (minimal, noted):** `bindBandStates` now binds the 120 dyn states (`DYN_SLIDERS`, `DYN_TOGGLES`, stored in `sliderState` / `toggleState`, listening with `requestRender`). Comments are updated 196 → 316. Nothing is drawn from them and the packet's new fields are ignored. The reason: JUCE relays send `propertiesChanged` only when the frontend creates the state. Without the binding the page holds 196 states, and the bench's E-props / allProps (and so the whole cycle) cannot reach 316. No UI gate needed anything else.

### Bench (`execute/editor-bench/`, copied from verify-4.2)

- `BenchScript.h` expected 316; `Main.cpp` `absentFromGetParameters` reads 316 and no longer counts `bNN_dyn_range` as the "range" UI-state key. `verdict33.py`: E-props / E-bind-in / E-bind-out read 316.
- **Deviation, E-bind-in reference:** the first run (`w4/bench-run1/`) failed E-bind-in on 1 / 316: `b21_dyn_threshold`, page −1.9495296 vs reference −1.9495332 (3.6e-6 dB). The reference was `convertFrom0to1 (getValue())` = from (to (from (v))). That re-round trip drifts by one normalised ULP on ~2 % of draws: the S1 finding, linear ranges included. The attachment sends from (v), which is the value `AudioParameterFloat` stores. The reference is now `f->get()` for floats, and the tolerances are unchanged. Re-run: nBad 0, **maxTextErr 0** (page = stored value exactly). The 196 v1 draws had passed by seed luck. Run 1 serves as the control: the old reference fails.

### How the bench drives armed / moving bands (for 5.3)

- States A / B (`stateA`, `stateB`) set every parameter: dyn range normalised 0.25 – 0.95 → about −15 … +27 dB, non-zero, so **A and B arm every enabled gain-type band**. Without audio the offsets never move: E-preset / E-bind see `dyn` + span keys, no live keys.
- `neutral()` resets every parameter to its default (range 0 → nothing armed). Every 3.3 / 4.1 audio row starts from `neutral()`, so no existing row moves an offset. The Debug `--live` cycles feed noise from the post-tests state (neutral).
- To move an offset for E-dyn-live / E-dyn-fps: `bandSet (b, type, hz, db, q)`, then `setS (bp (b, "dyn_range"), -12)`, `setS (bp (b, "dyn_threshold"), -30)`, `setS (bp (b, "dyn_attack"), 2)`, `setS (bp (b, "dyn_release"), 20)`. Then `feedStart (48000, 512, 2)` and `feedSine (hz, dB)` above threshold, and toggle `feeder.amp` from driver steps (e.g. every 100 ms between −40 and −6 dBFS) for continuous motion. Read `proc->getBandDynLiveDb (b - 1)` for the truth, and count `emits` (the `onEqSections` hook) for the emit rate.
- An armed band in a held level settles inside the 0.02 dB deadband / one tenth, so it stops emitting: a moving row must keep modulating.

### Render rows added (`--rowsdm` runs only these)

- **DM-v1** PASS 1203 / 1203. 3 layouts × 16 states × 24 bands = 1152 packets, byte-equal (JSON) to `dmPacketV1`. `dmPacketV1` is 0.11.0's packetFor restated, fed a design made from `effectiveBandInput` with the 0.11.0 sleep rule. The states cover every unarmed form: dyn defaults, range 0, ±0.004, gainless type, disabled, bypassed, gain_scale 0. A dyn-only edit re-sends all 24 byte-equal with 0 designs; no edit → empty.
- **DM-v1n** control 12 / 12: a flipped `active` and a 1e-9 coefficient change are seen. An armed band differs from v1, and equals v1 once its five dyn keys are stripped (the static half is unchanged).
- **DM-dyn** 15 / 15: dyn fields; span incl. gain_scale 200 and the +60 clamp; key order; armed 0 dB active. Live at T + 6 = −5.998 dB, re-sent only when its tenth moves. Loud → −12. Silence → +0.0, no live keys. Range 0 / Low Cut → the 0.11.0 packet.
- **DM-dynn** control 3 / 3.
- Scratch mutants (run on edited copies; source restored, `cmp`): dyn keys on unarmed → DM-v1 + DM-dyn FAIL; sleeps without `! dynArmed` → DM-dyn; live left out of the change test → DM-dyn; span from the unscaled range → DM-dyn. 4 / 4 caught.

### Notes for Wave 5

- The page's create-band path (`index.html` near the `toggleState[bid(b,'enabled')].setValue(true)` block) does not reset the dyn params. A deleted band that is re-created keeps its old range / threshold / Auto. Decide in 5.1 whether delete or create resets them (the gestures would then need the same treatment as freq / gain / q).
- The payload doc comment above `onEqSections` is still the 0.11.0 one (5.2 updates it; use the schema above).
- `rangeDb` in `dyn` is effective; the strip's Range field shows the raw relay value.

## Wave 5 (5.1–5.2)

Run 2026-11-17 on HEAD `9a0e2db1` (fca2c618 + other sessions' commits, no O-ParametricEQ path). Tasks 5.1 and 5.2 only: 4.3, 5.3 and the Wave 6 localisation are not done. Page-only change (`Source/ui/public/index.html`, `js/i18n.js`); no C++ touched. Evidence: `execute/w5/` (logs, `screens/`, `bench/`, `tools/`).

### 5.1 Strip row 2 "Dynamics"

- **Layout.** `#dyn-row` sits absolutely in the strip's bottom band; `#strip` gains `padding-bottom: 8 + 45 px`, so row 1 is centred in the same 75 px content box as 0.11.0. Row 1's DOM, widths and its position relative to the strip top are unchanged (rects compared against a pre-change capture: identical x / w / h / y-from-strip-top at 800 and 960, en / fr).
- **Alignment by construction.** Row 2 is the same flex skeleton as row 1, item for item: a 44 px band-column spacer, a rule, a Type-like cell (0 1 132, min 124), three `.cell.num` (min 72 / 60 / 48), a Slope-like cell (0 1 100, min 88), a rule, a 136 px placement spacer and a 102 px actions spacer (margin-left auto). Same bases, limits and gap → same widths. Measured: every row 2 edge (cells, fields, both rules) on its row 1 edge, **worst delta 0 px**, widths 800 … 1600 in 37 px steps × en / fr / zh (`tools/align-sweep.js`). The two spacers carry the row 1 placement / actions widths as numbers: change them with those cells (CSS comment says so).
- **Order (deviation from the PLAN's list order):** Dynamics caption + **Auto threshold** toggle (Type column), **Threshold** (Frequency column), **Range** (Gain column), **Attack** (Q column), **Release** (Slope column). Threshold needs the 72 px column at 800 × 500 ("−30.0 dB rel" is 67 px with the row's 3 px field padding; the Gain column is 60), and Range fits the 60 ("−30.0 dB" 53). Auto sits beside Threshold, which it modifies. The placement / actions columns are empty in row 2.
- **Heights.** `--strip-h` 76 → **129 px** (1 + 15 + 45 + 8 + 45 + 15): row 2 is the field row's 45 px, 8 px under row 1's fields (row 1 field bottom → row 2 caption top = 8 px), 15 px above the window edge like row 1's. The display row absorbs 53 px:

| Window | strip | `#display` | plot height (display − 34 px gutters) |
|---|---|---|---|
| 800 × 500, 0.11.0 | 76 | 340 | 304 |
| **800 × 500, W5** | **129** | **287** | **251** |
| 960 × 600, 0.11.0 | 76 | 440 | 404 |
| **960 × 600, W5** | **129** | **387** | **351** |

  At 800 × 500 the ±12 grid, the 6 dB labels, nodes, readout and span all still read (screens/800x500-*); no STOP. Raising `kMinHeight` stays Taylor's call (Risk 7).
- **Fields** via `bindField` (drag, wheel, keys, double-click reset to `getParameterDefaults`, typed entry). Formats: range / threshold `fmtDb`; attack / release `fmtMs` = ParamText `msToText` (2 / 1 / 0 decimals, thresholds on the value as shown). **Threshold with Auto on** shows raw + 30 with the unit label "dB rel" (`unit.dbRel`, written by `setLabel` and unbound again when Auto goes off); typed entry opens at the shown value and takes the offset off before the clamp ("+6" → raw −24, probed).
- **Gainless types:** the four fields and the toggle get `.off` (the `.field.off` hatch; a new `.tog.off` with the same hatch and dashed border), read "—", `aria-disabled`, and are inert (bindField's `state()` already refuses `.off`; the toggle click checks it). Never hidden.
- **No band selected:** row 2 hides with row 1 under the hint (`#strip.empty .cell / .vr`, the existing policy); its fields reset to "—".
- **Delete / re-create policy:** delete only disables the band and leaves every parameter, so it **leaves the dyn params too** (no change; comment on `deleteBand`). The empty-chip re-create keeps the stored settings, dyn included (the band-delete tooltip's promise). The **plot-click "fresh bell"** path, which already resets type / placement / bypass / Q, now also returns the four dyn sliders to their defaults and Auto to off, writing only those that differ (no automation from a band already at defaults; the bench's create rows start from neutral). Probed in the stub (`tools/create.js`, `tools/func.js`).
- **Tooltips** (five: four fields + toggle), the Threshold one carries C4: "Listen plays what the detector hears."
- **i18n.** en strings for the five tips, `label.dynamics`, `unit.dbRel`, `label.readoutDyn`. fr-lint lints sameAsEn copies for typography, so English placeholders failed it (T2 / T6 / T7 / G1): **fr is a Claude draft at `reviewed: false`** (Seuil auto, Seuil, Plage, Attaque, Relâchement, Dynamique; glossary forms), the two unit tokens sameAsEn. zh: glossary titles (自动阈值, 阈值, 范围, 起音, 释放, 动态) over the English bodies, at 'mt'. Wave 6 reviews / writes them; `i18n-states.json` and the ui-stub overrides are untouched (Wave 6).
- **Width budget at the widest language:** nothing in row 2 is content-sized. Captions are nowrap in flex columns: the widest is fr "RELÂCHEMENT" 82 px in the 88 px Release column at 800; "AUTO THRESHOLD" 110 px in the 124 px toggle (6 px padding).

### 5.2 Display

- `bandDyn(b)` reads the packet's `dyn` (absent = unarmed).
- **Span:** per armed, enabled, unbypassed band, the region between the static and the span responses, band pigment α 0.10 (`traceBetween`, NaN points above Nyquist left out). Reads both ways (Bell −9 cut, High Shelf +6 boost at the plateau; screens).
- **Live:** the band line and wash use the live response when `liveSections` is present; `composeSum(..., live)` composes those bands from it. `live` is an optional 5th argument: absent = all static, the 0.11.0 call (G9 (b) calls it with 4 and still PASSES; its control 6 active-filter line is unchanged).
- **Ring:** r + 4.5 px, 1 px, band pigment, solid at |liveDb| ≥ 0.1, dashed [2, 2] below.
- **Readout:** "… · ±x dB dyn" from `dyn.liveDb` (signed, 1 decimal; "0.0 dB dyn" at rest), through the hidden `#readout-dyn` setLabel element (`label.readoutDyn`, `{db}` token, markup default with `data-i18n-vars`), whose text the canvas draws.
- `onEqSections` doc comment rewritten to the W4 schema; one draw per frame unchanged.
- **Response cache (added for cost):** `respCached` keeps each band's static and span responses while the rate, the frequency grid and every section number are unchanged; the live response is evaluated fresh (caching it measured slower). Informal headless reading (`tools/fps.js`: 1600 × 1000, 24 bands × 8 sections, Pre+Post frames and eqSections at 60 Hz, 5 s): frame callback median / p99

| | before W5 | W5, no cache | W5, cache |
|---|---|---|---|
| 24 static bands | 1.8 / 2.2 ms | 1.8 / 2.2 | **1.0 / 1.3** |
| 24 armed bands, live moving every frame | — | 4.0–4.2 / 5.0–5.6 | **2.1–2.2 / 3.1–3.7** |

  Frame rate identical in every mode (285–290 frames / 5 s). The real-WKWebView E-fps row (static drag) is in the bench below; the armed-band row is E-dyn-fps (5.3).

### Gates (`execute/w5/`)

| Check | Result |
|---|---|
| render default / `--long` | **229 / 0**, 229 / 0 |
| designer | 150 / 0 / 18 |
| I1 | `sessions.sha` byte-identical to `w4/`; sessions 16 / 16 vs 0.5.0; XR-lid PASS; N1e HASH `6274ff9b5b0e488a`; params dump = golden |
| G9 (b) | PASS (re-run after the cache change) |
| check-i18n | ALL CHECKS PASS (49) |
| fr-lint / zh-lint | CLEAN 0 / 0 findings |
| check-ui-labels | ALL CHECKS PASSED |
| boot-all-uis `--strict-tips` | rc 0; O-ParametricEQ aria 29 → 34, i18n 30 → 37; 0 dead bindings |
| PN1 | PASS |
| overflow probe (nowrap, every strip element) | 0 in all 24 shots; document scroll extent = viewport |
| screenshots | `w5/screens/`, 2 sizes × en / fr / zh × gain / gainless / Auto / none (2x JPEG); each looked at |
| editor bench Release `rel-1` (after the cache change, rebuilt) | 3.3 **ALL-PASS** / 4.1 ALL-PASS / 4.2 ALL-PASS; cold 297 ms; E-props / E-bind 316; E-fps rAF 17.0 / 19.0 ms, draw() 8 / 9 ms (W4: 17.0 / 20.0, 8 / 9); E-draw 7 / 9 ms |
| editor bench Debug `--live` | 3.3 / 4.1 / 4.2 ALL-PASS; **0 assertions, 0 leak lines** |
| lockstate | 0 before, 0 after both runs (both bench runs: the first, before the cache, also ALL-PASS) |

### Visual notes for Taylor (not changed, flagged)

1. **Selected + dynamic node:** the ink selection ring (r + 3, 1.2 px) and the pigment dyn ring (r + 4.5, 1 px) leave ~0.4 px between them, so a selected dynamic node reads as one heavy two-colour outline (crop at 4x: legible, but cramped). r + 5.5 for the dyn ring on the SELECTED node only would separate them; the spec says r + 4.5, so left as specified.
2. The listen halo (r + 5 ± 2) sweeps over the dyn ring on a listened dynamic band.
3. The node stays at the band's static gain (the parameter handle) while the live curve sits elsewhere: at −5 dB live a +3 dB bell's node floats ~8 dB above its drawn curve. Intended (the span fill joins them), but worth a look in the hands-on.
4. The static curve of a band with a live response is not stroked; its shape shows only as the span fill's edge.
5. Row 2 leaves the placement / actions columns empty (by design of the column map).
6. fr / zh row 2 text and the "dB rel" / "dB dyn" tokens are W5 drafts (fr) and English (zh bodies, unit tokens) until Wave 6.

### Not done here (by scope)

4.3 (G9 live / span + control 7), 5.3 (E-dyn-* rows, 4 page mutants), Wave 6 (glossary, fr review, zh bodies, three i18n states appended last, overrides regen).

## Wave 5 polish + 4.3 + 5.3

Run 2026-11-17 on HEAD `4754ea0c` (tree moved to `9dc68876` mid-run: other sessions' commits, no O-ParametricEQ path). Page + harness + bench only; no C++ audio or editor change. Evidence: `execute/w5b/` (logs, `screens/`, `bench/`, `tools/shoot.js`, `run-mutants5.py`, `mutants5-results.json`).

### Taylor calls (W5)

Polish picks, 2026-11-17 (all four, from "Visual notes for Taylor" above):

1. **Separate the selected rings.** The dyn ring on a SELECTED dynamic node sits at r + 5.5 (17 px), 2.5 px outside the ink selection ring (r + 3); r + 4.5 otherwise (`DYN_RING_SEL_PX` / `DYN_RING_PX`).
2. **A thin static line.** A band drawing a live curve also strokes its static response: band pigment, alpha **0.45**, 1 px, solid, under the live line. On the paper that is 1.80 - 2.22 : 1 over the 8 pigments, against 2.72 - 4.05 : 1 for the live line (alpha 0.72), so it reads and stays subordinate. It reuses the cached static y array (below), so it costs one stroke.
3. **The dyn ring draws above the listen halo.** Paint order halo -> selection ring -> dyn ring -> node, and on a dynamic band the halo is clipped (even-odd) out of the ring's annulus, dr +- 1 px (the 1 px ring plus 0.5 px each side). The ring reads crisp where the halo (r + 5 +- 2) crosses it; the halo stays visible everywhere else (4-phase crops, `screens/crop-*-b1-f*.png`), and nothing under them is knocked out. **Deviation (flagged):** under reduced motion the halo is static at r + 5, which the r + 4.5 / r + 5.5 ring covered almost entirely (the listen state was invisible on a dynamic node); the static halo now sits at dr + 2.5 on a dynamic band (r + 5 otherwise, unchanged).
4. **A ghost node at the live gain.** Hollow r 4.5 circle (node r 10 / 11.5), pigment alpha 0.9, 1.25 px, at (node frequency, gain x scale + liveDb), clamped to the plot like the node, shown only while |liveDb| >= 0.1 (`ghostPos`, `drawGhost`, drawn in a pass under every node). Interpretation: "static gain + liveDb" in nodePos's convention, so a Bell's ghost is exactly the live curve's peak (bench: 0.00 px), and a shelf's / tilt's sits at the live plateau gain, as the node sits at the static one (it floats off the curve's f0 point there, like the node; screens: band 2 High Shelf). `hitNode` never reads it: hover on it stays 'crosshair', a press goes to the plot.

5. **E-dyn-fps two-tier: 8 bands to the 3.3 line, 24-band stress vs W5 reference, 2026-11-17.** Replaces the single E-dyn-fps row (open below). E-dyn-fps8 holds a realistic 8-band mix to the E-fps line; E-dyn-fps24 keeps the 24-band stress case as a no-regression gate against the W5 page, with a planted slowdown as its control. Results in "E-dyn-fps two-tier" at the end of this section.

### Frame cost

- **Response y cache** (`ysCached`): the static and span y arrays are kept while the response object (respCached), the dB range and the plot / canvas height are unchanged; the band line reuses the static array when there is no live response, and the static line and the span's upper edge share it. Live y is mapped fresh.
- Headless (`w5/tools/fps.js`, 1600 x 1000, 24 x 8 sections, 60 Hz packets, 5 s): callback median / p99 **static 0.8 - 0.9 / 1.0 - 1.1 ms, dyn (24 armed, live moving) 2.2 - 2.5 / 2.9 - 3.0 ms** (W5: 1.0 / 1.3 and 2.1 - 2.2 / 3.1 - 3.7). Frame rate identical (281 - 287 frames / 5 s).
- Real WKWebView, **E-fps (3.3 row) unchanged: rAF 17.0 / 20.0 ms, draw() 8 / 9 ms** (W5: 17.0 / 19.0, 8 / 9); E-draw 7 / 9 ms.
- **E-dyn-fps FAILS the E-fps line** (open, below).

### Task 4.3: G9 (b) live / span + control 7

- `--dump-g9` also writes **45 armed draws** `dNNN.json` (render harness `g9DynDump`, after the DM rows): per rate 8 stereo + 1 mono g9Draw configurations, ~75 % of the enabled gain-type bands armed (range +-2 ... 24, threshold -54 ... -24, Auto 1 in 4, attack 1 - 20 ms, release 20 - 300 ms), 0.6 s of independent L / R noise in 512 blocks, then a fresh DisplayModel poll. `cpp` = composeFromPackets over the live-substituted designs; `cppSpan` / `cppLive` = each band's span / live design on the unit circle. The 260 s / m draws are unchanged.
- `g9b.mjs`: the composite through the lifted `composeSum` with draw()'s live map (armed `dyn` + `liveSections`), and each span / live response through the lifted `evalBand`, at 0.01 dB and XR-g9's floors (per band: within 80 dB of its own maximum, >= -120 dB).

| Check | Result |
|---|---|
| static draws (unchanged) | worst 1.37e-8 dB, 148 956 points; controls 1 - 6 as before |
| dynamic composite | **worst 2.9e-8 dB** over 23 303 points, 0 NaN |
| span responses | **6.0e-10 dB** over 42 918 points (208 bands) |
| live responses | **1.4e-10 dB** over 36 735 points (178 bands) |
| vacuity | 45 draws, every rate + mono; 178 live / 208 span bands; largest \|liveDb\| 23.4 dB |
| **control 7** (composite from static while live packets exist) | **misses by 65.3 dB** (> 0.05) |

`tests/g9b/run.sh`: **G9 (b) PASS** (README updated).

### Task 5.3: editor bench rows

`editor-bench/src/Rows5.inc` + `BenchScript5.h` (+ `verdict5.py`; `--onlydyn` runs them alone). The page's module scope is closed, so the rows read what draw() PAINTS: a paint log of `#curve` (paths, arcs, clips, stroke / fill state, op order), installed only while a log runs (wrapping moveTo / lineTo for the whole session cost every point and would charge the bench to E-fps). Scene: b03 Bell 1 kHz +3 range -12 thr -20 (a -6 dBFS 1 kHz sine holds it at -12), b05 Bell 4 kHz unarmed, b07 High Shelf 8 kHz armed but idle (liveDb 0).

| Row | Release `rel-1` |
|---|---|
| E-dyn-ring | PASS 4 / 4: b03 one solid ring r 14.5; b07 one dashed r 14.5; b05 none |
| E-dyn-sel (polish 1) | PASS 2 / 2: selected b03 node 11.5, selection ring 14.5, dyn ring **17.0 (gap 2.5 px)**; b07 14.5 |
| E-dyn-static (polish 2) | PASS 4 / 4: static line y 175.589 vs 175.590 wanted, live 222.635 vs 222.632; under the live line; none on b05 / b07 |
| E-dyn-ghost (polish 4) | PASS 6 / 6: ghost (478.59, 240.15) = wanted (gain + liveDb) = live response at f0, 70 px from the node, under it; none on b05 / b07; hover 'crosshair' (node 'grab'); a press on it creates a band at the plot, b03 unchanged |
| E-dyn-halo (polish 3) | PASS 3 / 3: halo op 60 < ring op 62; halo clip even-odd, rect + radii 18 / 16 around the ring at 17 |
| E-dyn-live | PASS 3 / 3: composite at f0 241.748 vs 241.748 (static 171.5); C++ emits b03 129 in 2.8 s, median 16.3 ms; 180 draws / 3 s, live line in 180, y moved on 127 of 131 b03 packets, over 43.9 px |
| E-dyn-off | PASS 8 / 8 (row 2 visible in all; gainless hatched, aria-disabled, em dash) |
| E-dyn-auto | PASS 5 / 5: page = host ("-24.0 dB" / "+6.0 dB rel"), the unit's label binding follows Auto, and survives a language re-apply both ways (read synchronously after the apply too) |
| **E-dyn-fps** | **FAIL 1 / 2**: rAF median **18** / p99 **42** ms (line 17.5 / 25), draw() 9 / 35; liveness PASS (24 bands re-sent, emits median 16.4 ms). Unarmed reference, same scene and drag: 17 / 18 ms, draw() 3 / 5 |

- 3.3 / 4.1 / 4.2 rows: **ALL-PASS** Release and Debug (`verdict33.py` now leaves the E-dyn-* failedChecks to verdict5, as it does the 4.1 rows). Debug `--live`: **0 assertions, 0 leak lines**; its E-dyn rows as Release, E-dyn-fps 20 / 34 ms. Lockstate 0 before, 0 after.
- `BenchScript32.h`: `Q.light` skips the bench's own second JSON.parse of each eqSections payload during E-dyn-fps (~100 KB a frame with 24 armed bands). It did not move the numbers.

### Page mutants (`w5b/run-mutants5.py`, `--onlydyn`, scratch Source copy, lockstate gated)

| Id | Mutant | Row | Caught |
|---|---|---|---|
| M1 | ring on unarmed (bandDyn reports every band armed, idle) | E-dyn-ring | yes |
| M2 | static composite with live present (composeSum without the live map) | E-dyn-live | yes |
| M3 | row 2 hidden instead of disabled on gainless types | E-dyn-off | yes |
| M4 | suffix stale (paintUnit keeps the 'unit.dbRel' binding after Auto off) | E-dyn-auto | yes (after the row was tightened: the first version read the text a frame after the re-apply, when render() had already repainted "dB", and missed it) |
| P1 | selected dyn ring at r + 4.5 | E-dyn-sel | yes |
| P2 | no static line | E-dyn-static | yes |
| P3 | halo painted after (above) the ring, unclipped | E-dyn-halo | yes |
| P4 | ghost is a handle (hitNode reads ghostPos) | E-dyn-ghost | yes |
| P4b | ghost at the static gain | E-dyn-ghost | yes |

**9 / 9 caught.** The control passes every E-dyn row except E-dyn-fps. The W5 page at HEAD (reference run) fails E-dyn-sel / -static / -ghost / -halo (the polish rows), as it should.

### Open: E-dyn-fps, Taylor call

24 armed 96 dB/oct bands (Bell / shelves / Tilt, placements L / R / M / S) all moving, Pre+Post on noise, 1600 x 1000, the 3.3 node drag:

| Run | rAF median / p99 | draw() median / p99 |
|---|---|---|
| unarmed reference, same scene | 17 / 18 - 21 ms | 3 - 7 / 5 - 9 |
| W5 page at HEAD (no polish) | 22 / 26 - 29 | 12 - 13 / 13 - 15 |
| this page, `--onlydyn` runs | 20 - 24 / 27 - 31 | 12 - 14 / 13 - 16 |
| this page, full Release run | 18 / 42 | 9 / 35 |

- The polish costs about 1 ms of draw() at most; the W5 dynamics themselves miss the line. The W5 headless reading (Chromium, 2.1 ms) did not predict WKWebView.
- WKWebView probes (one piece removed each): span fill -1 ms, static line -0 to 1, wash -0 to 1, live evaluation -1, span + static -2. JS maths is not the cost (the y cache moved nothing); the extra time is spread over the per-band paths and the per-frame packet size (24 bands x 3 designs each tick, the unarmed reference re-sends only band 12).
- Options: (i) accept the stress case and gate E-dyn-fps at "unchanged vs the W5 reference"; (ii) a coarser grid for the live / span / static paths of dynamic bands (4 px instead of 2; visual change); (iii) re-send live designs at 30 Hz from the editor when more than N bands are moving (C++ editor change). Not changed here.

### Gates (`w5b/`)

| Check | Result |
|---|---|
| render default / `--long` | **229 / 0**, 229 / 0 |
| designer | 150 / 0 / 18 |
| I1 | `sessions.sha` byte-identical to `w5/`; sessions 16 / 16 vs 0.5.0; N1e HASH `6274ff9b5b0e488a`; params dump = golden |
| G9 (b) | **PASS** incl. control 7 (`tests/g9b/run.sh`) |
| check-i18n | ALL CHECKS PASS (49) |
| fr-lint / zh-lint | CLEAN / 0 findings |
| check-ui-labels | ALL CHECKS PASSED |
| boot-all-uis `--strict-tips` | rc 0; O-ParametricEQ line identical to W5 (aria 34, i18n 37) |
| PN1 | PASS |
| screenshots | `w5b/screens/`: 960 x 600 and 800 x 500, en, `sel` (b1 selected + listened), `unsel` (b1 listened, b4 selected), both with reduced motion (`-rm`), + 4x crops (`crop-*`, the halo at 4 phases); overflow 0, no page errors; each looked at |

### Visual notes for Taylor

1. A shelf's ghost sits at the live plateau gain, not on the curve at f0 (the node convention): band 2 High Shelf +3.4 live floats ~1.7 dB above its curve at 6.5 kHz.
2. On a 0 dB band the static line lies on the 0 dB grid line and does not show (intended).
3. The animated halo is cut where it crosses the ring; at the crossing phase it reads as passing under the ring (crops f0 - f3).
4. Reduced-motion halo moved outside the ring on dynamic bands (deviation in call 3).

### Not done here (by scope)

Wave 6 (glossary, fr review, zh bodies, three i18n states, overrides regen) and later.

### E-dyn-fps two-tier (Taylor's call 5)

The single E-dyn-fps row above is superseded (its "Open" section stands as the record of why).

- **E-dyn-fps8:** b05 ... b12 armed and moving: 4 Bells (one Mid), Low Shelves at 24 / 36 dB/oct, High Shelves at 48 / 24 dB/oct; ranges -6 ... -10 / +6; threshold -45; noise with a 2 Hz +-14 dB level LFO; 1600 x 1000, Pre+Post; the 3.3 node drag (band 12). Gate: rAF median <= 17.5 ms, p99 <= 25 ms, and >= 7 of the 8 bands re-sent during the drag. (7 of 8 are re-sent in every run, the dragged b12 included: one band's offset holds inside the 0.1 dB tenth. Liveness gate set at 7.)
- **E-dyn-fps24:** the 24-band 96 dB/oct stress case as before, gated as no regression against the W5 page: **rAF median <= 24 ms, p99 <= 32 ms** (`kFps24MedianMs` / `kFps24P99Ms` in Rows5.inc).
  - Bound = the worst W5 reading + the W5 page's own run-to-run spread. The W5 page (4754ea0c) read median 20 - 22 ms and p99 26 - 28 ms over 6 runs, alternated with this page on the same machine (`w5b/fps-tier.py`, `fps-tier/summary.json`). With the two earlier reference runs, p99 spans 26 - 29 ms. So the median bound is 22 + 2 = 24 ms, and the p99 bound is 29 + 3 = 32 ms.
  - The margin is deliberately tighter than one 60 Hz frame (16.7 ms): a one-frame margin would let the control pass.
- **Both rows** record an unarmed run of the same scene first (not gated). `--onlyfps` runs the two rows alone.

Repeated `--onlyfps` Release runs (lockstate 0 throughout, 6 + 6 alternated):

| Page | E-dyn-fps8 rAF median / p99 (draw()) | E-dyn-fps24 rAF median / p99 (draw()) |
|---|---|---|
| this page | **17 / 18 in all 6** (draw 3 / 4 - 6) | 19 - 22 / 27 - 30 (draw 12 / 13 - 14) |
| W5 page | 17 / 18 - 19 in all 6 (draw 3 / 4 - 7) | 20 - 22 / 26 - 28 (draw 12 / 13 - 14) |
| unarmed, same scene | 17 / 18 | 17 / 18 - 23 |

**Control (`run-mutants5.py` XD, `RUNFLAGS=--onlyfps`):** a forced double draw (`draw(); draw();` per frame) **fails E-dyn-fps24 in both runs**: 30 / 40 and 30 / 38 ms (draw 21 / 22 - 23). The unmodified control in the same runner read 20 / 27. E-dyn-fps8 still passes under a double draw (draw 3 ms twice still fits a frame), so fps24 is the row that carries the slowdown control.

**Full run (`run-all.sh`, lockstate 0 / 0):** Release `rel-1` 3.3 / 4.1 / 4.2 / **5.3 ALL-PASS**:
- E-dyn-fps8 17 / 18 ms (draw 3 / 6);
- E-dyn-fps24 17 / 23 ms (draw 9 / 10);
- E-fps 17 / 18 ms, draw 8 / 9.

Debug `--live`: ALL-PASS, **0 assertions, 0 leak lines** (E-dyn-fps8 17 / 18, E-dyn-fps24 17 / 25). Evidence: `w5b/bench/`, `w5b/bench-run-2.log`, `w5b/mut-XD*.log`. PLAN 5.3 ticked.


## Waves 6–8

Run 2026-11-17 on HEAD `80f6ad18`. Wave 9 (binding battery) not run; nothing installed. Evidence: `execute/w6/` (fps8 runs, gates, screens, widths), `execute/w7/` (battery, rows, Factory/ snapshots, bench).

### E-dyn-fps8 bench fix (before W6)

- Which band: the emit log's band set read `[4, 5, 6, 7, 8, 10, 11]` (0-based): **b10** (High Shelf 6 kHz, 48 dB/oct, range −6) was missing. Its key (a high-pass at 6 kHz) reads the broadband noise ~24 dB over the −45 threshold at every LFO phase, so its offset sat pinned at −6 (live span 0.0 dB).
- Fix (bench only): b10's threshold −45 → **−24 dB** (per-band threshold column in `fpsScene`). The emit hook now records every band's `getBandDynLiveDb` at each emit; the row reports `bandsSeen` and `liveSpanDb`.
- **Liveness tightened:** E-dyn-fps8 now requires all 8 bands re-sent AND every live offset spanning ≥ 0.5 dB over the drag (b12 is the dragged band, so re-sent alone could not prove it moved). E-dyn-fps24 unchanged (≥ 23).
- Control: the old scene fails the new check (b10 span 0.0 dB, 7 moving; `w6/fps8/control-old-scene.json`).
- Release `--onlyfps`, lockstate 0 before / after each: 5 / 5 runs E-dyn-fps8 **rAF 17 / 18 – 19 ms** (line 17.5 / 25), draw 3 / 4, **8 / 8 moving** (spans 6.0, 5.6, 6.2, 1.9 – 2.1, 5.7 – 5.9, 6.0, 6.0 – 6.2, 3.1 – 3.3 dB). E-dyn-fps24 20 – 22 / 26 – 28 ms (bound 24 / 32), all PASS.

### Task 6.1: i18n

- **Glossaries first** (suite files, committed with W6): `scripts/i18n-fr-glossary.js` + `dynamics` → dynamique, `range` → plage (ambitus kept as accepted: O-GrainScatter's pitch range), `auto threshold` → seuil auto, `db rel` / `{db} db dyn` kept as written. `scripts/i18n-zh-glossary.js` + `dynamics` 动态, `range` 范围, `auto threshold` 自动阈值; `rel` / `dyn` added to SAME_AS_EN (the host prints the same ASCII "dB rel"; 相对 does not fit the 72 px field). threshold / attack / release were already settled. Repo-wide fr / zh lints 0 / 49 after the edit.
- **en:** no new keys needed. The five tips double as captions and aria (`data-i18n-aria`); `label.dynamics`, `unit.dbRel`, `label.readoutDyn` (setLabel token + `data-i18n-vars`, W5). The ghost node and the static line are canvas only (no aria / tooltip).
- **fr:** Claude's W5 drafts revised (dyn-auto no longer repeats "le seuil"; dyn-threshold "lorsque le seuil auto est activé", "la zone propre à cette bande, prise à l'entrée"; dyn-range "L'étendue du déplacement …, la bande coupe davantage à mesure que …"; dyn-release "lâche prise"). **`reviewed: false` on these 8 keys only**, for Taylor's read in the hands-on; every other fr row is still `true`.
- **zh:** bodies written at `'mt'` (were English). Release caption 释放 → **释音** (the glossary root, 24 corpus uses). `unit.dbRel` / `label.readoutDyn` `sameAsEn`.
- **States:** three appended LAST to `tests/i18n-states.json` (Bell + dyn, Auto on, Notch gainless), each setting every toggle it needs. check-ui-labels reports "default + 8". This plugin's gate has **no state-count pin** (SUMMARY-3.1), so there was none to bump.
- **Overrides:** `gen-overrides.py` now expects 316 / Float 170 / Bool 74 / Choice 72 and writes **96 skewed sliders** (freq, q, dyn_attack, dyn_release; skews 0.162229 / 0.198892 checked against parameter-spec). Its text cross-check was made precision-aware: the W1 `.planning/params.tsv` carries the 4.1 host text ("30.0 kHz", "0.03"), which the old exact parse rejected 72 times. Two runs byte-identical.
- **Gates (`w6/gates/`):** check-i18n ALL CHECKS PASS (49); fr-lint `--strict` CLEAN (plugin and repo 0 / 49); zh-lint 0 findings (plugin and repo); check-ui-labels ALL CHECKS PASSED (8 states); boot-all-uis `--strict-tips` rc 0 (aria 34, i18n 37, as W5); PN1 PASS.
- **Screens (`w6/screens/`, `w5/tools/shoot.js`):** 800 × 500 and 960 × 600 × en / fr / zh × gain / gainless / Auto / none: overflow 0 in 24 / 24, document extent = viewport, 0 page errors; looked at (fr 800 Auto, zh 800 gain, fr 960 gainless, zh 960 Auto, fr 800 full page). **Widths (`w6/tools/widths.js`, worst values: −30.0 dB rel, 0.10 ms, 5000 ms):** least slack 5.2 px (en "Threshold" caption, 72 px column at 800); fr "Relâchement" 82.0 / 88 px, "Attaque" 50.2 / 56; the fields ≥ 9.6 px. zh is never the widest. No width concern.

### Task 7.1: De-ess (#14)

- `FactoryPresets.h`: `addDynamics()` (engineering units through `convertTo0to1`, raw threshold), De-ess appended last: Bell 6.5 kHz Q 2 0 dB; range −8, Auto on, threshold −24 raw (+6 rel), attack 1 ms, release 80 ms, Stereo. No output gain.
- Harness: `kFactoryCount` 14 in FP1 / FP1o / FP2 / FP5 / FP5k / FP5r / FP5i / FC2. **FC1** pins the 13 v1 presets apart (still `dc778e7b20220d2d`) and the full table (`4f935a15847fa4fe`), De-ess last. **FC2** + De-ess structure (one 0 dB Bell 5 – 9 kHz, range < 0, Auto on, attack ≤ 2 ms) and "no other def names a `_dyn_` id". FP5r scores De-ess's static half (the G9 config carries v1 values only); noted in the label.
- **DY-fp PASS 13 / 13**: each v1 preset loaded over an armed, moving state (24 gain-typed bands, range −12, 22 – 24 offsets moving) renders bit-identical to a fresh instance, every parameter equal. **DY-fpn** control 13 / 13 (audio differs on all 7 presets with a gain-type band). No processor fix needed: the validated apply already resets the 120 dyn params (FP4's 314 resets).
- **PN1** 14 names (EXPECTED 14), PASS en / fr / zh.
- **Real Factory/** (refreshed by `O-ParametricEQ-param-dump` after the version bump): 14 json + `.bank-hash` `ccab6aabfc969e20` + `.factory-version` 0.12.0; the 13 v1 files are byte-equal to 0.11.0's apart from the `"version"` field; `User/` still absent (it did not exist before). `w7/factory-*.txt`.

### Open: FC2d, the De-ess acoustic row (Taylor call)

Kept strict and red; nothing retuned. Stimulus fixed before the first run: pink "voice" rms 0.05, 80 ms band-noise bursts (6.5 kHz, Q 2) every 400 ms at **+15 dB** over the voice's own level in that band; scored over the bursts after 4 s with an RBJ band-pass (6.5 kHz, Q 2, re-stated).

| Case | Band reduction | Offset mean in bursts | Auto avg at 8 s |
|---|---|---|---|
| **sibilant, every 400 ms, +15 (gated ≥ 4)** | **1.17 dB FAIL** | −1.54 | −21.2 dB |
| voice alone (gated ≤ 0.5) | 0.00 dB PASS | 0 | −28.65 |
| control FC2dn (range 0) | 0.00 dB (fails 4, as designed) | — | — |
| every 400 ms, +10 / +20 | 0.50 / 1.64 | −0.65 / −2.17 | −24.6 / −16.9 |
| every 1000 ms, +10 / +15 / +20 | 1.70 / **4.23** / 5.90 | −2.21 / −5.65 / −7.99 | −27.3 / −26.2 / −24.6 |
| what-if +3 dB rel, 400 ms +15 | 3.14; voice alone 0.003 | −4.22 | |
| what-if 0 dB rel, 400 ms +15 | 5.22; voice alone 0.48 | −7.17 | |

Mechanism: Auto threshold's 2 s average is formed from the same detector, so dense sibilance raises it (−28.65 → −21.2 dB at 400 ms / +15: +7.5 dB), and +6 rel then sits above most of the bursts. At one burst a second the planned settings meet FC2 (4.23 dB). The W2 follower bias (+2.3 dB on tones) does not explain it: the relative threshold carries the bias on both sides. Options: (a) threshold 0 dB rel (raw −30, the Auto default): 5.2 dB / 0.48 dB, both limits met but the quiet side by 0.02 dB; (b) +3 rel: 3.1 dB, misses; (c) keep +6 rel and gate FC2d on sparse sibilance (1 s period: 4.23 dB); (d) Auto off at an absolute threshold (level-dependent). Recommendation: (a), re-measured with FC2d's quiet side and FP5k before the pin moves.

### Task 8.1

- `CMakeLists.txt` OPEQ_VERSION **0.12.0**.
- `CHANGELOG.md` `## [0.12.0] - 2026-11-17` (bracket form; the release extractor yields 28 lines and stops at 0.11.0): the five params, detector, Auto (with the fast start), the strip row, span / live curve / static line / ring / ghost / readout, De-ess, i18n; Taylor's calls (5 ms edit slew, auto fast-start, Listen = detector key, Auto Gain static only, K-grid attack, v1 sessions unchanged, the visual polish); known: follower bias, re-arm from rest, De-ess on dense sibilance (FC2d), fr unreviewed, low-tone edit moves.
- `.planning/REQUIREMENTS.md`: DYN table (DYN-01 … 06, complete on execute evidence, pending W9 / verify), acceptance details, the out-of-scope row narrowed to sidechain / upward / lookahead, and a dated note naming FC2d.

### Gates after W7 + W8 (fresh objects, `w7/`)

| Check | Result |
|---|---|
| render default | **232 PASS / 1 FAIL** (229 + FC2d, FC2dn, DY-fp, DY-fpn; FAIL = FC2d) |
| render `--long` | **232 / 1**, the same |
| designer | 150 / 0 / 18 |
| I1 | `sessions.sha` byte-identical to `w5b/`; sessions 16 / 16 vs 0.5.0; XR-lid PASS; V1 PASS; N1e HASH `6274ff9b5b0e488a`; params dump = golden |
| G9 (b) | PASS |
| UI gates + PN1 (`w7/gates/`) | all rc 0, as W6; PN1 14 names |
| editor bench Release (`w7/rel-2.json`) | 3.3 / 4.1 / 4.2 / 5.3 **ALL-PASS**; E-fps 17 / 18 ms (draw 8 / 9); E-dyn-fps8 17 / 18, 8 / 8 moving; E-dyn-fps24 17 / 23 |
| editor bench Debug `--live` (`w7/dbg.json`) | 3.3 / 4.1 / 4.2 / 5.3 ALL-PASS; **0 assertions, 0 leak lines** |
| lockstate | 0 before and after every run |

Bench notes:
- The bench's fake-home check pinned **13** factory files and `_Exit (3)`ed on 14, so the first `run-all.sh` after W7 printed ALL-PASS from the STALE W5b JSONs (exit 3 on both lines was the tell). Fixed in `Main.cpp` (14, De-ess.json present); the stale results were deleted before the rerun. Lesson: run-all's verdicts read whatever JSON is in `results/`; check the exit codes.
- The first real Release run (`w7/rel-1.json`) failed E-preset / timeouts / E-eq-init (painted = engine 247 / 252): 12 JS timeouts in a row from `geom:j0` at the start of cycle 0's preset section, then normal. Debug passed the same rows in the same run-all, and a Release rerun (`rel-2`) is ALL-PASS: read as a one-off page stall, not a regression. Kept as evidence.

### Status

W6, W7 (except FC2d) and W8 done; PLAN 6.1 / 7.1 (FC2 box open) / 8.1 ticked. FC2d was open for Taylor; resolved below.

## Taylor calls (W7)

**De-ess threshold 0 dB rel (raw −30, the Auto default), Taylor 2026-11-17.** Everything else as planned (Bell 6.5 kHz Q 2, range −8, Auto on, 1 / 80 ms, Stereo, no output gain). Option (a) of "Open: FC2d" above. Evidence: `w7b/`.

- `FactoryPresets.h`: De-ess `addDynamics (v, 1, -8, -30, true, 1, 80)`; comments say why. Real Factory/ De-ess.json `b01_dyn_threshold` 0.5.
- FC1: the 13 v1 keep `dc778e7b20220d2d`; the 14-preset pin moved for #14 only, `4f935a15847fa4fe` → **`267bc28be68ae996`**.
- **FC2d PASS** at the unchanged stimulus (400 ms, +15 dB): sibilant **5.219 dB** (≥ 4; offset mean in the bursts −7.17 of −8), voice alone **0.4803 dB** (≤ 0.5; bar not touched), same in default and `--long`. FC2dn control 0 dB. INFO: +3 / +10 / +20 bursts 2.01 / 4.13 / 5.56 dB (400 ms), 2.57 / 5.65 / 5.94 dB (1 s); what-ifs kept for the record: +3 rel 3.14 dB, +6 rel 1.17 dB.
- Note for the hands-on: voice alone is 0.02 dB inside its bar on this stimulus, so De-ess trims a sustained, sibilance-free voice by up to ~0.5 dB in that band (the offset reaches −8 on its loudest moments at 0 rel).
- FP5k (preset-load transient) PASS 280 / 280, worst 1.118x (Telephone); DY-fp 13 / 13, DY-fpn 13 / 13.
- Fresh objects (`w7b/`): render **233 PASS / 0 FAIL** default and **233 / 0** `--long`; designer 150 / 0 / 18; I1: `sessions.sha` byte-identical to `w5b/`, sessions 16 / 16 vs 0.5.0, N1e HASH `6274ff9b5b0e488a`, params dump = golden; G9 (b) PASS; UI gates + PN1 rc 0.
- Real Factory/: 14 json + sentinels, `.bank-hash` `188f32a6de5fe1f1`, `.factory-version` 0.12.0; the 13 v1 files byte-equal to 0.11.0 bar the version field; User/ still absent.
- CHANGELOG: the open De-ess item removed; "De-ess threshold 0 dB rel (Taylor, 2026-11-17)" under Changed. PLAN 7.1 FC2 box ticked; REQUIREMENTS note updated.
- Not re-run: the editor bench (no page / editor change since `w7/rel-2`, only the preset's threshold value).
