#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace
{
    constexpr float maxPredelayMs = 250.0f;

    std::unique_ptr<juce::AudioParameterFloat> makeFloat(const char* id, const char* name,
                                                         float lo, float hi, float def,
                                                         juce::String suffix = {})
    {
        return std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{id, 1}, name,
            juce::NormalisableRange<float>(lo, hi, 0.001f), def, suffix);
    }
}

AfterroomAudioProcessor::AfterroomAudioProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "AFTERROOM_STATE", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout AfterroomAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout p;
    p.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"mode", 1}, "Mode",
        juce::StringArray{"REVERB", "RE-MIC"}, 0));
    p.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"space", 1}, "Space",
        juce::StringArray{"Tight Room", "Live Room", "Wood Room", "Large Studio"}, 1));
    p.add(makeFloat("size", "Room Size", 0.1f, 1.0f, 0.55f));
    p.add(makeFloat("decay", "Decay", 0.2f, 6.0f, 1.8f, " s"));
    p.add(makeFloat("predelay", "Pre-Delay", 0.0f, maxPredelayMs, 18.0f, " ms"));
    p.add(makeFloat("damping", "Damping", 0.0f, 1.0f, 0.42f));
    p.add(makeFloat("diffusion", "Diffusion", 0.0f, 1.0f, 0.72f));
    p.add(makeFloat("distance", "Distance", 0.0f, 1.0f, 0.45f));
    p.add(makeFloat("close", "Close", 0.0f, 1.0f, 0.85f));
    p.add(makeFloat("mid", "Mid", 0.0f, 1.0f, 0.55f));
    p.add(makeFloat("far", "Far", 0.0f, 1.0f, 0.35f));
    p.add(makeFloat("chamber", "Chamber", 0.0f, 1.0f, 0.18f));
    p.add(makeFloat("chamberdecay", "Chamber Decay", 0.3f, 5.0f, 2.2f, " s"));
    p.add(makeFloat("width", "Width", 0.0f, 1.0f, 0.85f));
    p.add(makeFloat("low", "Low", -12.0f, 12.0f, 0.0f, " dB"));
    p.add(makeFloat("midEq", "Mid EQ", -12.0f, 12.0f, 0.0f, " dB"));
    p.add(makeFloat("high", "High", -12.0f, 12.0f, 0.0f, " dB"));
    p.add(makeFloat("comp", "Compression", 0.0f, 1.0f, 0.12f));
    p.add(makeFloat("mix", "Mix", 0.0f, 1.0f, 0.25f));
    p.add(makeFloat("input", "Input", -18.0f, 18.0f, 0.0f, " dB"));
    p.add(makeFloat("output", "Output", -18.0f, 18.0f, 0.0f, " dB"));
    return p;
}

bool AfterroomAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void AfterroomAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    const juce::dsp::ProcessSpec stereo { sampleRate, (juce::uint32) samplesPerBlock, 2 };
    const juce::dsp::ProcessSpec mono   { sampleRate, (juce::uint32) samplesPerBlock, 1 };

    roomVerb.prepare(stereo);
    chamberVerb.prepare(stereo);
    roomVerb.reset();
    chamberVerb.reset();

    predelay.setMaximumDelayInSamples((int) std::ceil(maxPredelayMs * 0.001 * sampleRate) + 4);
    predelay.prepare(stereo);
    predelay.reset();

    for (int c = 0; c < 2; ++c)
    {
        lowCut[c].prepare(mono);
        highCut[c].prepare(mono);
        lowCut[c].setType(juce::dsp::StateVariableTPTFilterType::highpass);
        highCut[c].setType(juce::dsp::StateVariableTPTFilterType::lowpass);
        lowCut[c].setCutoffFrequency(35.0f);
        highCut[c].setCutoffFrequency(18000.0f);
        lowCut[c].reset();
        highCut[c].reset();

        eqLow[c].prepare(mono);
        eqMid[c].prepare(mono);
        eqHigh[c].prepare(mono);
        eqLow[c].reset();
        eqMid[c].reset();
        eqHigh[c].reset();
    }

    compressor.prepare(stereo);
    compressor.setAttack(18.0f);
    compressor.setRelease(140.0f);
    compressor.reset();

    dryBuffer.setSize(2, samplesPerBlock);
    chamberBuffer.setSize(2, samplesPerBlock);

    lastLowDb = lastMidDb = lastHighDb = -1000.0f;  // fuerza el cálculo inicial de EQ
    updateEq(0.0f, 0.0f, 0.0f);
}

