---
phase: 31-dsp-technique-gap-docs
plan: 14
subsystem: research-corpus
tags: [research-doc, dsp, sampler, velocity-layers, round-robin, loop-crossfade, interpolation, playhead-precision, step-sequencer, humanize, beatmaker, disk-streaming]
status: complete

requires:
  - phase: 31-dsp-technique-gap-docs
    provides: "31-01 / 31-01b: PIN a938612e01d3, test-phase31-gap-docs.sh, DSP-05 Sources and Candidates; 31-07, 31-12, 31-13: the three DSP-05 digests"
provides:
  - "research/sampler-beatmaker-design.md (DSP-05, type reference): the suite's two sample voices and the step beatmaker as built. Whole-file RAM loading with off-audio-thread retirement; nearest-pitch mapping; velocity bands (v - 1) / floor(128 / L) with the edge value picking the lower layer; round-robin wrap per sample cell; the controller-11 layer morph; opt-in keyswitches; loop clamps and both loop-crossfade forms; Hermite and Lagrange reads with the playhead precision contract (a float read position has no fraction from 2^23 samples, 174.8 s at 48 kHz); the half-sample-shifted step window and its block-edge rule; late-only humanisation; synthesised drum voices and the hat choke. Disk streaming and memory-mapped reading are Alternatives not built, cited to JUCE 8.0.15 source."
affects: [31-15, 31-16, 33, improve]

actuals:
  tokens: 11597
  tasks: 3
  commits: 1
plan_head_before: 9d5b0585e21e47a551a41e547a5c69df7b958b87
plan_head_after: fcabbd35ec25e64fe2b181f07e454fa83e0e55d6

tech-stack:
  added: []
  patterns:
    - "Velocity bands by integer division on (v - 1): the top edge value of a band selects the lower layer; a crossfade centre on a different scale shifts the equal-power point half a step"
    - "A float read position loses its last fractional bit at 2^23 samples (174.8 s at 48 kHz); keep the playhead double through the fractional-index computation"
    - "Shift a step window half a sample early and anchor offsets to the bar grid, so a step on a block edge fires once, on its rounded sample"

key-files:
  created:
    - research/sampler-beatmaker-design.md
    - .planning/phases/31-dsp-technique-gap-docs/31-14-SUMMARY.md
  modified: []

key-decisions:
  - "DSP-05 plugins = table J verified set [O-MicrotonalSampler, O-simpleBeatmaker, O-simpleSampler]; no flip from the manifest"
  - "Float-precision threshold taken as 2^23 samples (174.8 s at 48 kHz) per digest B's correction of digest A's 2^24"
  - "Swing written only as not applied at the pin (hidden inert parameter), never as a shipped feel; its history sits in As Built"
  - "Second not-built alternative is memory-mapped reading (JUCE source row), not time-stretching, because the single-sample voice ships a granular stretch mode"
  - "O-MicrotonalSampler As Built rows placed first so the Shipped-version NEGCTL mutates 1.28.2 (unpublished, tag v1.27.0) and genuinely fails (31-08 blind spot)"

requirements-completed: [DSP-05]

coverage:
  - id: D1
    description: "DSP-05 doc written from the three digests, spot-checked at PIN, claim-checked, stamped, committed alone"
    requirement: "DSP-05"
    verification:
      - kind: integration
        ref: "bash .claude/scripts/tests/test-phase31-gap-docs.sh --doc research/sampler-beatmaker-design.md"
        status: pass
      - kind: other
        ref: "validate-research-frontmatter.py exit 0; research-lint error 0 / warn 0 / info 0; independent scan 1 hit (JUCE Sources path), explained; 289 lines; commit fcabbd35 names only the doc"
        status: pass
    human_judgment: false

duration: ~30min
completed: 2026-11-21
---

# Phase 31 Plan 14: Sampler and beatmaker design Summary

**DSP-05 is done.** `research/sampler-beatmaker-design.md` records the suite's sample playback and step sequencing as built, with exact boundary and precision contracts.

