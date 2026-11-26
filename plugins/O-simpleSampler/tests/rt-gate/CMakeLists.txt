# O-simpleSampler rt-gate (v1.6.4) — voice-steal allocations (malloc_logger,
# macOS only), ported-vs-stock steal pick and audio, whole-processor
# processBlock allocations.
#
# Same seam as tests/render-harness: JUCE_WEB_BROWSER=0, no editor TU, no
# *_UIResources target. Off by default; enable with -DOUARICON_BUILD_TESTS=ON.

juce_add_console_app(O-simpleSampler-rt-gate
    PRODUCT_NAME "O-simpleSampler-rt-gate"
)

target_sources(O-simpleSampler-rt-gate PRIVATE
    main.cpp
    # Share the processor TU; voice/sound are header-only. NO PluginEditor TU
    # (createEditor resolves to GenericAudioProcessorEditor under JUCE_WEB_BROWSER=0).
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Source/PluginProcessor.cpp
)

target_include_directories(O-simpleSampler-rt-gate PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Source
)

add_dependencies(O-simpleSampler-rt-gate O-simpleSampler O-simpleSampler_Samples)
target_include_directories(O-simpleSampler-rt-gate PRIVATE
    $<TARGET_PROPERTY:O-simpleSampler,INCLUDE_DIRECTORIES>
)

target_compile_definitions(O-simpleSampler-rt-gate PRIVATE
    JUCE_STANDALONE_APPLICATION=1
    JUCE_USE_CURL=0
    # Pump the message loop (runDispatchLoopUntil) so the deferred root seed /
    # zero-cross snap AsyncUpdater runs before the armed blocks.
    JUCE_MODAL_LOOPS_PERMITTED=1
    JUCE_WEB_BROWSER=0
    JucePlugin_Build_Standalone=1

    # Same cosmetic macros as tests/render-harness.
    JucePlugin_Name="O-simpleSampler"
    JucePlugin_Desc="O-simpleSampler"
    JucePlugin_Manufacturer="Ouaricon Audio Development"
    JucePlugin_ManufacturerCode=0x4f754476    # 'OuDv'
    JucePlugin_PluginCode=0x4f73536d          # 'OsSm'
    JucePlugin_VersionString="0.1.0"
    JucePlugin_VersionCode=0x000100
    JucePlugin_IsSynth=1
    JucePlugin_WantsMidiInput=1
    JucePlugin_ProducesMidiOutput=0
    JucePlugin_IsMidiEffect=0
    JucePlugin_EditorRequiresKeyboardFocus=0
)

target_link_libraries(O-simpleSampler-rt-gate
    PRIVATE
        O-simpleSampler_Samples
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
