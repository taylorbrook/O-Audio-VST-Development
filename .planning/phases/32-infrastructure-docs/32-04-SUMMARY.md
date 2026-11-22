---
phase: 32-infrastructure-docs
plan: 04
subsystem: research-corpus
tags: [research, testing, gates, render-harness, ui-probes, i18n-lint, pluginval, negative-control]
status: complete

requires:
  - phase: 32-infrastructure-docs
    provides: "32-01 pin f72c54ab11ad, manifest Sources: INFRA-02 and the 141-slug census (105 row); 32-02 complete gate test-phase32-infra-docs.sh; 32-03 ci-signing-notarization.md (Gaps link target)"
provides:
  - "research/test-gate-map.md: INFRA-02 map, 105 rows (one per census row slug) in 12 gate-type groups, Enforcers and Gaps sections"
affects: [32-09, 33]

tech-stack:
  added: []
  patterns:
    - "Row form | Gate type | Rule | Memory | Enforced by |; Enforced by = backticked path resolving at PIN plus (grep `token`) found by git grep -F at PIN, else manual / plan-level"
    - "Plugin-level harness and probe files cited as enforcers (read at PIN, never modified)"

key-files:
  created:
    - research/test-gate-map.md
  modified: []

key-decisions:
  - "12 gate-type groups: the D-10 list with render / null-test split into Render / null-test and Render / measurement, host-shape rows folded into Block-size / host-shape, and i18n lint widened to i18n lint / render"
  - "31 of 105 rows name a script enforcer (repo scripts, workflows or plugin harness files with a grep token hit at PIN); 74 are manual / plan-level"
  - "No out slug promoted: every out verdict in the census was checked against the memory description and none is a checking method"
  - "The trust rule (new zero needs a known-positive) is enforced in the map by the research corpus gate's cite-bad.md lint fixture"

requirements-completed: [INFRA-02]

actuals:
  tokens: 9700
  tasks: 3
  commits: 1
plan_head_before: c40002852677701abed196c15e00344496645669
plan_head_after: 05d90db01244b7abcc9e9af667d7f2bf482e3030

coverage:
  - id: D1
    description: "INFRA-02 doc passes the strict per-doc phase gate, validator and lint"
    requirement: "INFRA-02"
    verification:
      - kind: other
        ref: "bash .claude/scripts/tests/test-phase32-infra-docs.sh --doc research/test-gate-map.md (exit 0, PASS (0 skipped))"
        status: pass
      - kind: other
        ref: "validate-research-frontmatter.py (exit 0); research-lint.py (error 0, warn 1 never-verified only)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Independent D-09 cross-check: map rows cover every census row slug once"
    requirement: "INFRA-02"
    verification:
      - kind: other
        ref: "Task 2 python cross-check: map rows 105, census rows 105, missing [], unknown [], dup [], promoted []"
        status: pass
    human_judgment: false
  - id: D3
    description: "Every Enforced-by and Enforcers path resolves at PIN and every grep token hits"
    requirement: "INFRA-02"
    verification:
      - kind: other
        ref: "scratch python: 46 path/token pairs, 0 misses; every backticked repo path git cat-file -e at PIN"
        status: pass
    human_judgment: false
  - id: D4
    description: "Rule wording is a faithful, fresh one-line distillation of each memory file"
    requirement: "INFRA-02"
    verification: []
    human_judgment: true
    rationale: "Gate A7 proves no 8-token copy; it cannot prove each rule is the right lesson. Rules were written from the memory description and, for disputed cases, the body."

duration: 9min
completed: 2026-11-21
---

# Phase 32 Plan 04: Test and Gate Methodology Map Summary

**`research/test-gate-map.md`: 105 rows (one per census `row` slug) in 12 gate-type groups. Each row gives a fresh one-line rule, its memory slug, and either an enforcer resolving at `f72c54ab11ad` (31 rows) or `manual / plan-level` (74). The doc also has Enforcers and Gaps sections, and the strict per-doc gate is green.**

## Performance

- **Duration:** 9 min
- **Started:** 2026-11-22T05:43:00Z
- **Completed:** 2026-11-22T05:52:05Z
- **Tasks:** 3
- **Files modified:** 1 (new)

