---
title: "Lint fixture: suppression grammar"
created: 2026-11-17
domain: tooling
type: reference
keywords:
  - lint-fixture
  - research-lint
  - suppression
summary: "research-lint fixture for the D-01 suppression spelling and the D-02 suppression scope. Its findings are pinned line by line in lint-suppression.expected."
last_verified: 2026-11-17
juce_version: "8.0.15"
stages: [2]
agents: [research]
status: current
---

# Lint fixture: suppression grammar

## Purpose

This is a research-lint fixture for check-research-corpus.sh. It is never indexed from the real tree. Its findings, reduced to line, severity and rule id, must equal lint-suppression.expected exactly. Each section below is one D-01 or D-02 case. Sections J and K pin a line that hits two different rules (latency-int-cast and setlatency-outside-processor): two stacked suppressions, one per rule, both suppress it and neither is unused; with no suppression it gives two findings in rule-id order.

## A. Suppression before a fence covers the whole block

<!-- research-lint: allow latency-override reason="fixture: wrong-then-right pair" -->
```cpp
int getLatencySamples() const override;
int getLatencySamples() noexcept override;
```
After the fence, not covered: getLatencySamples() const override.

## B. Suppression before a plain line covers that line only

<!-- research-lint: allow latency-override reason="fixture: quoted in prose" -->
Two hits, one suppressed finding: getLatencySamples() override and getLatencySamples() const override.
Not covered, two hits, one finding: getLatencySamples() override and getLatencySamples() const override.

## C. Suppression with no reason

<!-- research-lint: allow latency-override -->
Not honoured: getLatencySamples() const override.

## D. Empty and whitespace-only reasons

<!-- research-lint: allow latency-override reason="" -->
Empty reason, plain prose.

<!-- research-lint: allow latency-override reason="   " -->
Whitespace-only reason, plain prose.

## E. Legacy spellings are malformed and hide nothing

<!-- research-lint: allow latency-override — quoted anti-pattern -->
<!-- lint-allow: latency-override -->
Not covered: getLatencySamples() override.

## F. Unknown rule id

<!-- research-lint: allow no-such-rule reason="x" -->
Plain prose.

## G. Valid suppression with nothing to suppress

<!-- research-lint: allow latency-override reason="nothing follows" -->

## H. Suppression-shaped text inside a fence is code

```text
<!-- research-lint: allow latency-override reason="inside a fence" -->
int getLatencySamples() const override;
```

## I. Suppressions stack onto the next non-suppression line

<!-- lint-allow: latency-override -->
<!-- research-lint: allow latency-override reason="stacked under a malformed line" -->
Covered by the stacked suppression: getLatencySamples() override.

## J. Two rules on one line, two stacked suppressions

<!-- research-lint: allow latency-int-cast reason="fixture: two-rule line, first of a stacked pair" -->
<!-- research-lint: allow setlatency-outside-processor reason="fixture: two-rule line, second of a stacked pair" -->
Both suppressed: setLatencySamples((int)oversampler.getLatencyInSamples());

## K. Two rules on one line, no suppression

Two findings, rule-id order: setLatencySamples((int)oversampler.getLatencyInSamples());
