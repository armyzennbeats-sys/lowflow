cmake_minimum_required(VERSION 3.22)

project(LowFlow VERSION 2.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(LOWFLOW_JUCE_DIR "" CACHE PATH "Path to a local JUCE checkout")
if(LOWFLOW_JUCE_DIR)
    add_subdirectory(${LOWFLOW_JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.7
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
    set(LOWFLOW_FORMATS VST3 AU Standalone)
else()
    set(LOWFLOW_FORMATS VST3 Standalone)
endif()

juce_add_plugin(LowFlow
    PRODUCT_NAME "LowFlow"
    COMPANY_NAME "World Is Bond"
    BUNDLE_ID "com.lowroll.lowflow"
    PLUGIN_MANUFACTURER_CODE Lwrl
    PLUGIN_CODE LwF1
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    ICON_BIG Resources/app_icon.png
    FORMATS ${LOWFLOW_FORMATS})

juce_add_binary_data(LowFlowAssets
    HEADER_NAME BinaryData.h
    NAMESPACE BinaryData
    SOURCES Resources/wordmark.png Resources/icon.png Resources/fonts/Yellowtail-Regular.ttf)

target_sources(LowFlow PRIVATE
    Source/Presets.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(LowFlow PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_VST3_EMULATE_MIDI_CC_WITH_PARAMETERS=1)

target_link_libraries(LowFlow
    PRIVATE
        LowFlowAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
