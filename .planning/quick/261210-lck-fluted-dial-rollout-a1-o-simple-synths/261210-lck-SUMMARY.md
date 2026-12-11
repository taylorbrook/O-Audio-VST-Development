---
phase: quick-261210-lck
plan: 01
subsystem: ui / fluted-dial rollout A1 (seed house)
status: complete
tags: [fluted-dial, webview, ui, rollout, O-simpleFM, O-simpleSampler, O-simpleAdditive, O-simplePhysicalModelSynth, O-simpleSubtractive, O-simpleGrain]
requires: [261210-lci (A-lift, 5b356520), 261210-lcj (module 1.1.0, 305823fe)]
provides: [six O-simple synths on the shared fluted dial, fluted-dial 1.2.0 (dial-scale.js --omit), reusable A-lift rollout tooling]
affects: [modules/ui/fluted-dial, modules/registry.yaml, PLUGINS.md]
tech-stack:
  added: []
  patterns: [placement A-lift with a per-class placement-B inset, per-class sizing, decision-9 dot omission]
key-files:
  created: []
  modified:
    - plugins/O-simple{FM,Sampler,Additive,PhysicalModelSynth,Subtractive,Grain}/{CMakeLists.txt,Source/PluginEditor.cpp,Source/ui/public/index.html,Source/ui/public/css/styles.css,Source/ui/public/js/app.js,CHANGELOG.md,.planning/STATUS.md}
    - modules/ui/fluted-dial/tools/dial-scale.js
    - modules/ui/fluted-dial/README.md
    - modules/ui/fluted-dial/module.yaml
    - modules/registry.yaml
    - PLUGINS.md
decisions:
  - "O-simpleGrain converted (decision 9), not skipped: amp Attack keeps the 42 px class size and its scale omits only dot 3 (centre/top), which sits under the ADSR toggle"
  - "Generator support for decision 9 landed as fluted-dial 1.2.0 (dial-scale.js --omit <i,j>), its own module commit before O-simpleGrain; default output byte-identical to 1.1.0"
  - "Probe freezes SMIL-animated SVGs at t = 0 (O-simplePhysicalModelSynth loop diagram moved with time and showed a 10.8 px false rect delta)"
metrics:
  duration: "~58 min (23:37 - 00:35 local)"
  completed: 2026-12-11
actuals:
  tokens: 45452
  tasks: 3
  commits: 7
plan_head_before: 15b9d4e2e668845a012820faed181f734b75fd3b
plan_head_after: 38437962b9052f278c95f4aa1c05f7cf856aebe9
---

# Phase quick-261210-lck Plan 01: Fluted-dial rollout A1 (six O-simple synths) Summary

All six seed-house O-simple synths now draw the shared fluted dial in placement A-lift. Each size class draws at the largest even size that keeps every dot at least 1.0 px clear in en / fr / zh-Hans across every gate state. Nothing outside the dials moves: the rect delta is 0 px in every view. O-simpleGrain's amp Attack drops one dot under the ADSR toggle (decision 9). Each plugin was built, installed and committed in its own temp-index commit. No tags were created.

## Commits

| # | Commit | Subject |
|---|--------|---------|
| 1 | 2ef6f0e4 | improve: O-simpleFM v1.6.3 |
| 2 | 843fbb81 | feat(modules/ui): fluted-dial 1.2.0 - dial-scale.js --omit |
| 3 | 48ca4fa9 | improve: O-simpleSampler v1.7.1 |
| 4 | 6066bb20 | improve: O-simpleAdditive v1.4.5 |
| 5 | bc889913 | improve: O-simplePhysicalModelSynth v1.5.2 |
| 6 | d3804d6f | improve: O-simpleSubtractive v1.7.6 |
| 7 | 38437962 | improve: O-simpleGrain v2.1.1 |

No other session committed during the run, so HEAD never moved under the temp index. Each `update-ref` was guarded on its OLD HEAD. The registry header went from 1.5.6 to 1.5.13, one bump per commit. The 5 foreign registry hunks (@198/457/525/663/732) remain uncommitted in the worktree. Nothing at or under plugins/O-Orbit/libs/SAF was committed.

## Per-plugin results

