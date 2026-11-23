---
phase: 33-close-out-drift-guard-enforcement
plan: 11
subsystem: research-corpus
tags: [research-corpus, link-requests, d-14, census, rt-hub, host-hub, licensing-hub, i18n, zh-hans, test-gate-map, webview, stack]
status: complete

requires:
  - phase: 33-close-out-drift-guard-enforcement
    provides: "33-01/33-02: PIN 762c74d40376, PD-13/PD-14/PD-15 rules and the D-14 census rows with Owner plan 33-11; 33-06..33-10: link-sentence, in-place correction and census conventions"
provides:
  - "RT hub: rt-coeffs-make-rt lists `modules/effects/analog-eq-unit` and O-Marimba (open); rt-stock-synthesiser covers the MPE class (O-Contrabass, O-Formant open; O-Bowed not a row), adds O-Prism, moves O-simpleWavetable's Fixed-in to 1.0.0; rt-iir-default-ctor classifies O-MultiBandCompressor fixed; one Related sentence links voice-allocation, sampler-beatmaker and the gate map"
  - "Licensing hub, host hub, zh-Hans, gate map and WebView doc link the Phase 31/32 docs; zh-Hans count is 50 as of 2026-11-22, derived from PLUGINS.md"
  - ".planning/research/STACK.md JUCE upstream rows dated: 9.0.6 published 2026-11-19"
  - "Every 33-11 census row closed (25 applied)"
affects: [33-13, 33-17, 33-20, 33-21, 33-25]

actuals:
  tokens: 6215
  tasks: 3
  commits: 12
plan_head_before: abf4d3bc18117d90acb534b972e4b57c82272618
plan_head_after: 52ea057d908a1c5c669fef0c79d10f07e1dd0f02

tech-stack:
  added: []
  patterns:
    - "A hub matrix row is added only after `git grep -c -F <token> <PIN> -- <path>` returns 1 and the path is unchanged PIN..HEAD; the row cites the same token"
    - "A request whose named rows do not exist in the from-doc is applied at the nearest real row, and the sentence says the named rows are absent (LR32.P1.16)"
    - "A count correction in a stale_reason and its banner is one string replace asserted to hit exactly twice, so the two stay identical and the banner Word is untouched"

key-files:
  created:
    - .planning/phases/33-close-out-drift-guard-enforcement/deferred-items.md
  modified:
    - research/agpl-licensing-dependencies.md
    - research/juce8-realtime-safety-traps.md
    - research/host-format-quirks.md
    - research/i18n-zh-hans-localization.md
    - research/test-gate-map.md
    - research/cross-platform-webview-best-practices.md
    - .planning/research/STACK.md
    - .planning/phases/33-close-out-drift-guard-enforcement/33-MANIFEST.md

key-decisions:
  - "LR31.P2.14: juce::MPESynthesiser steals nothing by default (`shouldStealVoices { false }`, JUCE 8.0.15), so only owners that call setVoiceStealingEnabled(true) are rows: O-Contrabass and O-Formant; O-Bowed keeps the default and is not a row. The trap is code-read, not measured, and the hub says so"
  - "LR31.P2.17: O-MultiBandCompressor classified fixed, not just 'looks fixed'. Its filters are prepared first-order and seeded second-order after prepare, which alone would re-size on the audio thread, but prepareToPlay calls multibandProcessor.reset() and both phase-match reset() after the seed, so IIR::Filter::reset re-sizes on the host thread"
  - "LR31.P2.13: the module row cites only the alias token (`using IIRCoefficients`); the sentence records that the alias escapes the coeffs-make-rt `(?<!IIR)` lookbehind (checked in research-lint-rules.yaml)"
  - "LR32.P2.2: 50 is the deduplicated `## Plugin Registry` row count at the PIN (50 raw, no duplicates), matched by 50 LANGUAGES tables in 50 plugin directories; the As Built row's '49 of 49' is dated (Verified 2026-11-18 at 3241886d, which has 49 registry rows) and stays"
  - "LR32.P1.9: the host hub's release sentence says the release workflow runs no auval, after the CI doc's What CI runs today section contradicted the first draft"
  - "LR32.P2.3: STACK.md is a dated planning record, so the rows were dated rather than rewritten: master was 9.0.5 on 2026-11-17; 9.0.6 is a published tag since 2026-11-19"
  - "Hub anchor sets unchanged against the PIN for all three hubs; no plugin or module source edited"

