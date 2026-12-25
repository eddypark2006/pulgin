// 로컬 검증용: 오디오 처리 결과와 에디터 화면을 확인
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include "../Source/Presets.h"
#include "../Source/I18n.h"
#include <chrono>

static double estimateFreq (const float* x, int n, double sr)
{
    // 상승 제로크로싱 간격 평균
    int first = -1, last = -1, count = 0;
    for (int i = 1; i < n; ++i)
        if (x[i - 1] < 0.0f && x[i] >= 0.0f)
        {
            if (first < 0) first = i;
            last = i;
            ++count;
        }
    if (count < 2) return 0.0;
    return (count - 1) * sr / (last - first);
}

struct Result { double seconds; float peak; bool finite; double freq; };

static Result render (PitchDriftProcessor& proc, double sr, int block, double seconds, bool sine, float hz = 440.0f)
{
    const int total = (int) (seconds * sr);
    juce::AudioBuffer<float> buf (2, block);
    juce::MidiBuffer midi;
    std::vector<float> out;
    out.reserve ((size_t) total);
    juce::Random rnd (1);
    double phase = 0.0;
    float peak = 0.0f;
    bool finite = true;

    const auto t0 = std::chrono::steady_clock::now();
    for (int pos = 0; pos < total; pos += block)
    {
        const int n = std::min (block, total - pos);
        buf.setSize (2, n, false, false, true);
        for (int i = 0; i < n; ++i)
        {
            float v = sine ? 0.5f * (float) std::sin (phase) : 0.3f * (rnd.nextFloat() * 2 - 1) + 0.3f * (float) std::sin (phase);
            phase += 2.0 * juce::MathConstants<double>::pi * hz / sr;
            buf.setSample (0, i, v);
            buf.setSample (1, i, v);
        }
        proc.processBlock (buf, midi);
        for (int i = 0; i < n; ++i)
        {
            const float v = buf.getSample (0, i);
            if (! std::isfinite (v)) finite = false;
            peak = std::max (peak, std::abs (v));
            out.push_back (v);
        }
    }
    const double el = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();

    // 뒤쪽 절반에서 주파수 측정
    const int half = (int) out.size() / 2;
    const double f = estimateFreq (out.data() + half, (int) out.size() - half, sr);
    return { el, peak, finite, f };
}


