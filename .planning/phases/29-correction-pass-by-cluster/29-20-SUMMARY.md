---
phase: 29-correction-pass-by-cluster
plan: 20
subsystem: research-corpus
tags: [research, ml, umappp, anira, onnxruntime, o-texture, o-textureforge, fetchcontent, juce-8.0.15]

requires:
  - phase: 29-01
    provides: "29-MANIFEST.md ownership, 29-FACT-HITS.tsv, 29-gate.py, cluster protocol P0-P12"
  - phase: 28-hub-docs
    provides: "lic-permitted-dependencies rows for umappp, anira, ONNX Runtime; host-bypass-sidechain-leak matrix row for O-Texture"
provides:
  - "umap-dimensionality-reduction-audio-plugins: umappp v3.3.2 from the O-TextureForge GIT_TAG with an as-of stamp, the v3.3.2 dependency list (four deps on master), fences moved to the v3.3.2 / knncolle 3.x API and the correct 2 x N embedding layout (compiled and run); current, stamped"
  - "ml-integration-juce-plugins: section 4.3 shows the FetchContent ANIRA v2.1.0 pin, ONNX Runtime 1.19.2 and the macOS Contents/Frameworks + @loader_path/../Frameworks embedding excerpt from plugins/O-Texture/CMakeLists.txt; states O-Texture's raw-ORT path; section 1.5 snippet on the anira 2.1.0 API (type-checked); current, stamped"
  - "ml-inference-frameworks-audio-plugins: ONNX Runtime 1.19.2 and anira v2.1.0 pins with as-of stamps, an O-Texture as-built line, anira CMake options set before add_subdirectory; current, stamped"
  - "o-texture-custom-vae-architecture: as-built-noted, banner, 14-row As Built (placeholder decoder, raw ORT on the plugin's own thread, ANIRA fetch-only, latency 0, unbuilt encoder / prior / trained models)"
  - "ml-plugin-briefs: as-built-noted, banner, As Built (O-Texture shipped differently; six briefs never built)"
  - "29-20-FACT-CLASS.tsv (3 rows) and link-requests-5a.md (2 requests)"
affects: [29-24, phase-33]

actuals:
  tokens: 8400
  tasks: 3
  commits: 7
plan_head_before: 6c36de33997c34f38868ac2533a03384ea2428f8
plan_head_after: 1d842eeeb8ce368d6bc02ef9857a5dfad1016c40

tech-stack:
  added: []
  patterns:
    - "Dependency API claims are checked against the locally fetched FetchContent checkout at the pinned tag (build/_deps/<dep>-src, git describe), never re-fetched; the snippet is then compiled against those headers"
    - "A dep-version-mismatch false positive inside a CMake fence (ONNXRUNTIME_VERSION read as an anira version because anira is within 3 lines) is cleared by a blank line plus the ONNX Runtime name on the version line, not by a suppression"

key-files:
  created:
    - .planning/phases/29-correction-pass-by-cluster/29-20-FACT-CLASS.tsv
    - .planning/phases/29-correction-pass-by-cluster/link-requests-5a.md
  modified:
    - research/umap-dimensionality-reduction-audio-plugins.md
    - research/ml-integration-juce-plugins.md
    - research/ml-inference-frameworks-audio-plugins.md
    - research/o-texture-custom-vae-architecture.md
    - research/ml-plugin-briefs.md

key-decisions:
  - "The UMAP doc's three umappp fences were written against an older umappp / knncolle API (parallel_optimization, a two-argument VptreeBuilder with no metric) and read the 2 x N embedding as two planes; they were corrected in place and compiled against the pinned v3.3.2 headers, because a doc stamped current must not teach code that fails to build at the pin"
  - "The VAE doc's section 5.3 diagram is the original design, so it is kept as written; the ANIRA InferenceHandler divergence is recorded in the banner, stale_reason and As Built (D-25), with a 'Do not follow' line for the diagram and the latency table"
  - "O-Texture's shipped decoder is a placeholder ONNX model (STATUS using_placeholder_models: true), so both as-built records say 'custom VAE design with a placeholder decoder' rather than 'shipped a custom VAE'"
  - "Section 1.5's anira snippet was type-checked (-fsyntax-only) against anira v2.1.0, ONNX Runtime 1.19.2 and JUCE 8.0.15 headers, not linked: anira is not built as a library anywhere in this repo"

