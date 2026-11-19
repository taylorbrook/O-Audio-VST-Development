---
phase: 29-correction-pass-by-cluster
plan: 11
subsystem: research-corpus
tags: [research, o-bowed, o-reed, o-contrabass, bow-friction, note-expression, frontmatter, as-built, juce-8.0.15]

requires:
  - phase: 29-01
    provides: "29-MANIFEST.md ownership, 29-FACT-HITS.tsv, 29-gate.py"
  - phase: 28-hub-docs
    provides: "rt-oversampler-no-chunk, rt-iir-default-ctor, rt-coeffs-make-rt matrices"
provides:
  - "O-Bowed-research-synthesis: as-built-noted, 20-row As Built for O-Bowed 1.10.3 on bow-friction 1.0.0 and note-expression 1.1.2"
  - "O-Reed-research-synthesis: as-built-noted, 15-row As Built for O-Reed 1.7.1 on note-expression 1.1.2"
  - "O-Contrabass-research-synthesis: as-built-noted, 17-row As Built for O-Contrabass 1.12.3 on bow-friction 1.0.0 and note-expression 1.1.2"
  - "bow-string-friction-models: new frontmatter (leaves the validator baseline), as-built-noted, 11-row As Built against modules/synthesis/bow-friction 1.0.0 and its three consumers"
  - "O-Contrabass-drone-and-subharmonics: claim-check moved it to as-built-noted (no in-loop DC blocker shipped); 11-row As Built with a Do-not-follow line"
  - "O-Bowed-acoustic-instrument-research and O-Reed-acoustic-properties-reed-instruments: current, stamped 2026-11-18 / 8.0.15, §10 marked pre-build"
  - "29-11-FACT-CLASS.tsv (9 rows) and link-requests-2d.md (3 requests)"
affects: [29-24, phase-33]

actuals:
  tokens: 7700
  tasks: 3
  commits: 9
plan_head_before: 54e2a4ad0a8a9de38ec0c86432477313b9cd84d0
plan_head_after: 58913b8bbe5f78922b31f399f26c4650d4d34e6b

tech-stack:
  added: []
  patterns:
    - "Module consumers are named from `git grep -l <module> -- 'plugins/*/CMakeLists.txt'`; the module's own used_by / README are checked against that list, not used as the source"
    - "An acoustics reference whose last section is a pre-build plugin recommendation stays current with one dated pointer line to the plan doc's As Built; a doc that is itself a plugin design plan becomes as-built-noted"

key-files:
  created:
    - .planning/phases/29-correction-pass-by-cluster/29-11-FACT-CLASS.tsv
    - .planning/phases/29-correction-pass-by-cluster/link-requests-2d.md
  modified:
    - research/O-Bowed-research-synthesis.md
    - research/O-Reed-research-synthesis.md
    - research/O-Contrabass-research-synthesis.md
    - research/bow-string-friction-models.md
    - research/O-Contrabass-drone-and-subharmonics.md
    - research/O-Bowed-acoustic-instrument-research.md
    - research/O-Reed-acoustic-properties-reed-instruments.md

key-decisions:
  - "O-Contrabass-drone-and-subharmonics ends as-built-noted, not current: its §2.5 calls an in-loop DC blocker mandatory, and O-Contrabass 1.12.3 omits it by design (WaveguideString.h F3 deviation)"
  - "The two acoustics docs stay current: their §10 recommendations are dated as pre-build with a pointer to the synthesis As Built, the rest is acoustics reference"
  - "Shipped source wins over the O-Contrabass header comment: the in-loop saturator is 4*tanh(x/4), not the algebraic x/sqrt(1+x^2) the WaveguideString.h comment describes"
  - "bow-string-friction-models plugins: are the three CMake consumers of bow-friction (O-Bowed, O-Contrabass, O-simplePhysicalModelSynth); the module's used_by and README list only two"

patterns-established:
  - "As Built Open items cite the hub matrix status (open / fixed / not yet classified) with the anchor link, plus the memory slug where one exists"

