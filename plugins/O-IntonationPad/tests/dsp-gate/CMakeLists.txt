# O-IntonationPad dsp gate (v2.12.0): envelope timing, table content, oversized host
# blocks, pitch bend, buffer-size independence, voice steals, .kbm import, audio-thread
# allocations. macOS only (malloc_logger hook). See main.cpp for the checks.
#
# Links the plugin's own shared-code library, so it tests the code that ships.
# -fno-access-control: the gate seeds the processor's private juce::Random.

juce_add_console_app(O-IntonationPad-dsp-gate PRODUCT_NAME "O-IntonationPad-dsp-gate")
target_sources(O-IntonationPad-dsp-gate PRIVATE main.cpp)
target_include_directories(O-IntonationPad-dsp-gate PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Source
    $<TARGET_PROPERTY:O-IntonationPad,INCLUDE_DIRECTORIES>)
target_compile_definitions(O-IntonationPad-dsp-gate PRIVATE
    $<TARGET_PROPERTY:O-IntonationPad,COMPILE_DEFINITIONS>)
target_compile_features(O-IntonationPad-dsp-gate PRIVATE cxx_std_17)
target_compile_options(O-IntonationPad-dsp-gate PRIVATE -fno-access-control)
target_link_libraries(O-IntonationPad-dsp-gate PRIVATE O-IntonationPad)
