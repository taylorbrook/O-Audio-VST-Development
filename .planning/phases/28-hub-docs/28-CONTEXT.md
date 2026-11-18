# Phase 28: Hub Docs - Context

**Gathered:** 2026-11-18
**Status:** Ready for planning

<domain>
## Phase Boundary

Three new hub docs in `research/`, each the one canonical, source-verified home for a cross-cutting fact family, with stable anchors that Phases 29–32 link to:

- `research/juce8-realtime-safety-traps.md` (HUB-01, prefix `rt-`)
- `research/agpl-licensing-dependencies.md` (HUB-02, prefix `lic-`)
- `research/host-format-quirks.md` (HUB-03, prefix `host-`)

All three pass the validator, citation checker and lint with 0 errors, the README hub table lists their final anchors, and `check-research-corpus.sh` exits 0.

Requirements: HUB-01, HUB-02, HUB-03.

Not in this phase: editing any existing research doc (Phase 29), gap docs (Phases 30–32), the pointer line in `troubleshooting/patterns/juce8-critical-patterns.md` (EDGE-01, Phase 33), memory-file corrections (EDGE-02, Phase 33), strict lint (Phase 33), any change under `plugins/` or `modules/`, any JUCE pin bump, any new hands-on host testing.

**How these decisions were made:** the user delegated all four gray areas ("you answer the questions thoughtfully yourself, I go with your recs"). Every D-xx below is Claude's recommendation, accepted wholesale. The user did not pick between options one by one.

</domain>

<decisions>
## Implementation Decisions

### All three hubs (shared shape)
- **D-01:** The preamble (H1 to the first `##`) is 5–10 one-line rule bullets, each self-contained and each ending in a link to its anchor. Reason: `inject-context.py` sends only the pre-`##` preamble to agents, inside a 4K-token budget, so the preamble must carry the rules on its own. No banner (all three hubs are `status: current`).
- **D-02:** Frontmatter: `type: reference`, `status: current`, and `domain` of `dsp` (RT hub), `licensing` (licensing hub), `host-quirks` (host hub). Include `summary`, `stages` and `agents` so the hubs are discoverable. Insert `last_verified:` and `juce_version:` lines, then stamp with `verify-freshness.py <doc>` only after the doc's claims were actually checked. Never hand-edit `last_verified`.
- **D-03:** Hubs carry the rule, the fix and where it was verified. Evidence logs, gate numbers and session narrative stay in memory and are cited by slug. Target 250–450 lines per hub; hard ceiling 600.
- **D-04:** No line-number citations anywhere. Cite a file plus a symbol or grep token (PITFALLS.md Pitfall 9).
- **D-05:** Volatile facts (plugin status, versions, counts) are written "as of `<short sha>` (`<date>`)" with a pointer to the source of truth, never as timeless prose (Pitfall 13).

### RT hub: entry shape
- **D-06:** Eight `###` trap entries, matching SC1 and the HUB-01 list. The `getLatencySamples` / `setLatencySamples` entry carries `rt-latency-override` on its `###` heading and has one `####` sub-entry, "called from a class that is not the processor", carrying `rt-setlatency-outside-processor`. That gives 8 entries and all 9 reserved anchors, each on its own line directly above a heading. Fallback if the tooling cannot accept an anchor above a `####`: nine flat `###` entries, with SC1's "8" read as eight traps. — **Reversibility:** costly — spoke docs in Phases 29–31 link to these anchors; the IDs cannot move once published.
- **D-07:** Entry fields, in this order: Symptom · Wrong · Right · Verified against · Detection gate · Applies to (matrix) · Lint rule · Memory. Labels are the words "Wrong" and "Right"; no ❌/✅.
- **D-08:** The hub is the one place a wrong-then-right pair is kept. Each "Wrong" snippet is fenced, at most about 10 lines, with a suppression on the line above for every rule it trips: `<!-- research-lint: allow <rule-id> reason="quoted anti-pattern" -->`. A `suppression-unused` warning means the snippet does not show what the rule catches; fix the snippet.
- **D-09:** "Lint rule" names the rule id and severity and says in one line what it matches. The regex itself is not pasted: it lives in `.claude/scripts/research-lint-rules.yaml`, and a pasted copy would drift and could trip the pattern rules. This is how the entry satisfies SC1's "lint regex"; the verifier should read it that way.
- **D-10:** No new lint rule for `rt-smoothedvalue-reset-nan`. Whether a `reset()` is being used to clear a NaN is not detectable by pattern, and a new rule would shift the baseline Phase 27 just pinned. The entry says "Lint rule: none (not pattern-detectable)" and relies on its detection gate.

