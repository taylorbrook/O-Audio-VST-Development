---
phase: quick-261211-coy
plan: 01
subsystem: ui
tags: [fluted-dial, webview, rollout, batch-261211-cox, C2, conic-knobs]
status: complete
requires: [modules/ui/fluted-dial 1.2.0]
provides: [fluted dials on O-GrainScatter, O-TextureForge, O-Formant]
affects: [PLUGINS.md, modules/registry.yaml, modules/ui/fluted-dial/module.yaml]
tech-stack:
  added: []
  patterns: [C1 A-lift structure + placement-B inset twins (.knob > .fluted-dial), --fd-rot on the hit .knob, body pointer-events none, no lift, TextureForge bundle rebuilt with the repo webpack]
key-files:
  modified:
    - plugins/O-GrainScatter/{CMakeLists.txt,Source/PluginEditor.cpp,Source/ui/public/index.html,Source/ui/public/js/app.js,CHANGELOG.md,.planning/STATUS.md}
    - plugins/O-TextureForge/{CMakeLists.txt,Source/PluginEditor.cpp,Source/ui/public/index.html,Source/ui/public/css/ouaricon-naturalist.css,Source/ui/src/app.js,Source/ui/public/js/app.bundle.js,tests/ui_tip_render_check.js,CHANGELOG.md,.planning/STATUS.md}
    - plugins/O-Formant/{CMakeLists.txt,Source/PluginEditor.cpp,Source/ui/public/index.html,Source/ui/public/js/main.js,CHANGELOG.md,.planning/STATUS.md}
    - PLUGINS.md
    - modules/registry.yaml
    - modules/ui/fluted-dial/module.yaml
decisions:
  - "Every open question took the plan's recommended option: GrainScatter sweep re-mapped 280 -> 270 degrees; no hover lift anywhere; Formant fx class 38 px; botanical-overlay treated as backdrop; brown ink index (no ochre); TextureForge bundle rebuilt with webpack; TextureForge dials at full size; Formant last with the in-flight check repeated before its commit"
  - "GrainScatter stays at 40 px: the real-circle minimum is exactly 1.0 px (Grain Size top dot to its caption), at the threshold, so the 38 px step-down did not apply (Bitrot k50 precedent)"
  - "Every dial body gets pointer-events: none (as in B2); presses land on the hit .knob exactly as before, where the old indicator / centre cap were already pointer-events none"
plan_head_before: 82a9bcd49df6427a8cd51a4af439f42229dfb27b
plan_head_after: 9ccb157644ec86a797c3536190fe60ac7efa920a
actuals:
  tokens: 31600
  tasks: 3
  commits: 3
completed: 2026-12-11
---

# Quick 261211-coy (C2): fluted-dial rollout to the conic seed knobs: Summary

All 96 seed knobs on O-GrainScatter (34), O-TextureForge (17) and O-Formant (45) are now the shared fluted dial (modules/ui/fluted-dial 1.2.0, unchanged) inside their unchanged hit `.knob` elements. Only the index turns (`--fd-rot` on the hit); index and dots are brown ink. Each plugin was patch-bumped, built, installed, checked with auval and committed on its own temp-index commit. No module commit, no tags, no push.

## Per-plugin results

| Plugin | Version | Commit | Drawn / hit per class | Min dot clearance (where) | Facing dots min | check-ui-labels before -> after |
|---|---|---|---|---|---|---|
| O-GrainScatter | 3.6.0 -> 3.6.1 | 264790cd | main 40 / 48 (inset 4, r 24, 2/1.2) x34 | 1.0 px: Grain Size top dot -> its `.knob-name` caption (every dial the same) | 10.6 px (Grain Size <-> Adapt) | 172 -> 172 |
| O-TextureForge | 1.9.0 -> 1.9.1 | b7f761b4 | main 44 / 44, small 38 / 38, mini 30 / 30 (inset 0; r 26.5 / 23 / 18) | 2.0 px: Energy weight dot 5 -> its readout (main 4.3 to the Energy label, small 2.4 to the `.bottom-strip` border) | 15.3 px (Energy <-> Brightness) | 508 -> 508 |
| O-Formant | 1.34.4 -> 1.34.5 | 9ccb1576 | main 47 / 55 (inset 4, r 28), fx 38 / 44 (inset 3, r 23), sm 30 / 38 (inset 4, r 18) | 1.0 px: Delay Mix dot 5 -> UA focus ring of `select#delayModeSelect` (only while it has keyboard focus); main 1.5 to the Glottal Source title, sm 1.4 to the readouts | 6.6 px (glottalRd <-> breathiness) | 718 -> 718 |

