# PROM-07 digest: stage 4 and as built

Plan 30-10 · every read at PIN `0c90353905f2` (`git show` / `git grep` only; no working-tree file under `plugins/`, no untracked file, no paper or memory text). Input for plan 30-11. Plugins: O-Granulator (live-input parent, digest 30-PROM07-LIVE) and O-GranulatorInstrument (sample-based instrument, digest 30-PROM07-INSTRUMENT). This digest covers what changed after the stage-2 build: the stage-4 DSP rounds, both CHANGELOGs, both `CMakeLists.txt`, and the as-built facts 30-11's As Built needs.

## Scope

The 6 manifest PROM-07 in-rows with Reader 30-10, plus the 4 non-planning in-rows. Every file read with `git show 0c90353905f2:<path>`.

| Path | Treatment |
|---|---|
| `plugins/O-Granulator/.planning/stages/4-polish/SUMMARY-4.md` | read in full |
| `plugins/O-Granulator/.planning/stages/4-polish/RESEARCH-4.md` | read by section: headings; §1 D43 (R134-R139); §6 D47 (R151-R155); Answers to the CONTEXT-4 open questions; Risks. Not read: §2-§5, §7 (presets, state, layouts, i18n, release: no DSP) |
| `plugins/O-GranulatorInstrument/.planning/stages/4-polish/SUMMARY-R1.md` | read in full |
| `plugins/O-GranulatorInstrument/.planning/stages/4-polish/SUMMARY-R2.md` | read in full |
| `plugins/O-GranulatorInstrument/.planning/stages/4-polish/RESEARCH-R1.md` | read by section (173 KB file): headings; Corrections to CONTEXT-R1; Summary (items 1-17); Cross-slice reconciliation; Sign-offs 1-12. Not read: slice A-D detail (§A Q1-Q5, §B Q4/Q6, §C Q7-Q11, §D Q9-Q10, D69 strings); each ledger row's pre-build value is in the Summary, Corrections or Sign-offs. Two lines of §C Q11 seen in a stage-3 reference grep (below) |
| `plugins/O-GranulatorInstrument/.planning/stages/4-polish/RESEARCH-R2.md` | read by section: headings; Corrections to CONTEXT-R2; Summary (1-11); Sign-offs; Q1; Q2-Q4; Results on the prototype; Q5; Q8; Q10; Files the plan will touch; Pitfalls; Not measured. Not read: Q6 and Q7 (row lists) |
| `plugins/O-Granulator/CHANGELOG.md` | read in full: `## [1.0.0]`, `## [1.1.0]`, `## [1.2.0]` (all after the stage-2 build) |
| `plugins/O-GranulatorInstrument/CHANGELOG.md` | read in full: `## [1.0.0]` through `## [1.3.2]` (all after the stage-2 build) |
| `plugins/O-Granulator/CMakeLists.txt` | read by grep: `VERSION`, module lines (`ouaricon_add_module`), the module comments |
| `plugins/O-GranulatorInstrument/CMakeLists.txt` | read by grep: `VERSION`, module lines, the module comments |

Out-rows not opened: `plugins/O-GranulatorInstrument/.planning/stages/4-polish/RESEARCH.md` and `SUMMARY.md` (manifest: no DSP change).

Stage 3 (D-32): no stage-3 file opened. A grep of the six stage-4 files for stage-3 names found three mentions, none naming an engine-to-UI contract change: RESEARCH-4 R134 "confirms the 3.3 finding" (the dead AGC, now row 4); RESEARCH-R1 §C Q11 cites `stages/3-gui/PLAN-3.3.md` for the page pair-file rule (UI only); RESEARCH-R1 §D names the untracked `stages/3-gui/gate-report.json` (Skipped, never opened). The stage-4 contract change (293 parameters, 150 destinations) is R1's own (rows 32-34).

Tags (D-34): `git tag -l 'O-Granulator*'` prints nothing, so neither plugin has a release tag: both are installed, not published (manifest Versions table: Newest tag none, Published no).

Beyond the manifest (for SUMMARY table H): shipped source at PIN under both `Source/` trees (spot checks), `plugins/O-GranulatorInstrument/Source/dsp/forked/FORK-MANIFEST.md` (fork pin, row 22), `modules/effects/reverb-unit/module.yaml` (version 1.2.0, Open items).

Shipped-code spot checks (D2: source wins), each with `git grep -F <token> 0c90353905f2 -- <path>`, 36 facts checked: every row below with a `Source/` path (rows 1, 2, 5, 6, 7, 8, 18, 22-48) and the CMake rows 16 and 21; the forked follower (row 23) matches the parent's (row 1) in the expression. Every other row's token was also found in its planning file or CHANGELOG at PIN. Also read in source: the parent chain order knob → filters → diffuser → saturator → AGC → scrub (`FeedbackChain.h` `process`), the instrument run target (`Engine.cpp` `updateHeads`), `kMkRiseDbPerS = 375.0`, `kMkLatchS = 0.05`, `kMkTauS = 1.0`, `kMkRelS = 0.05`. No disagreement between a SUMMARY and source.

