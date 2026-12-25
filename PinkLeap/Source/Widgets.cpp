#include "Widgets.h"

namespace PD
{
    juce::RangedAudioParameter* paramOf (juce::AudioProcessorValueTreeState& s, const char* id) { return s.getParameter (id); }

    //==========================================================================
    Knob::Knob (juce::RangedAudioParameter* p, const juce::String& l) : param (p), label (l)
    {
        range = p->getNormalisableRange();
        def = range.convertFrom0to1 (p->getDefaultValue());
        value = p->convertFrom0to1 (p->getValue());
        att = std::make_unique<juce::ParameterAttachment> (*p, [this] (float v) { value = v; repaint(); }, nullptr);
        att->sendInitialUpdate();
        setWantsKeyboardFocus (true);
        setTitle (l);
    }

    Knob::Knob (const juce::String& l, juce::NormalisableRange<float> r, float d,
                std::function<float()> get, std::function<void (float)> set, std::function<juce::String (float)> fmt)
        : range (r), def (d), getter (std::move (get)), setter (std::move (set)), formatter (std::move (fmt)), label (l)
    {
        value = getter();
        setWantsKeyboardFocus (true);
        setTitle (l);
    }

    void Knob::refresh()
    {
        if (getter) { const float v = getter(); if (! juce::exactlyEqual (v, value)) { value = v; repaint(); } }
    }

    float Knob::norm() const { return range.convertTo0to1 (juce::jlimit (range.start, range.end, value)); }

    void Knob::setNorm (float n, bool gesture)
    {
        const float v = range.convertFrom0to1 (juce::jlimit (0.0f, 1.0f, n));
        const float snapped = range.snapToLegalValue (v);
        if (param != nullptr)
        {
            if (gesture) att->setValueAsPartOfGesture (snapped);
            else att->setValueAsCompleteGesture (snapped);
        }
        else if (setter) { value = snapped; setter (snapped); repaint(); }
    }

    juce::String Knob::valueText() const
    {
        if (param != nullptr)
        {
            auto t = param->getCurrentValueAsText();
            const auto lab = param->getLabel();
            if (lab.isNotEmpty()) t << " " << lab;
            return t;
        }
        return formatter ? formatter (value) : juce::String (value, 1);
    }

    void Knob::paint (juce::Graphics& g)
    {
        const auto& t = theme();
        auto b = getLocalBounds().toFloat();
        const float ks = big ? juce::jmin (b.getWidth(), b.getHeight() - 34.0f) : juce::jmin (56.0f, b.getHeight() - 34.0f);
        const auto kr = juce::Rectangle<float> (ks, ks).withCentre ({ b.getCentreX(), b.getY() + ks * 0.5f + 2.0f });
        drawKnobGraphic (g, kr, norm(), range.start < 0.0f && range.end > 0.0f);
        if (hasKeyboardFocus (false)) { g.setColour (t.accent.withAlpha (0.4f)); g.drawRect (kr.expanded (2), 1.0f); }

        auto rest = b.withTop (kr.getBottom() + 1);
        g.setColour (t.retro ? t.accent : t.sub);
        g.setFont (fontUi (big ? 13.0f : 11.5f));
        g.drawText (label, rest.removeFromTop (15), juce::Justification::centred, true);
        const auto vt = valueText().toUpperCase();
        auto vr = rest.removeFromTop (16).withSizeKeepingCentre (juce::jmin (b.getWidth() - 4, 70.0f), 15.0f);
        if (t.retro)
        {
            g.setColour (t.lcdBg); g.fillRect (vr);
            g.setColour (t.soft); g.drawRect (vr, 1.5f);
        }
        g.setColour (t.lcdInk);
        g.setFont (t.retro ? fontPixel (7.5f) : fontNum (12.0f));
        g.drawText (vt, vr, juce::Justification::centred, true);
    }

    void Knob::mouseDown (const juce::MouseEvent&)
    {
        dragStartNorm = norm();
        if (param != nullptr) att->beginGesture();
        grabKeyboardFocus();
    }

    void Knob::mouseDrag (const juce::MouseEvent& e)
    {
        const float sens = e.mods.isShiftDown() ? 900.0f : 180.0f;
        setNorm (dragStartNorm - (float) e.getDistanceFromDragStartY() / sens, true);
    }

    void Knob::mouseUp (const juce::MouseEvent&) { if (param != nullptr) att->endGesture(); }

