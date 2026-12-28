#include "Controls.h"

namespace sd::ui
{
using namespace juce;
void attach (Knob& k, Component& parent, ControlState& state, const String& id, const String& label, const String& tip)
{
    k.slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    k.slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    k.slider.setTooltip (tip);
    k.slider.setPopupDisplayEnabled (true, true, nullptr);
    k.label.setText (label, dontSendNotification);
    k.label.setJustificationType (Justification::centred);
    k.label.setFont (mono (11.5f));
    k.label.setInterceptsMouseClicks (false, false);
    parent.addAndMakeVisible (k.slider);
    parent.addAndMakeVisible (k.label);
    k.att = std::make_unique<ControlState::SliderAttachment> (state, id, k.slider);
}
void attach (Choice& c, Component& parent, ControlState& state, const String& id, const String& label, const String& tip)
{
    c.box.setTooltip (tip);
    c.label.setText (label, dontSendNotification);
    c.label.setFont (mono (11.5f));
    c.label.setJustificationType (Justification::centredLeft);
    parent.addAndMakeVisible (c.box);
    parent.addAndMakeVisible (c.label);
    if (auto* p = dynamic_cast<AudioParameterChoice*> (state.getParameter (id)))
        c.box.addItemList (p->choices, 1);
    c.att = std::make_unique<ControlState::ComboBoxAttachment> (state, id, c.box);
}
void placeKnob (Knob& k, int x, int y)
{
    k.slider.setBounds (x, y, kKnob, kKnob);
    k.label.setBounds (x - 8, y + kKnob, kKnob + 16, kLabel);
}
void placeChoice (Choice& c, Rectangle<int> r)
{
    c.label.setBounds (r.removeFromTop (15));
    c.box.setBounds (r.withHeight (24));
}

void attach (Toggle& t, Component& parent, ControlState& state, const String& id, const String& label, const String& tip)
{
    t.button.setButtonText (label);
    t.button.setClickingTogglesState (true);
    t.button.setTooltip (tip);
    parent.addAndMakeVisible (t.button);
    t.att = std::make_unique<ControlState::ButtonAttachment> (state, id, t.button);
}
}
