juce_add_plugin(Lanegraph
    VERSION                   3.0.0
    COMPANY_NAME              "MyStudio"
    PLUGIN_MANUFACTURER_CODE  Mstd
    PLUGIN_CODE               Wvsc
    FORMATS                   AU VST3 Standalone
    PRODUCT_NAME              "Lanegraph"
    IS_SYNTH                  FALSE
    AU_MAIN_TYPE              kAudioUnitType_MusicEffect
    VST3_CATEGORIES           Fx Analyzer
    NEEDS_MIDI_INPUT          TRUE
    NEEDS_MIDI_OUTPUT         FALSE
    COPY_PLUGIN_AFTER_BUILD   TRUE)

target_sources(Lanegraph PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Lanegraph.cpp)

target_compile_features(Lanegraph PRIVATE cxx_std_17)

target_compile_definitions(Lanegraph PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(Lanegraph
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
    target_sources(WaveScopeTest PRIVATE Test/SnapshotTest.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/Lanegraph.cpp)
    target_compile_features(WaveScopeTest PRIVATE cxx_std_17)
    target_compile_definitions(WaveScopeTest PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Lanegraph" JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(WaveScopeTest PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endif()
