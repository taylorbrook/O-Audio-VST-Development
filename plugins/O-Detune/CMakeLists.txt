cmake_minimum_required(VERSION 3.15)

# O-Detune - Colorful lo-fi detuning plugin
# Combines tape wobble with unison thickness

# Ouaricon Module System
include(${CMAKE_SOURCE_DIR}/modules/cmake/OuariconModules.cmake)

# Plugin configuration
juce_add_plugin(O-Detune
    COMPANY_NAME "${OUARICON_COMPANY_NAME}"
    PLUGIN_MANUFACTURER_CODE ${OUARICON_MANUFACTURER_CODE}
    PLUGIN_CODE OuDt
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "O-Detune${OUARICON_DEV_SUFFIX}"
    VERSION 1.11.0
    NEEDS_WEB_BROWSER TRUE
    NEEDS_WEBVIEW2 TRUE
)

# Source files
target_sources(O-Detune
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
)

# Include paths
target_include_directories(O-Detune
    PRIVATE
        Source
)

# Ouaricon Modules
ouaricon_add_module(O-Detune preset-manager)

# Required JUCE modules
target_link_libraries(O-Detune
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

# Generate JuceHeader.h (JUCE 8 requirement)
juce_generate_juce_header(O-Detune)

# Compile definitions
target_compile_definitions(O-Detune
    PUBLIC
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_WEB_BROWSER=1
        JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
        JUCE_USE_CURL=0
)

# WebView UI Resources
juce_add_binary_data(O-Detune_UIResources
    SOURCES
        Source/ui/public/index.html
        Source/ui/public/js/i18n.js
        Source/ui/public/js/juce/index.js
        Source/ui/public/js/juce/check_native_interop.js
        Source/ui/public/modules/preset-manager.js
        Source/ui/public/assets/paper1.jpg
        Source/ui/public/assets/slug.png
        # v1.10.0 (R5) - bundled EB Garamond, direct embed from the shared
        # module; served by four getResource branches in PluginEditor.cpp.
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/css/eb-garamond.css
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Regular.woff2
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Italic.woff2
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Bold.woff2
        # v1.10.4 - shared fluted dial stylesheet from the fluted-dial module
        ${CMAKE_SOURCE_DIR}/modules/ui/fluted-dial/css/fluted-dial.css
)

target_link_libraries(O-Detune
    PRIVATE
        O-Detune_UIResources
)

# Test targets — off by default, enable with -DOUARICON_BUILD_TESTS=ON.
# Suite-wide cache option (same name as the other plugins' gates, deliberately).
option(OUARICON_BUILD_TESTS "Build O-Detune test targets" OFF)

if(OUARICON_BUILD_TESTS)
    # Runtime parameter inventory (scripts/param-dump). A regex over
    # createParameterLayout() is not authoritative: IDs can be concatenated and
    # parameters can come from a factory lambda. Only a walk of
    # AudioProcessor::getParameters() on a constructed processor sees the real set.
    include(${CMAKE_SOURCE_DIR}/scripts/param-dump/ParamDump.cmake)
    ouaricon_add_param_dump(O-Detune ${CMAKE_CURRENT_SOURCE_DIR}/Source)

    # v1.10.3 RT gate: Focus-filter allocations (control vs fix, bit identity) and
    # processBlock with the Focus cutoffs moving every block. macOS only
    # (libmalloc malloc_logger hook).
    if(APPLE)
        ouaricon_add_processor_console(O-Detune ${CMAKE_CURRENT_SOURCE_DIR}/Source
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/rt-gate/main.cpp rt-gate)

        # v1.11.0 behaviour gate: live Pre-Delay / Width / Mono Safe, wobble cents,
        # Random shape, unison level, factory preset values, allocations, clicks.
        ouaricon_add_processor_console(O-Detune ${CMAKE_CURRENT_SOURCE_DIR}/Source
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/behaviour-gate/main.cpp behaviour-gate)
    endif()
endif()
