cmake_minimum_required(VERSION 3.22)
project(BloomEP VERSION 0.10.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.18-security GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
set(formats VST3)
if(APPLE)
  list(APPEND formats AU)
endif()
juce_add_plugin(BloomEP
  COMPANY_NAME "NekotgataSounds"
  BUNDLE_ID "audio.bloomlab.bloomep"
  PLUGIN_MANUFACTURER_CODE Blab
  PLUGIN_CODE Blep
  FORMATS ${formats}
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  PRODUCT_NAME "Bloom EP")
target_sources(BloomEP PRIVATE Plugin.cpp)
target_compile_definitions(BloomEP PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(BloomEP PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
add_executable(render demo.cpp)
