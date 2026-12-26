#include "PluginEditor.h"

//==============================================================================
const std::vector<WS::Theme>& WS::themes()
{
    // 레트로 스킨: { 이름, 밝은LCD, 바탕, LCD, 글자, {파형}, true, 크롬밝음, 크롬, 크롬어두움, LCD글자 }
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

        { "Y2K Pink",    false, 0xffe0708f, 0xff6670d4, 0xff7a1f45, { 0xffffc4d6, 0xffffe6ee },
                         true, 0xfffff2f6, 0xffffa8c0, 0xffe0708f, 0xffffe0ea },
        { "Chrome",      false, 0xff7c828d, 0xff0a0f0a, 0xff23262c, { 0xff3dff6e },
                         true, 0xffeef0f4, 0xffb9bec7, 0xff7c828d, 0xff3dff6e },
        { "Cassette",    false, 0xffa88a55, 0xff241608, 0xff4a3014, { 0xffffb23d, 0xffff7a2e },
                         true, 0xfffff3d6, 0xffe3cd9b, 0xffa88a55, 0xffffb23d },
        { "Pocket LCD",  true,  0xff8f927c, 0xff9db86a, 0xff3a3d33, { 0xff1e3b1a },
                         true, 0xfff2f2e6, 0xffc9cbb8, 0xff8f927c, 0xff1e3b1a },
        { "Vapor",       false, 0xff7864c4, 0xff170b30, 0xff2a1858, { 0xffff71ce, 0xff01cdfe },
                         true, 0xffe6dcff, 0xffb3a0f0, 0xff7864c4, 0xffff9fde },
        { "Midnight",    false, 0xff141a2a, 0xff040b16, 0xffc9d6ff, { 0xff5ee7ff },
                         true, 0xff55648c, 0xff2c3550, 0xff141a2a, 0xff5ee7ff },
    };
    return t;
}

const juce::StringArray& WS::styleNames()
{
    static const juce::StringArray s { "Line", "Glow", "Filled", "Mirror", "Bars", "Dots",
                                       "Stereo L/R", "Vectorscope", "Spectrum" };
    return s;
}

const juce::StringArray& WS::syncNames()
{
    static const juce::StringArray s { "ms", "1/16", "1/8", "1/4", "1/2", "1 bar", "2 bars", "4 bars" };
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

    struct SizePreset { const char* name; int w, h; };
    const SizePreset sizePresets[] { { "Size S", 720, 400 }, { "Size M", 860, 480 },
                                     { "Size L", 1120, 620 }, { "Size XL", 1440, 800 } };

    //--------------------------------------------------------------------------
    // 5x7 도트 글꼴 (레트로 LCD 글자)
    struct Glyph { char c; const char* rows; };
    const Glyph pixelFont[] {
        { 'A', "01110100011000111111100011000110001" },
        { 'B', "11110100011000111110100011000111110" },
        { 'C', "01110100011000010000100001000101110" },
        { 'D', "11100100101000110001100011001011100" },
        { 'E', "11111100001000011110100001000011111" },
        { 'F', "11111100001000011110100001000010000" },
        { 'G', "01110100011000010111100011000101111" },
        { 'H', "10001100011000111111100011000110001" },
        { 'I', "01110001000010000100001000010001110" },
        { 'J', "00111000100001000010000101001001100" },
        { 'K', "10001100101010011000101001001010001" },
        { 'L', "10000100001000010000100001000011111" },
        { 'M', "10001110111010110101100011000110001" },
        { 'N', "10001100011100110101100111000110001" },
        { 'O', "01110100011000110001100011000101110" },
        { 'P', "11110100011000111110100001000010000" },
        { 'Q', "01110100011000110001101011001001101" },
        { 'R', "11110100011000111110101001001010001" },
        { 'S', "01111100001000001110000010000111110" },
        { 'T', "11111001000010000100001000010000100" },
        { 'U', "10001100011000110001100011000101110" },
        { 'V', "10001100011000110001100010101000100" },
        { 'W', "10001100011000110101101011010101010" },
        { 'X', "10001100010101000100010101000110001" },
        { 'Y', "10001100011000101010001000010000100" },
        { 'Z', "11111000010001000100010001000011111" },
        { '0', "01110100011001110101110011000101110" },
        { '1', "00100011000010000100001000010001110" },
        { '2', "01110100010000100010001000100011111" },
        { '3', "11111000100010000010000011000101110" },
        { '4', "00010001100101010010111110001000010" },
        { '5', "11111100001111000001000011000101110" },
        { '6', "00110010001000011110100011000101110" },
        { '7', "11111000010001000100010000100001000" },
        { '8', "01110100011000101110100011000101110" },
        { '9', "01110100011000101111000010001001100" },
        { '.', "00000000000000000000000000110001100" },
        { ':', "00000011000110000000011000110000000" },
        { '/', "00000000010001000100010001000000000" },
        { '-', "00000000000000011111000000000000000" },
    };

    const char* glyphFor (juce::juce_wchar c)
    {
        if (c >= 'a' && c <= 'z') c = c - 'a' + 'A';
        for (const auto& gl : pixelFont)
            if (gl.c == (char) c) return gl.rows;
        return nullptr;
    }

    float pixelTextWidth (const juce::String& s, float px) { return (float) s.length() * 6.0f * px - px; }

    void pixelText (juce::Graphics& g, const juce::String& s, float x, float y, float px)
    {
        for (auto c : s)
        {
            if (const char* rows = glyphFor (c))
                for (int r = 0; r < 7; ++r)
                    for (int col = 0; col < 5; ++col)
                        if (rows[r * 5 + col] == '1')
                            g.fillRect (x + (float) col * px, y + (float) r * px, px * 0.86f, px * 0.86f);
            x += 6.0f * px;
        }
    }

    //--------------------------------------------------------------------------
    // 7세그먼트 숫자 (꺼진 칸은 흐리게)
    void sevenSeg (juce::Graphics& g, juce::Rectangle<float> r, char ch, juce::Colour on)
    {
        static const std::pair<char, int> map[] { { '0', 0x3F }, { '1', 0x06 }, { '2', 0x5B }, { '3', 0x4F },
                                                  { '4', 0x66 }, { '5', 0x6D }, { '6', 0x7D }, { '7', 0x07 },
                                                  { '8', 0x7F }, { '9', 0x6F }, { '-', 0x40 } };
        int bits = 0;
        for (const auto& m : map)
            if (m.first == ch) bits = m.second;

        const float w = r.getWidth(), h = r.getHeight(), t = w * 0.2f, x = r.getX(), y = r.getY();
        const juce::Rectangle<float> seg[7] {
            { x + t * 0.7f, y, w - t * 1.4f, t },                              // a
            { x + w - t, y + t * 0.7f, t, h * 0.5f - t * 1.0f },              // b
            { x + w - t, y + h * 0.5f + t * 0.3f, t, h * 0.5f - t * 1.0f },   // c
            { x + t * 0.7f, y + h - t, w - t * 1.4f, t },                      // d
            { x, y + h * 0.5f + t * 0.3f, t, h * 0.5f - t * 1.0f },           // e
            { x, y + t * 0.7f, t, h * 0.5f - t * 1.0f },                      // f
            { x + t * 0.7f, y + h * 0.5f - t * 0.5f, w - t * 1.4f, t },        // g
        };
        const auto shear = juce::AffineTransform::shear (-0.12f, 0.0f).translated (0.12f * (y + h), 0.0f);
        for (int i = 0; i < 7; ++i)
        {
            juce::Path p;
            p.addRoundedRectangle (seg[i].reduced (0.6f), t * 0.4f);
            p.applyTransform (shear);
            g.setColour ((bits >> i) & 1 ? on : on.withAlpha (0.09f));
            g.fillPath (p);
        }
    }

    float sevenSegText (juce::Graphics& g, const juce::String& s, float x, float y, float digitW, float digitH, juce::Colour c)
    {
        for (auto ch : s)
        {
            if (ch == ':' || ch == '.')
            {
                const float d = digitW * 0.2f;
                g.setColour (c);
                if (ch == ':')
                {
                    g.fillRect (x + d * 0.5f, y + digitH * 0.3f, d, d);
                    g.fillRect (x + d * 0.5f - 1.0f, y + digitH * 0.66f, d, d);
                }
                else
                    g.fillRect (x + d * 0.3f, y + digitH - d, d, d);
                x += d * 2.2f;
            }
            else
            {
                sevenSeg (g, { x, y, digitW, digitH }, (char) ch, c);
                x += digitW * 1.28f;
            }
        }
        return x;
    }
}

