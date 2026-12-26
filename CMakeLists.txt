cmake_minimum_required(VERSION 3.22)

project(PreAmble VERSION 0.1.3 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Windows: the C++ runtime built in, so the plugin loads on any PC
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

enable_testing()

# ---- the engine's tests (no JUCE needed) ----
add_executable(EngineTest tests/EngineTest.cpp)
target_include_directories(EngineTest PRIVATE Source)
add_test(NAME EngineTest COMMAND EngineTest)

# ---- the plugin and the standalone app ----
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.12 GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(PreAmble
    COMPANY_NAME "Umberfield Audio"
    PLUGIN_MANUFACTURER_CODE Ufxa
    PLUGIN_CODE PrAm
    FORMATS VST3 Standalone AU
    PRODUCT_NAME "PreAmble"
    BUNDLE_ID com.ufxaudio.preamble
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/icon.png"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/icons/icon-small.png"
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "PreAmble needs your audio input to process it."
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx EQ Distortion)

# JUCE has just made an .ico or .icns from the PNGs. Use the hand-drawn ones instead: they have a simpler drawing for the
# smallest sizes.
get_target_property(APP_ICON_FILE PreAmble JUCE_ICON_FILE)
if(APP_ICON_FILE)
    get_filename_component(APP_ICON_EXT "${APP_ICON_FILE}" EXT)
    configure_file("${CMAKE_CURRENT_SOURCE_DIR}/icons/icon${APP_ICON_EXT}" "${APP_ICON_FILE}" COPYONLY)
endif()

target_sources(PreAmble PRIVATE Source/PluginProcessor.cpp Source/PluginEntry.cpp)
target_include_directories(PreAmble PRIVATE Source)
target_compile_definitions(PreAmble PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
# ASIO drivers in the Windows standalone app. JUCE has shipped the ASIO headers since 8.0.11, so no SDK folder is needed here.
if(WIN32)
    target_compile_definitions(PreAmble PUBLIC JUCE_ASIO=1)
endif()
# the standalone program's own window: maximize button, and a corner grip that stops at the edges of the screen
target_sources(PreAmble_Standalone PRIVATE Source/StandaloneApp.cpp)
target_compile_definitions(PreAmble_Standalone PRIVATE JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP=1)

target_link_libraries(PreAmble PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

# ---- the faces to PNG, and the plugin's state, mono and preset checks ----
#   cmake --build build --target FaceShots, then run it with a folder to draw into (on Linux without a screen: xvfb-run)
juce_add_console_app(FaceShots PRODUCT_NAME "FaceShots")
set_target_properties(FaceShots PROPERTIES EXCLUDE_FROM_ALL TRUE)
target_sources(FaceShots PRIVATE tests/FaceShots.cpp Source/PluginProcessor.cpp)
target_include_directories(FaceShots PRIVATE Source)
target_compile_definitions(FaceShots PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(FaceShots PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