### RT hub: proof
- **D-11:** Every trap is re-verified against the JUCE 8.0.15 source in `~/JUCE` during this phase, not paraphrased from memory. "Verified against" cites the JUCE-relative path and symbol, for example `modules/juce_dsp/processors/juce_Oversampling.cpp`, `Oversampling::getLatencyInSamples`. If source and memory disagree, source wins and the difference is noted in the entry and reported in the plan SUMMARY.
- **D-12:** Entries that touch the two NE-patched VST3 files cite the repo copy under `vendored/JUCE-overrides/` and say that it differs from pristine 8.0.15.
- **D-13:** Every "Right" snippet is compiled against 8.0.15 in a scratch tree in the session scratchpad (one small harness with all snippets in one translation unit, built against `~/JUCE`). Nothing from the harness is committed. Each entry records "Compiled against JUCE 8.0.15, `<date>`", or "Illustrative (not compiled)" with a reason.
- **D-14:** The `getLatencySamples()` override "Wrong" snippet is also compiled, expecting failure. The compiler's error is the entry's Symptom. This is the negative control for the harness.
- **D-15:** Where a plugin or module already ships the fix, the entry adds "Shipped example: `<repo path>` (grep `<token>`)".
- **D-16:** JUCE facts come from `~/JUCE` only. Not Context7, docs.juce.com or GitHub `master`: all three return JUCE 9 (STACK.md).

