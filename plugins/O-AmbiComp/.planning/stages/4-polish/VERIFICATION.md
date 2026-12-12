# Stage 4: Polish - Verification

## Verification Date

2026-12-11 (gates and validators), closed 2026-12-12

Every automated figure below was re-measured in this session on a forced recompile of the 0.9.0 sources, not copied from SUMMARY.md. The hands-on results are the user's report of the session run from `VERIFY-CHECKLIST.md`; where the disk state could check a reported item, it was checked (Issues Found, 1).

## Goal-Backward Analysis

### Original Goals (PLAN.md → Goal; CONTEXT.md as amended by D1–D8)

1. Nine factory presets by use case in the preset bar, names in en / fr / zh-Hans, each passing rotation invariance and the ceiling gate (FUNC-08).
2. A preset load never moves Makeup, Bypass or SC Listen.
3. Engine, adapter, editor, page and harness have a review on record; no Critical or Warning finding open.
4. Host checks 2–4 recorded before the review; the rest of the host matrix closed in one verify session (COMPAT-03).
5. French review sheet, listening set at orders 1, 3 and 4, one ordered checklist; the session run.
6. MSVC has compiled the plugin and `ambi-core` before the tag.
7. 0.9.x built, installed and gated; ready for `/publish O-AmbiComp --version major`.

### Deliverables

1. `Source/FactoryPresets.h` (nine presets, 29 values, plain units), processor wiring, `labelPreset` ladder and nine `preset.*` labels in three languages; harness rows G-PRESET-TABLE / FILE / ROT / CEIL with fault 11.
2. `setExcludedParameters ({ output_gain, bypass, sc_listen })` before `initializeFactoryPresets()`.
3. `CODE_REVIEW.md`: 0 Critical, 8 Warning, 34 Info; WR-01…WR-08, IN-05, IN-09 fixed in 0.8.0, each with a gate; 32 Info open.
4. `HOST-CHECKS.md` (checks 2–4 pass); ping variant `OuAp` from the 0.9.0 sources; seven ping files and `ping-4-quad.wav`.
5. `french-review.md` (96 entries), `LISTENING-MATERIAL.md` and the files, `VERIFY-CHECKLIST.md`.
6. Not delivered: T20 waits for a push of `main`.
7. 0.9.0 installed (VST3 + AU, dev branding); `CHANGELOG.md` header; `RELEASE-NOTES-1.0.0.md`; PLUGINS.md `📦 Installed | 0.9.0`; four registry rows.

### Goal Achievement

| Goal | Status | Evidence |
|------|--------|----------|
| 1 Factory presets | ✅ Achieved | G-PRESET-TABLE: 9 presets, 29 values, 0 defects. G-PRESET-ROT 27 rows, worst 2.25e-07 (gate 1e-5). G-PRESET-CEIL 27 rows, −0.0164 … −0.0197 dB re the ceiling (gate +0.01), limiter GR ≥ 20.88 dB in every render. Nine `.json` files and sentinel 0.9.0 under `~/Library/O-AmbiComp/Presets/Factory`. Preset probe 56 checks. Hands-on C1, C2, C8: pass (user) |
| 2 Makeup, Bypass, SC Listen held | ✅ Achieved | G-PRESET-FILE b: the same after the load in 9 of 9 presets; c: a user preset carries 0 of the three keys; fault 11 fails TABLE and FILE a / b / c (4 rows). Hands-on C3: pass (user) |
| 3 Review on record | ✅ Achieved | `CODE_REVIEW.md` front matter `status: warnings_resolved`; each of the eight fixes has a row or probe that passed here, and controls F12 / F13 / F14 fail 3 / 1 / 14 rows. Hands-on B2 (WR-04), B9 (WR-07), B10 (WR-08), B11 (WR-06), D10 (WR-02): pass (user). **WR-05 hands-on (C6) not run** |
| 4 Host matrix (COMPAT-03) | ✅ Achieved | Checks 2–4 on the 0.7.1 processor (`HOST-CHECKS.md`); A1–A4 on the 0.9.0 ping variant: pass (user). auval `[4, 4] [9, 9] [16, 16]` on `OuAc` and `OuAp` |
| 5 Session material; session run | ⚠️ Partial | A, D and E complete; B complete except the user-preset half of B8; **C4–C7 not run** (Issues Found, 1). French: all 96 entries accepted without a change; flags flipped |
| 6 MSVC compile (D7) | ⚠️ Pending | `main` is 104 commits ahead of `origin/main`; no dispatch. User decision in this session: leave pending. The first MSVC compile of the plugin and `ambi-core` is the next validate-only dispatch or the release CI |
| 7 0.9.0 gated, ready for `/publish` | ✅ Achieved | Tables below. The rebuilt AU binary is byte-identical to the installed one; the VST3 differs by 32 bytes inside the code signature only (Issues Found, 2) |

