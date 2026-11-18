---
title: "Citation fixture: bad citations"
created: 2026-11-17
domain: dsp
type: reference
keywords:
  - lint-fixture
  - citation
  - memory-slug
summary: "Citation fixture for research-lint. It cites a memory slug that is absent from the fixture memory directory; every other citation in it resolves or is checked by a later rule."
last_verified: 2026-11-17
juce_version: "8.0.15"
stages: [2]
agents: [dsp]
status: current
---

# Citation fixture: bad citations

## Purpose

This is the SC3 fixture for check-research-corpus.sh. Run it with `--memory-dir .claude/scripts/fixtures/lint-memory`. Expected findings: one memory-slug-missing at the claim citing a slug that does not exist. With an absent memory directory the memory check is skipped silently.

## Claims

A default-constructed IIR filter is first-order (memory: `critical_iir_filter_default_ctor_is_first_order`).

A sweep probe needs a ramped gain (memory: `pattern_this_slug_does_not_exist`).