Every class drew at the planned size; the probe's size mode reproduced the planner's table exactly (ladders 48:-4.5 .. 40:1.0; 44/38/30 at 4.3/2.4/2.0; 55:-3.7 .. 47:1.5, 44:-2.7 .. 38:1.0, 38:-3.6 .. 30:1.4).

Other gates, base -> after (baselines re-measured at HEAD 82a9bcd4, equal to the plan table):
- ui_tip_render_check: GrainScatter `(1366 passed)` -> same; TextureForge 637 PASS -> 637 PASS; Formant `(1794 passed)` -> same. All `== ALL CHECKS PASSED ==`.
- `check-i18n --strict-v2` `ALL CHECKS PASS — 51 localized plugin(s)` on every run; dial-scale selftest exit 0; check-ui-canon (report-only) exit 0, knob write sites differ from canon by design.

Negative controls:
- GrainScatter: `/css/fluted-dial.css` getResource branch removed -> check-ui-labels `FAIL: every requested resource was served — 404: /css/fluted-dial.css`; restored byte for byte (cmp) -> 172 PASS.
- TextureForge test: `--fd-rot` write commented out in src/app.js and the bundle rebuilt -> `FAIL: [0] js/app.bundle.js ran — the energy dial carries a JS-written --fd-rot ""`; source and bundle restored byte-identical -> 637 PASS.

## Probe coverage (`coy-probe.js`, after-probe `pass: true` for all three)

- Views: GrainScatter 36 (3 langs x rest + 3 i18n + 2 spatial-hint states, plus 18 Tab-walk focus views), TextureForge 39 (rest + 11 i18n + UMAP progress; no Tab-focusable control within 40 px of a dial), Formant 312 (rest + 16 i18n + 3 extra states x 4 `.right-col` stops x 3 langs, plus 72 focus views).
- Layout: rect delta 0 px for every box outside the hit subtrees and every hit box; scroll metrics equal; DOM counts bodies = scales = hits (34 / 17 / 45); each body and scale centred on its hit within 0.01 px.
- Dots: real circles vs every painted box, neighbour bodies and dots, outline bands and Tab-walk focus rings (clipped to their overflow ancestors). Own-dot clip margin >= 10.3 px (Formant `.right-col`).
- Interaction parity with the previous version (drag, host value 0 / 0.25 / 1 -> -135 / -67.5 / +135, readout and dial double-click entry, Alt-click): GrainScatter grain_size + probability on the remap280 law; TextureForge energy, weightEnergy, grainSize (on-dial field opens inside `.knob`, after the scale, z-index 2, topmost at the centre for grainSize / grainDensity / outputGain); Formant glottalRd, outputGain, chorusRate, consonantAttack.
- Hover / press: `.fluted-dial` transform none throughout, scale circles move 0 px, hit transform none (no lift, no body rotation).
- Colours: index and first dot rgb(60, 47, 47) on all three.
- Opacity parity: GrainScatter pitch / spatial gates and Formant consonant env (2124 samples) equal before / after.

Same-session pixel pair (`coy-pair.js`, `SAME=1` control):
- TextureForge: 0 px outside the dial masks at 1x and 4x, all langs, rest + UMAP.
- Formant: 0 px except 3-8 px of +-1 on the preset bar (save button, category select) at 1x; the HEAD-vs-HEAD control shows the same pixels (8 / 3 / 4 px), so it is page noise.
- GrainScatter: 0 px at 1x. At 4x, 63-74 px outside the masks differ by at most 7/255 per channel, all on anti-aliased edge pixels of neighbouring controls (Pitch / Spatial selects, pitch chips, pitch hint box). Control 0 px. Bisection: removing BOTH dial paints on both sides gives 0 px; the OLD knob paint against an empty knob gives the same class of edge differences. So it is a raster interaction with whatever paints in the knob, not a change to any neighbour (their rects are 0 px). See open question 3.

## Builds

- `build-and-install.sh` in the background, exit 0 each. auval lists `O-GrainScatter-dev` (aufx OuGS), `O-TextureForge-dev` (aumu OuTF) and `O-Formant-dev` (aumu OuFm).
- Every installed AU and VST3 binary contains the module stylesheet (`fd-cap-edge`), `--fd-rot`, `fluted-dial-pointer` and the `.knob > .fluted-dial` twin. AU versions 3.6.1 / 1.9.1 / 1.34.5.
- **Release bundle backed up:** an unsuffixed O-GrainScatter **3.0.1** was installed (AU and VST3). Both were copied to `backups/O-GrainScatter/installed-release-3.0.1/` (untracked) before the build; build-and-install.sh then swept them (`Sweeping ALTERNATE-variant` warnings for both). None for TextureForge or Formant.

