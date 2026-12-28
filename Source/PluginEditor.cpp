#include "PluginEditor.h"
#include "Presets.h"

using namespace juce;
namespace ui = sd::ui;
using ui::setArea;
using ui::kKnob;
using ui::kLabel;

SidEditor::SidEditor (SidProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&look);
    for (int i = 0; i < 3; ++i)
    {
        panels[i] = std::make_unique<InstrPanel> (proc, i);
        addChildComponent (*panels[i]);
        tabs[i].setClickingTogglesState (false);
        tabs[i].onClick = [this, i] { selectInstr (i); };
        setArea (tabs[i], i);
        addAndMakeVisible (tabs[i]);
    }
    digiPanel = std::make_unique<DigiPanel> (proc);
    addChildComponent (*digiPanel);
    tabs[3].onClick = [this] { selectInstr (3); };
    setArea (tabs[3], 3);
    addAndMakeVisible (tabs[3]);
    beats = std::make_unique<BeatPanel> (proc);
    addChildComponent (*beats);
    tabs[4].setButtonText ("5  TRACKER");
    tabs[4].onClick = [this] { selectInstr (4); };
    addAndMakeVisible (tabs[4]);
    patterns = std::make_unique<PatternPanel>(proc);
    addChildComponent(*patterns);
    tabs[5].setButtonText("6  PATTERN");
    tabs[5].onClick=[this] { selectInstr(5); patterns->grabKeyboardFocus(); };
    addAndMakeVisible(tabs[5]);
    sidxPanel=std::make_unique<SidXPanel>(proc);
    addChildComponent(*sidxPanel);
    tabs[6].setButtonText("7  SID-X");
    tabs[6].onClick=[this] { selectInstr(6); };
    addAndMakeVisible(tabs[6]);
    for (auto* gr : { &gChip, &gPostA, &gPostB, &gEcho, &gOut, &gPlay, &gDirt, &gStereo }) addAndMakeVisible (*gr);
    gStereo.setText ("2SID STEREO");
    setArea (gStereo, 3);
    gDirt.setText ("DIRT (C64 AUDIO PATH)");
    setArea (gDirt, 2);
    gPlay.setText ("PLAY"); gChip.setText ("CHIP FILTER"); gPostA.setText ("FILTER A (POST)"); gPostB.setText ("FILTER B (POST)");
    gEcho.setText ("ECHO"); gOut.setText ("OUTPUT");
    setArea (gPlay, 0); setArea (gChip, 1); setArea (gPostA, 2); setArea (gPostB, 3); setArea (gEcho, 4); setArea (gOut, 5);

    choice ("mode", "Mode", "ARP: channel 2 plays instrument 2 (bass), channel 3 instrument 3 (lead), everything else instrument 1, "
                            "where all held keys are arpeggiated. SPLIT: like ARP, but keys below the split point play instrument 2. "
                            "POLY: instrument 1 polyphonic over 1-4 chips (3 voices each).");
    choice ("model", "Chip", "6581 = the original C64 chip: dirty, wild filter. 8580 = the C64C chip: cleaner, stronger combined waves.");
    choice ("video", "Clock", "PAL (Europe, 50 Hz frames) or NTSC (USA, 60 Hz frames). Changes the frame speed of tables and arpeggios.");
    choice ("quality", "Quality", "HQ = sinc resampling (best). Fast = lighter on the CPU.");
    choice ("combined", "Combined", "Strength of the combined waveforms (two or more waves at once).");
    knob ("chips", "Voices", "POLY mode: how many SID chips, 3 voices each (3-12 voices). Each chip costs about 5-7 % of one CPU core.");
    knob ("split", "Split", "SPLIT mode: keys below this note play instrument 2 (bass).");
    choice ("stereo", "Chip output", "Mono = as before. 2SID stereo = two chips, left and right. In ARP and SPLIT both play the same part slightly detuned, "
                                     "in POLY the chips are panned so chords spread (use 6 voices or more). Costs one more chip of CPU in ARP and SPLIT.");
    knob ("width", "Width", "2SID: how far apart the two chips are.");
    knob ("detune", "Detune", "2SID in ARP and SPLIT: tuning difference between the chips.");
    knob ("bend", "Bend", "Pitch bend range in semitones.");

    knob ("cutoff", "Cutoff", "The chip's filter cutoff (11 bits, 0-2047). Voices with FILTER on pass through it.");
    knob ("reso", "Reso", "Resonance, 0-15.");
    knob ("curve", "Curve", "Filter curve: on the 6581 chips differed a lot, this picks how bright your 'chip' is.");
    knob ("vol", "Volume", "Chip master volume 0-15.");
    toggle ("flp", "LP", "Low pass.");
    toggle ("fbp", "BP", "Band pass. LP + HP together = notch.");
    toggle ("fhp", "HP", "High pass.");

    for (int k = 0; k < 2; ++k)
    {
        const String px = k == 0 ? "fa_" : "fb_";
        choice ((px + "type").toRawUTF8(), "Type", "A filter from the Attic Workshop library after the chip (A, then B). Off = bypass.");
        knob ((px + "cut").toRawUTF8(), "Cutoff", "Cutoff.");
        knob ((px + "res").toRawUTF8(), "Reso", "Resonance.");
        knob ((px + "drive").toRawUTF8(), "Drive", "Drive.");
        knob ((px + "char").toRawUTF8(), "Char", "Character: used by SEM (LP-notch-HP), Z-plane (morph), Villapaita (acid) and Avaruusradio (babble).");
    }
    knob ("dirt_grit", "Grit", "The C64's output stage: asymmetric transistor drive. The chip itself is emulated exactly, "
                               "this is what the board around it did.");
    knob ("dirt_hum", "Hum", "50 Hz mains hum and buzz from the power supply, as on real C64 recordings.");
    knob ("dirt_noise", "Hiss", "Background noise of the audio path.");
    knob ("dirt_tone", "Tone", "Treble limit: TV speaker / RF modulator. Fully right = open.");
    knob ("dirt_crush", "Crush", "Bit and sample rate crusher: not a C64 thing, but a lo-fi YouTube-rip feel.");
    choice ("dly_time", "Time", "Echo time: note values follow the host tempo, frames are C64 frames.");
    knob ("dly_fb", "Feedback", "Echo feedback.");
    knob ("dly_mix", "Mix", "Echo mix. 0 = off.");
    knob ("dly_spread", "Ping-pong", "Above zero the echo bounces left and right.");
    knob ("gain", "Output", "Output level.");

    for (int i = 0; i < proc.getNumPrograms(); ++i) presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setTextWhenNothingSelected ("Presets");
    presetBox.setSelectedItemIndex (proc.getCurrentProgram(), dontSendNotification);
    presetBox.onChange = [this] { if (const int id = presetBox.getSelectedId(); id > 0) { proc.setCurrentProgram (id - 1); for (auto& pn : panels) pn->refreshTexts(); } };
    addAndMakeVisible (presetBox);
    addStepper (presetBox);

    for (int t = 0; t < ui::numThemes(); ++t) themeBox.addItem (ui::themeName (t), t + 1);
    themeBox.setSelectedItemIndex (ui::theme(), dontSendNotification);
    themeBox.setTooltip ("Colour theme. Saved on this computer, not in presets or projects.");
    themeBox.onChange = [this] { ui::setTheme (themeBox.getSelectedItemIndex()); applyTheme(); };
    addAndMakeVisible (themeBox);
    addStepper (themeBox);
    themeLabel.setText ("Theme", dontSendNotification);
    themeLabel.setFont (ui::mono (11.5f));
    addAndMakeVisible (themeLabel);

    status.setFont (ui::mono (13.0f, true));
    addAndMakeVisible (status);

    for (auto* b : { &nDigi, &nStereo, &nSplit, &nChipOut }) addAndMakeVisible (*b);

    selectInstr (0);
    setSize (1340, 836);
    applyTheme();
    startTimerHz (30);
}

