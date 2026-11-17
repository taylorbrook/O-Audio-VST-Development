---
title: "Validator positive fixture: schema 1.1.0 coverage"
created: 2026-11-17
domain: licensing
type: reference
keywords:
  - validator-fixture
  - schema-coverage
  - positive-control
summary: "Positive fixture for the research frontmatter validator. It uses type reference, domain licensing, exactly three keywords and every optional field schema 1.1.0 defines, with a summary of exactly 500 characters. The padding words repeat here only to reach the exact length the check needs. The padding words repeat here only to reach the exact length the check needs. The padding words repeat here only to reach the exact length the check needs. It ends here a now now now now now now now now now now."
last_verified: 2026-11-17
juce_version: "8.0.15"
stages: [2]
agents: [dsp]
status: as-built-noted
stale_reason: "Fixture field, set only to cover the schema."
superseded_by: [research/README.md]
plugins: [O-ParametricEQ]
promoted_from: .planning/research/AUDIT-2026-11-17.md@8f348be1
---

# Validator positive fixture: schema 1.1.0 coverage

This is a schema-coverage fixture for `check-research-corpus.sh`. It sets every schema 1.1.0 field so the validator and the generator prove they accept and pass each one through. The field combination is not semantically meaningful. It lives outside `research/`, so the index generator never scans it.
