---
title: "Ranking fixture C: needs-fix"
created: 2026-01-01
domain: dsp
type: reference
keywords:
  - ranking-fixture
  - discovery
  - needs-fix
summary: "Discovery-ranking fixture with status needs-fix, tagged O-ParametricEQ. It would score 1.05 and rank first, but must be excluded."
last_verified: 2026-01-01
stages: [2]
agents: [dsp]
status: needs-fix
plugins: [O-ParametricEQ]
---

# Ranking fixture C: needs-fix

## Purpose

This is a discovery-ranking fixture for check-research-corpus.sh CHECK 9. It is never indexed from the real tree. Its expected rank is none: with `--plugin O-ParametricEQ` it would score 1.05 and rank first, so its absence proves the needs-fix exclusion runs before scoring.
