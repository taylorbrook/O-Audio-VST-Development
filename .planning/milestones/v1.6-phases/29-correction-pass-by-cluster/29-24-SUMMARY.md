---
phase: 29-correction-pass-by-cluster
plan: 24
subsystem: research-corpus
tags: [research, lint, validator, resource-index, orchestrator, phase-close]
status: complete

requires:
  - phase: 29-correction-pass-by-cluster
    provides: "29-01 manifest, fact hit list, gate; 29-02..29-23 cluster corrections, per-plan FACT-CLASS tables and link-request lists"
provides:
  - "Empty validator baseline (comment header only); corpus check green on 104 docs"
  - "Regenerated resource index (104 indexed, 0 skipped); frontmatter-issues.txt removed (zero issues)"
  - "29-FACT-CLASS.tsv: merged D-33 classification, 231/231 hit rows"
  - "29-LINK-REQUESTS.md: 30 merged link requests for Phase 33"
  - "29-LINT-END.{json,txt}: 0 error, 0 non-staleness warn"
  - "SC1-SC5 evidence table"
affects: [phase-30, phase-31, phase-32, phase-33]

actuals:
  tokens: 63562
  tasks: 3
  commits: 6
plan_head_before: f49925411e47b0dea393a553b1a63cdc156ae195
plan_head_after: 9447cdd24193d4b281b8ddfb36dbac66bf31b74c

tech-stack:
  added: []
  patterns:
    - "SC2 mapping by old-side line number from git diff -U0 hunks against the merged class table"
    - "Commit-ownership check: every research commit since the manifest commit maps to one manifest owner named in its subject"

key-files:
  created:
    - .planning/phases/29-correction-pass-by-cluster/29-FACT-CLASS.tsv
    - .planning/phases/29-correction-pass-by-cluster/29-LINK-REQUESTS.md
    - .planning/phases/29-correction-pass-by-cluster/29-LINT-END.json
    - .planning/phases/29-correction-pass-by-cluster/29-LINT-END.txt
  modified:
    - .claude/scripts/fixtures/research-validator-baseline.txt
    - .claude/resource-index.json
    - .claude/frontmatter-issues.txt (deleted)
    - research/repo-modernization-audit-2026-09-21.md
    - .claude/scripts/check-research-corpus.sh

key-decisions:
  - "Committed the deletion of .claude/frontmatter-issues.txt: generate-resource-index.py unlinks it when no doc is skipped, so the hook's delete is the correct zero-issue state, not a stray deletion"
  - "The baseline is emptied in Phase 29, not Phase 33: all 13 listed docs pass, and the list may only shrink"
  - "Cross-plan fix to a 29-15 doc (repo-modernization-audit line 122) made by 29-24 because the 29-24 index commit caused it; subject names (29-15) so the D-41 ownership check still holds"

patterns-established:
  - "A doc that cites a generated file by backticked path breaks when the generator stops writing that file; cite generated outputs as plain text in historical records"

requirements-completed: [FIX-01, FIX-02, FIX-03, FIX-04, FIX-05, FIX-06, STAT-01, STAT-02, STAT-03]

