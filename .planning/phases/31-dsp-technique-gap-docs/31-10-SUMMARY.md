---
phase: 31-dsp-technique-gap-docs
plan: 10
subsystem: research-corpus
tags: [research-doc, dsp, additive-synthesis, partial-bank, single-cycle-table, band-limiting, nyquist, smoothing, normalisation, inverse-fft]
status: complete

requires:
  - phase: 31-dsp-technique-gap-docs
    provides: "31-01: PIN a938612e01d3, test-phase31-gap-docs.sh; 31-01b: DSP-04 Sources and Candidates (O-simpleAdditive and O-Bells verified; modal banks dropped)"
provides:
  - "research/additive-synthesis-partial-bank.md (DSP-04): two time-domain partial-sum designs as built — a 16-harmonic drawbar voice summed per note into a 2048-point table (K = floor(fs/2f0) cap with a taper that silences partial 16 and halves 15 on every note), a 20 ms linear ramp on the summed scan with a 1e-4 / 5 ms rebuild gate and no table crossfade, L1 normalisation; and an 8-to-96-oscillator bell bank with a 0.45 fs note-on guard on body models only; derived table error, LFO tracking, swap step, level and unison onset numbers, per-voice cost from scratch ports, and the inverse-FFT path stated as not built with two cited SASP sections"
affects: [31-15, 31-16, 33, improve]

actuals:
  tokens: 7642
  tasks: 3
  commits: 2
plan_head_before: 527d84253a6476384dc7dbc7b7a8ae4985917920
plan_head_after: a26660caaf92b1e9d0582f9ea9ea37c2c7016f4d

tech-stack:
  added: []
  patterns:
    - "A raised-cosine boundary taper keyed to the last two indices of a count that is also capped by the partial count silences in-band partials on every low note; key the taper to Nyquist, not to the index"
    - "A table rebuilt behind a smoothed control still swaps waveforms in one sample; the smoother bounds the step size, only a crossfade removes the step"
    - "A per-sample sine bank and a per-note table trade at a rebuild rate: about 30 rebuilds per second for 15 partials on one M4 Max core; above it the table is the dearer form"

key-files:
  created:
    - research/additive-synthesis-partial-bank.md
    - .planning/phases/31-dsp-technique-gap-docs/31-10-SUMMARY.md
  modified: []

key-decisions:
  - "DSP-04 plugins = table J verified set [O-Bells, O-simpleAdditive]; O-Bells kept per manifest lead correction 15 (summed std::sin partial bank), modal resonator banks dropped"
  - "The plan's premise 'a 16-partial oscillator bank with a post-sum scan smoother' corrected from the pinned code: the drawbar voice is a per-note single-cycle table, and 'post-sum' means after the three scan sources are summed, before the morph; the per-sample sine bank is O-Bells"
  - "The 'oscillator bank vs inverse FFT' subsection covers both shipped time-domain forms; IFFT stated as not built, cited to Smith SASP 'Inverse FFT Synthesis' and 'Wavetable Synthesis' (fetched 2026-11-20)"
  - "O-simpleAdditive gets two As Built rows (table voice: shipped; band-limit taper: shipped differently), O-Bells two (body models: shipped; default family, gain, steal: shipped differently); O-simpleAdditive row first so the Shipped-version NEGCTL mutates 1.4.3, which its tag (v1.4.1) does not repeat"

requirements-completed: [DSP-04]

coverage:
  - id: D1
    description: "DSP-04 doc written, claim-checked, stamped, committed alone"
    requirement: "DSP-04"
    verification:
      - kind: integration
        ref: "bash .claude/scripts/tests/test-phase31-gap-docs.sh --doc research/additive-synthesis-partial-bank.md"
        status: pass
      - kind: other
        ref: "validate-research-frontmatter.py exit 0; research-lint error 0 / warn 0 / info 0; independent scan 1 hit (JUCE Sources path), explained; 209 lines; commit a26660ca names only the doc"
        status: pass
    human_judgment: false

duration: ~60min
completed: 2026-11-20
---

# Phase 31 Plan 10: Additive synthesis partial bank Summary

