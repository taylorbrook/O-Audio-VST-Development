---
phase: quick-261210-lcj
plan: 01
type: execute
wave: 2
depends_on: ["261210-lci"]
files_modified:
  - modules/ui/fluted-dial/css/fluted-dial.css
  - modules/ui/fluted-dial/README.md
  - modules/ui/fluted-dial/module.yaml
  - modules/ui/fluted-dial/snippets/dial.html
  - modules/registry.yaml
  - PLUGINS.md
  - plugins/O-AnalogEQ/CMakeLists.txt
  - plugins/O-AnalogEQ/Source/PluginEditor.cpp
  - plugins/O-AnalogEQ/Source/ui/public/index.html
  - plugins/O-AnalogEQ/CHANGELOG.md
  - plugins/O-AnalogEQ/.planning/STATUS.md
  - plugins/O-AnalogSaturation/CMakeLists.txt
  - plugins/O-AnalogSaturation/Source/PluginEditor.cpp
  - plugins/O-AnalogSaturation/Source/ui/public/index.html
  - plugins/O-AnalogSaturation/CHANGELOG.md
  - plugins/O-AnalogSaturation/.planning/STATUS.md
  - plugins/O-Marimba/CMakeLists.txt
  - plugins/O-Marimba/Source/PluginEditor.cpp
  - plugins/O-Marimba/Source/ui/public/index.html
  - plugins/O-Marimba/Source/ui/public/js/app.js
  - plugins/O-Marimba/CHANGELOG.md
  - plugins/O-Marimba/.planning/STATUS.md
autonomous: true
requirements: [QUICK-261210-lcj]

must_haves:
  truths:
    - "D-02: fluted-dial 1.1.0 adds .fluted-dial-marker (ring marker; --fd-marker, --fd-marker-top, --fd-marker-h, --fd-marker-w) and the --fd-ease token on the pointer transition. It documents placement A-sibling (the hand-port shape) and the concentric dual dial, and keeps 261210-lci's A-lift text. Every 1.0.0 rule computes the same values as before"
    - "Backward compatibility: O-Tapestop (as committed by 261210-lci) and O-Comp 1.11.5 render pixel-identically against the 1.1.0 stylesheet without a rebuild, in every pane x en/fr/zh-Hans x 1x/4x, compared against settled 1.0.0 captures"
    - "O-AnalogSaturation 2.0.4 draws INTENSITY and DRIVE through the module. Every render (default + settings popover, en/fr/zh-Hans, 1x/4x) is pixel-identical to its own 2.0.3 before capture (MANDATORY, 0 differing pixels) and every rect has 0 px delta"
    - "O-AnalogEQ 1.5.9 draws its four concentric dual dials through the module: the ring is a .fluted-dial with a .fluted-dial-marker pointer, and the gain cap is a .fluted-dial-cap with its own --fd-rot and index. The renders are pixel-identical to 1.5.8. If a sub-pixel difference is unavoidable it is quantified (pixels, max channel delta, bbox), and every rect has 0 px delta"
    - "O-Marimba 1.16.7 draws its nine dials through the module. Its dot scales stay outside the 1.02 hover-lifted knob (D-04). The EFFECTS tab and the three effect-unit modules are untouched, and the EFFECTS renders are pixel-identical. The SOUND / TUNING / Scala / settings renders are pixel-identical, or quantified with 0 px rect delta"
    - "Interaction is unchanged against each plugin's own HEAD record. Drag turns only the index (AnalogEQ: only the ring marker for frequency, only the cap index for gain), and the body / cap / ring computed transform stays none. Host-side setNormalisedValue(0.25) puts the moved layer at -67.5 +/- 0.5 deg. Double-click entry, Alt-click reset, and wheel or keys where present behave as at HEAD"
    - "Gates equal their HEAD baselines: check-ui-labels 87 / 213 / 171 (AnalogSaturation / Marimba / AnalogEQ) and 297 / 171 (Tapestop / Comp); ui_tip_render_check 43 / 429 / 312 (AnalogSaturation / AnalogEQ / Comp); Tapestop clamp 153; check-i18n --strict-v2 ALL PASS; dial-scale selftest 4/4, because the reference SVGs keep their viewBox and circles verbatim. Minimum dot clearance is no worse than the same probe's HEAD measurement and >= 1.0 px unless it was already below at HEAD (then it is reported, not changed)"
    - "D-06: each plugin is built and installed with build-and-install.sh, listed by auval, and its installed binary contains the module CSS. Each gets a patch bump, a CHANGELOG `## [X.Y.Z]` entry, STATUS, its PLUGINS.md row, and fluted-dial used_by in module.yaml and the registry. There is one temp-index commit for the module plus one per plugin. Foreign registry hunks, O-AmbiComp and agent-memory are untouched. No tag, no push"
  artifacts:
    - path: modules/ui/fluted-dial/css/fluted-dial.css
      provides: "1.1.0: 1.0.0 rules unchanged + .fluted-dial-marker + --fd-ease on .fluted-dial-pointer's transition"
    - path: modules/ui/fluted-dial/README.md
      provides: "lci's A-lift text kept; A-sibling placement, concentric dual dial, exact hand-port recipe, new tokens"
    - path: plugins/O-AnalogEQ/Source/ui/public/index.html
      provides: "4 dual dials: .knob-outer.fluted-dial > pointer > marker; .knob-inner.fluted-dial-cap > pointer > index; svg.freq-notches.fluted-dial-scale; --fd-rot write"
    - path: plugins/O-AnalogSaturation/Source/ui/public/index.html
      provides: "2 dials on module classes with px geometry tokens; scale SVGs beside the dial with the plugin's own placement"
    - path: plugins/O-Marimba/Source/ui/public/index.html
      provides: "9 dials on module classes (real cap and index divs replace the pseudo-elements); scale SVGs beside the hover-lifted knob"
  key_links:
    - from: plugins/O-AnalogEQ/CMakeLists.txt
      to: modules/ui/fluted-dial/css/fluted-dial.css
      via: "OuariconAnalogEQ_UIResources SOURCES -> BinaryData::fluteddial_css, served by the /css/fluted-dial.css getResource branch, linked before the page's inline style"
    - from: plugins/O-AnalogEQ/Source/ui/public/index.html
      to: modules/ui/fluted-dial/css/fluted-dial.css
      via: "updateKnobRotation writes --fd-rot on .knob-outer (ring pointer inherits it -> .fluted-dial-marker) and on .knob-inner (cap pointer inherits it -> .fluted-dial-index)"
    - from: plugins/O-Marimba/Source/ui/public/js/app.js
      to: plugins/O-Marimba/Source/ui/public/index.html
      via: "updateKnobIndicator sets --fd-rot on the #<name>-indicator element, which is now .fluted-dial-pointer"
    - from: modules/ui/fluted-dial/tools/dial-scale.js
      to: plugins/O-AnalogSaturation/Source/ui/public/index.html
      via: "--selftest finds the reference circles by viewBox (-59 -59 118 118, -35 -35 70 70; Marimba -32 -32 64 64, -39 -39 78 78); renaming the class keeps them, regenerating would not"
---

<objective>
Move the three hand-ported fluted-dial plugins (O-AnalogSaturation 2.0.3, O-AnalogEQ 1.5.8, O-Marimba 1.16.6) onto the shared modules/ui/fluted-dial stylesheet with NO visible change. Add the ring marker that O-AnalogEQ's concentric dual dial needs, as module 1.1.0. The acceptance test is pixel-identical before/after renders: mandatory for O-AnalogSaturation, the aim for the other two.

Locked decisions (.planning/quick-batches/261210-lch/ROLLOUT-CONTEXT.md, user, 2026-12-10), cited as D-01..D-06:
- D-01 Every rotary knob becomes the module's fluted dial. Here that means the three hand ports. Marimba's embedded effect-unit knobs (analog-eq-unit, compressor-unit, reverb-unit) are batch M and are NOT touched.
- D-02 The module delivers the look. Per-plugin drag, value entry, readouts, ARIA and binding stay; only the rotation write is re-pointed at --fd-rot.
- D-03 Centres, captions, readouts and hit boxes do not move (0 px). No dot closer than 1.0 px to any painted box in en/fr/zh-Hans.
- D-04 A hover lift may scale body and cap only, never the dot scale. Marimba already complies, because its scale sits outside the lifted knob; keep it that way.
- D-05 Map --fd-* to the plugin's own palette tokens. O-AnalogEQ has no palette tokens (hex literals throughout), so its --fd-* values are its own literals, set at the dial wrapper.
- D-06 Per plugin: patch bump, CHANGELOG `## [X.Y.Z]`, STATUS, PLUGINS.md row, registry used_by. No tags, no push.
- Process rules (same file): baseline every gate first and never weaken one; probes run at 1x/4x in en/fr/zh-Hans; screenshots go to plugins/<Name>/.planning/improvements/261210-fluted-dial/ (untracked); build with the exact-process waiter; temp-index commits; submodule guard; one commit per plugin plus one for the module; long commands in the background; a plugin that cannot be converted cleanly is restored and reported.

