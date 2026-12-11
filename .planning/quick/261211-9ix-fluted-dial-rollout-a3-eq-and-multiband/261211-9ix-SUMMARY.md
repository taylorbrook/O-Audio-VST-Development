---
phase: quick-261211-9ix
plan: 01
subsystem: ui
tags: [fluted-dial, webview, rollout, batch-261211-9iw, A3]
status: complete
requires: [modules/ui/fluted-dial 1.2.0]
provides: [fluted dials on O-ParametricEQ, O-MultiBandCompressor]
affects: [PLUGINS.md, modules/registry.yaml, modules/ui/fluted-dial/module.yaml]
tech-stack:
  added: []
  patterns: [placement A-lift + inset (hit .knob keeps handlers; body + class scale as last child), class twins "> .fluted-dial", --fd-rot on the hit element, body-only hover lift, focus ring offset +1 px to clear the scale]
key-files:
  modified:
    - plugins/O-ParametricEQ/{CMakeLists.txt,Source/PluginEditor.cpp,Source/ui/public/index.html,CHANGELOG.md,.planning/STATUS.md}
    - plugins/O-MultiBandCompressor/{CMakeLists.txt,Source/PluginEditor.cpp,Source/ui/public/index.html,Source/ui/public/css/styles.css,Source/ui/public/js/app.js,CHANGELOG.md,.planning/STATUS.md}
    - PLUGINS.md
    - modules/registry.yaml
    - modules/ui/fluted-dial/module.yaml
decisions:
  - "All open questions took the plan's first option: ring offset +1 px (PEQ 4, MBC main/global 4, det kept 3); MBC main one class at 32; det small-dial tokens; brown ink (--ink) for index and dots; no band tint; bipolar dials keep full scales"
  - "Every class drew at its planned size; the probe's size mode reproduced the planning table exactly (PEQ 34 / 1.9; MBC 32 / 1.4, 24 / 1.1, global static fit 42, ring-limited 38 / 3.4)"
plan_head_before: f70eb99e68d53a9c26ce61779158479cc066c073
plan_head_after: 45a5d241788f05695ca712ae5cffe5e6e016466c
actuals:
  tokens: 27625
  tasks: 2
  commits: 2
completed: 2026-12-11
---

# Quick 261211-9ix (A3): fluted-dial rollout to O-ParametricEQ and O-MultiBandCompressor: Summary

The 41 seed knobs (PEQ 2, MBC 39) are now the shared fluted dial (modules/ui/fluted-dial 1.2.0, unchanged) inside their unchanged hit elements. Only the index turns (`--fd-rot`); the 1.05 / 0.98 lift scales the body only; index and dots are `--ink` #3C2F2F. Each plugin was patch-bumped, built, installed, checked with auval and committed on its own. No module commit, no tags, no push.

## Per-plugin results

| Plugin | Version | Commit | Drawn / hit per class (inset, r) | Focus ring (offset: gap to own dots) | Min dot clearance (where) | check-ui-labels | Other gates |
|---|---|---|---|---|---|---|---|
| O-ParametricEQ | 0.12.1 → 0.12.2 | 00199bb5 | main 34 / 40 (3, r 20.5) | 3 → 4: 1.9 px | 1.9 px: Output gain top dot → its caption (both frames) | 382 → 382 | ballistics 11 PASS, PN1 5 PASS, G9 (b) 30 PASS (existing harness dump, 305 files), WebView2 gate PASS, i18n --strict-v2 PASS — all equal to base |
| O-MultiBandCompressor | 1.15.0 → 1.15.1 | 45a5d241 | main 32 / 36 (2, r 19); det 24 / 28 (2, r 14.5, small-dial tokens); global 38 / 44 (3, r 23) | main 3 → 4: 1.4; det 3 (kept): 1.1; global 3 → 4: 1.4 | 1.1 px: HiMid SC HPF top dot → detector title; main 1.4 (Low Makeup top dot → Low Attack readout); global 3.4 (Mix top dot → caption) | 130 → 130 | i18n --strict-v2 PASS; no plugin ui_* gates exist |

After-probes passed for both (`plugins/<P>/.planning/improvements/261210-fluted-dial/after-probe.json`, `pass: true`):

- **Coverage:** en / fr / zh-Hans × rest, every `tests/i18n-states.json` state, the extra states (MBC `#low-solo`, `#lomid-bypass`) and one keyboard-focused view per ring class. PEQ at 960×600 and 800×500 (60 views); MBC at 900×640 (24 views).
- **Layout:** max rect delta 0 px over every non-dial box; scroll metrics, hit tests and opacities equal; DOM counts 2 / 39 bodies and scales; bodies and scales centred on their hits.
- **Interaction parity with the previous version:** drag, host value push (-135 / -67.5 / +135 for 0 / 0.25 / 1), value entry (PEQ single click on the readout; MBC double-click on the dial), dial double-click, Alt-click, wheel, ArrowUp ×3. All values, readouts and angles equal.
- **Lift:** body `matrix(1.05…)` / `matrix(0.98…)`, hit transform none, scale circles moved 0 px.
- **Same-session pixel comparison** (`9ix-pair.js`: HEAD-blob root and worktree root served side by side in one browser): 0 differing pixels outside the dial masks in every lang × {rest, ring views} at 1x and 4x, both plugins.
- **Negative controls:** removing the PEQ getResource branch / the MBC resourceMap row makes check-ui-labels FAIL with `404: /css/fluted-dial.css`; restored byte for byte, it passes with 382 / 130.
- **Builds:** build-and-install exit 0; auval lists `O-ParametricEQ-dev` (aufx OuPQ OuDv) and `O-MultiBandCompressor-dev` (aufx OMbc OuDv); installed AU and VST3 contain the module CSS, `--fd-rot`, `fluted-dial-pointer` and the body-lift rule; AU versions 0.12.2 / 1.15.1. No release-variant bundle was swept for either.

