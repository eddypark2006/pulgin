#include "PluginEditor.h"
#include "Presets.h"

using namespace PD;

namespace
{
    juce::StringArray L2 (std::initializer_list<std::pair<const char*, const char*>> items)
    {
        juce::StringArray a;
        for (auto& [ko, en] : items) a.add (T (ko, en));
        return a;
    }

    juce::Font titleFont (float size) { return isRetro() ? fontPixel (size * 0.78f) : fontNum (size); }

    void drawInnerBox (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title)
    {
        const auto& t = theme();
        drawPanel (g, r.toFloat(), true);
        g.setColour (t.retro ? t.accent : t.sub);
        g.setFont (fontUi (12.0f, true));
        g.drawText (title, r.reduced (12, 6).withHeight (14), juce::Justification::centredLeft, true);
    }

    float now() { return (float) juce::Time::getMillisecondCounterHiRes() * 0.001f; }
}

//==============================================================================
// Header scene
std::vector<HeaderScene::Block> HeaderScene::levelBlocks() const
{
    std::vector<Block> out;
    const int mode = (int) proc.getParam (ID::mode);
    const float L = lengthBeats ((int) proc.getParam (ID::length));
    const auto pts = proc.points.get (1);
    const float amt = proc.getParam (ID::dAmount) / 100.0f;
    const int lock = (int) proc.getParam (ID::keyLock);
    const int tp = (int) proc.getParam (ID::transpose);
    const int steps = juce::jmin (64, (int) (L * 4));
    for (int i = 0; i < steps; ++i)
    {
        const float beat = ((float) i + 0.5f) / (float) steps * L;
        float v = 0.0f;
        if (mode == 1)
        {
            v = evaluate (pts, beat) * amt;
            if (shapeAt (pts, beat) == Step) v = quantizeLock (v, lock);
        }
        const int iv = juce::roundToInt (v) + tp;
        const bool beatEdge = i % 4 == 0;
        if (! out.empty() && out.back().v == iv && ! beatEdge) out.back().b = (float) (i + 1) / (float) steps;
        else out.push_back ({ (float) i / (float) steps, (float) (i + 1) / (float) steps, iv });
    }
    return out;
}

void HeaderScene::tick()
{
    ++frame;
    const int st = juce::roundToInt (juce::jlimit (-12.0f, 24.0f, proc.uiSemis.load()));
    if (st != bunSt)
    {
        bunFrom = bunSt; bunSt = st; bunT = 0.0f;
        if (onHop) onHop();
    }
    bunT = juce::jmin (1.0f, bunT + 0.1f);
    repaint();
}

void HeaderScene::paint (juce::Graphics& g)
{
    const auto& t = theme();
    const auto bounds = getLocalBounds().toFloat();
    const float L = lengthBeats ((int) proc.getParam (ID::length));
    const float playX = proc.uiBeat.load() / L;
    const auto blocks = levelBlocks();

    if (! t.retro)
    {
        g.fillAll (juce::Colour (0xff09090b));
        juce::ColourGradient gl (juce::Colour (0x4dff4f97), bounds.getWidth() * 0.8f, bounds.getBottom(),
                                 juce::Colour (0x00ff4f97), bounds.getWidth() * 0.8f - 600.0f, bounds.getBottom(), true);
        g.setGradientFill (gl);
        g.fillRect (bounds);
        auto yv = [&] (int v) { return bounds.getBottom() - 20.0f - (float) (juce::jlimit (-12, 24, v) + 12) / 36.0f * 52.0f; };
        juce::Path p;
        for (size_t i = 0; i < blocks.size(); ++i)
        {
            const float x0 = blocks[i].a * bounds.getWidth(), x1 = blocks[i].b * bounds.getWidth(), y = yv (blocks[i].v);
            if (i == 0) p.startNewSubPath (x0, y); else p.lineTo (x0, y);
            p.lineTo (x1, y);
        }
        g.setColour (t.accent.withAlpha (0.25f));
        g.strokePath (p, juce::PathStrokeType (5.0f));
        g.setColour (t.accent);
        g.strokePath (p, juce::PathStrokeType (1.6f));
        const float x = playX * bounds.getWidth(), y = yv (juce::roundToInt (proc.uiSemis.load()));
        g.setColour (t.accent.withAlpha (0.35f)); g.fillEllipse (x - 9, y - 9, 18, 18);
        g.setColour (juce::Colours::white); g.fillEllipse (x - 3.5f, y - 3.5f, 7, 7);
        g.setColour (juce::Colour (0xff1c1c21)); g.fillRect (0.0f, bounds.getBottom() - 1, bounds.getWidth(), 1.0f);
        return;
    }

    // --- 레트로: 640x85 이미지에 그린 뒤 픽셀 그대로 확대 ---
    const float SW = 640, SH = 85;
    juce::Graphics ig (img);
    const juce::uint32 bands[] = { 0xff12062b, 0xff1c0a3e, 0xff2a1052, 0xff3d1768, 0xff5a2385, 0xff8a3aa6, 0xffc24fa8, 0xffff7ab8 };
    const int bandY[] = { 0, 9, 18, 26, 33, 39, 44, 47 };
    for (int i = 0; i < 8; ++i)
    {
        ig.setColour (juce::Colour (bands[i]));
        ig.fillRect (0, bandY[i], 640, 85 - bandY[i]);
        if (i > 0) { ig.setColour (juce::Colour (bands[i - 1])); for (int x = bandY[i] % 2; x < 640; x += 2) ig.fillRect (x, bandY[i], 1, 1); }
    }
    if (stars.empty()) { juce::Random r (3); for (int i = 0; i < 50; ++i) stars.push_back ({ (float) r.nextInt (640), (float) r.nextInt (40), r.nextFloat() }); }
    for (auto& s : stars)
        if (std::sin ((float) frame * 0.05f + s[2] * 20.0f) > -0.6f) { ig.setColour (s[2] > 0.8f ? t.soft : juce::Colours::white); ig.fillRect ((int) s[0], (int) s[1], 1, 1); }

    const float PA = 0.18f, CA = std::cos (PA), SA = std::sin (PA), FOC = 200.0f;
    auto P3 = [&] (float x, float y, float z) { const float cy = y - 2, cz = z + 7, y2 = cy * CA + cz * SA, z2 = -cy * SA + cz * CA;
                                                return juce::Point<float> (std::round (SW / 2 + x * FOC / z2), std::round (80 - y2 * FOC / z2)); };
    auto poly = [&] (std::initializer_list<juce::Point<float>> pts, juce::Colour c)
    {
        juce::Path p; bool first = true;
        for (auto q : pts) { if (first) p.startNewSubPath (q); else p.lineTo (q); first = false; }
        p.closeSubPath();
        ig.setColour (c); ig.fillPath (p);
    };
    auto box3 = [&] (float x0, float x1, float y0, float y1, float z0, float z1, juce::Colour top, juce::Colour front, juce::Colour side)
    {
        const float cx = (x0 + x1) * 0.5f, xs = cx < 0 ? x1 : x0;
        poly ({ P3 (xs, y0, z0), P3 (xs, y0, z1), P3 (xs, y1, z1), P3 (xs, y1, z0) }, side);
        poly ({ P3 (x0, y1, z0), P3 (x1, y1, z0), P3 (x1, y1, z1), P3 (x0, y1, z1) }, top);
        poly ({ P3 (x0, y0, z0), P3 (x1, y0, z0), P3 (x1, y1, z0), P3 (x0, y1, z0) }, front);
    };
    const int hz = (int) P3 (0, 0, 8).y;
    ig.setColour (juce::Colour (0xff24104a)); ig.fillRect (0, hz, 640, 85 - hz);
    ig.setColour (t.sub); ig.fillRect (0, hz, 640, 1);
    ig.setColour (juce::Colour (0xff3b1a6e));
    for (float z = -1; z <= 8; z += 1.5f) ig.fillRect (0, (int) P3 (0, 0, z).y, 640, 1);
    for (int x = -24; x <= 24; x += 2) ig.drawLine (juce::Line<float> (P3 ((float) x, 0, -1.5f), P3 ((float) x, 0, 8)), 1.0f);

    auto hOf = [] (int st) { return 0.3f + (float) (juce::jlimit (-12, 24, st) + 12) / 36.0f * 1.5f; };
    auto wx = [] (float u) { return -14.0f + 28.0f * u; };
    const int bars = (int) (L / 4);
    std::vector<std::array<float, 3>> bl;
    for (auto& b : blocks)
    {
        const bool e0 = std::abs (b.a * bars * 4 - std::round (b.a * bars * 4)) < 1.0e-3f, e1 = std::abs (b.b * bars * 4 - std::round (b.b * bars * 4)) < 1.0e-3f;
        bl.push_back ({ wx (b.a) + (e0 ? 0.22f : 0.02f), wx (b.b) - (e1 ? 0.22f : 0.02f), (float) b.v });
    }
    std::sort (bl.begin(), bl.end(), [] (auto& p, auto& q) { return std::abs ((q[0] + q[1]) * 0.5f) < std::abs ((p[0] + p[1]) * 0.5f); });
    for (auto& b : bl)
    {
        const bool hi = b[2] >= 12;
        box3 (b[0], b[1], 0, hOf ((int) b[2]), 4.6f, 5.4f, juce::Colour (hi ? 0xffffe6f2 : 0xffffc9e1), juce::Colour (hi ? 0xffff4f97 : 0xffe8457f), juce::Colour (hi ? 0xffb8195c : 0xff9c1650));
    }
    // 토끼
    const float u = juce::jmax (0.0f, playX);
    const float bx = wx (u);
    const float beatFrac = std::fmod (u * bars * 4, 1.0f);
    const float hb = hOf (bunFrom) + (hOf (bunSt) - hOf (bunFrom)) * bunT + std::sin (juce::MathConstants<float>::pi * bunT) * (0.45f + std::abs (hOf (bunSt) - hOf (bunFrom)) * 0.3f)
                   + (proc.uiPlaying.load() ? std::abs (std::sin (juce::MathConstants<float>::pi * beatFrac)) * 0.4f : 0.0f);
    const auto sh = P3 (bx, hOf (bunSt), 5.0f);
    ig.setColour (juce::Colour (0x8012062b)); ig.fillRect (sh.x - 5, sh.y - 1, 10.0f, 2.0f);
    const float K = 1.2f, Z = 4.8f;
    box3 (bx - 0.25f * K, bx + 0.25f * K, hb, hb + 0.42f * K, Z, Z + 0.4f * K, juce::Colours::white, juce::Colour (0xfff4e8ff), juce::Colour (0xffc9b6e6));
    box3 (bx - 0.2f * K, bx + 0.2f * K, hb + 0.42f * K, hb + 0.78f * K, Z - 0.05f, Z + 0.4f * K - 0.1f, juce::Colours::white, juce::Colour (0xfffbf3ff), juce::Colour (0xffd4c2ee));
    box3 (bx - 0.17f * K, bx - 0.07f * K, hb + 0.78f * K, hb + 1.15f * K, Z + 0.05f, Z + 0.2f, juce::Colours::white, juce::Colour (0xffffc9e1), juce::Colour (0xffd4c2ee));
    box3 (bx + 0.07f * K, bx + 0.17f * K, hb + 0.78f * K, hb + 1.12f * K, Z + 0.05f, Z + 0.2f, juce::Colours::white, juce::Colour (0xffffc9e1), juce::Colour (0xffd4c2ee));
    ig.setColour (juce::Colour (0xff12062b));
    const auto e1 = P3 (bx - 0.1f * K, hb + 0.62f * K, Z - 0.05f), e2 = P3 (bx + 0.1f * K, hb + 0.62f * K, Z - 0.05f);
    ig.fillRect (e1.x, e1.y, 1.0f, 1.0f); ig.fillRect (e2.x, e2.y, 1.0f, 1.0f);
    ig.setColour (juce::Colour (0x3812062b));
    for (int y = 0; y < 85; y += 2) ig.fillRect (0, y, 640, 1);

    g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality);
    g.drawImage (img, bounds);
}

