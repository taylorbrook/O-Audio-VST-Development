---
phase: quick-261211-cp0
plan: 261211-cp0
subsystem: ui
tags: [fluted-dial, scala-tuning-engine, compressor-unit, reverb-unit, analog-eq-unit, webview]
status: complete
run: A (Tasks 1-3) complete; Run B (Tasks 4-5) complete (all five landed)
requires:
  - fluted-dial 1.2.0 (modules/ui/fluted-dial, unchanged)
provides:
  - scala-tuning-engine 3.4.0 (A4 REF knob = fluted dial)
  - compressor-unit 1.5.0, reverb-unit 1.3.0, analog-eq-unit 1.5.0 (effect-strip knobs = fluted dial)
  - O-Bassoon 1.6.4, O-Bowed 1.10.6, O-Contrabass 1.12.7, O-Reed 1.7.5, O-Wind 1.22.5, O-Marimba 1.16.8 rebuilt and installed
  - "Run B: O-Bells 4.9.7, O-IntonationPad 2.11.6, O-MicrotonalSampler 1.29.6, O-Formant 1.34.6 (forked tuning-panel copies edited in place) and O-Lyrica 2.6.10 (built-in, 60 px) rebuilt and installed"
affects: [O-Bells, O-IntonationPad, O-MicrotonalSampler, O-Formant, O-Lyrica]
run_b_actuals:
  tokens: 11965
  tasks: 2
  commits: 7
  commits_note: "git rev-list --count 567ce934..bf3db5c8 = 7; 5 are Run B's (one per plugin), 2 (d1177a17, 8c7a4aaa, O-AmbiComp 0.9.0) are the other session's"
run_b_plan_head_before: 567ce934daed419a41fac175425c685c9e7fdf40
run_b_plan_head_after: bf3db5c86398cbc4be0449749c251845c158e4d2
actuals:
  tokens: 20968
  tasks: 3
  commits: 10
plan_head_before: 2081aef0a6cd58c1e8624e6f1bf40b9f5304c2bd
plan_head_after: 567ce934daed419a41fac175425c685c9e7fdf40
commits_note: "git rev-list --count 2081aef0..567ce934 = 11; one of them (de876dec, O-AmbiComp 0.8.0) is the other session's"
key-decisions:
  - "EQ scale r 26.5 (plan: 27.5): 27.5 left the top dot 0.5 px from the band button's keyboard focus ring; 26.5 balances ring and focus-ring clearance at 1.5 px each. The svg stays 60 px, same as the old notch svg"
  - "EQ dim states (band disabled / unit bypassed) cut the fluted ring's centre out under the cap (mask, r 14 px) so the flutes do not show through the faded cap; the 1.4.1 ring was hollow there too"
  - "Compressor / reverb index kept at the module default width; at 32 px it does not read heavy in the 4x crops"
completed: 2026-12-11
---

# Quick 261211-cp0: module-drawn, forked and built-in knobs become fluted dials (Summary, Runs A and B)

The A4 REF knob in scala-tuning-engine 3.4.0 and the compressor, reverb and EQ strip knobs (compressor-unit 1.5.0, reverb-unit 1.3.0, analog-eq-unit 1.5.0) are now the shared fluted dial. The 6 plugins that embed those modules were rebuilt, installed and committed one at a time. Only the index and marker turn; there are no behaviour changes.

## Run A ledger

