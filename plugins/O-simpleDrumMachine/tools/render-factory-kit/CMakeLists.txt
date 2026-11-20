# osdm-render-factory-kit — OFFLINE dev tool that renders the O-simpleDrumMachine
# factory kit (16 one-shots, lean 808) from the O-simpleBeatmaker voice structs
# plus two tool-only voices (Rim, Cymbal). Output: 16 x 24-bit FLAC +
# factory-kit.json under ../../Source/samples/, or an audition WAV under ./out/.
#
# NOT part of the plugin build. Two ways to configure it, both in their OWN
# build dir (never the shared build/):
#
#   1. Standalone (recommended — configures JUCE + this tool only):
#        cmake -S plugins/O-simpleDrumMachine/tools/render-factory-kit -B <dir> -G Ninja
#        cmake --build <dir> --target osdm-render-factory-kit
#
#   2. Through the repo root (configures every plugin):
#        cmake -S . -B <dir> -G Ninja -DOSDM_BUILD_KIT_TOOL=ON -DOUARICON_BUILD_TESTS=OFF
#      The plugin CMakeLists adds this directory and then returns early, so the
#      plugin's _Samples target never asks for FLACs that don't exist yet.
#
# O-simpleBeatmaker/Source is included READ-ONLY. Never modify Beatmaker.
# Every path here is CMAKE_CURRENT_SOURCE_DIR-relative (CMAKE_SOURCE_DIR is the
# repo root in mode 2 and this directory in mode 1).

cmake_minimum_required(VERSION 3.22)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    # Mode 1: top-level project. JUCE lookup mirrors the repo root CMakeLists.
    project(osdm-render-factory-kit VERSION 1.0.0 LANGUAGES C CXX)

    if(APPLE)
        set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS deployment version")
    endif()

    if(DEFINED JUCE_DIR)
        add_subdirectory(${JUCE_DIR} JUCE)
    elseif(DEFINED ENV{JUCE_DIR})
        add_subdirectory($ENV{JUCE_DIR} JUCE)
    elseif(WIN32)
        add_subdirectory(C:/JUCE JUCE)
    else()
        add_subdirectory(/Users/taylorbrook/JUCE JUCE)
    endif()
endif()

get_filename_component(OSDM_PLUGIN_DIR    "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
get_filename_component(OSDM_BEATMAKER_DIR "${OSDM_PLUGIN_DIR}/../O-simpleBeatmaker" ABSOLUTE)
set(OSDM_BEATMAKER_SOURCE "${OSDM_BEATMAKER_DIR}/Source")

if(NOT EXISTS "${OSDM_BEATMAKER_SOURCE}/DrumVoiceEngine.h")
    message(FATAL_ERROR
        "osdm-render-factory-kit: ${OSDM_BEATMAKER_SOURCE}/DrumVoiceEngine.h not found.")
endif()

# Bake the Beatmaker version the voices come from (recorded in factory-kit.json).
file(STRINGS "${OSDM_BEATMAKER_DIR}/CMakeLists.txt" _osdm_bm_version_line
     REGEX "^set\\(OSIMPLEBEATMAKER_VERSION")
string(REGEX MATCH "[0-9]+\\.[0-9]+\\.[0-9]+" OSDM_BEATMAKER_VERSION "${_osdm_bm_version_line}")

if(NOT OSDM_BEATMAKER_VERSION)
    message(FATAL_ERROR
        "osdm-render-factory-kit: could not read OSIMPLEBEATMAKER_VERSION from "
        "${OSDM_BEATMAKER_DIR}/CMakeLists.txt")
endif()

# Baked, absolute output locations.
#   OSDM_KIT_OUT_DIR      : <slug>.flac files; factory-kit.json goes in its PARENT.
#   OSDM_AUDITION_OUT_DIR : audition.wav (gitignored out/).
get_filename_component(OSDM_KIT_OUT_DIR      "${OSDM_PLUGIN_DIR}/Source/samples/factory" ABSOLUTE)
get_filename_component(OSDM_AUDITION_OUT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/out" ABSOLUTE)

juce_add_console_app(osdm-render-factory-kit
    PRODUCT_NAME osdm-render-factory-kit
)

target_sources(osdm-render-factory-kit
    PRIVATE
        main.cpp
        ToolVoices.h
)

target_include_directories(osdm-render-factory-kit
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${OSDM_BEATMAKER_SOURCE}
)

target_link_libraries(osdm-render-factory-kit
    PRIVATE
        juce::juce_audio_basics
        juce::juce_audio_formats
        juce::juce_core
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

# DrumVoiceEngine.h / BeatmakerIDs.h / fastSine.h include <JuceHeader.h>, and
# Beatmaker's Source/ has none of its own, so this generated one is used.
juce_generate_juce_header(osdm-render-factory-kit)

target_compile_definitions(osdm-render-factory-kit
    PRIVATE
        JUCE_USE_FLAC=1
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        OSDM_BEATMAKER_VERSION="${OSDM_BEATMAKER_VERSION}"
        OSDM_KIT_OUT_DIR="${OSDM_KIT_OUT_DIR}"
        OSDM_AUDITION_OUT_DIR="${OSDM_AUDITION_OUT_DIR}"
)

message(STATUS "osdm-render-factory-kit: Beatmaker ${OSDM_BEATMAKER_VERSION}, kit -> ${OSDM_KIT_OUT_DIR}")
