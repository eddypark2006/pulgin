#include "PluginEditor.h"
#include "Presets.h"

using namespace PD;

//==============================================================================
PinkLookAndFeel::PinkLookAndFeel()
{
   #if JUCE_MAC
    setDefaultSansSerifTypefaceName ("Apple SD Gothic Neo");
   #elif JUCE_LINUX
    setDefaultSansSerifTypefaceName ("NanumGothic");
   #endif

    setColour (juce::PopupMenu::backgroundColourId, juce::Colours::white);
    setColour (juce::PopupMenu::textColourId, Colours::pinkDark);
    setColour (juce::PopupMenu::headerTextColourId, Colours::pinkMuted);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Colours::pink);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::ComboBox::textColourId, Colours::pinkDark);
    setColour (juce::ComboBox::arrowColourId, Colours::pink);
    setColour (juce::Label::textColourId, Colours::pinkMuted);
}

void PinkLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider&)
{
    const auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.0f);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float a0 = juce::degreesToRadians (-135.0f), a1 = juce::degreesToRadians (135.0f);
    const float av = a0 + (a1 - a0) * pos;
    const float stroke = r * 0.21f;

    juce::Path track;
    track.addCentredArc (c.x, c.y, r - stroke * 0.5f, r - stroke * 0.5f, 0.0f, a0, a1, true);
    g.setColour (Colours::pinkGrid);
    g.strokePath (track, juce::PathStrokeType (stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (pos > 0.002f)
    {
        juce::Path val;
        val.addCentredArc (c.x, c.y, r - stroke * 0.5f, r - stroke * 0.5f, 0.0f, a0, av, true);
        g.setColour (Colours::pink);
        g.strokePath (val, juce::PathStrokeType (stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    const float ir = r * 0.48f;
    g.setColour (juce::Colours::white);
    g.fillEllipse (c.x - ir, c.y - ir, ir * 2, ir * 2);
    g.setColour (Colours::pinkLine);
    g.drawEllipse (c.x - ir, c.y - ir, ir * 2, ir * 2, 1.0f);
    g.setColour (Colours::pinkDeep);
    g.drawLine ({ c, { c.x + std::sin (av) * ir * 0.8f, c.y - std::cos (av) * ir * 0.8f } }, 2.3f);
}

void PinkLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const float rad = r.getHeight() * 0.5f;
    if (b.getProperties()["style"].toString() == "seg")
    {
        if (b.getToggleState()) { g.setColour (Colours::pink); g.fillRoundedRectangle (r, rad); }
        else if (over) { g.setColour (Colours::pinkGrid.withAlpha (0.6f)); g.fillRoundedRectangle (r, rad); }
        return;
    }
    g.setColour (down ? Colours::pinkGrid : over ? juce::Colour (0xfffff0f6) : juce::Colours::white);
    g.fillRoundedRectangle (r, rad);
    g.setColour (Colours::pinkLine);
    g.drawRoundedRectangle (r, rad, 1.0f);
}

void PinkLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    const bool seg = b.getProperties()["style"].toString() == "seg";
    g.setFont (PD::uiFont (13.0f, seg && b.getToggleState()));
    g.setColour (seg ? (b.getToggleState() ? juce::Colours::white : Colours::pinkMuted) : juce::Colour (0xffc2336f));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (4, 0), juce::Justification::centred, 1, 0.8f);
}

void PinkLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    const auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (juce::Colours::white);
    g.fillRoundedRectangle (r, h * 0.5f);
    g.setColour (Colours::pinkLine);
    g.drawRoundedRectangle (r, h * 0.5f, 1.0f);
    juce::Path arrow;
    const float ax = (float) w - 22.0f, ay = h * 0.5f;
    arrow.startNewSubPath (ax - 5, ay - 2.5f);
    arrow.lineTo (ax, ay + 2.5f);
    arrow.lineTo (ax + 5, ay - 2.5f);
    g.setColour (Colours::pink);
    g.strokePath (arrow, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void PinkLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (14, 1, box.getWidth() - 44, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

//==============================================================================
Knob::Knob (juce::AudioProcessorValueTreeState& state, const juce::String& paramId, const juce::String& n, bool v)
    : name (n), vertical (v)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setMouseDragSensitivity (160);
    slider.onValueChange = [this] { repaint(); };
    addAndMakeVisible (slider);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, paramId, slider);
    if (auto* prm = state.getParameter (paramId))
    {
        slider.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
        unit = prm->getLabel();
    }
}

void Knob::resized()
{
    if (vertical)
    {
        const int d = juce::jmin (getWidth(), getHeight() - 30);
        slider.setBounds ((getWidth() - d) / 2, 0, d, d);
    }
    else
        slider.setBounds (0, 0, getHeight(), getHeight());
}

void Knob::paint (juce::Graphics& g)
{
    auto value = slider.getTextFromValue (slider.getValue());
    if (unit.isNotEmpty()) value << " " << unit;
    const auto mono = juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), vertical ? 12.0f : 14.0f, juce::Font::bold));

    if (vertical)
    {
        auto r = getLocalBounds().withTrimmedTop (slider.getBottom());
        g.setColour (Colours::pinkMuted);
        g.setFont (uiFont (11.0f));
        g.drawFittedText (name, r.removeFromTop (14), juce::Justification::centred, 1, 0.8f);
        g.setColour (Colours::pinkDark);
        g.setFont (mono);
        g.drawFittedText (value, r.removeFromTop (16), juce::Justification::centred, 1, 0.7f);
        return;
    }

    auto text = getLocalBounds().withTrimmedLeft (getHeight() + 4);
    g.setColour (Colours::pinkMuted);
    g.setFont (uiFont (12.0f));
    g.drawText (name, text.removeFromTop (getHeight() / 2).withTrimmedTop (4), juce::Justification::bottomLeft);
    g.setColour (Colours::pinkDark);
    g.setFont (mono);
    g.drawFittedText (value, text.withTrimmedBottom (2), juce::Justification::topLeft, 1, 0.8f);
}

