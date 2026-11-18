---
milestone: dynamic-eq
domain: mixed
execute_agent: general-purpose
version_bump: minor
base_version: 0.11.0
target_version: 0.12.0
created: 2026-11-17
---

# Plan: Dynamic EQ on Bell and Shelf Bands

**Plugin:** O-ParametricEQ
**Milestone:** dynamic-eq
**Created:** 2026-11-17
**Phase:** Plan

Paths are relative to `plugins/O-ParametricEQ/` unless they start with `/` or `../`. Line numbers come from RESEARCH.md (0.11.0 tree, HEAD `8f348be1`). Re-locate by symbol, not by line.

---

## Summary

**Improvement:** 120 hint-2 params (`dyn_range / threshold / auto / attack / release` × 24) let a per-band internal detector drive a signed ±30 dB gain offset above threshold on Bell / Low Shelf / High Shelf / Tilt (D-DYN-1 … 8).
**Approach:** write the detector output into the existing `Band::dynOffsetDb` seam at each control tick, through a new `SlotBand::setDynOffset`. The existing per-tick design and per-sample interpolation are reused. A 0.02 dB deadband applies. A disarmed band never writes the offset, so range 0 is bit-identical by construction (RESEARCH "Headline finding", Q2).
**Version:** 0.11.0 → 0.12.0 (MINOR). `stateVersion` 2. No tag, no push.

## Calls taken (Taylor, 2026-11-17)

| # | Call | Taken |
|---|---|---|
| C1 | Gain-computer slope | **s = 1** (dB for dB): full range at \|range\| dB over threshold |
| C2 | Dynamic factory preset | **Yes**: "De-ess" appended as #14. The 13 existing presets stay byte-identical |
| C3 | CPU budget | **G10j ≤ 35 %** (24 × 96 dB/oct dynamic High Shelves, all moving), **G10k ≤ 10 %** (24 dynamic Bells moving), **G10l ≤ G10a + 5 %** (armed, below threshold) |
| C4 | Listen | **Unchanged.** It auditions the detector key (the band region without gain). Record this in CHANGELOG and the strip tooltip |
| C5 | Strip layout | **Second strip row** "Dynamics" under the existing row. The existing row's DOM and widths are unchanged |

Settled in research and not reopened: no lookahead (latency stays 0); Gain Scale scales range; Auto Gain compensates the static curve only; 6 dB quadratic soft knee; power follower with smooth-branching attack/release; max-link on Stereo; Auto `T = avg + (t + 30)` with τ 2 s and a −80 dBFS freeze; defaults range 0 / thr −30 / Off / 10 ms / 150 ms; detector filter = `listenInputFor` mapping.

## Hard invariants (every wave)

- **I1 Audio frozen at range 0:** XR-lid 16 / 16 SHA-equal to 0.5.0, probe N1e `6274ff9b5b0e488a`, FP5* unchanged. Re-run after W1, W2, W3 and in W9.
- **I2 v1 automation:** the 196 hint-1 params keep their IDs and AU order (L1v1, L3au).
- **I3 RT safety:** no allocation, lock or log on the audio thread (DY-a). `noexcept`, double, C++17 in `eq::`.
- **I4 No param writes another param** (`critical_vst3_nested_param_write_in_listener_never_reaches_host`). Auto is a read-time mapping only.
- **I5 Shared checkout:** path-scoped commits only (`git commit -- plugins/O-ParametricEQ PLUGINS.md`). Re-check `git branch --show-current` and `git status --short` right before each commit (`index_git_shared_checkout`).
- **I6 Long runs in the background** (`pattern_executor_watchdog_stall_run_long_commands_in_background`). Run `--g10` alone and last in W9.

---

## Task Breakdown

### Wave 0: Pre-flight

#### Task 0.1: Backup + baseline
**Outcome:** a backup at `../../backups/O-ParametricEQ/v0.11.0/` (Source, tests, CMakeLists, .planning, CHANGELOG). It is verified by file count and by a `diff -rq` against the tree. A baseline battery log is written to `.planning/improvements/dynamic-eq/execute/baseline/`: designer 150 / 0 / 18, render 186 / 0, XR-lid SHA list, N1e hash, `--dump-params` copy.
**Verification:**
- [x] `diff -rq` reports no differences. HALT if the backup fails.
- [x] Baseline numbers equal VERIFICATION-4.2. Any drift is a stop-and-report.
**Dependencies:** none · **Effort:** Small

#### Task 0.2: Freeze the v1 params golden
**Outcome:** `tests/golden/params-v1.tsv` is a byte copy of today's `tests/golden/params.tsv` (196 rows), committed before any source change.
**Verification:** [x] `cmp` equal to `params.tsv` at HEAD.
**Dependencies:** 0.1 · **Effort:** Small

