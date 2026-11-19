---
phase: 29-correction-pass-by-cluster
plan: 21
subsystem: research-corpus
tags: [research, flucoma, concatenative, nanoflann, umappp, anira, o-textureforge, licensing, agpl, juce-8.0.15]

requires:
  - phase: 29-01
    provides: "29-MANIFEST.md ownership, 29-FACT-HITS.tsv, 29-gate.py, cluster protocol P0-P12"
  - phase: 28-hub-docs
    provides: "lic-permitted-dependencies (Essentia, nanoflann 1.10.1, umappp v3.3.2 rows), lic-agpl-position, lic-juce-licence-tiers"
provides:
  - "flucoma-core-integration-research: every licence verdict replaced by a link to lic-permitted-dependencies (the 'Avoid Essentia (AGPL)' advice and the 'Commercial OK?' column are gone; JUCE row now AGPLv3 / commercial and links lic-juce-licence-tiers); nanoflann 1.10.1 from the O-TextureForge GIT_TAG with an as-of stamp; Appendix B nanoflann query fixed and compiled against the 1.10.1 header; current, stamped"
  - "concatenative-synthesis-plugin-briefs: as-built-noted, banner, As Built (Concept 5 shipped as O-TextureForge 1.8.1, differently; concepts 1-4 and the shared engine never built as proposed)"
  - "concatenative-synthesis-comprehensive: as-built-noted, banner, 7-row As Built (KD nearest + position and UMAP / PCA biases, softmax Pick Spread, steerable weights by dim pre-scaling, rolloff-for-f0 descriptor set, nanoflann tree, retired-corpus reaper)"
  - "2d-scatter-plot-concatenative-synthesis: as-built-noted, banner, 7-row As Built (queryGrainIndex scatter bias, regl-scatterplot 1.15.0, PCA by power iteration, one vizUpdate event); umappp GIT_TAG instruction; pointer line after the pre-pin umappp fence"
  - "neural-audio-synthesis-technologies: claim-checked; ANIRA PATH E on the anira v2.1.0 API (type-checked); O-Texture in-repo line; current, stamped"
  - "29-21-FACT-CLASS.tsv (3 rows) and link-requests-5b.md (6 requests)"
affects: [29-24, phase-30, phase-33]

actuals:
  tokens: 7600
  tasks: 3
  commits: 6
plan_head_before: dca21b490ed673bb30bc765d76669b990ac0238c
plan_head_after: 48540f21f8ce744f1097e11e08aab5a8f33219c2

tech-stack:
  added: []
  patterns:
    - "A licence spoke keeps each component's licence name (a fact) and replaces every compatibility verdict with a link to the hub anchor; the verdict column is renamed, not deleted, so the table still reads"
    - "An in-place fix to a non-JUCE dependency snippet carries no Corrected callout (G6 only allows hub anchors); it gets a plain 'Corrected <date> against the <dep> <pin> pin' sentence after the fence plus a pointer to the shipped equivalent"

key-files:
  created:
    - .planning/phases/29-correction-pass-by-cluster/29-21-FACT-CLASS.tsv
    - .planning/phases/29-correction-pass-by-cluster/link-requests-5b.md
  modified:
    - research/flucoma-core-integration-research.md
    - research/concatenative-synthesis-plugin-briefs.md
    - research/concatenative-synthesis-comprehensive.md
    - research/2d-scatter-plot-concatenative-synthesis.md
    - research/neural-audio-synthesis-technologies.md

key-decisions:
  - "The FluCoMa licence table keeps every licence name but its 'Commercial OK?' column became 'Use in this project', each cell a link to lic-permitted-dependencies (JUCE to lic-juce-licence-tiers); the closing 'Avoid Essentia' sentence was replaced by one pointer sentence to lic-agpl-position and lic-permitted-dependencies, with no restated conclusion (D-34)"
  - "O-TextureForge's shipped version is 1.8.1 (CMakeLists.txt VERSION and CHANGELOG), not the 1.8.0 the audit row and PLUGINS.md give; the As Built rows follow the source (D-23)"
  - "The 2d-scatter umappp usage fence is not rewritten (D-25); it gets a pointer line naming UMAPProjection.cpp and a 'Do not follow' line in As Built, and its GIT_TAG master became an instruction pinned to v3.3.2"
  - "neural-audio-synthesis-technologies passed the bounded claim-check and is current; the only repo-checkable defect was the ANIRA PATH E pseudo-code, rewritten on the anira v2.1.0 API and type-checked"

