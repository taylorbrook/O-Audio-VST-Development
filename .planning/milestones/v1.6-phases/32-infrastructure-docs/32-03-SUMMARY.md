---
phase: 32-infrastructure-docs
plan: 03
subsystem: research-corpus
tags: [research, ci, github-actions, codesign, notarization, release-tags, pluginval]
status: complete

requires:
  - phase: 32-infrastructure-docs
    provides: "32-01 pin f72c54ab11ad and manifest Sources: INFRA-01; 32-02 complete gate test-phase32-infra-docs.sh"
provides:
  - "research/ci-signing-notarization.md: INFRA-01 link map, eight failure families, What CI runs today, volatile facts stamped at the pin"
affects: [32-04, 32-09, 33]

tech-stack:
  added: []
  patterns:
    - "Entry form Rule / Enforced by (path + grep token found at PIN) / Memory slug; no workflow step restated"
    - "Symptom-to-family table so a red run is routed before logs are read"

key-files:
  created:
    - research/ci-signing-notarization.md
  modified: []

key-decisions:
  - "The duplicate-import and agreement-403 entries both cite pattern_ci_macos14_runner_retired (the slug that records them); that slug therefore has entries in two families"
  - "The two runner-load timing slugs sit under pluginval-10 in CI, enforced by the O-Strata render harness tokens rather than manual / plan-level"
  - "A notary-401 entry cites pattern_apple_signing_secrets_new_repo_ladder, so that slug has entries in the ladder and notary families"
  - "The O-Orbit seed in the release skip list is stated in the doc as a pinned fact (a tag for O-Orbit cannot build) and filed as an open workflow defect"

requirements-completed: [INFRA-01]

actuals:
  tokens: 6200
  tasks: 3
  commits: 1
plan_head_before: ca0c96f92f76b10149ada175b304346d35cc722d
plan_head_after: bb3e47006bf77a34434204bacaf2446b1f2fb65e

coverage:
  - id: D1
    description: "INFRA-01 doc passes the per-doc phase gate, validator and lint"
    requirement: "INFRA-01"
    verification:
      - kind: other
        ref: "bash .claude/scripts/tests/test-phase32-infra-docs.sh --doc research/ci-signing-notarization.md (exit 0, PASS (0 skipped))"
        status: pass
      - kind: other
        ref: "python3 .claude/hooks/validators/validate-research-frontmatter.py research/ci-signing-notarization.md (exit 0); research-lint.py (error 0, warn 1 never-verified only)"
        status: pass
    human_judgment: false
  - id: D2
    description: "D-06 secrets scan clean (team-ID shape, identity prefix, email)"
    requirement: "INFRA-01"
    verification:
      - kind: other
        ref: "Task 2 python scan: teamid [] identity 0 email []"
        status: pass
    human_judgment: false
  - id: D3
    description: "Map usefulness and wording quality of each Rule line"
    human_judgment: true
    rationale: "Whether each one-line rule reads correctly for a maintainer is editorial judgement; the gate checks form, not meaning"

duration: 8min
completed: 2026-11-21
---

# Phase 32 Plan 03: CI, signing and notarization failure map Summary

**`research/ci-signing-notarization.md` (286 lines). It maps the eight release-CI failure families, from tag glob through pluginval-10, to the workflow step that enforces each one (by grep token at `f72c54ab11ad`) and the memory slug that records the incident. It also has a symptom routing table, a What CI runs today table with the secrets-free test workflow named as an open gap, and volatile facts stamped as of the pin.**

## Performance

- **Duration:** 8 min
- **Started:** 2026-11-21T22:18:09Z
- **Completed:** 2026-11-21T22:26:36Z
- **Tasks:** 3
- **Files modified:** 1 (created)

## Accomplishments

- Sections:
  - Preamble with 7 rule bullets.
  - `## Sources` first: 13 repo rows and 13 memory rows, then the `All repo paths read at` line.
  - How to read this map, plus a symptom-to-family table.
  - The eight families as `###` headings in D-05 order, with 16 entries in total.
  - What CI runs today: three workflows, what none of them runs, and the open gap.
  - Volatile facts table with 12 rows.
  - Related hubs: `lic-juce-security-releases`, `host-au-cache`, `host-au-variant-shadowing` and a file-level `test-gate-map` sibling link.
