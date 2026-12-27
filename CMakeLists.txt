cmake_minimum_required(VERSION 3.22)
project(GluBus VERSION 1.2.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

set(JUCE_DIR "" CACHE PATH "Local JUCE checkout (downloaded if empty)")
if(JUCE_DIR)
  add_subdirectory(${JUCE_DIR} JUCE)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.6 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(GluBus
  PRODUCT_NAME "GluBus" COMPANY_NAME "Haute Audio"
  PLUGIN_MANUFACTURER_CODE Haut PLUGIN_CODE Glue
  FORMATS VST3 Standalone VST3_CATEGORIES Fx Dynamics)
target_sources(GluBus PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(GluBus PUBLIC JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 $<$<BOOL:${GLUBUS_TESTS}>:JUCE_MODAL_LOOPS_PERMITTED=1>)
target_link_libraries(GluBus PRIVATE juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

option(GLUBUS_TESTS "Build DSP tests" OFF)
if(GLUBUS_TESTS)
  add_executable(GluBusTests tests/Tests.cpp)
  target_link_libraries(GluBusTests PRIVATE GluBus)
  target_compile_definitions(GluBusTests PRIVATE $<TARGET_PROPERTY:GluBus,COMPILE_DEFINITIONS> JUCE_MODAL_LOOPS_PERMITTED=1)
  target_include_directories(GluBusTests PRIVATE Source $<TARGET_PROPERTY:GluBus,INCLUDE_DIRECTORIES>)
endif()
