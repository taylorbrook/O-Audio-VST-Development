---
phase: 29-correction-pass-by-cluster
plan: 15
subsystem: research-corpus
tags: [research, licensing, agpl, framework-updates, repo-audit, i18n, zh-hans, coverage-audit, frontmatter, as-built, juce-8.0.15]

requires:
  - phase: 29-01
    provides: "29-MANIFEST.md ownership, 29-FACT-HITS.tsv, 29-gate.py, cluster protocol P0-P12"
  - phase: 28-hub-docs
    provides: "lic- anchors in agpl-licensing-dependencies.md, rt-latency-override in juce8-realtime-safety-traps.md"
provides:
  - "framework-updates-2026-07: frontmatter (leaves the validator baseline), historical banner, As Built for the 8.0.9 -> 8.0.14 -> 8.0.15 path, ANIRA / ORT, nanoflann / umappp and pluginval; two anira IN-01 findings and the renamed-patch path suppressed with historical reasons"
  - "licensing-distribution: pre-AGPL copy protection, activation, offline activation, fingerprinting, licence-file, trial, licence-check, activation-limit and anti-piracy sections removed; project position links lic-agpl-position / lic-pwyw; signing table replaced by a CI / memory pointer; update checker fixed and compiled; current, stamped"
  - "plugin-development-without-juce: Starter-tier judgement and 'proprietary' VST3 SDK replaced by lic-juce-licence-tiers / lic-vst3-sdk-licence links; plugin counts 49 with as-of stamp; current, stamped"
  - "repo-modernization-audit-2026-09-21: historical, As Built with 18 done / open rows re-verified at HEAD"
  - "i18n-zh-hans-localization: as-built-noted, summary reworded as the pre-rollout plan, As Built (rollout closed 2026-09-07 at 44 of 44; 49 of 49 today)"
  - "coverage-audit: snapshot, minimal As Built; four latency-override errors cleared by hub links"
  - "29-15-FACT-CLASS.tsv (139 rows) and link-requests-3b.md (no requests)"
affects: [29-24, phase-33]

actuals:
  tokens: 20900
  tasks: 3
  commits: 7
plan_head_before: fe5dfd6320fcf67807930ac00510f8b6725151b3
plan_head_after: ca86c96c8e4295801ee16dc86c1bd71161d118ef

tech-stack:
  added: []
  patterns:
    - "A historical doc's dead repo path or July-2026 dep version on a prose line is suppressed with a historical-record reason so the hit line stays byte-identical (G10); in a table row, where an HTML comment would break the table, the backticks are removed instead (only on lines with no fact hits)"
    - "A licensing spoke states the project position in one sentence with lic- links and deletes the sections that advise DRM / activation; generic industry description stays with an as-of line"

key-files:
  created:
    - .planning/phases/29-correction-pass-by-cluster/29-15-FACT-CLASS.tsv
    - .planning/phases/29-correction-pass-by-cluster/link-requests-3b.md
  modified:
    - research/framework-updates-2026-07.md
    - research/licensing-distribution.md
    - research/plugin-development-without-juce.md
    - research/repo-modernization-audit-2026-09-21.md
    - research/i18n-zh-hans-localization.md
    - research/coverage-audit.md

key-decisions:
  - "licensing-distribution keeps only industry description (licensing models, channels, installers, update check, pricing) and deletes every section whose subject is copy protection, activation, fingerprinting, licence files, trials, licence checks or anti-piracy (D-34); sections renumbered 1-6"
  - "framework-updates' dead patch path is suppressed (reason cites rename commit 7306ca72), not de-backticked, because line 127 carries three fact hits and must stay byte-identical as historical"
  - "repo-modernization-audit's dead .claude paths sit in a table row with no fact hits, so the backticks were removed (a suppression comment would have split the table)"
  - "coverage-audit's O-Lyrica -> vocal synthesis mapping (sibling 29-13 FYI) was wrong even on 2026-03-07 (O-Lyrica was already a harp); recorded in As Built, body untouched (D-25, snapshot)"
  - "i18n-zh-hans keeps its 2026-09-01 last_verified and gets no juce_version: it is as-built-noted and its body was not claim-checked (D-14)"

patterns-established:
  - "Licensing spoke shape: one project-position sentence linking lic-agpl-position and lic-pwyw; signing material is a pointer to .github/workflows/build-and-release.yml plus memory pattern_apple_signing_secrets_new_repo_ladder"

requirements-completed: [FIX-01, FIX-02, FIX-03, STAT-01, STAT-02, STAT-03]

coverage:
  - id: D1
    description: "framework-updates-2026-07 has frontmatter, status historical, banner and As Built; its validator failure and three lint findings are resolved; 81 hits classed historical"
    requirement: STAT-03
    verification:
      - kind: other
        ref: "python3 .claude/hooks/validators/validate-research-frontmatter.py research/framework-updates-2026-07.md -> exit 0"
        status: pass
      - kind: other
        ref: "python3 .planning/phases/29-correction-pass-by-cluster/29-gate.py --plan 29-15 --only research/framework-updates-2026-07.md -> fails=0 (G10 81 rows)"
        status: pass
    human_judgment: false
  - id: D2
    description: "licensing-distribution and plugin-development-without-juce carry no pre-AGPL advice and link lic- anchors"
    requirement: FIX-03
    verification:
      - kind: other
        ref: "grep -c 'agpl-licensing-dependencies.md#lic-' -> 4 and 5; grep -ci 'unacceptable for most commercial' -> 0; grep -c 'proprietary Steinberg' -> 0"
        status: pass
      - kind: other
        ref: "git diff | grep '^+' for 10-char uppercase tokens, 'Developer ID Application', emails -> no match (T-29-31)"
        status: pass
    human_judgment: true
    rationale: "Which industry-description sections may stay in a licensing spoke under D-34 is a judgement; table A lists each section kept or deleted for review"
  - id: D3
    description: "update checker snippet in licensing-distribution compiles against JUCE 8.0.15"
    requirement: FIX-03
    verification:
      - kind: other
        ref: "scratchpad 29-15/harness/update_checker.cpp: xcrun clang++ -std=c++20 -fsyntax-only against ~/JUCE/modules 8.0.15 -> exit 0; negative control createInputStreamX -> error"
        status: pass
    human_judgment: false
  - id: D4
    description: "repo-modernization-audit historical with As Built done / open table; i18n-zh-hans as-built-noted; coverage-audit snapshot with its four latency-override errors cleared"
    requirement: STAT-01
    verification:
      - kind: other
        ref: "grep -c '^## As Built$' research/repo-modernization-audit-2026-09-21.md -> 1; grep -c '^status: snapshot$' research/coverage-audit.md -> 1; research-lint on coverage-audit -> 0 findings"
        status: pass
    human_judgment: false
  - id: D5
    description: "Plan gate over all six docs"
    requirement: FIX-02
    verification:
      - kind: other
        ref: "python3 .planning/phases/29-correction-pass-by-cluster/29-gate.py --plan 29-15 -> SUMMARY plan=29-15 docs=6 fails=0"
        status: pass
    human_judgment: false

duration: 10min
completed: 2026-11-18
status: complete
---

# Phase 29 Plan 15: Cluster 3b (Licensing, Framework, Repo Audit, i18n, Corpus Audit) Summary