- Every grep token cited in the doc is checked with `git grep -F` at the PIN, in the file the doc names.
- No URL. Secrets are named only as the workflow names them.

## Task Commits

1. **Task 1 (tracer): thin slice.** Not committed, as the plan requires. The tracer gate passed with `--allow-unstamped --skip-length` (exit 0) after one 8-gram fix.
2. **Task 2: all families in full.** Not committed, as the plan requires. Gate `--allow-unstamped` exit 0. 9 `###` headings, D-06 scan clean, 284 lines.
3. **Task 3: claim-check, stamp, strict gate, commit.** `bb3e4700` `docs(32-03): ci-signing-notarization - CI, signing and notary failure map`. It names only `research/ci-signing-notarization.md`.

## Table A: claim ledger

| # | Claim | Memory or CONTEXT says | At PIN | Evidence | Verdict |
|---|---|---|---|---|---|
| 1 | Release fires only on `*-v*` tags | tag glob slugs | glob present | build-and-release.yml (grep `'*-v*'`) | confirmed |
| 2 | Plugin name parsed before last `-v` | plugin-first slug | parse present | (grep `${TAG%-v*}`) | confirmed |
| 3 | CLAUDE.md documents version-first tags | both tag slugs say so | CLAUDE.md now documents plugin-first and calls version-first legacy | CLAUDE.md (grep `plugin name first`) | refuted (G1) |
| 4 | Only /publish tags | feedback slug | CLAUDE.md states it | CLAUDE.md § Rollback without branches | confirmed |
| 5 | Both build workflows on macos-15 | runner slug | both | (grep `runs-on: macos-15`) | confirmed |
| 6 | Duplicate import is a skip, identity checks gate | runner slug | `kc_import`, `already exists` | build-and-release.yml | confirmed |
| 7 | Installer identity also gated | runner slug | present | (grep `productsign needs the Installer identity too`) | confirmed |
| 8 | Intermediates imported, fail-fast on 0 valid identities | ladder slug | present | (grep `0 valid identities`, `find-identity -v -p codesigning`) | confirmed |
| 9 | Identity name secret is the bare name, composed by the codesign step | ladder slug | composition present | (grep `secrets.APPLE_IDENTITY_NAME`) | confirmed |
| 10 | Validate-only dispatch runs build-macos | ladder slug | build-macos has no `if:` | build-and-release.yml (grep `validate_only`) | confirmed |
| 11 | Agreement 403 needs an account action | runner slug | no file can enforce | (grep `notarytool submit`) | confirmed (no enforcer) |
| 12 | Independent later checks use `!cancelled()` | if-chain slug | ci-tests (3 steps) and ui-static-gates | (grep `!cancelled()`) | confirmed |
| 13 | Release configures only the tagged plugin | configure slug | SKIP_PLUGINS loop in both jobs | (grep `-DSKIP_PLUGINS="$SKIP"`) | confirmed |
| 14 | Skip list is seeded with O-Orbit | not in memory | `SKIP="O-Orbit"` in both jobs | build-and-release.yml | new finding (G5) |
| 15 | Notes extractor is bracket-form and version-scoped, falls back to one line | two CHANGELOG slugs | present | (grep `captures until next ## [`, `NOTES="Release ${PLUGIN} v${VERSION}"`) | confirmed |
| 16 | Windows release job runs pluginval strictness 10; Release needs it | pluginval slug | `create-release` needs build-windows | (grep `--strictness-level 10`) | confirmed |
| 17 | Timing rows: duty witness, hang guard | two timing slugs | harness tokens present | O-Strata main.cpp (grep `machine contended, duty`, `HANG GUARD, not a budget`) | confirmed |
| 18 | build-and-release.yml is the only workflow; CI never ran a test target | no-test-framework slug | three workflows; ci-tests.yml builds and runs test targets on dispatch | ci-tests.yml (grep `name: Build test targets`) | changed (G2) |
| 19 | No unit-test framework | no-test-framework slug | O-Octagon unit CMake says so | (grep `THERE IS NO UNIT-TEST FRAMEWORK HERE`) | confirmed |
| 20 | Release workflow never sets the test option | no-test-framework slug | 0 hits `OUARICON_BUILD_TESTS` | git grep -c | confirmed |
| 21 | JUCE pin 8.0.15 | STACK | `.github/juce-version.txt` | file content | confirmed |
| 22 | Action pins (v4.4.0, v4.6.2, v4.3.0, v2.6.2); UI gates tag-pinned @v4, Node 24 | none | present | grep tokens in the volatile table | confirmed |
| 23 | pluginval 1.0.3 Windows build in both build workflows | none | `pluginval_Windows.zip` | git grep | confirmed |

