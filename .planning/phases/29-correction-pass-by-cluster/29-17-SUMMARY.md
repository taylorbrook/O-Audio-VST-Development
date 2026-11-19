---
phase: 29-correction-pass-by-cluster
plan: 17
subsystem: research-corpus
tags: [research, spatial, saf, ambisonics, binaural, granular, licensing, agpl, as-built, juce-8.0.15]

requires:
  - phase: 29-01
    provides: "29-MANIFEST.md ownership, 29-FACT-HITS.tsv, 29-gate.py, cluster protocol P0-P12"
  - phase: 28-hub-docs
    provides: "lic-saf-module-licences, lic-agpl-position, lic-permitted-dependencies, rt-coeffs-make-rt, rt-iir-default-ctor"
provides:
  - "spatial-audio-plugins-market-research: snapshot (market data as of 2026-02), banner, minimal As Built, pre-AGPL 'restricts commercial use' advice replaced by lic- links"
  - "saf-juce-integration-guide: stale (claim-check found §4, §5 and audio-thread allocations wrong), SAF licence table replaced by the lic-saf-module-licences link, JUCE layout line points at the pin file, WR-01 false warn suppressed, As Built with a Do-not-follow line"
  - "spatial-audio-per-grain-spatialization: as-built-noted against O-GrainScatter 3.6.0, saf_sofa_reader GPLv2 verdict replaced by the hub link, §4.4 / §4.5 shelf code corrected and compiled against JUCE 8.0.15, As Built 11 rows"
  - "spatial-granular-synthesis-research: as-built-noted, As Built 9 rows on the §15 recommendations"
  - "29-17-FACT-CLASS.tsv (3 rows) and link-requests-4b.md (1 request)"
affects: [29-24, phase-30, phase-33]

actuals:
  tokens: 8200
  tasks: 3
  commits: 5
plan_head_before: 1401f9c9895021fa5f0e9be9e82a9834f82fa87e
plan_head_after: 109d2f193c06e84fe0f1a48aa675fd736d1625f1

tech-stack:
  added: []
  patterns:
    - "A third-party API in a guide is checked against the vendored source in the repo (the SAF submodule at plugins/O-Orbit/libs/SAF), not against the doc's own description of it"
    - "A licence verdict that sits on the same line as a historical fact hit stays byte-identical; the hub pointer goes on a new line under the table"

key-files:
  created:
    - .planning/phases/29-correction-pass-by-cluster/29-17-FACT-CLASS.tsv
    - .planning/phases/29-correction-pass-by-cluster/link-requests-4b.md
  modified:
    - research/spatial-audio-plugins-market-research.md
    - research/saf-juce-integration-guide.md
    - research/spatial-audio-per-grain-spatialization.md
    - research/spatial-granular-synthesis-research.md

key-decisions:
  - "saf-juce-integration-guide ends stale, not current (manifest proposed current): the claim-check found §4 decoding ambisonics with SAF's binauraliser source example (ambi_bin is the decoder), §5 reading the VBAP gain table azimuth-major (saf_vbap.h documents elevIndex * N_azi + aziIndex), and audio-thread allocations in §3, §4 and §7. D-12: wrong across sections becomes stale with a banner, not a rewrite"
  - "The SAF guide's per-module licence table and 'For a commercial plugin' paragraph were replaced by one paragraph linking lic-saf-module-licences and lic-agpl-position; neither SAF spoke states a module verdict any more (D-34)"
  - "per-grain's §4.4 updateDistanceFilter keeps its Coefficients& signature and assigns ArrayCoefficients::makeHighShelf through Coefficients::operator=(std::array); the original did not compile (indirection on a reference)"
  - "per-grain line 1120 ('19 plugins', SPARTA) is classed historical and kept byte-identical; the ISC/GPLv2 cell on the same line is answered by a hub-link sentence under the comparison table"
  - "The market snapshot keeps its 'Commercial OK' columns and HRTF dataset advice (market facts); one sentence under the library table says AGPL-3.0, not that column, decides what this project may use"