patterns-established:
  - "As Built rows for a corpus-search engine name the search grep token (queryGrainIndex) and the lifetime grep token (reapRetiredCorpora) separately, so a reader can find both the selection and the reclamation rule"

requirements-completed: [FIX-03, FIX-04, FIX-02, STAT-01, STAT-03]

coverage:
  - id: D1
    description: "FluCoMa doc: Essentia advice deleted, licence verdicts link lic-permitted-dependencies"
    requirement: FIX-03
    verification:
      - kind: other
        ref: "grep -c 'Avoid Essentia' -> 0; grep -c '#lic-permitted-dependencies)' -> 11; 29-gate.py --plan 29-21 --only research/flucoma-core-integration-research.md -> docs=1 fails=0"
        status: pass
    human_judgment: false
  - id: D2
    description: "FluCoMa doc states nanoflann 1.10.1 from the O-TextureForge pin with an as-of stamp; Appendix B compiles at the pin"
    requirement: FIX-04
    verification:
      - kind: other
        ref: "grep -c '1.10.1' -> 3; scratch h21 docB.cpp extracted from the doc: clang 21 -O1 -Wall, run exit 0 (found=2, nearest index 1)"
        status: pass
    human_judgment: false
  - id: D3
    description: "Three concatenative docs as-built-noted with banner and As Built against O-TextureForge 1.8.1"
    requirement: STAT-01
    verification:
      - kind: other
        ref: "grep -c '^## As Built$' -> 1 in each of the three; grep -c queryGrainIndex 2d-scatter -> 3; 29-gate.py --only (three docs) -> docs=3 fails=0"
        status: pass
    human_judgment: false
  - id: D4
    description: "Every hit row classified and all five docs valid"
    requirement: FIX-02
    verification:
      - kind: other
        ref: "29-gate.py --plan 29-21 -> SUMMARY plan=29-21 docs=5 fails=0 (G1, G10 PASS x5); --render-class-table -> 3 rows"
        status: pass
    human_judgment: false

duration: 8min
completed: 2026-11-18
status: complete
---

# Phase 29 Plan 21: Cluster 5b (FluCoMa / Concatenative / Neural) Summary

**The FluCoMa doc no longer tells readers to avoid Essentia for being AGPL. Every licence verdict in it is now a link to `lic-permitted-dependencies`. It also names the nanoflann 1.10.1 pin that O-TextureForge ships, and its nanoflann query example, which did not compile at that pin, is fixed and was compiled and run. The three concatenative docs are now `as-built-noted`, each with an As Built section measured against O-TextureForge 1.8.1. The search works like this: KD nearest, plus a position bias and a UMAP / PCA scatter bias in `queryGrainIndex()`, softmax Pick Spread, steerable weights and the retired-corpus reaper. Four of the five briefs were never built. The neural-synthesis survey passed the bounded claim-check after its anira pseudo-code was moved to the v2.1.0 API. It is now current and stamped.**

## Performance

- **Duration:** 8 min, measured from the recorded start after the context reads
- **Started:** 2026-11-19T03:27:17Z
- **Completed:** 2026-11-19T03:35:35Z
- **Tasks:** 3
- **Files modified:** 7 (5 research docs, 2 phase artifacts)

## Accomplishments

- **flucoma-core-integration-research (Task 1, tracer):**
  - Licence verdicts:
    - The "Avoid Essentia (AGPL)" sentence is deleted.
    - The License Summary column "Commercial OK?" is now "Use in this project", and every cell links `lic-permitted-dependencies`.
    - The JUCE row now reads AGPLv3 / commercial, linked to `lic-juce-licence-tiers`.
    - "Fully compatible with commercial closed-source plugins", "No GPL contamination" and "commercially safe" are replaced by hub links.
  - nanoflann: a new "In this repo" line gives the 1.10.1 pin with an as-of stamp and points at `KDTreeSearch.h`.
  - Other fixes from the claim-check:
    - the nanoflann comparison rows (line count, dynamic insertion)
    - the umappp dependency claims (no Boost; five deps unpinned)
    - the Appendix B query (table G)
  - `status: current`, stamped 2026-11-18 / 8.0.15.
