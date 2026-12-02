cmake_minimum_required(VERSION 3.22)
project(Opus17 VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
if (DEFINED JUCE_LOCAL_DIR)
    add_subdirectory(${JUCE_LOCAL_DIR} juce)
else()
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 7.0.12 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(Opus17
    COMPANY_NAME "78Hz"
    PRODUCT_NAME "Opus 17"
    PLUGIN_MANUFACTURER_CODE O78H
    PLUGIN_CODE O17a
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument
    VST3_AUTO_MANIFEST FALSE
    FORMATS VST3 Standalone)

# The Lyddington impulse response (OpenAIR) is not in the repository until its licence is confirmed.
# If resources/lyddington_ortf.wav is present at build time it is built in; otherwise the plugin
# starts dry and an impulse response is loaded from disk on the Room page.
set(O17_IR ${CMAKE_CURRENT_SOURCE_DIR}/resources/lyddington_ortf.wav)
if (EXISTS ${O17_IR})
    juce_add_binary_data(Opus17Data SOURCES ${O17_IR})
    target_link_libraries(Opus17 PRIVATE Opus17Data)
    target_compile_definitions(Opus17 PRIVATE O17_HAS_BUILTIN_IR=1)
else()
    target_compile_definitions(Opus17 PRIVATE O17_HAS_BUILTIN_IR=0)
endif()

target_sources(Opus17 PRIVATE
    plugin/PluginProcessor.cpp
    plugin/PluginEditor.cpp)

target_include_directories(Opus17 PRIVATE engine plugin)

target_compile_definitions(Opus17 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

if (UNIX AND NOT APPLE)
    target_compile_definitions(Opus17 PUBLIC JUCE_ALSA=0 JUCE_JACK=0)
endif()

target_link_libraries(Opus17
    PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

option(O17_TESTS "Build the headless plugin test" OFF)
if (O17_TESTS)
    juce_add_console_app(Opus17Test PRODUCT_NAME "Opus17Test")
    target_sources(Opus17Test PRIVATE tools/plugintest.cpp plugin/PluginProcessor.cpp plugin/PluginEditor.cpp)
    target_include_directories(Opus17Test PRIVATE engine plugin)
    target_compile_definitions(Opus17Test PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_ALSA=0 JUCE_JACK=0)
    if (EXISTS ${O17_IR})
        target_link_libraries(Opus17Test PRIVATE Opus17Data)
        target_compile_definitions(Opus17Test PRIVATE O17_HAS_BUILTIN_IR=1)
    else()
        target_compile_definitions(Opus17Test PRIVATE O17_HAS_BUILTIN_IR=0)
    endif()
    target_link_libraries(Opus17Test PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endif()