SidEditor::~SidEditor() { setLookAndFeel (nullptr); }

sd::ui::Knob& SidEditor::knob (const char* pid, const String& label, const String& tip)
{
    auto k = std::make_unique<sd::ui::Knob>();
    ui::attach (*k, *this, proc.apvts, pid, label, tip);
    byId[pid] = &k->slider;
    knobs.push_back (std::move (k));
    return *knobs.back();
}
sd::ui::Toggle& SidEditor::toggle (const char* pid, const String& label, const String& tip)
{
    auto t = std::make_unique<sd::ui::Toggle>();
    ui::attach (*t, *this, proc.apvts, pid, label, tip);
    byId[pid] = &t->button;
    toggles.push_back (std::move (t));
    return *toggles.back();
}
sd::ui::Choice& SidEditor::choice (const char* pid, const String& label, const String& tip)
{
    auto c = std::make_unique<sd::ui::Choice>();
    ui::attach (*c, *this, proc.apvts, pid, label, tip);
    c->box.onChange = [this] { updateTabNames(); };
    byId[pid] = &c->box;
    choices.push_back (std::move (c));
    return *choices.back();
}

void SidEditor::addStepper (ComboBox& box)
{
    auto s = std::make_unique<Stepper>();
    s->box = &box;
    auto step = [b = &box] (int d)
    {
        const int n = b->getNumItems();
        if (n <= 0) return;
        const int cur = b->getSelectedItemIndex();
        b->setSelectedItemIndex (cur < 0 ? 0 : (cur + d + n) % n, sendNotificationSync);
    };
    s->prev.onClick = [step] { step (-1); };
    s->next.onClick = [step] { step (1); };
    s->prev.setTooltip ("Previous");
    s->next.setTooltip ("Next");
    addAndMakeVisible (s->prev);
    addAndMakeVisible (s->next);
    steppers.push_back (std::move (s));
}
void SidEditor::placeWithSteppers (ComboBox& box, Rectangle<int> r)
{
    for (auto& s : steppers)
        if (s->box == &box)
        {
            s->next.setBounds (r.removeFromRight (26));
            r.removeFromRight (3);
            s->prev.setBounds (r.removeFromRight (26));
            r.removeFromRight (4);
        }
    box.setBounds (r);
}