requirements-completed: [FIX-02, STAT-01, STAT-03]

coverage:
  - id: D1
    description: "Three plugin research syntheses and the drone doc as-built-noted with banner, stale_reason and an As Built naming the shipped version and modules"
    requirement: STAT-01
    verification:
      - kind: other
        ref: "python3 .planning/phases/29-correction-pass-by-cluster/29-gate.py --plan 29-11 (G3, G4)"
        status: pass
    human_judgment: false
  - id: D2
    description: "bow-string-friction-models has valid frontmatter (created = first-commit date 2026-04-04) and references modules/synthesis/bow-friction"
    requirement: STAT-03
    verification:
      - kind: other
        ref: "python3 .claude/hooks/validators/validate-research-frontmatter.py research/bow-string-friction-models.md (exit 0)"
        status: pass
      - kind: other
        ref: "grep -c 'modules/synthesis/bow-friction' research/bow-string-friction-models.md (6)"
        status: pass
    human_judgment: false
  - id: D3
    description: "All 9 fact-hit rows for the cluster classified; the two current docs stamped at 8.0.15"
    requirement: FIX-02
    verification:
      - kind: other
        ref: "29-gate.py --plan 29-11 (G5, G10): SUMMARY plan=29-11 docs=7 fails=0"
        status: pass
    human_judgment: false
  - id: D4
    description: "As Built rows describe O-Bowed, O-Reed and O-Contrabass fairly, and the banner reasons name the main divergence"
    verification: []
    human_judgment: true
    rationale: "Whether each row's divergence wording is fair to the shipped plugin is a reader judgment; rows were sourced from CMake, CHANGELOG and source greps"

duration: 12min
completed: 2026-11-18
status: complete
---

# Phase 29 Plan 11: Cluster 2d (bowed / reed / contrabass research) Summary

**The O-Bowed, O-Reed and O-Contrabass research syntheses now record what shipped. O-Bowed 1.10.3 and O-Contrabass 1.12.3 run on the shared bow-friction 1.0.0 module (hyperbolic core only) and all three on note-expression 1.1.2. O-Bowed has 8 MPE voices and no thermal tier, string count or playability guard. O-Reed has a 2-segment bore with one lumped tone-hole junction and no CC2 breath mapping. O-Contrabass has 4 voices, not mono. The bow-friction model doc now has frontmatter and is as-built-noted against the module. The drone doc's claim-check moved it to as-built-noted because O-Contrabass shipped without the in-loop DC blocker the doc calls mandatory. The two acoustics references are current and stamped at 8.0.15.**

## Performance

- **Duration:** 12 min
- **Started:** 2026-11-19T01:06:04Z
- **Completed:** 2026-11-19T01:18Z
- **Tasks:** 3
- **Files modified:** 9 (7 docs, 2 new phase files)

## Accomplishments

