---
phase: quick-261211-0wi
plan: 01
subsystem: ui
tags: [fluted-dial, webview, rollout, batch-261211-0wg, C1]
status: complete
requires: [modules/ui/fluted-dial 1.2.0]
provides: [fluted dials on O-Emulator, O-Tremolo, O-Bass, O-Bitrot, O-Orbit, O-SpectralShaper]
affects: [PLUGINS.md, modules/registry.yaml, modules/ui/fluted-dial/module.yaml]
tech-stack:
  added: []
  patterns: [placement A-lift (hit element keeps handlers; body + scale as last child), class inset twins "> .fluted-dial", --fd-rot on the hit element (on the body for SpectralShaper), body-only hover lift]
key-files:
  modified:
    - plugins/{O-Emulator,O-Tremolo,O-Bass,O-Bitrot}/{CMakeLists.txt,Source/PluginEditor.cpp,Source/ui/public/index.html,CHANGELOG.md,.planning/STATUS.md}
    - plugins/{O-Orbit,O-SpectralShaper}/{CMakeLists.txt,Source/PluginEditor.cpp,Resources/ui/index.html,Resources/ui/css/styles.css,CHANGELOG.md,.planning/STATUS.md}
    - plugins/O-Orbit/Resources/ui/js/app.js
    - plugins/O-SpectralShaper/Resources/ui/js/components/RotaryKnob.js
    - plugins/O-Bitrot/tests/{ui_drag_tooltip_check.js,ui_tooltip_clamp_check.js,ui_preset_menu_check.js,ui-stub/serve-stub.sh}
    - plugins/O-SpectralShaper/tests/ui_preset_menu_check.js
    - PLUGINS.md
    - modules/registry.yaml
    - modules/ui/fluted-dial/module.yaml
decisions:
  - "All six plugins drew at the planned sizes. Bitrot k50 stays at 42: its minimum is exactly 1.0 px (Tape Prob top dot to its caption), at the threshold, so the K50=40 step-down did not apply"
  - "Bitrot .knob.bipolar::after top -9px -> -7px (Rule 1): with the 2 px knob border gone, the Crush Env Amt centre tick would otherwise move 2 px"
  - "O-Orbit probe scroll stops 0 / 0.33 / 0.67 / 1: at two stops, three of the 11 dials never sat wholly inside the 226 px scroller"
plan_head_before: ba00137501bd3dba6415df512439eb6c98e3276f
plan_head_after: f0f0dd6682fe8b6a27dfd3990c1cb19b96af3c51
actuals:
  tasks: 3
  commits: 6
completed: 2026-12-11
---

# Quick 261211-0wi (C1): fluted-dial rollout to the conic no-stem knobs: Summary

The conic and seed knobs on six plugins (56 dials) are now the fluted dial from the shared fluted-dial module 1.2.0, placed with placement A-lift.

- **Hit elements:** each keeps its size, handlers, ARIA and bindings. It holds the dial body and, as its last child, the dial-scale SVG.
- **Rotation and lift:** only the index turns, via `--fd-rot`. The hover and press lift (1.05 / 0.98) scales the body only. The index and dots are brown ink (`--ink` on Orbit).
- **Release:** each plugin was patch-bumped, built, installed, checked with auval and committed on its own. The module itself was not changed. No tags, no push.

## Per-plugin results

