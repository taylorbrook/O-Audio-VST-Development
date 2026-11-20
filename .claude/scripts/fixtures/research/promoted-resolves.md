---
title: "CHECK 14 positive fixture: promoted_from resolves"
created: 2026-11-19
domain: tooling
type: reference
keywords:
  - corpus-check-fixture
  - promoted-from
  - positive-control
summary: "Positive control for CHECK 14 of the research corpus gate. Its promoted_from names a path that exists at the named commit, so git cat-file -e must succeed for it."
status: current
promoted_from: research/README.md@0c90353905f2
---

# CHECK 14 positive fixture: promoted_from resolves

This fixture is the positive control for CHECK 14 (promoted_from resolves) in `check-research-corpus.sh`: its `promoted_from` names `research/README.md` at the Phase 30 pin, which exists, so the check must resolve it or fail. It lives outside `research/`, so the index generator and the CHECK 14 corpus walk never scan it.
