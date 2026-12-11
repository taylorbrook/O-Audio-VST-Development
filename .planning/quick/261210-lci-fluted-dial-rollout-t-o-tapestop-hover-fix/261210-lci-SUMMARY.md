---
phase: quick-261210-lci
plan: 01
subsystem: ui / shared modules
tags: [ui, knob, dial, webview, css, fluted-dial, hover, O-Tapestop]
status: complete
requires:
  - modules/ui/fluted-dial 1.0.0 (6765f2f3)
  - O-Tapestop 1.7.4 (a63ca01a)
provides:
  - O-Tapestop 1.7.5 (body-only hover / press lift, installed)
  - fluted-dial placement A-lift (README + snippet), module CSS and version unchanged
affects:
  - modules/registry.yaml (1.5.2)
  - PLUGINS.md (O-Tapestop row)
tech-stack:
  added: []
  patterns:
    - "Placement A-lift: hit element keeps handlers; .fluted-dial body child carries the lift; scale SVG is the LAST child and never transforms"
    - "Rest pixel identity checked against a same-session reference render of the HEAD tree as well as the stored before captures"
key-files:
  created: []
  modified:
    - plugins/O-Tapestop/Source/ui/public/index.html
    - plugins/O-Tapestop/Source/ui/public/css/styles.css
    - plugins/O-Tapestop/CMakeLists.txt
    - plugins/O-Tapestop/CHANGELOG.md
    - plugins/O-Tapestop/.planning/STATUS.md
    - modules/ui/fluted-dial/README.md
    - modules/ui/fluted-dial/snippets/dial.html
    - modules/ui/fluted-dial/module.yaml
    - modules/registry.yaml
    - PLUGINS.md
decisions:
  - "Seed-house batches (A1, A2) use placement A-lift for every knob with a hover or press transform"
  - "Rest identity uses min over three 1.7.4 references (stored a, stored b, same-session HEAD render); see deviation 1"
metrics:
  duration: "about 1h of active work, 17:05-22:46 MST wall clock (the Mac slept roughly 17:40-22:30)"
  completed: 2026-12-10
actuals:
  tokens: 7200      # chars/4 over git show 5b356520 (28,777 chars)
  tasks: 2
  commits: 1
plan_head_before: d28ce3bcbe91f989c360cd3f4f00ab3e397829ac
plan_head_after: 5b3565203aa4ce3e8d720d0814adb85bf4b2510e
---

# Phase quick-261210-lci Plan 01: O-Tapestop hover fix (fluted-dial placement A-lift) Summary

O-Tapestop 1.7.5 moves the hover lift (scale 1.05) and the press (scale 0.98) from the whole `.knob` onto a new `.fluted-dial` body child. The rim, cap and index lift. The printed dot scale is now the knob's last child and never moves. The module README and snippet document this as placement A-lift for the seed-house batches. The module CSS and the module version are unchanged. 1.7.5 is built, installed, listed by auval, and committed as one path-scoped commit with no tag.

## Commit

| Hash | Message |
|------|---------|
| 5b356520 | `improve: O-Tapestop v1.7.5 - hover and press lift only the dial body, cap and index; the dot scale stays still (fluted-dial placement A-lift, documented in the module README; module CSS unchanged)` |

- Built in a temp index from `git read-tree d28ce3bc`. HEAD had moved from 7f166c59 to d28ce3bc: another session committed O-AmbiComp 0.5.0 and 0.6.0.
- The commit holds exactly the 10 planned paths. PLUGINS.md is `2 +-`. The registry change is the header 1.5.1 -> 1.5.2 plus the fluted-dial O-Tapestop used_by line 1.7.4 -> 1.7.5.
- After the commit, `git diff -- modules/registry.yaml` shows only the 5 foreign `0.1.0 -> 1.2.0` hunks. No staged paths were foreign. No SAF path was included. `git tag --points-at HEAD` prints nothing. Nothing was pushed.
- Plan verify lines: Task 1 exit 0, Task 2 exit 0.

## Gates (edited tree vs HEAD baseline)

