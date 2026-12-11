---
phase: quick-261211-cp1
plan: 01
subsystem: ui
tags: [fluted-dial, webview, rollout, batch-261211-cox, A-arc, O-ReverseDelay]
status: complete
requires: [modules/ui/fluted-dial 1.2.0]
provides: [fluted dials on O-ReverseDelay 1.23.1]
affects: [PLUGINS.md, modules/registry.yaml, modules/ui/fluted-dial/module.yaml]
tech-stack:
  added: []
  patterns: [A-lift + inset (.knob > .fluted-dial body first, scale SVG last), --fd-rot on the .knob, body pointer-events none, per-class focus-ring offset (0 on k62 / k56, 3 on the WINDOW k46)]
key-files:
  modified:
    - plugins/O-ReverseDelay/{CMakeLists.txt,Source/PluginEditor.cpp,Source/ui/public/index.html,Source/ui/public/css/styles.css,Source/ui/public/js/app.js,tests/ui_tooltip_clamp_check.js,tests/ui-stub/serve-stub.sh,CHANGELOG.md,.planning/STATUS.md}
    - PLUGINS.md
    - modules/registry.yaml
    - modules/ui/fluted-dial/module.yaml
decisions:
  - "Every open question took the plan's first option: k62 / k56 at full 62 / 56 px with the focus ring moved to offset 0; WINDOW k46 drawn 38 in 46 with the ring kept at offset 3; 1.23.0 parchment cap stops; module default shadow; cap-only hover, no lift; Tilt keeps its full 7-dot scale (no centre mark); green focus ring"
  - "The value arc is removed (D-01); index and dots are --brown-text; body pointer-events none; --fd-turn 0s"
  - "1x pixel-pair residue accepted and described: 4 card-corner AA pixels (<= 5/255) that flip between two raster states on the converted page by itself, plus 1/255 freeze-button noise also present in the HEAD-vs-HEAD control"
plan_head_before: 133fca5a33fff55a824b4987c4044f339a4df44c
plan_head_after: 38671accee989fed7be1cda865831ba23036ad7c
actuals:
  tokens: 9800
  tasks: 2
  commits: 1
completed: 2026-12-11
duration: 35min
---

# Quick 261211-cp1 (A-arc): O-ReverseDelay fluted dials: Summary

All 22 O-ReverseDelay dials are now the shared fluted dial (modules/ui/fluted-dial 1.2.0, unchanged) inside their unchanged `.knob` hit elements. The 1.23.0 value arc (`::before` conic ring), the `::after` cap, the green tick and the `--arc-track` token are gone. Only the index turns (`--fd-rot` on the `.knob`); index and dots are brown ink rgb(60, 47, 47). Version 1.23.0 -> 1.23.1, built, installed, auval-validated and committed as one 12-file temp-index commit, **38671acc**. No module commit, no tag, no push.

`commits: 1` = `git rev-list --count 133fca5a..HEAD`; no foreign commit landed during the run.

## In-flight verdict

READY, as planned. HEAD 133fca5a at start (the plan measured 50e9fd0c / 36fc1783; everything since touches other plugins). `git status -- plugins/O-ReverseDelay` empty; PLUGINS.md row and STATUS at 1.23.0; module.yaml 1.2.0 (last module commit 843fbb81); dial-scale selftest green. Registry carried 5 foreign worktree hunks (@198/457/525/663/732), still uncommitted after the commit.

## Sizes (measured by `cp1-probe.js size`, same as the plan)

| Class | Hit | Drawn | Inset | Scale | Dials | Ring offset | Own ring -> dots | Closest non-own obstacle |
|---|---|---|---|---|---|---|---|---|
| k62 | 62 | 62 | 0 | r 37, 7 dots 2.2 / 1.3, viewBox -41 82 | 14 | 0 (was 3) | 1.8 px | 2.64 px: grainSize dot 6 -> `#grain-link` focus ring (link menu keyboard-focused) |
| k56 | 56 | 56 | 0 | r 34, 7 dots 2.2 / 1.3, viewBox -38 76 | 6 | 0 (was 3) | 1.76 px | 3.8 px: sizeRandom dot 3 -> `#val-jitter` readout above |
| k46 | 46 | 38 | 4 | r 23, 7 dots 1.6 / 1.0, viewBox -26 52 | 2 | 3 (kept) | 1.4 px | 10.14 px: tukeyTaper dot 6 -> TAPER caption |

