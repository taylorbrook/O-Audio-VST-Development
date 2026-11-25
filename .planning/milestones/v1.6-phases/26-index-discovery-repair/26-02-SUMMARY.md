---
phase: 26-index-discovery-repair
plan: 02
subsystem: research-corpus
tags: [research-corpus, frontmatter, resource-index, needs-fix, fence]

requires:
  - phase: 26-01
    provides: "Schema 1.1.0 status enum (needs-fix), validator and generator that copy status into index entries"
provides:
  - "15 of 17 audit Category 1 research docs carry exactly one top-level `status: needs-fix` line"
  - "15 `\"status\": \"needs-fix\"` entries in the regenerated .claude/resource-index.json (indexed count still 86)"
  - "Per-row audit re-verification record (15 rows, all confirmed) for Phase 29 to clear the flags against"
affects: [26-03, 26-05, 29, discover-resources, inject-context]

actuals:
  tokens: 1574
  tasks: 3
  commits: 3
plan_head_before: 84bd360f14a9d482503a65f73ee5628026370644
plan_head_after: 16a5be227cd5b3cf0dcb1ce18bb216f9a044abc3

tech-stack:
  added: []
  patterns:
    - "Line-level frontmatter flag via the Edit tool (PostToolUse hooks validate + regenerate); no YAML round-trip"
    - "Re-verify an audit row by token hit count before flagging; locate by token, never by the audit's line numbers"

key-files:
  created: []
  modified:
    - research/delay-effects-comprehensive-guide.md
    - research/fft-artifact-prevention.md
    - research/fft-processing-best-practices.md
    - research/spectral-sequencer-research.md
    - research/dynamics-processing-compression-limiting.md
    - research/parametric-eq-filter-design.md
    - research/reverb-comprehensive-research.md
    - research/dsp-click-prevention-debugging.md
    - research/mallet-percussion-physical-modeling.md
    - research/O-Contrabass-body-acoustics.md
    - research/fm-phase-modulation-synthesis-o-simplefm.md
    - research/flute-waveguide-juce8-implementation.md
    - research/bass-synthesis.md
    - research/physical-modeling-commercial-analog-modeling-ml-approaches.md
    - research/wavetable-synthesis-o-intonationpad.md

key-decisions:
  - "All 15 audit Category 1 rows re-verified as confirmed at HEAD 84bd360f; every token count matched the plan-time count exactly, so every doc was flagged"
  - "The 4 previously-stale docs had status: stale replaced in place (stale_reason kept), giving one status key each"

patterns-established:
  - "Fence-before-enable: needs-fix flags land in commits while discover-resources.py still crashes, so no flagged doc can become injectable early"

requirements-completed: [TOOL-07]

coverage:
  - id: D1
    description: "15 Category 1 docs carry exactly one top-level `status: needs-fix` line; validator passes on all 15"
    requirement: TOOL-07
    verification:
      - kind: integration
        ref: "Task 1-3 V1: awk status-line count == 1 and needs-fix == 1 per doc; validate-research-frontmatter.py over each group of 5 -> rc 0"
        status: pass
    human_judgment: false
  - id: D2
    description: "Regenerated index carries 15 needs-fix entries out of 86 indexed"
    requirement: TOOL-07
    verification:
      - kind: integration
        ref: "Task 3 V2: generate-resource-index.py then json assert -> 'fence ok 15', len(documents) == 86"
        status: pass
    human_judgment: false
  - id: D3
    description: "Edits are line-level only: numstat 1/1 for 4 REPLACE docs, 1/0 for 11 INSERT docs; no body token count changed"
    requirement: TOOL-07
    verification:
      - kind: other
        ref: "git diff 8f348be1 --numstat -- research | awk '$2>1' -> empty; scratchpad count.sh -> 22/22 MATCH"
        status: pass
    human_judgment: false
  - id: D4
    description: "Discovery stays dark through the plan (discover-resources.py untouched, still exits non-zero)"
    requirement: TOOL-07
    verification:
      - kind: integration
        ref: "python3 .claude/scripts/discover-resources.py --stage 2 --role dsp -> rc 1, KeyError: 'stages'"
        status: pass
    human_judgment: false

duration: 3min
completed: 2026-11-17
status: complete
---

# Phase 26 Plan 02: Category 1 Needs-Fix Fence (15 of 17) Summary

**15 of the 17 audit Category 1 research docs now carry exactly one `status: needs-fix` frontmatter line. Each was re-verified against its audit row by token count first, then the index was regenerated with 15 needs-fix entries out of 86. Discovery is still crashing, so none of these docs can reach a stage-agent prompt before Plan 26-05.**

