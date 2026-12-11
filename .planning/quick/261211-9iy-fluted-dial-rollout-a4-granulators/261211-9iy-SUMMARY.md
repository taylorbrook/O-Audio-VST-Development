---
phase: quick-261211-9iy
plan: 01
subsystem: ui
tags: [fluted-dial, webview, rollout, batch-261211-9iw, A4]
status: complete
requires: [modules/ui/fluted-dial 1.2.0]
provides: [fluted dials on O-Granulator, O-GranulatorInstrument]
affects: [PLUGINS.md, modules/registry.yaml, modules/ui/fluted-dial/module.yaml]
tech-stack:
  added: []
  patterns: [placement A-lift + inset (hit .knob keeps handlers; body + class scale as last child), lg twin "> .fluted-dial", --fd-rot on the hit element, body-only hover lift + brightness, focus ring offset 5 (k40) / 0 inside the dots (k52), analytic svg.arc (mod ring / ring dot / drop ring / bipolar tick) as dot obstacles, dots in caption ink on a dark page]
key-files:
  modified:
    - plugins/O-Granulator/{CMakeLists.txt,Source/PluginEditor.cpp,Source/ui/public/index.html,CHANGELOG.md,.planning/STATUS.md,tests/ui_binding_probe.js,tests/ui_frontend_check.js}
    - plugins/O-GranulatorInstrument/{CMakeLists.txt,Source/PluginEditor.cpp,Source/ui/public/index.html,CHANGELOG.md,.planning/STATUS.md,tests/ui_binding_probe.js,tests/ui_frontend_check.js}
    - PLUGINS.md
    - modules/registry.yaml
    - modules/ui/fluted-dial/module.yaml
decisions:
  - "All open questions took the plan's first option: k40 36 px in 40 with the focus ring at offset 5, macros 52 px with offset 0; dots --ink-2, index module brown on the bone cap; flutes / rim / cap from the dark knob tokens; G STATUS gains only `version: 1.2.1`; hover keeps brightness(1.18) on the body"
  - "O-GranulatorInstrument body gets pointer-events: none so a press still targets the .knob (binding probe VE4); O-Granulator 1.2.1 shipped without it (no G code reads event.target for knobs)"
  - "Probe size mode reproduced the planning table exactly (k40 36 / 1.5 px, k52 52 / 2.8 px, 13 / 16 D-07 omits, no D-09 case)"
plan_head_before: 9207893d2cb33e5baaccaf476244da0eafa72ef5
plan_head_after: 372ed846d429ed0c798a9c6a95288464bf810104
actuals:
  tokens: 154000
  tasks: 3
  commits: 2
completed: 2026-12-11
---

# Quick 261211-9iy (A4): fluted-dial rollout to O-Granulator and O-GranulatorInstrument: Summary

All plugin-drawn knobs on both granulators (G 136, GI 185, reverb knobs included) are now the shared fluted dial (modules/ui/fluted-dial 1.2.0, unchanged) inside their unchanged `.knob` hit elements. The dark conic seed body, bone core, stem, value track and value arc are gone. The modulation ring, its moving dot, the drop ring and the bipolar centre tick stay in svg.arc exactly as before. Only the index turns (`--fd-rot`). Each plugin was patch-bumped, built, installed, checked with auval and committed on its own. No module commit, no tags, no push.

## Per-plugin results

| Plugin | Version | Commit | Drawn / hit per class | Omits (D-07) | Min dot clearance (where) | Facing dots min | check-ui-labels before → after |
|---|---|---|---|---|---|---|---|
| O-Granulator | 1.2.0 → 1.2.1 | a4f52247 | k40 36 / 40 (inset 2, r 21.5, dots 1.6/1) ×132; k52 52 / 52 (inset 0, r 31, dots 2.2/1.3) ×4 | 13 bipolar (s1-4 pan / pitch / window skew, env gain): index 3 | k40 1.5 px: s1_pitch_rand's dot → its own ring-dot path (rR ± 2.4); k52 2.8 px: macro dot 3 → its caption | 27.0 px (s1_position ↔ s1_spray) | 466 → 466 |
| O-GranulatorInstrument | 1.3.3 → 1.3.4 | 372ed846 | same classes, k40 ×181 (incl. 20 n5, 4 rec-dim, hdr, 17 choice), k52 ×4 | 16 bipolar (s1-4 pan / pitch / scan rate / window skew): index 3 | k40 1.5 px (same pair, en rest); k52 2.8 px (macro caption) | 12.0 px (FX feedback row, s1_feedback ↔ s1_fb_low_cut) | 2146 → 2146 |

