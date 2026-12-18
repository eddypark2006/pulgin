#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <signalsmith-stretch/signalsmith-stretch.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <tuple>
#include <array>
#include <atomic>
#include <map>
#include <string_view>
#include <vector>

//==============================================================================
namespace PD
{
    // 파라미터 ID
    namespace ID
    {
        inline constexpr const char* mode      = "mode";       // 0 Random, 1 Draw
        inline constexpr const char* length    = "length";     // 0=1마디, 1=2마디, 2=4마디
        inline constexpr const char* snap      = "snap";       // 0=1/16, 1=끔
        inline constexpr const char* rAmount   = "rAmount";
        inline constexpr const char* rSpeed    = "rSpeed";
        inline constexpr const char* rSmooth   = "rSmooth";
        inline constexpr const char* rMix      = "rMix";
        inline constexpr const char* dAmount   = "dAmount";
        inline constexpr const char* dGlide    = "dGlide";
        inline constexpr const char* dMix      = "dMix";
        inline constexpr const char* chaos     = "chaos";
        inline constexpr const char* spike     = "spike";
        inline constexpr const char* transpose = "transpose";
        inline constexpr const char* direction = "direction";  // 0 위아래, 1 아래로만, 2 위로만
        inline constexpr const char* dlyWet    = "dlyWet";
        inline constexpr const char* dlySpeed  = "dlySpeed";
        inline constexpr const char* dlyTime   = "dlyTime";
        inline constexpr const char* xover     = "xover";
        inline constexpr const char* crush     = "crush";
        inline constexpr const char* loVol     = "loVol";
        inline constexpr const char* loShape   = "loShape";
        inline constexpr const char* loRamt    = "loRamt";
        inline constexpr const char* loRspd    = "loRspd";
        inline constexpr const char* hiVol     = "hiVol";
        inline constexpr const char* hiShape   = "hiShape";
        inline constexpr const char* hiRamt    = "hiRamt";
        inline constexpr const char* hiRspd    = "hiRspd";
    }

    enum Shape { Smooth = 0, Linear = 1, Step = 2 };

    struct Point
    {
        float x = 0.0f;   // 박 단위 (0 ~ 길이*4)
        float y = 0.0f;   // Random: 세기 0~1, Draw: 반음 -24~24
        int shape = Smooth; // 이 점에서 다음 점까지 구간 모양
    };

    using PointList = std::vector<Point>;
    inline constexpr int maxPoints = 256;

    float evaluate (const PointList& pts, float beat) noexcept;
    float lengthBeats (int lengthIndex) noexcept;

    //==========================================================================
    // 에디터(메시지 스레드) <-> 오디오 스레드 사이 점 목록 공유
    class PointsModel
    {
    public:
        PointsModel();

        PointList get (int mode) const;
        void set (int mode, PointList newPoints);
        void scaleX (float factor);   // 길이 변경 시

        // 오디오 스레드: 바뀌었으면 복사 (락을 못 잡으면 이전 값 유지)
        void pullForAudio (std::array<PointList, 2>& dest, uint32_t& seenVersion) const noexcept;

        uint32_t version() const noexcept { return ver.load(); }

        juce::ValueTree toValueTree() const;
        void fromValueTree (const juce::ValueTree&);

    private:
        mutable juce::SpinLock lock;
        std::array<PointList, 2> lists;
        std::atomic<uint32_t> ver { 1 };
    };

    //==========================================================================
    // RANDOMSYNTH 스타일 랜덤 생성기 (Chaos: 간격 불규칙, Spike: 가끔 크게 튐)
    class RandGen
    {
    public:
        explicit RandGen (juce::int64 seed) : rng (seed) {}
        float next (double t, float hz, float smoothPct, float chaos, float spike) noexcept;
        void reset() noexcept { prev = target = last = 0.0f; start = -1.0; jump = false; }

    private:
        juce::Random rng;
        float prev = 0.0f, target = 0.0f, last = 0.0f;
        double start = -1.0, interval = 0.25;
        bool jump = false;
    };
}

//==============================================================================
class PitchDriftProcessor : public juce::AudioProcessor
{
public:
    PitchDriftProcessor();
    ~PitchDriftProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.1; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    void applyPreset (int index);
    void setParam (const juce::String& id, float realValue);

    juce::AudioProcessorValueTreeState apvts;
    PD::PointsModel points;

    // 에디터 표시용
    std::atomic<float> uiBeat { 0.0f };
    std::atomic<float> uiRandNorm { 0.0f };   // r * env (Random 모드)
    std::atomic<float> uiSemis { 0.0f };      // 현재 총 음정 (반음)
    std::atomic<float> uiLoDrive { 0.0f }, uiHiDrive { 0.0f };
    std::atomic<bool>  uiPlaying { false };
    std::atomic<int>   presetChangeCounter { 0 };

private:
    float p (const char* id) const noexcept { return params.at (std::string_view (id))->load(); }

    void prepareStretch();

    std::map<std::string_view, std::atomic<float>*> params; // 키는 파라미터 ID 문자열을 가리킴 (오디오 스레드 할당 없음)

    double sr = 48000.0;
    int maxBlock = 512;
    int numCh = 2;
    int latency = 0;
    int currentProgram = 0;

    signalsmith::stretch::SignalsmithStretch<float> stretch;
    juce::AudioBuffer<float> wetBuf, dryDelayBuf;
    int dryWritePos = 0;

    std::array<PD::PointList, 2> audioPts;
    uint32_t seenVersion = 0;

    PD::RandGen rPitch { 11 }, rLo { 23 }, rHi { 37 }, rDly { 51 };

    double timeSec = 0.0;      // 랜덤 생성기 시간축
    double freePpq = 0.0;      // 트랜스포트 정지 시 자체 진행
    float smoothedSemis = 0.0f;

    // Split Shaper
    struct BandSmooth
    {
        juce::SmoothedValue<float> pre, comp, blend, vol;
        void reset (double rate) { for (auto* s : { &pre, &comp, &blend, &vol }) s->reset (rate, 0.02); }
    };
    juce::dsp::LinkwitzRileyFilter<float> xoverFilt;
    BandSmooth loSm, hiSm;
    float xoverCurrent = 250.0f;

    // Random Delay
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> delay { 1 << 14 };
    float delaySamplesSm = 0.0f;
    juce::SmoothedValue<float> dlyWetSm, dlyDrySm;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PitchDriftProcessor)
};
