# Phase 31: DSP Technique Gap Docs - Context

**Gathered:** 2026-11-20
**Status:** Ready for planning

<domain>
## Phase Boundary

Eleven new docs under `research/`, distilled from shipped plugin code, modules and memory. They cover the DSP families the suite relies on and the plugins that have no research anywhere:

| Req | Topic | File (locked, D-01) |
|---|---|---|
| DSP-01a | Linkwitz-Riley multiband crossovers | `research/linkwitz-riley-multiband-crossovers.md` |
| DSP-01b | Sidechain routing and detector filtering | `research/sidechain-routing-and-detector-filtering.md` |
| DSP-01c | Mid/side processing | `research/mid-side-processing.md` |
| DSP-02 | Virtual-analog oscillators and anti-aliasing (PolyBLEP / BLAMP) | `research/virtual-analog-oscillators-polyblep.md` |
| DSP-03 | Subtractive filters (ZDF SVF, self-oscillation) | `research/subtractive-filters-zdf-svf.md` |
| DSP-04 | Additive synthesis | `research/additive-synthesis-partial-bank.md` |
| DSP-05 | Sampler / beatmaker design | `research/sampler-beatmaker-design.md` |
| DSP-06 | Voice allocation and RT-safe voice stealing | `research/voice-allocation-rt-safe-stealing.md` |
| DSP-07 | Metering ballistics and true-peak | `research/metering-ballistics-true-peak.md` |
| DSP-08 | Analog EQ modelling | `research/analog-eq-modelling.md` |
| DSP-09 | Karplus-Strong and simple physical models | `research/karplus-strong-simple-physical-models.md` |

Together they cover the nine SC1 plugins: O-Comp, O-MultiBandCompressor, O-AnalogEQ, O-MicrotonalSampler, O-simpleSubtractive, O-simpleAdditive, O-simpleSampler, O-simpleBeatmaker and O-simplePhysicalModelSynth. They also cover every other plugin verified to use a technique (D-05). Each doc carries `plugins:` and `status`. Each names its repo sources on the first screen, runs 150–400 lines (hard ceiling 600), and passes the validator, citation checker and lint with 0 errors.

The phase is create-only. Out of scope:
- Edits to any existing research doc. Links into them go to a link-request list for Phase 33.
- Any change under `plugins/` or `modules/`, and back-links written into plugin-local files.
- Strict lint and required `status` (Phase 33).
- The coverage-audit generator (Phase 33).
- Infrastructure docs (Phase 32).
- Memory corrections (Phase 33).
- Dynamic EQ (FUT-DEQ), the full linear/minimum-phase EQ doc (FUT-LPEQ) and the double-reed / O-Bassoon doc (FUT-DREED).

</domain>

<decisions>
## Implementation Decisions

### File set and DSP-01 split
- **D-01:** The eleven file names in the table above are fixed here. — **Reversibility:** costly — research docs are never renamed once linked, and Phase 33 writes See-also links into these names from the link-request list.
- **D-02:** DSP-01 becomes three docs, because each topic has 150+ lines of shipped material and agents get a precise doc to inject:
  - **Crossovers** owns the O-MultiBandCompressor `CrossoverNetwork` (LR4), `PhaseMatchChain` allpass compensation for more than two bands, band solo, and summing flatness.
  - **Sidechain** owns bus-layout declaration (O-Comp v1.10.0 external sidechain), the detector path (SC HPF/LPF, the Nyquist clamp, internal vs external key, key stereo-link) and O-MBC's per-band sidechain filters.
  - **Mid/side** owns the encode/decode gain law (0.5 vs 1/√2) and O-MBC's Off / Mid / Side / Both modes (v1.7.0).
- **D-03:** The crossover doc ends its body with a short `## Alternatives not built` section: LR2, LR8 and linear-phase FIR crossovers, one paragraph each saying what it trades, each with an external citation (D-11). Linear-phase depth stays with FUT-LPEQ.
- **D-04:** The host traps belong to the hub. The sidechain doc gives "an unrouted AU sidechain bus delivers silence" and "base-class bypass passes a main-input sidechain to the output" one sentence each, plus a `host-` anchor link from `research/host-format-quirks.md` §"Sidechain and bypass". It does not re-explain them (29 D-29). The SC-filter Nyquist clamp is cited by memory slug (`pattern_sc_filter_needs_nyquist_clamp`).

