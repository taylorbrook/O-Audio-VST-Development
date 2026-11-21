# Phase 32: Infrastructure Docs - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-11-21
**Phase:** 32-infrastructure-docs
**Areas discussed:** File names + skeleton, Test-gate map breadth, JUCE 9/CLAP depth, Accessibility stub form

---

## Area selection

| Option | Recommendation presented | Selected |
|--------|--------------------------|----------|
| File names + skeleton | Six fixed names; rule-bullet preamble; `## Sources` first; As Built only for INFRA-03/04 | ✓ (rec) |
| Test-gate map breadth | One row per slug (~66) across 3 testing sub-indexes, grouped by gate type, with an Enforced-by column | ✓ (rec) |
| JUCE 9/CLAP depth | Suite-level grep-sized cost table; CLAP native vs clap-juce-extensions; verdict no migration + revisit triggers | ✓ (rec) |
| Accessibility stub form | `status: current` + Stub callout; static aria census + JUCE WebBrowserComponent a11y path; written probe protocol | ✓ (rec) |

**User's choice:** "YOUR RECS FOR ALL". All four areas were delegated, and Claude's recommendations were accepted wholesale.
**Notes:** Same delegation pattern as Phases 28–31. No per-question turns were held. Claude filled the remaining details (D-05..D-30) from the recommendations, the scout and the carried-forward 28/31 decisions.

## Claude's Discretion

Heading wording, preamble bullets, frontmatter keywords/stages/agents/plugins, INFRA-02 group boundaries, external source choice for INFRA-05/06, census token set, wave-2 plan batching.

## Deferred Ideas

AT probe execution and ARIA fixes; JUCE 9/CLAP prototype; 8.0.16/8.0.17 bump; back-links (Phase 33); `<CustomState>` consumer fixes (`/improve`). Three todos were reviewed and not folded (NSIS, secrets-free test CI, repo cleanup).