//==============================================================================
void Page::paint (juce::Graphics& g)
{
    const auto& t = theme();
    g.setColour (t.retro ? t.deep : t.ink);
    g.setFont (titleFont (14.0f));
    const auto tt = title();
    g.drawText (tt, 0, 0, 400, 22, juce::Justification::centredLeft);
    const float tw = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), tt);
    g.setColour (t.retro ? t.sub : juce::Colour (0xff76767f));
    g.setFont (fontUi (12.0f));
    g.drawText (sub(), (int) tw + 12, 0, getWidth() - (int) tw - 120, 22, juce::Justification::centredLeft, true);
    for (auto& [r, title] : boxes) drawInnerBox (g, r, title);
}

PD::Knob& Page::k (const char* id, const char* label)
{
    auto* kn = knobs.add (new PD::Knob (proc.apvts.getParameter (id), juce::String::fromUTF8 (label)));
    addAndMakeVisible (kn);
    return *kn;
}

PD::Seg& Page::s (const char* id, const juce::StringArray& labels)
{
    auto* sg = segs.add (new PD::Seg (proc.apvts.getParameter (id)));
    sg->setLabels (labels);
    addAndMakeVisible (sg);
    return *sg;
}

void Page::flow (std::initializer_list<juce::Component*> cs, juce::Rectangle<int> area, int w, int h)
{
    int x = area.getX(), y = area.getY();
    for (auto* c : cs)
    {
        if (x + w > area.getRight() + 1) { x = area.getX(); y += h; }
        c->setBounds (x, y, w, h);
        x += w + 4;
    }
}

//==============================================================================
namespace
{
    //--------------------------------------------------------------------------
    class GritScope : public juce::Component
    {
    public:
        explicit GritScope (PitchDriftProcessor& p) : proc (p) {}
        void pull()
        {
            int s1, n1, s2, n2;
            const int ready = proc.scopeFifo.getNumReady();
            proc.scopeFifo.prepareToRead (ready, s1, n1, s2, n2);
            auto push = [this] (const float* d, int n) { for (int i = 0; i < n; ++i) { ring[(size_t) wp] = d[i]; wp = (wp + 1) % (int) ring.size(); } };
            if (n1 > 0) push (proc.scopeData.data() + s1, n1);
            if (n2 > 0) push (proc.scopeData.data() + s2, n2);
            proc.scopeFifo.finishedRead (n1 + n2);
            repaint();
        }
        void paint (juce::Graphics& g) override
        {
            const auto& t = theme();
            const auto b = getLocalBounds().toFloat();
            g.setColour (t.plot);
            if (t.retro) g.fillRect (b); else g.fillRoundedRectangle (b, 10.0f);
            g.setColour (t.accent);
            const int n = (int) ring.size();
            for (int x = 0; x < (int) b.getWidth(); x += 2)
            {
                const float v = ring[(size_t) ((wp + x * n / (int) b.getWidth()) % n)];
                g.fillRect ((float) x, std::round (b.getCentreY() - v * b.getHeight() * 0.45f), 2.0f, 3.0f);
            }
        }
    private:
        PitchDriftProcessor& proc;
        std::array<float, 1024> ring {};
        int wp = 0;
    };

    class GritPage : public Page
    {
    public:
        explicit GritPage (PitchDriftProcessor& p) : Page (p), scope (p)
        {
            sat = &s (ID::tSat, L2 ({ { "테이프", "Tape" }, { "튜브", "Tube" }, { "퍼즈", "Fuzz" } }));
            clip = &s (ID::tClipMode, L2 ({ { "소프트", "Soft" }, { "하드", "Hard" }, { "폴드", "Fold" } }));
            addAndMakeVisible (scope);
            for (auto [id, l] : { std::pair { ID::tDrive, "Drive" }, { ID::tDens, "Density" }, { ID::tClip, "Clip" }, { ID::tBits, "Bits" }, { ID::tRate, "Rate" },
                                  { ID::tNoise, "Noise" }, { ID::tTone, "Tone" }, { ID::tWiden, "Widen" }, { ID::tComp, "Compress" }, { ID::tMix, "Mix" } })
                k (id, l);
        }
        juce::String title() const override { return "GRIT"; }
        juce::String sub() const override { return T ("포화 · 클립 · 비트 · 샘플레이트로 지글지글 거친 질감", "Saturation, clipping, bits and rate for crunchy texture"); }
        const char* stageParam() const override { return ID::onGrit; }
        void tick() override { scope.pull(); }
        void resized() override
        {
            boxes.clear();
            auto r = getLocalBounds().withTrimmedTop (32);
            const auto a = r.removeFromLeft (330); r.removeFromLeft (14);
            addBox (a, T ("모드", "Mode")); addBox (r, T ("노브", "Knobs"));
            auto c = boxContent (0);
            sat->setBounds (c.removeFromTop (30).withWidth (sat->preferredWidth()));
            c.removeFromTop (8);
            clip->setBounds (c.removeFromTop (30).withWidth (clip->preferredWidth()));
            c.removeFromTop (12);
            scope.setBounds (c.removeFromTop (130));
            auto kc = boxContent (1);
            int x = kc.getX(), y = kc.getY(), i = 0;
            for (auto* kn : knobs) { kn->setBounds (x, y, 84, 100); x += 88; if (++i == 5) { x = kc.getX(); y += 104; } }
        }
    private:
        GritScope scope;
        PD::Seg* sat; PD::Seg* clip;
    };

    //--------------------------------------------------------------------------
    class Radar : public juce::Component
    {
    public:
        explicit Radar (PitchDriftProcessor& p) : proc (p) {}
        void paint (juce::Graphics& g) override
        {
            const auto& t = theme();
            auto b = getLocalBounds().toFloat();
            const float d = juce::jmin (b.getWidth(), b.getHeight()) - 8, cx = b.getCentreX(), cy = b.getCentreY(), r = d * 0.5f;
            g.setColour (t.retro ? juce::Colour (0xff1d0b3a) : juce::Colour (0xff0e0e11));
            g.fillEllipse (cx - r, cy - r, d, d);
            g.setColour (t.retro ? juce::Colour (0xff5a2385) : juce::Colour (0xff26262d));
            for (float f : { 0.78f, 0.52f, 0.26f }) g.drawEllipse (cx - r * f, cy - r * f, d * f, d * f, 2.0f);
            g.fillRect (cx - 1, cy - r, 2.0f, d); g.fillRect (cx - r, cy - 1, d, 2.0f);
            const float sw = now() * 2.2f;
            g.setColour (t.accent.withAlpha (0.6f));
            g.drawLine (cx, cy, cx + std::cos (sw) * r, cy + std::sin (sw) * r, 3.0f);
            g.setColour (t.accent);
            g.drawEllipse (cx - r, cy - r, d, d, 3.0f);
            const int n = proc.uiGrainCount.load();
            for (int i = 0; i < n; ++i)
            {
                const float back = proc.uiGrains[(size_t) i * 4].load(), semis = proc.uiGrains[(size_t) i * 4 + 1].load();
                const bool rev = proc.uiGrains[(size_t) i * 4 + 2].load() > 0.5f;
                const float prog = proc.uiGrains[(size_t) i * 4 + 3].load();
                const float a = back * 4.0f + (float) i, rr = r * juce::jlimit (0.12f, 0.92f, 0.5f + semis / 50.0f);
                const float sz = 4.0f + 8.0f * std::sin (juce::MathConstants<float>::pi * prog);
                g.setColour (rev ? juce::Colours::white : t.accent);
                g.fillRect (std::round (cx + std::cos (a) * rr - sz * 0.5f), std::round (cy + std::sin (a) * rr - sz * 0.5f), sz, sz);
            }
            g.setColour (t.accent);
            g.setFont (t.retro ? fontPixel (7.0f) : fontNum (11.0f));
            g.drawText (juce::String (n) + " VOICES", b.removeFromBottom (14), juce::Justification::centredLeft);
        }
    private:
        PitchDriftProcessor& proc;
    };

    class GrainPage : public Page
    {
    public:
        explicit GrainPage (PitchDriftProcessor& p) : Page (p), radar (p)
        {
            addAndMakeVisible (radar);
            quant = &s (ID::gQuant, L2 ({ { "자유", "Free" }, { "반음", "Semi" }, { "옥타브", "Oct" }, { "5도+옥타브", "5th+oct" } }));
            speed = &s (ID::gSpeed, L2 ({ { "1x", "1x" }, { "1/2", "1/2" }, { "1/4", "1/4" }, { "정지", "Freeze" } }));
            dly = &s (ID::gDly, L2 ({ { "1/16", "1/16" }, { "1/8", "1/8" }, { "3/16", "3/16" }, { "1/4", "1/4" } }));
            for (auto [id, l] : { std::pair { ID::gMix, "Mix" }, { ID::gSize, "Size" }, { ID::gDens, "Density" }, { ID::gPitch, "Pitch" }, { ID::gSpread, "Spread" },
                                  { ID::gRev, "Reverse" }, { ID::gScat, "Scatter" }, { ID::gWidth, "Width" }, { ID::gEnv, "Envelope" }, { ID::gHum, "Humanize" } })
                k (id, l);
            fb = &k (ID::gFb, "Feedback");
            dmix = &k (ID::gDMix, "Delay mix");
        }
        juce::String title() const override { return "GRAIN"; }
        juce::String sub() const override { return T ("소리를 잘게 잘라 다시 뿌리고, 딜레이가 다시 그레인으로 들어가요", "Slices sound into grains; the delay feeds back in"); }
        const char* stageParam() const override { return ID::onGrain; }
        void tick() override { radar.repaint(); }
        void resized() override
        {
            boxes.clear();
            auto r = getLocalBounds().withTrimmedTop (32);
            const auto a = r.removeFromLeft (250); r.removeFromLeft (14);
            const auto c3 = r.removeFromRight (270); r.removeFromRight (14);
            addBox (a, T ("그레인 보기", "Grain view")); addBox (r, T ("그레인", "Grains")); addBox (c3, T ("그레인 딜레이", "Grain delay"));
            radar.setBounds (boxContent (0).withHeight (230));
            auto c = boxContent (1);
            auto row = c.removeFromTop (30);
            quant->setBounds (row.removeFromLeft (quant->preferredWidth())); row.removeFromLeft (10);
            speed->setBounds (row.removeFromLeft (speed->preferredWidth()));
            c.removeFromTop (6);
            int x = c.getX(), y = c.getY(), i = 0;
            for (int j = 0; j < 10; ++j) { knobs[j]->setBounds (x, y, 80, 96); x += 82; if (++i == 5) { x = c.getX(); y += 98; } }
            auto d = boxContent (2);
            dly->setBounds (d.removeFromTop (30).withWidth (dly->preferredWidth()));
            d.removeFromTop (8);
            fb->setBounds (d.getX(), d.getY(), 84, 100);
            dmix->setBounds (d.getX() + 90, d.getY(), 84, 100);
        }
    private:
        Radar radar;
        PD::Seg* quant; PD::Seg* speed; PD::Seg* dly;
        PD::Knob* fb; PD::Knob* dmix;
    };

    //--------------------------------------------------------------------------
    class FxPage : public Page
    {
    public:
        explicit FxPage (PitchDriftProcessor& p) : Page (p)
        {
            const auto types = L2 ({ { "비트", "Bits" }, { "코러스", "Chorus" }, { "디스토션", "Dist" }, { "필터", "Filter" }, { "페이저", "Phaser" }, { "리버브", "Reverb" }, { "딜레이", "Delay" } });
            ta = &s (ID::fxAType, types); tb = &s (ID::fxBType, types);
            ta->textSize = tb->textSize = 12.0f;
            k (ID::fxAAmt, "Amount"); k (ID::fxAMix, "Mix"); k (ID::fxBAmt, "Amount"); k (ID::fxBMix, "Mix");
            k (ID::mComp, "Comp"); k (ID::mLow, "Low cut"); k (ID::mHigh, "High cut");
        }
        juce::String title() const override { return "FX"; }
        juce::String sub() const override { return T ("슬롯 A → B → 마스터 다듬기 · 모듈 7종", "Slot A → B → master polish · 7 modules"); }
        const char* stageParam() const override { return ID::onFx; }
        void resized() override
        {
            boxes.clear();
            auto r = getLocalBounds().withTrimmedTop (32);
            const int w = (r.getWidth() - 28) / 3;
            const auto a = r.removeFromLeft (w); r.removeFromLeft (14);
            const auto b = r.removeFromLeft (w); r.removeFromLeft (14);
            addBox (a, T ("슬롯 A", "Slot A")); addBox (b, T ("슬롯 B", "Slot B")); addBox (r, T ("마스터 다듬기", "Master polish"));
            auto c = boxContent (0); ta->setBounds (c.removeFromTop (30)); c.removeFromTop (14);
            knobs[0]->setBounds (c.getX(), c.getY(), 90, 104); knobs[1]->setBounds (c.getX() + 96, c.getY(), 90, 104);
            c = boxContent (1); tb->setBounds (c.removeFromTop (30)); c.removeFromTop (14);
            knobs[2]->setBounds (c.getX(), c.getY(), 90, 104); knobs[3]->setBounds (c.getX() + 96, c.getY(), 90, 104);
            c = boxContent (2); c.removeFromTop (44);
            for (int i = 0; i < 3; ++i) knobs[4 + i]->setBounds (c.getX() + i * 96, c.getY(), 90, 104);
        }
    private:
        PD::Seg* ta; PD::Seg* tb;
    };