coverage:
  - id: D1
    description: "Validator baseline shrunk to comment lines only; corpus check exits 0 with 104 docs, baseline 0, 104 indexed"
    requirement: STAT-03
    verification:
      - kind: other
        ref: "bash .claude/scripts/check-research-corpus.sh"
        status: pass
      - kind: other
        ref: "grep -v '^#' .claude/scripts/fixtures/research-validator-baseline.txt | grep -c .  -> 0"
        status: pass
    human_judgment: false
  - id: D2
    description: "No research doc carries status: needs-fix"
    requirement: FIX-01
    verification:
      - kind: other
        ref: "grep -rl '^status: needs-fix' research | wc -l  -> 0"
        status: pass
    human_judgment: false
  - id: D3
    description: "Merged 29-FACT-CLASS.tsv covers every 29-FACT-HITS.tsv row exactly once; SC2 diff grep maps 39/39 removed 8.0.4 lines to current claim / instruction rows"
    requirement: FIX-02
    verification:
      - kind: other
        ref: "plan Task 2 verify python (231 231 231, exit 0); scratch sc2.py (0 unmapped, 0 historical)"
        status: pass
    human_judgment: false
  - id: D4
    description: "Every owned doc of 29-02..29-23 and the hubs pass gate G1-G10"
    requirement: FIX-01
    verification:
      - kind: other
        ref: "python3 .planning/phases/29-correction-pass-by-cluster/29-gate.py --all-plans  -> plans=23 fails=0"
        status: pass
      - kind: other
        ref: "python3 .planning/phases/29-correction-pass-by-cluster/29-gate.py --plan orch  -> fails=0"
        status: pass
    human_judgment: false
  - id: D5
    description: "Commit ownership (D-41): 96 research commits since add1b46a each map to one manifest owner named in the subject"
    verification:
      - kind: other
        ref: "scratch owner.py -> violations: 0"
        status: pass
    human_judgment: false
  - id: D6
    description: "End-of-wave lint: 0 error and 0 non-staleness warn; fixture proof and corpus self-test pass"
    requirement: STAT-01
    verification:
      - kind: other
        ref: "plan Task 3 verify python on 29-LINT-END.json -> 0"
        status: pass
      - kind: other
        ref: "bash .claude/scripts/tests/test-research-lint-fixture-commit.sh"
        status: pass
      - kind: other
        ref: "bash .claude/scripts/check-research-corpus.sh --self-test"
        status: pass
    human_judgment: false
  - id: D7
    description: "Domain corrections (SC3) and banner / As Built / snapshot shape (SC4) present"
    requirement: FIX-03
    verification:
      - kind: other
        ref: "scratch sc34.sh (21 PASS, 55 non-current docs carry ## As Built)"
        status: pass
    human_judgment: true
    rationale: "Greps prove the required facts and links are present, not that the surrounding prose is correct; content correctness was claim-checked per doc by the cluster plans"
  - id: D8
    description: "29-LINK-REQUESTS.md merges 30 requests from 8 plans, grouped by 21 targets, for Phase 33"
    verification: []
    human_judgment: true
    rationale: "Grouping and target names are an editorial merge; Phase 33 applies them"

duration: 16min
completed: 2026-11-19
---

# Phase 29 Plan 24: Wave close (orchestrator) Summary

**Phase 29 closed: validator baseline emptied (13 to 0), one index regeneration (104/104 indexed, issues file removed at zero issues), all 23 plan gates green, SC2 proven 39/39, 0 ownership violations across 96 research commits, end lint 0 error / 0 non-staleness warn (from 42 / 232).**

## Performance

- **Duration:** 16 min
- **Started:** 2026-11-19T03:54:51Z
- **Completed:** 2026-11-19T04:10:43Z
- **Tasks:** 3
- **Files modified:** 9 (4 created, 4 modified, 1 deleted)

## Accomplishments

- Validator baseline emptied: all 13 listed docs pass `validate-research-frontmatter.py`; one validator call over the 104 non-README docs exits 0.
- One index commit for the wave: 104 docs indexed, 0 skipped; the issues file is gone because the generator deletes it when nothing is skipped.
- `29-gate.py --all-plans` green (23 plans, 0 fails) after one cross-plan fix that this plan's own index commit caused.
- SC2: all 39 removed `8.0.4` lines since `8f348be1` map to `current claim` (38) or `instruction` (1) rows.
- Commit ownership: 0 violations.
- Merged `29-FACT-CLASS.tsv` (231 rows) and `29-LINK-REQUESTS.md` (30 requests).
- End lint: 287 findings (42 error, 232 warn) at start, 114 (0 error, 56 warn, 58 info) now; all 56 warns are staleness on non-current docs.

## Task Commits

1. **Task 1: baseline shrink, index regeneration, corpus check** - `f65433a8` (chore, baseline), `8e14514b` (chore, index + issues removal)
2. **Task 2: SC2, ownership, all-plans gate, merged tables** - `cb94cf46` (fix, cross-plan doc fix, see Deviations), `d13de449` (docs, merged class table + link requests)
3. **Task 3: end-of-wave regression and evidence** - `dfbf799e` (docs, lint end report), `9447cdd2` (fix, self-test S7, see Deviations)