**licensing-distribution drops its DRM / activation / trial playbook (758 lines removed) for one AGPL pay-what-you-want sentence linking the hub, plugin-development-without-juce links lic-juce-licence-tiers and lic-vst3-sdk-licence instead of judging the Starter tier and calling the VST3 SDK proprietary, framework-updates-2026-07 gains frontmatter and an As Built for 8.0.9 -> 8.0.14 -> 8.0.15, the repo audit gets an 18-row done / open table, the zh-Hans plan is marked built (44 of 44 on 2026-09-07), and coverage-audit becomes a 2026-03-07 snapshot with its four latency-override errors cleared.**

## Performance

- **Duration:** 10 min
- **Started:** 2026-11-19T02:00:51Z
- **Completed:** 2026-11-19T02:10:29Z
- **Tasks:** 3
- **Files modified:** 8 (6 research docs, 2 phase artifacts)

## Accomplishments

- framework-updates-2026-07 leaves the validator baseline: frontmatter (created 2026-07-19 from its first commit), `status: historical`, banner, and an As Built that records what shipped: JUCE 8.0.14 (78bb0ecd), 8.0.15 (eac138d0), the headless-module NE re-base (981718d2), the patch rename (7306ca72), ANIRA v2.1.0 (a697e717) and nanoflann 1.10.1 / umappp v3.3.2 (d7dda1b7). It also notes that pluginval 1.0.4 was the local install while CI downloads v1.0.3.
- licensing-distribution now describes the industry only. The project position is one sentence with lic-agpl-position and lic-pwyw links. The signing rows are replaced by a pointer to `build-and-release.yml` (grep `Codesign Plugins`) and memory `pattern_apple_signing_secrets_new_repo_ladder`. No team ID, identity or email is written.
- plugin-development-without-juce: the tier table and the "unacceptable for most commercial plugins" judgement are replaced by a lic-juce-licence-tiers link. The VST3 SDK is described as MIT since 3.8, with the lic-vst3-sdk-licence link. "18 plugins" and "35 plugins" now read 49 with an as-of stamp. The licence-cost reason in §5 now reads "no licensing cost".
- repo-modernization-audit-2026-09-21: every Apply Later item was re-verified at HEAD. 10 are done (with commit), 1 shipped differently, and 7 are open.
- i18n-zh-hans-localization: as-built-noted, with the summary reworded as the pre-rollout plan. As Built records the rollout close, the mt / bt split, the shipped gates, and the EB Garamond webfont that breaks §3.1's premise.
- coverage-audit: snapshot banner, minimal As Built, and the four `getLatencySamples() const override` cells replaced by `[rt-latency-override](juce8-realtime-safety-traps.md#rt-latency-override)`.

## Task Commits

1. **Task 1: framework-updates-2026-07 end to end** - `7e417aae` (docs)
2. **Task 2a: licensing-distribution** - `a60cfc86` (docs)
3. **Task 2b: plugin-development-without-juce** - `e68f03bd` (docs)
4. **Task 3a: repo-modernization-audit-2026-09-21** - `3241886d` (docs)
5. **Task 3b: i18n-zh-hans-localization** - `17a33db8` (docs)
6. **Task 3c: coverage-audit** - `237f52e9` (docs)
7. **Plan close: FACT-CLASS.tsv + link-requests-3b.md** - `ca86c96c` (docs)

**Plan metadata:** recorded in the final docs commit.

Tracer gate (Task 1): the validator and `--only` gate were re-run after the commit, both exit 0, so expansion went ahead.

## P5 claim-check record (the two current docs)

| Doc | P4 lint | JUCE symbols (8.0.15) | Repo paths / versions / counts | Plugin / module statements |
|---|---|---|---|---|
| licensing-distribution | no pattern findings at start or close; never-verified fixed by the stamp | kept fence: `Thread`, `stopThread`, `threadShouldExit`, `URL`, `URL::InputStreamOptions`, `ParameterHandling::inAddress`, `withConnectionTimeoutMs`, `createInputStream`, `readEntireStreamAsString`, `JSON::parse`, `var::getProperty`, `MessageManager::callAsync`; all present (compiled). Removed fences were not read further (deleted with their sections) | `.github/workflows/build-and-release.yml` and grep token `Codesign Plugins` exist; memory slug resolves (lint memory-slug-missing 0) | none (the doc names no plugin) |
| plugin-development-without-juce | staleness warns fixed by the stamp; no pattern findings | no code fences; prose symbols `AnimatedPosition`, `UnitTest`, `AudioProcessorValueTreeState::SliderAttachment`, `WebBrowserComponent`, `AudioPluginHost` (extras) present; no CLAP client in `juce_audio_plugin_client`, so "JUCE does not support CLAP natively" holds for 8.0.15 | 49 plugins from deduplicated `PLUGINS.md`; size-table plugin names checked against `PLUGINS.md` (O-SimpleReverb corrected to O-simpleReverb) | sizes are a February 2026 measurement, now labelled as such and not re-measured |

## Table A: Audit-row re-verification

| Doc | Audit row (AUDIT-2026-11-17) | Token / hits at start | Verdict |
|---|---|---|---|
| framework-updates-2026-07 | plans 8.0.9 -> 8.0.14; done 78bb0ecd, then 8.0.15 eac138d0 | `8.0.14`: 14 lines | confirmed (commits checked with `git show --stat`) |
| framework-updates-2026-07 | claims pluginval 1.0.4, CI downloads 1.0.3 | `1.0.4`: 3; `v1.0.3` in both workflows | confirmed: 1.0.4 was the local install; recorded in As Built |
| framework-updates-2026-07 | "37 plugins" | `37 plugins`: 2 | confirmed; historical (As Built gives 49) |
| framework-updates-2026-07 | no frontmatter (CL) | validator exit 2 | confirmed, fixed |
| framework-updates-2026-07 | "superseded" (C3) | n/a | changed: historical per D-18 (no replacement doc) |
| licensing-distribution | DRM / iLok / activation (:140, :364, :952) | `iLok` 3, `activation` 40+ | confirmed, deleted (sections below) |
| licensing-distribution | signing table (:762) ignores the 4-rung ladder | `Code signing \| Apple Developer ID`: 1 | confirmed; replaced by the CI / memory pointer |
| plugin-development-without-juce | :82 / :88 Starter tier vs AGPL | `unacceptable for most commercial`: 1 | confirmed; the hub also corrects the tier table (Starter limit $20,000, Educational no limit), so the table went too |
| plugin-development-without-juce | :94 VST3 SDK "proprietary" | `proprietary Steinberg`: 1 | confirmed; MIT since 3.8 per lic-vst3-sdk-licence |
| plugin-development-without-juce | JUCE 8.0.4 | frontmatter 1 | confirmed, stamped 8.0.15 |
| repo-modernization-audit | DONE / OPEN lists (C3) | 15 Apply Later items | confirmed, with one change: the audit's "index.js drift 37/5/7" reads 32 / 5 / 2 copies at HEAD (3 variants, still open) |
| i18n-zh-hans-localization | pre-rollout plan (43 plugins, en/fr); closed 2026-09-07 at 44/44, 5,789 rows | `43`: many | confirmed by 6399b9ec; 49 of 49 tables declare zh-Hans today |
| coverage-audit | audits 23 plugins; 49 exist | `23 plugins`: 1 | confirmed |
| coverage-audit | 4 latency-override errors (lint) | 4 table cells | confirmed, fixed |

**licensing-distribution, section by section (D-34):**

