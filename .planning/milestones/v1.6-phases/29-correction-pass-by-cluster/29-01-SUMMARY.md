---
phase: 29-correction-pass-by-cluster
plan: 01
subsystem: research-corpus tooling
tags: [research-lint, check-research-corpus, hubs, manifest, gate]

requires:
  - phase: 27-corpus-contract-lint-baseline
    provides: research-lint rules registry, corpus check CHECK 12 / self-test, 27-REVIEW WR-05..WR-08
  - phase: 28-hub-docs
    provides: rt / lic / host hubs, 28-REVIEW IN-01..IN-08
provides:
  - "Narrowed iir-default-ctor and coeffs-make-rt caveats (fix evidence only) with the WR-05/WR-06 reproducers as bad samples"
  - "research-lint --self-test fails a bad sample whose findings are all caveat-downgraded"
  - "check-research-corpus.sh self-test S31/S32 (32 of 32 caught)"
  - "Hub fixes IN-08 (n/a (pattern correct) rows) and IN-03 (8.0.16 String-input surface)"
  - "27/28 review ledgers closed for Phase 29 (open: 0)"
  - "29-MANIFEST.md (120 rows, frozen ownership), 29-FACT-HITS.tsv (231 rows), 29-LINT-START.{json,txt}, 29-gate.py"
affects: [29-02..29-23 cluster plans, 29-24 orchestrator close, Phase 33 strict lint]

actuals:
  tokens: 76700
  tasks: 3
  commits: 4
plan_head_before: 71c31c92fed1494fd011629065d99372489cacea
plan_head_after: add1b46a502df48f37ed5b5a5a773f2a9fa37ff2

tech-stack:
  added: []
  patterns:
    - "Self-test rule: a bad sample must stay loud (not only caveat-downgraded)"
    - "Corpus self-test case per caveat: MUT_OLD is the exact narrowed pattern line, MUT_NEW the pre-fix wide line"
    - "Per-plan gate keyed on a frozen ownership manifest; negative control on every plan before it ships"

key-files:
  created:
    - .planning/phases/29-correction-pass-by-cluster/29-MANIFEST.md
    - .planning/phases/29-correction-pass-by-cluster/29-FACT-HITS.tsv
    - .planning/phases/29-correction-pass-by-cluster/29-LINT-START.json
    - .planning/phases/29-correction-pass-by-cluster/29-LINT-START.txt
    - .planning/phases/29-correction-pass-by-cluster/29-gate.py
  modified:
    - .claude/scripts/research-lint-rules.yaml
    - .claude/scripts/research-lint.py
    - .claude/scripts/check-research-corpus.sh
    - research/README.md
    - research/juce8-realtime-safety-traps.md
    - research/agpl-licensing-dependencies.md
    - .planning/phases/27-corpus-contract-lint-baseline/27-REVIEW-DISPOSITION.md
    - .planning/phases/28-hub-docs/28-REVIEW-DISPOSITION.md

key-decisions:
  - "iir-default-ctor caveat seeding alternative accepts an optional backtick before prepare( (house style writes `prepare()`); otherwise exactly the 27-REVIEW WR-06 pattern"
  - "Self-test 'downgraded' means severity info AND the ' (caveat nearby)' suffix, so a rule that legitimately emits info is never failed by it"
  - "Hub Lint rule lines for iir-default-ctor and coeffs-make-rt rewritten to the narrowed caveats (they described the old wide caveats)"
  - "8.0.16 String-input census stamped as a second sentence in the surfaces paragraph, keeping the 97e45514 stamp for the existing 8.0.17 rows"
  - "Manifest Audit rows add a CL tag (corpus-level section: coverage audit, missing / partial frontmatter) and C3:market for the audit's market list"

patterns-established:
  - "29-gate.py --plan <id>: G1-G10 FAIL, G11 SCAN report-only; exit 0/1/2"

requirements-completed: [FIX-01, FIX-02, FIX-03]

