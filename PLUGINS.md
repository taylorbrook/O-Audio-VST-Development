# PLUGIN REGISTRY

## State Legend

- **💡 Ideated** - Creative brief exists, no implementation
- **💡 Ideated (Draft Params)** - Creative brief + draft parameters, ready for parallel workflow
- **🚧 Stage N** - In development (specific stage number)
- **✅ Working** - Completed Stage 6, not installed
- **📦 Installed** - Deployed to system folders
- **🐛 Has Issues** - Known problems (combines with other states)
- **🗑️ Archived** - Deprecated

## State Machine Rules

- If status is 🚧: ONLY plugin-workflow can modify (use `/continue` to resume)
- plugin-improve blocks if status is 🚧 (must complete workflow first)

## Build Management

- All plugin builds managed by `build-automation` skill
- Build logs: `logs/[PluginName]/build_TIMESTAMP.log`
- Installed plugins: `~/Library/Audio/Plug-Ins/VST3/` and `~/Library/Audio/Plug-Ins/Components/`

## Plugin Registry

Ouaricon Plugins:
| Plugin Name | Status | Version | Type | Last Updated |
|-------------|--------|---------|------|--------------|
| O-Bells | 📦 Installed | 4.10.1 | Synth (Physical Modeling Bells) | 2026-12-23 |
| O-Tremolo | 📦 Installed | 1.12.1 | Audio Effect (Tremolo) | 2026-12-23 |
| O-AnalogSaturation | 📦 Installed | 2.0.5 | Audio Effect (Saturation) | 2026-12-22 |
| O-Marimba | 📦 Installed | 1.17.0 | Synth (Physical Model) | 2026-12-23 |
| O-Comp | 📦 Installed | 1.12.0 | Audio Effect (Compressor) | 2026-12-22 |
| O-AnalogEQ | 📦 Installed | 1.6.0 | Audio Effect (EQ) | 2026-12-22 |
| O-DigiDelay | 📦 Installed | 1.9.6 | Audio Effect (Delay) | 2026-12-22 |
| O-simpleReverb | 📦 Installed | 3.0.2 | Audio Effect (Reverb) | 2026-12-11 |
| O-Polystutter | 📦 Installed | 1.19.2 | Audio Effect (Beat Repeater) | 2026-12-11 | **Packaged:** [O-Polystutter-OuariconAudio.pkg](plugins/O-Polystutter/dist/) (4.5 MB, Signed, v1.12.4 — repackage pending) |
| O-Lyrica | 📦 Installed | 2.6.10 | Synth (Physical Modeling Harp) | 2026-12-11 |
| O-MultiBandCompressor | 📦 Installed | 1.16.0 | Audio Effect (Dynamics) | 2026-12-22 |
| O-Bass | 📦 Installed | 1.10.0 | Audio Effect (Bass Enhancer) | 2026-12-22 |
| O-IntonationPad | 📦 Installed | 2.12.0 | Synth (Wavetable Pad) | 2026-12-22 |
| O-Detune | 📦 Installed | 1.11.0 | Audio Effect (Detuning) | 2026-12-22 |
| O-Freeze | 📦 Installed | 2.9.3 | Audio Effect (Granular + Spectral Freeze) | 2026-12-11 |
| O-FreqPulse | 📦 Installed | 1.20.2 | Audio Effect (Spectral Sequencer) | 2026-10-19 |
| O-SpectralShaper | 📦 Installed | 1.10.4 | Audio Effect (Spectral Transient Shaper) | 2026-12-11 |
| O-GrainScatter | 📦 Installed | 3.6.1 | Audio Effect (Granular Stutter Engine) | 2026-12-11 |
| O-Chorus | 📦 Installed | 1.10.4 | Audio Effect (Chorus) | 2026-12-11 |
| O-Orbit | 📦 Installed | 1.5.0 | Audio Effect (Spatial Orbiter) | 2026-12-22 |
| O-TextureForge | 📦 Installed | 1.11.0 | Instrument (Concatenative Synth) | 2026-12-23 |
| O-Texture | 📦 Installed | 0.7.0 | Instrument/Effect (Neural Texture Synth) | 2026-12-22 |
| O-Prism | 📦 Installed | 1.32.0 | Synth (Microtonal Wavetable) | 2026-12-22 |
| O-Strata | 📦 Installed — **installed locally, not published** (no tag; `/publish` is a separate decision). **v1.2.0 (2026-12-22): voice fixes** — bend seeded at note-on, glide from the previous note, free-running LFOs steady across MIDI events, Bandlimited follows pitch mod and Sync/Window/Bend (FM not covered), 2 ms steal tail, 5 ms automation ramps, wheel keeps Note Expression tuning; factory presets bit-identical; voice-gate 78/78 (1.1.6 fails 49), auval + pluginval 10 pass; not yet listened to. **v1.1.5 (2026-11-25): RT defects** — distortion oversampler + delay/reverb dry FIFOs chunked to the prepared block (oversized block segfaulted / lost dry), dry/wet mixed in the oversampled domain (default DryWetMixer ignored setWetLatency; IIR phase combs a base-rate dry delay), alloc-free voice steal (`StrataSynthesiser.h`), latency rounded; gates fxblock/drywet/steal + negative controls, pluginval 5 + auval pass; `--gate all` 170/173 — H9 red, pre-existing at 1.1.4. **v1.1.0 (2026-09-26): UI pass (260924-nho Phase C, ported from O-Prism v1.30.0)** — 39-token palette (0 hex left in CSS), AA text (below-AA 270/683 → 73/683, 0 on active controls), 9px floor (58 → 0), bundled EB Garamond, 81 keyboard/ARIA knobs; labels / layout 607/0 / tips 3215 / check-i18n pass, shell diff 0 px vs O-Prism v1.30.0, auval pass; no DSP/param/state change; DAW hands-on pending. Stage 4 Round B (Phase 4.2) executed 2026-09-13 (`stages/4-polish/SUMMARY.md`): the padded Chebyshev evaluator on the audio thread (`clenshaw2D` 84–95 ns → `chebEvalPadded` 28–30 ns; H7 Bandlimited delta 11.69 % → 4.5 %, accuracy contracted at ≤ 2e-5 random / ≤ 1e-6 projected; H6 band worst shift 0.100 dB with the muted / equality sets identical), the S&H LFO seeded under the harness phase seed (H2 20 / 20 bit-stable across three runs), `ci-tests.yml` with a `plugin` dispatch input — Windows MSVC + WebView2 VST3 build and pluginval 10 SUCCESS (COMPAT-02 at the named-deferral ceiling); `--gate all` 162 / 162 in 111.7 s, labels 1809 / 0 over default + 42, tips 3215 at 122, layout 607 / 0, shell diff 0 px, orbit golden 44 / 44, params diff empty, 0 new warnings; pluginval ×2 + auval SUCCEEDED on the installed `-dev` bundles, byte-identical to the build. QUAL-04 listening material ready (`stages/4-polish/LISTENING.md`, 15 human rows open); PERF-03 pending. Round B verify next | 1.2.0 | Synth (Microtonal Wave Terrain) | 2026-12-22 |
| O-Gain | 📦 Installed | 1.10.3 | Audio Effect (Gain Staging Utility) | 2026-12-22 |
| O-Formant | 📦 Installed | 1.36.0 | Synth (Physical Model Vocal) | 2026-12-23 |
| O-Bowed | 📦 Installed | 1.11.2 | Synth (Physical Model Bowed String) | 2026-12-22 |
| O-Reed | 📦 Installed | 1.8.1 | Synth (Physical Modeling Reed Wind) | 2026-12-22 |
| O-Wind | 📦 Installed | 1.23.0 | Synth (Physical Model Flute) | 2026-12-22 |
| O-Contrabass | 📦 Installed | 1.13.0 | Synth (Physical Model Bowed Bass) | 2026-12-22 |
| O-Bassoon | 📦 Installed | 1.7.2 | Synth (Physical Model Bassoon) | 2026-12-22 |
| O-MicrotonalSampler | 📦 Installed | 1.30.0 | Synth (Microtonal Sampler) | 2026-12-22 |
| O-simpleFM | 📦 Installed | 1.6.5 | Synth (Pedagogical 2-Op FM) | 2026-12-23 |
| O-simpleAdditive | 📦 Installed | 1.4.6 | Synth (Pedagogical Additive + Wavetable) | 2026-12-22 |
| O-simpleWavetable | 📦 Installed | 1.0.5 | Synth (Pedagogical Wavetable) | 2026-12-11 |
| O-simpleGrain | 📦 Installed | 2.1.2 | Synth (Pedagogical Granular) | 2026-12-22 |
| O-simpleSubtractive | 📦 Installed | 1.7.7 | Synth (Pedagogical Subtractive) | 2026-12-22 |
| O-simpleSampler | 📦 Installed | 1.8.0 | Synth (Pedagogical Sampler) | 2026-12-22 |
| O-simpleBeatmaker | 📦 Installed | 1.6.2 | Synth (Pedagogical Step-Sequencer Drum Machine) | 2026-12-22 |
| O-simpleDrumMachine | 📦 Installed | 1.0.1 | Synth (Pedagogical Sample-Pad Drum Machine) | 2026-12-11 |
| O-simplePhysicalModelSynth | 📦 Installed | 1.5.2 | Synth (Pedagogical Physical Modeling) | 2026-12-11 |
| O-simpleAmbisonics | 📦 Installed | 1.0.3 | Audio Effect (Pedagogical Ambisonic Spatializer) | 2026-12-11 |
| O-AmbiComp | 📦 Installed | 0.9.1 | Audio Effect (Ambisonic Compressor + Limiter) | 2026-12-23 |
| O-ReverseDelay | 📦 Installed | 1.23.1 | Audio Effect (Granular Reverse Delay) | 2026-12-11 |
| O-Octagon | 📦 Installed | 1.18.0 | Audio Effect (8-Channel DBAP Spatializer) | 2026-12-16 |
| O-Bitrot | 📦 Installed | 1.17.5 | Audio Effect (Broken-Media Degradation) | 2026-12-23 |
| O-Tapestop | 📦 Installed | 1.8.1 | Audio Effect (Tapestop/Start + Scratch/Continuous Varispeed) | 2026-12-23 |
| O-Emulator | 📦 Installed | 1.12.3 | Audio Effect (Retro Console Emulation) | 2026-12-23 |
| O-Granulator | ✅ Working | 1.2.2 | Audio Effect (Live-Input Granular Engine) | 2026-12-22 |
| O-GranulatorInstrument | 📦 Installed | 1.3.5 | Synth (Sample-Based Polyphonic Granular) | 2026-12-23 |
| O-ParametricEQ | ✅ Working | 0.12.2 | Audio Effect (Parametric EQ) | 2026-12-11 |

**For detailed plugin information (lifecycle timeline, known issues, parameters, etc.), see:**
`plugins/[PluginName]/NOTES.md`

## Entry Template

When adding new plugins to this registry, use this format:

```markdown
| [PluginName] | [Emoji] [State] | [X.Y.Z or -] | [Type or -] | YYYY-MM-DD |
```

Create corresponding `plugins/[PluginName]/NOTES.md` with full details:

```markdown
# [PluginName] Notes

## Status
- **Current Status:** [emoji] [State Name]
- **Version:** [X.Y.Z or N/A]
- **Type:** [Type]

## Lifecycle Timeline

- **YYYY-MM-DD:** [Event description]
- **YYYY-MM-DD (Stage N):** [Stage completion description]
- **YYYY-MM-DD (vX.Y.Z):** [Version release description]

## Known Issues

[Issue description or "None"]

## Additional Notes

[Any other relevant information - description, parameters, DSP, GUI, validation, formats, installation locations, use cases, etc.]
```
