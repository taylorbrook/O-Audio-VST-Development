# Requirements: Plugin Freedom System — v1.6 Research Corpus Refresh

**Defined:** 2026-11-17
**Core Value:** Reliable collaborative workflow that produces professional-quality plugins — where agents execute quality work that doesn't require constant rework.
**Milestone goal:** Make `research/` trustworthy again — repair the broken research tooling, correct wrong code and facts, add status banners, fill research gaps, and add a drift guard so the corpus can't silently rot again.
**Inputs:** `.planning/research/AUDIT-2026-11-17.md` (audit + user decisions), `.planning/research/SUMMARY.md` (+ STACK/FEATURES/ARCHITECTURE/PITFALLS).

## v1 Requirements

### Tooling Repair (TOOL)

- [x] **TOOL-01**: Index generator validates each doc independently, skips and reports invalid docs instead of aborting; the index regenerates with indexed count == indexable docs (fixes the 2026-08-20 freeze caused by `i18n-zh-hans-localization.md`).
- [x] **TOOL-02**: `discover-resources.py` / `inject-context.py` never crash on missing optional fields; smoke test `inject-context.py --stage 2 --agent dsp-agent --plugin O-ParametricEQ` returns non-empty research with no "failed" message.
- [x] **TOOL-03**: The frontmatter validator reads `.claude/resource-index.schema.json` as the single contract (no divergent type/keyword limits) and exits 2 so errors reach Claude; research hooks fire only on `<root>/research/` paths.
- [x] **TOOL-04**: Schema 1.1.0 adds `status`, `superseded_by`, `stale_reason`, `plugins`, `promoted_from`, `last_verified`, `juce_version`, and extends `domain` with licensing, ci, testing, i18n, accessibility, host-quirks; generator passes the new fields through.
- [x] **TOOL-05**: Discovery is status-aware (excludes `superseded` and `needs-fix`, demotes `stale`/`historical`/`snapshot`) and plugin-aware (score boost when `plugins` contains the target plugin, deterministic tiebreak).
- [x] **TOOL-06**: `verify-freshness.py` reads the JUCE pin from `.github/juce-version.txt`; blind `--all` stamping is removed or refuses to run.
- [x] **TOOL-07**: All audit Category 1 docs carry `status: needs-fix` before (or in the same change as) discovery is re-enabled, so known-wrong code is never injected.
- [x] **TOOL-08**: `research/README.md` documents the corpus contract: frontmatter fields, status values, banner template (directly under H1, before first `##`), "Corrected" callout, citation rules (memory by slug, never absolute paths), hub table.
- [x] **TOOL-09**: One command runs the full corpus check (validator over all docs, generator with stderr visible, discovery smoke test, indexed-count assertion) and is used as the acceptance check at the end of every plan.

### Drift Guard (LINT)

- [x] **LINT-01**: `research-lint.py` with rules as data (`research-lint-rules.yaml`), each rule carrying bad/good self-test samples; run against fixture commit `8f348be1` it reports ≥ the audit's known-positive counts and agrees with an independent grep; suppressions are per-line with a mandatory reason.
- [x] **LINT-02**: Citation checker verifies cited repo paths resolve, cited memory slugs exist (when the memory dir is present), and cited dependency versions match their pins.
- [x] **LINT-03**: Staleness rule flags docs whose `juce_version` differs from the pin or whose `last_verified` exceeds the age threshold.
- [x] **LINT-04**: Lint is warn-only with a baseline during the milestone; at close-out it is strict for every doc touched since the baseline and `status` becomes a required field.
- [x] **LINT-05**: `generate-coverage-audit.py` regenerates `research/coverage-audit.md` (marker-fenced sections, hand-written parts preserved) covering 49/49 plugins, with a `--check` mode.

### Hub Docs (HUB)

- [x] **HUB-01**: `research/juce8-realtime-safety-traps.md` — one entry per trap (oversampling latency/fractional compensation, oversampler block overrun, DryWetMixer latency, IIR default ctor, Synthesiser voice-steal allocation, `Coefficients::make*` allocation, SmoothedValue NaN, `getLatencySamples`/`setLatencySamples`), each verified against JUCE 8.0.15 source, with symptom / wrong / right / detection gate / per-plugin open-fixed matrix / lint regex / memory slug.
- [x] **HUB-02**: `research/agpl-licensing-dependencies.md` — AGPL-3.0 position and PWYW context, permitted dependencies (SAF per-module licences from source headers, VST3 SDK MIT, JUCE licence tiers, Essentia/IEM now usable), JUCE 8.0.16/8.0.17 security releases noted as a deferred decision; legal conclusions marked as project position.
- [x] **HUB-03**: `research/host-format-quirks.md` — Logic surround (named formats, 7.1 device vs buffer order) and sidechain (AU unrouted bus silence, bypass leak), Dorico keyswitch/NE behaviour, VST3 nested parameter writes, AU cache behaviour.

### Corrections (FIX)

