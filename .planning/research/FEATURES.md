# Feature Research

**Domain:** Maintainable research corpus for a 49-plugin JUCE 8 suite (`research/`, 116 docs), consumed by planning agents
**Milestone:** v1.6 Research Corpus Refresh
**Researched:** 2026-11-17
**Confidence:** HIGH for corpus mechanics and internal sourcing (verified against repo files and scripts), MEDIUM for JUCE 9 / CLAP, LOW for accessibility (no internal knowledge, thin external evidence)
**Supersedes:** v1.3 Feature Research (2026-02-08)

---

## What "good" means for this corpus (the consumer view)

Agents read the corpus through two narrow pipes. Anything outside them is invisible unless an agent opens the file by hand.

| Pipe | What it reads | Evidence |
|---|---|---|
| `discover-resources.py` | Frontmatter only. Scores stage 0.40 + agent role 0.35 + keyword overlap 0.25. **It ignores `status`.** | `.claude/scripts/discover-resources.py:51-54, 110-144` |
| `inject-context.py` (4 K token budget) | `title` + `summary` + **the first body chunk that fits**, split on `\n## `. That chunk is everything between the H1 and the first `##`. It flags staleness only when `last_verified` is more than 90 days old. | `.claude/scripts/inject-context.py:47-66, 134-170` |
| `generate-resource-index.py` | Requires 5 fields (title, created, domain, type, keywords). Copies optional `summary, last_verified, juce_version, stages, agents`. **Any other field, such as `status`, is dropped from the index.** | `.claude/scripts/generate-resource-index.py:37-40` |

Consequences that drive every feature below:
1. **A status banner only works if it sits in `summary` and directly under the H1, before the first `##`.** An "As built" section at the end of a doc is never injected. The banner must carry the one or two facts that matter most.
2. **Today, stale docs are injected at full weight.** Four docs already carry `status: stale`, but neither the indexer nor discovery reads the field.
3. **Agents copy code blocks.** Category 1 code that won't compile or isn't RT-safe stays dangerous even under a banner. Correct the code in place, or annotate it right next to the block.
4. **Subagents do not reliably see the user's auto-memory, but they do get injected research.** MEMORY.md loads in the main session, and dsp-agent cites memory files by hand (`dsp-agent.md:181`). The research doc therefore has to state the rule and the fix itself, then name the memory file for the proof. Memory lives under `~/.claude/...` and the repo is public, so cite memory files **by filename**, never by absolute path. (MEDIUM: inferred from agent prompts, not tested.)

Current frontmatter coverage (grep of `research/**/*.md`): `last_verified` 36, `juce_version` 60, `summary` 58, `stages` 58, `agents` 57, `status` 4, `plugins` 1, `superseded_by` 0.

---

## Feature Landscape

### Table Stakes (the corpus is not trustworthy without these)

| # | Feature | Why Expected | Complexity | Notes / dependencies on existing |
|---|---|---|---|---|
| T1 | **Category 1 code corrections** (getLatencySamples override, setLatencySamples outside the processor, `Coefficients::make*` on the audio thread, default-ctor `IIR::Filter`, default `DryWetMixer`, stock `Synthesiser`, oversampler with no chunk loop, ADSR trap) in about 16 docs | Agents copy code blocks verbatim, and a banner does not stop that | M | Fix in place. Leave a one-line `> Corrected 2026-11: was X; see <trap id>` callout next to each block. This is the only place an in-place body edit is allowed. Depends on A1 for the trap ids. |
| T2 | **Fact alignment** (JUCE 8.0.15, AGPL framing, umappp 3.3.2 / ANIRA 2.1.0 / ORT 1.19.2 / nanoflann 1.10.1, Logic surround, note-expression 1.1.2 with 13 consumers, `withBackend(webview2)`, pluginval 1.0.3 as actually downloaded) | Wrong versions push agents into the wrong code paths and wrong licence decisions | M | Use mechanical edits for version strings and banner + as-built for narrative claims. Also fix memory `critical_anira_dylib_distribution` (2.0.3 → 2.1.0). Pin sources: `.github/juce-version.txt`, `modules/registry.yaml`, the plugin `CMakeLists.txt` files. |
| T3 | **Status banner** on every stale, pre-build, superseded or snapshot doc (about 30 docs: Category 3, plus the Category 2 narrative docs, plus about 10 market snapshots) | Stops agents treating a pre-build plan as a spec. The user chose this policy. | S per doc, M in total | Spec below. Market docs get the `snapshot` status and a date stamp only. |
| T4 | **"As built" section** on briefs, plans and superseded docs whose subject shipped | The gap between plan and shipped is the most useful thing a planner can learn | S–M per doc | Spec below. Source it from plugin `CHANGELOG.md`, the plugin-local `SUMMARY.md` "Deviations" sections and `PLUGINS.md`. |
| T5 | **Frontmatter on the 13 bare docs + 2 partial docs**, and **100% index coverage** (84 → 114 indexed, READMEs excluded) | An unindexed doc does not exist to discovery | S | Purely mechanical. Run the validator hook first. |
| T6 | **Status-aware indexing**: add `status`, `superseded_by`, `as_built`, `plugins` to `OPTIONAL_FIELDS` and to `resource-index.schema.json` | Without this, T3 is invisible to every pipe except the injected chunk | S | **Must land before or with T3.** Otherwise new fields get dropped silently, or the schema validation fails. |
| T7 | **One RT-safety traps reference (gap A)** | The hardest-won knowledge in the repo exists only in memory, which subagents may not see | M | See the gap table. It also feeds the lint patterns (D1). |
| T8 | **Coverage audit of all 49 plugins**, regenerated by script | `coverage-audit.md` covers 23 of 49 plugins and is 8 months old | M | Needs a `plugins:` frontmatter field (only 1 doc has it now), or a mapping file. Without it, the audit falls back to keyword guessing. |
| T9 | **Microtonality dedupe**: one canonical doc, `microtonality-comprehensive-database` gets `superseded` with forward links per section | Duplicate content drifts apart (`:1288` vs `implementation-juce:1317`) | S | Keep history. Do not merge the text across. |

