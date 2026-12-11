---
phase: quick-261210-lcj
plan: 01
subsystem: ui / shared modules
tags: [ui, knob, dial, webview, css, fluted-dial, O-AnalogEQ, O-AnalogSaturation, O-Marimba]
status: complete
requires:
  - modules/ui/fluted-dial 1.0.0 (6765f2f3) with 261210-lci's A-lift docs (5b356520)
provides:
  - modules/ui/fluted-dial 1.1.0 (ring marker, --fd-ease, A-sibling + concentric dual dial docs)
  - O-AnalogEQ 1.5.9, O-AnalogSaturation 2.0.4, O-Marimba 1.16.7 (installed)
affects:
  - modules/registry.yaml (1.5.3 -> 1.5.6)
  - PLUGINS.md (three rows)
tech-stack:
  added: []
  patterns:
    - "Placement A-sibling: scale SVG beside the dial in a non-transforming wrapper; plugin owns its placement with a (0,2,1)+ selector and transform: none"
    - "Concentric dual dial: .fluted-dial ring > pointer > .fluted-dial-marker, sibling .fluted-dial-cap > pointer > .fluted-dial-index, one --fd-rot per layer"
    - "Pixel identity against settled captures plus a same-session render of the unmodified tree (static served root saved before editing)"
key-files:
  created: []
  modified:
    - modules/ui/fluted-dial/css/fluted-dial.css
    - modules/ui/fluted-dial/README.md
    - modules/ui/fluted-dial/snippets/dial.html
    - modules/ui/fluted-dial/module.yaml
    - modules/registry.yaml
    - PLUGINS.md
    - plugins/O-AnalogEQ/{CMakeLists.txt,Source/PluginEditor.cpp,Source/ui/public/index.html,CHANGELOG.md,.planning/STATUS.md}
    - plugins/O-AnalogSaturation/{CMakeLists.txt,Source/PluginEditor.cpp,Source/ui/public/index.html,CHANGELOG.md,.planning/STATUS.md}
    - plugins/O-Marimba/{CMakeLists.txt,Source/PluginEditor.cpp,Source/ui/public/index.html,Source/ui/public/js/app.js,CHANGELOG.md,.planning/STATUS.md}
decisions:
  - "O-AnalogEQ's ring marker keeps 1.5.8's green #3C5C1A (pixel identity); decision 10 read as covering the index line and dots, which are brown. Raised as an open question"
  - "Compat and identity proofs use the min over stored a / b captures and a same-session render of the unmodified served tree; two raster-variance cases are documented, not thresholded"
metrics:
  duration: "about 1h45m (21:45-23:35 MST)"
  completed: 2026-12-10
actuals:
  tokens: 21000     # chars/4 over git show of the 4 own commits (83,918 chars)
  tasks: 3
  commits: 5        # git rev-list --count 5b356520..HEAD; 4 own + dacc3a4e (other session, O-AmbiComp 0.7.0)
plan_head_before: 5b3565203aa4ce3e8d720d0814adb85bf4b2510e
plan_head_after: 15b9d4e2e668845a012820faed181f734b75fd3b
---

# Phase quick-261210-lcj Plan 01: fluted-dial 1.1.0 + the three hand ports onto the module Summary

fluted-dial 1.1.0 adds a margin-centred ring marker and `--fd-ease`. O-AnalogEQ 1.5.9, O-AnalogSaturation 2.0.4 and O-Marimba 1.16.7 now draw their dials through the shared stylesheet with no visible change. AnalogEQ and AnalogSaturation are pixel-identical in every render. Marimba is identical in 32 of 33; the 33rd is explained below. Element rects moved 0 px everywhere, and all three are built, installed and listed by auval.

## Commits (main, temp-index, path-scoped, no tag, no push)

