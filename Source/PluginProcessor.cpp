#include "PluginProcessor.h"
#include "PluginEditor.h"

WaveScopeProcessor::WaveScopeProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

void WaveScopeProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate.store (sampleRate);
}

bool WaveScopeProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;

    return layouts.getMainInputChannelSet() == out; // 입력 = 출력 채널 구성
}

void WaveScopeProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    for (int ch = numIn; ch < numOut; ++ch)
        buffer.clear (ch, 0, numSamples);

    if (numIn == 0)
        return;

    // 오디오는 그대로 통과시키고, 모노 합산 신호만 스코프로 보냄
    constexpr int chunk = 256;
    float mono[chunk];

    for (int pos = 0; pos < numSamples; pos += chunk)
    {
        const int len = std::min (chunk, numSamples - pos);
        const float* left = buffer.getReadPointer (0, pos);

        if (numIn == 1)
        {
            scopeFifo.push (left, len);
            continue;
        }

        const float* right = buffer.getReadPointer (1, pos);
        for (int i = 0; i < len; ++i)
            mono[i] = 0.5f * (left[i] + right[i]);

        scopeFifo.push (mono, len);
    }
}

juce::AudioProcessorEditor* WaveScopeProcessor::createEditor()
{
    return new WaveScopeEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new WaveScopeProcessor();
}
