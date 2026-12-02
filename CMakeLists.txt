cmake_minimum_required(VERSION 3.22)
project(SOUNDBASH VERSION 0.8.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Prefer a local JUCE checkout (useful offline); otherwise fetch JUCE 8.0.6.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory(JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.6
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(SOUNDBASH
    COMPANY_NAME "ACNA Audio"
    BUNDLE_ID "audio.acna.soundbash"
    PLUGIN_MANUFACTURER_CODE Acna
    PLUGIN_CODE AcSb
    FORMATS VST3 Standalone
    PRODUCT_NAME "ACNA SOUNDBASH"
    PLUGIN_CATEGORY "Instrument"
    VST3_CATEGORIES "Fx;Instrument"
    DESCRIPTION "Hybrid granular spectral colour instrument and effect"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD TRUE
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Assets/acna-icon.png"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/Assets/acna-icon.png"
    )

target_sources(SOUNDBASH PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/UI/ModKnob.cpp
    Source/UI/SoundbashLookAndFeel.cpp
    Source/UI/Components.cpp
    DSP/GranularEngine.cpp
    DSP/SpectralProcessor.cpp
    DSP/ColourProcessor.cpp
    DSP/FXProcessor.cpp
    DSP/ModulationEngine.cpp
)

target_include_directories(SOUNDBASH PRIVATE Source DSP)

target_compile_definitions(SOUNDBASH PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_VST3_EMULATE_MIDI_CC_WITH_PARAMETERS=0
)

target_link_libraries(SOUNDBASH PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_audio_formats
    juce::juce_dsp
    juce::juce_gui_extra
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)

option(SOUNDBASH_BUILD_TESTS "Build the SOUNDBASH DSP test runner" ON)

if(SOUNDBASH_BUILD_TESTS)
    juce_add_console_app(SOUNDBASH_DSP_TESTS
        PRODUCT_NAME "SOUNDBASH DSP Tests")

    target_sources(SOUNDBASH_DSP_TESTS PRIVATE
        DSP/GranularEngine.cpp
        DSP/SpectralProcessor.cpp
        DSP/ColourProcessor.cpp
        DSP/FXProcessor.cpp
        DSP/ModulationEngine.cpp
        Tests/DSPTests.cpp
    )

    target_include_directories(SOUNDBASH_DSP_TESTS PRIVATE DSP)

    target_compile_definitions(SOUNDBASH_DSP_TESTS PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
    )

    target_link_libraries(SOUNDBASH_DSP_TESTS PRIVATE
        juce::juce_audio_basics
        juce::juce_dsp
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
    )

    juce_add_gui_app(SOUNDBASH_EDITOR_WINDOW
        PRODUCT_NAME "SOUNDBASH Editor")

    target_sources(SOUNDBASH_EDITOR_WINDOW PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/UI/ModKnob.cpp
        Source/UI/SoundbashLookAndFeel.cpp
        Source/UI/Components.cpp
        DSP/GranularEngine.cpp
        DSP/SpectralProcessor.cpp
        DSP/ColourProcessor.cpp
        DSP/FXProcessor.cpp
        DSP/ModulationEngine.cpp
        Tests/EditorWindow.cpp
    )

    target_include_directories(SOUNDBASH_EDITOR_WINDOW PRIVATE Source DSP)

    target_compile_definitions(SOUNDBASH_EDITOR_WINDOW PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
    )

    target_link_libraries(SOUNDBASH_EDITOR_WINDOW PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_audio_formats
        juce::juce_dsp
        juce::juce_gui_extra
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
    )

    juce_add_console_app(SOUNDBASH_PROCESSOR_TEST
        PRODUCT_NAME "SOUNDBASH Processor Test")

    target_sources(SOUNDBASH_PROCESSOR_TEST PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/UI/ModKnob.cpp
        Source/UI/SoundbashLookAndFeel.cpp
        Source/UI/Components.cpp
        DSP/GranularEngine.cpp
        DSP/SpectralProcessor.cpp
        DSP/ColourProcessor.cpp
        DSP/FXProcessor.cpp
        DSP/ModulationEngine.cpp
        Tests/ProcessorTest.cpp
    )

    target_include_directories(SOUNDBASH_PROCESSOR_TEST PRIVATE Source DSP)

    target_compile_definitions(SOUNDBASH_PROCESSOR_TEST PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
    )

    target_link_libraries(SOUNDBASH_PROCESSOR_TEST PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_audio_formats
        juce::juce_dsp
        juce::juce_gui_extra
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
    )

    juce_add_console_app(SOUNDBASH_VST3_HOST_TEST
        PRODUCT_NAME "SOUNDBASH VST3 Host Test")
    target_sources(SOUNDBASH_VST3_HOST_TEST PRIVATE
        Tests/VST3HostTest.cpp
    )

    target_compile_definitions(SOUNDBASH_VST3_HOST_TEST PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_PLUGINHOST_VST3=1
    )

    target_link_libraries(SOUNDBASH_VST3_HOST_TEST PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_audio_formats
        juce::juce_gui_extra
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
    )
endif()
