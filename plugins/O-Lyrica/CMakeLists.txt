cmake_minimum_required(VERSION 3.15)

include(${CMAKE_SOURCE_DIR}/modules/cmake/OuariconModules.cmake)

# Plugin formats: VST3, AU, Standalone
juce_add_plugin(OLyrica
    COMPANY_NAME "${OUARICON_COMPANY_NAME}"
    PLUGIN_MANUFACTURER_CODE ${OUARICON_MANUFACTURER_CODE}
    PLUGIN_CODE OLyr
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "O-Lyrica${OUARICON_DEV_SUFFIX}"
    VERSION "2.6.10"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_WEB_BROWSER TRUE
    NEEDS_WEBVIEW2 TRUE
)

# Source files
# v1.3.1: Removed unused files (HarpSynthSound.cpp, DelayLine, StringVoice, BridgeFilter)
# v1.14.0: Added ScaleGenerator for EDO/Harmonic/Rank-2 scale generation
# v1.15.0: Added EmbeddedTunings for factory tuning library
# v1.16.0: Added TuningExporter for HTML export
# v1.17.0: Renamed from OuariconLyrica to O-Lyrica
target_sources(OLyrica
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/HarpSynthVoice.cpp
        Source/LyricaSynthesiser.h
        Source/DSP/WaveguideString.cpp
        Source/DSP/PluckExciter.cpp
        Source/DSP/StiffnessFilter.cpp
        Source/DSP/StringMaterial.cpp
        Source/DSP/BodyResonance.cpp
        Source/DSP/SympatheticResonance.cpp
        Source/DSP/TuningEngine.cpp
        Source/DSP/GlissandoController.cpp
        Source/DSP/ScaleGenerator.cpp
        Source/DSP/EmbeddedTunings.cpp
        Source/DSP/TuningExporter.cpp
        Source/DSP/DelayProcessor.cpp
        Source/DSP/EQProcessor.cpp
        Source/DSP/ReverbProcessor.cpp
)

# Include paths
target_include_directories(OLyrica
    PRIVATE
        Source
        ${CMAKE_CURRENT_SOURCE_DIR}/../../modules/persistence/preset-manager/cpp
)

# Required JUCE modules
target_link_libraries(OLyrica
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

# Generate JuceHeader.h (JUCE 8 requirement - CRITICAL)
juce_generate_juce_header(OLyrica)

# Phase 23: VST3 Note Expression microtonal support (Dorico)
# Header-only module; its module.cmake auto-verifies the JUCE-NE-PATCH marker.
ouaricon_add_module(OLyrica note-expression)

# ═══════════════════════════════════════════════════════════════════
# Phase 3.1: WebView UI Resources - Embed as BinaryData
# ═══════════════════════════════════════════════════════════════════
# v1.4.0: Added Ouaricon Naturalist aesthetic images
# v2.1.6: Removed Resources/ui/css/styles.css — CSS is inlined in index.html,
#         never referenced by the resource provider (dead binary data).
# v2.4.0: js/i18n.js is added to THIS EXISTING TARGET, deliberately. This
# juce_add_binary_data call carries NO NAMESPACE argument, so it takes the
# default BinaryData namespace and works only because it is the only such target
# in this plugin — a second target here would collide on that namespace and
# break the build in a way that reads like something else entirely
# (critical_dual_binary_data_namespace_collision).
juce_add_binary_data(OLyricaBinaryData
    SOURCES
        Resources/ui/index.html
        Resources/ui/js/app.js
        Resources/ui/js/i18n.js
        Resources/ui/js/juce/index.js
        Resources/ui/js/juce/check_native_interop.js
        Resources/ui/images/paper1.jpg
        Resources/ui/images/fern_naturalistsmisc1Geor_0089.png
        # v2.6.0 (R5): the shared EB Garamond face, embedded straight from the
        # module and served by the four matching getResource() branches
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/css/eb-garamond.css
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Regular.woff2
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Italic.woff2
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Bold.woff2
        # v2.6.9: the shared fluted dial stylesheet (modules/ui/fluted-dial); symbol fluteddial_css
        ${CMAKE_SOURCE_DIR}/modules/ui/fluted-dial/css/fluted-dial.css
)

# Link binary data to plugin
target_link_libraries(OLyrica
    PRIVATE
        OLyricaBinaryData
)

# Compile definitions
target_compile_definitions(OLyrica
    PUBLIC
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_WEB_BROWSER=1
        JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
        JUCE_USE_CURL=0
)

# v2.6.8: RT gate (voice-steal allocations + ported-vs-stock steal pick).
# Off by default; enable with -DOUARICON_BUILD_TESTS=ON (macOS only: malloc_logger hook).
option(OUARICON_BUILD_TESTS "Build O-Lyrica test targets" OFF)
if(OUARICON_BUILD_TESTS AND APPLE)
    juce_add_console_app(O-Lyrica-rt-gate PRODUCT_NAME "O-Lyrica-rt-gate")
    target_sources(O-Lyrica-rt-gate PRIVATE
        tests/rt-gate/main.cpp
        Source/HarpSynthVoice.cpp
        Source/DSP/WaveguideString.cpp
        Source/DSP/PluckExciter.cpp
        Source/DSP/StiffnessFilter.cpp
        Source/DSP/StringMaterial.cpp
        Source/DSP/SympatheticResonance.cpp
        Source/DSP/TuningEngine.cpp
        Source/DSP/GlissandoController.cpp)
    target_include_directories(O-Lyrica-rt-gate PRIVATE
        Source
        $<TARGET_PROPERTY:OLyrica,INCLUDE_DIRECTORIES>)
    add_dependencies(O-Lyrica-rt-gate OLyrica)
    target_compile_definitions(O-Lyrica-rt-gate PRIVATE
        JUCE_STANDALONE_APPLICATION=1 JUCE_USE_CURL=0 JUCE_WEB_BROWSER=0)
    target_link_libraries(O-Lyrica-rt-gate PRIVATE
        juce::juce_audio_basics juce::juce_audio_devices juce::juce_audio_formats
        juce::juce_audio_processors juce::juce_audio_utils juce::juce_core
        juce::juce_data_structures juce::juce_dsp juce::juce_events
        juce::juce_graphics juce::juce_gui_basics juce::juce_gui_extra
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()
