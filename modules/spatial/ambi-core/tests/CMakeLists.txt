# ambi-core module tests — standalone console app (AC-1 ... AC-8 + negative controls).
#
#   cmake -S modules/spatial/ambi-core/tests -B build/ambi-core-tests -G Ninja -DCMAKE_BUILD_TYPE=Release
#   ninja -C build/ambi-core-tests && build/ambi-core-tests/ambi-core-tests_artefacts/Release/ambi-core-tests
#
# Exit 0 iff all eight checks pass AND all eight negative controls fail.
# Configure under build/ (gitignored); a build-ambi-core-tests/ dir at the repo
# root would show up in `git status` of the shared checkout.
#
# JUCE is found from $JUCE_DIR, else the root CMakeLists' platform fallbacks.
# Only juce_audio_processors_headless is linked (AmbiBusLayout.h: AudioProcessor::
# BusesLayout / BusesProperties, AudioChannelSet) — no GUI module in the app.
#
# AC-4 oracle: plugins/O-simpleAmbisonics/Source/dsp/ShRotator.h, included
# READ-ONLY by path (SYSTEM, so its warnings are not this module's). Never edited.

cmake_minimum_required(VERSION 3.22)
project(ambi_core_tests VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT COMMAND juce_add_console_app)
    if(DEFINED ENV{JUCE_DIR})
        add_subdirectory($ENV{JUCE_DIR} JUCE)
    elseif(WIN32)
        add_subdirectory(C:/JUCE JUCE)
    else()
        add_subdirectory(/Users/taylorbrook/JUCE JUCE)
    endif()
endif()

juce_add_console_app(ambi-core-tests PRODUCT_NAME "ambi-core-tests")

target_sources(ambi-core-tests PRIVATE ambi_core_tests.cpp)

target_include_directories(ambi-core-tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../testkit
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_include_directories(ambi-core-tests SYSTEM PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../plugins/O-simpleAmbisonics/Source/dsp
)

target_compile_definitions(ambi-core-tests PRIVATE
    JUCE_STANDALONE_APPLICATION=1
    JUCE_USE_CURL=0
    JUCE_WEB_BROWSER=0
)

target_link_libraries(ambi-core-tests
    PRIVATE
        juce::juce_audio_processors_headless
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)
