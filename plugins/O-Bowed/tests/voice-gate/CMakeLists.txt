# O-Bowed voice gate (v1.10.7): voice stealing, release hand-back, CC11 through
# zero, audio-thread allocations. macOS only (malloc_logger hook). Built only with
# -DOUARICON_BUILD_TESTS=ON. See main.cpp for the checks.

juce_add_console_app(O-Bowed-voice-gate PRODUCT_NAME "O-Bowed-voice-gate")

target_sources(O-Bowed-voice-gate PRIVATE
    main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Source/PluginProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Source/BowedStringVoice.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Source/DSP/WaveguideString.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Source/DSP/BodyResonator.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Source/DSP/SympatheticStringEngine.cpp
    ${CMAKE_SOURCE_DIR}/modules/tuning/scala-tuning-engine/cpp/TuningEngine.cpp
    ${CMAKE_SOURCE_DIR}/modules/tuning/scala-tuning-engine/cpp/ScaleGenerator.cpp
    ${CMAKE_SOURCE_DIR}/modules/tuning/scala-tuning-engine/cpp/EmbeddedTunings.cpp
    ${CMAKE_SOURCE_DIR}/modules/tuning/scala-tuning-engine/cpp/TuningExporter.cpp
    ${CMAKE_SOURCE_DIR}/modules/tuning/note-expression/cpp/NoteExpression.cpp
)

target_include_directories(O-Bowed-voice-gate PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Source
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Source/DSP
    ${CMAKE_SOURCE_DIR}/modules/tuning/scala-tuning-engine/cpp
    ${CMAKE_SOURCE_DIR}/modules/tuning/note-expression/cpp
    ${CMAKE_SOURCE_DIR}/modules/persistence/preset-manager/cpp
)

add_dependencies(O-Bowed-voice-gate O-Bowed)
target_include_directories(O-Bowed-voice-gate PRIVATE
    $<TARGET_PROPERTY:O-Bowed,INCLUDE_DIRECTORIES>
)

target_compile_definitions(O-Bowed-voice-gate PRIVATE
    JUCE_STANDALONE_APPLICATION=1
    JUCE_USE_CURL=0
    JUCE_WEB_BROWSER=0
    JucePlugin_Build_Standalone=1
    JucePlugin_Name="O-Bowed"
    JucePlugin_Desc="O-Bowed"
    JucePlugin_Manufacturer="Ouaricon"
    JucePlugin_ManufacturerCode=0x4f756172
    JucePlugin_PluginCode=0x4f427764
    JucePlugin_VersionString="1.0.0"
    JucePlugin_VersionCode=0x10000
    JucePlugin_IsSynth=1
    JucePlugin_WantsMidiInput=1
    JucePlugin_ProducesMidiOutput=0
    JucePlugin_IsMidiEffect=0
    JucePlugin_EditorRequiresKeyboardFocus=0
)

target_link_libraries(O-Bowed-voice-gate
    PRIVATE
        juce::juce_audio_basics
        juce::juce_audio_devices
        juce::juce_audio_formats
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_core
        juce::juce_data_structures
        juce::juce_dsp
        juce::juce_events
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

include(${CMAKE_SOURCE_DIR}/modules/cmake/OuariconModules.cmake)
ouaricon_add_module(O-Bowed-voice-gate bow-friction)