### `plugins:` and As Built breadth
- **D-05:** `plugins:` lists **every plugin verified at the pin to use the technique**, each with an As Built row. The SC1 nine are a floor, not a ceiling. Plugins outside the nine are included when verified, for example O-ParametricEQ (vu-meter), O-Marimba (analog-eq-unit, compressor-unit), O-simpleWavetable and O-GranulatorInstrument (`WtSynthesiser`), and the `MPESynthesiser` users. Spellings follow `PLUGINS.md`. A grep hit alone never earns a row.
- **D-06:** For the M/S doc, all 16 plugins whose source mentions mid/side are checked (lead at `c417caba3032`: O-Bitrot, O-Bowed, O-Contrabass, O-Detune, O-Gain, O-Lyrica, O-MultiBandCompressor, O-Octagon, O-Prism, O-Reed, O-ReverseDelay, O-simpleBeatmaker, O-simplePhysicalModelSynth, O-Strata, O-Tapestop, O-Wind). Only plugins that really encode and decode M/S are kept; "stereo width" naming and comment-only hits are dropped. Each kept row records the gain law. Inconsistent laws across the suite are reported in As Built as a finding, not fixed.

### Module vs plugin anchor
- **D-07:** DSP-08 anchors on **O-AnalogEQ as built**: band topology (LF shelf / LMF bell / HMF bell / HF shelf), the coefficient path (RBJ biquads through `ArrayCoefficients`) and the `tanh` saturation stage. A `## Module variant` section holds a divergence table for `modules/effects/analog-eq-unit` (used only by O-Marimba): coefficient API, saturation placement and band ranges. Scout lead: the module calls `IIR::Coefficients::make*`, which allocates. If confirmed at the pin, As Built lists it as an open defect for `/improve`, linked to the `rt-` coefficient-allocation anchor. `plugins: [O-AnalogEQ, O-Marimba]`.
- **D-08:** DSP-08 states what the code actually models. Scout lead: both implementations are RBJ biquads plus `tanh`, with no BLT pre-warp tuning, matched-Z or Pultec-style boost/cut interaction. Modelling techniques that are not built (matched-Z, passive-network interaction, transformer models) go in `## Alternatives not built` with external citations. They are not described as shipped.
- **D-09:** DSP-07 is an **as-built survey**. It covers the meter ballistics shipped in O-Comp, O-MultiBandCompressor and O-AnalogEQ (each rolls its own attack/release coefficients) and the `modules/metering/vu-meter` module in O-ParametricEQ. Each row gives the coefficients or times and whether they match VU 300 ms (IEC 60268-17). Scout lead: no plugin ships true-peak. True-peak (4× oversampling, fractional latency) and ITU-R BS.1770 LUFS go in a short `## Alternatives not built` section with ITU references. Background theory links to `research/gain-staging-metering-loudness-textbook-research.md` and `research/dynamics-processing-compression-limiting.md` and is not restated.
- **D-10:** There is no compressor doc. Compressor material is split by topic: detector filtering and key routing go in the sidechain doc, gain-reduction meter ballistics in the metering doc. `modules/effects/compressor-unit` (O-Marimba only) gets an As Built row in whichever doc it verifiably shares code with. Compression theory stays with `research/dynamics-processing-compression-limiting.md`.

### Doc shape, sources and overlap
- **D-11:** External literature is limited to targeted primary sources: one to three per doc, fetched at execution time with URL + fetch date. They are cited for theory and for `Alternatives not built` claims. An external source is never the source of a Key numbers value; those are as-built or derived. A source that cannot be fetched gets `[UNVERIFIED]`. Expected primaries: Linkwitz/Riley (crossovers), Välimäki et al. (PolyBLEP / BLAMP), Zavalishin and Simper/Cytomic (ZDF/TPT SVF), ITU-R BS.1770 and IEC 60268-17 (metering), Karplus & Strong 1983 and Jaffe & Smith 1983 (DSP-09), and RBJ Audio EQ Cookbook (DSP-08).
- **D-12:** Section order, the Phase 30 skeleton (30 D-12) with one optional section added:
  1. Preamble: one sentence on what the technique is for, then 3–6 one-line rule bullets that stand alone, because `inject-context.py` sends only the preamble and the `summary`.
  2. `## Sources`, the first `##`: one row per file with Path and Role (shipped code / module README / plugin research / CHANGELOG / memory slug / external). One line under the table says "All paths read at `<PIN>`." This satisfies SC2's "repo sources on the first screen".
  3. `## Problem`
  4. `## Algorithm`
  5. `## Key numbers`: a table of Quantity · Value · Conditions · Source · Kind (`measured as built` / `derived` / `prototype`), as in 30 D-17.
  6. `## How it was verified`: the gate design (stimulus, threshold, negative control), drawn from the plugins' gates and VERIFICATION files. Gates are described, not re-run.
  7. `## Alternatives not built`: optional, used where D-03, D-08, D-09, D-15 or D-19 apply.
  8. `## Pitfalls`
  9. `## As Built`: the last section, exact heading (29 D-21). One row per verified plugin (D-05) in the Phase 29 table (Subject · Status · Shipped · Divergence · Where it lives · Open items), first line `Verified <date> at <PIN>.` "Published" requires a `<Plugin>-vX.Y.Z` tag at or above the version at the pin; otherwise the row says "installed, not published".
