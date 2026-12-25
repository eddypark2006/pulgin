#include "Dsp.h"

namespace PD
{
    float quantizeLock (float semis, int lockMode) noexcept;   // PluginProcessor.cpp

    //==========================================================================
    CellArray makeCells (const juce::String& pat, const std::vector<CellOverride>& over, const std::vector<float>& ons)
    {
        static const int mel[16] = { 0, 3, 4, 7, 10, 12, 14, 16, 19, 20, 22, 24, 27, 28, 30, 0 };
        static const float vocSt[16] = { 0, 0, -1, -1, -2, -2, 0, -1, 0, 0, -1, -2, -1, -1, -2, -4 };
        static const int vocOn[16] = { 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 1, 0 };
        static const float vocLen[16] = { 2, 1, 1, 2, 1, 1, 2, 1, 1, 2, 1, 1, 2, 1, 6, 1 };

        CellArray c;
        for (int i = 0; i < maxCells; ++i)
        {
            Cell x;
            x.p = (float) (i % 16) / 16.0f;
            const auto onsetAt = [&] { return ons.empty() ? (float) (i % 16) / 16.0f : ons[(size_t) i % ons.size()]; };

            if (pat == "scan")         x.p = (float) ((i * 37 + 11) % 32) / 32.0f;
            else if (pat == "stutter") x.p = (float) ((i / 4) * 4 % 16) / 16.0f;
            else if (pat == "octave")  { static const float o[4] = { 0, 12, 0, -12 }; x.st = o[i % 4]; }
            else if (pat == "melody")  { static const float m[4] = { 0, 7, 12, 7 }; x.p = (float) mel[i % 16] / 32.0f; x.st = m[i % 4]; }
            else if (pat == "broken")  { x.p = (float) ((i * 53 + 7) % 64) / 64.0f; x.on = i % 5 != 3; }
            else if (pat == "gate")    x.on = i % 2 == 0;
            else if (pat == "pairs")   x.p = (float) ((i / 2) * 2 % 16) / 16.0f;
            else if (pat == "onsets")  x.p = onsetAt();
            else if (pat == "vocal")   { x.p = onsetAt(); x.st = vocSt[i % 16]; x.on = vocOn[i % 16] == 1; x.len = vocLen[i % 16]; }

            for (auto& o : over)
            {
                const juce::String k (o.key);
                if (k == "g") x.g = o.value;
                else if (k == "sp") x.sp = o.value;
                else if (k == "ch") x.ch = o.value;
                else if (k == "st") x.st = o.value;
                else if (k == "len") x.len = o.value;
            }
            c[(size_t) i] = x;
        }
        return c;
    }

    CellsModel::CellsModel() { cells = makeCells ("seq", {}, {}); }

    CellArray CellsModel::get() const { const juce::SpinLock::ScopedLockType sl (lock); return cells; }

    void CellsModel::set (const CellArray& c)
    {
        { const juce::SpinLock::ScopedLockType sl (lock); cells = c; }
        ++ver;
    }

    void CellsModel::pullForAudio (CellArray& dest, uint32_t& seen) const noexcept
    {
        const auto v = ver.load();
        if (v == seen) return;
        if (lock.tryEnter())
        {
            dest = cells;
            lock.exit();
            seen = v;
        }
    }

    juce::ValueTree CellsModel::toValueTree() const
    {
        juce::ValueTree t ("Cells");
        const auto c = get();
        for (auto& x : c)
        {
            juce::ValueTree n ("C");
            n.setProperty ("p", x.p, nullptr);
            n.setProperty ("g", x.g, nullptr);
            n.setProperty ("sp", x.sp, nullptr);
            n.setProperty ("ch", x.ch, nullptr);
            n.setProperty ("st", x.st, nullptr);
            n.setProperty ("len", x.len, nullptr);
            n.setProperty ("on", x.on, nullptr);
            t.appendChild (n, nullptr);
        }
        return t;
    }

    void CellsModel::fromValueTree (const juce::ValueTree& t)
    {
        if (! t.isValid()) return;
        auto c = makeCells ("seq", {}, {});
        for (int i = 0; i < juce::jmin (maxCells, t.getNumChildren()); ++i)
        {
            const auto n = t.getChild (i);
            auto& x = c[(size_t) i];
            x.p = n.getProperty ("p", x.p);
            x.g = n.getProperty ("g", x.g);
            x.sp = n.getProperty ("sp", x.sp);
            x.ch = n.getProperty ("ch", x.ch);
            x.st = n.getProperty ("st", x.st);
            x.len = n.getProperty ("len", x.len);
            x.on = n.getProperty ("on", x.on);
        }
        set (c);
    }

