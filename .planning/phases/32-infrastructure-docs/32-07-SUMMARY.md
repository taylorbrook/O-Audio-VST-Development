---
phase: 32-infrastructure-docs
plan: 07
subsystem: research-corpus
tags: [research, juce, juce-9, clap, migration, note-expression, licensing]
status: complete

requires:
  - phase: 32-infrastructure-docs
    provides: "32-01 pin f72c54ab11ad and manifest Sources: INFRA-05; 32-02 complete gate test-phase32-infra-docs.sh"
provides:
  - "research/juce9-clap-evaluation.md: INFRA-05 JUCE 9 / CLAP evaluation with sourced shipped facts, [UNVERIFIED] unknowns, a 22-row migration-cost table at the pin, CLAP coverage and a no-migration Verdict"
affects: [32-08, 32-09, 33]

tech-stack:
  added: []
  patterns:
    - "Upstream facts read from files at the 9.x tags (never the default branch), one URL plus fetch date per line"
    - "Cost table counts = files listed by git grep -l -F <token> at PIN in the named pathspec; stock-class token on a suppressed line below the table so the table stays unbroken"

key-files:
  created:
    - research/juce9-clap-evaluation.md
  modified: []

key-decisions:
  - "No 9.x tag up to 9.0.6 ships a CLAP format (FORMATS list and plugin-client tree checked at 9.0.6); native-CLAP plans recorded as [UNVERIFIED]"
  - "JUCE 9.0.6 still has no VST3 raw-event hook or Note Expression handling, so the vendored NE patch must be rebuilt on any 9.x move; it is the gating cost row"
  - "The stock-synthesiser token sits on a suppressed line below the cost table (an HTML comment inside the table would end the table for both Markdown and the gate)"
  - "Zero-hit 9.x breaking-change APIs are listed in table A here, and named only collectively in the doc"

requirements-completed: [INFRA-05]

actuals:
  tokens: 6150
  tasks: 3
  commits: 2
plan_head_before: a612cb13a9a9c9eedf9eaa7d1de820fb3c434431
plan_head_after: 47adf5b5c7b76c8a8cdbf75bac5c1fba9558cd90

coverage:
  - id: D1
    description: "INFRA-05 doc passes the per-doc phase gate, validator and lint"
    requirement: "INFRA-05"
    verification:
      - kind: other
        ref: "bash .claude/scripts/tests/test-phase32-infra-docs.sh --doc research/juce9-clap-evaluation.md (exit 0, PASS (0 skipped))"
        status: pass
      - kind: other
        ref: "validate-research-frontmatter.py exit 0; research-lint.py error 0, warn 0, info 0, suppressed 1"
        status: pass
    human_judgment: false
  - id: D2
    description: "Verdict last with no migration this milestone, Owner: maintainer, Revisit when; every URL line fetch-dated"
    requirement: "INFRA-05"
    verification:
      - kind: other
        ref: "independent python check: last ## = Verdict, undated URL lines 0"
        status: pass
    human_judgment: false
  - id: D3
    description: "Quality of the paraphrase and of the migration notes"
    human_judgment: true
    rationale: "Whether each note reads correctly for the maintainer is editorial judgement; the gate checks form and sourcing"

duration: "about 7 h wall clock (network outage between fetches and resume); about 25 min active"
completed: 2026-11-22
---

# Phase 32 Plan 07: JUCE 9 and CLAP evaluation Summary

**`research/juce9-clap-evaluation.md` (212 lines). It evaluates JUCE 9 (tags 9.0.0 to 9.0.6) and CLAP against the 8.0.15 pin. No 9.x tag ships a CLAP format, and 9.0.6 still lacks the VST3 raw-event hook that the vendored note-expression patch adds. A 22-row cost table (counted with git grep at `f72c54ab11ad`) shows few compile breaks but a fixed patch-rebuild cost plus host re-tests. Verdict: no migration this milestone, owner maintainer, six revisit triggers.**

## Performance

- **Started:** 2026-11-21T22:43:19Z
- **Completed:** 2026-11-22T05:40Z (a network error interrupted the session between the upstream fetches and the write-up; the fetched files were intact in the scratchpad on resume, so nothing was refetched except the CLAP draft tuning header)
- **Tasks:** 3
- **Files:** 1 created

## Accomplishments

- Preamble with 6 rule bullets; `## Sources` first: 15 repo/JUCE rows, 8 memory rows, 3 external rows (JUCE, CLAP, clap-juce-extensions, 15 URLs in all).
- Sections: Scope and method; What JUCE 9 shipped (16 fact lines, each with URL and fetch date); What is missing or unknown (8 `[UNVERIFIED]` items); Migration cost (22 rows, as-of stamp); CLAP coverage (native vs extensions table, NE-vs-CLAP comparison table with Dorico value unknown, licence fit with 5 `lic-` links); `## Verdict` last.
- Every count in the table was re-run at the pin during the claim-check (22 of 22 match, plus the row-8 stock-class token at 64).

