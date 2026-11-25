# Phase 31: DSP Technique Gap Docs - Research

**Researched:** 2026-11-20
**Domain:** Research-corpus authoring (eleven create-only `research/*.md` docs distilled from shipped plugin code), governed by the Phase 26–30 corpus contract tooling
**Confidence:** HIGH for tooling and contract (scripts read this session); MEDIUM for the source inventory (read at HEAD `0ba59673ec87`, not at the phase pin, which Plan 01 takes); LOW for external references (no URL fetched this session; the executor fetches them)

## Summary

This is a documentation phase with the same shape as Phase 30: one pin, one manifest, one phase test script, then one doc per plan, then an orchestrator plan. Nothing new needs inventing. The Phase 30 machinery (`<doc_protocol>` D0–D13 in `30-01-PLAN.md`, `test-phase30-promotions.sh`, the per-doc gate commands in `30-04-PLAN.md`) carries over with three changes. There is no `promoted_from` (D-16), so A1 provenance and CHECK 14 do not apply. The body-hygiene rule is relaxed for DSP-06 class names (D-13). And `plugins:` is a verified multi-plugin set (D-05/D-06), not one primary. The corpus check needs no new CHECK. CHECK 12 lints the whole corpus in report mode and CHECKs 1/3 count docs from disk, so eleven new valid docs pass without editing `check-research-corpus.sh`.

Re-verifying the CONTEXT scout leads at HEAD found eight that are wrong or need correcting before any plan cites them. Most important:
- The O-MultiBandCompressor DSP headers live under `Source/DSP/`, not `Source/`. As written in CONTEXT, those paths would fail `repo-path-missing`.
- O-ParametricEQ does **not** use the `vu-meter` module. It ships its own dt-based dB/s ballistics.
- The three processors' meters (O-Comp, O-MultiBandCompressor, O-AnalogEQ) are per-block peaks. All ballistics live in WebView JS. The O-Comp / O-MBC attack/release coefficients are compressor detector constants, not meter ballistics.
- `analog-eq-unit` calls an aliased `IIRCoefficients::make*` inside `process()`. The `coeffs-make-rt` lint pattern exempts the `IIRCoefficients` spelling, so the lint cannot see this confirmed allocation.
- O-simpleBeatmaker does not use `juce::Synthesiser`; its hits are comments.
- `note-expression` has 13 plugin consumers, not 15. Two of the CMake hits are render-harness `CMakeLists.txt` files.

The lint's pattern rules are the main friction for prose and excerpts. `stock-synthesiser` matches `juce::Synthesiser` anywhere in a body line. `iir-default-ctor` matches the O-MBC crossover member declarations. `coeffs-make-rt` matches the O-MBC sidechain-filter `prepare` code. Doc plans must state these in plain words with the hub link, or carry a README-form suppression with a reason. Every lint-zero must be cross-checked by an independent `grep` (memory: `pattern_new_lint_zero_must_agree_with_independent_scan`).

**Primary recommendation:** Clone Phase 30's structure.
- **Plan 01** pins, writes `31-MANIFEST.md` (with the lead corrections below as confirmed/refuted rows) and writes `test-phase31-gap-docs.sh` with the Phase 30 review fixes (WR-01..WR-06, IN-05..IN-07) built in.
- **Wave 2** is four batches of at most three doc plans. DSP-05 gets a source-digest plan first, because its sources total about 13k lines.
- **The orchestrator plan** applies sibling links, writes `31-LINK-REQUESTS.md`, regenerates the index once and runs the corpus check.

<user_constraints>
## User Constraints (from CONTEXT.md)

### Locked Decisions

#### File set and DSP-01 split
- **D-01:** The eleven file names in the table above are fixed here. — **Reversibility:** costly — research docs are never renamed once linked, and Phase 33 writes See-also links into these names from the link-request list.
- **D-02:** DSP-01 becomes three docs, because each topic has 150+ lines of shipped material and agents get a precise doc to inject:
  - **Crossovers** owns the O-MultiBandCompressor `CrossoverNetwork` (LR4), `PhaseMatchChain` allpass compensation for more than two bands, band solo, and summing flatness.
  - **Sidechain** owns bus-layout declaration (O-Comp v1.10.0 external sidechain), the detector path (SC HPF/LPF, the Nyquist clamp, internal vs external key, key stereo-link) and O-MBC's per-band sidechain filters.
  - **Mid/side** owns the encode/decode gain law (0.5 vs 1/√2) and O-MBC's Off / Mid / Side / Both modes (v1.7.0).
- **D-03:** The crossover doc ends its body with a short `## Alternatives not built` section: LR2, LR8 and linear-phase FIR crossovers, one paragraph each saying what it trades, each with an external citation (D-11). Linear-phase depth stays with FUT-LPEQ.
- **D-04:** The host traps belong to the hub. The sidechain doc gives "an unrouted AU sidechain bus delivers silence" and "base-class bypass passes a main-input sidechain to the output" one sentence each, plus a `host-` anchor link from `research/host-format-quirks.md` §"Sidechain and bypass". It does not re-explain them (29 D-29). The SC-filter Nyquist clamp is cited by memory slug (`pattern_sc_filter_needs_nyquist_clamp`).

#### `plugins:` and As Built breadth
- **D-05:** `plugins:` lists **every plugin verified at the pin to use the technique**, each with an As Built row. The SC1 nine are a floor, not a ceiling. Plugins outside the nine are included when verified, for example O-ParametricEQ (vu-meter), O-Marimba (analog-eq-unit, compressor-unit), O-simpleWavetable and O-GranulatorInstrument (`WtSynthesiser`), and the `MPESynthesiser` users. Spellings follow `PLUGINS.md`. A grep hit alone never earns a row.
- **D-06:** For the M/S doc, all 16 plugins whose source mentions mid/side are checked (lead at `c417caba3032`: O-Bitrot, O-Bowed, O-Contrabass, O-Detune, O-Gain, O-Lyrica, O-MultiBandCompressor, O-Octagon, O-Prism, O-Reed, O-ReverseDelay, O-simpleBeatmaker, O-simplePhysicalModelSynth, O-Strata, O-Tapestop, O-Wind). Only plugins that really encode and decode M/S are kept; "stereo width" naming and comment-only hits are dropped. Each kept row records the gain law. Inconsistent laws across the suite are reported in As Built as a finding, not fixed.

#### Module vs plugin anchor
- **D-07:** DSP-08 anchors on **O-AnalogEQ as built**: band topology (LF shelf / LMF bell / HMF bell / HF shelf), the coefficient path (RBJ biquads through `ArrayCoefficients`) and the `tanh` saturation stage. A `## Module variant` section holds a divergence table for `modules/effects/analog-eq-unit` (used only by O-Marimba): coefficient API, saturation placement and band ranges. Scout lead: the module calls `IIR::Coefficients::make*`, which allocates. If confirmed at the pin, As Built lists it as an open defect for `/improve`, linked to the `rt-` coefficient-allocation anchor. `plugins: [O-AnalogEQ, O-Marimba]`.
- **D-08:** DSP-08 states what the code actually models. Scout lead: both implementations are RBJ biquads plus `tanh`, with no BLT pre-warp tuning, matched-Z or Pultec-style boost/cut interaction. Modelling techniques that are not built (matched-Z, passive-network interaction, transformer models) go in `## Alternatives not built` with external citations. They are not described as shipped.
- **D-09:** DSP-07 is an **as-built survey**. It covers the meter ballistics shipped in O-Comp, O-MultiBandCompressor and O-AnalogEQ (each rolls its own attack/release coefficients) and the `modules/metering/vu-meter` module in O-ParametricEQ. Each row gives the coefficients or times and whether they match VU 300 ms (IEC 60268-17). Scout lead: no plugin ships true-peak. True-peak (4× oversampling, fractional latency) and ITU-R BS.1770 LUFS go in a short `## Alternatives not built` section with ITU references. Background theory links to `research/gain-staging-metering-loudness-textbook-research.md` and `research/dynamics-processing-compression-limiting.md` and is not restated.
- **D-10:** There is no compressor doc. Compressor material is split by topic: detector filtering and key routing go in the sidechain doc, gain-reduction meter ballistics in the metering doc. `modules/effects/compressor-unit` (O-Marimba only) gets an As Built row in whichever doc it verifiably shares code with. Compression theory stays with `research/dynamics-processing-compression-limiting.md`.

#### Doc shape, sources and overlap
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

#### DSP-06 and DSP-09 framing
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

#### Carried forward from Phase 30 (applies unchanged; restated for the planner)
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

### Deferred Ideas (OUT OF SCOPE)
- **Writing See-also links into existing docs, and corrections to them:** Phase 33, from `31-LINK-REQUESTS.md`.
- **Fixing the analog-eq-unit `make*` allocation, the stock Synthesiser in 7 plugins, inconsistent M/S gain laws and any other open defect found:** listed in plan SUMMARYs for `/improve`. No plugin or module edits in this milestone.
- **True-peak metering, LUFS, disk streaming, a Moog ladder, linear-phase crossovers:** documented only as "not built". Building any of them is plugin work.
- **Dynamic EQ (FUT-DEQ), full linear/minimum-phase EQ (FUT-LPEQ), double reed / O-Bassoon (FUT-DREED):** future requirements. The Phase 29 double-reed link request stays unresolved.
- **A dedicated compressor technique doc:** not needed (D-10); the existing dynamics doc owns the theory.
- **Memory disagreements with shipped code:** listed in plan SUMMARYs; corrections are Phase 33 (EDGE-02).
</user_constraints>

<phase_requirements>
## Phase Requirements