- **concatenative-synthesis-plugin-briefs (Task 2):**
  - Frontmatter, banner and `stale_reason` added.
  - As Built has:
    - one shipped-differently row for O-TextureForge 1.8.1: no reverb or freeze, the scatter plot as the main view, three MIDI modes with the mod wheel on Energy, weights and Pick Spread added later
    - one row for the shared engine, which was not built as proposed
    - four never-built rows
- **concatenative-synthesis-comprehensive (Task 2):** frontmatter, banner and `stale_reason` added. The 7-row As Built gives grain choice, softmax picking, the weighting method, the descriptor set (rolloff in place of f0), the nanoflann tree, the corpus reaper and the never-built audio-guided target.
- **2d-scatter-plot-concatenative-synthesis (Task 2):**
  - Status, `stale_reason`, `plugins` and the banner added.
  - As Built:
    - `queryGrainIndex()` uses the scatter position as a bias, not a picker, with UMAP preferred and PCA as the fallback.
    - regl-scatterplot 1.15.0.
    - PCA is computed by power iteration, not Eigen.
    - A single `vizUpdate` event, not separate cursor and grain-activity events.
    - O-GrainScatter's 30 Hz pattern was confirmed.
  - The §4.3 `GIT_TAG master` is now an instruction pinned to v3.3.2, and a pointer line follows the pre-pin usage fence.
- **neural-audio-synthesis-technologies (Task 3):**
  - Bounded claim-check.
  - PATH E anira lines rewritten to the v2.1.0 API (type-checked), with an illustrative note after the fence.
  - An O-Texture "In this repo" line in §5.5.
  - Frontmatter filled; current, stamped.

## Task Commits

1. **Task 1 (tracer): flucoma-core-integration-research** - `20534b70` (docs)
2. **Task 2: concatenative-synthesis-plugin-briefs** - `cadc818e`; **concatenative-synthesis-comprehensive** - `e79954e4`; **2d-scatter-plot-concatenative-synthesis** - `1e8b3c2f` (docs)
3. **Task 3: neural-audio-synthesis-technologies** - `6ba7b988`; **plan close (TSV + link requests)** - `48540f21` (docs)

Tracer gate (Task 1): after `20534b70`, the `--only` gate was re-run and gave `SUMMARY plan=29-21 docs=1 fails=0`; `grep -c 'Avoid Essentia'` gave 0. Tasks 2 and 3 started only after that.

## P5 claim-check record

| Doc | P4 lint | JUCE symbols (8.0.15) and fence review | Repo paths / versions / counts | Plugin / module statements |
|---|---|---|---|---|
| flucoma-core-integration-research | start: never-verified; close: 0 findings | `juce::AudioBuffer`, `juce::MidiBuffer` found in `~/JUCE/modules`; the §4 processBlock fence's Option A allocation is labelled as such in the fence and left as written. G11 grep 0. FluCoMa API fences are external and were not re-derived (D-11) | nanoflann 1.10.1 and umappp v3.3.2 from `plugins/O-TextureForge/CMakeLists.txt`; the umappp dependency list was read from the v3.3.2 checkout's `extern/CMakeLists.txt`; "JUCE requires C++17" confirmed (`cxx_std_17` in `JUCEModuleSupport.cmake`) | O-TextureForge KD-tree line checked against `KDTreeSearch.h` / `.cpp` (static adaptor, `DESCRIPTOR_DIM = 19`, leaf 10, `KNNResultSet<float, uint32_t>`) |
| neural-audio-synthesis-technologies | start: never-verified; close: 0 findings | no JUCE code fences; the deployment diagram fence holds pseudo-code for five toolchains, and its anira lines were checked against the anira v2.1.0 headers. G11 grep 0 | anira v2.1.0 from `plugins/O-Texture/CMakeLists.txt`. The anira licence (Apache 2.0) agrees with the hub. The anira `get_latency()` claim and the JUCE example plugin claim were confirmed in the v2.1.0 checkout (`examples/juce-audio-plugin`) | O-Texture line checked against source (`Ort::Session` in `PluginProcessor.cpp`; CMake comment: anira not linked). Survey content, benchmarks and external model claims were not re-fetched (D-11) |
| concatenative-synthesis-comprehensive, -plugin-briefs, 2d-scatter | as-built-noted, not stamped; staleness warns kept (D-14) | not claim-checked (D-25); As Built rows checked against source | O-TextureForge VERSION 1.8.1, CHANGELOG 1.8.0 / 1.8.1, `package-lock.json` regl-scatterplot 1.15.0, no `O-TextureForge-v*` tag | each As Built row names a path and a grep token that exist at HEAD |

