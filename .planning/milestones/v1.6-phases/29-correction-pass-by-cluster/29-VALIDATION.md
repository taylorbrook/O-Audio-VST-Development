---
phase: "29"
slug: "correction-pass-by-cluster"
status: validated
nyquist_compliant: true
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

*Status: ✅◐ static half green (fix text committed with a negative control, behaviour proof a recorded scratch run) · ⬜ pending · ✅ green · ❌ red · ⚠️ flaky · ◐ partial (committed guard green; the change proof is a recorded scratch or inline run only)*

### Gap-closure plans (29-25 … 29-30)

Added by the 2026-11-19 re-audit, extended by the second re-audit (same day, `37629628`) for plans 29-29 and 29-30. These plans fixed review
findings WR-04..WR-09, IN-09, IN-10 and GWR-01, GWR-02, GWR-04, GWR-05, GWR-06. One row per task.
"Committed check" names checks that are in the repo; "Change proof" is what showed the fix behaves, and where it lives.
Since 29-30, `test-phase29-corrections.sh` asserts the text of every gap fix and runs each assertion on the pre-fix blob (`git show <fix>^:<doc>`)
as a negative control, so a reverted fix turns the script red. Status `✅◐ static half green` means: the fix text is guarded by a committed check
with a negative control; the behaviour proof remains a recorded scratch run (uncommitted harness, by design).