## Accomplishments

- 289-line doc (target 150-450): preamble with 6 rule bullets, `## Sources` first (14 repo scripts/workflows, 22 plugin enforcer files, 5 memory slugs), How to read, Gate map, Enforcers, Gaps; no As Built.
- Group sizes: Render / null-test 12, Render / measurement 12, Click / κ 10, Allocation / RT 5, Block-size / host-shape 10, Determinism / goldens 7, Bench / timing 5, UI static gates 4, i18n lint / render 5, UI probes / headless capture 14, Pluginval / CI 4, Gate meta 17.
- The gate's A7 no-copy check (rule cells against their own memory files, and the whole doc against all 110 cited slugs) passed on the first full run, with no rewording needed.

## Task Commits

1. **Task 1: tracer slice** (no commit by plan; frontmatter, preamble, Sources, Gate meta group of 17 rows, brief Enforcers)
2. **Task 2: all 105 rows, Enforcers and Gaps** (no commit by plan)
3. **Task 3: claim-check, stamp, strict gate, commit**: `05d90db0` docs(32-04): test-gate-map - gate type, rule, memory slug and enforcer map

Tracer feedback gate: auto mode off; the tracer verify is automated-only, so it was re-run. Validator exit 0 and lint clean. The `--partial-map` gate printed 88 census gaps as INFO and one FAIL, `fewer than 4 ### gate-type groups: 1` (see Deviations). Every written row passed A3 (census membership, enforcer resolution) and A7 (no copy). That proved the row shape, so the work expanded to Task 2.

Measured `commits: 1` = `git rev-list --count c4000285..HEAD` before the metadata commit.

## Table A: claim ledger (enforcer claims)

| # | Claim | Memory or CONTEXT says | At PIN | Evidence | Verdict |
|---|---|---|---|---|---|
| 1 | UI boot gate reads warnings, reports late vs dead | FIXED 2026-08-31 | yes | `scripts/boot-all-uis.js` (grep `DEAD`) | confirmed |
| 2 | check-i18n resolves `${CMAKE_SOURCE_DIR}` module entries | RESOLVED in O-AnalogEQ v1.5.2 | yes | `scripts/check-i18n.js` (grep `CMAKE_SOURCE`) | confirmed |
| 3 | FR lint T4 flags a colon without U+00A0 (the first regex let a plain space through) | fixed | regex `[^ ]:` (bytes 302 240 in the character class) | `scripts/i18n-fr-lint.js` (grep `out.push('T4')`) | confirmed |
| 4 | Release CI runs pluginval at strictness 10 on Windows | run it before publishing | yes | `.github/workflows/build-and-release.yml` (grep `--strictness-level 10`) | confirmed |
| 5 | CI has never built or run a test target; build-and-release is the only workflow | memory (2026-08-11) | ci-tests.yml builds test targets and runs the render harness on manual dispatch; ui-static-gates.yml runs on push | `.github/workflows/ci-tests.yml` (grep `Run render harness (--gate all)`) | changed (table G) |
| 6 | Label gate states run in file order with no restore | memory | states read from `i18n-states.json` | `scripts/check-ui-labels.js` (grep `i18n-states.json`) | confirmed |
| 7 | Label growth (8b) is tracked per ancestor | memory | yes | `scripts/check-ui-labels.js` (grep `grew`) | confirmed |
| 8 | O-Strata tab clicks use a fixed in-tab offset, not force | memory | yes | `plugins/O-Strata/tests/ui_tip_render_check.js` (grep `position: { x: 16`) | confirmed |
| 9 | Generic stub replies via `emitByBackend` and reads overrides | memory | yes | `scripts/ui-stub/generic-juce-stub.js` (grep `emitByBackend`, `generic-overrides`) | confirmed |
| 10 | Remaining 20 plugin-level enforcers | memory leads | token hit at PIN, line context read | rows in the doc | confirmed |

## Table C: claim-check record (D8)

