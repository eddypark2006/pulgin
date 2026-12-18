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

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const double sr = 48000.0;
    const int block = 512;
    bool ok = true;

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

    // 5) 에디터 화면 스냅샷
    if (argc > 1)
    {
        PitchDriftProcessor proc;
        proc.setPlayConfigDetails (2, 2, sr, block);
        proc.prepareToPlay (sr, block);
        for (auto [prog, file, en] : { std::tuple { 1, "grit_ko", false }, std::tuple { 38, "random_ko", false }, std::tuple { 6, "grain_en", true } })
        {
            PD::setEnglish (en);
            proc.setCurrentProgram (prog);
            render (proc, sr, block, 1.3, false);
            std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
            ed->setSize (1280, 900);
            ed->setVisible (true);
            for (int k = 0; k < 20; ++k)
            {
                juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
                render (proc, sr, block, 0.05, false);
            }
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            juce::File f (juce::String (argv[1]) + "/pitchdrift_" + file + ".png");
            f.deleteFile();
            juce::FileOutputStream os (f);
            juce::PNGImageFormat().writeImageToStream (img, os);
            std::printf ("snapshot: %s\n", f.getFullPathName().toRawUTF8());
        }
    }

    std::printf ("%s\n", ok ? "ALL OK" : "SOME FAILED");
    return ok ? 0 : 1;
}