| Plugin | Version | Commit | Dials | Drawn / hit per class (inset, r) | Min dot clearance (where) | check-ui-labels | ui_* gates | No scale / dropped dots |
|---|---|---|---|---|---|---|---|---|
| O-Emulator | 1.5.1 → 1.5.2 | 57cc69f3 | 4 | main 54 / 60 (3, r 32.5) | 2.3 px: Reverb top dot → caption | 130 → 130 | tip 140 → 140 | none |
| O-Tremolo | 1.11.2 → 1.11.3 | 5cadece0 | 2 | main 60 / 60 (0, r 36) | 1.8 px: Depth top dot → #speedValue | 130 → 130 | tip exit 1, 262 PASS, the one known [6] FAIL; 3 runs before and 3 after, identical | none |
| O-Bass | 1.8.4 → 1.8.5 | 7645a052 | 3 | main 57 / 65 (4, r 34) | 2.3 px: Output top dot → caption | 130 → 130 | tip 145 → 145 | none |
| O-Bitrot | 1.17.3 → 1.17.4 | 102bc192 | 30 | k50 42 / 50 (4, r 25); k58 50 / 58 (4, r 30); k56 56 / 56 (0, r 34); k42 40 / 40 (0, r 24) | 1.0 px: Tape Prob top dot → caption (k58 1.8, k56 2.7, k42 2.8) | 88 → 88 | drag 6, preset 35, clamp 220; 3 runs each side, identical | Crush Env Amt omits dot 3 (centre). Its centre tick is kept |
| O-Orbit | 1.4.6 → 1.4.7 | 5addd3ac | 11 | main 47 / 55 (4, r 28) | 1.5 px: Speed top dot → caption | 340 → 340 (2 runs each) | none exist | none |
| O-SpectralShaper | 1.10.3 → 1.10.4 | f0f0dd66 | 6 | main 56 / 56 (0, r 34) | 1.8 px: Mix dot → sidebar border | 172 → 172 | preset 32 → 32; 3 runs each side | none |

The after-probes passed for all six plugins:

- **Coverage:** en, fr and zh-Hans, every i18n state plus the extra states:
  - Emulator: consoles.
  - Bitrot: Free clock and crush panel.
  - SpectralShaper: keyboard focus.
  - Orbit: 4 scroll stops.
- **Layout:** every non-dial box moved 0 px, hit boxes are unchanged, and each dial is centred on its hit box.
- **Lift:** the body reads `matrix(1.05…)` on hover and `matrix(0.98…)` on press, and the hit element's transform stays none.
- **Interaction parity with the before run:** drag, host value push (angles −135 / −67.5 / 135), double-click value entry, Alt-click, wheel and keys.
  - Tremolo and Bass synced angles follow the 280° → 270° re-map.
  - Orbit Tilt's Alt-click lands at 0.0 both before and after. This is a stub artefact: the generic stub's range is 0..1, so `scaledToNorm(0)` gives 0. It is not a plugin change.
- **Other gates:** check-i18n `--strict-v2` passes on every plugin, and `check-ui-canon` exits 0.

Builds:

- Each build ran `build-and-install.sh` in the background.
- auval lists every plugin's `-dev` AU.
- Both installed binaries contain the module CSS, `--fd-rot`, `fluted-dial-pointer` and the body-lift rule, and the AU version matches.
- **Release-variant bundles swept:** O-Tremolo, O-Bitrot and O-SpectralShaper (VST3 and AU each). None for Emulator, Bass or Orbit.

## Facing dots under 3 px

None. The minimum facing-dot gap per plugin:

| Plugin | Gap | Pair |
|---|---|---|
| Emulator | 51.6 px | — |
| Tremolo | 46.9 px | — |
| Bass | 20.9 px | — |
| Bitrot | 16.9 px | CD Prob ↔ CD Severity |
| Orbit | 49.9 px | — |
| SpectralShaper | 12.4 px | Mix ↔ Attack, and the other row pairs |

## Deviations from Plan

### Size deviations
None. Every class drew at its planned size (PLAN D-03/D-11).

### Auto-fixed issues

**1. [Rule 1 - Bug] O-Bitrot bipolar centre tick offset**
- **Found during:** Bitrot conversion (planned in advance).
- **Issue:** `.knob.bipolar::after { top: -9px }` counted from inside the 2 px border, which the dial removes.
- **Fix:** `top: -7px`, with a comment, so the tick stays exactly where it was. The crop confirms it.
- **Commit:** 102bc192

**2. [Rule 3 - Blocking] Probe stub access for plugin-specific stubs**
- **Found during:** the O-Bitrot before-probe, and again for SpectralShaper.
- **Issue:** `window.__stubStates` exists only in the generic stub.
- **Fix:** added `CFG.stubImport`, which imports `getSliderState` from the page's own `/js/juce/index.js` (the same module instance). Scratch tooling only.

**3. [Rule 3 - Blocking] Orbit probe coverage**
- **Issue:** with scroll stops 0 and 1, three dials (distance, air absorption, centre diverge) were never wholly visible.
- **Fix:** added stops 0.33 and 0.67, so all 11 dials are measured.

