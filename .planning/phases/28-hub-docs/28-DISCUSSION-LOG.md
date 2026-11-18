# Phase 28: Hub Docs - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-11-18
**Phase:** 28-hub-docs
**Areas discussed:** RT entry shape + proof, Per-plugin open/fixed matrix, Licensing hub reach, Host hub breadth

**How this session went:** the four gray areas were presented as a multi-select. The user replied in free text: "you answer the questions thoughtfully yourself, I go with your recs". No per-question prompts followed. Every selection below is Claude's recommendation, accepted wholesale by that one reply.

---

## RT entry shape + proof

| Option | Description | Selected |
|--------|-------------|----------|
| 8 entries, latency entry carries a `####` sub-entry for the second anchor | Matches SC1's "8 entries" and places all 9 reserved anchors | ✓ |
| 9 flat entries, one per reserved anchor | Simpler, but contradicts SC1's count | fallback only |
| Add a lint rule for the SmoothedValue NaN trap | Gives every entry a regex, but the trap is not pattern-detectable and the Phase 27 baseline would shift | |
| No new rule; entry says "none (not pattern-detectable)" | Keeps the baseline pinned | ✓ |
| Paste each rule's regex into its entry | Literal reading of "lint regex"; drifts from the YAML and can trip the pattern rules | |
| Name the rule id + severity, regex stays in the YAML | One source for the pattern | ✓ |
| "Right" code as illustrative only | Cheapest | |
| "Right" code compiled against 8.0.15 in a scratch tree, plus a pointer to shipped code where one exists | PITFALLS.md Pitfall 1; the hub is what ~70 spokes link to | ✓ |

**User's choice:** delegated to Claude's recommendation.
**Notes:** the "Wrong" `getLatencySamples()` override is compiled too, expecting failure, as the harness's negative control.

---

## Per-plugin open/fixed matrix

| Option | Description | Selected |
|--------|-------------|----------|
| All 49 plugins × 8 traps | Complete, but mostly empty and long | |
| Only plugins and modules where the pattern occurs at HEAD | Short, readable in an `/improve` session | ✓ |
| Status from memory | Fast; memory may be stale | |
| Status re-grepped from source at HEAD, reconciled with memory, shipped code wins | Pitfall 2 | ✓ |
| Newly found opens: write to memory from the hub agents | Sub-agents writing the user's memory | |
| Newly found opens: matrix + one list in the plan SUMMARY for `/improve` | No plugin edits, no memory writes | ✓ |

**User's choice:** delegated to Claude's recommendation.
**Notes:** each matrix carries an "as of `<sha>` (`<date>`)" stamp; `fixed` needs the fix visible in source.

---

## Licensing hub reach

| Option | Description | Selected |
|--------|-------------|----------|
| List only what the repo links today | Verifiable, but leaves FIX-03 spokes without a target for Essentia / IEM | |
| Two tables: "Linked today" (from repo) and "Usable under AGPL, not linked" | Covers SC2's "Essentia/IEM as now usable" | ✓ |
| Compatibility stated as fact | Reads cleanly; a wrong legal claim in a public repo | |
| One disclaimer line + every judgment prefixed "Project position:" | PITFALLS.md §Security Mistakes | ✓ |
| Append a `lic-` anchor for DRM / activation | New legal surface | |
| Cover what the position rules out inside the existing anchors | No appended anchors | ✓ |
| JUCE 8.0.16/17: recommend a bump | Outside the milestone | |
| JUCE 8.0.16/17: facts, exposure, status deferred, owner, revisit triggers, no recommendation | Matches SC2 | ✓ |

**User's choice:** delegated to Claude's recommendation.
**Notes:** the existing `/add-licensing` workflow is to be described as it is at HEAD; any conflict with the AGPL position is reported to the user, not resolved in the hub.

---

## Host hub breadth

| Option | Description | Selected |
|--------|-------------|----------|
| Only the 8 reserved entries | Smallest | |
| 8 reserved + 3 appended (`host-logic-au-io-config-cache`, `host-au-variant-shadowing`, `host-dorico-playback-template`), other slugs as a one-line "Related traps" list | Covers the `critical_*` host memory without turning into a dump | ✓ |
| Append everything in the ~14 host memory files | Duplicates memory | |
| Full host × format matrix including untested hosts | Would assert untested behaviour | |
| One summary table of where each quirk was observed; untested hosts read "not tested" | Honest about coverage | ✓ |
| Leave 27-REVIEW IN-06 for Phase 33 | Defers a small fix | |
| Fold IN-06 in, plus a check that every reserved anchor exists once in its hub file | SC1 is otherwise not machine-enforced | ✓ |

**User's choice:** delegated to Claude's recommendation.
**Notes:** the Dorico-as-AU microtonal question stays open and `[UNVERIFIED]`; no hands-on host testing this phase.

---

## Claude's Discretion

All four areas were delegated (see above). Left open inside them: heading wording and entry order, frontmatter `keywords` / `stages` / `agents` / `plugins`, the scratch harness layout, the per-trap `git grep` tokens, further "Related traps" slugs, and whether the anchor-existence check is a new CHECK or part of CHECK 11.

## Deferred Ideas

- EDGE-01 pointer line in `juce8-critical-patterns.md`: Phase 33.
- A lint rule for the SmoothedValue NaN trap.
- Keeping the per-plugin matrices current by tooling: Phase 33 coverage audit.
- Writing newly found open defects to memory: Phase 33 or the fixing `/improve` session.
- Fixing open defects in plugin source: `/improve`, outside v1.6.
- Applying JUCE 8.0.16 / 8.0.17: maintainer decision, outside v1.6.
- Dorico-as-AU experiment; Reaper / Ableton / Pro Tools coverage.
- Todos reviewed and not folded: NSIS installer, repo cleanup, secrets-free CI workflow.