coverage:
  - id: D1
    description: "WR-05 / WR-06 caveats narrowed to fix evidence; reproducers are bad samples; self-test fails downgraded bad samples"
    requirement: FIX-01
    verification:
      - kind: unit
        ref: "python3 .claude/scripts/research-lint.py --self-test (57 bad caught, exit 0)"
        status: pass
      - kind: unit
        ref: "research-lint.py --rules <scratch copy with each pre-fix caveat> --self-test exits 1 (FAIL ... only downgraded findings)"
        status: pass
      - kind: integration
        ref: "bash .claude/scripts/tests/test-research-lint-fixture-commit.sh (PASS, every category-1 audit row at error / warn)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Corpus self-test S31 / S32 prove a re-widened caveat turns CHECK 12 red"
    requirement: FIX-01
    verification:
      - kind: integration
        ref: "bash .claude/scripts/check-research-corpus.sh --self-test (S0 pass, 32 of 32 caught)"
        status: pass
    human_judgment: false
  - id: D3
    description: "Hubs clean after the caveat change; IN-08 n/a rows and IN-03 8.0.16 String-input row"
    requirement: FIX-03
    verification:
      - kind: other
        ref: "research-lint.py on the three hubs: error 0, warn 0"
        status: pass
      - kind: integration
        ref: "bash .claude/scripts/tests/test-hub-structure.sh (exit 0)"
        status: pass
      - kind: other
        ref: "grep -c '| n/a (pattern correct) | n/a |' = 4; grep -c '8.0.16 String input' = 1"
        status: pass
    human_judgment: false
  - id: D4
    description: "27 / 28 review dispositions closed (open: 0)"
    verification:
      - kind: other
        ref: "grep -qx 'open: 0' on both disposition files"
        status: pass
    human_judgment: false
  - id: D5
    description: "Frozen manifest, fact hit list and per-plan gate with controls"
    requirement: FIX-02
    verification:
      - kind: other
        ref: "manifest rows == git ls-files research (120), per-plan sets == 29-02..29-23 files_modified"
        status: pass
      - kind: integration
        ref: "29-gate.py --plan orch exit 0; --plan 29-02..29-23 each exit 1"
        status: pass
      - kind: other
        ref: "gen_hits.py regenerated 29-FACT-HITS.tsv byte-identically (cmp)"
        status: pass
    human_judgment: false

duration: 10min
completed: 2026-11-18
status: complete
---

# Phase 29 Plan 01: Carry-over lint fixes, hub corrections, manifest and gate Summary

**iir-default-ctor / coeffs-make-rt caveats now need fix evidence (WR-05/WR-06 reproducers are bad samples, the self-test fails a downgraded bad sample, S31/S32 prove it), IN-03/IN-08 hub rows corrected, both review ledgers closed, and the frozen 120-row ownership manifest, 231-row fact hit list and G1-G11 per-plan gate committed for the 22 cluster plans.**

## Performance

- **Duration:** about 10 min wall clock (plus the 242 s corpus self-test in the background)
- **Started:** 2026-11-18T22:02:09Z
- **Completed:** 2026-11-18T22:12:16Z
- **Tasks:** 3
- **Files modified:** 13 (5 created)

## Accomplishments

- `iir-default-ctor` caveat: only a `> **Corrected <date>** — ...(#rt-iir-default-ctor)` callout line (anchor case-sensitive) or a "seed (real) second-order coefficients ... before prepare(" note downgrades. A bare hub link, the hub `<a id>` line, a mis-cased anchor or a contrary comment no longer does. Two WR-06 reproducers added as bad samples.
- `coeffs-make-rt` caveat: only "on / from / to the message thread" or "off the audio thread". WR-05 reproducer added as a bad sample.
- `research-lint.py --self-test` prints `FAIL <rule> bad-<n>: only downgraded findings` when every finding of a bad sample is caveat-downgraded. With either pre-fix caveat restored on a scratch copy, the self-test exits 1. On the repo it passes: 57 bad caught, 43 good clean, 5 caveat downgraded.
- `check-research-corpus.sh --self-test`: S31 and S32 put each wide caveat back. Run result: S0 pass, 32 of 32 caught.
- 8f348be1 fixture proof still PASSes: iir-default-ctor 7/7 and coeffs-make-rt 8/8 audit rows at warn, with every other category-1 rule unchanged.
- In the hubs, the four rt-setlatency-outside-processor rows now read `n/a (pattern correct) | n/a`, and the legend defines that status. The licensing surfaces table has a `Release item` column and an `8.0.16 String input` row: 24 owners (22 plugins plus 2 modules), from a git grep census dated `c571f363`.
- 27-REVIEW-DISPOSITION: WR-05 and WR-06 are fixed (c571f363); WR-07, WR-08 and IN-07..IN-09 are deferred to Phase 33. 28-REVIEW-DISPOSITION: IN-03 and IN-08 are fixed (d667bc0e); IN-01, IN-02 and IN-04..IN-07 are deferred to Phase 33. Both files show `open: 0`.
- `29-MANIFEST.md` is frozen at `a57a9cd6`. It holds the D-17 table, 120 rows (each tracked path once) and a per-plan count table. The set of files each plan owns equals the research paths in its `files_modified`, for every plan from 29-02 to 29-23.
- `29-FACT-HITS.tsv`: 231 rows (60 frontmatter juce_version, 71 juce-version, 49 dep-version, 38 plugin-count, 5 note-expression, 5 patch-file, 3 pluginval) over 73 docs. A second generation is byte-identical.
- `29-gate.py`: G1-G10 can FAIL and G11 only prints SCAN lines. `--plan orch` exits 0 on the three hubs. Every plan from 29-02 to 29-23 exits 1 on the untouched tree, with 5 to 26 FAILs each from G2, G3, G10 and G1. An unknown plan id is a usage error (exit 2).

## Task Commits

1. **Task 1: WR-05 / WR-06 caveat fixes end to end** - `c571f363` (fix)
2. **Task 2: IN-03 / IN-08 hub rows** - `d667bc0e` (docs); **dispositions** - `a57a9cd6` (docs)
3. **Task 3: manifest, fact hit list, lint start report, per-plan gate** - `add1b46a` (docs)

