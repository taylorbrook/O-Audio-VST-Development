---
title: "Validator negative fixture: impossible date"
created: 2026-02-30
domain: testing
type: reference
keywords:
  - validator-fixture
  - impossible-date
  - negative-control
summary: "Validator negative fixture. Its only defect is an impossible calendar date (30 February), which PyYAML rejects while parsing the frontmatter."
---

# Validator negative fixture: impossible date

This is a test fixture for `check-research-corpus.sh` CHECK 2 and CHECK 4 and is never indexed. It lives outside `research/`, so the index generator never scans it. PyYAML raises ValueError for 30 February while it builds the date, and the shared frontmatter parser must report that as an invalid YAML value instead of crashing.
