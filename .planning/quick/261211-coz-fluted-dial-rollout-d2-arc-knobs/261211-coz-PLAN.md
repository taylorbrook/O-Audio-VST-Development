---
phase: quick-261211-coz
plan: 01
type: execute
wave: 1
depends_on: []
files_modified:
  - plugins/O-Texture/CMakeLists.txt
  - plugins/O-Texture/Source/PluginEditor.cpp
  - plugins/O-Texture/Source/ui/public/index.html
  - plugins/O-Texture/Source/ui/public/css/ouaricon-naturalist.css
  - plugins/O-Texture/Source/ui/public/js/main.js
  - plugins/O-Texture/tests/ui_tip_render_check.js
  - plugins/O-Texture/CHANGELOG.md
  - plugins/O-Texture/.planning/STATUS.md
  - plugins/O-Gain/CMakeLists.txt
  - plugins/O-Gain/Source/PluginEditor.cpp
  - plugins/O-Gain/Source/ui/public/index.html
  - plugins/O-Gain/Source/ui/public/js/app.js
  - plugins/O-Gain/CHANGELOG.md
  - plugins/O-Gain/.planning/STATUS.md
  - plugins/O-Polystutter/CMakeLists.txt
  - plugins/O-Polystutter/Source/PluginEditor.cpp
  - plugins/O-Polystutter/Source/ui/public/index.html
  - plugins/O-Polystutter/Source/ui/public/js/parameter-bindings.js
  - plugins/O-Polystutter/CHANGELOG.md
  - plugins/O-Polystutter/.planning/STATUS.md
  - PLUGINS.md
  - modules/registry.yaml
  - modules/ui/fluted-dial/module.yaml
autonomous: true
requirements: [QUICK-261211-coz]

estimate:
  tokens: 60000
  raw_tokens: 60000
  tasks: 3
  confidence: low

must_haves:
  truths:
    - "D-01/D-02: every rotary knob of the three plugins becomes the fluted dial from modules/ui/fluted-dial 1.2.0, built inside its unchanged hit element: O-Texture 3, O-Gain 3, O-Polystutter 48, 54 dials in all, all static markup. No arc track, value fill, arc dot, knob face, indicator bar or paper stem remains. The only behavioural change is the rotation write: --fd-rot = -135 + 270 x n, the law all three pages already used. Drag, host value, value entry, double-click reset, Alt-click, wheel, readouts, tooltips and parameter binding are unchanged."
    - "D-03/D-11: each size class draws at one size, at the same centre, inside the unchanged hit box. O-Texture 64 in 64. O-Gain: the Gain dial 44 in 48 (inset 2), Trim and Target 36 in 36. O-Polystutter: main 32 in 42 (inset 5), the eight pitch-range minis 26 in 32 (inset 3). Every printed dot is >= 1.0 px from every other painted box, including neighbouring dials' bodies and dots, in en, fr and zh-Hans, at rest, in every tests/i18n-states.json state and in the extra states. Facing dots of neighbouring dials are >= 3 px apart. Every non-dial box and every hit box moves <= 0.01 px, scroll metrics are unchanged, and a same-session pixel pair shows 0 changed pixels outside the dial masks."
    - "D-04: none of the three pages has a hover lift, and none gains one. O-Polystutter's hover brightening moves from the whole knob to `.knob:hover > .fluted-dial`, so the printed dots keep their ink. On every page, every scale circle stays still under the pointer, and the `.fluted-dial` computed transform stays none."
    - "D-07/D-08/D-09: no dial has a centre-detent mark, pips or anything sitting directly on it, so no dial omits a dot. Bipolar dials (Gain, Trim, Polystutter filter, pan and pitch, Texture brightness) carry full scales."
    - "D-05/D-10: --fd-rim maps to the page's walnut (O-Gain --brown-border, the others --walnut) and --fd-ink to the page's text ink (O-Gain --brown-text, the others --ink). Flutes and cap keep the module wheat. The index line and every dot compute to rgb(60, 47, 47). --fd-turn is 0.05s with ease on O-Texture and O-Polystutter, which matches their old 50 ms rotation, and 0s on O-Gain, whose dot jumped."
    - "Gates equal their unmodified-tree baselines, and there are no pre-existing failures. check-ui-labels PASS is Texture 88, Gain 508, Polystutter 172. The O-Texture ui_tip_render_check passes with 335 PASS and ALL CHECKS PASSED, its module-ran witness re-pointed to --fd-rot. check-i18n --strict-v2 passes, the dial-scale selftest passes, and auval -v prints AU VALIDATION SUCCEEDED for all three."
    - "D-06: each plugin gets a patch bump (O-Texture 0.6.4, O-Gain 1.10.2, O-Polystutter 1.19.2) and a `## [X.Y.Z]` CHANGELOG entry. STATUS changes only its version line, so the commit numstat is 1 1. Each plugin gets its PLUGINS.md version and date cells, with O-Polystutter's Packaged cell byte-identical, plus its registry used_by row and its module.yaml used_by row. Each is built and installed (O-Texture also keeps libonnxruntime 1.19.2 in Contents/Frameworks), then committed in its own temp-index commit before the next one starts. No tag, no push, no module commit."
  artifacts:
    - path: plugins/O-Texture/Source/ui/public/index.html
      provides: "3 static dials: .knob > .fluted-dial + the 64 px / r 38.5 11-dot scale SVG as the hit's last child; link to the module stylesheet ahead of ouaricon-naturalist.css"
    - path: plugins/O-Texture/Source/ui/public/js/main.js
      provides: "updateKnob writes --fd-rot on the .knob (the indicator lookup is gone)"
    - path: plugins/O-Texture/tests/ui_tip_render_check.js
      provides: "the module-ran witness reads #knob-brightness --fd-rot"
    - path: plugins/O-Gain/Source/ui/public/js/app.js
      provides: "drawKnob(knobId, n) writes --fd-rot; arc geometry helpers deleted; handlers byte-identical"
    - path: plugins/O-Gain/Source/ui/public/index.html
      provides: "three svg hits become divs with the same class, id and data-param; k48 44 px inset 2 and k36 36 px twins"
    - path: plugins/O-Polystutter/Source/ui/public/index.html
      provides: "48 static dials (40 at 32 px inset 5, 8 minis at 26 px inset 3); .knob keeps size, radius, cursor and position; body-only hover brightening"
    - path: plugins/O-Polystutter/Source/ui/public/js/parameter-bindings.js
      provides: "updateKnobUI writes --fd-rot instead of rotating the whole knob"
    - path: modules/ui/fluted-dial/module.yaml
      provides: "used_by rows for O-Texture, O-Gain, O-Polystutter"
  key_links:
    - from: plugins/O-Texture/CMakeLists.txt
      to: modules/ui/fluted-dial/css/fluted-dial.css
      via: "${PROJECT_NAME}_UIResources SOURCES ${CMAKE_SOURCE_DIR}/modules/ui/fluted-dial/css/fluted-dial.css -> BinaryData::fluteddial_css (same line in O-Gain_UIResources and OPolystutter_UIResources)"
    - from: plugins/O-Texture/Source/PluginEditor.cpp
      to: plugins/O-Texture/Source/ui/public/index.html
      via: "getResource `url == \"/css/fluted-dial.css\"` branch <-> the <link> directly after the eb-garamond link (scripts/serve-ui.js pairs url literals with CMake SOURCES)"
    - from: plugins/O-Polystutter/Source/ui/public/js/parameter-bindings.js
      to: plugins/O-Polystutter/Source/ui/public/index.html
      via: "updateKnobUI sets --fd-rot on the .knob hit element; it inherits to .fluted-dial-pointer, the only element that turns"
    - from: plugins/O-Gain/Source/ui/public/js/app.js
      to: plugins/O-Gain/Source/ui/public/index.html
      via: "knobConfigs[p].svgId -> getElementById(div hit) for drawKnob's --fd-rot write and the unchanged mousedown / dblclick / wheel handlers"
---

<objective>
Convert the knobs of O-Texture, O-Gain and O-Polystutter to the shared fluted dial (modules/ui/fluted-dial 1.2.0), using the D1 recipe (261211-0wj): placement B with an inset, the scale SVG as the hit element's last child (A-lift structure), and --fd-rot as the only rotation write.
- All three pages carry their dials as static markup, so the insertion follows A4 (261211-9iy): one body line plus one verbatim generator scale per dial, with no template and no JS builder.
- Do one plugin at a time: convert, gate, build, install and commit each plugin before the next one starts.

## In-flight check (done first, at plan time; Task 1 step 0 and every C1 repeat it)

HEAD a4f52247 (O-Granulator 1.2.1). Batch base 9207893d. The three plugin trees are byte-identical between the two.

| Plugin | Evidence | Verdict |
|---|---|---|
| O-Texture 0.6.3 | `git status --short --untracked-files=all -- plugins/O-Texture` is empty, and nothing is staged. STATUS has stage 4 / phase verify / status complete, but its `version: 0.6.2` line is stale (CMake says 0.6.3). PLUGINS.md line 50 reads `📦 Installed \| 0.6.3`. Last commit d82f56a3 (0.6.3 host bypass, 2026-11-25). There is no improvements folder; backups go up to v0.6.2. | **IN SCOPE** |
| O-Gain 1.10.1 | Status and index are empty. STATUS has stage 4 / status complete, `version: 1.10.1`. PLUGINS.md line 53 reads `📦 Installed \| 1.10.1`. Last commit c1808831 (STATUS frontmatter sweep, 2026-11-01); the last feature commit was 1.10.1 on 2026-10-27. | **IN SCOPE** |
| O-Polystutter 1.19.1 | Status and index are empty. STATUS has stage complete / status installed, `version: 1.19.1` (line 7). PLUGINS.md line 37 reads `📦 Installed \| 1.19.1`. Last commit 5d5d8cac (preset-manager converge step 2, 2026-11-03). The configure-copied `Source/ui/public/modules/preset-manager.js` is gitignored. | **IN SCOPE** |

- `git diff -- PLUGINS.md` touches none of the three rows.
- The sibling items of batch 261211-cox do not touch these plugins: coy (C2) covers O-Formant, O-GrainScatter and O-TextureForge; cp0 (M) covers modules/effects units and the tuning REF knob, none of which these three embed; cp1 covers O-ReverseDelay.
- The siblings DO edit PLUGINS.md, modules/registry.yaml and modules/ui/fluted-dial/module.yaml concurrently. The registry has 5 foreign uncommitted hunks (@198/457/525/663/732), and its header reads `version: 1.5.38` at HEAD.

Locked user decisions (.planning/quick-batches/261210-lch/ROLLOUT-CONTEXT.md, decisions 1-11, cited as D-01..D-11):
- D-01: every rotary knob becomes the fluted dial, and its value arc is removed.
- D-02: the look comes from the module. Drag, value entry, readouts, ARIA and binding stay; only the rotation write moves to --fd-rot.
- D-03: placement B. A smaller dial is drawn at the SAME centre inside the UNCHANGED click area. No dot may come within 1.0 px of any painted box, in en, fr or zh-Hans, in any pane, tab or state. Centres, captions, readouts and hit boxes move 0 px.
- D-04: a hover lift scales only the body and cap, never the dot scale.
- D-05: --fd-* tokens map to the plugin palette; otherwise the wheat fallback stays.
- D-06: patch bump, a `## [X.Y.Z]` CHANGELOG entry, STATUS, the PLUGINS.md row and the registry used_by row. No tags, no push.
- D-07: a bipolar dial with a centre-detent mark keeps its size and omits the centre dot.
- D-08: a stepped dial with pips gets no dot scale.
- D-09: a dial with something sitting directly on it keeps its class size and omits only the offending dots. Each case is reported.
- D-10: the index and the dots are brown ink (the text-ink token), never the old stem or arc colour.
- D-11: sizes are set per size class.

Planner decisions:

1. **Order: O-Texture (lead), O-Gain, O-Polystutter.** Simplest first.
   - O-Texture: one class of 3, drawn at full size, a 2-element swap per dial, one JS line, and the only ui_* test (whose witness gives the negative control). Its ONNX build proves the build chain on the heaviest bundle early.
   - O-Gain: 3 dials in two classes. The hit element changes tag (svg -> div), and an arc helper block goes.
   - O-Polystutter: last. It has 48 dials in two classes, a whole-knob rotation (so hit rects need the layout measure, decision 9), the lane-off / tape-bypass / entry states, Alt-click and an 8-field PLUGINS.md row.

2. **No shared code.** Each page has its own knob implementation, so each gets its own edit list (objective tables below). What they share is the target structure, placement B in the A-lift form:
   - the hit element keeps its tag (except O-Gain, decision 4), id, classes, data attributes, size, cursor and every handler;
   - its children are exactly `<div class="fluted-dial"><div class="fluted-dial-cap"></div><div class="fluted-dial-pointer"><div class="fluted-dial-index"></div></div></div>` followed by the verbatim output of `node modules/ui/fluted-dial/tools/dial-scale.js --size <drawn> --r <r>` as the LAST child;
   - a page twin `<hit selector> > .fluted-dial { position: absolute; inset: <(hit - drawn) / 2>px; }` centres the body;
   - the hit element is `position: relative` (Texture and Polystutter already are; O-Gain gains it).

