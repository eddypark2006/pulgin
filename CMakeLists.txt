cmake_minimum_required(VERSION 3.22)
project(WaveScope VERSION 1.0.0)

# macOS: Apple Silicon + Intel 유니버설 빌드
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Build architectures")

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(WaveScope
    COMPANY_NAME              "MyStudio"
    PLUGIN_MANUFACTURER_CODE  Mstd          # 4글자, 대문자 1개 이상 필수
    PLUGIN_CODE               Wvsc          # 4글자, 플러그인 고유 코드
    FORMATS                   AU VST3 Standalone
    PRODUCT_NAME              "WaveScope"
    IS_SYNTH                  FALSE
    NEEDS_MIDI_INPUT          FALSE
    NEEDS_MIDI_OUTPUT         FALSE
    COPY_PLUGIN_AFTER_BUILD   TRUE)         # 빌드 후 ~/Library/Audio/Plug-Ins 로 자동 복사

target_sources(WaveScope PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_features(WaveScope PRIVATE cxx_std_17)

target_compile_definitions(WaveScope PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(WaveScope
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
