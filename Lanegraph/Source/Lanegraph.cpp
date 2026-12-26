#include "Lanegraph.h"

using namespace LG;

namespace
{
    constexpr double tau = juce::MathConstants<double>::twoPi;
    inline bool isBlack (int n) noexcept { const int k = n % 12; return k == 1 || k == 3 || k == 6 || k == 8 || k == 10; }
    inline double mtof (int n) noexcept { return 440.0 * std::pow (2.0, (n - 69) / 12.0); }
    const char* const noteNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    juce::String nname (int n) { return juce::String (noteNames[n % 12]) + juce::String (n / 12 - 1); }

    juce::Font mono (float size, bool bold)
    {
        return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), size, bold ? juce::Font::bold : juce::Font::plain));
    }

    const char* const laneNames[] = { "KICK", "SNR", "HAT", "BASS", "CHRD", "LEAD", "FX" };
}

//==============================================================================
const std::vector<Palette>& LG::palettes()
{
    //                name           bg        paper     ink       sub       line      faint     past      accent    onAccent  keyW      keyB      road      row
    static const std::vector<Palette> p {
        { "Paper",       0xffdcdcd9, 0xffececea, 0xff111111, 0xff8a8a86, 0xffc9c9c5, 0xffb4b4b0, 0xff9d9d99, 0xffe1261c, 0xffffffff, 0xfff7f7f5, 0xff111111, 0xffe4e4e1, 0xffe2e2df },
        { "Night",       0xff050506, 0xff0e0e10, 0xfff2f2f2, 0xff6c6c72, 0xff26262b, 0xff3a3a40, 0xff55555c, 0xffff3b30, 0xffffffff, 0xffd8d8dc, 0xff0e0e10, 0xff17171a, 0xff141417 },
        { "Blueprint",   0xff07214d, 0xff0b2a5b, 0xffe6f0ff, 0xff7f9cc9, 0xff1d3f78, 0xff2c5291, 0xff4a6aa0, 0xffffd23f, 0xff0b2a5b, 0xffdbe7ff, 0xff0b2a5b, 0xff103364, 0xff0f3060 },
        { "Pink Leap",   0xffffd9e8, 0xfffff3f8, 0xff3a0d22, 0xffb0708c, 0xfff3c6d8, 0xffe8a9c2, 0xffd796b0, 0xffff4f97, 0xffffffff, 0xffffffff, 0xff3a0d22, 0xffffe6f0, 0xfffde5ef },
        { "Pink Night",  0xff09090b, 0xff131317, 0xfff2f2f5, 0xff6b6b74, 0xff232329, 0xff34343c, 0xff4a4a54, 0xffff4f97, 0xff0b0b0d, 0xffe6e6ea, 0xff09090b, 0xff1a1a1f, 0xff17171b },
        { "Mint",        0xffcfe6dc, 0xffe9f4ef, 0xff0f2a24, 0xff6f8f85, 0xffc3ddd3, 0xffa9cbbe, 0xff8fb3a6, 0xff00a37a, 0xffffffff, 0xfff8fcfa, 0xff0f2a24, 0xffdcefe7, 0xffdfeee8 },
        { "Amber CRT",   0xff0a0700, 0xff120c02, 0xffffb000, 0xff8a6200, 0xff2a1d03, 0xff3d2a05, 0xff6b4c08, 0xffff5a1f, 0xff120c02, 0xffffd27a, 0xff1a1203, 0xff1c1404, 0xff171003 },
        { "Ink Blue",    0xfff4f4f2, 0xffffffff, 0xff141414, 0xff8c8c8c, 0xffdedede, 0xffbdbdbd, 0xffa8a8a8, 0xff1f4bff, 0xffffffff, 0xffffffff, 0xff141414, 0xfff0f0ee, 0xfff3f3f1 },
        { "Ocean",       0xff04161f, 0xff06202b, 0xff8fd3ff, 0xff3f7389, 0xff0f3442, 0xff1b4a5c, 0xff2a5d72, 0xffff5c8a, 0xffffffff, 0xffcfeeff, 0xff06202b, 0xff0a2a37, 0xff082532 },
        { "Lime",        0xff111111, 0xff1a1a1a, 0xffe8e8e8, 0xff777777, 0xff2b2b2b, 0xff3d3d3d, 0xff555555, 0xffc6ff00, 0xff111111, 0xffe8e8e8, 0xff111111, 0xff222222, 0xff1f1f1f },
        { "Sunset",      0xff2b1055, 0xff3a1670, 0xffffe3f1, 0xffb48ad6, 0xff52278f, 0xff6a35b0, 0xff8a5cc4, 0xffff9f1c, 0xff2b1055, 0xfffff1e0, 0xff2b1055, 0xff45198a, 0xff401780 },
    };
    return p;
}

//==============================================================================
LanegraphView::LanegraphView (WaveScopeProcessor& p) : processor (p)
{
    ridge.assign (ridgeN, std::vector<float> (ridgeB, 0.0f));
    setOpaque (true);
}

const Palette& LanegraphView::pal() const
{
    const auto& ps = palettes();
    return ps[(size_t) juce::jlimit (0, (int) ps.size() - 1, processor.view.palette.load())];
}

