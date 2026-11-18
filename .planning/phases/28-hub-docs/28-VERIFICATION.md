---
phase: 28-hub-docs
verified: 2026-11-18T21:15:00Z
status: passed
score: 4/4 must-haves verified
covered_files:
  - .claude/scripts/check-research-corpus.sh
  - .claude/scripts/research-lint-rules.yaml
  - .claude/scripts/tests/test-hub-structure.sh
  - .planning/phases/28-hub-docs/28-01-PLAN.md
  - .planning/phases/28-hub-docs/28-01-SUMMARY.md
  - .planning/phases/28-hub-docs/28-02-PLAN.md
  - .planning/phases/28-hub-docs/28-02-SUMMARY.md
  - .planning/phases/28-hub-docs/28-03-PLAN.md
  - .planning/phases/28-hub-docs/28-03-SUMMARY.md
  - .planning/phases/28-hub-docs/28-04-PLAN.md
  - .planning/phases/28-hub-docs/28-04-SUMMARY.md
  - research/README.md
  - research/agpl-licensing-dependencies.md
  - research/host-format-quirks.md
  - research/juce8-realtime-safety-traps.md
covered_digest: "v4:sha256:6aca5391d0291c0fd63c68e357914d5dbec7a68e1ad2ff53b1d0cd8d068c383e"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: passed
  previous_score: 4/4
  previous_verified_at_commit: 59960e91
  delta_commit: d5c6fb13
  gaps_closed:
    - "WR-02 second half: rt-oversampler-no-chunk Right snippet member default `int maxBlock = 0;` is now `512`"
    - "IN-03 bullet half: licensing hub opening bullet now splits 8.0.16 (String input) from 8.0.17 (XML, JSON, WAV, AIFF parsers), matching the hub's own release table"
  gaps_remaining: []
  regressions: []
---

# Phase 28: Hub Docs Verification Report

**Phase Goal:** RT-safety traps, AGPL licensing and dependencies, and host/format quirks each have one canonical, source-verified home with stable anchors. Corrections and gap docs link to it instead of re-explaining.
**Verified:** 2026-11-18
**Status:** passed
**Re-verification:** Yes. The previous report (status passed, 4/4, at 59960e91) went stale when d5c6fb13 landed. This run inspects that commit, re-runs every gate on the current tree, and carries forward only what the commit cannot have touched.

## Delta Review: d5c6fb13

`git show d5c6fb13 --stat` touches exactly three files, 4 lines changed. `git log 59960e91..HEAD` on `.claude/scripts`, `research/README.md` and `research/host-format-quirks.md` is empty, so the gate script, lint rules registry, README and host hub are byte-identical to what the previous report checked.

| Edit | File | Before | After | Verdict |
|------|------|--------|-------|---------|
| WR-02, member default | `research/juce8-realtime-safety-traps.md:266` | `int maxBlock = 0;` | `int maxBlock = 512;   // never 0: a processBlock before prepareToPlay must still advance` | Correct. With `prepareToPlay` already flooring to `jmax (1, samplesPerBlock)`, the default now also guarantees `start += maxBlock` advances when `processBlock` runs first. The default 512 matches the three shipped fixes (O-Prism, O-AnalogSaturation, O-simpleFM) the previous report cited. The line count is unchanged (589), so no anchor or line-number citation shifted. `grep "maxBlock = 0" research/*.md` returns nothing, so no other hub snippet carries the old default. The snippet sits inside the fenced block under the Right label, so lint classification of Wrong-vs-Right snippets is unaffected (10 info findings, same as before). |
| IN-03, bullet half | `research/agpl-licensing-dependencies.md:33` | "8.0.16 and 8.0.17 harden XML, JSON, WAV and AIFF parsing" | "8.0.16 hardens String input and 8.0.17 hardens XML, JSON, WAV and AIFF parsing" | Correct. It now agrees with the release table at lines 207 and 208 (8.0.16-security: "malformed String input"; 8.0.17-security: WAV and AIFF, XmlDocument, JSON, ValueTree, OSC, ZipFile, GIF, PNG). The "pin stays 8.0.15, a deferred decision owned by the maintainer" clause and the `lic-juce-security-releases` link are intact. The summary frontmatter (line 16) already said "8.0.16 / 8.0.17 security releases" and needs no change. |
| Disposition | `28-REVIEW-DISPOSITION.md` | WR-02 `fixed` (1ae98211 only); IN-03 `open` `-` | WR-02 cites the follow-up; IN-03 `open` with a note that the surfaces table still has no 8.0.16 String-input row | Accurate and honest. IN-03 is left open because the table half is not done, which matches what I found. |

