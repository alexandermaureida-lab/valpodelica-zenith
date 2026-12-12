cmake_minimum_required(VERSION 3.22)
project(ZenithFM VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")

# JUCE: usa una copia local (./JUCE) o la descarga automáticamente
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory(JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

set(ZENITH_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND ZENITH_FORMATS AU)
endif()

juce_add_plugin(ZenithFM
    COMPANY_NAME "Valpodelica Music"
    COMPANY_COPYRIGHT "(c) 2026 Valpodelica Music"
    COMPANY_WEBSITE "https://valpodelica.cl"
    COMPANY_EMAIL ""
    BUNDLE_ID "cl.valpodelica.zenithfm"
    PLUGIN_MANUFACTURER_CODE Vlpd
    PLUGIN_CODE Zntf
    FORMATS ${ZENITH_FORMATS}
    PRODUCT_NAME "Valpodelica Zenith FM"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(ZenithAssets SOURCES Assets/valpodelica_logo.png)
set_target_properties(ZenithAssets PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

target_sources(ZenithFM PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(ZenithFM PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(ZenithFM
    PRIVATE
        ZenithAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ---- Arnés de prueba opcional (render de presets + captura de UI)
option(ZENITH_BUILD_TESTS "Build render test harness" OFF)
if(ZENITH_BUILD_TESTS)
    juce_add_console_app(ZenithRenderTest PRODUCT_NAME "ZenithRenderTest")
    target_sources(ZenithRenderTest PRIVATE Tests/RenderTest.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions(ZenithRenderTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
        JUCE_MODAL_LOOPS_PERMITTED=1 JucePlugin_Name="Zenith" JucePlugin_IsSynth=1 JucePlugin_WantsMidiInput=1)
    target_link_libraries(ZenithRenderTest PRIVATE ZenithAssets juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endif()