- **D-13:** The body is plugin-agnostic (30 D-13). Sections 3–8 name no plugin, parameter ID, decision ID or `file:line`. Plugin names, versions and paths appear only in frontmatter, `## Sources`, `## Module variant` (D-07) and `## As Built`. Per-plugin differences (gain law, ballistics times, coefficient API, steal policy) go in the As Built Divergence column. DSP-06 relaxes this for the class names `juce::Synthesiser`, `juce::MPESynthesiser` and `WtSynthesiser`, because the doc is about those classes; it still names no plugin in the body.
- **D-14:** The new docs link theory and own the as-built material. Background theory in an existing doc gets a one-sentence link to its section and is never restated. Existing docs: `dynamics-processing-compression-limiting`, `parametric-eq-filter-design`, `wavetable-synthesis-comprehensive`, `gain-staging-metering-loudness-textbook-research`, `physical-modeling-research-agent-3-physical-modelling-optimization`, `bow-string-friction-models`, `mallet-percussion-physical-modeling`. The new doc owns the as-built rules, numbers and pitfalls. Back-links from existing docs into the new ones, and any contradiction found in an existing doc, become rows in `31-LINK-REQUESTS.md` for Phase 33. No existing doc is edited.
- **D-15:** DSP-03: simpleSubtractive's design explicitly rejected the Moog ladder in favour of a Cytomic-style ZDF TPT SVF (`plugins/O-simpleSubtractive/.planning/research/ARCHITECTURE.md` §"1. Filter topology"). The doc teaches the SVF as built (LP/BP/HP/notch from one state, cascade for 24 dB, the `tanh` variant for stable self-oscillation, closed-form magnitude). The ladder goes in `## Alternatives not built`, citing that rejection. The biquad family-switch click trap is cited by memory slug (`pattern_biquad_family_switch_and_near_nyquist_park_click`).
- **D-16:** No `promoted_from`. These docs distil shipped code across several plugins; they do not promote one research file. Plugin-local research (6 of the 9 plugins have some) appears only as Sources rows. Phase 33's audit maps the docs through `plugins:`.
- **D-17:** Frontmatter is `status: current`. `last_verified` and `juce_version` lines are inserted, then stamped by `verify-freshness.py <doc>` only after the doc passes the 29 D-10 claim-check (30 D-09). `created` is the writing day, `stages: [2]`, `agents: [dsp, research]`, `domain: dsp`, `type: algorithm`, except DSP-05 and DSP-06 which may be `reference`. `summary` states the core rule and the headline as-built number (30 D-11).

### DSP-06 and DSP-09 framing
- **D-18:** DSP-06 owns allocation policy and the port design:
  - steal order (oldest / quietest / same pitch, release-tail priority), including the same-pitch steal trap (memory: `pattern_voice_steal_returns_same_pitch_hides_string_change`);
  - CPU per voice count;
  - the `WtSynthesiser` design: what it preallocates and how it differs from the stock class.

  As Built rows cover `plugins/O-simpleWavetable/Source/WtSynthesiser.h` and O-GranulatorInstrument, plus one row per stock-Synthesiser plugin giving its steal policy. The allocation trap itself gets one sentence and a link to `rt-stock-synthesiser` in `research/juce8-realtime-safety-traps.md`. The hub's per-plugin open/fixed matrix is **not** duplicated (memory: `critical_juce_synthesiser_voice_steal_allocates`).
