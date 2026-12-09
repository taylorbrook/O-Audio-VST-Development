---
phase: quick-261209-mey
plan: 01
type: execute
wave: 1
depends_on: []
files_modified:
  - plugins/O-AnalogEQ/Source/ui/public/index.html
  - plugins/O-AnalogEQ/Source/ui/public/js/i18n.js
  - plugins/O-AnalogEQ/CMakeLists.txt
  - plugins/O-AnalogEQ/CHANGELOG.md
  - plugins/O-AnalogEQ/.planning/STATUS.md
  - plugins/O-Marimba/Source/ui/public/index.html
  - plugins/O-Marimba/Source/ui/public/js/app.js
  - plugins/O-Marimba/CMakeLists.txt
  - plugins/O-Marimba/CHANGELOG.md
  - plugins/O-Marimba/.planning/STATUS.md
  - plugins/O-Marimba/NOTES.md
  - PLUGINS.md
autonomous: true
requirements: [QUICK-261209-mey]

estimate:
  tokens: 110000
  raw_tokens: 110000
  tasks: 2
  confidence: low

must_haves:
  truths:
    - "D-01/D-02/D-04: O-AnalogEQ 1.5.8 and O-Marimba 1.16.6 each show the fan-window VU meter (cream fan window, leaf outline, one dark-green hairline needle, dial-cap hub, rust above 0 dB) in the slot their round meter used, with a face REDRAWN for their existing -60..+3 dB range: AnalogEQ 12 dots (-60 -50 -40 -30 -20 -15 -10 -7 -5 -3 0 +3) and numerals 60 40 20 10 0; Marimba 10 dots (-60 -50 -40 -30 -20 -15 -10 -5 0 +3) and numerals 60 20 0"
    - "The readings do not change: mapDBToAngle stays linear in dB over -60..+3 with the same clamp; only the sweep's end angles move from +/-90 to +/-37 deg to fit the fan, so every level sits at the same fraction of the sweep as before"
    - "The dots are registered to the needle: forced to 0, -20 and -60 dB (rest) the rendered needle angle is within 0.2 deg of the matching data-db dot (33.48, 9.98 and -37.00 deg about the pivot)"
    - "Ballistics unchanged: attack 0.5, decay 0.08, 0.15 s ease-out transition, and the rest snap kept at the same 1.1 % of the sweep (2.0 deg of 180 becomes 0.822 deg of 74)"
    - "D-02/D-03: every dial in both plugins has a fluted rim, a smooth cap and a turning index mark; the dial body and its lighting no longer rotate; a dot scale prints the 270 deg travel with larger dots at 0/50/100 %"
    - "No dot touches a caption, value readout, numeral or neighbouring control at the native frame (920x220 / 600x400), in en, fr and zh-Hans"
    - "Drag, wheel, double-click value entry, Alt-click reset, hover tips and i18n behave exactly as before; check-ui-labels, check-i18n --strict-v2 and (AnalogEQ) ui_tip_render_check pass"
    - "O-Marimba EFFECTS tab (shared-module EQ/COMP/REVERB strips) renders identically before and after"
    - "Each plugin is built, installed via build-and-install.sh and listed by auval; one path-scoped commit per plugin on main; no tag"
  artifacts:
    - path: plugins/O-AnalogEQ/Source/ui/public/index.html
      provides: "fan-window VU redrawn for -60..+3 (svg.vu-fan, 12 data-db dots, VU_MIN_ANGLE -37), fluted dual knobs (--knob-rot layers), 4 x 11-dot scales (g.knob-dots)"
    - path: plugins/O-Marimba/Source/ui/public/index.html
      provides: "fan-window VU redrawn for -60..+3 (10 data-db dots), fluted knobs, 9 svg.knob-scale dot scales, --rust / --knob-shade tokens"
    - path: plugins/O-Marimba/Source/ui/public/js/app.js
      provides: "same linear mapDBToAngle with +/-37 deg end angles, scaled snap, CSS-transform needle"
    - path: plugins/O-AnalogEQ/CHANGELOG.md
      provides: "## [1.5.8] - 2026-12-09 entry"
    - path: plugins/O-Marimba/CHANGELOG.md
      provides: "## [1.16.6] - 2026-12-09 entry"
  key_links:
    - from: plugins/O-AnalogEQ/Source/ui/public/index.html
      to: plugins/O-AnalogEQ/Source/ui/public/index.html
      via: "updateKnobRotation() sets --knob-rot on .knob-outer / .knob-inner; inherited by .knob-outer-indicator / .knob-pointer (the only layers that rotate)"
    - from: plugins/O-AnalogEQ/Source/ui/public/index.html
      to: plugins/O-AnalogEQ/Source/PluginEditor.cpp
      via: "outputLevel backend event -> linear mapDBToAngle (-60..+3 -> -37..+37 deg) -> #vu_needle style.transform; dots placed on the same law"
    - from: plugins/O-Marimba/Source/ui/public/js/app.js
      to: plugins/O-Marimba/Source/ui/public/index.html
      via: "#vu-needle (now the SVG <g>) and the nine #*-indicator ids (now full-size rotating layers)"
    - from: plugins/O-Marimba/Source/ui/public/js/i18n.js
      to: plugins/O-Marimba/Source/ui/public/index.html
      via: "tip row ['#vu-needle','level-meter','.vu-meter'] must still resolve: id kept on the <g>, .vu-meter stays hoverable"
---

<objective>
Port the O-AnalogSaturation v2.0.1 dial look (fluted rim, smooth cap, turning ink index, dot scale, non-rotating body) and v2.0.2 fan-window VU meter to O-AnalogEQ and O-Marimba, each recoloured to its own palette. Looks only: no parameter, DSP, state, binding or ballistics change.

Locked decisions (user, this session):
- D-01: targets are O-AnalogEQ (1.5.7) and O-Marimba (1.16.5) only. Not O-Contrabass, no other plugin, no shared module.
- D-02: both the VU meter AND the dials.
- D-03: each plugin keeps its own palette (AnalogEQ: green ring / walnut / wheat literals; Marimba: its :root tokens, --green-dark family).
- D-04 (user, after review): keep each plugin's existing -60..+3 dB needle range and REDRAW the meter face for it. Fan window, leaf outline, hairline needle, dial-cap hub, dot-scale idiom and rust above 0 come from O-AnalogSaturation; the dots and numerals are laid out on each plugin's own law. The saturation VU_LAW is NOT imported. Readings, attack, decay, snap and the 0.15 s transition do not change.
- D-05 (user, after review): Marimba's eight smaller knobs draw at 48 px (was 55 px) about the same centres; OUTPUT stays 60 px.