**DSP-04 doc: the suite sums partials in the time domain two ways. The drawbar voice writes 16 harmonic amplitudes, morphed and tilted, into a 2048-point table per note behind K = floor(fs/2f0); its taper sits on harmonics K − 1 and K, so partial 16 never sounds and partial 15 plays at half level even on low notes. A 20 ms linear ramp sits on the summed scan, rebuilds are gated at 1e-4 of movement and at most every 5 ms, tables swap with no crossfade (up to 0.41 of full scale per 0.25 of scan), and L1 normalisation puts a 1/k frame 8.4 dB under a sine. The bell voice runs 8 to 96 std::sin oscillators per note with a 0.45 fs note-on guard on body models only. The default family is unguarded, and its in-phase unison onset sits up to 6 dB over the 1/√U gain. Inverse-FFT synthesis is explained and stated as not built.**

## Performance

- Doc committed 2026-11-21T04:5xZ (a26660ca); SUMMARY after
- Tasks: 3 of 3; one doc commit (the doc alone) plus the metadata commit
- Doc: 209 lines (target 150-400); lint findings 0; test `--doc` PASS with 54 NEGCTL lines passing
- `commits: 2` is measured over `527d8425..HEAD`. One of the two is a concurrent session's `12facd5f` (O-simpleDrumMachine) that landed between the ledger and this plan's commit. This plan made one commit before the metadata commit.

## Task Commits

1. **Task 1 (tracer): thin slice.** Not committed (D-28). Written together with Task 2 in one pass. Validator exit 0, lint showed only `never-verified`, and `--doc --allow-unstamped` was PASS (A1-A7, POSCTL, 54 NEGCTL). Tracer verified end-to-end before the doc was stamped.
2. **Task 2: additive in full.** Not committed (D-28). `--doc --allow-unstamped` exit 0, `grep -ci nyquist` 18, 207 lines before the stamp.
3. **Task 3: claim-check, stamp, strict gate, commit.** `a26660ca` (`docs(31-10): additive-synthesis-partial-bank - band-limited smoothed partial bank as built`). Exactly one file per `git show --name-only --no-renames`.

## Verification

- `validate-research-frontmatter.py research/additive-synthesis-partial-bank.md`: exit 0
- `research-lint.py`: `Documents linted: 1`, `Findings: 0 (error 0, warn 0, info 0)`
- `test-phase31-gap-docs.sh --doc research/additive-synthesis-partial-bank.md`: exit 0, last line `PASS (1 skipped)` (A1u SKIP in `--doc` mode); A5 2 external rows; A6 no required tokens for DSP-04
- `wc -l`: 209; `last_verified` line count 1; `grep -ci nyquist` 18
- Commit gate: the last commit for the doc names only the doc, subject `docs(31-10): `

## Table A: claim ledger

