// 로컬 검증용: 스킨/스타일 조합별 화면을 PNG로 저장
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"

// 가짜 호스트: 120 BPM, 재생 중
struct FakeHead : juce::AudioPlayHead
{
    double sr = 48000.0;
    int64_t samples = 0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        const double sec = (double) samples / sr;
        p.setBpm (120.0);
        p.setIsPlaying (true);
        p.setTimeInSeconds (sec + 12.4);
        p.setPpqPosition ((sec + 12.4) * 2.0);
        p.setTimeSignature (TimeSignature { 4, 4 });
        return p;
    }
};

static void feed (WaveScopeProcessor& proc, FakeHead& head, int samples)
{
    const double sr = 48000.0;
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    juce::Random rnd (3);
    for (int pos = 0; pos < samples; pos += 512)
    {
        for (int i = 0; i < 512; ++i)
        {
            const double t = (double) (head.samples + i) / sr;
            const double beatT = std::fmod (t, 0.5);
            const float kick = 0.6f * (float) std::exp (-beatT / 0.12) * (float) std::sin (2.0 * juce::MathConstants<double>::pi * 55.0 * t);
            const float tone = 0.25f * (float) std::sin (2.0 * juce::MathConstants<double>::pi * 220.0 * t)
                             + 0.1f * (float) std::sin (2.0 * juce::MathConstants<double>::pi * 660.0 * t + 0.4);
            const float hat = (std::fmod (t, 0.25) < 0.03 ? 0.12f : 0.02f) * (rnd.nextFloat() * 2.0f - 1.0f);
            buf.setSample (0, i, kick + tone + hat);
            buf.setSample (1, i, kick + 0.8f * tone * (float) std::cos (t * 3.0) + hat);
        }
        proc.processBlock (buf, midi);
        head.samples += 512;
    }
}

// 4마디 루프로 도는 호스트 + MIDI 패턴 (Lanegraph 검사용)
struct LoopHead : juce::AudioPlayHead
{
    double sr = 48000.0;
    int64_t samples = 0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        const double sec = (double) samples / sr;
        p.setBpm (120.0);
        p.setIsPlaying (true);
        p.setTimeInSeconds (sec);
        p.setPpqPosition (std::fmod (sec * 2.0, 16.0));
        p.setTimeSignature (TimeSignature { 4, 4 });
        return p;
    }
};

static void feedLoop (WaveScopeProcessor& proc, LoopHead& head, int samples, bool withMidi)
{
    const double sr = 48000.0;
    juce::AudioBuffer<float> buf (2, 512);
    juce::Random rnd (5);
    const int chords[4][4] { { 48, 51, 55, 58 }, { 44, 48, 51, 55 }, { 51, 55, 58, 62 }, { 46, 50, 53, 58 } };
    const int mel[16] { 72, 75, 77, 79, 77, 75, 72, 70, 79, 82, 84, 82, 74, 72, 70, 74 };
    for (int pos = 0; pos < samples; pos += 512)
    {
        juce::MidiBuffer midi;
        for (int i = 0; i < 512; ++i)
        {
            const double t = (double) (head.samples + i) / sr;
            const double ppq = std::fmod (t * 2.0, 16.0), prevPpq = std::fmod ((t - 1.0 / sr) * 2.0, 16.0);
            const double bt = std::fmod (ppq, 1.0);
            const float kick = 0.6f * (float) std::exp (-bt / 0.06) * (float) std::sin (2.0 * juce::MathConstants<double>::pi * 55.0 * t);
            const int bar = (int) (ppq / 4.0);
            float tone = 0;
            for (int k = 0; k < 4; ++k) tone += 0.05f * (float) std::sin (2.0 * juce::MathConstants<double>::pi * 440.0 * std::pow (2.0, (chords[bar][k] - 69) / 12.0) * t);
            const float hat = (std::fmod (ppq, 0.5) < 0.04 ? 0.15f : 0.01f) * (rnd.nextFloat() * 2.0f - 1.0f);
            buf.setSample (0, i, kick + tone + hat);
            buf.setSample (1, i, kick + tone * 0.7f + hat);
            if (! withMidi) continue;
            // 박마다 경계를 넘으면 노트 보냄
            if (std::floor (ppq * 2.0) != std::floor (prevPpq * 2.0) || (ppq < prevPpq))
            {
                const int step = (int) std::floor (ppq * 2.0) % 32;
                if (step % 8 == 0)
                    for (int k = 0; k < 4; ++k) midi.addEvent (juce::MidiMessage::noteOn (1, chords[bar][k], (juce::uint8) 90), i);
                if (step % 8 == 7)
                    for (int k = 0; k < 4; ++k) midi.addEvent (juce::MidiMessage::noteOff (1, chords[bar][k]), i);
                midi.addEvent (juce::MidiMessage::noteOn (1, mel[step % 16], (juce::uint8) 100), i);
                midi.addEvent (juce::MidiMessage::noteOn (1, 36 + (step % 4 == 0 ? 0 : 7), (juce::uint8) 100), i);
            }
            if (std::floor ((ppq + 0.4) * 2.0) != std::floor ((prevPpq + 0.4) * 2.0))
            {
                const int step = (int) std::floor (ppq * 2.0) % 32;
                midi.addEvent (juce::MidiMessage::noteOff (1, mel[step % 16]), i);
                midi.addEvent (juce::MidiMessage::noteOff (1, 36 + (step % 4 == 0 ? 0 : 7)), i);
            }
        }
        proc.processBlock (buf, midi);
        head.samples += 512;
    }
}

