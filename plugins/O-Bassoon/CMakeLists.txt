cmake_minimum_required(VERSION 3.15)

include(${CMAKE_SOURCE_DIR}/modules/cmake/OuariconModules.cmake)

# O-Bassoon - Modal Synthesis Bassoon (Microtonal Long-Tone Synthesizer)
# Stage 1 (Foundation): silent shell with APVTS, headless TuningEngine + NE drain.
# First audio: Phase 2.1.
juce_add_plugin(O-Bassoon
    COMPANY_NAME "${OUARICON_COMPANY_NAME}"
    PLUGIN_MANUFACTURER_CODE ${OUARICON_MANUFACTURER_CODE}
    PLUGIN_CODE OBsn
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "O-Bassoon${OUARICON_DEV_SUFFIX}"
    VERSION "1.7.2"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    NEEDS_WEB_BROWSER TRUE
    NEEDS_WEBVIEW2 TRUE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
)

# Source files
target_sources(O-Bassoon
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/BassoonSound.h
        Source/BassoonVoice.h
        Source/BassoonVoice.cpp
        Source/BassoonSynthesiser.h     # Phase 2.4 — voice manager subclass with active-cap (FUNC-02)
        Source/BassoonSynthesiser.cpp   # Header-inline override; .cpp pair per Phase 2.3 convention
        Source/ModeBank.h
        Source/ModeBank.cpp
        Source/HarmonicDrive.h   # v1.7.0 — periodic excitation
        Source/Exciter.h         # Onset burst (attack character)
        Source/Exciter.cpp
        Source/Vibrato.h         # Phase 2.3 — per-voice sine LFO + onset envelope
        Source/Vibrato.cpp
        Source/NoiseExciter.h    # Phase 2.3 — per-voice continuous filtered-noise excitation
        Source/NoiseExciter.cpp
        Source/FactoryPresets.h  # Stage 4 — 4 ROADMAP factory presets
        Source/FactoryPresets.cpp
        # Tuning module files (referenced from shared module)
        ${CMAKE_SOURCE_DIR}/modules/tuning/scala-tuning-engine/cpp/TuningEngine.cpp
        ${CMAKE_SOURCE_DIR}/modules/tuning/scala-tuning-engine/cpp/ScaleGenerator.cpp
        ${CMAKE_SOURCE_DIR}/modules/tuning/scala-tuning-engine/cpp/EmbeddedTunings.cpp
        ${CMAKE_SOURCE_DIR}/modules/tuning/scala-tuning-engine/cpp/TuningExporter.cpp
)

# VST3 Note Expression microtonal support (Dorico) — D1: ouaricon_add_module ONLY
ouaricon_add_module(O-Bassoon note-expression)

# Include paths
target_include_directories(O-Bassoon
    PRIVATE
        Source
        ${CMAKE_SOURCE_DIR}/modules/tuning/scala-tuning-engine/cpp
        ${CMAKE_SOURCE_DIR}/modules/persistence/preset-manager/cpp
)