patterns-established:
  - "Snapshot As Built for a market doc not about one plugin: rows map the doc's technical recommendations to what the suite shipped (SAF core in O-Orbit, HRTF sources in O-simpleAmbisonics / O-GrainScatter)"

requirements-completed: [FIX-01, FIX-02, FIX-03, FIX-05, STAT-01, STAT-02, STAT-03]

coverage:
  - id: D1
    description: "Both SAF spokes link lic-saf-module-licences and state no saf_sofa_reader licence verdict of their own (D-34, FIX-03)"
    requirement: FIX-03
    verification:
      - kind: other
        ref: "grep -c '#lic-saf-module-licences)' -> saf guide 3, per-grain 4; grep -c 'saf_sofa_reader.*ISC' saf guide -> 0; grep -c 'saf_sofa_reader.*GPL' per-grain -> 0"
        status: pass
    human_judgment: false
  - id: D2
    description: "per-grain §4.4 / §4.5 shelf code builds no Coefficients maker on the audio thread and seeds its IIR filter before prepare() (FIX-01)"
    requirement: FIX-01
    verification:
      - kind: other
        ref: "scratch harness 29-17-harness/pergrain.cpp: compiled and run against JUCE 8.0.15, order 2 after prepare and after 200 update+process blocks, 0 allocations counted during them; research-lint coeffs-make-rt 0"
        status: pass
    human_judgment: false
  - id: D3
    description: "Snapshot and as-built records: market doc snapshot with as-of 2026-02; per-grain and spatial-granular as-built-noted against O-GrainScatter 3.6.0; SAF guide stale with a Do-not-follow line (STAT-01, STAT-02)"
    requirement: STAT-01
    verification:
      - kind: other
        ref: "29-gate.py --plan 29-17: G3 and G4 PASS on all four docs"
        status: pass
    human_judgment: true
    rationale: "The SAF guide's demotion from the proposed current to stale is a judgment call under D-12; a reader should confirm the Do-not-follow list is the right size"
  - id: D4
    description: "Plan gate over all four docs; 3 fact hits classified (FIX-02, STAT-03)"
    requirement: FIX-02
    verification:
      - kind: other
        ref: "python3 .planning/phases/29-correction-pass-by-cluster/29-gate.py --plan 29-17 -> SUMMARY plan=29-17 docs=4 fails=0"
        status: pass
    human_judgment: false

duration: 11min
completed: 2026-11-18
status: complete
---

# Phase 29 Plan 17: Cluster 4b (SAF, Per-Grain, Spatial Granular, Spatial Market) Summary

**Both SAF docs now point at the hub's lic-saf-module-licences entry instead of disagreeing about saf_sofa_reader. The per-grain doc's two shelf-filter examples were corrected (they now use ArrayCoefficients and a filter seeded before prepare()) and compile against JUCE 8.0.15. The per-grain and spatial-granular docs record what O-GrainScatter 3.6.0 shipped: an in-tree HOA3 encoder per grain and a synthetic-head FIR binaural decoder, with no SAF. The spatial market scan is a 2026-02 snapshot. The SAF integration guide was demoted to stale, because its claim-check found its binaural decoder, VBAP lookup and audio-thread allocations wrong.**

## Performance

- **Duration:** 11 min
- **Started:** 2026-11-19T02:26:36Z
- **Completed:** 2026-11-19T02:37:22Z
- **Tasks:** 3
- **Files modified:** 6 (4 research docs, 2 phase artifacts)

## Accomplishments