## Table A: Audit-row re-verification

| Doc | Audit row (AUDIT-2026-11-17) | Token / hits at start (`dca21b49`) | Verdict |
|---|---|---|---|
| flucoma-core-integration-research | :39 ":736–740 'avoid Essentia (AGPL)'" | `Avoid Essentia` 1; Essentia row `**No** (requires commercial license from UPF)` 1 | confirmed |
| flucoma-core-integration-research | :40 "flucoma no nanoflann pin (1.10.1)" | `1.10.1` 0 | confirmed |
| concatenative-synthesis-plugin-briefs | :58 "Concept 5 O-TextureForge :140 shipped (1.8.0); concepts 1–4 never built" | `## Concept 5: O-TextureForge` 1 | changed: the shipped version is 1.8.1 (CMake, CHANGELOG); concepts 1-4 never built confirmed (absent from `PLUGINS.md` and `plugins/`) |
| concatenative-synthesis-comprehensive | :64 "no TextureForge as-built notes (softmax picking, weights, snapshot reaper)" | `TextureForge` 0 | confirmed |
| 2d-scatter-plot-concatenative-synthesis | :64 "predates UMAP/PCA bias for `queryGrainIndex()`" | `queryGrainIndex` 0 | confirmed |
| neural-audio-synthesis-technologies | no audit row (`-` in the manifest) | n/a | full bounded claim-check run (table G) |

## Table B: Snippet compile record (D-03)

The scratch harness `h21` lives in the session scratchpad and was built with plain clang 21.0.0. The nanoflann fence was extracted from the doc file, not retyped. Nothing from the harness is committed.

| Doc | Locating token | Fix type | Record |
|---|---|---|---|
| flucoma Appendix B | `KNNResultSet<float, uint32_t> resultSet(k)` | in place | compiled (nanoflann 1.10.1 header, 2026-11-18), -O1 -Wall; run: found 2, nearest index 1. The original form failed: `cannot initialize a parameter of type 'IndexType *' ... with ... ResultItem *`. A plain "Corrected ... against the nanoflann 1.10.1 pin" sentence plus a pointer to `KDTreeSearch.cpp` follows the fence. No hub anchor exists for it, so it has no Corrected callout (G6) |
| neural §9.1 PATH E | `anira::InferenceHandler handler(pp, config)` | in place | compiled syntax-only (anira v2.1.0 + ONNX Runtime 1.19.2 headers, 2026-11-18). Rest of the fence: illustrative (not compiled): pseudo-code for five external toolchains; the note sentence follows the fence |
| 2d-scatter §4.3 CMake | `GIT_TAG v3.3.2  # copy the tag` | in place (instruction) | illustrative (not compiled): CMake, equal to the shipped tag |
| 2d-scatter §4.3 usage | `knncolle::VpTreeEuclidean` | pointer line (fence kept, D-25) | illustrative (not compiled): it predates the pin, and the symbol is absent from the knncolle checkout; pointer to `UMAPProjection.cpp` (grep `VptreeBuilder<int, double, double>`) |
| flucoma §2 / §4 / Appendix A fences | `fluid::algorithm::KDTree tree(corpus)` etc. | unchanged | illustrative (not compiled): flucoma-core is not fetched anywhere in this repo |

## Table C: Finding dispositions (D-05, D-07)

| Doc | Finding at start | Disposition |
|---|---|---|
| flucoma, neural | warn never-verified | fixed by the stamp |
| comprehensive, briefs | warn never-verified | kept: true signal on unstamped as-built-noted docs (D-14) |
| 2d-scatter | warn age-stale, warn juce-version-stale (8.0.4) | kept: true signals; the doc was not claim-checked, so its old stamp stays (D-14) |

There were no pattern-rule findings and no info findings, and no suppressions were written.

## Table D: Fact classification (D-33)

