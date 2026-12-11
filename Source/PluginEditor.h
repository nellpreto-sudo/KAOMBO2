#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class KAOMBO2AudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit KAOMBO2AudioProcessorEditor(KAOMBO2AudioProcessor&);
    ~KAOMBO2AudioProcessorEditor() override = default;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void configureSlider(juce::Slider&, const juce::String&, const juce::String&);
    void drawMeter(juce::Graphics&, juce::Rectangle<float>, const juce::String&, float, float, float);

    KAOMBO2AudioProcessor& audioProcessor;
    juce::Label title, subtitle, peakLabel, subLabel, punchLabel, toneLabel;
    juce::Slider hpf, sub, mud, harmonics, drive, output;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 6> attachments;
    KAOMBO2AudioProcessor::MeterSnapshot meters;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KAOMBO2AudioProcessorEditor)
};
