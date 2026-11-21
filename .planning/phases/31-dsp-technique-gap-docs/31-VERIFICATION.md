---
phase: 31-dsp-technique-gap-docs
verified: 2026-11-21T15:10:00Z
status: gaps_found
score: 8/11 must-haves verified
covered_files:
  - .claude/scripts/tests/test-phase31-gap-docs.sh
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
covered_digest: "v4:sha256:266aa1e7a02c44efc21680664c6b97b96e0fef4d295eafc857800386750c2684"
behavior_unverified: 0
overrides_applied: 0
gaps:
  - truth: "Per D-27 (31-01 must_haves): test-phase31-gap-docs.sh is read-only on the tree"
    status: partial
    reason: "Holds under a plain invocation (git status identical before and after). Fails when GIT_INDEX_FILE or GIT_DIR is inherited (CR-01): git_tmp copies os.environ, so the temp-repo rename control writes research/a.md into the caller's index or repo. Reproduced here against a scratch index; the real index was untouched. The project's temp-index commit workflow and git hooks both set these variables."
    artifacts:
      - path: ".claude/scripts/tests/test-phase31-gap-docs.sh"
        issue: "line 1043: env = dict(os.environ, ...) keeps GIT_DIR / GIT_INDEX_FILE / GIT_WORK_TREE"
    missing:
      - "Strip every GIT_* variable from the git_tmp environment; assert git rev-parse --git-dir inside the temp repo resolves under tmpd"
  - truth: "Per D-27 (31-01 must_haves): one negative control per predicate"
    status: partial
    reason: "negctl() passes on any new problem, not the targeted one (confirmed at lines 78-86), and the 'doc truncated to 100 lines' control also drops As Built so A2 fires on other checks. Review mutation testing found about nine predicates (length bound, A4 plugins/ path, external-row fetch date, JUCE row path, As Built subject, published-direction Shipped cell, A3 'external' word, A7 four path bans, line-citation form) that can be deleted while the suite still prints PASS."
    artifacts:
      - path: ".claude/scripts/tests/test-phase31-gap-docs.sh"
        issue: "negctl lacks an expected-substring argument; several predicates have no control"
    missing:
      - "negctl(name, base, mut, expect=...) matching the targeted problem text"
      - "One targeted control per uncovered predicate; truncation that keeps all sections"
  - truth: "Per PD-10 / SC2: per-doc external-source bound (1..3 rows) with every external fact URL + fetch date"
    status: partial
    reason: "Sources table holds exactly 3 external rows and every body URL carries a fetch date, so the roadmap SC2 and the row-count check pass. But analog-eq-modelling.md line 164 cites a fourth external source (Paiva et al., doi 10.1155/2011/347645) in the body only, outside Sources (WR-05). The gate cannot see body URLs absent from Sources."
    artifacts:
      - path: "research/analog-eq-modelling.md"
        issue: "line 164: fourth external citation not in the Sources table"
    missing:
      - "Swap it into Sources for one of the three rows, or restate the transformer point without a URL; add a gate check for body URLs absent from Sources"
  - truth: "Docs are grounded in shipped code (SC2 spirit): no misstated figures or cross-doc contradictions"
    status: partial
    reason: "Two verified content defects. (a) additive-synthesis-partial-bank.md:78 says 'at full tilt the sixteenth harmonic sits 45.6 dB under'; code (AdditiveVoice.h:470, rate = (spectralDecay + velLevel*velToDecay)*0.35, only clamped below) reaches r=0.70 and about 91.2 dB with both controls at maximum; 45.6 dB is Spectral Decay alone (WR-02). (b) sampler-beatmaker-design.md:191 describes the O-MicrotonalSampler polyphony cap as working, while voice-allocation-rt-safe-stealing.md:272 records that a cap of 14 or less does not hold and 15 steals the real lowest held note, and line 197 links to the sampler doc as though it covered both capped instruments (WR-04). Also WR-03 (mis-anchored link at voice-allocation:210) and WR-06 (A7 passes vacuously if git log fails)."
    artifacts:
      - path: "research/additive-synthesis-partial-bank.md"
        issue: "line 78 tilt maximum misstated"
      - path: "research/sampler-beatmaker-design.md"
        issue: "line 191 and the As Built O-MicrotonalSampler row omit the cap-does-not-hold open item"
      - path: "research/voice-allocation-rt-safe-stealing.md"
        issue: "lines 197 and 210 link text overclaims the target"
    missing:
      - "Qualify the tilt sentence (45.6 dB at Spectral Decay 100 %, 91.2 dB with Velocity to Decay also at maximum)"
      - "Qualify the sampler cap sentence and add the open item; reword/drop the two voice-allocation links"
---

# Phase 31: DSP Technique Gap Docs Verification Report

**Phase Goal:** The DSP families the suite relies on, and the plugins that have no research anywhere, get grounded technique docs distilled from shipped code, modules and memory.
**Verified:** 2026-11-21T15:10:00Z
**Status:** gaps_found
**Re-verification:** No, initial verification

## Verdict

