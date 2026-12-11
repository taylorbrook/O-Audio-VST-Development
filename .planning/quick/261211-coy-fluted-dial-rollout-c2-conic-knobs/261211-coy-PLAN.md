---
phase: quick-261211-coy
plan: 01
type: execute
wave: 1
depends_on: []
files_modified:
  - plugins/O-GrainScatter/CMakeLists.txt
  - plugins/O-GrainScatter/Source/PluginEditor.cpp
  - plugins/O-GrainScatter/Source/ui/public/index.html
  - plugins/O-GrainScatter/Source/ui/public/js/app.js
  - plugins/O-GrainScatter/CHANGELOG.md
  - plugins/O-GrainScatter/.planning/STATUS.md
  - plugins/O-TextureForge/CMakeLists.txt
  - plugins/O-TextureForge/Source/PluginEditor.cpp
  - plugins/O-TextureForge/Source/ui/public/index.html
  - plugins/O-TextureForge/Source/ui/public/css/ouaricon-naturalist.css
  - plugins/O-TextureForge/Source/ui/src/app.js
  - plugins/O-TextureForge/Source/ui/public/js/app.bundle.js
  - plugins/O-TextureForge/tests/ui_tip_render_check.js
  - plugins/O-TextureForge/CHANGELOG.md
  - plugins/O-TextureForge/.planning/STATUS.md
  - plugins/O-Formant/CMakeLists.txt
  - plugins/O-Formant/Source/PluginEditor.cpp
  - plugins/O-Formant/Source/ui/public/index.html
  - plugins/O-Formant/Source/ui/public/js/main.js
  - plugins/O-Formant/CHANGELOG.md
  - plugins/O-Formant/.planning/STATUS.md
  - PLUGINS.md
  - modules/registry.yaml
  - modules/ui/fluted-dial/module.yaml
autonomous: true
requirements: [QUICK-261211-coy]

estimate:
  tokens: 90000
  raw_tokens: 90000
  tasks: 3
  confidence: low

must_haves:
  truths:
    - "D-01/D-02: every rotary knob of the three plugins (O-GrainScatter 34, O-TextureForge 17, O-Formant 45 = 96) is the fluted dial from modules/ui/fluted-dial 1.2.0 inside its unchanged hit element `.knob`. No conic seed background, knob border or shadow, indicator triangle or bar, or Formant centre cap remains. At each write site the only behavioural change is the rotation write (--fd-rot); on O-GrainScatter the sweep constants also move to -135..+135. Drag, value entry (incl. the TextureForge on-dial field), double-click, Alt-click, readouts, gating and parameter binding are untouched"
    - "No dial body rotates: on all three pages only .fluted-dial-pointer turns, via --fd-rot written on the hit `.knob`"
    - "D-03/D-11: each class draws at one size at the same centre inside the unchanged hit box: GrainScatter 40 in 48 (one class, 34); TextureForge main 44, small 38, mini 30 (full size, inset 0); Formant main 47 in 55, fx 38 in 44, sm 30 in 38. Every printed dot is >= 1.0 px from every other painted box, including neighbour dials' dots and the UA focus rings of neighbouring controls, in en / fr / zh-Hans, at rest, in every tests/i18n-states.json state plus the extra states, at every Formant `.right-col` scroll stop. Every box outside the dials and every hit box moves <= 0.01 px; scroll metrics are unchanged"
    - "D-04: none of the three pages had a knob hover or press lift, so none is added (B1 / D1 / B2 precedent). On hover and press over each probe dial the `.fluted-dial` computed transform stays none and every scale circle moves <= 0.01 px"
    - "D-07/D-08/D-09: no dial omits a dot and every dial has a scale. No dial has a centre mark or pips. The one tight outlier (Formant delayMix, 4 px below its class) does not exceed the D-09 4 px threshold, so the fx class takes its size"
    - "D-05/D-10: --fd-* tokens map to each page's palette tokens; the index line and the dots are #3C2F2F brown ink on all three pages (GrainScatter and TextureForge drop the ochre #8B6914 pointer). No dial sits on a dark panel"
    - "Interaction parity with the previous version on the probe dials: drag, host value, value entry, double-click, Alt-click (no page has wheel or keyboard on its knobs). Index angles equal the old ones on TextureForge and Formant, and follow -135 + 270 x (old + 140) / 280 on GrainScatter (re-mapped from 280 degrees). Host angles are -135 / -67.5 / +135 for n = 0 / 0.25 / 1"
    - "Gates equal their unmodified-tree baselines at HEAD a4f52247, stable 3/3: check-ui-labels PASS 172 / 508 / 718 (GrainScatter / TextureForge / Formant); ui_tip_render_check `(1366 passed)` / 637 PASS + `== ALL CHECKS PASSED ==` / `(1794 passed)`; check-i18n --strict-v2 `ALL CHECKS PASS — 51 localized plugin(s)`. No pre-existing failure exists. The one test edit is TextureForge's [0] bundle-liveness probe, re-pointed from the removed indicator to --fd-rot"
    - "D-06: each plugin is patch-bumped (3.6.1 / 1.9.1 / 1.34.5, computed from HEAD at execution) with a bracket-form CHANGELOG entry; STATUS changes the version only (numstat 1 1); PLUGINS.md row, registry and module.yaml used_by rows; built and installed (auval lists <Plugin>-dev, the installed binary carries the module stylesheet); each committed in its own temp-index commit before the next plugin starts. No tag. The GrainScatter research text `adaptive-grain-length/nielsen-dafx26.txt` stays untracked; the Formant tuning panel and its A4 REF knob are byte-identical"
  artifacts:
    - path: plugins/O-GrainScatter/Source/ui/public/index.html
      provides: "34 static dials: .knob > .fluted-dial (inset 4) + 40 px scale SVG as the last child; `.knob > .fluted-dial` twin; fluted-dial tokens at the end of :root; link after the eb-garamond link"
    - path: plugins/O-GrainScatter/Source/ui/public/js/app.js
      provides: "setupKnob updateDisplay writes --fd-rot on knobEl; ANGLE_MIN / ANGLE_MAX = -135 / 135"
    - path: plugins/O-TextureForge/Source/ui/src/app.js
      provides: "setupKnob updateDisplay writes --fd-rot on knobEl (source of the rebuilt bundle)"
    - path: plugins/O-TextureForge/Source/ui/public/js/app.bundle.js
      provides: "webpack production build of src/app.js; byte-identical to a fresh `npm run build` of the committed source"
    - path: plugins/O-TextureForge/Source/ui/public/css/ouaricon-naturalist.css
      provides: "`.knob > .fluted-dial` inset 0 twin; tokens; indicator rules and seed background gone"
    - path: plugins/O-TextureForge/tests/ui_tip_render_check.js
      provides: "[0] liveness reads the energy dial's --fd-rot instead of the removed indicator's transform"
    - path: plugins/O-Formant/Source/ui/public/index.html
      provides: "45 static dials in three classes (main 47 / fx 38 / sm 30); `.knob > .fluted-dial` inset 4 and `.fx-knobs .knob > .fluted-dial` inset 3; `.ref-knob*` rules untouched"
    - path: plugins/O-Formant/Source/ui/public/js/main.js
      provides: "updateKnobVisual writes --fd-rot on the wrap's `.knob`"
    - path: modules/ui/fluted-dial/module.yaml
      provides: "used_by rows for O-GrainScatter 3.6.1, O-TextureForge 1.9.1, O-Formant 1.34.5"
  key_links:
    - from: plugins/O-GrainScatter/CMakeLists.txt
      to: modules/ui/fluted-dial/css/fluted-dial.css
      via: "OuariconGrainScatter_UIResources SOURCES ${CMAKE_SOURCE_DIR}/modules/ui/fluted-dial/css/fluted-dial.css -> BinaryData::fluteddial_css (same line in OuariconTextureForge_UIResources and O-Formant_UIResources)"
    - from: plugins/O-TextureForge/Source/PluginEditor.cpp
      to: plugins/O-TextureForge/Source/ui/public/index.html
      via: "`url == \"/css/fluted-dial.css\"` getResource branch (each editor in its own shape) <-> `<link rel=\"stylesheet\" href=\"/css/fluted-dial.css\" />` after the eb-garamond link and before ouaricon-naturalist.css"
    - from: plugins/O-TextureForge/Source/ui/src/app.js
      to: plugins/O-TextureForge/Source/ui/public/js/app.bundle.js
      via: "`npm --prefix plugins/O-TextureForge/Source/ui run build` (webpack 5 production); the CMake SOURCES embed the bundle, never src/"
    - from: plugins/O-Formant/Source/ui/public/js/main.js
      to: plugins/O-Formant/Source/ui/public/index.html
      via: "updateKnobVisual writes --fd-rot on `.knob-wrap[data-param] > .knob`, inherited by .fluted-dial-pointer; the scale SVG is the `.knob`'s last child and never transforms"
---

<objective>
Convert the conic seed knobs (no value arc) of O-GrainScatter, O-TextureForge and O-Formant to the shared fluted dial (modules/ui/fluted-dial 1.2.0, unchanged), using the C1 recipe (quick 261211-0wi): A-lift structure plus placement-B inset, every dial static markup. Work one plugin at a time, simplest first. Build, install and commit each plugin before starting the next, so a half-finished run still leaves every finished plugin shippable.