**Plan metadata:** recorded in the final docs commit.

## SC1-SC5 evidence

| SC | Criterion | Command | Result |
|---|---|---|---|
| SC1 | No `needs-fix`; Category 1 snippets corrected or pointered with a compile record; 0 non-allowlisted errors on corrected docs | `grep -rl '^status: needs-fix' research \| wc -l`; `python3 .claude/scripts/research-lint.py --json …/29-LINT-END.json`; `29-gate.py --all-plans` | 0 docs; lint error 0 (start 42); 23 plans, 0 fails. Compile roll-up below |
| SC2 | Every hit classified; removed `8.0.4` lines are only current claims | merged-table verify (Task 2); scratch `sc2.py` over `git diff -U0 --no-renames 8f348be1 -- research` | 231 hits = 231 class rows = 231 unique keys; literal `git diff 8f348be1 -- research \| grep -c '^-.*8\.0\.4'` = 39, mapped 39: 38 current claim, 1 instruction, 0 unmapped, 0 historical |
| SC3 | Licensing, ML, Dorico, spatial, WebView corrections; citation checker green on every touched doc | scratch `sc34.sh` (greps listed below); lint `repo-path-missing` / `dep-version-mismatch` / `memory-slug-missing` | 21/21 PASS; citation rules 0 / 0 / 0 corpus-wide (start 7 / 4 / 0) |
| SC4 | Every non-current doc has status, banner under the H1, As Built; database superseded; market docs snapshot | lint `banner-mismatch`; gate G4 (all-plans); `sc34.sh` As Built loop; status census | banner-mismatch 0 (start 17); 55 non-current docs all carry `## As Built`; `microtonality-comprehensive-database` superseded with `superseded_by`; 12 snapshot docs |
| SC5 | Every doc passes the validator; index covers 100%; corpus check exits 0 | `python3 .claude/hooks/validators/validate-research-frontmatter.py $(find research -name '*.md' ! -name README.md)`; `bash .claude/scripts/check-research-corpus.sh`; `--self-test` | validator exit 0 on 104 docs; `PASS — 104 research docs, baseline 0, 104 indexed, 1 excluded`; self-test 32 of 32 caught, S0 passing |

SC3 greps (`sc34.sh`): the six licensing docs each link `agpl-licensing-dependencies.md#lic-`; the UMAP doc states `3.3.2`; `ml-integration-juce-plugins` states `2.1.0`, `1.19.2` and `Contents/Frameworks`; the Dorico doc states note-expression `1.1.2`, `13` consumers and links `host-dorico-note-expression`; `juce8-multichannel-spatial-audio` and `logic-pro-multichannel-octaphonic-dbap` link `host-logic-7-1-device-order`; `sound-spatialization-algorithms` covers DBAP; the WebView doc shows `withBackend` and `withUserDataFolder`; `webgl-spectrogram-patterns` marks `emitEventIfBrowserIsVisible` `[UNVERIFIED]`.