void AfterroomAudioProcessor::releaseResources() {}

// EQ de 3 bandas real (shelf de graves, campana de medios, shelf de agudos).
// Los coeficientes solo se recalculan cuando cambian los knobs.
void AfterroomAudioProcessor::updateEq(float lowDb, float midDb, float highDb)
{
    if (lowDb == lastLowDb && midDb == lastMidDb && highDb == lastHighDb)
        return;

    lastLowDb = lowDb;
    lastMidDb = midDb;
    lastHighDb = highDb;

    const auto lowC  = Coefs::makeLowShelf (sr, 200.0f,  0.707f, juce::Decibels::decibelsToGain(lowDb));
    const auto midC  = Coefs::makePeakFilter(sr, 1200.0f, 0.8f,  juce::Decibels::decibelsToGain(midDb));
    const auto highC = Coefs::makeHighShelf(sr, 6000.0f, 0.707f, juce::Decibels::decibelsToGain(highDb));

    for (int c = 0; c < 2; ++c)
    {
        eqLow[c].setCoefficients(lowC);
        eqMid[c].setCoefficients(midC);
        eqHigh[c].setCoefficients(highC);
    }
}

void AfterroomAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int n = buffer.getNumSamples();
    if (n <= 0 || buffer.getNumChannels() < 2)
        return;

    const auto get = [this](const char* id) { return parameters.getRawParameterValue(id)->load(); };

    const bool remic       = (int) get("mode") == 1;
    const int  space       = juce::jlimit(0, 3, (int) get("space"));
    const float size       = get("size");
    const float decay      = get("decay");
    const float damping    = get("damping");
    const float diffusion  = get("diffusion");
    const float predelayMs = get("predelay");
    const float distance   = get("distance");
    const float close      = get("close");
    const float mid        = get("mid");
    const float far        = get("far");
    const float chamber    = get("chamber");
    const float chamberDec = get("chamberdecay");
    const float width      = get("width");
    const float mix        = get("mix");
    const float comp       = get("comp");
    const float inputGain  = juce::Decibels::decibelsToGain(get("input"));
    const float outputGain = juce::Decibels::decibelsToGain(get("output"));

    dryBuffer.setSize(2, n, false, false, true);
    chamberBuffer.setSize(2, n, false, false, true);

    // Entrada con ganancia; el dry y el wet parten de la misma señal.
    buffer.applyGain(inputGain);
    dryBuffer.copyFrom(0, 0, buffer, 0, 0, n);
    dryBuffer.copyFrom(1, 0, buffer, 1, 0, n);

    // Parámetros de reverb
    const float decayNorm = juce::jmap(decay, 0.2f, 6.0f, 0.1f, 1.0f);
    roomParams.roomSize   = juce::jlimit(0.1f, 1.0f, 0.5f * size + 0.5f * decayNorm);
    roomParams.damping    = juce::jlimit(0.0f, 1.0f, damping);
    roomParams.wetLevel   = 0.34f + 0.25f * diffusion;
    roomParams.dryLevel   = 0.0f;
    roomParams.width      = width;
    roomParams.freezeMode = 0.0f;
    roomVerb.setParameters(roomParams);

    const float chamberNorm = juce::jmap(chamberDec, 0.3f, 5.0f, 0.0f, 1.0f);
    chamberParams.roomSize   = juce::jlimit(0.1f, 1.0f, 0.3f + 0.7f * chamberNorm);
    chamberParams.damping    = 0.35f;
    chamberParams.wetLevel   = 0.32f;
    chamberParams.dryLevel   = 0.0f;
    chamberParams.width      = width;
    chamberParams.freezeMode = 0.0f;
    chamberVerb.setParameters(chamberParams);

    // Predelay real (solo en la ruta húmeda)
    const float predelaySamples = juce::jlimit(1.0f,
                                               maxPredelayMs * 0.001f * (float) sr,
                                               predelayMs * 0.001f * (float) sr);
    predelay.setDelay(predelaySamples);

    // Mezcla de micrófonos / sala
    const float roomBlend = juce::jlimit(0.0f, 1.0f,
        (close * 0.22f + mid * 0.38f + far * 0.52f) * (0.45f + distance * 0.8f));
    const float spaceScale[] = { 0.62f, 1.0f, 0.82f, 1.18f };
    const float wetAmount    = juce::jlimit(0.0f, 1.0f, roomBlend * spaceScale[space]);
    const float chamberGain  = chamber * 0.45f;
    const float roomGain     = wetAmount * (1.0f - chamberGain);

    // Filtros de entrada + predelay sobre la señal húmeda
    for (int c = 0; c < 2; ++c)
    {
        auto* x = buffer.getWritePointer(c);
        for (int i = 0; i < n; ++i)
        {
            float s = highCut[c].processSample(0, lowCut[c].processSample(0, x[i]));
            predelay.pushSample(c, s);
            x[i] = predelay.popSample(c);
        }
    }

    const bool useChamber = chamber > 0.0001f;
    if (useChamber)
    {
        chamberBuffer.copyFrom(0, 0, buffer, 0, 0, n);
        chamberBuffer.copyFrom(1, 0, buffer, 1, 0, n);
    }

    // Sala principal y cámara secundaria en paralelo
    juce::dsp::AudioBlock<float> block(buffer);
    juce::dsp::ProcessContextReplacing<float> roomCtx(block);
    roomVerb.process(roomCtx);

    if (useChamber)
    {
        juce::dsp::AudioBlock<float> chamberBlock(chamberBuffer);
        juce::dsp::ProcessContextReplacing<float> chamberCtx(chamberBlock);
        chamberVerb.process(chamberCtx);

        chamberBuffer.applyGain(chamberGain);
    }

    buffer.applyGain(roomGain);
    if (useChamber)
    {
        buffer.addFrom(0, 0, chamberBuffer, 0, 0, n);
        buffer.addFrom(1, 0, chamberBuffer, 1, 0, n);
    }

    // Mix: RE-MIC usa solo la señal procesada; REVERB mezcla con el dry
    for (int c = 0; c < 2; ++c)
    {
        auto* w = buffer.getWritePointer(c);
        const auto* d = dryBuffer.getReadPointer(c);
        for (int i = 0; i < n; ++i)
            w[i] = remic ? w[i] : d[i] * (1.0f - mix) + w[i] * mix;
    }

    // Compresor
    if (comp > 0.001f)
    {
        compressor.setThreshold(-18.0f + comp * 8.0f);
        compressor.setRatio(1.5f + comp * 3.5f);
        juce::dsp::ProcessContextReplacing<float> compCtx(block);
        compressor.process(compCtx);
    }

    // EQ de 3 bandas
    updateEq(get("low"), get("midEq"), get("high"));
    for (int c = 0; c < 2; ++c)
    {
        auto* x = buffer.getWritePointer(c);
        for (int i = 0; i < n; ++i)
            x[i] = eqHigh[c].processSample(eqMid[c].processSample(eqLow[c].processSample(x[i])));
    }

    buffer.applyGain(outputGain);
}

juce::AudioProcessorEditor* AfterroomAudioProcessor::createEditor()
{
    return new AfterroomAudioProcessorEditor(*this);
}

void AfterroomAudioProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, dest);
}

void AfterroomAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AfterroomAudioProcessor();
}