- **Velocity layers.** Band = (v - 1) / floor(128 / L), clamped to L - 1. A value at a band's top edge (32, 64, 96 for four layers) selects the lower layer.
- **Round-robin.** One counter per sample cell. Cycle wraps with (last + 1) mod n, and no-repeat draws from n - 1.
- **Loop crossfade.** The single-sample voice clamps it to half the loop. The multi-sample voice uses a fixed 8 samples, which are not clamped.
- **Playhead.** Double in the multi-sample voice. The single-sample voice narrows it to float at every read, so the fraction resolves 1/8 sample from 21.8 s and nothing from 174.8 s (2^23 samples at 48 kHz, derived).
- **Step clock.** The window is [start - h, end - h). A step at a block's last half sample fires at offset 0 of the next block. The grid gate recorded 0 samples of error over 47 hits.
- **Not built.** Disk streaming and memory-mapped reading.

## Performance

- Started 2026-11-21T13:22Z (ledger); doc committed `fcabbd35`; SUMMARY after.
- Tasks: 3 of 3. One doc commit (the doc alone), plus the metadata commit.
- Doc: 289 lines (target 150-400). Lint findings 0. The test `--doc` run passed, with 54 PASS NEGCTL lines, including `A2 a Shipped version changed to 0.0.1`.
- `commits: 1` is measured over `9d5b0585..HEAD` before the metadata commit.

## Task Commits

1. **Task 1 (tracer): thin slice.** Not committed (D-28). Written together with Task 2 in one pass. The validator exited 0, the lint showed only `never-verified`, and `--doc --allow-unstamped` passed (as did `--skip-length`) before expansion. Velocity 22 hits, round-robin 12.
2. **Task 2: full design.** Not committed (D-28). `--doc --allow-unstamped` exited 0, `grep -ciE 'swing|timing feel'` returned 5, and the doc had 287 lines before the stamp.
3. **Task 3: claim-check, stamp, strict gate, commit.** `fcabbd35` (`docs(31-14): sampler-beatmaker-design - sample playback and step sequencing as built`). `git show --name-only --no-renames` lists exactly one file.

## Verification

- `validate-research-frontmatter.py`: exit 0.
- `research-lint.py`: `Documents linted: 1`, `Findings: 0 (error 0, warn 0, info 0)`.
- `test-phase31-gap-docs.sh --doc research/sampler-beatmaker-design.md`: exit 0, before and after the commit. The last line is `PASS (1 skipped)`; A1u is skipped in `--doc` mode.
- `wc -l`: 289. `last_verified` line count: 1.
- Commit gate: the last commit for the doc names only the doc, and its subject starts `docs(31-14): `.

## Table A: claim ledger (digest rows used, spot-checked at PIN)

All 159 Design-facts rows of the three digests were spot-checked with `git grep -F -c <token> a938612e01d3 -- <path>` (scratchpad `dsp05/spot.py`). Every one was found: 149 tokens once and 10 more than once. The 27 boundary and precision tokens the doc relies on were also found. No row failed, so no row was excluded.