| ID | Description | Research Support |
|----|-------------|------------------|
| DSP-01 | Mid/side processing, sidechain routing and multiband crossovers (Linkwitz-Riley summing) | Three docs (D-02). Sources located: `plugins/O-MultiBandCompressor/Source/DSP/{CrossoverNetwork,PhaseMatchChain,MultiBandProcessor,Compressor}.h`, O-Comp `PluginProcessor.{h,cpp}` (`updateSidechainFilters`, `nyquistCeiling`). The gain-law split (1/√2 vs 0.5) was found across the M/S candidates. See §Source inventory DSP-01a/b/c |
| DSP-02 | Virtual-analog oscillators and anti-aliasing (PolyBLEP) | `plugins/O-simpleSubtractive/Source/OscillatorBank.h` is the primary. Extra D-05 candidates: O-Prism and O-Strata `Source/dsp/SubOscillator.{h,cpp}` (`polyBLEP (double t, double dt)`) |
| DSP-03 | Subtractive filters (ladder / SVF, self-oscillation) | `plugins/O-simpleSubtractive/Source/SvfZDF.h` (119 lines: notch = x − k·BP, cascade for 24 dB, `tanh` knee on the resonant integrator). The ladder is rejected in ARCHITECTURE §1 (D-15). Scope rule for the ~20 incidental `StateVariableTPTFilter` users is in Open Questions |
| DSP-04 | Additive synthesis | `plugins/O-simpleAdditive/Source/AdditiveVoice.h` (640 lines; `kNumPartials = 16`; partials above Nyquist read 0; 20 ms scan smoother) |
| DSP-05 | Sampler / beatmaker design (streaming, round-robin, velocity layers, crossfades) | Three plugins, about 8.8k source lines plus a 4.2k-line O-MicrotonalSampler CHANGELOG, so a digest plan is needed. No disk-streaming class in any of the three (confirmed at HEAD). O-MicrotonalSampler ships unit checks under `Source/tests/` (loop crossfade, round-robin merge, dynamics layer, keyswitch default) |
| DSP-06 | Voice allocation and RT-safe voice stealing (WtSynthesiser port, MPE vs stock Synthesiser) | `WtSynthesiser.h` (117 lines, `class WtSynthesiser : public juce::Synthesiser`). O-GranulatorInstrument `Source/dsp/VoiceAllocator.h`. About 19 stock-class plugins. 4 MPE plugins. `note-expression` 1.1.2 with 13 plugin consumers. Hub anchor `rt-stock-synthesiser` exists |
| DSP-07 | Metering ballistics and true-peak (vu-meter module) | Lead corrected: the processor meters are block peaks and the ballistics are in WebView JS (O-AnalogEQ `VU_ATTACK_SPEED`/`VU_DECAY_SPEED`, O-ParametricEQ dB/s + PeakHold + `tests/meter-ballistics/`). `vu-meter` 1.0.0 is linked by no plugin CMake. No true-peak anywhere |
| DSP-08 | Analog EQ modelling (O-AnalogEQ, analog-eq-unit module) | O-AnalogEQ uses `ArrayCoefficients` and `std::tanh(x * 0.5f) * 2.0f`. The module has the identical saturation but calls `IIRCoefficients::make*` (an alias of the allocating class) in `process()`: confirmed defect, and lint-blind |
| DSP-09 | Karplus-Strong / simple physical-model synthesis (O-simplePhysicalModelSynth) | All seven D-20 headers exist at HEAD (about 1.1k lines plus a 362-line voice). Links `bow-friction` via `ouaricon_add_module(O-simplePhysicalModelSynth bow-friction)` |
</phase_requirements>

## Project Constraints (from CLAUDE.md)

- **Trunk-based on `main`, shared checkout.** Path-scope every commit (`git commit -- <paths>`). Never `git add -A` or `git commit -a`. Re-run `git branch --show-current && git status --short` immediately before every commit.
- **Tags only via `/publish`.** The phase creates no tags. It only reads `git tag -l '<Plugin>-v*'`.
- **Research docs go in `research/`** (flat, never `docs/`).
- **Plugin build/install rules** do not apply: no plugin is built. No `ninja`, no `build-and-install.sh`, no AU cache clearing.
- **Phase/stage handoff format** (`/clear` then the next command) applies to plugin workflow commands. GSD phase plans follow the GSD handoff instead.
- From MEMORY (workflow): never tag unless `/publish`. Shell traps: zsh `$SHA:PATH` is the `:P` modifier, so write `${SHA}:path` (memory: `pattern_zsh_var_colon_modifier_eats_git_revpath`). Background any command that may exceed 600 s, such as the corpus `--self-test` (~270 s) (memory: `pattern_executor_watchdog_stall_run_long_commands_in_background`).

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|-------------|----------------|-----------|
| Pin, manifest, source inventory | Planning artifacts (`.planning/phases/31-*/`) | git object store (read-only `git show <PIN>:`) | Sources are read at the pin only (D-21) |
| Doc authoring (eleven files) | `research/` corpus | — | Create-only; one file per plan (D-28) |
| Contract enforcement | `.claude/hooks/validators/validate-research-frontmatter.py`, `.claude/scripts/research-lint.py` | `check-research-corpus.sh` (orchestrator only) | Per-doc gate in doc plans, corpus gate at the end (D-26) |
| Phase invariants (coverage, shape, body hygiene, commit scope) | `.claude/scripts/tests/test-phase31-gap-docs.sh` | — | D-27 |
| Index and issues regeneration | Hook-rewritten `.claude/resource-index.json`, `.claude/frontmatter-issues.txt` | Orchestrator commit once per wave | Milestone Rules |
| Freshness stamp | `verify-freshness.py <doc>` (per file, after the claim-check) | — | D-17; never `--all` |

## Standard Stack

No packages are installed. The "stack" is the in-repo tooling, all read this session.

### Core
| Tool | Location | Purpose | Invocation |
|------|----------|---------|-----------|
| Frontmatter validator | `.claude/hooks/validators/validate-research-frontmatter.py` | Schema 1.1.0 (`.claude/resource-index.schema.json`) | `python3 .claude/hooks/validators/validate-research-frontmatter.py research/<f>.md`; exit 0 = valid, 2 = error with `FRONTMATTER ERROR` lines [VERIFIED: 30-04-PLAN.md verify blocks] |
| Research lint | `.claude/scripts/research-lint.py` + `research-lint-rules.yaml` | 21 rules: pattern, citation (repo-path, memory-slug, dep-version), staleness, file | `python3 .claude/scripts/research-lint.py research/<f>.md`; report mode always exits 0; summary `Documents linted: N` / `Findings: T (error E, warn W, info I)` [VERIFIED: research-lint.py header, README §Running the lint] |
| Corpus check | `.claude/scripts/check-research-corpus.sh` | CHECKs 1–14, ~6 s; `--self-test` ~270 s | `bash .claude/scripts/check-research-corpus.sh` [VERIFIED: script header lines 1–140] |
| Freshness stamp | `.claude/scripts/verify-freshness.py` | Rewrites existing `last_verified:` / `juce_version:` lines only | `python3 .claude/scripts/verify-freshness.py research/<f>.md` (insert the two empty keys first, in the same Bash call) [VERIFIED: README §Staleness] |
| Phase test template | `.claude/scripts/tests/test-phase30-promotions.sh` (694 lines) | Shape for `test-phase31-gap-docs.sh` | bash wrapper + `python3 -I` heredoc; `--doc`, `--allow-unstamped`, `--skip-length` [VERIFIED: script header] |
| JUCE reference | `~/JUCE` (pin `.github/juce-version.txt` = `8.0.15`) | JUCE facts only from here (28 D-16) | `grep -rn -E '(class|struct) <Sym>\b' ~/JUCE/modules` |

### Exact per-doc gate commands (reuse verbatim from Phase 30, `30-04-PLAN.md`)

```bash
# (a) validator
python3 .claude/hooks/validators/validate-research-frontmatter.py research/<f>.md
# (b) lint, strict per-file reading (error 0, warn 0; info allowed)
O=$(python3 .claude/scripts/research-lint.py research/<f>.md 2>&1); printf '%s\n' "$O" | grep -E 'Documents linted|Findings'; printf '%s\n' "$O" | grep -qx '  Documents linted: 1' && printf '%s\n' "$O" | grep -qE '^  Findings: [0-9]+ \(error 0, warn 0, info [0-9]+\)$'
# (b') pre-stamp variant: tolerate only never-verified
O=$(python3 .claude/scripts/research-lint.py research/<f>.md 2>&1); printf '%s\n' "$O" | grep -qx '  Documents linted: 1' && ! printf '%s\n' "$O" | grep -E '^research/[^:]+:[0-9]+: (error|warn) ' | grep -v ': warn never-verified ' | grep -q .
# (c) independent scan per pattern-rule token (compare with lint findings + suppressions)
for t in 'getLatencySamples' 'setLatencySamples *\(' 'getLatencyInSamples' 'DryWetMixer' 'IIR::Filter' 'Coefficients[^:]{0,20}::make' 'Synthesiser' 'processSamplesUp|Oversampling'; do echo "== $t"; grep -n -E "$t" research/<f>.md; done
# (d) phase test, per doc
bash .claude/scripts/tests/test-phase31-gap-docs.sh --doc research/<f>.md [--allow-unstamped] [--skip-length]
# (e) length
n=$(wc -l < research/<f>.md | tr -d ' '); [ "$n" -ge 150 ] && [ "$n" -le 600 ]
# commit scope
c=$(git log -1 --format=%H -- research/<f>.md) && test "$(git show --name-only --no-renames --format= "$c")" = "research/<f>.md" && git log -1 --format=%s "$c" | grep -q '^docs(31-NN): '
```

Note the `--no-renames` in the commit-scope check. Phase 30's form omitted it (30-REVIEW WR-01).

### Relevant CHECKs (no new CHECK is needed)
- **CHECK 1** (validator baseline): a new doc that fails the validator is a *new failure* and fails the gate.
- **CHECK 3** (generator count): indexed N must equal docs on disk minus baseline, so all eleven must index.
- **CHECKs 3/5** rewrite `.claude/resource-index.json` / `.claude/frontmatter-issues.txt` on the real tree. Only the orchestrator commits them.
- **CHECK 12** (lint report): lints exactly the disk count. It never fails on findings (warn-only until Phase 33).
- **CHECK 13** (hub anchors): a new doc must not write an `<a id="rt-…">`-form anchor line. Docs *link* anchors and never declare them.
- **CHECK 14** (`promoted_from`): not applicable. No Phase 31 doc carries the field (D-16).

Source: `.claude/scripts/check-research-corpus.sh` header [VERIFIED: read this session].

