#include "PluginProcessor.h"
#include "PluginEditor.h"

AutoKeyAudioProcessor::AutoKeyAudioProcessor()
    : AudioProcessor (BusesProperties()
          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)) {}

void AutoKeyAudioProcessor::prepareToPlay (double sr, int)
{
    sampleRate = sr;
    resetAnalysis();
}

void AutoKeyAudioProcessor::resetAnalysis()
{
    const juce::ScopedLock sl (lock);
    chroma.fill (0.0);
    fifoIndex = 0;
}

void AutoKeyAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    const int numCh = buffer.getNumChannels();

    for (int i = 0; i < numSamples; ++i)
    {
        float mono = 0.0f;
        for (int ch = 0; ch < numCh; ++ch)
            mono += buffer.getReadPointer (ch)[i];
        mono /= (float) juce::jmax (1, numCh);

        fifo[(size_t) fifoIndex++] = mono;

        if (fifoIndex == fftSize)
        {
            analyseFrame();
            std::copy (fifo.begin() + fftSize / 2, fifo.end(), fifo.begin());
            fifoIndex = fftSize / 2;
        }
    }
}

void AutoKeyAudioProcessor::analyseFrame()
{
    std::fill (fftData.begin(), fftData.end(), 0.0f);
    std::copy (fifo.begin(), fifo.end(), fftData.begin());
    window.multiplyWithWindowingTable (fftData.data(), (size_t) fftSize);
    fft.performFrequencyOnlyForwardTransform (fftData.data());

    std::array<double, 12> frame {};
    const double binHz = sampleRate / fftSize;
    const int lo = (int) (65.0 / binHz);
    const int hi = (int) (2000.0 / binHz);

    for (int bin = lo; bin < hi; ++bin)
    {
        const double freq = bin * binHz;
        const double midi = 69.0 + 12.0 * std::log2 (freq / 440.0);
        const int pc = ((int) std::lround (midi) % 12 + 12) % 12;
        const double mag = fftData[(size_t) bin];
        frame[(size_t) pc] += mag * mag;
    }

    const juce::ScopedLock sl (lock);
    for (int i = 0; i < 12; ++i)
        chroma[(size_t) i] += frame[(size_t) i];
}

juce::String AutoKeyAudioProcessor::findKey (const std::array<double, 12>& c)
{
    static const double major[12] = { 6.35,2.23,3.48,2.33,4.38,4.09,2.52,5.19,2.39,3.66,2.29,2.88 };
    static const double minor[12] = { 6.33,2.68,3.52,5.38,2.60,3.53,2.54,4.75,3.98,2.69,3.34,3.17 };
    static const char* names[12] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };

    auto corr = [] (const double* a, const double* b)
    {
        double ma = 0, mb = 0;
        for (int i = 0; i < 12; ++i) { ma += a[i]; mb += b[i]; }
        ma /= 12; mb /= 12;
        double num = 0, da = 0, db = 0;
        for (int i = 0; i < 12; ++i)
        {
            num += (a[i]-ma) * (b[i]-mb);
            da  += (a[i]-ma) * (a[i]-ma);
            db  += (b[i]-mb) * (b[i]-mb);
        }
        return num / std::sqrt (da * db + 1e-12);
    };

    double best = -2.0;
    juce::String result = "...";

    for (int tonic = 0; tonic < 12; ++tonic)
    {
        double rotated[12];
        for (int i = 0; i < 12; ++i)
            rotated[i] = c[(size_t) ((i + tonic) % 12)];

        const double cm = corr (rotated, major);
        const double cn = corr (rotated, minor);

        if (cm > best) { best = cm; result = juce::String (names[tonic]) + " major"; }
        if (cn > best) { best = cn; result = juce::String (names[tonic]) + " minor"; }
    }
    return result;
}

juce::String AutoKeyAudioProcessor::getDetectedKey() const
{
    const juce::ScopedLock sl (lock);
    double total = 0;
    for (auto v : chroma) total += v;
    if (total < 1e-6) return "Listening...";
    return findKey (chroma);
}

juce::AudioProcessorEditor* AutoKeyAudioProcessor::createEditor()
{
    return new AutoKeyAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AutoKeyAudioProcessor();
}
