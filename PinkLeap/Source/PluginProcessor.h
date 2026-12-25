#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <signalsmith-stretch/signalsmith-stretch.h>
#include "Dsp.h"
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
    namespace ID
    {
        inline constexpr const char* mode      = "mode";       // 0 Random, 1 Draw
        inline constexpr const char* length    = "length";     // 0..4 = 1, 2, 4, 8, 16마디
        inline constexpr const char* snap      = "snap";       // 0 1/16, 1 1/8, 2 1/4, 3 끔
        inline constexpr const char* keyLock   = "keyLock";    // 0 끔, 1 옥타브만, 2 5도·4도까지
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
        inline constexpr const char* loVol     = "loVol";
        inline constexpr const char* loShape   = "loShape";
        inline constexpr const char* loRamt    = "loRamt";
        inline constexpr const char* loRspd    = "loRspd";
        inline constexpr const char* hiVol     = "hiVol";
        inline constexpr const char* hiShape   = "hiShape";
        inline constexpr const char* hiRamt    = "hiRamt";
        inline constexpr const char* hiRspd    = "hiRspd";
        // Grit
        inline constexpr const char* tSat      = "tSat";       // 0 Tape, 1 Tube, 2 Fuzz
        inline constexpr const char* tClipMode = "tClipMode";  // 0 Soft, 1 Hard, 2 Fold
        inline constexpr const char* tDrive    = "tDrive";
        inline constexpr const char* tDens     = "tDens";
        inline constexpr const char* tClip     = "tClip";
        inline constexpr const char* tBits     = "tBits";
        inline constexpr const char* tRate     = "tRate";
        inline constexpr const char* tNoise    = "tNoise";
        inline constexpr const char* tTone     = "tTone";
        inline constexpr const char* tWiden    = "tWiden";
        inline constexpr const char* tComp     = "tComp";
        inline constexpr const char* tMix      = "tMix";
        // Grain
        inline constexpr const char* gMix      = "gMix";
        inline constexpr const char* gSize     = "gSize";
        inline constexpr const char* gDens     = "gDens";
        inline constexpr const char* gPitch    = "gPitch";
        inline constexpr const char* gSpread   = "gSpread";
        inline constexpr const char* gRev      = "gRev";
        inline constexpr const char* gScat     = "gScat";
        inline constexpr const char* gFb       = "gFb";
        inline constexpr const char* gWidth    = "gWidth";
        inline constexpr const char* gQuant    = "gQuant";     // 0 자유, 1 반음, 2 옥타브, 3 5도+옥타브
        inline constexpr const char* gSpeed    = "gSpeed";     // 0 1x, 1 1/2, 2 1/4, 3 정지
        inline constexpr const char* gEnv      = "gEnv";
        inline constexpr const char* gHum      = "gHum";
        inline constexpr const char* gDly      = "gDly";       // 0 1/16, 1 1/8, 2 3/16, 3 1/4
        inline constexpr const char* gDMix     = "gDMix";
        // Master
        inline constexpr const char* mMix      = "mMix";
        inline constexpr const char* mOut      = "mOut";
        // 3.0: 체인 켜기/끄기
        inline constexpr const char* onPitch   = "onPitch";
        inline constexpr const char* onChop    = "onChop";
        inline constexpr const char* onGrit    = "onGrit";
        inline constexpr const char* onGrain   = "onGrain";
        inline constexpr const char* onFx      = "onFx";
        inline constexpr const char* onPunch   = "onPunch";
        inline constexpr const char* onDly     = "onDly";
        // FX
        inline constexpr const char* fxAType   = "fxAType";
        inline constexpr const char* fxAAmt    = "fxAAmt";
        inline constexpr const char* fxAMix    = "fxAMix";
        inline constexpr const char* fxBType   = "fxBType";
        inline constexpr const char* fxBAmt    = "fxBAmt";
        inline constexpr const char* fxBMix    = "fxBMix";
        inline constexpr const char* mComp     = "mComp";
        inline constexpr const char* mLow      = "mLow";
        inline constexpr const char* mHigh     = "mHigh";
        // Mod
        inline constexpr const char* lfoRate   = "lfoRate";
        inline constexpr const char* lfoDepth  = "lfoDepth";
        inline constexpr const char* lfoTgt    = "lfoTgt";
        inline constexpr const char* m1        = "m1";
        inline constexpr const char* m2        = "m2";
        inline constexpr const char* m1Tgt     = "m1Tgt";
        inline constexpr const char* m2Tgt     = "m2Tgt";
        inline constexpr const char* mHum      = "mHum";
        // Chop
        inline constexpr const char* cStyle    = "cStyle";
        inline constexpr const char* cMode     = "cMode";
        inline constexpr const char* cRate     = "cRate";
        inline constexpr const char* cCells    = "cCells";
        inline constexpr const char* cChoke    = "cChoke";
        inline constexpr const char* cCap      = "cCap";
        inline constexpr const char* cFreeze   = "cFreeze";
        inline constexpr const char* cA        = "cA";
        inline constexpr const char* cD        = "cD";
        inline constexpr const char* cS        = "cS";
        inline constexpr const char* cR        = "cR";
        inline constexpr const char* cLo       = "cLo";
        inline constexpr const char* cHi       = "cHi";
        inline constexpr const char* cQ        = "cQ";
        inline constexpr const char* cMix      = "cMix";
        inline constexpr const char* cFade     = "cFade";
        // Punch
        inline constexpr const char* pTrans    = "pTrans";
        inline constexpr const char* pAtt      = "pAtt";
        inline constexpr const char* pBody     = "pBody";
        inline constexpr const char* pBTime    = "pBTime";
        inline constexpr const char* pSens     = "pSens";
        inline constexpr const char* pClip     = "pClip";
        inline constexpr const char* pDrive    = "pDrive";
        inline constexpr const char* pMix      = "pMix";
        inline constexpr const char* pBand     = "pBand";
        inline constexpr const char* pLo       = "pLo";
        inline constexpr const char* pMid      = "pMid";
        inline constexpr const char* pHi       = "pHi";
        inline constexpr const char* pDelta    = "pDelta";
    }

    enum Shape { Smooth = 0, Linear = 1, Step = 2 };

    struct Point
    {
        float x = 0.0f;     // 박
        float y = 0.0f;     // Random: 세기 0~1, Draw: 반음 -24~24
        int shape = Step;   // 이 점에서 다음 점까지 구간 모양
    };

    using PointList = std::vector<Point>;
    inline constexpr int maxPoints = 1024;
    inline constexpr int numLengths = 5;

    float evaluate (const PointList& pts, float beat) noexcept;
    int shapeAt (const PointList& pts, float beat) noexcept;
    float lengthBeats (int lengthIndex) noexcept;
    float snapBeats (int snapIndex) noexcept;          // 0이면 스냅 끔
    float quantizeLock (float semis, int lockMode) noexcept;
    const std::vector<float>& lockSteps (int lockMode);

    PointList shiftPoints (const PointList& src, float deltaBeats, float lengthBeats);
    PointList duplicatePoints (const PointList& src, float lengthBeats);
    PointList defaultRandomPoints (float lengthBeats);
    PointList cleanJumpPoints();

    const std::vector<std::pair<const char*, float>>& defaultValues();

    //==========================================================================
    class PointsModel
    {
    public:
        PointsModel();

        PointList get (int mode) const;
        void set (int mode, PointList newPoints);
        void scaleX (float factor);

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

    //==========================================================================
    struct Grain
    {
        double pos = 0.0, rate = 1.0;
        int len = 0, t = 0;
        float gl = 1.0f, gr = 1.0f, semis = 0.0f, back = 0.0f;
        bool reverse = false, active = false;
    };

    inline constexpr int maxGrains = 64;
    inline constexpr int uiGrainSlots = 48;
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
    double getTailLengthSeconds() const override { return 2.0; }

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
    float getParam (const char* id) const noexcept { return p (id); }

    juce::AudioProcessorValueTreeState apvts;
    PD::PointsModel points;
    PD::CellsModel cells;
    PD::LfoModel lfo;
    PD::ChopEngine chop;
    PD::Punch punch;

    // 화면 설정 (프로젝트에 저장)
    std::atomic<int> uiSelectedCell { 0 };
    juce::String uiTheme { "retro" };
    std::atomic<float> uiLfoPhase { 0.0f }, uiBpm { 120.0f }, uiPpq { 0.0f };
    std::atomic<int> uiChain { 0 };
    void applyCellPattern (const juce::String& pattern, const std::vector<PD::CellOverride>& over);
    bool loadSample (const juce::File&);
    juce::String sampleName, samplePath;

    // 에디터 표시용
    std::atomic<float> uiBeat { 0.0f }, uiRandNorm { 0.0f }, uiSemis { 0.0f };
    std::atomic<float> uiLoDrive { 0.0f }, uiHiDrive { 0.0f }, uiPeak { 0.0f };
    std::atomic<bool>  uiPlaying { false };
    std::atomic<int>   presetChangeCounter { 0 };
    std::array<std::atomic<float>, PD::uiGrainSlots * 4> uiGrains {};   // back(초), 반음, 역방향, 진행도
    std::atomic<int> uiGrainCount { 0 };

    // Grit 파형 표시용 FIFO
    juce::AbstractFifo scopeFifo { 8192 };
    std::vector<float> scopeData = std::vector<float> (8192, 0.0f);

private:
    float p (const char* id) const noexcept { return params.at (std::string_view (id))->load(); }
    void prepareStretch();
    void spawnGrain (float sizeMs, float pitch, float spread, int quant, float revPct, float scatMs, float widthPct);

    std::map<std::string_view, std::atomic<float>*> params;

    double sr = 48000.0;
    int maxBlock = 512, numCh = 2, latency = 0, currentProgram = 0;

    signalsmith::stretch::SignalsmithStretch<float> stretch;
    juce::AudioBuffer<float> wetBuf, dryDelayBuf;
    int dryWritePos = 0;

    std::array<PD::PointList, 2> audioPts;
    uint32_t seenVersion = 0;

    PD::RandGen rPitch { 11 }, rLo { 23 }, rHi { 37 }, rDly { 51 };
    double timeSec = 0.0, freePpq = 0.0;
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

    // Grit
    std::array<float, 2> gritHold { 0, 0 }, gritLp { 0, 0 };
    double gritPhase = 1.0;
    float compEnv = 0.0f, compGain = 1.0f;
    juce::Random noiseRng { 77 };
    std::vector<float> haas;
    int haasPos = 0;
    juce::SmoothedValue<float> gritMixSm, widenSm;

    // Grain
    std::vector<float> grainRing;
    int grainWrite = 0;
    double spawnCountdown = 0.0;
    std::array<PD::Grain, PD::maxGrains> grains {};
    juce::Random grainRng { 91 };
    juce::SmoothedValue<float> grainMixSm;

    juce::SmoothedValue<float> grainDMixSm;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> grainDly { 1 << 18 };
    double grainLag = 0.0;

    // 3.0
    PD::CellArray audioCells;
    uint32_t seenCells = 0, seenLfo = 0;
    std::vector<PD::LfoPoint> audioLfo;
    PD::FxSlot fxA, fxB;
    PD::MasterPolish polish;
    juce::AudioBuffer<float> chopBuf, chopDelayBuf;
    juce::SmoothedValue<float> fxGainSm, punchGainSm, dlyStageSm;
    juce::Random modRng { 5 };
    float humVal = 0.0f;

    // Master
    juce::SmoothedValue<float> masterMixSm, masterGainSm;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PitchDriftProcessor)
};
