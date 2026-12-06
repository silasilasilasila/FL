#pragma once
#include "PluginProcessor.h"

class ReverseReverbEditor : public juce::AudioProcessorEditor
{
public:
    explicit ReverseReverbEditor (ReverseReverbProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
    };

    void addKnob (Knob&, const juce::String& paramId, const juce::String& text);
    void updateEnablement();

    ReverseReverbProcessor& proc;
    Knob time, decay, damping, width, mix;
    juce::ToggleButton syncButton { "Tempo Sync" };
    juce::ComboBox divisionBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> syncAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> divAttach;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReverseReverbEditor)
};
