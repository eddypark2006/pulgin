#pragma once

#include "PluginProcessor.h"
#include "CurveEditor.h"
#include "I18n.h"

//==============================================================================
class PinkLookAndFeel : public juce::LookAndFeel_V4
{
public:
    PinkLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return PD::uiFont (15.0f, true); }
    juce::Font getPopupMenuFont() override { return PD::uiFont (15.0f); }
    juce::Font getLabelFont (juce::Label& l) override { return l.getFont(); }
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
};

//==============================================================================
class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState&, const juce::String& paramId, const juce::String& name, bool vertical);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    juce::Slider slider;
    juce::String name, unit;
    bool vertical = false;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

//==============================================================================
class SegBar : public juce::Component
{
public:
    explicit SegBar (int count);
    void setLabels (const juce::StringArray& labels);
    void paint (juce::Graphics&) override;
    void resized() override;
    void setSelected (int index, bool notify = false);
    int getSelected() const noexcept { return selected; }
    std::function<void (int)> onChange;

private:
    juce::OwnedArray<juce::TextButton> buttons;
    int selected = 0;
};

//==============================================================================
class GrainView : public juce::Component
{
public:
    explicit GrainView (PitchDriftProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
private:
    PitchDriftProcessor& proc;
};

class ScopeView : public juce::Component
{
public:
    explicit ScopeView (PitchDriftProcessor& p) : proc (p) {}
    void pull();
    void paint (juce::Graphics&) override;
private:
    PitchDriftProcessor& proc;
    std::array<float, 2048> ring {};
    int writePos = 0;
    int idleFrames = 1000;
    std::vector<float> tmp = std::vector<float> (8192);
};

//==============================================================================
class MainPanel : public juce::Component, private juce::Timer
{
public:
    static constexpr int baseW = 1280, baseH = 900;

    explicit MainPanel (PitchDriftProcessor&);
    ~MainPanel() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void syncFromParams();
    void applyLanguage();
    void updatePresetInfo();
    void updateSelectionInfo();
    void showToolMessage (const juce::String&);
    Knob& addKnob (const char* id, const char* name, bool vertical);
    void styleChip (juce::TextButton&);
    void layoutBottomVisible (bool visible);

    struct Card { juce::Rectangle<int> r; juce::String title, sub; };

    PitchDriftProcessor& proc;

    SegBar langSeg { 2 };
    juce::ComboBox presetBox;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" };
    juce::Label descLabel, hintLabel, selInfo, infoLabel;

    SegBar modeSeg { 2 }, lockSeg { 3 }, lenSeg { 5 }, snapSeg { 4 }, shapeSeg { 3 }, dirSeg { 3 };
    SegBar satSeg { 3 }, clipSeg { 3 }, quantSeg { 4 };
    juce::TextButton dupBtn, shiftLBtn, shiftRBtn, bigBtn, applyAllBtn, deselBtn;
    CurveEditor curve;
    GrainView grainView;
    ScopeView scopeView;

    juce::OwnedArray<Knob> knobs;
    std::map<juce::String, Knob*> knobById;
    juce::OwnedArray<juce::TextButton> quickBtns;

    std::vector<Card> cards;
    juce::Rectangle<int> masterMeter, loMeter, hiMeter;
    juce::Rectangle<int> lockLabelArea, shapeLabelArea, quickLabelArea, dirLabelArea, chaosLabelArea, bassLabelArea, highLabelArea;

    bool bigView = false;
    int lastPresetCounter = -1, lastMode = -1;
    float meterVal = 0.0f;
    int clipHold = 0, toolMsgFrames = 0;
    juce::String toolMsg;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainPanel)
};

//==============================================================================
class PitchDriftEditor : public juce::AudioProcessorEditor
{
public:
    explicit PitchDriftEditor (PitchDriftProcessor&);
    ~PitchDriftEditor() override;
    void resized() override;

private:
    PinkLookAndFeel lnf;
    std::unique_ptr<MainPanel> panel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PitchDriftEditor)
};
