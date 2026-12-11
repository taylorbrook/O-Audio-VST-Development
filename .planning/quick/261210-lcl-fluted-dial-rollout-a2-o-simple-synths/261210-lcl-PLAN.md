---
phase: quick-261210-lcl
plan: 01
type: execute
wave: 3
depends_on: ["261210-lci", "261210-lcj", "261210-lck"]
files_modified:
  - PLUGINS.md
  - modules/registry.yaml
  - modules/ui/fluted-dial/module.yaml
  - modules/ui/fluted-dial/README.md
  - modules/ui/fluted-dial/tools/dial-scale.js
  - plugins/O-simpleWavetable/CMakeLists.txt
  - plugins/O-simpleWavetable/Source/PluginEditor.cpp
  - plugins/O-simpleWavetable/Source/ui/public/index.html
  - plugins/O-simpleWavetable/tests/ui-probes/wheel-gesture-probe.mjs
  - plugins/O-simpleWavetable/CHANGELOG.md
  - plugins/O-simpleWavetable/.planning/STATUS.md
  - plugins/O-simpleAmbisonics/CMakeLists.txt
  - plugins/O-simpleAmbisonics/Source/PluginEditor.cpp
  - plugins/O-simpleAmbisonics/Source/ui/public/index.html
  - plugins/O-simpleAmbisonics/CHANGELOG.md
  - plugins/O-simpleAmbisonics/.planning/STATUS.md
  - plugins/O-simpleReverb/CMakeLists.txt
  - plugins/O-simpleReverb/Source/PluginEditor.cpp
  - plugins/O-simpleReverb/Source/ui/public/index.html
  - plugins/O-simpleReverb/CHANGELOG.md
  - plugins/O-simpleReverb/.planning/STATUS.md
  - plugins/O-simpleDrumMachine/CMakeLists.txt
  - plugins/O-simpleDrumMachine/Source/PluginEditor.cpp
  - plugins/O-simpleDrumMachine/Source/ui/public/index.html
  - plugins/O-simpleDrumMachine/tests/ui-probes/binding-probe.mjs
  - plugins/O-simpleDrumMachine/CHANGELOG.md
  - plugins/O-simpleDrumMachine/.planning/STATUS.md
  - plugins/O-simpleBeatmaker/CMakeLists.txt
  - plugins/O-simpleBeatmaker/Source/PluginEditor.cpp
  - plugins/O-simpleBeatmaker/Source/ui/public/index.html
  - plugins/O-simpleBeatmaker/Source/ui/public/css/styles.css
  - plugins/O-simpleBeatmaker/Source/ui/public/js/app.js
  - plugins/O-simpleBeatmaker/CHANGELOG.md
  - plugins/O-simpleBeatmaker/.planning/STATUS.md
autonomous: false
requirements: [QUICK-261210-lcl]

must_haves:
  truths:
    - "D-01/D-02: every rotary dial of O-simpleWavetable (15), O-simpleAmbisonics (8), O-simpleReverb (6), O-simpleDrumMachine (10) and O-simpleBeatmaker (4 static + 24 JS-built) is the fluted dial from modules/ui/fluted-dial: .knob stays the hit element with its id, data-param, handlers and the --fd-rot write; its children are a .fluted-dial body (cap + pointer/index) and, as the LAST child, the generated dot-scale SVG (A-lift, 261210-lci); only .fluted-dial-pointer turns"
    - "D-03: every visible element outside the dial subtrees, and every .knob hit box, has 0 px rect delta (<= 0.01) against the before snapshot in en, fr and zh-Hans in the default state and every replayed state; drawn dials are centred on their .knob within 0.01 px"
    - "D-03: no printed dot comes within 1.0 px of any other painted box (text glyph boxes, bordered / filled / replaced elements, other dials and their dots, detent pips, the bipolar detent mark if kept, enclosing panel border bands) in en, fr and zh-Hans in the default state, every state of the plugin's tests/i18n-states.json and the plugin's extra states; the 14 %-opacity botanical watermark counts as ground"
    - "The two 92 px hero dials (Wavetable position, Ambisonics yaw) carry the 11-dot scale (--size 92 --r 55) and the module README's 90 px reference overrides; the bipolar dials and the two stepped dials follow the Task 1 answer and planner decision P3"
    - "D-04: hovering or pressing any dial moves every scale circle by <= 0.01 px; the body (rim, cap, index) still lifts by the plugin's own factor (1.05 hover, 1.03 hero hover, 0.98 press; none on Beatmaker, which had no lift); the prefers-reduced-motion block still cancels the lift"
    - "D-02: drag turns only the index (body and cap computed transform none once the mouse is parked); host-side setNormalisedValue(0.25) puts the index at -67.5 +/- 0.5 deg; double-click entry, Alt-click reset, wheel behave as before; Wavetable stepped dials snap to detents and keep their highlighted pip; Beatmaker's host tempo still turns the Tempo index and dashes its rim"
    - "Gates equal the HEAD baseline: check-ui-labels PASS lines 675 / 1263 / 1641 / 213 / 297 (Wavetable / Ambisonics / Reverb / DrumMachine / Beatmaker), check-i18n --strict-v2 exit 0, dial-scale --selftest exit 0, every plugin-local ui-probe exits 0 with its HEAD tally"
    - "D-06: per plugin a patch bump, a CHANGELOG entry in ## [X.Y.Z] form, STATUS frontmatter, its PLUGINS.md row, its used_by row in module.yaml and the registry; built and installed with build-and-install.sh, listed by auval, the installed AU binary carries the module CSS; one temp-index commit per plugin (plus one module commit if Task 1 answers keep-marks); no tag, no push"
  artifacts:
    - path: plugins/O-simpleWavetable/Source/ui/public/index.html
      provides: "15 A-lift dials: hero 92/55/11 with the 90 px overrides, 54 px class, small class drawn 42 px inside the 44 px hit box, two stepped dials whose pips are the scale"
    - path: plugins/O-simpleAmbisonics/Source/ui/public/index.html
      provides: "8 A-lift dials: hero yaw 92/55/11, six 54 px, one 44 px; bipolar handling per Task 1"
    - path: plugins/O-simpleReverb/Source/ui/public/index.html
      provides: "6 A-lift dials in the 54 px hit boxes at the measured drawn size (expected 46 px)"
    - path: plugins/O-simpleDrumMachine/Source/ui/public/index.html
      provides: "10 A-lift dials: nine 48 px pad-editor dials, one 40 px master"
    - path: plugins/O-simpleBeatmaker/Source/ui/public/js/app.js
      provides: "voice-strip builder appends the body and clones the scale template; updateKnobVisual and applyHostTempo write --fd-rot"
    - path: plugins/O-simpleBeatmaker/Source/ui/public/index.html
      provides: "4 static 50 px A-lift dials and a <template> holding the generated voice-strip scale"
  key_links:
    - from: plugins/O-simpleWavetable/CMakeLists.txt
      to: modules/ui/fluted-dial/css/fluted-dial.css
      via: "O-simpleWavetable_UIResources SOURCES ${CMAKE_SOURCE_DIR}/modules/ui/fluted-dial/css/fluted-dial.css -> BinaryData::fluteddial_css (UIBinaryData:: for O-simpleDrumMachine)"
    - from: plugins/O-simpleWavetable/Source/PluginEditor.cpp
      to: plugins/O-simpleWavetable/Source/ui/public/index.html
      via: "getResource url /css/fluted-dial.css <-> <link rel=stylesheet href=css/fluted-dial.css> placed before the page's own style block"
    - from: plugins/O-simpleWavetable/Source/ui/public/index.html
      to: plugins/O-simpleWavetable/Source/ui/public/index.html
      via: "paintKnob() sets --fd-rot on #knob-<id>; inherited by .fluted-dial-pointer inside the .fluted-dial body"
    - from: plugins/O-simpleWavetable/tests/ui-probes/wheel-gesture-probe.mjs
      to: modules/ui/fluted-dial/css/fluted-dial.css
      via: "buildTree() copies the module stylesheet into <tree>/css/fluted-dial.css (hand-built gate trees 404 module assets otherwise)"
    - from: plugins/O-simpleDrumMachine/tests/ui-probes/binding-probe.mjs
      to: plugins/O-simpleDrumMachine/Source/ui/public/index.html
      via: "arm (c) reads the index angle from the knob's --fd-rot instead of the removed stem's inline transform"
    - from: plugins/O-simpleBeatmaker/Source/ui/public/js/app.js
      to: plugins/O-simpleBeatmaker/Source/ui/public/index.html
      via: "the voice-strip builder clones <template id=fd-scale-voice> as each JS-built knob's last child"
