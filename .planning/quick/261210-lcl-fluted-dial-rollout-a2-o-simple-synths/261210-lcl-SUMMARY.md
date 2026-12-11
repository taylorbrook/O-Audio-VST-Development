---
phase: quick-261210-lcl
plan: 01
subsystem: ui
tags: [fluted-dial, webview, dials, rollout, batch-261210-lch, A2]
status: complete
requires: [261210-lci, 261210-lcj, 261210-lck]
provides: [fluted dials in O-simpleWavetable 1.0.5, O-simpleAmbisonics 1.0.3, O-simpleReverb 3.0.2, O-simpleDrumMachine 1.0.1, O-simpleBeatmaker 1.6.1]
affects: [PLUGINS.md, modules/registry.yaml, modules/ui/fluted-dial/module.yaml]
tech-stack:
  added: []
  patterns: [placement A-lift (.knob hit box > .fluted-dial body + scale SVG last child), per-class drawn size inside unchanged hit box, bipolar centre dot omitted via dial-scale.js --omit, JS-built dials clone the scale from a <template>]
key-files:
  created: []
  modified:
    - plugins/O-simpleWavetable/Source/ui/public/index.html
    - plugins/O-simpleWavetable/tests/ui-probes/wheel-gesture-probe.mjs
    - plugins/O-simpleAmbisonics/Source/ui/public/index.html
    - plugins/O-simpleReverb/Source/ui/public/index.html
    - plugins/O-simpleDrumMachine/Source/ui/public/index.html
    - plugins/O-simpleDrumMachine/tests/ui-probes/binding-probe.mjs
    - plugins/O-simpleBeatmaker/Source/ui/public/css/styles.css
    - plugins/O-simpleBeatmaker/Source/ui/public/index.html
    - plugins/O-simpleBeatmaker/Source/ui/public/js/app.js
decisions:
  - "No module commit: dial-scale.js --omit of the middle index gives the bipolar centre-less scale exactly"
  - "Size classes measured with neighbour scales and dotted title rules modelled; three classes came out smaller than the planning table (Ambisonics 54->48, DrumMachine 48->46, Beatmaker 50->48)"
  - "Decision 9 (drop dots near an obstruction) used nowhere: no dial was more than 4 px tighter than its class's next-tightest dial"
  - "Beatmaker keeps no hover/press lift because it never had one"
metrics:
  completed: 2026-12-11
  duration: "about 2 h of execution across one context reset (commits 00:52 to 01:58)"
actuals:
  tokens: 30244
  tasks: 5
  commits: 5
plan_head_before: 50070723090255238e501d2594d0cdfa66ca51e0
plan_head_after: d0b30298ef034a4dcda3b74e9d769a1adb75fb92
---

# Phase quick-261210-lcl Plan 01: Fluted-dial rollout A2 (O-simple synths) Summary

All five O-simple plugins in A2 now use the shared fluted-dial module 1.2.0 (placement A-lift). Each class is drawn at its own size inside an unchanged hit box, bipolar dials leave out their centre dot via `--omit`, and stepped dials keep their pips. Only the index turns.

## Per-plugin results

| Plugin | Version | Commit | Class: drawn / hit (r, inset) | Min dot clearance (where) | Labels PASS before -> after | No scale / dropped dots |
|---|---|---|---|---|---|---|
| O-simpleWavetable | 1.0.5 | 1c2717e1 | hero 92/92 (55, 11 dots); base 54/54 (32.5); sm 42/44 (25, inset 1) | 1.0 px, Mod Env Release top dot -> Env Amount readout | 675 -> 675 | Bit Depth, LFO Div: stepped pips, body only, no scale. Env Amount bipolar `--omit 3` |
| O-simpleAmbisonics | 1.0.3 | 49fd6948 | hero 92/92 (55, 11 dots); base 48/54 (29.5, inset 3); sm 44/44 (26.5) | 1.5 px, Distance top dot -> Source title rule | 1263 -> 1263 | Bipolar `--omit 3` (Azimuth, Elevation, Pitch, Roll), `--omit 5` (Yaw). None dropped |
| O-simpleReverb | 3.0.2 | 9b245310 | base 46/54 (27.5, inset 4) | 2.0 px, Low Cut top dot -> Low Cut IN/OUT pill | 1641 -> 1641 | Character bipolar `--omit 3`. None dropped |
| O-simpleDrumMachine | 1.0.1 | 8e11397d | base 46/48 (27.5, inset 1); master 40/40 (24) | 2.5 px, Start top dot -> Sample title rule | 213 -> 213 | None |
| O-simpleBeatmaker | 1.6.1 | d0b30298 | base 48/50 (29.5, inset 1); voice 34/38 (20.5, inset 2) | 1.5 px, Humanize top dot -> Timing title rule | 297 -> 297 | None |