Nothing in the commit broke an anchor, a rule, a README row or a gate (see Gate Re-run).

## Goal Achievement

The ROADMAP success criteria are the contract. SC4 was re-run in full on the current tree. SC1 and SC2 were re-checked on the two edited hubs. SC3's host hub is unchanged since the last verification; its evidence is carried forward and cross-confirmed by the gates that re-ran.

### Observable Truths

| # | Truth (ROADMAP SC) | Status | Evidence |
|---|--------------------|--------|----------|
| 1 | SC1: RT hub has 8 anchored trap entries, each with symptom / wrong / right / detection gate / matrix / lint rule / memory slug; each cites JUCE 8.0.15 symbol and file; notes the two NE-patched VST3 files; every rule in `research-lint-rules.yaml` points at an existing hub anchor | ✓ VERIFIED | Re-run on current tree: `test-hub-structure.sh` exit 0, asserting all labelled fields on every anchored section, plus its negative controls. `research-lint.py` on the RT hub: 10 findings (0 error, 0 warn, 10 info); `memory-slug-missing`, `memory-path-cited`, `repo-path-missing` all 0. CHECK 13 confirms every reserved anchor appears once, directly above a heading, in its own hub. The `rt-oversampler-no-chunk` entry still has Wrong, Right (now with the safer default), Shipped example, Verified against, Detection gate and lint rule; its Verified-against claim (`Oversampling::initProcessing` sizing, `jassert`-only length check) is untouched by the edit. Carried forward from the previous report (artifacts unchanged apart from the one line): 8 `###` trap entries plus the `####` sub-entry map to the 8 HUB-01 traps; the five JUCE 8.0.15 symbols were spot-checked in `~/JUCE`; both NE-patched files are named and match `vendored/JUCE-overrides`. |
| 2 | SC2: licensing hub states AGPL-3.0 position and PWYW; lists permitted dependencies (SAF per-module licences resolving the `saf_sofa_reader` ISC vs GPLv2 disagreement, VST3 SDK MIT, JUCE tiers, Essentia/IEM usable); records JUCE 8.0.16/8.0.17 as deferred; labels legal conclusions as project position | ✓ VERIFIED | Re-read `research/agpl-licensing-dependencies.md` at HEAD: 234 lines, 7 `lic-` anchors, `lic-juce-security-releases` still carries the release table, current pin 8.0.15, and the deferred decision. The opening bullet now agrees with that table (see Delta Review), which removes the one internal contradiction the previous report flagged against this truth. Validator exit 0, lint 0 findings, citation rules 0. Carried forward: SAF per-module licences re-read from the headers in `plugins/O-Orbit/libs/SAF`; VST3 SDK MIT and JUCE AGPLv3/commercial confirmed in `~/JUCE`; "Project position:" labelling and the "not legal advice" bullet present. |
| 3 | SC3: host hub covers Logic surround (named formats, 7.1 device vs buffer order), sidechain (AU unrouted = silence, base-bypass leak), Dorico keyswitch / NE (incl. live mid-note NE dropped), VST3 nested parameter writes, AU cache; every entry carries a memory slug or repo-path citation | ✓ VERIFIED | `research/host-format-quirks.md` is unchanged since 59960e91 (329 lines, no commit in `59960e91..HEAD`). Re-run gates that cover it: validator exit 0; lint 0 findings with `memory-slug-missing` 0; `test-hub-structure.sh` exit 0 including its host negative controls (removing a Cause field, deleting a summary-table row, removing an UNVERIFIED marker are each caught); CHECK 13 sees its 11 `host-` anchors. Carried forward: 11 `host-` anchors, one per required topic; the WR-01 fix (Emagic 7.1 order matches `juce_CoreAudioLayouts_mac.h:117`). |
| 4 | SC4: all three hubs pass validator, citation checker and lint with 0 errors; README hub table lists the final anchors; corpus-check exits 0 | ✓ VERIFIED | See Gate Re-run: every command exits 0 on the current tree; self-test 30 of 30 mutations caught with positive control passing. |

**Score:** 4/4 truths verified (0 present, behavior-unverified; the deliverables are documents and gates, so no state-transition or cleanup invariants are asserted).

The "corrections and gap docs link to it" clause is delivered as infrastructure: stable anchors, the README "Corrected callout" convention and the CHECK 13 gate. The spoke-doc corrections themselves belong to later phases (FIX-xx, still open in REQUIREMENTS.md), not to Phase 28.

### Gate Re-run (current tree, HEAD after d5c6fb13)

