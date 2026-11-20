---
phase: 30-promoted-plugin-research
plan: 11
subsystem: research-corpus
tags: [research, promotion, granular, polyphonic-granular, live-input, sample-based, tape-feedback, level-hold, provenance]
status: complete
requires:
  - phase: 30-01
    provides: "PIN 0c90353905f2, 30-MANIFEST.md PROM-07 sources, test-phase30-promotions.sh --doc gate (synthesis profile)"
  - phase: 30-08
    provides: "30-PROM07-LIVE.md digest (live-input engine, stage 2)"
  - phase: 30-09
    provides: "30-PROM07-INSTRUMENT.md digest (sample-based instrument, stage 2)"
  - phase: 30-10
    provides: "30-PROM07-POLISH.md digest (stage 4, CHANGELOGs, CMake, as-built facts)"
provides:
  - "research/polyphonic-granular-instrument-design.md (PROM-07), current, stamped 2026-11-19 / JUCE 8.0.15, promoted_from plugins/O-Granulator/.planning/research/ARCHITECTURE.md@0c90353905f2"
affects: [30-12, phase-33]
actuals:
  tokens: 11348
  tasks: 3
  commits: 1
plan_head_before: b23e9b3cb1cceef1a4cb6d9a447162989d79caf2
plan_head_after: a996b6ad304b8b679d48283cbee43fa98df25cd8
tech-stack:
  added: []
  patterns: ["digest-fed promotion: every digest token re-checked at PIN (235 of 235) before writing; claim-check before stamp; single-path commit"]
key-files:
  created: [research/polyphonic-granular-instrument-design.md]
  modified: []
key-decisions:
  - "PROM-07 states both loops as shipped at the pin: the live-input loop AGC follows the normalised saturator output, and the instrument's convex tape write carries the level-hold makeup (cap +40 dB x kappa, +9 dB short-term ceiling, coefficients in prepare); the stage-2 AGC staging and the prototype's +6 dB ceiling / ~+12 dB cap never appear as values"
  - "Headline CPU uses the final-tree numbers: live-input 17.03 % (stage-4 C7), instrument 30.74 % with loop reverbs (stage-4 R2 gate table), not the stage-2 figures"
  - "Integer-thinning jitter term J defined from VoiceQuotas.h at PIN (table H), since the digest row left it undefined"
  - "The level-hold rule is cited by slug only; the memory's claim that it also applies to the live-input loop is not repeated (table G)"
requirements-completed: [PROM-07]
duration: 6min
completed: 2026-11-19
---

# Phase 30 Plan 11: PROM-07 polyphonic granular design Summary

One synthesis doc for the suite's two largest granular designs as built at `0c90353905f2`: the live-input engine (41 s two-level mip ring, deferred head-stop freeze, ceil-quota water-fill, partial-coherence output law, 1/(S1 + 1) loop tap with a normalised AGC) and the sample-based instrument (Kaiser-loaded positional tapes, 16 + 4 voice allocator keyed on note serial, integer thinning over 80 pairs, convex tape rewrite held by a feed-forward level-hold makeup), with a 13-row comparison; 338 lines.

## Performance

- Duration: about 6 min from the ledger to the doc commit (digest and protocol reading preceded it)
- Tasks: 3 of 3
- Files: 1 created

## Accomplishments

- `research/polyphonic-granular-instrument-design.md`: synthesis profile; Sources (66 rows, all at PIN, ARCHITECTURE of the live-input plugin as `research (primary)`); grain-engine section (module-part table per design plus keep-local / fork lists; sibling docs named in plain words); live-input engine (capture and grid, freeze, scheduling and quotas, windows / FX / output law, loop and output, modulation and analysis); sample-based instrument (source and tape, pitch and read path, voices and stealing, scheduling and budget, render and output, tape feedback and the level hold with pseudocode, reuse vs change); Comparison (13 dimensions); Key numbers (30 rows); Pitfalls (22 bullets, level-hold rule by slug, 3 rt- and 4 host- hub links); As Built (21 rows).
- Per-doc gate: validator exit 0; lint `Findings: 0 (error 0, warn 0, info 0)`; `test-phase30-promotions.sh --doc` exit 0 (A1-A4, A6 PASS); 338 lines.
- Commit `a996b6ad` names only the doc.