Purpose: one visual family across the analog-paper plugins.
Output: two patch releases (O-AnalogEQ 1.5.8, O-Marimba 1.16.6), built, installed, committed separately.

Design source of truth: `plugins/O-AnalogSaturation/Source/ui/public/index.html` at HEAD 72def061 (CSS `.vu-fan`..`.vu-label` around lines 353-420, input meter markup line 914, knob CSS around lines 205-330) and the diffs of commits 2cd66e16 (dials) and 9dde7440 (meters). Read those regions, not the whole file. Do not copy its VU_LAW block or its dot/numeral groups.

The meter law both targets use today (confirmed by reading the code at HEAD): O-AnalogEQ index.html lines 1526-1567 and O-Marimba js/app.js lines 1419-1479 are the same code. mapDBToAngle clamps to minDB -60 / maxDB 3 and maps LINEARLY in dB, normalized = (dB + 60) / 63, angle = VU_MIN_ANGLE + normalized * (VU_MAX_ANGLE - VU_MIN_ANGLE) with -90 / +90. The needle starts and rests at VU_MIN_ANGLE (= -60 dB) and snaps there when the target is at the stop and it is within VU_SNAP_THRESHOLD 2.0 deg; per-frame easing 0.5 attack / 0.08 decay; CSS `transition: transform 0.15s ease-out` on the needle. Today's printed faces: AnalogEQ -60/-40/-20/0/+3 (not on the law: its -20 sits about 5 deg and its 0 about 17 deg off the needle), Marimba -60/-20/0 (on the law, per its v1.15.0 comment).

