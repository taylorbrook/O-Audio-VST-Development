# Phase 27: Corpus Contract & Lint Baseline - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-11-17
**Phase:** 27-corpus-contract-lint-baseline
**Areas discussed:** Suppression + rule/anchor IDs, Banner + callout markup, Staleness threshold, Phase 26 open findings

---

## Suppression + rule/anchor IDs

### Suppression spelling

| Option | Description | Selected |
|--------|-------------|----------|
| `reason="…"` | `<!-- research-lint: allow iir-default-ctor reason="quoted anti-pattern" -->`; quoted reason is unambiguous to parse | ✓ |
| Em-dash separator | `<!-- research-lint: allow iir-default-ctor — quoted anti-pattern -->`; natural to read, dash lookalikes fail silently | |
| Colon form | `<!-- lint-allow: iir-default-ctor: quoted anti-pattern -->`; shortest, colon in reason is ambiguous | |

**User's choice:** `reason="…"` (recommended)

### Suppression scope

| Option | Description | Selected |
|--------|-------------|----------|
| Next line or next fence | Covers the next line, or the whole fenced block if the next line opens one | ✓ |
| Next fence only | Only code fences can be suppressed | |
| Strictly next line | One comment per offending line | |

**User's choice:** Next line or next fence (recommended)

### ID style

| Option | Description | Selected |
|--------|-------------|----------|
| Semantic slugs | Rule `iir-default-ctor`, anchor `#rt-iir-default-ctor` | ✓ |
| Numbered IDs | `RT-03`, `LIC-01`, `HOST-02` | |
| Both | Rule slug plus numbered hub label, mapped in the rules YAML | |

**User's choice:** Semantic slugs (recommended)

### Anchor mechanism

| Option | Description | Selected |
|--------|-------------|----------|
| Explicit `<a id>` | `<a id="rt-iir-default-ctor"></a>` above the heading | ✓ |
| GitHub auto-slug | Link to the slug derived from heading text | |
| Kramdown `{#id}` | As sketched in ARCHITECTURE.md; not rendered by GitHub | |

**User's choice:** Explicit `<a id>` (recommended)

---

## Banner + callout markup

### Banner form

| Option | Description | Selected |
|--------|-------------|----------|
| Plain blockquote | `> **Status: Stale** — … See [As built](#as-built).` | ✓ |
| GitHub alert | `> [!WARNING]` + status line | |
| Alert type per status | `[!CAUTION]` / `[!WARNING]` / `[!NOTE]` by status | |

**User's choice:** Plain blockquote (recommended)

### Banner size

| Option | Description | Selected |
|--------|-------------|----------|
| One line + pointer | Status word, one-sentence reason, link to `superseded_by` or `## As Built` | ✓ |
| Up to 3 lines | Status + reason, what to trust, as-of date | |
| Full as-built summary | Whole as-built note in the banner | |

**User's choice:** One line + pointer (recommended)

### Corrected callout

| Option | Description | Selected |
|--------|-------------|----------|
| Callout above fixed code | `> **Corrected <date>** — …`; wrong code removed | ✓ |
| Keep wrong/right pair | ❌ snippet next to ✅ fix, each pair suppressed | |
| Fix + changelog section | Silent fix, `## Corrections` list at the bottom | |

**User's choice:** Callout above fixed code (recommended)

### Memory citation

| Option | Description | Selected |
|--------|-------------|----------|
| Inline `memory:` tag | ``(memory: `slug`)`` next to the claim | ✓ |
| Sources section | `## Sources` list at the bottom | |
| Both | Inline tag plus Sources roll-up | |

**User's choice:** Inline `memory:` tag (recommended)

---

## Staleness threshold

### Age limit

| Option | Description | Selected |
|--------|-------------|----------|
| 180 days | STACK/SUMMARY recommendation; version drift is the main signal | ✓ |
| 90 days | Matches existing `inject-context.py` / `verify-freshness.py` | |
| 365 days | Only catches abandoned docs | |

**User's choice:** 180 days (recommended)

### Unstamped docs

| Option | Description | Selected |
|--------|-------------|----------|
| Own warn rule | Separate `never-verified` warning counted in the baseline | ✓ |
| Info only | Listed, not counted | |
| Silent until Phase 33 | Staleness fires only on docs carrying the fields | |

**User's choice:** Own warn rule (recommended)

---

## Phase 26 open findings

| Option | Description | Selected |
|--------|-------------|----------|
| Two criticals | Fix CR-04 and CR-02 in a leading plan; other 13 stay open | ✓ |
| Criticals + WR-07 | Also add the validator pre-flight | |
| None in Phase 27 | Handle separately or at Phase 33 | |

**User's choice:** Two criticals (recommended)

---

## Claude's Discretion

- File locations for the lint script and rules YAML (roadmap: `.claude/scripts/`)
- Severity, `requires_nearby` windows and regexes per rule (STACK.md seed table)
- Which seed rules beyond the SC2–SC4 floor ship in this phase
- Baseline report location and format under `.planning/`
- Which statuses the staleness rules apply to
- How the citation checker locates the memory directory
- Output line format and message wording
- Hub prefixes for licensing and host-quirks anchors

## Deferred Ideas

- Remaining 13 open Phase 26 review findings (incl. WR-07): Phase 33 or `/gsd-code-review 26 --fix`
- Strict lint / required `status`: Phase 33
- Coverage-audit generator: Phase 33
- Research-lint CI job: FUT-CI
- GitHub alert styling for banners: not adopted

## Todo matches

The three keyword matches (NSIS installer, secrets-free CI workflow, repo cleanup) were reviewed and not folded in Phase 26 on the same day. They were carried as reviewed-not-folded without re-asking.
