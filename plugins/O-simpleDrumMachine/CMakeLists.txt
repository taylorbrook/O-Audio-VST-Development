cmake_minimum_required(VERSION 3.15)

include(${CMAKE_SOURCE_DIR}/modules/cmake/OuariconModules.cmake)

# O-simpleDrumMachine - 16-pad one-shot drum sampler (simple family)
# Stage 1 (Foundation): a SILENT instrument shell (MIDI in, stereo out,
# latency 0, tail 5 s) with all 193 parameters, the binary 'OSDM' state, and
# the real WebView editor serving the finalized v1 UI statically (no relays,
# no native functions until Stage 3.1).
#
# This header never spells the JUCE plugin-target macro followed by a
# parenthesis: resolve-target.sh greps for it, comments included
# (MEMORY pattern_resolve_target_matches_juce_add_plugin_in_comment).

# Single source of truth for the version (D2). The VERSION keyword is the one
# JUCE reads (never PLUGIN_VERSION).
set(OSIMPLEDRUMMACHINE_VERSION 1.0.1)

# Offline factory-kit render tool (Stage 2.1 D8). Dev only, OFF by default, so
# neither CI nor the plugin build ever sees O-simpleBeatmaker sources. Build it
# in its OWN build dir, never the shared build/. When ON, this directory adds
# the tool and RETURNS before the plugin target: the tool exists to create the
# FLACs that the _Samples target below lists, so the plugin must not be
# configured in the same tree (a missing FLAC fails the configure). The tool
# can also be configured standalone: tools/render-factory-kit/CMakeLists.txt.
option(OSDM_BUILD_KIT_TOOL "Build the offline factory-kit render tool (dev only)" OFF)
if(OSDM_BUILD_KIT_TOOL)
    add_subdirectory(tools/render-factory-kit)
    return()
endif()

juce_add_plugin(O-simpleDrumMachine
    COMPANY_NAME "${OUARICON_COMPANY_NAME}"
    PLUGIN_MANUFACTURER_CODE ${OUARICON_MANUFACTURER_CODE}
    PLUGIN_CODE OsDm
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "O-simpleDrumMachine${OUARICON_DEV_SUFFIX}"
    VERSION "${OSIMPLEDRUMMACHINE_VERSION}"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    NEEDS_WEB_BROWSER TRUE
    NEEDS_WEBVIEW2 TRUE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
)

# Source files
target_sources(O-simpleDrumMachine
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/InfoRevision.h
        Source/StateCodec.cpp
        Source/StateCodec.h
        Source/ParamIDs.h
        # Stage 2.1 engine (ouaricon_add_processor_console picks up every .cpp
        # here except PluginEditor, so the test consoles compile them too).
        Source/dsp/SincTables.cpp
        Source/dsp/SincTables.h
        Source/dsp/SampleData.cpp
        Source/dsp/SampleData.h
        Source/dsp/DrumEngine.cpp
        Source/dsp/DrumEngine.h
        # Stage 2.3 sample pool: loader, reaper, embedded state (also picked
        # up by both test consoles).
        Source/dsp/SamplePool.cpp
        Source/dsp/SamplePool.h
)

# Include paths
target_include_directories(O-simpleDrumMachine
    PRIVATE
        Source
)

# webview-drop-streaming 1.0.0: copies webview-drop-streaming.js into
# Source/ui/public/modules/ at configure time (gitignored) and puts the
# header-only SessionManager on the include path. LIVE in Stage 1: index.html
# imports the JS statically, so without it the page is blank (RESEARCH Q3).
# CI's sync-ui-modules.js parses this un-commented line. MUST come BEFORE the
# juce_add_binary_data that lists the JS. (No webview-relay-manager.)
ouaricon_add_module(O-simpleDrumMachine webview-drop-streaming)

# WebView UI resources. Distinct NAMESPACE *and* HEADER_NAME (UIBinaryData):
# the factory kit below uses NAMESPACE BinaryData, and two targets in one
# namespace redefine getNamedResource (duplicate-symbol link error).
juce_add_binary_data(O-simpleDrumMachine_UIResources
    NAMESPACE UIBinaryData
    HEADER_NAME UIBinaryData.h
    SOURCES
        # index.html is mockups/v1-ui.html; js/i18n.js is mockups/v1-i18n.js
        # (check-i18n [8]: i18n.js must be embedded AND served).
        Source/ui/public/index.html
        Source/ui/public/js/i18n.js
        Source/ui/public/js/juce/index.js
        Source/ui/public/js/juce/check_native_interop.js
        # Configure-time copy from the module (gitignored).
        Source/ui/public/modules/webview-drop-streaming.js
        # Shared EB Garamond face (modules/ui/eb-garamond 1.0.0).
        # Symbols: ebgaramond_css, EBGaramond{Regular,Italic,Bold}_woff2.
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/css/eb-garamond.css
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Regular.woff2
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Italic.woff2
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Bold.woff2
        # v1.0.1 shared fluted dial stylesheet from the fluted-dial module
        ${CMAKE_SOURCE_DIR}/modules/ui/fluted-dial/css/fluted-dial.css
)

