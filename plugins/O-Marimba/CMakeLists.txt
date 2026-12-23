cmake_minimum_required(VERSION 3.15)

# Plugin formats: VST3, AU, Standalone
juce_add_plugin(OMarimba
    COMPANY_NAME "${OUARICON_COMPANY_NAME}"
    PLUGIN_MANUFACTURER_CODE ${OUARICON_MANUFACTURER_CODE}
    PLUGIN_CODE OuMa
    VERSION 1.17.0
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "O-Marimba${OUARICON_DEV_SUFFIX}"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_WEB_BROWSER TRUE
    NEEDS_WEBVIEW2 TRUE
)

# Source files
target_sources(OMarimba
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/MarimbaVoice.cpp
        Source/TuningEngine.cpp
        Source/BodyResonance.cpp
        Source/PresetManager.cpp
)

# Include paths
target_include_directories(OMarimba
    PRIVATE
        Source
        ${CMAKE_SOURCE_DIR}/modules/effects/analog-eq-unit/cpp
        ${CMAKE_SOURCE_DIR}/modules/effects/compressor-unit/cpp
        ${CMAKE_SOURCE_DIR}/modules/effects/reverb-unit/cpp
)

# Required JUCE modules
target_link_libraries(OMarimba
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

# Generate JuceHeader.h (JUCE 8 requirement - MUST be after target_link_libraries)
juce_generate_juce_header(OMarimba)

# Compile definitions
target_compile_definitions(OMarimba
    PUBLIC
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_WEB_BROWSER=1
        JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
        JUCE_USE_CURL=0
)

# WebView UI Resources
juce_add_binary_data(OMarimba_UIResources
    SOURCES
        Source/ui/public/index.html
        Source/ui/public/js/app.js
        Source/ui/public/js/i18n.js
        Source/ui/public/js/juce/index.js
        Source/ui/public/js/juce/check_native_interop.js
        Source/ui/public/images/paper1.jpg
        Source/ui/public/images/tree_expositionmtho00lamo_0207.png
        ${CMAKE_SOURCE_DIR}/modules/effects/analog-eq-unit/js/analog-eq-unit.js
        ${CMAKE_SOURCE_DIR}/modules/effects/compressor-unit/js/compressor-unit.js
        ${CMAKE_SOURCE_DIR}/modules/effects/reverb-unit/js/reverb-unit.js
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/css/eb-garamond.css
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Regular.woff2
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Italic.woff2
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Bold.woff2
        # Shared fluted dial stylesheet from the fluted-dial module
        ${CMAKE_SOURCE_DIR}/modules/ui/fluted-dial/css/fluted-dial.css
)

target_link_libraries(OMarimba
    PRIVATE
        OMarimba_UIResources
)

# v1.16.4: RT gate (steal / EQ allocations, EQ bit identity vs 1.4.0, oversize block).
# Test targets are off by default; enable with -DOUARICON_BUILD_TESTS=ON (macOS only:
# the gate uses libmalloc's malloc_logger hook).
option(OUARICON_BUILD_TESTS "Build O-Marimba test targets" OFF)
if(OUARICON_BUILD_TESTS AND APPLE)
    juce_add_console_app(O-Marimba-rt-gate PRODUCT_NAME "O-Marimba-rt-gate")
    target_sources(O-Marimba-rt-gate PRIVATE
        tests/rt-gate/main.cpp
        Source/MarimbaVoice.cpp
        Source/TuningEngine.cpp
        Source/BodyResonance.cpp)
    target_include_directories(O-Marimba-rt-gate PRIVATE
        Source
        tests/rt-gate
        $<TARGET_PROPERTY:OMarimba,INCLUDE_DIRECTORIES>)
    add_dependencies(O-Marimba-rt-gate OMarimba)
    target_compile_definitions(O-Marimba-rt-gate PRIVATE
        JUCE_STANDALONE_APPLICATION=1 JUCE_USE_CURL=0 JUCE_WEB_BROWSER=0)
    target_link_libraries(O-Marimba-rt-gate PRIVATE
        juce::juce_audio_basics juce::juce_audio_processors juce::juce_core
        juce::juce_data_structures juce::juce_dsp juce::juce_events
        juce::juce_graphics juce::juce_gui_basics
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

    # EQ gate: high-band response against the analog curve, flat identity, clicks.
    juce_add_console_app(O-Marimba-eq-gate PRODUCT_NAME "O-Marimba-eq-gate")
    juce_generate_juce_header(O-Marimba-eq-gate)
    target_sources(O-Marimba-eq-gate PRIVATE tests/eq-gate/main.cpp)
    target_include_directories(O-Marimba-eq-gate PRIVATE
        ${CMAKE_SOURCE_DIR}/modules/effects/analog-eq-unit/cpp)
    target_compile_definitions(O-Marimba-eq-gate PRIVATE
        JUCE_STANDALONE_APPLICATION=1 JUCE_USE_CURL=0 JUCE_WEB_BROWSER=0)
    target_link_libraries(O-Marimba-eq-gate PRIVATE
        juce::juce_audio_basics juce::juce_audio_processors juce::juce_core
        juce::juce_data_structures juce::juce_dsp juce::juce_events
        juce::juce_graphics juce::juce_gui_basics
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()