### Differentiators (where this corpus beats a generic doc folder)

| # | Feature | Value Proposition | Complexity | Notes |
|---|---|---|---|---|
| D1 | **Deprecated-pattern lint** whose pattern list comes from the gap-A doc (one source of truth: each trap entry declares its regex) | Stops the Category 1 class from coming back. A new doc that pastes `getLatencySamples() const override` fails. | M | Start warn-only, with a baseline allowlist of `file:line` entries for code kept on purpose in "WRONG" examples. Example regexes: `getLatencySamples\s*\(\)\s*(const\s*)?override`, `juce::Synthesiser\b` without `WtSynthesiser` nearby, `DryWetMixer<\w+>\s+\w+\s*;`, `IIR::Filter<\w+>\s+\w+\s*;`, `\*\w+\s*=\s*\*.*Coefficients<.*>::make`. |
| D2 | **Staleness lint**: `juce_version` ≠ pinned version, `last_verified` older than 90 days, module version claims ≠ `registry.yaml`, plugin count ≠ `PLUGINS.md` | Turns "~60% stale" into a number the tooling tracks | M | Reuse the 90-day threshold from `inject-context.py:48`. Report-only. |
| D3 | **Discovery demotion**: `superseded` docs drop out of the primary tier and the result names `superseded_by` instead; `stale` and `pre-build` docs are injected with their banner line | Agents get pointed to the current doc automatically | S | One change in `discover-resources.py` plus one in `inject-context.py`. Depends on T6. |
| D4 | **Trap entries in a fixed schema** (symptom, trigger, wrong, right, detection gate, affected plugins and open status, memory id) | A planner can turn each entry into a checklist row, and the lint can parse it | S (adds to A1) | Make the gap-A doc table-driven, not prose. |
| D5 | **"Applies to" matrix in each gap doc**: a plugin × open/fixed table (for example, oversampler overrun is fixed in Contrabass 1.12.3 but OPEN in Bowed and Reed) | `/improve` sessions can see the open defects per plugin at once | S | Pull it from the memory files, which already record OPEN/fixed. |
| D6 | **Promotion stubs**: the promoted doc links back to the plugin-local RESEARCH/SUMMARY/VERIFICATION for provenance | Keeps the measured evidence where it was produced, and the corpus stays thin | S | See Group C below. |

### Anti-Features (seem helpful, cause damage)