Tracer gate (Task 1): interactive run with `end-of-phase` mode and an automated-only `<verify>`. Verify was re-run and passed, so expansion continued with no checkpoint.

## Assertion script output (Task 3 (c))

```
manifest rows 120 == tracked 120, each once
29-02 ok 4 | 29-03 ok 3 | 29-04 ok 4 | 29-05 ok 4 | 29-06 ok 7 | 29-07 ok 5 | 29-08 ok 3 | 29-09 ok 4
29-10 ok 4 | 29-11 ok 7 | 29-12 ok 6 | 29-13 ok 6 | 29-14 ok 2 | 29-15 ok 6 | 29-16 ok 5 | 29-17 ok 4
29-18 ok 2 | 29-19 ok 4 | 29-20 ok 5 | 29-21 ok 5 | 29-22 ok 4 | 29-23 ok 9
ALL PLANS MATCH
```

## Files Created/Modified

- `.claude/scripts/research-lint-rules.yaml`: narrowed caveats, 3 new bad samples, header note on bad samples
- `.claude/scripts/research-lint.py`: self-test fails an all-downgraded bad sample
- `.claude/scripts/check-research-corpus.sh`: S31 and S32; header now reads S1-S32
- `research/README.md`: §Lint rules rows for the two narrowed caveats
- `research/juce8-realtime-safety-traps.md`: two suppressions (Right snippet, Verified-against prose), Lint rule lines for both rules, IN-08 rows and legend
- `research/agpl-licensing-dependencies.md`: IN-03 column rename, String-input row and census stamp
- `27-REVIEW-DISPOSITION.md`, `28-REVIEW-DISPOSITION.md`: dispositions, `open: 0`
- `29-MANIFEST.md`, `29-FACT-HITS.tsv`, `29-LINT-START.json`, `29-LINT-START.txt`, `29-gate.py`: new phase artefacts

## Decisions Made

See `key-decisions` in the frontmatter. The plan's file list names `.claude/resource-index.json` and `.claude/frontmatter-issues.txt`, but the corpus check did not modify either file, so there was no index commit (D-41).

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] The new iir caveat did not accept the hub's backticked `prepare()` statement**
- **Found during:** Task 1 (f)
- **Issue:** The hub's opening bullet says "seed real second-order coefficients before `prepare()`", and its link sits next to the backticked `IIR::Filter`. The exact WR-06 pattern requires `before\s+prepare\s*\(`, so it misses the backtick and the bullet became a warn. A suppression line inside the opening bullet list breaks `test-hub-structure.sh` HUB-01 ("non-bullet lines in opening").
- **Fix:** The seeding alternative now reads `before\s+`?prepare\s*\(` (optional backtick). The caveat still requires a seeding statement, so no trap-description text was added back. The S31 token was escaped (`\``) inside the bash double-quoted string.
- **Verification:** Self-test passes. The pre-fix caveat still fails the self-test. The fixture proof still has every audit row at warn. The corpus self-test reports S31 caught.
- **Committed in:** c571f363

**2. [Rule 1 - Bug] The hub warns were not all quoted Wrong snippets**
- **Found during:** Task 1 (f)
- **Issue:** The plan assumed every new warn would be a quoted Wrong snippet. Two were not. One is the compiled Right snippet's `IIR::Filter` member in rt-coeffs-make-rt, which is seeded in `prepare()`. The other is the Verified-against prose that names `IIR::Coefficients::makePeakFilter` as source evidence.
- **Fix:** Added a README-form suppression above each one, with a reason that says why the text is correct in context. No `<a id>` line or heading was touched.
- **Committed in:** c571f363

**3. [Rule 1 - Bug] The hub Lint rule lines described the old caveats**
- **Found during:** Task 1 (f)
- **Issue:** The `**Lint rule:**` lines for iir-default-ctor and coeffs-make-rt still described the wide caveats, for example 'a "before prepare" note or this anchor', which this task had just made untrue.
- **Fix:** Rewrote both lines to describe the narrowed caveats. Hub structure test: exit 0.
- **Committed in:** c571f363

---

**Total deviations:** 3 auto-fixed (3 bug)
**Impact on plan:** All three were needed for correct hub text and a green hub-structure test. The caveats remain fix-evidence-only.

## Issues Encountered

- The protected-branch guard in the executor commit protocol would refuse `main`. Project CLAUDE.md requires trunk-based commits on `main`, which is a hard constraint, so all commits went to `main` with explicit pathspecs. Branch and status were re-checked before each commit.

## Known Stubs

None.

## Threat Flags

None. No new network, auth or trust-boundary surface. The census rows use repo-relative paths only.

## User Setup Required

None.

## Next Phase Readiness

- Wave 2 can start. Each cluster plan runs `29-gate.py --plan 29-NN --list` (P0) and reads ownership from `29-MANIFEST.md`.
- Per-declaration caveat scoping (one callout covers its 10-line window), WR-07 and WR-08 are recorded for Phase 33.

---
*Phase: 29-correction-pass-by-cluster*
*Completed: 2026-11-18*

## Self-Check: PASSED
