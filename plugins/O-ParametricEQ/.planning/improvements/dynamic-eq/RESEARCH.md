# Research: Dynamic EQ on Bell and Shelf Bands

**Plugin:** O-ParametricEQ
**Milestone:** dynamic-eq
**Created:** 2026-11-17
**Phase:** Research

D-DYN-1 … 8 (CONTEXT.md) are locked and not reopened here. Paths are relative to `plugins/O-ParametricEQ/` unless they start with `/`.

---

## Context Summary

- **Core requirement:** 120 hint-2 params (5 × 24). A per-band internal detector (pre-EQ, band-filtered, on the band's own placement) drives a signed gain offset (±30 dB above threshold) on Bell / Low Shelf / High Shelf / Tilt.
- **Scope:** detector, gain computer, adaptive threshold, click-free coefficients, UI strip section + span + live curve + node ring, i18n, harness rows. No sidechain, no lookahead (recommended below), no below-threshold mode.
- **Success:** range 0 bit-identical to 0.11.0 (XR-lid 16 / 16, factory presets). Closed-form gain-computer and ballistics rows pass. Modulated-gain κ rows pass. G10-style CPU row within budget. v1 subset of the params golden unchanged. Five UI gates, check-i18n and G9 (b) all green.

---

## Headline finding: the engine already has the dynamic-gain seam (DSP-07)

Phase 2.3 built and gated the injection point. It is held at 0 in v1.

| Fact | Where |
|---|---|
| `double dynOffsetDb = 0.0` on every `eq::Band` slot. Documented as "a later detector only has to write it". | `Source/dsp/Band.h:134-139` |
| Read at `snapTo`. Summed into the design gain after the 20 ms control ramp. | `Band.h:221-234`, `withOffset` `Band.h:564-572` |
| Read at every control tick. An offset change alone makes the band "moving" for ONE interval: one design, then per-sample interpolation, with no second 20 ms ramp ("a detector's output is not smoothed a second time"). | `Band.h:84-87`, `Band.h:291-324` |
| Ignored for the four gainless types (returns 0). This gives D-DYN-5 "inert" for free. | `Band.h:554-560` |
| `offsetGainDb`: the one sum. An offset of exactly 0 is **not added**, so the gain is bit-for-bit the static one. Clamped ±60 dB. Non-finite offset is read as 0. | `Source/dsp/BandParams.h:191-202` |
| The processor passes offset 0 into `makeBandInput`. Each slot reads its own offset. | `Source/PluginProcessor.cpp:640-646`, `BandParams.h:315-325` |
| Test accessor `getBandDynOffsetDb(band)` already exists. It reads slot 0 only. | `PluginProcessor.cpp:632-638`, `PluginProcessor.h:258` |
| **Not wired:** SlotBand never writes the offset to either slot ("wiring a non-zero offset to both slots is v1.x"). | `Source/dsp/SlotBand.h:129-131` |
| Sleep test requires the current slot's offset to be exactly 0. | `SlotBand.h:258-263` |
| Render row V1 gates "the dynamic offset reads exactly 0". | `tests/render-harness/main.cpp` header, row list "V1" |

**Consequence:** if the offset stays exactly `0.0` (a double literal, never computed), every instruction on the band path is the 0.11.0 one. Range-0 bit identity therefore comes structurally, not from tuning (see Q2).

---

## Implementation Approach

### Recommended approach: "Detector → offset at the control tick, existing design-per-tick + per-sample interpolation"

```
per host block (step 4, PluginProcessor.cpp:893-958)
  read DynSnapshot[b] = {range, threshold, auto, attack, release} (5 extra atomics per band)
  armed[b] = isGainType && active && |range * scale/100| >= 0.01 dB
  detector[b].configure(listenInputFor(input), attack, release, fs)   // design only if changed
per segment (PluginProcessor.cpp:1037-1189)
  on a tick (phase == 0), BEFORE the band control ticks (1045-1046):
      off_dB[b] = armed ? gainComputer(detector[b].levelDb(), thrEff[b], rangeEff[b]) : 0.0
      bands[b].setDynOffset(off_dB[b])       // SlotBand -> both slots' dynOffsetDb
      dynLive[b].store(off_dB[b], relaxed)   // display feed
  NEW: for each armed listed band, detector[b].run(work[0]+pos, work[1]+pos, m)   // pre-EQ: no band has run on this segment yet
  bands process (1124-1126), unchanged
```

- **Pre-EQ tap.** Inside a segment, `work[lane] + pos … + m` is still the converted input when the band loop starts (`PluginProcessor.cpp:1122-1126`). No band has touched those samples yet. So the detector reads the true input of the whole EQ with no extra copy. This is upstream of the Router placement, auto gain, listen and output gain. The `dry` copy (`1104-1120`) is conditional and is not needed.
- **Detector latency.** The offset applied at tick *t* reflects input up to *t−1*. Then the existing interpolation spreads it over the next K samples. Effective control delay is K to 2K samples (16 / 32 / 64 at ≤48 k / ≤96 k / above, `ControlRamp.h:85-88`): 0.33–0.67 ms at 48 k. Attack settings below ~1 ms are quantised by the grid. Document this; do not chase it.
- **Gain Scale scales the range.** `rangeEff = range × scale / 100`, using the same `scale` the snapshot already reads (`PluginProcessor.cpp:896`, `BandParams.h:227-232`). Reasons: Gain Scale 0 % means "flat EQ" and must silence dynamics too. At 100 % it is exact (×100/100 in double, same as the gain path). Recommend **yes**.

**Pros:** zero new coefficient machinery. It inherits the stability argument (one interpolated (g, k) per sample, RESEARCH-2.3 Q2, `SectionEngine.h` header), the structure assert, the block-size invariance and the 2.1b continuity. Range 0 never writes the offset, so bit identity is structural.
**Cons:** every tick the offset moves, the band runs a full polished design. 24 continuously moving 96 dB/oct shelves cost about G10i (27.84 %). A deadband (Q2) limits this to ticks where the offset actually moves.

### Alternatives considered

| Alternative | Why not |
|---|---|
| Per-sample coefficient recompute | 16–64× the design rate of the recommended path. The existing interpolation is already per-sample smooth. |
| Parallel "delta" bell: static band plus a dynamically scaled peaking difference | Changes the topology (second filter, sum) at range ≠ 0. Breaks "one band = one cascade", which the display packets, G9 (b), G8 first-sample gain and the fade reference all assume. No equivalent exists for 8-section shelves. |
| Seed-only (no polish) design while dynamic | Seed→polished switching is a coefficient discontinuity, which is exactly what the 2.1b rework removed (RESEARCH-2.1b-continuity). Saves CPU only on gain2 sections. |
| Gain-only shelf recompute | The shelf pair positions depend on gain (`r = Gl^(1/2N)`, `Prototype.h` `shelfSections`). Every section moves, so there is no cheap partial update. |
| Detector in its own band-order position (post-previous-bands) | D-DYN-6 says pre-EQ. Post-EQ detection also makes bands interact. |

---

## Answers to the open calls (Q1–Q16)

### Q1. Where dynamic gain enters

Path: raw `bNN_gain` → `readBandSnapshot` (`PluginProcessor.cpp:595-610`) → `makeBandInput`: `gEff = clamp(gain·scale/100 + 0)` (`BandParams.h:229-232`) → `SlotBand::request` / `settle` → `Band::setTarget` → `ControlRamp` (gain in dB, `ControlRamp.h` header) → at the tick `withOffset(ramp.getDesignSettings(), offset)` (`Band.h:302`) → `Designer::design` → `buildPrototype` on |gEff| (`Prototype.h` `buildPrototype`), with inversion for a cut (`Designer.h` `finish`) → `sectionIncrements` → per-sample `rampSection` / `svfTick` (`SectionEngine.h`).

**Inject at `Band::dynOffsetDb`, via a new `SlotBand::setDynOffset(double)` that writes BOTH slots.** Write it before the slots' control ticks, and before `configure` on any incoming slot (because `snapTo` reads it, `Band.h:228`). No change to `makeBandInput` / `effectiveBandInput`: the processor and DisplayModel keep passing offset 0. Gain Scale scales the range: yes (above).

Sign crossings work as they do today: static +3 with offset −6 passes through 0 dB. The design flips `inverted` (`Designer.h` `seedSections`) and the structure (section count, half flags) is unchanged. This is the same as a gain-knob sweep through 0, already covered by M1 / G3 and the `structureMismatches` counter (`Band.h:304-313`). Gate it anyway (DY-k).

### Q2. Coefficient-update strategy, cost, range-0 identity

**Existing design:** the control grid is K = 16 / 32 / 64 (`ControlRamp.h:85-88`). On a moving tick the band runs one `designer.design` per band (polish included). Then the 8 section parameters (g, k, mL, mB, mH, G, cL, cH) move linearly per sample (`Band.h:315-322`, `stepCoefficients` `Band.h:362-371`). a1–a3 are re-derived from the interpolated (g, k) every sample (`SectionEngine.h` header). Structural changes go through the 2-slot crossfade (`SlotBand.h`). **Dynamic gain rides this path unchanged.** Rate: **one design per K-sample tick (the existing grid), per-sample interpolation.** No new rate constant.

**Section counts** (`Prototype.h` `sectionCount`): Bell = 1 (gain2, polished). Shelf / Tilt at slope order N = ⌈N/2⌉ sections, ⌊N/2⌋ of them polished gain2. 96 dB/oct is N = 16, so 8 polished sections (`maxSections` = 8, `EqTypes.h:58`).

**Cost estimate** (from the 0.11.0 `--g10` log, `.planning/stages/4-polish/verify-4.2/battery/g10.log`):

| Case | Measured / estimated (48 k stereo, 512) |
|---|---|
| G10i: 24 HS × 96 dB/oct all moving (= worst-case dynamics, design every tick) | **27.84 %** measured |
| G10b: 24 HC × 96 all moving (no polish) | 5.65 % measured |
| ⇒ polish ≈ (27.84 − 5.65) / (24 × 8) | ≈ 0.12 % per polished section continuously moving |
| 24 dynamic bells continuously moving | ≈ 24 × (0.12 + ~0.1 design/interp) ≈ **5 %** (estimate) |
| 24 detectors (1 SVF section × 2 lanes + follower) | ≈ G10d one-cut 0.12 % × 24 ≈ **3 %** (estimate) |
| 24 armed bands below threshold (offset 0, settled) | detectors only: G10a 3.1 % + ~3 % |

**Deadband (recommended).** Publish a new offset only when |target − last published| ≥ **0.02 dB**, or when the target is exactly 0 (release finished). A sustained level then stops designing, so steady state costs the settled rate. Moving signals still cost the G10i rate. 0.02 dB steps are linearly interpolated over K samples, far below audibility. Make it a named constant, and measure the ripple in DY-gc.

**Release-to-zero snap.** The follower decays asymptotically, so the gain computer's output must reach **exactly 0.0**. The soft knee does this: below `T − W/2` the output is the literal 0. This lets `isMoving` / the sleep test settle.

**Range-0 bit identity (how):**
1. `armed` is false when `|range·scale/100| < 0.01 dB`, or the type is gainless, or the band is inactive. For a disarmed band `setDynOffset` is never called: the offset is never written and stays the initialiser `0.0` (`Band.h:139`). Its detector never runs.
2. The detector pass only **reads** the lanes. It never splits segments, never changes `touched[]` (`PluginProcessor.cpp:982-995`) and never touches the dry copy.
3. `BandSnapshot` (9 floats, memcmp'd at `PluginProcessor.cpp:921-922`) and `RawBand` (8 floats, `BandParams.h:90-105`) are **unchanged**. Dyn params live in a separate `DynSnapshot`, so the v1 change detection is byte-for-byte the same code.
4. `BandInput` gains `bool dynArmed` (default false). `sameBandInput` compares it. With range 0 it is always false, so every v1 comparison is unchanged.
5. Gate it: XR-lid 16 / 16 SHA-equal to 0.5.0, N1e `6274ff9b5b0e488a`, plus the new DY-0 rows below.

### Q3. Detector

| Choice | Recommendation | Why |
|---|---|---|
| Band filter | **Reuse `listenInputFor`** (`Source/dsp/Listen.h:208-250`): Bell → Band Pass at f/Q; Low Shelf → 12 dB/oct low-pass at f; High Shelf → 12 dB/oct high-pass at f; Tilt → Band Pass f, Q 0.7. Realised as an `eq::Band` (1 section) designed by the same Designer. | One definition. **Listen then auditions exactly what the detector keys on** (Q8). Shelves detect the region they act on. 12 dB/oct is enough selectivity at ~1 SVF / lane. |
| Filter motion | Re-design at the block start when the mapped input changes (no ramp). | Side-chain only, so zipper there is not heard. 1 design per change. |
| Level | **Power (y²) follower, branching attack/release, smooth form** (Giannoulis–Massberg–Reiss 2012 "smooth branching"): `p += (y² > p ? αA : αR)·(y² − p)`, α = 1 − exp(−1 / (τ·fs)). Per sample, double. `levelDb = 10·log10(p + 1e-30)` **once per tick**. | RMS-like on steady tones, so the closed form is exact for the harness. Attack still catches transients (de-ess). One log per tick, not per sample. |
| Placement | Stereo: run both lanes, **linked max** `p = max(pL, pR)` (two followers, max at the tick). Left / Right: that lane. Mid: `0.5(L+R)`. Side: `0.5(L−R)`. Mono layout: lane 0 (effective placement already Stereo, `BandParams.h:264-267`). | Max-link: a centred mono source reads the same as single-channel. Sum would read +3 dB hotter on correlated stereo. M/S match the Router's forms (Listen.h:51-56). |
| Pre-EQ | Confirmed: the detector runs on `work + pos` before the band loop of the segment (`PluginProcessor.cpp:1122-1126`). Pre-tap and analyzer are unrelated (`pushTap`, `802-818`). | — |
| Knee | **6 dB soft knee** (quadratic). | Hard knees click on slow-moving level near threshold. 6 dB is the common default. |

**Gain computer with knee** (x = L − T, W = 6):
```
over(x) = 0                      x <= -W/2
        = (x + W/2)^2 / (2W)     |x| < W/2
        = x                      x >= W/2
```
**Closed-form steady state for the harness:** a sine of amplitude A at f gives `L = 20·log10(A·|H_det(e^{jω})|) − 3.0103 dB` (power = A²|H|²/2). `|H_det|` comes from the designed detector section via the existing closed-form evaluator, which the harness already has (`ResponseEval.h`).

### Q4. Gain computer and range mapping

```
rangeEff = range * scale/100                        (dB, signed)
off      = sign(rangeEff) * min(|rangeEff|, s * over(L - T))
gEff_dyn = offsetGainDb(gEff_static_ramped, off)    (existing, Band.h:302)
```
**Recommend s = 1 (dB for dB):** full range is reached at **|range| dB over threshold**. For a cut, the band's region is held at threshold (∞:1 inside the range) until the range is spent, then it passes 1:1. For a boost it is 1:2 upward expansion until spent. Monotone for any s ≤ 1: output never falls as input rises. Musical reading: "threshold is where it holds, range is how far it may move". Alternative s = 0.5 (2:1 / 1:2, full range at 2|range| over) is gentler. This is a genuine Taylor call (Open Question 1).

### Q5. Adaptive threshold (Auto)

- **Average:** a one-pole in the dB domain on `levelDb` at the tick rate, **τ = 2 s**, i.e. `avg += β·(L − avg)` with β = 1 − exp(−K / (2·fs)).
- **Silence:** update only while `L > −80 dBFS`. Below that the average **freezes**, so a gap does not drag the threshold down and pump on re-entry. Unseeded (after a reset), the first above-floor reading seeds `avg = L`. Until then `off = 0`.
- **Param mapping (same param, read differently, no write):** `bNN_dyn_threshold` raw t ∈ [−60, 0].
  - Auto Off: `T = t` (dBFS).
  - Auto On: `T = avg + (t + 30)`. So t = −60 → −30 dB relative, t = 0 → +30 dB relative, and the recommended default t = −30 → **exactly at the average**.
- **Host text** (`Source/ParamText.h`): new kind `Kind::dynThreshold`. The text lambda captures a read-only pointer to the band's `dyn_auto` atomic. Off prints "−30.0 dB"; On prints "+0.0 dB rel". The parser accepts either form, and "rel" means the auto mapping (value − 30). This **reads** another param's atomic and writes nothing, so it is not the VST3 nested-write trap (memory `critical_vst3_nested_param_write_in_listener_never_reaches_host`). Caveat: a host may cache text until the next change. That is acceptable and should be noted in parameter-spec. Host text is English by contract (`PluginProcessor.cpp:77`).
- **Page:** the field shows the same two forms. Caption "Threshold" with suffix "rel" when Auto is on.

### Q6. Defaults

| Param | Range | Skew | Default | Note |
|---|---|---|---|---|
| `dyn_range` | −30 … +30 dB | linear | **0** | normalised 0.5, raw exactly 0 (L5 linear rule) |
| `dyn_threshold` | −60 … 0 dB | linear | **−30 dB** (revised from −24) | band-filtered levels sit lower than broadband; Auto default = "at average" |
| `dyn_auto` | bool | — | Off | — |
| `dyn_attack` | 0.1 … 500 ms | `setSkewForCentre(7.0711)` (geometric mean) | **10 ms** | <~1 ms is grid-quantised |
| `dyn_release` | 5 … 5000 ms | `setSkewForCentre(158.11)` | **150 ms** | — |

Skewed defaults are inexact in float (memory `pattern_stepped_range_snap_makes_zero_default_inexact`, `BandParams.h:54-55`). Keep interval 0. Never compare attack/release to exact values.

### Q7. Auto Gain

Recommend **static curve only**. The code already does this: `autoGain.estimate(desired …)` reads `SlotBand::getDesired()` (`PluginProcessor.cpp:659-667, 1057-1061`; `AutoGain.h:166, 196`). That is the canonical `BandInput` with offset 0. **No AutoGain change.** Compensating the live curve would pump the output against the band (a second, slower compressor). One thing to confirm: `isDirty` must not see `dynArmed` as a level change. It reads only design inputs, but gate it with DY-ag (auto gain on, armed band, the AG target is unchanged by detector motion).

### Q8. Listen

`listenInputFor` ignores gain and gain scale entirely (`Listen.h:33-45`). Listen has never played the band's gain, static or dynamic. It solos the band's region of the dry signal. With the detector built from the same mapping (Q3), **listen = the detector's key signal**: the standard "listen" of a de-esser or dynamic EQ. Recommend **no Listen change**. This reinterprets CONTEXT's "hear it dynamically": you hear what triggers the band. The band's action itself is heard un-soloed. If Taylor wants listen to carry the band's live gain, that is a new Listen voice mapping. Not recommended.

### Q9. Lookahead

**No.** Latency 0 is a gated invariant (L4, Z1/G8, `PluginProcessor.cpp:389-390`). A lookahead would delay the whole EQ, break phase alignment with any parallel chain, and change XR-lid. With a 0.1–1 ms attack plus the K-sample grid, overshoot on transients is ≤ 1 ms. That is fine for an EQ. Revisit only with a sidechain milestone.

### Q10. Display

- **Audio → editor:** `std::array<std::atomic<float>, 24> dynLiveDb` (relaxed store at each tick where it changes) and `std::array<std::atomic<bool>,24> dynArmedFlag`. Lock-free and read only by the editor.
- **DisplayModel** (`Source/analysis/DisplayModel.{h,cpp}`):
  - Keep `Entry.snapshot` (9 floats) and its static design. These are the existing packet `sections`, so the G9 (b) v1 rows are unchanged.
  - Add a `DynSnapshot` (5 raw floats) and a quantised live offset (0.1 dB) to the change test.
  - Per armed band, design two extra variants: **span** = static settings with `gainDbEff = offsetGainDb(gEff, rangeEff)`, and **live** = `offsetGainDb(gEff, liveDb)` when |liveDb| ≥ 0.05 dB.
  - Cost: ≤ 24 extra designs per 60 Hz frame. Bounded by the 3.2 measurement (≤ 324 µs for 24 bands).
- **Packet** (`DisplayModel.cpp:100-141`): add `dyn: { armed, rangeDb, liveDb, auto }`, `liveSections / liveOnePoles`, `spanSections / spanOnePoles` (present only when armed). Payload comment in `index.html:2148-2151` and `onEqSections` `2152-2163`.
- **Page** (`Source/ui/public/index.html`):

| Function | Change |
|---|---|
| `draw()` `1725-1809` | per-band span fill (pigment α 0.10) between static and span responses; composite uses the live response when present |
| `evalBand` `1504-1529` | unchanged; called on the live / span packet shapes |
| `composeSum` `1546-1590` | takes the live response map (no maths change) |
| `drawNode` `1669-1700` | dynamic ring: pigment stroke at r + 4.5, 1 px; solid while |liveDb| ≥ 0.1 dB, dashed when idle; optional small tick at the live gain on the vertical |
| `drawReadout` `1704-1723` | append range ("±x dB dyn") for armed bands |
| `initStrip` `1252-1316`, `bindField` `1111` | five new strip controls, disabled (not hidden) for gainless types (same as `cell-gain` policy) |

- **G9 (b)** (`tests/g9b/`): `--dump-g9` also dumps live and span packets plus the C++ closed form of each. `g9b.mjs` scores them with the same 0.01 dB. New control 7: "composite drawn from static when a live packet exists" must miss by > 0.05 dB.

### Q11. Parameters and state

**Registration** (`PluginProcessor.cpp:227-257`):
- Add a 5-row `kDynDefs` table after `kBandDefs`. Do **not** extend `kBandDefs`: its size is tied to `RawBand` / `numRawBandValues` by static_assert (`118-122`).
- In each `bandNN` group, append the five after `placement`: `bNN_dyn_range`, `bNN_dyn_threshold`, `bNN_dyn_auto`, `bNN_dyn_attack`, `bNN_dyn_release`. Names "B1 Dyn Range" … "B1 Dyn Release".
- `makeParameter` takes a hint argument (hard-coded `{ id, 1 }` at `155`). Pass 2 for these.
- Every range stays a plain start/end/skew (`147-150` comment; memory `critical_lambda_normalisable_range_invisible_to_webview_slider_frontend`).
- `ParamText.kindForId` (`ParamText.h:183-189`) currently falls through to dB for any unknown suffix. Add `ms` (attack, release: "0.10 ms" … "500 ms", with 2 / 1 / 0 decimals by magnitude) and `dynThreshold`. `dyn_range` uses `dbToText`.
- Raw cache: a separate `std::array<std::atomic<float>*, 120> dynRaw`. `kNumParams` / `rawValues` stay v1-sized.
- Rewrite the "RESERVED PARAMETER IDS" comment (`204-226`) as "REGISTERED, hint 2 (0.12.0)" with the new totals: **316 = 74 Bool (50 + 24) / 72 Choice / 170 Float (74 + 96)**.

**AU / VST3 order:** AUv2 sorts by hash and then stable-sorts by hint (`/Users/taylorbrook/JUCE/modules/juce_audio_plugin_client/juce_audio_plugin_client_AU_1.mm:2347-2351`). The 196 hint-1 IDs keep their exact AU order, and the hint-2 IDs come after them. VST3 IDs are hashes. `getParameters()` **indices** of v1 params do shift (b02 starts at 17, not 12). Nothing keys on index: `rawValues` is built by ID (`271-287`), and presets are by ID.

**Gates:**

| Row | Now | Becomes |
|---|---|---|
| L1 | 196, dump == golden byte for byte (`render-harness/main.cpp:859-904`) | 316; new golden (316 rows) byte-equal; **L1v1**: the hint-1 rows of the new dump with the index column dropped == the 0.11.0 golden with the index column dropped, byte for byte. Freeze a copy as `tests/golden/params-v1.tsv`. |
| L2 | every hint 1; 50 / 72 / 74 (`906-955`) | 196 hint 1 + 120 hint 2 by ID suffix; 74 / 72 / 170; 25 groups; every param in one |
| L3 | none of 72 reserved registered (`957-971`) | all 120 registered with hint 2; reserved names unused elsewhere |
| L3au | — | AU list recomputed (hash, then stable by hint): first 196 == 0.11.0 list |
| `check_spec.py` | EXPECTED_TOTAL 196 | 316, plus the KINDS rows for the five; parameter-spec "Full Registration Table (316)" |
| S1 / S6 | S6: "stateVersion=2 loads; next save writes 1" | S1 over 316. S6: v1 blob loads with all 120 at defaults; save writes 2. S6b: a 0.12.0 blob opened by the frozen 0.11.0 build keeps the 120 children (already designed for: `PluginProcessor.cpp:212-217`, step 6 `1430-1431`) |

**stateVersion 2:** `getStateInformation` writes 1 (`PluginProcessor.cpp:1338-1340`). Change it to 2. `setStateInformation` already fills absent params with defaults (`1409-1428`), so a v1 session loads with range 0, which is bit-identical. No migration code is needed; keep reading `stateVersion` (`1372-1373`) for future gates. Presets: the preset manager applies by ID. Factory JSONs carry no dyn keys, so they load at defaults, provided the manager's validated apply resets unspecified params to defaults (memory `pattern_preset_apply_needs_reset_to_defaults`). Confirm with an FP row: each of the 13 factory presets after a dyn-armed state renders SHA-equal to the same preset from a fresh instance.

No range moves and no denormalised / normalised preset trap: the new params have no v1 history (memory `critical_apvts_denormalised_vs_preset_normalised`).

### Q12. Type switches, inert types, detector reset

| Event | Detector filter state | Envelope p | Auto average |
|---|---|---|---|
| freq / Q edit (continuous) | keep, re-design | keep | keep |
| type change within gain types (Bell ↔ shelf ↔ tilt) | reset | keep | keep |
| type → gainless (inert) | stop running | reset to 0 | reset (unseeded) |
| placement change | reset | reset | reset |
| band inactive / disabled / bypass | stop | reset | reset |
| `prepareToPlay`, `goIdle` (full bypass), non-finite `clearState` (`PluginProcessor.cpp:1279-1286`) | reset | reset | reset |

**Crossfades:** both slots receive the same offset every tick through `setDynOffset`. Set the offset on the incoming slot **before** `configure` (`SlotBand.h:525-532`), so the faded-in design already carries it. The fade mixes two slots with the same live gain, so no level step. Going to a gainless type, the incoming slot ignores the offset (`Band.h:554-560`). The crossfade then covers the dynamic → static drop, the same as any structural change.

**Sleep:** a static 0 dB band with range ≠ 0 is the archetypal dynamic band, so it must not sleep.
- `SlotBand::gainIsZero` (`SlotBand.h:478-481`; used at `207, 262, 439, 553`) becomes `isGainType && gEff == 0 && !dynArmed`.
- Mirror this in `DisplayModel::sleeps` (`DisplayModel.cpp:43-46`).
- `dynArmed` false → true on a sleeping band is "continuous, asleep, no longer sleeps" → the existing **wake** path (`SlotBand.h:571-584`).
- true → false goes through the existing 50 ms sleep count, once the offset is exactly 0.

### Q13. i18n

New strings (en, then fr / zh drafts; zh authored at `'mt'` per suite policy):
- Section caption "Dynamics"
- Field captions "Range", "Threshold", "Attack", "Release"
- Toggle "Auto"
- Suffix "rel"
- Unit "ms"
- 5 aria labels (`band-dyn_*`)
- 5 tooltips: what range does (signed), threshold (absolute vs Auto-relative), attack, release, Auto
- Readout token "dyn"

Order of work:
- **Glossary first:** add Dynamics / Range / Threshold / Attack / Release / Auto (relative) to the suite glossary used by the 4.1 fr / zh revision (memory `project_i18n_fr_lint_and_glossary`, `pattern_parallel_localizers_need_glossary_first`).
- Strings live in `Source/ui/public/js/i18n.js`.
- Gates: `scripts/check-i18n.js`, `check-ui-labels.js`, `check-ui-canon.js`, `boot-all-uis.js`, plus `tests/ui-stub/generic-overrides.json` (regen via `gen-overrides.py`).
- New `tests/i18n-states.json` states (dynamics enabled; Auto on; gainless type disabled) are **appended last**, with the probe's state-count pin bumped (memory `pattern_i18n_states_new_state_goes_last`).

**Width risk:** five more strip cells at the 800 px minimum header (4.1 call) with French captions. Pin the content-sized boxes at the widest language (memory `pattern_language_width_pins_content_sized_boxes_move`). A second strip row or a "Dynamics" disclosure cell may be needed. Decide in a UI-SPEC / plan, not here.

### Q14. Harness rows (proposed)

| Row | Harness | What | Pass |
|---|---|---|---|
| DY-0 | render | 200 seeded random v1 states. Dyn params at defaults vs range 0 with random threshold / attack / release / auto, and vs range ±0.004 dB (below the 0.01 arm floor) | memcmp-equal; `getBandDynOffsetDb` reads exactly 0 (extends V1) |
| DY-0n | render | same with range −1 dB | must differ |
| XR-lid, N1e, FP5* | render | unchanged rows | SHA-equal to 0.5.0, `6274ff9b5b0e488a` |
| DY-gc | render | sine at the band f (Bell, LS, HS, Tilt × Stereo / L / R / M / S × mono). Levels −60 … 0 dB in 3 dB steps, absolute thr −30, range ±12, s = 1. Settled 1 s; band gain read at f via the realised design (`getBandRealisedDesign`) | |gain − closed form| ≤ 0.1 dB outside the knee, ≤ 0.2 dB inside |
| DY-gcn | render | closed form with s = 0.9 | must fail |
| DY-ta / DY-tr | render | 20 dB tone step up / down; attack {1, 10, 100} ms, release {50, 150, 1000} ms; time constant from the 63 % point of `levelDb` (test hook) | ±10 % (±K samples below 2 ms) |
| DY-auto | render | −40 dB tone then −20 dB: τ of avg | 2 s ± 10 %; 5 s of silence leaves avg unchanged (frozen); unseeded → off exactly 0 |
| DY-k | render | modulated stimulus: noise + tone, 4 Hz ±20 dB AM, range −12 / +12. Type {Bell, LS, HS, Tilt} × slope {0 … 7} (shelves / tilt) × placement {5} × rates {48 k, 96 k}. **Local 5 ms-frame κ** ≤ 4.0 × refRender (the 2.3 design-per-sample reference fed the band's own offset trajectory) | memory `pattern_click_kappa_masked_by_level_change` (whole-window κ is blind here) |
| DY-kh | render | hard-step control (offset applied with no interpolation) | ≥ 10 × refRender (non-vacuity) |
| DY-x | render | dynamics active: Bell → Low Cut → Bell, Bell → High Shelf, placement Stereo → Mid during gain motion | step-row scoring of PLAN-2.4 (2nd difference, local κ, hard control); detector reset asserted via hook |
| DY-s | render | static 0 dB, range −6, loud input: band running and acting; range → 0: asleep after `sleepTicks` | wake / sleep counts |
| DY-z | render | crossing: static +3, range −12 driven through 0 dB | `structureMismatches` == 0; κ as DY-k |
| DY-nan | render | NaN / +inf input with 24 armed bands; 60 s silence; denormal tail | finite, recovers (S6-style); offset exactly 0 after silence |
| DY-blk | render | T1g block patterns {1, 32, 64, 512, 2048, random} with dynamics moving | bit-identical |
| DY-ag | render | auto gain on + armed band: AG target unchanged by detector motion | exact |
| DY-a | render | malloc_logger window with dynamics moving (A2-style) | 0 allocations; planted control counted |
| L1 / L1v1 / L2 / L3 / L3au / S1 / S6 / S6b / HT1 (+ms, +rel) | render | see Q11 | — |
| G10j | render `--g10` | 24 High Shelves × 96 dB/oct, all armed, continuously moving (AM noise) | **≤ 35 %** (the G10b line) |
| G10k | render `--g10` | 24 Bells armed, continuously moving | ≤ 10 % |
| G10l | render `--g10` | 24 armed Bells held below threshold (detectors running, offset 0, settled) | ≤ G10a + 5 % |
| g9b ctl 7 | g9b | live / span packets | 0.01 dB; control 7 misses > 0.05 dB |
| designer | — | no designer change → no new rows (150 / 0 / 18 must hold) | — |
| editor bench | E-dyn | live curve repaints at 60 Hz while gain moves; ring drawn for armed bands only; strip disabled for the four gainless types | — |

### Q15. Dynamic factory preset

Recommend **yes, one, appended as #14**: "De-ess". Bell 6.5 kHz, Q 2.0, gain 0, range −8, Auto On, threshold −24 (+6 rel), attack 1 ms, release 80 ms, Stereo. It is the clearest demonstration of the feature, and the existing 13 stay byte-identical.

Cost:
- The bank hash changes (Factory/ refresh path, `PluginProcessor.cpp:317-338`).
- FC1 spec pin / FC2 invariants gain a row.
- PN1 needs the name fit.
- Never set output gain (memory `feedback_presets_never_set_output_gain`).

This is Taylor's call (Open Question 2).

### Q16. Reuse

- `plugins/O-MultiBandCompressor/Source/dsp/EnvelopeDetector.h`: float, `std::vector::resize` in `prepare`, a JUCE dependency and a 10 ms RMS ring buffer. It does not fit `eq::` (C++17, double, noexcept, allocation-free, block-size invariant). **Do not reuse.**
- Nothing in the plugin is reusable as-is. Write **`Source/dsp/Dynamics.h`** (new, about 200 lines) containing:
  - `DynDetector`: an `eq::Band` filter, 2 power followers, link, levelDb
  - `gainComputer()`: pure function, used by both engine and harness
  - `AutoThreshold`
- The harness closed form calls the same `gainComputer` plus an independent restatement. Per house style, the reference is re-stated in the harness, as in refRender / fadeRefRender.

---

## Affected Components

| File | Change | Complexity |
|---|---|---|
| `Source/dsp/Dynamics.h` (new) | detector, followers, link, soft-knee gain computer, auto threshold, reset API | Medium |
| `Source/dsp/SlotBand.h` | `setDynOffset` (both slots, before configure); `gainIsZero` honours `dynArmed`; header comment (v1.x note) | Medium (sleep / wake subtleties) |
| `Source/dsp/BandParams.h` | `BandInput::dynArmed`; `sameBandInput`; classify as continuous | Low |
| `Source/dsp/Band.h` | comments only (the seam exists) | Low |
| `Source/PluginProcessor.h/.cpp` | `kDynDefs` + hint-2 registration; `dynRaw` cache; `DynSnapshot`; arming; detector pass per segment; tick-time offset write; live atomics; reset hooks (prepare / goIdle / clearState); stateVersion 2; reserved-comment rewrite | High |
| `Source/ParamText.h` | `ms` and `dynThreshold` kinds, parsers | Low |
| `Source/analysis/DisplayModel.h/.cpp` | dyn snapshot, live / span designs, packet fields, `sleeps` | Medium |
| `Source/PluginEditor.h/.cpp` | 5 × 24 more relays / attachments (`BandRelays`), timer emits on live-offset change | Medium |
| `Source/ui/public/index.html` | strip section, span fill, live composite, node ring, readout, payload doc | High |
| `Source/ui/public/js/i18n.js` + glossary | new strings en / fr / zh | Medium |
| `Source/FactoryPresets.h` | only if Q15 = yes | Low |
| `CMakeLists.txt` | `OPEQ_VERSION 0.12.0` (line 7) | Low |
| `CHANGELOG.md`, `.planning/parameter-spec.md`, `.planning/params.tsv`, `REQUIREMENTS.md` | 316-param spec, DYN-01 … 06 | Low |
| `tests/render-harness/main.cpp` | rows in Q14; L/S rows amended; `--g10` j/k/l | High |
| `tests/golden/params.tsv`, `params-v1.tsv` (new), `check_spec.py` | golden regen + v1 freeze | Low |
| `tests/g9b/*` | live / span dump + control 7 | Medium |
| `tests/ui-stub/generic-overrides.json`, `tests/i18n-states.json` | new controls / states (append last) | Low |

**JUCE modules:** `juce_audio_processors` (AudioParameterFloat / Bool, groups, version hints). DSP is plain C++17 (house rule). **External:** none.

---

## Complexity Assessment

**Overall: High.** About 15 files. Significant DSP change on the audio path. Significant UI change. 120 params added. No breaking change.

### Risk areas

| Risk | Mitigation |
|---|---|
| Range-0 bit identity lost (an offset computed as `0.0` through arithmetic, the detector pass touching lanes, a `BandInput` field breaking memcmp / ordering) | Disarmed bands never call `setDynOffset`. The detector is read-only. `BandSnapshot` / `RawBand` untouched. DY-0 / DY-0n + XR-lid + N1e. |
| VST3 nested-param-write trap (Auto "re-reading" threshold) | No param writes another. Auto is a read-time mapping. Host text only **reads** the auto atomic. |
| CPU on 96 dB/oct shelves (design per tick with 8 polishes) | 0.02 dB deadband; G10j ≤ 35 %; measure first in the plan's DSP wave. If over, raise the deadband before touching the design path. |
| NaN / −inf at silence | `p + 1e-30` before log10; offset passes `offsetGainDb`'s non-finite guard (`BandParams.h:199`); detectors reset in the non-finite path (`PluginProcessor.cpp:1279-1286`); DY-nan. |
| Denormals in followers / filter | `ScopedNoDenormals` already set (`PluginProcessor.cpp:841`); the power floor keeps p ≥ 1e-30; DY-nan denormal tail. |
| Sleep / wake regressions (0 dB dynamic bands) | `gainIsZero` with `!dynArmed` in SlotBand and DisplayModel; DY-s; existing XR sleep rows. |
| Low-frequency ripple (follower ripple at 2f on a 40 Hz band, release short) modulates gain | Power follower plus the 0.02 dB deadband. DY-gc reports the ripple (INFO). If audible, a 2nd-stage smoother at τ = max(attack, 1/f) is the fix. |
| Crossfade with mismatched offsets | Offset set before `configure`; DY-x. |
| Strip width at 800 px in French | width-pin pattern; UI-SPEC decides layout before execute. |
| Preset apply leaves stale dyn values when loading a v1 preset over an armed state | FP row: preset after armed state == preset from fresh instance. |

---

## Domain Detection

| Domain | Score | Keywords |
|---|---|---|
| DSP | 9 | detector, ballistics, gain computer, coefficients, κ, CPU, bit identity |
| GUI | 6 | strip, span, live curve, node ring, i18n, G9 (b) |
| Polish | 2 | preset, host text |

**Detected:** mixed. **Recommended execute agent:** general-purpose. Split waves: W1 params / state, W2 DSP + rows, W3 display model + page, W4 i18n + gates, W5 battery. dsp-agent / gui-agent each lack half the harness context.

---

## Version Impact

**MINOR: 0.11.0 → 0.12.0.** A new feature, backward compatible.
- Parameter IDs: unchanged (120 added, hint 2).
- Ranges: unchanged.
- Preset format: unchanged (new keys optional; absent = default).
- State: `stateVersion` 2; v1 loads; 0.11.0 keeps the unknown children.
- Public API: none.

---

## Open Questions for Taylor

1. **Gain-computer slope.** s = 1 (dB for dB: full range at |range| dB over, a hard-holding dynamic EQ) or s = 0.5 (2:1, full range at 2|range| over, gentler). **Recommend s = 1.**
2. **Dynamic factory preset "De-ess"** as #14 (bank hash and FC rows change; the 13 stay identical). **Recommend yes.**
3. **CPU budget.** G10j (24 × 96 dB/oct dynamic shelves, all moving) ≤ 35 % and G10k (24 dynamic bells) ≤ 10 %. **Recommend these lines** (same as G10b; G10i already reads 27.8 %).
4. **Listen** auditions the detector's key signal, not the band's dynamic gain (listen has never carried gain). **Recommend keeping listen as is.**

Settled here without a call: no lookahead; Gain Scale scales range; Auto Gain static only; threshold default −30 dB; Auto mapping `T = avg + (t + 30)` with τ 2 s and an −80 dBFS freeze; 6 dB knee; power follower; max-link.

---

## Next Phase

Plan: atomic tasks in the waves above, the row list of Q14 as acceptance, `--g10` last and alone, and no tag.

*Generated by improve-milestone research phase*