- [x] **FIX-01**: All audit Category 1 code is corrected in place with a "Corrected" callout (or replaced by a pointer to shipped code), each touched doc passes the lint with 0 non-allowlisted errors, and its `needs-fix` flag is cleared.
- [x] **FIX-02**: JUCE version, pluginval, module-version and plugin-count facts are aligned with the repo; every hit is classified (historical / current claim / instruction) — no bulk replace.
- [x] **FIX-03**: Pre-AGPL licensing advice across the corpus (flucoma, SAF, spatial, per-grain, plugin-development-without-juce, licensing-distribution) is corrected and links to HUB-02.
- [x] **FIX-04**: ML/dependency docs are corrected — umappp 3.3.2, ANIRA 2.1.0 FetchContent + ORT 1.19.2 + Contents/Frameworks embedding, O-Texture inference path.
- [x] **FIX-05**: Spatial and microtonal docs are corrected — Logic 7.1/device order and measurements, DBAP for irregular arrays, Dorico doc at note-expression 1.1.2 with 13 consumers and the mid-note NE limitation; `microtonality-comprehensive-database` marked superseded with forward links.
- [x] **FIX-06**: WebView docs show `withBackend(webview2)` + `withUserDataFolder()` in the canonical example, include the documented WebView traps, and mark the `emitEventIfBrowserIsVisible` thread-safety claim unverified.

### Status & Hygiene (STAT)

- [x] **STAT-01**: Every pre-build, superseded or stale doc has a `status` value, a banner directly under the H1, and an "As built" section stating what shipped (or that it was never built).
- [x] **STAT-02**: Market/competitor docs carry `status: snapshot` and an as-of date; no fresh market research.
- [x] **STAT-03**: Every research doc has valid frontmatter and the resource index covers 100% of indexable docs.
- [x] **STAT-04**: Every plugin in PLUGINS.md maps to at least one research doc via the `plugins:` field.

### Promoted Research (PROM)

Each promoted doc is distilled (plugin-agnostic), carries `promoted_from: <path>@<sha>`, and reflects the source SUMMARY's "Deviations" (as built), not pre-build RESEARCH numbers.

- [x] **PROM-01**: Adaptive grain length via extrema sampling — cites Nielsen (DAFx26) by title/authors/DOI; the paper text is never committed.
- [x] **PROM-02**: Band-limited mipmap + polyphase reader.
- [x] **PROM-03**: Spectral diffusion freeze.
- [x] **PROM-04**: Audio-rate pulsar grains.
- [x] **PROM-05**: Generative spatial trajectories (O-Octagon motion engine).
- [x] **PROM-06**: `grain-engine` module as built (counter RNG, fractional-onset scheduler, fade-on-steal, migration gates, adoption status).
- [x] **PROM-07**: Live-input and sample-based polyphonic granular design (O-Granulator / O-GranulatorInstrument).

### DSP Gap Docs (DSP)

- [x] **DSP-01**: Mid/side processing, sidechain routing and multiband crossovers (Linkwitz-Riley summing).
- [x] **DSP-02**: Virtual-analog oscillators and anti-aliasing (PolyBLEP).
- [x] **DSP-03**: Subtractive filters (ladder / SVF, self-oscillation).
- [x] **DSP-04**: Additive synthesis.
- [x] **DSP-05**: Sampler / beatmaker design (streaming, round-robin, velocity layers, crossfades).
- [x] **DSP-06**: Voice allocation and RT-safe voice stealing (WtSynthesiser port, MPE vs stock Synthesiser).
- [x] **DSP-07**: Metering ballistics and true-peak (vu-meter module).
- [x] **DSP-08**: Analog EQ modelling (O-AnalogEQ, analog-eq-unit module).
- [x] **DSP-09**: Karplus-Strong / simple physical-model synthesis (O-simplePhysicalModelSynth).

### Infrastructure Docs (INFRA)

