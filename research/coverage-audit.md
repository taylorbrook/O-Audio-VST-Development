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
| Source (path@sha) | Promoted doc |
|-------------------|--------------|
| modules/synthesis/grain-engine/README.md@0c90353905f2 | [grain-engine-module-as-built](grain-engine-module-as-built.md) |
| plugins/O-Freeze/.planning/improvements/spectral-diffusion-freeze/RESEARCH.md@0c90353905f2 | [spectral-diffusion-freeze](spectral-diffusion-freeze.md) |
| plugins/O-GrainScatter/.planning/improvements/adaptive-grain-length/RESEARCH.md@0c90353905f2 | [adaptive-grain-length-extrema-sampling](adaptive-grain-length-extrema-sampling.md) |
| plugins/O-GrainScatter/.planning/improvements/band-limited-reader/RESEARCH.md@0c90353905f2 | [band-limited-grain-reader-mipmap-polyphase](band-limited-grain-reader-mipmap-polyphase.md) |
| plugins/O-Granulator/.planning/research/ARCHITECTURE.md@0c90353905f2 | [polyphonic-granular-instrument-design](polyphonic-granular-instrument-design.md) |
| plugins/O-Octagon/.planning/improvements/motion-engine/RESEARCH.md@0c90353905f2 | [generative-spatial-trajectories](generative-spatial-trajectories.md) |
| plugins/O-simpleGrain/.planning/improvements/audio-rate-pulsar-grain-mode/RESEARCH.md@0c90353905f2 | [audio-rate-pulsar-grains](audio-rate-pulsar-grains.md) |
<!-- END GENERATED: promoted-from -->

## Docs by domain and status

<!-- BEGIN GENERATED: domain-status -->
| Domain | current | needs-fix | as-built-noted | plan-unbuilt | stale | historical | snapshot | superseded | Total |
|--------|---------|-----------|----------------|--------------|-------|------------|----------|------------|-------|
| dsp | 55 | 0 | 25 | 1 | 0 | 1 | 0 | 1 | 83 |
| ui | 2 | 0 | 2 | 0 | 0 | 0 | 0 | 0 | 4 |
| architecture | 3 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 3 |
| tooling | 1 | 0 | 0 | 0 | 0 | 2 | 0 | 0 | 3 |
| market-research | 0 | 0 | 3 | 0 | 0 | 0 | 10 | 0 | 13 |
| ml | 4 | 0 | 2 | 0 | 0 | 0 | 1 | 0 | 7 |
| spatial-audio | 5 | 0 | 3 | 0 | 1 | 0 | 0 | 0 | 9 |
| cross-platform | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| licensing | 2 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 2 |
| ci | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 |
| testing | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 |
| i18n | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 |
| accessibility | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 |
| host-quirks | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 |
| Total | 77 | 0 | 35 | 1 | 1 | 3 | 11 | 1 | 129 |
<!-- END GENERATED: domain-status -->

## Docs and their plugins

