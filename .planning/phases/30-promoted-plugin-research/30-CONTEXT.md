# Phase 30: Promoted Plugin Research - Context

**Gathered:** 2026-11-19
**Status:** Ready for planning

<domain>
## Phase Boundary

Seven new docs under `research/`, each a plugin-agnostic distillation of a technique that already shipped in the suite:

| Req | Topic | File (locked, D-08) |
|---|---|---|
| PROM-01 | Adaptive grain length via extrema sampling | `research/adaptive-grain-length-extrema-sampling.md` |
| PROM-02 | Band-limited mipmap + polyphase reader | `research/band-limited-grain-reader-mipmap-polyphase.md` |
| PROM-03 | Spectral diffusion freeze | `research/spectral-diffusion-freeze.md` |
| PROM-04 | Audio-rate pulsar grains | `research/audio-rate-pulsar-grains.md` |
| PROM-05 | Generative spatial trajectories | `research/generative-spatial-trajectories.md` |
| PROM-06 | `grain-engine` module as built | `research/grain-engine-module-as-built.md` |
| PROM-07 | Live-input and sample-based polyphonic granular design | `research/polyphonic-granular-instrument-design.md` |

Each doc carries `plugins:`, `status` and `promoted_from: <path>@<sha>`, reports as-built numbers, runs 150–400 lines (hard ceiling 600) and passes the validator, citation checker and lint with 0 errors.

The phase is create-only. Not in this phase: any edit to an existing research doc (cross-links into them go to a link-request list for Phase 33), any change under `plugins/` or `modules/`, back-links written into plugin-local files, committing or quoting `nielsen-dafx26.txt`, strict lint and required `status` (Phase 33), the coverage-audit generator (Phase 33), DSP gap docs (Phase 31), infrastructure docs (Phase 32), memory corrections (Phase 33).

**How these decisions were made:** the user delegated all four gray areas ("go with your recommendations"). Every D-xx below is Claude's recommendation, accepted wholesale. The user did not pick between options one by one.

</domain>

<decisions>
## Implementation Decisions