| Gate | Command | Result | Status |
|------|---------|--------|--------|
| Frontmatter validator, 3 hubs | `python3 .claude/hooks/validators/validate-research-frontmatter.py research/<hub>.md` | exit 0 for RT, licensing, host | ✓ PASS |
| Lint, RT hub | `python3 .claude/scripts/research-lint.py research/juce8-realtime-safety-traps.md` | exit 0; 10 findings (0 error, 0 warn, 10 info); citation rules 0 | ✓ PASS |
| Lint, licensing hub | same on `agpl-licensing-dependencies.md` | exit 0; 0 findings; citation rules 0 | ✓ PASS |
| Lint, host hub | same on `host-format-quirks.md` | exit 0; 0 findings; citation rules 0 | ✓ PASS |
| Corpus gate | `bash .claude/scripts/check-research-corpus.sh` | exit 0, "PASS, 104 research docs"; CHECK 13 "27 reserved anchors, each once in its own hub file directly above a heading; no unregistered hub anchor" | ✓ PASS |
| Gate self-test | `bash .claude/scripts/check-research-corpus.sh --self-test` | exit 0, "30 of 30 mutations caught, positive control passed, 234 s" | ✓ PASS |
| Hub structure suite | `bash .claude/scripts/tests/test-hub-structure.sh` | exit 0, all PASS and NEGCTL lines | ✓ PASS |
| Lint fixture proof | `bash .claude/scripts/tests/test-research-lint-fixture-commit.sh` | exit 0, "research-lint fixture-commit proof: PASS" | ✓ PASS |

The 10 RT-hub lint findings are the same quoted Wrong snippets as before, each downgraded to info by a nearby caveat. The edit did not change the count.

### Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `research/juce8-realtime-safety-traps.md` | HUB-01 hub, 589 lines | ✓ VERIFIED | Re-checked at HEAD: line count unchanged, Right snippet default fixed, gates pass |
| `research/agpl-licensing-dependencies.md` | HUB-02 hub, 234 lines | ✓ VERIFIED | Re-checked at HEAD: line count unchanged, bullet matches table, gates pass |
| `research/host-format-quirks.md` | HUB-03 hub, 329 lines | ✓ VERIFIED | Untouched since 59960e91; gates re-run and pass |
| `research/README.md` | Hub table and reserved anchors | ✓ VERIFIED | Untouched; CHECK 11 and CHECK 13 pass against it (27 of 27) |
| `.claude/scripts/research-lint-rules.yaml` | Hub anchor registry | ✓ VERIFIED | Untouched; anchors resolve |
| `.claude/scripts/check-research-corpus.sh` | CHECK 11 pairs, CHECK 13, S27 to S30 | ✓ VERIFIED | Untouched; runs, exits 0, self-test 30/30 |
| `.claude/scripts/tests/test-hub-structure.sh` | Nyquist structure and negative-control tests | ✓ VERIFIED | Untouched; exits 0 |

### Key Link Verification

| From | To | Via | Status | Details |
|------|----|-----|--------|---------|
| lint rules YAML (8 rt rules) | RT hub anchors | `anchor` field | ✓ WIRED | CHECK 11 / 13 pass; fixture-commit proof raises the oversampler rule's match count 16 to 17 on a planted bad sample |
| README Reserved anchors table | hub files | CHECK 11 / CHECK 13 | ✓ WIRED | 27 of 27 |
| hub Memory / Source fields | memory directory | slug citation | ✓ WIRED | `memory-slug-missing` 0 in all three hubs |
| licensing hub opening bullet | `#lic-juce-security-releases` | in-page link | ✓ WIRED | Anchor exists; bullet text now consistent with the section it links to |
| host hub Related traps | RT hub `#rt-oversampler-no-chunk` | cross-hub link | ✓ WIRED | Anchor unchanged at the same position |

### Data-Flow Trace (Level 4)

Not applicable: documents and gates, no rendered dynamic data.

### Behavioral Spot-Checks

The gate commands in the Gate Re-run table are the behavioral checks. I did not recompile the `rt-oversampler-no-chunk` Right snippet: the "Compiled against JUCE 8.0.15" stamp relies on a harness kept outside the repo by design. The edit changes only an `int` member initialiser from `0` to `512`, which cannot change whether the snippet compiles, and the previous run's stamp ("prepared for 256 samples, fed one 1024-sample block without fault") exercises the prepared path, which the member default does not affect.

### Probe Execution

