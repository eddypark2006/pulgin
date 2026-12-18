#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

namespace PD
{
    float lengthBeats (int lengthIndex) noexcept
    {
        static constexpr float beats[] = { 4.0f, 8.0f, 16.0f };
        return beats[juce::jlimit (0, 2, lengthIndex)];
    }

    float evaluate (const PointList& pts, float beat) noexcept
    {
        const auto n = pts.size();
        if (n == 0) return 0.0f;
        if (beat <= pts.front().x) return pts.front().y;

        for (size_t i = 0; i + 1 < n; ++i)
        {
            const auto& a = pts[i];
            const auto& b = pts[i + 1];
            if (beat >= a.x && beat <= b.x)
            {
                if (b.x <= a.x) return b.y;
                if (a.shape == Step) return beat < b.x ? a.y : b.y;
                float t = (beat - a.x) / (b.x - a.x);
                if (a.shape == Smooth) t = 0.5f * (1.0f - std::cos (juce::MathConstants<float>::pi * t));
                return a.y + (b.y - a.y) * t;
            }
        }
        return pts.back().y;
    }

    //==========================================================================
    PointsModel::PointsModel()
    {
        lists[0] = { { 0.0f, 0.6f, Smooth }, { 8.0f, 0.6f, Smooth } };
        lists[1] = { { 0.0f, 0.0f, Linear }, { 2.0f, 10.0f, Smooth }, { 4.0f, 0.0f, Step },
                     { 5.0f, -7.0f, Smooth }, { 8.0f, 0.0f, Smooth } };
    }

    PointList PointsModel::get (int mode) const
    {
        const juce::SpinLock::ScopedLockType sl (lock);
        return lists[(size_t) juce::jlimit (0, 1, mode)];
    }

    void PointsModel::set (int mode, PointList newPoints)
    {
        std::sort (newPoints.begin(), newPoints.end(), [] (const Point& a, const Point& b) { return a.x < b.x; });
        if ((int) newPoints.size() > maxPoints) newPoints.resize ((size_t) maxPoints);
        if (newPoints.size() < 2) return;
        {
            const juce::SpinLock::ScopedLockType sl (lock);
            lists[(size_t) juce::jlimit (0, 1, mode)] = std::move (newPoints);
        }
        ++ver;
    }

    void PointsModel::scaleX (float factor)
    {
        {
            const juce::SpinLock::ScopedLockType sl (lock);
            for (auto& l : lists)
                for (auto& p : l)
                    p.x *= factor;
        }
        ++ver;
    }

    void PointsModel::pullForAudio (std::array<PointList, 2>& dest, uint32_t& seen) const noexcept
    {
        const auto v = ver.load();
        if (v == seen) return;

        const juce::SpinLock::ScopedTryLockType sl (lock);
        if (! sl.isLocked()) return;

        for (size_t i = 0; i < 2; ++i)
            dest[i].assign (lists[i].begin(), lists[i].end()); // 미리 확보한 용량 안에서 복사

        seen = v;
    }

    juce::ValueTree PointsModel::toValueTree() const
    {
        juce::ValueTree tree ("Points");
        const juce::SpinLock::ScopedLockType sl (lock);
        for (int m = 0; m < 2; ++m)
        {
            juce::ValueTree list ("List");
            list.setProperty ("mode", m, nullptr);
            for (auto& p : lists[(size_t) m])
            {
                juce::ValueTree pt ("P");
                pt.setProperty ("x", p.x, nullptr);
                pt.setProperty ("y", p.y, nullptr);
                pt.setProperty ("s", p.shape, nullptr);
                list.appendChild (pt, nullptr);
            }
            tree.appendChild (list, nullptr);
        }
        return tree;
    }

    void PointsModel::fromValueTree (const juce::ValueTree& tree)
    {
        if (! tree.isValid()) return;
        for (auto list : tree)
        {
            const int m = list.getProperty ("mode", -1);
            if (m < 0 || m > 1) continue;
            PointList pts;
            for (auto pt : list)
                pts.push_back ({ (float) pt.getProperty ("x", 0.0f), (float) pt.getProperty ("y", 0.0f),
                                 juce::jlimit (0, 2, (int) pt.getProperty ("s", 0)) });
            set (m, std::move (pts));
        }
    }

