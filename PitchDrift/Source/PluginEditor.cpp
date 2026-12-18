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
    setColour (juce::TooltipWindow::backgroundColourId, juce::Colours::white);
    setColour (juce::TooltipWindow::textColourId, Colours::pinkDark);
}

void PinkLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                        float, float, juce::Slider&)
{
    const auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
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

    const juce::Point<float> tip (c.x + std::sin (av) * ir * 0.8f, c.y - std::cos (av) * ir * 0.8f);
    g.setColour (Colours::pinkDeep);
    g.drawLine ({ c, tip }, 2.3f);
}

void PinkLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const auto style = b.getProperties()["style"].toString();
    const float rad = r.getHeight() * 0.5f;

    if (style == "seg")
    {
        if (b.getToggleState())
        {
            g.setColour (Colours::pink);
            g.fillRoundedRectangle (r, rad);
        }
        else if (over)
        {
            g.setColour (Colours::pinkGrid.withAlpha (0.6f));
            g.fillRoundedRectangle (r, rad);
        }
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
    g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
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
Knob::Knob (juce::AudioProcessorValueTreeState& state, const juce::String& paramId, const juce::String& n)
    : name (n)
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
    const int d = getHeight();
    slider.setBounds (0, 0, d, d);
}

void Knob::paint (juce::Graphics& g)
{
    const int d = getHeight();
    auto text = getLocalBounds().withTrimmedLeft (d + 4);
    g.setColour (Colours::pinkMuted);
    g.setFont (uiFont (12.0f));
    g.drawText (name, text.removeFromTop (getHeight() / 2).withTrimmedTop (4), juce::Justification::bottomLeft);

    auto value = slider.getTextFromValue (slider.getValue());
    if (unit.isNotEmpty()) value << " " << unit;
    g.setColour (Colours::pinkDark);
    g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 14.0f, juce::Font::bold)));
    g.drawText (value, text.withTrimmedBottom (2), juce::Justification::topLeft);
}

