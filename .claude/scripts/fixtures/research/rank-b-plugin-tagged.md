---
title: "Ranking fixture B: plugin-tagged"
created: 2026-01-01
domain: dsp
type: reference
keywords:
  - ranking-fixture
  - discovery
  - plugin-tagged
summary: "Discovery-ranking fixture with status current, tagged O-ParametricEQ. A full match plus the +0.3 plugin boost scores 1.05, primary."
last_verified: 2026-01-01
stages: [2]
agents: [dsp]
status: current
plugins: [O-ParametricEQ]
---

# Ranking fixture B: plugin-tagged

## Purpose

This is a discovery-ranking fixture for check-research-corpus.sh CHECK 9. It is never indexed from the real tree. With `--plugin O-ParametricEQ` its expected rank is #1 at 1.05 (primary), because the +0.3 plugin boost lifts it above its untagged twin, fixture A.
