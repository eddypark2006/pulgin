#pragma once

#include "PluginProcessor.h"
#include "CurveEditor.h"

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
    Knob (juce::AudioProcessorValueTreeState&, const juce::String& paramId, const juce::String& name);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    juce::Slider slider;
    juce::String name, unit;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

//==============================================================================
class SegBar : public juce::Component
{
public:
    explicit SegBar (const juce::StringArray& labels);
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
class PitchDriftEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PitchDriftEditor (PitchDriftProcessor&);
    ~PitchDriftEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void syncFromParams();
    void updatePresetInfo();
    void updateSelectionInfo();
    Knob& addKnob (const char* id, const char* name);
    void styleChip (juce::TextButton&);

    struct Card { juce::Rectangle<int> r; juce::String title, sub; };

    PitchDriftProcessor& proc;
    PinkLookAndFeel lnf;

    juce::ComboBox presetBox;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" };
    juce::Label descLabel, hintLabel, selInfo;

    SegBar modeSeg, lenSeg, snapSeg, shapeSeg, dirSeg;
    juce::TextButton applyAllBtn, deselBtn;
    CurveEditor curve;

    juce::OwnedArray<Knob> knobs;
    std::map<juce::String, Knob*> knobById;
    juce::OwnedArray<juce::TextButton> quickBtns;

    std::vector<Card> cards;
    juce::Rectangle<int> loMeter, hiMeter;
    juce::Rectangle<int> shapeLabelArea, quickLabelArea, dirLabelArea, chaosHelpArea;

    int lastPresetCounter = -1;
    int lastMode = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PitchDriftEditor)
};