//==============================================================================
void LanegraphView::tick (const std::vector<float>& hL, const std::vector<float>& hR, int writePos, int mask,
                          int newSamples, double ppq, double bpm, bool playing, bool hasPpq, int beatsPerBar, double sr)
{
    bpmNow = bpm > 1.0 ? bpm : 120.0;
    srNow = sr > 0 ? sr : 48000.0;
    bpb = juce::jlimit (1, 16, beatsPerBar);

    const bool host = playing && hasPpq;
    const double expected = lastBeat + (double) juce::jmax (0, newSamples) / srNow * bpmNow / 60.0;
    if (host)
    {
        beat = ppq;
        if (! hostClock || beat < lastBeat - 0.25 || beat > expected + 2.0)
        {
            ++pass;               // 새로 재생 시작 / 루프 / 위치 이동
            sweepFrom = beat - 0.25;
        }
    }
    else
    {
        beat = expected;          // 멈춰 있을 때는 자체 시계
        if (hostClock) { ++pass; sweepFrom = beat - 0.25; }
    }
    hostClock = host;
    playingNow = playing;

    // MIDI
    NoteEvent e;
    while (processor.noteFifo.pop (e))
    {
        const double t = (e.hasPpq && hostClock) ? e.ppq : beat;
        if (e.on && e.vel > 0) addNote (t, e.note, 0);
        else                   endNote (t, e.note, 0);
        midiLastBeat = beat;
    }
    const bool wasMidi = midiActive;
    midiActive = beat - midiLastBeat < 16.0 || std::any_of (notes.begin(), notes.end(), [] (const TNote& n) { return n.src == 0 && n.live; });
    if (midiActive && ! wasMidi)
        for (auto& n : notes) if (n.src == 1 && n.live) { n.live = false; n.end = beat; }

    if (newSamples > 0)
        analyse (hL, hR, writePos, mask, newSamples, srNow);

    sweep();

    // 메모리 정리
    const double keepBehind = hostClock ? 512.0 : 48.0;
    notes.erase (std::remove_if (notes.begin(), notes.end(), [&] (const TNote& n) { return ! n.live && std::abs (n.start - beat) > keepBehind; }), notes.end());
    events.erase (std::remove_if (events.begin(), events.end(), [&] (const TEvent& v) { return ! v.open && std::abs (v.t - beat) > keepBehind; }), events.end());
    if (notes.size() > 6000) notes.erase (notes.begin(), notes.begin() + 1000);
    if (events.size() > 6000) events.erase (events.begin(), events.begin() + 1000);
    for (auto it = aux.begin(); it != aux.end();)
        it = std::abs ((double) it->first / 4.0 - beat) > keepBehind ? aux.erase (it) : std::next (it);

    lastBeat = beat;
    ++frame;
    repaint();
}

void LanegraphView::addNote (double t, int n, int src)
{
    // 이전 재생에서 기록된 같은 음은 새 기록으로 바꿈
    notes.erase (std::remove_if (notes.begin(), notes.end(), [&] (const TNote& o)
                 { return o.note == n && o.src == src && o.pass != pass && std::abs (o.start - t) < 0.12; }), notes.end());
    TNote nn;
    nn.start = t; nn.note = n; nn.pass = pass; nn.src = src; nn.live = true;
    nn.cls = n < 48 ? 3 : 5;
    int together = 0;
    for (auto& o : notes)
        if (o.pass == pass && o.note >= 48 && o.note <= 84 && std::abs (o.start - t) < 0.06) ++together;
    if (n >= 48 && n <= 84 && together >= 2)
    {
        nn.cls = 4;
        for (auto& o : notes)
            if (o.pass == pass && o.note >= 48 && o.note <= 84 && std::abs (o.start - t) < 0.06) o.cls = 4;
    }
    notes.push_back (nn);
}

void LanegraphView::endNote (double t, int n, int src)
{
    for (auto it = notes.rbegin(); it != notes.rend(); ++it)
        if (it->live && it->note == n && it->src == src)
        {
            it->live = false;
            it->end = juce::jmax (it->start + 0.03, t);
            return;
        }
}

void LanegraphView::sweep()
{
    // 재생 위치가 지나간 곳에서, 이번 재생에 다시 나오지 않은 지난 기록은 지움 (편집 반영)
    const double to = beat - 0.25;
    if (! hostClock || to <= sweepFrom) return;
    const double from = sweepFrom;
    notes.erase (std::remove_if (notes.begin(), notes.end(), [&] (const TNote& n)
                 { return n.pass != pass && ! n.live && n.start > from && n.start <= to; }), notes.end());
    events.erase (std::remove_if (events.begin(), events.end(), [&] (const TEvent& v)
                  { return v.pass != pass && ! v.open && v.t > from && v.t <= to; }), events.end());
    sweepFrom = to;
}

