# Phase 29 Ownership Manifest (D-38)

Frozen at `a57a9cd6` (2026-11-18).

Status is chosen by the D-17 rule table (29-CONTEXT.md), copied here so the mapping is reviewed in one place:

| Doc is… | Status | Examples from the audit |
|---|---|---|
| A plan or brief where at least one concept shipped, in any form | `as-built-noted` | `spectral-sequencer-research`, `o-tapestop-continuous-mode`, `wavetable-synthesis-o-prism`, `spatial-plugin-briefs`, `ml-plugin-briefs`, `concatenative-synthesis-plugin-briefs`, `glitch-effects/README`, `spectral-toolbox-synopses`, `i18n-zh-hans-localization`, `spatial-audio-per-grain-spatialization` |
| A technique doc whose guidance differs from the in-repo modules | `as-built-noted` | `microtonality-implementation-juce`, `granular-synthesis-2026-update`, `concatenative-synthesis-comprehensive`, `2d-scatter-plot` |
| A plan or brief where nothing shipped | `plan-unbuilt` | `generative-plugins-research-synthesis` |
| A record of a finished decision, upgrade or audit, with no replacement doc | `historical` | `framework-updates-2026-07`, `repo-modernization-audit-2026-09-21`, `glitch-effects/multi-effect-sequencer-reuse-audit` |
| Market or competitor data, or a dated corpus audit | `snapshot` | the market docs listed in the audit's Category 3; `coverage-audit` |
| Wrong across sections and not re-verified (D-12) | `stale` | assigned only when the claim-check finds it |
| Replaced by other docs | `superseded` | `microtonality-comprehensive-database` only |

Ownership is decided only by this file. Each git-tracked path under `research/` has exactly one row and one owning Plan; a cluster plan edits only the rows it owns whose Edit types is not `no-edit`, and never a hub, `research/README.md` or another plan's file. `orch` rows belong to the orchestrator (29-01 for the carry-over fixes, 29-24 for the wave close). Files that Phases 30-32 will create are not Phase 29's and have no row.

Columns. **Audit rows**: tags from `.planning/research/AUDIT-2026-11-17.md`: `C1` Category 1 (code), `C2:<topic>` Category 2 (facts now wrong; topics juce, lic, dep, surround, dorico, webview, micro, spatial, modules), `C3` Category 3 (pre-build plan), `C3:market` its market-snapshot list, `Cur` the Current list, `CL` the corpus-level section (coverage audit, missing or partial frontmatter, unindexed), `-` not named. **Lint E/W/I**: error / warn / info findings per doc in `29-LINT-START.json` (staleness included; `-` for READMEs and non-Markdown files, which the lint does not read). **Proposed status** and **Edit types**: from the 29-01 master table; codes are defined in 29-01-PLAN.md `<master_table>`.

