#pragma once
#include "PluginProcessor.h"

class AutoKeyAudioProcessorEditor : public juce::AudioProcessorEditor,
                                    private juce::Timer
{
public:
    explicit AutoKeyAudioProcessorEditor (AutoKeyAudioProcessor&);
    ~AutoKeyAudioProcessorEditor() override { stopTimer(); }
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override
    {
        keyLabel.setText (proc.getDetectedKey(), juce::dontSendNotification);
    }

    AutoKeyAudioProcessor& proc;
    juce::Label keyLabel;
    juce::TextButton resetButton { "Reset" };
};
