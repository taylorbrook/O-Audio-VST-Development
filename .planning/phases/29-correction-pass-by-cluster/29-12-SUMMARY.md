---
phase: 29-correction-pass-by-cluster
plan: 12
subsystem: research-corpus
tags: [research, o-bells, o-wind, o-reed, modal-synthesis, waveguide, claim-check, frontmatter, as-built, juce-8.0.15]

requires:
  - phase: 29-01
    provides: "29-MANIFEST.md ownership, 29-FACT-HITS.tsv, 29-gate.py"
  - phase: 28-hub-docs
    provides: "rt-oversampler-no-chunk, rt-iir-default-ctor, rt-coeffs-make-rt anchors"
provides:
  - "idiophone-partial-models, modal-synthesis-bells-academic-research, multi-stage-decay-envelopes-comparison, flute-physical-modeling-synthesis, physical-modeling-research-agent-3: current, stamped 2026-11-18 / 8.0.15 after the bounded claim-check"
  - "reed-physical-modeling-dsp: claim-check moved it to as-built-noted (it is the O-Reed design plan); banner, stale_reason and a 15-row As Built against O-Reed 1.7.1"
  - "physical-modeling-research-agent-3 A.1 delay line: negative read position fixed (compiled and value-tested in a scratch harness)"
  - "29-12-FACT-CLASS.tsv (6 rows) and link-requests-2e.md (4 requests)"
affects: [29-24, phase-33]

actuals:
  tokens: 2700
  tasks: 3
  commits: 7
plan_head_before: fb8d5601bb41adf75b574321beee74c53d6ca71a
plan_head_after: 6e24293b6cfbfd9e6429bca8f3510716c00dc152

tech-stack:
  added: []
  patterns:
    - "A theory doc whose plan section names a plugin stays current with one dated pre-build line stating what shipped; a doc that is the plugin's design plan throughout (title, design philosophy, recommended architecture, roadmap) becomes as-built-noted"
    - "A non-JUCE snippet bug found in a current doc is fixed in place, compiled and value-tested in the scratchpad, and noted in a plain 'Corrected <date>:' sentence after the fence, because the G6 callout form only admits hub anchors"

key-files:
  created:
    - .planning/phases/29-correction-pass-by-cluster/29-12-FACT-CLASS.tsv
    - .planning/phases/29-correction-pass-by-cluster/link-requests-2e.md
  modified:
    - research/idiophone-partial-models.md
    - research/modal-synthesis-bells-academic-research.md
    - research/multi-stage-decay-envelopes-comparison.md
    - research/flute-physical-modeling-synthesis.md
    - research/reed-physical-modeling-dsp.md
    - research/physical-modeling-research-agent-3-physical-modelling-optimization.md

key-decisions:
  - "reed-physical-modeling-dsp ends as-built-noted, not current: it is the O-Reed Stage 0 design plan (a 'For O-Reed' recommendation in most sections, §6.2 recommended architecture, §8 roadmap), and O-Reed 1.7.1 diverges on the bore, tone holes, morphing and CC mapping"
  - "The other five docs stay current: each plugin-facing passage is either confirmed against source (idiophone tables = BellVoice.h byte for byte) or dated with one pre-build line (decay-envelope recommendations, flute Appendix A)"
  - "The A.1 delay-line read bug in the optimisation doc was fixed, not just reported: (int) truncation toward zero gave a negative fraction and extrapolated on every read whose delay exceeded the write index (227 mismatches against a non-linear test signal; 0 after the fix)"
  - "No ADSR trap entry: the decay-envelope doc makes no statement about juce::ADSR (its ADSR mentions describe Kontakt, Pigments and Pianoteq), so P7's condition is not met"
  - "The planned see-also to a Phase 31 double-reed doc has no target: Phase 31 (DSP-01..DSP-09) scopes none and O-Bassoon has no research doc; filed as a conditional link request"

