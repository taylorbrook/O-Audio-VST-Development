# O-simpleSubtractive rt-gate (v1.7.5) — voice-steal allocations (malloc_logger,
# macOS only), ported-vs-stock steal pick and audio, whole-processor
# processBlock allocations.
#
# Same seam as tests/render-harness: createEditor() is unconditional, so the
# WebView editor TU is compiled (JUCE_WEB_BROWSER=1) and the UI BinaryData is
# linked; the gate never opens an editor. Off by default; enable with
# -DOUARICON_BUILD_TESTS=ON.

juce_add_console_app(O-simpleSubtractive-rt-gate
    PRODUCT_NAME "O-simpleSubtractive-rt-gate"
)

target_sources(O-simpleSubtractive-rt-gate PRIVATE
    main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Source/PluginProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Source/PluginEditor.cpp
)

target_include_directories(O-simpleSubtractive-rt-gate PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Source
)

add_dependencies(O-simpleSubtractive-rt-gate O-simpleSubtractive)
target_include_directories(O-simpleSubtractive-rt-gate PRIVATE
    $<TARGET_PROPERTY:O-simpleSubtractive,INCLUDE_DIRECTORIES>
)

target_compile_definitions(O-simpleSubtractive-rt-gate PRIVATE
    JUCE_STANDALONE_APPLICATION=1
    JUCE_USE_CURL=0
    JUCE_WEB_BROWSER=1
    JucePlugin_Build_Standalone=1

    # Same cosmetic macros as tests/render-harness.
    JucePlugin_Name="O-simpleSubtractive"
    JucePlugin_Desc="O-simpleSubtractive"
    JucePlugin_Manufacturer="Ouaricon"
    JucePlugin_ManufacturerCode=0x4f756172
    JucePlugin_PluginCode=0x4f536953
    JucePlugin_VersionString="1.0.0"
    JucePlugin_VersionCode=0x10000
    JucePlugin_IsSynth=1
    JucePlugin_WantsMidiInput=1
    JucePlugin_ProducesMidiOutput=0
    JucePlugin_IsMidiEffect=0
    JucePlugin_EditorRequiresKeyboardFocus=0
)

target_link_libraries(O-simpleSubtractive-rt-gate
    PRIVATE
        O-simpleSubtractive_UIResources
        juce::juce_audio_basics
        juce::juce_audio_devices
        juce::juce_audio_formats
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
        juce::juce_recommended_warning_flags
)
