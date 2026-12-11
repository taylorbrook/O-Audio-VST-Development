---
phase: quick-261211-0wh
plan: 01
subsystem: ui
tags: [fluted-dial, webview, rollout, batch-261211-0wg, B1]
status: complete
requires: [modules/ui/fluted-dial 1.2.0]
provides: [fluted dials on O-Chorus, O-DigiDelay, O-Freeze, O-Detune, O-Strata, O-Prism]
affects: [PLUGINS.md, modules/registry.yaml, modules/ui/fluted-dial/module.yaml]
tech-stack:
  added: []
  patterns: [placement B (drag box kept, dial inset), twin "> .fluted-dial" inset rules per width rule, FD_SCALES + fdClass for JS-built dials]
key-files:
  modified:
    - plugins/{O-Chorus,O-DigiDelay,O-Freeze,O-Detune,O-Strata,O-Prism}/{CMakeLists.txt,Source/PluginEditor.cpp,Source/ui/public/index.html,CHANGELOG.md,.planning/STATUS.md}
    - PLUGINS.md
    - modules/registry.yaml
    - modules/ui/fluted-dial/module.yaml
decisions:
  - "Prism/Strata fx pair: two stable sizings exist (fx 52 / Mix 72 and fx 56 / Mix 66); chose 52 / 72 to keep the effect Mix dials at the planned full 72 px"
  - "O-Strata terFreq: host-angle check is relative to before only (TERFREQ_ADAPTER log view)"
plan_head_before: 37b718e6e9c2defe568f9694a940a87cb71b7c7c
plan_head_after: dc853c6cfbfbf960efd2540ec75298e4e567a938
actuals:
  tasks: 3
  commits: 6
completed: 2026-12-11
---

# Quick 261211-0wh (B1): fluted-dial rollout to the vine-knob plugins — Summary

The vine-arc knobs on all six plugins (181 dials) are now the fluted dial from the shared fluted-dial module 1.2.0, placed with placement B. Each plugin was patch-bumped, built, installed, checked with auval and committed separately, with O-Prism last. No module change. No tag, no push.

## Per-plugin results

| Plugin | Version | Commit | Drawn / hit per class (inset) | Min dot clearance (where) | check-ui-labels | Tip check | Dropped dots |
|---|---|---|---|---|---|---|---|
| O-Chorus | 1.10.3 → 1.10.4 | b4d52e84 | main 36 / 48 (6) | 1.92 px: Mix top dot → preset Load button | 88 → 88 | 345 → 345 | Rate, Depth, Voices omit dot 3 (top). The title box sits on their hit boxes; the dot would sit −0.1 px into the title in zh-Hans with the gear open |
| O-DigiDelay | 1.9.4 → 1.9.5 | a01e90b6 | main 50 / 60 (5) | 1.8 px: Spread top dot → caption | 130 → 130 | 300 → 300 | none |
| O-Freeze | 2.9.2 → 2.9.3 | 2e2c6df8 | main 60 / 60 (0); LFO 38 / 42 (2) | 1.42 px: LFO Rate top dot → Drift LFO caption | 130 → 130 | 426 → 426 | none |
| O-Detune | 1.10.3 → 1.10.4 | 12a5a060 | medium 52 / 52; large 64 / 64; small 44 / 44 (all 0) | 2.4 px: Blend → Blend caption | 130 → 130 | 532 → 532 | Blend omits dot 5 (centre). One-off: Blend fits 56, Mix fits 64; the dot sat −2.7 px into the caption |
| O-Strata | 1.1.5 → 1.1.6 | 2b69fc43 | std 42 / 52 (5); primary 54 / 64 (5); fx 52 / 60 (4); fxPrimary 72 / 72 (0); refPitch 64 / 64 (0); footer 28 / 44 (8); terrain 56 / 64 (4); terrainPrimary 64 / 72 (4); terrainSub 54 / 56 (1) | 1.3 px: Osc A Position → Osc A section header. terFreq → terrain header and terBlur → image-row border are also 1.3 px | 1810 → 1810 | 3215 → 3215 | none |
| O-Prism | 1.31.0 → 1.31.1 | dc853c6c | the six shared classes, same values as O-Strata | 1.3 px: Osc A Position → Osc A section header | 1054 → 1054 | 2851 → 2851 | none |

Other gates on every plugin:
- `check-i18n --strict-v2`: pass. Module selftest: pass. `check-ui-canon`: report-only, exit 0.
- O-Strata `ui_layout_check`: 607 passed, 0 failed, both before and after.
- O-Strata `ui_shell_diff_check`: exit 2. The 4 FAIL lines match the re-measured baseline. See open question 2 for a flaky count.

After-probes passed on all six plugins:
- Non-dial boxes moved 0 px in en, fr and zh-Hans across every gate state (Prism 24, Strata 42). Hit boxes and elementFromPoint results are unchanged, including O-Strata's inert terrain dials.
- DOM dial counts: 8 / 6 / 10 / 9 / 81 / 67.
- Interaction matches the before run: drag, host value push, value entry, double-click, Alt-click, wheel and arrow keys.
- No transform on hover or press. Page errors are unchanged.
- O-Detune: the engine-dim law fades the whole dial across 69 samples with max error 0.
- Each installed AU and VST3 contains the module stylesheet. The installed AU reports the new version.

## D-09 cases and open-question decisions applied

- **D-09 cases:**
  - O-Chorus Rate, Depth and Voices drop dot 3 (top). The title rests on their hit boxes.
  - O-Detune Blend drops dot 5 (centre). It is a one-off and keeps the 64 px class size.
  - No other dial has omitted dots. Every dial has a scale.
