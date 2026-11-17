# Pitfalls Research

**Domain:** Refreshing a 116-file technical research corpus (`research/`) in a trunk-based JUCE 8.0.15 plugin-suite repo, with hook-driven indexing, private memory as the trap authority, and concurrent Claude sessions sharing one checkout
**Researched:** 2026-11-17
**Confidence:** HIGH. Most findings come from running this repo's own tooling against the current tree, not from general advice. Section 0 is reproducible from the commands it quotes.

---

## 0. Breakage that already exists (verify first, it changes the phase order)

These are live defects in the tooling this milestone builds on. Each one turns a "drift guard" into a false green, so they come before any doc edits.

| # | Defect (reproduced 2026-11-17) | Evidence | Consequence for v1.6 |
|---|---|---|---|
| Z1 | **The resource index has been frozen since 2026-08-20.** One doc fails the JSON schema: `research/i18n-zh-hans-localization.md` has a 546-character `summary` (max 500) and the keyword `zh-Hans` (must be lowercase). `generate-resource-index.py` calls `sys.exit(1)` before it writes anything. `regenerate-manifest.py` sends stdout and stderr to DEVNULL, so nobody sees the failure. | Running the generator on a scratch copy prints `Manifest validation failed … documents -> 41 -> summary`. Of the 87 parseable docs this is the only schema blocker. | The audit's "3 valid but post-regen" docs are not waiting for a regen. Regen can't succeed at all. Every doc v1.6 adds stays unindexed until Z1 is fixed. `.claude/frontmatter-issues.txt` is just as stale (dated 2026-08-20). |
| Z2 | **Discovery and context injection crash on every query.** `discover-resources.py:124/129` reads `doc["stages"]` and `doc["agents"]` directly. Both fields are optional, and 29 of the 84 indexed docs lack them. | `discover-resources.py --stage 2 --role dsp --keywords fft` → `KeyError: 'stages'`. `inject-context.py --stage 2 --agent dsp-agent …` → `Warning: Context injection failed: 'stages'` with **rc 0**. | Because of the v1.2 "graceful degradation" path, no research doc is reaching any agent prompt right now. Fixing Z1 alone changes nothing an agent can see. |
| Z3 | **The frontmatter "quality gate" is invisible to Claude.** `validate-research-frontmatter.py` exits **1**. For PostToolUse hooks, only exit 2 sends stderr back to Claude (Claude Code hooks docs). Exit 1 is a non-blocking notice to the user. | 22 committed docs fail the validator today. | Any new or edited doc can be committed with invalid frontmatter, and the agent writing it never finds out. |
| Z4 | **The validator and the schema disagree.** The validator allows `type` ∈ {research, algorithm, guide, market-research} and at most 15 keywords. The schema also allows `deep-research`, `reference` and `research-synthesis`, and up to 20 keywords. | 6 docs fail the validator only because of the type enum or keyword count. | If someone "fixes" those types to satisfy the validator, they change values the index already accepts. If the enum is extended in one file only, the two drift further apart. |
| Z5 | **`verify-freshness.py --all` stamps every doc with today's date and `DEFAULT_JUCE_VERSION = "8.0.4"`.** | 28 docs carry `last_verified: 2026-02-06`, which looks like a batch stamp. 54 carry `juce_version: 8.0.4`. | One careless run of the existing tool tells every doc "verified today against 8.0.4". The staleness lint then has nothing to find. |
| Z6 | **The hooks match any path with a `research` component.** The validator and `regenerate-manifest.py` both fire on `.planning/research/*.md` and `plugins/*/.planning/research/*.md`, not just top-level `research/`. | Writing this file triggers both hooks. | You get noise on planning artefacts, plus a full regen every time a planning doc is edited. |
| Z7 | **Bash and Python edits bypass every PostToolUse hook.** | The hooks match `Write\|Edit` only. | A bulk sweep (banners, frontmatter, version stamps) gets no validation and no regen. |

**Rule for the roadmap:** the first phase repairs Z1–Z7. Lint and freshness work only comes after the tooling it relies on reports truthfully.

---

## Critical Pitfalls

### Pitfall 1: Correcting a code sample without compiling it against what this repo actually builds with

**What goes wrong:**
The doc's broken snippet gets replaced with a "fixed" one that is also wrong, now with a freshness stamp vouching for it. Likely shapes:
- Dropping `override` from `getLatencySamples()` but leaving a non-virtual shadowing method in place.
- Moving `setLatencySamples` to `prepareToPlay` but keeping the `(int)` truncation of the fractional 4x FIR latency (59.5).
- "Fixing" `DryWetMixer` by calling `setWetLatency` on a default-constructed mixer, which silently ignores it.
- Replacing `IIR::Filter` with a still-default-constructed variant.

**Why it happens:**
- The fix gets reconstructed from memory of the API rather than from the header.
- JUCE 8.0.15 moved `juce_AudioProcessor.h` into `juce_audio_processors_headless/processors/`. Docs (and agents) still cite `juce_audio_processors/processors/juce_AudioProcessor.h` (`ambisonics-encoding-deep-dive.md:1353`, `juce8-multichannel-spatial-audio.md:444/606`).
- `~/JUCE` is **patched in place**: `JUCE-NE-PATCH` markers sit in `juce_audio_plugin_client_VST3.cpp` and `juce_VST3ClientExtensions.h`. Line numbers and behaviour in those two files are therefore not stock 8.0.15.
- A compile proves syntax, not real-time safety.

