---
phase: 31-dsp-technique-gap-docs
verified: 2026-11-21T17:50:00Z
status: passed
score: 11/11 must-haves verified
covered_files:
  - .claude/scripts/tests/test-phase31-gap-docs-mutations.sh
  - .claude/scripts/tests/test-phase31-gap-docs.sh
  - .planning/phases/31-dsp-technique-gap-docs/31-01-PLAN.md
  - .planning/phases/31-dsp-technique-gap-docs/31-01-SUMMARY.md
  - .planning/phases/31-dsp-technique-gap-docs/31-01b-PLAN.md
  - .planning/phases/31-dsp-technique-gap-docs/31-01b-SUMMARY.md
  - .planning/phases/31-dsp-technique-gap-docs/31-02-PLAN.md
  - .planning/phases/31-dsp-technique-gap-docs/31-02-SUMMARY.md
  - .planning/phases/31-dsp-technique-gap-docs/31-03-PLAN.md
  - .planning/phases/31-dsp-technique-gap-docs/31-03-SUMMARY.md
  - .planning/phases/31-dsp-technique-gap-docs/31-04-PLAN.md
  - .planning/phases/31-dsp-technique-gap-docs/31-04-SUMMARY.md
  - .planning/phases/31-dsp-technique-gap-docs/31-05-PLAN.md
  - .planning/phases/31-dsp-technique-gap-docs/31-05-SUMMARY.md
  - .planning/phases/31-dsp-technique-gap-docs/31-06-PLAN.md
  - .planning/phases/31-dsp-technique-gap-docs/31-06-SUMMARY.md
  - .planning/phases/31-dsp-technique-gap-docs/31-07-PLAN.md
  - .planning/phases/31-dsp-technique-gap-docs/31-07-SUMMARY.md
  - .planning/phases/31-dsp-technique-gap-docs/31-08-PLAN.md
  - .planning/phases/31-dsp-technique-gap-docs/31-08-SUMMARY.md
  - .planning/phases/31-dsp-technique-gap-docs/31-09-PLAN.md
  - .planning/phases/31-dsp-technique-gap-docs/31-09-SUMMARY.md
  - .planning/phases/31-dsp-technique-gap-docs/31-10-PLAN.md
  - .planning/phases/31-dsp-technique-gap-docs/31-10-SUMMARY.md
  - .planning/phases/31-dsp-technique-gap-docs/31-11-PLAN.md
  - .planning/phases/31-dsp-technique-gap-docs/31-11-SUMMARY.md
  - .planning/phases/31-dsp-technique-gap-docs/31-12-PLAN.md
  - .planning/phases/31-dsp-technique-gap-docs/31-12-SUMMARY.md
  - .planning/phases/31-dsp-technique-gap-docs/31-13-PLAN.md
  - .planning/phases/31-dsp-technique-gap-docs/31-13-SUMMARY.md
  - .planning/phases/31-dsp-technique-gap-docs/31-14-PLAN.md
  - .planning/phases/31-dsp-technique-gap-docs/31-14-SUMMARY.md
  - .planning/phases/31-dsp-technique-gap-docs/31-15-PLAN.md
  - .planning/phases/31-dsp-technique-gap-docs/31-15-SUMMARY.md
  - .planning/phases/31-dsp-technique-gap-docs/31-16-PLAN.md
  - .planning/phases/31-dsp-technique-gap-docs/31-16-SUMMARY.md
  - .planning/phases/31-dsp-technique-gap-docs/31-17-PLAN.md
  - .planning/phases/31-dsp-technique-gap-docs/31-17-SUMMARY.md
  - .planning/phases/31-dsp-technique-gap-docs/31-18-PLAN.md
  - .planning/phases/31-dsp-technique-gap-docs/31-18-SUMMARY.md
  - research/additive-synthesis-partial-bank.md
  - research/analog-eq-modelling.md
  - research/karplus-strong-simple-physical-models.md
  - research/linkwitz-riley-multiband-crossovers.md
  - research/metering-ballistics-true-peak.md
  - research/mid-side-processing.md
  - research/sampler-beatmaker-design.md
  - research/sidechain-routing-and-detector-filtering.md
  - research/subtractive-filters-zdf-svf.md
  - research/virtual-analog-oscillators-polyblep.md
  - research/voice-allocation-rt-safe-stealing.md
