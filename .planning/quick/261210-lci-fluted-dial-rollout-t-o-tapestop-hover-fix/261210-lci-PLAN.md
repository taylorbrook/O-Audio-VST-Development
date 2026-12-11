---
phase: quick-261210-lci
plan: 01
type: execute
wave: 1
depends_on: []
files_modified:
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
autonomous: true

must_haves:
  truths:
    - "D-4: hovering or pressing any of O-Tapestop's 11 dials scales only the dial body (fluted rim), the cap and the index; every circle of every .fluted-dial-scale stays within 0.01 px of its rest position, during the 0.1 s transition and after it, in all 6 states (stop / scratch / motion x sync / free) and in en, fr and zh-Hans"
    - "D-3: at rest 1.7.5 is pixel-identical to 1.7.4 (0 differing pixels against a settled 1.7.4 capture) in 6 states x 3 languages x 1x/4x; every .knob, .knob-label, .knob-value and .col-caption rect has 0 px delta; minimum dot clearance stays >= 1.0 px while a dial is hovered (expected 1.8 px, CONT_DEPTH under the MOTION caption; it was about 0 px hovered in 1.7.4)"
    - "D-2: interaction is unchanged; app.js and PluginEditor.cpp are not edited; drag, host-side update, double-click entry on the dial and on the readout, Alt-click reset on the dial and on the readout, wheel, keyboard nudge, hover-help tip and the hovered-edge hit area all behave as in 1.7.4"
    - "Gates match the HEAD baseline: check-ui-labels O-Tapestop exit 0 with 297 PASS lines, ui_tooltip_clamp_check exit 0 with 153 PASS lines, check-i18n --strict-v2 exit 0, dial-scale selftest exit 0"
    - "O-Tapestop 1.7.5 is built and installed with build-and-install.sh; auval lists it; the installed AU binary contains the new body-only hover rule and its Info.plist reads 1.7.5"
    - "D-6: one temp-index commit on main carries exactly this item's 10 paths (patch bump, [1.7.5] CHANGELOG entry, STATUS, PLUGINS.md row, registry used_by row and header bump, module.yaml used_by, README and snippet); the module stylesheet is byte-unchanged and the module version is not bumped (261210-lcj owns 1.1.0); the 5 foreign registry hunks stay uncommitted; no tag"
  artifacts:
    - path: plugins/O-Tapestop/Source/ui/public/index.html
      provides: "11 dials: .knob (hit element, unchanged id / data-param) > .fluted-dial (body: cap + pointer/index) followed by the unchanged 56/34 scale SVG"
    - path: plugins/O-Tapestop/Source/ui/public/css/styles.css
      provides: ".knob > .fluted-dial absolute inset 0 with the 0.1s transform transition; hover 1.05 and active 0.98 rules aimed at .knob > .fluted-dial; .knob itself has no transform or transition"
    - path: modules/ui/fluted-dial/README.md
      provides: "Placement A-lift documented; the old hover caveat replaced by the suite rule (body and cap lift, the dot scale never moves)"
    - path: modules/ui/fluted-dial/snippets/dial.html
      provides: "PLACEMENT A-LIFT markup + CSS block for seed-house knobs with a hover or press lift"
  key_links:
    - from: plugins/O-Tapestop/Source/ui/public/css/styles.css
      to: plugins/O-Tapestop/Source/ui/public/index.html
      via: ".knob:hover > .fluted-dial / .knob:active > .fluted-dial target the body child; svg.fluted-dial-scale is a later sibling inside the untransformed .knob, centred by the module rule on .knob"
    - from: plugins/O-Tapestop/Source/ui/public/js/app.js
      to: plugins/O-Tapestop/Source/ui/public/index.html
      via: "updateKnobVisual writes --fd-rot on #knob-<ID>; inherited through .fluted-dial to .fluted-dial-pointer (unchanged JS); bindKnob's Alt-click capture listener sits on knob.parentElement (.knob-cell), which this change keeps"
    - from: plugins/O-Tapestop/CMakeLists.txt
      to: plugins/O-Tapestop/Source/ui/public/css/styles.css
      via: "OuariconTapestop_UIResources embeds styles.css and index.html raw; the installed binary must contain the new rule text"
---

<objective>
O-Tapestop 1.7.4's `.knob` hover lift (scale 1.05) and press (scale 0.98) transform the whole knob, and the fluted-dial dot scale lives inside it, so the dots grow on hover. The 1.7.4 probe measured 1.8 px of top-dot travel, and CONT_DEPTH's top dot touches the MOTION caption while hovered. This plan moves the transform onto an inner body so the rim, cap and index lift and the printed dot scale never moves. It then ships 1.7.5: build, install, bookkeeping, one commit, no tag.

Locked decisions (.planning/quick-batches/261210-lch/ROLLOUT-CONTEXT.md, user, 2026-12-10). They are cited as D-n after their number there:
- D-2: per-plugin drag, value entry, readouts, ARIA and binding stay as they are.
- D-3: no dot closer than 1.0 px to any other painted box, in every state that shows a dial. Centres, captions, readouts and hit boxes do not move.
- D-4: a hover lift may scale the dial BODY and CAP only, never the dot scale. Where a plugin scales the whole knob on hover, move the transform so the scale stays still.
- D-6: patch bump, CHANGELOG `## [X.Y.Z]`, STATUS, PLUGINS.md row, registry used_by row. No tags, no push.

