# Phase 30 Link Requests (D-38)

Every item below is owned by Phase 33; nothing in this file was applied in Phase 30. Part 1 lists the See-also links that existing research docs should gain into the seven Phase 30 docs, merged from table F of the doc-plan SUMMARYs (30-02 to 30-07 and 30-11). Part 2 resolves each Phase 29 request that targeted a Phase 30 doc "not yet written" to the file Phase 30 actually wrote. Phase 29's own link-request files are not edited. Where a Part 1 row and a Phase 29 item ask for the same link from the same section, the Reason cell names the Phase 29 item so Phase 33 writes it once.

## Part 1: New See-also requests into the seven docs

| # | From doc · section | Target doc | Link text | Reason | Source plan |
|---|---|---|---|---|---|
| 1 | `research/granular-synthesis-2026-update.md` · paper table row "Nielsen, *Keyframe Time Stretching via Extrema Sampling*" | `research/adaptive-grain-length-extrema-sampling.md` | Adaptive grain length via extrema sampling | as-built answer to roadmap item 11; same row as Phase 29 item 29-22 #6 (one link serves both) | 30-02 |
| 2 | `research/granular-synthesis-2026-update.md` · same Nielsen row | none (citation-title fix, not a link) | (title fix) | the row cites "Keyframe Time Stretching via Extrema Sampling"; the DAFx archive title (fetched 2026-11-19) is "Keyframe Audio via Extrema Sampling"; fix the title in Phase 33, the doc was not edited here | 30-02 |
| 3 | `research/granular-synthesis-state-of-the-art.md` · §4 "Anti-Aliasing for Pitched Grains" | `research/band-limited-grain-reader-mipmap-polyphase.md` | Band-limited grain reader (as built) | the section recommends 4-point interpolation for most cases; the as-built reader shows a 4-point read aliases at 0 dB from one octave up | 30-03 |
| 4 | `research/granular-synthesis-2026-update.md` · §3.3 "Anti-aliasing for pitched-up grains" | `research/band-limited-grain-reader-mipmap-polyphase.md` | Band-limited grain reader (as built) | as-built realisation of the proposal (latch, residual sets, unity DC); same section as Phase 29 item 29-22 #3 | 30-03 |
| 5 | `research/granular-synthesis-2026-update.md` · roadmap row 5 "Mipmap + polyphase band-limited reader" | `research/band-limited-grain-reader-mipmap-polyphase.md` | Band-limited grain reader (as built) | roadmap item shipped | 30-03 |
| 6 | `research/freeze-spectral-freeze-effects.md` · §5.3 "Phase Advancement Strategies" | `research/spectral-diffusion-freeze.md` | Spectral diffusion freeze (as built) | its randomized-phase strategy draws from a system random source on the audio thread with no level compensation and no locking fade; the as-built design keys draws on hop counters, fades identity locking out by beta 0.3 and offsets the -6 dB incoherent-overlap loss | 30-04 |
| 7 | `research/freeze-spectral-freeze-effects.md` · §5.2 "The Freeze Algorithm" | `research/spectral-diffusion-freeze.md` | Spectral diffusion freeze (as built) | captures a single frame; the as-built design averages power over N frames (metallic residual halved at N = 8) | 30-04 |
| 8 | `research/granular-synthesis-2026-update.md` · §3.6 "Pulsar / grain-rate modulation" | `research/audio-rate-pulsar-grains.md` | Audio-rate pulsar grains (as built) | its duty clamp d >= f_p/(0.45·fs) does not meet a -60 dB alias target; the built design clamps the top content rate under 0.10·fs; same section as Phase 29 item 29-22 #5 | 30-05 |
| 9 | `research/granular-synthesis-2026-update.md` · §3.1 "Sample-accurate scheduling + reproducible renders" | `research/audio-rate-pulsar-grains.md` | Audio-rate pulsar grains (as built) | the fractional-onset pseudocode needs the exact FM-rate integral and a bracketed crossing solve when the rate is modulated inside a sample | 30-05 |
| 10 | `research/spatial-granular-synthesis-research.md` · spatial distribution modes list, "Trajectory-based" item | `research/generative-spatial-trajectories.md` | Generative spatial trajectories (as built) | LFO-driven paths per block break block-size invariance; the built design evaluates on an absolute-sample grid and locks to the PPQ with a playing / PPQ-valid split; same item as Phase 29 item 29-17 #1 | 30-06 |
| 11 | `research/granular-synthesis-2026-update.md` · §4 "Recommended shared module: `modules/synthesis/grain-engine`" | `research/grain-engine-module-as-built.md` | grain-engine module as built | as-built realisation; the proposal says "xorshift streams" seeded from the reverse delay, the module ships a splitmix64 counter RNG from the other four copies; same section as Phase 29 item 29-22 #2 | 30-07 |
| 12 | `research/granular-synthesis-2026-update.md` · §3.1 "Sample-accurate scheduling + reproducible renders" | `research/grain-engine-module-as-built.md` | grain-engine module as built | fractional scheduler and counter RNG as built (row 9 links the same section to the pulsar doc) | 30-07 |
| 13 | `research/granular-synthesis-state-of-the-art.md` · §3.2 "Voice Pool Pattern" | `research/grain-engine-module-as-built.md` | grain-engine module as built | fade-on-steal and refuse-on-full pool as built; same section as Phase 29 item 29-22 #7 | 30-07 |
| 14 | `research/granular-synthesis-state-of-the-art.md` · §3.3 "Grain Scheduling Algorithms" | `research/grain-engine-module-as-built.md` | grain-engine module as built | fractional onsets, drop without shift | 30-07 |
| 15 | `research/granular-synthesis-2026-update.md` · top-level See also | `research/polyphonic-granular-instrument-design.md` | Polyphonic granular design (as built) | the survey has no shipped polyphonic or live-input design; this doc gives both with measured CPU and level numbers | 30-11 |
| 16 | `research/granular-synthesis-state-of-the-art.md` · top-level See also | `research/polyphonic-granular-instrument-design.md` | Polyphonic granular design (as built) | same reason; its feedback discussion lacks the tape-rewrite level-hold rule | 30-11 |