| Item | Claimed (digest / plan / memory / plugin research) | As built (used in the doc) | Source (spot check) |
|---|---|---|---|
| Streaming | digests A 1, B 1; plan: none ships | none; whole-file RAM decode in both samplers; no reader in the beatmaker | A `SampleLoader.cpp`, B `PluginProcessor.cpp` (found) |
| Loading, multi-sample | A 2-10 | 2 ch float at host rate; 65,536-sample blocks; 2^28 int64 ceiling; load-time Lagrange SRC > 0.1 Hz; guard sample; map snapshot; 64-slot reaper at 8 Hz | A rows 2-10 (found) |
| Loading, single-sample | B 1-13 | file-rate decode, stock Lagrange resample, 30 s cap, channel 0 only, raw-pointer publish with depth-1 retirement, re-decode on prepare, self-authored bundled piano | B rows 1-13 (found) |
| Mapping | A 11-15, B 14-15 | (note, layer, technique) cells; nearest pitch, lower note wins ties; technique search outward; double play rate | found |
| Layer edge | A 13, 16; boundary section | (vel - 1) / floor(128 / L); L clamp 1..4; edge picks lower; nearest-layer fallback | `(vel - 1) / layerWidth` (1), `N=4, vel=32` (1), `findCellNearestLayer` (found) |
| Velocity crossfade centre | A boundary (derived) | equal-power point half a step below the edge (derived) | `0.5f * (absD - innerEdge) / fw` (1) |
| Round-robin | A 27-31; boundary | 64 variants; three modes; 4096 counters; Cycle and no-repeat wrap; n = 1 returns 0 (read at PIN: `if (N <= 1) return 0;`); per-cell key; resets; restore on skip | `next = hasLast ? ...` (1), `(last != 0xFFu) && ((int) last < N)` (1) |
| Controller crossfade | A 17-25; memory | gather ascending, advance all, read two; 20 ms smoothing; dB-linear 0-40 dB; per-block audio-thread value; post-mix gain in velocity mode only | found; memory agrees except the position source (table G) |
| Keyswitches | A 46-47; memory | off by default; 0..7; absorbs in-range on/off; precedence KS > CC > PC > history; per-block cursor (derived) | `kDefaultKsEnabled  = false;` (1), `noteNumber - ksLow);` (1) |
| Loops, multi-sample | A 32-36; boundary | [0, N - 2] for N ≥ 18; manual clamps; fixed 8-sample fade, continuous phase; incoming at pos - len + 8 (8-sample repeat, derived) | `if (N >= 18)`, `(double) (lpEnd - 8)`, `pos - (double) lpLen + 8.0` (found); excerpt verbatim |
| Loops, single-sample | B 21-29; boundary | percent bounds, zero-cross snap ±256, clamps, fade clamped to loopLen / 2, offset-0 incoming, ping-pong, loop ≤ 1 one-shot, start-at-0 negative read (derived) | `p.xfadeSamp = juce::jlimit (0, (loopAbsEnd - loopAbsStart) / 2,` (1), `validLoop` (found) |
| Interpolation | A 37, B 18-20 | 4-tap Hermite vs 4-tap 3rd-order Lagrange; clamped taps; no oversampling; one-pole AA only in the single-sample voice | found; Lagrange excerpt verbatim |
| Precision | A 38, boundary; B 15-17, boundary; digest B open item 8 | double vs float read; spacing 2^(k - 23); 1/8 sample from 2^20 (21.8 s); none from 2^23 (174.8 s at 48 kHz); grain increment +5.0 cents | `(float) (pos - (double) i)` (1), `float pos) noexcept` (1), `g.readPos += g.rate;` (1). 2^23 / 48000 = 174.76 s and 1.0595 → 1.0625 (+4.95 cents) recomputed |
| Envelope | A 40, B 30-33, C 13-15 | note-on ADSR; gated push on change, not in release; region-end taper; beatmaker one-pole, no release | found |
| Voice steal | A 42-45, B 34-36, C 19 | 16 voices; cap subclass hard-stops a stock-policy victim; no fade; allocating stock path; beatmaker no pool | found; the stock policy was read in `~/JUCE/.../juce_Synthesiser.cpp` `findVoiceToSteal` |
| Beatmaker trigger | C 22-28 | GM map; note-offs ignored; one merged stream; same-sample order; sub-slice render; host MIDI while stopped | found; no pad path (processor grep for keyboard-state / inject tokens: none) |
| Step clock | C 29-39; boundary | host tempo wins; plays only when the host plays or real-time preview; 16th grid; period-aligned; half-sample window; anchored offsets; bar scan; 0.125 ppq discontinuity; slot switch at note sample; types | `const double lo = ppqStart - halfSamplePpq;` (1), `off = juce::jlimit (0, numSamples - 1, off);` (2), `discontinuityOut = true;` (1); excerpt verbatim |
| Timing feel | C 40-45; boundary | late-only 0-30 ms × humanize × (1 - q); velocity ±24; fixed per-voice seeds; 4 draws; 64-entry queue; swing inert | `kHumanizeMaxSec = 0.030;` (1), `kMaxPending = 64;` (1); TimingFeelEngine read at PIN |
| Drum voices and choke | C 1-21 | synthesised, 5 structs / 6 voices, shared sine table warmed in prepare, float phase wrap, one-pole envelopes, velocity gain only, 3 ms choke, open-hat knobs inert | `hat.applyChoke(); hat.triggerClosed (velocity);` (1), `chokeCoef = coefForSeconds (0.003, fs);` (1) |
| Swing | C 45, 50; orchestrator note | not applied at PIN; hidden inert parameter; pre-1.6.0 behaviour treated as history only | `Swing (unused)` (found) |
| Streaming alternatives | plan: BufferingAudioFormatReader | buffering reader pre-reads 32768-sample blocks on a time-slice thread, timeout default 0 then silence; memory-mapped reader needs map / touch | `~/JUCE/modules/juce_audio_formats/format/juce_BufferingAudioFormatReader.{h,cpp}`, `juce_MemoryMappedAudioFormatReader.h` |