| Hash | What |
|------|------|
| 305823fe | `feat(modules/ui): fluted-dial 1.1.0 - ring marker ...` (css, README, snippet, module.yaml, registry header 1.5.3 + block version / classes) |
| b9be256e | `improve: O-AnalogEQ v1.5.9 - ...` (5 plugin files, PLUGINS.md row, used_by in module.yaml + registry, header 1.5.4) |
| 7d7d11d0 | `improve: O-AnalogSaturation v2.0.4 - ...` (5 plugin files, row, used_by, header 1.5.5) |
| 15b9d4e2 | `improve: O-Marimba v1.16.7 - ...` (6 plugin files, row, used_by, header 1.5.6) |

- The other session committed dacc3a4e (O-AmbiComp 0.7.0) between 7d7d11d0 and 15b9d4e2. The Marimba commit was built from that HEAD, so it keeps their AmbiComp registry rows.
- After each commit, `git diff -- modules/registry.yaml` shows only the 5 foreign `0.1.0 -> 1.2.0` hunks.
- No path is under plugins/O-Orbit/libs/SAF. agent-memory, O-AmbiComp and the glossary scripts are untouched.
- Plan verify lines: Task 1 exit 0, Task 2 exit 0 (with the tip count read as PASS + ok, see deviation 1), Task 3 exit 0.

## Module 1.1.0 contract additions

- `.fluted-dial-marker`: the ring marker. It sits in a `.fluted-dial-pointer` directly inside the `.fluted-dial` ring and crosses the flute band.
  - Tokens: `--fd-marker` (fallback `var(--fd-ink)`), `--fd-marker-top` 1.5px, `--fd-marker-h` 8px, `--fd-marker-w` 3px.
  - It is margin-centred (`margin-left: calc(w / -2)`), matching AnalogEQ 1.5.8's pixels.
- `--fd-ease` on the pointer transition (fallback `ease-out`), so 1.0.0 consumers compute the same transition.
- CONTRACT lines:
  - concentric dual dial: a `.fluted-dial-cap` may be a sibling of the ring inside the hit element, with its own `--fd-rot` and pointer + index;
  - placement A-sibling.
- README:
  - lci's A-lift text is kept verbatim;
  - added: an A-sibling bullet, a "Concentric dual dial" section, five token rows, the 6-rule tree, and the "Already fluted" recipe rewritten as 8 steps.
- Snippet: lci's blocks are kept, and PLACEMENT A-SIBLING and CONCENTRIC DUAL DIAL blocks are appended.
- Every 1.0.0 rule computes the same values as before. The stylesheet still declares no custom properties and no hover, size or cursor.

## Backward compatibility (no rebuild, witnesses unedited)

| Witness | Renders | Result | Rect delta | Gates |
|---|---|---|---|---|
| O-Tapestop 1.7.5 (6 panes x 3 languages x 1x / 4x) | 36 | 36 / 36 equal a 1.0.0 render | 0 (5814 rects) | check-ui-labels 297, clamp 153 |
| O-Comp 1.11.5 (default x 3 languages x 1x / 4x) | 6 | 6 / 6 equal | 0 (651 rects) | check-ui-labels 171, tip 312 |

- **Tapestop noise.** Three en/1x renders (one in run 1, two in run 2) differed by 9 px from the stored captures and from that run's same-session 1.0.0 render.
  - The pixels are the left rounded corners of `#preset-name` (bbox 158,91-159,120). The module never selects that element.
  - That corner rasterises in two anti-aliasing variants at random in 1.0.0 renders too: before a vs b, and the run 1 vs run 2 same-session references.
  - Each of the three equals a 1.0.0 render at 0 px. Records: `compare.json` (with `referencePool`, `poolResolved` and `noiseNote`) and `compare-run1.json`.

## Per plugin

