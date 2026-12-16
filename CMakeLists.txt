cmake_minimum_required(VERSION 3.22)
project(PM82 VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Use a local JUCE copy if given (-DJUCE_DIR=...), otherwise download it.
if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.15
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
    set(PM_FORMATS AU VST3)
else()
    set(PM_FORMATS VST3)
endif()

juce_add_plugin(PM82
    COMPANY_NAME "Pianoman Productions"
    COMPANY_WEBSITE "https://castaspell.biz"
    BUNDLE_ID com.pianomanproductions.pm82
    PLUGIN_MANUFACTURER_CODE Pman
    PLUGIN_CODE Pm82
    FORMATS ${PM_FORMATS}
    PRODUCT_NAME "PM82"
    DESCRIPTION "Synth with stab chords in key, presets and your own samples"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    VST3_CATEGORIES Instrument Synth
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(PM82Assets SOURCES Resources/pianoman_logo.png)

target_sources(PM82 PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/SynthEngine.cpp Source/Presets.cpp Source/FxChain.cpp
   )

target_compile_definitions(PM82 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
   )

target_link_libraries(PM82
    PRIVATE juce::juce_audio_utils juce::juce_dsp PM82Assets
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# Optional tests: -DPM82_TESTS=ON
option(PM82_TESTS "Build tests" OFF)
if(PM82_TESTS)
    juce_add_console_app(PM82EngineTests PRODUCT_NAME "PM82EngineTests")
    target_sources(PM82EngineTests PRIVATE tools/EngineTests.cpp Source/SynthEngine.cpp Source/Presets.cpp Source/FxChain.cpp)
    target_link_libraries(PM82EngineTests PRIVATE juce::juce_audio_basics juce::juce_recommended_config_flags)

    juce_add_console_app(PM82PluginTests PRODUCT_NAME "PM82PluginTests")
    target_sources(PM82PluginTests PRIVATE tools/PluginTests.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/SynthEngine.cpp Source/Presets.cpp Source/FxChain.cpp)
    target_compile_definitions(PM82PluginTests PRIVATE JucePlugin_Name="PM82" JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(PM82PluginTests PRIVATE juce::juce_audio_utils PM82Assets juce::juce_recommended_config_flags)
endif()