Sibling executors work in this same checkout at the same time: D2 (261211-coz), M (261211-cp0, module-drawn knobs, which includes O-Formant's local tuning panel) and A-arc (261211-cp1), plus the O-AmbiComp and O-GranulatorInstrument sessions. None of them owns these three plugin trees except M's possible O-Formant tuning-panel edit; decision 0 handles that.

Locked user decisions (.planning/quick-batches/261210-lch/ROLLOUT-CONTEXT.md decisions 1-11, cited as D-01..D-11):
- D-01: every rotary knob becomes the fluted dial; the old knob face is removed.
- D-02: the look comes from the module. Drag, value entry, readouts, ARIA and binding stay; only the rotation write moves to --fd-rot.
- D-03: placement B. Where a dot would come within 1.0 px of anything, draw a SMALLER dial at the SAME centre inside the UNCHANGED click area. Centres, captions, readouts and hit boxes move 0 px.
- D-04: a hover lift scales only the body and cap, never the dot scale.
- D-05: --fd-* tokens map to the plugin's palette tokens.
- D-06: per plugin, a patch bump, a `## [X.Y.Z]` CHANGELOG entry, STATUS, the PLUGINS.md row and the registry used_by row. No tags, no push.
- D-07: bipolar dials with a centre mark omit their centre dot (`--omit`).
- D-08: stepped dials with pips get no scale.
- D-09: a one-off dial more than 4 px below its class (or with something sitting on it) keeps the class size and omits only the offending dots.
- D-10: index and dots are brown ink (the text-ink token, #3C2F2F).
- D-11: sizes are set per class.

Planner decisions. Measured at HEAD a4f52247. The three plugin trees are unchanged since a480ac41 (GrainScatter 3.6.0), 5718cbb1 (TextureForge 1.9.0) and d7432e80 (Formant 1.34.4). fluted-dial.css and dial-scale.js are unchanged since 843fbb81 (1.2.0).

0. **In-flight check (FIRST, per plugin; re-run at C1 of each cycle).** The verdict at planning time is IN for all three.

| Plugin | `git status --short -- plugins/<P>` | last commit on the tree | STATUS version line | PLUGINS.md row | Verdict |
|---|---|---|---|---|---|
| O-GrainScatter | only `?? .planning/improvements/adaptive-grain-length/nielsen-dafx26.txt` | a480ac41 (v3.6.0 pitch-collections) | body bullet `- **version:** 3.6.0` (line 7; no frontmatter) | line 46 `\| O-GrainScatter \| 📦 Installed \| 3.6.0 \| Audio Effect (Granular Stutter Engine) \| 2026-11-04 \|` | IN |
| O-TextureForge | empty (`Source/ui/node_modules/` is ignored) | 5718cbb1 (v1.9.0) | `version: 1.9.0` (line 2) | line 49, 1.9.0, 2026-12-05 | IN |
| O-Formant | empty | d7432e80 (v1.34.4 RT voice steal) | `version: 1.34.4` (line 6) | line 54, 1.34.4, 2026-11-26 | IN |

   - **The GrainScatter text is not an edit.** `nielsen-dafx26.txt` (39,895 bytes, 2026-10-28) is the paper text saved by the adaptive-grain-length improvement. That improvement shipped in v3.5.0 (23c47722); its 8 other files are tracked. It is research, not UI. It is never staged, never read into a commit and never deleted; every verify asserts it stays untracked.
   - `git worktree list` shows one worktree, `[main]`. Nothing is staged.
   - All three are 📦 Installed, STATUS stage 4 / complete / verified. None has a 🚧 row.
   - **Worktree shared files at planning:**
     - PLUGINS.md carries a foreign O-AmbiComp row edit (0.7.0 -> 0.7.1, line 71);
     - modules/registry.yaml carries 5 foreign hunks (@198/457/525/663/732);
     - module.yaml is clean.
     - The commit recipe never commits any of them.
   - **Rule at execution.** Read `git status --short -- plugins/<P>` and `git log -1 --format=%h -- plugins/<P>`.
     - If any OWN path shows a change, read `git show HEAD:<path>` against the worktree, ledger the foreign edit with its diffstat as evidence, leave the plugin untouched, and skip it as "in flight elsewhere".
     - If the tree is clean but HEAD moved for it (for example M committed an O-Formant tuning-panel change), take `new = HEAD version + 0.0.1` from the CMake VERSION line at that moment, re-run C2 and C4, and continue. Record it.
     - Never overwrite another session's edit.

1. **Order: O-GrainScatter (tracer) -> O-TextureForge -> O-Formant.**
   - **GrainScatter.** One class (34 x 48 px, all static) and one UI page with inline CSS plus a separate app.js. No build tool, no test edit. It still proves the whole chain: CMake embed -> getResource -> link -> markup -> --fd-rot -> gates (incl. its tip check) -> build -> install -> commit, plus the negative control. The only extra is the 280 -> 270 degree sweep re-map, two constants.
   - **TextureForge.** 17 dials in three classes, all drawn at full size (inset 0). It adds a webpack rebuild of the committed bundle, the one test edit and the on-dial value-entry field that lives inside `.knob`.
   - **Formant.** 45 dials in three classes over two tabs, the `.right-col` scroller, the hidden consonant-env state, the excluded module-drawn REF knob and the M-batch overlap. It is the most complex, so it goes last.

2. **Where the knobs live (verified).** Every dial is static markup; no page builds a knob in JS and none has a `<template>`.
   - **GrainScatter** index.html: 34 lines `<div class="knob" data-param="<id>"><div class="knob-indicator"></div></div>` (first at 922), each inside a `.knob-container` under an 18 px `.knob-name` caption and above a `[data-value]` readout. Bound by app.js setupKnob(paramId, ...) (257).
   - **TextureForge** index.html: 17 lines `<div class="knob[ mini| small]" data-param="<id>"><div class="knob-indicator"></div></div>` (141-...). main 6 x 44 (energy, brightness, texture, scatterX, scatterY, variation) in `.knob-row`; mini 3 x 30 (weightEnergy, weightBrightness, weightTexture) in `.weight-cell`; small 8 x 38 (position, grainSize, grainDensity, crossfade, weightTimbre, pickSpread, repeatAvoid, outputGain) in the `.bottom-knob-group` grid. Bound by src/app.js setupKnob (268), called at 989-1013; only the webpack bundle `public/js/app.bundle.js` is served and embedded.
   - **Formant** index.html: 45 lines `<div class="knob[ knob-sm]"><div class="knob-indicator"></div><div class="knob-center"></div></div>`, each the first child of a `.knob-wrap[data-param]` (first at 1359). main 25 x 55 (synth tab `.param-group`s plus the bottom row: glottalRd, breathiness, vibratoRate, vibratoDepth, vibratoDelay, jitter, shimmer, rdModDepth, spectralTilt, consonantLevel, consonantVoicing, formantShift, formantSpread, pitchGlide, transitionTime, vowelFocus, singersFormant, nasalCoupling, nasalPlace, attack, decay, sustain, release, outputGain, stereoWidth); fx 16 x 44 (`.fx-knobs`, effects tab: chorusRate, chorusDepth, chorusMix, delayTime, delayFeedback, delayMix, reverbSize, reverbDamp, reverbPredelay, reverbMod, reverbShimmer, reverbMix, eqLowGain, eqMidGain, eqMidFreq, eqHighGain); sm 4 x 38 (`.knob.knob-sm`: consonantAttack, consonantHold, consonantDecay, consonantTransition in `#consonant-env-controls`). Bound by js/main.js bindKnobs (1020) and updateKnobVisual (1111).
   - **Hit elements.** `.knob` on all three, `position: relative`, border-box everywhere (GrainScatter `*` rule line 73, TextureForge css line 69, Formant line 79), so deleting the 2 px knob border changes no box size. The module sets `pointer-events: none` on the scale SVG, so its overhang adds no hit area.

3. **One structure per hit element (C1 A-lift + inset).**
   - The hit `.knob` keeps its size, position, border-radius, cursor, data-param and every handler. It does NOT get the fluted-dial class.
   - Its old children are replaced by:
     - the body `<div class="fluted-dial"><div class="fluted-dial-cap"></div><div class="fluted-dial-pointer"><div class="fluted-dial-index"></div></div></div>`;
     - then the class scale as the LAST child: the verbatim output of `node modules/ui/fluted-dial/tools/dial-scale.js --size <drawn> --r <r>` for that class (one line, as generated).
   - **CSS twins** (placement B inset):
     - GrainScatter: `.knob > .fluted-dial { position: absolute; inset: 4px; }`.
     - TextureForge: `.knob > .fluted-dial { position: absolute; inset: 0; }` (all three classes draw at their hit size).
     - Formant: `.knob > .fluted-dial { position: absolute; inset: 4px; }` (main and sm both inset 4) plus `.fx-knobs .knob > .fluted-dial { inset: 3px; }` (0,3,0 beats 0,2,0 regardless of order).
   - No transition on the body: none of the pages had a knob lift or transition.
   - The TextureForge on-dial entry field (`input.knob-value-input.on-dial`, absolute, z-index 2, appended into `.knob` by attachValueEntry while editing grainSize / grainDensity / outputGain) lands after the scale and stays on top. attachValueEntry's `valueEl.classList.contains('knob')` test still holds because the hit keeps the `knob` class.

4. **Rotation sites (D-02).** Write `--fd-rot` with `style.setProperty('--fd-rot', <angle> + 'deg')` on the hit `.knob`; the module reads it on `.fluted-dial-pointer` (fallback 0deg) and it inherits.
   - **GrainScatter** app.js setupKnob 257-270: delete line 259 (`const indicator = ...`); the guard at 261 becomes `if (!knobEl) return;`; line 269 becomes `knobEl.style.setProperty('--fd-rot', angle + 'deg');` (the file's single quotes). The sweep constants at 147-148 become `ANGLE_MIN = -135` / `ANGLE_MAX = 135`, with one comment line above them: `// v3.6.1: -135..+135, the printed scale of the fluted dial (was -140..+140)`. ANGLE_RANGE stays derived; the constants have no other reader.
   - **TextureForge** src/app.js setupKnob 268-280: delete line 272 (`const indicator = ...`); line 279 becomes `knobEl.style.setProperty('--fd-rot', `${angle}deg`);` (template literal as at HEAD). ANGLE_MIN / ANGLE_RANGE (61-62) are already -135 / 270. Then rebuild the bundle (decision 10).
   - **Formant** main.js updateKnobVisual 1111-1128: the lookup at 1117 becomes `const knob = wrap.querySelector('.knob');` and its `if` block writes `knob.style.setProperty('--fd-rot', `${angle}deg`);`. The angle expression `-135 + norm * 270` at 1116 and the readout code stay byte-identical.
   - **Angle laws for the probe.** TextureForge and Formant: `same` (after = before). GrainScatter: `remap280`, after = -135 + 270 x (before + 140) / 280, so the index lands on the printed end dots (Open question 1).

5. **Sizing rule (D-03, D-09, D-11), the C1 / B2 rule.**
   - For each dial, fit = the largest 2 px ladder size (down from the hit size, floor 20) at which all its house dots clear every obstacle by >= 1.0 px and the scale SVG box stays inside the nearest scroll area.
     - Obstacles: text, title rules, borders (computed on the unclipped rect, then clipped to the scroll ancestors: the B2 fix), panels, controls, canvases, absolutely positioned painted ::before / ::after boxes, the UA focus rings of every Tab-focusable control near a dial (Tab walk, scroll positions restored per element, rings clipped to their overflow ancestors), and neighbour dials' bodies and dots at their class size (two passes; converged in one).
     - Excluded: floating layers (absolute or fixed, z-index >= 10: settings popovers, GrainScatter `#custom-popover`, TextureForge `#file-size-overlay` and `canvas#cursor-overlay`) and the Formant `img.botanical-overlay` backdrop (Open question 5).
     - Coverage: en / fr / zh-Hans; rest + every i18n state applied cumulatively + the extra states; Tab-walk focus views; Formant `.right-col` scroll stops 0 / 0.33 / 0.67 / 1 (max 358 px), with a focus walk at each stop.
   - Class size = the minimum fit over the class. The one-off rule (> 4 px below the class's next-tightest dial -> D-09 omit) did not fire.
   - Radius = round(1.2 s) / 2; dots and radii are the generator defaults: 7 dots; 2 / 1.2 at 40-49 px; 1.6 / 1.0 at 30-39 px.
   - Facing dots: the closest pairs are Formant 6.6 px (glottalRd dot 5 <-> breathiness dot 1), GrainScatter 10.6 px (core row, grain_size dot 5 <-> grain_adapt dot 1), TextureForge 15.3 px. None is under 3 px, so the 3 px preference does not bind.
   - **GrainScatter sits exactly at 1.0 px (analytic):** the `.knob-name` caption box ends 3 px above the 48 px hit (margin-bottom 3), and at 40 px the top dot's edge is 26 px above the centre. If the real-circle after-probe reads below 1.0, the C6 step-down applies: 38 / r 23 / 1.6-1.0, inset 5, 2.4 px.

6. **Palette (D-05, D-10).** At the end of the first `:root` block, add a one-line comment plus tokens. All ink tokens are #3C2F2F; no dial sits on a dark panel (GrainScatter `.group` rgba(255,248,220,0.2) over the paper gradient; TextureForge paper body image; Formant paper, the bottom-row paper gradient and the `.fx-section` tint), so the dots stay brown ink.
   - Comment: `/* v<new> fluted-dial tokens (modules/ui/fluted-dial); --fd-turn 0s: the old indicator had no transition; index and dots in brown ink */`.
   - **GrainScatter** (`:root` 38-~70, same token names as O-Orbit): `--fd-flute-a: var(--knob-segment-2); --fd-flute-b: var(--knob-ring); --fd-rim: var(--knob-divider); --fd-cap-hi: var(--knob-core); --fd-cap: var(--knob-segment-1); --fd-ink: var(--ink); --fd-turn: 0s;`
   - **TextureForge** (ouaricon-naturalist.css `:root` 25-64; same colours as GrainScatter): `--fd-flute-a: var(--knob-wheat-b); --fd-flute-b: var(--amber-light); --fd-rim: var(--knob-border); --fd-cap-hi: var(--knob-cream); --fd-cap: var(--knob-wheat-a); --fd-ink: var(--text-primary); --fd-turn: 0s;`
   - **Formant** (`:root` 37-77): `--fd-flute-a: var(--seed-c); --fd-flute-b: var(--seed-b); --fd-rim: var(--walnut); --fd-cap-hi: var(--paper); --fd-cap: var(--seed-c); --fd-ink: var(--ink); --fd-turn: 0s;` (the old cap was a paper -> seed-c radial; seed-b #B89B74 is the module's own dark flute within 4 levels).
   - Tokens that lose their last consumer stay untouched (GrainScatter `--knob-pointer`, TextureForge `--knob-indicator`; C1 rule).
   - GrainScatter and TextureForge drew their pointer in ochre #8B6914; D-10 makes the index brown ink (Open question 6).

7. **Specials.**
   - **Hover / press (D-04).** No knob hover, press, focus or transition rule exists on any of the three pages (grep of `knob[a-z-]*:(hover|active|focus)` finds only Formant `.knob:active { cursor: grabbing; }`, which is cursor-only and stays). No lift is added (B1 / D1 / B2 precedent; Open question 2). The knobs are not focusable.
   - **Bipolar / stepped.** No dial has a centre mark or pips (TextureForge has no bipolar dial; GrainScatter pitch_transpose / pitch_fine and Formant formantShift / eq gains are bipolar ranges without a mark). D-07 / D-08 do not apply: full scales.
   - **Dimmed states.** GrainScatter `.pitch-gated.dimmed` (pitch_range) and the spatial gate (inline opacity 0.25 + pointer-events none on the 10 `#spatial-group .knob-container`) and Formant `.consonant-env-controls.hidden` (opacity 0.25) dim the new dials, scale included, exactly as they dimmed the old ones. The probe treats them as dimmed controls, not backdrops, and asserts opacity parity.
   - **Omits.** None.

8. **Rings around a dial's own anchor.** None exist (no knob focus ring, no hover-help outline on a knob). The only ring that limits a size is a neighbour's: the UA focus ring of Formant `select#delayModeSelect` limits delayMix (decision 5 table). It is not changed.

9. **Stale prose is reworded, never left naming removed parts.** Comments say "fluted dial" / "modules/ui/fluted-dial" and never name the stylesheet file in index.html (the link gate counts it). CMake comment lines carry no parentheses.
   - GrainScatter index.html 54 `/* Knob: botanical seed cross-section (aesthetic "Control Colors") */` -> `/* Knob palette (aesthetic "Control Colors"); feeds the fluted-dial tokens since v3.6.1 */`.
   - TextureForge ouaricon-naturalist.css 22 `seed cross-section knobs` -> `fluted dials (modules/ui/fluted-dial)`; the on-dial comment above `.knob-value-input.on-dial` (`... on a paper chip so it reads over the wheat segments`) -> `... so it reads over the dial's flutes`. The css 403-409 narrative of a past check-ui-labels run ("their knobs, their indicators") is history and stays.
   - TextureForge tests/ui_tip_render_check.js 354-361 (decision 13).
   - Formant index.html 50 `--seed-a: #C4A882; /* knob seed ring, tooltip title */` -> comment `/* tooltip title */`. The WR-19 comments live inside the deleted indicator rules and go with them.

10. **Wiring (each file in its own shape; line numbers at HEAD).** See the facts table.
    - CMake: after the EBGaramond-Bold.woff2 SOURCES line of the single UI target, add `        # v<new>: the shared fluted dial stylesheet, module ui/fluted-dial, symbol fluteddial_css` and `        ${CMAKE_SOURCE_DIR}/modules/ui/fluted-dial/css/fluted-dial.css`.
    - getResource: a blank line, a one-line comment `// v<new>: shared fluted dial stylesheet (modules/ui/fluted-dial); juce_add_binary_data drops the hyphen: fluteddial_css.`, then a copy of that editor's own `/css/eb-garamond.css` branch with the url `/css/fluted-dial.css` and the symbols `BinaryData::fluteddial_css` / `BinaryData::fluteddial_cssSize` (mime `text/css; charset=utf-8`). It goes after the EBGaramond-Bold branch and before the `Resource not found` Logger line, never before `return std::nullopt;` alone.
    - Link: a copy of the eb-garamond `<link>` line with `eb-garamond.css` -> `fluted-dial.css`, directly after it, before the page's own `<style>` (GrainScatter, Formant) or ouaricon-naturalist.css (TextureForge), so page rules win at equal specificity.
    - scripts/serve-ui.js pairs the CMake SOURCE with the getResource `url ==` literal, so check-ui-labels and every serve-ui gate serve the stylesheet with no test change.
    - **TextureForge bundle.** After editing src/app.js run `npm --prefix plugins/O-TextureForge/Source/ui run build` (webpack 5.105.2, node v24, production). Planning proved a rebuild of HEAD reproduces the tracked `app.bundle.js` (225,873 bytes) and `app.bundle.js.LICENSE.txt` byte for byte when node_modules is a real directory (a symlinked node_modules changes the module ids). C2 re-proves it in place. If the LICENSE file changes, it joins OWN and is recorded. Never `npm install` / `npm ci` (no package install exists in this plan); if `Source/ui/node_modules/.bin/webpack` is missing, restore TextureForge and skip it as not converted.

11. **STATUS edits (D-06; "version only, other fields byte-exact").** Each commit's STATUS numstat is `1 1`.
    - GrainScatter line 7 `- **version:** 3.6.0` -> `- **version:** 3.6.1` (no frontmatter; `- **last_updated:** 2026-11-04` and every other line stay).
    - TextureForge line 2 `version: 1.9.0` -> `version: 1.9.1` (last_updated 2026-12-05 stays).
    - Formant line 6 `version: 1.34.4` -> `version: 1.34.5` (last_updated 2026-11-26 stays).

12. **No module change.** HEAD carries fluted-dial 1.2.0; the dial-scale selftest passes; no omit, no centre-less scale and no stylesheet rule is needed. If a module change becomes unavoidable, it goes in its own `modules/ui/fluted-dial` commit FIRST (minor bump, default output byte-identical, selftest extended, additive pixel-neutral CSS only), reported and never folded into a plugin commit. If HEAD gains a fluted-dial css / tools commit before execution, generate every scale with the tool at HEAD.

13. **Tests needing updates: one.**
    - **TextureForge tests/ui_tip_render_check.js 354-361.** Its `[0] js/app.bundle.js ran` liveness probe reads the removed indicator's inline transform. Re-point it to `document.querySelector('.knob[data-param="energy"]')`'s `style.getPropertyValue('--fd-rot')`, test it with `/deg$/`, and reword the comment (354-356) and the message to name the energy dial's JS-written --fd-rot. It stays one `check(...)`, so the PASS count stays 637. Its NC-1 and every other check touch `.knob[data-param]` and `.knob-row` only.
    - **No other test changes.** GrainScatter's tip check hovers `.knob[data-param=...]` with `.knob-container` and reads `#spatial-group .knob-container` inertness; Formant's hovers and drags `.knob-wrap[data-param=...]`. Neither reads a knob child. All three build their trees through serve-ui buildRoot (no hand-built tree, so no stylesheet copy is needed).
    - check-ui-labels uses serve-ui. check-ui-canon is report-only and lists the knob write sites as differing by design.
    - Only i18n-states.json files are read; none is edited.

14. **Out of scope: module-drawn knobs (named) and the leak proof.**
    - **O-Formant:** the tuning tab's A4 REF knob `.ref-knob#ref-pitch-knob` (+ `.ref-knob-indicator#ref-pitch-indicator`, `.ref-knob-container`, `.ref-knob-label`, `.ref-knob-value`), built by the tracked local fork `js/tuning-panel.js` (184-190, write site ~1036-1040; 392 diff lines from modules/tuning/scala-tuning-engine) and styled at index.html 1114-1118. It belongs to batch M (261211-cp0). No effects unit is linked (CMake: `ouaricon_add_module(O-Formant note-expression)` only).
    - **O-GrainScatter, O-TextureForge:** none. CMake links only grain-engine (+ pitch-collections on GrainScatter); no tuning panel, no analog-eq-unit / compressor-unit / reverb-unit in CMake or markup.
    - **Proof that nothing leaks onto the REF knob.**
      - Every new or edited selector needs a class token the REF knob never carries: `knob` (whole token; `ref-knob` is a different token), `fx-knobs`, `knob-sm` or `fluted-dial*`.
      - Whole-token count of `knob|knob-wrap|knob-sm|fx-knobs` as a class or selector, plus any `fluted-dial`, in js/tuning-panel.js: 0 at HEAD (the six `knob` hits there are JS identifiers and comment words).
      - No `[class*=` selector exists in Formant's index.html or js/.
      - The --fd-* tokens on :root are read only by `.fluted-dial*` rules.
      - index.html `ref-knob` occurrences stay 6 and lines 1114-1118 stay byte-identical; js/tuning-panel.js stays byte-identical and never enters the commit.
      - The after-probe asserts that `#ref-pitch-knob`'s rect, computed transform, background and border equal the before values in the tuning-tab state (i18n state 3), in all three languages.

15. **Concurrency.**
    - HEAD moves during this run (siblings commit). Read PLUGINS.md, the registry and module.yaml at execution; the commit recipe rebuilds those three blobs from the HEAD of that moment plus only this plugin's lines.
    - Builds wait on the exact-process waiter `while pgrep -x ninja >/dev/null || pgrep -x cmake >/dev/null; do sleep 10; done`. Never `pgrep -f`.
    - O-Formant may be touched by M (cp0) for its tuning panel: Formant runs last and its C1 re-applies decision 0.

16. **Commit recipe (9ix / 9iy recipe, proven in this batch).**
    - Re-check `git branch --show-current` and `git status --short` immediately before each commit; print both.
    - `coy-shared.js <P> <new> TODAY --worktree` runs immediately before the commit. It is idempotent: it sets the PLUGINS.md version and date cells, appends the used_by rows at the end of the fluted-dial blocks, and bumps the worktree registry header only if it still equals HEAD's.
    - A temp GIT_INDEX_FILE gets `git read-tree OLD`, then `git update-index --add -- <OWN files>`. Never `git add -A`, never `commit -a`, never a directory path (so `adaptive-grain-length/nielsen-dafx26.txt` can never join).
    - PLUGINS.md / registry / module.yaml blobs come from `git show OLD:<path>` plus this plugin's lines (`--blob`), via `hash-object -w` + `update-index --cacheinfo`. Foreign rows (O-AmbiComp, registry @198/457/525/663/732, siblings' used_by rows) never enter.
    - The exact file list must be OWN + 3: GrainScatter 9, TextureForge 12 (13 if the LICENSE file changed), Formant 9.
    - SAF guard (kept from C1, harmless here): abort on any path at or under `plugins/O-Orbit/libs/SAF`; the gitlink must be b6fe188288ecd59fef9e46bf6bfe3ed57f0ee9af in OLD and NEW.
    - `commit-tree`, then `git update-ref refs/heads/main NEW OLD`. If HEAD moved, rerun from the top.
    - Then `git reset -q -- <own + shared>`, skipping any foreign-staged path.
    - **Post-commit assertion (B2).** `git diff -U0 HEAD -- PLUGINS.md modules/registry.yaml modules/ui/fluted-dial/module.yaml` contains no `+` / `-` line naming this plugin; the registry hunk count equals the foreign count recorded just before the commit.
    - Never run scripts/regen-registry-used-by.sh. No tag, no push. PLAN / SUMMARY / STATE are not committed; the coordinator commits them.

Planning-time measurement.
- **Probe.** `/private/tmp/claude-501/s/966688690358/scratchpad/coy-plan/c2-size.js <P>` (from 9iz-plan/b2-size.js + 0wi-plan/c1-size.js, with focus-ring bands clipped to overflow ancestors and scroll positions restored during the Tab walk). Outputs: `size-<P>.json`, `size-<P>-nofocus.json` (Formant), `size-<P>-nowm.json` (watermark exclusion off), `formant-*.log`, `bg.js` (panel colour behind each dial).
- **Coverage.** serve-ui tree at the editor frame; en / fr / zh-Hans: GrainScatter 21 views at 900x800 (3 i18n states + spatial hint hidden / shown), TextureForge 42 views at 900x600 (11 i18n states + umap progress shown), Formant 171 views at 800x600 (16 i18n states + effects again, back to synth, consonant env hidden; four `.right-col` scroll stops with focus walks).
- Dots were computed analytically from each hit centre. The executor's real-circle after-probe is authoritative.

| # | Plugin | Version | Frame | Class: selector, count, hit px | Limiter at hit -> at drawn | Drawn / r / dots (big-small) / SVG W / inset | Omits |
|---|---|---|---|---|---|---|---|
| 1 | O-GrainScatter | 3.6.0 -> 3.6.1 | 900x800 fixed, no scroller | `.knob[data-param]` 34 x 48 (12 core-group, 12 pitch / rhythm, 10 spatial), static | top dot -> `.knob-name` caption box above every dial: -4.5 px at 48 -> **1.0 px at 40** (42 reads 0.0) | 40 / 24 / 7 (2-1.2) / 54 / 4 | none |
| 2 | O-TextureForge | 1.9.0 -> 1.9.1 | 900x600 fixed, no scroller | main `.knob` 6 x 44 | **4.3 px at 44**: dot 1 -> the right-aligned `.knob-label` to its left | 44 / 26.5 / 7 (2-1.2) / 60 / 0 | none |
| 2 | | | | mini `.knob.mini` 3 x 30 | **2.0 px at 30**: dot 5 -> its `.knob-value` to the right | 30 / 18 / 7 (1.6-1.0) / 42 / 0 | none |
| 2 | | | | small `.knob.small` 8 x 38 | **2.4 px at 38**: position dot 3 -> `.bottom-strip` top border | 38 / 23 / 7 (1.6-1.0) / 52 / 0 | none |
| 3 | O-Formant | 1.34.4 -> 1.34.5 | 800x600 fixed; `.right-col` scrolls 358 px; `.tab-content` overflow hidden | main `.knob` 25 x 55 (synth tab + bottom row) | top dot -> the `.param-group` h3 title (glottalRd under "Glottal Source"): -3.7 px at 55 -> **1.5 px at 47** (49 reads 0.0); formantShift under the Topology segmented control fits 47 with its buttons' focus rings | 47 / 28 / 7 (2-1.2) / 62 / 4 | none |
| 3 | | | | fx `.fx-knobs .knob` 16 x 44 (effects tab) | delayMix dot 5 -> UA focus ring of `select#delayModeSelect`: -2.7 px at 44 -> **1.0 px at 38**; the other 15 fit 42 (dot 3 -> `.fx-header`), so the outlier is exactly 4 px below and D-09 does not fire (Open question 3) | 38 / 23 / 7 (1.6-1.0) / 52 / 3 | none |
| 3 | | | | sm `.knob.knob-sm` 4 x 38 (`#consonant-env-controls`, also measured hidden at 0.25) | dot 3 -> the `.knob-value` readout above: -3.6 px at 38 -> **1.4 px at 30** (32 reads 0.4; consonantAttack alone fits 32) | 30 / 18 / 7 (1.6-1.0) / 42 / 4 | none |

Further measured facts:
- Formant SVG boxes stay >= 6.8 px inside the `.right-col` scroll area at every stop, and every dot is >= 6.8 px inside the `.tab-content` / `.right-col` clips, so no scroll metric can change. `#effects-tab` is `overflow-y: auto` but does not overflow at 800x600.
- With watermark exclusion off, GrainScatter is unchanged (its dimmed pitch-tool chips are not limiters). Formant's `img.botanical-overlay` (opacity 0.35, pointer-events none, z-index 0) lies under spectralTilt and the consonant env dials; counted, it would make them D-09 cases with up to 6 dots dropped (Open question 5).

Per-plugin facts for the config (line numbers at HEAD a4f52247):

| Plugin | UI root; files | CMake version line; UI target; EBG-Bold SOURCES line | getResource shape; EBG-Bold branch (insert after); not-found line | Link anchor (new line right after it) | CHANGELOG first heading (sep); AU |
|---|---|---|---|---|---|
| O-GrainScatter | Source/ui/public; index.html (inline CSS), js/app.js | `    VERSION 3.6.0` (11); OuariconGrainScatter_UIResources (61); 73, `)` 74 | braceless JUCE-spaced: `if (url == "...")` / `return juce::WebBrowserComponent::Resource {` / `makeVector (BinaryData::x, BinaryData::xSize),` / `juce::String ("text/css; charset=utf-8") };` (as eb-garamond.css 492-495); EBG-Bold 507-510; Logger 512 | 26 `    <link rel="stylesheet" href="css/eb-garamond.css">` | line 3 `## [3.6.0] - 2026-11-04` (sep ` - `); O-GrainScatter-dev (aufx OuGS); an unsuffixed release bundle is also installed and gets swept by build-and-install.sh |
| O-TextureForge | Source/ui/public; index.html, css/ouaricon-naturalist.css, js/app.bundle.js (built from Source/ui/src/app.js) | `    VERSION 1.9.0` (30); OuariconTextureForge_UIResources (97; bundle at 100); 123, `)` 124 | Allman no-space: `{` / `return juce::WebBrowserComponent::Resource{` / `makeVector(BinaryData::x, BinaryData::xSize),` / `juce::String("text/css; charset=utf-8")};` / `}` (as 510-515); EBG-Bold 531-536; Logger 538 | 27 `    <link rel="stylesheet" href="/css/eb-garamond.css" />` (absolute, self-closing; naturalist css at 28 follows) | line 3 `## [1.9.0] — 2026-12-05` (sep ` — `); O-TextureForge-dev (aumu OuTF) |
| O-Formant | Source/ui/public; index.html (inline CSS), js/main.js | `    VERSION 1.34.4` (13); O-Formant_UIResources (51); 65, `)` 66 | Allman JUCE-spaced: `{` / `return juce::WebBrowserComponent::Resource {` / `makeVector (BinaryData::x, BinaryData::xSize),` / `juce::String ("text/css; charset=utf-8") };` / `}` (as 1002-1007); EBG-Bold 1023-1028; Logger 1030 | 29 `<link rel="stylesheet" href="css/eb-garamond.css">` (no indent; `<style>` at 30) | line 5 `## [1.34.4] — 2026-11-26` (after a 2-line intro; sep ` — `); O-Formant-dev (aumu OuFm) |

CSS sites (deleted rules go with their own comments and one adjacent blank line; kept declarations stay byte-identical):
- **O-GrainScatter index.html:**
  - `.knob` 212-247: keep width, height, border-radius, position and cursor; delete border, background (radial + conic + radial) and box-shadow.
  - `.knob-indicator` 248-260: deleted.
  - Twin after `.knob`, with a comment of at most 2 lines: `v3.6.1 fluted dial (modules/ui/fluted-dial), placement B: drawn 40 px at the same centre inside the unchanged 48 px hit box; only .fluted-dial-pointer turns, via --fd-rot set in setupKnob`.
- **O-TextureForge css/ouaricon-naturalist.css:**
  - `.knob` 605-642: keep width, height, border-radius, position and cursor; delete border, background and box-shadow.
  - `.knob .knob-indicator` 644-656, `.knob.small .knob-indicator` 663-667 and `.knob.mini .knob-indicator` 677-683: deleted.
  - `.knob.small` 658-661 and `.knob.mini` (with its `v1.8.0` comment) stay.
  - Twin after `.knob`, comment: `v1.9.1 fluted dial (modules/ui/fluted-dial): every class draws at its full hit size (44 / 38 / 30); only .fluted-dial-pointer turns, via --fd-rot set in setupKnob`.
- **O-Formant index.html:**
  - `.fx-knobs .knob-indicator` 208-212 and `.fx-knobs .knob-center` 213-215: deleted; `.fx-knobs .knob` 205-207 stays and the fx twin follows it.
  - `.knob` 748-767: keep width/height, border-radius, position and cursor; delete background (conic), border and box-shadow.
  - `.knob:active { cursor: grabbing; }` 768 stays; the base twin follows it.
  - `.knob-indicator` 769-780 and `.knob-center` 781-790: deleted.
  - `.knob-sm .knob-indicator` 950-954: deleted; `.knob.knob-sm` 947-949 stays (no sm twin: inset 4 equals the base).
  - Twin comment (base): `v1.34.5 fluted dial (modules/ui/fluted-dial), placement B: drawn 47 px in the 55 px hit box and 30 px in the 38 px knob-sm hit box, both inset 4; only .fluted-dial-pointer turns, via --fd-rot set in updateKnobVisual`. fx twin comment: `effects tab: 38 px in the 44 px hit box`.
  - `.ref-knob*` 1114-1118 untouched.

Interaction dials and stub ids for the probe (host values via `window.__stubStates.sliders.get(id)`, else import getSliderState from the page's `/js/juce/index.js` (C1 stubImport); TextureForge also exposes `window.getSliderState`):
- **O-GrainScatter:** grain_size (core), probability. Drag: mousedown on `.knob` + document mousemove. Entry: double-click on the knob opens the `[data-value]` readout field. Alt-click: capture mousedown on `.knob-container`. No wheel, no keyboard. Gated dials (pitch_range, the spatial ten) are dimmed with pointer-events none: measured, not driven.
- **O-TextureForge:** energy (main), weightEnergy (mini), grainSize (small; its entry field opens ON the dial inside `.knob`). Drag: mousedown. Alt-click on the parent. No wheel, no keyboard.
- **O-Formant:** glottalRd (main; `scrollIntoView({block: 'center'})` in `.right-col` in both runs), outputGain (main, bottom row), chorusRate (fx, effects tab), consonantAttack (sm). Drag: pointerdown with setPointerCapture on `.knob`. Entry: double-click on the knob or readout. Alt-click: capture pointerdown on the wrap. No wheel.

States shot as PNG (every state is still measured):
- GrainScatter: rest; pitch gate closed (i18n state 2).
- TextureForge: rest; umap progress shown.
- Formant: synth rest at `.right-col` scrollTop 0 and max; effects tab; tuning tab (REF knob parity); consonant env hidden.

Gate baselines at HEAD a4f52247 on the unmodified tree, each run three times with identical results (`coy-plan/base/baselines.txt`). Re-run in each cycle's C2.

| Gate | O-GrainScatter | O-TextureForge | O-Formant |
|---|---|---|---|
| check-ui-labels: exit, PASS matches (`grep -o PASS \| wc -l`), last line | 0, 172, `== ALL CHECKS PASSED ==` | 0, 508, same | 0, 718, same |
| tests/ui_tip_render_check.js (the only `tests/ui_*`) | exit 0, `== ALL CHECKS PASSED ==   (1366 passed)`, 0 FAIL lines | exit 0, 637 PASS matches, `== ALL CHECKS PASSED ==`, 0 FAIL lines | exit 0, `== ALL CHECKS PASSED ==   (1794 passed)`, 0 FAIL lines |

- `node scripts/check-i18n.js --strict-v2`: exit 0, `ALL CHECKS PASS — 51 localized plugin(s)`.
- `node modules/ui/fluted-dial/tools/dial-scale.js --selftest`: exit 0.
- **Pre-existing failures: none.** No gate printed a FAIL line in any of the nine plugin runs.
- Installed binaries carry 0 `fluted-dial-pointer` at HEAD; auval lists all three `-dev` AUs (and the GrainScatter release AU).
- Registry header `version: 1.5.38` (HEAD = worktree); module.yaml used_by holds 37 rows ending with O-Granulator.

Open questions (non-blocking; the recommended option is what this plan executes, and each is reported in the SUMMARY):
1. **GrainScatter sweep.** Its indicator swept 280 degrees (-140..+140); the printed scale spans 270. Recommended: re-map the constants to -135..+135 so the index lands on the end dots (C1 Tremolo / Bass precedent). Alternative: keep 280, leaving the index 5 degrees past the end dots at minimum and maximum.
2. **No hover lift.** None of the three pages had one. Recommended: add none, so the pages stay pixel-identical on hover (B1 / D1 / B2 precedent). Alternative: the suite's body-only 1.05 lift.
3. **Formant fx at 38.** delayMix is limited by the UA focus ring of the Mode select beside it (shown only while that select has keyboard focus) and fits 38; the other 15 fit 42. The gap is exactly 4 px, so D-09 (> 4 px) does not fire and the class takes 38 (D-11). Alternatives: fx 42 with delayMix dropping dot 5 (D-09 stretched to = 4 px); or fx 42 accepting the ring over dot 5 while the select is focused.
4. **GrainScatter 40 at exactly 1.0 px.** If the real-circle after-probe reads below 1.0, the class steps to 38 (2.4 px). Alternative: none; 42 would touch the captions.
5. **Formant `img.botanical-overlay`.** Recommended: treat it as backdrop (decoration under the controls; C1 Bitrot specimen precedent). Counted, spectralTilt and the consonant env dials would become D-09 cases with most dots dropped.
6. **Index colour.** GrainScatter and TextureForge drew an ochre (#8B6914) pointer; D-10 makes it brown ink. Recommended: D-10 as written. Alternative: `--fd-ink: var(--knob-pointer)` / `var(--knob-indicator)` (ochre index, brown dots).
7. **TextureForge bundle.** Recommended: rebuild with the repo's own webpack (reproducible at HEAD). Alternative: hand-patch the minified bundle (rejected: it would diverge from src/app.js).
8. **TextureForge full size.** All three classes clear at their hit size, so the dials draw 44 / 38 / 30 and the scales overhang the old knob edge by 8 / 7 / 6 px. Alternative: shrink for visual parity with the other C plugins (not required by D-03).
9. **Formant and batch M.** M converts the local tuning-panel REF knob and may bump O-Formant concurrently. Recommended: Formant last, decision 0 at its C1 and again right before its commit.

Purpose: one dial across the suite, delivered by the module. C2 finishes the conic seed-knob family.
Output:
- Three patch releases, each built, installed and committed one by one.
- Before/after renders and probe JSON per plugin in `plugins/<P>/.planning/improvements/261210-fluted-dial/` (untracked).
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
- **C1 PLAN** `.planning/quick/261211-0wi-fluted-dial-rollout-c1-conic-knobs/261211-0wi-PLAN.md`, Task 1 action steps 1a-1g and 2 (tooling and cycle). This plan mirrors them. C1 SUMMARY deviations: `CFG.stubImport`, multi-stop scroll, hover re-centre.
- **A3 / A4 additions:** the same-session pixel pair (`9ix-pair.js` / `9iy-pair.js`) and the A4 notes on comment rules (no comment names the stylesheet file; no `)` in CMake comments).
- **Tooling to copy and adapt:**
  - A4 (latest executed) in `/private/tmp/claude-501/s/966688690358/scratchpad/9iy/`: 9iy-probe.js, 9iy-pair.js, 9iy-convert.js, 9iy-edit.js, 9iy-shared.js, 9iy-commit.sh, 9iy-build.sh, 9iy-changelog.js, mkmsg.sh.
  - C1 static-markup converter in `/private/tmp/claude-501/s/966688690358/scratchpad/0wi/`: 0wi-edit.js, 0wi-probe.js, 0wi-config.json.
  - This plan's size probe and outputs in `/private/tmp/claude-501/s/966688690358/scratchpad/coy-plan/`: c2-size.js, size-<P>*.json, base/.
  - If the scratch tree is gone after a reboot, rebuild from the C1 PLAN's descriptions.
- **scripts/serve-ui.js exports:** buildRoot, serve, readEditorSize, resolvePlaywright, resolveUiRoot.
- **Large pages:** grep for the line numbers in the objective tables and Read with offset/limit. Never Read a whole index.html over 1500 lines (Formant 1794), never print app.bundle.js (one 225 kB line).
</context>

<tasks>

<task type="tracer">
  <name>Task 1: Tracer - C2 scratch tooling, then O-GrainScatter 3.6.1 end to end (baseline, probe, size, convert, gates, build, install, commit)</name>
  <files>plugins/O-GrainScatter/CMakeLists.txt, plugins/O-GrainScatter/Source/PluginEditor.cpp, plugins/O-GrainScatter/Source/ui/public/index.html, plugins/O-GrainScatter/Source/ui/public/js/app.js, plugins/O-GrainScatter/CHANGELOG.md, plugins/O-GrainScatter/.planning/STATUS.md, PLUGINS.md, modules/registry.yaml, modules/ui/fluted-dial/module.yaml</files>
  <precondition>Halt if any of these fails; it means another session holds these paths:
- `git branch --show-current` prints main.
- `git status --short -- plugins/O-GrainScatter plugins/O-TextureForge plugins/O-Formant modules/ui/fluted-dial/css modules/ui/fluted-dial/tools` prints only `?? plugins/O-GrainScatter/.planning/improvements/adaptive-grain-length/nielsen-dafx26.txt` (as at planning, HEAD a4f52247). PLUGINS.md, the registry and module.yaml may carry siblings' uncommitted rows; that is expected.
- `git ls-tree HEAD plugins/O-Orbit/libs/SAF` shows b6fe188288ecd59fef9e46bf6bfe3ed57f0ee9af.</precondition>
  <action>
<!-- planner-discipline-allow: knob-indicator -->
<!-- planner-discipline-allow: class="knob-indicator" -->
<!-- planner-discipline-allow: .knob-indicator -->
<!-- planner-discipline-allow: conic-gradient -->
<!-- planner-discipline-allow: !indicator -->
<!-- planner-discipline-allow: indicator.style -->
<!-- planner-discipline-allow: ANGLE_MIN = -140 -->
<!-- planner-discipline-allow: ANGLE_MAX = 140 -->
<!-- planner-discipline-allow: > .fluted-dial { transform -->
This task implements D-01..D-06, D-10 and D-11 on the lead plugin and builds the tooling that Tasks 2 and 3 reuse unchanged. It is the tracer: module CSS -> CMake embed -> resource provider -> page (A-lift + placement B) -> --fd-rot write -> gates -> build -> install -> commit, proven once on O-GrainScatter. `$SPX` = `/private/tmp/claude-501/s/966688690358/scratchpad/coy` (mkdir -p; never in the repo).

0. **Read and record** in `$SPX/notes.md`:
   - HEAD.
   - MODVER = the `version:` line of modules/ui/fluted-dial/module.yaml (1.2.0 at planning), and `git log --oneline -3 -- modules/ui/fluted-dial/css modules/ui/fluted-dial/tools` (843fbb81 at planning). Per planner decision 12, if a newer commit changed the default output or the stylesheet, generate every scale with the tool at HEAD.
   - `node modules/ui/fluted-dial/tools/dial-scale.js --selftest` passes.
   - REGVER = the registry header (1.5.38), and the list of foreign registry hunks; the foreign PLUGINS.md rows.
   - The SAF gitlink, as in the precondition.
   - `ls plugins/<P>/tests/ui_*.js` for all three (one file each: ui_tip_render_check.js).
   - TODAY = `date +%Y-%m-%d`.

1. **Tooling**, written ONCE in `$SPX` from the A4 scripts (9iy) plus the C1 static converter (0wi). Every script is parameterised by plugin name and terse: one line per check, failures capped at 10 lines.

   a. **`coy-config.json`**: one entry per plugin, holding the objective tables' values:
      - old/new version (new computed from HEAD at C1: patch + 1) and the CMake version line, the UI target, the getResource shape (juce-spaced braceless | allman-nospace | allman-spaced), the EBG-Bold branch text to anchor after, the eb-garamond.css branch to copy, the link anchor line;
      - the CHANGELOG separator and the AU name;
      - OWN, the exact plugin path list for the commit:
        - GrainScatter 6: CMakeLists.txt, Source/PluginEditor.cpp, Source/ui/public/index.html, Source/ui/public/js/app.js, CHANGELOG.md, .planning/STATUS.md;
        - TextureForge 9: CMakeLists.txt, Source/PluginEditor.cpp, Source/ui/public/index.html, Source/ui/public/css/ouaricon-naturalist.css, Source/ui/src/app.js, Source/ui/public/js/app.bundle.js, tests/ui_tip_render_check.js, CHANGELOG.md, .planning/STATUS.md (+ Source/ui/public/js/app.bundle.js.LICENSE.txt only if the rebuild changes it);
        - Formant 6: CMakeLists.txt, Source/PluginEditor.cpp, Source/ui/public/index.html, Source/ui/public/js/main.js, CHANGELOG.md, .planning/STATUS.md;
      - the hit selector (`.knob[data-param]`; Formant `.knob-wrap[data-param] > .knob`), the dial id rule (data-param of the hit, else of the wrap) and the family `indicator` (before angle = atan2(b, a) of the `.knob-indicator` computed transform; its translateX does not change a and b);
      - the classes (classifier, hit, drawn, r, big, small, dots, H, inset), Formant's fx id list, the expected dial count (34 / 17 / 45) and no omits;
      - the extra states, the floating and backdrop exclusions, the scroller with its stops (Formant `.right-col`, [0, 0.33, 0.67, 1]);
      - the angle law (`remap280` GrainScatter; `same` the others); the lift (null on all three);
      - the PNG states, the interaction dials with their stub ids and capabilities (entry target, alt, no wheel, no keys), the pair states;
      - Formant only: the REF-knob parity selector `#ref-pitch-knob` and its state (tuning tab).

   b. **`coy-probe.js <Plugin> size|before|after`** = 9iy-probe.js with the C1 static-markup family and the c2-size.js sizing:
      - load sequence verbatim (serve-ui buildRoot / readEditorSize / serve; `resolvePlaywright().chromium`, null -> exit 77, which is NOT a pass; viewport, networkidle, `document.fonts.ready`, `__setLanguage`, settles, mouse parked at (5,5); i18n states cumulative through `document.querySelector(sel).click()` / `eval` in page.evaluate; animations frozen before every measure);
      - **size mode:** the decision 5 rule exactly as c2-size.js runs it (two neighbour passes, focus-ring bands clipped and scroll-restored, scroll stops with a focus walk at each, B2 border fix, nearest-scroller SVG-box check). Write `sizes.json` = {classes: {name: {hit, drawn, r, big, small, dots, H, inset, worst, pair}}, omit: {}, d9: {}, touching: [...]};
      - **before / after modes:** PNGs of the config states in each language at deviceScaleFactor 1 and 4; a rect map keyed by DOM path of every element outside the hit subtrees plus every hit box, per state, language and scroll stop; scrollWidth / scrollHeight of documentElement and every auto / scroll element; each dial's computed opacity per state; Formant: the REF knob's rect, transform, background and border in the tuning-tab state;
      - **interaction** on each config dial, identical steps in both runs: scrollIntoView first where configured; drag (down at the hit centre, 40 px up in 8 moves, up); host setNormalisedValue 0, 0.25, 1 (300 ms waits); value entry (double-click where bound, type the readout number shown at n = 0.5, Enter; TextureForge grainSize types into the on-dial field); Alt-click. Record the normalised value, the readout text and the index angle each time;
      - **after mode also asserts**, writing `after-probe.json` with `pass` and every number:
        - rect delta <= 0.01 px for every recorded box in every state, language and scroll stop, and scroll metrics identical;
        - DOM counts of `.fluted-dial` and `svg.fluted-dial-scale` equal the config count;
        - each `.fluted-dial` centre equals its hit centre within 0.01 px and its width equals the class's drawn size within 0.01 px at rest;
        - each scale SVG is centred within 0.01 px and is a child of the hit, not of the body; each has the class's dot count, compared with the dial-scale output;
        - minimum dot clearance >= 1.0 px in every view, including focus views and neighbour dots (print the minimum and its pair);
        - interaction values and readouts equal the before run; `same` law: angles within 0.5 deg; `remap280`: after = -135 + 270 x (before + 140) / 280 within 0.5 deg; host angles -135 / -67.5 / +135 +/- 0.5;
        - dial opacities equal the before run in every state (GrainScatter gates, Formant consonant env);
        - hover and press over each interaction dial: every circle box sampled every rAF for 160 ms and once at 250 ms, max delta vs rest <= 0.01 px, and the `.fluted-dial` computed transform reads none throughout (no lift on these pages);
        - the hit `.knob` computed transform is none at rest and after every interaction (no body rotation);
        - colours: the computed `.fluted-dial-index` background and the first scale circle's fill equal rgb(60, 47, 47);
        - Formant: the REF knob's values equal the before run.
      - It saves `after-crop-<class>-4x.png` for one dial per class. Output folder: `plugins/<P>/.planning/improvements/261210-fluted-dial/` (untracked).

   c. **`coy-pair.js <Plugin>`** = 9iy-pair.js: the HEAD-blob root (own files under `Source/ui/public/` overwritten from `git show HEAD:`) and the worktree root served side by side in one browser; per language and pair state at 1x and 4x, the pixels differing OUTSIDE the dial masks (hit box + 10 px for the old shadow, plus the scale SVG box) must be 0. For TextureForge the HEAD root carries HEAD's bundle and stylesheet. Writes `pair-<state>-<lang>-4x.png` (before left).

   d. **`coy-convert.js <Plugin>`** (9iy-convert.js + 0wi-edit.js) reads the config and sizes.json. It builds every new file in memory, asserting an exact occurrence count for each anchor; any mismatch aborts with NOTHING written. Then it writes.
      - **CMakeLists.txt:** replace the version line; add the comment and module path after the EBG-Bold SOURCES line (decision 10).
      - **PluginEditor.cpp:** the decision 10 branch in the configured shape, directly after the EBG-Bold branch text (count 1).
      - **UI files**, each step asserting its count: the link line; the `:root` tokens (decision 6) before the closing `}` of the first `:root {` block; the CSS sites of the objective list (deletions, kept declarations, twins with their comments); the markup (each old child set becomes the body plus the class SCALE, scale last; the class chosen by the configured classifier, Formant fx by its id list); the write sites and constants (decision 4; every handler, readout, guard, gate and format call stays byte-identical); the stale comments (decision 9).
      - **Tests** (TextureForge only): the decision 13 edit, asserted on its anchor.
      - **STATUS.md:** the decision 11 edit, asserted to change exactly one line.
      - **After writing, assert:** the plugin's old-token counts are 0 (regexes in the verify blocks); the scale and body counts equal the dial count; exactly one `fluted-dial.css` in the page that links it; zero `> .fluted-dial { transform` rules; at least one `setProperty('--fd-rot'` write in the source JS.
      - TextureForge: the converter then runs the bundle build (decision 10) and asserts the bundle carries `--fd-rot` and no `knob-indicator`.

   e. **`coy-shared.js`** = 9iy-shared.js unchanged (PLUGINS.md version and date cells, registry header patch bump plus the used_by row at the end of the fluted-dial block, module.yaml used_by row; idempotent; `--worktree` and `--blob` modes). Never run scripts/regen-registry-used-by.sh.

   f. **`coy-commit.sh <Plugin> <msgfile> <new> <TODAY>`** = 9iy-commit.sh with OWN from coy-config.json and the exact expected file list = OWN + 3 (decision 16), including the post-commit assertion and the SAF guard.

   g. **`coy-build.sh <Plugin> <new>`** = 9iy-build.sh: the exact-process waiter, then `./scripts/build-and-install.sh <P>`; the marker check counts `fluted-dial-pointer` in both installed binaries (each >= 1); the AU version; `auval -a` lists `<P>-dev`; afterwards `git status --short -- plugins/<P>` may show only this item's files and the GrainScatter research text.

   h. **`$SPX/ledger.tsv`:** one line per plugin with plugin, verdict, drawn sizes, omits, min clearance + pair, gate counts before / after, pair result, and commit hash or reason. It is the SUMMARY's source if context runs short.

2. **Per-plugin cycle C(P).** Defined once here; Tasks 2 and 3 run it unchanged.
   - **C1.** Precondition: main; decision 0 for P (in-flight table rule). Back up `backups/<P>/v<old>/` with `.claude/skills/plugin-improve/assets/backup-template.sh <P> <old>`, then `scripts/verify-backup.sh <P> <old>`.
   - **C2.** Baselines on the unmodified tree, each long run in the background: check-ui-labels (exit, PASS matches, last line); `plugins/<P>/tests/ui_tip_render_check.js` (exit, PASS matches, summary line, every FAIL line); check-i18n --strict-v2 exit. Values must equal the objective table; if not, record the new value as the baseline and say so in the SUMMARY. TextureForge also: `npm --prefix plugins/O-TextureForge/Source/ui run build`, then `git diff --quiet -- plugins/O-TextureForge/Source/ui/public/js` must hold (intentionally the uncommitted tree against the index: in-place reproducibility; if it fails, restore the two files with `git restore` and skip TextureForge as not converted).
   - **C3.** `coy-probe.js <P> before`.
   - **C4.** `coy-probe.js <P> size`. Compare with the objective row. A different class size is allowed; the probe is authoritative. Use its values, record the difference, add it to the SUMMARY's open questions.
   - **C5.** `coy-convert.js <P>`.
   - **C6.** `coy-probe.js <P> after`, then `coy-pair.js <P>`.
     - If only the clearance assertion fails: step the offending class down 2 px (r and dots by decision 5), restore (`git restore -- plugins/<P>` on OWN paths only), then C5 and C6 again. At most two such steps.
     - Any other failure: fix it in the dial markup or CSS only, never in a caption, readout or layout box. If that cannot be done, restore the plugin's OWN paths, ledger it as not converted, and continue (ROLLOUT rule).
   - **C7.** Gates on the edited tree, all equal to C2 and never weakened: check-ui-labels, ui_tip_render_check, check-i18n --strict-v2, the dial-scale selftest. Also run `node scripts/check-ui-canon.js --plugin <P>` report-only and record that the knob write site differs from canon by design.
   - **C8.** Bookkeeping.
     - CHANGELOG entry `## [<new>]<sep><TODAY>` inserted before the first existing `## [` heading (9iy-changelog.js adapted):
       - bold line: "New dials. Looks only: no parameter, DSP, state or interaction change.";
       - `### Changed`: all N dials are now the suite's fluted dial from the shared fluted-dial module MODVER (fluted rim, smooth cap, brown ink index line, printed dot scale with larger dots at minimum, centre and maximum; the rim and cap stay still, only the index turns); what it replaces in the plugin's words (the seed cross-section knob and its ochre pointer / indicator bar; Formant also the centre cap); sizes (`drawn <sizes> px at the same centres inside the unchanged <hits> px click areas, so the printed scales clear <limiters>`, or `the dials draw at their full 44 / 38 / 30 px click areas`); the plugin-specific line (GrainScatter: the index now sweeps the printed -135..+135 scale instead of -140..+140; GrainScatter / TextureForge: the index is brown ink instead of ochre); "Captions, readouts and click areas do not move.";
       - `### Testing`: gate counts equal to <old>; renders at the editor frame 1x / 4x in en / fr / zh-Hans across the states and the same-session pixel pair (0 px outside the dials); minimum dot clearance and its pair; interaction equality with <old>.
     - The STATUS edit if convert did not make it, then `coy-shared.js <P> <new> <TODAY> --worktree`.
   - **C9.** `coy-build.sh <P> <new>` with run_in_background and log `$SPX/build-<P>.log`. Wait for the notification; every line must be PASS. Record any `Sweeping ALTERNATE-variant` warning.
   - **C10.** Commit message file:
     - Subject: `improve: <P> v<new> - fluted dials from the shared fluted-dial module (<what it replaces>; <sizes clause>[; <plugin clause>]; only the index turns)`.
     - Body: 4-6 lines covering the structure (A-lift + inset), palette, CMake + getResource symbol, the --fd-rot write site, tests touched, gates, clearance and the pair result.
     - Run `coy-commit.sh <P> <msgfile> <new> <TODAY>`. Never `git add -A`, never `commit -a`, never a tag, never push. The improvements folder, the backups and the GrainScatter research text stay untracked.
   - **C11.** Ledger line.
   - **Context discipline:** never print a whole file, a whole probe JSON or the bundle; read only the `after-crop-*` and `pair-*-4x` images; if context runs short after any C10, stop and write the SUMMARY from the ledger, listing the remaining plugins as not started.

3. **Run C(O-GrainScatter).**
   - Expected: one class 48 -> 40, inset 4, r 24, dots 2 / 1.2, SVG 54, no omits, no lift. Palette per decision 6. Law `remap280`.
   - Write site and constants per decision 4 (app.js 147-148, 259, 261, 269). Reword index.html line 54 (decision 9).
   - After C7 and before C8, run the negative control once:
     - Remove the `/css/fluted-dial.css` getResource branch.
     - `node scripts/check-ui-labels.js --plugin O-GrainScatter` must fail on "every requested resource was served" (404 /css/fluted-dial.css).
     - Restore the branch byte for byte and re-run until it passes with 172.
   - Look at the 4x crop: flutes even, cap and index legible at 40 px, the top dot clear of the caption, the index brown.
   - Commit subject clause: `seed knobs replaced; drawn 40 px at the same centres inside unchanged 48 px click areas; the index sweeps the printed -135..+135 scale in brown ink`.
  </action>
  <verify>
    <automated>node modules/ui/fluted-dial/tools/dial-scale.js --selftest >/dev/null && P=O-GrainScatter && F=plugins/$P/Source/ui/public/index.html && J=plugins/$P/Source/ui/public/js/app.js && test "$(grep -oE 'class="knob-indicator"|\.knob-indicator|conic-gradient' $F | wc -l)" -eq 0 && test "$(grep -oE '!indicator|knob-indicator|indicator\.style|ANGLE_MIN = -140|ANGLE_MAX = 140' $J | wc -l)" -eq 0 && test "$(grep -o 'class="fluted-dial-scale"' $F | wc -l)" -eq 34 && test "$(grep -o 'class="fluted-dial"' $F | wc -l)" -eq 34 && test "$(grep -o 'fluted-dial.css' $F | wc -l)" -eq 1 && test "$(grep -o '> \.fluted-dial { transform' $F | wc -l)" -eq 0 && grep -qF "setProperty('--fd-rot'" $J && grep -qF 'ANGLE_MIN = -135' $J && grep -q 'modules/ui/fluted-dial/css/fluted-dial.css' plugins/$P/CMakeLists.txt && grep -q '"/css/fluted-dial.css"' plugins/$P/Source/PluginEditor.cpp && grep -qF 'VERSION 3.6.1' plugins/$P/CMakeLists.txt && test "$(grep -o '^## \[3.6.1\]' plugins/$P/CHANGELOG.md | wc -l)" -eq 1 && grep -qF -- '- **version:** 3.6.1' plugins/$P/.planning/STATUS.md && L="$(node scripts/check-ui-labels.js --plugin $P)" && test "$(printf '%s\n' "$L" | grep -o PASS | wc -l)" -eq 172 && T="$(node plugins/$P/tests/ui_tip_render_check.js 2>&1)" && printf '%s\n' "$T" | grep -qF '(1366 passed)' && node scripts/check-i18n.js --strict-v2 >/dev/null && git diff --quiet HEAD -- plugins/$P && GL="$(git ls-files plugins/$P/.planning/improvements/adaptive-grain-length/nielsen-dafx26.txt)" && test -z "$GL" && test -f plugins/$P/.planning/improvements/adaptive-grain-length/nielsen-dafx26.txt && REG="$(git show HEAD:modules/registry.yaml)" && test "$(printf '%s\n' "$REG" | awk '/^  - name: fluted-dial$/{f=1;next} /^  - name: /{f=0} f' | grep -o "plugin: $P\$" | wc -l)" -eq 1 && MY="$(git show HEAD:modules/ui/fluted-dial/module.yaml)" && printf '%s\n' "$MY" | grep -q "plugin: $P\$" && node -e 'process.exit(require(process.argv[1]).pass===true?0:1)' "$PWD/plugins/$P/.planning/improvements/261210-fluted-dial/after-probe.json" && auval -a | grep -qF "$P-dev" && test "$(grep -a -c 'fluted-dial-pointer' "$HOME/Library/Audio/Plug-Ins/Components/$P-dev.component/Contents/MacOS/$P-dev")" -ge 1 && SAF="$(git ls-tree HEAD plugins/O-Orbit/libs/SAF)" && test "$(printf '%s\n' "$SAF" | awk '{print $3}')" = b6fe188288ecd59fef9e46bf6bfe3ed57f0ee9af && TG="$(git tag --points-at HEAD)" && test -z "$TG"</automated>
    Gate baselines (O-GrainScatter; HEAD a4f52247; run the line in the background):
    - dial-scale selftest exit [HEAD=0 EXPECT==0 GUARD MUTATION: change one cx in the selftest's reference scale, the selftest prints FAIL and exits 1]
    - old-token count in index.html [HEAD=36 EXPECT==0 GUARD MUTATION: leave grain_size's old indicator child in place, the count reads 1]
    - old write-site count in app.js [HEAD=5 EXPECT==0 GUARD MUTATION: keep the `!indicator` guard, the count reads 1 (and the page throws a ReferenceError the tip check reports)]
    - fluted-dial-scale [HEAD=0 EXPECT==34]
    - fluted-dial body [HEAD=0 EXPECT==34]
    - fluted-dial.css link [HEAD=0 EXPECT==1 GUARD MUTATION: name the stylesheet file in a CSS comment, the count reads 2]
    - body transform rules [HEAD=0 EXPECT==0 GUARD MUTATION: add the suite lift `.knob:hover > .fluted-dial { transform: scale(1.05); }`, the count reads 1]
    - --fd-rot write [HEAD=0 EXPECT>=1]
    - ANGLE_MIN = -135 [HEAD=0 EXPECT==1]
    - CMake module path [HEAD=0 EXPECT>=1]
    - getResource url [HEAD=0 EXPECT>=1]
    - VERSION 3.6.1 [HEAD=0 EXPECT>=1]
    - [3.6.1] heading [HEAD=0 EXPECT==1]
    - STATUS version bullet 3.6.1 [HEAD=0 EXPECT==1]
    - check-ui-labels PASS matches [HEAD=172 EXPECT==172 GUARD MUTATION: delete the /css/fluted-dial.css getResource branch, the 404 fails "every requested resource was served"]
    - tip check `(1366 passed)` [HEAD=1 EXPECT==1 GUARD MUTATION: drop the grain_size entry from the page's tip bindings, its hover assertion turns FAIL and the summary changes]
    - check-i18n exit [HEAD=0 EXPECT==0 GUARD MUTATION: drop O-GrainScatter's /js/i18n.js getResource branch, assertion 8 fails]
    - own paths differing from HEAD after the commit [HEAD=0 EXPECT==0 GUARD MUTATION: leave the STATUS edit out of the commit, `git diff --quiet HEAD -- plugins/O-GrainScatter` fails]
    - research text tracked [HEAD=0 EXPECT==0 GUARD MUTATION: `git update-index --add` the text into a scratch GIT_INDEX_FILE copy, `git ls-files` with that index prints it]
    - research text present on disk [HEAD=present EXPECT==present GUARD MUTATION: move the file to the scratch dir for one run, `test -f` fails; move it back byte-identical]
    - registry fluted-dial used_by at HEAD [HEAD=0 EXPECT==1]
    - module.yaml used_by at HEAD [HEAD=0 EXPECT==1]
    - after-probe pass [HEAD=absent EXPECT==present]
    - pointer markup in the installed AU binary [HEAD=0 EXPECT>=1]
    - SAF gitlink equal to b6fe188288ecd59fef9e46bf6bfe3ed57f0ee9af (match count) [HEAD=1 EXPECT==1 GUARD MUTATION: compare against any other sha, the equality test fails]
    - tags at HEAD [HEAD=0 EXPECT==0 GUARD MUTATION: `git tag probe-tag HEAD` makes `git tag --points-at HEAD` print one line; delete the tag afterwards]

    Probe content:
    - rect and scroll delta <= 0.01 px in en/fr/zh-Hans x rest + 3 i18n states + 2 extra states;
    - 34 dials at 40 px, inset 4; minimum clearance >= 1.0 px (expected 1.0 to the `.knob-name` captions);
    - circles and body still on hover / press (no lift);
    - interaction equal to 3.6.0 on the remap280 law (drag, host, entry, Alt-click); host angles -135 / -67.5 / +135;
    - gated dials' opacity equal to 3.6.0;
    - index and dots rgb(60, 47, 47); same-session pair 0 px outside the dials.
  </verify>
  <done>O-GrainScatter 3.6.1 meets all of the following:
- Its 34 seed knobs are 40 px fluted dials centred in the unchanged 48 px hit boxes, with no lift, a brown index on the -135..+135 sweep and no body rotation.
- Every gate equals its baseline, the negative control failed and then passed, and after-probe.json and the pixel pair pass.
- It is built, installed (listed by auval) and committed in its own 9-file temp-index commit; the research text is still untracked.
- The tooling and ledger exist in `$SPX` for Tasks 2-3.</done>
</task>

<task type="auto">
  <name>Task 2: O-TextureForge 1.9.1 (three full-size classes, src + rebuilt bundle, on-dial entry, the [0] liveness test)</name>
  <files>plugins/O-TextureForge/CMakeLists.txt, plugins/O-TextureForge/Source/PluginEditor.cpp, plugins/O-TextureForge/Source/ui/public/index.html, plugins/O-TextureForge/Source/ui/public/css/ouaricon-naturalist.css, plugins/O-TextureForge/Source/ui/src/app.js, plugins/O-TextureForge/Source/ui/public/js/app.bundle.js, plugins/O-TextureForge/tests/ui_tip_render_check.js, plugins/O-TextureForge/CHANGELOG.md, plugins/O-TextureForge/.planning/STATUS.md, PLUGINS.md, modules/registry.yaml, modules/ui/fluted-dial/module.yaml</files>
  <precondition>Task 1 committed O-GrainScatter 3.6.1 or ledgered it as not converted. `git status --short -- plugins/O-TextureForge` prints nothing. `test -x plugins/O-TextureForge/Source/ui/node_modules/.bin/webpack` succeeds (node_modules is local and gitignored; it is never installed by this plan).</precondition>
  <action>
<!-- planner-discipline-allow: knob-indicator -->
<!-- planner-discipline-allow: class="knob-indicator" -->
<!-- planner-discipline-allow: .knob-indicator -->
<!-- planner-discipline-allow: conic-gradient -->
<!-- planner-discipline-allow: indicator -->
Run C(O-TextureForge) from Task 1 step 2 unchanged, implementing D-01..D-06, D-10, D-11 and the decision 13 test edit.

- Expected: main 6 x 44 -> 44 (r 26.5, 2 / 1.2, SVG 60), small 8 x 38 -> 38 (r 23, 1.6 / 1.0, SVG 52), mini 3 x 30 -> 30 (r 18, 1.6 / 1.0, SVG 42); one twin `.knob > .fluted-dial { position: absolute; inset: 0; }`; no omits, no lift; law `same`. Palette per decision 6 in ouaricon-naturalist.css `:root`.
- C2 includes the in-place bundle reproducibility check (decision 10). If it fails, skip TextureForge as not converted.
- Convert edits, in this order: index.html (link after line 27 in the absolute self-closing form; 17 markup lines with the class scale); ouaricon-naturalist.css (CSS sites, tokens, the line 22 and on-dial comments); src/app.js (decision 4); `npm --prefix plugins/O-TextureForge/Source/ui run build`; tests/ui_tip_render_check.js (decision 13); CMake (line 30 version, SOURCES after 123); PluginEditor.cpp (Allman no-space branch after 531-536); STATUS line 2.
- The bundle is generated output: never hand-edit it, never print it. After the build assert `grep -c 'knob-indicator'` = 0 and `--fd-rot` present, and record its byte size. `app.bundle.js.LICENSE.txt` must be unchanged (`git diff --quiet`); if it changed, add it to OWN and record why.
- Probe: the on-dial entry on grainSize must open over the dial (field inside `.knob`, after the scale, z-index 2) and commit; outputGain and grainDensity share the path. Hover / press: the `.knob` keeps `cursor: pointer`; nothing lifts.
- The umap progress state (`.umap-progress-container.active`) and the 11 corpus-status stub states are measured; the file-size overlay and cursor canvas are floating and excluded.
- Commit subject clause: `seed knobs and ochre indicators replaced; the dials draw at their full 44 / 38 / 30 px click areas with brown ink index and dots`. The body names the rebuilt bundle (webpack production, byte size) and the [0] liveness re-point.
  </action>
  <verify>
    <automated>P=O-TextureForge && U=plugins/$P/Source/ui && F=$U/public/index.html && C=$U/public/css/ouaricon-naturalist.css && S=$U/src/app.js && B=$U/public/js/app.bundle.js && K=plugins/$P/tests/ui_tip_render_check.js && test "$(grep -o 'class="knob-indicator"' $F | wc -l)" -eq 0 && test "$(grep -oE '\.knob-indicator|conic-gradient' $C | wc -l)" -eq 0 && test "$(grep -o 'indicator' $S | wc -l)" -eq 0 && test "$(grep -o 'knob-indicator' $B | wc -l)" -eq 0 && test "$(grep -o 'knob-indicator' $K | wc -l)" -eq 0 && grep -qF -- '--fd-rot' $B && grep -qF -- '--fd-rot' $K && grep -qF "setProperty('--fd-rot'" $S && test "$(grep -o 'class="fluted-dial-scale"' $F | wc -l)" -eq 17 && test "$(grep -o 'class="fluted-dial"' $F | wc -l)" -eq 17 && test "$(grep -o 'fluted-dial.css' $F | wc -l)" -eq 1 && test "$(grep -o '> \.fluted-dial { transform' $C | wc -l)" -eq 0 && grep -q 'modules/ui/fluted-dial/css/fluted-dial.css' plugins/$P/CMakeLists.txt && grep -q '"/css/fluted-dial.css"' plugins/$P/Source/PluginEditor.cpp && grep -qF 'VERSION 1.9.1' plugins/$P/CMakeLists.txt && test "$(grep -o '^## \[1.9.1\]' plugins/$P/CHANGELOG.md | wc -l)" -eq 1 && grep -qx 'version: 1.9.1' plugins/$P/.planning/STATUS.md && L="$(node scripts/check-ui-labels.js --plugin $P)" && test "$(printf '%s\n' "$L" | grep -o PASS | wc -l)" -eq 508 && T="$(node $K 2>&1)" && printf '%s\n' "$T" | grep -qF '== ALL CHECKS PASSED ==' && test "$(printf '%s\n' "$T" | grep -o PASS | wc -l)" -eq 637 && node scripts/check-i18n.js --strict-v2 >/dev/null && npm --prefix $U run build >/dev/null 2>&1 && git diff --quiet HEAD -- plugins/$P && REG="$(git show HEAD:modules/registry.yaml)" && test "$(printf '%s\n' "$REG" | awk '/^  - name: fluted-dial$/{f=1;next} /^  - name: /{f=0} f' | grep -o "plugin: $P\$" | wc -l)" -eq 1 && MY="$(git show HEAD:modules/ui/fluted-dial/module.yaml)" && printf '%s\n' "$MY" | grep -q "plugin: $P\$" && node -e 'process.exit(require(process.argv[1]).pass===true?0:1)' "$PWD/plugins/$P/.planning/improvements/261210-fluted-dial/after-probe.json" && auval -a | grep -qF "$P-dev" && test "$(grep -a -c 'fluted-dial-pointer' "$HOME/Library/Audio/Plug-Ins/Components/$P-dev.component/Contents/MacOS/$P-dev")" -ge 1 && GL="$(git ls-files plugins/O-GrainScatter/.planning/improvements/adaptive-grain-length/nielsen-dafx26.txt)" && test -z "$GL" && TG="$(git tag --points-at HEAD)" && test -z "$TG"</automated>
    Gate baselines (O-TextureForge; HEAD a4f52247; run the line in the background):
    - old markup children in index.html [HEAD=17 EXPECT==0]
    - old CSS tokens in ouaricon-naturalist.css [HEAD=4 EXPECT==0 GUARD MUTATION: keep the mini indicator rule, the count reads 1]
    - indicator mentions in src/app.js [HEAD=4 EXPECT==0]
    - old indicator in the bundle [HEAD=1 EXPECT==0 GUARD MUTATION: edit src/app.js but skip the webpack build, the bundle still reads 1 and the rebuild-equality step below fails]
    - old indicator in the tip test [HEAD=2 EXPECT==0]
    - --fd-rot in the bundle [HEAD=0 EXPECT>=1] / in the tip test [HEAD=0 EXPECT>=1] / setProperty in src [HEAD=0 EXPECT>=1]
    - fluted-dial-scale [HEAD=0 EXPECT==17]; fluted-dial body [HEAD=0 EXPECT==17]; stylesheet link [HEAD=0 EXPECT==1]
    - body transform rules in ouaricon-naturalist.css [HEAD=0 EXPECT==0 GUARD MUTATION: add the suite lift `.knob:hover > .fluted-dial { transform: scale(1.05); }`, the count reads 1]
    - CMake module path / getResource url / VERSION 1.9.1, each [HEAD=0 EXPECT>=1]
    - [1.9.1] heading [HEAD=0 EXPECT==1]; STATUS `version: 1.9.1` [HEAD=0 EXPECT==1]
    - check-ui-labels PASS matches [HEAD=508 EXPECT==508 GUARD MUTATION: delete the /css/fluted-dial.css getResource branch, the 404 fails]
    - tip check ALL CHECKS PASSED line [HEAD=1 EXPECT==1 GUARD MUTATION: comment out the --fd-rot write in src/app.js and rebuild, the re-pointed [0] liveness check turns FAIL and the summary becomes a FAILED line]
    - tip check PASS matches [HEAD=637 EXPECT==637 GUARD MUTATION: the same mutation drops one PASS to a FAIL]
    - check-i18n exit [HEAD=0 EXPECT==0 GUARD MUTATION: drop O-TextureForge's /js/i18n.js getResource branch, assertion 8 fails]
    - own paths differing from HEAD after a fresh `npm run build` of the committed src [HEAD=0 EXPECT==0 GUARD MUTATION: edit src/app.js after the build and commit without rebuilding, the fresh build differs and `git diff --quiet` fails]
    - registry fluted-dial used_by at HEAD [HEAD=0 EXPECT==1]; module.yaml used_by at HEAD [HEAD=0 EXPECT==1]
    - after-probe pass [HEAD=absent EXPECT==present]; pointer markup in the installed AU binary [HEAD=0 EXPECT>=1]
    - GrainScatter research text tracked [HEAD=0 EXPECT==0 GUARD MUTATION: `git update-index --add` the text into a scratch GIT_INDEX_FILE copy, `git ls-files` with that index prints it]
    - tags at HEAD [HEAD=0 EXPECT==0 GUARD MUTATION: `git tag probe-tag HEAD` makes `git tag --points-at HEAD` print one line; delete the tag afterwards]

    Probe content as in Task 1, plus: three classes at 44 / 38 / 30 with inset 0; the on-dial entry on grainSize opens over the dial and commits; umap-progress state measured; law `same` (angles equal 1.9.0 within 0.5 deg).
  </verify>
  <done>O-TextureForge 1.9.1 meets all of the following, or it is byte-identical to HEAD and reported as not converted:
- Its 17 seed knobs are full-size fluted dials (44 / 38 / 30) with brown ink, no lift and no body rotation; the on-dial entry still works.
- The committed bundle is exactly what webpack builds from the committed src/app.js; the [0] liveness check reads --fd-rot.
- Every gate equals its baseline and after-probe.json and the pixel pair pass.
- It is built, installed and committed in its own 12-file temp-index commit (13 only if the LICENSE file changed).</done>
</task>

<task type="auto">
  <name>Task 3: O-Formant 1.34.5 (three classes over two tabs, the .right-col scroller, the excluded REF knob), then the SUMMARY</name>
  <files>plugins/O-Formant/CMakeLists.txt, plugins/O-Formant/Source/PluginEditor.cpp, plugins/O-Formant/Source/ui/public/index.html, plugins/O-Formant/Source/ui/public/js/main.js, plugins/O-Formant/CHANGELOG.md, plugins/O-Formant/.planning/STATUS.md, PLUGINS.md, modules/registry.yaml, modules/ui/fluted-dial/module.yaml, .planning/quick/261211-coy-fluted-dial-rollout-c2-conic-knobs/261211-coy-SUMMARY.md</files>
  <precondition>Tasks 1-2 each committed or ledgered. Decision 0 holds for O-Formant: `git status --short -- plugins/O-Formant` prints nothing (batch M may have committed a tuning-panel change; then new = HEAD version + 0.0.1 and C2 / C4 are re-run).</precondition>
  <action>
<!-- planner-discipline-allow: knob-indicator -->
<!-- planner-discipline-allow: knob-center -->
<!-- planner-discipline-allow: class="knob-indicator" -->
<!-- planner-discipline-allow: class="knob-center" -->
<!-- planner-discipline-allow: .knob-indicator -->
<!-- planner-discipline-allow: .knob-center -->
<!-- planner-discipline-allow: conic-gradient -->
<!-- planner-discipline-allow: indicator -->
<!-- planner-discipline-allow: tuning-panel -->
Run C(O-Formant) from Task 1 step 2 unchanged, implementing D-01..D-06, D-10 and D-11, then write the SUMMARY.

- Expected: main 25 x 55 -> 47 (r 28, 2 / 1.2, SVG 62, inset 4); fx 16 x 44 -> 38 (r 23, 1.6 / 1.0, SVG 52, inset 3); sm 4 x 38 -> 30 (r 18, 1.6 / 1.0, SVG 42, inset 4). Twins: `.knob > .fluted-dial` inset 4 and `.fx-knobs .knob > .fluted-dial` inset 3. No omits, no lift (`.knob:active { cursor: grabbing; }` stays as it is). Law `same`. Palette per decision 6.
- Markup: 45 lines; the class is chosen by the wrap's data-param (fx list in decision 2) or the `knob-sm` class; everything else is main.
- Write site per decision 4 (main.js 1117-1120). Reword index.html line 50 (decision 9).
- Probe specifics: `.right-col` scroll stops 0 / 0.33 / 0.67 / 1 with a focus walk at each (B2 fix: borders from the unclipped rect, then clipped); glottalRd scrolled into view in both runs; the effects tab for chorusRate; consonant env hidden (opacity 0.25 parity); the tuning tab for REF-knob parity (decision 14). The botanical overlay is backdrop (Open question 5).
- **Leak proof before the commit:** `git diff --quiet HEAD -- plugins/O-Formant/Source/ui/public/js/tuning-panel.js`; `grep -o 'ref-knob' index.html | wc -l` = 6; lines 1114-1118 identical to HEAD's 1114-1118 content (compare by text, since the deletions above them shift numbers); the after-probe's REF-knob parity passes.
- Re-check decision 0 immediately before coy-commit.sh: if M's uncommitted edits appeared in any OWN path meanwhile, restore nothing of theirs, ledger the overlap, and stop Formant without committing (report it).
- Commit subject clause: `seed knobs, indicator bars and centre caps replaced; drawn 47 / 38 / 30 px at the same centres inside unchanged 55 / 44 / 38 px click areas; the tuning panel's A4 REF knob is untouched`.
- **SUMMARY** `.planning/quick/261211-coy-fluted-dial-rollout-c2-conic-knobs/261211-coy-SUMMARY.md` from the ledger: per plugin the verdict, version, commit hash, class sizes and insets, min clearance and pair, facing-dot minimum, gate counts before / after, pair result, build / auval result and any alternate-variant sweep; the excluded module-drawn knobs (Formant A4 REF) with the leak proof; the TextureForge bundle size and reproducibility; every deviation from the planning tables; the nine open questions with the option applied. Do not commit it.
  </action>
  <verify>
    <automated>P=O-Formant && F=plugins/$P/Source/ui/public/index.html && J=plugins/$P/Source/ui/public/js/main.js && test "$(grep -oE 'class="knob-indicator"|class="knob-center"|\.knob-indicator|\.knob-center|conic-gradient' $F | wc -l)" -eq 0 && test "$(grep -o 'indicator' $J | wc -l)" -eq 0 && grep -qF "setProperty('--fd-rot'" $J && test "$(grep -o 'class="fluted-dial-scale"' $F | wc -l)" -eq 45 && test "$(grep -o 'class="fluted-dial"' $F | wc -l)" -eq 45 && test "$(grep -o 'fluted-dial.css' $F | wc -l)" -eq 1 && test "$(grep -o '> \.fluted-dial { transform' $F | wc -l)" -eq 0 && test "$(grep -o '^\.knob:active { cursor: grabbing; }' $F | wc -l)" -eq 1 && test "$(grep -o 'ref-knob' $F | wc -l)" -eq 6 && CM="$(git log -1 --format=%H --grep='^improve: O-Formant v1.34.5')" && test -n "$CM" && NM="$(git show --name-only --format= $CM)" && test "$(printf '%s\n' "$NM" | grep -c 'tuning-panel')" -eq 0 && grep -q 'modules/ui/fluted-dial/css/fluted-dial.css' plugins/$P/CMakeLists.txt && grep -q '"/css/fluted-dial.css"' plugins/$P/Source/PluginEditor.cpp && grep -qF 'VERSION 1.34.5' plugins/$P/CMakeLists.txt && test "$(grep -o '^## \[1.34.5\]' plugins/$P/CHANGELOG.md | wc -l)" -eq 1 && grep -qx 'version: 1.34.5' plugins/$P/.planning/STATUS.md && L="$(node scripts/check-ui-labels.js --plugin $P)" && test "$(printf '%s\n' "$L" | grep -o PASS | wc -l)" -eq 718 && T="$(node plugins/$P/tests/ui_tip_render_check.js 2>&1)" && printf '%s\n' "$T" | grep -qF '(1794 passed)' && node scripts/check-i18n.js --strict-v2 >/dev/null && git diff --quiet HEAD -- plugins/$P && MY="$(git show HEAD:modules/ui/fluted-dial/module.yaml)" && test "$(printf '%s\n' "$MY" | grep -oE 'plugin: O-(GrainScatter|TextureForge|Formant)$' | wc -l)" -eq 3 && REG="$(git show HEAD:modules/registry.yaml)" && test "$(printf '%s\n' "$REG" | awk '/^  - name: fluted-dial$/{f=1;next} /^  - name: /{f=0} f' | grep -o "plugin: $P\$" | wc -l)" -eq 1 && node -e 'process.exit(require(process.argv[1]).pass===true?0:1)' "$PWD/plugins/$P/.planning/improvements/261210-fluted-dial/after-probe.json" && auval -a | grep -qF "$P-dev" && test "$(grep -a -c 'fluted-dial-pointer' "$HOME/Library/Audio/Plug-Ins/Components/$P-dev.component/Contents/MacOS/$P-dev")" -ge 1 && test -z "$(grep '^| O-' PLUGINS.md | awk -F'|' '{print $2}' | sort | uniq -d)" && GL="$(git ls-files plugins/O-GrainScatter/.planning/improvements/adaptive-grain-length/nielsen-dafx26.txt)" && test -z "$GL" && test -f .planning/quick/261211-coy-fluted-dial-rollout-c2-conic-knobs/261211-coy-SUMMARY.md && TG="$(git tag --points-at HEAD)" && test -z "$TG"</automated>
    Gate baselines (O-Formant; HEAD a4f52247; run the line in the background):
    - old-token count in index.html [HEAD=96 EXPECT==0 GUARD MUTATION: leave one sm knob's centre-cap child in place, the count reads 1]
    - indicator mentions in main.js [HEAD=4 EXPECT==0]
    - --fd-rot write [HEAD=0 EXPECT>=1]
    - fluted-dial-scale [HEAD=0 EXPECT==45]; fluted-dial body [HEAD=0 EXPECT==45]; stylesheet link [HEAD=0 EXPECT==1]
    - body transform rules [HEAD=0 EXPECT==0 GUARD MUTATION: add the suite lift `.knob:hover > .fluted-dial { transform: scale(1.05); }`, the count reads 1]
    - cursor-only press rule kept [HEAD=1 EXPECT==1 GUARD MUTATION: delete it together with the old knob block, the count reads 0]
    - REF knob occurrences in index.html [HEAD=6 EXPECT==6 GUARD MUTATION: rename `.ref-knob-indicator` in a scratch copy, the count stays 6 but the after-probe's REF parity fails on the background]
    - the tuning panel file in the Formant commit [HEAD=0 EXPECT==0 GUARD MUTATION: append js/tuning-panel.js to OWN in a dry run of the file list, the count reads 1 and coy-commit.sh's exact-list check aborts]
    - CMake module path / getResource url / VERSION 1.34.5, each [HEAD=0 EXPECT>=1]
    - [1.34.5] heading [HEAD=0 EXPECT==1]; STATUS `version: 1.34.5` [HEAD=0 EXPECT==1]
    - check-ui-labels PASS matches [HEAD=718 EXPECT==718 GUARD MUTATION: delete the /css/fluted-dial.css getResource branch, the 404 fails]
    - tip check `(1794 passed)` [HEAD=1 EXPECT==1 GUARD MUTATION: drop setPointerCapture from bindKnobs in a scratch tree, check [7b] (drag across neighbours) turns FAIL]
    - check-i18n exit [HEAD=0 EXPECT==0 GUARD MUTATION: drop O-Formant's /js/i18n.js getResource branch, assertion 8 fails]
    - module.yaml used_by rows for the three plugins [HEAD=0 EXPECT==3]; registry fluted-dial row for O-Formant [HEAD=0 EXPECT==1]
    - duplicate PLUGINS.md rows [HEAD=0 EXPECT==0 GUARD MUTATION: duplicate the O-Formant row in a scratch copy, uniq -d prints O-Formant]
    - GrainScatter research text tracked [HEAD=0 EXPECT==0 GUARD MUTATION: `git update-index --add` the text into a scratch GIT_INDEX_FILE copy, `git ls-files` with that index prints it]
    - tags [HEAD=0 EXPECT==0 GUARD MUTATION: `git tag probe-tag HEAD` makes `git tag --points-at HEAD` print one line; delete the tag afterwards]
    - SUMMARY [HEAD=absent EXPECT==present]

    Probe content as in Task 1, plus: three classes at 47 / 38 / 30; all four `.right-col` scroll stops with unchanged scrollHeight; effects-tab and consonant-env-hidden states; REF-knob rect, transform, background and border equal 1.34.4 in the tuning-tab state in en / fr / zh-Hans.
  </verify>
  <done>O-Formant 1.34.5 meets all of the following, or it is byte-identical to HEAD and reported (for example, skipped because batch M holds uncommitted edits in it):
- Its 45 seed knobs are fluted dials at 47 / 38 / 30 px inside the unchanged 55 / 44 / 38 px hit boxes, with brown ink, no lift and no body rotation.
- The A4 REF knob and js/tuning-panel.js are untouched, proven by the leak checks and the REF parity probe.
- Every gate equals its baseline and after-probe.json and the pixel pair pass.
- It is built, installed and committed in its own 9-file temp-index commit.
- The SUMMARY exists, uncommitted, with every open question.</done>
</task>

</tasks>

<threat_model>
## Trust Boundaries

| Boundary | Description |
|----------|-------------|
| shared checkout -> git history | D2 / M / A-arc executors and the O-AmbiComp / O-GranulatorInstrument sessions stage, edit and commit in the same index and HEAD; PLUGINS.md and the registry carry foreign uncommitted hunks |
| foreign worktree files -> commit | the untracked GrainScatter research text; batch M's possible O-Formant tuning-panel edits |
| build tool -> shipped bundle | webpack (local, gitignored node_modules) generates the TextureForge app.bundle.js that is embedded in the binary |
| repo module stylesheet -> plugin binary | modules/ui/fluted-dial/css/fluted-dial.css is embedded in three shipping bundles |
| page JS -> host parameters | the rotation write sits beside the parameter binding and the value-entry and Alt-click handlers |

## STRIDE Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation Plan |
|-----------|----------|-----------|----------|-------------|-----------------|
| T-261211-coy-01 | Tampering | coy-commit.sh (git index / HEAD) | high | mitigate | Temp index from OLD; shared blobs rebuilt from OLD plus only this plugin's lines; exact file list asserted (9 / 12 / 9); `update-ref` guarded on OLD; branch and status printed right before the commit; foreign-staged paths never reset or committed; post-commit diff shows no own line left in the worktree shared files |
| T-261211-coy-02 | Tampering | foreign worktree edits (GrainScatter research text, M's Formant edits, the O-AmbiComp PLUGINS.md row) | high | mitigate | Files are added by exact path only, never a directory; every verify asserts `nielsen-dafx26.txt` is untracked and present; decision 0 at C1 and again before the Formant commit skips a plugin with foreign edits; js/tuning-panel.js is asserted absent from the Formant commit |
| T-261211-coy-03 | Tampering | modules/registry.yaml used_by | medium | mitigate | coy-shared.js touches only the fluted-dial block and the header; foreign hunk count re-checked after every commit; scripts/regen-registry-used-by.sh is never run |
| T-261211-coy-04 | Denial of service | page JS write sites and the TextureForge bundle (a broken dial, binding or stale bundle ships) | medium | mitigate | All-or-nothing anchored convert; after-probe interaction parity (drag, host, entry incl. on-dial, Alt-click); the re-pointed [0] liveness check fails on a bundle without the --fd-rot write; the verify rebuilds the bundle from the committed source and requires byte equality; every gate equal to its baseline; a plugin that cannot be converted cleanly is restored and reported |
| T-261211-coy-05 | Repudiation | release tags | low | mitigate | No tag (`git tag --points-at HEAD` empty in every verify); tags only via /publish |
| T-261211-coy-06 | Tampering | webpack toolchain (node_modules) | low | accept | The bundle is built with the repo's existing local node_modules, which C2 proves reproduces the tracked HEAD bundle byte for byte before any edit; nothing is installed or upgraded |
| T-261211-coy-SC | Tampering | npm/pip/cargo installs | low | accept | No package is installed: Playwright is resolved through scripts/serve-ui.js resolvePlaywright as in A1-A4, and webpack runs from the existing node_modules; no install task exists (a missing webpack skips TextureForge instead of installing) |
</threat_model>

<verification>
- Three improve commits in plan order (O-GrainScatter, O-TextureForge, O-Formant), each touching exactly its OWN paths plus PLUGINS.md, modules/registry.yaml and modules/ui/fluted-dial/module.yaml. No module commit; no tag; nothing under plugins/O-Orbit/libs/SAF.
- Per plugin:
  - the old-token counts are 0 and the fluted-dial counts match (34 / 17 / 45); no body transform rule exists;
  - the stylesheet is linked once and served (check-ui-labels PASS equal to baseline, with the negative control on O-GrainScatter);
  - ui_tip_render_check equals its baseline (`(1366 passed)`, 637 PASS, `(1794 passed)`);
  - check-i18n --strict-v2 passes; after-probe.json and the pixel pair pass;
  - auval lists `<Plugin>-dev`, and the installed binary contains `fluted-dial-pointer`.
- TextureForge: a fresh `npm run build` of the committed source reproduces the committed bundle.
- Formant: js/tuning-panel.js and the `.ref-knob*` rules are unchanged; the REF parity probe passes.
- `git diff -- modules/registry.yaml` shows only foreign hunks; PLUGINS.md has no duplicate rows; the GrainScatter research text is still untracked.
</verification>

<success_criteria>
For every converted plugin:
- After-probe pass:
  - rect and scroll delta <= 0.01 px;
  - class sizes as measured (GrainScatter 40; TextureForge 44 / 38 / 30; Formant 47 / 38 / 30, or the probe's documented step-down);
  - minimum dot clearance >= 1.0 px in en/fr/zh-Hans across rest, every i18n state, the extra states, the focus views and the Formant scroll stops;
  - no omitted dots; no lift; scale circles and body still on hover and press;
  - index and scale in #3C2F2F; no body rotation;
  - interaction equal to the previous version (GrainScatter on the 270-degree law); host angles -135 / -67.5 / +135.
- Same-session pixel pair: 0 differing pixels outside the dial masks.
- Gates equal to the unmodified-tree baselines; the TextureForge [0] liveness check passes on --fd-rot.
- Installed and listed by auval.
- One temp-index commit.

The SUMMARY lists each plugin's outcome, the excluded Formant A4 REF knob with its leak proof, every deviation from the planning tables and the nine open questions with the option applied.
</success_criteria>

<output>
Create `.planning/quick/261211-coy-fluted-dial-rollout-c2-conic-knobs/261211-coy-SUMMARY.md` when done (do not commit it; the coordinator commits PLAN/SUMMARY/STATE).
</output>
