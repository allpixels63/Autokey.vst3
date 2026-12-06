#pragma once
#include <JuceHeader.h>

class AutoKeyAudioProcessor : public juce::AudioProcessor
{
public:
    AutoKeyAudioProcessor();
    ~AutoKeyAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "AutoKey"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}

    juce::String getDetectedKey() const;
    void resetAnalysis();

private:
    static constexpr int fftOrder = 14;
    static constexpr int fftSize  = 1 << fftOrder;

    juce::dsp::FFT fft { fftOrder };
    juce::dsp::WindowingFunction<float> window { (size_t) fftSize,
        juce::dsp::WindowingFunction<float>::hann };

    std::array<float, fftSize> fifo {};
    std::array<float, fftSize * 2> fftData {};
    int fifoIndex = 0;
    double sampleRate = 44100.0;

    std::array<double, 12> chroma {};
    mutable juce::CriticalSection lock;

    void analyseFrame();
    static juce::String findKey (const std::array<double, 12>& c);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AutoKeyAudioProcessor)
};
