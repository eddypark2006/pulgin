juce_add_plugin(PinkLeap
    VERSION                   3.0.0
    COMPANY_NAME              "MyStudio"
    PLUGIN_MANUFACTURER_CODE  Mstd
    PLUGIN_CODE               Pdft
    FORMATS                   AU VST3 Standalone
    PRODUCT_NAME              "Pink Leap"
    IS_SYNTH                  FALSE
    NEEDS_MIDI_INPUT          FALSE
    NEEDS_MIDI_OUTPUT         FALSE
    COPY_PLUGIN_AFTER_BUILD   TRUE)

juce_add_binary_data(PinkLeapFonts SOURCES
    Fonts/Galmuri11-sub.ttf
    Fonts/PressStart2P.ttf
    Fonts/SpaceGrotesk-Medium.ttf
    Fonts/Unbounded-SemiBold.ttf)

target_sources(PinkLeap PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Presets.cpp
    Source/CurveEditor.cpp
    Source/I18n.cpp
    Source/Dsp.cpp
    Source/Theme.cpp
    Source/Widgets.cpp)

target_compile_features(PinkLeap PRIVATE cxx_std_17)

target_compile_definitions(PinkLeap PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(PinkLeap
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        signalsmith-stretch
        PinkLeapFonts
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# 오프라인 테스트 (로컬 검증용, CI에서는 끔)
option(PITCHDRIFT_TESTS "Build Pink Leap offline tests" OFF)
if(PITCHDRIFT_TESTS)
    juce_add_console_app(PinkLeapTest PRODUCT_NAME "PinkLeapTest")
    target_sources(PinkLeapTest PRIVATE
        Test/RenderTest.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/Presets.cpp
        Source/CurveEditor.cpp
        Source/I18n.cpp
        Source/Dsp.cpp
        Source/Theme.cpp
        Source/Widgets.cpp)
    target_compile_features(PinkLeapTest PRIVATE cxx_std_17)
    target_compile_definitions(PinkLeapTest PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
        JucePlugin_Name="Pink Leap" PITCHDRIFT_TEST=1 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(PinkLeapTest PRIVATE
        juce::juce_audio_utils juce::juce_dsp signalsmith-stretch PinkLeapFonts
        juce::juce_recommended_config_flags)
endif()