- **Footer dials (OQ2):** the O-Prism and O-Strata Master and Osc Mix dials sit on the ink strip. Their dots use `--text-muted-on-dark` via the `.knob-visual.small > .fluted-dial` twin; the index stays `--ink`.
- **Bipolar dials with no centre mark (OQ3)** keep a full scale. This covers Chorus tone and the Prism/Strata pan, coarse, fine, env depths, EQ gains, terCX and terCY.
- **Stepped dials with no pips (OQ4)** keep a normal scale. This covers Chorus voices and the Prism/Strata unison counts.
- **Other rules:** no hover or press transform; `--fd-turn: 0s` everywhere; only `.fluted-dial-pointer` turns.

## Deviations from the planning table

1. **[Rule 1] O-Prism / O-Strata std is 42 px, not 44 (inset 5, not 4).** At 44 px, the real-circle probe puts a 2 px big dot 0.6 px from its nearest obstacle, which fails the 1.0 px rule. The planning probe gave 1.5 px.
2. **[Rule 1] O-Prism / O-Strata fx is 52 px, not 60 (inset 4, not 0).** At 60 px, an fx dial's side dot overlaps the neighbouring fx Mix dial's side dot by −2.6 px. The planning probe modelled neighbours as bodies without dots.
   - Iterating the neighbour model gives two stable pairs: fx 52 with Mix 72, and fx 56 with Mix 66.
   - I forced fx 52 / Mix 72, which keeps the Mix dials at the planned full 72. The probe then reached a stable result with no D-09 cases. Clearance between the two is 1.99 px.
3. **O-Strata terFreq interaction check.** The knob is a log-range view (TERFREQ_ADAPTER), so host norm 0.25 shows at 33.96°, not −67.5°. That is the same value as before. I exempted this dial from the absolute-angle assertion only (`noHostAngle`); the before/after equality still applies.
4. **O-Prism / O-Strata backups.** A zsh word-split slip ran the backup template after conversion, into wrong folder names. I deleted those folders and rebuilt `backups/O-Strata/v1.1.5` and `backups/O-Prism/v1.31.0` from the working tree, with the 4 changed files written from HEAD blobs. `verify-backup.sh` passes on both.
5. **STATUS drift closed.** O-Detune STATUS read 1.10.2 and O-Strata read 1.1.4; both now read the new version.

All other classes match the plan's sizes: Chorus 36, DigiDelay 50, Freeze 60 / 38, Detune 52 / 64 / 44, Prism/Strata primary 54, fxPrimary 72, refPitch 64, footer 28, terrain 56, terrainPrimary 64, terrainSub 54.

## Module, registry, shared files

- **Module:** fluted-dial 1.2.0, no module commit. Every scale was generated by `modules/ui/fluted-dial/tools/dial-scale.js` at HEAD. Prism and Strata share byte-identical scale strings.
- **Registry header:** version 1.5.18 → 1.5.24 (one bump per plugin); last_updated 2026-12-11.
- **Uncommitted foreign hunks:** the working-tree registry still has the 5 foreign hunks at lines 198, 457, 525, 663 and 732. None of them was committed.
- **module.yaml and registry `used_by`:** each of the six plugins is listed exactly once.
- **PLUGINS.md:** six version/date updates, no duplicate rows.
- **Batch state:** no tags at HEAD. `git status` is clean for all six plugin trees.

## Test files changed

None.

## Known stubs

None.

## Pending

- **DAW hands-on** for all six, which no gate covers: the look at host scale, drag feel, footer dials on the dark strip, and the Detune engine dim while Blend is automated.

## Open questions

1. **Neighbouring scales nearly touch on the Prism/Strata effect rows and osc cards.** Side dots of adjacent dials sit about 2 px apart (fx ↔ Mix 1.99 px; Position ↔ Level similar), so the pair can read as a doubled dot between the dials. It passes the 1.0 px rule. See `pair-fxPrimary-en-4x.png` and `pair-primary-fr-4x.png` in `plugins/O-Prism/.planning/improvements/261210-fluted-dial/`. Options:
   - leave it;
   - omit the facing side dots (D-09 style);
   - accept fx 56 / Mix 66.
2. **Flaky O-Strata shell-diff counts.** shell-base.txt has tuning 162 (bbox 563x723@14,77). The re-measured HEAD run gave tuning 158, the same as the other three tabs.
   - After the conversion, the full gate run showed mod 188 (bbox 102x49@549,751, the footer area) and tuning 162 once.
   - Two standalone reruns both gave four × 158 (28x8@549,792), the same as the re-measured baseline.
   - The same tuning flake appears at HEAD, so this looks like render timing. Because the mod blip is in the footer-dial area, it is still worth a look.
   - The plan's automated verify compares FAIL lines byte-for-byte with shell-base.txt (tuning 162), so it can fail on a 158 tuning run.

## Artefacts (untracked)

- **Screenshots (before/after 1x + 4x, crops, same-session HEAD-vs-tree pairs, sizes.json, before/after-probe.json):** `plugins/<Plugin>/.planning/improvements/261210-fluted-dial/` for each of the six.
- **Scripts:** `/private/tmp/claude-501/s/966688690358/scratchpad/0wh/` (`0wh-probe.js`, `0wh-convert.js`, `0wh-conv.js`, `0wh-config.json`, `0wh-pair.js`, `0wh-changelog.js`, `0wh-shared.js`, `0wh-commit.sh`, `0wh-build.sh`, `base.sh`, `ledger.tsv`, `notes.md`, `shell-base.txt`, gate logs).

## Self-Check: PASSED

- Commits b4d52e84, a01e90b6, 2e2c6df8, 12a5a060, 2b69fc43 and dc853c6c are on main (6 commits after 37b718e6).
- auval lists all six -dev units.
- Every after-probe.json has `pass: true`.