## Task Commits

1. Task 1 (tracer: thin slice, unstamped gate). Not committed (D-41). The slice was written in full in one pass; validator 0, lint only `never-verified`, `--allow-unstamped --skip-length` PASS. Tracer gate re-ran green before Task 3.
2. Task 2 (both designs in full, length into band). Not committed (D-41). `--allow-unstamped` PASS; no sibling file name in the doc (grep exit 1); level-hold slug count 1; 336 lines.
3. Task 3 (claim-check, stamp, strict gate, commit): `a996b6ad` docs(30-11): polyphonic-granular-instrument-design - live-input and sample-based granular designs as built

## Table A: deviation ledger (merged from the three digests; RESEARCH -> as built)

| Item | RESEARCH (pre-build) | As built (what the doc states) | Source |
|---|---|---|---|
| Output law | dB blend toward the forward norm | partial-coherence power law, single normalisation | LIVE ledger; `OutputLaw.h` |
| Scale quantise | nearest degree of summed pitch | uniform pick among active degrees, base unsnapped | LIVE ledger; SUMMARY-2.2 |
| Over-quota flag | live > quota | live > ceil(quota) | LIVE ledger; `Spawner.h` |
| Drive | tanh(dx)/d, d = 1 + 15·drive² | peak-unity, d = 16·drive² | LIVE ledger; SUMMARY-2.3 |
| Crush | mid-rise | mid-tread, silence 0 | LIVE ledger |
| SVF | BP = v1, LP/HP raw | BP = k·v1; LP/HP make-down | LIVE ledger |
| Ring renormalisation | per pass | per sample, Newton | LIVE ledger |
| Wet safety (both) | 1.9953·tanh(x/1.9953) | knee, identity ≤ −6 dBFS | LIVE + INSTRUMENT ledgers |
| Tap law (both) | 1/max(1, N_eff·μ₁) | 1/(S1 + 1) | LIVE + INSTRUMENT ledgers |
| Freeze stop / release | stop on the edge; release from oldest held sample | deferred ~5 ms of cells; slope-matched mirror blend 2 ms | LIVE ledger |
| Grain limit | stream-fair pool obtain | 5 ms kill plus live-lowered convergence | LIVE ledger |
| Tempo grid | per-block ppq origin | held anchor, local clock | LIVE ledger |
| Matrix route change | per-slot shadow | per-destination residual | LIVE ledger |
| Free LFO | stateless direct formula | accumulates; direct is Tempo only | LIVE ledger |
| Onset trigger | level-triggered | edge trigger, +3 dB re-arm | LIVE ledger |
| MPM timing / octave guard | at hop boundaries; symmetric 2-hop hysteresis | commit at next tick; asymmetric 3-hop lookahead | LIVE ledger |
| Tail | 0 | +∞ | LIVE ledger |
| Host non-finite input | loop scrub only | ring-write and wet guards | LIVE ledger |
| Loop AGC | (stage-2 build) raw saturator follower, dead above ~6 % | normalised follower, engages at every saturation, sat 0 bitwise | POLISH ledger; `FeedbackChain.h`; CHANGELOG 1.0.0 |
| AGC ceiling fallback | raise toward 0.8 | 0.7 | POLISH ledger |
| Kaiser width | 32 zero-crossings | 64 | INSTRUMENT ledger; `KaiserResampler.h` |
| Mip index | delay in the index | module index convention, 1074-frame flush | INSTRUMENT ledger |
| MIDI events | 512 list, off before on | in-place cursor, host order, no cap | INSTRUMENT ledger |
| Thinning | × max(1, N/q), N_eff = min(N, q) | m = floor(q), T = max(fs/d, (L_max + 1)/(m − J)), N_eff = len̄/T | INSTRUMENT ledger; `VoiceQuotas.h` |
| Lowered cap | extra kill | plus kill-fade on a steal hitting a killing grain | INSTRUMENT ledger |
| Voice headroom | −6 dB | +0.02 dB measured | INSTRUMENT ledger |
| Coherence input | verbatim inputs | relative read velocity | INSTRUMENT ledger |
| Mixer | per-voice level·pan in every sum | stream ramps after the voice sum | INSTRUMENT ledger |
| Head-clamp ahead guard | 16 frames | 40 | INSTRUMENT ledger; `GiHeadClamp.h` |
| Settle span | 1074 | 2048 (dependency 1890) | INSTRUMENT ledger |
| Tempo thinning / note-on | power-of-two multiplier; shared grid | div·2^j at 1e-6; burst at note-on | INSTRUMENT ledger |
| Note expression | module table at note-on | stamped raw-event path by note ID | INSTRUMENT ledger |
| Glide | linear semitone ramp | closed form in absolute time | INSTRUMENT ledger |
| Host bypass | output cleared | bypass override clears every channel | INSTRUMENT ledger |
| Threshold start / commit / hash | first sample; message-thread build; 1 MB XXH64 | 10 ms pre-roll; worker build; header + min(F, 131072) 24-bit frames | INSTRUMENT ledger |
| Destinations | 126 | 150, stride 36, table version 2 | INSTRUMENT + POLISH ledgers |
| Per-stream feedback | one global network to split | already 4 chains; per-stream controls and switch | POLISH ledger |
| Loop reverb | single tank | second tank per stream on the tap; gate = placement | POLISH ledger |
| Makeup cap / ceiling / coefficients | ~+12 dB; +6 dB prototype; exp/pow per cell | +40 dB × κ; +9 dB; formed in prepare | POLISH ledger; `GiRecordHead.h` |
| Pre writes after note-off | −60 dBFS run threshold fallback | stop-writing latch (9.7 → 1.8 s) | POLISH ledger |
| CPU | live 13-18 % projected; instrument ≈ 34 % / 30-31 % | live 17.03 % (final); instrument 29.23 % / 30.74 % Pre (final) | SUMMARY-4; SUMMARY-R2 |