3. **Angle law: unchanged.** All three already used -135 + 270 x n, clockwise from 12. O-Gain's arc started at 135 deg from 3 o'clock, which is the same law. So after angle == before angle (+/- 0.5 deg) for every step. Host angles are -135 / -67.5 / +135. Before-angle readers:
   - O-Texture `rotate`: atan2(b, a) of `.knob-indicator`'s computed transform (the translate does not touch a, b).
   - O-Gain `dot`: atan2(cx - 24, 24 - cy) from the arc dot's attributes (viewBox units).
   - O-Polystutter `whole`: atan2(b, a) of the `.knob` element's computed transform.
   - After, everywhere: atan2(b, a) of `.fluted-dial-pointer`'s computed transform.

4. **O-Gain hit element: svg -> div, same box.** `<svg class="knob-svg-container[ small]" id="<x>-knob" viewBox="0 0 48 48" data-param="<p>">` with three children becomes `<div class="knob-svg-container[ small]" id="<x>-knob" data-param="<p>">` holding the dial.
   - The class name, id and data-param stay, so `.knob-svg-container` sizes (48 / 36 + 6 px margin), the tooltip groups (`#<x>-knob-group`, i18n.js 864-867) and the handlers (`getElementById(config.svgId)`) are unchanged (Open question 4).
   - It is a flex item of `.knob-group` (column, align-items center) with an explicit width and height, so the box cannot move; the rect gate proves it.

5. **No arc or face carries information beyond the set value.** O-Gain's three arcs fill from the minimum with `state.getNormalisedValue()`; there is no live, modulation or meter ring. O-Texture and O-Polystutter never had arcs (a face plus indicator bar, and a body plus paper stem). Nothing needs to survive (Open question 1). Losing O-Gain's arc colours (amber Trim, green Gain / Target) is Open question 2.

6. **Exclusions: no module-drawn dial exists on these pages.**
   - A grep for `ref-pitch-knob|ref-knob|analog-eq-unit|compressor-unit|reverb-unit|tuning-panel` over each page, its js/ and CMakeLists.txt returns 0 for all three, and that gate stays 0.
   - O-Gain and O-Texture link no modules. O-Polystutter links grain-engine (DSP) and preset-manager (the preset bar, no knob; `grep -c knob` of its copied JS is 0).
   - **The new CSS cannot leak onto other elements.** The module stylesheet styles only `fluted-dial*` classes and declares no custom properties. Every page twin and hover rule needs a `.fluted-dial` child, which exists only where this plan inserts it. The removed `.knob` declarations (Polystutter, Texture) belong to rules whose only elements are the converted dials (48 and 3 `class="knob"` elements; no module adds a `.knob`).
   - O-Polystutter's `.combo-box` (the subdivision circle) is a select, not a rotary knob, and stays.

7. **Sizing rule (D-03, D-09, D-11), with planning measurements.** This is D1 decision 7.
   - **Fit.** For each dial, fit = the largest ladder size (2 px steps down from the hit size, floor 26) at which all its house dots clear every obstacle by >= 1.0 px in en / fr / zh-Hans at rest, in every i18n state and in the extra states. The class size is the minimum fit over the class.
   - **Obstacles** are every painted box outside the dial's hit subtree, including the neighbours' bodies and dots at their class size (a fixed point; converged in 2 iterations), plus clip ancestors up to the nearest scroller.
   - **Exclusions** are listed in the probe JSON:
     - watermarks: own opacity < 0.5, pointer-events none, positioned, no own text, not a control (O-Gain `img.shell-decoration` at 0.3; O-Texture `body::after` fern at 0.35 and `canvas#xy-pad.frozen::before`; O-Polystutter `div.bug-lane`, `div.progress-bar` and the `seq-disabled` sequencer section);
     - floating layers: absolute or fixed with z-index >= 10 (gear, settings popovers, preset bar, tooltip).
     - A dimmed lane's captions and the combo box stay obstacles: the planning probe was corrected so that only an element's OWN opacity makes it a watermark.
   - **Radius and dots.** The radius follows the house rule: README table, otherwise round(1.2 s) / 2. Dots and H come from the generator defaults (>= 64 px: 11 dots).
   - **Doubled-dot rule.** Facing dots of neighbours must be >= 3 px apart. The minimum is 13.2 px (the Polystutter minis), so no class needs a size change for it.
   - **Uniform classes.** Every per-dial fit equals its class size (Polystutter k42 40 x 32, k32 8 x 26; Gain k36 2 x 36, k48 1 x 44; Texture 3 x 64). So the A1 one-off rule never fires and there is no D-09 case.

8. **Palette (D-05, D-10).** Add a one-line comment plus the tokens at the end of the page's first `:root` block. Aligned as the block's other tokens. The comment reads `/* v<new> fluted-dial tokens (modules/ui/fluted-dial): rim in <walnut token>, index and dots in <ink token>, cap and flutes keep the module wheat; --fd-turn <value> <reason> */`.
   - O-Texture (in css/ouaricon-naturalist.css, `:root` closes at line 63): `--fd-rim: var(--walnut); --fd-ink: var(--ink); --fd-turn: 0.05s; --fd-ease: ease;` (the indicator turned in 0.05 s).
   - O-Gain (index.html, `:root` closes at line 90): `--fd-rim: var(--brown-border); --fd-ink: var(--brown-text); --fd-turn: 0s;` (the arc dot jumped).
   - O-Polystutter (index.html, `:root` closes at line 76, after `--font-icon`): `--fd-rim: var(--walnut); --fd-ink: var(--ink); --fd-turn: 0.05s; --fd-ease: ease;` (the knob turned in 50 ms).
   - All resolve to #8B7355 / #3C2F2F. No page has a dark panel under a dial (O-Gain: bare paper image; Polystutter: paper JPG with the 0.40 wash; Texture: paper), so --fd-scale-ink is not set (A4 dark-panel rule does not apply).
   - Tokens that lose their only consumer stay byte-identical (C1/D1 precedent; Open question 7): Polystutter `--knob-shade` and `--knob-rim`, Texture `--knob-ring`.
   - Comments that list a removed use are reworded:
     - O-Gain line 70 `/* knob fill, hover/focus borders */` -> `/* hover/focus borders */`;
     - O-Gain line 83 drops `trim arc, `;
     - O-Texture naturalist line 50 `slider thumbs, knob pointer, XY trail` -> `slider thumbs, XY trail`.

9. **Hover (D-04) and the Polystutter rotation.** Neither O-Texture nor O-Gain has a hover rule on a knob, and neither gains one.
   - O-Polystutter `.knob:hover { filter: brightness(1.1); }` (374-376) becomes the one-line `.knob:hover > .fluted-dial { filter: brightness(1.1); }`. The cap, flutes and index brighten as before, and the printed dots keep their ink (Open question 6).
   - The old Polystutter knob rotated as a whole (inline `transform: rotate()`, transform-origin centre, 50 ms transition). Its getBoundingClientRect is therefore the rotated square's bounding box (up to 42 x sqrt 2), not its layout box. In the before run, the probe measures each `.knob` hit box with its inline transform set to none and restored immediately after. In the after run, the hit carries no transform. The hit AREA is a border-radius 50% circle at any rotation, so it is identical.
   - None of the three has a keyboard focus ring or a tabindex on a knob, so the A3 focus-ring rule does not apply.

10. **Tests.**
    - **O-Texture** `tests/ui_tip_render_check.js` lines 293-299. The module-ran witness reads `#knob-brightness .knob-indicator`'s inline transform. Re-point it:
      - `(document.getElementById('knob-brightness') || {}).style?.getPropertyValue('--fd-rot') || ''`, checked with `/deg$/`;
      - message `[0] js/main.js ran — the brightness dial carries a JS-written --fd-rot "${alive}"`;
      - the comment above reworded: "the dial's --fd-rot is written ONLY by updateKnob() ... so a populated --fd-rot proves the module reached its bindings".
      - The PASS count stays 335. The test loads through `S.buildRoot`, so the module stylesheet is served.
      - Its `.tooltip` rule parse and `body::after` z-index parse read naturalist.css. The new rules are not `.tooltip` and leave `body::after` untouched.
    - **No ui_* test exists for O-Gain** (i18n-states.json, lufs-harness, ui-stub) **or O-Polystutter** (i18n-states.json, alias-gate, preset-gate, repeat-click, scheduler-harness: DSP only). The after-probe's host-value angle check is their module-ran witness.
    - No hand-built gate tree exists in any of the three.

