// 로컬 검증용: 스타일/색상 조합별 화면을 PNG로 저장
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"

static void feed (WaveScopeProcessor& proc, double& phase, int samples)
{
    const double sr = 48000.0;
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    for (int pos = 0; pos < samples; pos += 512)
    {
        for (int i = 0; i < 512; ++i)
        {
            const double p = phase;
            const float base = 0.55f * (float) std::sin (p) + 0.2f * (float) std::sin (3.0 * p + 0.4)
                             + 0.1f * (float) std::sin (7.0 * p);
            buf.setSample (0, i, base);
            buf.setSample (1, i, 0.5f * (float) std::sin (p + 0.9) + 0.18f * (float) std::sin (5.0 * p));
            phase += 2.0 * juce::MathConstants<double>::pi * 220.0 / sr;
        }
        proc.processBlock (buf, midi);
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File outDir (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());

    struct Combo { int style, theme; float timeMs; bool trail; };
    const Combo combos[] {
        { WS::line,   0, 20.0f, false }, { WS::glow,   2, 20.0f, false },
        { WS::filled, 1, 20.0f, false }, { WS::mirror, 3, 60.0f, false },
        { WS::bars,   7, 40.0f, false }, { WS::dots,   4, 20.0f, false },
        { WS::stereo, 6, 20.0f, false }, { WS::vector, 5, 20.0f, false },
    };

    const int W = 860, H = 460, cols = 2;
    juce::Image sheet (juce::Image::RGB, W * cols, H * 4, true);
    juce::Graphics sg (sheet);

    int idx = 0;
    for (const auto& c : combos)
    {
        WaveScopeProcessor proc;
        proc.prepareToPlay (48000.0, 512);
        proc.view.style = c.style;
        proc.view.theme = c.theme;
        proc.view.timeMs = c.timeMs;
        proc.view.trail = c.trail;
        proc.view.thickness = 3;

        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        ed->setSize (W, H);
        double phase = 0.0;
        for (int k = 0; k < 8; ++k)
        {
            feed (proc, phase, 2048);
            juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
        }

        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        sg.drawImageAt (img, (idx % cols) * W, (idx / cols) * H);
        std::printf ("%s / %s ok\n", WS::styleNames()[c.style].toRawUTF8(), WS::themes()[(size_t) c.theme].name);
        ++idx;
    }

    // 상태 저장/복원
    {
        WaveScopeProcessor a, b;
        a.view.theme = 7; a.view.style = 4; a.view.trail = true; a.view.timeMs = 55.0f;
        juce::MemoryBlock mb;
        a.getStateInformation (mb);
        b.setStateInformation (mb.getData(), (int) mb.getSize());
        const bool ok = b.view.theme == 7 && b.view.style == 4 && b.view.trail && std::abs (b.view.timeMs - 55.0f) < 0.01f;
        std::printf ("state round-trip: %s\n", ok ? "OK" : "FAIL");
    }

    auto f = outDir.getChildFile ("wavescope_styles.png");
    f.deleteFile();
    juce::FileOutputStream os (f);
    juce::PNGImageFormat().writeImageToStream (sheet, os);
    std::printf ("sheet: %s\n", f.getFullPathName().toRawUTF8());
    return 0;
}