# Required JUCE modules
target_link_libraries(O-Bassoon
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
juce_generate_juce_header(O-Bassoon)

# WebView UI Resources (Stage 3 — Pattern A: tuning-panel.{js,css} referenced from
# shared module path, NOT copied per-plugin, so upstream fixes propagate without re-copy)
juce_add_binary_data(O-Bassoon_UIResources
    SOURCES
        Resources/ui/index.html
        # v1.1.0 — the label table. EMBEDDED here AND served from a
        # getResource() branch in PluginEditor.cpp, in the same commit. A file
        # embedded but not served, or served but not embedded, is a 404 that
        # presents as a page stuck in English and nothing else; check-i18n
        # assertion 8 exists for exactly this pair.
        Resources/ui/js/i18n.js
        Resources/ui/js/juce/index.js
        Resources/ui/js/juce/check_native_interop.js
        Resources/ui/img/fern.png
        ${CMAKE_SOURCE_DIR}/modules/tuning/scala-tuning-engine/js/tuning-panel.js
        ${CMAKE_SOURCE_DIR}/modules/tuning/scala-tuning-engine/snippets/tuning-panel.css
        # v1.6.0 - bundled EB Garamond, direct embed from the shared module;
        # served by four getResource branches in PluginEditor.cpp.
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/css/eb-garamond.css
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Regular.woff2
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Italic.woff2
        ${CMAKE_SOURCE_DIR}/modules/ui/eb-garamond/fonts/EBGaramond-Bold.woff2
        # v1.6.3 shared fluted dial stylesheet from the fluted-dial module
        ${CMAKE_SOURCE_DIR}/modules/ui/fluted-dial/css/fluted-dial.css
)

target_link_libraries(O-Bassoon
    PRIVATE
        O-Bassoon_UIResources
)

# Compile definitions
target_compile_definitions(O-Bassoon
    PUBLIC
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_WEB_BROWSER=1
        JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
        JUCE_USE_CURL=0
)

# Test targets — off by default, enable with -DOUARICON_BUILD_TESTS=ON.
# Suite-wide cache option (same name as the other plugins' gates, deliberately).
option(OUARICON_BUILD_TESTS "Build O-Bassoon test targets" OFF)

if(OUARICON_BUILD_TESTS)
    # Runtime parameter inventory (scripts/param-dump). A regex over
    # createParameterLayout() is not authoritative: IDs can be concatenated and
    # parameters can come from a factory lambda. Only a walk of
    # AudioProcessor::getParameters() on a constructed processor sees the real set.
    include(${CMAKE_SOURCE_DIR}/scripts/param-dump/ParamDump.cmake)
    ouaricon_add_param_dump(O-Bassoon ${CMAKE_CURRENT_SOURCE_DIR}/Source)

    # v1.7.0: voicing gate (held level, register, Tone, Breath, velocity, CC2,
    # clicks, headroom, factory preset refresh) on the real processor.
    ouaricon_add_processor_console(O-Bassoon ${CMAKE_CURRENT_SOURCE_DIR}/Source
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/voicing-gate/main.cpp voicing-gate)

    # v1.6.2: RT gate (voice-steal allocations + ported-vs-stock steal pick).
    # macOS only: malloc_logger hook.
    if(APPLE)
        juce_add_console_app(O-Bassoon-rt-gate PRODUCT_NAME "O-Bassoon-rt-gate")
        target_sources(O-Bassoon-rt-gate PRIVATE
            tests/rt-gate/main.cpp
            Source/BassoonVoice.cpp
            Source/ModeBank.cpp
            Source/Exciter.cpp
            Source/Vibrato.cpp
            Source/NoiseExciter.cpp
            ${CMAKE_SOURCE_DIR}/modules/tuning/scala-tuning-engine/cpp/TuningEngine.cpp
            ${CMAKE_SOURCE_DIR}/modules/tuning/scala-tuning-engine/cpp/ScaleGenerator.cpp
            ${CMAKE_SOURCE_DIR}/modules/tuning/scala-tuning-engine/cpp/EmbeddedTunings.cpp
            ${CMAKE_SOURCE_DIR}/modules/tuning/note-expression/cpp/NoteExpression.cpp)
        target_include_directories(O-Bassoon-rt-gate PRIVATE
            Source
            $<TARGET_PROPERTY:O-Bassoon,INCLUDE_DIRECTORIES>)
        add_dependencies(O-Bassoon-rt-gate O-Bassoon)
        target_compile_definitions(O-Bassoon-rt-gate PRIVATE
            JUCE_STANDALONE_APPLICATION=1 JUCE_USE_CURL=0 JUCE_WEB_BROWSER=0)
        target_link_libraries(O-Bassoon-rt-gate PRIVATE
            juce::juce_audio_basics juce::juce_audio_devices juce::juce_audio_formats
            juce::juce_audio_processors juce::juce_audio_utils juce::juce_core
            juce::juce_data_structures juce::juce_dsp juce::juce_events
            juce::juce_graphics juce::juce_gui_basics juce::juce_gui_extra
            PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
    endif()
endif()