## Table C: claim-check record

| Check | Result |
|---|---|
| (1) Lint findings | error 0; one warn `never-verified` (juce_version missing, PD-6, accepted) |
| (2) JUCE symbols | none cited (no JUCE API claim) |
| (3) Repo paths resolve at PIN | 13 / 13 (`git cat-file -e`) |
| (3) Grep tokens hit at PIN in the named file | all hit. The script heuristic flagged five false alarms: a version-tagging.md token attributed to SKILL.md, and four ui-static-gates tokens worded ambiguously. The prose was reworded so each token sits beside its file |
| (4) Memory slugs resolve | 13 / 13 (gate A7) |
| (5) Lane A externals | none; no `http://` or `https://` in the file |
| (6) PD-10 8-word self-scan | gate A7 pass. One hit fixed during Task 1, against `pattern_release_ci_configures_all_siblings_fetchcontent` |
| (7) PD-14 / D-06 scan | teamid [], identity 0, email [] |

## Table D: lint dispositions and independent scan

| Item | Disposition |
|---|---|
| `never-verified` warn (line 1) | accepted per PD-6; filed for Phase 33 tooling (32-09) |
| Independent scan of `getLatencySamples`, `setLatencySamples *\(`, `getLatencyInSamples`, `DryWetMixer`, `IIR::Filter`, `Coefficients[^:]{0,20}::make`, `Synthesiser`, `processSamplesUp\|Oversampling` | 0 hits each; agrees with lint |

## Table F: See-also requests and contradictions (Phase 33)

| From doc · section | Link text or contradiction | Reason |
|---|---|---|
| `research/host-format-quirks.md` · host-au-cache / host-au-variant-shadowing | See also [ci-signing-notarization](ci-signing-notarization.md) | Local install sequence vs release CI branding |
| `research/agpl-licensing-dependencies.md` · lic-juce-security-releases | See also [ci-signing-notarization](ci-signing-notarization.md) (JUCE pin in CI) | The pin those releases would bump lives in `.github/juce-version.txt`, read by both build workflows |
| `research/README.md` · hub table | add the INFRA-01 row | new doc |

## Table G: disagreements and open defects