## Table B: CHANGELOG entries that change the technique

The doc's As Built history merges the three digests' CHANGELOG tables.

| Plugin | Version | Entry (grep token) | Changes the technique? | Effect on doc |
|---|---|---|---|---|
| O-MicrotonalSampler | 1.4.0 | `Loaded samples now loop the entire file by default.` | yes | whole-file loop default |
| O-MicrotonalSampler | 1.7.0 | `Expression control for dynamics (MIDI CC 11).` | yes | post-mix gain, now velocity mode only |
| O-MicrotonalSampler | 1.8.0 / 1.9.0 / 1.14.0 | `Round-robin sample variants.` / `Layer as round-robin` / `Per-cell round-robin counter expanded` | yes | round-robin modes, merge, 4096 counters |
| O-MicrotonalSampler | 1.15.0 | `CC + Program Change technique triggers.` | yes | trigger precedence |
| O-MicrotonalSampler | 1.20.1 / 1.20.2 | `v1.20.1's` | no (net) | history sentence only |
| O-MicrotonalSampler | 1.21.0 / 1.22.0 / 1.23.0 | `CC Crossfade dynamics engine` / `Add a tunable **Dynamic Range** knob` / `per-technique and per-dynamic-layer loudness trims` | yes | controller morph, range, trims |
| O-MicrotonalSampler | 1.23.2 / 1.23.3 / 1.23.8 | `W10 (WR-02)` / `keyswitches are now **opt-in**` / `Offline export: CC 11 dynamics jumped instead of ramping.` | yes | reaper, continuous fade, guards; opt-in KS; audio-thread CC |
| O-simpleSampler | 1.0.0 / 1.1.0 / 1.3.1 | `**Polyphonic keyboard sampler** (16-voice)` / `**Three built-in sources` / `**Clicks on note-off, at any settings**` | yes | engine; piano only; gated envelope push |
| O-simpleBeatmaker | 1.0.0 / 1.0.1 / 1.0.2 | `**Host-synced step sequencer**` / `Tonal voices detuned/disintegrated` / `Synced step enumeration could miss steps` | yes | engine; phase wrap, note-on merge; bar scan |
| O-simpleBeatmaker | 1.5.0 | `The pattern now plays only when the DAW plays.` | yes | stopped silent, preview, slot switch, half-sample window |
| O-simpleBeatmaker | 1.6.0 | `The knob and all swing timing are gone` | yes | swing removed |
| all three | other versions | UI, i18n, output default, licence | no | none |

## Table C: claim-check record

