#pragma once
#include <JuceHeader.h>

class AfterroomAudioProcessor : public juce::AudioProcessor
{
public:
    AfterroomAudioProcessor();
    ~AfterroomAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "AFTERROOM"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    using Filter = juce::dsp::IIR::Filter<float>;
    using Coefs  = juce::dsp::IIR::Coefficients<float>;
    using Delay  = juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear>;

    void updateEq(float lowDb, float midDb, float highDb);

    juce::dsp::Reverb roomVerb, chamberVerb;
    juce::dsp::Reverb::Parameters roomParams, chamberParams;

    juce::dsp::StateVariableTPTFilter<float> lowCut[2], highCut[2];
    Delay predelay;
    juce::dsp::Compressor<float> compressor;
    Filter eqLow[2], eqMid[2], eqHigh[2];

    float lastLowDb = -1000.0f, lastMidDb = -1000.0f, lastHighDb = -1000.0f;
    juce::AudioBuffer<float> dryBuffer, chamberBuffer;
    double sr = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AfterroomAudioProcessor)
};
