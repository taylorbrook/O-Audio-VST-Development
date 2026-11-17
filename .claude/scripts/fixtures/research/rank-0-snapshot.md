---
title: "Ranking fixture 0: snapshot"
created: 2026-03-15
domain: dsp
type: reference
keywords:
  - ranking-fixture
  - discovery
  - snapshot
summary: "Discovery-ranking fixture with status snapshot. A full stage and role match that the x0.5 demotion drops to 0.375, supplementary."
last_verified: 2026-01-01
stages: [2]
agents: [dsp]
status: snapshot
---

# Ranking fixture 0: snapshot

## Purpose

This is a discovery-ranking fixture for check-research-corpus.sh CHECK 9. It is never indexed from the real tree. With `--plugin O-ParametricEQ` its expected rank is #3 at 0.375 (supplementary), because the snapshot demotion halves a full 0.75 match even though its path sorts first.