No pre-build value in column 2 appears in the doc as a value; the doc names superseded forms only in words (As Built "Divergence") or as measured controls (incoherent law +19.6 dB, no-deferral click 23.85×).

## Table B: CHANGELOG entries after the stage-2 build

| Version | Entry (grep token) | Changes the technique? | Effect on doc |
|---|---|---|---|
| O-Granulator 1.0.0 | `Feedback AGC now tracks the saturation setting` | yes (loop AGC) | live-input loop section; As Built AGC row |
| O-Granulator 1.1.0 | `Every factory preset is at Mix 100 %` | no (presets) | As Built sentence |
| O-Granulator 1.2.0 | `Click a knob's name to type a value` | no (editor) | As Built sentence |
| O-GranulatorInstrument 1.0.0 | `A lane keeps its level while its stream's feedback rewrites it` | yes (per-stream feedback, loop reverb, level hold, 150 destinations) | tape feedback section; As Built rows |
| O-GranulatorInstrument 1.0.0 | `Arm switches off when a take ends` | no (record-in control) | record-in paragraph |
| O-GranulatorInstrument 1.1.0 / 1.2.0 | `33 more built-in sources, 41 in all` | no (loader data, root pitch metadata) | As Built sentence |
| O-GranulatorInstrument 1.3.0-1.3.2 | `Less reverb across the factory bank` | no (preset values) | As Built sentence |

## Table C: claim-check record