Every plugin, across en / fr / zh-Hans and every gate state:
- every non-dial box and hit box moved 0 px;
- dots did not move on hover or press (0 px);
- drag, host push, value entry, double-click, Alt-click and wheel gave the same values as the previous version;
- lift factors were unchanged (1.05 / 0.98, hero 1.03; Beatmaker has none, as before);
- check-i18n --strict-v2 passed and the dial-scale selftest passed.

The plugin-local probes passed:
- Wavetable: wheel-gesture 6/6.
- Ambisonics: frame-probe 14/14, header-fit, lesson-row-budget, tooltip-clamp.
- Reverb: frame-probe 36/36 plus the same three.
- DrumMachine: binding / live / tooltip, native-name-diff, uitick-key-diff.
- Beatmaker: host-tempo record identical to 1.6.0.

Each plugin was installed through build-and-install.sh, and auval lists it. Both installed binaries contain the module stylesheet, and the AU reports the new version.

## Test files changed

- `plugins/O-simpleWavetable/tests/ui-probes/wheel-gesture-probe.mjs`: buildTree copies `modules/ui/fluted-dial/css/fluted-dial.css` into the served tree, and throws if it is missing.
- `plugins/O-simpleDrumMachine/tests/ui-probes/binding-probe.mjs`: arm (c) reads `--fd-rot` (the accessor `stem` is now `index`; the message says "index moved").
  - Guard mutation (the page without the `--fd-rot` write): 20 x FAIL (c).
  - `--nc` still fails arm (d) only (2).

## Deviations from Plan

### Auto-fixed Issues

1. **[Rule 1 - Bug] Size mode ignored neighbour scales.** Ambisonics' first conversion (base 54) failed the after-probe at -1.6 px: the side dots of Azimuth and Elevation overlapped. The size probe now models neighbour dials with their scales. Ambisonics was restored and reconverted at 48. No commit carried the 54 version.
2. **[Rule 1 - Bug] Converter defects (scratch tooling only; caught before any commit):**
   - hero inset ignored when it differed from base (Ambisonics: the hero inherited inset 3);
   - border removal ate the indentation of the following declaration (Reverb);
   - `background` / `box-shadow` as the last declaration were not matched (DrumMachine).
   All three are fixed in lcl-convert.js.
3. **[Rule 1 - Bug] Probe census keyed `script` / `template` by index among all siblings.** Beatmaker's new `<template>` renumbered the later scripts, producing false "rect missing / extra" failures on zero-size boxes. The comparison now drops non-rendering tags. The re-run passed with 0 missing.
4. **DrumMachine STATUS.md does carry a `version:` line** (the plan said date only). It was bumped to 1.0.1.

## Known Stubs

None.

## Open questions

1. **Ambisonics base class 48 px.** The Source row allows 52 px (Azimuth and Elevation) or 54 px (Pitch, Roll and Output). Distance alone needs 48 px, because its top dot sits under the Source title's dotted rule. The alternative was a 52 px class with Distance's top dot dropped (decision 9). The 4 px one-off rule says no, since Distance is exactly 4 px tighter. Your call if Distance should be the exception instead.
2. **Reverb 46 px.** Two dials constrain the class: Low Cut (46, IN/OUT pill) and Size (50, engine tag). So the class shrank rather than dropping dots on two dials.
3. **Planning-table sizes differed** for Ambisonics (54 -> 48), DrumMachine (48 -> 46) and Beatmaker (50 -> 48). The planner measured without the dotted or solid title rules and without the neighbour dots.
4. **Beatmaker has no hover / press lift.** The seed knob never had one, so none was added. Add it for suite consistency?
5. **Wavetable minimum clearance is exactly 1.0 px**, at the threshold: Mod Env Release top dot -> Env Amount readout.

## Artifacts

- Screenshots (untracked): `plugins/<Name>/.planning/improvements/261210-fluted-dial/` for each of the five. They hold before/after 1x and 4x renders, `pair-<class>-<state>-<lang>-4x.png` dial crops, and before/after/size probe JSON. Beatmaker also has `hosttempo-before.json` / `hosttempo-after.json`.
- Reusable scratch scripts: `/private/tmp/claude-501/s/966688690358/scratchpad/lcl/`
  - `lcl-probe.js`, `lcl-config.json`
  - `lcl-convert.js`, `lcl-convert-config.json`, `lcl-convert-bm.js`
  - `lcl-shared.js`, `lcl-commit.sh`, `lcl-build.sh`, `gates.sh`
  - `crop-pair.js`, `hosttempo.js`

## Self-Check: PASSED

- Commits 1c2717e1, 49fd6948, 9b245310, 8e11397d and d0b30298 are all ancestors of HEAD; `git rev-list --count 50070723..HEAD` = 5.
- No commit touches a path outside the five plugins, PLUGINS.md, modules/registry.yaml and modules/ui/fluted-dial/module.yaml.
- No tags. The registry worktree diff holds only the 5 foreign hunks.