SC2 instruction rows (listed separately per the plan's flagged assumption):

| Doc | Line at 8f348be1 | Match | In the SC2 grep | Action |
|---|---|---|---|---|
| `research/saf-juce-integration-guide.md` | 126 | `8.0.4` | yes | layout line now reads "JUCE at the version in .github/juce-version.txt" (29-17) |
| `research/umap-dimensionality-reduction-audio-plugins.md` | 640 | `v3.2.0` | no (not an 8.0.4 line) | FetchContent example uses `v3.3.2` with a pointer to the O-TextureForge CMake (29-20) |

Class totals in `29-FACT-CLASS.tsv`: 179 historical, 50 current claim, 2 instruction.

## Edge-case checks

- **FIX-01 ordering:** baseline is comment lines only (trivially sorted, no duplicates); CHECK 5 no-op regeneration byte-identical inside the corpus check.
- **FIX-02 ordering:** merged rows follow `29-FACT-HITS.tsv` order; every merged line is byte-equal to its source row plus the `plan` column (0 differences).
- **STAT-01 adjacency:** banner-mismatch 0; G4 passes on every owned doc.
- **STAT-03 adjacency:** CHECK 11 (no README indexed) and CHECK 3 (104 indexed = 104 on disk) both pass.
- **STAT-03 ordering:** 3 frontmatter-only doc edits since `add1b46a`; 0 deleted lines outside `status`, `stale_reason`, `juce_version`, `last_verified` (scratch `fmonly.py`).
- **Self-test:** `check-research-corpus.sh --self-test` 32 of 32 caught, S0 passing. The first run caught 31 of 32 (S7 vacuous, Deviation 2). S2 adds a passing doc to the baseline, so it still applies with an empty list.
- **Fixture proof:** `test-research-lint-fixture-commit.sh` PASS, 0 FAIL lines.

## Roll-up from the cluster SUMMARYs

**Compile records (Table B, D-03):** 103 snippets compiled against 8.0.15; 12 not compiled with a stated reason (10 marked illustrative, 2 described as sketches / no JUCE API); 2 measured in a harness; 3 pointers to shipped code compiled or configured elsewhere; 1 syntax-checked only; 1 n/a. Per plan: 29-02 8, 29-03 15, 29-04 6, 29-05 17, 29-09 8, 29-18 9 compiled are the largest; 29-16 and 29-23 had no snippet rows.

**Status vs manifest:** 10 docs ended on a different status than the manifest proposed (all recorded in their plan's Table F):

| Doc | Plan | Proposed | Final |
|---|---|---|---|
| `spectral-transient-shaper-research.md` | 29-05 | current | as-built-noted |
| `stutter-effects/README.md` | 29-07 | current | as-built-noted |
| `stutter-effects/path-a-granular-stutter-engine.md` | 29-07 | current | as-built-noted |
| `stutter-effects/path-b-beat-repeater.md` | 29-07 | current | as-built-noted |
| `stutter-effects/path-c-playhead-modulator.md` | 29-07 | current | as-built-noted |
| `O-Contrabass-drone-and-subharmonics.md` | 29-11 | current | as-built-noted |
| `reed-physical-modeling-dsp.md` | 29-12 | current | as-built-noted |
| `O-Formant-deep-research.md` | 29-13 | current | as-built-noted |
| `voice-synthesis-realism.md` | 29-13 | current | as-built-noted |
| `saf-juce-integration-guide.md` | 29-17 | current | stale |

Final census over the manifest's Markdown docs: 51 current, 37 as-built-noted, 12 snapshot, 3 historical, 1 stale, 1 superseded, 1 plan-unbuilt (plus `research/README.md`, no status by design).

**Audit misses (Table G, D-12):** 158 rows across 21 plans (29-23: none). Largest: 29-05 16, 29-18 16, 29-09 11, 29-16 10. Each is fixed in its doc and listed in its plan's Table G.

**Memory-vs-source disagreements, for Phase 33 (EDGE-02):** 85 Table H rows in total. Memory entries that disagree with source:
- `critical_webview2_runtime_gotchas_windows`: temp-dir advice; 20 of 49 editors now use the app-data folder (29-14).
- `critical_webview2_static_linking`: "34/35 missing" audit line is stale; 49 of 49 carry both flags (29-14).
- `critical_juce_webview_namespace_vs_postmessage`, `critical_lambda_normalisable_range_invisible_to_webview_slider_frontend`: cite 8.0.14 line numbers (29-14).
- `critical_anira_dylib_distribution`: version stale (29-20).
- `project_grain_engine_module` index line: Freeze, simpleGrain, GrainScatter and TextureForge now use the module `CounterRng` (29-22).
- MEMORY index "O-TextureForge drone (v1.0.2)": no 1.0.2 entry in the CHANGELOG (29-21).
- `pattern_biquad_family_switch_and_near_nyquist_park_click`: spells the plugin `O-SimpleReverb`; repo name is `O-simpleReverb` (29-03).

**Open plugin defects for `/improve`** (new in Phase 29; the Phase 28 list in STATE.md still stands):
- `dsp::Chorus` gets the whole host block in O-Bells, O-Formant, O-IntonationPad, O-Lyrica, O-Wind; an oversized block overruns the chorus buffer (reproduced on the JUCE widget, not the plugins). Hub candidate for Phase 33 (29-05).
- O-SpectralShaper Lookahead inert since 1.3.2; only adds latency (29-02, 29-05).
- O-Contrabass `BodyResonator` and O-Wind `BoreWaveguide` end-reflection shelf: second-order IIR re-sized on the audio thread after `prepare` (29-08).
- O-IntonationPad ADSR: per-block `setParameters` with no releasing guard; unguarded `noteOff` (29-10).
- O-Reed note-on `IIR::Coefficients` temporaries allocate on the audio thread (not measured) (29-11); O-Bowed bow noise still the old design (29-11).
- O-Contrabass `WaveguideString.h` comment says algebraic saturator, code is `tanh` (stale comment) (29-11).
- O-GrainScatter clamps an oversized host block and drops samples (documented trade-off) (29-18).
- O-Texture 0.6.2 runs its 48 kHz model at the host rate with no resampler (29-22).
- Module drift (no module edits this milestone): `note-expression` module.yaml / README version and a dead sha (29-16), its README teaches a stock `juce::Synthesiser` (29-19); `scala-tuning-engine` MTS-ESP is a placeholder (29-19); `grain-engine` and `bow-friction` `used_by` lists miss consumers (29-22, 29-11).
- Registry / CHANGELOG drift outside the corpus: PLUGINS.md O-Polystutter (v1.12.4 vs 1.19.1) and O-TextureForge (1.8.0 vs 1.8.1); CHANGELOG gaps in O-Bells 1.2.0, O-Bowed (bow-friction adoption, frictionTier removal), O-GrainScatter (3.5.0 heading lost), O-FreqPulse 1.4.0.

## Deferred to Phase 33

- 30 link requests in `29-LINK-REQUESTS.md` (14 existing targets, 7 targets that Phases 30-32 have not written yet; one O-Bassoon target is unscoped and may be dropped).
- Staleness under strict lint: 56 staleness warns remain, all on non-current docs (35 as-built-noted, 1 plan-unbuilt, 1 stale by doc count); no `current` doc carries one. Phase 33 decides how strict mode treats them.
- Review findings: Phase 27 WR-07, WR-08, IN-07..IN-09; Phase 28 IN-01, IN-02, IN-04..IN-07 (29 D-37).
- Memory corrections listed above (EDGE-02).
- Self-test S7 is still data-dependent (needs a doc without `plugins`); make it plant its own doc if STAT-04 fills `plugins` everywhere.
- Pattern-rule findings at info (58: 21 iir-default-ctor, 20 setlatency-outside-processor, 17 oversampler-no-chunk). Each cluster SUMMARY reconciled them against its D-08 SCAN lines; the "no info only because of a caveat window" truth is a backstop item for the verifier.
- `coverage-audit.md` maps O-Lyrica to "Vocal synthesis" (29-13 report); Phase 33 regenerates that file.

## Files Created/Modified

- `.claude/scripts/fixtures/research-validator-baseline.txt` - 13 paths removed; comment header kept
- `.claude/resource-index.json` - regenerated, 104 docs
- `.claude/frontmatter-issues.txt` - deleted (generator removes it at zero skips)
- `research/repo-modernization-audit-2026-09-21.md` - one dead path de-backticked, one As Built row (29-15 doc, see Deviations)
- `.claude/scripts/check-research-corpus.sh` - self-test S7 mutation token (see Deviations)
- `.planning/phases/29-correction-pass-by-cluster/29-FACT-CLASS.tsv` - merged classification, `plan` column
- `.planning/phases/29-correction-pass-by-cluster/29-LINK-REQUESTS.md` - merged link requests by target
- `.planning/phases/29-correction-pass-by-cluster/29-LINT-END.json`, `29-LINT-END.txt` - end-of-wave lint

## Decisions Made

- **Issues file deletion committed.** `generate-resource-index.py` calls `issues_path.unlink(missing_ok=True)` when no doc is skipped. The working-tree deletion left by the edit hook is the generator's correct zero-issue output, and the full rescan reproduced it. Restoring an empty file would be undone by the next regeneration.
- **Baseline emptied now.** The header still says "Phase 33 empties it"; it is left as written because only the path list is this plan's to change.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Index commit broke a citation in a 29-15 doc**
- **Found during:** Task 2 (`29-gate.py --all-plans`: `FAIL G2 research/repo-modernization-audit-2026-09-21.md: 122 error repo-path-missing`)
- **Issue:** the historical audit cites `.claude/frontmatter-issues.txt` in backticks as evidence (line 122). Task 1 removed that file, so the citation no longer resolved.
- **Fix:** de-backticked that one path, the same treatment 29-15 gave line 88 of the same doc; added one `open` As Built row recording that the issues file is no longer tracked and why. A suppression comment was not used because line 122 is a table row and a comment line would split the table.
- **Files modified:** `research/repo-modernization-audit-2026-09-21.md` (owned by 29-15 in the manifest; 2 insertions, 1 deletion)
- **Verification:** `29-gate.py --plan 29-15` fails=0; `--all-plans` fails=0; the ownership check still reports 0 violations because the subject names `(29-15)`; index unchanged by the edit.
- **Committed in:** `cb94cf46`

**2. [Rule 1 - Bug] Self-test case S7 went vacuous after the correction pass**
- **Found during:** Task 3 (`check-research-corpus.sh --self-test`: `S7 CHECK 6 (discovery smoke): NOT CAUGHT (exit 0)`, 31 of 32 caught)
- **Issue:** S7 replaced `doc.get("stages", [])` with `doc["stages"]` in `discover-resources.py` and relied on an indexed doc without `stages` to raise `KeyError`. 31 indexed docs lacked `stages` at the manifest commit; after Phase 29 (D-15) none does, so the mutation changed nothing and CHECK 6 stayed green. CHECK 6 itself is unchanged and still correct.
- **Fix:** S7 now reads `plugins` without a default in the plugin-boost path (`for p in doc["plugins"]}`), which the CHECK 6 injection query (`--plugin O-ParametricEQ`) runs; 39 of 104 indexed docs have no `plugins`. Proven on a scratch copy before the edit: the mutated `inject-context.py` prints `Context injection failed: KeyError: 'plugins'` and no MUST-READ section. A comment on the case records that its stimulus is corpus data.
- **Files modified:** `.claude/scripts/check-research-corpus.sh` (S7 case only; outside this plan's `files_modified`)
- **Verification:** `--self-test` 32 of 32 caught, S0 passing; default mode exits 0.
- **Committed in:** `9447cdd2`
- **Still open:** the stimulus is data. If Phase 33 (STAT-04) fills `plugins` on every doc, S7 goes vacuous again. A data-independent case (S7 plants its own doc without the field) is a Phase 33 item.

---

**Total deviations:** 2 auto-fixed (2 bugs)
**Impact on plan:** one cross-plan line edit caused by this plan's own index commit, and one self-test case updated because the corpus fixes removed its stimulus. No other plan's file touched beyond these.

## Issues Encountered

- The first merge write used Python's `csv.writer` with `QUOTE_NONE` and failed on a quote character in an action field; rewritten as a plain tab join and byte-checked against the source rows.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- Phase 29 complete: all 24 plans have SUMMARYs. Ready for `/gsd-verify-work 29`.
- Phases 30-32 can link into the corrected corpus; their link requests and Phase 29's go to Phase 33.
- Untouched, as instructed: `.claude/agent-memory/*`, `modules/registry.yaml`, `.claude/compaction-snapshot.md`, `.planning/state.json`, the untracked files under `plugins/`.

---
*Phase: 29-correction-pass-by-cluster*
*Completed: 2026-11-19*

## Self-Check: PASSED

- Files: 29-FACT-CLASS.tsv, 29-LINK-REQUESTS.md, 29-LINT-END.json, 29-LINT-END.txt, the baseline and the index exist; `.claude/frontmatter-issues.txt` absent as intended.
- Commits: f65433a8, 8e14514b, cb94cf46, d13de449, dfbf799e, 9447cdd2 are ancestors of HEAD.
- Plan verification re-run at 9447cdd2: corpus check exit 0; `29-gate.py --all-plans` fails=0; `--plan orch` fails=0; SC2 0 unmapped / 0 historical; ownership 0 violations; lint-end verify 0; fixture proof PASS; self-test 32/32.