| Feature | Why Requested | Why Problematic | Alternative |
|---|---|---|---|
| Copying memory files verbatim into `research/` | "Make memory visible to agents" | Creates two sources of truth that drift. Memory is authoritative (PROJECT.md). Proofs and line numbers go stale twice as fast. | State the rule, the trigger and the fix in 3–6 lines, then cite the memory **filename** for the proof |
| Rewriting stale docs from scratch, or archiving/deleting them | "Clean corpus" | Loses the reasoning and the alternatives that were rejected. The user explicitly declined it. | Banner + as-built section (ADR convention: never delete, mark superseded, link forward) |
| Leaving wrong code under a banner only | "Keep history unmodified" | Agents copy code blocks and skip banners. The injected chunk may not include the banner if the H1 chunk is over budget. | Fix the code in place with a "Corrected" callout (T1) |
| Fresh market research | "While we're here" | Out of scope by user decision. It has a short shelf life and costs a lot. | Use `status: snapshot` with the snapshot date. Refresh when the plugin is next planned. |
| Moving or rewriting plugin-local RESEARCH.md | "Single location" | Breaks the plugin `.planning/` provenance chain (STATUS.yaml, PLAN, VERIFICATION all reference it) | Write a distilled corpus doc that links back (D6) |
| Committing `nielsen-dafx26.txt` (full paper text, 40 KB) into `research/` | "Keep the source" | Third-party copyrighted text in a public AGPL repo | Cite DAFx26 with title, authors and DOI. Summarise equation 12 and the span definition in our own words. |
| One mega-doc per gap group ("cross-cutting-infra.md") | Fewer files | Keyword scoring dilutes. Injection can only send the first chunk, so a mega-doc injects nothing useful. | One topic per doc, 150–600 lines, with a focused `keywords` list |
| A blocking lint over the whole corpus on day one | "Enforce it" | 116 legacy docs fail at once. People learn to bypass it. | Warn-only plus a baseline, then make it blocking for docs touched after the baseline date |
| Adding frontmatter fields without updating the generator and schema | Speed | `status` is already dropped today. New fields would vanish too, or fail schema validation. | T6 first |
| Plugin source changes "while fixing the doc" | The bug is right there | Out of scope (docs + tooling only). Regression risk on shipped plugins. | Record the open defect in the D5 matrix and route it to `/improve` |
| Duplicating `troubleshooting/patterns/juce8-critical-patterns.md` (1159 lines, build/WebView/CMake patterns) | Completeness | A third copy of the same trap knowledge | The gap-A doc covers the **RT-safety / DSP** traps only and cross-links critical-patterns for build/WebView |

---

## Status banner and "As built": required content

### Status vocabulary (frontmatter `status`)

| Value | Meaning | Banner required | As-built required |
|---|---|---|---|
| `current` (default if absent) | Verified against the pinned JUCE version and shipped code | no | no |
| `stale` | Some facts or code are wrong, but the subject is still relevant | yes | if the subject shipped |
| `pre-build` | A plan or brief written before implementation; some concepts may never have been built | yes | yes, for any concept that shipped |
| `superseded` | Replaced by another doc | yes, with `superseded_by` | no (the replacement carries it) |
| `snapshot` | Market or competitive data, valid as of a date | yes, a date stamp only | no |
| `done` | Audit or plan record whose items are resolved (for example, repo-modernization-audit) | yes | done/open item table |

`superseded` and `deprecated` are different (ADR convention). This corpus needs no `deprecated`: a doc that no longer applies is `superseded` or `snapshot`.

### Banner: must contain (at most 5 lines, directly under the H1, before the first `##`)

1. **Status word and date**: `> **Status: pre-build (2026-11-17).**`
2. **Why, in one line**: what is wrong or what changed ("Written before O-Orbit shipped. It shipped SAF VBAP, not equal-power + Haas.").
3. **What to trust instead**: a link to `superseded_by`, the as-built section anchor, or the gap-A trap ids.
4. **Known-wrong scope**: the section names or line ranges that must not be followed. Leave this out only when the whole doc is affected.
5. **Verified against**: JUCE version + date (mirrors `last_verified` / `juce_version`).

Also prefix the `summary` field with the status (for example, `"[PRE-BUILD 2026-11] ..."`). `summary` is the only text that is **always** injected.

### "As built" section: must contain

A `## As built (verified YYYY-MM-DD)` section at the end of the doc, linked from the banner:

| Field | Content |
|---|---|
| Plugin + shipped version | For example, `O-Orbit 1.x.y`, plus the release tag if one exists (`<Plugin>-vX.Y.Z`; most plugins are "installed, not published", so say so) |
| Concept status | Per brief/concept: **shipped** / **shipped differently** / **never built** / **in flight** |
| Divergence | What changed versus the doc's recommendation and why. One line each, taken from the CHANGELOG or SUMMARY "Deviations" |
| Where it lives | Source paths (`plugins/O-Orbit/Source/DSP/VBAPRenderer.cpp`) and module + version (`grain-engine 1.1.0`) |
| Measured replaces estimated | Any number from VERIFICATION that replaced an estimate in the doc |
| Provenance | Links to the plugin-local `CONTEXT/RESEARCH/SUMMARY/VERIFICATION.md` |
| Open items | Known defects or TODOs, cross-referenced to memory ids and the D5 matrix |

Do not edit the original body except for T1 code corrections.

---

## Gap docs (groups A–D): table stakes, sourcing, complexity