---

<objective>
Fluted-dial rollout A2: convert the seed knobs of O-simpleWavetable, O-simpleAmbisonics, O-simpleReverb, O-simpleDrumMachine and O-simpleBeatmaker to modules/ui/fluted-dial with the A-lift placement, one plugin at a time, each built, installed and committed before the next begins.

Locked user decisions (.planning/quick-batches/261210-lch/ROLLOUT-CONTEXT.md, numbered here D-01..D-06 in its order):
- D-01 every rotary knob becomes the fluted dial; D-02 the module delivers the look, per-plugin drag / entry / readouts / ARIA / binding stay, only the rotation write moves to --fd-rot;
- D-03 when the scale does not fit, draw a SMALLER dial at the SAME centre inside the UNCHANGED click area; no dot within 1.0 px of any other painted box in en / fr / zh-Hans in every pane / tab / state that shows a dial; centres, captions, readouts, hit boxes 0 px delta;
- D-04 a hover lift scales the body and cap only, never the dot scale; D-05 map --fd-* to the plugin's palette tokens; D-06 patch bump, CHANGELOG `## [X.Y.Z]`, STATUS, PLUGINS.md row, registry used_by; no tags, no push.
- Process rules in ROLLOUT-CONTEXT.md bind every step (baselines first, never weaken a gate, temp-index commits, submodule guard, background long commands, leave a plugin untouched rather than ship a degraded conversion).

Coordinator / sibling inputs:
- Hover = sibling 261210-lci's "A-lift" placement: `.knob` stays the hit element and loses any module class; children are `<div class="fluted-dial">` (body, `position:absolute; inset:0`, holding the cap and the pointer/index) followed by the scale SVG as the LAST child (so dots paint over the body shadow); hover / press transforms and the 0.1 s transition move from `.knob` to `.knob > .fluted-dial`; the body stays hit-testable (no pointer-events override); no module CSS change. For placement B the body's inset becomes N = (hit - drawn) / 2 and the scale is generated for the drawn size.
- Module version and README come from 261210-lcj (module 1.1.0 expected); the O-simple* house recipe and any reusable scratch scripts come from 261210-lck. Read both SUMMARYs at execution start and write against the module as it stands then.

Planner decisions (live observation, HEAD f5f897e2 / 7f166c59, all five plugin paths clean):
- P1 Lead plugin = O-simpleWavetable: it alone carries every A2 variant (92 px hero, a bipolar dial, two stepped dials with JS pips, eight knobs without a `.knob-wrap`, a placement-B small class, a hand-built probe tree). The recipe proven there is applied to the other four.
- P2 One drawn size per size class per plugin (O-Comp precedent); step down 2 px at a time with r = 1.2 x D/2 rounded to 0.5 (README house values where listed: 48/29.5, 46/27.5); never below 26 px.
- P3 Stepped dials (Wavetable bit_depth, lfo_div) print NO module dot scale: their JS-built pips (one per live choice, bit_depth has 14+, the current one highlighted) are their scale and a readout D-02 keeps. A printed 7-dot scale would misstate the detents and sit 2 px from the pips. They get body, cap and index; the pips stay byte-for-byte.
- P4 The decorative `img.botanical-overlay` (14 % opacity watermark, z-index 0) is ground, like paper texture, not an obstacle. A dial's own focus-visible outline and its own hovered body belong to the dial (O-Tapestop 1.7.4 precedent).
- P5 All five before-probes and all gate baselines run once at the start, while all five trees are unmodified.
- P6 The bipolar detent mark collides with every bipolar dial's top dot (measured below); that is a design call for the user, Task 1.

Per-plugin table (planning-time measurement, keep-marks answer; scratch probe at the shipping frame, en / fr / zh-Hans, default state; "min" = worst dot clearance over the class):

