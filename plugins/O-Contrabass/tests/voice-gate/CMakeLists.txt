# O-Contrabass voice gate (v1.13.0): pitch survives control moves, CC11, sample
# rate range, mono sum, pitch-wheel range. Built only with
# -DOUARICON_BUILD_TESTS=ON. See main.cpp for the checks.

juce_add_console_app(O-Contrabass-voice-gate PRODUCT_NAME "O-Contrabass-voice-gate")

target_sources(O-Contrabass-voice-gate PRIVATE
    main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Source/PluginProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Source/BowedContrabassVoice.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Source/DSP/WaveguideString.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Source/DSP/BodyResonator.cpp
    ${CMAKE_SOURCE_DIR}/modules/tuning/scala-tuning-engine/cpp/TuningEngine.cpp
    ${CMAKE_SOURCE_DIR}/modules/tuning/scala-tuning-engine/cpp/ScaleGenerator.cpp
    ${CMAKE_SOURCE_DIR}/modules/tuning/scala-tuning-engine/cpp/EmbeddedTunings.cpp
    ${CMAKE_SOURCE_DIR}/modules/tuning/scala-tuning-engine/cpp/TuningExporter.cpp
    ${CMAKE_SOURCE_DIR}/modules/tuning/note-expression/cpp/NoteExpression.cpp
)

target_include_directories(O-Contrabass-voice-gate PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Source
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Source/DSP
    ${CMAKE_SOURCE_DIR}/modules/tuning/scala-tuning-engine/cpp
    ${CMAKE_SOURCE_DIR}/modules/tuning/note-expression/cpp
)

add_dependencies(O-Contrabass-voice-gate O-Contrabass)
target_include_directories(O-Contrabass-voice-gate PRIVATE
    $<TARGET_PROPERTY:O-Contrabass,INCLUDE_DIRECTORIES>
)

target_compile_definitions(O-Contrabass-voice-gate PRIVATE
    JUCE_STANDALONE_APPLICATION=1
    JUCE_USE_CURL=0
    JUCE_WEB_BROWSER=0
    JucePlugin_Build_Standalone=1
    JucePlugin_Name="O-Contrabass"
    JucePlugin_Desc="O-Contrabass"
    JucePlugin_Manufacturer="Ouaricon"
    JucePlugin_ManufacturerCode=0x4f756172
    JucePlugin_PluginCode=0x4f436273
    JucePlugin_VersionString="1.0.0"
    JucePlugin_VersionCode=0x10000
    JucePlugin_IsSynth=1
    JucePlugin_WantsMidiInput=1
    JucePlugin_ProducesMidiOutput=0
    JucePlugin_IsMidiEffect=0
    JucePlugin_EditorRequiresKeyboardFocus=0
)

target_link_libraries(O-Contrabass-voice-gate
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
ouaricon_add_module(O-Contrabass-voice-gate bow-friction)