- `O-Bowed-research-synthesis`: `plugins`, `status: as-built-noted`, `stale_reason`, banner, and a 20-row As Built covering presets, the module friction core, the removed `frictionTier`, the unused `ThermalFriction.h`, Thiran rails, 2x oversampling, the strings removed in 1.1.0, sympathetic strings, the body, bow noise, MPE, the never-built items, and Dorico Note Expression.
- `O-Reed-research-synthesis`: the same routine. 15 rows, among them the 2-segment Strategy C bore (cut from 5 on 2026-04-13), four Keefe holes lumped into one scatter, the 21-entry preset menu in place of the Instrument Morph macro, no CC handler, 16 MPE voices and 2x/4x oversampling.
- `O-Contrabass-research-synthesis`: the same routine. 17 rows. The plugin name sits in a new `plugins:` line; the old `plugin:` line is left untouched. The waveguide and body rows point at the 29-08 As Built sections.
- `bow-string-friction-models`: frontmatter inserted (created 2026-04-04 = first commit). The validator now exits 0; it exited 2 at plan start. Banner names `modules/synthesis/bow-friction` 1.0.0. The 11-row As Built maps each friction model in the doc to implemented / not implemented / plugin-local.
- `O-Contrabass-drone-and-subharmonics`: `summary`, `stages`, `agents`, `plugins` and status added. Banner, a "Do not follow: §2.5" line and an 11-row As Built added.
- `O-Bowed-acoustic-instrument-research`, `O-Reed-acoustic-properties-reed-instruments`: `plugins`, `status: current` and a stamp (verify-freshness.py, 2026-11-18 / 8.0.15). Each §10 gets a dated pre-build pointer line, and O-Bowed §8 gets an "as of 2026-04" product-list line.
- Plan gate: `SUMMARY plan=29-11 docs=7 fails=0`, exit 0, one NOTE (the drone doc's status change, table F).

## Task Commits

1. **Task 1: O-Bowed-research-synthesis end to end** - `628ed826` (docs). Tracer gate: auto mode off, `human_verify_mode` end-of-phase, automated-only verify. The gate re-ran (`SUMMARY plan=29-11 docs=1 fails=0`) and execution continued to Task 2.
2. **Task 2:** O-Reed-research-synthesis `c90524a8`; O-Contrabass-research-synthesis `79bdd562`; bow-string-friction-models `6e2d7aeb` (docs)
3. **Task 3:** O-Contrabass-drone-and-subharmonics `a91bb3e7`; O-Contrabass-research-synthesis saturator correction `4864b763`; O-Bowed-acoustic-instrument-research `e66ef42a`; O-Reed-acoustic-properties-reed-instruments `5e9dcf80`; plan close (class TSV, link requests) `58913b8b` (docs)

Every commit's `git show --stat` names only 29-11 manifest files.

## Table A: Audit-row re-verification

Located by token at plan start (`54e2a4ad`).

| Doc | Audit row | Token / hits | Verdict |
|---|---|---|---|
| O-Bowed-research-synthesis | C2 "Modules not referenced" | `bow-friction`: 0; `note-expression`: 0; `modules/`: 0 | confirmed; As Built names both modules and the CMake lines that pull them in |
| O-Reed-research-synthesis | C2 "Modules not referenced" | `note-expression`: 0; `modules/`: 0 | confirmed; As Built names note-expression. O-Reed does not use bow-friction, and the As Built says so |
| bow-string-friction-models | C2 "Modules not referenced" | `bow-friction`: 0 (only "bow-string friction" prose) | confirmed; banner and As Built cite `modules/synthesis/bow-friction` (6 hits after) |
| bow-string-friction-models | No frontmatter | first line `# Bow-String Friction...`; validator exit 2 | confirmed; fixed, validator exit 0 |
| O-Contrabass-research-synthesis | (none; manifest `-`) | n/a | n/a |
| O-Contrabass-drone-and-subharmonics | Current (skimmed) | n/a | refuted by the full claim-check: §2.5 diverges from the shipped plugin (table F, G) |
| O-Bowed-acoustic-instrument-research | Current (skimmed) | n/a | confirmed current after the claim-check, with the §8/§10 dating lines (table G) |
| O-Reed-acoustic-properties-reed-instruments | Current (skimmed) | n/a | confirmed current after the claim-check, with the §10 dating line (table G) |

## Table B: Snippet compile record (D-03)

No cluster 2d doc had a Category 1 snippet to correct, so no scratch harness was built. The bow-friction, synthesis and acoustics fences are plain C++ or pseudocode with no JUCE calls. The drone doc's fences call `juce::jmax`, `juce::jmin`, `juce::jlimit`, `juce::SmoothedValue`, `juce::MathConstants` and `juce::FloatVectorOperations::disableDenormalisedNumberSupport`, and each exists in `~/JUCE/modules` 8.0.15 (grep). That doc ended as-built-noted and its body was not edited (D-25).

| Doc | Locating token | Fix type | Record |
|---|---|---|---|
| (none) | n/a | n/a | n/a |

## Table C: Finding dispositions (D-05, D-07)

| Doc | Line | Rule | Severity | Disposition |
|---|---|---|---|---|
| O-Bowed-acoustic-instrument-research | 1, 4 | never-verified, juce-version-stale | warn | fixed: stamped 2026-11-18 / 8.0.15 |
| O-Reed-acoustic-properties-reed-instruments | 1, 4 | never-verified, juce-version-stale | warn | fixed: stamped |
| O-Bowed / O-Reed / O-Contrabass research syntheses, drone doc | 1, 4 | never-verified, juce-version-stale | warn | left: true signals on unstamped as-built-noted docs (D-14); G2 allows them |
| bow-string-friction-models | 1 | never-verified | warn | left (D-14) |

No pattern-rule findings at any severity, at start or at close. Info, reviewed: none. Lint at close: 0 error, 9 warn (all staleness on as-built-noted docs), 0 suppressions.

## Table D: Fact classification (D-33)

| Path | Line (8f348be1) | Col | Type | Match | Class | Action |
|---|---|---|---|---|---|---|
| `research/O-Bowed-research-synthesis.md` | 4 | 16 | juce-version-frontmatter | `8.0.4` | historical | kept: the doc is as-built-noted and its body was not claim-checked (D-14), so the frontmatter keeps the JUCE version it was written against; the line is byte-identical |
| `research/O-Reed-research-synthesis.md` | 4 | 16 | juce-version-frontmatter | `8.0.4` | historical | kept: the doc is as-built-noted and its body was not claim-checked (D-14), so the frontmatter keeps the JUCE version it was written against; the line is byte-identical |
| `research/O-Contrabass-research-synthesis.md` | 4 | 16 | juce-version-frontmatter | `8.0.4` | historical | kept: the doc is as-built-noted and its body was not claim-checked (D-14), so the frontmatter keeps the JUCE version it was written against; the line is byte-identical |
| `research/O-Contrabass-drone-and-subharmonics.md` | 4 | 16 | juce-version-frontmatter | `8.0.4` | historical | kept: the doc is as-built-noted and its body was not stamped (D-14), so the frontmatter keeps the JUCE version it was written against; the line is byte-identical |
| `research/O-Contrabass-drone-and-subharmonics.md` | 328 | 7 | plugin-count | `7 How Commercial Plugins` | historical | kept: false positive, "7" is the section number of the heading "2.7 How Commercial Plugins Handle This", not a plugin count; the line is byte-identical |
| `research/O-Bowed-acoustic-instrument-research.md` | 4 | 16 | juce-version-frontmatter | `8.0.4` | current claim | fixed: the doc passed the claim-check and verify-freshness.py stamped juce_version "8.0.15" with last_verified 2026-11-18 (the pin in .github/juce-version.txt, as of 6e2d7aeb) |
| `research/O-Bowed-acoustic-instrument-research.md` | 465 | 7 | plugin-count | `3 Erhu Plugins` | historical | kept: false positive, "3" is the section number of the heading "8.3 Erhu Plugins", not a plugin count; the line is byte-identical and the section now sits under an "as of 2026-04" product-list line |
| `research/O-Bowed-acoustic-instrument-research.md` | 477 | 7 | plugin-count | `4 Nyckelharpa Plugins` | historical | kept: false positive, "4" is the section number of the heading "8.4 Nyckelharpa Plugins", not a plugin count; the line is byte-identical |
| `research/O-Reed-acoustic-properties-reed-instruments.md` | 4 | 16 | juce-version-frontmatter | `8.0.4` | current claim | fixed: the doc passed the claim-check and verify-freshness.py stamped juce_version "8.0.15" with last_verified 2026-11-18 (the pin in .github/juce-version.txt, as of 6e2d7aeb) |

Counts: current claim 2, historical 7; total 9. The only `-...8.0.4` lines in `git diff 8f348be1` for this plan's docs are the two current-claim frontmatter rows.

## Table E: D-08 scan (gate SCAN lines)

```
SCAN latency-override grep=0 lint=0 suppressed=0 unexplained=-
SCAN setlatency-outside-processor grep=0 lint=0 suppressed=0 unexplained=-
SCAN latency-int-cast grep=0 lint=0 suppressed=0 unexplained=-
SCAN drywet-default-ctor grep=0 lint=0 suppressed=0 unexplained=-
SCAN iir-default-ctor grep=0 lint=0 suppressed=0 unexplained=-
SCAN coeffs-make-rt grep=0 lint=0 suppressed=0 unexplained=-
SCAN stock-synthesiser grep=4 lint=0 suppressed=0 unexplained=research/O-Bowed-research-synthesis.md:413,research/O-Contrabass-research-synthesis.md:408,research/O-Contrabass-research-synthesis.md:409,research/O-Reed-research-synthesis.md:408
SCAN oversampler-no-chunk grep=6 lint=0 suppressed=0 unexplained=research/O-Bowed-research-synthesis.md:180,research/O-Contrabass-drone-and-subharmonics.md:786,research/O-Contrabass-research-synthesis.md:148,research/O-Contrabass-research-synthesis.md:269,research/O-Reed-research-synthesis.md:411,research/bow-string-friction-models.md:838
```

None of the unexplained hits is a missed finding:

- stock-synthesiser: all four are As Built rows that name an MPE class (`BowedMPESynthesiser`, `OContrabassMPESynthesiser.h`, `MPESynthesiser`). The rt-stock-synthesiser hub states that MPE-based synths use a different class and are not rows.
- oversampler-no-chunk: O-Bowed synthesis :180 and O-Contrabass synthesis :148 are section headings ("2x Internal Oversampling", "4.4 Oversampling"). O-Contrabass :269 is the §9 performance-table row. Bow-friction :838 is a comparison-table cell ("Oversampling helps attack transients"). Drone :786 and O-Reed :411 are As Built rows (the latency token `getOversamplingLatency`, the "§8 Oversampling" subject). None is a `processSamplesUp` call or a backticked `dsp::Oversampling` recommendation. The unchunked O-Bowed / O-Reed oversampler appears as an Open item with the hub link.

## Table F: Status vs manifest

| Doc | Proposed | Actual | Note |
|---|---|---|---|
| O-Bowed-research-synthesis | as-built-noted | as-built-noted | matches |
| O-Reed-research-synthesis | as-built-noted | as-built-noted | matches |
| O-Contrabass-research-synthesis | as-built-noted | as-built-noted | matches |
| bow-string-friction-models | as-built-noted | as-built-noted | matches |
| O-Contrabass-drone-and-subharmonics | current | **as-built-noted** | the claim-check found a plan section that diverged from the shipped plugin. §2.5 says the in-loop DC blocker is required ("Do not omit this"), and the §6 / §7 tables repeat it. O-Contrabass 1.12.3 omits it by design: the bridge low-pass removes DC, and an in-loop DC blocker zeroes the note-on sticking transient (`plugins/O-Contrabass/Source/DSP/WaveguideString.h`, grep `NO in-loop DC`). The doc is a Stage 0 design plan for one plugin (D-17 row 1), so it gets a banner and As Built, not a rewrite (D-12, D-25). Gate printed `NOTE status-changed ... current -> as-built-noted` |
| O-Bowed-acoustic-instrument-research | current | current | matches; stamped |
| O-Reed-acoustic-properties-reed-instruments | current | current | matches; stamped |

Frontmatter deletions: the two stamped docs each rewrite one line (`juce_version`, via verify-freshness.py). Every other frontmatter edit is insert-only.

## Table G: Audit misses (D-12, claim-check findings in docs the audit called current)

| Doc | Finding | Action |
|---|---|---|
| O-Contrabass-drone-and-subharmonics | §2.5 / §6 / §7 mandate an in-loop DC blocker that the shipped engine deliberately omits; §5.3 limiter (100 ms, −1 dBFS, 2x rate) differs from the shipped one (50 ms, −0.3 dBFS default, host rate); vibrato depth default is 0, not 12 cents; no state clamp or chaos back-off | doc moved to as-built-noted; As Built rows with "Do not follow: §2.5" |
| O-Bowed-acoustic-instrument-research §10 | "Build O-Bowed with erhu as the flagship instrument" (2-string MVP) reads as the plan of record; O-Bowed shipped a general-purpose 8-voice engine with ten presets | one dated line under §10 marks it pre-build and links the O-Bowed As Built |
| O-Bowed-acoustic-instrument-research §8 | competitor products and prices with no as-of date | one line "Products and prices as of 2026-04 (the research date); not refreshed." (D-26 inline as-of) |
| O-Reed-acoustic-properties-reed-instruments §10 | "the O-Reed engine needs" list reads as current; O-Reed shipped a 2-segment bore, a lumped tone-hole junction, no free-reed regime | one dated line under §10 marks it pre-build and links the O-Reed As Built |

## Table H: Memory-vs-source disagreements and open plugin defects

| Item | Source of truth | Note |
|---|---|---|
| O-Contrabass in-loop saturator | `plugins/O-Contrabass/Source/DSP/WaveguideString.cpp` (grep `sat * std::tanh`) | **source vs its own header comment.** The code is `4 · tanh(x / 4)` per rail (ported from O-Bowed). `WaveguideString.h` still says "In-loop algebraic saturator: x / sqrt(1 + x²)". Shipped code wins. Both As Built rows say tanh. Stale comment, for `/improve`. The 29-08 docs were not checked for this claim (not owned here) |
| bow-friction consumers | `git grep -l bow-friction -- 'plugins/*/CMakeLists.txt'`: O-Bowed, O-Contrabass, O-simplePhysicalModelSynth | `modules/synthesis/bow-friction/module.yaml` `used_by` and its README list only O-Bowed and O-Contrabass. Module metadata drift; no module edit in this milestone |
| O-Bowed bow-friction adoption | `plugins/O-Bowed/CMakeLists.txt` (grep `ouaricon_add_module(O-Bowed bow-friction)`), commit `d67478af` (2026-04-27) | not in O-Bowed's CHANGELOG; module.yaml says "O-Bowed 1.3.0", but 1.3.0 (2026-04-26) predates the extraction by a day |
| O-Bowed `frictionTier` removal | commit `aaa32d89` (2026-04-13) | not in O-Bowed's CHANGELOG, which still lists "Tiered friction model: Core, Enhanced, Quality" under 1.0.0 only. `Source/DSP/ThermalFriction.h` remains as dead code |
| O-Bowed / O-Reed unchunked oversampler | hub rt-oversampler-no-chunk rows `open` | agrees with memory `pattern_oversampler_overruns_on_oversized_host_block` ("Bowed/Reed OPEN"); **open defect for `/improve`** |
| O-Bowed bow noise | `plugins/O-Bowed/Source/DSP/BowNoiseGenerator.h` (`comb`: 0 hits; O-Contrabass: 30) | agrees with memory `pattern_bow_noise_realism_comb_jitter_prebody` ("O-Bowed still has the old design"); open for `/improve` |
| O-Reed note-on filter coefficients | `plugins/O-Reed/Source/DSP/BoreWaveguide.h` (grep `= juce::dsp::IIR::Coefficients<float>(`), called from `ReedWindVoice.cpp` note-start (grep `bore.updateParams(boreCharacter`) | each update constructs `IIR::Coefficients` temporaries, and the 8.0.15 constructor reserves heap storage (`ensureStorageAllocated` in `juce_IIRFilter_Impl.h`). That runs on the audio thread at note-on. **Possible open defect for `/improve`**: not measured by an allocation gate, not in the rt-coeffs-make-rt matrix |
| O-Bowed body / O-Reed bore default-constructed filters | hub rt-iir-default-ctor "not yet classified" list | cited as such in the As Built rows; not classified here |

## Table I: Link requests

3 in `link-requests-2d.md`: O-Contrabass synthesis As Built → the two 29-08 As Built sections; drone As Built → waveguide-stability As Built; O-Bowed acoustic §8 → O-Bowed-market-research (29-23). Links between this plan's own docs were written directly (acoustics §10 → synthesis As Built; bow-friction §7 row → O-Bowed As Built).

## Table J: Traps written or not written

No trap entries were required by the plan (no D-29 / D-30 targets in cluster 2d). The relevant hub entries appear as As Built Open items (rt-oversampler-no-chunk, rt-iir-default-ctor, rt-coeffs-make-rt), not as body traps, because the non-current bodies are not edited (D-25).

## Files Created/Modified

- `research/O-Bowed-research-synthesis.md` - frontmatter, banner, As Built
- `research/O-Reed-research-synthesis.md` - frontmatter, banner, As Built
- `research/O-Contrabass-research-synthesis.md` - frontmatter, banner, As Built (plus the saturator correction)
- `research/bow-string-friction-models.md` - new frontmatter, banner, As Built
- `research/O-Contrabass-drone-and-subharmonics.md` - frontmatter fill, banner, As Built
- `research/O-Bowed-acoustic-instrument-research.md` - frontmatter, stamp, §8 as-of line, §10 pointer
- `research/O-Reed-acoustic-properties-reed-instruments.md` - frontmatter, stamp, §10 pointer
- `.planning/phases/29-correction-pass-by-cluster/29-11-FACT-CLASS.tsv` - 9 D-33 rows
- `.planning/phases/29-correction-pass-by-cluster/link-requests-2d.md` - 3 requests

## Decisions Made

- Drone doc as-built-noted (table F); acoustics docs current with dated §10 pointers.
- `plugins:` on bow-string-friction-models comes from the CMake grep, so it includes O-simplePhysicalModelSynth.
- Unknown frontmatter keys already present (`plugin`, `source_documents`, `related_documents`, `covers_requirements`) were left in place: the validator accepts these docs, and removing them would mean deletions not needed for STAT-03.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] O-Contrabass synthesis As Built named the wrong in-loop saturator**
- **Found during:** Task 3 (claim-check of the drone doc, reading `WaveguideString.cpp`)
- **Issue:** the Task 2 row took "x / sqrt(1 + x²)" from the `WaveguideString.h` header comment. The code is `4 · tanh(x / 4)`
- **Fix:** row corrected in a separate commit; the drone As Built row was written from the code
- **Files modified:** research/O-Contrabass-research-synthesis.md
- **Committed in:** 4864b763