Other gates, base → after (all exit 0 with their ALL line):
- G: ui_binding_probe `ALL PASS (220 / 220 both ways)` → same; ui_frontend_check 72 → 72; preset_name_fit 8 → 8.
- GI: ui_binding_probe 49 PASS, `ALL PASS (293 / 293 both ways; value entry 15 / 15; …)` → same; ui_frontend_check 177 → 177; ui_factory_picker_check 23 → 23; ui_preset_menu_check 28 → 28; preset_name_fit 12 → 12.
- `check-i18n --strict-v2` `ALL CHECKS PASS — 51 localized plugin(s)` before and after; dial-scale selftest exit 0.
- `check-ui-canon` report-only, exit 0. The knob write sites differ from canon by design.
- GI check-ui-labels baseline took 12 min, not 28, at HEAD 9207893d. The GI tree was unchanged until the conversion, so no repeat was needed.

After-probes passed for both (`plugins/<P>/.planning/improvements/261210-fluted-dial/after-probe.json`, `pass: true`):
- **Coverage:** en / fr / zh-Hans × rest, every `tests/i18n-states.json` state (G 10, GI 50, cumulative), the extra states (mod-armed with drop-hover, routed mod1 → output_gain at 0 / 0.5 / 1, stream 2 off; GI also `rec-nosc`) and one keyboard-focused view per class. That is G 54 views and GI 177.
- **Layout:** max rect delta 0 px over every box outside the hit subtrees (svg.arc box included); scroll metrics, hit tests, per-dial opacity and `.knob` filter strings equal (G 2880 / GI 10104 samples). DOM counts 136 / 185 bodies and scales, each centred on its hit and drawn at the class size.
- **Dot obstacles** are every painted box, the neighbour dials' bodies, dots and ring annuli, and, modelled analytically per dial, its own mod ring band + ring-dot path + drop ring (rR ± 2.4 on data-dest cells) and its bipolar tick. Clip margin is 21.9 px. The closest floating layer is the gear button, 36.6 px away.
- **Focus rings:** k40 band 25–26 at offset 5, 1.9 px outside the dots; k52 band 26–27 at offset 0, 1.8 px inside the dots.
- **Interaction parity with the previous version**, on output_gain (hdr, routed), s1_pan (bipolar), macro1 (k52) and a choice dial (G s1_density_sync, GI s1_scan_mode). Checked: drag, Shift fine drag, host value push (-135 / -67.5 / +135; choice -135 / -60 or 0 / +135), label-click value entry, dial double-click, Alt-click, wheel, ArrowUp ×3, plus the mod chain:
  - drag the LFO 1 chip onto output_gain: the drop-hover and drop ring show at opacity 1 and stroke 2.4, and a route is created;
  - Alt-drag 20 px raises the depth from 0.70 to 0.79 while the main value stays at 0.8;
  - the ring paths and ring-dot coordinates are byte-equal to the previous version.
- **Lift:** body `matrix(1.05…) brightness(1.18)` on hover and `matrix(0.98…)` on press; the hit transform stays none; scale circles moved 0 px. On an off (stream 2) dial the body filter stays none and the hit keeps `saturate(0.4) brightness(0.8)`, as before.
- **Colours:** index rgb(60, 47, 47); dots = computed `--ink-2` rgb(201, 187, 162).

Same-session pixel pair (`9iy-pair.js`: HEAD blobs and worktree served side by side in one browser, en / fr / zh-Hans × rest, both focus views, FX, Mod, routed (+ GI Voice), 1x and 4x):
- **G:** 0 px outside the dial masks in every view.
- **GI:** 0 px everywhere except one 1x view per run with 9 px on the top-right border corner of `select#combo-grain_limit` (en fx in runs 1 and 3, en ring-k52 in run 2). A HEAD-vs-HEAD control run shows the same 9 px at the same corner in two views, so this is renderer noise, not the change.
- Live telemetry areas are masked on both sides, because they differ HEAD-vs-HEAD: G `#onset-view`, `#outmeter` and the dock chips; GI all canvases and the dock chips. The control runs are recorded in `pair-same-*.log`.

