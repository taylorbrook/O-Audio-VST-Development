---
title: "Staleness fixture: never verified"
created: 2026-11-17
domain: dsp
type: reference
keywords:
  - lint-fixture
  - staleness
  - never-verified
summary: "Staleness fixture for research-lint. It names the pinned JUCE version but carries no last_verified stamp, so it has never been verified."
juce_version: "8.0.15"
stages: [2]
agents: [dsp]
status: current
---

# Staleness fixture: never verified

## Purpose

This is the D-11 never-verified fixture for check-research-corpus.sh. Run it with `--today 2026-11-17`. Expected findings, exactly one: never-verified at line 1, naming the missing last_verified field. The juce_version is the pin and there is no date to age, so the other staleness rules stay quiet.

## Claims

Nobody has verified this doc; the lint reports it rather than reading it as fresh.
