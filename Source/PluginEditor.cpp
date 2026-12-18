#include "PluginEditor.h"

#include <cmath>
#include <functional>
#include <limits>

namespace
{
const auto backgroundColour = juce::Colour(0xff10151c);
const auto panelColour = juce::Colour(0xff18212b);
const auto panelRaisedColour = juce::Colour(0xff202b37);
const auto textColour = juce::Colour(0xffe6edf5);
const auto mutedColour = juce::Colour(0xff8b9aaa);
const auto borderColour = juce::Colour(0xff2a3948);

class BassAscendLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    explicit BassAscendLookAndFeel(juce::Colour colourToUse) : accent(colourToUse) {}

    void drawRotarySlider(juce::Graphics& graphics,
                          int x,
                          int y,
                          int width,
                          int height,
                          float sliderPosition,
                          float rotaryStartAngle,
                          float rotaryEndAngle,
                          juce::Slider&) override
    {
        const auto side = static_cast<float>(juce::jmin(width, height)) - 12.0f;
        const auto diameter = juce::jmax(12.0f, side - 14.0f);
        const auto centre = juce::Point<float>(static_cast<float>(x) + static_cast<float>(width) * 0.5f,
                                               static_cast<float>(y) + diameter * 0.5f + 3.0f);
        const auto radius = diameter * 0.5f;
        const auto start = rotaryStartAngle;
        const auto angle = rotaryStartAngle + sliderPosition * (rotaryEndAngle - rotaryStartAngle);

        juce::Path track;
        track.addCentredArc(centre.x, centre.y, radius + 5.0f, radius + 5.0f,
                            0.0f, start, rotaryEndAngle, true);
        graphics.setColour(borderColour);
        graphics.strokePath(track, juce::PathStrokeType(4.0f,
                                                        juce::PathStrokeType::curved,
                                                        juce::PathStrokeType::rounded));

        juce::Path progress;
        progress.addCentredArc(centre.x, centre.y, radius + 5.0f, radius + 5.0f,
                               0.0f, start, angle, true);
        graphics.setColour(accent);
        graphics.strokePath(progress, juce::PathStrokeType(4.0f,
                                                           juce::PathStrokeType::curved,
                                                           juce::PathStrokeType::rounded));

        graphics.setColour(juce::Colour(0xff26323e));
        graphics.fillEllipse(centre.x - radius, centre.y - radius, diameter, diameter);
        graphics.setColour(juce::Colour(0xff344454));
        graphics.drawEllipse(centre.x - radius, centre.y - radius, diameter, diameter, 1.0f);

        const auto pointerLength = radius * 0.58f;
        const auto pointerThickness = 2.5f;
        juce::Path pointer;
        pointer.addRoundedRectangle(-pointerThickness * 0.5f, -radius + 7.0f,
                                    pointerThickness, pointerLength, 1.2f);
        graphics.setColour(textColour);
        graphics.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));

        graphics.setColour(accent.withAlpha(0.9f));
        graphics.fillEllipse(centre.x - 2.0f, centre.y - 2.0f, 4.0f, 4.0f);
    }

private:
    juce::Colour accent;
};

juce::StringArray parameterIdsForPage(int page)
{
    switch (page)
    {
        case 0:
            return { "input", "output", "mix", "splitLow", "splitHigh",
                     "lowDrive", "lowLevel", "midDrive", "midLevel",
                     "highDrive", "highLevel", "asymmetry", "tube",
                     "harmonic2", "harmonic3" };
        case 1:
            return { "sub", "subDrive", "subTone" };
        case 2:
            return { "texture", "textureHP", "textureLP", "texturePitch" };
        case 3:
            return { "transient", "transientSampleLevel", "transientAttack",
                     "transientDecay", "transientShift", "transientThreshold" };
        case 4:
            return { "clipInput", "clipAmount", "clipSoftness", "clipAsymmetry" };
        case 5:
            return { "chorus", "phaser" };
        default:
            return {};
    }
}