    //==========================================================================
    LfoModel::LfoModel() { pts = { { 0, 0.5f }, { 0.25f, 1 }, { 0.5f, 0.5f }, { 0.75f, 0 }, { 1, 0.5f } }; }

    std::vector<LfoPoint> LfoModel::get() const { const juce::SpinLock::ScopedLockType sl (lock); return pts; }

    void LfoModel::set (std::vector<LfoPoint> p)
    {
        if (p.size() < 2) return;
        std::sort (p.begin(), p.end(), [] (auto& a, auto& b) { return a.x < b.x; });
        p.front().x = 0; p.back().x = 1;
        if (p.size() > 64) p.resize (64);
        { const juce::SpinLock::ScopedLockType sl (lock); pts = std::move (p); }
        ++ver;
    }

    void LfoModel::pullForAudio (std::vector<LfoPoint>& dest, uint32_t& seen) const noexcept
    {
        const auto v = ver.load();
        if (v == seen) return;
        if (lock.tryEnter())
        {
            if (dest.capacity() >= pts.size()) dest.assign (pts.begin(), pts.end());
            lock.exit();
            seen = v;
        }
    }

    juce::ValueTree LfoModel::toValueTree() const
    {
        juce::ValueTree t ("Lfo");
        for (auto& p : get())
        {
            juce::ValueTree n ("P");
            n.setProperty ("x", p.x, nullptr);
            n.setProperty ("y", p.y, nullptr);
            t.appendChild (n, nullptr);
        }
        return t;
    }

    void LfoModel::fromValueTree (const juce::ValueTree& t)
    {
        if (! t.isValid() || t.getNumChildren() < 2) return;
        std::vector<LfoPoint> p;
        for (int i = 0; i < t.getNumChildren(); ++i)
            p.push_back ({ (float) t.getChild (i).getProperty ("x", 0.0f), (float) t.getChild (i).getProperty ("y", 0.5f) });
        set (std::move (p));
    }

    float LfoModel::eval (const std::vector<LfoPoint>& p, float x) noexcept
    {
        if (p.size() < 2) return 0.5f;
        for (size_t i = 0; i + 1 < p.size(); ++i)
            if (x >= p[i].x && x <= p[i + 1].x)
            {
                const float f = (x - p[i].x) / juce::jmax (1.0e-6f, p[i + 1].x - p[i].x);
                return p[i].y + (p[i + 1].y - p[i].y) * (0.5f - 0.5f * std::cos (juce::MathConstants<float>::pi * f));
            }
        return p.front().y;
    }

    //==========================================================================
    void ChopEngine::prepare (double sampleRate, int maxBlock)
    {
        sr = sampleRate;
        capL.assign ((size_t) (sr * 16.0) + 8, 0.0f);
        capR.assign (capL.size(), 0.0f);
        rdL.assign (capL.size(), 0.0f);
        rdR.assign (capL.size(), 0.0f);
        capLen = (int) (sr * 4.0);
        readLen = 0; haveFull = false; gen = 0; writeIdx = 0; lastIdx = -1; lastPh = -1.0;
        for (auto& g : grains) g.active = false;
        for (auto& d : drys) d.active = false;
        note.active = false;
        lastStep = -1;
        juce::dsp::ProcessSpec spec { sr, (juce::uint32) juce::jmax (1, maxBlock), 2 };
        hp.prepare (spec); lp.prepare (spec);
        hp.setType (juce::dsp::StateVariableTPTFilterType::highpass);
        lp.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        wetSm.reset (sr, 0.02);
        wetSm.setCurrentAndTargetValue (0.0f);
    }

    void ChopEngine::setSample (std::unique_ptr<juce::AudioBuffer<float>> buf, double fileRate)
    {
        const juce::SpinLock::ScopedLockType sl (sampleLock);
        pending = std::move (buf);
        pendingRate = fileRate;
        pendingFlag = true;
    }

    bool ChopEngine::hasSample() const
    {
        const juce::SpinLock::ScopedLockType sl (sampleLock);
        return pendingFlag ? pending != nullptr : active != nullptr;
    }

    double ChopEngine::srcLen() const noexcept
    {
        if (active) return (double) active->getNumSamples();
        return haveFull ? (double) readLen : (double) capLen;
    }
    double ChopEngine::srcRateMul() const noexcept { return active ? activeRate / sr : 1.0; }

    namespace
    {
        inline float smoothEdge (double d, double w) noexcept   // 0 → 0, w 이상 → 1 (반코사인)
        {
            if (d >= w) return 1.0f;
            if (d <= 0.0) return 0.0f;
            return 0.5f - 0.5f * std::cos ((float) (juce::MathConstants<double>::pi * d / w));
        }
    }

