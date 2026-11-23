---
title: "Research Coverage Audit"
created: 2026-03-07
domain: tooling
type: research
keywords:
  - coverage-audit
  - research-governance
  - gap-analysis
  - staleness-detection
  - domain-coverage
  - living-reference
summary: "Generated audit of research coverage: the research docs that list each registry plugin in their plugins field, the docs promoted from planning trees, doc counts by domain and status, and each doc's plugins. Regenerate or check it with generate-coverage-audit.py."
stages: [0]
agents: [research]
status: current
---

# Research Coverage Audit

This file maps every plugin in the registry to the research docs written about it. The sections between the generated markers are written by `.claude/scripts/generate-coverage-audit.py`; everything else is hand-written and survives regeneration unchanged.

<!-- BEGIN GENERATED: stamp -->
As of 2026-11-23 · plugins 50/50 mapped · docs 129
<!-- END GENERATED: stamp -->

## What counts as coverage

A doc covers a plugin only when the plugin's name is in the doc's `plugins:` frontmatter list, spelled exactly as in the registry. A mention in the body, a keyword, a row in a hub table or a `promoted_from` source never counts. Names match in full: a doc that lists O-Granulator does not cover O-GranulatorInstrument. This audit never counts itself.

## Method

- **Docs.** Every markdown file under `research/` except README.md files and this audit, the same set the resource index reads. A doc whose frontmatter cannot be parsed is named as skipped under the last table and counts for nothing.
- **Plugins.** The first cell of each `| O-` row under the Plugin Registry heading of `PLUGINS.md`, read on every run, duplicates dropped, in registry order.
- **Stamp.** The date, then mapped plugins over registry plugins, then the number of docs scanned. The date moves only when some other generated text changes, so a run over an unchanged corpus rewrites nothing. The stamp carries no commit sha.
- **Order.** Plugins in registry order; docs in byte order of their paths; domains and statuses in the order the frontmatter schema lists them.

## How to regenerate

```bash
python3 .claude/scripts/generate-coverage-audit.py          # rewrite the generated sections
python3 .claude/scripts/generate-coverage-audit.py --check  # exit 1 on drift or an unmapped plugin
```

`--check` ignores the stamp date. It exits 1 when a generated section differs from what the corpus produces now or when a plugin has no doc, and 2 on a setup error: no `PLUGINS.md`, no registry rows, or a section marker that is missing, repeated or out of order.

## History

The hand-kept audit of 2026-03-07 (23 plugins, 63 docs, the Plan 20-03 gap fill and a deprecated-API scan) was replaced by this generated file in Phase 33. That snapshot is in git at 237f52e9.

## Plugin coverage

