#include "CurveEditor.h"

namespace PD
{
    juce::Font uiFont (float size, bool bold)
    {
       #if JUCE_MAC
        juce::FontOptions o ("Apple SD Gothic Neo", size, bold ? juce::Font::bold : juce::Font::plain);
       #elif JUCE_LINUX
        juce::FontOptions o ("NanumGothic", size, bold ? juce::Font::bold : juce::Font::plain);
       #else
        juce::FontOptions o ("Malgun Gothic", size, bold ? juce::Font::bold : juce::Font::plain);
       #endif
        return juce::Font (o);
    }

    juce::Font logoFont (float size)
    {
       #if JUCE_MAC
        return juce::Font (juce::FontOptions ("Arial Rounded MT Bold", size, juce::Font::plain));
       #else
        return uiFont (size, true);
       #endif
    }
}

using namespace PD;

static juce::String shapeName (int s)
{
    return tr (s == Smooth ? "smooth" : s == Linear ? "linear" : "step");
}

CurveEditor::CurveEditor (PitchDriftProcessor& p) : proc (p)
{
    setRepaintsOnMouseActivity (false);
    refreshFromModel();
    startTimerHz (60);
}

int CurveEditor::mode() const { return (int) proc.apvts.getRawParameterValue (ID::mode)->load(); }
float CurveEditor::lengthBeats() const { return PD::lengthBeats ((int) proc.apvts.getRawParameterValue (ID::length)->load()); }
float CurveEditor::snapUnit() const { return PD::snapBeats ((int) proc.apvts.getRawParameterValue (ID::snap)->load()); }
int CurveEditor::lockMode() const { return (int) proc.apvts.getRawParameterValue (ID::keyLock)->load(); }

void CurveEditor::refreshFromModel()
{
    shownMode = mode();
    shownVersion = proc.points.version();
    pts = proc.points.get (shownMode);
    if (selected >= (int) pts.size() - 1) selected = -1;
}

void CurveEditor::commit()
{
    proc.points.set (shownMode, pts);
    shownVersion = proc.points.version();
    if (onEdited) onEdited();
}

void CurveEditor::timerCallback()
{
    if (dragging < 0 && (mode() != shownMode || proc.points.version() != shownVersion))
    {
        const bool modeChanged = mode() != shownMode;
        refreshFromModel();
        if (modeChanged)
        {
            selected = -1;
            std::fill (trace.begin(), trace.end(), std::numeric_limits<float>::quiet_NaN());
            if (onSelectionChanged) onSelectionChanged();
        }
    }

    // 실제 흔들림 기록 (Random 모드)
    if (! trace.empty() && shownMode == 0)
    {
        const auto pr = plot();
        const int ix = juce::roundToInt (xFor (proc.uiBeat.load()) - pr.getX());
        const int w = (int) trace.size();
        if (ix >= 0 && ix < w && ix != lastTraceX)
        {
            for (int j = ix; j < juce::jmin (w, ix + 14); ++j)
                trace[(size_t) j] = std::numeric_limits<float>::quiet_NaN();
            trace[(size_t) ix] = proc.uiRandNorm.load();
            lastTraceX = ix;
        }
    }
    repaint();
}

void CurveEditor::resized()
{
    trace.assign ((size_t) juce::jmax (1, (int) plot().getWidth()), std::numeric_limits<float>::quiet_NaN());
}

juce::Rectangle<float> CurveEditor::plot() const
{
    return getLocalBounds().toFloat().withTrimmedLeft (34.0f).withTrimmedRight (12.0f).withTrimmedTop (14.0f).withTrimmedBottom (20.0f);
}

float CurveEditor::xFor (float beat) const
{
    const auto pr = plot();
    return pr.getX() + pr.getWidth() * beat / lengthBeats();
}

float CurveEditor::beatFor (float x) const
{
    const auto pr = plot();
    return (x - pr.getX()) / pr.getWidth() * lengthBeats();
}