requirements-completed: []  # LINT-04 advanced (33-11 rows closed); later 33 plans also declare it

coverage:
  - id: D1
    description: "Licensing hub links into ci-signing-notarization, preset-state-migration and juce9-clap-evaluation (tracer)"
    requirement: "LINT-04"
    verification:
      - kind: other
        ref: "Task 1 verify: lic-ok (validator, PD-13 gate, three links); anchors identical to the PIN; tracer re-run green"
        status: pass
    human_judgment: false
  - id: D2
    description: "RT hub: four links and five matrix corrections from source at the PIN"
    requirement: "LINT-04"
    verification:
      - kind: other
        ref: "Task 2 verify: hub-ok (validator, PD-13 gate, anchor diff empty, O-Prism and analog-eq-unit present); every cited token git grep -c = 1 at 762c74d40376"
        status: pass
    human_judgment: false
  - id: D3
    description: "Host hub, zh-Hans, gate map, WebView doc and STACK.md; census closed; corpus check"
    requirement: "LINT-04"
    verification:
      - kind: other
        ref: "Task 3 verify: six docs validator + PD-13 clean, bad links []; `all 49 plugins` count 0; pending 33-11 [] (25 owned rows, 10 fields each); check-research-corpus.sh exit 0 (130 docs, 130 indexed); test-phase33-close-out.sh PASS (0 skipped)"
        status: pass
    human_judgment: false

duration: 11 min
completed: 2026-11-22
---

# Phase 33 Plan 11: Hub and infrastructure doc links and corrections Summary

**All 25 of the plan's requests are applied. The RT hub's matrices now match the source at the PIN. `analog-eq-unit` and O-Marimba are listed as open coefficient-maker owners. The MPE class is no longer excluded: O-Contrabass and O-Formant turn stealing on and are open rows. O-Prism is added. O-simpleWavetable is fixed in 1.0.0. O-MultiBandCompressor is classified fixed from its reset-after-seed order. The licensing hub, host hub, zh-Hans doc, gate map and WebView doc link the Phase 31/32 docs. The zh-Hans count reads 50 as of 2026-11-22.**

## Performance

- **Duration:** ~11 min (03:02Z to 03:13Z, 2026-11-23 UTC; 2026-11-22 local)
- **Tasks:** 3 of 3
- **Files modified:** 9 (6 research docs, STACK.md, the manifest, a new deferred-items.md)
- **Commits:** 12 before this SUMMARY (7 single-doc commits, 5 manifest commits)

## Accomplishments

- PD-14 passed for the six research docs. Every subject since `8f348be1` carries a `(26..32[-NN])` scope, and `git status` was empty for each. STACK.md is covered in Deviations.
- Every link row was re-verified before its edit: the target exists, any fragment resolves, and 0 links were present. Every hub correction was re-read at the PIN with `git grep -c -F`, each token hit once, and all touched plugin and module paths are unchanged PIN..HEAD.
- The anchor sets of all three hubs are identical to the PIN. No code fence changed. The only prose lines removed were replaced by corrected versions: the IIR not-yet-classified sentence, the stock-synthesiser Applies-to sentence, the O-simpleWavetable row, the zh-Hans stale_reason and banner, and two STACK.md lines.

## D-14 ledger (33-11 rows)

