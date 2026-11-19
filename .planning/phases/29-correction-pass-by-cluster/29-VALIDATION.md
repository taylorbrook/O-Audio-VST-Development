---
phase: "29"
slug: "correction-pass-by-cluster"
status: validated
nyquist_compliant: false
wave_0_complete: true
created: "2026-11-18"
---

# Phase 29 — Validation Strategy

> Per-phase validation contract, reconstructed from the PLAN and SUMMARY files after execution (State B).

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | Shell gates and Python checks (stdlib + PyYAML; no pytest/jest) |
| **Config file** | none — `29-MANIFEST.md` assigns each doc to a plan; `.claude/scripts/research-lint-rules.yaml` is the lint rule and anchor registry |
| **Quick run command** | `bash .claude/scripts/tests/test-phase29-corrections.sh` |
| **Full suite command** | `python3 .planning/phases/29-correction-pass-by-cluster/29-gate.py --all-plans && bash .claude/scripts/check-research-corpus.sh && bash .claude/scripts/tests/test-phase29-corrections.sh` |
| **Estimated runtime** | quick ~1 s; all-plans gate ~60 s; corpus check ~15 s; corpus self-test ~260 s |

Supporting checks: `29-gate.py` (per-plan acceptance gate, G1–G10 fail, G11 report-only),
`.claude/scripts/check-research-corpus.sh` (and `--self-test`, 32 of 32),
`.claude/scripts/research-lint.py`, `.claude/hooks/validators/validate-research-frontmatter.py`,
`.claude/scripts/tests/test-phase29-corrections.sh` (added by this audit),
`.claude/scripts/tests/test-research-lint-fixture-commit.sh`.

---

## Sampling Rate

- **After every task commit:** `python3 .planning/phases/29-correction-pass-by-cluster/29-gate.py --plan <plan> --only <doc>`
- **After every plan:** `python3 .planning/phases/29-correction-pass-by-cluster/29-gate.py --plan <plan>` (must print `fails=0`)
- **After every plan wave:** `bash .claude/scripts/check-research-corpus.sh`
- **Before `/gsd-verify-work`:** `29-gate.py --all-plans`, `test-phase29-corrections.sh`, and `check-research-corpus.sh --self-test` green
- **Max feedback latency:** ~260 seconds (corpus self-test)

---

## Per-Task Verification Map

Each cluster plan has the same task shape (tracer doc, remaining docs, plan close), verified by the same gate, so the map is one row per plan.

| Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| 29-01 | 1 | FIX-01, FIX-02, STAT-01 | — | Hub docs carry no home path | gate + lint | `29-gate.py --plan orch`; `research-lint.py`; review ledgers `open: 0` | ✅ | ✅ green |
| 29-02 … 29-13 | 2 | FIX-01, FIX-02, STAT-01, STAT-03 | — | N/A | per-plan gate | `29-gate.py --plan 29-NN` (G1 frontmatter, G2 lint, G3–G5 status / banner / As Built / stamp, G6 callout form, G10 one class row per fact hit) | ✅ | ✅ green |
| 29-14 | 2 | FIX-06, FIX-02, STAT-03 | — | N/A | per-plan gate + content | `29-gate.py --plan 29-14`; `test-phase29-corrections.sh` (WebView `withBackend` / `withUserDataFolder`, `[UNVERIFIED]` marker) | ✅ | ✅ green |
| 29-15 | 2 | FIX-03, FIX-02, STAT-01..03 | — | Licence verdicts link the hub, not restated | per-plan gate + content | `29-gate.py --plan 29-15`; `test-phase29-corrections.sh` (`#lic-` links) | ✅ | ✅ green |
| 29-16 … 29-19 | 2 | FIX-05, FIX-03, FIX-01, FIX-02, STAT-01..03 | — | N/A | per-plan gate + content | `29-gate.py --plan 29-NN`; `test-phase29-corrections.sh` (Dorico 1.1.2 / 13 consumers / host link, Logic 7.1 links, DBAP, SAF and per-grain `#lic-` links) | ✅ | ✅ green |
| 29-20 … 29-22 | 2 | FIX-04, FIX-03, FIX-01, FIX-02, STAT-01, STAT-03 | — | N/A | per-plan gate + content | `29-gate.py --plan 29-NN`; `test-phase29-corrections.sh` (umappp 3.3.2, anira 2.1.0, ORT 1.19.2, `Contents/Frameworks`, FluCoMa `#lic-` link) | ✅ | ✅ green |
| 29-23 | 2 | STAT-02, STAT-01, STAT-03, FIX-02 | — | N/A | per-plan gate | `29-gate.py --plan 29-23` (G3 `snapshot`, G4 `stale_reason` + As Built) | ✅ | ✅ green |
| 29-24 | 3 | FIX-01..06, STAT-01..03 (SC1–SC5) | — | N/A | full regression + mutation | `29-gate.py --all-plans`; `check-research-corpus.sh` (104 indexed, baseline 0) and `--self-test`; `test-phase29-corrections.sh` (SC2 removed-`8.0.4` mapping, hits = classes 1:1, SC4 As Built loop, no `needs-fix`; 19 negative controls) | ✅ | ✅ green |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky · ◐ partial (committed guard green; the change proof is a recorded scratch or inline run only)*

