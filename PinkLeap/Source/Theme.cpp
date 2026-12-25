#include "Theme.h"
#include "BinaryData.h"

namespace PD
{
    static std::atomic<bool> retroFlag { true };

    static Theme makeRetro()
    {
        Theme t;
        t.retro = true;
        t.backdrop = juce::Colour (0xff22104a); t.panel = juce::Colours::white; t.edge = juce::Colour (0xffff4f97);
        t.shadow = juce::Colour (0xff12062b); t.ink = juce::Colour (0xffb8195c); t.sub = juce::Colour (0xffff9cc6);
        t.accent = juce::Colour (0xffff4f97); t.deep = juce::Colour (0xffb8195c); t.berry = juce::Colour (0xff6e1238);
        t.soft = juce::Colour (0xffffd8ea); t.softer = juce::Colour (0xfffff3f8); t.lcdBg = juce::Colour (0xfffff0f6);
        t.lcdInk = juce::Colour (0xffb8195c); t.plot = juce::Colours::white; t.grid1 = juce::Colour (0xfffff3f8);
        t.grid2 = juce::Colour (0xffffd8ea); t.grid3 = juce::Colour (0xffff9cc6); t.dark = juce::Colour (0xff1d0b3a);
        t.knobOff = juce::Colour (0xffffd8ea); t.segBg = juce::Colour (0xfffff3f8); t.btnBg = juce::Colours::white;
        t.btnEdge = juce::Colour (0xffff9cc6); t.btnInk = juce::Colour (0xffff4f97); t.onInk = juce::Colours::white;
        return t;
    }

    static Theme makeModern()
    {
        Theme t;
        t.retro = false;
        t.backdrop = juce::Colour (0xff09090b); t.panel = juce::Colour (0xff131317); t.edge = juce::Colour (0xff232329);
        t.shadow = juce::Colour (0xff000000); t.ink = juce::Colour (0xfff2f2f5); t.sub = juce::Colour (0xff80808a);
        t.accent = juce::Colour (0xffff4f97); t.deep = juce::Colour (0xffff4f97); t.berry = juce::Colour (0xfff2f2f5);
        t.soft = juce::Colour (0xff26262d); t.softer = juce::Colour (0xff0e0e11); t.lcdBg = juce::Colours::transparentBlack;
        t.lcdInk = juce::Colour (0xfff2f2f5); t.plot = juce::Colour (0xff0e0e11); t.grid1 = juce::Colour (0xff141418);
        t.grid2 = juce::Colour (0xff1e1e24); t.grid3 = juce::Colour (0xff2c2c34); t.dark = juce::Colour (0xff0e0e11);
        t.knobOff = juce::Colour (0xff26262d); t.segBg = juce::Colour (0xff1c1c21); t.btnBg = juce::Colour (0xff18181c);
        t.btnEdge = juce::Colour (0xff2a2a31); t.btnInk = juce::Colour (0xffd6d6dc); t.onInk = juce::Colour (0xff0b0b0d);
        return t;
    }

    const Theme& theme()
    {
        static const Theme r = makeRetro(), m = makeModern();
        return retroFlag.load() ? r : m;
    }
    void setRetro (bool r) { retroFlag.store (r); }
    bool isRetro() { return retroFlag.load(); }

    static juce::Typeface::Ptr tf (const void* data, size_t size)
    {
        return juce::Typeface::createSystemTypefaceFor (data, size);
    }

    juce::Font fontPixel (float size)
    {
        static auto t = tf (BinaryData::PressStart2P_ttf, BinaryData::PressStart2P_ttfSize);
        return juce::Font (juce::FontOptions (t).withHeight (size));
    }

    juce::Font fontUi (float size, bool bold)
    {
        if (isRetro())
        {
            static auto t = tf (BinaryData::Galmuri11sub_ttf, BinaryData::Galmuri11sub_ttfSize);
            return juce::Font (juce::FontOptions (t).withHeight (size * 1.08f));
        }
       #if JUCE_MAC
        return juce::Font (juce::FontOptions ("Apple SD Gothic Neo", size, bold ? juce::Font::bold : juce::Font::plain));
       #elif JUCE_LINUX
        return juce::Font (juce::FontOptions ("NanumGothic", size, bold ? juce::Font::bold : juce::Font::plain));
       #else
        return juce::Font (juce::FontOptions ("Malgun Gothic", size, bold ? juce::Font::bold : juce::Font::plain));
       #endif
    }

    juce::Font fontNum (float size)
    {
        if (isRetro()) return fontPixel (size * 0.72f);
        static auto t = tf (BinaryData::SpaceGroteskMedium_ttf, BinaryData::SpaceGroteskMedium_ttfSize);
        return juce::Font (juce::FontOptions (t).withHeight (size));
    }

    juce::Font fontLogo (float size)
    {
        static auto t = tf (BinaryData::UnboundedSemiBold_ttf, BinaryData::UnboundedSemiBold_ttfSize);
        return juce::Font (juce::FontOptions (t).withHeight (size));
    }

    void drawBackdrop (juce::Graphics& g, juce::Rectangle<int> r)
    {
        const auto& t = theme();
        g.setColour (t.backdrop);
        g.fillRect (r);
        if (t.retro)
        {
            g.setColour (juce::Colour (0x29ff78c8));
            for (int y = r.getY(); y < r.getBottom(); y += 6)
                for (int x = r.getX() + ((y / 6) % 2) * 3; x < r.getRight(); x += 6)
                    g.fillRect (x, y, 1, 1);
        }
    }

