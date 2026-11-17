---
title: "Ranking fixture D: superseded"
created: 2026-01-01
domain: dsp
type: reference
keywords:
  - ranking-fixture
  - discovery
  - superseded
summary: "Discovery-ranking fixture with status superseded, tagged O-ParametricEQ. It would score 1.05 and rank first, but must be excluded."
last_verified: 2026-01-01
stages: [2]
agents: [dsp]
status: superseded
superseded_by: [research/rank-a-untagged.md]
plugins: [O-ParametricEQ]
---

# Ranking fixture D: superseded

## Purpose

This is a discovery-ranking fixture for check-research-corpus.sh CHECK 9. It is never indexed from the real tree. Its expected rank is none: with `--plugin O-ParametricEQ` it would score 1.05 and rank first, so its absence proves the superseded exclusion runs before scoring.
