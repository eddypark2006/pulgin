#include "PluginEditor.h"

//==============================================================================
const std::vector<WS::Theme>& WS::themes()
{
    static const std::vector<Theme> t {
        { "Aqua",     false, 0xff15171c, 0xff0b0c0f, 0xffb8c4cc, { 0xff4fd1c5 } },
        { "Pink",     true,  0xfffff0f5, 0xffffffff, 0xff9c4068, { 0xffff4f93, 0xffff9ec7 } },
        { "Neon",     false, 0xff120a1f, 0xff0a0614, 0xffc8b6e8, { 0xffb84dff, 0xff4dd2ff } },
        { "Sunset",   false, 0xff1a1012, 0xff0f0a0b, 0xffe8c2b6, { 0xffffa63d, 0xffff4f7f, 0xffb84dff } },
        { "Retro CRT",false, 0xff0b120b, 0xff050a05, 0xff7fcf8f, { 0xff39ff6a } },
        { "Ice",      false, 0xff0e1620, 0xff08101a, 0xffb6d4e8, { 0xff7fd4ff, 0xffffffff } },
        { "Fire",     false, 0xff160b07, 0xff0d0604, 0xffe8c4a8, { 0xffffd23d, 0xffff6a1f, 0xffd81e4a } },
        { "Rainbow",  false, 0xff101014, 0xff08080b, 0xffd0d0dc, { 0xffff4d4d, 0xffffb84d, 0xfffff04d,
                                                                   0xff4dff88, 0xff4dc3ff, 0xffa64dff } },
        { "Gold",     false, 0xff14110a, 0xff0a0905, 0xffe0d2a8, { 0xffffe08a, 0xffc9962b } },
        { "Mono",     false, 0xff111111, 0xff000000, 0xffbbbbbb, { 0xffffffff } },
        { "Paper",    true,  0xffeceae4, 0xfffbfaf6, 0xff55524a, { 0xff22252b } },
        { "Mint",     true,  0xffe9f7f3, 0xffffffff, 0xff2f7a68, { 0xff1fbf95, 0xff4f9dff } },
    };
    return t;
}

const juce::StringArray& WS::styleNames()
{
    static const juce::StringArray s { "Line", "Glow", "Filled", "Mirror", "Bars", "Dots", "Stereo L/R", "Vectorscope" };
    return s;
}

namespace
{
    const WS::Theme& themeFor (int i)
    {
        const auto& t = WS::themes();
        return t[(size_t) juce::jlimit (0, (int) t.size() - 1, i)];
    }

    juce::Colour waveAt (const WS::Theme& t, float pos)
    {
        if (t.wave.size() == 1) return juce::Colour (t.wave[0]);
        const float f = juce::jlimit (0.0f, 1.0f, pos) * (float) (t.wave.size() - 1);
        const int i = std::min ((int) f, (int) t.wave.size() - 2);
        return juce::Colour (t.wave[(size_t) i]).interpolatedWith (juce::Colour (t.wave[(size_t) i + 1]), f - (float) i);
    }
}