| Plugin | Renders compared | Pixel result | Rect delta | Min dot clearance (before = after) | Gates (baseline = after) |
|---|---|---|---|---|---|
| O-AnalogEQ 1.5.9 | 25: 4 states x 3 languages x 1x / 4x, plus a hovered-LMF crop | **25 / 25 identical**, all against stored a | 0 (2235) | 1.563 px (a frequency dot and its own numeral) | labels 171, tip 429, i18n pass (51), selftest 4/4 |
| O-AnalogSaturation 2.0.4 | 15: 2 states x 3 x 2, plus focus and both dial crops | **15 / 15 identical, 0 differing (mandatory met)** | 0 (849) | 4.3 px (the DRIVE dot and its caption) | labels 87, tip 35 PASS + 8 ok, i18n pass, selftest 4/4 |
| O-Marimba 1.16.7 | 33: 5 states x 3 x 2, plus hover-OUTPUT, SOUND row and A4 REF crops | **32 / 33 identical; EFFECTS 6 / 6 and the hover crop identical**; 1 quantified | 0 (7680) | 1.0 px (STRIKE dot vs the MALLET readout) | labels 213, i18n pass, selftest 4/4 |

**Marimba quantified render: `after-settings-popover-en-1x.png`.**
- 43 px, max channel delta 13, bbox 378,268-569,336. Shading differs on the OUTPUT dial's left rim and 2 px of the language-select border. It is stable over 3 runs.
- 1.16.6 itself varies from load to load in this state:
  - two 1.16.6 loads in one session differ by 41 px;
  - one rerun's same-session 1.16.6 render differed from the stored captures by 60 px.
- Inside the OUTPUT-dial and select boxes, the 1.16.7 render equals that rerun 1.16.6 render at 0 px. Outside them it equals the stored before a at 0 px.
- After a forced full repaint (viewport 600 -> 601 -> 600), 1.16.7 equals 1.16.6 at 0 px in two same-session pairs.
- Without the `__setLanguage('en')` call, the two versions also match at 0 px.
- Conclusion: the difference comes from paint-invalidation history, not from the CSS. Evidence is in `popover-en-1x-repaint-proof/` and the `analysis` field of compare.json.
- `after-default-en-1x` differed from stored a / b by 60 px but matched its same-session 1.16.6 render at 0 px. This is the lci session-variance case.

**Interaction**, compared against each plugin's HEAD record (`interact-before.json` vs `interact-after.json`):
- **Settled values:** every one is identical.
- **Mid-drag samples:** the only differences are 0.1-0.3 deg, in samples taken inside the 50 ms transition.
- **Drag:** turns only the moved layer. On AnalogEQ the ring drag leaves the cap index still, and the cap drag leaves the ring marker still.
- **Bodies:** the ring, cap and dial bodies, and the Marimba cap, stay `transform: none`.
- **Host value:** `setNormalisedValue(0.25)` gives -67.5 deg on the moved layer, and 0 / 1 give -135 / +135.
- **Double-click entry:** opens the field as at HEAD. Typing 25 gives the same value.
- **Alt-click:** resets as at HEAD. AnalogEQ goes 0.8 -> its default, AnalogSaturation goes to 0.5 / 0. On Marimba the generic stub has no defaults, so 0.8 stays, as at HEAD.
- **Wheel and ArrowUp:** as at HEAD (AnalogSaturation +0.01; none on the others).
- **Transitions:** the AnalogEQ pointer transition computes to `transform 0.05s` at HEAD and after.

## Build / install

| Plugin | build-and-install.sh | auval | Binary class count (AU / VST3) | Info.plist |
|---|---|---|---|---|
| O-AnalogEQ | exit 0, 76 s | `aufx OuAE OuDv` | fluted-dial-marker 6 / 6 | 1.5.9 |
| O-AnalogSaturation | exit 0, 76 s | `aufx OaSa OuDv` | fluted-dial-pointer 8 / 8 | 2.0.4 |
| O-Marimba | exit 0, 71 s | `aumu OuMa OuDv` | fluted-dial-pointer 15 / 15 | 1.16.7 |

- Each build ran behind the exact-process ninja / cmake waiter.
- No tracked file was left modified by a build.

## Deviations from Plan

