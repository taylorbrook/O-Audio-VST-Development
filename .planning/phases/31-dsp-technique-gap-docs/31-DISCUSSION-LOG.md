# Phase 31: DSP Technique Gap Docs - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-11-20
**Phase:** 31-dsp-technique-gap-docs
**Areas discussed:** DSP-01 split, Module vs plugin anchor, Doc shape & external refs, DSP-06 / DSP-09 framing

---

## DSP-01 split

| Option | Description | Selected |
|--------|-------------|----------|
| 3 docs | Crossovers, sidechain and mid/side each get a doc | ✓ |
| 2 docs | LR crossovers + combined sidechain/M-S routing | |
| 1 doc | Single multiband-dynamics-routing doc | |

| Option | Description | Selected |
|--------|-------------|----------|
| Verified users only | Check all 16 M/S plugins, keep the real encode/decode ones, record each gain law | ✓ |
| O-MBC only | SC1's named plugin only | |
| O-MBC + sample | Unverified "also uses" list | |

| Option | Description | Selected |
|--------|-------------|----------|
| Short "not built" section | LR2/LR8/linear-phase, a paragraph each with a citation | ✓ |
| Shipped only | Strictly as built | |
| Full comparison | Equal treatment of every design | |

| Option | Description | Selected |
|--------|-------------|----------|
| Hub owns host traps | Sidechain doc owns the detector path; one sentence + host- link per trap | ✓ |
| Doc restates traps | Self-contained | |

**Notes:** Scout found O-Comp v1.10.0 external sidechain + SC HPF/LPF, and O-MBC per-band SC filters, LR4, PhaseMatchChain, and M/S Off/Mid/Side/Both.

---

## Module vs plugin anchor

| Option | Description | Selected |
|--------|-------------|----------|
| Plugin primary + divergence | O-AnalogEQ as built; module variant table; module make* allocation as an open defect | ✓ |
| Module primary | Teach analog-eq-unit | |
| Plugin only | Module one line | |

| Option | Description | Selected |
|--------|-------------|----------|
| As-built survey + true-peak "not built" | Per-plugin ballistics vs VU 300 ms; true-peak/LUFS with ITU refs | ✓ |
| Module-centred | vu-meter as reference | |
| Full true-peak spec | Prescriptive pre-build design | |

| Option | Description | Selected |
|--------|-------------|----------|
| Every verified user | SC1 nine are a floor | ✓ |
| SC1 nine only | Others in prose only | |

| Option | Description | Selected |
|--------|-------------|----------|
| Split by topic | Detector → sidechain doc, GR ballistics → metering doc, no compressor doc | ✓ |
| Leave out | compressor-unit out of scope | |

**Notes:** Scout found analog-eq-unit and compressor-unit used only by O-Marimba and vu-meter only by O-ParametricEQ. No plugin ships true-peak. O-AnalogEQ uses ArrayCoefficients; the module uses make*.

---

## Doc shape & external refs

| Option | Description | Selected |
|--------|-------------|----------|
| Phase 30 skeleton + per-plugin As Built | Plugin-agnostic body, optional "Alternatives not built" | ✓ |
| "Applies to" table up front | Body may name plugins | |

| Option | Description | Selected |
|--------|-------------|----------|
| Targeted primary sources | 1–3 per doc, URL + fetch date, never for Key numbers | ✓ |
| Internal only | No web fetches | |
| Broad survey | Full literature review | |

| Option | Description | Selected |
|--------|-------------|----------|
| Link theory, own as-built | One-sentence links; back-links and contradictions → link requests | ✓ |
| Self-contained | Restate theory | |

| Option | Description | Selected |
|--------|-------------|----------|
| No promoted_from | Plugin research in Sources only | ✓ |
| promoted_from where a primary exists | Mixed semantics | |

---

## DSP-06 / DSP-09 framing

| Option | Description | Selected |
|--------|-------------|----------|
| Policy + port design | Steal policy, CPU, WtSynthesiser design; the hub keeps the trap and its matrix | ✓ |
| Prescriptive migration guide | Own open/fixed matrix | |

| Option | Description | Selected |
|--------|-------------|----------|
| One comparison section | Stock vs MPE vs Note Expression table; link the module and spike skill | ✓ |
| Full MPE/NE treatment | Deep note-expression coverage | |

| Option | Description | Selected |
|--------|-------------|----------|
| Whole exciter→resonator design | KS centrepiece + waveguide, modal, comb; bow linked | ✓ |
| Karplus-Strong only | Literal DSP-09 | |

| Option | Description | Selected |
|--------|-------------|----------|
| Lock as proposed | 11 file names | ✓ |
| You decide names | Planner picks | |

**Notes:** simpleSubtractive's ARCHITECTURE explicitly rejected the Moog ladder for a Cytomic ZDF SVF, so the ladder goes to "Alternatives not built".

---

## Claude's Discretion

- DSP-05 sampler scope (RAM-only as built is a lead; streaming goes to "not built" if confirmed), DSP-02 and DSP-04 coverage details.
- Headings, preamble bullets, summaries, keywords, Key numbers rows.
- Plan count and batching in wave 2; source-digest plans if needed.
- Sibling link choices.

## Deferred Ideas

- See-also links and corrections into existing docs → Phase 33.
- Open plugin/module defects (analog-eq-unit make*, stock Synthesiser, M/S gain-law inconsistencies) → `/improve`.
- True-peak, LUFS, disk streaming, ladder, linear-phase crossovers: documented as not built only.
- FUT-DEQ, FUT-LPEQ, FUT-DREED remain future.