//==============================================================================
SegBar::SegBar (const juce::StringArray& labels)
{
    for (int i = 0; i < labels.size(); ++i)
    {
        auto* b = buttons.add (new juce::TextButton (labels[i]));
        b->getProperties().set ("style", "seg");
        b->setClickingTogglesState (false);
        b->onClick = [this, i] { setSelected (i, true); };
        addAndMakeVisible (b);
    }
    setSelected (0);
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
PitchDriftEditor::PitchDriftEditor (PitchDriftProcessor& p)
    : AudioProcessorEditor (&p), proc (p),
      modeSeg ({ "Random", "Draw" }),
      lenSeg ({ K ("1마디"), K ("2마디"), K ("4마디") }),
      snapSeg ({ K ("스냅 1/16"), K ("스냅 끔") }),
      shapeSeg ({ K ("부드럽게"), K ("직선"), K ("계단") }),
      dirSeg ({ K ("위아래"), K ("아래로만"), K ("위로만") }),
      curve (p)
{
    setLookAndFeel (&lnf);

    // --- 프리셋 메뉴 ---
    presetBox.setTextWhenNothingSelected (K ("프리셋 선택"));
    presetBox.addItem (K ("기본값 (Init)"), 1);
    juce::String lastCat;
    const auto& presets = getPresets();
    for (int i = 0; i < (int) presets.size(); ++i)
    {
        const auto cat = K (presets[(size_t) i].category);
        if (cat != lastCat) { presetBox.addSectionHeading (cat); lastCat = cat; }
        presetBox.addItem (K (presets[(size_t) i].name), i + 2);
    }
    presetBox.onChange = [this]
    {
        if (const int id = presetBox.getSelectedId(); id > 0)
            proc.setCurrentProgram (id - 1);
    };
    addAndMakeVisible (presetBox);

    for (auto* b : { &prevBtn, &nextBtn })
    {
        styleChip (*b);
        addAndMakeVisible (*b);
    }
    prevBtn.onClick = [this] { const int n = proc.getNumPrograms(); proc.setCurrentProgram ((proc.getCurrentProgram() - 1 + n) % n); };
    nextBtn.onClick = [this] { const int n = proc.getNumPrograms(); proc.setCurrentProgram ((proc.getCurrentProgram() + 1) % n); };

    descLabel.setFont (uiFont (13.0f));
    descLabel.setColour (juce::Label::textColourId, Colours::pinkDark);
    descLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (descLabel);

    // --- 곡선 편집 영역 ---
    modeSeg.onChange = [this] (int i) { proc.setParam (ID::mode, (float) i); };
    lenSeg.onChange = [this] (int i)
    {
        const float oldL = lengthBeats ((int) proc.apvts.getRawParameterValue (ID::length)->load());
        const float newL = lengthBeats (i);
        if (! juce::exactlyEqual (oldL, newL)) proc.points.scaleX (newL / oldL);
        proc.setParam (ID::length, (float) i);
    };
    snapSeg.onChange = [this] (int i) { proc.setParam (ID::snap, (float) i); };
    shapeSeg.onChange = [this] (int i) { curve.setSelectedShape (i); };
    dirSeg.onChange = [this] (int i) { proc.setParam (ID::direction, (float) i); };
    for (auto* s : { &modeSeg, &lenSeg, &snapSeg, &shapeSeg, &dirSeg })
        addAndMakeVisible (s);

    applyAllBtn.setButtonText (K ("모든 구간에 적용"));
    deselBtn.setButtonText (K ("선택 해제"));
    for (auto* b : { &applyAllBtn, &deselBtn })
    {
        styleChip (*b);
        addAndMakeVisible (*b);
    }
    applyAllBtn.onClick = [this] { curve.applyShapeToAll (shapeSeg.getSelected()); };
    deselBtn.onClick = [this] { curve.clearSelection(); };

    addAndMakeVisible (curve);
    curve.onSelectionChanged = [this] { updateSelectionInfo(); };

    for (auto* l : { &hintLabel, &selInfo })
    {
        l->setFont (uiFont (12.0f));
        l->setColour (juce::Label::textColourId, Colours::pinkMuted);
        addAndMakeVisible (l);
    }
    selInfo.setJustificationType (juce::Justification::centredRight);
    selInfo.setColour (juce::Label::textColourId, Colours::pinkDark);

    // --- 노브 ---
    addKnob (ID::rAmount, "Amount");   addKnob (ID::rSpeed, "Speed");
    addKnob (ID::rSmooth, "Smooth");   addKnob (ID::rMix, "Mix");
    addKnob (ID::dAmount, "Amount");   addKnob (ID::dGlide, "Glide");
    addKnob (ID::dMix, "Mix");
    addKnob (ID::chaos, "Chaos");      addKnob (ID::spike, "Spike");
    addKnob (ID::transpose, "Transpose");
    addKnob (ID::dlyWet, "Wet");       addKnob (ID::dlySpeed, "Speed");   addKnob (ID::dlyTime, "Time");
    addKnob (ID::xover, "Split");      addKnob (ID::crush, "Crush");
    addKnob (ID::loVol, "Volume");     addKnob (ID::loShape, "Waveshape");
    addKnob (ID::loRamt, "Rand Amt");  addKnob (ID::loRspd, "Rand Spd");
    addKnob (ID::hiVol, "Volume");     addKnob (ID::hiShape, "Waveshape");
    addKnob (ID::hiRamt, "Rand Amt");  addKnob (ID::hiRspd, "Rand Spd");

    for (int v : { -12, -7, -5, -3, 0 })
    {
        auto* b = quickBtns.add (new juce::TextButton (v == -12 ? K ("-12 옥타브") : juce::String (v)));
        styleChip (*b);
        b->onClick = [this, v] { proc.setParam (ID::transpose, (float) v); };
        addAndMakeVisible (b);
    }

    setSize (1160, 760);
    syncFromParams();
    updatePresetInfo();
    updateSelectionInfo();
    startTimerHz (30);
}

PitchDriftEditor::~PitchDriftEditor()
{
    setLookAndFeel (nullptr);
}

Knob& PitchDriftEditor::addKnob (const char* id, const char* name)
{
    auto* k = knobs.add (new Knob (proc.apvts, id, name));
    knobById[id] = k;
    addAndMakeVisible (k);
    return *k;
}

void PitchDriftEditor::styleChip (juce::TextButton& b)
{
    b.getProperties().set ("style", "chip");
    b.setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

//==============================================================================
void PitchDriftEditor::syncFromParams()
{
    auto get = [this] (const char* id) { return (int) proc.apvts.getRawParameterValue (id)->load(); };
    const int mode = get (ID::mode);
    if (modeSeg.getSelected() != mode) modeSeg.setSelected (mode);
    if (lenSeg.getSelected() != get (ID::length)) lenSeg.setSelected (get (ID::length));
    if (snapSeg.getSelected() != get (ID::snap)) snapSeg.setSelected (get (ID::snap));
    if (dirSeg.getSelected() != get (ID::direction)) dirSeg.setSelected (get (ID::direction));

    if (mode != lastMode)
    {
        lastMode = mode;
        for (auto* id : { ID::rAmount, ID::rSpeed, ID::rSmooth, ID::rMix })
            knobById[id]->setVisible (mode == 0);
        for (auto* id : { ID::dAmount, ID::dGlide, ID::dMix })
            knobById[id]->setVisible (mode == 1);
        hintLabel.setText (mode == 0
                               ? K ("곡선 높이 = 그 위치에서 흔들리는 세기 · 빈 곳 클릭: 점 추가 · 점 클릭: 구간 선택 · 드래그: 이동 · 더블클릭/우클릭: 삭제")
                               : K ("곡선 높이 = 음정 · 빈 곳 클릭: 점 추가 · 점 클릭: 구간 선택 · 드래그: 이동 · 더블클릭/우클릭: 삭제"),
                           juce::dontSendNotification);
        if (! cards.empty()) cards[1].title = K (mode == 0 ? "Wobble  ·  Random" : "Wobble  ·  Draw");
        repaint();
    }
}

void PitchDriftEditor::updatePresetInfo()
{
    const int prog = proc.getCurrentProgram();
    presetBox.setSelectedId (prog + 1, juce::dontSendNotification);
    if (prog <= 0)
        descLabel.setText (K ("기본 상태예요. 위에서 프리셋을 고르거나 곡선을 직접 그려 보세요."), juce::dontSendNotification);
    else
        descLabel.setText (K (getPresets()[(size_t) prog - 1].description), juce::dontSendNotification);
}

void PitchDriftEditor::updateSelectionInfo()
{
    const int s = curve.getSelected();
    selInfo.setText (s >= 0 ? juce::String (s + 1) + K ("번 점 → ") + juce::String (s + 2) + K ("번 점")
                            : K ("점을 클릭해서 구간 선택"),
                     juce::dontSendNotification);
    shapeSeg.setSelected (curve.getSelectedShape());
}

void PitchDriftEditor::timerCallback()
{
    syncFromParams();
    if (const int c = proc.presetChangeCounter.load(); c != lastPresetCounter)
    {
        lastPresetCounter = c;
        updatePresetInfo();
    }
    repaint (loMeter.expanded (2));
    repaint (hiMeter.expanded (2));
}

//==============================================================================
void PitchDriftEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::white);

    // 헤더
    g.setColour (Colours::pinkGrid);
    g.drawHorizontalLine (78, 0.0f, (float) getWidth());

    // 로고
    {
        const juce::Rectangle<float> mark (24, 18, 40, 40);
        g.setColour (Colours::pink);
        g.fillRoundedRectangle (mark, 12.0f);
        juce::Path wave;
        const float sx = mark.getWidth() / 32.0f, ox = mark.getX(), oy = mark.getY();
        auto pt = [&] (float x, float y) { return juce::Point<float> (ox + x * sx, oy + y * sx); };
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
        word.draw (g, { 74, 20, 200, 36 });

        g.setFont (uiFont (12.0f));
        g.setColour (Colours::pinkLabel);
        g.drawText (K ("피치 흔들림 · 랜덤신스 스타일 이펙트"), juce::Rectangle<int> (76, 52, 260, 16), juce::Justification::centredLeft);
    }

    // 버전
    {
        const juce::Rectangle<float> pill (1092, 26, 48, 22);
        g.setColour (Colours::pinkLine);
        g.drawRoundedRectangle (pill, 11.0f, 1.0f);
        g.setColour (Colours::pinkLabel);
        g.setFont (uiFont (12.0f));
        g.drawText ("v1.0", pill, juce::Justification::centred);
    }

    // 카드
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
            g.drawText (c.sub, c.r.getX() + 14, c.r.getY() + 30, c.r.getWidth() - 28, 14, juce::Justification::centredLeft);
        }
    }

    // Bass / High 서브카드 + 셰이프 미터
    for (auto [meter, label, value] : { std::tuple { loMeter, "Bass", proc.uiLoDrive.load() },
                                        std::tuple { hiMeter, "High", proc.uiHiDrive.load() } })
    {
        const auto sub = juce::Rectangle<int> (meter.getX() - 64, meter.getY() - 10, meter.getWidth() + 76, 144);
        g.setColour (juce::Colours::white);
        g.fillRoundedRectangle (sub.toFloat(), 10.0f);
        g.setColour (Colours::pinkGrid2);
        g.drawRoundedRectangle (sub.toFloat().reduced (0.5f), 10.0f, 1.0f);
        g.setColour (Colours::pinkDeep);
        g.setFont (logoFont (14.0f));
        g.drawText (label, sub.getX() + 10, sub.getY() + 4, 50, 18, juce::Justification::centredLeft);

        g.setColour (Colours::pinkGrid);
        g.fillRoundedRectangle (meter.toFloat(), 3.0f);
        g.setColour (Colours::pink);
        g.fillRoundedRectangle (meter.toFloat().withWidth (meter.getWidth() * juce::jlimit (0.0f, 1.0f, value)), 3.0f);
    }

    g.setFont (uiFont (12.0f));
    g.setColour (Colours::pinkMuted);
    g.drawText (K ("구간 모양"), shapeLabelArea, juce::Justification::centredLeft);
    g.drawText (K ("빠르게 바꾸기"), quickLabelArea, juce::Justification::centredLeft);
    g.drawText (K ("흔들림 방향 (Random 모드)"), dirLabelArea, juce::Justification::centredLeft);

    g.setFont (uiFont (12.0f));
    g.drawFittedText (K ("Chaos: 바뀌는 간격을 들쭉날쭉하게 만들어요.\nSpike: 가끔 예고 없이 크게 튀게 해요.\n음정 · 셰이프 · 딜레이의 모든 랜덤에 적용돼요."),
                      chaosHelpArea, juce::Justification::topLeft, 3);
}

