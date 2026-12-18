#pragma once

#include "PluginProcessor.h"
#include <vector>

class WaveScopeEditor : public juce::AudioProcessorEditor,
                        private juce::Timer
{
public:
    explicit WaveScopeEditor (WaveScopeProcessor&);
    ~WaveScopeEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void updateDisplay();
    float historyAt (int index) const noexcept { return history[(size_t) (index & historyMask)]; }

    WaveScopeProcessor& processor;

    static constexpr int historySize = 1 << 17;          // 192kHz에서도 0.68초 분량
    static constexpr int historyMask = historySize - 1;
    std::vector<float> history = std::vector<float> (historySize, 0.0f);
    int writePos = 0;

    std::vector<float> pullBuffer = std::vector<float> (ScopeFifo::capacity);
    std::vector<float> display;                          // 화면에 그릴 스냅샷

    juce::Slider timeSlider, gainSlider;
    juce::Label timeLabel { {}, "Time" }, gainLabel { {}, "Zoom" };
    juce::ToggleButton triggerButton { "Trigger" }, freezeButton { "Freeze" };

    juce::Rectangle<int> scopeArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WaveScopeEditor)
};