**4. [Rule 1 - Bug] Probe hover re-centre**
- **Issue:** a wheel step on Orbit's Mix scrolled the page, so the hover probe missed the dial.
- **Fix:** the probe now scrolls the dial into view and re-centres before the lift check. Scratch tooling only.

### Probe stall (transient)
The first SpectralShaper before-probe took 923 s. The zh-Hans 4x screenshot stalled for about 15 min. It also failed on the stub, as in deviation 2. After the stub fix the rerun took 26 s.

## Test files changed (each negative-controlled once)

| File | Change | Negative control (change reverted) |
|---|---|---|
| `plugins/O-Bitrot/tests/ui_drag_tooltip_check.js` | Reads the index angle from `--fd-rot` | Fine-move check FAILs (5 PASS / 1 FAIL) |
| `plugins/O-Bitrot/tests/ui_tooltip_clamp_check.js` | Copies the module stylesheet into its buildRoot tree | 404 console-error FAIL |
| `plugins/O-Bitrot/tests/ui_preset_menu_check.js` | Copies the module stylesheet into its buildRoot tree | 404 console-error FAIL |
| `plugins/O-Bitrot/tests/ui-stub/serve-stub.sh` | Copies the module stylesheet | `/css/fluted-dial.css` returns 404 instead of 200 |
| `plugins/O-SpectralShaper/tests/ui_preset_menu_check.js` | Copies the module stylesheet | 404 console-error FAIL |

Emulator's getResource branch was also negative-controlled: removing it makes check-ui-labels fail with a 404 on `/css/fluted-dial.css`.

## Shared rows and commit hygiene

- **Commits:** six. Each was built from a temp index seeded from HEAD, with `update-ref` guarded on that HEAD. None touched O-AmbiComp, `.claude/agent-memory`, `.planning/` or `libs/SAF`.
- **SAF:** the gitlink is unchanged at `b6fe1882` and the SAF worktree is clean.
- **registry.yaml:** the header went 1.5.24 → 1.5.30, one bump per commit. The fluted-dial `used_by` lists all six at their new versions. Only the five foreign hunks (@198 / 457 / 525 / 663 / 732) remain uncommitted in the worktree.
- **PLUGINS.md:** one row per plugin, no duplicates.

## Reusable scripts and screenshots

**Scripts,** in `/private/tmp/claude-501/s/966688690358/scratchpad/0wi/`:

| Script | Purpose |
|---|---|
| `0wi-probe.js` | before / size / after modes; adds `stubImport`, multi-stop scroll and `remap280` |
| `0wi-edit.js` | anchored all-or-nothing editor |
| `conv-<Plugin>.js` | one converter per plugin |
| `0wi-shared.js` | PLUGINS.md row, registry header and `used_by`, module.yaml |
| `0wi-commit.sh` | temp-index commit with the SAF guard |
| `0wi-build.sh` | build and install, then the auval and binary-content checks |
| `0wi-changelog.js` | CHANGELOG entry from the config sentences and the after-probe |
| `base.sh`, `bitrot-base.sh`, `tremolo-base3.sh` | gate runners |
| `0wi-config.json` | per-plugin probe and converter config |
| `ledger.tsv` | per-plugin results ledger |

**Screenshots,** untracked: `plugins/<Name>/.planning/improvements/261210-fluted-dial/`. Each folder holds before and after 1x / 4x captures, dial crops, `sizes.json` and the before / after probe JSON.

## Known Stubs
None.

## Open questions
- O-Bitrot k50 has a 1.0 px minimum (Tape Prob top dot to its caption). It meets the threshold but has no margin. Stepping down to 40 gives 2.0 px if that is wanted visually.
- O-Orbit's Tilt Alt-click cannot be checked in the generic stub, because the stub's range is 0..1 rather than the real one. It needs a hands-on check in the DAW.

## Self-Check: PASSED
- All six commits are ancestors of HEAD: 57cc69f3, 5cadece0, 7645a052, 102bc192, 5addd3ac, f0f0dd66.
- `git rev-list --count ba001375..HEAD` = 6.
- All modified files exist, and every plugin is clean against HEAD.
- The plan's three `<automated>` verify commands (Tasks 1–3) each exit 0 against the committed tree.