void PitchDriftEditor::resized()
{
    cards.clear();

    // 헤더
    prevBtn.setBounds (640, 24, 32, 28);
    presetBox.setBounds (678, 22, 364, 32);
    nextBtn.setBounds (1048, 24, 32, 28);
    descLabel.setBounds (24, 84, 1116, 20);

    // 곡선 카드
    const juce::Rectangle<int> curveCard (20, 108, 724, 360);
    cards.push_back ({ curveCard, {}, {} });
    modeSeg.setBounds (34, 120, 200, 30);
    lenSeg.setBounds (300, 120, 230, 30);
    snapSeg.setBounds (540, 120, 190, 30);
    curve.setBounds (34, 158, 696, 230);
    hintLabel.setBounds (34, 390, 696, 18);
    shapeLabelArea = { 36, 420, 70, 30 };
    shapeSeg.setBounds (106, 420, 250, 30);
    applyAllBtn.setBounds (366, 422, 124, 26);
    deselBtn.setBounds (496, 422, 84, 26);
    selInfo.setBounds (584, 422, 146, 26);

    auto place = [this] (const char* id, int x, int y, int w = 170, int h = 52)
    {
        knobById[id]->setBounds (x, y, w, h);
    };

    // Wobble
    const int mode = (int) proc.apvts.getRawParameterValue (ID::mode)->load();
    cards.push_back ({ { 760, 108, 380, 172 }, K (mode == 0 ? "Wobble  ·  Random" : "Wobble  ·  Draw"), K ("음정이 흔들리는 방식") });
    place (ID::rAmount, 776, 152); place (ID::rSpeed, 958, 152);
    place (ID::rSmooth, 776, 214); place (ID::rMix, 958, 214);
    place (ID::dAmount, 776, 152); place (ID::dGlide, 958, 152);
    place (ID::dMix, 776, 214);

    // Chaos
    cards.push_back ({ { 760, 290, 380, 178 }, "Chaos", K ("불규칙함 조절") });
    place (ID::chaos, 776, 334); place (ID::spike, 958, 334);
    chaosHelpArea = { 778, 398, 350, 60 };

    // Pitch
    cards.push_back ({ { 20, 482, 300, 258 }, "Pitch", K ("음정 전체를 올리거나 내리기") });
    place (ID::transpose, 34, 526, 200);
    quickLabelArea = { 36, 584, 200, 18 };
    int qx = 34;
    for (auto* b : quickBtns)
    {
        const int w = b->getButtonText().length() > 3 ? 82 : 42;
        b->setBounds (qx, 604, w, 26);
        qx += w + 5;
    }
    dirLabelArea = { 36, 642, 260, 18 };
    dirSeg.setBounds (34, 662, 272, 30);

    // Random Delay
    cards.push_back ({ { 332, 482, 250, 258 }, "Random Delay", "delay random time wet / speed" });
    place (ID::dlyWet, 346, 530, 200);
    place (ID::dlySpeed, 346, 596, 200);
    place (ID::dlyTime, 346, 662, 200);

    // Split Shaper
    cards.push_back ({ { 594, 482, 546, 258 }, "Split Shaper", K ("synth 1 (high) · synth 2 (bass) 각각 따로 일그러뜨리기") });
    place (ID::xover, 610, 526); place (ID::crush, 800, 526);

    const int subY = 590, subW = 258;
    for (int col = 0; col < 2; ++col)
    {
        const int sx = 610 + col * (subW + 6);
        auto& meter = col == 0 ? loMeter : hiMeter;
        meter = { sx + 64, subY + 10, subW - 76, 6 };
        const std::array<const char*, 4> ids = col == 0
            ? std::array<const char*, 4> { ID::loVol, ID::loShape, ID::loRamt, ID::loRspd }
            : std::array<const char*, 4> { ID::hiVol, ID::hiShape, ID::hiRamt, ID::hiRspd };
        for (int k = 0; k < 4; ++k)
            place (ids[(size_t) k], sx + 8 + (k % 2) * 124, subY + 28 + (k / 2) * 58, 122, 50);
    }
}