**How to avoid:**
1. **Prefer pointing to shipped code over writing new code.** Where a shipped implementation exists, replace the snippet with a short excerpt plus a `path` and grep token. Examples: `plugins/O-simpleWavetable/Source/WtSynthesiser.h`, the O-Contrabass 1.12.3 oversampler chunk loop, and the memory file named in the audit. Only write new code where nothing shipped covers the case.
2. **Compile every snippet that remains code.** Use the scratch-TU recipe (`reference_scratch_processor_harness_recipe` in memory), out of tree in the scratchpad, against `~/JUCE` 8.0.15. Record per snippet: `compiled: yes (8.0.15 + NE patch) / no (illustrative)`. Mark illustrative snippets inline as illustrative.
3. **Build every correction from the memory file's stated fix**, not from the audit row's one-line description. The audit names the defect, while the memory file holds the measured fix.
4. **Don't write "RT-safe" unless allocation was measured.** If no alloc gate was run, cite the memory evidence instead (`critical_iir_filter_default_ctor_is_first_order`, `critical_juce_synthesiser_voice_steal_allocates`).
5. **Cite JUCE source by symbol, not line.** For example `juce_WebBrowserComponent.cpp` `emitEventIfBrowserIsVisible`, not `:607`. Say "stock" or "NE-patched" when the file is one of the two patched ones.

**Warning signs:**
- A diff that changes code but adds no "compiled" note.
- New code inside a doc where a shipped file already implements the same thing.
- Any `juce_audio_processors/processors/` path.
- The audit's own "unverified" claim (`webgl-spectrogram-patterns:467`, thread safety of `emitEventIfBrowserIsVisible`) getting rewritten into a confident statement in either direction.

**Phase to address:** Correctness fixes (Category 1). The verification-record convention should be defined in the tooling phase so every later phase uses it.

---

### Pitfall 2: A "fix" that contradicts memory or shipped code, or blindly trusts memory that is itself stale

**What goes wrong:**
A doc gets corrected toward one source of truth while three others disagree:
- `troubleshooting/patterns/juce8-critical-patterns.md` (1159 lines)
- the spike skill (`.claude/skills/spike-findings-VST-development/`, which says 8.0.4 in three places, and `:237` still recommends a cross-block noteId map that was never built)
- `.claude/agent-memory/*.md`
- `modules/registry.yaml:387` (8.0.9 patch)

Memory isn't infallible either. `critical_anira_dylib_distribution` says 2.0.3 when the pin is 2.1.0. `pattern_bulk_edit_crlf_universal_newline` says "exactly one CRLF file", but `git ls-files --eol` now shows **110** `w/crlf` files.

**Why it happens:**
PROJECT.md says "memory is authoritative", and that gets read as "memory always wins". Memory holds trap knowledge, but versions, counts and as-built facts live in code.

**How to avoid:**
- **Precedence:**
  1. Shipped code and pin files at HEAD (`.github/juce-version.txt`, CMake `GIT_TAG`, `vendored/JUCE-overrides/MANIFEST.txt`).
  2. Memory, for trap behaviour and measured fixes.
  3. Research.
- When memory and code disagree, record it, fix the memory file in the same plan (as with ANIRA), and cite the code.
- Before editing any doc fact, grep the other four knowledge stores for the same token. Fix them together or list them as follow-ups in the plan. The out-of-scope paths (`modules/registry.yaml`, the spike skill) need an explicit scope decision. Don't fix them silently.
- Research docs should **cite** memory files by name rather than copy their bodies. One source, one place to fix.

**Warning signs:**
- A plan that edits `research/X.md` for a fact with no "other stores checked" line.
- A memory file and a research doc both carrying a version literal.
- `git log` showing a memory file older than the code fact it describes.

**Phase to address:** Fact alignment (Category 2). The cross-store grep belongs in the plan template from the tooling phase onward.

---

### Pitfall 3: A version sweep that rewrites history

**What goes wrong:**
A find-and-replace of `8.0.4 → 8.0.15` (or a batch `juce_version: 8.0.15`) turns true historical statements into false present-tense claims. For example, "spike validated on JUCE 8.0.4", "the 8.0.4 wrapper drops NE events" and the 8.0.4 patch filename were all accurate at the time. After the sweep they claim 8.0.15 validation that never happened.

**Why it happens:**
- `juce_version` frontmatter means "content verified against", but it reads like "current version".
- The user's stale-doc policy (banner plus as-built note, keep history) is easy to forget halfway through a sweep.

**How to avoid:**
- Never bulk-replace version literals.
- Classify each hit: **historical** (keep, add "(at the time)" only if ambiguous), **current claim** (fix to the pin and cite the pin file), or **instruction** (point to `.github/juce-version.txt` instead of hard-coding a version).
- Bump `juce_version` only on a doc whose code was actually checked against 8.0.15 (see Pitfall 1). Every other doc keeps its old value. That is the honest drift signal.
- Retire or fix `verify-freshness.py --all` (Z5) before anyone can run it. At minimum, make it read the pin file and refuse `--all` without `--i-verified`.

**Warning signs:**
- A diff where `juce_version:` changes on more docs than had code verified.
- `last_verified` equal to today on a doc the plan never claimed to verify.
- The string "8.0.15" appearing inside a sentence that describes a spike dated April 2026.

**Phase to address:** Fix Z5 in tooling repair. Enforce in Fact alignment.

---

### Pitfall 4: Agents inventing citations, versions and numbers in the ~30 gap docs

**What goes wrong:**
New docs come out sounding authoritative but carry invented specifics:
- **Version numbers:** CLAP SDK version, JUCE 9 feature list, pluginval release.
- **Measurements:** a "measured" Logic surround permutation that isn't in memory.
- **Paper citations:** DAFx paper numbers, author names.
- **Repo paths:** files that don't exist.

The JUCE 9 / CLAP and accessibility docs are the riskiest because the repo holds nothing on them. The CLAUDE.md and PROJECT.md rule "market docs: no fresh web research" does not cover them.

**Why it happens:**
- Gap docs are written by agents asked to fill a slot.
- Nothing checks that a cited path, memory file or version exists.