| Plugin | Dials | Drawn / r / inset (base, sm) | Min dot clearance (pair) | Rect delta | Hover / press circle delta | Labels PASS before / after | Interaction | auval | Binary hits (AU / VST3: body-lift, pointer) | Commit |
|---|---|---|---|---|---|---|---|---|---|---|
| O-simpleFM 1.6.2 -> 1.6.3 | 15 (7 + 8) | 50 / 30 / 3; 44 / 26.5 / 2 | 1.5 (modAttack top dot -> Modulator Envelope group rule); base 1.8 | 0 | 0 / 0 (body 50 -> 52.5 / 49) | 214 / 214 | equal | aumu OSiF OuDv O-simpleFM-dev | 1, 22 / 1, 22 | 2ef6f0e4 |
| O-simpleSampler 1.7.0 -> 1.7.1 | 17 (2 + 15) | 50 / 30 / 3; 44 / 26.5 / 2 | 1.5 (Start top dot -> Region rule); base 1.8 (Vintage) | 0 | 0 / 0 | 214 / 214 | equal | aumu OsSm OuDv O-simpleSampler-dev | 1, 24 / 1, 24 | 48ca4fa9 |
| O-simpleAdditive 1.4.4 -> 1.4.5 | 15 (6 + 9) | 46 / 27.5 / 5; 42 / 25 / 3 | 1.0 (ampAttack top dot -> Amplitude Envelope rule, at the limit on real circles); base 2.5 | 0 | 0 / 0 | 130 / 130 | equal | aumu OSiA OuDv O-simpleAdditive-dev | 1, 22 / 1, 22 | 6066bb20 |
| O-simplePhysicalModelSynth 1.5.1 -> 1.5.2 | 14 (10 + 4) | 54 / 32.5 / 1; 46 / 27.5 / 0 | 1.3 (Inharmonicity top dot -> Resonator rule); sm 1.5 | 0 (SMIL frozen) | 0 / 0 | 172 / 172 | equal | aumu OsPM OuDv O-simplePhysicalModelSynth-dev | 1, 21 / 1, 21 | bc889913 |
| O-simpleSubtractive 1.7.5 -> 1.7.6 | 25 (12 + 13) | 48 / 29.5 / 3; 42 / 25 / 2 | 1.5 (subLevel top dot -> "Wave" caption above); sm 2.0 (filterAttack -> filter ADSR canvas) | 0 | 0 / 0 | 172 / 172 | equal | aumu OSiS OuDv O-simpleSubtractive-dev | 1, 32 / 1, 32 | d3804d6f |
| O-simpleGrain 2.1.0 -> 2.1.1 | 22 (5 + 17) | 50 / 30 / 3; 42 / 25 / 3; ampAttack omits dot 3 | 1.0 (grainTilt top dot -> Taper readout); base 1.8 | 0 | 0 / 0 | 424 / 424 | equal | aumu OsGr OuDv O-simpleGrain-dev | 1, 29 / 1, 29 | 38437962 |

Every plugin also passed these checks:
- **Static checks:** check-i18n --strict-v2 (ALL CHECKS PASS, 51 plugins) and dial-scale --selftest (5/5) passed.
- **Canon report:** check-ui-canon ran report-only and exited 0. updateKnobVisual now differs from the canon by design.
- **Interaction:** the probe tested drag, host 0 / 0.25 / 1, readout double-click value entry, dial double-click, Alt-click and wheel. Values, readout text and index angle all matched the previous version. The index read -135 / -67.5 / +135 at host 0 / 0.25 / 1.
- **Hover and press:** the body reached 1.05x on hover and 0.98x on press. The `.knob` transform stayed `none` throughout.

Every class size matches the planning-time table.

**Negative control (FM).** With the `/css/fluted-dial.css` getResource branch removed, check-ui-labels exits 1 with "every requested resource was served — 404: /css/fluted-dial.css". With the branch restored byte for byte, it passes with 214 PASS lines.

## Dials with dropped dots (decision 9)

- **O-simpleGrain amp Attack (`knob-ampAttack`):** the dial sits directly under `button#toggle-adsrEnabled`, with a 0 px gap.
  - **Fit:** at any size down to 36 px the dial does not fit; its fit is 0. The rest of the class fits at 42, set by Tilt.
  - **What was dropped:** at the class size of 42 px, only dot 3 (centre / top) comes within 1.0 px of anything. Its worst clearance is -3.0 px to the toggle, in zh-Hans with state 8.
  - **Result:** the dial draws at 42 px like its neighbours with 6 dots, generated with `--omit 3`. Its remaining dots clear by at least 1.0 px.
  - **Crop:** `plugins/O-simpleGrain/.planning/improvements/261210-fluted-dial/after-crop-ampAttack-4x.png`.

No other one-off case was found. No A1 dial is bipolar (no centre-detent triangle) or stepped with pips, so decisions 7 and 8 did not apply.

## Screenshot / probe folders (untracked)

- /Users/taylorbrook/Dev/VST-development/plugins/O-simpleFM/.planning/improvements/261210-fluted-dial/
- /Users/taylorbrook/Dev/VST-development/plugins/O-simpleSampler/.planning/improvements/261210-fluted-dial/
- /Users/taylorbrook/Dev/VST-development/plugins/O-simpleAdditive/.planning/improvements/261210-fluted-dial/
- /Users/taylorbrook/Dev/VST-development/plugins/O-simplePhysicalModelSynth/.planning/improvements/261210-fluted-dial/
- /Users/taylorbrook/Dev/VST-development/plugins/O-simpleSubtractive/.planning/improvements/261210-fluted-dial/
- /Users/taylorbrook/Dev/VST-development/plugins/O-simpleGrain/.planning/improvements/261210-fluted-dial/

