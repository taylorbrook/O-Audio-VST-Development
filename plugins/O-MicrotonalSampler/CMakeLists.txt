cmake_minimum_required(VERSION 3.15)

include(${CMAKE_SOURCE_DIR}/modules/cmake/OuariconModules.cmake)

# O-MicrotonalSampler - Microtonal Sample Engine (varispeed retune via VST3 NE)
# Stage 1 (Foundation): silent shell. APVTS + headless TuningEngine + NE drain
# + sample-map shared_ptr surface + SampleLoader skeleton. First audio: Phase 2.1.
juce_add_plugin(O-MicrotonalSampler
    COMPANY_NAME "${OUARICON_COMPANY_NAME}"
    PLUGIN_MANUFACTURER_CODE ${OUARICON_MANUFACTURER_CODE}
    PLUGIN_CODE OMtS
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "O-MicrotonalSampler${OUARICON_DEV_SUFFIX}"
    # NOTE: must be `VERSION` (not `PLUGIN_VERSION`). The latter is silently
    # ignored by juce_add_plugin and the build falls back to PROJECT_VERSION
    # (=1.0.0 from the root CMakeLists), so the About tab and bundle plist
    # would always show v1.0.0. Keep this token as `VERSION` to wire bumps
    # through to JucePlugin_VersionString → getPluginVersion → About tab.
    VERSION "1.30.0"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    NEEDS_WEB_BROWSER TRUE
    NEEDS_WEBVIEW2 TRUE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
)

# Source files
target_sources(O-MicrotonalSampler
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/CappedSynthesiser.h
        Source/MicrotonalSamplerSound.h
        Source/MicrotonalSamplerVoice.h
        Source/MicrotonalSamplerVoice.cpp
        Source/SampleMap.h
        Source/SincReader.h
        Source/VoiceDsp.h
        Source/SampleLoader.h
        Source/SampleLoader.cpp
        Source/FilenameParser.h
        Source/FilenameParser.cpp
        # v1.0.3: drag-drop is now handled at the JS layer (sampler-app.js
        # bindWebViewFileDrop) and forwarded to the C++ filesDropped router
        # via the handleWebViewFileDrop native function. The v1.0.1 helper
        # (-unregisterDraggedTypes) and v1.0.2 NSView overlay both failed —
        # see CHANGELOG.md and Source/PluginEditor.cpp top-of-file note.
        # v1.13.0 (ARCH-02): the macOS WKWebView content-streaming pattern
        # (4 dropSession* native fns + DropSessionGuard validators + reaper)
        # has been promoted to the shared modules/core/webview-drop-streaming
        # module. Wired below via ouaricon_add_module().
        # Tuning module files (referenced from shared module)
        ${CMAKE_SOURCE_DIR}/modules/tuning/scala-tuning-engine/cpp/TuningEngine.cpp
        ${CMAKE_SOURCE_DIR}/modules/tuning/scala-tuning-engine/cpp/ScaleGenerator.cpp
        ${CMAKE_SOURCE_DIR}/modules/tuning/scala-tuning-engine/cpp/EmbeddedTunings.cpp
        ${CMAKE_SOURCE_DIR}/modules/tuning/scala-tuning-engine/cpp/TuningExporter.cpp
)

# VST3 Note Expression microtonal support (Dorico) — D-5: ouaricon_add_module ONLY
ouaricon_add_module(O-MicrotonalSampler note-expression)

# v1.13.0 (ARCH-02): WKWebView drag-drop content-streaming pattern.
# Provides Ouaricon::WebViewDropStreaming::SessionManager (header-only) +
# the 4 dropSession* native function handlers + DropSessionGuard
# validators (path-traversal / parent-chain symlink / size caps).
# JS half (webview-drop-streaming.js) is added to the binary data block
# below — OuariconModules.cmake's JS-copy step targets Source/ui/public/
# which this plugin doesn't use.
ouaricon_add_module(O-MicrotonalSampler webview-drop-streaming)

