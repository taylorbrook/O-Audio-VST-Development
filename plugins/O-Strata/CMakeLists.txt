cmake_minimum_required(VERSION 3.15)

include(${CMAKE_SOURCE_DIR}/modules/cmake/OuariconModules.cmake)

# Plugin formats: VST3, AU, Standalone
juce_add_plugin(O-Strata
    COMPANY_NAME "${OUARICON_COMPANY_NAME}"
    PLUGIN_MANUFACTURER_CODE ${OUARICON_MANUFACTURER_CODE}
    PLUGIN_CODE OuSt
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "O-Strata${OUARICON_DEV_SUFFIX}"
    VERSION 1.2.0
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    NEEDS_WEB_BROWSER TRUE
    NEEDS_WEBVIEW2 TRUE
)

# Source files
target_sources(O-Strata
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/FactoryPresets.cpp
        Source/StrataVoice.cpp
        Source/TuningEngine.cpp
        Source/ScaleGenerator.cpp
        Source/EmbeddedTunings.cpp
        Source/TuningExporter.cpp
        Source/TerrainViewFeed.cpp
        Source/dsp/TerrainOscillator.cpp
        Source/dsp/ChebyshevProjector.cpp
        Source/dsp/TerrainScheduler.cpp
        Source/dsp/TerrainImage.cpp
        Source/dsp/SubOscillator.cpp
        Source/dsp/NoiseGenerator.cpp
        Source/dsp/SVFFilter.cpp
        Source/dsp/DistortionProcessor.cpp
        Source/dsp/DelayProcessor.cpp
        Source/dsp/ReverbProcessor.cpp
        Source/dsp/EQProcessor.cpp
        Source/dsp/EnsembleChorus.cpp
        Source/dsp/LFO.cpp
        Source/dsp/ModulationMatrix.cpp
)

# Include paths
target_include_directories(O-Strata
    PRIVATE
        Source
)

# Required JUCE modules
target_link_libraries(O-Strata
    PRIVATE
        juce::juce_audio_basics
        juce::juce_audio_devices
        juce::juce_audio_formats
        juce::juce_audio_plugin_client
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_core
        juce::juce_cryptography           # SHA-256 for FUNC-08 path-linked imports (Stage 4.1)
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

# Generate JuceHeader.h (JUCE 8 requirement — after target_link_libraries)
juce_generate_juce_header(O-Strata)

# Phase 24: VST3 Note Expression microtonal support (Dorico)
ouaricon_add_module(O-Strata note-expression)

# WebView UI Resources — exactly ONE binary-data target (two collide on the
# BinaryData namespace). Stage 3 Round A added the botanical plate
# (img/shell_conchologiaiconi12reev_0090.png → BinaryData::shell_conchologiaiconi12reev_0090_png,
# served by getResource as image/png); Round B added the terrain view module
# (js/terrain-view.js → BinaryData::terrainview_js — the hyphen is stripped —
# served as application/javascript). Every file here must ALSO have a getResource
# branch in PluginEditor.cpp (check-i18n [8] for i18n.js, the layout gate for the module).
juce_add_binary_data(O-Strata_UIResources
    SOURCES
        Source/ui/public/index.html
        Source/ui/public/js/i18n.js
        Source/ui/public/js/terrain-view.js
        Source/ui/public/js/juce/index.js
        Source/ui/public/js/juce/check_native_interop.js
        Source/ui/public/img/shell_conchologiaiconi12reev_0090.png
        # v1.1.0 (R5): the shared EB Garamond face, embedded straight from the
        # module and served by the matching getResource branches
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/css/eb-garamond.css
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Regular.woff2
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Italic.woff2
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Bold.woff2
        # v1.1.6 - shared fluted dial stylesheet from the fluted-dial module
        ${CMAKE_SOURCE_DIR}/modules/ui/fluted-dial/css/fluted-dial.css
)

target_link_libraries(O-Strata
    PRIVATE
        O-Strata_UIResources
)

# Compile definitions
target_compile_definitions(O-Strata
    PUBLIC
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_WEB_BROWSER=1
        JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
        JUCE_USE_CURL=0
)

# Test targets — off by default, enable with -DOUARICON_BUILD_TESTS=ON.
# Suite-wide cache option (same name as the other plugins' gates, deliberately).
option(OUARICON_BUILD_TESTS "Build O-Strata test targets" OFF)

# AND APPLE (Stage 4 Round B, Decision 35): the render-harness TU uses posix_memalign /
# getpid, so it only builds on macOS. The Windows CI job never passes the option — this
# condition makes that omission an explicit guard rather than an accident.
if(OUARICON_BUILD_TESTS AND APPLE)
    # Runtime parameter inventory. Most of O-Strata's 205 parameter IDs are
    # string-concatenated (createOscParameters / mod-matrix loops) and appear
    # nowhere in the source as literals — the runtime walk is the only way to
    # enumerate them. Expect 205 rows; diff vs O-Prism v1.24.0's params.tsv = -2 +34
    # (+ 20 rows changed in place: osc?Pos, osc?Unison, 16 x modSlot?Dst).
    include(${CMAKE_SOURCE_DIR}/scripts/param-dump/ParamDump.cmake)
    ouaricon_add_param_dump(O-Strata ${CMAKE_CURRENT_SOURCE_DIR}/Source)

    # Stage 2 offline render harness — same derived-identity console as
    # param-dump (JUCE_WEB_BROWSER=0, no editor TU, no UIResources).
    # Gates H1–H9 + tuning + smoke; see tests/render-harness/README.md.
    ouaricon_add_processor_console(O-Strata ${CMAKE_CURRENT_SOURCE_DIR}/Source
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/render-harness/main.cpp render-test)

    # v1.2.0 — voice gate for review findings O-Strata-1 to O-Strata-5: bend at
    # note-on, glide, free-running LFOs, the Bandlimited taper under warp and pitch
    # modulation, voice-steal click, parameter zipper, Note Expression under the
    # wheel. Builds against v1.1.6 unchanged, which is its negative control.
    # Exit code = number of failed checks. Run with CFFIXED_USER_HOME set.
    ouaricon_add_processor_console(O-Strata ${CMAKE_CURRENT_SOURCE_DIR}/Source
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/voice_gate_check.cpp voice-gate-check)

    # Fixtures resolve from the source tree, never from cwd (Stage 1 trap).
    target_compile_definitions(O-Strata-render-test PRIVATE
        STRATA_FIXTURES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/render-harness/fixtures"
        STRATA_EXPORTS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/exports"
        JUCE_MODAL_LOOPS_PERMITTED=1)   # Round B: the harness's single bounded message-loop pump (plan Decision 40)

    option(STRATA_HARNESS_ASAN "AddressSanitizer on O-Strata-render-test only (Round B)" OFF)
    if(STRATA_HARNESS_ASAN)
        # The harness compiles its operator-new family out under this define (ASan owns
        # the allocator); H8-style rows print "skipped under ASan" (plan Decision 43).
        target_compile_definitions(O-Strata-render-test PRIVATE STRATA_HARNESS_ASAN=1)
        target_compile_options(O-Strata-render-test PRIVATE -fsanitize=address -fno-omit-frame-pointer)
        target_link_options(O-Strata-render-test PRIVATE -fsanitize=address)
    endif()
endif()
