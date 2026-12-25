#pragma once

#include "PluginProcessor.h"
#include "CurveEditor.h"
#include "Widgets.h"
#include "I18n.h"

//==============================================================================
// 맨 위: 로우폴리 3D 장면 (레트로) / 미니멀 라인 (모던)
class HeaderScene : public juce::Component
{
public:
    explicit HeaderScene (PitchDriftProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void tick();
    std::function<void()> onHop;

private:
    struct Block { float a, b; int v; };
    std::vector<Block> levelBlocks() const;
    PitchDriftProcessor& proc;
    juce::Image img { juce::Image::RGB, 640, 85, true };
    int frame = 0, bunSt = 0, bunFrom = 0;
    float bunT = 1.0f;
    std::vector<std::array<float, 3>> stars;
};

//==============================================================================
class Page : public juce::Component
{
public:
    explicit Page (PitchDriftProcessor& p) : proc (p) {}
    virtual void tick() {}
    virtual juce::String title() const = 0;
    virtual juce::String sub() const = 0;
    virtual const char* stageParam() const { return nullptr; }
    void paint (juce::Graphics&) override;

protected:
    PD::Knob& k (const char* id, const char* label);
    PD::Seg& s (const char* id, const juce::StringArray& labels);
    void flow (std::initializer_list<juce::Component*>, juce::Rectangle<int> area, int w = 78, int h = 94);
    void addBox (juce::Rectangle<int> r, const juce::String& t) { boxes.push_back ({ r, t }); }
    juce::Rectangle<int> boxContent (int i) const { return boxes[(size_t) i].first.reduced (12).withTrimmedTop (16); }

    PitchDriftProcessor& proc;
    juce::OwnedArray<PD::Knob> knobs;
    juce::OwnedArray<PD::Seg> segs;
    std::vector<std::pair<juce::Rectangle<int>, juce::String>> boxes;
};

//==============================================================================
class PresetPanel : public juce::Component
{
public:
    explicit PresetPanel (PitchDriftProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    std::vector<std::pair<juce::Rectangle<float>, int>> hits;
    PitchDriftProcessor& proc;
};

//==============================================================================
class MainPanel : public juce::Component, private juce::Timer
{
public:
    static constexpr int baseW = 1280, baseH = 1048;

    explicit MainPanel (PitchDriftProcessor&);
    ~MainPanel() override;

    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    std::function<void()> onRebuild;   // 언어/테마 바뀜
    static inline int lastTab = 1;
    static inline bool debugShowPresets = false;   // 테스트 스냅샷용

private:
    void timerCallback() override;
    void showTab (int);
    void toast (const juce::String& big, const juce::String& small);
    void tool (const juce::String&);
    void updatePresetText();

    PitchDriftProcessor& proc;
    HeaderScene scene;
    PD::Seg langSeg, themeSeg;
    PD::Chip prevBtn, nextBtn, nameBtn;
    juce::String presetDesc;

    CurveEditor curve;
    PD::Seg modeSeg, lockSeg, lenSeg, snapSeg, shapeSeg;
    juce::OwnedArray<PD::Chip> tools;
    PD::Chip applyAll;

    std::unique_ptr<PD::Knob> mixKnob, outKnob;
    juce::OwnedArray<PD::Chip> chain;
    juce::OwnedArray<PD::Chip> tabBtns;
    juce::OwnedArray<Page> pages;
    juce::OwnedArray<PD::Chip> stageChips;
    juce::StringArray chainNames;
    PresetPanel presetPanel;

    juce::Rectangle<int> curveCard, masterCard, chainCard, tabCard, hudArea, gaugeArea, powerArea;
    int tab = 1, lastPresetCounter = -1, toastFrames = 0, hopFrames = 0;
    juce::String toastBig, toastSmall, info;
    float level = 0.0f;
    bool bigView = false;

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
    void rebuild();
    PitchDriftProcessor& proc;
    std::unique_ptr<MainPanel> panel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PitchDriftEditor)
};