juce::String parameterLabel(const juce::String& id)
{
    if (id == "input") return "INPUT (dB)";
    if (id == "output") return "OUTPUT (dB)";
    if (id == "mix") return "DRY / WET";
    if (id == "splitLow") return "LOW / MID (Hz)";
    if (id == "splitHigh") return "MID / HIGH (Hz)";
    if (id == "lowDrive") return "LOW DRIVE";
    if (id == "lowLevel") return "LOW LEVEL (dB)";
    if (id == "midDrive") return "MID DRIVE";
    if (id == "midLevel") return "MID LEVEL (dB)";
    if (id == "highDrive") return "HIGH DRIVE";
    if (id == "highLevel") return "HIGH LEVEL (dB)";
    if (id == "asymmetry") return "SAT. ASYMMETRY";
    if (id == "tube") return "TUBE COLOR";
    if (id == "harmonic2") return "2ND HARMONIC";
    if (id == "harmonic3") return "3RD HARMONIC";
    if (id == "sub") return "SUB LEVEL";
    if (id == "subDrive") return "SUB SATURATION";
    if (id == "subTone") return "SUB TONE (Hz)";
    if (id == "texture") return "TEXTURE LEVEL (dB)";
    if (id == "textureHP") return "TEXTURE EQ LOW (Hz)";
    if (id == "textureLP") return "TEXTURE EQ HIGH (Hz)";
    if (id == "texturePitch") return "TEXTURE PITCH (st)";
    if (id == "transient") return "TRANSIENT SHAPE";
    if (id == "transientSampleLevel") return "SAMPLE LEVEL (dB)";
    if (id == "transientAttack") return "SAMPLE ATTACK (ms)";
    if (id == "transientDecay") return "SAMPLE DECAY (ms)";
    if (id == "transientShift") return "SAMPLE SHIFT (ms)";
    if (id == "transientThreshold") return "TRIGGER (dB)";
    if (id == "clipInput") return "CLIP INPUT (dB)";
    if (id == "clipAmount") return "CLIP AMOUNT";
    if (id == "clipSoftness") return "SOFTNESS";
    if (id == "clipAsymmetry") return "CLIP ASYMMETRY";
    if (id == "chorus") return "CHORUS MIX";
    if (id == "phaser") return "PHASER MIX";
    return id.toUpperCase();
}
}

class BassAscendAudioProcessorEditor::SliderControl final : public juce::Component
{
public:
    SliderControl(BassAscendAudioProcessor& processor,
                  const juce::String& parameterId,
                  juce::Colour accentColour)
        : accent(accentColour),
          lookAndFeel(accentColour),
          attachment(processor.parameters, parameterId, slider)
    {
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 76, 19);
        slider.setLookAndFeel(&lookAndFeel);
        slider.setColour(juce::Slider::rotarySliderFillColourId, accent);
        slider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff354252));
        slider.setColour(juce::Slider::thumbColourId, textColour);
        slider.setColour(juce::Slider::textBoxTextColourId, textColour);
        slider.setColour(juce::Slider::textBoxBackgroundColourId, panelColour);
        slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        slider.setTextValueSuffix(parameterId == "splitLow" || parameterId == "splitHigh"
                                      || parameterId == "subTone" || parameterId == "textureHP"
                                      || parameterId == "textureLP" ? " Hz"
                                  : parameterId == "transientAttack" || parameterId == "transientDecay"
                                            || parameterId == "transientShift" ? " ms"
                                  : parameterId == "texturePitch" ? " st"
                                  : parameterId == "input" || parameterId == "output"
                                            || parameterId == "lowLevel" || parameterId == "midLevel"
                                            || parameterId == "highLevel" || parameterId == "texture"
                                            || parameterId == "transientSampleLevel"
                                            || parameterId == "transientThreshold"
                                            || parameterId == "clipInput" ? " dB"
                                  : "");
        addAndMakeVisible(slider);
    }

    ~SliderControl() override { slider.setLookAndFeel(nullptr); }

    void paint(juce::Graphics& graphics) override
    {
        graphics.setColour(panelColour);
        graphics.fillRoundedRectangle(getLocalBounds().toFloat(), 8.0f);
        graphics.setColour(borderColour);
        graphics.drawRoundedRectangle(getLocalBounds().toFloat().reduced(0.5f), 8.0f, 1.0f);
        graphics.setColour(accent.withAlpha(0.85f));
        graphics.fillRoundedRectangle(9.0f, 8.0f, 22.0f, 2.0f, 1.0f);
        graphics.setColour(textColour);
        graphics.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        graphics.drawText(title, 9, 14, getWidth() - 16, 20, juce::Justification::centredLeft);
    }

    void setTitle(const juce::String& newTitle) { title = newTitle; }
    void resized() override { slider.setBounds(5, 25, getWidth() - 10, getHeight() - 27); }

