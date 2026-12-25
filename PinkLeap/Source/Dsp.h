#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <memory>
#include <vector>

// Pink Leap 3.0 의 새 사운드 모듈: 찹 시퀀서, FX 슬롯, 펀치, LFO 모양
namespace PD
{
    //==========================================================================
    // 찹 칸
    struct Cell
    {
        float p = 0.0f;     // 위치 0~1 (소스 길이 기준)
        float g = 80.0f;    // 그레인 길이 ms
        float sp = 20.0f;   // 그레인 간격 0~100
        float ch = 0.0f;    // 카오스 0~100
        float st = 0.0f;    // 음정 반음
        float len = 1.0f;   // 드라이 길이 (1/16 단위)
        bool on = true;
    };

    inline constexpr int maxCells = 64;
    using CellArray = std::array<Cell, maxCells>;

    struct CellOverride { const char* key; float value; };
    CellArray makeCells (const juce::String& pattern, const std::vector<CellOverride>& over, const std::vector<float>& onsets);

    class CellsModel
    {
    public:
        CellsModel();
        CellArray get() const;
        void set (const CellArray&);
        void pullForAudio (CellArray& dest, uint32_t& seen) const noexcept;
        uint32_t version() const noexcept { return ver.load(); }
        juce::ValueTree toValueTree() const;
        void fromValueTree (const juce::ValueTree&);

    private:
        mutable juce::SpinLock lock;
        CellArray cells;
        std::atomic<uint32_t> ver { 1 };
    };

    //==========================================================================
    // LFO 모양 (x 0~1, y 0~1)
    struct LfoPoint { float x, y; };
    class LfoModel
    {
    public:
        LfoModel();
        std::vector<LfoPoint> get() const;
        void set (std::vector<LfoPoint>);
        void pullForAudio (std::vector<LfoPoint>& dest, uint32_t& seen) const noexcept;
        juce::ValueTree toValueTree() const;
        void fromValueTree (const juce::ValueTree&);
        static float eval (const std::vector<LfoPoint>&, float x) noexcept;

    private:
        mutable juce::SpinLock lock;
        std::vector<LfoPoint> pts;
        std::atomic<uint32_t> ver { 1 };
    };

    //==========================================================================
    struct ChopParams
    {
        int style = 0, mode = 0, rate = 0, numCells = 16, choke = 0, capBars = 2, keyLock = 0;
        bool freeze = false;
        float a = 5, d = 120, s = 80, r = 60, lo = 20, hi = 20000, q = 10, mix = 100, fade = 3;
        int selected = 0;
    };

    class ChopEngine
    {
    public:
        void prepare (double sampleRate, int maxBlock);
        void process (float* l, float* r, int n, double ppq, double ppqPerSample, double bpm,
                      const ChopParams&, const CellArray&, float wetGain);

        // 메시지 스레드
        void setSample (std::unique_ptr<juce::AudioBuffer<float>> buf, double fileRate);
        bool hasSample() const;
        void computePeaks (std::vector<float>& out, int count) const;
        std::vector<float> computeOnsets() const;
        void triggerKey (int cell) { pendingKey.store (cell); }

        std::atomic<int> uiCell { -1 };
        std::atomic<float> uiFrac { 0.0f }, uiWrite { 0.0f };

    private:
        struct Grain { bool active = false; double pos = 0, rate = 1; int t = 0, len = 0, gen = 0; float amp = 0, gl = 1, gr = 1; };
        struct Dry   { bool active = false; double pos = 0, rate = 1; int t = 0, hold = 0, rel = 0, att = 0, dec = 0, fadeOut = -1, fadeLen = 0, gen = 0; float sus = 1, amp = 1; };
        struct Note  { bool active = false; Cell cell; int t = 0, dur = 0, rel = 0; double next = 0; };

        float readSrc (int ch, double pos, int gen) const noexcept;
        void writeCapture (int idx, float l, float r) noexcept;
        void startFade (Dry&, int len) noexcept;
        double srcLen() const noexcept;
        double srcRateMul() const noexcept;
        void trigger (int cellIndex, const Cell&, const ChopParams&, double stepSamples, double sixteenthSamples);
        float envAt (int t, int dur, const ChopParams&) const noexcept;

        double sr = 48000.0;
        // 녹음: capL/R 에 쓰는 동안 재생은 직전에 다 채운 한 바퀴(rdL/R)를 읽어서
        // 재생 위치가 녹음 위치를 지나며 생기는 틱 소리를 없앰
        std::vector<float> capL, capR, rdL, rdR;
        int capLen = 1, readLen = 0, gen = 0, writeIdx = 0, lastIdx = -1;
        bool haveFull = false;
        float lastL = 0.0f, lastR = 0.0f;
        double lastPh = -1.0;

        mutable juce::SpinLock sampleLock;
        std::unique_ptr<juce::AudioBuffer<float>> active, pending;
        double activeRate = 48000.0, pendingRate = 48000.0;
        bool pendingFlag = false;

        std::array<Grain, 64> grains {};
        std::array<Dry, 16> drys {};
        Note note;
        long long lastStep = -1;
        int curCell = -1, curDur = 1, curAge = 0;
        std::atomic<int> pendingKey { -1 };
        juce::Random rng { 1234 };
        juce::dsp::StateVariableTPTFilter<float> hp, lp;
        juce::SmoothedValue<float> wetSm;
    };

    //==========================================================================
    class FxSlot
    {
    public:
        void prepare (double sampleRate);
        void process (float& l, float& r, int type, float amount, float mix, double bpm) noexcept;

    private:
        double sr = 48000.0;
        // bit
        float holdL = 0, holdR = 0; int holdCount = 0;
        // chorus / delay
        std::vector<float> bufL, bufR; int wp = 0;
        double lfo = 0, lfo2 = 0.25;
        // filter / phaser
        juce::dsp::StateVariableTPTFilter<float> svf;
        std::array<float, 8> apL {}, apR {};
        float fbL = 0, fbR = 0;
        // reverb
        juce::Reverb reverb;
        float lastRoom = -1, lastFreeze = -1;
        float readTap (const std::vector<float>& b, float delaySamples) const noexcept;
    };

    class MasterPolish
    {
    public:
        void prepare (double sampleRate);
        void process (float& l, float& r, float comp, float lowCut, float highCut) noexcept;

    private:
        double sr = 48000.0;
        juce::dsp::StateVariableTPTFilter<float> hpF, lpF;
        float env = 0, gain = 1, lastLow = -1, lastHigh = -1;
    };

    //==========================================================================
    struct PunchParams
    {
        float trans = 6, att = 10, body = -3, bodyTime = 120, sens = 60, drive = 3, mix = 100, lo = 0, mid = 0, hi = 0;
        int clip = 1, band = 0;
        bool delta = false;
    };

    class Punch
    {
    public:
        void prepare (double sampleRate, int maxBlock);
        void process (float& l, float& r, const PunchParams&, float stageGain) noexcept;
        std::atomic<float> uiIn { 0 }, uiOut { 0 };
        float peakIn = 0, peakOut = 0;

    private:
        double sr = 48000.0;
        std::array<float, 3> ef {}, es {}, eb {}, gs { 1, 1, 1 };
        juce::dsp::LinkwitzRileyFilter<float> x1, x2;
    };
}