### Hub anchors the docs link (reserved, `--list-anchors`) [VERIFIED: research-lint.py --list-anchors output this session]
- `rt-stock-synthesiser`: `research/juce8-realtime-safety-traps.md`, heading "The stock Synthesiser allocates on every voice steal" (DSP-06; SC3).
- `rt-coeffs-make-rt`: same hub, heading "Coefficients::make functions allocate; keep them off the audio thread" (DSP-08 module defect; DSP-01b prepare path).
- `rt-iir-default-ctor`: same hub (DSP-01a member declarations, DSP-08).
- `host-au-unrouted-sidechain-silence` and `host-bypass-sidechain-leak`: `research/host-format-quirks.md` §"Sidechain and bypass" (DSP-01b; SC3).
- Link form: `[rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser)`.

## Package Legitimacy Audit

Not applicable. This phase installs no external package (npm/pip/cargo). PyYAML 6.0.3 is already present and is used by the existing gates [VERIFIED: `python3 -c 'import yaml'` this session].

**Packages removed due to [SLOP] verdict:** none. **Packages flagged [SUS]:** none.

## Source inventory per doc (candidates at HEAD `0ba59673ec87`; Plan 01 re-reads at the PIN)

All paths below were seen tracked at HEAD (`git ls-files`) this session. HEAD has moved since CONTEXT's `c417caba3032` (and past `6222c584`). Plan 01's PIN will be later still.

### Versions and tags at HEAD [VERIFIED: CMakeLists.txt + CHANGELOG head + `git tag -l` this session]

| Plugin | Version | Version source | CHANGELOG head | Newest tag | Published |
|---|---|---|---|---|---|
| O-Comp | 1.11.4 | `VERSION 1.11.4` | `## [1.11.4] - 2026-11-03` | `O-Comp-v1.10.1` | no |
| O-MultiBandCompressor | 1.14.2 | `set(OMBC_VERSION 1.14.2)` | `## [1.14.2] - 2026-10-26` | `O-MultiBandCompressor-v1.13.0` | no |
| O-AnalogEQ | 1.5.7 | `set(OAEQ_VERSION 1.5.7)` | `## [1.5.7] - 2026-10-26` | `O-AnalogEQ-v1.5.4` | no |
| O-MicrotonalSampler | 1.28.2 | `VERSION "1.28.2"` | `## [1.28.2] — 2026-10-19` | `O-MicrotonalSampler-v1.27.0` | no |
| O-simpleSubtractive | 1.7.4 | `VERSION "1.7.4"` | `## [1.7.4] — 2026-10-20` | `O-simpleSubtractive-v1.7.4` | yes |
| O-simpleAdditive | 1.4.3 | `VERSION "1.4.3"` | `## [1.4.3] — 2026-10-19` | `O-simpleAdditive-v1.4.1` | no |
| O-simpleSampler | 1.6.3 | `VERSION "1.6.3"` | `## [1.6.3] — 2026-10-19` | `O-simpleSampler-v1.6.1` | no |
| O-simpleBeatmaker | 1.6.0 | `set(OSIMPLEBEATMAKER_VERSION "1.6.0")` | `## [1.6.0] — 2026-11-01` | `O-simpleBeatmaker-v1.6.0` | yes |
| O-simplePhysicalModelSynth | 1.5.0 | `set(OSIMPLEPHYSICALMODELSYNTH_VERSION "1.5.0")` | `## [1.5.0] — 2026-10-27` | `O-simplePhysicalModelSynth-v1.5.0` | yes |
| O-ParametricEQ | 0.12.1 | `set(OPEQ_VERSION 0.12.1)` | `## [0.12.1] - 2026-11-18` | none | no |
| O-Marimba | 1.16.3 | `VERSION 1.16.3` | `## [1.16.3] - 2026-10-26` | `O-Marimba-v1.16.0` | no |
| O-simpleWavetable | 1.0.4 | `VERSION "1.0.4"` | `## [1.0.4] — 2026-10-19` | `O-simpleWavetable-v1.0.2` | no |
| O-GranulatorInstrument | 1.3.2 | `VERSION 1.3.2` | `## [1.3.2] - 2026-11-14` | none | no |
| O-Bowed | 1.10.3 | `VERSION "1.10.3"` | `## [1.10.3] - 2026-10-26` | none | no |
| O-Contrabass | 1.12.3 | `VERSION 1.12.3` | `## [1.12.3] - 2026-11-03` | `O-Contrabass-v1.7.2` | no |
| O-Formant | 1.34.3 | `VERSION 1.34.3` | `## [1.34.3] — 2026-11-03` | `O-Formant-v1.34.0` | no |
| O-Reed | 1.7.1 | `VERSION "1.7.1"` | `## [1.7.1] - 2026-10-27` | `O-Reed-v1.0.2` | no |

Plan 01 notes:
- CHANGELOG heading separators vary (`-` vs `—`). Parse `^## \[(\d+\.\d+\.\d+)\]`, not the date part.
- The O-MicrotonalSampler and O-Contrabass CMake files carry a `VERSION` comment line above the real keyword, so a naive `grep -m1 VERSION` reads the comment. Match `^\s*VERSION\s+"?\d`.
- The O-AnalogEQ target name is `OuariconAnalogEQ` (its `ouaricon_add_module(OuariconAnalogEQ preset-manager)` line). It is not the PLUGINS.md spelling.
- Modules: `analog-eq-unit` 1.4.0 (`modules/effects/analog-eq-unit/module.yaml`), `vu-meter` 1.0.0, `note-expression` 1.1.2 (`modules/tuning/note-expression/module.yaml`).

### DSP-01a Crossovers (`research/linkwitz-riley-multiband-crossovers.md`)
- **Shipped code:**
  - `plugins/O-MultiBandCompressor/Source/DSP/CrossoverNetwork.h` (315 lines; header comment "Linkwitz-Riley 4th order crossover (24 dB/octave)"; LR4 = two cascaded Butterworth biquads sharing taps, built with `ArrayCoefficients<float>::makeLowPass/makeHighPass` and `butterworthQ`; 4 bands LOW/LOMID/HIMID/HIGH from 3 crossover points; the phase-compensation allpasses `allpassF2Low`, `allpassF3Low`, `allpassF3LoMid` give a 4-band sum equal to AP(f1)·AP(f2)·AP(f3); grep tokens `WR-03`, `makeAllPass`)
  - `plugins/O-MultiBandCompressor/Source/DSP/PhaseMatchChain.h` (164 lines, `allpass[3][2]`)
  - `plugins/O-MultiBandCompressor/Source/DSP/MultiBandProcessor.h` (197 lines)
  - `plugins/O-MultiBandCompressor/Source/PluginProcessor.cpp` (band solo `bpSolo`)
  - `plugins/O-MultiBandCompressor/CHANGELOG.md`
- [VERIFIED: read this session]
- **Correction:** CONTEXT lists these as `Source/{CrossoverNetwork.h,...}`. The real directory is `Source/DSP/`.
- **JUCE note:** `~/JUCE/modules/juce_dsp/processors/juce_LinkwitzRileyFilter.h` exists. The plugin does **not** use it; it hand-cascades Butterworth biquads. This is a fair Pitfalls/Alternatives line (JUCE fact from `~/JUCE`).
- **Lint hazard:** the member declarations `juce::dsp::IIR::Filter<float> lowpass1[3][2];` match `iir-default-ctor`, so do not excerpt them. Check whether the hub's IIR table already classifies O-MBC; seeding happens in `prepare`. Do not re-classify it in this doc; cite `rt-iir-default-ctor` in one sentence if relevant.
- **Plugins (D-05):** O-MultiBandCompressor (verified). Plan 01 should `git grep -l -E 'LinkwitzRiley|makeAllPass' <PIN> -- 'plugins/*/Source'` for other crossover users and drop non-crossover allpass uses.

### DSP-01b Sidechain (`research/sidechain-routing-and-detector-filtering.md`)
- **O-Comp:**
  - `plugins/O-Comp/Source/PluginProcessor.{h,cpp}`: parameters `sc_source` (choice), `sc_hpf`, `sc_lpf`, `sc_listen`; `updateSidechainFilters(float hpfFreq, float lpfFreq)`, `applySidechainFilters(int det, float input)`; `const float nyquistCeiling = static_cast<float>(currentSampleRate) * 0.45f;` then `juce::jmin(hpfFreq, nyquistCeiling)` and `ArrayCoefficients<float>::makeHighPass`. A header comment explains the AU unrouted-bus behaviour.
  - `plugins/O-Comp/CHANGELOG.md` `## [1.10.0] - 2026-09-14` "External sidechain."
  - `plugins/O-Comp/.planning/architecture.md`, `IMPROVEMENT-PLAN-v1.10.0.md` (tracked plugin-local planning; CONTEXT says O-Comp has "no research", but these exist as plan-type sources).
  - [VERIFIED: grep this session]
