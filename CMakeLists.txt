# © 2026 Danvion Michael Grant — all rights reserved
# CMakeLists.txt — builds Custom Arp as a VST3 (Windows/macOS/Linux), AU (macOS) and a Standalone app.

cmake_minimum_required(VERSION 3.22)
project(CustomArp VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal binary on macOS")

# Use a local JUCE checkout if there is one next to this file, otherwise download it.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory(JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.4
        GIT_SHALLOW    ON)
    FetchContent_MakeAvailable(JUCE)
endif()

set(ARP_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND ARP_FORMATS AU)
endif()

juce_add_plugin(CustomArp
    COMPANY_NAME                "Danvion Michael Grant"
    # Plain ASCII here: this string goes into the Windows resource file, which can reject other characters.
    COMPANY_COPYRIGHT           "Copyright (c) 2026 Danvion Michael Grant - all rights reserved"
    BUNDLE_ID                   com.dmgrant.customarp
    PLUGIN_MANUFACTURER_CODE    Dmgr
    PLUGIN_CODE                 Carp
    PRODUCT_NAME                "Custom Arp"
    FORMATS                     ${ARP_FORMATS}
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           TRUE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES             Instrument Synth
    AU_MAIN_TYPE                kAudioUnitType_MusicDevice
    COPY_PLUGIN_AFTER_BUILD     FALSE)

target_sources(CustomArp PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(CustomArp PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(CustomArp
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Unit test for the pattern engine (no JUCE needed): cmake --build build --target ArpEngineTest
add_executable(ArpEngineTest Tests/ArpEngineTest.cpp)
target_include_directories(ArpEngineTest PRIVATE Source)

# Optional: run the real plugin in a fake host to check timing.
#   cmake -B build -DARP_BUILD_HOST_TEST=ON && cmake --build build --target ArpHostTest
option(ARP_BUILD_HOST_TEST "Build the offline host test" OFF)
if(ARP_BUILD_HOST_TEST)
    juce_add_console_app(ArpHostTest PRODUCT_NAME "ArpHostTest")
    target_sources(ArpHostTest PRIVATE Tests/HostTest.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions(ArpHostTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
        JucePlugin_Name="Custom Arp" JUCE_STANDALONE_APPLICATION=1)
    target_link_libraries(ArpHostTest PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()