| Gate | Baseline | After |
|------|----------|-------|
| check-ui-labels O-Tapestop | exit 0, 297 PASS | exit 0, 297 PASS |
| ui_tooltip_clamp_check | exit 0, 153 PASS | exit 0, 153 PASS |
| check-i18n --strict-v2 | ALL PASS, 50 plugins | ALL PASS, 51 plugins (see note) |
| dial-scale --selftest | exit 0, 4/4 | exit 0, 4/4 |
| check-ui-canon (report-only) | knob-visual variant 1 | identical output (app.js unchanged) |

Note: the count went from 50 to 51 because the other session added O-AmbiComp's localized UI (it appears 0 times in the baseline output and 47 times after). This plan did not cause it. The gate passes.

## Probe (scratch script; evidence in the screenshot folder)

**1.7.4 negative control** (`lci-before-probe.json`). This tree must show the defect, and it does:
- Hover circle travel is 1.810 px, worst at STOP_CURVE.
- Minimum clearance while hovered is -0.01 px: CONT_DEPTH's top dot touches the MOTION caption.
- Press travel is 0.724 px.

**1.7.5** (`lci-after-probe.json`, `pass: true`):

| Field | Value | Required |
|-------|-------|----------|
| rest.maxDifferingPixels | 0 (36 renders: 6 states x en / fr / zh-Hans x 1x / 4x) | 0 |
| rest.maxRectDelta | 0 (every .knob, .knob-label, .knob-value, .col-caption and dot) | <= 0.01 |
| hover.dialsCovered | 11 | 11 |
| hover.maxCircleDelta | 0 (90 dial-hovers, 21 rAF samples each over 160 ms plus one at +250 ms; the transition was caught mid-way in every one) | <= 0.01 |
| press.maxCircleDelta | 0 | <= 0.01 |
| hover.minClearancePx | 1.8 (CONT_DEPTH top dot vs the MOTION caption, the same as at rest) | >= 1.0 |
| interaction.ok | true, and every value matches the 1.7.4 run | true |

- **Hovered dial geometry:**
  - `.knob` transform is `none` and its rect stays 56 px.
  - The body is `matrix(1.05, 0, 0, 1.05, 0, 0)`, 58.8 px, centred.
  - The cap scales 1.05 about the same centre.
- **Hover edge:** +28.7 px from centre is hovered and +30.5 px is not, the same as 1.7.4 on all 90 dial-hovers.
- **Press:** `:active` engages and the body reads `matrix(0.98, ...)`. In 1.7.4 the knob read the same.
- **Interaction:** the same as 1.7.4 and h2m.
  - Drag: 50 -> 68 %.
  - Host side: -135 / -67.5 / +135 deg.
  - Double-click on the dial opens entry; typing 75 gives 75 % and +67.5 deg. Double-click on the readout opens the field.
  - Alt-click on the dial resets 75 -> 50 %. Alt-click on the readout resets 90 -> 50 %, so the cell's capture listener still sees both.
  - Wheel: 52 %. ArrowUp: 54 %.
  - Hover help: the tip shows on the dial body after the dwell.
- **Host-side update method:** O-Tapestop ships its own stub, which has no `window.__stubStates`. The probe drives `getSliderState('STOP_CURVE').setNormalisedValue(n)` through `import('/js/juce/index.js')`, the same module instance app.js uses.

## Build / install

- `build-and-install.sh O-Tapestop` exit 0 (30 s), run behind the exact-process ninja / cmake waiter.
- auval lists `aufx OTsp OuDv - Ouaricon Audio Development: O-Tapestop-dev`.
- `.knob:hover > .fluted-dial` occurs once in the installed AU binary and once in the VST3 binary.
- Info.plist reads 1.7.5 in both bundles.
- No configure-copied module file was modified.
- The build ran before the doc edits. No embedded UI source changed after it (verified by the Task 1 verify line).

## Deviations from Plan

