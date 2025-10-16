cmake_minimum_required(VERSION 3.22)

project(BetterPhase VERSION 1.0.0)


# Add JUCE as a subdirectory (assumes JUCE is in a 'JUCE' folder)
add_subdirectory(ext/juce)
cmake_minimum_required(VERSION 3.15)

project(RatioTune VERSION 1.0.0)


set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


# Plugin formats to build
juce_add_plugin(RatioTune
    COMPANY_NAME "YourCompany"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PLUGIN_MANUFACTURER_CODE Ycom
    PLUGIN_CODE Rtun
    FORMATS AU VST3 Standalone
    PRODUCT_NAME "RatioTune")

juce_generate_juce_header(RatioTune)

# Source files
target_sources(RatioTune
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/RatioSynthVoice.cpp)

target_include_directories(RatioTune
    PRIVATE
        Source
)


target_compile_definitions(RatioTune
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(RatioTune
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)