// 찹 틱 소리 측정: 2차 차분이 튀는 샘플 수 (부드러운 사인 입력 / 보컬 샘플)
static void clickTests()
{
    using namespace PD;
    const double sr = 48000.0;
    const int block = 512;
    struct CC { const char* name; std::vector<std::pair<const char*, float>> v; const char* cells; bool sample; };
    std::vector<CC> cases {
        { "granular seq",        { { ID::cStyle, 0 } }, "seq", false },
        { "granular broken",     { { ID::cStyle, 0 } }, "broken", false },
        { "granular 32 chaos",   { { ID::cStyle, 0 }, { ID::cCells, 1 } }, "broken", false },
        { "dry choke scan",      { { ID::cStyle, 1 } }, "scan", false },
        { "dry overlap long",    { { ID::cStyle, 1 }, { ID::cChoke, 1 }, { ID::cR, 400 } }, "scan", false },
        { "dry stutter",         { { ID::cStyle, 1 } }, "stutter", false },
        { "sample dry onsets",   { { ID::cStyle, 1 } }, "onsets", true },
        { "sample dry overlap",  { { ID::cStyle, 1 }, { ID::cChoke, 1 }, { ID::cR, 400 } }, "scan", true },
        { "sample granular",     { { ID::cStyle, 0 } }, "scan", true },
        { "SINEFILE dry overlap", { { ID::cStyle, 1 }, { ID::cChoke, 1 }, { ID::cR, 400 } }, "scan", true },
        { "SINEFILE dry onsets", { { ID::cStyle, 1 } }, "seq", true },
        { "SINEFILE granular",   { { ID::cStyle, 0 } }, "broken", true },
    };
    for (auto& c : cases)
    {
        PitchDriftProcessor proc;
        proc.setPlayConfigDetails (2, 2, sr, block);
        proc.prepareToPlay (sr, block);
        proc.setCurrentProgram (0);
        proc.setParam (ID::onPitch, 0.0f);
        proc.setParam (ID::onChop, 1.0f);
        proc.setParam (ID::cMix, 100.0f);
        for (auto& [id, v] : c.v) proc.setParam (id, v);
        if (c.sample) proc.loadSample (juce::File (juce::String (c.name).startsWith ("SINE") ? "/tmp/sine.wav" : "/tmp/vc.wav"));
        proc.applyCellPattern (c.cells, {});
        juce::AudioBuffer<float> buf (2, block);
        juce::MidiBuffer midi;
        double ph = 0.0;
        const int total = (int) (12.0 * sr), skip = (int) (5.0 * sr);
        float prev1 = 0, prev2 = 0, maxD2 = 0;
        int clicks = 0;
        for (int pos = 0; pos < total; pos += block)
        {
            for (int i = 0; i < block; ++i)
            {
                const float v = c.sample ? 0.0f : 0.5f * (float) std::sin (ph);
                ph += 2.0 * juce::MathConstants<double>::pi * 110.0 / sr;
                buf.setSample (0, i, v); buf.setSample (1, i, v);
            }
            proc.processBlock (buf, midi);
            for (int i = 0; i < block; ++i)
            {
                const float x = buf.getSample (0, i);
                if (pos + i > skip)
                {
                    const float d2 = std::abs (x - 2 * prev1 + prev2);
                    maxD2 = std::max (maxD2, d2);
                    if (d2 > 0.03f) ++clicks;
                }
                prev2 = prev1; prev1 = x;
            }
        }
        std::printf ("click %-20s maxD2 %.4f  spikes %d\n", c.name, maxD2, clicks);
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 1 && juce::String (argv[1]) == "clicks") { clickTests(); return 0; }
    const double sr = 48000.0;
    const int block = 512;
    bool ok = true;

    
    // 3.0 모듈: 모든 스테이지를 켜고 조합별로 검사
    {
        using namespace PD;
        struct Case { const char* name; std::vector<std::pair<const char*, float>> v; const char* cells; };
        std::vector<Case> cases;
        for (int t = 0; t < 7; ++t)
            cases.push_back ({ "fx type", { { ID::onFx, 1 }, { ID::fxAType, (float) t }, { ID::fxAMix, 100 }, { ID::fxAAmt, 100 }, { ID::fxBType, (float) ((t + 3) % 7) }, { ID::fxBMix, 60 }, { ID::mComp, 80 }, { ID::mLow, 200 }, { ID::mHigh, 4000 } }, nullptr });
        cases.push_back ({ "chop granular", { { ID::onChop, 1 }, { ID::cStyle, 0 } }, "scan" });
        cases.push_back ({ "chop granular chaos 32", { { ID::onChop, 1 }, { ID::cStyle, 0 }, { ID::cCells, 1 }, { ID::cRate, 1 }, { ID::cQ, 90 }, { ID::cHi, 3000 } }, "broken" });
        cases.push_back ({ "chop dry", { { ID::onChop, 1 }, { ID::cStyle, 1 } }, "vocal" });
        cases.push_back ({ "chop dry overlap hold", { { ID::onChop, 1 }, { ID::cStyle, 1 }, { ID::cChoke, 1 }, { ID::cMode, 1 }, { ID::cCap, 2 } }, "pairs" });
        cases.push_back ({ "punch multi hard", { { ID::onPunch, 1 }, { ID::pBand, 1 }, { ID::pLo, 12 }, { ID::pHi, 12 }, { ID::pTrans, 12 }, { ID::pClip, 2 }, { ID::pDrive, 12 } }, nullptr });
        cases.push_back ({ "punch delta", { { ID::onPunch, 1 }, { ID::pDelta, 1 } }, nullptr });
        cases.push_back ({ "grain delay freeze", { { ID::onGrain, 1 }, { ID::gMix, 100 }, { ID::gSpeed, 3 }, { ID::gDMix, 100 }, { ID::gFb, 90 }, { ID::gHum, 100 }, { ID::gEnv, 0 } }, nullptr });
        cases.push_back ({ "everything + mod", { { ID::onChop, 1 }, { ID::onGrit, 1 }, { ID::tDrive, 80 }, { ID::onGrain, 1 }, { ID::gMix, 60 }, { ID::onFx, 1 }, { ID::fxAMix, 70 }, { ID::onPunch, 1 }, { ID::onDly, 1 }, { ID::dlyWet, 60 },
                                                  { ID::lfoDepth, 100 }, { ID::lfoTgt, 5 }, { ID::m1, 100 }, { ID::m1Tgt, 1 }, { ID::m2, 0 }, { ID::mHum, 100 } }, "octave" });
        for (auto& c : cases)
        {
            PitchDriftProcessor proc;
            proc.setPlayConfigDetails (2, 2, sr, block);
            proc.prepareToPlay (sr, block);
            for (auto& [id, v] : c.v) proc.setParam (id, v);
            if (c.cells) proc.applyCellPattern (c.cells, {});
            const auto r = render (proc, sr, block, 6.0, false, 220.0f);
            const bool good = r.finite && r.peak <= 1.0f && r.peak > 0.001f;
            std::printf ("[3.0] %-26s peak %.2f  cpu %.1f%% realtime  %s\n", c.name, r.peak, r.seconds / 6.0 * 100.0, good ? "OK" : "FAIL");
            ok = ok && good;
        }
        // 샘플 불러오기 후 드라이 찹
        {
            PitchDriftProcessor proc;
            proc.setPlayConfigDetails (2, 2, sr, block);
            proc.prepareToPlay (sr, block);
            const juce::File wav ("/tmp/vc.wav");
            bool loaded = wav.existsAsFile() && proc.loadSample (wav);
            proc.setParam (PD::ID::onChop, 1); proc.setParam (PD::ID::cStyle, 1);
            render (proc, sr, block, 0.2, false);
            proc.applyCellPattern ("vocal", {});
            const auto r = render (proc, sr, block, 4.0, false);
            const auto ons = proc.chop.computeOnsets();
            std::printf ("[3.0] sample load %s, onsets %d, peak %.2f %s\n", loaded ? "yes" : "no", (int) ons.size(), r.peak, r.finite ? "OK" : "FAIL");
            ok = ok && r.finite;
        }
    }

    {
        PitchDriftProcessor proc;
        proc.setPlayConfigDetails (2, 2, sr, block);
        proc.prepareToPlay (sr, block);
        std::printf ("latency: %d samples (%.1f ms)\n", proc.getLatencySamples(), proc.getLatencySamples() * 1000.0 / sr);

        // 1) 순수 피치 시프트 확인: Random Amount 0 + Transpose
        for (int tp : { 0, -12, -5, 7 })
        {
            proc.applyPreset (0);
            proc.setParam (PD::ID::mode, 0.0f);
            proc.setParam (PD::ID::keyLock, 0.0f);
            proc.setParam (PD::ID::rAmount, 0.0f);
            proc.setParam (PD::ID::transpose, (float) tp);
            proc.prepareToPlay (sr, block);
            auto r = render (proc, sr, block, 2.0, true, 440.0f);
            const double expect = 440.0 * std::pow (2.0, tp / 12.0);
            const bool good = r.finite && std::abs (r.freq - expect) / expect < 0.03;
            ok &= good;
            std::printf ("transpose %+3d: measured %.1f Hz (expect %.1f) peak %.2f %s\n", tp, r.freq, expect, r.peak, good ? "OK" : "FAIL");
        }

        // 2) 모든 프리셋: NaN, 과도한 레벨, CPU
        const int n = proc.getNumPrograms();
        for (int i = 0; i < n; ++i)
        {
            proc.setCurrentProgram (i);
            proc.prepareToPlay (sr, block);
            auto r = render (proc, sr, block, 4.0, false);
            const bool good = r.finite && r.peak < 4.0f && r.peak > 0.01f;
            ok &= good;
            std::printf ("[%2d] %-40s peak %.2f  cpu %.1f%% realtime  %s\n", i, proc.getProgramName (i).toRawUTF8(),
                         r.peak, r.seconds / 4.0 * 100.0, good ? "OK" : "FAIL");
        }

        // 3) 상태 저장/불러오기
        proc.setCurrentProgram (5);
        juce::MemoryBlock mb;
        proc.getStateInformation (mb);
        PitchDriftProcessor proc2;
        proc2.setStateInformation (mb.getData(), (int) mb.getSize());
        const bool same = proc2.points.get (0).size() == proc.points.get (0).size()
                       && std::abs (proc2.apvts.getRawParameterValue (PD::ID::chaos)->load() - proc.apvts.getRawParameterValue (PD::ID::chaos)->load()) < 1e-4f;
        ok &= same;
        std::printf ("state round-trip: %s\n", same ? "OK" : "FAIL");

        // 4) 블록 크기 변화 (호스트가 들쭉날쭉 줄 때)
        proc.setCurrentProgram (13);
        proc.prepareToPlay (sr, 1024);
        juce::AudioBuffer<float> b (2, 1024);
        juce::MidiBuffer midi;
        bool fin = true;
        for (int k = 0; k < 400; ++k)
        {
            const int sz = 1 + (k * 97) % 1024;
            b.setSize (2, sz, false, false, true);
            for (int i = 0; i < sz; ++i) { b.setSample (0, i, 0.3f); b.setSample (1, i, -0.3f); }
            proc.processBlock (b, midi);
            for (int i = 0; i < sz; ++i) fin &= std::isfinite (b.getSample (0, i));
        }
        ok &= fin;
        std::printf ("variable block sizes: %s\n", fin ? "OK" : "FAIL");
    }

    // 4b) auval 비슷한 조건: 모노, 여러 샘플레이트, 큰 블록, 모든 단계 켬
    for (int chs : { 1, 2 })
        for (double rate : { 44100.0, 96000.0, 192000.0 })
        {
            PitchDriftProcessor proc;
            proc.setPlayConfigDetails (chs, chs, rate, 512);
            proc.prepareToPlay (rate, 512);
            for (auto id : { PD::ID::onChop, PD::ID::onGrit, PD::ID::onGrain, PD::ID::onFx, PD::ID::onPunch, PD::ID::onDly })
                proc.setParam (id, 1.0f);
            proc.setParam (PD::ID::cStyle, 1.0f);
            juce::AudioBuffer<float> b (chs, 8192);
            juce::MidiBuffer mm;
            bool fin = true;
            for (int k = 0; k < 60; ++k)
            {
                const int sz = k % 3 == 0 ? 8192 : k % 3 == 1 ? 4096 : 17;
                b.setSize (chs, sz, false, false, true);
                for (int c = 0; c < chs; ++c) for (int i = 0; i < sz; ++i) b.setSample (c, i, std::sin (i * 0.05f) * 0.5f);
                proc.processBlock (b, mm);
                for (int c = 0; c < chs; ++c) for (int i = 0; i < sz; ++i) fin &= std::isfinite (b.getSample (c, i));
            }
            proc.releaseResources();
            ok &= fin;
            std::printf ("auval-like ch=%d sr=%.0f: %s\n", chs, rate, fin ? "OK" : "FAIL");
        }

    // 5) 에디터 화면 스냅샷
    if (argc > 1)
    {
        PitchDriftProcessor proc;
        proc.setPlayConfigDetails (2, 2, sr, block);
        proc.prepareToPlay (sr, block);
        juce::File vc ("/tmp/vc.wav");
        if (vc.existsAsFile()) proc.loadSample (vc);
        for (auto [prog, file, en, retro, tabIdx] : { std::tuple { 31, "retro_chop_ko", false, true, 4 }, std::tuple { 21, "modern_grain_ko", false, false, 1 },
                                                     std::tuple { 54, "retro_punch_en", true, true, 5 }, std::tuple { 42, "modern_chop_en", true, false, 4 },
                                                     std::tuple { 61, "retro_mod_ko", false, true, 3 }, std::tuple { 79, "modern_fx_ko", false, false, 2 }, std::tuple { 91, "modern_presets_ko", false, false, 9 }, std::tuple { 5, "retro_presets_en", true, true, 9 } })
        {
            PD::setEnglish (en);
            proc.uiTheme = retro ? "retro" : "modern";
            MainPanel::debugShowPresets = tabIdx == 9;
            MainPanel::lastTab = tabIdx == 9 ? 4 : tabIdx;
            proc.setCurrentProgram (prog);
            render (proc, sr, block, 1.3, false);
            std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
            ed->setSize (1280, 1048);
            ed->setVisible (true);
            for (int k = 0; k < 20; ++k)
            {
                juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
                render (proc, sr, block, 0.05, false);
            }
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            juce::File f (juce::String (argv[1]) + "/pinkleap_" + file + ".png");
            f.deleteFile();
            juce::FileOutputStream os (f);
            juce::PNGImageFormat().writeImageToStream (img, os);
            std::printf ("snapshot: %s\n", f.getFullPathName().toRawUTF8());
        }
    }

    std::printf ("%s\n", ok ? "ALL OK" : "SOME FAILED");
    return ok ? 0 : 1;
}