## In-flight verdicts

- HEAD 82a9bcd4 at start (plan measured at a4f52247; the commits since touch none of the three trees). All three IN; last commits a480ac41 / 5718cbb1 / d7432e80 as planned. Formant re-checked immediately before its commit: still d7432e80, tuning-panel.js identical to HEAD.
- PLUGINS.md and module.yaml were clean at start (the plan's foreign O-AmbiComp row edit was gone). Registry header 1.5.43 -> 1.5.46 (one bump per commit); the 5 foreign hunks (@198/457/525/663/732) are still uncommitted in the worktree.
- Every commit: 9 / 12 / 9 files (own + 3 shared), post-assertion passed (no worktree shared-file line names the plugin; 5 registry hunks remain). STATUS numstat `1 1` each. SAF gitlink b6fe1882 unchanged. GrainScatter's `adaptive-grain-length/nielsen-dafx26.txt` is still untracked and on disk. No foreign commit landed between my three commits (82a9bcd4 -> 264790cd -> b7f761b4 -> 9ccb1576); the O-AmbiComp session committed 2646e155 and aa8a7ce8 on top afterwards (HEAD is now aa8a7ce8).

## Module-drawn exclusion and leak proof (O-Formant A4 REF)

- `js/tuning-panel.js` is byte-identical to HEAD and not in the commit; index.html still has 6 `ref-knob` occurrences and every line naming it is identical (converter assertion).
- The after-probe compared `#ref-pitch-knob`'s rect, computed transform and background in all 144 views that show it (tuning tab and later states, 3 langs, 4 scroll stops): equal to 1.34.4.

## TextureForge bundle

- In-place reproducibility first: `npm --prefix plugins/O-TextureForge/Source/ui run build` at HEAD left `public/js` byte-identical (node_modules is a real directory, webpack 5.105.2).
- After the src edit: `app.bundle.js` 225,873 -> 225,837 bytes, carries `--fd-rot` and no `knob-indicator`; `app.bundle.js.LICENSE.txt` unchanged (not committed). The plan's task-2 verify rebuilds from the committed source and requires `git diff --quiet HEAD`.

## Deviations from Plan

1. **[Rule 3 - tooling] Probe stub ids on O-Formant.** The page's slider states are `<param>Slider` (e.g. `glottalRdSlider`); the interaction config uses those ids through `stubImport` (`/js/juce/index.js`). Scratch tooling only.
2. **[Rule 1 - tooling] Focus walk on its own page.** The first GrainScatter after-probe ran the Tab walk on the rect views' page; it left a tooltip behind (`div:1>span:0` extra in later states). The walk now runs on a fresh page per language, replaying the states. Scratch tooling only.
3. **[Rule 1 - tooling] Canvas size race excluded from the rect compare (`liveRect: canvas`).** GrainScatter sizes its two canvases once at init from the parent's rect, which reads 228 or 229 px at random on the unmodified HEAD page (5 loads: one 228 in en). Canvas rects / scroll sizes are skipped; their parent boxes are compared (0 px). The canvases are also masked in the pixel pair (`liveMask`).
4. **Pixel pair on GrainScatter at 4x** (see above and open question 3). Shipped, because the difference is raster-level on unmoved neighbours and is produced by the old knob paint too.
5. **Module token comment wording:** as the plan, except TextureForge's on-dial comment now reads "so it reads over the dial's flutes" (two lines kept).
6. `coy-pair.js` crops for the Effects-tab dials (`pair-fx-*`) are blank because the pair's crop pass does not switch tabs; the probe's `before-/after-crop-fx*-4x.png` show them.

## Pointer-events

All three pages bind on the hit `.knob` (GrainScatter mousedown / dblclick, TextureForge mousedown / dblclick plus a capture Alt handler that checks `e.target.classList.contains('knob-value-input')`, Formant pointerdown + setPointerCapture). The old children were already `pointer-events: none`, so the event target was the `.knob` before and is the `.knob` now. Interaction parity and the tip checks pass.

## Facing-dot pairs under 3 px

None. Minimums: GrainScatter 10.6 px, TextureForge 15.3 px, Formant 6.6 px.

## Test files changed

- `plugins/O-TextureForge/tests/ui_tip_render_check.js`: the [0] bundle-liveness check reads the energy dial's `--fd-rot` (`/deg$/`) instead of the removed indicator's transform; still one check, 637 PASS; negative-controlled once (above).

## Open questions (all applied as the plan's recommended option)

1. GrainScatter sweep re-mapped -140..+140 -> -135..+135 (the index meets the end dots). Alternative: keep 280 degrees.
2. No hover lift on any of the three (none had one).
3. **New:** GrainScatter 4x pixel pair: up to 74 anti-aliased edge pixels (max 7/255) on the Pitch / Spatial selects, pitch chips and the pitch hint change with any knob paint (old or new); 1x is 0 px and every rect is 0 px. Accept as raster noise (as IntonationPad's chevron in B2), or investigate further?
4. GrainScatter at 40 px sits exactly at 1.0 px from the captions; 38 px would give 2.4 px if more air is wanted.
5. Formant fx at 38 px because of the Delay Mode select's focus ring (delayMix); alternatives were 42 with delayMix dropping dot 5, or 42 accepting the ring while focused.
6. Formant `img.botanical-overlay` treated as backdrop.
7. Index colour: brown ink everywhere (GrainScatter / TextureForge lose the ochre pointer).
8. TextureForge dials at full size (44 / 38 / 30); the scales overhang the old knob edge by 8 / 7 / 6 px. The mini readouts sit 2.0 px from dot 5.
9. Formant's A4 REF knob is left for batch M.
10. Alt-click in the stub: GrainScatter and Formant load their reset defaults through a native function the stub does not provide, so Alt-click is a no-op (0.8 stays 0.8) in both runs; parity holds, but the reset itself needs a hands-on DAW check. TextureForge resets as expected (energy 0.5).
11. Hands-on DAW check for all three is still owed.

## Reusable scripts and screenshots

Scripts in `/private/tmp/claude-501/s/966688690358/scratchpad/coy/`:
- probe and pixel tools: `coy-probe.js` (size / before / after; adds the remap280 law, a Tab-walk focus pass on its own page, `liveRect`; env NOPNG, NOFOCUS), `coy-pair.js` (`SAME=1` control, max channel delta, `CHROME_ARGS`), `dbg-pair.js` (env DSF, AFTERCSS, BEFORECSS; diff clusters), `canvas-race.js`, `whatat.js`, `edges.js`, `opq.js`, `ondial.js`.
- conversion: `coy-convert-O-GrainScatter.js` (env D), `coy-convert-O-TextureForge.js` (env MAIN / SMALL / MINI; runs the webpack build), `coy-convert-O-Formant.js` (env MAIN / FX / SM, V0 / V); all-or-nothing with `DRY=1`, on `coy-edit.js`.
- release bookkeeping: `coy-changelog.js`, `coy-shared.js`, `coy-commit.sh`, `coy-build.sh` (release-bundle backup, install markers).
- config, gates and verify: `mkcfg.js` -> `coy-config.json`, `coy-base.sh` (outputs in `gates-base/`, `gates-after/`), `verify.sh` (the plan's three verify lines).
- records: `ledger.tsv`, `notes.md`, logs `base-/before-/size-/after-/after-gates-/pair-/pair-same-/build-<P>.log`.

Screenshots (untracked), each with before / after 1x + 4x captures, crops, `sizes.json`, `before-probe.json`, `after-probe.json`, `pair-*-4x.png`, `pair-report.json`:
- `plugins/O-GrainScatter/.planning/improvements/261210-fluted-dial/`
- `plugins/O-TextureForge/.planning/improvements/261210-fluted-dial/` (also `after-ondial-entry-grainSize-4x.png`)
- `plugins/O-Formant/.planning/improvements/261210-fluted-dial/`

Backups (untracked): `backups/O-GrainScatter/v3.6.0/`, `backups/O-TextureForge/v1.9.0/`, `backups/O-Formant/v1.34.4/`, and the release bundles in `backups/O-GrainScatter/installed-release-3.0.1/`.

## Known Stubs

None.

## Plan verify lines

`verify.sh` ran the plan's three `<automated>` blocks after the last commit: `VERIFY task1 PASS`, `VERIFY task2 PASS` (includes the TextureForge rebuild-from-committed-source check, worktree clean afterwards), `VERIFY task3 PASS`.

## Self-Check: PASSED

- Commits 264790cd, b7f761b4, 9ccb1576 are ancestors of HEAD; no tag on any of them; nothing pushed.
- The three plugin trees, PLUGINS.md and module.yaml are clean against HEAD (only untracked screenshot folders); registry.yaml holds the 5 foreign hunks only.
- `plugins/O-GrainScatter/.planning/improvements/adaptive-grain-length/nielsen-dafx26.txt` is untracked and on disk.
