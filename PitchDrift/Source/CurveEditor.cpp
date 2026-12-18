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
void CurveEditor::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.setColour (Colours::canvas);
    g.fillRoundedRectangle (bounds, 12.0f);

    const auto pr = plot();
    const float L = lengthBeats();
    const bool R = shownMode == 0;

    // 그리드 (16분음표 / 박 / 마디) - 너무 촘촘하면 생략
    const float px16 = xFor (0.25f) - xFor (0.0f);
    for (int i = 0; i <= (int) (L * 4); ++i)
    {
        const bool isBar = i % 16 == 0, isBeat = i % 4 == 0;
        if (! isBar && ! isBeat && px16 < 4.0f) continue;
        if (! isBar && isBeat && px16 * 4.0f < 5.0f) continue;
        const float x = std::round (xFor (i / 4.0f)) + 0.5f;
        g.setColour (i % 16 == 0 ? juce::Colour (0xfff4a9c8) : i % 4 == 0 ? Colours::pinkGrid2 : juce::Colour (0xffffe8f1));
        g.drawVerticalLine ((int) x, pr.getY(), pr.getBottom());
    }

    g.setFont (uiFont (11.0f));
    // 키 고정 칸 (5도·4도)
    if (! R && lockMode() != 0)
    {
        for (auto v : PD::lockSteps (lockMode()))
        {
            if (std::abs (v) > 24.0f || std::fmod (std::abs (v), 12.0f) < 0.01f) continue;
            const float y = std::round (yFor (v)) + 0.5f;
            juce::Path ln, dashed;
            ln.startNewSubPath (pr.getX(), y);
            ln.lineTo (pr.getRight(), y);
            const float dash[] = { 3.0f, 3.0f };
            juce::PathStrokeType (1.0f).createDashedStroke (dashed, ln, dash, 2);
            g.setColour (juce::Colour (0xffffc2da));
            g.fillPath (dashed);
            g.setColour (juce::Colour (0xfff0a5c4));
            g.drawText ((v > 0 ? "+" : "") + juce::String ((int) v), juce::Rectangle<float> (pr.getRight() - 26, y - 13, 24, 12), juce::Justification::centredRight);
        }
    }
    struct Ln { float v; const char* label; };
    const std::vector<Ln> lines = R ? std::vector<Ln> { { -1, "" }, { -0.5f, "" }, { 0, "0" }, { 0.5f, "50%" }, { 1, "100%" } }
                                    : std::vector<Ln> { { -24, "-24" }, { -12, "-12" }, { 0, "0" }, { 12, "+12" }, { 24, "+24" } };
    for (auto& l : lines)
    {
        const float y = std::round (yFor (l.v));
        g.setColour (juce::exactlyEqual (l.v, 0.0f) ? juce::Colour (0xfff4a9c8) : (! R && lockMode() != 0) ? juce::Colour (0xfff9b8d2) : Colours::pinkGrid);
        g.drawHorizontalLine ((int) y, pr.getX(), pr.getRight());
        g.setColour (Colours::pinkLabel);
        g.drawText (l.label, juce::Rectangle<float> (2, y - 7, 30, 14), juce::Justification::centredLeft);
    }

    g.setColour (Colours::pinkMuted);
    const float barPx = xFor (4.0f) - xFor (0.0f);
    for (int m = 0; m < (int) (L / 4); ++m)
        if (barPx > 40.0f || m % 4 == 0)
            g.drawText (juce::String (m + 1) + (isEnglish() ? "" : tr ("bar")), juce::Rectangle<float> (xFor (m * 4.0f) + 4, pr.getBottom() + 2, 60, 16), juce::Justification::centredLeft);

    if (pts.size() < 2) return;

    // 선택 구간 강조
    if (selected >= 0 && selected < (int) pts.size() - 1)
    {
        const float x0 = xFor (pts[(size_t) selected].x), x1 = xFor (pts[(size_t) selected + 1].x);
        g.setColour (Colours::pink.withAlpha (0.08f));
        g.fillRect (x0, pr.getY(), x1 - x0, pr.getHeight());
    }

    const float amt = R ? 1.0f : proc.apvts.getRawParameterValue (ID::dAmount)->load() / 100.0f;
    auto curveY = [&] (float beat) { return yFor (PD::evaluate (pts, beat) * amt); };

    auto segmentPath = [&] (float b0, float b1, float sign)
    {
        juce::Path path;
        const float x0 = xFor (b0), x1 = xFor (b1);
        bool first = true;
        for (float x = x0; ; x += 1.5f)
        {
            const float xx = juce::jmin (x, x1);
            const float beat = beatFor (xx) - (xx >= x1 ? 1.0e-4f : 0.0f);
            const float y = yFor (sign * PD::evaluate (pts, beat) * amt);
            if (first) path.startNewSubPath (xx, y); else path.lineTo (xx, y);
            first = false;
            if (xx >= x1) break;
        }
        return path;
    };

    // 채우기
    {
        juce::Path fill;
        if (R)
        {
            fill = segmentPath (0.0f, L, 1.0f);
            for (float x = pr.getRight(); x >= pr.getX(); x -= 1.5f)
                fill.lineTo (x, yFor (-PD::evaluate (pts, beatFor (x))));
            fill.closeSubPath();
        }
        else
        {
            fill.startNewSubPath (pr.getX(), yFor (0));
            for (float x = pr.getX(); x <= pr.getRight(); x += 1.5f)
                fill.lineTo (x, curveY (beatFor (x)));
            fill.lineTo (pr.getRight(), yFor (0));
            fill.closeSubPath();
        }
        g.setColour (Colours::pink.withAlpha (R ? 0.12f : 0.13f));
        g.fillPath (fill);
    }

    if (R)
    {
        juce::Path mirror = segmentPath (0.0f, L, -1.0f), dashed;
        const float dash[] = { 4.0f, 4.0f };
        juce::PathStrokeType (1.5f).createDashedStroke (dashed, mirror, dash, 2);
        g.setColour (juce::Colour (0xffffb3d1));
        g.fillPath (dashed);

        // 실제 흔들린 기록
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
        g.setColour (Colours::pinkDark);
        g.strokePath (tr, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved));
    }

    // 구간별 선
    g.setFont (uiFont (10.0f));
    for (int i = 0; i + 1 < (int) pts.size(); ++i)
    {
        const bool sel = i == selected;
        g.setColour (sel ? Colours::pinkDark : Colours::pink);
        g.strokePath (segmentPath (pts[(size_t) i].x, pts[(size_t) i + 1].x, 1.0f),
                      juce::PathStrokeType (sel ? 3.5f : 2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const float x0 = xFor (pts[(size_t) i].x), x1 = xFor (pts[(size_t) i + 1].x);
        if (x1 - x0 > 40)
        {
            g.setColour (sel ? Colours::pinkDark : Colours::pinkLabel);
            g.drawText (shapeName (pts[(size_t) i].shape), juce::Rectangle<float> (x0, pr.getY() + 22, x1 - x0, 14), juce::Justification::centred);
        }
    }

    // 점
    for (int i = 0; i < (int) pts.size(); ++i)
    {
        const bool hot = i == dragging || i == selected;
        const float r = hot ? 7.0f : (pts.size() > 40 ? 3.5f : 5.5f);
        const juce::Point<float> c (xFor (pts[(size_t) i].x), pointY (pts[(size_t) i]));
        g.setColour (i == selected ? Colours::pink : juce::Colours::white);
        g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
        g.setColour (hot ? Colours::pinkDark : Colours::pinkDeep);
        g.drawEllipse (c.x - r, c.y - r, r * 2, r * 2, 2.5f);
    }

    // 재생 위치
    const float px = xFor (proc.uiBeat.load());
    g.setColour (Colours::pinkDark.withAlpha (0.45f));
    g.drawLine (px, pr.getY(), px, pr.getBottom(), 1.5f);

    // 값 표시 말풍선
    juce::String txt;
    if (dragging >= 0 && moved && dragging < (int) pts.size())
    {
        const auto& p = pts[(size_t) dragging];
        const juce::String where = isEnglish()
            ? "bar " + juce::String ((int) (p.x / 4) + 1) + " beat " + juce::String (std::fmod (p.x, 4.0f) + 1.0f, 2)
            : juce::String ((int) (p.x / 4) + 1) + tr ("bar") + " " + juce::String (std::fmod (p.x, 4.0f) + 1.0f, 2) + tr ("beat");
        txt = R ? tr ("depth") + " " + juce::String (juce::roundToInt (p.y * 100)) + "% / " + where
                : (p.y >= 0 ? "+" : "") + juce::String ((int) p.y) + " st / " + where;
    }
    else
    {
        float total = proc.uiSemis.load();
        if (std::abs (total) < 0.005f) total = 0.0f;
        txt = (total >= 0 ? "+" : "") + juce::String (total, 2) + " st";
        const int tp = (int) proc.apvts.getRawParameterValue (ID::transpose)->load();
        if (tp != 0) txt << "  (Transpose " << tp << ")";
    }
    g.setFont (uiFont (13.0f, true));
    const float tw = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), txt) + 18.0f;
    const juce::Rectangle<float> bubble (pr.getRight() - tw, pr.getY() + 2, tw, 22);
    g.setColour (Colours::pink);
    g.fillRoundedRectangle (bubble, 11.0f);
    g.setColour (juce::Colours::white);
    g.drawText (txt, bubble, juce::Justification::centred);

    g.setFont (uiFont (12.0f, true));
    g.setColour (Colours::pinkMuted);
    g.drawText (R ? "Random" : "Draw", juce::Rectangle<float> (pr.getX() + 6, pr.getY() + 4, 80, 16), juce::Justification::centredLeft);
}
