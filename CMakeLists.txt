cmake_minimum_required(VERSION 3.22)

# ---- Global settings (must come before project()) ---------------------------
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
if(APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal binary" FORCE)
endif()
# Static MSVC runtime: no Visual C++ redistributable needed on the user's machine
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(ALPHA_D_VERX VERSION 1.1.2 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

option(ALPHA_BUILD_PLUGIN "Build the plug-in (VST3 / AU / Standalone)" ON)
option(ALPHA_BUILD_TESTS  "Build the offline DSP test"                 OFF)

# ---- JUCE ----------------------------------------------------------------------
# Uses a local JUCE checkout if -DJUCE_DIR=/path/to/JUCE is given, otherwise downloads it.
if(DEFINED JUCE_DIR AND EXISTS "${JUCE_DIR}/CMakeLists.txt")
    add_subdirectory("${JUCE_DIR}" JUCE EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.15
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

set(ALPHA_DSP_SOURCES
    Source/DSP/DereverbEngine.cpp
    Source/DSP/DereverbEngine.h)

# ---- Plug-in -------------------------------------------------------------------
if(ALPHA_BUILD_PLUGIN)
    set(ALPHA_FORMATS VST3 Standalone)
    if(APPLE)
        list(APPEND ALPHA_FORMATS AU)
    endif()

    juce_add_plugin(AlphaDVerx
        COMPANY_NAME                 "Alpha Audio"
        COMPANY_WEBSITE              "https://github.com/djfabiobachata/alpha-d-verx"
        BUNDLE_ID                    "com.alphaaudio.dverx"
        PLUGIN_MANUFACTURER_CODE     Alph
        PLUGIN_CODE                  Dvrx
        PRODUCT_NAME                 "Alpha D-VERX"
        DESCRIPTION                  "Real-time de-reverb for dialogue and vocals"
        VERSION                      ${PROJECT_VERSION}
        FORMATS                      ${ALPHA_FORMATS}
        IS_SYNTH                     FALSE
        NEEDS_MIDI_INPUT             FALSE
        NEEDS_MIDI_OUTPUT            FALSE
        IS_MIDI_EFFECT               FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS  FALSE
        VST3_CATEGORIES              Fx Restoration
        AU_MAIN_TYPE                 kAudioUnitType_Effect
        HARDENED_RUNTIME_ENABLED     TRUE
        MICROPHONE_PERMISSION_ENABLED TRUE
        MICROPHONE_PERMISSION_TEXT   "Alpha D-VERX Standalone needs audio input to process your voice."
        COPY_PLUGIN_AFTER_BUILD      FALSE)

    target_sources(AlphaDVerx PRIVATE
        ${ALPHA_DSP_SOURCES}
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/Parameters.h
        Source/Presets.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/GUI/AlphaLookAndFeel.cpp
        Source/GUI/AlphaLookAndFeel.h
        Source/GUI/Widgets.cpp
        Source/GUI/Widgets.h)

    target_compile_definitions(AlphaDVerx PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_REPORT_APP_USAGE=0
        JUCE_MODAL_LOOPS_PERMITTED=0
        # macOS: render through a Metal layer so separate dirty areas (meters, analyser)
        # are repainted individually instead of being merged into one big rectangle
        JUCE_COREGRAPHICS_RENDER_WITH_MULTIPLE_PAINT_CALLS=1)

    target_link_libraries(AlphaDVerx
        PRIVATE
            juce::juce_audio_utils
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)
endif()

# ---- Offline DSP test ------------------------------------------------------------
if(ALPHA_BUILD_TESTS)
    juce_add_console_app(AlphaDVerxTest PRODUCT_NAME "AlphaDVerxTest")
    target_sources(AlphaDVerxTest PRIVATE tests/EngineTest.cpp ${ALPHA_DSP_SOURCES})
    target_compile_definitions(AlphaDVerxTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(AlphaDVerxTest PRIVATE juce::juce_dsp juce::juce_recommended_config_flags)

    # objective benchmark: SDR / log-spectral distance / tail reduction vs. the dry voice
    # (set ORACLE=1 to print the ideal-mask upper bound)
    juce_add_console_app(AlphaDVerxBenchmark PRODUCT_NAME "AlphaDVerxBenchmark")
    target_sources(AlphaDVerxBenchmark PRIVATE tests/DereverbBenchmark.cpp ${ALPHA_DSP_SOURCES})
    target_compile_definitions(AlphaDVerxBenchmark PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(AlphaDVerxBenchmark PRIVATE juce::juce_dsp juce::juce_recommended_config_flags)
endif()