## Design facts

| # | Fact (engine level, plain words) | Source path | Grep token | Kind |
|---|---|---|---|---|
| 1 | Parent stage 4 (D43): the loop AGC follows the normalised saturator output, peak = d·max(abs xl, abs xr) = abs tanh(d·x), so env ≤ 1 by construction and the 0.7 ceiling tracks the saturation knob | `plugins/O-Granulator/Source/dsp/FeedbackChain.h` | `d * std::max (std::abs (xl), std::abs (xr))` | design as built |
| 2 | The AGC ceiling and law are unchanged: g = min(1, 0.7 / env), 1 ms attack, 400 ms release | `plugins/O-Granulator/Source/dsp/EngineConstants.h` | `kAgcCeil   = 0.7f` | design as built |
| 3 | At saturation 0 (d = 1) the restaged AGC is bitwise the stage-2 one: 51 of 51 sat-0 carried rows identical | `plugins/O-Granulator/.planning/stages/4-polish/SUMMARY-4.md` | `51/51 identical` | measured as built |
| 4 | Stage-2 as built: the follower read the raw saturator output, bounded by 1/d, so the AGC could engage only below about 6 % saturation (never at the 20 % default) (superseded by row 1) | `plugins/O-Granulator/.planning/stages/4-polish/RESEARCH-4.md` | `sat < 6.12 %` | pre-build superseded |
| 5 | Parent stage 4 (D47a): the envelope follower zeroes an input sample that is non-finite or beyond +80 dBFS, so one bad host sample no longer pins the Env source | `plugins/O-Granulator/Source/dsp/ModSources.h` | `if (! (x <= kAnalysisTapMax)) x = 0.0f;` | design as built |
| 6 | Parent stage 4 (D47e): prepare publishes a cleared UI snapshot through the normal acquire path (audio-neutral; the DSP never reads it) | `plugins/O-Granulator/Source/dsp/Engine.cpp` | `uiSnap.writeBuffer() = UiSnapshot {};` | design as built |
| 7 | The loop-gain telemetry formula is unchanged by D43, because env was already on the normalised scale | `plugins/O-Granulator/Source/dsp/Engine.cpp` | `loopAgcTel.store` | design as built |
| 8 | The legacy staging survives only as a test hook (negative control AG1n); shipping builds compile the normalised path alone | `plugins/O-Granulator/Source/dsp/Engine.h` | `the pre-D43 AGC follower (un-normalised peak)` | design as built |
| 9 | The loop's structural bound tightened from env ≤ 0.7 + 1/d to env ≤ 1 + 1e-6 | `plugins/O-Granulator/.planning/stages/4-polish/SUMMARY-4.md` | `FB4's clause tightened from` | measured as built |
| 10 | AG1 shows the AGC on the runaway LP-resonance corner; the drive-100 corner never runs away (the grain drive's own tanh keeps it under unity) | `plugins/O-Granulator/.planning/stages/4-polish/SUMMARY-4.md` | `LP-res-100` | measured as built |
| 11 | Pre-build: AG1 was to run on the FB4 drive-100 corner (superseded by row 10) | `plugins/O-Granulator/.planning/stages/4-polish/RESEARCH-4.md` | `FB4 drive-100 corner` | pre-build superseded |
| 12 | Pre-build fallback against pumping: raise the ceiling toward 0.8; not needed, the ceiling ships at 0.7 (superseded by row 2) | `plugins/O-Granulator/.planning/stages/4-polish/RESEARCH-4.md` | `toward 0.8 (the threshold rises` | pre-build superseded |
| 13 | Harness only (D47b-d): jobs with events go to an event-aware loop; the C7 CPU witness times a dependent FMA chain before and after each run to flag a slowed core | `plugins/O-Granulator/.planning/stages/4-polish/SUMMARY-4.md` | `A 40 M-step dependent FMA chain` | design as built |
| 14 | Factory presets are spec tables in engineering units converted once through each parameter's own normalisation; no preset sets output gain | `plugins/O-Granulator/.planning/stages/4-polish/SUMMARY-4.md` | `convertTo0to1` | design as built |
| 15 | The harness re-execs under a per-run temp home because the factory bank is written by the constructor | `plugins/O-Granulator/.planning/stages/4-polish/SUMMARY-4.md` | `CFFIXED_USER_HOME` | design as built |
| 16 | Parent version at PIN: 1.2.0 | `plugins/O-Granulator/CMakeLists.txt` | `VERSION 1.2.0` | design as built |
| 17 | Parent stage 4 closed with no tag (installed, not published; still none at PIN) | `plugins/O-Granulator/.planning/stages/4-polish/SUMMARY-4.md` | `No tag.` | design as built |
| 18 | The parent's output reverb is reverb-unit 1.2.0 (atomic bind) | `plugins/O-Granulator/Source/dsp/Engine.h` | `reverb-unit 1.2.0 (atomic bind, D11)` | design as built |
| 19 | CHANGELOG 1.0.0 records D43 for users: the AGC engages at the same loop excess at every saturation; 0 % unchanged bit for bit | `plugins/O-Granulator/CHANGELOG.md` | `Feedback AGC now tracks the saturation setting` | design as built |
| 20 | CHANGELOG 1.1.0: 64 factory presets, all at Mix 100 % (no engine change) | `plugins/O-Granulator/CHANGELOG.md` | `Every factory preset is at Mix 100 %` | design as built |
| 21 | Instrument version at PIN: 1.3.2 | `plugins/O-GranulatorInstrument/CMakeLists.txt` | `VERSION 1.3.2` | design as built |
| 22 | The instrument's 13 forked leaves are pinned to the parent at 1.1.0 and already carry D43 and D47a | `plugins/O-GranulatorInstrument/Source/dsp/forked/FORK-MANIFEST.md` | `D43 in` | design as built |
| 23 | So the instrument's four feedback chains use the same normalised AGC follower as the parent | `plugins/O-GranulatorInstrument/Source/dsp/forked/FeedbackChain.h` | `d * std::max (std::abs (xl), std::abs (xr))` | design as built |
| 24 | Instrument R1: each stream has its own feedback controls (Amount, Low Cut, High Cut, Saturate, Diffuse) and an on / off switch; the 5 global feedback parameters are gone | `plugins/O-GranulatorInstrument/Source/dsp/forked/ControlGrid.h` | `GiParamIds::stream (n, "fb_enable")` | design as built |
| 25 | The feedback switch is a term of the head's run target: Off is a per-stream freeze (20 ms run ramp, park, no writes) that a routed Amount cannot lift | `plugins/O-GranulatorInstrument/Source/dsp/Engine.cpp` | `the feedback toggle is a term of the run target` | design as built |
| 26 | Reverb Post: one tank per stream on that stream's audible term, before the stream sum (tank A); the wet knee stays once, after the sum | `plugins/O-GranulatorInstrument/Source/dsp/Engine.h` | `ReverbUnit reverbA[kGiStreams];` | design as built |
| 27 | Reverb Pre: a second tank per stream on the tap, before the chain (tank B), so the tail is written back; switching Pre and Post is tank B's gate, and the module's 50 ms ramp is the crossfade | `plugins/O-GranulatorInstrument/Source/dsp/Engine.h` | `Pre ↔ Post IS gate B` | design as built |
| 28 | Tank B runs only while Pre, the switch is on, the stream is audible, Amount is not settled at 0 and no Reset hold is active, so a muted stream's loop tank stops writing; tank A rings out | `plugins/O-GranulatorInstrument/Source/dsp/Engine.h` | `gateB_s = reverbPre_s && fbOn_s && audibleTarget_s` | design as built |
| 29 | A finite guard zeroes non-finite tap samples before a live tank B (a NaN in a tank is permanent) | `plugins/O-GranulatorInstrument/Source/dsp/Engine.h` | `no finite guard on the tap before tank B` | design as built |
| 30 | A Reset take of a Pre stream holds gate B off for 60 ms, so the loop tank fades and restarts cold | `plugins/O-GranulatorInstrument/Source/dsp/Engine.h` | `forces gate B off for preHoldCells` | design as built |
| 31 | After that Reset the head's tail term is dropped until a voice drives the stream again (found by gate RS2p, not in research) | `plugins/O-GranulatorInstrument/Source/dsp/Engine.cpp` | `after a Reset take of a Pre stream the tail term is` | design as built |
| 32 | When a stream's tank-A gate drops, its term stays in the sum for 60 ms so the tail fades instead of stepping out | `plugins/O-GranulatorInstrument/Source/dsp/Engine.h` | `the stream's term stays in the sum (and guarded) for 60 ms` | design as built |
| 33 | The destination table is re-laid once: stream stride 28 → 36, 150 entries, table version 2, no remap of old sessions | `plugins/O-GranulatorInstrument/Source/GiParamIds.h` | `kModDestTableVersion = 2;` | design as built |
| 34 | The 8 new feedback and reverb fields are stream-class (one value per stream; a per-voice source follows the newest voice); only the first 28 fields are voice-class | `plugins/O-GranulatorInstrument/Source/dsp/GiModMatrix.h` | `return isStream (d) && fieldOf (d) < NumFields;` | design as built |
| 35 | Record-in Arm returns to Off when a take ends or cannot start, written from a message-thread timer; generation counters keep a new arm from being cancelled by the previous take | `plugins/O-GranulatorInstrument/Source/PluginProcessor.cpp` | `bool clear = moved && endGen == armGen;` | design as built |
| 36 | Instrument R2: the record head adds a feed-forward level-hold makeup to the return, once per 32-sample cell, before the 0.7 writer clamp | `plugins/O-GranulatorInstrument/Source/dsp/GiRecordHead.h` | `Level-hold makeup (PLAN-R2 PD6` | design as built |
| 37 | The target is absolute: the pristine tape's mean square over the latched loop, from a cumulative energy table per 256 frames built with the tape on the worker thread, read in O(1) | `plugins/O-GranulatorInstrument/Source/dsp/SlotTape.h` | `static constexpr int kRefBin = 256;` | design as built |
| 38 | The gain solves a quadratic so that the written power of the convex blend (old content, return, and their correlation, from 1 s running means) equals the pristine power | `plugins/O-GranulatorInstrument/Source/dsp/GiRecordHead.h` | `the written power of the` | design as built |
| 39 | Limits in order: cap at +40 dB times κ(λ) = √((2−λ)/λ), the loss of a convex blend of two uncorrelated equal-level signals | `plugins/O-GranulatorInstrument/Source/dsp/GiRecordHead.h` | `cap on g / κ: +40 dB` | design as built |
| 40 | then a peak limit at 0.7 over the held return peak (50 ms release): peaks are not clipped, the hold gives way | `plugins/O-GranulatorInstrument/Source/dsp/GiRecordHead.h` | `peak g ≤ kAgcCeil / pk` | design as built |
| 41 | then a short-term ceiling of +9 dB over the return's held cell mean square; then a floor of 1 (never attenuates); a non-finite gain becomes 1 | `plugins/O-GranulatorInstrument/Source/dsp/GiRecordHead.h` | `short-term ceiling, energy ratio: +9 dB` | design as built |
| 42 | The gain falls within one cell and rises at most 375 dB/s; it is applied as a linear ramp across the cell | `plugins/O-GranulatorInstrument/Source/dsp/GiRecordHead.h` | `0.25 dB per cell at 48 kHz` | design as built |
| 43 | A cell with a non-finite return updates none of the running means and writes with the previous gain | `plugins/O-GranulatorInstrument/Source/dsp/GiRecordHead.h` | `updates none of the running` | design as built |
| 44 | Silence is never lifted: no target below −120 dBFS, so an all-zero tape stays zero and a quiet tape stays at its own level | `plugins/O-GranulatorInstrument/Source/dsp/GiRecordHead.h` | `no target below it (silence is never lifted)` | design as built |
| 45 | Stop-writing latch: with no gated voice on the stream and the levelled return more than 6 dB short for 50 ms, the head parks until a gated voice returns; a releasing voice does not clear it, a pedal-held one does | `plugins/O-GranulatorInstrument/Source/dsp/Engine.cpp` | `mkLatch: set when no GATED voice drives the stream` | design as built |
| 46 | Every exp / pow runs once in prepare; the tick uses arithmetic and sqrt only | `plugins/O-GranulatorInstrument/Source/dsp/GiRecordHead.h` | `every exp / pow is in` | design as built |
| 47 | The tape bound is untouched: the gain acts before the writer clamp, so abs(w) ≤ max(abs(wc), 0.7) for any finite gain | `plugins/O-GranulatorInstrument/Source/dsp/GiRecordHead.h` | `for any finite g` | design as built |
| 48 | A makeup-off switch (test builds) restores the R1 engine and is implied by the parent-parity mode | `plugins/O-GranulatorInstrument/Source/dsp/Engine.h` | `Implied by chainKnobParity.` | design as built |
| 49 | The bank was re-voiced by stream level trims on ten presets only, because a held lane plays louder | `plugins/O-GranulatorInstrument/.planning/stages/4-polish/SUMMARY-R2.md` | `trims on ten presets` | measured as built |
| 50 | Pre-build: the context set the makeup cap at about +12 dB; measurement showed the per-lap loss is 9-30 dB (superseded by row 39) | `plugins/O-GranulatorInstrument/.planning/stages/4-polish/RESEARCH-R2.md` | `makeup cap "about +12 dB"` | pre-build superseded |
| 51 | Pre-build: the prototype's built-in short-term ceiling was +6 dB (superseded by row 41) | `plugins/O-GranulatorInstrument/.planning/stages/4-polish/RESEARCH-R2.md` | `a +6 dB short-term ceiling` | pre-build superseded |
| 52 | Pre-build: the prototype computed exp / pow every cell (superseded by row 46) | `plugins/O-GranulatorInstrument/.planning/stages/4-polish/RESEARCH-R2.md` | `The prototype computes` | pre-build superseded |
| 53 | Pre-build fallback for Pre writes after note-off: a −60 dBFS run threshold for Pre streams; replaced by the R2 latch (superseded by row 45) | `plugins/O-GranulatorInstrument/.planning/stages/4-polish/RESEARCH-R1.md` | `fallback is a −60 dBFS run threshold for Pre streams` | pre-build superseded |
| 54 | The stage-2 engine already ran 4 chains, 4 taps, 4 returns and 4 heads; only control ramps and the cutoff cache were shared, so per-stream feedback cost no CPU | `plugins/O-GranulatorInstrument/.planning/stages/4-polish/RESEARCH-R1.md` | `Only the control ramps and the cutoff cache are shared.` | derived |
| 55 | CHANGELOG 1.0.0 (users): per-stream feedback and reverb, Pre or Post; a lane keeps its level under feedback; 150 destinations | `plugins/O-GranulatorInstrument/CHANGELOG.md` | `A lane keeps its level while its stream's feedback rewrites it` | design as built |
| 56 | CHANGELOG 1.0.0: the Arm auto-clear | `plugins/O-GranulatorInstrument/CHANGELOG.md` | `Arm switches off when a take ends` | design as built |
| 57 | CHANGELOG 1.1.0 and 1.2.0: built-in sources picked from an empty lane, 41 sources; picking sets the lane's root note and fine tune (loader and data, no engine change) | `plugins/O-GranulatorInstrument/CHANGELOG.md` | `33 more built-in sources, 41 in all` | design as built |
| 58 | CHANGELOG 1.3.0-1.3.2: preset values only (160 presets, Drones key-tracked, less reverb); no parameter, range or engine change | `plugins/O-GranulatorInstrument/CHANGELOG.md` | `Less reverb across the factory bank` | design as built |
| 59 | Instrument R2 and R1 closed with no tag, no push (installed, not published; still none at PIN) | `plugins/O-GranulatorInstrument/.planning/stages/4-polish/SUMMARY-R2.md` | `no tag, no push` | design as built |

## Key numbers

| Quantity | Value | Conditions | Source | Kind |
|---|---|---|---|---|
| AGC engagement threshold, normalised follower | +1.86 dB loop excess at every saturation | static peak model of a self-sustaining loop | RESEARCH-4 R135 | derived |
| AGC on the runaway corner | min gain 0.745; return 1.1986 × (0.7/d) | LP-res-100 corner, sat 20 %, fb 100 %, 20 s (legacy: gain ≡ 1, 1.4095) | SUMMARY-4 AG1 / AG1n | measured as built |
| AGC pumping on program material | min gain 1.0000, depth 0.000 dB p-p | 0 dBFS-peak kick/snare loop, defaults, fb 50 % | SUMMARY-4 AG4 | measured as built |
| Tail to exact silence after D43 | 295.77 s (equal to legacy) | Z7d config at sat 20 %, 340 s, shared seed | SUMMARY-4 AG5a | measured as built |
| Parent harness, end of stage 4 | 547 PASS, 0 FAIL | final tree; C7 CPU median 17.03 % | SUMMARY-4 | measured as built |
| Per-lap loss of the instrument loop before R2 | 9 to 30 dB (median 21) | 13 presets, held chord, 5-10 s | RESEARCH-R2 Q1 | prototype |
| κ(λ) | +0.4 / +5.1 / +8.7 / +13.0 dB | Amount 100 / 50 / 25 / 10 % | RESEARCH-R2 Corrections | derived |
| Lane level, held chord 60 s, default patch | min −2.9, max +1.5 dB (R1: −275 dB) | Amount 100 %, Saturate 0 / 20 / 100, Post | SUMMARY-R2 LH1 | measured as built |
| Lane level at 60 s, feedback presets | −0.4 to 0.0 dB; lowest mark −2.8 (R1: −11.8 to −88.3) | 13 presets, 15 streams | SUMMARY-R2 LHB | measured as built |
| Long-run drift | −0.8 to +0.4 dB | 600 s, four presets | SUMMARY-R2 LH11 (INFO) | measured as built |
| Lane loss 20 s after note-off | −0.3 / −0.6 dB (latch off −3.3 / −11.4) | default patch / Tape Halo | SUMMARY-R2 LH8 | measured as built |
| Pre note-off dip, worst case | −4.9 dB at the 6 dB latch; −1.4 dB at 3 dB | Mix 100, Size 100 | SUMMARY-R2 residual limits | measured as built |
| Head writing after note-off in Pre | 9.7 s (R1) → 1.8 s (R2) | Size 100, Mix 60, feedback 100 % | SUMMARY-R1 PreTail; SUMMARY-R2 | measured as built |
| One reverb tank | 0.33 % of a core (idle 0.018 %) | scratch benchmark, same unit as the CPU rows | RESEARCH-R1 Summary 6 | prototype |
| Worst-case CPU after R2 | C25m 29.23 %, C25mPre 30.74 % (budget 40 %) | 16 voices × 4 streams; Pre = 8 tanks | SUMMARY-R2 gate table | measured as built |
| Four Post tanks vs one tank on the sum | worst null −132.57 dB; 1 stream bitwise | 16 multi-stream presets | SUMMARY-R1 PT2 | measured as built |
| Instrument harness | 512 (R1) → 543 (R2) → 564 PASS (1.3.2), 0 FAIL | final trees | SUMMARY-R1; SUMMARY-R2; CHANGELOG 1.3.2 | measured as built |
| Bank loudness spread | 12.74 → 7.00 dB (R2 trims); 6.0 (1.3.0); 7.22 (1.3.2); limit 9 | 10 s audition render | SUMMARY-R2 Bank; CHANGELOG | measured as built |

## Deviation ledger

| Item | RESEARCH (pre-build) | As built | Source |
|---|---|---|---|
| Parent AGC staging | three options; (3) recommended: follower on d·abs(y) | (3) shipped; sat 0 bitwise | RESEARCH-4 R135; `FeedbackChain.h` |
| Stage-2 AGC reach | dead above about 6 % saturation (stage-2 as built) | engages at every saturation | RESEARCH-4 R134; CHANGELOG 1.0.0 |
| AG1 stimulus | FB4 drive-100 corner | LP-res-100 corner (drive corner cannot run away) | SUMMARY-4 deviation 2 |
| AG4 pumping threshold | proposed ≤ 1 dB p-p, signed at plan | 0.000 dB p-p; AGC never engages at fb 50 % | RESEARCH-4 R137; SUMMARY-4 AG4 |
| AGC fallback | raise ceiling toward 0.8 if it pumps | not used; 0.7 | RESEARCH-4 Risks; `EngineConstants.h` |
| FB4 bound | env ≤ 0.7 + 1/d | env ≤ 1 + 1e-6 (tightened) | RESEARCH-4 R138; SUMMARY-4 AG6 |
| Env pin neutrality | every carried row bitwise | M7c counter 2 → 1 on a non-finite host sample (outside the +80 dBFS claim) | RESEARCH-4 R151; SUMMARY-4 deviation 6 |
| C7 calibration | about 50 ms FMA chain; < 5 valid runs → no verdict | 40 M-step chain; the existing stricter < 7 of 7 path kept | RESEARCH-4 R153; SUMMARY-4 deviation 7 |
| Instrument feedback per stream | context: one global network to split | already 4 chains; control plumbing only | RESEARCH-R1 Corrections |
| Destination block | context: 26 → 34 per stream | 28 → 36; 150 total; version 2 | RESEARCH-R1 Corrections; `GiParamIds.h` |
| Pre reverb | single tank cannot serve both signals; second tank per stream | tank B on the tap, gate = Pre ↔ Post | RESEARCH-R1 Summary 3; `Engine.h` |
| Muted stream's tail | fade (slice A) or ring out (slice B) | hybrid: tank A rings out, tank B follows the audible target | RESEARCH-R1 reconciliation; `Engine.h` |
| Reset on a Pre stream | 60 ms flush of the loop tank | plus a tail-term hold on the head (RS2p) | SUMMARY-R1 deviation 2 |
| Tank A gate drop | not planned | 60 ms fade hold (found by FP6) | SUMMARY-R1 deviation 3 |
| Pre CPU | ≈ 31.2 % projected (8 tanks) | 30.93 % (R1), 30.74 % (R2) | RESEARCH-R1 Summary 6; SUMMARY-R1/R2 |
| Pre writes after note-off | ship with INFO row; fallback −60 dBFS run threshold | R2 stop-writing latch (9.7 → 1.8 s) | RESEARCH-R1 sign-off 5; SUMMARY-R2 |
| Makeup cap | context: about +12 dB | +40 dB × κ | RESEARCH-R2 Corrections; `GiRecordHead.h` |
| Short-term ceiling | prototype default +6 dB | +9 dB | RESEARCH-R2 Evidence; `GiRecordHead.h` |
| Coefficients | prototype: exp / pow every cell | formed once in prepare | RESEARCH-R2 Pitfall 1; `GiRecordHead.h` |
| Latch threshold | 6 dB; 3 dB not run | 6 dB ships; 3 dB measured better on the Pre case (sign-off open) | RESEARCH-R2; SUMMARY-R2 OS2 |
| Default-patch hold | within −2.1 dB at Saturate 0 / 20 (noise 0.25) | min −2.9, max +1.5 dB (noise 0.1 stimulus) | RESEARCH-R2 Results; SUMMARY-R2 LH1 |
| Preset loudness table | at X = +6 dB | +9 dB makes presets 0.1-1.4 dB louder | SUMMARY-R2 deviation 6 |
| Click-row repair | a lower sine | stream level −30 dB on the 440 Hz sine | SUMMARY-R2 deviation 5 |
| Bank re-voice | about 10 level trims, spread 12.3 dB before | 10 trims, spread 7.00 dB | RESEARCH-R2 Corrections; SUMMARY-R2 Bank |

## grain-engine use

- No change in module use after stage 2. Both plugins link grain-engine 1.1.0 at PIN (`plugins/O-Granulator/CMakeLists.txt` · `ouaricon_add_module(OuariconGranulator grain-engine)`; `plugins/O-GranulatorInstrument/CMakeLists.txt` · `ouaricon_add_module(OuariconGranulatorInstrument grain-engine)`); the include sets match the manifest adoption table.
- No stage-4 round edited a module: R1 "No module edit" (`plugins/O-GranulatorInstrument/.planning/stages/4-polish/SUMMARY-R1.md` · `No module edit`); R2 changed no module or forked leaf (`plugins/O-GranulatorInstrument/.planning/stages/4-polish/SUMMARY-R2.md` · `No parameter, destination, page, string, module or forked leaf changed`). Parent stage 4 touched `FeedbackChain`, `ModSources` and `Engine` only (plugin-local).
- Both stage-4 DSP changes live outside the module: the AGC in the plugin's own feedback chain (forked into the instrument), the level-hold makeup in the instrument's own record head and tape. Neither is a grain-engine class.
- reverb-unit 1.2.0 is used unmodified: one tank in the parent, eight in the instrument (`plugins/O-GranulatorInstrument/Source/dsp/Engine.h` · `ReverbUnit reverbB[kGiStreams];`).
- The instrument's forked leaves stay on the parent 1.1.0 pin with 0 / 13 drift after R1 and R2; only `ControlGrid.h` was adapted (R1, per-stream feedback fields).

## Pitfalls

| Rule | Source path · grep token | Memory slug |
|---|---|---|
| A convex tape write erases the lane lap by lap; hold it with a feed-forward makeup on an absolute (pristine) reference, a κ(λ) term, and a stop-writing latch on a dying return | `plugins/O-GranulatorInstrument/Source/dsp/GiRecordHead.h` · `Level-hold makeup (PLAN-R2 PD6` | (memory: `pattern_level_hold_makeup_in_a_tape_feedback_loop`) |
| Never slew the makeup gain downward: a 0.25 dB-per-cell fall overshot by +26 dB | `plugins/O-GranulatorInstrument/.planning/stages/4-polish/RESEARCH-R2.md` · `Do not slew the gain downward` | (memory: `pattern_level_hold_makeup_in_a_tape_feedback_loop`) |
| Clear the latch on a gated voice, not a counted one (a releasing voice is still counted) | `plugins/O-GranulatorInstrument/.planning/stages/4-polish/RESEARCH-R2.md` · `The latch must clear on a gated voice` | (memory: `pattern_level_hold_makeup_in_a_tape_feedback_loop`) |
| The writer clamp masks an overdriving makeup; gate the clamp count, not only the bound | `plugins/O-GranulatorInstrument/.planning/stages/4-polish/RESEARCH-R2.md` · `The writer clamp masks an overdriving makeup` | `pattern_downstream_guard_masks_defect_gate_the_clamp_target` |
| A fading lane made FL1s vacuous (clamp never reached); a drive corner that never runs away cannot show an AGC | `plugins/O-Granulator/.planning/stages/4-polish/SUMMARY-4.md` · `so it cannot show the AGC` | `pattern_gate_stimulus_below_threshold_is_vacuous` |
| An AGC ceiling above the saturator's output bound is unreachable; follow the normalised output | `plugins/O-Granulator/.planning/stages/4-polish/RESEARCH-4.md` · `why the AGC is dead today` | - |
| Call every tank's process on every piece and gate through its enabled flag; skipping the call freezes the module fade | `plugins/O-GranulatorInstrument/.planning/stages/4-polish/RESEARCH-R1.md` · `Skipping the call freezes the module's fade` | `pattern_run_flag_past_dirty_check_latches` |
| Guard the tap before a loop reverb: a NaN in a tank is permanent | `plugins/O-GranulatorInstrument/.planning/stages/4-polish/RESEARCH-R1.md` · `a NaN in a tank is permanent` | - |
| Pin non-finite or absurd input before an envelope follower | `plugins/O-Granulator/Source/dsp/ModSources.h` · `Exactly a no-op for` | `pattern_envelope_follower_state_sticky_nan` |
| A seeded row that moves gets a wider seed set, never a wider threshold | `plugins/O-Granulator/.planning/stages/4-polish/SUMMARY-4.md` · `never a wider threshold` | - |
| Click gates on the loop use local 5 ms-frame κ; holding the level broke three click controls (fixed by a loss beyond the cap) | `plugins/O-GranulatorInstrument/.planning/stages/4-polish/SUMMARY-R2.md` · `Click-row repair (PD10)` | `pattern_click_kappa_masked_by_level_change` |
| A harness that builds a processor writes the factory bank: re-exec under a temp home | `plugins/O-Granulator/.planning/stages/4-polish/SUMMARY-4.md` · `NSHomeDirectory()` | `pattern_juce_mac_home_ignores_HOME_use_cffixed_user_home` |
| Factory presets convert through each parameter's own normalisation and never set output gain | `plugins/O-Granulator/.planning/stages/4-polish/SUMMARY-4.md` · `is never present` | `pattern_factory_preset_normalized_ignores_skew`, `feedback_presets_never_set_output_gain` |
| Presets voiced against a fading lane must be re-trimmed on the build that holds it | `plugins/O-GranulatorInstrument/.planning/stages/4-polish/RESEARCH-R2.md` · `Presets were levelled against a fading lane` | - |

## Open items

- Memory vs source (level hold): the stage-4 record agrees with (memory: `pattern_level_hold_makeup_in_a_tape_feedback_loop`) on loss size, the κ term, the absolute reference, the no-downward-slew rule, the gated-voice latch at 6 dB / 50 ms and the gate traps. Two points for Phase 33: the memory's status line predates the build (at PIN the makeup has shipped, rows 36-47); its claim that the rule also applies to the parent is not shown by the parent's source (the parent's loop writes a live ring, not a convex lane rewrite against a pristine, and decays to silence by design, Key numbers row 4).
- Parent `CMakeLists.txt` comment says reverb-unit 1.1.0; the parent's `Engine.h` and `modules/effects/reverb-unit/module.yaml` say 1.2.0 (one in-tree copy, so 1.2.0 is linked). Stale comment; for /improve, not fixed here.
- Instrument latch threshold: 6 dB ships, 3 dB measured better on the Pre case (−4.9 → −1.4 dB); sign-off OS2 left to the hands-on row R2-3 (`plugins/O-GranulatorInstrument/.planning/stages/4-polish/SUMMARY-R2.md` · `Decide at R2-3`).
- Instrument residual limits by design: lap-to-lap level moves about ±2 dB (single laps to −3.6 dB on short loops); hot lanes above about −16 dBFS RMS plateau lower; peaks above 0.7 cannot be held; a filter cannot empty a lane; a sparse lane becomes a steady cloud; brightness walks on presets whose low cut acts every lap (`plugins/O-GranulatorInstrument/.planning/stages/4-polish/SUMMARY-R2.md` · `Residual limits`).
- Instrument R1 residuals: Reset in Pre with notes held can write about 30 ms of fading tail (ungated); the loop-tank tail survives a new file or recording into a Pre stream; pre-R1 sessions and presets re-map routes silently (table version 2) (`plugins/O-GranulatorInstrument/.planning/stages/4-polish/SUMMARY-R1.md` · `Residual risks`).
- 30-08 open items closed by parent stage 4 (D47): the 1e30 Env pin (row 5), the C7 slowed-core witness (row 13), the render pool dropping Z6a's freeze events (row 13; Z6a now requires 3 freeze engages). Not addressed in stage 4: onsets on a sustained crest-rich pad, Tempo burst level, crush above 93 %, the thin level-control margin.
- 30-09 open items: the stage-2 hands-on rows were folded into the stage-4 sheet (R1: 243 run rows; R2: 255, 45 to run) and are not self-certified; the instrument CHANGELOG 1.0.0 still lists MPE and Dorico note expression as proven in automated tests only (`plugins/O-GranulatorInstrument/CHANGELOG.md` · `proven in automated tests only`).
- Stage-2 VERIFICATION files were not read (outside the manifest rule and this plan's rows); whether verify closed each stage-2 deviation is answered here only where a stage-4 SUMMARY or CHANGELOG names it (the items above).
- Windows: the parent's COMPAT-03 and the instrument's D54 CI arm are pending a release (`plugins/O-Granulator/.planning/stages/4-polish/SUMMARY-4.md` · `complete-pending-CI`).