| Row | Doc · section | Target / evidence | Outcome | Commit | Note |
|---|---|---|---|---|---|
| LR32.P1.10 | licensing · lic-juce-security-releases, Current pin | ci-signing-notarization | applied | bd4e8a29 | both build workflows read the pin file |
| LR32.P1.15 | licensing · surfaces table, Preset files row | preset-state-migration | applied | bd4e8a29 | the one apply pipeline every load runs |
| LR32.P1.18 | licensing · Revisit when | juce9-clap-evaluation | applied | bd4e8a29 | "written 2026-11-21"; verdict keeps the decision separate |
| LR31.P1.13 | RT · rt-coeffs-make-rt Applies to | analog-eq-modelling | applied | 9b3f8367 | in the module-row sentence |
| LR31.P1.26 | RT · rt-stock-synthesiser | sampler-beatmaker-design | applied | 9b3f8367 | one Related sentence |
| LR31.P1.27 | RT · rt-stock-synthesiser | voice-allocation-rt-safe-stealing | applied | 9b3f8367 | same sentence |
| LR32.P1.12 | RT · rt-stock-synthesiser | test-gate-map | applied | 9b3f8367 | group "Allocation / RT", no fragment |
| LR31.P2.13 | RT · coeffs matrix | `AnalogEQUnit.h` (grep `using IIRCoefficients`) | applied | 9b3f8367 | module + O-Marimba rows, open |
| LR31.P2.14 | RT · stock-synth Applies to | JUCE `juce_MPESynthesiser.cpp` (grep `usableVoicesToStealArray.clear();`) | applied | 9b3f8367 | O-Contrabass, O-Formant rows; O-Bowed off |
| LR31.P2.15 | RT · stock-synth matrix | `O-Prism/Source/PluginProcessor.h` (grep `struct PrismSynthesiser final`) | applied | 9b3f8367 | O-Prism row, open |
| LR31.P2.16 | RT · stock-synth matrix | `O-simpleWavetable/CHANGELOG.md` (grep `An allocation-free voice-steal port replaces`) | applied | 9b3f8367 | Fixed in 1.0.0 |
| LR31.P2.17 | RT · IIR matrix | `CrossoverNetwork.h` (grep `seedCoefficientStorage();`), `PluginProcessor.cpp` (grep `multibandProcessor.reset();`) | applied | 9b3f8367 | classified fixed |
| LR31.P1.4 | host · host-au-unrouted-sidechain-silence | sidechain-routing-and-detector-filtering | applied | 25653e21 | 1.0e-7 latch, key filters, link |
| LR31.P1.29 | host · host-dorico-note-expression | voice-allocation-rt-safe-stealing | applied | 25653e21 | per-note path comparison |
| LR32.P1.19 | host · host-dorico-note-expression | juce9-clap-evaluation | applied | 25653e21 | CLAP per-note tuning; no CLAP up to 9.0.6 |
| LR32.P1.9 | host · host-au-variant-shadowing | ci-signing-notarization | applied | 25653e21 | release workflow builds and signs, runs no auval |
| LR32.P1.13 | host · host-au-cache How to detect | test-gate-map | applied | 25653e21 | group "Block-size / host-shape" |
| LR32.P1.1 | zh-Hans · §6.1 | i18n-fr-localization | applied | ef1d189e | See also line |
| LR32.P1.2 | zh-Hans · §4 | i18n-fr-localization#width-budgets | applied | ef1d189e | heading slug exists |
| LR32.P1.14 | zh-Hans · §7 P-5 | test-gate-map | applied | ef1d189e | group "i18n lint / render" |
| LR32.P2.2 | zh-Hans · stale_reason, banner | PLUGINS.md registry 50 rows; 50 LANGUAGES tables | applied | ef1d189e | "as of 2026-11-22 all 50 plugins in PLUGINS.md" |
| LR32.P1.16 | gate map · after Block-size / host-shape | preset-state-migration | applied | bda9ef2f | named rows absent; tied to the VST3 round-trip row |
| LR32.P1.17 | gate map · after i18n lint / render | i18n-fr-localization | applied | bda9ef2f | lint codes, glossary, budgets, blind spots |
| LR32.P1.20 | WebView · header block | accessibility-webview-editors | applied | b569a970 | "Not covered: accessibility" line |
| LR32.P2.3 | STACK.md · JUCE upstream rows | juce9-clap-evaluation (grep `9.0.6 was published on 2026-11-19`) | applied | 0fa0e714 | dated, own commit |