| Section (original numbering) | Kept / deleted | Reason |
|---|---|---|
| Executive Summary | rewritten | its Key Findings recommended activation, fingerprinting and trials; now industry scope plus the project-position sentence |
| Table of Contents | rewritten | follows the new numbering |
| §1 Licensing Models (1.1-1.4) | kept | industry description; an as-of 2026-03 line and a "not this project's path" line added |
| §2 Copy Protection Approaches (2.1-2.3, iLok row, serial and fingerprint code) | deleted | advises copy protection |
| §3 Activation Flows (3.1-3.3) | deleted | advises activation |
| §4 Machine Fingerprinting | deleted | serves activation only |
| §5 License File Format (RSA-signed licence code, storage) | deleted | serves activation only |
| §6 Online Activation Server (API, rate limiting, JUCE HTTP client) | deleted | advises an activation server |
| §7 Offline Activation (challenge-response, QR) | deleted | advises activation |
| §8 Trial Management (8.1-8.3) | deleted | advises trials and anti-tamper |
| §9 License Check Architecture | deleted | licence check in the processor |
| §10 Handling License Failures | deleted | serves the licence check only |
| §11 Cross-Platform Considerations | deleted | machine-ID / licence-file rows serve activation; its code-signing / notarisation rows are the signing table, replaced by the new §3.4 pointer |
| §12 Distribution Channels | kept as §2 | industry description; as-of line on commissions |
| §13 Installer Design | kept as §3, plus §3.4 signing pointer | generic installer layout and cache clearing |
| §14 Update Management | kept as §4 | code fixed (table B, table G); "new license may be required" removed from semver Major |
| §15.1 Pricing Strategies | kept as §5.1 | industry description; as-of line and the project's PWYW note |
| §15.2 Activation Limits | deleted | advises activation limits |
| §16 Anti-Piracy vs. User Experience | deleted | its "Just Right" column advises online activation and trials; 16.2 / 16.3 only frame DRM choices and activation metrics |
| §17 References | trimmed as §6 | RSAKey / OnlineUnlock / Keystone / iLok / Let's Encrypt-for-activation entries removed with their sections; hub links added |

## Table B: Snippet compile record (D-03)

Harness: session scratchpad `29-15/harness/update_checker.cpp` (not committed). The file was type-checked with `xcrun clang++ -std=c++20 -x objective-c++ -fsyntax-only -Wall` against `~/JUCE/modules` 8.0.15 (`juce_core`, `juce_events`). That means compiled, not linked. A negative control had to fail.

| Doc | Locating token | Fix type | Record |
|---|---|---|---|
| licensing-distribution §4.1 | `class UpdateChecker : public juce::Thread` | in place | compiled (8.0.15, 2026-11-18), 0 warnings; negative control `createInputStreamX` -> error. The original did not compile: its lambda called an undeclared member `showUpdateNotification` |

No other fence was corrected. The deleted sections' 13 C++ fences were removed with their sections (P3: code that only serves removed sections is removed). The five other docs have no corrected fences. No Corrected callout was written: the update-checker fix has no hub anchor, and the coverage-audit cells are table links, not code.

## Table C: Finding dispositions (D-05, D-07)

| Doc | Line (at start) | Rule | Severity | Disposition |
|---|---|---|---|---|
| framework-updates-2026-07 | 1 | never-verified | warn | resolved: frontmatter added, historical (staleness not reported for it) |
| framework-updates-2026-07 | 41 | dep-version-mismatch | warn | suppressed: historical record of the July 2026 pin (27 IN-01) |
| framework-updates-2026-07 | 57 | dep-version-mismatch | warn | suppressed: ORT number coupled to the latest ANIRA tag, not an ANIRA pin (27 IN-01 known false positive) |
| framework-updates-2026-07 | 127 | repo-path-missing | error | suppressed: historical name of the patch renamed in 7306ca72; rename cited in As Built |
| licensing-distribution | 1 | never-verified | warn | fixed: stamped 2026-11-18 / 8.0.15 |
| plugin-development-without-juce | 4 | age-stale | warn | fixed: stamped |
| plugin-development-without-juce | 5 | juce-version-stale | warn | fixed: stamped 8.0.15 |
| repo-modernization-audit | 1 | never-verified | warn | resolved: historical |
| repo-modernization-audit | 88 | repo-path-missing | error | fixed: backticks removed from the dead path. That exposed a second dead path, `.claude/CLAUDE.md`, on the same line, which was also de-backticked. The As Built row names both as open |
| i18n-zh-hans-localization | 1 | never-verified | warn | kept: as-built-noted; the body was not claim-checked, so no stamp (D-14). The gate allows it |
| coverage-audit | 1 | never-verified | warn | resolved: snapshot |
| coverage-audit | 123-126 | latency-override | error x4 | fixed: each cell links `rt-latency-override` instead of quoting the signature |

Info, reviewed: none (0 info findings in the six docs). Lint at close: 1 finding over the six docs (i18n never-verified warn, allowed); 3 honoured suppressions, 0 unused.

## Table D: Fact classification (D-33)

Counts: historical 136, current claim 3, instruction 0; total 139 (framework-updates 81, repo-modernization-audit 47, plugin-development-without-juce 4, i18n-zh-hans-localization 4, coverage-audit 3, licensing-distribution 0). Over the six docs, `git diff 8f348be1 -- <docs> | grep '^-.*8\.0\.4'` lists exactly one line, `-juce_version: "8.0.4"` in plugin-development-without-juce, which is classed current claim.

