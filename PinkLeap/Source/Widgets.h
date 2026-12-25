#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Theme.h"
#include "I18n.h"

namespace PD
{
    //==========================================================================
    class Knob : public juce::Component
    {
    public:
        Knob (juce::RangedAudioParameter* param, const juce::String& label);
        Knob (const juce::String& label, juce::NormalisableRange<float> range, float def,
              std::function<float()> get, std::function<void (float)> set, std::function<juce::String (float)> fmt);

        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseDoubleClick (const juce::MouseEvent&) override;
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
        bool keyPressed (const juce::KeyPress&) override;

        void setLabel (const juce::String& l) { label = l; repaint(); }
        void refresh();      // 수동 모드: 값 다시 읽기
        bool big = false;

    private:
        float norm() const;
        void setNorm (float n, bool gesture);
        juce::String valueText() const;

        juce::RangedAudioParameter* param = nullptr;
        std::unique_ptr<juce::ParameterAttachment> att;
        juce::NormalisableRange<float> range;
        float def = 0.0f, value = 0.0f, dragStartNorm = 0.0f;
        std::function<float()> getter;
        std::function<void (float)> setter;
        std::function<juce::String (float)> formatter;
        juce::String label;
    };

    //==========================================================================
    class Seg : public juce::Component
    {
    public:
        explicit Seg (juce::RangedAudioParameter* choiceParam = nullptr);
        void setLabels (const juce::StringArray& l) { labels = l; repaint(); }
        void setSelected (int i) { selected = i; repaint(); }
        int getSelected() const { return selected; }
        int preferredWidth() const;
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        std::function<void (int)> onChange;
        float textSize = 13.0f;

    private:
        std::vector<juce::Rectangle<float>> items() const;
        juce::RangedAudioParameter* param = nullptr;
        std::unique_ptr<juce::ParameterAttachment> att;
        juce::StringArray labels;
        int selected = 0;
    };

    //==========================================================================
    class Chip : public juce::Component
    {
    public:
        explicit Chip (juce::RangedAudioParameter* boolParam = nullptr, const juce::String& text = {});
        void setText (const juce::String& t) { text = t; repaint(); }
        void setOn (bool b) { on = b; repaint(); }
        bool isOn() const { return on; }
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
        void mouseExit (const juce::MouseEvent&) override { hover = false; repaint(); }
        std::function<void()> onClick;
        bool toggle = true;          // false 면 누르는 버튼
        float textSize = 13.0f;

    private:
        juce::RangedAudioParameter* param = nullptr;
        std::unique_ptr<juce::ParameterAttachment> att;
        juce::String text;
        bool on = false, hover = false;
    };

    juce::RangedAudioParameter* paramOf (juce::AudioProcessorValueTreeState&, const char* id);
}
