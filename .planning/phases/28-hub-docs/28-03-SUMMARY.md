---
phase: 28-hub-docs
plan: 03
subsystem: research-corpus
status: complete
tags: [research, hub, host-quirks, logic, dorico, vst3, audio-unit, sidechain, note-expression]
requires: []
provides:
  - "research/host-format-quirks.md: HUB-03 host hub, 11 host- anchors (8 reserved + 3 appended per D-32), where-observed summary table, related-traps list"
affects: [28-04, 29, 30, 31, 32, 33]
tech-stack:
  added: []
  patterns:
    - "Host entry shape (D-35): Host and format, Symptom, Cause, What to do, How to detect, Applies to, Source as line-start bold labels"
    - "Where-observed table (D-36): cells observed / not tested / n/a only; auval counts as an AU host"
key-files:
  created:
    - research/host-format-quirks.md
  modified:
    - .planning/phases/28-hub-docs/deferred-items.md
key-decisions:
  - "host-au-variant-shadowing written from source: release branding is OuAu (root CMakeLists.txt), so only an unsuffixed pre-suffix local build and a -dev build (both OuDv) share a triple; CLAUDE.md's same-triple note reported, not edited"
  - "Keyswitch entry records O-MicrotonalSampler's opt-in ks_enabled default (1.23.3) as superseding the older default-on Layer-2 advice"
  - "O-Texture marked open in host-bypass-sidechain-leak: instrument whose only input bus is the sidechain, no processBlockBypassed override, no bypass parameter"
  - "Bypass row reads not tested in every host: the entry comes from the JUCE wrapper source and a render-harness gate, not a host session"
  - "Line-form Applies to (no matrix) for host-logic-au-io-config-cache, host-au-cache, host-au-variant-shadowing, host-dorico-keyswitch-routing, host-dorico-playback-template: their workaround is a release step, script or shipped resource, not plugin C++"
requirements-completed: []
duration: 11 min
completed: 2026-11-18
estimate:
  tokens: 95000
  tasks: 3
actuals:
  tokens: 9700
  tasks: 3
  commits: 3
plan_head_before: 1bf1f3da73e996f99af48ea8ad834250b08bb654
plan_head_after: 0f6927fa
coverage:
  - id: D1
    description: "Host hub with 11 anchored entries, D-35 labels in order, sources on every entry, 10-bullet preamble linking all 11 anchors, untruncated inject extract"
    requirement: HUB-03
    verification:
      - kind: other
        ref: "Task 3 verify: anchors 11 bad []; sections 11 bad []; bullets 10 other 0 unlinked []; inject-context extract 2614 chars, no ## fall-through"
        status: pass
    human_judgment: false
  - id: D2
    description: "Where-observed summary table (11 rows), related-traps closing section with the four D-34 slugs, D-33 cross-links, D-37 NE section"
    requirement: HUB-03
    verification:
      - kind: other
        ref: "Task 3 verify: rows 11 bad_cells []; D-34 slugs 1 each, h2_in_tail=1; NE section [UNVERIFIED]/questions.md/slug/override all present; au-cache<->logic links 1/1"
        status: pass
    human_judgment: false
  - id: D3
    description: "Validator, lint and corpus check clean; stamped by verify-freshness.py"
    requirement: HUB-03
    verification:
      - kind: other
        ref: "research-lint.py hub: Findings 0 (error 0, warn 0, info 0), suppression-unused 0; validator rc 0; check-research-corpus.sh rc 0; last_verified 2026-11-18, juce_version 8.0.15"
        status: pass
    human_judgment: false
  - id: D4
    description: "Host claims backed only by memory or shipped code; no copied memory text; table cells honest"
    requirement: HUB-03
    verification: []
    human_judgment: true
    rationale: "Prohibitions are verification: judgment; a reviewer should read the table cells and each entry's claims against the cited slugs"
---

# Phase 28 Plan 03: Host and format quirks hub Summary

