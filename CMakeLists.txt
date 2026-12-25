cmake_minimum_required(VERSION 3.22)
project(Liminal VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Liminal
    PRODUCT_NAME "Liminal"
    COMPANY_NAME "Liminal Audio"
    PLUGIN_MANUFACTURER_CODE Limi
    PLUGIN_CODE Lmnl
    FORMATS VST3
    VST3_CATEGORIES Fx Modulation)

target_sources(Liminal PRIVATE Source/Plugin.cpp)
target_compile_definitions(Liminal PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Liminal PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
