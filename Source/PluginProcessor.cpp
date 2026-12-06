#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    const float divisionBeats[] = { 0.5f, 1.0f, 2.0f, 4.0f, 8.0f };   // 1/8, 1/4, 1/2, 1 bar, 2 bars
}

juce::AudioProcessorValueTreeState::ParameterLayout ReverseReverbProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "time", 1 }, "Time",
        NormalisableRange<float> (100.f, 3000.f, 1.f, 0.5f), 1000.f, AudioParameterFloatAttributes().withLabel ("ms")));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "sync", 1 }, "Tempo Sync", false));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "division", 1 }, "Division",
        StringArray { "1/8 note", "1/4 note", "1/2 note", "1 bar", "2 bars" }, 3));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "decay", 1 }, "Decay",
        NormalisableRange<float> (0.f, 1.f, 0.001f), 0.8f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "damping", 1 }, "Damping",
        NormalisableRange<float> (0.f, 1.f, 0.001f), 0.4f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "width", 1 }, "Width",
        NormalisableRange<float> (0.f, 1.f, 0.001f), 1.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Mix",
        NormalisableRange<float> (0.f, 1.f, 0.001f), 0.5f));
    return { p.begin(), p.end() };
}

ReverseReverbProcessor::ReverseReverbProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    pTime  = apvts.getRawParameterValue ("time");
    pSync  = apvts.getRawParameterValue ("sync");
    pDiv   = apvts.getRawParameterValue ("division");
    pDecay = apvts.getRawParameterValue ("decay");
    pDamp  = apvts.getRawParameterValue ("damping");
    pWidth = apvts.getRawParameterValue ("width");
    pMix   = apvts.getRawParameterValue ("mix");
}

bool ReverseReverbProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
        && l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void ReverseReverbProcessor::prepareToPlay (double sr, int)
{
    sampleRateHz = sr;
    engine.prepare (sr, maxWindowSeconds);
    setLatencySamples (engine.latencySamples());
}

void ReverseReverbProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();

    // Work out the grain length in samples (free time, or tempo-synced)
    double seconds = *pTime * 0.001;
    if (*pSync > 0.5f)
    {
        double bpm = 120.0;
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
                if (auto b = pos->getBpm())
                    if (*b > 20.0) bpm = *b;
        const int idx = juce::jlimit (0, 4, (int) std::lround (*pDiv));
        seconds = divisionBeats[idx] * 60.0 / bpm;
    }
    seconds = juce::jlimit (0.1, maxWindowSeconds, seconds);

    engine.setParams ((int) std::lround (seconds * sampleRateHz), *pDecay, *pDamp, *pWidth, *pMix);
    if (engine.latencySamples() != getLatencySamples())
        setLatencySamples (engine.latencySamples());

    if (buffer.getNumChannels() >= 2)
        engine.process (buffer.getWritePointer (0), buffer.getWritePointer (1), n);
}

juce::AudioProcessorEditor* ReverseReverbProcessor::createEditor() { return new ReverseReverbEditor (*this); }

void ReverseReverbProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void ReverseReverbProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType())) apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ReverseReverbProcessor(); }
