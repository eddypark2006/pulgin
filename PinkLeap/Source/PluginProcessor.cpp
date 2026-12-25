#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"
#include "I18n.h"

namespace PD
{
    float lengthBeats (int lengthIndex) noexcept
    {
        static constexpr float beats[] = { 4.0f, 8.0f, 16.0f, 32.0f, 64.0f };
        return beats[juce::jlimit (0, numLengths - 1, lengthIndex)];
    }

    float snapBeats (int snapIndex) noexcept
    {
        static constexpr float s[] = { 0.25f, 0.5f, 1.0f, 0.0f };
        return s[juce::jlimit (0, 3, snapIndex)];
    }

    const std::vector<float>& lockSteps (int lockMode)
    {
        static const std::vector<float> none;
        static const std::vector<float> oct { -36, -24, -12, 0, 12, 24 };
        static const std::vector<float> fifth { -36, -31, -29, -24, -19, -17, -12, -7, -5, 0, 5, 7, 12, 17, 19, 24 };
        return lockMode == 1 ? oct : lockMode == 2 ? fifth : none;
    }

    float quantizeLock (float semis, int lockMode) noexcept
    {
        const auto& steps = lockSteps (lockMode);
        if (steps.empty()) return semis;
        float best = 0.0f, bestD = 1.0e9f;
        for (auto s : steps)
            if (const float d = std::abs (s - semis); d < bestD) { bestD = d; best = s; }
        return best;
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

    int shapeAt (const PointList& pts, float beat) noexcept
    {
        for (size_t i = 0; i + 1 < pts.size(); ++i)
            if (beat >= pts[i].x && beat < pts[i + 1].x)
                return pts[i].shape;
        return Step;
    }

    PointList shiftPoints (const PointList& src, float d, float L)
    {
        if (src.size() < 2 || L <= 0.0f) return src;
        auto wrap = [L] (float x) { return std::fmod (std::fmod (x, L) + L, L); };

        PointList body;
        for (size_t i = 0; i + 1 < src.size(); ++i)
        {
            const float x = wrap (src[i].x + d);
            if (x > 1.0e-4f && x < L - 1.0e-4f)
                body.push_back ({ x, src[i].y, src[i].shape });
        }

        const float b0 = wrap (-d);
        int s0 = src.front().shape;
        for (size_t i = 0; i + 1 < src.size(); ++i)
            if (b0 >= src[i].x && b0 < src[i + 1].x) s0 = src[i].shape;
        const float y0 = evaluate (src, b0);

        body.push_back ({ 0.0f, y0, s0 });
        std::sort (body.begin(), body.end(), [] (const Point& a, const Point& b) { return a.x < b.x; });
        body.push_back ({ L, y0, s0 });
        return body;
    }

    PointList duplicatePoints (const PointList& src, float L)
    {
        if (src.size() < 2) return src;
        PointList out;
        for (size_t i = 0; i + 1 < src.size(); ++i) out.push_back (src[i]);
        for (size_t i = 0; i + 1 < src.size(); ++i) out.push_back ({ src[i].x + L, src[i].y, src[i].shape });
        out.push_back ({ src.back().x + L, src.back().y, src.back().shape });
        return out;
    }

    PointList defaultRandomPoints (float L) { return { { 0.0f, 1.0f, Step }, { L, 1.0f, Step } }; }

    PointList cleanJumpPoints()
    {
        return { { 0, 0, Step }, { 1, 12, Step }, { 2, 0, Step }, { 3, 12, Step }, { 4, 0, Step } };
    }

    const std::vector<std::pair<const char*, float>>& defaultValues()
    {
        static const std::vector<std::pair<const char*, float>> d {
            { ID::keyLock, 1 },
            { ID::rAmount, 1.5f }, { ID::rSpeed, 4 }, { ID::rSmooth, 70 }, { ID::rMix, 100 },
            { ID::dAmount, 100 }, { ID::dGlide, 10 }, { ID::dMix, 100 },
            { ID::chaos, 0 }, { ID::spike, 0 }, { ID::transpose, 0 }, { ID::direction, 0 },
            { ID::dlyWet, 0 }, { ID::dlySpeed, 3 }, { ID::dlyTime, 15 }, { ID::xover, 250 },
            { ID::loVol, 100 }, { ID::loShape, 0 }, { ID::loRamt, 0 }, { ID::loRspd, 4 },
            { ID::hiVol, 100 }, { ID::hiShape, 0 }, { ID::hiRamt, 0 }, { ID::hiRspd, 4 },
            { ID::tSat, 0 }, { ID::tClipMode, 0 }, { ID::tDrive, 0 }, { ID::tDens, 0 }, { ID::tClip, 0 },
            { ID::tBits, 24 }, { ID::tRate, 48000 }, { ID::tNoise, 0 }, { ID::tTone, 20000 },
            { ID::tWiden, 0 }, { ID::tComp, 0 }, { ID::tMix, 100 },
            { ID::gMix, 0 }, { ID::gSize, 80 }, { ID::gDens, 15 }, { ID::gPitch, 0 }, { ID::gSpread, 0 },
            { ID::gRev, 0 }, { ID::gScat, 100 }, { ID::gFb, 0 }, { ID::gWidth, 60 }, { ID::gQuant, 2 },
        };
        return d;
    }

    //==========================================================================
    PointsModel::PointsModel()
    {
        lists[0] = defaultRandomPoints (4.0f);
        lists[1] = cleanJumpPoints();
    }

    PointList PointsModel::get (int mode) const
    {
        const juce::SpinLock::ScopedLockType sl (lock);
        return lists[(size_t) juce::jlimit (0, 1, mode)];
    }

    void PointsModel::set (int mode, PointList newPoints)
    {
        std::stable_sort (newPoints.begin(), newPoints.end(), [] (const Point& a, const Point& b) { return a.x < b.x; });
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
                for (auto& pt : l)
                    pt.x *= factor;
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
            dest[i].assign (lists[i].begin(), lists[i].end());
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
            for (auto& pt : lists[(size_t) m])
            {
                juce::ValueTree t ("P");
                t.setProperty ("x", pt.x, nullptr);
                t.setProperty ("y", pt.y, nullptr);
                t.setProperty ("s", pt.shape, nullptr);
                list.appendChild (t, nullptr);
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
            for (auto t : list)
                pts.push_back ({ (float) t.getProperty ("x", 0.0f), (float) t.getProperty ("y", 0.0f),
                                 juce::jlimit (0, 2, (int) t.getProperty ("s", 2)) });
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
            if (! jump && rng.nextFloat() < chaos * 0.25f) target = last;
            else target = (rng.nextFloat() * 2.0f - 1.0f) * (jump ? 2.2f : 1.0f);
        }

        float v;
        if (smoothPct < 1.0f || jump) v = target;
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
    for (auto& g : uiGrains) g.store (0.0f);
}

juce::AudioProcessorValueTreeState::ParameterLayout PitchDriftProcessor::createLayout()
{
    using namespace PD;
    using FloatP = juce::AudioParameterFloat;
    using Range = juce::NormalisableRange<float>;
    using Attr = juce::AudioParameterFloatAttributes;
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> ps;

    auto pid = [] (const char* id) { return juce::ParameterID { id, 1 }; };
    auto fp = [&] (const char* id, const char* name, Range r, float def, const char* label)
    {
        ps.push_back (std::make_unique<FloatP> (pid (id), name, r, def, Attr().withLabel (label)));
    };
    auto pct = [&] (const char* id, const char* name, float def, float max = 100.0f) { fp (id, name, Range (0.0f, max, 1.0f), def, "%"); };
    auto hz = [&] (const char* id, const char* name, float def)
    {
        Range r (0.5f, 20.0f, 0.1f);
        r.setSkewForCentre (4.0f);
        fp (id, name, r, def, "Hz");
    };
    auto choice = [&] (const char* id, const char* name, juce::StringArray items, int def)
    {
        ps.push_back (std::make_unique<juce::AudioParameterChoice> (pid (id), name, items, def));
    };
    auto custom = [&] (const char* id, const char* name, Range r, float def, std::function<juce::String (float, int)> toText)
    {
        ps.push_back (std::make_unique<FloatP> (pid (id), name, r, def, Attr().withStringFromValueFunction (std::move (toText))));
    };

    choice (ID::mode, "Mode", { "Random", "Draw" }, 1);
    choice (ID::length, "Length", { "1 Bar", "2 Bars", "4 Bars", "8 Bars", "16 Bars" }, 0);
    choice (ID::snap, "Snap", { "1/16", "1/8", "1/4", "Off" }, 0);
    choice (ID::keyLock, "Key Lock", { "Off", "Octaves", "Fifths" }, 1);

    fp (ID::rAmount, "Random Amount", Range (0.0f, 24.0f, 0.1f), 1.5f, "st");
    hz (ID::rSpeed, "Random Speed", 4.0f);
    pct (ID::rSmooth, "Random Smooth", 70.0f);
    pct (ID::rMix, "Random Mix", 100.0f);
    pct (ID::dAmount, "Draw Amount", 100.0f);
    fp (ID::dGlide, "Draw Glide", Range (0.0f, 300.0f, 1.0f), 10.0f, "ms");
    pct (ID::dMix, "Draw Mix", 100.0f);
    pct (ID::chaos, "Chaos", 0.0f);
    pct (ID::spike, "Spike", 0.0f);
    ps.push_back (std::make_unique<juce::AudioParameterInt> (pid (ID::transpose), "Transpose", -24, 12, 0,
                                                             juce::AudioParameterIntAttributes().withLabel ("st")));
    choice (ID::direction, "Direction", { "Both", "Down", "Up" }, 0);

    pct (ID::dlyWet, "Delay Wet", 0.0f);
    hz (ID::dlySpeed, "Delay Speed", 3.0f);
    fp (ID::dlyTime, "Delay Time", Range (2.0f, 50.0f, 1.0f), 15.0f, "ms");
    {
        Range r (60.0f, 2000.0f, 1.0f);
        r.setSkewForCentre (300.0f);
        fp (ID::xover, "Split", r, 250.0f, "Hz");
    }
    pct (ID::loVol, "Bass Volume", 100.0f, 150.0f);
    pct (ID::loShape, "Bass Waveshape", 0.0f);
    pct (ID::loRamt, "Bass Random Amount", 0.0f);
    hz (ID::loRspd, "Bass Random Speed", 4.0f);
    pct (ID::hiVol, "High Volume", 100.0f, 150.0f);
    pct (ID::hiShape, "High Waveshape", 0.0f);
    pct (ID::hiRamt, "High Random Amount", 0.0f);
    hz (ID::hiRspd, "High Random Speed", 4.0f);

    // Grit
    choice (ID::tSat, "Grit Saturation", { "Tape", "Tube", "Fuzz" }, 0);
    choice (ID::tClipMode, "Grit Clipper", { "Soft", "Hard", "Fold" }, 0);
    pct (ID::tDrive, "Grit Drive", 0.0f);
    pct (ID::tDens, "Grit Density", 0.0f, 150.0f);
    pct (ID::tClip, "Grit Clip", 0.0f);
    custom (ID::tBits, "Grit Bits", Range (4.0f, 24.0f, 1.0f), 24.0f,
            [] (float v, int) { return v >= 23.5f ? juce::String ("Off") : juce::String (juce::roundToInt (v)) + " bit"; });
    {
        Range r (2000.0f, 48000.0f, 100.0f);
        r.setSkewForCentre (12000.0f);
        custom (ID::tRate, "Grit Rate", r, 48000.0f,
                [] (float v, int) { return v >= 47500.0f ? juce::String ("Off") : juce::String (v / 1000.0f, 1) + " kHz"; });
    }
    pct (ID::tNoise, "Grit Noise", 0.0f);
    {
        Range r (500.0f, 20000.0f, 10.0f);
        r.setSkewForCentre (4000.0f);
        custom (ID::tTone, "Grit Tone", r, 20000.0f, [] (float v, int)
        {
            if (v >= 19900.0f) return juce::String ("Open");
            return v >= 1000.0f ? juce::String (v / 1000.0f, 1) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz";
        });
    }
    pct (ID::tWiden, "Grit Widen", 0.0f);
    pct (ID::tComp, "Grit Compress", 0.0f);
    pct (ID::tMix, "Grit Mix", 100.0f);

    // Grain
    pct (ID::gMix, "Grain Mix", 0.0f);
    {
        Range r (10.0f, 500.0f, 1.0f);
        r.setSkewForCentre (100.0f);
        fp (ID::gSize, "Grain Size", r, 80.0f, "ms");
    }
    fp (ID::gDens, "Grain Density", Range (1.0f, 60.0f, 1.0f), 15.0f, "/s");
    ps.push_back (std::make_unique<juce::AudioParameterInt> (pid (ID::gPitch), "Grain Pitch", -24, 24, 0,
                                                             juce::AudioParameterIntAttributes().withLabel ("st")));
    ps.push_back (std::make_unique<juce::AudioParameterInt> (pid (ID::gSpread), "Grain Spread", 0, 24, 0,
                                                             juce::AudioParameterIntAttributes().withLabel ("st")));
    pct (ID::gRev, "Grain Reverse", 0.0f);
    fp (ID::gScat, "Grain Scatter", Range (0.0f, 1000.0f, 1.0f), 100.0f, "ms");
    pct (ID::gFb, "Grain Feedback", 0.0f, 90.0f);
    pct (ID::gWidth, "Grain Width", 60.0f);
    choice (ID::gQuant, "Grain Pitch Mode", { "Free", "Semitones", "Octaves", "Fifths" }, 2);

    choice (ID::gSpeed, "Grain Speed", { "1x", "1/2", "1/4", "Freeze" }, 0);
    pct (ID::gEnv, "Grain Envelope", 100.0f);
    pct (ID::gHum, "Grain Humanize", 10.0f);
    choice (ID::gDly, "Grain Delay Time", { "1/16", "1/8", "3/16", "1/4" }, 1);
    pct (ID::gDMix, "Grain Delay Mix", 0.0f);

    // 3.0: 체인
    auto onOff = [&] (const char* id, const char* name, bool def) { ps.push_back (std::make_unique<juce::AudioParameterBool> (pid (id), name, def)); };
    onOff (ID::onPitch, "Pitch On", true);
    onOff (ID::onChop, "Chop On", false);
    onOff (ID::onGrit, "Grit On", false);
    onOff (ID::onGrain, "Grain On", false);
    onOff (ID::onFx, "FX On", false);
    onOff (ID::onPunch, "Punch On", false);
    onOff (ID::onDly, "Delay/Split On", false);

    // FX
    const juce::StringArray fxTypes { "Bit Reducer", "Chorus", "Distortion", "Filter", "Phaser", "Reverb", "Delay" };
    choice (ID::fxAType, "FX A Type", fxTypes, 4);
    pct (ID::fxAAmt, "FX A Amount", 60.0f);
    pct (ID::fxAMix, "FX A Mix", 50.0f);
    choice (ID::fxBType, "FX B Type", fxTypes, 5);
    pct (ID::fxBAmt, "FX B Amount", 50.0f);
    pct (ID::fxBMix, "FX B Mix", 30.0f);
    pct (ID::mComp, "Polish Comp", 20.0f);
    {
        Range r (20.0f, 500.0f, 1.0f); r.setSkewForCentre (100.0f);
        custom (ID::mLow, "Polish Low Cut", r, 20.0f, [] (float v, int) { return v <= 20.5f ? juce::String ("Off") : juce::String (juce::roundToInt (v)) + " Hz"; });
        Range h (1000.0f, 20000.0f, 10.0f); h.setSkewForCentre (5000.0f);
        custom (ID::mHigh, "Polish High Cut", h, 20000.0f, [] (float v, int) { return v >= 19900.0f ? juce::String ("Open") : juce::String (v / 1000.0f, 1) + " kHz"; });
    }

    // Mod
    const juce::StringArray targets { "Grain Mix", "Grain Size", "Grit Drive", "Chop Mix", "FX A Mix", "Volume" };
    choice (ID::lfoRate, "LFO Rate", { "1/4", "1/2", "1 Bar", "2 Bars", "4 Bars" }, 2);
    pct (ID::lfoDepth, "LFO Depth", 0.0f);
    choice (ID::lfoTgt, "LFO Target", targets, 0);
    pct (ID::m1, "Macro 1", 50.0f);
    pct (ID::m2, "Macro 2", 50.0f);
    choice (ID::m1Tgt, "Macro 1 Target", targets, 0);
    choice (ID::m2Tgt, "Macro 2 Target", targets, 4);
    pct (ID::mHum, "Macro Humanize", 0.0f);

    // Chop
    choice (ID::cStyle, "Chop Style", { "Granular", "Dry" }, 0);
    choice (ID::cMode, "Chop Mode", { "Step", "Hold", "Keys" }, 0);
    choice (ID::cRate, "Chop Rate", { "1/16", "1/8", "1/4" }, 0);
    choice (ID::cCells, "Chop Cells", { "16", "32" }, 0);
    choice (ID::cChoke, "Chop Voices", { "Choke", "Overlap" }, 0);
    choice (ID::cCap, "Chop Capture", { "1 Bar", "2 Bars", "4 Bars" }, 1);
    onOff (ID::cFreeze, "Chop Freeze", false);
    fp (ID::cA, "Chop Attack", Range (0.0f, 500.0f, 1.0f), 5.0f, "ms");
    fp (ID::cD, "Chop Decay", Range (0.0f, 1000.0f, 1.0f), 120.0f, "ms");
    pct (ID::cS, "Chop Sustain", 80.0f);
    fp (ID::cR, "Chop Release", Range (0.0f, 1000.0f, 1.0f), 60.0f, "ms");
    {
        Range r (20.0f, 2000.0f, 1.0f); r.setSkewForCentre (200.0f);
        custom (ID::cLo, "Chop Low Cut", r, 20.0f, [] (float v, int) { return v <= 20.5f ? juce::String ("Off") : juce::String (juce::roundToInt (v)) + " Hz"; });
        Range h (500.0f, 20000.0f, 10.0f); h.setSkewForCentre (4000.0f);
        custom (ID::cHi, "Chop High Cut", h, 20000.0f, [] (float v, int) { return v >= 19900.0f ? juce::String ("Open") : juce::String (v / 1000.0f, 1) + " kHz"; });
    }
    pct (ID::cQ, "Chop Resonance", 10.0f);
    pct (ID::cMix, "Chop Mix", 100.0f);
    fp (ID::cFade, "Chop Fade", Range (0.0f, 40.0f, 1.0f), 3.0f, "ms");

    // Punch
    fp (ID::pTrans, "Punch Transient", Range (-12.0f, 12.0f, 0.5f), 6.0f, "dB");
    fp (ID::pAtt, "Punch Attack", Range (1.0f, 50.0f, 1.0f), 10.0f, "ms");
    fp (ID::pBody, "Punch Body", Range (-12.0f, 12.0f, 0.5f), -3.0f, "dB");
    fp (ID::pBTime, "Punch Body Time", Range (20.0f, 400.0f, 1.0f), 120.0f, "ms");
    pct (ID::pSens, "Punch Sensitivity", 60.0f);
    choice (ID::pClip, "Punch Clipper", { "Off", "Soft", "Hard" }, 1);
    fp (ID::pDrive, "Punch Clip Drive", Range (0.0f, 12.0f, 0.5f), 3.0f, "dB");
    pct (ID::pMix, "Punch Mix", 100.0f);
    choice (ID::pBand, "Punch Bands", { "Full Band", "Multiband" }, 0);
    fp (ID::pLo, "Punch Low", Range (-12.0f, 12.0f, 0.5f), 0.0f, "dB");
    fp (ID::pMid, "Punch Mid", Range (-12.0f, 12.0f, 0.5f), 0.0f, "dB");
    fp (ID::pHi, "Punch High", Range (-12.0f, 12.0f, 0.5f), 0.0f, "dB");
    onOff (ID::pDelta, "Punch Delta", false);

    // Master
    pct (ID::mMix, "Master Mix", 100.0f);
    custom (ID::mOut, "Output", Range (-24.0f, 12.0f, 0.1f), 0.0f,
            [] (float v, int) { return (v > 0.0f ? "+" : "") + juce::String (v, 1) + " dB"; });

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
    stretch.configure (numCh, (int) (sr * 0.08), (int) (sr * 0.02));
    stretch.reset();
    latency = stretch.inputLatency() + stretch.outputLatency();
    setLatencySamples (latency);

    dryDelayBuf.setSize (numCh, juce::jmax (1, latency), false, true, true);
    dryDelayBuf.clear();
    chopDelayBuf.setSize (numCh, juce::jmax (1, latency), false, true, true);
    chopDelayBuf.clear();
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

    auto initSm = [this] (juce::SmoothedValue<float>& s, float v, double t = 0.02) { s.reset (sr, t); s.setCurrentAndTargetValue (v); };
    initSm (dlyWetSm, p (PD::ID::dlyWet) / 100.0f);
    initSm (dlyDrySm, 1.0f - p (PD::ID::dlyWet) / 250.0f);
    initSm (gritMixSm, p (PD::ID::tMix) / 100.0f);
    initSm (widenSm, p (PD::ID::tWiden) / 100.0f);
    initSm (grainMixSm, p (PD::ID::gMix) / 100.0f);
    initSm (masterMixSm, p (PD::ID::mMix) / 100.0f, 0.05);
    initSm (masterGainSm, juce::Decibels::decibelsToGain (p (PD::ID::mOut)), 0.05);

    gritHold = { 0, 0 };
    gritLp = { 0, 0 };
    gritPhase = 1.0;
    compEnv = 0.0f;
    compGain = 1.0f;
    haas.assign ((size_t) juce::jmax (64, (int) (sr * 0.03)), 0.0f);
    haasPos = 0;

    grainRing.assign ((size_t) (sr * 3.0), 0.0f);
    grainWrite = 0;
    spawnCountdown = 0.0;
    for (auto& g : grains) g.active = false;

    grainDly.prepare ({ sr, (juce::uint32) maxBlock, 2 });   // 모노 트랙에서도 L/R 두 채널을 씀
    grainDly.setMaximumDelayInSamples ((int) (sr * 2.5));
    grainDly.reset();
    grainLag = 0.0;
    initSm (grainDMixSm, p (PD::ID::gDMix) / 100.0f);

    chop.prepare (sr, maxBlock);
    fxA.prepare (sr); fxB.prepare (sr); polish.prepare (sr);
    punch.prepare (sr, maxBlock);
    chopBuf.setSize (2, 64, false, true, true);
    chopDelayBuf.setSize (numCh, juce::jmax (1, latency), false, true, true);
    chopDelayBuf.clear();
    initSm (fxGainSm, 0.0f);
    initSm (punchGainSm, 0.0f);
    initSm (dlyStageSm, 0.0f);
    audioLfo.reserve (64);
    audioCells = cells.get();
    seenCells = 0; seenLfo = 0;

    for (auto* r : { &rPitch, &rLo, &rHi, &rDly }) r->reset();
    timeSec = 0.0;
    smoothedSemis = 0.0f;
    seenVersion = 0;
}

void PitchDriftProcessor::spawnGrain (float sizeMs, float pitch, float spread, int quant, float revPct, float scatMs, float widthPct)
{
    sizeMs *= 1.0f + (grainRng.nextFloat() - 0.5f) * p (PD::ID::gHum) / 100.0f;
    PD::Grain* slot = nullptr;
    for (auto& g : grains)
        if (! g.active) { slot = &g; break; }
    if (slot == nullptr) return;

    float semis = pitch;
    if (spread >= 0.5f)
    {
        if (quant == 0) semis += (grainRng.nextFloat() * 2.0f - 1.0f) * spread;
        else if (quant == 1) semis += (float) juce::roundToInt ((grainRng.nextFloat() * 2.0f - 1.0f) * spread);
        else
        {
            static const float octSet[] = { -24, -12, 0, 12, 24 };
            static const float fifthSet[] = { -24, -19, -12, -5, 0, 7, 12, 19, 24 };
            const float* set = quant == 2 ? octSet : fifthSet;
            const int n = quant == 2 ? 5 : 9;
            float pick[9];
            int count = 0;
            for (int i = 0; i < n; ++i)
                if (std::abs (set[i]) <= spread) pick[count++] = set[i];
            if (count > 0) semis += pick[grainRng.nextInt (count)];
        }
    }

    const int ringLen = (int) grainRing.size();
    const int len = juce::jlimit (32, ringLen / 4, (int) (sizeMs / 1000.0f * (float) sr));
    const double rate = std::pow (2.0, semis / 12.0);
    const bool rev = grainRng.nextFloat() * 100.0f < revPct;
    double back = 64.0 + grainLag + grainRng.nextDouble() * scatMs / 1000.0 * sr;
    if (! rev && rate > 1.0) back += len * (rate - 1.0);
    back = juce::jmin (back, (double) ringLen - len * 2.0 - 64.0);

    const float pan = (grainRng.nextFloat() * 2.0f - 1.0f) * widthPct / 100.0f;
    const float an = (pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f;

    slot->pos = std::fmod ((double) grainWrite - back + ringLen, (double) ringLen);
    slot->rate = rev ? -rate : rate;
    slot->len = len;
    slot->t = 0;
    slot->gl = std::cos (an) * 1.41f;
    slot->gr = std::sin (an) * 1.41f;
    slot->semis = semis;
    slot->back = (float) (back / sr);
    slot->reverse = rev;
    slot->active = true;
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
        wetBuf.setSize (numCh, n, false, true, true);

    points.pullForAudio (audioPts, seenVersion);
    cells.pullForAudio (audioCells, seenCells);
    lfo.pullForAudio (audioLfo, seenLfo);

    // --- 재생 위치 ---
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

    // --- 체인 / 모듈레이션 ---
    const bool onPitch = p (ID::onPitch) > 0.5f, onChop = p (ID::onChop) > 0.5f, onGrit = p (ID::onGrit) > 0.5f;
    const bool onGrain = p (ID::onGrain) > 0.5f, onFx = p (ID::onFx) > 0.5f, onPunch = p (ID::onPunch) > 0.5f, onDly = p (ID::onDly) > 0.5f;
    uiChain.store ((onPitch ? 1 : 0) | (onChop ? 2 : 0) | (onGrit ? 4 : 0) | (onGrain ? 8 : 0) | (onFx ? 16 : 0) | (onPunch ? 32 : 0) | (onDly ? 64 : 0));

    static constexpr double lfoBeats[] = { 1, 2, 4, 8, 16 };
    double lph = std::fmod (ppq / lfoBeats[juce::jlimit (0, 4, (int) p (ID::lfoRate))], 1.0);
    if (lph < 0) lph += 1.0;
    uiLfoPhase.store ((float) lph);
    uiBpm.store ((float) bpm);
    uiPpq.store ((float) ppq);
    float modOff[6] = { 0, 0, 0, 0, 0, 0 };
    {
        const float lv = (LfoModel::eval (audioLfo, (float) lph) - 0.5f) * 2.0f;
        if (p (ID::lfoDepth) > 0.0f) modOff[juce::jlimit (0, 5, (int) p (ID::lfoTgt))] += lv * p (ID::lfoDepth) / 100.0f;
        humVal = humVal * 0.97f + (modRng.nextFloat() * 2.0f - 1.0f) * 0.03f;
        const float hum = p (ID::mHum) / 100.0f * humVal * 3.0f;
        modOff[juce::jlimit (0, 5, (int) p (ID::m1Tgt))] += (p (ID::m1) - 50.0f) / 50.0f + hum;
        modOff[juce::jlimit (0, 5, (int) p (ID::m2Tgt))] += (p (ID::m2) - 50.0f) / 50.0f + hum;
    }
    auto ev = [&] (int tgt, const char* id, float mn, float mx) { return juce::jlimit (mn, mx, p (id) + modOff[tgt] * (mx - mn) * 0.5f); };
    const float evGMix = ev (0, ID::gMix, 0, 100), evGSize = ev (1, ID::gSize, 10, 500), evDrive = ev (2, ID::tDrive, 0, 100);
    const float evCMix = ev (3, ID::cMix, 0, 100), evFxAMix = ev (4, ID::fxAMix, 0, 100), evOut = ev (5, ID::mOut, -24, 12);

    PD::ChopParams cp;
    cp.style = (int) p (ID::cStyle); cp.mode = (int) p (ID::cMode); cp.rate = (int) p (ID::cRate);
    cp.numCells = (int) p (ID::cCells) == 1 ? 32 : 16; cp.choke = (int) p (ID::cChoke);
    cp.capBars = (int) p (ID::cCap) == 0 ? 1 : (int) p (ID::cCap) == 1 ? 2 : 4;
    cp.keyLock = (int) p (ID::keyLock); cp.freeze = p (ID::cFreeze) > 0.5f;
    cp.a = p (ID::cA); cp.d = p (ID::cD); cp.s = p (ID::cS); cp.r = p (ID::cR);
    cp.lo = p (ID::cLo); cp.hi = p (ID::cHi); cp.q = p (ID::cQ); cp.mix = evCMix; cp.fade = p (ID::cFade);
    cp.selected = uiSelectedCell.load();
    const float chopWet = onChop ? evCMix / 100.0f : 0.0f;

    PD::PunchParams pp;
    pp.trans = p (ID::pTrans); pp.att = p (ID::pAtt); pp.body = p (ID::pBody); pp.bodyTime = p (ID::pBTime);
    pp.sens = p (ID::pSens); pp.drive = p (ID::pDrive); pp.mix = p (ID::pMix); pp.lo = p (ID::pLo); pp.mid = p (ID::pMid); pp.hi = p (ID::pHi);
    pp.clip = (int) p (ID::pClip); pp.band = (int) p (ID::pBand); pp.delta = p (ID::pDelta) > 0.5f;
    const int fxAType = (int) p (ID::fxAType), fxBType = (int) p (ID::fxBType);
    const float fxAAmt = p (ID::fxAAmt), fxBAmt = p (ID::fxBAmt), fxBMix = p (ID::fxBMix);
    const float mComp = p (ID::mComp), mLow = p (ID::mLow), mHigh = p (ID::mHigh);
    fxGainSm.setTargetValue (onFx ? 1.0f : 0.0f);
    punchGainSm.setTargetValue (onPunch ? 1.0f : 0.0f);
    static constexpr float gDlyBeats[] = { 0.25f, 0.5f, 0.75f, 1.0f };
    const float gDlySamples = juce::jlimit (16.0f, (float) (sr * 2.4), (float) (gDlyBeats[juce::jlimit (0, 3, (int) p (ID::gDly))] * 60.0 / bpm * sr));
    static constexpr double gSpeeds[] = { 1.0, 0.5, 0.25, 0.0 };
    const double gSpd = gSpeeds[juce::jlimit (0, 3, (int) p (ID::gSpeed))];
    const float gEnvBlend = p (ID::gEnv) / 100.0f;

    // --- 파라미터 ---
    const int mode = (int) p (ID::mode);
    const float L = lengthBeats ((int) p (ID::length));
    const int lock = (int) p (ID::keyLock);
    const float rAmount = p (ID::rAmount), rSpeed = p (ID::rSpeed), rSmooth = p (ID::rSmooth);
    const float dAmount = p (ID::dAmount) / 100.0f, dGlide = p (ID::dGlide);
    const float pitchMix = onPitch ? (mode == 0 ? p (ID::rMix) : p (ID::dMix)) / 100.0f : (std::abs (p (ID::transpose)) > 0.5f ? 1.0f : 0.0f);
    const float chaos = p (ID::chaos) / 100.0f, spike = p (ID::spike) / 100.0f;
    const float transpose = p (ID::transpose);
    const int dir = (int) p (ID::direction);
    const float dlyWet = onDly ? p (ID::dlyWet) / 100.0f : 0.0f, dlySpeed = p (ID::dlySpeed), dlyTime = p (ID::dlyTime);
    const float xover = p (ID::xover);
    const float loVol = p (ID::loVol) / 100.0f, loShape = p (ID::loShape) / 100.0f, loRamt = p (ID::loRamt) / 100.0f, loRspd = p (ID::loRspd);
    const float hiVol = p (ID::hiVol) / 100.0f, hiShape = p (ID::hiShape) / 100.0f, hiRamt = p (ID::hiRamt) / 100.0f, hiRspd = p (ID::hiRspd);

    const int satMode = (int) p (ID::tSat), clipMode = (int) p (ID::tClipMode);
    const float tDrive = evDrive / 100.0f, tDens = p (ID::tDens) / 100.0f, tClip = p (ID::tClip) / 100.0f;
    const float tBits = p (ID::tBits), tRate = p (ID::tRate), tNoise = p (ID::tNoise) / 100.0f;
    const float tTone = p (ID::tTone), tComp = p (ID::tComp) / 100.0f;

    const float gSize = evGSize, gDens = p (ID::gDens), gPitch = p (ID::gPitch), gSpread = p (ID::gSpread);
    const float gRev = p (ID::gRev), gScat = p (ID::gScat), gFb = p (ID::gFb) / 100.0f * 0.7f, gWidth = p (ID::gWidth);
    const int gQuant = (int) p (ID::gQuant);

    gritMixSm.setTargetValue (onGrit ? p (ID::tMix) / 100.0f : 0.0f);
    widenSm.setTargetValue (onGrit ? p (ID::tWiden) / 100.0f : 0.0f);
    grainMixSm.setTargetValue (onGrain ? evGMix / 100.0f : 0.0f);
    grainDMixSm.setTargetValue (p (ID::gDMix) / 100.0f);
    masterMixSm.setTargetValue (p (ID::mMix) / 100.0f);
    masterGainSm.setTargetValue (juce::Decibels::decibelsToGain (evOut));


    const float clipTh = 1.0f - 0.85f * tClip;
    const float clipMakeup = 1.0f / (0.4f + 0.6f * clipTh);
    const float bitsQ = std::pow (2.0f, tBits - 1.0f);
    const float toneA = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * tTone / (float) sr);
    const float compTh = 1.0f - tComp * 0.7f, compRatio = 1.0f + tComp * 7.0f, compMakeup = 1.0f + tComp * 0.6f;
    const float delayCoef = 1.0f - std::exp (-1.0f / (0.03f * (float) sr));
    const int haasD = juce::jmin ((int) haas.size() - 1, (int) (0.012 * sr));
    const int ringLen = (int) grainRing.size();
    const double spawnInterval = sr / juce::jmax (1.0f, gDens);
    const float grainNorm = 1.0f / std::sqrt (juce::jmax (1.0f, gDens * gSize / 1000.0f));

    auto sat = [satMode] (float y)
    {
        if (satMode == 1) return y >= 0.0f ? std::tanh (y) : std::tanh (0.6f * y) / 0.6f * 0.85f;
        if (satMode == 2) return (y >= 0.0f ? 1.0f : -1.0f) * (1.0f - std::exp (-3.0f * std::abs (y)));
        return std::tanh (y);
    };

    float randNorm = 0.0f, total = transpose, effLo = 0.0f, effHi = 0.0f, beatAtStart = 0.0f, peak = 0.0f;

    constexpr int chunk = 32;
    float scopeChunk[chunk];

    for (int pos = 0; pos < n; pos += chunk)
    {
        const int len = juce::jmin (chunk, n - pos);
        const double dt = len / sr;

        double beat = std::fmod (ppq + pos * ppqPerSample, (double) L);
        if (beat < 0.0) beat += L;
        if (pos == 0) beatAtStart = (float) beat;

        // --- 음정 ---
        float target, tau;
        if (mode == 0)
        {
            float r = rPitch.next (timeSec, rSpeed, rSmooth, chaos, spike);
            if (dir == 1) r = -std::abs (r);
            else if (dir == 2) r = std::abs (r);
            const float env = evaluate (audioPts[0], (float) beat);
            randNorm = r * env;
            target = quantizeLock (randNorm * rAmount + transpose, lock);
            tau = 0.004f;
        }
        else
        {
            target = evaluate (audioPts[1], (float) beat) * dAmount + transpose;
            if (shapeAt (audioPts[1], (float) beat) == Step)
                target = quantizeLock (target, lock);
            tau = dGlide / 3000.0f;
        }
        if (! onPitch) { target = transpose; tau = 0.0f; }
        if (tau < 0.0005f) smoothedSemis = target;
        else smoothedSemis += (target - smoothedSemis) * (1.0f - std::exp (-(float) dt / tau));

        total = juce::jlimit (-36.0f, 24.0f, smoothedSemis);
        stretch.setTransposeSemitones (total);

        float* cl = chopBuf.getWritePointer (0);
        float* cr = chopBuf.getWritePointer (1);
        std::copy (buffer.getReadPointer (0, pos), buffer.getReadPointer (0, pos) + len, cl);
        std::copy (buffer.getReadPointer (chIn > 1 ? 1 : 0, pos), buffer.getReadPointer (chIn > 1 ? 1 : 0, pos) + len, cr);
        chop.process (cl, cr, len, ppq + pos * ppqPerSample, ppqPerSample, bpm, cp, audioCells, chopWet);
        const float* inPtr[2] = { cl, cr };
        float* outPtr[2] = { wetBuf.getWritePointer (0, pos), wetBuf.getWritePointer (numCh > 1 ? 1 : 0, pos) };
        stretch.process (inPtr, len, outPtr, len);

        // --- Split Shaper / Delay 목표값 ---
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
        if (! onDly) { effLo = effHi = 0.0f; }
        setBand (loSm, effLo, onDly ? loVol : 1.0f);
        setBand (hiSm, effHi, onDly ? hiVol : 1.0f);
        xoverCurrent += (xover - xoverCurrent) * 0.2f;
        xoverFilt.setCutoffFrequency (xoverCurrent);

        const float rd = juce::jlimit (-1.0f, 1.0f, rDly.next (timeSec, dlySpeed, 80.0f, chaos, spike));
        const float delayTarget = dlyTime / 1000.0f * (float) sr * (0.3f + 0.7f * (rd + 1.0f) * 0.5f);
        dlyWetSm.setTargetValue (dlyWet);
        dlyDrySm.setTargetValue (1.0f - dlyWet / 2.5f);

        // --- 샘플 단위 ---
        for (int i = 0; i < len; ++i)
        {
            const int s = pos + i;
            const float lp = loSm.pre.getNextValue(), lc = loSm.comp.getNextValue(), lb = loSm.blend.getNextValue(), lv = loSm.vol.getNextValue();
            const float hp = hiSm.pre.getNextValue(), hc = hiSm.comp.getNextValue(), hb = hiSm.blend.getNextValue(), hv = hiSm.vol.getNextValue();
            const float dw = dlyWetSm.getNextValue(), dd = dlyDrySm.getNextValue();
            delaySamplesSm += (delayTarget - delaySamplesSm) * delayCoef;

            float frame[2] = { 0, 0 }, dryFrame[2] = { 0, 0 };
            const int readPos = dryWritePos;
            for (int ch = 0; ch < numCh; ++ch)
            {
                const float in = buffer.getSample (juce::jmin (ch, chIn - 1), s);
                float* ring = dryDelayBuf.getWritePointer (ch);
                const float dry = ring[readPos];
                ring[readPos] = in;
                dryFrame[ch] = dry;
                float* ring2 = chopDelayBuf.getWritePointer (ch);
                const float pdry = ring2[readPos];
                ring2[readPos] = chopBuf.getSample (ch, i);

                const float x = pdry * (1.0f - pitchMix) + wetBuf.getSample (ch, s) * pitchMix;
                float lo, hi;
                xoverFilt.processSample (ch, x, lo, hi);
                const float loW = std::tanh (lp * lo) * lc;
                const float hiW = std::tanh (hp * hi) * hc;
                float y = (lo + (loW - lo) * lb) * lv + (hi + (hiW - hi) * hb) * hv;

                delay.pushSample (ch, y);
                const float dl = delay.popSample (ch, juce::jmax (1.0f, delaySamplesSm));
                frame[ch] = y * dd + dl * dw;
            }
            dryWritePos = (dryWritePos + 1) % dryDelayBuf.getNumSamples();

            // --- Grit ---
            const float gm = gritMixSm.getNextValue();
            bool holdTick = false;
            if (tRate < 47500.0f)
            {
                gritPhase += tRate / sr;
                if (gritPhase >= 1.0) { gritPhase -= std::floor (gritPhase); holdTick = true; }
            }
            float g[2] = { frame[0], numCh > 1 ? frame[1] : frame[0] };
            for (int ch = 0; ch < numCh && gm > 0.0005f; ++ch)
            {
                const float x = frame[ch];
                float y = x;
                if (tDrive > 0.0f)
                {
                    const float sh = sat (x * (1.0f + tDrive * 30.0f)) / (1.0f + tDrive * 2.5f);
                    y = x + (sh - x) * juce::jmin (1.0f, tDrive * 4.0f);
                }
                if (tDens > 0.0f) y = (y + tDens * 0.6f * (std::tanh (2.5f * y) / 2.5f * 1.6f - y * 0.6f)) / (1.0f + 0.6f * tDens); // 두께만 더하고 음량은 유지
                if (tClip > 0.0f)
                {
                    if (clipMode == 1) y = juce::jlimit (-clipTh, clipTh, y);
                    else if (clipMode == 2) y = clipTh * std::sin ((y / clipTh) * juce::MathConstants<float>::halfPi);
                    else y = clipTh * std::tanh (y / clipTh);
                    y *= clipMakeup;
                }
                if (tRate < 47500.0f)
                {
                    if (holdTick) gritHold[(size_t) ch] = y;
                    y = gritHold[(size_t) ch];
                }
                if (tBits < 23.5f) y = std::round (y * bitsQ) / bitsQ;
                if (tNoise > 0.0f)
                {
                    y += (noiseRng.nextFloat() * 2.0f - 1.0f) * 0.015f * tNoise;
                    if (noiseRng.nextFloat() < 0.0007f * tNoise)
                        y += (noiseRng.nextBool() ? -1.0f : 1.0f) * (0.15f + noiseRng.nextFloat() * 0.35f) * tNoise;
                }
                if (tTone < 19900.0f)
                {
                    gritLp[(size_t) ch] += toneA * (y - gritLp[(size_t) ch]);
                    y = gritLp[(size_t) ch];
                }
                else gritLp[(size_t) ch] = y;
                g[ch] = y;
            }
            if (tComp > 0.0f && gm > 0.0005f)
            {
                const float a = juce::jmax (std::abs (g[0]), numCh > 1 ? std::abs (g[1]) : 0.0f);
                compEnv = a > compEnv ? compEnv + (a - compEnv) * 0.02f : compEnv * 0.9995f;
                const float gTarget = compEnv > compTh ? std::pow (compTh / compEnv, 1.0f - 1.0f / compRatio) : 1.0f;
                compGain += (gTarget - compGain) * 0.01f;
                for (int ch = 0; ch < numCh; ++ch) g[ch] *= compGain * compMakeup;
            }
            for (int ch = 0; ch < numCh; ++ch)
                frame[ch] = frame[ch] * (1.0f - gm) + g[ch] * gm;

            // Widen (Mid/Side + 짧은 Haas)
            const float wd = widenSm.getNextValue();
            if (numCh > 1)
            {
                const float m = 0.5f * (frame[0] + frame[1]), sd = 0.5f * (frame[0] - frame[1]);
                haas[(size_t) haasPos] = m;
                const float hz = haas[(size_t) ((haasPos - haasD + (int) haas.size()) % (int) haas.size())];
                haasPos = (haasPos + 1) % (int) haas.size();
                if (wd > 0.0005f)
                {
                    const float s2 = sd * (1.0f + wd) + hz * wd * 0.5f;
                    frame[0] = m + s2;
                    frame[1] = m - s2;
                }
            }
            scopeChunk[i] = numCh > 1 ? 0.5f * (frame[0] + frame[1]) : frame[0];

            // --- Grain ---
            const float grm = grainMixSm.getNextValue();
            grainLag = gSpd >= 1.0 ? 0.0 : juce::jmin ((double) ringLen * 0.45, grainLag + (1.0 - gSpd));
            float wl = 0.0f, wr = 0.0f;
            if (grm > 0.001f)
            {
                spawnCountdown -= 1.0;
                if (spawnCountdown <= 0.0)
                {
                    spawnCountdown = spawnInterval * (0.5 + grainRng.nextDouble());
                    spawnGrain (gSize, gPitch, gSpread, gQuant, gRev, gScat, gWidth);
                }
            }
            for (auto& gr : grains)
            {
                if (! gr.active) continue;
                const float gf = (float) gr.t / (float) gr.len;
                const float w = (0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * gf)) * gEnvBlend
                              + juce::jmin (1.0f, juce::jmin (gf, 1.0f - gf) * 20.0f) * (1.0f - gEnvBlend);
                const int i0 = (int) std::floor (gr.pos);
                const float fr = (float) (gr.pos - i0);
                const float a0 = grainRing[(size_t) ((i0 % ringLen + ringLen) % ringLen)];
                const float a1 = grainRing[(size_t) (((i0 + 1) % ringLen + ringLen) % ringLen)];
                const float v = (a0 + (a1 - a0) * fr) * w;
                wl += v * gr.gl;
                wr += v * gr.gr;
                gr.pos += gr.rate;
                if (gr.pos < 0.0) gr.pos += ringLen;
                else if (gr.pos >= ringLen) gr.pos -= ringLen;
                if (++gr.t >= gr.len) gr.active = false;
            }
            wl *= grainNorm;
            wr *= grainNorm;
            grainDly.pushSample (0, wl);
            grainDly.pushSample (1, wr);
            const float gdl = grainDly.popSample (0, gDlySamples), gdr = grainDly.popSample (1, gDlySamples);
            const float gdm = grainDMixSm.getNextValue();
            const float mono = numCh > 1 ? 0.5f * (frame[0] + frame[1]) : frame[0];
            grainRing[(size_t) grainWrite] = mono + (onGrain ? gFb : 0.0f) * 0.5f * (gdl + gdr);
            wl += gdl * gdm;
            wr += gdr * gdm;
            grainWrite = (grainWrite + 1) % ringLen;
            if (numCh > 1)
            {
                frame[0] = frame[0] * (1.0f - grm) + wl * grm;
                frame[1] = frame[1] * (1.0f - grm) + wr * grm;
            }
            else frame[0] = frame[0] * (1.0f - grm) + 0.5f * (wl + wr) * grm;

            // --- FX / Punch ---
            {
                float l = frame[0], r = numCh > 1 ? frame[1] : frame[0];
                const float fg = fxGainSm.getNextValue();
                if (fg > 0.0005f)
                {
                    float pl = l, pr = r;
                    fxA.process (pl, pr, fxAType, fxAAmt, evFxAMix, bpm);
                    fxB.process (pl, pr, fxBType, fxBAmt, fxBMix, bpm);
                    polish.process (pl, pr, mComp, mLow, mHigh);
                    l = l * (1.0f - fg) + pl * fg;
                    r = r * (1.0f - fg) + pr * fg;
                }
                punch.process (l, r, pp, punchGainSm.getNextValue());
                frame[0] = l;
                if (numCh > 1) frame[1] = r;
            }

            // --- Master ---
            const float mm = masterMixSm.getNextValue(), mg = masterGainSm.getNextValue();
            for (int ch = 0; ch < numCh; ++ch)
            {
                float o = (dryFrame[ch] * (1.0f - mm) + frame[ch] * mm) * mg;
                if (const float ao = std::abs (o); ao > 0.9f) o = (o > 0 ? 1.0f : -1.0f) * (0.9f + 0.1f * std::tanh ((ao - 0.9f) / 0.1f));   // 안전 클리퍼
                peak = juce::jmax (peak, std::abs (o));
                buffer.setSample (ch, s, o);
            }
        }

        // 파형 표시
        int s1, n1, s2, n2;
        scopeFifo.prepareToWrite (len, s1, n1, s2, n2);
        if (n1 > 0) std::copy (scopeChunk, scopeChunk + n1, scopeData.begin() + s1);
        if (n2 > 0) std::copy (scopeChunk + n1, scopeChunk + n1 + n2, scopeData.begin() + s2);
        scopeFifo.finishedWrite (n1 + n2);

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
    if (peak > uiPeak.load()) uiPeak.store (peak);

    int count = 0;
    for (auto& gr : grains)
    {
        if (! gr.active || count >= uiGrainSlots) continue;
        uiGrains[(size_t) count * 4 + 0].store (gr.back);
        uiGrains[(size_t) count * 4 + 1].store (gr.semis);
        uiGrains[(size_t) count * 4 + 2].store (gr.reverse ? 1.0f : 0.0f);
        uiGrains[(size_t) count * 4 + 3].store ((float) gr.t / (float) gr.len);
        ++count;
    }
    uiGrainCount.store (count);
    punch.uiIn.store (punch.peakIn);
    punch.uiOut.store (punch.peakOut);
    punch.peakIn = punch.peakOut = 0.0f;
}

//==============================================================================
int PitchDriftProcessor::getNumPrograms()
{
    return (int) PD::getPresets().size() + 1;
}

const juce::String PitchDriftProcessor::getProgramName (int index)
{
    if (index <= 0) return PD::tr ("init");
    const auto& ps = PD::getPresets();
    if (index > (int) ps.size()) return {};
    const auto& pr = ps[(size_t) index - 1];
    return PD::tr (pr.category) + " - " + juce::String::fromUTF8 (PD::isEnglish() ? pr.nameEn : pr.nameKo);
}

void PitchDriftProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= getNumPrograms()) return;
    applyPreset (index);
}