**How to avoid:**
- **Every concrete claim gets an anchor.** Allowed anchors:
  - a repo path that `git ls-files` resolves, plus a grep token
  - a memory file name that exists in `~/.claude/projects/-Users-taylorbrook-Dev-VST-development/memory/`
  - a pin file
  - a URL fetched in this session, with the fetch date
  - an explicit `[UNVERIFIED]` tag
- Add a **citation-resolution check** to the lint phase: cited repo paths exist, cited memory names exist, and version literals next to a known dependency name (JUCE, ANIRA, ORT, umappp, nanoflann, pluginval, note-expression) match the pin.
- For JUCE 9 / CLAP, allow web research. The output is an **evaluation**: questions, known facts with sources, and unknowns. It is not a migration guide.
- Count consumers and plugins from code, not from the registry. For example, note-expression has 13 consumers (`grep -l note-expression plugins/*/CMakeLists.txt`). Registry `used_by` is known to drift (`project_eb_garamond_registry_used_by_drift`).

**Warning signs:**
- A gap doc with no fetch log and no repo paths.
- Round numbers ("~40 plugins").
- A version that appears nowhere in the tree.
- Memory names in the doc that `ls` can't find.

**Phase to address:** Gap docs. The resolver itself is built in the Drift-guard phase, so order that phase first, or at least build the resolver before the gap-doc wave.

---

### Pitfall 5: Drift-guard lints that pass because they can't fail

**What goes wrong:**
The deprecated-pattern, staleness and coverage lints all report 0 on day one and get committed as "guard in place".

**Why it happens:** four memory-documented traps apply directly.
- **New lint zero** (`pattern_new_lint_zero_must_agree_with_independent_scan`): a regex that can't match reads the same as a clean corpus. Multi-line snippets (`getLatencySamples()` on one line, `const override` on the next), backtick-wrapped code and HTML entities all defeat naive patterns.
- **Gate inherits the review's scope** (`pattern_gate_inherits_the_review_findings_scope`): the audit line-read only the Category 1 docs. It explicitly marks ~30 docs "skimmed, not line-read". A lint seeded from the audit's list of instances, rather than the defect class, will pass over survivors in unread docs, in `troubleshooting/`, and in the spike skill.
- **Vacuous stimulus** (`pattern_gate_stimulus_below_threshold_is_vacuous`):
  - A staleness lint keyed on `last_verified` is blind if docs were batch-stamped (Z5).
  - A 90-day threshold can't fire within a milestone if everything gets stamped this week.
- **Self-match:** `coverage-audit.md` names every plugin, and it is itself a research doc. A "plugin X is mentioned in some research doc" coverage scan counts it as coverage for all 49. Banners and the new RT-safety traps reference quote the deprecated patterns as "don't do this", so the lint either flags legitimate warnings or gets a file-level allowlist that also hides real hits.

**How to avoid:**
- **Run every lint first on the unfixed tree**, the milestone-start SHA `8f348be1`. It must report **at least** the audit's counts. For example, the override pattern must hit delay-effects `:1327`, fft-artifact `:599/:605`, fft-processing `:303/:615` and spectral-sequencer `:374/:544`. Commit that count as a known-positive fixture.
- **Compare against an independent `grep -c`** over the same files before trusting any zero.
- **Negative-control each pattern separately and all together.** Then re-introduce one instance in a scratch copy and confirm it fails.
- **Allowlisting is per line**, with a reason (`<!-- lint-allow: getlatency-override: quoted anti-pattern -->`), never per file.
- **Exclude the coverage doc and the lint's own fixtures** from coverage counting. Define coverage as "a doc whose frontmatter `plugins:` or `keywords` names the plugin or its technique", not "the name appears in some text".
- **Scope source greps correctly** (`pattern_source_grep_gate_hits_configure_copied_module_js`). Exclude the `research/wavetable-synthesis-3d-geometry-prototypes/` binaries and `.cpp` files. macOS has no `timeout`.

**Warning signs:**
- A lint's first run printing 0.
- A lint with no fixture.
- An allowlist entry without a line anchor.
- A coverage report of 49/49 on the first run.

**Phase to address:** Drift-guard lint. The fixture SHA should be pinned in the tooling phase, before Category 1 fixes remove the positives.

---

### Pitfall 6: A frontmatter change breaks the index, the validator or discovery

**What goes wrong:** several distinct ways.
- **A new `domain` value freezes the index.** Gap-group-D docs want domains like `licensing`, `ci`, `testing`, `i18n`, `accessibility` or `host-quirks`, and the schema enum doesn't have them. As in Z1, one doc freezes the whole index silently.
- **A banner placed above the `---` line drops the doc.** Both parsers require `^---\n` at byte 0, so the doc vanishes from the index. A BOM or CRLF frontmatter does the same.
- **Minimal frontmatter crashes discovery or ranks too low.**
  - A doc with only the 5 required fields crashes discovery (Z2).
  - Even after Z2 is fixed, such a doc can't reach the "primary" tier: stage (0.4) and role (0.35) make up 75% of the score.
  - So gap docs written to the minimum standard never get injected.
- **YAML traps:**
  - `juce_version: 8.1` parses as a float.
  - Unquoted titles containing `: ` break the YAML.
  - `zh-Hans`-style mixed-case keywords fail.
  - Summaries over 500 characters fail.

**Why it happens:**
- Three files independently encode the contract: the validator, `resource-index.schema.json` and `generate-resource-index.py`. A fourth, `discover-resources.py`, has its own assumptions.
- Every failure path is silent (Z1–Z3).