Planner decisions (live observation 2026-12-10, HEAD 7f166c59; the 261210-lci plan was read):
1. depends_on 261210-lci. lci edits the module README, the snippet, module.yaml used_by (O-Tapestop 1.7.5), the registry used_by and header, and PLUGINS.md. Per the coordinator, 1.1.0 must KEEP lci's "A-lift" placement text. lci leaves the stylesheet byte-unchanged and does not bump the module, so 1.1.0 is this item's to make.
2. Tracer = module 1.1.0 + O-AnalogEQ. AnalogEQ consumes every 1.1.0 addition (marker, concentric cap dial, --fd-ease), so the module is proven by a real consumer before it is committed. O-AnalogSaturation (mandatory identity) follows as Task 2, on a proven recipe, and O-Marimba (11 knob-class elements, 5 states, EFFECTS guard) as Task 3.
3. No module hover CSS. D-04 is met structurally: lci's A-lift (body child inside the hit element) and this item's A-sibling (the scale is a sibling of the dial inside a non-transforming wrapper, the hand-port shape). Both are documented and need no rule.
4. Exact-identity mechanics, from reading the three pages:
   a. Geometry tokens are set in px. The module's % fallbacks only approximate AnalogSaturation's 50 px dial: 9.5 % of the 47 px padding box is 4.47 px, not 4.5; 14.5 % is 6.8, not 7; 22.5 % is 10.6, not 11.
   b. Every scale SVG keeps its own placement. svg.fluted-dial-scale has specificity (0,1,1) and centres with left/top 50% plus translate(-50%,-50%), so each plugin re-targets its own placement with a (0,2,1)+ selector and adds transform: none. Marimba's scale is top-anchored in a flex column, and AnalogEQ's face is flex-centred, so the module's centring would misplace or fractionally shift them.
   c. Marimba and AnalogEQ centred their index line with a negative margin, while the module uses translateX(-50%). A scoped plugin rule restores the margin form, because pixel-snapped box painting can rasterise the two forms differently. The new marker rule uses the margin form natively, which matches AnalogEQ 1.5.8 exactly.
   d. The reference SVGs keep their viewBox and circles verbatim, with only the class renamed, so dial-scale --selftest stays 4/4. Regenerating them would change the viewBox (H = ceil(r + big) + 1 gives -58 for the 90 px dial, not -59) and break the selftest.
   e. --fd-ease exists only so AnalogEQ's 50 ms `ease` turn stays exact. The module's fallback stays ease-out, so 1.0.0 consumers compute the same transition.
5. AnalogEQ's frequency face (11 dots + 6 numerals in one absolute-coordinate 85 px SVG per band) gains the module scale class for its dot ink (--fd-scale-ink #5C4033). Its numerals, coordinates and flex-centred placement are untouched, and it is not regenerated.
6. Rendering noise. lci measured first-capture noise on Tapestop (22 px, delta 7). Every pixel comparison here is against SETTLED captures: two before captures per state, and each after capture must equal at least one of them.

Measured at planning time (HEAD f5f897e2, re-checked at 7f166c59). Paths are clean apart from the untracked .planning/improvements folders; the registry worktree carries only the 5 foreign hunks.
- Gate PASS-line baselines, all exit 0: check-ui-labels O-AnalogSaturation 87, O-Marimba 213, O-AnalogEQ 171, O-Tapestop 297, O-Comp 171; ui_tip_render_check O-AnalogSaturation 43, O-AnalogEQ 429, O-Comp 312; ui_tooltip_clamp_check O-Tapestop 153; check-i18n --strict-v2 ALL PASS (50); dial-scale selftest PASS 4/4. Both ui_tip_render_checks use serve-ui buildRoot, which places module CSS from the CMake SOURCES + getResource pair, so no hand-built gate tree needs a copy.
- Editor frames: AnalogSaturation 600x450, Marimba 600x400, AnalogEQ 920x220, Tapestop 860x580, Comp 620x420. Installed: O-AnalogSaturation-dev (aufx OaSa OuDv), O-AnalogEQ-dev (aufx OuAE OuDv), O-Marimba-dev (aumu OuMa OuDv).
- Old-class occurrences (regex in the verify lines, occurrences in index.html): AnalogSaturation 23, Marimba 26, AnalogEQ 21; Marimba app.js 0.
- Registry header 1.5.1 at HEAD (lci will bump it). fluted-dial entry 1.0.0, used_by O-Tapestop, O-Comp.

Purpose: one dial for the whole suite, so later module fixes reach the three plugins the look came from.
Output: fluted-dial 1.1.0; O-AnalogEQ 1.5.9, O-AnalogSaturation 2.0.4 and O-Marimba 1.16.7, each built, installed and committed; before/after renders and compare.json per plugin; compat proof for O-Tapestop / O-Comp.
</objective>

<execution_context>
@~/.claude/gsd-core/workflows/execute-plan.md
@~/.claude/gsd-core/templates/summary.md
</execution_context>

<context>
@CLAUDE.md
@.planning/quick-batches/261210-lch/ROLLOUT-CONTEXT.md
@.planning/quick/261210-h2m-recently-we-revised-the-look-of-the-dial/261210-h2m-SUMMARY.md
@.planning/quick/261209-mey-port-the-o-analogsaturation-v2-0-1-2-0-3/261209-mey-SUMMARY.md
@modules/ui/fluted-dial/css/fluted-dial.css
@modules/ui/fluted-dial/README.md
@modules/ui/fluted-dial/snippets/dial.html
@modules/ui/fluted-dial/module.yaml

Read only these regions:
- The 261210-h2m PLAN, Task 1 steps 0, 14 and 15: probe launch, build waiter, temp-index commit recipe. Reuse them as written.
- O-AnalogEQ index.html: lines 186-292 (dual-knob CSS), 969-1080 (band markup) and 1348-1356 (updateKnobRotation).
- O-AnalogSaturation index.html: lines 205-331 (knob CSS), 918-972 (markup), 1058-1066 and 1265-1272 (the two --fd-rot sites).
- O-Marimba index.html: lines 392-494 (knob CSS) and 1546-1712 (knob markup); app.js lines 511-516.
- scripts/serve-ui.js exports buildRoot, serve, readEditorSize and resolvePlaywright. The generic stub exposes `window.__stubStates.sliders` as a Map (`.get(id).setNormalisedValue(n)` fires a host-side change). Every page exposes `window.__setLanguage(lang)`. Each plugin's tests/i18n-states.json lists its click-states.
</context>

<tasks>

