---
phase: 31-dsp-technique-gap-docs
plan: 05
subsystem: research-corpus
tags: [research-doc, dsp, metering, ballistics, vu, true-peak, loudness, webview, frame-rate]
status: complete

requires:
  - phase: 31-dsp-technique-gap-docs
    provides: "31-01: PIN a938612e01d3, test-phase31-gap-docs.sh; 31-01b: DSP-07 Sources and Candidates, lead corrections 3, 4, 10, 11"
provides:
  - "research/metering-ballistics-true-peak.md (DSP-07): the processor / page split, three hand-off forms (last-writer store, max-hold take-and-reset with the hold-depth fix, decaying hold), three display forms (per-frame lerp, elapsed-frame easing, dB per second), the per-frame-factor to time-constant derivation, the JUCE ballistics-filter 2*pi trap against the VU 300 ms rise, gain-reduction meters, the vu-meter module contract; As Built for seven plugins plus the module with a VU 300 ms verdict each; true-peak, live EBU Mode readouts and a second-order VU needle as not built"
affects: [31-16, 33]

actuals:
  tokens: 8860
  tasks: 3
  commits: 1
plan_head_before: 1250e89af1b01e954ca11aff03ecfb6d84f0bdb7
plan_head_after: b3dd333d0f0eb1eb5cf20daaa6bcd2cbef32539c

tech-stack:
  added: []
  patterns:
    - "Publish meter peaks as a max-hold (compare-exchange raise, exchange take) and hold the last H reads when a host block outlasts a timer tick"
    - "Display ballistics on elapsed time: dB per second, or 1 - (1 - k)^(dt*60); never a bare per-frame factor"
    - "JUCE ballistics-filter time T is a time constant of T / 2pi; a 300 ms VU rise needs a power tau of 76.6 ms (filter time 481 ms) and a second-order response for the overshoot"

key-files:
  created:
    - research/metering-ballistics-true-peak.md
    - .planning/phases/31-dsp-technique-gap-docs/31-05-SUMMARY.md
  modified: []

key-decisions:
  - "DSP-07 plugins are the manifest's seven verified plugins (O-AnalogEQ, O-AnalogSaturation, O-Comp, O-Gain, O-Marimba, O-MultiBandCompressor, O-ParametricEQ), each re-read at PIN for where level and ballistics are computed; O-Gain is included per the manifest (it ships processor-side VU and LUFS)"
  - "Per manifest lead correction 11: LUFS is described as built (O-Gain momentary continuous, short-term and gated integrated inside Learn); Alternatives not built lists true-peak, live EBU Mode readouts (short-term / integrated / maxima / LRA / max true peak) and a second-order VU needle, never LUFS as such"
  - "O-Gain VU verdict: the 300 ms JUCE ballistics-filter setting is a 47.7 ms power time constant (99 % of a step in ~187 ms, no overshoot), so it does not match the VU 300 ms rise; recorded as shipped differently and as a design-record-vs-source disagreement"
  - "Status: shipped for O-ParametricEQ, O-AnalogSaturation and O-Gain loudness (max-hold or decayed feed, frame-rate independent display); shipped differently for O-AnalogEQ, O-Marimba, O-Comp, O-MultiBandCompressor (last-writer feed, and per-frame lerp or no ballistics) and the O-Gain VU; not built for the vu-meter module (no plugin links it)"
  - "Three external rows: ITU-R BS.1770 catalogue (and the BS.1770-5 PDF text), IEC 60268-17 catalogue page (detail [UNVERIFIED]), EBU Tech 3341 PDF; all fetched 2026-11-20"

requirements-completed: [DSP-07]

coverage:
  - id: D1
    description: "DSP-07 doc written, claim-checked, stamped, committed alone"
    requirement: "DSP-07"
    verification:
      - kind: integration
        ref: "bash .claude/scripts/tests/test-phase31-gap-docs.sh --doc research/metering-ballistics-true-peak.md"
        status: pass
      - kind: other
        ref: "validate-research-frontmatter.py exit 0; research-lint error 0 / warn 0 / info 0; independent scan 0 hits for all 8 tokens; 245 lines"
        status: pass
    human_judgment: false

duration: ~30min (start stamp taken after the source reads; doc committed 2026-11-21T03:31Z)
completed: 2026-11-20
---

