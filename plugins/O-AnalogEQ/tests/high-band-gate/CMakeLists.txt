# O-AnalogEQ high-band gate (finding O-AnalogEQ-1). See main.cpp.
#
# Console app around PluginProcessor.cpp alone. It generates its own JuceHeader,
# so building it does not build the plugin.
#
#   cmake -S . -B <build> -G Ninja -DCMAKE_BUILD_TYPE=Release -DOUARICON_BUILD_TESTS=ON
#   ninja -C <build> O-AnalogEQ-high-band-gate

juce_add_console_app(O-AnalogEQ-high-band-gate
    PRODUCT_NAME "O-AnalogEQ-high-band-gate"
)

juce_generate_juce_header(O-AnalogEQ-high-band-gate)

target_sources(O-AnalogEQ-high-band-gate PRIVATE
    main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Source/PluginProcessor.cpp
)

target_include_directories(O-AnalogEQ-high-band-gate PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Source
    ${CMAKE_SOURCE_DIR}/modules/persistence/preset-manager/cpp
)

target_compile_definitions(O-AnalogEQ-high-band-gate PRIVATE
    JUCE_STANDALONE_APPLICATION=1
    JUCE_USE_CURL=0
    JUCE_WEB_BROWSER=0
    JucePlugin_Build_Standalone=1
    JucePlugin_Name="O-AnalogEQ"
    JucePlugin_Desc="O-AnalogEQ"
    JucePlugin_Manufacturer="Ouaricon"
    JucePlugin_ManufacturerCode=0x4f756172
    JucePlugin_PluginCode=0x4f754145
    JucePlugin_VersionString="${OAEQ_VERSION}"
    JucePlugin_IsSynth=0
    JucePlugin_WantsMidiInput=0
    JucePlugin_ProducesMidiOutput=0
    JucePlugin_IsMidiEffect=0
    JucePlugin_EditorRequiresKeyboardFocus=0
)

target_link_libraries(O-AnalogEQ-high-band-gate
    PRIVATE
        juce::juce_audio_basics
        juce::juce_audio_formats
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_core
        juce::juce_data_structures
        juce::juce_dsp
        juce::juce_events
        juce::juce_graphics
        juce::juce_gui_basics
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)