void PitchDriftProcessor::setParam (const juce::String& id, float realValue)
{
    if (auto* prm = apvts.getParameter (id))
        prm->setValueNotifyingHost (prm->convertTo0to1 (realValue));
}

void PitchDriftProcessor::applyCellPattern (const juce::String& pattern, const std::vector<PD::CellOverride>& over)
{
    cells.set (PD::makeCells (pattern, over, chop.computeOnsets()));
}

bool PitchDriftProcessor::loadSample (const juce::File& f)
{
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (f));
    if (reader == nullptr || reader->lengthInSamples < 64) return false;
    const int len = (int) std::min ((juce::int64) reader->lengthInSamples, (juce::int64) (reader->sampleRate * 60.0));
    auto buf = std::make_unique<juce::AudioBuffer<float>> (2, len);
    reader->read (buf.get(), 0, len, 0, true, true);
    chop.setSample (std::move (buf), reader->sampleRate);
    sampleName = f.getFileNameWithoutExtension();
    samplePath = f.getFullPathName();
    return true;
}

void PitchDriftProcessor::applyPreset (int index)
{
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
        {
            if (rp->paramID == PD::ID::mMix || rp->paramID == PD::ID::mOut) continue;
            rp->setValueNotifyingHost (rp->getDefaultValue());
        }

    if (index <= 0)
    {
        setParam (PD::ID::mode, 1.0f);
        setParam (PD::ID::length, 0.0f);
        points.set (1, PD::cleanJumpPoints());
        points.set (0, PD::defaultRandomPoints (4.0f));
    }
    else
    {
        const auto& pr = PD::getPresets()[(size_t) index - 1];
        for (auto& [id, v] : pr.values)
            setParam (id, v);

        const int lenIdx = pr.bars == 1 ? 0 : pr.bars == 2 ? 1 : pr.bars == 4 ? 2 : pr.bars == 8 ? 3 : 4;
        setParam (PD::ID::mode, (float) pr.mode);
        setParam (PD::ID::length, (float) lenIdx);

        PD::PointList pts;
        for (auto& a : pr.points)
            pts.push_back ({ a[0], a[1], (int) a[2] });
        points.set (pr.mode, std::move (pts));

        const float L = PD::lengthBeats (lenIdx);
        if (pr.mode == 1) points.set (0, PD::defaultRandomPoints (L));
        else points.set (1, PD::cleanJumpPoints());
        applyCellPattern (pr.cellPattern != nullptr ? juce::String (pr.cellPattern) : juce::String ("seq"), pr.cellOver);
    }
    if (index <= 0) applyCellPattern ("seq", {});

    currentProgram = index;
    ++presetChangeCounter;
}