Planner decisions (live observation and a scratch-tree feasibility run, 2026-12-10):
1. **Placement "A-lift".** Each `.knob` stays the hit element: id, data-param, size, cursor, focus, the `--fd-rot` write and every handler stay on it. It stops carrying the module class. Its children become `.fluted-dial` (the body, `position:absolute; inset:0`, holding the cap and the pointer) followed by the unchanged scale SVG. The hover and press transforms, and the 0.1 s transition, move from `.knob` to `.knob > .fluted-dial`.
   - The scale must be the LAST child. The dots then paint over the body's drop shadow exactly as in 1.7.4. Put first, the body's shadow would paint over the bottom dots.
   - Scratch-tree run of exactly this edit (repo untouched):
     - Rest render: 0 differing pixels against a settled 1.7.4 render.
     - Hovering MIX: 0.000 px circle travel, also across 20 rAF samples during the transition (1.7.4: 1.810 px).
     - Body: `matrix(1.05, 0, 0, 1.05, 0, 0)`, 58.8 px. `.knob` transform `none`, rect 56 px unchanged.
2. **Why the scale is not moved OUT of the knob** (O-Marimba's sibling form): app.js `bindKnob` registers the Alt-click reset as a capture listener on `knob.parentElement` (the `.knob-cell`). It accepts presses inside the knob or on the readout. A wrapper around `.knob` would become that parent, and Alt-click on the readout would silently stop resetting. A-lift keeps the parent, so app.js is not touched.
3. **The body stays hit-testable** (no pointer-events override). The hovered hit area then grows to 58.8 px exactly as the 1.7.4 transformed knob did. `e.target` becomes the body child, which nothing depends on: every handler is on the knob, and the Alt-click and tooltip code use `contains` / `closest`.
4. **No module CSS change and no module version bump.** `svg.fluted-dial-scale` already centres on whichever positioned ancestor holds it. So the fix is plugin markup plus CSS, and the module only gains documentation (README + snippet; module.yaml used_by is required by D-6 anyway). 261210-lcj owns the 1.1.0 bump. This item therefore has no depends_on, and the coordinator serialises the shared files through files_modified.
5. **Rendering noise.** The unmodified tree shows run-to-run noise on a first capture (22 px, max channel delta 7, TONE_TRACK rim). The pixel-identity check therefore compares against settled captures: two 1.7.4 captures per state, and the 1.7.5 capture must equal at least one of them.
6. **Pre-existing focus ring (out of scope, flag only).** The 2 px dotted focus ring (offset 3 px) sits at 31-33 px from a dial's centre, across the dot ring (31.8-36.2 px), when a dial has keyboard focus. This has been so since 1.7.4. This item does not change it. Capture it and raise it in the SUMMARY for a user decision.

Baselines at HEAD f5f897e2 (run 2026-12-10, all exit 0):
- check-ui-labels O-Tapestop: 297 PASS lines.
- ui_tooltip_clamp_check: 153 PASS lines.
- check-i18n --strict-v2: ALL CHECKS PASS, 50 plugins.
- Installed AU: Info.plist 1.7.4. The body-only hover rule text occurs 0 times in the binary.

Purpose: the dot scale is printed on the faceplate and must never move. This is the recipe the seed-house batches (A1, A2) follow.
Output: O-Tapestop 1.7.5 (installed, committed), module README/snippet documenting A-lift, before/after hover crops and probe JSON.
</objective>

<execution_context>
@~/.claude/gsd-core/workflows/execute-plan.md
@~/.claude/gsd-core/templates/summary.md
</execution_context>

<context>
@CLAUDE.md
@.planning/quick-batches/261210-lch/ROLLOUT-CONTEXT.md
@.planning/quick/261210-h2m-recently-we-revised-the-look-of-the-dial/261210-h2m-SUMMARY.md
@modules/ui/fluted-dial/css/fluted-dial.css
@modules/ui/fluted-dial/README.md
@modules/ui/fluted-dial/snippets/dial.html

Read only these regions:
- plugins/O-Tapestop/Source/ui/public/css/styles.css lines 885-905 (the `.knob` block and its state rules).
- plugins/O-Tapestop/Source/ui/public/index.html lines 230-330 (dial markup; the 11 dials share one shape).
- plugins/O-Tapestop/Source/ui/public/js/app.js lines 304-437 (updateKnobVisual, bindKnob; read only, do not edit).
- The 261210-h2m PLAN, Task 1 steps 0, 11 and 15: the probe recipe and the temp-index commit recipe this plan reuses.

serve-ui API (scripts/serve-ui.js):
- `buildRoot(name, {repoRoot})` returns `{root, ...}` (a fresh tmp copy of the tree plus the stub).
- `serve(root)` returns a Promise of `{server, port, close}`.
- `readEditorSize(name)` returns `{w, h}` (860 x 580).
- `resolvePlaywright()` returns the playwright module (use `.chromium`). Pass `viewport: {width: w, height: h}`.

Stub and page hooks:
- `window.__stubStates.sliders` is a Map; use `.get('STOP_CURVE')`.
- Language: `window.__setLanguage('en'|'fr'|'zh-Hans')`.
- States: default = stop + SYNC. Mode buttons are `#seg-mode-stop`, `#seg-mode-scratch` and `#seg-mode-cont`; sync buttons are `#seg-sync-sync` and `#seg-sync-free`.
</context>

<tasks>

<task type="tracer">
  <name>Task 1: Tracer - body-only hover lift on all 11 O-Tapestop dials, proved in the served page, gated, built and installed as 1.7.5</name>
  <files>plugins/O-Tapestop/Source/ui/public/index.html, plugins/O-Tapestop/Source/ui/public/css/styles.css, plugins/O-Tapestop/CMakeLists.txt</files>
  <precondition>Before any edit, `git branch --show-current` prints main. `git status --short -- plugins/O-Tapestop modules/ui/fluted-dial PLUGINS.md` prints only `?? plugins/O-Tapestop/.planning/improvements/`. `git diff -U0 -- modules/registry.yaml` shows only the five foreign `version: 0.1.0 -> 1.2.0` hunks (verified 2026-12-10). Otherwise another session holds these paths: halt.</precondition>
  <action>
Implements D-4 (lift body and cap only), D-3 (no rect, centre or hit-box change; clearance holds while hovered) and D-2 (no interaction change) on O-Tapestop. This is the tracer. It carries one edit through markup and CSS, then the served page, the probe, the gates, the CMake embed, the installed AU/VST3 and auval.

0. Baseline, on the unmodified tree:
   a. Back up `backups/O-Tapestop/v1.7.4/` with `.claude/skills/plugin-improve/assets/backup-template.sh` (args O-Tapestop 1.7.4), then run `scripts/verify-backup.sh O-Tapestop 1.7.4`. backups/ is gitignored.
   b. Re-run the three gates and confirm the baselines in the objective (297 / 153 / pass).
   c. Write the probe as a scratch script in the session scratchpad, never in the repo. Use the serve-ui calls in the context section and the 261210-h2m Task 1 step 0 / step 11 recipe.
   d. Settle every capture the same way: `networkidle`, `document.fonts.ready`, then 800 ms; park the mouse at (5,5), then 400 ms.
   e. Run the probe's "before" mode now and save everything into `plugins/O-Tapestop/.planning/improvements/261210-fluted-dial/` with the prefix `lci-before-`. The prefix keeps 261210-h2m's `before-*` / `after-*` files intact. The folder is untracked; leave it that way. Save:
      - Rest PNGs: 6 states x en / fr / zh-Hans x 1x / 4x, each captured TWICE in fresh pages (`lci-before-<state>-<lang>-<1x|4x>-a.png` and `-b.png`).
      - A JSON of every `.knob`, `.knob-label`, `.knob-value`, `.col-caption` rect and every `.fluted-dial-scale circle` rect, per state and language.
      - The hover / press sweep of step 4, run on 1.7.4. It is the negative control: it must report circle travel of about 1.8 px.
      - 4x hovered crops: `lci-before-hover-MIX-4x.png`, and `lci-before-hover-CONT_DEPTH-motion-4x.png` (motion pane, the 1.8 px caption case).
      - `lci-before-probe.json`.

1. Markup, `plugins/O-Tapestop/Source/ui/public/index.html`, all 11 dials. For each dial element:
   - Remove the module class from its class list, so it reads class `knob` alone. Keep id, data-param and every other attribute.
   - Wrap the existing cap div and pointer div (with its index) in a new `<div class="fluted-dial">`.
   - Move the existing scale SVG line, byte-for-byte unchanged (the `--size 56 --r 34` output), to AFTER that wrapper. It becomes the knob's last child.
   - Keep the file's indentation style. Change nothing else in the file.
   - Resulting order inside each knob: body div (cap, pointer > index), then the scale SVG. The scale must come last; see planner decision 1.

2. CSS, `plugins/O-Tapestop/Source/ui/public/css/styles.css`, the knob block at lines 885-905:
   a. In the `.knob` rule, delete the `transition: transform 0.1s ease;` line. Keep position relative, 56 x 56, border-radius 50% and cursor ns-resize.
   b. Directly after the `.knob` rule, add `.knob > .fluted-dial { position: absolute; inset: 0; transition: transform 0.1s ease; }`, written as a multi-line block in the file's style.
   c. Replace the two one-line `.knob` hover / active state rules with `.knob:hover > .fluted-dial { transform: scale(1.05); }` and `.knob:active > .fluted-dial { transform: scale(0.98); }`. Keep exactly one space before each `>`.
   d. Leave the `.knob:focus-visible` rule as it is.
   e. Update the block's heading comment, at most 6 lines. Say that 1.7.5 moves the lift onto the body: rim, cap and index lift; the printed dot scale is the knob's last child and never transforms (suite rule, 2026-12-10). Say the body stays hit-testable, so the hovered hit area is still 1.05x. Say `.knob` stays the hit element and keeps every handler.
   f. Touch no token and no other rule.

3. Version: in CMakeLists.txt change `VERSION 1.7.4` to `1.7.5`. Do not edit app.js, PluginEditor.cpp, the tests or anything under modules/ in this task.

4. Probe "after" mode, on the edited tree. Save `lci-after-*` and `lci-after-probe.json` (folder and settling as step 0). The JSON must carry the field names used in this task's verify. The probe sets `pass` true only if every assertion below holds; any failure exits non-zero with the failing case named.
   a. Rest identity:
      - For every state x language x 1x/4x, a canvas pixel diff of the 1.7.5 capture against both 1.7.4 captures. `rest.maxDifferingPixels` is the worst state's minimum over the two, and must be 0.
      - Diff method: load both PNGs as data URLs in a page, drawImage, getImageData, count pixels whose RGBA differs.
      - Also record the 1.7.4 a-vs-b noise per state.
      - `rest.maxRectDelta` is the largest rect delta over every `.knob`, `.knob-label`, `.knob-value`, `.col-caption` and circle against the before JSON. It must be <= 0.01.
      - If any state differs, find the cause before going on. First suspect: the scale is not the knob's last child, so the body's shadow paints over the bottom dots. Never accept a rest-state pixel change; this item changes hover and press only.
   b. Hover sweep:
      - Covers every visible dial in every state x language at 1x. The union must cover all 11 ids; record `hover.dialsCovered`, which must be 11.
      - Per dial: record every circle rect on the page at rest, then move the pointer to the dial centre.
      - Sample all circle rects every rAF for 160 ms (the transition), then once more after 250 ms. `hover.maxCircleDelta` must be <= 0.01.
      - Hovered `.knob`: computed transform `none`; rect unchanged.
      - Its `.fluted-dial`: computed transform `matrix(1.05, 0, 0, 1.05, 0, 0)`; rect 58.8 +/- 0.05 px square, centred on the knob centre +/- 0.05.
      - Its `.fluted-dial-cap`: rect scaled 1.05 about the same centre +/- 0.05.
      - `hover.minClearancePx`: the minimum dot clearance while hovered. Use h2m's box list (`.knob-label`, `.knob-value`, `.col-caption`, `.division-select`, `.segment`, `.group-label`, `.env-plate`, `.knob-value-input`, other `.knob`s, and the border band of any bordered panel containing the dot). It must be >= 1.0 (expected 1.8).
      - Hover edge: with the dial hovered, move to (centre x + 28.7, centre y), inside the 58.8 px body but outside the 56 px box. `.knob` must still match :hover. At + 30.5 it must not. Record both, and require the same results as the 1.7.4 run.
      - Park at (5,5) between dials.
   c. Press:
      - On the same dials: mouse down at the centre with no move, wait 250 ms, record, mouse up.
      - Then park and wait 700 ms before the next press, so no two presses form a double-click.
      - `press.maxCircleDelta` must be <= 0.01.
      - The body's pressed transform must equal the 1.7.4 knob's pressed transform under the same press (matrix 0.98 if :active engages, `none` if it does not). The press is moved, not changed.
   d. Interaction (`interaction.ok`, true only if every value matches the 1.7.4 run in the h2m SUMMARY):
      - Drag STOP_CURVE 40 px up: 50 to 68 %.
      - Host side, `__stubStates.sliders.get('STOP_CURVE').setNormalisedValue(n)` for n = 0 / 0.25 / 1: pointer angle -135 / -67.5 / +135, +/- 0.5 deg.
      - Double-click the dial: `.knob-value-input` opens. Type 75, press Enter: 75 % and +67.5 deg.
      - Double-click the readout: the field opens.
      - Alt-click the dial: back to the default. Alt-click the READOUT after a change: back to the default too. This proves the cell capture listener still sees both.
      - Wheel up: 52 %.
      - ArrowUp on the keyboard-focused dial: one nudge.
      - With hover-help on, hovering the dial body shows the cell's tip after the dwell.
      - Park the mouse before each capture.
   e. Crops (4x): `lci-after-hover-MIX-4x.png`, `lci-after-hover-CONT_DEPTH-motion-4x.png`, and `lci-after-press-MIX-4x.png`. Also `lci-after-focus-MIX-4x.png`: Tab until MIX is the active element. This documents planner decision 6; change nothing for it.
   f. Inspect the before/after hover crops by eye. The dots are identical; only the rim, cap and index grow.

5. Gates on the edited tree; every count must equal its baseline:
   - `node scripts/check-ui-labels.js --plugin O-Tapestop` (297 PASS lines, exit 0)
   - `node plugins/O-Tapestop/tests/ui_tooltip_clamp_check.js` (153, exit 0)
   - `node scripts/check-i18n.js --strict-v2` (exit 0)
   - `node modules/ui/fluted-dial/tools/dial-scale.js --selftest` (exit 0)
   - `node scripts/check-ui-canon.js --plugin O-Tapestop` is report-only. Record that its result equals 1.7.4's (app.js is unchanged).
   If a count moves, find out why. Never adjust a gate or a caption.

6. Build and install, never overlapping another session's build:
   - Run ONE background command: `while pgrep -x ninja >/dev/null || pgrep -x cmake >/dev/null; do sleep 10; done; ./scripts/build-and-install.sh O-Tapestop`. Use exact process names, never `pgrep -f`; the watchdog is 600 s.
   - Then `auval -a | grep -i tapestop` lists O-Tapestop-dev.
   - `grep -a -F -c '.knob:hover > .fluted-dial'` on `~/Library/Audio/Plug-Ins/Components/O-Tapestop-dev.component/Contents/MacOS/O-Tapestop-dev` and on `~/Library/Audio/Plug-Ins/VST3/O-Tapestop-dev.vst3/Contents/MacOS/O-Tapestop-dev` is >= 1 for each.
   - `/usr/libexec/PlistBuddy -c 'Print :CFBundleShortVersionString'` on the component's Info.plist prints 1.7.5.
   - If the build re-copied a configure-time module file under Source/ui/public/modules/ and git shows it modified, restore that file with `git restore -- <path>`. It is not this item's path.
  </action>
  <verify>
    <automated>node -e 'const t=require("fs").readFileSync("plugins/O-Tapestop/Source/ui/public/index.html","utf8");const re=/<div class="knob" id="knob-[A-Z_]+" data-param="[A-Z_]+">\s*<div class="fluted-dial">\s*<div class="fluted-dial-cap"><\/div>\s*<div class="fluted-dial-pointer"><div class="fluted-dial-index"><\/div><\/div>\s*<\/div>\s*<svg class="fluted-dial-scale"/g;process.exit((t.match(re)||[]).length===11?0:1)' && test "$(grep -c 'class="knob fluted-dial"' plugins/O-Tapestop/Source/ui/public/index.html)" -eq 0 && test "$(grep -o 'class="fluted-dial-scale"' plugins/O-Tapestop/Source/ui/public/index.html | wc -l)" -eq 11 && test "$(grep -cE '^\.knob:(hover|active) *\{' plugins/O-Tapestop/Source/ui/public/css/styles.css)" -eq 0 && test "$(grep -oE '^\.knob:(hover|active) > \.fluted-dial \{' plugins/O-Tapestop/Source/ui/public/css/styles.css | wc -l)" -eq 2 && test "$(grep -o '^\.knob > \.fluted-dial {' plugins/O-Tapestop/Source/ui/public/css/styles.css | wc -l)" -eq 1 && node -e 'const c=require("fs").readFileSync("plugins/O-Tapestop/Source/ui/public/css/styles.css","utf8");const m=c.match(/^\.knob \{[^}]*\}/m);process.exit(m&&!/transition|transform/.test(m[0])?0:1)' && git diff --quiet HEAD -- plugins/O-Tapestop/Source/ui/public/js/app.js plugins/O-Tapestop/Source/PluginEditor.cpp modules/ui/fluted-dial/css/fluted-dial.css && grep -q 'VERSION 1.7.5' plugins/O-Tapestop/CMakeLists.txt && L=$(node scripts/check-ui-labels.js --plugin O-Tapestop) && test "$(printf '%s\n' "$L" | grep -oE '^ *PASS' | wc -l)" -eq 297 && T=$(node plugins/O-Tapestop/tests/ui_tooltip_clamp_check.js) && test "$(printf '%s\n' "$T" | grep -oE '^ *PASS' | wc -l)" -eq 153 && node scripts/check-i18n.js --strict-v2 >/dev/null && node modules/ui/fluted-dial/tools/dial-scale.js --selftest >/dev/null && node -e 'const d="./plugins/O-Tapestop/.planning/improvements/261210-fluted-dial/";const j=require(d+"lci-after-probe.json"),b=require(d+"lci-before-probe.json");process.exit(j.pass===true&&j.rest.maxDifferingPixels===0&&j.rest.maxRectDelta<=0.01&&j.hover.dialsCovered===11&&j.hover.maxCircleDelta<=0.01&&j.press.maxCircleDelta<=0.01&&j.hover.minClearancePx>=1.0&&j.interaction.ok===true&&b.hover.maxCircleDelta>1.0?0:1)' && auval -a | grep -qi 'tapestop' && test "$(grep -a -F -c '.knob:hover > .fluted-dial' "$HOME/Library/Audio/Plug-Ins/Components/O-Tapestop-dev.component/Contents/MacOS/O-Tapestop-dev")" -ge 1 && test "$(grep -a -F -c '.knob:hover > .fluted-dial' "$HOME/Library/Audio/Plug-Ins/VST3/O-Tapestop-dev.vst3/Contents/MacOS/O-Tapestop-dev")" -ge 1 && test "$(/usr/libexec/PlistBuddy -c 'Print :CFBundleShortVersionString' "$HOME/Library/Audio/Plug-Ins/Components/O-Tapestop-dev.component/Contents/Info.plist")" = "1.7.5"</automated>
    Gate baselines, measured on HEAD f5f897e2:

    | Check | At HEAD | Expected after |
    |-------|---------|----------------|
    | A-lift structural blocks | 0 | 11 |
    | Module class still on the knob element | 11 | 0 |
    | fluted-dial-scale occurrences | 11 | 11 |
    | `.knob` hover / active state rules at line start | 2 | 0 |
    | Child-targeted state rules | 0 | 2 |
    | `.knob > .fluted-dial` rule | 0 | 1 |
    | `.knob` block free of transition / transform (exit) | 1 | 0 |
    | app.js / PluginEditor.cpp / module CSS unchanged (diff exit) | 0 | 0 |
    | VERSION 1.7.5 | 0 | >= 1 |
    | check-ui-labels PASS lines | 297 | 297 |
    | clamp PASS lines | 153 | 153 |
    | check-i18n exit | 0 | 0 |
    | selftest exit | 0 | 0 |
    | Probe JSON | absent | present, all fields as asserted |
    | Before-probe circle travel (negative control) | n/a | > 1.0 (feasibility run: 1.810) |
    | Rule text in installed AU / VST3 | 0 | >= 1 |
    | Info.plist version | 1.7.4 | 1.7.5 |

    The probe's negative control is the 1.7.4 tree itself. Its hover sweep must FAIL the 0.01 px circle assertion, which proves the sweep can see the defect.
  </verify>
  <done>All 11 dials lift body, cap and index only. Circles stay still on hover and press, during the transition and after it, in 6 states x 3 languages. Rest renders are pixel-identical to 1.7.4 with 0 px rect delta. Interaction matches 1.7.4. Gates read 297 / 153 / pass. O-Tapestop 1.7.5 is built and installed, listed by auval, and the binaries carry the new rule. Before/after hover crops are saved. Nothing is committed yet.</done>
</task>

<task type="auto">
  <name>Task 2: Module docs (placement A-lift), bookkeeping for 1.7.5, and one temp-index commit</name>
  <files>modules/ui/fluted-dial/README.md, modules/ui/fluted-dial/snippets/dial.html, modules/ui/fluted-dial/module.yaml, modules/registry.yaml, plugins/O-Tapestop/CHANGELOG.md, plugins/O-Tapestop/.planning/STATUS.md, PLUGINS.md</files>
  <precondition>Task 1's verify exited 0, so O-Tapestop 1.7.5 is installed. Read README.md, snippets/dial.html and module.yaml as they are on disk NOW. If a batch sibling already committed text about hover or press lifts there, reconcile with it rather than adding a second account.</precondition>
  <action>
Implements D-4's documentation for the seed-house batches and D-6's bookkeeping. The module stylesheet is not touched. There is no module version bump: the served CSS is byte-unchanged and 261210-lcj owns 1.1.0. The used_by edits follow 261210-h2m Task 2, which also changed used_by without a bump.

1. README, `modules/ui/fluted-dial/README.md`:
   a. In "Placement", add a bullet after A: **A-lift, the knob lifts on hover or press** (O-Tapestop 1.7.5; every seed-house knob with a hover or press transform).
      - The hit element keeps its size, cursor, focus, data-param, the `--fd-rot` write and every handler, but not the `fluted-dial` class.
      - Its children are `.fluted-dial` (the body: `position:absolute; inset:0` plus the plugin's transition, holding the cap and the pointer), then the scale SVG LAST, so the dots paint over the body's shadow.
      - The plugin aims its state rules at the body: `.knob:hover > .fluted-dial` / `.knob:active > .fluted-dial`. The rim, cap and index lift; the dot scale never moves.
      - Keep the scale inside the hit element rather than in a wrapper around it when the plugin's JS treats the knob's parent as its cell. O-Tapestop's Alt-click capture listener uses `knob.parentElement`.
   b. Replace the whole "Hover caveat" paragraph with a "Hover / press lift" paragraph:
      - Suite rule (2026-12-10): a lift may scale the body and cap, never the dot scale.
      - The scale must never sit inside an element that transforms. With a lift, use A-lift, or keep the scale outside the knob as O-Marimba does. In placement B, move the scale out of `.fluted-dial` to follow it inside the hit element.
      - In placement A the 1.7.4 lift moved the top dot 1.8 px.
      - Proof: with the pointer on the dial, during the transition and after it, every `.fluted-dial-scale circle` rect equals its rest rect.
   c. In Integration step 4, add a pointer to A-lift for knobs that lift.
   d. In the Family A recipe bullet, replace "keep size / cursor / hover / focus" with: keep size, cursor and focus on the knob; use placement A-lift; move the knob's hover and press transforms and their transition onto `.knob > .fluted-dial`.
   e. Change nothing else.
2. Snippet, `modules/ui/fluted-dial/snippets/dial.html`:
   - Make the PLACEMENT A comment say it is for a knob with NO hover or press transform.
   - Add a "PLACEMENT A-LIFT" block between A and B: a comment with the three CSS rules from Task 1 step 2, then markup for the 56 px seed knob (`id="knob-MIX"`). The hit element has class `knob` only; inside it, the body div with cap and pointer > index, then the same `--size 56 --r 34` SVG line, last.
   - Keep the AGPL header and the B block unchanged.
3. module.yaml: in used_by, O-Tapestop's version becomes 1.7.5. Leave the module version and changelog alone.
4. Registry, `modules/registry.yaml`, worktree edit:
   - In the fluted-dial entry's used_by, set the version line under `- plugin: O-Tapestop` to 1.7.5.
   - Bump the header `version:` one patch from the value at HEAD at commit time (1.5.1 -> 1.5.2 today; higher if a sibling item landed first).
   - Set `last_updated:` to today's date.
   - Never run scripts/regen-registry-used-by.sh. Leave the five foreign hunks alone.
5. Plugin bookkeeping:
   a. CHANGELOG.md: new top entry `## [1.7.5] — 2026-12-10` (bracket form, with the file's em dash).
      - Bold one-liner: "The hover lift moves the dial only. Looks only: no parameter, DSP, state or interaction change."
      - `### Changed`: hovering a dial still lifts it slightly and pressing still sinks it, but only the dial itself (fluted rim, cap and index line) moves. The printed dot scale around it stays still. In 1.7.4 the dots grew with the dial, and the DEPTH dial's top dot touched the MOTION caption while hovered.
      - `### Testing`, with Task 1's numbers:
        - Gate counts.
        - At rest, identical to 1.7.4: 6 states x English / French / Chinese x 1x / 4x, 0 differing pixels.
        - Hover and press on all 11 dials: every dot within 0.01 px of its rest position, during the lift and after it. Nearest dot to anything while hovered: the measured value.
        - Interaction results as in 1.7.4.
   b. `.planning/STATUS.md` frontmatter: version 1.7.5, last_updated 2026-12-10.
   c. PLUGINS.md: O-Tapestop row becomes 1.7.5 with date 2026-12-10. Status and description unchanged.
6. Commit. Use the 261210-h2m Task 1 step 15 recipe exactly, as a bash script in the scratchpad (`set -euo pipefail`, bash arrays, never zsh word lists).
   a. Immediately before committing:
      - `git branch --show-current` prints main.
      - Run `git status --short` and `git diff --cached --name-only`, and note any foreign-staged paths.
      - Every own path's `git diff HEAD -- <path>` holds only this item's hunks.
   b. Build the temp index:
      - OLD=$(git rev-parse HEAD). Fresh GIT_INDEX_FILE in a mktemp dir, then `git read-tree "$OLD"`.
      - `git update-index --add --` the eight wholly-owned paths. Five are O-Tapestop's: index.html, styles.css, CMakeLists.txt, CHANGELOG.md, .planning/STATUS.md. Three are the module's: README.md, snippets/dial.html, module.yaml.
      - PLUGINS.md blob: `git show "$OLD":PLUGINS.md` with only the O-Tapestop row edit.
      - Registry blob: `git show "$OLD":modules/registry.yaml` with only step 4's header version, last_updated and O-Tapestop used_by lines.
      - Load each blob with `git hash-object -w` and `git update-index --cacheinfo 100644,<blob>,<path>`.
   c. Guards, before writing the tree:
      - Abort if `git diff --cached --name-only "$OLD"` under the temp index lists any path at or under plugins/O-Orbit/libs/SAF.
      - Abort if it lists anything other than the 10 files in this plan's files_modified.
   d. Write the commit:
      - TREE=$(git write-tree).
      - NEW=$(git commit-tree "$TREE" -p "$OLD" -F <msgfile>).
      - `git update-ref refs/heads/main "$NEW" "$OLD"`. If HEAD moved, redo from the new OLD. Then unset GIT_INDEX_FILE.
      - Message: `improve: O-Tapestop v1.7.5 - hover and press lift only the dial body, cap and index; the dot scale stays still (fluted-dial placement A-lift, documented in the module README; module CSS unchanged)`.
   e. Afterwards:
      - Resync the main index with `git reset -q --` on the own paths, skipping any path that was foreign-staged.
      - `git show --stat HEAD` lists exactly the 10 files, with PLUGINS.md `2 +-`.
      - `git diff -- modules/registry.yaml` shows only the five foreign hunks.
      - `git tag --points-at HEAD` prints nothing.
   f. Never `git add -A`, never `commit -a`, never a tag, never a push. The `lci-*` screenshots and probe JSON stay untracked. Do not commit PLAN, SUMMARY or STATE docs; the coordinator does.
7. SUMMARY notes for the coordinator and user:
   - Under "User checkpoint", list the hover crops, before vs after, for MIX and CONT_DEPTH.
   - Raise the focus-ring observation (planner decision 6) as an open question, with `lci-after-focus-MIX-4x.png`.
   - State that A1/A2 should use placement A-lift.
  </action>
  <verify>
    <automated>C=$(git log -1 --format=%H --grep='^improve: O-Tapestop v1.7.5') && test -n "$C" && FILES=$(git show --name-only --format= "$C") && test "$(printf '%s\n' "$FILES" | LC_ALL=C sort | paste -sd' ' -)" = "PLUGINS.md modules/registry.yaml modules/ui/fluted-dial/README.md modules/ui/fluted-dial/module.yaml modules/ui/fluted-dial/snippets/dial.html plugins/O-Tapestop/.planning/STATUS.md plugins/O-Tapestop/CHANGELOG.md plugins/O-Tapestop/CMakeLists.txt plugins/O-Tapestop/Source/ui/public/css/styles.css plugins/O-Tapestop/Source/ui/public/index.html" && test -z "$(printf '%s\n' "$FILES" | grep '^plugins/O-Orbit/libs/SAF')" && CL=$(git show "$C":plugins/O-Tapestop/CHANGELOG.md) && test "$(printf '%s\n' "$CL" | grep -o '^## \[1\.7\.5\]' | wc -l)" -eq 1 && ST=$(git show "$C":plugins/O-Tapestop/.planning/STATUS.md) && printf '%s\n' "$ST" | grep -q '^version: 1\.7\.5$' && PM=$(git show "$C":PLUGINS.md) && test "$(printf '%s\n' "$PM" | grep -E '^\| O-Tapestop \|.*\| 1\.7\.5 \|' | wc -l)" -eq 1 && PD=$(git diff "$C"~1 "$C" -- PLUGINS.md) && test "$(printf '%s\n' "$PD" | grep -E '^[-+][^-+]' | wc -l)" -eq 2 && RG=$(git show "$C":modules/registry.yaml) && printf '%s\n' "$RG" | awk '/name: fluted-dial/{f=1} f&&/plugin: O-Tapestop/{getline; print; exit}' | grep -q 'version: 1\.7\.5' && RD=$(git diff "$C"~1 "$C" -- modules/registry.yaml) && test -n "$RD" && test "$(printf '%s\n' "$RD" | grep -E '^[-+][^-+]' | grep -vcE '^[-+](version|last_updated): |^[-+] +version: 1\.7\.[45]$')" -eq 0 && MY=$(git show "$C":modules/ui/fluted-dial/module.yaml) && printf '%s\n' "$MY" | grep -A1 'plugin: O-Tapestop' | grep -q '1\.7\.5' && MY0=$(git show "$C"~1:modules/ui/fluted-dial/module.yaml) && test "$(printf '%s\n' "$MY" | grep -m1 '^version:')" = "$(printf '%s\n' "$MY0" | grep -m1 '^version:')" && git diff --quiet "$C"~1 "$C" -- modules/ui/fluted-dial/css/fluted-dial.css && RM=$(git show "$C":modules/ui/fluted-dial/README.md) && test "$(printf '%s\n' "$RM" | grep -c 'Budget for it')" -eq 0 && printf '%s\n' "$RM" | grep -q 'knob:hover > .fluted-dial' && SN=$(git show "$C":modules/ui/fluted-dial/snippets/dial.html) && printf '%s\n' "$SN" | grep -q 'PLACEMENT A-LIFT' && WD=$(git diff -- modules/registry.yaml) && test "$(printf '%s\n' "$WD" | grep '^+        version: 1\.2\.0' | wc -l)" -eq 5 && TG=$(git tag --points-at "$C") && test -z "$TG"</automated>
    Gate baselines, measured on HEAD f5f897e2:

    | Check | At HEAD | Expected after |
    |-------|---------|----------------|
    | Commit found by message | absent | present |
    | Committed file list | n/a | exactly the 10 paths |
    | `[1.7.5]` heading | 0 | 1 |
    | STATUS version 1.7.5 | 0 | 1 |
    | PLUGINS row 1.7.5 | 0 | 1 |
    | PLUGINS changed lines in the commit | n/a | 2 |
    | Registry O-Tapestop used_by | 1.7.4 | 1.7.5 |
    | Registry lines outside header / used_by in the commit | n/a | 0 |
    | module.yaml O-Tapestop used_by | 1.7.4 | 1.7.5 |
    | Module CSS unchanged by the commit | n/a | diff exit 0 |
    | Module version line unchanged by the commit | n/a | equal |
    | Old README caveat sentence | 1 | 0 |
    | README child-rule mention | 0 | >= 1 |
    | Snippet A-LIFT block | 0 | >= 1 |
    | Foreign registry hunks still uncommitted | 5 | 5 |
    | Tags on the commit | 0 | 0 |
    | SAF paths in the commit | 0 | 0 |
  </verify>
  <done>One commit on main, `improve: O-Tapestop v1.7.5 ...`. It carries the 10 paths: plugin markup, CSS, version, CHANGELOG and STATUS; module README, snippet and used_by; the registry header and used_by lines; the PLUGINS.md row. The module CSS and module version are unchanged. The five foreign registry hunks, O-AmbiComp and the agent-memory files stay uncommitted. No tag, no push. The SUMMARY carries the hover crops and the focus-ring open question.</done>
</task>

</tasks>

<threat_model>
## Trust Boundaries

| Boundary | Description |
|----------|-------------|
| C++ editor -> WebView | Unchanged. This item adds no resource, URL, input or JS; it re-targets two CSS state rules and re-nests static markup |
| Session -> shared git checkout | Another Claude session has uncommitted work in modules/registry.yaml, O-AmbiComp and agent-memory; a careless commit would capture it |

## STRIDE Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation Plan |
|-----------|----------|-----------|----------|-------------|-----------------|
| T-261210-lci-01 | Denial of service | .knob > .fluted-dial hover / press rules | low | accept | CSS-only state change. The hit element, handlers and pointer capture are unchanged; the probe asserts that the hovered-edge hit area and every interaction match 1.7.4 |
| T-261210-lci-02 | Tampering | temp-index commit in the shared checkout | medium | mitigate | Blobs for PLUGINS.md and the registry are rebuilt from HEAD plus only this item's lines. The temp-index file list must equal files_modified. The SAF path guard runs, and `update-ref` is guarded on OLD. Branch and status are re-checked immediately before; the main index is resynced afterwards |
| T-261210-lci-SC | Tampering | npm/pip/cargo installs | high | accept | No package is installed. The probe uses the Playwright that scripts/serve-ui.js resolvePlaywright finds, which never installs |
</threat_model>

<verification>
- Task 1 and Task 2 automated verify lines exit 0.
- Probe evidence:
  - `lci-before-probe.json` shows circle travel > 1.0 px on 1.7.4 (the negative control).
  - `lci-after-probe.json` shows 0 differing rest pixels, 0.01 px or less circle travel on hover and press across 11 dials x 6 states x 3 languages, minimum hovered clearance >= 1.0 px, and interaction ok.
- `git log --oneline -1` shows the 1.7.5 commit, with no tag on it.
- `git status --short` still shows the other session's O-AmbiComp, agent-memory and registry changes as uncommitted.
</verification>

<success_criteria>
- O-Tapestop 1.7.5 is installed. Its hover and press lift only the rim, cap and index; the dot scale never moves. At rest it is pixel-identical to 1.7.4, with no change to centres, captions, readouts, hit areas or interactions.
- The module stylesheet is byte-unchanged with no version bump. Its README and snippet document placement A-lift for the seed-house batches.
- One path-scoped temp-index commit, no tag. Before/after hover crops are in plugins/O-Tapestop/.planning/improvements/261210-fluted-dial/ (untracked).
</success_criteria>

<output>
Create `.planning/quick/261210-lci-fluted-dial-rollout-t-o-tapestop-hover-fix/261210-lci-SUMMARY.md` when done (not committed by the executor; the coordinator commits docs).
</output>
