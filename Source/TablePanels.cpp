#include "TablePanels.h"

using namespace juce;
namespace ui = sd::ui;

// ===============================================================================================================
StepStrip::StepStrip() { setTooltip ("The table step by step: the playing step lights up, the line on top marks the loop. Click a step to select it in the text above."); }

void StepStrip::setCells (std::vector<Cell> c, int loopStart) { cells = std::move (c); loop = loopStart; playing = -1; repaint(); }

// kaikilla taulukoilla on samat kentät: askeleet, silmukka ja askeleen paikka tekstissä
template <typename Table>
static void fillStrip (StepStrip& strip, const Table& t, const String& text)
{
    std::vector<StepStrip::Cell> c;
    for (int i = 0; i < t.count; ++i)
    {
        const auto& s = t.steps[(size_t) i];
        c.push_back ({ text.substring (s.src, s.src + s.srcLen).toUpperCase().upToFirstOccurrenceOf ("X", false, false), s.src, s.srcLen, s.repeat });
    }
    strip.setCells (std::move (c), t.loop);
}
void StepStrip::setWave (const String& text) { fillStrip (*this, sd::parseTable (text.toStdString()), text); }
void StepStrip::setFilter (const String& text) { fillStrip (*this, sd::parseFilterTable (text.toStdString()), text); }
void StepStrip::setPulse (const String& text) { fillStrip (*this, sd::parsePulseTable (text.toStdString()), text); }
void StepStrip::setPlaying (int step) { if (step != playing) { playing = step; repaint(); } }

float StepStrip::cellWidth() const { return cells.empty() ? 0.0f : jmin (64.0f, (float) getWidth() / (float) cells.size()); }

void StepStrip::paint (Graphics& g)
{
    const auto p = ui::palOf (*this);
    if (cells.empty())
    {
        g.setColour (p.dim);
        g.setFont (ui::mono (11.0f));
        g.drawText ("empty table: write steps above or press a button below", getLocalBounds(), Justification::centredLeft, false);
        return;
    }
    const float w = cellWidth(), top = 4.0f, h = (float) getHeight() - top;
    for (size_t i = 0; i < cells.size(); ++i)
    {
        const auto& c = cells[i];
        const bool on = (int) i == playing;
        const auto r = Rectangle<float> ((float) i * w, top, w, h).reduced (w > 12 ? 1.5f : 0.5f, 0.5f);
        g.setColour (on ? p.bright : ui::panelOf (p));
        g.fillRoundedRectangle (r, 2.0f);
        g.setColour (on ? p.bright : p.dim);
        g.drawRoundedRectangle (r, 2.0f, 1.0f);
        if (w < 20) continue;   // pitkä taulukko: pelkät ruudut
        g.setColour (on ? p.bg : p.bright);
        const bool rep = c.repeat > 1 && h > 24;
        g.setFont (ui::mono (jmin (12.0f, w * 0.27f + 2.0f), true));
        g.drawFittedText (c.text.isEmpty() ? "*" : c.text, r.toNearestInt().withTrimmedBottom (rep ? 9 : 0), Justification::centred, 1, 0.7f);
        if (rep)
        {
            g.setColour (on ? p.bg : p.mid);
            g.setFont (ui::mono (9.0f));
            g.drawText ("x" + String (c.repeat), r.toNearestInt().removeFromBottom (11), Justification::centred, false);
        }
    }
    if (loop >= 0)
    {
        const float x0 = (float) loop * w + 1.5f, x1 = (float) cells.size() * w - 1.5f;
        g.setColour (p.mid);
        g.fillRect (x0, 0.5f, x1 - x0, 1.5f);
        g.fillRect (x0, 0.5f, 1.5f, top);
        g.fillRect (x1 - 1.5f, 0.5f, 1.5f, top);
    }
}
void StepStrip::mouseDown (const MouseEvent& e)
{
    if (cells.empty() || onPick == nullptr) return;
    const int i = (int) ((float) e.x / cellWidth());
    if (isPositiveAndBelow (i, (int) cells.size())) onPick (cells[(size_t) i].src, cells[(size_t) i].len);
}