Each folder holds the following:
- **Data files:** `sizes.json`, `before-probe.json` and `after-probe.json` (with `pass`).
- **Renders:** `<before|after>-<rest|stN>-<lang>-<1x|4x>[-s<k>].png`, where scroll stops are added for FM / Sampler `.frame` and the Grain rail (4 stops).
- **4x crops:** `<before|after>-crop-<base|sm>-4x.png` and `after-hover-<id>-4x.png`.

## Reusable scratch tooling (for A2)

These live in /private/tmp/claude-501/s/966688690358/scratchpad/lck/:
- **lck-config.json:** per-plugin values.
- **lck-probe.js:** `<P> size|before|after`.
- **lck-convert.js:** seed-knob -> A-lift, all-or-nothing, with `--omit` support for one-off dials from sizes.json.
- **lck-changelog.js:** writes the CHANGELOG entry and sets the STATUS date.
- **lck-shared.js:** `--worktree | --blob` for PLUGINS.md, registry and module.yaml.
- **lck-commit.sh:** the temp-index commit.
- **lck-build.sh:** waits for other builds, then builds, installs and checks auval, the binaries and the version.
- **lck-cycle.sh:** `<P> pre|post` chains C1-C4 / C5-C7.
- **crop-one.js:** 4x crop of a dial's group.
- **commit-module.sh:** the module commit.
- **Records:** `ledger.tsv` and `notes.md`.

The probe and the shared/commit scripts are family-independent. lck-convert.js is specific to the seed-knob family: it uses exact-match anchors for the stem rule and the stem write.

## Deviations from Plan

1. **[Decision 9 overrides plan] O-simpleGrain converted instead of skipped.**
   - The outlier rule in lck-probe.js `size` now marks a one-off dial (one that needs more than 4 px less than the next-tightest dial) instead of skipping the plugin.
   - It records the dots to omit at the class size, and lck-convert.js generates that dial with `--omit`.
2. **[Rule 3, constraint] fluted-dial 1.2.0 module commit (843fbb81) for `--omit`.**
   - Landed before O-simpleGrain. Default output is unchanged: 50/30 is byte-identical to 1.1.0.
   - The selftest gained an `--omit` case.
   - The stylesheet is untouched, so its header comment still reads 1.1.0.
   - CHANGELOGs from Sampler on cite "module 1.2.0"; FM's cites 1.1.0.
3. **[Rule 1] Probe false positive on O-simplePhysicalModelSynth.**
   - The loop diagram's SMIL `animateTransform` moved with time, which gave a 10.8 px rect delta that the dials did not cause.
   - The probe now freezes animated SVGs at t = 0 (`pauseAnimations(); setCurrentTime(0)`).
   - The plugin was restored with `git restore`, then the before probe, convert and after probe were re-run. The result was a 0 px delta.
   - The three plugins probed earlier read 0 px without the freeze.
4. **[Rule 1] Probe press check.** The first FM run compared the pressed width with the hovered width. It now compares with the rest width.
5. **Date rollover.** The run crossed midnight. CHANGELOG headings, STATUS `last_updated`, PLUGINS.md and the registry use 2026-12-11.
6. **Baselines.** All labels baselines equal the planning values. The foreign registry hunk list reads @732 where the plan recorded @730.
7. **Additive sm class.** The real circles measure exactly 1.0 px at 42, so the class did not step down to 40.

## Open questions for the user

1. **Index ink:** the index uses O-Tapestop's `--brown-text` mapping (decision 10 confirms brown ink). The old stem was `--green-darkest`. Nothing to change unless you prefer otherwise.
2. **Whole-class sizing:** O-simpleSubtractive's 12 base dials draw at 48 because 4 second-row dials need it. O-simpleAdditive's base class draws at 46 inside 56 px hit areas. Both follow decision 11; flag if a row looks too small.
3. **Grain's amp Attack:** it now shows 6 dots, with the top one missing under the ADSR toggle. Please confirm by eye.
4. **WKWebView:** the 42-44 px flutes should be checked in a DAW (Chromium renders only so far).

## Known Stubs

None.

## Self-Check: PASSED

- All 7 commits are ancestors of HEAD.
- The plan's verify chain was run for all six plugins (`chk` per plugin):
  - Each working tree matches HEAD.
  - Dial structure, scale and stem counts, and the CSS rules all check out.
  - CMake, getResource, the version and the CHANGELOG heading are all in place.
  - Labels PASS counts match the baselines.
  - after-probe passes.
  - Registry and module.yaml used_by rows are present.
  - auval lists each plugin, and the AU and VST3 binaries carry `.knob:hover > .fluted-dial`.
- check-i18n --strict-v2 passes on the final tree, and HEAD carries no tag.