//==============================================================================
WaveScopeEditor::WaveScopeEditor (WaveScopeProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&lnf);
    auto& v = processor.view;

    // 화면에 보이는 시간 폭 (ms)
    timeSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    timeSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 64, 20);
    timeSlider.setRange (1.0, 200.0, 0.1);
    timeSlider.setSkewFactorFromMidPoint (20.0);
    timeSlider.setTextValueSuffix (" ms");
    timeSlider.setValue (v.timeMs.load(), juce::dontSendNotification);
    timeSlider.onValueChange = [this] { processor.view.timeMs.store ((float) timeSlider.getValue()); };

    // 세로 확대 배율
    gainSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    gainSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 56, 20);
    gainSlider.setRange (0.25, 16.0, 0.01);
    gainSlider.setSkewFactorFromMidPoint (1.0);
    gainSlider.setTextValueSuffix (" x");
    gainSlider.setValue (v.zoom.load(), juce::dontSendNotification);
    gainSlider.onValueChange = [this] { processor.view.zoom.store ((float) gainSlider.getValue()); };

    // 선 굵기
    thickSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    thickSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 30, 20);
    thickSlider.setRange (1.0, 5.0, 1.0);
    thickSlider.setValue (v.thickness.load(), juce::dontSendNotification);
    thickSlider.onValueChange = [this] { processor.view.thickness.store ((int) thickSlider.getValue()); repaint(); };

    for (int i = 0; i < (int) WS::themes().size(); ++i)
        colourBox.addItem (WS::themes()[(size_t) i].name, i + 1);
    colourBox.setSelectedId (juce::jlimit (0, (int) WS::themes().size() - 1, v.theme.load()) + 1, juce::dontSendNotification);
    colourBox.onChange = [this]
    {
        processor.view.theme.store (colourBox.getSelectedId() - 1);
        applyTheme();
    };

    styleBox.addItemList (WS::styleNames(), 1);
    styleBox.setSelectedId (juce::jlimit (0, WS::styleNames().size() - 1, v.style.load()) + 1, juce::dontSendNotification);
    styleBox.onChange = [this]
    {
        processor.view.style.store (styleBox.getSelectedId() - 1);
        trail.clear();
        repaint();
    };

    triggerButton.setToggleState (v.trigger.load(), juce::dontSendNotification);
    triggerButton.onClick = [this] { processor.view.trigger.store (triggerButton.getToggleState()); };
    trailButton.setToggleState (v.trail.load(), juce::dontSendNotification);
    trailButton.onClick = [this] { processor.view.trail.store (trailButton.getToggleState()); trail.clear(); };

    for (auto* c : std::initializer_list<juce::Component*> { &colourLabel, &colourBox, &styleLabel, &styleBox,
                                                              &thickLabel, &thickSlider, &trailButton,
                                                              &timeLabel, &timeSlider, &gainLabel, &gainSlider,
                                                              &triggerButton, &freezeButton })
        addAndMakeVisible (c);

    applyTheme();

    setResizable (true, true);
    setResizeLimits (560, 300, 2400, 1400);
    setSize (860, 460);

    startTimerHz (60);
}

WaveScopeEditor::~WaveScopeEditor()
{
    setLookAndFeel (nullptr);
}

void WaveScopeEditor::applyTheme()
{
    const auto& t = themeFor (processor.view.theme.load());
    const auto bg = juce::Colour (t.bg), text = juce::Colour (t.text), accent = waveAt (t, 0.0f);
    const auto panel = t.light ? juce::Colours::white : bg.brighter (0.12f);
    const auto edge = t.light ? text.withAlpha (0.25f) : juce::Colours::white.withAlpha (0.12f);

    auto scheme = t.light ? juce::LookAndFeel_V4::getLightColourScheme() : juce::LookAndFeel_V4::getDarkColourScheme();
    scheme.setUIColour (juce::LookAndFeel_V4::ColourScheme::windowBackground, bg);
    scheme.setUIColour (juce::LookAndFeel_V4::ColourScheme::widgetBackground, panel);
    scheme.setUIColour (juce::LookAndFeel_V4::ColourScheme::menuBackground, panel);
    scheme.setUIColour (juce::LookAndFeel_V4::ColourScheme::outline, edge);
    scheme.setUIColour (juce::LookAndFeel_V4::ColourScheme::defaultText, text);
    scheme.setUIColour (juce::LookAndFeel_V4::ColourScheme::defaultFill, accent);
    scheme.setUIColour (juce::LookAndFeel_V4::ColourScheme::highlightedText, t.light ? juce::Colours::white : juce::Colours::black);
    scheme.setUIColour (juce::LookAndFeel_V4::ColourScheme::highlightedFill, accent);
    scheme.setUIColour (juce::LookAndFeel_V4::ColourScheme::menuText, text);
    lnf.setColourScheme (scheme);

    lnf.setColour (juce::Slider::thumbColourId, accent);
    lnf.setColour (juce::Slider::trackColourId, accent.withAlpha (0.6f));
    lnf.setColour (juce::Slider::backgroundColourId, edge);
    lnf.setColour (juce::Slider::textBoxTextColourId, text);
    lnf.setColour (juce::Slider::textBoxOutlineColourId, edge);
    lnf.setColour (juce::Slider::textBoxBackgroundColourId, panel);
    lnf.setColour (juce::ToggleButton::textColourId, text);
    lnf.setColour (juce::ToggleButton::tickColourId, accent);
    lnf.setColour (juce::ToggleButton::tickDisabledColourId, edge);
    lnf.setColour (juce::Label::textColourId, text);
    lnf.setColour (juce::ComboBox::textColourId, text);
    lnf.setColour (juce::ComboBox::backgroundColourId, panel);
    lnf.setColour (juce::ComboBox::outlineColourId, edge);
    lnf.setColour (juce::ComboBox::arrowColourId, accent);
    lnf.setColour (juce::PopupMenu::backgroundColourId, panel);
    lnf.setColour (juce::PopupMenu::textColourId, text);
    lnf.setColour (juce::PopupMenu::highlightedBackgroundColourId, accent);

    sendLookAndFeelChange();
    trail.clear();
    repaint();
}

