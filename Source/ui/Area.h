#pragma once
// Käyttöliittymän yhteiset apurit: komponentin alue (teeman korostusväri), mitat ja NEW-merkki.
#include "Theme.h"

namespace sd::ui
{
inline Pal palOf (const juce::Component& c)
{
    for (auto* p = &c; p != nullptr; p = p->getParentComponent())
        if (p->getProperties().contains ("area")) return area ((int) p->getProperties()["area"]);
    return base();
}
inline juce::Colour panelOf (const Pal& p) { return p.bg.interpolatedWith (p.dim, light() ? 0.18f : 0.22f); }
inline void setArea (juce::Component& c, int a) { c.getProperties().set ("area", a); }
constexpr int kKnob = 58, kLabel = 15;

// NEW-merkki uusille ominaisuuksille: poistetaan vasta, kun kehittäjä antaa luvan
class NewBadge : public juce::Component
{
public:
    NewBadge() { setInterceptsMouseClicks (false, false); }
    static constexpr int w = 28, h = 13;
    void at (int x, int y) { setBounds (x, y, w, h); }
    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xffffd23f));
        g.fillRoundedRectangle (r, 2.5f);
        g.setColour (juce::Colour (0xff1a1408));
        g.setFont (mono (10.0f, true));
        g.drawText ("NEW", getLocalBounds(), juce::Justification::centred, false);
    }
};
} // namespace sd::ui
