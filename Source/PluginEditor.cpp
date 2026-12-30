#include "PluginEditor.h"

namespace
{
    // Same palette as Ringmod2, green accent replaced by red.
    constexpr auto backgroundColour = 0xff202629;
    constexpr auto accentColour = 0xffef4b4b;
    constexpr auto selectedColour = 0xff492b30;
    constexpr auto textColour = 0xffeeeeee;
    constexpr auto outlineColour = 0xff343b40;

    class CompactChoiceLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        juce::Font getTextButtonFont(juce::TextButton& button, int buttonHeight) override
        {
            auto font = juce::LookAndFeel_V4::getTextButtonFont(button, buttonHeight);
            if (button.getButtonText() == "ORIGINAL")
                font.setHeight(11.0f);
            return font;
        }
    };

    CompactChoiceLookAndFeel compactChoiceLookAndFeel;

    void setupLabel(juce::Label& label, const juce::String& text, float size)
    {
        label.setText(text, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        label.setColour(juce::Label::textColourId, juce::Colour(textColour));
        label.setFont(juce::Font(juce::FontOptions(size, juce::Font::bold)));
    }
}

LaserBendAudioProcessorEditor::LaserBendAudioProcessorEditor(LaserBendAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    for (auto* slider : { &amountSlider, &timeSlider })
    {
        slider->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 90, 24);
        slider->setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(accentColour));
        slider->setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(outlineColour));
        slider->setColour(juce::Slider::thumbColourId, juce::Colour(textColour));
        addAndMakeVisible(slider);
    }
    setupLabel(amountLabel, "AMOUNT", 15.0f);
    setupLabel(timeLabel, "TIME", 15.0f);
    addAndMakeVisible(amountLabel);
    addAndMakeVisible(timeLabel);

    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    amountAttachment = std::make_unique<Attachment>(audioProcessor.parameters, "amount", amountSlider);
    timeAttachment = std::make_unique<Attachment>(audioProcessor.parameters, "time", timeSlider);

    // after the attachments, which would otherwise replace these
    amountSlider.textFromValueFunction = [](double v) { return juce::String(v, 1) + " st"; };
    timeSlider.textFromValueFunction = [](double v) { return juce::String(juce::roundToInt(v)) + " ms"; };
    amountSlider.updateText();
    timeSlider.updateText();

    setupChoice(pitchShift, "pitchShift", "PITCH SHIFT", 1);
    setupChoice(direction, "direction", "DIRECTION", 2);
    setSize(760, 390);
}

void LaserBendAudioProcessorEditor::setupChoice(ChoiceRow& row, const juce::String& id,
                                               const juce::String& title, int group)
{
    auto* parameter = dynamic_cast<juce::AudioParameterChoice*>(audioProcessor.parameters.getParameter(id));
    jassert(parameter != nullptr);
    setupLabel(row.title, title, 13.0f);
    addAndMakeVisible(row.title);

    for (int i = 0; i < parameter->choices.size(); ++i)
    {
        auto* b = row.buttons.add(new juce::TextButton(parameter->choices[i]));
        b->setLookAndFeel(&compactChoiceLookAndFeel);
        b->setClickingTogglesState(true);
        b->setRadioGroupId(group);
        b->setColour(juce::TextButton::buttonColourId, juce::Colour(0xff293237));
        b->setColour(juce::TextButton::buttonOnColourId, juce::Colour(selectedColour));
        b->setColour(juce::TextButton::textColourOffId, juce::Colour(textColour));
        b->setColour(juce::TextButton::textColourOnId, juce::Colour(accentColour));
        b->onClick = [&row, b, i]
        {
            if (b->getToggleState())
                row.attachment->setValueAsCompleteGesture((float) i);
        };
        addAndMakeVisible(b);
    }

    row.attachment = std::make_unique<juce::ParameterAttachment>(*parameter, [&row](float v)
    {
        if (auto* b = row.buttons[juce::roundToInt(v)])
            b->setToggleState(true, juce::dontSendNotification);
    });
    row.attachment->sendInitialUpdate();
}

void LaserBendAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(backgroundColour));

    g.setColour(juce::Colour(accentColour));
    g.setFont(juce::Font(juce::FontOptions(25.0f, juce::Font::bold)));
    g.drawFittedText("LASER BEND", getLocalBounds().removeFromTop(45), juce::Justification::centred, 1);

    g.setColour(juce::Colour(0xff8c999e));
    g.setFont(juce::Font(juce::FontOptions(11.0f)));
    g.drawFittedText("SLEEPING CURSE FX", getLocalBounds().removeFromTop(65).removeFromBottom(20),
                     juce::Justification::centred, 1);

    g.setColour(juce::Colour(outlineColour));
    for (const auto* row : { &pitchShift, &direction })
        g.drawRoundedRectangle(row->area.toFloat(), 8.0f, 1.0f);
}

void LaserBendAudioProcessorEditor::resized()
{
    amountLabel.setBounds(190, 75, 190, 25);
    amountSlider.setBounds(215, 100, 140, 150);
    timeLabel.setBounds(380, 75, 190, 25);
    timeSlider.setBounds(405, 100, 140, 150);

    pitchShift.area = { 10, 275, 365, 100 };
    direction.area = { 385, 275, 365, 100 };

    for (auto* row : { &pitchShift, &direction })
    {
        auto area = row->area.reduced(12, 10);
        row->title.setBounds(area.removeFromTop(22));
        area.removeFromTop(12);
        area = area.removeFromTop(32);
        const int w = area.getWidth() / row->buttons.size();
        for (auto* b : row->buttons)
            b->setBounds(area.removeFromLeft(w).reduced(4, 0));
    }
}