patterns-established:
  - "For an as-built record of a plugin with placeholder models, name the placeholder and its generator script, and cite the plugin STATUS flag, so the record cannot be read as 'model trained and shipped'"

requirements-completed: [FIX-04, FIX-02, STAT-01, STAT-03]

coverage:
  - id: D1
    description: "umap doc states umappp 3.3.2 from the O-TextureForge GIT_TAG with an as-of stamp; 0 dep-version-mismatch"
    requirement: FIX-04
    verification:
      - kind: other
        ref: "29-gate.py --plan 29-20 --only research/umap-dimensionality-reduction-audio-plugins.md -> docs=1 fails=0; grep -c v3.2.0 -> 0; grep -c 3.3.2 -> 5"
        status: pass
    human_judgment: false
  - id: D2
    description: "umap doc fences compile and run against the pinned umappp v3.3.2 headers with the correct embedding layout"
    requirement: FIX-04
    verification:
      - kind: other
        ref: "harness h20 (scratchpad): clang 21.0.0, -O1 and -O0 ASan, exit 0; two-blob test separates (centroid distance 1.136); UMAPThread completes"
        status: pass
    human_judgment: false
  - id: D3
    description: "ml-integration shows ANIRA v2.1.0 FetchContent, ORT 1.19.2, Contents/Frameworks embedding and the O-Texture raw-ORT path; no modules/anira add_subdirectory"
    requirement: FIX-04
    verification:
      - kind: other
        ref: "python3 -c missing-items check -> missing []; grep -c 'modules/anira)' -> 0; gate PASS"
        status: pass
    human_judgment: false
  - id: D4
    description: "VAE doc and briefs doc as-built-noted with banner and As Built; ml-inference names the pins"
    requirement: STAT-01
    verification:
      - kind: other
        ref: "grep -c '^## As Built$' o-texture-custom-vae-architecture.md -> 1; 29-gate.py --plan 29-20 -> SUMMARY plan=29-20 docs=5 fails=0"
        status: pass
    human_judgment: false
  - id: D5
    description: "Every hit row classified (FIX-02) and all five docs valid (STAT-03)"
    requirement: FIX-02
    verification:
      - kind: other
        ref: "29-gate.py --plan 29-20 G10 PASS x5, G1 PASS x5; --render-class-table -> 3 rows"
        status: pass
    human_judgment: false

duration: 11min
completed: 2026-11-18
status: complete
---

# Phase 29 Plan 20: Cluster 5a (ML / Dependencies) Summary

**The UMAP doc now pins umappp at v3.3.2, the `GIT_TAG` in O-TextureForge, and lists the v3.3.2 dependency set: Eigen at 5.0.0, the other five on `master`. Its three umappp fences now use the v3.3.2 / knncolle 3.x API and read the 2 x N embedding correctly. They were compiled and run against the pinned headers. ml-integration's anira section shows the shipped form: FetchContent at v2.1.0, ONNX Runtime 1.19.2, and the macOS `Contents/Frameworks` + `@loader_path/../Frameworks` embedding step, as an excerpt of `plugins/O-Texture/CMakeLists.txt`. It also says that O-Texture runs raw ORT on its own thread and fetches anira only for the ORT download. ml-inference names both pins. The VAE design doc and the ML briefs are `as-built-noted`: O-Texture 0.6.2 ships a custom-VAE design with a placeholder decoder, not RAVE plus a prior, and six briefs were never built.**

## Performance

- **Duration:** 11 min, measured from the recorded start after the context reads
- **Started:** 2026-11-19T03:13:16Z
- **Completed:** 2026-11-19T03:24:26Z
- **Tasks:** 3
- **Files modified:** 7 (5 research docs, 2 phase artifacts)

