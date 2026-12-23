cmake_minimum_required(VERSION 3.15)

# Module system integration
include(${CMAKE_SOURCE_DIR}/modules/cmake/OuariconModules.cmake)

# Plugin formats: VST3, AU, Standalone
juce_add_plugin(O-Formant
    COMPANY_NAME "${OUARICON_COMPANY_NAME}"
    PLUGIN_MANUFACTURER_CODE ${OUARICON_MANUFACTURER_CODE}
    PLUGIN_CODE OuFm
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "O-Formant${OUARICON_DEV_SUFFIX}"
    VERSION 1.36.0
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    NEEDS_WEB_BROWSER TRUE
    NEEDS_WEBVIEW2 TRUE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
)

# Source files
target_sources(O-Formant
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/FormantVoice.cpp
        Source/dsp/GlottalTableGenerator.cpp
        Source/TuningEngine.cpp
        Source/ScaleGenerator.cpp
        Source/TuningExporter.cpp
        Source/EmbeddedTunings.cpp
        Source/dsp/DelayProcessor.cpp
        Source/dsp/EQProcessor.cpp
        Source/dsp/ReverbProcessor.cpp
)

# Phase 24: VST3 Note Expression microtonal support (Dorico)
ouaricon_add_module(O-Formant note-expression)

# Include paths
target_include_directories(O-Formant
    PRIVATE
        Source
        Source/dsp
        Source/DSP
)

# Required JUCE modules
juce_add_binary_data(O-Formant_UIResources
    SOURCES
        Source/ui/public/index.html
        Source/ui/public/js/juce/index.js
        Source/ui/public/js/juce/check_native_interop.js
        Source/ui/public/js/main.js
        Source/ui/public/js/i18n.js
        Source/ui/public/js/tuning-panel.js
        Source/ui/public/img/flora.png
        # v1.34.0 (R5): the shared EB Garamond face, embedded straight from the
        # module and served by the matching getResource() branches
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/css/eb-garamond.css
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Regular.woff2
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Italic.woff2
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Bold.woff2
        # v1.34.5: the shared fluted dial stylesheet, module ui/fluted-dial, symbol fluteddial_css
        ${CMAKE_SOURCE_DIR}/modules/ui/fluted-dial/css/fluted-dial.css
)

target_link_libraries(O-Formant
    PRIVATE
        O-Formant_UIResources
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

# Generate JuceHeader.h (JUCE 8 requirement -- after target_link_libraries)
juce_generate_juce_header(O-Formant)

# Compile definitions
target_compile_definitions(O-Formant
    PUBLIC
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_WEB_BROWSER=1
        JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
        JUCE_USE_CURL=0
)

# ─────────────────────────────────────────────────────────────────────────────
# Test targets — off by default, enable with -DOUARICON_BUILD_TESTS=ON.
# Suite-wide cache option (same name as the other plugins' gates, deliberately).
option(OUARICON_BUILD_TESTS "Build O-Formant test targets" OFF)

if(OUARICON_BUILD_TESTS)
    # Runtime parameter inventory. Static parsing of createParameterLayout()
    # provably undercounts in this repo — IDs can be string-concatenated and
    # parameters can come from a factory lambda. Only a walk of
    # AudioProcessor::getParameters() on a constructed processor sees the real set.
    include(${CMAKE_SOURCE_DIR}/scripts/param-dump/ParamDump.cmake)
    ouaricon_add_param_dump(O-Formant ${CMAKE_CURRENT_SOURCE_DIR}/Source)

    # v1.34.4: RT gate (voice-steal + MPE note-list allocations, ported vs
    # stock JUCE pick / callback trace / audio). macOS only: malloc_logger hook.
    if(APPLE)
        ouaricon_add_processor_console(O-Formant ${CMAKE_CURRENT_SOURCE_DIR}/Source
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/rt-gate/main.cpp rt-gate)

        # v1.35.0: voice gate (where Pitch Glide starts from; host blocks longer
        # than prepared, one effect at a time under Guard Malloc; since v1.36.0
        # also Glide Range). Builds against v1.34.6 unchanged, which is its
        # negative control.
        ouaricon_add_processor_console(O-Formant ${CMAKE_CURRENT_SOURCE_DIR}/Source
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/voice-gate/main.cpp voice-gate)
    endif()
endif()
