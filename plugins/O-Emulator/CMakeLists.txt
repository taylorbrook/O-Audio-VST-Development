# O-Emulator — retro console audio emulation (stereo effect).
# Target is OEmulator (no hyphen) inside folder O-Emulator/ —
# build-and-install.sh resolves the juce_add_plugin target from this file,
# not the folder name (memory pattern build_script_target_name_vs_folder).
cmake_minimum_required(VERSION 3.15)
include(${CMAKE_SOURCE_DIR}/modules/cmake/OuariconModules.cmake)

# Plugin formats: VST3, AU, Standalone
juce_add_plugin(OEmulator
    COMPANY_NAME "${OUARICON_COMPANY_NAME}"
    PLUGIN_MANUFACTURER_CODE ${OUARICON_MANUFACTURER_CODE}
    PLUGIN_CODE OEmu
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "O-Emulator${OUARICON_DEV_SUFFIX}"
    VERSION 1.12.4
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_WEB_BROWSER TRUE
    NEEDS_WEBVIEW2 TRUE
)

# Source files
target_sources(OEmulator
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/dsp/BrrCodec.cpp
        Source/dsp/ConsoleEngine.cpp
        Source/dsp/ConsoleResampler.cpp
        Source/dsp/SpuAdpcmCodec.cpp
        Source/dsp/SpuReverb.cpp
)

# Include paths
target_include_directories(OEmulator
    PRIVATE
        Source
)

# Required JUCE modules
target_link_libraries(OEmulator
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
juce_generate_juce_header(OEmulator)

# Shared modules — adds the module cpp/ include dir and configure-copies the
# JS to Source/ui/public/modules/ (that IS this plugin's UI root; never
# relocate the copy — it is re-created on every configure and gitignored).
ouaricon_add_module(OEmulator preset-manager)

# WebView UI resources — exactly ONE binary-data target (two collide on the
# BinaryData namespace); no hyphens in resource filenames (juce_add_binary_data
# strips them: preset-manager.js becomes BinaryData::presetmanager_js).
juce_add_binary_data(OEmulator_UIResources
    SOURCES
        Source/ui/public/index.html
        Source/ui/public/js/i18n.js
        Source/ui/public/js/juce/index.js
        Source/ui/public/js/juce/check_native_interop.js
        Source/ui/public/img/paper.jpg
        Source/ui/public/img/specimen.webp
        Source/ui/public/modules/preset-manager.js
        # v1.5.0 (R5): the shared EB Garamond face, embedded straight from the
        # module (modules/ui/eb-garamond) into this one binary-data target.
        # Symbols: ebgaramond_css, EBGaramond{Regular,Italic,Bold}_woff2.
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/css/eb-garamond.css
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Regular.woff2
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Italic.woff2
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Bold.woff2
        # v1.5.2 shared fluted dial stylesheet from the fluted-dial module
        ${CMAKE_SOURCE_DIR}/modules/ui/fluted-dial/css/fluted-dial.css
)

target_link_libraries(OEmulator PRIVATE OEmulator_UIResources)

# Compile definitions — WebView flags set now so Stage 3 never touches plugin
# identity/format config.
target_compile_definitions(OEmulator
    PUBLIC
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_WEB_BROWSER=1
        JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
        JUCE_USE_CURL=0
)

# Test targets (render harness) — off by default, enable with
# -DOUARICON_BUILD_TESTS=ON. Suite-wide cache option (same name as the other
# plugins' gates, deliberately).
option(OUARICON_BUILD_TESTS "Build O-Emulator test targets" OFF)

if(OUARICON_BUILD_TESTS)
    add_subdirectory(tests/render-harness)

    # Runtime parameter inventory. O-Emulator is the reason this tool exists:
    # four of its five parameters come from a local percent() factory lambda,
    # so a regex over the source finds TWO.
    include(${CMAKE_SOURCE_DIR}/scripts/param-dump/ParamDump.cmake)
    ouaricon_add_param_dump(OEmulator ${CMAKE_CURRENT_SOURCE_DIR}/Source)

    # v1.12.2: latency-matched host bypass; v1.12.3: oversized host blocks;
    # v1.12.4: Mix at the start of playback.
    ouaricon_add_processor_console(OEmulator ${CMAKE_CURRENT_SOURCE_DIR}/Source
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/bypass-gate/main.cpp bypass-gate)
endif()