//==============================================================================
void WS::LookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                                        juce::Slider::SliderStyle style, juce::Slider& s)
{
    if (! retro)
        return LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, pos, minPos, maxPos, style, s);

    const float alpha = s.isEnabled() ? 1.0f : 0.4f;
    const auto track = juce::Rectangle<float> ((float) x, (float) y + (float) h * 0.5f - 3.0f, (float) w, 6.0f);

    g.setColour (lo.darker (0.35f).withMultipliedAlpha (alpha));
    g.fillRoundedRectangle (track, 3.0f);
    g.setColour (hi.withAlpha (0.7f * alpha));
    g.drawHorizontalLine ((int) track.getBottom(), track.getX() + 2.0f, track.getRight() - 2.0f);
    g.setColour (led.withAlpha (0.75f * alpha));
    g.fillRoundedRectangle (track.withRight (pos).reduced (1.0f), 2.0f);

    const auto thumb = juce::Rectangle<float> (20.0f, 13.0f).withCentre ({ pos, track.getCentreY() });
    g.setGradientFill (juce::ColourGradient (hi.withMultipliedAlpha (alpha), 0.0f, thumb.getY(),
                                             mid.withMultipliedAlpha (alpha), 0.0f, thumb.getBottom(), false));
    g.fillRoundedRectangle (thumb, 4.0f);
    g.setColour (lo.darker (0.3f).withMultipliedAlpha (alpha));
    g.drawRoundedRectangle (thumb.reduced (0.5f), 4.0f, 1.0f);
    for (int i = -1; i <= 1; ++i)
        g.drawVerticalLine ((int) (thumb.getCentreX() + (float) i * 3.0f), thumb.getY() + 3.5f, thumb.getBottom() - 3.5f);
}

void WS::LookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool down)
{
    if (! retro)
        return LookAndFeel_V4::drawToggleButton (g, b, highlighted, down);

    const auto box = juce::Rectangle<float> (4.0f, (float) b.getHeight() * 0.5f - 7.0f, 14.0f, 14.0f);
    g.setGradientFill (juce::ColourGradient (lo, 0.0f, box.getY(), hi, 0.0f, box.getBottom(), false));
    g.fillRoundedRectangle (box, 3.0f);
    g.setColour (lo.darker (0.4f));
    g.drawRoundedRectangle (box.reduced (0.5f), 3.0f, 1.0f);

    if (b.getToggleState())
    {
        g.setColour (led.withAlpha (0.35f));
        g.fillRoundedRectangle (box.reduced (1.0f), 3.0f);
        g.setColour (led);
        g.fillRoundedRectangle (box.reduced (3.5f), 1.5f);
    }

    g.setColour (text.withAlpha (highlighted ? 1.0f : 0.9f));
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText (b.getButtonText(), b.getLocalBounds().withTrimmedLeft (24), juce::Justification::centredLeft);
}

void WS::LookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox& box)
{
    if (! retro)
        return LookAndFeel_V4::drawComboBox (g, w, h, down, bx, by, bw, bh, box);

    const auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) w, (float) h).reduced (0.5f);
    g.setGradientFill (juce::ColourGradient (down ? mid : hi, 0.0f, 0.0f, down ? hi : mid, 0.0f, (float) h, false));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (lo.darker (0.3f));
    g.drawRoundedRectangle (r, 5.0f, 1.0f);

    juce::Path arrow;
    const float ax = (float) w - 14.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f, ax, ay + 3.0f);
    g.setColour (text);
    g.fillPath (arrow);
}

//==============================================================================
WaveScopeEditor::WaveScopeEditor (WaveScopeProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&lnf);
    auto& v = processor.view;

    // 레트로 질감용 노이즈 타일
    grain = juce::Image (juce::Image::ARGB, 96, 96, true);
    {
        juce::Random rnd (7);
        for (int y = 0; y < 96; ++y)
            for (int x = 0; x < 96; ++x)
            {
                const float n = rnd.nextFloat();
                grain.setPixelAt (x, y, n > 0.5f ? juce::Colours::white.withAlpha ((n - 0.5f) * 0.22f)
                                                 : juce::Colours::black.withAlpha ((0.5f - n) * 0.22f));
            }
    }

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

    // 시간 단위: ms 또는 박자(BPM 동기화)
    syncBox.addItemList (WS::syncNames(), 1);
    syncBox.setSelectedId (juce::jlimit (0, WS::syncNames().size() - 1, v.sync.load()) + 1, juce::dontSendNotification);
    syncBox.onChange = [this]
    {
        processor.view.sync.store (syncBox.getSelectedId() - 1);
        const bool ms = processor.view.sync.load() == 0;
        timeSlider.setEnabled (ms);
        timeSlider.setAlpha (ms ? 1.0f : 0.45f);
        trail.clear();
    };
    syncBox.onChange();

    // 크기
    for (int i = 0; i < 4; ++i)
        sizeBox.addItem (sizePresets[i].name, i + 1);
    sizeBox.setTextWhenNothingSelected ("Size");
    sizeBox.onChange = [this]
    {
        if (const int id = sizeBox.getSelectedId(); id > 0)
            setSize (sizePresets[id - 1].w, sizePresets[id - 1].h);
    };

    triggerButton.setToggleState (v.trigger.load(), juce::dontSendNotification);
    triggerButton.onClick = [this] { processor.view.trigger.store (triggerButton.getToggleState()); };
    trailButton.setToggleState (v.trail.load(), juce::dontSendNotification);
    trailButton.onClick = [this] { processor.view.trail.store (trailButton.getToggleState()); trail.clear(); };

    for (auto* c : std::initializer_list<juce::Component*> { &colourLabel, &colourBox, &styleLabel, &styleBox,
                                                              &thickLabel, &thickSlider, &trailButton, &sizeBox,
                                                              &timeLabel, &syncBox, &timeSlider, &gainLabel, &gainSlider,
                                                              &triggerButton, &freezeButton, &laneButton })
        addAndMakeVisible (c);

    // Lanegraph 화면 (피아노롤 · 레인 · 건반)
    lane = std::make_unique<LanegraphView> (processor);
    lane->onBackToScope = [this] { setMode (0, true); };
    lane->onSizePreset = [this] (int w, int h) { setSize (w, h); };
    addChildComponent (*lane);
    laneButton.onClick = [this] { setMode (1, true); };

    const int startW = juce::jlimit (700, 2400, v.width.load()), startH = juce::jlimit (380, 1400, v.height.load());
    applyTheme();

    setResizable (true, true);
    setResizeLimits (700, 380, 2400, 1400);
    setSize (startW, startH);
    if (v.mode.load() == 1)
        setMode (1, true);

    startTimerHz (60);
}

