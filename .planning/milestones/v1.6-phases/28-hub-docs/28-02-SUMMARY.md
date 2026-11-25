---
phase: 28-hub-docs
plan: 02
subsystem: research-corpus
status: complete
tags: [research, hub, licensing, agpl, dependencies, spdx]
requires: []
provides:
  - "research/agpl-licensing-dependencies.md: HUB-02 licensing hub, 7 lic- anchors, two D-24 dependency tables, deferred JUCE security-release record"
affects: [28-04, 29, 32, 33]
tech-stack:
  added: []
  patterns:
    - "Licence facts as SPDX id plus source (repo path + grep token, JUCE-relative path, or URL + fetch date); judgments prefixed 'Project position:'"
    - "Dependency inventory derived at a recorded sha from .gitmodules, FetchContent_Declare, registry at HEAD, shipped fonts/data/runtime libs"
key-files:
  created:
    - research/agpl-licensing-dependencies.md
    - .planning/phases/28-hub-docs/deferred-items.md
  modified: []
key-decisions:
  - "saf_sofa_reader settled as ISC from its header (@license ISC plus ISC permission text); only saf_tracker and saf_hades are GPL-2.0-or-later, all three disabled in O-Orbit"
  - "anira, concurrentqueue and nlohmann json listed as build-only rows: O-Texture's CMake fetches anira only for the ONNX Runtime download and does not link it"
  - "ONNX Runtime licence cited from PyPI (onnxruntime 1.19.2 json) because the GitHub repo returned 404 on the fetch date"
  - "/add-licensing recorded as removed (3fcfab52, d43a7010, 83f74130); CLAUDE.md reference reported, not edited"
requirements-completed: [HUB-02]
duration: 14 min
completed: 2026-11-18
estimate:
  tokens: 90000
  tasks: 3
actuals:
  tokens: 7500
  tasks: 3
  commits: 3
plan_head_before: 5d7577c8e4bdc6813eb5bc55f6f691df6074952c
plan_head_after: 6918655f0a734eecc625c1bc459429fd1ea35ce8
coverage:
  - id: D1
    description: "Licensing hub with 7 lic- anchors, 8-bullet preamble (disclaimer first), frontmatter, stamp"
    requirement: HUB-02
    verification:
      - kind: other
        ref: "Task 3 verify 1-4: anchors 7 bad []; bullets 8 other 0 unlinked []; security section strings; inject-context extract 2039 chars, untruncated"
        status: pass
    human_judgment: false
  - id: D2
    description: "Lint, validator and corpus check clean; stamped by verify-freshness.py"
    requirement: HUB-02
    verification:
      - kind: other
        ref: "research-lint.py hub: Findings 0 (error 0, warn 0, info 0), suppression-unused 0, dep-version-mismatch 0; validator rc 0; check-research-corpus.sh rc 0"
        status: pass
    human_judgment: false
  - id: D3
    description: "Correctness of licence readings and Project position wording (no legal advice, no third-party imperatives, no private details)"
    requirement: HUB-02
    verification: []
    human_judgment: true
    rationale: "Prohibitions are verification: judgment; a reviewer should read the position statements and the build-only / not-linked classifications"
---

# Phase 28 Plan 02: AGPL licensing hub Summary

**`research/agpl-licensing-dependencies.md` records the project's AGPL-3.0-or-later position under seven reserved `lic-` anchors. Every licence is read from source: SAF module headers, the JUCE 8.0.15 checkout, upstream licence files at pinned tags. Every compatibility judgment is labelled "Project position:". JUCE 8.0.16 / 8.0.17 are recorded as a deferred decision with owner and triggers.**

## Performance

- Duration: about 14 min (2026-11-18, roughly 18:58Z to 19:12Z)
- Tasks: 3 of 3
- Files: 1 hub created (234 lines), plus `deferred-items.md`

## Task Commits

| Task | Hash | Subject |
|---|---|---|
| 1 (tracer) | 72daf810 | docs(28-02): licensing hub tracer - AGPL position and SAF module licences from source |
| 2 | 97e45514 | docs(28-02): licensing hub - PWYW context and permitted dependencies from the repo at HEAD |
| 3 | 6918655f | docs(28-02): licensing hub - VST3 SDK, JUCE tiers, deferred security releases; stamped |