    void drawPanel (juce::Graphics& g, juce::Rectangle<float> r, bool inner)
    {
        const auto& t = theme();
        if (t.retro)
        {
            if (inner) { g.setColour (t.softer); g.fillRect (r); return; }
            const float b = 3.0f;
            g.setColour (t.shadow);
            g.fillRect (r.translated (6, 9).reduced (b, 0)); g.fillRect (r.translated (9, 6).reduced (0, b));
            g.setColour (t.panel);
            g.fillRect (r);
            g.setColour (t.edge);
            g.fillRect (r.getX(), r.getY() - b, r.getWidth(), b);
            g.fillRect (r.getX(), r.getBottom(), r.getWidth(), b);
            g.fillRect (r.getX() - b, r.getY(), b, r.getHeight());
            g.fillRect (r.getRight(), r.getY(), b, r.getHeight());
            return;
        }
        if (inner) { g.setColour (t.softer); g.fillRoundedRectangle (r, 14.0f); return; }
        g.setColour (t.panel);
        g.fillRoundedRectangle (r, 18.0f);
        g.setColour (t.edge);
        g.drawRoundedRectangle (r.reduced (0.5f), 18.0f, 1.0f);
    }

    void drawKnobGraphic (juce::Graphics& g, juce::Rectangle<float> area, float f, bool bipolar)
    {
        const auto& t = theme();
        const float s = juce::jmin (area.getWidth(), area.getHeight());
        const auto c = area.getCentre();
        const float sc = s / 56.0f;
        f = juce::jlimit (0.0f, 1.0f, f);
        if (t.retro)
        {
            const int n = 13, lit = juce::roundToInt (f * (n - 1));
            const int mid = (n - 1) / 2;
            for (int i = 0; i < n; ++i)
            {
                const float a = juce::degreesToRadians (-135.0f + 270.0f * (float) i / (float) (n - 1));
                const float x = c.x + std::sin (a) * 20.0f * sc, y = c.y - std::cos (a) * 20.0f * sc;
                const bool on = bipolar ? (lit >= mid ? (i >= mid && i <= lit) : (i <= mid && i >= lit)) : i <= lit;
                juce::Path p;
                p.addRectangle (-3.0f * sc, -3.0f * sc, 6.0f * sc, 6.0f * sc);
                p.applyTransform (juce::AffineTransform::rotation (a).translated (x, y));
                g.setColour (on ? t.accent : t.knobOff);
                g.fillPath (p);
            }
            g.setColour (juce::Colours::white);
            g.fillRect (c.x - 6 * sc, c.y - 6 * sc, 12 * sc, 12 * sc);
            g.setColour (t.sub);
            g.drawRect (c.x - 6 * sc, c.y - 6 * sc, 12 * sc, 12 * sc, 2.0f * sc);
            const float a = juce::degreesToRadians (-135.0f + 270.0f * f);
            g.setColour (t.deep);
            g.fillRect (c.x + std::sin (a) * 9 * sc - 2 * sc, c.y - std::cos (a) * 9 * sc - 2 * sc, 4 * sc, 4 * sc);
            return;
        }
        const float R = 21.0f * sc, A0 = -0.75f * juce::MathConstants<float>::pi, A1 = 0.75f * juce::MathConstants<float>::pi;
        const float av = A0 + (A1 - A0) * f;
        juce::Path track; track.addCentredArc (c.x, c.y, R, R, 0.0f, A0, A1, true);
        g.setColour (juce::Colour (0xff26262d));
        g.strokePath (track, juce::PathStrokeType (4.0f * sc, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        const float from = bipolar ? 0.0f : A0;
        if (std::abs (av - from) > 0.01f)
        {
            juce::Path val; val.addCentredArc (c.x, c.y, R, R, 0.0f, juce::jmin (from, av), juce::jmax (from, av), true);
            g.setColour (t.accent);
            g.strokePath (val, juce::PathStrokeType (4.0f * sc, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        g.setColour (juce::Colour (0xff1c1c21));
        g.fillEllipse (c.x - 13 * sc, c.y - 13 * sc, 26 * sc, 26 * sc);
        g.setColour (t.ink);
        g.drawLine (c.x, c.y, c.x + std::sin (av) * 9 * sc, c.y - std::cos (av) * 9 * sc, 2.2f * sc);
    }

    void drawButtonShape (juce::Graphics& g, juce::Rectangle<float> r, bool on, bool hover)
    {
        const auto& t = theme();
        if (t.retro)
        {
            g.setColour (on ? t.accent : (hover ? t.softer : t.btnBg));
            g.fillRect (r);
            if (! on) { g.setColour (t.btnEdge); g.drawRect (r, 2.0f); }
            return;
        }
        g.setColour (on ? t.accent : (hover ? juce::Colour (0xff202026) : t.btnBg));
        g.fillRoundedRectangle (r, 10.0f);
        if (! on) { g.setColour (t.btnEdge); g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f); }
    }

    void drawPixelStar (juce::Graphics& g, juce::Rectangle<float> r, bool on)
    {
        const auto& t = theme();
        juce::Path p;
        p.addStar (r.getCentre(), 5, r.getWidth() * 0.22f, r.getWidth() * 0.5f, 0.0f);
        g.setColour (on ? t.accent : (t.retro ? juce::Colour (0xff3b1a6e) : juce::Colour (0xff232329)));
        g.fillPath (p);
        g.setColour (on ? (t.retro ? juce::Colours::white : t.accent) : (t.retro ? juce::Colour (0xff5a2385) : juce::Colour (0xff2c2c34)));
        g.strokePath (p, juce::PathStrokeType (1.2f));
    }
}
