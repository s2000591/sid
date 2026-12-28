#include "DigiPanel.h"

using namespace juce;
namespace ui = sd::ui;
using ui::setArea;
using ui::kKnob;
using ui::kLabel;

DigiPanel::DigiPanel (SidProcessor& p) : proc (p)
{
    gSet.setText ("DIGI: SAMPLES THROUGH THE VOLUME REGISTER ($D418)"); gSlots.setText ("SAMPLES (DROP FILES HERE)");
    setArea (gSet, 0); setArea (gSlots, 1);
    addAndMakeVisible (gSet); addAndMakeVisible (gSlots);
    auto& st = proc.apvts;
    ui::attach (src, *this, st, "digi_src", "Play from", "Off = no digis. Channel 4 = MIDI channel 4 plays the samples. Ch 4 + C2-G2 = also the keys C2-G2 on every channel, "
                                      "so you can play drums and arpeggios from one keyboard.");
    ui::attach (mode, *this, st, "digi_mode", "Channel 4 keys", "Kit = each key plays its own slot (C2 = slot 1, repeats every 8 keys). Pitched = all keys play one slot, C4 = original pitch.");
    ui::attach (rate, *this, st, "digi_rate", "Rate", "How often the volume register is written. C64 games used about 4-8 kHz: lower = rougher.");
    ui::attach (level, *this, st, "digi_level", "Level", "Lower levels use fewer of the 16 volume steps, so they also get dirtier.");
    ui::attach (slot, *this, st, "digi_slot", "Slot", "Pitched mode: which sample the keys play.");
    ui::attach (gate, *this, st, "digi_gate", "STOP ON NOTE OFF", "On = the sample stops when the key is released. Off = always plays to the end.");
    ui::attach (boost, *this, st, "digi_boost", "8580 DIGIBOOST", "The newer 8580 chip plays digis very quietly. This adds the classic fix: a constant voltage into the chip's audio input. No effect on the 6581.");
    help.setText ("The samples play next to the three voices and shake their volume, as on the real chip.", dontSendNotification);
    help.setFont (ui::mono (11.0f));
    addAndMakeVisible (help);
    for (int k = 0; k < sd::kDigiSlots; ++k)
    {
        auto sl = std::make_unique<DigiSlot> (proc, k);
        sl->onFiles = [this] (int first, const StringArray& f)
        {
            for (int i = 0; i < f.size() && first + i < sd::kDigiSlots; ++i) slots[(size_t) (first + i)]->load (File (f[i]));
        };
        addAndMakeVisible (*sl);
        slots.push_back (std::move (sl));
    }
    addAndMakeVisible (badge);
}
void DigiPanel::poll()
{
    const int s = proc.shownDigi.load();
    for (auto& sl : slots) sl->poll (s);
    slot.slider.setEnabled (mode.box.getSelectedItemIndex() == 1);
    boost.button.setEnabled (proc.apvts.getRawParameterValue ("model")->load() > 0.5f);
}
void DigiPanel::resized()
{
    auto r = getLocalBounds();
    auto a = r.removeFromTop (128);
    gSet.setBounds (a);
    badge.at (a.getRight() - 48, a.getY() + 2);
    auto in = a.reduced (16, 0).withTrimmedTop (22);
    auto col = in.removeFromLeft (180);
    placeChoice (src, col.removeFromTop (42));
    col.removeFromTop (4);
    placeChoice (mode, col.removeFromTop (42));
    in.removeFromLeft (24);
    int x = in.getX();
    for (auto* k : { &rate, &level, &slot }) { placeKnob (*k, x, in.getY()); x += kKnob + 14; }
    auto side = in.withTrimmedLeft (x - in.getX() + 14).withTrimmedRight (4);
    gate.button.setBounds (side.getX(), in.getY() + 6, side.getWidth(), 30);
    boost.button.setBounds (side.getX(), in.getY() + 42, side.getWidth(), 30);
    help.setBounds (a.getX() + 210, a.getBottom() - 24, a.getWidth() - 220, 16);
    r.removeFromTop (4);
    gSlots.setBounds (r);
    auto g = r.reduced (14, 0).withTrimmedTop (22).withTrimmedBottom (12);
    const int h = (g.getHeight() - 3 * 8) / 4, w = (g.getWidth() - 8) / 2;
    for (int k = 0; k < (int) slots.size(); ++k) slots[(size_t) k]->setBounds (g.getX() + (k % 2) * (w + 8), g.getY() + (k / 2) * (h + 8), w, h);
}
