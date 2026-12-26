#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <atomic>

//==============================================================================
// 오디오 스레드 -> UI 스레드로 샘플을 넘기는 락프리 FIFO
// (오디오 스레드에서는 메모리 할당/락을 하지 않음)
class ScopeFifo
{
public:
    static constexpr int capacity = 1 << 16;

    int push (const float* data, int num) noexcept
    {
        int start1, size1, start2, size2;
        fifo.prepareToWrite (num, start1, size1, start2, size2);
        if (size1 > 0) std::copy (data, data + size1, buffer.begin() + start1);
        if (size2 > 0) std::copy (data + size1, data + size1 + size2, buffer.begin() + start2);
        fifo.finishedWrite (size1 + size2); // 가득 차면 남는 샘플은 버림 (UI가 닫혀 있을 때)
        return size1 + size2;
    }

    int pull (float* dest, int maxNum) noexcept
    {
        int start1, size1, start2, size2;
        fifo.prepareToRead (maxNum, start1, size1, start2, size2);
        if (size1 > 0) std::copy (buffer.begin() + start1, buffer.begin() + start1 + size1, dest);
        if (size2 > 0) std::copy (buffer.begin() + start2, buffer.begin() + start2 + size2, dest + size1);
        fifo.finishedRead (size1 + size2);
        return size1 + size2;
    }

private:
    juce::AbstractFifo fifo { capacity };
    std::array<float, capacity> buffer {};
};

//==============================================================================
// MIDI 노트를 UI로 넘기는 락프리 FIFO (Lanegraph 피아노롤용)
struct NoteEvent { double ppq = 0, sec = 0; int note = 0, vel = 0; bool on = false; bool hasPpq = false; };

class NoteFifo
{
public:
    static constexpr int capacity = 2048;
    void push (const NoteEvent& e) noexcept
    {
        int s1, n1, s2, n2;
        fifo.prepareToWrite (1, s1, n1, s2, n2);
        if (n1 > 0) data[(size_t) s1] = e;
        else if (n2 > 0) data[(size_t) s2] = e;
        fifo.finishedWrite (n1 + n2);
    }
    bool pop (NoteEvent& e) noexcept
    {
        int s1, n1, s2, n2;
        fifo.prepareToRead (1, s1, n1, s2, n2);
        if (n1 + n2 == 0) return false;
        e = data[(size_t) (n1 > 0 ? s1 : s2)];
        fifo.finishedRead (n1 + n2);
        return true;
    }
private:
    juce::AbstractFifo fifo { capacity };
    std::array<NoteEvent, capacity> data {};
};

//==============================================================================
class WaveScopeProcessor : public juce::AudioProcessor
{
public:
    WaveScopeProcessor();
    ~WaveScopeProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    double getCurrentSampleRate() const noexcept { return currentSampleRate.load(); }

    // 왼쪽/오른쪽 채널을 따로 보냄 (스테레오, 벡터스코프 표시용)
    ScopeFifo scopeFifoL, scopeFifoR;
    NoteFifo noteFifo;

    // 화면 설정 (프로젝트에 저장됨)
    struct ViewState
    {
        std::atomic<int>   theme { 0 }, style { 0 }, thickness { 2 }, sync { 0 };
        std::atomic<int>   width { 860 }, height { 480 };
        std::atomic<bool>  trigger { true }, trail { false };
        std::atomic<float> timeMs { 20.0f }, zoom { 1.0f };
        // Lanegraph 화면
        std::atomic<int>   mode { 0 }, palette { 0 }, laneW { 560 }, laneH { 694 };
    } view;

    // 호스트 재생 정보 (BPM, 위치) — 블록 끝 시점 기준
    struct Transport
    {
        std::atomic<double>  bpm { 0.0 }, ppqEnd { 0.0 }, secEnd { 0.0 };
        std::atomic<bool>    playing { false }, hasPpq { false }, hasTime { false };
        std::atomic<int>     sigNum { 4 }, sigDen { 4 }, numChannels { 2 };
        std::atomic<int64_t> pushed { 0 };   // FIFO에 실제로 들어간 샘플 수
    } transport;

private:
    std::atomic<double> currentSampleRate { 48000.0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WaveScopeProcessor)
};