| Check | Result |
|---|---|
| (1) lint findings | 1 finding: `never-verified` (juce_version missing), accepted per PD-6 |
| (2) JUCE symbols | none claimed (no `juce_version` per D-03) |
| (3) paths and tokens at PIN | 46 path/token pairs, 0 misses; every backticked repo path resolves (`git cat-file -e`) |
| (4) memory slugs resolve | 110 cited slugs (105 Memory cells + 5 Sources rows) resolve; gate A7 `memory slug does not resolve` silent |
| (5) lane B externals | n/a (lane A; 0 URLs, gate A5 clean) |
| (6) PD-10 8-word self-scan | gate A7 (a) and (b) clean against all 110 slugs |
| (7) PD-14 secrets scan | gate A4 clean |

## Table D: lint dispositions and D10(c) scan

| Item | Disposition |
|---|---|
| `never-verified` warn at line 1 | Accepted (PD-6: no `juce_version` on INFRA-02); Phase 33 tooling request |
| Independent scan, 8 pattern tokens (`getLatencySamples`, `setLatencySamples *\(`, `getLatencyInSamples`, `DryWetMixer`, `IIR::Filter`, `Coefficients[^:]{0,20}::make`, `Synthesiser`, `processSamplesUp\|Oversampling`) | 0 hits each; agrees with the lint's 0 pattern findings. The two stock-voice rows use plain words plus `[rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser)` (PD-15) |

## Table F: See-also requests and contradictions (for Phase 33)

| From doc · section | Link text or contradiction | Reason |
|---|---|---|
| `research/README.md` · hub / domain table | add `test-gate-map.md` (domain testing) | new INFRA-02 doc (32-09 / Phase 33) |
| `research/ci-signing-notarization.md` · What CI runs today | link `[test-gate-map](test-gate-map.md)` | the gate map's Pluginval / CI rows and Gaps pair with the CI map |
| `research/dsp-click-prevention-debugging.md` · click detection / measurement | link `[test-gate-map](test-gate-map.md)` (Click / κ group) | local κ and same-motion control rules for click gates |
| `research/juce8-realtime-safety-traps.md` · rt-stock-synthesiser | link `[test-gate-map](test-gate-map.md)` (Allocation / RT group) | allocation-gate blind spots for proving the RT fixes |
| `research/host-format-quirks.md` · host-au-cache | link `[test-gate-map](test-gate-map.md)` | stale host instance vs offline repro row |
| `research/i18n-zh-hans-localization.md` · repo-specific pitfalls | link `[test-gate-map](test-gate-map.md)` (i18n lint / render group) | label-gate state ordering and width-pinned blind spot |

No contradiction found in existing research docs.

## Table G: memory-vs-source disagreements and open defects

| Slug | Memory says | At PIN (code wins) | Action |
|---|---|---|---|
| `project_no_unit_test_framework_ci_never_runs_tests` | build-and-release.yml is the only workflow; CI has never built or run a test target | `.github/workflows/ci-tests.yml` (manual dispatch) builds test targets and runs geometry probes and the render harness; `.github/workflows/ui-static-gates.yml` runs node gates on every push to main | Phase 33 memory update; the doc states the pinned behaviour |
| `project_no_unit_test_framework_ci_never_runs_tests` | 12 plugins carry `tests/`, each only `tests/render-harness/` | many plugins carry other test dirs (ui tip / clamp checks, preset-gate, blocksize-null, adapt-gate, scheduler-harness) | Phase 33 memory update |

Out-of-research drift: none. Open plugin or module defects: none found.

## Table H: sources used beyond the manifest

| Path | Why |
|---|---|
| `scripts/ui-stub/generic-juce-stub.js` | enforcer for the stub-direction and neutral-range rows |
| 21 plugin test files listed in the doc's Sources (`plugins/O-AnalogEQ/...` through `plugins/O-Lyrica/tests/i18n-states.json`) | plugin-level enforcers, read at PIN by `git grep` only |
| `research/juce8-realtime-safety-traps.md`, `research/host-format-quirks.md` | hub anchors `rt-stock-synthesiser`, `host-au-cache` (linked, not restated) |
| `research/ci-signing-notarization.md` | sibling file-level link from Gaps (PD-8) |

## Table I: edge-probe and prohibition dispositions