## Facing dots under 3 px

None. Minimum facing-dot gaps: PEQ 29.2 px (Output gain ↔ Gain scale), MBC 24.2 px (Low Threshold ↔ Low Ratio, same in every band).

## Deviations from Plan

### Size deviations
None. Every class drew at its planned size (PLAN D-03 / D-11).

### Auto-fixed issues
None in the plugins. Scratch tooling only:
- **[Rule 3] Probe base:** the plan named `0wi-probe.js`; `0wj-probe.js` (clip checks, template skip) was used as the base with the C1 stem-angle family and `law: same` restored, plus frames, the rings array, click entry and ladder floor 20.
- **[Rule 2] Same-session pixel check:** added `9ix-pair.js` because the user's acceptance asked for both sides rendered in the same browser session; the probe's before / after PNGs come from separate runs.

## Ring report (not gated, per plan decision 5)

The ring band's overlap with the nearest non-dial box while focused, before → after:
- PEQ: Output gain caption box, -1 → -2 px (the plan predicted this).
- MBC main: the dial's own caption box below (e.g. Release / RELÂCH.), -3 → -4 px. In the fr 4x crop the dotted ring already crossed the caption's top and the readout above at HEAD; it now crosses 1 px further. The plan expected the readout above; the probe's nearest box is the caption below.
- MBC det: Pk/RMS caption box, -3 → -3 (offset unchanged).
- MBC global: INPUT / MIX / OUTPUT caption box, +1 → 0 px (touching, no overlap).

## Test files changed
None. No gate was edited; only `tests/i18n-states.json` files were read.

## Shared rows and commit hygiene
- Two commits from temp indexes seeded from HEAD, `update-ref` guarded on that HEAD; branch and `git status --short` were printed right before each. Files: 8 (PEQ) and 10 (MBC).
- The PLUGINS.md, registry.yaml and module.yaml blobs are HEAD's plus this plugin's lines. The five foreign registry hunks (@198 / 457 / 525 / 663 / 732) stay uncommitted in the worktree. Each plugin is listed once in both used_by lists. PLUGINS.md has no duplicate rows.
- PEQ STATUS diff is exactly one line (numstat 1 1); MBC STATUS changed only `version:` (1.14.2 → 1.15.1) and `last_updated:`.
- Nothing under O-AmbiComp, .claude/agent-memory, plugins/O-Orbit/libs/SAF (gitlink unchanged b6fe1882) or .planning/quick* was committed. Neither plugin had foreign edits.

## Reusable scripts and screenshots
Scripts in `/private/tmp/claude-501/s/966688690358/scratchpad/9ix/`: `9ix-probe.js` (size / before / after with frames, rings, click entry), `9ix-pair.js` (same-session pixel check + side-by-side crops), `9ix-convert-O-ParametricEQ.js`, `9ix-convert-O-MultiBandCompressor.js`, `9ix-edit.js`, `9ix-shared.js`, `9ix-commit.sh`, `9ix-build.sh`, `9ix-changelog.js`, `base.sh`, `9ix-config.json`, `ledger.tsv`, `notes.md`.

Screenshots (untracked): `plugins/O-ParametricEQ/.planning/improvements/261210-fluted-dial/` and `plugins/O-MultiBandCompressor/.planning/improvements/261210-fluted-dial/`. They hold before / after 1x and 4x captures (rest + ring views), crops (`*-crop-*-4x.png`), same-session pairs (`pair-*-4x.png`), `sizes.json`, the probe JSON and `pair-report.json`.

## Known Stubs
None.

## Open questions (all applied as the plan's first option)
1. Focus ring vs dial size: ring +1 px (offset 4) and the largest size that clears it. The MBC main ring now crosses its caption 1 px further while focused (see the ring report). The alternative is to keep offset 3 and shrink: PEQ 32, MBC main 30, global 36.
2. MBC main is one class at 32. Row 1 alone fits 36.
3. MBC det uses the O-Comp small-dial tokens. The alternative is the module fallbacks.
4. Index colour is `--ink` #3C2F2F instead of the old stem's #5C4033.
5. Band colours stay on the borders and titles; the dials have no band tint.
6. Bipolar dials without a centre mark (PEQ output gain, MBC input / output gain, makeup) keep full scales.
7. Hover lift brings the body within about 0.5–1 px of its own big dots. This is house geometry and is not gated.
8. PEQ STATUS: only the body token changed; `last_updated` is untouched.
9. MBC STATUS `version:` went from the stale 1.14.2 straight to 1.15.1.
10. G9 (b) ran from the existing harness binary, without ninja.

## Self-Check: PASSED
- Both commits are ancestors of HEAD: 00199bb5, 45a5d241. `git rev-list --count f70eb99e..HEAD` = 2.
- Task 1's `<automated>` verify line ran in full and exited 0. Task 2's static and file checks also pass. Its label, i18n and selftest gates ran on the identical committed tree.
- Both plugins are clean against HEAD; only the untracked improvements folders remain.
