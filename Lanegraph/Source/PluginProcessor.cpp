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

void WaveScopeProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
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
    const double sr = std::max (1.0, currentSampleRate.load());
    auto& tp = transport;
    tp.numChannels.store (numIn);

    double blockPpq = 0.0, blockSec = 0.0, blockBpm = 120.0;
    bool blockHasPpq = false, blockPlaying = false;

    if (auto* ph = getPlayHead())
    {
        if (const auto pos = ph->getPosition())
        {
            blockBpm = pos->getBpm().orFallback (120.0);
            blockPlaying = pos->getIsPlaying();
            if (const auto q = pos->getPpqPosition()) { blockPpq = *q; blockHasPpq = true; }
            if (const auto s = pos->getTimeInSeconds()) blockSec = *s;
            const double bpm = pos->getBpm().orFallback (0.0);
            const double advance = (double) numSamples / sr;
            tp.bpm.store (bpm);
            tp.playing.store (pos->getIsPlaying());

            if (const auto ts = pos->getTimeSignature())
            {
                tp.sigNum.store (std::max (1, ts->numerator));
                tp.sigDen.store (std::max (1, ts->denominator));
            }
            if (const auto ppq = pos->getPpqPosition())
            {
                tp.ppqEnd.store (*ppq + (pos->getIsPlaying() ? advance * bpm / 60.0 : 0.0));
                tp.hasPpq.store (true);
            }
            if (const auto t = pos->getTimeInSeconds())
            {
                tp.secEnd.store (*t + (pos->getIsPlaying() ? advance : 0.0));
                tp.hasTime.store (true);
            }
        }
    }

    // MIDI 노트 → UI (오디오는 그대로, MIDI는 통과)
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        if (! m.isNoteOnOrOff()) continue;
        NoteEvent e;
        const double dt = (double) meta.samplePosition / sr;
        e.hasPpq = blockHasPpq && blockPlaying;
        e.ppq = blockPpq + dt * blockBpm / 60.0;
        e.sec = blockSec + dt;
        e.note = m.getNoteNumber();
        e.vel = m.getVelocity();
        e.on = m.isNoteOn();
        noteFifo.push (e);
    }

    const int written = scopeFifoL.push (left, numSamples);
    scopeFifoR.push (right, numSamples);
    tp.pushed.fetch_add (written);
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
    xml.setAttribute ("sync", view.sync.load());
    xml.setAttribute ("width", view.width.load());
    xml.setAttribute ("height", view.height.load());
    xml.setAttribute ("mode", view.mode.load());
    xml.setAttribute ("palette", view.palette.load());
    xml.setAttribute ("laneW", view.laneW.load());
    xml.setAttribute ("laneH", view.laneH.load());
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
        view.sync.store (juce::jlimit (0, 7, xml->getIntAttribute ("sync", 0)));
        view.width.store (juce::jlimit (700, 2400, xml->getIntAttribute ("width", 860)));
        view.height.store (juce::jlimit (380, 1400, xml->getIntAttribute ("height", 480)));
        view.mode.store (juce::jlimit (0, 1, xml->getIntAttribute ("mode", 0)));
        view.palette.store (juce::jmax (0, xml->getIntAttribute ("palette", 0)));
        view.laneW.store (juce::jlimit (360, 2400, xml->getIntAttribute ("laneW", 560)));
        view.laneH.store (juce::jlimit (300, 2480, xml->getIntAttribute ("laneH", 694)));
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