Planner decisions where the saturation design does not map one-to-one (recommended resolutions, already decided):
1. Meter law (D-04). The fan window spans +/-46 deg, so a +/-90 deg needle cannot fit. Keep mapDBToAngle verbatim and change only the two end angles: VU_MIN_ANGLE -37, VU_MAX_ANGLE +37 (saturation's scale sweep). Every level sits at the same fraction of the sweep as today, -60 dB is the rest and the left-end dot, +3 dB the pin and the right-end dot. VU_SNAP_THRESHOLD becomes 2.0 * 74 / 180 = 0.822 deg, the same 1.1 % of the sweep (about 0.7 dB), so the snap behaves exactly as before. Attack and decay act on angle differences, which scale linearly, so they are unchanged in dB terms.
2. Redrawn face, shared geometry. Pivot (45,70), dots on radius 54, numeral centres on radius 43.15 (baseline 0.35 em below centre, as saturation), angle(dB) = -37 + (dB + 60) * 74 / 63. Linear in dB packs the top: 1 dB is 1.17 deg, so 0 to +3 is 3.5 deg (4.1 px on AnalogEQ, 2.9 px on Marimba). Therefore: no +1/+2 dots and no "3" numeral on either face (they would touch the 0 dot and numeral); the over-zone is one rust dot at +3; the "60" numeral sits just right of the resting needle (centre at -29 deg on AnalogEQ, -26 deg on Marimba) because a needle resting on the -60 dot would otherwise cover it, the same problem Marimba's v1.15.0 face solved by lifting its -60.
3. Ballistics. Saturation drives the needle through the SVG transform attribute (no CSS transition). Both targets carry a 0.15 s ease-out CSS transition; to keep it, the needle `<g>` is rotated with a CSS transform (transform-box: view-box, transform-origin 45px 70px).
4. Slot sizes. The fan SVG keeps viewBox 0 0 90 90 (window path, clip, gradients, needle and hub coordinates verbatim) and is drawn at each plugin's existing slot: 112 px (AnalogEQ), 80 px (Marimba). Strokes use vector-effect: non-scaling-stroke so the hairline stays 1.3 px. Dot radii and numeral font sizes below are given in viewBox units, chosen per plugin so they render at the pixel sizes stated.
5. AnalogEQ concentric dual knob. Outer 65 px frequency ring = the fluted rim (sage-green flutes keep the ring's green identity); inner 41 px gain dial = the smooth wheat cap with the ink index line; the green outer marker and the ink line are the only parts that turn. Sizes, hit radius (32.5) and inner threshold (0.60) are unchanged. The existing 11 frequency ticks become 11 dots; the six frequency numerals stay.
6. Marimba knob clearance (D-05, user-confirmed). At 55 px a dot scale's top dot lands on the value readout of the knob above it (STRIKE under MALLET, OVERTONE DAMPING under MATERIAL: dot at y 183-188 vs readout box 177-187). `.knob.small` caps draw at 48 px about the same centre, with a 3.5 px margin so the 55 px flex footprint, captions, readouts and every fr/zh pin stay exactly where they are. OUTPUT (60 px) keeps its size. Drag targets of the eight small knobs shrink 55 -> 48 px.
7. Marimba EFFECTS tab knobs come from shared modules (analog-eq-unit, compressor, reverb) and are out of scope (D-01: no module change).
</objective>

<execution_context>
@~/.claude/gsd-core/workflows/execute-plan.md
@~/.claude/gsd-core/templates/summary.md
</execution_context>

<context>
@CLAUDE.md
@.claude/skills/plugin-improve/SKILL.md
@plugins/O-AnalogSaturation/CHANGELOG.md
@plugins/O-AnalogEQ/Source/ui/public/index.html
@plugins/O-Marimba/Source/ui/public/index.html
@plugins/O-Marimba/Source/ui/public/js/app.js

Measured at HEAD (measure-ui box mode, en; boxes x,y,w,h):
- O-AnalogEQ frame 920x220. `.dual-knob-wrapper` 85x85 at top 75, left 90/225/360/495; `.dual-knob-container` 65x65 centred in it (centre 42.5,42.5 of the wrapper). `.freq-notches` numerals: text-anchor end at (12.8,72.2) (1,35.9) (23.4,5.1), start at (61.6,5.1) (84,35.9) (72.2,72.2), 8 px. Band label bottom ~73, wrapper top 75, `.db-readout` top 159, Q toggles top 175. VU `.vu-meter` 112x112 at top 54 / left 758 (inline style). ANALOG toggle spans x 620-695.
- O-Marimba frame 600x400, SOUND tab: small knob centres (x,y): MALLET 73.5,119.5; MATERIAL 153.5,119.5; RESONANCE 238,119.5; STRIKE 70.5,219.5; DAMPING 154,219.5; TONE 230.5,219.5; VELOCITY 88,318.5. Readout boxes (`.knob-sublabel`): row 1 MALLET/MATERIAL 177-187, RESONANCE 166-176; row 2 STRIKE/DAMPING 277-287, TONE 266-276. Tab bar bottom 77. OUTPUT knob 60 px at 372,278.5 (centre 402,308.5), caption top 344.5. VU 80x80 at 452,283. Velocity curve display starts x 132. TUNING tab: A4 REF knob 444.5,134 (centre 472,161.5), mode buttons bottom 119.
- Baselines at HEAD (all exit 0): `node scripts/check-ui-labels.js --plugin O-AnalogEQ` ALL CHECKS PASSED; `node scripts/check-ui-labels.js --plugin O-Marimba` ALL CHECKS PASSED; `node plugins/O-AnalogEQ/tests/ui_tip_render_check.js` 429 passed; `node scripts/check-i18n.js --strict-v2` ALL PASS (50 plugins).
- Both pages use the generic UI stub, which exposes `window.__stubEmit(name, payload)`; `scripts/serve-ui.js` exports buildRoot, serve, readEditorSize, resolvePlaywright (see scripts/measure-ui.js lines 474-540 for the launch sequence).
</context>

<tasks>

<task type="tracer">
  <name>Task 1: O-AnalogEQ 1.5.8 end-to-end - fan VU + fluted dual knobs, gates, render probe, build/install, commit</name>
  <files>plugins/O-AnalogEQ/Source/ui/public/index.html, plugins/O-AnalogEQ/Source/ui/public/js/i18n.js, plugins/O-AnalogEQ/CMakeLists.txt, plugins/O-AnalogEQ/CHANGELOG.md, plugins/O-AnalogEQ/.planning/STATUS.md, PLUGINS.md</files>
  <precondition>`git status --short -- plugins/O-AnalogEQ PLUGINS.md` prints nothing and `git branch --show-current` prints main (verified empty at planning time); if not, halt: another session holds these paths.</precondition>
  <action>
Implements D-01, D-02, D-03, D-04 for O-AnalogEQ. This task is the tracer: it proves the redrawn linear face, the CSS-rotated needle and the non-rotating-body pattern end to end before Task 2 repeats them.

0. Backup (plugin-improve convention): if `backups/O-AnalogEQ/v1.5.7/` is missing, create it with the rsync in `.claude/skills/plugin-improve/assets/backup-template.sh` (args O-AnalogEQ 1.5.7), then run `scripts/verify-backup.sh O-AnalogEQ 1.5.7`. backups/ is gitignored. Before editing, run the render probe (step 5) once on the unmodified tree and keep its screenshot as the "before" image.

1. Dials, CSS in index.html (rules `.knob-outer` through `.knob-pointer`, lines ~216-285). Keep every size, position, `pointer-events: none` and the `*` border-box sizing; only paint and rotation change (per D-02, D-03).
   a. `.knob-outer` (65 px frequency ring, now the fluted rim; does not rotate): background `repeating-conic-gradient(#E8D5B7 0deg 7.5deg, #A9B182 7.5deg 15deg)` (24 flutes; #A9B182 is AnalogEQ's ring green #6B8E4E at the ring's existing 0.5 alpha composited over #E8D5B7, so the frequency ring stays green next to the wheat gain cap); border `1.5px solid #6B8E4E`; box-shadow `0 3px 5px rgba(0,0,0,0.35), inset 0 0 2px rgba(0,0,0,0.3)`; delete its transform-origin and transition.
   b. `.knob-outer-indicator` becomes the ring's rotating layer: position absolute, inset 0, no own background, transform `rotate(var(--knob-rot, 0deg))`, transition `transform 50ms` (the ring's existing 50 ms), pointer-events none. Add `.knob-outer-indicator::before` for the marker: content empty string, position absolute, top 1.5px, left 50%, width 3px, margin-left -1.5px, height 8px, background #3C5C1A, border-radius 1.5px (crosses the flute band, which runs from the cap edge at r 20.5 to the border).
   c. `.knob-inner` (41 px gain dial at 12/12, now the smooth cap; does not rotate): background `radial-gradient(circle at 38% 32%, #FBEBCB, #F5DEB3 45%, #D8C5A7 100%)` (O-AnalogSaturation cap); border `1px solid rgba(139,115,85,0.7)`; box-shadow `0 1px 2px rgba(0,0,0,0.3), inset 0 1px 1px rgba(255,255,255,0.5)`; delete transform-origin and transition. The cream hub and ten walnut segments go.
   d. `.knob-pointer` becomes the cap's rotating layer: position absolute, inset 0, no own background, transform `rotate(var(--knob-rot, 0deg))`, transition `transform 50ms`, pointer-events none. `.knob-pointer::before` is the ink index line: content empty string, position absolute, top 3px, left 50%, width 2.5px, margin-left -1.25px, height 11px, background #3C2F2F, border-radius 1.25px.
   e. JS `updateKnobRotation(element, normalizedValue)` (line ~1373): same `-135 + v * 270` degrees, but write it with `element.style.setProperty('--knob-rot', degrees + 'deg')` instead of the inline transform. `.knob-outer` and `.knob-inner` are siblings, so each property reaches only its own layer. Do not touch setupDualKnob's handlers, KNOB_RADIUS 32.5, INNER_THRESHOLD 0.60, the tooltip or value entry.
   f. Dot scale: in each of the four `.freq-notches` SVGs replace the `<g stroke="#5C4033" stroke-width="1.5" fill="none">` group of 11 tick lines with `<g class="knob-dots" fill="#5C4033">` containing exactly these circles (radius 36 about 42.5,42.5, -135..+135 deg in 27 deg steps, large where the long ticks were): `<circle cx="17.04" cy="67.96" r="2"/><circle cx="8.26" cy="53.62" r="1.2"/><circle cx="6.94" cy="36.87" r="1.2"/><circle cx="13.38" cy="21.34" r="1.2"/><circle cx="26.16" cy="10.42" r="1.2"/><circle cx="42.5" cy="6.5" r="2"/><circle cx="58.84" cy="10.42" r="1.2"/><circle cx="71.62" cy="21.34" r="1.2"/><circle cx="78.06" cy="36.87" r="1.2"/><circle cx="76.74" cy="53.62" r="1.2"/><circle cx="67.96" cy="67.96" r="2"/>`. Leave the six `<text>` numerals of every band byte-identical. Expected clearances (check in render): -27 deg dot vs "218"/"500"-row numerals about 1.3 px, -135 deg dot vs the bottom-left numeral about 2 px.

2. VU meter CSS (rules `.vu-meter` through `.vu-meter-label`, lines ~345-395), per D-02/D-03:
   a. `.vu-meter`: keep position absolute and 112 x 112; delete background, border, border-radius and overflow. Do not add pointer-events none (hover behaviour stays as today).
   b. Replace the scale, needle and pivot rules with the saturation fan rules (`.vu-fan`, `.vu-dots circle`, `.vu-dots circle.over`, `.vu-nums text`, `.vu-nums text.zero`, `.vu-needle line`, `.vu-rim`, `.vu-hub`) with these values: `.vu-fan` display block, width 112px, height 112px, overflow visible; dots and numerals #3C2F2F; `.vu-dots circle.over` #A23B22 (no numeral is rust on this face, see objective decision 2); needle stroke #2C3E10, width 1.3, round cap; rim stroke #3C5C1A width 1.5, round join, fill none; hub stroke #8B7355 width 1; add `vector-effect: non-scaling-stroke` to the needle line, rim and hub. Numerals: font-family `Garamond, 'Times New Roman', serif` (the stack the knob numerals already name; never a bare generic), font-size 7.25px in viewBox units (renders 9.0 px at 112/90, the 9 px minimum; the numeral coordinates below assume this size), text-anchor middle; zero bold. Needle group: `.vu-needle` gets transform-box view-box, transform-origin 45px 70px, transform rotate(-37deg) (the rest, on the -60 dot), transition transform 0.15s ease-out (the meter's existing transition, kept so ballistics are unchanged).
   c. `.vu-meter-label`: bottom 0 (was 12px), font-weight bold, letter-spacing 1.2px, padding-left 1.2px, white-space nowrap; keep font-size 10px, uppercase, width 100%, centred text, colour #3C2F2F. Leave the zh line-height pin block (`.vu-meter-label { line-height: 1.1; }`, line ~901) untouched.

3. VU markup (lines ~1102-1115): keep the outer `<div class="vu-meter" style="top: 54px; left: 758px;">` and the `.vu-meter-label` div (all its attributes) unchanged. Replace the scale svg, needle div and pivot div with a copy of the O-AnalogSaturation INPUT meter svg (its index.html line 914) with these substitutions: ids vuFaceIn / vuHubIn / vuClipIn become vuFace / vuHub / vuClip (and every url(#...) reference); the needle `<g>` keeps class vu-needle, takes `id="vu_needle"` (the id the script reads) and has NO transform attribute. Window path, clip path, gradient stops (#EADCBD/#F6ECD6/#DCCBA6, hub #FBEBCB/#D8C5A7), needle line, rim and hub stay verbatim. REPLACE the contents of `<g class="vu-dots">` and `<g class="vu-nums">` with this face (D-04: linear -60..+3, angle(dB) = -37 + (dB+60)*74/63 about 45,70; dots on radius 54 render 2.0 / 1.4 / 0.8 px, the rust +3 dot 1.2 px so a 0.93 px gap stays between it and the 0 dot):
   dots `<circle data-db="-60" cx="12.50" cy="26.87" r="1.61"/><circle data-db="-50" cx="21.96" cy="21.16" r="0.64"/><circle data-db="-40" cx="32.39" cy="17.49" r="1.12"/><circle data-db="-30" cx="43.34" cy="16.03" r="0.64"/><circle data-db="-20" cx="54.36" cy="16.82" r="1.12"/><circle data-db="-15" cx="59.75" cy="18.05" r="0.64"/><circle data-db="-10" cx="64.99" cy="19.84" r="1.12"/><circle data-db="-7" cx="68.04" cy="21.16" r="0.64"/><circle data-db="-5" cx="70.02" cy="22.15" r="0.64"/><circle data-db="-3" cx="71.96" cy="23.21" r="0.64"/><circle data-db="0" cx="74.79" cy="24.96" r="1.61"/><circle data-db="3" cx="77.50" cy="26.87" r="0.96" class="over"/>`;
   numerals `<text x="24.08" y="34.80">60</text><text x="34.92" y="30.58">40</text><text x="52.48" y="30.04">20</text><text x="60.98" y="32.45">10</text><text x="68.80" y="36.55" class="zero">0</text>`.
   Computed clearances at 9 px (verify in the probe): "60" corner 2.0 px clear of the resting needle; numeral gaps 60/40 4.5 px, 20/10 1.55 px, 10/0 3.0 px; "0" 7.9 px inside the window edge; end dots 8.6 / 9.4 px inside the window edges. If the probe measures the 20/10 gap under 1.5 px in the rendered face, delete the "10" numeral (the -10 dot stays).

4. VU script (lines ~1526-1570), per D-04 the reading law is kept: keep mapDBToAngle byte-for-byte (minDB -60, maxDB 3, clamp, linear normalized) and change only VU_MIN_ANGLE -90 to -37 and VU_MAX_ANGLE 90 to 37; set VU_SNAP_THRESHOLD to `2.0 * (VU_MAX_ANGLE - VU_MIN_ANGLE) / 180` with a comment that it is the same 1.1 % of the sweep as the old 2.0 deg of 180; initialise currentVUAngle and targetVUAngle to VU_MIN_ANGLE instead of the literal -90. Keep VU_ATTACK_SPEED 0.5, VU_DECAY_SPEED 0.08, the easing line and the snap condition. Delete updateNeedleColor and its call (the needle is one colour). animateVUMeter writes `vuNeedle.style.transform = 'rotate(' + currentVUAngle.toFixed(2) + 'deg)'` (no translateX: the SVG group rotates about its CSS transform-origin). Do not import the saturation VU_LAW table.

5. Render probe (scratch script in the session scratchpad, never in the repo): require scripts/serve-ui.js; buildRoot('O-AnalogEQ'), readEditorSize, serve(built.root), resolvePlaywright().chromium; page at the parsed 920x220 viewport; goto the served root, wait for networkidle and document.fonts.ready. Registration, for each of 0, -20 and -60 dB: `window.__stubEmit('outputLevel', dB)`, wait 2500 ms, read the needle angle from getComputedStyle(#vu_needle).transform as atan2(b, a) in degrees, read the matching `.vu-dots circle[data-db="..."]` cx/cy and compute its angle about 45,70 as atan2(cx - 45, 70 - cy); expected 33.48, 9.98 and -37.00 deg, delta at most 0.2 deg each; screenshot each. Emit -100 as well: the needle must snap to exactly -37.00 (rest on the -60 dot). Geometry: getBoundingClientRect of every `.vu-nums text` pairwise (no overlap, report gaps) and vs the needle at rest; every `.knob-dots circle` vs every `.freq-notches text`, `.band-label`, `.db-readout`: zero intersections. Read the screenshots and inspect by eye at full size: flutes visible and even, sage ring vs wheat cap distinct, markers on top, knob dots clear their numerals, fan numerals legible, the rust +3 dot distinct from the 0 dot, fan and label clear of ANALOG and the right edge. Close browser and server.

6. Gates (all must pass, baselines all pass at HEAD): `node scripts/check-ui-labels.js --plugin O-AnalogEQ`, `node plugins/O-AnalogEQ/tests/ui_tip_render_check.js`, `node scripts/check-i18n.js --strict-v2`. If a label fit or overlap fails in fr or zh-Hans, adjust only the restyled element, never a caption string.

7. i18n.js comment (comment only, around line 612): the label.level note says the caption box is the meter's 108 px content width. Make it state the v1.5.8 box: the meter's full 112 px width (the border is gone), and either re-measure the NIVEAU figure (measure-ui box mode) or drop the spare-width number.

8. Bookkeeping: CMakeLists.txt `set(OAEQ_VERSION 1.5.8)`; STATUS.md frontmatter `version: 1.5.8`; PLUGINS.md O-AnalogEQ row version 1.5.8, date 2026-12-09 (status unchanged). CHANGELOG.md new top entry `## [1.5.8] - 2026-12-09` (bracket form, mandatory) in the O-AnalogSaturation 2.0.1/2.0.2 voice: bold one-line summary "Looks only: no parameter, DSP or state change"; state plainly that the meter reads the same levels over the same -60 to +3 dB range with the same ballistics and only its face is new; `### Changed` bullets for the fan-window meter (same 112 px slot, cream fan window under a green outline, dot scale from -60 to +3 dB with numerals 60, 40, 20, 10 and 0, a rust dot at +3, one dark-green hairline needle that no longer changes colour, dial-cap hub; the printed scale now lines up with the needle, which the old -20 and 0 marks did not), and fluted dual knobs (sage-fluted frequency ring with green marker, smooth wheat gain cap with ink line, body and lighting fixed, dots replace the frequency ticks, numerals unchanged); `### Testing` naming the three gates, the 920 x 220 render and the 0 / -20 / -60 dB registration result. No range-change note. NOTES.md is a stale v1.1.8 stub with no UI description: leave it.

9. Build and install: run `./scripts/build-and-install.sh O-AnalogEQ` in the background (600 s watchdog) and wait for it; it clears the AU cache and sweeps the alternate variant (a "Sweeping ALTERNATE-variant" warning is expected). Then `auval -a | grep -i analogeq` must list O-AnalogEQ-dev.

10. Commit: immediately before, run `git branch --show-current` (main) and `git status --short`; `git status --short -- plugins/O-AnalogEQ` must list only the files in this task's files list (restore any tracked file the build regenerated); `git diff -- PLUGINS.md` must show only the O-AnalogEQ row, otherwise do not commit PLUGINS.md and report. Then `git commit -m "improve: O-AnalogEQ v1.5.8 - fan-window VU meter and fluted dials (port of O-AnalogSaturation 2.0.1-2.0.3; face redrawn for the existing -60..+3 dB range, dots registered to the needle, same readings and ballistics)" -- plugins/O-AnalogEQ PLUGINS.md`. Never git add -A, never commit -a, never tag, never stage the O-AmbiComp / registry / agent-memory changes or .planning/quick files.
  </action>
  <verify>
    <automated>node scripts/check-ui-labels.js --plugin O-AnalogEQ && node plugins/O-AnalogEQ/tests/ui_tip_render_check.js && node scripts/check-i18n.js --strict-v2 && test "$(grep -c 'class="vu-fan"' plugins/O-AnalogEQ/Source/ui/public/index.html)" -ge 1 && test "$(grep -c 'class="knob-dots"' plugins/O-AnalogEQ/Source/ui/public/index.html)" -ge 4 && test "$(grep -o 'data-db="' plugins/O-AnalogEQ/Source/ui/public/index.html | wc -l)" -ge 12 && grep -q 'VU_MIN_ANGLE = -37' plugins/O-AnalogEQ/Source/ui/public/index.html && grep -q 'const minDB = -60' plugins/O-AnalogEQ/Source/ui/public/index.html && grep -q 'OAEQ_VERSION 1.5.8' plugins/O-AnalogEQ/CMakeLists.txt && grep -q '^## \[1.5.8\] - 2026-12-09' plugins/O-AnalogEQ/CHANGELOG.md && auval -a | grep -qi 'O-AnalogEQ'</automated>
    Gate baselines: vu-fan [HEAD=0 EXPECT>=1]; knob-dots [HEAD=0 EXPECT>=4]; data-db occurrences [HEAD=0 EXPECT>=12]; VU_MIN_ANGLE = -37 [HEAD=0 EXPECT>=1]; const minDB = -60 [HEAD=1 EXPECT==1, the law is kept]; OAEQ_VERSION 1.5.8 [HEAD=0 EXPECT>=1]; [1.5.8] heading [HEAD=0 EXPECT==1]; the three node gates [HEAD=pass EXPECT=pass]. Plus the render probe (step 5): needle within 0.2 deg of the 0, -20 and -60 dots, -100 snaps to -37.00, zero dot/numeral intersections.
  </verify>
  <done>O-AnalogEQ 1.5.8: fan-window meter redrawn for -60..+3 with the needle on its dot at 0, -20 and -60 dB, same linear law and ballistics, four fluted dual knobs with fixed bodies and 11-dot scales, all gates green, screenshots inspected, installed and listed by auval, one path-scoped commit on main, no tag.</done>
</task>

<task type="auto">
  <name>Task 2: O-Marimba 1.16.6 - fan VU in the 80 px slot, nine fluted knobs with dot scales, gates, render probe, build/install, commit</name>
  <files>plugins/O-Marimba/Source/ui/public/index.html, plugins/O-Marimba/Source/ui/public/js/app.js, plugins/O-Marimba/CMakeLists.txt, plugins/O-Marimba/CHANGELOG.md, plugins/O-Marimba/.planning/STATUS.md, plugins/O-Marimba/NOTES.md, PLUGINS.md</files>
  <precondition>Task 1 committed; `git status --short -- plugins/O-Marimba PLUGINS.md` prints nothing (verified empty at planning time); otherwise halt.</precondition>
  <action>
Implements D-01, D-02, D-03, D-04, D-05 for O-Marimba, reusing the pattern Task 1 proved. Colours go through Marimba's :root tokens (D-03); SVG gradient stops may stay literal as its other SVGs already do.

0. Backup `backups/O-Marimba/v1.16.5/` (latest existing is v1.16.4) with the backup template, then `scripts/verify-backup.sh O-Marimba 1.16.5`. Before editing, run the render probe (step 6) on the unmodified tree and keep the SOUND and EFFECTS tab screenshots as "before".

1. Tokens (:root, lines ~41-85): add `--rust: #A23B22;` (VU scale above 0 dB) and `--knob-shade: #D8C5A7;` (knob cap edge and VU hub edge). Update comments: `--green-dark` is now "button borders, VU outline"; `--green-darkest` adds "VU needle".

2. Knobs CSS (rules `.knob` through `.knob:hover`, lines ~398-463), per D-02/D-03:
   a. `.knob` (base, and the 60 px OUTPUT knob): keep 60 x 60, radius, position relative, cursor. Border `1.5px solid var(--brown-border)`; background `repeating-conic-gradient(var(--knob-tan) 0deg 6deg, var(--knob-ring) 6deg 12deg)` (30 flutes, Marimba's own ring colour as the dark flute); box-shadow `0 3px 5px rgba(0,0,0,0.35), inset 0 0 2px rgba(0,0,0,0.3)`. The segment conic, the ring band and the cream hub go.
   b. New `.knob::before` = the smooth cap: content empty string, position absolute, inset 5.5px, border-radius 50%, background `radial-gradient(circle at 38% 32%, var(--bg-cream), var(--knob-wheat) 45%, var(--knob-shade) 100%)`, border `1px solid rgba(139,115,85,0.7)`, box-shadow `0 1px 2px rgba(0,0,0,0.3), inset 0 1px 1px rgba(255,255,255,0.5)`, pointer-events none.
   c. Per D-05, `.knob.small`: width and height 48px plus `margin: 3.5px` (keeps the 55 px flex footprint: caption, readout, column widths and every fr/zh pin stay put and the knob centre does not move); background `repeating-conic-gradient(var(--knob-tan) 0deg 7.5deg, var(--knob-ring) 7.5deg 15deg)` (24 flutes). `.knob.small::before` inset 4.5px.
   d. `.knob-indicator` becomes the full-size rotating layer (the nine `#*-indicator` ids and app.js `updateKnobIndicator`, which writes `indicator.style.transform = rotate(...)`, stay unchanged): position absolute, inset 0, transform rotate(-135deg) as the default, transform-origin 50% 50%, pointer-events none; remove its width, height, background, radius, top, left and margin. `.knob-indicator::before` is the ink index line: content empty string, position absolute, left 50%, top 8px, width 2.5px, margin-left -1.25px, height 13px, background var(--brown-text), border-radius 1.25px. `.knob.small .knob-indicator::before` top 7px, height 10px. Delete the `.knob.small .knob-indicator` transform-origin rule. Keep `.knob:hover { transform: scale(1.02); }`.
   e. Dot scale CSS: `.knob-scale` position absolute, width 64px, height 64px, left calc(50% - 32px), top -4.5px, overflow visible, pointer-events none; `.knob-scale circle` fill var(--brown-text). `.knob-scale--large` width 78px, height 78px, left calc(50% - 39px), top -9px. (Centre check: small 3.5 + 24 = 27.5 = -4.5 + 32; large 30 = -9 + 39.)

3. Knob markup: insert one svg as the FIRST child of each `.knob-container` (absolutely positioned, so it is not a flex item and the column gap is unchanged). Eight small knobs (MALLET, MATERIAL, RESONANCE, STRIKE, DAMPING, TONE, VELOCITY, A4 REF on the TUNING tab): `<svg class="knob-scale" viewBox="-32 -32 64 64" aria-hidden="true">` with `<circle cx="-20.86" cy="20.86" r="2"/><circle cx="-29.5" cy="0" r="1.2"/><circle cx="-20.86" cy="-20.86" r="1.2"/><circle cx="0" cy="-29.5" r="2"/><circle cx="20.86" cy="-20.86" r="1.2"/><circle cx="29.5" cy="0" r="1.2"/><circle cx="20.86" cy="20.86" r="2"/>` (radius 29.5, 7 dots at 45 deg). OUTPUT: `<svg class="knob-scale knob-scale--large" viewBox="-39 -39 78 78" aria-hidden="true">` with `<circle cx="-25.46" cy="25.46" r="2.2"/><circle cx="-36" cy="0" r="1.3"/><circle cx="-25.46" cy="-25.46" r="1.3"/><circle cx="0" cy="-36" r="2.2"/><circle cx="25.46" cy="-25.46" r="1.3"/><circle cx="36" cy="0" r="1.3"/><circle cx="25.46" cy="25.46" r="2.2"/>`. Expected clearances: STRIKE/DAMPING top dot top edge y 188.0 vs readout box bottom 187; VELOCITY top dot (x 86-90, y 287) horizontally clear of the STRIKE readout text; OUTPUT right dot edge x 440.2 vs VU slot 452; row 1 top dots at y 83.3 vs tab bar 77; A4 REF top dot y 130 vs mode buttons 119.

4. VU CSS (rules `.vu-meter` through `.vu-meter-label`, lines ~657-707): `.vu-meter` keeps width 80px, height 80px, position relative; delete background, border, border-radius, overflow; do not add pointer-events none (the tip row `['#vu-needle','level-meter','.vu-meter']` in js/i18n.js must keep working). Replace scale, needle and pivot rules with the fan rules as in Task 1 step 2b but: `.vu-fan` 80px x 80px; colours dots and numerals var(--brown-text), `.vu-dots circle.over` var(--rust), needle var(--green-darkest), rim var(--green-dark), hub stroke var(--brown-border); numerals font-family var(--font-serif), font-size 10.125px in viewBox units (renders exactly 9 px at 80/90, the page's 9 px floor); same non-scaling strokes and the same `.vu-needle` CSS rotation block (rest rotate(-37deg), 0.15 s ease-out transition). `.vu-meter-label`: bottom 0 (was 10px), bold, letter-spacing 1.2px, padding-left 1.2px, nowrap; keep 9px, uppercase, width 100%, centred, var(--ink), and its membership in the line-height 1.1111111 pin group (line ~1403) untouched.

5. VU markup (lines ~1589-1611) and script: replace the comment, scale svg, needle div and pivot div inside `.vu-meter` with the saturation INPUT meter svg plus a short comment (viewBox 0 0 90 90 drawn at 80 px; face laid out on the linear -60..+3 law, angle(dB) = -37 + (dB+60)*74/63), substituting: ids vuFace / vuHub / vuClip; hub stops #FFF8DC and #D8C5A7 (Marimba cap colours); needle `<g class="vu-needle" id="vu-needle">` with NO transform attribute. REPLACE the contents of `<g class="vu-dots">` and `<g class="vu-nums">` with this thinner face (D-04; at 80 px one dB is under 1 px, so -7 and -3 go, and the numerals are the three this meter printed before, 60, 20 and 0, because a "40" would overlap the "60" by 1.2 px at 9 px; dots render 1.4 / 1.1 / 0.6 px and the rust +3 dot 0.7 px, keeping a 0.85 px gap to the 0 dot):
   dots `<circle data-db="-60" cx="12.50" cy="26.87" r="1.57"/><circle data-db="-50" cx="21.96" cy="21.16" r="0.68"/><circle data-db="-40" cx="32.39" cy="17.49" r="1.24"/><circle data-db="-30" cx="43.34" cy="16.03" r="0.68"/><circle data-db="-20" cx="54.36" cy="16.82" r="1.24"/><circle data-db="-15" cx="59.75" cy="18.05" r="0.68"/><circle data-db="-10" cx="64.99" cy="19.84" r="1.24"/><circle data-db="-5" cx="70.02" cy="22.15" r="0.68"/><circle data-db="0" cx="74.79" cy="24.96" r="1.57"/><circle data-db="3" cx="77.50" cy="26.87" r="0.79" class="over"/>`;
   numerals `<text x="26.08" y="34.76">60</text><text x="52.48" y="31.05">20</text><text x="68.80" y="37.55" class="zero">0</text>`.
   Computed clearances at 9 px (verify in the probe): "60" corner 1.9 px clear of the resting needle; numeral gaps 60/20 14.5 px, 20/0 7.8 px; "0" 4.6 px inside the window edge; end dots 6.1 / 6.8 px inside the window edges. Keep the label div as is.
   In js/app.js VU block (lines ~1419-1479) make exactly the Task 1 step 4 change: mapDBToAngle byte-for-byte, VU_MIN_ANGLE -37 and VU_MAX_ANGLE 37, VU_SNAP_THRESHOLD `2.0 * (VU_MAX_ANGLE - VU_MIN_ANGLE) / 180`, currentVUAngle / targetVUAngle start at VU_MIN_ANGLE, keep 0.5 / 0.08, delete updateNeedleColor and its call, write `vuNeedle.style.transform = 'rotate(' + currentVUAngle.toFixed(2) + 'deg)'`. Update the comments that say -60 dB is at -90 deg and +3 dB at +90 deg and the green-to-red needle comment so they describe the +/-37 deg fan and the one-colour needle.

6. Render probe (scratch script, as Task 1 step 5) at 600 x 400: (i) registration at 0, -20 and -60 dB against the `data-db` dots (33.48, 9.98, -37.00 deg), at most 0.2 deg each, screenshot each; (ii) -100 dB snaps to exactly -37.00; (iii) `.vu-nums text` boxes pairwise and vs the resting needle: no overlap; (iv) getBoundingClientRect of every `.knob-scale circle` vs every `.knob-label`, `.knob-sublabel`, `.waveform-display`, `.velocity-curve-display`, `.tab-bar`, `.vu-meter` and the tuning-mode buttons: zero intersections on SOUND and TUNING tabs (click `#tab-tuning` for A4 REF); (v) click `#tab-effects` and screenshot: it must be byte-identical (or pixel-identical) to the "before" EFFECTS screenshot, proving the module knobs did not pick up the new `.knob` rules. Inspect the SOUND screenshots at 0, -20 and -60 dB and the TUNING screenshot by eye: flutes even, cap and ink line read at 48 px, dots clear every readout, fan numerals legible at 9 px, the rust +3 dot distinct from the 0 dot, label clear of the hub.

7. Gates: `node scripts/check-ui-labels.js --plugin O-Marimba` and `node scripts/check-i18n.js --strict-v2` (both pass at HEAD). Fix fr/zh fit or overlap failures by adjusting the restyled element only, never a string.

8. Bookkeeping: CMakeLists.txt `VERSION 1.16.6`; STATUS.md `version: 1.16.6`, the Stage line "PLUGIN COMPLETE at v1.16.6", and a history bullet `- **1.16.6** (2026-12-09): looks only - fan-window VU meter and fluted knobs ported from O-AnalogSaturation 2.0.1-2.0.3.` in the existing list; PLUGINS.md O-Marimba row 1.16.6, 2026-12-09; NOTES.md append a dated entry in its existing history format. CHANGELOG.md top entry `## [1.16.6] - 2026-12-09` mirroring Task 1's: the meter reads the same levels over the same -60 to +3 dB range with the same ballistics and only its face is new (fan window in the same 80 px slot, dot scale from -60 to +3 dB with numerals 60, 20 and 0, a rust dot at +3, one dark-green hairline needle that no longer changes colour, dial-cap hub); fluted knobs with Marimba's ring colour, fixed body, ink index line, 7-dot scales; the eight smaller knobs (MALLET, MATERIAL, RESONANCE, STRIKE, OVERTONE DAMPING, TONE, VELOCITY, A4 REF) are 48 px (was 55 px) at the same centres so their scales clear the readouts above, OUTPUT stays 60 px; EFFECTS tab unchanged; `### Testing` with the gates, 600 x 400 renders, the 0 / -20 / -60 dB registration and the EFFECTS identity check. No range-change note.

9. Build and install: `./scripts/build-and-install.sh O-Marimba` in the background, wait, then `auval -a | grep -i marimba` lists O-Marimba-dev.

10. Commit exactly as Task 1 step 10, scoped to `-- plugins/O-Marimba PLUGINS.md` (the build may re-copy configure-time module files under Source/ui/public: if any tracked file outside this task's files list shows as modified, restore it before committing). Message: `improve: O-Marimba v1.16.6 - fan-window VU meter and fluted knobs (port of O-AnalogSaturation 2.0.1-2.0.3; face redrawn for the existing -60..+3 dB range, same readings and ballistics; eight smaller knobs 48 px (was 55) at the same centres so the dot scales clear the readouts)`. No tag.
  </action>
  <verify>
    <automated>node scripts/check-ui-labels.js --plugin O-Marimba && node scripts/check-i18n.js --strict-v2 && test "$(grep -c 'class="vu-fan"' plugins/O-Marimba/Source/ui/public/index.html)" -ge 1 && test "$(grep -c 'class="knob-scale' plugins/O-Marimba/Source/ui/public/index.html)" -ge 9 && grep -q -- '--rust:' plugins/O-Marimba/Source/ui/public/index.html && test "$(grep -o 'data-db="' plugins/O-Marimba/Source/ui/public/index.html | wc -l)" -ge 10 && grep -q 'VU_MIN_ANGLE = -37' plugins/O-Marimba/Source/ui/public/js/app.js && grep -q 'const minDB = -60' plugins/O-Marimba/Source/ui/public/js/app.js && grep -q 'VERSION 1.16.6' plugins/O-Marimba/CMakeLists.txt && grep -q '^## \[1.16.6\] - 2026-12-09' plugins/O-Marimba/CHANGELOG.md && auval -a | grep -qi 'O-Marimba'</automated>
    Gate baselines: vu-fan [HEAD=0 EXPECT>=1]; knob-scale [HEAD=0 EXPECT>=9]; --rust: [HEAD=0 EXPECT>=1]; data-db occurrences [HEAD=0 EXPECT>=10]; app.js VU_MIN_ANGLE = -37 [HEAD=0 EXPECT>=1]; app.js const minDB = -60 [HEAD=1 EXPECT==1, the law is kept]; VERSION 1.16.6 [HEAD=0 EXPECT>=1]; [1.16.6] heading [HEAD=0 EXPECT==1]; node gates [HEAD=pass EXPECT=pass]. Plus the render probe (step 6): needle within 0.2 deg of the 0, -20 and -60 dots, -100 snaps to -37.00, zero dot/numeral intersections, EFFECTS tab identical.
  </verify>
  <done>O-Marimba 1.16.6: fan-window meter redrawn for -60..+3 with the needle on its dot at 0, -20 and -60 dB, same linear law and ballistics, nine fluted knobs (eight at 48 px) with fixed bodies and dot scales clear of every readout, EFFECTS tab identical to before, gates green, installed and listed by auval, one path-scoped commit on main, no tag.</done>
</task>

</tasks>

<threat_model>
## Trust Boundaries

| Boundary | Description |
|----------|-------------|
| C++ editor timer -> WebView | `outputLevel` float pushed by emitEventIfBrowserIsVisible; the only data crossing into the restyled code |

## STRIDE Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation Plan |
|-----------|----------|-----------|----------|-------------|-----------------|
| T-261209-01 | Denial of service | mapDBToAngle in both pages | low | accept | The mapping is kept byte-for-byte (D-04), so behaviour on odd input is unchanged: -100 and -Infinity clamp to -60 and rest the needle (probe checks -100); a NaN level leaves the needle where it was, as today, because the browser rejects an invalid rotate value. The C++ side only sends gainToDecibels of a peak or -100 |
| T-261209-02 | Tampering | index.html / app.js markup and CSS | low | accept | Static, bundled CSS/SVG/JS with no new inputs, network access, storage or bindings; no parameter, state or DSP path changes |
| T-261209-SC | Tampering | npm/pip/cargo installs | high | accept | No package is installed by this plan; the render probe uses scripts/serve-ui.js resolvePlaywright, which resolves an existing Playwright and never installs one |
</threat_model>

<verification>
- Both tasks' automated verify lines exit 0.
- Render probes: six registration deltas at most 0.2 deg (0, -20 and -60 dB per plugin), -100 dB snaps to -37.00, zero dot/numeral/label intersections, Marimba EFFECTS screenshot identical to before.
- `git log --oneline -2` shows the two improve commits; `git tag --points-at HEAD` and `git tag --points-at HEAD~1` print nothing new; `git status --short` still lists the unrelated O-AmbiComp / registry / agent-memory changes untouched.
</verification>

<success_criteria>
- O-AnalogEQ 1.5.8 and O-Marimba 1.16.6 installed (auval lists both -dev components) with the fan-window meter and fluted dot-scale dials in their own palettes.
- No parameter, DSP, state, binding, meter reading or ballistics change: both meters keep the linear -60..+3 dB law, attack, decay, snap (as a fraction of the sweep) and the 0.15 s transition; only the faces, dials and the eight Marimba knob sizes change.
- check-ui-labels (en/fr/zh-Hans), check-i18n --strict-v2 and AnalogEQ ui_tip_render_check pass.
- Two path-scoped commits on main, no tag, no foreign paths staged.
</success_criteria>

<output>
Create `.planning/quick/261209-mey-port-the-o-analogsaturation-v2-0-1-2-0-3/261209-mey-SUMMARY.md` when done (include the six registration deltas, the numeral and dot clearances measured in the probes, whether the AnalogEQ "10" numeral was kept, and the screenshot paths).
</output>