| Item | Claimed (CONTEXT / RESEARCH / memory / plugin research / plan) | As built | Source |
|---|---|---|---|
| Render form | plan objective: "a 16-partial oscillator bank with a post-sum scan smoother"; manifest: "oscillator bank (not IFFT)" | per-note single-cycle table (2048 float), additive fill at control rate, linear-interpolated read per sample; the per-sample sine bank is the bell voice | `AdditiveVoice.h` (grep `static constexpr int kTableSize   = 2048;`) |
| "Post-sum" smoother | ARCHITECTURE §Smoothing: "`SmoothedValue` (~20 ms linear) on `scanPosition` (post-sum)" | linear 20 ms on the scan after manual + LFO + mod-env are summed and clamped, before the morph; retargeted once per render call, read at call end | `AdditiveVoice.h` (grep `scanSmoothed.reset (sr, 0.02);`) |
| Per-partial smoothing | ARCHITECTURE §Smoothing: "and the per-partial active amplitudes if needed" | not built: drawbars, frame B, tilt unsmoothed; a move lands as one table swap | `AdditiveVoice.h` setParams dirty-check |
| Refill cadence | ARCHITECTURE: "once per processBlock / ~every N samples"; risk 1 fallback "every 32 samples" | rebuild when scan moved > 1e-4 (or frame / tilt dirty), no sooner than lround(fs × 0.005f) = 220 (44.1 kHz) / 240 (48 kHz) samples; no crossfade | `AdditiveVoice.h` (grep `static constexpr float kRefillIntervalSeconds = 0.005f;`) |
| Taper | ARCHITECTURE / CHANGELOG 1.0.0: "raised-cosine taper on the top 2 surviving harmonics" to avoid clicks "as pitch bends" | taper on k = K − 1 (0.5) and K (0); K also capped at 16, so partial 16 silent and 15 halved on every note up to E6 (44.1 kHz); no pitch bend, so no crossing to click | `AdditiveVoice.h` (grep `const int taperStart = Kmax - 2;`); scratchpad `add.py` |
| C7 band-limit | ARCHITECTURE: "At C7 (~2093 Hz, fs=44.1k) Kmax ≈ 10, so partials 11–16 are dropped" | K = 10, partials 10-16 silent, 9 at 0.5: nine sound | scratchpad `add.py` |
| Aliasing "exact" | 4-polish VERIFICATION: "Anti-aliasing is exact across the keyboard" | no partial above Nyquist is written; residual error of lookup + linear read derived −81 dB RMS re signal, worst line −76 dB re a partial (16 equal drawbars, 220 Hz-1 kHz) | scratchpad `alias.py` |
| Cost | ARCHITECTURE decision 1: table "faster" than per-sample sum; "CPU is trivial" | true while static; moving voice ~0.8 % of a core at 48 kHz (rebuild 39-47 µs × 187/s) vs ~0.14 % for a plain 15-partial bank: break-even ~30 rebuilds/s | scratchpad `bench/b.cpp` (scratch port, M4 Max, -O3) |
| CHANGELOG profile | CHANGELOG 1.0.2: 16-voice moving 36.7 % → 9.0 % at 64 blocks, 4.7 % at 512, static 0.2-0.3 % | used as `measured as built` (cap code unchanged since) | `CHANGELOG.md` (grep `MOVING-regime CPU climbed from 4.7 % of a core`) |
| Normalisation | ARCHITECTURE risk 5: divide by max(1, ΣA_k) | as claimed (after band-limit); derived levels re sine: 1/k −8.4 dB, odd 1/k −5.2, odd 1/m −6.7, 16 equal −11.7; sine→saw fundamental 1 → 0.30 | `AdditiveVoice.h` (grep `const float norm = 1.0f / juce::jmax (1.0f, sumA);`); `add.py` |
| Output default | 1-foundation VERIFICATION: "output=0 dB" | −6 dB default at PIN; harness sets 0 dB | `PluginProcessor.cpp` createParameterLayout; harness `resetDefaults` |
| Voice gain sum | ARCHITECTURE risk 5: "16 maxed drawbars cannot clip" (per voice) | per voice bounded to ±1; across voices none: harness 16-note chord peak 3.0038 at 0 dB trim | CHANGELOG 1.1.0 Testing / harness `motion-finite` |
| Tilt depth | voice comment: 16th at ≈ −46 dB at full decay | exp(−0.35 × 15) = −45.6 dB at decay 1 with no velocity term | `AdditiveVoice.h` (grep `static constexpr float kDecayRateMax   = 0.35f;`) |
| Bell partials | CONTEXT/RESEARCH lead: O-Bells modal bank (manifest lead correction 15 changed) | summed `std::sin` partials, 8 per layer, 3 layers × up to 4 unison = 96 | `BellVoice.cpp` (grep `float partialSample = std::sin(partial.phase * juce::MathConstants<float>::twoPi);`) |
| Bell Nyquist guard | CHANGELOG 4.7.0: models drop > 0.45 fs at note-on; Classic unguarded, "aliases above ~C6 at 48 kHz" (Oct layer, gamelan) | as claimed; derived first aliasing note at 48 kHz with gamelan 9.5 × 2 = E6 (1318.5 Hz > 1263 Hz) | `BellVoice.h` (grep `static constexpr float MODEL_NYQUIST_GUARD = 0.45f;`) |
| Bell pitch envelope | code comment: "Pitch drop amount (up to 50 cents initial deviation)" | parameter 0-1 × 0.5 → at most 0.5 cent | `BellVoice.cpp` (grep `float maxPitchDrop = currentPitchEnvelope * 0.5f;  // 50 cents max`); `PluginProcessor.cpp` `"pitchEnvelope"` range 0-1 |
| Bell steal | `stopNote` comment: "Even 'immediate' stop gets a short fade to prevent clicks (50ms)" | the stock class calls `stopNote (0.0f, false)` then `startNote` in the same call; startNote resets `releaseEnvelope = 1.0f`, `tailOff = false`, phases 0: the fade never renders | `BellVoice.cpp` (grep `float quickReleaseTime = 0.05f;`); `~/JUCE/.../juce_Synthesiser.cpp` (grep `voice->stopNote (0.0f, false);`) |
| Bell normalisation | code comments: v3.2.0 partialNorm 0.4 → 0.2; CHANGELOG 1.1.1: 0.4 × 1/√U × layer | 0.2 × 1/√U × 1/(1 + sub + oct); no CHANGELOG entry for the 0.2 change | `BellVoice.cpp` (grep `float partialNorm = 0.2f;`) |
| Unison onset | none | in-phase start: +3.0 / +4.8 / +6.0 dB over the 1/√U law for U = 2 / 3 / 4; −3 dB after 90-165 ms at 10 cents, 12-33 ms at 50 cents | scratchpad unison script (C4, A4) |