**`research/host-format-quirks.md`: 11 cited host entries (VST3 nested parameter write, Logic surround and 7.1 order, AU sidechain silence, base-bypass leak, Logic per-version I/O cache, macOS AU cache, dev-variant shadowing, Dorico keyswitches, Note Expression and Playback Templates), a where-observed table and a memory-only related-traps list, lint-clean and stamped.**

## Performance

- **Duration:** about 11 min
- **Started:** 2026-11-18T19:14:07Z
- **Completed:** 2026-11-18T19:25Z
- **Tasks:** 3
- **Files modified:** 1 hub (plus deferred-items.md)
- **Hub length:** 329 lines (target 250-450, ceiling 600)

## Accomplishments

- Eleven anchored entries: the 8 reserved `host-` ids plus `host-logic-au-io-config-cache`, `host-au-variant-shadowing` and `host-dorico-playback-template`, spelled exactly as D-32 fixes them, each anchor directly above its `###` heading.
- Summary table as the first `##`: one row per entry, cells only `observed` / `not tested` / `n/a`.
- Six Applies-to matrices re-derived by `git grep` at `1bf1f3da`, each with its As-of line and the lint-does-not-check line; five line-form Applies-to where the workaround is not plugin C++.
- D-12 override citations on the VST3 nested-write, bypass and Note Expression entries; D-33 cross-links between host-au-cache and host-logic-au-io-config-cache; D-37 open Dorico-as-AU question tagged `[UNVERIFIED]`.
- Related traps (memory only): 13 slugs, the four D-34 slugs plus nine more.

## Task Commits

1. **Task 1 (tracer): host-vst3-nested-param-write, summary table** - `4e46b7ab` (docs)
2. **Task 2: Logic surround, sidechain, bypass leak, Logic I/O cache** - `6336ac88` (docs)
3. **Task 3: Dorico, AU cache and variant shadowing, related traps; stamped** - `0f6927fa` (docs)

Each commit's stat lists only `research/host-format-quirks.md`.

## Files Created/Modified

- `research/host-format-quirks.md` - HUB-03 host and format quirks hub.
- `.planning/phases/28-hub-docs/deferred-items.md` - items 5-9 appended.

## Memory vs source disagreements (D-18)

1. **Variant shadowing triple.** Memory `critical_dev_release_variant_shadowing` and the CLAUDE.md note say dev and release bundles share one AU triple. Root `CMakeLists.txt` at `1bf1f3da` gives release branding `OuAu` and dev branding `OuDv`, so a CI release bundle and a dev bundle differ. The collision is an unsuffixed pre-suffix local build and a `-dev` build, both `OuDv`. The hub follows source.
2. **Keyswitch Layer 2 default.** Memory `critical_dorico_keyswitch_routing` says to default trigger gates on. At HEAD O-MicrotonalSampler defaults `ks_enabled` false (`kDefaultKsEnabled`, since 1.23.3, matching memory `project_o_microtonalsampler_keyswitch_optin_default`). The hub records the opt-in default as current.
3. **Deferral examples.** Memory `critical_vst3_nested_param_write_in_listener_never_reaches_host` names O-Bowed and O-Contrabass as plugins that defer through `triggerAsyncUpdate`. They do defer, but their async callbacks write no parameter, so neither is an instance of the nested-write trap. Neither appears in that matrix.
4. **Install sequence.** `CLAUDE.md` clears both `AudioUnitCache` and `com.apple.audiounits.cache`; `scripts/build-and-install.sh` Phase 6 clears only the first. The hub states both facts.
5. **O-Comp Logic I/O cache fix version.** Memory gives the 1.9.0 and 1.10.0 plist versions but does not say which bump cleared the cache. The hub says only that the cache was recorded when the sidechain was added at 1.10.0.

Memory facts that matched source: the JUCE base bypass clearing range (`AudioProcessor::processBypassed`), both wrappers calling `processBlockBypassed` only with no bypass parameter, `create7point1` channel order, Emagic_Default_7_1 membership matching `create7point1SDDS`, the VST3 wrapper's `inParameterChangedCallback` scope, and the note-expression module's pitch-keyed table and note-on latch.