Six Part 1 rows (1, 4, 8, 10, 11, 13) share a source section with a Part 2 item.

## Part 2: Phase 29 requests that target a Phase 30 doc

Source: `.planning/phases/29-correction-pass-by-cluster/29-LINK-REQUESTS.md`, section "Targets not yet written", the six "Phase 30 ... doc" headings (12 items). The double-reed / O-Bassoon heading in the same section is not a Phase 30 target and is not listed.

| Phase 29 item | From doc · section | Requested target (as written) | Final file | Status |
|---|---|---|---|---|
| 29-21 #1 | `research/concatenative-synthesis-comprehensive.md` · As Built | Phase 30 `grain-engine` as-built doc | `research/grain-engine-module-as-built.md` | target exists |
| 29-21 #2 | `research/concatenative-synthesis-plugin-briefs.md` · As Built, row "Shared concatenative engine" | Phase 30 `grain-engine` as-built doc | `research/grain-engine-module-as-built.md` | target exists |
| 29-22 #1 | `research/granular-synthesis-2026-update.md` · As Built, row "grain-engine module (§4)" | Phase 30 `grain-engine` as-built doc | `research/grain-engine-module-as-built.md` | target exists |
| 29-22 #2 | `research/granular-synthesis-2026-update.md` · §4 Recommended shared module | Phase 30 `grain-engine` as-built doc | `research/grain-engine-module-as-built.md` | target exists |
| 29-22 #7 | `research/granular-synthesis-state-of-the-art.md` · §3.2 Voice Pool Pattern, "In this repo" paragraph | Phase 30 `grain-engine` as-built doc | `research/grain-engine-module-as-built.md` | target exists |
| 29-22 #3 | `research/granular-synthesis-2026-update.md` · §3.3 Anti-aliasing for pitched-up grains | Phase 30 band-limited mipmap + polyphase reader doc | `research/band-limited-grain-reader-mipmap-polyphase.md` | target exists |
| 29-22 #8 | `research/granular-synthesis-state-of-the-art.md` · §4.4 Anti-Aliasing Strategies Beyond Interpolation | Phase 30 band-limited mipmap + polyphase reader doc | `research/band-limited-grain-reader-mipmap-polyphase.md` | target exists |
| 29-22 #9 | `research/generative-audio-algorithms-reference.md` · §3.1 Stochastic Granular Synthesis, JUCE Considerations | Phase 30 band-limited mipmap + polyphase reader doc | `research/band-limited-grain-reader-mipmap-polyphase.md` | target exists |
| 29-22 #4 | `research/granular-synthesis-2026-update.md` · §3.4 Freeze, time domain and spectral | Phase 30 spectral diffusion freeze doc | `research/spectral-diffusion-freeze.md` | target exists |
| 29-22 #5 | `research/granular-synthesis-2026-update.md` · §3.6 Pulsar / grain-rate modulation | Phase 30 audio-rate pulsar grains doc | `research/audio-rate-pulsar-grains.md` | target exists |
| 29-22 #6 | `research/granular-synthesis-2026-update.md` · §1.1 Academic, Nielsen row | Phase 30 adaptive grain length doc | `research/adaptive-grain-length-extrema-sampling.md` | target exists |
| 29-17 #1 | `research/spatial-granular-synthesis-research.md` · §15.D Spatial Distribution Modes, item 5 "Trajectory-based" | Phase 30 generative spatial trajectories doc (PROM-05; file name not fixed) | `research/generative-spatial-trajectories.md` | target exists |

Link text and reason for each Part 2 item are as written in the Phase 29 file; Phase 33 takes them from there.
