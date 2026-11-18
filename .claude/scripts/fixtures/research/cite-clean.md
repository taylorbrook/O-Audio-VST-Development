---
title: "Citation fixture: clean citations"
created: 2026-11-17
domain: dsp
type: reference
keywords:
  - lint-fixture
  - citation
  - clean-control
summary: "Clean control for the research-lint citation checks. It cites an existing repo path, a memory slug present in the fixture memory directory and the pinned umappp version."
last_verified: 2026-11-17
juce_version: "8.0.15"
stages: [2]
agents: [dsp]
status: current
---

# Citation fixture: clean citations

## Purpose

This is the SC3 clean control for check-research-corpus.sh. Run it with `--memory-dir .claude/scripts/fixtures/lint-memory`. Expected findings: zero, from every rule.

## Claims

The frontmatter parser lives in `.claude/scripts/research_frontmatter.py`.

A default-constructed IIR filter is first-order (memory: `critical_iir_filter_default_ctor_is_first_order`).

The embedding uses umappp 3.3.2 for the layout.