| File | Cluster | Plan | Audit rows | Lint E/W/I | Proposed status | Edit types |
|---|---|---|---|---|---|---|
| `research/fft-artifact-prevention.md` | 1a | 29-02 | C1 | 3/4/0 | current | code, sup, fm, stamp |
| `research/fft-processing-best-practices.md` | 1a | 29-02 | C1 | 4/2/0 | current | code, fm, stamp |
| `research/spectral-sequencer-research.md` | 1a | 29-02 | C1, C3 | 3/2/0 | as-built-noted | code, fm, banner, asbuilt |
| `research/spectral-toolbox-synopses.md` | 1a | 29-02 | C3 | 0/2/0 | as-built-noted | fact, fm, banner, asbuilt |
| `research/delay-effects-comprehensive-guide.md` | 1b | 29-03 | C1 | 5/6/0 | current | code, fm, stamp |
| `research/dynamics-processing-compression-limiting.md` | 1b | 29-03 | C1 | 1/7/1 | current | code, fm, stamp |
| `research/parametric-eq-filter-design.md` | 1b | 29-03 | C1 | 1/13/0 | current | code, trap, fm, stamp |
| `research/custom-fft-implementations.md` | 1c | 29-04 | Cur | 0/2/0 | current | fm, stamp |
| `research/dsp-click-prevention-debugging.md` | 1c | 29-04 | C1 | 1/3/0 | current | sup, trap, fact, fm, stamp |
| `research/freeze-spectral-freeze-effects.md` | 1c | 29-04 | Cur | 0/4/1 | current | code, sup, fm, stamp |
| `research/reverb-comprehensive-research.md` | 1c | 29-04 | C1 | 2/2/0 | as-built-noted | code, ptr, fm, banner, asbuilt |
| `research/chorus-modulation-effects.md` | 1d | 29-05 | Cur | 0/2/0 | current | fm, stamp |
| `research/detuning-pitch-thickening.md` | 1d | 29-05 | Cur | 0/3/0 | current | code, fm, stamp |
| `research/spectral-transient-shaper-research.md` | 1d | 29-05 | Cur | 0/2/0 | current | fm, stamp |
| `research/tremolo-amplitude-modulation.md` | 1d | 29-05 | Cur | 0/2/0 | current | fm, stamp |
| `research/circuit-modeling-fundamentals.md` | 1e | 29-06 | Cur | 0/2/0 | current | fm, stamp |
| `research/gain-staging-metering-loudness-textbook-research.md` | 1e | 29-06 | Cur, CL | 0/1/0 | current | fm-new, stamp |
| `research/glitch-effects/README.md` | 1e | 29-06 | C3 | - | as-built-noted | fact, fm, banner, asbuilt |
| `research/glitch-effects/degradation-dsp-deep-dive.md` | 1e | 29-06 | Cur | 0/1/0 | current | fm, stamp |
| `research/glitch-effects/multi-effect-sequencer-reuse-audit.md` | 1e | 29-06 | C3 | 0/1/0 | historical | fm, banner, asbuilt |
| `research/glitch-effects/spectral-glitch-datamosh.md` | 1e | 29-06 | Cur | 0/1/0 | current | fm, stamp |
| `research/o-tapestop-continuous-mode.md` | 1e | 29-06 | C3, CL | 0/1/0 | as-built-noted | fm-new, banner, asbuilt |
| `research/stutter-effects/README.md` | 1f | 29-07 | Cur, CL | - | current | fm-new |
| `research/stutter-effects/path-a-granular-stutter-engine.md` | 1f | 29-07 | Cur | 0/2/0 | current | fm, stamp |
| `research/stutter-effects/path-b-beat-repeater.md` | 1f | 29-07 | Cur | 0/5/0 | current | sup, fm, stamp |
| `research/stutter-effects/path-c-playhead-modulator.md` | 1f | 29-07 | Cur | 0/6/0 | current | sup, fm, stamp |
| `research/stutter-effects/stutter-effects-research-findings.md` | 1f | 29-07 | Cur | 3/2/0 | current | fact, fm, stamp |
| `research/O-Contrabass-bass-waveguide-stability.md` | 2a | 29-08 | C1, CL | 1/7/0 | as-built-noted | ptr, sup, fact, fm, banner, asbuilt |
| `research/O-Contrabass-body-acoustics.md` | 2a | 29-08 | C1, C2:juce | 1/8/0 | as-built-noted | code, fact, fm, banner, asbuilt |
| `research/flute-waveguide-juce8-implementation.md` | 2a | 29-08 | C1 | 1/6/0 | as-built-noted | code, ptr, fm, banner, asbuilt |
| `research/bass-synthesis.md` | 2b | 29-09 | C1 | 1/4/0 | current | code, fm, stamp |
| `research/fm-phase-modulation-synthesis-o-simplefm.md` | 2b | 29-09 | C1 | 1/4/0 | as-built-noted | ptr, code, fm, banner, asbuilt |
| `research/mallet-percussion-physical-modeling.md` | 2b | 29-09 | C1 | 1/3/0 | current | code, fm, stamp |
| `research/physical-modeling-commercial-analog-modeling-ml-approaches.md` | 2b | 29-09 | C1 | 2/3/0 | current | code, fm, stamp |
| `research/wavetable-synthesis-3d-geometry-prototypes/mesh-slice/contours.png` | 2c | 29-10 | - | - | n/a | no-edit |
| `research/wavetable-synthesis-3d-geometry-prototypes/mesh-slice/contours_torus.png` | 2c | 29-10 | - | - | n/a | no-edit |
| `research/wavetable-synthesis-3d-geometry-prototypes/mesh-slice/mesh_slice_wavetable.py` | 2c | 29-10 | - | - | n/a | no-edit |
| `research/wavetable-synthesis-3d-geometry-prototypes/mesh-slice/torusSDF_knot_128.png` | 2c | 29-10 | - | - | n/a | no-edit |
| `research/wavetable-synthesis-3d-geometry-prototypes/mesh-slice/twisted_star_d_128.png` | 2c | 29-10 | - | - | n/a | no-edit |
| `research/wavetable-synthesis-3d-geometry-prototypes/terrain-bench/alias-output.txt` | 2c | 29-10 | - | - | n/a | no-edit |
| `research/wavetable-synthesis-3d-geometry-prototypes/terrain-bench/alias.cpp` | 2c | 29-10 | - | - | n/a | no-edit |
| `research/wavetable-synthesis-3d-geometry-prototypes/terrain-bench/bench-output.txt` | 2c | 29-10 | - | - | n/a | no-edit |
| `research/wavetable-synthesis-3d-geometry-prototypes/terrain-bench/bench.cpp` | 2c | 29-10 | - | - | n/a | no-edit |
| `research/wavetable-synthesis-3d-geometry-prototypes/terrain-bench/kernels.h` | 2c | 29-10 | - | - | n/a | no-edit |
| `research/wavetable-synthesis-3d-geometry-prototypes/webgl-3d/terrain-canvas2d.png` | 2c | 29-10 | - | - | n/a | no-edit |
| `research/wavetable-synthesis-3d-geometry-prototypes/webgl-3d/terrain-proto.html` | 2c | 29-10 | - | - | n/a | no-edit |
| `research/wavetable-synthesis-3d-geometry-prototypes/webgl-3d/terrain-webgl2.png` | 2c | 29-10 | - | - | n/a | no-edit |
| `research/wavetable-synthesis-3d-geometry.md` | 2c | 29-10 | C2:juce, CL | 0/2/0 | as-built-noted | fm, fact, code, banner, asbuilt |
| `research/wavetable-synthesis-comprehensive.md` | 2c | 29-10 | C1 | 1/1/0 | current | trap, fm, stamp |
| `research/wavetable-synthesis-o-intonationpad.md` | 2c | 29-10 | C1 | 1/2/0 | as-built-noted | ptr, trap, fm, banner, asbuilt |
| `research/wavetable-synthesis-o-prism.md` | 2c | 29-10 | C3 | 0/1/0 | as-built-noted | fm, banner, asbuilt |
| `research/O-Bowed-acoustic-instrument-research.md` | 2d | 29-11 | Cur | 0/2/0 | current | fm, stamp |
| `research/O-Bowed-research-synthesis.md` | 2d | 29-11 | C2:modules | 0/2/0 | as-built-noted | fm, banner, asbuilt |
| `research/O-Contrabass-drone-and-subharmonics.md` | 2d | 29-11 | Cur | 0/2/0 | current | fm, stamp |
| `research/O-Contrabass-research-synthesis.md` | 2d | 29-11 | - | 0/2/0 | as-built-noted | fm, banner, asbuilt |
| `research/O-Reed-acoustic-properties-reed-instruments.md` | 2d | 29-11 | Cur | 0/2/0 | current | fm, stamp |
| `research/O-Reed-research-synthesis.md` | 2d | 29-11 | C2:modules | 0/2/0 | as-built-noted | fm, banner, asbuilt |
| `research/bow-string-friction-models.md` | 2d | 29-11 | C2:modules, CL | 0/1/0 | as-built-noted | fm-new, banner, asbuilt |
| `research/flute-physical-modeling-synthesis.md` | 2e | 29-12 | Cur | 0/2/0 | current | fm, stamp |
| `research/idiophone-partial-models.md` | 2e | 29-12 | Cur, CL | 0/2/0 | current | fm, stamp |
| `research/modal-synthesis-bells-academic-research.md` | 2e | 29-12 | Cur | 0/2/0 | current | fm, stamp |
| `research/multi-stage-decay-envelopes-comparison.md` | 2e | 29-12 | Cur | 0/2/0 | current | fm, stamp |
| `research/physical-modeling-research-agent-3-physical-modelling-optimization.md` | 2e | 29-12 | Cur | 0/2/0 | current | fm, stamp |
| `research/reed-physical-modeling-dsp.md` | 2e | 29-12 | Cur | 0/2/0 | current | fm, stamp |
| `research/2d-vowel-morph-xy-pad.md` | 2f | 29-13 | Cur | 0/2/0 | current | fm, stamp |
| `research/O-Formant-deep-research.md` | 2f | 29-13 | Cur | 0/2/0 | current | fm, stamp |
| `research/consonant-noise-synthesis.md` | 2f | 29-13 | Cur | 0/2/0 | current | fm, stamp |
| `research/glottal-pulse-modeling-deep-dive.md` | 2f | 29-13 | Cur | 0/2/0 | current | fm, stamp |
| `research/vocal-formant-synthesis.md` | 2f | 29-13 | Cur | 0/2/0 | current | fm, stamp |
| `research/voice-synthesis-realism.md` | 2f | 29-13 | CL | 0/1/0 | current | fm-new, stamp |
| `research/cross-platform-webview-best-practices.md` | 3a | 29-14 | C2:juce, C2:webview | 0/2/0 | current | web, trap, fact, fm, stamp |
| `research/webgl-spectrogram-patterns.md` | 3a | 29-14 | C2:juce, C2:webview | 0/2/0 | current | web, fact, fm, stamp |
| `research/coverage-audit.md` | 3b | 29-15 | CL | 4/1/0 | snapshot | code, fm, banner, asbuilt |
| `research/framework-updates-2026-07.md` | 3b | 29-15 | C2:juce, C3, CL | 1/3/0 | historical | fm-new, sup, fact, banner, asbuilt |
| `research/i18n-zh-hans-localization.md` | 3b | 29-15 | C3, CL | 0/1/0 | as-built-noted | fm, banner, asbuilt |
| `research/licensing-distribution.md` | 3b | 29-15 | C2:lic | 0/1/0 | current | lic, fm, stamp |
| `research/plugin-development-without-juce.md` | 3b | 29-15 | C2:juce, C2:lic | 0/2/0 | current | lic, fact, fm, stamp |
| `research/repo-modernization-audit-2026-09-21.md` | 3b | 29-15 | C3, CL | 1/1/0 | historical | fact, fm, banner, asbuilt |
| `research/juce8-multichannel-spatial-audio.md` | 4a | 29-16 | C2:surround | 0/1/0 | current | spat, trap, fact, fm, stamp |
| `research/logic-pro-multichannel-octaphonic-dbap.md` | 4a | 29-16 | C2:surround | 0/1/0 | as-built-noted | spat, trap, fm, banner, asbuilt |
| `research/microtonal-dorico-integration.md` | 4a | 29-16 | C2:juce, C2:dorico | 1/2/0 | current | spat, trap, fact, fm, stamp |
| `research/sound-spatialization-algorithms.md` | 4a | 29-16 | C2:surround | 0/1/0 | current | spat, fm, stamp |
| `research/spatial-plugin-briefs.md` | 4a | 29-16 | C3 | 0/1/0 | as-built-noted | fm, banner, asbuilt |
| `research/saf-juce-integration-guide.md` | 4b | 29-17 | C2:lic | 0/2/1 | current | lic, sup, fact, fm, stamp |
| `research/spatial-audio-per-grain-spatialization.md` | 4b | 29-17 | C2:lic, C2:spatial | 0/5/0 | as-built-noted | lic, code, fm, banner, asbuilt |
| `research/spatial-audio-plugins-market-research.md` | 4b | 29-17 | C2:lic, C3:market | 0/1/0 | snapshot | lic, fm, banner, asbuilt |
| `research/spatial-granular-synthesis-research.md` | 4b | 29-17 | C2:spatial | 0/1/0 | as-built-noted | fm, banner, asbuilt |
| `research/ambisonics-binaural-decoding-deep-dive.md` | 4c | 29-18 | Cur | 1/3/0 | current | code, fm, stamp |
| `research/ambisonics-encoding-deep-dive.md` | 4c | 29-18 | Cur | 0/1/0 | current | fact, fm, stamp |
| `research/microtonality-commercial-performance.md` | 4d | 29-19 | C3:market | 0/2/0 | snapshot | seealso, fm, banner, asbuilt |
| `research/microtonality-comprehensive-database.md` | 4d | 29-19 | C2:micro | 0/2/0 | superseded | dedupe, sup, fm, banner, asbuilt |
| `research/microtonality-implementation-juce.md` | 4d | 29-19 | C2:micro | 0/8/0 | as-built-noted | code, ptr, seealso, fm, banner, asbuilt |
| `research/microtonality-theory-formats.md` | 4d | 29-19 | Cur | 0/2/0 | current | seealso, fm, stamp |
| `research/ml-inference-frameworks-audio-plugins.md` | 5a | 29-20 | C2:dep | 0/1/0 | current | ml, fm, stamp |
| `research/ml-integration-juce-plugins.md` | 5a | 29-20 | C2:dep | 0/1/2 | current | ml, fm, stamp |
| `research/ml-plugin-briefs.md` | 5a | 29-20 | C3 | 0/1/0 | as-built-noted | fm, banner, asbuilt |
| `research/o-texture-custom-vae-architecture.md` | 5a | 29-20 | C2:dep | 0/1/0 | as-built-noted | ml, fm, banner, asbuilt |
| `research/umap-dimensionality-reduction-audio-plugins.md` | 5a | 29-20 | C2:dep | 0/3/0 | current | ml, fm, stamp |
| `research/2d-scatter-plot-concatenative-synthesis.md` | 5b | 29-21 | C3 | 0/2/0 | as-built-noted | fm, banner, asbuilt |
| `research/concatenative-synthesis-comprehensive.md` | 5b | 29-21 | C3 | 0/1/0 | as-built-noted | fm, banner, asbuilt |
| `research/concatenative-synthesis-plugin-briefs.md` | 5b | 29-21 | C3 | 0/1/0 | as-built-noted | fm, banner, asbuilt |
| `research/flucoma-core-integration-research.md` | 5b | 29-21 | C2:lic, C2:dep | 0/1/0 | current | lic, ml, fm, stamp |
| `research/neural-audio-synthesis-technologies.md` | 5b | 29-21 | - | 0/1/0 | current | fm, stamp |
| `research/generative-audio-algorithms-reference.md` | 5c | 29-22 | Cur | 0/3/0 | current | code, fm, stamp |
| `research/generative-plugins-research-synthesis.md` | 5c | 29-22 | C3 | 1/2/0 | plan-unbuilt | fact, fm, banner, asbuilt |
| `research/granular-synthesis-2026-update.md` | 5c | 29-22 | C3, CL | 0/1/0 | as-built-noted | fm-new, banner, asbuilt |
| `research/granular-synthesis-state-of-the-art.md` | 5c | 29-22 | C3:market | 0/2/0 | current | asof, sup, fm, stamp |
| `research/O-Bowed-market-research.md` | 6 | 29-23 | C3:market, CL | 0/1/0 | snapshot | fm-new, banner, asbuilt |
| `research/O-Detune-market-research.md` | 6 | 29-23 | C3:market | 0/2/0 | snapshot | fm, banner, asbuilt |
| `research/O-Formant-market-research.md` | 6 | 29-23 | C3:market, CL | 0/1/0 | snapshot | fm-new, banner, asbuilt |
| `research/O-Reed-market-research.md` | 6 | 29-23 | C3:market, CL | 0/1/0 | snapshot | fm-new, banner, asbuilt |
| `research/O-Wind-market-research.md` | 6 | 29-23 | C3:market, CL | 0/1/0 | snapshot | fm-new, banner, asbuilt |
| `research/concatenative-synthesis-market-research.md` | 6 | 29-23 | C3:market | 0/1/0 | snapshot | fm, banner, asbuilt |
| `research/gain-staging-plugin-market-research.md` | 6 | 29-23 | C3:market, CL | 0/1/0 | snapshot | fm-new, banner, asbuilt |
| `research/ml-ai-audio-plugins-2024-2026.md` | 6 | 29-23 | C3:market | 0/1/0 | snapshot | fm, banner, asbuilt |
| `research/serum-2-feature-breakdown-competitive-analysis.md` | 6 | 29-23 | C3:market, CL | 0/1/0 | snapshot | fm-new, banner, asbuilt |
| `research/README.md` | orch | orch | - | - | n/a (contract, no frontmatter) | rule rows (29-01) |
| `research/agpl-licensing-dependencies.md` | orch | orch | - | 0/0/0 | current | IN-03 (29-01) |
| `research/host-format-quirks.md` | orch | orch | - | 0/0/0 | current | no-edit |
| `research/juce8-realtime-safety-traps.md` | orch | orch | - | 0/0/8 | current | IN-08, sup (29-01) |

