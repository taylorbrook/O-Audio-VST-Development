---
phase: "29"
slug: "correction-pass-by-cluster"
status: verified
threats_open: 0
asvs_level: 1
created: "2026-11-18"
---

# Phase 29 — Security

> Per-phase security contract: threat register, accepted risks, and audit trail.
> Register authored at plan time (all 32 plans carry a `<threat_model>`: the 24 original plans and gap plans 29-25..29-32). ASVS level 1: mitigations verified at grep depth.
> `threats_open` counts only open threats at or above `workflow.security_block_on` (high).

---

## Trust Boundaries

| Boundary | Description | Data Crossing |
|----------|-------------|---------------|
| plugin / module / `~/JUCE` source → research docs | Facts and corrected snippets are transcribed from source into public docs | Symbol names, repo paths, versions |
| user memory dir → research docs | Docs cite private memory entries | Slugs only; no memory text, no home path |
| audit findings → doc status | A status or verification stamp asserts a doc was checked | `status`, `last_verified`, `juce_version` |
| validator baseline and lint caveats → corpus gate | Allowlists are data the gate trusts | Doc paths, rule caveats |
| shared checkout | Other sessions commit to the same index and HEAD | Commits |
| research/ → public origin (gap plans 29-25..29-27) | Committed doc text is published and injected into agents as `current` | Corrected snippets, "compiled and run" notes, source paths |
| shared tracked outputs → commits (29-28) | `.claude/resource-index.json` is rewritten by every session's research edits | Generated index |
| review record → later phases (29-28) | Phase 33 plans from the disposition file | Finding ids, dispositions, commit shas |

---

## Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation evidence | Status |
|-----------|----------|-----------|----------|-------------|---------------------|--------|
| T-29-01 | Tampering | research-lint-rules.yaml caveats | high | mitigate | `check-research-corpus.sh --self-test` 32 of 32 caught including S31/S32 (29-24-SUMMARY); fixture proof PASS | closed |
| T-29-02 | Tampering | git commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-03 | Information disclosure | hub census rows | medium | mitigate | Hub re-lint 0 errors; lint `memory-path-cited` 0 (`29-LINT-END.json`) | closed |
| T-29-04 | Repudiation | 29-gate.py false green | high | mitigate | Negative and positive controls recorded in 29-01-SUMMARY before `29-gate.py` was committed (7294007d); `--all-plans` green | closed |
| T-29-05 | Information disclosure | research docs of cluster 1a | medium | mitigate | Lint `memory-path-cited` 0 and `memory-slug-missing` 0 (`29-LINT-END.json`); per-file home-path counts in `research/` are equal to or below the phase base (no net addition); added-line email regex = 0 | closed |
| T-29-06 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-07 | Information disclosure | research docs of cluster 1b | medium | mitigate | Lint `memory-path-cited` 0 and `memory-slug-missing` 0 (`29-LINT-END.json`); per-file home-path counts in `research/` are equal to or below the phase base (no net addition); added-line email regex = 0 | closed |
| T-29-08 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-09 | Information disclosure | research docs of cluster 1c | medium | mitigate | Lint `memory-path-cited` 0 and `memory-slug-missing` 0 (`29-LINT-END.json`); per-file home-path counts in `research/` are equal to or below the phase base (no net addition); added-line email regex = 0 | closed |
| T-29-10 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-11 | Repudiation | verification stamps on audit-"current" docs | medium | mitigate | Gate G5 (stamp only on `current` docs, `last_verified` ≥ 2026-11-18, `juce_version` = pin) green in `29-gate.py --all-plans` (23 plans, 0 fails); claim-check results recorded per doc in the plan SUMMARY | closed |
| T-29-12 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-13 | Information disclosure | research docs of cluster 1e | medium | mitigate | Lint `memory-path-cited` 0 and `memory-slug-missing` 0 (`29-LINT-END.json`); per-file home-path counts in `research/` are equal to or below the phase base (no net addition); added-line email regex = 0 | closed |
| T-29-14 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-15 | Repudiation | suppressions on coefficient findings | medium | mitigate | No suppression written for the coefficient findings — all seven `Coefficients::make*` calls were fixed instead (29-07-SUMMARY); lint `suppressed` total 20, each with a reason | closed |
| T-29-16 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-17 | Information disclosure | research docs of cluster 2a | medium | mitigate | Lint `memory-path-cited` 0 and `memory-slug-missing` 0 (`29-LINT-END.json`); per-file home-path counts in `research/` are equal to or below the phase base (no net addition); added-line email regex = 0 | closed |
| T-29-18 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-19 | Information disclosure | research docs of cluster 2b | medium | mitigate | Lint `memory-path-cited` 0 and `memory-slug-missing` 0 (`29-LINT-END.json`); per-file home-path counts in `research/` are equal to or below the phase base (no net addition); added-line email regex = 0 | closed |
| T-29-20 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-21 | Information disclosure | research docs of cluster 2c | medium | mitigate | Lint memory rules 0; no net home-path addition. One line edited in `wavetable-synthesis-o-prism.md` kept its absolute home path (count 11 at base, 11 now) — see the note below the register | open — below high threshold (non-blocking) |
| T-29-22 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-23 | Information disclosure | research docs of cluster 2d | medium | mitigate | Lint `memory-path-cited` 0 and `memory-slug-missing` 0 (`29-LINT-END.json`); per-file home-path counts in `research/` are equal to or below the phase base (no net addition); added-line email regex = 0 | closed |
| T-29-24 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-25 | Repudiation | verification stamps on theory docs | medium | mitigate | Gate G5 (stamp only on `current` docs, `last_verified` ≥ 2026-11-18, `juce_version` = pin) green in `29-gate.py --all-plans` (23 plans, 0 fails); claim-check results recorded per doc in the plan SUMMARY | closed |
| T-29-26 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-27 | Repudiation | verification stamps on JUCE-heavy voice docs | medium | mitigate | Gate G5 (stamp only on `current` docs, `last_verified` ≥ 2026-11-18, `juce_version` = pin) green in `29-gate.py --all-plans` (23 plans, 0 fails); claim-check results recorded per doc in the plan SUMMARY | closed |
| T-29-28 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-29 | Information disclosure | WebView user-data-folder example | medium | mitigate | The WebView example uses `withUserDataFolder` with a JUCE special-location call, no literal user path; added-line home-path grep on the two WebView docs = 0 | closed |
| T-29-30 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-31 | Information disclosure | signing material in licensing-distribution | high | mitigate | `grep -cE 'Developer ID Application|\b[A-Z0-9]{10}\b' research/licensing-distribution.md` = 0; signing table replaced by a pointer to the CI workflow and a memory slug (a60cfc86); added-line email regex = 0 | closed |
| T-29-32 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-33 | Information disclosure | research docs of cluster 4a | medium | mitigate | Lint `memory-path-cited` 0 and `memory-slug-missing` 0 (`29-LINT-END.json`); per-file home-path counts in `research/` are equal to or below the phase base (no net addition); added-line email regex = 0 | closed |
| T-29-34 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-35 | Repudiation | SAF licence statements | medium | mitigate | SAF licence table replaced by links to `lic-saf-module-licences` and `lic-agpl-position` (59a37714); asserted by `test-phase29-corrections.sh` | closed |
| T-29-36 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-37 | Repudiation | verification stamps on large audit-"current" docs | medium | mitigate | Gate G5 (stamp only on `current` docs, `last_verified` ≥ 2026-11-18, `juce_version` = pin) green in `29-gate.py --all-plans` (23 plans, 0 fails); claim-check results recorded per doc in the plan SUMMARY | closed |
| T-29-38 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-39 | Denial of service | unique database content after superseding (D-28) | medium | mitigate | All 55 `##` sections of the database mapped to a sibling section in the section map (c451ee15); `superseded_by` set; gate G4 green | closed |
| T-29-40 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-41 | Tampering | dependency version facts | medium | mitigate | Lint `dep-version-mismatch` 0 corpus-wide (start 4); `test-phase29-corrections.sh` asserts umappp 3.3.2, anira 2.1.0, ORT 1.19.2 | closed |
| T-29-42 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-43 | Repudiation | dependency licence verdicts | medium | mitigate | Licence verdicts link `lic-permitted-dependencies` / `lic-juce-licence-tiers` (20534b70); asserted by `test-phase29-corrections.sh` | closed |
| T-29-44 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-45 | Tampering | links to docs Phase 30 is still writing | medium | mitigate | No link to a not-yet-existing doc written; 9 requests filed in `link-requests-5c.md` (76c248fa); lint `repo-path-missing` reported 0 | closed |
| T-29-46 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-47 | Repudiation | stale prices and product claims | low | mitigate | Nine docs `status: snapshot` with as-of month in banner and `stale_reason`; 0 deleted lines on every market doc (6eeec16c, 1e691d40) | closed |
| T-29-48 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-49 | Tampering | validator baseline | high | mitigate | Baseline shrunk 13 → 0 from a validator run that exits 0 on all 104 docs (f65433a8); CHECK 1 equality green; self-test S1/S2 caught | closed |
| T-29-50 | Repudiation | SC2 / ownership claims | medium | mitigate | SC2 39 of 39 mapped and ownership 0 violations recorded in 29-24-SUMMARY; SC2 now re-runnable as `test-phase29-corrections.sh` (118e7c90) | closed |
| T-29-51 | Tampering | commits in the shared checkout | high | mitigate | No commit in `71c31c92..HEAD` touches `.claude/agent-memory/`, `modules/`, `plugins/` or `.planning/state.json` (`git log --name-only` grep = 0); 29-24 ownership check: 0 violations across 96 research commits | closed |
| T-29-52 | Repudiation | licensing conclusions in spokes | medium | mitigate | Six licensing spokes link `agpl-licensing-dependencies.md#lic-` instead of restating conclusions; asserted by `test-phase29-corrections.sh` | closed |
| T-29-53 | Repudiation | thread-safety claim in a public doc | medium | mitigate | `emitEventIfBrowserIsVisible` marked `[UNVERIFIED]` with the source file cited (83fd8b03); asserted by `test-phase29-corrections.sh` | closed |
| T-29-54 | Tampering | commits in the shared checkout (29-25) | high | mitigate | Gap commits `a736cdf7..a584b142`: every `docs(29-25..28)` commit names one file class only — the 8 task commits each touch exactly one `research/*.md` doc owned by its plan, the rest only that plan's SUMMARY, `29-REVIEW-DISPOSITION.md`, or `STATE.md` + `ROADMAP.md` (`git log --name-only`); grep for `.claude/agent-memory/`, `modules/`, `plugins/`, `.planning/state.json`, `.claude/resource-index.json` in those commits = 0; 29-25 commits `8c7d60c9`, `1869415e`, `25def2b6` touch only the delay and dynamics docs | closed |
| T-29-55 | Repudiation | "compiled and run" notes in the delay / dynamics docs | medium | mitigate | Fence sha256 re-extracted from `git:HEAD` (`a584b142`) at audit time equals the passing-run sha in 29-25-SUMMARY for all three classes (BBDDelay `bb43e64c`, TapeDelay `c1a44a07`, LookAheadCompressor `37f94497`); negative controls on base `a736cdf7` recorded with base fence shas and measured defects (peak 3, 2x LFO rate, exit 133). Harness not re-executed by this audit | closed |
| T-29-56 | Information disclosure | juce8-multichannel-spatial-audio.md Sources block | medium | mitigate | `grep -cE '/Users/|/home/[a-z]' research/juce8-multichannel-spatial-audio.md` = 0; the seven Sources lines are repo-relative `modules/juce_...` paths (`0feebe0b`) | closed |
| T-29-57 | Tampering | commits in the shared checkout (29-26) | high | mitigate | Gap commits `a736cdf7..a584b142`: every `docs(29-25..28)` commit names one file class only — the 8 task commits each touch exactly one `research/*.md` doc owned by its plan, the rest only that plan's SUMMARY, `29-REVIEW-DISPOSITION.md`, or `STATE.md` + `ROADMAP.md` (`git log --name-only`); grep for `.claude/agent-memory/`, `modules/`, `plugins/`, `.planning/state.json`, `.claude/resource-index.json` in those commits = 0; 29-26 commits `05ac0a9b`, `27923ee1`, `0feebe0b` touch only the microtonality and multichannel docs; `plugins/` untouched | closed |
| T-29-58 | Repudiation | "compiled and run" claims in the binaural doc | medium | mitigate | Fence sha256 re-extracted from `git:HEAD` (`a584b142`) at audit time equals the passing-run sha in 29-27-SUMMARY (§6.3 prepareToPlay `1d1e1eb2`, §4.6 `473edc45`); negative controls on base `e86cf43e` recorded for B = 300 / 480 (max error 7.12 / 8.02), §4.6 at B = 300 (getSize 512 < 600) and the filter load (ASan heap-buffer-overflow). Harness not re-executed by this audit | closed |
| T-29-59 | Tampering | commits in the shared checkout (29-27) | high | mitigate | Gap commits `a736cdf7..a584b142`: every `docs(29-25..28)` commit names one file class only — the 8 task commits each touch exactly one `research/*.md` doc owned by its plan, the rest only that plan's SUMMARY, `29-REVIEW-DISPOSITION.md`, or `STATE.md` + `ROADMAP.md` (`git log --name-only`); grep for `.claude/agent-memory/`, `modules/`, `plugins/`, `.planning/state.json`, `.claude/resource-index.json` in those commits = 0; 29-27 commits `b5bd443b`, `5352cda7` touch only the binaural doc; the foreign commit `a439fbb9` (another session, `plugins/O-simpleDrumMachine/`) landed in the window and shares no path with them | closed |
| T-29-60 | Tampering | resource index commit | high | mitigate | No commit in `a736cdf7..a584b142` touches `.claude/resource-index.json` (`git log -- <path>` = 0): the rescan left it byte-identical, so nothing was committed (29-28-SUMMARY). At audit time `git hash-object` of the working file = `HEAD:` blob `efa5d3e7` and `git status --porcelain -- research .claude/resource-index.json` is empty | closed |
| T-29-61 | Repudiation | review dispositions | medium | mitigate | `29-REVIEW-DISPOSITION.md` (`f9571acc`) table: 20 ids (WR-01..09, IN-01..11), 8 `fixed` each with plan and commit sha (all 8 shas are the task commits above), 12 `deferred` each with a Phase 33 reason, 0 open; the deferred list is repeated in 29-28-SUMMARY | closed |
| T-29-62 | Tampering | commits in the shared checkout (29-29) | high | mitigate | Each 29-29 task commit (`102f7d5a`, `198a515b`, `76636742`, `916a09d3`, `315e8ac9`, `2f2e7f6b`) names exactly one path; close-out `2e60126f` names only `.planning/STATE.md`, `.planning/ROADMAP.md` and `29-29-SUMMARY.md` (`git show --name-only`). No commit of the two plans in `da646617..37629628` touches `.claude/resource-index.json`, `.claude/agent-memory/`, `.claude/compaction-snapshot.md`, `.planning/state.json`, `modules/` or `plugins/`; the one foreign commit in the window (`f5e44349`) touches only `plugins/O-simpleDrumMachine/` | closed |
| T-29-63 | Repudiation | "compiled and run" notes and measured values (29-29) | medium | mitigate | Fence sha256 re-extracted from `git:HEAD` (`37629628`) at audit time equals 29-29-SUMMARY Table B for all seven fences; the h29 run log records OK for all six cases at `2f2e7f6b` with 0 FAIL and every negative control confirmed on base `da646617`; no research doc changed after `2f2e7f6b`. The harness itself was not re-run by this audit | closed |
| T-29-64 | Information disclosure | new note text in public docs (29-29) | medium | mitigate | The five doc commits add 26 lines, none with an absolute, home, tmp or scratch path, account name, memory filename or e-mail address; home-path count is 0 in each of the five docs at base and HEAD, and the `research/` total is 25 at both | closed |
| T-29-65 | Tampering | test-phase29-corrections.sh (29-30) | medium | mitigate | `git diff da646617 37629628` on the script: 224 insertions, 0 deletions; `comm -23` of the earlier PASS sets (45 and 49 lines) against the current run is empty; run exits 0 with 77 PASS, 0 FAIL; all 17 new negative controls fail on content, each reading `git show <fix sha>^:<doc>` | closed |
| T-29-66 | Repudiation | review dispositions (29-30) | medium | mitigate | `29-REVIEW-DISPOSITION.md` changed only by `b296a4fe`: 31 ids, `open: 0`, `total: 31`; fixed GWR rows cite their doc commits, all six deferred rows start `Phase 33:`; committed `ledger` check (`1f040fa1`) passes and its three negative controls fail on content | closed |
| T-29-67 | Tampering | resource index and other sessions' files (29-30) | high | mitigate | No commit in `da646617..37629628` touches `.claude/resource-index.json` (`git log -- <path>` = 0); working file equals the `HEAD` blob; 29-30 task commits each name one path and close-out `37629628` names only `STATE.md`, `ROADMAP.md`, `REQUIREMENTS.md`; no other session's uncommitted file appears in any commit of the range | closed |
| T-29-68 | Tampering | commits in the shared checkout (29-31) | high | mitigate | Each 29-31 task commit names exactly one path: `6a1487bd` and `2cfe1947` one research doc each, `5e5c2018` and `9576667d` the test script; `3261a567` names only `29-31-SUMMARY.md`, close-out `9bdf4864` only `.planning/STATE.md` and `.planning/ROADMAP.md` (`git log --name-status`). The foreign-edit window `30447d4d..49d75a26` has 0 commits on the two docs, the test script and the ledger. No commit in `49d75a26..3fd0cd8f` touches `.claude/resource-index.json`, `.claude/agent-memory/`, `.claude/compaction-snapshot.md`, `.planning/state.json`, `modules/` or `plugins/`; the range is linear, 9 commits, all with `29-31` or `29-32` subjects, no foreign commit | closed |
| T-29-69 | Repudiation | "compiled and run" notes and measured values (29-31) | medium | mitigate | Fence sha256 recomputed from `git:HEAD` (`3fd0cd8f`) at audit time equals 29-31-SUMMARY Table B for all nine fences (four edited, five equal to base `49d75a26`); no research doc changed after `2cfe1947`. The h31 run log records OK on `git:HEAD` after each doc commit (`6a1487bd`, `2cfe1947`) and for both cases at `9576667d`: 0 FAIL, 0 NEGCTL-MISSED, 13 NEGCTL-CONFIRMED, 2 CONTROL; every old-code value quoted in the five new notes has a confirmed control. Five fixed-side cases (bin-after, bin-reprep, bin-reprep-480, upols-fresh-256, upols-fresh-480) have no base-side line and back no old-code value (four are SUMMARY deviation 2; the plan gave bin-after none). The harness itself was not re-run by this audit | closed |
| T-29-70 | Information disclosure | new note text in public docs (29-31) | medium | mitigate | The two doc commits add 27 lines (dynamics 11, binaural 16), none with an absolute, home, tmp or scratch path, account name, memory filename or slug, or e-mail address; the `/Users/` count is 0 in both docs at base `49d75a26` and at HEAD, and the `research/` total is 25 at both; both frontmatter blocks are byte-identical to base | closed |
| T-29-71 | Tampering | test-phase29-corrections.sh (29-31) | medium | mitigate | `git diff 49d75a26 9576667d` on the script: 75 insertions, 0 deletions; `comm -23` of the 77 PASS lines saved before the plan against the 88 saved at `9576667d` is empty, and the `49d75a26` script body re-run on the current tree loses no PASS line (its one FAIL is the `ledger: 31` case that 29-32 renamed); the current run exits 0 with 91 PASS, 0 FAIL; both new GAP rows fail on `git show <full fix sha>^:<doc>` and all seven partial-revert controls (4 `g2cr-01`, 3 `g2wr-03`) fail on content. Residual, outside the declared controls: removing only the `return;` of the §6.4 guard leaves `g_g2wr03` green (audit probe, in memory); same class as G2WR-01, for Phase 33 | closed |
| T-29-72 | Tampering | test-phase29-corrections.sh ledger block (29-32) | medium | mitigate | `git diff 9576667d 3fd0cd8f` on the script: 16 insertions, 8 deletions, all in the ledger block (`LEDGER_IDS`, `LEDGER_FIXED`, three count checks, two id regexes, the case name); `comm -23` of the 88 PASS lines saved before the plan against the current run prints only `PASS ledger: 31 findings dispositioned, open 0`; the table-only `G2WR-02` flip control fails on content, which proves the widened id class; the three earlier ledger controls are unchanged lines and still pass | closed |
| T-29-73 | Repudiation | review dispositions (29-32) | medium | mitigate | `29-REVIEW-DISPOSITION.md` changed only by `1fd681bb` (53 insertions, 1 deletion: `total: 31`): 41 ids, frontmatter and table agree in id order, severity and disposition, `open: 0`, `total: 41`, 15 fixed and 26 deferred. G2CR-01 cites `6a1487bd`, `5e5c2018` and `9576667d`, G2WR-03 cites `2cfe1947` and `9576667d`: all resolve, all are 29-31 task commits and ancestors of HEAD; the eight deferred G2 rows start `Phase 33:`. The committed `ledger` case passes and its six negative controls fail on content, including the sha-stripped G2CR-01 row | closed |
| T-29-74 | Tampering | resource index and other sessions' files (29-32) | high | mitigate | No commit in `49d75a26..3fd0cd8f` touches `.claude/resource-index.json` (`git log -- <path>` = 0); the working file equals the `HEAD` blob `efa5d3e7` and `git status --porcelain` on it is empty. `1fd681bb` names exactly two paths (the ledger and the test script), `88c9efb8` only `29-32-SUMMARY.md`, close-out `3fd0cd8f` only `STATE.md`, `ROADMAP.md` and `REQUIREMENTS.md`. The other sessions' dirty files in the working tree at audit time (5 modified, 5 untracked) appear in no commit of the range | closed |
| T-29-SC | Tampering | npm/pip/cargo installs | high | accept | No package installs in any plan; compile harnesses used the existing `~/JUCE` tree and clang | closed |