**How to avoid:**
- In tooling repair, make the validator **load its enums and limits from `resource-index.schema.json`** (one contract), and exit 2.
- Make the generator **skip-and-report** a bad doc instead of aborting the whole manifest.
- Make discovery use `.get("stages", [])`.
- Decide in **one** change whether the domain enum gets infra values or group D maps onto `tooling` / `architecture` / `cross-platform`. Don't let individual doc authors decide.
- Require `stages` and `agents` on all new and edited docs. They are optional in the schema but decide whether a doc ever gets injected.
- Add one corpus-check command and run it at the end of every plan, with output visible:
  1. validator over all `research/**/*.md`
  2. generator with stderr shown
  3. `discover-resources.py --stage 2 --role dsp --keywords fft` exits 0 and returns at least 1 result
  4. indexed count equals the expected count

**Warning signs:**
- `.claude/resource-index.json` `generated` timestamp not moving after research edits.
- `frontmatter-issues.txt` dated before the plan.
- An indexed count lower than `git ls-files research | grep -c '\.md$'` minus READMEs.
- Discovery printing a Python traceback, or inject-context printing "Context injection failed".

**Phase to address:** Tooling repair, as the first phase. Then the corpus-check runs in every phase.

---

### Pitfall 7: Hook-driven regeneration churn during bulk edits

**What goes wrong:**
Once Z1 is fixed, every `Edit` to any `*/research/*.md` re-runs the full generator (10 s timeout). The generator rewrites `.claude/resource-index.json` with a new `generated` timestamp and rewrites `.claude/frontmatter-issues.txt` with today's date, whether or not the content changed.

- Across ~116 doc edits plus ~30 new docs, both files stay permanently dirty.
- Other sessions see them in `git status`, and a broad `.claude/` pathspec sweeps them in.
- A half-edited doc (frontmatter written, body pending) gets indexed mid-edit.
- Scripted sweeps do the opposite: they never trigger regen (Z7), so the index looks fresh but isn't.

**Why it happens:**
The hook was designed for occasional single-doc writes, not milestone-scale sweeps.

**How to avoid:**
- Make `generated` change only when the `documents` array changes. Compare against the existing file before writing. Do the same for `frontmatter-issues.txt`.
- Commit the index **once per plan**, after the corpus-check, never per edit.
- For scripted sweeps, run the validator and generator explicitly at the end, as part of the script.
- Narrow the Z6 path match to `research/` at the repo root, so planning-file writes stop triggering regen.

**Warning signs:**
- `git diff .claude/resource-index.json` showing only the timestamp line.
- An index diff appearing in another session's commit.

**Phase to address:** Tooling repair.

---

### Pitfall 8: Concurrent sessions in one checkout sweep foreign work into corpus commits, or drop new files

**What goes wrong:**
- **`.claude/` is too broad a pathspec.** PROJECT.md says to path-scope to `research/` and `.claude/`. At milestone start, `.claude/agent-memory/dsp-agent.md` and `gui-agent.md` are already dirty from **other sessions**, and so is `modules/registry.yaml`. `git commit -- .claude/` takes them along.
- **`git commit -- research/` silently omits new untracked files** (`pattern_git_commit_pathspec_takes_only_tracked_files`). For a milestone adding ~30 docs, that means half-commits that look right in `git log`.
- **zsh doesn't word-split `$PATHS`** (`pattern_zsh_no_word_splitting_breaks_pathspec_lists`).
- **A plugin session can edit the same research doc.** The O-ParametricEQ dynamic-eq session is active, and the audit puts `parametric-eq-filter-design.md` in Category 1.

**How to avoid:**
- Name **files**, not directories. `git add` new files explicitly. Prefer the temp-index commit recipe (`pattern_shared_checkout_index_race_between_sessions`).
- Immediately before each commit, run `git branch --show-current`, `git status --short`, `git diff --cached --name-status HEAD`, and check the entry count against the plan's file list. After committing, check `git show --stat` lists every new doc.
- Before editing a doc, run `git log --oneline 8f348be1..HEAD -- <doc>` and `git status --short -- <doc>`. If another session touched it, re-read it and coordinate before editing.
- Never commit `.claude/agent-memory/*` or `modules/registry.yaml` from this milestone unless the plan names them.

**Warning signs:**
- A diffstat that includes paths outside the plan.
- The plan's file count not matching the commit's.
- New docs present on disk but missing from `git ls-files`.

**Phase to address:** Every phase. Put it in the plan template during tooling repair.

---

### Pitfall 9: Line-number citations drift, including the audit's own

**What goes wrong:**
- **The audit's own line refs drift.** The audit locates every defect by line (`:1327`, `:692–704`). The first banner inserted at the top of a doc shifts every later audit reference in that doc. The second fix in the same doc then edits the wrong lines, or an executor "verifies" a line that now holds something else.
- **Corpus citations drift too.** The corpus carries 262 `file.ext:NNN` citations into plugin and JUCE code, and they rot with every plugin release (`pattern_deferred_item_line_number_drifts_record_a_token`).

**How to avoid:**
- Re-locate every audit item by **grep token** (`getLatencySamples() const override`, `Coefficients::make`) with a hit-count gate. Never edit by line.
- Within a doc, apply body fixes **bottom-up**, or insert the banner last.
- New citations use `path` plus symbol or token. A line number is allowed only next to a token.
- Don't mass-rewrite existing line cites. The lint phase can flag `path:line` cites whose path no longer exists. That check is cheap and catches the worst rot.

**Warning signs:**
- A plan task phrased "edit line N".
- A verification that quotes a line number without its content.

**Phase to address:** Correctness fixes and Fact alignment for the token discipline. Drift-guard lint for the dead-path check.

---

### Pitfall 10: Promoting plugin-local research and losing provenance, or committing files you don't own