## Table B: CHANGELOG entries that change the technique

| Plugin | Version | Entry (grep token) | Changes the technique? | Effect on doc |
|---|---|---|---|---|
| O-simpleAdditive | 1.0.0 | `Each note is summed into a band-limited single-cycle wavetable (2048-pt)` | yes: introduces the table voice, K cap, taper, morph, 20 ms smoother, L1 norm | Algorithm, As Built history |
| O-simpleAdditive | 1.0.1 | `Live drawbar glow now band-limited.` | display only (audio unchanged) | As Built history |
| O-simpleAdditive | 1.0.2 | `Refill-cadence cap (PERF).` | yes: 5 ms rebuild cap; profile numbers | Smoothing, Key numbers, How it was verified |
| O-simpleAdditive | 1.0.3 | `WR-01 — sine LUT no longer constructed on the audio thread.` / `WR-02 — Spectral Decay / Vel→Decay knobs no longer go dead after 2 s.` | yes: lookup built at prepare; tilt-rate re-dirty | Pitfalls (lookup), As Built history |
| O-simpleAdditive | 1.0.4 | `IN-03 — Nyquist edge: a fundamental at/above Nyquist now renders silence` | yes: K may be 0 | Nyquist rule |
| O-simpleAdditive | 1.0.7 | `Clicks on note-off, at any settings` | envelope push, not the partial sum; adds the `noteoff-click` gate | How it was verified |
| O-simpleAdditive | 1.1.0-1.4.3 | UI, i18n, value entry | no (harness numbers unchanged) | none |
| O-Bells | 1.0.0 | `Initial release of O-Bells physical modeling bell synthesizer` | yes: 8-partial sine bank (first `BellVoice.h` has `NUM_PARTIALS = 8`, `std::sin(partial.phase`) | As Built history |
| O-Bells | 1.1.1 | `Normalize signal for partial count (0.4x), unison voices (sqrt), and octave layer blend` | yes: fixed normaliser (now 0.2 in code, no entry) | Normalisation |
| O-Bells | 4.6.0 | `RC-2 — Sub / upper-octave layers never decayed while Bloom > 0.` / Unison detune symmetric | yes: layer swell/decay, unison spread | Partial frequencies / amplitudes, As Built history |
| O-Bells | 4.7.0 | `Models drop any partial above 0.45 × sample rate at note-on` / `Classic still has no Nyquist guard` | yes: body models + guard; default family unguarded | Nyquist rule, As Built rows |
| O-Bells | 4.8.0 | `Aliasing exposure (Classic has no Nyquist guard` | presets avoid the exposure; code unchanged | As Built open item |

## Table C: claim-check record