| # | Check | Result |
|---|---|---|
| 1 | Lint findings | only `never-verified` before the stamp; 0 after. No suppression used |
| 2 | JUCE symbols under `~/JUCE/modules` (8.0.15) | `BufferingAudioReader` (time-slice client, 32768-sample blocks, `setReadTimeout` default 0, then silence on a miss, a lock in `readSamples`) in `juce_BufferingAudioFormatReader.{h,cpp}`. `MemoryMappedAudioFormatReader` (`mapEntireFile`, `mapSectionOfFile`, `touchSample`) in `juce_MemoryMappedAudioFormatReader.h`. `Synthesiser::findVoiceToSteal` (same pitch first, then oldest released, protect lowest / highest held; `ScopedLock` and the clearing of the usable-voices array). The ADSR and stock Lagrange interpolator are named in prose only |
| 3 | Repo paths, numbers, tokens | 56 repo Sources paths resolve at PIN (A2). Every `grep` token in the doc (33 distinct) is found at PIN in a Sources file, and each As Built token in its own row's path (scratchpad `dsp05/tok.py`). All 4 excerpts are byte-verbatim at PIN. Derived figures recomputed: 2^20 / 48000 = 21.85 s; 2^23 / 48000 = 174.76 s; 1.44 M < 2^21; 5.76 M in [2^22, 2^23); 1.059463 rounded to 1/128 … 1/16 = 1.0625, +4.95 cents; 1323 = 0.030 × 44100; 3.84 MB = 8 × 480,000 |
| 4 | Boundary and precision statements (D10 for EDGE DSP-05) | layer edge read at PIN (`MicrotonalSamplerVoice.cpp`: `vel` rounding, `layerWidth`, `layerIdx`); round-robin wrap and the `N <= 1` early return read at PIN; loop clamps (both voices) and fade clamp checked via the tokens; the float read path (`readSourceLagrange`) read at PIN; the step window, epsilon and offset clamp read at PIN (`SequencerClock.h`). Each agrees with the doc |
| 5 | Plugin statements vs CHANGELOG / source | the As Built history was checked against table B; versions and tags come from the manifest (1.28.2 / v1.27.0 no; 1.6.3 / v1.6.1 no; 1.6.0 / v1.6.0 yes) |
| 6 | External citations | none (ext_min 0 for DSP-05); the two alternatives cite JUCE 8.0.15 source |
| Stamp | python line insert after `created:`, then `verify-freshness.py research/sampler-beatmaker-design.md` | `last_verified: 2026-11-21` and `juce_version: "8.0.15"`; script `0 updated, 1 skipped` (already current) |

## Table D: lint dispositions and the independent scan

| Token | `grep -n -E` hits in the doc | Lint findings / suppressions | Disposition |
|---|---|---|---|
| `getLatencySamples` | 0 | 0 | agree |
| `setLatencySamples *\(` | 0 | 0 | agree |
| `getLatencyInSamples` | 0 | 0 | agree |
| `DryWetMixer` | 0 | 0 | agree |
| `IIR::Filter` | 0 | 0 | agree |
| `Coefficients[^:]{0,20}::make` | 0 | 0 | agree |
| `Synthesiser` | 1: the Sources row `modules/juce_audio_basics/synthesisers/juce_Synthesiser.cpp` | 0 | explained: a JUCE source path (PD-2 JUCE row), not a use of the class. Prose says "the stock JUCE synthesiser class" |
| `processSamplesUp\|Oversampling` | 0 | 0 | agree |

## Table E: sibling Phase 31 links wanted

| From section · phrase | Target file | Link text | Reason |
|---|---|---|---|
| Algorithm › Voice stealing · "the subject of the suite's voice-allocation doc" | `research/voice-allocation-rt-safe-stealing.md` | voice-allocation-rt-safe-stealing | steal policy, tail ramps and allocation-free stealing for the two sample voices and the beatmaker's retrigger |
| Algorithm › Interpolation and the playhead · "first-order one-pole" anti-alias | `research/subtractive-filters-zdf-svf.md` | subtractive-filters-zdf-svf | optional: the single-sample voice's per-voice TPT lowpass is a DSP-03 neighbour (not described in this doc) |

## Table F: See-also requests, contradictions and gaps (owner Phase 33)