float CurveEditor::yFor (float v) const
{
    const auto pr = plot();
    const float mid = pr.getCentreY(), half = pr.getHeight() * 0.5f;
    return shownMode == 0 ? mid - v * half : mid - v / 24.0f * half;
}

float CurveEditor::valueFor (float y) const
{
    const auto pr = plot();
    const float mid = pr.getCentreY(), half = pr.getHeight() * 0.5f;
    if (shownMode == 0)
        return std::round (juce::jlimit (0.0f, 1.0f, std::abs (mid - y) / half) * 100.0f) / 100.0f;
    const float v = (float) juce::roundToInt (juce::jlimit (-24.0f, 24.0f, (mid - y) / half * 24.0f));
    return juce::jlimit (-24.0f, 24.0f, PD::quantizeLock (v, lockMode()));
}

float CurveEditor::pointY (const Point& p) const
{
    if (shownMode == 0) return yFor (p.y);
    const float amt = proc.apvts.getRawParameterValue (ID::dAmount)->load() / 100.0f;
    return yFor (p.y * amt);
}

int CurveEditor::findPoint (juce::Point<float> pos) const
{
    int best = -1;
    float bestD = 11.0f;
    for (int i = 0; i < (int) pts.size(); ++i)
    {
        const float d = pos.getDistanceFrom ({ xFor (pts[(size_t) i].x), pointY (pts[(size_t) i]) });
        if (d < bestD) { bestD = d; best = i; }
    }
    return best;
}

//==============================================================================
void CurveEditor::mouseDown (const juce::MouseEvent& e)
{
    moved = false;
    int i = findPoint (e.position);

    if (e.mods.isPopupMenu())
    {
        if (i > 0 && i < (int) pts.size() - 1)
        {
            pts.erase (pts.begin() + i);
            selected = -1;
            commit();
            if (onSelectionChanged) onSelectionChanged();
        }
        return;
    }

    if (i < 0)
    {
        const float L = lengthBeats();
        float b = juce::jlimit (0.0f, L, beatFor (e.position.x));
        if (const float u = snapUnit(); u > 0.0f) b = std::round (b / u) * u;
        if (b <= 0.0f || b >= L || (int) pts.size() >= PD::maxPoints) return;

        auto it = std::find_if (pts.begin(), pts.end(), [b] (const Point& p) { return p.x > b; });
        const int k = (int) std::distance (pts.begin(), it);
        const int inherit = k > 0 ? pts[(size_t) k - 1].shape : defaultShape;
        pts.insert (it, { b, valueFor (e.position.y), inherit });
        i = k;
        moved = true;
        commit();
    }

    dragging = i;
    selected = i < (int) pts.size() - 1 ? i : -1;
    if (onSelectionChanged) onSelectionChanged();
}

void CurveEditor::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging < 0 || dragging >= (int) pts.size()) return;
    if (e.getDistanceFromDragStart() < 2 && ! moved) return;
    moved = true;

    auto& p = pts[(size_t) dragging];
    p.y = valueFor (e.position.y);

    if (dragging > 0 && dragging < (int) pts.size() - 1)
    {
        float b = beatFor (e.position.x);
        if (const float u = snapUnit(); u > 0.0f) b = std::round (b / u) * u;
        p.x = juce::jlimit (pts[(size_t) dragging - 1].x, pts[(size_t) dragging + 1].x, b);
    }
    commit();
}

void CurveEditor::mouseUp (const juce::MouseEvent&)
{
    dragging = -1;
}

void CurveEditor::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int i = findPoint (e.position);
    if (i > 0 && i < (int) pts.size() - 1)
    {
        pts.erase (pts.begin() + i);
        selected = -1;
        dragging = -1;
        commit();
        if (onSelectionChanged) onSelectionChanged();
    }
}

int CurveEditor::getSelectedShape() const
{
    if (selected >= 0 && selected < (int) pts.size() - 1) return pts[(size_t) selected].shape;
    return defaultShape;
}