- spatial-audio-plugins-market-research: `status: snapshot`, the D-26 banner (as of 2026-02), and a minimal As Built. Its rows record that O-Orbit builds SAF's core modules for VBAP only, that no suite plugin ships KEMAR or SONICOM or loads SOFA files, and that O-Octagon is the DBAP plugin. Two "GPL restricts commercial use" clauses were deleted. One sentence under the library table links lic-permitted-dependencies and lic-saf-module-licences.
- saf-juce-integration-guide: the per-module licence table and the commercial-plugin paragraph became one hub-linked paragraph. The two CMake comments that gave licence advice now name the hub entry, and the §7 licence row links the hub. The JUCE layout line points at `.github/juce-version.txt`. The WR-01 false warn on the SPARTA `prepareToPlay` fence is suppressed with its reason. The claim-check found wrong code across sections, so the doc is `stale` with a banner naming §4, §5 and the allocations. Its As Built opens with "Do not follow" and has 6 rows: SAF v1.3.4 in O-Orbit (the doc says 1.3.5), elevation-major VBAP tables, O-GrainScatter's self-contained route, the SAF example modules that were never built, the JUCE pin, and the licences.
- spatial-audio-per-grain-spatialization: the SOFA reader's GPLv2 verdict and the SAF licence line now link lic-saf-module-licences. The LGPL "commercial plugins" and GPLv3 "commercial plugin" advice was removed or replaced with lic-permitted-dependencies. §4.4 and §4.5 were corrected under three Corrected callouts, and the doc is `as-built-noted` with an 11-row As Built.
- spatial-granular-synthesis-research: `as-built-noted`, banner, and a 9-row As Built that maps each §15 recommendation to what O-GrainScatter 3.6.0 shipped: an equal-power stereo pan when Spatial Mode is Off, per-grain HOA3 rather than parallel streams, one binaural decode without MagLS, no speaker decode, the Scatter and Trajectory modes, no per-grain filter, the distance model, Doppler, and 64 grains measured at 5.9 % of one core.

## Task Commits

1. **Task 1: spatial-audio-plugins-market-research (tracer)** - `9f7ebc21` (docs)
2. **Task 2a: saf-juce-integration-guide** - `59a37714` (docs)
3. **Task 2b: spatial-audio-per-grain-spatialization** - `73dc027e` (docs)
4. **Task 3: spatial-granular-synthesis-research** - `f95a7f68` (docs)
5. **Plan close: FACT-CLASS.tsv + link-requests-4b.md** - `109d2f19` (docs)

**Plan metadata:** recorded in the SUMMARY commit that follows.

Tracer gate (Task 1): after commit `9f7ebc21`, `29-gate.py --plan 29-17 --only research/spatial-audio-plugins-market-research.md` was re-run and exited 0, so the plan went on to the other three docs.

## P5 claim-check record (saf-juce-integration-guide, the one doc proposed current)

| Item | Result |
|---|---|
| P4 lint | start: warn never-verified, warn setlatency-outside-processor (fence near the SPARTA "Pattern 1"), info setlatency (§3 Approach 2); close: warn never-verified only (true signal on a stale doc, D-14) |
| JUCE symbols (8.0.15) | `AudioBuffer`, `MidiBuffer`, `AudioProcessor`, `AudioChannelSet::stereo`, `getAmbisonicOrder`, `dsp::Convolution` (with `Stereo`, `Trim`, `Normalise`), `dsp::ProcessSpec`, `dsp::AudioBlock`, `dsp::ProcessContextReplacing`: all exist. No rt- trap beyond the suppressed latency call |
| SAF API (vendored submodule `plugins/O-Orbit/libs/SAF`, v1.3.4) | `ambi_enc_*` and `binauraliser_*` signatures match `examples/include/*.h`. Defects: `binauraliser.h` describes "Convolves input audio (up to 64 channels) with interpolated HRTFs", so it is a source binauraliser and `ambi_bin.h` is the ambisonics decoder. `saf_vbap.h` documents `idx3d = elevIndex * N_azi + aziIndex`, against the doc's `azIdx * 181 + elIdx`. `saf_sh.c` `getSHreal_recur` uses stack arrays only for `N<=10 && nDirs == 1` and calls `malloc1d` otherwise, which contradicts the doc's "do NOT allocate memory at runtime" |
| C++ in fences | `float grainMono[numSamples]` (a variable-length array, not standard C++, stack-sized per block) in §3 and §4; `juce::AudioBuffer<float> tempMono (1, numSamples)` built inside `process()` in §7 |
| Versions / paths | header JUCE 8.0.4 (historical); layout line fixed to the pin file; SAF "1.3.5" against the repo's v1.3.4 submodule (upstream not re-fetched, D-11), recorded in As Built |
| Verdict | wrong across §3-§7: `stale` (D-12), body not rewritten, no stamp |