**2. [Rule 1 - Bug] Drone doc status changed from the manifest's proposal**
- **Found during:** Task 3
- **Issue / fix:** see table F. The plan's Task 3 action anticipated this outcome
- **Committed in:** a91bb3e7

---

**Total deviations:** 2 auto-fixed (both from the claim-check). **Impact:** stays inside this plan's docs; no hub, module or plugin edit.

## Issues Encountered

- The PostToolUse validator hook blocked twice on `last_verified:` inserted empty before stamping. This was expected (P9 inserts the line empty, then verify-freshness.py fills it). Both docs validate after stamping.
- The hook rewrote `.claude/resource-index.json` and `.claude/frontmatter-issues.txt` on each doc edit. Both were left unstaged for plan 29-24 (D-41).

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

Cluster 2d is complete. 29-24 can merge the class table and the link-request file, and drop `research/bow-string-friction-models.md` from the validator baseline. Open for `/improve`: the O-Bowed / O-Reed unchunked oversampler, the old O-Bowed bow-noise design, the possible O-Reed note-on coefficient allocation, and the stale O-Contrabass saturator comment. Open for module metadata (Phase 33 or a module pass): bow-friction `used_by` and README miss O-simplePhysicalModelSynth.

---
*Phase: 29-correction-pass-by-cluster*
*Completed: 2026-11-18*

## Self-Check: PASSED

All 9 key files exist. Commits 628ed826, c90524a8, 79bdd562, 6e2d7aeb, a91bb3e7, 4864b763, e66ef42a, 5e9dcf80 and 58913b8b are ancestors of HEAD. `29-gate.py --plan 29-11` printed `SUMMARY plan=29-11 docs=7 fails=0` (exit 0). The validator exits 0 on bow-string-friction-models, and `grep -c '^## As Built$'` is 1 on each of the five as-built-noted docs.