The phase goal is achieved. All eleven docs exist, are tracked, sit inside 150-400 lines, cover all nine plugins, anchor to repo sources, and pass the lint with 0 findings. The corpus check and the phase gate pass. The gaps are narrow: two plan-level promises about the gate script (CR-01 and WR-01) do not hold as worded, one external citation sits outside Sources (WR-05), and two doc statements overreach (WR-02, WR-04). None of the five defeats a roadmap success criterion. I classified them as gaps rather than waving them through because each was reproduced or read in code, and each contradicts a stated must-have. They are small, so a single closure plan, or an explicit override for the script items, resolves them.

## Goal Achievement

### Observable Truths (roadmap contract first)

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| SC1 | New docs cover all nine DSP topics; each `plugins:` names covered plugins; union covers the nine named plugins | VERIFIED | 11 docs on disk, all `git ls-files` tracked. Union of `plugins:` includes O-Comp, O-MultiBandCompressor, O-AnalogEQ, O-MicrotonalSampler, O-simpleSubtractive, O-simpleAdditive, O-simpleSampler, O-simpleBeatmaker, O-simplePhysicalModelSynth. DSP-01 spans three docs |
| SC2 | First screen names repo sources; citation checker green (paths, slugs, versions, external URL + fetch date or UNVERIFIED) | VERIFIED (caveat WR-05) | `## Sources` at line 26 in all 11 docs. `research-lint.py` on the 11: 0 findings (repo-path-missing, memory-slug-missing, dep-version-mismatch, memory-path-cited all 0). 81 intra-repo links, 0 broken, every `#anchor` resolves. One body URL missing from Sources (see gap 3) but it carries URL + fetch date |
| SC3 | RT traps linked to hub anchors, not re-explained; voice-allocation links Synthesiser voice-steal entry and describes WtSynthesiser port; sidechain links host-format-quirks sidechain anchor; lint 0 errors | VERIFIED | voice-allocation links `juce8-realtime-safety-traps.md#rt-stock-synthesiser` and has a WtSynthesiser port section (Sources lists `WtSynthesiser.h`); sidechain doc links `host-format-quirks.md#host-au-unrouted-sidechain-silence`, `#host-bypass-sidechain-leak`, `#host-logic-au-io-config-cache`. Lint 0 errors |
| SC4 | Each doc 150-400 lines (ceiling 600), validator passes, corpus-check exits 0 | VERIFIED | Lines: 248, 292, 287, 194, 213, 209, 289, 309, 245, 194, 216. `check-research-corpus.sh`: `PASS - 122 research docs, baseline 0, 122 indexed, 1 excluded`, exit 0 |
| P1 | PIN recorded and sources read at it (D-21) | VERIFIED | 31-MANIFEST.md `PIN: a938612e01d3`; gate reports 46 phase commits in PIN..HEAD |
| P2 | Gate script enforces As Built set, Sources profile, external bound, per-doc citations; ends `PASS (0 skipped)` | VERIFIED | Re-ran: ends `PASS (0 skipped)`, 126 PASS lines |
| P3 | Commit-scope extraction uses `--no-renames` with a real rename control; `(31-01b)` subject control | VERIFIED | Rename and `(31-01b)` NEGCTL lines pass; 44 `docs(31-...)` commits in range. WR-06 (vacuous pass if `git log` fails) is a robustness gap, not a present failure |
| P4 | Gate script is read-only on the tree | FAILED (partial) | Plain run: `git status --short` unchanged. With `GIT_INDEX_FILE` set, run wrote `research/a.md` into that index (`git ls-files --stage` confirms). See gap 1 |
| P5 | One negative control per predicate | FAILED (partial) | `negctl()` accepts any new problem; truncation control also trips other checks. See gap 2 |
| P6 | PLAN prohibitions: no `plugins/` or `modules/` change, no edit of existing research docs, `nielsen-dafx26.txt` not opened | VERIFIED (judgment) | No `plugins/` or `modules/` path in phase scope (A7 bans pass; the dirty `plugins/O-simpleDrumMachine` and `modules/registry.yaml` entries belong to other sessions and are untouched by this run). Eleven docs are new files |
| P7 | Docs are accurate to the pinned code | PARTIAL | Reviewer recomputed several hundred anchors and derived numbers and found them matching. Two defects confirmed by reading code and sibling doc (gap 4) |

**Score:** 8/11 (SC1-SC4, P1, P2, P3, P6 verified; P4, P5, P7 partial).

### Required Artifacts

| Artifact | Status | Details |
|----------|--------|---------|
| 11 research docs (names per 31-MANIFEST `## Docs`) | VERIFIED | Exist, tracked, 194-309 lines, `status: current`, `juce_version: "8.0.15"`, `last_verified` set |
| `.claude/scripts/tests/test-phase31-gap-docs.sh` | VERIFIED (exists, substantive, runs) | See gaps 1-2 for property failures |
| `31-MANIFEST.md`, `COVERAGE.md` | VERIFIED | PIN, versions table (47 rows), 17 lead corrections |

### Key Link Verification