---

### Wave 1: Parameters and state (DYN-01, DYN-06 state half)

#### Task 1.1: Register 120 hint-2 params
**Outcome:** `PluginProcessor.cpp` gets a 5-row `kDynDefs` table after `kBandDefs`. `kBandDefs` and its `RawBand` static_assert stay untouched. `makeParameter` gains a version-hint argument. Each `bandNN` group appends `bNN_dyn_range` (−30…30 dB, linear, 0), `bNN_dyn_threshold` (−60…0 dB, linear, −30), `bNN_dyn_auto` (bool, Off), `bNN_dyn_attack` (0.1…500 ms, `setSkewForCentre(7.0711)`, 10), and `bNN_dyn_release` (5…5000 ms, `setSkewForCentre(158.11)`, 150), all with hint 2. Display names are "B1 Dyn Range" and so on. Ranges are plain start/end/skew only (`critical_lambda_normalisable_range_invisible_to_webview_slider_frontend`). A separate `std::array<std::atomic<float>*, 120> dynRaw` cache is built by ID. `kNumParams` / `rawValues` stay v1-sized. The "RESERVED PARAMETER IDS" comment is rewritten as "REGISTERED, hint 2 (0.12.0)" with 316 = 74 Bool / 72 Choice / 170 Float.
**Verification:**
- [x] Builds. `--dump-params` gives 316 rows.
- [x] L1v1: the hint-1 rows of the new dump with the index column dropped are byte-equal to `params-v1.tsv` with the index column dropped.
**Dependencies:** 0.2 · **Effort:** Medium

#### Task 1.2: Host text for the new kinds
**Outcome:** `ParamText.h`:
- `kindForId` maps `_dyn_attack` / `_dyn_release` → new `Kind::ms` ("0.10 ms" … "500 ms": 2 decimals below 1, 1 decimal below 100, 0 above).
- `_dyn_threshold` → new `Kind::dynThreshold`. Its text lambda gets a read-only pointer to the band's `dyn_auto` atomic. Off prints "−30.0 dB"; On prints "+0.0 dB rel". The parser accepts both forms, and "rel" means value − 30.
- `_dyn_range` → existing dB kind.
- The comma rule from 4.2 (keep) applies unchanged.
- A dynThreshold note goes into parameter-spec: the host may cache the text until the next change.
**Verification:** [x] HT1 / HT1g extended: round-trip text → value → text for ms and dynThreshold in both Auto states. [x] No write path from the lambda (grep).
**Dependencies:** 1.1 · **Effort:** Small

#### Task 1.3: stateVersion 2
**Outcome:** `getStateInformation` writes `stateVersion` 2. `setStateInformation` is unchanged: absent params already default, and the reader keeps the version for future gates.
**Verification:** [x] S6: a v1 blob loads with all 120 at defaults and the next save writes 2. [x] S6b: a 0.12.0 blob opened by the frozen 0.11.0 build (backup tree or a git-archive build in scratch, `pattern_git_archive_ui_tree_misses_gitignored_module_copies`) keeps the 120 children through its save. [x] S1 round-trips all 316 (Taylor call 2026-11-17: exact for linear / bool / choice, ≤ 8 ULP on skewed floats; S1n control).
**Dependencies:** 1.1 · **Effort:** Small

#### Task 1.4: Gates and spec for 316
**Outcome:**
- Render harness L1 (new golden `params.tsv`, 316 rows, regenerated once and reviewed), L1v1, L2 (196 hint 1 + 120 hint 2 by suffix; 74 / 72 / 170; 25 groups), L3 (all 120 registered with hint 2), and L3au (AU order recomputed: hash, then stable by hint; the first 196 == the 0.11.0 list, JUCE `juce_audio_plugin_client_AU_1.mm:2347-2351`).
- `check_spec.py` EXPECTED_TOTAL 316 plus KINDS rows.
- `.planning/parameter-spec.md` "Full Registration Table (316)" and `.planning/params.tsv` updated.
- The STATUS.md `parameter_spec` checksum refreshed.
**Verification:** [x] All rows pass (render 197 / 0 default and --long). [x] I1 holds: XR-lid 16 / 16, N1e hash. Params are registered but not read, so audio is untouched.
**Dependencies:** 1.1 – 1.3 · **Effort:** Medium

---

### Wave 2: DSP (DYN-02, DYN-03, DYN-04)