| Check | Result |
|---|---|
| (1) Lint findings | `never-verified` only before the stamp; 0 findings after; no suppressions |
| (2) JUCE symbols | none backticked; named in plain words only: stock synthesiser (`class JUCE_API  Synthesiser`, juce_Synthesiser.h), windowed-sinc interpolator (juce_Interpolators.h), IIR filter (`class Filter`, juce_IIRFilter.h), dry/wet mixer (`class DryWetMixer`, juce_DryWetMixer.h); `~/JUCE` is 8.0.15 |
| (3) Digest tokens | every path · token pair in the three digests' Design facts, grain-engine use and Pitfalls tables re-run with `git grep -F -c <token> 0c90353905f2 -- <path>`: 235 checked, 0 with count 0 |
| (3) As Built tokens | 21 Where-it-lives tokens counted at PIN, each ≥ 1 (`capKill` 2, `! armed && fast <` 2, `d * std::max (std::abs (xl), std::abs (xr))` 2 in FeedbackChain.h, the rest 1) |
| (3) Versions | 1.2.0 and 1.3.2 from `VERSION` in both CMakeLists at PIN; `git tag -l 'O-Granulator*'` empty; grain-engine 1.1.0 via `ouaricon_add_module(... grain-engine)` |
| (3) CHANGELOG | both files' section headings and the 1.2.0 sections read at PIN; no engine change after 1.0.0 |
| (3) Numbers | every Key numbers row copied from a digest Key numbers row at its stated source; final-tree values where stage 4 superseded stage 2 (17.03 %, 295.77 s, 29.23 / 30.74 %); one derived here: +40 dB amplitude = 100× in the pseudocode cap |
| (4) Statements | each body paragraph maps to digest Design facts rows: LIVE 1-11, 13-19, 21-23, 25-27, 29-32, 34-35, 37-45; INSTRUMENT 1-2, 4, 6-27, 29-33, 35-38, 40-42, 44-56; POLISH 1-2, 5, 22-34, 36-47 |
| Rewordings | "the suite wavetable synth's policy" stated as the policy itself (the Where-it-lives token avoids the plugin name A2 would flag); parameter names in the body written as plain words |
| Stamp | `last_verified` / `juce_version` inserted after `created:` by one python insert (placeholder values), then `verify-freshness.py research/polyphonic-granular-instrument-design.md` set 2026-11-19 / 8.0.15 |

## Table D: lint dispositions and D11(c) scan

| Token | grep hits | Lint findings of the rule | Disposition |
|---|---|---|---|
| `getLatencySamples` | 0 | 0 | agree |
| `setLatencySamples *\(` | 0 | 0 | agree |
| `getLatencyInSamples` | 0 | 0 | agree |
| `DryWetMixer` | 0 | 0 | agree ("stock dry/wet mixer" in words with the rt- link) |
| `IIR::Filter` | 0 | 0 | agree ("stock filter" in words with the rt- link) |
| `Coefficients[^:]{0,20}::make` | 0 | 0 | agree |
| `Synthesiser` | 0 | 0 | agree (lower-case "stock synthesiser" with the rt- link) |
| `processSamplesUp\|Oversampling` | 0 | 0 | agree |

No `file:line` citation; no decision id; no version triple in the body (A4 PASS).

## Table E: sibling links wanted (applied by 30-12)

| From section · phrase | Target file | Link text | Reason |
|---|---|---|---|
| What both designs take from grain-engine · "The grain-engine as-built doc explains each class" | `research/grain-engine-module-as-built.md` | grain-engine as built | D-33: the module classes both designs use are explained there, not here |
| What both designs take from grain-engine · "the band-limited reader doc explains the mip ring, the level latch and the sinc bank" | `research/band-limited-grain-reader-mipmap-polyphase.md` | band-limited reader | D-29: both read paths (ring and positional tape) use its level map, margins and sinc sets |

## Table F: See-also requests from existing research docs (Phase 33)

| From doc · section | Link text | Reason |
|---|---|---|
| `research/granular-synthesis-2026-update.md` · top-level See also | Polyphonic granular design (as built) | the survey has no shipped polyphonic or live-input design; this doc gives both with measured CPU and level numbers |
| `research/granular-synthesis-state-of-the-art.md` · top-level See also | Polyphonic granular design (as built) | same reason; its feedback discussion lacks the tape-rewrite level-hold rule |

## Table G: open plugin defects and memory-vs-source items (not fixed here)