private:
    juce::Colour accent;
    BassAscendLookAndFeel lookAndFeel;
    juce::String title;
    juce::Slider slider;
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;
};

class BassAscendAudioProcessorEditor::Analyzer final : public juce::Component,
                                                        private juce::Timer
{
public:
    explicit Analyzer(BassAscendAudioProcessor& processor) : audioProcessor(processor)
    {
        startTimerHz(30);
    }

    void paint(juce::Graphics& graphics) override
    {
        auto bounds = getLocalBounds().toFloat();
        graphics.setColour(panelColour);
        graphics.fillRoundedRectangle(bounds, 10.0f);
        graphics.setColour(borderColour);
        graphics.drawRoundedRectangle(bounds.reduced(0.5f), 10.0f, 1.0f);

        auto waveformArea = bounds.reduced(16.0f, 12.0f);
        waveformArea.removeFromRight(190.0f);
        auto chartArea = waveformArea;
        graphics.setColour(mutedColour);
        graphics.setFont(juce::FontOptions(9.0f, juce::Font::bold));
        graphics.drawText("LIVE WAVEFORM", chartArea.removeFromTop(15.0f),
                          juce::Justification::centredLeft);
        auto topArea = chartArea.removeFromTop(chartArea.getHeight() * 0.53f);
        auto spectrumArea = chartArea;

        graphics.setColour(juce::Colour(0xff293543));
        for (int line = 0; line < 3; ++line)
        {
            const auto y = topArea.getY() + topArea.getHeight() * static_cast<float>(line) / 2.0f;
            graphics.drawHorizontalLine(juce::roundToInt(y), topArea.getX(), topArea.getRight());
        }

        juce::Path waveformPath;
        const auto centreY = topArea.getCentreY();
        const auto halfHeight = topArea.getHeight() * 0.43f;
        for (size_t i = 0; i < samples.size(); ++i)
        {
            const auto x = topArea.getX() + topArea.getWidth() * static_cast<float>(i)
                                              / static_cast<float>(samples.size() - 1);
            const auto y = centreY - samples[i] * halfHeight;
            if (i == 0)
                waveformPath.startNewSubPath(x, y);
            else
                waveformPath.lineTo(x, y);
        }
        graphics.setColour(juce::Colour(0xff44d7b6));
        graphics.strokePath(waveformPath, juce::PathStrokeType(1.6f));

        auto spectrumLabel = spectrumArea.removeFromTop(15.0f);
        graphics.setColour(mutedColour);
        graphics.drawText("SPECTRUM", spectrumLabel, juce::Justification::centredLeft);
        spectrumArea.removeFromTop(2.0f);
        for (int line = 1; line < 4; ++line)
        {
            const auto y = spectrumArea.getY() + spectrumArea.getHeight()
                                                   * static_cast<float>(line) / 4.0f;
            graphics.setColour(juce::Colour(0xff293543));
            graphics.drawHorizontalLine(juce::roundToInt(y), spectrumArea.getX(), spectrumArea.getRight());
        }

        constexpr int spectrumBins = 32;
        const auto barWidth = spectrumArea.getWidth() / static_cast<float>(spectrumBins);
        graphics.setColour(juce::Colour(0xff73b8ff));
        for (int bin = 0; bin < spectrumBins; ++bin)
        {
            float real = 0.0f;
            float imaginary = 0.0f;
            const auto frequencyBin = juce::jlimit(
                1, static_cast<int>(samples.size() / 2),
                static_cast<int>(std::pow(256.0, static_cast<double>(bin)
                                                       / static_cast<double>(spectrumBins - 1))));
            for (size_t n = 0; n < samples.size(); ++n)
            {
                const auto angle = juce::MathConstants<float>::twoPi
                                   * static_cast<float>(frequencyBin * static_cast<int>(n))
                                   / static_cast<float>(samples.size());
                real += samples[n] * std::cos(angle);
                imaginary -= samples[n] * std::sin(angle);
            }
            const auto amplitude = std::sqrt(real * real + imaginary * imaginary)
                                   / static_cast<float>(samples.size());
            const auto decibels = juce::Decibels::gainToDecibels(amplitude, -72.0f);
            const auto level = juce::jlimit(0.0f, 1.0f, (decibels + 72.0f) / 72.0f);
            const auto height = spectrumArea.getHeight() * level;
            graphics.fillRoundedRectangle(spectrumArea.getX() + static_cast<float>(bin) * barWidth,
                                          spectrumArea.getBottom() - height,
                                          juce::jmax(1.0f, barWidth - 2.0f), height, 2.0f);
        }
        graphics.setColour(mutedColour);
        graphics.setFont(juce::FontOptions(8.0f));
        graphics.drawText("20 Hz", spectrumArea.getX(), spectrumArea.getBottom() - 13.0f,
                          45.0f, 12.0f, juce::Justification::centredLeft);
        graphics.drawText("1 kHz", spectrumArea.getX() + spectrumArea.getWidth() * 0.36f - 24.0f,
                          spectrumArea.getBottom() - 13.0f,
                          48.0f, 12.0f, juce::Justification::centred);
        graphics.drawText("20 kHz", spectrumArea.getRight() - 48.0f, spectrumArea.getBottom() - 13.0f,
                          48.0f, 12.0f, juce::Justification::centredRight);

        auto meterArea = bounds.removeFromRight(190.0f).reduced(12.0f, 12.0f);
        graphics.setColour(juce::Colour(0xff44d7b6));
        graphics.fillRoundedRectangle(meterArea.getX(), meterArea.getY(), 24.0f, 2.0f, 1.0f);
        meterArea.removeFromTop(8.0f);
        graphics.setColour(mutedColour);
        graphics.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        graphics.drawText("OUTPUT METER", meterArea.removeFromTop(17.0f),
                          juce::Justification::centredLeft);
        drawMeter(graphics, meterArea.removeFromTop(24.0f), "PEAK", audioProcessor.getOutputPeakDb());
        drawMeter(graphics, meterArea.removeFromTop(24.0f), "RMS", audioProcessor.getOutputRmsDb());
        graphics.setColour(textColour);
        graphics.setFont(juce::FontOptions(13.0f, juce::Font::bold));
        graphics.drawText("LUFS*  " + juce::String(audioProcessor.getApproxLufs(), 1),
                          meterArea.removeFromTop(22.0f), juce::Justification::centredLeft);
        graphics.setColour(mutedColour);
        graphics.setFont(juce::FontOptions(9.0f));
        graphics.drawText("* K-weighted estimate; no gate", meterArea.removeFromTop(16.0f),
                          juce::Justification::centredLeft);
    }

private:
    static void drawMeter(juce::Graphics& graphics,
                          juce::Rectangle<float> area,
                          const juce::String& label,
                          float db)
    {
        graphics.setColour(mutedColour);
        graphics.setFont(juce::FontOptions(10.0f));
        graphics.drawText(label, area.removeFromLeft(40.0f), juce::Justification::centredLeft);
        const auto value = juce::jlimit(-60.0f, 0.0f, db);
        auto bar = area.reduced(0.0f, 7.0f);
        graphics.setColour(juce::Colour(0xff293543));
        graphics.fillRoundedRectangle(bar, 2.0f);
        bar.setWidth(bar.getWidth() * (value + 60.0f) / 60.0f);
        graphics.setColour(db > -1.0f ? juce::Colour(0xffff786f) : juce::Colour(0xff44d7b6));
        graphics.fillRoundedRectangle(bar, 2.0f);
        graphics.setColour(textColour);
        graphics.drawText(juce::String(db, 1), area, juce::Justification::centredRight);
    }

    void timerCallback() override
    {
        audioProcessor.copyWaveform(samples);
        repaint();
    }

    BassAscendAudioProcessor& audioProcessor;
    std::array<float, 512> samples {};
};

