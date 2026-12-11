---
phase: quick-261211-coz
plan: 01
subsystem: ui
tags: [fluted-dial, webview, rollout, batch-261211-cox, D2, arc-knobs]
status: complete
requires: [modules/ui/fluted-dial 1.2.0]
provides: [fluted dials on O-Texture, O-Gain, O-Polystutter]
affects: [PLUGINS.md, modules/registry.yaml, modules/ui/fluted-dial/module.yaml]
tech-stack:
  added: []
  patterns: [placement B with inset twins (hit > .fluted-dial), scale SVG as the hit's last child, --fd-rot on the hit, body pointer-events none, static markup (no template / builder), O-Gain svg hit -> div with the same class / id / data-param]
key-files:
  modified:
    - plugins/O-Texture/{CMakeLists.txt,Source/PluginEditor.cpp,Source/ui/public/index.html,Source/ui/public/css/ouaricon-naturalist.css,Source/ui/public/js/main.js,tests/ui_tip_render_check.js,CHANGELOG.md,.planning/STATUS.md}
    - plugins/O-Gain/{CMakeLists.txt,Source/PluginEditor.cpp,Source/ui/public/index.html,Source/ui/public/js/app.js,CHANGELOG.md,.planning/STATUS.md}
    - plugins/O-Polystutter/{CMakeLists.txt,Source/PluginEditor.cpp,Source/ui/public/index.html,Source/ui/public/js/parameter-bindings.js,CHANGELOG.md,.planning/STATUS.md}
    - PLUGINS.md
    - modules/registry.yaml
    - modules/ui/fluted-dial/module.yaml
decisions:
  - "Every open question took the plan's first option: sizes Texture 64/64, Gain 44/48 + 36/36, Polystutter 32/42 + 26/32 (no step-down needed, no D-09 omit); module wheat flutes on all three; brown ink index and dots; Polystutter hover brightening on the body only, no lift; --fd-turn 0.05s ease on Texture / Polystutter, 0s on Gain; O-Texture STATUS 0.6.2 -> 0.6.4; Polystutter Packaged cell byte-identical; release bundles backed up and swept"
  - "Every dial body takes pointer-events: none (as in B2 / C2); presses land on the hit element; interaction parity holds on all three"
  - "O-Polystutter shipped with a 1x pixel-pair residue (<= 81 px, max 3/255, on lane 1's subdivision circle and SEQ toggle; 0 at 4x; HEAD-vs-HEAD 0): bisection pins it to raster coupling of the fluted body's paint with same-tile content; reported as open question 1, pair.json left at its measured pass: false"
plan_head_before: a52f4090071d997272ddc55b98ed563de3b2182f
plan_head_after: 8625a7ec9881ac3070f3546b2d8b4ad44a8759a1
actuals:
  tokens: 22700
  tasks: 3
  commits: 3
completed: 2026-12-11
duration: 40min
---

# Quick 261211-coz (D2): fluted-dial rollout to the arc and plain knobs: Summary

All 54 knobs on O-Texture (3), O-Gain (3) and O-Polystutter (48) are now the shared fluted dial (modules/ui/fluted-dial 1.2.0, unchanged) inside their unchanged hit elements. O-Gain's value arcs, O-Texture's face and green indicator bar and O-Polystutter's turning walnut knob with its paper stem are gone. Only the index turns (`--fd-rot`); index and dots are brown ink (#3C2F2F). Each plugin was patch-bumped, built, installed, checked with auval and committed in its own temp-index commit. No module commit, no tags, no push.

`commits: 3` is `git rev-list --count a52f4090..HEAD -- plugins/O-Texture plugins/O-Gain plugins/O-Polystutter`; the unfiltered count is 5 because two foreign O-AmbiComp commits (c8539f4e, 949b9a3a) landed in between.

## Per-plugin results

| Plugin | Version | Commit | Drawn / hit per class | Min dot clearance (where) | Facing dots min | check-ui-labels before -> after |
|---|---|---|---|---|---|---|
| O-Texture | 0.6.3 -> 0.6.4 | f8e6bf16 | k64 64 / 64 (inset 0, r 38.5, 11 dots 2.2 / 1.3) x3 | 8.87 px: Brightness dot 0 -> its `.knob-label` | 109.3 px (Brightness <-> Mix) | 88 -> 88 |
| O-Gain | 1.10.1 -> 1.10.2 | acfa7587 | k48 44 / 48 (inset 2, r 26.5, 2 / 1.2) x1; k36 36 / 36 (inset 0, r 21.5, 1.6 / 1) x2 | 1.5 px: Gain top dot -> `#gain-display` (k36 6.9 px, Trim top dot -> `#gain-display`) | 21.8 px (Gain <-> Trim / Target) | 508 -> 508 |
| O-Polystutter | 1.19.1 -> 1.19.2 | 8625a7ec | k42 32 / 42 (inset 5, r 19, 1.6 / 1) x40; k32 26 / 32 (inset 3, r 15.5, 1.4 / 0.9) x8 | 1.1 px: lane 3 pitch MIN dot 3 -> its MIN caption (k42 2.4 px, lane 1 DECAY dot 3 -> its caption) | 13.2 px (MIN <-> MAX) | 172 -> 172 |

The size probe reproduced the planner's table exactly (Texture 64: 8.86; Gain ladder 48:-1.5 46:0.5 44:1.5, k36 6.9; Polystutter k42 ladder 34:0.9 32:2.4, k32 28:0.1 26:1.1). The real-circle after-probes agree, so no step-down and no D-09 omit applied.

Other gates, base -> after (baselines re-measured at HEAD a52f4090 / f8e6bf16, equal to the plan table, no pre-existing failures):
- O-Texture `tests/ui_tip_render_check.js` 335 PASS -> 335 PASS, `== ALL CHECKS PASSED ==`.
- `check-i18n --strict-v2` `ALL CHECKS PASS — 51 localized plugin(s)` on every run; dial-scale selftest exit 0; check-ui-canon (report-only) exit 0, knob write sites differ from canon by design.
- auval -v: aumu OuTx, aufx OGan, aumf OuPs OuDv all `AU VALIDATION SUCCEEDED`.

Negative controls (O-Texture, once):
- `/css/fluted-dial.css` getResource branch removed -> check-ui-labels `FAIL: every requested resource was served — 404: /css/fluted-dial.css`, `== 1 FAILED ==`; restored byte for byte (cmp) -> 88 PASS.
- Tip-check witness pointed back at `#knob-brightness .knob-indicator` in a scratch copy -> `FAIL: [0] js/main.js ran — the brightness dial carries a JS-written --fd-rot ""`, `== 1 FAILED ==`. The real test file was never edited for this.
- `SAME=1` pair (HEAD vs HEAD) -> 0 px in every view, at 1x and 4x.

## Probe coverage (`coz-probe.js`; after-probe `pass: true` for all three)

- Views: Texture 24 (rest, settings popover, Freeze on, Mix value entry x 3 langs, plus Tab-walk focus views), Gain 72 (rest + 11 i18n states x 3 langs + focus views), Polystutter 21 (rest + 3 i18n states + lane 1 switched, tape bypass, lane2_decay entry x 3 langs).
- Layout: rect delta 0 px for every box outside the hit subtrees and for every hit box; scroll metrics equal; DOM counts bodies = scales = hits (3 / 3 / 48); each body and scale centred on its hit within 0.01 px and at the class size; every scale SVG is the hit's last child.
- Dots: real circles vs every painted box, neighbouring bodies and dots, painted outlines and Tab-walk focus rings; own-dot clip margins >= 11 px (Polystutter `.lanes-section`), Texture 61.6, Gain 95.5.
- Interaction parity with the previous version (values, readouts, angles within 0.5 deg; host 0 / 0.25 / 1 -> -135 / -67.5 / +135):
  - Texture brightness, mix, outputLevel: drag, double-click value entry, Alt-click reset (0.5 / 1.0 / 0.75 defaults), host.
  - Gain gain_offset, trim, target_level: drag, double-click reset to 0.5, wheel (+0.02), host.
  - Polystutter lane1_repeats, lane2_pitch_rand_min (each with its lane switched on first), mix_wet: drag, double-click entry, Alt-click, host.
- Hover / press: every scale circle moves 0 px; `.fluted-dial` transform none; hit transform and filter none. Body filter `brightness(1.1)` on Polystutter hover only, none at rest and on the other two.
- Colours: index and first dot rgb(60, 47, 47) on all three.
- Opacity parity per dial in every view (Polystutter dimmed lanes and tape bypass included).

## Same-session pixel pair (`coz-pair.js`)

- O-Texture: 0 px outside the dial masks, en / fr / zh-Hans, 1x and 4x. SAME 0.
- O-Gain: 0 px, all views, 1x and 4x. SAME 0.
- O-Polystutter: 4x 0 px in every view. 1x: en rest 7 px, lane 1 switched 81 px (all three languages), max channel delta 3/255, on `#lane1_subdivision` (the subdivision circle) and `#seq_toggle`. SAME 0, so the change causes it. Bisection (1x en, lane 1 switched; `dbg-pair.js`, details in `pair-analysis.json`):
  - old paint vs new paint: 81; old paint vs empty: 0; new paint vs empty: 98;
  - new body only vs empty: 81; new scale only vs empty: 0; new paint without box-shadow vs empty: 98;
  - empty vs empty: 17 px on the top bar, which appear whenever the OLD knob paint is hidden.
  - So the fluted body's paint couples with the raster of other content in the same 1x tile, and the old knob paint couples the same way with the top bar. No element moved (rects 0 px). It is the same class as C2's GrainScatter (4x) and B2's IntonationPad (1x), both shipped and reported. `pair.json` is left as measured (`pass: false`, worst 81). See open question 1.

## Builds

- `build-and-install.sh` in the background, exit 0 each. auval lists `O-Texture-dev` (aumu OuTx), `O-Gain-dev` (aufx OGan), `O-Polystutter-dev` (aumf OuPs). AU versions 0.6.4 / 1.10.2 / 1.19.2.
- Every installed AU and VST3 binary contains the module stylesheet (`fd-cap-edge`), `--fd-rot`, `fluted-dial-pointer` and the `> .fluted-dial` twin.
- O-Texture ONNX: in both the AU and the VST3, `Contents/Frameworks/libonnxruntime.1.19.2.dylib` is a regular file and `libonnxruntime.dylib` a symlink to it; `otool -L` lists `@rpath/libonnxruntime.1.19.2.dylib`, LC_RPATH is `@loader_path/../Frameworks`, no anira dylib; `auval -v aumu OuTx OuDv` succeeds.
- **Release bundles backed up** (untracked, not committed, not copied back): unsuffixed `O-Gain.component` / `O-Gain.vst3` **1.9.5** -> `backups/O-Gain/installed-release-1.9.5/`; `O-Polystutter.component` / `O-Polystutter.vst3` **1.15.0** -> `backups/O-Polystutter/installed-release-1.15.0/`. Each copy was checked (Info.plist version, size, universal Mach-O). build-and-install.sh then swept the originals (`Sweeping ALTERNATE-variant` warnings for AU and VST3). O-Texture had no unsuffixed bundle.

## In-flight verdicts

- HEAD a52f4090 at start; the three trees were untouched since the plan (last commits d82f56a3 / c1808831 / 5d5d8cac). All three IN; nothing staged; no foreign edits on any plugin path at any point.
- Every commit: 11 / 9 / 9 files (own + 3 shared), built on a temp index from the HEAD of the moment (OLD a52f4090 -> c8539f4e at commit time, f8e6bf16, 949b9a3a), `update-ref` guarded; post-assertion passed (no shared-file worktree line names the plugin; the 5 foreign registry hunks @198/457/525/663/732 remain uncommitted). STATUS numstat `1 1` each. SAF gitlink b6fe1882 unchanged. Registry header 1.5.46 -> 1.5.49.
- No module-drawn dial exists on these pages (no `ref-knob` / effects-unit / tuning-panel markup), and no module CSS / tools commit landed during the run.

## Deviations from Plan

1. **[Rule 3 - tooling] SVG hit boxes.** O-Gain's before-run hits are `<svg>` elements, which have no `offsetWidth`; the probe fell over (`elementFromPoint` non-finite). It now uses the bounding box for a hit without an offset box (an SVG hit never rotates). The rect map keys hit elements as `hit:N` so the svg -> div tag change does not read as a missing / extra box. Scratch tooling only.
2. **[Rule 1 - tooling] Hit-own scroll entry on O-Gain.** The old `<svg>` hit is UA `overflow: hidden`, so the probe recorded its own (non-scrolling) box as a clip container; the new div is `overflow: visible`. The compare now skips only `hit:N` leaf entries (108 on Gain, 0 elsewhere); every ancestor scroller and the document are still compared and equal.
3. **[Rule 1 - tooling] O-Polystutter lane dials are inert at rest in the stub.** Every `.lane-container` starts `lane-disabled` (pointer-events none, dimmed), so the first before-run interaction on lane1_repeats / lane2_pitch_rand_min was vacuous. Those two interaction dials now switch their lane on first (`pre`), and the before run was repeated. The plan's extra state "lane 1 off" actually switches lane 1 ON; with the default off state at rest, both lane states are measured.
4. **Probe watermark rule.** Own opacity < 0.5, pointer-events none, positioned, no own text, not a control (the planner's fix); fixed pseudo-elements are handled. Excluded: Gain `img.shell-decoration`; Polystutter `div.bug-lane`, `div.progress-bar`, the `seq-disabled` sequencer section; Texture `canvas#xy-pad.frozen::before`; floating layers (gear, popovers, preset bar, tooltip).
5. **O-Polystutter pixel pair** not 0 at 1x (above). The plan's Task 3 verify therefore prints `FAIL` on its `pair.json` clause. With that clause and the SUMMARY clause removed, the same verify line passes (`verify3x.sh`). Tasks 1 and 2 verify lines pass verbatim.
6. **Wording:** zero insets are written `inset: 0`; CHANGELOG Testing lines carry a pixel-pair sentence (Polystutter's states the 1x residue) and Polystutter's Alt-click is noted as a stub no-op.

## Pointer-events

- O-Texture binds pointerdown + setPointerCapture on `.knob`; bindAltReset (capture on the container) checks only `knob-value-input`; tooltips use `closest('[data-tip]')`. The old `.knob-bg` / `.knob-indicator` took pointer events; with the body at none, the target is the `.knob` itself.
- O-Gain binds mousedown / dblclick / wheel on the hit; tooltips `closest('[data-tip]')`.
- O-Polystutter's Alt capture uses `knobElement.contains(e.target)`, which holds for the hit itself.
- No code compares the event target with a dial child. Parity runs and the tip check pass.

## Facing-dot pairs under 3 px

None. Minimums: Texture 109.3, Gain 21.8, Polystutter 13.2 px.

## Test files changed

- `plugins/O-Texture/tests/ui_tip_render_check.js`: the [0] module-ran witness reads `#knob-brightness`'s `--fd-rot` (`/deg$/`); still one check, 335 PASS; negative-controlled once.

## Open questions (all applied as the plan's first option unless new)

1. **New:** O-Polystutter 1x pixel pair: <= 81 px of +-3/255 on lane 1's subdivision circle and SEQ toggle, caused by the fluted body's paint sharing a raster tile (0 at 4x, rects 0). Accept as raster noise, as in C2 / B2, or investigate further?
2. O-Gain: green / amber value arcs gone; all three indexes brown, Gain distinct by size (44 vs 36). Alternative: per-dial `--fd-ink`.
3. O-Gain dots in --brown-text on the bare paper image (page text there is black `--ink`). Alternative: `--fd-scale-ink: var(--ink)`.
4. O-Gain keeps the `knob-svg-container` class and `svgId` names on the div hits (handlers byte-identical). Alternative: rename.
5. Module wheat flutes on all three. Alternatives: Texture's old face gradient, Polystutter's walnut tones.
6. O-Polystutter hover brightening on the body only; no lift added.
7. Consumerless tokens kept: Polystutter `--knob-shade` / `--knob-rim`, Texture `--knob-ring`.
8. `--fd-turn` 0.05s ease on Texture / Polystutter, 0s on Gain.
9. O-Polystutter at 32 / 26: the captions sit 2 px above the hits, so 34 / 28 would leave 0.9 / 0.1 px.
10. O-Gain Gain dial at 44 (46 leaves 0.5 px to the display).
11. O-Texture STATUS 0.6.2 -> 0.6.4 directly.
12. Release-branded O-Gain 1.9.5 / O-Polystutter 1.15.0 were swept, with copies in backups/. Copy them back?
13. O-Polystutter PLUGINS.md Packaged cell kept byte-identical (`v1.12.4 — repackage pending`).
14. Bipolar dials (Gain, Trim, Polystutter filter / pan / pitch, Texture brightness) carry full scales; no centre mark exists.
15. O-Polystutter minis at the 26 px floor read 1.1 px with real circles; no D-09 omit was needed.
16. **New:** Alt-click on O-Polystutter is a no-op in the browser stub in both versions (defaults come from a native call); parity holds, but the reset itself needs a DAW check.
17. Hands-on DAW check for all three is still owed.

## Reusable scripts and screenshots

Scripts in `/private/tmp/claude-501/s/966688690358/scratchpad/coz/`:
- probe and pixel tools: `coz-probe.js` (size / before / after; own-opacity watermark rule, fixed pseudos, `dot` angle family, svg hit boxes, `hit:N` rect keys, hit-own scroll skip, body filter assertions), `coz-pair.js` (writes `pair.json`; `SAME=1` writes `pair-same.json`), `dbg-pair.js` (env BEFORECSS / AFTERCSS / VIEWS / DSF), `whatat.js`, `pe.js` / `pe2.js` (pointer-events chain).
- conversion: `coz-convert-O-Texture.js` (env D), `coz-convert-O-Gain.js` (env G / S), `coz-convert-O-Polystutter.js` (env M / N / OMIT_MINI); all-or-nothing with `DRY=1`, on `coz-edit.js`.
- release bookkeeping: `coz-changelog.js` (cl.pair, cl.testing), `coz-shared.js` (PLUGINS.md cells 3 and 5 by column; 7- or 8-field rows, other cells asserted), `coz-commit.sh`, `coz-build.sh` (release-bundle backup, auval -v by config code, O-Texture ONNX checks).
- config, gates and verify: `mkcfg.js` -> `coz-config.json`, `coz-base.sh` (outputs in `gates-base/`, `gates-after/`), `verify.sh <1|2|3>` (the plan's verify lines), `verify3x.sh`, `nc-tex-tip.js` (witness NC copy).
- records: `ledger.tsv`, `notes.md`, logs `base-/before-/size-/after-/after-gates-/pair-/pair-same-/build-<P>.log`, `verify-<n>.log`.

Screenshots (untracked), each with before / after 1x + 4x captures, `before-/after-crop-*-4x.png`, `pair-*-4x.png` sources, `sizes.json`, `before-probe.json`, `after-probe.json`, `pair.json`, `pair-same.json`, `pair-report.json`:
- `plugins/O-Texture/.planning/improvements/261210-fluted-dial/`
- `plugins/O-Gain/.planning/improvements/261210-fluted-dial/`
- `plugins/O-Polystutter/.planning/improvements/261210-fluted-dial/` (also `pair-analysis.json`)

Backups (untracked): `backups/O-Texture/v0.6.3/`, `backups/O-Gain/v1.10.1/`, `backups/O-Polystutter/v1.19.1/`, plus the release bundles above.

## Known Stubs

None.

## Self-Check: PASSED

- Commits f8e6bf16, acfa7587, 8625a7ec are ancestors of HEAD; no tag on any of them; nothing pushed.
- The three plugin trees, PLUGINS.md and module.yaml are clean against HEAD (only untracked improvements folders); registry.yaml holds the 5 foreign hunks only; nothing staged.
- `verify.sh 1` PASS, `verify.sh 2` PASS, `verify.sh 3` FAIL only on `pair.json` (and, at the time, the SUMMARY's absence); `verify3x.sh` PASS.