| Item | Where | Note |
|---|---|---|
| Stale reverb-unit comment | `plugins/O-Granulator/CMakeLists.txt` | comment says reverb-unit 1.1.0; source and module 1.2.0. For /improve (stated in As Built) |
| Onsets on a sustained crest-rich pad | live-input onset detector | not detected (re-arm needs fast < 1.41·slow); open |
| Tempo burst level | live-input output law | up to +5.4 dB, bounded by the knee; accepted |
| Crush above about 93 % | live-input per-grain FX | silences a typical −18 dBFS grain; listening item |
| Thin level-control margin | live-input harness | +0.483 dB against ±0.5 dB; widen seeds, never the threshold |
| Hands-on rows | both plugins | stage-2 hands-on rows folded into the stage-4 sheets; not self-certified |
| Ear trim 0.0 | `GiConstants.h` | pending a hands-on row |
| Latch threshold | instrument record head | 6 dB ships, 3 dB measured better on the loop-reverb case; sign-off open |
| Level-hold residual limits | instrument | lap-to-lap ±2 dB; hot lanes plateau; peaks > 0.7 not held; filters cannot empty a lane |
| Loop-reverb residuals | instrument | Reset with notes held writes ~30 ms of tail; loop-tank tail survives a new file; old sessions re-map routes silently |
| Note expression | instrument | MPE and note expression proven in automated tests only; zero-sample-flush events carry over |
| Positional tape half-band duplicate | instrument `MipTape.h` | module gap; convergence not done at PIN |
| Windows CI | both | COMPAT-03 / D54 CI arms pending a release |
| Memory vs source (level hold) | `pattern_level_hold_makeup_in_a_tape_feedback_loop` | memory status line predates the build (makeup shipped at PIN); its claim that the rule applies to the live-input loop is not shown by that source (additive ring loop decays by design). For Phase 33; the doc cites the slug only for the instrument rule |

## Table H: sources beyond the manifest

| Path | Why |
|---|---|
| `plugins/O-GranulatorInstrument/Source/dsp/VoiceQuotas.h` | settled the undefined J in the thinning formula (latched jitter in [0, 1]; m ≤ 1 keeps (L_max + 1)); read with `git show` at PIN |
| `plugins/O-Granulator/Source/dsp/{Engine.h, ControlGrid.h, CaptureWriter.h, TempoTracker.h, OutputLaw.h, GrainFx.h, FeedbackChain.h, ModMatrix.h, Analysis.h}`, `plugins/O-Granulator/Source/PluginProcessor.h` | digest spot-check sources (30-08 / 30-10) re-grepped at PIN; cited in Sources |
| `plugins/O-GranulatorInstrument/Source/dsp/{GiConstants.h, SlotTape.h, Engine.cpp, AmpEnv.h, MidiCursor.h, VoiceQuotas.h, GiSpawner.h, ScanPlayhead.h, GiRecordHead.h, GiRecorder.h, GiModMatrix.h, forked/FORK-MANIFEST.md}`, `Source/GiParamIds.h`, `Source/PluginProcessor.cpp`, `Source/PluginProcessor.h` | digest spot-check sources (30-09 / 30-10) re-grepped at PIN; cited in Sources |

No working-tree file under `plugins/` was read; no Skipped path or `nielsen-dafx26.txt` was opened.

## Table I: edge probes and flagged assumptions

| Probe | Disposition | How the doc states it |
|---|---|---|
| EDGE PROM-07 / unclassified | unresolved, flagged | no edge predicate authored; acceptance rests on the D-39 per-file gate (all green), the digests' anchor checks and the 235-token PIN re-check. The verifier treats this as an open assumption, not a pass |
| Four-plan split of PROM-07 | flagged (raised at plan check) | 30-CONTEXT discretion names "a second plan"; this split used three digest plans plus this one. User confirmation stands as the plan's assumption |
| Single headline CPU per design | assumption | the doc quotes final-tree worst cases (17.03 % live, 30.74 % instrument with loop reverbs); stage-2 figures are not repeated except the 192 kHz live row, labelled "stage-2 build" |

## Decisions Made

- Final-tree values are used wherever stage 4 re-measured (CPU, tail, harness counts).
- The two plugins are named only in Sources and As Built; module classes are named in the grain-engine table only.

## Deviations from Plan

### Auto-fixed Issues

None needed a fix after writing. Two process notes:

1. Tasks 1 and 2 were written in one pass (the thin slice was already full length); both task gates ran green before the stamp. Not committed separately, as D-41 requires.
2. Stamp insert used placeholder values (not empty) so the frontmatter stayed parseable for `verify-freshness.py`, which rewrote both lines (same as 30-02 .. 30-07).

## Issues Encountered

None.

## Next Phase Readiness

- PROM-07 doc ready for 30-12 (table E links, mandatory grain-engine link; table F See-also requests for Phase 33; corpus check; index regeneration).

## Self-Check: PASSED

- FOUND: research/polyphonic-granular-instrument-design.md
- FOUND: a996b6ad (ancestor of HEAD)
