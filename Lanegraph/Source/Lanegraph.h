#pragma once

#include "PluginProcessor.h"
#include <juce_dsp/juce_dsp.h>
#include <map>
#include <vector>

// Lanegraph 화면: 벡터 · 산맥 스펙트럼 · 피아노롤 · 파형 · 3D 레인 · 건반
// MIDI가 들어오면 MIDI로 정확하게, 없으면 소리를 분석해서 대략적으로 그림.
// 같은 구간을 다시 재생하면(루프) 지난번에 기록한 음을 앞쪽에 미리 보여 줌.
namespace LG
{
    struct Palette
    {
        const char* name;
        juce::uint32 bg, paper, ink, sub, line, faint, past, accent, onAccent, keyW, keyB, road, row;
    };
    const std::vector<Palette>& palettes();

    struct TNote  { double start = 0, end = -1; int note = 60, pass = 0, cls = 5, src = 0; bool live = false; };
    struct TEvent { double t = 0, d = 0.15; int kind = 0, pass = 0; bool open = false; };   // 0 kick 1 snare 2 hat 3 fx
    struct Aux    { float peak = 0, bass = 0, inst = 0, dr = 0, fx = 0; int pass = 0; };
}

class LanegraphView : public juce::Component
{
public:
    static constexpr int baseW = 1000, baseH = 1240;

    explicit LanegraphView (WaveScopeProcessor&);

    // 에디터 타이머에서 매 프레임 호출 (UI 스레드)
    void tick (const std::vector<float>& histL, const std::vector<float>& histR, int writePos, int mask,
               int newSamples, double ppq, double bpm, bool playing, bool hasPpq, int beatsPerBar, double sampleRate);

    std::function<void()> onBackToScope;
    std::function<void (int, int)> onSizePreset;   // 헤더의 S/M/L/XL 버튼

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

    // 테스트용: 현재 MIDI/오디오 모드
    bool midiMode() const noexcept { return midiActive; }

private:
    const LG::Palette& pal() const;
    // 창 비율이 달라도 내용은 비율을 지키며 꽉 차게 (가운데 정렬)
    float scale() const noexcept { return juce::jmin ((float) getWidth() / (float) baseW, (float) getHeight() / (float) baseH); }
    float offsetX() const noexcept { return ((float) getWidth() - (float) baseW * scale()) * 0.5f; }

    void analyse (const std::vector<float>& hL, const std::vector<float>& hR, int writePos, int mask, int newSamples, double sr);
    void addNote (double start, int note, int src);
    void endNote (double t, int note, int src);
    void sweep();

    void drawHeader (juce::Graphics&);
    void drawVector (juce::Graphics&, juce::Rectangle<float>);
    void drawSpectrum (juce::Graphics&, juce::Rectangle<float>);
    void drawRoll (juce::Graphics&, juce::Rectangle<float>);
    void drawAux (juce::Graphics&, juce::Rectangle<float>);
    void drawLanes (juce::Graphics&, juce::Rectangle<float>);
    void drawKeys (juce::Graphics&, juce::Rectangle<float>);
    void panelFrame (juce::Graphics&, juce::Rectangle<float>, const char* title);
    void label (juce::Graphics&, const juce::String&, float x, float y, juce::Colour, float size = 9.0f, bool bold = false);

    bool sounding (const LG::TNote&) const noexcept;
    double noteEnd (const LG::TNote& n) const noexcept { return n.end < 0 ? beat : n.end; }

    WaveScopeProcessor& processor;

    // 시간
    double beat = 0, lastBeat = 0, bpmNow = 120, sweepFrom = 0;
    bool playingNow = false, hostClock = false;
    int pass = 0, bpb = 4;

    // 기록
    std::vector<LG::TNote> notes;
    std::vector<LG::TEvent> events;
    std::map<long long, LG::Aux> aux;
    double midiLastBeat = -1.0e9;
    bool midiActive = false;

    // 분석
    static constexpr int fftOrder = 13, fftSize = 1 << fftOrder;
    juce::dsp::FFT fft { fftOrder };
    juce::dsp::WindowingFunction<float> window { (size_t) fftSize, juce::dsp::WindowingFunction<float>::hann };
    std::vector<float> fftBuf = std::vector<float> ((size_t) fftSize * 2), mag = std::vector<float> ((size_t) fftSize / 2);
    double srNow = 48000.0;
    float prevBand[3] {}, avgBand[3] { 1.0e-6f, 1.0e-6f, 1.0e-6f }, lastHit[3] { -9, -9, -9 };
    float noiseFast = 0, noiseSlow = 1.0e-4f, maxBass = 1.0e-4f, maxInst = 1.0e-4f;
    bool fxOn = false;
    int cand[128] {}, miss[128] {};
    juce::IIRFilter drumFilt[3];
    double filtRate = 0;
    std::vector<float> scratch = std::vector<float> (8192);

    // 그림용
    static constexpr int ridgeN = 26, ridgeB = 110;
    std::vector<std::vector<float>> ridge;
    int frame = 0;
    std::vector<float> vecL = std::vector<float> (512), vecR = std::vector<float> (512);
    float corrS = 0, widthS = 0, balS = 0;
    juce::Random rng;

    juce::Rectangle<float> scopeBtn;
    std::vector<juce::Rectangle<float>> sizeBtns;
    std::vector<juce::Rectangle<float>> swatches;
};
