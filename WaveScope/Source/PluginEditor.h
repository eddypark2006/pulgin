#pragma once

#include "PluginProcessor.h"
#include <vector>

namespace WS
{
    struct Theme
    {
        const char* name;
        bool light;                              // 밝은 화면 테마
        juce::uint32 bg, screen, text;
        std::vector<juce::uint32> wave;          // 1개 = 단색, 여러 개 = 가로 그라디언트
    };

    const std::vector<Theme>& themes();
    const juce::StringArray& styleNames();

    enum Style { line, glow, filled, mirror, bars, dots, stereo, vector };
}

class WaveScopeEditor : public juce::AudioProcessorEditor,
                        private juce::Timer
{
public:
    explicit WaveScopeEditor (WaveScopeProcessor&);
    ~WaveScopeEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    juce::Rectangle<float> swatchRect (int index) const;
    void timerCallback() override;
    void updateDisplay();
    void applyTheme();
    void drawWave (juce::Graphics&, juce::Rectangle<float> area, const std::vector<float>& data,
                   float alpha, bool withLabel, const juce::String& label);
    void drawVector (juce::Graphics&, juce::Rectangle<float> area);
    juce::Path buildLinePath (juce::Rectangle<float> area, const std::vector<float>& data) const;
    void setWaveFill (juce::Graphics&, juce::Rectangle<float> area, float alpha) const;

    float historyAt (const std::vector<float>& h, int index) const noexcept { return h[(size_t) (index & historyMask)]; }

    WaveScopeProcessor& processor;

    static constexpr int historySize = 1 << 17;          // 192kHz에서도 0.68초 분량
    static constexpr int historyMask = historySize - 1;
    std::vector<float> historyL = std::vector<float> (historySize, 0.0f);
    std::vector<float> historyR = std::vector<float> (historySize, 0.0f);
    int writePos = 0;

    std::vector<float> pullL = std::vector<float> (ScopeFifo::capacity);
    std::vector<float> pullR = std::vector<float> (ScopeFifo::capacity);
    std::vector<float> display, displayL, displayR;      // 화면에 그릴 스냅샷

    static constexpr int trailFrames = 6;                // 잔상 프레임 수
    std::vector<std::vector<float>> trail;

    juce::LookAndFeel_V4 lnf;
    juce::Slider timeSlider, gainSlider, thickSlider;
    juce::Label timeLabel { {}, "Time" }, gainLabel { {}, "Zoom" }, thickLabel { {}, "Width" };
    juce::Label colourLabel { {}, "Color" }, styleLabel { {}, "Style" };
    juce::ComboBox colourBox, styleBox;
    juce::ToggleButton triggerButton { "Trigger" }, freezeButton { "Freeze" }, trailButton { "Trail" };

    juce::Rectangle<int> scopeArea, swatchArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WaveScopeEditor)
};