Builds (`build-and-install.sh`, background, exit 0):
- auval lists `aufx OuGn OuDv O-Granulator-dev` and `aumu OuGI OuDv O-GranulatorInstrument-dev`.
- Installed AU and VST3 both contain the module stylesheet (`fd-cap-edge`), `--fd-rot`, `fluted-dial-pointer` and the body-lift rule. GI's binary also has the pointer-events rule.
- AU versions are 1.2.1 / 1.3.4. No unsuffixed or release-variant bundle was present or swept.

## In-flight verdicts (Task 1 step 0, HEAD 9207893d)

- Both plugin heads were as planned: e77d29c8 (G) and f5c66eaf (GI). `git status` showed only GI's pre-existing untracked `.planning/stages/3-gui/gate-report.json`, which was never staged. It is still untracked at the end.
- PLUGINS.md: G `✅ Working 1.2.0`, GI `📦 Installed 1.3.3` (not 🚧). STATUS stage 4 for both.
- fluted-dial 1.2.0, css/tools unchanged, selftest green. Registry header was 1.5.37 at start and is 1.5.39 after the two commits. The five foreign worktree hunks (@198 / 457 / 525 / 663 / 732) are still uncommitted.
- Mid-run, the O-AmbiComp session edited its own plugin files and its PLUGINS.md row (0.7.0 → 0.7.1). Neither entered a commit: the PLUGINS.md blobs are HEAD's plus my row only, and the AmbiComp row stays as a worktree diff.

## Batch-M verdict

Neither page imports, links or serves anything from reverb-unit: no `rev-` markup, no module import other than juce/index.js, i18n.js and the preset manager, and no getResource branch. PluginEditor.cpp only names the `reverb_*` parameter relays. The reverb knobs were plugin-drawn `.knob-cell` dials and were converted here. **No module-drawn dials; nothing deferred to batch M for these two plugins.**

## Test files changed (the plan's decision 10 edits only)

- Both `tests/ui_binding_probe.js`: `H.stem` reads the knob's `--fd-rot` (one comment line added); the header comment reads "stem (--fd-rot)".
- G `tests/ui_frontend_check.js` [6]: 9 → 10 SOURCES.
- GI `tests/ui_frontend_check.js` [6]: 10 → 11 UI SOURCES and 11 → 12 bare-path comparisons ("/" + 11 files).

Negative controls, each once, each restored byte for byte and re-passed:
- G getResource branch removed: check-ui-labels FAILs `404: /css/fluted-dial.css`, and frontend [6] FAILs `every SOURCE has a granulatorUiResource branch — fluteddial_css`.
- Frontend count reverted (G 9, GI 10): [6] FAIL.
- `H.stem` pointed back at the removed stem: G binding probe exits 76 with host → UI 96 / 220; GI exits 76 with liveness 108 / 293.

## Pre-existing failures

None. Every gate exited 0 with its ALL line at baseline.

## Deviations from Plan

### Auto-fixed issues

**1. [Rule 1 - Bug] O-GranulatorInstrument: binding probe VE4 failed after the conversion**
- **Found during:** Task 2 C7 (47 PASS, `1 FAILED … value entry 14 / 15`).
- **Issue:** VE4 checks its own stimulus by asserting that the preventDefault'ed pointerdown targeted `knob-s1_scan_mode`. The new `.fluted-dial` body (which, unlike the old stem, takes pointer events) became `event.target`, with an empty id.
- **Fix:** dial CSS only. `.knob > .fluted-dial` gets `pointer-events: none`, with one comment clause, so every press targets the `.knob` as before. The after-probe, pair, all GI gates (labels 2146, binding 49 / 293) and the build were re-run on the fixed tree.
- **Files:** plugins/O-GranulatorInstrument/Source/ui/public/index.html. **Commit:** 372ed846.

**2. O-Granulator 1.2.1 (a4f52247) was committed before this was found and does not carry the rule.** In G, a knob press's `event.target` is now the body div. No G code reads it: the dismissers and tooltips use `contains` / `closest`, which resolve the same. G's gates (no VE4-style check) and its interaction parity all pass. See open question 9.

### Tooling (scratch only)

- `9iy-probe.js` extends `9ix-probe.js` with:
  - the analytic svg.arc model (excluded from obstacles and from rect children; svg.arc box kept);
  - a ring-inside-the-dots gap rule for k52, in size and after mode;
  - `rings[].pre`, choice-dial host / readback, the Shift drag and the mod chip drop + Alt-drag chain;
  - an off-cell hover check, the body filter on hover, per-dial filter parity, a literal index colour, and hover crops.
- `9iy-pair.js` gained state views, ring `pre`, live-telemetry masks and a `SAME=1` HEAD-vs-HEAD control mode.