### Gap-closure plans (29-25 … 29-28)

Added by the 2026-11-19 re-audit. These plans fixed review findings WR-04..WR-09, IN-09 and IN-10 in five docs. One row per task.
"Committed check" names only checks that are in the repo; "Change proof" is what showed the fix itself, and where it lives.
No committed check asserts any gap fix: `29-gate.py`, `test-phase29-corrections.sh`, `check-research-corpus.sh` and
`research-lint.py` hold no gap-specific token, so they stay green if a fix is reverted. They guard the doc around the fix
(frontmatter, stamps, callout windows, As Built position, SC3 links), not the fix.

| Plan / task | Wave | Requirement | Finding | Committed check (regression guard) | Change proof | Where the proof lives | Status |
|-------------|------|-------------|---------|------------------------------------|--------------|-----------------------|--------|
| 29-25 T1 | 4 | FIX-01 | WR-04 BBDDelay sized before prepare | `29-gate.py --plan 29-03` (G2 caveat window, G5 stamp) | `h25/check.sh bbd`: 4800 -> 4801, 48000 -> 48001, base clamps to 3; inline `awk` count of `setMaximumDelayInSamples` in the class == 1 | scratch harness (uncommitted), run recorded in 29-25-SUMMARY tables B / N; inline command in 29-25-PLAN | ◐ partial |
| 29-25 T2 | 4 | FIX-01 | WR-05 TapeDelay channel bound, LFOs once per frame | `29-gate.py --plan 29-03`; `research-lint.py` (0 error / warn on the doc) | `h25/check.sh tape`: LFO rate, L-R identical, channel guard; base 2x rate and exit 133; inline `awk` count of `advanceModulation` >= 2 | scratch harness, 29-25-SUMMARY; inline command in plan | ◐ partial |
| 29-25 T3 | 4 | FIX-01 | IN-09 LookAheadCompressor keeps one slot | `29-gate.py --plan 29-03` | `h25/check.sh look`: 0 ms -> 1, 5 ms -> 240; base exit 133; inline `awk` count of `jmax` == 1 | scratch harness, 29-25-SUMMARY; inline command in plan | ◐ partial |
| 29-26 T1 | 4 | FIX-01 | WR-06 vocoder reads only existing envelopes | `29-gate.py --plan 29-19` (G2, G4) | `h26/check.sh voc`: 4 PASS (more / zero / matched / fewer carriers), base exit 133 and NaN; inline `awk` count of `envelopes.size()` >= 1 | scratch harness, 29-26-SUMMARY; inline command in plan | ◐ partial |
| 29-26 T2 | 4 | STAT-01 | WR-09 voice-allocation As Built row | `29-gate.py --plan 29-19` (G4: As Built last heading, `Verified` line); `test-phase29-corrections.sh` (SC4 As Built present) | inline `grep` / `git ls-files` / `git grep`: row cites `VoiceAllocator.h`, no `WtSynthesiser` file under O-GranulatorInstrument, `struct VoiceAllocator` exists | inline commands in 29-26-PLAN, result in 29-26-SUMMARY | ◐ partial |
| 29-26 T3 | 4 | FIX-02, FIX-05 | WR-08 Sources block as repo-relative 8.0.15 paths | `29-gate.py --plan 29-16`; `test-phase29-corrections.sh` (SC3: both `host-logic-*` links kept) | inline `grep -c /Users/` == 0; inline Python: 7 `modules/juce_*` paths, 0 missing under `~/JUCE` 8.0.15, 7 source lines | inline commands in 29-26-PLAN (needs a local `~/JUCE` checkout), result in 29-26-SUMMARY | ◐ partial |
| 29-27 T1 | 4 | FIX-01 | WR-07 FFT sized `nextPowerOfTwo (2 * blockSize)` in §6.3 | `29-gate.py --plan 29-18` (G2, G5) | `h27/check.sh upols`: matches direct convolution <= 1e-4 at 256 / 300 / 480 / 512, base 7.12 and 8.02 at 300 / 480; inline `grep -c -F` of the two old forms == 0 | scratch harness, 29-27-SUMMARY; inline command in plan | ◐ partial |
| 29-27 T2 | 4 | FIX-01, FIX-05 | IN-10 bounded filter load; §4.6, §4.4, Appendix A text | `29-gate.py --plan 29-18`; `research-lint.py` (0 error / warn on the doc) | `h27/check.sh fft46 taps`: exact / cut / empty / 1029 taps ASan clean, base heap-buffer-overflow; inline `grep` of the three old FFT-size forms == 0 | scratch harness, 29-27-SUMMARY; inline command in plan | ◐ partial |
| 29-28 T1 | 5 | FIX-01..06, STAT-01..03 | phase-wide re-verification | `29-gate.py --all-plans` (`plans=23 fails=0`); `check-research-corpus.sh` (104 indexed, baseline 0, README unindexed); `test-phase29-corrections.sh` (PASS); `research-lint.py` (0 error) | `h28/gapdiff.py`: only the five gap docs changed, one doc per commit, frontmatter byte-identical, 8 fence sha256s; inline home-path count in `research/` == 25; index sha256 equal across two corpus runs | committed checks cover the regression half; gapdiff is a scratch script, result in 29-28-SUMMARY | ◐ partial |
| 29-28 T2 | 5 | FIX-01 (truth G) | 20 review dispositions recorded, `open: 0` | none | inline Python over `29-REVIEW-DISPOSITION.md` frontmatter: 20 findings, 8 fixed, 12 deferred, open 0 | inline command in 29-28-PLAN, result in 29-28-SUMMARY | ◐ partial |