# Required JUCE modules
target_link_libraries(O-simpleDrumMachine
    PRIVATE
        O-simpleDrumMachine_UIResources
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
juce_generate_juce_header(O-simpleDrumMachine)

# Factory kit binary data. MUST come AFTER juce_generate_juce_header.
# Stage 2.1: the lean-808 kit rendered offline by tools/render-factory-kit
# (48 k mono 24-bit FLAC, committed — the plugin never builds Beatmaker).
# factory-kit.json documents the render (voice, params, seed, lengths, bytes;
# "placeholder": true marks the D9 sine stand-ins, which are never committed).
# Symbols are <slug>_flac; IDs are factory:v1/<slug> (kFactoryKit in
# PluginProcessor.cpp). GM order, pad 0 = note 36. Never touch NAMESPACE /
# HEADER_NAME: UIBinaryData is the other namespace.
juce_add_binary_data(O-simpleDrumMachine_Samples
    NAMESPACE BinaryData
    HEADER_NAME BinaryData.h
    SOURCES
        Source/samples/factory-kit.json
        Source/samples/factory/kick.flac            # 36
        Source/samples/factory/sidestick.flac       # 37
        Source/samples/factory/snare.flac           # 38
        Source/samples/factory/clap.flac            # 39
        Source/samples/factory/snare2.flac          # 40
        Source/samples/factory/lowfloortom.flac     # 41
        Source/samples/factory/closedhat.flac       # 42
        Source/samples/factory/highfloortom.flac    # 43
        Source/samples/factory/pedalhat.flac        # 44
        Source/samples/factory/lowtom.flac          # 45
        Source/samples/factory/openhat.flac         # 46
        Source/samples/factory/lowmidtom.flac       # 47
        Source/samples/factory/himidtom.flac        # 48
        Source/samples/factory/crash.flac           # 49
        Source/samples/factory/hightom.flac         # 50
        Source/samples/factory/ride.flac            # 51
)

target_link_libraries(O-simpleDrumMachine PRIVATE O-simpleDrumMachine_Samples)

# Compile definitions. BOTH Windows WebView2 flags are required or the WebView
# silently blanks.
target_compile_definitions(O-simpleDrumMachine
    PUBLIC
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_WEB_BROWSER=1
        JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
        JUCE_USE_CURL=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
)

# Test targets: off by default. Suite-wide option name, deliberately.
# state-check compiles the processor TUs (never PluginEditor*) with
# JUCE_WEB_BROWSER=0; createEditor() is guarded on it.
option(OUARICON_BUILD_TESTS "Build O-simpleDrumMachine test targets" OFF)
if(OUARICON_BUILD_TESTS AND APPLE)
    include(${CMAKE_SOURCE_DIR}/scripts/param-dump/ParamDump.cmake)
    ouaricon_add_processor_console(O-simpleDrumMachine ${CMAKE_CURRENT_SOURCE_DIR}/Source
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/state-check/main.cpp state-check)
    # Stage 2.1 DSP probes (H1-H12). ParamDump.cmake forwards every non-juce,
    # non-UIResources plugin link, so O-simpleDrumMachine_Samples (the factory
    # kit) is linked into both consoles.
    ouaricon_add_processor_console(O-simpleDrumMachine ${CMAKE_CURRENT_SOURCE_DIR}/Source
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/render-harness/main.cpp render-harness)

    # Stage 2.3 H23a: AddressSanitizer on the render-harness console ONLY
    # (O-Strata precedent). Configure it in its own build-asan/ tree with
    # SKIP_PLUGINS for every other plugin; never in the shared build/. The
    # define compiles the --only H23a / H23a-nc arms in.
    option(OSDM_HARNESS_ASAN "AddressSanitizer on O-simpleDrumMachine-render-harness only (Stage 2.3 H23a)" OFF)
    if(OSDM_HARNESS_ASAN)
        target_compile_definitions(O-simpleDrumMachine-render-harness PRIVATE OSDM_HARNESS_ASAN=1)
        target_compile_options(O-simpleDrumMachine-render-harness PRIVATE -fsanitize=address -fno-omit-frame-pointer)
        target_link_options(O-simpleDrumMachine-render-harness PRIVATE -fsanitize=address)
    endif()
endif()