patterns-established:
  - "plugins: on a general theory doc is filled when the plugin's own CHANGELOG or improvement doc cites it as a source (O-Bells CHANGELOG cites the bells doc; O-Bells multi-stage-decay-v1.2.0 cites the decay doc)"

requirements-completed: [FIX-02, STAT-03]

coverage:
  - id: D1
    description: "Five physical-modelling theory docs claim-checked (D-11 items 1, 3, 4 and JUCE-symbol check) and stamped current at 8.0.15"
    requirement: STAT-03
    verification:
      - kind: other
        ref: "python3 .planning/phases/29-correction-pass-by-cluster/29-gate.py --plan 29-12 (G1-G3, G5): SUMMARY plan=29-12 docs=6 fails=0"
        status: pass
    human_judgment: false
  - id: D2
    description: "reed-physical-modeling-dsp as-built-noted with banner, stale_reason and a 15-row As Built"
    requirement: STAT-03
    verification:
      - kind: other
        ref: "29-gate.py --plan 29-12 (G4) and grep -c '^## As Built$' research/reed-physical-modeling-dsp.md (1)"
        status: pass
    human_judgment: false
  - id: D3
    description: "All 6 fact-hit rows for the cluster classified (5 current claim, 1 historical)"
    requirement: FIX-02
    verification:
      - kind: other
        ref: "29-gate.py --plan 29-12 (G10); git diff 8f348be1 over the six docs removes only the five stamped juce_version lines"
        status: pass
    human_judgment: false
  - id: D4
    description: "A.1 delay-line correction is right"
    verification:
      - kind: other
        ref: "scratchpad 29-12-harness/delay_q.cpp (clang++ -std=c++17): corrected 0 mismatches, original 227"
        status: pass
    human_judgment: false
  - id: D5
    description: "The dated pre-build lines and the reed As Built rows describe O-Bells 4.9.4, O-Wind 1.22.2 and O-Reed 1.7.1 fairly"
    verification: []
    human_judgment: true
    rationale: "Whether each divergence sentence is fair to the shipped plugin is a reader judgment; rows were sourced from CMake, CHANGELOG and source greps"

duration: 7min
completed: 2026-11-18
status: complete
---

# Phase 29 Plan 12: Cluster 2e (physical-modelling theory) Summary

**Five of the six theory docs passed the bounded claim-check and are now current, stamped 2026-11-18 / 8.0.15. The idiophone tables match O-Bells `BellVoice.h` exactly. The decay-envelope doc's O-Bells 1.1.1 list and its enhancement list are dated against O-Bells 4.9.4. The flute doc's Appendix A is marked pre-build against O-Wind 1.22.2, which has Thiran bore delays, no tone holes, 2x oversampling and eight instrument models. The optimisation doc's A.1 delay line extrapolated on wrapped reads; it now interpolates (compiled and tested). The reed DSP doc turned out to be the O-Reed design plan, so it is now as-built-noted, with a 15-row As Built against O-Reed 1.7.1.**

## Performance

- **Duration:** 7 min
- **Started:** 2026-11-19T01:20:56Z
- **Completed:** 2026-11-19T01:28:01Z
- **Tasks:** 3
- **Files modified:** 8 (6 docs, 2 new phase files)

## Accomplishments

- `idiophone-partial-models`: `plugins: [O-Bells]`, `status: current`, stamp. The O-Bells plan path is now repo-rooted (`plugins/O-Bells/improvements/...`).
- `modal-synthesis-bells-academic-research`: `plugins: [O-Bells]`, `status: current`, stamp (frontmatter only).
- `multi-stage-decay-envelopes-comparison`: `plugins`, status and stamp. Three dated lines added: the product list as of 2026-02, the O-Bells 1.1.1 list placed against 4.9.4, and the recommendations marked pre-build for 1.2.0 (what shipped, what did not).
- `flute-physical-modeling-synthesis`: `plugins: [O-Wind]`, status and stamp, plus one dated pre-build line under Appendix A.
- `reed-physical-modeling-dsp`: `plugins: [O-Reed]`, `status: as-built-noted`, `stale_reason`, banner and a 15-row As Built. Not stamped (D-14).
- `physical-modeling-research-agent-3`: status and stamp. A.1 delay-line fix, §3 product details dated 2026-01, and the rt-oversampler-no-chunk rule linked under the §1.4 oversampling recommendation.
- Plan gate: `SUMMARY plan=29-12 docs=6 fails=0`, exit 0, one NOTE (the reed status change, table F).