    float ChopEngine::readSrc (int ch, double pos, int vgen) const noexcept
    {
        const double W = 0.003 * sr;   // 이음새 주변 3 ms
        if (active)
        {
            // 불러온 샘플: 끝에서 처음으로 돌아가지 않고, 양 끝을 짧게 페이드
            const int L = active->getNumSamples();
            if (L < 2 || pos < 0.0 || pos >= (double) (L - 1)) return 0.0f;
            const int c = juce::jmin (ch, active->getNumChannels() - 1);
            const float* d = active->getReadPointer (c);
            const int i0 = (int) pos;
            const float f = (float) (pos - i0);
            const float v = d[i0] + (d[i0 + 1] - d[i0]) * f;
            const double edgeW = W * srcRateMul();
            return v * smoothEdge ((double) (L - 1) - pos, edgeW);
        }

        // 녹음 버퍼: 완성된 바퀴(같은 세대)는 rd, 이전 세대 목소리와 첫 바퀴는 cap
        const bool useRead = haveFull && vgen == gen;
        const auto& b = useRead ? (ch == 0 ? rdL : rdR) : (ch == 0 ? capL : capR);
        const int L = useRead ? readLen : (haveFull ? juce::jmin (readLen, capLen) : capLen);
        if (L < 2) return 0.0f;
        double p = std::fmod (pos, (double) L);
        if (p < 0) p += L;
        const int i0 = (int) p, i1 = (i0 + 1) % L;
        const float f = (float) (p - i0);
        float v = b[(size_t) i0] + (b[(size_t) i1] - b[(size_t) i0]) * f;
        // 바퀴 이음새(끝 → 처음)를 살짝 눌러 줌
        v *= smoothEdge (juce::jmin (p, (double) L - p), W);
        // 지금 녹음 중인 버퍼를 읽을 때는 녹음 위치 근처도 눌러 줌
        if (! useRead)
        {
            double d = std::abs (p - (double) writeIdx);
            d = juce::jmin (d, (double) L - d);
            v *= smoothEdge (d, W);
        }
        return v;
    }

    void ChopEngine::writeCapture (int idx, float l, float r) noexcept
    {
        // 빠진 칸을 이어서 채움 (반올림으로 한두 칸 건너뛰면 예전 소리가 남아 틱이 남)
        if (lastIdx >= 0)
        {
            const int gap = idx - lastIdx;
            if (gap > 1 && gap < 64)
                for (int k = 1; k < gap; ++k)
                {
                    const float f = (float) k / (float) gap;
                    capL[(size_t) (lastIdx + k)] = lastL + (l - lastL) * f;
                    capR[(size_t) (lastIdx + k)] = lastR + (r - lastR) * f;
                }
        }
        capL[(size_t) idx] = l;
        capR[(size_t) idx] = r;
        lastIdx = idx; lastL = l; lastR = r;
        writeIdx = idx;
    }

    void ChopEngine::startFade (Dry& d, int len) noexcept
    {
        if (d.fadeOut >= 0) return;
        d.fadeOut = 0;
        d.fadeLen = juce::jmax (8, len);
    }

    float ChopEngine::envAt (int t, int dur, const ChopParams& cp) const noexcept
    {
        const float A = cp.a / 1000.0f * (float) sr, D = cp.d / 1000.0f * (float) sr, S = cp.s / 100.0f;
        const float R = juce::jmax (1.0f, cp.r / 1000.0f * (float) sr);
        auto e = [&] (float x)
        {
            if (x < A) return x / juce::jmax (1.0f, A);
            if (x < A + D) return 1.0f - (1.0f - S) * (x - A) / juce::jmax (1.0f, D);
            return S;
        };
        if (t < dur) return e ((float) t);
        return juce::jmax (0.0f, e ((float) dur) * (1.0f - (float) (t - dur) / R));
    }