//==============================================================================
SegBar::SegBar (int count)
{
    for (int i = 0; i < count; ++i)
    {
        auto* b = buttons.add (new juce::TextButton());
        b->getProperties().set ("style", "seg");
        b->onClick = [this, i] { setSelected (i, true); };
        addAndMakeVisible (b);
    }
    setSelected (0);
}

void SegBar::setLabels (const juce::StringArray& labels)
{
    for (int i = 0; i < buttons.size() && i < labels.size(); ++i)
        buttons[i]->setButtonText (labels[i]);
}

void SegBar::setSelected (int index, bool notify)
{
    selected = juce::jlimit (0, buttons.size() - 1, index);
    for (int i = 0; i < buttons.size(); ++i)
        buttons[i]->setToggleState (i == selected, juce::dontSendNotification);
    if (notify && onChange) onChange (selected);
}

void SegBar::paint (juce::Graphics& g)
{
    g.setColour (Colours::segBg);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), getHeight() * 0.5f);
}

void SegBar::resized()
{
    auto r = getLocalBounds().reduced (3);
    const int w = r.getWidth() / juce::jmax (1, buttons.size());
    for (auto* b : buttons)
        b->setBounds (r.removeFromLeft (w).reduced (1, 0));
}

//==============================================================================
void GrainView::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.setColour (Colours::canvas);
    g.fillRoundedRectangle (b, 10.0f);
    const float w = b.getWidth(), h = b.getHeight();

    g.setColour (Colours::pinkGrid);
    for (float v : { -12.0f, 0.0f, 12.0f })
        g.drawHorizontalLine ((int) (h / 2 - v / 24.0f * (h / 2 - 8)), 0.0f, w);

    g.setFont (uiFont (10.0f));
    g.setColour (Colours::pinkLabel);
    g.drawText (tr ("past"), juce::Rectangle<float> (6, h - 15, 80, 13), juce::Justification::centredLeft);
    g.drawText (tr ("now"), juce::Rectangle<float> (w - 86, h - 15, 80, 13), juce::Justification::centredRight);

    if (proc.getParam (ID::gMix) < 1.0f)
    {
        g.setFont (uiFont (12.0f));
        g.setColour (Colours::pinkMuted);
        g.drawText (tr ("grainOn"), b, juce::Justification::centred);
        return;
    }

    const float maxBack = juce::jmax (0.2f, proc.getParam (ID::gScat) / 1000.0f + proc.getParam (ID::gSize) / 1000.0f * 2.0f);
    const float r = 3.0f + juce::jmin (10.0f, proc.getParam (ID::gSize) / 40.0f);
    const int count = proc.uiGrainCount.load();
    for (int i = 0; i < count; ++i)
    {
        const float back = proc.uiGrains[(size_t) i * 4].load(), st = proc.uiGrains[(size_t) i * 4 + 1].load();
        const bool rev = proc.uiGrains[(size_t) i * 4 + 2].load() > 0.5f;
        const float ph = proc.uiGrains[(size_t) i * 4 + 3].load();
        const float x = juce::jmax (8.0f, w - 12 - back / maxBack * (w - 24));
        const float y = h / 2 - st / 24.0f * (h / 2 - 8);
        const float a = 0.25f + 0.6f * std::sin (juce::MathConstants<float>::pi * ph);
        if (rev)
        {
            g.setColour (Colours::pinkDark.withAlpha (a));
            g.drawEllipse (x - r, y - r, r * 2, r * 2, 2.0f);
        }
        else
        {
            g.setColour (Colours::pink.withAlpha (a));
            g.fillEllipse (x - r, y - r, r * 2, r * 2);
        }
    }
}

