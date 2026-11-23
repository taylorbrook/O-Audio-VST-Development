---
title: "Validator negative fixture: three defects"
created: 2026-11-17
domain: not-a-domain
type: reference
status: current
keywords:
  - validator-fixture
  - zh-Hans
  - negative-control
summary: "Negative fixture for the research frontmatter validator. It carries exactly three defects: a domain outside the schema enum, a summary one character over the 500 limit, and a mixed-case keyword. The padding words repeat here only to reach the exact length the check needs. The padding words repeat here only to reach the exact length the check needs. The padding words repeat here only to reach the exact length the check needs. It ends here so now now now now now now now now now now now now now now."
---

# Validator negative fixture: three defects

This is a test fixture for `check-research-corpus.sh` CHECK 2 and is never indexed. It lives outside `research/`, so the index generator never scans it. Validated on its own, it must fail with exit 2 and exactly three errors: the `not-a-domain` domain, the 501-character summary, and the mixed-case `zh-Hans` keyword.