class BassAscendAudioProcessorEditor::SampleDropTarget final : public juce::Component,
                                                               private juce::FileDragAndDropTarget
{
public:
    explicit SampleDropTarget(std::function<void(const juce::File&)> callback)
        : onFileSelected(std::move(callback))
    {
        loadButton.setButtonText("CHOOSE ONE-SHOT");
        loadButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff302a48));
        loadButton.setColour(juce::TextButton::textColourOffId, textColour);
        loadButton.onClick = [this]
        {
            if (onChoose)
                onChoose();
        };
        addAndMakeVisible(loadButton);
        setInterceptsMouseClicks(true, true);
    }

    std::function<void()> onChoose;

    void paint(juce::Graphics& graphics) override
    {
        graphics.setColour(isDragOver ? juce::Colour(0xff33284a) : panelColour);
        graphics.fillRoundedRectangle(getLocalBounds().toFloat(), 8.0f);
        graphics.setColour(juce::Colour(0xffb18aff));
        graphics.drawRoundedRectangle(getLocalBounds().toFloat().reduced(1.0f), 8.0f, 1.0f);
        graphics.setColour(textColour);
        graphics.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        graphics.drawText(sampleName.isEmpty() ? "DROP WAV / AIFF / FLAC HERE"
                                              : sampleName,
                          10, 7, getWidth() - 175, 20, juce::Justification::centredLeft);
        graphics.setColour(mutedColour);
        graphics.setFont(juce::FontOptions(9.0f));
        graphics.drawText(status, 10, 28, getWidth() - 175, 17, juce::Justification::centredLeft);
    }

    void setStatus(const juce::String& newName, const juce::String& newStatus)
    {
        sampleName = newName;
        status = newStatus;
        repaint();
    }

    void resized() override { loadButton.setBounds(getWidth() - 160, 10, 148, getHeight() - 20); }

