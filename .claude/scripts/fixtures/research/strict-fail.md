---
title: "Strict lint fixture: one latency-override error"
created: 2026-11-23
domain: dsp
type: reference
keywords:
  - lint-fixture
  - strict-mode
  - negative-control
summary: "Strict negative fixture for research-lint. Its frontmatter is valid and fresh, and its body holds exactly one latency-override error, so --strict must exit 2 on it and on nothing else in it."
last_verified: 2026-11-23
juce_version: "8.0.15"
stages: [2]
agents: [dsp]
status: current
---

# Strict lint fixture: one latency-override error

## Purpose

This is the negative fixture for `check-research-corpus.sh` CHECK 15 and the strict hook. Expected strict findings, exactly one: latency-override (error, strict) on the override line in the fence below, so `research-lint.py --strict` exits 2. Remove that line and the doc passes strict, which proves the fixture fails on its body and not on its frontmatter.

## Claims

```cpp
int getLatencySamples() const override { return 64; }
```
