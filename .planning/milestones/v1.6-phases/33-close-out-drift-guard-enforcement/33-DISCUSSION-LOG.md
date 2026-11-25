# Phase 33: Close-Out & Drift-Guard Enforcement - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-11-22
**Phase:** 33-close-out-drift-guard-enforcement
**Areas discussed:** Plugin coverage gaps, What 'strict' means, Coverage-audit shape, Backlog scope

---

## Plugin coverage gaps

| Question | Options | Selected |
|---|---|---|
| Bitrot/Emulator mapping | New lo-fi doc · Map via hubs · Allowlisted exceptions | New lo-fi doc |
| simpleReverb/simpleDrumMachine | Yes, after verifying · Frontmatter only | Yes, after verifying |
| Count (49 vs 50) | Derive live · Pin at 49/50 | Derive live |
| What counts as coverage | `plugins:` only · `plugins:` + promoted_from | `plugins:` only |

## What 'strict' means

| Question | Options | Selected |
|---|---|---|
| Fail on | Errors + pattern warnings · Errors only · Everything | Errors + pattern warnings |
| 17 oversampler hits | Triage each · Suppress with reasons | Triage each |
| Enforcement | Corpus check + hook · Corpus check only | Corpus check + hook |
| Scope | Touched since baseline · All docs | Touched since baseline |

## Coverage-audit shape

| Question | Options | Selected |
|---|---|---|
| Generated sections (multi) | Plugin→docs · promoted_from reverse · Domain×status · Doc→plugins inverse | All four |
| Old 2026-03 content | Replace, link history · Keep as appendix | Replace, link history |
| Status | current + generated stamp · snapshot | current + generated stamp |
| --check | Both (hand edits + drift) · Hand edits only | Both |

**Notes:** Claude flagged that a HEAD sha in the stamp conflicts with the regenerate-and-diff `--check`. Recorded as D-13: the stamp is derived from the last commit that touched the inputs, or the stamp line is excluded from the diff; the planner chooses.

## Backlog scope

| Question | Options | Selected |
|---|---|---|
| Link requests | Apply all, re-verify each · Apply 30–32 only | Apply all, re-verify each |
| 11 deferred review findings | Fix those blocking strict · Fix all · Carry all forward | Fix those blocking strict |
| External drift | Fix memory, flag CLAUDE.md · Fix both · EDGE-02 only | Fix memory, flag CLAUDE.md |
| Order | Content → status → strict → audit → EDGE → registry · Tooling first | Content first |

## Claude's Discretion

Lo-fi doc name and sections; fence marker syntax; strict-flag representation in the rules YAML; wave split within the D-18 order.

## Deferred Ideas

Freshness verification of the 60 warned docs; CLAUDE.md edits (to the user); non-blocking review findings; Phase 28 plugin defects (`/improve`).