// ===============================================================================================================
DigiSlot::DigiSlot (SidProcessor& p, int index) : proc (p), idx (index)
{
    ui::setArea (*this, index % 6);
    play.setTooltip ("Hear this sample through the chip.");
    open.setTooltip ("Load a WAV, AIFF, FLAC, OGG or MP3 (first 4 seconds). You can also drop files on the slot: several files fill the next slots too.");
    reset.setTooltip ("Back to the built-in drum.");
    play.onClick = [this] { proc.auditionDigi (idx); };
    open.onClick = [this]
    {
        SafePointer<DigiSlot> safe (this);   // MSVC ei osaa tehdä tätä sisemmän lambdan kaappauksessa
        chooser = std::make_unique<FileChooser> ("Load a sample", File(), "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3");
        chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::canSelectMultipleItems,
                              [safe] (const FileChooser& fc)
                              {
                                  if (safe == nullptr) return;
                                  StringArray f;
                                  for (auto& x : fc.getResults()) f.add (x.getFullPathName());
                                  if (! f.isEmpty() && safe->onFiles) safe->onFiles (safe->idx, f);
                              });
    };
    reset.onClick = [this] { error = {}; proc.clearDigi (idx); };
    for (auto* b : { &play, &open, &reset }) addAndMakeVisible (b);
    poll (-1);
}
bool DigiSlot::load (const File& f)
{
    error = {};
    const bool ok = proc.loadDigi (idx, f, error);
    repaint();
    return ok;
}
void DigiSlot::filesDropped (const StringArray& f, int, int) { drag = false; repaint(); if (onFiles) onFiles (idx, f); }

void DigiSlot::poll (int playingSlot)
{
    const auto s = proc.digiSample (idx);
    const bool on = playingSlot == idx;
    if (s == shown && on == lit) return;
    shown = s; lit = on;
    reset.setEnabled (! proc.digiIsFactory (idx));
    repaint();
}
void DigiSlot::resized()
{
    auto r = getLocalBounds().reduced (8, 6).removeFromBottom (22);
    reset.setBounds (r.removeFromRight (56)); r.removeFromRight (4);
    open.setBounds (r.removeFromRight (52)); r.removeFromRight (4);
    play.setBounds (r.removeFromRight (52));
}
void DigiSlot::paint (Graphics& g)
{
    const auto p = ui::palOf (*this);
    const auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (ui::panelOf (p));
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (lit || drag ? p.bright : p.dim);
    g.drawRoundedRectangle (r, 3.0f, lit || drag ? 2.0f : 1.0f);

    auto in = getLocalBounds().reduced (8, 6);
    auto bottom = in.removeFromBottom (22);
    auto head = in.removeFromTop (15);
    g.setFont (ui::mono (12.0f, true));
    g.setColour (p.mid);
    g.drawText (String (idx + 1) + "  " + sd::noteName (sd::kDigiBaseNote + idx), head.removeFromLeft (46), Justification::centredLeft, false);
    g.setColour (p.bright);
    if (shown) g.drawText (String::fromUTF8 (shown->name.c_str()), head, Justification::centredLeft, true);
    if (error.isNotEmpty())
    {
        g.setColour (Colour (0xffff6060));
        g.setFont (ui::mono (10.5f));
        g.drawFittedText ("! " + error, bottom.withTrimmedRight (174), Justification::centredLeft, 2, 0.8f);
    }
    else if (shown)
    {
        g.setColour (p.mid);
        g.setFont (ui::mono (10.5f));
        g.drawText (String ((double) shown->data.size() / shown->rate, 2) + " s", bottom, Justification::centredLeft, false);
    }
    if (shown == nullptr || shown->data.empty()) return;
    // aalto 16 tasossa, kuten piiri sen soittaa
    in.reduce (0, 4);
    const auto& d = shown->data;
    const int w = in.getWidth();
    const float h = (float) in.getHeight(), lvl = h / 15.0f;
    g.setColour (lit ? p.bright : p.mid);
    for (int x = 0; x < w; ++x)
    {
        const size_t a = (size_t) x * d.size() / (size_t) w, b = jmax (a + 1, (size_t) (x + 1) * d.size() / (size_t) w);
        int lo = 127, hi = -127;
        for (size_t k = a; k < b && k < d.size(); ++k) { lo = jmin (lo, (int) d[k]); hi = jmax (hi, (int) d[k]); }
        const auto q = [] (int v) { return (float) roundToInt (7.5f + 7.5f * (float) v / 127.0f); };
        const float y0 = (float) in.getBottom() - q (hi) * lvl, y1 = (float) in.getBottom() - q (lo) * lvl;
        g.fillRect ((float) (in.getX() + x), y0 - 0.5f, 1.0f, jmax (1.0f, y1 - y0));
    }
}