| Plugin (order) | Version | Frame | Dial classes (hit px, count) | Expected drawn / scale / dots | Binding constraint at full size | Special cases | States the probe opens | Plugin-local tests (HEAD) | Host / drag dial |
|---|---|---|---|---|---|---|---|---|---|
| O-simpleWavetable (lead) | 1.0.4 -> 1.0.5 | 1120x780, inline page | hero 92 x1 (position); 54 x4 printed (lfo_rate, lfo_depth, env_amount bipolar, output_level) + lfo_div stepped; sm 44 x8 printed (menv_*, amp_*, no .knob-wrap) + bit_depth stepped | 92 / 55 / 11 (2.75 / 1.5) + 90 px overrides, min 8.2; 54 / 32.5 / 7, min 2.3 (LFO shape segments); sm drawn 42 inset 1 / 25 / 7 (2 / 1.2) | sm at 44: -0.5 px to the amp ADSR plot (#ampWrap), 0.5 px to the env_amount readout; fits at 42 in all 3 languages | bipolar triangle on env_amount; pips on bit_depth / lfo_div (P3); stepped and continuous share paintKnob() | default + 15 i18n states (state 3 shows lfo_div) | check-ui-labels 675; wheel-gesture-probe 6/6 arms (hand-built tree, cpSync) | lfo_depth; stepped bit_depth |
| O-simpleAmbisonics | 1.0.2 -> 1.0.3 | 1180x780, inline | hero 92 x1 (yaw, bipolar); 54 x6 (azimuth, elevation, pitch, roll bipolar; distance, outputLevel); sm 44 x1 (orbitRate) | 92 / 55 / 11 + overrides, min 8.2; 54 / 32.5 / 7, min 5.2; 44 / 26.5 / 7, min 3.5 (orbit segment) | none apart from the bipolar marks | 5 bipolar dials incl. the hero; .knob-sub lines under dials | default + 29 i18n states | check-ui-labels 1263; frame-probe 14/14, header-fit ALL PASS, lesson-row-budget ALL PASS, tooltip-clamp ALL PASS | distance |
| O-simpleReverb | 3.0.1 -> 3.0.2 | 1180x780, inline | 54 x6 (SIZE, DECAY, CHARACTER bipolar, LPFREQ, WET, DRY) | drawn 46 inset 4 / 27.5 / 7 (2 / 1.2) | LPFREQ top dot -2.2 px into the Low Cut IN/OUT pill directly above it (fits at 46); SIZE -0.7 px to the engine tag text (fits at 50) | JS --baseline-drop reads .knob rects (unchanged); .knob-cell.off dims | default + 38 i18n states (Low Cut in/out, every TYPE) | check-ui-labels 1641; frame-probe 36/36, header-fit, lesson-row-budget, tooltip-clamp ALL PASS | DECAY |
| O-simpleDrumMachine | 1.0.0 -> 1.0.1 | 1060x640, inline | 48 x9 (pad editor); master 40 x1 (.knob-master) | 48 / 29.5 / 7 (2 / 1.2), min ~4.3; 40 / 24 / 7, min 4.8 | none | UIBinaryData namespace; no .knob-wrap; binding-probe reads the old stem | default + 4 i18n states + extra: click #pad-5 | check-ui-labels 213; binding / live / tooltip probes TALLY PASS 0 failures; native-name-diff.sh PASS; uitick-key-diff.sh PASS | pad1_tune |
| O-simpleBeatmaker | 1.6.0 -> 1.6.1 | 1060x900; .frame scrolls (scrollHeight 1101) | 50 x4 static (humanize, quantizeStrength, tempo, outputLevel); knob-sm 38 x24 JS-built (6 voices x Tune / Decay / Tone / Level) | 50 / 30 / 7 (2.2 / 1.3), min 4.6; voice drawn 34 inset 2 / 20.5 / 7 (1.6 / 1) | Tune column top dot -0.6 px to the .vs-name voice titles (fits at 34) | css/styles.css + js/app.js files; no hover lift today; host-tempo dashed rim + second rotation write (applyHostTempo) | default + 6 i18n states + extras: .frame scrolled to bottom; host tempo on | check-ui-labels 297; no plugin-local ui tests | humanize; JS-built kickDecay |

Measured bipolar conflict (the reason for Task 1): the bipolar detent mark is `.bipolar .knob-wrap::before`, an 8 x 5 px triangle 1-6 px above the hit box. With the full scale the centre dot overlaps it by 2.2 px on every 54 px bipolar dial and clears it by only 0.25 px on the 92 px yaw hero. Without the centre dot every bipolar dial clears at full size (Ambisonics min 5.2 px, Wavetable env_amount 3.2 px, Reverb CHARACTER 6.8 px). With D-03's shrink the bipolar classes fall to 42 px (54 hit) and 72 px (yaw, 92 hit), and because sizing is per class, Ambisonics' and Wavetable's whole 54 px classes and Reverb's dials go to 42 px.

Gate baselines at HEAD, all exit 0 (planning run 2026-12-10): check-ui-labels PASS lines (`grep -oE '^ *PASS' | wc -l`) Wavetable 675, Ambisonics 1263, Reverb 1641, DrumMachine 213, Beatmaker 297; check-i18n --strict-v2 ALL PASS (50 plugins); every plugin-local probe above passes. Old stem class occurrences (page + css + js): Wavetable 19, Ambisonics 13, Reverb 9, DrumMachine 13, Beatmaker 8; binding-probe 1.

Purpose: one dial for the suite, delivered by the module, with these five pedagogical plugins converted without moving a caption or changing an interaction.
Output: five patch releases (built, installed, committed), before/after probes and screenshots per plugin, and (if keep-marks) a dial-scale --no-centre module minor release.
</objective>

<execution_context>
@~/.claude/gsd-core/workflows/execute-plan.md
@~/.claude/gsd-core/templates/summary.md
</execution_context>

<context>
@CLAUDE.md
@.planning/quick-batches/261210-lch/ROLLOUT-CONTEXT.md
@.planning/quick/261210-h2m-recently-we-revised-the-look-of-the-dial/261210-h2m-SUMMARY.md
@.planning/quick/261210-lci-fluted-dial-rollout-t-o-tapestop-hover-fix/261210-lci-PLAN.md
@modules/ui/fluted-dial/README.md
@modules/ui/fluted-dial/snippets/dial.html
@modules/ui/fluted-dial/css/fluted-dial.css

Read at execution start (they do not exist at planning time): the 261210-lci, 261210-lcj and 261210-lck SUMMARYs. From lci take the shipped A-lift markup and CSS (its O-Tapestop styles.css knob block); from lcj the module version, README and any hover hook; from lck the O-simple* house recipe (palette mapping, comment wording, size rules), the scratch probe / commit scripts and their paths. Where lck's house recipe and this plan differ on a point this plan does not lock, follow lck so the O-simple* family stays one recipe.

Read only these regions of the 261210-h2m PLAN: Task 1 step 15 (temp-index commit recipe) and step 14 (build waiter). Large pages: read the knob CSS block, the knob markup and the named JS functions by line range (grep first), never a whole 2600-3600-line index.html. Useful anchors at HEAD: Wavetable knob CSS 478-537, markup 972-1120, paintKnob ~1388, buildPips ~1820, reduced motion ~849; Ambisonics knob CSS 578-644, markup 1006-1128, updateKnobVisual ~1490, reduced motion ~841; Reverb knob CSS 384-433, markup 745-812, updateKnob ~1208, reduced motion ~571; DrumMachine knob CSS 531-592, markup 752 and 1001-1068, updateKnobVisual ~1338, reduced motion ~714; Beatmaker styles.css 579-631 and 402, app.js updateKnobVisual ~436, applyHostTempo ~944, voice builder ~1282-1317. scripts/serve-ui.js exports buildRoot, serve, readEditorSize, resolvePlaywright (use `.chromium`, `viewport` never `viewportSize`). scripts/check-ui-labels.js ~595-640 shows how an i18n state is applied (click / dblclick selector, or eval). The generic stub exposes `window.__stubStates.sliders` / `.combos` as Maps (`.get(id)`) and `window.__stubEmit(name, payload)`.
</context>

<tasks>

<task type="checkpoint:decision" gate="blocking-human">
  <name>Task 1: Bipolar detent mark vs the dot scale's centre dot (decide before any edit)</name>
  <decision>How do the bipolar dials (Ambisonics azimuth, elevation, yaw, pitch, roll; Wavetable env_amount; Reverb CHARACTER) carry the fluted dial's dot scale, given each already has a brown centre-detent triangle 1-6 px above the dial where the scale's big centre dot lands?</decision>
  <context>
D-03 forbids a dot within 1.0 px of any painted box and names shrinking as the default fix. Measured: the centre dot overlaps the triangle by 2.2 px on every 54 px bipolar dial and clears it by 0.25 px on the 92 px yaw hero. Shrinking to clear it gives 42 px dials in 54 px click areas and a 72 px yaw hero in its 92 px area, and since sizing is per class, every 54 px dial of Ambisonics, Wavetable and Reverb follows. That contradicts the item's "92 px hero dials take the 11-dot scale". The triangle and the centre dot say the same thing (the centre), but only the triangle tells a bipolar dial from a unipolar one. If this was already answered (batch review, coordinator prompt, or a sibling SUMMARY), apply that answer and continue without stopping. Stepped dials are not part of this question (planner decision P3: their pips are the scale).
  </context>
  <options>
    <option id="keep-marks">
      <name>Keep the triangle; bipolar dials print the scale without its centre dot (recommended)</name>
      <pros>Every dial keeps its size (heroes 92 px with 11 dots, Ambisonics and Wavetable 54 px unchanged; Reverb only shrinks for its Low Cut pill); bipolar dials stay distinguishable; clearance >= 3.2 px measured. Adds a --no-centre flag to the module's dial-scale generator (one module minor release, selftest-guarded), so the line stays generated, not hand-edited.</pros>
      <cons>Bipolar scales have 6 / 10 dots with the triangle standing in for the centre dot; one extra module commit.</cons>
    </option>
    <option id="shrink">
      <name>Literal D-03: full scale everywhere, shrink until clear</name>
      <pros>No new module flag; every dial prints the identical scale.</pros>
      <cons>Ambisonics 54 px class and Wavetable 54 px class drawn at 42 px, yaw hero 72 px in a 92 px area, Reverb 42 px; the triangle then sits in a visible gap above a much smaller dial.</cons>
    </option>
    <option id="retire-triangle">
      <name>Remove the triangle; the scale's big centre dot marks the detent</name>
      <pros>Full sizes, one identical scale everywhere, no module change.</pros>
      <cons>Bipolar dials look like unipolar ones; removes a cue the pedagogical pages use (one CSS rule deleted in three plugins).</cons>
    </option>
  </options>
  <resume-signal>Reply keep-marks, shrink or retire-triangle (or another instruction).</resume-signal>
</task>

<task type="tracer">
  <name>Task 2: Lead plugin O-simpleWavetable 1.0.5 end to end (shared scratch scripts, all five baselines and before-probes, optional module --no-centre, A-lift conversion, probes, gates, build, install, commit)</name>
  <files>modules/ui/fluted-dial/tools/dial-scale.js, modules/ui/fluted-dial/README.md, modules/ui/fluted-dial/module.yaml, modules/registry.yaml, PLUGINS.md, plugins/O-simpleWavetable/CMakeLists.txt, plugins/O-simpleWavetable/Source/PluginEditor.cpp, plugins/O-simpleWavetable/Source/ui/public/index.html, plugins/O-simpleWavetable/tests/ui-probes/wheel-gesture-probe.mjs, plugins/O-simpleWavetable/CHANGELOG.md, plugins/O-simpleWavetable/.planning/STATUS.md</files>
  <precondition>Task 1 answered; the 261210-lci, 261210-lcj and 261210-lck commits are on main (their SUMMARYs exist); `git branch --show-current` prints main; `git status --short -- plugins/O-simpleWavetable plugins/O-simpleAmbisonics plugins/O-simpleReverb plugins/O-simpleDrumMachine plugins/O-simpleBeatmaker modules/ui PLUGINS.md` prints nothing (verified empty at planning time). Otherwise halt: a sibling or another session holds these paths.</precondition>
  <action>
Implements D-01..D-06 on the lead plugin and proves the A2 recipe (P1) before Task 3 repeats it.

0. Baselines and before-probes for ALL FIVE plugins (P5), before any edit, as ONE background command (600 s watchdog).
   a. Gates: for each plugin `node scripts/check-ui-labels.js --plugin <P>` (record exit and `grep -oE '^ *PASS' | wc -l`), every plugin-local probe in the table (exit + final tally line), and `node scripts/check-i18n.js --strict-v2`. Compare with the objective's planning values; if any differs (a sibling changed a shared script), use the new value as the baseline and say why in the SUMMARY.
   b. Backups: `bash .claude/skills/plugin-improve/assets/backup-template.sh <P> <oldver>` then `scripts/verify-backup.sh <P> <oldver>` for all five (backups/ is gitignored).
   c. Scratch scripts, written ONCE in this session's scratchpad, parameterised by plugin (reuse lck's if its SUMMARY names surviving files; otherwise write them):
      - `fd-probe.js <Plugin> <before|after> <outDir>` plus a per-plugin JSON config `fd-<Plugin>.json` (extraStates as {name, click|eval}, hostParam, dragDial, steppedDial, scrollSelector). It requires scripts/serve-ui.js; buildRoot(Plugin), readEditorSize, serve, resolvePlaywright().chromium; `viewport` = shipping frame; goto, networkidle, `document.fonts.ready`, 500 ms settle; mouse parked at (5,5) before every capture. For each language en, fr, zh-Hans (`window.__setLanguage`): the default state, then every state of the plugin's tests/i18n-states.json replayed cumulatively with check-ui-labels' semantics, then extraStates; the sequence must be identical in before and after runs. Per state and language it records the rect of every visible element OUTSIDE the `.knob` subtrees (keyed by DOM path) and of every `.knob`; screenshots `<mode>-<state>-<lang>-1x.png` for the default state and extras, plus 4x (deviceScaleFactor 4) for the default state in all three languages. Before mode runs twice; elements whose rects differ between the two before runs are animated and are excluded (listed in the JSON). After mode adds: (i) rect delta of every recorded element vs before (max, offenders); (ii) each `.fluted-dial` centre vs its `.knob` centre; (iii) the clearance census - for every `svg.fluted-dial-scale circle` of every dial not occluded (`document.elementsFromPoint` at the dial centre must hit the dial's own `.knob` or a descendant), the distance to every obstacle: text-node glyph boxes (Range.getClientRects), visible bordered / filled / replaced elements (svg, canvas, img, input, select, button), `.pip`s, other dials' bodies and dots, enclosing bordered ancestors as border bands only, and the bipolar `::before` triangle as the box (wrap centre +/- 4 px, wrap top -6 to -1 px) when present; excluded: the dial's own subtree and outline, `img.botanical-overlay` (P4), closed tooltips. It reports min clearance per size class per state per language with the offending pair. (iv) interaction in en, default state: drag on dragDial (down, 40 px up, up) changes the value, `.fluted-dial-pointer` transform changes, body and cap computed transform `none` once parked; host side `__stubStates.sliders.get(hostParam).setNormalisedValue(n)` for 0 / 0.25 / 1 gives an index angle (atan2 of the pointer matrix) of -135 / -67.5 / +135 +/- 0.5 deg; double-click opens `.knob-value-input`, typing a value + Enter updates readout and index; Alt-click returns to the default the overrides seed (say so if the stub seeds none); wheel changes the value. (v) hover / press: for one dial per size class, scale circle boxes at rest, hovered (250 ms) and pressed (mouse down, 150 ms, released without moving) must agree within 0.01 px, and the body's computed transform must equal the plugin's lift (matrix 1.05 / 1.03 hero / 0.98 pressed, or none where the plugin had no lift); a hovered 4x crop is saved. (vi) for steppedDial: drag across 3 detents, the index lands on a detent angle and the highlighted `.pip` follows. It writes `<mode>-probe.json` with top-level `pass`, `rest.maxRectDelta`, `clearance.min`, `clearance.minPair`, `hover.maxCircleDelta`, `press.maxCircleDelta`, `interaction.ok`, and exits 1 on any failure. Output folder: `plugins/<P>/.planning/improvements/261210-fluted-dial/` (untracked, durable).
      - `fd-commit.sh <Plugin> <msgfile> <own paths...>` (bash, `set -euo pipefail`, bash arrays, `${OLD}:path` braces never `$OLD:path`): the 261210-h2m Task 1 step 15 recipe - OLD=HEAD, fresh GIT_INDEX_FILE, `git read-tree "$OLD"`, add own paths; PLUGINS.md blob = HEAD with ONLY this plugin's row taken from the worktree; registry blob = HEAD with only the header `version` (patch +1 from HEAD) / `last_updated` lines and this plugin's two used_by lines appended to the fluted-dial entry (plus the entry's own version line on a module commit); module.yaml staged from the worktree only after `git diff HEAD -- modules/ui/fluted-dial/module.yaml` shows nothing but this commit's lines; abort if any staged path is at or under `plugins/O-Orbit/libs/SAF`; write-tree, commit-tree, `git update-ref refs/heads/main "$NEW" "$OLD"` (redo from the new HEAD if it moved); `git show --stat HEAD` must list exactly the intended paths (PLUGINS.md `2 +-`); resync the main index with `git reset -q -- <own paths>` skipping foreign-staged paths; `git diff -- modules/registry.yaml` afterwards shows only the foreign hunks. Immediately before each commit print `git branch --show-current`, `git status --short`, `git diff --cached --name-only`. Never `git add -A`, never `commit -a`, never a tag.
   d. Run `fd-probe.js <P> before` for all five (in the background) now, while every tree is unmodified.

1. Module, ONLY if Task 1 = keep-marks (per Task 1 / D-03). In tools/dial-scale.js add `--no-centre`: identical output minus the middle (big centre) circle; document it in the usage comment. Extend `--selftest` with one case: for (54, 32.5) and (92, 55, 11 dots) the `--no-centre` line equals the full line with its middle circle removed; existing cases unchanged. README: a short "Bipolar dials with their own centre mark" note (use --no-centre; the plugin's detent mark stands in for the centre dot). module.yaml: minor bump from the version at execution time, changelog entry; registry: the fluted-dial entry's version line plus header version / last_updated. Commit with fd-commit.sh, message `feat(modules/ui): fluted-dial <X.Y.0> - dial-scale --no-centre for bipolar dials that keep their own centre detent mark`. With shrink or retire-triangle, do not touch the module.

2. Wavetable wiring (D-02). CMakeLists.txt: append `${CMAKE_SOURCE_DIR}/modules/ui/fluted-dial/css/fluted-dial.css` after the eb-garamond lines of O-simpleWavetable_UIResources, with a `#` comment line above it that names no file and has no parentheses. PluginEditor.cpp getResource(): a `/css/fluted-dial.css` branch after the eb-garamond branches in the file's one-line `makeBinaryResource (BinaryData::fluteddial_css, BinaryData::fluteddial_cssSize, "text/css; charset=utf-8")` shape. index.html: `<link rel="stylesheet" href="css/fluted-dial.css">` on the line after the eb-garamond link, before the inline style block.

3. Wavetable CSS (D-01, D-03, D-04, D-05), inline style block. `:root`: the --fd-* mapping lck used for the O-simple* house; if lck left it open, Tapestop's (`--fd-flute-a: var(--knob-seg-2); --fd-flute-b: var(--knob-ring); --fd-rim: var(--knob-border); --fd-cap-hi: var(--knob-core); --fd-cap: var(--knob-seg-1); --fd-ink: var(--brown-text); --fd-turn: 0s;`) with a one-line comment; all tokens exist in all five plugins. `.knob`: keep width / height, border-radius, position, cursor, touch-action; delete its border, background (ring radial + repeating conic + core radial), box-shadow and transition. Add `.knob > .fluted-dial { position: absolute; inset: 0; transition: transform 0.1s ease; }`; re-aim `.knob:hover` (1.05), `.knob:active` (0.98) and `.knob.hero:hover` (1.03) at `> .fluted-dial`; in the reduced-motion block re-aim the transition and transform lines the same way. `.knob.hero`: keep 92 x 92, drop its border-width, add the README's 90 px overrides (`--fd-flute: 6deg; --fd-cap-inset: 7.5px; --fd-index-top: 11.5px; --fd-index-h: 18px; --fd-index-w: 3px; --fd-shadow: 0 4px 7px rgba(0,0,0,0.35), inset 0 0 3px rgba(0,0,0,0.3)`). Small class: `.knob.sm > .fluted-dial { inset: 1px; }` for the expected 42 px (step 6 decides the final inset per P2). Delete the stem rules (base, hero) entirely. Keep `.pip` / `.pip.on`, `.knob-wrap` and, unless Task 1 = retire-triangle, the bipolar triangle rule (retire-triangle: delete that rule and its comment). Rewrite the "Knobs - Family A" heading comment to name the fluted dial (A-lift, only the index turns). No comment anywhere may keep the old stem class name: the gate counts every occurrence.

4. Wavetable markup. For each of the 15 dials keep the `.knob` element and all its attributes; replace its stem child with `<div class="fluted-dial"><div class="fluted-dial-cap"></div><div class="fluted-dial-pointer"><div class="fluted-dial-index"></div></div></div>` followed, as the LAST child, by the exact generator line: position `--size 92 --r 55` (11 dots by default; add `--no-centre` only if it were bipolar - it is not); lfo_rate, lfo_depth, output_level `--size 54 --r 32.5`; env_amount the same with `--no-centre` (keep-marks) or the measured shrink size (shrink); menv_* and amp_* `--size 42 --r 25` (or the size step 6 settles on); bit_depth and lfo_div get the body only, no scale (P3), and their pips stay exactly as buildPips() lays them out (it reads `knob.offsetWidth`, which does not change).

5. Wavetable JS (D-02, the only behavioural line). In paintKnob() replace the stem lookup and its inline transform with `knob.style.setProperty('--fd-rot', `${normToDeg(norm)}deg`)`; keep the aria-valuetext write, the readout path, buildPips, updateStepKnobVisual and every handler. Update the comment above paintKnob ("Stem angle" -> index angle). Test tree: in tests/ui-probes/wheel-gesture-probe.mjs buildTree(), after the cpSync create `<tmp>/css` and copy `<REPO>/modules/ui/fluted-dial/css/fluted-dial.css` there, throwing if the source is missing; mention it in the function's comment.

6. After-probe and sizing (D-03). Run `fd-probe.js O-simpleWavetable after`. If a class's min clearance is < 1.0 px in any state or language, step that class down per P2 (regenerate its scale, set its inset, re-run); if the small class clears at 44 px after all, use 44 (inset 0). Report the chosen size per class, min clearance and pair. Rects: 0 offenders above 0.01 px. Inspect the 4x shots by eye: flutes even at 42 / 54 / 92 px (if the 42 px flutes band, use `--fd-flute: 10deg` on that class as O-Comp's detector did), cap and index legible, the pips untouched, the triangle (if kept) clear of every dot.

7. Gates (D-03 process rule): dial-scale --selftest; check-ui-labels O-simpleWavetable PASS lines equal the baseline; wheel-gesture-probe exits 0 with 6/6 arms; check-i18n --strict-v2. If a PASS count differs, diff the PASS lines before / after and stop unless every difference is explained by the new stylesheet or dial elements (report it). `node scripts/check-ui-canon.js --plugin O-simpleWavetable` is report-only: record that the rotation write differs from the canon by design.

8. Bookkeeping (D-06). CMakeLists `VERSION "1.0.4"` -> `"1.0.5"`; STATUS.md frontmatter version 1.0.5 and last_updated (keep its format); PLUGINS.md row 1.0.5 and today's date; module.yaml and registry fluted-dial used_by `O-simpleWavetable 1.0.5`, registry header patch bump + last_updated. CHANGELOG top entry `## [1.0.5] — <date>` (the file's em dash): bold one-liner "New dials. Looks only: no parameter, DSP, state or interaction change."; `### Changed` (the suite's fluted dial from the shared fluted-dial module: fluted rim, smooth cap, ink index, printed dot scale with larger dots at minimum, centre and maximum; rim, cap and scale stay still, only the index turns; Position keeps its 92 px hero size with an 11-dot scale; the eight envelope dials draw at <N> px inside their unchanged 44 px click areas so their dots clear the envelope plots and readouts; Bit Depth and Division keep their detent pips as their scale; the hover lift now raises the dial but never its scale; captions and readouts unmoved; plus the bipolar sentence matching Task 1); `### Testing` (gates with counts, renders at 1120 x 780 1x / 4x in en / fr / zh-Hans across the 15 states, min clearance and pair, interaction results).

9. Build and install: ONE background command `while pgrep -x ninja >/dev/null || pgrep -x cmake >/dev/null; do sleep 10; done; ./scripts/build-and-install.sh O-simpleWavetable` (exact process names, never `pgrep -f`). Its Phase 4 sweeps the unsuffixed O-simpleWavetable bundles as the alternate variant (expected). Then `auval -a | grep -i simplewavetable` lists O-simpleWavetable-dev, the AU binary contains `fluted-dial-pointer` and `.knob:hover > .fluted-dial`. If the build re-copied a configure-time file under Source/ui/public/modules/ and git shows a tracked one modified, `git restore` it.

10. Commit with fd-commit.sh: the Wavetable paths of this task, module.yaml, PLUGINS.md row blob, registry blob. Message `improve: O-simpleWavetable v1.0.5 - fluted dials from the shared fluted-dial module (seed knobs replaced; Position hero 92 px with the 11-dot scale; envelope dials drawn <N> px inside unchanged 44 px click areas; stepped dials keep their pips; only the index turns)`. No tag. Then record the recipe deltas (anything Task 3 must do differently) in a scratch note for Task 3.
  </action>
  <verify>
    <automated>node modules/ui/fluted-dial/tools/dial-scale.js --selftest >/dev/null && L=$(node scripts/check-ui-labels.js --plugin O-simpleWavetable) && test "$(printf '%s\n' "$L" | grep -oE '^ *PASS' | wc -l)" -eq 675 && node plugins/O-simpleWavetable/tests/ui-probes/wheel-gesture-probe.mjs >/dev/null && node scripts/check-i18n.js --strict-v2 >/dev/null && test "$(grep -o 'class="fluted-dial"' plugins/O-simpleWavetable/Source/ui/public/index.html | wc -l)" -eq 15 && test "$(grep -o 'class="fluted-dial-cap"' plugins/O-simpleWavetable/Source/ui/public/index.html | wc -l)" -eq 15 && test "$(grep -o 'class="fluted-dial-scale"' plugins/O-simpleWavetable/Source/ui/public/index.html | wc -l)" -eq 13 && test "$(grep -o 'knob-stem' plugins/O-simpleWavetable/Source/ui/public/index.html | wc -l)" -eq 0 && test "$(grep -oE '\.knob(\.hero)?:(hover|active) *[,{]' plugins/O-simpleWavetable/Source/ui/public/index.html | wc -l)" -eq 0 && test "$(grep -oE '\.knob(\.hero)?:(hover|active) > \.fluted-dial' plugins/O-simpleWavetable/Source/ui/public/index.html | wc -l)" -eq 6 && test "$(grep -o -- '--fd-rot' plugins/O-simpleWavetable/Source/ui/public/index.html | wc -l)" -ge 1 && grep -q 'href="css/fluted-dial.css"' plugins/O-simpleWavetable/Source/ui/public/index.html && grep -q 'modules/ui/fluted-dial/css/fluted-dial.css' plugins/O-simpleWavetable/CMakeLists.txt && grep -q '"/css/fluted-dial.css"' plugins/O-simpleWavetable/Source/PluginEditor.cpp && grep -q 'fluted-dial.css' plugins/O-simpleWavetable/tests/ui-probes/wheel-gesture-probe.mjs && grep -q 'VERSION "1.0.5"' plugins/O-simpleWavetable/CMakeLists.txt && test "$(grep -c '^## \[1.0.5\]' plugins/O-simpleWavetable/CHANGELOG.md)" -eq 1 && node -e 'const j=require("./plugins/O-simpleWavetable/.planning/improvements/261210-fluted-dial/after-probe.json");process.exit(j.pass===true&&j.rest.maxRectDelta<=0.01&&j.clearance.min>=1.0&&j.hover.maxCircleDelta<=0.01&&j.press.maxCircleDelta<=0.01&&j.interaction.ok===true?0:1)' && REG="$(git show HEAD:modules/registry.yaml)" && printf '%s\n' "$REG" | awk '/name: fluted-dial/{f=1} f&&/plugin: O-simpleWavetable/{print;exit}' | grep -q 'O-simpleWavetable' && auval -a | grep -qi 'simplewavetable' && test "$(grep -a -F -c 'fluted-dial-pointer' "$HOME/Library/Audio/Plug-Ins/Components/O-simpleWavetable-dev.component/Contents/MacOS/O-simpleWavetable-dev")" -ge 1</automated>
    Baselines measured at f5f897e2 (grep counts over plugins/O-simpleWavetable/Source/ui/public/index.html unless named):
    - check-ui-labels PASS lines [HEAD=675 EXPECT==675 @f5f897e2 GUARD MUTATION: delete the /css/fluted-dial.css getResource branch; serve-ui 404s the stylesheet and the served-resources check fails]
    - wheel-gesture-probe exit [HEAD=0 EXPECT==0 @f5f897e2 GUARD MUTATION: run it with --negative-control; its mutated page fails the arms and the exit is the failed-arm count]
    - check-i18n --strict-v2 exit [HEAD=0 EXPECT==0 @f5f897e2 GUARD MUTATION: drop the plugin's /js/i18n.js getResource branch; assertion 8 fails]
    - dial-scale --selftest exit [HEAD=0 EXPECT==0 @f5f897e2 GUARD MUTATION: change one reference dot radius in the generator defaults; its byte-compare case FAILs]
    - `class="fluted-dial"` [HEAD=0 EXPECT==15 @f5f897e2]
    - `class="fluted-dial-cap"` [HEAD=0 EXPECT==15 @f5f897e2]
    - `class="fluted-dial-scale"`, 15 dials minus the two stepped (P3) [HEAD=0 EXPECT==13 @f5f897e2]
    - old stem class [HEAD=19 EXPECT==0 @f5f897e2]
    - knob-level hover / press selectors [HEAD=6 EXPECT==0 @f5f897e2]
    - body hover / press selectors [HEAD=0 EXPECT==6 @f5f897e2]
    - --fd-rot writes [HEAD=0 EXPECT>=1 @f5f897e2]
    - stylesheet link [HEAD=0 EXPECT>=1 @f5f897e2]
    - CMake module path in CMakeLists.txt [HEAD=0 EXPECT>=1 @f5f897e2]
    - getResource url in PluginEditor.cpp [HEAD=0 EXPECT>=1 @f5f897e2]
    - stylesheet copy in wheel-gesture-probe.mjs [HEAD=0 EXPECT>=1 @f5f897e2]
    - `VERSION "1.0.5"` [HEAD=0 EXPECT>=1 @f5f897e2]
    - `## [1.0.5]` heading [HEAD=0 EXPECT==1 @f5f897e2]
    - after-probe.json with pass true [HEAD=absent EXPECT==present @f5f897e2]
    - O-simpleWavetable in the committed fluted-dial used_by [HEAD=absent EXPECT==present @f5f897e2]
    - keep-marks only: `node modules/ui/fluted-dial/tools/dial-scale.js --size 54 --r 32.5 --no-centre | grep -o '<circle' | wc -l` (unknown argument at HEAD) [HEAD=0 EXPECT==6 @f5f897e2]
    Run the gate commands in the background (600 s watchdog).
  </verify>
  <done>Task 1's answer applied; if keep-marks, fluted-dial gained --no-centre in its own commit (selftest green). O-simpleWavetable 1.0.5 shows 15 A-lift fluted dials in its own palette (92 px hero with 11 dots, 54 px class, small class at the measured size inside unchanged 44 px hit boxes, stepped dials with their pips), rects unchanged, dots >= 1.0 px clear in every replayed state and language, hover / press leave the scale still, interactions unchanged, gates equal their baselines, before / after screenshots and probe JSON saved, installed and listed by auval, one temp-index commit, no tag; before-probes for the other four saved.</done>
</task>

<task type="auto">
  <name>Task 3: Apply the proven recipe to O-simpleAmbisonics 1.0.3, O-simpleReverb 3.0.2, O-simpleDrumMachine 1.0.1, O-simpleBeatmaker 1.6.1 - one plugin at a time, each built, installed and committed before the next</name>
  <files>plugins/O-simpleAmbisonics/CMakeLists.txt, plugins/O-simpleAmbisonics/Source/PluginEditor.cpp, plugins/O-simpleAmbisonics/Source/ui/public/index.html, plugins/O-simpleAmbisonics/CHANGELOG.md, plugins/O-simpleAmbisonics/.planning/STATUS.md, plugins/O-simpleReverb/CMakeLists.txt, plugins/O-simpleReverb/Source/PluginEditor.cpp, plugins/O-simpleReverb/Source/ui/public/index.html, plugins/O-simpleReverb/CHANGELOG.md, plugins/O-simpleReverb/.planning/STATUS.md, plugins/O-simpleDrumMachine/CMakeLists.txt, plugins/O-simpleDrumMachine/Source/PluginEditor.cpp, plugins/O-simpleDrumMachine/Source/ui/public/index.html, plugins/O-simpleDrumMachine/tests/ui-probes/binding-probe.mjs, plugins/O-simpleDrumMachine/CHANGELOG.md, plugins/O-simpleDrumMachine/.planning/STATUS.md, plugins/O-simpleBeatmaker/CMakeLists.txt, plugins/O-simpleBeatmaker/Source/PluginEditor.cpp, plugins/O-simpleBeatmaker/Source/ui/public/index.html, plugins/O-simpleBeatmaker/Source/ui/public/css/styles.css, plugins/O-simpleBeatmaker/Source/ui/public/js/app.js, plugins/O-simpleBeatmaker/CHANGELOG.md, plugins/O-simpleBeatmaker/.planning/STATUS.md, PLUGINS.md, modules/registry.yaml, modules/ui/fluted-dial/module.yaml</files>
  <precondition>Task 2 committed; the before-probe JSONs of these four plugins exist from Task 2 step 0d; before each plugin `git status --short -- plugins/<P>` prints only its untracked improvements folder; otherwise halt for that plugin.</precondition>
  <action>
Implements D-01..D-06 for the remaining four with the Task 2 recipe (steps 2-10) and its recorded deltas. Order: Ambisonics -> Reverb -> DrumMachine -> Beatmaker. For each plugin: wiring, CSS, markup, JS, after-probe + sizing, gates vs its baseline, bookkeeping, build + install (waiter), commit, then the next. If one plugin cannot be converted cleanly (a gate or the clearance rule cannot be met without moving a caption), restore its paths with `git restore -- plugins/<P>`, continue with the rest and report it (ROLLOUT rule). Plugin-specific points:

A. O-simpleAmbisonics 1.0.2 -> 1.0.3 (inline page). Wiring as Task 2 step 2 (BinaryData::, one-line branch). CSS as step 3 with `.knob.sm` (44) and `.knob.hero` (92, its 1.03 hover, the 90 px overrides); delete the stem rules (base, sm, hero); the reduced-motion line `.knob:hover, .knob:active, .knob.hero:hover` re-aims at the body. Bipolar triangle per Task 1. Markup: 8 dials, last child scales: yaw `--size 92 --r 55` (+ `--no-centre` on keep-marks), azimuth / elevation / pitch / roll `--size 54 --r 32.5` (+ `--no-centre` on keep-marks), distance and outputLevel `--size 54 --r 32.5`, orbitRate `--size 44 --r 26.5`. JS: updateKnobVisual() writes `--fd-rot` in place of the stem transform; aria-valuetext / aria-valuenow writes unchanged. Reword the header comment line that names the old stem class. Gates: check-ui-labels (1263), frame-probe, header-fit-probe, lesson-row-budget, tooltip-clamp-probe, check-i18n. Expected: no shrink with keep-marks or retire-triangle (min 3.5 px, orbitRate). CHANGELOG `## [1.0.3] — <date>`; commit message names the 92 px yaw hero with its 11-dot scale and the bipolar handling.

B. O-simpleReverb 3.0.1 -> 3.0.2 (inline page). One class (54). Expected drawn 46 px: `.knob > .fluted-dial { inset: 4px }` and scales `--size 46 --r 27.5` (CHARACTER + `--no-centre` on keep-marks); step-down per P2 if the probe disagrees, and if every dial clears at a larger size use it. The layout script that sets `--baseline-drop` measures `.knob` rects, which do not change: confirm the toneKnobs / mixKnobs rows sit where they did (rect gate). States: all 38 replayed (Low Cut in / out dims `.knob-cell.off`; TYPE changes the engine tags above SIZE). Gates: check-ui-labels (1641), frame / header-fit / lesson-row-budget / tooltip-clamp probes, check-i18n. CHANGELOG states the dials draw at <N> px inside the unchanged 54 px click areas so the scale clears the Low Cut switch and the engine tags.

C. O-simpleDrumMachine 1.0.0 -> 1.0.1 (inline page; `set(OSIMPLEDRUMMACHINE_VERSION 1.0.1)`). Wiring uses `UIBinaryData::fluteddial_css` / `UIBinaryData::fluteddial_cssSize` in the file's two-line makeBinaryResource shape; the CMake line goes into O-simpleDrumMachine_UIResources (NAMESPACE UIBinaryData), never the Samples target. Classes: 48 (9 dials, `--size 48 --r 29.5`) and `.knob-master` 40 (`--size 40 --r 24`); hover 1.05 / 0.98 and the reduced-motion line re-aimed. JS: updateKnobVisual() writes `--fd-rot`. Test: in tests/ui-probes/binding-probe.mjs re-point `P.stem` to return the knob's `style.getPropertyValue('--fd-rot')` (rename the accessor and the "stem moved" messages to "index moved", header comment likewise); the arm still requires the value to change on a host update, and its `--nc` negative control must still fail arm (d) only. Extra state: click `#pad-5` (pad 5 selected; readouts change). Gates: check-ui-labels (213), binding / live / tooltip probes (TALLY PASS, 0 failures), native-name-diff.sh, uitick-key-diff.sh, check-i18n.

D. O-simpleBeatmaker 1.6.0 -> 1.6.1 (`set(OSIMPLEBEATMAKER_VERSION "1.6.1")`; css/styles.css + js/app.js). Wiring: link after the eb-garamond link and before css/styles.css; BinaryData branch in the file's two-line shape. CSS (styles.css): palette tokens in `:root`; `.knob` loses border / background / box-shadow / transition; `.knob > .fluted-dial { position: absolute; inset: 0; }` (no hover lift existed, so none is added); `.knob.knob-sm > .fluted-dial { inset: 2px; }` for the expected 34 px voice dials; the host-tempo rule keeps `pointer-events: none` on the `.knob` and moves its dashed border onto `.knob-cell.host-tempo .knob > .fluted-dial`; delete the stem rule. Static markup: 4 dials, `--size 50 --r 30`. JS-built voice knobs: add `<template id="fd-scale-voice">` to index.html holding the exact `--size 34 --r 20.5` line; in the voice-strip builder replace the stem element with a body built by createElement (`fluted-dial` > `fluted-dial-cap` + `fluted-dial-pointer` > `fluted-dial-index`) and append, last, `document.getElementById('fd-scale-voice').content.firstElementChild.cloneNode(true)`; no innerHTML. updateKnobVisual() and applyHostTempo() write `--fd-rot` on the knob in place of the stem transform. Extra states: `.frame` scrolled to its bottom (Open Hat and Tom strips; measure each dial only while fully inside the frame's viewport), and host tempo on via `window.__stubEmit('frame', {...})` with `hostTempo: true` and a bpm (field names from app.js ~860-880): the Tempo index follows the host bpm and its rim is dashed. Interaction also on a JS-built dial (kickDecay). Gates: check-ui-labels (297), check-i18n. CHANGELOG states the 24 voice dials draw at <N> px inside their unchanged 38 px click areas so their dots clear the voice names.

Per plugin bookkeeping and commit exactly as Task 2 steps 8-10 (STATUS frontmatter keeps its format; registry header patch bump each commit; module.yaml and registry used_by `<P> <ver>`); message `improve: <P> v<ver> - fluted dials from the shared fluted-dial module (<one clause with the measured sizes>; only the index turns)`. After the last plugin: `git log --oneline` shows this item's commits only on top of the siblings', `git tag --points-at` prints nothing for them, `git diff -- modules/registry.yaml` shows only the foreign hunks, and nothing of O-AmbiComp, .claude/agent-memory or .planning/state.json was staged or committed.
  </action>
  <verify>
    <automated>L=$(node scripts/check-ui-labels.js --plugin O-simpleAmbisonics) && test "$(printf '%s\n' "$L" | grep -oE '^ *PASS' | wc -l)" -eq 1263 && L=$(node scripts/check-ui-labels.js --plugin O-simpleReverb) && test "$(printf '%s\n' "$L" | grep -oE '^ *PASS' | wc -l)" -eq 1641 && L=$(node scripts/check-ui-labels.js --plugin O-simpleDrumMachine) && test "$(printf '%s\n' "$L" | grep -oE '^ *PASS' | wc -l)" -eq 213 && L=$(node scripts/check-ui-labels.js --plugin O-simpleBeatmaker) && test "$(printf '%s\n' "$L" | grep -oE '^ *PASS' | wc -l)" -eq 297 && node scripts/check-i18n.js --strict-v2 >/dev/null && for t in O-simpleAmbisonics/tests/ui-probes/frame-probe.mjs O-simpleAmbisonics/tests/ui-probes/header-fit-probe.mjs O-simpleAmbisonics/tests/ui-probes/lesson-row-budget.mjs O-simpleAmbisonics/tests/ui-probes/tooltip-clamp-probe.mjs O-simpleReverb/tests/ui-probes/frame-probe.mjs O-simpleReverb/tests/ui-probes/header-fit-probe.mjs O-simpleReverb/tests/ui-probes/lesson-row-budget.mjs O-simpleReverb/tests/ui-probes/tooltip-clamp-probe.mjs O-simpleDrumMachine/tests/ui-probes/binding-probe.mjs O-simpleDrumMachine/tests/ui-probes/live-probe.mjs O-simpleDrumMachine/tests/ui-probes/tooltip-probe.mjs; do node "plugins/$t" >/dev/null || exit 1; done && bash plugins/O-simpleDrumMachine/tests/ui-probes/native-name-diff.sh >/dev/null && bash plugins/O-simpleDrumMachine/tests/ui-probes/uitick-key-diff.sh >/dev/null && test "$(grep -o 'class="fluted-dial-cap"' plugins/O-simpleAmbisonics/Source/ui/public/index.html | wc -l)" -eq 8 && test "$(grep -o 'class="fluted-dial-cap"' plugins/O-simpleReverb/Source/ui/public/index.html | wc -l)" -eq 6 && test "$(grep -o 'class="fluted-dial-cap"' plugins/O-simpleDrumMachine/Source/ui/public/index.html | wc -l)" -eq 10 && test "$(grep -o 'class="fluted-dial-cap"' plugins/O-simpleBeatmaker/Source/ui/public/index.html | wc -l)" -eq 4 && grep -q 'fluted-dial-cap' plugins/O-simpleBeatmaker/Source/ui/public/js/app.js && grep -q 'id="fd-scale-voice"' plugins/O-simpleBeatmaker/Source/ui/public/index.html && test "$(cat plugins/O-simpleAmbisonics/Source/ui/public/index.html plugins/O-simpleReverb/Source/ui/public/index.html plugins/O-simpleDrumMachine/Source/ui/public/index.html plugins/O-simpleBeatmaker/Source/ui/public/index.html plugins/O-simpleBeatmaker/Source/ui/public/css/styles.css plugins/O-simpleBeatmaker/Source/ui/public/js/app.js plugins/O-simpleDrumMachine/tests/ui-probes/binding-probe.mjs | grep -o 'knob-stem' | wc -l)" -eq 0 && test "$(cat plugins/O-simpleAmbisonics/Source/ui/public/index.html plugins/O-simpleReverb/Source/ui/public/index.html plugins/O-simpleDrumMachine/Source/ui/public/index.html | grep -oE '\.knob(\.hero)?:(hover|active) *[,{]' | wc -l)" -eq 0 && test "$(cat plugins/O-simpleAmbisonics/Source/ui/public/index.html plugins/O-simpleReverb/Source/ui/public/index.html plugins/O-simpleDrumMachine/Source/ui/public/index.html | grep -oE '\.knob(\.hero)?:(hover|active) > \.fluted-dial' | wc -l)" -eq 14 && test "$(grep -o -- '--fd-rot' plugins/O-simpleBeatmaker/Source/ui/public/js/app.js | wc -l)" -ge 2 && grep -q 'UIBinaryData::fluteddial_css' plugins/O-simpleDrumMachine/Source/PluginEditor.cpp && grep -q -- '--fd-rot' plugins/O-simpleDrumMachine/tests/ui-probes/binding-probe.mjs && grep -q 'VERSION "1.0.3"' plugins/O-simpleAmbisonics/CMakeLists.txt && grep -q 'VERSION "3.0.2"' plugins/O-simpleReverb/CMakeLists.txt && grep -q 'OSIMPLEDRUMMACHINE_VERSION 1.0.1' plugins/O-simpleDrumMachine/CMakeLists.txt && grep -q 'OSIMPLEBEATMAKER_VERSION "1.6.1"' plugins/O-simpleBeatmaker/CMakeLists.txt && for pv in O-simpleAmbisonics:1.0.3 O-simpleReverb:3.0.2 O-simpleDrumMachine:1.0.1 O-simpleBeatmaker:1.6.1; do p="${pv%%:*}"; v="${pv#*:}"; test "$(grep -cF "## [$v]" "plugins/$p/CHANGELOG.md")" -eq 1 || exit 1; node -e 'const j=require(process.argv[1]);process.exit(j.pass===true&&j.rest.maxRectDelta<=0.01&&j.clearance.min>=1.0&&j.hover.maxCircleDelta<=0.01&&j.press.maxCircleDelta<=0.01&&j.interaction.ok===true?0:1)' "$PWD/plugins/$p/.planning/improvements/261210-fluted-dial/after-probe.json" || exit 1; REG="$(git show HEAD:modules/registry.yaml)" || exit 1; printf '%s\n' "$REG" | awk -v P="plugin: $p" '/name: fluted-dial/{f=1} f&&index($0,P){print;exit}' | grep -q "$p" || exit 1; test "$(grep -a -F -c 'fluted-dial-pointer' "$HOME/Library/Audio/Plug-Ins/Components/$p-dev.component/Contents/MacOS/$p-dev")" -ge 1 || exit 1; done && auval -a | grep -qi 'simpleambisonics' && auval -a | grep -qi 'simplereverb' && auval -a | grep -qi 'simpledrummachine' && auval -a | grep -qi 'simplebeatmaker'</automated>
    Baselines measured at f5f897e2:
    - check-ui-labels O-simpleAmbisonics PASS lines [HEAD=1263 EXPECT==1263 @f5f897e2 GUARD MUTATION: delete its /css/fluted-dial.css getResource branch; the served-resources check fails]
    - check-ui-labels O-simpleReverb PASS lines [HEAD=1641 EXPECT==1641 @f5f897e2 GUARD MUTATION: delete its /css/fluted-dial.css getResource branch; the served-resources check fails]
    - check-ui-labels O-simpleDrumMachine PASS lines [HEAD=213 EXPECT==213 @f5f897e2 GUARD MUTATION: delete its /css/fluted-dial.css getResource branch; the served-resources check fails]
    - check-ui-labels O-simpleBeatmaker PASS lines [HEAD=297 EXPECT==297 @f5f897e2 GUARD MUTATION: delete its /css/fluted-dial.css getResource branch; the served-resources check fails]
    - check-i18n --strict-v2 exit [HEAD=0 EXPECT==0 @f5f897e2 GUARD MUTATION: drop one plugin's /js/i18n.js getResource branch; assertion 8 fails]
    - the 11 node ui-probes plus the 2 shell diffs, loop exit [HEAD=0 EXPECT==0 @f5f897e2 GUARD MUTATION: leave binding-probe's accessor on the removed stem; arm (c) fails with index moved false]
    - `class="fluted-dial-cap"` in O-simpleAmbisonics index.html [HEAD=0 EXPECT==8 @f5f897e2]
    - `class="fluted-dial-cap"` in O-simpleReverb index.html [HEAD=0 EXPECT==6 @f5f897e2]
    - `class="fluted-dial-cap"` in O-simpleDrumMachine index.html [HEAD=0 EXPECT==10 @f5f897e2]
    - `class="fluted-dial-cap"` in O-simpleBeatmaker index.html, static dials [HEAD=0 EXPECT==4 @f5f897e2]
    - body builder in Beatmaker app.js [HEAD=absent EXPECT==present @f5f897e2]
    - voice scale template [HEAD=absent EXPECT==present @f5f897e2]
    - old stem class across the four pages, Beatmaker css + js and binding-probe [HEAD=44 EXPECT==0 @f5f897e2]
    - knob-level hover / press selectors in Ambisonics + Reverb + DrumMachine [HEAD=14 EXPECT==0 @f5f897e2]
    - body hover / press selectors in the same three pages [HEAD=0 EXPECT==14 @f5f897e2]
    - --fd-rot writes in Beatmaker app.js [HEAD=0 EXPECT>=2 @f5f897e2]
    - UIBinaryData symbol in the DrumMachine editor [HEAD=absent EXPECT==present @f5f897e2]
    - --fd-rot accessor in binding-probe [HEAD=absent EXPECT==present @f5f897e2]
    - the four version strings in CMakeLists [HEAD=absent EXPECT==present @f5f897e2]
    - the four `## [X.Y.Z]` headings, per file [HEAD=0 EXPECT==1 @f5f897e2]
    - after-probe.json with pass true, per plugin [HEAD=absent EXPECT==present @f5f897e2]
    - each plugin in the committed fluted-dial used_by [HEAD=absent EXPECT==present @f5f897e2]
    - installed AU binary contains fluted-dial-pointer, per plugin [HEAD=0 EXPECT>=1 @f5f897e2]
    Run in the background (600 s watchdog); each check-ui-labels run takes minutes.
  </verify>
  <done>O-simpleAmbisonics 1.0.3, O-simpleReverb 3.0.2, O-simpleDrumMachine 1.0.1 and O-simpleBeatmaker 1.6.1 each show fluted A-lift dials at their measured sizes (heroes 92 px with 11 dots), rects unchanged, dots >= 1.0 px clear in every replayed and extra state in en / fr / zh-Hans, hover / press never move the scale, interactions (including JS-built voice dials and host tempo) unchanged, every gate at its baseline, before / after screenshots and probe JSON saved, each built, installed, listed by auval and committed in its own temp-index commit with PLUGINS.md row and used_by rows; no tag, no push; any plugin that could not be converted cleanly is untouched and reported.</done>
</task>

</tasks>

<threat_model>
## Trust Boundaries

| Boundary | Description |
|----------|-------------|
| C++ editor -> WebView | Parameter values already cross through the JUCE relays; this item adds one compiled-in stylesheet per plugin and no new input |

## STRIDE Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation Plan |
|-----------|----------|-----------|----------|-------------|-----------------|
| T-261210-03 | Tampering | getResource /css/fluted-dial.css branch in the five editors | low | accept | Exact-match literal URL serving a compiled-in byte array, same shape as the eb-garamond branches; no path built from the URL, no filesystem access |
| T-261210-04 | Denial of service | --fd-rot writes (paintKnob, updateKnobVisual, updateKnob, applyHostTempo) | low | accept | Values come from getNormalisedValue() or a clamped bpm ratio (0..1); an invalid rotate value is dropped by the browser and the previous angle stays, as with the old inline transforms |
| T-261210-05 | Tampering | Beatmaker voice-strip builder | low | mitigate | The scale is cloned from a static template; no innerHTML, no string built from parameter data |
| T-261210-SC | Tampering | npm/pip/cargo installs | high | accept | No package is installed; probes use the Playwright scripts/serve-ui.js resolvePlaywright() finds and never install one |
</threat_model>

<verification>
- Tasks 2 and 3 automated verify lines exit 0 (run in the background).
- Per plugin probe JSON: rects 0 px delta, clearance >= 1.0 px in every state and language, hover / press circle delta <= 0.01 px, interaction ok.
- `git log --oneline` shows one commit per plugin (plus the module commit on keep-marks); `git tag --points-at` prints nothing for them; `git diff -- modules/registry.yaml` shows only the foreign hunks; O-AmbiComp, .claude/agent-memory and .planning/state.json remain uncommitted by this item.
</verification>

<success_criteria>
- Five plugins converted to the shared fluted dial with A-lift hover, sizes measured per class, heroes at 92 px with the 11-dot scale, and the bipolar handling the user chose.
- No caption, readout, hit box or interaction changed; every gate at its HEAD baseline.
- Each plugin built, installed and committed on its own; no tags; screenshots and probe JSON in each plugin's untracked improvements folder.
</success_criteria>

<output>
Create `.planning/quick/261210-lcl-fluted-dial-rollout-a2-o-simple-synths/261210-lcl-SUMMARY.md` when done: Task 1 answer, per-plugin table of chosen drawn sizes / scales / dots / min clearance and pair, gate counts vs baseline, interaction results, commit hashes, screenshot folders (absolute paths), any plugin left untouched and why. Do not commit PLAN / SUMMARY / STATE docs (the coordinator does).
</output>