| Module / plugin | Version | Commit | Dial sizes | Min dot clearance (where) | Gates before -> after |
|---|---|---|---|---|---|
| scala-tuning-engine | 3.3.0 -> 3.4.0 | 6624875f | ref 50 px, r 30, 7 dots | - | modcheck PASS, fluted-dial selftest 0 |
| O-Bassoon | 1.6.3 -> 1.6.4 | 40b80039 | ref 50/7 | 9.59 px (dot0 -> A4 REF caption) | labels 172 -> 172, tip 293 -> 293 |
| O-Bowed | 1.10.5 -> 1.10.6 | ab1c3a66 | ref 50/7 | 9.59 px (same) | labels 172 -> 172, tip 681 -> 681 |
| O-Contrabass | 1.12.6 -> 1.12.7 | 66dbca89 | ref 50/7 | 9.59 px (same) | labels 172 -> 172, ui_frontend_check 37 -> 37 |
| O-Reed | 1.7.4 -> 1.7.5 | 63dba828 | ref 50/7 | 9.59 px (same) | labels 214 -> 214, tip 758 -> 758 |
| O-Wind | 1.22.4 -> 1.22.5 | c97666c1 | ref 50/7 | 9.59 px (same) | labels 172 -> 172, tip 1111 -> 1111 |
| compressor-unit | 1.4.1 -> 1.5.0 | db85bfa5 | 32 in 40 (inset 4), r 19, 7 dots | - | modcheck PASS |
| reverb-unit | 1.2.0 -> 1.3.0 | 2a0e1522 | 32 in 40, r 19, 7 dots | - | modcheck PASS |
| analog-eq-unit | 1.4.1 -> 1.5.0 | 329e28ad | 46 ring + 28 cap, r 26.5, 11 dots | - | modcheck PASS |
| O-Marimba | 1.16.7 -> 1.16.8 | 567ce934 | comp/rev 32, EQ 46/28 | comp 1.9 / rev 1.9 px (dot3 -> strip top border); EQ 3.5 px (dot5 -> band button); focus ring 1.5 px; facing dots 9.26 px | labels 214 -> 214 |

check-i18n --strict-v2 stays "ALL CHECKS PASS - 51 localized plugin(s)" throughout, and the fluted-dial selftest and canon checks exit 0. Each plugin passed its after-probe (en / fr / zh-Hans, every state): 0 px movement and hit boxes unchanged. Interaction parity held for drag, host push, double-click, Alt-click and wheel. Each was built in the background, installed, checked with `auval -a` and `auval -v`, and its AU and VST3 binaries were grepped for the new markup.

Negative controls (the `/css/fluted-dial.css` getResource branch deleted, then restored byte-identical with `git diff --quiet`):
- O-Bassoon: labels 172 -> 169, with "404: /css/fluted-dial.css".
- O-Marimba: labels 214 -> 212, with the same 404.
- In both, the probe's stylesheet assertions fail.

## Pixel pairs (same session, 1x and 4x; old-vs-old control first)

| Plugin | Control | Real | Cause |
|---|---|---|---|
| O-Bassoon | 0 | 10 px, max 3/255, 1x zh-Hans st3-5, gear-button cell | The same cell alternates on old-page reloads (3 of 11) and with the dials hidden: glyph-raster noise |
| O-Bowed | 10 px / 1 | 10-30 px / 1, 1x st7, tab row | The control shows the same flicker |
| O-Contrabass | 0 | 4x st3 only, max 2/255 over the open settings popover and header (x 296-784, y 40-144) | Deterministic. Six invisible 2 px divs added inside the OLD knob reproduce the new pixels exactly, so Chromium re-rasterises that area when the paint list changes. Nothing visible moves |
| O-Reed | up to 65 px / 4 | up to 65 px / 4, header strip y 0-64 | The control shows the same flicker |
| O-Wind | 15 px / 1 | 5-20 px / 1, single cells | Rerun on their own, these cells match old vs new; noise |
| O-Marimba | 0 | 0 | - |

Every residue sits outside the dial masks, with 0 px movement, and each CHANGELOG Testing section describes it.

## Deviations from plan

