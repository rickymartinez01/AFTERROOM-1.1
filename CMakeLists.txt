cmake_minimum_required(VERSION 3.22)
project(AFTERROOM VERSION 0.1.1)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(AFTERROOM
    COMPANY_NAME "Ryder Music"
    BUNDLE_ID "com.rydermusic.afterroom"
    PLUGIN_MANUFACTURER_CODE RYDR
    PLUGIN_CODE Aftr
    FORMATS VST3
    PRODUCT_NAME "AFTERROOM"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    VST3_CATEGORIES Fx Reverb
    COPY_PLUGIN_AFTER_BUILD FALSE
)

juce_generate_juce_header(AFTERROOM)

target_sources(AFTERROOM PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
)

target_compile_features(AFTERROOM PRIVATE cxx_std_17)
target_compile_definitions(AFTERROOM PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
)
target_link_libraries(AFTERROOM PRIVATE
    juce::juce_audio_basics
    juce::juce_audio_processors
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_gui_basics
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)
