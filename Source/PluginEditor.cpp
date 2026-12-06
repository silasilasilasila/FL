#include "PluginEditor.h"

ReverseReverbEditor::ReverseReverbEditor (ReverseReverbProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    addKnob (time,    "time",    "TIME");
    addKnob (decay,   "decay",   "DECAY");
    addKnob (damping, "damping", "DAMPING");
    addKnob (width,   "width",   "WIDTH");
    addKnob (mix,     "mix",     "MIX");
    time.slider.setTextValueSuffix (" ms");
    mix.slider.setNumDecimalPlacesToDisplay (2);

    divisionBox.addItemList (proc.apvts.getParameter ("division")->getAllValueStrings(), 1);
    addAndMakeVisible (divisionBox);
    divAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "division", divisionBox);

    addAndMakeVisible (syncButton);
    syncAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "sync", syncButton);
    syncButton.onClick = [this] { updateEnablement(); };
    updateEnablement();

    setSize (560, 300);
}

void ReverseReverbEditor::addKnob (Knob& k, const juce::String& id, const juce::String& text)
{
    const auto accent = juce::Colour (0xffff7a2f);
    k.slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    k.slider.setColour (juce::Slider::thumbColourId, juce::Colours::white);
    k.slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
    k.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 20);
    k.label.setText (text, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    k.label.setFont (juce::FontOptions (13.f, juce::Font::bold));
    addAndMakeVisible (k.slider);
    addAndMakeVisible (k.label);
    k.attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k.slider);
}

void ReverseReverbEditor::updateEnablement()
{
    const bool sync = syncButton.getToggleState();
    time.slider.setEnabled (! sync);
    time.slider.setAlpha (sync ? 0.4f : 1.f);
    divisionBox.setEnabled (sync);
}

void ReverseReverbEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff17181c));
    g.setColour (juce::Colour (0xffff7a2f));
    g.setFont (juce::FontOptions (24.f, juce::Font::bold));
    g.drawText ("REVERSE REVERB", 20, 12, 300, 32, juce::Justification::left);
    g.setColour (juce::Colours::grey);
    g.setFont (juce::FontOptions (12.f));
    g.drawText ("swells into the sound  |  latency = Time", 20, 40, 400, 16, juce::Justification::left);
}

void ReverseReverbEditor::resized()
{
    auto area = getLocalBounds().reduced (20);
    area.removeFromTop (50);
    auto top = area.removeFromTop (30);
    syncButton.setBounds (top.removeFromLeft (130));
    divisionBox.setBounds (top.removeFromLeft (140).reduced (0, 2));

    area.removeFromTop (10);
    const int w = area.getWidth() / 5;
    for (auto* k : { &time, &decay, &damping, &width, &mix })
    {
        auto col = area.removeFromLeft (w);
        k->label.setBounds (col.removeFromTop (20));
        k->slider.setBounds (col.reduced (4));
    }
}