**What goes wrong:**
- **Copies drift.** A plugin-local RESEARCH.md copied into `research/` drifts from its source, and there are 132 tracked plugin-local `RESEARCH.md` files. STATUS, plans and agents still point at the plugin-local path.
- **Moving breaks references.** Moving the file instead of copying breaks those references.
- **Untracked candidates belong to other sessions.** `plugins/O-ParametricEQ/.planning/improvements/dynamic-eq/RESEARCH.md` and `plugins/O-GrainScatter/.planning/improvements/adaptive-grain-length/nielsen-dafx26.txt` are both untracked, owned by in-flight sessions. Committing them from v1.6 takes their work.
- **Full-text papers carry licence duties.** `nielsen-dafx26.txt` is a full-text third-party paper. It is CC BY 4.0, which permits redistribution with attribution, but the repo is public. The next paper may not be open-licensed.

**How to avoid:**
- Promote by **synthesis**: a cross-plugin doc that summarises the technique and links back.
- Leave the plugin-local file in place.
- Add frontmatter `promoted_from: [<path>@<sha>]`. The generator ignores unknown fields, so this is safe.
- Promote only from **committed** sources, pinned to a SHA. Skip anything in `git status` as untracked or modified by another session.
- Cite papers by reference and DOI or URL. Don't commit full texts. If one is committed, keep its licence line and record the licence in frontmatter.

**Warning signs:**
- A promoted doc with no back-link.
- A `git mv` out of `plugins/*/.planning/`.
- An untracked plugin path in a v1.6 commit.

**Phase to address:** Gap docs, group C.

---

### Pitfall 11: Gap docs that turn into tutorials

**What goes wrong:**
About 30 docs written as general explainers (what is a compressor, how PolyBLEP works) duplicate textbook material. They rank on generic keywords, push useful docs out of the 4,000-token injection budget, and take the milestone 5× longer. Meanwhile the repo-specific knowledge (traps, as-built decisions, which plugin does what) stays buried in memory.

**How to avoid:**
- Fixed gap-doc template:
  1. *Scope and audience*: which agent, which stage.
  2. *In this repo*: plugins, modules, files and versions as built.
  3. *Traps*: links to memory files.
  4. *Decisions and alternatives*: why the suite does X.
  5. *Open questions*.
  6. *Sources*.
- Length budget about 150–400 lines.
- Theory goes in only where a trap depends on it.
- Group D docs (licensing, CI/signing, test methodology) are **indexes into memory and scripts**, not re-explanations.
- JUCE 9 / CLAP and accessibility are **evaluations** with explicit unknowns.

**Warning signs:**
- A gap doc with no repo paths in the first screen.
- More than 600 lines.
- Generic keywords only (`dsp`, `audio`, `plugin`).

**Phase to address:** Gap docs. Lock the template in that phase's discuss step.

---

### Pitfall 12: Treating the audit as ground truth

**What goes wrong:**
The plan executes the audit's rows as instructions. But the audit was one read-only pass. It is explicitly unverified in places (`emitEventIfBrowserIsVisible`), skimmed for about 30 docs, and already being overtaken by the code. Spot checks on 2026-11-17 confirmed several rows (`getLatencySamples` is non-virtual `const noexcept` in 8.0.15; the delay guide `:1327`; umappp `v3.3.2`; 13 note-expression consumers; pluginval `v1.0.3` on the Windows download lines). But "pluginval 1.0.3" is only confirmed for `pluginval_Windows.zip`. The audit gives O-Prism as 1.30.5; the registry says 1.30.4.

**How to avoid:**
- Each plan task re-verifies its audit row against the tree before editing (`pattern_review_recomputes_instead_of_measuring`). Record "confirmed / refuted / changed" in the plan summary.
- Treat refuted rows as findings, not skips.

**Warning signs:**
- A plan that copies audit text into the doc verbatim.
- Zero refuted rows across the whole milestone. That is statistically unlikely for 116 docs.

**Phase to address:** Correctness fixes and Fact alignment. Add a per-row verification column.

---

### Pitfall 13: Writing volatile facts into prose

**What goes wrong:**
"49 plugins", "13 consumers", "O-Prism 1.30.5", "5789 rows" and "FreqPulse 1.20.2" go stale within weeks. Several will be stale before this milestone ends: O-ParametricEQ is at beta 0.11.0 with dynamic EQ in flight, and O-GranulatorInstrument is in Stage 3. This is exactly how the corpus got about 60% stale.

**How to avoid:**
- State volatile facts **as of a date or SHA**, with a pointer to the source of truth (PLUGINS.md row, `.github/juce-version.txt`, CMake `GIT_TAG`, a CMake grep).
- Where it would reach a conclusion, prefer "see X" over restating X.
- Make the coverage audit a **generated** artefact (script output), not hand prose. Keep hand commentary in a separate section the script doesn't overwrite.

**Warning signs:**
- Bare version or count literals with no "as of".
- The coverage-audit script rewriting the whole file, including hand notes.

**Phase to address:** Fact alignment, and Index hygiene for the coverage script.

---

### Pitfall 14: Banners and as-built notes that don't say what is wrong

**What goes wrong:**
- **Vague banners.** A banner like "this doc is outdated" sits on top of a body that still presents wrong code as the recommendation. The agent reading a 4K-token injected excerpt never sees the banner, or sees it with no way to tell which sections still hold. Banner wording varies from doc to doc, so the lint can't detect banner presence.
- **Banner above the frontmatter.** A banner placed before the frontmatter drops the doc from the index (Pitfall 6).

**How to avoid:**
- One machine-readable status in frontmatter: `status: current | superseded | as-built-noted | plan-not-built`. Discovery should down-rank or exclude `superseded`.
- One fixed banner block **after** the closing `---`, naming the sections that are wrong and pointing to the replacement.
- The as-built section lists the shipped version, the path and what changed from the plan.
- Add an inline `> ⚠ Superseded:` marker directly above any code block that is kept for history but no longer the right pattern.

