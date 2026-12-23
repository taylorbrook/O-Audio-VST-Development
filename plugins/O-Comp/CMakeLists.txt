cmake_minimum_required(VERSION 3.15)
include(${CMAKE_SOURCE_DIR}/modules/cmake/OuariconModules.cmake)

# Plugin formats: VST3, AU, Standalone
juce_add_plugin(O-Comp
    COMPANY_NAME "${OUARICON_COMPANY_NAME}"
    PLUGIN_MANUFACTURER_CODE ${OUARICON_MANUFACTURER_CODE}
    PLUGIN_CODE OuCp
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "O-Comp${OUARICON_DEV_SUFFIX}"
    VERSION 1.12.0
    NEEDS_WEB_BROWSER TRUE
    NEEDS_WEBVIEW2 TRUE
)

# Source files
target_sources(O-Comp
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
)

# Include paths
target_include_directories(O-Comp
    PRIVATE
        Source
)

# Required JUCE modules
target_link_libraries(O-Comp
    PRIVATE
        O-Comp_UIResources
        juce::juce_audio_basics
        juce::juce_audio_devices
        juce::juce_audio_formats
        juce::juce_audio_plugin_client
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_core
        juce::juce_data_structures
        # v1.10.0: IIR::Filter for the sidechain detector HPF/LPF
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
juce_generate_juce_header(O-Comp)

# Preset manager module: adds OuariconPresetManager.h to the include path and
# copies preset-manager.js into Source/ui/public/modules/. MUST precede
# juce_add_binary_data below, which embeds the copied JS.
ouaricon_add_module(O-Comp preset-manager)

# WebView UI Resources
juce_add_binary_data(O-Comp_UIResources
    SOURCES
        Source/ui/public/index.html
        # v1.6.0: the label table. EMBEDDED here AND served from a
        # getResource() branch in PluginEditor.cpp, in the same commit.
        # check-i18n assertion 8 exists for exactly that pair.
        Source/ui/public/js/i18n.js
        Source/ui/public/js/juce/index.js
        Source/ui/public/js/juce/check_native_interop.js
        Source/ui/public/paper-bg.jpg
        Source/ui/public/shell.png
        Source/ui/public/modules/preset-manager.js
        # v1.11.0 - bundled EB Garamond, direct embed from the shared
        # module; served by four getResource branches in PluginEditor.cpp.
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/css/eb-garamond.css
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Regular.woff2
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Italic.woff2
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Bold.woff2
        # v1.11.5 - shared fluted dial stylesheet from the fluted-dial module
        ${CMAKE_SOURCE_DIR}/modules/ui/fluted-dial/css/fluted-dial.css
)

# Compile definitions
target_compile_definitions(O-Comp
    PUBLIC
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_WEB_BROWSER=1
        JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
        JUCE_USE_CURL=0
)

# Test targets — off by default, enable with -DOUARICON_BUILD_TESTS=ON.
# Suite-wide cache option (same name as the other plugins' gates, deliberately).
option(OUARICON_BUILD_TESTS "Build O-Comp test targets" OFF)

if(OUARICON_BUILD_TESTS)
    # Runtime parameter inventory (scripts/param-dump). A regex over
    # createParameterLayout() is not authoritative: IDs can be concatenated and
    # parameters can come from a factory lambda. Only a walk of
    # AudioProcessor::getParameters() on a constructed processor sees the real set.
    include(${CMAKE_SOURCE_DIR}/scripts/param-dump/ParamDump.cmake)
    ouaricon_add_param_dump(O-Comp ${CMAKE_CURRENT_SOURCE_DIR}/Source)

    # v1.10.0: bus-layout gate for the external key input. auval proves the AU
    # wrapper publishes two input elements and pluginval reports only the main
    # bus; neither walks isBusesLayoutSupported across the layouts a host will
    # offer. Rides the same generic console builder as param-dump.
    ouaricon_add_processor_console(O-Comp ${CMAKE_CURRENT_SOURCE_DIR}/Source
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/bus-dump-main.cpp bus-dump)

    # Preset + state gate (v1.11.4), run by tests/preset-gate/gate.py
    ouaricon_add_processor_console(O-Comp ${CMAKE_CURRENT_SOURCE_DIR}/Source
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/preset-gate/main.cpp preset-gate)

    # Detector gate: gain reduction, times, parameter moves and meters against
    # what the dials and the drawn curve say. Runs in a temporary home.
    ouaricon_add_processor_console(O-Comp ${CMAKE_CURRENT_SOURCE_DIR}/Source
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/detector-gate/main.cpp detector-gate)
endif()