## Table A: Audit-row re-verification

| Doc | Audit row (AUDIT-2026-11-17) | Token / hits at start | Verdict |
|---|---|---|---|
| saf-juce-integration-guide | :39 pre-AGPL framing :58 | `For a commercial plugin` 1 | confirmed; replaced by hub links |
| saf-juce-integration-guide | :39 pre-AGPL framing :169 | `Do NOT enable these unless your plugin is GPLv2` 1 | confirmed; comment now names lic-saf-module-licences |
| saf-juce-integration-guide | :39 `saf_sofa_reader` ISC at :53 | `saf_sofa_reader (optional) \| ISC` 1 | changed: ISC is right (hub, read from the header), but the spoke no longer states it (D-34) |
| spatial-audio-per-grain-spatialization | :39 `saf_sofa_reader` GPLv2 at :570 | `saf_sofa_reader` optional module, GPLv2 1 | confirmed wrong (hub: ISC); verdict replaced by the hub link |
| spatial-audio-per-grain-spatialization | :39 licensing :996-1123 | `GPLv2 (optional modules with SOFA reader)` 1, `commercial plugin` 2 | confirmed; SAF line linked, two commercial-use clauses removed or linked; IEM / 3DTI / SSR "License: GPLv3" facts kept |
| spatial-audio-per-grain-spatialization | :45 recommends SAF; GrainScatter ships in-tree HOA + `dsp/BinauralDecoder.h` | `BEST CHOICE for per-grain` 1 | confirmed (`plugins/O-GrainScatter/CMakeLists.txt` has no SAF entry); banner + As Built |
| spatial-granular-synthesis-research | :45 :881 not reconciled with GrainScatter 3.6.0 | `Architecture Recommendations for a JUCE Spatial Granular Plugin` 1 | confirmed; As Built maps §15 to 3.6.0 |
| spatial-audio-plugins-market-research | :39 licensing advice :224 | `GPLv3 license restricts commercial use` 1 | confirmed; clause deleted, lic- link added |
| spatial-audio-plugins-market-research | :65 market snapshot (2026-02) | `Research date: February 2026` 1 | confirmed; snapshot as of 2026-02 |

## Table B: Snippet compile record (D-03)

Harness: `29-17-harness/` in the session scratchpad. Plain clang, JUCE unity objects for juce_core, juce_events, juce_data_structures, juce_audio_basics, juce_audio_formats and juce_dsp, built from `~/JUCE` 8.0.15. Nothing from the harness is committed.

| Doc | Locating token | Fix type | Record |
|---|---|---|---|
| spatial-audio-per-grain-spatialization §4.4 | `void updateDistanceFilter(` | in place | compiled (8.0.15, 2026-11-18). Run: order 2 after 200 updates. Negative control: the original line `*coeffs = *...makeHighShelf(` fails to compile with "indirection requires pointer operand" |
| spatial-audio-per-grain-spatialization §4.5 | `class ProximityEffect {` | in place (prepare() added for the seed) | compiled (8.0.15, 2026-11-18). Run: order 2 after prepare and after 200 update+process blocks; a counting `operator new` saw 0 allocations across both snippets' update and process calls (recorded here, not claimed as "RT-safe" in the doc) |

