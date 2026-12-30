#include "PluginProcessor.h"
#include "PluginEditor.h"

LaserBendAudioProcessor::LaserBendAudioProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "LaserBend", createLayout())
{
    shift = parameters.getRawParameterValue("pitchShift");
    direction = parameters.getRawParameterValue("direction");
    amount = parameters.getRawParameterValue("amount");
    time = parameters.getRawParameterValue("time");
}

juce::AudioProcessorValueTreeState::ParameterLayout LaserBendAudioProcessor::createLayout()
{
    juce::NormalisableRange<float> timeRange(10.0f, 5000.0f, 1.0f);
    timeRange.setSkewForCentre(300.0f);
    return {
        std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{ "pitchShift", 1 }, "Pitch Shift",
            juce::StringArray{ "-2 OCT", "-1 OCT", "ORIGINAL", "+1 OCT", "+2 OCT" }, 2),
        std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{ "direction", 1 }, "Direction",
            juce::StringArray{ "DOWN", "UP" }, 0),
        std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ "amount", 1 }, "Amount",
            juce::NormalisableRange<float>(0.0f, 36.0f), 12.0f),
        std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ "time", 1 }, "Time", timeRange, 300.0f)
    };
}

bool LaserBendAudioProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    const bool monoOrStereo = out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
    return monoOrStereo && (in == out || in == juce::AudioChannelSet::mono());
}

void LaserBendAudioProcessor::updateCore()
{
    core.setParameters((int) shift->load() - 2, direction->load() > 0.5f, amount->load(), time->load());
}

void LaserBendAudioProcessor::prepareToPlay(double sampleRate, int)
{
    updateCore();
    core.prepare(sampleRate);
    updateCore();
    core.snapParameters();
}

void LaserBendAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    updateCore();
    const int channels = juce::jmin(2, getTotalNumOutputChannels());
    if (getTotalNumInputChannels() == 1 && channels == 2)
        buffer.copyFrom(1, 0, buffer, 0, 0, buffer.getNumSamples());
    float* data[2] = {};
    for (int c = 0; c < channels; ++c) data[c] = buffer.getWritePointer(c);
    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        float frame[2] = {};
        for (int c = 0; c < channels; ++c) frame[c] = data[c][i];
        core.processFrame(frame, channels);
        for (int c = 0; c < channels; ++c) data[c][i] = frame[c];
    }
}

juce::AudioProcessorEditor* LaserBendAudioProcessor::createEditor() { return new LaserBendAudioProcessorEditor(*this); }

void LaserBendAudioProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    if (auto xml = parameters.copyState().createXml()) copyXmlToBinary(*xml, dest);
}

void LaserBendAudioProcessor::setStateInformation(const void* data, int size)
{
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(parameters.state.getType()))
            parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LaserBendAudioProcessor(); }
