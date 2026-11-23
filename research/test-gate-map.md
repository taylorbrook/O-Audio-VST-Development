---
title: "Test and gate methodology map"
created: 2026-11-21
last_verified: 2026-11-21
summary: "Map from each gate, harness, probe and lint lesson to a one-line rule, the memory slug that records it and the repo file that enforces it; a gate's clean result is trusted only after it has been seen to fail, so check the enforcer and its negative control before believing a zero."
domain: testing
type: reference
keywords:
  - testing
  - gates
  - render-harness
  - null-test
  - click-detection
  - negative-control
  - ui-probes
  - i18n-lint
  - pluginval
  - determinism
stages: [2, 3, 4]
agents: [dsp, ui, build]
status: current
---

# Test and gate methodology map

This map lets a stage agent find, for any kind of check, the rule to follow, the memory slug that records why, and the repo file that enforces it today.

- A new gate's zero means nothing until a known-positive case has made it fail; see [How to read this map](#how-to-read-this-map).
- A stimulus below the effect's threshold, or a control that cannot fire, makes a gate vacuous however correct its reference is; see [Gate meta](#gate-meta).
- Score clicks on local κ against a same-motion reference, never on a whole-window κ against a held one; see [Click / κ](#click--κ).
- A null test is bit-exact only when seeds, builds, block sizes and reference precision all match; see [Render / null-test](#render--null-test) and [Determinism / goldens](#determinism--goldens).
- UI gates must read what is painted and reachable, not attributes or rectangles alone; see [UI probes / headless capture](#ui-probes--headless-capture).
- CI runs the browser-free i18n gates on push and pluginval only on a release or a manual dispatch; no unit tests run on push. See [Gaps](#gaps).

## Sources

| Path | Role |
|---|---|
| `scripts/check-ui-labels.js` | script |
| `scripts/check-ui-labels-README.md` | script (README) |
| `scripts/check-i18n.js` | script |
| `scripts/check-ui-canon.js` | script |
| `scripts/i18n-fr-lint.js` | script |
| `scripts/i18n-zh-lint.js` | script |
| `scripts/boot-all-uis.js` | script |
| `scripts/check-juce-overrides.sh` | script |
| `scripts/verify-suite-battery.sh` | script |
| `scripts/ui-stub/generic-juce-stub.js` | script (generic UI stub) |
| `.claude/scripts/check-research-corpus.sh` | script |
| `.github/workflows/ui-static-gates.yml` | workflow |
| `.github/workflows/ci-tests.yml` | workflow |
| `.github/workflows/build-and-release.yml` | workflow |
| `plugins/O-AnalogEQ/tests/render-harness/CMakeLists.txt` | enforcing file (harness build guard) |
| `plugins/O-Freeze/tests/granular-null/gate.py` | enforcing file (out-of-tree null) |
| `plugins/O-Freeze/tests/blocksize-null/gate.py` | enforcing file (second-host check) |
| `plugins/O-Bells/tests/render-harness/report.py` | enforcing file (factory-bank sentinel) |
| `plugins/O-Bells/tests/render-harness/main.cpp` | enforcing file (allocation gate) |
| `plugins/O-GrainScatter/tests/adapt-gate/main.cpp` | enforcing file (freeze level row) |
| `plugins/O-GranulatorInstrument/tests/render-harness/engine_gates_25b.h` | enforcing file (local κ) |
| `plugins/O-Granulator/tests/render-harness/engine_gates_22b.h` | enforcing file (same-motion control) |
| `plugins/O-Bitrot/tests/render-harness/main.cpp` | enforcing file (liveness probe) |
| `plugins/O-Strata/tests/render-harness/README.md` | enforcing file (allocation warm-up) |
| `plugins/O-Strata/tests/render-harness/main.cpp` | enforcing file (timing rows) |
| `plugins/O-TextureForge/tests/scheduler-harness/reaper/reaper_stress.cpp` | enforcing file (poison quarantine) |
| `plugins/O-Contrabass/tests/render-harness/reproduce-goldens.sh` | enforcing file (golden checksums) |
| `plugins/O-Octagon/tests/render-harness/main.cpp` | enforcing file (digest re-anchor) |
| `plugins/O-ParametricEQ/tests/render-harness/main.cpp` | enforcing file (bench pacing) |
| `plugins/O-ReverseDelay/tests/ui_tooltip_clamp_check.js` | enforcing file (knob census) |
| `plugins/O-Strata/tests/tools/cdp-font-probe.js` | enforcing file (resolved font face) |
| `plugins/O-Bowed/tests/ui_tip_render_check.js` | enforcing file (reachability) |
| `plugins/O-Formant/tests/ui_tip_render_check.js` | enforcing file (forced-click guard) |
| `plugins/O-Strata/tests/ui_tip_render_check.js` | enforcing file (tab click offset) |
| `plugins/O-Lyrica/tests/i18n-states.json` | enforcing file (hover help state) |
| (memory: `index_testing_render_harness_patterns`) | memory slug |
| (memory: `index_dsp_gate_design`) | memory slug |
| (memory: `index_ui_gates_and_probes`) | memory slug |
| (memory: `index_audit_meta_and_criteria_traps`) | memory slug |
| (memory: `pattern_new_lint_zero_must_agree_with_independent_scan`) | memory slug |

All repo paths read at `f72c54ab11ad`.

## How to read this map

Every row has four cells:

- **Gate type**: the family of check, the same as the group heading.
- **Rule**: one line written for this map. It says what to do or what not to trust.
- **Memory**: the slug that records the incident behind the rule. Memory is history; the enforcing file is the current truth.
- **Enforced by**: a repo script, harness or workflow path that carries the rule today, plus a `grep` token that finds the relevant code or comment in it. `manual / plan-level` means no script carries the rule; it is applied when a plan, a gate or an acceptance criterion is written.

Where a memory file and its enforcer disagree, the enforcer at the pin wins.

The trust rule behind the whole map: a gate that reports zero on its first run is indistinguishable from a gate that cannot match, so a new zero is trusted only after a known-positive case or an independent count agrees with it (memory: `pattern_new_lint_zero_must_agree_with_independent_scan`).

## Gate map

Groups run from the audio side (render, measurement, clicks, allocation, block size, determinism, timing) to the UI side (static gates, i18n, probes), then CI and the rules about gates themselves.

### Render / null-test

| Gate type | Rule | Memory | Enforced by |
|---|---|---|---|
| Render / null-test | For a synth, an offline console render of the processor is the Stage 2 correctness gate; probe granular pitch with one isolated grain so overlap combing cannot fake the reading. | `pattern_offline_dsp_render_harness` | manual / plan-level |
| Render / null-test | A throwaway processor harness can be compiled with plain clang in the scratchpad from the JUCE unity sources, leaving the plugin's CMake alone; watch the include path and the output binary's name. | `reference_scratch_processor_harness_recipe` | manual / plan-level |
| Render / null-test | Once Stage 3 swaps the generic editor for a WebView editor, keep the render harness building by compiling editor creation out behind the web-browser flag. | `pattern_render_harness_breaks_on_webview_editor` | `plugins/O-AnalogEQ/tests/render-harness/CMakeLists.txt` (grep `JUCE_WEB_BROWSER`) |
| Render / null-test | A bit-exact before/after null needs both builds made out of tree from archived commits with one shared test seed, and VST3-hosted parameters matched by name rather than ID. | `pattern_null_test_needs_seeded_out_of_tree_pair` | `plugins/O-Freeze/tests/granular-null/gate.py` (grep `git archive`) |
| Render / null-test | Run a reference model's ramp in the plugin's own float precision, since float and double ramps reach their target one step apart and the null then fails. | `pattern_float_and_double_linear_ramp_arrive_a_grid_apart` | manual / plan-level |
| Render / null-test | A pre-filter tap taken inside the voice still runs through the processor's effects, so bypass reverb and chorus explicitly before reading its spectrum. | `pattern_voice_level_tap_still_passes_through_processor_fx` | manual / plan-level |
| Render / null-test | O-Strata's print-only render never pumps the message loop, so tuning parameters never reach the tuning engine and a tuning gate built on that mode is vacuous. | `pattern_strata_print_only_never_applies_tuning_params` | manual / plan-level |
| Render / null-test | A harness that loads a named preset reads the installed factory bank, which regenerates only when its version sentinel changes; bump or clear it between voicing passes. | `pattern_factory_bank_sentinel_makes_preset_gates_read_stale_bank` | `plugins/O-Bells/tests/render-harness/report.py` (grep `factory_version`) |
| Render / null-test | Vary the pitches in a passage meant to hit a retarget or string-change branch, because the stock voice allocator hands a stolen voice back its last pitch ([rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser)). | `pattern_voice_steal_returns_same_pitch_hides_string_change` | manual / plan-level |
| Render / null-test | Test a voice or grain cap by lowering it live under sustained demand, since a kill-one-add-one cap never shrinks and a start-at-cap test cannot see that. | `pattern_cap_lowered_live_never_converges` | manual / plan-level |
| Render / null-test | Reset every swept parameter before the next probe, and fit a decay only over the stretch where the tail is still above the floor. | `pattern_harness_param_leak_and_decay_window` | manual / plan-level |
| Render / null-test | Check the test noise's autocorrelation at grain-interval lags before comparing levels across spawn intervals, or the probe measures the generator instead of the DSP. | `pattern_harness_excitation_not_white` | manual / plan-level |

### Render / measurement

| Gate type | Rule | Memory | Enforced by |
|---|---|---|---|
| Render / measurement | On a dispersive or band-limited signal a band-filter gate reads its own filter skirt, so choose an arrival or band-energy method whose response cannot dominate the result. | `pattern_band_filter_skirt_reads_as_signal_in_dispersive_and_bandlimit_gates` | manual / plan-level |
| Render / measurement | Bound the value before a one-pole DC blocker, since its impulse response sums to two and a jumpy bounded input may exceed unity after it. | `pattern_dc_blocker_time_domain_gain_bound_is_two` | manual / plan-level |
| Render / measurement | Assert feedback decay per loop generation, crediting the diffuser chain's largest group delay, because an allpass diffuser lowers dB per second without adding energy. | `pattern_diffusion_slows_decay_per_second_not_per_generation` | manual / plan-level |
| Render / measurement | A rectangular-window exact-cycle alias gate needs an f0 that lands exactly on a bin in double precision; pick notes and rates that make it so instead of snapped parameter values. | `pattern_exact_cycle_gate_needs_exactly_representable_f0` | manual / plan-level |
| Render / measurement | In a granular feedback loop, check whether the loop period is a whole multiple of the spawn period, and fit decay on energy per generation rather than mean frame dB. | `pattern_feedback_loop_phase_lock_and_log_mean_fit` | manual / plan-level |
| Render / measurement | Run O-GrainScatter freeze level rows away from Scan 0, where pinned grains sum coherently, and size the seed count so an old-against-old run stays inside the bound. | `pattern_freeze_scan0_floor_pinned_cluster_confounds_level_gate` | `plugins/O-GrainScatter/tests/adapt-gate/main.cpp` (grep `Scan 30`) |
| Render / measurement | Treat a Hann crossfade pair as equal-gain rather than equal-power, and expect a measured dip below the analytic floor whenever the two voices differ. | `pattern_hann_pair_is_equal_gain_not_equal_power` | manual / plan-level |
| Render / measurement | Validate a MagLS binaural filter on its magnitude-fit objective, not on its taps, because two correct implementations can produce very different taps. | `pattern_magls_taps_not_unique_validate_on_the_objective` | manual / plan-level |
| Render / measurement | Measure an independent stereo noise bed on the left-minus-right difference so mono program residue and common-mode hum cancel out. | `pattern_measure_stereo_bed_on_lr_diff` | manual / plan-level |
| Render / measurement | Keep a metric's analysis window short against the modulation period it measures, and when they clash fix the metric, not the DSP. | `pattern_metric_window_vs_modulation_period` | manual / plan-level |
| Render / measurement | A crest-factor anti-buzz gate passes a pure buzz on a noise source; detect buzz by autocorrelation at the spawn period instead. | `pattern_crest_factor_buzz_gate_vacuous_on_noise` | manual / plan-level |
| Render / measurement | Run the "single-sample feedback must show a Nyquist rise" control at 1x, since an oversampled loop hunts at a Nyquist the decimator removes, and sweep the slope term. | `pattern_oversampled_feedback_nyquist_hunt_control_must_run_at_1x` | manual / plan-level |

### Click / κ

| Gate type | Rule | Memory | Enforced by |
|---|---|---|---|
| Click / κ | Score clicks on local κ over 5 ms frames, because a whole-window κ is blind to any event that also changes the level. | `pattern_click_kappa_masked_by_level_change` | `plugins/O-GranulatorInstrument/tests/render-harness/engine_gates_25b.h` (grep `local kappa`) |
| Click / κ | On a reverb, control for the test tone's own onset ringing, a delay glide leaking through the band skirt, and tank level that follows LFO phase before trusting a click or settle gate. | `pattern_click_gate_confounds_in_a_reverb` | manual / plan-level |
| Click / κ | Drive every measured channel with tones in a curvature click probe, because one noise channel's own curvature buries a step. | `pattern_curvature_click_probe_vacuous_with_noise_channel` | manual / plan-level |
| Click / κ | Score a fast full-range EQ sweep against a same-motion reference, since even a correct per-sample filter reads a large κ ratio against held references. | `pattern_fast_eq_sweep_click_gate_needs_per_sample_reference` | manual / plan-level |
| Click / κ | Keep a κ gate's patch plain, because instant attacks, ring mod, wide pitch moves and resonant random cutoffs dominate curvature and hide the click. | `pattern_full_feature_kappa_reference_masks_clicks` | manual / plan-level |
| Click / κ | The matched control for a parameter step is the reference model driven by the same motion; a static control makes a smoothed step read as a large false click. | `pattern_step_click_gate_needs_same_motion_control` | `plugins/O-Granulator/tests/render-harness/engine_gates_22b.h` (grep `same-motion`) |
| Click / κ | Prepare a sweep instance at the sweep's start value, or skip until it settles, because setting it at sample zero hides a step in the render head. | `pattern_sweep_gate_start_value_hides_a_step_in_the_render_head` | manual / plan-level |
| Click / κ | Gate zipper noise on the excess step at the automation instant over the neighbouring plateaus, since an absolute step limit depends on gain staging. | `pattern_zipper_gate_absolute_step_is_gain_staging_dependent` | manual / plan-level |
| Click / κ | Pair every smoothing sweep probe with a liveness probe, because a parameter wired to nothing has zero step and passes any bound. | `pattern_zipper_sweep_probe_needs_liveness_gate` | `plugins/O-Bitrot/tests/render-harness/main.cpp` (grep `CRUSH_RATE liveness`) |
| Click / κ | Probe a grain window's edge step on the window table itself, because a dense overlapped cloud hides any single grain's step. | `pattern_edge_step_probe_on_overlapped_cloud_is_blind` | manual / plan-level |

### Allocation / RT

| Gate type | Rule | Memory | Enforced by |
|---|---|---|---|
| Allocation / RT | Count allocation calls, not distinct buffer addresses, to prove a pool recycles, because the allocator tends to return a freed block at the same address. | `pattern_distinct_buffer_addresses_are_not_an_allocation_bound` | manual / plan-level |
| Allocation / RT | An audio-thread allocation gate on the libmalloc logger hook works, but stop the compiler folding the armed flag and expect JUCE's timer thread to allocate mid-block. | `pattern_malloc_logger_alloc_gate_two_traps` | `plugins/O-Bells/tests/render-harness/main.cpp` (grep `malloc_logger`) |
| Allocation / RT | A global operator-new counter misses JUCE's malloc-backed heap blocks and the first block's async message post, so warm up one block and pre-size MIDI buffers before counting. | `pattern_operator_new_counter_blind_to_heapblock_and_first_block_async_post` | `plugins/O-Strata/tests/render-harness/README.md` (grep `ensureSize`) |
| Allocation / RT | Gate a retire-and-reap race with a deleter that poisons and quarantines instead of freeing, since ASan hangs before main here and a reader of freed state then hits the clip. | `pattern_poison_quarantine_replaces_asan_for_uaf_gates` | `plugins/O-TextureForge/tests/scheduler-harness/reaper/reaper_stress.cpp` (grep `quarantine`) |
| Allocation / RT | A published table pointer that moved does not show that a voice renders from it, so assert on the audio as well. | `pattern_pointer_moved_is_not_audio_changed` | manual / plan-level |

### Block-size / host-shape

| Gate type | Rule | Memory | Enforced by |
|---|---|---|---|
| Block-size / host-shape | A block-quantised spawn timer that advances before rendering fires a block early, so an old-against-new onset identity gate holds only when the block equals the interval. | `pattern_block_timer_fires_one_block_early` | manual / plan-level |
| Block-size / host-shape | With the RNG pinned, a block-size null on a plugin built on the stock synth voice class still leaks through the output gain ramp and the default MIDI subdivision ([rt-stock-synthesiser](juce8-realtime-safety-traps.md#rt-stock-synthesiser)). | `pattern_blocksize_leaks_gain_ramp_and_synth_subdivision` | manual / plan-level |
| Block-size / host-shape | Render delay and grain engines at block sizes at and above the delay, because positions latched before the block's capture write break there and a fixed-block harness never sees it. | `pattern_grain_read_before_capture_write_blocksize` | manual / plan-level |
| Block-size / host-shape | Quantise the fractional read position before a bitwise block-size null across a mip ring delay read, or rare one-ulp differences fail it. | `pattern_mipring_delay_roundtrip_breaks_bitwise_null` | manual / plan-level |
| Block-size / host-shape | A multi-call pedalboard render without reset inserts a silent latency-flush hole at each call boundary, so place the boundaries in silence. | `pattern_pedalboard_multicall_inserts_latency_flush_hole` | manual / plan-level |
| Block-size / host-shape | Probe a clamped float ramp at more than one sample rate, since whether it lands exactly on its rail depends on that rate's rounding. | `pattern_clamped_float_ramp_rails_are_rate_dependent` | manual / plan-level |
| Block-size / host-shape | To edit plugin state through pedalboard's raw state, unwrap the outer VST3 XML envelope and its base64 chunk first; its size field leaves out the final NUL. | `pattern_pedalboard_vst3_raw_state_framing` | manual / plan-level |
| Block-size / host-shape | Compare decoded parameter values in a VST3 state round-trip gate, since the raw normalised value read back is the host's cached unsnapped value. | `pattern_vst3_raw_value_is_cached_unsnapped_host_value_gate_roundtrip_on_decoded` | manual / plan-level |
| Block-size / host-shape | A bug seen in Logic but not in the render harness or Standalone points at a stale cached host instance first ([host-au-cache](host-format-quirks.md#host-au-cache)). | `pattern_stale_host_instance_vs_offline_repro` | manual / plan-level |
| Block-size / host-shape | Check the installed VST3 from a second, independent host by running pedalboard in a throwaway uv environment, so nothing is installed into the repo or system Python. | `pattern_verify_installed_binary_with_pedalboard_via_uv` | `plugins/O-Freeze/tests/blocksize-null/gate.py` (grep `pedalboard`) |

The state round-trip row above gives the gate; the mechanisms behind preset and session state, with their own gates, are in [preset-state-migration](preset-state-migration.md): ValueTree XML type loss, unsigned 64-bit seeds above 2^63 that do not round-trip through `getLargeIntValue`, the stale `<CustomState>` child that only a two-reopen test catches (`plugins/O-Lyrica/tests/state-roundtrip/two_reopen.py`), and the factory bank sentinel. This map has no rows of its own for those three state traps.

### Determinism / goldens

| Gate type | Rule | Memory | Enforced by |
|---|---|---|---|
| Determinism / goldens | Set a digest scenario's parameters before prepare, because prepare runs its own solve at the defaults and a moved default shifts the anchor. | `pattern_digest_scenario_needs_params_set_before_prepare` | manual / plan-level |
| Determinism / goldens | A golden may be tracked only as its checksum; regenerate it with the reproduce script instead of trusting a stray wav lying in the tree. | `pattern_golden_tracked_as_checksum_only` | `plugins/O-Contrabass/tests/render-harness/reproduce-goldens.sh` (grep `.sha256`) |
| Determinism / goldens | Pin a nonzero start phase before any exact render comparison on O-Prism-family voices, whose zero setting seeds the phase from the object's address. | `pattern_random_start_phase_seeded_from_this_breaks_render_diff` | manual / plan-level |
| Determinism / goldens | When a release legitimately changes the default render, narrow the cross-version digest to untouched parameters and regenerate it from the old tree; never re-record it on the new build. | `pattern_reanchor_cross_version_digest_probe` | `plugins/O-Octagon/tests/render-harness/main.cpp` (grep `reanchor`) |
| Determinism / goldens | Keep sample-and-hold LFO routes out of deterministic rows on O-Prism-family patches, because that shape draws from a clock-seeded generator. | `pattern_sh_lfo_clock_seeded_random_breaks_harness_determinism` | manual / plan-level |
| Determinism / goldens | Seed each render job from a hash of the run seed and the job index, since one shared seed cancels per-note randomness between presets and distances read below self-noise. | `pattern_shared_seed_across_render_jobs_is_common_random_numbers` | manual / plan-level |
| Determinism / goldens | Write byte-compared harness dumps with an explicit LF line ending, because JUCE's file text writer defaults to CRLF. | `pattern_juce_replacewithtext_defaults_crlf` | manual / plan-level |

### Bench / timing

| Gate type | Rule | Memory | Enforced by |
|---|---|---|---|
| Bench / timing | Gate a comparative timing row on the ratio of the two paths with a duty-cycle witness, never on an absolute slack margin that changes with runner and load. | `pattern_absolute_slack_threshold_is_not_runner_portable` | `plugins/O-Strata/tests/render-harness/main.cpp` (grep `machine contended, duty`) |
| Bench / timing | Assert only the deterministic terms of a single-event latency and print its time, since a ratio of two single draws still flakes under bursty CI load. | `pattern_one_shot_latency_ratio_does_not_cancel_runner_load` | `plugins/O-Strata/tests/render-harness/main.cpp` (grep `HANG GUARD, not a budget`) |
| Bench / timing | Run WebView editor benches on an unlocked screen, because a locked one occludes the window and stalls animation frames and timers. | `pattern_locked_screen_throttles_wkwebview_bench` | manual / plan-level |
| Bench / timing | A real-time-paced bench must spin-wait at user-interactive priority, because a sleeping bench thread reads several times slower whenever the message thread idles. | `pattern_realtime_paced_bench_core_idle_artefact` | `plugins/O-ParametricEQ/tests/render-harness/main.cpp` (grep `QOS_CLASS_USER_INTERACTIVE`) |
| Bench / timing | Keep wall-clock timing out of a stability verdict, since ANDing it in makes the verdict change from run to run. | `pattern_wallclock_inside_a_stability_verdict` | manual / plan-level |

### UI static gates

| Gate type | Rule | Memory | Enforced by |
|---|---|---|---|
| UI static gates | Resolve every module entry in the served set against the repo root as well as the plugin root, and report an entry that resolves nowhere instead of dropping it. | `pattern_check_i18n_served_set_drops_cmake_source_dir_modules` | `scripts/check-i18n.js` (grep `CMAKE_SOURCE`) |
| UI static gates | Exclude the configure-copied modules folder from any grep gate over a plugin's Source tree, because those copies appear after the first configure, even at Stage 1. | `pattern_source_grep_gate_hits_configure_copied_module_js` | manual / plan-level |
| UI static gates | Recheck an identifier-whitelist gate when a new writer arrives, because a writer whose variable name is already listed passes unchecked. | `pattern_whitelist_gate_goes_vacuous_on_generic_receiver` | manual / plan-level |
| UI static gates | Read a repo-wide gate count in a shared checkout as working-tree state, not shipped state, since other sessions' uncommitted edits are counted too. | `pattern_repo_wide_gate_count_is_not_a_batch_verdict` | manual / plan-level |

### i18n lint / render

| Gate type | Rule | Memory | Enforced by |
|---|---|---|---|
| i18n lint / render | Append a new language-gate state at the end of the states file, because the label gate flips toggles after each state and never restores them. | `pattern_i18n_states_new_state_goes_last` | `scripts/check-ui-labels.js` (grep `i18n-states.json`) |
| i18n lint / render | Gate a translated label on its own growth, not on a new intersection, because a shorter caption recentres its row and can graze panels it used to clear. | `pattern_new_geometry_assertion_needs_growth_not_intersection` | `scripts/check-ui-labels.js` (grep `grew`) |
| i18n lint / render | Re-measure by hand any width-pinned control that carries its own translated text whenever that text changes, since the label gate's geometry diff skips label elements. | `pattern_ui_labels_gate_blind_to_width_pinned_data_i18n` | manual / plan-level |
| i18n lint / render | Prove the face that actually rendered through the DevTools platform-fonts query, because the computed font family is only the declared stack. | `pattern_declared_font_stack_is_not_the_resolved_face` | `plugins/O-Strata/tests/tools/cdp-font-probe.js` (grep `getPlatformFontsForNode`) |
| i18n lint / render | Build UI gate fixtures only from status combinations the C++ side can really produce, or a layout bug in a reachable state ships green. | `pattern_ui_fixture_state_must_be_producible_by_cpp` | manual / plan-level |

The i18n gates here and under [UI static gates](#ui-static-gates) name the check; what each French lint rule catches (T1 to T7, G1, C1, F1), how the glossary feeds it, the French width budgets and the label gate's blind spots are in [i18n-fr-localization](i18n-fr-localization.md).

### UI probes / headless capture

| Gate type | Rule | Memory | Enforced by |
|---|---|---|---|
| UI probes / headless capture | Key a per-node DOM census on the structural path, not a tag-and-class id, and report rows against ids, because same-shaped siblings collapse into one row. | `pattern_census_keyed_on_display_id_collapses_siblings` | manual / plan-level |
| UI probes / headless capture | A UI boot gate must read console warnings as well as errors, because a dangling tip binding may only warn. | `pattern_console_warn_gate_drops_the_only_runtime_signal` | `scripts/boot-all-uis.js` (grep `DEAD`) |
| UI probes / headless capture | Before any forced click, confirm with elementFromPoint that the intended target is what is painted there, or the gate passes with captions it never measured. | `pattern_forced_click_under_popover_silent_coverage_hole` | `plugins/O-Formant/tests/ui_tip_render_check.js` (grep `elementFromPoint`) |
| UI probes / headless capture | Give the generic UI stub real parameter ranges, through an overrides file or a parameter table, before a gate state clicks a control that writes a value. | `pattern_generic_ui_stub_seeds_neutral_ranges_gate_state_vacuous` | `scripts/ui-stub/generic-juce-stub.js` (grep `generic-overrides`) |
| UI probes / headless capture | In a headless capture, find scrollable boxes by comparing scroll height with client height, because macOS overlay scrollbars never paint in a still frame. | `pattern_headless_capture_never_paints_overlay_scrollbars` | manual / plan-level |
| UI probes / headless capture | A browser stub of a JUCE native function must reply through the backend emit path, since an outward event post never reaches local listeners. | `pattern_juce_webview_backend_stub_direction` | `scripts/ui-stub/generic-juce-stub.js` (grep `emitByBackend`) |
| UI probes / headless capture | Give non-knob readouts their own class, because the tooltip clamp gate counts every node carrying the knob readout class as a bound knob. | `pattern_knob_value_class_is_a_gate_census` | `plugins/O-ReverseDelay/tests/ui_tooltip_clamp_check.js` (grep `knob-value`) |
| UI probes / headless capture | Nudge a control by more than its readout's display resolution, or a working echo reports as a frozen readout. | `pattern_probe_step_below_readout_resolution` | manual / plan-level |
| UI probes / headless capture | Let a reset in a UI gate's preamble settle, and assert that it has, before the stimulus, so a late poll refresh cannot satisfy the check. | `pattern_quiesce_before_stimulus_in_async_ui_gates` | manual / plan-level |
| UI probes / headless capture | Prove a control is reachable with elementFromPoint, because comparing rectangles cannot see one control painted over another. | `pattern_rect_gate_cannot_see_paint_order` | `plugins/O-Bowed/tests/ui_tip_render_check.js` (grep `elementFromPoint`) |
| UI probes / headless capture | On O-Prism-family pages a tab added or removed shifts the rightmost tab under the open settings popover, so tab-walking probes click at a fixed offset inside the tab, never with force. | `pattern_removing_a_tab_moves_the_rightmost_tab_under_the_popover` | `plugins/O-Strata/tests/ui_tip_render_check.js` (grep `position: { x: 16`) |
| UI probes / headless capture | Drive a Standalone WebView UI without a human by window-id capture and in-process scripted clicks, tick the MIDI input yourself, and never bring the app forward while the machine is in use. | `pattern_standalone_hands_on_via_ax_scripting_and_window_capture` | manual / plan-level |
| UI probes / headless capture | Turn hover help on before a tooltip size probe, or it measures only the always-visible tips. | `pattern_tooltip_probe_help_layer_off_by_default` | `plugins/O-Lyrica/tests/i18n-states.json` (grep `hover help`) |
| UI probes / headless capture | A gate that claims positions must read rendered rectangles, because DOM parentage and attributes still pass with the element far off target. | `pattern_ui_gate_asserts_attributes_never_rendered_geometry` | manual / plan-level |

### Pluginval / CI

| Gate type | Rule | Memory | Enforced by |
|---|---|---|---|
| Pluginval / CI | Run Windows pluginval at strictness 10 before publishing, because its fuzzing finds output NaNs that local auval and the harnesses miss. | `pattern_ci_pluginval10_catches_latent_nan` | `.github/workflows/build-and-release.yml` (grep `--strictness-level 10`) |
| Pluginval / CI | Treat every tests folder as a console harness that no push or pull request builds; the only test workflow is dispatched by hand. | `project_no_unit_test_framework_ci_never_runs_tests` | `.github/workflows/ci-tests.yml` (grep `workflow_dispatch`) |
| Pluginval / CI | Feed one NaN into an envelope follower and check that it recovers, because a poisoned state persists for the instance's life while finiteness probes and pluginval still pass. | `pattern_envelope_follower_state_sticky_nan` | manual / plan-level |
| Pluginval / CI | After a failed multi-target ninja build, check every gate binary's timestamp, since the targets after the failure keep old binaries that print stale passes. | `pattern_ninja_multi_target_stops_at_first_failure_stale_gates` | manual / plan-level |

### Gate meta

| Gate type | Rule | Memory | Enforced by |
|---|---|---|---|
| Gate meta | Before blaming the DSP for a gate that fails by design, check algebraically that the contracted law can meet the criterion at all. | `pattern_acceptance_criterion_unsatisfiable_under_contracted_law` | manual / plan-level |
| Gate meta | Look for a generator script and the binary-data target before calling a file's provenance unknown or its presence in a shipped binary proven. | `pattern_check_for_generator_before_declaring_provenance_unknown` | manual / plan-level |
| Gate meta | Never test an ignore rule with git check-ignore on a tracked file; it answers "not ignored" until the file leaves the index. | `pattern_check_ignore_is_index_aware` | manual / plan-level |
| Gate meta | Read a criterion's negative-control clause for direction, since a clause written backwards passes only against the defect it meant to exclude. | `pattern_criterion_discriminator_states_outcome_backwards` | manual / plan-level |
| Gate meta | Gate against the clamp target itself, because downstream guards make one upstream defect look different per plugin and a finite-or-sane check lets it through. | `pattern_downstream_guard_masks_defect_gate_the_clamp_target` | manual / plan-level |
| Gate meta | Keep each criterion's evidence line above the next heading, or the tick reads as unevidenced and the stray line credits a different requirement. | `pattern_evidence_line_orphaned_past_next_heading` | manual / plan-level |
| Gate meta | Write a gate for the whole defect class a review finding belongs to, not only the instance it names, or it stays green over the survivors. | `pattern_gate_inherits_the_review_findings_scope` | manual / plan-level |
| Gate meta | When fixing an unrelated bug turns a green gate red, treat the red as a probe defect, not a regression. | `pattern_gate_passes_because_of_a_different_bug` | manual / plan-level |
| Gate meta | Check that a behavioural gate's stimulus crosses the effect's threshold; below it the gate cannot tell right from wrong. | `pattern_gate_stimulus_below_threshold_is_vacuous` | manual / plan-level |
| Gate meta | Trust a new check's zero only once a known-positive fixture or an independent count has made it report a finding. | `pattern_new_lint_zero_must_agree_with_independent_scan` | `.claude/scripts/check-research-corpus.sh` (grep `cite-bad.md`) |
| Gate meta | Revert the fix and rerun a new probe; one that passes both with and without the fix is decoration. | `pattern_probe_must_target_the_branch_the_fix_changed` | manual / plan-level |
| Gate meta | After a promote step, confirm the recorded checksum belongs to the file it produced rather than the one it replaced. | `pattern_promotion_checksum_pins_replaced_file` | manual / plan-level |
| Gate meta | At verify, rerun the gate command exactly as the plan or evidence file spells it, since a transcribed command often fails to execute. | `pattern_recorded_gate_command_not_executable_as_spelled` | manual / plan-level |
| Gate meta | Classify each hit of a pre-delete reference grep, prove a generator only writes, and remember a basename grep misses same-folder glob users. | `pattern_reference_grep_generator_hit_is_not_a_consumer` | manual / plan-level |
| Gate meta | Measure the rendered artifact before applying a review's fix, because recomputing from the rules repeats the error under review. | `pattern_review_recomputes_instead_of_measuring` | manual / plan-level |
| Gate meta | Derive harness and stub fixtures from the plugin's own constants, because a mirrored copy drifts and keeps passing on stale data. | `pattern_test_fixture_mirrors_drift_silently` | manual / plan-level |
| Gate meta | Delete a safety clip and rerun its probe; if it still passes, the clip's input could never overflow and the probe proves nothing. | `pattern_unreachable_clip_and_its_decorative_probe` | manual / plan-level |

## Enforcers

Repo-level enforcers, what each checks, and where it runs. Workflow steps are not restated; open the file and search for the token.

- `scripts/check-i18n.js` (grep `CMAKE_SOURCE`): repo-wide i18n consistency and canon drift across the plugins' UI trees, including the served module set. CI runs it on every push to main in `.github/workflows/ui-static-gates.yml` (grep `node scripts/check-i18n.js`).
- `scripts/i18n-fr-lint.js` (grep `out.push('T4')`): French typography, glossary, casing and forbidden-word lint over each plugin's French table. Same workflow (grep `node scripts/i18n-fr-lint.js`).
- `scripts/i18n-zh-lint.js` (grep `Z5`): the Simplified Chinese counterpart. Same workflow (grep `node scripts/i18n-zh-lint.js`).
- `scripts/check-ui-canon.js` (grep `REPORT-ONLY`): UI component and module-copy drift report. Same workflow, report-only, so it never fails the job (grep `continue-on-error: true`).
- `scripts/check-ui-labels.js` (grep `i18n-states.json`): the every-language label render gate, a geometry diff against English at a fixed frame, driven by each plugin's own language list. It needs a browser, so CI does not run it; usage and the mutation table are in `scripts/check-ui-labels-README.md` (grep `knob-MIX`).
- `scripts/boot-all-uis.js` (grep `DEAD`): boots every plugin UI headless and reports late or dead tip bindings. Run by hand.
- `scripts/ui-stub/generic-juce-stub.js` (grep `emitByBackend`): the browser stand-in for the JUCE native bridge that the UI gates load. Run by hand through the gates.
- `scripts/check-juce-overrides.sh` (grep `WHAT THIS GATE CLAIMS`): proves each vendored JUCE override was cut from the pinned upstream file. CI runs it in `.github/workflows/ci-tests.yml` (grep `Verify JUCE overrides provenance`).
- `scripts/verify-suite-battery.sh` (grep `strictness 8`): post-JUCE-bump sweep over the whole suite (fresh install, AU link gate, pluginval at strictness 8). Run by hand after a pin bump.
- `.github/workflows/build-and-release.yml` (grep `Validate with pluginval (strictness 10)`): release CI; the Windows job runs pluginval at strictness 10 on the built VST3.
- `.github/workflows/ci-tests.yml` (grep `Run render harness (--gate all)`): builds the test targets and runs the geometry probes and render-harness gates for one chosen plugin, on manual dispatch only.
- `.claude/scripts/check-research-corpus.sh` (grep `cite-bad.md`): the research corpus gate. Its lint fixtures include known-bad documents that must each raise their named finding, and `--self-test` proves every check can fail. Run by hand and by the research phases.

Plugin-level enforcers (render harnesses, null gates, tip and clamp checks under `plugins/<Name>/tests/`) are named in the rows that use them. They run by hand or from a plan's verify step.

## Gaps

- Most rows are `manual / plan-level`: render measurement, click scoring, determinism and gate-meta rules live in how a harness or criterion is written, so nothing stops a new plan from repeating the trap. Check this map when writing a gate.
- No push or pull-request workflow builds or runs a test target; the render harnesses and geometry probes run in CI only on a manual dispatch, and the release pluginval runs only on a tag or a validate-only dispatch (memory: `project_no_unit_test_framework_ci_never_runs_tests`). The CI side of this gap is mapped in [ci-signing-notarization](ci-signing-notarization.md).
- The label render gate, the UI boot gate and every per-plugin tip, clamp and binding probe need a browser and run only by hand.
- Allocation gates exist per plugin, not as a suite gate, and each carries the counter blind spots listed under [Allocation / RT](#allocation--rt).
- Benches and timing rows cannot be trusted on a locked screen or a contended runner; no workflow checks either condition.
