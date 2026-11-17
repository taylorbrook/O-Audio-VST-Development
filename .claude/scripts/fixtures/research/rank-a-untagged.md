---
title: "Ranking fixture A: untagged"
created: 2026-01-01
domain: dsp
type: reference
keywords:
  - ranking-fixture
  - discovery
  - untagged
summary: "Discovery-ranking fixture with status current and no plugins list. A full stage and role match scoring 0.75, primary."
last_verified: 2026-01-01
stages: [2]
agents: [dsp]
status: current
---

# Ranking fixture A: untagged

## Purpose

This is a discovery-ranking fixture for check-research-corpus.sh CHECK 9. It is never indexed from the real tree. With the plugin query its expected rank is #2 at 0.75 (primary): it is the otherwise-identical twin of fixture B, minus the plugin tag, so it must rank below B even though its path sorts first.
