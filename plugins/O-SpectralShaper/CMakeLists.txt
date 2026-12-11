cmake_minimum_required(VERSION 3.15)

# Plugin formats: VST3, AU, Standalone
juce_add_plugin(O-SpectralShaper
    VERSION 1.10.4
    COMPANY_NAME "${OUARICON_COMPANY_NAME}"
    PLUGIN_MANUFACTURER_CODE ${OUARICON_MANUFACTURER_CODE}
    PLUGIN_CODE OSpS
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "O-SpectralShaper${OUARICON_DEV_SUFFIX}"
    NEEDS_WEB_BROWSER TRUE
    NEEDS_WEBVIEW2 TRUE
)

# Source files
target_sources(O-SpectralShaper
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/STFTProcessor.cpp
)

# Include paths
target_include_directories(O-SpectralShaper
    PRIVATE
        Source
)

# Required JUCE modules
target_link_libraries(O-SpectralShaper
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
juce_generate_juce_header(O-SpectralShaper)

# Preset manager module (v1.10.3): adds OuariconPresetManager.h to the include
# path. It also copies preset-manager.js into Source/ui/public/modules/ (a
# gitignored build leftover here); this plugin still embeds its own
# Resources/ui/modules/preset-manager.js below.
ouaricon_add_module(O-SpectralShaper preset-manager)

# WebView UI Resources (Stage 3 complete)
juce_add_binary_data(O-SpectralShaper_UIResources
    SOURCES
        Resources/ui/index.html
        Resources/ui/css/styles.css
        Resources/ui/js/juce/index.js
        Resources/ui/js/juce/check_native_interop.js
        Resources/ui/js/app.js
        Resources/ui/js/i18n.js
        Resources/ui/js/components/RotaryKnob.js
        Resources/ui/js/components/CurveEditor.js
        Resources/ui/js/components/FreehandCurve.js
        Resources/ui/js/components/NodeCurve.js
        Resources/ui/js/components/Spectrogram.js
        Resources/ui/images/paper-bg.webp
        Resources/ui/images/slug-overlay.webp
        Resources/ui/modules/preset-manager.js
        # v1.9.0 (R5): the shared EB Garamond face, embedded straight from the
        # module and served by the matching getResource() branches
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/css/eb-garamond.css
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Regular.woff2
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Italic.woff2
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Bold.woff2
        # v1.10.4 shared fluted dial stylesheet from the fluted-dial module
        ${CMAKE_SOURCE_DIR}/modules/ui/fluted-dial/css/fluted-dial.css
)

target_link_libraries(O-SpectralShaper
    PRIVATE
        O-SpectralShaper_UIResources
)

# Compile definitions
target_compile_definitions(O-SpectralShaper
    PUBLIC
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_WEB_BROWSER=1
        JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
        JUCE_USE_CURL=0
)

if(OUARICON_BUILD_TESTS)
    # Preset + state gate (v1.10.3), run by tests/preset-gate/gate.py
    ouaricon_add_processor_console(O-SpectralShaper ${CMAKE_CURRENT_SOURCE_DIR}/Source
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/preset-gate/main.cpp preset-gate)
endif()
