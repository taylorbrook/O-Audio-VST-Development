cmake_minimum_required(VERSION 3.15)
include(${CMAKE_SOURCE_DIR}/modules/cmake/OuariconModules.cmake)

# Plugin formats: VST3, AU, Standalone
juce_add_plugin(O-Gain
    COMPANY_NAME "${OUARICON_COMPANY_NAME}"
    PLUGIN_MANUFACTURER_CODE ${OUARICON_MANUFACTURER_CODE}
    PLUGIN_CODE OGan
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "O-Gain${OUARICON_DEV_SUFFIX}"
    VERSION 1.10.3
    NEEDS_WEB_BROWSER TRUE
    NEEDS_WEBVIEW2 TRUE
)

# Source files
target_sources(O-Gain
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
)

# Include paths
target_include_directories(O-Gain
    PRIVATE
        Source
)

# Required JUCE modules
target_link_libraries(O-Gain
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

# Generate JuceHeader.h (JUCE 8 requirement - CRITICAL: must be after target_link_libraries)
juce_generate_juce_header(O-Gain)

# WebView UI Resources
# NO NAMESPACE ARGUMENT — this target takes the default BinaryData namespace
# and works only because it is the only juce_add_binary_data target in this
# plugin. v1.3.0 added js/app.js and js/i18n.js to this EXISTING list; a second
# target would collide on the BinaryData namespace and fail in a way that reads
# like something else entirely (critical_dual_binary_data_namespace_collision).
#
# Filenames carry no hyphen: juce_add_binary_data STRIPS hyphens rather than
# converting them to underscores (critical_binary_data_strips_hyphens).
juce_add_binary_data(O-Gain_UIResources
    SOURCES
        Source/ui/public/index.html
        Source/ui/public/js/app.js
        Source/ui/public/js/i18n.js
        Source/ui/public/js/juce/index.js
        Source/ui/public/js/juce/check_native_interop.js
        Source/ui/public/images/paper1.jpg
        Source/ui/public/images/shell_decoration.png
        # v1.10.0 (R5): the shared EB Garamond face, embedded straight from the
        # module and served by the matching getResource branches
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/css/eb-garamond.css
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Regular.woff2
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Italic.woff2
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Bold.woff2
        # v1.10.2 shared fluted dial stylesheet from the fluted-dial module
        ${CMAKE_SOURCE_DIR}/modules/ui/fluted-dial/css/fluted-dial.css
)

target_link_libraries(O-Gain
    PRIVATE
        O-Gain_UIResources
)

# Compile definitions
target_compile_definitions(O-Gain
    PUBLIC
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_WEB_BROWSER=1
        JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
        JUCE_USE_CURL=0
)

# Test targets — off by default, enable with -DOUARICON_BUILD_TESTS=ON.
# Suite-wide cache option (same name as the other plugins' gates, deliberately).
option(OUARICON_BUILD_TESTS "Build O-Gain test targets" OFF)

if(OUARICON_BUILD_TESTS)
    # v1.6.0 offline LUFS harness — the derived-identity console the other
    # plugins' render harnesses use (JUCE_WEB_BROWSER=0, no editor TU, no
    # UIResources). Feeds -18 LUFS pink noise with Learn idle and checks that
    # momentaryLufsIn / momentaryLufsOut both read it; see tests/lufs-harness/main.cpp.
    include(${CMAKE_SOURCE_DIR}/scripts/param-dump/ParamDump.cmake)
    ouaricon_add_processor_console(O-Gain ${CMAKE_CURRENT_SOURCE_DIR}/Source
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/lufs-harness/main.cpp lufs-test)

    # v1.10.3 — LUFS / Learn at every sample rate, mono polarity and the
    # mono -> stereo layout; see tests/rate-layout-harness/main.cpp.
    ouaricon_add_processor_console(O-Gain ${CMAKE_CURRENT_SOURCE_DIR}/Source
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/rate-layout-harness/main.cpp rate-layout-test)
    target_compile_definitions(O-Gain-rate-layout-test PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1)
endif()