    //--------------------------------------------------------------------------
    class LfoEditor : public juce::Component
    {
    public:
        explicit LfoEditor (PitchDriftProcessor& p) : proc (p) {}
        void paint (juce::Graphics& g) override
        {
            const auto& t = theme();
            const auto b = getLocalBounds().toFloat();
            const auto pts = proc.lfo.get();
            g.setColour (t.plot); if (t.retro) g.fillRect (b); else g.fillRoundedRectangle (b, 10.0f);
            g.setColour (t.grid1); for (int i = 1; i < 8; ++i) g.fillRect (b.getWidth() * i / 8.0f, 0.0f, 1.0f, b.getHeight());
            g.setColour (t.grid2); g.fillRect (0.0f, b.getCentreY(), b.getWidth(), 1.0f);
            juce::Path p;
            for (int x = 0; x <= (int) b.getWidth(); ++x)
            {
                const float y = 6 + (b.getHeight() - 12) * (1 - LfoModel::eval (pts, (float) x / b.getWidth()));
                if (x == 0) p.startNewSubPath ((float) x, y); else p.lineTo ((float) x, y);
            }
            g.setColour (t.accent);
            g.strokePath (p, juce::PathStrokeType (t.retro ? 3.0f : 2.5f));
            for (auto& q : pts)
            {
                const float x = q.x * b.getWidth(), y = 6 + (b.getHeight() - 12) * (1 - q.y);
                g.setColour (t.plot); g.fillRect (x - 5, y - 5, 10.0f, 10.0f);
                g.setColour (t.accent); g.drawRect (x - 5, y - 5, 10.0f, 10.0f, 2.0f);
            }
            g.setColour (t.retro ? t.deep : t.ink);
            g.fillRect (proc.uiLfoPhase.load() * b.getWidth(), 0.0f, 2.0f, b.getHeight());
        }
        void mouseDown (const juce::MouseEvent& e) override
        {
            auto pts = proc.lfo.get();
            const auto q = toNorm (e.position);
            drag = -1;
            for (int i = 0; i < (int) pts.size(); ++i) if (std::abs (pts[(size_t) i].x - q.x) < 0.03f && std::abs (pts[(size_t) i].y - q.y) < 0.12f) drag = i;
            if (e.mods.isPopupMenu() && drag > 0 && drag < (int) pts.size() - 1) { pts.erase (pts.begin() + drag); proc.lfo.set (pts); drag = -1; repaint(); return; }
            if (drag < 0) { pts.push_back ({ q.x, q.y }); std::sort (pts.begin(), pts.end(), [] (auto& a, auto& b) { return a.x < b.x; });
                            for (int i = 0; i < (int) pts.size(); ++i) if (juce::exactlyEqual (pts[(size_t) i].x, q.x)) drag = i; proc.lfo.set (pts); }
            repaint();
        }
        void mouseDrag (const juce::MouseEvent& e) override
        {
            auto pts = proc.lfo.get();
            if (drag < 0 || drag >= (int) pts.size()) return;
            const auto q = toNorm (e.position);
            pts[(size_t) drag].y = q.y;
            if (drag > 0 && drag < (int) pts.size() - 1) pts[(size_t) drag].x = juce::jlimit (pts[(size_t) drag - 1].x + 0.01f, pts[(size_t) drag + 1].x - 0.01f, q.x);
            if (drag == 0) pts.back().y = q.y;
            proc.lfo.set (pts);
            repaint();
        }
        void mouseDoubleClick (const juce::MouseEvent& e) override
        {
            auto pts = proc.lfo.get();
            const auto q = toNorm (e.position);
            for (int i = 1; i + 1 < (int) pts.size(); ++i) if (std::abs (pts[(size_t) i].x - q.x) < 0.03f) { pts.erase (pts.begin() + i); proc.lfo.set (pts); repaint(); return; }
        }
    private:
        juce::Point<float> toNorm (juce::Point<float> p) const
        {
            return { juce::jlimit (0.0f, 1.0f, p.x / (float) getWidth()), juce::jlimit (0.0f, 1.0f, 1.0f - (p.y - 6) / ((float) getHeight() - 12)) };
        }
        PitchDriftProcessor& proc;
        int drag = -1;
    };

    class XYPad : public juce::Component
    {
    public:
        explicit XYPad (PitchDriftProcessor& p) : proc (p) {}
        void paint (juce::Graphics& g) override
        {
            const auto& t = theme();
            const auto b = getLocalBounds().toFloat();
            g.setColour (t.plot); if (t.retro) g.fillRect (b); else g.fillRoundedRectangle (b, 10.0f);
            g.setColour (t.grid1);
            for (int i = 1; i < 8; ++i) { g.fillRect (b.getWidth() * i / 8, 0.0f, 1.0f, b.getHeight()); g.fillRect (0.0f, b.getHeight() * i / 8, b.getWidth(), 1.0f); }
            const float x = proc.getParam (ID::m1) / 100.0f * b.getWidth(), y = (1.0f - proc.getParam (ID::m2) / 100.0f) * b.getHeight();
            g.setColour (t.grid2); g.fillRect (x - 1, 0.0f, 2.0f, b.getHeight()); g.fillRect (0.0f, y - 1, b.getWidth(), 2.0f);
            g.setColour (t.accent);
            if (t.retro) { g.fillRect (x - 9, y - 9, 18.0f, 18.0f); g.setColour (juce::Colours::white); g.fillRect (x - 4, y - 4, 8.0f, 8.0f); }
            else { g.setColour (t.accent.withAlpha (0.25f)); g.fillEllipse (x - 16, y - 16, 32, 32); g.setColour (t.accent); g.fillEllipse (x - 8, y - 8, 16, 16); }
        }
        void mouseDown (const juce::MouseEvent& e) override { set (e); }
        void mouseDrag (const juce::MouseEvent& e) override { set (e); }
    private:
        void set (const juce::MouseEvent& e)
        {
            proc.setParam (ID::m1, juce::jlimit (0.0f, 100.0f, e.position.x / (float) getWidth() * 100.0f));
            proc.setParam (ID::m2, juce::jlimit (0.0f, 100.0f, (1.0f - e.position.y / (float) getHeight()) * 100.0f));
            repaint();
        }
        PitchDriftProcessor& proc;
    };

    class ModPage : public Page
    {
    public:
        explicit ModPage (PitchDriftProcessor& p) : Page (p), lfoEd (p), xy (p)
        {
            addAndMakeVisible (lfoEd); addAndMakeVisible (xy);
            const auto tg = L2 ({ { "그레인Mix", "GrainMix" }, { "그레인Size", "GrainSize" }, { "그릿", "Grit" }, { "찹Mix", "ChopMix" }, { "FX A", "FX A" }, { "볼륨", "Volume" } });
            rate = &s (ID::lfoRate, L2 ({ { "1/4", "1/4" }, { "1/2", "1/2" }, { "1마디", "1 bar" }, { "2마디", "2 bars" }, { "4마디", "4 bars" } }));
            tgt = &s (ID::lfoTgt, tg); m1t = &s (ID::m1Tgt, tg); m2t = &s (ID::m2Tgt, tg);
            tgt->textSize = m1t->textSize = m2t->textSize = 11.0f;
            k (ID::lfoDepth, "Depth"); k (ID::m1, "Macro 1"); k (ID::m2, "Macro 2"); k (ID::mHum, "Humanize");
        }
        juce::String title() const override { return "MOD"; }
        juce::String sub() const override { return T ("반복 엔벨로프 · 매크로 · XY 패드 · 점을 찍어 모양 그리기 (오른쪽 클릭: 삭제)", "Looping envelope, macros and XY pad (right-click deletes a point)"); }
        void tick() override { lfoEd.repaint(); xy.repaint(); }
        void resized() override
        {
            boxes.clear();
            auto r = getLocalBounds().withTrimmedTop (32);
            const auto c3 = r.removeFromRight (380); r.removeFromRight (14);
            const auto c2 = r.removeFromRight (250); r.removeFromRight (14);
            addBox (r, T ("엔벨로프 / LFO", "Envelope / LFO")); addBox (c2, "XY"); addBox (c3, T ("매크로", "Macros"));
            auto c = boxContent (0);
            lfoEd.setBounds (c.removeFromTop (130)); c.removeFromTop (8);
            auto row = c.removeFromTop (28); rate->setBounds (row.withWidth (rate->preferredWidth())); c.removeFromTop (6);
            row = c.removeFromTop (28); tgt->setBounds (row.removeFromLeft (juce::jmin (row.getWidth() - 90, tgt->preferredWidth())));
            knobs[0]->setBounds (c.getRight() - 84, c.getY() - 40, 84, 98);
            xy.setBounds (boxContent (1).withHeight (230));
            auto m = boxContent (2);
            m1t->setBounds (m.removeFromTop (28)); m.removeFromTop (6);
            m2t->setBounds (m.removeFromTop (28)); m.removeFromTop (10);
            for (int i = 1; i < 4; ++i) knobs[i]->setBounds (m.getX() + (i - 1) * 90, m.getY(), 86, 100);
        }
    private:
        LfoEditor lfoEd;
        XYPad xy;
        PD::Seg* rate; PD::Seg* tgt; PD::Seg* m1t; PD::Seg* m2t;
    };

