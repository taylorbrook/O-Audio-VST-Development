cmake_minimum_required(VERSION 3.15)

# Plugin formats: VST3, AU, Standalone
juce_add_plugin(O-Bass
    COMPANY_NAME "${OUARICON_COMPANY_NAME}"
    PLUGIN_MANUFACTURER_CODE ${OUARICON_MANUFACTURER_CODE}
    PLUGIN_CODE OBas
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "O-Bass${OUARICON_DEV_SUFFIX}"
    VERSION 1.10.0
    NEEDS_WEB_BROWSER TRUE
    NEEDS_WEBVIEW2 TRUE
)

# Source files
target_sources(O-Bass
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/DSP/CrossoverFilter.cpp
        Source/DSP/MonoSummer.cpp
        Source/DSP/EnvelopeFollower.cpp
        Source/DSP/PitchTracker.cpp
        Source/DSP/HarmonicGenerator.cpp
        Source/DSP/CleanModeProcessor.cpp
)

# Include paths
target_include_directories(O-Bass
    PRIVATE
        Source
        Source/DSP
)

# Required JUCE modules
target_link_libraries(O-Bass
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
juce_generate_juce_header(O-Bass)

# Compile definitions
target_compile_definitions(O-Bass
    PUBLIC
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_WEB_BROWSER=1
        JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
        JUCE_USE_CURL=0
)

# Preset manager module: adds OuariconPresetManager.h to the include path and
# copies preset-manager.js into Source/ui/public/modules/. MUST precede
# juce_add_binary_data below, which embeds the copied JS.
include(${CMAKE_SOURCE_DIR}/modules/cmake/OuariconModules.cmake)
ouaricon_add_module(O-Bass preset-manager)

# WebView UI Resources
juce_add_binary_data(O-Bass_UIResources
    SOURCES
        Source/ui/public/index.html
        Source/ui/public/js/i18n.js
        Source/ui/public/js/juce/index.js
        Source/ui/public/js/juce/check_native_interop.js
        Source/ui/public/img/paper.jpg
        Source/ui/public/img/botanical.png
        Source/ui/public/modules/preset-manager.js
        # v1.8.0 (R5): the shared EB Garamond face, embedded straight from the
        # module and served by the matching getResource() branches
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/css/eb-garamond.css
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Regular.woff2
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Italic.woff2
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Bold.woff2
        # v1.8.5 shared fluted dial stylesheet from the fluted-dial module
        ${CMAKE_SOURCE_DIR}/modules/ui/fluted-dial/css/fluted-dial.css
)

target_link_libraries(O-Bass
    PRIVATE
        O-Bass_UIResources
)

# Test targets — off by default, enable with -DOUARICON_BUILD_TESTS=ON.
# Suite-wide cache option (same name as the other plugins' gates, deliberately).
option(OUARICON_BUILD_TESTS "Build O-Bass test targets" OFF)

if(OUARICON_BUILD_TESTS)
    # Runtime parameter inventory (scripts/param-dump). A regex over
    # createParameterLayout() is not authoritative: IDs can be concatenated and
    # parameters can come from a factory lambda. Only a walk of
    # AudioProcessor::getParameters() on a constructed processor sees the real set.
    include(${CMAKE_SOURCE_DIR}/scripts/param-dump/ParamDump.cmake)
    ouaricon_add_param_dump(O-Bass ${CMAKE_CURRENT_SOURCE_DIR}/Source)

    # Preset + state gate (v1.8.4), run by tests/preset-gate/gate.py
    ouaricon_add_processor_console(O-Bass ${CMAKE_CURRENT_SOURCE_DIR}/Source
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/preset-gate/main.cpp preset-gate)

    # Enhance gate (v1.9.0): renders sines through the processor and checks the
    # harmonic levels. Run build/.../O-Bass-enhance-gate; exit code 1 on failure.
    ouaricon_add_processor_console(O-Bass ${CMAKE_CURRENT_SOURCE_DIR}/Source
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/enhance-gate/main.cpp enhance-gate)

    # Block gate: oversized and varying blocks, audio-thread heap calls, bus
    # layouts, mono. Run build/.../O-Bass-block-gate; exit code 1 on failure.
    ouaricon_add_processor_console(O-Bass ${CMAKE_CURRENT_SOURCE_DIR}/Source
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/block-gate/main.cpp block-gate)

    # Signal gate (v1.10.0): null, mono level, High Fidelity timing, latency.
    # Run build/.../O-Bass-signal-gate; exit code 1 on failure.
    ouaricon_add_processor_console(O-Bass ${CMAKE_CURRENT_SOURCE_DIR}/Source
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/signal-gate/main.cpp signal-gate)
endif()