| From doc · section | Link text or contradiction | Reason |
|---|---|---|
| `research/band-limited-grain-reader-mipmap-polyphase.md` · its comparison of interpolators | See also [sampler-beatmaker-design](sampler-beatmaker-design.md) | the two sample voices' unfiltered 4-tap reads and the float-playhead precision contract |
| `research/multi-stage-decay-envelopes-comparison.md` | See also [sampler-beatmaker-design](sampler-beatmaker-design.md) | the beatmaker's one-pole drum decays and the gated envelope push |
| `research/microtonality-implementation-juce.md` / `research/microtonal-dorico-integration.md` | See also [sampler-beatmaker-design](sampler-beatmaker-design.md) | opt-in keyswitches and the controller-11 layer morph that Dorico playback drives |
| `research/juce8-realtime-safety-traps.md` · `rt-stock-synthesiser` | See also [sampler-beatmaker-design](sampler-beatmaker-design.md) | two shipped instruments on the stock class |
| `plugins/O-MicrotonalSampler/docs/dynamics-mapping.md` (plugin doc, not research) | "CC 11 does not change which sample layer is playing." | contradicts the controller-crossfade default since 1.21.0 |
| `plugins/O-simpleSampler/Source/PluginProcessor.cpp` constructor comment | "steal quietest/oldest voice" | the stock policy has no loudness term |
| `plugins/O-simpleSampler/Source/samples/LICENSE.md` | "zero published releases" | 1.2.0 was the first published release; newest tag v1.6.1 |
| `plugins/O-simpleBeatmaker` Stage 2 / Stage 4 records | swing gates and six presets | removed in 1.6.0; stale records |
| corpus gap | O-simpleDrumMachine (in development at PIN) | a future See-also target for sampled drums, retrigger and choke |
| `.claude/scripts/tests/test-phase31-gap-docs.sh` · NEGCTL `A2 a Shipped version changed to 0.0.1` | the 31-08 blind spot is still open; avoided here by placing the unpublished O-MicrotonalSampler rows first | Phase 33 test work |

## Table G: open defects, gate gaps and memory-vs-source disagreements (not fixed here)

| Plugin / file | Item | Kind |
|---|---|---|
| O-MicrotonalSampler `Source/VoiceDsp.h` (grep `pos - (double) lpLen + 8.0`) | the incoming fade leg ends at loop start + 8 while the wrap resumes at loop start: 8 samples of loop-head material repeat at every wrap. `loop_crossfade_check`'s flat head plateau cannot see it | defect for `/improve` (derived, code-read, not measured) |
| O-MicrotonalSampler `Source/VoiceDsp.h` (grep `(double) (lpEnd - 8)`) | the fade length is not clamped to the loop; a manual loop under 8 samples fades from before its start | minor, `/improve` |
| O-MicrotonalSampler `Source/PluginProcessor.h` (grep `/*allowTailOff=*/false`) | the cap steal hard-stops the victim, so the restarted voice is inactive and the 5 ms tail never renders on that path | defect for `/improve`; input for 31-15 (code-read, not measured) |
| O-MicrotonalSampler `Source/tests/aliasing_check.cpp` | stub that returns 0; no anti-alias filter on transposition | gate gap |
| O-MicrotonalSampler `Source/tests/dynamics_layer_check.cpp` | mirrors the band formula rather than calling the voice | gate gap |
| O-MicrotonalSampler `Source/FilenameParser.cpp` (grep `return 8;`) | technique token / vocabulary drift: no stacc token; sv lands on the slot named stacc; trem / flaut clamp to 7 | defect for `/improve` |
| O-simpleSampler `Source/SampleVoice.h` (grep `static float readSourceLagrange (const float* src, int len, float pos) noexcept`) | double position narrowed to float at every read: 1/8-sample fraction from 21.8 s, none from 174.8 s at 48 kHz (the 30 s cap keeps it at 1/8 at 48 kHz, 1/2 at 192 kHz) | candidate for `/improve` (derived) |
| O-simpleSampler `Source/SampleVoice.h` (grep `g.readPos += g.rate;`) | float grain position and increment: a semitone reads +5 cents from 2^16 samples (1.4 s) and unison past 2^20 (21.8 s) at 48 kHz | defect for `/improve` (derived, not measured) |
| O-simpleSampler `Source/SampleVoice.h` (grep `(float) (readPos - loopLen)`) | with loop and region at 0 %, the forward incoming leg reads negative positions; the seam dips; `loop-seam-continuity` starts at 20 % | defect for `/improve` (derived) |
| O-simpleSampler `Source/PluginProcessor.cpp` (grep `(int) reader->lengthInSamples`) | full decode with the int64 length cast to int and no ceiling before the 30 s cap | defect for `/improve` |
| O-simpleSampler `Source/PluginProcessor.cpp` (grep `A "dropped:<name>" identity has no`) | a dropped file is replaced by the bundled piano on the next prepare or reload without notice | defect for `/improve` |
| O-simpleSampler render harness | stress chord of 5 notes never reaches the 16-voice cap; `aa-uptranspose-stable` has no aliasing measure | gate gap (memory: `pattern_gate_stimulus_below_threshold_is_vacuous`) |
| O-simpleBeatmaker `Source/DrumVoiceEngine.h` (grep `void setOpenParams (float /*tuneSt*/`) | the open hat's tune and tone controls are read by nothing | defect for `/improve` |
| O-simpleBeatmaker `Source/DrumVoiceEngine.h` (grep `monophonic-retrigger with a tail`) | a retrigger resets the envelope to 1 with phase carried over: a step unless the sine is near zero; no gate measures it | defect for `/improve`; input for 31-15 (derived) |
| O-simpleBeatmaker `Source/SequencerClock.h` (grep `std::abs (ppqStart - lastBlockEndPpq) > 0.125`) | a host jump under 0.125 ppq can re-fire (backward) or skip (forward) steps; real-host relocates never gated | candidate for `/improve` (derived) |
| O-simpleBeatmaker `Source/PluginProcessor.h` (grep `static constexpr int kMaxPending = 64;`) | a full late-hit queue drops hits silently (unreachable at ≤ 240 BPM with 6 voices) | minor |
| O-simpleBeatmaker render harness | 8- and 32-step wraps, mute and solo are unprobed; Stage 2 numbers predate 1.0.1; no 1.6.0 pass count recorded | gate gap |
| all three | every gate is a manual target outside CI | gate gap |
| Memory (memory: `project_o_microtonalsampler_cc_dynamic_crossfade`) | says the voice reads the expression parameter; since 1.23.8 the voice reads the processor's audio-thread controller value (the parameter is a fallback). Its 1.21.0 section's single-layer squared gain is superseded by its own 1.22.0 section (agrees with the code) | memory-vs-source disagreement for Phase 33 EDGE-02; code wins (D-23) |
| Memory (memory: `project_o_microtonalsampler_keyswitch_optin_default`) | agrees with the code (off by default, range 0..7). Its claim that saved sessions keep their stored value was not checked | no disagreement found |