<task type="tracer">
  <name>Task 1: Tracer - fluted-dial 1.1.0 (ring marker, --fd-ease, docs on top of lci's A-lift) proved backward-compatible on O-Tapestop / O-Comp and consumed end to end by O-AnalogEQ 1.5.9 (probes, gates, build, install, two commits)</name>
  <files>modules/ui/fluted-dial/css/fluted-dial.css, modules/ui/fluted-dial/README.md, modules/ui/fluted-dial/snippets/dial.html, modules/ui/fluted-dial/module.yaml, modules/registry.yaml, PLUGINS.md, plugins/O-AnalogEQ/CMakeLists.txt, plugins/O-AnalogEQ/Source/PluginEditor.cpp, plugins/O-AnalogEQ/Source/ui/public/index.html, plugins/O-AnalogEQ/CHANGELOG.md, plugins/O-AnalogEQ/.planning/STATUS.md</files>
  <precondition>All of the following must hold, otherwise halt and report:
- 261210-lci is committed: `git log --oneline -15` shows its `improve: O-Tapestop v1.7.5` commit, and modules/ui/fluted-dial/README.md at HEAD contains "A-lift".
- `git show HEAD:modules/ui/fluted-dial/module.yaml` reads `version: 1.0.0`.
- `git branch --show-current` prints main.
- `git status --short -- modules/ui/fluted-dial plugins/O-AnalogEQ plugins/O-AnalogSaturation plugins/O-Marimba PLUGINS.md` prints only untracked `.planning/improvements/` folders.
- `git diff -U0 -- modules/registry.yaml` shows only the five foreign hunks.</precondition>
  <action>
<!-- planner-discipline-allow: knob-cap -->
<!-- planner-discipline-allow: knob-pointer -->
<!-- planner-discipline-allow: knob-indicator -->
<!-- planner-discipline-allow: knob-scale -->
<!-- planner-discipline-allow: knob-outer-indicator -->
<!-- planner-discipline-allow: --knob-rot -->
Implements D-02 (module 1.1.0), D-01 / D-03 / D-05 / D-06 for O-AnalogEQ, and planner decisions 1-6. This is the tracer: module CSS -> backward-compat proof -> CMake embed -> getResource -> page -> --fd-rot -> gates -> build -> install -> commits, on the plugin that uses every new module feature.

0. Baselines and probe. Nothing is edited in this step.
   a. Re-run the gates: check-ui-labels O-AnalogEQ, O-Tapestop and O-Comp; the AnalogEQ and Comp ui_tip_render_check; the Tapestop ui_tooltip_clamp_check; check-i18n --strict-v2; the selftest. PASS counts must equal the objective's baselines. Tapestop's may differ only if lci's SUMMARY records a new count; use lci's. A mismatch means stop and report.
   b. Backup: `.claude/skills/plugin-improve/assets/backup-template.sh` with O-AnalogEQ 1.5.8, then `scripts/verify-backup.sh O-AnalogEQ 1.5.8`.
   c. Write ONE reusable probe script in the session scratchpad, never in the repo. It takes a plugin name, a phase label and an output folder. It launches the way 261210-h2m Task 1 step 0 does: serve-ui buildRoot / serve / readEditorSize / resolvePlaywright().chromium, `viewport`, networkidle, `document.fonts.ready`.
      - States: the default page plus each entry of tests/i18n-states.json, each applied to a FRESH load by clicking its selector(s) in order. For O-Tapestop use the six panes of the h2m probe instead: stop / scratch / motion x SYNC / FREE, via #seg-mode-scratch, #seg-mode-cont and #seg-sync-free.
      - Languages en, fr, zh-Hans via `window.__setLanguage`. Wait 600 ms after the language and any click, which covers the 0.15 s VU and 50 ms pointer transitions. Park the mouse at (5,5).
      - Capture deviceScaleFactor 1 and 4, TWICE each (settled pair), as `<phase>-<state-slug>-<lang>-<1x|4x>-<a|b>.png`.
      - Rects: dump every element's rect keyed by DOM path. Use the element's id where it has one; otherwise parent key + tag + index among element siblings.
      - Dot clearance: true circle-to-rect distance (distance from the circle centre to the rect, minus r) from every scale circle to every visible painted box. Painted boxes are text-bearing elements including SVG text, bordered or filled elements, and other dials. Exclude the dot's own SVG ancestors; for a bordered ancestor (e.g. a full-frame border) use its border band.
      - Pixel diff: for compare mode, diff the after capture against BOTH before captures with canvas getImageData inside the headless page (no package installs). It passes when it equals at least one of them. Otherwise record pixels, max channel delta and bbox against the closer one.
      - compare.json: `{ plugin, compared, differing: [{file, pixels, maxChannelDelta, bbox}], rectMaxDelta, rectCount, minDotClearance, minDotPair, beforeMinDotClearance }`. Compare rects on every DOM path present in both captures, outside the dial subtrees plus each dial's hit and body elements. Inside the dial subtrees the pixels are the proof.
   d. Witness baseline with the 1.0.0 stylesheet: capture O-Tapestop (6 panes) and O-Comp (default) into `plugins/<Name>/.planning/improvements/261210-fluted-dial/module-1.1.0-compat/`.
   e. Capture O-AnalogEQ's before set into `plugins/O-AnalogEQ/.planning/improvements/261210-fluted-dial/`: 4 states x 3 languages x 1x/4x, a hovered-dial 4x crop (mouse on the LMF knob centre so the value chip shows), and the HEAD interaction record:
      - drag 40 px up on the outer ring and on the inner cap;
      - `sliders.get('lf_freq')` and `sliders.get('lf_gain')`.setNormalisedValue(0 / 0.25 / 1), each followed by the computed angle (atan2 of the matrix) of the turning layer and the transform of the ring and cap bodies;
      - double-click entry on each ring;
      - Alt-click reset on each ring;
      - wheel (none at HEAD, so record that).
      Check that each settled pair is identical. If any pair differs, say how much in the SUMMARY and lengthen the settle until it holds or document the noise.

1. Module stylesheet, `modules/ui/fluted-dial/css/fluted-dial.css` (additive only, per D-02):
   a. The header comment says 1.1.0. Its CONTRACT gains three lines: the ring marker; the concentric dual dial (a `.fluted-dial-cap` may be a SIBLING of the ring inside the hit element, carry its own --fd-rot and hold its own pointer + index); and placement A-sibling.
   b. In `.fluted-dial-pointer`, the only edit to an existing rule: the transition becomes `transform var(--fd-turn, 0.05s) var(--fd-ease, ease-out)`.
   c. Append the rule `.fluted-dial-marker`, the ring marker. It sits in a `.fluted-dial-pointer` inside the `.fluted-dial` ring and crosses the flute band. Its origin is O-AnalogEQ 1.5.8. Declarations: position absolute; top `var(--fd-marker-top, 1.5px)`; left 50%; width `var(--fd-marker-w, 3px)`; margin-left `calc(var(--fd-marker-w, 3px) / -2)`; height `var(--fd-marker-h, 8px)`; background `var(--fd-marker, var(--fd-ink, #3C2F2F))`; border-radius `calc(var(--fd-marker-w, 3px) / 2)`; pointer-events none. The comment says it is margin-centred on purpose, to match the hand port's pixels.
   d. Nothing else changes. Still no custom-property declarations and no hover, size or cursor.

2. Backward-compat proof, before any plugin edit. Re-capture O-Tapestop and O-Comp exactly as in step 0d. Write each folder's compare.json: every after capture must equal one of its settled 1.0.0 captures (Tapestop 36 pairs, Comp 6). Re-run their gates; the counts are unchanged. Any difference means 1.1.0 is not additive: fix the module, never the witnesses. Neither witness is rebuilt or edited.

3. README, `modules/ui/fluted-dial/README.md`. Read it as committed by lci and KEEP every A-lift line and lci's hover rule verbatim. Edit only around them:
   - the version and first-consumer lines (1.1.0 and the three hand ports);
   - the tree drawing (`.fluted-dial-marker` makes 6 rules);
   - token table rows for `--fd-ease` (ease-out), `--fd-marker` (var(--fd-ink)), `--fd-marker-top` (1.5px), `--fd-marker-h` (8px) and `--fd-marker-w` (3px).
   Add a Placement bullet, "A-sibling, the scale beside the dial" (O-AnalogSaturation, O-Marimba, O-AnalogEQ):
   - the scale SVG is a sibling of the `.fluted-dial` element inside a wrapper that never transforms;
   - the plugin owns the SVG's placement with a selector of at least (0,2,1) specificity (e.g. `.knob-container > svg.fluted-dial-scale`) that keeps its own left / top / size and sets `transform: none`;
   - a hover transform on the dial then lifts rim, cap and index and never the dots (D-04).
   Add a section "Concentric dual dial (O-AnalogEQ)":
   - the outer ring is `.fluted-dial` holding `.fluted-dial-pointer > .fluted-dial-marker`;
   - the inner dial is a `.fluted-dial-cap` sibling, placed by `--fd-cap-inset` relative to the hit element and holding `.fluted-dial-pointer > .fluted-dial-index`;
   - each layer gets its own --fd-rot write, and inheritance picks the nearest.
   Rewrite the "Already fluted" recipe to what Tasks 1-3 do:
   - rename to the module classes; keep the reference SVGs' viewBox and circles verbatim, and do not regenerate them (the selftest finds them by viewBox);
   - set every geometry token in px (with the 4.47-vs-4.5 note);
   - give the scale placement as A-sibling;
   - for pages that centred the index with a negative margin, add a scoped `transform: none; margin-left: calc(w / -2)`;
   - set `--fd-turn` / `--fd-ease` to the page's old transition;
   - prove the result against settled before captures.

4. `snippets/dial.html`: keep lci's A-LIFT block and every existing block. Append two commented blocks:
   - PLACEMENT A-SIBLING (the O-AnalogSaturation shape: a 90 px `.knob-container` holding the 118 px scale SVG, then `.knob.fluted-dial` with cap + pointer/index, plus the placement rule in a comment);
   - CONCENTRIC DUAL DIAL (one O-AnalogEQ band: the ring with pointer > marker, the cap sibling with pointer > index, and the two --fd-rot writes).

5. O-AnalogEQ wiring:
   - CMakeLists.txt: append `${CMAKE_SOURCE_DIR}/modules/ui/fluted-dial/css/fluted-dial.css` to OuariconAnalogEQ_UIResources SOURCES, with a `#` comment line above it that names no file and has no parentheses.
   - PluginEditor.cpp: add a `/css/fluted-dial.css` branch before the 404 comment, in the file's brace form: `juce::WebBrowserComponent::Resource { makeVector(BinaryData::fluteddial_css, BinaryData::fluteddial_cssSize), juce::String("text/css; charset=utf-8") }`.
   - index.html: add `<link rel="stylesheet" href="css/fluted-dial.css" />` on its own line directly before `<style>`. The page has no other stylesheet link.

6. O-AnalogEQ CSS (D-02, D-05), in the dual-knob section:
   a. On `.dual-knob-wrapper`, add the tokens that differ from the module fallbacks, with a one-line comment that 1.5.8's literals live here because the page has no palette tokens: `--fd-flute-b: #A9B182; --fd-rim: #6B8E4E; --fd-marker: #3C5C1A; --fd-scale-ink: #5C4033; --fd-cap-inset: 12px; --fd-index-top: 3px; --fd-index-h: 11px; --fd-index-w: 2.5px; --fd-turn: 50ms; --fd-ease: ease;`. The light flute, flute width, rim width, shadow, cap colours and edge, ink, and marker geometry equal the fallbacks; do not restate them.
   b. The `.freq-notches` rule becomes `.dual-knob-wrapper > svg.freq-notches`. It keeps position absolute, 85x85, pointer-events none and overflow visible, and adds `left: auto; top: auto; transform: none;`. This keeps the flex-centred static position the face has today.
   c. `.knob-outer` keeps only position absolute, 65x65 and pointer-events none. Delete its border-radius, background, border and box-shadow; the module draws them.
   d. Delete the rules for the old ring-indicator layer and its ::before, `.knob-inner`, the old cap-pointer layer and its ::before.
   e. Add `.knob-inner .fluted-dial-index { transform: none; margin-left: -1.25px; }`, with a comment: 1.5.8 centred the line with a negative margin; this keeps its pixels.
   f. Rewrite the v1.5.8 comment block to describe the module layers. No comment may keep an old class name: the gate counts every occurrence.

7. O-AnalogEQ markup, for each of the 4 bands:
   - The ring becomes `<div class="knob-outer fluted-dial" id="..._freq_knob">` holding `<div class="fluted-dial-pointer"><div class="fluted-dial-marker"></div></div>`.
   - The cap becomes `<div class="knob-inner fluted-dial-cap" id="..._gain_knob">` holding `<div class="fluted-dial-pointer"><div class="fluted-dial-index"></div></div>`.
   - The face SVG's class becomes `freq-notches fluted-dial-scale`. Delete the `fill` attribute of its `<g class="knob-dots">`; the module now paints the dots through --fd-scale-ink. The numerals, coordinates and viewBox are unchanged.
   - Ids, data-param-outer / data-param-inner, the value-tooltip and the readouts are unchanged.

8. O-AnalogEQ JS (D-02, the only behavioural line): updateKnobRotation writes `--fd-rot` instead of the old property. Update its comment. The ring hit test, drag, entry, reset and readout code are unchanged.

9. After-probe: the same script on the edited tree, into the same folder.
   - compare.json: 24+ pairs plus the hovered crop. Each after capture equals one settled before capture, and rectMaxDelta is 0.
   - Each `.knob-outer` / `.knob-inner` / `.dual-knob-container` / face-SVG rect has 0 delta.
   - Clearance: minDotClearance >= min(1.0, beforeMinDotClearance). 261209 measured 1.51 px.
   - Interaction equals the HEAD record. Outer drag turns only the ring's pointer, inner drag only the cap's pointer, and `.knob-outer` / `.knob-inner` stay `none`. n = 0.25 gives -67.5 +/- 0.5 deg on the moved layer only.
   - If any capture differs, localise it with the canvas diff. The likely causes are the index centring or the face SVG placement. Fix it in AnalogEQ's rules. If it is truly unavoidable, keep rects at 0 delta and quantify it in compare.json and the SUMMARY. If AnalogEQ cannot reach that, restore `plugins/O-AnalogEQ` (git restore) and still finish steps 10-11 for the module with the marker documented, then report.

10. Gates: check-ui-labels O-AnalogEQ (171), its ui_tip_render_check (429), check-i18n --strict-v2, the selftest (4/4).

11. Module commit (D-02), made BEFORE any used_by line is added.
    - module.yaml: version 1.1.0; add `fluted-dial-marker` to classes; add `--fd-ease`, `--fd-marker`, `--fd-marker-top`, `--fd-marker-h` and `--fd-marker-w` to tokens; add a changelog 1.1.0 entry dated 2026-12-10 (ring marker for concentric dual dials, --fd-ease, A-sibling and dual-dial docs; byte-compatible with 1.0.0, O-Tapestop / O-Comp proven pixel-identical without rebuild).
    - Registry, own lines only: the fluted-dial block's `version: 1.0.0` becomes 1.1.0 (edit THAT block's line; the file has many such lines), its classes list gains fluted-dial-marker, and the header becomes HEAD's version + 1 patch with last_updated 2026-12-10.
    - Commit with the 261210-h2m Task 1 step 15 temp-index recipe. Use a bash script with `set -euo pipefail` and brace-form `"${OLD}:path"`. Files: the four changed module files plus the registry blob, built from HEAD plus only these lines.
    - Message: `feat(modules/ui): fluted-dial 1.1.0 - ring marker (.fluted-dial-marker) for concentric dual dials, --fd-ease, A-sibling placement and dual-dial docs; O-Tapestop / O-Comp render pixel-identical against it without rebuild`.