## Task Commits

1. **Task 1: idiophone-partial-models end to end** - `4a44cf1a` (docs). Tracer gate: auto mode off, `human_verify_mode` unset (default end-of-phase), automated-only verify. The gate re-ran (`SUMMARY plan=29-12 docs=1 fails=0`) and execution continued.
2. **Task 2:** modal-synthesis-bells-academic-research `345bccb0` (frontmatter batch, one doc); multi-stage-decay-envelopes-comparison `b1085c61`; flute-physical-modeling-synthesis `92f3eb9e` (docs)
3. **Task 3:** reed-physical-modeling-dsp `fa50781b`; physical-modeling-research-agent-3 `6be14a88`; plan close (class TSV, link requests) `6e24293b` (docs)

Every commit's `git show --stat` names only 29-12 manifest files or this plan's phase files.

## P5 claim-check record per doc

| Doc | (1) Lint dispositions | (2) JUCE fences / symbols | (3) Paths, versions, pins, counts | (4) Plugin statements |
|---|---|---|---|---|
| idiophone-partial-models | 2 staleness warns, fixed by stamp | none (no code fences) | `improvements/preset-differentiation-v4.6-v4.8.md` did not resolve from the repo root; fixed to `plugins/O-Bells/...` (exists). `modal-synthesis-bells-academic-research.md` exists, and its "1 : 2.76 : 5.40 : 8.93" BAR series is at §5.3 | O-Bells 4.7.0 `partialModel` (CHANGELOG 4.7.0). The ratio and amplitude tables equal `BellVoice.h` `modelRatios` / `modelAmplitudes`. Slot 1 = prime in every model. Σ 1/(p+1) = 2.718 (`MODEL_AMPLITUDE_SCALES` comment). 0.45·fs cull = `MODEL_NYQUIST_GUARD`. Classic tops out at 9.5x = `gamelanRatios`. All confirmed |
| modal-synthesis-bells-academic-research | 2 staleness warns, fixed | fences are formulas and plain C++ (`exp`, `lerp`); no JUCE call | none in the doc | none in the doc. O-Bells CHANGELOG 2.2.1 cites it as a source (basis for `plugins:`) |
| multi-stage-decay-envelopes-comparison | 2 staleness warns, fixed | no code fences. No `juce::ADSR` statement: the "ADSR" mentions describe Kontakt, Pigments and Pianoteq | none | "Current O-Bells (v1.1.1)": `DECAY_MULTIPLIERS`, materials 1.0/1.4/2.5/5.0 and `decayShape` confirmed at tag `O-Bells-v1.1.1`. Dated against 4.9.4: Decay Shape removed in 1.2.0, materials now Bronze/Brass/Steel/Aluminum/Cast Iron. Recommendations: Strike Time, Brilliance, Body Time and Hum Sustain added in commit `72838520` (1.2.0); Material choice; partial count fixed at 8; note-off release set by Damping (CHANGELOG 4.7.0 / 4.8.0) |
| flute-physical-modeling-synthesis | 2 staleness warns, fixed | no JUCE calls in fences | none | "For the O-Wind plugin…", §12 and Appendix A are pre-build. O-Wind 1.22.2 keeps the Verge `tanh` jet (`JetNonlinearity.h`). It has Thiran bore delays (`BoreWaveguide.h`), no tone-hole DSP (`toneHoleToggle` is a no-op, CHANGELOG 1.18.0), 2x oversampling on every voice (`FluteSynthVoice.cpp`), 8 voices and 8 instrument models (`InstrumentPresets.h` `allPresets`). One dated line added |
| reed-physical-modeling-dsp | 2 staleness warns, left: true signals on an unstamped as-built-noted doc (D-14); G2 allows them | no JUCE calls in fences | none | Statements are about O-Reed (checked against source, see As Built), O-Bowed ("presets are starting points" philosophy, consistent with O-Bowed's general-purpose engine) and O-FreeReed (not in PLUGINS.md: never built). Outcome: as-built-noted (table F) |
| physical-modeling-research-agent-3 | 2 staleness warns, fixed | fences use SSE intrinsics and std only. Prose "JUCE SIMD wrappers" → `juce::dsp::SIMDRegister` exists (`juce_dsp/containers/juce_SIMDRegister.h`) | none | none |

## Table A: Audit-row re-verification

Located at plan start (`fb8d5601`).

| Doc | Audit row | Token / hits | Verdict |
|---|---|---|---|
| idiophone-partial-models | Current (skimmed) | n/a | confirmed current after the full claim-check. One audit miss: a path that did not resolve from the repo root (table G) |
| idiophone-partial-models | CL "valid but post-regen" (unindexed) | `research/idiophone-partial-models.md` in `.claude/resource-index.json`: 1 | changed: it is indexed at HEAD (a later regeneration picked it up) |
| modal-synthesis-bells-academic-research | Current (skimmed) | n/a | confirmed |
| multi-stage-decay-envelopes-comparison | Current (skimmed) | n/a | confirmed current, with three dating lines (table G) |
| flute-physical-modeling-synthesis | Current (skimmed) | n/a | confirmed current, with the Appendix A dating line (table G) |
| reed-physical-modeling-dsp | Current (skimmed) | n/a | refuted by the full claim-check: it is the O-Reed design plan, and O-Reed shipped differently (table F) |
| physical-modeling-research-agent-3 | Current (skimmed) | n/a | confirmed current after fixing the A.1 snippet bug (table G) |

## Table B: Snippet compile record (D-03)

No cluster 2e doc calls a JUCE API in a code fence, so no JUCE harness was needed. The one snippet fix was compiled with plain `clang++ -std=c++17` (no JUCE) in the session scratchpad (`29-12-harness/`; not committed).

| Doc | Locating token | Fix type | Record |
|---|---|---|---|
| physical-modeling-research-agent-3 (A.1) | `readPos += (float) buffer.size();` | in place | compiled (clang++, no JUCE, 2026-11-18). Value test: the class is written with `(n·n) mod 97` and read at delays 1, 2.5, 5.5, 9.25 and 15 against exact interpolation. Corrected: 0 mismatches. Original: 227 mismatches (a linear ramp hides the bug, because extrapolating along a ramp gives the right answer) |

No `> **Corrected` callout: G6 only admits hub anchors (`rt-` / `lic-` / `host-`), and no hub entry covers this bug. A plain "Corrected 2026-11-18: …" sentence follows the fence instead.

## Table C: Finding dispositions (D-05, D-07)

| Doc | Line | Rule | Severity | Disposition |
|---|---|---|---|---|
| idiophone-partial-models | 1, 4 | never-verified, juce-version-stale | warn | fixed: stamped 2026-11-18 / 8.0.15 |
| modal-synthesis-bells-academic-research | 4, 5 | age-stale, juce-version-stale | warn | fixed: stamped |
| multi-stage-decay-envelopes-comparison | 4, 5 | age-stale, juce-version-stale | warn | fixed: stamped |
| flute-physical-modeling-synthesis | 1, 4 | never-verified, juce-version-stale | warn | fixed: stamped |
| physical-modeling-research-agent-3 | 4, 5 | age-stale, juce-version-stale | warn | fixed: stamped |
| reed-physical-modeling-dsp | 1, 4 | never-verified, juce-version-stale | warn | left: true signals on an unstamped as-built-noted doc (D-14); G2 allows them |

No pattern-rule findings at any severity, at start or at close. Info, reviewed: none. Lint at close over the six docs: 0 error, 2 warn (the reed doc's staleness), 0 suppressions.

## Table D: Fact classification (D-33)

| Path | Line (8f348be1) | Col | Type | Match | Class | Action |
|---|---|---|---|---|---|---|
| `research/idiophone-partial-models.md` | 4 | 16 | juce-version-frontmatter | `8.0.14` | current claim | fixed: the doc passed the claim-check and verify-freshness.py stamped juce_version "8.0.15" with last_verified 2026-11-18 (the pin in .github/juce-version.txt, as of fb8d5601) |
| `research/modal-synthesis-bells-academic-research.md` | 5 | 16 | juce-version-frontmatter | `8.0.4` | current claim | fixed: the doc passed the claim-check and verify-freshness.py stamped juce_version "8.0.15" with last_verified 2026-11-18 (the pin in .github/juce-version.txt, as of fb8d5601) |
| `research/multi-stage-decay-envelopes-comparison.md` | 5 | 16 | juce-version-frontmatter | `8.0.4` | current claim | fixed: the doc passed the claim-check and verify-freshness.py stamped juce_version "8.0.15" with last_verified 2026-11-18 (the pin in .github/juce-version.txt, as of fb8d5601) |
| `research/flute-physical-modeling-synthesis.md` | 4 | 16 | juce-version-frontmatter | `8.0.4` | current claim | fixed: the doc passed the claim-check and verify-freshness.py stamped juce_version "8.0.15" with last_verified 2026-11-18 (the pin in .github/juce-version.txt, as of fb8d5601) |
| `research/reed-physical-modeling-dsp.md` | 4 | 16 | juce-version-frontmatter | `8.0.4` | historical | kept: the claim-check moved the doc to as-built-noted, so it is not stamped (D-14) and the frontmatter keeps the JUCE version it was written against; the line is byte-identical |
| `research/physical-modeling-research-agent-3-physical-modelling-optimization.md` | 5 | 16 | juce-version-frontmatter | `8.0.4` | current claim | fixed: the doc passed the claim-check and verify-freshness.py stamped juce_version "8.0.15" with last_verified 2026-11-18 (the pin in .github/juce-version.txt, as of fb8d5601) |

Counts: current claim 5, historical 1; total 6. Over the six docs, the only `-...8.0.x` lines in `git diff 8f348be1` are the five current-claim frontmatter rows (four `8.0.4`, one `8.0.14`).

## Table E: D-08 scan (gate SCAN lines)

```
SCAN latency-override grep=0 lint=0 suppressed=0 unexplained=-
SCAN setlatency-outside-processor grep=0 lint=0 suppressed=0 unexplained=-
SCAN latency-int-cast grep=0 lint=0 suppressed=0 unexplained=-
SCAN drywet-default-ctor grep=0 lint=0 suppressed=0 unexplained=-
SCAN iir-default-ctor grep=0 lint=0 suppressed=0 unexplained=-
SCAN coeffs-make-rt grep=0 lint=0 suppressed=0 unexplained=-
SCAN stock-synthesiser grep=1 lint=0 suppressed=0 unexplained=research/reed-physical-modeling-dsp.md:1055
SCAN oversampler-no-chunk grep=6 lint=0 suppressed=0 unexplained=research/flute-physical-modeling-synthesis.md:802,research/physical-modeling-research-agent-3-physical-modelling-optimization.md:107,research/physical-modeling-research-agent-3-physical-modelling-optimization.md:111,research/physical-modeling-research-agent-3-physical-modelling-optimization.md:117,research/reed-physical-modeling-dsp.md:884,research/reed-physical-modeling-dsp.md:1054
```

None of the unexplained hits is a missed finding:

- stock-synthesiser, reed :1055: the As Built §6.5 row names `MPESynthesiser`. MPE synths use a different class, and the rt-stock-synthesiser hub says they are not rows.
- oversampler-no-chunk: flute :802 and agent-3 :107 are section headings ("Oversampling Requirements" / "Oversampling Considerations"). Agent-3 :111 and :117 are bold labels ("When Oversampling is Necessary:", "Oversampling Costs:"). Reed :884 is the bold label "Oversampling is recommended (2x) for:". Reed :1054 is the As Built §6.3 row (the Oversampling parameter). None is a `processSamplesUp` call or a backticked `dsp::Oversampling` recommendation. The agent-3 §1.4 recommendation now carries the chunk rule and the hub link; the reed row carries the rt-oversampler-no-chunk Open item.

## Table F: Status vs manifest

| Doc | Proposed | Actual | Note |
|---|---|---|---|
| idiophone-partial-models | current | current | matches; stamped |
| modal-synthesis-bells-academic-research | current | current | matches; stamped |
| multi-stage-decay-envelopes-comparison | current | current | matches; stamped |
| flute-physical-modeling-synthesis | current | current | matches; stamped |
| reed-physical-modeling-dsp | current | **as-built-noted** | The claim-check found the doc is the O-Reed Stage 0 design plan, not a neutral theory reference. Its title is "O-Reed: …", it opens with O-Reed's design philosophy, it gives a "For O-Reed" recommendation in most sections, and §6.2 / §6.5 / §8 are the recommended architecture and implementation roadmap. O-Reed 1.7.1 diverges on the bore (Strategy C over 2 segments, not B first; no 5-value profile), the tone holes (one lumped scatter, no per-hole opening), morphing (a 21-entry preset menu, no crossfade), CC breath mapping (none) and oversampling (4x offered). D-17 row 1 → as-built-noted with a banner and As Built; the body is not rewritten (D-12, D-25). Gate printed `NOTE status-changed ... current -> as-built-noted` |
| physical-modeling-research-agent-3 | current | current | matches; stamped |

Frontmatter deletions: each of the five stamped docs rewrites `juce_version` (and `last_verified` where it existed) via verify-freshness.py. All other frontmatter edits are inserts. The reed doc's diff has 0 deletions.

## Table G: Audit misses (D-12, claim-check findings in docs the audit called current)

| Doc | Finding | Action |
|---|---|---|
| idiophone-partial-models | `improvements/preset-differentiation-v4.6-v4.8.md` resolves from neither the repo root nor `research/` | made repo-rooted: `plugins/O-Bells/improvements/preset-differentiation-v4.6-v4.8.md` |
| multi-stage-decay-envelopes-comparison | "Current O-Bells (v1.1.1) implements this via…" reads as current: Decay Shape was removed in 1.2.0 and the material set changed. The "Recommendations for O-Bells Enhancement" read as open | one line after the list dates it to 1.1.1 and states the 4.9.4 position. One line under the recommendations marks them pre-build and says which shipped |
| multi-stage-decay-envelopes-comparison | competitor product versions and parameters carry no as-of date | one line "Products, versions and parameters as of 2026-02 (the research date); not refreshed." (D-26 inline as-of) |
| flute-physical-modeling-synthesis | Appendix A "recommended architecture for the O-Wind plugin" (Lagrange bore delays, 6-8 tone-hole junctions, no oversampling needed) reads as the plan of record | one dated pre-build line stating what O-Wind 1.22.2 shipped |
| reed-physical-modeling-dsp | the doc is the O-Reed design plan; shipped O-Reed diverges in five areas | moved to as-built-noted; banner, As Built (table F) |
| physical-modeling-research-agent-3 | A.1 `DelayLine::read()` extrapolates whenever the delay exceeds the write index (`(int)` truncates toward zero, fraction goes negative) | fixed in place, compiled and value-tested (table B) |
| physical-modeling-research-agent-3 | §3 Pianoteq / AAS details carry no as-of date; §1.4 recommends internal oversampling without the JUCE chunk rule | one as-of line (2026-01, the created date); one sentence plus the [rt-oversampler-no-chunk] hub link (D-29) |

## Table H: Memory-vs-source disagreements and open plugin defects

| Item | Source of truth | Note |
|---|---|---|
| O-Bells 1.2.0 decay parameters | commit `72838520` "v1.2.0 - implement proper multi-stage decay envelope" adds `strikeTime`, `brilliance`, `bodyTime`, `humSustain` | **CHANGELOG gap.** O-Bells CHANGELOG 1.2.0 does not list these four parameters. It lists Bloom, Shimmer, the material overhaul and the Decay Shape removal. Shipped code wins; the doc line cites the commit |
| O-Bells stale comments | `plugins/O-Bells/Source/PluginProcessor.cpp` (grep `Only active when decayShape == 2`), `PluginEditor.h` (grep `active when decayShape == 2`) | the four envelope parameters are always active since 1.2.0 (`decayShape removed - always use multi-stage in v1.2.0` in the same file). Stale comments, for `/improve` |
| O-Bells material comment vs CHANGELOG | `PluginProcessor.cpp` (grep `MATERIAL - Discrete choice parameter (v1.3.0)`) | the CHANGELOG puts the 5-material overhaul in 1.2.0, but the comment says v1.3.0. Minor drift; the doc line names no version for the Material choice |
| O-Wind dead `toneHoleToggle` | `plugins/O-Wind/Source/PluginProcessor.cpp` (grep `Currently a no-op`) | already reported in O-Wind CHANGELOG 1.18.0 ("Found, and reported instead"). Still open; deleting the parameter is host-visible |
| O-Wind stock `juce::Synthesiser` | `plugins/O-Wind/Source/PluginProcessor.h` (grep `juce::Synthesiser synthesiser`) | noted only. The rt-stock-synthesiser hub matrix owns its classification; not re-classified here |
| O-Reed unchunked oversampler; note-on coefficient temporaries | hub rows; 29-11 table H | carried as As Built Open items with hub links; unchanged since 29-11 (`git log 54e2a4ad..HEAD -- plugins/O-Reed` is empty) |
| 29-11 "no static reed-table mode" | `plugins/O-Reed/Source/DSP/ReedModel.h` (grep `Static reed fallback: memoryless spring`) | not a disagreement: there is no table mode, but Reed Mass near 0 falls back to a memoryless spring. This doc's As Built row says so |

## Table I: Link requests

4 in `link-requests-2e.md`:

1. Reed As Built → `O-Reed-research-synthesis#as-built` (29-11).
2. Reed §1 → `O-Reed-acoustic-properties-reed-instruments` (29-11).
3. Reed §1.3 → a double-reed / O-Bassoon doc. Conditional: Phase 31 scopes none.
4. Flute Appendix A → `flute-waveguide-juce8-implementation#as-built` (29-08).

Links within this plan's own docs: none needed. The idiophone doc already names the bells doc by filename.

## Table J: Traps written or not written

| Trap | Doc | Outcome |
|---|---|---|
| rt-oversampler-no-chunk (hub-anchored, D-29) | physical-modeling-research-agent-3 §1.4 | written: one sentence plus the hub link under the oversampling recommendation |
| ADSR set-parameters-in-release (memory `critical_juce_adsr_setparameters_in_release_resets_and_noteoff_restarts`, D-30) | multi-stage-decay-envelopes-comparison | **not written**: the doc never discusses `juce::ADSR` or parameter changes during release (P7 condition not met) |
| rt-oversampler-no-chunk | flute-physical-modeling-synthesis §14.3 | not written: §14.3 argues oversampling is not required and names no JUCE class; the O-Wind oversampler is a hub-matrix concern |

## Files Created/Modified

- `research/idiophone-partial-models.md` - frontmatter, stamp, repo-rooted plan path
- `research/modal-synthesis-bells-academic-research.md` - frontmatter, stamp
- `research/multi-stage-decay-envelopes-comparison.md` - frontmatter, stamp, three dating lines
- `research/flute-physical-modeling-synthesis.md` - frontmatter, stamp, Appendix A pre-build line
- `research/reed-physical-modeling-dsp.md` - frontmatter, banner, As Built
- `research/physical-modeling-research-agent-3-physical-modelling-optimization.md` - status, stamp, A.1 fix, §3 as-of line, §1.4 hub link
- `.planning/phases/29-correction-pass-by-cluster/29-12-FACT-CLASS.tsv` - 6 D-33 rows
- `.planning/phases/29-correction-pass-by-cluster/link-requests-2e.md` - 4 requests

## Decisions Made

- The reed doc is as-built-noted (table F). The other five are current with dated pre-build lines where they name a plugin.
- `plugins:` on the bells and decay docs is O-Bells, because O-Bells' own CHANGELOG and improvement doc cite them. The optimisation doc names no plugin and gets no `plugins:` line.
- The A.1 snippet bug was fixed rather than reported, because a stamped current doc should not carry a known-wrong snippet. The plain-sentence note replaces a callout, which G6 restricts to hub anchors.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] reed-physical-modeling-dsp status changed from the manifest's proposal**
- **Found during:** Task 3 (claim-check)
- **Issue / fix:** see table F. The plan's must_haves allow it ("others carry the status the claim-check required with the reason in table F")
- **Committed in:** fa50781b

**2. [Rule 1 - Bug] Delay-line snippet in physical-modeling-research-agent-3 A.1 extrapolated on wrapped reads**
- **Found during:** Task 3 (reading the fences for claim-check item 2)
- **Issue:** a negative `readPos` gives a negative fraction, so reads extrapolate instead of interpolating
- **Fix:** wrap `readPos` into `[0, size)` before splitting it; compiled and value-tested (table B)
- **Files modified:** research/physical-modeling-research-agent-3-physical-modelling-optimization.md
- **Committed in:** 6be14a88

**3. [Plan premise] No Phase 31 double-reed doc exists to link to**
- **Found during:** Task 3
- **Issue:** the plan expects "a see-also to a future Phase 31 double-reed doc", but Phase 31's DSP-01..DSP-09 scope none
- **Fix:** filed as a conditional link request (item 3) rather than inventing a target
- **Committed in:** 6e24293b

---

**Total deviations:** 3 (2 claim-check fixes, 1 plan-premise correction). **Impact:** all stay inside this plan's files; no hub, module or plugin edit.

## Issues Encountered

- The PostToolUse validator hook blocked twice on `last_verified:` inserted empty before stamping. This is expected (P9). Both docs validate after verify-freshness.py.
- The hook rewrote `.claude/resource-index.json` and `.claude/frontmatter-issues.txt` on each doc edit. Both were left unstaged for plan 29-24 (D-41).

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

Cluster 2e is complete. 29-24 can merge the class table and the link-request file. Open for `/improve`: the stale `decayShape` comments in O-Bells, the O-Bells CHANGELOG 1.2.0 gap, and the dead O-Wind `toneHoleToggle` (already self-reported). Open for Phase 33: link request 3 is conditional on a double-reed doc that no phase currently scopes.

---
*Phase: 29-correction-pass-by-cluster*
*Completed: 2026-11-18*

## Self-Check: PASSED

All 8 key files exist. Commits 4a44cf1a, 345bccb0, b1085c61, 92f3eb9e, fa50781b, 6be14a88 and 6e24293b are ancestors of HEAD (`git rev-list --count fb8d5601..HEAD` = 7). `29-gate.py --plan 29-12` printed `SUMMARY plan=29-12 docs=6 fails=0` (exit 0). `grep -c '^status:'` is 1 on each of the six docs, and `grep -c '^## As Built$'` is 1 on the reed doc.
