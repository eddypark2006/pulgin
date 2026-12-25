#pragma once

#include "PluginProcessor.h"
#include "I18n.h"
#include "Theme.h"

namespace PD
{
    namespace Colours
    {
        inline const juce::Colour pink      { 0xffff5c9d };
        inline const juce::Colour pinkDeep  { 0xffe8407f };
        inline const juce::Colour pinkDark  { 0xffb8285f };
        inline const juce::Colour pinkSoft  { 0xffff8fbb };
        inline const juce::Colour pinkLine  { 0xfff9c9dc };
        inline const juce::Colour pinkGrid  { 0xffffe0ec };
        inline const juce::Colour pinkGrid2 { 0xfffbd0e2 };
        inline const juce::Colour pinkMuted { 0xffc96b92 };
        inline const juce::Colour pinkLabel { 0xffe8a5c0 };
        inline const juce::Colour canvas    { 0xfffff4f8 };
        inline const juce::Colour card      { 0xfffff7fa };
        inline const juce::Colour segBg     { 0xfffff0f6 };
        inline const juce::Colour outer     { 0xfffde7f0 };
    }

    juce::Font uiFont (float size, bool bold = false);
    inline juce::String K (const char* utf8) { return juce::String::fromUTF8 (utf8); }
    juce::Font logoFont (float size);
}

//==============================================================================
// 마디 위에 점을 찍어 곡선을 그리는 편집기
class CurveEditor : public juce::Component, private juce::Timer
{
public:
    explicit CurveEditor (PitchDriftProcessor&);

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

    int getSelected() const noexcept { return selected; }
    int getSelectedShape() const;
    void setSelectedShape (int shape);   // 선택한 구간 모양 변경 (선택 없으면 새 점 기본값만)
    void applyShapeToAll (int shape);
    void clearSelection();

    std::function<void()> onSelectionChanged;
    std::function<void()> onEdited;

private:
    void timerCallback() override;
    void refreshFromModel();
    void commit();

    int mode() const;
    float lengthBeats() const;
    float snapUnit() const;
    int lockMode() const;

    juce::Rectangle<float> plot() const;
    float xFor (float beat) const;
    float beatFor (float x) const;
    float yFor (float v) const;     // 모드에 따른 값 -> 화면 y
    float valueFor (float y) const; // 화면 y -> 모드에 따른 값
    float pointY (const PD::Point&) const;
    int findPoint (juce::Point<float>) const;

    PitchDriftProcessor& proc;
    PD::PointList pts;
    int shownMode = -1;
    uint32_t shownVersion = 0;

    int selected = -1, dragging = -1;
    bool moved = false;
    int defaultShape = PD::Step;

    std::vector<float> trace;
    int lastTraceX = -1;
};