<!-- BEGIN GENERATED: doc-plugins -->
| Doc | Status | Plugins |
|-----|--------|---------|
| [2d-scatter-plot-concatenative-synthesis](2d-scatter-plot-concatenative-synthesis.md) | as-built-noted | O-TextureForge, O-GrainScatter |
| [2d-vowel-morph-xy-pad](2d-vowel-morph-xy-pad.md) | current | O-Formant |
| [O-Bowed-acoustic-instrument-research](O-Bowed-acoustic-instrument-research.md) | current | O-Bowed |
| [O-Bowed-market-research](O-Bowed-market-research.md) | snapshot | O-Bowed |
| [O-Bowed-research-synthesis](O-Bowed-research-synthesis.md) | as-built-noted | O-Bowed |
| [O-Contrabass-bass-waveguide-stability](O-Contrabass-bass-waveguide-stability.md) | as-built-noted | O-Contrabass |
| [O-Contrabass-body-acoustics](O-Contrabass-body-acoustics.md) | as-built-noted | O-Contrabass |
| [O-Contrabass-drone-and-subharmonics](O-Contrabass-drone-and-subharmonics.md) | as-built-noted | O-Contrabass |
| [O-Contrabass-research-synthesis](O-Contrabass-research-synthesis.md) | as-built-noted | O-Contrabass |
| [O-Detune-market-research](O-Detune-market-research.md) | snapshot | O-Detune |
| [O-Formant-deep-research](O-Formant-deep-research.md) | as-built-noted | O-Formant |
| [O-Formant-market-research](O-Formant-market-research.md) | snapshot | O-Formant |
| [O-Reed-acoustic-properties-reed-instruments](O-Reed-acoustic-properties-reed-instruments.md) | current | O-Reed |
| [O-Reed-market-research](O-Reed-market-research.md) | snapshot | O-Reed |
| [O-Reed-research-synthesis](O-Reed-research-synthesis.md) | as-built-noted | O-Reed |
| [O-Wind-market-research](O-Wind-market-research.md) | snapshot | O-Wind |
| [accessibility-webview-editors](accessibility-webview-editors.md) | current | none |
| [adaptive-grain-length-extrema-sampling](adaptive-grain-length-extrema-sampling.md) | current | O-GrainScatter |
| [additive-synthesis-partial-bank](additive-synthesis-partial-bank.md) | current | O-Bells, O-simpleAdditive |
| [agpl-licensing-dependencies](agpl-licensing-dependencies.md) | current | none |
| [ambisonics-binaural-decoding-deep-dive](ambisonics-binaural-decoding-deep-dive.md) | current | O-GrainScatter, O-simpleAmbisonics |
| [ambisonics-encoding-deep-dive](ambisonics-encoding-deep-dive.md) | current | O-GrainScatter, O-simpleAmbisonics |
| [analog-eq-modelling](analog-eq-modelling.md) | current | O-AnalogEQ, O-Marimba |
| [audio-rate-pulsar-grains](audio-rate-pulsar-grains.md) | current | O-simpleGrain |
| [band-limited-grain-reader-mipmap-polyphase](band-limited-grain-reader-mipmap-polyphase.md) | current | O-GrainScatter |
| [bass-synthesis](bass-synthesis.md) | current | none |
| [bow-string-friction-models](bow-string-friction-models.md) | as-built-noted | O-Bowed, O-Contrabass, O-simplePhysicalModelSynth |
| [chorus-modulation-effects](chorus-modulation-effects.md) | current | O-Chorus |
| [ci-signing-notarization](ci-signing-notarization.md) | current | O-Octagon, O-Strata, O-ParametricEQ |
| [circuit-modeling-fundamentals](circuit-modeling-fundamentals.md) | current | none |
| [concatenative-synthesis-comprehensive](concatenative-synthesis-comprehensive.md) | as-built-noted | O-TextureForge |
| [concatenative-synthesis-market-research](concatenative-synthesis-market-research.md) | snapshot | none |
| [concatenative-synthesis-plugin-briefs](concatenative-synthesis-plugin-briefs.md) | as-built-noted | O-TextureForge |
| [consonant-noise-synthesis](consonant-noise-synthesis.md) | current | O-Formant |
| [cross-platform-webview-best-practices](cross-platform-webview-best-practices.md) | current | none |
| [custom-fft-implementations](custom-fft-implementations.md) | current | none |
| [delay-effects-comprehensive-guide](delay-effects-comprehensive-guide.md) | current | none |
| [detuning-pitch-thickening](detuning-pitch-thickening.md) | current | O-Detune |
| [dsp-click-prevention-debugging](dsp-click-prevention-debugging.md) | current | none |
| [dynamics-processing-compression-limiting](dynamics-processing-compression-limiting.md) | current | none |
| [fft-artifact-prevention](fft-artifact-prevention.md) | current | none |
| [fft-processing-best-practices](fft-processing-best-practices.md) | current | none |
| [flucoma-core-integration-research](flucoma-core-integration-research.md) | current | O-TextureForge |
| [flute-physical-modeling-synthesis](flute-physical-modeling-synthesis.md) | current | O-Wind |
| [flute-waveguide-juce8-implementation](flute-waveguide-juce8-implementation.md) | as-built-noted | O-Wind |
| [fm-phase-modulation-synthesis-o-simplefm](fm-phase-modulation-synthesis-o-simplefm.md) | as-built-noted | O-simpleFM |
| [framework-updates-2026-07](framework-updates-2026-07.md) | historical | O-Texture, O-TextureForge |
| [freeze-spectral-freeze-effects](freeze-spectral-freeze-effects.md) | current | O-Freeze |
| [gain-staging-metering-loudness-textbook-research](gain-staging-metering-loudness-textbook-research.md) | current | O-Gain |
| [gain-staging-plugin-market-research](gain-staging-plugin-market-research.md) | snapshot | O-Gain |
| [generative-audio-algorithms-reference](generative-audio-algorithms-reference.md) | current | none |
| [generative-plugins-research-synthesis](generative-plugins-research-synthesis.md) | plan-unbuilt | none |
| [generative-spatial-trajectories](generative-spatial-trajectories.md) | current | O-Octagon, O-Orbit |
| [glitch-effects/degradation-dsp-deep-dive](glitch-effects/degradation-dsp-deep-dive.md) | current | O-Bitrot |
| [glitch-effects/multi-effect-sequencer-reuse-audit](glitch-effects/multi-effect-sequencer-reuse-audit.md) | historical | O-Polystutter, O-ReverseDelay, O-Freeze, O-Tapestop |
| [glitch-effects/spectral-glitch-datamosh](glitch-effects/spectral-glitch-datamosh.md) | current | none |
| [glottal-pulse-modeling-deep-dive](glottal-pulse-modeling-deep-dive.md) | current | O-Formant |
| [grain-engine-module-as-built](grain-engine-module-as-built.md) | current | O-Freeze, O-GrainScatter, O-Granulator, O-GranulatorInstrument, O-Polystutter, O-ReverseDelay, O-TextureForge, O-simpleGrain |
| [granular-synthesis-2026-update](granular-synthesis-2026-update.md) | as-built-noted | O-simpleGrain, O-TextureForge, O-GrainScatter, O-Freeze, O-Polystutter, O-ReverseDelay, O-Texture |
| [granular-synthesis-state-of-the-art](granular-synthesis-state-of-the-art.md) | current | none |
| [host-format-quirks](host-format-quirks.md) | current | none |
| [i18n-fr-localization](i18n-fr-localization.md) | current | O-GranulatorInstrument, O-simpleSubtractive, O-Prism, O-SpectralShaper, O-Marimba, O-Gain, O-AnalogEQ, O-Granulator, O-Strata, O-Octagon |
| [i18n-zh-hans-localization](i18n-zh-hans-localization.md) | as-built-noted | none |
| [idiophone-partial-models](idiophone-partial-models.md) | current | O-Bells |
| [juce8-multichannel-spatial-audio](juce8-multichannel-spatial-audio.md) | current | none |
| [juce8-realtime-safety-traps](juce8-realtime-safety-traps.md) | current | none |
| [juce9-clap-evaluation](juce9-clap-evaluation.md) | current | none |
| [karplus-strong-simple-physical-models](karplus-strong-simple-physical-models.md) | current | O-Bowed, O-simplePhysicalModelSynth |
| [licensing-distribution](licensing-distribution.md) | current | none |
| [linkwitz-riley-multiband-crossovers](linkwitz-riley-multiband-crossovers.md) | current | O-MultiBandCompressor, O-Bass, O-FreqPulse |
| [lofi-degradation-console-emulation](lofi-degradation-console-emulation.md) | current | O-Bitrot, O-Emulator |
| [logic-pro-multichannel-octaphonic-dbap](logic-pro-multichannel-octaphonic-dbap.md) | as-built-noted | O-Octagon |
| [mallet-percussion-physical-modeling](mallet-percussion-physical-modeling.md) | current | none |
| [metering-ballistics-true-peak](metering-ballistics-true-peak.md) | current | O-AnalogEQ, O-AnalogSaturation, O-Comp, O-Gain, O-Marimba, O-MultiBandCompressor, O-ParametricEQ |
| [microtonal-dorico-integration](microtonal-dorico-integration.md) | current | O-Bassoon, O-Bells, O-Bowed, O-Contrabass, O-Formant, O-GranulatorInstrument, O-IntonationPad, O-Lyrica, O-MicrotonalSampler, O-Prism, O-Reed, O-Strata, O-Wind |
| [microtonality-commercial-performance](microtonality-commercial-performance.md) | snapshot | none |
| [microtonality-comprehensive-database](microtonality-comprehensive-database.md) | superseded | none |
| [microtonality-implementation-juce](microtonality-implementation-juce.md) | as-built-noted | none |
| [microtonality-theory-formats](microtonality-theory-formats.md) | current | none |
| [mid-side-processing](mid-side-processing.md) | current | O-Bowed, O-Contrabass, O-Detune, O-Gain, O-MultiBandCompressor, O-Prism, O-Strata, O-Wind |
| [ml-ai-audio-plugins-2024-2026](ml-ai-audio-plugins-2024-2026.md) | snapshot | none |
| [ml-inference-frameworks-audio-plugins](ml-inference-frameworks-audio-plugins.md) | current | O-Texture |
| [ml-integration-juce-plugins](ml-integration-juce-plugins.md) | current | O-Texture |
| [ml-plugin-briefs](ml-plugin-briefs.md) | as-built-noted | O-Texture |
| [modal-synthesis-bells-academic-research](modal-synthesis-bells-academic-research.md) | current | O-Bells |
| [multi-stage-decay-envelopes-comparison](multi-stage-decay-envelopes-comparison.md) | current | O-Bells |
| [neural-audio-synthesis-technologies](neural-audio-synthesis-technologies.md) | current | O-Texture |
| [o-tapestop-continuous-mode](o-tapestop-continuous-mode.md) | as-built-noted | O-Tapestop |
| [o-texture-custom-vae-architecture](o-texture-custom-vae-architecture.md) | as-built-noted | O-Texture |
| [parametric-eq-filter-design](parametric-eq-filter-design.md) | current | none |
| [physical-modeling-commercial-analog-modeling-ml-approaches](physical-modeling-commercial-analog-modeling-ml-approaches.md) | current | none |
| [physical-modeling-research-agent-3-physical-modelling-optimization](physical-modeling-research-agent-3-physical-modelling-optimization.md) | current | none |
| [plugin-development-without-juce](plugin-development-without-juce.md) | current | none |
| [polyphonic-granular-instrument-design](polyphonic-granular-instrument-design.md) | current | O-Granulator, O-GranulatorInstrument |
| [preset-state-migration](preset-state-migration.md) | current | O-Bells, O-Bowed, O-Contrabass, O-Lyrica, O-SpectralShaper, O-Wind, O-Strata, O-Tapestop, O-ReverseDelay, O-DigiDelay, O-ParametricEQ, O-AnalogEQ, O-Polystutter, O-Formant, O-MultiBandCompressor, O-simpleAmbisonics, O-simplePhysicalModelSynth |
| [reed-physical-modeling-dsp](reed-physical-modeling-dsp.md) | as-built-noted | O-Reed |
| [repo-modernization-audit-2026-09-21](repo-modernization-audit-2026-09-21.md) | historical | none |
| [reverb-comprehensive-research](reverb-comprehensive-research.md) | as-built-noted | O-simpleReverb |
| [saf-juce-integration-guide](saf-juce-integration-guide.md) | stale | O-Orbit, O-GrainScatter |
| [sample-pad-drum-machine](sample-pad-drum-machine.md) | current | O-simpleDrumMachine |
| [sampler-beatmaker-design](sampler-beatmaker-design.md) | current | O-MicrotonalSampler, O-simpleBeatmaker, O-simpleSampler |
| [serum-2-feature-breakdown-competitive-analysis](serum-2-feature-breakdown-competitive-analysis.md) | snapshot | none |
| [sidechain-routing-and-detector-filtering](sidechain-routing-and-detector-filtering.md) | current | O-Comp, O-MultiBandCompressor |
| [sound-spatialization-algorithms](sound-spatialization-algorithms.md) | current | none |
| [spatial-audio-per-grain-spatialization](spatial-audio-per-grain-spatialization.md) | as-built-noted | O-GrainScatter |
| [spatial-audio-plugins-market-research](spatial-audio-plugins-market-research.md) | snapshot | none |
| [spatial-granular-synthesis-research](spatial-granular-synthesis-research.md) | as-built-noted | O-GrainScatter |
| [spatial-plugin-briefs](spatial-plugin-briefs.md) | as-built-noted | O-Orbit, O-Octagon |
| [spectral-diffusion-freeze](spectral-diffusion-freeze.md) | current | O-Freeze |
| [spectral-sequencer-research](spectral-sequencer-research.md) | as-built-noted | O-FreqPulse |
| [spectral-toolbox-synopses](spectral-toolbox-synopses.md) | as-built-noted | O-SpectralShaper, O-FreqPulse |
| [spectral-transient-shaper-research](spectral-transient-shaper-research.md) | as-built-noted | O-SpectralShaper |
| [stutter-effects/path-a-granular-stutter-engine](stutter-effects/path-a-granular-stutter-engine.md) | as-built-noted | O-GrainScatter |
| [stutter-effects/path-b-beat-repeater](stutter-effects/path-b-beat-repeater.md) | as-built-noted | O-Polystutter |
| [stutter-effects/path-c-playhead-modulator](stutter-effects/path-c-playhead-modulator.md) | as-built-noted | O-Tapestop |
| [stutter-effects/stutter-effects-research-findings](stutter-effects/stutter-effects-research-findings.md) | current | none |
| [subtractive-filters-zdf-svf](subtractive-filters-zdf-svf.md) | current | O-Prism, O-Strata, O-simpleSampler, O-simpleSubtractive |
| [test-gate-map](test-gate-map.md) | current | none |
| [tremolo-amplitude-modulation](tremolo-amplitude-modulation.md) | current | O-Tremolo |
| [umap-dimensionality-reduction-audio-plugins](umap-dimensionality-reduction-audio-plugins.md) | current | O-TextureForge |
| [virtual-analog-oscillators-polyblep](virtual-analog-oscillators-polyblep.md) | current | O-Prism, O-Strata, O-simpleSubtractive |
| [vocal-formant-synthesis](vocal-formant-synthesis.md) | current | O-Formant |
| [voice-allocation-rt-safe-stealing](voice-allocation-rt-safe-stealing.md) | current | O-Bassoon, O-Bells, O-Bowed, O-Contrabass, O-Formant, O-GranulatorInstrument, O-IntonationPad, O-Lyrica, O-Marimba, O-MicrotonalSampler, O-Prism, O-Reed, O-simpleAdditive, O-simpleFM, O-simpleGrain, O-simplePhysicalModelSynth, O-simpleSampler, O-simpleSubtractive, O-simpleWavetable, O-Strata, O-Wind |
| [voice-synthesis-realism](voice-synthesis-realism.md) | as-built-noted | O-Formant |
| [wavetable-synthesis-3d-geometry](wavetable-synthesis-3d-geometry.md) | as-built-noted | O-Prism |
| [wavetable-synthesis-comprehensive](wavetable-synthesis-comprehensive.md) | current | none |
| [wavetable-synthesis-o-intonationpad](wavetable-synthesis-o-intonationpad.md) | as-built-noted | O-IntonationPad |
| [wavetable-synthesis-o-prism](wavetable-synthesis-o-prism.md) | as-built-noted | O-Prism |
| [webgl-spectrogram-patterns](webgl-spectrogram-patterns.md) | current | none |
<!-- END GENERATED: doc-plugins -->