The SAF guide's code was not corrected. It is stale, and D-25 limits a non-current body to Category 1 fixes, fact rows and pointer lines; its only pattern finding was the suppressed false warn.

## Table C: Finding dispositions (D-05, D-07)

| Doc | Finding at start | Disposition |
|---|---|---|
| saf-juce-integration-guide | warn setlatency-outside-processor (SPARTA Pattern 1 fence) | suppressed: `setLatencySamples` is called inside the processor's own `prepareToPlay` override (27 WR-01 false warn) |
| saf-juce-integration-guide | info setlatency-outside-processor (§3 Approach 2 fence) | info, reviewed (same call in `prepareToPlay`, caveat nearby) |
| saf-juce-integration-guide | warn never-verified | kept: true signal on a stale doc (D-14) |
| spatial-audio-per-grain-spatialization | warn coeffs-make-rt x3 (§4.4, §4.5 twice) | fixed in place (ArrayCoefficients) |
| spatial-audio-per-grain-spatialization | warn iir-default-ctor (`shelfFilter` declaration) | fixed in place (seeded before prepare()); now info, reviewed (caveat nearby: the seeding comment) |
| spatial-audio-per-grain-spatialization | warn never-verified | kept: as-built-noted, not claim-checked |
| spatial-audio-plugins-market-research | warn never-verified | kept: snapshot (exempt from staleness) |
| spatial-granular-synthesis-research | warn never-verified | kept: as-built-noted, not claim-checked |

## Table D: Fact classification (D-33)

| Path | Line (8f348be1) | Col | Type | Match | Class | Action |
|---|---|---|---|---|---|---|
| `research/saf-juce-integration-guide.md` | 19 | 19 | juce-version | `8.0.4` | historical | kept byte-identical: research-date header (Research Date 2026-02-08, JUCE 8.0.4 at the time); the doc is stale and not stamped; As Built row 'JUCE version' states the pin is 8.0.15 (.github/juce-version.txt) |
| `research/saf-juce-integration-guide.md` | 126 | 39 | juce-version | `8.0.4` | instruction | rewritten: the §2 layout line now reads 'JUCE at the version in .github/juce-version.txt' instead of a literal version |
| `research/spatial-audio-per-grain-spatialization.md` | 1120 | 80 | plugin-count | `19 plugins` | historical | kept byte-identical: SPARTA's plugin count at research time (2026-02), an external product fact, not a suite count; the doc is as-built-noted and not stamped; the SAF licence verdict in the same row is answered by the lic-saf-module-licences line added under the table |

Counts: historical 2, instruction 1; total 3. SC2 check: `git diff 8f348be1 -- <the four docs> | grep '^-.*8\.0\.4'` lists one line, the SAF guide's layout line, classed instruction.

## Table E: D-08 scan (gate SCAN lines)

| Rule | grep | lint | suppressed | unexplained | Explanation |
|---|---|---|---|---|---|
| setlatency-outside-processor | 2 | 1 (info) | 1 | - | both calls sit in a processor's `prepareToPlay` |
| iir-default-ctor | 1 | 1 (info) | 0 | - | the corrected, seeded `shelfFilter` member |
| coeffs-make-rt | 4 | 0 | 0 | per-grain :743, :770, :780, :785 | the grep token `Coefficients[^:]{0,20}::make` also matches `ArrayCoefficients<float>::make*`, the hub's Right form, which the lint rule excludes; the four hits are the corrected calls |
| latency-override, latency-int-cast, drywet-default-ctor, stock-synthesiser, oversampler-no-chunk | 0 | 0 | 0 | - | - |

## Table F: Status vs manifest