## Requirements Verification

**Stage:** stage-4
**Requirements for this stage:** 2 total (1 must, 0 should, 1 nice), plus the QUAL-01 re-check on the final build

| Requirement | Priority | Status | Acceptance Criteria |
|-------------|----------|--------|---------------------|
| COMPAT-03: Reaper VST3 at orders 1–7; Logic AU on a Quad track | must | ✅ Complete | Reaper: ping arrival ascending at 4 / 9 / 16 / 25 / 36 / 49 / 64 channels (check 4, then A1 on the 0.9.0 processor). Logic: offered on a Quad surround strip, `ping arrival: 0 1 2 3` with `ping-4-quad.wav` (checks 2–3, then A2). User |
| FUNC-08: factory presets (none set Makeup) | nice | ✅ Complete | Nine presets; no `output_gain` or `auto_gain` key (TABLE); loads proven on the written bank (FILE a); C1–C3 and C8 by hand. Saving a user preset by hand (C4–C7) is not part of this requirement and is open |
| QUAL-01 (re-check): no artifacts; auval | must | ✅ Complete | Click and NaN rows pass, the 14 sweep rows read κ 1.00–1.11 of 2.0; auval and pluginval 10 on the installed 0.9.0; D1–D10 by ear (user) |

**Requirements Summary:**
- ✅ Complete: 2 (24 of 24 overall)
- ⚠️ Partial: 0
- ⏸️ Deferred: 0
- ❌ Failed: 0

## Automated Checks

All on the 0.9.0 sources at `8c7a4aaa`, plugin, engine and harness sources touched and recompiled.

| Check | Result | Notes |
|-------|--------|-------|
| Build VST3 + AU + harness + param dump | ✅ Pass | Exit 0 |
| Rebuilt against installed | ✅ Pass | AU binary identical (SHA-256 `7885a6f8…`). VST3: 32 bytes differ, all inside `LC_CODE_SIGNATURE` (offset 7615479 of a blob starting at 7615312); every other file of the bundle identical except `CodeResources` |
| Harness | ✅ Pass | 750 / 750 (Stage 1: 86, 2.1: 210, 2.2: 171, 2.3: 206, 3.0: 19, 4.2: 58) |
| Controls F1–F14 | ✅ Pass | 136 / 204 / 83 / 132 / 7 / 33 / 60 / 1 / 5 / 6 / 4 / 3 / 1 / 14 rows fail as required, 0 unexpected in every run; `ninja: no work to do` before each. Same counts as SUMMARY §5 |
| G-ROT | ✅ Pass | Largest 4.57e-07 (as in Stage 2); presets 2.25e-07 |
| G-RT | ✅ Pass | 0 allocations, liveness probe 1, three rows (engine, engine + limiter, processor; 64 ch) |
| G-CPU | ✅ Pass | **2.656 % of one core** (runs 2.643 / 2.705 / 2.656); limiter off 0.620 %, SC filters off 2.407 %. Screen unlocked, load ≈ 2.3. Limit 5 %. Execute read 2.872 % |
| Harness home redirect | ✅ Pass | `~/Library/O-AmbiComp/Presets` listing identical before and after the 15 harness runs |
| G-CURVE | ✅ Pass | Control (knee removed) fails on the LAW row |
| auval | ✅ Pass | `aufx OuAc OuDv` and `aufx OuAp OuDv`: AU VALIDATION SUCCEEDED, `[4, 4] [9, 9] [16, 16]` |
| pluginval 10, VST3 and AU | ✅ Pass | SUCCESS on both installed bundles, editor tests run |
| Installed versions | ✅ Pass | `CFBundleShortVersionString` 0.9.0 on all four bundles (release and ping, VST3 and AU) |
| Binding probe | ✅ Pass | 19 / 19, 163 checks |
| Preset probe | ✅ Pass | 56 checks (run again after the flag flip) |
| Tooltip clamp | ✅ Pass | 31 anchors × 3 languages, clamp engaged 9 times per language; no settings row covered |
| Pixel contrast probe | ✅ Pass | 49 checks; 21 / 21 canvas strings in EB Garamond |
| measure-ui --contrast | ✅ Pass | 0 below AA, minimum 4.81:1 |
| Meter ballistics | ✅ Pass | Control fails on the 60 / 120 comparison |
| check-i18n plugin / repo-wide | ✅ Pass | 51 plugins; **0 / 96 French entries unreviewed** after the flip (96 / 96 before) |
| fr lint / zh lint | ✅ Pass | Clean / 0 findings; 96 Chinese entries at `mt` (counted, below the ship bar) |
| check-ui-labels | ✅ Pass | default + 10 states × 3 languages, 466 PASS, 0 FAIL (before and after the flip) |
| boot-all-uis --strict-tips | ✅ Pass | clean 1 / 1 |
| check-ui-canon | Report | Direct embeds, no tracked copies |
| Windows WebView2 gate | ✅ Pass | Static, 7 / 7 |
| Windows build (T20) | ⏸️ Not run | Needs a push |