    //--------------------------------------------------------------------------
    class ChopWave : public juce::Component
    {
    public:
        ChopWave (PitchDriftProcessor& p, int& sel) : proc (p), selCell (sel) {}
        void refreshPeaks() { proc.chop.computePeaks (peaks, 600); }
        void paint (juce::Graphics& g) override
        {
            const auto& t = theme();
            const auto b = getLocalBounds().toFloat();
            g.setColour (t.dark); if (t.retro) g.fillRect (b); else g.fillRoundedRectangle (b, 10.0f);
            const float bw = t.retro ? 3.0f : 2.0f;
            g.setColour (t.accent.withAlpha (t.retro ? 0.65f : 0.5f));
            for (float x = 0; x < b.getWidth() && ! peaks.empty(); x += bw)
            {
                const float v = peaks[(size_t) juce::jlimit (0, (int) peaks.size() - 1, (int) (x / b.getWidth() * (float) peaks.size()))];
                const float hh = juce::jmax (1.0f, v * b.getHeight() * 0.4f);
                g.fillRect (x, b.getCentreY() - hh, bw - 1, hh * 2);
            }
            if (! proc.chop.hasSample() && proc.getParam (ID::cFreeze) < 0.5f)
            {
                g.setColour (juce::Colours::white.withAlpha (0.35f));
                g.fillRect (proc.chop.uiWrite.load() * b.getWidth(), 0.0f, 1.0f, b.getHeight());
            }
            const auto cells = proc.cells.get();
            const int n = proc.getParam (ID::cCells) > 0.5f ? 32 : 16;
            const bool dry = proc.getParam (ID::cStyle) > 0.5f;
            const float bpm = juce::jmax (20.0f, proc.uiBpm.load());
            const float srcSec = proc.chop.hasSample() ? 8.0f * 60.0f / bpm : (proc.getParam (ID::cCap) < 0.5f ? 4.0f : proc.getParam (ID::cCap) < 1.5f ? 8.0f : 16.0f) * 60.0f / bpm;
            auto widthOf = [&] (const Cell& c) { return (dry ? c.len * 15.0f / bpm : c.g / 1000.0f) / srcSec * b.getWidth(); };
            g.setFont (t.retro ? fontPixel (6.0f) : fontNum (10.0f));
            for (int i = 0; i < n; ++i)
            {
                const auto& c = cells[(size_t) i];
                if (! c.on) continue;
                const float x = c.p * b.getWidth();
                g.setColour (i == selCell ? juce::Colours::white : juce::Colours::white.withAlpha (0.4f));
                g.fillRect (std::round (x), 0.0f, 1.0f, 8.0f);
                if (n <= 16) g.drawText (juce::String (i + 1), juce::Rectangle<float> (x + 2, 0, 20, 9), juce::Justification::centredLeft);
            }
            const auto& sc = cells[(size_t) selCell];
            juce::Path dash; dash.addRectangle (sc.p * b.getWidth(), 10.0f, juce::jmax (3.0f, widthOf (sc)), b.getHeight() - 20);
            juce::Path dd; const float pat[] = { 3, 3 }; juce::PathStrokeType (1.0f).createDashedStroke (dd, dash, pat, 2);
            g.setColour (juce::Colours::white); g.fillPath (dd);

            const int play = proc.chop.uiCell.load();
            if (play >= 0 && play < n)
            {
                const auto& c = cells[(size_t) play];
                const float x0 = c.p * b.getWidth(), ww = juce::jmax (4.0f, widthOf (c) * (dry ? 1.0f : 1.0f + c.ch / 50.0f));
                const juce::Rectangle<float> win (x0, 12.0f, ww, b.getHeight() - 24);
                if (! t.retro) { g.setColour (t.accent.withAlpha (0.25f)); g.fillRoundedRectangle (win.expanded (6), 8.0f); }
                g.setColour (t.accent.withAlpha (0.24f)); g.fillRect (win);
                g.setColour (t.accent); g.drawRect (win, 2.0f);
                if (! dry)
                    for (int k = 0; k < 10; ++k)
                    {
                        static const juce::uint32 cols[] = { 0xffffffff, 0xffff9cc6, 0xff9fd8ff, 0xffffd27a };
                        const float sz = t.retro ? (float) (2 + rng.nextInt (3) * 2) : 2.0f + rng.nextFloat() * 5.0f;
                        g.setColour (juce::Colour (cols[k % 4]).withAlpha (0.45f + rng.nextFloat() * 0.55f));
                        const float bx = x0 + rng.nextFloat() * ww, by = 16 + rng.nextFloat() * (b.getHeight() - 32);
                        if (t.retro) g.fillRect (std::round (bx), std::round (by), sz, sz); else g.fillEllipse (bx, by, sz, sz);
                    }
                g.setColour (juce::Colours::white);
                g.fillRect (x0 + ww * proc.chop.uiFrac.load(), 10.0f, 2.0f, b.getHeight() - 20);
            }
            if (peaks.empty() || std::all_of (peaks.begin(), peaks.end(), [] (float v) { return v < 1.0e-3f; }))
            {
                g.setColour (t.retro ? t.sub : juce::Colour (0xff62626b));
                g.setFont (fontUi (12.0f));
                g.drawText (T ("재생하면 들어오는 소리를 박자에 맞춰 녹음해요 · 또는 소리 불러오기", "Play to capture the incoming audio in time · or load a sample"), b.reduced (12), juce::Justification::centred, true);
            }
        }
        void mouseDown (const juce::MouseEvent& e) override { move (e); }
        void mouseDrag (const juce::MouseEvent& e) override { move (e); }
        std::function<void()> onMoved;
    private:
        void move (const juce::MouseEvent& e)
        {
            auto c = proc.cells.get();
            c[(size_t) selCell].p = juce::jlimit (0.0f, 0.999f, e.position.x / (float) getWidth());
            proc.cells.set (c);
            if (proc.getParam (ID::onChop) < 0.5f) proc.setParam (ID::onChop, 1.0f);
            if (onMoved) onMoved();
            repaint();
        }
        PitchDriftProcessor& proc;
        int& selCell;
        std::vector<float> peaks;
        juce::Random rng;
    };

    class CellGrid : public juce::Component
    {
    public:
        CellGrid (PitchDriftProcessor& p, int& sel) : proc (p), selCell (sel) {}
        void paint (juce::Graphics& g) override
        {
            const auto& t = theme();
            const auto cells = proc.cells.get();
            const int n = count(), play = proc.chop.uiCell.load();
            const int perRow = 16, rows = n / perRow;
            const float cw = (float) getWidth() / perRow, ch = (float) getHeight() / rows;
            g.setFont (t.retro ? fontPixel (7.0f) : fontNum (12.0f));
            for (int i = 0; i < n; ++i)
            {
                auto r = juce::Rectangle<float> ((float) (i % perRow) * cw, (float) (i / perRow) * ch, cw, ch).reduced (1.5f);
                const bool on = i == play, dis = ! cells[(size_t) i].on;
                if (t.retro)
                {
                    g.setColour (on ? t.accent : juce::Colours::white); g.fillRect (r);
                    g.setColour (i == selCell ? t.berry : t.soft); g.drawRect (r, i == selCell ? 3.0f : 2.0f);
                }
                else
                {
                    g.setColour (on ? t.accent : juce::Colour (0xff18181c)); g.fillRoundedRectangle (r, 6.0f);
                    if (i == selCell) { g.setColour (t.ink); g.drawRoundedRectangle (r, 6.0f, 1.6f); }
                }
                g.setColour ((on ? t.onInk : (t.retro ? t.accent : juce::Colour (0xff9a9aa4))).withAlpha (dis ? 0.3f : 1.0f));
                g.drawText (juce::String (i + 1), r, juce::Justification::centred);
                if (dis) g.drawLine (r.getX() + 4, r.getCentreY(), r.getRight() - 4, r.getCentreY(), 1.0f);
            }
        }
        void mouseDown (const juce::MouseEvent& e) override
        {
            const int perRow = 16, rows = count() / perRow;
            const int i = juce::jlimit (0, count() - 1, (int) (e.position.y / ((float) getHeight() / rows)) * perRow + (int) (e.position.x / ((float) getWidth() / perRow)));
            if (e.mods.isPopupMenu()) { auto c = proc.cells.get(); c[(size_t) i].on = ! c[(size_t) i].on; proc.cells.set (c); }
            else { selCell = i; proc.uiSelectedCell.store (i); if (proc.getParam (ID::cMode) > 1.5f) proc.chop.triggerKey (i); }
            if (onSelect) onSelect();
            repaint();
        }
        int count() const { return proc.getParam (ID::cCells) > 0.5f ? 32 : 16; }
        std::function<void()> onSelect;
    private:
        PitchDriftProcessor& proc;
        int& selCell;
    };

    class AdsrView : public juce::Component
    {
    public:
        explicit AdsrView (PitchDriftProcessor& p) : proc (p) {}
        void paint (juce::Graphics& g) override
        {
            const auto& t = theme();
            const auto b = getLocalBounds().toFloat();
            g.setColour (t.plot); if (t.retro) g.fillRect (b); else g.fillRoundedRectangle (b, 8.0f);
            const float A = proc.getParam (ID::cA), D = proc.getParam (ID::cD), S = proc.getParam (ID::cS) / 100.0f, R = proc.getParam (ID::cR), tot = A + D + 300 + R;
            auto X = [&] (float v) { return 4 + (b.getWidth() - 8) * v / tot; };
            auto Y = [&] (float v) { return b.getHeight() - 4 - (b.getHeight() - 8) * v; };
            juce::Path p; p.startNewSubPath (X (0), Y (0)); p.lineTo (X (A), Y (1)); p.lineTo (X (A + D), Y (S)); p.lineTo (X (A + D + 300), Y (S)); p.lineTo (X (tot), Y (0));
            juce::Path f (p); f.closeSubPath();
            g.setColour (t.accent.withAlpha (0.14f)); g.fillPath (f);
            g.setColour (t.accent); g.strokePath (p, juce::PathStrokeType (2.0f));
        }
    private:
        PitchDriftProcessor& proc;
    };

