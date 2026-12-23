cmake_minimum_required(VERSION 3.15)

# O-Bells - Physical Modeling Bell Synthesizer
# Plugin formats: VST3, AU, Standalone
juce_add_plugin(O-Bells
    COMPANY_NAME "${OUARICON_COMPANY_NAME}"
    PLUGIN_MANUFACTURER_CODE ${OUARICON_MANUFACTURER_CODE}
    PLUGIN_CODE OBls
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "O-Bells${OUARICON_DEV_SUFFIX}"
    VERSION 4.10.0
    # Synthesizer configuration
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE

    # WebView UI configuration
    NEEDS_WEB_BROWSER TRUE
    NEEDS_WEBVIEW2 TRUE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
)

# Source files
target_sources(O-Bells
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/BellSound.h
        Source/BellsSynthesiser.h
        Source/DSP/DelayProcessor.h
        Source/DSP/DelayProcessor.cpp
        Source/DSP/EQProcessor.h
        Source/DSP/EQProcessor.cpp
        Source/DSP/ReverbProcessor.h
        Source/DSP/ReverbProcessor.cpp
        Source/BellVoice.h
        Source/BellVoice.cpp
        Source/TuningEngine.cpp
        Source/ScaleGenerator.cpp
        Source/TuningExporter.cpp
        Source/EmbeddedTunings.cpp
)

# Include paths
target_include_directories(O-Bells
    PRIVATE
        Source
        Source/DSP
)

# Required JUCE modules
target_link_libraries(O-Bells
    PRIVATE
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
juce_generate_juce_header(O-Bells)

# Compile definitions
target_compile_definitions(O-Bells
    PUBLIC
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_WEB_BROWSER=1
        JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
        JUCE_USE_CURL=0
)

# Module system integration
include(${CMAKE_SOURCE_DIR}/modules/cmake/OuariconModules.cmake)

# Phase 24: VST3 Note Expression microtonal support (Dorico)
ouaricon_add_module(O-Bells note-expression)

# WebView UI Resources
juce_add_binary_data(O-Bells_UIResources
    SOURCES
        Resources/ui/index.html
        Resources/ui/js/juce/index.js
        Resources/ui/js/juce/check_native_interop.js
        # v4.2.0: the i18n table. FOUR PLACES, ONE COMMIT — this line, the file
        # on disk, a getResource() branch in PluginEditor.cpp, and the import in
        # the inline module in index.html. Miss one and the page 404s at runtime
        # and presents as a dead panel with no other symptom (check-i18n
        # assertion 8). It joins the EXISTING O-Bells_UIResources SOURCES list: a
        # second juce_add_binary_data target would collide on the default
        # BinaryData namespace (critical_dual_binary_data_namespace_collision).
        Resources/ui/js/i18n.js
        Resources/ui/img/snail.png
        Resources/ui/js/tuning-panel.js
        Resources/ui/css/tuning-panel.css
        # v4.9.0 (R5): the shared EB Garamond face, embedded straight from the
        # module and served by the matching getResource branches
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/css/eb-garamond.css
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Regular.woff2
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Italic.woff2
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Bold.woff2
        # v4.9.6: the shared fluted dial stylesheet (modules/ui/fluted-dial); symbol fluteddial_css
        ${CMAKE_SOURCE_DIR}/modules/ui/fluted-dial/css/fluted-dial.css
)

target_link_libraries(O-Bells
    PRIVATE
        O-Bells_UIResources
)

# ─────────────────────────────────────────────────────────────────────────────
# Test targets — off by default, enable with -DOUARICON_BUILD_TESTS=ON.
# Suite-wide cache option (same name as the other plugins' gates, deliberately).
option(OUARICON_BUILD_TESTS "Build O-Bells test targets" OFF)

if(OUARICON_BUILD_TESTS)
    # Runtime parameter inventory. Static parsing of createParameterLayout()
    # provably undercounts in this repo — IDs can be string-concatenated and
    # parameters can come from a factory lambda. Only a walk of
    # AudioProcessor::getParameters() on a constructed processor sees the real set.
    include(${CMAKE_SOURCE_DIR}/scripts/param-dump/ParamDump.cmake)
    ouaricon_add_param_dump(O-Bells ${CMAKE_CURRENT_SOURCE_DIR}/Source)

    # Processor-level offline render harness (O-Bells-render-test), driven by
    # tests/render-harness/report.py. Comes through the same builder as the
    # param-dump: JUCE_WEB_BROWSER=0, no editor TU, and every JucePlugin_* macro
    # — JucePlugin_VersionString included — DERIVED from the plugin target, so it
    # tracks VERSION above without a mirrored literal.
    ouaricon_add_processor_console(O-Bells ${CMAKE_CURRENT_SOURCE_DIR}/Source
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/render-harness/main.cpp render-test)
    # Test-only RNG seed hook (BellVoice / PluginProcessor). Defined HERE ONLY:
    # the plugin target never compiles it.
    target_compile_definitions(O-Bells-render-test PRIVATE OBELLS_TEST_HOOKS=1)

    # Pitch wheel, pitch envelope, block size, voice steal, aliasing and shimmer
    # gates on the same processor build (O-Bells-voice-gate).
    if(APPLE)
        ouaricon_add_processor_console(O-Bells ${CMAKE_CURRENT_SOURCE_DIR}/Source
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/voice-gate/main.cpp voice-gate)
        target_compile_definitions(O-Bells-voice-gate PRIVATE OBELLS_TEST_HOOKS=1)
    endif()
endif()
