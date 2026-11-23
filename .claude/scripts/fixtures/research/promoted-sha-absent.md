---
title: "CHECK 14 sha fixture: path on disk, absent at the named sha"
created: 2026-11-23
domain: tooling
type: reference
keywords:
  - corpus-check-fixture
  - promoted-from
  - sha-control
summary: "Sha control for CHECK 14 of the research corpus gate. Its promoted_from names a path that exists on disk and at HEAD but not at the named commit, so git cat-file -e must fail for it."
status: current
promoted_from: research/spectral-diffusion-freeze.md@0c90353905f2
---

# CHECK 14 sha fixture: path on disk, absent at the named sha

This fixture is the sha control for CHECK 14 (promoted_from resolves) in `check-research-corpus.sh` (30-REVIEW WR-02). `research/spectral-diffusion-freeze.md` exists on disk and at HEAD, but not at `0c90353905f2`, so a resolve step that ignored the sha (`HEAD:<path>`, or a work-tree existence test) would pass it and turn CHECK 14 red. It lives outside `research/`, so the index generator and the CHECK 14 corpus walk never scan it.