void SidEditor::selectInstr (int i)
{
    current = jlimit (0, 6, i);
    sidxPanel->setVisible(current==6);
    patterns->setVisible(current == 5);
    beats->setVisible (current == 4);
    digiPanel->setVisible (current == 3);
    for (int k = 0; k < 7; ++k)
    {
        if (k < 3) panels[k]->setVisible (k == current);
        tabs[k].setToggleState (k == current, dontSendNotification);
    }
    updateTabNames();
}

void SidEditor::updateTabNames()
{
    const int mode = roundToInt (proc.apvts.getRawParameterValue ("mode")->load());
    static const char* arpNames[] = { "1 MAIN / ARP", "2 BASS", "3 LEAD" };
    static const char* splitNames[] = { "1 \xc2\xb7 UPPER / ARP", "2 \xc2\xb7 LOWER / BASS", "3 LEAD" };
    static const char* polyNames[] = { "1 \xc2\xb7 POLY", "2 \xc2\xb7 (unused in POLY)", "3 \xc2\xb7 (unused in POLY)" };
    for (int k = 0; k < 3; ++k)
        tabs[k].setButtonText (String::fromUTF8 (mode == sd::mPoly ? polyNames[k] : mode == sd::mSplit ? splitNames[k] : arpNames[k]));
    if (auto* c = byId["chips"]) c->setEnabled (mode == sd::mPoly);
    if (auto* c = byId["split"]) c->setEnabled (mode == sd::mSplit);
    tabs[3].setButtonText (String::fromUTF8 (proc.apvts.getRawParameterValue ("digi_src")->load() > 0.5f ? "4 DIGI" : "4 DIGI"));
    const bool st = proc.apvts.getRawParameterValue ("stereo")->load() > 0.5f;
    if (auto* c = byId["width"]) c->setEnabled (st);
    if (auto* c = byId["detune"]) c->setEnabled (st && mode != sd::mPoly);
}

void SidEditor::applyTheme()
{
    themeBox.setSelectedItemIndex (ui::theme(), dontSendNotification);
    look.refresh();
    sendLookAndFeelChange();
    for (auto& pn : panels) pn->refreshTexts();
    repaint();
}