    //==========================================================================
    float RandGen::next (double t, float hz, float smoothPct, float chaos, float spike) noexcept
    {
        hz = juce::jmax (0.05f, hz);
        if (start < 0.0 || t - start >= interval || t < start)
        {
            prev = last;
            start = t;
            interval = (1.0 / hz) * std::exp ((rng.nextDouble() * 2.0 - 1.0) * chaos * 1.7);
            jump = rng.nextFloat() < spike * 0.35f;

            if (! jump && rng.nextFloat() < chaos * 0.25f)
                target = last; // 잠깐 멈춤
            else
                target = (rng.nextFloat() * 2.0f - 1.0f) * (jump ? 2.2f : 1.0f);
        }

        float v;
        if (smoothPct < 1.0f || jump)
            v = target;
        else
        {
            const double tr = juce::jmax (1.0e-4, interval * smoothPct / 100.0);
            const float u = (float) juce::jmin (1.0, (t - start) / tr);
            v = prev + (target - prev) * 0.5f * (1.0f - std::cos (juce::MathConstants<float>::pi * u));
        }
        last = v;
        return v;
    }
}

//==============================================================================
PitchDriftProcessor::PitchDriftProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    for (auto* prm : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm))
            params[std::string_view (r->paramID.toRawUTF8())] = apvts.getRawParameterValue (r->paramID);

    for (auto& l : audioPts) l.reserve ((size_t) PD::maxPoints);
}