- **O-MBC:**
  - `Source/DSP/Compressor.h` (474 lines): per-detector `scHPF[det]` / `scLPF[det]`. `prepare` seeds them with `*juce::dsp::IIR::Coefficients<float>::makeHighPass(` (off the audio thread; the lint's `coeffs-make-rt` hits this text if it is excerpted). The update path uses `ArrayCoefficients` with the same `0.45f` Nyquist ceiling.
  - CHANGELOG 1.12.2 "per-band sidechain low-pass could build an unstable filter" (the memory `pattern_sc_filter_needs_nyquist_clamp` event).
  - O-MBC declares **only** `.withInput("Input", juce::AudioChannelSet::stereo(), true)`. It has no external key bus, so its detector is internal-key only.
  - CHANGELOG 1.9.0 changed the stereo-link detector to rectify before summing (memory: `pattern_stereo_link_must_rectify_before_summing`).
- **D-10 candidate:** `modules/effects/compressor-unit/{README.md,cpp/CompressorUnit.h}` (O-Marimba includes its `cpp` dir via `${CMAKE_SOURCE_DIR}/modules/effects/compressor-unit/cpp`). Verify at the pin whether it shares detector/SC code before giving it a row.
- **Hub links:** `host-au-unrouted-sidechain-silence`, `host-bypass-sidechain-leak` (D-04).

### DSP-01c Mid/side (`research/mid-side-processing.md`)
- **O-MBC:** `PluginProcessor.cpp` `MS_MODE` choice `{ "Off", "Mid", "Side", "Both" }`; encode `float mid = (left + right) * sqrtHalf;` / `float side = (left - right) * sqrtHalf;` (1/√2 law) [VERIFIED: grep this session].
- **Version flag:** the `## [1.7.0]` CHANGELOG entry is a preset-bank release that *uses* M/S ("Mid Focus Master"). It is not obviously the release that introduced `MS_MODE`. The doc plan must find the introducing version (`git log -S MS_MODE --oneline -- plugins/O-MultiBandCompressor/Source/PluginProcessor.cpp`, or the CHANGELOG) before writing "Shipped".
- **Gain-law probe across the D-06 sixteen** (regex over working tree; leads only):

| Plugin | Probe hit |
|---|---|
| O-Bowed, O-Contrabass, O-Gain, O-Prism, O-Strata, O-Wind | `mid = (L + R) * 0.5f; side = (L − R) * 0.5f` |
| O-Lyrica | `monoIn = (inL + inR) * 0.5f` (mono sum; probably not M/S) |
| O-MultiBandCompressor | the 1/√2 law above, plus a mono `* 0.5f` sum elsewhere |
| O-Bitrot, O-Detune, O-Octagon, O-Reed, O-ReverseDelay, O-simpleBeatmaker, O-simplePhysicalModelSynth, O-Tapestop | no encode formula matched; read each by hand |

  So the suite is inconsistent: 0.5 in most plugins, 1/√2 in O-MBC. That is the D-06 As Built finding [VERIFIED: grep this session; per-row classification ASSUMED until the doc plan reads each decode].
- **Gate lead:** memory `pattern_measure_stereo_bed_on_lr_diff` may inform "How it was verified".

### DSP-02 PolyBLEP (`research/virtual-analog-oscillators-polyblep.md`)
- **Primary:** `plugins/O-simpleSubtractive/Source/OscillatorBank.h` (215 lines). Also `SubVoice.h` (534), `PluginProcessor.{h,cpp}` (PolyBLEP mentions), `.planning/research/ARCHITECTURE.md`, `.planning/stages/2-dsp/{RESEARCH,SUMMARY,VERIFICATION}.md`.
- **Extra D-05 candidates:** `plugins/O-Prism/Source/dsp/SubOscillator.{h,cpp}` and `plugins/O-Strata/Source/dsp/SubOscillator.{h,cpp}` both define `static inline double polyBLEP (double t, double dt)`. Verify they band-limit an audible oscillator, then add rows [VERIFIED: grep this session].
- **Existing doc:** `research/wavetable-synthesis-comprehensive.md` (1403 lines) mentions PolyBLEP. Link it, do not restate it.

### DSP-03 ZDF SVF (`research/subtractive-filters-zdf-svf.md`)
- **Primary:** `plugins/O-simpleSubtractive/Source/SvfZDF.h` (119 lines). Header: "Notch = input - k·BP. All four modes from one…"; "24 dB = two SvfZDF stages cascaded at the same cutoff, resonance on stage 1"; "Self-oscillation (Phase 2.2): the NONLINEAR form applies tanh to the resonant…"; code `ic1eq = s * (knee + (1.0 - knee) * std::tanh ((a - knee) / (1.0 - knee)));` [VERIFIED: grep this session]. Also `SubVoice.h` and ARCHITECTURE §"1. Filter topology" (D-15).
- **Breadth:** about 20 plugins reference `StateVariableTPTFilter`/TPT (O-Bells, O-Bitrot, O-Octagon, O-Granulator, delay tone stages, …), mostly incidental. See Open Question 2 for the scope rule.
- **Existing doc:** `research/parametric-eq-filter-design.md` covers SVF theory.
- **JUCE:** `juce_StateVariableTPTFilter.h` and `juce_LadderFilter*` in `~/JUCE/modules/juce_dsp`.

### DSP-04 Additive (`research/additive-synthesis-partial-bank.md`)
- `plugins/O-simpleAdditive/Source/AdditiveVoice.h` (640 lines): `static constexpr int kNumPartials = 16;`, `scanSmoothed.reset (sr, 0.02);` (20 ms post-sum scan smoother), "partials above Nyquist read 0" [VERIFIED: grep this session].
- Planning: `.planning/research/ARCHITECTURE.md` (§"Smoothing / zipper avoidance"), `stages/2-dsp/SUMMARY-2.{1,2,3}.md` (no stage-2 RESEARCH/VERIFICATION tracked), `stages/4-polish/VERIFICATION.md`.
- **D-05:** check whether any other plugin runs a sine partial bank (leads: O-Bells / O-Marimba modal banks belong to the physical-model docs, not additive). Default `plugins: [O-simpleAdditive]`.

### DSP-05 Sampler / beatmaker (`research/sampler-beatmaker-design.md`)
- **O-simpleSampler:** `Source/SampleSound.h`, `Source/SampleVoice.h`, `Source/dsp/LagrangeInterpolation.h`. **Correction:** the path has a `dsp/` component. `Source/samples/piano.wav` + `LICENSE.md` (bundled sample).
- **O-MicrotonalSampler:** `Source/{MicrotonalSamplerSound.h, MicrotonalSamplerVoice.{h,cpp}, LoaderSupport.h, FilenameParser.{h,cpp}, SampleMap.h, SampleLoader.{h,cpp}, VoiceDsp.h, TriggerMapping.h, TechniqueDefaults.h, RetiredMapReaper.h}`. Its checks (`Source/tests/loop_crossfade_check.cpp`, `merge_rr_check.cpp`, `dynamics_layer_check.cpp`, `ks_default_check.cpp`, `trim_gain_check.cpp`, `aliasing_check.cpp`) are the "How it was verified" material. `PluginProcessor.h` overrides voice finding (steal policy also feeds DSP-06).
- **O-simpleBeatmaker:** `Source/{DrumVoiceEngine.h, SequencerClock.h, TimingFeelEngine.h, UnifiedTriggerRouter.h, BeatPresets.h}`. `DrumVoiceEngine.h` states "Custom per-voice structs (NOT juce::Synthesiser — these are one-shot …)".
- **Streaming:** `BufferingAudioReader`, `MemoryMappedAudioFormatReader` and `TimeSliceThread` are absent from all three `Source/` trees, so as built all three load into RAM. The `WebViewDropStreaming` hits in O-MicrotonalSampler's editor are UI drop sessions. Disk streaming goes in `## Alternatives not built` [VERIFIED: grep at HEAD this session].
- **Size:** the listed sources total about 8,811 lines, and `plugins/O-MicrotonalSampler/CHANGELOG.md` is 4,173 lines. This exceeds one context, so plan a source-digest plan (Discretion allows it; Phase 30 PROM-07 precedent).
- **Memory:** `project_o_microtonalsampler_cc_dynamic_crossfade`, `project_o_microtonalsampler_keyswitch_optin_default` (both exist).

### DSP-06 Voice allocation (`research/voice-allocation-rt-safe-stealing.md`)
- **`WtSynthesiser`:** `plugins/O-simpleWavetable/Source/WtSynthesiser.h` (117 lines) declares `class WtSynthesiser : public juce::Synthesiser`. It subclasses and overrides the stock class; it is not a rewrite. O-GranulatorInstrument references it in `Source/dsp/VoiceAllocator.h` [VERIFIED: grep this session].
- **Stock-class users** (grep `juce::Synthesiser|juce::MPESynthesiser` in `plugins/*/Source/*.{h,cpp}`):
  - O-Bassoon, O-Bells, O-Bowed, O-Contrabass, O-Formant, O-IntonationPad, O-Lyrica, O-Marimba, O-MicrotonalSampler, O-Prism, O-Reed, O-simpleAdditive, O-simpleFM, O-simpleGrain, O-simplePhysicalModelSynth, O-simpleSampler, O-simpleSubtractive, O-simpleWavetable, O-Strata, O-Wind.
  - O-simpleBeatmaker is excluded: comment-only, so DROP.
  - Steal-related overrides (`findFreeVoice` / `findVoiceToSteal` / `setNoteStealingEnabled`) appear in O-Bassoon (`Source/BassoonSynthesiser.h`), O-Contrabass, O-MicrotonalSampler, O-simpleAdditive, O-simpleFM, O-simpleGrain, O-simplePhysicalModelSynth, O-simpleSampler, O-simpleSubtractive and O-simpleWavetable (each `PluginProcessor.*`).
  - The hub's `rt-stock-synthesiser` matrix (STATE: "10 plugins") is the open/fixed authority. Do not duplicate it (D-18).
  - O-Bassoon is FUT-DREED territory, but a steal-policy row is in scope for DSP-06 if verified. Planner's call; recommend a row (D-05 says every verified user).
- **MPE:** O-Bowed, O-Contrabass, O-Formant, O-Reed [VERIFIED: grep this session].
- **note-expression** (`modules/tuning/note-expression`, `version: 1.1.2`): CMake consumers are O-Bassoon, O-Bells, O-Bowed, O-Contrabass, O-Formant, O-GranulatorInstrument, O-IntonationPad, O-Lyrica, O-MicrotonalSampler, O-Prism, O-Reed, O-Strata, O-Wind. That is **13 plugins**; the other 2 of CONTEXT's "15" are `plugins/O-Bowed/tests/render-harness/CMakeLists.txt` and `plugins/O-Contrabass/tests/render-harness/CMakeLists.txt`. Use the `':(glob)plugins/*/CMakeLists.txt'` pathspec (30-REVIEW IN-05).
- **Lint:** `stock-synthesiser` patterns are `juce::Synthesiser\b`, `\bSynthesiser\s+\w+\s*;` and `` `Synthesiser` ``. D-13 permits naming the class, but every body line carrying `juce::Synthesiser` is a warn. Options:
  - (a) write "the stock JUCE synthesiser class" in prose, with `juce::MPESynthesiser` and `WtSynthesiser` spelled freely (neither matches);
  - (b) a README-form suppression per line/fence, e.g. `<!-- research-lint: allow stock-synthesiser reason="names the class under comparison; trap linked to rt-stock-synthesiser" -->`.

  Recommend (a) in prose and (b) only for the D-19 comparison table row. Also avoid `juce::Synthesiser` as an As Built grep token.

### DSP-07 Metering (`research/metering-ballistics-true-peak.md`), lead corrected
- **Processor side** (block peaks, no ballistics):
  - O-AnalogEQ `PluginProcessor.cpp`: `peakLevel = std::max(peakLevel, buffer.getMagnitude(...))` → `outputLevelDB`.
  - O-Comp `PluginProcessor.cpp`: `outputLevelDB.store(juce::Decibels::gainToDecibels(peakOutputLevel, -60.0f))`, plus `peakGainReduction`.
  - O-MBC: `outputLevelL.store(outputMaxL, ...)` and `grMeters[4]`.
  - O-Comp's `attackCoeff = 1.0f - std::exp(-1.0f / (attackTimeMs * sampleRate / 1000))` and O-MBC `Compressor.h` `attackCoeff = std::exp(...)` are **compressor detector** constants, not meter ballistics. Note also the two plugins use opposite coefficient conventions (`1 − e^x` vs `e^x`). That belongs in the sidechain doc's detector section, or Pitfalls.

  [VERIFIED: grep this session]
- **UI side (ballistics):**
  - `plugins/O-AnalogEQ/Source/ui/public/index.html`: `const VU_ATTACK_SPEED = 0.5;`, `const VU_DECAY_SPEED = 0.08;`, `VU_SNAP_THRESHOLD = 2.0`. These are per-frame lerp factors, so the time constant depends on display frame rate: a derived Key-number and a Pitfall.
  - `plugins/O-ParametricEQ/Source/ui/public/index.html`: "Ballistics in dB per second, from the frame's dt (s), so 60 Hz and 120 Hz displays agree", peak hold (`holdS`), `METER_LO = -60, METER_HI = 6`. The editor holds the peak via `opeq::PeakHold::depthFor(...)` (`Source/PluginEditor.cpp`).
  - O-ParametricEQ gate: `plugins/O-ParametricEQ/tests/meter-ballistics/{run.sh,ballistics.mjs}` ("the page's meterStep at 60 and 120 Hz").
  - O-Comp and O-MBC UI meter smoothing: none found by grep. The doc plan reads their JS.
- **`vu-meter` module:**
  - `modules/metering/vu-meter/{README.md,module.yaml,cpp/VUMeterBridge.h,js/vu-meter.js}`, version 1.0.0.
  - **No plugin `CMakeLists.txt` links it** (only O-ParametricEQ `.planning/stages/3-gui/*-bench/CMakeLists.txt`).
  - `module.yaml` `used_by` lists `OuariconComp`, `OuariconAnalogEQ`, `OuariconMarimba` (stale target-name spellings).
  - Text hits for the module appear in `plugins/O-AnalogEQ/Source/ui/public/index.html`, `plugins/O-AnalogSaturation/Source/ui/public/index.html` and `plugins/O-Marimba/Source/ui/public/{index.html,js/app.js}`, probably inlined copies.
  - **O-ParametricEQ does not use the module**, which refutes D-09's lead. It still qualifies for `plugins:` by its own verified ballistics. O-AnalogSaturation is a new D-05 candidate.

  [VERIFIED: grep this session]
- **True-peak / LUFS:** no plugin found implementing them (lead stands; Plan 01 confirms with `git grep -i -E 'true.?peak|BS\.?1770|LUFS' <PIN> -- 'plugins/*/Source'`).
- **Memory candidates:** `pattern_vu_meter_needs_program_level_reference`, `pattern_meter_reference_mark_must_contrast_with_bar_fill` (UI; at most one As Built mention), `pattern_ruler_outside_the_bordered_box_drifts_linearly` (UI). All exist.

### DSP-08 Analog EQ (`research/analog-eq-modelling.md`)
- **O-AnalogEQ:**
  - `Source/PluginProcessor.{h,cpp}`: `using ArrayCoeffs = juce::dsp::IIR::ArrayCoefficients<float>;`, `saturation.functionToUse = [](float x) { return std::tanh(x * 0.5f) * 2.0f; };` ("2.0x post-gain compensates for tanh compression"), `kSmoothingSeconds = 0.03f`.
  - Band frequency ranges: LF 30–500 Hz (default 100), LMF 100–2000 Hz (default 500), skew 0.3. `lmf_q` is a Choice.
  - `plugins/O-AnalogEQ/.planning/architecture.md` (tracked), `CHANGELOG.md`.
- **Module (`modules/effects/analog-eq-unit/cpp/AnalogEQUnit.h`, 1.4.0):**
  - `using IIRCoefficients = juce::dsp::IIR::Coefficients<float>;` and `ProcessorDuplicator<IIRFilter, IIRCoefficients>`.
  - Inside `process()` it does `*lfFilter.state = *IIRCoefficients::makeLowShelf(...)` (also `makePeakFilter` ×2, `makeHighShelf`). Q 0.707 for the shelves.
  - It also does `parameters.getRawParameterValue(paramPrefix + "lf_freq")`. That is a `juce::String` concatenation on the audio thread, a second allocation finding.
  - Same `std::tanh(x * 0.5f) * 2.0f`.
  - **D-07 defect lead CONFIRMED at HEAD.**

  [VERIFIED: read this session]
- **Lint blind spot:** `coeffs-make-rt`'s pattern `(?<!Array)(?<!IIR)Coefficients(<[^>]*>)?::make\w+` exempts `IIRCoefficients::make*`, because it assumes the legacy value-type class. The module's alias is the allocating class, so the lint cannot see this defect. Consequences:
  - An excerpt would be lint-clean but still wrong.
  - The independent scan (`Coefficients[^:]{0,20}::make`) *will* hit it.
  - Record this in SUMMARY table D, and as a Phase 33 lint-gap request (not fixed here).
- **O-Marimba** includes `${CMAKE_SOURCE_DIR}/modules/effects/analog-eq-unit/cpp` and `.../compressor-unit/cpp` via include dirs and copies the module JS. It does not use `ouaricon_add_module`. D-07 "used only by O-Marimba" holds (the CMake grep returns only O-Marimba).

### DSP-09 Karplus-Strong (`research/karplus-strong-simple-physical-models.md`)
- `plugins/O-simplePhysicalModelSynth/Source/`: `StringResonator.h` (215 lines), `ModalResonator.h` (173), `PositionComb.h` (79), `PluckExciter.h` (96), `StrikeExciter.h` (98), `OnePoleLPF.h` (62), `PhysicalModelVoice.h` (362), `BowExciter.h` (85; one sentence + link only).
- Full stage set tracked: `.planning/research/ARCHITECTURE.md`, `stages/{1..4}/{CONTEXT,PLAN,RESEARCH,SUMMARY,VERIFICATION}.md`.
- `CMakeLists.txt` has `ouaricon_add_module(O-simplePhysicalModelSynth bow-friction)`.
- [VERIFIED: ls/wc this session]
- **Existing docs:** `research/physical-modeling-research-agent-3-physical-modelling-optimization.md` (KS theory), `research/bow-string-friction-models.md` (`status: as-built-noted`), `research/mallet-percussion-physical-modeling.md` (strike/modal).

### Skipped (untracked or modified at HEAD; Plan 01 re-runs `git status --porcelain`)
- `M modules/registry.yaml`: never a source (read-only lead at most). Its `used_by` is known stale (memory: `project_grain_engine_module`, `project_eb_garamond_registry_used_by_drift`). Count consumers from CMake.
- `M .claude/agent-memory/{dsp,gui,research-planning}-agent.md`, `?? .claude/compaction-snapshot.md`, `?? .planning/state.json`.
- `?? plugins/O-GrainScatter/.planning/improvements/adaptive-grain-length/nielsen-dafx26.txt`: still **not gitignored** (`git check-ignore` rc=1 this session; 30-REVIEW CR-01 open). Never open, never stage.
- `?? plugins/O-GranulatorInstrument/.planning/stages/3-gui/gate-report.json`.
- None of the nine SC1 plugins, nor O-ParametricEQ, has a modified tracked file at HEAD.

## Existing research overlap (D-14)

| Existing doc | Lines | Status | Relation |
|---|---|---|---|
| `research/dynamics-processing-compression-limiting.md` | 1291 | current | Compressor/crossover/true-peak theory; link from DSP-01a/b, DSP-07 |
| `research/gain-staging-metering-loudness-textbook-research.md` | 341 | current | Metering theory; link from DSP-07 |
| `research/parametric-eq-filter-design.md` | 1017 | current | SVF / RBJ theory; link from DSP-03, DSP-08 |
| `research/wavetable-synthesis-comprehensive.md` | 1403 | current | PolyBLEP, mipmaps, voice steal; link from DSP-02, DSP-06 |
| `research/physical-modeling-research-agent-3-physical-modelling-optimization.md` | 1063 | current | KS theory; link from DSP-09 |
| `research/bow-string-friction-models.md` | 1015 | as-built-noted | Bow exciter link (D-20) |
| `research/mallet-percussion-physical-modeling.md` | 956 | current | Strike / modal; link from DSP-09 |
| `research/multi-stage-decay-envelopes-comparison.md` | 277 | current | Envelopes (DSP-05 amp envelope, if mentioned) |
| `research/juce8-realtime-safety-traps.md` | 591 | current (hub) | `rt-` anchors |
| `research/host-format-quirks.md` | 329 | current (hub) | `host-` anchors |
| `research/agpl-licensing-dependencies.md` | 235 | current (hub) | `lic-` only if a dependency is named (the bundled O-simpleSampler `piano.wav` licence is a possible case) |
| `research/fm-phase-modulation-synthesis-o-simplefm.md` | — | — | Worked `## As Built` form (Phase 30 read_first) |
| `research/O-Bowed-research-synthesis.md`, `O-Contrabass-research-synthesis.md`, `O-Reed-research-synthesis.md` | — | — | MPE plugin context for DSP-06 D-19 (read only if needed) |

[VERIFIED: file existence, line counts and `status:` read this session.] None of the eleven target files exists. The corpus has 105 `research/*.md` files at HEAD, so after Phase 31 the corpus check should report 116 docs, assuming Phase 32 has not landed concurrently. Read the count from disk; do not hard-code it.

Phase 30 sibling docs that may be linked directly (they predate this phase, so D-24 does not apply): `research/grain-engine-module-as-built.md`, `research/polyphonic-granular-instrument-design.md` (O-GranulatorInstrument voice allocation, DSP-06), `research/band-limited-grain-reader-mipmap-polyphase.md` (sampler interpolation comparison, DSP-05).

## Memory slugs (existence verified this session by file name)

All exist: `critical_juce_synthesiser_voice_steal_allocates`, `pattern_voice_steal_returns_same_pitch_hides_string_change`, `pattern_note_expression_module_same_block_pitch_keyed`, `project_o_lyrica_spike_reference`, `critical_au_hands_unrouted_sidechain_silence`, `critical_juce_base_bypass_leaks_sidechain_main_input`, `pattern_sc_filter_needs_nyquist_clamp`, `pattern_biquad_family_switch_and_near_nyquist_park_click`, `critical_iir_filter_default_ctor_is_first_order`, `project_o_microtonalsampler_cc_dynamic_crossfade`, `project_o_microtonalsampler_keyswitch_optin_default`, `critical_juce_oversampling_4x_fir_latency_is_fractional`, `pattern_new_lint_zero_must_agree_with_independent_scan`, `pattern_gate_stimulus_below_threshold_is_vacuous`, `index_dsp_module_bugs`, `pattern_arraycoefficients_rt_safe_iir`, `critical_juce_windowedsinc_dc_gain_is_0990`.

Additional relevant slugs found: `pattern_stereo_link_must_rectify_before_summing` (DSP-01b), `pattern_measure_stereo_bed_on_lr_diff` (DSP-01c gate), `pattern_vu_meter_needs_program_level_reference` and `pattern_meter_reference_mark_must_contrast_with_bar_fill` (DSP-07), `pattern_stereo_in_mono_out_buffer_width_lies` (DSP-01b/c), `pattern_grain_steal_fade_move_to_spare_slot` (DSP-06), `critical_juce_adsr_setparameters_in_release_resets_and_noteoff_restarts` and `pattern_adsr_setparameters_per_block_kills_release` (DSP-05/06 release tails), `pattern_oversampler_overruns_on_oversized_host_block` (DSP-07 true-peak alternative).

Citation form: `(memory: \`<slug>\`)`, outside fences. The lint checks the slug exists by file name [VERIFIED: README §Citations].

## External references (candidates; fetch at execution time, D-11)

None were fetched this session. Every URL below is `[ASSUMED]` as to exact address and must be fetched by the executor, or the claim tagged `[UNVERIFIED]`. Prefer publisher, DOI or author pages.

| Doc | Candidate primary | URL |
|---|---|---|
| DSP-01a | Linkwitz, "Active Crossover Networks for Noncoincident Drivers", JAES 24(1), 1976 | https://www.aes.org/e-lib/browse.cfm?elib=2649 ; author site https://www.linkwitzlab.com/crossovers.htm |
| DSP-01a | Rane Note 160, "Linkwitz-Riley Crossovers: A Primer" | https://www.ranecommercial.com/legacy/note160.html |
| DSP-01a (FIR alternative) | Smith, *Introduction to Digital Filters* (linear-phase FIR) | https://ccrma.stanford.edu/~jos/filters/ |
| DSP-01b | (theory link to the existing dynamics doc; external optional) Giannoulis, Massberg, Reiss, "Digital Dynamic Range Compressor Design — A Tutorial and Analysis", JAES 2012 | https://www.eecs.qmul.ac.uk/~josh/documents/2012/GiannoulisMassbergReiss-dynamicrangecompression-JAES2012.pdf |
| DSP-01c | Blumlein patent GB 394,325 (M/S origin), or AES/Rane M/S primer | https://patents.google.com/patent/GB394325A/en |
| DSP-02 | Välimäki & Huovilainen, "Antialiasing Oscillators in Subtractive Synthesis", IEEE Signal Processing Magazine 24(2), 2007 | https://doi.org/10.1109/MSP.2007.323276 |
| DSP-02 | Esqueda, Välimäki, Bilbao, "Rounding Corners with BLAMP", DAFx-16 | https://www.dafx.de/paper-archive/2016/dafxpapers/18-DAFx-16_paper_33-PN.pdf |
| DSP-03 | Zavalishin, *The Art of VA Filter Design* rev. 2.1.x | https://www.native-instruments.com/fileadmin/ni_media/downloads/pdf/VAFilterDesign_2.1.0.pdf |
| DSP-03 | Simper (Cytomic), "Linear Trapezoidal Integrated SVF" | https://cytomic.com/files/dsp/SvfLinearTrapOptimised2.pdf |
| DSP-04 | Smith, *Spectral Audio Signal Processing* (additive / sinusoidal modelling) | https://ccrma.stanford.edu/~jos/sasp/ |
| DSP-05 | (disk-streaming alternative) cite the JUCE source `~/JUCE/modules/juce_audio_formats/format/juce_BufferingAudioFormatReader.h` per 28 D-16 rather than a web page | local |
| DSP-07 | ITU-R BS.1770 (current revision) | https://www.itu.int/rec/R-REC-BS.1770 |
| DSP-07 | IEC 60268-17 (VU meter, 300 ms) | https://webstore.iec.ch/publication/1216 (catalogue page; standard text paywalled, so cite the catalogue entry and mark detail `[UNVERIFIED]`) |
| DSP-07 | EBU R 128 / Tech 3341 | https://tech.ebu.ch/publications/r128 |
| DSP-08 | Bristow-Johnson, Audio EQ Cookbook (W3C note) | https://www.w3.org/TR/audio-eq-cookbook/ |
| DSP-08 (alternatives) | Vicanek, "Matched Second Order Digital Filters" | https://www.vicanek.de/articles/BiquadFits.pdf |
| DSP-09 | Karplus & Strong, "Digital Synthesis of Plucked-String and Drum Timbres", CMJ 7(2), 1983 | https://doi.org/10.2307/3680062 |
| DSP-09 | Jaffe & Smith, "Extensions of the Karplus-Strong Plucked-String Algorithm", CMJ 7(2), 1983 | https://doi.org/10.2307/3680063 |
| DSP-09 | Smith, *Physical Audio Signal Processing* | https://ccrma.stanford.edu/~jos/pasp/ |

DOIs for CMJ 7(2) (JSTOR stable IDs 3680062/3680063) and the AES e-lib number 2649 are from training memory [ASSUMED]. Verify them on fetch; if they do not resolve, cite the title + venue with `[UNVERIFIED]`.

## Architecture Patterns

### System flow (how one doc gets made)

```
PIN (Plan 01) ──► 31-MANIFEST.md (sources, verified/dropped plugins, versions/tags, skipped)
      │
      ▼
doc plan: git show <PIN>:<path> ──► SUMMARY table A (claim ledger, authority order D-23)
      │                                 │
      │                                 ▼
      ├─► write research/<f>.md (frontmatter w/o stamp → preamble → Sources → body → Key numbers → As Built)
      │         │
      │         ▼
      │   validator ─► lint (pre-stamp) ─► independent grep scan ─► test --doc --allow-unstamped
      │         │
      │         ▼
      │   claim-check (table C) ─► insert last_verified/juce_version + verify-freshness.py <doc>
      │         │
      │         ▼
      │   strict lint (error 0 / warn 0) ─► test --doc ─► single-path commit (31-NN)
      │
      ▼
SUMMARY tables E (sibling links), F (See-also requests), G (defects / memory disagreements)
      │
      ▼
Orchestrator: apply sibling links ─► 31-LINK-REQUESTS.md ─► regenerate index once ─► corpus check ─► full test ─► commit
```

### Recommended wave decomposition

| Wave | Plans | Content | Concurrency |
|---|---|---|---|
| 1 | 31-01 | PIN, `31-MANIFEST.md` (per-doc sources, D-05/D-06 verified/dropped tables, versions/tags, lead-correction table, skipped), `test-phase31-gap-docs.sh` | 1 |
| 2 (batch 2a) | 31-02 crossovers, 31-03 sidechain, 31-04 mid/side | dynamics/stereo family | 3 |
| 3 (batch 2b) | 31-05 metering, 31-06 analog EQ, 31-07 DSP-05 source digest (`31-DSP05-DIGEST.md`, sampler + beatmaker) | dynamics family tail + instrument digest | 3 |
| 4 (batch 2c) | 31-08 PolyBLEP, 31-09 ZDF SVF, 31-10 additive | synthesis family | 3 |
| 5 (batch 2d) | 31-11 Karplus-Strong, 31-12 sampler/beatmaker doc (reads the digest), 31-13 voice allocation | synthesis tail + instruments | 3 |
| 6 | 31-14 orchestrator | sibling links (D-24), `31-LINK-REQUESTS.md`, index regeneration + commit, corpus check, full phase test, SC evidence | 1 |

**Batching notes:**
- DSP-02 and DSP-03 both read `O-simpleSubtractive` sources. That is fine (read-only); they write different files.
- Placing 31-05/31-06 alongside the DSP-05 digest keeps the cap of three.
- If the planner prefers strict family batches, `[01a,01b,01c] [07,08] [02,03,04] [09] [digest] [05,06]` also works, at the cost of more waves.
- Per D-25, the batch edges are scheduling edges, not data dependencies. Copy Phase 30's `coupling_justified:` notes.

### Pattern: per-doc protocol
Reuse `30-01-PLAN.md` `<doc_protocol>` D0–D13, amended:
- **D3:** no `promoted_from`. Key order `title, created, summary, domain, type, keywords, stages, agents, status, plugins` (stamp keys inserted at D10). `type: algorithm` except DSP-05/06 (`reference` permitted).
- **D5:** Sources roles per D-12: `shipped code / module README / plugin research / CHANGELOG / memory slug / external`. No "primary" row.
- **D6:** body hygiene per D-13, plus the DSP-06 class-name relaxation, plus the optional `## Alternatives not built` and DSP-08's `## Module variant`. Where `## Module variant` sits in the order is unspecified; see Open Question 3.
- **D9:** As Built Status vocabulary. See Open Question 1 (CONTEXT's row of record uses `current`).
- **D13:** keep tables A, C, D, E, F, G, H. Replace B with "CHANGELOG entries that change the technique, per plugin". Add table J, "candidate plugins verified / dropped with evidence" (D-05).

### Anti-Patterns to Avoid
- **Citing CONTEXT paths verbatim:** `plugins/O-MultiBandCompressor/Source/CrossoverNetwork.h` and `plugins/O-simpleSampler/Source/LagrangeInterpolation.h` do not exist. Take paths from the manifest only.
- **Counting consumers with `plugins/*/CMakeLists.txt` as a plain pathspec:** `*` crosses `/` in git pathspecs, which double-counts the render harnesses (note-expression 15 vs 13; 30-REVIEW IN-05). Use `':(glob)plugins/*/CMakeLists.txt'`.
- **Reading `modules/registry.yaml` or `module.yaml` `used_by` as adoption:** both are stale (vu-meter lists three plugins, none of which links it in CMake).
- **Treating compressor detector attack/release as meter ballistics** (DSP-07 lead error).
- **Backticking trapped APIs in prose** (`` `IIR::Filter` ``, `` `Synthesiser` ``, `` `dsp::Oversampling` ``). The lint flags them; use plain words plus the hub link.

## Don't Hand-Roll

| Problem | Don't Build | Use Instead | Why |
|---------|-------------|-------------|-----|
| Stamping freshness | hand-written `last_verified` | `verify-freshness.py research/<f>.md` | Contract; `--all` disabled |
| Checking memory slugs / repo paths / pins | ad-hoc greps as the gate | `research-lint.py` (citation rules) | One contract; CHECK 12 runs it |
| Phase test | new script structure | clone `test-phase30-promotions.sh` (`case`/`negctl`/POSCTL, `python3 -I`) | D-27; reviewed shape |
| Index | manual edits to `.claude/resource-index.json` | the hook / generator, committed once by the orchestrator | Milestone Rules |
| JUCE facts | web docs | `~/JUCE` 8.0.15 source | 28 D-16 |

## Common Pitfalls

### Pitfall 1: Lint-blind allocation through a type alias
**What goes wrong:** `IIRCoefficients::make*` (an alias of the allocating `juce::dsp::IIR::Coefficients<float>`) is exempt from `coeffs-make-rt` by its `(?<!IIR)` lookbehind.
**How to avoid:** DSP-08 states the defect in plain words with the `rt-coeffs-make-rt` link. Table D records the scan hit the lint missed. File a Phase 33 lint-gap request.
**Warning sign:** lint 0, but the `Coefficients[^:]{0,20}::make` scan hits.

### Pitfall 2: Default-constructed filter members in excerpts
**What goes wrong:** excerpting `CrossoverNetwork.h` / `PhaseMatchChain.h` members trips `iir-default-ctor`.
**How to avoid:** excerpt the `processSplit` signal flow or the `makeAllPass` comment block, not the member list. Or use labelled pseudocode.

### Pitfall 3: Stale scout leads
CONTEXT leads were taken at `c417caba3032`. At HEAD, eight were refuted or changed (table below). The manifest must carry a confirmed/refuted/changed column (Milestone Rules: re-verify every audit row).

| Lead | At HEAD |
|---|---|
| O-MBC sources at `Source/` | changed: `Source/DSP/` |
| `LagrangeInterpolation.h` at `Source/` | changed: `Source/dsp/` |
| vu-meter in O-ParametricEQ | refuted: no plugin links vu-meter; O-PEQ has its own ballistics |
| O-Comp/O-MBC/O-AnalogEQ "each roll attack/release" meter coefficients | refuted for the processors (block peaks); ballistics are in JS (O-AnalogEQ, O-PEQ) |
| analog-eq-unit `make*` allocates | confirmed (via alias, in `process()`), plus a String concat |
| note-expression 15 consumers | changed: 13 plugins + 2 render harnesses |
| 7 of the 9 use the stock Synthesiser | changed: O-simpleBeatmaker is comment-only; 6 of the 9 (Subtractive, Additive, Sampler, MicrotonalSampler, PhysicalModelSynth, plus none of the effects) |
| M/S added in O-MBC v1.7.0 | unverified: 1.7.0 is a preset release using M/S |
| No streaming in samplers | confirmed |
| No true-peak | confirmed at HEAD (grep) |

### Pitfall 4: Body names a plugin through As Built-style shorthand
The A4 check rejects any PLUGINS.md name, `plugins/` path or semver triple (other than `8.0.15`) in sections 3–8. Divergences (gain law, ballistics, steal policy) belong in As Built's Divergence column.

### Pitfall 5: Gate controls that cannot fail (Phase 30 review)
- WR-01: use `--no-renames` in commit-scope extraction.
- WR-02/03: the "resolves at PIN" negative control must use a path that exists at HEAD but not at PIN. One of the eleven new docs is the natural choice.
- WR-04: one NEGCTL per predicate, not per class: plugins-union coverage, the `Verified … at` line, the first/last heading, rt/host link presence, Key-numbers Kind and row count.
- WR-06: run the real git extraction in a control.
- IN-05: glob pathspec.
- IN-06: count SKIPs in the final line.
- IN-07: widen the line-citation regex (`#L120`, `:L120`, `line 120`).

### Pitfall 6: Shared index files and concurrent Phase 32
`.claude/resource-index.json` and `.claude/frontmatter-issues.txt` change on every research edit, including Phase 32's. Doc plans never stage them. The orchestrator regenerates them once and commits them by explicit path, after `git log` and `git status` checks.

### Pitfall 7: The DAFx paper is still ungitignored
Path-scoped commits of `research/<f>.md` cannot pick it up. Never use a `plugins/O-GrainScatter` pathspec.

### Pitfall 8: Version reads
Use the `set(<X>_VERSION ...)` value when `project(VERSION ${...})`. Skip comment lines containing `VERSION`. The CHANGELOG heading dash varies. Published means a tag ≥ the pin version (`sort -V`).

### Pitfall 9: Frame-rate-dependent meter constants
Per-frame lerp factors (O-AnalogEQ 0.5 / 0.08) give time constants that change between 60 and 120 Hz displays. State the derived time constant at a stated frame rate, Kind `derived`, and compare it with the VU 300 ms figure only as derived.

## Code Examples

Excerpts must come from shipped code at the PIN (≤ ~15 lines, caption "Excerpt at `<PIN>` (Sources: <role>; grep `<token>`)"). Lint-safe candidates seen at HEAD:
- DSP-01a: the `WR-03` comment block in `CrossoverNetwork.h` explaining AP(f1)·AP(f2)·AP(f3), and the `processSplit` per-sample chain (no member declarations).
- DSP-01b: O-Comp's `nyquistCeiling` / `jmin` / `ArrayCoefficients<float>::makeHighPass` block (grep `nyquistCeiling`).
- DSP-01c: O-MBC's `sqrtHalf` encode lines (grep `sqrtHalf`).
- DSP-03: the `ic1eq = s * (knee + (1.0 - knee) * std::tanh (...))` resonant-integrator line (grep `knee`).
- DSP-08: the `saturation.functionToUse` lambda (grep `functionToUse`). Do **not** excerpt the module's `IIRCoefficients::make*` lines. Describe them instead.

## State of the Art

| Old Approach | Current Approach | Impact |
|---|---|---|
| Naive oscillator waveforms | PolyBLEP/BLAMP residual correction (Välimäki 2007; Esqueda 2016) | DSP-02 as built |
| Bilinear biquad SVF (Chamberlin) | ZDF/TPT SVF (Zavalishin; Simper) | DSP-03 as built |
| VU/PPM-only metering | BS.1770 true-peak + LUFS | Not built anywhere (DSP-07 Alternatives) |

[ASSUMED: dates and attributions from training knowledge; confirm on fetch.]

## Assumptions Log

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|
| A1 | External URLs/DOIs listed resolve as stated | External references | Executor tags `[UNVERIFIED]`; no plan breakage |
| A2 | M/S per-plugin classification from a regex probe | DSP-01c inventory | Wrong verified/dropped set; the doc plan reads each decode |
| A3 | O-Prism / O-Strata PolyBLEP is an audible sub-oscillator | DSP-02 | Extra or missing As Built rows |
| A4 | O-AnalogSaturation / O-Marimba / O-AnalogEQ JS is an inlined vu-meter copy | DSP-07 | Wrong `plugins:` for metering |
| A5 | compressor-unit shares detector code with the sidechain doc's subject | DSP-01b / D-10 | Row placed in the wrong doc |
| A6 | All findings above hold at the eventual PIN (HEAD will move) | All | Plan 01 must re-run the probes at PIN |
| A7 | Additive is O-simpleAdditive only | DSP-04 | Missing D-05 rows |

## Open Questions

1. **As Built Status vocabulary.**
   - What we know: Phase 29/30 tests accept `shipped / shipped as written / shipped differently / not built`. CONTEXT's M/S row of record puts `current` in the Status column.
   - Recommendation: keep the Phase 30 vocabulary (the row of record's "current" is the doc status, not a row Status), and have the Phase 31 test enforce it. Use `shipped` or `shipped differently` for M/S rows.
2. **DSP-03 `plugins:` breadth.**
   - What we know: about 20 plugins use JUCE's TPT SVF for incidental filtering.
   - Recommendation: the D-05 rule for DSP-03 is "a resonant ZDF/TPT SVF in the voice's subtractive tone path". Incidental tone, sidechain and air filters are dropped, with the reason in table J. Expect `[O-simpleSubtractive]`, plus any synth whose voice filter is a TPT SVF (Plan 01 checks O-simpleWavetable, O-Prism, O-Strata and O-IntonationPad voice filters).
3. **Where `## Module variant` sits.**
   - D-12 does not place it. Recommendation: after `## Pitfalls` and before `## Alternatives not built`, or right after `## Algorithm`. Fix one order in the test's DSP-08 profile and exempt the section from A4 body hygiene (D-13 allows plugin names there).
4. **O-Bassoon in DSP-06.**
   - It has its own `BassoonSynthesiser.h` but FUT-DREED defers its doc. Recommendation: a steal-policy row is in scope (D-05). The double-reed doc stays deferred.
5. **Which version introduced O-MBC `MS_MODE`.**
   - The doc plan resolves this with `git log -S` / the CHANGELOG at the PIN.

## Environment Availability

| Dependency | Required By | Available | Version | Fallback |
|------------|------------|-----------|---------|----------|
| python3 | validator, lint, freshness, phase test | ✓ | 3.14 (framework build) | — |
| PyYAML | lint, phase test | ✓ | 6.0.3 | — |
| git | pin, `git show`, tags | ✓ | — | — |
| node | none required (O-PEQ ballistics gate is described, not re-run) | ✓ | v24.19.0 | — |
| `~/JUCE` checkout | JUCE fact checks | ✓ | pin `8.0.15` in `.github/juce-version.txt` | — |
| Memory directory | `memory-slug-missing` rule | ✓ (present) | — | rule skips silently if absent; do not rely on that |
| Network (external fetch) | D-11 citations | intermittent (coordinator reported ENOTFOUND) | — | `[UNVERIFIED]` tag |

**Missing dependencies with no fallback:** none.

## Validation Architecture

### Test Framework
| Property | Value |
|----------|-------|
| Framework | bash + `python3 -I` assertion script (`case` / `negctl` / POSCTL), as in `test-phase30-promotions.sh` |
| Config file | none; PIN read from `31-MANIFEST.md` (`(?m)^PIN: \x60([0-9a-f]{12})\x60$`) |
| Quick run command | `bash .claude/scripts/tests/test-phase31-gap-docs.sh --doc research/<f>.md [--allow-unstamped] [--skip-length]` |
| Full suite command | `bash .claude/scripts/tests/test-phase31-gap-docs.sh && bash .claude/scripts/check-research-corpus.sh` |

### Phase Requirements → Test Map
| Req ID | Behavior | Test Type | Automated Command | Failure signal | File Exists? |
|--------|----------|-----------|-------------------|----------------|-------------|
| DSP-01..09 (SC1) | Eleven files exist with `plugins` and `status: current`; the `plugins:` union ⊇ the nine SC1 plugins; every name is in PLUGINS.md | phase test A1 | `bash .claude/scripts/tests/test-phase31-gap-docs.sh` | `FAIL A1 …` / `FAIL coverage missing O-…` | ❌ Wave 0 (Plan 01) |
| SC2 sources on first screen | `## Sources` is the first `##`, a Path·Role table, `All paths read at \`<PIN>\`.`, every backticked path resolves at PIN | phase test A2 | same, `--doc` | `FAIL A2 …` | ❌ Plan 01 |
| SC2 citation checker green | repo-path / memory-slug / dep-version 0 errors | lint | `python3 .claude/scripts/research-lint.py research/<f>.md` (strict reading) | any `error` / `warn` line | ✅ |
| SC2 externals | every external fact has `(URL, fetched yyyy-mm-dd)` or `[UNVERIFIED]` | phase test A5 (new): `https?://` lines without `fetched \d{4}-\d{2}-\d{2}` | same | `FAIL A5 url-without-fetch-date` | ❌ Plan 01 |
| SC3 RT/host links | DSP-06 contains `juce8-realtime-safety-traps.md#rt-stock-synthesiser`; sidechain doc contains `host-format-quirks.md#host-(au-unrouted-sidechain-silence\|bypass-sidechain-leak)`; DSP-08 contains `#rt-coeffs-make-rt` | phase test A6 | same | `FAIL A6 missing rt-stock-synthesiser link` | ❌ Plan 01 |
| SC3 lint 0 | 0 errors per doc; independent scan agrees | lint + grep | gate (b) + (c) above | unexplained scan hit (judgment, table D) | ✅ |
| SC4 length/shape | 150–600 lines; last `##` is `## As Built` with `Verified \d{4}-\d{2}-\d{2} at \`<PIN>\`.`; As Built header and Status vocabulary | phase test A2 | same | `FAIL A2 length 612` | ❌ Plan 01 |
| SC4 key numbers | header `\| Quantity \| Value \| Conditions \| Source \| Kind \|`, ≥ 4 rows, Kind ∈ {measured as built, derived, prototype} | phase test A3 | same | `FAIL A3` | ❌ Plan 01 |
| D-13 body hygiene | sections 3–8 (plus preamble) carry no PLUGINS.md name, `plugins/` path, decision id, or semver other than the JUCE pin; `## Module variant` and `## As Built` exempt | phase test A4 | same | `FAIL A4 plugin name in Algorithm` | ❌ Plan 01 |
| SC4 validator | frontmatter valid | validator | `python3 .claude/hooks/validators/validate-research-frontmatter.py research/<f>.md` | exit 2 / `FRONTMATTER ERROR` | ✅ |
| SC4 corpus | corpus check exits 0 | corpus | `bash .claude/scripts/check-research-corpus.sh` | non-zero exit; `CHECK n` on stderr | ✅ |
| Create-only | no `(31-NN)` commit touches `plugins/`, `modules/`, agent memory, state.json, the paper or gate-report.json (`--no-renames`); each doc has exactly one commit naming only itself | phase test A7 | same | `FAIL A7 …` | ❌ Plan 01 |
| Stamp | `last_verified` and `juce_version == 8.0.15` | phase test A1 (off with `--allow-unstamped`) | same | `FAIL A1 unstamped` | ❌ Plan 01 |

Negative controls (one per predicate):
- drop a SC1 plugin from the union;
- a path present at HEAD but absent at PIN (one of the eleven docs) in Sources;
- an `## Extra` section after As Built;
- a wrong sha in the Verified line;
- `O-Comp` inserted into Algorithm;
- `D-12` inserted;
- `Foo.h:120` and `Foo.h#L120`;
- `1.14.2` in Problem;
- remove the rt link from DSP-06;
- remove the host link from the sidechain doc;
- a Kind `target`;
- a 3-row Key numbers table;
- a URL without a fetch date;
- a synthetic commit file list holding `plugins/O-Comp/CMakeLists.txt`;
- a real-extraction control on a temp-repo rename.

### Sampling Rate
- **Per task:** gate (a) validator + (b′) lint pre-stamp + `--doc --allow-unstamped`.
- **Per doc plan end:** gate (a)–(e) strict + commit-scope check.
- **Orchestrator:** full test + corpus check (+ `--self-test` in the background, ~270 s) before verify.

### Wave 0 Gaps
- [ ] `.claude/scripts/tests/test-phase31-gap-docs.sh`: covers SC1–SC4, D-13, create-only (Plan 01)
- [ ] `.planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md`: PIN, sources, verified/dropped, versions/tags, lead corrections, skipped (Plan 01)
- No framework install needed.

## Security Domain

`security_enforcement` is absent from `.planning/config.json`, so it is treated as enabled. The scope is a public-repo documentation phase.

| ASVS Category | Applies | Standard Control |
|---------------|---------|-----------------|
| V2 Authentication | no | — |
| V3 Session Management | no | — |
| V4 Access Control | no | — |
| V5 Input Validation | yes (frontmatter, citations) | schema 1.1.0 validator; research-lint citation rules |
| V6 Cryptography | no | — |
| V8 Data Protection | yes | no secrets (team ID, signing identity, e-mails) in the public repo; memory cited by slug, never by path (`memory-path-cited` rule) |

| Threat | STRIDE | Mitigation |
|---|---|---|
| Copyrighted text (DAFx paper; standard texts such as IEC/ITU) copied into a public doc | Information disclosure / legal | Never open or stage `nielsen-dafx26.txt`. Paraphrase standards and cite the URL; no verbatim standard text |
| Foreign session's staged files joining a phase commit | Tampering | `git status --short` immediately before commit; `git commit -- research/<f>.md`; `git show --stat` check |
| Pre-build or memory numbers published as as-built | Tampering (integrity) | D-23 authority order; Kind column; claim-check before stamp |
| Memory path leaked | Information disclosure | `memory-path-cited` lint rule (error) |

## Sources

### Primary (HIGH confidence; read this session)
- `.planning/phases/31-dsp-technique-gap-docs/31-CONTEXT.md`, `31-DISCUSSION-LOG.md`; `.planning/ROADMAP.md` §Phase 31 and §Milestone Rules; `.planning/REQUIREMENTS.md` DSP-01..09; `.planning/STATE.md`
- `.planning/phases/30-promoted-plugin-research/30-01-PLAN.md` (`<doc_protocol>`, `<test_spec>`, `<manifest_spec>`), `30-04-PLAN.md` (verify blocks), `30-MANIFEST.md`, `30-REVIEW.md`, `30-REVIEW-DISPOSITION.md`, `30-VERIFICATION.md`
- `research/README.md` (contract); `.claude/scripts/check-research-corpus.sh` header; `.claude/scripts/research-lint.py` header, `--list-rules`, `--list-anchors`; `.claude/scripts/research-lint-rules.yaml` (pattern rules, `repo_path_roots`, pins); `.claude/scripts/tests/test-phase30-promotions.sh` header
- Plugin and module sources at HEAD `0ba59673ec87` as cited inline; `PLUGINS.md` (50 rows, no duplicates); memory directory file names
- `~/JUCE/modules` file listing (`juce_LinkwitzRileyFilter.h`, `juce_StateVariableTPTFilter.h`, `juce_Synthesiser.h`)

### Secondary (MEDIUM)
- Regex probes (M/S gain law, PolyBLEP users, Synthesiser users): leads pending per-file reading at the PIN

### Tertiary (LOW)
- External references: training-memory URLs/DOIs, none fetched this session

## Metadata

**Confidence breakdown:**
- Tooling / contract: HIGH. Scripts and README were read directly, and the Phase 30 commands come from its plans and verification.
- Source inventory: MEDIUM. Read at HEAD, not at the future PIN. Several CONTEXT leads were corrected.
- External references: LOW. Not fetched.
- Pitfalls: HIGH. Grounded in the lint regexes and the Phase 30 review.

**Research date:** 2026-11-20
**Valid until:** the Plan 01 PIN. Re-run the inventory probes at the PIN. Tooling facts hold until Phase 32/33 edits the corpus check or lint (about 7 days, given concurrent phases).