- [x] **INFRA-01**: CI/CD, code signing and notarization (runner images, tag glob, signing ladder, notary failures).
- [x] **INFRA-02**: Test and gate methodology as a map (gate type → one-line rule → memory slug), not a copy of memory.
- [x] **INFRA-03**: Preset/state management and migration (preset-manager hooks, per-param version gates, ValueTree type loss, skew).
- [x] **INFRA-04**: French i18n (lint, glossary, width budgets) as the counterpart to the zh-Hans doc.
- [x] **INFRA-05**: JUCE 9 / CLAP evaluation (what shipped, what's missing, migration cost/unknowns) — evaluation only, no migration.
- [x] **INFRA-06**: Accessibility stub — current state of WebView plugin UIs and open questions (VoiceOver/Narrator probe needed).

### Out-of-research Fixes (EDGE)

- [x] **EDGE-01**: Pointer line in `troubleshooting/patterns/juce8-critical-patterns.md` to the RT-safety hub.
- [x] **EDGE-02**: Memory files corrected: `critical_anira_dylib_distribution` (2.0.3 → 2.1.0), `pattern_bulk_edit_crlf_universal_newline` (CRLF file count).
- [x] **EDGE-03**: Spike skill `vst3-note-expression-dorico.md` corrected (cross-block noteId map never built; JUCE 8.0.4 references).
- [ ] **EDGE-04**: `modules/registry.yaml:387` patch citation corrected in its own final path-scoped commit after a `git status` re-check (skip if another session is still editing it).

## Future Requirements

Deferred — tracked, not in this roadmap.

- **FUT-DEQ**: Dynamic-EQ research doc, written as-built after O-ParametricEQ 0.12.0 ships.
- **FUT-LPEQ**: Linear-/minimum-phase EQ full doc.
- **FUT-DREED**: Double-reed physical modelling full doc (O-Bassoon).
- **FUT-A11Y**: Full accessibility doc after a hands-on VoiceOver/Narrator probe.
- **FUT-MKT**: Market/competitor research refresh (triggered per plugin when next planned/improved).
- **FUT-JUCESEC**: Decide on adopting JUCE 8.0.16/8.0.17 security releases (or JUCE 9).
- **FUT-CI**: `research-gates.yml` CI job running the research lint.

## Out of Scope

| Item | Reason |
|------|--------|
| Plugin source changes | Docs + research tooling milestone only |
| Renaming/moving research docs or adding subdirectories | ~1,380 inbound links across 529 files; schema requires `research/` path |
| Archiving or full rewrites of stale docs | User decision: banner + as-built note keeps history |
| Fresh market research | User decision: date-stamp only |
| JUCE version bump | Out of scope; recorded as FUT-JUCESEC |
| Committing `nielsen-dafx26.txt` | Full third-party paper text in a public repo; cite instead |
| Copying memory files verbatim into research/ | Memory stays authoritative; research cites by slug |
| Staging `.claude/` wholesale | Other sessions' agent-memory edits live there |

## Traceability

| Requirement | Phase | Status |
|-------------|-------|--------|
| TOOL-01 | Phase 26 | Complete |
| TOOL-02 | Phase 26 | Complete |
| TOOL-03 | Phase 26 | Complete |
| TOOL-04 | Phase 26 | Complete |
| TOOL-05 | Phase 26 | Complete |
| TOOL-06 | Phase 26 | Complete |
| TOOL-07 | Phase 26 | Complete |
| TOOL-08 | Phase 27 | Complete |
| TOOL-09 | Phase 26 | Complete |
| LINT-01 | Phase 27 | Complete |
| LINT-02 | Phase 27 | Complete |
| LINT-03 | Phase 27 | Complete |
| LINT-04 | Phase 33 | Complete |
| LINT-05 | Phase 33 | Complete |
| HUB-01 | Phase 28 | Complete |
| HUB-02 | Phase 28 | Complete |
| HUB-03 | Phase 28 | Complete |
| FIX-01 | Phase 29 | Complete |
| FIX-02 | Phase 29 | Complete |
| FIX-03 | Phase 29 | Complete |
| FIX-04 | Phase 29 | Complete |
| FIX-05 | Phase 29 | Complete |
| FIX-06 | Phase 29 | Complete |
| STAT-01 | Phase 29 | Complete |
| STAT-02 | Phase 29 | Complete |
| STAT-03 | Phase 29 | Complete |
| STAT-04 | Phase 33 | Complete |
| PROM-01 | Phase 30 | Complete |
| PROM-02 | Phase 30 | Complete |
| PROM-03 | Phase 30 | Complete |
| PROM-04 | Phase 30 | Complete |
| PROM-05 | Phase 30 | Complete |
| PROM-06 | Phase 30 | Complete |
| PROM-07 | Phase 30 | Complete |
| DSP-01 | Phase 31 | Complete |
| DSP-02 | Phase 31 | Complete |
| DSP-03 | Phase 31 | Complete |
| DSP-04 | Phase 31 | Complete |
| DSP-05 | Phase 31 | Complete |
| DSP-06 | Phase 31 | Complete |
| DSP-07 | Phase 31 | Complete |
| DSP-08 | Phase 31 | Complete |
| DSP-09 | Phase 31 | Complete |
| INFRA-01 | Phase 32 | Complete |
| INFRA-02 | Phase 32 | Complete |
| INFRA-03 | Phase 32 | Complete |
| INFRA-04 | Phase 32 | Complete |
| INFRA-05 | Phase 32 | Complete |
| INFRA-06 | Phase 32 | Complete |
| EDGE-01 | Phase 33 | Complete |
| EDGE-02 | Phase 33 | Complete |
| EDGE-03 | Phase 33 | Complete |
| EDGE-04 | Phase 33 | Skipped — re-file next milestone (foreign registry.yaml hunks; UAT 2026-11-25) |

**Coverage:**
- v1 requirements: 53 total
- Mapped to phases: 53 ✓
- Unmapped: 0
- Per phase: 26: 8, 27: 4, 28: 3, 29: 9, 30: 7, 31: 9, 32: 6, 33: 7
- Future requirements (FUT-*): not mapped (deferred)

---
*Requirements defined: 2026-11-17*
*Last updated: 2026-11-17 after roadmap creation (Phases 26-33, 53/53 mapped)*