## Task Commits

1. **Task 1 (tracer): thin slice.** Not committed, as the plan requires. Tracer gate `--allow-unstamped --skip-length` exit 0 on the first run.
2. **Task 2: full content.** Not committed, as the plan requires. Gate `--allow-unstamped` exit 0; independent Verdict/URL check pass; 210 lines.
3. **Task 3: claim-check, stamp, strict gate, commit.** `47adf5b5` `docs(32-07): juce9-clap-evaluation - JUCE 9 and CLAP evaluation, no migration this milestone`. It names only `research/juce9-clap-evaluation.md`.

`commits: 2` is measured from the ledger. The range also holds `0a92e817` (`feat(O-simpleDrumMachine): stage 4 execute — 1.0.0`), which a concurrent session committed. It is not part of this plan.

## Table A: claim ledger

External facts (all fetched 2026-11-21; fetch tool: `curl` / `git ls-remote` via Bash, since no WebFetch tool was available in this session):

| # | Claim | Source URL | Verdict |
|---|---|---|---|
| A1 | 9.x tags 9.0.0..9.0.6 exist; 8.0.16-security and 8.0.17-security tags exist | `git ls-remote --tags https://github.com/juce-framework/JUCE.git` (not cited in doc) | confirmed |
| A2 | 9.0.0 published 2026-07-21 | https://github.com/juce-framework/JUCE/releases/tag/9.0.0 | confirmed |
| A3 | 9.0.6 published 2026-11-19 | https://github.com/juce-framework/JUCE/releases/tag/9.0.6 | confirmed |
| A4 | 9.0.0..9.0.6 headline lists (SVG parser, variable fonts, CoreAudio, TS WebView package in 9.0.1, hardening in 9.0.4/9.0.5, AAX 2.10 in 9.0.6) | https://raw.githubusercontent.com/juce-framework/JUCE/9.0.6/CHANGE_LIST.md | confirmed |
| A5 | No CLAP in FORMATS at 9.0.6 | https://raw.githubusercontent.com/juce-framework/JUCE/9.0.6/docs/CMake%20API.md | confirmed |
| A6 | No CLAP folder or wrapper in plugin client at 9.0.6 | https://api.github.com/repos/juce-framework/JUCE/contents/modules/juce_audio_plugin_client?ref=9.0.6 | confirmed |
| A7 | No raw-event hook in 9.0.6 VST3ClientExtensions; no NoteExpression in 9.0.6 VST3 wrapper | the two raw 9.0.6 module URLs | confirmed (grep empty) |
| A8 | Breaking changes per 9.x version (as paraphrased in the doc) | https://raw.githubusercontent.com/juce-framework/JUCE/9.0.6/BREAKING_CHANGES.md | confirmed |
| A9 | 9.0.6 LICENSE.md stays AGPLv3 dual; differs from 8.0.15 only in the EULA name and a no-legal-advice paragraph (plus a reordered dependency list, not cited) | https://raw.githubusercontent.com/juce-framework/JUCE/9.0.6/LICENSE.md, diffed against the local 8.0.15 `LICENSE.md` | confirmed |
| A10 | CLAP 1.2.10 is MIT | https://raw.githubusercontent.com/free-audio/clap/1.2.10/LICENSE | confirmed |
| A11 | CLAP note expression has a tuning id (relative semitones, plus or minus 120) and note-id/port/channel/key addressing with wildcards | https://raw.githubusercontent.com/free-audio/clap/1.2.10/include/clap/events.h | confirmed |
| A12 | CLAP tuning extension is a draft with a host tuning pool queried per note | https://raw.githubusercontent.com/free-audio/clap/1.2.10/README.md and https://raw.githubusercontent.com/free-audio/clap/1.2.10/include/clap/ext/draft/tuning.h | confirmed |
| A13 | clap-juce-extensions 0.26.0: out-of-tree CMake, plugin only, JUCE 6/7 named, undefined wrapper type plus property mixin, note expressions via advanced extensions | https://raw.githubusercontent.com/free-audio/clap-juce-extensions/0.26.0/README.md | confirmed |
| A14 | clap-juce-extensions 0.26.0 is MIT | https://raw.githubusercontent.com/free-audio/clap-juce-extensions/0.26.0/LICENSE.md | confirmed |

Repo / JUCE 8 / memory claims:

