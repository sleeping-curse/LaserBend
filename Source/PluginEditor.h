#pragma once
#include "PluginProcessor.h"

class LaserBendAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit LaserBendAudioProcessorEditor(LaserBendAudioProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    // Row of exclusive buttons bound to a choice parameter.
    struct ChoiceRow
    {
        juce::OwnedArray<juce::TextButton> buttons;
        std::unique_ptr<juce::ParameterAttachment> attachment;
        juce::Label title;
        juce::Rectangle<int> area;
    };
    void setupChoice(ChoiceRow&, const juce::String& id, const juce::String& title, int group);

    LaserBendAudioProcessor& audioProcessor;
    juce::Slider amountSlider, timeSlider;
    juce::Label amountLabel, timeLabel;
    ChoiceRow pitchShift, direction;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> amountAttachment, timeAttachment;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LaserBendAudioProcessorEditor)
};