**Sourcing key:** **Int** = can be assembled from memory files, module READMEs, plugin-local research and code. **Ext** = needs new external research. **Mix** = mostly internal, plus a targeted external check.
**Size:** S ≈ 0.5 session or less, about 150–250 lines. M ≈ 1 session, 250–500 lines. L = more than 1 session or a split needed.

Universal table stakes for every gap doc: full frontmatter (5 required fields + `summary`, `stages`, `agents`, `plugins`, `last_verified`, `juce_version`, `status`). The first chunk (H1 → first `##`) is a self-contained "rules that matter" list of 5–10 bullets, because that chunk is what gets injected. An "Applies to" plugin table. Memory ids cited by filename. JUCE 8.0.15 source verification for any API claim.

### A. Real-time-safety traps reference

| Doc | Must contain | Source | Size |
|---|---|---|---|
| **A1 `juce8-realtime-safety-traps`** | One entry per trap, using the D4 schema: oversampling latency (4x FIR = 59.5, fractional; round or compensate with an `int` cast and report the remainder); `setLatencySamples` only from `prepareToPlay` on the processor; DryWetMixer default ignores `setWetLatency`; `IIR::Filter` default ctor is first-order (seed the biquad before `prepare`); `Coefficients::make*` allocates (use `ArrayCoefficients`); the `Synthesiser` voice steal mallocs (WtSynthesiser port); oversampler overrun on an oversized host block (chunk loop); `SmoothedValue::reset` does not clear NaN; ADSR setParameters traps; WindowedSinc DC gain 0.990; generation reaper freezes on an idle audio thread; base-bypass sidechain leak. Each entry: wrong/right snippet that compiles on 8.0.15, a detection gate (alloc gate, pluginval 10, null test), a lint regex, and the plugin open/fixed matrix. | **Int**: about 12 `critical_*`/`pattern_*` memory files + `index_dsp_module_bugs` + `index_dsp_gate_design`. Re-verify each claim against `JUCE/modules` 8.0.15. | **M** |

### B. DSP technique gaps (consolidate 14 topics into 10 docs)

| Doc | Must contain | Source | Size |
|---|---|---|---|
| B1 **dynamic EQ** | Detector placement (internal vs sidechain), signed gain range, attack/release, auto threshold, bell vs shelf behaviour, coefficient update rate without zipper noise, interaction with listen/solo | **Int**: `O-ParametricEQ/.planning/improvements/dynamic-eq/RESEARCH.md` (403 lines, D-DYN-1..8). **That improvement is still in flight** (discuss done, research uncommitted). Write it as `pre-build` now, or wait for the as-built version. | S |
| B2 **linear / minimum / natural-phase EQ** | FIR design from the magnitude curve (frequency sampling vs windowed), latency and PDC, pre-ringing, CPU (partitioned convolution), switching between modes without clicks, why ParametricEQ v1 is minimum-phase only | **Ext** (DSP literature, JUCE `Convolution`) + ParametricEQ BRIEF/REQUIREMENTS (linear phase deferred to v1.1+) | M |
| B3 **mid/side + stereo processing** | M/S encode/decode gain law (0.5 vs 1/√2), per-band M/S in an EQ, mono-compatibility checks, the FP5m gate caveat (blind to Mid vs Side) | **Mix**: ParametricEQ as built + memory panning/stereo-link | S |
| B4 **sidechain routing** | Bus layout (main + key), AU unrouted key bus = silence, base bypass leaks the sidechain (override + clear), SC filter Nyquist clamp, host matrix (Logic/Reaper/Ableton/Live) | **Int**: 3 memory files + O-Comp/compressor-unit README. Cross-link D5. | S |
| B5 **multiband crossovers** | LR4 vs LR2 summing (flat magnitude, allpass phase), allpass compensation for more than 2 bands, TPT implementation, band-solo, latency, linear-phase crossover option | **Mix**: `compressor-unit` README + O-MultiBandCompressor code (no research exists) + standard LR literature | M |
| B6 **subtractive synthesis: VA oscillators + filters** | PolyBLEP/BLAMP vs minBLEP vs wavetable mip, hard sync, PWM; ZDF/TPT ladder and SVF, self-oscillation, resonance compensation, saturation in the loop, modulation-rate coefficient updates; the biquad family-switch click trap | **Mix**: `O-simpleSubtractive` stage research (4 files) + memory TPT SVF pattern + Välimäki/Zavalishin | M |
| B7 **additive synthesis** | Partial bank (oscillator bank vs IFFT), band-limiting per partial, CPU per partial count, spectral morph, partial-amplitude smoothing | **Int**: `O-simpleAdditive` research (1 file) + code | S |
| B8 **sampler / beatmaker** | Disk streaming vs RAM, round-robin and velocity layers, CC dynamic crossfade (MicrotonalSampler 1.21.0), keyswitches opt-in, loop crossfade, choke groups, pitch-shift interpolation quality | **Mix**: O-simpleSampler / O-MicrotonalSampler / O-simpleBeatmaker research (4 files each) + 2 memory files. External only for streaming. | M |
| B9 **voice allocation & polyphony** | Stock `Synthesiser` steal allocation → WtSynthesiser port; steal policies (oldest/quietest/same-pitch, the same-pitch steal trap); MPE vs stock vs Note Expression (note-expression 1.1.2, noteId correlated only within its block); voice-count CPU | **Int**: memory (WtSynthesiser, voice-steal, note-expression module) + spike skill | S |
| B10 **double reed (O-Bassoon)** | Conical bore vs cylindrical (even harmonics, register), double-reed nonlinearity vs single-reed, tone holes, bocal; what the existing single-reed docs do NOT cover | **Ext** (acoustics literature) + `O-Bassoon` research (4 files) | M |
| B11 **metering ballistics & true-peak** | VU (IEC 60268-17, 300 ms) vs PPM vs ITU-R BS.1770 LUFS, true-peak via 4x oversampling (ITU), fractional latency, meter-ballistics gate | **Int**: `modules/metering/vu-meter` README (222 lines) + the existing current doc `gain-staging-metering-loudness-textbook-research` + the ParametricEQ meter-ballistics gate | S |
| B12 **analog EQ modelling (O-AnalogEQ)** | Passive/Pultec-style curves, BLT frequency warping and matched-Z, interaction between boost and cut, transformer/tube saturation stage, oversampling choice | **Mix**: `analog-eq-unit` README (293 lines) + `O-AnalogEQ/.planning/architecture.md` + external modelling references | M |
| — O-Strata, O-simplePhysicalModelSynth (Karplus-Strong) | Fold into as-built stubs: O-Strata in the wavetable family (it ports O-Prism UI), Karplus-Strong in the physmod docs as an "As built" section, not new docs | **Int** (5 and 4 local research files) | S each |