//==============================================================================
void PitchDriftProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.removeChild (state.getChildWithName ("Points"), nullptr);
    state.appendChild (points.toValueTree(), nullptr);
    state.removeChild (state.getChildWithName ("Cells"), nullptr);
    state.removeChild (state.getChildWithName ("Lfo"), nullptr);
    state.appendChild (cells.toValueTree(), nullptr);
    state.appendChild (lfo.toValueTree(), nullptr);
    state.setProperty ("theme", uiTheme, nullptr);
    state.setProperty ("selCell", uiSelectedCell.load(), nullptr);
    state.setProperty ("samplePath", samplePath, nullptr);
    state.setProperty ("program", currentProgram, nullptr);
    state.setProperty ("lang", PD::isEnglish() ? "en" : "ko", nullptr);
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
        cells.fromValueTree (state.getChildWithName ("Cells"));
        lfo.fromValueTree (state.getChildWithName ("Lfo"));
        uiTheme = state.getProperty ("theme", "retro").toString();
        uiSelectedCell.store ((int) state.getProperty ("selCell", 0));
        bool isOld = true;
        for (const auto& c : state)
            if (c.getProperty ("id").toString() == PD::ID::onPitch) isOld = false;
        const juce::String sp = state.getProperty ("samplePath", "").toString();
        state.removeChild (state.getChildWithName ("Cells"), nullptr);
        state.removeChild (state.getChildWithName ("Lfo"), nullptr);
        currentProgram = state.getProperty ("program", 0);
        PD::setEnglish (state.getProperty ("lang", "ko").toString() == "en");
        state.removeChild (state.getChildWithName ("Points"), nullptr);
        apvts.replaceState (state);
        if (isOld)
        {
            // 2.x 프로젝트: 쓰고 있던 효과를 켜 둠
            using namespace PD;
            setParam (ID::onPitch, 1.0f);
            setParam (ID::onGrit, (p (ID::tDrive) > 0 || p (ID::tDens) > 0 || p (ID::tClip) > 0 || p (ID::tBits) < 23.5f || p (ID::tRate) < 47500.0f
                                   || p (ID::tNoise) > 0 || p (ID::tTone) < 19900.0f || p (ID::tWiden) > 0 || p (ID::tComp) > 0) ? 1.0f : 0.0f);
            setParam (ID::onGrain, p (ID::gMix) > 0 ? 1.0f : 0.0f);
            setParam (ID::onDly, (p (ID::dlyWet) > 0 || p (ID::loShape) > 0 || p (ID::hiShape) > 0 || p (ID::loRamt) > 0 || p (ID::hiRamt) > 0
                                  || std::abs (p (ID::loVol) - 100.0f) > 0.5f || std::abs (p (ID::hiVol) - 100.0f) > 0.5f) ? 1.0f : 0.0f);
        }
        if (sp.isNotEmpty() && juce::File (sp).existsAsFile()) loadSample (juce::File (sp));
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