static void lanegraphSnapshots (const juce::File& outDir)
{
    struct LC { int palette; bool midi; const char* name; };
    const LC cases[] { { 0, true, "paper_midi" }, { 1, true, "night_midi" }, { 3, true, "pinkleap_midi" },
                       { 8, false, "ocean_audio" }, { 10, true, "sunset_midi" }, { 6, true, "amber_midi" } };
    for (auto& c : cases)
    {
        WaveScopeProcessor proc;
        LoopHead head;
        proc.setPlayHead (&head);
        proc.prepareToPlay (48000.0, 512);
        proc.view.mode = 1;
        proc.view.palette = c.palette;
        proc.view.laneW = 1000;
        proc.view.laneH = 1240;
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        // 루프를 한 번 이상 돌려서 앞으로 올 음이 보이게
        for (int k = 0; k < 760; ++k)
        {
            feedLoop (proc, head, 800, c.midi);
            juce::MessageManager::getInstance()->runDispatchLoopUntil (17);
        }
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        auto f = outDir.getChildFile (juce::String ("lanegraph_") + c.name + ".png");
        f.deleteFile();
        juce::FileOutputStream os (f);
        juce::PNGImageFormat().writeImageToStream (img, os);
        auto* lv = dynamic_cast<WaveScopeEditor*> (ed.get())->getLanegraph();
        std::printf ("lanegraph %s: %dx%d midiMode=%d\n", c.name, ed->getWidth(), ed->getHeight(), lv->midiMode() ? 1 : 0);
        ed.reset();
        proc.setPlayHead (nullptr);
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File outDir (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());

    lanegraphSnapshots (outDir);
    if (argc > 2) return 0;

    struct Combo { int style, theme, sync, w, h; };
    const Combo combos[] {
        { WS::line,     12, 5, 860, 480 },   // Y2K Pink, 1마디 동기화
        { WS::spectrum, 13, 0, 860, 480 },   // Chrome
        { WS::filled,   14, 0, 860, 480 },   // Cassette
        { WS::bars,     15, 3, 860, 480 },   // Pocket LCD, 1/4
        { WS::glow,     16, 0, 860, 480 },   // Vapor
        { WS::vector,   17, 0, 860, 480 },   // Midnight
        { WS::line,      1, 5, 860, 480 },   // Pink (기존 스킨), 1마디 동기화
        { WS::spectrum, 12, 0, 720, 400 },   // Y2K Pink, Size S
    };

    const int W = 860, H = 480, cols = 2;
    juce::Image sheet (juce::Image::RGB, W * cols, H * 4, true);
    juce::Graphics sg (sheet);
    sg.fillAll (juce::Colour (0xff202020));

    int idx = 0;
    for (const auto& c : combos)
    {
        WaveScopeProcessor proc;
        FakeHead head;
        proc.setPlayHead (&head);
        proc.prepareToPlay (48000.0, 512);
        proc.view.style = c.style;
        proc.view.theme = c.theme;
        proc.view.sync = c.sync;
        proc.view.timeMs = 20.0f;
        proc.view.thickness = 3;
        proc.view.width = c.w;
        proc.view.height = c.h;

        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        for (int k = 0; k < 30; ++k)
        {
            feed (proc, head, 2048);
            juce::MessageManager::getInstance()->runDispatchLoopUntil (15);
        }

        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        sg.drawImageAt (img, (idx % cols) * W, (idx / cols) * H);
        std::printf ("%s / %s / sync %d / %dx%d ok\n", WS::styleNames()[c.style].toRawUTF8(),
                     WS::themes()[(size_t) c.theme].name, c.sync, ed->getWidth(), ed->getHeight());
        ed.reset();
        proc.setPlayHead (nullptr);
        ++idx;
    }

    // 상태 저장/복원
    {
        WaveScopeProcessor a, b;
        a.view.theme = 15; a.view.style = 8; a.view.trail = true; a.view.timeMs = 55.0f;
        a.view.sync = 5; a.view.width = 1120; a.view.height = 620;
        juce::MemoryBlock mb;
        a.getStateInformation (mb);
        b.setStateInformation (mb.getData(), (int) mb.getSize());
        const bool ok = b.view.theme == 15 && b.view.style == 8 && b.view.trail && std::abs (b.view.timeMs - 55.0f) < 0.01f
                     && b.view.sync == 5 && b.view.width == 1120 && b.view.height == 620;
        std::printf ("state round-trip: %s\n", ok ? "OK" : "FAIL");
    }

    auto f = outDir.getChildFile ("wavescope_retro.png");
    f.deleteFile();
    juce::FileOutputStream os (f);
    juce::PNGImageFormat().writeImageToStream (sheet, os);
    std::printf ("sheet: %s\n", f.getFullPathName().toRawUTF8());
    return 0;
}