    void ChopEngine::trigger (int ci, const Cell& c, const ChopParams& cp, double stepSamples, double sixteenth)
    {
        curCell = ci;
        curAge = 0;
        curDur = (int) (cp.style == 1 ? juce::jmax (stepSamples, c.len * sixteenth) : stepSamples);
        if (! c.on) return;

        const float st = cp.keyLock > 0 ? quantizeLock (c.st, cp.keyLock) : c.st;
        if (cp.style == 0)
        {
            note.active = true;
            note.cell = c;
            note.cell.st = st;
            note.t = 0;
            note.dur = (int) stepSamples;
            note.rel = (int) (cp.r / 1000.0f * sr);
            note.next = 0;
            return;
        }

        const int fade = juce::jmax (8, (int) (cp.fade / 1000.0f * sr));
        const int chokeLen = juce::jmax (fade, (int) (0.008 * sr));
        if (cp.choke == 0)
            for (auto& d : drys)
                if (d.active) startFade (d, chokeLen);

        Dry* v = nullptr;
        for (auto& d : drys) if (! d.active) { v = &d; break; }
        if (v == nullptr)
        {
            // 모두 사용 중: 가장 많이 사라진 목소리를 고름 (아래에서 미리 페이드시키므로 거의 없음)
            v = &drys[0];
            for (auto& d : drys)
            {
                const float left = d.fadeOut >= 0 ? 1.0f - (float) d.fadeOut / (float) d.fadeLen : 2.0f;
                const float vleft = v->fadeOut >= 0 ? 1.0f - (float) v->fadeOut / (float) v->fadeLen : 2.0f;
                if (left < vleft || (juce::exactlyEqual (left, vleft) && d.t > v->t)) v = &d;
            }
        }

        const bool rev = rng.nextFloat() * 100.0f < c.ch * 0.35f;
        const float oct = rng.nextFloat() * 100.0f < c.ch * 0.3f ? (rng.nextBool() ? 0.5f : 2.0f) : 1.0f;
        const double rate = std::pow (2.0, st / 12.0) * oct * srcRateMul();
        v->active = true;
        v->t = 0;
        v->att = juce::jmax (fade, (int) (cp.a / 1000.0f * sr));
        v->dec = (int) (cp.d / 1000.0f * sr);
        v->sus = cp.s / 100.0f;
        v->hold = juce::jmax (v->att + v->dec, (int) (c.len * sixteenth));
        v->rel = juce::jmax (fade, (int) (cp.r / 1000.0f * sr));
        v->fadeOut = -1;
        v->amp = 1.0f;
        v->rate = rev ? -rate : rate;
        v->pos = c.p * srcLen() + (rev ? v->hold * rate : 0.0);
        v->gen = haveFull ? gen : gen + 1;   // 첫 바퀴 중에 시작한 목소리는 바퀴가 넘어가도 같은 소리를 계속 읽음

        // 다음 목소리를 위해 빈자리를 남겨 둠: 빈 곳이 없으면 가장 오래된 목소리를 부드럽게 줄임
        bool anyFree = false;
        for (auto& d : drys) if (! d.active) { anyFree = true; break; }
        if (! anyFree)
        {
            Dry* old = nullptr;
            for (auto& d : drys)
                if (&d != v && d.fadeOut < 0 && (old == nullptr || d.t > old->t)) old = &d;
            if (old != nullptr) startFade (*old, (int) (0.01 * sr));
        }
    }