void ScopeView::pull()
{
    int s1, n1, s2, n2;
    const int ready = proc.scopeFifo.getNumReady();
    proc.scopeFifo.prepareToRead (ready, s1, n1, s2, n2);
    auto push = [this] (const float* d, int n)
    {
        for (int i = 0; i < n; ++i) { ring[(size_t) writePos] = d[i]; writePos = (writePos + 1) % (int) ring.size(); }
    };
    if (n1 > 0) push (proc.scopeData.data() + s1, n1);
    if (n2 > 0) push (proc.scopeData.data() + s2, n2);
    proc.scopeFifo.finishedRead (n1 + n2);
    idleFrames = (n1 + n2) > 0 ? 0 : idleFrames + 1;
}

void ScopeView::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.setColour (Colours::canvas);
    g.fillRoundedRectangle (b, 10.0f);
    const float w = b.getWidth(), h = b.getHeight();
    g.setColour (Colours::pinkGrid);
    g.drawHorizontalLine ((int) (h / 2), 0.0f, w);

    if (idleFrames > 20)
    {
        g.setFont (uiFont (12.0f));
        g.setColour (Colours::pinkMuted);
        g.drawText (tr ("scopeIdle"), b, juce::Justification::centred);
        return;
    }

    const int N = 512, R = (int) ring.size();
    int start = (writePos - N + R) % R;
    for (int k = 0; k < 256; ++k)
    {
        const int i = (writePos - N - k + 2 * R) % R, j = (i + 1) % R;
        if (ring[(size_t) i] < 0.0f && ring[(size_t) j] >= 0.0f) { start = j; break; }
    }
    juce::Path path;
    for (int k = 0; k < N; ++k)
    {
        const float v = ring[(size_t) ((start + k) % R)];
        const float x = (float) k / (N - 1) * w, y = h / 2 - juce::jlimit (-1.0f, 1.0f, v * 1.6f) * (h / 2 - 5);
        if (k == 0) path.startNewSubPath (x, y); else path.lineTo (x, y);
    }
    g.setColour (Colours::pink);
    g.strokePath (path, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved));
}

