# Stack Research

**Domain:** Research-corpus tooling for a JUCE 8 plugin suite (frontmatter schema, doc lint, generated coverage audit, version-accurate doc authoring)
**Milestone:** v1.6 Research Corpus Refresh
**Researched:** 2026-11-17
**Confidence:** HIGH. Every claim about the existing tooling comes from reading or running the scripts in this repo. Upstream versions were checked on 2026-11-17 against GitHub release APIs and pinned-tag source.

---

## Read This First: Three Defects in the Existing Tooling

The new work stands on tooling that is broken today. Fix these first. They are the reason the corpus drifted without anyone noticing.

| # | Defect | Evidence (reproduced 2026-11-17) | Consequence |
|---|--------|----------------------------------|-------------|
| D1 | **The index has been frozen since 2026-08-20.** One invalid doc aborts the whole manifest. | `generate-resource-index.py` validates the full manifest with `jsonschema.validate()` and calls `sys.exit(1)` on the first error. A dry run gives 87 valid docs and 2 schema errors, both in `research/i18n-zh-hans-localization.md` (created 2026-09-01): `summary` is 546 chars (limit 500) and keyword `zh-Hans` has uppercase. `regenerate-manifest.py` sends the generator's stdout and stderr to `DEVNULL` and always exits 0. | Since that doc landed, every research write has failed to reindex, with no message. This is the audit's "19 unindexed" and "3 valid but post-regen" finding. The audit blamed missing frontmatter; the real cause is this. |
| D2 | **Context injection crashes for every stage agent.** | `discover-resources.py:124` reads `doc["stages"]`, `:129` reads `doc["agents"]` and `:207` reads `doc["summary"]` without a default, but the schema makes all three optional. 29 of the 84 indexed docs have no `summary`. `python3 .claude/scripts/inject-context.py --stage 2 --agent dsp-agent --plugin O-Comp` prints `Warning: Context injection failed: 'stages'`. | The keyword-matched discovery that `plugin-workflow`, `plugin-planning` and `improve-milestone` call returns nothing. New `status` and `superseded_by` fields would have no effect on agents until this is fixed. |
| D3 | **Validator errors never reach Claude, the validator disagrees with the schema, and it runs on the wrong paths.** | `validate-research-frontmatter.py` exits **1**. For PostToolUse hooks, Claude Code shows stderr to Claude only on exit **2**; exit 1 is a non-blocking notice for the user (code.claude.com/docs/en/hooks, "Exit code 2 behavior per event"). The validator's `VALID_TYPES` has 4 values; the schema allows 7 (`deep-research`, `reference` and `research-synthesis` are already used by 6 docs). Keyword limits differ: 15 in the validator, 20 in the schema. The path check `"research" in parts` also matches `.planning/research/*.md` (GSD files like this one). | The zh-Hans doc was flagged when it was written, but only to the user, and only on the first stderr line. Valid docs of the three extra types are rejected. GSD research files get false errors. |

**Also found:**
- `O-Contrabass-bass-waveguide-stability.md` has keywords with spaces and uppercase (`digital waveguide`, `Thiran allpass`). Adding its missing `domain` field as-is would add another schema-invalid doc. Under today's generator, one bad doc freezes the whole index again.
- `verify-freshness.py:37` hardcodes `DEFAULT_JUCE_VERSION = "8.0.4"`, and its `--all` mode stamps every doc as verified today. That is how 54 docs claim `juce_version: 8.0.4` and 29 claim `last_verified: 2026-02-*` without having been checked.

---

## Recommended Stack

### Core Technologies (all already installed; nothing new)

