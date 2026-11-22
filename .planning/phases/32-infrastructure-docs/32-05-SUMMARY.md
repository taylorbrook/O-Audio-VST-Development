---
phase: 32-infrastructure-docs
plan: 05
subsystem: research-corpus
tags: [research, presets, preset-manager, plugin-state, migration, valuetree, apvts, as-built]
status: complete

requires:
  - phase: 32-infrastructure-docs
    provides: "32-01 pin f72c54ab11ad and manifest Sources: INFRA-03; 32-02 complete gate test-phase32-infra-docs.sh; 32-04 lane-A predecessor"
provides:
  - "research/preset-state-migration.md: INFRA-03 reference, preset-manager hooks, migration, value traps, apply order, names, As Built with module version, consumer counts and 4 open stale-CustomState rows"
affects: [32-06, 32-09, 33]

tech-stack:
  added: []
  patterns:
    - "Consumer count by CMake form: include-folder token, ouaricon_add_module token, JS token and union, each with git grep pathspec at PIN"
    - "Open-defect derivation: intersection of setStateFromXml callers and setCustomStateCallbacks callers, minus files hitting the strip token"

key-files:
  created:
    - research/preset-state-migration.md
  modified: []

key-decisions:
  - "C++ consumers counted in two CMake forms (9 include-folder + 23 ouaricon_add_module, disjoint, 32 total); the plan named only the first form, which would have undercounted"
  - "Five local copies of the class (O-Bells, O-Formant, O-Prism, O-Strata, O-Polystutter) reported separately; O-Bells is the one exposed copy and gets an As Built row"
  - "Stale-CustomState exposure re-derived at PIN: 6 exposed, 2 fixed (O-Bowed, O-Lyrica), 4 open (O-Bells, O-Contrabass, O-SpectralShaper, O-Wind); memory's O-Strata, O-Tapestop and O-ReverseDelay entries refuted"
  - "getLargeIntValue overflow stated as JUCE delegating to the C library (atoll / _atoi64, undefined out of range), with the macOS saturation as observed behaviour, not a JUCE guarantee"

requirements-completed: [INFRA-03]

actuals:
  tokens: 9700
  tasks: 3
  commits: 1
plan_head_before: 0f1e2a30a397e217b3e67768353ee81ce5a5c0f8
plan_head_after: 0625418ca2785eb9c1ce3ea42fe6525df914f441

coverage:
  - id: D1
    description: "INFRA-03 doc passes the strict per-doc phase gate, validator and lint"
    requirement: "INFRA-03"
    verification:
      - kind: other
        ref: "bash .claude/scripts/tests/test-phase32-infra-docs.sh --doc research/preset-state-migration.md (exit 0, PASS (0 skipped))"
        status: pass
      - kind: other
        ref: "validate-research-frontmatter.py exit 0; research-lint.py Findings: 0 (error 0, warn 0, info 0)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Every (grep token) in the doc hits its path at PIN and every backticked repo path resolves"
    requirement: "INFRA-03"
    verification:
      - kind: other
        ref: "scratch tokcheck.py: 51 path/token pairs, 0 misses; 0 unresolved backticked repo paths"
        status: pass
    human_judgment: false
  - id: D3
    description: "As Built open rows re-derived from source at PIN, not from memory"
    requirement: "INFRA-03"
    verification:
      - kind: other
        ref: "comm -12 of presetManager.setStateFromXml and presetManager.setCustomStateCallbacks callers (6); strip token hits only O-Bowed and O-Lyrica"
        status: pass
    human_judgment: false
  - id: D4
    description: "Prose is a faithful paraphrase of the memory lessons"
    requirement: "INFRA-03"
    verification: []
    human_judgment: true
    rationale: "Gate A7 proves no 8-token copy; it cannot prove each rule carries the right lesson."

duration: 12min
completed: 2026-11-22
---

# Phase 32 Plan 05: Preset, State and Migration Reference Summary

**`research/preset-state-migration.md` (268 lines) covers the preset-manager 1.1.1 hooks and apply pipeline, per-parameter migration gates, the ValueTree, APVTS, skew, snap and int64 value traps, apply ordering, preset names, and an As Built section derived at `f72c54ab11ad`. It counts 32 C++ consumers in two CMake forms and lists 4 open stale-`<CustomState>` consumers. The strict per-doc gate is green.**

## Performance

- **Duration:** 12 min
- **Started:** 2026-11-22T06:08:15Z
- **Completed:** 2026-11-22T06:20:00Z
- **Tasks:** 3
- **Files modified:** 1 (new)

## Accomplishments