### C. Plugin-local research to promote

| Doc | Must contain | Source | Size |
|---|---|---|---|
| C1 **adaptive grain length** | Nielsen DAFx26 span definition (cited, not copied), extrema-density analysis, engage cost (431 µs worst case at 48 k), K0 calibration, mean-preserving lengths, bit-exact Adapt 0, gate design | Int (415-line RESEARCH + SUMMARY deviations) | S |
| C2 **band-limited mipmap + polyphase reader** | Baseline Lagrange-4 aliasing table, half-band cascade (127-tap Kaiser β 9), group-delay mapping, read guard per level, 16-tap sinc trade-off, freeze snapshot rule | Int (224 lines) + grain-engine 1.1.0 + memory mip-settle pattern | S |
| C3 **spectral diffusion freeze** | STFT freeze 8192/4×, magnitude averaging, per-bin random-walk drift, coherence → −6 dB level at β = 1, capture lag 0–H, block-size independence via hop-keyed RNG | Int (307 lines) | S |
| C4 **audio-rate pulsar grains** | Pulsaret/formant clock, window moments table, why the `d ≥ f_p/(0.45·fs)` clamp fails −60 dB, content-aware level gains (BH 1.469 vs 1.206, a SUMMARY deviation) | Int (284 lines + 267-line SUMMARY) | S |
| C5 **generative spatial trajectories** | Absolute-sample 64-sample control grid (never integrate per call), injection downstream of the anchor, safety bound through parameter ranges, trace from the same C++ generator, PPQ lock and the no-PPQ fallback | Int (397 lines; shipped in O-Octagon 1.8.0, now 1.17.0) | S |
| C6 **grain-engine module as built** | Counter RNG, fractional-onset scheduler, fade-on-steal, WindowLut, migration gates, adopters (ReverseDelay only; Polystutter CounterRng incompatible; Freeze/simpleGrain/GrainScatter/TF copies not migrated) | Int: module README (106 lines) + memory `project_grain_engine_module` + code. **Also the as-built section for `granular-synthesis-2026-update`.** | M |
| C7 **O-Granulator / O-GranulatorInstrument** | Distill 12 + 16 stage RESEARCH files into one "granular instrument as built" doc. Include the tape-feedback level-hold pattern (memory). | Int, but large input | M |

### D. Cross-cutting infrastructure