**Warning signs:**
- A banner without section anchors.
- A `superseded` doc still scoring primary in discovery.
- Wrong code with no adjacent marker.

**Phase to address:** Banners and as-built (Category 3). The status field is defined in tooling repair.

---

### Pitfall 15: Bulk-edit scripts rewriting more than they meant to

**What goes wrong:**
A Python sweep (frontmatter stamping, banner insertion) rewrites files whole.

- **YAML round-trip.** `yaml.safe_load` / `safe_dump` reorders keys, re-quotes `"8.0.4"`, folds long summaries, turns dates into other formats and drops comments. You get a 116-file diff where the real change is invisible.
- **Line endings.** Universal-newline I/O converts CRLF (`pattern_bulk_edit_crlf_universal_newline`). `research/` has **0** CRLF files today, but `.claude/` tooling sweeps or a widened scope (110 CRLF files repo-wide) do not.
- **Trailing whitespace.** Stripping it destroys Markdown hard breaks in 4 research docs.

**How to avoid:**
- Edit frontmatter with **line-level insert or replace**, as `verify-freshness.py` already does with its regex approach. Never dump YAML.
- Open files with `newline=""`.
- For additive sweeps, assert zero deletions: `git diff --numstat -- research | awk '$2>0'` must be empty.
- After any sweep, run the corpus-check, because sweeps bypass hooks (Z7).

**Warning signs:**
- Deletion counts on an "add a field" sweep.
- A diff touching `keywords:` ordering.
- Any file showing `-N/+N` with N equal to its line count.

**Phase to address:** Index hygiene (the frontmatter on 13 docs) and Drift-guard (the `last_verified` / `juce_version` rollout).

---

### Pitfall 16: Repairing discovery starts injecting known-wrong docs into live plugin sessions

**What goes wrong:**
Fixing Z2 turns injection back on across all plugin workflows at once, including O-ParametricEQ's in-flight dynamic EQ. If it lands before the Category 1 fixes, dsp-agent prompts start receiving `getLatencySamples() override`, allocating `Coefficients::make*` and stock-Synthesiser advice that nobody has been fed since the crash began.

**How to avoid:**
Land the Z2 fix **together with** a `status`-based exclusion: docs flagged in the audit as Category 1 get `status: needs-fix` and are excluded until corrected. The alternative is to sequence the Z2 fix after Category 1. The exclusion is preferred, because it lets the discovery smoke test run from the tooling phase onward.

**Warning signs:**
- A discovery result list containing a Category 1 doc before its fix commit.

**Phase to address:** Tooling repair, with the exclusion mechanism. Correctness fixes clear the flags.

---

## Technical Debt Patterns

| Shortcut | Immediate Benefit | Long-term Cost | When Acceptable |
|---|---|---|---|
| `verify-freshness.py --all` to stamp `last_verified` / `juce_version` | One command fills the drift-guard fields | The staleness lint can never fire; the fields assert verification that never happened | Never. Stamp per doc, only for docs actually checked |
| Extending the enum in the schema only, or the validator only | Unblocks one doc | The two contracts drift further (Z4); the next doc fails in the other one | Never. One contract, validator reads the schema |
| Banner without per-section markers | Fast Category 3 sweep | Agents reading injected excerpts still take wrong code as current | Only on market docs that contain no code |
| Copying a memory file's body into a research doc | The doc is self-contained | Two sources diverge; memory is private while research is public (PII risk) | Never. Cite by name, summarise the trap in at most 2 lines |
| Hand-maintained coverage-audit counts | No script to write | Stale in weeks, as happened at 23/49 | Only for the free-text commentary section |
| Lint file-level allowlist | Quiet first run | Hides real regressions in that file forever | Never. Per line, with reason |
| Leaving existing `file:line` cites | No churn | Gradual rot | Acceptable, if the dead-path check runs and new cites use tokens |

## Integration Gotchas

| Integration | Common Mistake | Correct Approach |
|---|---|---|
| `validate-research-frontmatter.py` (PostToolUse) | Assuming its errors reach Claude | It exits 1, which is invisible to the model. Change to exit 2, or run it explicitly and read the output |
| `regenerate-manifest.py` → `generate-resource-index.py` | Assuming a research edit refreshed the index | Its stderr is discarded, and one schema failure aborts the whole manifest. Run the generator by hand and check the `generated` timestamp and count |
| `resource-index.schema.json` | Adding frontmatter fields and expecting them in the index | The generator copies only a fixed field list. A new field needs generator + schema (`additionalProperties: false`) + discovery changes together |
| `discover-resources.py` / `inject-context.py` | Treating "no injected context" as "no relevant docs" | It is a crash (Z2) swallowed as rc 0. Smoke-test discovery in the corpus-check |
| `~/JUCE` | Treating it as stock 8.0.15 | NE patch is applied in place in 2 files. `juce_AudioProcessor.h` now lives under `juce_audio_processors_headless` |
| Memory dir (`~/.claude/projects/.../memory/`) | Treating every memory file as current | Memory has known-stale facts (ANIRA 2.0.3, "one CRLF file"). Fix memory when code disproves it |
| `modules/registry.yaml` | Using `used_by` for consumer counts; editing it from v1.6 | Count from `plugins/*/CMakeLists.txt`. The registry is outside v1.6's paths and currently dirty from another session |
| Hooks vs scripts | Running a Python sweep and trusting hook validation | Hooks fire on Write/Edit only. Scripts must call the validator and generator themselves |
| `git commit -- <dir>` | Expecting new docs to be included | Untracked files are skipped. `git add` them explicitly and confirm with `git show --stat` |

## Performance Traps

