#pragma once
#include "Area.h"
#include "ui/Tooltip.h"

// Ulkoasu Vinegarista (Pumin teemamoottori ja vektorinupit). Komponentin "area" valitsee väriteemoissa korostusvärin.
class SidLook : public juce::LookAndFeel_V4
{
public:
    SidLook();
    void refresh();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawGroupComponentOutline (juce::Graphics&, int w, int h, const juce::String& text, const juce::Justification&, juce::GroupComponent&) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return sd::ui::mono (13.5f); }
    juce::Font getPopupMenuFont() override { return sd::ui::mono (14.0f); }
    juce::Font getTextButtonFont (juce::TextButton&, int h) override { return sd::ui::mono (juce::jmin (13.5f, (float) h * 0.6f), true); }
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void fillTextEditorBackground (juce::Graphics&, int w, int h, juce::TextEditor&) override;
    void drawTextEditorOutline (juce::Graphics&, int w, int h, juce::TextEditor&) override;
    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String& t, juce::Point<int> p, juce::Rectangle<int> a) override
        { return kh::ui::tooltipBounds (t, p, a); }
    void drawTooltip (juce::Graphics& g, const juce::String& t, int w, int h) override { kh::ui::drawTooltip (*this, g, t, w, h); }
};