//==============================================================================
void LanegraphView::analyse (const std::vector<float>& hL, const std::vector<float>& hR, int writePos, int mask, int newSamples, double sr)
{
    // 최근 샘플로 FFT
    float peak = 0.0f, rms = 0.0f;
    for (int i = 0; i < fftSize; ++i)
    {
        const int idx = (writePos - fftSize + i) & mask;
        const float v = 0.5f * (hL[(size_t) idx] + hR[(size_t) idx]);
        fftBuf[(size_t) i] = v;
        if (i >= fftSize - juce::jmin (newSamples, fftSize)) { peak = juce::jmax (peak, std::abs (v)); rms += v * v; }
    }
    rms = std::sqrt (rms / (float) juce::jmax (1, juce::jmin (newSamples, fftSize)));
    for (size_t i = (size_t) fftSize; i < fftBuf.size(); ++i) fftBuf[i] = 0.0f;
    window.multiplyWithWindowingTable (fftBuf.data(), (size_t) fftSize);
    fft.performFrequencyOnlyForwardTransform (fftBuf.data());
    const float norm = 1.0f / ((float) fftSize * 0.25f);
    for (size_t i = 0; i < mag.size(); ++i) mag[i] = fftBuf[i] * norm;

    const double binHz = sr / fftSize;
    auto magAt = [&] (double f) { const int b = (int) std::round (f / binHz); return (b > 0 && b < (int) mag.size()) ? juce::jmax (mag[(size_t) b], mag[(size_t) b - 1] * 0.7f) : 0.0f; };
    auto band = [&] (double a, double b) { float s = 0; for (int k = juce::jmax (1, (int) (a / binHz)); k <= juce::jmin ((int) mag.size() - 1, (int) (b / binHz)); ++k) s += mag[(size_t) k]; return s; };

    // 벡터
    for (int i = 0; i < 512; ++i)
    {
        const int idx = (writePos - 1024 + i * 2) & mask;
        vecL[(size_t) i] = hL[(size_t) idx];
        vecR[(size_t) i] = hR[(size_t) idx];
    }

    // 드럼: 새로 들어온 샘플만 짧게 대역 필터로 보고 에너지 급증을 찾음 (긴 FFT는 어택을 뭉갬)
    if (filtRate != sr)
    {
        drumFilt[0].setCoefficients (juce::IIRCoefficients::makeLowPass (sr, 120.0));
        drumFilt[1].setCoefficients (juce::IIRCoefficients::makeBandPass (sr, 2500.0, 0.8));
        drumFilt[2].setCoefficients (juce::IIRCoefficients::makeHighPass (sr, 7000.0));
        for (auto& f : drumFilt) f.reset();
        filtRate = sr;
    }
    const int nNew = juce::jmin (newSamples, (int) scratch.size());
    float bands[3] {};
    for (int k = 0; k < 3; ++k)
    {
        for (int i = 0; i < nNew; ++i)
        {
            const int idx = (writePos - nNew + i) & mask;
            scratch[(size_t) i] = 0.5f * (hL[(size_t) idx] + hR[(size_t) idx]);
        }
        drumFilt[k].processSamples (scratch.data(), nNew);
        double e = 0;
        for (int i = 0; i < nNew; ++i) e += scratch[(size_t) i] * scratch[(size_t) i];
        bands[k] = (float) (e / juce::jmax (1, nNew));
    }
    bool hitAny = false;
    for (int k = 0; k < 3; ++k)
    {
        const float v = bands[k];
        if (v > prevBand[k] * 1.6f && v > avgBand[k] * 1.8f && v > 1.0e-6f && (beat - lastHit[k] > 0.2 || beat < lastHit[k]))
        {
            events.erase (std::remove_if (events.begin(), events.end(), [&] (const TEvent& o)
                          { return o.kind == k && o.pass != pass && std::abs (o.t - beat) < 0.12; }), events.end());
            events.push_back ({ beat, 0.15, k, pass, false });
            lastHit[k] = (float) beat;
            hitAny = true;
        }
        avgBand[k] = avgBand[k] * 0.95f + v * 0.05f;
        prevBand[k] = v;
    }

    // FX (라이저·크래시처럼 고음 잡음이 갑자기 커짐)
    const float noise = band (5000, 14000);
    noiseFast = noiseFast * 0.7f + noise * 0.3f;
    noiseSlow = noiseSlow * 0.995f + noise * 0.005f;
    const bool cond = noiseFast > noiseSlow * 3.0f && noiseFast > 4.0e-3f;
    if (cond && ! fxOn) { events.push_back ({ beat, 0.05, 3, pass, true }); fxOn = true; }
    else if (cond && fxOn) { for (auto it = events.rbegin(); it != events.rend(); ++it) if (it->kind == 3 && it->open) { it->d = beat - it->t; break; } }
    else if (! cond && fxOn)
    {
        fxOn = false;
        for (auto it = events.rbegin(); it != events.rend(); ++it)
            if (it->kind == 3 && it->open)
            {
                it->open = false;
                if (it->d < 0.25) events.erase (std::next (it).base());
                break;
            }
    }

    // 16분음표 칸 (파형 · 대역 줄)
    {
        const long long slot = (long long) std::floor (beat * 4.0);
        auto& a = aux[slot];
        if (a.pass != pass) a = Aux { 0, 0, 0, 0, 0, pass };
        a.peak = juce::jmax (a.peak, peak);
        a.bass = juce::jmax (a.bass, band (40, 250));
        a.inst = juce::jmax (a.inst, band (250, 4000));
        if (hitAny) a.dr = 1.0f;
        if (fxOn) a.fx = 1.0f;
    }

    // 음 (MIDI가 없을 때만 소리로 추정)
    if (! midiActive)
    {
        std::array<float, 61> sal {};
        float mx = 1.0e-9f;
        for (int n = 36; n <= 96; ++n)
        {
            float s = 0;
            for (int h = 1; h <= 4; ++h) { const double f = mtof (n) * h; if (f > sr * 0.5) break; s += magAt (f) / (float) h; }
            sal[(size_t) (n - 36)] = s;
            mx = juce::jmax (mx, s);
        }
        std::vector<std::pair<float, int>> picks;
        for (int i = 0; i < 61; ++i)
        {
            const float s = sal[(size_t) i];
            if (rms > 1.0e-3f && s > mx * 0.42f && s > 4.0e-3f && s >= (i > 0 ? sal[(size_t) i - 1] : 0.0f) && s >= (i < 60 ? sal[(size_t) i + 1] : 0.0f))
                picks.push_back ({ s, 36 + i });
        }
        std::sort (picks.begin(), picks.end(), [] (auto& a, auto& b) { return a.first > b.first; });
        if (picks.size() > 6) picks.resize (6);
        bool on[128] {};
        for (auto& pk : picks) on[pk.second] = true;
        for (int n = 36; n <= 96; ++n)
        {
            const bool live = std::any_of (notes.begin(), notes.end(), [&] (const TNote& o) { return o.live && o.src == 1 && o.note == n; });
            if (on[n]) { miss[n] = 0; if (! live && ++cand[n] >= 2) addNote (beat, n, 1); }
            else       { cand[n] = 0; if (live && ++miss[n] >= 3) endNote (beat, n, 1); }
        }
    }

    // 산맥 스펙트럼
    if (frame % 2 == 0)
    {
        std::vector<float> line ((size_t) ridgeB, 0.0f);
        for (int i = 0; i < ridgeB; ++i)
        {
            const double f0 = 45.0 * std::pow (13000.0 / 45.0, (double) i / ridgeB), f1 = 45.0 * std::pow (13000.0 / 45.0, (double) (i + 1) / ridgeB);
            float m = 0;
            for (int k = (int) (f0 / binHz); k <= juce::jmax ((int) (f0 / binHz), (int) (f1 / binHz)) && k < (int) mag.size(); ++k) m = juce::jmax (m, mag[(size_t) k]);
            const float db = 20.0f * std::log10 (m + 1.0e-9f);
            line[(size_t) i] = juce::jlimit (0.0f, 1.0f, (db + 100.0f) / 75.0f + (float) i / ridgeB * 0.25f);
        }
        for (int k = 0; k < 2; ++k)
            for (int i = 1; i < ridgeB - 1; ++i) line[(size_t) i] = (line[(size_t) i - 1] + line[(size_t) i] * 2 + line[(size_t) i + 1]) * 0.25f;
        ridge.insert (ridge.begin(), std::move (line));
        ridge.pop_back();
    }
}