| Trap | Symptoms | Prevention | When It Breaks |
|---|---|---|---|
| Full regen on every research `Edit` | Edits feel slow; hook timeout (10 s) kills regen | Content-hash short-circuit in the generator; Z6 path narrowing | Around 150 docs plus jsonschema validation on a loaded machine. Most likely in the gap-doc wave |
| 4,000-token injection budget against roughly 30 more docs | Tutorial-length gap docs push useful trap docs out of the budget | Pitfall 11 length budget; `summary` field required and at most 500 characters; accurate `stages`/`agents` | As soon as Z2 is fixed and gap docs land |
| Lint scanning `research/` recursively, including prototype binaries | Slow runs, false positives in `.cpp` and `.txt` | Restrict to `research/**/*.md`; exclude `*-prototypes/` | Immediately |

## Security Mistakes

| Mistake | Risk | Prevention |
|---|---|---|
| Copying memory content into `research/`. Memory is private; the repo is public on GitHub since 2026-08-03 | Leaks the Apple team ID, Apple ID email patterns and signing-ladder details (`pattern_apple_signing_secrets_new_repo_ladder` contains a team ID) into a public CI/signing doc | The CI/signing gap doc names secrets by **variable name only** (`APPLE_IDENTITY_NAME`) and never by value; review for emails or IDs before commit |
| Absolute `/Users/taylorbrook/...` paths (already in 9 research docs) | Leaks local layout; breaks on Windows and other machines | Use `~/JUCE` or `$JUCE_DIR` in new text; fix touched docs opportunistically |
| Committing third-party full texts (papers, datasheets) | Copyright exposure in a public AGPL repo | Cite plus a short summary; keep the licence line if a CC-licensed text is committed |
| Licensing doc stating legal conclusions (AGPL compatibility of Essentia, SAF `saf_sofa_reader` ISC vs GPLv2) as fact | A wrong legal claim in a public repo that shapes dependency choices | Quote the licence file or SPDX ID with its source path or URL. Mark compatibility judgments as the project's position, not legal advice. Resolve the SAF disagreement by reading the SAF source licence header |

## UX Pitfalls

Here the "users" are the agents consuming the corpus, and Taylor reviewing diffs.

| Pitfall | User Impact | Better Approach |
|---|---|---|
| Renaming or moving docs during the refresh | Breaks references in `.claude/agents` and skills (91 `research/*.md` references) and in plans | Keep filenames. If a rename is unavoidable, grep `.claude/`, `plugins/*/.planning/` and `troubleshooting/` for the old name in the same commit |
| Huge mixed diffs (fix + banner + frontmatter + reflow in one commit) | Taylor can't review; regressions hide | One concern per commit per doc group: frontmatter, code fix, as-built note |
| Banners as walls of text | Agents' excerpts are just the banner | 3–6 line banner; details in an as-built section at the end |
| Inconsistent status vocabulary | Discovery and lint can't key on it | Fixed enum in schema (Pitfall 14) |

## "Looks Done But Isn't" Checklist

- [ ] **Index regen:** `generated` timestamp moved and indexed count equals the expected count (`git ls-files research | grep '\.md$' | grep -v README` → all indexed). Not just "the hook ran".
- [ ] **Discovery:** `discover-resources.py --stage 2 --role dsp --keywords fft` exits 0 with at least 1 primary result, and no Category 1 doc appears before its fix.
- [ ] **Validator:** fails visibly (exit 2) on a fixture with a bad domain, a 501-character summary and a mixed-case keyword.
- [ ] **Code fixes:** each corrected snippet records compiled yes/no and stock vs NE-patched JUCE, or points to shipped code by path and token.
- [ ] **Version alignment:** `juce_version: 8.0.15` only on docs with a verification record. Historical 8.0.4 statements intact.
- [ ] **Lints:** each one fails on `8f348be1` with counts of at least the audit's, agrees with an independent `grep -c`, has per-pattern negative controls, and has no file-level allowlists.
- [ ] **Coverage audit:** excludes itself; 49/49 is backed by per-plugin doc lists, not name mentions.
- [ ] **Gap docs:** every cited repo path resolves, every memory name exists, every dependency version matches its pin, and every external fact has a URL and fetch date or `[UNVERIFIED]`.
- [ ] **Promoted docs:** `promoted_from: path@sha`; plugin-local originals untouched; nothing untracked or foreign committed.
- [ ] **Memory:** `critical_anira_dylib_distribution` updated to 2.1.0; `pattern_bulk_edit_crlf_universal_newline` "exactly one CRLF file" corrected.
- [ ] **Commits:** each one lists exactly the plan's files; new docs appear in `git show --stat`; no `.claude/agent-memory/*` or `modules/registry.yaml` unless the plan names them.
- [ ] **Bulk sweeps:** zero-deletion numstat for additive sweeps; corpus-check run afterwards.

## Recovery Strategies

| Pitfall | Recovery Cost | Recovery Steps |
|---|---|---|
| Batch-stamped `last_verified` / `juce_version` | MEDIUM | `git restore --source=8f348be1 -- <docs>` for frontmatter only (re-apply body fixes), or revert the stamp commit. Re-stamp per verified doc |
| Index frozen by a bad doc | LOW | Run the generator by hand, read the stderr, fix the doc. With skip-and-report in place this is self-healing |
| Foreign files swept into a commit | LOW if unpushed | Rebuild the commit in a temp index with only the plan's files, then `--amend`. Write the foreign session's content back to the worktree. If pushed, follow-up commit plus a note to the other session |
| New docs left out of a pathspec commit | LOW | `git add` the files, then a follow-up commit. Audit with `git ls-files --others --exclude-standard research` |
| A "fixed" snippet that is still wrong | MEDIUM | Compile it in the scratch harness; replace it with a pointer to shipped code; add the case as a lint fixture |
| Vacuous lint committed | MEDIUM | Run it on `8f348be1`; if it reports fewer than the audit's counts, fix the regex and add the known-positive fixture before trusting any later zero |
| Version sweep rewrote history | MEDIUM | `git diff 8f348be1 -- research | grep '^-.*8\.0\.4'` lists every overwritten historical literal; restore those lines |

