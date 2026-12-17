cmake_minimum_required(VERSION 3.22)

project(ContourEQ VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------------------
# JUCE
#   Option 1 (default): put JUCE 8 in ./JUCE  (git clone --depth 1 --branch 8.0.9 https://github.com/juce-framework/JUCE.git)
#   Option 2: cmake -DJUCE_DIR=/path/to/JUCE ..
# ---------------------------------------------------------------------------
if (NOT DEFINED JUCE_DIR)
    set(JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/JUCE")
endif ()
if (NOT EXISTS "${JUCE_DIR}/CMakeLists.txt")
    include(FetchContent)
    message(STATUS "JUCE not found at ${JUCE_DIR} - fetching JUCE 8.0.9 from GitHub")
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.9 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
else ()
    add_subdirectory("${JUCE_DIR}" JUCE)
endif ()

if (NOT DEFINED CONTOUR_FORMATS)
    if (APPLE)
        set(CONTOUR_FORMATS VST3 AU Standalone)
    else ()
        set(CONTOUR_FORMATS VST3 Standalone)
    endif ()
endif ()

if (NOT DEFINED CONTOUR_COPY_PLUGIN)
    set(CONTOUR_COPY_PLUGIN FALSE)
endif ()

juce_add_plugin(ContourEQ
        COMPANY_NAME "Contour Audio"
        BUNDLE_ID "com.contouraudio.contoureq"
        PLUGIN_MANUFACTURER_CODE Cntr
        PLUGIN_CODE Ceq1
        FORMATS ${CONTOUR_FORMATS}
        PRODUCT_NAME "Contour EQ"
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT FALSE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS TRUE
        COPY_PLUGIN_AFTER_BUILD ${CONTOUR_COPY_PLUGIN}
        VST3_CATEGORIES Fx EQ
        AU_MAIN_TYPE kAudioUnitType_Effect)

juce_add_binary_data(ContourEQ_Fonts
        NAMESPACE ContourFonts
        SOURCES
        assets/fonts/Inter-Light.ttf
        assets/fonts/Inter-Regular.ttf
        assets/fonts/Inter-Italic.ttf
        assets/fonts/Inter-Medium.ttf
        assets/fonts/Inter-SemiBold.ttf
        assets/fonts/JetBrainsMono-Regular.ttf
        assets/fonts/JetBrainsMono-Medium.ttf)
set_target_properties(ContourEQ_Fonts PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_sources(ContourEQ PRIVATE
        source/Params.cpp
        source/Presets.cpp
        source/PresetManager.cpp
        source/PluginProcessor.cpp
        source/PluginEditor.cpp
        source/gui/Theme.cpp
        source/gui/CurveView.cpp
        source/gui/BandPopup.cpp
        source/gui/Panels.cpp)

target_include_directories(ContourEQ PRIVATE source)

target_compile_definitions(ContourEQ PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(ContourEQ
        PRIVATE
        ContourEQ_Fonts
        juce::juce_audio_utils
        juce::juce_dsp
        PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Offline DSP test (no GUI): build with -DCONTOUR_BUILD_TESTS=ON
option(CONTOUR_BUILD_TESTS "Build the offline DSP test" OFF)
if (CONTOUR_BUILD_TESTS)
    add_executable(ContourDspTest tests/DspTest.cpp)
    target_include_directories(ContourDspTest PRIVATE source)

    # Renders the editor to a PNG (needs a display, e.g. xvfb-run on Linux)
    add_executable(ContourSnapshot tests/Snapshot.cpp)
    target_include_directories(ContourSnapshot PRIVATE source $<TARGET_PROPERTY:ContourEQ,INCLUDE_DIRECTORIES>)
    target_compile_definitions(ContourSnapshot PRIVATE $<TARGET_PROPERTY:ContourEQ,COMPILE_DEFINITIONS>)
    target_compile_definitions(ContourEQ PUBLIC JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(ContourSnapshot PRIVATE ContourEQ)
endif ()
