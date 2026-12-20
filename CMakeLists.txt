cmake_minimum_required(VERSION 3.22)
project(GK250MLDrive VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(GK250ML_BUILD_PLUGIN "Build the JUCE VST3 plug-in" ON)
option(GK250ML_BUILD_TESTS "Build the standalone DSP test" ON)
set(JUCE_SOURCE_DIR "" CACHE PATH "Path to a local JUCE source checkout (optional)")

if (GK250ML_BUILD_TESTS)
    enable_testing()
    add_executable(gk250ml_dsp_test
        tests/test_dsp.cpp
        Source/GK250MLDSP.cpp)
    target_include_directories(gk250ml_dsp_test PRIVATE Source)
    add_test(NAME gk250ml_dsp_test COMMAND gk250ml_dsp_test)
endif()

if (GK250ML_BUILD_PLUGIN)
    if (JUCE_SOURCE_DIR AND EXISTS "${JUCE_SOURCE_DIR}/CMakeLists.txt")
        add_subdirectory("${JUCE_SOURCE_DIR}" JUCE)
    else()
        find_package(JUCE CONFIG QUIET)
        if (NOT JUCE_FOUND)
            include(FetchContent)
            FetchContent_Declare(JUCE
                GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                GIT_TAG 9.0.7
                GIT_SHALLOW TRUE)
            FetchContent_MakeAvailable(JUCE)
        endif()
    endif()

    set(GK250ML_FORMATS VST3 Standalone)
    if (APPLE)
        list(APPEND GK250ML_FORMATS AU)
    endif()

    juce_add_plugin(GK250MLDrive
        COMPANY_NAME "Open Audio Lab"
        BUNDLE_ID "audio.openaudiolab.gk250mldrive"
        PLUGIN_MANUFACTURER_CODE Oaob
        PLUGIN_CODE Gk25
        PRODUCT_NAME "250ML Drive"
        DESCRIPTION "Fixed-voice GK 250ML-inspired Lead/Crunch preamp"
        VERSION "${PROJECT_VERSION}"
        FORMATS ${GK250ML_FORMATS}
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT FALSE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE
        VST3_CATEGORIES Fx Distortion
        AU_MAIN_TYPE kAudioUnitType_Effect)

    juce_generate_juce_header(GK250MLDrive)

    target_sources(GK250MLDrive PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/GK250MLDSP.cpp
        Source/GK250MLDSP.h)

    target_compile_definitions(GK250MLDrive PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)

    target_link_libraries(GK250MLDrive PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
endif()