    class ChopPage : public Page, private juce::KeyListener
    {
    public:
        explicit ChopPage (PitchDriftProcessor& p)
            : Page (p), selCell (p.uiSelectedCell.load()), wave (p, selCell), grid (p, selCell), adsr (p)
        {
            addAndMakeVisible (wave); addAndMakeVisible (grid); addAndMakeVisible (adsr);
            wave.onMoved = [this] { syncKnobs(); };
            grid.onSelect = [this] { syncKnobs(); wave.repaint(); };
            style = &s (ID::cStyle, L2 ({ { "그래뉼러", "Granular" }, { "드라이", "Dry" } }));
            mode = &s (ID::cMode, L2 ({ { "스텝", "Step" }, { "홀드", "Hold" }, { "키", "Keys" } }));
            choke = &s (ID::cChoke, L2 ({ { "끊기(초크)", "Choke" }, { "겹치기", "Overlap" } }));
            rate = &s (ID::cRate, L2 ({ { "1/16", "1/16" }, { "1/8", "1/8" }, { "1/4", "1/4" } }));
            cnt = &s (ID::cCells, L2 ({ { "16칸", "16" }, { "32칸", "32" } }));
            cap = &s (ID::cCap, L2 ({ { "1마디 녹음", "1 bar" }, { "2마디", "2 bars" }, { "4마디", "4 bars" } }));
            link.setLabels (L2 ({ { "선택한 칸만", "This cell" }, { "모든 칸", "All cells" } }));
            addAndMakeVisible (link);
            freeze = std::make_unique<PD::Chip> (p.apvts.getParameter (ID::cFreeze), T ("녹음 멈춤", "Freeze"));
            addAndMakeVisible (*freeze);
            for (auto [key, ko, en] : { std::tuple { "auto", "자동 슬라이스", "Auto slice" }, { "copy", "복사", "Copy" }, { "paste", "붙여넣기", "Paste" },
                                        { "all", "모든 칸에", "Copy to all" }, { "toggle", "칸 끄기/켜기", "Disable" }, { "rnd", "랜덤", "Random" },
                                        { "reset", "초기화", "Reset" }, { "load", "소리 불러오기", "Load audio" }, { "clear", "샘플 지우기", "Clear sample" } })
            {
                auto* c = actions.add (new PD::Chip (nullptr, T (ko, en)));
                c->toggle = false; c->textSize = 12.0f;
                const juce::String k (key);
                c->onClick = [this, k] { act (k); };
                addAndMakeVisible (c);
            }
            for (auto [id, l] : { std::pair { ID::cA, "Attack" }, { ID::cD, "Decay" }, { ID::cS, "Sustain" }, { ID::cR, "Release" },
                                  { ID::cLo, "Low cut" }, { ID::cHi, "High cut" }, { ID::cQ, "Reso" }, { ID::cMix, "Mix" } })
                k (id, l);
            fade = &k (ID::cFade, "Fade");
            buildCellKnobs();
            addKeyListener (this);
            setWantsKeyboardFocus (true);
        }
        ~ChopPage() override { removeKeyListener (this); }
        juce::String title() const override { return proc.getParam (ID::cStyle) > 0.5f ? "DRY CHOP" : "GRANULAR CHOP"; }
        juce::String sub() const override
        {
            juce::String s = proc.getParam (ID::cStyle) > 0.5f
                ? T ("칸마다 조각 하나를 깔끔하게 잘라 길이·음정을 정해 연주해요", "Each cell plays one clean slice with its own length and pitch")
                : T ("칸마다 위치·그레인·간격·카오스를 따로 정해 박자에 맞춰 잘라 재생해요", "Each cell has its own position, grain, space and chaos");
            if (proc.sampleName.isNotEmpty() && proc.chop.hasSample()) s << "  ·  " << proc.sampleName;
            return s;
        }
        const char* stageParam() const override { return ID::onChop; }
        void tick() override
        {
            if (++frames % 8 == 0) wave.refreshPeaks();
            wave.repaint(); grid.repaint(); adsr.repaint();
            const bool dry = proc.getParam (ID::cStyle) > 0.5f;
            if (dry != shownDry) { buildCellKnobs(); resized(); repaint(); }
            choke->setVisible (dry);
        }
        void resized() override
        {
            boxes.clear();
            auto r = getLocalBounds().withTrimmedTop (32);
            const auto c3 = r.removeFromRight (330); r.removeFromRight (12);
            const auto c2 = r.removeFromRight (350); r.removeFromRight (12);
            addBox (r, T ("파형 · 칸", "Waveform · cells")); addBox (c2, T ("선택한 칸 ", "Selected cell ") + juce::String (selCell + 1)); addBox (c3, T ("엔벨로프 · 필터", "Envelope · filter"));
            auto a = boxContent (0);
            wave.setBounds (a.removeFromTop (104)); a.removeFromTop (6);
            grid.setBounds (a.removeFromTop (grid.count() > 16 ? 50 : 30)); a.removeFromTop (6);
            auto place = [] (juce::Rectangle<int>& row, juce::Component* comp, int w) { comp->setBounds (row.removeFromLeft (w)); row.removeFromLeft (4); };
            auto chipW = [] (const juce::String& s) { return (int) juce::GlyphArrangement::getStringWidth (fontUi (12.0f), s) + 22; };
            auto row = a.removeFromTop (26);
            const char* names[][2] = { { "자동 슬라이스", "Auto slice" }, { "복사", "Copy" }, { "붙여넣기", "Paste" }, { "모든 칸에", "Copy to all" },
                                       { "칸 끄기/켜기", "Disable" }, { "랜덤", "Random" }, { "초기화", "Reset" }, { "소리 불러오기", "Load audio" }, { "샘플 지우기", "Clear sample" } };
            for (int i = 0; i < 9; ++i)
            {
                const int w = chipW (T (names[i][0], names[i][1]));
                if (row.getWidth() < w) { a.removeFromTop (5); row = a.removeFromTop (26); }
                place (row, actions[i], w);
            }
            a.removeFromTop (5);
            row = a.removeFromTop (26);
            place (row, rate, rate->preferredWidth());
            place (row, cnt, cnt->preferredWidth());
            place (row, cap, cap->preferredWidth());
            place (row, freeze.get(), chipW (T ("녹음 멈춤", "Freeze")));

            auto b = boxContent (1);
            row = b.removeFromTop (26);
            style->setBounds (row.removeFromLeft (style->preferredWidth())); row.removeFromLeft (6);
            mode->setBounds (row.removeFromLeft (mode->preferredWidth()));
            b.removeFromTop (5);
            row = b.removeFromTop (26);
            link.setBounds (row.removeFromLeft (link.preferredWidth())); row.removeFromLeft (6);
            choke->setBounds (row.removeFromLeft (choke->preferredWidth()));
            b.removeFromTop (6);
            int x = b.getX(), y = b.getY(), i = 0;
            for (auto* kn : cellKnobs) { kn->setBounds (x, y, 76, 92); x += 80; if (++i == 4) { x = b.getX(); y += 94; } }
            fade->setVisible (shownDry);
            if (shownDry) fade->setBounds (x, y, 76, 92);

            auto c = boxContent (2);
            adsr.setBounds (c.removeFromTop (44)); c.removeFromTop (4);
            x = c.getX(); y = c.getY(); i = 0;
            for (int j = 0; j < 8; ++j) { knobs[j]->setBounds (x, y, 74, 90); x += 76; if (++i == 4) { x = c.getX(); y += 92; } }
        }
    private:
        void syncKnobs() { for (auto* kn : cellKnobs) kn->refresh(); repaint(); }
        void setCell (const std::function<void (Cell&)>& fn)
        {
            auto c = proc.cells.get();
            if (link.getSelected() == 1) for (auto& x : c) fn (x); else fn (c[(size_t) selCell]);
            proc.cells.set (c);
        }
        void buildCellKnobs()
        {
            for (auto* kn : cellKnobs) removeChildComponent (kn);
            cellKnobs.clear();
            shownDry = proc.getParam (ID::cStyle) > 0.5f;
            auto add = [this] (const char* l, juce::NormalisableRange<float> r, float d, std::function<float (const Cell&)> get, std::function<void (Cell&, float)> set, std::function<juce::String (float)> fmt)
            {
                auto* kn = cellKnobs.add (new PD::Knob (l, r, d, [this, get] { return get (proc.cells.get()[(size_t) selCell]); },
                                                        [this, set] (float v) { setCell ([&] (Cell& c) { set (c, v); }); }, fmt));
                addAndMakeVisible (kn);
            };
            auto pct = [] (float v) { return juce::String (juce::roundToInt (v * 100)) + "%"; };
            add ("Position", { 0, 0.999f, 0.001f }, 0, [] (const Cell& c) { return c.p; }, [] (Cell& c, float v) { c.p = v; }, pct);
            if (shownDry)
            {
                add ("Length", { 0.25f, 16, 0.25f }, 1, [] (const Cell& c) { return c.len; }, [] (Cell& c, float v) { c.len = v; }, [] (float v) { return juce::String (v, 2) + " /16"; });
                add ("Pitch", { -24, 24, 1 }, 0, [] (const Cell& c) { return c.st; }, [] (Cell& c, float v) { c.st = v; }, [] (float v) { return (v > 0 ? "+" : "") + juce::String ((int) v) + " st"; });
                add ("Chaos", { 0, 100, 1 }, 0, [] (const Cell& c) { return c.ch; }, [] (Cell& c, float v) { c.ch = v; }, [] (float v) { return juce::String ((int) v) + "%"; });
            }
            else
            {
                add ("Grain", { 10, 500, 1 }, 80, [] (const Cell& c) { return c.g; }, [] (Cell& c, float v) { c.g = v; }, [] (float v) { return juce::String ((int) v) + " ms"; });
                add ("Space", { 0, 100, 1 }, 20, [] (const Cell& c) { return c.sp; }, [] (Cell& c, float v) { c.sp = v; }, [] (float v) { return juce::String ((int) v) + "%"; });
                add ("Chaos", { 0, 100, 1 }, 0, [] (const Cell& c) { return c.ch; }, [] (Cell& c, float v) { c.ch = v; }, [] (float v) { return juce::String ((int) v) + "%"; });
                add ("Pitch", { -24, 24, 1 }, 0, [] (const Cell& c) { return c.st; }, [] (Cell& c, float v) { c.st = v; }, [] (float v) { return (v > 0 ? "+" : "") + juce::String ((int) v) + " st"; });
            }
        }
        void act (const juce::String& k)
        {
            auto c = proc.cells.get();
            const int n = proc.getParam (ID::cCells) > 0.5f ? 32 : 16;
            if (k == "auto")
            {
                const auto ons = proc.chop.computeOnsets();
                if (ons.empty()) return;
                for (int i = 0; i < n; ++i) c[(size_t) i].p = ons[(size_t) i % ons.size()];
            }
            else if (k == "copy") { clip = c[(size_t) selCell]; hasClip = true; return; }
            else if (k == "paste") { if (! hasClip) return; c[(size_t) selCell] = clip; }
            else if (k == "all") { for (auto& x : c) { const bool on = x.on; x = c[(size_t) selCell]; x.on = on; } }
            else if (k == "toggle") c[(size_t) selCell].on = ! c[(size_t) selCell].on;
            else if (k == "rnd")
            {
                juce::Random r;
                static const float sts[] = { 0, 0, 12, -12, 7 };
                for (int i = 0; i < n; ++i) { auto& x = c[(size_t) i]; x.p = r.nextFloat() * 0.999f; x.g = 30.0f + r.nextFloat() * 200.0f; x.sp = r.nextFloat() * 60.0f; x.ch = r.nextFloat() * 40.0f; x.st = sts[r.nextInt (5)]; x.on = r.nextFloat() > 0.1f; }
            }
            else if (k == "reset") c = makeCells ("seq", {}, {});
            else if (k == "load")
            {
                chooser = std::make_unique<juce::FileChooser> (T ("소리 파일 고르기", "Choose an audio file"), juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.mp3");
                chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
                {
                    const auto f = fc.getResult();
                    if (f.existsAsFile() && proc.loadSample (f)) { proc.setParam (ID::onChop, 1.0f); repaint(); }
                });
                return;
            }
            else if (k == "clear") { proc.chop.setSample (nullptr, 48000.0); proc.sampleName.clear(); proc.samplePath.clear(); repaint(); return; }
            proc.cells.set (c);
            syncKnobs();
        }
        bool keyPressed (const juce::KeyPress& key, juce::Component*) override
        {
            if (proc.getParam (ID::cMode) < 1.5f) return false;
            const int i = juce::String ("asdfghjkqwertyui").indexOfChar ((juce::juce_wchar) juce::CharacterFunctions::toLowerCase (key.getTextCharacter()));
            if (i < 0) return false;
            selCell = i; proc.uiSelectedCell.store (i);
            proc.chop.triggerKey (i);
            syncKnobs();
            return true;
        }

        int selCell = 0, frames = 0;
        bool shownDry = false, hasClip = false;
        Cell clip;
        ChopWave wave;
        CellGrid grid;
        AdsrView adsr;
        PD::Seg link;
        PD::Seg* style; PD::Seg* mode; PD::Seg* choke; PD::Seg* rate; PD::Seg* cnt; PD::Seg* cap;
        std::unique_ptr<PD::Chip> freeze;
        juce::OwnedArray<PD::Chip> actions;
        juce::OwnedArray<PD::Knob> cellKnobs;
        PD::Knob* fade;
        std::unique_ptr<juce::FileChooser> chooser;
    };

    //--------------------------------------------------------------------------
    class PunchView : public juce::Component
    {
    public:
        explicit PunchView (PitchDriftProcessor& p) : proc (p) {}
        void push() { hist[(size_t) wp] = { proc.punch.uiIn.load(), proc.punch.uiOut.load() }; wp = (wp + 1) % (int) hist.size(); repaint(); }
        void paint (juce::Graphics& g) override
        {
            const auto& t = theme();
            const auto b = getLocalBounds().toFloat();
            g.setColour (t.plot); if (t.retro) g.fillRect (b); else g.fillRoundedRectangle (b, 10.0f);
            const int n = (int) hist.size();
            const float w = b.getWidth() / n;
            for (int i = 0; i < n; ++i)
            {
                const auto& h = hist[(size_t) ((wp + i) % n)];
                const float a = juce::jmin (1.0f, h[0]) * b.getHeight() * 0.45f, o = juce::jmin (1.0f, h[1]) * b.getHeight() * 0.45f;
                g.setColour (t.grid2); g.fillRect (i * w, b.getCentreY() - a, w, a * 2);
                g.setColour (t.accent); g.fillRect (i * w, b.getCentreY() - o, w, 2.0f); g.fillRect (i * w, b.getCentreY() + o - 2, w, 2.0f);
            }
        }
    private:
        PitchDriftProcessor& proc;
        std::array<std::array<float, 2>, 120> hist {};
        int wp = 0;
    };

    class PunchPage : public Page
    {
    public:
        explicit PunchPage (PitchDriftProcessor& p) : Page (p), view (p)
        {
            addAndMakeVisible (view);
            band = &s (ID::pBand, L2 ({ { "풀밴드", "Full band" }, { "멀티밴드", "Multiband" } }));
            clip = &s (ID::pClip, L2 ({ { "클립 끔", "No clip" }, { "소프트", "Soft" }, { "하드", "Hard" } }));
            delta = std::make_unique<PD::Chip> (p.apvts.getParameter (ID::pDelta), T ("델타 듣기 (바뀐 부분만)", "Delta listen"));
            addAndMakeVisible (*delta);
            for (auto [id, l] : { std::pair { ID::pTrans, "Transient" }, { ID::pAtt, "Attack" }, { ID::pBody, "Body" }, { ID::pBTime, "Body time" },
                                  { ID::pSens, "Sensitivity" }, { ID::pDrive, "Clip drive" }, { ID::pMix, "Mix" }, { ID::pLo, "Low" }, { ID::pMid, "Mid" }, { ID::pHi, "High" } })
                k (id, l);
        }
        juce::String title() const override { return "PUNCH"; }
        juce::String sub() const override { return T ("어택(트랜지언트)과 울림(바디)을 따로 키우거나 줄여요", "Shape attack and body separately"); }
        const char* stageParam() const override { return ID::onPunch; }
        void tick() override
        {
            view.push();
            const bool mb = proc.getParam (ID::pBand) > 0.5f;
            for (int i = 7; i < 10; ++i) knobs[i]->setVisible (mb);
        }
        void resized() override
        {
            boxes.clear();
            auto r = getLocalBounds().withTrimmedTop (32);
            const auto a = r.removeFromLeft (380); r.removeFromLeft (14);
            addBox (a, T ("보기", "View")); addBox (r, T ("노브", "Knobs"));
            auto c = boxContent (0);
            view.setBounds (c.removeFromTop (150)); c.removeFromTop (8);
            auto row = c.removeFromTop (28);
            band->setBounds (row.removeFromLeft (band->preferredWidth())); row.removeFromLeft (6);
            clip->setBounds (row.removeFromLeft (clip->preferredWidth()));
            c.removeFromTop (8);
            delta->setBounds (c.removeFromTop (28).withWidth (200));
            auto kc = boxContent (1);
            int x = kc.getX(), y = kc.getY();
            for (int i = 0; i < 10; ++i) { if (i == 7) { x = kc.getX(); y += 104; } knobs[i]->setBounds (x, y, 88, 100); x += 92; }
        }
    private:
        PunchView view;
        PD::Seg* band; PD::Seg* clip;
        std::unique_ptr<PD::Chip> delta;
    };