| Path | Line (8f348be1) | Col | Type | Match | Class | Action |
|---|---|---|---|---|---|---|
| `research/framework-updates-2026-07.md` | 15 | 10 | juce-version | `8.0.9` | historical | kept: July 2026 plan record of the JUCE 8.0.9 -> 8.0.14 path; line byte-identical; what shipped (8.0.14 in 78bb0ecd, 8.0.15 in eac138d0) and the pin file are in As Built |
| `research/framework-updates-2026-07.md` | 15 | 18 | juce-version | `8.0.14` | historical | kept: July 2026 plan record of the JUCE 8.0.9 -> 8.0.14 path; line byte-identical; what shipped (8.0.14 in 78bb0ecd, 8.0.15 in eac138d0) and the pin file are in As Built |
| `research/framework-updates-2026-07.md` | 15 | 46 | juce-version | `8.0.10` | historical | kept: July 2026 plan record of the JUCE 8.0.9 -> 8.0.14 path; line byte-identical; what shipped (8.0.14 in 78bb0ecd, 8.0.15 in eac138d0) and the pin file are in As Built |
| `research/framework-updates-2026-07.md` | 15 | 53 | juce-version | `8.0.14` | historical | kept: July 2026 plan record of the JUCE 8.0.9 -> 8.0.14 path; line byte-identical; what shipped (8.0.14 in 78bb0ecd, 8.0.15 in eac138d0) and the pin file are in As Built |
| `research/framework-updates-2026-07.md` | 16 | 28 | dep-version | `v2.0.3` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 16 | 41 | dep-version | `1.19.2` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 16 | 50 | dep-version | `v2.2.1` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 16 | 63 | dep-version | `1.26.0` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 16 | 135 | dep-version | `v2.1.0` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 17 | 15 | dep-version | `v1.6.2` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 17 | 26 | dep-version | `1.10.1` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 17 | 42 | dep-version | `v1.8.0` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 18 | 12 | dep-version | `v3.2.0` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 18 | 21 | dep-version | `v3.3.2` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 19 | 3 | pluginval | `pluginval | 1.0.4` | historical | kept: July 2026 record of the local pluginval install; line byte-identical; As Built notes CI downloads v1.0.3 |
| `research/framework-updates-2026-07.md` | 19 | 15 | dep-version | `1.0.4` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 19 | 23 | dep-version | `1.0.4` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 26 | 10 | juce-version | `8.0.9` | historical | kept: July 2026 plan record of the JUCE 8.0.9 -> 8.0.14 path; line byte-identical; what shipped (8.0.14 in 78bb0ecd, 8.0.15 in eac138d0) and the pin file are in As Built |
| `research/framework-updates-2026-07.md` | 26 | 18 | juce-version | `8.0.14` | historical | kept: July 2026 plan record of the JUCE 8.0.9 -> 8.0.14 path; line byte-identical; what shipped (8.0.14 in 78bb0ecd, 8.0.15 in eac138d0) and the pin file are in As Built |
| `research/framework-updates-2026-07.md` | 27 | 15 | plugin-count | `37 plugins` | historical | kept: suite size in July 2026 (37 plugins); line byte-identical; As Built states it records July 2026 and PLUGINS.md lists 49 today |
| `research/framework-updates-2026-07.md` | 27 | 70 | juce-version | `8.0.10` | historical | kept: July 2026 plan record of the JUCE 8.0.9 -> 8.0.14 path; line byte-identical; what shipped (8.0.14 in 78bb0ecd, 8.0.15 in eac138d0) and the pin file are in As Built |
| `research/framework-updates-2026-07.md` | 27 | 77 | juce-version | `8.0.14` | historical | kept: July 2026 plan record of the JUCE 8.0.9 -> 8.0.14 path; line byte-identical; what shipped (8.0.14 in 78bb0ecd, 8.0.15 in eac138d0) and the pin file are in As Built |
| `research/framework-updates-2026-07.md` | 28 | 5 | juce-version | `8.0.13` | historical | kept: July 2026 plan record of the JUCE 8.0.9 -> 8.0.14 path; line byte-identical; what shipped (8.0.14 in 78bb0ecd, 8.0.15 in eac138d0) and the pin file are in As Built |
| `research/framework-updates-2026-07.md` | 32 | 5 | juce-version | `8.0.11` | historical | kept: July 2026 plan record of the JUCE 8.0.9 -> 8.0.14 path; line byte-identical; what shipped (8.0.14 in 78bb0ecd, 8.0.15 in eac138d0) and the pin file are in As Built |
| `research/framework-updates-2026-07.md` | 41 | 11 | dep-version | `v2.0.3` | historical | kept: July 2026 ANIRA upgrade heading; line byte-identical; dep-version-mismatch suppressed as a historical record (27 IN-01); shipped v2.1.0 in As Built |
| `research/framework-updates-2026-07.md` | 41 | 20 | dep-version | `v2.2.1` | historical | kept: July 2026 ANIRA upgrade heading; line byte-identical; dep-version-mismatch suppressed as a historical record (27 IN-01); shipped v2.1.0 in As Built |
| `research/framework-updates-2026-07.md` | 48 | 3 | dep-version | `v2.0.3` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 48 | 18 | dep-version | `1.19.2` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 49 | 3 | dep-version | `v2.1.0` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 49 | 12 | dep-version | `1.19.2` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 57 | 23 | dep-version | `1.26.0` | historical | kept: 1.26.0 is the ORT version coupled to the latest ANIRA tag in July 2026; line byte-identical; dep-version-mismatch suppressed (27 IN-01 known false positive) |
| `research/framework-updates-2026-07.md` | 59 | 15 | dep-version | `v1.6.2` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 59 | 24 | dep-version | `1.10.1` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 61 | 89 | dep-version | `1.7.1` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 62 | 16 | dep-version | `1.6.3` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 62 | 64 | dep-version | `1.7.0` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 62 | 70 | dep-version | `1.7.1` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 68 | 12 | dep-version | `v3.2.0` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 68 | 21 | dep-version | `v3.3.2` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 76 | 5 | pluginval | `pluginval 1.0.4` | historical | kept: July 2026 record of the local pluginval install; line byte-identical; As Built notes CI downloads v1.0.3 |
| `research/framework-updates-2026-07.md` | 83 | 20 | juce-version | `8.0.13` | historical | kept: July 2026 plan record of the JUCE 8.0.9 -> 8.0.14 path; line byte-identical; what shipped (8.0.14 in 78bb0ecd, 8.0.15 in eac138d0) and the pin file are in As Built |
| `research/framework-updates-2026-07.md` | 90 | 45 | juce-version | `8.0.13` | historical | kept: July 2026 plan record of the JUCE 8.0.9 -> 8.0.14 path; line byte-identical; what shipped (8.0.14 in 78bb0ecd, 8.0.15 in eac138d0) and the pin file are in As Built |
| `research/framework-updates-2026-07.md` | 90 | 84 | juce-version | `8.0.13` | historical | kept: July 2026 plan record of the JUCE 8.0.9 -> 8.0.14 path; line byte-identical; what shipped (8.0.14 in 78bb0ecd, 8.0.15 in eac138d0) and the pin file are in As Built |
| `research/framework-updates-2026-07.md` | 90 | 91 | juce-version | `8.0.11` | historical | kept: July 2026 plan record of the JUCE 8.0.9 -> 8.0.14 path; line byte-identical; what shipped (8.0.14 in 78bb0ecd, 8.0.15 in eac138d0) and the pin file are in As Built |
| `research/framework-updates-2026-07.md` | 97 | 71 | juce-version | `8.0.14` | historical | kept: July 2026 plan record of the JUCE 8.0.9 -> 8.0.14 path; line byte-identical; what shipped (8.0.14 in 78bb0ecd, 8.0.15 in eac138d0) and the pin file are in As Built |
| `research/framework-updates-2026-07.md` | 102 | 18 | juce-version | `8.0.9` | historical | kept: July 2026 plan record of the JUCE 8.0.9 -> 8.0.14 path; line byte-identical; what shipped (8.0.14 in 78bb0ecd, 8.0.15 in eac138d0) and the pin file are in As Built |
| `research/framework-updates-2026-07.md` | 102 | 24 | juce-version | `8.0.14` | historical | kept: July 2026 plan record of the JUCE 8.0.9 -> 8.0.14 path; line byte-identical; what shipped (8.0.14 in 78bb0ecd, 8.0.15 in eac138d0) and the pin file are in As Built |
| `research/framework-updates-2026-07.md` | 102 | 75 | juce-version | `8.0.14` | historical | kept: July 2026 plan record of the JUCE 8.0.9 -> 8.0.14 path; line byte-identical; what shipped (8.0.14 in 78bb0ecd, 8.0.15 in eac138d0) and the pin file are in As Built |
| `research/framework-updates-2026-07.md` | 104 | 66 | juce-version | `8.0.14` | historical | kept: July 2026 plan record of the JUCE 8.0.9 -> 8.0.14 path; line byte-identical; what shipped (8.0.14 in 78bb0ecd, 8.0.15 in eac138d0) and the pin file are in As Built |
| `research/framework-updates-2026-07.md` | 109 | 54 | juce-version | `8.0.14` | historical | kept: July 2026 plan record of the JUCE 8.0.9 -> 8.0.14 path; line byte-identical; what shipped (8.0.14 in 78bb0ecd, 8.0.15 in eac138d0) and the pin file are in As Built |
| `research/framework-updates-2026-07.md` | 110 | 78 | juce-version | `8.0.14` | historical | kept: July 2026 plan record of the JUCE 8.0.9 -> 8.0.14 path; line byte-identical; what shipped (8.0.14 in 78bb0ecd, 8.0.15 in eac138d0) and the pin file are in As Built |
| `research/framework-updates-2026-07.md` | 114 | 23 | juce-version | `8.0.14` | historical | kept: July 2026 plan record of the JUCE 8.0.9 -> 8.0.14 path; line byte-identical; what shipped (8.0.14 in 78bb0ecd, 8.0.15 in eac138d0) and the pin file are in As Built |
| `research/framework-updates-2026-07.md` | 119 | 50 | juce-version | `8.0.14` | historical | kept: July 2026 plan record of the JUCE 8.0.9 -> 8.0.14 path; line byte-identical; what shipped (8.0.14 in 78bb0ecd, 8.0.15 in eac138d0) and the pin file are in As Built |
| `research/framework-updates-2026-07.md` | 127 | 51 | note-expression | `note-expression-juce-8.0.4` | historical | kept: historical name of the patch file, renamed to note-expression-juce-8.0.9.patch in 7306ca72; line byte-identical; repo-path-missing suppressed with that reason and the rename cited in As Built |
| `research/framework-updates-2026-07.md` | 127 | 51 | patch-file | `note-expression-juce-8.0.4.patch` | historical | kept: historical name of the patch file, renamed to note-expression-juce-8.0.9.patch in 7306ca72; line byte-identical; repo-path-missing suppressed with that reason and the rename cited in As Built |
| `research/framework-updates-2026-07.md` | 127 | 72 | juce-version | `8.0.4` | historical | kept: 8.0.4 inside the historical patch file name (renamed in 7306ca72); line byte-identical; rename in As Built |
| `research/framework-updates-2026-07.md` | 128 | 34 | juce-version | `8.0.9` | historical | kept: July 2026 note that the 8.0.4-named patch was an 8.0.9 diff; line byte-identical; the rename (7306ca72) is in As Built |
| `research/framework-updates-2026-07.md` | 128 | 55 | juce-version | `8.0.4` | historical | kept: July 2026 note that the 8.0.4-named patch was an 8.0.9 diff; line byte-identical; the rename (7306ca72) is in As Built |
| `research/framework-updates-2026-07.md` | 128 | 89 | juce-version | `8.0.14` | historical | kept: July 2026 note that the 8.0.4-named patch was an 8.0.9 diff; line byte-identical; the rename (7306ca72) is in As Built |
| `research/framework-updates-2026-07.md` | 132 | 55 | dep-version | `1.19.2` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 132 | 64 | dep-version | `1.26.0` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 133 | 83 | dep-version | `v2.1.0` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 140 | 42 | juce-version | `8.0.11` | historical | kept: July 2026 plan record of the JUCE 8.0.9 -> 8.0.14 path; line byte-identical; what shipped (8.0.14 in 78bb0ecd, 8.0.15 in eac138d0) and the pin file are in As Built |
| `research/framework-updates-2026-07.md` | 146 | 11 | juce-version | `8.0.9` | historical | kept: July 2026 plan record of the JUCE 8.0.9 -> 8.0.14 path; line byte-identical; what shipped (8.0.14 in 78bb0ecd, 8.0.15 in eac138d0) and the pin file are in As Built |
| `research/framework-updates-2026-07.md` | 146 | 19 | juce-version | `8.0.14` | historical | kept: July 2026 plan record of the JUCE 8.0.9 -> 8.0.14 path; line byte-identical; what shipped (8.0.14 in 78bb0ecd, 8.0.15 in eac138d0) and the pin file are in As Built |
| `research/framework-updates-2026-07.md` | 146 | 53 | plugin-count | `37 plugins` | historical | kept: suite size in July 2026 (37 plugins); line byte-identical; As Built states it records July 2026 and PLUGINS.md lists 49 today |
| `research/framework-updates-2026-07.md` | 150 | 76 | dep-version | `v2.1.0` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 151 | 27 | dep-version | `1.19.2` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 151 | 49 | dep-version | `v2.2.1` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 151 | 66 | dep-version | `1.26.0` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 153 | 17 | dep-version | `v1.7.1` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 153 | 38 | dep-version | `1.10.1` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 153 | 76 | dep-version | `v3.3.2` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 177 | 36 | dep-version | `v2.0.3` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 177 | 73 | dep-version | `1.19.2` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 179 | 47 | dep-version | `v1.6.2` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 179 | 56 | dep-version | `v3.2.0` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 186 | 5 | pluginval | `pluginval 1.0.4` | historical | kept: July 2026 record of the local pluginval install; line byte-identical; As Built notes CI downloads v1.0.3 |
| `research/framework-updates-2026-07.md` | 191 | 84 | dep-version | `v2.1.0` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 192 | 3 | dep-version | `v2.1.0` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/framework-updates-2026-07.md` | 192 | 94 | dep-version | `1.26.0` | historical | kept: July 2026 dependency version in the plan record; line byte-identical; the versions that shipped (ANIRA v2.1.0 / ORT 1.19.2, nanoflann 1.10.1, umappp v3.3.2) and the CMake pin files are in As Built |
| `research/plugin-development-without-juce.md` | 5 | 16 | juce-version-frontmatter | `8.0.4` | current claim | fixed: the doc passed the claim-check and verify-freshness.py stamped juce_version "8.0.15" with last_verified 2026-11-18 (the pin in .github/juce-version.txt, as of a60cfc86) |
| `research/plugin-development-without-juce.md` | 306 | 7 | plugin-count | `1 Commercial Plugins` | historical | kept: false positive, "1" is the section number in the heading "3.1 Commercial Plugins Built Without JUCE", not a plugin count; line byte-identical |
| `research/plugin-development-without-juce.md` | 434 | 39 | plugin-count | `18 plugins` | current claim | fixed: "18 plugins" now reads "49 plugins in PLUGINS.md as of `a60cfc86` (2026-11-18)" (deduplicated PLUGINS.md rows) |
| `research/plugin-development-without-juce.md` | 438 | 6 | plugin-count | `35 plugins` | current claim | fixed: "35 plugins" now reads "49 plugins ... (PLUGINS.md, as of `a60cfc86` (2026-11-18))" (deduplicated PLUGINS.md rows) |
| `research/repo-modernization-audit-2026-09-21.md` | 32 | 86 | juce-version | `8.0.15` | historical | kept: 2026-09-21 audit record of the 8.0.14 pin and the 8.0.15 / 9.x choice; line byte-identical; As Built records 8.0.15 landed in eac138d0 |
| `research/repo-modernization-audit-2026-09-21.md` | 32 | 127 | juce-version | `8.0.14` | historical | kept: 2026-09-21 audit record of the 8.0.14 pin and the 8.0.15 / 9.x choice; line byte-identical; As Built records 8.0.15 landed in eac138d0 |
| `research/repo-modernization-audit-2026-09-21.md` | 32 | 214 | juce-version | `8.0.15` | historical | kept: 2026-09-21 audit record of the 8.0.14 pin and the 8.0.15 / 9.x choice; line byte-identical; As Built records 8.0.15 landed in eac138d0 |
| `research/repo-modernization-audit-2026-09-21.md` | 33 | 62 | plugin-count | `2 of 44 plugins` | historical | kept: suite or CI census as of 2026-09-21 (44 plugins then); line byte-identical; As Built states the counts describe that day and PLUGINS.md lists 49 today |
| `research/repo-modernization-audit-2026-09-21.md` | 42 | 82 | juce-version | `8.0.14` | historical | kept: 2026-09-21 audit record of the 8.0.14 pin and the 8.0.15 / 9.x choice; line byte-identical; As Built records 8.0.15 landed in eac138d0 |
| `research/repo-modernization-audit-2026-09-21.md` | 42 | 130 | juce-version | `8.0.15` | historical | kept: 2026-09-21 audit record of the 8.0.14 pin and the 8.0.15 / 9.x choice; line byte-identical; As Built records 8.0.15 landed in eac138d0 |
| `research/repo-modernization-audit-2026-09-21.md` | 42 | 260 | juce-version | `8.0.15` | historical | kept: 2026-09-21 audit record of the 8.0.14 pin and the 8.0.15 / 9.x choice; line byte-identical; As Built records 8.0.15 landed in eac138d0 |
| `research/repo-modernization-audit-2026-09-21.md` | 42 | 328 | juce-version | `8.0.14` | historical | kept: 2026-09-21 audit record of the 8.0.14 pin and the 8.0.15 / 9.x choice; line byte-identical; As Built records 8.0.15 landed in eac138d0 |
| `research/repo-modernization-audit-2026-09-21.md` | 42 | 370 | juce-version | `8.0.14` | historical | kept: 2026-09-21 audit record of the 8.0.14 pin and the 8.0.15 / 9.x choice; line byte-identical; As Built records 8.0.15 landed in eac138d0 |
| `research/repo-modernization-audit-2026-09-21.md` | 42 | 538 | juce-version | `8.0.15` | historical | kept: 2026-09-21 audit record of the 8.0.14 pin and the 8.0.15 / 9.x choice; line byte-identical; As Built records 8.0.15 landed in eac138d0 |
| `research/repo-modernization-audit-2026-09-21.md` | 42 | 559 | juce-version | `8.0.14` | historical | kept: 2026-09-21 audit record of the 8.0.14 pin and the 8.0.15 / 9.x choice; line byte-identical; As Built records 8.0.15 landed in eac138d0 |
| `research/repo-modernization-audit-2026-09-21.md` | 42 | 609 | juce-version | `8.0.15` | historical | kept: 2026-09-21 audit record of the 8.0.14 pin and the 8.0.15 / 9.x choice; line byte-identical; As Built records 8.0.15 landed in eac138d0 |
| `research/repo-modernization-audit-2026-09-21.md` | 42 | 656 | juce-version | `8.0.15` | historical | kept: 2026-09-21 audit record of the 8.0.14 pin and the 8.0.15 / 9.x choice; line byte-identical; As Built records 8.0.15 landed in eac138d0 |
| `research/repo-modernization-audit-2026-09-21.md` | 43 | 61 | juce-version | `8.0.15` | historical | kept: 2026-09-21 audit record of the 8.0.14 pin and the 8.0.15 / 9.x choice; line byte-identical; As Built records 8.0.15 landed in eac138d0 |
| `research/repo-modernization-audit-2026-09-21.md` | 43 | 272 | juce-version | `8.0.14` | historical | kept: 2026-09-21 audit record of the 8.0.14 pin and the 8.0.15 / 9.x choice; line byte-identical; As Built records 8.0.15 landed in eac138d0 |
| `research/repo-modernization-audit-2026-09-21.md` | 43 | 283 | juce-version | `8.0.15` | historical | kept: 2026-09-21 audit record of the 8.0.14 pin and the 8.0.15 / 9.x choice; line byte-identical; As Built records 8.0.15 landed in eac138d0 |
| `research/repo-modernization-audit-2026-09-21.md` | 43 | 604 | juce-version | `8.0.14` | historical | kept: 2026-09-21 audit record of the 8.0.14 pin and the 8.0.15 / 9.x choice; line byte-identical; As Built records 8.0.15 landed in eac138d0 |
| `research/repo-modernization-audit-2026-09-21.md` | 43 | 613 | juce-version | `8.0.15` | historical | kept: 2026-09-21 audit record of the 8.0.14 pin and the 8.0.15 / 9.x choice; line byte-identical; As Built records 8.0.15 landed in eac138d0 |
| `research/repo-modernization-audit-2026-09-21.md` | 44 | 315 | note-expression | `note-expression-juce-8.0.14` | historical | kept: 2026-09-21 record of the patch files (both still exist under scripts/juce-patches/); line byte-identical |
| `research/repo-modernization-audit-2026-09-21.md` | 44 | 315 | patch-file | `note-expression-juce-8.0.14.patch` | historical | kept: 2026-09-21 record of the patch files (both still exist under scripts/juce-patches/); line byte-identical |
| `research/repo-modernization-audit-2026-09-21.md` | 44 | 336 | juce-version | `8.0.14` | historical | kept: 2026-09-21 audit record of the 8.0.14 pin and the 8.0.15 / 9.x choice; line byte-identical; As Built records 8.0.15 landed in eac138d0 |
| `research/repo-modernization-audit-2026-09-21.md` | 45 | 146 | juce-version | `8.0.9` | historical | kept: 2026-09-21 audit record of the 8.0.14 pin and the 8.0.15 / 9.x choice; line byte-identical; As Built records 8.0.15 landed in eac138d0 |
| `research/repo-modernization-audit-2026-09-21.md` | 45 | 154 | juce-version | `8.0.14` | historical | kept: 2026-09-21 audit record of the 8.0.14 pin and the 8.0.15 / 9.x choice; line byte-identical; As Built records 8.0.15 landed in eac138d0 |
| `research/repo-modernization-audit-2026-09-21.md` | 45 | 481 | note-expression | `note-expression-juce-8.0.9` | historical | kept: 2026-09-21 record of the patch files (both still exist under scripts/juce-patches/); line byte-identical |
| `research/repo-modernization-audit-2026-09-21.md` | 45 | 481 | patch-file | `note-expression-juce-8.0.9.patch` | historical | kept: 2026-09-21 record of the patch files (both still exist under scripts/juce-patches/); line byte-identical |
| `research/repo-modernization-audit-2026-09-21.md` | 45 | 502 | juce-version | `8.0.9` | historical | kept: 2026-09-21 audit record of the 8.0.14 pin and the 8.0.15 / 9.x choice; line byte-identical; As Built records 8.0.15 landed in eac138d0 |
| `research/repo-modernization-audit-2026-09-21.md` | 45 | 541 | note-expression | `note-expression-juce-8.0.14` | historical | kept: 2026-09-21 record of the patch files (both still exist under scripts/juce-patches/); line byte-identical |
| `research/repo-modernization-audit-2026-09-21.md` | 45 | 541 | patch-file | `note-expression-juce-8.0.14.patch` | historical | kept: 2026-09-21 record of the patch files (both still exist under scripts/juce-patches/); line byte-identical |
| `research/repo-modernization-audit-2026-09-21.md` | 45 | 562 | juce-version | `8.0.14` | historical | kept: 2026-09-21 audit record of the 8.0.14 pin and the 8.0.15 / 9.x choice; line byte-identical; As Built records 8.0.15 landed in eac138d0 |
| `research/repo-modernization-audit-2026-09-21.md` | 48 | 5 | plugin-count | `34 plugins` | historical | kept: suite or CI census as of 2026-09-21 (44 plugins then); line byte-identical; As Built states the counts describe that day and PLUGINS.md lists 49 today |
| `research/repo-modernization-audit-2026-09-21.md` | 52 | 43 | plugin-count | `44 plugins` | historical | kept: suite or CI census as of 2026-09-21 (44 plugins then); line byte-identical; As Built states the counts describe that day and PLUGINS.md lists 49 today |
| `research/repo-modernization-audit-2026-09-21.md` | 54 | 55 | juce-version | `8.0.15` | historical | kept: 2026-09-21 audit record of the 8.0.14 pin and the 8.0.15 / 9.x choice; line byte-identical; As Built records 8.0.15 landed in eac138d0 |
| `research/repo-modernization-audit-2026-09-21.md` | 54 | 246 | juce-version | `8.0.13` | historical | kept: 2026-09-21 audit record of the 8.0.14 pin and the 8.0.15 / 9.x choice; line byte-identical; As Built records 8.0.15 landed in eac138d0 |
| `research/repo-modernization-audit-2026-09-21.md` | 54 | 267 | juce-version | `8.0.14` | historical | kept: 2026-09-21 audit record of the 8.0.14 pin and the 8.0.15 / 9.x choice; line byte-identical; As Built records 8.0.15 landed in eac138d0 |
| `research/repo-modernization-audit-2026-09-21.md` | 54 | 276 | juce-version | `8.0.15` | historical | kept: 2026-09-21 audit record of the 8.0.14 pin and the 8.0.15 / 9.x choice; line byte-identical; As Built records 8.0.15 landed in eac138d0 |
| `research/repo-modernization-audit-2026-09-21.md` | 54 | 542 | plugin-count | `44 plugins` | historical | kept: suite or CI census as of 2026-09-21 (44 plugins then); line byte-identical; As Built states the counts describe that day and PLUGINS.md lists 49 today |
| `research/repo-modernization-audit-2026-09-21.md` | 54 | 747 | juce-version | `8.0.15` | historical | kept: 2026-09-21 audit record of the 8.0.14 pin and the 8.0.15 / 9.x choice; line byte-identical; As Built records 8.0.15 landed in eac138d0 |
| `research/repo-modernization-audit-2026-09-21.md` | 64 | 523 | dep-version | `v2.1.0` | historical | kept: anira v2.1.0 pin as read on 2026-09-21 (still the pin in plugins/O-Texture/CMakeLists.txt); line byte-identical |
| `research/repo-modernization-audit-2026-09-21.md` | 66 | 59 | plugin-count | `44 plugins` | historical | kept: suite or CI census as of 2026-09-21 (44 plugins then); line byte-identical; As Built states the counts describe that day and PLUGINS.md lists 49 today |
| `research/repo-modernization-audit-2026-09-21.md` | 97 | 40 | plugin-count | `2 of 44 plugins` | historical | kept: suite or CI census as of 2026-09-21 (44 plugins then); line byte-identical; As Built states the counts describe that day and PLUGINS.md lists 49 today |
| `research/repo-modernization-audit-2026-09-21.md` | 97 | 129 | plugin-count | `42 plugins` | historical | kept: suite or CI census as of 2026-09-21 (44 plugins then); line byte-identical; As Built states the counts describe that day and PLUGINS.md lists 49 today |
| `research/repo-modernization-audit-2026-09-21.md` | 118 | 44 | dep-version | `v2.1.0` | historical | kept: anira v2.1.0 pin as read on 2026-09-21 (still the pin in plugins/O-Texture/CMakeLists.txt); line byte-identical |
| `research/repo-modernization-audit-2026-09-21.md` | 118 | 232 | dep-version | `v2.1.0` | historical | kept: anira v2.1.0 pin as read on 2026-09-21 (still the pin in plugins/O-Texture/CMakeLists.txt); line byte-identical |
| `research/repo-modernization-audit-2026-09-21.md` | 156 | 92 | plugin-count | `34 plugins` | historical | kept: suite or CI census as of 2026-09-21 (44 plugins then); line byte-identical; As Built states the counts describe that day and PLUGINS.md lists 49 today |
| `research/repo-modernization-audit-2026-09-21.md` | 162 | 52 | juce-version | `8.0.15` | historical | kept: 2026-09-21 audit record of the 8.0.14 pin and the 8.0.15 / 9.x choice; line byte-identical; As Built records 8.0.15 landed in eac138d0 |
| `research/repo-modernization-audit-2026-09-21.md` | 162 | 114 | juce-version | `8.0.15` | historical | kept: 2026-09-21 audit record of the 8.0.14 pin and the 8.0.15 / 9.x choice; line byte-identical; As Built records 8.0.15 landed in eac138d0 |
| `research/repo-modernization-audit-2026-09-21.md` | 162 | 172 | juce-version | `8.0.13` | historical | kept: 2026-09-21 audit record of the 8.0.14 pin and the 8.0.15 / 9.x choice; line byte-identical; As Built records 8.0.15 landed in eac138d0 |
| `research/i18n-zh-hans-localization.md` | 404 | 42 | plugin-count | `36 of 43 plugins` | historical | kept: 2026-09-01 charset census (36 of 43 plugins then); line byte-identical; As Built states the counts describe 2026-09-01 and all 49 plugins ship zh-Hans today |
| `research/i18n-zh-hans-localization.md` | 435 | 1 | plugin-count | `33 plugins` | historical | kept: 2026-09-01 count of i18n.js locations (33 + 10 of 43 then); line byte-identical; As Built gives the 49-plugin state |
| `research/i18n-zh-hans-localization.md` | 474 | 53 | plugin-count | `39 plugins` | historical | kept: pre-rollout plan reasoning about 39 plugins at the time; line byte-identical; the rollout closed 2026-09-07 (As Built) |
| `research/i18n-zh-hans-localization.md` | 475 | 61 | plugin-count | `8 plugins` | historical | kept: pre-rollout corpus skew (top 8 plugins in 2026-09); line byte-identical; As Built gives the closed corpus (5,789 rows) |
| `research/coverage-audit.md` | 80 | 22 | plugin-count | `23 plugins` | historical | kept: 2026-03-07 snapshot coverage summary (23 plugins audited then); line byte-identical; As Built states 49 plugins exist today and Phase 33 regenerates the file |
| `research/coverage-audit.md` | 81 | 26 | plugin-count | `0 plugins` | historical | kept: 2026-03-07 snapshot coverage summary (23 plugins audited then); line byte-identical; As Built states 49 plugins exist today and Phase 33 regenerates the file |
| `research/coverage-audit.md` | 82 | 26 | plugin-count | `0 plugins` | historical | kept: 2026-03-07 snapshot coverage summary (23 plugins audited then); line byte-identical; As Built states 49 plugins exist today and Phase 33 regenerates the file |

Counts: current claim 3, historical 136; total 139

## Table E: D-08 scan (gate SCAN lines)

| Rule | grep | lint | suppressed | unexplained | Explanation |
|---|---|---|---|---|---|
| latency-override | 2 | 0 | 0 | coverage-audit.md:139, :145 | prose in the snapshot's staleness methodology ("All 4 use `getLatencySamples()` with `override` keyword, which is invalid"; "`getLatencySamples()` override attempts -- 4 matches"). It describes the trap; there is no override signature |
| setlatency-outside-processor | 4 | 0 | 0 | coverage-audit.md:130-133 | the Details cells "should use `setLatencySamples()` in `prepareToPlay()`" state the correct rule |
| stock-synthesiser | 2 | 0 | 0 | repo-modernization-audit:138, :141 | grep-census prose (`SynthesiserVoice` in 20 of 22 instruments; `MPESynthesiser` 4 of 22). It counts usage and recommends no stock Synthesiser code |
| latency-int-cast, drywet-default-ctor, iir-default-ctor, coeffs-make-rt, oversampler-no-chunk | 0 | 0 | 0 | - | - |

## Table F: Status vs manifest

| Doc | Proposed | Actual | Note |
|---|---|---|---|
| framework-updates-2026-07 | historical | historical | matches |
| licensing-distribution | current | current | matches; stamped |
| plugin-development-without-juce | current | current | matches; stamped |
| repo-modernization-audit-2026-09-21 | historical | historical | matches |
| i18n-zh-hans-localization | as-built-noted | as-built-noted | matches |
| coverage-audit | snapshot | snapshot | matches |

Frontmatter edits are line-level. framework-updates-2026-07 got a new block (45 insertions, 0 deletions). The other five got `status` (plus `stale_reason`, `summary`, `stages` and `agents` where absent) inserted. Rewritten lines: `summary` (licensing-distribution, i18n), `domain` architecture -> licensing and the `keywords` list (licensing-distribution), and the stamp lines.

## Table G: Audit misses (D-12, claim-check findings the audit did not list)

| Doc | Finding | Action |
|---|---|---|
| licensing-distribution §14.1 (now §4.1) | the update checker did not compile: its `callAsync` lambda captured `this` and called an undeclared member. With the member declared, the lambda would dangle if the thread object were gone. The class had no destructor that stops the thread | the lambda copies the strings, `showUpdateNotification` is declared as a free function, the class gains `~UpdateChecker() { stopThread (6000); }`, and the result is checked with `threadShouldExit()`. Compiled |
| licensing-distribution §14.2 | semver Major "new license may be required" (pre-AGPL) | reworded to a saved-state format change |
| plugin-development-without-juce §1.3 | the tier table was also wrong on the facts: Starter "unrestricted", Educational "$800 / up to $20,000" (the hub reads Starter up to $20,000 and Educational no limit, EULA fetched 2026-11-18) | table removed in favour of the lic-juce-licence-tiers link |
| plugin-development-without-juce §1.1 | "O-SimpleReverb" is `O-simpleReverb` in `PLUGINS.md` | corrected; sizes labelled a February 2026 measurement |
| plugin-development-without-juce §5 | "avoid AGPL restrictions without paying for a license" framed AGPL as a cost to avoid | reworded as the case of a product that cannot ship under AGPL-3.0, with the lic-agpl-position link |
| repo-modernization-audit §3 row | a second dead path, `.claude/CLAUDE.md`, was on the same line as the flagged one | de-backticked as historical; listed open in As Built |
| i18n-zh-hans-localization §3.1 | "no bundled webfont anywhere" no longer holds: 45 plugins bundle EB Garamond `.woff2` | As Built row (body untouched, D-25) |
| coverage-audit §2 / §3 / §5 | O-Lyrica is mapped to vocal / formant synthesis. It was a physical-modelling harp on 2026-03-07 (`PLUGINS.md` at that date) and still is. The vocal plugin is O-Formant | As Built row (snapshot, body untouched). This confirms the sibling 29-13 FYI |

## Table H: Memory-vs-source disagreements and open plugin defects

| Item | Source of truth | Note |
|---|---|---|
| memory `project_i18n_zh_hans_rollout` "author at 'mt'" vs the doc's `'bt'` ship bar | i18n tables at HEAD: 4,236 `'bt'`, 1,672 `'mt'`, 1 `'native'` | consistent with memory; the plan's ship bar was not kept for the later waves; recorded in As Built |
| framework-updates "pluginval 1.0.4 up to date" | both workflows download v1.0.3 | 1.0.4 was the local install; the pin bump stays open (repo-modernization As Built) |
| CLAUDE.md (project) still names `/add-licensing` | hub lic-permitted-dependencies: the workflow was removed in June 2026 | outside the corpus; already noted in 29-CONTEXT Deferred |

Open repo items (from the repo-modernization As Built, for a future `/gsd-quick`; no plugin defect): dead `.claude/` references (`research-planning-agent.md` stage-0 path, `.claude/CLAUDE.md`, `aesthetics/modern-*`), no ccache / `actions/cache`, pluginval v1.0.3, WebView `index.js` 3 variants (32 / 5 / 2), `ci-tests.yml` dispatch-only with 3 plugins, home-directory JUCE fallback in `CMakeLists.txt`, JUCE 9 not evaluated.

## Table I: Link requests

0 requests. `link-requests-3b.md` says "No link requests". Every link this cluster needed points into a hub and was written directly: 4 lic- links in licensing-distribution, 5 in plugin-development-without-juce, and 4 rt-latency-override links in coverage-audit.

## Table J: Traps written or not written

None named for this cluster (no D-29 / D-30 targets). No trap written.

## Files Created/Modified

- `research/framework-updates-2026-07.md` - frontmatter, banner, three suppressions, As Built
- `research/licensing-distribution.md` - pre-AGPL sections removed, hub links, signing pointer, update checker fixed, stamp
- `research/plugin-development-without-juce.md` - lic- links, counts, sizes labelled, stamp
- `research/repo-modernization-audit-2026-09-21.md` - frontmatter fill, banner, As Built (18 rows), dead paths de-backticked
- `research/i18n-zh-hans-localization.md` - summary, status, banner, As Built
- `research/coverage-audit.md` - frontmatter fill, banner, four hub-linked cells, As Built
- `.planning/phases/29-correction-pass-by-cluster/29-15-FACT-CLASS.tsv` - 139 rows
- `.planning/phases/29-correction-pass-by-cluster/link-requests-3b.md` - no requests

## Decisions Made

See key-decisions in the frontmatter.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] licensing-distribution update checker did not compile, and its lambda would dangle once fixed**
- **Found during:** Task 2 (P5 read of the kept JUCE fence)
- **Fix:** in-place correction (table B, table G)
- **Verification:** compiled against 8.0.15 with a negative control
- **Committed in:** a60cfc86

**2. [Rule 3 - Blocking] Dead-path fix choice per line**
- **Found during:** Tasks 1 and 3
- **Issue:** the plan offered "remove backticks or cite git evidence". In framework-updates, removing the backticks would edit a line carrying three fact hits that are historical (G10 fail, and SC2 would list an 8.0.4 line). In repo-modernization, a suppression comment would split a Markdown table.
- **Fix:** a suppression with the rename-commit reason in framework-updates (rename also cited in As Built); backticks removed in repo-modernization (that line has no hits)
- **Committed in:** 7e417aae, 3241886d

**3. [Scope note] plugin-development-without-juce tier table removed, not only the Starter sentence**
- The table contradicted the hub on two tiers (table G). Linking the hub without removing the table would have left two conflicting statements of the tiers.

---

**Total deviations:** 2 auto-fixed (1 Rule 1, 1 Rule 3), 1 scope note.
**Impact on plan:** correctness only. No hub, README, plugin or module file edited.

## Issues Encountered

None.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- Cluster 3b is complete: `SUMMARY plan=29-15 docs=6 fails=0`. framework-updates-2026-07 can leave `.claude/scripts/fixtures/research-validator-baseline.txt` at the 29-24 shrink.
- `.claude/resource-index.json` and `.claude/frontmatter-issues.txt` were rewritten by hooks and left uncommitted for 29-24.
- Phase 33: coverage-audit regeneration (LINT-05) should map O-Formant, not O-Lyrica, to vocal / formant synthesis.

---
*Phase: 29-correction-pass-by-cluster*
*Completed: 2026-11-18*

## Self-Check: PASSED

Files: 8 of 8 found. Commits: 7e417aae, a60cfc86, e68f03bd, 3241886d, 17a33db8, 237f52e9, ca86c96c are ancestors of HEAD. Gate: `SUMMARY plan=29-15 docs=6 fails=0`. SC2 diff over the six docs removes 1 line matching 8.0.4, classed current claim.
