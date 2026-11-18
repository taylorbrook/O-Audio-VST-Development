---
title: "Staleness fixture: old verification date"
created: 2026-11-17
domain: dsp
type: reference
keywords:
  - lint-fixture
  - staleness
  - age
summary: "Staleness fixture for research-lint. It was verified against the pinned JUCE version, but 320 days before the fixture run date, past the 180-day threshold."
last_verified: 2026-01-01
juce_version: "8.0.15"
stages: [2]
agents: [dsp]
status: current
---

# Staleness fixture: old verification date

## Purpose

This is the SC4 age-staleness fixture for check-research-corpus.sh (D-10). Run it with `--today 2026-11-17`. Expected findings, exactly one: age-stale at the frontmatter last_verified line (320 days, threshold 180). With `--today 2026-06-30` (exactly 180 days) there is none; with `--today 2026-07-01` (181 days) there is one. The juce_version is the pin, so the version rule stays quiet.

## Claims

The JUCE version it was checked against is current; only the verification date is old.
