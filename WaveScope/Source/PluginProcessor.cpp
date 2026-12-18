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

    // 오디오는 그대로 통과시키고, 채널별 신호를 스코프로 보냄
    const float* left  = buffer.getReadPointer (0);
    const float* right = numIn > 1 ? buffer.getReadPointer (1) : left;
    scopeFifoL.push (left, numSamples);
    scopeFifoR.push (right, numSamples);
}

void WaveScopeProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    juce::XmlElement xml ("WaveScopeView");
    xml.setAttribute ("theme", view.theme.load());
    xml.setAttribute ("style", view.style.load());
    xml.setAttribute ("thickness", view.thickness.load());
    xml.setAttribute ("trigger", view.trigger.load());
    xml.setAttribute ("trail", view.trail.load());
    xml.setAttribute ("timeMs", (double) view.timeMs.load());
    xml.setAttribute ("zoom", (double) view.zoom.load());
    copyXmlToBinary (xml, dest);
}

void WaveScopeProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size); xml != nullptr && xml->hasTagName ("WaveScopeView"))
    {
        view.theme.store (xml->getIntAttribute ("theme", 0));
        view.style.store (xml->getIntAttribute ("style", 0));
        view.thickness.store (juce::jlimit (1, 5, xml->getIntAttribute ("thickness", 2)));
        view.trigger.store (xml->getBoolAttribute ("trigger", true));
        view.trail.store (xml->getBoolAttribute ("trail", false));
        view.timeMs.store ((float) juce::jlimit (1.0, 200.0, xml->getDoubleAttribute ("timeMs", 20.0)));
        view.zoom.store ((float) juce::jlimit (0.25, 16.0, xml->getDoubleAttribute ("zoom", 1.0)));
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
