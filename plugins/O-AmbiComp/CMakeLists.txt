cmake_minimum_required(VERSION 3.22)
include(${CMAKE_SOURCE_DIR}/modules/cmake/OuariconModules.cmake)

# O-AmbiComp - ambisonic compressor + limiter, orders 1-7 (4-64 channels).
# Plugin formats: VST3, AU. No Standalone: a 16-channel default bus has no
# meaningful device mapping.
#
# Stage 1 shell: no WebView UI yet, so there is no binary-data target and no
# file under Source/ui/ is embedded. NEEDS_WEB_BROWSER / NEEDS_WEBVIEW2 and the
# JUCE_WEB_BROWSER definition are in place from the start so Stage 3 changes
# file contents, not the target's shape.
juce_add_plugin(O-AmbiComp
    COMPANY_NAME "${OUARICON_COMPANY_NAME}"
    PLUGIN_MANUFACTURER_CODE ${OUARICON_MANUFACTURER_CODE}
    PLUGIN_CODE OuAc
    FORMATS VST3 AU
    PRODUCT_NAME "O-AmbiComp${OUARICON_DEV_SUFFIX}"
    VERSION 0.2.0
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    VST3_CATEGORIES "Fx" "Dynamics" "Spatial"
    NEEDS_WEB_BROWSER TRUE
    NEEDS_WEBVIEW2 TRUE
)

# ambi-core is C++20.
target_compile_features(O-AmbiComp PRIVATE cxx_std_20)

# Source files
target_sources(O-AmbiComp
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/dsp/AmbiCompEngine.cpp
)

# Include paths
target_include_directories(O-AmbiComp
    PRIVATE
        Source
)

# Required JUCE modules
target_link_libraries(O-AmbiComp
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

# Generate JuceHeader.h (JUCE 8 requirement - must follow target_link_libraries)
juce_generate_juce_header(O-AmbiComp)

# Shared modules: ambi-core (order arithmetic, bus-layout predicate) and
# preset-manager (state through OuariconPresetManager; also copies
# preset-manager.js into the gitignored Source/ui/public/modules/).
ouaricon_add_module(O-AmbiComp ambi-core)
ouaricon_add_module(O-AmbiComp preset-manager)

# Compile definitions
target_compile_definitions(O-AmbiComp
    PUBLIC
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_WEB_BROWSER=1
        JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
        JUCE_USE_CURL=0
)

# Test targets - off by default, enable with -DOUARICON_BUILD_TESTS=ON.
# Suite-wide cache option (same name as the other plugins' gates, deliberately).
option(OUARICON_BUILD_TESTS "Build O-AmbiComp test targets" OFF)

if(OUARICON_BUILD_TESTS)
    # Runtime parameter inventory (scripts/param-dump): a walk of
    # AudioProcessor::getParameters() on a constructed processor.
    include(${CMAKE_SOURCE_DIR}/scripts/param-dump/ParamDump.cmake)
    ouaricon_add_param_dump(O-AmbiComp ${CMAKE_CURRENT_SOURCE_DIR}/Source)
    target_compile_features(O-AmbiComp-param-dump PRIVATE cxx_std_20)

    # Render harness: parameter contract, state, latency, bus predicate,
    # G-SKEW / G-NULL and the fault controls.
    add_subdirectory(tests/render-harness)
endif()
