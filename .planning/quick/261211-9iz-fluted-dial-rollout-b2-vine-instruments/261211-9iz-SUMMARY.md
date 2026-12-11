---
phase: quick-261211-9iz
plan: 01
subsystem: ui
tags: [fluted-dial, webview, rollout, batch-261211-9iw, B2, vine-knobs]
status: complete
requires: [modules/ui/fluted-dial 1.2.0]
provides: [fluted dials on O-Bells, O-Lyrica, O-IntonationPad, O-MicrotonalSampler]
affects: [PLUGINS.md, modules/registry.yaml, modules/ui/fluted-dial/module.yaml]
tech-stack:
  added: []
  patterns: [D1 vine recipe (body + per-class <template> scale as the hit's last child, inset), --fd-rot on the knob / visual, body pointer-events none, body-only hover lift + drag glow (Sampler), scoped help-outline offset (IntonationPad), focus ring offset 4 (Sampler)]
key-files:
  modified:
    - plugins/O-Bells/{CMakeLists.txt,Source/PluginEditor.cpp,Resources/ui/index.html,CHANGELOG.md,.planning/STATUS.md}
    - plugins/O-Lyrica/{CMakeLists.txt,Source/PluginEditor.cpp,Resources/ui/index.html,Resources/ui/js/app.js,CHANGELOG.md,.planning/STATUS.md}
    - plugins/O-IntonationPad/{CMakeLists.txt,Source/PluginEditor.cpp,Source/ui/public/index.html,Source/ui/public/js/app.js,CHANGELOG.md,.planning/STATUS.md}
    - plugins/O-MicrotonalSampler/{CMakeLists.txt,Source/PluginEditor.cpp,Resources/ui/index.html,Resources/ui/css/sampler-shell.css,Resources/ui/js/sampler-app.js,CHANGELOG.md,.planning/STATUS.md}
    - PLUGINS.md
    - modules/registry.yaml
    - modules/ui/fluted-dial/module.yaml
decisions:
  - "All open questions took the plan's recommended option (Sampler focus ring offset 4 with 38 px dials; IntonationPad knob-cell help outline offset 3; A4 REF untouched; full scales on bipolar / stepped dials; brown index, no value colour; Sampler body lift + drag glow)"
  - "O-IntonationPad Voice (medium) dials draw at 38 px, not the planned 42: .main-section is overflow:hidden with its padding edge 0 px above the 52 px hit boxes, so a 42 px scale's top dot would be cut by 1 px (40 px touches the edge at 0.0)"
  - "Every converted dial body gets pointer-events: none so a press targets the hit element; no handler in the four pages compares event.target to a knob element (all use closest / contains), and interaction parity passes"
plan_head_before: 50e9fd0c4e685040efdf0c8a5c5198e268f7bfbe
plan_head_after: 530608c1acdfaf90f1e5630bd7a85e05dbaf51c1
actuals:
  tokens: 31000
  tasks: 3
  commits: 4
completed: 2026-12-11
---

# Quick 261211-9iz (B2): fluted-dial rollout to the vine-knob instruments: Summary

All 78 vine knobs on O-Bells (16), O-Lyrica (16), O-IntonationPad (37) and O-MicrotonalSampler (9) are now the shared fluted dial (modules/ui/fluted-dial 1.2.0, unchanged) inside their unchanged hit elements. The value arc, its track ring and all arc-length code are gone; only the index turns (`--fd-rot`). Each plugin was patch-bumped, built, installed, checked with auval and committed on its own temp-index commit. No module commit, no tags, no push.

`commits: 4` counts this run's commits. `git rev-list --count 50e9fd0c..HEAD` is 7 because three foreign O-AmbiComp commits (36fc1783, b186d857, c0571c80) landed in between.

## Per-plugin results

| Plugin | Version | Commit | Drawn / hit per class | Min dot clearance (where) | Facing dots min | check-ui-labels before → after |
|---|---|---|---|---|---|---|
| O-Bells | 4.9.5 → 4.9.6 | 86058ae2 | fx 38 / 44 (inset 3, r 23, dots 1.6/1.0) ×16 | 1.4 px: chorusRate top dot → #chorusSection top border (effects tab, every section the same) | 24 px (chorusRate ↔ chorusDepth) | 634 → 634 |
| O-Lyrica | 2.6.8 → 2.6.9 | 57d8e800 | fx 38 / 44 (inset 3, r 23) ×16 | 1.4 px: chorusRate top dot → #chorusSection border | 32 px | 677 → 677 |
| O-IntonationPad | 2.11.4 → 2.11.5 | a90d9701 | medium 38 / 52 (inset 7, r 23) ×5; small 36 / 44 (inset 4, r 21.5) ×32 | 1.9 px: wavetablePos top dot → its own hover-help outline (offset 3); medium 1.4 px inside the .main-section clip edge, 4.4 px from its help outline | 39 px (lfoRate ↔ wavetablePos) | 845 → 845 |
| O-MicrotonalSampler | 1.29.4 → 1.29.5 | 530608c1 | strip 38 / 44 (inset 3, r 23) ×9 | 1.4 px: Decay top dot → its own keyboard focus ring (offset 4), at all three frames | 10 px (Attack ↔ Decay at 720×480) | 1847 → 1847, exit 4, the same 4 `[8][fr] … label.savePreset x label.pcHint` lines |

Other gates, base → after:
- O-Bells `tests/ui_tip_render_check.js` 1523 → 1523, `== ALL CHECKS PASSED ==`.
- O-MicrotonalSampler `tests/ui_tip_render_check.js` 501 → 501, `Source/tests/ui_frontend_check.js` 34 → 34.
- `check-i18n --strict-v2` `ALL CHECKS PASS — 51 localized plugin(s)` on every run. dial-scale selftest exit 0. check-ui-canon (report-only) exit 0.
- Baselines re-measured at HEAD 50e9fd0c; they equal the plan table exactly.

Negative control (O-Bells, once): the `/css/fluted-dial.css` getResource branch removed → check-ui-labels `FAIL: every requested resource was served — 404: /css/fluted-dial.css`, `== 1 FAILED ==`. Restored byte for byte (cmp) → 634 PASS.

## Probe coverage (`9iz-probe.js`, after-probe `pass: true` for all four)

- **Views:** Bells 144 (15 states incl. chorus bypassed × 3 scroll stops × 3 langs), Lyrica 192 (incl. 48 help-on dial hovers), IntonationPad 381 (19 states × 3 stops for #synth-tab / #effects-tab, 111 help-on dial hovers, the `#delayModeContainer` hover, 87 non-dial `[data-tip]` anchor hovers), Sampler 405 (43 states + ring view × 900×640 / 720×480 / 1600×1080).
- **Layout:** max rect delta 0 px for every box outside the hit subtrees in every view; scroll metrics, hit tests and per-dial opacity equal. DOM counts equal (bodies = scales = hits).
- **Dots:** real circles vs every painted box, neighbour bodies and dots, and (new in 9iz) every painted outline on the page as band rects (focus rings, help outlines). Own-dot clip: every dot at least 1.0 px inside every overflow-clipping ancestor.
- **Interaction parity with the previous version:** drag, host value push, readout / dial double-click value entry, dial double-click, Alt-click, wheel and ArrowUp ×3 match exactly. Probe dials: Bells / Lyrica chorusRate + eqLowGain; IntonationPad voiceCount, wavetablePos, eqLowGain; Sampler decay, polyphony (stepped), output gain (bipolar). Angles equal before − 90 (vine law); host angles −135 / −67.5 / +135.
- **Sampler lift:** body `matrix(1, 0, 0, 1, 0, -1)` with drop-shadow on hover; `matrix(1, 0, 0, 1, 0, 0)` with `rgba(184, 134, 11, 0.55)` glow and the `dragging` class on press. The hit's transform and filter stay none, and the scale circles move 0 px.
- **Colours:** index and first dot rgb(60, 47, 47) on all four (Bells via the module fallback).
- **Module-drawn guard:** `#ref-pitch-knob` rect, computed transform and background are identical before/after in every view that shows it (Bells 90, Lyrica 63, IntonationPad 72, Sampler 108).
- **Outlines:**
  - IntonationPad: every dial hover shows the help outline at offset 3 (111 / 111). `#delayModeContainer` keeps offset 2. Non-dial anchors are at least 11.9 px from any dot.
  - Lyrica: help on, no FX dial hover paints an outline (0 / 48).
  - Sampler: the ring is 1.4 px from the dots at all three frames.

Same-session pixel pair (`9iz-pair.js`, HEAD blobs vs worktree in one browser, en / fr / zh-Hans, 1x and 4x):
- Bells, Lyrica, Sampler: 0 px outside the dial masks. The Sampler ring view masks the ring band only, which moves 1 px by design.
- IntonationPad: 0 px everywhere except one view, the Synth tab at 1x. There, 16 px on the `select#wavetableBank2Select` dropdown chevron (x 272–283, y 257–264) differ by ±1 LSB per channel. The diff is deterministic in all three languages and absent at 4x. A HEAD-vs-HEAD control (`SAME=1`) reads 0 px, so it is caused by the change, but it is a sub-perceptual raster difference on an unmoved control (rects 0 px). See open question 4.

Builds (`build-and-install.sh`, background, exit 0):
- auval lists `O-Bells-dev`, `O-Lyrica-dev`, `O-IntonationPad-dev` and `O-MicrotonalSampler-dev`.
- Every installed AU and VST3 binary contains the module stylesheet (`fd-cap-edge`), `--fd-rot`, `fluted-dial-pointer` and the `knob-visual > .fluted-dial` twin.
- AU versions are 4.9.6 / 2.6.9 / 2.11.5 / 1.29.5.
- No unsuffixed (release) bundle was installed for any of the four, so none was backed up.

## In-flight verdicts (HEAD 50e9fd0c)

- All four plugins were IN: `git status` was empty, and last commits and STATUS versions matched the plan table.
- PLUGINS.md and module.yaml were clean. The registry carried the 5 foreign hunks (@198 / 457 / 525 / 663 / 732).
- Every commit's post-assertion passed: no shared-file worktree line names the plugin, and 5 registry hunks remain, all foreign. The SAF gitlink b6fe1882 is unchanged and its worktree is clean.
- Each STATUS numstat is `1 1`.

## Module-drawn exclusions and leak proof

- The A4 REF knob (`#ref-pitch-knob`, tuning panel) is untouched on all four; the after-probe guard above proves it renders identically.
- Whole-token count of `knob-visual|knob-container|ouaricon-knob|fluted-dial|knob-vine|knob-track` is 0 in modules/tuning/scala-tuning-engine/js/tuning-panel.js and in the Bells / IntonationPad / Sampler local copies.

## Deviations from Plan

1. **[Rule 1 - visual defect] O-IntonationPad medium class 38, not 42.** The planning probe never checked own-dot clipping. `.main-section { overflow: hidden }` has its padding edge 0 px above the Voice hit boxes. Clip margins of the top dot:
   - 42: −1.0 px, so the dot is visibly cut;
   - 40: 0.0;
   - 38: 1.4.

   Following the D-03 rule, the whole class shrinks: medium 38 / r 23 / inset 7, template `fd-scale-52` holding the 38 px scale. The help-outline override is still needed for the small class (36 needs offset 3).
2. **Plan verify regex (Task 2) over O-Lyrica index.html** counts 2 pre-existing `createElementNS` calls in the inline tuning visualisation (svg line / text), which are not knobs. They are left untouched. The converter and my verify run use the regex without `createElementNS` for that one file (app.js keeps the full regex: 0).
3. **Token comment wording:** the plan's `--fd-turn 0s: the vine was written directly` would trip its own `[Vv]ine` = 0 gate. It reads `the old value arc was written directly, with no transition`.
4. **pointer-events: none on the dial body** (all four, one line in each twin rule; the same fix as A4 GI). It is not in the plan. See the pointer-events findings below.
5. **Tooling (scratch only):** `9iz-probe.js` = 9ix-probe.js plus:
   - painted outlines as obstacle bands (replacing the hit/2 ring rule and the report-only ringBox);
   - `sizeCss`, help-hover and non-dial anchor views and offset assertions;
   - the `#ref-pitch-knob` guard, string lift matrices with filter / class checks, and literal ink colours.

   `9iz-pair.js` takes the UI root from config and masks a ring element that is not the hit by its band only.

## Pointer-events findings

- **O-Bells:** knob handlers sit on .knob / .knob-visual. Tooltips use `anchorOf(e.target)`, and dismissers use `contains`.
- **O-Lyrica and O-IntonationPad:** `e.target.closest('[data-tip]')` and `contains`. IntonationPad's dice menu uses `closest('.dice-menu-item')`.
- **O-MicrotonalSampler:** pointerdown checks `e.target.classList.contains('knob-value-input')`. That is false for both the old svg circle and the new hit, so behaviour is the same.
- No code compares the target to a knob element. Previously the target was the svg or circle inside the hit. Now the module body is `pointer-events: none` (cap, pointer, index and scale already were), so the target is the hit element itself.
- Every parity run (drag, entry, Alt, wheel, keys) and the tip checks pass.

## Facing-dot pairs under 3 px

None. The minimums are Bells 24, Lyrica 32, IntonationPad 39 and Sampler 10 px (Attack ↔ Decay at 720×480).

## Test files changed

None.

## Pre-existing failures

Only the Sampler's 4 `[8][fr] label.savePreset x label.pcHint` lines (exit 4), byte-identical before and after. Not fixed.

## Open questions (all applied as the plan's recommended option)

1. Sampler: focus ring offset 3 → 4 with 38 px dials. Alternatives were offset 3 with 36 px, or 44 px with offset ≥ 8.
2. IntonationPad: knob-cell help outline offset 3 (scoped), small 36. The medium class is 38 because of the clip, not the outline (deviation 1). **New:** keep medium at 38, or move the Voice row down? That would be a layout change, which the rollout forbids.
3. A4 REF knobs stay for the tuning-module batch. Bipolar EQ / output gain and stepped voiceCount / polyphony keep full scales. The value colour (olive / gold) left the dials, and the brown index carries the value.
4. **New:** IntonationPad Synth tab at 1x: ±1 LSB on 16 px of the `wavetableBank2Select` chevron, deterministic after vs before (0 px HEAD vs HEAD). Accept as raster noise, or investigate?
5. Sampler hover: body lift + shadow, drag glow on the body; the gold hover tint is gone. Alternative: a rim tint through `--fd-rim`.
6. Sampler STATUS still names the 1.29.4 DAW check as pending; only the version line changed. Bells palette uses the module fallbacks (equal values). NOTES.md version lines are not bumped.
7. Hands-on DAW check for all four is still owed.

## Reusable scripts and screenshots

Scripts in `/private/tmp/claude-501/s/966688690358/scratchpad/9iz/`:
- **probe and pixel tools:** `9iz-probe.js` (size / before / after; env NOPNG, NOHOVER, SIZES), `9iz-pair.js` (`SAME=1` control), `dbg-pair.js` (per-pixel dump), `whatat.js`.
- **conversion:** `9iz-convert-O-Bells.js`, `9iz-convert-O-Lyrica.js`, `9iz-convert-O-IntonationPad.js` (env MED / SM size override) and `9iz-convert-O-MicrotonalSampler.js`. All are all-or-nothing, with `DRY=1`; they use `9iz-edit.js`.
- **release bookkeeping:** `9iz-changelog.js`, `9iz-shared.js` (PLUGINS.md cells by column, others verified), `9iz-commit.sh` (temp index, B2 post-assertion), `9iz-build.sh` (release-bundle backup, install markers).
- **config, gates and verify:** `mkcfg.js` → `9iz-config.json`, `9iz-base.sh` (outputs in `gates-base/`, `gates-after/`), `verify.sh` (the plan's three verify lines).
- **records:** `ledger.tsv`, `notes.md`, and the logs `before-/size-/after-/pair-/build-<P>.log`.

Screenshots (untracked), each with before / after 1x + 4x captures, `after-crop-*-4x.png`, `pair-*-4x.png`, `sizes.json`, `before-probe.json` and `after-probe.json`:
- `plugins/O-Bells/.planning/improvements/261210-fluted-dial/`
- `plugins/O-Lyrica/.planning/improvements/261210-fluted-dial/`
- `plugins/O-IntonationPad/.planning/improvements/261210-fluted-dial/` (also `sizes-static.json`)
- `plugins/O-MicrotonalSampler/.planning/improvements/261210-fluted-dial/`

Backups (untracked): `backups/<P>/v<old>/` for all four (pre-change trees).

## Known Stubs

None.

## Self-Check: PASSED

- All four commits are ancestors of HEAD: 86058ae2, 57d8e800, a90d9701, 530608c1. They hold 8 / 9 / 9 / 10 files (own + 3 shared), and none is tagged.
- `verify.sh` ran the plan's three `<automated>` verify lines (Task 2 with the deviation-2 regex for Lyrica index.html). Each re-ran check-ui-labels, the tip / frontend checks, check-i18n, auval and the installed-binary markers, and printed `VERIFY task1 PASS`, `VERIFY task2 PASS`, `VERIFY task3 PASS`.
- At the end:
  - The four plugin trees are clean vs HEAD; only the untracked improvements folders remain.
  - Nothing is staged.
  - The registry keeps 5 foreign hunks, and PLUGINS.md / module.yaml are clean.
  - The SAF gitlink b6fe1882 is unchanged.
  - No ninja or probe is running.
