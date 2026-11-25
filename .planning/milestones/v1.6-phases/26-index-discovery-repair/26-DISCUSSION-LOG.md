# Phase 26: Index & Discovery Repair - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-11-17
**Phase:** 26-index-discovery-repair
**Areas discussed:** Status vocabulary, 22 docs fail validator, Ranking tuning, Injection output

---

## Status vocabulary

| Option | Description | Selected |
|--------|-------------|----------|
| Union of both | current, needs-fix, as-built-noted, plan-unbuilt, stale, historical, snapshot, superseded | ✓ |
| REQUIREMENTS set only | current, needs-fix, stale, historical, snapshot, superseded | |
| Minimal + reason field | current, needs-fix, stale, superseded; nuance in stale_reason | |

| Option | Description | Selected |
|--------|-------------|----------|
| Exclude 2, demote 4 | Exclude needs-fix/superseded; demote stale/historical/snapshot/plan-unbuilt; as-built-noted = current | ✓ |
| Also demote as-built-noted | as-built-noted demoted too | |
| Also exclude plan-unbuilt | Never-built plans never reach agents | |

| Option | Description | Selected |
|--------|-------------|----------|
| Treat as current | Missing status = current until Phase 33 | ✓ |
| Treat as stale | Missing status demoted | |

## 22 docs fail validator

| Option | Description | Selected |
|--------|-------------|----------|
| Frozen baseline allowlist | Fail on new failures and on listed docs that now pass | ✓ |
| Fix all 22 now | Pulls Phase 29 work forward | |
| Fix 2, allowlist 20 | Explicit roadmap-named fixes only | |

**Notes:** SC3 still requires fixing i18n-zh-hans-localization and O-Contrabass-bass-waveguide-stability, so those two are fixed and the rest are allowlisted.

## Ranking tuning

| Option | Description | Selected |
|--------|-------------|----------|
| +0.3 additive | Research recommendation | ✓ |
| +0.5 additive | Always top tier | |
| Tiebreak only | No score change | |

| Option | Description | Selected |
|--------|-------------|----------|
| ×0.5 | Halve score | ✓ |
| ×0.75 | Gentler | |

| Option | Description | Selected |
|--------|-------------|----------|
| last_verified desc, then path | Rewards verification | ✓ |
| Hub priority, last_verified, path | Needs hub flag now | |
| created desc, then path | Existing field | |

## Injection output

| Option | Description | Selected |
|--------|-------------|----------|
| Yes, tag non-current | Bracket tags on primary + supplementary | ✓ |
| No tags in Phase 26 | Defer to Phase 29 | |

| Option | Description | Selected |
|--------|-------------|----------|
| rc 0, loud stderr | Graceful; corpus check catches it | ✓ |
| Non-zero exit | Could block 10 call sites | |
| Per-doc skip | Skip bad doc, inject rest | |

| Option | Description | Selected |
|--------|-------------|----------|
| .claude/scripts/check-research-corpus.sh | Next to tooling; fixtures in .claude/scripts/fixtures/research/ | ✓ |
| Python script | check-research-corpus.py | |
| You decide | | |

## Claude's Discretion

- Allowlist file location/format; per-doc skip inside injection; plugin-name normalization; stderr wording and SNAPSHOT date source; index-write short-circuit.

## Deferred Ideas

- Hub-priority ranking flag (Phase 28); status required + allowlist emptied (Phase 33); juce_version-based staleness tags (Phase 27/33).
- Todos reviewed and not folded: NSIS installer, repo cleanup, secrets-free CI workflow.
