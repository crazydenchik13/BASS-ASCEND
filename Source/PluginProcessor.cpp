#include "PluginProcessor.h"

#include <algorithm>
#include <cmath>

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
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("lowLevel", "Low Level", -24.0f, 12.0f, 0.0f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("midDrive", "Mid Drive", 0.0f, 1.0f, 0.15f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("midLevel", "Mid Level", -24.0f, 12.0f, 0.0f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("highDrive", "High Drive", 0.0f, 1.0f, 0.10f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("highLevel", "High Level", -24.0f, 12.0f, 0.0f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("splitLow", "Low Split", 60.0f, 500.0f, 150.0f, 1.0f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("splitHigh", "High Split", 600.0f, 8000.0f, 2500.0f, 1.0f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("asymmetry", "Clip Asymmetry", -1.0f, 1.0f, 0.0f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("tube", "Tube Harmonics", 0.0f, 1.0f, 0.0f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("harmonic2", "2nd Harmonic", 0.0f, 1.0f, 0.0f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("harmonic3", "3rd Harmonic", 0.0f, 1.0f, 0.0f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("sub", "Sub Enhance", 0.0f, 1.0f, 0.0f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("subDrive", "Sub Drive", 0.0f, 1.0f, 0.0f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("subTone", "Sub Tone", 30.0f, 180.0f, 90.0f, 1.0f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("texture", "Texture Level", -60.0f, 6.0f, -60.0f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("textureHP", "Texture High-Pass", 20.0f, 1000.0f, 20.0f, 1.0f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("textureLP", "Texture Low-Pass", 1000.0f, 20000.0f, 16000.0f, 1.0f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("texturePitch", "Texture Pitch", -24.0f, 24.0f, 0.0f, 0.1f)));
    juce::StringArray textureTypes { "White", "Pink" };
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "textureType", 1 }, "Texture Type", textureTypes, 0));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("transient", "Transient", -1.0f, 1.0f, 0.0f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("transientSampleLevel", "One-Shot Level", -60.0f, 6.0f, -12.0f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("transientAttack", "One-Shot Attack", 0.0f, 200.0f, 0.0f, 0.1f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("transientDecay", "One-Shot Decay", 1.0f, 2000.0f, 250.0f, 0.1f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("transientShift", "One-Shot Shift", -100.0f, 100.0f, 0.0f, 0.1f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("transientThreshold", "Trigger Threshold", -48.0f, 0.0f, -24.0f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("clipInput", "Clip Input", -24.0f, 24.0f, 0.0f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("clipAmount", "Clip Amount", 0.0f, 1.0f, 0.0f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("clipSoftness", "Clip Softness", 0.0f, 1.0f, 0.5f)));
    layout.add(std::unique_ptr<juce::RangedAudioParameter>(floatParameter("clipAsymmetry", "Clip Asymmetry", -1.0f, 1.0f, 0.0f)));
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
    transientCooldown = { 0, 0 };
    transientCursor = { -1.0f, -1.0f };
    transientShiftPending = { false, false };
    phaserInputState = {};
    phaserOutputState = {};
    chorusPhase = 0.0f;
    phaserPhase = 0.0f;
    loudnessEnergy = 0.0f;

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
    for (auto& channel : loudnessFilters)
        for (auto& filter : channel)
            filter.reset();

    updateFilters(readParameter("splitLow"), readParameter("splitHigh"), readParameter("subTone"));
    for (auto& channel : loudnessFilters)
    {
        channel[0].setHighPass(static_cast<float>(currentSampleRate), 60.0f);
        channel[1].setHighShelf(static_cast<float>(currentSampleRate), 1681.974f, 4.0f);
    }
}

void BassAscendAudioProcessor::releaseResources()
{
}

float BassAscendAudioProcessor::readParameter(const char* parameterId) const
{
    return parameters.getRawParameterValue(parameterId)->load();
}

void BassAscendAudioProcessor::updateFilters(float splitLow, float splitHigh, float subTone)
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
        filter.setLowPass(static_cast<float>(currentSampleRate), subTone);
}

float BassAscendAudioProcessor::saturate(float input, float drive, float asymmetry, float tube) const
{
    if (drive < 1.0e-6f && std::abs(asymmetry) < 1.0e-6f && tube < 1.0e-6f)
        return input;

    const auto gain = 1.0f + drive * 20.0f;
    const auto bias = asymmetry * 0.8f + tube * 0.18f;
    const auto baseline = std::tanh(gain * bias);
    const auto positivePeak = std::tanh(gain * (1.0f + bias)) - baseline;
    const auto normaliser = juce::jmax(0.1f, positivePeak);
    return (std::tanh(gain * (input + bias)) - baseline) / normaliser;
}

float BassAscendAudioProcessor::clip(float input,
                                     float inputDb,
                                     float amount,
                                     float softness,
                                     float asymmetry) const
{
    if (amount <= 0.0f)
        return input;

    const auto driven = input * juce::Decibels::decibelsToGain(inputDb);
    const auto positiveLimit = 1.0f - asymmetry * 0.45f;
    const auto negativeLimit = 1.0f + asymmetry * 0.45f;
    const auto hard = juce::jlimit(-negativeLimit, positiveLimit, driven);
    const auto bias = asymmetry * 0.35f;
    const auto normaliser = juce::jmax(0.1f, std::tanh(1.0f + bias) - std::tanh(bias));
    const auto soft = (std::tanh(driven + bias) - std::tanh(bias)) / normaliser;
    const auto clipped = hard * (1.0f - softness) + soft * softness;
    return input * (1.0f - amount) + clipped * amount;
}

void BassAscendAudioProcessor::setTransientSample(juce::AudioBuffer<float>&& sample,
                                                   double sampleRate,
                                                   const juce::String& name)
{
    if (auto previous = std::atomic_load(&transientSample))
        retiredTransientSamples.push_back(std::move(previous));
    retiredTransientSamples.erase(
        std::remove_if(retiredTransientSamples.begin(), retiredTransientSamples.end(),
                       [] (const auto& retired) { return retired.use_count() == 1; }),
        retiredTransientSamples.end());

    if (sample.getNumChannels() <= 0 || sample.getNumSamples() <= 0)
    {
        std::atomic_store(&transientSample,
                          std::shared_ptr<const TransientSound> {});
        transientSampleName.clear();
        return;
    }

    auto replacement = std::make_shared<TransientSound>();
    replacement->audio = std::move(sample);
    replacement->sampleRate = sampleRate;
    std::atomic_store(&transientSample,
                      std::shared_ptr<const TransientSound>(std::move(replacement)));
    transientSampleName = name;
}

juce::String BassAscendAudioProcessor::getTransientSampleName() const
{
    return transientSampleName;
}

void BassAscendAudioProcessor::copyWaveform(std::array<float, 512>& destination) const
{
    const auto writePosition = waveformWritePosition.load(std::memory_order_acquire);
    for (size_t i = 0; i < destination.size(); ++i)
    {
        const auto ringIndex = (writePosition - static_cast<int>(destination.size())
                                + static_cast<int>(i) + static_cast<int>(waveform.size()))
                               % static_cast<int>(waveform.size());
        destination[i] = waveform[static_cast<size_t>(ringIndex)].load(std::memory_order_relaxed);
    }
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
    const auto loadedSample = std::atomic_load(&transientSample);

    const auto inputGain = juce::Decibels::decibelsToGain(readParameter("input"));
    const auto outputGain = juce::Decibels::decibelsToGain(readParameter("output"));
    const auto mix = readParameter("mix");
    const auto lowDrive = readParameter("lowDrive");
    const auto lowLevel = juce::Decibels::decibelsToGain(readParameter("lowLevel"));
    const auto midDrive = readParameter("midDrive");
    const auto midLevel = juce::Decibels::decibelsToGain(readParameter("midLevel"));
    const auto highDrive = readParameter("highDrive");
    const auto highLevel = juce::Decibels::decibelsToGain(readParameter("highLevel"));
    const auto asymmetry = readParameter("asymmetry");
    const auto tube = readParameter("tube");
    const auto harmonic2 = readParameter("harmonic2");
    const auto harmonic3 = readParameter("harmonic3");
    const auto sub = readParameter("sub");
    const auto subDrive = readParameter("subDrive");
    const auto texture = readParameter("texture");
    const auto textureHighPass = readParameter("textureHP");
    const auto textureLowPass = readParameter("textureLP");
    const auto texturePitch = readParameter("texturePitch");
    const auto textureType = readParameter("textureType");
    const auto transient = readParameter("transient");
    const auto transientSampleLevel = juce::Decibels::decibelsToGain(readParameter("transientSampleLevel"));
    const auto transientAttack = readParameter("transientAttack") * 0.001f;
    const auto transientDecay = readParameter("transientDecay") * 0.001f;
    const auto transientShift = readParameter("transientShift") * 0.001f;
    const auto transientThreshold = juce::Decibels::decibelsToGain(readParameter("transientThreshold"));
    const auto clipInput = readParameter("clipInput");
    const auto clipAmount = readParameter("clipAmount");
    const auto clipSoftness = readParameter("clipSoftness");
    const auto clipAsymmetry = readParameter("clipAsymmetry");
    const auto chorus = readParameter("chorus");
    const auto phaser = readParameter("phaser");
    constexpr auto chorusRate = 0.73f;
    const auto phaserRate = 0.12f;
    const auto splitLow = readParameter("splitLow");
    const auto splitHigh = readParameter("splitHigh");
    updateFilters(splitLow, splitHigh, readParameter("subTone"));

    const auto fastCoefficient = std::exp(-1.0f / (0.008f * static_cast<float>(currentSampleRate)));
    const auto slowCoefficient = std::exp(-1.0f / (0.08f * static_cast<float>(currentSampleRate)));
    const auto phaseIncrement = juce::MathConstants<float>::twoPi / static_cast<float>(currentSampleRate);
    const auto chorusPhaseStep = phaseIncrement * chorusRate;
    const auto phaserPhaseStep = phaseIncrement * phaserRate;
    const auto chorusWet = chorus;
    const auto phaserWet = phaser;
    const auto midFrequency = 400.0f + 1800.0f * (0.5f + 0.5f * std::sin(phaserPhase));
    const auto texturePitchRatio = std::pow(2.0f, texturePitch / 12.0f);
    const auto textureLowCutoff = juce::jlimit(20.0f,
                                               static_cast<float>(currentSampleRate * 0.4),
                                               textureHighPass * texturePitchRatio);
    const auto textureHighCutoff = juce::jlimit(textureLowCutoff + 20.0f,
                                                static_cast<float>(currentSampleRate * 0.45),
                                                textureLowPass * texturePitchRatio);
    const auto textureLowCoefficient = 1.0f - std::exp(-juce::MathConstants<float>::twoPi
                                                       * textureLowCutoff
                                                       / static_cast<float>(currentSampleRate));
    const auto textureHighCoefficient = 1.0f - std::exp(-juce::MathConstants<float>::twoPi
                                                        * textureHighCutoff
                                                        / static_cast<float>(currentSampleRate));
    const auto shiftSamples = transientShift * static_cast<float>(currentSampleRate);
    const auto cooldownSamples = static_cast<int>(currentSampleRate * 0.08);
    float blockPeak = 0.0f;
    double blockEnergy = 0.0;
    double blockLoudnessEnergy = 0.0;
    int blockOutputSamples = 0;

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

            const auto bandTube = tube + harmonic2 * 0.6f;
            const auto saturateBand = [this, asymmetry, bandTube, harmonic3] (float band, float drive)
            {
                auto result = saturate(band, drive, asymmetry, bandTube);
                result += harmonic3 * 0.15f * (result - result * result * result);
                return result;
            };
            auto processed = saturateBand(low, lowDrive) * lowLevel
                             + saturateBand(mid, midDrive) * midLevel
                             + saturateBand(high, highDrive) * highLevel;

            auto subSignal = input;
            subSignal = subLowPass[channelIndex].process(subSignal);
            processed += saturate(subSignal, subDrive, asymmetry, tube) * sub * 0.7f;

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
            const auto whiteNoise = static_cast<float>(randomState) / 2147483648.0f - 1.0f;
            auto& pinkState = pinkNoiseState[channelIndex];
            pinkState += 0.035f * (whiteNoise - pinkState);
            const auto selectedNoise = textureType >= 0.5f ? pinkState * 3.8f : whiteNoise;
            auto& lowState = textureLowState[channelIndex];
            lowState += textureLowCoefficient * (selectedNoise - lowState);
            auto& highState = textureHighState[channelIndex];
            highState += textureHighCoefficient * (selectedNoise - highState);
            const auto equalisedNoise = highState - lowState;
            processed += equalisedNoise * juce::Decibels::decibelsToGain(texture);

            if (transientCooldown[channelIndex] > 0)
                --transientCooldown[channelIndex];

            if (loadedSample && transientCursor[channelIndex] < 0.0f
                && !transientShiftPending[channelIndex]
                && transientCooldown[channelIndex] == 0
                && magnitude >= transientThreshold
                && fast > slow * 1.65f)
            {
                if (shiftSamples >= 0.0f)
                {
                    transientShiftPending[channelIndex] = true;
                    pendingTransientShift[channelIndex] = shiftSamples;
                }
                else
                {
                    transientCursor[channelIndex] = juce::jmin(
                        static_cast<float>(loadedSample->audio.getNumSamples() - 1),
                        -shiftSamples * static_cast<float>(loadedSample->sampleRate
                                                          / currentSampleRate));
                }
                transientCooldown[channelIndex] = cooldownSamples;
            }

            if (transientShiftPending[channelIndex])
            {
                pendingTransientShift[channelIndex] -= 1.0f;
                if (pendingTransientShift[channelIndex] <= 0.0f)
                {
                    transientShiftPending[channelIndex] = false;
                    transientCursor[channelIndex] = 0.0f;
                }
            }

            if (loadedSample && transientCursor[channelIndex] >= 0.0f)
            {
                const auto samplePosition = transientCursor[channelIndex];
                const auto sampleReadIndex = static_cast<int>(samplePosition);
                if (sampleReadIndex >= loadedSample->audio.getNumSamples())
                {
                    transientCursor[channelIndex] = -1.0f;
                }
                else
                {
                    const auto sampleChannel = juce::jmin(channel, loadedSample->audio.getNumChannels() - 1);
                    const auto nextIndex = juce::jmin(sampleReadIndex + 1, loadedSample->audio.getNumSamples() - 1);
                    const auto fraction = samplePosition - static_cast<float>(sampleReadIndex);
                    const auto sampleValue = loadedSample->audio.getSample(sampleChannel, sampleReadIndex)
                                             * (1.0f - fraction)
                                             + loadedSample->audio.getSample(sampleChannel, nextIndex) * fraction;
                    const auto attackSamples = juce::jmax(
                        1.0f, transientAttack * static_cast<float>(loadedSample->sampleRate));
                    const auto decaySamples = juce::jmax(
                        1.0f, transientDecay * static_cast<float>(loadedSample->sampleRate));
                    const auto attackEnvelope = juce::jmin(1.0f, samplePosition / attackSamples);
                    const auto decayEnvelope = std::exp(-samplePosition / decaySamples);
                    processed += sampleValue * attackEnvelope * decayEnvelope * transientSampleLevel;
                    transientCursor[channelIndex] += static_cast<float>(loadedSample->sampleRate
                                                                         / currentSampleRate);
                }
            }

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
            processed = clip(processed, clipInput, clipAmount, clipSoftness, clipAsymmetry);

            const auto output = (dry * (1.0f - mix) + processed * mix) * outputGain;
            buffer.setSample(channel, sampleIndex, output);
            blockPeak = juce::jmax(blockPeak, std::abs(output));
            blockEnergy += static_cast<double>(output) * output;
            auto kWeightedOutput = loudnessFilters[channelIndex][0].process(output);
            kWeightedOutput = loudnessFilters[channelIndex][1].process(kWeightedOutput);
            blockLoudnessEnergy += static_cast<double>(kWeightedOutput) * kWeightedOutput;
            ++blockOutputSamples;
            if (channel == 0)
            {
                const auto waveformIndex = waveformWritePosition.load(std::memory_order_relaxed);
                waveform[static_cast<size_t>(waveformIndex)].store(output, std::memory_order_relaxed);
                waveformWritePosition.store((waveformIndex + 1) % static_cast<int>(waveform.size()),
                                            std::memory_order_release);
            }
        }

        chorusPhase += chorusPhaseStep;
        phaserPhase += phaserPhaseStep;
        if (chorusPhase >= juce::MathConstants<float>::twoPi)
            chorusPhase -= juce::MathConstants<float>::twoPi;
        if (phaserPhase >= juce::MathConstants<float>::twoPi)
            phaserPhase -= juce::MathConstants<float>::twoPi;
    }

    if (blockOutputSamples > 0)
    {
        const auto rms = static_cast<float>(std::sqrt(blockEnergy / blockOutputSamples));
        outputPeakDb.store(juce::Decibels::gainToDecibels(blockPeak, -100.0f), std::memory_order_relaxed);
        outputRmsDb.store(juce::Decibels::gainToDecibels(rms, -100.0f), std::memory_order_relaxed);
        const auto blockMeanSquare = static_cast<float>(blockLoudnessEnergy / blockOutputSamples);
        const auto smoothing = std::exp(-static_cast<float>(numSamples)
                                        / (static_cast<float>(currentSampleRate) * 3.0f));
        loudnessEnergy = smoothing * loudnessEnergy + (1.0f - smoothing) * blockMeanSquare;
        approximateLufs.store(loudnessEnergy > 1.0e-12f
                                  ? -0.691f + 10.0f * std::log10(loudnessEnergy)
                                  : -100.0f,
                              std::memory_order_relaxed);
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

void BassAscendAudioProcessor::Biquad::setHighShelf(float sampleRate,
                                                     float frequency,
                                                     float gainDb)
{
    const auto amplitude = std::pow(10.0f, gainDb / 40.0f);
    const auto omega = juce::MathConstants<float>::twoPi * frequency / sampleRate;
    const auto cosine = std::cos(omega);
    const auto sine = std::sin(omega);
    const auto alpha = sine * 0.5f * std::sqrt(2.0f);
    const auto beta = 2.0f * std::sqrt(amplitude) * alpha;
    const auto a0 = (amplitude + 1.0f) - (amplitude - 1.0f) * cosine + beta;

    b0 = amplitude * ((amplitude + 1.0f) + (amplitude - 1.0f) * cosine + beta) / a0;
    b1 = -2.0f * amplitude * ((amplitude - 1.0f) + (amplitude + 1.0f) * cosine) / a0;
    b2 = amplitude * ((amplitude + 1.0f) + (amplitude - 1.0f) * cosine - beta) / a0;
    a1 = 2.0f * ((amplitude - 1.0f) - (amplitude + 1.0f) * cosine) / a0;
    a2 = ((amplitude + 1.0f) - (amplitude - 1.0f) * cosine - beta) / a0;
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