## Performance

- **Duration:** about 3 min
- **Started:** 2026-11-17T21:23:59Z
- **Completed:** 2026-11-17T21:26:31Z
- **Tasks:** 3
- **Files modified:** 15

## Accomplishments

- **REPLACE (4 docs):** `status: stale` became `status: needs-fix`, and `stale_reason` was kept. Docs: delay-effects-comprehensive-guide, fft-artifact-prevention, fft-processing-best-practices, spectral-sequencer-research.
- **INSERT (11 docs):** `status: needs-fix` was added directly above the closing `---`.
- Numstat measured from milestone start (`git diff 8f348be1 --numstat -- research`):
  - 1/1 for the 4 REPLACE docs and 1/0 for the 11 INSERT docs.
  - No doc lost more than one line.
- All 22 body-token counts are unchanged, so no doc body was touched.
- Index after the last regeneration: 15 `needs-fix` entries, 86 documents indexed.
- `discover-resources.py` is untouched and still exits 1 with `KeyError: 'stages'`.

## Audit Re-verification (15 rows)

Counts come from `grep -cF` on the working tree. "HEAD count" is the plan-time count at aa77760d. "Now count" was measured before and after the flag; it was identical both times. No doc had been edited since milestone start: `git log 8f348be1..HEAD` printed nothing for all 15.

| # | Doc | Token(s) | HEAD count | Now count | Verdict | Notes |
|---|---|---|---|---|---|---|
| 1 | delay-effects-comprehensive-guide | `getLatencySamples() const override` / `DryWetMixer` / `IIR::Filter` | 2 / 4 / 4 | 2 / 4 / 4 | confirmed | Override at :1327. Default `DryWetMixer` at :1097/:1161/:1207. Default-ctor `IIR::Filter` at :423/:1098/:1205, plus :1206. One override hit is the `stale_reason` line. |
| 2 | fft-artifact-prevention | `getLatencySamples() const override` | 3 | 3 | confirmed | :599/:605. The correct `setLatencySamples` pattern is at :648 as the audit says. |
| 3 | fft-processing-best-practices | `getLatencySamples() override` | 3 | 3 | confirmed | :303/:615. The prose "Override `getLatencySamples()`" is at :298; the audit said :299. |
| 4 | spectral-sequencer-research | `getLatencySamples() const override` | 2 | 2 | confirmed | Override at :544. :374 is prose ("Report to host via `getLatencySamples()`"). |
| 5 | dynamics-processing-compression-limiting | `setLatencySamples` | 4 | 4 | confirmed | :819 is `setLatencySamples((int)oversampler.getLatencyInSamples())` inside the non-AudioProcessor `TruePeakLimiter::prepare`. The `(int)` cast truncates. |
| 6 | parametric-eq-filter-design | `Coefficients<float>::make` | 9 | 9 | changed (form), defect confirmed | The audit wrote `Coefficients::make*`. Hits are at :692–704 and :808–831; :831 is one more hit than the audit listed. `updateAllBands()` runs in `processBlock` (:783–784) with no audio-thread allocation warning. No family-switch or near-Nyquist LP-park trap is mentioned; :969 only clamps fc to 0.499·fs. |
| 7 | reverb-comprehensive-research | `DryWetMixer` / `dsp::Reverb` | 3 / 5 | 3 / 5 | confirmed | `DryWetMixer` at :661. The doc centres on `juce::dsp::Reverb` (:575/:586/:1560). |
| 8 | dsp-click-prevention-debugging | `dsp::Gain` | 4 | 4 | confirmed | Unsourced allocation claim at :605. 0 hits for "nan" and 0 for "sidechain": the reset-NaN and base-bypass sidechain-leak traps are both absent. |
| 9 | mallet-percussion-physical-modeling | `IIR::Filter` | 1 | 1 | confirmed | :942, "`juce::dsp::IIR::Filter` for modal resonators". |
| 10 | O-Contrabass-body-acoustics | `IIR::Filter` / `8.0.4` | 4 / 2 | 4 / 2 | confirmed | "JUCE 8.0.4 idioms" at :357. `std::array<IIR::Filter>` at :447, `dryHP` at :449. |
| 11 | fm-phase-modulation-synthesis-o-simplefm | `juce::Synthesiser` / `Oversampling` | 2 / 2 | 2 / 2 | confirmed | Stock Synthesiser at :47/:188. Oversampler at :147. 0 hits for "chunk" or "maximumBlockSize", so there is no block chunking. The WtSynthesiser port belongs to Phase 29. |
| 12 | flute-waveguide-juce8-implementation | `Synthesiser` / `IIR::Filter` / `Oversampling` | 2 / 1 / 6 | 2 / 1 / 6 | confirmed | Stock Synthesiser at :209. `IIR::Filter` at :69. Oversampler at :96–102, with 0 "chunk" hits. |
| 13 | bass-synthesis | `Oversampling` | 3 | 3 | confirmed | Oversampler at :967, with 0 "chunk" hits. |
| 14 | physical-modeling-commercial-analog-modeling-ml-approaches | `Oversampling` | 13 | 13 | confirmed | `OversampledProcessor` at :1216–1221 calls `processSamplesUp(block)` on the whole host buffer, with 0 "chunk" hits. |
| 15 | wavetable-synthesis-o-intonationpad | `ADSR` | 1 | 1 | confirmed | Its single hit, :818, reads "`juce::ADSR` - Already in use, `getCurrentValue()` needed..." with no trap note. The doc has no release, noteOff or reset guidance. The audit's :1339 points at the `-comprehensive` sibling, which Plan 26-03 covers. |