//==============================================================================
MainPanel::MainPanel (PitchDriftProcessor& p)
    : proc (p), curve (p), grainView (p), scopeView (p)
{
    langSeg.setLabels ({ juce::String::fromUTF8 ("한국어"), "EN" });
    langSeg.onChange = [this] (int i) { setEnglish (i == 1); applyLanguage(); };
    addAndMakeVisible (langSeg);

    presetBox.onChange = [this]
    {
        if (const int id = presetBox.getSelectedId(); id > 0)
            proc.setCurrentProgram (id - 1);
    };
    addAndMakeVisible (presetBox);
    for (auto* b : { &prevBtn, &nextBtn }) { styleChip (*b); addAndMakeVisible (*b); }
    prevBtn.onClick = [this] { const int n = proc.getNumPrograms(); proc.setCurrentProgram ((proc.getCurrentProgram() - 1 + n) % n); };
    nextBtn.onClick = [this] { const int n = proc.getNumPrograms(); proc.setCurrentProgram ((proc.getCurrentProgram() + 1) % n); };

    for (auto* l : { &descLabel, &hintLabel, &selInfo, &infoLabel })
    {
        l->setFont (uiFont (12.0f));
        l->setColour (juce::Label::textColourId, Colours::pinkMuted);
        addAndMakeVisible (l);
    }
    descLabel.setFont (uiFont (13.0f));
    descLabel.setColour (juce::Label::textColourId, Colours::pinkDark);
    selInfo.setJustificationType (juce::Justification::centredRight);
    selInfo.setColour (juce::Label::textColourId, Colours::pinkDark);
    infoLabel.setColour (juce::Label::textColourId, Colours::pinkDark);

    // --- 곡선 영역 ---
    modeSeg.onChange = [this] (int i) { proc.setParam (ID::mode, (float) i); };
    lockSeg.onChange = [this] (int i)
    {
        proc.setParam (ID::keyLock, (float) i);
        if (i != 0)
        {
            auto pts = proc.points.get (1);
            for (auto& pt : pts) pt.y = juce::jlimit (-24.0f, 24.0f, quantizeLock (pt.y, i));
            proc.points.set (1, pts);
        }
        toolMsgFrames = 0;
    };
    lenSeg.onChange = [this] (int i)
    {
        const float oldL = lengthBeats ((int) proc.getParam (ID::length));
        const float newL = lengthBeats (i);
        if (! juce::exactlyEqual (oldL, newL)) proc.points.scaleX (newL / oldL);
        proc.setParam (ID::length, (float) i);
    };
    snapSeg.onChange = [this] (int i) { proc.setParam (ID::snap, (float) i); };
    shapeSeg.onChange = [this] (int i) { curve.setSelectedShape (i == 0 ? Smooth : i == 1 ? Linear : Step); };
    dirSeg.onChange = [this] (int i) { proc.setParam (ID::direction, (float) i); };
    satSeg.onChange = [this] (int i) { proc.setParam (ID::tSat, (float) i); };
    clipSeg.onChange = [this] (int i) { proc.setParam (ID::tClipMode, (float) i); };
    quantSeg.onChange = [this] (int i) { proc.setParam (ID::gQuant, (float) i); };
    for (auto* s : { &modeSeg, &lockSeg, &lenSeg, &snapSeg, &shapeSeg, &dirSeg, &satSeg, &clipSeg, &quantSeg })
        addAndMakeVisible (s);
    modeSeg.setLabels ({ "Random", "Draw" });

    for (auto* b : { &dupBtn, &shiftLBtn, &shiftRBtn, &bigBtn, &applyAllBtn, &deselBtn }) { styleChip (*b); addAndMakeVisible (*b); }

    dupBtn.onClick = [this]
    {
        const int idx = (int) proc.getParam (ID::length);
        if (idx >= numLengths - 1) { showToolMessage (tr ("dupMax")); return; }
        const float L = lengthBeats (idx);
        for (int m = 0; m < 2; ++m) proc.points.set (m, duplicatePoints (proc.points.get (m), L));
        proc.setParam (ID::length, (float) (idx + 1));
        curve.clearSelection();
        const int bars = (int) (lengthBeats (idx + 1) / 4);
        showToolMessage (juce::String (bars) + tr ("dupOk"));
    };
    auto shift = [this] (int dir)
    {
        float u = snapBeats ((int) proc.getParam (ID::snap));
        if (u <= 0.0f) u = 0.25f;
        const int m = (int) proc.getParam (ID::mode);
        proc.points.set (m, shiftPoints (proc.points.get (m), dir * u, lengthBeats ((int) proc.getParam (ID::length))));
        curve.clearSelection();
        showToolMessage (tr ("shiftOk"));
    };
    shiftLBtn.onClick = [shift] { shift (-1); };
    shiftRBtn.onClick = [shift] { shift (1); };
    bigBtn.onClick = [this] { bigView = ! bigView; bigBtn.setButtonText (tr (bigView ? "small" : "big")); resized(); repaint(); };
    applyAllBtn.onClick = [this] { const int i = shapeSeg.getSelected(); curve.applyShapeToAll (i == 0 ? Smooth : i == 1 ? Linear : Step); };
    deselBtn.onClick = [this] { curve.clearSelection(); };

    addAndMakeVisible (curve);
    curve.onSelectionChanged = [this] { updateSelectionInfo(); };
    addAndMakeVisible (grainView);
    addAndMakeVisible (scopeView);

    // --- 노브 ---
    addKnob (ID::mMix, "Mix", false);         addKnob (ID::mOut, "Output", false);
    addKnob (ID::rAmount, "Amount", false);   addKnob (ID::rSpeed, "Speed", false);
    addKnob (ID::rSmooth, "Smooth", false);   addKnob (ID::rMix, "Mix", false);
    addKnob (ID::dAmount, "Amount", false);   addKnob (ID::dGlide, "Glide", false);
    addKnob (ID::dMix, "Mix", false);
    addKnob (ID::chaos, "Chaos", false);      addKnob (ID::spike, "Spike", false);
    addKnob (ID::transpose, "Transpose", false);
    for (auto [id, n] : { std::pair { ID::tDrive, "Drive" }, { ID::tDens, "Density" }, { ID::tClip, "Clip" }, { ID::tBits, "Bits" }, { ID::tRate, "Rate" },
                          { ID::tNoise, "Noise" }, { ID::tTone, "Tone" }, { ID::tWiden, "Widen" }, { ID::tComp, "Compress" }, { ID::tMix, "Mix" },
                          { ID::gMix, "Mix" }, { ID::gSize, "Size" }, { ID::gDens, "Density" }, { ID::gPitch, "Pitch" }, { ID::gSpread, "Spread" },
                          { ID::gRev, "Reverse" }, { ID::gScat, "Scatter" }, { ID::gFb, "Feedback" }, { ID::gWidth, "Width" },
                          { ID::dlyWet, "Wet" }, { ID::dlySpeed, "Speed" }, { ID::dlyTime, "Time" }, { ID::xover, "Split" },
                          { ID::loVol, "Volume" }, { ID::loShape, "Waveshape" }, { ID::loRamt, "Rand Amt" }, { ID::loRspd, "Rand Spd" },
                          { ID::hiVol, "Volume" }, { ID::hiShape, "Waveshape" }, { ID::hiRamt, "Rand Amt" }, { ID::hiRspd, "Rand Spd" } })
        addKnob (id, n, true);

    for (int v : { -12, -7, -5, 12, 0 })
    {
        auto* b = quickBtns.add (new juce::TextButton (v > 0 ? "+" + juce::String (v) : juce::String (v)));
        styleChip (*b);
        b->onClick = [this, v] { proc.setParam (ID::transpose, (float) v); };
        addAndMakeVisible (b);
    }

    langSeg.setSelected (isEnglish() ? 1 : 0);
    applyLanguage();
    syncFromParams();
    updatePresetInfo();
    updateSelectionInfo();
    startTimerHz (30);
}

MainPanel::~MainPanel() = default;

Knob& MainPanel::addKnob (const char* id, const char* name, bool vertical)
{
    auto* k = knobs.add (new Knob (proc.apvts, id, name, vertical));
    knobById[id] = k;
    addAndMakeVisible (k);
    return *k;
}