## Open defects memory does not record (D-22, for `/improve`)

- **O-Texture: base-bypass sidechain leak.** It is an instrument whose only input bus is "Sidechain", and `isBusesLayoutSupported` accepts it stereo. It has no `processBlockBypassed` override and no bypass parameter, so a host bypass with the sidechain enabled passes the sidechain to the output. Listed `open` in the matrix.
- Lead only, not verified: O-Bells and O-Wind call into the TuningEngine directly from `parameterChanged()`, which host automation can run on the audio thread. This is an RT concern, outside this hub's traps, and is logged in deferred-items.md.

The `note-expression` module row reads `open` for the documented live-NE limitation. Memory records it, so it is not a new defect.

## Related slugs added beyond D-34

`pattern_auval_a_sigabrt_native_instruments_tcc`, `pattern_engine_state_synced_only_in_processblock_lost_when_bypassed`, `pattern_vst3_raw_value_is_cached_unsnapped_host_value_gate_roundtrip_on_decoded`, `pattern_pedalboard_vst3_raw_state_framing`, `critical_audiochannelset_is_a_bitset_not_an_order`, `pattern_standalone_canonical_channelset_oob`, `pattern_stereo_in_mono_out_buffer_width_lies`, `pattern_oversampler_overruns_on_oversized_host_block` (also linked to `rt-oversampler-no-chunk`), `pattern_build_install_skips_standalone_stale_ui`.

## Reaper / Ableton / Pro Tools

`grep -cE 'Reaper|Ableton|Pro Tools'` reports 0 hits. The one mention of REAPER, in host-logic-au-io-config-cache ("VST3 is not affected: REAPER reported the new input pins throughout"), is on a line that carries `(memory: critical_logic_caches_au_io_config_per_version)`.

## Decisions Made

See key-decisions in the frontmatter. In short: source wins on the variant triple and the keyswitch default, and line-form Applies-to is used where the workaround is not plugin C++.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Accuracy] Variant-shadowing cause rewritten from source**
- **Found during:** Task 3
- **Issue:** Plan step 4 said the dev and release bundles share one triple. `CMakeLists.txt` shows release uses `OuAu`.
- **Fix:** The entry explains the collision as two `OuDv` bundles (an unsuffixed pre-suffix build and a `-dev` build) and states that the CLAUDE.md note does not match source.
- **Files modified:** research/host-format-quirks.md
- **Committed in:** 0f6927fa

**2. [Rule 1 - Accuracy] Logic I/O cache fix version not asserted**
- **Found during:** Task 2
- **Issue:** The first draft said "fixed by the 1.10.1 version bump", which memory does not back.
- **Fix:** Reworded to "recorded when its sidechain bus was added at 1.10.0".
- **Committed in:** 6336ac88

**Total deviations:** 2 auto-fixed (accuracy). **Impact:** claims now match source; no scope change.

## Issues Encountered

None. The planning fact "processBlockBypassed appears in 14 owners" did not hold at `1bf1f3da`: 6 owners (lines across 6 plugins). The difference did not matter, because the matrix rows are the owners whose main input is a sidechain.

## User Setup Required

None.

## Next Phase Readiness

- 28-04 can register `host-logic-au-io-config-cache`, `host-au-variant-shadowing` and `host-dorico-playback-template` (registry first, then the README table). The hub never touched either.
- HUB-03 stays unmarked in REQUIREMENTS.md until 28-04 lands (shared-ID gate: 28-04 also declares it).

## Self-Check: PASSED

- FOUND: research/host-format-quirks.md
- FOUND: 4e46b7ab, 6336ac88, 0f6927fa (ancestors of HEAD)
- Plan-level verification: lint Findings 0 (error 0, warn 0, info 0), suppression-unused 0; validator exits 0 silently; corpus check exits 0; 11 anchors linked from the preamble and the table.

---
*Phase: 28-hub-docs*
*Completed: 2026-11-18*