| Plan / task | Wave | Requirement | Finding | Committed check (regression guard) | Change proof | Where the proof lives | Status |
|-------------|------|-------------|---------|------------------------------------|--------------|-----------------------|--------|
| 29-25 T1 | 4 | FIX-01 | WR-04 BBDDelay sized before prepare | `test-phase29-corrections.sh` case `WR-04 BBDDelay sizes its delay line once (setMaximumDelayInSamples)` + its `NEGCTL gap:` pre-fix-blob control; `29-gate.py --plan 29-03` | `h25/check.sh bbd`: 4800 -> 4801, 48000 -> 48001, base clamps to 3 | scratch harness (uncommitted), 29-25-SUMMARY tables B / N | ✅◐ static half green |
| 29-25 T2 | 4 | FIX-01 | WR-05 TapeDelay channel bound, LFOs once per frame | `test-phase29-corrections.sh` case `WR-05 TapeDelay advances its LFOs once per frame and has process()` + its `NEGCTL gap:` pre-fix-blob control; `29-gate.py --plan 29-03` | `h25/check.sh tape`: LFO rate, L-R identical, channel guard; base 2x rate, exit 133 | scratch harness, 29-25-SUMMARY | ✅◐ static half green |
| 29-25 T3 | 4 | FIX-01 | IN-09 LookAheadCompressor keeps one slot | `test-phase29-corrections.sh` case `IN-09 LookAheadCompressor keeps at least one look-ahead slot` + its `NEGCTL gap:` pre-fix-blob control; `29-gate.py --plan 29-03` | `h25/check.sh look`: 0 ms -> 1, 5 ms -> 240; base exit 133 | scratch harness, 29-25-SUMMARY | ✅◐ static half green |
| 29-26 T1 | 4 | FIX-01 | WR-06 vocoder reads only existing envelopes | `test-phase29-corrections.sh` case `WR-06 MicrotonalVocoder loop bounded by min(carriers, envelopes)` + its `NEGCTL gap:` pre-fix-blob control; `29-gate.py --plan 29-19` | `h26/check.sh voc`: 4 PASS, base exit 133 and NaN | scratch harness, 29-26-SUMMARY | ✅◐ static half green |
| 29-26 T2 | 4 | STAT-01 | WR-09 voice-allocation As Built row | `test-phase29-corrections.sh` case `WR-09 voice-allocation As Built row cites VoiceAllocator.h, not WtSynthesiser.h in both` + its `NEGCTL gap:` pre-fix-blob control; `29-gate.py --plan 29-19` (G4 position); SC4 As Built loop | inline `git ls-files` / `git grep`: no `WtSynthesiser` file under O-GranulatorInstrument, `struct VoiceAllocator` exists (row truth vs plugin source) | inline commands in 29-26-PLAN, 29-26-SUMMARY | ✅◐ static half green |
| 29-26 T3 | 4 | FIX-02, FIX-05 | WR-08 Sources block as repo-relative 8.0.15 paths | `test-phase29-corrections.sh` case `WR-08 multichannel doc: no home paths, 7 JUCE Source lines` + its `NEGCTL gap:` pre-fix-blob control (0 home paths, 7 Source lines; the `~/JUCE` path-existence check runs only when `~/JUCE/modules` exists, else `INFO ... skipped`); SC3 `host-logic-*` links; `29-gate.py --plan 29-16` | inline Python: 7 `modules/juce_*` paths, 0 missing under `~/JUCE` 8.0.15 | inline command in 29-26-PLAN (needs `~/JUCE`), 29-26-SUMMARY | ✅◐ static half green |
| 29-27 T1 | 4 | FIX-01 | WR-07 FFT sized `nextPowerOfTwo (2 * blockSize)` in §6.3 | `test-phase29-corrections.sh` case `WR-07 binaural UPOLS FFT is nextPowerOfTwo (2 * blockSize), no fixed 2 x blockSize` + its `NEGCTL gap:` pre-fix-blob control; `29-gate.py --plan 29-18` | `h27/check.sh upols`: matches direct convolution <= 1e-4 at 256 / 300 / 480 / 512, base 7.12 and 8.02 | scratch harness, 29-27-SUMMARY | ✅◐ static half green |
| 29-27 T2 | 4 | FIX-01, FIX-05 | IN-10 bounded filter load; §4.6, §4.4, Appendix A | `test-phase29-corrections.sh` case `IN-10 binaural filter load clamped to blockSize + 1 taps per ear` + its `NEGCTL gap:` pre-fix-blob control; `29-gate.py --plan 29-18`; `research-lint.py` | `h27/check.sh fft46 taps`: 4 cases ASan clean, base heap-buffer-overflow | scratch harness, 29-27-SUMMARY | ✅◐ static half green |
| 29-28 T1 | 5 | FIX-01..06, STAT-01..03 | phase-wide re-verification | `29-gate.py --all-plans` (`plans=23 fails=0`); `check-research-corpus.sh`; `test-phase29-corrections.sh` (full script); `research-lint.py` | `h28/gapdiff.py`: only the five gap docs changed, one per commit, frontmatter byte-identical; corpus-wide home-path count 25 | gapdiff is a scratch script, 29-28-SUMMARY. The corpus-wide count of 25 and the one-doc-per-commit diff are NOT committed assertions (only the multichannel doc's 0 is) | ✅◐ static half green |
| 29-28 T2 | 5 | FIX-01 (truth G) | 20 review dispositions recorded, `open: 0` | `test-phase29-corrections.sh` case `ledger: 31 findings dispositioned, open 0` (supersedes the 20-count) + 3 `NEGCTL ledger:` controls | inline Python over the ledger (20 / 8 / 12 / 0 at the time) | 29-28-SUMMARY; now a standing assertion | ✅ green |
| 29-29 T1 | 6 | FIX-01, FIX-02, FIX-05 | GWR-06 headless module move credited to 8.0.15 | `test-phase29-corrections.sh` case `GWR-06 no research doc credits JUCE 8.0.15 with the headless module move` + its `NEGCTL gap:` pre-fix-blob control and case `GWR-06 both spatial docs attribute the headless module to JUCE 8.0.11`; `NEGCTL gwr-06` on both pre-fix blobs | Sources lines verified against `~/JUCE` 8.0.15 / 8.0.11 | 29-29-SUMMARY (GWR-06 evidence, versions) | ✅ green |
| 29-29 T2 | 6 | FIX-01 | GWR-01 TapeDelay prepared-channel bound; GWR-04 look-ahead rings assigned on prepare | cases `GWR-01 TapeDelay bounded by the prepared channel count` and `GWR-04 both look-ahead rings assigned, never resized, in prepare`, each with a `NEGCTL gap:` control | `h29` table B / N (compiled and run against 8.0.15) | scratch harness h29, 29-29-SUMMARY | ✅◐ static half green |
| 29-29 T3 | 6 | FIX-01 | GWR-02 block size >= 1; GWR-05 overlap-save history assigned on prepare; regression re-run | cases `GWR-02 binaural block size clamped to at least 1` and `GWR-05 binaural overlap-save history assigned on prepareToPlay`, each with a `NEGCTL gap:` control; `29-gate.py --all-plans` | `h29` tables B / N, h25 / h27 re-run (table R) | scratch harness h29, 29-29-SUMMARY | ✅◐ static half green |
| 29-30 T1 | 7 | FIX-01 (truth G) | 11 gap-review dispositions recorded, ledger 31 findings, open 0 | `test-phase29-corrections.sh` case `ledger: 31 findings dispositioned, open 0` + 3 `NEGCTL ledger:` controls (open flip, missing entry, stripped `Phase 33`) | none needed (static) | committed | ✅ green |
| 29-30 T2 | 7 | FIX-01, FIX-02, FIX-05, STAT-01 | committed fix-text assertions for all gap fixes | the 12 `gap` cases (WR-04, WR-05, IN-09, WR-06, WR-09, WR-08, WR-07, IN-10, GWR-01, GWR-04, GWR-02, GWR-05) each with a pre-fix-blob negative control; `INFO gap fix-text assertions: 12` | RED evidence per predicate in 29-30-SUMMARY | committed | ✅ green |
| 29-30 T3 | 7 | FIX-01..06, STAT-01..03 | phase-wide re-verification | `29-gate.py --all-plans`; `check-research-corpus.sh`; `test-phase29-corrections.sh`; `research-lint.py` | recorded in 29-30-SUMMARY (Evidence) | re-run by the second re-audit, below | ✅ green |

First re-audit, re-run on 2026-11-19 at `5f6a8082` (before 29-29 / 29-30):

- Committed checks, all green: `29-gate.py --all-plans` -> `SUMMARY all-plans plans=23 fails=0` (plans 29-03, 29-16, 29-18, 29-19 each `fails=0`);
  `test-phase29-corrections.sh` -> last line `PASS`, 0 FAIL; `check-research-corpus.sh` -> `PASS — 104 research docs, baseline 0, 104 indexed, 1 excluded`,
  `.claude/resource-index.json` sha256 identical before and after; `research-lint.py` exit 0.
- Inline static assertions from the four gap plans (every one that needs no scratch file), all at their expected value:
  29-25 `1`, `2`, `1`; 29-26 `1`, `0`, `1 0 1`, `0`, `paths 7 missing [] source lines 7`; 29-27 `0 0`, `0 0 0`; 29-28 `25`, `20 / 8 fixed / 12 deferred / open 0`.
- Not re-run: the scratch harnesses `h25`, `h26`, `h27` and `h28/gapdiff.py`. They sit in another session's scratchpad
  (still on disk on 2026-11-19, lost on reboot or cleanup) and are not repo files; their verdicts are the SUMMARY records only.

### Gap-closure plans (29-31, 29-32)

Added by the third re-audit (2026-11-19, HEAD `3fd0cd8f`). These plans fixed round-2 review findings G2CR-01 and G2WR-03 and
recorded the 10 `29-GAPS2-REVIEW` dispositions. Same columns and status legend as the table above. One row per task.

| Plan / task | Wave | Requirement | Finding | Committed check (regression guard) | Change proof | Where the proof lives | Status |
|-------------|------|-------------|---------|------------------------------------|--------------|-----------------------|--------|
| 29-31 T1 | 8 | FIX-01 | G2CR-01 RMSDetector / GainSmoother reset on every prepare, RMS sum a clamped double | `test-phase29-corrections.sh` case `G2CR-01 RMSDetector and GainSmoother reset on every prepare; RMS sum a double clamped at 0` + its `NEGCTL gap:` pre-fix-blob control (`6a1487bd^`) + 4 `NEGCTL g2cr-01: partial revert` controls; `29-gate.py --plan 29-03` | `h31/check.sh g2cr`: re-prepare NaN 0 of 20000, compressor equal to fresh (diff 0, GR -5.97 dB), drift 0 of 200, smoother first output 1; base NaN 20000 of 20000, 109 of 200, 0.253 | scratch harness h31 (uncommitted), 29-31-SUMMARY tables B / N / P | ✅◐ static half green |
| 29-31 T2 | 8 | FIX-01, FIX-05 | G2WR-03 decoder stays unprepared on a non-positive block size | case `G2WR-03 binaural decoder stays unprepared on a non-positive block size` + its `NEGCTL gap:` pre-fix-blob control (`2cfe1947^`) + 3 `NEGCTL g2wr-03: partial revert` controls; cases `GWR-02`, `GWR-05`, `IN-10`, `WR-07` still PASS; `29-gate.py --plan 29-18` | `h31/check.sh g2wr03`: block 0 for 0 and -1, latency 0, silent 256-sample block, never-prepared exit 0; base 1-sample decoder, exit 139 | scratch harness h31, 29-31-SUMMARY tables B / N | ✅◐ static half green |
| 29-31 T3 | 8 | FIX-01, FIX-05 | regression re-run of the 29-29 harness | `test-phase29-corrections.sh` (all 14 `gap` cases); `29-gate.py --plan 29-03`, `--plan 29-18`; `research-lint.py` | `r29` re-run on `9576667d` (table R; `bin-zero` FAIL is the designed supersession by G2WR-03); fence sha256 equal to base for §6.2, §4.6, §6.5 | scratch harness, 29-31-SUMMARY tables R / B. The fence byte-identity is NOT a committed assertion | ✅◐ static half green |
| 29-32 T1 | 9 | FIX-01 (truth G) | 10 round-2 dispositions recorded, ledger 41 findings, open 0 | case `ledger: 41 findings dispositioned, open 0` (supersedes the 31-count; ids from `LEDGER_IDS`, id class `[A-Z][A-Z0-9]*-\d+`) + 6 `NEGCTL ledger:` controls (3 existing; G2 row open in the table only, G2CR-01 entry and row removed, G2CR-01 without a resolvable sha) | none needed (static) | committed | ✅ green |
| 29-32 T2 | 9 | FIX-01..06, STAT-01..03 | phase-wide re-verification | `29-gate.py --all-plans`; `check-research-corpus.sh`; `test-phase29-corrections.sh`; `research-lint.py` | `gapdiff3` (only the two 29-31 docs changed, one per commit, frontmatter byte-identical) and inline `git diff` one-liners | 29-32-SUMMARY evidence table; re-run by the third re-audit, below. The exact count 39, the diff-shape edges and the index run-twice identity are NOT committed assertions | ✅◐ static half green |

Third re-audit, re-run on 2026-11-19 at `3fd0cd8f`:

- Committed checks, all green: `test-phase29-corrections.sh` -> exit 0, 90 `PASS ` lines plus final `PASS`, 0 FAIL (14 gap cases each
  with a pre-fix-blob control, 7 partial-revert controls, `INFO ledger rows 41`, ledger case + 6 controls);
  `29-gate.py --all-plans` -> `SUMMARY all-plans plans=23 fails=0`; `check-research-corpus.sh` twice -> both exit 0,
  `PASS — 104 research docs, baseline 0, 104 indexed, 1 excluded`, `.claude/resource-index.json` sha256 identical before, between and after,
  no diff against HEAD; `research-lint.py` exit 0.
- Inline static checks re-run by this audit (not committed assertions), all at the recorded value: `git diff 8f348be1 -- research | grep -c '^-.*8\.0\.4'` -> `39`;
  `git diff --stat 49d75a26 HEAD -- research` -> the two 29-31 docs only (27 insertions, 5 deletions); frontmatter blocks of both docs
  hash-equal at `49d75a26` and HEAD; added or removed lines starting `> **Status:` or `## As Built` -> `0`; removed lines with an x.y.z
  string -> `0`; x.y.z strings on added lines -> `8.0.15` only (5); added `/Users/` -> `0` (corpus-wide count still 25); the four 29-31
  commits touch one path each, in the order doc, test, doc, test, both doc subjects `docs(29-31)`; five added `Corrected 2026-11-19` paragraphs (dynamics 3, binaural 2).
- Not re-run: `h31` and the `r29` copy (not found under this project's session scratchpads; never repo files), and the
  "only the renamed ledger PASS line disappeared" comparison of script output across `9576667d` and HEAD (the script resolves the repo
  root from its own path, so the old revision cannot be run from a scratch copy). Their verdicts are the SUMMARY records only.

Must-have truths of 29-31 (16) and 29-32 (17), by how they are sampled:

| Plan | Truth | Sampled by | Class |
|------|-------|------------|-------|
| 29-31 | 1 G2CR-01 fix text | `G2CR-01 ...` case, blob control, 4 partial-revert controls | automatic |
| 29-31 | 2 RMSDetector re-prepare on the real fences (0 NaN, last 0.25) | h31 | manual-only |
| 29-31 | 3 CustomCompressor re-prepare equals fresh | h31 | manual-only |
| 29-31 | 4 fresh-detector drift, 0 of 200 NaN | h31 | manual-only |
| 29-31 | 5 GainSmoother first output exactly 1 | h31 | manual-only |
| 29-31 | 6 G2WR-03 fix text and order (guard before `fftSize`, early return before the jassert and first FFT call) | `G2WR-03 ...` case, blob control, 3 partial-revert controls; `GWR-02` case keeps the clamp line (its position "directly after" the guard is not asserted) | automatic |
| 29-31 | 7 G2WR-03 behaviour (block 0, latency 0, silent block) | h31 | manual-only |
| 29-31 | 8 five dated Corrected notes, every number from an h31 run | none (G2 / G6 guard only the lint and callout form) | manual-only |
| 29-31 | 9 script gains two GAP cases and 7 partial-revert controls, ends PASS | the script run itself | automatic |
| 29-31 | 10 FIX-01 adjacency (single prepare unchanged, block size 1, 1-sample window) | h31 | manual-only |
| 29-31 | 11 FIX-01 empty (sub-sample window, never-prepared decoder) | h31 | manual-only |
| 29-31 | 12 FIX-01 ordering (prepare, run, prepare equals fresh) | h31 | manual-only |
| 29-31 | 13 FIX-05 adjacency (three fences byte-identical; four older cases PASS) | cases `GWR-02`, `GWR-05`, `IN-10`, `WR-07`; fence sha256 only in h31 | partial |
| 29-31 | 14 FIX-05 empty (frontmatter and banner byte-identical, index unchanged) | G1 / G3 / G5, `check-research-corpus.sh`; byte-identity to base is inline | partial |
| 29-31 | 15 FIX-05 ordering (four commits, one path each) | inline `git show --name-only` | manual-only |
| 29-31 | 16 plan gates `fails=0`, lint 0 error / 0 warn per doc | `29-gate.py --plan 29-03`, `--plan 29-18` (G2); the caveat-downgraded counts 5 / 4 are report-only | automatic |
| 29-32 | 1 ledger 41 findings, open 0, fixed rows cite shas, deferred rows start `Phase 33:` | ledger case + 6 controls | automatic |
| 29-32 | 2 digit-bearing id regex, counts derived from `LEDGER_IDS` | ledger case (`INFO ledger rows 41`) | automatic |
| 29-32 | 3 ledger case renamed, 3 old + 3 new controls pass | the script run itself | automatic |
| 29-32 | 4 only the renamed ledger PASS line disappeared | recorded comparison, 29-32-SUMMARY | manual-only |
| 29-32 | 5 phase gates (`plans=23 fails=0`, corpus check twice, lint error 0, 39) | `29-gate.py --all-plans`, `check-research-corpus.sh`, `research-lint.py`; run-twice identity and the 39 are inline | partial |
| 29-32 | 6 only the two 29-31 docs changed, one per commit, frontmatter identical, no new home path | `gapdiff3` (scratch) / inline `git diff` | manual-only |
| 29-32 | 7 FIX-02 boundary: removed `8.0.4` lines exactly 39 | printed as `INFO SC2 ... 39 mapped`, asserted only as non-zero and fully mapped | manual-only |
| 29-32 | 8 FIX-02 adjacency: no FACT-HITS row moved | G10; SC2 case (the class split 38 / 1 is report-only) | automatic |
| 29-32 | 9 FIX-02 empty: 0 lines credit 8.0.15 with the headless move | both `GWR-06` cases | automatic |
| 29-32 | 10 FIX-02 ordering: class table 1:1 with FACT-HITS (231) | case `FIX-02 merged class table has exactly one row per FACT-HITS row` | automatic |
| 29-32 | 11 FIX-02 precision: no removed x.y.z, only 8.0.15 added | inline `git diff` | manual-only |
| 29-32 | 12 STAT-01 adjacency: As Built last on every non-current doc | G4 | automatic |
| 29-32 | 13 STAT-01 empty: both docs `current`, no banner, no As Built | G3 / G4, lint `banner-mismatch` 0 | automatic |
| 29-32 | 14 STAT-01 ordering: no diff line starts `> **Status:` or `## As Built` | inline `git diff` | manual-only |
| 29-32 | 15 STAT-03 adjacency: no README indexed, count equals docs on disk | `check-research-corpus.sh` CHECK 11, CHECK 3 | automatic |
| 29-32 | 16 STAT-03 empty: baseline 0, index no diff against HEAD | CHECK 1 (baseline); the index diff is inline | partial |
| 29-32 | 17 STAT-03 ordering: second corpus check leaves the index byte-identical | inline `shasum` around two runs | manual-only |

Totals: 33 truths; 13 automatic, 4 partial (committed check on one half, inline or scratch on the other), 16 manual-only
(9 need h31: 29-31 truths 2-5, 7, 8, 10-12; 7 are static one-liners no committed check asserts: 29-31 truth 15, 29-32 truths 4, 6, 7, 11, 14, 17).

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

Gap-closure plans, by requirement (second re-audit 2026-11-19, `37629628`):

| Requirement | Gap-plan behaviour | Committed automated check | Coverage |
|-------------|--------------------|---------------------------|----------|
| FIX-01 | WR-04..WR-07, IN-09, IN-10, GWR-01, GWR-02, GWR-04, GWR-05 fixed and behaviour-proven | `test-phase29-corrections.sh`: 12 `gap` cases, each with a pre-fix-blob negative control | fix text: committed; behaviour: recorded scratch run (h25, h26, h27, h29) |
| FIX-01 (truth G) | every reproduced finding has a disposition, `open: 0` | `ledger: 31 findings dispositioned, open 0` + 3 negative controls | committed check |
| FIX-02 | WR-08: 0 home paths, 7 JUCE Source lines; GWR-06 version attribution | `WR-08 ...` and `GWR-06 ...` cases with negative controls; G10 / SC2 guard the fact rows | committed (path existence under `~/JUCE` only when present) |
| FIX-05 | links kept; FFT-size text (WR-07, IN-10); GWR-06 | SC3 links; `WR-07`, `IN-10`, `GWR-06` cases | committed check |
| STAT-01 | WR-09 As Built row matches the repo | `WR-09 ...` case + G4 position | committed (row truth vs plugin source stays an inline `git` check) |
| STAT-03 | index matches the tree after the gap edits, baseline 0 | `check-research-corpus.sh` | committed check |
| FIX-03, FIX-04, FIX-06, STAT-02 | no gap-plan edit; re-run by 29-28 / 29-30 | as in the table above | committed check |

Gap-closure plans 29-31 and 29-32, by requirement (third re-audit 2026-11-19, `3fd0cd8f`):

| Requirement | Gap-plan behaviour | Committed automated check | Coverage |
|-------------|--------------------|---------------------------|----------|
| FIX-01 | G2CR-01, G2WR-03 fixed and behaviour-proven | `test-phase29-corrections.sh`: `G2CR-01 ...` and `G2WR-03 ...` cases, each with a pre-fix-blob control, plus 7 partial-revert controls | fix text: committed; behaviour and edge cases: recorded scratch run (h31) |
| FIX-01 (truth G) | all 41 findings dispositioned, `open: 0` | `ledger: 41 findings dispositioned, open 0` + 6 negative controls | committed check |
| FIX-02 | removed `8.0.4` lines stay mapped (39), class table 1:1, no 8.0.15 headless attribution, no version string moved | SC2 case, 1:1 case, G10, both `GWR-06` cases | committed, except the exact count 39 (INFO line only) and the x.y.z diff check (inline) |
| FIX-05 | binaural §6.3 / §6.4 guard; untouched fences and frontmatter | `G2WR-03 ...`, `GWR-02`, `GWR-05`, `IN-10`, `WR-07` cases; G1 / G3 / G5 | committed for the fix text and the older predicates; fence and frontmatter byte-identity and commit order: recorded |
| STAT-01 | no banner or As Built drift in the two edited docs | G3, G4, lint `banner-mismatch` | committed; the diff-line check is inline |
| STAT-03 | index matches the tree, no README indexed, baseline 0 | `check-research-corpus.sh` (CHECK 1, 3, 11) | committed; run-twice identity re-shown by this audit, not a committed assertion |
| FIX-03, FIX-04, FIX-06, STAT-02 | no 29-31 / 29-32 edit; re-run by 29-32 T2 | as in the first table | committed check |

-------------|--------------------|---------------------------|----------|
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
| Gap fixes behave as stated: BBDDelay delay time (WR-04), TapeDelay LFO rate / L-R identity / channel guard (WR-05, GWR-01), LookAheadCompressor 0 ms slot and ring reallocation on prepare (IN-09, GWR-04), vocoder carrier / envelope bound (WR-06), UPOLS FFT sizing at non-power-of-two blocks (WR-07), bounded filter load under ASan (IN-10), block size >= 1 and history reset on prepare (GWR-02, GWR-05) | FIX-01 | The harnesses (`h25`, `h26`, `h27`, `h29`) are uncommitted scratch code that extracts the doc fence, stubs helpers and links JUCE 8.0.15 from a local `~/JUCE`; the plans forbade committing them. The fix text is committed-checked; only behaviour is manual | Extract the fence byte-identical from git, build one translation unit against `~/JUCE` 8.0.15 with libc++ hardened mode, run the plan's must-have cases; expected numbers and pre-gap negative controls are in tables B / N / R of 29-25, 29-26, 29-27 and 29-29 SUMMARY |
| The voice-allocation As Built row is true against plugin source (the row text itself is committed-checked by `WR-09`) | STAT-01 | Truth against the plugin needs `git ls-files` / `git grep` on source | Run the 29-26-PLAN task 2 commands; expect `0` and `1 0 1` |
| Only the five gap docs changed, one doc per commit, frontmatter byte-identical to `a736cdf7`; corpus-wide home-path count 25 | FIX-01..06, STAT-01..03 | `h28/gapdiff.py` is a scratch script; no committed assertion counts home paths corpus-wide | `git diff --stat a736cdf7 HEAD -- research`; `grep -r -c /Users/ research` sums to 25 (re-run 2026-11-19, `37629628`) |
| Round-2 gap fixes behave as stated: RMSDetector and CustomCompressor after a second prepare (0 NaN, equal to a fresh instance), fresh-detector drift into silence (0 of 200 NaN), GainSmoother first output 1 after a second prepare (G2CR-01); decoder left unprepared and silent at block size 0 / -1 / never prepared (G2WR-03); the adjacency, empty and ordering edges of 29-31 | FIX-01 | `h31` is uncommitted scratch code that extracts the doc fences byte-identical and links JUCE 8.0.15 from a local `~/JUCE` with hardened libc++; the plan forbade committing it. The fix text is committed-checked, with blob and partial-revert controls; only behaviour is manual | Rebuild as for h25 .. h29; expected numbers and pre-fix negative controls are in tables B / N / R of 29-31-SUMMARY |
| Every number in the five `Corrected 2026-11-19` notes added by 29-31 (dynamics 3, binaural 2) is an h31 result on the committed text | FIX-01 | No committed check reads the notes' numbers; they come from the scratch run | Compare each note against table B / N of 29-31-SUMMARY |
| The untouched binaural fences (§6.2, §4.6, §6.5) and both docs' frontmatter are byte-identical to `49d75a26`; the four 29-31 commits touch one path each in task order | FIX-05 | Fence sha256 came from h31; no committed assertion compares a fence or a frontmatter block to a base revision | `git diff --stat 49d75a26 HEAD -- research` (two docs); `git show --name-only` on `6a1487bd`, `5e5c2018`, `2cfe1947`, `9576667d` (re-run 2026-11-19, `3fd0cd8f`) |
| Removed `8.0.4` line count is exactly 39; no removed line in the 29-31 diff carries an x.y.z string and only `8.0.15` is added; no diff line starts `> **Status:` or `## As Built` | FIX-02, STAT-01 | The script prints the 39 as INFO and asserts only non-zero and fully mapped; the diff-shape checks are inline one-liners | `git diff 8f348be1 -- research \| grep -c '^-.*8\.0\.4'` -> 39; `git diff 49d75a26 HEAD -- research` filtered as in 29-32-PLAN (re-run 2026-11-19, `3fd0cd8f`: 39, 0, `8.0.15` only, 0) |
| A second corpus check leaves `.claude/resource-index.json` byte-identical, and it shows no diff against HEAD | STAT-03 | The corpus check asserts counts and baseline, not run-twice identity | `shasum -a 256 .claude/resource-index.json` before, between and after two runs (re-run 2026-11-19: one value) |
| The only PASS line that disappeared across 29-32 is the renamed `ledger: 31 ...` line | FIX-01 (truth G) | A comparison of script output across two revisions; not a standing assertion | Recorded in 29-32-SUMMARY; not re-run by the third re-audit |

---

## Validation Sign-Off

- [x] All tasks have `<automated>` verify or Wave 0 dependencies
- [x] Sampling continuity: no 3 consecutive tasks without automated verify
- [x] Wave 0 covers all MISSING references
- [x] No watch-mode flags
- [x] Feedback latency < 300s
- [x] `nyquist_compliant: true` set in frontmatter (restored by the second 2026-11-19 re-audit, see below)

**Approval:** approved 2026-11-18 for plans 29-01 … 29-24; re-approved 2026-11-19 for 29-25 … 29-30 (second re-audit) and for 29-31, 29-32 (third re-audit).

**Re-audit 2026-11-19 (gap plans 29-25 … 29-28): partial.** Every gap task has an `<automated>` verify line, and the
committed regression guards are green, but each task's change proof points at an uncommitted scratch harness or is an
inline one-liner. Ten task-level gaps found, none resolved by new tests (this audit was run with no new test files
allowed), all ten recorded under Manual-Only. To return to `nyquist_compliant: true`, add the static assertions to
`test-phase29-corrections.sh`: the fix-text presence checks from the 29-25, 29-26 and 29-27 verify blocks (with a negative control each), the home-path count
for the multichannel doc, the As Built `VoiceAllocator.h` row, and the disposition ledger count. The JUCE-linked
behaviour harnesses would stay manual-only, as the snippet compile proofs of plans 29-02 … 29-23 already are.

**Second re-audit 2026-11-19 (gap plans 29-25 … 29-30, HEAD `37629628`): compliant.** Re-ran
`bash .claude/scripts/tests/test-phase29-corrections.sh`: exit 0, 76 `PASS ` lines plus final `PASS`, 0 FAIL (12 gap cases and
their controls, GWR-06 pair, ledger 31 / open 0 with 3 controls); `29-gate.py --all-plans` -> `plans=23 fails=0`;
`check-research-corpus.sh` -> PASS, 104 indexed, baseline 0; corpus-wide `/Users/` count 25. The ten earlier gaps are resolved for their
static half by the 29-30 cases, and every 29-29 / 29-30 task has a committed check. Caveats (WARNING): the behaviour harnesses
h25, h26, h27, h29 and `h28/gapdiff.py` stay uncommitted Manual-Only; the WR-08 `~/JUCE` path-existence check is skipped
where `~/JUCE/modules` is absent; the corpus-wide home-path count and one-doc-per-commit diff are not committed assertions.

**Third re-audit 2026-11-19 (gap plans 29-31, 29-32, HEAD `3fd0cd8f`): compliant, with warnings.** All five tasks have a committed
check and all are green (run record above): the two new fix texts are asserted with a pre-fix-blob control each and 7 partial-revert
controls, the ledger with 41 ids and 6 controls. Of the 33 new must-have truths, 13 are sampled automatically, 4 partially, 16 are
manual-only. No test was added (this audit could edit only this file). Caveats (WARNING): the h31 behaviour runs (9 truths) stay
uncommitted Manual-Only and were not re-run, as with h25 .. h29; 7 static edge truths have no committed assertion and were
re-run inline here, except the PASS-line comparison. One of them is a cheap gap worth closing in `test-phase29-corrections.sh`:
the script prints the removed-`8.0.4` count but does not assert it equals 39, so a count of 38 or 40 with every line still mapped
would stay green. The others (diff-shape against base `49d75a26`, commit order, run-twice index identity) are one-time change
proofs tied to a base revision rather than standing regressions.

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

## Validation Audit 2026-11-19

| Metric | Count |
|---|---|
| Gaps found | 10 |
| Resolved | 10 |
| Escalated | 0 |

## Validation Audit 2026-11-19 (third re-audit, plans 29-31, 29-32)

| Metric | Count |
|---|---|
| Gaps found | 7 |
| Resolved | 0 |
| Escalated | 7 |