void MainPanel::styleChip (juce::TextButton& b)
{
    b.getProperties().set ("style", "chip");
    b.setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void MainPanel::showToolMessage (const juce::String& m)
{
    toolMsg = m;
    toolMsgFrames = 90;
    infoLabel.setText (m, juce::dontSendNotification);
}

//==============================================================================
void MainPanel::applyLanguage()
{
    lockSeg.setLabels ({ tr ("lockOff"), tr ("lockOct"), tr ("lockFifth") });
    lenSeg.setLabels ({ tr ("bar1"), tr ("bar2"), tr ("bar4"), tr ("bar8"), tr ("bar16") });
    snapSeg.setLabels ({ tr ("snap16"), tr ("snap8"), tr ("snap4"), tr ("snapOff") });
    shapeSeg.setLabels ({ tr ("smooth"), tr ("linear"), tr ("step") });
    dirSeg.setLabels ({ tr ("both"), tr ("down"), tr ("up") });
    satSeg.setLabels ({ tr ("tape"), tr ("tube"), tr ("fuzz") });
    clipSeg.setLabels ({ tr ("soft"), tr ("hard"), tr ("fold") });
    quantSeg.setLabels ({ tr ("qFree"), tr ("qSemi"), tr ("qOct"), tr ("qFifth") });
    dupBtn.setButtonText (tr ("dup"));
    shiftLBtn.setButtonText (tr ("shiftL"));
    shiftRBtn.setButtonText (tr ("shiftR"));
    bigBtn.setButtonText (tr (bigView ? "small" : "big"));
    applyAllBtn.setButtonText (tr ("applyAll"));
    deselBtn.setButtonText (tr ("deselect"));
    quickBtns[0]->setButtonText (isEnglish() ? "-12 oct" : juce::String::fromUTF8 ("-12 옥타브"));

    presetBox.clear (juce::dontSendNotification);
    presetBox.setTextWhenNothingSelected (tr ("presetPick"));
    presetBox.addItem (tr ("init"), 1);
    juce::String lastCat;
    const auto& presets = getPresets();
    for (int i = 0; i < (int) presets.size(); ++i)
    {
        const auto cat = tr (presets[(size_t) i].category);
        if (cat != lastCat) { presetBox.addSectionHeading (cat); lastCat = cat; }
        presetBox.addItem (juce::String::fromUTF8 (isEnglish() ? presets[(size_t) i].nameEn : presets[(size_t) i].nameKo), i + 2);
    }

    lastMode = -1;
    updatePresetInfo();
    updateSelectionInfo();
    syncFromParams();
    resized();
    repaint();
}

void MainPanel::syncFromParams()
{
    auto get = [this] (const char* id) { return (int) proc.getParam (id); };
    struct { SegBar* seg; const char* id; } binds[] = {
        { &modeSeg, ID::mode }, { &lockSeg, ID::keyLock }, { &lenSeg, ID::length }, { &snapSeg, ID::snap },
        { &dirSeg, ID::direction }, { &satSeg, ID::tSat }, { &clipSeg, ID::tClipMode }, { &quantSeg, ID::gQuant } };
    for (auto& b : binds)
        if (b.seg->getSelected() != get (b.id)) b.seg->setSelected (get (b.id));

    const int mode = get (ID::mode);
    if (mode != lastMode)
    {
        lastMode = mode;
        layoutBottomVisible (! bigView);
        hintLabel.setText (tr (mode == 0 ? "hintRandom" : "hintDraw"), juce::dontSendNotification);
        if (cards.size() > 3) cards[3].title = mode == 0 ? "Wobble  /  Random" : "Wobble  /  Draw";
        repaint();
    }
}

void MainPanel::updatePresetInfo()
{
    const int prog = proc.getCurrentProgram();
    presetBox.setSelectedId (prog + 1, juce::dontSendNotification);
    if (prog <= 0) descLabel.setText (tr ("initDesc"), juce::dontSendNotification);
    else
    {
        const auto& pr = getPresets()[(size_t) prog - 1];
        descLabel.setText (juce::String::fromUTF8 (isEnglish() ? pr.descEn : pr.descKo), juce::dontSendNotification);
    }
}

void MainPanel::updateSelectionInfo()
{
    const int s = curve.getSelected();
    if (s < 0) selInfo.setText (tr ("selNone"), juce::dontSendNotification);
    else selInfo.setText (isEnglish() ? "Point " + juce::String (s + 1) + " > " + juce::String (s + 2)
                                      : juce::String (s + 1) + tr ("point") + " > " + juce::String (s + 2) + tr ("point"),
                          juce::dontSendNotification);
    const int sh = curve.getSelectedShape();
    shapeSeg.setSelected (sh == Smooth ? 0 : sh == Linear ? 1 : 2);
}

void MainPanel::timerCallback()
{
    syncFromParams();
    if (const int c = proc.presetChangeCounter.load(); c != lastPresetCounter)
    {
        lastPresetCounter = c;
        updatePresetInfo();
        if (langSeg.getSelected() != (isEnglish() ? 1 : 0)) { langSeg.setSelected (isEnglish() ? 1 : 0); applyLanguage(); }
    }

    if (toolMsgFrames > 0) --toolMsgFrames;
    else infoLabel.setText (tr ((juce::String ("lockInfo") + juce::String ((int) proc.getParam (ID::keyLock))).toRawUTF8()), juce::dontSendNotification);

    meterVal = juce::jmax (proc.uiPeak.exchange (0.0f), meterVal * 0.85f);
    if (meterVal > 1.0f) clipHold = 60;
    else if (clipHold > 0) --clipHold;

    scopeView.pull();
    scopeView.repaint();
    grainView.repaint();
    repaint (masterMeter.expanded (4, 20).withLeft (masterMeter.getX() - 60).withRight (masterMeter.getRight() + 90));
    repaint (loMeter.expanded (2));
    repaint (hiMeter.expanded (2));
}

//==============================================================================
void MainPanel::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::white);
    g.setColour (Colours::pinkGrid);
    g.drawHorizontalLine (124, 0.0f, (float) getWidth());

    // 로고
    {
        const juce::Rectangle<float> mark (24, 16, 40, 40);
        g.setColour (Colours::pink);
        g.fillRoundedRectangle (mark, 12.0f);
        juce::Path wave;
        const float sx = mark.getWidth() / 32.0f;
        auto pt = [&] (float x, float y) { return juce::Point<float> (mark.getX() + x * sx, mark.getY() + y * sx); };
        wave.startNewSubPath (pt (5, 18));
        wave.cubicTo (pt (8, 18), pt (8, 10), pt (11, 10));
        wave.cubicTo (pt (14, 10), pt (14, 22), pt (17, 22));
        wave.cubicTo (pt (20, 22), pt (20, 8), pt (23, 8));
        wave.cubicTo (pt (26, 8), pt (26, 15), pt (27, 15));
        g.setColour (juce::Colours::white);
        g.strokePath (wave, juce::PathStrokeType (2.6f * sx, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (juce::Colour (0xffffd3e5));
        const auto dot = pt (25.5f, 8.5f);
        g.fillEllipse (dot.x - 2.2f * sx, dot.y - 2.2f * sx, 4.4f * sx, 4.4f * sx);

        juce::AttributedString word;
        word.append ("Pitch", logoFont (28.0f), Colours::pinkDeep);
        word.append ("Drift", logoFont (28.0f), Colours::pinkSoft);
        word.draw (g, { 74, 18, 200, 36 });
        g.setFont (uiFont (12.0f));
        g.setColour (Colours::pinkLabel);
        g.drawText (tr ("subtitle"), juce::Rectangle<int> (76, 50, 360, 16), juce::Justification::centredLeft);
    }
    {
        const juce::Rectangle<float> pill (1212, 26, 48, 22);
        g.setColour (Colours::pinkLine);
        g.drawRoundedRectangle (pill, 11.0f, 1.0f);
        g.setColour (Colours::pinkLabel);
        g.setFont (uiFont (12.0f));
        g.drawText ("v2.0", pill, juce::Justification::centred);
    }

    for (auto& c : cards)
    {
        g.setColour (Colours::card);
        g.fillRoundedRectangle (c.r.toFloat(), 14.0f);
        if (c.title.isNotEmpty())
        {
            g.setColour (Colours::pinkDeep);
            g.setFont (logoFont (16.0f));
            g.drawText (c.title, c.r.getX() + 14, c.r.getY() + 8, c.r.getWidth() - 28, 22, juce::Justification::centredLeft);
        }
        if (c.sub.isNotEmpty())
        {
            g.setColour (Colours::pinkMuted);
            g.setFont (uiFont (11.0f));
            g.drawFittedText (c.sub, c.r.getX() + 14, c.r.getY() + 30, c.r.getWidth() - 28, 14, juce::Justification::centredLeft, 1, 0.8f);
        }
    }

    // 마스터 미터
    {
        g.setFont (uiFont (11.0f));
        g.setColour (Colours::pinkMuted);
        g.drawText ("Level", masterMeter.getX() - 46, masterMeter.getY() - 5, 42, 16, juce::Justification::centredLeft);
        const float db = meterVal > 1.0e-5f ? juce::Decibels::gainToDecibels (meterVal) : -100.0f;
        const float f = juce::jlimit (0.0f, 1.0f, (db + 48.0f) / 54.0f);
        g.setColour (Colours::pinkGrid);
        g.fillRoundedRectangle (masterMeter.toFloat(), 4.0f);
        g.setColour (db > 0.0f ? Colours::pinkDark : Colours::pink);
        g.fillRoundedRectangle (masterMeter.toFloat().withWidth (masterMeter.getWidth() * f), 4.0f);
        g.setColour (Colours::pinkDark);
        g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 12.0f, juce::Font::bold)));
        g.drawText (db > -99.0f ? (db > 0 ? "+" : "") + juce::String (db, 1) + " dB" : juce::String ("-inf dB"),
                    masterMeter.getRight() + 6, masterMeter.getY() - 5, 80, 16, juce::Justification::centredLeft);
        if (clipHold > 0)
        {
            g.setFont (uiFont (11.0f));
            g.drawText (tr ("clipWarn"), masterMeter.getX() - 46, masterMeter.getBottom() + 4, 400, 14, juce::Justification::centredLeft);
        }
    }

    if (! bigView)
    {
        for (auto [m, v] : { std::pair { loMeter, proc.uiLoDrive.load() }, std::pair { hiMeter, proc.uiHiDrive.load() } })
        {
            g.setColour (Colours::pinkGrid);
            g.fillRoundedRectangle (m.toFloat(), 3.0f);
            g.setColour (Colours::pink);
            g.fillRoundedRectangle (m.toFloat().withWidth (m.getWidth() * juce::jlimit (0.0f, 1.0f, v)), 3.0f);
        }
        g.setFont (logoFont (13.0f));
        g.setColour (Colours::pinkDeep);
        g.drawText ("Bass", bassLabelArea, juce::Justification::centredLeft);
        g.drawText ("High", highLabelArea, juce::Justification::centredLeft);
        g.setFont (uiFont (11.0f));
        g.setColour (Colours::pinkMuted);
        g.drawText (tr ("chaos"), chaosLabelArea, juce::Justification::centredLeft);
        g.drawText (tr ("dir"), dirLabelArea, juce::Justification::centredLeft);
        g.drawText (isEnglish() ? "Quick set" : juce::String::fromUTF8 ("빠르게 바꾸기"), quickLabelArea, juce::Justification::centredLeft);
    }

    g.setFont (uiFont (12.0f));
    g.setColour (Colours::pinkMuted);
    g.drawText (tr ("keyLock"), lockLabelArea, juce::Justification::centredRight);
    g.drawText (tr ("shape"), shapeLabelArea, juce::Justification::centredLeft);
}