# Phase 31 Plan 05: Metering ballistics and true-peak Summary

**DSP-07 doc: every suite meter measures a block sample peak; three hand-off forms (last-writer store that a 30 Hz timer reads one block in 25 of at 64 / 48 kHz, max-hold take-and-reset with H = min(16, ceil(1.3 B / fs x 60) + 1), processor decaying hold at 28.95 dB/s) and three display forms (per-frame lerp 0.5 / 0.08 = tau 24 / 200 ms at 60 Hz and half at 120 Hz; elapsed-frame easing 0.4 / 0.15 = 32.6 / 103 ms at any rate; dB per second with 1 s hold, gated at 60 vs 120 Hz). The one processor VU sets a JUCE ballistics filter to 300 ms, which is a 47.7 ms power time constant reaching 99 % in about 187 ms, so no plugin matches the VU 300 ms rise. True-peak (BS.1770 Annex 2), live EBU Mode readouts and a second-order VU needle are not built.**

## Performance

- Doc committed 2026-11-21T03:31Z; SUMMARY after
- Tasks: 3 of 3; one task commit (the doc, alone) plus this metadata commit
- Doc: 245 lines (target 150-400); lint findings 0; test `--doc` PASS with 54 NEGCTL lines passing

## Task Commits

1. **Task 1 (tracer): thin slice** - not committed (D-28); validator exit 0, lint only `never-verified`, `--doc --allow-unstamped --skip-length` PASS. Tracer gate re-run passed: expanding.
2. **Task 2: metering in full** - not committed (D-28); `--doc --allow-unstamped` PASS, 243 lines, `grep -ciE '300 ?ms'` 18
3. **Task 3: claim-check, stamp, strict gate, commit** - `b3dd333d` (`docs(31-05): metering-ballistics-true-peak - meter level and display ballistics as built`), single file per `git show --stat --no-renames`

## Verification

- `validate-research-frontmatter.py research/metering-ballistics-true-peak.md`: exit 0
- `research-lint.py`: `Documents linted: 1`, `Findings: 0 (error 0, warn 0, info 0)`
- `test-phase31-gap-docs.sh --doc research/metering-ballistics-true-peak.md`: exit 0, last line `PASS (1 skipped)` (A1u SKIP in `--doc` mode)
- `wc -l`: 245; `last_verified` line count 1; no backticked `plugins/.../ui/public/modules/` citation (count 0)
- Commit gate: last commit for the doc names only the doc, subject `docs(31-05): `

## Table A: claim ledger