- **Overall minimum: 1.4 px**, grainTilt's top dot -> its own offset-3 focus ring (k46 ladder: 40 -> 0.0, 38 -> 1.4). Without own rings the minimum is 2.64 px (`after-probe-skipown`, report-only).
- **Facing dots:** minimum 9.4 px (grainSize <-> density, driftDepth <-> driftRate, feedback <-> lowCut). **No pair under 3 px.**
- No D-07 / D-08 / D-09 case: no dial omits a dot, no stepped dial, no obstruction.
- Note on the WINDOW ring: at offset 3 it sits OUTSIDE the 38 px dial's dots (band 26-28 px from centre, dots <= 24.6), whereas on k62 / k56 it sits inside the dots, on the rim. This is the plan's decision; see open question 1.

## Gates (base at HEAD 133fca5a -> after, worktree)

| Gate | Base | After |
|---|---|---|
| `check-ui-labels --plugin O-ReverseDelay` | 172 PASS, ALL CHECKS PASSED | 172 PASS |
| `tests/ui_frontend_check.js` | 193 PASS | 193 PASS |
| `tests/ui_tooltip_clamp_check.js` | 157 PASS | 157 PASS |
| `check-i18n --strict-v2` | exit 0, 51 localized plugins | exit 0 |
| dial-scale `--selftest` | exit 0 | exit 0 |
| `check-ui-canon` (report-only) | exit 0 | exit 0 |

Negative controls (each once, restored byte for byte with `cmp`):
- (i) `/css/fluted-dial.css` getResource branch removed -> check-ui-labels `FAIL: every requested resource was served — 404: /css/fluted-dial.css` (`== 5 FAILED ==`, the other four are [8b] overlaps from the unstyled dials); restored -> 172.
- (ii) the clamp check's new `copyFileSync` commented out -> `FAIL: no console errors on load — ... 404`, exit 1; restored -> 157.
- (iii) new `serve-stub.sh` on port 8799 -> `/css/fluted-dial.css` 200, bytes `cmp`-equal to the module file; HEAD's serve-stub.sh (temporary scratch copy, deleted) -> 404.

## After probe (`after-probe.json` pass: true)

- 87 views: en / fr / zh-Hans x (rest + 3 i18n states + 9 extra states), Tab-walk focus views per state, and ring-k62 / ring-k56 / ring-k46 focused views.
- Rect delta 0 px for every box outside the dials and every hit box; scroll metrics equal; DOM 22 bodies / 22 scales / 22 hits (14 / 6 / 2); each body and scale centred on its hit within 0.01 px at the class size; every scale is its `.knob`'s last child; circles match dial-scale output.
- `elementFromPoint` unchanged at the dial centre, centre + (3, -3), the planned top-dot and min-dot points (`.knob` itself at the centre).
- Rings: computed offsets 0 / 0 / 3, `:focus-visible` true.
- Hover / press: circles move 0 px, `.fluted-dial` transform none, hovered cap background carries rgb(248, 238, 220), rest cap does not.
- Colours: index and first dot rgb(60, 47, 47). Opacity per dial equal to 1.23.0 in every view (Rate inert at depth 0, Taper outside Tukey, Size while linked).
- **Interaction parity** vs 1.23.0 on mix (k62), sizeRandom (k56), grainTilt (k46, bipolar), grainSize and grainSize linked: drag, Shift-drag, wheel x3, ArrowUp x3, double-click entry on the readout and on the dial, Alt-click reset (mix 0.35, sizeRandom 0, grainTilt 0.5, grainSize 0.4316), values / readouts / angles equal; host 0 / 0.25 / 1 -> -135 / -67.5 / +135 deg.
- Probe deviation: run 1 failed only on `#level-in` (6.5 px), the stub-random live input line inside `#levelMeter`, whose height already varies 56-62.6 px between states inside the BEFORE run. `#levelMeter`'s descendants are now skipped in the rect compare (the container is still compared); run 2 passed.

## Same-session pixel pair (`cp1-pair.js`, 30 views: 3 langs x {rest, ring-k62, ring-k56, ring-k46, hover-k62} x 1x / 4x)

