cmake_minimum_required(VERSION 3.22)
project(SOLARDRIVE VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE 7.0.9 - reuse cached source from SOLAR303 if available
set(JUCE_CACHED_SRC "C:/Users/Daniel/Desktop/MY CLAUDE PROJECTS/SOLAR303/build_windows/_deps/juce-src")

if(EXISTS "${JUCE_CACHED_SRC}/CMakeLists.txt")
    message(STATUS "[SOLAR DRIVE] Reusing JUCE from: ${JUCE_CACHED_SRC}")
    add_subdirectory(${JUCE_CACHED_SRC} ${CMAKE_CURRENT_BINARY_DIR}/JUCE)
else()
    message(STATUS "[SOLAR DRIVE] Downloading JUCE 7.0.9 via FetchContent...")
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        7.0.9
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

# ─── SOLAR DRIVE plugin target (VST3 ONLY) ───────────────────────────────────
juce_add_plugin(SOLARDRIVE
    VERSION                   1.0.0
    COMPANY_NAME              "ALMA"
    BUNDLE_ID                 "com.alma.solardrive"
    PLUGIN_MANUFACTURER_CODE  Alma
    PLUGIN_CODE               SlDr
    FORMATS                   VST3 Standalone
    PRODUCT_NAME              "SOLAR DRIVE"
    IS_SYNTH                  FALSE
    NEEDS_MIDI_INPUT          FALSE
    NEEDS_MIDI_OUTPUT         FALSE
    IS_MIDI_EFFECT            FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD   FALSE
)

juce_generate_juce_header(SOLARDRIVE)

target_sources(SOLARDRIVE
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
)

target_include_directories(SOLARDRIVE PRIVATE Source)

target_compile_definitions(SOLARDRIVE
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_SILENCE_XCODE_15_LINKER_WARNING=1
)

target_link_libraries(SOLARDRIVE
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_gui_basics
        juce::juce_gui_extra
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