covered_digest: "v4:sha256:51ec07d7d2b6dfd28cc48b4de9448327487d34e116f13bf1e4a758a71b1c4e76"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: gaps_found
  previous_score: 8/11
  gaps_closed:
    - "Gap 1: gate read-only under inherited GIT_* (CR-01), closed by 31-18"
    - "Gap 2: one targeted negative control per predicate, closed by 31-18"
    - "Gap 3: no external citation outside Sources in analog-eq-modelling.md (WR-05), closed by 31-17 and 31-18"
    - "Gap 4: additive tilt maximum, sampler cap sentence, voice-allocation links, closed by 31-17"
  gaps_remaining: []
  regressions: []
advisory:
  - finding: "WR-01: sampler-beatmaker-design.md lines 191 and 283, and voice-allocation-rt-safe-stealing.md lines 272 and 296, state the cap-15 and cap-14-or-less steal outcomes as unconditional; both are worst cases of the stock search"
    category: other
    reason: "Confirmed against JUCE 8.0.15 findVoiceToSteal. The cap-15 victim is the oldest unprotected voice, not necessarily the lowest held note. The cap-14 failure holds when no active voice is releasing. The docs already label the claim 'derived from the stock code and a policy simulation, not measured'. The substantive finding (the stock search miscounts idle voices, so enforcing a cap through it is unreliable) is correct. Fix is a wording qualification."
    evidence_status: "deterministic (JUCE source read), non-blocking"
  - finding: "WR-02: commit_files() in test-phase31-gap-docs.sh ignores the exit status of git show, so A7 can pass a commit whose file list it never read"
    category: other
    reason: "A robustness hole in the phase-local gate. No must-have promises it. I checked the A7 prohibition independently (no phase-31 commit touches plugins/ or modules/), so it is not hiding a present violation."
    evidence_status: "deterministic (code read), non-blocking"
---

# Phase 31: DSP Technique Gap Docs Verification Report

**Phase Goal:** The DSP families the suite relies on, and the plugins that have no research anywhere, get grounded technique docs distilled from shipped code, modules and memory.
**Verified:** 2026-11-21T17:50:00Z
**Status:** passed
**Re-verification:** Yes, after gap closure plans 31-17 and 31-18

## Verdict

The goal is achieved and all four gaps in the prior report are closed. Eleven tracked research docs cover the nine DSP requirements. The citation lint reports 0 findings on every doc. The phase gate and the mutation sweep both pass when I run them. The two open review warnings (WR-01, WR-02) are advisory: neither defeats a roadmap success criterion or a must-have, and neither hides a present violation. Both are recorded in the `advisory:` block above for a follow-up.

## Prior Gaps: Re-check

