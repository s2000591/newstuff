cmake_minimum_required(VERSION 3.22)
project(Newstuff VERSION 0.4.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Staattinen MSVC-ajonaikainen kirjasto: Visual C++ -uudelleenjakelua ei tarvita
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

option(NS_BUILD_TESTS "Build instrument tests (no JUCE)" OFF)
option(NS_BUILD_SNAPSHOT "Build UI snapshot tool" OFF)

# yhteinen kirjasto (git submodule)
set(KIRJASTO ${CMAKE_CURRENT_SOURCE_DIR}/lib/kirjasto/include)
if(NOT EXISTS ${KIRJASTO}/Modulators.h)
    message(FATAL_ERROR "Kirjasto puuttuu tai on vanha: aja  git submodule update --init")
endif()

if(NS_BUILD_TESTS)
    add_executable(SynthTest tests/SynthTest.cpp)
    target_include_directories(SynthTest PRIVATE ${KIRJASTO})
    return()
endif()

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.17-security
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

function(ns_common NAME)
    target_include_directories(${NAME} PRIVATE ${KIRJASTO})
    target_compile_definitions(${NAME} PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0)
    target_link_libraries(${NAME}
        PRIVATE juce::juce_audio_utils
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
endfunction()

# synth_plugin(<nimi> <koodi> <hakemisto>): syntikkarunko, ääni hakemistosta Source/<hakemisto>
function(synth_plugin NAME CODE DIR)
    juce_add_plugin(${NAME}
        COMPANY_NAME "Attic Workshop"
        PRODUCT_NAME "${NAME}"
        IS_SYNTH TRUE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE
        PLUGIN_MANUFACTURER_CODE S2k5
        PLUGIN_CODE ${CODE}
        VST3_CATEGORIES Instrument Synth
        FORMATS VST3)
    target_sources(${NAME} PRIVATE
        Source/${DIR}/Plugin.cpp
        Source/Synth/SynthProcessor.cpp
        Source/Synth/SynthEditor.cpp
        Source/Synth/SynthLook.cpp)
    ns_common(${NAME})
    file(APPEND "${CMAKE_BINARY_DIR}/instruments.txt" "${NAME}\n")
endfunction()

file(WRITE "${CMAKE_BINARY_DIR}/instruments.txt" "")
include(${CMAKE_CURRENT_SOURCE_DIR}/Synths.cmake)

# käyttöliittymän kuvakaappaukset (kehitysapu, ei Windows-buildissa)
if(NS_BUILD_SNAPSHOT)
    juce_add_console_app(Snapshot PRODUCT_NAME "Snapshot")
    target_sources(Snapshot PRIVATE tools/Snapshot.cpp Source/Synth/SynthLook.cpp)
    if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/Source/Synth/SynthProcessor.cpp)
        target_sources(Snapshot PRIVATE Source/Synth/SynthProcessor.cpp Source/Synth/SynthEditor.cpp)
    endif()
    target_include_directories(Snapshot PRIVATE ${KIRJASTO})
    target_compile_definitions(Snapshot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_VersionString="dev")
    target_link_libraries(Snapshot PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()
