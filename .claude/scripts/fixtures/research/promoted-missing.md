---
title: "CHECK 14 negative fixture: promoted_from does not resolve"
created: 2026-11-19
domain: tooling
type: reference
keywords:
  - corpus-check-fixture
  - promoted-from
  - negative-control
summary: "Negative control for CHECK 14 of the research corpus gate. Its promoted_from names a path that does not exist at the named commit, so git cat-file -e must fail for it."
status: current
promoted_from: research/promoted-from-fixture-absent.md@0c90353905f2
---

# CHECK 14 negative fixture: promoted_from does not resolve

This fixture is the negative control for CHECK 14 (promoted_from resolves) in `check-research-corpus.sh`: its `promoted_from` names a path that never existed at the Phase 30 pin, so the check must report it, or the check is vacuous. Self-test case S33 copies it into the self-test tree's `research/` to prove a corpus doc with an unresolvable `promoted_from` turns the gate red. It lives outside `research/`, so the index generator and the CHECK 14 corpus walk never scan it.