- **D-19:** DSP-06 per-note control gets one comparison section: stock `Synthesiser` vs `MPESynthesiser` (lead: O-Bowed, O-Contrabass, O-Formant, O-Reed) vs VST3 Note Expression (`modules/tuning/note-expression`, 15 consumers). It is a table of what each carries per note, host support and which plugins use it. Note-expression internals are not re-documented: the section links the module README and the `spike-findings-VST-development` skill and cites `pattern_note_expression_module_same_block_pitch_keyed` and `project_o_lyrica_spike_reference` by slug.
- **D-20:** DSP-09 covers the **whole simple exciter → resonator design** in O-simplePhysicalModelSynth:
  - the pluck and strike exciters;
  - `StringResonator` (Karplus-Strong vs waveguide; KS is the centrepiece);
  - `ModalResonator`;
  - `PositionComb`;
  - the loop damping filter (`OnePoleLPF`).

  The bow exciter gets one sentence and links to `research/bow-string-friction-models.md` and `modules/synthesis/bow-friction`. Its friction model is not re-explained.

### Carried forward from Phase 30 (applies unchanged; restated for the planner)
- **D-21:** One phase pin. Plan 01 records `PIN = git rev-parse --short=12 HEAD` in `31-MANIFEST.md`. Every plugin and module source is read at the pin with `git show <PIN>:<path>` (30 D-01). Only tracked files are sources; anything untracked or modified at plan time is skipped and listed in the manifest (30 D-05). The manifest lists, per doc: the file name, the full source list, the candidate plugins and their verified / dropped status (D-05, D-06), and plugin versions and tags at the pin. Several plugins set their version through a variable, not `project(... VERSION)`, so read the version from CMake at the pin and cross-check the CHANGELOG head.
- **D-22:** Snippets are either a verbatim excerpt from shipped code at the pin (about 15 lines at most, with repo path + grep token) or pseudocode labelled as such. No newly written JUCE code. RT traps link to `rt-` anchors and host behaviour to `host-` anchors, one sentence each (30 D-15).
- **D-23:** The authority order for every number and behavioural claim is: shipped source and `CMakeLists.txt` at the pin, the plugin's `CHANGELOG.md`, stage / improvement SUMMARY and VERIFICATION, RESEARCH, then memory. Shipped code wins a disagreement (29 D-23). Memory that disagrees with code is listed in the plan SUMMARY for Phase 33 (EDGE-02).
- **D-24:** Links between two Phase 31 docs are not written in the doc wave. Each doc plan lists the sibling links it wants in its SUMMARY, and the orchestrator applies them in the final wave (30 D-37). Links into hubs and existing docs are written directly. `31-LINK-REQUESTS.md` is written by the orchestrator (30 D-38).
- **D-25:** Waves:
  1. Plan 01: the pin, the manifest and the phase test script.
  2. Doc plans, one new file each, at most three concurrent agents, grouped by ROADMAP family:
     - dynamics / stereo / metering: DSP-01a/b/c, DSP-07, DSP-08;
     - synthesis: DSP-02, DSP-03, DSP-04, DSP-09;
     - instruments / voicing: DSP-05, DSP-06.
  3. Orchestrator plan: sibling links, the link-request list, one index regeneration and commit, the full corpus check, the phase test script and SC evidence.
- **D-26:** Doc-plan acceptance is per file (30 D-39): the validator and `research-lint.py <own file>` show 0 unsuppressed errors, an independent `git grep` per pattern-rule token agrees with the lint, and the line count is within 150–600. Doc plans do not gate on the full corpus check; the orchestrator runs it.
- **D-27:** The phase test script is `.claude/scripts/tests/test-phase31-gap-docs.sh`, in the same shape as `test-phase30-promotions.sh`: read-only on the tree, with a negative control per assertion class. It asserts that:
  - the eleven files exist with `plugins` and `status`;
  - the union of `plugins:` covers the nine SC1 plugins;
  - each file is 150–600 lines, with `## Sources` as the first `##` and `## As Built` as the last `##`, carrying a `Verified … at` line;
  - no body section names a plugin (D-13);
  - DSP-06 links `rt-stock-synthesiser` and the sidechain doc links a `host-` sidechain anchor (SC3);
  - no phase commit touches `plugins/` or `modules/`.