| Item | Disposition | Proof |
|---|---|---|
| EDGE INFRA-02 / empty (missing slug file) | resolved, explicit | census missing = 0, so nothing reported or invented; gate A7 `memory slug does not resolve` stays silent on 110 slugs and fires on the 32-02 NEGCTL `pattern_invented_for_negctl` |
| EDGE INFRA-02 / encoding (NFKC, case, tokenisation) | resolved, explicit | gate A7 PD-10 tokeniser passed; 32-02 controls cover the 7-word (no fire), 8-word (fire) and uppercased (fire) cases |
| MUST NOT copy memory text or cite memory by path | held | A7 (a) and (b) clean; the doc has no memory directory path |
| MUST NOT invent a slug, a rule for a missing file, or an enforcer | held | A3 census membership; independent cross-check (0 unknown); 46/46 tokens hit at PIN |
| MUST NOT change plugins/, modules/, .github/ or an existing research doc | held | commit `05d90db0` names only `research/test-gate-map.md`; A9 clean |

## Table J: INFRA-02 slug list (D-12)

| Slug | Group | Census verdict | Row? | Enforced by | Reason |
|---|---|---|---|---|---|
| `critical_otextureforge_umappp_irlba_drift` | - | out | no | - | resolved build-dependency record |
| `critical_synthesiser_startvoice_sets_note_before_startnote` | - | out | no | - | voice-start ordering fact; no checking method |
| `index_dsp_gate_design` | - | out | no | - | sub-index file |
| `index_testing_render_harness_patterns` | - | out | no | - | sub-index file |
| `index_ui_gates_and_probes` | - | out | no | - | sub-index file |
| `pattern_absolute_slack_threshold_is_not_runner_portable` | Bench / timing | row | yes | script | |
| `pattern_acceptance_criterion_unsatisfiable_under_contracted_law` | Gate meta | row | yes | manual | |
| `pattern_audition_preview_retired_list` | - | out | no | - | RT-safe preview player design, not a check |
| `pattern_band_filter_skirt_reads_as_signal_in_dispersive_and_bandlimit_gates` | Render / measurement | row | yes | manual | |
| `pattern_bash32_brace_expansion_in_nested_command_subst` | - | out | no | - | shell quoting trap |
| `pattern_block_rate_envelope_breaks_blocksize_invariance` | - | out | no | - | envelope follower DSP design fact |
| `pattern_block_relative_scheduling_drops_cross_block_events` | - | out | no | - | event scheduling defect; check method incidental |
| `pattern_block_timer_fires_one_block_early` | Block-size / host-shape | row | yes | manual | |
| `pattern_blocksize_leaks_gain_ramp_and_synth_subdivision` | Block-size / host-shape | row | yes | manual | |
| `pattern_canon_line_three_authors_reached_around` | - | out | no | - | code organisation signal, not a check |
| `pattern_cap_lowered_live_never_converges` | Render / null-test | row | yes | manual | |
| `pattern_census_keyed_on_display_id_collapses_siblings` | UI probes / headless capture | row | yes | manual | |
| `pattern_check_for_generator_before_declaring_provenance_unknown` | Gate meta | row | yes | manual | |
| `pattern_check_i18n_served_set_drops_cmake_source_dir_modules` | UI static gates | row | yes | script | |
| `pattern_check_ignore_is_index_aware` | Gate meta | row | yes | manual | |
| `pattern_ci_pluginval10_catches_latent_nan` | Pluginval / CI | row | yes | script | |
| `pattern_clamped_float_ramp_rails_are_rate_dependent` | Block-size / host-shape | row | yes | manual | |
| `pattern_click_gate_confounds_in_a_reverb` | Click / κ | row | yes | manual | |
| `pattern_click_kappa_masked_by_level_change` | Click / κ | row | yes | script | |
| `pattern_console_warn_gate_drops_the_only_runtime_signal` | UI probes / headless capture | row | yes | script | |
| `pattern_correlated_input_is_not_correlated_ring` | - | out | no | - | delay buffer content fact; no checking method |
| `pattern_crest_factor_buzz_gate_vacuous_on_noise` | Render / measurement | row | yes | manual | |
| `pattern_criterion_discriminator_states_outcome_backwards` | Gate meta | row | yes | manual | |
| `pattern_curvature_click_probe_vacuous_with_noise_channel` | Click / κ | row | yes | manual | |
| `pattern_dc_blocker_time_domain_gain_bound_is_two` | Render / measurement | row | yes | manual | |
| `pattern_declared_font_stack_is_not_the_resolved_face` | i18n lint / render | row | yes | script | |
| `pattern_deferred_item_line_number_drifts_record_a_token` | - | out | no | - | planning record-keeping note |
| `pattern_diffusion_slows_decay_per_second_not_per_generation` | Render / measurement | row | yes | manual | |
| `pattern_digest_scenario_needs_params_set_before_prepare` | Determinism / goldens | row | yes | manual | |
| `pattern_distinct_buffer_addresses_are_not_an_allocation_bound` | Allocation / RT | row | yes | manual | |
| `pattern_downstream_guard_masks_defect_gate_the_clamp_target` | Gate meta | row | yes | manual | |
| `pattern_edge_step_probe_on_overlapped_cloud_is_blind` | Click / κ | row | yes | manual | |
| `pattern_envelope_follower_state_sticky_nan` | Pluginval / CI | row | yes | manual | |
| `pattern_evidence_line_orphaned_past_next_heading` | Gate meta | row | yes | manual | |
| `pattern_exact_cycle_gate_needs_exactly_representable_f0` | Render / measurement | row | yes | manual | |
| `pattern_factory_bank_sentinel_makes_preset_gates_read_stale_bank` | Render / null-test | row | yes | script | |
| `pattern_fast_eq_sweep_click_gate_needs_per_sample_reference` | Click / κ | row | yes | manual | |
| `pattern_feedback_loop_phase_lock_and_log_mean_fit` | Render / measurement | row | yes | manual | |
| `pattern_float_and_double_linear_ramp_arrive_a_grid_apart` | Render / null-test | row | yes | manual | |
| `pattern_float_grain_read_position_degrades_early` | - | out | no | - | grain position precision DSP fact |
| `pattern_focus_latch_is_three_defects` | - | out | no | - | UI focus defect taxonomy, not a check |
| `pattern_forced_click_under_popover_silent_coverage_hole` | UI probes / headless capture | row | yes | script | |
| `pattern_forward_grain_read_is_coherent` | - | out | no | - | granular read-direction DSP fact |
| `pattern_freeze_needs_loopback_write` | - | out | no | - | granular freeze DSP design |
| `pattern_freeze_scan0_floor_pinned_cluster_confounds_level_gate` | Render / measurement | row | yes | script | |
| `pattern_fresh_worktree_missing_untracked_build_deps` | - | out | no | - | worktree workflow note |
| `pattern_full_feature_kappa_reference_masks_clicks` | Click / κ | row | yes | manual | |
| `pattern_gate_inherits_the_review_findings_scope` | Gate meta | row | yes | manual | |
| `pattern_gate_passes_because_of_a_different_bug` | Gate meta | row | yes | manual | |
| `pattern_gate_stimulus_below_threshold_is_vacuous` | Gate meta | row | yes | manual | |
| `pattern_generic_ui_stub_seeds_neutral_ranges_gate_state_vacuous` | UI probes / headless capture | row | yes | script | |
| `pattern_golden_tracked_as_checksum_only` | Determinism / goldens | row | yes | script | |
| `pattern_grain_density_norm_over_cap_truncates_window` | - | out | no | - | granular normalisation maths; probe advice secondary |
| `pattern_grain_read_before_capture_write_blocksize` | Block-size / host-shape | row | yes | manual | |
| `pattern_grain_steal_fade_move_to_spare_slot` | - | out | no | - | steal fade design; probe advice secondary |
| `pattern_granular_loop_needs_amplitude_norm` | - | out | no | - | granular normalisation DSP design |
| `pattern_gsd_quick_worktree_cleanup_blocks_on_summary` | - | out | no | - | tooling workflow note |
| `pattern_hann_pair_is_equal_gain_not_equal_power` | Render / measurement | row | yes | manual | |
| `pattern_harness_excitation_not_white` | Render / null-test | row | yes | manual | |
| `pattern_harness_param_leak_and_decay_window` | Render / null-test | row | yes | manual | |
| `pattern_headless_capture_never_paints_overlay_scrollbars` | UI probes / headless capture | row | yes | manual | |
| `pattern_i18n_states_new_state_goes_last` | i18n lint / render | row | yes | script | |
| `pattern_juce_replacewithtext_defaults_crlf` | Determinism / goldens | row | yes | manual | |
| `pattern_juce_webview_backend_stub_direction` | UI probes / headless capture | row | yes | script | |
| `pattern_knob_value_class_is_a_gate_census` | UI probes / headless capture | row | yes | script | |
| `pattern_learn_autogain_needs_boost_cap` | - | out | no | - | auto-gain DSP design |
| `pattern_locked_screen_throttles_wkwebview_bench` | Bench / timing | row | yes | manual | |
| `pattern_magls_taps_not_unique_validate_on_the_objective` | Render / measurement | row | yes | manual | |
| `pattern_malloc_logger_alloc_gate_two_traps` | Allocation / RT | row | yes | script | |
| `pattern_measure_stereo_bed_on_lr_diff` | Render / measurement | row | yes | manual | |
| `pattern_metric_window_vs_modulation_period` | Render / measurement | row | yes | manual | |
| `pattern_mipring_delay_roundtrip_breaks_bitwise_null` | Block-size / host-shape | row | yes | manual | |
| `pattern_new_geometry_assertion_needs_growth_not_intersection` | i18n lint / render | row | yes | script | |
| `pattern_new_lint_zero_must_agree_with_independent_scan` | Gate meta | row | yes | script | |
| `pattern_ninja_multi_target_stops_at_first_failure_stale_gates` | Pluginval / CI | row | yes | manual | |
| `pattern_noise_bed_level_is_rate_dependent` | - | out | no | - | noise calibration DSP fact |
| `pattern_null_test_needs_seeded_out_of_tree_pair` | Render / null-test | row | yes | script | |
| `pattern_offline_dsp_render_harness` | Render / null-test | row | yes | manual | |
| `pattern_one_shot_latency_ratio_does_not_cancel_runner_load` | Bench / timing | row | yes | script | |
| `pattern_operator_new_counter_blind_to_heapblock_and_first_block_async_post` | Allocation / RT | row | yes | script | |
| `pattern_oversampled_feedback_nyquist_hunt_control_must_run_at_1x` | Render / measurement | row | yes | manual | |
| `pattern_pedalboard_multicall_inserts_latency_flush_hole` | Block-size / host-shape | row | yes | manual | |
| `pattern_pedalboard_vst3_raw_state_framing` | Block-size / host-shape | row | yes | manual | |
| `pattern_per_note_state_cleared_at_noteoff_breaks_restrike` | - | out | no | - | voice state behaviour fact |
| `pattern_pointer_moved_is_not_audio_changed` | Allocation / RT | row | yes | manual | |
| `pattern_poison_quarantine_replaces_asan_for_uaf_gates` | Allocation / RT | row | yes | script | |
| `pattern_probe_must_target_the_branch_the_fix_changed` | Gate meta | row | yes | manual | |
| `pattern_probe_step_below_readout_resolution` | UI probes / headless capture | row | yes | manual | |
| `pattern_promotion_checksum_pins_replaced_file` | Gate meta | row | yes | manual | |
| `pattern_quiesce_before_stimulus_in_async_ui_gates` | UI probes / headless capture | row | yes | manual | |
| `pattern_random_start_phase_seeded_from_this_breaks_render_diff` | Determinism / goldens | row | yes | manual | |
| `pattern_realtime_paced_bench_core_idle_artefact` | Bench / timing | row | yes | script | |
| `pattern_reanchor_cross_version_digest_probe` | Determinism / goldens | row | yes | script | |
| `pattern_recorded_gate_command_not_executable_as_spelled` | Gate meta | row | yes | manual | |
| `pattern_rect_gate_cannot_see_paint_order` | UI probes / headless capture | row | yes | script | |
| `pattern_reference_grep_generator_hit_is_not_a_consumer` | Gate meta | row | yes | manual | |
| `pattern_removing_a_tab_moves_the_rightmost_tab_under_the_popover` | UI probes / headless capture | row | yes | script | |
| `pattern_render_harness_breaks_on_webview_editor` | Render / null-test | row | yes | script | |
| `pattern_repo_wide_gate_count_is_not_a_batch_verdict` | UI static gates | row | yes | manual | |
| `pattern_retired_map_reaper_rt_free` | - | out | no | - | RT-safe buffer reclaim design |
| `pattern_review_recomputes_instead_of_measuring` | Gate meta | row | yes | manual | |
| `pattern_rng_stream_interleave_blocksize` | - | out | no | - | RNG design fact; no checking method |
| `pattern_rsync_restore_defeats_ninja_mtime` | - | out | no | - | build workflow trap |
| `pattern_sh_lfo_clock_seeded_random_breaks_harness_determinism` | Determinism / goldens | row | yes | manual | |
| `pattern_shared_seed_across_render_jobs_is_common_random_numbers` | Determinism / goldens | row | yes | manual | |
| `pattern_source_grep_gate_hits_configure_copied_module_js` | UI static gates | row | yes | manual | |
| `pattern_stale_host_instance_vs_offline_repro` | Block-size / host-shape | row | yes | manual | |
| `pattern_standalone_hands_on_via_ax_scripting_and_window_capture` | UI probes / headless capture | row | yes | manual | |
| `pattern_step_click_gate_needs_same_motion_control` | Click / κ | row | yes | script | |
| `pattern_strata_print_only_never_applies_tuning_params` | Render / null-test | row | yes | manual | |
| `pattern_sweep_gate_start_value_hides_a_step_in_the_render_head` | Click / κ | row | yes | manual | |
| `pattern_test_fixture_mirrors_drift_silently` | Gate meta | row | yes | manual | |
| `pattern_texture_forge_swap_needs_lock_if_prepare_publishes` | - | out | no | - | threading design note |
| `pattern_tooltip_probe_help_layer_off_by_default` | UI probes / headless capture | row | yes | script | |
| `pattern_ui_fixture_state_must_be_producible_by_cpp` | i18n lint / render | row | yes | manual | |
| `pattern_ui_gate_asserts_attributes_never_rendered_geometry` | UI probes / headless capture | row | yes | manual | |
| `pattern_ui_labels_gate_blind_to_width_pinned_data_i18n` | i18n lint / render | row | yes | manual | |
| `pattern_unreachable_clip_and_its_decorative_probe` | Gate meta | row | yes | manual | |
| `pattern_value_continuous_reversal_is_a_slope_kink` | - | out | no | - | freeze head-stop DSP fix |
| `pattern_verify_installed_binary_with_pedalboard_via_uv` | Block-size / host-shape | row | yes | script | |
| `pattern_voice_level_tap_still_passes_through_processor_fx` | Render / null-test | row | yes | manual | |
| `pattern_voice_steal_returns_same_pitch_hides_string_change` | Render / null-test | row | yes | manual | |
| `pattern_vst3_raw_value_is_cached_unsnapped_host_value_gate_roundtrip_on_decoded` | Block-size / host-shape | row | yes | manual | |
| `pattern_wallclock_inside_a_stability_verdict` | Bench / timing | row | yes | manual | |
| `pattern_whitelist_gate_goes_vacuous_on_generic_receiver` | UI static gates | row | yes | manual | |
| `pattern_worktree_isolation_wrong_for_untracked_scope` | - | out | no | - | worktree workflow note |
| `pattern_zipper_gate_absolute_step_is_gain_staging_dependent` | Click / κ | row | yes | manual | |
| `pattern_zipper_sweep_probe_needs_liveness_gate` | Click / κ | row | yes | script | |
| `pattern_zsh_colon_p_modifier_eats_sha_path` | - | out | no | - | shell expansion trap |
| `pattern_zsh_equals_expansion_eats_echo_separators` | - | out | no | - | shell expansion trap |
| `pattern_zsh_no_word_split_backup_loop_strays` | - | out | no | - | shell word-splitting trap |
| `project_improve_branch_merged_microtonalsampler_gap` | - | out | no | - | resolved branch-history record |
| `project_no_unit_test_framework_ci_never_runs_tests` | Pluginval / CI | row | yes | script | |
| `project_obitrot_lives_on_the_tapestop_branch` | - | out | no | - | resolved branch-history record |
| `project_watermarked_stock_texture_in_shipped_plugins` | - | out | no | - | resolved asset-replacement record |
| `reference_scratch_processor_harness_recipe` | Render / null-test | row | yes | manual | |

