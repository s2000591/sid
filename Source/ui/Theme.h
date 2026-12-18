// Teemamoottori Pumista (s2000591/pum, Source/UiCommon.cpp, v0.43): samat 18 teemaa ja niiden paletit.
// Pumin tapaan: tumma = reunat ja otsikot, keski = tekstit, kirkas = arvot; väriteemoissa kuusi korostusväriä alueille,
// ja paneelien reunat hehkuvat. Teema on koneen asetus (Sid.settings), ei preset- eikä projektitieto.
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

namespace sd::ui
{
struct Pal
{
    juce::Colour bg, dim, mid, bright, name;
    std::array<juce::Colour, 6> acc {};   // alueiden korostusvärit (vain väriteemoissa)
    bool colored = false;
};

int numThemes();
const char* themeName (int t);
int theme();
void setTheme (int t);                // vaihtaa ja tallentaa koneen asetuksiin
const Pal& base();
Pal area (int a);                     // alueen paletti: väriteemoissa korostusväri keskisävynä, muuten perus
bool light();                         // vaalea teema (LCD): tekstit tummia
void glowFrame (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour col, bool glow, float radius = 4.0f);
juce::Font mono (float h, bool medium = false);   // IBM Plex Mono
juce::Font title (float h);                       // VT323
juce::Typeface::Ptr monoTypeface (bool medium);
} // namespace sd::ui