1. **[Rule 1] EQ scale radius 26.5, not 27.5.** At 27.5 the top dot was 0.5 px from the LF band button's 2 px focus ring, which the plan's ladder did not include. At 26.5 the ring and focus-ring gaps are 1.5 px each. Generator: `dial-scale.js --size 46 --r 26.5 --dots 11`, a 60 px svg. Commit 329e28ad.
2. **[Rule 1] EQ dim-state ring mask.** The disabled-band and bypassed-unit dims fade the ring and cap separately. The ring is now a whole fluted disc, so its flutes showed through the faded cap. Both dim states now mask out the ring's centre under the cap, as the hollow 1.4.1 ring did. Commit 329e28ad.
3. **Probe tooling fixes** (scratch only):
   - obstacles are clipped to their ancestors' overflow boxes (a `select` inside a collapsed `.library-content` gave false hits)
   - neighbouring fluted dials painted under an opaque overlay are excluded (Bowed's sound-tab dials under the tuning panel)
   - the Tab walk only checks converted dials' dots and skips dots covered by an open popover (Marimba state 3 keeps the settings popover over the reverb strip)
   - the Tab walk now also runs in before mode, to restore any DOM it leaves behind
   - the hover check only runs where the dial takes the pointer
   - `BEFORE_BASE` rebuilt the before-probes from BASE_A module files after the scala edit
4. **Capture prefix `m-`**, not the plan's `cp0-`. The plan's verify lines need that path substitution.
5. **reverb-unit worktree registry desync.**
   - The worktree registry pass found its anchor `version: 1.2.0` twice, because the foreign `0.1.0 -> 1.2.0` hunks also match.
   - My loop went on to the commit, which builds from HEAD's blob, so commit 2a0e1522 itself is correct: header, version and description.
   - The worktree file was then rebuilt as HEAD plus exactly the five foreign hunks (lines 198/459/527/665/734). Only my own three lines changed. 5 foreign hunks remain.
6. Compressor / reverb index **not narrowed**: it does not read heavy at 32 px.

## Release bundles backed up

None. No unsuffixed (release) bundle of any of the six plugins was installed. The pre-change source backups are `backups/<P>/v<old>/` for all six, untracked.

## Test files changed

None in the repo. All probe, pair and convert tooling lives in the scratchpad.

## Tooling (scratch, `/private/tmp/claude-501/s/966688690358/scratchpad/cp0/`)

- `mkcfg.js` -> `cp0-config.json` (classes, consumers, modules)
- `cp0-probe.js <P> before|after` (env NOPNG, LANGS, OUTTAG, BEFORE_BASE)
- `cp0-pair.js <P> <BASE>` (SAME=1 control)
- `dbg-pair.js <P> <BASE> <lang> <state> <x,y,w,h> [N]` (env V=hide|none, PRE / PRESIDE, EXPR, DSF): residue bisection
- `whatat.js` (i18n states only)
- `cp0-convert-scala.js`, `cp0-convert-units.js` + `cp0-unitdocs.js`, `cp0-modcheck.js`
- `cp0-shared.js`, `cp0-commit.sh`, `cp0-build.sh`, `cp0-bump.js`, `cp0-changelog.js`, `cp0-base.sh`
- `ledger.tsv`, `notes.md`

## Screenshots

`plugins/<P>/.planning/improvements/261210-fluted-dial/m-*` for O-Bassoon, O-Bowed, O-Contrabass, O-Reed, O-Wind and O-Marimba, untracked: before/after 1x and 4x, per-class 4x crops, hover crops and pair crops.

## Run B (Tasks 4-5): forked and built-in A4 REF knobs

The A4 REF knob in the four forked tuning panels and in O-Lyrica's page is now the shared fluted dial. Each plugin was edited in place (never converged onto the module), probed, pixel-paired, gated, built, installed and committed before the next one started. Only the index turns, about the knob centre, through `--fd-rot`. Dots and index are brown ink. Drag, host push, value entry, double-click, Alt-click, wheel, readouts, ARIA and native-function names are unchanged. Each CHANGELOG states the pivot change.

### Run B ledger

| Plugin | Version | Commit | Knob | Min dot clearance (where) | Gates before -> after |
|---|---|---|---|---|---|
| O-Bells | 4.9.6 -> 4.9.7 | 88ee3731 | 50 px, r 30, 7 dots | 9.59 px (dot0 -> A4 REF caption) | labels 634 -> 634, tip 1523 -> 1523 |
| O-IntonationPad | 2.11.5 -> 2.11.6 | 45674332 | 50/7 (both angle writes changed) | 9.59 px (same) | labels 845 -> 845 |
| O-MicrotonalSampler | 1.29.5 -> 1.29.6 | 168586ee | 50/7 | 11.98 px (dot0 -> A4 REF caption), at 900x640, 720x480 and 1600x1080 | labels exit 4: 1847 PASS + the same 4 `[8][fr] label.savePreset x label.pcHint` lines (byte-identical) -> same; tip 501 -> 501; ui_frontend_check 34 -> 34 |
| O-Lyrica | 2.6.9 -> 2.6.10 | e1b3fa69 | 60 px, r 36, 7 dots (80 px svg) | 9.81 px (dot0 -> RÉF. A4 caption, fr) | labels 677 -> 677 |
| O-Formant | 1.34.5 -> 1.34.6 | bf3db5c8 | 50/7, `.ref-knob-container` kept, WR-19 pivot rule removed | 9.59 px (dot0 -> A4 REF caption) | labels 718 -> 718, tip 1794 passed -> 1794 |

- check-i18n --strict-v2 stayed "ALL CHECKS PASS - 51 localized plugin(s)" after every plugin; the fluted-dial selftest and canon checks exit 0.
- Every after-probe passes in en / fr / zh-Hans, in every tuning state and visualization view: every box outside the dial moves 0 px, the hit box is unchanged, and every dot clears every obstacle, including focus rings, by at least 9.59 px.
- Interaction records (host 400 / 420 / 440 / 480, drag up, off-centre drag, double-click, Alt-click, wheel; for Lyrica also a press outside the knob, double-click entry on knob and readout, Escape and typed 452) are identical before and after for all five.
- Each plugin was built in the background with `./scripts/build-and-install.sh`. `auval -a` lists the -dev AU and `auval -v` succeeds. The AU version matches. The AU and VST3 binaries contain `ref-knob fluted-dial` and the cap markup, and no `ref-knob-indicator`.
- After every commit the worktree `modules/registry.yaml` equalled HEAD plus exactly the 5 foreign hunks (lines 198/459/527/665/734, `0.1.0 -> 1.2.0`). The re-check reported RESYNC OK and POST OK each time.

### Run B pixel pairs (same session, 1x and 4x; old-vs-old control first)

| Plugin | Control | Real | Cause |
|---|---|---|---|
| O-Bells | 0 | 0 | - |
| O-IntonationPad | 1 px / 1 | 1 px / 1, same cell (interval list, ~450 px from the knob) | Raster flake; the control shows the same cell |
| O-MicrotonalSampler 900x640 | 2233 px / 11 (1x fr header band) | 35791 px / 14 (4x zh-Hans header paper texture, plus footer dial and caption edges) | The header band, two 4x zh texture cells and the en Circle-button cells each hash identically over 4-6 fresh loads per build: a non-reproducing raster flake on the paper texture. The CHANGELOG names the 14 vs 11 /255 |
| O-MicrotonalSampler 720x480 | 73659 px / 16 | 70461 px / 16 | The real result is below the control. The one novel area (a footer dial) also varies between old loads (1 of 5) |
| O-MicrotonalSampler 1600x1080 | 16 px / 1 | 16 px / 1 | No novel cells |
| O-Lyrica | 13 px / 2 (header) | 0 | - |
| O-Formant | 6 px / 3 | 3 px / 3 | Both cells (16,96 and 288,40) are in the control |

### Run B deviations

1. **[Rule 1] Probe tooling fixes** (scratch only, `cp0b/`):
   - **Stub overrides.** The O-Bells plugin-local stub pinned `getMasterTune` to 440, so host pushes read 440. The preamble route now overrides it. IntonationPad and Lyrica sliders ran on the stub's neutral 0..1 range; they now get a `rangeOverride` of 400..480. Lyrica needed `getParameterDefaults {masterTune: 0.5}` so Alt reset is observable.
   - **Clip waivers (`waiveClip`).** A view is waived only when the hit box itself is clipped by an ancestor; otherwise it still fails. `hiddenDots` skips dots that lie wholly outside an ancestor clip.
   - **Tooltip parity.** Tooltip captures on first hover, plus a `tipHover` capture in the view where hover help is on.
   - **`refSlider` interaction.** Added for the slider-backed knobs.
   - **Frame and naming options.** FW / FH / OUTTAG frame overrides; `vizSel`; pair preamble injection for served `index.html`.
   - All before-probes were rerun after these changes.
2. **Pre-existing matrix-view overflow, not fixed.**
   - O-Bells st16 (probe-added matrix view): the hit box is clipped by 23.31 px.
   - O-IntonationPad st21 (matrix view): the hit box is clipped by 14.92 px, and dots 4-6 are clipped away.
   - The old knob was clipped the same way in both. No dots were omitted.
3. **O-MicrotonalSampler at 720x480.** The knob sits under the fixed footer control strip until the tuning panel is scrolled, so the scripted press lands on the footer. This happens in the old page too, and parity compares like with like. The CHANGELOG says so.
4. **O-MicrotonalSampler commit amended once, before anything built on it.**
   - The first CHANGELOG said the 900x640 residue was "at or below" the control. It is 14/255 against 11/255.
   - I rebuilt the commit with only that CHANGELOG paragraph (and the matching commit-message line) corrected: `git diff ec2d5852 168586ee` = CHANGELOG 1 line.
   - The commit was rebuilt on the same parent, and `update-ref` was guarded on the old hash. The old commit ec2d5852 is unreferenced; nothing was pushed or tagged.
5. **O-Formant CSS comment.** The converter's comment now reads "WR-19 pivot correction retired: ...", not "WR-19 kept", because the rule is gone.
6. **Registry `scala-tuning-engine` used_by rows were stale and now read each plugin's current version:**

   | Plugin | Old row | New row |
   |---|---|---|
   | Bells | 4.9.4 | 4.9.7 |
   | IntonationPad | 2.11.3 | 2.11.6 |
   | MicrotonalSampler | 1.28.2 | 1.29.6 |
   | Lyrica | 2.6.7 | 2.6.10 |
   | Formant | 1.34.3 | 1.34.6 |

   Registry header 1.5.60 -> 1.5.65. The fluted-dial rows and module.yaml rows were bumped to match.
7. **Capture prefix `m-`**, as in Run A.

### Run B release bundles backed up

None. No unsuffixed (release) bundle of any of the five plugins was installed in either the user or system plug-in folders. The pre-change source backups are `backups/<P>/v<old>/` for all five, gitignored.

### Run B test files changed

None in the repo. All tooling lives in `/private/tmp/claude-501/s/966688690358/scratchpad/cp0b/`.

### Run B screenshots

`plugins/<P>/.planning/improvements/261210-fluted-dial/m-*` for the five plugins, untracked. For O-MicrotonalSampler, per frame with `-720` / `-1600` suffixes.

## Final suite-wide sweep (after bf3db5c8)

Scope: every plugin except O-AmbiComp, O-FreqPulse and O-Octagon (48 plugins).

- **Text markers** in each served UI root (tracked html / css / js, excluding `modules/` copies and `js/juce/`), checked for `.knob-stem`, `.knob-vine`, conic faces, track/fill arcs, `createKnobSVG`, `.ref-knob` indicators:
  - The hits are CSS custom properties (`--knob-track`, `--knob-fill`, `--knob-vine`, `--knob-stem`, `--knob-indicator`) and comments.
  - `createKnobSVG` in Bassoon / Bowed / Contrabass / Reed / Wind now builds fluted dials; the name was kept.
  - The `ref-knob` hits are the new fluted A4 REF markup.
  - Detune's `--knob-track` colours a range track and a toggle.
  - simpleDrumMachine's single `conic-gradient` is the velocity-slider thumb `.vel-thumb`.
  - `ref-knob-indicator` appears nowhere.
- **Render census** (`sweep-render.js`, en, at rest and after every i18n state): visible square elements whose class or id matches knob|dial|rotary, 14-130 px, that are not inside a fluted dial.
  - 77 leftovers. 75 are `svg.fluted-dial-scale` printed scales (the census rule does not count a scale placed beside its dial).
  - The other 2 are not rotary: `div.toggle-knob` (O-Detune, the 16 px toggle-switch thumb) and `span.sym-knob` (O-simpleWavetable, the ◆ legend glyph).
- **Result: no rotary control is still drawn the old way.**
- **`/css/fluted-dial.css`:** all 48 pages link it and all 48 serve it (a `fluteddial_css` / `fluted-dial.css` getResource branch in Source). No plugin shows a rotary control without serving it.

## A4 REF edit recipe, as used for Run B (scala-tuning-engine 3.4.0, commit 6624875f, is the reference diff)

1. **Constant.** Add before the class:
   - `const REF_DIAL_SCALE = '<verbatim output of node modules/ui/fluted-dial/tools/dial-scale.js --size 50 --r 30>';`
   - Add a one-line provenance comment.
   - O-Lyrica uses `--size 60 --r 36` instead.
2. **Markup.**
   - Replace the knob with `<div class="ref-knob fluted-dial" id="ref-pitch-knob">${REF_DIAL_SCALE}<div class="fluted-dial-cap"></div><div class="fluted-dial-pointer" id="ref-pitch-indicator"><div class="fluted-dial-index"></div></div></div>`.
   - Keep the ids so bindings stay the same.
   - O-Formant wraps the knob in `.ref-knob-container`; keep the wrapper.
3. **Angle writes.**
   - Every `indicator.style.transform = rotate(...)` becomes `indicator.style.setProperty('--fd-rot', `${angle}deg`)`, with the same angle law.
   - O-IntonationPad has two writes, around lines 110 (host masterTune listener) and 1085.
4. **CSS.**
   - `.ref-knob`: keep width/height, `border-radius: 50%`, `cursor`; add `position: relative; --fd-turn: 0s`; drop background / border / shadow.
   - Delete `.ref-knob-indicator`, including O-Formant's WR-19 `transform-origin` pivot fix. The pointer now turns about the centre; say so in the CHANGELOG.
   - Container-query sizes for a shrunken knob scale the svg by 68/50: a 40 px knob gets `> svg.fluted-dial-scale { width: 54.4px; height: 54.4px }`, a 36 px knob gets 48.96px.
5. **Host.** The page must serve and link `/css/fluted-dial.css` (symbol `fluteddial_css`). Check before probing; the negative control is to delete that getResource branch.
6. **Tooling.**
   - Add Run B consumers to `mkcfg.js`. Their `served` map must point at each plugin's own forked files, not modules/, because `cp0-pair.js` overwrites served files with `git show BASE:<path>`.
   - O-Lyrica needs a `ref60` class (drawn 60, r 36).
7. **Tab walk / neighbours.** Expect the same false-positive classes fixed above. The probe already handles them.

## Open questions

- O-Marimba and O-Contrabass: clicking another tab leaves the settings popover open over the page. This predates this change; is that intended?
- Two extra AUs are installed: `O-Contrabass-pre-2-5-dev` (OCb5) and `O-Contrabass-pre-port` (OCbP). This also predates this change; keep them?
- O-Bells and O-IntonationPad matrix views clip the A4 REF knob by 23 px and 15 px. This predates the change. Fix the tuning-tab overflow there?
- O-MicrotonalSampler at 720x480: the A4 REF knob sits under the fixed footer control strip until the panel is scrolled. This predates the change. Is that acceptable at the minimum size?
- The scala-tuning-engine `used_by` rows were 3-11 patch versions stale for these five plugins. Other modules' rows likely drift the same way (see the regen-registry memory note).

## Self-Check: PASSED (Run B)

- All 5 Run B commits are ancestors of HEAD bf3db5c8: 88ee3731, 45674332, 168586ee, e1b3fa69, bf3db5c8.
- No tags were created and nothing was pushed.
- The worktree registry is HEAD plus exactly the 5 foreign hunks. The own paths of all five plugins are clean against HEAD; only the untracked `m-*` captures remain.

## Self-Check: PASSED (Run A)

- All 10 commits are ancestors of HEAD 567ce934 (`git merge-base --is-ancestor`).
- No tags were created and nothing was pushed.
- The worktree holds only foreign uncommitted hunks: registry.yaml x5, O-AmbiComp, agent-memory and the i18n glossaries.