SKIPPED: the phase declares no `scripts/*/tests/probe-*.sh` probes.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|-------------|-------------|-------------|--------|----------|
| HUB-01 | 28-01, 28-04 | RT-safety trap hub, 8 traps, verified against JUCE 8.0.15, with the 7 fields | ✓ SATISFIED | SC1 evidence |
| HUB-02 | 28-02, 28-04 | AGPL position, PWYW, permitted dependencies, deferred 8.0.16/8.0.17, project-position labelling | ✓ SATISFIED | SC2 evidence |
| HUB-03 | 28-03, 28-04 | Host and format quirks hub | ✓ SATISFIED | SC3 evidence |

All three IDs declared across the four PLAN `requirements:` fields (28-01 HUB-01, 28-02 HUB-02, 28-03 HUB-03, 28-04 HUB-01..03) appear in REQUIREMENTS.md and map to Phase 28 in its traceability table. No orphaned requirement: REQUIREMENTS.md maps no other ID to Phase 28.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|------|------|---------|----------|--------|
| `research/juce8-realtime-safety-traps.md` | 266 | WR-02 residual from the previous report: member default `int maxBlock = 0;` | resolved | Now `512` with an explanatory comment. No longer a finding. |
| `research/agpl-licensing-dependencies.md` | 33 vs 207 | IN-03 internal contradiction between opening bullet and release table | resolved (bullet half) | Bullet now matches the table. |
| `research/agpl-licensing-dependencies.md` | surfaces table under `lic-juce-security-releases` | IN-03 table half (open, per disposition): the "Suite surfaces that parse input a user can supply" table is keyed by 8.0.17 items and has no row for 8.0.16 String input | ℹ️ Info | The release table itself records 8.0.16 correctly, so SC2 stands. Triage before Phase 29 relies on the surfaces table for the deferred decision. |
| `research/juce8-realtime-safety-traps.md` | 83 | IN-01 (open): "no C++ source declares its own `getLatencySamples()`" is overstated; `plugins/O-Emulator/Source/dsp/FixedChunkFeeder.h:68` declares a non-processor static helper | ℹ️ Info | Wording only. |
| `research/juce8-realtime-safety-traps.md` | 574 | IN-02 (open): early return described as equality; 8.0.15 uses `approximatelyEqual` | ℹ️ Info | Mechanism wording; NaN conclusion holds. |
| `research/juce8-realtime-safety-traps.md` | 133-140 | IN-08 (open): `fixed` / `unrecorded` used for four owners that never had the defect | ℹ️ Info | Could mislead Phase 33's coverage audit. |
| `.claude/scripts/tests/test-hub-structure.sh`, `check-research-corpus.sh` | various | IN-04 to IN-07 (open): dead helper and temp-dir leak, assertion duplicating CHECK 13, uncovered CHECK 13 branches, fence scan from line 1 | ℹ️ Info | Gate hygiene; the gate and its 30/30 self-test pass. |
| all changed files | n/a | Debt markers `TBD` / `FIXME` / `XXX` | none | None introduced by d5c6fb13; prior hit was the literal replacement string in a negative-control test. No blocker. |

No blocker and no warning remain. The only prior warnings (WR-02 residual, IN-03 contradiction) are closed by d5c6fb13.

### Open Review Findings vs Requirements

Per 28-REVIEW-DISPOSITION.md as updated by d5c6fb13: WR-01 and WR-02 `fixed`; IN-01, IN-02, IN-03 (table half), IN-04 to IN-08 `open`. None leaves HUB-01, HUB-02 or HUB-03, or any of SC1 to SC4, unmet. 28-SECURITY.md (15 of 15 threats closed) is unaffected by a one-line snippet default and a rewording of one bullet; neither adds a home path or a memory path.

### Human Verification Required

None. Limits on what this verification could confirm, neither a must-have:
- The "Compiled against JUCE 8.0.15" stamps rely on an out-of-repo harness; I did not recompile (see Behavioral Spot-Checks).
- Host behaviour entries are projected from memory and shipped code with no new host testing; the hub says so and marks untested hosts `not tested`.

### Gaps Summary

No gaps. The phase goal is achieved: three source-verified hubs with 27 stable anchors, a README hub table that matches the registry, and a corpus gate (CHECK 11 pairs, CHECK 13) that fails if an anchor goes missing, moves or duplicates. The delta commit d5c6fb13 is correct, regression-free, and closes the two warnings the previous verification raised. Remaining follow-up is Info-tier only: add an 8.0.16 String-input row (or an explicit "no user-supplied surface" note) to the surfaces table, and triage IN-01, IN-02 and IN-08, ahead of the Phase 29 link-out work.

---

_Verified: 2026-11-18_
_Verifier: Claude (gsd-verifier)_