void WaveScopeEditor::setMode (int mode, bool resize)
{
    settingMode = true;
    processor.view.mode.store (mode);
    const bool laneMode = mode == 1;
    lane->setVisible (laneMode);
    for (auto* c : std::initializer_list<juce::Component*> { &colourLabel, &colourBox, &styleLabel, &styleBox,
                                                              &thickLabel, &thickSlider, &trailButton, &sizeBox,
                                                              &timeLabel, &syncBox, &timeSlider, &gainLabel, &gainSlider,
                                                              &triggerButton, &freezeButton, &laneButton })
        c->setVisible (! laneMode);
    if (auto* con = getConstrainer())
        con->setFixedAspectRatio (0.0);   // 크기는 자유롭게, 내용은 비율을 지켜 맞춤
    if (laneMode)
    {
        setResizeLimits (360, 300, 2400, 2480);
        if (resize)
        {
            int w = processor.view.laneW.load(), h = processor.view.laneH.load();
            // 화면보다 크면 화면 안에 들어오게 줄임 (예전 프로젝트에 저장된 큰 크기 포함)
            if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            {
                const int maxH = d->userArea.getHeight() - 140, maxW = d->userArea.getWidth() - 80;
                if (h > maxH || w > maxW)
                {
                    const float s = juce::jmin ((float) maxH / (float) h, (float) maxW / (float) w);
                    w = juce::jmax (360, juce::roundToInt ((float) w * s));
                    h = juce::jmax (300, juce::roundToInt ((float) h * s));
                }
            }
            setSize (w, h);
        }
    }
    else
    {
        setResizeLimits (700, 380, 2400, 1400);
        if (resize) setSize (processor.view.width.load(), processor.view.height.load());
    }
    settingMode = false;
    resized();
    repaint();
}

WaveScopeEditor::~WaveScopeEditor()
{
    setLookAndFeel (nullptr);
}

void WaveScopeEditor::applyTheme()
{
    const auto& t = themeFor (processor.view.theme.load());
    const auto text = juce::Colour (t.text), accent = waveAt (t, 0.0f);

    lnf.retro = t.retro;
    juce::Colour panel, edge, bg;

    if (t.retro)
    {
        lnf.hi = juce::Colour (t.chromeHi);
        lnf.mid = juce::Colour (t.chrome);
        lnf.lo = juce::Colour (t.chromeLo);
        lnf.lcd = juce::Colour (t.screen);
        lnf.led = juce::Colour (t.lcdText);
        lnf.text = text;
        bg = lnf.mid;
        panel = lnf.hi;
        edge = lnf.lo;
    }
    else
    {
        bg = juce::Colour (t.bg);
        panel = t.light ? juce::Colours::white : bg.brighter (0.12f);
        edge = t.light ? text.withAlpha (0.25f) : juce::Colours::white.withAlpha (0.12f);
    }

    const bool lightUi = t.retro ? juce::Colour (t.chrome).getPerceivedBrightness() > 0.45f : t.light;
    auto scheme = lightUi ? juce::LookAndFeel_V4::getLightColourScheme() : juce::LookAndFeel_V4::getDarkColourScheme();
    scheme.setUIColour (juce::LookAndFeel_V4::ColourScheme::windowBackground, bg);
    scheme.setUIColour (juce::LookAndFeel_V4::ColourScheme::widgetBackground, panel);
    scheme.setUIColour (juce::LookAndFeel_V4::ColourScheme::menuBackground, panel);
    scheme.setUIColour (juce::LookAndFeel_V4::ColourScheme::outline, edge);
    scheme.setUIColour (juce::LookAndFeel_V4::ColourScheme::defaultText, text);
    scheme.setUIColour (juce::LookAndFeel_V4::ColourScheme::defaultFill, accent);
    scheme.setUIColour (juce::LookAndFeel_V4::ColourScheme::highlightedText, lightUi ? juce::Colours::white : juce::Colours::black);
    scheme.setUIColour (juce::LookAndFeel_V4::ColourScheme::highlightedFill, t.retro ? juce::Colour (t.chromeLo) : accent);
    scheme.setUIColour (juce::LookAndFeel_V4::ColourScheme::menuText, text);
    lnf.setColourScheme (scheme);

    const auto boxBg   = t.retro ? juce::Colour (t.screen) : panel;
    const auto boxText = t.retro ? juce::Colour (t.lcdText) : text;

    lnf.setColour (juce::Slider::thumbColourId, accent);
    lnf.setColour (juce::Slider::trackColourId, accent.withAlpha (0.6f));
    lnf.setColour (juce::Slider::backgroundColourId, edge);
    lnf.setColour (juce::Slider::textBoxTextColourId, boxText);
    lnf.setColour (juce::Slider::textBoxOutlineColourId, t.retro ? juce::Colour (t.chromeLo).darker (0.3f) : edge);
    lnf.setColour (juce::Slider::textBoxBackgroundColourId, boxBg);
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
    lnf.setColour (juce::PopupMenu::highlightedBackgroundColourId, t.retro ? juce::Colour (t.chromeLo) : accent);

    for (auto* l : { &colourLabel, &styleLabel, &thickLabel, &timeLabel, &gainLabel })
        l->setFont (juce::FontOptions (13.0f, t.retro ? juce::Font::bold : juce::Font::plain));

    sendLookAndFeelChange();
    trail.clear();
    if (getWidth() > 0)
        resized();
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

        pulledTotal += gotL;
        if (frozen)
            continue;
        newSamplesThisTick += gotL;

        for (int i = 0; i < gotL; ++i)
        {
            historyL[(size_t) writePos] = pullL[(size_t) i];
            historyR[(size_t) writePos] = i < gotR ? pullR[(size_t) i] : pullL[(size_t) i];
            writePos = (writePos + 1) & historyMask;
        }
    }

    // 화면에 있는 마지막 샘플 시점의 재생 위치
    auto& tp = processor.transport;
    double sr = processor.getCurrentSampleRate();
    if (sr <= 0.0) sr = 48000.0;
    const double lagSec = (double) std::max<int64_t> (0, tp.pushed.load() - pulledTotal) / sr;
    nowBpm = tp.bpm.load();
    nowPlaying = tp.playing.load();
    nowPpq = tp.ppqEnd.load() - (nowPlaying ? lagSec * nowBpm / 60.0 : 0.0);
    nowSec = tp.secEnd.load() - (nowPlaying ? lagSec : 0.0);

    if (processor.view.mode.load() == 1)
    {
        const int num = tp.sigNum.load(), den = tp.sigDen.load();
        const int beatsPerBar = juce::jmax (1, juce::roundToInt ((double) num * 4.0 / (double) juce::jmax (1, den)));
        lane->tick (historyL, historyR, writePos, historyMask, newSamplesThisTick, nowPpq, nowBpm, nowPlaying,
                    tp.hasPpq.load(), beatsPerBar, sr);
        newSamplesThisTick = 0;
        return;
    }
    newSamplesThisTick = 0;

    if (! frozen)
        updateDisplay();

    repaint (scopeArea.expanded (6));
}