//==============================================================================
bool LanegraphView::sounding (const TNote& n) const noexcept
{
    return n.live ? n.start <= beat + 0.02 : (beat >= n.start && beat < n.end);
}

void LanegraphView::panelFrame (juce::Graphics& g, juce::Rectangle<float> r, const char* title)
{
    const auto& p = pal();
    g.setColour (juce::Colour (p.ink));
    g.drawRect (r, 1.0f);
    label (g, title, r.getX() + 8, r.getY() + 6, juce::Colour (p.ink), 10.0f, true);
}

void LanegraphView::label (juce::Graphics& g, const juce::String& s, float x, float y, juce::Colour c, float size, bool bold)
{
    g.setColour (c);
    g.setFont (mono (size, bold));
    g.drawSingleLineText (s, juce::roundToInt (x), juce::roundToInt (y + size));
}

void LanegraphView::paint (juce::Graphics& g)
{
    const auto& p = pal();
    g.fillAll (juce::Colour (p.bg));
    g.addTransform (juce::AffineTransform::scale (scale()).translated (offsetX(), 0.0f));
    drawHeader (g);
    g.setColour (juce::Colour (p.paper));
    g.fillRect (0.0f, 60.0f, (float) baseW, (float) baseH - 60.0f);
    drawVector   (g, { 0, 60, 250, 200 });
    drawSpectrum (g, { 250, 60, 750, 200 });
    drawRoll     (g, { 0, 260, 1000, 470 });
    drawAux      (g, { 0, 730, 520, 240 });
    drawLanes    (g, { 520, 730, 480, 240 });
    drawKeys     (g, { 0, 970, 1000, 270 });
    g.setColour (juce::Colour (p.ink));
    g.drawRect (juce::Rectangle<float> (0.5f, 60.5f, (float) baseW - 1.0f, (float) baseH - 61.0f), 1.5f);
}

void LanegraphView::drawHeader (juce::Graphics& g)
{
    const auto& p = pal();
    const auto ink = juce::Colour (p.ink), acc = juce::Colour (p.accent);
    g.setColour (acc);
    g.fillRect (14.0f, 20.0f, 14.0f, 14.0f);
    g.setColour (ink);
    g.setFont (juce::Font (juce::FontOptions (28.0f, juce::Font::bold)).withExtraKerningFactor (-0.03f));
    g.drawSingleLineText ("LANEGRAPH", 36, 36);
    label (g, midiActive ? "SOURCE  MIDI" : "SOURCE  AUDIO ~", 36, 40, midiActive ? ink : acc, 9.0f, true);

    // 색 조합
    const auto& ps = palettes();
    swatches.clear();
    const float sx = 330.0f, sz = 20.0f;
    for (int i = 0; i < (int) ps.size(); ++i)
    {
        const juce::Rectangle<float> r (sx + (float) i * (sz + 6.0f), 12.0f, sz, sz);
        swatches.push_back (r);
        g.setColour (juce::Colour (ps[(size_t) i].paper));
        g.fillRect (r);
        g.setColour (juce::Colour (ps[(size_t) i].accent));
        g.fillRect (r.withTrimmedLeft (sz * 0.5f).withTrimmedTop (sz * 0.5f));
        g.setColour (juce::Colour (ps[(size_t) i].ink));
        g.fillRect (r.getX() + 3, r.getY() + 3, sz * 0.35f, 2.0f);
        g.setColour (i == processor.view.palette.load() ? acc : ink.withAlpha (0.35f));
        g.drawRect (r.expanded (i == processor.view.palette.load() ? 2.0f : 0.0f), i == processor.view.palette.load() ? 2.0f : 1.0f);
    }
    label (g, juce::String ("COLOR  ") + p.name, sx, 40, juce::Colour (p.sub), 9.0f, true);

    // 창 크기 버튼
    sizeBtns.clear();
    const char* sizeNames[] { "S", "M", "L", "XL" };
    label (g, "SIZE", 706, 40, juce::Colour (p.sub), 9.0f, true);
    for (int i = 0; i < 4; ++i)
    {
        const juce::Rectangle<float> b (706.0f + (float) i * 38.0f, 14.0f, 34.0f, 22.0f);
        sizeBtns.push_back (b);
        g.setColour (ink.withAlpha (0.6f));
        g.drawRect (b, 1.0f);
        g.setFont (mono (10.0f, true));
        g.setColour (ink);
        g.drawText (sizeNames[i], b, juce::Justification::centred);
    }

    scopeBtn = { 872.0f, 14.0f, 112.0f, 32.0f };
    g.setColour (ink);
    g.drawRect (scopeBtn, 1.5f);
    g.setFont (mono (11.0f, true));
    g.drawText ("< SCOPE", scopeBtn, juce::Justification::centred);
}

