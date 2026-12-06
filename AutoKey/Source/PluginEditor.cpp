#include "PluginEditor.h"

AutoKeyAudioProcessorEditor::AutoKeyAudioProcessorEditor (AutoKeyAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    keyLabel.setFont (juce::Font (juce::FontOptions (40.0f, juce::Font::bold)));
    keyLabel.setJustificationType (juce::Justification::centred);
    keyLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible (keyLabel);

    resetButton.onClick = [this] { proc.resetAnalysis(); };
    addAndMakeVisible (resetButton);

    setSize (320, 160);
    startTimerHz (4);
}

void AutoKeyAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1e1e24));
}

void AutoKeyAudioProcessorEditor::resized()
{
    keyLabel.setBounds (10, 20, getWidth() - 20, 70);
    resetButton.setBounds (getWidth() / 2 - 40, 110, 80, 28);
}
