---
title: "O-AmbiComp Stage 4 (Polish) — Execution Plan"
created: 2026-12-11
juce_version: "8.0.15"
summary: "Four phases, strictly serial, three user stops. Phase 4.0 (T1–T3, no version change): the ping variant gets its own plugin code and build tree, and the user runs host checks 2–4 on it before anything else. Phase 4.1 (T4–T7, 0.8.0): code review in five seams to CODE_REVIEW.md, Critical and Warning fixed with gates. Phase 4.2 (T8–T13, 0.9.0): harness home redirect, nine factory presets as a plain-unit C++ table shared with the harness, three excluded parameters, four preset gate rows with fault 11, localised names in the page. Phase 4.3 (T14–T20): French review sheet, listening material, CHANGELOG header and prepared 1.0.0 notes, registry and PLUGINS.md, install and full sweep of 0.9.0, verify checklist, Windows validate-only dispatch. Stage 4 ends at 0.9.x; /publish --version major makes 1.0.0."
stages: [4]
agents: [reviewers, dsp, gui, build-gate-runner]
---

# O-AmbiComp — Stage 4 Execution Plan (Polish)

## Goal

O-AmbiComp 0.9.x is built, installed and gated, and `/publish O-AmbiComp --version major` turns it into 1.0.0 with a one-line `VERSION` change.

1. Nine factory presets by use case appear in the preset bar, with names shown in en / fr / zh-Hans; every one passes rotation invariance and the ceiling gate in the harness (FUNC-08).
2. A preset load never moves Makeup, Bypass or SC Listen.
3. Engine, adapter, editor, page and harness have a review on record; no Critical or Warning finding is open.
4. Host checks 2–4 have a recorded result before the review starts; the rest of the host matrix has everything it needs for one verify session (COMPAT-03).
5. The user has a French review sheet, a listening set at orders 1, 3 and 4, and one ordered checklist for verify.
6. MSVC has compiled the plugin and `ambi-core` before the tag.

Requirements closed here: FUNC-08 (by gates; hands-on in verify). COMPAT-03 is prepared here and closed in verify.

Out of scope: any control beyond the 19; a manual; the Quad remap unless host check 3 fails; a change to `preset-manager`, `ambi-core` (unless a review finding requires it: STOP), `eb-garamond`, `fluted-dial`; tags. ARCHITECTURE.md and ROADMAP.md are checksummed contracts and are not edited.

---

## Inputs (required reading for the executor)

| File | Purpose |
|---|---|
| `stages/4-polish/CONTEXT.md` | Requirements and constraints. Binding, except where D1–D8 below replace it. |
| `stages/4-polish/RESEARCH.md` | Authoritative for the preset mechanism (§1), the page ladder (§2), gate rows and the home redirect (§3), the ping recipe (§4), review format (§5), listening material (§6), release mechanics (§8), pitfalls (§9). Read whole. |
| `Source/AmbiCompParamIds.h` (`kParams`) | Ranges, steps and choices for the preset table. |
| `modules/persistence/preset-manager/cpp/OuariconPresetManager.h` | `FactoryPresetDef`, `initializeFactoryPresets`, `setExcludedParameters`, `applyPresetJson`. Not edited. |
| `tests/render-harness/` (`main.cpp:112`, `harness_common.h` → `ParamSet`, `settingParams`, `expectFor`; `gates_21.h:505`, `gates_23.h:157, 491`) | Where the preset rows and fault 11 attach. |
| `plugins/O-Granulator` harness, at HEAD | The `CFFIXED_USER_HOME` re-exec form. Read-only. |
| `plugins/O-Octagon/CODE_REVIEW.md` | Review format and method. Read-only. |
| `plugins/O-Comp/CHANGELOG.md` | CHANGELOG header. Read-only. |
| `Source/ui/public/js/{app.js,i18n.js}`, `tests/ui_preset_probe.js`, `tests/i18n-states.json`, `tests/ui-stub/` | Page side of the presets. |
| `.claude/skills/plugin-publishing/SKILL.md` steps 2–4 | What `/publish` will do to `VERSION`, CHANGELOG.md and PLUGINS.md. |
| `stages/1-foundation/SUMMARY.md` → Host checklist; `stages/2-dsp/VERIFICATION.md` and `stages/3-gui/VERIFICATION.md` → Human Verification | Sources of the verify checklist (T19). |