- **4x: 0 px outside the dial masks in every view. fr / zh-Hans: 0 px at 1x.**
- **1x en: 4-49 px**, two clusters:
  1. **Freeze segment buttons** (`#seg-freeze-off` / `#seg-freeze-on`), 9-20 px, max 1/255. The HEAD-vs-HEAD control (`SAME=1`) shows the same pixels (11-45 px, max 1/255, 1x en only): page noise, not this change.
  2. **Card corners in the COUNT / DRIFT gutter**: 4 px at (707,138) (708,138) (721,138) (722,138), max 5/255, the anti-aliased top-right corner of the COUNT card and top-left corner of the DRIFT card. Nearest dial scale box (driftRate) is 10 px away; no box moves (rects 0 px).
     - Bisection (`dbg2.js`, 1x en, `pair-analysis.json`): old vs old 0 px in 5 / 5 loads; **new vs new 4 px in 3 / 5 loads** (the converted page flips between two raster states by itself); all dial paint hidden on both sides still 4 px; all dial nodes `display: none` on both sides still 4 px; the module stylesheet or the `--fd-*` tokens added to the OLD page give 0 px.
     - So it is a 1x raster flip of the new page on two card corners, not dial paint and not a moved or restyled card. Same class as the coz (O-Polystutter) and coy (O-GrainScatter) residues. `pair.json` is left as measured (`pass: false`, worst 49, run 1); `pair-same.json` worst 45.

## Build / install

- `./scripts/build-and-install.sh O-ReverseDelay` (background, exact-process waiter first), exit 0.
- `auval -a`: `aufx ORvD OuDv - Ouaricon Audio Development: O-ReverseDelay-dev`; `auval -v aufx ORvD OuDv`: AU VALIDATION SUCCEEDED.
- Installed AU and VST3 binaries: `fd-cap-edge` 2, `--fd-rot` 6, `fluted-dial-pointer` 27, `.knob:hover > .fluted-dial` 1 (each). AU CFBundleShortVersionString 1.23.1. No unsuffixed variant. SAF clean before and after.
- **Release bundle: none.** No unsuffixed `O-ReverseDelay.component` / `.vst3` in `~/Library` or `/Library`, so nothing was copied to `backups/O-ReverseDelay/installed-release-*`.
- Source backup: `backups/O-ReverseDelay/v1.23.0/` (verify-backup passed; its dry-run build warning is the usual one).

## Commit

`38671acc improve: O-ReverseDelay v1.23.1 - fluted dials from the shared fluted-dial module (...)`, built on a temp index from OLD 133fca5a, `update-ref` guarded; branch and `git status --short` re-checked immediately before. 12 files: the 9 own paths plus PLUGINS.md (version and date cells only; name / status / type byte-identical), modules/registry.yaml (header 1.5.49 -> 1.5.50 + the fluted-dial used_by row) and module.yaml (used_by row). STATUS numstat `1 1`. SAF gitlink b6fe1882 unchanged. No tag. Post-check: no shared-file worktree line names O-ReverseDelay; the 5 foreign registry hunks are untouched. Plan verify lines: Task 2 PASS verbatim; Task 1 PASS except its final clause, which `require()`s a bare relative path (`plugins/...`) and so throws MODULE_NOT_FOUND. Every earlier `&&` clause passed, and the same clause with an absolute path passes.

## Deviations from Plan

1. **[Rule 3 - tooling] Live meter line in the rect compare.** As described above: `liveRectSel: '#levelMeter *'`. Scratch tooling only.
2. **[Rule 1 - tooling] Own focus ring as an obstacle.** The inherited probe never counted the hit's OWN outline (it skipped `inHit === el`), so the ring-gap assertion would have been vacuous. It now does. The grain-link menu's opacity-0 select maps to its visible `.grain-link` ring (focusMap). Scratch tooling only.
3. **1x pixel-pair residue** (above). Shipped, because it is 4 AA pixels at <= 5/255 that flip on the new page by itself, with 0 px movement and a clean old-vs-old control in that spot.
4. **Plan verify line 1** has a bare relative `require` path (above).
5. **Wording:** the CHANGELOG entry is hard-wrapped at 80 columns, and its Testing line states the 1x residue. A one-line comment over `.knob:focus-visible` reads "The ring hugs the dial edge, inside the printed scale (WINDOW: offset 3)." The WINDOW comment is 3 lines (was 4).

## Pointer-events