| From | To | Status | Details |
|------|----|--------|---------|
| gate script | 31-MANIFEST.md PIN and versions table | WIRED | log reads `INFO PIN a938612e01d3`, `versions table: 47 row(s)` |
| voice-allocation doc | rt-stock-synthesiser hub anchor | WIRED | anchor present in `juce8-realtime-safety-traps.md` |
| sidechain doc | host-format-quirks sidechain anchors | WIRED | three anchors, all resolve |
| 11 docs, 81 intra-repo links | targets and anchors | WIRED | 0 missing, 0 anchor misses (own script) |
| voice-allocation:210 to additive doc | "2 ms raised cosine" | NOT SUPPORTED | target does not describe it (WR-03) |

### Data-Flow Trace (Level 4), Probes, Behavioral Spot-Checks

Not applicable: documentation phase, no runtime data flow, no declared probes. The gate script and corpus check were run (below).

| Check | Command | Result | Status |
|-------|---------|--------|--------|
| Phase gate | `bash .claude/scripts/tests/test-phase31-gap-docs.sh` | `PASS (0 skipped)`; `git status` unchanged | PASS |
| Corpus check | `bash .claude/scripts/check-research-corpus.sh` | PASS, 122 docs, 122 indexed, exit 0 | PASS |
| Lint on the 11 docs | `research-lint.py <11 docs>` | 0 findings | PASS |
| Env contamination | `GIT_INDEX_FILE=<scratch> bash ...gap-docs.sh` | stage entry `research/a.md` written to scratch index | FAIL (CR-01 reproduced) |
| Debt markers | grep TBD/FIXME/XXX in docs and script | 0 | PASS |

### Requirements Coverage

| Requirement | Plan(s) | Description | Status | Evidence |
|-------------|---------|-------------|--------|----------|
| DSP-01 | 31-02, 31-03, 31-04 (+ 31-01 umbrella) | M/S, sidechain, LR multiband | SATISFIED | three docs, 248 / 292 / 287 lines |
| DSP-02 | 31-08 | PolyBLEP oscillators | SATISFIED | `virtual-analog-oscillators-polyblep.md` |
| DSP-03 | 31-09 | Ladder/SVF, self-oscillation | SATISFIED | `subtractive-filters-zdf-svf.md` (ZDF SVF; ladder as a not-built alternative per as-built scope) |
| DSP-04 | 31-10 | Additive synthesis | SATISFIED with defect | doc exists; line 78 tilt figure misstated (gap 4) |
| DSP-05 | 31-07, 31-12, 31-13, 31-14 | Sampler / beatmaker | SATISFIED with defect | `sampler-beatmaker-design.md`; line 191 cap claim conflicts with DSP-06 doc (gap 4) |
| DSP-06 | 31-15 | Voice allocation, WtSynthesiser port | SATISFIED | `voice-allocation-rt-safe-stealing.md` |
| DSP-07 | 31-05 | Metering ballistics, true-peak | SATISFIED | `metering-ballistics-true-peak.md` (as-built survey) |
| DSP-08 | 31-06 | Analog EQ modelling | SATISFIED with defect | doc exists; 4th external citation (gap 3) |
| DSP-09 | 31-11 | Karplus-Strong | SATISFIED | `karplus-strong-simple-physical-models.md` |

All nine IDs appear in PLAN frontmatter and in REQUIREMENTS.md (lines 66-74, traceability 155-163, marked Complete). No orphaned requirements.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|------|------|---------|----------|--------|
| `.claude/scripts/tests/test-phase31-gap-docs.sh` | 1043 | inherits `GIT_*` env | Blocker for the "read-only" must-have only | corrupts caller index in hook / temp-index contexts |
| same | 78-86 | untargeted `negctl` | Warning | vacuous controls |
| same | 622-629 | unchecked `git log` return code | Warning | A7 can pass vacuous (WR-06) |
| same | 746-751 | `scratch()` round-trip guards nothing | Info (IN-06) | dead code |
| docs | various | IN-01, IN-02, IN-03 wording items (additive steal order, sampler-to-SVF link, Bb6 vs B6) | Info | minor accuracy |

### Human Verification Required

None required for status. Decision requested: gaps 1 and 2 concern the gate script, not the deliverable docs. If you would rather ship them as known limitations, add overrides to this file's frontmatter. Suggested form:

```yaml
overrides:
  - must_have: "test-phase31-gap-docs.sh is read-only on the tree"
    reason: "Holds under plain invocation; GIT_* contamination only in hook/temp-index runs; gate is phase-local"
    accepted_by: "{name}"
    accepted_at: "{ISO timestamp}"
```

### Gaps Summary

One closure plan covers all five: harden the gate (strip `GIT_*`, expected-substring `negctl`, missing controls, `git log` rc check, body-URL-vs-Sources check) and fix three doc sentences (additive tilt, sampler cap plus open item, voice-allocation links) and one citation (Paiva into or out of Sources). The 13 review findings in 31-REVIEW-DISPOSITION.md remain open; the info items IN-01 to IN-06 can ride along. Phase 33 re-checks drift guards, so the docs and script should be corrected before then.

---

_Verified: 2026-11-21T15:10:00Z_
_Verifier: Claude (gsd-verifier)_