| Doc | Proposed | Actual | Note |
|---|---|---|---|
| saf-juce-integration-guide | current | stale | gate NOTE status-changed. The P5 claim-check found wrong code across §3-§7 (see the claim-check record). D-12 makes such a doc stale with a banner naming the sections instead of rewriting it. No stamp |
| spatial-audio-per-grain-spatialization | as-built-noted | as-built-noted | matches |
| spatial-audio-plugins-market-research | snapshot | snapshot | matches |
| spatial-granular-synthesis-research | as-built-noted | as-built-noted | matches |

Frontmatter edits were line-level inserts: `summary`, `stages`, `agents`, `status`, `stale_reason`, and `plugins` (O-GrainScatter on the two granular docs; O-Orbit and O-GrainScatter on the SAF guide). The market snapshot has no `plugins` line, because it is about the market, not one plugin. `created` was unchanged in all four.

## Table G: Audit misses (D-12, claim-check findings the audit did not list)

| Doc | Finding | Action |
|---|---|---|
| saf-juce-integration-guide §4 | Approach 1 and "Practical Integration" feed the 16 SH channels to `binauraliser`, which spatialises each input as a point source; SAF's ambisonics-to-binaural decoder is `ambi_bin` | Do-not-follow line + stale banner |
| saf-juce-integration-guide §5 | `VBAPPanner::getGains` indexes `azIdx * 181 + elIdx`; SAF's table is elevation-major with `N_azi` 361 at 1° (`saf_vbap.h`; O-Orbit's `VBAPRenderer.cpp` reads it that way) | Do-not-follow line |
| saf-juce-integration-guide §3 | "Memory Management" says `getSHreal_recur` never allocates; it allocates unless called for one direction at order 10 or below | Do-not-follow line |
| saf-juce-integration-guide §3, §4, §7 | `float grainMono[numSamples]` per grain in processBlock; `AudioBuffer` built inside the §7 decoder's `process()` | Do-not-follow line |
| saf-juce-integration-guide header, §1 | SAF "1.3.5" against the repo's v1.3.4 submodule | As Built row (upstream not re-fetched) |
| spatial-audio-per-grain-spatialization §4.4 | `*coeffs = *...` on a `Coefficients&` did not compile | fixed with the Category 1 correction |
| spatial-audio-per-grain-spatialization §6.2, §6.3 | LGPL "commercial plugins" and GPLv3 "commercial plugin" advice (inside the audited range but not named) | removed / linked |
| spatial-audio-plugins-market-research §3 | 3DTI "GPL license limits commercial redistribution" (a second instance of the :224 advice) | deleted |

## Table H: Memory-vs-source disagreements and open plugin defects

| Item | Source of truth | Note |
|---|---|---|
| none found in this cluster's memory slugs | n/a | no memory slug was cited or contradicted |
| O-Orbit `rt-iir-default-ctor` row (open in the RT hub) | `plugins/O-Orbit/Source/DSP/DistanceModel.h` | already listed by 29-16; still open for /improve |
| SAF guide's "Every SPARTA plugin" create-in-`prepareToPlay` pattern | SPARTA source not read (external, D-11) | `ambi_enc_create` on every `prepareToPlay` with no guard leaks a handle if the host prepares twice; not written into the doc beyond the stale banner, no suite plugin uses SAF example modules |

## Table I: Link requests

1 request in `link-requests-4b.md`: spatial-granular-synthesis-research §15.D → the Phase 30 generative spatial trajectories doc (PROM-05), a See-also link. That doc is not the as-built home: O-GrainScatter's trajectories are recorded in this doc's own As Built, and the Phase 30 grain-engine doc does not cover O-GrainScatter, which is not a module consumer. Links written directly: lic-saf-module-licences (both SAF spokes and the market doc), lic-agpl-position (SAF guide), lic-permitted-dependencies (per-grain, market), rt-coeffs-make-rt and rt-iir-default-ctor (per-grain callouts), and the same-plan link spatial-granular → per-grain `#as-built`.

## Table J: Traps written or not written