## Accomplishments

- **umap-dimensionality-reduction (Task 1, tracer):**
  - The "Latest release" line now gives the repo pin v3.3.2 with an as-of stamp. Upstream "latest" is marked `[UNVERIFIED]`.
  - The dependency list now matches umappp v3.3.2's own `extern/CMakeLists.txt`, with a note that four dependencies float on `master` and once broke O-TextureForge (`_LIBCPP_DISABLE_AVAILABILITY`).
  - §6.3 `GIT_TAG v3.3.2` points at the pin file.
  - The §1.1, §5.3 and §6.1 fences were moved to the v3.3.2 API, with the embedding layout fixed (table G).
  - Frontmatter was filled, `status: current`, stamped 2026-11-18 / 8.0.15.
- **ml-integration (Task 2):**
  - §4.3 replaces `add_subdirectory(.../modules/anira)` with the O-Texture FetchContent excerpt and the macOS embedding excerpt, and cites memory `critical_anira_dylib_distribution` for the rule only.
  - §4.2 names ORT 1.19.2, and its Apple branch says the rpath and copy go on the format targets.
  - §1.5 is on the anira 2.1.0 API.
  - The two setlatency-outside-processor info findings were reviewed.
  - Current and stamped.
- **ml-inference (Task 2):**
  - "In this repo" lines give ORT 1.19.2 and anira v2.1.0, with as-of stamps and an O-Texture as-built line.
  - The anira CMake fence now sets the backend options before `add_subdirectory`, with an illustrative note.
  - No versions were added for frameworks the suite does not use (the doc never mentions umappp or nanoflann).
  - Current and stamped.