void WaveScopeEditor::updateDisplay()
{
    double sr = processor.getCurrentSampleRate();
    if (sr <= 0.0)
        sr = 48000.0;

    auto& tp = processor.transport;
    const int style = processor.view.style.load();
    const int sync = processor.view.sync.load();

    beatMode = sync > 0 && nowBpm > 0.0;
    if (beatMode)
    {
        const double barBeats = tp.sigNum.load() * 4.0 / tp.sigDen.load();
        const double table[] { 0.25, 0.5, 1.0, 2.0, barBeats, barBeats * 2.0, barBeats * 4.0 };
        windowBeats = table[juce::jlimit (1, 7, sync) - 1];
    }

    const int n = juce::jlimit (16, historySize / 2,
                                juce::roundToInt (beatMode ? windowBeats * 60.0 / nowBpm * sr
                                                           : timeSlider.getValue() * 0.001 * sr));
    int valid = n;
    int start = writePos - n; // 기본: 가장 최근 n 샘플
    synced = false;

    if (beatMode && nowPlaying && tp.hasPpq.load())
    {
        // 박자 동기화: 창의 시작을 마디/박자 위치에 맞추고 왼쪽부터 채워 나감
        const double phase = nowPpq - std::floor (nowPpq / windowBeats) * windowBeats;
        valid = juce::jlimit (1, n, juce::roundToInt (phase * 60.0 / nowBpm * sr));
        start = writePos - valid;
        synced = true;
    }
    else if (! beatMode && triggerButton.getToggleState() && style != WS::vector && style != WS::spectrum)
    {
        // 트리거: 상승 제로크로싱을 찾아 시작점을 맞추면 주기 신호가 화면에 고정됨
        constexpr float hysteresis = 0.001f;
        auto mono = [this] (int i) { return 0.5f * (historyAt (historyL, i) + historyAt (historyR, i)); };

        for (int k = 0, limit = std::min (n, 48000); k < limit; ++k)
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
    if (processor.view.trail.load() && ! beatMode && n <= 20000 && displayValid == (int) display.size() && ! display.empty())
    {
        trail.insert (trail.begin(), display);
        if ((int) trail.size() > trailFrames)
            trail.resize ((size_t) trailFrames);
    }

    display.resize ((size_t) n);
    displayL.resize ((size_t) n);
    displayR.resize ((size_t) n);
    for (int k = 0; k < valid; ++k)
    {
        const float l = historyAt (historyL, start + k), r = historyAt (historyR, start + k);
        displayL[(size_t) k] = l;
        displayR[(size_t) k] = r;
        display[(size_t) k] = 0.5f * (l + r);
    }
    displayValid = valid;

    // 레벨 미터
    float pl = 0.0f, pr = 0.0f;
    for (int k = 1; k <= 1024; ++k)
    {
        pl = std::max (pl, std::abs (historyAt (historyL, writePos - k)));
        pr = std::max (pr, std::abs (historyAt (historyR, writePos - k)));
    }
    peakL = std::max (pl, peakL * 0.9f);
    peakR = std::max (pr, peakR * 0.9f);

    if (style == WS::spectrum)
        updateSpectrum (sr);
}

void WaveScopeEditor::updateSpectrum (double sr)
{
    const float gain = processor.view.zoom.load();
    for (int i = 0; i < fftSize; ++i)
    {
        const int idx = writePos - fftSize + i;
        const float s = 0.5f * (historyAt (historyL, idx) + historyAt (historyR, idx));
        const float w = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) (fftSize - 1));
        fftData[(size_t) i] = s * w;
    }
    std::fill (fftData.begin() + fftSize, fftData.end(), 0.0f);
    fft.performFrequencyOnlyForwardTransform (fftData.data());

    const double lo = 30.0, hi = std::min (20000.0, sr * 0.48);
    for (int b = 0; b < numBands; ++b)
    {
        const double f0 = lo * std::pow (hi / lo, (double) b / numBands);
        const double f1 = lo * std::pow (hi / lo, (double) (b + 1) / numBands);
        const int i0 = juce::jlimit (1, fftSize / 2 - 1, (int) std::floor (f0 * fftSize / sr));
        const int i1 = juce::jlimit (i0 + 1, fftSize / 2, (int) std::ceil (f1 * fftSize / sr));

        float mag = 0.0f;
        for (int i = i0; i < i1; ++i)
            mag = std::max (mag, fftData[(size_t) i]);

        const float amp = mag / ((float) fftSize * 0.25f) * gain;
        const float db = 20.0f * std::log10 (amp + 1.0e-6f);
        const float level = juce::jlimit (0.0f, 1.0f, juce::jmap (db, -60.0f, 0.0f, 0.0f, 1.0f));

        auto& L = bandLevel[(size_t) b];
        auto& P = bandPeak[(size_t) b];
        L = std::max (level, L - 0.035f);
        P = level >= P ? level : std::max (0.0f, P - 0.008f);
    }
}

//==============================================================================
juce::String WaveScopeEditor::timeText (bool centis) const
{
    if (! processor.transport.hasTime.load())
        return centis ? "-:--.--" : "-:--";

    const double s = std::max (0.0, nowSec);
    const int mins = (int) (s / 60.0);
    const double rest = s - mins * 60.0;
    return juce::String (mins) + ":" + juce::String ((int) rest).paddedLeft ('0', 2)
         + (centis ? "." + juce::String ((int) ((rest - std::floor (rest)) * 100.0)).paddedLeft ('0', 2) : juce::String());
}

juce::String WaveScopeEditor::barText() const
{
    auto& tp = processor.transport;
    if (! tp.hasPpq.load())
        return "-.-";

    const double beatLen = 4.0 / tp.sigDen.load();
    const double barBeats = tp.sigNum.load() * beatLen;
    const double bar = std::floor (nowPpq / barBeats);
    const double inBar = nowPpq - bar * barBeats;
    return juce::String ((int) bar + 1) + "." + juce::String ((int) std::floor (inBar / beatLen) + 1);
}