//==============================================================================
void LanegraphView::drawVector (juce::Graphics& g, juce::Rectangle<float> r)
{
    const auto& p = pal();
    panelFrame (g, r, "01 VECTOR");
    const float cx = r.getCentreX(), cy = r.getY() + 92, rad = 62;
    g.setColour (juce::Colour (p.line));
    g.drawLine (cx - rad, cy, cx + rad, cy, 1.0f);
    g.drawLine (cx, cy - rad, cx, cy + rad, 1.0f);
    label (g, "L", cx - rad * 0.75f, r.getY() + 24, juce::Colour (p.sub));
    label (g, "R", cx + rad * 0.7f, r.getY() + 24, juce::Colour (p.sub));
    double sLR = 0, sLL = 0, sRR = 0, sM = 0, sS = 0;
    g.setColour (juce::Colour (p.ink));
    for (int i = 0; i < 512; ++i)
    {
        const float l = vecL[(size_t) i], rr = vecR[(size_t) i];
        sLR += l * rr; sLL += l * l; sRR += rr * rr; sM += (l + rr) * (l + rr); sS += (l - rr) * (l - rr);
        const float x = cx + (rr - l) * rad * 1.7f, y = cy - (l + rr) * rad * 1.2f;
        if (std::abs (x - cx) < rad + 8 && std::abs (y - cy) < rad + 8) g.fillRect (x, y, 1.3f, 1.3f);
    }
    const float corr = (float) (sLR / std::sqrt (sLL * sRR + 1e-12)), width = (float) (sS / (sM + sS + 1e-12) * 100.0);
    const float bal = (float) ((std::sqrt (sRR) - std::sqrt (sLL)) / (std::sqrt (sRR) + std::sqrt (sLL) + 1e-9));
    corrS += (corr - corrS) * 0.1f; widthS += (width - widthS) * 0.1f; balS += (bal - balS) * 0.1f;
    const float y = r.getBottom() - 34;
    label (g, "CORR", r.getX() + 10, y, juce::Colour (p.sub));
    label (g, "WIDTH", r.getX() + 92, y, juce::Colour (p.sub));
    label (g, "BAL", r.getX() + 178, y, juce::Colour (p.sub));
    label (g, (corrS >= 0 ? "+" : "") + juce::String (corrS, 2), r.getX() + 10, y + 12, juce::Colour (p.ink), 11, true);
    label (g, juce::String (juce::roundToInt (widthS)) + "%", r.getX() + 92, y + 12, juce::Colour (p.ink), 11, true);
    label (g, juce::String (balS < 0 ? "L " : "R ") + juce::String (std::abs (balS * 10), 1), r.getX() + 178, y + 12, juce::Colour (p.ink), 11, true);
}

void LanegraphView::drawSpectrum (juce::Graphics& g, juce::Rectangle<float> r)
{
    const auto& p = pal();
    panelFrame (g, r, "02 SPECTRUM");
    label (g, "45 Hz - 13 kHz", r.getRight() - 100, r.getY() + 7, juce::Colour (p.sub));
    const float x0 = r.getX() + 30, x1 = r.getRight() - 30, base = r.getBottom() - 14;
    for (int j = ridgeN - 1; j >= 0; --j)
    {
        const auto& line = ridge[(size_t) j];
        const float sh = (float) j * 4.4f, sc = 1.0f - (float) j * 0.014f, cx = (x0 + x1) * 0.5f, hw = (x1 - x0) * 0.5f * sc;
        juce::Path top;
        for (int i = 0; i < ridgeB; ++i)
        {
            const float x = cx - hw + (float) i / (ridgeB - 1) * hw * 2, y = base - sh - line[(size_t) i] * 92.0f * sc;
            if (i == 0) top.startNewSubPath (x, y); else top.lineTo (x, y);
        }
        juce::Path fill (top);
        fill.lineTo (cx + hw, base - sh + 2);
        fill.lineTo (cx - hw, base - sh + 2);
        fill.closeSubPath();
        g.setColour (juce::Colour (p.paper));
        g.fillPath (fill);
        g.setColour (juce::Colour (p.ink).withAlpha (j == 0 ? 1.0f : juce::jmax (0.15f, 0.8f - (float) j * 0.022f)));
        g.strokePath (top, juce::PathStrokeType (j == 0 ? 1.3f : 0.8f));
    }
}