### Provenance pin
- **D-01:** One phase pin. Plan 01 records `PIN = git rev-parse --short=12 HEAD` in `30-MANIFEST.md`. Every plugin-local and module source is read at that commit (`git show <PIN>:<path>`), not from the working tree. Reason: other sessions are editing `plugins/` in the same checkout (O-GranulatorInstrument has an untracked `gate-report.json` today), and a single pin makes every doc reproducible.
- **D-02:** `promoted_from` stays a single string, as the schema requires (`^[^@\s]+@[0-9a-f]{7,40}$`). It names the **primary** source at the pin. Primaries:

  | Doc | `promoted_from` path |
  |---|---|
  | PROM-01 | `plugins/O-GrainScatter/.planning/improvements/adaptive-grain-length/RESEARCH.md` |
  | PROM-02 | `plugins/O-GrainScatter/.planning/improvements/band-limited-reader/RESEARCH.md` |
  | PROM-03 | `plugins/O-Freeze/.planning/improvements/spectral-diffusion-freeze/RESEARCH.md` |
  | PROM-04 | `plugins/O-simpleGrain/.planning/improvements/audio-rate-pulsar-grain-mode/RESEARCH.md` |
  | PROM-05 | `plugins/O-Octagon/.planning/improvements/motion-engine/RESEARCH.md` |
  | PROM-06 | `modules/synthesis/grain-engine/README.md` |
  | PROM-07 | `plugins/O-Granulator/.planning/research/ARCHITECTURE.md` (the parent design; O-GranulatorInstrument's architecture references it by section) |

- **D-03:** Every other source goes in a `## Sources` section, the first `##` of the doc: one row per file with Path · Role (research / summary / verification / prototype script / shipped code / module README). All paths are read at the pin, and one line under the table says so. This is how a multi-source doc (PROM-06: README + 5 headers + tests; PROM-07: 58 tracked planning files across two plugins) stays traceable without a schema change.
- **D-04:** No schema change. `promoted_from` is not turned into a list; Phase 33's coverage audit reverse-indexes the single path.
- **D-05:** Only tracked files are sources. Anything `git status` shows as untracked or modified at plan time is skipped (PITFALLS Pitfall 10). The pin makes this automatic for reads; the manifest lists what was skipped.
- **D-06:** Add a machine check: for every research doc with `promoted_from`, `git cat-file -e <sha>:<path>` must succeed. It goes in `.claude/scripts/check-research-corpus.sh` as a new CHECK with a `--self-test` case (Phase 26/27 rule: a new CHECK adds a case). Nothing verifies this today; the generator only passes the field through. Plan 01 lands it, with a temp-dir fixture, before any doc is written.
- **D-07:** No back-links are written into `plugins/` or `modules/`. Forward links only.

### File names and frontmatter
- **D-08:** The seven file names in the table above are fixed here. — **Reversibility:** costly — Phase 29 filed 12 link requests that target these docs and Phase 33 writes those links; research docs are never renamed once linked.
- **D-09:** `status: current` on all seven, with `last_verified` and `juce_version` lines inserted and then stamped by `verify-freshness.py <doc>` only after the doc passed the Phase 29 claim-check (29 D-10: findings dispositioned, JUCE symbols exist in `~/JUCE` 8.0.15, every repo path / version / count checked against its source, every statement about a plugin checked against its CHANGELOG or source). No banner: current docs carry none.
- **D-10:** `created` is the day the doc is written. `plugins:` lists every plugin the As Built table names, `PLUGINS.md` spellings only. `stages: [2]`, `agents: [dsp, research]`. `domain: dsp`, except PROM-05 which is `spatial-audio`. `type`: `algorithm` for PROM-01..05, `reference` for PROM-06, `research-synthesis` for PROM-07.
- **D-11:** `summary` states the technique's core rule and the headline as-built number, because `summary` is always injected. It does not say "promoted from".

### Doc shape
- **D-12:** Section order for PROM-01..05:
  1. Preamble (H1 to the first `##`): one sentence on what the technique is for, then 3–6 one-line rule bullets. `inject-context.py` sends only this preamble and the `summary`, so the rules must stand alone.
  2. `## Sources` (D-03)
  3. `## Problem`
  4. `## Algorithm`
  5. `## Key numbers` (D-17)
  6. `## How it was verified` — the gate design: stimulus, threshold, negative control. Gates are described, not re-run.
  7. `## Pitfalls`
  8. `## As Built` — last section, exact heading (29 D-21).
- **D-13:** Plugin-agnostic body. Sections 3–7 name no plugin, parameter ID, decision ID (`D-xx`, `Q-n`), version transition or `file:line`. Plugin names, versions and paths appear only in frontmatter, `## Sources` and `## As Built`. The technique is described in generic terms ("the freeze snapshot", "the grain scheduler").
- **D-14:** PROM-06 and PROM-07 are about named things, so D-13 is relaxed for them: PROM-06 names the module's classes throughout; PROM-07 refers to "the live-input engine" and "the sample-based instrument" in the body and names the two plugins in Sources and As Built.
- **D-15:** Code. A snippet is either a verbatim excerpt from shipped code at the pin (at most about 15 lines, with repo path + grep token) or pseudocode labelled as such. No newly written JUCE code. RT traps link to the `rt-` hub anchors with one sentence and are not re-explained (29 D-29). Host behaviour links to `host-` anchors.
- **D-16:** Length targets: PROM-01..05 150–300 lines, PROM-06 200–350, PROM-07 250–400. Over 400 means cut scope, not split the doc; 600 is the hard ceiling.

### Numbers and As Built
- **D-17:** `## Key numbers` is a table: Quantity · Value · Conditions (sample rate, block size, window, etc.) · Source · Kind. Kind is `measured as built` (from SUMMARY, VERIFICATION or a gate), `prototype` (from a tracked `research-scripts/` run) or `derived` (follows from the maths). A pre-build RESEARCH target that the build changed never appears as a value.
- **D-18:** Authority order for every number and behavioural claim (29 D-23): shipped source and `CMakeLists.txt` at the pin, the plugin's `CHANGELOG.md`, the improvement's `SUMMARY.md` (Deviations) and `VERIFICATION.md`, `RESEARCH.md`, then memory. Shipped code wins a disagreement.
- **D-19:** Each doc plan produces a **deviation ledger** in its SUMMARY: RESEARCH value or design → as-built value or design → source. `adaptive-grain-length/SUMMARY.md` has no "Deviations" heading, so its ledger is built from the whole SUMMARY, VERIFICATION and the shipped source.
- **D-20:** The plugins moved on after each improvement shipped (O-GrainScatter 3.5.0 → 3.6.0, O-Freeze 2.9.0 → 2.9.2, O-Octagon 1.8.0 → 1.17.1). Each doc plan reads the CHANGELOG entries between the improvement's version and the pin and records any later change to the technique. As Built states the version at the pin, not the version the improvement shipped in.
- **D-21:** Headline numbers are copied into the Key numbers table with their conditions. Full prototype output is not copied: the doc points at the tracked `research-scripts/` path. The paths resolve at the pin and at HEAD, so the citation checker covers them.
- **D-22:** `## As Built` uses the Phase 29 table (Subject · Status · Shipped · Divergence · Where it lives · Open items), first line `Verified <date> at <PIN>.` "Published" requires a `<Plugin>-vX.Y.Z` tag at or above the version; otherwise "installed, not published". Today only O-Octagon 1.17.1 has a matching tag.
- **D-23:** GUI and layout deviations (for example the O-Octagon motion panel moving to tabs) are not technique facts. They get at most one line in As Built.

### Nielsen citation (PROM-01)
- **D-24:** The writing agent does not open `nielsen-dafx26.txt`. It works from the tracked RESEARCH, SUMMARY, VERIFICATION, the prototype and the shipped source, which already restate the method. Maths is written in the doc's own notation, with "eq. N of the paper" as the pointer.
- **D-25:** Citation details come from the DAFx paper archive, fetched at execution time with URL + fetch date: title, author, proceedings, year, pages. Leads from this session (to confirm, not sources): the archive entry at `https://dafx.de/paper-archive/details/TlJDjO6aNmuslUa9Ku9Pmg` titles the paper "Keyframe Audio via Extrema Sampling", author Matthew Nielsen; `research/granular-synthesis-2026-update.md` cites it as "Keyframe Time Stretching via Extrema Sampling".
- **D-26:** DOI. A search on 2026-11-19 found no DOI, and neither the tracked sources nor a grep of the untracked text has one. If the archive page gives a DOI, cite it. If none exists, the doc cites the archive URL + fetch date and says "DOI: none assigned (DAFx archive checked `<date>`)". SC3's "title, authors and DOI" is then met by title, author and stable archive URL, and the verifier reads it that way. No DOI is invented.
- **D-27:** The author's e-mail address never appears. The paper's licence is stated only if the archive page states it.
- **D-28:** Two machine checks in the phase test script:
  - `git log --all -- '*nielsen-dafx26.txt'` is empty.
  - Overlap: when the untracked text is present locally, no run of 8 or more consecutive words (lowercased, punctuation stripped) is shared between it and the PROM-01 doc, the citation line excepted. When the file is absent the check prints "skipped". Its negative control builds a planted fixture in a temp directory at run time from the local file; no paper text is ever written into the repo, and the check prints counts and doc line numbers only.

### Granular family boundaries
- **D-29:** PROM-02 owns the reader technique: the baseline aliasing table, the half-band cascade, group-delay mapping, the per-level read guard, the 16-tap sinc bank trade-off, the freeze snapshot rule and the mip settle span (memory: `pattern_mip_settle_span_is_dependency_not_read_margin`).
- **D-30:** PROM-06 owns the module: `CounterRng`, `GrainScheduler` (fractional onset, block-size invariance, drop-without-shift), `GrainPool` (fade-on-steal, refuse-on-full), `WindowLut`, the migration gates, and the adoption table. For `BandlimitedReader` it gives a short summary and links to PROM-02.
- **D-31:** Adoption table (SC2), re-derived at the pin, one row per consumer: Plugin · version at pin · headers included (from `#include` grep over `Source/`) · what stays plugin-local and why (from the CMake comment and source) · module version linked. Source of truth is each plugin's `CMakeLists.txt` and source, not `modules/registry.yaml` `used_by` (it lags) and not FEATURES.md row C6 ("ReverseDelay only" is out of date). Lead from this session, at `03cf666812e3`: 8 consumers.

  | Plugin | Headers included |
  |---|---|
  | O-Freeze | CounterRng |
  | O-GrainScatter | BandlimitedReader, CounterRng, GrainPool, GrainScheduler |
  | O-Granulator | all five |
  | O-GranulatorInstrument | all five |
  | O-Polystutter | BandlimitedReader (keeps its own `CounterRng`, different hash) |
  | O-ReverseDelay | GrainScheduler, WindowLut |
  | O-simpleGrain | BandlimitedReader, CounterRng |
  | O-TextureForge | BandlimitedReader, CounterRng (keeps its own pool and scheduler) |

- **D-32:** PROM-07 scope is DSP design only. In: both `research/ARCHITECTURE.md` files, every stage 2 RESEARCH and SUMMARY, and the stage 4 SUMMARY where it changed DSP. Out: stage 1, stage 3 GUI files except where they changed the engine-to-UI contract, and the preset-bank and factory-source improvements. Plan 01's manifest marks each of the 58 tracked files in or out.
- **D-33:** PROM-07 structure: what both designs take from `grain-engine` (link to PROM-06, not re-explained), the live-input engine, the sample-based polyphonic instrument, a comparison table of the two, pitfalls, As Built. The tape-feedback level-hold pattern is included by rule + memory slug (memory: `pattern_level_hold_makeup_in_a_tape_feedback_loop`), not copied.
- **D-34:** Both Granulator plugins are untagged and O-GranulatorInstrument is in flight in another session. The doc is still `current`: it describes the design at the pin, As Built says "installed, not published" with the versions at the pin (leads: O-Granulator 1.2.0, O-GranulatorInstrument 1.3.2), and nothing newer than the pin is read.
- **D-35:** PROM-01 and PROM-04 link to PROM-06 for the scheduler and RNG they build on instead of describing them.

### Waves, links and acceptance
- **D-36:** Three waves.
  1. **Plan 01:** pin (D-01), `30-MANIFEST.md` (per doc: file name, primary, full source list with in / out, plugin versions and tags at the pin, skipped untracked files), the `promoted_from` CHECK (D-06), and the phase test script.
  2. **Seven doc plans in parallel**, one new file each. The files are disjoint, so there is no ownership conflict; the planner may cap concurrency at 3 (ROADMAP: "2–3 agents").
  3. **Orchestrator plan:** sibling links, link-request list, index regeneration, full corpus check, phase test script, SC evidence.
- **D-37:** Links from a new doc into the hubs or into any existing research doc are written directly (the link lives in the new file). Links between two Phase 30 docs are **not** written in wave 2, because the target may not exist yet and `repo-path-missing` would fire. Each doc plan lists the sibling links it wants in its SUMMARY and the orchestrator applies them in wave 3.
- **D-38:** `30-LINK-REQUESTS.md` in the phase directory, written by the orchestrator, has two parts: new See-also requests from existing docs into the seven docs, and a resolution table mapping each pending Phase 29 request that targets a Phase 30 doc to its final file name. Phase 29's own link-request files are not edited.
- **D-39:** Doc-plan acceptance is per file: the validator and `research-lint.py <own file>` show 0 unsuppressed errors, an independent `git grep` for each pattern rule's token agrees with the lint (memory: `pattern_new_lint_zero_must_agree_with_independent_scan`), the line count is inside the ceiling, and `git cat-file -e` succeeds for `promoted_from`. Doc plans do not gate on the full corpus check (shared index files); the orchestrator runs it.
- **D-40:** Phase test script `.claude/scripts/tests/test-phase30-promotions.sh`, same shape as the Phase 29 script (read-only on the tree, a negative control per assertion class): seven files exist with `plugins`, `status` and a resolving `promoted_from`; each is 150–600 lines and its last `##` is `## As Built` with a `Verified … at` line; no body section of PROM-01..05 names a plugin (D-13); the Nielsen checks (D-28); no phase commit touches `plugins/` or `modules/`.
- **D-41:** Commits. One commit per doc: `git add research/<file>.md`, then `git commit -- research/<file>.md`, then `git show --stat` shows exactly that file. Subjects carry the `(30-NN)` scope so the test script can find the phase's commits among other sessions' commits on `main` (D-40's last assertion looks only at those). The orchestrator commits the index and issues files once.
- **D-42:** The corpus-check script is shared with Phases 31 and 32 if they run at the same time. Only Plan 01 of this phase edits it, in one commit, after a `git log` check for another session's edits.

### Carried forward (locked earlier, restated for the planner)
- Citation, anchor, suppression and callout forms: 27 D-01..D-09, as documented in `research/README.md`.
- `## As Built` heading, position and table: 29 D-21, D-22. Source authority: 29 D-23.
- JUCE facts from `~/JUCE` 8.0.15 only (28 D-16). No line-number citations (28 D-04). Volatile facts carry an as-of stamp (28 D-05).
- Memory is cited by slug, never by path, never copied. Doc agents do not write memory.
- ROADMAP.md §"Milestone Rules": path-scoped commits naming each file, `git status` re-check before every commit, never stage `.claude/` wholesale, never run `verify-freshness.py --all`, parallel agents never stage the index or issues files.
- Never stage: `nielsen-dafx26.txt`, the O-GranulatorInstrument `gate-report.json`, `modules/registry.yaml`, `.claude/agent-memory/*`, `.claude/compaction-snapshot.md`, `.planning/state.json`.

### Claude's Discretion
- Wording of headings inside the D-12 skeleton, preamble bullets, summaries and `keywords`.
- Which headline numbers make the Key numbers table, and how many rows.
- Whether the `promoted_from` check is a new CHECK 14 or an extension of an existing one.
- Exact word-run threshold handling in the overlap check (D-28), as long as a planted run is caught.
- Concurrency cap for wave 2, and whether PROM-07 gets a second plan if its source reading is too large for one context.
  - **Amended 2026-11-19 (user, during /gsd-plan-phase 30):** PROM-07 may use source-digest plans plus one doc plan (as planned: three digests 30-08..30-10 and writer 30-11), because its tracked sources (~1.2 MB) exceed one plan's context budget. D-36's three logical waves are unchanged; the digests and the cap of 3 concurrent agents are execution batches inside D-36 wave 2.
- Which sibling links each doc asks for.

</decisions>

<canonical_refs>
## Canonical References

**Downstream agents MUST read these before planning or implementing.**

### Scope and rules
- `.planning/ROADMAP.md` §"Phase 30: Promoted Plugin Research" — SC1–SC4, parallelism, commit notes.
- `.planning/ROADMAP.md` §"Milestone Rules" — commit and content discipline for the shared checkout.
- `.planning/ROADMAP.md` §"Phase 33" — what close-out will demand of these docs (strict lint, required `status`, `plugins:` coverage).
- `.planning/REQUIREMENTS.md` — PROM-01..PROM-07; Out of Scope table (no `nielsen-dafx26.txt`, no memory copies).

### Prior phase decisions
- `.planning/phases/29-correction-pass-by-cluster/29-CONTEXT.md` — claim-check (D-10), `## As Built` (D-21..D-23), trap links (D-29, D-30), link requests (D-43).
- `.planning/phases/28-hub-docs/28-CONTEXT.md` — preamble rule bullets (D-01), no line numbers (D-04), as-of stamps (D-05), JUCE source of authority (D-16).
- `.planning/phases/27-corpus-contract-lint-baseline/27-CONTEXT.md` — suppression, anchor, callout and citation forms (D-01..D-09).
- `.planning/phases/29-correction-pass-by-cluster/29-LINK-REQUESTS.md` and `link-requests-*.md` — the pending requests that target Phase 30 docs (D-38).

### Design inputs
- `.planning/research/FEATURES.md` §"C. Plugin-local research to promote" and §"Group C spot-check" — what each doc must contain; the row C6 adoption claim is out of date (D-31).
- `.planning/research/ARCHITECTURE.md` §"Pattern 4: Promote by distillation with a forward provenance link" — its `origin:` / `origin_commit:` fields are superseded by `promoted_from`.
- `.planning/research/PITFALLS.md` — Pitfall 10 (provenance, untracked sources, full-text papers), Pitfall 2 (memory vs shipped code), Pitfall 9 (line numbers), Pitfall 13 (volatile facts).
- `.planning/research/AUDIT-2026-11-17.md` §"C. Plugin-local research to promote" — the source list; a lead, re-verify.

### The contract every new doc must satisfy
- `research/README.md` — frontmatter fields, status values, citation rules, hub anchor table, lint rules.
- `.claude/resource-index.schema.json` — schema 1.1.0, `promoted_from` pattern.
- `.claude/scripts/research-lint.py`, `.claude/scripts/research-lint-rules.yaml` — rules and `--list-anchors`.
- `.claude/scripts/check-research-corpus.sh` — site of the new CHECK (D-06) and its `--self-test` case.
- `.claude/scripts/verify-freshness.py` — the only way to stamp (D-09).
- `.claude/scripts/tests/test-phase29-corrections.sh` — the shape the Phase 30 test script follows (D-40).

### Hubs the new docs link to (read, do not edit)
- `research/juce8-realtime-safety-traps.md` — `rt-` anchors.
- `research/host-format-quirks.md` — `host-` anchors (PPQ and transport behaviour for PROM-05, if an anchor fits).
- `research/agpl-licensing-dependencies.md` — `lic-` anchors.

### Sources to distil (read at the pin; never edit)
- PROM-01: `plugins/O-GrainScatter/.planning/improvements/adaptive-grain-length/` — `RESEARCH.md`, `SUMMARY.md`, `VERIFICATION.md`, `CONTEXT.md`, `research-scripts/extrema_proto.cpp`, `research-scripts/proto_output.txt`. Not `nielsen-dafx26.txt`.
- PROM-02: `plugins/O-GrainScatter/.planning/improvements/band-limited-reader/` — `RESEARCH.md`, `SUMMARY.md` (§"Deviations from Plan"), `VERIFICATION.md`, `research-scripts/`; `modules/synthesis/grain-engine/cpp/BandlimitedReader.h`.
- PROM-03: `plugins/O-Freeze/.planning/improvements/spectral-diffusion-freeze/` — `RESEARCH.md`, `SUMMARY.md` (§"Deviations"), `VERIFICATION.md`; `plugins/O-Freeze/CHANGELOG.md`.
- PROM-04: `plugins/O-simpleGrain/.planning/improvements/audio-rate-pulsar-grain-mode/` — `RESEARCH.md`, `SUMMARY.md` (two Deviations sections), `VERIFICATION.md`, `VERIFICATION.gates-session-90c8.md`; `plugins/O-simpleGrain/CHANGELOG.md`.
- PROM-05: `plugins/O-Octagon/.planning/improvements/motion-engine/` — `RESEARCH.md`, `SUMMARY.md` (§"Deviations from PLAN.md"), `VERIFICATION.md`; `plugins/O-Octagon/CHANGELOG.md`.
- PROM-06: `modules/synthesis/grain-engine/README.md`, `module.yaml`, `cpp/*.h`, `tests/grain_engine_tests.cpp`; the `CMakeLists.txt` and `Source/` of the eight consumers (D-31); `modules/registry.yaml` (read only, another session has uncommitted edits).
- PROM-07: `plugins/O-Granulator/.planning/research/ARCHITECTURE.md`, `plugins/O-GranulatorInstrument/.planning/research/ARCHITECTURE.md`, and both plugins' `.planning/stages/2-dsp/` and `.planning/stages/4-polish/` RESEARCH and SUMMARY files; both `CHANGELOG.md` and `CMakeLists.txt`.
- `PLUGINS.md` — plugin names for `plugins:`.

### Existing research docs the new docs relate to (read, do not edit)
- `research/granular-synthesis-2026-update.md` — the proposal that five of these docs are the as-built answer to; also the current Nielsen citation.
- `research/granular-synthesis-state-of-the-art.md`, `research/freeze-spectral-freeze-effects.md`, `research/spatial-granular-synthesis-research.md`, `research/concatenative-synthesis-comprehensive.md`.

### Memory slugs likely to be cited (by slug only)
- `project_grain_engine_module`, `pattern_mip_settle_span_is_dependency_not_read_margin`, `pattern_level_hold_makeup_in_a_tape_feedback_loop`, `pattern_new_lint_zero_must_agree_with_independent_scan`, `pattern_gate_stimulus_below_threshold_is_vacuous`.

### External
- DAFx paper archive entry for the Nielsen paper (D-25) — fetch at execution time; cite with URL + fetch date.

</canonical_refs>

<code_context>
## Existing Code Insights

State of the tree at `03cf666812e3` (2026-11-19):
- 98 markdown docs under `research/`; none of the seven file names exists.
- The five improvement directories are tracked and clean, except the untracked `nielsen-dafx26.txt`. Last commits touching them: adaptive-grain-length `23c47722`, band-limited-reader `ac57255b`, spectral-diffusion-freeze `69333b65`, pulsar `19fda5a7`, motion-engine `ed91ede9`.
- Source sizes: RESEARCH.md 415 / 224 / 307 / 284 / 397 lines; SUMMARY.md 146 / 161 / 76 / 267 / 105 lines.
- Versions in CMake: O-GrainScatter 3.6.0, O-Freeze 2.9.2, O-Octagon 1.17.1, O-Granulator 1.2.0, O-GranulatorInstrument 1.3.2, O-ReverseDelay 1.22.4, O-Polystutter 1.19.1, O-TextureForge 1.8.1; O-simpleGrain sets its version through a variable (read it at the pin). `grain-engine` is 1.1.0.
- Release tags at or above those versions: O-Octagon-v1.17.1 only.

### Reusable Assets
- `research-lint.py <path>` lints one doc; `--list-anchors` gives the hub anchors.
- `check-research-corpus.sh` has 13 numbered CHECKs with token-keyed `--self-test` mutations; the new check follows that pattern.
- `test-phase29-corrections.sh`: a bash wrapper around one `python3 -I` script with `case` / `negctl` helpers.
- The three hubs and Phase 29's corrected docs are worked examples of the As Built table and the citation forms.

### Established Patterns
- `inject-context.py` sends only the pre-`##` preamble and the `summary`, so the preamble bullets carry the rules.
- Some pattern rules read prose backticks as well as fences (`iir-default-ctor`, `stock-synthesiser`, `oversampler-no-chunk`); a prose mention of a trapped API may need rewording or a reasoned suppression.
- `repo-path-missing` checks every backticked repo path, including `plugins/…/research-scripts/` paths and sibling research docs (hence D-37).
- The generator and validator index every non-README doc under `research/` as soon as its frontmatter validates; the hooks rewrite the index and issues files on each tool edit, and only the orchestrator commits them.
- 12 of Phase 29's link requests already expect these docs by topic: `grain-engine` as built (5), band-limited reader (3), and one each for spectral diffusion freeze, pulsar grains, adaptive grain length and generative spatial trajectories.

### Integration Points
- Phase 33 consumes `30-LINK-REQUESTS.md`, the `plugins:` values (STAT-04) and `promoted_from` (coverage-audit reverse index).
- Phases 31 and 32 may run at the same time; they create other files. The corpus-check script is the one shared file (D-42).

</code_context>

<specifics>
## Specific Ideas

- Frontmatter of record:

  ```yaml
  ---
  title: "Spectral Diffusion Freeze"
  created: 2026-11-20
  last_verified: 2026-11-20
  juce_version: "8.0.15"
  summary: "…core rule and headline as-built number…"
  domain: dsp
  type: algorithm
  keywords: [spectral-freeze, stft, diffusion]
  stages: [2]
  agents: [dsp, research]
  status: current
  plugins: [O-Freeze]
  promoted_from: plugins/O-Freeze/.planning/improvements/spectral-diffusion-freeze/RESEARCH.md@<PIN>
  ---
  ```
- Sources table of record (D-03):

  | Path | Role |
  |---|---|
  | `plugins/O-Freeze/.planning/improvements/spectral-diffusion-freeze/RESEARCH.md` | research (primary) |
  | `plugins/O-Freeze/.planning/improvements/spectral-diffusion-freeze/SUMMARY.md` | summary, deviations |

  followed by "All paths read at `<PIN>`."
- Key numbers row of record (D-17): `Capture lag · 0–H samples · 8192-point STFT, 4× overlap, 48 kHz · SUMMARY §Deviations · measured as built`.
- Deviation ledger row of record (D-19): `pulsar level gains · RESEARCH: fixed table · as built: content-aware (BH 1.469 vs 1.206) · SUMMARY §Deviations`.
- Nielsen citation of record when no DOI exists (D-26): author, title, proceedings name (DAFx26), year, pages, archive URL, "fetched `<date>`", "DOI: none assigned (DAFx archive checked `<date>`)". Every field is taken from the archive page.

</specifics>

<deferred>
## Deferred Ideas

- **Writing the See-also links into existing docs:** Phase 33, from `30-LINK-REQUESTS.md` and Phase 29's lists.
- **Paper-title fix in `research/granular-synthesis-2026-update.md`:** if the archive title differs from the one cited there (D-25), it is a link-request row for Phase 33; this phase edits no existing doc.
- **Making `promoted_from` a list:** not needed now (D-04); revisit only if the coverage audit needs more than the primary path.
- **Back-pointers from plugin-local RESEARCH files to the promoted docs:** computed by the Phase 33 coverage audit, never written into `plugins/`.
- **Promoting more plugin-local research** (for example O-ParametricEQ dynamic EQ, FUT-DEQ): not in the seven; its source is untracked and owned by another session.
- **Open plugin defects found while writing As Built rows:** listed in the plan SUMMARY for `/improve`; no plugin edits in this milestone.
- **Memory disagreements found against shipped code:** listed in the plan SUMMARY; corrections are Phase 33 (EDGE-02).

### Reviewed Todos (not folded)
- "Add NSIS Windows installer to GitHub Actions": packaging, unrelated (keyword-only match; also reviewed in Phases 26–29).
- "Repository cleanup and efficiency improvements": general repo hygiene, unrelated.
- "Secrets-free push/PR workflow that builds and runs the test targets": CI; a research-lint CI job is FUT-CI at most.

</deferred>

---

*Phase: 30-promoted-plugin-research*
*Context gathered: 2026-11-19*
