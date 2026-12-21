juce_add_plugin(WaveScope
    VERSION                   2.1.0
    COMPANY_NAME              "MyStudio"
    PLUGIN_MANUFACTURER_CODE  Mstd
    PLUGIN_CODE               Wvsc
    FORMATS                   AU VST3 Standalone
    PRODUCT_NAME              "WaveScope"
    IS_SYNTH                  FALSE
    NEEDS_MIDI_INPUT          FALSE
    NEEDS_MIDI_OUTPUT         FALSE
    COPY_PLUGIN_AFTER_BUILD   TRUE)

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
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

option(WAVESCOPE_TESTS "Build WaveScope snapshot test" OFF)
if(WAVESCOPE_TESTS)
    juce_add_console_app(WaveScopeTest PRODUCT_NAME "WaveScopeTest")
    target_sources(WaveScopeTest PRIVATE Test/SnapshotTest.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_features(WaveScopeTest PRIVATE cxx_std_17)
    target_compile_definitions(WaveScopeTest PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="WaveScope" JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(WaveScopeTest PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endif()