void MainPanel::layoutBottomVisible (bool visible)
{
    const int mode = (int) proc.getParam (ID::mode);
    for (auto& [id, k] : knobById)
    {
        const bool top = id == ID::mMix || id == ID::mOut || (id.startsWith ("t") && id != ID::transpose);
        if (top) { k->setVisible (true); continue; }
        bool show = visible;
        if (id == ID::rAmount || id == ID::rSpeed || id == ID::rSmooth || id == ID::rMix) show = visible && mode == 0;
        if (id == ID::dAmount || id == ID::dGlide || id == ID::dMix) show = visible && mode == 1;
        k->setVisible (show);
    }
    for (auto* c : std::initializer_list<juce::Component*> { &dirSeg, &quantSeg, &grainView })
        c->setVisible (visible);
    for (auto* b : quickBtns) b->setVisible (visible);
}

void MainPanel::resized()
{
    cards.clear();
    const int dy = bigView ? 312 : 0;

    // 헤더
    langSeg.setBounds (1060, 22, 140, 30);
    prevBtn.setBounds (24, 82, 32, 30);
    presetBox.setBounds (62, 80, 380, 34);
    nextBtn.setBounds (448, 82, 32, 30);
    descLabel.setBounds (492, 82, 768, 30);

    // 곡선 카드
    cards.push_back ({ { 20, 132, 780, 428 + dy }, {}, {} });
    modeSeg.setBounds (34, 144, 170, 30);
    lockLabelArea = { 206, 144, 66, 30 };
    lockSeg.setBounds (276, 144, 280, 30);
    lenSeg.setBounds (566, 144, 220, 30);
    curve.setBounds (34, 184, 752, 250 + dy);
    hintLabel.setBounds (34, 438 + dy, 752, 18);
    dupBtn.setBounds (34, 462 + dy, 104, 28);
    shiftLBtn.setBounds (144, 462 + dy, 90, 28);
    shiftRBtn.setBounds (240, 462 + dy, 90, 28);
    bigBtn.setBounds (336, 462 + dy, 104, 28);
    snapSeg.setBounds (450, 462 + dy, 336, 28);
    shapeLabelArea = { 36, 498 + dy, 70, 28 };
    shapeSeg.setBounds (106, 498 + dy, 240, 28);
    applyAllBtn.setBounds (354, 499 + dy, 110, 26);
    deselBtn.setBounds (470, 499 + dy, 90, 26);
    selInfo.setBounds (566, 498 + dy, 220, 28);
    infoLabel.setBounds (34, 532 + dy, 752, 20);

    auto place = [this] (const char* id, int x, int y, int w, int h) { knobById[id]->setBounds (x, y, w, h); };

    // Master
    cards.push_back ({ { 816, 132, 444, 124 }, "Master", tr ("masterSub") });
    place (ID::mMix, 830, 172, 200, 50);
    place (ID::mOut, 1040, 172, 200, 50);
    masterMeter = { 876, 232, 290, 8 };

    // Grit
    cards.push_back ({ { 816, 266, 444, 294 + dy }, "Grit", tr ("gritSub") });
    satSeg.setBounds (830, 316, 206, 28);
    clipSeg.setBounds (1046, 316, 200, 28);
    scopeView.setBounds (830, 352, 416, 48 + dy);
    {
        const char* ids[] = { ID::tDrive, ID::tDens, ID::tClip, ID::tBits, ID::tRate, ID::tNoise, ID::tTone, ID::tWiden, ID::tComp, ID::tMix };
        for (int i = 0; i < 10; ++i)
            place (ids[i], 830 + (i % 5) * 83, 404 + dy + (i / 5) * 76, 83, 76);
    }

    // 아래 줄
    cards.push_back ({ { 20, 572, 236, 312 }, lastMode == 0 ? "Wobble  /  Random" : "Wobble  /  Draw", tr ("wobbleSub") });
    place (ID::rAmount, 30, 616, 108, 48); place (ID::rSpeed, 140, 616, 108, 48);
    place (ID::rSmooth, 30, 668, 108, 48); place (ID::rMix, 140, 668, 108, 48);
    place (ID::dAmount, 30, 616, 108, 48); place (ID::dGlide, 140, 616, 108, 48);
    place (ID::dMix, 30, 668, 108, 48);
    chaosLabelArea = { 34, 720, 200, 16 };
    place (ID::chaos, 30, 738, 108, 48); place (ID::spike, 140, 738, 108, 48);
    dirLabelArea = { 34, 794, 200, 16 };
    dirSeg.setBounds (30, 812, 216, 28);

    cards.push_back ({ { 268, 572, 200, 312 }, "Pitch", tr ("pitchSub") });
    place (ID::transpose, 282, 616, 176, 52);
    quickLabelArea = { 284, 680, 170, 16 };
    quickBtns[0]->setBounds (282, 700, 96, 28);
    quickBtns[1]->setBounds (384, 700, 72, 28);
    quickBtns[2]->setBounds (282, 734, 56, 28);
    quickBtns[3]->setBounds (342, 734, 56, 28);
    quickBtns[4]->setBounds (402, 734, 54, 28);

    cards.push_back ({ { 480, 572, 380, 312 }, "Grain", tr ("grainSub") });
    grainView.setBounds (494, 612, 352, 56);
    quantSeg.setBounds (494, 676, 352, 26);
    {
        const char* ids[] = { ID::gMix, ID::gSize, ID::gDens, ID::gPitch, ID::gSpread, ID::gRev, ID::gScat, ID::gFb, ID::gWidth };
        for (int i = 0; i < 9; ++i)
            place (ids[i], 494 + (i % 5) * 70, 708 + (i / 5) * 76, 70, 74);
    }

    cards.push_back ({ { 872, 572, 388, 312 }, "Random Delay  /  Split Shaper", tr ("dlySub") + "  /  " + tr ("splitSub") });
    {
        const char* ids[] = { ID::dlyWet, ID::dlySpeed, ID::dlyTime, ID::xover };
        for (int i = 0; i < 4; ++i) place (ids[i], 886 + i * 92, 616, 88, 70);
    }
    bassLabelArea = { 886, 704, 60, 18 };
    highLabelArea = { 886, 784, 60, 18 };
    loMeter = { 886, 726, 58, 6 };
    hiMeter = { 886, 806, 58, 6 };
    {
        const char* lo[] = { ID::loVol, ID::loShape, ID::loRamt, ID::loRspd };
        const char* hi[] = { ID::hiVol, ID::hiShape, ID::hiRamt, ID::hiRspd };
        for (int i = 0; i < 4; ++i)
        {
            place (lo[i], 952 + i * 74, 698, 72, 72);
            place (hi[i], 952 + i * 74, 778, 72, 72);
        }
    }

    if (bigView)
    {
        cards.erase (cards.begin() + 3, cards.end());
        cards[2].r = { 816, 266, 444, 618 };
    }
    layoutBottomVisible (! bigView);
}

//==============================================================================
PitchDriftEditor::PitchDriftEditor (PitchDriftProcessor& p)
    : AudioProcessorEditor (&p)
{
    setLookAndFeel (&lnf);
    panel = std::make_unique<MainPanel> (p);
    addAndMakeVisible (*panel);
    panel->setBounds (0, 0, MainPanel::baseW, MainPanel::baseH);

    setResizable (true, true);
    setResizeLimits (MainPanel::baseW * 6 / 10, MainPanel::baseH * 6 / 10, MainPanel::baseW * 3 / 2, MainPanel::baseH * 3 / 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) MainPanel::baseW / MainPanel::baseH);
    setSize (MainPanel::baseW * 4 / 5, MainPanel::baseH * 4 / 5);
}

PitchDriftEditor::~PitchDriftEditor()
{
    setLookAndFeel (nullptr);
}

void PitchDriftEditor::resized()
{
    const float scale = (float) getWidth() / (float) MainPanel::baseW;
    panel->setTransform (juce::AffineTransform::scale (scale));
}