void SidEditor::paint (Graphics& g)
{
    const auto& p = ui::base();
    g.fillAll (p.bg);
    // otsikko
    const auto pa = ui::area (0);
    g.setFont (ui::title (46.0f));
    g.setColour (p.colored ? pa.mid : p.bright);
    g.drawText ("SID-X", 8, 2, 75, 46, Justification::centredLeft);
    g.setFont (ui::mono (11.5f));
    g.setColour (p.mid);
    g.drawText (String::fromUTF8 ("ARPEGGIO SYNTH \xc2\xb7 reSIDfp \xc2\xb7 v" SD_VERSION), 86, 10, 260, 14, Justification::centredLeft);
    g.drawText ("ATTIC WORKSHOP", 86, 26, 260, 14, Justification::centredLeft);
    g.setColour (p.dim);
    g.drawHorizontalLine (52, 8.0f, (float) getWidth() - 8.0f);
}

void SidEditor::resized()
{
    auto r = getLocalBounds();
    auto top = r.removeFromTop (52).reduced (8, 10);
    top.removeFromLeft (330);
    placeWithSteppers (presetBox, top.removeFromLeft (360));
    auto th = top.removeFromRight (240);
    themeLabel.setBounds (th.removeFromLeft (48));
    placeWithSteppers (themeBox, th);

    status.setBounds (r.removeFromBottom (28).reduced (14, 2));
    r.reduce (8, 4);

    // oikea sarake
    auto right = r.removeFromRight (520);
    r.removeFromRight (6);
    auto knobRow = [this] (Rectangle<int> area, std::initializer_list<const char*> ids, int gap)
    {
        int x = area.getX();
        for (auto* id : ids)
            for (auto& k : knobs)
                if (&k->slider == byId[id]) { placeKnob (*k, x, area.getY()); x += kKnob + gap; }
    };
    auto choiceOf = [this] (const char* id) -> sd::ui::Choice* { for (auto& c : choices) if (&c->box == byId[id]) return c.get(); return nullptr; };

    auto a = right.removeFromTop (150);
    gPlay.setBounds (a);
    {
        auto in = a.reduced (14, 0).withTrimmedTop (22).withTrimmedBottom (8);
        auto colA = in.removeFromLeft (120);
        if (auto* c = choiceOf ("mode")) placeChoice (*c, colA.removeFromTop (42));
        colA.removeFromTop (6);
        if (auto* c = choiceOf ("model")) placeChoice (*c, colA.removeFromTop (42));
        in.removeFromLeft (8);
        auto colB = in.removeFromLeft (100);
        if (auto* c = choiceOf ("video")) placeChoice (*c, colB.removeFromTop (42));
        colB.removeFromTop (6);
        if (auto* c = choiceOf ("quality")) placeChoice (*c, colB.removeFromTop (42));
        in.removeFromLeft (8);
        auto colC = in;
        auto cTop = colC.removeFromTop (42);
        if (auto* c = choiceOf ("combined")) placeChoice (*c, cTop.removeFromLeft (118));
        cTop.removeFromLeft (8);
        if (auto* c = choiceOf ("stereo")) placeChoice (*c, cTop);
        nChipOut.at (cTop.getRight() - 28, cTop.getY());
        colC.removeFromTop (2);
        knobRow (colC.withHeight (kKnob + kLabel), { "chips", "split", "bend" }, 24);
        nSplit.at (colC.getX() + kKnob + 24 + 46, colC.getY() + 2);
    }
    right.removeFromTop (4);

    a = right.removeFromTop (128);
    gChip.setBounds (a);
    {
        auto in = a.reduced (14, 0).withTrimmedTop (22);
        knobRow (in, { "cutoff", "reso", "curve", "vol" }, 8);
        auto side = in.withTrimmedLeft (4 * (kKnob + 8) + 2);
        int y = in.getY();
        for (auto* id : { "flp", "fbp", "fhp" })
        {
            byId[id]->setBounds (side.getX(), y, side.getWidth(), 26);
            y += 30;
        }
    }
    right.removeFromTop (4);
    a = right.removeFromTop (110);
    auto two = a.removeFromRight (162);
    a.removeFromRight (4);
    gStereo.setBounds (two);
    knobRow (two.reduced (18, 0).withTrimmedTop (22), { "width", "detune" }, 10);
    nStereo.at (two.getRight() - 40, two.getY() + 2);
    gDirt.setBounds (a);
    knobRow (a.reduced (14, 0).withTrimmedTop (22), { "dirt_grit", "dirt_hum", "dirt_noise", "dirt_tone", "dirt_crush" }, 8);
    right.removeFromTop (4);
    for (int k = 0; k < 2; ++k)
    {
        const String px = k == 0 ? "fa_" : "fb_";
        a = right.removeFromTop (112);
        (k == 0 ? gPostA : gPostB).setBounds (a);
        auto in = a.reduced (14, 0).withTrimmedTop (22);
        if (auto* c = choiceOf ((px + "type").toRawUTF8())) placeChoice (*c, in.removeFromLeft (130).withTrimmedTop (8).withHeight (42));
        in.removeFromLeft (8);
        knobRow (in, { (px + "cut").toRawUTF8(), (px + "res").toRawUTF8(), (px + "drive").toRawUTF8(), (px + "char").toRawUTF8() }, 6);
        right.removeFromTop (4);
    }
    a = right;
    auto echo = a.removeFromLeft (400);
    gEcho.setBounds (echo);
    {
        auto in = echo.reduced (14, 0).withTrimmedTop (22);
        if (auto* c = choiceOf ("dly_time")) placeChoice (*c, in.removeFromLeft (96).withTrimmedTop (8).withHeight (42));
        in.removeFromLeft (6);
        knobRow (in, { "dly_fb", "dly_mix", "dly_spread" }, 14);
    }
    a.removeFromLeft (4);
    gOut.setBounds (a);
    knobRow (a.reduced (14, 0).withTrimmedTop (22), { "gain" }, 0);
    // vasen: välilehdet ja soitinpaneeli
    auto tabRow = r.removeFromTop (34);
    const int tw = (tabRow.getWidth() - 36) / 7;
    for (int k = 0; k < 7; ++k) tabs[k].setBounds (tabRow.getX() + k * (tw + 6), tabRow.getY(), tw, 30);
    r.removeFromTop (4);
    for (auto& pn : panels) pn->setBounds (r);
    digiPanel->setBounds (r);
    beats->setBounds (r);
    patterns->setBounds(r);
    sidxPanel->setBounds(r);
    nDigi.at (tabs[3].getRight() - 33, tabs[3].getY() + 2);
}