| Item | Claimed (CONTEXT / RESEARCH / memory / plugin research) | As built | Source |
|---|---|---|---|
| Where ballistics live | CONTEXT D-09: O-Comp, O-MBC, O-AnalogEQ roll meter attack / release | processors send block peaks; O-AnalogEQ / O-Marimba per-frame JS lerp; O-Comp / O-MBC pages none; processor-side only in O-Gain (lead correction 4) | each processor's store and each page's animate loop at PIN |
| vu-meter adoption | CONTEXT D-09: used by O-ParametricEQ; module.yaml `used_by`: OuariconComp, OuariconAnalogEQ, OuariconMarimba | no plugin `CMakeLists.txt` links it; registry `used_by: []`; O-ParametricEQ dropped it in 0.9.0 | `git grep vu-meter` over `':(glob)plugins/*/CMakeLists.txt'`; `modules/registry.yaml` at PIN; O-ParametricEQ CHANGELOG 0.9.0 |
| LUFS | CONTEXT D-09: no plugin ships LUFS | O-Gain: momentary continuous (400 ms / 100 ms hop) on both columns since 1.6.0; short-term (30 hops) and integrated (-70 LUFS abs, -10 LU rel) inside Learn | `PluginProcessor.cpp` (grep `const double absoluteGateThreshold`) |
| True-peak | CONTEXT D-09: none ships | none; O-Gain sample peak (WR-03 relabelled in 1.2.0) | `PluginProcessor.h` (grep `NOT oversampled dBTP`) |
| O-Gain VU | ARCHITECTURE.md: "300ms rise to 99%, 1-1.5% overshoot per ANSI C16.5" via BallisticsFilter ~300 ms | BallisticsFilter attack = release = 300 ms, RMS mode; JUCE coefficient exp(-2pi*1000/(fs*T)) gives power tau 47.7 ms; 99 % amplitude in 187 ms analytic (183 ms simulated, 1 kHz sine at 48 kHz); no overshoot | `PluginProcessor.cpp` (grep `kVuBallisticsMs`); `~/JUCE/modules/juce_dsp/processors/juce_BallisticsFilter.cpp` (`expFactor`, `calculateLimitedCte`) |
| O-Gain peak decay | CHANGELOG 1.1.0 WR-01: "~300 ms decay coefficient" | amplitude tau 300 ms per sample raised to the block (28.95 dB/s), no hold time | `PluginProcessor.cpp` (grep `kPeakDecaySeconds`) |
| Per-frame lerp | manifest: 0.5 / 0.08, snap 2.0, frame-rate dependent | same in O-AnalogEQ and O-Marimba; angle is linear in dB over -60..+3 dB (63 dB / 180 deg), snap 2 deg = 0.7 dB; tau 24.0 / 199.9 ms at 60 Hz, 12.0 / 99.9 ms at 120 Hz | page code at PIN; python derivation |
| Elapsed-frame easing | manifest: 0.4 / 0.15 scaled by real frame time; "same constants as the vu-meter module JS" | 1 - (1 - k)^(dt*60), clamp 10 frames: tau 32.6 / 102.6 ms; the module's 0.4 / 0.15 are rates (1 - exp(-s dt 60)): tau 41.7 / 111 ms. Same numbers, different ballistics | both files at PIN |
| dB/s meter | manifest: dB per second from frame dt; peak hold | instant rise, 20 dB/s fall, hold 1 s then 20 dB/s, floor -60, face -60..+6, dt clamp 0.1 s; editor timer 60 Hz with PeakHold H | `index.html` (grep `function meterStep`), `editor/PeakHold.h` |
| MBC page | manifest: updateMeterFill raw fill, no ballistics | in / out raw linear fill of the L/R mean (CSS 30 ms ease-out); GR strips 0-24 dB and analyzer 0-12 dB; GR peak line hold 15 ticks, fall 0.8 dB per tick (manifest note incomplete) | `app.js` (grep `GR_PEAK_HOLD_TICKS`), `PluginEditor.cpp`, `styles.css` |
| MBC GR quantity | none | detector end-of-block smoothed GR, min of two when unlinked | `DSP/Compressor.h` (grep `const float meterGR = linkedDetector`) |
| O-Comp page | manifest: LED segments from the raw value | 14 segments over -60..0 dB every rAF frame; GR / envelope history 300 entries (10 s at 30 Hz), GR scaled to 30 dB | `index.html` (grep `HISTORY_SIZE = 300`) |
| Push rates | none | 30 Hz timer in O-Comp, O-MBC, O-AnalogEQ, O-AnalogSaturation, O-Marimba, O-Gain; 60 Hz in O-ParametricEQ | `git grep startTimerHz` at PIN |
| Hand-off form | memory none; O-AnalogSaturation CHANGELOG 1.7.0 "Meters dropped peaks" | last-writer: O-Comp, O-MBC, O-AnalogEQ, O-Marimba, module bridge; max-hold + exchange: O-ParametricEQ (exchange 0), O-AnalogSaturation (CAS + exchange -100); O-Gain stores decayed peak / VU | processors and editors at PIN |
| Derived numbers | none | 64 / 48000 = 1.33 ms; 48000 / (64 x 30) = 25 blocks per tick; t99 of a 300 ms tau = 1.38 s; 300 / 3.917 = 76.6 ms, x 2pi = 481 ms; module peak 0 to -20 dB in 8 frames; LED 60 / 14 = 4.29 dB; 20 log10 2 = 6.02 dB | python check (scratchpad) |
| BS.1770 true-peak | RESEARCH: oversampled detector | Annex 2: -12.04 dB, 4x to 192 kHz, order-48 four-phase FIR, abs, +12.04 dB, dBTP; 3 dB under-read at fs/4 | BS.1770-5 PDF text fetched 2026-11-20 |
| EBU Mode | none | M 0.4 s, S 3 s, >= 10 Hz; I gated per BS.1770, >= 1 Hz; maxima, LRA, max true peak; no further slowdown after the windows | Tech 3341 PDF fetched 2026-11-20 |

## Table B: CHANGELOG entries that change the technique

