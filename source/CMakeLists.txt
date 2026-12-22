cmake_minimum_required(VERSION 3.22)

project(ChopBloom VERSION 1.7.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(CHOPBLOOM_BUILD_TESTS "Build the headless test runner" OFF)
set(CHOPBLOOM_JUCE_PATH "" CACHE PATH "Path to a local JUCE checkout (leave empty to download JUCE 8.0.4)")

if(CHOPBLOOM_JUCE_PATH)
    add_subdirectory(${CHOPBLOOM_JUCE_PATH} ${CMAKE_BINARY_DIR}/JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
    set(CB_FORMATS AU VST3 Standalone)
else()
    set(CB_FORMATS VST3 Standalone)
endif()

juce_add_plugin(ChopBloom
    PRODUCT_NAME "ChopBloom"
    COMPANY_NAME "Hotwheelz Audio"
    COMPANY_WEBSITE "https://github.com/hotwheelz3000/chopbloom"
    BUNDLE_ID com.hotwheelzaudio.chopbloom
    VERSION ${PROJECT_VERSION}
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/../assets/icons/ChopBloom_1024.png"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/../assets/icons/ChopBloom_512.png"
    PLUGIN_MANUFACTURER_CODE Hwlz
    PLUGIN_CODE Chpb
    FORMATS ${CB_FORMATS}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Sampler
    AU_MAIN_TYPE kAudioUnitType_MusicDevice)

set(CB_SOURCES
    src/Engine.cpp
    src/ChopProcessor.cpp
    src/ChopEditor.cpp)

set(CB_DEFS
    CHOPBLOOM_VERSION="${PROJECT_VERSION}"
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0)

target_sources(ChopBloom PRIVATE ${CB_SOURCES})
target_compile_definitions(ChopBloom PUBLIC ${CB_DEFS})
target_link_libraries(ChopBloom
    PRIVATE
        juce::juce_audio_utils
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if(CHOPBLOOM_BUILD_TESTS)
    juce_add_console_app(ChopBloomTests PRODUCT_NAME "ChopBloomTests")
    target_sources(ChopBloomTests PRIVATE tests/ChopBloomTests.cpp ${CB_SOURCES})
    target_compile_definitions(ChopBloomTests PRIVATE ${CB_DEFS} CHOPBLOOM_TEST_BUILD=1 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(ChopBloomTests
        PRIVATE juce::juce_audio_utils juce::juce_gui_extra
        PUBLIC juce::juce_recommended_config_flags)
endif()