| # | Check | Result |
|---|---|---|
| 1 | Lint findings | only `never-verified` before the stamp; 0 after; no suppression used |
| 2 | JUCE symbols under `~/JUCE/modules` (8.0.15) | `LookupTableTransform::processSample` clamps with `jlimit (minInputValue, maxInputValue, value)` (`juce_LookupTable.h`); `SmoothedValue::reset (sampleRate, ramp)` = `reset ((int) std::floor (rampLengthInSeconds * sampleRate))`, `setTargetValue` returns early on an approximately equal target (`juce_SmoothedValue.h`); `ADSR::reset` zeroes `envelopeVal`, `noteOn` enters attack without resetting it (`juce_ADSR.h`); `Synthesiser::startVoice` calls `voice->stopNote (0.0f, false)` then `startNote` (`juce_Synthesiser.cpp`); `shouldStealNotes = true` default (`juce_Synthesiser.h`) |
| 3 | Repo paths, versions, counts, numbers | 20 repo Sources paths resolve at PIN (A2); all As Built / Key numbers grep tokens found once by `git grep -F` at PIN; both excerpts byte-verbatim (python substring check against the pinned files); versions and tags from the manifest (1.4.3 / O-simpleAdditive-v1.4.1, 4.9.4 / O-Bells-v4.8.0); derived figures recomputed by scratchpad `calc/add.py`, `calc/alias.py`, `calc/smooth.py`, the unison script and `bench/b.cpp` (three runs: rebuild 38.9-39.3 µs warm, 47.0 cold; read 1.68-1.76 ns; bell partial 6.63-6.87 / 1.91-1.93 ns) |
| 4 | Plugin statements vs CHANGELOG / source at PIN | each As Built row and history sentence checked against table B and the pinned code; harness clauses and thresholds read from `tests/render-harness/main.cpp` at PIN (`mx < 4.0`, `maxJump < 0.15`, `tailRms > 0.2 * preRms`, `resetDefaults` sets `outputLevel` 0 dB); bell harness non-finite check, `--alloc-check` and identity hashes from `main.cpp` / `probes.py` and the 4.7.0 Testing entry; the 3.0 output-trim sentence corrected before commit (harness trim is 0 dB, not the −6 dB default) |
| 5 | External citations | Smith SASP `Inverse_FFT_Synthesis.html` (HTTP 200, 12.7 kB) and `Wavetable_Synthesis.html` (HTTP 200, 12.6 kB), fetched with curl 2026-11-20, read: an oscillator bank grows costly with many partials and an inverse FFT then becomes more efficient, can add filtered noise, but has frequencies fixed per frame (staircased glissando) and frame crossfades; one stored period serves harmonics that vary together, read by interpolation under one envelope. Paraphrased, no text copied. `FFT_1_Method.html` returned 404 and is not cited |
| Stamp | `last_verified` / `juce_version` inserted after `created:` with a python line insert, then `verify-freshness.py research/additive-synthesis-partial-bank.md` | values `2026-11-20` (`date +%F`) and `8.0.15` (`.github/juce-version.txt`); script `0 updated, 1 skipped` (already current) |

## Table D: lint dispositions and the independent scan

| Token | `grep -n -E` hits in the doc | Lint findings / suppressions | Disposition |
|---|---|---|---|
| `getLatencySamples` | 0 | 0 | agree |
| `setLatencySamples *\(` | 0 | 0 | agree |
| `getLatencyInSamples` | 0 | 0 | agree |
| `DryWetMixer` | 0 | 0 | agree |
| `IIR::Filter` | 0 | 0 | agree |
| `Coefficients[^:]{0,20}::make` | 0 | 0 | agree |
| `Synthesiser` | 1: the Sources row `modules/juce_audio_basics/synthesisers/juce_Synthesiser.cpp` | 0 | explained: a JUCE source file path (PD-2 JUCE row), not a use of the class; it matches none of the rule's three patterns (`juce::Synthesiser\b`, a declaration, a backticked bare name); prose says "the stock JUCE synthesiser class" |
| `processSamplesUp\|Oversampling` | 0 | 0 | agree |

## Table E: sibling Phase 31 links wanted

| From section · phrase | Target file | Link text | Reason |
|---|---|---|---|
| Problem · "The band-limited residual oscillators that feed a subtractive voice are covered by the suite's virtual-analog oscillator doc" | `research/virtual-analog-oscillators-polyblep.md` | virtual-analog-oscillators-polyblep | the other band-limiting strategy for synth oscillators |
| Problem · "voice stealing in general by the suite's voice-allocation doc" | `research/voice-allocation-rt-safe-stealing.md` | voice-allocation-rt-safe-stealing | the steal cut described in "Phase at note-on and voice steal" |