- **D-28:** Commits: one per doc. `git add research/<file>.md`, then `git commit -- research/<file>.md`, then `git show --stat` shows exactly that file. Subjects carry the `(31-NN)` scope. The orchestrator commits the index and issues files once per wave (30 D-41). This phase does not edit `.claude/scripts/check-research-corpus.sh`. If a new CHECK turns out to be needed, it lands in Plan 01 in one commit after a `git log` check for another session's edits (30 D-42).
- Carried unchanged:
  - citation, anchor, suppression and callout forms (27 D-01..D-09, per `research/README.md`);
  - JUCE facts from `~/JUCE` 8.0.15 only (28 D-16);
  - no line-number citations (28 D-04);
  - as-of stamps on volatile facts (28 D-05);
  - memory is cited by slug and never copied, and doc agents do not write memory;
  - ROADMAP §"Milestone Rules": path-scoped commits naming each file, a `git status` re-check before every commit, never stage `.claude/` wholesale, never run `verify-freshness.py --all`;
  - never stage `modules/registry.yaml`, `.claude/agent-memory/*`, `.claude/compaction-snapshot.md`, `.planning/state.json`, `nielsen-dafx26.txt`, the O-GranulatorInstrument `gate-report.json`, or any `plugins/` path.

### Claude's Discretion
- **DSP-05 sampler scope.** Scout lead: no `BufferingAudioReader`, `MemoryMappedAudioFormatReader` or `TimeSliceThread` was found in the three sampler plugins, so as built they load samples into RAM. (`webview-drop-streaming` is UI file-drop, not disk streaming.) If confirmed, disk streaming goes in `## Alternatives not built` with an external citation. The body covers round-robin, velocity layers, the CC dynamic crossfade (memory: `project_o_microtonalsampler_cc_dynamic_crossfade`), opt-in keyswitches (memory: `project_o_microtonalsampler_keyswitch_optin_default`), loop crossfade, choke groups, interpolation (O-simpleSampler `LagrangeInterpolation.h`) and the beatmaker's trigger, sequencer and timing-feel path.
- **DSP-02 coverage.** O-simpleSubtractive `OscillatorBank.h` (PolyBLEP / BLAMP) is the primary. Check whether other plugins ship PolyBLEP oscillators, and add them per D-05. Wavetable mipmapping links to `research/wavetable-synthesis-comprehensive.md` and is not restated.
- **DSP-04 coverage.** Oscillator bank vs IFFT, per-partial band-limiting (Nyquist cull) and partial-amplitude smoothing, as built in `AdditiveVoice.h`.
- Wording of headings inside the D-12 skeleton, preamble bullets, summaries and `keywords`; which headline numbers make the Key numbers table.
- Plan count and batching inside wave 2. A source-digest plan is allowed if a doc's sources exceed one context, as with Phase 30's PROM-07 amendment.
- Which sibling links each doc asks for.

</decisions>

<canonical_refs>
## Canonical References

**Downstream agents MUST read these before planning or implementing.**

### Scope and rules
- `.planning/ROADMAP.md` §"Phase 31: DSP Technique Gap Docs": SC1–SC4, parallelism families, commit notes.
- `.planning/ROADMAP.md` §"Milestone Rules": commit and content discipline for the shared checkout.
- `.planning/ROADMAP.md` §"Phase 33": what close-out will demand of these docs (strict lint, required `status`, `plugins:` coverage).
- `.planning/REQUIREMENTS.md`: DSP-01..DSP-09, the FUT-DEQ / FUT-LPEQ / FUT-DREED deferrals, and the Out of Scope table.

### Prior phase decisions
- `.planning/phases/30-promoted-plugin-research/30-CONTEXT.md`: the skeleton (D-12, D-13), key numbers (D-17), pin and manifest (D-01, D-05), waves, links, acceptance, test script and commits (D-36..D-42). This phase reuses most of it.
- `.planning/phases/29-correction-pass-by-cluster/29-CONTEXT.md`: claim-check (D-10), `## As Built` (D-21..D-23), trap links (D-29, D-30).
- `.planning/phases/28-hub-docs/28-CONTEXT.md`: preamble rule bullets (D-01), no line numbers (D-04), as-of stamps (D-05), JUCE source of authority (D-16).
- `.planning/phases/27-corpus-contract-lint-baseline/27-CONTEXT.md`: suppression, anchor, callout and citation forms (D-01..D-09).
- `.planning/phases/29-correction-pass-by-cluster/link-requests-2e.md` #3: the double-reed request. It stays unresolved here (FUT-DREED), so Phase 33 drops or re-files it.