void LanegraphView::drawRoll (juce::Graphics& g, juce::Rectangle<float> r)
{
    const auto& p = pal();
    panelFrame (g, r, "03 ROLL");
    const float L = r.getX() + 44, R = r.getRight() - 12, T = r.getY() + 28, B = r.getBottom() - 92;
    const int lo = 24, hi = 96;
    const float rowH = (B - T) / (float) (hi - lo);
    const double span = 12.0;
    const float ph = L + (R - L) * (hostClock ? 0.38f : 0.72f), pxB = (R - L) / (float) span;

    for (int n = lo; n < hi; ++n)
    {
        const float y = B - (float) (n - lo + 1) * rowH;
        g.setColour (juce::Colour (isBlack (n) ? p.row : p.paper));
        g.fillRect (L, y, R - L, rowH);
    }
    for (int o = 1; o <= 7; ++o)
        label (g, "C" + juce::String (o), r.getX() + 10, B - (float) ((o + 1) * 12 - lo) * rowH - 6, juce::Colour (p.sub));

    const double viewL = beat - (ph - L) / pxB, viewR = beat + (R - ph) / pxB;
    for (int b = (int) std::floor (viewL / bpb); b <= (int) std::ceil (viewR / bpb); ++b)
    {
        const float x = ph + (float) ((b * bpb) - beat) * pxB;
        if (x < L || x > R) continue;
        g.setColour (juce::Colour (p.faint));
        g.fillRect (x, T, 1.0f, B - T + 60);
        label (g, juce::String (b + 1), x + 3, T - 13, juce::Colour (p.sub));
    }

    g.saveState();
    g.reduceClipRegion (juce::Rectangle<float> (L, T - 2, R - L, B - T + 64).toNearestInt());
    std::vector<int> snd;
    for (auto& n : notes)
    {
        if (n.note < lo || n.note >= hi) continue;
        const double e = noteEnd (n);
        if (e < viewL || n.start > viewR) continue;
        const float x = ph + (float) (n.start - beat) * pxB, w = juce::jmax (2.0f, (float) (e - n.start) * pxB);
        const float y = B - (float) (n.note - lo + 1) * rowH;
        if (sounding (n))
        {
            snd.push_back (n.note);
            g.setColour (juce::Colour (p.accent));
            g.fillRect (x, y - 1, w, rowH + 2);
            for (int k = 0; k < 3; ++k)
            {
                g.setColour (juce::Colour (p.accent).darker (k % 2 ? 0.5f : 0.0f));
                g.fillRect (ph - 6 + rng.nextFloat() * 12, y + rng.nextFloat() * rowH - 1, 4 + rng.nextFloat() * 12, 2.0f);
            }
        }
        else
        {
            g.setColour (juce::Colour (e < beat ? p.past : p.ink));
            g.fillRect (x, y, w, juce::jmax (2.0f, rowH - 1));
        }
    }
    const float dy[3] { B + 16, B + 30, B + 44 };
    for (auto& v : events)
    {
        if (v.kind > 2 || v.t < viewL || v.t > viewR) continue;
        const float x = ph + (float) (v.t - beat) * pxB;
        const bool hit = beat >= v.t && beat < v.t + 0.18;
        g.setColour (juce::Colour (hit ? p.accent : (v.t < beat ? p.past : p.ink)));
        const float s = hit ? 6.0f : 4.0f;
        g.fillRect (x - s / 2, dy[v.kind] - s / 2, s, s);
    }
    g.restoreState();
    label (g, "KICK", r.getX() + 8, B + 11, juce::Colour (p.sub));
    label (g, "SNARE", r.getX() + 8, B + 25, juce::Colour (p.sub));
    label (g, "HAT", r.getX() + 8, B + 39, juce::Colour (p.sub));

    g.setColour (juce::Colour (p.ink));
    g.fillRect (ph, T - 4, 1.5f, B - T + 60);

    const float y = r.getBottom() - 34;
    const int bar = (int) std::floor (beat / bpb) + 1, bt = (int) std::floor (std::fmod (std::fmod (beat, (double) bpb) + bpb, (double) bpb)) + 1;
    label (g, "BAR", r.getX() + 10, y, juce::Colour (p.sub));
    label (g, juce::String (bar) + "." + juce::String (bt), r.getX() + 10, y + 12, juce::Colour (p.ink), 13, true);
    label (g, "TEMPO", r.getX() + 80, y, juce::Colour (p.sub));
    label (g, juce::String (juce::roundToInt (bpmNow)) + " BPM", r.getX() + 80, y + 12, juce::Colour (p.ink), 13, true);
    const char* lg[] { "DR", "INST", "BASS", "FX" };
    for (int i = 0; i < 4; ++i)
    {
        const float x = r.getX() + 200 + (float) i * 70;
        g.setColour (juce::Colour (i == 1 ? p.accent : p.ink));
        g.fillRect (x, y + 2, 8.0f, 8.0f);
        label (g, lg[i], x + 12, y + 1, juce::Colour (p.sub));
    }
    label (g, "SOUNDING", r.getX() + 500, y, juce::Colour (p.sub));
    std::sort (snd.begin(), snd.end());
    snd.erase (std::unique (snd.begin(), snd.end()), snd.end());
    juce::String s;
    for (size_t i = 0; i < snd.size() && i < 8; ++i) s << (i ? " " : "") << nname (snd[i]);
    label (g, s.isEmpty() ? "-" : s, r.getX() + 500, y + 12, juce::Colour (p.ink), 13, true);
    label (g, midiActive ? "SOURCE  MIDI" : "SOURCE  AUDIO ~", r.getRight() - 150, y, juce::Colour (midiActive ? p.ink : p.accent), 9, true);
}

