#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "ReverseReverbEngine.h"

class ReverseReverbProcessor : public juce::AudioProcessor
{
public:
    ReverseReverbProcessor();
    ~ReverseReverbProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Reverse Reverb"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    rr::ReverseReverbEngine engine;
    double sampleRateHz = 44100.0;
    static constexpr double maxWindowSeconds = 4.0;

    std::atomic<float>* pTime = nullptr; std::atomic<float>* pSync = nullptr;
    std::atomic<float>* pDiv = nullptr;  std::atomic<float>* pDecay = nullptr;
    std::atomic<float>* pDamp = nullptr; std::atomic<float>* pWidth = nullptr;
    std::atomic<float>* pMix = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReverseReverbProcessor)
};