## Human Verification

User, on `O-AmbiComp-dev` 0.9.0 and `O-AmbiComp-Ping-dev` 0.9.0, reported 2026-12-11. Item texts are in `VERIFY-CHECKLIST.md`.

- [x] **A1–A4** host matrix on the ping variant (Reaper VST3 orders 1–7, Logic AU Quad, channel-count change, Reaper AU counts)
- [x] **B1–B7, B9–B12** interface (long buffers, editor open, automation and preset load, meters, dot, "In" meter, header, look, tooltips, decimal comma, Logic editor)
- [ ] **B8** languages: en / fr / zh and translated preset names pass; "a user preset's name does not change" needs a saved user preset — **open**
- [x] **C1–C3** factory list, load each, Makeup / Bypass / SC Listen held
- [ ] **C4** save "Test" in the User folder, delete it — **not run**
- [ ] **C5** save under a factory name is refused — **not run**. Decision taken regardless: the silent refusal (IN-17) ships as it is; the release notes state that the save is refused
- [ ] **C6** save "Export" to the Desktop (WR-05) — **not run**
- [ ] **C7** a "/" in a name shows as "_" — **open** (needs a saved user preset)
- [x] **C8** preset values by ear: no value changed
- [x] **D1–D10** listening on the order 1, 3, 4 recordings and the synthetic order 5–7 scenes
- [x] **E1** French sheet: 96 entries read, all accepted, no wording changed

## Issues Found

1. **The preset-save items were not run.** The first answer for the session was "all pass". The Save dialog creates `~/Library/O-AmbiComp/Presets/User` before it opens, and that folder has never existed: `Presets/` holds `Factory` only and was last modified at 18:58:54 on 2026-12-11, the validator's first load of 0.9.0. Asked, the user confirmed C4–C6 were not run. C7 and the second half of B8 need a saved user preset and are open for the same reason. What stands behind these items without the hands-on run: G-PRESET-FILE c (a user preset saved and reloaded through the processor), the preset probe's save, refusal and delete rows against the JS model, and the static WR-05 rows. What does not: the native file chooser and the editor's three-way save branch have never been exercised in a host.
2. **Installed dev VST3 bundles fail `codesign --verify --strict`** ("a sealed resource is missing or invalid": `Resources/moduleinfo.json`). The installed `moduleinfo.json` is byte-identical to the build's, but the installed seal was taken over an earlier copy of it; the bundle in `build/` verifies. The same reading comes from `O-Comp-dev`, `O-Lyrica-dev` and `O-AmbiComp-Ping-dev`, so this is a property of local dev installs across the suite, not of this plugin. Hosts load the bundle (pluginval 10 passes on it; the session ran in Reaper). Release CI signs separately. Not fixed here; reported.
3. **French flags flipped in this session** (`Source/ui/public/js/i18n.js`, 96 × `reviewed: false` → `true`, header comment updated). No string changed and the page never reads the flag, so the installed 0.9.0 behaves as HEAD does; its embedded copy of the file differs by the flags. No version change. 1.0.0 is built by CI from HEAD.
4. **`RELEASE-NOTES-1.0.0.md`:** the translation line is filled. The Windows line is still a bracket (T20). The processing-load line says "about 2.9 %"; this session read 2.656 %, execute 2.872 %.
5. Carried from SUMMARY §7, unchanged: 32 Info findings; a long user preset name grows the name box by 11 px; `make_ping.py` writes plain PCM; the check-ui-labels stub answers false for `isFactoryPreset`.
6. **Ping variant removed** after the session as the checklist directs: both `O-AmbiComp-Ping-dev` bundles, the AU cache, `build-ping/`.

## Stage Verdict

**Status:** ⚠️ PARTIAL — automated side complete on 0.9.0, 24 of 24 requirements complete; four hands-on preset-save items and the Windows build are open

**Ready for next stage:** Stage 4 is the last. `/publish O-AmbiComp --version major` is the user's call: nothing automated blocks it.

**Blockers (if any):**
- None automated.
- Open before release, by the plan: C4–C7 and the user-preset half of B8 (about two minutes in Reaper; a failure is a 0.9.1 page or editor fix), and T20 (push `main`, validate-only Windows dispatch; an MSVC failure is 0.9.1).
