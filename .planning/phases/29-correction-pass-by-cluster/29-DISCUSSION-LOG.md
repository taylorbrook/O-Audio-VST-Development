# Phase 29: Correction Pass by Cluster - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-11-18
**Phase:** 29-correction-pass-by-cluster
**Areas discussed:** Code-fix proof + lint survivors, 'Current' docs + stamps, Status mapping + As Built, Missing traps + carry-overs

---

## Area selection

Four gray areas were offered in one multi-select question.

**User's choice:** "I'll go with all your recs" (free text).
**Notes:** The user delegated every area, as in Phase 28. No per-option picks were made. Each table below lists the options Claude weighed and the one it recommended; the ✓ marks Claude's recommendation, not a user selection.

---

## Code-fix proof + lint survivors

| Option | Description | Selected |
|--------|-------------|----------|
| Fix ladder: in-place first, pointer for structural fixes, new code last | Keeps each doc's example readable; uses shipped code where the fix is a different class | ✓ |
| Always replace with a pointer to shipped code | Least new code, but strips working examples from teaching docs | |
| Always rewrite and compile a full new snippet | Most proof, most new code to get wrong | |

| Option | Description | Selected |
|--------|-------------|----------|
| Disposition every error and warn pattern finding in every doc now | One pass per file; Phase 33 strict covers every touched doc | ✓ |
| Fix only the audit's 17 docs; leave other warns for Phase 33 | Smaller phase, but a second pass over the same files later | |
| Suppress survivors outside the 17 | Hides real traps in docs that are still injected | |

**User's choice:** Delegated.
**Notes:** Compile record goes in the plan SUMMARY; the callout keeps the README form. A zero is trusted only after an independent grep.

---

## 'Current' docs + stamps

| Option | Description | Selected |
|--------|-------------|----------|
| Bounded claim-check on every doc before `current` + stamp | Code fences, JUCE symbols, repo facts and plugin claims checked; theory not re-derived | ✓ |
| Frontmatter only for the ~30 skimmed docs | Fast, but asserts `current` on unread docs | |
| Full line-by-line re-research of all "current" docs | Highest confidence, several times the effort | |

| Option | Description | Selected |
|--------|-------------|----------|
| Stamp only docs that passed the claim-check; accept true staleness warnings | Honest drift signal; Phase 33 decides strict handling | ✓ |
| Stamp every touched doc | Clears warnings, repeats the blind-stamp defect (Z5) | |

**User's choice:** Delegated.
**Notes:** A corrected `needs-fix` doc is claim-checked in the same pass and never stays `needs-fix`. `created` for docs without frontmatter is the first-commit date.

---

## Status mapping + As Built

| Option | Description | Selected |
|--------|-------------|----------|
| Rule table; any shipped concept → `as-built-noted`; per-concept status in the As Built table | One status per file, reviewed once in the Plan 01 manifest | ✓ |
| Majority rule (mostly unbuilt → `plan-unbuilt`) | Demotes docs that hold the one as-built row agents need | |
| User assigns each doc's status by hand | Most control, about 40 decisions | |

| Option | Description | Selected |
|--------|-------------|----------|
| Lean As Built table, 10–40 lines, heading exactly `## As Built` | Matches the README banner pointer; cheap per doc | ✓ |
| Full seven-field FEATURES.md section with dated heading | Richer, but changes the anchor and triples the effort | |

| Option | Description | Selected |
|--------|-------------|----------|
| Supersede the microtonality database; map sections; See-also lines for "only here" content | No content moved or lost; body untouched | ✓ |
| Move unique sections into the sibling docs first | Keeps content discoverable directly, but rewrites three docs | |
| Banner only, no uniqueness check | Unique content silently leaves discovery | |

**User's choice:** Delegated.
**Notes:** `framework-updates-2026-07` is `historical`, not `superseded`, because nothing replaces it. Snapshot docs get a minimal As Built so the banner pointer is uniform.

---

## Missing traps + carry-overs

| Option | Description | Selected |
|--------|-------------|----------|
| Pointer line where a hub anchor exists; short written entry where none does | No hub content copied; WebView traps live in the existing WebView doc | ✓ |
| Create a WebView hub with reserved anchors | Cleaner linking, but a new doc and new anchors are outside this phase | |
| Pointer lines to memory slugs only | Memory is private per machine; the public doc would say nothing | |

| Option | Description | Selected |
|--------|-------------|----------|
| Plan 01 fixes 27 WR-05 / WR-06 and 28 IN-03 / IN-08; the rest go to Phase 33 | Fixes only the findings that can falsify this phase's gate or that spokes link to | ✓ |
| Fix all 15 open findings first | Cleaner ledger, delays the clusters for findings that do not affect them | |
| Fix none; run `/gsd-code-review --fix` separately | Leaves the caveat-downgrade risk live during the pass | |

**User's choice:** Delegated.
**Notes:** Cluster plans gate on per-file checks, not the full corpus check, because CHECK 1 needs the shared validator baseline to shrink first.

---

## Claude's Discretion

- All four areas (delegated wholesale).
- Within the decisions: cluster membership of borderline docs, cluster splits, status for docs the rule table does not cover, harness layout, token list, banner and summary wording, frontmatter values, lint-baseline re-recording, the `coverage-audit.md` edit.

## Deferred Ideas

- How Phase 33 strict lint treats honest staleness warnings on bannered non-current docs.
- A WebView hub with reserved anchors.
- Remaining Phase 27 / 28 review findings.
- Moving unique content out of the microtonality database.
- Market refresh (FUT-MKT); plugin defects for `/improve`; memory corrections (EDGE-02); project `CLAUDE.md` drift.