| Trap | Doc | Form | Written |
|---|---|---|---|
| rt-coeffs-make-rt | per-grain §4.4, §4.5 | Corrected callouts + in-place fix | yes |
| rt-iir-default-ctor | per-grain §4.5 | Corrected callout + seed before prepare() | yes |
| ambi_bin vs binauraliser; VBAP table order | saf-juce-integration-guide | Do-not-follow line in As Built (no hub home; D-25 forbids a body rewrite of a stale doc) | yes, as As Built text, not a D-30 trap entry |
| Logic surround / device order (D-29) | none of this cluster's docs discuss Logic or speaker output formats | n/a | not applicable |

## Files Created/Modified

- `research/spatial-audio-plugins-market-research.md` - frontmatter, snapshot banner, two licence clauses removed, hub-link sentence, minimal As Built
- `research/saf-juce-integration-guide.md` - frontmatter (stale), banner, hub-linked licence paragraph, CMake comments, §7 licence row, pin-file layout line, suppression, As Built
- `research/spatial-audio-per-grain-spatialization.md` - frontmatter, banner, licence lines, §4.4 / §4.5 corrected code with callouts, As Built
- `research/spatial-granular-synthesis-research.md` - frontmatter, banner, As Built
- `.planning/phases/29-correction-pass-by-cluster/29-17-FACT-CLASS.tsv` - 3 rows
- `.planning/phases/29-correction-pass-by-cluster/link-requests-4b.md` - 1 request

## Decisions Made

See key-decisions in the frontmatter.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] SAF guide demoted to stale instead of stamped current**
- **Found during:** Task 2 (P5 claim-check)
- **Issue:** the plan expected `status: current` and a stamp. The claim-check found wrong code across §3-§7 (table G).
- **Fix:** D-12: status `stale`, banner and `stale_reason` naming the sections, a Do-not-follow line in As Built; body not rewritten, no stamp; the header JUCE 8.0.4 hit classed historical because the doc is unstamped.
- **Files modified:** research/saf-juce-integration-guide.md
- **Verification:** gate PASS with `NOTE status-changed ... current -> stale`
- **Committed in:** 59a37714

**2. [Rule 1 - Bug] per-grain §4.4 snippet did not compile**
- **Found during:** Task 2 (compile record)
- **Issue:** `*coeffs = *...makeHighShelf(...)` on a `Coefficients&` is a compile error.
- **Fix:** the Category 1 correction (assign the `ArrayCoefficients` result through `Coefficients::operator=`) fixes it; the callout says so.
- **Committed in:** 73dc027e

---

**Total deviations:** 2 auto-fixed (Rule 1)
**Impact on plan:** all within the four owned docs; no file outside the manifest touched.

## Issues Encountered

None.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- Cluster 4b is gated: `29-gate.py --plan 29-17` prints `SUMMARY plan=29-17 docs=4 fails=0` (one NOTE, status-changed on the SAF guide).
- For 29-24: 1 link request (Phase 30 PROM-05 See-also). The SAF guide's stale status differs from the manifest's proposal; table F explains it.
- If the SAF guide is wanted as current later, its §3-§7 code needs a rewrite against the SAF v1.3.4 headers (`ambi_bin` for decoding, elevation-major table lookup, pre-allocated grain buffers). That is new work, not a correction.

---
*Phase: 29-correction-pass-by-cluster*
*Completed: 2026-11-18*

## Self-Check: PASSED

- FOUND: the four research docs, `29-17-FACT-CLASS.tsv`, `link-requests-4b.md`
- FOUND commits: 9f7ebc21, 59a37714, 73dc027e, f95a7f68, 109d2f19 (all ancestors of HEAD)
- Acceptance: snapshot banner 1, market `agpl-licensing-dependencies.md#lic-` 2, `#lic-saf-module-licences)` 3 / 4, `saf_sofa_reader.*ISC` 0, `saf_sofa_reader.*GPL` 0; gate `SUMMARY plan=29-17 docs=4 fails=0`
