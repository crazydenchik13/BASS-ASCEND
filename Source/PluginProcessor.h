#pragma once

#include <JuceHeader.h>
#include <array>
#include <cstdint>
#include <vector>

class BassAscendAudioProcessor final : public juce::AudioProcessor
{
public:
    BassAscendAudioProcessor();
    ~BassAscendAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.2; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destinationData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState parameters;

private:
    struct Biquad
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f;
        float a1 = 0.0f, a2 = 0.0f;
        float z1 = 0.0f, z2 = 0.0f;

        void setLowPass(float sampleRate, float frequency);
        void setHighPass(float sampleRate, float frequency);
        float process(float input);
        void reset() { z1 = z2 = 0.0f; }
    };

    using FilterPair = std::array<Biquad, 2>;
    using StereoFilterPair = std::array<FilterPair, 2>;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    float saturate(float input, float drive, float asymmetry, float tube) const;
    float readParameter(const char* parameterId) const;
    void updateFilters(float splitLow, float splitHigh);

    double currentSampleRate = 44100.0;
    StereoFilterPair lowPassLow, highPassLow, lowPassHigh, highPassHigh;
    FilterPair subLowPass;
    std::array<std::vector<float>, 2> chorusDelay;
    std::array<int, 2> chorusWritePosition { 0, 0 };
    std::array<float, 2> transientFast { 0.0f, 0.0f };
    std::array<float, 2> transientSlow { 0.0f, 0.0f };
    std::array<std::array<float, 4>, 2> phaserInputState {};
    std::array<std::array<float, 4>, 2> phaserOutputState {};
    std::array<std::uint32_t, 2> noiseState { 0x1234567u, 0x7654321u };
    float chorusPhase = 0.0f;
    float phaserPhase = 0.0f;
    juce::AudioBuffer<float> dryBuffer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BassAscendAudioProcessor)
};