void LanegraphView::drawAux (juce::Graphics& g, juce::Rectangle<float> r)
{
    const auto& p = pal();
    panelFrame (g, r, "04 AUX");
    const float L = r.getX() + 40, R = r.getRight() - 14, T = r.getY() + 28, wh = 80;
    const int pageBeats = bpb * 8;
    const double page0 = std::floor (beat / pageBeats) * pageBeats;
    const int cells = pageBeats * 4;
    const long long s0 = (long long) std::floor (page0 * 4);
    const int cur = (int) (std::floor (beat * 4) - (double) s0);
    float mxPeak = 1.0e-4f, mxBass = 1.0e-6f, mxInst = 1.0e-6f;
    for (int c = 0; c < cells; ++c)
        if (auto it = aux.find (s0 + c); it != aux.end()) { mxPeak = juce::jmax (mxPeak, it->second.peak); mxBass = juce::jmax (mxBass, it->second.bass); mxInst = juce::jmax (mxInst, it->second.inst); }
    const float cw = (R - L) / (float) cells;
    for (int c = 0; c < cells; ++c)
    {
        auto it = aux.find (s0 + c);
        if (it == aux.end()) continue;
        const float h = juce::jmax (1.0f, it->second.peak / mxPeak * wh * 0.5f);
        g.setColour (juce::Colour (c <= cur ? p.ink : p.past));
        g.fillRect (L + (float) c * cw, T + wh * 0.5f - h, juce::jmax (1.0f, cw - 0.4f), h * 2);
    }
    g.setColour (juce::Colour (p.accent));
    g.fillRect (L + (float) (beat - page0) / (float) pageBeats * (R - L), T - 2, 1.5f, wh + 4);

    const char* names[] { "DR", "INST", "BASS", "FX" };
    for (int ri = 0; ri < 4; ++ri)
    {
        const float y = T + wh + 16 + (float) ri * 24;
        label (g, names[ri], r.getX() + 10, y + 3, juce::Colour (ri == 1 ? p.accent : p.sub), 9, true);
        for (int c = 0; c < cells; ++c)
        {
            auto it = aux.find (s0 + c);
            if (it == aux.end()) continue;
            const auto& a = it->second;
            const bool on = ri == 0 ? a.dr > 0.5f : ri == 1 ? a.inst > mxInst * 0.35f : ri == 2 ? a.bass > mxBass * 0.35f : a.fx > 0.5f;
            if (! on) continue;
            g.setColour (juce::Colour (c == cur ? p.accent : (c < cur ? p.ink : p.past)));
            g.fillRect (L + (float) c * cw, y, juce::jmax (1.0f, cw - 1.0f), 14.0f);
        }
    }
}

void LanegraphView::drawLanes (juce::Graphics& g, juce::Rectangle<float> r)
{
    const auto& p = pal();
    panelFrame (g, r, "05 LANES");
    const float cx = r.getCentreX(), hy = r.getY() + 34, by = r.getBottom() - 44, bw = r.getWidth() - 60, tw = 26;
    const double ahead = 3.0;
    auto proj = [&] (double z, float& y, float& w)
    {
        const float f = 1.0f / (1.0f + (float) z * 3.2f), k = (f - 1.0f / 4.2f) / (1.0f - 1.0f / 4.2f);
        y = hy + (by - hy) * k;
        w = tw + (bw - tw) * k;
    };
    float y0, w0, y1, w1;
    proj (0, y0, w0); proj (1, y1, w1);
    juce::Path road;
    road.startNewSubPath (cx - w0 / 2, y0); road.lineTo (cx + w0 / 2, y0); road.lineTo (cx + w1 / 2, y1); road.lineTo (cx - w1 / 2, y1); road.closeSubPath();
    g.setColour (juce::Colour (p.road));
    g.fillPath (road);
    g.setColour (juce::Colour (p.line));
    for (int i = 0; i <= 7; ++i) { const float u = (float) i / 7 - 0.5f; g.drawLine (cx + u * w0, y0, cx + u * w1, y1, 1.0f); }
    for (int k = 0; k <= 12; ++k)
    {
        double z = std::fmod ((double) k / 4.0 - std::fmod (beat, 1.0) / 4.0 + 3.0, 3.0) / ahead;
        float y, w; proj (z, y, w);
        g.drawLine (cx - w / 2, y, cx + w / 2, y, 1.0f);
    }

    // 앞쪽 = 다가오는 기록(루프), 칠 자리 = 지금, 멀어지는 것 = 지나간 소리 (앞쪽 기록이 없을 때)
    struct It { int l; double z0, z1; bool hot; };
    std::vector<It> items;
    bool active[7] {};
    auto add = [&] (int lane, double t, double d)
    {
        double z0 = (t - beat) / ahead, z1 = (t + d - beat) / ahead;
        if (z1 < 0) { z0 = (beat - (t + d)) / ahead * 0.6; z1 = (beat - t) / ahead * 0.6; if (z0 > 1 || beat - t > 0.6) return; }
        if (z0 > 1) return;
        const bool hot = beat >= t && beat < t + juce::jmax (0.15, d);
        if (hot) active[lane] = true;
        items.push_back ({ lane, juce::jmax (0.0, z0), juce::jmin (1.0, juce::jmax (z0 + 0.02, z1)), hot });
    };
    for (auto& v : events) add (v.kind == 3 ? 6 : v.kind, v.t, v.kind == 3 ? v.d : 0.15);
    for (auto& n : notes) add (n.cls, n.start, noteEnd (n) - n.start);
    std::sort (items.begin(), items.end(), [] (const It& a, const It& b) { return a.z0 > b.z0; });
    for (auto& it : items)
    {
        float ya, wa, yb, wb; proj (it.z0, ya, wa); proj (it.z1, yb, wb);
        const float u0 = (float) it.l / 7 - 0.5f + 0.012f, u1 = (float) (it.l + 1) / 7 - 0.5f - 0.012f;
        juce::Path q;
        q.startNewSubPath (cx + u0 * wa, ya); q.lineTo (cx + u1 * wa, ya); q.lineTo (cx + u1 * wb, yb); q.lineTo (cx + u0 * wb, yb); q.closeSubPath();
        g.setColour (it.hot ? juce::Colour (p.accent) : juce::Colour (p.ink).withAlpha (it.l % 2 ? 1.0f : 0.85f));
        g.fillPath (q);
    }
    for (int i = 0; i < 7; ++i)
    {
        const float w = (r.getWidth() - 60) / 7 - 4, x = r.getX() + 30 + (float) i * ((r.getWidth() - 60) / 7), y = r.getBottom() - 30;
        g.setColour (juce::Colour (active[i] ? p.accent : p.paper));
        g.fillRect (x, y, w, 18.0f);
        g.setColour (juce::Colour (active[i] ? p.accent : p.faint));
        g.drawRect (juce::Rectangle<float> (x, y, w, 18.0f), 1.0f);
        g.setColour (juce::Colour (active[i] ? p.onAccent : p.sub));
        g.setFont (mono (8.0f, true));
        g.drawText (laneNames[i], juce::Rectangle<float> (x, y, w, 18.0f), juce::Justification::centred);
    }
}