| Technology | Version (verified locally) | Purpose | Why |
|------------|---------------------------|---------|-----|
| Python | 3.14.2 (`/Library/Frameworks/.../3.14/bin/python3`, the `python3` that hooks resolve) | All research tooling | Every existing hook, validator and script is Python. Stay in one language. |
| PyYAML | 6.0.3 | Frontmatter parsing, lint rules file, `modules/registry.yaml` | Already a hard dependency of the generator and validator. |
| jsonschema | 4.26.0 (Draft 2020-12) | Single source of truth for the frontmatter and index-entry contract, including conditional rules (`if`/`then`) | Already an optional import in the generator and discovery script. Draft 2020-12 `if`/`then` can express "superseded requires superseded_by" without Python code. |
| Python `re` + a fenced-code state machine | stdlib | Deprecated-pattern lint | Corpus fences: 875 `cpp`-tagged, about 1,100 untagged, plus cmake, python and js. Every rule is a regex over code or prose. No markdown AST is needed. |
| `~/JUCE` release tree | 8.0.15 (`CMakeLists.txt:37` reads `project(JUCE VERSION 8.0.15)`; `juce_core/system/juce_StandardHeader.h:44` reads `JUCE_BUILDNUMBER 15`) | Authority for every JUCE API claim | This is the tree the build compiles (`CMakeLists.txt` → `add_subdirectory(/Users/taylorbrook/JUCE)` unless `$JUCE_DIR` is set). It is not a git checkout. |
| `gh api` | (installed and authenticated) | Upstream release and tag facts, and reading third-party source **at the pinned tag** | Gives exact `?ref=<tag>` reads. Context7 indexes the default branch, which is now the wrong version for JUCE and ANIRA (see Version Compatibility). |

### New and Changed Files

Keep everything under `.claude/` and `research/`, the milestone's commit scope.

| File | New / Change | Purpose |
|------|-------------|---------|
| `.claude/scripts/research_corpus.py` | **New** shared module. Use an underscore name so it imports normally; the existing hyphenated files need `importlib.util`. | One copy of: `RESEARCH_DIR`, a doc iterator (excludes `README.md` as today), a frontmatter parser that tolerates CRLF (returns `fm, body, body_first_line`), enums loaded from the schema, and `current_facts()`, which derives the facts listed below from repo sources. Today, parsing is copied in the generator, validator and freshness script, and their copies have drifted. |
| `.claude/resource-index.schema.json` | **Change** | Add `status`, `superseded_by`, `stale_reason` and `plugins` to `$defs/DocumentEntry`, which has `additionalProperties: false` and would reject the new fields otherwise. Add `if`/`then` coupling rules. Bump `version` const `1.0.0` → `1.1.0` and change the generator in the same commit. |
| `.claude/scripts/generate-resource-index.py` | **Change** | (a) Validate **each entry** against `$defs/DocumentEntry`, then skip invalid docs and list them in `frontmatter-issues.txt` instead of aborting (fixes D1). (b) Pass the new optional fields through; today `build_document_entry` hardcodes the field list, and the `OPTIONAL_FIELDS` constant is unused. (c) Exit non-zero only on I/O or schema-load failure. (d) Optional: skip the rewrite when `documents` is unchanged, so the `generated` timestamp doesn't churn the git diff. |
| `.claude/hooks/regenerate-manifest.py` | **Change** | Capture generator stderr. On non-zero exit, or when docs were skipped, **exit 2** with a one-line summary, e.g. `resource-index: 2 docs skipped — see .claude/frontmatter-issues.txt`. Anchor the path match to `<root>/research/`. |
| `.claude/hooks/validators/validate-research-frontmatter.py` | **Change** | Validate against the schema's `DocumentEntry` instead of hand-coded enums (normalise PyYAML `date` → ISO string and add `path` first). Keep the hand-coded checks only as a fallback when jsonschema is missing. Add cross-field Python checks: `superseded_by` targets exist; `plugins` entries exist in PLUGINS.md. Warn on unknown keys, so a typo like `superseeded_by` is caught. **Exit 2** on errors. Anchor to `<root>/research/`. Run the lint's error-tier rules on the written file (see Stack Patterns). |
| `.claude/scripts/research-lint.py` | **New** | Deprecated-pattern, staleness, fact-drift and banner lint over `research/**/*.md`. CLI modes: full corpus, single file, `--json`, `--self-test`. |
| `.claude/research-lint-rules.yaml` | **New** | Rules as data: `id`, `scope` (`code`/`prose`/`any`), `pattern`, optional `requires_nearby` (a caveat regex within ±N lines that downgrades or clears a hit), `severity`, `message`, `memory` (the memory file the rule cites), and **`bad:` / `good:` samples**. `--self-test` checks that every `bad` sample trips its rule and every `good` sample does not. |
| `.claude/scripts/generate-coverage-audit.py` | **New** | Rebuilds the generated sections of `research/coverage-audit.md` from PLUGINS.md, `plugins/*/`, plugin-local research, frontmatter and lint JSON. Modes: `--write`, `--check` (exit 1 if the file would change, ignoring the date line). |
| `.claude/scripts/verify-freshness.py` | **Change** | Read the JUCE version from `.github/juce-version.txt` instead of hardcoding `8.0.4`. **Remove `--all`**, or gate it behind `--i-verified-every-file`, since batch stamping fakes verification. Keep per-file stamping as the "I verified this doc today" action. Turn `--check` into a thin alias for `research-lint.py --only staleness`. |
| `.claude/scripts/discover-resources.py` | **Change** (fixes D2) | Use `.get(..., [])` / `.get(..., "")` for `stages`, `agents` and `summary`. Exclude `status: superseded` and offer the `superseded_by` target instead. Multiply the score of `stale` and `historical` docs by 0.5. Return `status` so `inject-context.py` can label it, e.g. `[STALE: <stale_reason>]`. |
| `.claude/scripts/inject-context.py` | **Small change** | Print the status label next to the title. Already reads `summary` with `.get`. |