## Table H: sources used beyond the manifest

| Path | Why |
|---|---|
| `plugins/O-simpleSampler/Source/samples/LICENSE.md` | bundled-sample provenance and licence (also read by digest B beyond the split) |
| `plugins/O-simpleBeatmaker/Source/PluginProcessor.{h,cpp}`, `PluginEditor.cpp` (grep only) | checked for an on-screen pad trigger path; none reaches the processor |
| `~/JUCE/modules/juce_audio_formats/format/juce_BufferingAudioFormatReader.{h,cpp}`, `juce_MemoryMappedAudioFormatReader.h` | the two Alternatives not built |
| `~/JUCE/modules/juce_audio_basics/synthesisers/juce_Synthesiser.cpp` | stock steal policy (`findVoiceToSteal`) |
| `research/agpl-licensing-dependencies.md` (anchor `lic-agpl-position`), `research/juce8-realtime-safety-traps.md` (anchor `rt-stock-synthesiser`), `research/band-limited-grain-reader-mipmap-polyphase.md`, `research/multi-stage-decay-envelopes-comparison.md` | linked only (existence and anchors checked with `--list-anchors`); not restated |
| memory notes for the six cited slugs | read to check agreement; cited by slug only, no text copied |

## Table I: edge-probe rows and flagged assumptions