private:
    bool isInterestedInFileDrag(const juce::StringArray& files) override
    {
        return !files.isEmpty();
    }

    void fileDragEnter(const juce::StringArray&, int, int) override
    {
        isDragOver = true;
        repaint();
    }

    void fileDragExit(const juce::StringArray&) override
    {
        isDragOver = false;
        repaint();
    }

    void filesDropped(const juce::StringArray& files, int, int) override
    {
        isDragOver = false;
        repaint();
        if (!files.isEmpty() && onFileSelected)
            onFileSelected(juce::File(files[0]));
    }

    std::function<void(const juce::File&)> onFileSelected;
    juce::TextButton loadButton;
    juce::String sampleName;
    juce::String status { "One-shot is triggered by detected transients." };
    bool isDragOver = false;
};

BassAscendAudioProcessorEditor::BassAscendAudioProcessorEditor(BassAscendAudioProcessor& processorToEdit)
    : AudioProcessorEditor(processorToEdit), audioProcessor(processorToEdit)
{
    setSize(1080, 760);
    setResizable(true, true);
    setResizeLimits(900, 650, 1500, 1050);

    analyzer = std::make_unique<Analyzer>(audioProcessor);
    addAndMakeVisible(*analyzer);

    pageSliders.resize(pageButtons.size());
    for (size_t page = 0; page < pageButtons.size(); ++page)
    {
        auto& button = pageButtons[page];
        button.setButtonText(pageNames[page]);
        button.setColour(juce::TextButton::buttonColourId, panelColour);
        button.setColour(juce::TextButton::textColourOffId, mutedColour);
        button.setColour(juce::TextButton::textColourOnId, textColour);
        button.setColour(juce::TextButton::buttonOnColourId, pageColours[page].withAlpha(0.18f));
        button.setClickingTogglesState(false);
        button.onClick = [this, page] { showPage(static_cast<int>(page)); };
        addAndMakeVisible(button);
    }

    for (int page = 0; page < static_cast<int>(pageButtons.size()); ++page)
    {
        for (const auto& parameterId : parameterIdsForPage(page))
        {
            auto control = std::make_unique<SliderControl>(audioProcessor, parameterId, pageColours[static_cast<size_t>(page)]);
            control->setTitle(parameterLabel(parameterId));
            auto* controlPointer = control.get();
            sliders.emplace(parameterId, std::move(control));
            addChildComponent(controlPointer);
            pageSliders[static_cast<size_t>(page)].push_back(controlPointer);
        }
    }

    textureTypeLabel = std::make_unique<juce::Label>();
    textureTypeLabel->setText("NOISE TYPE", juce::dontSendNotification);
    textureTypeLabel->setColour(juce::Label::textColourId, textColour);
    textureTypeLabel->setFont(juce::FontOptions(10.5f, juce::Font::bold));
    addChildComponent(*textureTypeLabel);
    textureType = std::make_unique<juce::ComboBox>();
    textureType->addItem("White Noise", 1);
    textureType->addItem("Pink Noise", 2);
    textureType->setColour(juce::ComboBox::backgroundColourId, panelColour);
    textureType->setColour(juce::ComboBox::textColourId, textColour);
    textureType->setColour(juce::ComboBox::outlineColourId, pageColours[2]);
    textureTypeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        audioProcessor.parameters, "textureType", *textureType);
    addChildComponent(*textureType);

    sampleDropTarget = std::make_unique<SampleDropTarget>(
        [this](const juce::File& file) { loadSample(file); });
    sampleDropTarget->onChoose = [this] { chooseSample(); };
    addChildComponent(*sampleDropTarget);

    showPage(0);
}

