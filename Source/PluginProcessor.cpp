#include "PluginProcessor.h"

namespace
{
constexpr auto stateType = "BASS_ASCEND_STATE";

juce::AudioParameterFloat* floatParameter(const juce::String& id,
                                          const juce::String& name,
                                          float minimum,
                                          float maximum,
                                          float initial,
                                          float step = 0.01f)
{
    return new juce::AudioParameterFloat(
        juce::ParameterID { id, 1 },
        name,
        juce::NormalisableRange<float> { minimum, maximum, step },
        initial);
}
}

BassAscendAudioProcessor::BassAscendAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, stateType, createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout BassAscendAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("input", "Input", -24.0f, 24.0f, 0.0f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("output", "Output", -24.0f, 12.0f, 0.0f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("mix", "Mix", 0.0f, 1.0f, 1.0f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("lowDrive", "Low Drive", 0.0f, 1.0f, 0.15f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("midDrive", "Mid Drive", 0.0f, 1.0f, 0.15f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("highDrive", "High Drive", 0.0f, 1.0f, 0.10f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("splitLow", "Low Split", 60.0f, 500.0f, 150.0f, 1.0f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("splitHigh", "High Split", 600.0f, 8000.0f, 2500.0f, 1.0f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("asymmetry", "Clip Asymmetry", -1.0f, 1.0f, 0.0f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("tube", "Tube Harmonics", 0.0f, 1.0f, 0.0f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("sub", "Sub Enhance", 0.0f, 1.0f, 0.0f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("texture", "Texture", 0.0f, 1.0f, 0.0f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("transient", "Transient", -1.0f, 1.0f, 0.0f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("chorus", "Chorus", 0.0f, 1.0f, 0.0f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("phaser", "Phaser", 0.0f, 1.0f, 0.0f)));
    return layout;
}

bool BassAscendAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();
    return output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo();
}

void BassAscendAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    dryBuffer.setSize(getTotalNumOutputChannels(), samplesPerBlock);
    for (auto& channel : chorusDelay)
        channel.assign(static_cast<size_t>(std::ceil(sampleRate * 0.05)) + 4, 0.0f);
    chorusWritePosition = { 0, 0 };
    transientFast = { 0.0f, 0.0f };
    transientSlow = { 0.0f, 0.0f };
    phaserInputState = {};
    phaserOutputState = {};
    chorusPhase = 0.0f;
    phaserPhase = 0.0f;

    for (auto& channel : lowPassLow)
        for (auto& filter : channel)
            filter.reset();
    for (auto& channel : highPassLow)
        for (auto& filter : channel)
            filter.reset();
    for (auto& channel : lowPassHigh)
        for (auto& filter : channel)
            filter.reset();
    for (auto& channel : highPassHigh)
        for (auto& filter : channel)
            filter.reset();
    for (auto& filter : subLowPass)
        filter.reset();

    updateFilters(readParameter("splitLow"), readParameter("splitHigh"));
}

void BassAscendAudioProcessor::releaseResources()
{
}

float BassAscendAudioProcessor::readParameter(const char* parameterId) const
{
    return parameters.getRawParameterValue(parameterId)->load();
}

void BassAscendAudioProcessor::updateFilters(float splitLow, float splitHigh)
{
    splitLow = juce::jlimit(40.0f, static_cast<float>(currentSampleRate * 0.2), splitLow);
    splitHigh = juce::jlimit(splitLow + 20.0f,
                             static_cast<float>(currentSampleRate * 0.4),
                             splitHigh);

    for (int channel = 0; channel < 2; ++channel)
    {
        for (int stage = 0; stage < 2; ++stage)
        {
            lowPassLow[static_cast<size_t>(channel)][static_cast<size_t>(stage)].setLowPass(
                static_cast<float>(currentSampleRate), splitLow);
            highPassLow[static_cast<size_t>(channel)][static_cast<size_t>(stage)].setHighPass(
                static_cast<float>(currentSampleRate), splitLow);
            lowPassHigh[static_cast<size_t>(channel)][static_cast<size_t>(stage)].setLowPass(
                static_cast<float>(currentSampleRate), splitHigh);
            highPassHigh[static_cast<size_t>(channel)][static_cast<size_t>(stage)].setHighPass(
                static_cast<float>(currentSampleRate), splitHigh);
        }
    }
    for (auto& filter : subLowPass)
        filter.setLowPass(static_cast<float>(currentSampleRate), 90.0f);
}

float BassAscendAudioProcessor::saturate(float input, float drive, float asymmetry, float tube) const
{
    if (drive == 0.0f && asymmetry == 0.0f && tube == 0.0f)
        return input;

    const auto gain = 1.0f + drive * 20.0f;
    const auto bias = asymmetry * 0.8f + tube * 0.18f;
    const auto baseline = std::tanh(gain * bias);
    const auto positivePeak = std::tanh(gain * (1.0f + bias)) - baseline;
    const auto normaliser = juce::jmax(0.1f, positivePeak);
    return (std::tanh(gain * (input + bias)) - baseline) / normaliser;
}

void BassAscendAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                            juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;
    const auto numChannels = juce::jmin(buffer.getNumChannels(), 2);
    const auto numSamples = buffer.getNumSamples();
    if (numChannels == 0 || numSamples == 0)
        return;

    dryBuffer.setSize(buffer.getNumChannels(), numSamples, false, false, true);
    dryBuffer.makeCopyOf(buffer, true);

    const auto inputGain = juce::Decibels::decibelsToGain(readParameter("input"));
    const auto outputGain = juce::Decibels::decibelsToGain(readParameter("output"));
    const auto mix = readParameter("mix");
    const auto lowDrive = readParameter("lowDrive");
    const auto midDrive = readParameter("midDrive");
    const auto highDrive = readParameter("highDrive");
    const auto asymmetry = readParameter("asymmetry");
    const auto tube = readParameter("tube");
    const auto sub = readParameter("sub");
    const auto texture = readParameter("texture");
    const auto transient = readParameter("transient");
    const auto chorus = readParameter("chorus");
    const auto phaser = readParameter("phaser");
    constexpr auto chorusRate = 0.73f;
    const auto phaserRate = 0.12f;
    const auto splitLow = readParameter("splitLow");
    const auto splitHigh = readParameter("splitHigh");
    updateFilters(splitLow, splitHigh);

    const auto fastCoefficient = std::exp(-1.0f / (0.008f * static_cast<float>(currentSampleRate)));
    const auto slowCoefficient = std::exp(-1.0f / (0.08f * static_cast<float>(currentSampleRate)));
    const auto phaseIncrement = juce::MathConstants<float>::twoPi / static_cast<float>(currentSampleRate);
    const auto chorusPhaseStep = phaseIncrement * chorusRate;
    const auto phaserPhaseStep = phaseIncrement * phaserRate;
    const auto chorusWet = chorus;
    const auto phaserWet = phaser;
    const auto midFrequency = 400.0f + 1800.0f * (0.5f + 0.5f * std::sin(phaserPhase));

    for (int sampleIndex = 0; sampleIndex < numSamples; ++sampleIndex)
    {
        for (int channel = 0; channel < numChannels; ++channel)
        {
            const auto channelIndex = static_cast<size_t>(channel);
            const auto dry = dryBuffer.getSample(channel, sampleIndex);
            const auto input = dry * inputGain;

            auto low = input;
            auto mid = input;
            auto high = input;
            for (int stage = 0; stage < 2; ++stage)
            {
                low = lowPassLow[channelIndex][static_cast<size_t>(stage)].process(low);
                mid = highPassLow[channelIndex][static_cast<size_t>(stage)].process(mid);
                mid = lowPassHigh[channelIndex][static_cast<size_t>(stage)].process(mid);
                high = highPassHigh[channelIndex][static_cast<size_t>(stage)].process(high);
            }

            auto processed = saturate(low, lowDrive, asymmetry, tube)
                             + saturate(mid, midDrive, asymmetry, tube)
                             + saturate(high, highDrive, asymmetry, tube);

            auto subSignal = input;
            subSignal = subLowPass[channelIndex].process(subSignal);
            processed += subSignal * sub * 0.7f;

            auto& fast = transientFast[channelIndex];
            auto& slow = transientSlow[channelIndex];
            const auto magnitude = std::abs(input);
            fast = fastCoefficient * fast + (1.0f - fastCoefficient) * magnitude;
            slow = slowCoefficient * slow + (1.0f - slowCoefficient) * magnitude;
            const auto transientAmount = juce::jlimit(0.0f, 1.0f, (fast - slow) * 8.0f);
            processed *= 1.0f + transient * transientAmount;

            auto& randomState = noiseState[channelIndex];
            randomState ^= randomState << 13;
            randomState ^= randomState >> 17;
            randomState ^= randomState << 5;
            const auto noise = static_cast<float>(randomState) / 2147483648.0f - 1.0f;
            processed += noise * texture * 0.025f;

            auto& delay = chorusDelay[channelIndex];
            auto& writePosition = chorusWritePosition[channelIndex];
            const auto delaySamples = (0.0125f + 0.0075f * std::sin(chorusPhase))
                                      * static_cast<float>(currentSampleRate);
            const auto readPosition = static_cast<float>(writePosition) - delaySamples;
            const auto wrappedRead = readPosition < 0.0f
                                         ? readPosition + static_cast<float>(delay.size())
                                         : readPosition;
            const auto readIndex = static_cast<int>(wrappedRead) % static_cast<int>(delay.size());
            const auto nextIndex = (readIndex + 1) % static_cast<int>(delay.size());
            const auto fraction = wrappedRead - std::floor(wrappedRead);
            const auto delayed = delay[static_cast<size_t>(readIndex)] * (1.0f - fraction)
                                 + delay[static_cast<size_t>(nextIndex)] * fraction;
            delay[static_cast<size_t>(writePosition)] = processed + delayed * 0.1f;
            writePosition = (writePosition + 1) % static_cast<int>(delay.size());
            processed = processed * (1.0f - chorusWet * 0.5f) + delayed * chorusWet * 0.5f;

            auto phaserOutput = processed + phaserOutputState[channelIndex][3] * 0.15f * phaser;
            for (int stage = 0; stage < 4; ++stage)
            {
                const auto stageOffset = static_cast<float>(stage) * 0.73f;
                const auto frequency = juce::jlimit(100.0f,
                                                    static_cast<float>(currentSampleRate * 0.2),
                                                    midFrequency * (0.45f + stageOffset * 0.22f));
                const auto tangent = std::tan(juce::MathConstants<float>::pi * frequency
                                              / static_cast<float>(currentSampleRate));
                const auto coefficient = (tangent - 1.0f) / (tangent + 1.0f);
                const auto output = -coefficient * phaserOutput
                                    + phaserInputState[channelIndex][static_cast<size_t>(stage)]
                                    + coefficient * phaserOutputState[channelIndex][static_cast<size_t>(stage)];
                phaserInputState[channelIndex][static_cast<size_t>(stage)] = phaserOutput;
                phaserOutputState[channelIndex][static_cast<size_t>(stage)] = output;
                phaserOutput = output;
            }
            processed = processed * (1.0f - phaserWet * 0.5f) + phaserOutput * phaserWet * 0.5f;

            buffer.setSample(channel, sampleIndex,
                             (dry * (1.0f - mix) + processed * mix) * outputGain);
        }

        chorusPhase += chorusPhaseStep;
        phaserPhase += phaserPhaseStep;
        if (chorusPhase >= juce::MathConstants<float>::twoPi)
            chorusPhase -= juce::MathConstants<float>::twoPi;
        if (phaserPhase >= juce::MathConstants<float>::twoPi)
            phaserPhase -= juce::MathConstants<float>::twoPi;
    }
}

void BassAscendAudioProcessor::Biquad::setLowPass(float sampleRate, float frequency)
{
    const auto omega = juce::MathConstants<float>::twoPi * frequency / sampleRate;
    const auto cosine = std::cos(omega);
    const auto alpha = std::sin(omega) * 0.70710678f;
    const auto a0 = 1.0f + alpha;
    b0 = (1.0f - cosine) * 0.5f / a0;
    b1 = (1.0f - cosine) / a0;
    b2 = b0;
    a1 = -2.0f * cosine / a0;
    a2 = (1.0f - alpha) / a0;
}

void BassAscendAudioProcessor::Biquad::setHighPass(float sampleRate, float frequency)
{
    const auto omega = juce::MathConstants<float>::twoPi * frequency / sampleRate;
    const auto cosine = std::cos(omega);
    const auto alpha = std::sin(omega) * 0.70710678f;
    const auto a0 = 1.0f + alpha;
    b0 = (1.0f + cosine) * 0.5f / a0;
    b1 = -(1.0f + cosine) / a0;
    b2 = b0;
    a1 = -2.0f * cosine / a0;
    a2 = (1.0f - alpha) / a0;
}

float BassAscendAudioProcessor::Biquad::process(float input)
{
    const auto output = b0 * input + z1;
    z1 = b1 * input - a1 * output + z2;
    z2 = b2 * input - a2 * output;
    return output;
}

juce::AudioProcessorEditor* BassAscendAudioProcessor::createEditor()
{
    return new juce::GenericAudioProcessorEditor(*this);
}

void BassAscendAudioProcessor::getStateInformation(juce::MemoryBlock& destinationData)
{
    const auto state = parameters.copyState();
    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, destinationData);
}

void BassAscendAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
        if (xml->hasTagName(parameters.state.getType()))
            parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BassAscendAudioProcessor();
}
