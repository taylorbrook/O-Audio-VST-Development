cmake_minimum_required(VERSION 3.15)
include(${CMAKE_SOURCE_DIR}/modules/cmake/OuariconModules.cmake)

# Plugin formats: VST3, AU, Standalone
juce_add_plugin(OPolystutter
    COMPANY_NAME "${OUARICON_COMPANY_NAME}"
    PLUGIN_MANUFACTURER_CODE ${OUARICON_MANUFACTURER_CODE}
    PLUGIN_CODE OuPs
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "O-Polystutter${OUARICON_DEV_SUFFIX}"
    VERSION 1.19.2
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_WEB_BROWSER TRUE
    NEEDS_WEBVIEW2 TRUE
)

# Source files
target_sources(OPolystutter
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/DSP/RepeatLane.cpp
        Source/DSP/TriggerScheduler.cpp
        Source/DSP/TapeDegrader.cpp
)

# Include paths
target_include_directories(OPolystutter
    PRIVATE
        Source
)

# grain-engine 1.1.0: BandlimitedReader.h only (MipRing / SincBank), for the
# band-limited read of pitched-up repeats (v1.19.0). The plugin keeps its own
# Source/DSP/CounterRng.h (global namespace, different hash; the module's is
# ouaricon::grain and is not used here).
ouaricon_add_module(OPolystutter grain-engine)

# Required JUCE modules
target_link_libraries(OPolystutter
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
juce_generate_juce_header(OPolystutter)

# Preset manager module (v1.19.1): copies preset-manager.js into
# Source/ui/public/modules/ (and adds OuariconPresetManager.h to the include
# path, unused here: the C++ side stays OPolystutterPresetManager.h). MUST
# precede juce_add_binary_data below, which embeds the copied JS.
ouaricon_add_module(OPolystutter preset-manager)

# Phase 3.2: WebView UI Resources (BinaryData)
# Embed HTML/CSS/JS/images into plugin binary
juce_add_binary_data(OPolystutter_UIResources
    SOURCES
        Source/ui/public/index.html
        Source/ui/public/js/juce/index.js
        Source/ui/public/js/juce/check_native_interop.js
        Source/ui/public/js/app.js
        Source/ui/public/js/i18n.js
        Source/ui/public/js/parameter-bindings.js
        Source/ui/public/modules/preset-manager.js
        Source/ui/public/img/paper-background.jpg
        Source/ui/public/img/botanical-bug.png
        # v1.16.0 (R5) - bundled EB Garamond, direct embed from the shared
        # module; served by four getResource() branches in PluginEditor.cpp.
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/css/eb-garamond.css
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Regular.woff2
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Italic.woff2
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Bold.woff2
        # v1.19.2 shared fluted dial stylesheet from the fluted-dial module
        ${CMAKE_SOURCE_DIR}/modules/ui/fluted-dial/css/fluted-dial.css
)

# Link UIResources to plugin
target_link_libraries(OPolystutter
    PRIVATE
        OPolystutter_UIResources
)

# Compile definitions
target_compile_definitions(OPolystutter
    PUBLIC
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_WEB_BROWSER=1
        JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
        JUCE_USE_CURL=0
)