| Doc | Must contain | Source | Size |
|---|---|---|---|
| D-1 **licensing & permitted dependencies (AGPL era)** | The AGPL-3.0 election (2026-08-01) and what it permits: GPLv3 code combines with AGPLv3 (GPLv3 §13), so IEM (GPL-3) and Essentia (AGPL-3) become usable; the VST3 SDK has been MIT since 3.8; SAF licence per module (**resolve the ISC vs GPLv2 `saf_sofa_reader` conflict from SAF source**); Capicola/Hairball status; obligations (source offer, PWYW distribution, installer notices); a table of what is still forbidden | **Mix**: memory `project_juce_agplv3_election_pwyw` + **Ext** verification of each third-party licence. Not legal advice; flag it. | M |
| D-2 **CI/CD, signing & notarization** | macos-15 runner (macos-14 retired), tag glob `<Plugin>-vX.Y.Z`, release CI configures only the tagged plugin and a rerun uses the tag's workflow, CHANGELOG `## [X.Y.Z]` extraction, 4-rung Apple signing ladder, notary 403 agreement, pluginval version (1.0.3 actual) | **Int**: about 10 memory files + `.github/workflows/*` | S |
| D-3 **test & gate methodology** | Gate taxonomy (render harness, null and click κ, alloc gate, block-size invariance, goldens/digests, pluginval 10, auval, mutation runs, UI gates), how to make a gate non-vacuous (stimulus above threshold, negative control, scope beyond the single finding), the "no unit-test framework in CI" fact | **Int**: 53 memory files + 3 sub-indexes. **Write it as a map** (taxonomy + one-line rule + memory id), not a copy. Copying would push it to L. | M |
| D-4 **preset / state management & migration** | preset-manager hooks (v1.0.6 migration hook, setValidatedApply), per-parameter version gate, ValueTree XML type loss (bool as string), normalised-vs-denormalised preset values and skew, a stale `<CustomState>` child, preset apply passing through defaults, getLargeIntValue clamp, VST3 nested parameter write | **Int**: about 18 memory files + `preset-manager` README (281 lines) | M |
| D-5 **host & format quirks matrix** | Host × format table (Logic AU, Reaper VST3/AU, Ableton, Dorico, Pro Tools n/a): surround named formats + device vs buffer order, AU I/O config cache, unrouted sidechain, Dorico keyswitch 3-layer + Playback Template, VST3 nested parameter write, stale host instance, dev/release variant shadowing | **Int**: about 14 memory files + `juce8-critical-patterns.md` + Logic surround docs (after T2) | M |
| D-6 **French i18n** | Lint gate + glossary, width budgets (French is the widest), term-swap agreement traps, select vs caption sizing, Taylor reviews French | **Int**: 10 memory files + `i18n-zh-hans-localization` (to be bannered `done`) | S |
| D-7 **accessibility** | Current state (none anywhere), JUCE `AccessibilityHandler` (VoiceOver/Narrator) vs **WebView UI**, which relies on WKWebView/WebView2 exposing ARIA through the host window (unverified), host behaviour (Pro Tools navigates parameter objects), keyboard focus in plugin windows, contrast (memory UI contrast index), recommended minimum bar + audit checklist | **Ext**, all of it. No internal knowledge. Thin evidence on WebView-in-plugin accessibility. Needs a hands-on VoiceOver probe on one plugin. | **L** |
| D-8 **JUCE 9 / CLAP evaluation** | JUCE 9 shipped 2026-07-21 (lunasvg, variable fonts, CoreAudio aggregate redesign, `Drawable` moved to `juce_graphics`, licence unchanged); **no native CLAP yet**, because CLAP depends on AudioProcessor v2, which is still in progress; impact on vendored overrides, the `note-expression-juce-8.0.15.patch` and the WebView/AU gates; clap-juce-extensions as the interim route; decision triggers for when to migrate | **Ext** (MEDIUM: JUCE forum release post) + `vendored/JUCE-overrides/MANIFEST.txt` + the repo-modernization-audit open items | M |

**Totals:** about 30 new docs. 16 are mostly internal assembly (A1, B1, B3, B4, B7, B9, B11, C1–C7, D-2, D-3, D-4, D-5, D-6), 7 are mixed (B5, B6, B8, B12, D-1), and 5 need real external research (B2, B10, D-7, D-8, plus the licence verification inside D-1). Size mix: about 13 S, about 15 M, 1 L (D-7).

**Plugins with no research anywhere** (O-DigiDelay, O-Comp, O-MultiBandCompressor, O-AnalogEQ, O-AnalogSaturation, O-Tremolo, O-Polystutter, O-Lyrica, O-Marimba, O-MicrotonalSampler): B4, B5, B8, B12 and A1 cover most of them. O-AnalogSaturation, O-Tremolo and O-Marimba can map to existing current docs (`circuit-modeling-fundamentals`, `tremolo-amplitude-modulation`, `mallet-percussion-physical-modeling`) through `plugins:` frontmatter, with no new doc. O-Lyrica maps to the note-expression and microtonal docs. O-Polystutter maps to `stutter-effects/*` + `multi-effect-sequencer-reuse-audit`. O-DigiDelay maps to the delay guide after T1.