//==============================================================================
void WaveScopeEditor::timerCallback()
{
    const bool frozen = freezeButton.getToggleState();

    // FIFO는 항상 비워서 Freeze 해제 시 오래된 데이터가 섞이지 않게 함
    for (;;)
    {
        const int gotL = processor.scopeFifoL.pull (pullL.data(), (int) pullL.size());
        const int gotR = processor.scopeFifoR.pull (pullR.data(), gotL);
        if (gotL <= 0)
            break;

        if (frozen)
            continue;

        for (int i = 0; i < gotL; ++i)
        {
            historyL[(size_t) writePos] = pullL[(size_t) i];
            historyR[(size_t) writePos] = i < gotR ? pullR[(size_t) i] : pullL[(size_t) i];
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
    if (triggerButton.getToggleState() && processor.view.style.load() != WS::vector)
    {
        constexpr float hysteresis = 0.001f;
        auto mono = [this] (int i) { return 0.5f * (historyAt (historyL, i) + historyAt (historyR, i)); };

        for (int k = 0; k < n; ++k)
        {
            const int i = start - k;
            if (mono (i - 1) < -hysteresis && mono (i) >= 0.0f)
            {
                start = i;
                break;
            }
        }
    }

    // 잔상용으로 이전 프레임 보관
    if (processor.view.trail.load() && ! display.empty())
    {
        trail.insert (trail.begin(), display);
        if ((int) trail.size() > trailFrames)
            trail.resize ((size_t) trailFrames);
    }

    display.resize ((size_t) n);
    displayL.resize ((size_t) n);
    displayR.resize ((size_t) n);
    for (int k = 0; k < n; ++k)
    {
        const float l = historyAt (historyL, start + k), r = historyAt (historyR, start + k);
        displayL[(size_t) k] = l;
        displayR[(size_t) k] = r;
        display[(size_t) k] = 0.5f * (l + r);
    }
}

//==============================================================================
void WaveScopeEditor::setWaveFill (juce::Graphics& g, juce::Rectangle<float> area, float alpha) const
{
    const auto& t = themeFor (processor.view.theme.load());
    if (t.wave.size() == 1)
    {
        g.setColour (juce::Colour (t.wave[0]).withMultipliedAlpha (alpha));
        return;
    }

    juce::ColourGradient grad (juce::Colour (t.wave.front()).withMultipliedAlpha (alpha), area.getX(), 0.0f,
                               juce::Colour (t.wave.back()).withMultipliedAlpha (alpha), area.getRight(), 0.0f, false);
    for (size_t i = 1; i + 1 < t.wave.size(); ++i)
        grad.addColour ((double) i / (double) (t.wave.size() - 1), juce::Colour (t.wave[i]).withMultipliedAlpha (alpha));
    g.setGradientFill (grad);
}

juce::Path WaveScopeEditor::buildLinePath (juce::Rectangle<float> area, const std::vector<float>& data) const
{
    juce::Path path;
    const int n = (int) data.size();
    if (n < 2) return path;

    const float gain = processor.view.zoom.load();
    const float midY = area.getCentreY(), halfH = area.getHeight() * 0.5f - 4.0f, w = area.getWidth();
    auto toY = [&] (float s) { return midY - juce::jlimit (-1.0f, 1.0f, s * gain) * halfH; };

    if ((float) n <= w)
    {
        // 샘플 수가 픽셀보다 적으면 샘플을 선으로 연결
        for (int k = 0; k < n; ++k)
        {
            const float x = area.getX() + w * (float) k / (float) (n - 1);
            if (k == 0) path.startNewSubPath (x, toY (data[(size_t) k]));
            else        path.lineTo (x, toY (data[(size_t) k]));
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
            float lo = data[(size_t) s0], hi = lo;
            for (int s = s0 + 1; s < s1; ++s)
            {
                lo = std::min (lo, data[(size_t) s]);
                hi = std::max (hi, data[(size_t) s]);
            }
            const float x = area.getX() + (float) px;
            if (px == 0) path.startNewSubPath (x, toY (hi));
            else         path.lineTo (x, toY (hi));
            path.lineTo (x, toY (lo));
        }
    }
    return path;
}

void WaveScopeEditor::drawWave (juce::Graphics& g, juce::Rectangle<float> area, const std::vector<float>& data,
                                float alpha, bool withLabel, const juce::String& label)
{
    const int n = (int) data.size();
    if (n < 2) return;

    const auto& t = themeFor (processor.view.theme.load());
    const int style = processor.view.style.load();
    const float thick = (float) processor.view.thickness.load();
    const float gain = processor.view.zoom.load();
    const float midY = area.getCentreY(), halfH = area.getHeight() * 0.5f - 4.0f, w = area.getWidth();
    auto clampS = [gain] (float s) { return juce::jlimit (-1.0f, 1.0f, s * gain); };

    // 픽셀 열(또는 막대) 단위의 최소/최대/절대 최대값
    auto columnStats = [&] (int cols, std::vector<float>& lo, std::vector<float>& hi)
    {
        lo.assign ((size_t) cols, 0.0f);
        hi.assign ((size_t) cols, 0.0f);
        for (int c = 0; c < cols; ++c)
        {
            const int s0 = (int) ((int64_t) c * n / cols);
            const int s1 = std::max (s0 + 1, (int) ((int64_t) (c + 1) * n / cols));
            float a = data[(size_t) std::min (s0, n - 1)], b = a;
            for (int s = s0 + 1; s < std::min (s1, n); ++s)
            {
                a = std::min (a, data[(size_t) s]);
                b = std::max (b, data[(size_t) s]);
            }
            lo[(size_t) c] = clampS (a);
            hi[(size_t) c] = clampS (b);
        }
    };

    switch (style)
    {
        case WS::glow:
        {
            const auto path = buildLinePath (area, data);
            const float widths[] { 14.0f, 9.0f, 5.0f };
            const float alphas[] { 0.06f, 0.12f, 0.25f };
            for (int i = 0; i < 3; ++i)
            {
                setWaveFill (g, area, alpha * alphas[i] * (t.light ? 1.6f : 1.0f));
                g.strokePath (path, juce::PathStrokeType (widths[i] + thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
            setWaveFill (g, area, alpha);
            g.strokePath (path, juce::PathStrokeType (thick * 0.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            if (! t.light)
            {
                g.setColour (juce::Colours::white.withAlpha (0.55f * alpha));
                g.strokePath (path, juce::PathStrokeType (std::max (0.6f, thick * 0.3f)));
            }
            break;
        }

        case WS::filled:
        {
            const auto line = buildLinePath (area, data);
            juce::Path fill;
            const int cols = std::max (2, juce::roundToInt (w / 2.0f));
            std::vector<float> lo, hi;
            columnStats (cols, lo, hi);
            fill.startNewSubPath (area.getX(), midY);
            for (int c = 0; c < cols; ++c)
            {
                const float x = area.getX() + w * (float) c / (float) (cols - 1);
                const float s = std::abs (hi[(size_t) c]) > std::abs (lo[(size_t) c]) ? hi[(size_t) c] : lo[(size_t) c];
                fill.lineTo (x, midY - s * halfH);
            }
            fill.lineTo (area.getRight(), midY);
            fill.closeSubPath();
            setWaveFill (g, area, alpha * 0.35f);
            g.fillPath (fill);
            setWaveFill (g, area, alpha);
            g.strokePath (line, juce::PathStrokeType (thick, juce::PathStrokeType::curved));
            break;
        }

        case WS::mirror:
        {
            const int cols = std::max (2, juce::roundToInt (w / 2.0f));
            std::vector<float> lo, hi;
            columnStats (cols, lo, hi);
            juce::Path top, env;
            for (int c = 0; c < cols; ++c)
            {
                const float x = area.getX() + w * (float) c / (float) (cols - 1);
                const float a = std::max (std::abs (hi[(size_t) c]), std::abs (lo[(size_t) c]));
                if (c == 0) top.startNewSubPath (x, midY - a * halfH);
                else        top.lineTo (x, midY - a * halfH);
            }
            env = top;
            for (int c = cols - 1; c >= 0; --c)
            {
                const float x = area.getX() + w * (float) c / (float) (cols - 1);
                const float a = std::max (std::abs (hi[(size_t) c]), std::abs (lo[(size_t) c]));
                env.lineTo (x, midY + a * halfH);
            }
            env.closeSubPath();
            setWaveFill (g, area, alpha * 0.5f);
            g.fillPath (env);
            setWaveFill (g, area, alpha);
            g.strokePath (env, juce::PathStrokeType (std::max (1.0f, thick * 0.6f)));
            break;
        }

        case WS::bars:
        {
            const float barW = 4.0f + thick * 2.0f, gap = std::max (2.0f, barW * 0.4f);
            const int cols = std::max (2, (int) (w / (barW + gap)));
            std::vector<float> lo, hi;
            columnStats (cols, lo, hi);
            const float used = (float) cols * (barW + gap) - gap, x0 = area.getX() + (w - used) * 0.5f;
            for (int c = 0; c < cols; ++c)
            {
                const float a = std::max (std::abs (hi[(size_t) c]), std::abs (lo[(size_t) c]));
                const float h = std::max (2.0f, a * halfH);
                const float x = x0 + (float) c * (barW + gap);
                g.setColour (waveAt (t, (float) c / (float) (cols - 1)).withMultipliedAlpha (alpha));
                g.fillRoundedRectangle (x, midY - h, barW, h * 2.0f, barW * 0.5f);
            }
            break;
        }

        case WS::dots:
        {
            const float r = 1.0f + thick * 0.7f, step = r * 2.6f;
            const int cols = std::max (2, (int) (w / step));
            for (int c = 0; c < cols; ++c)
            {
                const int s = (int) ((int64_t) c * (n - 1) / (cols - 1));
                const float x = area.getX() + w * (float) c / (float) (cols - 1);
                const float y = midY - clampS (data[(size_t) s]) * halfH;
                g.setColour (waveAt (t, (float) c / (float) (cols - 1)).withMultipliedAlpha (alpha));
                g.fillEllipse (x - r, y - r, r * 2.0f, r * 2.0f);
            }
            break;
        }

        default: // line, stereo
        {
            setWaveFill (g, area, alpha);
            g.strokePath (buildLinePath (area, data), juce::PathStrokeType (thick * 0.75f, juce::PathStrokeType::curved));
            break;
        }
    }

    if (withLabel)
    {
        g.setColour (juce::Colour (t.text).withAlpha (0.6f));
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.drawText (label, area.reduced (10, 6).toNearestInt(), juce::Justification::bottomLeft);
    }
}

void WaveScopeEditor::drawVector (juce::Graphics& g, juce::Rectangle<float> area)
{
    const auto& t = themeFor (processor.view.theme.load());
    const auto grid = t.light ? juce::Colour (t.text).withAlpha (0.15f) : juce::Colours::white.withAlpha (0.1f);
    const float size = std::min (area.getWidth(), area.getHeight()) - 24.0f;
    const auto sq = juce::Rectangle<float> (size, size).withCentre (area.getCentre());
    const float cx = sq.getCentreX(), cy = sq.getCentreY(), rad = size * 0.5f;

    // 대각선 = L / R 축, 세로 = 모노(M), 가로 = 위상차(S)
    g.setColour (grid);
    g.drawEllipse (sq, 1.0f);
    g.drawLine (cx - rad * 0.707f, cy - rad * 0.707f, cx + rad * 0.707f, cy + rad * 0.707f);
    g.drawLine (cx + rad * 0.707f, cy - rad * 0.707f, cx - rad * 0.707f, cy + rad * 0.707f);
    g.setColour (juce::Colour (t.text).withAlpha (0.55f));
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText ("L", juce::Rectangle<float> (24, 16).withCentre ({ cx - rad * 0.78f, cy - rad * 0.78f }), juce::Justification::centred);
    g.drawText ("R", juce::Rectangle<float> (24, 16).withCentre ({ cx + rad * 0.78f, cy - rad * 0.78f }), juce::Justification::centred);
    g.drawText ("M", juce::Rectangle<float> (24, 16).withCentre ({ cx, sq.getY() + 12.0f }), juce::Justification::centred);

    const int n = (int) displayL.size();
    if (n < 2) return;

    const float gain = processor.view.zoom.load(), thick = (float) processor.view.thickness.load();
    const int stride = std::max (1, n / 4000);
    const float r = 0.6f + thick * 0.35f;

    for (int k = 0; k < n; k += stride)
    {
        const float l = juce::jlimit (-1.0f, 1.0f, displayL[(size_t) k] * gain);
        const float rr = juce::jlimit (-1.0f, 1.0f, displayR[(size_t) k] * gain);
        const float x = cx + (rr - l) * 0.707f * rad;
        const float y = cy - (l + rr) * 0.707f * rad;
        const float age = (float) k / (float) n; // 최신 샘플일수록 진하게
        g.setColour (waveAt (t, age).withAlpha (0.15f + 0.6f * age));
        g.fillEllipse (x - r, y - r, r * 2.0f, r * 2.0f);
    }
}

//==============================================================================
void WaveScopeEditor::paint (juce::Graphics& g)
{
    const auto& t = themeFor (processor.view.theme.load());
    const int style = processor.view.style.load();
    const auto text = juce::Colour (t.text);

    g.fillAll (juce::Colour (t.bg));

    // 로고
    g.setColour (waveAt (t, 0.0f));
    g.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    g.drawText ("WaveScope", 14, 8, 140, 30, juce::Justification::centredLeft);

    // 색상 미리보기 동그라미
    for (int i = 0; i < (int) WS::themes().size(); ++i)
    {
        const auto r = swatchRect (i);
        const auto& th = WS::themes()[(size_t) i];
        if (th.wave.size() > 1)
            g.setGradientFill (juce::ColourGradient (juce::Colour (th.wave.front()), r.getX(), r.getY(),
                                                     juce::Colour (th.wave.back()), r.getRight(), r.getBottom(), false));
        else
            g.setColour (juce::Colour (th.wave[0]));
        g.fillEllipse (r);
        if (i == processor.view.theme.load())
        {
            g.setColour (text);
            g.drawEllipse (r.expanded (3.0f), 1.6f);
        }
        else if (th.light || juce::Colour (th.wave[0]).getPerceivedBrightness() < 0.25f)
        {
            g.setColour (text.withAlpha (0.3f));
            g.drawEllipse (r, 1.0f);
        }
    }

    const auto area = scopeArea.toFloat();
    g.setColour (juce::Colour (t.screen));
    g.fillRoundedRectangle (area, 8.0f);
    if (t.light)
    {
        g.setColour (text.withAlpha (0.15f));
        g.drawRoundedRectangle (area.reduced (0.5f), 8.0f, 1.0f);
    }

    const auto grid = t.light ? text.withAlpha (0.08f) : juce::Colours::white.withAlpha (0.06f);
    const auto axis = t.light ? text.withAlpha (0.22f) : juce::Colours::white.withAlpha (0.18f);

    g.saveState();
    g.reduceClipRegion (scopeArea);

    if (style == WS::vector)
    {
        drawVector (g, area);
    }
    else
    {
        // 그리드 (가로 10칸, 세로 8칸)
        g.setColour (grid);
        for (int i = 1; i < 10; ++i)
            g.drawVerticalLine (juce::roundToInt (area.getX() + area.getWidth() * (float) i / 10.0f), area.getY(), area.getBottom());
        for (int i = 1; i < 8; ++i)
            g.drawHorizontalLine (juce::roundToInt (area.getY() + area.getHeight() * (float) i / 8.0f), area.getX(), area.getRight());

        if (style == WS::stereo)
        {
            auto top = area, bottom = top.removeFromBottom (area.getHeight() * 0.5f);
            g.setColour (axis);
            g.drawHorizontalLine (juce::roundToInt (top.getCentreY()), area.getX(), area.getRight());
            g.drawHorizontalLine (juce::roundToInt (bottom.getCentreY()), area.getX(), area.getRight());
            g.setColour (axis.withMultipliedAlpha (1.6f));
            g.drawHorizontalLine (juce::roundToInt (bottom.getY()), area.getX(), area.getRight());
            drawWave (g, top, displayL, 1.0f, true, "L");
            drawWave (g, bottom, displayR, 1.0f, true, "R");
        }
        else
        {
            g.setColour (axis);
            g.drawHorizontalLine (juce::roundToInt (area.getCentreY()), area.getX(), area.getRight());

            if (processor.view.trail.load())
                for (int i = (int) trail.size() - 1; i >= 0; --i)
                    drawWave (g, area, trail[(size_t) i], 0.45f * (1.0f - (float) (i + 1) / (float) (trailFrames + 1)), false, {});

            drawWave (g, area, display, 1.0f, false, {});
        }
    }

    g.restoreState();

    // 정보 표시
    g.setColour (text.withAlpha (0.55f));
    g.setFont (juce::FontOptions (13.0f));
    const juce::String info = style == WS::vector
        ? juce::String (timeSlider.getValue(), 1) + " ms window"
        : juce::String (timeSlider.getValue() / 10.0, 2) + " ms/div";
    g.drawText (info + (freezeButton.getToggleState() ? "   [FROZEN]" : ""),
                scopeArea.reduced (10, 6), juce::Justification::topLeft);
}

juce::Rectangle<float> WaveScopeEditor::swatchRect (int index) const
{
    const float d = 16.0f, gap = 8.0f;
    const int count = (int) WS::themes().size();
    const float x0 = (float) swatchArea.getRight() - (float) count * (d + gap) + gap;
    return { x0 + (float) index * (d + gap), (float) swatchArea.getCentreY() - d * 0.5f, d, d };
}

void WaveScopeEditor::mouseDown (const juce::MouseEvent& e)
{
    for (int i = 0; i < (int) WS::themes().size(); ++i)
        if (swatchRect (i).expanded (3.0f).contains (e.position))
        {
            colourBox.setSelectedId (i + 1); // onChange에서 적용
            return;
        }
}

void WaveScopeEditor::resized()
{
    auto r = getLocalBounds().reduced (12, 8);

    // 위: 로고 + 색상 미리보기
    swatchArea = r.removeFromTop (30);
    r.removeFromTop (4);

    // 두 번째 줄: 색상 / 스타일 / 굵기 / 잔상
    auto top = r.removeFromTop (28);
    colourLabel.setBounds (top.removeFromLeft (44));
    colourBox.setBounds (top.removeFromLeft (130));
    top.removeFromLeft (14);
    styleLabel.setBounds (top.removeFromLeft (42));
    styleBox.setBounds (top.removeFromLeft (140));
    top.removeFromLeft (14);
    thickLabel.setBounds (top.removeFromLeft (48));
    thickSlider.setBounds (top.removeFromLeft (130));
    top.removeFromLeft (10);
    trailButton.setBounds (top.removeFromLeft (70));
    r.removeFromTop (8);

    // 아래: 시간 / 확대 / 트리거 / 정지
    auto bar = r.removeFromBottom (30);
    scopeArea = r.withTrimmedBottom (8);

    timeLabel.setBounds (bar.removeFromLeft (44));
    timeSlider.setBounds (bar.removeFromLeft (230));
    bar.removeFromLeft (12);
    gainLabel.setBounds (bar.removeFromLeft (46));
    gainSlider.setBounds (bar.removeFromLeft (200));
    bar.removeFromLeft (12);
    triggerButton.setBounds (bar.removeFromLeft (86));
    freezeButton.setBounds (bar.removeFromLeft (86));
}
