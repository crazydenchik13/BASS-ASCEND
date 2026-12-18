#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

#include <array>
#include <memory>
#include <unordered_map>
#include <vector>

class BassAscendAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit BassAscendAudioProcessorEditor(BassAscendAudioProcessor&);
    ~BassAscendAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    class SliderControl;
    class Analyzer;
    class SampleDropTarget;

    void showPage(int page);
    void loadSample(const juce::File& file);
    void chooseSample();

    BassAscendAudioProcessor& audioProcessor;
    std::unique_ptr<Analyzer> analyzer;
    std::unique_ptr<SampleDropTarget> sampleDropTarget;
    std::array<juce::TextButton, 6> pageButtons;
    std::array<juce::String, 6> pageNames {
        "SATURATION", "SUB", "TEXTURE", "TRANSIENT", "CLIPPING", "MODULATION"
    };
    std::array<juce::Colour, 6> pageColours {
        juce::Colour(0xff40d7b2), juce::Colour(0xffffc45c),
        juce::Colour(0xff73b8ff), juce::Colour(0xffb18aff),
        juce::Colour(0xffff786f), juce::Colour(0xff52c8d8)
    };
    std::unordered_map<juce::String, std::unique_ptr<SliderControl>> sliders;
    std::vector<std::vector<SliderControl*>> pageSliders;
    std::unique_ptr<juce::ComboBox> textureType;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> textureTypeAttachment;
    std::unique_ptr<juce::Label> textureTypeLabel;
    std::unique_ptr<juce::FileChooser> fileChooser;
    int currentPage = 0;
    juce::Rectangle<int> pageBounds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BassAscendAudioProcessorEditor)
};
