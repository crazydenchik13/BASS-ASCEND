#pragma once

#include <JuceHeader.h>
#include <array>
#include <cstdint>
#include <memory>
#include <vector>

class BassAscendAudioProcessor final : public juce::AudioProcessor
{
public:
    using juce::AudioProcessor::processBlock;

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

    void setTransientSample(juce::AudioBuffer<float>&& sample,
                            double sampleRate,
                            const juce::String& name);
    juce::String getTransientSampleName() const;
    void copyWaveform(std::array<float, 512>& destination) const;
    float getOutputPeakDb() const { return outputPeakDb.load(); }
    float getOutputRmsDb() const { return outputRmsDb.load(); }
    float getApproxLufs() const { return approximateLufs.load(); }

    juce::AudioProcessorValueTreeState parameters;

private:
    struct TransientSound
    {
        juce::AudioBuffer<float> audio;
        double sampleRate = 44100.0;
    };

    struct Biquad
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f;
        float a1 = 0.0f, a2 = 0.0f;
        float z1 = 0.0f, z2 = 0.0f;

        void setLowPass(float sampleRate, float frequency);
        void setHighPass(float sampleRate, float frequency);
        void setHighShelf(float sampleRate, float frequency, float gainDb);
        float process(float input);
        void reset() { z1 = z2 = 0.0f; }
    };

    using FilterPair = std::array<Biquad, 2>;
    using StereoFilterPair = std::array<FilterPair, 2>;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    float saturate(float input, float drive, float asymmetry, float tube) const;
    float clip(float input, float inputDb, float amount, float softness, float asymmetry) const;
    float readParameter(const char* parameterId) const;
    void updateFilters(float splitLow, float splitHigh, float subTone);

    double currentSampleRate = 44100.0;
    StereoFilterPair lowPassLow, highPassLow, lowPassHigh, highPassHigh;
    StereoFilterPair loudnessFilters;
    FilterPair subLowPass;
    std::array<std::vector<float>, 2> chorusDelay;
    std::array<int, 2> chorusWritePosition { 0, 0 };
    std::array<float, 2> transientFast { 0.0f, 0.0f };
    std::array<float, 2> transientSlow { 0.0f, 0.0f };
    std::array<float, 2> textureLowState {};
    std::array<float, 2> textureHighState {};
    std::array<int, 2> transientCooldown { 0, 0 };
    std::array<float, 2> transientCursor { -1.0f, -1.0f };
    std::array<float, 2> pendingTransientShift { 0.0f, 0.0f };
    std::array<bool, 2> transientShiftPending { false, false };
    std::array<std::array<float, 4>, 2> phaserInputState {};
    std::array<std::array<float, 4>, 2> phaserOutputState {};
    std::array<std::uint32_t, 2> noiseState { 0x1234567u, 0x7654321u };
    std::array<float, 2> pinkNoiseState {};
    float chorusPhase = 0.0f;
    float phaserPhase = 0.0f;
    juce::AudioBuffer<float> dryBuffer;
    mutable std::shared_ptr<const TransientSound> transientSample;
    std::vector<std::shared_ptr<const TransientSound>> retiredTransientSamples;
    juce::String transientSampleName;
    std::array<std::atomic<float>, 1024> waveform {};
    std::atomic<int> waveformWritePosition { 0 };
    std::atomic<float> outputPeakDb { -100.0f };
    std::atomic<float> outputRmsDb { -100.0f };
    std::atomic<float> approximateLufs { -100.0f };
    float loudnessEnergy = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BassAscendAudioProcessor)
};