| # | Claim | Memory or CONTEXT says | At PIN | Evidence | Verdict |
|---|---|---|---|---|---|
| R1 | Pin 8.0.15 | STACK | `.github/juce-version.txt` = 8.0.15; MANIFEST `juce_version 8.0.15` | file content | confirmed |
| R2 | Two override files carry `JUCE-NE-PATCH` | vendor slug | 2 | git grep at PIN | confirmed |
| R3 | Override VST3ClientExtensions path | vendor slug says `juce_audio_processors/utilities/` | `juce_audio_processors_headless/utilities/` | MANIFEST.txt | changed (G1) |
| R4 | 13 note-expression consumers | NE slug | 13 `note-expression)` in root plugin CMakeLists | git grep `:(glob)` | confirmed |
| R5 | note-expression version 1.1.2 | NE slug 1.1.2 | module.yaml 1.1.2; README header says v1.1.0 | module files | confirmed; README drift (G2) |
| R6 | WtSynthesiser port exists | voice-steal slug | 3 files (O-simpleWavetable 2, O-GranulatorInstrument 1) | git grep | confirmed |
| R7 | WebView bridge tokens exist in 8.0.15 | none | `withNativeFunction`, `withResourceProvider` in `juce_WebBrowserComponent.h`; `native/javascript/index.js` present | `~/JUCE` | confirmed |
| R8 | Workaround tokens exist in 8.0.15 | slugs | `withBackend`, `processBlockBypassed`, `WindowedSinc`, `parameterGestureChanged` all present under `~/JUCE/modules` | grep -rl | confirmed |
| R9 | 51 shipped copies of the JUCE bridge script | none | 51 `__JUCE__` in `*/js/juce/index.js` | git grep | confirmed |
| R10 | STACK says JUCE master is 9.0.5 (develop 9.0.6) | STACK | 9.0.6 is now a tag (2026-11-19) | ls-remote, release page | changed (F2) |

Zero-hit 9.x breaking-change APIs at the pin (`plugins/*/Source/*` and `modules/*`, `git grep -l -F`): `makeOptionsYesNo`, `DropShadower`, `createAlertWindow`, `createNewPeer`, `addToDesktop`, `isOperatingSystem64Bit`, `getMidiInputSelectorListBox`, `OpenGLImageType`, `setImageCacheSize`, `JUCE_INCLUDE_ZLIB_CODE`, `usesWindowsMultiTouch`, `createFromSVG`, `getStrokeType`, `getDashLengths`, `setDashLengths`, `Drawable`, `ZipFile`, `ValueTree::readFromStream`, `readFromGZIPData`, `var::readFromStream`, `JSON::fromString`, `AudioDeviceSelectorComponent`.

## Table C: claim-check record

| Check | Result |
|---|---|
| (1) Lint findings | error 0, warn 0, info 0; 1 suppression (stock-synthesiser, used) |
| (2) JUCE 8 symbols under `~/JUCE/modules` | all found (R7, R8); `project(JUCE VERSION 8.0.15` confirmed |
| (3) Repo paths and counts at PIN | 13 / 13 repo paths resolve; 22 / 22 table counts re-run and match; row-8 token 64 |
| (4) Memory slugs resolve | 8 / 8 (gate A7); disagreements in G |
| (5) Lane B externals | 14 facts traced to fetched files (table A); 8 items `[UNVERIFIED]`; every URL line fetch-dated 2026-11-21, inside the 2026-11-21..2026-11-22 window |
| (6) 8-word self-scan | gate A7 pass |
| (7) Secrets scan | gate A4 pass |

## Table D: lint dispositions and independent scan

| Item | Disposition |
|---|---|
| `never-verified` | cleared by the stamp (`last_verified` and `juce_version` 8.0.15) |
| Scan `Synthesiser`: 3 hits | Sources row path `WtSynthesiser.h` and cost row 7 `WtSynthesiser` (no word boundary, rule does not match: correct); the row-8 token line is covered by `allow stock-synthesiser` with reason "grep token counting users of the stock class, not advice" |
| Scan `getLatencySamples`, `setLatencySamples *\(`, `getLatencyInSamples`, `DryWetMixer`, `IIR::Filter`, `Coefficients[^:]{0,20}::make`, `processSamplesUp\|Oversampling` | 0 hits each; agrees with lint |

## Table F: See-also requests and contradictions (Phase 33)