### Design inputs
- `.planning/research/FEATURES.md` §"B. DSP technique gaps": what each doc should contain (B3–B9, B11, B12, and the Karplus-Strong row). Superseded where this CONTEXT differs: DSP-09 is its own doc, not a folded stub; DSP-01 is three docs.
- `.planning/research/PITFALLS.md`: Pitfall 2 (memory vs shipped code), Pitfall 9 (line numbers), Pitfall 13 (volatile facts).
- `.planning/research/AUDIT-2026-11-17.md` §"B. DSP technique gaps": the source list. It is a lead; re-verify.

### The contract every new doc must satisfy
- `research/README.md`: frontmatter fields, status values, citation rules, hub anchor table, lint rules.
- `.claude/resource-index.schema.json`: schema 1.1.0.
- `.claude/scripts/research-lint.py` and `.claude/scripts/research-lint-rules.yaml`: the rules and `--list-anchors`. The pattern rules `stock-synthesiser`, `iir-default-ctor` and `oversampler-no-chunk` read prose backticks, so DSP-06 / DSP-08 prose naming those APIs may need rewording or a reasoned suppression.
- `.claude/scripts/check-research-corpus.sh`: the corpus-check command.
- `.claude/scripts/verify-freshness.py`: the only way to stamp (D-17).
- `.claude/scripts/tests/test-phase30-promotions.sh`: the shape the Phase 31 test script follows (D-27).

### Hubs the new docs link to (read, do not edit)
- `research/juce8-realtime-safety-traps.md`: `rt-` anchors, especially `rt-stock-synthesiser` and the IIR coefficient-allocation entry.
- `research/host-format-quirks.md` §"Sidechain and bypass": `host-` sidechain anchors.
- `research/agpl-licensing-dependencies.md`: `lic-` anchors, if a dependency is named.

### Sources to distil (read at the pin; never edit)
- DSP-01a/c: `plugins/O-MultiBandCompressor/Source/{CrossoverNetwork.h,PhaseMatchChain.h,MultiBandProcessor.h,PluginProcessor.cpp}` and `plugins/O-MultiBandCompressor/CHANGELOG.md` (v1.7.0 M/S). DSP-01c also reads the M/S candidates in D-06.
- DSP-01b: `plugins/O-Comp/Source/PluginProcessor.{h,cpp}` (v1.10.0 external sidechain, `updateSidechainFilters`, `applySidechainFilters`), `plugins/O-Comp/CHANGELOG.md`, O-MBC per-band sidechain filters, and `modules/effects/compressor-unit/README.md`.
- DSP-02 / DSP-03: `plugins/O-simpleSubtractive/Source/{OscillatorBank.h,SvfZDF.h,SubVoice.h}` and `plugins/O-simpleSubtractive/.planning/research/ARCHITECTURE.md` plus the stage research files.
- DSP-04: `plugins/O-simpleAdditive/Source/AdditiveVoice.h` and its tracked `.planning/` research.
- DSP-05: `plugins/O-simpleSampler/Source/{SampleSound.h,SampleVoice.h,LagrangeInterpolation.h}`; `plugins/O-MicrotonalSampler/Source/{MicrotonalSamplerSound.h,MicrotonalSamplerVoice.*,LoaderSupport.h,FilenameParser.*}`; `plugins/O-simpleBeatmaker/Source/{DrumVoiceEngine.h,SequencerClock.h,TimingFeelEngine.h,UnifiedTriggerRouter.h}`; and the CHANGELOGs and tracked research of all three.
- DSP-06: `plugins/O-simpleWavetable/Source/WtSynthesiser.h`, the O-GranulatorInstrument `WtSynthesiser` use, the stock-Synthesiser plugins' voice classes, the four `MPESynthesiser` plugins, and `modules/tuning/note-expression/README.md`.
- DSP-07: `modules/metering/vu-meter/README.md` and `cpp/VUMeterBridge.h`; the meter ballistics in `plugins/O-Comp`, `plugins/O-MultiBandCompressor` and `plugins/O-AnalogEQ` `Source/PluginProcessor.*`; the O-ParametricEQ meter-ballistics gate (tracked files only).
- DSP-08: `plugins/O-AnalogEQ/Source/PluginProcessor.{h,cpp}`, `plugins/O-AnalogEQ/CHANGELOG.md`, the tracked O-AnalogEQ `.planning/` architecture, `modules/effects/analog-eq-unit/{README.md,module.yaml,cpp/AnalogEQUnit.h}`, and O-Marimba's use of it.
- DSP-09: `plugins/O-simplePhysicalModelSynth/Source/{StringResonator.h,ModalResonator.h,PositionComb.h,PluckExciter.h,StrikeExciter.h,OnePoleLPF.h,PhysicalModelVoice.h}`, its CHANGELOG and tracked research, and `modules/synthesis/bow-friction/README.md` (for the link only).
- `PLUGINS.md`: plugin names for `plugins:`.
- `~/JUCE` 8.0.15: `juce_audio_basics/synthesisers`, `juce_audio_basics/mpe`, `juce_dsp/processors/juce_IIRFilter*`, `juce_dsp/widgets/juce_LadderFilter*`. Read JUCE facts here only.