## Table F: See-also requests, contradictions and test-gap requests (owner Phase 33)

| From doc · section | Link text or contradiction | Reason |
|---|---|---|
| `research/wavetable-synthesis-comprehensive.md` · its band-limited table / mipmap section | See also [additive-synthesis-partial-bank](additive-synthesis-partial-bank.md) | the per-note additive fill as an alternative to mipmaps for a ≤16-harmonic table |
| `research/modal-synthesis-bells-academic-research.md` · any section on sine-partial (additive) bell rendering | See also [additive-synthesis-partial-bank](additive-synthesis-partial-bank.md) | the suite's bell voice is a summed sine bank with a 0.45 fs guard, not a resonator bank |
| `research/idiophone-partial-models.md` · the model tables | See also [additive-synthesis-partial-bank](additive-synthesis-partial-bank.md) | where the tables are rendered and how the Nyquist guard treats ratios up to 19.6 |
| `plugins/O-simpleAdditive/.planning/research/ARCHITECTURE.md` (not a research doc; Phase 33 may note it) | "taper the top ~2 surviving harmonics ... as pitch bends"; "per-partial active amplitudes if needed" smoothed | design-record drift: taper is index-keyed (kills partial 16 at every pitch), no pitch bend exists, no per-partial smoothing built |
| `.claude/scripts/tests/test-phase31-gap-docs.sh` · NEGCTL `A2 a Shipped version changed to 0.0.1` | blind spot from 31-08 still open; avoided here (first row's tag version differs from its version) | Phase 33 test work |

## Table G: open defects, design-record drift and memory-vs-source disagreements (not fixed here)

| Plugin / file | Item | Kind |
|---|---|---|
| O-simpleAdditive `Source/AdditiveVoice.h` (grep `const int taperStart = Kmax - 2;`) | taper keyed to indices K − 1, K with K capped at 16: drawbar 16 never sounds and drawbar 15 plays at −6 dB on every note up to E6 (44.1 kHz) / F#6 (48 kHz); at higher notes the top in-band harmonic is also dropped | defect for `/improve` |
| O-simpleAdditive `Source/AdditiveVoice.h` | table swap with no crossfade: up to 0.41 of full scale per 0.25 of scan step (sine → 1/k morph); a 20 Hz LFO at 512-sample blocks steps the scan by up to 0.38 per rebuild | candidate for `/improve` (zipper) |
| O-simpleAdditive `Source/AdditiveVoice.h` | drawbars, frame B and tilt controls unsmoothed (ARCHITECTURE listed per-partial smoothing "if needed") | candidate for `/improve` |
| O-simpleAdditive `Source/PluginProcessor.cpp` | no gain management across 16 voices: harness chord peak 3.0 at 0 dB trim (+9.5 dBFS) | candidate for `/improve` (level) |
| O-simpleAdditive `tests/render-harness/main.cpp` `motion-finite` | threshold `mx < 4.0` accepts a voice sum 9.5 dB over full scale | gate gap |
| O-simpleAdditive `tests/render-harness/main.cpp` `noteoff-click` | the `maxJump < 0.15` clause passes the truncated-tail negative control (0.038); only the tail clause catches it | clause vacuous (memory `pattern_gate_stimulus_below_threshold_is_vacuous` applies) |
| O-simpleAdditive tests / 4-polish VERIFICATION | no gate measures aliasing, scan zipper, table-swap step, level across spectra, the dead partial 16, or a steal; the release "aliasing audit" is a code reading plus a non-finite render | gate gap |
| O-Bells `Source/BellVoice.cpp` (grep `float quickReleaseTime = 0.05f;`) | the 50 ms no-tail fade is overwritten by the stock class's immediate `startNote` on a steal: the stolen note ends in one sample | defect for `/improve` (also 31-15 voice-allocation input) |
| O-Bells `Source/BellVoice.cpp` (grep `float maxPitchDrop = currentPitchEnvelope * 0.5f;  // 50 cents max`) | pitch envelope 0-1 × 0.5 = at most 0.5 cent; comment says 50 cents | defect for `/improve` |
| O-Bells `Source/BellVoice.cpp` | default (Classic) family has no Nyquist guard: aliasing from F7 (main) / F6 (upper layer) at 44.1 kHz at default inharmonicity; known and left open in 4.7.0 / 4.8.0 | known defect (CHANGELOG) |
| O-Bells `Source/BellVoice.cpp` | sub / upper layers and unison copies off at note-on are not re-initialised; raising their level or count mid-note runs the render loop over whatever partial state they last held (code reading, not reproduced) | candidate for `/improve` (verify first) |
| O-Bells `Source/BellVoice.cpp` (grep `float unisonNorm = 1.0f / std::sqrt(static_cast<float>(currentUnisonCount));`) | 1/√U assumes uncorrelated copies; all start at phase 0, so the onset is up to +6 dB over the law | candidate for `/improve` (level) |
| O-Bells `Source/BellVoice.cpp` | octave-layer levels and soft-clip amount read per sample without a ramp: mid-note moves step the level | candidate for `/improve` (minor) |
| O-Bells tests | no aliasing, level or steal gate; C8 renders are checked only for finiteness | gate gap |
| Memory | no memory slug covers additive; none disagrees with the source | none |

## Table H: sources used beyond the manifest

| Path | Why |
|---|---|
| `plugins/O-Bells/Source/PluginProcessor.cpp` | 16 voices on a stock synthesiser instance; per-block parameter push; `pitchEnvelope`, `unisonDetune`, `shimmer`, `malletHardness` ranges and defaults |
| `plugins/O-Bells/CMakeLists.txt` | version line (4.9.4) |
| `plugins/O-Bells/tests/render-harness/main.cpp`, `plugins/O-Bells/tests/render-harness/probes.py` | non-finite check, `--alloc-check`, identity hashes |
| `plugins/O-GranulatorInstrument/Source/dsp/GiFactory.h` | table J scan hit ("24 additive partials"): an offline factory source, dropped |
| `~/JUCE/modules/juce_audio_basics/synthesisers/juce_Synthesiser.{h,cpp}`, `~/JUCE/modules/juce_audio_basics/utilities/juce_SmoothedValue.h`, `~/JUCE/modules/juce_audio_basics/utilities/juce_ADSR.h`, `~/JUCE/modules/juce_dsp/maths/juce_LookupTable.h` | steal path, smoother ramp, envelope reset, lookup clamp |
| `research/idiophone-partial-models.md`, `research/modal-synthesis-bells-academic-research.md`, `research/wavetable-synthesis-comprehensive.md` | linked only (existence checked); not restated |
| `https://ccrma.stanford.edu/~jos/sasp/Inverse_FFT_Synthesis.html`, `https://ccrma.stanford.edu/~jos/sasp/Wavetable_Synthesis.html` (fetched 2026-11-20); `Additive_Synthesis.html` read for navigation only | the two external rows |

## Table I: edge-probe rows and flagged assumptions

| Row | Disposition |
|---|---|
| EDGE DSP-04 / unclassified | unresolved, flagged. No edge predicate was authored. The Nyquist rule is stated as content: K = floor(fs/2f0) in [0, 16], with K = 0 giving silence; the taper puts harmonic K at 0 and K − 1 at 0.5; the bell guard is 0.45 fs with a 5-cent shimmer margin (to 0.4513 fs); the default family is unguarded. The verifier treats this row as an open assumption, not a pass |
| RESEARCH A7 (additive is O-simpleAdditive only) | closed: refuted by manifest lead correction 15 and table J; O-Bells is a second verified sine-partial bank |
| Plan premise (16-partial oscillator bank, post-sum smoother) | corrected in table A from the pinned code; the doc describes the table voice and the bell bank as built |

## Table J: candidates

| Plugin | Manifest verdict | Final verdict | Evidence (path (grep token)) | Note |
|---|---|---|---|---|
| O-simpleAdditive | verified | verified | `plugins/O-simpleAdditive/Source/AdditiveVoice.h` (grep `static constexpr int kNumPartials = 16;`) | anchor: 16 harmonic partials summed per note into a single-cycle table (a table read, not a per-sample bank); K cap, scan ramp |
| O-Bells | verified | verified | `plugins/O-Bells/Source/BellVoice.cpp` (grep `float partialSample = std::sin(partial.phase * juce::MathConstants<float>::twoPi);`) | per-sample sine bank, 8 partials × up to 4 copies × 3 layers; 0.45 fs guard on body models |
| O-Bassoon | dropped | dropped | none | 16-mode pole-only resonator bank: modal, not a sine partial bank (D-05) |
| O-Marimba | dropped | dropped | none | 8-mode biquad resonator bank: modal (D-05) |
| O-simplePhysicalModelSynth | dropped | dropped | none | resonator bank: DSP-09 territory |
| O-IntonationPad | dropped | dropped | none | partials build wavetables; the voice reads a table set, not a per-note additive fill |
| O-Prism | dropped | dropped | none | `addPartial` builds tables; the voice reads a table |
| O-Strata | dropped | dropped | none | terrain oscillator; "partial" indexes feedback lanes |
| O-GranulatorInstrument | not a candidate | dropped | `plugins/O-GranulatorInstrument/Source/dsp/GiFactory.h` (grep `24 additive partials, slow per-partial swells`) | offline factory source generated by the render harness, played by grains; not a voice |
| O-simpleWavetable | not a candidate | dropped | none | `fillSawSpectrum` builds band-limited tables; the voice reads tables |
| (independent scan) | n/a | no new candidate | `git grep -l -i -E 'num_?partials\|kNumPartials\|partialCount\|numHarmonics\|kNumHarmonics\|additive'` over `'plugins/*/Source/*'` at PIN | the 21 plugins hit are the manifest candidates, the two above, or "additive" in the sense of summed or added (offsets, mixing, attributes, comments naming O-simpleAdditive) |

## Deviations from Plan

**1. [Rule 1 - Accuracy] Plan premise corrected from the pinned code**
- **Found during:** Task 1 (reading `AdditiveVoice.h` at PIN)
- **Issue:** the plan's objective and doc_targets call the drawbar voice "a 16-partial oscillator bank with a post-sum scan smoother". As built it is a per-note single-cycle table, and the smoother acts on the summed scan sources before the morph.
- **Fix:** the doc describes both shipped time-domain forms: the table, and O-Bells as the per-sample bank. The `###` subsection is titled "Why partials are summed in the time domain, not by an inverse FFT" and covers the bank vs IFFT trade with the IFFT stated as not built. The doc also shows where the table loses to a bank on cost.
- **Commit:** a26660ca

**2. [Rule 1 - Accuracy] Defects recorded beyond the plan's lead list**
- **Found during:** Tasks 1-2 (code reading and derivation)
- **Issue:** the taper silences partial 16 and halves 15 on every note. The bell voice's 50 ms steal fade never renders. Its pitch envelope peaks at 0.5 cent. Its in-phase unison onset sits up to 6 dB over the 1/√U gain.
- **Fix:** stated in the doc (Nyquist rule, Normalisation, Phase/steal, Pitfalls, As Built) and in table G for `/improve`. Nothing under `plugins/` or `modules/` changed.
- **Commit:** a26660ca

**3. [Rule 3 - Blocking] External fetch tool**
- **Found during:** Task 2
- **Issue:** no WebFetch tool was available to this executor.
- **Fix:** fetched both SASP pages with `curl` into the scratchpad and read them as text. The URLs and fetch dates are cited. `FFT_1_Method.html` returned 404 and is not cited.

**Total deviations:** 3 (two accuracy, one blocking). **Impact:** content only. No file outside the doc and this SUMMARY changed, apart from the STATE / ROADMAP / REQUIREMENTS bookkeeping.

## Threat Flags

None: the doc adds no endpoint, auth path or schema. T-31-29: every pre-build value (ARCHITECTURE taper intent, per-partial smoothing, cadence, cost claims, the stage-1 output default) is in table A against the pinned code; no pre-build or external number is a Key number. T-31-30: the inverse-FFT path is stated as not built ("No inverse-FFT synthesis path is built in either design"), with two cited sections. T-31-31: the single commit named one path after a branch and index re-check, verified with `--no-renames`; unrelated dirty files (agent memory, registry, resource index, state.json, the Skipped paths) were left unstaged.

## Self-Check: PASSED

- FOUND: research/additive-synthesis-partial-bank.md
- FOUND: a26660ca (ancestor of HEAD)
- FOUND: .planning/phases/31-dsp-technique-gap-docs/31-10-SUMMARY.md