12. AnalogEQ bookkeeping (D-06):
    - CMakeLists `set(OAEQ_VERSION 1.5.8)` becomes 1.5.9.
    - STATUS.md: the top frontmatter `version:` becomes 1.5.9. Leave the migrated continuation block as it is.
    - CHANGELOG top entry `## [1.5.9] - 2026-12-10`: a bold one-liner "Dials now drawn by the shared fluted-dial module 1.1.0. No visible change."; `### Changed` (ring = module rim with the new ring marker, gain cap = the module cap dial, dot ink from the module; renders identical to 1.5.8; no parameter, DSP, state or interaction change); `### Testing` (gate counts, renders at 920 x 220 1x/4x en/fr/zh-Hans in 4 states, pixel result, minimum clearance, interaction results).
    - PLUGINS.md O-AnalogEQ row: 1.5.9, 2026-12-10.
    - Add `O-AnalogEQ 1.5.9` to used_by in module.yaml and in the registry's fluted-dial block. The header becomes HEAD + 1 patch.

13. Build and install: ONE background command, `while pgrep -x ninja >/dev/null || pgrep -x cmake >/dev/null; do sleep 10; done; ./scripts/build-and-install.sh O-AnalogEQ`. Never pgrep -f. Then:
    - `auval -a | grep -i analogeq` lists O-AnalogEQ-dev;
    - `grep -a -c fluted-dial-marker` on `~/Library/Audio/Plug-Ins/Components/O-AnalogEQ-dev.component/Contents/MacOS/O-AnalogEQ-dev` is >= 1;
    - if the build left a tracked file modified (e.g. a configure-copied module JS), restore it.