### Existing research docs the new docs relate to (read, do not edit; D-14)
- `research/dynamics-processing-compression-limiting.md` (crossovers, true-peak), `research/gain-staging-metering-loudness-textbook-research.md`, `research/parametric-eq-filter-design.md` (SVF), `research/wavetable-synthesis-comprehensive.md` (PolyBLEP, voice steal), `research/physical-modeling-research-agent-3-physical-modelling-optimization.md` (Karplus-Strong), `research/bow-string-friction-models.md`, `research/mallet-percussion-physical-modeling.md`, `research/multi-stage-decay-envelopes-comparison.md`.

### Memory slugs likely to be cited (by slug only)
- `critical_juce_synthesiser_voice_steal_allocates`, `pattern_voice_steal_returns_same_pitch_hides_string_change`, `pattern_note_expression_module_same_block_pitch_keyed`, `project_o_lyrica_spike_reference`
- `critical_au_hands_unrouted_sidechain_silence`, `critical_juce_base_bypass_leaks_sidechain_main_input`, `pattern_sc_filter_needs_nyquist_clamp`
- `pattern_biquad_family_switch_and_near_nyquist_park_click`, `critical_iir_filter_default_ctor_is_first_order`
- `project_o_microtonalsampler_cc_dynamic_crossfade`, `project_o_microtonalsampler_keyswitch_optin_default`
- `critical_juce_oversampling_4x_fir_latency_is_fractional`
- `pattern_new_lint_zero_must_agree_with_independent_scan`, `pattern_gate_stimulus_below_threshold_is_vacuous`
- `index_dsp_module_bugs` (panning / stereo link entries) for the M/S and sidechain docs

### External (fetch at execution time; URL + fetch date, D-11)
- Linkwitz-Riley crossover reference; Välimäki et al. PolyBLEP / BLAMP; Zavalishin "The Art of VA Filter Design" and the Cytomic SVF paper; ITU-R BS.1770 and IEC 60268-17; Karplus & Strong (1983) and Jaffe & Smith (1983); the RBJ Audio EQ Cookbook.

</canonical_refs>

<code_context>
## Existing Code Insights

State of the tree at `c417caba3032` (2026-11-20). All of these are leads to re-verify at the pin.
- 105 markdown docs under `research/`; none of the eleven file names exists.
- None of the nine SC1 plugins has uncommitted changes. Latest tags: O-Comp-v1.10.1 (CMake 1.11.4), O-MultiBandCompressor-v1.13.0 (CMake 1.14.2), O-AnalogEQ-v1.5.4 (CMake 1.5.7), O-MicrotonalSampler-v1.27.0 (CHANGELOG 1.28.2), O-simpleSubtractive-v1.7.4 (1.7.4), O-simpleAdditive-v1.4.1 (1.4.3), O-simpleSampler-v1.6.1 (1.6.3), O-simpleBeatmaker-v1.6.0 (1.6.0), O-simplePhysicalModelSynth-v1.5.0 (1.5.0). So several plugins are "installed, not published" at their current version.
- Plugin-local research exists for 6 of the 9 plugins (MicrotonalSampler, simpleSubtractive, simpleAdditive, simpleSampler, simpleBeatmaker, simplePhysicalModelSynth). O-Comp, O-MultiBandCompressor and O-AnalogEQ have none.
- None of the nine links `analog-eq-unit`, `compressor-unit` or `vu-meter` in CMake. `analog-eq-unit` 1.4.0 and `compressor-unit` 1.4.0 → O-Marimba only; `vu-meter` 1.0.0 → O-ParametricEQ only.
- All seven synth plugins in the nine use stock `juce::Synthesiser`. `WtSynthesiser` (117 lines) is in O-simpleWavetable and O-GranulatorInstrument. `MPESynthesiser` / `MPEInstrument` are in O-Bowed, O-Contrabass, O-Formant and O-Reed.
- O-simplePhysicalModelSynth: about 1.9k lines of headers; the `stringModel` choice is Karplus-Strong / Waveguide; it links `bow-friction`.