#### Task 2.1: `Source/dsp/Dynamics.h` (new)
**Outcome:** a pure `eq::` header (C++17, double, noexcept, allocation-free, no JUCE):
- `DynDetector`: one `eq::Band` 1-section filter per lane, designed from `listenInputFor(type, f, Q)` and re-designed at block start only when the mapped input changes. It has two power followers `p += (y² > p ? αA : αR)·(y² − p)` with α = 1 − exp(−1/(τ·fs)) and floor 1e-30. Placement forms: Stereo = two followers with max-link at the tick; L / R = the lane; M = 0.5(L+R); S = 0.5(L−R); mono = lane 0. It exposes `levelDb()` (one `10·log10` per tick) and `reset(Filter|Envelope|All)`.
- `gainComputer(L, T, rangeEff, W = 6, s = 1)`: quadratic soft knee per RESEARCH Q3. It returns `sign(range)·min(|range|, s·over)` and gives the **literal 0.0** for x ≤ −W/2.
- `AutoThreshold`: a one-pole in dB at the tick rate, β = 1 − exp(−K/(2·fs)). It freezes below −80 dBFS, and the first reading above the floor seeds it. Unseeded → caller gets offset 0.
- Named constants: `kDynKneeDb = 6`, `kDynSlope = 1`, `kDynDeadbandDb = 0.02`, `kDynArmFloorDb = 0.01`, `kAutoTauSec = 2`, `kAutoFreezeDbfs = −80`.
**Verification:** [x] Compiles in the designer and render harness TUs. [x] Header comment states the Taylor calls C1 / C4 and the K-grid attack quantisation (0.33–0.67 ms at 48 k).
**Dependencies:** W1 · **Effort:** Medium

#### Task 2.2: SlotBand / BandParams seam
**Outcome:**
- `BandParams.h`: `BandInput::dynArmed` (default false), compared in `sameBandInput` and classified continuous.
- `SlotBand.h`: `setDynOffset(double)` writes both slots' `dynOffsetDb`, and on an incoming slot it writes before `configure` (`snapTo` reads it). `gainIsZero` becomes `isGainType && gEff == 0 && !dynArmed` at all four call sites. An armed false → true transition on a sleeping band takes the existing wake path; true → false goes through the 50 ms sleep count once the offset is exactly 0. The v1.x header note is rewritten.
- `Band.h`: comments only.
**Verification:** [x] Designer 150 / 0 / 18 unchanged. [x] I1 holds.
**Dependencies:** 2.1 · **Effort:** Medium