    //--------------------------------------------------------------------------
    class DelayPage : public Page
    {
    public:
        explicit DelayPage (PitchDriftProcessor& p) : Page (p)
        {
            k (ID::dlyWet, "Wet"); k (ID::dlySpeed, "Speed"); k (ID::dlyTime, "Time"); k (ID::xover, "Split");
            k (ID::loVol, "Volume"); k (ID::loShape, "Waveshape"); k (ID::loRamt, "Rand amt"); k (ID::loRspd, "Rand spd");
            k (ID::hiVol, "Volume"); k (ID::hiShape, "Waveshape"); k (ID::hiRamt, "Rand amt"); k (ID::hiRspd, "Rand spd");
        }
        juce::String title() const override { return "DELAY / SPLIT"; }
        juce::String sub() const override { return T ("딜레이 시간이 무작위로 흔들리고 · 저음과 고음을 따로 일그러뜨려요", "Random delay and split shaper"); }
        const char* stageParam() const override { return ID::onDly; }
        void paint (juce::Graphics& g) override
        {
            Page::paint (g);
            g.setColour (theme().retro ? theme().accent : theme().sub);
            g.setFont (fontUi (12.0f));
            g.drawText ("Bass", bassLab, juce::Justification::centredLeft);
            g.drawText ("High", highLab, juce::Justification::centredLeft);
        }
        void resized() override
        {
            boxes.clear();
            auto r = getLocalBounds().withTrimmedTop (32);
            const auto a = r.removeFromLeft (330); r.removeFromLeft (14);
            addBox (a, "RANDOM DELAY"); addBox (r, "SPLIT SHAPER");
            auto c = boxContent (0); c.removeFromTop (30);
            for (int i = 0; i < 3; ++i) knobs[i]->setBounds (c.getX() + i * 96, c.getY(), 90, 104);
            auto s2 = boxContent (1);
            knobs[3]->setBounds (s2.getX(), s2.getY() + 50, 90, 104);
            bassLab = { s2.getX() + 110, s2.getY() + 40, 50, 20 };
            highLab = { s2.getX() + 110, s2.getY() + 144, 50, 20 };
            for (int i = 0; i < 4; ++i) { knobs[4 + i]->setBounds (s2.getX() + 160 + i * 92, s2.getY(), 88, 100); knobs[8 + i]->setBounds (s2.getX() + 160 + i * 92, s2.getY() + 104, 88, 100); }
        }
    private:
        juce::Rectangle<int> bassLab, highLab;
    };

    //--------------------------------------------------------------------------
    class WobblePage : public Page
    {
    public:
        explicit WobblePage (PitchDriftProcessor& p) : Page (p)
        {
            k (ID::dAmount, "Amount"); k (ID::dGlide, "Glide"); k (ID::dMix, "Mix");
            k (ID::rAmount, "Amount"); k (ID::rSpeed, "Speed"); k (ID::rSmooth, "Smooth"); k (ID::rMix, "Mix"); k (ID::chaos, "Chaos"); k (ID::spike, "Spike");
            k (ID::transpose, "Transpose");
            dir = &s (ID::direction, L2 ({ { "위아래", "Both" }, { "아래로만", "Down" }, { "위로만", "Up" } }));
            for (int v : { -12, -7, -5, 0, 7, 12 })
            {
                auto* c = quick.add (new PD::Chip (nullptr, (v > 0 ? "+" : "") + juce::String (v)));
                c->toggle = false;
                c->onClick = [this, v] { proc.setParam (ID::transpose, (float) v); };
                addAndMakeVisible (c);
            }
        }
        juce::String title() const override { return "WOBBLE / PITCH"; }
        juce::String sub() const override { return T ("곡선의 세기와 흔들림, 전체 음정", "Curve depth, wobble and overall pitch"); }
        const char* stageParam() const override { return ID::onPitch; }
        void resized() override
        {
            boxes.clear();
            auto r = getLocalBounds().withTrimmedTop (32);
            const auto a = r.removeFromLeft (310); r.removeFromLeft (14);
            const auto c3 = r.removeFromRight (310); r.removeFromRight (14);
            addBox (a, "DRAW"); addBox (r, "RANDOM"); addBox (c3, "PITCH");
            auto c = boxContent (0); c.removeFromTop (30);
            for (int i = 0; i < 3; ++i) knobs[i]->setBounds (c.getX() + i * 94, c.getY(), 90, 104);
            auto rr = boxContent (1);
            for (int i = 0; i < 6; ++i) knobs[3 + i]->setBounds (rr.getX() + (i % 4) * 94, rr.getY() + (i / 4) * 104, 90, 100);
            dir->setBounds (rr.getX() + 190, rr.getY() + 140, dir->preferredWidth(), 28);
            auto pc = boxContent (2);
            knobs[9]->setBounds (pc.getX(), pc.getY(), 90, 104);
            for (int i = 0; i < 6; ++i) quick[i]->setBounds (pc.getX() + (i % 3) * 64, pc.getY() + 120 + (i / 3) * 36, 58, 30);
        }
    private:
        PD::Seg* dir;
        juce::OwnedArray<PD::Chip> quick;
    };
}

//==============================================================================
void PresetPanel::paint (juce::Graphics& g)
{
    const auto& t = theme();
    auto b = getLocalBounds().toFloat().reduced (4);
    drawPanel (g, b);
    hits.clear();
    static const char* cats[] = { "jump", "grit", "grain", "gchop", "dchop", "punch", "hyper", "lofi", "vocal", "glitch" };
    const auto& ps = getPresets();
    const float cw = (b.getWidth() - 20) / 5.0f, rowH = (b.getHeight() - 16) / 2.0f;
    for (int c = 0; c < 10; ++c)
    {
        const float x = b.getX() + 10 + (float) (c % 5) * cw;
        float y = b.getY() + 10 + (float) (c / 5) * rowH;
        g.setColour (t.retro ? t.accent : t.sub);
        g.setFont (fontUi (13.0f, true));
        g.drawText (tr (cats[c]), juce::Rectangle<float> (x, y, cw - 12, 18), juce::Justification::centredLeft, true);
        g.setColour (t.retro ? t.soft : t.edge);
        g.fillRect (x, y + 20, cw - 14, 2.0f);
        y += 27;
        g.setFont (fontUi (12.5f));
        for (int i = 0; i < (int) ps.size(); ++i)
        {
            if (juce::String (ps[(size_t) i].category) != cats[c]) continue;
            const juce::Rectangle<float> r (x, y, cw - 14, 22);
            const bool cur = proc.getCurrentProgram() == i + 1;
            if (cur) { g.setColour (t.accent); if (t.retro) g.fillRect (r); else g.fillRoundedRectangle (r, 6.0f); }
            g.setColour (cur ? t.onInk : (t.retro ? t.deep : t.btnInk));
            g.drawText (juce::String::fromUTF8 (isEnglish() ? ps[(size_t) i].nameEn : ps[(size_t) i].nameKo), r.reduced (5, 0), juce::Justification::centredLeft, true);
            hits.push_back ({ r, i + 1 });
            y += 23;
        }
        if (c == 0)
        {
            const juce::Rectangle<float> r (x, y, cw - 14, 22);
            const bool cur = proc.getCurrentProgram() == 0;
            if (cur) { g.setColour (t.accent); g.fillRect (r); }
            g.setColour (cur ? t.onInk : (t.retro ? t.deep : t.btnInk));
            g.drawText ("INIT", r.reduced (5, 0), juce::Justification::centredLeft);
            hits.push_back ({ r, 0 });
        }
    }
}

void PresetPanel::mouseDown (const juce::MouseEvent& e)
{
    for (auto& [r, i] : hits)
        if (r.contains (e.position)) { proc.setCurrentProgram (i); setVisible (false); return; }
    setVisible (false);
}

//==============================================================================
MainPanel::MainPanel (PitchDriftProcessor& p)
    : proc (p), scene (p), prevBtn (nullptr, "<"), nextBtn (nullptr, ">"), nameBtn (nullptr, {}), curve (p),
      modeSeg (p.apvts.getParameter (ID::mode)), lockSeg (p.apvts.getParameter (ID::keyLock)), lenSeg (p.apvts.getParameter (ID::length)),
      snapSeg (p.apvts.getParameter (ID::snap)), applyAll (nullptr, {}), presetPanel (p)
{
    addAndMakeVisible (scene);
    scene.onHop = [this] { hopFrames = 10; };

    langSeg.setLabels ({ juce::String::fromUTF8 ("한국어"), "EN" });
    langSeg.setSelected (isEnglish() ? 1 : 0);
    langSeg.onChange = [this] (int i) { setEnglish (i == 1); if (onRebuild) juce::MessageManager::callAsync ([cb = onRebuild] { cb(); }); };
    themeSeg.setLabels ({ "RETRO", "MODERN" });
    themeSeg.setSelected (isRetro() ? 0 : 1);
    themeSeg.onChange = [this] (int i) { proc.uiTheme = i == 0 ? "retro" : "modern"; setRetro (i == 0); if (onRebuild) juce::MessageManager::callAsync ([cb = onRebuild] { cb(); }); };
    for (auto* c : { &langSeg, &themeSeg }) { c->textSize = 12.0f; addAndMakeVisible (c); }

    for (auto* c : { &prevBtn, &nextBtn, &nameBtn }) { c->toggle = false; addAndMakeVisible (c); }
    prevBtn.onClick = [this] { const int n = proc.getNumPrograms(); proc.setCurrentProgram ((proc.getCurrentProgram() + n - 1) % n); };
    nextBtn.onClick = [this] { const int n = proc.getNumPrograms(); proc.setCurrentProgram ((proc.getCurrentProgram() + 1) % n); };
    nameBtn.textSize = 15.0f;
    nameBtn.onClick = [this] { presetPanel.setVisible (! presetPanel.isVisible()); presetPanel.toFront (false); };

    addAndMakeVisible (curve);
    modeSeg.setLabels ({ "Random", "Draw" });
    lockSeg.setLabels (L2 ({ { "끔", "Off" }, { "옥타브만", "Octaves" }, { "5도·4도까지", "5ths & 4ths" } }));
    lenSeg.setLabels (L2 ({ { "1마디", "1 bar" }, { "2마디", "2" }, { "4마디", "4" }, { "8마디", "8" }, { "16마디", "16" } }));
    snapSeg.setLabels (L2 ({ { "1/16", "1/16" }, { "1/8", "1/8" }, { "1/4", "1/4" }, { "끔", "Off" } }));
    shapeSeg.setLabels (L2 ({ { "부드럽게", "Smooth" }, { "직선", "Linear" }, { "계단", "Step" } }));
    shapeSeg.setSelected (2);
    shapeSeg.onChange = [this] (int i) { curve.setSelectedShape (i == 0 ? Smooth : i == 1 ? Linear : Step); };
    for (auto* c : { &modeSeg, &lockSeg, &lenSeg, &snapSeg, &shapeSeg }) { c->textSize = 12.5f; addAndMakeVisible (c); }
    for (auto [key, ko, en] : { std::tuple { "dup", "2배 복제", "Duplicate x2" }, { "left", "< 한 칸", "< Step" }, { "right", "한 칸 >", "Step >" },
                                { "clear", "초기화", "Reset" }, { "big", "크게 보기", "Big view" } })
    {
        auto* c = tools.add (new PD::Chip (nullptr, T (ko, en)));
        c->toggle = false; c->textSize = 12.5f;
        const juce::String k (key);
        c->onClick = [this, k] { tool (k); };
        addAndMakeVisible (c);
    }
    applyAll.setText (T ("모든 구간에", "Apply to all"));
    applyAll.toggle = false; applyAll.textSize = 12.5f;
    applyAll.onClick = [this] { const int i = shapeSeg.getSelected(); curve.applyShapeToAll (i == 0 ? Smooth : i == 1 ? Linear : Step); };
    addAndMakeVisible (applyAll);

    mixKnob = std::make_unique<PD::Knob> (p.apvts.getParameter (ID::mMix), "Mix");
    outKnob = std::make_unique<PD::Knob> (p.apvts.getParameter (ID::mOut), "Output");
    addAndMakeVisible (*mixKnob); addAndMakeVisible (*outKnob);

    for (auto [id, ko, en] : { std::tuple { ID::onPitch, "피치", "Pitch" }, { ID::onChop, "찹", "Chop" }, { ID::onGrit, "그릿", "Grit" }, { ID::onGrain, "그레인", "Grain" },
                               { ID::onFx, "FX", "FX" }, { ID::onPunch, "펀치", "Punch" }, { ID::onDly, "딜레이·스플릿", "Delay/Split" } })
    {
        chainNames.add (T (ko, en));
        auto* c = chain.add (new PD::Chip (p.apvts.getParameter (id), T (ko, en)));
        c->textSize = 13.0f;
        addAndMakeVisible (c);
    }

    pages.add (new GritPage (p)); pages.add (new GrainPage (p)); pages.add (new FxPage (p)); pages.add (new ModPage (p));
    pages.add (new ChopPage (p)); pages.add (new PunchPage (p)); pages.add (new DelayPage (p)); pages.add (new WobblePage (p));
    const char* tabNames[] = { "GRIT", "GRAIN", "FX", "MOD", "CHOP", "PUNCH", "DELAY/SPLIT", "WOBBLE" };
    for (int i = 0; i < 8; ++i)
    {
        addChildComponent (pages[i]);
        auto* b = tabBtns.add (new PD::Chip (nullptr, tabNames[i]));
        b->toggle = false; b->textSize = 12.0f;
        b->onClick = [this, i] { showTab (i); };
        addAndMakeVisible (b);
    }
    stageChips.clear();
    for (auto* pg : pages)
    {
        auto* c = stageChips.add (new PD::Chip (pg->stageParam() ? p.apvts.getParameter (pg->stageParam()) : nullptr, "ON"));
        addChildComponent (c);
    }
    tab = juce::jlimit (0, 7, lastTab);

    addChildComponent (presetPanel);
    if (debugShowPresets) presetPanel.setVisible (true);
    showTab (tab);
    updatePresetText();
    lastPresetCounter = proc.presetChangeCounter.load();
    startTimerHz (30);
}