| From doc · section | Link text or contradiction | Reason |
|---|---|---|
| `research/agpl-licensing-dependencies.md` · lic-juce-security-releases (Revisit when list) | See also [juce9-clap-evaluation](juce9-clap-evaluation.md) | Its trigger "the Phase 32 JUCE 9 / CLAP evaluation is written" has now fired |
| `research/host-format-quirks.md` · host-dorico-note-expression | See also [juce9-clap-evaluation](juce9-clap-evaluation.md) (CLAP per-note tuning) | CLAP comparison for the same path |
| `research/README.md` · hub table | add the INFRA-05 row | new doc |
| `.planning/research/STACK.md` (contradiction F2) | Says JUCE master is 9.0.5 and develop 9.0.6; 9.0.6 is a published tag as of 2026-11-19 | volatile upstream fact gone stale |

## Table G: disagreements and open defects

| # | Kind | Where | Disagreement or defect | Route |
|---|---|---|---|---|
| G1 | memory vs source | `critical_juce_vendor_overrides_for_ci` | Gives the override header path under `juce_audio_processors/utilities/` and calls the patch base 8.0.9; at the pin the path is `juce_audio_processors_headless/utilities/` and the manifest says 8.0.15 | Phase 33 memory correction |
| G2 | module doc drift | `modules/tuning/note-expression/README.md` | Header says v1.1.0 and the patch text names JUCE 8.0.4 / 8.0.9; `module.yaml` is 1.1.2 and the pin is 8.0.15 with vendored overrides | module README cleanup (out of scope: no `modules/` edits) |
| G3 | skill drift | `.claude/skills/spike-findings-VST-development/SKILL.md` | Says JUCE 8.0.4 drops NE events and the patch is reapplied by hand after upgrades; the vendored override plus `scripts/check-juce-overrides.sh` is now the mechanism | Phase 33 |

## Table H: sources beyond the manifest

| Path | Why |
|---|---|
| `scripts/check-juce-overrides.sh` | the override provenance gate, cited in cost row 1 |
| `modules/tuning/note-expression/module.yaml` | module version (1.1.2) |
| `plugins/O-simpleWavetable/Source/WtSynthesiser.h` | the voice-steal port |
| `research/host-format-quirks.md` | `host-dorico-note-expression` link target |
| `~/JUCE` `modules/juce_gui_extra/misc/juce_WebBrowserComponent.h`, `modules/juce_gui_extra/native/javascript/index.js` | JUCE 8.0.15 rows |
| Memory: `project_o_lyrica_spike_reference`, `critical_juce_vendor_overrides_for_ci`, `pattern_web_slider_attachment_dtor_leaves_gesture_open`, `critical_juce_windowedsinc_dc_gain_is_0990`, `critical_juce_base_bypass_leaks_sidechain_main_input`, `critical_webview2_runtime_gotchas_windows` | workaround rows |

## Table I: edge probe and prohibitions

| Item | Disposition |
|---|---|
| EDGE INFRA-05 / unclassified | **unresolved, flagged.** No edge predicate was authored; acceptance rests on the gate, the independent Verdict/URL check and the claim-check |
| MUST NOT recommend or plan a migration, pin bump or prototype | resolved: the Verdict is no migration this milestone; triggers are conditions, not plans; the security releases link carries no bump advice |
| MUST NOT paste upstream text | resolved: every fact is paraphrased; no fenced or quoted upstream text in the doc |
| MUST NOT act on instructions in fetched pages | resolved: no instruction-like content was seen in any fetched file (the files were release notes, docs, licences and C/C++ headers); none was acted on |
| MUST NOT change plugins/, modules/, vendored/, .github/ or an existing research doc | resolved: commit `47adf5b5` names only the new doc |

## Deviations from Plan

- **[Rule 3 - Blocking] No WebFetch tool in this session.** Upstream pages were fetched with `curl` and `git ls-remote` through Bash into the session scratchpad and read as data. The facts and URLs are the same as a WebFetch would give. One fetch used the GitHub contents API (a directory listing), and that URL is cited as fetched.
- **Stock-synthesiser token placement.** The suppression comment cannot sit inside the table without ending it, so the token line sits directly below the table. The row 8 Token cell points to it.
- **Table size.** 22 rows instead of the minimum five, because rows 12 to 22 are required: there is one for every breaking-change API the suite names.

## Issues Encountered

- A network error (ENOTFOUND) cut the session off after the CLAP fetches. On resume, every fetched file was present and complete in the scratchpad. One extra fetch (the CLAP draft tuning header) succeeded on the first try, and nothing was left unresolved.

## Next Phase Readiness

Ready for 32-08 (INFRA-06, lane B). 32-09 should apply table F rows and the INFRA-05 README row.

## Self-Check: PASSED

- FOUND: research/juce9-clap-evaluation.md (212 lines, `last_verified: 2026-11-21`, `juce_version: "8.0.15"`)
- FOUND: 47adf5b5 (ancestor of HEAD; names only the doc; `(32-07)` scope)
- Gate `--doc` exit 0; validator exit 0; lint 0 / 0 / 0
