cmake_minimum_required(VERSION 3.22)

project(MagmaFive VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)

# This will download JUCE the first time you configure the build.
# Pinning keeps the project predictable. You may change this tag to a newer JUCE release.
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(MagmaFive
    COMPANY_NAME "Murmer Labs"
    BUNDLE_ID "com.murmerlabs.magmafive"
    PLUGIN_MANUFACTURER_CODE Mrmr
    PLUGIN_CODE MgF5
    FORMATS VST3 Standalone
    PRODUCT_NAME "Magma Five"
    PLUGIN_NAME "Magma Five"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    VST3_CATEGORIES Instrument Synth
)

juce_generate_juce_header(MagmaFive)

target_sources(MagmaFive
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
)

target_compile_definitions(MagmaFive
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(MagmaFive
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