| Plugin | Version | Entry (grep token) | Changes the technique? | Effect on doc |
|---|---|---|---|---|
| O-Gain | 1.0.0 | `BS.1770 K-weighted LUFS "Learn"` | yes: Learn loudness | As Built history |
| O-Gain | 1.1.0 | `WR-01: peak-hold meters no longer freeze.` | yes: per-block decay | Algorithm (decaying hold), As Built |
| O-Gain | 1.2.0 | `WR-03: the "True Peak / dBTP" readout is now labeled "Sample Peak / dBFS".` | yes: label | Alternatives, As Built |
| O-Gain | 1.5.0 | `VU mode compared a 300 ms ballistic input against a per-block RMS output.` | yes: post-gain VU pair | As Built |
| O-Gain | 1.6.0 | `momentaryLufsIn` / `momentaryLufsOut` | yes: continuous momentary both columns | Key numbers, As Built |
| O-Gain | 1.9.0 | `VU_REFERENCE_DBFS` | yes: 0 VU = -18 dBFS constant | As Built |
| O-Gain | 1.10.1 | `Meters no longer freeze on comma-decimal systems.` | yes: hand-off formatting | Pitfalls, As Built |
| O-Comp | 1.11.3 | `Meters on comma-decimal systems.` | yes: hand-off formatting | Pitfalls, As Built |
| O-AnalogSaturation | 1.7.0 | `Meters dropped peaks.` / `VU needles read ~3 dB hot.` / `Double needle smoothing.` | yes: max-hold, registered needle, CSS transition removed | Algorithm, Pitfalls, As Built |
| O-ParametricEQ | 0.9.0 | `The shared `vu-meter` module is no longer used` / `Output meter: two bars from −60 to +6 dB` | yes: page meter and gate | As Built |
| O-ParametricEQ | 0.10.0 | `The output meter no longer dips for a frame at large host buffers` | yes: jitter margin 1.3 | Algorithm (H formula) |
| O-MultiBandCompressor | 1.13.0 | `Gain reduction now reads off the analyzer` | yes: 12 dB analyzer regions, readouts | Algorithm (GR), As Built |
| O-Marimba | 1.12.1 | `clamps to ±2 before the waveform FIFO / VU calc` | minor: meter input clamp | none (not stated) |

## Table C: claim-check record

| # | Check | Result |
|---|---|---|
| 1 | Lint findings | only `never-verified` before the stamp; 0 after; no suppression used |
| 2 | JUCE symbols under `~/JUCE/modules` (8.0.15) | `BallisticsFilter` (`juce_dsp/processors/juce_BallisticsFilter.h/.cpp`): `expFactor = -2 pi 1000 / fs`, `cte = exp(expFactor / timeMs)`, RMS mode squares input and returns sqrt; `juce::Decibels::gainToDecibels` (grep token only) |
| 3 | Repo paths, versions, counts, numbers | all 41 repo Sources paths resolve at PIN (A2); 9 Where-lives and 19 Key-numbers / excerpt grep tokens found by `git grep -F` at PIN; two excerpts byte-verbatim (`raisePeak` 5 lines, `meterStep` 9 lines); versions and tags from the manifest; derived figures recomputed by script; the frame-rate gate re-run on a scratch copy of the pinned page and script: PASS, control 60 Hz -16.0 vs 120 Hz -26.0 dB |
| 4 | Plugin statements against CHANGELOG / source at PIN | each As Built row and history sentence checked against table B and the code; push rates from `startTimerHz`; MBC CSS transition selector `.meter-fill` confirmed |
| 5 | External citations | ITU-R BS.1770 catalogue (HTTP 200, BS.1770-5 11/2023 in force) and the BS.1770-5 PDF (Annex 2 text); IEC webstore publication 1216 (title "Sound system equipment. Part 17: Standard volume indicators", 1990; abstract only, so VU detail is [UNVERIFIED]); EBU Tech 3341 PDF (HTTP 200; tech.ebu.ch HTML pages returned 403). Paraphrased, no text copied |
| Stamp | `last_verified` / `juce_version` inserted after `created:` with a python line insert, then `verify-freshness.py research/metering-ballistics-true-peak.md` | values today and `8.0.15` (`.github/juce-version.txt`); script reported `0 updated, 1 skipped` (already current) |

## Table D: lint dispositions and the independent scan