BassAscendAudioProcessorEditor::~BassAscendAudioProcessorEditor() = default;

void BassAscendAudioProcessorEditor::paint(juce::Graphics& graphics)
{
    graphics.fillAll(backgroundColour);
    graphics.setColour(panelRaisedColour);
    graphics.fillRoundedRectangle(24.0f, 12.0f, 38.0f, 38.0f, 10.0f);
    graphics.setColour(juce::Colour(0xff44d7b6));
    graphics.drawRoundedRectangle(24.5f, 12.5f, 37.0f, 37.0f, 10.0f, 1.0f);
    graphics.setColour(textColour);
    graphics.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    graphics.drawText("BA", 24, 12, 38, 38, juce::Justification::centred);
    graphics.setColour(textColour);
    graphics.setFont(juce::FontOptions(22.0f, juce::Font::bold));
    graphics.drawText("BASS ASCEND", 74, 10, 250, 29, juce::Justification::centredLeft);
    graphics.setColour(mutedColour);
    graphics.setFont(juce::FontOptions(9.0f, juce::Font::bold));
    graphics.drawText("MULTIBAND SATURATION  /  BASS DESIGN",
                      76, 38, 350, 17, juce::Justification::centredLeft);
    graphics.setColour(juce::Colour(0xff44d7b6).withAlpha(0.18f));
    graphics.fillRoundedRectangle(static_cast<float>(getWidth() - 146), 17.0f, 118.0f, 26.0f, 13.0f);
    graphics.setColour(juce::Colour(0xff44d7b6));
    graphics.fillEllipse(static_cast<float>(getWidth() - 130), 27.0f, 6.0f, 6.0f);
    graphics.setColour(textColour);
    graphics.setFont(juce::FontOptions(9.0f, juce::Font::bold));
    graphics.drawText("AUDIO ENGINE", getWidth() - 117, 18, 83, 24,
                      juce::Justification::centred);

    graphics.setColour(pageColours[static_cast<size_t>(currentPage)]);
    graphics.setFont(juce::FontOptions(12.0f, juce::Font::bold));
    graphics.drawText(pageNames[static_cast<size_t>(currentPage)],
                      24, pageBounds.getY() - 27, 300, 20, juce::Justification::centredLeft);
    graphics.setColour(borderColour);
    graphics.drawHorizontalLine(pageBounds.getY() - 1, 24.0f, static_cast<float>(getWidth() - 24));

    graphics.setColour(mutedColour);
    graphics.setFont(juce::FontOptions(9.0f));
    graphics.drawText("BASS ASCEND  •  AUDIO EFFECT",
                      24, getHeight() - 18, getWidth() - 48, 12, juce::Justification::centredLeft);
}

void BassAscendAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(24);
    area.removeFromTop(56);
    auto navigation = area.removeFromBottom(42);
    area.removeFromBottom(12);
    const auto navGap = 7;
    const auto buttonWidth = (navigation.getWidth() - navGap * static_cast<int>(pageButtons.size() - 1))
                             / static_cast<int>(pageButtons.size());
    for (auto& button : pageButtons)
    {
        button.setBounds(navigation.removeFromLeft(buttonWidth).reduced(0, 1));
        navigation.removeFromLeft(navGap);
    }
    analyzer->setBounds(area.removeFromTop(220));
    area.removeFromTop(35);
    pageBounds = area;

    const auto isTransientPage = currentPage == 3;
    const auto controlTop = isTransientPage ? pageBounds.getY() + 94 : pageBounds.getY();
    if (isTransientPage)
        sampleDropTarget->setBounds(pageBounds.getX(), pageBounds.getY(),
                                    pageBounds.getWidth(), 82);
    const auto gridArea = juce::Rectangle<int>(pageBounds.getX(), controlTop,
                                               pageBounds.getWidth(), pageBounds.getBottom() - controlTop);
    const auto count = static_cast<int>(pageSliders[static_cast<size_t>(currentPage)].size());
    const auto columns = juce::jmin(5, juce::jmax(1, count));
    const auto gap = 9;
    const auto cellWidth = (gridArea.getWidth() - gap * (columns - 1)) / columns;
    const auto rows = (count + columns - 1) / columns;
    const auto cellHeight = rows > 0 ? juce::jmin(118, (gridArea.getHeight() - gap * (rows - 1)) / rows) : 0;

    for (int i = 0; i < count; ++i)
    {
        const auto row = i / columns;
        const auto column = i % columns;
        pageSliders[static_cast<size_t>(currentPage)][static_cast<size_t>(i)]->setBounds(
            gridArea.getX() + column * (cellWidth + gap),
            gridArea.getY() + row * (cellHeight + gap),
            cellWidth, cellHeight);
    }

    if (currentPage == 2)
    {
        const auto comboY = gridArea.getY() + rows * (cellHeight + gap);
        textureTypeLabel->setBounds(gridArea.getX(), comboY, 120, 20);
        textureType->setBounds(gridArea.getX(), comboY + 22, 180, 34);
    }
}

void BassAscendAudioProcessorEditor::showPage(int page)
{
    currentPage = juce::jlimit(0, static_cast<int>(pageButtons.size()) - 1, page);
    for (size_t index = 0; index < pageButtons.size(); ++index)
        pageButtons[index].setColour(juce::TextButton::buttonColourId,
                                     index == static_cast<size_t>(currentPage)
                                         ? pageColours[index].withAlpha(0.19f)
                                         : panelColour);

    for (auto& entry : sliders)
        entry.second->setVisible(false);
    for (auto* control : pageSliders[static_cast<size_t>(currentPage)])
        control->setVisible(true);

    const auto texturePage = currentPage == 2;
    textureType->setVisible(texturePage);
    textureTypeLabel->setVisible(texturePage);
    sampleDropTarget->setVisible(currentPage == 3);
    resized();
    repaint();
}

void BassAscendAudioProcessorEditor::chooseSample()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Load one-shot sample", juce::File::getSpecialLocation(juce::File::userHomeDirectory),
        "*.wav;*.aif;*.aiff;*.flac;*.ogg");
    fileChooser->launchAsync(juce::FileBrowserComponent::openMode
                                 | juce::FileBrowserComponent::canSelectFiles,
                             [this](const juce::FileChooser& chooser)
                             {
                                 const auto selected = chooser.getResult();
                                 if (selected.existsAsFile())
                                     loadSample(selected);
                                 fileChooser.reset();
                             });
}

void BassAscendAudioProcessorEditor::loadSample(const juce::File& file)
{
    if (!file.existsAsFile())
    {
        sampleDropTarget->setStatus({}, "File does not exist.");
        return;
    }

    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
    if (reader == nullptr)
    {
        sampleDropTarget->setStatus({}, "Unsupported audio file. Try WAV, AIFF, FLAC or OGG.");
        return;
    }

    if (reader->lengthInSamples <= 0 || !std::isfinite(reader->sampleRate)
        || reader->sampleRate <= 0.0
        || reader->lengthInSamples > static_cast<juce::int64>(reader->sampleRate * 60.0)
        || reader->lengthInSamples > static_cast<juce::int64>(std::numeric_limits<int>::max())
        || reader->numChannels <= 0)
    {
        sampleDropTarget->setStatus({}, "Audio file is invalid or longer than 60 seconds.");
        return;
    }

    juce::AudioBuffer<float> sample(juce::jmin(2, static_cast<int>(reader->numChannels)),
                                    static_cast<int>(reader->lengthInSamples));
    if (!reader->read(&sample, 0, sample.getNumSamples(), 0, true, true))
    {
        sampleDropTarget->setStatus({}, "Could not decode this audio file.");
        return;
    }

    audioProcessor.setTransientSample(std::move(sample), reader->sampleRate, file.getFileName());
    sampleDropTarget->setStatus(file.getFileName(), "Loaded. Trigger threshold and sample level are adjustable.");
}