---

## Group C spot-check (promotion effort)

I read 5 docs: GrainScatter adaptive-grain-length and band-limited-reader, Freeze spectral-diffusion-freeze, simpleGrain pulsar, and Octagon motion-engine.

| Finding | Detail |
|---|---|
| Quality is high | Every doc is prototype-backed: numbers come from `research-scripts/` (C++ / numpy) runs and are stated with units and sample rates. They are better than most of `research/`. |
| All 5 shipped | Each has `SUMMARY.md` + `VERIFICATION.md`. The plugins have moved on since: GrainScatter 3.6.0, Freeze 2.9.2, simpleGrain 2.0.1, Octagon 1.17.0, grain-engine 1.1.0. |
| About 30–40% is plugin-coupled | `file:line` refs (7–39 per doc), version transitions ("3.4.0 → 3.5.0"), D-ids and Q-numbered decisions, "Overturned CONTEXT defaults", "Next Phase", "Files to modify". None of this transfers. |
| The as-built delta is in SUMMARY, not RESEARCH | Every SUMMARY has a "Deviations" section that changes facts (simpleGrain's content-aware gains supersede the RESEARCH level table; Octagon's layout did not fit, so it uses tabs). **A promotion that reads only RESEARCH.md would publish pre-build numbers as fact.** |
| Copyright flag | `nielsen-dafx26.txt` is the full paper text, untracked. Do not promote it. |

**Effort per promotion: S (about 0.3–0.5 session).** Extract the transferable layer: problem, algorithm, key-numbers table, gate design, pitfalls. Apply the SUMMARY deviations. Drop the plugin coupling. Link back. Target 150–250 lines from 220–415 lines of source. C6 and C7 are M because their inputs are spread across a module, memory and 28 stage files.

---

## Feature Dependencies

```
T6 status-aware index/schema
    └──required by──> T3 banners, T4 as-built  (otherwise fields are dropped)
    └──required by──> D3 discovery demotion

A1 RT-traps reference (trap schema with regex per entry)
    └──required by──> T1 code corrections   (corrections cite trap ids)
    └──required by──> D1 deprecated-pattern lint (pattern source of truth)

T2 fact alignment ──required by──> D-5 host quirks, D-1 licensing (they cite corrected docs)
`plugins:` frontmatter field ──required by──> T8 scripted coverage audit ──enhances──> D2 staleness lint
T5 frontmatter on bare docs ──required by──> T8, D2

B1 dynamic EQ ──blocked by──> O-ParametricEQ dynamic-eq improvement (in flight)
C6 grain-engine as built ──enhances──> as-built section of granular-synthesis-2026-update
D-3 test methodology ──enhances──> A1 (detection-gate column links into D-3)

Blocking lint ──conflicts──> unbaselined legacy corpus  (warn-only + baseline first)
Verbatim memory copy ──conflicts──> "memory is authoritative" rule
```

### Dependency notes

- **T6 before T3:** `generate-resource-index.py:40` keeps only 5 optional fields. Banner metadata added first would be discarded silently, and the index would look complete.
- **A1 before T1/D1:** about 16 docs get the same corrections. One trap id per class keeps the callouts consistent, and the lint reads its patterns from A1.
- **`plugins:` field before T8:** only 1 of 116 docs has it now. A scripted 49-plugin audit needs an explicit doc→plugin mapping, or it falls back to unreliable keyword matching.
- **B1 waits on the plugin:** writing it now fixes pre-build decisions as reference material. Either mark it `pre-build`, or schedule it last.

---

## MVP Definition

### Launch with (v1.6 core)

- [ ] T6 status-aware index/schema: unblocks everything else, S
- [ ] A1 RT-traps reference: the highest-value new doc and the lint's source, M
- [ ] T1 Category 1 code corrections: removes the active hazard
- [ ] T2 fact alignment + the memory ANIRA fix
- [ ] T3/T4 banners + as-built on Category 3 docs; market docs date-stamped only
- [ ] T5 frontmatter + 100% index coverage; T9 microtonality dedupe
- [ ] D1/D2 lint (warn-only, baselined) + T8 scripted coverage audit with the `plugins:` field

### Add within v1.6 once the core is in

- [ ] Group C promotions C1–C7: cheap, high quality, internal sources
- [ ] Internally sourced D docs: D-2, D-3 (as a map), D-4, D-5, D-6
- [ ] Internally sourced B docs: B3, B4, B7, B9, B11
- [ ] D3 discovery demotion