    void ChopEngine::process (float* l, float* r, int n, double ppq, double pps, double bpm,
                              const ChopParams& cp, const CellArray& cells, float wetGain)
    {
        if (sampleLock.tryEnter())
        {
            if (pendingFlag)
            {
                std::swap (active, pending);
                std::swap (activeRate, pendingRate);
                pendingFlag = false;
                for (auto& g : grains) g.active = false;
                for (auto& d : drys) d.active = false;
            }
            sampleLock.exit();
        }

        const double beatSamples = 60.0 / juce::jmax (20.0, bpm) * sr;
        const double capBeats = 4.0 * cp.capBars;
        capLen = juce::jlimit (64, (int) capL.size() - 2, (int) (capBeats * beatSamples));
        static constexpr double stepTable[] = { 0.25, 0.5, 1.0 };
        const double stepBeats = stepTable[juce::jlimit (0, 2, cp.rate)];
        const double stepSamples = stepBeats * beatSamples, sixteenth = 0.25 * beatSamples;
        const int numCells = juce::jlimit (1, maxCells, cp.numCells);

        hp.setCutoffFrequency (juce::jlimit (20.0f, 18000.0f, cp.lo));
        lp.setCutoffFrequency (juce::jlimit (200.0f, 20000.0f, juce::jmin (cp.hi, (float) sr * 0.45f)));
        lp.setResonance (0.707f + cp.q / 100.0f * 8.0f);
        hp.setResonance (0.707f + cp.q / 100.0f * 3.0f);
        wetSm.setTargetValue (wetGain);

        const int key = pendingKey.exchange (-1);
        if (key >= 0 && key < numCells && cp.mode == 2)
            trigger (key, cells[(size_t) key], cp, stepSamples, sixteenth);

        const double L = srcLen();
        for (int i = 0; i < n; ++i)
        {
            const double pq = ppq + i * pps;
            if (! cp.freeze && ! active)
            {
                double ph = std::fmod (pq, capBeats);
                if (ph < 0) ph += capBeats;
                if (lastPh >= 0.0 && ph < lastPh - capBeats * 0.5)
                {
                    // 한 바퀴 완성 → 재생용으로 넘김
                    std::swap (capL, rdL);
                    std::swap (capR, rdR);
                    readLen = capLen;
                    haveFull = true;
                    ++gen;
                    lastIdx = -1;
                }
                else if (lastPh >= 0.0 && std::abs (ph - lastPh) > capBeats * 0.05)
                    lastIdx = -1;   // 재생 위치가 점프함: 이어 채우지 않음
                lastPh = ph;
                const int idx = juce::jlimit (0, capLen - 1, (int) (ph / capBeats * capLen));
                writeCapture (idx, l[i], r[i]);
                if (i == 0) uiWrite.store ((float) (ph / capBeats));
            }
            else
            {
                lastIdx = -1;
            }

            const auto step = (long long) std::floor (pq / stepBeats);
            if (step != lastStep)
            {
                lastStep = step;
                if (cp.mode != 2)
                {
                    const int ci = cp.mode == 1 ? juce::jlimit (0, numCells - 1, cp.selected)
                                                : (int) (((step % numCells) + numCells) % numCells);
                    trigger (ci, cells[(size_t) ci], cp, stepSamples, sixteenth);
                }
            }

            // 그래뉼러 노트: 그레인 뿌리기
            if (note.active)
            {
                const auto& c = note.cell;
                if (note.t >= note.next)
                {
                    const double gl = juce::jmax (0.005 * sr, c.g / 1000.0 * sr);
                    const double iv = juce::jmax (0.008 * sr, gl * (0.5 + c.sp / 100.0 * 3.5));
                    note.next += iv;
                    const float e = envAt (note.t, note.dur, cp);
                    if (e > 0.002f)
                        for (auto& g : grains)
                            if (! g.active)
                            {
                                const bool rev = rng.nextFloat() * 100.0f < c.ch * 0.4f;
                                const float oct = rng.nextFloat() * 100.0f < c.ch * 0.3f ? (rng.nextBool() ? 0.5f : 2.0f) : 1.0f;
                                const double rate = std::pow (2.0, c.st / 12.0) * oct * srcRateMul();
                                const double jit = (rng.nextDouble() * 2.0 - 1.0) * c.ch / 100.0 * L * 0.08;
                                const float pan = (rng.nextFloat() * 2.0f - 1.0f) * 0.3f;
                                g.active = true;
                                g.t = 0;
                                g.len = (int) gl;
                                g.rate = rev ? -rate : rate;
                                g.pos = c.p * L + jit + (rev ? gl * rate : 0.0);
                                g.gen = haveFull ? gen : gen + 1;
                                g.amp = e / std::sqrt ((float) juce::jmax (1.0, gl / iv));
                                g.gl = 1.0f - pan;
                                g.gr = 1.0f + pan;
                                break;
                            }
                }
                if (++note.t > note.dur + note.rel) note.active = false;
            }

            float wl = 0.0f, wr = 0.0f;
            for (auto& g : grains)
            {
                if (! g.active) continue;
                // 한 창(Hann)으로 그레인 양 끝을 매끄럽게
                const float f = (float) g.t / (float) g.len;
                const float w = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * f);
                const float a = w * g.amp;
                wl += readSrc (0, g.pos, g.gen) * a * g.gl;
                wr += readSrc (1, g.pos, g.gen) * a * g.gr;
                g.pos += g.rate;
                if (++g.t >= g.len) g.active = false;
            }

            for (auto& d : drys)
            {
                if (! d.active) continue;
                float e;
                if (d.t < d.att) e = (float) d.t / (float) juce::jmax (1, d.att);
                else if (d.t < d.att + d.dec) e = 1.0f - (1.0f - d.sus) * (float) (d.t - d.att) / (float) juce::jmax (1, d.dec);
                else e = d.dec > 0 ? d.sus : 1.0f;
                if (d.t >= d.hold)
                {
                    const float base = d.dec > 0 ? d.sus : 1.0f;
                    e = base * (1.0f - (float) (d.t - d.hold) / (float) juce::jmax (1, d.rel));
                }
                if (d.fadeOut >= 0)
                {
                    const float x = (float) d.fadeOut / (float) juce::jmax (1, d.fadeLen);
                    e *= 0.5f + 0.5f * std::cos (juce::MathConstants<float>::pi * x);
                    if (++d.fadeOut >= d.fadeLen) { d.active = false; continue; }
                }
                e = juce::jmax (0.0f, e) * d.amp;
                wl += readSrc (0, d.pos, d.gen) * e;
                wr += readSrc (1, d.pos, d.gen) * e;
                d.pos += d.rate;
                if (++d.t >= d.hold + d.rel) d.active = false;
            }

            wl = lp.processSample (0, hp.processSample (0, wl));
            wr = lp.processSample (1, hp.processSample (1, wr));
            const float w = wetSm.getNextValue();
            l[i] = l[i] * (1.0f - w) + wl * w;
            r[i] = r[i] * (1.0f - w) + wr * w;
            ++curAge;
        }