- Preamble with 7 rule bullets. `## Sources` comes first: 4 module files, the CMake module helper, 21 plugin files, the licensing hub, 11 JUCE 8.0.15 sources and 18 memory slugs. `## As Built` comes last.
- Module hooks table (custom state, migration 1.0.6, A/B snapshot 1.0.8, excluded parameters 1.1.0, validated apply 1.1.1), the four-step apply pipeline, the drift that hid validated apply, and the factory guard gap with the location-aware guard that ships.
- Every JUCE behaviour claim was read in `~/JUCE` 8.0.15 before it was written: the fromXml and setFromXmlAttributes string rebuild, the APVTS flushToTree and setDenormalisedValue paths, convertFrom0to1 with snapToLegalValue, setSkewForCentre, the choice range, getLargeIntValue going to atoll, and createLegalFileName.

## Task Commits

1. **Task 1: tracer slice.** Not committed, per the plan. Gate `--allow-unstamped --skip-length` exit 0 (PASS (0 skipped)). Auto mode is off and the tracer verify is automated-only, so it was re-run; it passed and the work expanded.
2. **Task 2: all D-14 topics, open consumers, length.** Not committed, per the plan. The first `--allow-unstamped` run failed A7 on three 8-word overlaps, which were reworded (see Deviations).
3. **Task 3: stamp, strict gate, commit.** `0625418c` docs(32-05): preset-state-migration - preset manager hooks, migration and state traps as built

Measured `commits: 1` = `git rev-list --count 0f1e2a30..HEAD`, taken before the metadata commit.

## Table A: claim ledger

| # | Claim | Memory or CONTEXT says | At PIN | Evidence | Verdict |
|---|---|---|---|---|---|
| 1 | Module version | 1.0.6 (rollout memory), 1.0.7 (stale-child memory) | 1.1.1 | `module.yaml` (grep `version: 1.1.1`) | changed (table G) |
| 2 | Migration hook runs before reset, gets raw fractions and version | yes | yes | `OuariconPresetManager.h` (grep `migrate(*paramsObj, preset->getProperty("version").toString());`) | confirmed |
| 3 | setValidatedApply upstreamed from O-DigiDelay as opt-in | yes | yes, on in 4 plugins | `module.yaml` (grep `upstreams its v1.8.0 IN-07 apply`) | confirmed |
| 4 | savePresetToFile has no factory guard | yes | yes | `OuariconPresetManager.h` (grep `inline bool OuariconPresetManager::savePresetToFile`) | confirmed |
| 5 | Presets normalised, sessions denormalised | yes | yes | module `getValue()`; JUCE APVTS `flushToTree`, `setNewState` | confirmed |
| 6 | ValueTree XML property becomes a string var | yes | yes | JUCE `NamedValueSet::setFromXmlAttributes` (`values.add ({ name, var (value) })`) | confirmed |
| 7 | Stepped snap moves 0 to about −4e-06 | yes | yes | JUCE `RangedAudioParameter::convertFrom0to1` wraps `snapToLegalValue` | confirmed |
| 8 | getLargeIntValue saturates | "saturates on overflow" | delegates to `atoll` / `_atoi64`; out of range is UB; saturation is a macOS libc result | JUCE `juce_CharPointer_UTF8.h` `getIntValue64` | changed (table G) |
| 9 | Reset to defaults before apply, meta first | yes | yes | `OuariconPresetManager.h` (grep `setParam(*rangedParam, rangedParam->getDefaultValue());`) | confirmed |
| 10 | Stale `<CustomState>` mechanism | yes | yes, unchanged in 1.1.1 | module `replaceState(fromXml)` plus JUCE fromXml appending children | confirmed |
| 11 | Stale-child affected consumers | 7 open (Bells, Contrabass, ReverseDelay, SpectralShaper, Strata, Tapestop, Wind) | 4 open (Bells, Contrabass, SpectralShaper, Wind) | callers intersection; Strata and Tapestop build their own tree; ReverseDelay sets no callbacks | changed (table G) |
| 12 | Module sanitises names | memory (path separator) says the fix lives only in O-Formant | the module sanitises everywhere since 1.0.2 and 1.0.4; 3 local copies only partly | `OuariconPresetManager.h` (grep `return name.replaceCharacters("/\\:", "___");`) | changed (table G) |
| 13 | Factory sentinel name `.factory_version` | memory (stale bank) | the module uses `.factory-version`; only O-Bells' own code uses `.factory_version` | `OuariconPresetManager.h` (grep `getChildFile(".factory-version")`); `plugins/O-Bells/Source/PluginProcessor.cpp` | changed (table G) |
| 14 | O-Bells factory table never converts (0 hits) | memory (skew, severe variant) | the O-Bells copy converts at write time | `plugins/O-Bells/Source/OuariconPresetManager.h` (grep `stored = rp->getNormalisableRange().convertTo0to1(value);`) | changed (historical; table G) |
| 15 | Local header copies | 7 copies, incl. O-Comp | 5 class copies: O-Bells, O-Formant, O-Prism, O-Strata, O-Polystutter; O-Comp uses ouaricon_add_module | `git grep -l -E '^class OuariconPresetManager$'` | changed (table G) |
| 16 | prev/next walk one sorted list; JS binds buttons to native | yes | yes | `OuariconPresetManager.h` (grep `presets.sort(true);`); `preset-manager.js` | confirmed |