| Path | Line (8f348be1) | Col | Type | Match | Class | Action |
|---|---|---|---|---|---|---|
| `research/2d-scatter-plot-concatenative-synthesis.md` | 5 | 16 | juce-version-frontmatter | `8.0.4` | historical | kept: the doc is as-built-noted and was not claim-checked, so its frontmatter juce_version 8.0.4 stays as the version it was researched against (D-14); the juce-version-stale warn is a true signal |
| `research/2d-scatter-plot-concatenative-synthesis.md` | 423 | 7 | plugin-count | `1 Audio Plugins` | historical | kept: false hit, the heading "### 5.1 Audio Plugins with 2D Corpus Visualization" is a section number followed by a title, not a plugin count; line unchanged |
| `research/2d-scatter-plot-concatenative-synthesis.md` | 435 | 7 | plugin-count | `2 JUCE Plugins` | historical | kept: false hit, the heading "### 5.2 JUCE Plugins with WebView Real-Time Visualization" is a section number followed by a title, not a plugin count; line unchanged |

Counts: historical 3; total 3. The other four docs have no hit rows at 8f348be1 (the FluCoMa doc named nanoflann with no version).

## Table E: D-08 scan (gate SCAN lines, final)

| Rule | grep | lint | suppressed | unexplained |
|---|---|---|---|---|
| latency-override, setlatency-outside-processor, latency-int-cast, drywet-default-ctor, iir-default-ctor, coeffs-make-rt, stock-synthesiser, oversampler-no-chunk | 0 | 0 | 0 | - |

## Table F: Status vs manifest

| Doc | Proposed | Actual | Note |
|---|---|---|---|
| flucoma-core-integration-research | current | current | matches; stamped 2026-11-18 / 8.0.15 |
| concatenative-synthesis-comprehensive | as-built-noted | as-built-noted | matches |
| concatenative-synthesis-plugin-briefs | as-built-noted | as-built-noted | matches |
| 2d-scatter-plot-concatenative-synthesis | as-built-noted | as-built-noted | matches |
| neural-audio-synthesis-technologies | current | current | matches; stamped |

## Table G: Audit misses (D-12)

| Doc | Defect | Fix |
|---|---|---|
| flucoma Appendix B | `resultSet.init(results.data(), k)` passed a `ResultItem` array; nanoflann 1.10.1's `KNNResultSet::init` takes an index array and a distance array, so the example did not compile | separate `uint32_t` / `float` arrays sized off the audio thread, `KNNResultSet<float, uint32_t>`, explicit index type; compiled and run |
| flucoma nanoflann table | "~2500 (single file)" and "Dynamic insertion: No" | ~4100 lines at the pin; `KDTreeSingleIndexDynamicAdaptor` exists, and only the static adaptor needs a rebuild |
| flucoma umappp comparison and Path B | "knncolle, Eigen, Boost" / "adds Boost" | the v3.3.2 `extern/CMakeLists.txt` list has no Boost; five of the dependencies float on `master` |
| flucoma licence table | JUCE "Dual (GPL/commercial)" | AGPLv3 / commercial, linked to `lic-juce-licence-tiers` |
| flucoma §4 real-time table | `KDTree::kNearest` "No allocation", although the doc's own §2 example receives results as two containers by value | marked `[UNVERIFIED]` with that reason; no flucoma-core checkout to confirm (D-11) |
| neural §9.1 PATH E | `config.model_path = ...` and `InferenceHandler handler(config)` do not exist in anira v2.1.0 | `InferenceConfig(model data, tensor shapes, max time)`, `PrePostProcessor`, `InferenceHandler(pp, config)`, `prepare(HostConfig)`; type-checked |
| 2d-scatter §4.3 | `GIT_TAG master` and a usage fence written against a pre-v3 knncolle (`VpTreeEuclidean`) | instruction pinned to v3.3.2; pointer line plus a "Do not follow" entry in As Built |

## Table H: Memory-vs-source disagreements and open defects for /improve

| Item | Source | Note |
|---|---|---|
| `PLUGINS.md` lists O-TextureForge at 1.8.0; `CMakeLists.txt` VERSION and the CHANGELOG are at 1.8.1 (1.8.1, 2026-11-03: the counter RNG moved to the grain-engine module) | `PLUGINS.md`, `plugins/O-TextureForge/CMakeLists.txt`, `CHANGELOG.md` | registry drift; shipped code wins and the As Built rows say 1.8.1. The audit row's "1.8.0" came from the registry |
| The memory index places the UMAP / PCA bias for `queryGrainIndex()` at "O-TextureForge drone (v1.0.2)"; the CHANGELOG has no 1.0.2 entry (1.0.1 then 1.1.0) | MEMORY.md index line; `plugins/O-TextureForge/CHANGELOG.md` | the introducing version can't be confirmed, so the As Built cites the current 1.8.1 source only. Memory correction is Phase 33 (EDGE-02) |
| No open O-TextureForge defects found while writing the rows | source and CHANGELOG | none for /improve |