**1. [Baseline] The O-AnalogSaturation ui_tip_render_check baseline is 35 `PASS` lines plus 8 `ok` lines, not 43 `PASS`.**
- At HEAD the plan's own verify expression counts 35.
- The verify line was run counting `^ *(PASS|ok )`: 43 at baseline and 43 after.
- No gate was weakened.

**2. [Rule 1, probe] Dot clearance had to ignore dots hidden under popovers, and grounds under the dots.**
- The first clearance pass reported -2 px against `.paper-background` (a full-frame ground) and against the settings popover lying over a dial.
- Grounds and boxes containing the dot now count only by their border band.
- Dots under a painted element above them (checked with `elementsFromPoint`) are skipped.
- The same probe produced both the before and after numbers.

**3. [Rule 1, probe] localStorage persisted the hover-help switch between loads.**
- This made the AnalogEQ "hover help off" settled pair differ by 530 px.
- The probe now clears storage at document start.
- All AnalogEQ / AnalogSaturation / Marimba before sets were captured with the fixed probe. The Tapestop / Comp witness before sets predate that fix, but their compare includes same-session references.

**4. [Rule 3] Marimba's "custom (Scala) mode" state was applied to a fresh load as `#tab-tuning` then `#btn-scala`.**
- check-ui-labels reaches it cumulatively.

**5. [Measurement] Raster variance.**
- The Tapestop corner AA and the Marimba popover case are described above.
- No threshold was loosened. Every claim of identity is 0 px against some render of the unmodified tree.

## Decision 7-11 check

- **Decision 10, brown ink:** the AnalogSaturation, Marimba and AnalogEQ index lines are `--ink` / `--brown-text` / #3C2F2F, and the dots are brown. The AnalogEQ frequency **ring marker** stays green #3C5C1A, as in 1.5.8. See the open questions.
- **Decisions 7, 8, 9 and 11:** no bipolar, stepped or obstructed dial is in scope, and sizes were unchanged.

## Known Stubs

None.

## Screenshot folders (untracked)

- `/Users/taylorbrook/Dev/VST-development/plugins/O-AnalogEQ/.planning/improvements/261210-fluted-dial/`
- `/Users/taylorbrook/Dev/VST-development/plugins/O-AnalogSaturation/.planning/improvements/261210-fluted-dial/`
- `/Users/taylorbrook/Dev/VST-development/plugins/O-Marimba/.planning/improvements/261210-fluted-dial/`, including `popover-en-1x-repaint-proof/`
- `/Users/taylorbrook/Dev/VST-development/plugins/O-Tapestop/.planning/improvements/261210-fluted-dial/module-1.1.0-compat/` (`run1/` holds run 1)
- `/Users/taylorbrook/Dev/VST-development/plugins/O-Comp/.planning/improvements/261210-fluted-dial/module-1.1.0-compat/`

Each folder holds `before-*-{a,b}.png`, `after-*.png`, `sameref-*.png`, `before-probe.json`, `after-probe.json`, `compare.json` and, for the three plugins, `interact-{before,after}.json`.

## Open questions

1. **AnalogEQ ring marker colour.** Decision 10 says index lines are brown ink. The frequency-ring marker is still 1.5.8's dark green #3C5C1A, kept for pixel identity, while the gain index is brown. Should the ring marker go brown? That is a one-token change: `--fd-marker` on `.dual-knob-wrapper`.
2. **Pre-existing in AnalogEQ 1.5.8 and unchanged.** In the hovered crop, the dark value chip ("111 Hz / 0.0 dB") sits over the "0.0 dB" readout below the dial, and the readout's glyphs show through the chip's text. See `after-crop-hover-LMF-4x.png`. Not touched here.
3. **module.yaml used_by lacks O-AmbiComp 0.7.0.** The other session added it to the registry block only. Left for that session.

## Self-Check: PASSED

- Commits 305823fe, b9be256e, 7d7d11d0 and 15b9d4e2 are ancestors of HEAD, with no tags.
- All three compare.json files and the two compat compare.json files exist. The installed AU / VST3 bundles carry the new versions and the module CSS.