Result: 15 confirmed (one of them changed-form), 0 refuted.

## Task Commits

1. **Task 1 (tracer), latency/FFT/dynamics group (4 REPLACE + 1 INSERT):** `fca724f8` (feat)
2. **Task 2, filter/EQ/reverb/click group (5 INSERT):** `c9817aab` (feat)
3. **Task 3, synthesis/oversampler/wavetable group (5 INSERT):** `16a5be22` (feat)

**Tracer gate:** the run is interactive with `end-of-phase`, and the tracer's verify is automated-only. All three Task 1 checks were re-run on the committed tree and passed (validator rc 0, index 5/86, discover rc 1), so expansion continued without a checkpoint.

Each commit was path-scoped (`git commit -- <5 files>`) and preceded by `git branch --show-current` (main) and `git status --short`. Each `git show --stat HEAD` listed exactly the 5 task files and no deletions.

`.claude/resource-index.json` and `.claude/frontmatter-issues.txt` are regenerated in the working tree but **not staged**. The orchestrator commits them at wave close (Plan 26-05).

## Files Created/Modified

- The 15 `research/*.md` docs listed in key-files: one frontmatter line each, bodies untouched.

## Decisions Made

- Flags were applied with the Edit tool, so the PostToolUse validate and regenerate hooks fired. The validator and generator were also run explicitly after each group, as the plan's verify steps require.
- INSERT anchors used the frontmatter's last lines plus the closing `---`, so each edit could match only the frontmatter. For example, `O-Contrabass-body-acoustics` ends in a `related:` list, and `status:` went after its last item at top level.

## Deviations from Plan

**1. [CLAUDE.md precedence] Committed on `main` although gsd-tools reports it as protected**
- **Found during:** Task 1 commit
- **Issue:** The executor's Step 0 guard treats `main` as protected.
- **Resolution:** The project CLAUDE.md is trunk-based, and the orchestrator's `<shared_checkout>` block directs commits on `main`. Every commit was path-scoped with fresh branch and status checks, the same as in 26-01.
- **Commits:** fca724f8, c9817aab, 16a5be22

**Total deviations:** 1 process deviation (CLAUDE.md-driven). **Impact:** none on scope.

## Issues Encountered

- One observation for Phase 29, out of scope here: wavetable-synthesis-o-intonationpad :818 cites `juce::ADSR::getCurrentValue()`. That method does not appear to exist on `juce::ADSR` in JUCE 8. Check it when the flag is cleared. It was not edited here.

## User Setup Required

None.

## Next Phase Readiness

- Plan 26-03 fences the last 2 Category 1 docs (O-Contrabass-bass-waveguide-stability and wavetable-synthesis-comprehensive) and applies the D-10 fixes. Discovery is still dark.
- Plan 26-05 can re-enable discovery once 26-03 lands. The D-03 exclude rule will then drop these 15 docs from every discovery result.

## Self-Check: PASSED

- All 15 modified docs exist. Commits fca724f8, c9817aab and 16a5be22 are ancestors of HEAD (`git rev-list --count 84bd360f..HEAD` = 3).
- Acceptance criteria for Tasks 1–3 were re-run and passed:
  - numstat was 1/1 ×4 and 1/0 ×11.
  - The needs-fix counts were 5, then 10, then 15.
  - Index size was 86 throughout.
  - The `stale_reason` line was kept.
  - All 22 body-token counts were unchanged.
- Plan-level verification:
  - `awk '$2>1'` over the numstat printed nothing.
  - discover exits 1.
  - `discover-resources.py` has no diff since 8f348be1.

---
*Phase: 26-index-discovery-repair*
*Completed: 2026-11-17*