### Extended Frontmatter Contract

| Field | Type | Required when | Rule |
|-------|------|---------------|------|
| `last_verified` | `YYYY-MM-DD` | `status: current` or `snapshot` | Set only by `verify-freshness.py <file>` after a human or agent has actually checked the doc. For `snapshot` docs it is the market data's as-of date. |
| `juce_version` | `X.Y.Z` | The doc has any fenced code that uses `juce::` or a JUCE class (lint rule `juce-code-needs-juce_version`) | The version the code was checked against. If it is below the pin (`.github/juce-version.txt` = 8.0.15), the doc is version-stale. Pure-math DSP docs and market docs omit it. |
| `status` | enum `current \| stale \| superseded \| historical \| snapshot` | Optional during the milestone. **Make it required in the final phase**, once all docs are stamped. A missing value is read as `current`. | `stale` is already used in 4 docs with `stale_reason`, so keep that spelling. `historical` covers pre-build briefs and plans kept for history (requires an `## As Built` section). `snapshot` covers market docs, which are dated and never age-stale. |
| `superseded_by` | `research/…md` string or a list of them | `status: superseded` (schema `if`/`then`) | Every target must exist and must not be the doc itself. Checked in Python, since the schema can't test file existence. |
| `stale_reason` | string (10–300 chars) | `status: stale` | Already in use. Formalise it in the schema. |
| `plugins` | list of `O-…` names | Optional, but strongly recommended on any plugin-specific doc | **A fifth new field, recommended.** It is the deterministic join between a plugin and its docs for the coverage audit. Migrate the existing scalar `plugin:` (4 docs). Validated against PLUGINS.md names. Without it, coverage falls back to counting name mentions in doc bodies, which is noisy: `coverage-audit.md` itself mentions every plugin. |