*Status: open · closed · open — below high threshold (non-blocking)*
*Severity: critical > high > medium > low — only open threats at or above workflow.security_block_on count toward threats_open*
*Disposition: mitigate (implementation required) · accept (documented risk) · transfer (third-party)*

### Note on absolute home paths (below threshold, not blocking)

The information-disclosure mitigations cover what this phase wrote: memory is cited by slug only and no home path was
added (per-file counts are equal to or below the phase base `71c31c92`). They do not remove what was already there.
32 lines in 8 research docs still carry an absolute home path that includes the account name
(`wavetable-synthesis-o-prism` 11, `juce8-multichannel-spatial-audio` 7, `wavetable-synthesis-o-intonationpad` 5,
`repo-modernization-audit-2026-09-21` 4, `O-Contrabass-body-acoustics` 2, and one each in three more). One of the
`wavetable-synthesis-o-prism` lines was edited by plan 29-10 and kept its path, which is why T-29-21 is recorded as
open below threshold. Rewriting these to repo-relative paths was outside this pass's edit rules and is listed for
Phase 33 (29-08-SUMMARY open items).

Update 2026-11-19 (gap plans): plan 29-26 made the seven `juce8-multichannel-spatial-audio` lines repo-relative
(T-29-56, `0feebe0b`). 25 lines in 7 research docs remain (`wavetable-synthesis-o-prism` 11,
`wavetable-synthesis-o-intonationpad` 5, `repo-modernization-audit-2026-09-21` 4, `O-Contrabass-body-acoustics` 2,
and one each in three more); they are deferred to Phase 33 as review finding IN-01. T-29-21 stays open below
threshold: no risk acceptance has been recorded for it.