**Counts:** census 141; row 105 (all mapped, one row each); out 36 (none promoted); missing 0 (none reported); 31 rows with a script enforcer, 74 `manual / plan-level`.

## Files Created/Modified

- `research/test-gate-map.md`: the INFRA-02 map (new, 289 lines)

## Decisions Made

- I split render / null-test in two: harness mechanics and nulls stay in Render / null-test, and metric choices go in Render / measurement. One group of 24 would have been hard to scan. The host-shape rows (pedalboard, VST3 raw values, stale host instance) sit with block size, as D-10's "block-size / host-shape" label suggests.
- Plugin harness files count as enforcers only where the token's line carries the rule. For example, O-Bitrot's `CRUSH_RATE liveness` is the liveness pairing. These tokens were rejected because their context did not match the rule: `L-R Pair Match` (stereo bed), `--print-only` (a usage line, not a warning), O-Granulator `autocorrelation` (diffusion density, not anti-buzz) and the ui-static-gates `public/modules` comment (the opposite direction). Those four rows are `manual / plan-level`.
- `pattern_new_lint_zero_must_agree_with_independent_scan` is enforced by the corpus gate's `cite-bad.md` fixture, which is a known-positive the lint must flag. The FR lint T4 regex it records is listed under Enforcers.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Tracer `--partial-map` run cannot pass with one group**
- **Found during:** Task 1 verify 3
- **Issue:** The gate's `fewer than 4 ### gate-type groups` check is not relaxed by `--partial-map`, so a tracer holding "one complete group" (as the plan specifies) always FAILs with `fewer than 4 ### gate-type groups: 1`.
- **Fix:** No change to the gate or the plan. The tracer was judged on the rows it held: all 17 passed A3 and A7, and the 88 census gaps printed as INFO. Task 2 then ran the full gate without `--partial-map` and it exited 0.
- **Files modified:** none
- **Commit:** n/a