void LanegraphView::drawKeys (juce::Graphics& g, juce::Rectangle<float> r)
{
    const auto& p = pal();
    panelFrame (g, r, "06 KEYS");
    const int lo = 24, hi = 96;
    const float L = r.getX() + 10, R = r.getRight() - 10, kt = r.getY() + 150, kb = r.getBottom() - 26, top = r.getY() + 24;
    std::vector<int> whites;
    for (int n = lo; n <= hi; ++n) if (! isBlack (n)) whites.push_back (n);
    const float ww = (R - L) / (float) whites.size();
    auto keyX = [&] (int n) { int wi = 0; for (int w : whites) if (w < n) ++wi; return isBlack (n) ? L + (float) wi * ww - ww * 0.3f : L + (float) wi * ww; };
    auto keyW = [&] (int n) { return isBlack (n) ? ww * 0.6f : ww; };

    bool on[128] {};
    const double ahead = 2.0;
    for (auto& n : notes)
    {
        if (n.note < lo || n.note > hi) continue;
        const double e = noteEnd (n);
        float ya, yb;
        if (n.start > beat - 0.001 || e > beat)
        {
            // 앞으로 올 음은 위에서 떨어짐
            yb = kt - (float) ((n.start - beat) / ahead) * (kt - top);
            ya = kt - (float) ((e - beat) / ahead) * (kt - top);
        }
        else
        {
            // 지나간 음은 위로 올라감
            ya = kt - (float) ((beat - n.start) / ahead) * (kt - top);
            yb = kt - (float) ((beat - e) / ahead) * (kt - top);
        }
        ya = juce::jmax (top, ya); yb = juce::jmin (kt, yb);
        if (yb <= top || ya >= kt || yb - ya < 1) continue;
        const bool hot = sounding (n);
        if (hot) on[n.note] = true;
        g.setColour (hot ? juce::Colour (p.accent) : juce::Colour (p.past).withAlpha (isBlack (n.note) ? 1.0f : 0.8f));
        g.fillRect (keyX (n.note) + 1, ya, keyW (n.note) - 2, yb - ya);
    }
    for (auto& n : notes) if (n.note >= lo && n.note <= hi && sounding (n)) on[n.note] = true;
    g.setColour (juce::Colour (p.accent));
    g.fillRect (L, kt - 2, R - L, 2.0f);
    for (int n : whites)
    {
        const float x = keyX (n);
        g.setColour (juce::Colour (on[n] ? p.accent : p.keyW));
        g.fillRect (x, kt, ww - 1, kb - kt);
        g.setColour (juce::Colour (p.faint));
        g.drawRect (juce::Rectangle<float> (x, kt, ww - 1, kb - kt), 1.0f);
        if (n % 12 == 0) label (g, "C" + juce::String (n / 12 - 1), x + 3, kb - 13, juce::Colour (on[n] ? p.onAccent : p.sub), 8);
    }
    for (int n = lo; n <= hi; ++n)
        if (isBlack (n))
        {
            g.setColour (juce::Colour (on[n] ? p.accent : p.keyB));
            g.fillRect (keyX (n), kt, ww * 0.6f, (kb - kt) * 0.62f);
        }
}

//==============================================================================
void LanegraphView::mouseDown (const juce::MouseEvent& e)
{
    const auto pt = (e.position - juce::Point<float> (offsetX(), 0.0f)) / scale();
    if (scopeBtn.contains (pt)) { if (onBackToScope) onBackToScope(); return; }
    static const int sizes[4][2] { { 440, 546 }, { 560, 694 }, { 700, 868 }, { 1000, 1240 } };
    for (int i = 0; i < (int) sizeBtns.size(); ++i)
        if (sizeBtns[(size_t) i].contains (pt)) { if (onSizePreset) onSizePreset (sizes[i][0], sizes[i][1]); return; }
    for (int i = 0; i < (int) swatches.size(); ++i)
        if (swatches[(size_t) i].expanded (3).contains (pt)) { processor.view.palette.store (i); repaint(); return; }
}
