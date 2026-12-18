juce_add_plugin(PitchDrift
    VERSION                   2.0.0
    COMPANY_NAME              "MyStudio"
    PLUGIN_MANUFACTURER_CODE  Mstd
    PLUGIN_CODE               Pdft
    FORMATS                   AU VST3 Standalone
    PRODUCT_NAME              "PitchDrift"
    IS_SYNTH                  FALSE
    NEEDS_MIDI_INPUT          FALSE
    NEEDS_MIDI_OUTPUT         FALSE
    COPY_PLUGIN_AFTER_BUILD   TRUE)

target_sources(PitchDrift PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Presets.cpp
    Source/CurveEditor.cpp
    Source/I18n.cpp)

target_compile_features(PitchDrift PRIVATE cxx_std_17)

target_compile_definitions(PitchDrift PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(PitchDrift
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        signalsmith-stretch
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# 오프라인 테스트 (로컬 검증용, CI에서는 끔)
option(PITCHDRIFT_TESTS "Build PitchDrift offline tests" OFF)
if(PITCHDRIFT_TESTS)
    juce_add_console_app(PitchDriftTest PRODUCT_NAME "PitchDriftTest")
    target_sources(PitchDriftTest PRIVATE
        Test/RenderTest.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/Presets.cpp
        Source/CurveEditor.cpp
        Source/I18n.cpp)
    target_compile_features(PitchDriftTest PRIVATE cxx_std_17)
    target_compile_definitions(PitchDriftTest PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
        JucePlugin_Name="PitchDrift" PITCHDRIFT_TEST=1 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(PitchDriftTest PRIVATE
        juce::juce_audio_utils juce::juce_dsp signalsmith-stretch
        juce::juce_recommended_config_flags)
endif()