    void Knob::mouseDoubleClick (const juce::MouseEvent&) { setNorm (range.convertTo0to1 (def), false); }

    void Knob::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
    {
        setNorm (norm() + (w.deltaY > 0 ? 1.0f : -1.0f) * 0.02f, false);
    }

    bool Knob::keyPressed (const juce::KeyPress& k)
    {
        if (k == juce::KeyPress::upKey || k == juce::KeyPress::rightKey) { setNorm (norm() + 0.02f, false); return true; }
        if (k == juce::KeyPress::downKey || k == juce::KeyPress::leftKey) { setNorm (norm() - 0.02f, false); return true; }
        return false;
    }

    //==========================================================================
    Seg::Seg (juce::RangedAudioParameter* p) : param (p)
    {
        if (p != nullptr)
        {
            att = std::make_unique<juce::ParameterAttachment> (*p, [this] (float v) { selected = juce::roundToInt (v); repaint(); }, nullptr);
            att->sendInitialUpdate();
        }
    }

    std::vector<juce::Rectangle<float>> Seg::items() const
    {
        std::vector<juce::Rectangle<float>> r;
        const auto f = fontUi (textSize);
        float total = 0;
        std::vector<float> w;
        for (auto& l : labels) { w.push_back (juce::GlyphArrangement::getStringWidth (f, l) + 18.0f); total += w.back(); }
        const float scale = total > 0 ? juce::jmin (1.0f, ((float) getWidth() - 6.0f) / total) : 1.0f;
        float x = 3.0f;
        for (auto ww : w) { r.push_back ({ x, 3.0f, ww * scale, (float) getHeight() - 6.0f }); x += ww * scale; }
        return r;
    }

    int Seg::preferredWidth() const
    {
        const auto f = fontUi (textSize);
        float total = 6;
        for (auto& l : labels) total += juce::GlyphArrangement::getStringWidth (f, l) + 18.0f;
        return (int) std::ceil (total);
    }

    void Seg::paint (juce::Graphics& g)
    {
        const auto& t = theme();
        const auto b = getLocalBounds().toFloat();
        if (t.retro)
        {
            g.setColour (t.segBg); g.fillRect (b);
            g.setColour (t.soft); g.drawRect (b, 2.0f);
        }
        else { g.setColour (t.segBg); g.fillRoundedRectangle (b, b.getHeight() * 0.5f); }
        const auto it = items();
        g.setFont (fontUi (textSize));
        for (int i = 0; i < (int) it.size() && i < labels.size(); ++i)
        {
            const bool on = i == selected;
            if (on)
            {
                g.setColour (t.accent);
                if (t.retro) g.fillRect (it[(size_t) i]);
                else g.fillRoundedRectangle (it[(size_t) i], it[(size_t) i].getHeight() * 0.5f);
            }
            g.setColour (on ? t.onInk : (t.retro ? t.accent : juce::Colour (0xff9a9aa4)));
            g.drawText (labels[i], it[(size_t) i], juce::Justification::centred, true);
        }
    }

    void Seg::mouseDown (const juce::MouseEvent& e)
    {
        const auto it = items();
        for (int i = 0; i < (int) it.size(); ++i)
            if (it[(size_t) i].contains (e.position))
            {
                selected = i;
                if (param != nullptr) att->setValueAsCompleteGesture ((float) i);
                if (onChange) onChange (i);
                repaint();
                return;
            }
    }

    //==========================================================================
    Chip::Chip (juce::RangedAudioParameter* p, const juce::String& txt) : param (p), text (txt)
    {
        if (p != nullptr)
        {
            att = std::make_unique<juce::ParameterAttachment> (*p, [this] (float v) { on = v > 0.5f; repaint(); }, nullptr);
            att->sendInitialUpdate();
        }
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    void Chip::paint (juce::Graphics& g)
    {
        const auto& t = theme();
        const auto b = getLocalBounds().toFloat().reduced (1.0f);
        const bool lit = toggle && on;
        drawButtonShape (g, b, lit, hover);
        g.setColour (lit ? t.onInk : t.btnInk);
        g.setFont (fontUi (textSize));
        g.drawText (text, b, juce::Justification::centred, true);
    }

    void Chip::mouseDown (const juce::MouseEvent&)
    {
        if (toggle)
        {
            on = ! on;
            if (param != nullptr) att->setValueAsCompleteGesture (on ? 1.0f : 0.0f);
        }
        if (onClick) onClick();
        repaint();
    }
}
