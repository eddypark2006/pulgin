#pragma once

#include "PluginProcessor.h"
#include "Lanegraph.h"
#include <juce_dsp/juce_dsp.h>
#include <vector>

namespace WS
{
    struct Theme
    {
        const char* name;
        bool light;                              // 밝은 화면 테마
        juce::uint32 bg, screen, text;
        std::vector<juce::uint32> wave;          // 1개 = 단색, 여러 개 = 가로 그라디언트
        bool retro = false;                      // 레트로 플레이어 스킨
        juce::uint32 chromeHi = 0, chrome = 0, chromeLo = 0, lcdText = 0;
    };

    const std::vector<Theme>& themes();
    const juce::StringArray& styleNames();
    const juce::StringArray& syncNames();

    enum Style { line, glow, filled, mirror, bars, dots, stereo, vector, spectrum };

    // 레트로 스킨용 컨트롤 그리기
    class LookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        bool retro = false;
        juce::Colour hi, mid, lo, lcd, led, text;

        void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                               juce::Slider::SliderStyle, juce::Slider&) override;
        void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
        void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    };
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
    LanegraphView* getLanegraph() noexcept { return lane.get(); }   // 테스트용

private:
    void timerCallback() override;
    void updateDisplay();
    void updateSpectrum (double sr);
    void applyTheme();
    void setMode (int mode, bool resize);

    void paintRetroBody (juce::Graphics&);
    void paintScope (juce::Graphics&, juce::Rectangle<float> area);
    void paintRetroInfo (juce::Graphics&, juce::Rectangle<float> area);
    void paintModernInfo (juce::Graphics&, juce::Rectangle<float> area);
    void drawWave (juce::Graphics&, juce::Rectangle<float> area, const std::vector<float>& data, int valid,
                   float alpha, bool withLabel, const juce::String& label);
    void drawVector (juce::Graphics&, juce::Rectangle<float> area);
    void drawSpectrum (juce::Graphics&, juce::Rectangle<float> area);
    void drawBeatGrid (juce::Graphics&, juce::Rectangle<float> area);
    juce::Path buildLinePath (juce::Rectangle<float> area, const std::vector<float>& data, int valid) const;
    void setWaveFill (juce::Graphics&, juce::Rectangle<float> area, float alpha) const;
    juce::Rectangle<float> swatchRect (int index) const;

    juce::String timeText (bool centis) const;
    juce::String barText() const;
    juce::String bpmText() const;

    float historyAt (const std::vector<float>& h, int index) const noexcept { return h[(size_t) (index & historyMask)]; }

    WaveScopeProcessor& processor;

    static constexpr int historySize = 1 << 20;          // 48kHz에서 약 21초 (4마디 동기화용)
    static constexpr int historyMask = historySize - 1;
    std::vector<float> historyL = std::vector<float> (historySize, 0.0f);
    std::vector<float> historyR = std::vector<float> (historySize, 0.0f);
    int writePos = 0;
    int64_t pulledTotal = 0;

    std::vector<float> pullL = std::vector<float> (ScopeFifo::capacity);
    std::vector<float> pullR = std::vector<float> (ScopeFifo::capacity);
    std::vector<float> display, displayL, displayR;      // 화면에 그릴 스냅샷
    int displayValid = 0;                                // 실제로 채워진 샘플 수 (박자 동기화 중엔 일부만)
    bool beatMode = false, synced = false;
    double windowBeats = 0.0;

    // 화면 시점의 재생 정보
    double nowPpq = 0.0, nowSec = 0.0, nowBpm = 0.0;
    bool nowPlaying = false;
    float peakL = 0.0f, peakR = 0.0f;

    static constexpr int trailFrames = 6;                // 잔상 프레임 수
    std::vector<std::vector<float>> trail;

    // 스펙트럼
    static constexpr int fftOrder = 11, fftSize = 1 << fftOrder, numBands = 32;
    juce::dsp::FFT fft { fftOrder };
    std::vector<float> fftData = std::vector<float> (fftSize * 2);
    std::vector<float> bandLevel = std::vector<float> (numBands, 0.0f), bandPeak = std::vector<float> (numBands, 0.0f);

    juce::Image grain;                                   // 레트로 질감용 노이즈

    WS::LookAndFeel lnf;
    juce::Slider timeSlider, gainSlider, thickSlider;
    juce::Label timeLabel { {}, "Time" }, gainLabel { {}, "Zoom" }, thickLabel { {}, "Width" };
    juce::Label colourLabel { {}, "Color" }, styleLabel { {}, "Style" };
    juce::ComboBox colourBox, styleBox, syncBox, sizeBox;
    juce::ToggleButton triggerButton { "Trigger" }, freezeButton { "Freeze" }, trailButton { "Trail" };
    juce::TextButton laneButton { "LANEGRAPH >" };
    std::unique_ptr<LanegraphView> lane;
    int newSamplesThisTick = 0;
    bool settingMode = false;

    juce::Rectangle<int> scopeArea, swatchArea;
    juce::Rectangle<float> waveArea, infoArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WaveScopeEditor)
};