The body is `pointer-events: none` and the scale already is, so every press, wheel and double-click lands on the `.knob` exactly as before. Alt-click (capture on `knob.parentElement`, `knob.contains(e.target)`), tooltips (`closest('[data-tip]')`) and value entry are untouched; parity runs pass.

## Test files changed

- `tests/ui_tooltip_clamp_check.js`: `buildRoot()` copies `modules/ui/fluted-dial/css/fluted-dial.css` to `<root>/css/fluted-dial.css` and throws if the module file is missing. 157 PASS; negative-controlled (ii).
- `tests/ui-stub/serve-stub.sh`: `DIAL_CSS` with a missing-file guard and a `cp` to `$ROOT/css/fluted-dial.css`, plus a comment in the file's v1.22.0 style. Negative-controlled (iii).

## Open questions (plan's first option applied unless marked new)

1. Focus ring placement: offset 0 on k62 / k56 (ring on the rim, inside the dots, 1.8 / 1.76 px); offset 3 kept on k46 with 38-in-46 (ring outside the dots, 1.4 px). The two ring positions read differently (inside vs outside the scale). Alternatives: (a) all at offset 3 with 50 / 46 / 38 dials; (b) offset 4 with 52 / 48 / 40.
2. Cap colours: the 1.23.0 parchment stops. Alternative: the seed tokens `--knob-core` / `--knob-seg-1`.
3. Cap shadow: module default. Alternative: the softer 1.23.0 brown shadow via `--fd-shadow`.
4. Hover: cap brightening only, no lift; the brightening is subtle on the fluted dial. Alternative: an A3 / A4 body lift.
5. Tilt: no centre mark; the large 12 o'clock dot marks centre. Alternative: a centre tick plus `--no-centre` (D-07).
6. Focus ring colour: green. Alternative: brown.
7. `ui_frontend_check.js` §12 still carries a tick-class literal; it passes; wording clean-up later.
8. **New:** the 1x card-corner raster flip (4 px, <= 5/255): accept as raster noise (as C2 / D2), or investigate further?
9. A hands-on DAW check (Logic / Live) is still owed.

## Reusable scripts and screenshots

Scripts in `/private/tmp/claude-501/s/966688690358/scratchpad/cp1/`:
- probe and pixel tools: `cp1-probe.js` (size / before / after; own-ring obstacle, focusMap, extra hit points, Shift-drag, wheel x3, hover-cap check, class counts, `liveRectSel`; env NOPNG, SKIPOWN, OUTFILE), `cp1-pair.js` (`SAME=1`; env LANGS, DSFS, VIEWS, DEBUG cell clusters; hover view), `dbg2.js` (bisection variants V2 / V3 / V4), `geo.js`, `whatat.js`.
- conversion: `cp1-convert.js` (env K46 / D62 / D56; DRY=1) on `cp1-edit.js`.
- release bookkeeping: `cp1-cl.js`, `cp1-shared.js`, `cp1-commit.sh`, `cp1-build.sh`, `msg.txt`.
- config, gates, verify: `mkcfg.js` -> `cp1-config.json`, `cp1-base.sh` (`gates-base/`, `gates-after/`), `verify1.sh`, `verify2.sh`.
- records: `notes.md`, logs `base / size / before / after / after2 / after-gates / pair / pair-same / build / commit .log`, `after-probe-skipown.json`, `pair-run1.json`, `nc-*.txt`.

Screenshots and probe data (untracked): `plugins/O-ReverseDelay/.planning/improvements/261210-fluted-dial/`
- before / after full frames for en / fr / zh-Hans at 1x and 4x (rest, the last state, and each ring view);
- 4x crops: `{before,after}-crop-{k62,k56,k46,k62-focus,k56-focus,k46-focus,k62-hover,k62-linked}-4x.png`;
- `pair-*-4x.png` side-by-sides with their sources;
- `sizes.json`, `before-probe.json`, `after-probe.json`, `pair.json`, `pair-same.json`, `pair-report.json`, `pair-analysis.json`.

## Known Stubs

None.

## Self-Check: PASSED

- Commit 38671acc is HEAD on main, an ancestor of HEAD, has no tag, and was not pushed.
- `plugins/O-ReverseDelay`, PLUGINS.md and module.yaml are clean against HEAD (only the untracked improvements folder); registry.yaml holds the 5 foreign hunks only; nothing staged.
- Installed AU / VST3 1.23.1 carry the module stylesheet and the new markup; auval validates.
- No background work left running.