<!-- BEGIN GENERATED: plugin-matrix -->
| Plugin | Docs (status) |
|--------|---------------|
| O-Bells | [additive-synthesis-partial-bank](additive-synthesis-partial-bank.md) (current), [idiophone-partial-models](idiophone-partial-models.md) (current), [microtonal-dorico-integration](microtonal-dorico-integration.md) (current), [modal-synthesis-bells-academic-research](modal-synthesis-bells-academic-research.md) (current), [multi-stage-decay-envelopes-comparison](multi-stage-decay-envelopes-comparison.md) (current), [preset-state-migration](preset-state-migration.md) (current), [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md) (current) |
| O-Tremolo | [tremolo-amplitude-modulation](tremolo-amplitude-modulation.md) (current) |
| O-AnalogSaturation | [metering-ballistics-true-peak](metering-ballistics-true-peak.md) (current) |
| O-Marimba | [analog-eq-modelling](analog-eq-modelling.md) (current), [i18n-fr-localization](i18n-fr-localization.md) (current), [metering-ballistics-true-peak](metering-ballistics-true-peak.md) (current), [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md) (current) |
| O-Comp | [metering-ballistics-true-peak](metering-ballistics-true-peak.md) (current), [sidechain-routing-and-detector-filtering](sidechain-routing-and-detector-filtering.md) (current) |
| O-AnalogEQ | [analog-eq-modelling](analog-eq-modelling.md) (current), [i18n-fr-localization](i18n-fr-localization.md) (current), [metering-ballistics-true-peak](metering-ballistics-true-peak.md) (current), [preset-state-migration](preset-state-migration.md) (current) |
| O-DigiDelay | [preset-state-migration](preset-state-migration.md) (current) |
| O-simpleReverb | [reverb-comprehensive-research](reverb-comprehensive-research.md) (as-built-noted) |
| O-Polystutter | [glitch-effects/multi-effect-sequencer-reuse-audit](glitch-effects/multi-effect-sequencer-reuse-audit.md) (historical), [grain-engine-module-as-built](grain-engine-module-as-built.md) (current), [granular-synthesis-2026-update](granular-synthesis-2026-update.md) (as-built-noted), [preset-state-migration](preset-state-migration.md) (current), [stutter-effects/path-b-beat-repeater](stutter-effects/path-b-beat-repeater.md) (as-built-noted) |
| O-Lyrica | [microtonal-dorico-integration](microtonal-dorico-integration.md) (current), [preset-state-migration](preset-state-migration.md) (current), [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md) (current) |
| O-MultiBandCompressor | [linkwitz-riley-multiband-crossovers](linkwitz-riley-multiband-crossovers.md) (current), [metering-ballistics-true-peak](metering-ballistics-true-peak.md) (current), [mid-side-processing](mid-side-processing.md) (current), [preset-state-migration](preset-state-migration.md) (current), [sidechain-routing-and-detector-filtering](sidechain-routing-and-detector-filtering.md) (current) |
| O-Bass | [linkwitz-riley-multiband-crossovers](linkwitz-riley-multiband-crossovers.md) (current) |
| O-IntonationPad | [microtonal-dorico-integration](microtonal-dorico-integration.md) (current), [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md) (current), [wavetable-synthesis-o-intonationpad](wavetable-synthesis-o-intonationpad.md) (as-built-noted) |
| O-Detune | [O-Detune-market-research](O-Detune-market-research.md) (snapshot), [detuning-pitch-thickening](detuning-pitch-thickening.md) (current), [mid-side-processing](mid-side-processing.md) (current) |
| O-Freeze | [freeze-spectral-freeze-effects](freeze-spectral-freeze-effects.md) (current), [glitch-effects/multi-effect-sequencer-reuse-audit](glitch-effects/multi-effect-sequencer-reuse-audit.md) (historical), [grain-engine-module-as-built](grain-engine-module-as-built.md) (current), [granular-synthesis-2026-update](granular-synthesis-2026-update.md) (as-built-noted), [spectral-diffusion-freeze](spectral-diffusion-freeze.md) (current) |
| O-FreqPulse | [linkwitz-riley-multiband-crossovers](linkwitz-riley-multiband-crossovers.md) (current), [spectral-sequencer-research](spectral-sequencer-research.md) (as-built-noted), [spectral-toolbox-synopses](spectral-toolbox-synopses.md) (as-built-noted) |
| O-SpectralShaper | [i18n-fr-localization](i18n-fr-localization.md) (current), [preset-state-migration](preset-state-migration.md) (current), [spectral-toolbox-synopses](spectral-toolbox-synopses.md) (as-built-noted), [spectral-transient-shaper-research](spectral-transient-shaper-research.md) (as-built-noted) |
| O-GrainScatter | [2d-scatter-plot-concatenative-synthesis](2d-scatter-plot-concatenative-synthesis.md) (as-built-noted), [adaptive-grain-length-extrema-sampling](adaptive-grain-length-extrema-sampling.md) (current), [ambisonics-binaural-decoding-deep-dive](ambisonics-binaural-decoding-deep-dive.md) (current), [ambisonics-encoding-deep-dive](ambisonics-encoding-deep-dive.md) (current), [band-limited-grain-reader-mipmap-polyphase](band-limited-grain-reader-mipmap-polyphase.md) (current), [grain-engine-module-as-built](grain-engine-module-as-built.md) (current), [granular-synthesis-2026-update](granular-synthesis-2026-update.md) (as-built-noted), [saf-juce-integration-guide](saf-juce-integration-guide.md) (stale), [spatial-audio-per-grain-spatialization](spatial-audio-per-grain-spatialization.md) (as-built-noted), [spatial-granular-synthesis-research](spatial-granular-synthesis-research.md) (as-built-noted), [stutter-effects/path-a-granular-stutter-engine](stutter-effects/path-a-granular-stutter-engine.md) (as-built-noted) |
| O-Chorus | [chorus-modulation-effects](chorus-modulation-effects.md) (current) |
| O-Orbit | [generative-spatial-trajectories](generative-spatial-trajectories.md) (current), [saf-juce-integration-guide](saf-juce-integration-guide.md) (stale), [spatial-plugin-briefs](spatial-plugin-briefs.md) (as-built-noted) |
| O-TextureForge | [2d-scatter-plot-concatenative-synthesis](2d-scatter-plot-concatenative-synthesis.md) (as-built-noted), [concatenative-synthesis-comprehensive](concatenative-synthesis-comprehensive.md) (as-built-noted), [concatenative-synthesis-plugin-briefs](concatenative-synthesis-plugin-briefs.md) (as-built-noted), [flucoma-core-integration-research](flucoma-core-integration-research.md) (current), [framework-updates-2026-07](framework-updates-2026-07.md) (historical), [grain-engine-module-as-built](grain-engine-module-as-built.md) (current), [granular-synthesis-2026-update](granular-synthesis-2026-update.md) (as-built-noted), [umap-dimensionality-reduction-audio-plugins](umap-dimensionality-reduction-audio-plugins.md) (current) |
| O-Texture | [framework-updates-2026-07](framework-updates-2026-07.md) (historical), [granular-synthesis-2026-update](granular-synthesis-2026-update.md) (as-built-noted), [ml-inference-frameworks-audio-plugins](ml-inference-frameworks-audio-plugins.md) (current), [ml-integration-juce-plugins](ml-integration-juce-plugins.md) (current), [ml-plugin-briefs](ml-plugin-briefs.md) (as-built-noted), [neural-audio-synthesis-technologies](neural-audio-synthesis-technologies.md) (current), [o-texture-custom-vae-architecture](o-texture-custom-vae-architecture.md) (as-built-noted) |
| O-Prism | [i18n-fr-localization](i18n-fr-localization.md) (current), [microtonal-dorico-integration](microtonal-dorico-integration.md) (current), [mid-side-processing](mid-side-processing.md) (current), [subtractive-filters-zdf-svf](subtractive-filters-zdf-svf.md) (current), [virtual-analog-oscillators-polyblep](virtual-analog-oscillators-polyblep.md) (current), [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md) (current), [wavetable-synthesis-3d-geometry](wavetable-synthesis-3d-geometry.md) (as-built-noted), [wavetable-synthesis-o-prism](wavetable-synthesis-o-prism.md) (as-built-noted) |
| O-Strata | [ci-signing-notarization](ci-signing-notarization.md) (current), [i18n-fr-localization](i18n-fr-localization.md) (current), [microtonal-dorico-integration](microtonal-dorico-integration.md) (current), [mid-side-processing](mid-side-processing.md) (current), [preset-state-migration](preset-state-migration.md) (current), [subtractive-filters-zdf-svf](subtractive-filters-zdf-svf.md) (current), [virtual-analog-oscillators-polyblep](virtual-analog-oscillators-polyblep.md) (current), [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md) (current) |
| O-Gain | [gain-staging-metering-loudness-textbook-research](gain-staging-metering-loudness-textbook-research.md) (current), [gain-staging-plugin-market-research](gain-staging-plugin-market-research.md) (snapshot), [i18n-fr-localization](i18n-fr-localization.md) (current), [metering-ballistics-true-peak](metering-ballistics-true-peak.md) (current), [mid-side-processing](mid-side-processing.md) (current) |
| O-Formant | [2d-vowel-morph-xy-pad](2d-vowel-morph-xy-pad.md) (current), [O-Formant-deep-research](O-Formant-deep-research.md) (as-built-noted), [O-Formant-market-research](O-Formant-market-research.md) (snapshot), [consonant-noise-synthesis](consonant-noise-synthesis.md) (current), [glottal-pulse-modeling-deep-dive](glottal-pulse-modeling-deep-dive.md) (current), [microtonal-dorico-integration](microtonal-dorico-integration.md) (current), [preset-state-migration](preset-state-migration.md) (current), [vocal-formant-synthesis](vocal-formant-synthesis.md) (current), [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md) (current), [voice-synthesis-realism](voice-synthesis-realism.md) (as-built-noted) |
| O-Bowed | [O-Bowed-acoustic-instrument-research](O-Bowed-acoustic-instrument-research.md) (current), [O-Bowed-market-research](O-Bowed-market-research.md) (snapshot), [O-Bowed-research-synthesis](O-Bowed-research-synthesis.md) (as-built-noted), [bow-string-friction-models](bow-string-friction-models.md) (as-built-noted), [karplus-strong-simple-physical-models](karplus-strong-simple-physical-models.md) (current), [microtonal-dorico-integration](microtonal-dorico-integration.md) (current), [mid-side-processing](mid-side-processing.md) (current), [preset-state-migration](preset-state-migration.md) (current), [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md) (current) |
| O-Reed | [O-Reed-acoustic-properties-reed-instruments](O-Reed-acoustic-properties-reed-instruments.md) (current), [O-Reed-market-research](O-Reed-market-research.md) (snapshot), [O-Reed-research-synthesis](O-Reed-research-synthesis.md) (as-built-noted), [microtonal-dorico-integration](microtonal-dorico-integration.md) (current), [reed-physical-modeling-dsp](reed-physical-modeling-dsp.md) (as-built-noted), [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md) (current) |
| O-Wind | [O-Wind-market-research](O-Wind-market-research.md) (snapshot), [flute-physical-modeling-synthesis](flute-physical-modeling-synthesis.md) (current), [flute-waveguide-juce8-implementation](flute-waveguide-juce8-implementation.md) (as-built-noted), [microtonal-dorico-integration](microtonal-dorico-integration.md) (current), [mid-side-processing](mid-side-processing.md) (current), [preset-state-migration](preset-state-migration.md) (current), [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md) (current) |
| O-Contrabass | [O-Contrabass-bass-waveguide-stability](O-Contrabass-bass-waveguide-stability.md) (as-built-noted), [O-Contrabass-body-acoustics](O-Contrabass-body-acoustics.md) (as-built-noted), [O-Contrabass-drone-and-subharmonics](O-Contrabass-drone-and-subharmonics.md) (as-built-noted), [O-Contrabass-research-synthesis](O-Contrabass-research-synthesis.md) (as-built-noted), [bow-string-friction-models](bow-string-friction-models.md) (as-built-noted), [microtonal-dorico-integration](microtonal-dorico-integration.md) (current), [mid-side-processing](mid-side-processing.md) (current), [preset-state-migration](preset-state-migration.md) (current), [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md) (current) |
| O-Bassoon | [microtonal-dorico-integration](microtonal-dorico-integration.md) (current), [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md) (current) |
| O-MicrotonalSampler | [microtonal-dorico-integration](microtonal-dorico-integration.md) (current), [sampler-beatmaker-design](sampler-beatmaker-design.md) (current), [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md) (current) |
| O-simpleFM | [fm-phase-modulation-synthesis-o-simplefm](fm-phase-modulation-synthesis-o-simplefm.md) (as-built-noted), [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md) (current) |
| O-simpleAdditive | [additive-synthesis-partial-bank](additive-synthesis-partial-bank.md) (current), [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md) (current) |
| O-simpleWavetable | [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md) (current) |
| O-simpleGrain | [audio-rate-pulsar-grains](audio-rate-pulsar-grains.md) (current), [grain-engine-module-as-built](grain-engine-module-as-built.md) (current), [granular-synthesis-2026-update](granular-synthesis-2026-update.md) (as-built-noted), [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md) (current) |
| O-simpleSubtractive | [i18n-fr-localization](i18n-fr-localization.md) (current), [subtractive-filters-zdf-svf](subtractive-filters-zdf-svf.md) (current), [virtual-analog-oscillators-polyblep](virtual-analog-oscillators-polyblep.md) (current), [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md) (current) |
| O-simpleSampler | [sampler-beatmaker-design](sampler-beatmaker-design.md) (current), [subtractive-filters-zdf-svf](subtractive-filters-zdf-svf.md) (current), [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md) (current) |
| O-simpleBeatmaker | [sampler-beatmaker-design](sampler-beatmaker-design.md) (current) |
| O-simpleDrumMachine | [sample-pad-drum-machine](sample-pad-drum-machine.md) (current) |
| O-simplePhysicalModelSynth | [bow-string-friction-models](bow-string-friction-models.md) (as-built-noted), [karplus-strong-simple-physical-models](karplus-strong-simple-physical-models.md) (current), [preset-state-migration](preset-state-migration.md) (current), [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md) (current) |
| O-simpleAmbisonics | [ambisonics-binaural-decoding-deep-dive](ambisonics-binaural-decoding-deep-dive.md) (current), [ambisonics-encoding-deep-dive](ambisonics-encoding-deep-dive.md) (current), [preset-state-migration](preset-state-migration.md) (current) |
| O-ReverseDelay | [glitch-effects/multi-effect-sequencer-reuse-audit](glitch-effects/multi-effect-sequencer-reuse-audit.md) (historical), [grain-engine-module-as-built](grain-engine-module-as-built.md) (current), [granular-synthesis-2026-update](granular-synthesis-2026-update.md) (as-built-noted), [preset-state-migration](preset-state-migration.md) (current) |
| O-Octagon | [ci-signing-notarization](ci-signing-notarization.md) (current), [generative-spatial-trajectories](generative-spatial-trajectories.md) (current), [i18n-fr-localization](i18n-fr-localization.md) (current), [logic-pro-multichannel-octaphonic-dbap](logic-pro-multichannel-octaphonic-dbap.md) (as-built-noted), [spatial-plugin-briefs](spatial-plugin-briefs.md) (as-built-noted) |
| O-Bitrot | [glitch-effects/degradation-dsp-deep-dive](glitch-effects/degradation-dsp-deep-dive.md) (current), [lofi-degradation-console-emulation](lofi-degradation-console-emulation.md) (current) |
| O-Tapestop | [glitch-effects/multi-effect-sequencer-reuse-audit](glitch-effects/multi-effect-sequencer-reuse-audit.md) (historical), [o-tapestop-continuous-mode](o-tapestop-continuous-mode.md) (as-built-noted), [preset-state-migration](preset-state-migration.md) (current), [stutter-effects/path-c-playhead-modulator](stutter-effects/path-c-playhead-modulator.md) (as-built-noted) |
| O-Emulator | [lofi-degradation-console-emulation](lofi-degradation-console-emulation.md) (current) |
| O-Granulator | [grain-engine-module-as-built](grain-engine-module-as-built.md) (current), [i18n-fr-localization](i18n-fr-localization.md) (current), [polyphonic-granular-instrument-design](polyphonic-granular-instrument-design.md) (current) |
| O-GranulatorInstrument | [grain-engine-module-as-built](grain-engine-module-as-built.md) (current), [i18n-fr-localization](i18n-fr-localization.md) (current), [microtonal-dorico-integration](microtonal-dorico-integration.md) (current), [polyphonic-granular-instrument-design](polyphonic-granular-instrument-design.md) (current), [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md) (current) |
| O-ParametricEQ | [ci-signing-notarization](ci-signing-notarization.md) (current), [metering-ballistics-true-peak](metering-ballistics-true-peak.md) (current), [preset-state-migration](preset-state-migration.md) (current) |
<!-- END GENERATED: plugin-matrix -->

## Promoted docs

<!-- BEGIN GENERATED: promoted-from -->
<!-- END GENERATED: promoted-from -->

## Docs by domain and status

<!-- BEGIN GENERATED: domain-status -->
<!-- END GENERATED: domain-status -->

## Docs and their plugins

<!-- BEGIN GENERATED: doc-plugins -->
<!-- END GENERATED: doc-plugins -->