| # | Kind | Where | Disagreement or defect | Route |
|---|---|---|---|---|
| G1 | memory vs source | `pattern_release_tag_format_must_match_ci_glob`, `pattern_release_tag_must_be_plugin_first_or_ci_never_fires` | Both say `CLAUDE.md` documents version-first tags. At the pin, CLAUDE.md documents plugin-first and calls version-first legacy | Phase 33 memory correction |
| G2 | memory vs source | `project_no_unit_test_framework_ci_never_runs_tests` | Says build-and-release.yml is the only workflow and CI never ran a test target. At the pin ci-tests.yml (dispatch) builds and runs O-Octagon and O-Strata test targets, and ui-static-gates.yml runs on push | Phase 33 |
| G3 | memory vs source | `feedback_never_tag_unless_publish` | Gives the tag form as `vX.Y.Z-<Plugin>`, the legacy form | Phase 33 |
| G4 | memory vs source | `pattern_absolute_slack_threshold_is_not_runner_portable` | Names the `macos-14` runner, retired; the rule itself holds | Phase 33 (minor) |
| G5 | open workflow defect | `.github/workflows/build-and-release.yml` | Both Configure CMake steps seed `SKIP="O-Orbit"`, so an O-Orbit tag configures no plugin and cannot build | `/improve` or CI change (out of scope: no `.github/` edits) |
| G6 | workflow comment drift | `.github/workflows/build-and-release.yml` create-release | Comment says build-macos is skipped on validate-only dispatch; build-macos has no `if:` and runs (its own comment says so) | CI cleanup |
| G7 | out-of-research drift | `CLAUDE.md` § Plugin Cache Clearing | Says dev and release bundles share one AU triple. The root `CMakeLists.txt` sets manufacturer `OuAu` for release and `OuDv` for dev (Phase 28 carry-forward) | Phase 33 |
| G8 | out-of-research drift | `.claude/skills/plugin-publishing/references/github-actions-setup.md` | Lists `macos-14` as the macOS runner. Says "Basic builds require no secrets", stale for the signing release path | Phase 33 |
| G9 | out-of-research drift | `.github/workflows/ui-static-gates.yml` header | Calls the job "the three browser-free i18n gates" but runs four steps; the fourth is the report-only canon drift report | CI cleanup (cosmetic) |

## Table H: sources beyond the manifest

| Path | Why |
|---|---|
| `plugins/O-Strata/tests/render-harness/main.cpp` | Enforcer for the two runner-load timing slugs (duty witness, hang guard) |
| `plugins/O-Octagon/tests/unit/CMakeLists.txt` | Enforcer for the no-unit-test-framework claim |
| `research/host-format-quirks.md` | Hub link targets (`host-au-cache`, `host-au-variant-shadowing`) |
| `CMakeLists.txt` (root, read only for G7) | Release and dev manufacturer codes; not cited in the doc |

## Table I: edge probe and prohibitions

| Item | Disposition |
|---|---|
| EDGE INFRA-01 / unclassified | **unresolved, flagged.** No edge predicate was authored. Acceptance rests on gate A1-A9, the D-06 scan and the D8 claim-check |
| MUST NOT write a team ID, signing identity, Apple ID, email, keychain name or secret value | resolved: gate A4 and the independent scan are clean. The identity prefix was never used as a grep token, and the doc contains no account identifier |
| MUST NOT copy memory text or cite memory by path | resolved: gate A7 8-gram pass, lint `memory-path-cited` 0 |
| MUST NOT change plugins/, modules/, .github/ or an existing research doc | resolved: the single commit `bb3e4700` names only `research/ci-signing-notarization.md` |
| PD-6 consequence | the `never-verified` warn stays (no `juce_version`); 32-09 files it |

## Deviations from Plan

None. The plan was executed as written. Two notes:
- Some slugs have entries in more than one family because their memory file records several failures: the runner slug appears under runner and notary, and the ladder slug under ladder and notary. Every slug has at least one entry.
- The O-Orbit skip-seed defect (G5) was found during the claim-check and stated in the doc as a pinned fact. The workflow was not changed.

## Issues Encountered

- During Task 1, gate A7 caught an 8-word overlap with `pattern_release_ci_configures_all_siblings_fetchcontent`. The Rule line was reworded and the gate passed.
- A network interruption hit after the doc commit. On resume the commit was re-verified: it names one path and has the `(32-03)` scope.

## Next Phase Readiness

Ready for 32-04 (INFRA-02 test-gate map, lane A). The `[test-gate-map](test-gate-map.md)` sibling link resolves once 32-04 lands; it is checked in 32-09 full mode.

## Self-Check: PASSED

- FOUND: research/ci-signing-notarization.md
- FOUND: bb3e4700 (ancestor of HEAD; names only the doc)
- Gate `--doc` exit 0, validator exit 0, lint error 0 (never-verified only), 286 lines, stamped `last_verified: 2026-11-21`, no `juce_version`