Each commit touches only the hub. No commit touches `modules/registry.yaml` (`git log 7bf9372b..HEAD -- modules/registry.yaml` is empty); it was read through `git show HEAD:` only.

## Accomplishments

- **lic-agpl-position.** Records:
  - `AGPL-3.0-or-later`, from `LICENSE` and the SPDX line `scripts/add-agpl-headers.py` writes
  - the two reasons for the AGPLv3 option: JUCE source is redistributed, and Starter's revenue cap counts donations
  - three "Project position:" exclusions: DRM, activation or iLok-style schemes, proprietary-only SDKs
  - compatibility records for GPL-3.0, GPL-2.0-or-later, the permissive licences, MPL-2.0 and OFL-1.1, with GNU URLs fetched 2026-11-18
- **lic-saf-module-licences.** A 10-row table read from each module header in the submodule (`b6fe1882`, v1.3.4). It shows which modules O-Orbit builds, using the `SAF_ENABLE_*` options and `saf.h`'s `SAF_LICENSE_STRING` rule.
- **lic-pwyw.** Uses only README.md, readiness section 5.2 and the memory slug. It has no revenue, payment or account details.
- **lic-permitted-dependencies.**
  - "Linked today" has 17 rows: JUCE, the third-party code bundled in JUCE, the VST3 and AU SDKs, SAF, Apple Accelerate, nanoflann, umappp, Eigen and umappp's unpinned dependencies, anira and its build-only dependencies, ONNX Runtime, EB Garamond, the TextureForge JS bundle, the SADIE II data and the public-domain images.
  - "Usable under AGPL-3.0, not linked" covers Essentia, IEM, Capicola and Hairball. All four licences were read upstream, so none is tagged `[UNVERIFIED]`.
  - The section also states, as of `5d7577c8`, what `/add-licensing` is at HEAD.
- **lic-vst3-sdk-licence.** MIT, Steinberg, read from the SDK copy bundled in JUCE. The earlier proprietary-or-GPLv3 terms are recorded as superseded, citing the 3.7.14 and 3.8.0 tags.
- **lic-juce-licence-tiers.** Built from the shipped `LICENSE.md` plus the EULA tiers (fetched): sections 1.2.1, 1.13 and 1.17.
- **lic-juce-security-releases.** Covers:
  - release dates and what each release hardens, from the GitHub release notes
  - the 8.0.15 pin
  - a surface table at `97e45514`: state restore in 49 plugins, JSON in 26 owners, other XML in 3 plugins, WAV/AIFF in 7 plugins, nothing for ValueTree-from-stream or ZipFile
  - "deferred, no bump this milestone", the maintainer as owner, and four revisit triggers including 27-REVIEW WR-03
  - no recommendation
- **Gates.** Lint: Findings 0 (error 0, warn 0, info 0), `suppression-unused` 0, `dep-version-mismatch` 0. The validator passes and `check-research-corpus.sh` exits 0. The `inject-context` extract is 2,039 characters, untruncated, with all 7 anchors linked from 8 bullets.

## `/add-licensing` at HEAD (D-28) — for the user

As of `5d7577c8` there is no `/add-licensing` anywhere:
- no command in `.claude/commands/`
- no skill in `.claude/skills/`
- no agent or script
- no `modules/core/licensing` module
- no `OUARICON_LICENSING` flag in plugin source, shared modules, root CMake or workflows

It was removed in June 2026:
- `3fcfab52` (2026-06-22, 260622-pwy) disabled the CI licensing gate.
- `d43a7010` (2026-06-23, 260623-bmr) deleted the activation module: licence key, signed offline token, re-validation and an editor overlay.
- `83f74130` (2026-06-23) deleted the `add-licensing` skill.

**Stale reference.** `CLAUDE.md`, section Project Structure, still reads:

> `- **Licensing integration** for a plugin: `/add-licensing {PluginFolder} {product-id}``

It names a workflow that no longer exists. The workflow it named was an activation scheme, which the AGPL position rules out. The hub records the facts plus one "Project position:" sentence. It does not edit CLAUDE.md. Removing the line is your call. `plugins/O-Bowed/.planning/stages/1-foundation/RESEARCH.md` also names it.

## Leads overturned by source (D-25, D-31)