juce::String WaveScopeEditor::bpmText() const
{
    return nowBpm > 0.0 ? juce::String (nowBpm, 1) : juce::String ("---");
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

juce::Path WaveScopeEditor::buildLinePath (juce::Rectangle<float> area, const std::vector<float>& data, int valid) const
{
    juce::Path path;
    const int n = (int) data.size();
    valid = std::min (valid, n);
    if (n < 2 || valid < 2) return path;

    const float gain = processor.view.zoom.load();
    const float midY = area.getCentreY(), halfH = area.getHeight() * 0.5f - 4.0f, w = area.getWidth();
    auto toY = [&] (float s) { return midY - juce::jlimit (-1.0f, 1.0f, s * gain) * halfH; };

    if ((float) n <= w)
    {
        // 샘플 수가 픽셀보다 적으면 샘플을 선으로 연결
        for (int k = 0; k < valid; ++k)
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
            if (s0 >= valid) break;
            const int s1 = std::min (valid, std::max (s0 + 1, (int) ((int64_t) (px + 1) * n / cols)));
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

void WaveScopeEditor::drawWave (juce::Graphics& g, juce::Rectangle<float> area, const std::vector<float>& data, int valid,
                                float alpha, bool withLabel, const juce::String& label)
{
    const int n = (int) data.size();
    valid = std::min (valid, n);
    if (n < 2 || valid < 2) return;

    const auto& t = themeFor (processor.view.theme.load());
    const int style = processor.view.style.load();
    const float thick = (float) processor.view.thickness.load();
    const float gain = processor.view.zoom.load();
    const float midY = area.getCentreY(), halfH = area.getHeight() * 0.5f - 4.0f, w = area.getWidth();
    auto clampS = [gain] (float s) { return juce::jlimit (-1.0f, 1.0f, s * gain); };

    // 픽셀 열(또는 막대) 단위의 최소/최대값. 반환값 = 실제로 채워진 열 수
    auto columnStats = [&] (int cols, std::vector<float>& lo, std::vector<float>& hi)
    {
        lo.assign ((size_t) cols, 0.0f);
        hi.assign ((size_t) cols, 0.0f);
        int used = 0;
        for (int c = 0; c < cols; ++c)
        {
            const int s0 = (int) ((int64_t) c * n / cols);
            if (s0 >= valid) break;
            const int s1 = std::min (valid, std::max (s0 + 1, (int) ((int64_t) (c + 1) * n / cols)));
            float a = data[(size_t) s0], b = a;
            for (int s = s0 + 1; s < s1; ++s)
            {
                a = std::min (a, data[(size_t) s]);
                b = std::max (b, data[(size_t) s]);
            }
            lo[(size_t) c] = clampS (a);
            hi[(size_t) c] = clampS (b);
            used = c + 1;
        }
        return used;
    };

    switch (style)
    {
        case WS::glow:
        {
            const auto path = buildLinePath (area, data, valid);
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
            const int cols = std::max (2, juce::roundToInt (w / 2.0f));
            std::vector<float> lo, hi;
            const int used = columnStats (cols, lo, hi);
            if (used < 2) break;
            juce::Path fill;
            fill.startNewSubPath (area.getX(), midY);
            float lastX = area.getX();
            for (int c = 0; c < used; ++c)
            {
                lastX = area.getX() + w * (float) c / (float) (cols - 1);
                const float s = std::abs (hi[(size_t) c]) > std::abs (lo[(size_t) c]) ? hi[(size_t) c] : lo[(size_t) c];
                fill.lineTo (lastX, midY - s * halfH);
            }
            fill.lineTo (lastX, midY);
            fill.closeSubPath();
            setWaveFill (g, area, alpha * 0.35f);
            g.fillPath (fill);
            setWaveFill (g, area, alpha);
            g.strokePath (buildLinePath (area, data, valid), juce::PathStrokeType (thick, juce::PathStrokeType::curved));
            break;
        }

        case WS::mirror:
        {
            const int cols = std::max (2, juce::roundToInt (w / 2.0f));
            std::vector<float> lo, hi;
            const int used = columnStats (cols, lo, hi);
            if (used < 2) break;
            juce::Path env;
            for (int c = 0; c < used; ++c)
            {
                const float x = area.getX() + w * (float) c / (float) (cols - 1);
                const float a = std::max (std::abs (hi[(size_t) c]), std::abs (lo[(size_t) c]));
                if (c == 0) env.startNewSubPath (x, midY - a * halfH);
                else        env.lineTo (x, midY - a * halfH);
            }
            for (int c = used - 1; c >= 0; --c)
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
            const int used = columnStats (cols, lo, hi);
            const float total = (float) cols * (barW + gap) - gap, x0 = area.getX() + (w - total) * 0.5f;
            for (int c = 0; c < used; ++c)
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
                if (s >= valid) break;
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
            g.strokePath (buildLinePath (area, data, valid), juce::PathStrokeType (thick * 0.75f, juce::PathStrokeType::curved));
            break;
        }
    }

    if (withLabel)
    {
        g.setColour ((t.retro ? juce::Colour (t.lcdText) : juce::Colour (t.text)).withAlpha (0.6f));
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.drawText (label, area.reduced (10, 6).toNearestInt(), juce::Justification::bottomLeft);
    }
}

void WaveScopeEditor::drawVector (juce::Graphics& g, juce::Rectangle<float> area)
{
    const auto& t = themeFor (processor.view.theme.load());
    const auto ink = t.retro ? juce::Colour (t.lcdText) : juce::Colour (t.text);
    const auto grid = t.light ? ink.withAlpha (0.15f) : juce::Colours::white.withAlpha (0.1f);
    const float size = std::min (area.getWidth(), area.getHeight()) - 24.0f;
    const auto sq = juce::Rectangle<float> (size, size).withCentre (area.getCentre());
    const float cx = sq.getCentreX(), cy = sq.getCentreY(), rad = size * 0.5f;

    // 대각선 = L / R 축, 세로 = 모노(M)
    g.setColour (grid);
    g.drawEllipse (sq, 1.0f);
    g.drawLine (cx - rad * 0.707f, cy - rad * 0.707f, cx + rad * 0.707f, cy + rad * 0.707f);
    g.drawLine (cx + rad * 0.707f, cy - rad * 0.707f, cx - rad * 0.707f, cy + rad * 0.707f);
    g.setColour (ink.withAlpha (0.55f));
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText ("L", juce::Rectangle<float> (24, 16).withCentre ({ cx - rad * 0.78f, cy - rad * 0.78f }), juce::Justification::centred);
    g.drawText ("R", juce::Rectangle<float> (24, 16).withCentre ({ cx + rad * 0.78f, cy - rad * 0.78f }), juce::Justification::centred);
    g.drawText ("M", juce::Rectangle<float> (24, 16).withCentre ({ cx, sq.getY() + 12.0f }), juce::Justification::centred);

    const int n = std::min (displayValid, (int) displayL.size());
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

void WaveScopeEditor::drawSpectrum (juce::Graphics& g, juce::Rectangle<float> area)
{
    const auto& t = themeFor (processor.view.theme.load());
    const auto r = area.reduced (8.0f, 10.0f);
    const float gap = std::max (2.0f, r.getWidth() * 0.006f);
    const float barW = (r.getWidth() - gap * (float) (numBands - 1)) / (float) numBands;
    const float segH = std::max (3.0f, r.getHeight() / 34.0f), segGap = std::max (1.0f, segH * 0.4f);
    const int segs = std::max (4, (int) (r.getHeight() / (segH + segGap)));

    for (int b = 0; b < numBands; ++b)
    {
        const float x = r.getX() + (float) b * (barW + gap);
        const auto c = waveAt (t, (float) b / (float) (numBands - 1));
        const int lit = juce::roundToInt (bandLevel[(size_t) b] * (float) segs);
        const int peak = std::min (segs - 1, juce::roundToInt (bandPeak[(size_t) b] * (float) segs));

        for (int s = 0; s < segs; ++s)
        {
            const float y = r.getBottom() - (float) (s + 1) * (segH + segGap) + segGap;
            if (s < lit)                    g.setColour (c);
            else if (s == peak && peak > 0) g.setColour (c.interpolatedWith (juce::Colours::white, 0.35f));
            else                            g.setColour (c.withAlpha (0.07f));
            g.fillRect (x, y, barW, segH);
        }
    }
}

void WaveScopeEditor::drawBeatGrid (juce::Graphics& g, juce::Rectangle<float> area)
{
    const auto& t = themeFor (processor.view.theme.load());
    const auto ink = t.retro ? juce::Colour (t.lcdText) : juce::Colour (t.text);
    const auto grid = t.light ? ink.withAlpha (0.08f) : juce::Colours::white.withAlpha (0.06f);
    const auto strong = t.light ? ink.withAlpha (0.2f) : juce::Colours::white.withAlpha (0.16f);
    auto& tp = processor.transport;
    const double barBeats = tp.sigNum.load() * 4.0 / tp.sigDen.load();

    // 1/16음표 단위 (창이 길면 1박 단위)
    const double sub = windowBeats <= 4.0 ? 0.25 : 1.0;
    const int lines = (int) std::round (windowBeats / sub);
    for (int i = 1; i < lines; ++i)
    {
        const double beat = (double) i * sub;
        const bool isBar = std::abs (std::fmod (beat, barBeats)) < 1.0e-6;
        const bool isBeat = std::abs (beat - std::round (beat)) < 1.0e-6;
        g.setColour (isBar ? strong.withMultipliedAlpha (1.6f) : isBeat ? strong : grid);
        g.drawVerticalLine (juce::roundToInt (area.getX() + area.getWidth() * (float) (beat / windowBeats)), area.getY(), area.getBottom());
    }
}

//==============================================================================
void WaveScopeEditor::paintScope (juce::Graphics& g, juce::Rectangle<float> area)
{
    const auto& t = themeFor (processor.view.theme.load());
    const int style = processor.view.style.load();
    const auto ink = t.retro ? juce::Colour (t.lcdText) : juce::Colour (t.text);
    const auto grid = t.light ? ink.withAlpha (0.08f) : juce::Colours::white.withAlpha (0.06f);
    const auto axis = t.light ? ink.withAlpha (0.22f) : juce::Colours::white.withAlpha (0.18f);

    g.saveState();
    g.reduceClipRegion (area.toNearestInt());

    if (style == WS::vector)
        drawVector (g, area);
    else if (style == WS::spectrum)
        drawSpectrum (g, area);
    else
    {
        // 그리드: ms 모드는 10칸, 박자 모드는 박자선
        g.setColour (grid);
        if (beatMode)
            drawBeatGrid (g, area);
        else
            for (int i = 1; i < 10; ++i)
                g.drawVerticalLine (juce::roundToInt (area.getX() + area.getWidth() * (float) i / 10.0f), area.getY(), area.getBottom());
        g.setColour (grid);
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
            drawWave (g, top, displayL, displayValid, 1.0f, true, "L");
            drawWave (g, bottom, displayR, displayValid, 1.0f, true, "R");
        }
        else
        {
            g.setColour (axis);
            g.drawHorizontalLine (juce::roundToInt (area.getCentreY()), area.getX(), area.getRight());

            if (processor.view.trail.load() && ! beatMode)
                for (int i = (int) trail.size() - 1; i >= 0; --i)
                    drawWave (g, area, trail[(size_t) i], (int) trail[(size_t) i].size(),
                              0.45f * (1.0f - (float) (i + 1) / (float) (trailFrames + 1)), false, {});

            drawWave (g, area, display, displayValid, 1.0f, false, {});
        }

        // 박자 동기화 재생 위치
        if (synced && ! display.empty())
        {
            const float x = area.getX() + area.getWidth() * (float) displayValid / (float) display.size();
            g.setColour (waveAt (t, 1.0f).withAlpha (0.7f));
            g.fillRect (x - 1.0f, area.getY(), 2.0f, area.getHeight());
        }
    }

    g.restoreState();
}

void WaveScopeEditor::paintModernInfo (juce::Graphics& g, juce::Rectangle<float> area)
{
    const auto& t = themeFor (processor.view.theme.load());
    const int style = processor.view.style.load();
    const auto text = juce::Colour (t.text);
    auto r = area.reduced (10.0f, 6.0f).withHeight (18.0f);

    g.setFont (juce::FontOptions (13.0f));
    g.setColour (text.withAlpha (0.55f));

    juce::String left;
    if (style == WS::spectrum)     left = "Spectrum  30 Hz - 20 kHz";
    else if (beatMode)             left = WS::syncNames()[processor.view.sync.load()] + " sync";
    else if (style == WS::vector)  left = juce::String (timeSlider.getValue(), 1) + " ms window";
    else                           left = juce::String (timeSlider.getValue() / 10.0, 2) + " ms/div";
    if (processor.view.sync.load() > 0 && nowBpm <= 0.0) left += "  (no tempo)";
    if (freezeButton.getToggleState()) left += "   [FROZEN]";
    g.drawText (left, r.toNearestInt(), juce::Justification::centredLeft);

    // 오른쪽: 재생 상태 / 시간 / 마디 / BPM
    const juce::String right = timeText (true) + "     BAR " + barText() + "     " + bpmText() + " BPM";
    g.setColour (text.withAlpha (0.75f));
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText (right, r.toNearestInt(), juce::Justification::centredRight);

    const float tw = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), right);
    const float ix = r.getRight() - tw - 16.0f, iy = r.getCentreY();
    g.setColour (waveAt (t, 0.0f));
    if (nowPlaying)
    {
        juce::Path p;
        p.addTriangle (ix, iy - 5.0f, ix, iy + 5.0f, ix + 8.0f, iy);
        g.fillPath (p);
    }
    else
        g.fillRect (ix, iy - 4.0f, 8.0f, 8.0f);
}

void WaveScopeEditor::paintRetroInfo (juce::Graphics& g, juce::Rectangle<float> area)
{
    const auto& t = themeFor (processor.view.theme.load());
    const auto ink = juce::Colour (t.lcdText);
    const auto dim = ink.withAlpha (0.25f);
    const int style = processor.view.style.load();

    auto modeText = [&]
    {
        if (style == WS::spectrum) return juce::String ("SPECTRUM");
        if (beatMode)              return "SYNC " + WS::syncNames()[processor.view.sync.load()].toUpperCase();
        return juce::String (timeSlider.getValue(), 1) + " MS";
    };

    if (area.isEmpty())
    {
        // 좁은 화면: 파형 위 오른쪽에 한 줄로
        const juce::String s = timeText (false) + "  " + bpmText() + " BPM";
        const float px = 2.0f;
        g.setColour (ink);
        pixelText (g, s, waveArea.getRight() - pixelTextWidth (s, px) - 8.0f, waveArea.getY() + 6.0f, px);
        g.setColour (ink.withAlpha (0.6f));
        pixelText (g, modeText(), waveArea.getX() + 8.0f, waveArea.getY() + 6.0f, px);
        return;
    }

    float y = area.getY();
    const float x = area.getX();

    // 재생 상태 아이콘
    g.setColour (ink);
    if (nowPlaying)
    {
        juce::Path p;
        p.addTriangle (x, y + 1.0f, x, y + 13.0f, x + 10.0f, y + 7.0f);
        g.fillPath (p);
    }
    else
        g.fillRect (x, y + 2.0f, 10.0f, 10.0f);
    g.setColour (freezeButton.getToggleState() ? ink : dim);
    pixelText (g, "HOLD", x + 18.0f, y + 1.0f, 1.7f);

    // 큰 시간 표시
    y += 22.0f;
    const float digitH = std::min (38.0f, area.getWidth() * 0.27f), digitW = digitH * 0.52f;
    sevenSegText (g, timeText (false), x, y, digitW, digitH, ink);
    y += digitH + 12.0f;

    const float px = 2.0f, line = 7.0f * px + 8.0f;
    auto row = [&] (const juce::String& s, juce::Colour c)
    {
        if (y + 7.0f * px > area.getBottom()) return;
        g.setColour (c);
        pixelText (g, s, x, y, px);
        y += line;
    };

    row ("BAR " + barText(), ink);
    row (bpmText() + " BPM", ink);

    const double sr = processor.getCurrentSampleRate();
    row (juce::String (juce::roundToInt (sr / 1000.0)) + " KHZ", ink.withAlpha (0.8f));

    // 모노 / 스테레오 표시등
    if (y + 7.0f * px <= area.getBottom())
    {
        const bool st = processor.transport.numChannels.load() > 1;
        g.setColour (st ? dim : ink);
        pixelText (g, "MONO", x, y, px);
        g.setColour (st ? ink : dim);
        pixelText (g, "STEREO", x + pixelTextWidth ("MONO ", px) + 2.0f, y, px);
        y += line;
    }

    // 레벨 미터 (도트 블록)
    auto meter = [&] (const juce::String& label, float level)
    {
        if (y + 8.0f > area.getBottom() - 18.0f) return;
        g.setColour (ink.withAlpha (0.8f));
        pixelText (g, label, x, y, 1.2f);
        const int blocks = 16;
        const float bw = (area.getWidth() - 14.0f) / (float) blocks;
        const float db = 20.0f * std::log10 (level + 1.0e-5f);
        const int lit = juce::jlimit (0, blocks, juce::roundToInt (juce::jmap (db, -48.0f, 0.0f, 0.0f, (float) blocks)));
        for (int i = 0; i < blocks; ++i)
        {
            g.setColour (i < lit ? waveAt (t, (float) i / (float) (blocks - 1)) : dim.withMultipliedAlpha (0.5f));
            g.fillRect (x + 12.0f + (float) i * bw, y, bw - 2.0f, 8.0f);
        }
        y += 14.0f;
    };
    meter ("L", peakL);
    meter ("R", peakR);

    // 맨 아래: 표시 모드
    g.setColour (ink.withAlpha (0.7f));
    pixelText (g, modeText(), x, area.getBottom() - 7.0f * 1.7f, 1.7f);
}

void WaveScopeEditor::paintRetroBody (juce::Graphics& g)
{
    const auto& t = themeFor (processor.view.theme.load());
    const auto hi = juce::Colour (t.chromeHi), mid = juce::Colour (t.chrome), lo = juce::Colour (t.chromeLo);
    const auto text = juce::Colour (t.text);

    g.fillAll (lo.darker (0.5f));

    // 둥근 플레이어 몸체 (위는 밝고 아래로 갈수록 어두운 크롬)
    const auto body = getLocalBounds().toFloat().reduced (3.0f);
    juce::ColourGradient grad (hi, 0.0f, body.getY(), lo, 0.0f, body.getBottom(), false);
    grad.addColour (0.18, mid.interpolatedWith (hi, 0.4f));
    grad.addColour (0.6, mid);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (body, 16.0f);

    // 질감 (노이즈)
    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path clip;
        clip.addRoundedRectangle (body, 16.0f);
        g.reduceClipRegion (clip);
        g.setFillType (juce::FillType (grain, juce::AffineTransform()));
        g.fillRect (body);
    }

    g.setColour (lo.darker (0.45f));
    g.drawRoundedRectangle (body.reduced (0.5f), 16.0f, 1.5f);
    g.setColour (hi.withAlpha (0.8f));
    g.drawRoundedRectangle (body.reduced (2.5f), 14.0f, 1.0f);

    // 타이틀 바: 홈이 파인 줄 + 도트 로고
    const auto title = swatchArea.toFloat();
    const float px = 3.0f;
    const juce::String logo ("LANEGRAPH");
    const float logoW = pixelTextWidth (logo, px);
    const float swStart = swatchRect (0).getX() - 18.0f;
    const float logoX = title.getX() + (swStart - title.getX() - logoW) * 0.5f;
    const float logoY = title.getCentreY() - 3.5f * px;

    auto groove = [&] (float x0, float x1)
    {
        if (x1 - x0 < 20.0f) return;
        const auto r = juce::Rectangle<float> (x0, title.getCentreY() - 4.0f, x1 - x0, 8.0f);
        g.setColour (lo.withAlpha (0.55f));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (lo.darker (0.4f).withAlpha (0.6f));
        g.drawRoundedRectangle (r, 4.0f, 1.0f);
        g.setColour (hi.withAlpha (0.9f));
        g.drawHorizontalLine ((int) r.getBottom() + 1, r.getX() + 4.0f, r.getRight() - 4.0f);
    };
    groove (title.getX() + 6.0f, logoX - 14.0f);
    groove (logoX + logoW + 14.0f, swStart);

    g.setColour (hi);
    pixelText (g, logo, logoX + 1.0f, logoY + 1.0f, px);   // 양각 효과
    g.setColour (text);
    pixelText (g, logo, logoX, logoY, px);

    // LCD 테두리 (안으로 파인 베젤)
    const auto bezel = scopeArea.toFloat().expanded (5.0f);
    g.setGradientFill (juce::ColourGradient (lo.darker (0.2f), 0.0f, bezel.getY(), hi, 0.0f, bezel.getBottom(), false));
    g.fillRoundedRectangle (bezel, 10.0f);
}