### Defer, or let a later plugin trigger it

- [ ] B1 dynamic EQ: after the ParametricEQ improvement ships
- [ ] B2, B10, B12: external research; write when the plugin is next planned or improved, matching the market-doc policy. If milestone time is short, these are the first to drop.
- [ ] D-7 accessibility (L, no internal base, needs a hands-on probe). At minimum, write a "current state + open questions" stub.
- [ ] D-8 JUCE 9 / CLAP: an evaluation doc is in scope, but migration is out of scope (PROJECT.md: staying on JUCE 8)

---

## Feature Prioritization Matrix

| Feature | Agent value | Cost | Priority |
|---|---|---|---|
| T6 status-aware index | HIGH | LOW | P1 |
| A1 RT-traps reference | HIGH | MEDIUM | P1 |
| T1 code corrections | HIGH | MEDIUM | P1 |
| T2 fact alignment | HIGH | MEDIUM | P1 |
| T3/T4 banners + as-built | HIGH | MEDIUM | P1 |
| T5 frontmatter / index coverage | MEDIUM | LOW | P1 |
| D1 deprecated-pattern lint | HIGH | MEDIUM | P1 |
| T8 + D2 coverage audit + staleness lint | MEDIUM | MEDIUM | P1 |
| C1–C7 promotions | MEDIUM | LOW | P2 |
| D-2/D-4/D-5/D-6 infra docs | MEDIUM | LOW–MEDIUM | P2 |
| D-3 test methodology map | HIGH | MEDIUM | P2 |
| B3/B4/B7/B9/B11 internal B docs | MEDIUM | LOW | P2 |
| D3 discovery demotion | MEDIUM | LOW | P2 |
| D-1 licensing | HIGH (legal exposure) | MEDIUM | P2 |
| B5/B6/B8/B12 mixed B docs | MEDIUM | MEDIUM | P2 |
| D-8 JUCE 9 / CLAP | MEDIUM | MEDIUM | P3 |
| B2/B10 external B docs | LOW–MEDIUM | MEDIUM | P3 |
| D-7 accessibility | MEDIUM | HIGH | P3 |
| B1 dynamic EQ | MEDIUM | LOW (after ship) | P3 (blocked) |

---

## Comparable conventions (instead of competitor analysis)

| Practice | ADR convention (Nygard / GDS Way / Backstage) | This corpus |
|---|---|---|
| Superseded docs | Never delete. `Status: superseded` directly under the heading, with a forward link | Same, plus the status in `summary`, because injection reads `summary` |
| Freshness | No standard field; review cadence is a local choice | `last_verified` + `juce_version`, with a 90-day threshold the tooling already uses |
| Plan vs reality | Out of scope for ADRs | The "As built" section; the main addition for a plan-heavy corpus |

## Sources

- Repo, HIGH: `.planning/research/AUDIT-2026-11-17.md`; `.claude/scripts/{generate-resource-index,discover-resources,inject-context}.py`; `research/**` frontmatter census; group C `RESEARCH.md` / `SUMMARY.md` / `STATUS.yaml` (5 docs); `modules/*/README.md`, `module.yaml`; memory directory (346 files: 50 critical, 255 pattern, 8 sub-indexes); `PLUGINS.md`; `plugins/O-ParametricEQ/.planning/{BRIEF,REQUIREMENTS}.md`.
- [JUCE 9 is Available Now (JUCE forum, 2026-07-21)](https://forum.juce.com/t/juce-9-is-available-now/69175): MEDIUM, fetched
- [JUCE Roadmap Update Q3 2024](https://juce.com/?p=1627) and [CLAP news July 2024](https://cleveraudio.org/news/july-2024/): CLAP planned for JUCE 9, MEDIUM
- [JUCE 9 Preview branch post](https://forum.juce.com/t/the-juce-9-preview-branch-is-available-now/68864): AudioProcessor v2 / CLAP in progress, MEDIUM
- [JUCE Accessibility.md](https://sources.debian.org/src/juce/7.0.5%2Bds-1/docs/Accessibility.md) and [Pro Tools (AAX) and Accessibility thread](https://forum.juce.com/t/pro-tools-aax-and-accessibility/48668): LOW for WebView-specific behaviour
- [GDS Way: architecture decisions](https://gds-way.digital.cabinet-office.gov.uk/standards/architecture-decisions.html), [Backstage ADRs](https://backstage.io/docs/architecture-decisions), [Nygard: Documenting Architecture Decisions](https://cognitect.com/blog/2011/11/15/documenting-architecture-decisions): superseded convention, MEDIUM

---
*Feature research for: research corpus refresh (v1.6)*
*Researched: 2026-11-17*