### Reusable Assets
- `research-lint.py <path>` lints one doc; `--list-anchors` lists the hub anchors.
- `test-phase30-promotions.sh` is the template for the Phase 31 script: a bash wrapper around one `python3 -I` script with `case` / `negctl` helpers.
- The Phase 30 docs (for example `research/grain-engine-module-as-built.md`, `research/spectral-diffusion-freeze.md`) are worked examples of the exact skeleton, Sources table, Key numbers table and per-plugin As Built.

### Established Patterns
- `inject-context.py` sends only the pre-`##` preamble and the `summary`.
- `repo-path-missing` checks every backticked repo path, including sibling research docs (hence D-24).
- The hooks rewrite `.claude/resource-index.json` and `.claude/frontmatter-issues.txt` on each research edit, and only the orchestrator commits them.

### Integration Points
- Phase 33 consumes `31-LINK-REQUESTS.md`, the `plugins:` values (STAT-04, the 49/49 coverage audit) and the open-defect and memory-disagreement lists from plan SUMMARYs.
- Phase 32 may run at the same time and creates other files. The corpus-check script is the one shared file (D-28).

</code_context>

<specifics>
## Specific Ideas

- Frontmatter of record:

  ```yaml
  ---
  title: "Linkwitz-Riley Multiband Crossovers"
  created: 2026-11-20
  last_verified: 2026-11-20
  juce_version: "8.0.15"
  summary: "…core rule and headline as-built number…"
  domain: dsp
  type: algorithm
  keywords: [crossover, linkwitz-riley, allpass, multiband]
  stages: [2]
  agents: [dsp, research]
  status: current
  plugins: [O-MultiBandCompressor]
  ---
  ```
- As Built row of record (M/S, D-06): `O-MultiBandCompressor · current · 1.14.2 (installed, not published; tag v1.13.0) · gain law <0.5 | 1/√2> · Source/PluginProcessor.cpp (token "M/S Mid mode") · —`.
- Module variant divergence row of record (D-07): `Coefficient API · plugin: ArrayCoefficients (RT-safe) · module: IIR::Coefficients::make* (allocates; rt- anchor) · open defect → /improve`.

</specifics>

<deferred>
## Deferred Ideas

- **Writing See-also links into existing docs, and corrections to them:** Phase 33, from `31-LINK-REQUESTS.md`.
- **Fixing the analog-eq-unit `make*` allocation, the stock Synthesiser in 7 plugins, inconsistent M/S gain laws and any other open defect found:** listed in plan SUMMARYs for `/improve`. No plugin or module edits in this milestone.
- **True-peak metering, LUFS, disk streaming, a Moog ladder, linear-phase crossovers:** documented only as "not built". Building any of them is plugin work.
- **Dynamic EQ (FUT-DEQ), full linear/minimum-phase EQ (FUT-LPEQ), double reed / O-Bassoon (FUT-DREED):** future requirements. The Phase 29 double-reed link request stays unresolved.
- **A dedicated compressor technique doc:** not needed (D-10); the existing dynamics doc owns the theory.
- **Memory disagreements with shipped code:** listed in plan SUMMARYs; corrections are Phase 33 (EDGE-02).

### Reviewed Todos (not folded)
- "Add NSIS Windows installer to GitHub Actions": packaging, unrelated (keyword-only match; also reviewed in Phases 26–30).
- "Repository cleanup and efficiency improvements": general repo hygiene, unrelated.
- "Secrets-free push/PR workflow that builds and runs the test targets": CI, unrelated.

</deferred>

---

*Phase: 31-dsp-technique-gap-docs*
*Context gathered: 2026-11-20*
