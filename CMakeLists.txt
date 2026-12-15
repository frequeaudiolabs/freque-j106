cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
project(FrequeJ106 VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
if(EXISTS ${CMAKE_SOURCE_DIR}/JUCE/CMakeLists.txt)
  add_subdirectory(JUCE)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.8 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
endif()

set(J_FORMATS VST3 Standalone)
if(APPLE)
  list(APPEND J_FORMATS AU)
endif()
juce_add_plugin(FrequeJ106
  COMPANY_NAME "Freque Audio Labs" PLUGIN_MANUFACTURER_CODE Frqe PLUGIN_CODE Fj06
  BUNDLE_ID com.frequeaudiolabs.freque-j106
  FORMATS ${J_FORMATS}
  IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  PRODUCT_NAME "Freque-j106"
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(FrequeJ106 PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_include_directories(FrequeJ106 PRIVATE Source third_party/kr106)
target_compile_definitions(FrequeJ106 PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_REPORT_APP_USAGE=0)
target_link_libraries(FrequeJ106 PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)

# 試験用（画面なしで動かして、音とsyxを確かめる）
option(J_BUILD_TESTS "build tests" ON)
if(J_BUILD_TESTS)
  juce_add_console_app(ProcTest PRODUCT_NAME "ProcTest")
  target_sources(ProcTest PRIVATE tests/ProcTest.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
  target_include_directories(ProcTest PRIVATE Source third_party/kr106)
  target_compile_definitions(ProcTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
  target_link_libraries(ProcTest PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()
