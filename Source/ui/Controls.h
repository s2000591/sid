#pragma once
#include "Area.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace sd::ui
{
// Attachments are declared last so they are disconnected before their controls die.
struct Knob
{
    juce::Slider slider;
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};
struct Toggle
{
    juce::TextButton button;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> att;
};
struct Choice
{
    juce::ComboBox box;
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;
};

using ControlState = juce::AudioProcessorValueTreeState;
void attach(Knob&, juce::Component&, ControlState&, const juce::String&, const juce::String&, const juce::String&);
void attach(Choice&, juce::Component&, ControlState&, const juce::String&, const juce::String&, const juce::String&);
void attach(Toggle&, juce::Component&, ControlState&, const juce::String&, const juce::String&, const juce::String&);
void placeKnob(Knob&, int x, int y);
void placeChoice(Choice&, juce::Rectangle<int>);
}