MainPanel::~MainPanel() = default;

void MainPanel::showTab (int i)
{
    tab = i; lastTab = i;
    for (int j = 0; j < pages.size(); ++j) { pages[j]->setVisible (j == i && ! bigView); stageChips[j]->setVisible (j == i && ! bigView && pages[j]->stageParam() != nullptr); }
    repaint();
}

void MainPanel::updatePresetText()
{
    const int idx = proc.getCurrentProgram();
    if (idx <= 0) { nameBtn.setText ("INIT"); presetDesc = tr ("initDesc"); return; }
    const auto& pr = getPresets()[(size_t) idx - 1];
    nameBtn.setText (tr (pr.category) + "  " + juce::String::fromUTF8 (isEnglish() ? pr.nameEn : pr.nameKo));
    presetDesc = juce::String::fromUTF8 (isEnglish() ? pr.descEn : pr.descKo);
}

void MainPanel::toast (const juce::String& big, const juce::String& small)
{
    toastBig = big; toastSmall = small; toastFrames = 48; repaint();
}

void MainPanel::tool (const juce::String& k)
{
    if (k == "dup")
    {
        const int idx = (int) proc.getParam (ID::length);
        if (idx >= numLengths - 1) { info = T ("16마디가 최대예요.", "16 bars is the maximum."); return; }
        const float L = lengthBeats (idx);
        for (int m = 0; m < 2; ++m) proc.points.set (m, duplicatePoints (proc.points.get (m), L));
        proc.setParam (ID::length, (float) (idx + 1));
        curve.clearSelection();
        info = T ("곡선을 두 배로 복제했어요.", "Curve duplicated.");
    }
    else if (k == "left" || k == "right")
    {
        float u = snapBeats ((int) proc.getParam (ID::snap));
        if (u <= 0.0f) u = 0.25f;
        const int m = (int) proc.getParam (ID::mode);
        proc.points.set (m, shiftPoints (proc.points.get (m), (k == "left" ? -1.0f : 1.0f) * u, lengthBeats ((int) proc.getParam (ID::length))));
        curve.clearSelection();
    }
    else if (k == "clear")
    {
        const float L = lengthBeats ((int) proc.getParam (ID::length));
        proc.points.set (1, { { 0, 0, Step }, { L, 0, Step } });
        curve.clearSelection();
    }
    else if (k == "big")
    {
        bigView = ! bigView;
        tools[4]->setText (bigView ? T ("작게 보기", "Normal view") : T ("크게 보기", "Big view"));
        resized();
        showTab (tab);
    }
    repaint();
}

void MainPanel::timerCallback()
{
    scene.tick();
    for (auto* pg : pages) if (pg->isVisible()) pg->tick();
    const int c = proc.presetChangeCounter.load();
    if (c != lastPresetCounter)
    {
        const bool first = lastPresetCounter < 0;
        lastPresetCounter = c;
        updatePresetText();
        juce::ignoreUnused (first);   // 프리셋을 바꿔도 문구는 띄우지 않음
        for (auto* pg : pages) pg->resized();
    }
    const float pk = proc.uiPeak.exchange (0.0f);
    level = juce::jmax (pk, level * 0.85f);
    if (toastFrames > 0) --toastFrames;
    if (hopFrames > 0) --hopFrames;
    repaint (hudArea.getUnion (gaugeArea).getUnion (powerArea).expanded (4));
    repaint (0, 0, 460, 110);
    if (toastFrames >= 0) repaint (curveCard);
}

void MainPanel::paint (juce::Graphics& g)
{
    const auto& t = theme();
    drawBackdrop (g, getLocalBounds());

    // 카드
    auto card = [&] (juce::Rectangle<int> r) { drawPanel (g, r.toFloat().reduced (t.retro ? 3.0f : 0.0f)); };
    card (curveCard); card (masterCard); card (chainCard);
    if (! bigView) card (tabCard);

    // 곡선 카드 제목 / 라벨
    auto ttl = [&] (const juce::String& s, int x, int y)
    {
        g.setColour (t.retro ? t.deep : t.ink);
        g.setFont (titleFont (14.0f));
        g.drawText (s, x, y, 160, 26, juce::Justification::centredLeft);
    };
    ttl ("CURVE", curveCard.getX() + 16, curveCard.getY() + 12);
    g.setFont (fontUi (12.0f));
    g.setColour (t.retro ? t.sub : juce::Colour (0xff76767f));
    g.drawText (T ("키 고정", "Key lock"), lockSeg.getX() - 60, lockSeg.getY(), 56, lockSeg.getHeight(), juce::Justification::centredRight);
    g.drawText (T ("스냅", "Snap"), snapSeg.getX() - 46, snapSeg.getY(), 42, snapSeg.getHeight(), juce::Justification::centredRight);
    g.drawText (T ("구간 모양", "Segment"), curveCard.getX() + 16, shapeSeg.getY(), 70, shapeSeg.getHeight(), juce::Justification::centredLeft);
    {
        const int lock = (int) proc.getParam (ID::keyLock);
        const juce::String hint = info.isNotEmpty() ? info
            : (int) proc.getParam (ID::mode) == 0 ? T ("Random 모드: 정해진 간격마다 무작위 음정", "Random mode: random pitch each step")
            : lock == 1 ? T ("옥타브(±12, ±24)로만 움직여서 키를 벗어나지 않아요.", "Octaves only, so it stays in key.")
            : lock == 2 ? T ("옥타브와 5도·4도로만 움직여요.", "Octaves, fifths and fourths only.")
                        : T ("빈 곳 클릭: 점 추가 · 드래그: 이동 · 더블클릭: 삭제", "Click: add · drag: move · double-click: delete");
        g.drawText (hint, curveCard.getRight() - 470, shapeSeg.getY(), 450, shapeSeg.getHeight(), juce::Justification::centredRight, true);
    }

    // MASTER
    ttl ("MASTER", masterCard.getX() + 16, masterCard.getY() + 12);
    g.setFont (fontUi (12.0f));
    g.setColour (t.retro ? t.sub : juce::Colour (0xff76767f));
    g.drawText (T ("플러그인 전체 소리 · 프리셋을 바꿔도 유지", "Whole plugin · kept across presets"), masterCard.getX() + 130, masterCard.getY() + 12, 260, 26, juce::Justification::centredLeft, true);
    {
        const auto hr = hudArea.toFloat();
        g.setColour (t.retro ? juce::Colour (0xff1d0b3a) : juce::Colour (0xff0e0e11));
        if (t.retro) g.fillRect (hr); else g.fillRoundedRectangle (hr, 12.0f);
        if (t.retro)
        {
            g.setColour (juce::Colour (0x2eff78c8));
            for (int y = (int) hr.getY(); y < (int) hr.getBottom(); y += 5) for (int x = (int) hr.getX() + (y / 5 % 2) * 2; x < (int) hr.getRight(); x += 5) g.fillRect (x, y, 1, 1);
        }
        const float bpm = juce::jmax (20.0f, proc.uiBpm.load()), ppq = juce::jmax (0.0f, proc.uiPpq.load());
        const float sec = ppq * 60.0f / bpm;
        const int m = (int) (sec / 60), s = (int) sec % 60;
        const juce::String clock = juce::String (m).paddedLeft ('0', 2) + ":" + juce::String (s).paddedLeft ('0', 2);
        g.setFont (t.retro ? fontPixel (22.0f) : fontNum (32.0f));
        if (t.retro) { g.setColour (t.accent); g.drawText (clock, hr.reduced (12, 8).translated (3, 3).withHeight (30), juce::Justification::centredLeft); }
        g.setColour (juce::Colours::white);
        g.drawText (clock, hr.reduced (12, 8).withHeight (30), juce::Justification::centredLeft);
        // 별 (LEAP LEVEL)
        const int chainBits = proc.uiChain.load();
        int lv = 0;
        for (int b = 1; b < 7; ++b) if (chainBits & (1 << b)) ++lv;
        if (proc.getParam (ID::chaos) > 30 || proc.getParam (ID::spike) > 30) ++lv;
        { const auto pts = proc.points.get (1); int j = 0; for (size_t i = 1; i < pts.size(); ++i) if (std::abs (pts[i].y - pts[i - 1].y) > 0.5f) ++j; if (j > 4) ++lv; }
        lv = juce::jmin (6, lv);
        for (int i = 0; i < 6; ++i) drawPixelStar (g, { hr.getX() + 12 + i * 24.0f, hr.getY() + 46, 20, 20 }, i < lv);
        g.setFont (fontUi (12.0f));
        g.setColour (t.retro ? t.soft : t.sub);
        const float st = proc.uiSemis.load();
        const int bar = (int) (ppq / 4) + 1, beat = (int) std::fmod (ppq, 4.0f) + 1;
        g.setFont (t.retro ? fontPixel (6.5f) : fontNum (11.0f));
        g.drawText ((st > 0 ? "+" : "") + juce::String (juce::roundToInt (st)) + "ST  " + juce::String (bar) + "." + juce::String (beat) + "  " + juce::String (juce::roundToInt (bpm)) + "BPM",
                    hr.reduced (12, 0).withTop (hr.getY() + 72).withHeight (18), juce::Justification::centredLeft, true);
    }
    {
        // 게이지
        const auto ga = gaugeArea.toFloat();
        const float db = juce::Decibels::gainToDecibels (level, -60.0f);
        const float lv = juce::jlimit (0.0f, 1.0f, (db + 48.0f) / 48.0f);
        const int n = 15, lit = juce::roundToInt (lv * n);
        for (int i = 0; i < n; ++i)
        {
            const float a = juce::degreesToRadians (-100.0f + 200.0f * i / (n - 1));
            const float x = ga.getCentreX() + std::sin (a) * 56, y = ga.getY() + 72 - std::cos (a) * 56;
            juce::Path p; p.addRectangle (-4, -7, 8, 14);
            p.applyTransform (juce::AffineTransform::rotation (a).translated (x, y));
            g.setColour (i < lit ? (i > 11 ? (t.retro ? t.deep : juce::Colours::white) : t.accent) : t.knobOff);
            g.fillPath (p);
        }
        g.setColour (t.retro ? t.sub : juce::Colour (0xff62626b));
        g.setFont (t.retro ? fontPixel (7.0f) : fontNum (11.0f));
        g.drawText ("LEVEL", ga.withY (ga.getY() + 54).withHeight (14), juce::Justification::centred);
        const juce::String dbt = level < 0.0005f ? "-INF DB" : juce::String (db, 1) + " DB";
        const auto dr = juce::Rectangle<float> (ga.getCentreX() - 55, ga.getY() + 78, 110, 18);
        if (t.retro) { g.setColour (t.lcdBg); g.fillRect (dr); g.setColour (t.soft); g.drawRect (dr, 1.5f); }
        g.setColour (t.lcdInk);
        g.drawText (dbt, dr, juce::Justification::centred);
        // PWR
        const auto pw = powerArea.toFloat();
        const int segs = 18, litP = juce::roundToInt (lv * segs);
        for (int i = 0; i < segs; ++i)
        {
            g.setColour (i < litP ? t.accent : t.knobOff);
            g.fillRect (pw.getX(), pw.getBottom() - 16 - (i + 1) * 9.0f, pw.getWidth(), 7.0f);
        }
        g.setColour (t.retro ? t.accent : juce::Colour (0xff76767f));
        g.setFont (t.retro ? fontPixel (6.0f) : fontNum (10.0f));
        g.drawText ("PWR", pw.withTop (pw.getBottom() - 12), juce::Justification::centred);
    }

    // CHAIN
    ttl ("CHAIN", chainCard.getX() + 16, chainCard.getY() + 12);
    g.setFont (fontUi (12.0f));
    g.setColour (t.retro ? t.sub : juce::Colour (0xff76767f));
    g.drawText (T ("눌러서 켜고 끄기", "Tap to switch on/off"), chainCard.getX() + 110, chainCard.getY() + 12, 260, 26, juce::Justification::centredLeft);
    g.drawFittedText (T ("신호는 찹 → 피치 → 딜레이·스플릿 → 그릿 → 그레인 → FX → 펀치 순서로 흘러요.", "Order: chop → pitch → delay/split → grit → grain → FX → punch."),
                chainCard.getX() + 16, chainCard.getBottom() - 42, chainCard.getWidth() - 32, 32, juce::Justification::centredLeft, 2);

    // 탭 표시 점 (켜짐/꺼짐)
    if (! bigView)
        for (int i = 0; i < 8; ++i)
        {
            const char* sp = pages[i]->stageParam();
            if (sp == nullptr) continue;
            const auto b = tabBtns[i]->getBounds().toFloat();
            const bool on = proc.getParam (sp) > 0.5f;
            g.setColour (on ? t.accent : t.knobOff);
            if (t.retro) g.fillRect (b.getRight() - 12, b.getY() + 6, 6.0f, 6.0f); else g.fillEllipse (b.getRight() - 12, b.getY() + 6, 6.0f, 6.0f);
        }
}