## Table C: claim-check record (D8)

| Check | Result |
|---|---|
| (1) lint findings | before stamp: 1 `never-verified` (expected); after stamp: 0 findings |
| (2) JUCE symbols | `ValueTree::createXml`, `ValueTree::fromXml`, `NamedValueSet::setFromXmlAttributes`, APVTS `copyState`, `replaceState`, `flushToTree`, `setNewState`, `setDenormalisedValue`, `NormalisableRange::convertFrom0to1`, `convertTo0to1`, `snapToLegalValue`, `setSkewForCentre`, `RangedAudioParameter::convertFrom0to1`, `AudioParameterChoice` range, `String::getLargeIntValue` / `getIntValue64`, `File::createLegalFileName`: all found under `~/JUCE/modules` after `project(JUCE VERSION 8.0.15` hit in `~/JUCE/CMakeLists.txt` |
| (3) paths, tokens, counts | 51 path/token pairs hit at PIN (`git grep -c -F`); all backticked repo paths resolve (`git cat-file -e`); counts recomputed: 9 / 23 / 32 / 26 / 33 CMake, 5 class copies, 9 migration-hook users, 4 validated-apply users, 6 exposed, 2 stripped |
| (4) memory slugs | 18 slugs resolve (gate A7 silent); disagreements in table G |
| (5) lane B externals | n/a (lane A: 0 external rows, no URL) |
| (6) PD-10 8-word scan | gate A7: 3 overlaps found on the first full run, reworded, then clean |
| (7) PD-14 secrets | gate A4 clean |

## Table D: lint dispositions and D10(c) scan

| Item | Disposition |
|---|---|
| `never-verified` warn (pre-stamp) | cleared by D9 stamp (`last_verified: 2026-11-21`, `juce_version: "8.0.15"`) |
| Independent scan (`getLatencySamples`, `setLatencySamples *\(`, `getLatencyInSamples`, `DryWetMixer`, `IIR::Filter`, `Coefficients[^:]{0,20}::make`, `Synthesiser`, `processSamplesUp\|Oversampling`) | 0 hits; agrees with lint 0 |

## Table F: See-also requests and contradictions (for Phase 33)

| From doc · section | Link text or contradiction | Reason |
|---|---|---|
| `research/agpl-licensing-dependencies.md` · lic-juce-security-releases, "Preset files and WebView messages" row | link to preset-state-migration.md | the row names the preset manager's `JSON::parse`; this doc is where its load path is described |
| `research/test-gate-map.md` · state round-trip rows (ValueTree type loss, uint64, two-reopen) | link to preset-state-migration.md | the map gives the gate, this doc gives the mechanism |

No contradictions found in existing research docs.

## Table G: memory-vs-source disagreements and open defects