Re-run by this audit on 2026-11-19 at `5f6a8082`:

- Committed checks, all green: `29-gate.py --all-plans` -> `SUMMARY all-plans plans=23 fails=0` (plans 29-03, 29-16, 29-18, 29-19 each `fails=0`);
  `test-phase29-corrections.sh` -> last line `PASS`, 0 FAIL; `check-research-corpus.sh` -> `PASS — 104 research docs, baseline 0, 104 indexed, 1 excluded`,
  `.claude/resource-index.json` sha256 identical before and after; `research-lint.py` exit 0.
- Inline static assertions from the four gap plans (every one that needs no scratch file), all at their expected value:
  29-25 `1`, `2`, `1`; 29-26 `1`, `0`, `1 0 1`, `0`, `paths 7 missing [] source lines 7`; 29-27 `0 0`, `0 0 0`; 29-28 `25`, `20 / 8 fixed / 12 deferred / open 0`.
- Not re-run: the scratch harnesses `h25`, `h26`, `h27` and `h28/gapdiff.py`. They sit in another session's scratchpad
  (still on disk on 2026-11-19, lost on reboot or cleanup) and are not repo files; their verdicts are the SUMMARY records only.

### Requirement coverage

| Requirement | Automated check |
|-------------|-----------------|
| FIX-01 | G2 (lint 0 errors), G6 (callout form and hub anchor), `test-phase29-corrections.sh` (no `needs-fix`) |
| FIX-02 | G10 (one class row per fact hit), `test-phase29-corrections.sh` (SC2 mapping, 1:1 keys) |
| FIX-03 | `test-phase29-corrections.sh` (six licensing docs link `#lic-`); lint citation rules |
| FIX-04 | `test-phase29-corrections.sh` (umappp, anira, ORT, `Contents/Frameworks`); lint `dep-version-mismatch` |
| FIX-05 | `test-phase29-corrections.sh` (Dorico, Logic, DBAP); G3/G4 (`superseded` + `superseded_by`) |
| FIX-06 | `test-phase29-corrections.sh` (WebView options, `[UNVERIFIED]`) |
| STAT-01 | G3, G4; lint `banner-mismatch`; `test-phase29-corrections.sh` (As Built on every non-current doc) |
| STAT-02 | G3, G4 on the plan 29-23 docs |
| STAT-03 | G1; `check-research-corpus.sh` (validator on every doc, index 104 of 104, baseline 0) |