- **o-texture-custom-vae-architecture (Task 3):** frontmatter, banner and stale_reason added. A 14-row As Built gives "Do not follow" for the §5.3 diagram and the §5.5 latency table. The diagram is kept as the original design (D-25).
- **ml-plugin-briefs (Task 3):** frontmatter, banner and stale_reason added. The As Built has one shipped-differently row (O-Texture, linked to the VAE doc's As Built) and six never-built lines dated 2026-11-18.

## Task Commits

1. **Task 1 (tracer): umap-dimensionality-reduction** - `dd74133b` (docs)
2. **Task 2: ml-integration-juce-plugins** - `65402d53`; **ml-inference-frameworks** - `861aedc4`, plus the D-03 illustrative note `1d842eee` (docs)
3. **Task 3: o-texture-custom-vae-architecture** - `100053e2`; **ml-plugin-briefs** - `4fbe362f`; **plan close (TSV + link requests)** - `e5d7d09d` (docs)

Tracer gate (Task 1): after `dd74133b` the `--only` gate was re-run (`SUMMARY plan=29-20 docs=1 fails=0`, `grep -c v3.2.0` = 0). Only then did Tasks 2 and 3 start.

## P5 claim-check record

| Doc | P4 lint | JUCE symbols (8.0.15) and fence review | Repo paths / versions / counts | Plugin / module statements |
|---|---|---|---|---|
| umap-dimensionality-reduction | start: 2 dep-version-mismatch warn + never-verified; close: 0 findings | JUCE: `juce::Thread` (compiled), `AsyncUpdater`, `ThreadWithProgressWindow` (both found in `~/JUCE/modules`). Every umappp / knncolle / Eigen fence was compiled (table B) | umappp pin from O-TextureForge CMake; dependency versions from the v3.3.2 checkout's `extern/CMakeLists.txt` (`git describe` = v3.3.2; knncolle checkout v3.1.2); repo paths resolve | "umappp has no transform()" confirmed (no `transform` API in the v3.3.2 headers); epoch auto-selection matches `Options::num_epochs` docs; the shipped call matches `UMAPProjection.cpp` |
| ml-integration-juce-plugins | start: never-verified warn + 2 info; close: 2 info (reviewed) | symbols `AbstractFifo`, `AudioBuffer`, `AudioProcessor`, `FloatVectorOperations`, `MemoryInputStream`, `MidiBuffer`, `String`, `Thread` all found; `BinaryData` is the generated namespace from `juce_add_binary_data`, not a JUCE class. G11 trap grep: only the two `setLatencySamples` calls, both inside `AudioProcessor` subclasses. The §5.4 `DBG` string building in `processBlock` is under `#if JUCE_DEBUG` | anira v2.1.0 and ORT 1.19.2 from `plugins/O-Texture/CMakeLists.txt`; `anira::anira` target and the backend options checked in the anira v2.1.0 `CMakeLists.txt` | O-Texture statements checked against source: `Ort::Session` in `PluginProcessor.cpp`, `private juce::Thread` in `PluginProcessor.h`, anira not linked (CMake comment and link list) |
| ml-inference-frameworks | start: never-verified; close: 0 findings | symbols `AudioBuffer`, `MidiBuffer`, `Thread` found; G11 trap grep 0 | ORT 1.19.2 and anira v2.1.0 from the pin file; the anira (Apache-2.0) and ORT (MIT) licences agree with lic-permitted-dependencies | O-Texture as-built line checked against `PluginProcessor.h` / `.cpp`. Benchmarks and paper figures are external and were not re-fetched (D-11) |
| o-texture-custom-vae-architecture | as-built-noted, not stamped; never-verified kept (true signal, D-14) | not claim-checked (design doc); As Built rows checked against source | n/a | As Built rows from `CMakeLists.txt` (VERSION 0.6.2), CHANGELOG 0.1.0 / 0.1.1 / 0.6.1, STATUS.md and source (table H) |
| ml-plugin-briefs | as-built-noted, not stamped; never-verified kept | no fences | n/a | the six brief names are absent from `PLUGINS.md` and `plugins/` |

## Table A: Audit-row re-verification

| Doc | Audit row (AUDIT-2026-11-17) | Token / hits at start (`6c36de33`) | Verdict |
|---|---|---|---|
| umap-dimensionality-reduction | :40 ":30/:640 umappp v3.2.0 (project 3.3.2)" | `v3.2.0` 2 | confirmed. The doc's umappp API and embedding layout were also out of date (table G) |
| ml-integration-juce-plugins | :40 ":931 `add_subdirectory(modules/anira)`; no Contents/Frameworks + rpath step" | `modules/anira` 1 | confirmed, refined: §4.2 already had `INSTALL_RPATH "@loader_path/../Frameworks"`, set on the shared-code target with no copy step. What was missing was the copy into `Contents/Frameworks` |
| o-texture-custom-vae-architecture | :40 ":790/:847 InferenceHandler in path" | `ANIRA InferenceHandler` 1; `ANIRA inference overhead` 1 | confirmed; recorded in As Built, diagram kept (original design) |
| ml-inference-frameworks | :40 "no versions" | `1.19.2` 0, `2.1.0` 0 | confirmed |
| ml-plugin-briefs | :57 ":81 O-Texture = RAVE + prior (shipped custom VAE 0.6.2); 6 other briefs never built" | `RAVE with prior` 1 | confirmed for the six. Changed for O-Texture: it shipped the custom-VAE design, but its decoder is still a placeholder model (STATUS `using_placeholder_models: true`) |

## Table B: Snippet compile record (D-03)

Harness `h20` in the session scratchpad was built with plain clang 21.0.0. It used the locally fetched headers at the pins (umappp v3.3.2, knncolle v3.1.2, Eigen 5.0.0, irlba / aarand / subpar / sanisizer at their fetched `master`) and `~/JUCE` 8.0.15, and linked the `h18` juce_core unity objects. The fences were extracted from the doc files by `extract.py`, not retyped. Runs: -O1, and -O0 with ASan; exit 0. Nothing from the harness is committed.

| Doc | Locating token | Fix type | Record |
|---|---|---|---|
| umap §1.1 API surface | `opt.num_threads_optimize = 1` | in place | compiled (8.0.15, 2026-11-18), umappp v3.3.2 headers; run |
| umap §5.3 | `class UMAPThread : public juce::Thread` | in place (builder, `initialize<int, double>`, layout) | compiled (8.0.15, 2026-11-18); run: thread completes, 600 values in [0, 1] |
| umap §6.1 | `std::vector<Point2D> computeUMAP(` | in place (builder, layout, comments) | compiled (8.0.15, 2026-11-18); run on two 150-point blobs: centroids (0.081, 0.874) and (0.915, 0.102) |
| umap §6.2 / §7 | `computePCA(` / z-score loop | unchanged | compiled (8.0.15, 2026-11-18) |
| umap §6.3 | `GIT_TAG v3.3.2` | in place (instruction) | illustrative (not compiled): CMake, equal to the shipped block, which builds |
| ml-integration §1.5 | `class AniraProcessor` | in place (anira 2.1.0 API) | compiled syntax-only (8.0.15, 2026-11-18) against anira v2.1.0 + ORT 1.19.2 headers in a concrete subclass; not linked (no anira library build in the repo) |
| ml-integration §4.3 | `GIT_TAG v2.1.0`, `Embedding ONNX Runtime` | pointer (excerpts of `plugins/O-Texture/CMakeLists.txt`) | shipped CMake, not re-configured |
| ml-integration §4.2 | `Per format target (MyOnnxPlugin_VST3` | in place (comment) | illustrative CMake (unchanged generic fence) |
| ml-inference §6 | `set(ANIRA_WITH_LIBTORCH OFF CACHE BOOL "" FORCE)` | in place (order) | illustrative (not compiled); note sentence after the fence |

## Table C: Finding dispositions (D-05, D-07)

| Doc | Finding at start | Disposition |
|---|---|---|
| umap | warn dep-version-mismatch :30 | fixed (current claim) |
| umap | warn dep-version-mismatch :640 | fixed (instruction) |
| umap, ml-integration, ml-inference | warn never-verified | fixed by the stamp |
| ml-integration | info setlatency-outside-processor (`AsyncMLProcessor::prepareToPlay`) | info, reviewed: inside an `AudioProcessor` subclass, correct |
| ml-integration | info setlatency-outside-processor (`AniraProcessor::prepareToPlay`) | info, reviewed: inside an `AudioProcessor` subclass, correct |
| ml-integration | (mid-pass) warn dep-version-mismatch on `set(ONNXRUNTIME_VERSION 1.19.2)` | false attribution to anira in the new excerpt; cleared with a blank line plus the ONNX Runtime name on the line, no suppression |
| o-texture-custom-vae (mid-pass) | warn setlatency-outside-processor on the As Built grep token `setLatencySamples(0)` | token reworded to `setLatencySamples`, argument 0 |
| o-texture-custom-vae, ml-plugin-briefs | warn never-verified | kept: true signal on unstamped as-built-noted docs (D-14) |

No suppressions were written.

## Table D: Fact classification (D-33)

| Path | Line (8f348be1) | Col | Type | Match | Class | Action |
|---|---|---|---|---|---|---|
| `research/umap-dimensionality-reduction-audio-plugins.md` | 30 | 21 | dep-version | `v3.2.0` | current claim | fixed: the "Latest release" line now states the repo pin v3.3.2 (GIT_TAG in plugins/O-TextureForge/CMakeLists.txt) with an As of 6c36de33 (2026-11-18) stamp; upstream latest marked [UNVERIFIED] (no re-fetch, D-11) |
| `research/umap-dimensionality-reduction-audio-plugins.md` | 640 | 13 | dep-version | `v3.2.0` | instruction | rewritten: the section 6.3 FetchContent example uses GIT_TAG v3.3.2 with a comment to copy the tag from plugins/O-TextureForge/CMakeLists.txt |
| `research/ml-integration-juce-plugins.md` | 1228 | 7 | plugin-count | `5 Chowdhury DSP Plugins` | historical | kept: false hit, the heading "### 6.5 Chowdhury DSP Plugins" is a section number followed by a product name, not a plugin count; line unchanged |

Counts: current claim 1, historical 1, instruction 1; total 3. None of the five docs had a frontmatter `juce_version` at 8f348be1, so there are no juce-version rows and SC2's `8.0.4` grep has nothing to list here.

## Table E: D-08 scan (gate SCAN lines, final)

| Rule | grep | lint | suppressed | unexplained | Explanation |
|---|---|---|---|---|---|
| setlatency-outside-processor | 2 | 2 | 0 | - | the two processor-scope calls, both info |
| oversampler-no-chunk | 1 | 0 | 0 | ml-plugin-briefs :178 | "Oversampling (1x/2x/4x)" in the parameter list of the never-built O-Capture brief; not `dsp::Oversampling` code or backticked prose |
| latency-override, latency-int-cast, drywet-default-ctor, iir-default-ctor, coeffs-make-rt, stock-synthesiser | 0 | 0 | 0 | - | - |

## Table F: Status vs manifest

| Doc | Proposed | Actual | Note |
|---|---|---|---|
| umap-dimensionality-reduction | current | current | matches; stamped 2026-11-18 / 8.0.15 |
| ml-integration-juce-plugins | current | current | matches; stamped |
| ml-inference-frameworks | current | current | matches; stamped |
| o-texture-custom-vae-architecture | as-built-noted | as-built-noted | matches |
| ml-plugin-briefs | as-built-noted | as-built-noted | matches |

## Table G: Audit misses (D-12)

| Doc | Defect | Fix |
|---|---|---|
| umap §1.1 / §5.3 / §6.1 | `knncolle::VptreeBuilder<int, double>` default-constructed: knncolle 3.x builders take three type arguments and a distance metric, so the snippets do not compile at the pin | `VptreeBuilder<int, double, double>` with `std::make_shared<knncolle::EuclideanDistance<double, double>>()`, matching `UMAPProjection.cpp` |
| umap §1.1 | `opt.parallel_optimization = false` does not exist in v3.3.2 | `opt.num_threads_optimize = 1` |
| umap §5.3 / §6.1 | the embedding was read as two planes (`[i]`, `[nobs + i]`); umappp writes a 2 x N column-major matrix, so observation i is `[2i]`, `[2i + 1]`. The old code scrambled x and y across points | indexing fixed in both normalizers; the contradictory "Wait -- ..." comments in §6.1 were replaced by one correct sentence |
| ml-integration §1.5 | the anira snippet used a pre-2.x API (`getLatency()`, `prepare({...})`, a single-channel `process(float*, int)`) | `HostConfig`, `get_latency()`, `process(getArrayOfWritePointers(), n)`; type-checked |
| ml-inference §6 | the anira backend options were set after `add_subdirectory`, so they had no effect | options set first, as cache variables |

## Table H: Memory-vs-source disagreements and open defects for /improve

| Item | Source | Note |
|---|---|---|
| memory `critical_anira_dylib_distribution` version is stale | CONTEXT canonical refs; CHANGELOG 0.1.0 says "ANIRA v2.0.3" while CMake pins v2.1.0 | cited for the rule only; versions come from the pin file. Memory correction is Phase 33 (EDGE-02) |
| O-Texture CHANGELOG 0.1.0 says "ANIRA v2.0.3 + ONNX Runtime 1.19.2 embedded in plugin bundles"; the CMake now fetches v2.1.0 and does not embed anira | `plugins/O-Texture/CHANGELOG.md`, `CMakeLists.txt` | historical changelog entry; shipped CMake wins and the As Built follows it |
| O-Texture still ships placeholder models (`using_placeholder_models: true`, `requires_external_training: true`) | `plugins/O-Texture/.planning/STATUS.md` | product gap, not a doc defect; recorded in both As Built sections |
| O-Texture host-bypass sidechain leak (open) | `research/host-format-quirks.md` matrix (host-bypass-sidechain-leak) | linked from the VAE doc's As Built; already on the Phase 28 /improve list |
| umappp's dependencies float on `master` (knncolle checkout is v3.1.2 at `bb070f4`) | umappp v3.3.2 `extern/CMakeLists.txt` | already noted in 28 deferred-items; the UMAP doc now says so |

## Table I: Link requests

2 requests in `link-requests-5a.md`, both from the UMAP doc into plan 29-21 docs (`flucoma-core-integration-research`, `2d-scatter-plot-concatenative-synthesis`). Links between this plan's own docs and into the hubs were written directly.

## Table J: Traps written or not written

| Trap | Written? | Where |
|---|---|---|
| macOS ORT dylib embedding (memory `critical_anira_dylib_distribution`, no hub anchor) | yes: one rule sentence with a memory slug plus the shipped excerpt and grep token | ml-integration §4.3 |
| umappp deps on `master` / `_LIBCPP_DISABLE_AVAILABILITY` | yes: one note with the CMake grep token | umap §1.1, §6.3 |
| host-bypass-sidechain-leak (O-Texture) | link in an As Built row | o-texture-custom-vae As Built |

The plan names no other D-29 / D-30 domain traps for this cluster.

## Decisions Made

See `key-decisions` in the frontmatter.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] umappp fences out of date with the pin (API and embedding layout)**
- **Found during:** Task 1 (P5 claim-check)
- **Issue:** see table G; the doc was about to be stamped current with code that does not compile at v3.3.2, and two normalizers that read the embedding wrongly
- **Fix:** in-place corrections, compiled and run in harness h20
- **Files modified:** research/umap-dimensionality-reduction-audio-plugins.md
- **Verification:** h20 -O1 and ASan exit 0; gate PASS
- **Committed in:** dd74133b