**1. [Measurement] One rest render differed from both stored 1.7.4 captures. The cause is render variation between browser sessions, so the identity check gained a same-session 1.7.4 reference.**
- **Found during:** Task 1 step 4a, after-probe runs 1 and 2 (machine awake).
- **What happened:** `stop-free/en/1x` differed by 79 px from both stored 1.7.4 captures. The max channel delta was 13, at the left half of the TONE_TRACK rim and its dots (y 189.5, a half-pixel position). The stored a and b captures agree with each other.
- **Cause:** an interleaved A/B in one browser session (`ab.js`, 3 reps) rendered HEAD 1.7.4 and the 1.7.5 tree identically (0 px). That same fresh 1.7.4 render differed from the stored 1.7.4 capture by the same 79 px. The difference is between browser sessions, not between 1.7.4 and 1.7.5.
- **Fix:** probe run 4 adds a warm-up page per context. For every state, it also renders the HEAD tree (`lci-after-ref174-*.png`) interleaved with the 1.7.5 render. Each comparison takes the minimum over stored a, stored b and the same-session reference. No threshold was loosened: it is still 0 px against a 1.7.4 render.
- **Run 4 numbers:**
  - `stop-free/en/1x`: 79 px vs a, 79 vs b, 0 vs the same-session reference. That reference is itself 79 px from both a and b.
  - `stop-sync/en/1x`: 132 px vs a (the known first-capture noise), 0 vs b.
  - Every other render: 0 px against all three.
- Records: `lci-after-probe-run1.json` and `-run2.json`.

**2. [Environment] The Mac slept during probe run 3.**
- Run 3 stalled for hours on a screenshot (Maintenance Sleep / DarkWake), so it was killed on the coordinator's instruction.
- Its sleep-window captures were deleted. All `lci-after-*` files come from run 4 (22:35-22:42, screen unlocked, under `caffeinate`).
- The build, the baseline gates and the before probe all ran before the sleep.

**3. [Rule 3] Host-side probe path.** `__stubStates` does not exist in O-Tapestop's own stub. The probe uses a module import instead (see the probe section).

The plan was otherwise executed as written: app.js, PluginEditor.cpp and the module CSS were not edited, and the module version was not bumped.

## Known Stubs

None.

## User checkpoint

Hover crops, before vs after (4x):
- MIX: `/Users/taylorbrook/Dev/VST-development/plugins/O-Tapestop/.planning/improvements/261210-fluted-dial/lci-before-hover-MIX-4x.png` vs `.../lci-after-hover-MIX-4x.png`
- CONT_DEPTH in the motion pane (the caption case): `.../lci-before-hover-CONT_DEPTH-motion-4x.png` vs `.../lci-after-hover-CONT_DEPTH-motion-4x.png`
- Press: `.../lci-after-press-MIX-4x.png`. Rest: `.../lci-after-rest-MIX-4x.png`, `.../lci-after-rest-CONT_DEPTH-motion-4x.png`

Checked by eye: in 1.7.4 the dots spread out with the dial and the top dot touches MOTION. In 1.7.5 the dots stay put and only the rim, cap and index grow.

**Seed-house batches A1 and A2 should use placement A-lift** (README "Placement", snippet "PLACEMENT A-LIFT").

## Open question

**Keyboard focus ring crosses the dot scale (since 1.7.4, unchanged here).**
- The `.knob:focus-visible` outline is 2 px dotted green with offset 3 px. It draws at 31-33 px from the dial centre, through the dot ring (31.8-36.2 px).
- Capture: `/Users/taylorbrook/Dev/VST-development/plugins/O-Tapestop/.planning/improvements/261210-fluted-dial/lci-after-focus-MIX-4x.png` (1.7.4: `lci-before-focus-MIX-4x.png`).
- Options:
  - Keep it.
  - Move the ring outside the scale (offset about 9 px, which reaches the TONE_TRACK readout).
  - Move the ring onto the body or cap, for example `.knob:focus-visible > .fluted-dial { outline ... }` with a small offset.

## Self-Check: PASSED

- FOUND: commit 5b356520 on main (`git rev-list --count d28ce3bc..HEAD` = 1); no tag.
- FOUND: lci-before-probe.json, lci-after-probe.json (pass true), the hover / press / focus crops, and 36 lci-after rest renders plus 36 ref174 renders.
- FOUND: installed AU / VST3 1.7.5 with the rule text; auval lists O-Tapestop-dev.