        uiCell.store (curAge < curDur + (int) (0.05 * sr) ? curCell : -1);
        uiFrac.store (juce::jlimit (0.0f, 1.0f, (float) curAge / (float) juce::jmax (1, curDur)));
    }

    void ChopEngine::computePeaks (std::vector<float>& out, int count) const
    {
        out.assign ((size_t) count, 0.0f);
        const juce::SpinLock::ScopedLockType sl (sampleLock);
        const auto& view = haveFull ? rdL : capL;
        const int L = active ? active->getNumSamples() : (haveFull ? readLen : capLen);
        if (L < count) return;
        const int stp = L / count;
        float mx = 1.0e-6f;
        for (int i = 0; i < count; ++i)
        {
            float m = 0.0f;
            for (int k = i * stp; k < (i + 1) * stp; k += 8)
                m = juce::jmax (m, std::abs (active ? active->getSample (0, k) : view[(size_t) k]));
            out[(size_t) i] = m;
            mx = juce::jmax (mx, m);
        }
        for (auto& v : out) v /= mx;
    }

    std::vector<float> ChopEngine::computeOnsets() const
    {
        std::vector<float> res;
        const juce::SpinLock::ScopedLockType sl (sampleLock);
        const auto& view = haveFull ? rdL : capL;
        const int L = active ? active->getNumSamples() : (haveFull ? readLen : capLen);
        const double rate = active ? activeRate : sr;
        const int H = 512;
        if (L < H * 4) return res;
        std::vector<float> e;
        for (int i = 0; i + H < L; i += H)
        {
            double s = 0;
            for (int k = i; k < i + H; k += 2)
            {
                const float v = active ? active->getSample (0, k) : view[(size_t) k];
                s += v * v;
            }
            e.push_back ((float) std::sqrt (s / (H / 2)));
        }
        std::vector<float> fl (e.size(), 0.0f);
        double mean = 0;
        for (size_t i = 1; i < e.size(); ++i) { fl[i] = juce::jmax (0.0f, std::log (1.0e-4f + e[i]) - std::log (1.0e-4f + e[i - 1])); mean += fl[i]; }
        mean /= (double) fl.size();
        double var = 0;
        for (auto v : fl) var += (v - mean) * (v - mean);
        const double th = mean + 1.5 * std::sqrt (var / (double) fl.size());
        double last = -1;
        for (size_t i = 1; i + 1 < fl.size(); ++i)
            if (fl[i] > th && fl[i] >= fl[i - 1] && fl[i] >= fl[i + 1] && e[i] > 0.01f)
            {
                const double t = (double) i * H / rate;
                if (last < 0 || t - last > 0.07) { res.push_back ((float) juce::jmax (0.0, (double) i * H - 0.004 * rate) / (float) L); last = t; }
            }
        return res;
    }

    //==========================================================================
    void FxSlot::prepare (double sampleRate)
    {
        sr = sampleRate;
        bufL.assign ((size_t) (sr * 1.6) + 8, 0.0f);
        bufR.assign (bufL.size(), 0.0f);
        wp = 0;
        juce::dsp::ProcessSpec spec { sr, 512, 2 };
        svf.prepare (spec);
        svf.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        svf.setResonance (2.5f);
        reverb.setSampleRate (sr);
        reverb.reset();
        apL.fill (0); apR.fill (0);
        lastRoom = lastFreeze = -1;
    }

    float FxSlot::readTap (const std::vector<float>& b, float d) const noexcept
    {
        const int N = (int) b.size();
        float pos = (float) wp - d;
        while (pos < 0) pos += (float) N;
        const int i0 = (int) pos % N, i1 = (i0 + 1) % N;
        const float f = pos - std::floor (pos);
        return b[(size_t) i0] + (b[(size_t) i1] - b[(size_t) i0]) * f;
    }

    void FxSlot::process (float& l, float& r, int type, float amount, float mix, double bpm) noexcept
    {
        if (mix <= 0.0005f && type != 5 && type != 6) return;
        const float a = juce::jlimit (0.0f, 1.0f, amount / 100.0f);
        const float m = juce::jlimit (0.0f, 1.0f, mix / 100.0f);
        float wl = l, wr = r;
        const int N = (int) bufL.size();
        const float twoPi = juce::MathConstants<float>::twoPi;

        switch (type)
        {
            case 0: // bit reducer
            {
                const float q = std::pow (2.0f, 16.0f - a * 12.0f - 1.0f);
                const int hold = 1 + juce::roundToInt (a * 18.0f);
                if (holdCount++ % hold == 0) { holdL = std::round (l * q) / q; holdR = std::round (r * q) / q; }
                wl = holdL; wr = holdR;
                break;
            }
            case 1: // chorus
            {
                bufL[(size_t) wp] = l; bufR[(size_t) wp] = r;
                lfo += (0.5 + 4.0 * a) / sr; if (lfo > 1) lfo -= 1;
                const float dep = (0.002f + 0.006f * a) * (float) sr, base = 0.015f * (float) sr;
                const float d1 = base + dep * std::sin (twoPi * (float) lfo);
                const float d2 = base + dep * std::sin (twoPi * (float) (lfo + 0.5));
                wl = 0.5f * (l + readTap (bufL, d1));
                wr = 0.5f * (r + readTap (bufR, d2));
                wp = (wp + 1) % N;
                break;
            }
            case 2: // distortion
            {
                const float k = 1.0f + a * 25.0f, nk = 1.0f / std::tanh (k);
                wl = std::tanh (k * l) * nk * 0.7f;
                wr = std::tanh (k * r) * nk * 0.7f;
                break;
            }
            case 3: // filter
            {
                lfo += 0.5 / sr; if (lfo > 1) lfo -= 1;
                if ((holdCount++ & 31) == 0)
                    svf.setCutoffFrequency (juce::jlimit (40.0f, 18000.0f, 300.0f + a * 1500.0f + std::sin (twoPi * (float) lfo) * (150.0f + 2500.0f * a)));
                wl = svf.processSample (0, l);
                wr = svf.processSample (1, r);
                break;
            }
            case 4: // phaser
            {
                lfo += (0.2 + 1.6 * a) / sr; if (lfo > 1) lfo -= 1;
                const float f = 200.0f + 1400.0f * (0.5f + 0.5f * std::sin (twoPi * (float) lfo));
                const float t = std::tan (juce::MathConstants<float>::pi * f / (float) sr), c = (t - 1.0f) / (t + 1.0f);
                const float fb = 0.2f + 0.5f * a;
                float xl = l + fbL * fb, xr = r + fbR * fb;
                for (int k = 0; k < 8; ++k)
                {
                    const float yl = c * xl + apL[(size_t) k]; apL[(size_t) k] = xl - c * yl; xl = yl;
                    const float yr = c * xr + apR[(size_t) k]; apR[(size_t) k] = xr - c * yr; xr = yr;
                }
                fbL = xl; fbR = xr;
                wl = 0.5f * (l + xl); wr = 0.5f * (r + xr);
                break;
            }
            case 5: // reverb
            {
                const float room = 0.5f + 0.5f * a, frz = a >= 0.99f ? 1.0f : 0.0f;   // 100% = 아주 긴 꼬리
                if (room != lastRoom || frz != lastFreeze)
                {
                    juce::Reverb::Parameters pr;
                    pr.roomSize = frz > 0.5f ? 0.995f : juce::jmin (0.97f, room); pr.damping = frz > 0.5f ? 0.1f : 0.35f; pr.wetLevel = 0.6f; pr.dryLevel = 0.0f; pr.width = 1.0f; pr.freezeMode = 0.0f;
                    reverb.setParameters (pr);
                    lastRoom = room; lastFreeze = frz;
                }
                wl = l; wr = r;
                reverb.processStereo (&wl, &wr, 1);
                break;
            }
            default: // ping-pong delay (1/8)
            {
                const float d = (float) (60.0 / juce::jmax (40.0, bpm) / 2.0 * sr);
                const float fb = 0.2f + 0.6f * a;
                const float tl = readTap (bufL, juce::jmin (d, (float) N - 2)), tr = readTap (bufR, juce::jmin (d, (float) N - 2));
                bufL[(size_t) wp] = l + tr * fb;
                bufR[(size_t) wp] = tl * fb;
                wp = (wp + 1) % N;
                wl = tl; wr = tr;
                break;
            }
        }
        l = l * (1.0f - m) + wl * m;
        r = r * (1.0f - m) + wr * m;
    }

    void MasterPolish::prepare (double sampleRate)
    {
        sr = sampleRate;
        juce::dsp::ProcessSpec spec { sr, 512, 2 };
        hpF.prepare (spec); lpF.prepare (spec);
        hpF.setType (juce::dsp::StateVariableTPTFilterType::highpass);
        lpF.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        env = 0; gain = 1; lastLow = lastHigh = -1;
    }

    void MasterPolish::process (float& l, float& r, float comp, float lowCut, float highCut) noexcept
    {
        if (lowCut > 20.5f)
        {
            if (lowCut != lastLow) { hpF.setCutoffFrequency (lowCut); lastLow = lowCut; }
            l = hpF.processSample (0, l); r = hpF.processSample (1, r);
        }
        if (highCut < 19900.0f)
        {
            if (highCut != lastHigh) { lpF.setCutoffFrequency (juce::jmin (highCut, (float) sr * 0.45f)); lastHigh = highCut; }
            l = lpF.processSample (0, l); r = lpF.processSample (1, r);
        }
        if (comp > 0.5f)
        {
            const float c = comp / 100.0f;
            const float a = juce::jmax (std::abs (l), std::abs (r));
            env = a > env ? env + (a - env) * 0.01f : env * 0.9997f;
            const float th = juce::Decibels::decibelsToGain (-c * 30.0f), ratio = 1.0f + c * 5.0f;
            const float gt = env > th ? std::pow (th / env, 1.0f - 1.0f / ratio) : 1.0f;
            gain += (gt - gain) * 0.005f;
            const float mk = 1.0f + c * 0.7f;
            l *= gain * mk; r *= gain * mk;
        }
    }

    //==========================================================================
    void Punch::prepare (double sampleRate, int maxBlock)
    {
        sr = sampleRate;
        juce::dsp::ProcessSpec spec { sr, (juce::uint32) juce::jmax (1, maxBlock), 2 };
        x1.prepare (spec); x2.prepare (spec);
        x1.setCutoffFrequency (200.0f);
        x2.setCutoffFrequency (3000.0f);
        ef.fill (0); es.fill (0); eb.fill (0); gs.fill (1);
    }

    void Punch::process (float& l, float& r, const PunchParams& pp, float stageGain) noexcept
    {
        const float inL = l, inR = r;
        peakIn = juce::jmax (peakIn, std::abs (l));
        if (stageGain <= 0.0005f) { peakOut = juce::jmax (peakOut, std::abs (l)); return; }

        const float s = (float) sr;
        const float aF = std::exp (-1.0f / (0.0005f * s)), rF = std::exp (-1.0f / (pp.att / 1000.0f * s));
        const float aS = std::exp (-1.0f / (0.02f * s)), rB = std::exp (-1.0f / (pp.bodyTime / 1000.0f * s));
        const float sens = 0.3f + pp.sens / 100.0f * 2.0f, sm = std::exp (-1.0f / (0.001f * s));
        const float gB = juce::Decibels::decibelsToGain (pp.body);

        float bandL[3] = { l, 0, 0 }, bandR[3] = { r, 0, 0 };
        int nb = 1;
        if (pp.band == 1)
        {
            float loL, hiL, loR, hiR, midL, topL, midR, topR;
            x1.processSample (0, l, loL, hiL);
            x1.processSample (1, r, loR, hiR);
            x2.processSample (0, hiL, midL, topL);
            x2.processSample (1, hiR, midR, topR);
            bandL[0] = loL; bandL[1] = midL; bandL[2] = topL;
            bandR[0] = loR; bandR[1] = midR; bandR[2] = topR;
            nb = 3;
        }
        const float off[3] = { pp.lo, pp.mid, pp.hi };
        float ol = 0, orr = 0;
        for (int b = 0; b < nb; ++b)
        {
            const auto i = (size_t) b;
            const float x = juce::jmax (std::abs (bandL[b]), std::abs (bandR[b]));
            ef[i] = x > ef[i] ? aF * ef[i] + (1 - aF) * x : rF * ef[i] + (1 - rF) * x;
            es[i] = aS * es[i] + (1 - aS) * x;
            eb[i] = x > eb[i] ? x : rB * eb[i] + (1 - rB) * x;
            float t = juce::jmax (0.0f, ef[i] - es[i]) / (ef[i] + 1.0e-6f);
            t = juce::jmin (1.0f, t * sens);
            const float body = juce::jmin (1.0f, eb[i] > 1.0e-4f ? es[i] / eb[i] : 0.0f) * (1.0f - t);
            const float gT = juce::Decibels::decibelsToGain (pp.trans + (nb == 3 ? off[b] : 0.0f));
            const float g = 1.0f + (gT - 1.0f) * t + (gB - 1.0f) * body;
            gs[i] = sm * gs[i] + (1 - sm) * g;
            ol += bandL[b] * gs[i];
            orr += bandR[b] * gs[i];
        }
        if (pp.clip > 0)
        {
            const float dr = juce::Decibels::decibelsToGain (pp.drive), nrm = 1.0f / std::sqrt (dr);
            ol *= dr; orr *= dr;
            if (pp.clip == 1) { ol = std::tanh (ol); orr = std::tanh (orr); }
            else { ol = juce::jlimit (-0.9f, 0.9f, ol); orr = juce::jlimit (-0.9f, 0.9f, orr); }
            ol *= nrm; orr *= nrm;
        }
        if (pp.delta) { ol -= inL; orr -= inR; }
        const float m = pp.mix / 100.0f * stageGain;
        l = inL * (1.0f - m) + ol * m;
        r = inR * (1.0f - m) + orr * m;
        peakOut = juce::jmax (peakOut, std::abs (l));
    }
}