juce::AudioProcessorValueTreeState::ParameterLayout PitchDriftProcessor::createLayout()
{
    using namespace PD;
    using FloatP = juce::AudioParameterFloat;
    using Range = juce::NormalisableRange<float>;
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> ps;

    auto pid = [] (const char* id) { return juce::ParameterID { id, 1 }; };
    auto pct = [&] (const char* id, const char* name, float def, float max = 100.0f)
    {
        ps.push_back (std::make_unique<FloatP> (pid (id), name, Range (0.0f, max, 1.0f), def,
                                                juce::AudioParameterFloatAttributes().withLabel ("%")));
    };
    auto hz = [&] (const char* id, const char* name, float def)
    {
        Range r (0.5f, 20.0f, 0.1f);
        r.setSkewForCentre (4.0f);
        ps.push_back (std::make_unique<FloatP> (pid (id), name, r, def,
                                                juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    };

    ps.push_back (std::make_unique<juce::AudioParameterChoice> (pid (ID::mode), "Mode", juce::StringArray { "Random", "Draw" }, 0));
    ps.push_back (std::make_unique<juce::AudioParameterChoice> (pid (ID::length), "Length", juce::StringArray { "1 Bar", "2 Bars", "4 Bars" }, 1));
    ps.push_back (std::make_unique<juce::AudioParameterChoice> (pid (ID::snap), "Snap", juce::StringArray { "1/16", "Off" }, 0));

    ps.push_back (std::make_unique<FloatP> (pid (ID::rAmount), "Random Amount", Range (0.0f, 12.0f, 0.1f), 1.5f,
                                            juce::AudioParameterFloatAttributes().withLabel ("st")));
    hz (ID::rSpeed, "Random Speed", 4.0f);
    pct (ID::rSmooth, "Random Smooth", 70.0f);
    pct (ID::rMix, "Random Mix", 100.0f);

    pct (ID::dAmount, "Draw Amount", 100.0f);
    ps.push_back (std::make_unique<FloatP> (pid (ID::dGlide), "Draw Glide", Range (0.0f, 300.0f, 1.0f), 30.0f,
                                            juce::AudioParameterFloatAttributes().withLabel ("ms")));
    pct (ID::dMix, "Draw Mix", 100.0f);

    pct (ID::chaos, "Chaos", 0.0f);
    pct (ID::spike, "Spike", 0.0f);

    ps.push_back (std::make_unique<juce::AudioParameterInt> (pid (ID::transpose), "Transpose", -24, 12, 0,
                                                             juce::AudioParameterIntAttributes().withLabel ("st")));
    ps.push_back (std::make_unique<juce::AudioParameterChoice> (pid (ID::direction), "Direction", juce::StringArray { "Both", "Down", "Up" }, 0));

    pct (ID::dlyWet, "Delay Wet", 0.0f);
    hz (ID::dlySpeed, "Delay Speed", 3.0f);
    ps.push_back (std::make_unique<FloatP> (pid (ID::dlyTime), "Delay Time", Range (2.0f, 50.0f, 1.0f), 15.0f,
                                            juce::AudioParameterFloatAttributes().withLabel ("ms")));

    {
        Range r (60.0f, 2000.0f, 1.0f);
        r.setSkewForCentre (300.0f);
        ps.push_back (std::make_unique<FloatP> (pid (ID::xover), "Split", r, 250.0f,
                                                juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    }
    pct (ID::crush, "Crush", 0.0f);

    pct (ID::loVol, "Bass Volume", 100.0f, 150.0f);
    pct (ID::loShape, "Bass Waveshape", 0.0f);
    pct (ID::loRamt, "Bass Random Amount", 0.0f);
    hz (ID::loRspd, "Bass Random Speed", 4.0f);
    pct (ID::hiVol, "High Volume", 100.0f, 150.0f);
    pct (ID::hiShape, "High Waveshape", 0.0f);
    pct (ID::hiRamt, "High Random Amount", 0.0f);
    hz (ID::hiRspd, "High Random Speed", 4.0f);

    return { ps.begin(), ps.end() };
}

bool PitchDriftProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void PitchDriftProcessor::prepareStretch()
{
    // 80ms 블록 / 20ms 간격: 저음 품질과 지연 사이 절충
    stretch.configure (numCh, (int) (sr * 0.08), (int) (sr * 0.02));
    stretch.reset();
    latency = stretch.inputLatency() + stretch.outputLatency();
    setLatencySamples (latency);

    dryDelayBuf.setSize (numCh, latency + 1, false, true, true);
    dryDelayBuf.clear();
    dryWritePos = 0;
}

void PitchDriftProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    maxBlock = juce::jmax (1, samplesPerBlock);
    numCh = juce::jlimit (1, 2, getTotalNumOutputChannels());

    prepareStretch();
    wetBuf.setSize (numCh, maxBlock, false, true, true);

    juce::dsp::ProcessSpec spec { sr, (juce::uint32) maxBlock, (juce::uint32) numCh };
    xoverFilt.prepare (spec);
    xoverCurrent = p (PD::ID::xover);
    xoverFilt.setCutoffFrequency (xoverCurrent);

    delay.prepare (spec);
    delay.setMaximumDelayInSamples ((int) (sr * 0.06) + 8);
    delay.reset();
    delaySamplesSm = (float) (p (PD::ID::dlyTime) / 1000.0 * sr);

    loSm.reset (sr);
    hiSm.reset (sr);
    for (auto* b : { &loSm, &hiSm })
    {
        b->pre.setCurrentAndTargetValue (1.0f);
        b->comp.setCurrentAndTargetValue (1.0f);
        b->blend.setCurrentAndTargetValue (0.0f);
        b->vol.setCurrentAndTargetValue (1.0f);
    }
    dlyWetSm.reset (sr, 0.02);
    dlyDrySm.reset (sr, 0.02);
    dlyWetSm.setCurrentAndTargetValue (p (PD::ID::dlyWet) / 100.0f);
    dlyDrySm.setCurrentAndTargetValue (1.0f - p (PD::ID::dlyWet) / 250.0f);

    for (auto* r : { &rPitch, &rLo, &rHi, &rDly }) r->reset();
    timeSec = 0.0;
    smoothedSemis = 0.0f;
    seenVersion = 0;
}

void PitchDriftProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    using namespace PD;
    juce::ScopedNoDenormals noDenormals;

    const int n = buffer.getNumSamples();
    const int chIn = juce::jmin (getTotalNumInputChannels(), numCh);
    for (int ch = chIn; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, n);
    if (n == 0 || chIn == 0) return;

    if (n > wetBuf.getNumSamples())
        wetBuf.setSize (numCh, n, false, true, true); // 호스트가 약속보다 큰 블록을 줄 때만

    points.pullForAudio (audioPts, seenVersion);

    // --- 파라미터 ---
    const int mode       = (int) p (ID::mode);
    const float L        = lengthBeats ((int) p (ID::length));
    const float rAmount  = p (ID::rAmount), rSpeed = p (ID::rSpeed), rSmooth = p (ID::rSmooth);
    const float dAmount  = p (ID::dAmount) / 100.0f, dGlide = p (ID::dGlide);
    const float mix      = (mode == 0 ? p (ID::rMix) : p (ID::dMix)) / 100.0f;
    const float chaos    = p (ID::chaos) / 100.0f, spike = p (ID::spike) / 100.0f;
    const float transpose = p (ID::transpose);
    const int dir        = (int) p (ID::direction);
    const float dlyWet   = p (ID::dlyWet) / 100.0f, dlySpeed = p (ID::dlySpeed), dlyTime = p (ID::dlyTime);
    const float xover    = p (ID::xover), crush = p (ID::crush) / 100.0f;
    const float loVol = p (ID::loVol) / 100.0f, loShape = p (ID::loShape) / 100.0f, loRamt = p (ID::loRamt) / 100.0f, loRspd = p (ID::loRspd);
    const float hiVol = p (ID::hiVol) / 100.0f, hiShape = p (ID::hiShape) / 100.0f, hiRamt = p (ID::hiRamt) / 100.0f, hiRspd = p (ID::hiRspd);

    // --- 재생 위치 (Logic 템포/마디에 동기화) ---
    double bpm = 120.0, ppq = freePpq;
    bool playing = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = juce::jlimit (20.0, 400.0, *b);
            playing = pos->getIsPlaying();
            if (playing)
                if (auto q = pos->getPpqPosition()) ppq = *q;
        }
    const double ppqPerSample = bpm / 60.0 / sr;

    const float bits = 16.0f - crush * 13.5f;
    const float crushQ = std::pow (2.0f, bits - 1.0f);
    const float delayCoef = 1.0f - std::exp (-1.0f / (0.03f * (float) sr));

    float randNorm = 0.0f, total = transpose, effLo = 0.0f, effHi = 0.0f;
    float beatAtStart = 0.0f;

    constexpr int chunk = 32;
    for (int pos = 0; pos < n; pos += chunk)
    {
        const int len = juce::jmin (chunk, n - pos);
        const double dt = len / sr;

        double beat = std::fmod (ppq + pos * ppqPerSample, (double) L);
        if (beat < 0.0) beat += L;
        if (pos == 0) beatAtStart = (float) beat;

        // --- 음정 계산 ---
        float target, tau;
        if (mode == 0)
        {
            float r = rPitch.next (timeSec, rSpeed, rSmooth, chaos, spike);
            if (dir == 1) r = -std::abs (r);
            else if (dir == 2) r = std::abs (r);
            const float env = evaluate (audioPts[0], (float) beat);
            randNorm = r * env;
            target = randNorm * rAmount;
            tau = 0.004f;
        }
        else
        {
            target = evaluate (audioPts[1], (float) beat) * dAmount;
            tau = dGlide / 3000.0f;
        }
        if (tau < 0.0005f) smoothedSemis = target;
        else smoothedSemis += (target - smoothedSemis) * (1.0f - std::exp (-(float) dt / tau));

        total = juce::jlimit (-36.0f, 24.0f, smoothedSemis + transpose);
        stretch.setTransposeSemitones (total);

        // --- 피치 시프트 ---
        const float* inPtr[2] = { buffer.getReadPointer (0, pos), buffer.getReadPointer (chIn > 1 ? 1 : 0, pos) };
        float* outPtr[2] = { wetBuf.getWritePointer (0, pos), wetBuf.getWritePointer (numCh > 1 ? 1 : 0, pos) };
        stretch.process (inPtr, len, outPtr, len);

        // --- 셰이퍼 / 딜레이 목표값 ---
        auto bandEff = [] (float shape, float ramt, float r) { return juce::jlimit (0.0f, 1.0f, shape + ramt * juce::jlimit (-1.0f, 1.0f, r) * 0.6f); };
        effLo = bandEff (loShape, loRamt, rLo.next (timeSec, loRspd, 50.0f, chaos, spike));
        effHi = bandEff (hiShape, hiRamt, rHi.next (timeSec, hiRspd, 50.0f, chaos, spike));
        auto setBand = [] (BandSmooth& b, float eff, float vol)
        {
            b.pre.setTargetValue (1.0f + eff * 18.0f);
            b.comp.setTargetValue (1.0f / (1.0f + eff * 3.5f));
            b.blend.setTargetValue (juce::jmin (1.0f, eff * 3.0f));
            b.vol.setTargetValue (vol);
        };
        setBand (loSm, effLo, loVol);
        setBand (hiSm, effHi, hiVol);

        xoverCurrent += (xover - xoverCurrent) * 0.2f;
        xoverFilt.setCutoffFrequency (xoverCurrent);

        const float rd = juce::jlimit (-1.0f, 1.0f, rDly.next (timeSec, dlySpeed, 80.0f, chaos, spike));
        const float delayTarget = dlyTime / 1000.0f * (float) sr * (0.3f + 0.7f * (rd + 1.0f) * 0.5f);
        dlyWetSm.setTargetValue (dlyWet);
        dlyDrySm.setTargetValue (1.0f - dlyWet / 2.5f);

        // --- 샘플 처리 ---
        for (int i = 0; i < len; ++i)
        {
            const int s = pos + i;
            const float lp = loSm.pre.getNextValue(), lc = loSm.comp.getNextValue(), lb = loSm.blend.getNextValue(), lv = loSm.vol.getNextValue();
            const float hp = hiSm.pre.getNextValue(), hc = hiSm.comp.getNextValue(), hb = hiSm.blend.getNextValue(), hv = hiSm.vol.getNextValue();
            const float dw = dlyWetSm.getNextValue(), dd = dlyDrySm.getNextValue();
            delaySamplesSm += (delayTarget - delaySamplesSm) * delayCoef;

            const int readPos = dryWritePos; // 링 버퍼 크기 = latency + 1 → 쓰기 전 위치가 latency 샘플 전
            for (int ch = 0; ch < numCh; ++ch)
            {
                const int inCh = juce::jmin (ch, chIn - 1);
                const float in = buffer.getSample (inCh, s);
                float* ring = dryDelayBuf.getWritePointer (ch);
                const float dry = ring[readPos];
                ring[readPos] = in;

                float x = dry * (1.0f - mix) + wetBuf.getSample (ch, s) * mix;

                // Split Shaper (Bass / High 각각)
                float lo, hi;
                xoverFilt.processSample (ch, x, lo, hi);
                const float loW = std::tanh (lp * lo) * lc;
                const float hiW = std::tanh (hp * hi) * hc;
                float y = (lo + (loW - lo) * lb) * lv + (hi + (hiW - hi) * hb) * hv;

                if (crush > 0.001f)
                    y = std::round (y * crushQ) / crushQ;

                // Random Delay
                delay.pushSample (ch, y);
                const float d = delay.popSample (ch, juce::jmax (1.0f, delaySamplesSm));
                y = y * dd + d * dw;

                buffer.setSample (ch, s, y);
            }
            dryWritePos = (dryWritePos + 1) % dryDelayBuf.getNumSamples();
        }

        timeSec += dt;
    }

    if (! playing) freePpq += n * ppqPerSample;
    if (freePpq > 1.0e6) freePpq = std::fmod (freePpq, 64.0);

    uiBeat.store (beatAtStart);
    uiRandNorm.store (randNorm);
    uiSemis.store (total);
    uiLoDrive.store (effLo);
    uiHiDrive.store (effHi);
    uiPlaying.store (playing);
}

//==============================================================================
int PitchDriftProcessor::getNumPrograms()
{
    return (int) PD::getPresets().size() + 1; // 0번 = 기본값
}

const juce::String PitchDriftProcessor::getProgramName (int index)
{
    if (index <= 0) return juce::String::fromUTF8 ("기본값 (Init)");
    const auto& ps = PD::getPresets();
    if (index > (int) ps.size()) return {};
    const auto& pr = ps[(size_t) index - 1];
    return juce::String::fromUTF8 (pr.category) + " - " + juce::String::fromUTF8 (pr.name);
}

void PitchDriftProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= getNumPrograms()) return;
    currentProgram = index;
    applyPreset (index);
}

