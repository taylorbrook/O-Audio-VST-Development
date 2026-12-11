---
phase: quick-261211-0wj
plan: 01
subsystem: ui
tags: [fluted-dial, webview, rollout, batch-261211-0wg, D1]
status: complete
requires: [modules/ui/fluted-dial 1.2.0]
provides: [fluted dials on O-Bassoon, O-Reed, O-Contrabass, O-Wind, O-Bowed]
affects: [PLUGINS.md, modules/registry.yaml, modules/ui/fluted-dial/module.yaml]
tech-stack:
  added: []
  patterns: [placement B with inset (dial drawn smaller at the same centre inside the unchanged hit box) + A-lift structure (scale SVG cloned from <template id="fd-scale-<hit>"> as the hit element's last child), --fd-rot on the .knob-wrapper (on the .knob for the Wind Effects dials), body-only hover lift (Bassoon), per-dial omit3 template (Bowed Rate)]
key-files:
  modified:
    - plugins/{O-Bassoon,O-Reed,O-Wind,O-Bowed}/{CMakeLists.txt,Source/PluginEditor.cpp,Resources/ui/index.html,CHANGELOG.md,.planning/STATUS.md}
    - plugins/O-Contrabass/{CMakeLists.txt,Source/PluginEditor.cpp,Source/ui/public/index.html,CHANGELOG.md,.planning/STATUS.md}
    - plugins/{O-Bassoon,O-Reed,O-Bowed}/tests/ui_tip_render_check.js
    - PLUGINS.md
    - modules/registry.yaml
    - modules/ui/fluted-dial/module.yaml
decisions:
  - "All five plugins drew at the planned sizes: Bassoon 60, Reed 42, Contrabass 49 + macro 70, Wind 47 / Effects 38, Bowed 47 / humanize + footer 28. Bowed humanize stays at 28: its worst clearance is 1.1 px (above 1.0), so the step-down to 26 did not apply"
  - "Bowed Rate dials (4) drop dot 3 (D-09) via a fd-scale-30-omit3 template chosen in createKnobSVG by data-param"
  - "Probe scroll stops: Reed .instrument-panel 0 / 0.33 / 0.67 / 1, Wind #tab-sound 0 / 1, Bowed .left-panel + .right-panel 0 / 1. Without them 17 Reed dials, the 4 Bowed Rate dials and Bowed Sympathetic Decay were never measured"
plan_head_before: 38fe8b34358b0c96230f4bb7d61a875a6c4804ee
plan_head_after: bcc33627c2272701a7a85da94637b2aa004ebdfc
actuals:
  tasks: 5
  commits: 5
completed: 2026-12-11
---

# Quick 261211-0wj (D1): fluted-dial rollout to the arc knobs: Summary

The SVG track/fill arc knobs on five physical-model synths are now the fluted dial from the shared fluted-dial module 1.2.0. That is 131 dials:

| Plugin | Dials |
|---|---|
| O-Bassoon | 10 |
| O-Reed | 27 |
| O-Contrabass | 24 |
| O-Wind | 42 (26 on the Sound tab, 16 on the Effects tab) |
| O-Bowed | 28 |

What changed in each plugin:

- **createKnobSVG** now builds `.fluted-dial` (a cap, plus a pointer holding the index) inside the unchanged hit element. It then clones the size class's printed scale from a `<template>` and adds it as the hit element's last child.
- **updateKnobVisual** writes `--fd-rot = -135 + 270·n`.
- **Removed:** the arc path code, the value arcs and the arc CSS.
- **Unchanged:** interaction (drag, wheel, double-click entry, Alt-click, Bassoon/Reed double-click reset) and every hit box.

## Results

| Plugin | Version | Commit | Drawn / hit per class | Min dot clearance (where) | Labels PASS before → after | Plugin UI test before → after | Dials with no scale / dropped dots |
|---|---|---|---|---|---|---|---|
| O-Bassoon | 1.6.3 | f126aa77 | main 60 / 60 (r 36, 1.04 hover lift on the body/cap only) | 1.8 px, Breath top dot → section label | 172 → 172 | tip 293 ALL PASSED → same | none |
| O-Reed | 1.7.4 | 1c73b46c | main 42 / 50 (r 25, inset 4) | 2.0 px, Breath Pressure top dot → section header (hover-painted) / .section-content clip | 214 → 214 | tip 758 ALL PASSED → same | none |
| O-Contrabass | 1.12.6 | d7a6d2be | main 49 / 55 (r 29.5, inset 3); Expression macro 70 / 70 (r 42, 11 dots) | 2.0 px, Saturation top dot → readout above; macro 5.1 px | 172 → 172 | ui_frontend_check 37 ALL PASSED → same | none |
| O-Wind | 1.22.4 | 10a5f0f8 | Sound 47 / 55 (r 28, inset 4); Effects 38 / 44 (r 23, inset 3) | 1.4 px, Chorus Rate top dot → Chorus section border; Sound 1.5 px | 172 → 172 | tip 1111 ALL PASSED → same | none |
| O-Bowed | 1.10.5 | bcc33627 | main 47 / 55 (r 28, inset 4); humanize 28 / 30 (r 16.5, inset 1); footer 28 / 30 | 1.1 px, humanize Speed range top dot → Speed column caption; main 1.5, footer 1.6 | 172 → 172 | tip 681 ALL PASSED → same | the 4 humanize Rate dials drop dot 3 (D-09): the Amt readout sits directly above each |

### Checks that held for all five plugins

- check-i18n --strict-v2 passes; check-ui-canon exits 0; the module selftest passes.
- After-probe in en, fr and zh-Hans, across all states and scroll stops:
  - every non-dial box moves 0 px and nothing goes missing;
  - hit boxes are unchanged;
  - dot clearance stays at or above 1.0 px;
  - in every dial, the index angle at host values 0 / 0.25 / 1 reads -135 / -67.5 / +135.
- Builds:
  - every build-and-install exits 0;
  - auval lists each `-dev` AU;
  - the installed AU and VST3 both carry the module CSS and the `--fd-rot`, pointer and `fd-scale-` markers;
  - the AU version matches;
  - none had an unsuffixed alternate variant to sweep.

Facing dots between neighbouring dials stay well above 3 px. The minimum gap per plugin, in px:

| Plugin | Min facing-dot gap (px) |
|---|---|
| O-Bassoon | 13.4 |
| O-Reed | 19.6 |
| O-Contrabass | 8.6 |
| O-Wind | 19.6 |
| O-Bowed | 5.95 (humanize column pairs) |

## Deviations from Plan

### Auto-fixed issues

1. **[Rule 1] Converter :root indent (found during O-Contrabass).**
   - Problem: the token lines took the indent of the line above the closing brace. For Contrabass that line is a continuation, so the tokens came out at 13 spaces.
   - Fix: reverted and re-ran the conversion, taking the indent from the first `:root` line instead.
   - Effect: no committed file was affected.
2. **[Rule 3] Probe coverage (Reed, Wind, Bowed).**
   - Problem: dials inside scrollers were never measured.
   - Fix: added scroll stops. The probe now scrolls every element that matches the selector, which covers the Bowed right panel: it scrolls only once the sympathetic strings are on.
3. **[Rule 1] O-Bowed CHANGELOG state count.**
   - Problem: the generator counted 3 states, but the probe also rendered a "sympathetic strings on" view.
   - Fix: reworded the line to match what was measured.

### Probe stalls (screen locked)

Each of these was killed or waited out, then rerun once; every rerun completed normally:

- The first O-Bassoon before-probe took 932 s; the rerun took 28 s.
- The O-Reed after-probe took 1110 s, but completed and passed.
- The O-Bowed before-probe stalled at about 1176 s. It was killed and rerun with the screen unlocked, and completed in 48 s.

No probe stalled twice.

No module commit, no tags, no push. Nothing under `.planning/quick*` was committed; STATE.md and BATCH.json are untouched.

## Commit hygiene

- Every commit was built from a temp index seeded from HEAD, and update-ref was guarded on that HEAD.
- The PLUGINS.md, registry.yaml and module.yaml blobs are HEAD's blob plus own lines only. The foreign registry hunks at 198, 457, 525, 663 and 732 remain in the working tree, uncommitted.
- Each converted plugin is listed exactly once in both the registry and module.yaml used_by.
- PLUGINS.md has no duplicate rows, and the Status column is unchanged.
- No D1 commit touches plugins/O-Orbit/libs/SAF, plugins/O-AmbiComp, .claude/agent-memory or .planning/quick*.
- No D1 plugin file showed foreign edits, so no plugin was skipped.

## Tests changed

The module-ran witness in each of these files now counts `.knob-wrapper > .fluted-dial`. Each change was negative-controlled once:

| Test file | Negative-control result |
|---|---|
| plugins/O-Bassoon/tests/ui_tip_render_check.js | 0 vs 10; a labels NC with the getResource branch removed also failed, with a 404 on /css/fluted-dial.css |
| plugins/O-Reed/tests/ui_tip_render_check.js | 0 !== 27 |
| plugins/O-Bowed/tests/ui_tip_render_check.js | 0, expected 28 |

O-Wind's tip check (1111) and O-Contrabass's frontend check needed no edit.

## Known Stubs

None.

## Notes

- **O-Contrabass legacy bundles:** O-Contrabass-pre-2-5-dev (OCb5) and -pre-port (OCbP) stay installed. Their AU subtypes differ from O-Contrabass-dev (OCbs), so they cannot pin its registry slot.
- **Pending human gates:** O-Contrabass and O-Bassoon STATUS files are mid-workflow; only their `version:` line changed. The Contrabass pending human gates now cover 1.12.6.
- **Screenshots** (untracked): `plugins/<Name>/.planning/improvements/261210-fluted-dial/` holds before/after 1x/4x captures, crops and the probe JSON.

## Self-Check: PASSED

- All 5 commits (f126aa77, 1c73b46c, d7a6d2be, 10a5f0f8, bcc33627) are ancestors of HEAD.
- `rev-list --count 38fe8b34..HEAD` is 5.
- All modified files exist.
