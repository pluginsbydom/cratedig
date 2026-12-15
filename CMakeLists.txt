cmake_minimum_required(VERSION 3.24)

set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET 11.0 CACHE STRING "")

project(Cratedig VERSION 0.3.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# The C++ runtime is linked in, so the plugin loads on machines without the VC++ redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 9.0.2
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_binary_data(CratedigFonts
    HEADER_NAME CratedigFonts.h
    NAMESPACE CratedigFonts
    SOURCES
        assets/fonts/BarlowSemiCondensed-Medium.ttf
        assets/fonts/BarlowSemiCondensed-SemiBold.ttf
)

set(CRATEDIG_SOURCES
    src/Library.cpp
    src/Library.h
    src/PluginEditor.cpp
    src/PluginEditor.h
    src/PluginProcessor.cpp
    src/PluginProcessor.h
    src/Sample.cpp
    src/Sample.h
    src/Theme.cpp
    src/Theme.h
)

set(CRATEDIG_LIBRARIES
    CratedigFonts
    juce::juce_audio_processors
    juce::juce_audio_utils
    juce::juce_gui_basics
)

set(CRATEDIG_DEFINITIONS
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_USE_MP3AUDIOFORMAT=1
)

juce_add_plugin(Cratedig
    COMPANY_NAME "Plugins by Dom"
    BUNDLE_ID "com.pluginsbydom.cratedig"
    PLUGIN_MANUFACTURER_CODE CrDg
    PLUGIN_CODE Crd1
    FORMATS VST3 Standalone
    VST3_CATEGORIES Instrument Sampler
    PRODUCT_NAME "Cratedig"
    DESCRIPTION "Sample browser for your own folders"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    ICON_BIG assets/icon.png
)

target_sources(Cratedig PRIVATE ${CRATEDIG_SOURCES})
target_compile_definitions(Cratedig PRIVATE ${CRATEDIG_DEFINITIONS} JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Cratedig PRIVATE
    ${CRATEDIG_LIBRARIES}
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
juce_generate_juce_header(Cratedig)

option(CRATEDIG_BUILD_TESTS "Build native tests" ON)
if(CRATEDIG_BUILD_TESTS)
    enable_testing()
    juce_add_console_app(CratedigTests PRODUCT_NAME "CratedigTests")
    target_sources(CratedigTests PRIVATE tests/CratedigTests.cpp ${CRATEDIG_SOURCES})
    target_compile_definitions(CratedigTests PRIVATE ${CRATEDIG_DEFINITIONS} JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(CratedigTests PRIVATE
        ${CRATEDIG_LIBRARIES}
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
    )
    juce_generate_juce_header(CratedigTests)
    add_test(NAME CratedigTests COMMAND CratedigTests)
endif()
