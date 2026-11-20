# Phase 30: Promoted Plugin Research - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-11-19
**Phase:** 30-promoted-plugin-research
**Areas discussed:** Provenance pin, Doc shape and status, Nielsen citation, Granular family split

All four areas were presented in one multi-select question. The user answered "go with your recomendations" and did not pick between options. The tables below record the alternatives Claude weighed and the one it chose on the user's behalf.

---

## Provenance pin

| Option | Description | Selected |
|--------|-------------|----------|
| One phase pin, single primary path | Every source read at one commit recorded by Plan 01; `promoted_from` names the primary file; other sources in a `## Sources` table | ✓ |
| Per-file last-touching commit | Each doc pins the last commit that touched its primary source | |
| `promoted_from` as a list | Schema change so multi-source docs list every file | |

**User's choice:** Delegated to Claude.
**Notes:** The schema allows one string. A list would need a schema bump and generator change for two of seven docs. A single pin also protects against other sessions editing `plugins/` during the phase. A machine check for `git cat-file -e` was added because nothing verifies the field today.

---

## Doc shape and status

| Option | Description | Selected |
|--------|-------------|----------|
| Technique-first, `current`, plugin names only in Sources and As Built | Fixed section skeleton, key-numbers table with a Kind column, claim-check before stamping | ✓ |
| As-built report per plugin | Doc organised around the plugin and its version history | |
| `as-built-noted` status with a banner | Treat the promoted doc as a design doc with drift | |

**User's choice:** Delegated to Claude.
**Notes:** The requirement says "plugin-agnostic". `as-built-noted` means the body differs from what shipped, which is the opposite of these docs. PROM-06 and PROM-07 are about named things, so the no-plugin-names rule is relaxed for them.

---

## Nielsen citation

| Option | Description | Selected |
|--------|-------------|----------|
| Cite from the DAFx archive; DOI if one exists, else archive URL + "none assigned" | Writer does not open the untracked text; overlap check runs locally | ✓ |
| Block the phase until a DOI is found | Treat SC3's "DOI" literally | |
| Let the writer read the untracked paper text | Higher fidelity, higher copy risk | |

**User's choice:** Delegated to Claude.
**Notes:** A web search on 2026-11-19 found the archive entry and PDF but no DOI; DAFx papers may not carry one. The archive entry's title ("Keyframe Audio via Extrema Sampling") differs from the title cited in `research/granular-synthesis-2026-update.md` ("Keyframe Time Stretching via Extrema Sampling"); to be confirmed at execution time.

---

## Granular family split

| Option | Description | Selected |
|--------|-------------|----------|
| Reader technique in PROM-02, module and adoption in PROM-06, PROM-07 DSP-only | One plan per doc in a single parallel wave; sibling links applied by the orchestrator | ✓ |
| Fold the reader into the grain-engine doc | Fewer docs, but PROM-02 is its own requirement | |
| Serial waves so sibling links can be written by the doc agents | PROM-02 → PROM-06 → PROM-07 in order | |
| Split PROM-07 into two docs (effect, instrument) | Easier to fit the line budget, but PROM-07 is one doc | |

**User's choice:** Delegated to Claude.
**Notes:** Scout found 8 plugins linking `grain-engine` at HEAD with different header subsets, contradicting the "ReverseDelay only" line in FEATURES.md. Both Granulator plugins are untagged and O-GranulatorInstrument is in flight elsewhere, so the doc reads only at the pin and says "installed, not published".

---

## Claude's Discretion

- All four areas (delegated wholesale).
- Within them: heading wording, key-number selection, CHECK numbering, overlap-check threshold details, wave-2 concurrency cap, sibling link choices.

## Deferred Ideas

- See-also links into existing docs (Phase 33).
- Possible paper-title fix in `granular-synthesis-2026-update.md` (Phase 33 link-request row).
- `promoted_from` as a list.
- Promoting further plugin-local research (O-ParametricEQ dynamic EQ, FUT-DEQ).
- Three keyword-matched todos reviewed and not folded (NSIS installer, repo cleanup, secrets-free CI).