void PitchDriftProcessor::setParam (const juce::String& id, float realValue)
{
    if (auto* prm = apvts.getParameter (id))
        prm->setValueNotifyingHost (prm->convertTo0to1 (realValue));
}

void PitchDriftProcessor::applyPreset (int index)
{
    for (auto& [id, v] : PD::defaultValues())
        setParam (id, v);

    if (index <= 0)
    {
        setParam (PD::ID::mode, 0.0f);
        setParam (PD::ID::length, 1.0f);
        PD::PointsModel fresh;
        points.set (0, fresh.get (0));
        points.set (1, fresh.get (1));
    }
    else
    {
        const auto& pr = PD::getPresets()[(size_t) index - 1];
        for (auto& [id, v] : pr.values)
            setParam (id, v);

        setParam (PD::ID::mode, (float) pr.mode);
        setParam (PD::ID::length, pr.bars == 1 ? 0.0f : pr.bars == 2 ? 1.0f : 2.0f);

        PD::PointList pts;
        for (auto& a : pr.points)
            pts.push_back ({ a[0], a[1], a[2] < 0 ? pr.defaultShape : (int) a[2] });
        points.set (pr.mode, std::move (pts));
    }

    currentProgram = index;
    ++presetChangeCounter;
}

//==============================================================================
void PitchDriftProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.removeChild (state.getChildWithName ("Points"), nullptr);
    state.appendChild (points.toValueTree(), nullptr);
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void PitchDriftProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto state = juce::ValueTree::fromXml (*xml);
        if (! state.hasType (apvts.state.getType())) return;

        points.fromValueTree (state.getChildWithName ("Points"));
        currentProgram = state.getProperty ("program", 0);
        state.removeChild (state.getChildWithName ("Points"), nullptr);
        apvts.replaceState (state);
        ++presetChangeCounter;
    }
}

juce::AudioProcessorEditor* PitchDriftProcessor::createEditor()
{
    return new PitchDriftEditor (*this);
}

#if ! PITCHDRIFT_TEST
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PitchDriftProcessor();
}
#endif