void CurveEditor::setSelectedShape (int shape)
{
    defaultShape = shape;
    if (selected >= 0 && selected < (int) pts.size() - 1)
    {
        pts[(size_t) selected].shape = shape;
        commit();
    }
}

void CurveEditor::applyShapeToAll (int shape)
{
    defaultShape = shape;
    for (auto& p : pts) p.shape = shape;
    commit();
}

void CurveEditor::clearSelection()
{
    selected = -1;
    if (onSelectionChanged) onSelectionChanged();
}

//==============================================================================
static const char* const bunnyRows[] = { "..BB...BB..", ".BWB...BWB.", ".BPB...BPB.", ".BWB...BWB.", ".BWWBBBWWB.", "BWWWWWWWWWB", "BWKWWWWWKWB", "BWWWWPWWWWB", "BWPWWWWWPWB", ".BWWWWWWWB.", "..BWB.BWB.." };

void drawBunny (juce::Graphics& g, float x, float y, float sc)
{
    for (int j = 0; j < 11; ++j)
        for (int i = 0; i < 11; ++i)
        {
            const char c = bunnyRows[j][i];
            if (c == '.') continue;
            g.setColour (c == 'W' ? juce::Colours::white : c == 'P' ? juce::Colour (0xffff9cc6) : juce::Colour (0xff6e1238));
            g.fillRect (std::round (x + i * sc), std::round (y + j * sc), sc, sc);
        }
}