---

## Plan-phase decisions

**User decisions (2026-12-11):**

- **D1** `output_gain`, `bypass` and `sc_listen` are excluded from presets: not saved, not reset, not applied.
- **D2** No factory preset sets `auto_gain`. The table gate rejects that key like `output_gain`.
- **D3** Factory names are localised in the page by the literal `setLabel` ladder of RESEARCH §2. File names stay English. The unscoped `Default` exemption is removed.
- **D4** Host checks 2–4 run on the ping build before the review. Execute builds the variant first and stops.
- **D5** Stage 4 ends at 0.9.x. `/publish O-AmbiComp --version major` makes 1.0.0. (The research recommended the other shape; this replaces CONTEXT's "1.0.0 built, installed, gated".)
- **D6** The CHANGELOG starts at 1.0.0. With D5 that entry is written by `/publish`: Stage 4 creates the file with its header only and prepares the entry text (T16).
- **D7** When 0.9.x is gated locally, the user pushes `main` and execute runs the validate-only Windows dispatch.
- **D8** The Public Domain Mark third-order set counts. Real-material listening stops at fourth order; orders 5–7 use synthetic encodes. The release notes say so.

**Claude defaults (not asked; say so if any should change before execute):**

- **P1 Versions and commits.** T1 commits the CMake ping variant with no version change (the option-off build is byte-identical, which T1 proves). 0.8.0 = review fixes. 0.9.0 = presets. A fix after T18 is 0.9.1. Only the last is installed. If the review finds nothing to fix, 0.8.0 is skipped and CODE_REVIEW.md is committed alone.
- **P2 Review split.** Five parallel reviewers on the seams of RESEARCH §5: (a) engine + `ambi-core`, (b) adapter, (c) editor and bridge, (d) page, (e) gate validity of the harness. Then every Critical and Warning is re-read by a second agent told to refute it. Only survivors are fixed.
- **P3 Preset set.** The nine of RESEARCH §1, values fixed in T9. All keep the limiter on.
- **P4 Preset table.** `Source/FactoryPresets.h`, plain units, only the values that differ from the defaults; included by the processor and by the harness. Conversion with `convertTo0to1` in the processor constructor.
- **P5 Sentinel.** `initializeFactoryPresets()` stays in the constructor, as in every other consumer. If the review (seam b) rates the constructor file write Warning or above, that is a STOP: the fix is in a shared module.
- **P6 Ping capture in release builds.** `capturePing()` is compiled only with `OAMBICOMP_PING_EDITOR` if reviewer (b) confirms it as a finding. G-CPU is then re-taken; audio rows must not change.
- **P7 Ping tree.** `build-ping/` at the repo root, added to `.gitignore` (our hunk only). It is rebuilt from the 0.9.x sources in T18 so the verify session checks the shipped processor.
- **P8 Files for the user** go to `~/Desktop/O-AmbiComp-verify/` (ping files, French sheet, listening set). Nothing there is committed.
- **P9 PLUGINS.md** moves to `📦 Installed | 0.9.x` in T17, because `/publish` requires it. STATUS.md records that `/publish` waits for the verify session.
- **P10 Release notes.** The 1.0.0 entry text is kept in `stages/4-polish/RELEASE-NOTES-1.0.0.md`, in the Added / Changed / Notes shape `/publish` step 3 produces, for the user to hand over at that prompt.

---

## Tasks

Roles: **V** = review agents, **S** = dsp-agent (no Bash), **G** = gui-agent, **R** = runner (builds, gates, controls, commits). `$S` = session scratch directory for logs.

### Phase 4.0 — Ping variant and host checks 2–4 (no version change)

**T1. [x] CMake: ping variant with its own identity (R)**
- `plugins/O-AmbiComp/CMakeLists.txt`: move `option(OAMBICOMP_PING_EDITOR …)` above `juce_add_plugin`; with the option on: `PLUGIN_CODE OuAp`, product name `"O-AmbiComp-Ping${OUARICON_DEV_SUFFIX}"`, `BUNDLE_ID com.ouaricon.O-AmbiComp-Ping`. The quoted product name keeps the literal `O-AmbiComp`; no comment containing the word `PRODUCT_NAME` or the token `juce_add_plugin(` above the real lines.
- `.gitignore`: `build-ping/`.
- Checks: `scripts/resolve-target.sh` prints target `O-AmbiComp` and product name `O-AmbiComp`; a build in `build/` with the option off gives VST3 and AU binaries byte-identical to the installed 0.7.1 (compare before and after the edit).
- Commit: `chore: O-AmbiComp - ping variant with plugin code OuAp …`, paths `plugins/O-AmbiComp/CMakeLists.txt .gitignore`.
- Depends on: none.

**T2. [x] Ping build, ping files, install beside 0.7.1 (R)**
- Single-plugin tree per RESEARCH §4 (`SKIP_PLUGINS`, `-DOAMBICOMP_PING_EDITOR=ON`), `ninja -C build-ping O-AmbiComp_VST3 O-AmbiComp_AU`, in the background.
- `tests/tools/make_ping.py` for N = 4, 9, 16, 25, 36, 49, 64 at 48 kHz into `~/Desktop/O-AmbiComp-verify/ping/`.
- Install the two `O-AmbiComp-Ping-dev` bundles by hand with the cache-clear sequence of CLAUDE.md. The installed `O-AmbiComp-dev` 0.7.1 is not touched.
- Checks: `auval -a` lists both `OuAc` and `OuAp`; `auval -v aufx OuAp OuDv` passes; both VST3 bundles present.
- Depends on: T1.

**T3. [x] Host checks 2–4 (user STOP)**
- Hand the user the procedure for checks 2–4 from `stages/1-foundation/SUMMARY.md` → Host checklist, with the ping file paths.
- **STOP.** Results are recorded in `stages/4-polish/HOST-CHECKS.md`. A failure selects its recorded fallback (`kDefaultOrder`, Quad remap, or the VST3-only relaxation) and is planned with the user before T4; an AU I/O change takes a version bump.
- Depends on: T2.

### Phase 4.1 — Code review and fixes (0.8.0)

**T4. [x] Review in five seams (V)**
- Reviewers per P2, in parallel, each given the code and the known candidates of RESEARCH §5 as questions, not conclusions: `capturePing` in release builds; the live dot when the host stops calling; `envDb` as a plain store; the constructor file write. Reviewer (e) checks that each gate can fail: stimulus above threshold, a control for every row family, no row that passes on an empty input.
- Gates are run, not read, where a finding depends on a figure.
- Depends on: T3.

**T5. [x] Refutation pass and `CODE_REVIEW.md` (V, R)**
- Every Critical and Warning goes to a second agent instructed to refute it against the source. Survivors keep their tier; refuted items are listed with the reason.
- Write `plugins/O-AmbiComp/CODE_REVIEW.md`: front matter (`version_reviewed: 0.7.1`, `depth`, `method`, `findings` counts, `status`), IDs `CR-nn` / `WR-nn` / `IN-nn`.
- **STOP** only if a surviving finding needs a change in `ambi-core` or `preset-manager`, or changes audio.
- Depends on: T4.

**T6. [x] Fix Critical and Warning (S for `Source/dsp` and processor, G for editor and page, R runs)**
- One fix per finding, each with a gate row or probe where one applies, and a negative control for each new row. Info tier stays listed, untouched.
- P6 if confirmed.
- A change under `Source/dsp` or in `runEngine`: full harness and controls F1–F10. A Stage 2 row changing value is a **STOP**.
- Mark each finding resolved in CODE_REVIEW.md with the commit and the gate.
- Depends on: T5.

**T7. [x] Sweep and commit 0.8.0 (R)**
- `VERSION 0.8.0`. Harness full (687 rows plus new ones), F1–F10 counts as in Stage 3 verify unless a new row is documented to change one, G-RT 0, G-CPU ≤ 5 % (unlocked screen). If the page or editor changed: binding probe, preset probe, check-i18n, both lints, check-ui-labels, contrast, tooltip clamp, boot-all-uis, Windows WebView2 gate.
- Commit: `feat: O-AmbiComp 0.8.0 - …`, paths `plugins/O-AmbiComp`. Not installed.
- Depends on: T6.

### Phase 4.2 — Factory presets (0.9.0)

**T8. [ ] Harness home redirect (R)**
- `tests/render-harness/main.cpp`: on entry, without the marker variable: make a directory under `$TMPDIR`, set `CFFIXED_USER_HOME`, `HOME` and the marker, `execv` self. Then assert `juce::File::getSpecialLocation (userHomeDirectory)` equals it before any processor exists; exit 3 otherwise. Child jobs inherit it. Correct the header comment at `main.cpp:112`.
- Checks: full harness unchanged (same row count, same figures); after the run `~/Library/O-AmbiComp` still does not exist.
- This task lands before T9 so no harness run ever writes the real bank.
- Depends on: T7.

**T9. [ ] `FactoryPresets.h`, processor wiring (S)**
- `Source/FactoryPresets.h` per P4. Values (plain units; everything else at its default):

  | Name | Values |
  |---|---|
  | Default | none |
  | Field Gentle | threshold −24, ratio 2, attack_time 30, release_time 300, knee 12 |
  | Field Firm | threshold −28, ratio 4, attack_time 10, release_time 200, knee 6 |
  | Bed Glue | threshold −20, ratio 1.5, attack_time 50, release_time 500, knee 12 |
  | Parallel | threshold −40, ratio 10, attack_time 1, release_time 80, knee 0, mix 40 |
  | Ceiling Only | ratio 1, lookahead 5 |
  | Omni Detector | detector_source 1 (Omni (W)) |
  | Low-Order Detector | detector_order 1 |
  | Peak Catch | detector_mode 1 (Peak), threshold −12, ratio 6, attack_time 1 |

- `PluginProcessor.cpp` constructor: `setExcludedParameters ({ output_gain, bypass, sc_listen })`, then build `FactoryPresetDef`s from the table and call `initializeFactoryPresets()`. Order matters: exclusions first.
- `VERSION 0.9.0` in the same change (the sentinel hides a table edit under an unchanged version).
- Depends on: T8.

**T10. [ ] Preset gate rows and fault 11 (S writes, R runs)**
- New `tests/render-harness/gates_40.h`, phase `40`:

  | Row | Tier | Checks |
  |---|---|---|
  | G-PRESET-TABLE | none | 8 ≤ count ≤ 10; every ID in `kParams`; no `output_gain`, `auto_gain`, `bypass`, `sc_listen`; no "/", "\\" or ":" in a name; names unique without regard to case; every value inside its range and on its step |
  | G-PRESET-FILE | processor | under the redirected home: for each preset, `loadPreset (name)`, all 19 parameters equal defaults + table; `output_gain` +6 dB, `bypass` on and `sc_listen` on before the load read the same after it; a user preset saved and reloaded carries none of the three keys |
  | G-PRESET-ROT | engine | G-ROT per preset at orders 1, 3, 7, limit as G-ROT (1e-5) |
  | G-PRESET-CEIL | engine | G-CEIL a per preset at +12 dB drive against the preset's own ceiling, limit as G-CEIL a (+0.01 dB) |

- Fault 11 under `OAMBICOMP_TEST_FAULTS`: a bad table (an `output_gain` key, a "/" in one name, `detector_order` 1.5) plus exclusions not set. `expectFor (11)` = TABLE and FILE rows. `expectFor (1)` gains the ROT rows, `expectFor (6)` the CEIL rows. `--fault` range 1..11 in the usage text.
- Vacuity guard: G-PRESET-CEIL asserts that the limiter reduced gain in each render (GR > 0), so a preset that never reaches the ceiling cannot pass empty.
- Checks: all new rows pass; F11 fails TABLE and FILE and nothing else; F1 fails every ROT row; F6 fails every CEIL row; the 687 earlier rows are unchanged. Run time taken from the first run; long runs in the background.
- A preset that fails ROT or CEIL is a **STOP** (the engine, not the preset, is at fault).
- Depends on: T9.

**T11. [ ] Page: localised factory names (G)**
- `scripts/i18n-{fr,zh}-glossary.js`: rows for the preset vocabulary first (field recording, bed, glue, parallel, ceiling, catch), re-read immediately before the edit; added rows only.
- `js/i18n.js`: nine `preset.*` LABELS in en / fr (`reviewed: false`) / zh (`'mt'`); remove the `Default` exemption.
- `js/app.js`: `labelPreset (el, name)` ladder with one literal `setLabel` line per name; the fallback branch deletes `data-i18n` before writing the plain name. Used for the bar (an adapter object whose `textContent` setter calls it, passed as `displayElement`) and for each list item in `buildPresetList`. `data-preset` and every value sent to the native side stay the English file name.
- Name-set gate: a node check (in `tests/ui_preset_probe.js`) that the names in the ladder equal the names parsed from `Source/FactoryPresets.h`, with a control (one name removed from a scratch copy fails).
- Depends on: T9.

**T12. [ ] UI gates for the preset bar (G writes, R runs)**
- `tests/ui_preset_probe.js`: the model's "pass every relay through its default" skips the three excluded IDs; factory rows: no delete control on a factory preset, translated face with English `data-preset`, factory → user preset → language change leaves the user's name intact (the `data-i18n` trap), prev / next walk the English sort order.
- `tests/ui-stub`: the stub's preset list carries the nine factory names.
- `tests/i18n-states.json`: one state appended **last** that shows the widest factory name in the bar and the open list; the state-count pin moved.
- Checks: check-i18n (all rules, repo-wide green), both lints, check-ui-labels in every state and language (bar and list do not clip at the widest language; `nowrap` on the name so a too-narrow bar is measurable), tooltip clamp, contrast, binding probe, boot-all-uis. Negative controls on scratch copies under `$S` (with the gitignored `modules/*.js` and fonts copied in).
- Depends on: T10, T11.

**T13. [ ] Sweep and commit 0.9.0 (R)**
- Full harness and controls F1–F11, G-RT 0, G-CPU ≤ 5 %, every UI gate of T12, Windows WebView2 gate.
- Commit: `feat: O-AmbiComp 0.9.0 - factory presets …`, paths `plugins/O-AmbiComp scripts/i18n-fr-glossary.js scripts/i18n-zh-glossary.js` (glossaries: our hunks only). Not installed yet.
- Depends on: T12.

### Phase 4.3 — Release preparation

T14, T15 and T16 are independent of each other.

**T14. [ ] French review sheet (R)**
- A node script under `$S` imports `js/i18n.js` and prints key, context (bound selector or label element), English, French for every `reviewed: false` entry (87 + the nine preset names) to `~/Desktop/O-AmbiComp-verify/french-review.md`.
- Check: row count equals check-i18n's unreviewed count. Flags are flipped by key after the user's read, in verify, not here.
- Depends on: T13.

**T15. [ ] Listening material (R)**
- To `~/Desktop/O-AmbiComp-verify/listening/`, by range request where a zip holds more than is needed: two Karinding FOA takes (Zenodo 24384943), the Phaidra train station scene (`o:104735`), one EigenScape file (Zenodo 2628463; BusyStreet or TrainStation, 2.16 GB). Downloads in the background.
- Check each file's header (channels, rate, bit depth) against RESEARCH §6. Third order: settle the channel order of the Phaidra file by a decode check; if it cannot be settled, use the first 16 channels of the EigenScape file and say so.
- Orders 5–7: synthetic encodes from the harness stimuli, written as WAV for the session.
- `stages/4-polish/LISTENING-MATERIAL.md`: source, DOI or URL, licence as read on the page at download, attribution line, checksum. No audio in the repo.
- Depends on: T13.

**T16. [ ] CHANGELOG header and 1.0.0 notes (R)**
- `plugins/O-AmbiComp/CHANGELOG.md`: O-Comp's header (through the "adheres to Semantic Versioning" line, which `/publish` step 4b anchors on) and no entry.
- `stages/4-polish/RELEASE-NOTES-1.0.0.md` per P10: features; gate figures taken from the T18 run (rotation invariance worst case, ceiling worst case, CPU at 64 channels); Notes: the limiter uses the 4× true-peak definition and a 16× meter can read up to +0.446 dB over the ceiling; SC Listen is not limited; presets leave Makeup, Bypass and SC Listen alone; listening material and its limit at fourth order (D8); Windows state after T20.
- Depends on: T13 (figures filled after T18).

**T17. [ ] Registry, PLUGINS.md (R)**
- `modules/registry.yaml`: the four O-AmbiComp `used_by` rows to 0.9.0 by hand (blob = HEAD + our hunks; the file carries other sessions' edits). `regen-registry-used-by.sh` is not run.
- `PLUGINS.md` row: `📦 Installed | 0.9.0`, today's date (our row only).
- Depends on: T13.

**T18. [ ] Install 0.9.0, validate, rebuild the ping variant (R)**
- `rm -rf ~/Library/O-AmbiComp/Presets/Factory` first (ghost factory files from development builds).
- `./scripts/build-and-install.sh O-AmbiComp`. `auval -a | grep -i ambicomp`, `auval` `[4,4] [9,9] [16,16]`, pluginval 10 on VST3 + AU with editor tests.
- After the first host or validator load: nine `.json` files and `.factory-version` = 0.9.0 under `~/Library/O-AmbiComp/Presets/Factory`.
- Full sweep on the installed sources: harness, F1–F11, G-RT, G-CPU, every UI gate, both validators. Figures into T16's notes.
- Rebuild `build-ping` from the same sources and reinstall the Ping bundles; both variants listed by `auval -a`.
- Depends on: T14–T17.

**T19. [ ] Verify checklist, SUMMARY, commit (R; G writes SUMMARY)**
- `stages/4-polish/VERIFY-CHECKLIST.md`: one ordered session. Order: ping variant first (host checks 5–6, COMPAT-03 in Reaper at orders 1–7 and on a Logic Quad track), then the installed 0.9.x (Stage 3 hands-on, eleven items; preset bar with real files: load each factory preset, save, overwrite refused on a factory name, delete, Makeup held across a load; names in three languages), then listening (Stage 2 list, eight items, on the T15 material), then the French sheet. Each item with its source file, the expected result and what a failure triggers.
- `stages/4-polish/SUMMARY.md`: what was built, every gate figure, review counts, deviations, the D1–D8 record, the `/publish` instruction (`/publish O-AmbiComp --version major`, notes from RELEASE-NOTES-1.0.0.md, after verify), removal of the Ping bundles and `build-ping/` after the session.
- Commit: `docs: O-AmbiComp 0.9.0 - Stage 4 …`, paths `plugins/O-AmbiComp modules/registry.yaml PLUGINS.md`. STATUS.md and REQUIREMENTS.md are updated by verify.
- Depends on: T18.

**T20. [ ] Windows validate-only dispatch (user STOP, then R)**
- **STOP:** the user pushes `main`.
- `gh workflow run` on the release workflow's `workflow_dispatch` path with `validate_only` true for O-AmbiComp; watch it. Pass = Windows build and pluginval 10.
- An MSVC failure is fixed as 0.9.1 (full sweep of T18 again, reinstall, registry and PLUGINS.md rows), pushed by the user, dispatched again.
- Result into SUMMARY.md and the release notes.
- Depends on: T19.

---

## Dependency graph

```
T1 ─ T2 ─ T3 (user STOP: host checks 2–4)
T3 ─ T4 ─ T5 ─ T6 ─ T7 (0.8.0)
T7 ─ T8 ─ T9 ─┬─ T10 ─┬─ T12 ─ T13 (0.9.0)
              └─ T11 ─┘
T13 ─┬─ T14 ─┐
     ├─ T15 ─┤
     ├─ T16 ─┼─ T18 ─ T19 ─ T20 (user STOP: push; Windows)
     └─ T17 ─┘
```

## Execution notes

- **Thresholds are fixed by this plan.** A miss is investigated or reported; no threshold, stimulus or preset value is changed to obtain a pass. STOP points with the user: T3 results; a review finding that needs a shared-module or audio change; a Stage 2 row changing value; G-CPU above 5 %; a preset failing ROT or CEIL; the push before T20.
- **Outside the plugin**, only these are edited: `.gitignore` (one line), added glossary rows, our hunks of `modules/registry.yaml` and `PLUGINS.md`.
- **Controls.** Each `--fault` run follows a `ninja` that reports the harness up to date; a fail count equal to the control's own on a clean build means a stale binary. Page-side controls run on scratch copies.
- **`grep` gates over `Source/`** exclude `Source/ui/public/modules`.
- **600 s watchdog.** Configure, ninja, harness, build-and-install, auval, pluginval and downloads run in the background with logs in `$S`.
- **Benches** (G-CPU, rAF probes) are not run with the screen locked.
- **Two installed variants.** `O-AmbiComp-dev` (`OuAc`) and `O-AmbiComp-Ping-dev` (`OuAp`) coexist from T2 to the end of verify. The cache-clear sequence runs at every install of either.
- **Commit discipline** (trunk-based on `main`, shared checkout): never `git add -A` / `commit -a`; `git branch --show-current` and `git status --short` immediately before each commit; new files through a temp index, the real index resynced for our paths only; `${SHA}:path` in zsh; `git log -1 --stat` after each; no tags.
- **Handoff.** After execute: `/clear` → `/plugin-verify O-AmbiComp 4-polish`.

## Success criteria

| Criterion | Proven by |
|---|---|
| 8–10 factory presets by use case (FUNC-08) | G-PRESET-TABLE; nine files after first load (T18) |
| No preset sets Makeup or Auto Makeup; a load leaves Makeup, Bypass, SC Listen alone (D1, D2) | G-PRESET-TABLE, G-PRESET-FILE, fault 11; preset probe exclusion rows |
| Every preset is rotation-invariant and holds its ceiling | G-PRESET-ROT, G-PRESET-CEIL with the GR > 0 guard; F1 and F6 fail them |
| Names localised, file names English, no "/" (D3) | Name-set gate, preset probe factory rows, check-i18n [13]–[15], check-ui-labels at the widest language |
| Harness never writes the user library | T8 assertion; `~/Library/O-AmbiComp` absent after harness runs |
| Review on record, no open Critical or Warning | CODE_REVIEW.md front matter; one gate or probe per fix |
| Audio unchanged unless a finding required it | 687 earlier rows unchanged, F1–F10 counts unchanged, G-RT 0, G-CPU ≤ 5 % |
| Host checks 2–4 answered early (D4) | HOST-CHECKS.md |
| COMPAT-03 ready for one session | Ping variant from the 0.9.x sources installed beside the release build; seven ping files; VERIFY-CHECKLIST.md |
| QUAL-01 on the final build | auval, pluginval 10 VST3 + AU, full sweep with F1–F11 (T18) |
| French sheet, listening set | Row count = unreviewed count; LISTENING-MATERIAL.md with licence and checksum |
| Ready for `/publish --version major` (D5) | PLUGINS.md `📦 Installed`; CHANGELOG.md header; RELEASE-NOTES-1.0.0.md; `resolve-target.sh` output unchanged |
| MSVC compiles plugin and `ambi-core` (D7) | Validate-only run green |

## Risks

- **1.0.0 is never gated locally (D5).** The tagged binary differs from the gated 0.9.x by the `VERSION` line and is built by CI. The factory sentinel changes with it, so 1.0.0 rewrites the nine files on first load; names are final at 0.9.0, so no ghost file results. SUMMARY states this.
- **A host check fails at T3.** The fallback changes the bus layout and every auval and harness bus row after it; the plan is revised with the user before T4.
- **Review volume.** Five reviewers over about 17 000 lines can return many Warnings; the refutation pass is the filter. A fix count that puts the DSP at risk is reported before T6 starts.
- **First localised preset names in the suite.** The reused name element and `applyI18n` can relabel a user preset after a language change; the probe row for that sequence is the guard. The French and Chinese lists are sorted by the English name.
- **Preset values are untested by ear.** The gates prove invariance and the ceiling, not taste; the verify session may change values, which is a 0.9.x bump (sentinel) and a re-run of the four preset rows.
- **Phaidra channel order unstated.** Settled by a decode check or replaced by truncated EigenScape (T15).
- **Shared checkout.** `modules/registry.yaml`, `PLUGINS.md`, the glossaries and `.gitignore` are touched by other sessions; re-read immediately before editing, commit our hunks only.
- **Repo-wide check-i18n.** Removing the `Default` exemption and adding keys must leave the repo-wide run green at the 0.9.0 commit.