Gap-closure plans, by requirement (re-audit 2026-11-19):

| Requirement | Gap-plan behaviour | Committed automated check | Coverage |
|-------------|--------------------|---------------------------|----------|
| FIX-01 | WR-04, WR-05, WR-06, WR-07, IN-09, IN-10 fixed and behaviour-proven | none for the fixes; G2 / G5 / G6 guard the surrounding doc | recorded scratch run only |
| FIX-01 (truth G) | every reproduced finding has a disposition, `open: 0` | none | recorded inline run only |
| FIX-02 | WR-08: 0 home paths in the multichannel doc, every cited JUCE path exists at 8.0.15 | none (no lint rule or test counts home paths or resolves `modules/juce_*` paths); G10 and SC2 still guard the fact rows | recorded inline run only |
| FIX-05 | multichannel doc keeps both `host-logic-*` links; ambisonics FFT-size text corrected | `test-phase29-corrections.sh` SC3 (links) | links: committed check; FFT-size text: recorded inline run only |
| STAT-01 | WR-09 As Built row matches the repo; As Built stays last, `Verified` line unchanged | G4 (position and `Verified` line) | position: committed check; row content: recorded inline run only |
| STAT-03 | index matches the tree after the gap edits, no README indexed, baseline 0 | `check-research-corpus.sh` (CHECK 1, 3, 11) | committed check; run-twice identity re-shown by this audit, not a committed assertion |
| FIX-03, FIX-04, FIX-06, STAT-02 | no gap-plan edit; 29-28 re-ran the phase checks | as in the table above | committed check |

---

## Wave 0 Requirements