**2. [Rule 1 - Bug] anira snippet (ml-integration §1.5) and CMake option order (ml-inference §6)**
- **Found during:** Task 2 (P5 claim-check)
- **Issue:** see table G
- **Fix:** anira 2.1.0 API, type-checked; options moved before `add_subdirectory`, with an illustrative-snippet note (D-03)
- **Files modified:** research/ml-integration-juce-plugins.md, research/ml-inference-frameworks-audio-plugins.md
- **Verification:** clang -fsyntax-only exit 0; gate PASS
- **Committed in:** 65402d53, 861aedc4, 1d842eee

**3. [Note] ml-inference has two commits**
- The D-03 illustrative note was added after the doc's first commit, as a separate path-scoped commit (`1d842eee`), instead of amending.

---

**Total deviations:** 2 auto-fixed (both Rule 1), plus one extra commit.
**Impact on plan:** none on scope. Every edit stays inside the five owned docs and the two phase artifacts.

## Issues Encountered

None beyond the deviations above.

## User Setup Required

None. No external service configuration required.

## Next Phase Readiness

- Cluster 5a is gated: `SUMMARY plan=29-20 docs=5 fails=0`.
- For 29-24: `.claude/resource-index.json` and `.claude/frontmatter-issues.txt` were rewritten by the hook and left unstaged. The five docs change index status: three are now current and stamped, and two are as-built-noted.
- For Phase 33: memory `critical_anira_dylib_distribution` version (EDGE-02); 2 link requests.

---
*Phase: 29-correction-pass-by-cluster*
*Completed: 2026-11-18*

## Self-Check: PASSED

- FOUND: research/umap-dimensionality-reduction-audio-plugins.md, research/ml-integration-juce-plugins.md, research/ml-inference-frameworks-audio-plugins.md, research/o-texture-custom-vae-architecture.md, research/ml-plugin-briefs.md, .planning/phases/29-correction-pass-by-cluster/29-20-FACT-CLASS.tsv, .planning/phases/29-correction-pass-by-cluster/link-requests-5a.md
- FOUND commits (ancestors of HEAD): dd74133b, 65402d53, 861aedc4, 100053e2, 4fbe362f, e5d7d09d, 1d842eee
- Gate: `29-gate.py --plan 29-20` exits 0, `SUMMARY plan=29-20 docs=5 fails=0`