Body contract the lint enforces: when `status ≠ current`, the first block after the H1 must be a blockquote banner of the form `> **Status: Superseded** — by [x](x.md). <one line>`. The status word must match the frontmatter. This makes "banner + as-built note" (the user's 2026-11-17 decision) checkable by machine.

### Lint Rule Set (seed)

Severity: **error** = a deterministic defect in the doc. **warn** = needs a caveat or suppression. **info** = report only. Rules with `requires_nearby` clear when an explaining caveat sits within ±10 lines.

| Rule id | Scope | Pattern (sketch) | Sev | Evidence / memory |
|---------|-------|------------------|-----|-------------------|
| `latency-override` | code | `getLatencySamples\(\)\s*(const\s*)?(noexcept\s*)?override` | error | `juce_audio_processors_headless/processors/juce_AudioProcessor.h:846` is non-virtual `noexcept`. 14 hits in 5 files. |
| `setlatency-outside-processor` | code | `setLatencySamples\s*\(` inside a class that doesn't derive from `AudioProcessor` (heuristic: nearest preceding `class|struct` line) | warn | dynamics-processing :819 |
| `latency-int-cast` | code | `\(int\)\s*\w*[Oo]versampl\w*.*getLatencyInSamples` | warn | `critical_juce_oversampling_4x_fir_latency_is_fractional` |
| `iir-default-ctor` | code | `IIR::Filter<[^>]+>\s+\w+\s*;` and `std::array<[^;]*IIR::Filter` | warn, `requires_nearby: (prepare|coefficients\s*=)` | `critical_iir_filter_default_ctor_is_first_order` (8 + 1 hits) |
| `drywet-default-ctor` | code | `DryWetMixer<[^>]+>\s+\w+\s*;` | error | `juce_DryWetMixer.h:68` default ctor vs `:71` `explicit DryWetMixer(int maximumWetLatencyInSamples)`; `critical_default_drywetmixer_ignores_setwetlatency` |
| `coeffs-make-rt` | code | `Coefficients(<[^>]*>)?::make\w+` | warn, `requires_nearby: (audio thread|allocat|prepare|message thread)` | 57 hits in 17 files. Must be caveated or it drowns the report. |
| `stock-synthesiser` | code | `juce::Synthesiser\b` / `\bSynthesiser\s+\w+\s*;` | warn | `critical_juce_synthesiser_voice_steal_allocates` |
| `oversampler-no-chunk` | code | `processSamplesUp\s*\(` with no `jmin`/chunk loop within ±15 lines | warn | `pattern_oversampler_overruns_on_oversized_host_block` |
| `webview-no-backend` | code | `WebBrowserComponent::Options` with no `withBackend` in the same fence | error | `critical_webview2_runtime_gotchas_windows` |
| `juce-version-mention` | prose | `JUCE\s*8\.0\.(\d+)` where the number < pin, and the line has no `(was|then|historic|upgraded|from)` | info | Version facts |
| `juce-code-needs-juce_version` | file | Any fence containing `juce::`, with no `juce_version` in frontmatter | warn | Contract above |
| `juce-version-stale` | file | `juce_version` < pin and `status: current` | warn | 54 docs at 8.0.4, 5 at 8.0.14, 1 at 8.0.9 |
| `age-stale` | file | `last_verified` older than **180 days**, `status: current` | warn | Replaces the 90-day check in verify-freshness. Version drift is the main signal; 90 days across 116 docs produces constant churn. |
| `fact-drift` | prose | Dependency or module version strings (`umappp v?X.Y.Z`, `anira`, `onnxruntime`, `nanoflann`, `note-expression X.Y.Z`, `\b\d+ plugins\b`) that differ from `current_facts()` | warn (current) / skip (historical, snapshot) | Category 2 of the audit |
| `licence-pre-agpl` | prose | `iLok|activation server|VST3 SDK.*proprietary|avoid.*AGPL` | warn | Licensing is AGPL-3.0 since 2026-08-01 |
| `banner-mismatch` | file | `status ≠ current` with no matching banner | error | Contract above |
| `superseded-target-missing` | file | `superseded_by` path doesn't exist | error | Contract above |
| `historical-needs-as-built` | file | `status: historical` with no `^## As Built` | warn | User decision 2026-11-17 |

**Suppression:** put `<!-- research-lint: allow <rule-id> — <reason> -->` on the line before a fence or line. It renders invisibly. It is needed because docs legitimately show wrong-then-right pairs; fft-artifact-prevention has the correct pattern at :648 after the wrong one at :599. A suppression without a reason is itself an error.

**Output:** `research/x.md:599: error latency-override getLatencySamples() is non-virtual in JUCE 8.0.15 (memory: critical_…)`. This greps cleanly and matches the repo's other gates.

### Facts Derived Live by `current_facts()`

Never hand-maintain a facts file; it would drift exactly the way the docs did.

| Fact | Source of truth | Value today |
|------|-----------------|-------------|
| JUCE pin | `.github/juce-version.txt` (also `vendored/JUCE-overrides/MANIFEST.txt` `juce_version`) | 8.0.15 |
| ANIRA | `plugins/O-Texture/CMakeLists.txt` FetchContent `GIT_TAG` | v2.1.0 |
| ONNX Runtime | `plugins/O-Texture/CMakeLists.txt` `set(ONNXRUNTIME_VERSION …)` | 1.19.2 |
| umappp, nanoflann | `plugins/O-TextureForge/CMakeLists.txt` `GIT_TAG` | v3.3.2, 1.10.1 |
| SAF | `git submodule status plugins/O-Orbit/libs/SAF` (describe) | v1.3.4 (b6fe1882) |
| Module versions | `modules/registry.yaml` → `modules[].{name,version}` (do **not** trust `used_by`; see the eb-garamond memory) | e.g. note-expression 1.1.2 |
| Plugin set, versions, types | `PLUGINS.md` rows `^\| O-`, **deduplicated** (union-merge duplicate rows; CLAUDE.md), cross-checked against `plugins/*/` dirs | 49 rows = 49 dirs |
| pluginval in CI | regex over `.github/workflows/*.yml` | v1.0.3 |

Scan FetchContent generically (all `plugins/*/CMakeLists.txt` and `modules/**/CMakeLists.txt`) rather than by plugin name, so new dependencies appear without code changes.

### Coverage-Audit Generator Design

- **Inputs:** deduplicated PLUGINS.md rows (name, status, version, Type column as "core technique"); `plugins/*/` directories (report a row without a dir, or a dir without a row); top-level docs by `plugins:` frontmatter and by filename prefix `O-<Name>-`; plugin-local research `plugins/<Name>/.planning/**/RESEARCH*.md` and `plugins/<Name>/.ideas/**/*research*.md` (skip `build/`, `node_modules/`); frontmatter `domain` and `status` counts; lint JSON for the stale-docs section; body-mention counts as a secondary "mentioned in" column only.
- **Classification per plugin:** `Covered` (at least one top-level doc with `status: current` listing the plugin), `Stale-only`, `Plugin-local only`, `None`. This produces the audit's "no research anywhere" list (O-DigiDelay, O-Comp, O-MultiBandCompressor, O-AnalogEQ, O-AnalogSaturation, O-Tremolo, O-Polystutter, O-Lyrica, O-Marimba, O-MicrotonalSampler) automatically.
- **Output:** marker-fenced generated sections, `<!-- generated:begin plugin-coverage -->` … `<!-- generated:end plugin-coverage -->`, so the hand-written narrative (gap priorities, approvals) survives regeneration. Output is deterministic: sorted, no timestamps except one `Generated:` line that `--check` ignores. The script never touches the doc's own frontmatter except `last_verified`.
- **Exclude `coverage-audit.md` from its own mention counts.**
- After `--write`, call the index generator in-process. Script writes don't fire PostToolUse hooks, which only fire on Claude's Write/Edit.

---

## Authoring Version-Accurate Docs (requirement 4)

**JUCE API claims: use local source only.**
1. Confirm the tree: run `grep -m1 "project(JUCE" ~/JUCE/CMakeLists.txt`, which must print 8.0.15, and check `echo $JUCE_DIR` is unset or points at the same tree.
2. Overrides take precedence. For VST3 claims, read `vendored/JUCE-overrides/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp` and `.../juce_audio_processors_headless/utilities/juce_VST3ClientExtensions.h` **first**. `bash scripts/check-juce-overrides.sh --juce-root ~/JUCE` proves the overrides derive from 8.0.15.
3. Watch the module split. Since 8.0.9, `AudioProcessor` lives in `juce_audio_processors_headless/processors/juce_AudioProcessor.h` (`getLatencySamples` :846, `setLatencySamples` :853). Docs that cite `juce_audio_processors/processors/juce_AudioProcessor.h` give a stale path.
4. Version deltas for the 54 docs stamped 8.0.4: read `~/JUCE/BREAKING_CHANGES.md` (sections 8.0.7, 8.0.9, 8.0.11, 8.0.13) and `~/JUCE/CHANGE_LIST.md`. Examples: `createEditor()` made private, `Typeface::getStringWidth()` removed, the `Displays` `Point<int>` overloads deprecated, deep `var` equality for `DynamicObject`. These are candidate lint rules.
5. Cite as `juce_DryWetMixer.h:71 (JUCE 8.0.15)`, then `verify-freshness.py <file>` to stamp the doc.
6. Unverifiable claims, such as thread-safety of `emitEventIfBrowserIsVisible` (`juce_WebBrowserComponent.cpp:607`, no lock), are written as "unverified in 8.0.15 source", not asserted.

**Do not use Context7, docs.juce.com or GitHub `master` for JUCE.** `juce-framework/JUCE` `master` was **9.0.5** (develop 9.0.6) on 2026-11-17, and 9.0.6 is a published tag since 2026-11-19 (`research/juce9-clap-evaluation.md`, release page fetched 2026-11-21), so all three return JUCE 9 API.

**Third-party dependencies: the pinned tag is the truth, Context7 shows what's new.**
- For "what we use", read the source at the pin: `gh api "repos/anira-project/anira/contents/cmake/SetupOnnxRuntime.cmake?ref=v2.1.0"` shows `LIBONNXRUNTIME_VERSION 1.19.2`.
- For "what's upstream", use `gh api repos/<o>/<r>/releases` or Context7 (`/anira-project/anira`, `/libscran/umappp`).
- **Caveat: Context7's ANIRA index already shows v3 C-ABI material** (`anira_check_abi`, `ANIRA_ABI_MAJOR 3`). Don't paste ANIRA API from Context7 into a doc about the 2.1.0 pin.
- For SAF, licence per module comes from the source headers in the submodule: core ISC, `saf_sofa_reader` ISC (`saf_sofa_reader.h:32`; this settles the audit's ISC-vs-GPLv2 conflict in favour of ISC), `saf_hades` and `saf_tracker` GPLv2-**or-later** (both disabled in `O-Orbit/CMakeLists.txt:9-10`).

---

## Installation

```bash
# Nothing to install. Verified present 2026-11-17:
python3 --version                 # 3.14.2
python3 -c "import yaml"          # PyYAML 6.0.3
python3 -c "import jsonschema"    # 4.26.0 (Draft 2020-12, if/then supported)
# Make jsonschema a HARD requirement of the validator and generator (fail loudly if missing).
# Today a missing jsonschema silently skips validation, which is how invalid entries go unnoticed.
```

---

## Alternatives Considered

| Recommended | Alternative | When to Use the Alternative |
|-------------|-------------|-----------------------------|
| Regex rules in a YAML file, with self-test samples | Vale (prose linter, Go binary) | Only if style and prose rules (terminology, AGPL wording) grow past about 30 rules. Vale can't express "inside a C++ fence with no `withBackend` in the same fence". |
| Extend the JSON Schema and validate frontmatter against `$defs/DocumentEntry` | A separate `research-frontmatter.schema.json` | If frontmatter and index entries diverge substantially. Today they differ only by `path` and `stale_reason`, and two schemas would recreate the drift D3 already shows. |
| Live-derived facts in `current_facts()` | A hand-maintained `research/facts.yaml` | Never. It drifts exactly like the docs did. |
| Lint error tier in the validator hook (exit 2) plus a full-corpus CLI gate at phase verify | A git pre-commit hook | Not in this repo. The shared checkout is used by concurrent sessions (CLAUDE.md), so a pre-commit hook would block other sessions' unrelated commits. |
| Full-corpus lint as a phase-verify gate | A GitHub Actions `research-lint.yml` | Later, if wanted. It is outside this milestone's commit scope (`research/`, `.claude/`), and research isn't part of the release CI. |
| Regex line insertion for adding fields (the `verify-freshness.py` approach) | `ruamel.yaml` round-trip | Only for a bulk rewrite that must keep comments and order across all 116 docs. PyYAML `dump` reorders and reflows, which makes noisy diffs. |

---

## What NOT to Use

| Avoid | Why | Use Instead |
|-------|-----|-------------|
| `verify-freshness.py --all` | It stamps every doc "verified today", which is how 29 docs got a February `last_verified` and 54 got `8.0.4` without review. | Per-file stamping after real verification. |
| Whole-manifest `jsonschema.validate()` with abort | One bad doc freezes the index silently (D1). | Per-entry validation, skip, and report. |
| Hook exit 1 for findings meant for Claude | Claude never sees it (D3). | Exit 2, with a terse one-line-per-finding stderr. |
| Context7, docs.juce.com or JUCE `master` for API claims | They serve JUCE 9.0.5/9.0.6. | `~/JUCE` 8.0.15 plus the vendored overrides. |
| Context7 ANIRA docs for the 2.1.0 pin | They index v3 alpha (C ABI). | `gh api …?ref=v2.1.0`. |
| markdownlint, remark or other Node markdown linters | Style-only, a new toolchain, and they can't encode JUCE semantics. | `research-lint.py`. |
| tree-sitter, clang or compiling doc snippets | Snippets aren't compilable units (fragments with elided members). High cost, low yield. | Regex rules plus `requires_nearby` caveats, plus suppressions with reasons. |
| `python-frontmatter` library | Adds a dependency to do what the existing 2-line regex plus PyYAML does. | `research_corpus.parse_frontmatter` (make it CRLF-tolerant). |
| Making `status` required on day 1 | All 116 docs would fail the validator at once, and edits during the milestone would get exit-2 noise. | Optional now, required in the final phase (one schema change plus a lint gate showing 0 missing). |

---

## Stack Patterns by Variant

**Single-file edit (hook path):** The validator runs schema plus cross-field checks plus lint **error-tier rules only** on that file and exits 2 on any error. Warn and info findings stay out of the hook, because while a stale doc is being fixed piece by piece, warnings would spam every edit. Hook timeout is 5 s today; Python startup plus YAML parsing is about 150 ms per file. Lint is imported as a module, so no subprocess is spawned.

**Full corpus (phase verify / milestone gate):** `research-lint.py --json` gives the coverage generator its stale list. `research-lint.py --max-severity warn` exits 1 on errors only. Before trusting a zero result, run `--self-test` (memory: `pattern_new_lint_zero_must_agree_with_independent_scan`, and "stimulus below threshold = vacuous"). Then run `generate-coverage-audit.py --check`.

**Docs with `status: historical` or `snapshot`:** Skip `fact-drift`, `age-stale` and `juce-version-stale`. Code rules still run, downgraded error → warn. Keep the banner rule at error.

---

## Version Compatibility

| Item | Project pin | Upstream latest (2026-11-17) | Notes for doc authors |
|------|-------------|------------------------------|-----------------------|
| JUCE | 8.0.15 | **8.0.17-security** (2026-11-02), 8.0.16-security (2026-10-13), **9.0.5** (2026-11-02); 9.0.6 published 2026-11-19, after this table's date (`research/juce9-clap-evaluation.md`) | Staying on JUCE 8 is in scope; the security releases are not applied. 8.0.17 hardens XmlDocument, ValueTree-from-stream depth, JSON depth and WAV/AIFF parsing. That matters for the preset/state infra doc and the JUCE 9/CLAP evaluation doc. Record it as a fact; no bump this milestone. |
| ANIRA | v2.1.0 (only to fetch ORT) | v2.3.0 stable (2026-09-02); v3.0.0-alpha.3 (2026-11-06) | 2.3.0 is **not drop-in**: `SetupOnnxRuntime.cmake` is replaced by an `anira-project/backends` v2.4.0 prebuilt layout. O-Texture depends on `ANIRA_ONNXRUNTIME_SHARED_LIB_PATH`. |
| ONNX Runtime | 1.19.2 | 1.32.0 (2026-11-13); ANIRA 2.3.0 pulls 1.26.0 | Pinned through ANIRA. Also fix the stale memory `critical_anira_dylib_distribution` (2.0.3 → 2.1.0). |
| umappp | v3.3.2 | v3.3.2 | Current. Fixes the doc that claims 3.2.0. |
| nanoflann | 1.10.1 | 2.0.2 (2026-11-14) | 2.0.0 is breaking (SO2/SO3 adaptors removed, `KDTreeEigenMatrixAdaptor` owns its index via `unique_ptr`). Docs pin 1.10.1. |
| SAF | v1.3.4 (submodule) | v1.3.4 | Current. Licence facts are given above. |
| pluginval | v1.0.3 (CI) | v1.0.4 stable; v2.0.0-beta3 | The docs' "1.0.4" claim is wrong about CI; that is an open item in repo-modernization-audit. |
| Python / PyYAML / jsonschema | 3.14.2 / 6.0.3 / 4.26.0 | — | `jsonschema.__version__` is deprecated; use `importlib.metadata` if the version is reported. |

---

## Sources

- **Local, HIGH:** `.claude/scripts/{generate-resource-index,verify-freshness,discover-resources,inject-context}.py`, `.claude/hooks/{regenerate-manifest.py,validators/validate-research-frontmatter.py}`, `.claude/settings.json` hooks, `.claude/resource-index.schema.json`. Dry runs reproduced D1 and D2.
- **Local, HIGH:** `~/JUCE` 8.0.15 (`CMakeLists.txt:37`, `juce_StandardHeader.h:44`, `juce_AudioProcessor.h:846/853`, `juce_DryWetMixer.h:68/71`, `juce_IIRFilter_Impl.h:62-63`, `juce_WebBrowserComponent.cpp:607`, `BREAKING_CHANGES.md`); `vendored/JUCE-overrides/MANIFEST.txt`; `plugins/O-Orbit/libs/SAF` headers and `LICENSE.md`.
- **code.claude.com/docs/en/hooks** (via Context7 `/websites/code_claude`), HIGH: PostToolUse exit-2 semantics.
- **GitHub release APIs**, HIGH (primary source): juce-framework/JUCE, anira-project/anira (also `?ref=v2.1.0` / `v2.3.0` cmake), libscran/umappp, jlblancoc/nanoflann (2.0.0 notes), microsoft/onnxruntime, leomccormack/Spatial_Audio_Framework, Tracktion/pluginval.
- **Context7 `/anira-project/anira`**, MEDIUM: confirmed its index reflects v3 alpha (C ABI), which is why it isn't used for the pinned version.

---
*Stack research for: v1.6 Research Corpus Refresh (research tooling)*
*Researched: 2026-11-17*