### Size deviations

None. Every class drew at its planned size.

## Facing-dot pairs under 3 px

None. Minimums: G 27.0 px, GI 12.0 px (FX feedback row), macros 31.4 px.

## Contrast (WCAG ratio)

- Dots `--ink-2` #C9BBA2 measure 9.6:1 on the plate #1A1510 and 10.0:1 on the ground #14100C. Brown #3C2F2F on the plate would be 1.4:1.
- Index #3C2F2F on the bone cap measures 8.0:1 on `--knob-core` #DCCBAA, 10.9:1 on the cap highlight #FBEBCB and 7.6:1 on the cap shadow #D8C5A7.

## Open questions (all applied as the plan's first option)

1. **k40 focus ring:** at offset 5 it is 1.9 px outside the dots. While a routed dial has focus, the 1 px ring overlaps that dial's own mod-ring band (and the ring-dot path, which the probe reports as -1.4 px). Macro rings at offset 0 hug the dial edge, 1.8 px inside the dots. The alternative is k40 34 px with offset 4 kept.
2. **Dot colour:** `--ink-2`, not brown, because brown measures 1.4:1 on the dark plates. The index is module brown on the bone cap.
3. **Body palette:** dark flutes (`--knob-seg-1` / `--knob-ring`), `--knob-border` rim, bone `--knob-core` cap. The 4x crops show the flutes legible at 36 px. The alternative is the module's wheat flutes.
4. **O-Granulator STATUS:** only `version: 1.2.1` was inserted after `status:` (numstat 1 0). GI STATUS changed only its version line (numstat 1 1). `last_updated` and `next_action` are untouched.
5. **Hover brightness:** 1.18 is kept on the body. In the 4x hover crops the cap highlight goes near-white cream but does not wash out, and the index stays clear. The alternative is scale-only.
6. **Stream colour** no longer shows on the dials (value arc removed). It remains on the stream heads, switches, pills and chips.
7. **Focus ring over the mod ring** (see 1): accepted as a transient overlap of two decorations.
8. **mod-armed dimming** (`brightness(0.75)` on non-dest `.knob`) now also dims the dots. Filter strings are equal to before.
9. **New:** should O-Granulator get the same `pointer-events: none` body rule in a later patch, for event-target parity with GI and with 1.2.0? There is no functional difference today.

## Still owed

Hands-on DAW check (Logic / Reaper) for both plugins. STATUS `next_action` is intentionally unchanged.

## Reusable scripts and screenshots

Scripts in `/private/tmp/claude-501/s/966688690358/scratchpad/9iy/`:
- probe and pixel tools: `9iy-probe.js` (size / before / after), `9iy-pair.js` (same-session pair; `SAME=1` = noise floor), `whatat.js`;
- conversion: `9iy-convert.js` (both plugins, all-or-nothing), `9iy-edit.js`;
- release bookkeeping: `9iy-cl.js` (CHANGELOG), `9iy-shared.js`, `9iy-commit.sh`, `9iy-build.sh`, `mkmsg.sh`;
- config and gates: `mkcfg.js` → `9iy-config.json`, `gates.sh` (outputs in `gates-base/`, `gates-after/`);
- records: `ledger.tsv`, `notes.md`, and the logs `before-/size-/after-/pair-/build-<P>.log`.

Screenshots (untracked):
- `plugins/O-Granulator/.planning/improvements/261210-fluted-dial/`
- `plugins/O-GranulatorInstrument/.planning/improvements/261210-fluted-dial/`

Each holds:
- before / after 1x and 4x captures (rest, focus views, and the per-plugin tab and state shots);
- `after-crop-*-4x.png`: k40, k40 hover, bipolar, bipolar hover, routed, k40 focus, k52, k52 hover, k52 focus;
- the same-session pairs `pair-*-4x.png`;
- `sizes.json`, `before-probe.json`, `after-probe.json` and `pair-report.json`.

## Known Stubs

None.

## Self-Check: PASSED

- Both commits are ancestors of HEAD: a4f52247, 372ed846. `git rev-list --count 9207893d..HEAD` = 2. Each lists exactly 10 files, and neither is tagged.
- The `<automated>` verify lines of Tasks 1, 2 and 3 each ran in full and exited 0. Task 2's included a third GI check-ui-labels run: 2146.
- Both plugin trees are clean against HEAD. Only the untracked improvements folders and GI's gate report remain. The SAF gitlink is b6fe1882, unchanged.