void CurveEditor::paint (juce::Graphics& g)
{
    const auto& th = PD::theme();
    const bool retro = th.retro;
    const auto bounds = getLocalBounds().toFloat();
    g.setColour (th.plot);
    if (retro) g.fillRect (bounds); else g.fillRoundedRectangle (bounds, 12.0f);

    const auto pr = plot();
    const float L = lengthBeats();
    const bool R = shownMode == 0;

    const float px16 = xFor (0.25f) - xFor (0.0f);
    for (int i = 0; i <= (int) (L * 4); ++i)
    {
        const bool isBar = i % 16 == 0, isBeat = i % 4 == 0;
        if (! isBar && ! isBeat && px16 < 4.0f) continue;
        if (! isBar && isBeat && px16 * 4.0f < 5.0f) continue;
        const float x = std::round (xFor (i / 4.0f));
        g.setColour (isBar ? th.grid3 : isBeat ? th.grid2 : th.grid1);
        g.fillRect (x, pr.getY(), isBar && retro ? 2.0f : 1.0f, pr.getHeight());
    }

    g.setFont (retro ? PD::fontPixel (7.0f) : PD::fontNum (11.0f));
    if (! R && lockMode() == 2)
        for (auto v : PD::lockSteps (2))
        {
            if (std::abs (v) > 24.0f || std::fmod (std::abs (v), 12.0f) < 0.01f) continue;
            const float y = std::round (yFor (v));
            g.setColour (th.grid2);
            for (float x = pr.getX(); x < pr.getRight(); x += 6.0f) g.fillRect (x, y, 3.0f, 1.0f);
        }
    struct Ln { float v; const char* label; };
    const std::vector<Ln> lines = R ? std::vector<Ln> { { -1, "" }, { -0.5f, "" }, { 0, "0" }, { 0.5f, "50%" }, { 1, "100%" } }
                                    : std::vector<Ln> { { -24, "-24" }, { -12, "-12" }, { 0, "0" }, { 12, "+12" }, { 24, "+24" } };
    for (auto& l : lines)
    {
        const float y = std::round (yFor (l.v));
        const bool zero = juce::exactlyEqual (l.v, 0.0f);
        g.setColour (zero ? th.grid3 : th.grid2);
        g.fillRect (pr.getX(), y, pr.getWidth(), zero && retro ? 2.0f : 1.0f);
        g.setColour (th.retro ? th.sub : juce::Colour (0xff62626b));
        g.drawText (l.label, juce::Rectangle<float> (2, y - 7, 32, 14), juce::Justification::centredLeft);
    }
    const float barPx = xFor (4.0f) - xFor (0.0f);
    for (int m = 0; m < (int) (L / 4); ++m)
        if (barPx > 40.0f || m % 4 == 0)
            g.drawText (juce::String (m + 1), juce::Rectangle<float> (xFor (m * 4.0f) + 4, pr.getBottom() + 3, 40, 14), juce::Justification::centredLeft);

    if (pts.size() < 2) return;

    if (selected >= 0 && selected < (int) pts.size() - 1)
    {
        const float x0 = xFor (pts[(size_t) selected].x), x1 = xFor (pts[(size_t) selected + 1].x);
        g.setColour (th.accent.withAlpha (0.07f));
        g.fillRect (x0, pr.getY(), x1 - x0, pr.getHeight());
    }

    const float amt = R ? 1.0f : proc.apvts.getRawParameterValue (ID::dAmount)->load() / 100.0f;
    const int lock = lockMode();
    auto valueAt = [&] (float beat, float sign)
    {
        float v = sign * PD::evaluate (pts, beat) * amt;
        if (! R && PD::shapeAt (pts, beat) == Step) v = PD::quantizeLock (v, lock);
        return v;
    };

    // 채우기 + 선
    juce::Path line, fill;
    fill.startNewSubPath (pr.getX(), yFor (0));
    for (float x = pr.getX(); x <= pr.getRight(); x += 1.0f)
    {
        const float y = yFor (valueAt (beatFor (x), 1.0f));
        if (x <= pr.getX()) line.startNewSubPath (x, y); else line.lineTo (x, y);
        fill.lineTo (x, y);
    }
    if (R)
        for (float x = pr.getRight(); x >= pr.getX(); x -= 1.0f) fill.lineTo (x, yFor (valueAt (beatFor (x), -1.0f)));
    else fill.lineTo (pr.getRight(), yFor (0));
    fill.closeSubPath();
    g.setColour (th.accent.withAlpha (retro ? 0.12f : 0.14f));
    g.fillPath (fill);

    if (R)
    {
        juce::Path tr;
        bool pen = false;
        for (int j = 0; j < (int) trace.size(); ++j)
        {
            const float v = trace[(size_t) j];
            if (std::isnan (v)) { pen = false; continue; }
            const float y = juce::jlimit (pr.getY() - 6, pr.getBottom() + 6, yFor (juce::jlimit (-1.12f, 1.12f, v)));
            if (pen) tr.lineTo (pr.getX() + j, y); else tr.startNewSubPath (pr.getX() + j, y);
            pen = true;
        }
        g.setColour (th.deep);
        g.strokePath (tr, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved));
    }

    if (retro)
    {
        g.setColour (th.accent);
        float py = yFor (valueAt (beatFor (pr.getX()), 1.0f));
        for (float x = pr.getX(); x <= pr.getRight(); x += 1.0f)
        {
            const float y = yFor (valueAt (beatFor (x), 1.0f));
            g.fillRect (std::round (x) - 1.0f, std::round (juce::jmin (y, py)) - 1.0f, 3.0f, juce::jmax (3.0f, std::abs (y - py) + 2.0f));
            py = y;
        }
    }
    else
    {
        g.setColour (th.accent.withAlpha (0.25f));
        g.strokePath (line, juce::PathStrokeType (7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (th.accent);
        g.strokePath (line, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // 옥타브가 바뀌는 곳의 점프 궤적
    if (! R)
        for (size_t i = 0; i + 1 < pts.size(); ++i)
        {
            if (pts[i].shape != Step || pts[i + 1].x >= L - 1.0e-3f) continue;
            const float ya = PD::quantizeLock (pts[i].y * amt, lock), yb = PD::quantizeLock (pts[i + 1].y * amt, lock);
            if (std::abs (ya - yb) < 0.5f) continue;
            const float xm = xFor (pts[i + 1].x), x0 = xm - 14, x1 = xm + 14, y0 = yFor (ya), y1 = yFor (yb), pk = juce::jmin (y0, y1) - 22;
            g.setColour (retro ? th.sub : juce::Colour (0xff5a5a64));
            for (int k = 1; k < 12; k += 2)
            {
                const float f = k / 12.0f, x = x0 + (x1 - x0) * f, y = (1 - f) * (1 - f) * y0 + 2 * (1 - f) * f * pk + f * f * y1;
                const float sz = retro ? 4.0f : 2.5f;
                g.fillRect (std::round (x - sz * 0.5f), std::round (y - sz * 0.5f), sz, sz);
            }
        }

    // 점
    for (int i = 0; i < (int) pts.size(); ++i)
    {
        const bool hot = i == dragging || i == selected;
        const juce::Point<float> c (xFor (pts[(size_t) i].x), pointY (pts[(size_t) i]));
        if (retro)
        {
            const float r = hot ? 7.0f : (pts.size() > 40 ? 4.0f : 6.0f);
            g.setColour (i == selected ? th.berry : juce::Colours::white);
            g.fillRect (c.x - r, c.y - r, r * 2, r * 2);
            g.setColour (th.accent);
            g.drawRect (c.x - r, c.y - r, r * 2, r * 2, 3.0f);
        }
        else
        {
            const float r = hot ? 7.0f : (pts.size() > 40 ? 3.5f : 5.5f);
            g.setColour (i == selected ? juce::Colours::white : th.plot);
            g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
            g.setColour (th.accent);
            g.drawEllipse (c.x - r, c.y - r, r * 2, r * 2, 2.0f);
        }
    }

    // 재생 위치 + 토끼 / 빛나는 점
    const float beatNow = proc.uiBeat.load();
    const float px = xFor (beatNow);
    g.setColour (retro ? th.soft : juce::Colour (0xff34343d));
    g.fillRect (std::round (px), pr.getY(), retro ? 2.0f : 1.0f, pr.getHeight());
    {
        const float semis = juce::jlimit (-24.0f, 24.0f, proc.uiSemis.load());
        const float step = std::fmod (beatNow * 4.0f, 1.0f);
        const float lift = proc.uiPlaying.load() ? std::sin (juce::MathConstants<float>::pi * step) * (retro ? 10.0f : 6.0f) : 0.0f;
        const float y = yFor (R ? 0.0f : semis);
        if (retro) drawBunny (g, px - 16.5f, y - 35.0f - lift, 3.0f);
        else
        {
            juce::ColourGradient glow (th.accent.withAlpha (0.9f), px, y - lift, th.accent.withAlpha (0.0f), px + 14, y - lift, true);
            g.setGradientFill (glow);
            g.fillEllipse (px - 14, y - lift - 14, 28, 28);
            g.setColour (juce::Colours::white);
            g.fillEllipse (px - 3.5f, y - lift - 3.5f, 7, 7);
        }
    }

    juce::String txt;
    if (dragging >= 0 && moved && dragging < (int) pts.size())
    {
        const auto& p = pts[(size_t) dragging];
        txt = R ? juce::String (juce::roundToInt (p.y * 100)) + "%" : (p.y >= 0 ? "+" : "") + juce::String ((int) p.y) + " st";
    }
    else
    {
        float total = proc.uiSemis.load();
        if (std::abs (total) < 0.005f) total = 0.0f;
        txt = (total >= 0 ? "+" : "") + juce::String (total, 2) + " st";
    }
    g.setFont (retro ? PD::fontPixel (8.0f) : PD::fontNum (13.0f));
    const float tw = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), txt) + 18.0f;
    const juce::Rectangle<float> bubble (pr.getRight() - tw, pr.getY() + 2, tw, 22);
    g.setColour (th.accent);
    if (retro) g.fillRect (bubble); else g.fillRoundedRectangle (bubble, 11.0f);
    g.setColour (th.onInk);
    g.drawText (txt, bubble, juce::Justification::centred);
}