## Table I: Link requests

`link-requests-5b.md` holds 6 requests:

- two to the Phase 30 `grain-engine` as-built doc, which does not exist yet (D-27)
- three into plan 29-20 docs: the UMAP doc twice, and ml-integration §4.3
- one into plan 29-22's `granular-synthesis-2026-update` §3.5

Links between this plan's own docs, and into the hubs, were written directly.

## Table J: Traps written or not written

| Trap | Written? | Where |
|---|---|---|
| Corpus lifetime on swap (retired-corpus reaper, idle-host rule) | yes, as an As Built row with the memory slug `pattern_generation_reaper_freezes_when_host_idles_audio_thread` in Open items; no memory text copied | concatenative-synthesis-comprehensive As Built |

The plan names no D-29 / D-30 domain traps for this cluster.

## Decisions Made

See `key-decisions` in the frontmatter.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] FluCoMa Appendix B nanoflann query did not compile at the pin**
- **Found during:** Task 1 (P5 claim-check)
- **Issue:** see table G; the doc was about to be stamped current with code that fails at nanoflann 1.10.1
- **Fix:** in-place correction mirroring `KDTreeSearch.cpp`, compiled and run in h21
- **Files modified:** research/flucoma-core-integration-research.md
- **Verification:** clang -O1 -Wall build of the extracted fence, run exit 0; gate PASS
- **Committed in:** 20534b70

**2. [Rule 1 - Bug] FluCoMa nanoflann / umappp facts and the JUCE licence row**
- **Found during:** Task 1 (P5 claim-check)
- **Issue:** see table G (line count, dynamic insertion, Boost, JUCE GPL)
- **Fix:** corrected against the pinned checkouts and the hub
- **Committed in:** 20534b70

**3. [Rule 1 - Bug] neural doc ANIRA PATH E pseudo-code on a non-existent API**
- **Found during:** Task 3 (P5 claim-check)
- **Fix:** anira v2.1.0 API, type-checked; illustrative note after the fence (D-03)
- **Committed in:** 6ba7b988

**4. [Scope note] 2d-scatter body edits beyond the As Built**
- The plan asked only for as-built notes on this doc. The `GIT_TAG master` instruction and a pointer line after the pre-pin umappp fence were also changed, as D-25 allows for an instruction fact and a pointer line. `plugins:` names O-GrainScatter too, because §3.2 describes it.
- **Committed in:** 1e8b3c2f

---

**Total deviations:** 3 auto-fixed (all Rule 1), plus 1 scope note.
**Impact on plan:** none on scope. Every edit stays inside the five owned docs and the two phase artifacts.

## Issues Encountered

- The PostToolUse validator reported `juce_version: None` / `last_verified: None` between the empty-line insert and `verify-freshness.py`. This is expected, and the stamp cleared it.

## User Setup Required

None. No external service configuration required.

## Next Phase Readiness

- Cluster 5b is gated: `SUMMARY plan=29-21 docs=5 fails=0`.
- For 29-24: `.claude/resource-index.json` and `.claude/frontmatter-issues.txt` were rewritten by the hook and left unstaged. Index status changes: the FluCoMa and neural docs are now current and stamped, and the three concatenative docs are as-built-noted.
- For Phase 33: 6 link requests; `PLUGINS.md` O-TextureForge version drift (1.8.0 vs 1.8.1); the memory-index version for the UMAP / PCA bias (EDGE-02).

---
*Phase: 29-correction-pass-by-cluster*
*Completed: 2026-11-18*

## Self-Check: PASSED

- FOUND: research/flucoma-core-integration-research.md, research/concatenative-synthesis-plugin-briefs.md, research/concatenative-synthesis-comprehensive.md, research/2d-scatter-plot-concatenative-synthesis.md, research/neural-audio-synthesis-technologies.md, .planning/phases/29-correction-pass-by-cluster/29-21-FACT-CLASS.tsv, .planning/phases/29-correction-pass-by-cluster/link-requests-5b.md
- FOUND commits (ancestors of HEAD): 20534b70, cadc818e, e79954e4, 1e8b3c2f, 6ba7b988, 48540f21
- Gate: `29-gate.py --plan 29-21` exits 0, `SUMMARY plan=29-21 docs=5 fails=0`
