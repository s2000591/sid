#include "Theme.h"
#include "BinaryData.h"

namespace sd::ui
{
namespace
{
static juce::Colour C (uint32_t v) { return juce::Colour (v); }
static const Pal kThemes[] = {
    { C (0xff0b0906), C (0xff6e4d1c), C (0xffe0a040), C (0xffffcf7a), juce::Colour() },  // meripihka (VT220)
    { C (0xff050a06), C (0xff22603a), C (0xff4fd36a), C (0xffb4ffc0), juce::Colour() },  // vihreä fosfori
    { C (0xff0a0a0a), C (0xff5a5a5a), C (0xffc8c8c8), C (0xffffffff), juce::Colour() },  // valkoinen
    { C (0xff2a2170), C (0xff5b4fb8), C (0xff9d93f0), C (0xffd8d2ff), juce::Colour() },  // C64
    // 80-luvun neon: pinkki, syaani, violetti, keltainen, vihreä, oranssi mustanvioletilla
    { C (0xff0c0614), C (0xff3a2a58), C (0xffd9ccf2), C (0xffffffff), juce::Colour(),
      { C (0xffff2fa8), C (0xff22e6ff), C (0xffb066ff), C (0xffffe14d), C (0xff3dff9a), C (0xffff8a3d) }, true },
    // Miami / vaporwave: pastellit tummalla turkoosilla
    { C (0xff071418), C (0xff1f4650), C (0xffcfeef0), C (0xffffffff), juce::Colour(),
      { C (0xffff71ce), C (0xff01cdfe), C (0xff05ffa1), C (0xffb967ff), C (0xfffffb96), C (0xffff9e7a) }, true },
    // vektorinäyttö: kylmä valkosininen, voimakas hehku
    { C (0xff020308), C (0xff1c2a44), C (0xffc8dcff), C (0xffffffff), juce::Colour(),
      { C (0xff9fd0ff), C (0xffffffff), C (0xff8cffd8), C (0xffffa0a0), C (0xffffe28a), C (0xffd0a8ff) }, true },
    // VGA / DOS: sininen pohja, 16-värin paletti
    { C (0xff0000a8), C (0xff5454fc), C (0xffa8a8a8), C (0xffffffff), juce::Colour(),
      { C (0xff54fcfc), C (0xfffcfc54), C (0xfffc54fc), C (0xff54fc54), C (0xfffc5454), C (0xffffffff) }, true },
    // Amiga Workbench 1.3: sininen, valkoinen, oranssi
    { C (0xff0055aa), C (0xff3a7fc4), C (0xffe8eef6), C (0xffffffff), juce::Colour(),
      { C (0xffff8800), C (0xffffffff), C (0xffffcc66), C (0xffa8d8ff), C (0xffff8800), C (0xffffffff) }, true },
    // Game Boy (DMG): neljä vihreää
    { C (0xff0f380f), C (0xff306230), C (0xff8bac0f), C (0xffc4dc5a), juce::Colour() },
    // Windows 3.1 "Hot Dog Stand": punainen, keltainen, musta, valkoinen (vitsi, kuten alkuperäinenkin)
    { C (0xffff0000), C (0xff000000), C (0xffffff00), C (0xffffffff), juce::Colour() },
    // CGA paletti 1: musta, syaani, magenta, valkoinen
    { C (0xff000000), C (0xff555555), C (0xffaaaaaa), C (0xffffffff), juce::Colour(),
      { C (0xffff55ff), C (0xff55ffff), C (0xffffffff), C (0xffff55ff), C (0xff55ffff), C (0xffffffff) }, true },
    // ZX Spectrum: musta pohja, kirkkaat perusvärit
    { C (0xff000000), C (0xff3a3a3a), C (0xffd7d7d7), C (0xffffffff), juce::Colour(),
      { C (0xffff3030), C (0xff00d7d7), C (0xffffff00), C (0xff00ff00), C (0xffff40ff), C (0xff4060ff) }, true },
    // TR-808: tumma harmaa paneeli, näppäinten punainen, oranssi, keltainen ja kermanvalkoinen
    { C (0xff1a1a1c), C (0xff4a4a4e), C (0xffd8d2c4), C (0xfffff8e8), juce::Colour(),
      { C (0xffe03a22), C (0xffef7a1a), C (0xfff2c81a), C (0xfff1ead8), C (0xffe03a22), C (0xffef7a1a) }, true },
    // LCD: vanhan samplerin vihertävänharmaa nestekidenäyttö, tumma teksti (vaalea teema)
    { C (0xffb4c2a0), C (0xff7f8e6c), C (0xff2c3a20), C (0xff0c1406), juce::Colour() },
    // Solarized dark: silmille lempeä, hillityt korostusvärit
    { C (0xff002b36), C (0xff2f5560), C (0xff93a1a1), C (0xfffdf6e3), juce::Colour(),
      { C (0xffd33682), C (0xff2aa198), C (0xff6c71c4), C (0xffb58900), C (0xff859900), C (0xffcb4b16) }, true },
    // Nord: viileä siniharmaa, pastellit
    { C (0xff2e3440), C (0xff4c566a), C (0xffd8dee9), C (0xffeceff4), juce::Colour(),
      { C (0xffb48ead), C (0xff88c0d0), C (0xff81a1c1), C (0xffebcb8b), C (0xffa3be8c), C (0xffd08770) }, true },
    // v0.43 CGA paletti 0 (kirkas): vihreä, punainen, keltainen; tummat ruskea, tummanvihreä ja tummanpunainen
    { C (0xff000000), C (0xff7a3d00), C (0xff55ff55), C (0xffffff55), juce::Colour(),
      { C (0xff55ff55), C (0xffff5555), C (0xffffff55), C (0xff55ff55), C (0xffff5555), C (0xffffff55) }, true },
};
static const char* kThemeNames[] = { "AMBER", "GREEN", "WHITE", "C64", "NEON", "MIAMI", "VECTOR", "VGA", "AMIGA", "GAME BOY",
                                     "HOT DOG", "CGA", "SPECTRUM", "TR-808", "LCD", "SOLAR", "NORD", "CGA 0" };
constexpr int kNumThemes = (int) (sizeof (kThemes) / sizeof (kThemes[0]));
static_assert (sizeof (kThemeNames) / sizeof (kThemeNames[0]) == (size_t) kNumThemes, "teemojen nimet");

std::unique_ptr<juce::PropertiesFile>& settings()
{
    static std::unique_ptr<juce::PropertiesFile> f;
    if (! f)
    {
        juce::PropertiesFile::Options o;
        o.applicationName = "Sid"; o.filenameSuffix = "settings"; o.folderName = "Sid";
        o.osxLibrarySubFolder = "Application Support";
        f = std::make_unique<juce::PropertiesFile> (o);
    }
    return f;
}
int& current()
{
    static int t = juce::jlimit (0, kNumThemes - 1, settings()->getIntValue ("theme", 0));
    return t;
}
} // namespace

int numThemes() { return kNumThemes; }
const char* themeName (int t) { return kThemeNames[juce::jlimit (0, kNumThemes - 1, t)]; }
int theme() { return current(); }
void setTheme (int t)
{
    current() = juce::jlimit (0, kNumThemes - 1, t);
    settings()->setValue ("theme", current());
    settings()->saveIfNeeded();
}
const Pal& base() { return kThemes[current()]; }
Pal area (int a)
{
    Pal t = base();
    if (! t.colored) return t;
    const auto ac = t.acc[(size_t) (((a % 6) + 6) % 6)];
    t.mid = ac;
    t.dim = ac.interpolatedWith (t.bg, 0.55f);
    t.bright = ac.interpolatedWith (juce::Colours::white, 0.55f);
    return t;
}
bool light() { return base().bg.getPerceivedBrightness() > 0.5f; }
void glowFrame (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour col, bool glow, float radius)
{
    if (glow)
        for (int i = 3; i >= 1; --i)
        {
            g.setColour (col.withAlpha (0.07f * (float) (4 - i)));
            g.drawRoundedRectangle (r, radius, 1.0f + 2.5f * (float) i);
        }
    g.setColour (col);
    g.drawRoundedRectangle (r, radius, 1.2f);
}
juce::Typeface::Ptr monoTypeface (bool medium)
{
    static auto reg = juce::Typeface::createSystemTypefaceFor (BinaryData::IBMPlexMonoRegular_ttf, BinaryData::IBMPlexMonoRegular_ttfSize);
    static auto med = juce::Typeface::createSystemTypefaceFor (BinaryData::IBMPlexMonoMedium_ttf, BinaryData::IBMPlexMonoMedium_ttfSize);
    return medium ? med : reg;
}
juce::Font mono (float h, bool medium) { return juce::Font (juce::FontOptions (monoTypeface (medium)).withHeight (h)); }
juce::Font title (float h)
{
    static auto t = juce::Typeface::createSystemTypefaceFor (BinaryData::VT323Regular_ttf, BinaryData::VT323Regular_ttfSize);
    return juce::Font (juce::FontOptions (t).withHeight (h));
}
} // namespace sd::ui
