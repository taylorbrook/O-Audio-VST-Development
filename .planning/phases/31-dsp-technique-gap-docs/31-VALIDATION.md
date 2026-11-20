---
phase: "31"
slug: "dsp-technique-gap-docs"
# status lifecycle: draft (seeded by plan-phase) → validated (set by validate-phase §6)
# audit-milestone §5.5 distinguishes NOT-VALIDATED (draft) from PARTIAL (validated + nyquist_compliant: false) (#2117)
status: draft
nyquist_compliant: false
wave_0_complete: false
created: "2026-11-20"
---

# Phase 31 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution. Source: `31-RESEARCH.md` § Validation Architecture.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | bash + `python3 -I` assertion script (`case` / `negctl` / POSCTL), modelled on `test-phase30-promotions.sh` |
| **Config file** | none — PIN read from `31-MANIFEST.md` (Wave 0, Plan 01) |
| **Quick run command** | `bash .claude/scripts/tests/test-phase31-gap-docs.sh --doc research/<f>.md --allow-unstamped` |
| **Full suite command** | `bash .claude/scripts/tests/test-phase31-gap-docs.sh && bash .claude/scripts/check-research-corpus.sh` |
| **Estimated runtime** | ~30 seconds (full); `--self-test` ~270 s, run in background |

---

## Sampling Rate

- **After every task commit:** validator + lint pre-stamp + quick run command
- **After every doc plan:** gates (a)–(e) strict + commit-scope check
- **Before `/gsd-verify-work`:** full suite + `--self-test` green
- **Max feedback latency:** 30 seconds (self-test excepted)

---

## Per-Task Verification Map

| Req | Behavior | Test Type | Automated Command | File Exists | Status |
|-----|----------|-----------|-------------------|-------------|--------|
| DSP-01..09 (SC1) | 11 files exist; `plugins` + `status: current`; `plugins:` union ⊇ 9 SC1 plugins; every name in PLUGINS.md | phase test A1 | `bash .claude/scripts/tests/test-phase31-gap-docs.sh` | ❌ W0 | ⬜ pending |
| SC2 sources first screen | `## Sources` first `##`, Path·Role table, `All paths read at \`<PIN>\`.`, paths resolve at PIN | phase test A2 | same, `--doc` | ❌ W0 | ⬜ pending |
| SC2 citations | repo-path / memory-slug / dep-version 0 errors | lint | `python3 .claude/scripts/research-lint.py research/<f>.md` | ✅ | ⬜ pending |
| SC2 externals | every URL carries `fetched yyyy-mm-dd` or `[UNVERIFIED]` | phase test A5 | same | ❌ W0 | ⬜ pending |
| SC3 RT/host links | DSP-06 → `#rt-stock-synthesiser`; sidechain → host-format-quirks anchor; DSP-08 → `#rt-coeffs-make-rt` | phase test A6 | same | ❌ W0 | ⬜ pending |
| SC3 lint 0 + independent scan | 0 lint errors; grep scan agrees | lint + grep | lint + scan per doc | ✅ | ⬜ pending |
| SC4 length/shape | 150–600 lines; last `##` is `## As Built` with `Verified … at \`<PIN>\`.` | phase test A2 | same | ❌ W0 | ⬜ pending |
| SC4 key numbers | Quantity/Value/Conditions/Source/Kind table, ≥ 4 rows, valid Kind | phase test A3 | same | ❌ W0 | ⬜ pending |
| D-13 body hygiene | no plugin names / `plugins/` paths / decision ids / semver in body sections | phase test A4 | same | ❌ W0 | ⬜ pending |
| SC4 validator | frontmatter valid | validator | `python3 .claude/hooks/validators/validate-research-frontmatter.py research/<f>.md` | ✅ | ⬜ pending |
| SC4 corpus | corpus check exits 0 | corpus | `bash .claude/scripts/check-research-corpus.sh` | ✅ | ⬜ pending |
| Create-only | no `(31-NN)` commit touches `plugins/`, `modules/`, memory, state, paper; one commit per doc | phase test A7 | same | ❌ W0 | ⬜ pending |
| Stamp | `last_verified` set, `juce_version == 8.0.15` | phase test A1 | same (no `--allow-unstamped`) | ❌ W0 | ⬜ pending |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

Negative controls (one per predicate): see `31-RESEARCH.md` § Validation Architecture.

---

## Wave 0 Requirements

- [ ] `.claude/scripts/tests/test-phase31-gap-docs.sh` — A1–A7 predicates + negative controls (Plan 01)
- [ ] `.planning/phases/31-dsp-technique-gap-docs/31-MANIFEST.md` — PIN, sources, verified/dropped, versions/tags, lead corrections, skipped (Plan 01)

No framework install needed.

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| Technical accuracy of distilled claims vs source | DSP-01..09 | Judgment on paraphrase fidelity | Claim-check each Key-numbers row against the cited source line at PIN before stamping |
| Unexplained independent-scan hits | SC3 | Lint blind spots (e.g. `IIRCoefficients::make*`) need judgment | Every scan hit is either explained in-doc or fixed |

---

## Validation Sign-Off

- [ ] All tasks have `<automated>` verify or Wave 0 dependencies
- [ ] Sampling continuity: no 3 consecutive tasks without automated verify
- [ ] Wave 0 covers all MISSING references
- [ ] No watch-mode flags
- [ ] Feedback latency < 30s
- [ ] `nyquist_compliant: true` set in frontmatter

**Approval:** pending