14. Plugin commit, same recipe. Files: the AnalogEQ files in this task's list, module.yaml, the registry blob (HEAD + the used_by line + the header) and the PLUGINS.md blob (HEAD + this row). Message: `improve: O-AnalogEQ v1.5.9 - dual dials drawn by the shared fluted-dial module 1.1.0 (module ring with ring marker, module cap dial); renders pixel-identical to 1.5.8`.
    - Before each commit, re-check `git branch --show-current` and `git status --short`, and abort on any path under plugins/O-Orbit/libs/SAF.
    - Afterwards, `git show --stat HEAD` lists exactly the intended files, and `git diff -- modules/registry.yaml` shows only the foreign hunks.
    - No tag.
  </action>
  <verify>
    <automated>node modules/ui/fluted-dial/tools/dial-scale.js --selftest && L=$(node scripts/check-ui-labels.js --plugin O-AnalogEQ) && test "$(printf '%s\n' "$L" | grep -oE '^ *PASS' | wc -l)" -eq 171 && T=$(node plugins/O-AnalogEQ/tests/ui_tip_render_check.js) && test "$(printf '%s\n' "$T" | grep -oE '^ *PASS' | wc -l)" -eq 429 && node scripts/check-ui-labels.js --plugin O-Comp >/dev/null && node plugins/O-Comp/tests/ui_tip_render_check.js >/dev/null && node scripts/check-ui-labels.js --plugin O-Tapestop >/dev/null && node plugins/O-Tapestop/tests/ui_tooltip_clamp_check.js >/dev/null && node scripts/check-i18n.js --strict-v2 >/dev/null && test "$(grep -o 'fluted-dial-marker' modules/ui/fluted-dial/css/fluted-dial.css | wc -l)" -ge 1 && test "$(grep -o -- '--fd-ease' modules/ui/fluted-dial/css/fluted-dial.css | wc -l)" -ge 1 && grep -q 'A-lift' modules/ui/fluted-dial/README.md && test "$(grep -o 'class="[^"]*fluted-dial-marker' plugins/O-AnalogEQ/Source/ui/public/index.html | wc -l)" -eq 4 && test "$(grep -o 'class="[^"]*fluted-dial-cap' plugins/O-AnalogEQ/Source/ui/public/index.html | wc -l)" -eq 4 && test "$(grep -o 'class="[^"]*fluted-dial-scale' plugins/O-AnalogEQ/Source/ui/public/index.html | wc -l)" -eq 4 && test "$(grep -o -E 'knob-(cap|pointer|indicator|scale)|knob-outer-indicator|--knob-rot' plugins/O-AnalogEQ/Source/ui/public/index.html | wc -l)" -eq 0 && test "$(grep -o -- '--fd-rot' plugins/O-AnalogEQ/Source/ui/public/index.html | wc -l)" -ge 1 && grep -q 'modules/ui/fluted-dial/css/fluted-dial.css' plugins/O-AnalogEQ/CMakeLists.txt && grep -q '"/css/fluted-dial.css"' plugins/O-AnalogEQ/Source/PluginEditor.cpp && grep -q 'set(OAEQ_VERSION 1.5.9)' plugins/O-AnalogEQ/CMakeLists.txt && test "$(grep -c '^## \[1.5.9\]' plugins/O-AnalogEQ/CHANGELOG.md)" -eq 1 && node -e 'const p=(n)=>require("./plugins/"+n+"/.planning/improvements/261210-fluted-dial/"+(n==="O-AnalogEQ"?"":"module-1.1.0-compat/")+"compare.json");const t=p("O-Tapestop"),c=p("O-Comp"),a=p("O-AnalogEQ");process.exit(t.compared>=36&&t.differing.length===0&&c.compared>=6&&c.differing.length===0&&a.compared>=24&&a.rectMaxDelta===0&&a.minDotClearance>=Math.min(1.0,a.beforeMinDotClearance)-0.001?0:1)' && git diff --quiet HEAD -- plugins/O-Tapestop plugins/O-Comp && MY="$(git show HEAD:modules/ui/fluted-dial/module.yaml)" && printf '%s\n' "$MY" | grep -q '^version: 1.1.0' && REG="$(git show HEAD:modules/registry.yaml)" && printf '%s\n' "$REG" | awk '/name: fluted-dial/{f=1} f&&/plugin: O-AnalogEQ/{print; exit}' | grep -q 'O-AnalogEQ' && auval -a | grep -qi 'analogeq' && test "$(grep -a -c 'fluted-dial-marker' "$HOME/Library/Audio/Plug-Ins/Components/O-AnalogEQ-dev.component/Contents/MacOS/O-AnalogEQ-dev")" -ge 1</automated>
    Gate baselines:
    - selftest exit [HEAD=0 EXPECT==0 GUARD MUTATION: regenerate one O-Marimba scale SVG with the generator; its viewBox changes and the selftest FAILs "no reference svg"].
    - check-ui-labels O-AnalogEQ PASS lines [HEAD=171 EXPECT==171 GUARD MUTATION: delete the /css/fluted-dial.css getResource branch; serve-ui 404s it and "every requested resource was served" fails].
    - ui_tip_render_check O-AnalogEQ PASS lines [HEAD=429 EXPECT==429 GUARD MUTATION: drop pointer-events none from the module cap rule; the tip check's dual-knob pointer-events assertion fails].
    - Witness gates exit [HEAD=0 EXPECT==0 GUARD MUTATION: remove the /css/fluted-dial.css getResource branch from O-Comp; check-ui-labels O-Comp fails "every requested resource was served"].
    - check-i18n exit [HEAD=0 EXPECT==0 GUARD MUTATION: drop O-AnalogEQ's /js/i18n.js getResource branch; assertion 8 fails].
    - Module CSS marker [HEAD=0 EXPECT>=1]; --fd-ease [HEAD=0 EXPECT>=1]; README A-lift (lci's text, kept) [HEAD=absent EXPECT==present].
    - AnalogEQ markup marker [HEAD=0 EXPECT==4], cap [HEAD=0 EXPECT==4], scale class [HEAD=0 EXPECT==4].
    - Old-class regex occurrences in AnalogEQ index.html [HEAD=21 EXPECT==0].
    - --fd-rot [HEAD=0 EXPECT>=1]; CMake path [HEAD=0 EXPECT>=1]; getResource url [HEAD=0 EXPECT>=1]; OAEQ_VERSION 1.5.9 [HEAD=0 EXPECT>=1]; [1.5.9] heading [HEAD=0 EXPECT==1].
    - `version: 1.1.0` line in the committed module.yaml [HEAD=absent EXPECT==present]; O-AnalogEQ in the committed fluted-dial used_by [HEAD=absent EXPECT==present].
    - Installed binary marker count [HEAD=0 EXPECT>=1].
    - Witnesses unedited [EXPECT git diff empty].
    - Probe JSON: the witnesses have 0 differing; AnalogEQ rect delta 0 and clearance no worse than HEAD. Any AnalogEQ pixel difference is listed in compare.json and the SUMMARY with pixels, max channel delta and bbox.
  </verify>
  <done>fluted-dial 1.1.0 is committed: the marker rule, --fd-ease, A-sibling and dual-dial docs, with lci's A-lift text kept. O-Tapestop and O-Comp are proven pixel-identical against it without a rebuild. O-AnalogEQ 1.5.9 draws all four dual dials through the module with rects at 0 delta and pixels identical (or quantified). Its gates equal baseline. It is installed, auval lists it, the binary carries the marker rule, and two temp-index commits are on main. No tag.</done>
</task>

<task type="auto">
  <name>Task 2: O-AnalogSaturation 2.0.4 - re-point INTENSITY and DRIVE onto the module, pixel-identical to 2.0.3 (mandatory), build, install, commit</name>
  <files>plugins/O-AnalogSaturation/CMakeLists.txt, plugins/O-AnalogSaturation/Source/PluginEditor.cpp, plugins/O-AnalogSaturation/Source/ui/public/index.html, plugins/O-AnalogSaturation/CHANGELOG.md, plugins/O-AnalogSaturation/.planning/STATUS.md, PLUGINS.md, modules/ui/fluted-dial/module.yaml, modules/registry.yaml</files>
  <precondition>Task 1's two commits are on main (module.yaml at HEAD reads 1.1.0). `git status --short -- plugins/O-AnalogSaturation PLUGINS.md` prints nothing tracked. Otherwise halt.</precondition>
  <action>
<!-- planner-discipline-allow: knob-cap -->
<!-- planner-discipline-allow: knob-pointer -->
<!-- planner-discipline-allow: knob-indicator -->
<!-- planner-discipline-allow: knob-scale -->
<!-- planner-discipline-allow: --knob-rot -->
Implements D-01 / D-02 / D-05 / D-06 for the plugin the look came from. Acceptance is mandatory pixel identity to its own 2.0.3 render.

0. Backup O-AnalogSaturation 2.0.3 (backup template + verify-backup).
   - Re-run check-ui-labels (87) and ui_tip_render_check (43).
   - With the Task 1 probe on the unmodified tree, capture into `plugins/O-AnalogSaturation/.planning/improvements/261210-fluted-dial/` (settled pairs):
     - the default page and "settings popover open" x en/fr/zh-Hans x 1x/4x;
     - a focus-ring 4x crop (Tab until INTENSITY has focus-visible);
     - a 4x crop of each dial.
   - HEAD interaction record:
     - drag 40 px up on each dial;
     - `sliders.get('INTENSITY')` / `sliders.get('DRIVE')`.setNormalisedValue(0 / 0.25 / 1), recording the pointer angle and the dial / cap transforms;
     - double-click entry (INTENSITY opens its field on the container chip, DRIVE likewise);
     - wheel and arrow keys on each dial;
     - Alt-click, where the page handles it (record what it does at HEAD).

1. Wiring:
   - CMakeLists.txt: append the module CSS path after the four eb-garamond lines of O-AnalogSaturation_UIResources, with a comment line that names no file and has no parentheses.
   - PluginEditor.cpp: add a one-line branch in the file's own helper form, after the EBGaramond-Bold branch and before the not-found log line: `if (url == "/css/fluted-dial.css") return makeResource(BinaryData::fluteddial_css, BinaryData::fluteddial_cssSize, "text/css; charset=utf-8");`.
   - index.html: add the module stylesheet link directly after the eb-garamond link, before `<style>`.

2. CSS (D-05: palette tokens; D-02: the module draws).
   a. In `:root`, add a commented group: `--fd-flute-a: var(--wheat-2); --fd-flute-b: var(--flute); --fd-rim: var(--walnut); --fd-cap-hi: var(--wheat-hi); --fd-cap: var(--wheat); --fd-cap-lo: var(--wheat-3); --fd-cap-edge: rgba(var(--walnut-rgb), 0.7); --fd-ink: var(--ink);`.
   b. `.knob`: keep width / height 100%, border-radius, position relative and cursor. Delete its background, border and box-shadow. Add the 90 px geometry: `--fd-flute: 6deg; --fd-shadow: 0 4px 7px rgba(var(--black-rgb), 0.35), inset 0 0 3px rgba(var(--black-rgb), 0.3); --fd-cap-inset: 7.5px; --fd-index-top: 11.5px; --fd-index-h: 18px; --fd-index-w: 3px;`. Rewrite its v2.0.1 comment without old class names.
   c. `.knob.knob--small`: replace its background and box-shadow with `--fd-flute: 7.5deg; --fd-shadow: 0 3px 5px rgba(var(--black-rgb), 0.35), inset 0 0 2px rgba(var(--black-rgb), 0.3); --fd-cap-inset: 4.5px; --fd-index-top: 7px; --fd-index-h: 11px; --fd-index-w: 2.5px;`. Every value is in px (decision 4a). Keep its 24-flutes comment and the `.knob.knob--small:focus-visible` rule.
   d. Delete the rules for the old cap, the pointer, the index (the line), the scale, the scale circle fill, and the two small-dial descendant rules for cap and index. The module and tokens now carry every one of their declarations.
   e. Scale placement (A-sibling, decision 4b): `.knob-container > svg.fluted-dial-scale { left: -14px; top: -14px; width: 118px; height: 118px; transform: none; }` and, after it, `.drive-container > svg.fluted-dial-scale { left: -10px; top: -10px; width: 70px; height: 70px; }`. These are 2.0.3's values verbatim. Update the dot-scale comment.
   f. The `.knob-value-input*` and `.knob-label` / `.drive-label` rules are untouched.

3. Markup:
   - Each scale SVG's class becomes `fluted-dial-scale`. The DRIVE SVG drops its small modifier. The viewBox and circles stay byte-identical, so the selftest finds them.
   - Each dial gains `fluted-dial`: `class="knob fluted-dial"` and `class="knob knob--small fluted-dial"`. Id, tabindex, role and aria are unchanged.
   - The children become `fluted-dial-cap` and `fluted-dial-pointer > fluted-dial-index`.

4. JS (D-02): the two rotation writes (intensity and drive update functions) set `--fd-rot`. Nothing else changes. js/i18n.js is NOT edited; its historical comment stays.

5. After-probe into the same folder.
   - compare.json: compared >= 12 plus the crops. `differing` must be EMPTY. rectMaxDelta is 0. minDotClearance >= min(1.0, beforeMinDotClearance); measure the full-frame border by its border band.
   - Interaction equals the HEAD record, with dial and cap transforms `none`.
   - A non-empty `differing` is a failure. Localise it with the canvas diff and fix it in this plugin's rules: a missing px token, specificity, or the order of the stylesheet link. Never accept it.
   - If identity cannot be reached, restore plugins/O-AnalogSaturation and report (rollout rule).

6. Gates: check-ui-labels O-AnalogSaturation (87), ui_tip_render_check (43), check-i18n --strict-v2, selftest 4/4.

7. Bookkeeping (D-06):
   - CMakeLists `VERSION 2.0.3` becomes 2.0.4.
   - STATUS.md: version 2.0.4, last_updated 2026-12-10.
   - CHANGELOG `## [2.0.4] - 2026-12-10`: bold "Dials now drawn by the shared fluted-dial module 1.1.0. No visible change."; `### Changed` (the dial this module was made from now loads it, so later fixes reach it; renders pixel-identical to 2.0.3; no parameter, DSP, state or interaction change); `### Testing` (gate counts, 600 x 450 renders 1x/4x en/fr/zh-Hans in 2 states, 0 differing pixels, rect delta 0, clearance, interaction).
   - PLUGINS.md row: 2.0.4, 2026-12-10.
   - Add `O-AnalogSaturation 2.0.4` to used_by in module.yaml and the registry fluted-dial block. The registry header becomes HEAD + 1 patch.

8. Build and install exactly as Task 1 step 13, with O-AnalogSaturation:
   - `auval -a | grep -i analogsaturation`;
   - `grep -a -c fluted-dial-pointer` on `~/Library/Audio/Plug-Ins/Components/O-AnalogSaturation-dev.component/Contents/MacOS/O-AnalogSaturation-dev` >= 1.

9. Commit with the Task 1 recipe. Files: the tracked AnalogSaturation files in this list, module.yaml, the registry blob and the PLUGINS.md row blob. Message: `improve: O-AnalogSaturation v2.0.4 - dials drawn by the shared fluted-dial module 1.1.0 (the module's origin now consumes it); renders pixel-identical to 2.0.3`. No tag.
  </action>
  <verify>
    <automated>node modules/ui/fluted-dial/tools/dial-scale.js --selftest && L=$(node scripts/check-ui-labels.js --plugin O-AnalogSaturation) && test "$(printf '%s\n' "$L" | grep -oE '^ *PASS' | wc -l)" -eq 87 && T=$(node plugins/O-AnalogSaturation/tests/ui_tip_render_check.js) && test "$(printf '%s\n' "$T" | grep -oE '^ *PASS' | wc -l)" -eq 43 && node scripts/check-i18n.js --strict-v2 >/dev/null && test "$(grep -o 'class="[^"]*fluted-dial-scale' plugins/O-AnalogSaturation/Source/ui/public/index.html | wc -l)" -eq 2 && test "$(grep -o 'class="[^"]*fluted-dial-cap' plugins/O-AnalogSaturation/Source/ui/public/index.html | wc -l)" -eq 2 && test "$(grep -o -E 'knob-(cap|pointer|indicator|scale)|knob-outer-indicator|--knob-rot' plugins/O-AnalogSaturation/Source/ui/public/index.html | wc -l)" -eq 0 && test "$(grep -o -- '--fd-rot' plugins/O-AnalogSaturation/Source/ui/public/index.html | wc -l)" -ge 2 && grep -q 'modules/ui/fluted-dial/css/fluted-dial.css' plugins/O-AnalogSaturation/CMakeLists.txt && grep -q '"/css/fluted-dial.css"' plugins/O-AnalogSaturation/Source/PluginEditor.cpp && grep -q 'VERSION 2.0.4' plugins/O-AnalogSaturation/CMakeLists.txt && test "$(grep -c '^## \[2.0.4\]' plugins/O-AnalogSaturation/CHANGELOG.md)" -eq 1 && node -e 'const s=require("./plugins/O-AnalogSaturation/.planning/improvements/261210-fluted-dial/compare.json");process.exit(s.compared>=12&&s.differing.length===0&&s.rectMaxDelta===0&&s.minDotClearance>=Math.min(1.0,s.beforeMinDotClearance)-0.001?0:1)' && REG="$(git show HEAD:modules/registry.yaml)" && printf '%s\n' "$REG" | awk '/name: fluted-dial/{f=1} f&&/plugin: O-AnalogSaturation/{print; exit}' | grep -q 'O-AnalogSaturation' && auval -a | grep -qi 'analogsaturation' && test "$(grep -a -c 'fluted-dial-pointer' "$HOME/Library/Audio/Plug-Ins/Components/O-AnalogSaturation-dev.component/Contents/MacOS/O-AnalogSaturation-dev")" -ge 1</automated>
    Gate baselines:
    - selftest [HEAD=0 EXPECT==0 GUARD MUTATION: regenerate the INTENSITY scale with the generator; its viewBox becomes -58 and the selftest FAILs "no reference svg"].
    - check-ui-labels PASS lines [HEAD=87 EXPECT==87 GUARD MUTATION: delete the /css/fluted-dial.css getResource branch; "every requested resource was served" fails]; ui_tip_render_check PASS lines [HEAD=43 EXPECT==43 GUARD MUTATION: drop the getResource branch; check [10] "every requested resource was served" fails]; check-i18n exit [HEAD=0 EXPECT==0 GUARD MUTATION: drop O-AnalogSaturation's /js/i18n.js getResource branch; assertion 8 fails].
    - Scale class [HEAD=0 EXPECT==2]; cap class [HEAD=0 EXPECT==2]; old-class regex occurrences [HEAD=23 EXPECT==0]; --fd-rot [HEAD=0 EXPECT>=2].
    - CMake path [HEAD=0 EXPECT>=1]; getResource url [HEAD=0 EXPECT>=1]; VERSION 2.0.4 [HEAD=0 EXPECT>=1]; [2.0.4] heading [HEAD=0 EXPECT==1].
    - Committed used_by [HEAD=absent EXPECT==present]; installed binary class [HEAD=0 EXPECT>=1].
    - compare.json differing [EXPECT==0, mandatory]; rect delta [EXPECT==0].
  </verify>
  <done>O-AnalogSaturation 2.0.4 draws both dials through fluted-dial 1.1.0. Every render is pixel-identical to its settled 2.0.3 capture and rects have 0 delta. Interaction is unchanged, gates read 87 / 43 / pass and the selftest is 4/4. It is installed, auval lists it, and there is one temp-index commit. No tag.</done>
</task>

<task type="auto">
  <name>Task 3: O-Marimba 1.16.7 - re-point the nine dials onto the module (scale stays outside the hover lift, effect units untouched), probes over 5 states, build, install, commit</name>
  <files>plugins/O-Marimba/CMakeLists.txt, plugins/O-Marimba/Source/PluginEditor.cpp, plugins/O-Marimba/Source/ui/public/index.html, plugins/O-Marimba/Source/ui/public/js/app.js, plugins/O-Marimba/CHANGELOG.md, plugins/O-Marimba/.planning/STATUS.md, PLUGINS.md, modules/ui/fluted-dial/module.yaml, modules/registry.yaml</files>
  <precondition>The Task 2 commit is on main. `git status --short -- plugins/O-Marimba PLUGINS.md` prints nothing tracked. Otherwise halt.</precondition>
  <action>
<!-- planner-discipline-allow: knob-indicator -->
<!-- planner-discipline-allow: knob-scale -->
Implements D-01 / D-02 / D-04 / D-05 / D-06 for O-Marimba. Its three effect-unit modules (analog-eq-unit, compressor-unit, reverb-unit) draw their own knobs with their own classes. They are batch M: nothing under modules/effects is edited, and the EFFECTS renders are the guard.

0. Backup O-Marimba 1.16.6. Re-run check-ui-labels (213).
   - Capture the before set into `plugins/O-Marimba/.planning/improvements/261210-fluted-dial/` (settled pairs): the default SOUND page, "tuning tab", "custom (Scala) mode", "settings popover" and "effects tab", x en/fr/zh-Hans x 1x/4x.
   - Crops at 4x: a hovered OUTPUT dial (the 1.02 lift), the SOUND row and the A4 REF dial.
   - HEAD interaction record:
     - drag 40 px up on MALLET and OUTPUT;
     - `sliders.get('MALLET_HARDNESS')` / `sliders.get('OUTPUT_GAIN')` / `sliders.get('REFERENCE_PITCH')`.setNormalisedValue(0 / 0.25 / 1), recording the indicator angles and the knob transform at rest;
     - double-click entry;
     - Alt-click (the generic stub cannot seed paramDefaults; record what happens, as 261209 did);
     - wheel (no knob handler at HEAD).

1. Wiring, in the file's own shapes:
   - CMakeLists: append the module CSS path after the eb-garamond lines of OMarimba_UIResources, with a comment line that names no file and has no parentheses.
   - PluginEditor.cpp: a brace-form `/css/fluted-dial.css` branch with `BinaryData::fluteddial_css`, after the EBGaramond-Bold branch and before the not-found log.
   - index.html: the module stylesheet link directly after the eb-garamond link, before `<style>`.

2. CSS (D-05: palette tokens):
   a. In `:root`, add a commented group: `--fd-flute-a: var(--knob-tan); --fd-flute-b: var(--knob-ring); --fd-rim: var(--brown-border); --fd-cap-hi: var(--bg-cream); --fd-cap: var(--knob-wheat); --fd-cap-lo: var(--knob-shade); --fd-ink: var(--brown-text); --fd-turn: 0s;`. The 1.16.6 indicator had no transition. Cap edge and shadow equal the module fallbacks.
   b. `.knob`: keep 60x60, border-radius, position relative and cursor. Delete border, background and box-shadow. Add `--fd-flute: 6deg; --fd-cap-inset: 5.5px; --fd-index-top: 8px; --fd-index-h: 13px; --fd-index-w: 2.5px; --fd-rot: -135deg;`. The last token is the pre-JS rest angle the old indicator rule hard-coded.
   c. `.knob.small`: keep 48x48 and the 3.5 px margin, and its comment. Replace its background with `--fd-flute: 7.5deg; --fd-cap-inset: 4.5px; --fd-index-top: 7px; --fd-index-h: 10px;`.
   d. Delete the cap pseudo-element rules (`.knob::before`, `.knob.small::before`), the indicator rule and its ::before, and the small indicator ::before rule.
   e. Add `.knob .fluted-dial-index { transform: none; margin-left: -1.25px; }`, with the margin-centring comment (decision 4c).
   f. Keep `.knob:hover { transform: scale(1.02); }` as it is. The scale is outside the knob, so D-04 holds.
   g. Scale placement (A-sibling, decision 4b):
      - the old scale rule becomes `.knob-container > svg.fluted-dial-scale { position: absolute; width: 64px; height: 64px; left: calc(50% - 32px); top: -4.5px; transform: none; overflow: visible; pointer-events: none; }`;
      - the large modifier becomes `.output-section > .knob-container > svg.fluted-dial-scale { width: 78px; height: 78px; left: calc(50% - 39px); top: -9px; }`;
      - delete the scale circle fill rule (the module paints it through --fd-ink).
   h. Rewrite the v1.16.6 comments without old class names. Leave the `.knob-col-*` pins, `.knob-label`, `.knob-sublabel` and `.knob-value-input` untouched.

3. Markup, for all 9 dials (MALLET, MATERIAL, RESONANCE, STRIKE, DAMPING, TONE, VELOCITY, OUTPUT, A4 REF):
   - Each scale SVG's class becomes `fluted-dial-scale`. OUTPUT drops the large modifier. The viewBox and circles stay byte-identical, which keeps the selftest.
   - Each knob gains `fluted-dial` (`class="knob small fluted-dial"` / `class="knob fluted-dial"`), with its id unchanged.
   - Its children become `<div class="fluted-dial-cap"></div>` then `<div class="fluted-dial-pointer" id="<same>-indicator"><div class="fluted-dial-index"></div></div>`. The real divs replace the two pseudo-elements in the same paint order.
   - The EFFECTS tab markup is untouched.

4. JS (D-02): in js/app.js updateKnobIndicator, the inline transform write becomes `indicator.style.setProperty('--fd-rot', `${angle}deg`)`. The angle formula, every indicator lookup by id and every handler stay.

5. After-probe into the same folder.
   - compare.json: compared >= 30 plus the crops; rectMaxDelta 0. No differing entry for any effects-tab file (EFFECTS must be pixel-identical). minDotClearance >= min(1.0, beforeMinDotClearance); 261209 measured 1.02 px, STRIKE vs the MALLET readout.
   - The hovered-OUTPUT crop equals the before crop: the dots stay still while the body lifts.
   - Interaction equals the HEAD record: drag turns only `.fluted-dial-pointer`, and the cap's computed transform is `none` with the mouse parked. n = 0.25 gives -67.5 +/- 0.5 deg.
   - Any SOUND / TUNING difference is localised and fixed in Marimba's rules. If it is truly unavoidable, it is quantified in compare.json and the SUMMARY, with rects at 0. A difference on the effects tab is a failure: restore and report.

6. Gates: check-ui-labels O-Marimba (213), check-i18n --strict-v2, selftest 4/4. Marimba has no plugin-local ui_* test.

7. Bookkeeping (D-06):
   - CMakeLists `VERSION 1.16.6` becomes 1.16.7.
   - STATUS.md: version 1.16.7, last_updated 2026-12-10.
   - CHANGELOG `## [1.16.7] - 2026-12-10`: bold "Dials now drawn by the shared fluted-dial module 1.1.0. No visible change."; `### Changed` (nine dials load the module; the dot scales stay outside the hover lift; EFFECTS-tab units unchanged; no parameter, DSP, state or interaction change); `### Testing` (gates, 600 x 400 renders 1x/4x en/fr/zh-Hans in 5 states, the pixel result, clearance, interaction).
   - PLUGINS.md row: 1.16.7, 2026-12-10.
   - Add `O-Marimba 1.16.7` to used_by in module.yaml and the registry. The registry header becomes HEAD + 1 patch.

8. Build and install as Task 1 step 13 with O-Marimba:
   - `auval -a | grep -i marimba` lists aumu OuMa;
   - `grep -a -c fluted-dial-pointer` on `~/Library/Audio/Plug-Ins/Components/O-Marimba-dev.component/Contents/MacOS/O-Marimba-dev` >= 1.

9. Commit with the Task 1 recipe. Files: the tracked Marimba files in this list, module.yaml, the registry blob and the PLUGINS.md row blob. Message: `improve: O-Marimba v1.16.7 - dials drawn by the shared fluted-dial module 1.1.0 (scales stay outside the hover lift; effect units untouched); renders pixel-identical to 1.16.6`. No tag. Write the SUMMARY; do not commit it.
  </action>
  <verify>
    <automated>node modules/ui/fluted-dial/tools/dial-scale.js --selftest && L=$(node scripts/check-ui-labels.js --plugin O-Marimba) && test "$(printf '%s\n' "$L" | grep -oE '^ *PASS' | wc -l)" -eq 213 && node scripts/check-i18n.js --strict-v2 >/dev/null && test "$(grep -o 'class="[^"]*fluted-dial-scale' plugins/O-Marimba/Source/ui/public/index.html | wc -l)" -eq 9 && test "$(grep -o 'class="[^"]*fluted-dial-cap' plugins/O-Marimba/Source/ui/public/index.html | wc -l)" -eq 9 && test "$(grep -o 'class="[^"]*fluted-dial-pointer' plugins/O-Marimba/Source/ui/public/index.html | wc -l)" -eq 9 && test "$(grep -o -E 'knob-(cap|pointer|indicator|scale)|knob-outer-indicator|--knob-rot' plugins/O-Marimba/Source/ui/public/index.html | wc -l)" -eq 0 && test "$(grep -o -- '--fd-rot' plugins/O-Marimba/Source/ui/public/js/app.js | wc -l)" -ge 1 && git diff --quiet HEAD -- modules/effects && grep -q 'modules/ui/fluted-dial/css/fluted-dial.css' plugins/O-Marimba/CMakeLists.txt && grep -q '"/css/fluted-dial.css"' plugins/O-Marimba/Source/PluginEditor.cpp && grep -q 'VERSION 1.16.7' plugins/O-Marimba/CMakeLists.txt && test "$(grep -c '^## \[1.16.7\]' plugins/O-Marimba/CHANGELOG.md)" -eq 1 && node -e 'const m=require("./plugins/O-Marimba/.planning/improvements/261210-fluted-dial/compare.json");process.exit(m.compared>=30&&m.rectMaxDelta===0&&!m.differing.some(d=>/effects/.test(d.file))&&m.minDotClearance>=Math.min(1.0,m.beforeMinDotClearance)-0.001?0:1)' && REG="$(git show HEAD:modules/registry.yaml)" && printf '%s\n' "$REG" | awk '/name: fluted-dial/{f=1} f&&/plugin: O-Marimba/{print; exit}' | grep -q 'O-Marimba' && auval -a | grep -qi 'marimba' && test "$(grep -a -c 'fluted-dial-pointer' "$HOME/Library/Audio/Plug-Ins/Components/O-Marimba-dev.component/Contents/MacOS/O-Marimba-dev")" -ge 1</automated>
    Gate baselines:
    - selftest [HEAD=0 EXPECT==0 GUARD MUTATION: delete one circle from the MALLET scale SVG (the first -32 -32 64 64 viewBox); the selftest FAILs "Marimba small 48/29.5: circle N differs"]; check-ui-labels PASS lines [HEAD=213 EXPECT==213 GUARD MUTATION: delete the /css/fluted-dial.css getResource branch; "every requested resource was served" fails]; check-i18n exit [HEAD=0 EXPECT==0 GUARD MUTATION: drop O-Marimba's /js/i18n.js getResource branch; assertion 8 fails].
    - Scale class [HEAD=0 EXPECT==9]; cap class [HEAD=0 EXPECT==9]; pointer class [HEAD=0 EXPECT==9].
    - Old-class regex occurrences in index.html [HEAD=26 EXPECT==0]; --fd-rot in app.js [HEAD=0 EXPECT>=1]; modules/effects unedited [EXPECT git diff empty].
    - CMake path [HEAD=0 EXPECT>=1]; getResource url [HEAD=0 EXPECT>=1]; VERSION 1.16.7 [HEAD=0 EXPECT>=1]; [1.16.7] heading [HEAD=0 EXPECT==1].
    - Committed used_by [HEAD=absent EXPECT==present]; installed binary class [HEAD=0 EXPECT>=1].
    - compare.json: effects-tab differing [EXPECT==0]; rect delta [EXPECT==0]. Any other differing entry is quantified in the SUMMARY.
  </verify>
  <done>O-Marimba 1.16.7 draws its nine dials through fluted-dial 1.1.0. The scales stay still under the 1.02 hover lift, and the EFFECTS tab is pixel-identical and untouched. SOUND / TUNING are pixel-identical (or quantified) with 0 px rect delta. Interaction is unchanged, the gates read 213 / pass and the selftest is 4/4. It is installed, auval lists it, and there is one temp-index commit. No tag. The SUMMARY is written, with every compare.json result and absolute screenshot paths.</done>
</task>

</tasks>

<threat_model>
## Trust Boundaries

| Boundary | Description |
|----------|-------------|
| C++ editor -> WebView | Parameter values already cross through the JUCE relays. This item adds one static stylesheet served from each binary, and no new input |

## STRIDE Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation Plan |
|-----------|----------|-----------|----------|-------------|-----------------|
| T-261210-lcj-01 | Tampering | getResource `/css/fluted-dial.css` branch (O-AnalogEQ, O-AnalogSaturation, O-Marimba) | low | accept | Exact-match literal URL serving a compiled-in byte array, the same shape as the existing eb-garamond branches. No path is built from the URL and there is no filesystem access |
| T-261210-lcj-02 | Denial of service | `--fd-rot` writes (updateKnobRotation, the two AnalogSaturation update functions, Marimba updateKnobIndicator) | low | accept | Derived from relay-clamped 0..1 values as before. An invalid value is rejected by the browser and leaves the previous angle, as the old property / transform writes did |
| T-261210-lcj-03 | Tampering | shared-checkout commits (foreign registry hunks, O-AmbiComp, agent-memory) | medium | mitigate | Temp-index commits built from HEAD with only this item's paths. Registry and PLUGINS.md blobs are rebuilt from HEAD plus own lines, update-ref is guarded on the old HEAD, and branch / status are re-checked before each commit. The SAF submodule guard applies, and `git diff -- modules/registry.yaml` shows only the foreign hunks afterwards |
| T-261210-lcj-SC | Tampering | npm/pip/cargo installs | high | accept | No package is installed. Probes use the Playwright that serve-ui resolvePlaywright finds, and pixel diffs run on a canvas inside the headless page |
</threat_model>

<verification>
- All three tasks' automated verify lines exit 0.
- `git log --oneline` shows four commits from this item after lci's: fluted-dial 1.1.0, O-AnalogEQ 1.5.9, O-AnalogSaturation 2.0.4 and O-Marimba 1.16.7.
- `git tag --points-at` prints nothing for any of them. `git diff -- modules/registry.yaml` shows only the foreign hunks. O-AmbiComp, agent-memory and the glossary scripts stay uncommitted.
- The pixel proofs: O-Tapestop / O-Comp compat has 0 differing (no rebuild); O-AnalogSaturation has 0 differing (mandatory); O-AnalogEQ and O-Marimba have 0 differing or quantified with rect delta 0; the Marimba EFFECTS tab has 0 differing.
- The registry fluted-dial block reads version 1.1.0, with used_by O-Tapestop (lci's version), O-Comp 1.11.5, O-AnalogEQ 1.5.9, O-AnalogSaturation 2.0.4 and O-Marimba 1.16.7.
</verification>

<success_criteria>
- fluted-dial 1.1.0 ships the ring marker and --fd-ease with every 1.0.0 rule computing the same values, keeps lci's A-lift docs, and documents A-sibling and the concentric dual dial.
- The three hand ports load the module, with no visible change: pixel-identical renders (mandatory for O-AnalogSaturation) and 0 px rect delta everywhere. Interaction is unchanged.
- Each plugin is patch-bumped, CHANGELOG / STATUS / PLUGINS.md / used_by are updated, it is built and installed, and auval lists it. There are four path-scoped temp-index commits and no tag.
</success_criteria>

<output>
Create `.planning/quick/261210-lcj-fluted-dial-rollout-0-hand-ports-onto-module/261210-lcj-SUMMARY.md` when done. Do not commit it; the coordinator does.
</output>