| Token | `grep -n -E` hits in the doc | Lint findings / suppressions | Disposition |
|---|---|---|---|
| `getLatencySamples` | 0 | 0 | agree |
| `setLatencySamples *\(` | 0 | 0 | agree |
| `getLatencyInSamples` | 0 | 0 | agree |
| `DryWetMixer` | 0 | 0 | agree |
| `IIR::Filter` | 0 | 0 | agree (O-Gain's K-weight stage members not named or excerpted) |
| `Coefficients[^:]{0,20}::make` | 0 | 0 | agree (O-Gain's coefficient construction not excerpted) |
| `Synthesiser` | 0 | 0 | agree |
| `processSamplesUp\|Oversampling` | 0 | 0 | agree: the true-peak alternative writes "oversampling" in lower case and cites the hub anchors `rt-latency-int-cast` / `rt-oversampler-no-chunk`; no JUCE oversampler row was added |

## Table E: sibling Phase 31 links wanted

| From section · phrase | Target file | Link text | Reason |
|---|---|---|---|
| Problem · "the detector itself is covered by the suite's sidechain doc" | `research/sidechain-routing-and-detector-filtering.md` | sidechain-routing-and-detector-filtering | the gain-reduction meter shows that detector |

## Table F: See-also requests and contradictions in existing docs

| From doc · section | Link text or contradiction | Reason |
|---|---|---|
| `research/gain-staging-metering-loudness-textbook-research.md` · 2. Metering | See also [metering-ballistics-true-peak](metering-ballistics-true-peak.md) | built meters, ballistics numbers, true-peak alternative |
| `research/dynamics-processing-compression-limiting.md` · 14.2 Gain Reduction Metering | the example stores the block's GR with a plain atomic store; read by a 30 Hz editor timer that drops most blocks — a max-hold taken with exchange is the safer pattern | Phase 33 may add a sentence and a See also |
| `research/gain-staging-metering-loudness-textbook-research.md` · 2.1 VU Meters | nuance: "VU meters measure RMS (average) level" — a VU is a rectified-average responding indicator with a 300 ms rise; a JUCE ballistics-filter setting of 300 ms does not reproduce it | Phase 33 |

## Table G: open defects, design-record drift and memory-vs-source disagreements (not fixed here)

| Plugin / file | Item | Kind |
|---|---|---|
| O-Gain `PluginProcessor.cpp` | K-weighting coefficients only for 44.1 / 48 / 88.2 / 96 kHz; every other rate falls to the 48 kHz set (wrong loudness at 32, 176.4, 192 kHz) | defect for `/improve` |
| O-Gain `.planning/research/ARCHITECTURE.md` vs `PluginProcessor.cpp` | design asks for 300 ms rise to 99 % with 1-1.5 % overshoot; the 300 ms BallisticsFilter setting gives ~187 ms and no overshoot; code comment "ANSI standard 300 ms integration" | design-record drift / candidate for `/improve` |
| O-Gain page | 60 ms CSS height transition on a 30 Hz push stacks a second smoothing stage on the VU / LUFS bars (EBU Mode forbids further slowdown after the windows) | candidate for `/improve` |
| O-Gain `tests/lufs-harness` | 48 kHz momentary only; no gating, integrated, short-term or other-rate coverage; no VU timing gate | gate gap |
| O-AnalogEQ, O-Marimba pages | per-frame lerp 0.5 / 0.08 is frame-rate dependent (half the time constants at 120 Hz); last-writer feed drops peaks between 30 Hz reads | defect for `/improve` (port the max-hold feed and elapsed-frame easing O-AnalogSaturation shipped in 1.7.0) |
| O-Comp `PluginProcessor.cpp` | last-writer block peak and GR read at 30 Hz | defect for `/improve` |
| O-MultiBandCompressor `PluginEditor.cpp` / `app.js` | last-writer feed; in / out meter is the mean of L/R peaks (6.02 dB low for one-sided content) on a linear-amplitude fill | defect for `/improve` |
| O-AnalogSaturation page | VU-style face reads block peak dBFS with 0 at full scale, no program-level reference | UI calibration candidate (memory `pattern_vu_meter_needs_program_level_reference`) |
| `modules/metering/vu-meter` | linked by no plugin; `module.yaml` `used_by` stale (three pre-rename names) while the registry says `[]`; bridge `generateMeterScript` still uses `String::formatted("%f")` (the locale bug two plugins fixed); JS peak line decays per frame toward the floor and can fall below the level; `lastFrameTime` is stale after an idle stop | stale `used_by` (Phase 33 / registry) and module defects for `/improve` |
| No meter in the suite | no timing gate except O-ParametricEQ's | gate gap |
| Manifest Candidates note for O-MultiBandCompressor | "ballistics: none" — the GR peak line has hold and fall | manifest note correction (table J) |
| Memory `pattern_meter_reference_mark_must_contrast_with_bar_fill`, `pattern_vu_meter_needs_program_level_reference`, `pattern_oversampler_overruns_on_oversized_host_block`, `critical_juce_oversampling_4x_fir_latency_is_fractional`, `pattern_source_grep_gate_hits_configure_copied_module_js` | agree with source at PIN where they apply | none |

## Table H: sources used beyond the manifest

| Path | Why |
|---|---|
| `plugins/O-Comp/Source/PluginEditor.cpp`, `plugins/O-MultiBandCompressor/Source/PluginEditor.cpp`, `plugins/O-AnalogEQ/Source/PluginEditor.cpp`, `plugins/O-AnalogSaturation/Source/PluginEditor.cpp`, `plugins/O-Marimba/Source/PluginEditor.cpp` | timer rates and the editor side of each hand-off |
| `plugins/O-MultiBandCompressor/Source/DSP/Compressor.h`, `plugins/O-MultiBandCompressor/Source/ui/public/css/styles.css`, `plugins/O-MultiBandCompressor/CHANGELOG.md` | GR quantity, CSS transitions, GR analyzer history |
| `plugins/O-ParametricEQ/Source/PluginProcessor.cpp`, `plugins/O-ParametricEQ/Source/editor/PeakHold.h`, `plugins/O-ParametricEQ/tests/render-harness/main.cpp` | max-hold exchange, hold depth H, M1 / M1j gate rows |
| `plugins/O-AnalogSaturation/Source/PluginProcessor.h`, `plugins/O-AnalogSaturation/CHANGELOG.md` | `raisePeak` excerpt; 1.7.0 history |
| `plugins/O-Gain/Source/ui/public/js/app.js`, `plugins/O-Gain/Source/ui/public/index.html` | page range, -18 dBFS reference, CSS transition |
| `plugins/O-Comp/CHANGELOG.md` | locale fix |
| `modules/registry.yaml` (at PIN) | `used_by: []` for vu-meter (cited in table G only) |
| `~/JUCE/modules/juce_dsp/processors/juce_BallisticsFilter.h/.cpp` | time-to-coefficient formula (JUCE rows) |
| `https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1770-5-202311-I!!PDF-E.pdf`, `https://tech.ebu.ch/docs/r/r128.pdf` (fetched 2026-11-20) | Annex 2 text behind the BS.1770 row; R 128 true-peak cap (no Sources row: external bound 3) |

## Table I: edge-probe rows and flagged assumptions

| Row | Disposition |
|---|---|
| EDGE DSP-07 / unclassified | unresolved, flagged: no edge predicate authored; meter range ends (-60 / +3 / +6 dB faces, -60 / -100 dB floors), the dt clamps (0.1 s page, 0.25 s editor, 10-frame easing clamp) and hold timing (1 s, 500 ms, H ticks) are stated as content. The verifier treats it as an open assumption, not a pass |
| RESEARCH assumption A4 (O-AnalogSaturation, O-Marimba, O-AnalogEQ carry inlined vu-meter display copies) | closed, refuted in part: none of the three tracked pages imports or copies the module's classes; O-AnalogEQ and O-Marimba share their own 0.5 / 0.08 lerp; O-AnalogSaturation shares only the 0.4 / 0.15 numbers, in a different formula |

## Table J: candidates

| Plugin | Manifest verdict | Final verdict | Evidence (path (grep token)) | Note |
|---|---|---|---|---|
| O-Comp | verified | verified | `plugins/O-Comp/Source/PluginProcessor.cpp` (grep `outputLevelDB.store(juce::Decibels::gainToDecibels(peakOutputLevel, -60.0f));`) | level: processor block peak, last-writer; ballistics: none (page LED from raw value) |
| O-MultiBandCompressor | verified | verified | `plugins/O-MultiBandCompressor/Source/PluginProcessor.cpp` (grep `outputLevelL.store(outputMaxL, std::memory_order_relaxed);`) | level: processor per-channel block peak, last-writer; editor L/R mean; ballistics: none on in / out, GR peak line hold + fall in `app.js` (manifest note corrected) |
| O-AnalogEQ | verified | verified | `plugins/O-AnalogEQ/Source/ui/public/index.html` (grep `const VU_ATTACK_SPEED = 0.5;`) | level: processor block peak, last-writer; ballistics: page per-frame lerp |
| O-ParametricEQ | verified | verified | `plugins/O-ParametricEQ/Source/ui/public/index.html` (grep `function meterStep(state, target, dt)`) | level: processor max-hold, exchange; editor PeakHold; ballistics: page dB/s |
| O-AnalogSaturation | verified | verified | `plugins/O-AnalogSaturation/Source/ui/public/index.html` (grep `const ATTACK_SPEED = 0.4, DECAY_SPEED = 0.15;`) | level: processor max-hold (CAS), exchange; ballistics: page elapsed-frame easing |
| O-Marimba | verified | verified | `plugins/O-Marimba/Source/ui/public/js/app.js` (grep `const VU_ATTACK_SPEED = 0.5;   // Fast attack`) | level: processor block peak, last-writer; ballistics: page per-frame lerp |
| O-Gain | verified | verified | `plugins/O-Gain/Source/PluginProcessor.cpp` (grep `vuBallisticsL.setAttackTime(kVuBallisticsMs);   // ANSI VU attack`) | level and ballistics in the processor: decayed peak, BallisticsFilter VU, K-weighted loudness |
| `modules/metering/vu-meter` | verified | verified (module row, not built) | `modules/metering/vu-meter/js/vu-meter.js` (grep `attackSpeed: 0.4,      // Fast attack`) | no plugin `CMakeLists.txt` links it at PIN |
| O-simpleReverb | dropped | dropped | none | BS.1770 named in a calibration comment; no meter |

## Deviations from Plan

**1. [Rule 2 - Accuracy] LUFS treated as built, per the manifest over the plan text**
- **Found during:** Task 1 (table J)
- **Issue:** the plan's must-have says BS.1770 loudness goes in Alternatives not built; manifest lead correction 11 (and the orchestrator) show O-Gain ships K-weighted momentary and gated integrated loudness.
- **Fix:** loudness is described as built in Algorithm, Key numbers and As Built; Alternatives lists true-peak, live EBU Mode readouts and a second-order VU needle, and nowhere says LUFS is not built.
- **Commit:** b3dd333d

**2. [Rule 2 - Accuracy] Defects and a manifest-note gap recorded, not fixed**
- **Found during:** Tasks 1-2
- **Issue:** O-Gain's sample-rate coefficient fallback, the 2 pi meaning of the BallisticsFilter time against its design record, the MBC GR peak line (manifest said no ballistics), and the module's per-frame peak decay and locale-formatted script were not in the plan's leads.
- **Fix:** As Built Open items and table G; nothing under `plugins/` or `modules/` changed.
- **Commit:** b3dd333d

**3. Frame-rate gate re-run.** The protocol describes gates without re-running them; the node gate was additionally run once against a scratch copy of the pinned page (read-only on the tree) to confirm the recorded PASS and the control numbers quoted in the doc.

**Total deviations:** 2 auto-fixed (Rule 2) plus one recorded judgement. **Impact:** content only; no file outside the doc and this SUMMARY (plus STATE / ROADMAP / REQUIREMENTS bookkeeping).

## Threat Flags

None: the doc adds no endpoint, auth path or schema. T-31-15: table J records where level and ballistics are computed per candidate; every derived time constant carries its frame rate in Conditions and Kind `derived`; compressor detector constants appear only as gain-reduction meter motion. T-31-16: standard text paraphrased; IEC detail tagged [UNVERIFIED]. T-31-17: the commit named one path, branch and index re-checked first, verified with `--no-renames`.

## Self-Check: PASSED

- FOUND: research/metering-ballistics-true-peak.md
- FOUND: b3dd333d (ancestor of HEAD)
- FOUND: .planning/phases/31-dsp-technique-gap-docs/31-05-SUMMARY.md
