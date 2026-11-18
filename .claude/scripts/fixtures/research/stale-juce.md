---
title: "Staleness fixture: old JUCE version"
created: 2026-11-17
domain: dsp
type: reference
keywords:
  - lint-fixture
  - staleness
  - juce-version
summary: "Staleness fixture for research-lint. It was verified recently but against JUCE 8.0.4, which differs from the repo pin in .github/juce-version.txt."
last_verified: 2026-11-01
juce_version: "8.0.4"
stages: [2]
agents: [dsp]
status: current
---

# Staleness fixture: old JUCE version

## Purpose

This is the SC4 version-staleness fixture for check-research-corpus.sh. Run it with `--today 2026-11-17`. Expected findings, exactly one: juce-version-stale at the frontmatter juce_version line, naming 8.0.4 and the pin 8.0.15. The doc is 16 days old, so the age rule stays quiet.

## Claims

The verification date is recent; only the JUCE version it was checked against is out of date.