## Per-plan counts

Docs = owned rows whose Edit types is not `no-edit`. Hit rows = rows of `29-FACT-HITS.tsv` (D-32, at `8f348be1`) on those docs. Needs-fix = owned docs whose frontmatter `status` is `needs-fix` at the freeze sha.

| Plan | Cluster | Docs | Hit rows | Needs-fix docs |
|---|---|---|---|---|
| 29-02 | 1a | 4 | 4 | 3 |
| 29-03 | 1b | 3 | 3 | 3 |
| 29-04 | 1c | 4 | 4 | 2 |
| 29-05 | 1d | 4 | 4 | 0 |
| 29-06 | 1e | 7 | 5 | 0 |
| 29-07 | 1f | 5 | 4 | 0 |
| 29-08 | 2a | 3 | 4 | 3 |
| 29-09 | 2b | 4 | 4 | 4 |
| 29-10 | 2c | 4 | 1 | 2 |
| 29-11 | 2d | 7 | 9 | 0 |
| 29-12 | 2e | 6 | 6 | 0 |
| 29-13 | 2f | 6 | 5 | 0 |
| 29-14 | 3a | 2 | 7 | 0 |
| 29-15 | 3b | 6 | 139 | 0 |
| 29-16 | 4a | 5 | 10 | 0 |
| 29-17 | 4b | 4 | 3 | 0 |
| 29-18 | 4c | 2 | 1 | 0 |
| 29-19 | 4d | 4 | 4 | 0 |
| 29-20 | 5a | 5 | 3 | 0 |
| 29-21 | 5b | 5 | 3 | 0 |
| 29-22 | 5c | 4 | 3 | 0 |
| 29-23 | 6 | 9 | 5 | 0 |
| orch | orch | 3 | 0 | 0 |
| total | | 106 | 231 | 17 |

Cluster plans 29-02..29-23 run in parallel (wave 2); 29-24 closes the wave (D-39).