**2. [CLAUDE.md precedence] Commit on main**
- **Found during:** Task 3 commit
- **Issue:** The GSD guard treats `main` as protected.
- **Fix:** Committed on `main` with a path-scoped `git commit -- research/test-gate-map.md`. The branch and staging were re-checked immediately before (nothing else staged), as the project CLAUDE.md requires for trunk-based work.
- **Commit:** `05d90db0`

---

**Total deviations:** 2 (1 plan/gate inconsistency noted, 1 CLAUDE.md-driven)
**Impact on plan:** None on scope or output.

## Issues Encountered

None.

## Known Stubs

None.

## Threat Flags

None. The change is docs-only, with no endpoints, auth paths or schema changes. The doc names memory by slug only.

## Next Phase Readiness

- 32-05 (INFRA-03) is next in lane A.
- 32-09 can index `research/test-gate-map.md`. Table F holds the See-also requests for `32-LINK-REQUESTS.md`.
- Phase 33: two `project_no_unit_test_framework_ci_never_runs_tests` corrections (table G).

## Self-Check: PASSED

- FOUND: `research/test-gate-map.md` (289 lines, `last_verified: 2026-11-21`, no `juce_version`)
- FOUND commit: `05d90db0` (`git show --name-only` names exactly `research/test-gate-map.md`; subject `docs(32-04): ...`)
- Re-run: validator exit 0; lint error 0, warn 1 never-verified; `test-phase32-infra-docs.sh --doc research/test-gate-map.md` PASS (0 skipped); cross-check 105/105, 0 unknown, 0 dup

---
*Phase: 32-infrastructure-docs*
*Completed: 2026-11-21*
