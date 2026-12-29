#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "dsp/LaserBendCore.h"

class LaserBendAudioProcessor : public juce::AudioProcessor
{
public:
    LaserBendAudioProcessor();
    void prepareToPlay(double sampleRate, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Laser Bend"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void updateCore();
    laserbend::LaserBendCore core;
    std::atomic<float>* shift = nullptr;
    std::atomic<float>* direction = nullptr;
    std::atomic<float>* amount = nullptr;
    std::atomic<float>* time = nullptr;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LaserBendAudioProcessor)
};