Existing infrastructure covers all phase requirements. The two gaps found by this audit — the SC2 removed-line
mapping and the SC3 domain content assertions were proven only by session-scratch scripts — are closed by
`test-phase29-corrections.sh`.

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| Corrected snippets compile (and, where recorded, run clean under ASan) against JUCE 8.0.15 | FIX-01 | The compile harnesses lived in a session scratchpad and need a local `~/JUCE` checkout; they are not repo tests | Rebuild the snippet under a `> **Corrected` callout in one translation unit against `~/JUCE` 8.0.15; each cluster SUMMARY table B/G records the original-versus-fixed result to expect |
| As Built tables match the shipped plugin source | STAT-01 | The gate proves the section exists and the doc is not `needs-fix`, not that each row is true | Spot-read an As Built row against the plugin path and version it cites |
| The classification of each fact hit (historical / current claim / instruction) is the right one | FIX-02 | The gate proves every hit has exactly one class; the judgement is a reading task | Sample rows of `29-FACT-CLASS.tsv` against the doc line at `8f348be1` |
| Gap fixes behave as stated: BBDDelay delay time (WR-04), TapeDelay LFO rate / L-R identity / channel guard (WR-05), LookAheadCompressor 0 ms slot (IN-09), vocoder carrier / envelope bound (WR-06), UPOLS FFT sizing at non-power-of-two blocks (WR-07), bounded filter load under ASan (IN-10) | FIX-01 | The harnesses (`h25`, `h26`, `h27`) are uncommitted scratch code that extracts the doc fence, stubs helpers and links JUCE 8.0.15 from a local `~/JUCE`; the plans forbade committing them | Extract the fence byte-identical from git, build one translation unit against `~/JUCE` 8.0.15 with libc++ hardened mode, run the cases in the plan's must-have truths; expected numbers and the pre-gap negative controls are in tables B and N of 29-25, 29-26 and 29-27 SUMMARY, with the fence sha256 each run used |
| Gap fix text is present in the five docs | FIX-01, FIX-05 | The presence checks are one-line `awk` / `grep` commands in the gap plans' verify blocks, not a committed test | Run the `<automated>` lines of 29-25, 29-26 and 29-27 PLAN that name only repo files; expected values are in the bracket after each (all matched on 2026-11-19 at `5f6a8082`) |
| The multichannel Sources block cites only JUCE paths that exist at the pin, and no home path | FIX-02 | Needs a local `~/JUCE` checkout at 8.0.15; no committed check resolves the paths or counts home paths | Run the two 29-26-PLAN task 3 commands; expect `0` and `paths 7 missing [] source lines 7` |
| The voice-allocation As Built row matches the repo | STAT-01 | Row truth is checked against plugin source by inline `git` commands | Run the 29-26-PLAN task 2 commands; expect `0` and `1 0 1` |
| Only the five gap docs changed, one doc per commit, with frontmatter byte-identical to the pre-gap commit `a736cdf7` | FIX-01..06, STAT-01..03 | `h28/gapdiff.py` is a scratch script | `git diff --stat a736cdf7 HEAD -- research` and compare each doc's frontmatter block; 29-28-SUMMARY records the 12 PASS lines |
| All 20 review findings have a disposition (8 fixed, 12 deferred to Phase 33, open 0) | FIX-01 (truth G) | Inline Python in 29-28-PLAN, not a committed test | Run the 29-28-PLAN task 2 command; expect `20`, the eight fixed ids, `12`, `0` |

---

## Validation Sign-Off

- [x] All tasks have `<automated>` verify or Wave 0 dependencies
- [x] Sampling continuity: no 3 consecutive tasks without automated verify
- [x] Wave 0 covers all MISSING references
- [x] No watch-mode flags
- [x] Feedback latency < 300s
- [ ] `nyquist_compliant: true` set in frontmatter (set to `false` by the 2026-11-19 re-audit, see below)

**Approval:** approved 2026-11-18 for plans 29-01 … 29-24.

**Re-audit 2026-11-19 (gap plans 29-25 … 29-28): partial.** Every gap task has an `<automated>` verify line, and the
committed regression guards are green, but each task's change proof points at an uncommitted scratch harness or is an
inline one-liner. Ten task-level gaps found, none resolved by new tests (this audit was run with no new test files
allowed), all ten recorded under Manual-Only. To return to `nyquist_compliant: true`, add the static assertions to
`test-phase29-corrections.sh`: the fix-text presence checks from the 29-25, 29-26 and 29-27 verify blocks (with a negative control each), the home-path count
for the multichannel doc, the As Built `VoiceAllocator.h` row, and the disposition ledger count. The JUCE-linked
behaviour harnesses would stay manual-only, as the snippet compile proofs of plans 29-02 … 29-23 already are.

## Validation Audit

| Audit Date | Gaps found | Resolved | Escalated |
|------------|------------|----------|-----------|
| 2026-11-18 | 2 | 2 | 0 |

## Validation Audit 2026-11-19

| Metric | Count |
|---|---|
| Gaps found | 10 |
| Resolved | 0 |
| Escalated | 10 |