void MainPanel::paintOverChildren (juce::Graphics& g)
{
    const auto& t = theme();
    // 로고
    {
        const int hop = hopFrames > 0 ? (int) (std::sin ((10 - hopFrames) / 10.0f * juce::MathConstants<float>::pi) * 8.0f) : 0;
        if (t.retro)
        {
            g.setFont (fontPixel (30.0f));
            const juce::String letters = "PINKLEAP";
            const int dy[] = { 0, 0, 0, 0, 0, -4, -7, -3 };
            float x = 24.0f;
            for (int i = 0; i < 8; ++i)
            {
                if (i == 4) x += 18.0f;
                const juce::String ch = letters.substring (i, i + 1);
                const float y = 22.0f + (float) dy[i] - (i >= 4 ? (float) hop : 0.0f);
                g.setColour (t.shadow); g.drawText (ch, juce::Rectangle<float> (x + 3, y + 3, 34, 34), juce::Justification::centredLeft);
                if (i >= 4) { g.setColour (juce::Colours::white); g.drawText (ch, juce::Rectangle<float> (x - 2, y - 2, 34, 34), juce::Justification::centredLeft); }
                g.setColour (i >= 4 ? t.accent : juce::Colours::white);
                g.drawText (ch, juce::Rectangle<float> (x, y, 34, 34), juce::Justification::centredLeft);
                x += 31.0f;
            }
        }
        else
        {
            auto lf = fontLogo (27.0f).withExtraKerningFactor (0.02f);
            g.setFont (lf);
            g.setColour (juce::Colours::white); g.drawText ("PINK", 24, 20, 140, 40, juce::Justification::centredLeft);
            const int pw = (int) juce::GlyphArrangement::getStringWidth (lf, "PINK") + 13;
            g.setColour (t.accent); g.drawText ("LEAP", 24 + pw, 20 - hop / 2, 160, 40, juce::Justification::centredLeft);
        }
        g.setFont (fontUi (13.0f));
        g.setColour (t.retro ? t.soft : t.sub);
        g.drawText (T ("한 칸씩, 한 옥타브씩 뛰어오르는 피치", "Pitch that leaps, octave by octave"), 24, 66, 420, 18, juce::Justification::centredLeft);
        if (t.retro) { g.setColour (t.shadow); g.drawText (presetDesc, 472, 64, 600, 18, juce::Justification::centredLeft, true); }
        g.setColour (t.retro ? juce::Colours::white : t.sub);
        g.drawText (presetDesc, 470, 62, 600, 18, juce::Justification::centredLeft, true);
        g.setFont (t.retro ? fontPixel (8.0f) : fontNum (11.0f));
        g.drawText ("VER 3.0", 1136, 90, 120, 14, juce::Justification::centredRight);
    }

    // 선택된 탭 강조 (프리셋 목록이 열려 있으면 가리지 않게 생략)
    if (! bigView && ! presetPanel.isVisible())
    {
        const auto b = tabBtns[tab]->getBounds().toFloat();
        g.setColour (t.accent);
        if (t.retro) g.fillRect (b.getX(), b.getBottom() + 1, b.getWidth(), 4.0f);
        else g.fillRect (b.getX() + 8, b.getBottom() - 2, b.getWidth() - 16, 2.0f);
    }
    if (toastFrames > 0)
    {
        const float a = juce::jmin (1.0f, toastFrames / 10.0f);
        const auto r = curveCard.toFloat().withTrimmedTop (110).withHeight (110);
        g.setFont (t.retro ? fontPixel (30.0f) : fontNum (40.0f));
        if (t.retro)
        {
            g.setColour (t.shadow.withAlpha (a)); g.drawText (toastBig, r.translated (5, 5).withHeight (50), juce::Justification::centred);
            g.setColour (juce::Colours::white.withAlpha (a)); g.drawText (toastBig, r.translated (-2, -2).withHeight (50), juce::Justification::centred);
            g.setColour (t.accent.withAlpha (a));
        }
        else g.setColour (juce::Colours::white.withAlpha (a));
        g.drawText (toastBig, r.withHeight (50), juce::Justification::centred);
        g.setFont (fontUi (18.0f));
        g.setColour ((t.retro ? juce::Colours::white : t.accent).withAlpha (a));
        g.drawText (toastSmall, r.withTrimmedTop (56).withHeight (26), juce::Justification::centred);
    }
}

void MainPanel::resized()
{
    scene.setBounds (0, 0, baseW, 170);
    prevBtn.setBounds (470, 20, 38, 36);
    nameBtn.setBounds (514, 20, 500, 36);
    nextBtn.setBounds (1020, 20, 38, 36);
    langSeg.setBounds (1136, 20, 120, 28);
    themeSeg.setBounds (1136, 54, 120, 28);
    presetPanel.setBounds (20, 150, 1240, 625);

    curveCard = bigView ? juce::Rectangle<int> (20, 180, 830, 850) : juce::Rectangle<int> (20, 180, 830, 440);
    masterCard = { 860, 180, 400, 262 };
    chainCard = { 860, 450, 400, 170 };
    tabCard = { 20, 680, 1240, 350 };

    const int cx = curveCard.getX() + 16, cy = curveCard.getY() + 12;
    modeSeg.setBounds (cx + 104, cy, modeSeg.preferredWidth(), 28);
    lockSeg.setBounds (modeSeg.getRight() + 70, cy, lockSeg.preferredWidth(), 28);
    lenSeg.setBounds (curveCard.getRight() - 16 - lenSeg.preferredWidth(), cy, lenSeg.preferredWidth(), 28);
    const int curveH = bigView ? 710 : 300;
    curve.setBounds (cx, cy + 40, curveCard.getWidth() - 32, curveH);
    const int ty = curve.getBottom() + 10;
    int x = cx;
    for (auto* tl : tools) { const int w = (int) juce::GlyphArrangement::getStringWidth (fontUi (12.5f), T ("크게 보기", "Normal view")) + 30; tl->setBounds (x, ty, juce::jmax (w, 76), 30); x += tl->getWidth() + 6; }
    snapSeg.setBounds (curveCard.getRight() - 16 - snapSeg.preferredWidth(), ty, snapSeg.preferredWidth(), 30);
    shapeSeg.setBounds (cx + 80, ty + 38, shapeSeg.preferredWidth(), 28);
    applyAll.setBounds (shapeSeg.getRight() + 8, ty + 38, 100, 28);

    hudArea = { masterCard.getX() + 16, masterCard.getY() + 46, 210, 96 };
    gaugeArea = { hudArea.getRight() + 8, masterCard.getY() + 40, 130, 100 };
    powerArea = { masterCard.getRight() - 46, masterCard.getY() + 40, 30, 196 };
    mixKnob->setBounds (masterCard.getX() + 30, masterCard.getY() + 150, 84, 100);
    outKnob->setBounds (masterCard.getX() + 130, masterCard.getY() + 150, 84, 100);

    x = chainCard.getX() + 16;
    int y = chainCard.getY() + 48;
    for (int ci = 0; ci < chain.size(); ++ci)
    {
        auto* c = chain[ci];
        const int w = (int) juce::GlyphArrangement::getStringWidth (fontUi (13.0f), chainNames[ci]) + 40;
        if (x + w > chainCard.getRight() - 16) { x = chainCard.getX() + 16; y += 38; }
        c->setBounds (x, y, juce::jmax (84, w), 32);
        x += c->getWidth() + 6;
    }

    const int tabW = (1240 - 7 * 8) / 8;
    for (int i = 0; i < 8; ++i) { tabBtns[i]->setBounds (20 + i * (tabW + 8), 634, tabW, 34); tabBtns[i]->setVisible (! bigView); }
    for (int i = 0; i < pages.size(); ++i)
    {
        pages[i]->setBounds (tabCard.reduced (18, 14));
        stageChips[i]->setBounds (tabCard.getRight() - 18 - 72, tabCard.getY() + 12, 72, 28);
    }
}

//==============================================================================
PitchDriftEditor::PitchDriftEditor (PitchDriftProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    setRetro (p.uiTheme != "modern");
    rebuild();
    setResizable (true, true);
    setResizeLimits (MainPanel::baseW * 5 / 10, MainPanel::baseH * 5 / 10, MainPanel::baseW * 3 / 2, MainPanel::baseH * 3 / 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) MainPanel::baseW / MainPanel::baseH);
    setSize (MainPanel::baseW * 3 / 4, MainPanel::baseH * 3 / 4);
}

PitchDriftEditor::~PitchDriftEditor() = default;

void PitchDriftEditor::rebuild()
{
    if (panel != nullptr) removeChildComponent (panel.get());
    panel = std::make_unique<MainPanel> (proc);
    panel->onRebuild = [this] { rebuild(); };
    addAndMakeVisible (*panel);
    panel->setBounds (0, 0, MainPanel::baseW, MainPanel::baseH);
    resized();
}

void PitchDriftEditor::resized()
{
    if (panel == nullptr) return;
    const float s = (float) getWidth() / (float) MainPanel::baseW;
    panel->setTransform (juce::AffineTransform::scale (s));
}