Census outcomes: `b0436e92` (licensing), `16f0ae30` (RT hub), `ebf5ac1e` (host hub), `6583dfcc` (zh-Hans), `52ea057d` (the rest).

## Task Commits

1. **Task 1: licensing hub (tracer)**: `bd4e8a29` (doc), `b0436e92` (census)
2. **Task 2: RT hub**: `9b3f8367` (doc), `16f0ae30` (census)
3. **Task 3: five files, census closed, corpus check**: `25653e21`, `ef1d189e`, `bda9ef2f`, `b569a970` (docs), `0fa0e714` (STACK.md), `ebf5ac1e`, `6583dfcc`, `52ea057d` (census)

Tracer gate: auto mode was off and `human_verify_mode` was at its end-of-phase default, and the verify was automated-only. The tracer verify was re-run and passed (validator, three links), so the plan continued.

## Decisions Made

See `key-decisions` in the frontmatter.

## Deviations from Plan

### Process notes

**1. PD-14 on STACK.md**
- The one commit since `8f348be1` on `.planning/research/STACK.md` is `a7311da6` ("docs: complete v1.6 research ..."). It has no `(NN)` scope. It is this milestone's own research commit, made 15 minutes after the milestone start, and it wrote the lines this row corrects. It is not a foreign session's edit, and `git status` was clean, so the edit went ahead. This is recorded in the row's Evidence.

**2. LR32.P1.16's named rows do not exist**
- The gate map has no ValueTree type-loss, uint64 or two-reopen rows (grep 0). The link sits after the Block-size / host-shape table, next to the map's one state round-trip row (VST3, decoded values). The sentence names the three traps, O-Lyrica's `two_reopen.py` gate and the factory bank sentinel, and says the map has no rows of its own for those traps.

**3. Census committed per doc group (five manifest commits)**
- The census outcomes were committed after each doc group rather than in one batch, because the orchestrator flagged an unstable connection. Each commit names only the manifest.

**4. Out-of-scope discovery logged**
- `analog-eq-unit`'s `process()` also concatenates 16 parameter-ID strings per block, which is a second audio-thread allocation. The row did not name it and it is a module fix, so it went to the new `deferred-items.md` (route /improve). It is not in the hub.

**Total deviations:** 0 auto-fixed rule deviations; 4 process notes. **Impact:** none on gates or ledger.

## Issues Encountered

- `.claude/agent-memory/*`, `.claude/resource-index.json`, `modules/registry.yaml` and the untracked files were already dirty from other sessions. None of them was staged (PD-16).
- In zsh, the `$P:PLUGINS.md` form ran the `:P` modifier during the first count. It was rerun with `${P}:PLUGINS.md` (known trap). No file was affected.

## Verification

- Task 1: `lic-ok`. Anchor diff against the PIN is empty.
- Task 2: `hub-ok`. All 12 cited tokens hit once at the PIN, and the touched plugin and module paths are unchanged PIN..HEAD.
- Task 3: all six docs pass the validator and the PD-13 gate; bad links `[]`; `all 49 plugins` count 0; `pending 33-11 []` (25 owned rows, each 10 `|`-fields).
- `bash .claude/scripts/check-research-corpus.sh`: exit 0, PASS with 130 research docs, 130 indexed. CHECK 13 reports 27 reserved anchors.
- `bash .claude/scripts/tests/test-phase33-close-out.sh`: PASS (0 skipped).

## Next Phase Readiness

Ready for the next 33 plan. The content-cluster link requests (33-06 to 33-11) are now all ledgered. Plugin defects were left in the hubs as `open` rows, not fixed: the analog-eq-unit maker, the MPE steal allocation in O-Contrabass and O-Formant, and O-Prism's stock steal. They are /improve work.

## Self-Check: PASSED

- FOUND: all six research docs, STACK.md, 33-MANIFEST.md and deferred-items.md. Commits bd4e8a29, b0436e92, 9b3f8367, 16f0ae30, 25653e21, ebf5ac1e, ef1d189e, 6583dfcc, bda9ef2f, b569a970, 0fa0e714 and 52ea057d are ancestors of HEAD (`git rev-list --count abf4d3bc..52ea057d` = 12).
