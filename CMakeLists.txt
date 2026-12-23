# =============================================================================
#  FRAKTOR — Advanced Distortion, Saturation & Sound Destruction Processor
#  (c) fiftONE3
#
#  Universal, cross-platform CMake project (macOS Intel + Apple Silicon,
#  Windows x64, Linux x64). Formats: VST3, AU (macOS), Standalone.
#  AAX is prepared as an optional target (needs the AAX SDK + licence).
#
#  NOTHING IS BUILT AUTOMATICALLY. Configure/build only after approval:
#      cmake -B build -DCMAKE_BUILD_TYPE=Release
#      cmake --build build --config Release
#  See README.md for per-platform commands.
# =============================================================================
cmake_minimum_required(VERSION 3.22)

# macOS architecture / deployment target must be set BEFORE project()
option(FRAKTOR_UNIVERSAL_MAC "macOS: build a universal binary (arm64 + x86_64)" ON)
if(CMAKE_HOST_APPLE AND FRAKTOR_UNIVERSAL_MAC AND NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures")
endif()
if(CMAKE_HOST_APPLE AND NOT CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
endif()

project(FRAKTOR VERSION 0.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(FRAKTOR_BUILD_PLUGIN "Build the JUCE plugin targets" ON)
option(FRAKTOR_BUILD_TESTS  "Build the framework-independent DSP tests" ON)
option(FRAKTOR_ENABLE_AAX   "Add the AAX format (requires FRAKTOR_AAX_SDK_PATH)" OFF)
set(FRAKTOR_JUCE_PATH "" CACHE PATH "Path to a local JUCE checkout (empty = fetch JUCE 8.0.4)")
set(FRAKTOR_AAX_SDK_PATH "" CACHE PATH "Path to the AAX SDK")


# -----------------------------------------------------------------------------
# Framework-independent DSP core (shared by the plugin and the tests)
# -----------------------------------------------------------------------------
set(FRAKTOR_DSP_SOURCES
    Source/Parameters/ParamTable.cpp
    Source/Core/FFT.cpp
    Source/Core/Oversampler.cpp
    Source/Core/FraktorCore.cpp
    Source/Engines/Classic/ClassicAlgorithms.cpp
    Source/Engines/Classic/ClassicEngine.cpp
    Source/Engines/Tube/TubeModels.cpp
    Source/Engines/Tube/TubeEngine.cpp
    Source/Engines/Experimental/ExperimentalEngine.cpp
    Source/Engines/Experimental/Modules/WaveDestruction.cpp
    Source/Engines/Experimental/Modules/FrequencyDestruction.cpp
    Source/Engines/Experimental/Modules/GranularDestruction.cpp
    Source/Engines/Experimental/Modules/DigitalDestruction.cpp
    Source/Engines/Experimental/Modules/SpectralDestruction.cpp
    Source/Engines/Experimental/Modules/DynamicDestruction.cpp
    Source/Engines/Experimental/Modules/FeedbackDestruction.cpp
    Source/Engines/Experimental/Modules/TemporalDestruction.cpp
    Source/Engines/Experimental/Modules/StereoDestruction.cpp
    Source/Engines/Experimental/Modules/ChaosModulator.cpp
    Source/Routing/RoutingGraph.cpp
    Source/Multiband/MultibandProcessor.cpp
    Source/Global/GlobalProcessor.cpp
    Source/Motion/MotionChannel.cpp
    Source/Motion/MotionPresets.cpp
    Source/Presets/FactoryPresetData.cpp
)

add_library(FraktorDSP STATIC ${FRAKTOR_DSP_SOURCES})
target_include_directories(FraktorDSP PUBLIC Source)
target_compile_features(FraktorDSP PUBLIC cxx_std_17)
if(MSVC)
    target_compile_options(FraktorDSP PRIVATE /W4 /fp:fast)
else()
    target_compile_options(FraktorDSP PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()

# -----------------------------------------------------------------------------
# JUCE plugin
# -----------------------------------------------------------------------------
if(FRAKTOR_BUILD_PLUGIN)
    if(FRAKTOR_JUCE_PATH)
        add_subdirectory(${FRAKTOR_JUCE_PATH} ${CMAKE_BINARY_DIR}/JUCE)
    else()
        include(FetchContent)
        FetchContent_Declare(JUCE
            GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
            GIT_TAG 8.0.4
            GIT_SHALLOW ON)
        FetchContent_MakeAvailable(JUCE)
    endif()

    set(FRAKTOR_FORMATS VST3 Standalone)
    if(APPLE)
        list(APPEND FRAKTOR_FORMATS AU)
    endif()
    if(FRAKTOR_ENABLE_AAX)
        if(NOT FRAKTOR_AAX_SDK_PATH)
            message(FATAL_ERROR "FRAKTOR_ENABLE_AAX requires FRAKTOR_AAX_SDK_PATH")
        endif()
        juce_set_aax_sdk_path(${FRAKTOR_AAX_SDK_PATH})
        list(APPEND FRAKTOR_FORMATS AAX)
    endif()

    juce_add_plugin(FRAKTOR
        PRODUCT_NAME "FRAKTOR"
        COMPANY_NAME "fiftONE3"
        COMPANY_WEBSITE ""
        BUNDLE_ID "com.fiftone3.fraktor"
        PLUGIN_MANUFACTURER_CODE Ff53
        PLUGIN_CODE Frkt
        FORMATS ${FRAKTOR_FORMATS}
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT FALSE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS TRUE
        COPY_PLUGIN_AFTER_BUILD FALSE
        VST3_CATEGORIES Fx Distortion
        AU_MAIN_TYPE kAudioUnitType_Effect
        AAX_CATEGORY AAX_ePlugInCategory_Harmonics
        MICROPHONE_PERMISSION_ENABLED TRUE
        MICROPHONE_PERMISSION_TEXT "FRAKTOR Standalone processes live audio input.")

    juce_add_binary_data(FraktorBinaryData
        SOURCES
            Resources/fraktor_logo.png
            Resources/fraktor_logo_original.png)

    target_sources(FRAKTOR PRIVATE
        Source/Plugin/ParameterLayout.cpp
        Source/Plugin/PluginProcessor.cpp
        Source/Plugin/PluginEditor.cpp
        Source/Presets/PresetManager.cpp
        Source/GUI/FraktorLookAndFeel.cpp
        Source/GUI/Widgets.cpp
        Source/GUI/HeaderBar.cpp
        Source/GUI/EnginePanels.cpp
        Source/GUI/RoutingViews.cpp
        Source/GUI/ModuleViews.cpp
        Source/GUI/MotionView.cpp
        Source/GUI/GlobalViews.cpp
        Source/GUI/PresetBrowser.cpp)

    target_compile_definitions(FRAKTOR PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0)

    target_link_libraries(FRAKTOR
        PRIVATE
            FraktorDSP
            FraktorBinaryData
            juce::juce_audio_utils
            juce::juce_audio_processors
            juce::juce_gui_basics
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)
endif()

# -----------------------------------------------------------------------------
# Tests (pure C++, no JUCE)
# -----------------------------------------------------------------------------
if(FRAKTOR_BUILD_TESTS)
    enable_testing()
    add_executable(FraktorTests
        tests/TestMain.cpp
        tests/TestCore.cpp
        tests/TestEngines.cpp
        tests/TestModules.cpp
        tests/TestMotion.cpp
        tests/TestSwitching.cpp)
    target_link_libraries(FraktorTests PRIVATE FraktorDSP)
    add_test(NAME FraktorTests COMMAND FraktorTests)
endif()