## Pitfall-to-Phase Mapping

Phase types follow the milestone's target features. Tooling repair must come first.

| Pitfall | Prevention Phase | Verification |
|---|---|---|
| Z1–Z7 pre-existing breakage | **Tooling repair (first)** | Corpus-check green: validator exit 2 on fixtures, generator skip-and-report, discovery smoke query rc 0 with results |
| 6 Frontmatter contract breaks | Tooling repair | Single contract; domain enum decision recorded; `stages`/`agents` required for new docs |
| 7 Regen churn | Tooling repair | Index diff empty after a no-op edit |
| 16 Discovery reactivation | Tooling repair (status exclusion) → Correctness (clear flags) | No Category 1 doc in discovery output before its fix commit |
| 3 Version sweep / Z5 | Tooling repair (disarm `--all`) → Fact alignment | `juce_version` bumps equal to the number of verification records |
| 5 Vacuous lints (fixture pin) | Tooling repair (pin `8f348be1` fixtures) → Drift-guard lint | Each lint fails on the fixture SHA and agrees with `grep -c` |
| 1 Unverified code fixes | Correctness fixes | Per-snippet compiled/illustrative record; shipped-code pointers |
| 9 Line-number drift | Correctness and Fact alignment | Every task locates by token with a hit-count gate |
| 12 Audit as ground truth | Correctness and Fact alignment | Per-row confirmed/refuted/changed column in summaries |
| 2 Contradicting memory or other stores | Fact alignment | "Other stores checked" line per fact; memory fixes in the same plan |
| 13 Volatile facts | Fact alignment; Index hygiene (coverage script) | No bare counts or versions without as-of; coverage regenerated by script |
| 14 Banners | Banners and as-built | `status` field on every doc; banner after frontmatter; per-section markers |
| 15 Bulk-edit rewrites | Index hygiene; Drift-guard rollout | Zero-deletion numstat; no YAML re-dump |
| 4 Fabricated citations | Gap docs (resolver built in Drift-guard; order the resolver before the gap wave) | Resolver green on every gap doc |
| 10 Promotion provenance | Gap docs (group C) | `promoted_from` present; no untracked or foreign paths committed |
| 11 Tutorial over-scope | Gap docs | Template sections present; at most 400 lines; repo paths on the first screen |
| 8 Concurrent-session commits | Every phase | Commit file count equals plan file count; `git show --stat` lists new docs |

## Sources

- Repo tooling, read and executed 2026-11-17: `.claude/settings.json` (hook matchers and timeouts), `.claude/hooks/validators/validate-research-frontmatter.py`, `.claude/hooks/regenerate-manifest.py`, `.claude/scripts/generate-resource-index.py` (run on a scratchpad copy: schema abort at `documents -> 41`), `.claude/resource-index.schema.json`, `.claude/scripts/discover-resources.py` (KeyError `stages`), `.claude/scripts/inject-context.py` ("Context injection failed: 'stages'", rc 0), `.claude/scripts/verify-freshness.py` (`DEFAULT_JUCE_VERSION = "8.0.4"`, `--all`). HIGH.
- `.planning/research/AUDIT-2026-11-17.md`, `.planning/PROJECT.md`, `CLAUDE.md`. Several audit rows spot-checked against the tree; see Pitfall 12. HIGH.
- `~/JUCE` 8.0.15 (`CHANGE_LIST.md`): `JUCE-NE-PATCH` markers in 2 files; `juce_AudioProcessor.h` under `juce_audio_processors_headless`; `getLatencySamples() const noexcept` non-virtual. HIGH.
- Memory files: `pattern_bulk_edit_crlf_universal_newline`, `pattern_gate_stimulus_below_threshold_is_vacuous`, `pattern_gate_inherits_the_review_findings_scope`, `pattern_new_lint_zero_must_agree_with_independent_scan`, `pattern_downstream_guard_masks_defect_gate_the_clamp_target`, `index_git_shared_checkout` (+ `pattern_shared_checkout_index_race_between_sessions`, `pattern_git_commit_pathspec_takes_only_tracked_files`, `pattern_zsh_no_word_splitting_breaks_pathspec_lists`, `pattern_same_plugin_two_sessions_pathspec_commit_sweeps_wip`), `pattern_deferred_item_line_number_drifts_record_a_token`, `pattern_review_recomputes_instead_of_measuring`, `pattern_reference_grep_generator_hit_is_not_a_consumer`, `pattern_promotion_checksum_pins_replaced_file`, `pattern_source_grep_gate_hits_configure_copied_module_js`, `critical_anira_dylib_distribution`, `pattern_apple_signing_secrets_new_repo_ladder`. HIGH (project-measured).
- Claude Code hooks documentation (`https://code.claude.com/docs/en/hooks`, fetched 2026-11-17): PostToolUse exit 2 is the only code whose stderr reaches Claude; exit 1 is a non-blocking user notice. The seam rates it LOW as a single webfetch source, but the repo state agrees: 22 committed docs fail the validator unnoticed.
- `git status` / `git ls-files --eol` at milestone start (`8f348be1`): foreign dirty `.claude/agent-memory/*`, `modules/registry.yaml`; 0 CRLF in `research/`, 110 repo-wide; 132 tracked plugin-local `RESEARCH.md`. HIGH.

---
*Pitfalls research for: v1.6 Research Corpus Refresh (research-corpus maintenance in a hook-indexed, multi-session JUCE plugin repo)*
*Researched: 2026-11-17*