| # | Prior gap | Status | Evidence from this run |
|---|-----------|--------|------------------------|
| 1 | Gate not read-only under inherited `GIT_INDEX_FILE` / `GIT_DIR` (CR-01) | CLOSED | `clean_git_env()` (script line 126) strips every `GIT_*` key and is used by `git()` and `commit_files()`. I re-ran the gate with `GIT_INDEX_FILE` pointing at a scratch copy of the index: exit 0, `PASS (0 skipped)`, scratch index sha1 identical before and after, no `research/a.md` stage entry. The real `.git/index` hash was unchanged. |
| 2 | Negative controls untargeted, about nine predicates deletable | CLOSED | Gate output has 84 `PASS NEGCTL` lines and 0 `FAIL`. `test-phase31-gap-docs-mutations.sh` ends `INFO 55 p.append mutants, 24 fixed mutants` then `PASS (79 mutants killed)`. |
| 3 | Fourth external citation (Paiva) outside Sources in `analog-eq-modelling.md` (WR-05) | CLOSED | Sources holds exactly 3 external rows (W3C cookbook, Vicanek, Yeh and Smith). Every URL in the body (lines 162 and 163) is one of those three, each with a fetch date. Line 164 is now mechanism-only with no URL. The gate prints `PASS A5 externals research/analog-eq-modelling.md`, and A5 now also rejects body URLs absent from Sources. |
| 4a | Additive tilt maximum misstated (WR-02 of the earlier review) | CLOSED | Line 78 now reads 45.6 dB with the decay amount at maximum and velocity-to-decay at 0, and 91.2 dB with both at maximum and a full-velocity note (r reaches 0.70). I checked it against `AdditiveVoice.h` at PIN `a938612e01d3`: `r = (spectralDecay + velLevel * velToDecay) * kDecayRateMax`, `kDecayRateMax = 0.35`, clamped only below with `jmax(0, r)`. |
| 4b | Sampler doc describes the voice cap as working; voice-allocation records that it does not | CLOSED (see advisory WR-01 on residual wording) | Sampler line 191 and the As Built O-MicrotonalSampler row now carry the cap boundary and an open item, and cite voice-allocation. The two docs agree on the direction: the cap does not hold below the full pool. |
| 4c | Voice-allocation links overclaim the target (WR-03, WR-04) | CLOSED | The cap-override bullet (line 197) now says "one of them is the multi-sample instrument in sampler-beatmaker-design", scoped to one instrument. The "2 ms raised cosine" now points to the in-doc WtSynthesiser section, not the additive doc. |

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| SC1 | Docs cover all nine DSP topics; the union of `plugins:` names the nine plugins | VERIFIED | 11 docs on disk, all tracked (`git ls-files` returns 1 for each). DSP-01 is covered by M/S, sidechain and Linkwitz-Riley docs. The other eight requirements map to one doc each (see Requirements Coverage). |
| SC2 | Each doc names repo sources up front; citation checker is green | VERIFIED | `research-lint.py` on all 11: `Findings: 0 (error 0, warn 0, info 0)` each. The gate's A5 check passes for every doc, including the new body-URL-in-Sources predicate. |
| SC3 | RT traps linked to hub anchors; voice-allocation links the Synthesiser voice-steal entry and describes the WtSynthesiser port; sidechain links the host-format-quirks anchor | VERIFIED | Unchanged since the prior report, and the gate's link and anchor checks pass in this run. |
| SC4 | Each doc 150-400 lines; validator passes; corpus check exits 0 | VERIFIED | Line counts: additive 209, analog-eq 194, karplus 216, linkwitz 248, metering 245, mid-side 287, sampler 289, sidechain 292, subtractive 213, polyblep 194, voice-allocation 309. `check-research-corpus.sh`: `PASS - 122 research docs, baseline 0, 122 indexed, 1 excluded`, exit 0. |
| P1 | PIN recorded and sources read at it | VERIFIED | `31-MANIFEST.md` records `PIN: a938612e01d3`. The 31-17 and 31-18 plans re-derive figures with `git show` at the PIN. |
| P2 | Gate enforces As Built set, Sources profile, external bound and per-doc citations; ends `PASS (0 skipped)` | VERIFIED | Ran it: 158 `PASS` lines, 0 `FAIL`, last lines `PASS (0 skipped)` and `rc=0`. |
| P3 | Commit-scope extraction uses `--no-renames` with a rename control | VERIFIED | `commit_files()` uses `--no-renames`. The rename control passes among the 84 NEGCTL lines. |
| P4 | Gate is read-only on the tree | VERIFIED | `git status --short` identical before and after a full gate run. Also holds under an inherited `GIT_INDEX_FILE` (gap 1). Previously partial. |
| P5 | One negative control per predicate | VERIFIED | Targeted `negctl(name, base, mut, expect)`; 84 NEGCTL lines; the sweep kills 79 of 79 mutants. Previously partial. |
| P6 | Prohibitions: no `plugins/` or `modules/` change by this phase, no edit of pre-existing research docs, `nielsen-dafx26.txt` unopened | VERIFIED (judgment) | I walked every commit in `a938612e01d3..HEAD` whose subject carries a phase-31 tag (67 commits) and listed their files: none under `plugins/` or `modules/`. The `plugins/O-simpleDrumMachine` commits in the range are another session's and carry their own subjects. The 17/18 range changed five new Phase 31 docs under `research/` plus the two gate scripts and planning files. I did not open `nielsen-dafx26.txt`. |
| P7 | Docs accurate to pinned code | VERIFIED, with advisory | The tilt figures and the Karplus-Strong clamp onsets (B6 at full inharmonicity, D#7 at none) match code at the PIN. The sampler cap wording is a worst case (WR-01, advisory). |

**Score:** 11/11 truths verified (0 present, behavior-unverified).

### Required Artifacts

| Artifact | Status | Details |
|----------|--------|---------|
| 11 research docs | VERIFIED | Exist, tracked, 194-309 lines, lint 0 findings |
| `.claude/scripts/tests/test-phase31-gap-docs.sh` | VERIFIED | Substantive and wired. Passes, read-only, GIT_* isolated |
| `.claude/scripts/tests/test-phase31-gap-docs-mutations.sh` | VERIFIED | Tracked, `PASS (79 mutants killed)` |
| `31-MANIFEST.md`, `COVERAGE.md`, `31-REVIEW-DISPOSITION.md` | VERIFIED | Present. The disposition records 6 findings fixed and 7 open (2 warnings, 5 info). |

### Key Link Verification

| From | To | Status | Details |
|------|----|--------|---------|
| Gate script | MANIFEST PIN and versions table | WIRED | Gate reads PIN `a938612e01d3` |
| Sampler doc | voice-allocation cap pitfall | WIRED | Link text and target agree on the cap boundary |
| Voice-allocation doc | sampler doc | WIRED | Scoped to the one sampler instrument |
| Voice-allocation 2 ms raised cosine | in-doc WtSynthesiser section | WIRED | No longer points to the additive doc |
| Additive doc | `AdditiveVoice.h` `effectiveDecayRate()` | WIRED | Figures re-derived and match |

### Behavioral Spot-Checks and Probes

Documentation phase, no runtime code and no declared probes. The gate, sweep and corpus check were run directly.

| Check | Command | Result | Status |
|-------|---------|--------|--------|
| Phase gate | `bash .claude/scripts/tests/test-phase31-gap-docs.sh` | 158 PASS, 0 FAIL, `PASS (0 skipped)`, exit 0 | PASS |
| Gate under foreign index | `GIT_INDEX_FILE=<scratch copy> bash ...gap-docs.sh` | exit 0, scratch index unchanged, real index unchanged | PASS |
| Mutation sweep | `bash .claude/scripts/tests/test-phase31-gap-docs-mutations.sh` | `PASS (79 mutants killed)`, exit 0 | PASS |
| Corpus check | `bash .claude/scripts/check-research-corpus.sh` | PASS, 122 docs, exit 0 | PASS |
| Lint, 11 docs | `research-lint.py` each | 0 findings each | PASS |
| Tree state | `git status --short` before and after the runs | identical | PASS |
| Debt markers | grep TBD/FIXME/XXX in the 11 docs and both scripts | none | PASS |

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|-------------|-------------|-------------|--------|----------|
| DSP-01 | 31-02, 31-03, 31-04, 31-18 | M/S, sidechain, LR multiband | SATISFIED | three docs |
| DSP-02 | 31-08, 31-18 | PolyBLEP oscillators | SATISFIED | `virtual-analog-oscillators-polyblep.md` |
| DSP-03 | 31-09, 31-18 | Ladder/SVF, self-oscillation | SATISFIED | `subtractive-filters-zdf-svf.md` |
| DSP-04 | 31-10, 31-17, 31-18 | Additive synthesis | SATISFIED | `additive-synthesis-partial-bank.md`, tilt figure corrected |
| DSP-05 | 31-07, 31-12, 31-13, 31-14, 31-17, 31-18 | Sampler / beatmaker | SATISFIED | `sampler-beatmaker-design.md`; cap wording advisory (WR-01) |
| DSP-06 | 31-15, 31-17, 31-18 | Voice allocation, WtSynthesiser port | SATISFIED | `voice-allocation-rt-safe-stealing.md` |
| DSP-07 | 31-05, 31-18 | Metering ballistics, true-peak | SATISFIED | `metering-ballistics-true-peak.md` |
| DSP-08 | 31-06, 31-17, 31-18 | Analog EQ modelling | SATISFIED | `analog-eq-modelling.md`, 3 external rows |
| DSP-09 | 31-11, 31-17, 31-18 | Karplus-Strong | SATISFIED | `karplus-strong-simple-physical-models.md`, B6 onset corrected |

All nine IDs appear in PLAN frontmatter and are marked Complete in REQUIREMENTS.md (checkbox list and traceability table). No orphaned requirements.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|------|------|---------|----------|--------|
| `test-phase31-gap-docs.sh` | 594-598 | `commit_files()` ignores `git show` return code | Warning (advisory, WR-02) | A7 can pass a commit it did not read |
| `sampler-beatmaker-design.md`, `voice-allocation-rt-safe-stealing.md` | 191, 283 / 272, 296 | worst case stated as the rule | Warning (advisory, WR-01) | Cap-15 and cap-14 outcomes are conditional |
| `karplus-strong-simple-physical-models.md` | 215 | As Built cell says modes "stack" from B6 | Info (IN-01) | Single clamped mode stacks with nothing |
| gate script | 1231-1297 | CR-01 decoy injects all three GIT_* at once | Info (IN-02) | Detection works through other checks |
| gate script | 203-205 | A5 sees only `http(s)://` URLs | Info (IN-03) | Scheme-less citations not caught |
| `voice-allocation-rt-safe-stealing.md` | 210 | "the port's 2 ms" contradicts line 191 | Info (IN-04) | Wording |
| `analog-eq-modelling.md` | 164 | bullet title mentions valve stages | Info (IN-05) | Wording |

No debt markers, no stubs.

### Judgment on the two open review warnings

- **WR-01 (cap-boundary wording): advisory.** I read `findVoiceToSteal` in JUCE 8.0.15. An idle voice reports note -1 and becomes `low`, which removes protection from the real lowest note. Rule 4 then returns the oldest unprotected voice, which is not necessarily the lowest held note. So "a cap of 15 steals the real lowest held note" is a worst case, as the review says. The cap-14 failure also needs the pool to have no releasing voice. This does not block the goal: the prior gap was the sampler doc describing the cap as working, which is now fixed in direction, and the docs mark the claim "derived from the stock code and a policy simulation, not measured". The fix is a wording qualification in four places.
- **WR-02 (`git show` exit status): advisory.** It is a hardening gap in a phase-local gate script. No PLAN must-have or roadmap criterion promises it. The gate's per-commit check is not what proves P6; I checked that independently with `git show` over the phase commits.

### Human Verification Required

None.

### Gaps Summary

No gaps. Suggested follow-up, not required for the phase: one small plan covering WR-01 (four wording sites), WR-02 (a return-code check plus one control and one sweep entry) and the info items IN-01 to IN-05. Phase 33's drift-guard pass would be the natural place to batch it.

---

_Verified: 2026-11-21T17:50:00Z_
_Verifier: Claude (gsd-verifier)_
