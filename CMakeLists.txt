cmake_minimum_required(VERSION 3.15)
project(StudioPhase12 VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)

if(DEFINED ENV{JUCE_DIR})
    set(JUCE_PATH $ENV{JUCE_DIR})
elseif(WIN32)
    set(JUCE_PATH "C:/Users/aphmi/Documents/JUCE")
else()
    set(JUCE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../../../JUCE")
endif()

add_subdirectory(${JUCE_PATH} ${CMAKE_CURRENT_BINARY_DIR}/JUCE)

juce_add_plugin(StudioPhase12
    COMPANY_NAME "The Physics of Sound"
    BUNDLE_ID "com.thephysicsofsound.studiophase12"
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Phys
    PLUGIN_CODE StP2
    FORMATS VST3
    PRODUCT_NAME "Studio Phase 12")

target_sources(StudioPhase12 PRIVATE PluginEditor.cpp PluginProcessor.cpp)
target_compile_definitions(StudioPhase12 PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(StudioPhase12
    PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC  juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)