void SidEditor::timerCallback()
{
    if (proc.getCurrentProgram() != lastProgram)
    {
        lastProgram = proc.getCurrentProgram();
        presetBox.setSelectedItemIndex (lastProgram, dontSendNotification);
    }
    std::array<String, 6> texts;
    for (int i = 0; i < 3; ++i) { texts[(size_t) i * 2] = proc.getText (i, true) + proc.textError (i, true) + proc.getTextK (i, 2) + proc.textErrorK (i, 2); texts[(size_t) i * 2 + 1] = proc.getText (i, false) + proc.textError (i, false) + "\n" + proc.getTextK (i, 3) + "\n" + proc.getTextK (i, 4); }
    if (texts != lastTexts) { lastTexts = texts; for (auto& pn : panels) pn->refreshTexts(); }
    updateTabNames();
    if (current < 3) panels[current]->pollSteps();
    else if (current == 3) digiPanel->poll();
    else if (current == 4) beats->poll();
    else if(current==5) patterns->poll();

    // tila: soivat äänet ja pohjassa olevat nuotit
    const int mode = roundToInt (proc.apvts.getRawParameterValue ("mode")->load());
    String s = proc.songCursor.load() >= 0 ? "PATTERN " : mode == sd::mPoly ? "VOICES " : "V1/V2/V3 ";
    const int nv = proc.shownVoices.load();
    for (int v = 0; v < nv; ++v)
    {
        const int n = proc.shownNote[(size_t) v].load();
        s << (v > 0 ? " " : "") << (n >= 0 ? sd::noteName (n).paddedRight (' ', 3) : String ("---"));
    }
    if (mode != sd::mPoly && proc.songCursor.load() < 0)
    {
        s << String::fromUTF8 ("   \xc2\xb7   HELD ");
        const int hn = proc.shownHeldN.load();
        if (hn == 0) s << "-";
        for (int i = 0; i < hn && i < 16; ++i) s << sd::noteName (proc.shownHeld[(size_t) i].load()) << " ";
    }
    if (s != lastStatus) { lastStatus = s; status.setText (s, dontSendNotification); }
    status.setColour (Label::textColourId, ui::base().bright);
}

juce::AudioProcessorEditor* SidProcessor::createEditor() { return new SidEditor (*this); }
