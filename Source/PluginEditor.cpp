#include "PluginEditor.h"

namespace
{
    const juce::Colour bgColour     { 0xff15171c };
    const juce::Colour screenColour { 0xff0b0c0f };
    const juce::Colour waveColour   { 0xff4fd1c5 };
}

WaveScopeEditor::WaveScopeEditor (WaveScopeProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    // 화면에 보이는 시간 폭 (ms)
    timeSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    timeSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 70, 20);
    timeSlider.setRange (1.0, 200.0, 0.1);
    timeSlider.setSkewFactorFromMidPoint (20.0);
    timeSlider.setTextValueSuffix (" ms");
    timeSlider.setValue (20.0);

    // 세로 확대 배율
    gainSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    gainSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 70, 20);
    gainSlider.setRange (0.25, 16.0, 0.01);
    gainSlider.setSkewFactorFromMidPoint (1.0);
    gainSlider.setTextValueSuffix (" x");
    gainSlider.setValue (1.0);

    triggerButton.setToggleState (true, juce::dontSendNotification);

    for (auto* c : std::initializer_list<juce::Component*> { &timeLabel, &timeSlider, &gainLabel,
                                                              &gainSlider, &triggerButton, &freezeButton })
        addAndMakeVisible (c);

    setResizable (true, true);
    setResizeLimits (420, 240, 2400, 1400);
    setSize (760, 380);

    startTimerHz (60);
}

void WaveScopeEditor::timerCallback()
{
    const bool frozen = freezeButton.getToggleState();

    // FIFO는 항상 비워서 Freeze 해제 시 오래된 데이터가 섞이지 않게 함
    for (int got; (got = processor.scopeFifo.pull (pullBuffer.data(), (int) pullBuffer.size())) > 0;)
    {
        if (frozen)
            continue;

        for (int i = 0; i < got; ++i)
        {
            history[(size_t) writePos] = pullBuffer[(size_t) i];
            writePos = (writePos + 1) & historyMask;
        }
    }

    if (! frozen)
        updateDisplay();

    repaint (scopeArea);
}

void WaveScopeEditor::updateDisplay()
{
    double sr = processor.getCurrentSampleRate();
    if (sr <= 0.0)
        sr = 48000.0;

    const int n = juce::jlimit (16, historySize / 2 - 1,
                                juce::roundToInt (timeSlider.getValue() * 0.001 * sr));

    int start = writePos - n; // 기본: 가장 최근 n 샘플

    // 트리거: 상승 제로크로싱을 찾아 시작점을 맞추면 주기 신호가 화면에 고정됨
    if (triggerButton.getToggleState())
    {
        constexpr float hysteresis = 0.001f;

        for (int k = 0; k < n; ++k)
        {
            const int i = start - k;
            if (historyAt (i - 1) < -hysteresis && historyAt (i) >= 0.0f)
            {
                start = i;
                break;
            }
        }
    }

    display.resize ((size_t) n);
    for (int k = 0; k < n; ++k)
        display[(size_t) k] = historyAt (start + k);
}

void WaveScopeEditor::paint (juce::Graphics& g)
{
    g.fillAll (bgColour);

    const auto area = scopeArea.toFloat();
    g.setColour (screenColour);
    g.fillRoundedRectangle (area, 6.0f);

    // 그리드 (가로 10칸, 세로 8칸)
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    for (int i = 1; i < 10; ++i)
    {
        const float x = area.getX() + area.getWidth() * (float) i / 10.0f;
        g.drawVerticalLine (juce::roundToInt (x), area.getY(), area.getBottom());
    }
    for (int i = 1; i < 8; ++i)
    {
        const float y = area.getY() + area.getHeight() * (float) i / 8.0f;
        g.drawHorizontalLine (juce::roundToInt (y), area.getX(), area.getRight());
    }

    const float midY  = area.getCentreY();
    const float halfH = area.getHeight() * 0.5f - 4.0f;

    g.setColour (juce::Colours::white.withAlpha (0.18f));
    g.drawHorizontalLine (juce::roundToInt (midY), area.getX(), area.getRight());

    // 정보 표시
    g.setColour (juce::Colours::white.withAlpha (0.5f));
    g.setFont (juce::FontOptions (13.0f));
    g.drawText (juce::String (timeSlider.getValue() / 10.0, 2) + " ms/div"
                    + (freezeButton.getToggleState() ? "   [FROZEN]" : ""),
                scopeArea.reduced (10, 6), juce::Justification::topLeft);

    const int n = (int) display.size();
    if (n < 2)
        return;

    const float gain = (float) gainSlider.getValue();
    const float w = area.getWidth();
    auto toY = [&] (float s) { return midY - juce::jlimit (-1.0f, 1.0f, s * gain) * halfH; };

    juce::Path path;

    if ((float) n <= w)
    {
        // 샘플 수가 픽셀보다 적으면 샘플을 선으로 연결
        for (int k = 0; k < n; ++k)
        {
            const float x = area.getX() + w * (float) k / (float) (n - 1);
            const float y = toY (display[(size_t) k]);
            if (k == 0) path.startNewSubPath (x, y);
            else        path.lineTo (x, y);
        }
    }
    else
    {
        // 샘플이 많으면 픽셀 열마다 최소/최대값을 그림 (에일리어싱 방지)
        const int cols = juce::roundToInt (w);
        for (int px = 0; px < cols; ++px)
        {
            const int s0 = (int) ((int64_t) px * n / cols);
            const int s1 = std::max (s0 + 1, (int) ((int64_t) (px + 1) * n / cols));

            float lo = display[(size_t) s0], hi = lo;
            for (int s = s0 + 1; s < s1; ++s)
            {
                lo = std::min (lo, display[(size_t) s]);
                hi = std::max (hi, display[(size_t) s]);
            }

            const float x = area.getX() + (float) px;
            if (px == 0) path.startNewSubPath (x, toY (hi));
            else         path.lineTo (x, toY (hi));
            path.lineTo (x, toY (lo));
        }
    }

    g.setColour (waveColour);
    g.strokePath (path, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved));
}

void WaveScopeEditor::resized()
{
    auto r = getLocalBounds().reduced (10);
    auto bar = r.removeFromBottom (32);
    scopeArea = r.withTrimmedBottom (8);

    timeLabel.setBounds (bar.removeFromLeft (44));
    timeSlider.setBounds (bar.removeFromLeft (220));
    bar.removeFromLeft (12);
    gainLabel.setBounds (bar.removeFromLeft (46));
    gainSlider.setBounds (bar.removeFromLeft (200));
    bar.removeFromLeft (12);
    triggerButton.setBounds (bar.removeFromLeft (90));
    freezeButton.setBounds (bar.removeFromLeft (90));
}