#### Task 2.3: Processor integration
**Outcome** (`PluginProcessor.h/.cpp`):
- A `DynSnapshot[24]` is read at block step 4. `BandSnapshot` (9 floats, memcmp'd) and `RawBand` are untouched.
- `armed[b] = gainType && active && |range·scale/100| ≥ 0.01 dB`.
- `rangeEff = range·scale/100`.
- Effective threshold: Auto Off → T = t; On → T = avg + (t + 30).
- Per segment, on a tick and **before** the band control ticks: `off = armed ? gainComputer(...) : (skip)`. The deadband publishes only when |target − last| ≥ 0.02 dB or target == 0.0. Then `setDynOffset` and a relaxed store to `dynLiveDb[b]` / `dynArmedFlag[b]`.
- The detector runs read-only on `work[lane]+pos … +m` before the band loop. It never splits segments, never touches `touched[]` and never touches the dry copy.
- A disarmed band never calls `setDynOffset`, and its detector never runs.
- Resets follow RESEARCH Q12 (type within gain types → filter; → gainless / placement / inactive / bypass / `prepareToPlay` / `goIdle` / non-finite `clearState` → all). Placement-change and type-change detection reuses the snapshot diff already in step 4.
- Test hooks: `getBandDynOffsetDb` reads the *current* slot (fixes the slot-0-only accessor), plus `getBandDynLevelDb` and `getBandDynAutoAvgDb`.
- Auto Gain is unchanged (it reads `getDesired()`, offset 0).
**Verification:** [x] Build clean, no new warnings. [x] I1 holds (XR-lid, N1e). [x] Listen behaviour unchanged (C4): existing listen rows pass.
**Dependencies:** 2.2 · **Effort:** Large

#### Task 2.4: DSP rows
**Outcome:** render-harness rows, each with its control (RESEARCH Q14):
- **DY-0:** 200 seeded v1 states with dyn at defaults vs range 0 + random thr / atk / rel / auto vs ±0.004 dB → memcmp-equal, offset reads exactly 0. Extends V1.
- **DY-0n:** range −1 → must differ.
- **DY-gc:** Bell / LS / HS / Tilt × Stereo / L / R / M / S × mono, −60…0 dB in 3 dB steps, thr −30, range ±12, s = 1, 1 s settle → |realised gain at f − closed form| ≤ 0.1 dB outside the knee, ≤ 0.2 dB inside. The closed form is re-stated in the harness (house style). Ripple is reported as INFO.
- **DY-gcn:** s = 0.9 closed form → must fail.
- **DY-ta / DY-tr:** 63 % point of `levelDb`, ±10 % (±K below 2 ms).
- **DY-auto:** τ 2 s ± 10 %; 5 s silence leaves avg frozen; unseeded → offset exactly 0.
- **DY-k:** 4 Hz ±20 dB AM noise + tone, range ±12, type × slope 0…7 × 5 placements × 48 k / 96 k. **Local 5 ms-frame κ** ≤ 4.0 × refRender fed the band's own offset trajectory (`pattern_click_kappa_masked_by_level_change`).
- **DY-kh:** hard-step control ≥ 10 × refRender.
- **DY-x:** dynamics active through Bell → Low Cut → Bell, Bell → High Shelf, Stereo → Mid, scored with the PLAN-2.4 step rows. Detector reset asserted via the hook.
- **DY-s:** wake / sleep counts.
- **DY-z:** through-0 dB crossing, `structureMismatches` == 0.
- **DY-nan:** NaN / inf / 60 s silence / denormal tail → finite, recovers, offset exactly 0.
- **DY-blk:** T1g block patterns with dynamics moving → bit-identical.
- **DY-ag:** AG target unchanged by detector motion.
- **DY-a:** malloc_logger window, 0 allocations, planted control counted.
- `--g10` modes **G10j / G10k / G10l** are added. They are not run in the default battery.
**Verification:** [x] Render 186 + new rows / 0 FAIL, default and `--long` (after Taylor's W2 calls; see PROGRESS "Taylor calls (W2)"). [x] Every row's control fails as designed (`pattern_gate_stimulus_below_threshold_is_vacuous`).
**Dependencies:** 2.3 · **Effort:** Large

#### Task 2.5: DSP mutants
**Outcome:** ≥ 10 mutants, scripted like `verify-4.1/mutants41v.py`:
- offset computed as `0.0 * x` for disarmed bands (breaks the "never written" rule)
- `setDynOffset` after `configure`
- one slot only
- `gainIsZero` without `!dynArmed`
- knee W = 0 (hard knee)
- no deadband exact-0 publish
- Stereo sum-link instead of max
- detector post-EQ
- auto unfrozen in silence
- range not scaled by Gain Scale
- missing reset on placement change
- Auto Gain fed the live curve

**Verification:** [x] Each one is caught by a named row. A survivor is either given a row or argued equivalent in SUMMARY (execute/mutants-w2/: 22 / 24 caught after the click fix; W02a and W18 argued equivalent in PROGRESS).
**Dependencies:** 2.4 · **Effort:** Medium

---

### Wave 3: CPU early reading (C3)

#### Task 3.1: Measure G10j / k / l now, before UI work
**Outcome:** a background `--g10` run on a quiet machine with only the new modes plus G10a / G10b as reference.
**Verification:** [x] G10j ≤ 35 %, G10k ≤ 10 %, G10l ≤ G10a + 5 % (17.56 / 3.415 / 1.302 %, G10a 2.796 %; after the click fix 17.43 / 3.375 / 1.237 %, G10a 2.789 %; deadband stays 0.02 dB; execute/w3-g10/, w3-g10-fix/).
- On a fail, re-measure once. If it fails again, raise `kDynDeadbandDb` (0.02 → 0.05 → 0.1), re-run DY-gc / DY-k, and record the chosen value.
- If it still fails at 0.1 dB: STOP and report to Taylor. Do not touch the design path inside this milestone.
**Dependencies:** 2.4 · **Effort:** Small

---

### Wave 4: Display model and editor feed (DYN-05, data half)

#### Task 4.1: DisplayModel live / span designs
**Outcome:** `Source/analysis/DisplayModel.{h,cpp}`:
- A `DynSnapshot` (5 raw floats) plus the live offset quantised to 0.1 dB join the change test. The static `Entry.snapshot` and its design are unchanged, so the v1 packet `sections` stay byte-identical.
- Per armed band: **span** = `offsetGainDb(gEff, rangeEff)`; **live** = `offsetGainDb(gEff, liveDb)` when |liveDb| ≥ 0.05 dB.
- `sleeps` mirrors `!dynArmed`.
- Packet adds `dyn: {armed, rangeDb, liveDb, auto}`, `liveSections/liveOnePoles`, and `spanSections/spanOnePoles` (present only when armed).
**Verification:** [x] Native diff rows (19 / 19) still pass for unarmed states. [x] The packet for an unarmed band is byte-equal to 0.11.0 (render DM-v1 / DM-v1n, DM-dyn / DM-dynn; execute/w4/).
**Dependencies:** 2.3 · **Effort:** Medium

#### Task 4.2: Editor relays + timer
**Outcome:** `PluginEditor.h/.cpp`: 5 × 24 more relays and attachments in `BandRelays`, with relays declared before attachments. The 60 Hz timer emits `eqSections` when a live offset or armed flag changes. The `PeakHold`-style read covers the max over ticks only if the curve flickers: it is not needed for an offset, so the latest value is used.
**Verification:** [x] Editor bench 3.3 / 4.1 / 4.2 rows still ALL-PASS (316 params; execute/editor-bench, execute/w4/). [x] Debug 0 assertions.
**Dependencies:** 1.1, 4.1 · **Effort:** Medium

#### Task 4.3: G9 (b) extension
**Outcome:** `--dump-g9` also dumps live and span packets with the C++ closed form. `g9b.mjs` scores them at 0.01 dB. New control 7: "composite drawn from static when a live packet exists" must miss by > 0.05 dB.
**Verification:** [x] `tests/g9b/run.sh` PASS and 7 / 7 controls (plus the existing ones) (45 armed draws `dNNN.json`; composite / span / live worst 2.9e-8 / 6.0e-10 / 1.4e-10 dB; control 7 misses by 65.3 dB; execute/w5b/).
**Dependencies:** 4.1, 5.2 (the page evaluator path) · **Effort:** Medium

---

### Wave 5: Page (DYN-05, UI half)

#### Task 5.1: Second strip row "Dynamics" (C5)
**Outcome** (`Source/ui/public/index.html`):
- `#strip` becomes two rows. Row 1 is the existing DOM, unchanged. Row 2: caption "Dynamics", then Range, Threshold (suffix "rel" when Auto is on), Attack, Release fields via `bindField`, and an Auto toggle styled like the existing segment / ibtn controls.
- `--strip-h` goes from 76 px to about 120 px. Measure it: the row height is equal to the field row, and the gap matches the existing 8 px rhythm. The display row absorbs the loss, which is about 44 px at the 500 px minimum height. Check that the display still reads at 960 × 600 and 800 × 500.
- Row 2 is **disabled (hatched `.off`), not hidden**, for Low Cut / High Cut / Notch / Band Pass, matching the `cell-gain` policy. It shows "—" when no band is selected.
- Content-sized boxes are pinned at the widest language (`pattern_language_width_pins_content_sized_boxes_move`).
- Tooltips for the five fields, including C4's "Listen plays what the detector hears".
**Verification:** [x] Headless screenshots at 800 × 500 and 960 × 600 in en / fr / zh, gain type and gainless type, reviewed for alignment with row 1's cell edges (execute/w5/screens/; every row 2 edge on a row 1 edge, 0 px, 800 … 1600 px wide). [x] No horizontal overflow (`scrollWidth` with `nowrap` probe, `pattern_scrollwidth_fit_gate_misses_wrapped_caption`): 0 in all 24 shots.
**Dependencies:** 4.2 · **Effort:** Large

#### Task 5.2: Display span, live curve, node ring, readout
**Outcome:**
- `draw()` draws a per-band span fill (pigment α 0.10) between the static and span responses. The composite and the band curve use the live response when a live packet exists.
- `composeSum` takes the live map.
- `drawNode` draws a ring at r + 4.5 px, 1 px, in the band pigment: solid while |liveDb| ≥ 0.1 dB, dashed when idle.
- `drawReadout` appends "±x dB dyn".
- The payload doc comment above `onEqSections` is updated.
- One draw per frame is kept (3.3 deviation).
**Verification:** [x] E-fps unchanged within the 3.3 gate with 24 armed bands moving (informal headless reading in W5: frame rate unchanged, frame cost 1.8 → 4.2 ms median; the formal row is E-dyn-fps, 5.3). [x] Visual check: the span reads in both directions (cut / boost) and at the shelf plateau.
**Dependencies:** 4.1, 5.1 · **Effort:** Medium

#### Task 5.3: Editor bench rows
**Outcome:** new rows:
- **E-dyn-live:** the live curve repaints at 60 Hz while the offset moves.
- **E-dyn-ring:** a ring only on armed bands.
- **E-dyn-off:** row 2 is disabled for the four gainless types and enabled for the four gain types.
- **E-dyn-auto:** the Threshold suffix flips with Auto, and the host text matches.
- **E-dyn-fps:** 24 armed bands moving ≥ the E-fps line.

Add 4 page mutants (ring on unarmed, static composite with live present, row hidden instead of disabled, suffix stale).
**Verification:** [x] Release + Debug ALL-PASS, mutants caught. Lockstate checked first (`pattern_locked_screen_throttles_wkwebview_bench`). (execute/w5b/: + 4 polish rows; E-dyn-fps split two-tier by Taylor's call: E-dyn-fps8 to the 3.3 line, E-dyn-fps24 vs the W5 reference, its control a forced double draw; mutants 9 / 9 + control caught; Debug 0 assertions, 0 leaks; lockstate 0 / 0.)
**Dependencies:** 5.1, 5.2 · **Effort:** Medium

---

### Wave 6: i18n (DYN-05)

#### Task 6.1: Glossary first, then strings
**Outcome:**
- Suite glossary entries first (Dynamics, Range, Threshold, Attack, Release, Auto (relative), "rel", "dyn") (`pattern_parallel_localizers_need_glossary_first`).
- Then `js/i18n.js` en strings: caption, 4 field captions, toggle, suffix, unit, 5 aria, 5 tooltips, readout token. The readout uses setLabel tokens + `data-i18n-vars` (`pattern_composed_readout_needs_setlabel_tokens_and_tour_row_budget`).
- fr drafts by Claude are marked `reviewed: false` for these keys only; the rest of fr stays reviewed. zh is authored at `'mt'`.
- `tests/i18n-states.json`: three states **appended last** (dynamics enabled, Auto on, gainless disabled), with the probe state-count pin bumped (`pattern_i18n_states_new_state_goes_last`).
- `tests/ui-stub/generic-overrides.json` regenerated via `gen-overrides.py`.
**Verification:** [x] All five UI gates 0. [x] check-i18n green. [x] Suite lints 0. [x] fr lint gate green. (execute/w6/: glossaries + 3 states appended (8 measured; check-ui-labels has no state-count pin for this plugin, SUMMARY-3.1), overrides 96 skewed sliders; screens 24 / 24 overflow 0, row-2 text slack >= 5.2 px.)
**Dependencies:** 5.1, 5.2 · **Effort:** Medium

---

### Wave 7: Factory preset "De-ess" (C2)

#### Task 7.1: Append #14
**Outcome:** `FactoryPresets.h` spec table gains "De-ess" at index 14, defined in engineering units via `convertTo0to1` (`pattern_factory_preset_normalized_ignores_skew`):
- one Bell at 6.5 kHz, Q 2.0, gain 0
- dyn range −8, Auto On, threshold −30 raw (= 0 dB rel; Taylor's call 2026-11-17, was −24 raw / +6 rel), attack 1 ms, release 80 ms, Stereo
- all other bands off
- **no output gain** (`feedback_presets_never_set_output_gain`)

The bank hash changes, so the Factory/ refresh path rewrites the bank. The 13 existing presets stay byte-identical.
**Verification:**
- [x] FC1 spec pin updated for #14 only (the 13 v1 keep `dc778e7b20220d2d`; the 14-preset table `4f935a15847fa4fe`).
- [x] FC2 invariant row for De-ess (FC2d; threshold 0 dB rel by Taylor's call 2026-11-17, was +6 rel: sibilant 5.22 dB, voice alone 0.48 dB; PROGRESS "Taylor calls (W7)"): a sibilant stimulus (noise burst at 6.5 kHz) is reduced by ≥ 4 dB at the band, and a quiet one by ≤ 0.5 dB.
- [x] PN1 name fit in en / fr / zh (14 names).
- [x] **DY-fp:** (13 / 13 bit-identical; control DY-fpn 13 / 13, 7 audio-eligible; no fix needed) each of the 13 v1 presets applied *after* an armed state renders SHA-equal to the same preset on a fresh instance. If it fails, the validated apply is not resetting unspecified params (`pattern_preset_apply_needs_reset_to_defaults`). Fix it in the processor's apply hook, not in the shared module.
- [x] Real Factory/ holds 14 + sentinels and User/ is untouched (bank-hash `ccab6aabfc969e20`, 0.12.0; the 13 files byte-equal to 0.11.0 bar the version field; User/ still absent).
**Dependencies:** W2, 6.1 (name strings) · **Effort:** Medium

---

### Wave 8: Version + docs

#### Task 8.1: 0.12.0
**Outcome:**
- `CMakeLists.txt` `OPEQ_VERSION 0.12.0`.
- A `CHANGELOG.md` `## [0.12.0] - 2026-11-xx` entry: Added dynamics (five per-band params, detector, Auto, strip row, span / live curve / ring, De-ess). Notes cover the K-grid attack quantisation, Listen = detector key, Auto Gain static only, and v1 sessions unchanged. The heading uses the bracket form (`pattern_changelog_heading_must_be_bracket_form_and_partial_fix_is_worse`).
- `.planning/REQUIREMENTS.md` gets DYN-01 … 06.
**Verification:** [x] OPEQ_VERSION 0.12.0; CHANGELOG `## [0.12.0] - 2026-11-17` (extractor 28 lines, stops at 0.11.0); REQUIREMENTS DYN-01 … 06.
**Dependencies:** W7 · **Effort:** Small

---

### Wave 9: Binding battery (fresh objects)

#### Task 9.1: Full re-run on the final tree
**Outcome:** a clean rebuild, then this battery in `execute/battery/`, following the `verify-4.2/battery` recipe:
- designer 150 / 0 / 18
- render all rows / 0, default and `--long`
- XR-lid 16 / 16 SHA-equal to 0.5.0; N1e `6274ff9b5b0e488a`
- params golden (316) + L1v1
- G9 (b) incl. control 7; meter-ballistics
- five UI gates 0; PN1; WebView2 gate
- editor bench Release + Debug ALL-PASS
- `./scripts/build-and-install.sh O-ParametricEQ` (cache clear + dual-variant sweep)
- pluginval 10 VST3 / AU; `auval`
- Factory/ unchanged across the validators
- **`--g10` last and alone**: G10a / b / c / d unchanged lines, G10j / k / l per C3

**Verification:** [ ] Every step rc 0, logged.
**Dependencies:** W8 · **Effort:** Large (wall-clock)

#### Task 9.2: SUMMARY + state + commit
**Outcome:**
- `SUMMARY.md` (template `assets/summary-template.md`): deviations, the deadband value chosen, CPU readings, mutant scores.
- STATUS.yaml execute complete; STATUS.md Current Position line.
- A HANDS-ON list for Taylor: Logic AU / Reaper VST3 with the De-ess preset on vocals; dynamic shelf on a drum bus; Auto threshold across a quiet → loud passage; strip row in French; the owed 4.2 Shift-to-listen check.
- Path-scoped commit, after I5's re-check. **No push, no tag.**
**Dependencies:** 9.1 · **Effort:** Small

---

## Dependency Graph

```
0.1 → 0.2 → 1.1 ─┬→ 1.2 ─┐
                 ├→ 1.3 ─┼→ 1.4 → 2.1 → 2.2 → 2.3 ─┬→ 2.4 ─┬→ 2.5
                 │       │                         │       └→ 3.1
                 │       │                         └→ 4.1 ─┐
                 └───────┴─────────────────────────────────┴→ 4.2 → 5.1 → 5.2 ─┬→ 4.3
                                                                               ├→ 5.3
                                                                               └→ 6.1 → 7.1 → 8.1 → 9.1 → 9.2
```

**Parallelizable:** 1.2 ∥ 1.3. 2.5 ∥ 3.1 ∥ 4.1, once 2.4 / 2.3 are done. 4.3 ∥ 5.3 ∥ 6.1 after 5.2.

## Execution Order

| Order | Tasks | Gate before moving on |
|---|---|---|
| 1 | 0.1, 0.2 | baseline equals VERIFICATION-4.2 |
| 2 | 1.1 → 1.2 ∥ 1.3 → 1.4 | L1v1, L3au, S6 / S6b, I1 |
| 3 | 2.1 → 2.2 → 2.3 | I1, build clean |
| 4 | 2.4, then 2.5 ∥ 3.1 ∥ 4.1 | DY-* / controls; C3 lines (or STOP) |
| 5 | 4.2 → 5.1 → 5.2 | screenshots reviewed |
| 6 | 4.3 ∥ 5.3 ∥ 6.1 | G9 (b), bench, five UI gates |
| 7 | 7.1 → 8.1 | FC1 / FC2 / PN1 / DY-fp |
| 8 | 9.1 → 9.2 | battery 100 % rc 0 |

Suggested commit points (path-scoped): after W1, after W2 + W3, after W5 + W6, after W7 + W8, and the final one in 9.2.

---

## Risk Notes

1. **Range-0 bit identity lost.** Impact: every v1 session changes. Mitigation: never write the offset for a disarmed band; read-only detector; v1 snapshots untouched (2.2 / 2.3). Gated by DY-0 / DY-0n + I1 after every DSP task, with mutant "0.0 * x" in 2.5.
2. **CPU on 96 dB/oct shelves.** Impact: G10j over budget. Mitigation: measure in W3, before UI work. The deadband ladder is the only allowed lever; otherwise STOP.
3. **Sleep / wake on 0 dB dynamic bands.** Impact: a dynamic band falls asleep and does nothing. Mitigation: `!dynArmed` in SlotBand and DisplayModel; DY-s; `gainIsZero` mutant.
4. **Crossfade with offset mismatch.** Mitigation: set the offset before `configure` (2.2); DY-x; mutant.
5. **LF follower ripple modulates gain.** Mitigation: power follower + deadband. DY-gc reports ripple as INFO. If it is audible in the hands-on, a 2nd-stage smoother at τ = max(attack, 1/f) is a follow-up patch, not this milestone.
6. **Stale dyn values after loading a v1 preset over an armed state.** Mitigation: the DY-fp row (7.1), with a processor-side fix if it fails.
7. **Strip row steals display height at 800 × 500.** Mitigation: measured screenshots in 5.1. If the display becomes unreadable at the minimum size, raise `kMinHeight` (e.g. 500 → 540) as a Taylor call, not silently.
8. **The 0.11.0 build cannot read the new state (S6b).** Mitigation: it is already designed to keep unknown children; the gate proves it.
9. **French width in row 2.** Mitigation: pin at the widest language; nowrap probe.

---

## Domain Agent Instructions

**Execute Agent:** general-purpose (mixed domain: DSP 9 / GUI 6 / Polish 2). It runs every wave. It may delegate W2 to dsp-agent and W5 to gui-agent only with this plan and RESEARCH.md attached in full.

**Domain-specific rules to follow:**
- No allocation, lock, log or exception on the audio thread. `eq::` stays plain C++17 double noexcept.
- Relays are declared before attachments. Use `getScaledValue()` for readouts (`pattern_webview_knob_readout_scaled_value`).
- No param writes another param. Auto is read-time only.
- Harness references are re-stated independently (house style: refRender, closed forms). Never call the engine's `gainComputer` as its own oracle without the restatement.
- Every new row has a control that fails as designed.
- Long runs go in the background. `--g10` runs alone.
- Never set output gain in a preset. Use engineering units via `convertTo0to1`.
- Path-scoped commits; no push, no tag.

**Files the agent should read first:**
- `.planning/improvements/dynamic-eq/CONTEXT.md`, `RESEARCH.md`: decisions, line refs, row specs
- `Source/dsp/Band.h` (`dynOffsetDb`, `withOffset`, control tick), `Source/dsp/SlotBand.h` (slots, `gainIsZero`, wake / sleep), `Source/dsp/BandParams.h` (`offsetGainDb`, `BandInput`): the seam
- `Source/PluginProcessor.cpp` registration (`kBandDefs`, `makeParameter`, reserved comment), step 4 snapshot, segment loop, `clearState`, state I/O
- `Source/dsp/Listen.h` `listenInputFor`: the detector filter mapping
- `Source/ParamText.h`, `Source/analysis/DisplayModel.{h,cpp}`, `Source/ui/public/index.html` (strip, `draw`, `drawNode`, `onEqSections`)
- `tests/render-harness/main.cpp` (V1, L1–L3, S1/S6, M1, PLAN-2.4 step rows, `--g10`), `.planning/stages/4-polish/verify-4.2/battery/`: the recipe

---

## Success Criteria

From CONTEXT.md, the improvement is successful when:

1. [ ] 120 hint-2 params registered. The v1 subset of the params golden is byte-equal (L1v1) and the AU order of v1 params is unchanged (L3au).
2. [ ] Range 0 everywhere: 0.11.0 sessions SHA-equal (XR-lid 16 / 16), N1e hash, and the 13 factory presets audio-identical (DY-0, DY-fp).
3. [ ] DY-gc / DY-ta / DY-tr / DY-auto pass with gated tolerances; their controls fail.
4. [ ] DY-k local-κ rows pass on every type × slope × placement × rate; DY-kh control fails.
5. [ ] G10j ≤ 35 %, G10k ≤ 10 %, G10l ≤ G10a + 5 %.
6. [ ] UI: Dynamics strip row, span, live curve, ring; five UI gates 0; check-i18n green; G9 (b) live / span + control 7.
7. [ ] De-ess #14 ships; FC1 / FC2 / PN1 pass; the 13 are unchanged.
8. [ ] Build clean; pluginval 10 VST3 / AU and auval pass.
9. [ ] All tasks completed; mutants caught or argued equivalent.

---

## Approval

Taylor settled the calls C1 – C5 on 2026-11-17. The plan itself is still awaiting approval: running the next `/improve-milestone O-ParametricEQ` (execute) counts as approval. Ask for revisions before then.

*Generated by improve-milestone plan phase*