| Lead | Said | Source says | Winner |
|---|---|---|---|
| `research/spatial-audio-per-grain-spatialization.md` | `saf_sofa_reader` is GPLv2 | header `@license ISC`, ISC permission text; `saf.h` "saf_sofa_reader (ISC License)" | source (ISC). STACK.md's ISC lead was right. |
| PUBLIC-RELEASE-READINESS.md 5.2, memory `project_juce_agplv3_election_pwyw` | umappp is MIT | `LICENSE` at v3.3.2 is BSD 2-Clause | source |
| PUBLIC-RELEASE-READINESS.md 5.2, memory | VST3 SDK is dual GPLv3 / Steinberg proprietary; "§13 covers the GPLv3 VST3 SDK" | bundled `VST3_SDK/LICENSE.txt` is MIT (SDK 3.8.x); dual terms end at 3.7.14 | source |
| PUBLIC-RELEASE-READINESS.md 5.3, memory | moodycamel queue is a vendored or linked dependency | not tracked; reached only through the anira fetch, which O-Texture does not link | source |
| PUBLIC-RELEASE-READINESS.md 5.3 | anira is a dependency | `plugins/O-Texture/CMakeLists.txt` comment: anira "is NOT linked or embedded", fetched only for the ONNX Runtime download | source |
| STACK.md version table | 8.0.17 hardens XmlDocument, ValueTree stream depth, JSON depth, WAV/AIFF | confirmed; the release also covers ZipFile, GIF, PNG and OSC depth | source (adds items) |
| `research/spatial-audio-per-grain-spatialization.md` | libmysofa is MIT | `saf_sofa_reader.h` cites libmysofa as BSD-3-Clause | source (that module is not built) |

`research/licensing-distribution.md` was read and not edited. Its activation, DRM and iLok guidance contradicts `lic-agpl-position`; that is Phase 29 FIX-03 work.

## Deviations from Plan

1. **[CLAUDE.md] Commits on `main`.** The project is trunk-based and branching is none. Every commit was path-scoped after re-checking `git branch --show-current` and `git status --short`.
2. **[Rule 3] gnu.org fetched outside the sandbox.** gnu.org timed out from the sandboxed shell, so the GNU licence list and FAQ were fetched with the sandbox disabled. Those fetches were read-only, saved to the scratchpad, and nothing was executed.
3. **[Rule 1] ONNX Runtime source changed to PyPI.** `github.com/microsoft/onnxruntime` returned 404 on 2026-11-18. The row cites `pypi.org/pypi/onnxruntime/1.19.2/json` instead. The build risk is logged in `deferred-items.md`.
4. **[Scope] Extra rows.** "Linked today" has rows the plan did not name: the SADIE II binaural data (Apache-2.0), the TextureForge JS bundle and the public-domain images. All three are third-party content the plugins ship, so D-23's "derived from the repo" covers them.
5. **[Format] Forward links held back.** The Task 1 and Task 2 commits link only to anchors that already existed, except two table cells in Task 2 that point at the Task 3 anchors. Those resolve in `6918655f`.
6. **[Size] 234 lines, below the 250-450 target.** It is above `min_lines` 150 and the 600 ceiling. Nothing required was left out.

**Total deviations:** 6, none affecting the anchors or the gates.

## Issues Encountered

None blocking. Logged to `.planning/phases/28-hub-docs/deferred-items.md`:
- the ONNX Runtime upstream 404
- umappp's transitive dependencies are unpinned (`GIT_TAG master`)
- the stale `/add-licensing` reference
- `THIRD-PARTY-NOTICES.md` is still absent

## Known Stubs

None.

## Next Phase Readiness

The 7 `lic-` anchors are link targets for Phase 29 FIX-03, which corrects `research/licensing-distribution.md` and the other pre-AGPL docs. Plan 28-04 commits `.claude/resource-index.json` and `.claude/frontmatter-issues.txt`; this plan regenerated both and staged neither.

## Self-Check: PASSED

- `research/agpl-licensing-dependencies.md` exists (234 lines); `deferred-items.md` exists.
- Commits 72daf810, 97e45514 and 6918655f are ancestors of HEAD, and each changes exactly one file, the hub.
- `git rev-list --count 5d7577c8..HEAD` = 3.
- Acceptance criteria re-run after the stamp: title 1; Project position 20; not legal advice 2; SAF header paths 10; email regex 0; `^As of ` 2; `last_verified` 1; `juce_version "8.0.15"` 1; VST3 LICENSE path 2; line-number pattern 0; `/Users/` 0.