//==============================================================================
void WaveScopeEditor::paint (juce::Graphics& g)
{
    const auto& t = themeFor (processor.view.theme.load());
    const auto text = juce::Colour (t.text);

    if (t.retro)
        paintRetroBody (g);
    else
    {
        g.fillAll (juce::Colour (t.bg));
        g.setColour (waveAt (t, 0.0f));
        g.setFont (juce::FontOptions (20.0f, juce::Font::bold));
        g.drawText ("Lanegraph", swatchArea.withWidth (160), juce::Justification::centredLeft);
    }

    // 색상 미리보기 (레트로 스킨은 네모)
    for (int i = 0; i < (int) WS::themes().size(); ++i)
    {
        const auto r = swatchRect (i);
        const auto& th = WS::themes()[(size_t) i];
        if (th.retro)
        {
            g.setGradientFill (juce::ColourGradient (juce::Colour (th.chromeHi), 0.0f, r.getY(),
                                                     juce::Colour (th.chromeLo), 0.0f, r.getBottom(), false));
            g.fillRoundedRectangle (r, 3.0f);
            g.setColour (juce::Colour (th.screen));
            g.fillRect (r.reduced (3.5f));
            g.setColour (juce::Colour (th.wave[0]));
            g.fillRect (r.reduced (5.5f));
        }
        else
        {
            if (th.wave.size() > 1)
                g.setGradientFill (juce::ColourGradient (juce::Colour (th.wave.front()), r.getX(), r.getY(),
                                                         juce::Colour (th.wave.back()), r.getRight(), r.getBottom(), false));
            else
                g.setColour (juce::Colour (th.wave[0]));
            g.fillEllipse (r);
            if (th.light || juce::Colour (th.wave[0]).getPerceivedBrightness() < 0.25f)
            {
                g.setColour (text.withAlpha (0.3f));
                g.drawEllipse (r, 1.0f);
            }
        }
        if (i == processor.view.theme.load())
        {
            g.setColour (text);
            if (th.retro) g.drawRoundedRectangle (r.expanded (2.5f), 4.0f, 1.6f);
            else          g.drawEllipse (r.expanded (2.5f), 1.6f);
        }
    }

    const auto lcd = scopeArea.toFloat();

    if (t.retro)
    {
        // LCD 내용을 절반 해상도로 그린 뒤 확대해서 도트 느낌을 냄
        const int iw = std::max (1, (int) std::ceil (lcd.getWidth() * 0.5f));
        const int ih = std::max (1, (int) std::ceil (lcd.getHeight() * 0.5f));
        juce::Image img (juce::Image::ARGB, iw, ih, true);
        {
            juce::Graphics ig (img);
            ig.addTransform (juce::AffineTransform::translation (-lcd.getX(), -lcd.getY()).scaled (0.5f));
            ig.setColour (juce::Colour (t.screen));
            ig.fillRect (lcd);
            if (! infoArea.isEmpty())
            {
                ig.setColour (juce::Colour (t.lcdText).withAlpha (0.25f));
                ig.fillRect (infoArea.getRight() + 9.0f, lcd.getY() + 8.0f, 2.0f, lcd.getHeight() - 16.0f);
            }
            paintScope (ig, waveArea);
        }

        juce::Graphics::ScopedSaveState ss (g);
        juce::Path clip;
        clip.addRoundedRectangle (lcd, 6.0f);
        g.reduceClipRegion (clip);
        g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality);
        g.drawImage (img, lcd, juce::RectanglePlacement::stretchToFit);

        paintRetroInfo (g, infoArea);

        // 스캔라인 + 유리 반사
        const bool lightLcd = juce::Colour (t.screen).getPerceivedBrightness() > 0.5f;
        g.setColour (juce::Colours::black.withAlpha (lightLcd ? 0.06f : 0.2f));
        for (float y = lcd.getY(); y < lcd.getBottom(); y += 3.0f)
            g.fillRect (lcd.getX(), y, lcd.getWidth(), 1.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.12f), 0.0f, lcd.getY(),
                                                 juce::Colours::white.withAlpha (0.0f), 0.0f, lcd.getY() + lcd.getHeight() * 0.45f, false));
        g.fillRect (lcd);
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.drawRoundedRectangle (lcd.reduced (0.5f), 6.0f, 1.5f);
    }
    else
    {
        g.setColour (juce::Colour (t.screen));
        g.fillRoundedRectangle (lcd, 8.0f);
        if (t.light)
        {
            g.setColour (text.withAlpha (0.15f));
            g.drawRoundedRectangle (lcd.reduced (0.5f), 8.0f, 1.0f);
        }
        paintScope (g, waveArea);
        paintModernInfo (g, waveArea);
    }
}