---

## Accepted Risks Log

| Risk ID | Threat Ref | Rationale | Accepted By | Date |
|---------|------------|-----------|-------------|------|
| R-29-01 | T-29-SC | No package installs occur in this phase; JUCE is the existing local checkout and no FetchContent build is run | plan-time register | 2026-11-18 |

---

## Security Audit

| Audit Date | Threats found | Closed | Open |
|------------|---------------|--------|------|
| 2026-11-18 | 54 | 53 | 1 (medium, below block threshold) |

## Security Audit 2026-11-19

| Metric | Count |
|---|---|
| Threats found | 62 |
| Closed | 61 |
| Open | 1 |

Open 1 = T-29-21 (medium, below the high block threshold, non-blocking; not accepted). This audit added T-29-54..T-29-61 from gap plans 29-25..29-28: 8 found, 8 closed.

## Security Audit 2026-11-19

| Metric | Count |
|---|---|
| Threats found | 68 |
| Closed | 67 |
| Open | 1 |

Open 1 = T-29-21 (medium, below the high block threshold, non-blocking; not accepted), unchanged. This audit added T-29-62..T-29-67 from gap plans 29-29 and 29-30: 6 found, 6 closed.

## Security Audit 2026-11-19

| Metric | Count |
|---|---|
| Threats found | 75 |
| Closed | 74 |
| Open | 1 |

Open 1 = T-29-21 (medium, below the high block threshold, non-blocking; not accepted), unchanged. This audit added T-29-68..T-29-74 from gap plans 29-31 and 29-32: 7 found, 7 closed.