# Include paths
target_include_directories(O-MicrotonalSampler
    PRIVATE
        Source
        ${CMAKE_SOURCE_DIR}/modules/tuning/scala-tuning-engine/cpp
)

# Phase 3.1: WebView UI binary resources (carried verbatim from O-Bells +
# new sampler-shell shell). Served by the WebBrowserComponent's resource
# provider via explicit URL→BinaryData equality mapping (memory pattern).
juce_add_binary_data(O-MicrotonalSampler_UIResources
    SOURCES
        Resources/ui/index.html
        Resources/ui/css/sampler-shell.css
        Resources/ui/css/tuning-panel.css
        Resources/ui/js/sampler-app.js
        Resources/ui/js/tuning-panel.js
        # v1.24.0: the i18n table. FOUR PLACES, ONE COMMIT — this line, the
        # file on disk, a getResource() branch in PluginEditor.cpp, and the
        # import at the top of sampler-app.js. Miss one and the page 404s at
        # runtime and presents as a dead panel with no other symptom
        # (check-i18n assertion 8). It joins the EXISTING
        # O-MicrotonalSampler_UIResources SOURCES list: a second
        # juce_add_binary_data target would collide on the default BinaryData
        # namespace (critical_dual_binary_data_namespace_collision).
        Resources/ui/js/i18n.js
        Resources/ui/js/juce/index.js
        Resources/ui/js/juce/check_native_interop.js
        # v1.13.0: shared webview-drop-streaming module JS, served by
        # PluginEditor::getResource at /js/modules/webview-drop-streaming.js
        # so the import in sampler-app.js (./modules/webview-drop-streaming.js)
        # resolves through the WebView resource provider. Symbol generated
        # by juce_add_binary_data: BinaryData::webviewdropstreaming_js.
        ${CMAKE_SOURCE_DIR}/modules/core/webview-drop-streaming/js/webview-drop-streaming.js
        # v1.10.0: Naturalist aesthetic — antique anatomical engraving overlay
        Resources/ui/images/brains.png
        # v1.11.0: paper textures — page (paper1) and card (paper2) backgrounds
        Resources/ui/images/paper1.jpg
        Resources/ui/images/paper2.jpg
        # v1.28.0 (R5): the shared EB Garamond face, embedded straight from the
        # module and served by the matching getResource branches
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/css/eb-garamond.css
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Regular.woff2
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Italic.woff2
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Bold.woff2
        # v1.29.5: the shared fluted dial stylesheet (modules/ui/fluted-dial); symbol fluteddial_css
        ${CMAKE_SOURCE_DIR}/modules/ui/fluted-dial/css/fluted-dial.css
)