| Row | Disposition |
|---|---|
| EDGE DSP-05/boundary | authored explicit truth, satisfied. Doc lines: 121 (layer-edge rule, grep `N=4, vel=32` / `(vel - 1) / layerWidth`), 129 (round-robin wrap, grep `next = hasLast ? ((int) last + 1) % N : 0;`), 141-155 and 157 (loop-point and loop-crossfade clamps for both voices, grep `(double) (lpEnd - 8)` and `p.xfadeSamp = juce::jlimit (0, (loopAbsEnd - loopAbsStart) / 2,`), 210 (step exactly on a block edge, grep `const double lo = ppqStart - halfSamplePpq;` and `off = juce::jlimit (0, numSamples - 1, off);`). Key numbers rows 220, 221, 223, 224 and 230 summarise them; the As Built tokens repeat them |
| EDGE DSP-05/precision | authored explicit truth, satisfied. Doc lines 163-183: the playhead numeric type and the fractional-index computation for both voices (grep `(float) (pos - (double) i)`; the verbatim `readSourceLagrange` excerpt). Key numbers row 226 is `Float read position resolution`, Kind `derived`, with the formula `spacing 2^(floor(log2 n) - 23) samples at position n; 48 kHz` in Conditions: 1/8 sample from 2^20 (21.8 s), none from 2^23 (174.8 s). Row 225 is the type and index row |
| Carry-forward: precision threshold | digest A's 2^24 corrected to 2^23 (digest B open item 8); the doc uses 2^23 |
| Carry-forward: swing | treated as removed history; the doc says it is not applied at the pin |
| Carry-forward: steal and loop-seam issues | labelled "derived, code-read, not measured" in the doc and in table G |

## Table J: candidates

| Plugin | Manifest verdict | Final verdict | Evidence (path (grep token)) | Note |
|---|---|---|---|---|
| O-MicrotonalSampler | verified | verified | `plugins/O-MicrotonalSampler/Source/MicrotonalSamplerVoice.cpp` (grep `(vel - 1) / layerWidth`) | multi-sample voice |
| O-simpleSampler | verified | verified | `plugins/O-simpleSampler/Source/SampleVoice.h` (grep `static float readSourceLagrange (const float* src, int len, float pos) noexcept`) | single-sample voice |
| O-simpleBeatmaker | verified | verified | `plugins/O-simpleBeatmaker/Source/SequencerClock.h` (grep `const double lo = ppqStart - halfSamplePpq;`) | synthesised drums, step clock, timing feel |
| O-GranulatorInstrument, O-simpleGrain, O-TextureForge | dropped | dropped | none | granular; Phase 30 docs |
| O-Prism, O-simpleWavetable | dropped | dropped | none | readers import wavetables; no sample voice |
| O-simpleDrumMachine | dropped | dropped | none | in development at PIN; not shipped (PD-14) |

## Deviations from Plan

**1. [Rule 1 - Accuracy] Second Alternative not built changed**
- **Found during:** Task 2
- **Issue:** the plan offered time-stretching as an optional second alternative, but the single-sample voice ships a granular stretch mode.
- **Fix:** the second alternative is memory-mapped reading, cited to the JUCE 8.0.15 header. Time-stretching is described as shipped (the stretch mode).
- **Commit:** fcabbd35

**2. [Rule 1 - Accuracy] Pad path absent**
- **Found during:** Task 1
- **Issue:** the plan's wording "one router for pads, MIDI and sequencer" assumes on-screen pads.
- **Fix:** no pad trigger reaches the processor at PIN. The doc states that one merged stream carries sequencer and host note-ons, and that no pad path ships.
- **Commit:** fcabbd35

**Total deviations:** 2 (accuracy). **Impact:** content only. Nothing changed outside the doc and this SUMMARY, apart from the STATE, ROADMAP and REQUIREMENTS bookkeeping.

## Threat Flags

None. The doc adds no endpoint, auth path or schema.

- **T-31-39.** Every digest row used was spot-checked at PIN (table A). Excerpts are byte-verbatim from shipped code.
- **T-31-40.** Memory is cited by slug only. The lint `memory-path-cited` is 0, and no memory text was copied.
- **T-31-41.** The single commit named one path after a branch and index re-check, and was verified with `--no-renames`. Unrelated dirty and untracked files were left unstaged: agent memory, the registry, the resource index, state.json, the O-simpleDrumMachine files and the Skipped paths.

## Self-Check: PASSED

- FOUND: research/sampler-beatmaker-design.md
- FOUND: fcabbd35 (ancestor of HEAD)
- FOUND: .planning/phases/31-dsp-technique-gap-docs/31-14-SUMMARY.md