### Per-plugin open/fixed matrix
- **D-17:** Each matrix lists only the plugins and shared modules where the trap's pattern occurs at HEAD. No 49-row grid. A trap that occurs nowhere gets one line saying so.
- **D-18:** Status is re-derived from source at HEAD with `git grep` over `plugins/` and `modules/`, then reconciled with memory. Shipped code wins on disagreement, and each disagreement is listed in the plan SUMMARY.
- **D-19:** Columns: Plugin or module · Status (`open` / `fixed`) · Fixed in (version from the plugin's CHANGELOG, else "unrecorded") · Evidence (repo path + grep token). `fixed` requires the fix to be visible in source; a memory claim alone is not enough.
- **D-20:** A shared-module row covers that module's consumers; consumers are not repeated as rows.
- **D-21:** Each matrix carries its as-of stamp (D-05) and one line saying the lint does not check it and Phase 33's coverage audit is the next refresh.
- **D-22:** Open defects found by the re-grep that memory does not record are marked `open` in the matrix and collected into one list in the plan SUMMARY, for the user to route to `/improve`. No plugin or module edits. Hub agents do not write memory; memory reconciliation is Phase 33.

### Licensing hub
- **D-23:** `lic-permitted-dependencies` has two tables. "Linked today" is derived from the repo at HEAD: `.gitmodules`, every `FetchContent_Declare`, `modules/registry.yaml`, bundled fonts and runtime libraries. "Usable under AGPL-3.0, not linked" holds Essentia and IEM. Capicola and Hairball go in only if their licence is read from source; otherwise they are tagged `[UNVERIFIED]`.
- **D-24:** Row fields: Dependency · SPDX id · Licence source (repo path to the licence file or header, or URL + fetch date) · Version (from the pin file) · Used by · Obligation, one line.
- **D-25:** SAF per-module licences are read from the source headers of the checked-out submodule `plugins/O-Orbit/libs/SAF` at its pinned commit (v1.3.4), citing header path + grep token. Which modules are enabled comes from `plugins/O-Orbit/CMakeLists.txt`. The `saf_sofa_reader` ISC-vs-GPLv2 disagreement is settled from the header; STACK.md's "ISC" is a lead to confirm, not a source.
- **D-26:** Wording. One disclaimer line in the preamble: the doc records the project's position and is not legal advice. Every compatibility judgment starts with the literal words "Project position:". Licence facts are given as an SPDX id plus a source. No imperative advice to third parties.
- **D-27:** What the position rules out (DRM, activation and iLok-style schemes, proprietary-only SDKs) is covered inside `lic-agpl-position` and `lic-permitted-dependencies`, so the FIX-03 spoke docs have a link target. No `lic-` anchors are appended.
- **D-28:** The repo has an `/add-licensing {PluginFolder} {product-id}` workflow. The hub describes what that workflow actually does at HEAD (read the command and the code it adds) and does not assume it is either absent or compatible. A conflict with the AGPL position is reported to the user in the plan SUMMARY; the hub does not resolve it.
- **D-29:** `lic-pwyw` states the pay-what-you-want context from (memory: `project_juce_agplv3_election_pwyw`) and the public repo's own files. No revenue figures and no private details.
- **D-30:** `lic-juce-security-releases` records, with URL + fetch date: 8.0.16 and 8.0.17, their dates and what each hardens; the current pin from `.github/juce-version.txt`; which suite surfaces parse untrusted input (preset XML / ValueTree, WAV / AIFF loading); status "deferred, no bump this milestone"; decision owner: the maintainer; and revisit triggers. It makes no recommendation.
- **D-31:** `lic-juce-licence-tiers` is read from the licence file shipped in `~/JUCE` 8.0.15, plus the JUCE site with URL + fetch date. `lic-vst3-sdk-licence` is read from the SDK copy bundled in `~/JUCE`.

### Host hub
- **D-32:** The eight reserved entries, plus three appended ones backed by `critical_*` memory: `host-logic-au-io-config-cache` (memory: `critical_logic_caches_au_io_config_per_version`), `host-au-variant-shadowing` (memory: `critical_dev_release_variant_shadowing`) and `host-dorico-playback-template` (memory: `critical_dorico_distribution_mechanism`). Eleven entries, no more. — **Reversibility:** costly — appended anchor IDs become link targets as soon as they are in the registry and README.
- **D-33:** `host-au-cache` covers the macOS AudioUnit cache and registrar behaviour (the clear-and-reinstall sequence in `CLAUDE.md`). Logic's per-version I/O configuration cache is the separate appended entry and the two cross-link.
- **D-34:** A closing section "Related traps (memory only)" lists other host-facing slugs one line each, with no content copied: `pattern_stale_host_instance_vs_offline_repro`, `pattern_generation_reaper_freezes_when_host_idles_audio_thread`, `critical_dorico_microtonal_top_level_fields`, `pattern_cold_auval_after_install_rescans_registry`, and any other host-facing slug the agent finds.
- **D-35:** Entry fields: Host and format · Symptom · Cause · What to do · How to detect · Applies to · Source (memory slug and/or repo path + grep token). "Applies to" follows D-17..D-22 where the workaround lives in plugin code; otherwise it names the affected plugins in a line.
- **D-36:** The first `##` section is one summary table: one row per entry, columns for where it was observed (Logic AU · Dorico VST3 · any VST3 host · any AU host). A host that was not tested reads "not tested". No claims about Reaper, Ableton or Pro Tools unless memory or shipped code backs them.
- **D-37:** `host-dorico-note-expression` states that live mid-note Note Expression is dropped (memory: `pattern_note_expression_module_same_block_pitch_keyed`) and lists the Dorico-as-AU microtonal question (`.planning/research/questions.md` Q1) as open and `[UNVERIFIED]`. No Dorico experiments this phase.
- **D-38:** No new hands-on host testing. The hub projects memory and shipped code. A host version is stated only where memory records it.

### Tooling and wave shape
- **D-39:** The reserved anchor IDs are fixed, and the three appended IDs in D-32 are fixed here, so the three hub agents never need to touch shared files to agree on names. At wave close the orchestrator registers the appended anchors (registry YAML first, then the README table), in the same commit as the index files.
- **D-40:** Add a machine check that every reserved anchor appears exactly once, in its own hub file, in the D-04 form (`<a id="…"></a>` on its own line above a heading). Today the lint validates the registry but not the hub files, so SC1's "every rule points at an existing hub anchor" is not yet enforced. It goes in `check-research-corpus.sh` with a `--self-test` case, per the Phase 26/27 rule that a new CHECK adds a case.
- **D-41:** Fold in 27-REVIEW IN-06: CHECK 11 compares (anchor, hub file) pairs, not anchor IDs alone. Update the IN-06 row in `27-REVIEW-DISPOSITION.md` when it lands.
- **D-42:** Wave shape: three hub plans in parallel, one new file each, then one orchestrator plan (appended-anchor registration, README table, D-40 and D-41, index regeneration, corpus check). The RT agent owns the hub-anchor fields of the rules YAML during the parallel wave; the orchestrator's YAML edit comes after it.

### Carried forward (locked earlier, restated for the planner)
- Anchor form, suppression spelling, citation forms, banner and callout forms: 27 D-01..D-09, as documented in `research/README.md`.
- Rule IDs and reserved anchor IDs are never renamed or removed.
- Memory is cited by slug, never by path, and never copied.
- Lint is report-only until Phase 33; "0 errors" for the hubs means no error-severity finding left unsuppressed, and no suppression without a reason.
- Commit discipline from ROADMAP.md §"Milestone Rules": path-scoped commits naming each file, a `git status` re-check before every commit, never stage `.claude/` wholesale.

### Claude's Discretion
- Exact heading wording, entry order within a hub, and how the preamble bullets are phrased.
- `keywords`, `stages`, `agents` and `plugins` values in each hub's frontmatter.
- The scratch harness layout for D-13.
- Which further slugs go in the host hub's "Related traps" list.
- The exact `git grep` token per trap for the matrices (start from the lint rule's pattern).
- Whether D-40 is a new CHECK or an extension of CHECK 11.

</decisions>

<canonical_refs>
## Canonical References

**Downstream agents MUST read these before planning or implementing.**

### Scope and rules
- `.planning/ROADMAP.md` §"Phase 28: Hub Docs" — SC1–SC4, parallelism, commit notes.
- `.planning/ROADMAP.md` §"Milestone Rules" — commit discipline for the shared checkout.
- `.planning/REQUIREMENTS.md` — HUB-01, HUB-02, HUB-03; EDGE-01 is Phase 33.
- `.planning/phases/27-corpus-contract-lint-baseline/27-CONTEXT.md` — D-01..D-09 (suppression, anchors, banner, callout, citations).
- `.planning/phases/27-corpus-contract-lint-baseline/27-REVIEW-DISPOSITION.md` — IN-06 row (D-41).

### The contract the hubs must satisfy
- `research/README.md` — frontmatter fields, anchor form, reserved anchor table, suppression, citation rules, lint rule table. The orchestrator edits its hub table at wave close.
- `.claude/scripts/research-lint-rules.yaml` — `hubs:` block (reserved anchors), `forms:`, rule definitions and patterns.
- `.claude/scripts/research-lint.py` — `--list-anchors`, `--list-rules`, `--self-test`; `_load_hubs` validates the registry only.
- `.claude/scripts/check-research-corpus.sh` — CHECK 11 and CHECK 12; site of D-40 and D-41.
- `.claude/resource-index.schema.json` — schema 1.1.0.
- `.claude/scripts/verify-freshness.py` — stamping (D-02).

### Design inputs
- `.planning/research/FEATURES.md` — rows A1 (RT traps content), D5 ("Applies to" matrix), D-1 (licensing), D-5 (host quirks).
- `.planning/research/ARCHITECTURE.md` §"Pattern 1: Hub-and-spoke facts" and the memory-to-research direction of truth. Its `{#id}` anchors, `RT-03` numbering and `memory_refs` frontmatter are superseded.
- `.planning/research/PITFALLS.md` — Pitfall 1 (compile the sample), 2 (memory vs shipped code), 4 (invented citations), 9 (line numbers drift), 13 (volatile facts); §"Security Mistakes" (legal claims as project position; no secrets).
- `.planning/research/STACK.md` — JUCE source of authority (`~/JUCE` 8.0.15, never JUCE 9 sources), upstream version table (8.0.16 / 8.0.17 security releases), SAF licence lead.
- `.planning/research/AUDIT-2026-11-17.md` §"Category 1" and the licensing rows of §"Category 2" — what the spokes get wrong, so the hubs cover it.
- `.planning/research/questions.md` Q1 — Dorico-as-AU microtonal open question (D-37).

### Sources of fact
- `.github/juce-version.txt` — JUCE pin (8.0.15).
- `vendored/JUCE-overrides/` and its `MANIFEST.txt` — the two NE-patched VST3 files (D-12).
- `plugins/O-Orbit/libs/SAF/` — SAF submodule, v1.3.4, licence headers (D-25); `plugins/O-Orbit/CMakeLists.txt` — enabled SAF modules.
- `plugins/O-Octagon/CMakeLists.txt`, `plugins/O-TextureForge/CMakeLists.txt`, `plugins/O-Texture/CMakeLists.txt` — `FetchContent_Declare` pins (umappp, nanoflann, anira).
- `.gitmodules`, `modules/registry.yaml` — dependency inventory (D-23). `modules/registry.yaml` has another session's uncommitted edits: read only, never stage.
- `CLAUDE.md` §"Plugin Cache Clearing" — AU cache sequence and the dev/release variant note (D-33).
- `troubleshooting/patterns/juce8-critical-patterns.md` — existing trap write-ups; read for coverage, do not edit (EDGE-01 is Phase 33).
- `research/licensing-distribution.md` — the pre-AGPL doc the licensing hub replaces as the reference; read only.

### Memory slugs to cite (by slug only)
- RT: `critical_juce_oversampling_4x_fir_latency_is_fractional`, `pattern_oversampler_overruns_on_oversized_host_block`, `critical_default_drywetmixer_ignores_setwetlatency`, `critical_iir_filter_default_ctor_is_first_order`, `pattern_arraycoefficients_rt_safe_iir`, `critical_juce_synthesiser_voice_steal_allocates`, `critical_smoothedvalue_reset_does_not_clear_a_nan`.
- Licensing: `project_juce_agplv3_election_pwyw`.
- Host: `critical_logic_only_named_surround_formats`, `critical_juce_buffer_order_vs_logic_device_order`, `critical_au_hands_unrouted_sidechain_silence`, `critical_juce_base_bypass_leaks_sidechain_main_input`, `critical_dorico_keyswitch_routing`, `critical_dorico_distribution_mechanism`, `pattern_note_expression_module_same_block_pitch_keyed`, `critical_vst3_nested_param_write_in_listener_never_reaches_host`, `critical_logic_caches_au_io_config_per_version`, `critical_dev_release_variant_shadowing`.

### New files
- `research/juce8-realtime-safety-traps.md`, `research/agpl-licensing-dependencies.md`, `research/host-format-quirks.md`.

</canonical_refs>

<code_context>
## Existing Code Insights

### Reusable Assets
- `research-lint.py --list-anchors` / `--list-rules`: the authoritative anchor and rule lists the hubs are written against.
- `check-research-corpus.sh`: the acceptance check at the end of every plan; numbered CHECKs with token-keyed `--self-test` mutations.
- `research/README.md` examples of record for the anchor, suppression and citation forms.
- `~/JUCE` at 8.0.15 with the NE patch applied, byte-identical to `vendored/JUCE-overrides/` for the two patched files.
- Shipped fixes to point at: the `WtSynthesiser.h` port (voice steal), the O-Contrabass 1.12.3 chunked oversampler.

### Established Patterns
- The index generator skips `README.md` and indexes everything else under `research/`, so the three hubs are indexed as soon as their frontmatter validates.
- The lint's `repo-path-missing` rule skips `modules/juce_*` tokens, so JUCE-relative source paths can be cited in backticks without tripping it.
- Pattern rules read prose backticks as well as fences for some rules (`iir-default-ctor`, `stock-synthesiser`, `oversampler-no-chunk`), so hub prose that names a trapped API may need a suppression too.
- A new zero from a gate is trusted only after a negative control (memory: `pattern_new_lint_zero_must_agree_with_independent_scan`).
- Research prototypes are built in a scratch tree with the repo untouched (memory: `pattern_scratch_single_plugin_tree_for_research_prototypes`).

### Integration Points
- Phase 29 "Corrected" callouts and Phases 30–32 trap links target these anchors.
- PostToolUse hooks regenerate `.claude/resource-index.json` and `.claude/frontmatter-issues.txt`; the orchestrator commits them once, at wave close.
- Untracked or foreign files never to stage: `.claude/agent-memory/*`, `.claude/compaction-snapshot.md`, `.planning/state.json`, `modules/registry.yaml`.

</code_context>

<specifics>
## Specific Ideas

- Anchor placement of record for the split latency entry (D-06):

  ```markdown
  <a id="rt-latency-override"></a>
  ### getLatencySamples() is non-virtual; report with setLatencySamples()

  <a id="rt-setlatency-outside-processor"></a>
  #### Called from a class that is not the processor
  ```
- Matrix shape of record (D-19), under an "As of `<sha>` (`<date>`)" line:

  | Plugin / module | Status | Fixed in | Evidence |
  |---|---|---|---|
  | O-Contrabass | fixed | 1.12.3 | `plugins/O-Contrabass/Source/…` (grep `<token>`) |
- Known matrix leads from memory to confirm against source: oversampler overrun fixed in O-Contrabass 1.12.3, open in O-Bowed and O-Reed; default `DryWetMixer` open in O-Strata and O-Marimba.
- Licensing judgment form of record (D-26): "Project position: GPL-3.0 code can be combined with this AGPL-3.0 project (GPLv3 §13, `<URL>`, fetched `<date>`)."

</specifics>

<deferred>
## Deferred Ideas

- Pointer line from `troubleshooting/patterns/juce8-critical-patterns.md` to the RT hub: EDGE-01, Phase 33.
- A lint rule for the SmoothedValue NaN trap: not pattern-detectable today; revisit only if a reliable pattern appears.
- A lint or generator that keeps the per-plugin matrices current: Phase 33's coverage audit (LINT-05) is the nearest owner.
- Writing newly found open defects into memory: Phase 33 memory reconciliation, or the `/improve` session that fixes them.
- Fixing the open defects themselves in plugin source: `/improve` per plugin, outside this milestone.
- Applying JUCE 8.0.16 / 8.0.17: a pin-bump decision for the maintainer, outside v1.6.
- Answering the Dorico-as-AU microtonal question by experiment: needs a Dorico session; stays open in `.planning/research/questions.md`.
- Host coverage for Reaper, Ableton and Pro Tools: needs hands-on testing; not asserted here.

### Reviewed Todos (not folded)
- "Add NSIS Windows installer to GitHub Actions": packaging, unrelated (keyword-only match; also reviewed in Phases 26 and 27).
- "Repository cleanup and efficiency improvements": general repo hygiene, unrelated.
- "Secrets-free push/PR workflow that builds and runs the test targets": CI; a research-lint CI job is FUT-CI at most.

</deferred>

---

*Phase: 28-hub-docs*
*Context gathered: 2026-11-18*