# Required JUCE modules
target_link_libraries(O-MicrotonalSampler
    PRIVATE
        O-MicrotonalSampler_UIResources
        juce::juce_audio_basics
        juce::juce_audio_devices
        juce::juce_audio_formats
        juce::juce_audio_plugin_client
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_core
        juce::juce_data_structures
        juce::juce_dsp
        juce::juce_events
        juce::juce_graphics
        juce::juce_gui_basics
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# Generate JuceHeader.h (JUCE 8 requirement - MUST come after target_link_libraries)
juce_generate_juce_header(O-MicrotonalSampler)

# Compile definitions
target_compile_definitions(O-MicrotonalSampler
    PUBLIC
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_WEB_BROWSER=1
        JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
        JUCE_USE_CURL=0
)

# Phase 2.1 in-memory test fixture toggle.
# ON: PluginProcessor::prepareToPlay builds an 88-note sine-burst SampleMap so
# the voice DSP can be exercised before Phase 2.2 wires the real loader.
# Phase 2.2 flipped this OFF (real folder load via SampleLoader supersedes the
# fixture); the macro-gated code remains in source as a regression safety net.
option(OMTS_PHASE_2_1_TEST_FIXTURE
    "Enable Phase 2.1 in-memory sine-burst SampleMap for early audio testing" OFF)
if(OMTS_PHASE_2_1_TEST_FIXTURE)
    target_compile_definitions(O-MicrotonalSampler PRIVATE
        O_MICROTONAL_SAMPLER_PHASE_2_1_TEST_FIXTURE=1)
endif()

# v1.30.0 — band-limited read check (replaces the Phase 2.1 placeholder).
#     ninja O-MicrotonalSampler_AliasingCheck
# Exit code = number of failed checks.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Source/tests/aliasing_check.cpp")
    add_executable(O-MicrotonalSampler_AliasingCheck EXCLUDE_FROM_ALL
        Source/tests/aliasing_check.cpp)
    target_link_libraries(O-MicrotonalSampler_AliasingCheck PRIVATE
        juce::juce_audio_basics
        juce::juce_audio_formats
        juce::juce_core
        juce::juce_dsp
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
    target_compile_definitions(O-MicrotonalSampler_AliasingCheck PRIVATE
        JUCE_STANDALONE_APPLICATION=1
        JUCE_USE_CURL=0)
endif()

# v1.23.2 — voice-DSP RT-safety + loop-crossfade regression (REVIEW W9/W11).
# Drives the REAL VoiceDsp.h helpers (extracted from MicrotonalSamplerVoice.cpp):
#   * readVariantWithLoop — continuous crossfade phase reaches full incoming
#     weight at the wrap (no per-cycle click); the old 7/8-capped LUT did not.
#   * wrapLoopPosition — finite-safe (a non-finite pos no longer spins forever).
#   * computePlayRateForVariant — hostSR==0 divisor guard (no +Inf playRate).
#     ninja O-MicrotonalSampler_LoopCrossfadeCheck
# Exit code = number of failed assertions.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Source/tests/loop_crossfade_check.cpp")
    add_executable(O-MicrotonalSampler_LoopCrossfadeCheck EXCLUDE_FROM_ALL
        Source/tests/loop_crossfade_check.cpp)
    target_link_libraries(O-MicrotonalSampler_LoopCrossfadeCheck PRIVATE
        juce::juce_audio_basics
        juce::juce_core
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
    target_include_directories(O-MicrotonalSampler_LoopCrossfadeCheck PRIVATE
        Source)
    target_compile_definitions(O-MicrotonalSampler_LoopCrossfadeCheck PRIVATE
        JUCE_STANDALONE_APPLICATION=1
        JUCE_USE_CURL=0)
endif()

# v1.9.0 — round-robin merge unit tests (covers applyMergeRrCell helper used
# by LoadMode::MergeRR and the per-cell single-file merge path). Standalone
# executable, EXCLUDE_FROM_ALL. Build with:
#     ninja O-MicrotonalSampler_MergeRrCheck
# Returns exit code = number of failed assertions.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Source/tests/merge_rr_check.cpp")
    add_executable(O-MicrotonalSampler_MergeRrCheck EXCLUDE_FROM_ALL
        Source/tests/merge_rr_check.cpp)
    target_link_libraries(O-MicrotonalSampler_MergeRrCheck PRIVATE
        juce::juce_audio_basics
        juce::juce_audio_formats
        juce::juce_core
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
    target_compile_definitions(O-MicrotonalSampler_MergeRrCheck PRIVATE
        JUCE_STANDALONE_APPLICATION=1
        JUCE_USE_CURL=0)
endif()

# v1.11.2 — drag-drop streaming security regression tests. Covers the
# dropSessionAddFile path-traversal guard (REVIEW CR-02) and the per-file
# (256 MB) / per-session (4 GB) size caps (REVIEW CR-03). Standalone
# executable, EXCLUDE_FROM_ALL. Build with:
#     ninja O-MicrotonalSampler_DropSessionGuardCheck
# Returns exit code = number of failed assertions.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Source/tests/drop_session_guard_check.cpp")
    add_executable(O-MicrotonalSampler_DropSessionGuardCheck EXCLUDE_FROM_ALL
        Source/tests/drop_session_guard_check.cpp)
    target_link_libraries(O-MicrotonalSampler_DropSessionGuardCheck PRIVATE
        juce::juce_core
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
    target_include_directories(O-MicrotonalSampler_DropSessionGuardCheck PRIVATE
        Source
        # v1.13.0: DropSessionGuard.h moved to the shared module.
        ${CMAKE_SOURCE_DIR}/modules/core/webview-drop-streaming/cpp)
    target_compile_definitions(O-MicrotonalSampler_DropSessionGuardCheck PRIVATE
        JUCE_STANDALONE_APPLICATION=1
        JUCE_USE_CURL=0)
endif()

# v1.14.0 — Playing techniques regression tests.
# Three EXCLUDE_FROM_ALL standalone executables that exercise:
#   * FilenameParser technique-token recognition (substring rejection,
#     case-insensitivity, coexistence with note/velocity/RR).
#   * SampleMap::findCell triplet keying + technique=0 fallback.
#   * State-migration contract — v1.13.0 sessions decode cleanly,
#     curated default vocab seeded by the processor ctor survives.
#
# Build all three:
#     ninja O-MicrotonalSampler_TechniqueParseCheck \
#           O-MicrotonalSampler_FindCellTripletCheck \
#           O-MicrotonalSampler_StateMigrationCheck
# Each returns exit code = number of failed assertions.

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Source/tests/technique_parse_check.cpp")
    add_executable(O-MicrotonalSampler_TechniqueParseCheck EXCLUDE_FROM_ALL
        Source/tests/technique_parse_check.cpp
        Source/FilenameParser.cpp)
    target_link_libraries(O-MicrotonalSampler_TechniqueParseCheck PRIVATE
        juce::juce_core
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
    target_include_directories(O-MicrotonalSampler_TechniqueParseCheck PRIVATE
        Source)
    target_compile_definitions(O-MicrotonalSampler_TechniqueParseCheck PRIVATE
        JUCE_STANDALONE_APPLICATION=1
        JUCE_USE_CURL=0)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Source/tests/find_cell_triplet_check.cpp")
    add_executable(O-MicrotonalSampler_FindCellTripletCheck EXCLUDE_FROM_ALL
        Source/tests/find_cell_triplet_check.cpp)
    target_link_libraries(O-MicrotonalSampler_FindCellTripletCheck PRIVATE
        juce::juce_audio_basics
        juce::juce_audio_formats
        juce::juce_core
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
    target_compile_definitions(O-MicrotonalSampler_FindCellTripletCheck PRIVATE
        JUCE_STANDALONE_APPLICATION=1
        JUCE_USE_CURL=0)
endif()

# v1.23.0 — per-technique / per-(technique,layer) loudness trim math.
# Pins TrimTable::gainFor (additive dB combine + unity defaults + range guard)
# that the voice folds into its layer weights / DynLayer gains.
#     ninja O-MicrotonalSampler_TrimGainCheck
# Exit code = number of failed assertions.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Source/tests/trim_gain_check.cpp")
    add_executable(O-MicrotonalSampler_TrimGainCheck EXCLUDE_FROM_ALL
        Source/tests/trim_gain_check.cpp)
    target_link_libraries(O-MicrotonalSampler_TrimGainCheck PRIVATE
        juce::juce_audio_basics
        juce::juce_core
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
    target_compile_definitions(O-MicrotonalSampler_TrimGainCheck PRIVATE
        JUCE_STANDALONE_APPLICATION=1
        JUCE_USE_CURL=0)
endif()

# v1.23.1 — embedded-audio technique round-trip regression (review C2 / CR-01).
# Pins the (midi, layer, technique) cell-key contract through the embedded-tree
# serializer so an embedded library on a non-zero technique slot no longer
# collapses onto technique 0 on project reopen. Drives the real SampleMap
# findCell key logic; case 3 reproduces the pre-v1.23.1 collision.
#     ninja O-MicrotonalSampler_EmbeddedTechniqueCheck
# Exit code = number of failed assertions.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Source/tests/embedded_technique_check.cpp")
    add_executable(O-MicrotonalSampler_EmbeddedTechniqueCheck EXCLUDE_FROM_ALL
        Source/tests/embedded_technique_check.cpp)
    target_link_libraries(O-MicrotonalSampler_EmbeddedTechniqueCheck PRIVATE
        juce::juce_audio_basics
        juce::juce_audio_formats
        juce::juce_core
        juce::juce_data_structures
        juce::juce_events
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
    target_include_directories(O-MicrotonalSampler_EmbeddedTechniqueCheck PRIVATE
        Source)
    target_compile_definitions(O-MicrotonalSampler_EmbeddedTechniqueCheck PRIVATE
        JUCE_STANDALONE_APPLICATION=1
        JUCE_USE_CURL=0)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Source/tests/state_migration_check.cpp")
    add_executable(O-MicrotonalSampler_StateMigrationCheck EXCLUDE_FROM_ALL
        Source/tests/state_migration_check.cpp)
    target_link_libraries(O-MicrotonalSampler_StateMigrationCheck PRIVATE
        juce::juce_audio_basics
        juce::juce_audio_formats
        juce::juce_core
        juce::juce_data_structures
        juce::juce_events
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
    target_compile_definitions(O-MicrotonalSampler_StateMigrationCheck PRIVATE
        JUCE_STANDALONE_APPLICATION=1
        JUCE_USE_CURL=0)
endif()

# v1.23.4 (WR-02) — preset-restore determinism. Models the fixed
# reset-before-apply order for technique names + CC/PC tables and pins the
# no-bleed contract (final state depends only on the loaded tree). Build:
#     ninja O-MicrotonalSampler_PresetDeterminismCheck
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Source/tests/preset_determinism_check.cpp")
    add_executable(O-MicrotonalSampler_PresetDeterminismCheck EXCLUDE_FROM_ALL
        Source/tests/preset_determinism_check.cpp)
    target_link_libraries(O-MicrotonalSampler_PresetDeterminismCheck PRIVATE
        juce::juce_core
        juce::juce_data_structures
        juce::juce_events
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
    target_include_directories(O-MicrotonalSampler_PresetDeterminismCheck PRIVATE
        Source)
    target_compile_definitions(O-MicrotonalSampler_PresetDeterminismCheck PRIVATE
        JUCE_STANDALONE_APPLICATION=1
        JUCE_USE_CURL=0)
endif()

# v1.15.0 — CC + PC trigger routing + dynamics-mapping sanity tests.
# Two EXCLUDE_FROM_ALL standalone executables that exercise:
#   * resolveCcTechnique / resolvePcTechnique / resolveTriggerPrecedence
#     (the pure-data layer behind PluginProcessor::processBlock's
#     KS > CC > PC > history routing).
#   * Velocity-to-layer bucketing — pins the formula documented in
#     docs/dynamics-mapping.md against future refactors.
#
# Build all four (v1.14.0 + v1.15.0):
#     ninja O-MicrotonalSampler_TechniqueParseCheck \
#           O-MicrotonalSampler_FindCellTripletCheck \
#           O-MicrotonalSampler_StateMigrationCheck \
#           O-MicrotonalSampler_CcPcTriggerCheck \
#           O-MicrotonalSampler_DynamicsLayerCheck
# Each returns exit code = number of failed assertions.

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Source/tests/cc_pc_trigger_check.cpp")
    add_executable(O-MicrotonalSampler_CcPcTriggerCheck EXCLUDE_FROM_ALL
        Source/tests/cc_pc_trigger_check.cpp)
    target_link_libraries(O-MicrotonalSampler_CcPcTriggerCheck PRIVATE
        juce::juce_core
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
    target_include_directories(O-MicrotonalSampler_CcPcTriggerCheck PRIVATE
        Source)
    target_compile_definitions(O-MicrotonalSampler_CcPcTriggerCheck PRIVATE
        JUCE_STANDALONE_APPLICATION=1
        JUCE_USE_CURL=0)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Source/tests/dynamics_layer_check.cpp")
    add_executable(O-MicrotonalSampler_DynamicsLayerCheck EXCLUDE_FROM_ALL
        Source/tests/dynamics_layer_check.cpp)
    target_link_libraries(O-MicrotonalSampler_DynamicsLayerCheck PRIVATE
        juce::juce_audio_basics
        juce::juce_audio_formats
        juce::juce_core
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
    target_compile_definitions(O-MicrotonalSampler_DynamicsLayerCheck PRIVATE
        JUCE_STANDALONE_APPLICATION=1
        JUCE_USE_CURL=0)
endif()

# v1.23.3 — keyswitch-default regression (review WR-03 / IN-03 / IN-04).
# Guards the opt-in ks_enabled=false default, the 0..7 default range, and the
# canonical Dorico-aligned technique vocabulary — all sourced from
# TechniqueDefaults.h. Pure-data, juce_core only.
#     ninja O-MicrotonalSampler_KsDefaultCheck
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Source/tests/ks_default_check.cpp")
    add_executable(O-MicrotonalSampler_KsDefaultCheck EXCLUDE_FROM_ALL
        Source/tests/ks_default_check.cpp)
    target_link_libraries(O-MicrotonalSampler_KsDefaultCheck PRIVATE
        juce::juce_core
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
    target_include_directories(O-MicrotonalSampler_KsDefaultCheck PRIVATE
        Source)
    target_compile_definitions(O-MicrotonalSampler_KsDefaultCheck PRIVATE
        JUCE_STANDALONE_APPLICATION=1
        JUCE_USE_CURL=0)
endif()

# v1.23.5 — WebView editor-bridge hardening (review IN-02 / IN-03).
# Pins oms::hitTestDrop (DropRouting.h) — the pure XY→zone routing extracted
# from PluginEditor::filesDropped — so the cell-vs-folder-zone priority and the
# empty-zone stale-rect guard cannot silently regress. Console-only; the W12
# SafePointer lifetime fix and W13 save-result propagation are gated by
# build + auval + pluginval editor open/close cycles.
#     ninja O-MicrotonalSampler_DropRoutingCheck
# Exit code = number of failed assertions.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Source/tests/drop_routing_check.cpp")
    add_executable(O-MicrotonalSampler_DropRoutingCheck EXCLUDE_FROM_ALL
        Source/tests/drop_routing_check.cpp)
    target_link_libraries(O-MicrotonalSampler_DropRoutingCheck PRIVATE
        juce::juce_core
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
    target_include_directories(O-MicrotonalSampler_DropRoutingCheck PRIVATE
        Source)
    target_compile_definitions(O-MicrotonalSampler_DropRoutingCheck PRIVATE
        JUCE_STANDALONE_APPLICATION=1
        JUCE_USE_CURL=0)
endif()

# v1.23.6 — loader/parser robustness (review REVIEW-loading-parsing.md).
# Pins the pure helpers extracted to LoaderSupport.h (WR-02 header-length
# ceiling, WR-03/IN-05 resample output length, IN-02 RR-group ambiguity) plus
# the FilenameParser fixes (WR-04 split-form note-token exclusion, IN-03
# pre-note single-letter dynamics gate). Compiles FilenameParser.cpp for the
# parser cases. The WR-01 per-file try/catch and CR-01 cooperative cancellation
# are integration-level (real/corrupt reader) — gated by build + auval + pluginval.
#     ninja O-MicrotonalSampler_LoaderRobustnessCheck
# Exit code = number of failed assertions.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Source/tests/loader_robustness_check.cpp")
    add_executable(O-MicrotonalSampler_LoaderRobustnessCheck EXCLUDE_FROM_ALL
        Source/tests/loader_robustness_check.cpp
        Source/FilenameParser.cpp)
    target_link_libraries(O-MicrotonalSampler_LoaderRobustnessCheck PRIVATE
        juce::juce_core
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
    target_include_directories(O-MicrotonalSampler_LoaderRobustnessCheck PRIVATE
        Source)
    target_compile_definitions(O-MicrotonalSampler_LoaderRobustnessCheck PRIVATE
        JUCE_STANDALONE_APPLICATION=1
        JUCE_USE_CURL=0)
endif()

# v1.28.3 — voice-steal RT gate (alloc-free CappedSynthesiser::findVoiceToSteal).
# Drives the real CappedSynthesiser with deterministic stub voices at cap 16
# and cap 6: 0 allocations (stock-steal control must allocate), ported pick ==
# stock JUCE pick on every steal, output bit-identical. macOS (malloc_logger).
#     ninja O-MicrotonalSampler_RtGate
if(APPLE AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/rt-gate/main.cpp")
    add_executable(O-MicrotonalSampler_RtGate EXCLUDE_FROM_ALL
        tests/rt-gate/main.cpp)
    target_link_libraries(O-MicrotonalSampler_RtGate PRIVATE
        juce::juce_audio_basics
        juce::juce_core
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
    target_include_directories(O-MicrotonalSampler_RtGate PRIVATE
        Source)
    target_compile_definitions(O-MicrotonalSampler_RtGate PRIVATE
        JUCE_STANDALONE_APPLICATION=1
        JUCE_USE_CURL=0)
endif()

# Test targets — off by default, enable with -DOUARICON_BUILD_TESTS=ON.
# Suite-wide cache option (same name as the other plugins' gates, deliberately).
option(OUARICON_BUILD_TESTS "Build O-MicrotonalSampler test targets" OFF)

if(OUARICON_BUILD_TESTS)
    # Runtime parameter inventory (scripts/param-dump). A regex over
    # createParameterLayout() is not authoritative: IDs can be concatenated and
    # parameters can come from a factory lambda. Only a walk of
    # AudioProcessor::getParameters() on a constructed processor sees the real set.
    include(${CMAKE_SOURCE_DIR}/scripts/param-dump/ParamDump.cmake)
    ouaricon_add_param_dump(O-MicrotonalSampler ${CMAKE_CURRENT_SOURCE_DIR}/Source)

    # v1.29.0 — single-cell persistence gate. The real processor on its own
    # message loop: folder load + picker / drop / merge cell overrides, save,
    # restore into fresh instances (session blob + .omspreset), cell map and
    # audio bit-identical; pre-1.29 + legacy states restore unchanged; missing
    # picker file → kind="file" prompt → relocate. Exit code = failures.
    #     ninja O-MicrotonalSampler-state-roundtrip
    ouaricon_add_processor_console(O-MicrotonalSampler ${CMAKE_CURRENT_SOURCE_DIR}/Source
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/state-roundtrip/main.cpp state-roundtrip)
    target_compile_definitions(O-MicrotonalSampler-state-roundtrip PRIVATE
        O_MTS_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/4-layer"
        JUCE_MODAL_LOOPS_PERMITTED=1)   # runDispatchLoopUntil — main() pumps the loop

    # v1.30.0 — playback-engine gate: loop seam, Polyphony, voice-steal tail,
    # anti-aliasing (transposition + load), map publish race, unchanged-render
    # hashes. Exit code = failures.
    #     ninja O-MicrotonalSampler-engine-gate
    ouaricon_add_processor_console(O-MicrotonalSampler ${CMAKE_CURRENT_SOURCE_DIR}/Source
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/engine-gate/main.cpp engine-gate)
    target_compile_definitions(O-MicrotonalSampler-engine-gate PRIVATE
        JUCE_MODAL_LOOPS_PERMITTED=1)
endif()