| Kind | Item | Source at PIN | Action |
|---|---|---|---|
| memory drift (EDGE-02) | `critical_preset_manager_stale_customstate_child` lists O-Strata, O-Tapestop, O-ReverseDelay as affected and gives the module version as 1.0.7 | Strata and Tapestop build their own session tree; ReverseDelay sets no callbacks; module 1.1.1 still has the defect | update memory: 4 open, 2 fixed |
| memory drift | `project_preset_manager_v102_rollout` gives the module as 1.0.6 and lists 7 header copies, including O-Comp | 1.1.1; 5 class copies; O-Comp on ouaricon_add_module | update memory |
| memory drift | `critical_preset_name_slash_path_separator` says the module builds paths from the raw name and only O-Formant sanitises | the module sanitises in every path; the local copies of O-Bells, O-Prism and O-Strata sanitise only in save; O-Polystutter's copy not at all | update memory |
| memory drift | `pattern_factory_bank_sentinel_makes_preset_gates_read_stale_bank` names the module sentinel `.factory_version` | the module uses `.factory-version`; `.factory_version` is O-Bells' own | update memory |
| memory refinement | `critical_juce_getlargeintvalue_clamps_unsigned_64` says JUCE saturates | JUCE calls `atoll` / `_atoi64`; out-of-range is undefined; saturation was observed on macOS | refine memory wording |
| memory historical | `pattern_factory_preset_normalized_ignores_skew` O-Bells "0 hits convertTo0to1" | the O-Bells copy now converts at write time | mark as fixed history |
| module doc drift | `modules/persistence/preset-manager/module.yaml` config `plugin_name` text says `~/Library/Application Support/{plugin_name}/Presets/` | code and README use `~/Library/<plugin>/Presets/` | fix the yaml text (module change, not this phase) |
| open defect (`/improve`) | stale `<CustomState>` child in O-Bells 4.9.4 (local copy), O-Contrabass 1.12.3, O-SpectralShaper 1.10.3, O-Wind 1.22.2 | no strip after `setStateFromXml`; callbacks set | `/improve` each, or the module root fix below plus a hand edit to the O-Bells copy |
| open defect (module) | `setStateFromXml` keeps the `<CustomState>` child in the live tree | `OuariconPresetManager.h` (grep `parameters.replaceState(juce::ValueTree::fromXml(*xml));`) | module fix (strip in `setStateFromXml`) reaches all 32 canonical consumers |
| open defect (module) | `savePresetToFile` has no factory guard | `OuariconPresetManager.h` | module or per-call-site guard; the nine-plugin call-site list in memory was not re-derived here |
| open defect (`/improve`, code reading) | raw-name file paths in local copies: O-Bells, O-Prism, O-Strata (load, delete, category and factory paths) and O-Polystutter (save, factory) | `plugins/O-Bells/Source/OuariconPresetManager.h` (grep `auto presetFile = categoryDir.getChildFile(preset.name + ".json");`) | sanitise when next touched; not reproduced |

## Table H: sources used beyond the manifest

| Path | Why |
|---|---|
| `modules/cmake/OuariconModules.cmake` | proves the ouaricon_add_module form compiles the canonical header |
| 21 plugin files (Sources rows marked shipped code / enforcing file) | evidence for each rule and the As Built rows, read at PIN |
| JUCE `juce_ValueTree.cpp`, `juce_NamedValueSet.cpp`, `juce_AudioProcessorValueTreeState.cpp`, `juce_RangedAudioParameter.cpp` (headless module), `juce_AudioParameterChoice.cpp`, `juce_CharPointer_UTF8.h`, `juce_File.cpp` | symbol implementations behind the four manifest headers |

## Table I: edge-probe and prohibition dispositions

| Item | Disposition |
|---|---|
| EDGE INFRA-03 / unclassified | flagged, unresolved by design. Acceptance rests on the gate and the D8 claim-check; the boundary facts (range widening, zero snap, uint64) were checked against code and JUCE as content |
| MUST NOT state memory's consumer list, defect status or version history as current fact | resolved: every count and open row re-derived at PIN; 6 memory claims changed (table G) |
| MUST NOT copy memory text or cite memory by path | resolved: gate A7 clean after 3 rewordings; memory cited by slug only |
| MUST NOT change plugins/, modules/, .github/ or an existing research doc | resolved: the commit names only `research/preset-state-migration.md` (gate A9 green) |

## Files Created/Modified

- `research/preset-state-migration.md` (new, 268 lines)

## Decisions Made

See `key-decisions` in the frontmatter.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Consumer count would have undercounted C++ consumers**
- **Found during:** Task 1
- **Issue:** the plan counted C++ consumers as CMakeLists naming `modules/persistence/preset-manager/cpp` (9). Twenty-three more plugins get the same header through `ouaricon_add_module(<target> preset-manager)`, which adds the module `cpp/` folder to the include path.
- **Fix:** As Built counts both forms (9 + 23, disjoint, 32), plus the JS (26) and union (33) tokens, and the 5 local class copies separately.
- **Files modified:** research/preset-state-migration.md
- **Commit:** 0625418c

**2. [Rule 1 - Bug] Three 8-word overlaps with memory (gate A7)**
- **Found during:** Task 2
- **Issue:** three phrases matched memory runs (two-reopen sequence, the sorted-list wording, the "L/R Pair Match" sentence).
- **Fix:** reworded; A7 clean on the next run.
- **Files modified:** research/preset-state-migration.md
- **Commit:** 0625418c

No gate defects found.

## Issues Encountered

None.

## Known Stubs

None.

## Threat Flags

None: documentation only.

## Next Phase Readiness

- Lane A continues with 32-06 (INFRA-04). Table G feeds Phase 33 EDGE-02 (memory) and `/improve` (the 4 open stale-child consumers, the module root fix, the save guard and the raw-name copies).

## Self-Check: PASSED

- FOUND: research/preset-state-migration.md
- FOUND: 0625418c (ancestor of HEAD)