juce::Rectangle<float> WaveScopeEditor::swatchRect (int index) const
{
    const float d = 14.0f, gap = 6.0f;
    const int count = (int) WS::themes().size();
    const int numModern = 12;
    const float sep = index >= numModern ? 10.0f : 0.0f;  // 레트로 스킨 앞에 간격
    const float x0 = (float) swatchArea.getRight() - (float) count * (d + gap) + gap - 10.0f;
    return { x0 + (float) index * (d + gap) + sep, (float) swatchArea.getCentreY() - d * 0.5f, d, d };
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
    if (processor.view.mode.load() == 1 && lane != nullptr)
    {
        lane->setBounds (getLocalBounds());
        if (! settingMode && lane->isVisible() && getWidth() >= 360)
        {
            processor.view.laneW.store (getWidth());
            processor.view.laneH.store (getHeight());
        }
        return;
    }

    const bool retro = themeFor (processor.view.theme.load()).retro;
    auto r = getLocalBounds().reduced (retro ? 18 : 12, retro ? 10 : 8);

    // 위: 로고 + 색상 미리보기
    swatchArea = r.removeFromTop (30);
    r.removeFromTop (4);

    // 두 번째 줄: 색상 / 스타일 / 굵기 / 잔상 / 크기
    auto top = r.removeFromTop (28);
    sizeBox.setBounds (top.removeFromRight (84).reduced (0, 1));
    top.removeFromRight (8);
    laneButton.setBounds (top.removeFromRight (112).reduced (0, 1));
    colourLabel.setBounds (top.removeFromLeft (44));
    colourBox.setBounds (top.removeFromLeft (118).reduced (0, 1));
    top.removeFromLeft (12);
    styleLabel.setBounds (top.removeFromLeft (42));
    styleBox.setBounds (top.removeFromLeft (130).reduced (0, 1));
    top.removeFromLeft (12);
    thickLabel.setBounds (top.removeFromLeft (48));
    thickSlider.setBounds (top.removeFromLeft (96));
    top.removeFromLeft (8);
    trailButton.setBounds (top.removeFromLeft (70));
    r.removeFromTop (retro ? 14 : 8);

    // 아래: 시간 / 확대 / 트리거 / 정지
    auto bar = r.removeFromBottom (30);
    r.removeFromBottom (retro ? 12 : 8);
    scopeArea = retro ? r.reduced (4, 0) : r;

    timeLabel.setBounds (bar.removeFromLeft (40));
    syncBox.setBounds (bar.removeFromLeft (80).reduced (0, 2));
    bar.removeFromLeft (6);
    timeSlider.setBounds (bar.removeFromLeft (170));
    bar.removeFromLeft (12);
    gainLabel.setBounds (bar.removeFromLeft (44));
    gainSlider.setBounds (bar.removeFromLeft (150));
    bar.removeFromLeft (10);
    triggerButton.setBounds (bar.removeFromLeft (84));
    freezeButton.setBounds (bar.removeFromLeft (84));

    // LCD 안쪽: 정보 칸 + 파형
    auto lcd = scopeArea.toFloat();
    infoArea = {};
    if (retro && lcd.getWidth() >= 640.0f && lcd.getHeight() >= 200.0f)
        infoArea = lcd.removeFromLeft (158.0f).reduced (12.0f, 10.0f);
    waveArea = retro ? lcd.reduced (6.0f) : lcd;

    // 크기 저장 + 프리셋 표시
    if (! settingMode)
    {
        processor.view.width.store (getWidth());
        processor.view.height.store (getHeight());
    }
    int match = 0;
    for (int i = 0; i < 4; ++i)
        if (sizePresets[i].w == getWidth() && sizePresets[i].h == getHeight())
            match = i + 1;
    sizeBox.setSelectedId (match, juce::dontSendNotification);
}