11. **Wiring (each file's own shape).**
    - **getResource.** The new branch goes directly after the EBGaramond-Bold branch, preceded by two comments: `// v<new>: shared fluted dial stylesheet (modules/ui/fluted-dial)` and `// juce_add_binary_data drops the hyphen: fluteddial_css`. It returns `BinaryData::fluteddial_css` / `fluteddial_cssSize` with the file's own CSS mime: O-Gain and O-Polystutter `"text/css; charset=utf-8"`, O-Texture `"text/css"`.
    - **CMake.** After the EBGaramond-Bold.woff2 SOURCES line, add `        # v<new> shared fluted dial stylesheet from the fluted-dial module` and `        ${CMAKE_SOURCE_DIR}/modules/ui/fluted-dial/css/fluted-dial.css`. The comment names no file and has no parentheses.
    - **Link.** Copy the eb-garamond `<link>` line with `eb-garamond.css` -> `fluted-dial.css`, directly after it, keeping its form. It must come BEFORE the plugin's own stylesheet; on O-Texture that is between line 28 and the naturalist link at 29.
    - No comment anywhere may name `fluted-dial.css`, because the link gate counts it.

12. **STATUS (D-06): the `version:` line only.**
    - O-Texture line 2: `0.6.2` -> `0.6.4`. The stale 0.6.3 is skipped (Open question 11).
    - O-Gain line 2: `1.10.1` -> `1.10.2`.
    - O-Polystutter line 7 (inside the frontmatter that follows its "## Continuation Context" heading): `1.19.1` -> `1.19.2`.
    - Every other byte stays, including last_updated, stage, phase, status and the Polystutter heading. Gate: the plugin commit's STATUS numstat is `1 1`.

13. **Shared-file writer fix.** A4's `9iy-shared.js` sets the PLUGINS.md date at `cells[cells.length - 2]`. On O-Polystutter's 8-field row (an extra `**Packaged:** …` cell) that index hits the Packaged cell. `coz-shared.js` sets `cells[3]` (version) and `cells[5]` (date) explicitly, and asserts afterwards that the row's other cells, including Packaged, are byte-identical.

14. **No module change.** dial-scale 1.2.0 generates every needed scale; no class omits a dot, and the stylesheet needs nothing.
    - If HEAD gains a fluted-dial css/tools commit before or during execution (sibling M may touch the module): re-read it, regenerate every scale with the tool at HEAD, require the selftest to pass, and name the module version in the CHANGELOG.
    - A module change that becomes unavoidable must be its own first commit: minor bump, byte-identical default output, extended selftest, additive and pixel-neutral CSS. Stop and report rather than improvise one.

15. **Alternate-variant sweep.** build-and-install.sh Phase 4 deletes the unsuffixed bundles next to a -dev build. That catches O-Gain.component/.vst3 1.9.5 and O-Polystutter.component/.vst3 1.15.0, both release-branded (manufacturer OuAu, a different AU triple from the -dev OuDv).
    - Before each of those builds, copy both bundles to `backups/<P>/installed-release-<ver>/` (gitignored), let the script sweep, and report it (Open question 12).
    - O-Texture has no unsuffixed bundle; O-TextureForge-dev is a different plugin and is never touched.

Planning-time measurement: `/private/tmp/claude-501/s/966688690358/scratchpad/coz-plan/d2-size.js` (derived from A4's a4-size.js, with the own-opacity watermark fix).
- It ran on the serve-ui tree at the editor frame, in en/fr/zh-Hans, at rest plus every i18n state cumulatively plus the extra states (O-Gain 36 views, O-Polystutter 21, O-Texture 12; 0 page errors, 0 404s).
- Dots were computed analytically from each hit centre.
- Logs: `coz-plan/size-<P>.log` / `size-<P>.json`. The executor's real-circle after-probe is authoritative.

| # | Plugin | Version | Frame | Class: selector, count x hit px, markup | Limiter at hit -> at drawn (tightest neighbour) | Drawn / r / dots (big-small) / H, inset | Omits |
|---|---|---|---|---|---|---|---|
| 1 | O-Texture | 0.6.3 -> 0.6.4 | 800x600 | k64 `.knob[id^=knob-]` 3 x 64 (brightness, mix, outputLevel), static | 8.86 px at 64: brightness dot 0 -> its own `.knob-label` below (en, rest). No neighbour dial within reach (centres 188 px apart) | 64 / 38.5 / 11 (2.2-1.3) / 42, inset 0 | none |
| 2 | O-Gain | 1.10.1 -> 1.10.2 | 380x500 | k48 `#gain-knob` 1 x 48; k36 `#trim-knob`, `#target-knob` 2 x 36 (+6 px margins); static svg -> div | k48: -1.5 px at 48, 0.5 at 46, **1.5 at 44**: top dot -> `#gain-display` above. Facing dots to Trim 21.8 px. k36: 6.9 px at 36: Trim top dot -> `#gain-display`; facing dots 21.8 | k48 44 / 26.5 / 7 (2-1.2) / 30, inset 2; k36 36 / 21.5 / 7 (1.6-1) / 25, inset 0 | none |
| 3 | O-Polystutter | 1.19.1 -> 1.19.2 | 1000x690 | k42 `.knob` 40 x 42 (32 lane: repeats, decay, filter, probability, volume, pan, swing, pitch x 4; tape saturation, wow, flutter, hiss, rolloff, dropout; mix_dry, mix_wet); k32 `.mini-knob .knob` 8 x 32 (`lane<n>_pitch_rand_min/max`); static | k42: -4.0 px at 42 (repeats top dot -> its `.knob-label` above, 2 px gap), 0.9 at 34 (mix_wet -> "label.wet", zh-Hans, entry open), **2.4 at 32** (lane1_repeats / saturation -> label). Neighbour body 22 px, facing dots 18 px, lanes-section clip 12 px. k32: -2.6 at 32, 0.1 at 28, **1.1 at 26** (lane1_pitch_rand_min dot 3 -> "label.min", en, rest). Facing dots MIN/MAX 13.2 px | k42 32 / 19 / 7 (1.6-1) / 22, inset 5; k32 26 / 15.5 / 7 (1.4-0.9) / 18, inset 3 | none |

Step-downs if the real-circle after-probe reads below 1.0 (C6):
- O-Gain k48 (1.5) -> 42 / 25 / 2-1.2 / H 28, inset 3 (3.0 px).
- O-Polystutter k42 (2.4) -> 30 / 18 / 1.6-1 / H 21, inset 6.
- O-Polystutter k32 (1.1) is at the floor (26). If it reads below 1.0, it is a D-09 case: dot 3 is omitted on the offending minis (`--omit 3`) and reported.

Scale SVG viewBoxes (gate literals): 64 `viewBox="-42 -42 84 84"`, 44 `-30 -30 60 60`, 36 `-25 -25 50 50`, 32 `-22 -22 44 44`, 26 `-18 -18 36 36`.

Per-plugin facts (line numbers at HEAD a4f52247):

| Plugin | CMake version line; UI target; EBG-Bold SOURCES line | getResource shape; EBG-Bold branch (insert after it) | Link anchor (copy its form) | CHANGELOG first heading, separator; AU | Installed now |
|---|---|---|---|---|---|
| O-Texture | `    VERSION 0.6.3` (42, unquoted; PROJECT_NAME OuariconTexture); `${PROJECT_NAME}_UIResources`; 138 (below the R5 comment 132-134) | Allman `if (url == …)` / `{` / `return juce::WebBrowserComponent::Resource{` / `makeVector(…),` / `juce::String("…")};` / `}`; 257-262 (the fern branch at 264 follows; Logger 272, nullopt 273) | index.html 28 `    <link rel="stylesheet" href="css/eb-garamond.css">` (4-space, relative, not self-closing); naturalist link at 29 | line 8 `## [0.6.3] — 2026-11-25`, em dash, Keep a Changelog preamble above; aumu OuTx OuDv, O-Texture-dev | O-Texture-dev 0.6.3 AU + VST3, each with Contents/Frameworks/libonnxruntime.1.19.2.dylib + libonnxruntime.dylib symlink |
| O-Gain | `    VERSION 1.10.1` (11); O-Gain_UIResources; 77 | braced: `if (url == "…") {` / `return juce::WebBrowserComponent::Resource {` / `makeVector(…),` / `juce::String("…")` / `};` / `}`; 351-356 (the 404 comment 358, Logger 359, nullopt 360) | index.html 28 `  <link rel="stylesheet" href="css/eb-garamond.css" />` (2-space, self-closing), `<style>` at 29 | line 5 `## [1.10.1] - 2026-10-27`, ` - `; aufx OGan OuDv, O-Gain-dev | O-Gain-dev 1.10.1; unsuffixed O-Gain 1.9.5 (OuAu) |
| O-Polystutter | `    VERSION 1.19.1` (11); OPolystutter_UIResources; 89 | braced as O-Gain; 1139-1144 (the not-found comment 1146, DBG 1147, nullopt 1148) | index.html 29 `<link rel="stylesheet" href="css/eb-garamond.css" />` (copy its indent and form) | line 5 `## [1.19.1] - 2026-11-03`, ` - `; aumf OuPs OuDv, O-Polystutter-dev | O-Polystutter-dev 1.19.1; unsuffixed O-Polystutter 1.15.0 (OuAu) |

Edit sites per plugin. Deleted rules go with their own comments and one adjacent blank line; kept declarations stay byte-identical. Each twin carries a comment of at most 4 lines: `v<new> fluted dial (modules/ui/fluted-dial), placement B: drawn <d> px at the same centre inside the unchanged <hit> px <hit selector>; the scale is the hit's last child; only .fluted-dial-pointer turns, via --fd-rot set in <function>.`

- **O-Texture:**
  - **Markup.** index.html 236-262: each `.knob` (`#knob-brightness`, `#knob-mix`, `#knob-outputLevel`) has two child lines, a face div and an indicator div (238-239, 248-249, 257-258). They become the body line plus the 64 / 38.5 scale line, at the same 20-space indent. Captions and readouts are untouched.
  - **CSS** (css/ouaricon-naturalist.css):
    - `.knob` 385-390 stays (64 x 64, relative, ns-resize).
    - The face rule 392-401 and the indicator rule 403-413 are deleted.
    - The twin `.knob > .fluted-dial { position: absolute; inset: 0; }` goes after `.knob`.
    - Palette per decision 8.
  - **JS** (js/main.js `updateKnob`, 477-500):
    - Delete the indicator lookup (481).
    - Line 494 becomes `knob.style.setProperty('--fd-rot', angle + 'deg');`.
    - The `// Rotation: 0 = -135deg, 1 = +135deg` comment and every other line stay.
    - bindKnob (pointer-capture drag, bindAltReset, dblclick -> attachValueEntry) is untouched.
- **O-Gain:**
  - **Markup.** index.html 1384-1410: per decision 4, each 5-line svg block becomes a 4-line div block: the opening div, the body line, the scale line (k48 44 / 26.5 on `#gain-knob`; k36 36 / 21.5 on `#trim-knob` and `#target-knob`) and `</div>`. The labels, `#trim-value` and `#target-value` are untouched.
  - **CSS** 673-702:
    - The banner `/* SVG Knob */` becomes `/* Dial hit boxes: fluted dials (modules/ui/fluted-dial) */`.
    - `.knob-svg-container` gains `position: relative;` after `cursor: pointer;`.
    - `.knob-svg-container.small` stays byte-identical, including its baseline comment.
    - The track, fill, fill-trim and dot rules (684-702) are deleted.
    - The twins `.knob-svg-container > .fluted-dial { position: absolute; inset: 2px; }` and `.knob-svg-container.small > .fluted-dial { inset: 0; }` (specificity 0,3,0 beats 0,2,0) go after `.knob-svg-container.small`.
    - Palette and comments per decision 8.
  - **JS** (js/app.js):
    - The banner 480-482 `SVG Knob Drawing` becomes `Fluted dial (modules/ui/fluted-dial): only --fd-rot moves`.
    - The constants and the three geometry helpers (483-500) are deleted.
    - `drawKnob(knobId, normalizedValue)` gets this body: `const knob = document.getElementById(knobId); if (!knob) return; knob.style.setProperty('--fd-rot', (-135 + normalizedValue * 270) + 'deg');`.
    - knobConfigs 549-553 keep only `svgId` (`gain-knob`, `trim-knob`, `target-knob`).
    - The calls at 579 and 585 become `drawKnob(config.svgId, initNorm)` / `drawKnob(config.svgId, norm)`.
    - setupSliderKnob's mousedown, dblclick reset and wheel handlers (588-611) and the document drag (556-569) stay byte-identical.
    - Line 426's unrelated comment word "SWEEP" stays.
- **O-Polystutter:**
  - **Markup.** 48 single lines of the form `<div class="knob" id="<id>"[ data-param="<p>"]></div>` (1360-1856) become `<div class="knob" id="<id>"[ data-param="<p>"]><BODY><SCALE></div>` on the same line.
    - SCALE is the 32 / 19 scale for the 40 k42 ids and the 26 / 15.5 scale for the 8 ids matching `_pitch_rand_(min|max)$`.
    - The converter asserts the 48 / 40 / 8 split and that each mini id sits inside a `.mini-knob` container.
  - **CSS:**
    - `.knob` 350-360 loses its gradient background, border, transform-origin and transition. width, height, border-radius 50% (keeps the circular hit area), position and cursor stay. With `* { box-sizing: border-box }` the border-box stays 42 x 42.
    - The stem rule 362-372 is deleted.
    - The hover rule 374-376 moves per decision 9.
    - The twin `.knob > .fluted-dial { position: absolute; inset: 5px; }` goes after `.knob`.
    - The footer stem rule `.footer-knob-container .knob::before` 585-589 is deleted. Its size rule 580-583 is inert (the footer is display:none) and stays.
    - The mini stem rule 635-639 is deleted.
    - `.mini-knob .knob > .fluted-dial { inset: 3px; }` (0,3,0) goes after `.mini-knob .knob` 630-633.
    - Palette per decision 8.
  - **JS** (js/parameter-bindings.js `updateKnobUI`, 475-485): line 478 becomes `knobElement.style.setProperty("--fd-rot", `${degrees}deg`);`, in the file's double-quote and template style. The rotation comment at 476 and everything else stay. bindKnob (mousedown drag, inline grab cursor, Alt-click capture on the parent, dblclick -> startKnobTextInput, valueChangedEvent) is untouched.

Interaction dials (stub id in brackets):
- **O-Texture:** brightness [brightnessSlider], mix [mixSlider], outputLevel [outputLevelSlider].
  - Drag: pointerdown + capture on `.knob`, 40 px up.
  - Host 0 / 0.25 / 1.
  - Double-click opens attachValueEntry: type the readout shown at n = 0.5, then Enter.
  - Alt-click resets to the default.
  - No wheel.
- **O-Gain:** gain_offset, trim, target_level.
  - Drag: mousedown on the hit, document mousemove, 40 px up = +0.2.
  - Host 0 / 0.25 / 1.
  - Double-click RESETS to 0.5; there is no entry.
  - Wheel deltaY -100 = +0.02.
  - No Alt-click.
- **O-Polystutter:** lane1_repeats [lane1_repeats] (k42), lane2_pitch_rand_min [lane2_pitch_rand_min] (k32), mix_wet [mix_wet] (k42, tape row).
  - Drag: mousedown on `.knob`, 0.005 per px.
  - Host 0 / 0.25 / 1.
  - Double-click opens startKnobTextInput: type the n = 0.5 readout, then Enter.
  - Alt-click (capture on the container) resets to paramDefaults.
  - No wheel.
  - Hover: the circles stay still and the `.fluted-dial` computed filter reads brightness(1.1).

States measured and shot:
- **O-Texture:** rest, the `#gear-btn` popover (i18n state), and the extra states freeze on and value entry open on mix. PNG: rest and freeze.
- **O-Gain:** rest plus its 10 i18n states (settings popover, learn states, meter modes, target preset -23). PNG: rest and learn running.
- **O-Polystutter:** rest plus its 3 i18n states (preset dropdown, settings popover, hover help on), and the extra states lane 1 toggled, tape bypassed and value entry open on lane2_decay. PNG: rest and lane 1 toggled.
- Every state is measured; only the listed ones are shot as PNGs.

Gate baselines on the unmodified tree (HEAD a4f52247), run three times each. Raw logs are in `/private/tmp/claude-501/s/966688690358/scratchpad/coz-plan/` (baselines.txt, labels-<P>-r{1,2,3}.txt, O-Texture-tip-r{1,2,3}.txt, check-i18n.txt, selftest.txt, canon-<P>.txt, auval-<code>.txt). All three runs were identical. Every run exited 0 with 0 FAIL, so there are NO pre-existing failures.

| Gate | O-Texture | O-Gain | O-Polystutter |
|---|---|---|---|
| check-ui-labels PASS matches (`grep -o PASS \| wc -l`), exit 0 | 88 | 508 | 172 |
| plugin ui_* gate | ui_tip_render_check 335 PASS, `== ALL CHECKS PASSED ==` | none exists | none exists |
| `auval -v <type> <sub> OuDv` | AU VALIDATION SUCCEEDED (aumu OuTx) | SUCCEEDED (aufx OGan) | SUCCEEDED (aumf OuPs) |
| check-ui-canon `--plugin` | report-only, exit 0 | report-only, exit 0 | report-only, exit 0 |

Further baselines:
- `node scripts/check-i18n.js --strict-v2`: exit 0, "ALL CHECKS PASS — 51 localized plugin(s)".
- `node modules/ui/fluted-dial/tools/dial-scale.js --selftest`: exit 0 (5/5).
- Old-token occurrence counts at HEAD (`grep -oE … | wc -l`):
  - O-Texture: 11 over index.html, css/ouaricon-naturalist.css, js/main.js and tests/ui_tip_render_check.js.
  - O-Gain: 65 over index.html and js/app.js.
  - O-Polystutter: 8 over index.html and js/parameter-bindings.js.
- module.yaml version 1.2.0; used_by ends with O-Granulator 1.2.1. Registry header 1.5.38. The siblings add rows concurrently, so the commit recipe reads both from the HEAD of the moment.
- Tests needing an update: only O-Texture `tests/ui_tip_render_check.js` (decision 10). Unchanged: every i18n-states.json, O-Gain `tests/ui-stub/generic-overrides.json` and `tests/lufs-harness`, and O-Polystutter's alias-gate, preset-gate, repeat-click and scheduler-harness.

## Open questions (non-blocking)

These are non-blocking. The recommended option is what this plan executes, and each one is reported in the SUMMARY.
1. **Extra information in an arc.** None. O-Gain's arcs showed the set value from the minimum, and the other two pages had no arc. Nothing needs preserving, and the CHANGELOG says "looks only".
2. **O-Gain arc colours.** Trim's arc was amber (--knob-ring) and Gain and Target were green (--green-mid). Under D-10 all three indexes are brown ink; Gain stays distinct by size (44 vs 36). Alternative: a per-dial `--fd-ink`, which breaks D-10.
3. **O-Gain dot ink.** The dials sit on the bare paper image, where page text uses black `--ink`. D-10 brown (#3C2F2F, --brown-text) is applied to the index and dots. Alternative: `--fd-scale-ink: var(--ink)` (black dots).
4. **O-Gain names.** The div keeps `knob-svg-container`, the ids and knobConfigs' `svgId`, so CSS sizes, tooltip groups and handlers stay byte-identical. Alternative: rename them to a dial name (cosmetic, touches the handler lines).
5. **Flutes.** The module wheat is kept on all three (D1 precedent). Alternatives: O-Texture `--fd-flute-a: var(--paper-mid); --fd-flute-b: var(--knob-ring)` (its old face gradient), or O-Polystutter's dark walnut body tones. Either diverges from the suite dial.
6. **O-Polystutter hover.** brightness(1.1) moves to the body, so the dots keep their ink. No new lift is added. Alternative: drop the highlight, or add a 1.05 body lift (new behaviour nobody asked for).
7. **Consumerless tokens.** Polystutter `--knob-shade` / `--knob-rim` and Texture `--knob-ring` stay (C1/D1 precedent). Only comments naming removed uses are reworded.
8. **--fd-turn.** O-Texture and O-Polystutter use 0.05s ease, keeping their old feel. O-Gain uses 0s because its dot jumped. Alternative: 0s everywhere (D1).
9. **O-Polystutter sizes 32 / 26.** Every caption sits 2 px above its hit, so 34 / 28 leave 0.9 / 0.1 px. Alternative: 34 with the zh-Hans entry-state overlap accepted, which violates D-03.
10. **O-Gain Gain dial at 44.** 46 leaves 0.5 px to the display. Alternative: 46, which violates D-03.
11. **O-Texture STATUS.** Its version line was never moved to 0.6.3. It goes 0.6.2 -> 0.6.4 directly, and only that line changes.
12. **Release-branded installs.** O-Gain 1.9.5 and O-Polystutter 1.15.0 (OuAu) are swept by build-and-install.sh Phase 4, with copies kept in `backups/<P>/installed-release-<ver>/`. Alternative: copy them back after the build; they carry a different AU triple and do not pin the -dev slot.
13. **O-Polystutter PLUGINS.md Packaged cell** (`v1.12.4 — repackage pending`). It stays byte-identical; only the version and date cells change (decision 13).
14. **Bipolar dials without a centre mark** get full scales; D-07 needs a mark (B1 / C1 / D1 precedent).
15. **O-Polystutter minis at the 26 px floor (1.1 px).** If the real circles read below 1.0, dot 3 is omitted on the offending minis (D-09) and reported, rather than going below the floor.

Purpose: one dial across the suite, delivered by the module. D2 finishes the arc and plain-knob families: one SVG arc page (O-Gain) and two plain CSS knob pages (O-Polystutter, O-Texture).
Output:
- Three patch releases, each built, installed and committed one by one.
- Before/after renders, probe JSON and pixel pairs per plugin.
- A SUMMARY with the per-plugin results and every open question.
</objective>

<execution_context>
@~/.claude/gsd-core/workflows/execute-plan.md
@~/.claude/gsd-core/templates/summary.md
</execution_context>

<context>
@CLAUDE.md
@.planning/quick-batches/261210-lch/ROLLOUT-CONTEXT.md
@modules/ui/fluted-dial/README.md

Read only these regions elsewhere:
- **D1 PLAN** `.planning/quick/261211-0wj-fluted-dial-rollout-d1-arc-knobs/261211-0wj-PLAN.md`, Task 1 steps 1a-1g and 2 (tooling and the cycle C(P)). This plan mirrors them, with static insertion instead of templates.
- **A4 PLAN** `.planning/quick/261211-9iy-fluted-dial-rollout-a4-granulators/261211-9iy-PLAN.md`: static per-dial insertion, the body twin, and the STATUS numstat gate.
- **A3 SUMMARY** `.planning/quick/261211-9ix-…/261211-9ix-SUMMARY.md`: the same-session pixel pair (`9ix-pair.js`). Its focus-ring rule does not apply here (decision 9).
- **Tooling to copy and adapt:**
  - A4's executed tooling in `/private/tmp/claude-501/s/966688690358/scratchpad/9iy/`: 9iy-probe.js, 9iy-pair.js, 9iy-convert.js, 9iy-shared.js (fix per decision 13), 9iy-commit.sh, 9iy-build.sh, 9iy-changelog.js, gates.sh, mkmsg.sh;
  - D1's tooling in `scratchpad/0wj/`;
  - the planning probe `scratchpad/coz-plan/d2-size.js` with `size-<P>.json` / `.log`, and the baseline runner `coz-plan/baseline.sh`.
- **Placement B with an inset:** `git show 70d41f78 -- plugins/O-Comp/Source/ui/public/index.html`.
- **scripts/serve-ui.js exports:** buildRoot, serve, readEditorSize, resolvePlaywright.
- **The generic stub:** `window.__stubStates.sliders.get(id).setNormalisedValue(n)` makes a host-side change; `.getNormalisedValue()` reads the value.
- **Large pages:** O-Gain (1573 lines) and O-Polystutter (1883 lines) index.html are large. Grep for the line numbers in the objective and Read with offset/limit; never Read a whole page.
</context>

<tasks>

<task type="tracer">
  <name>Task 1: Tracer - D2 scratch tooling, then O-Texture 0.6.4 end to end (baseline, probe, size, convert, gates, pixel pair, build, ONNX install check, commit)</name>
  <files>plugins/O-Texture/CMakeLists.txt, plugins/O-Texture/Source/PluginEditor.cpp, plugins/O-Texture/Source/ui/public/index.html, plugins/O-Texture/Source/ui/public/css/ouaricon-naturalist.css, plugins/O-Texture/Source/ui/public/js/main.js, plugins/O-Texture/tests/ui_tip_render_check.js, plugins/O-Texture/CHANGELOG.md, plugins/O-Texture/.planning/STATUS.md, PLUGINS.md, modules/registry.yaml, modules/ui/fluted-dial/module.yaml</files>
  <precondition>Halt if either of these fails, because it means another session holds these paths:
- `git branch --show-current` prints main.
- `git status --short --untracked-files=all -- plugins/O-Texture plugins/O-Gain plugins/O-Polystutter modules/ui/fluted-dial/css modules/ui/fluted-dial/tools` prints nothing (empty at planning, HEAD a4f52247).

module.yaml, registry.yaml and PLUGINS.md may carry a sibling's uncommitted rows; that is expected.</precondition>
  <action>
<!-- planner-discipline-allow: knob-bg -->
<!-- planner-discipline-allow: knob-indicator -->
<!-- planner-discipline-allow: indicator.style -->
This task implements D-01..D-06, D-10 and D-11 on the lead plugin, and builds the tooling that Tasks 2 and 3 reuse unchanged.
- It is the tracer: it proves the whole chain once, on O-Texture. The chain is module CSS -> CMake embed -> resource provider -> page (static body + scale) -> --fd-rot write -> gates -> pixel pair -> build (ONNX bundle) -> install -> commit.
- `$SPX` = `/private/tmp/claude-501/s/966688690358/scratchpad/coz` (mkdir -p; never in the repo).

0. **Read and record** in `$SPX/notes.md`:
   - HEAD, and the in-flight table of the objective re-run (status, staged, last commit per plugin).
   - MODVER: module.yaml `version:` (1.2.0 at planning), and `git log --oneline -3 -- modules/ui/fluted-dial/css modules/ui/fluted-dial/tools` (843fbb81 latest at planning). Apply planner decision 14 if either has moved.
   - The selftest passes.
   - REGVER and the foreign registry hunk list.
   - The SAF gitlink: `git ls-tree HEAD plugins/O-Orbit/libs/SAF` (b6fe188288ecd59fef9e46bf6bfe3ed57f0ee9af).
   - TODAY = `date +%Y-%m-%d`.

1. **Tooling**, written ONCE in `$SPX`. Every script is parameterised by plugin name and terse: one line per check, failures capped at 10 lines.

   a. **`coz-config.json`**: one entry per plugin with the objective tables' values:
      - old and new versions, the CMake version line, the UI target, the getResource shape (allman | braced) and its EBG-Bold branch text, the CSS mime, the link anchor line and the stylesheet that the palette goes in, the CHANGELOG separator, and the AU name and type / subtype codes;
      - OWN, the exact plugin path list (Texture 8, Gain 6, Polystutter 6, as files_modified);
      - the hit selectors and the class function (from d2-size.js);
      - the classes {selector, hit, drawn, r, big, small, dots, H, inset, viewBox};
      - the expected dial count (3 / 3 / 48);
      - the i18n and extra states, the PNG states, and the interaction dials with their capabilities (entry | reset, alt, wheel, hover);
      - the before-angle family (`rotate` | `dot` | `whole`) and the hit-measure mode (`whole` = clear the inline transform for the before rect, Polystutter);
      - the old-token regex and its file list (verify blocks);
      - the alternate-variant bundles to back up (Gain, Polystutter).

   b. **`coz-probe.js <Plugin> size|before|after`.** Start from 9iy-probe.js, fold in d2-size.js as the size mode (keep its own-opacity watermark rule and its fixed point), and keep the load sequence verbatim:
      - serve-ui buildRoot / readEditorSize / serve;
      - `resolvePlaywright().chromium` (null -> exit 77, which is NOT a pass);
      - viewport, networkidle, `document.fonts.ready`, `__setLanguage`, 250 ms settles, the mouse parked at (5,5);
      - i18n states applied cumulatively; extra states after them;
      - animations and transitions frozen before every measure.

      D2 specifics:
      - **Obstacles** are every painted box outside THIS dial's hit subtree, including the other dials' `.fluted-dial` bodies and real scale circles. Exclusions are listed in the JSON, as in planner decision 7.
      - **before / after modes** record:
        - PNGs of the config states in each language at deviceScaleFactor 1 and 4;
        - a rect map, keyed by DOM path, of every element outside the hit subtrees plus every hit box, per state and language. Polystutter's before-run hit rect is measured with the inline transform cleared (planner decision 9);
        - scrollWidth / scrollHeight of documentElement and of every scroll or clip container;
        - each dial's computed opacity per state.
      - **Interaction**, with identical steps in both runs, per the objective list. Record the normalised value, the readout text and the index angle after each step (angle readers per planner decision 3).
      - **after mode also asserts**, writing `after-probe.json` with `pass` and every number:
        - rect delta <= 0.01 px for every recorded box in every state and language, and identical scroll metrics;
        - the DOM count of `.fluted-dial` and of `svg.fluted-dial-scale` equals the config count, and every scale SVG is the LAST child of its hit element;
        - each `.fluted-dial` centre equals its hit centre within 0.01 px, and its width equals the class drawn size;
        - each scale SVG is centred within 0.01 px, and its circle count equals the class dots;
        - the minimum real-circle dot clearance is >= 1.0 px in every view (print the minimum and its pair), and facing neighbour dots are >= 3 px apart;
        - interaction values and readouts equal the before run;
        - after angle == before angle +/- 0.5 deg at each step, with host angles -135 / -67.5 / +135;
        - opacities are equal in every state;
        - hover over each interaction dial: every circle box is sampled every rAF for 160 ms and once at 250 ms, with max delta vs rest <= 0.01 px. The `.fluted-dial` computed transform reads none. Its computed filter reads brightness(1.1) on Polystutter at 250 ms, and none elsewhere and at rest;
        - colours: `.fluted-dial-index` background and the first circle's fill both equal rgb(60, 47, 47).
      - It saves `after-crop-<class>-4x.png` for one dial per class.
      - Output folder: `plugins/<P>/.planning/improvements/261210-fluted-dial/` (untracked).

   c. **`coz-pair.js <Plugin> [--same]`** = 9iy-pair.js with D2 masks.
      - Before = a serve-ui root whose OWN UI files are overwritten with the HEAD blobs; after = the worktree. Both run in one browser session.
      - Views: rest in en / fr / zh-Hans at deviceScaleFactor 1 and 4, plus O-Polystutter lane 1 toggled.
      - Pixels differing OUTSIDE the masks must be 0. A mask is the hit box + 10 px (the old Texture face shadow and the new body shadow both fit) united with the scale SVG box.
      - It writes `pair.json` {pass, worst} and the crops `pair-<lang>-4x.png`.
      - `--same` runs HEAD against HEAD and must read 0 changed pixels everywhere; this is the noise control.

   d. **`coz-convert.js <Plugin>`**, modelled on 9iy-convert.js. It builds every new file in memory and asserts an exact occurrence count for each anchor; any mismatch aborts with NOTHING written. Then it writes:
      - CMakeLists.txt: the version line, and the comment plus module path after the EBG-Bold SOURCES line (planner decision 11);
      - PluginEditor.cpp: the branch in the configured shape, directly after the EBG-Bold branch (count 1);
      - the page, each step asserting its count:
        - the link line;
        - the palette tokens and comment, plus the comment rewords (planner decision 8);
        - the CSS edits and twins (objective edit sites);
        - the per-dial markup, with SCALE = the verbatim output of `node modules/ui/fluted-dial/tools/dial-scale.js --size <drawn> --r <r>` per class;
        - the JS edit (objective edit sites). Every handler, readout, guard and format call stays byte-identical;
      - the test edit (planner decision 10, O-Texture only);
      - STATUS.md: the version line only (planner decision 12).

      After writing, assert:
      - the plugin's old-token count is 0 (the verify regex);
      - the `class="fluted-dial"` count = the `class="fluted-dial-scale"` count = the config dial count, and the viewBox counts per class;
      - exactly one `fluted-dial.css` in the page;
      - exactly one `setProperty(` + `'--fd-rot'` / `"--fd-rot"` write in the JS file;
      - STATUS differs from `git show HEAD:<STATUS>` in exactly one line, the version line.

   e. **`coz-shared.js <Plugin> <new> <TODAY> [--worktree|--blob]`** = 9iy-shared.js with the PLUGINS.md cell fix (planner decision 13). It:
      - sets the PLUGINS.md version and date cells and asserts the other cells are byte-identical;
      - bumps the registry header patch and appends the used_by row at the end of the fluted-dial block;
      - adds the module.yaml used_by row.

      It is idempotent. Never run scripts/regen-registry-used-by.sh.

   f. **`coz-commit.sh <Plugin> <msgfile> <new> <TODAY>`** = 9iy-commit.sh with OWN read from the config and the exact expected file list = OWN + the three shared files (Texture 11, Gain 9, Polystutter 9). Its checks:
      - main, with `git branch --show-current` and `git status --short` printed immediately before the commit;
      - the foreign-staged list;
      - a temp index from OLD (`git read-tree "$OLD"`, then `git update-index --add -- <OWN files>`; never a directory, never `git add`);
      - the three shared blobs rebuilt from OLD with `coz-shared.js --blob`;
      - the SAF guard: abort if any changed path matches `^plugins/O-Orbit/libs/SAF(/|$)`, unless `git ls-tree` of the SAF gitlink is equal in OLD and NEW;
      - commit-tree, then `git update-ref refs/heads/main NEW OLD` (rerun from the top if HEAD moved);
      - resync of own paths, skipping foreign-staged ones;
      - foreign registry hunks unchanged;
      - the plugin clean vs HEAD;
      - no tag.

   g. **`coz-build.sh <Plugin> <new>`** = 9iy-build.sh:
      - It backs up the configured alternate-variant bundles first (planner decision 15).
      - It runs the exact-process waiter `while pgrep -x ninja >/dev/null || pgrep -x cmake >/dev/null; do sleep 10; done`, then `./scripts/build-and-install.sh <P>`. Never `pgrep -f`; never overlap another batch's build.
      - Marker check: the installed AU and VST3 binaries each contain `fd-cap-edge` (module stylesheet), `--fd-rot` (page JS) and `fluted-dial-pointer` (`grep -a -c`).
      - It checks the AU CFBundleShortVersionString == <new>, that `auval -a` lists `<P>-dev`, and that `auval -v <type> <sub> OuDv` prints AU VALIDATION SUCCEEDED.
      - It prints whether the unsuffixed variant is absent.
      - Afterwards `git status --short -- plugins/<P>` may show only OWN files plus the untracked improvements folder.

   h. **`$SPX/ledger.tsv`**: one line per plugin with plugin, verdict, drawn sizes, omits, min clearance + pair, pair worst, gate counts before / after, and commit hash or reason. It is the SUMMARY's source if context runs short.

2. **Per-plugin cycle C(P).** Defined once here; Tasks 2 and 3 run it unchanged.
   - **C1.** Precondition: main, and `git status --short --untracked-files=all -- plugins/<P>` is empty.
     - If any file of P shows a change (a sibling session), compare `git show HEAD:<path>` with the worktree. Record the foreign edit in the ledger, leave it untouched, and skip P as not started. Never overwrite another session's edit.
     - Back up with `.claude/skills/plugin-improve/assets/backup-template.sh <P> <old>`, then run `scripts/verify-backup.sh <P> <old>`.
   - **C2.** Baselines on the unmodified tree, each long run in the background:
     - check-ui-labels: exit and PASS matches;
     - every `plugins/<P>/tests/ui_*.js`: exit, PASS matches, the summary line and every `FAIL:` line;
     - check-i18n --strict-v2 exit.
     - Values must equal the objective table. If not, record the new value as the baseline and say so in the SUMMARY.
   - **C3.** `coz-probe.js <P> before`.
   - **C4.** `coz-probe.js <P> size`. Compare it with the objective row. The probe is authoritative: use its values, record any difference, and add it to the SUMMARY's open questions.
   - **C5.** `coz-convert.js <P>`.
   - **C6.** `coz-probe.js <P> after`, then `coz-pair.js <P>`.
     - If only the clearance assertion fails, step the offending class down per the objective step-down list: restore with `git restore -- plugins/<P>`, then re-run C5 and C6. At most two steps. At the 26 px floor, use the D-09 omit instead (Open question 15).
     - Any other failure: fix it in the dial markup, CSS or JS only, never in a caption, readout or layout box. If that cannot be done, restore the plugin, ledger it as not converted, and continue (ROLLOUT rule).
   - **C7.** Gates on the edited tree, all equal to C2 and never weakened: check-ui-labels, every plugin ui_* check, check-i18n --strict-v2 and the dial-scale selftest. Also run `node scripts/check-ui-canon.js --plugin <P>` (report-only) and record that the knob block differs from canon by design.
   - **C8.** Bookkeeping.
     - Insert the CHANGELOG entry `## [<new>]<sep><TODAY>` before the first existing `## [` heading (9iy-changelog.js):
       - bold line: "New dials. Looks only: no parameter, DSP, state or interaction change.";
       - `### Changed`:
         - all N dials are now the suite's fluted dial from the shared fluted-dial module MODVER (fluted rim, smooth cap, ink index line, printed dot scale with larger dots at minimum, centre and maximum; the rim and cap stay still, only the index turns);
         - what is gone: Gain "the value arcs and their dots"; Polystutter "the turning walnut knob and its paper stem"; Texture "the knob face and the green indicator bar";
         - "The index sweeps from 7:30 to 4:30 as before.";
         - sizes: `drawn <sizes> px at the same centres inside the unchanged <hits> px click areas, so the printed scales clear <limiters>`, or `the dials draw at their full <hit> px click areas`;
         - plugin lines: Polystutter "hovering brightens the dial body only; the printed scale keeps its ink"; Gain "the green and amber value arcs are gone; the Gain dial stays the larger one";
         - "Captions, readouts and click areas do not move.";
       - `### Testing`:
         - gate counts equal to <old>;
         - renders at the editor frame 1x / 4x in en / fr / zh-Hans across the states;
         - the minimum dot clearance and its pair;
         - the pixel pair: 0 changed pixels outside the dials;
         - interaction equality with <old>;
         - Texture only: the tip-check witness re-pointed.
     - Then the STATUS edit if convert did not make it, and `coz-shared.js <P> <new> <TODAY> --worktree`.
   - **C9.** `coz-build.sh <P> <new>` with run_in_background and the log `$SPX/build-<P>.log`. Wait for the notification; every line must be PASS.
   - **C10.** Write the commit message file:
     - Subject: `improve: <P> v<new> - fluted dials from the shared fluted-dial module (<clause>; only the index turns)`.
     - Body: 4-6 lines covering the structure (static body + scale as the hit's last child, the inset), the palette, CMake + getResource symbol, the --fd-rot write site, tests touched, gates and clearance.
     - Run `coz-commit.sh <P> <msgfile> <new> <TODAY>`. Never `git add -A`, never `commit -a`, never a tag, never push. The improvements folder and backups stay untracked.
   - **C11.** Write the ledger line.
   - **Context discipline.**
     - Never print a whole file or a whole probe JSON.
     - Read only the `after-crop-*` and `pair-*-4x` images.
     - If context runs short after any C10, stop and write the SUMMARY from the ledger, listing the remaining plugins as not started.

3. **Run C(O-Texture).** Expected: one class at 64 (inset 0, r 38.5, 11 dots 2.2 / 1.3, H 42), no omits.
   - Edits per the objective's O-Texture sites. Notes:
     - the palette and the twin go in css/ouaricon-naturalist.css;
     - the link goes between index.html lines 28 and 29;
     - the getResource branch is Allman after 257-262 with `juce::String("text/css")`;
     - the test is planner decision 10.
   - STATUS changes only line 2, to `version: 0.6.4`. `stage: 4`, `phase: verify`, `status: complete`, `last_updated: 2026-02-15` and `next_action: install_or_publish` stay.
   - **Negative controls,** once, after C7 and before C8:
     - Remove the `/css/fluted-dial.css` getResource branch. `node scripts/check-ui-labels.js --plugin O-Texture` must fail on "every requested resource was served" (404 /css/fluted-dial.css). Restore the branch byte for byte and re-run until it passes.
     - Point the tip-check witness back at the old indicator selector in a scratch copy run. The `[0] js/main.js ran` check must FAIL. Restore.
     - Run `coz-pair.js O-Texture --same`: it must read 0 changed pixels in every view.
   - **ONNX build specifics (C9):**
     - build-and-install.sh resolves the OuariconTexture target. Its macOS POST_BUILD step copies libonnxruntime 1.19.2 into `Contents/Frameworks` of both bundles; this plan does not touch that step, ModelData or the anira fetch (build/_deps/anira-src is present).
     - If configure stops in another plugin's FetchContent (the umappp / sanisizer rebase trap), reset that clone to origin/master as the memory note says and re-run. It is build/_deps, never committed.
     - After install, check for the AU and the VST3:
       - `Contents/Frameworks/libonnxruntime.1.19.2.dylib` is a regular file, and `libonnxruntime.dylib` is a symlink to it;
       - `otool -L Contents/MacOS/O-Texture-dev` lists `@rpath/libonnxruntime.1.19.2.dylib`, and the LC_RPATH is `@loader_path/../Frameworks`;
       - there is no anira dylib in the load commands;
       - `auval -v aumu OuTx OuDv` succeeds, which loads the runtime.
     - The build log's onnx lines go in the ledger.
   - Look at the 4x crop: the flutes are even, the 11 dots clear the caption, and the index is brown.
   - Commit subject clause: `knob faces and indicator bars replaced; drawn at the full 64 px click areas with an 11-dot scale`.
  </action>
  <verify>
    <automated>node modules/ui/fluted-dial/tools/dial-scale.js --selftest >/dev/null && P=O-Texture && U=plugins/$P/Source/ui/public && F=$U/index.html && S=plugins/$P/.planning/STATUS.md && D=$PWD/plugins/$P/.planning/improvements/261210-fluted-dial && OLD='knob-(bg|indicator)\b|indicator\.style' && test "$(cat $F $U/css/ouaricon-naturalist.css $U/js/main.js plugins/$P/tests/ui_tip_render_check.js | grep -oE "$OLD" | wc -l)" -eq 0 && test "$(grep -o 'class="fluted-dial"' $F | wc -l)" -eq 3 && test "$(grep -o 'class="fluted-dial-scale"' $F | wc -l)" -eq 3 && test "$(grep -o 'viewBox="-42 -42 84 84"' $F | wc -l)" -eq 3 && test "$(grep -o 'fluted-dial.css' $F | wc -l)" -eq 1 && test "$(grep -oE "setProperty\(['\"]--fd-rot" $U/js/main.js | wc -l)" -eq 1 && test "$(grep -oE -- '--fd-(rim|ink): var\(--(walnut|ink)\)' $U/css/ouaricon-naturalist.css | wc -l)" -eq 2 && grep -q 'modules/ui/fluted-dial/css/fluted-dial.css' plugins/$P/CMakeLists.txt && grep -q '"/css/fluted-dial.css"' plugins/$P/Source/PluginEditor.cpp && grep -qE '^ +VERSION 0\.6\.4$' plugins/$P/CMakeLists.txt && test "$(grep -o '^## \[0.6.4\]' plugins/$P/CHANGELOG.md | wc -l)" -eq 1 && grep -qx 'version: 0.6.4' $S && grep -qx 'last_updated: 2026-02-15' $S && C="$(git log -1 --format=%H -- $S)" && SJ="$(git log -1 --format=%s "$C")" && printf '%s\n' "$SJ" | grep -q "^improve: $P v0.6.4 " && NS="$(git diff --numstat "$C~1" "$C" -- $S)" && test "$(printf '%s\n' "$NS" | awk '{print $1" "$2}')" = "1 1" && L="$(node scripts/check-ui-labels.js --plugin $P)" && test "$(printf '%s\n' "$L" | grep -o PASS | wc -l)" -eq 88 && T="$(node plugins/$P/tests/ui_tip_render_check.js 2>&1)" && printf '%s\n' "$T" | grep -qF '== ALL CHECKS PASSED ==' && test "$(printf '%s\n' "$T" | grep -o PASS | wc -l)" -eq 335 && node scripts/check-i18n.js --strict-v2 >/dev/null && git diff --quiet HEAD -- plugins/$P && REG="$(git show HEAD:modules/registry.yaml)" && test "$(printf '%s\n' "$REG" | awk '/^  - name: fluted-dial$/{f=1;next} /^  - name: /{f=0} f' | grep -o "plugin: $P\$" | wc -l)" -eq 1 && MY="$(git show HEAD:modules/ui/fluted-dial/module.yaml)" && test "$(printf '%s\n' "$MY" | grep -o "plugin: $P\$" | wc -l)" -eq 1 && PL="$(git show HEAD:PLUGINS.md)" && test "$(printf '%s\n' "$PL" | grep -E "^\| $P \|" | awk -F'|' '{print $4}' | tr -d ' ')" = 0.6.4 && node -e 'process.exit(require(process.argv[1]).pass===true?0:1)' "$D/after-probe.json" && node -e 'process.exit(require(process.argv[1]).pass===true?0:1)' "$D/pair.json" && auval -v aumu OuTx OuDv 2>&1 | grep -qF 'AU VALIDATION SUCCEEDED' && for B in "$HOME/Library/Audio/Plug-Ins/Components/$P-dev.component/Contents" "$HOME/Library/Audio/Plug-Ins/VST3/$P-dev.vst3/Contents"; do grep -aqF 'fd-cap-edge' "$B/MacOS/$P-dev" && test -f "$B/Frameworks/libonnxruntime.1.19.2.dylib" && test -L "$B/Frameworks/libonnxruntime.dylib" && otool -L "$B/MacOS/$P-dev" | grep -qF '@rpath/libonnxruntime.1.19.2.dylib' || exit 1; done && SAF="$(git ls-tree HEAD plugins/O-Orbit/libs/SAF)" && test "$(printf '%s\n' "$SAF" | awk '{print $3}')" = b6fe188288ecd59fef9e46bf6bfe3ed57f0ee9af && TG="$(git tag --points-at HEAD)" && test -z "$TG"</automated>
    Gate baselines (O-Texture; HEAD values measured at a4f52247; run the line in the background):
    - dial-scale selftest exit [HEAD=0 EXPECT==0 GUARD MUTATION: change one cx in the selftest's reference scale, it prints FAIL and exits 1]
    - old-token count over the 4 files [HEAD=11 EXPECT==0 GUARD MUTATION: keep the deleted indicator CSS rule, the count reads 1]
    - `class="fluted-dial"` [HEAD=0 EXPECT==3]; `class="fluted-dial-scale"` [HEAD=0 EXPECT==3]; 64 viewBox [HEAD=0 EXPECT==3]
    - fluted-dial.css link [HEAD=0 EXPECT==1]
    - --fd-rot write in main.js [HEAD=0 EXPECT==1 GUARD MUTATION: leave the old indicator write, the old-token count reads 2 and the probe's host angle stays at the CSS default 0deg]
    - palette tokens in naturalist.css [HEAD=0 EXPECT==2]
    - CMake module path [HEAD=0 EXPECT>=1]; getResource url [HEAD=0 EXPECT>=1]; `VERSION 0.6.4` [HEAD=0 EXPECT==1]; `[0.6.4]` heading [HEAD=0 EXPECT==1]
    - STATUS:
      - version 0.6.4 [HEAD=0 EXPECT==1]
      - last_updated [HEAD=1 EXPECT==1 GUARD MUTATION: set last_updated to TODAY, its grep -qx fails; this pins an untouched field]
      - last STATUS commit subject is the 0.6.4 improve [HEAD=c1808831 frontmatter sweep EXPECT==improve: O-Texture v0.6.4]
      - its numstat [HEAD="1 0" EXPECT=="1 1" GUARD MUTATION: also bump last_updated, it reads "2 2"]
    - check-ui-labels PASS [HEAD=88 EXPECT==88 GUARD MUTATION: delete the /css/fluted-dial.css getResource branch, the 404 fails "every requested resource was served"]
    - tip check:
      - ALL CHECKS PASSED line [HEAD=1 EXPECT==1 GUARD MUTATION: keep the old indicator witness selector, `[0] js/main.js ran` FAILs and the summary becomes a FAILED line]
      - PASS matches [HEAD=335 EXPECT==335 GUARD MUTATION: same, one PASS becomes FAIL]
    - check-i18n exit [HEAD=0 EXPECT==0 GUARD MUTATION: drop O-Texture's /js/i18n.js getResource branch, assertion 8 fails]
    - registry fluted-dial used_by at HEAD [HEAD=0 EXPECT==1]; module.yaml used_by [HEAD=0 EXPECT==1]; PLUGINS.md version cell [HEAD=0.6.3 EXPECT==0.6.4]
    - after-probe pass [HEAD=absent EXPECT==true]
    - pair pass [HEAD=absent EXPECT==true GUARD MUTATION: leave the old face's box-shadow on `.knob`, pixels outside the dial mask change and pair.json reads false]
    - auval -v [HEAD=SUCCEEDED EXPECT==SUCCEEDED]
    - per installed bundle:
      - `fd-cap-edge` in the binary [HEAD=0 EXPECT>=1]
      - Frameworks dylib file and symlink [HEAD=present EXPECT==present GUARD MUTATION: delete the AU's Frameworks/libonnxruntime.dylib symlink, `test -L` fails]
      - `@rpath/libonnxruntime.1.19.2.dylib` load command [HEAD=1 EXPECT==1 GUARD MUTATION: link the target against a different onnxruntime (for example an absolute /usr/local libonnxruntime.dylib), the load command no longer names the @rpath 1.19.2 dylib and the grep fails]
    - SAF gitlink [HEAD=b6fe1882 EXPECT==b6fe1882]
    - tags at HEAD [HEAD=0 EXPECT==0 GUARD MUTATION: `git tag probe-tag HEAD` makes `git tag --points-at HEAD` print one line; delete the tag afterwards]

    Probe content:
    - rect and scroll delta <= 0.01 px in en/fr/zh-Hans across rest, the gear state, freeze on and entry open;
    - 3 dials at 64 px, inset 0, 11 circles each;
    - minimum clearance >= 1.0 px (planning 8.86);
    - interaction equal to 0.6.3 (drag, host, entry, Alt-click), with angles equal to before;
    - no transform or filter on hover;
    - index and dots rgb(60, 47, 47);
    - pixel pair and `--same` control both 0 outside the masks.
  </verify>
  <done>O-Texture 0.6.4 meets all of the following:
- Its 3 knobs are 64 px fluted dials with 11-dot scales inside the unchanged `.knob` boxes, with a brown index on the unchanged sweep.
- Every gate equals its baseline, the negative controls failed and then passed, and after-probe.json and pair.json pass.
- It is built and installed with libonnxruntime 1.19.2 still in both bundles' Frameworks, auval -v succeeds, and it is committed in its own 11-file temp-index commit with only the STATUS version line changed.
- The tooling and the ledger exist in `$SPX` for Tasks 2-3.</done>
</task>

<task type="auto">
  <name>Task 2: Run C(P) for O-Gain 1.10.2 (svg hits become divs; two classes)</name>
  <files>plugins/O-Gain/CMakeLists.txt, plugins/O-Gain/Source/PluginEditor.cpp, plugins/O-Gain/Source/ui/public/index.html, plugins/O-Gain/Source/ui/public/js/app.js, plugins/O-Gain/CHANGELOG.md, plugins/O-Gain/.planning/STATUS.md, PLUGINS.md, modules/registry.yaml, modules/ui/fluted-dial/module.yaml</files>
  <precondition>Task 1 has finished: `git log -1 --format=%s -- plugins/O-Texture` starts with `improve: O-Texture v0.6.4`, `$SPX/coz-convert.js` and `$SPX/coz-commit.sh` exist, and `git status --short --untracked-files=all -- plugins/O-Gain` prints nothing.</precondition>
  <action>
<!-- planner-discipline-allow: knob-track -->
<!-- planner-discipline-allow: knob-fill -->
<!-- planner-discipline-allow: knob-dot -->
<!-- planner-discipline-allow: describeArc -->
<!-- planner-discipline-allow: polarToXY -->
<!-- planner-discipline-allow: degToRad -->
<!-- planner-discipline-allow: START_ANGLE -->
<!-- planner-discipline-allow: END_ANGLE -->
<!-- planner-discipline-allow: KNOB_CX -->
<!-- planner-discipline-allow: const SWEEP -->
<!-- planner-discipline-allow: trackId -->
<!-- planner-discipline-allow: fillId -->
<!-- planner-discipline-allow: dotId -->
<!-- planner-discipline-allow: <svg class="knob-svg-container -->
This task implements D-01..D-06, D-10 and D-11 on O-Gain with Task 1's cycle, unchanged except for the plugin-specific steps below.

1. **C(O-Gain).** Expected: k48 `#gain-knob` 48 -> 44 (inset 2, r 26.5, 7 dots 2 / 1.2, H 30) and k36 `#trim-knob` / `#target-knob` 36 (inset 0, r 21.5, 7 dots 1.6 / 1, H 25). No omits.
   - **Markup** (planner decision 4): each svg hit becomes a div with the same class list, id and data-param. The viewBox goes, and the three arc children go.
     - The div holds the body line and the class scale, at the svg's indent + 2.
     - The `.knob-group` wrappers, captions and readouts are byte-identical.
   - **CSS:**
     - `.knob-svg-container` gains `position: relative;`.
     - The track, fill, fill-trim and dot rules go.
     - The two twins go after `.knob-svg-container.small` (inset 2px; small inset 0).
     - The banner and :root edits follow planner decision 8 (tokens `--fd-rim: var(--brown-border); --fd-ink: var(--brown-text); --fd-turn: 0s;` before line 90; comment rewords at 70 and 83).
   - **JS** per the objective's O-Gain sites: the constants and geometry helpers go, drawKnob(knobId, normalizedValue) writes --fd-rot, knobConfigs keep only svgId, and the calls at 579 / 585 drop the three arc ids. Lines 556-569 and 588-611 stay byte-identical.
   - **Wiring:** braced getResource after 351-356 with `"text/css; charset=utf-8"`. The link is a new line after index.html 28, in the same 2-space, self-closing form, before `<style>`. CMake comes after line 77; the version is `    VERSION 1.10.2`.
   - **Probe:**
     - the before angle uses `dot` (planner decision 3);
     - interaction on all three dials: drag, host, double-click reset to 0.5, wheel;
     - the 10 i18n states;
     - the `img.shell-decoration` watermark stays excluded and listed;
     - the k48 real-circle clearance to `#gain-display` is the tightest (planning 1.5 px). If it reads below 1.0, apply the step-down to 42 (inset 3).
   - **Tests:** none to update; tests/ui-stub and lufs-harness are untouched. C7 expects check-ui-labels 508.
   - **STATUS** changes only line 2, to `version: 1.10.2`. `plugin: O-Gain`, `stage: 4`, `phase: null`, `status: complete` and `last_updated: 2026-03-07` stay.
   - **CHANGELOG** ` - ` separator, inserted before line 5.
   - **Build:** coz-build.sh first copies `O-Gain.component` / `O-Gain.vst3` (1.9.5) to `backups/O-Gain/installed-release-1.9.5/`. build-and-install.sh then sweeps them with its ALTERNATE-variant warning, which goes in the ledger (Open question 12). auval -v aufx OGan OuDv.
   - Commit subject clause: `arc knobs replaced; the svg hit elements become divs with the same ids and boxes; Gain drawn 44 px at the same centre inside its unchanged 48 px click area, Trim and Target at their full 36 px`.

2. After the commit:
   - check the ledger line;
   - check that `git diff -- modules/registry.yaml` still shows only foreign hunks;
   - check that `ls backups/O-Gain/installed-release-1.9.5` lists both bundles.
  </action>
  <verify>
    <automated>P=O-Gain && U=plugins/$P/Source/ui/public && F=$U/index.html && J=$U/js/app.js && S=plugins/$P/.planning/STATUS.md && D=$PWD/plugins/$P/.planning/improvements/261210-fluted-dial && OLD='knob-(track|fill|dot)\b|describeArc|polarToXY|degToRad|START_ANGLE|END_ANGLE|KNOB_(CX|CY|R)\b|const SWEEP|trackId|fillId|dotId|<svg class="knob-svg-container' && test "$(cat $F $J | grep -oE "$OLD" | wc -l)" -eq 0 && test "$(grep -o '<div class="knob-svg-container' $F | wc -l)" -eq 3 && test "$(grep -o 'class="fluted-dial"' $F | wc -l)" -eq 3 && test "$(grep -o 'class="fluted-dial-scale"' $F | wc -l)" -eq 3 && test "$(grep -o 'viewBox="-30 -30 60 60"' $F | wc -l)" -eq 1 && test "$(grep -o 'viewBox="-25 -25 50 50"' $F | wc -l)" -eq 2 && test "$(grep -o 'fluted-dial.css' $F | wc -l)" -eq 1 && test "$(grep -oE "setProperty\(['\"]--fd-rot" $J | wc -l)" -eq 1 && test "$(grep -oE -- '--fd-(rim|ink): var\(--brown-(border|text)\)' $F | wc -l)" -eq 2 && grep -q 'modules/ui/fluted-dial/css/fluted-dial.css' plugins/$P/CMakeLists.txt && grep -q '"/css/fluted-dial.css"' plugins/$P/Source/PluginEditor.cpp && grep -qE '^ +VERSION 1\.10\.2$' plugins/$P/CMakeLists.txt && test "$(grep -o '^## \[1.10.2\]' plugins/$P/CHANGELOG.md | wc -l)" -eq 1 && grep -qx 'version: 1.10.2' $S && grep -qx 'last_updated: 2026-03-07' $S && C="$(git log -1 --format=%H -- $S)" && SJ="$(git log -1 --format=%s "$C")" && printf '%s\n' "$SJ" | grep -q "^improve: $P v1.10.2 " && NS="$(git diff --numstat "$C~1" "$C" -- $S)" && test "$(printf '%s\n' "$NS" | awk '{print $1" "$2}')" = "1 1" && L="$(node scripts/check-ui-labels.js --plugin $P)" && test "$(printf '%s\n' "$L" | grep -o PASS | wc -l)" -eq 508 && node scripts/check-i18n.js --strict-v2 >/dev/null && git diff --quiet HEAD -- plugins/$P && REG="$(git show HEAD:modules/registry.yaml)" && test "$(printf '%s\n' "$REG" | awk '/^  - name: fluted-dial$/{f=1;next} /^  - name: /{f=0} f' | grep -o "plugin: $P\$" | wc -l)" -eq 1 && MY="$(git show HEAD:modules/ui/fluted-dial/module.yaml)" && test "$(printf '%s\n' "$MY" | grep -o "plugin: $P\$" | wc -l)" -eq 1 && PL="$(git show HEAD:PLUGINS.md)" && test "$(printf '%s\n' "$PL" | grep -E "^\| $P \|" | awk -F'|' '{print $4}' | tr -d ' ')" = 1.10.2 && node -e 'process.exit(require(process.argv[1]).pass===true?0:1)' "$D/after-probe.json" && node -e 'process.exit(require(process.argv[1]).pass===true?0:1)' "$D/pair.json" && auval -v aufx OGan OuDv 2>&1 | grep -qF 'AU VALIDATION SUCCEEDED' && grep -aqF 'fd-cap-edge' "$HOME/Library/Audio/Plug-Ins/Components/$P-dev.component/Contents/MacOS/$P-dev" && grep -aqF 'fd-cap-edge' "$HOME/Library/Audio/Plug-Ins/VST3/$P-dev.vst3/Contents/MacOS/$P-dev" && test -d backups/$P/installed-release-1.9.5 && SAF="$(git ls-tree HEAD plugins/O-Orbit/libs/SAF)" && test "$(printf '%s\n' "$SAF" | awk '{print $3}')" = b6fe188288ecd59fef9e46bf6bfe3ed57f0ee9af && TG="$(git tag --points-at HEAD)" && test -z "$TG"</automated>
    Gate baselines (O-Gain; measured at a4f52247; run in the background):
    - old-token count over index.html + app.js [HEAD=65 EXPECT==0 GUARD MUTATION: keep the deleted dot rule, the count reads 1]
    - div hits [HEAD=0 EXPECT==3 GUARD MUTATION: convert only two of the three svg blocks, the count reads 2 and the old-token count reads 1]
    - `class="fluted-dial"` [HEAD=0 EXPECT==3]; scale SVGs [HEAD=0 EXPECT==3]; 44 viewBox [HEAD=0 EXPECT==1]; 36 viewBox [HEAD=0 EXPECT==2]
    - fluted-dial.css link [HEAD=0 EXPECT==1]
    - --fd-rot write [HEAD=0 EXPECT==1 GUARD MUTATION: omit `position: relative` on `.knob-svg-container`, the bodies position against `.center-section` and the after-probe's centre assertion fails]
    - palette tokens [HEAD=0 EXPECT==2]
    - CMake path, getResource url [HEAD=0 EXPECT>=1]; `VERSION 1.10.2` [HEAD=0 EXPECT==1]; `[1.10.2]` heading [HEAD=0 EXPECT==1]
    - STATUS:
      - version [HEAD=0 EXPECT==1]
      - last_updated [HEAD=1 EXPECT==1 GUARD MUTATION: set last_updated to TODAY, its grep -qx fails; this pins an untouched field]
      - last STATUS commit subject [HEAD=c1808831 EXPECT==improve: O-Gain v1.10.2]
      - numstat [HEAD="1 0" EXPECT=="1 1" GUARD MUTATION: also bump last_updated, it reads "2 2"]
    - check-ui-labels PASS [HEAD=508 EXPECT==508 GUARD MUTATION: delete the /css/fluted-dial.css getResource branch, the 404 fails "every requested resource was served"]
    - check-i18n exit [HEAD=0 EXPECT==0 GUARD MUTATION: drop O-Gain's /js/i18n.js getResource branch, assertion 8 fails]
    - registry / module.yaml used_by [HEAD=0 EXPECT==1] each; PLUGINS.md version cell [HEAD=1.10.1 EXPECT==1.10.2]
    - after-probe pass [HEAD=absent EXPECT==true]; pair pass [HEAD=absent EXPECT==true]
    - auval -v [HEAD=SUCCEEDED EXPECT==SUCCEEDED]; `fd-cap-edge` in the AU and VST3 binaries [HEAD=0 EXPECT>=1]
    - release-variant backup dir [HEAD=absent EXPECT==present]
    - SAF gitlink [HEAD=b6fe1882 EXPECT==b6fe1882]
    - tags [HEAD=0 EXPECT==0 GUARD MUTATION: `git tag probe-tag HEAD` makes `git tag --points-at HEAD` print one line; delete the tag afterwards]

    Probe content as in Task 1, plus:
    - Gain at 44 / inset 2 and Trim / Target at 36 / inset 0, 7 circles each;
    - the gain-display clearance >= 1.0 in all 10 states;
    - double-click reset and wheel parity with 1.10.1;
    - angles equal to the old dot angles.
  </verify>
  <done>O-Gain 1.10.2 meets all of the following, or, if it could not be converted cleanly, it is byte-identical to HEAD and its evidence is ledgered for the SUMMARY:
- Its three dials are fluted dials in divs with unchanged boxes, at 44 / 36 px; no arc, arc dot or geometry helper remains.
- Every gate equals its baseline, and after-probe.json and pair.json pass.
- It is built, installed (auval -v succeeds) and committed in its own 9-file temp-index commit, with the release-branded 1.9.5 bundles preserved in backups/.</done>
</task>

<task type="auto">
  <name>Task 3: Run C(P) for O-Polystutter 1.19.2 (48 dials, two classes), batch checks, SUMMARY</name>
  <files>plugins/O-Polystutter/CMakeLists.txt, plugins/O-Polystutter/Source/PluginEditor.cpp, plugins/O-Polystutter/Source/ui/public/index.html, plugins/O-Polystutter/Source/ui/public/js/parameter-bindings.js, plugins/O-Polystutter/CHANGELOG.md, plugins/O-Polystutter/.planning/STATUS.md, PLUGINS.md, modules/registry.yaml, modules/ui/fluted-dial/module.yaml, .planning/quick/261211-coz-fluted-dial-rollout-d2-arc-knobs/261211-coz-SUMMARY.md</files>
  <precondition>Task 2 has finished: the ledger has an O-Gain line, and `git status --short --untracked-files=all -- plugins/O-Polystutter` prints nothing.</precondition>
  <action>
<!-- planner-discipline-allow: .knob::before -->
<!-- planner-discipline-allow: knobElement.style.transform -->
<!-- planner-discipline-allow: var(--knob-shade) -->
<!-- planner-discipline-allow: var(--knob-rim) -->
<!-- planner-discipline-allow: .knob:hover { -->
<!-- planner-discipline-allow: transform-origin: center center -->
This task implements D-01..D-06, D-10 and D-11 on the most complex page and closes the batch.

1. **C(O-Polystutter).** Expected: k42 40 dials 42 -> 32 (inset 5, r 19, 7 dots 1.6 / 1, H 22) and k32 8 minis 32 -> 26 (inset 3, r 15.5, 7 dots 1.4 / 0.9, H 18). No omits.
   - **Markup:** the 48 one-line knob divs per the objective's O-Polystutter sites. The converter asserts:
     - 48 anchors, of which 8 are mini ids inside `.mini-knob`;
     - each line stays one line;
     - no other line changes.
   - **CSS:**
     - `.knob` keeps width, height, border-radius 50%, position and cursor, and loses its gradient background, border, transform-origin and transition;
     - the three stem rules go (main, footer, mini);
     - the hover rule becomes `.knob:hover > .fluted-dial { filter: brightness(1.1); }` on one line;
     - the twins are `.knob > .fluted-dial { position: absolute; inset: 5px; }` after `.knob`, and `.mini-knob .knob > .fluted-dial { inset: 3px; }` after `.mini-knob .knob`;
     - the tokens `--fd-rim: var(--walnut); --fd-ink: var(--ink); --fd-turn: 0.05s; --fd-ease: ease;` go at the end of :root (line 76), with the decision 8 comment;
     - `--knob-shade` and `--knob-rim` declarations stay.
   - **JS:** parameter-bindings.js line 478 writes `--fd-rot` (planner decision 9's site). Nothing else in bindKnob or updateKnobUI changes. app.js and i18n.js are untouched: the tooltips resolve `closest('[data-tip]')` from the container, so hovering a dial child still finds the tip.
   - **Wiring:** braced getResource after 1139-1144 with `"text/css; charset=utf-8"`. The link is a new line after index.html 29, in its form. CMake comes after line 89; the version is `    VERSION 1.19.2`.
   - **Probe:**
     - hit rects in `whole` mode (planner decision 9);
     - the 3 i18n states plus lane 1 toggled, tape bypassed and entry open on lane2_decay;
     - interaction on lane1_repeats, lane2_pitch_rand_min and mix_wet (drag, host, entry, Alt-click; no wheel);
     - hover: the circles stay still and the body filter reads brightness(1.1);
     - the dimmed lane's captions and the combo box stay obstacles (planner decision 7);
     - the tightest pairs are the minis at 1.1 px and k42 at 2.4 px. Step-downs and the floor rule follow the objective list.
   - **Tests:** none to update; the DSP harnesses are untouched. C7 expects check-ui-labels 172.
   - **STATUS** changes only line 7, to `version: 1.19.2`. The `## Continuation Context` heading, `plugin: OuariconPolystutter`, `stage: complete`, `status: installed`, `last_updated: 2026-01-17` and `issue: none` stay.
   - **PLUGINS.md:** coz-shared.js changes the version and date cells of line 37 only. The Packaged cell (`… v1.12.4 — repackage pending)`) stays byte-identical, and the row keeps 8 `|`-split fields.
   - **CHANGELOG** ` - ` separator, inserted before line 5.
   - **Build:** coz-build.sh first copies `O-Polystutter.component` / `.vst3` (1.15.0) to `backups/O-Polystutter/installed-release-1.15.0/`, then the script sweeps them. auval -v aumf OuPs OuDv. The configure step re-copies the gitignored `Source/ui/public/modules/preset-manager.js`; it is never staged (the temp index adds OWN files only).
   - Commit subject clause: `turning walnut knobs replaced; drawn 32 / 26 px at the same centres inside unchanged 42 / 32 px click areas; hover brightens the body only`.

2. **Batch checks:**
   - `git log --oneline -12` shows the three D2 improve commits in plan order, possibly interleaved with sibling commits (fewer if a plugin was left untouched);
   - `git tag --points-at HEAD` is empty;
   - `git diff -- modules/registry.yaml` shows only foreign hunks;
   - module.yaml and the registry fluted-dial block list each converted plugin exactly once;
   - `grep "^| O-" PLUGINS.md | awk -F'|' '{print $2}' | sort | uniq -d` prints nothing;
   - no D2 commit touches a path under plugins/O-Orbit/libs/SAF.

3. **SUMMARY** at `.planning/quick/261211-coz-fluted-dial-rollout-d2-arc-knobs/261211-coz-SUMMARY.md`, written from the ledger. Do not commit it; the coordinator commits PLAN/SUMMARY/STATE. It covers:
   - a per-plugin table: version, classes, drawn / hit sizes, omits, min clearance + pair, pixel-pair worst, gate counts before / after, auval, and commit;
   - every open question with what was applied, and any deviation from the planning table, including any step-down or D-09 omit;
   - the module version used (no module change);
   - the registry header before / after;
   - the release-branded bundles swept and backed up;
   - the O-Texture ONNX checks;
   - the corrected planning probe (own-opacity watermark rule);
   - that no module-drawn dial existed on these pages;
   - DAW hands-on still pending.
  </action>
  <verify>
    <automated>P=O-Polystutter && U=plugins/$P/Source/ui/public && F=$U/index.html && J=$U/js/parameter-bindings.js && S=plugins/$P/.planning/STATUS.md && D=$PWD/plugins/$P/.planning/improvements/261210-fluted-dial && OLD='\.knob::before|knobElement\.style\.transform|var\(--knob-(shade|rim)\)|\.knob:hover *\{|transform-origin: center center' && test "$(cat $F $J | grep -oE "$OLD" | wc -l)" -eq 0 && test "$(grep -o 'class="fluted-dial"' $F | wc -l)" -eq 48 && test "$(grep -o 'class="fluted-dial-scale"' $F | wc -l)" -eq 48 && test "$(grep -o 'viewBox="-22 -22 44 44"' $F | wc -l)" -eq 40 && test "$(grep -o 'viewBox="-18 -18 36 36"' $F | wc -l)" -eq 8 && test "$(grep -oE '\.knob:hover > \.fluted-dial \{ filter: brightness\(1\.1\); \}' $F | wc -l)" -eq 1 && test "$(grep -o 'fluted-dial.css' $F | wc -l)" -eq 1 && test "$(grep -oE "setProperty\(['\"]--fd-rot" $J | wc -l)" -eq 1 && test "$(grep -oE -- '--fd-(rim|ink): var\(--(walnut|ink)\)' $F | wc -l)" -eq 2 && grep -q 'modules/ui/fluted-dial/css/fluted-dial.css' plugins/$P/CMakeLists.txt && grep -q '"/css/fluted-dial.css"' plugins/$P/Source/PluginEditor.cpp && grep -qE '^ +VERSION 1\.19\.2$' plugins/$P/CMakeLists.txt && test "$(grep -o '^## \[1.19.2\]' plugins/$P/CHANGELOG.md | wc -l)" -eq 1 && grep -qx 'version: 1.19.2' $S && grep -qx 'last_updated: 2026-01-17' $S && C="$(git log -1 --format=%H -- $S)" && SJ="$(git log -1 --format=%s "$C")" && printf '%s\n' "$SJ" | grep -q "^improve: $P v1.19.2 " && NS="$(git diff --numstat "$C~1" "$C" -- $S)" && test "$(printf '%s\n' "$NS" | awk '{print $1" "$2}')" = "1 1" && L="$(node scripts/check-ui-labels.js --plugin $P)" && test "$(printf '%s\n' "$L" | grep -o PASS | wc -l)" -eq 172 && node scripts/check-i18n.js --strict-v2 >/dev/null && git diff --quiet HEAD -- plugins/$P && PL="$(git show HEAD:PLUGINS.md)" && R="$(printf '%s\n' "$PL" | grep -E "^\| $P \|")" && test "$(printf '%s\n' "$R" | awk -F'|' '{print $4}' | tr -d ' ')" = 1.19.2 && test "$(printf '%s\n' "$R" | awk -F'|' '{print NF}')" -eq 8 && printf '%s\n' "$R" | grep -qF 'v1.12.4 — repackage pending) |' && REG="$(git show HEAD:modules/registry.yaml)" && MY="$(git show HEAD:modules/ui/fluted-dial/module.yaml)" && for Q in O-Texture O-Gain O-Polystutter; do test "$(printf '%s\n' "$REG" | awk '/^  - name: fluted-dial$/{f=1;next} /^  - name: /{f=0} f' | grep -o "plugin: $Q\$" | wc -l)" -eq 1 && test "$(printf '%s\n' "$MY" | grep -o "plugin: $Q\$" | wc -l)" -eq 1 && auval -a 2>/dev/null | grep -qF "$Q-dev" || exit 1; done && node -e 'process.exit(require(process.argv[1]).pass===true?0:1)' "$D/after-probe.json" && node -e 'process.exit(require(process.argv[1]).pass===true?0:1)' "$D/pair.json" && auval -v aumf OuPs OuDv 2>&1 | grep -qF 'AU VALIDATION SUCCEEDED' && grep -aqF 'fd-cap-edge' "$HOME/Library/Audio/Plug-Ins/Components/$P-dev.component/Contents/MacOS/$P-dev" && test -d backups/$P/installed-release-1.15.0 && test -z "$(grep '^| O-' PLUGINS.md | awk -F'|' '{print $2}' | sort | uniq -d)" && SAF="$(git ls-tree HEAD plugins/O-Orbit/libs/SAF)" && test "$(printf '%s\n' "$SAF" | awk '{print $3}')" = b6fe188288ecd59fef9e46bf6bfe3ed57f0ee9af && TG="$(git tag --points-at HEAD)" && test -z "$TG" && test -f .planning/quick/261211-coz-fluted-dial-rollout-d2-arc-knobs/261211-coz-SUMMARY.md</automated>
    Gate baselines (O-Polystutter; measured at a4f52247; run in the background):
    - old-token count over index.html + parameter-bindings.js [HEAD=8 EXPECT==0 GUARD MUTATION: keep the mini stem rule, the count reads 1]
    - `class="fluted-dial"` [HEAD=0 EXPECT==48]; scale SVGs [HEAD=0 EXPECT==48]; 32 viewBox [HEAD=0 EXPECT==40]; 26 viewBox [HEAD=0 EXPECT==8 GUARD MUTATION: give the minis the k42 scale, this reads 0 and the 32 viewBox count reads 48]
    - body hover rule [HEAD=0 EXPECT==1 GUARD MUTATION: keep the hover filter on `.knob`, the old-token count reads 1 and the probe sees the dot fill brightened under hover]
    - fluted-dial.css link [HEAD=0 EXPECT==1]
    - --fd-rot write [HEAD=0 EXPECT==1 GUARD MUTATION: keep the whole-knob rotate write, the old-token count reads 1 and the after-probe sees the scale circles rotate with the value]
    - palette tokens [HEAD=0 EXPECT==2]
    - CMake path, getResource url [HEAD=0 EXPECT>=1]; `VERSION 1.19.2` [HEAD=0 EXPECT==1]; `[1.19.2]` heading [HEAD=0 EXPECT==1]
    - STATUS:
      - version [HEAD=0 EXPECT==1]
      - last_updated [HEAD=1 EXPECT==1 GUARD MUTATION: set last_updated to TODAY, its grep -qx fails; this pins an untouched field]
      - last STATUS commit subject [HEAD=5d5d8cac improve 1.19.1 EXPECT==improve: O-Polystutter v1.19.2]
      - numstat [HEAD="1 1" EXPECT=="1 1"; the subject check above makes this gate non-vacuous. GUARD MUTATION: also bump last_updated, it reads "2 2"]
    - check-ui-labels PASS [HEAD=172 EXPECT==172 GUARD MUTATION: delete the /css/fluted-dial.css getResource branch, the 404 fails "every requested resource was served"]
    - check-i18n exit [HEAD=0 EXPECT==0 GUARD MUTATION: drop O-Polystutter's /js/i18n.js getResource branch, assertion 8 fails]
    - PLUGINS.md row:
      - version cell [HEAD=1.19.1 EXPECT==1.19.2]
      - field count [HEAD=8 EXPECT==8 GUARD MUTATION: a writer that rebuilds the row from the 5 header columns drops the Packaged cell, NF reads 7]
      - Packaged cell intact [HEAD=1 EXPECT==1 GUARD MUTATION: run the A4 writer (`cells[length-2]`), the date lands in the Packaged cell and the grep fails]
    - registry / module.yaml used_by for all three [HEAD=0 EXPECT==1] each
    - auval lists all three -dev [HEAD=3 EXPECT==3 GUARD MUTATION: a build that fails after Phase 4 leaves that plugin's -dev bundle swept and not reinstalled, auval -a lists 2]
    - after-probe pass [HEAD=absent EXPECT==true]; pair pass [HEAD=absent EXPECT==true]
    - auval -v [HEAD=SUCCEEDED EXPECT==SUCCEEDED]; `fd-cap-edge` in the AU binary [HEAD=0 EXPECT>=1]
    - release-variant backup dir [HEAD=absent EXPECT==present]
    - duplicate PLUGINS.md rows [HEAD=0 EXPECT==0 GUARD MUTATION: duplicate the O-Gain row in a scratch copy, uniq -d prints O-Gain]
    - SAF gitlink [HEAD=b6fe1882 EXPECT==b6fe1882]
    - tags [HEAD=0 EXPECT==0 GUARD MUTATION: `git tag probe-tag HEAD` makes `git tag --points-at HEAD` print one line; delete the tag afterwards]
    - SUMMARY [HEAD=absent EXPECT==present]

    Probe content as in Task 1, plus:
    - 40 dials at 32 / inset 5 and 8 at 26 / inset 3;
    - hit rects measured in whole mode, delta <= 0.01 px;
    - lane-toggle, tape-bypass and entry states measured, with opacity parity;
    - entry and Alt-click parity with 1.19.1;
    - hover circles still and body filter brightness(1.1).
  </verify>
  <done>O-Polystutter 1.19.2 meets all of the following, or, if it could not be converted cleanly, it is byte-identical to HEAD and reported:
- Its 48 knobs are fluted dials at 32 / 26 px inside unchanged 42 / 32 px hit circles; no stem, walnut body or whole-knob rotation remains.
- Every gate equals its baseline, and after-probe.json and pair.json pass.
- It is built, installed (auval -v succeeds) and committed in its own 9-file temp-index commit, with the PLUGINS.md Packaged cell intact.
- The batch checks pass, and the SUMMARY exists, uncommitted, with every open question.</done>
</task>

</tasks>

<threat_model>
## Trust Boundaries

| Boundary | Description |
|----------|-------------|
| shared checkout -> commit history | The sibling executors of batch 261211-cox (coy C2, cp0 M, cp1 A-arc) and other sessions (O-AmbiComp) stage, edit and commit in the same index and HEAD. The registry, module.yaml and PLUGINS.md carry foreign uncommitted rows |
| repo module stylesheet -> plugin binary | modules/ui/fluted-dial/css/fluted-dial.css is embedded in three shipping bundles; sibling M may change the module mid-run |
| page JS -> host parameters | the rotation write sits beside the parameter binding, value entry, Alt-click, wheel and double-click handlers |
| installed plugin set | build-and-install.sh deletes release-branded bundles of O-Gain and O-Polystutter; O-Texture's bundle must keep its ONNX runtime |

## STRIDE Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation Plan |
|-----------|----------|-----------|----------|-------------|-----------------|
| T-261211-coz-01 | Tampering | coz-commit.sh (the shared index and HEAD) | high | mitigate | Build a temp index from OLD. Rebuild the shared blobs from OLD plus only this plugin's lines. Assert the exact per-plugin file list (11 / 9 / 9) and guard `update-ref` on OLD. Print the branch and status immediately before the commit. Never reset or commit foreign-staged paths. Abort on any path under plugins/O-Orbit/libs/SAF or a moved SAF gitlink |
| T-261211-coz-02 | Tampering | PLUGINS.md O-Polystutter row; the three STATUS.md files | medium | mitigate | coz-shared.js writes cells[3] and cells[5] only and asserts the other cells, including Packaged, are byte-identical (the A4 writer's length-2 index is the bug avoided). STATUS gets its version line only: convert diffs it against HEAD, and each verify checks the commit numstat `1 1` plus the last_updated line |
| T-261211-coz-03 | Tampering | modules/registry.yaml used_by | medium | mitigate | coz-shared.js touches only the fluted-dial block and the header. Foreign hunks are re-checked after every commit. scripts/regen-registry-used-by.sh is never run |
| T-261211-coz-04 | Denial of service | page JS and dial markup (a broken binding, a mis-sized or unanchored dial, a dead module) | high | mitigate | The convert is all-or-nothing and anchored, with exact counts. The after-probe checks interaction parity, host angles, centring and clearance. The O-Texture tip-check witness and its negative control catch a dead module. Every gate must equal its baseline. A plugin that cannot be converted cleanly is restored and reported |
| T-261211-coz-05 | Denial of service | O-Texture bundle (ONNX runtime) | high | mitigate | The CMake edit adds one UIResources SOURCES line only; ModelData, the anira fetch and the Frameworks copy step are untouched. After install, the verify checks for both bundles: the Frameworks dylib, the symlink, the `@rpath` load command and `auval -v aumu OuTx OuDv` |
| T-261211-coz-06 | Repudiation | release tags; user's release-branded installs | low | mitigate | No tag: `git tag --points-at HEAD` is empty in every verify, and tags come only via /publish. The swept O-Gain 1.9.5 / O-Polystutter 1.15.0 bundles are copied to backups/ before the build and reported |
| T-261211-coz-SC | Tampering | npm/pip/cargo installs | low | accept | No package is installed. Playwright is resolved through scripts/serve-ui.js resolvePlaywright, as every earlier rollout batch did. No install task exists |
</threat_model>

<verification>
- Three improve commits in plan order: O-Texture, O-Gain, O-Polystutter.
  - Each touches exactly its OWN paths plus PLUGINS.md, modules/registry.yaml and modules/ui/fluted-dial/module.yaml (11 / 9 / 9 files).
  - None touches plugins/O-Orbit/libs/SAF.
  - No module commit; no tag; no push.
- Per plugin:
  - the old-token count is 0, and the dial, scale and viewBox counts match the class table;
  - the stylesheet is linked once and served (check-ui-labels PASS equals its baseline; negative control on O-Texture);
  - every ui_* gate equals its baseline (no pre-existing failures exist);
  - check-i18n --strict-v2 passes;
  - after-probe.json and pair.json pass;
  - auval -v succeeds, and the installed binaries contain the module stylesheet marker.
- O-Texture's AU and VST3 still carry libonnxruntime 1.19.2 in Contents/Frameworks, with the `@rpath` load command.
- STATUS commits change only the version line (numstat 1 1).
- `git diff -- modules/registry.yaml` shows only foreign hunks, PLUGINS.md has no duplicate rows, and O-Polystutter's Packaged cell is intact.
</verification>

<success_criteria>
For every converted plugin:
- After-probe pass:
  - rect and scroll delta <= 0.01 px;
  - class sizes as measured (Texture 64; Gain 44 / 36; Polystutter 32 / 26);
  - minimum dot clearance >= 1.0 px in en/fr/zh-Hans across rest, every i18n state and the extra states, counting neighbouring dials' bodies and dots, with facing dots >= 3 px apart;
  - no omitted dots;
  - scale circles still on hover, with no lift anywhere and only O-Polystutter's body brightening;
  - index and scale in #3C2F2F;
  - interaction equal to the previous version;
  - angles equal to the previous angles on the -135 + 270 x n law.
- Pixel pair: 0 changed pixels outside the dial masks, with the `--same` control at 0.
- Gates equal to the unmodified-tree baselines: labels Texture 88 / Gain 508 / Polystutter 172, Texture tip 335, check-i18n pass, selftest pass, auval -v SUCCEEDED.
- Installed and listed by auval.
- One temp-index commit each.

The SUMMARY lists each plugin's outcome, every deviation from the planning table and the fifteen open questions with the option applied.
</success_criteria>

<output>
Create `.planning/quick/261211-coz-fluted-dial-rollout-d2-arc-knobs/261211-coz-SUMMARY.md` when done (do not commit it; the coordinator commits PLAN/SUMMARY/STATE).
</output>
