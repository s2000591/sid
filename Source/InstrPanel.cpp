#include "InstrPanel.h"

using namespace juce;
namespace ui = sd::ui;
using ui::setArea;
using ui::kKnob;
using ui::kLabel;

InstrPanel::InstrPanel (SidProcessor& p, int index) : proc (p), idx (index), desk (p, index)
{
    for (auto* gr : { &gWave, &gEnv, &gPulse, &gPitch, &gArp, &gVib, &gTable }) addAndMakeVisible (*gr);
    gWave.setText ("WAVEFORM"); gEnv.setText ("ENVELOPE (ADSR 0-15)"); gPulse.setText ("PULSE WIDTH");
    gPitch.setText ("PITCH"); gArp.setText ("ARPEGGIO"); gVib.setText ("VIBRATO & FILTER ENV"); gTable.setText ("WAVE, FILTER & PULSE TABLES (50 Hz)");
    setArea (gWave, 0); setArea (gEnv, 1); setArea (gPulse, 2); setArea (gPitch, 3); setArea (gArp, 4); setArea (gVib, 5); setArea (gTable, 0);

    toggle ("tri", "TRI", "Triangle wave. Several waves at once = the SID's combined (AND) waveforms.");
    toggle ("saw", "SAW", "Sawtooth wave.");
    toggle ("pul", "PULSE", "Pulse wave. Width and the classic PWM sweep in PULSE WIDTH.");
    toggle ("noi", "NOISE", "Noise. Pitch changes the noise colour: high notes hiss, low notes rumble.");
    toggle ("ring", "RING", "Ring modulation with the neighbouring voice (voice 1 by 3, 2 by 1, 3 by 2). Needs the triangle wave.");
    toggle ("sync", "SYNC", "Hard sync to the neighbouring voice (voice 1 to 3, 2 to 1, 3 to 2).");
    toggle ("filt", "FILTER", "Route this voice through the chip's filter (CHIP FILTER on the right).");
    toggle ("hr", "HARD RESTART", "Hard restart like C64 music routines: the envelope is zeroed for a moment before every new note, "
                                  "so every attack is identical (avoids the SID's ADSR bug). Off = the real chip's bug: repeated notes often start late and softer.");
    toggle ("hrtest", "TEST", "With HARD RESTART: also set the SID's test bit for a moment, which resets the oscillator. "
                              "Every note starts from exactly the same phase - a sharper, more machine-like attack "
                              "(used by Huelsbeck in about half of his notes and by Laxity in all of them).");
    toggle ("pwmirror", "PW MIR", "2SID stereo in ARP or SPLIT: mirror the second chip's pulse width around 50%.");
    toggle ("vibtri", "TRI VIB", "Triangle vibrato in SID frequency units, clocked once per video frame. Off = sine in semitones.");
    toggle ("legato", "LEGATO", "Mono voices: a new note while another is held slides/changes pitch without a new attack.");

    knob ("a", "Attack", "Attack, 0-15 as on the SID (0 = 2 ms ... 15 = 8 s).");
    knob ("d", "Decay", "Decay, 0-15 (0 = 6 ms ... 15 = 24 s).");
    knob ("s", "Sustain", "Sustain level, 0-15.");
    knob ("r", "Release", "Release, 0-15 (0 = 6 ms ... 15 = 24 s).");

    knob ("pw", "Width", "Pulse width. With a sweep this is where every note starts.");
    knob ("pwsweep", "Sweep", "PWM: how much the width moves every frame (50 times a second). Small values = slow moan, big = buzz.");
    knob ("pwmin", "Min", "Lowest width for the sweep.");
    knob ("pwmax", "Max", "Highest width for the sweep.");
    choice ("pwmode", "Sweep mode", "Bounce = back and forth between min and max (the classic). Loop = up, then jump back to min.");
    choice ("pwnote", "New note", "Restart = every note starts from Width (Tel, Galway, Huelsbeck: each note opens the same way). "
                                  "Keep running = the width carries on from note to note (Hubbard), so every note sounds a little different.");

    knob ("oct", "Octave", "Transpose in octaves.");
    knob ("fine", "Fine", "Fine tune in cents.");
    knob ("glide", "Glide", "Portamento time for mono voices.");
    knob ("sweep", "P.Sweep", "Pitch sweep in semitones per second from the note start (drums, zaps, dives).");
    knob ("scoop", "Scoop", "Every new attack starts this many semitones off and slides to the note: -2 is Jeroen Tel's yowl. "
                            "Takes the Glide time, or a quarter of a second when Glide is 0.");

    choice ("arp", "Mode", "Held notes = every held key is arpeggiated (play a chord). Chord = one key plays the chord below "
                           "(write intervals like 0 4 7 or tracker style J47). Off = play a single base pitch per voice. The Desk ARP lane can still transpose it. "
                           "The arpeggio only changes pitch: no new attack, exactly like on the C64.");
    choice ("arpspeed", "Speed", "Frames = steps at the C64's 50 Hz screen rate (1 frame = the classic fast arp). "
                                 "Note values follow the host tempo.");
    choice ("arpdir", "Order", "Order of the arpeggio notes.");
    knob ("arpoct", "Octaves", "Repeat the arpeggio over this many octaves.");

    knob ("vibdepth", "Depth", "Vibrato depth in semitones. The mod wheel adds more.");
    knob ("vibrate", "Rate", "Vibrato speed.");
    knob ("vibdelay", "Delay", "Vibrato starts after this delay, like in C64 tunes.");
    knob ("fenv", "F.Env", "On each note, push the chip filter cutoff by this much, then glide back (voice must have FILTER on).");
    knob ("fenvtime", "F.Time", "How long the filter push takes to return.");
    choice ("vel", "Velocity", "What key velocity does. Off = nothing, like the C64. Sustain = soft notes hold quieter. "
                               "Filter env = hard notes push the filter further (needs F.Env and FILTER).");
    knob ("tblspeed", "Speed", "Frames per wave step and linked tables. Override pulse and filter on DESK.");

    // valmiit taulukot yhdellä napilla (korvaavat kentän sisällön)
    struct Ex { const char* name; const char* table; const char* tip; };
    static const Ex ex[] = {
        { "KICK", "N=84 P=50 P=45 P=41 P=38 P=36 P=34 T=33 T=32 |T=31", "Noise click, then a pulse dropping in pitch (fixed notes: any key plays the same drum)." },
        { "SNARE", "N=92 P=52 P=48 N=88 N=86 N=84 |N=82", "Pulse body and a noise tail." },
        { "HAT", "N=110 |N=106", "Short high noise. Use a short decay." },
        { "PLUCK", "N+24 |*", "One frame of noise two octaves up, then the waveform buttons: the classic C64 lead attack." },
        { "BASS PUNCH", "P-12 |*", "One frame an octave down for a thicker attack." },
        { "OCT FLUTTER", "|*+0 *+12", "Table arpeggio: note and octave every frame (works on every voice, also in POLY)." },
        { "J47 TABLE", "|*+0 *+4 *+7", "Major chord arpeggio written in the table instead of held keys." },
        { "CLEAR", "", "Empty table: only the waveform buttons, no pitch steps." } };
    for (auto& e : ex)
    {
        auto b = std::make_unique<TextButton> (e.name);
        b->setTooltip (String (e.tip) + (e.table[0] ? "\n" + String (e.table) : String()));
        const String t = e.table;
        b->onClick = [this, t] { tableEdit.setText (t, true); };
        b->getProperties().set ("area", 0);
        addAndMakeVisible (*b);
        examples.push_back (std::move (b));
    }

    chordLabel.setText ("Chord", dontSendNotification);
    chordLabel.setFont (ui::mono (11.5f));
    addAndMakeVisible (chordLabel);
    chordEdit.setFont (ui::mono (15.0f, true));
    chordEdit.setTooltip ("Intervals for Chord mode, e.g. 0 4 7, 0 3 7 10 12 - or tracker shorthand: J47 (major), J37 (minor), 0A47, 047.");
    chordEdit.onTextChange = [this] { proc.setText (idx, false, chordEdit.getText()); };
    addAndMakeVisible (chordEdit);
    chordError.setFont (ui::mono (11.0f));
    addAndMakeVisible (chordError);

    tableEdit.setFont (ui::mono (15.0f, true));
    tableEdit.setTooltip ("Steps run 50 times a second (Table speed slows it down). Each step: wave letters + pitch.\n"
                          "T S P N = tri saw pulse noise, R = ring, Y = sync, * = the WAVEFORM buttons, 0 = silent, - = gate off.\n"
                          "+n / -n = semitones from the played note, =n = fixed MIDI note (drums). xN = hold N steps. "
                          "| = loop start. Examples: kick N=84 P=48 P=40 P=36 | pluck N+24 * | octave flutter |*+0 *+12");
    tableEdit.onTextChange = [this] { proc.setText (idx, true, tableEdit.getText()); };
    addAndMakeVisible (tableEdit);
    tableHelp.setText (String::fromUTF8 ("T S P N = tri saw pulse noise \xc2\xb7 R ring \xc2\xb7 Y sync \xc2\xb7 * = buttons \xc2\xb7 "
                                         "+n/-n semitones \xc2\xb7 =n fixed note \xc2\xb7 xN hold \xc2\xb7 | loop \xc2\xb7 - gate off"),
                       dontSendNotification);
    tableHelp.setFont (ui::mono (11.0f));
    addAndMakeVisible (tableHelp);
    tableError.setFont (ui::mono (11.5f, true));
    addAndMakeVisible (tableError);

    // suodintaulukko
    ftableLabel.setText ("FILTER TABLE", dontSendNotification);
    ftableLabel.setFont (ui::mono (11.5f, true));
    addAndMakeVisible (ftableLabel);
    ftableEdit.setFont (ui::mono (15.0f, true));
    ftableEdit.setTooltip ("Moves the chip filter while the note plays, at the table speed (voice needs FILTER on). Starts from the "
                           "Cutoff knob. Steps: L B H = low/band/high pass (combine: LB), =n sets cutoff (0-2047), +n / -n moves it "
                           "every tick (use xN for a sweep), Rn = resonance 0-15, | = loop start.\n"
                           "Examples: sweep down =1800 -40x30 | wah |+30x12 -30x12 | zap =2047 -200x8 =300");
    ftableEdit.onTextChange = [this] { proc.setTextK (idx, 2, ftableEdit.getText()); };
    addAndMakeVisible (ftableEdit);
    ftableHelp.setText (String::fromUTF8 ("LBH mode  =n set  +n/-n move  xN  Rn reso  | loop"),
                        dontSendNotification);
    ftableHelp.setFont (ui::mono (11.0f));
    addAndMakeVisible (ftableHelp);
    ftableError.setFont (ui::mono (11.5f, true));
    addAndMakeVisible (ftableError);
    {
        struct Ex { const char* name; const char* t; const char* tip; };
        static const Ex fx[] = {
            { "SWEEP", "L=1900 -90x6 -25x20 |=380", "Fast drop, then a slower one: classic bass and lead pluck." },
            { "WAH", "LB=400 |+40x18 -40x18", "Up and down forever: a wah / LFO, like Laxity's ever-moving filter." },
            { "ZAP", "L=2000 -180x6 =700 |-4x50 +4x50", "Laser zap at the start, then a slow wobble." },
            { "OPEN", "L=150 +30x40 |=1350", "Starts closed and opens: swells and pads." },
            { "HP", "H=200 +12x60 |BH+6x40 -6x40", "High pass rising, thin and hollow." },
            { "CLEAR", "", "No filter table: the Cutoff knob and Filter env only." } };
        for (auto& e : fx)
        {
            auto b = std::make_unique<TextButton> (e.name);
            b->setTooltip (String (e.tip) + (e.t[0] ? "\n" + String (e.t) : String()));
            const String t = e.t;
            b->onClick = [this, t] { ftableEdit.setText (t, true); };
            b->getProperties().set ("area", 1);
            addAndMakeVisible (*b);
            fexamples.push_back (std::move (b));
        }
    }

    // pulssitaulukko
    ptableLabel.setText ("PULSE TABLE", dontSendNotification);
    ptableLabel.setFont (ui::mono (11.5f, true));
    addAndMakeVisible (ptableLabel);
    ptableEdit.setFont (ui::mono (15.0f, true));
    ptableEdit.setTooltip ("Moves the pulse width from the start of each note, at the table speed. Starts from the Width knob. "
                           "Steps: =n sets the width (0-4095, 2048 = square), +n / -n moves it every tick, xN repeats, | = loop start.\n"
                           "Without a loop the Sweep knobs carry on from where the table ends: write the fast opening here and let "
                           "Sweep, Min and Max do the slow part. Example (Cybernoid): +192x2 +160x2 +80x12");
    ptableEdit.onTextChange = [this] { proc.setTextK (idx, 3, ptableEdit.getText()); };
    addAndMakeVisible (ptableEdit);
    ptableHelp.setText ("=n set 0-4095  +n/-n move  xN  | loop  then Sweep", dontSendNotification);
    ptableHelp.setFont (ui::mono (11.0f));
    addAndMakeVisible (ptableHelp);
    ptableError.setFont (ui::mono (11.5f, true));
    addAndMakeVisible (ptableError);
    {
        struct Ex { const char* name; const char* t; const char* tip; };
        static const Ex px[] = {
            { "MIAOW", "+192x2 +160x2 +80x12", "Opens fast, then the Sweep knobs take over: Jeroen Tel's lead (Cybernoid)." },
            { "OPEN", "+96x3 +64x3 +32x3", "A softer opening (Hawkeye)." },
            { "SLOW", "+70x20", "A long steady opening before the sweep (Galway, Ocean Loader 2). Start from a thin Width." },
            { "WOBBLE", "|+60x16 -60x16", "Loops forever, so the Sweep knobs are not used." },
            { "CLEAR", "", "No pulse table: Width and the Sweep knobs only." } };
        for (auto& e : px)
        {
            auto b = std::make_unique<TextButton> (e.name);
            b->setTooltip (String (e.tip) + (e.t[0] ? "\n" + String (e.t) : String()));
            const String t = e.t;
            b->onClick = [this, t] { ptableEdit.setText (t, true); };
            b->getProperties().set ("area", 2);
            addAndMakeVisible (*b);
            pexamples.push_back (std::move (b));
        }
    }
    pulseSteps.onPick = [this] (int a, int n) { ptableEdit.grabKeyboardFocus(); ptableEdit.setHighlightedRegion ({ a, a + n }); };
    setArea (pulseSteps, 2);
    addAndMakeVisible (pulseSteps);
    ptableEdit.getProperties().set ("area", 2);
    for (auto* b : { &nPulse, &nPwNote, &nScoop }) addAndMakeVisible (*b);

    waveSteps.onPick = [this] (int a, int n) { tableEdit.grabKeyboardFocus(); tableEdit.setHighlightedRegion ({ a, a + n }); };
    filterSteps.onPick = [this] (int a, int n) { ftableEdit.grabKeyboardFocus(); ftableEdit.setHighlightedRegion ({ a, a + n }); };
    setArea (waveSteps, 0); setArea (filterSteps, 1);
    addAndMakeVisible (waveSteps);
    addAndMakeVisible (filterSteps);
    addAndMakeVisible (nSteps);
    addAndMakeVisible (nVel);

    for (auto* c : std::initializer_list<Component*> { &chordEdit, &tableEdit }) c->getProperties().set ("area", 4);
    ftableEdit.getProperties().set ("area", 1);
    addAndMakeVisible (openDesk);
    addChildComponent (desk);
    openDesk.onClick = [this] { desk.refresh(); desk.setVisible (true); desk.toFront (false); };
    desk.close.onClick = [this] { desk.setVisible (false); refreshTexts(); refreshEnablement(); };
    refreshTexts();
}

sd::ui::Knob& InstrPanel::knob (const char* name, const String& label, const String& tip)
{
    auto k = std::make_unique<Knob>();
    ui::attach (*k, *this, proc.apvts, sd::ip (idx, name), label, tip);
    byName[name] = &k->slider;
    knobs.push_back (std::move (k));
    return *knobs.back();
}
sd::ui::Toggle& InstrPanel::toggle (const char* name, const String& label, const String& tip)
{
    auto t = std::make_unique<Toggle>();
    ui::attach (*t, *this, proc.apvts, sd::ip (idx, name), label, tip);
    byName[name] = &t->button;
    toggles.push_back (std::move (t));
    return *toggles.back();
}
sd::ui::Choice& InstrPanel::choice (const char* name, const String& label, const String& tip)
{
    auto c = std::make_unique<Choice>();
    ui::attach (*c, *this, proc.apvts, sd::ip (idx, name), label, tip);
    c->box.onChange = [this] { refreshEnablement(); };
    byName[name] = &c->box;
    choices.push_back (std::move (c));
    return *choices.back();
}

void InstrPanel::refreshTexts()
{
    desk.refresh();
    const auto t = proc.getText (idx, true), c = proc.getText (idx, false), ftx = proc.getTextK (idx, 2);
    if (! ftableEdit.hasKeyboardFocus (true) && ftableEdit.getText() != ftx) ftableEdit.setText (ftx, false);
    if (t != shownWave) { shownWave = t; waveSteps.setWave (t); }
    if (ftx != shownFilter) { shownFilter = ftx; filterSteps.setFilter (ftx); }
    const auto ptx = proc.getTextK (idx, 3);
    if (! ptableEdit.hasKeyboardFocus (true) && ptableEdit.getText() != ptx) ptableEdit.setText (ptx, false);
    if (ptx != shownPulse) { shownPulse = ptx; pulseSteps.setPulse (ptx); }
    const auto pe = proc.textErrorK (idx, 3);
    ptableHelp.setVisible (pe.isEmpty());
    ptableError.setText (pe.isEmpty() ? String() : "! " + pe, dontSendNotification);
    ptableError.setColour (Label::textColourId, Colour (0xffff6060));
    const auto fe = proc.textErrorK (idx, 2);
    ftableHelp.setVisible (fe.isEmpty());
    tableHelp.setVisible (proc.textErrorK (idx, 0).isEmpty());
    ftableError.setText (fe.isEmpty() ? String() : "! " + fe, dontSendNotification);
    ftableError.setColour (Label::textColourId, Colour (0xffff6060));
    if (! tableEdit.hasKeyboardFocus (true) && tableEdit.getText() != t) tableEdit.setText (t, false);
    if (! chordEdit.hasKeyboardFocus (true) && chordEdit.getText() != c) chordEdit.setText (c, false);
    const auto te = proc.textError (idx, true), ce = proc.textError (idx, false);
    tableError.setText (te.isEmpty() ? String() : "! " + te, dontSendNotification);
    chordError.setText (ce.isEmpty() ? String() : "! " + ce, dontSendNotification);
    tableError.setColour (Label::textColourId, Colour (0xffff6060));
    chordError.setColour (Label::textColourId, Colour (0xffff6060));
    refreshEnablement();
}

void InstrPanel::pollSteps()
{
    desk.poll();
    waveSteps.setPlaying (proc.shownTable[(size_t) idx].load());
    filterSteps.setPlaying (proc.shownFilter[(size_t) idx].load());
    pulseSteps.setPlaying (proc.shownPulse[(size_t) idx].load());
}

void InstrPanel::refreshEnablement()
{
    const int arp = roundToInt (proc.apvts.getRawParameterValue (sd::ip (idx, "arp"))->load());
    chordEdit.setEnabled (arp == sd::aChord);
    chordEdit.setAlpha (arp == sd::aChord ? 1.0f : 0.45f);
    byName["arpspeed"]->setEnabled (arp != sd::aOff || proc.getTextK (idx, 4).isNotEmpty());
    for (const char* n : { "arpdir", "arpoct" }) if (auto* c = byName[n]) c->setEnabled (arp != sd::aOff);
    const int pwm = roundToInt (proc.apvts.getRawParameterValue (sd::ip (idx, "pwmode"))->load());
    for (const char* n : { "pwsweep", "pwmin", "pwmax" }) if (auto* c = byName[n]) c->setEnabled (pwm != sd::pwOff);
}

void InstrPanel::resized()
{
    auto r = getLocalBounds();
    auto knobRow = [this] (Rectangle<int> area, std::initializer_list<const char*> names, int gap)
    {
        int x = area.getX();
        for (auto* n : names)
            for (auto& k : knobs)
                if (&k->slider == byName[n]) { placeKnob (*k, x, area.getY()); x += kKnob + gap; }
    };
    auto choiceOf = [this] (const char* n) -> Choice* { for (auto& c : choices) if (&c->box == byName[n]) return c.get(); return nullptr; };
    auto btn = [this] (const char* n) { return dynamic_cast<TextButton*> (byName[n]); };

    // rivi 1: aalto + verhokäyrä
    auto row = r.removeFromTop (128);
    auto a = row.removeFromLeft (360);
    gWave.setBounds (a);
    {
        auto in = a.reduced (16, 0).withTrimmedTop (24).withTrimmedBottom (14);
        auto top = in.removeFromTop (38);
        const int w4 = (top.getWidth() - 18) / 4;
        int x = top.getX();
        for (auto* n : { "tri", "saw", "pul", "noi" }) { btn (n)->setBounds (x, top.getY(), w4, 34); x += w4 + 6; }
        in.removeFromTop (12);
        auto bot = in.removeFromTop (34);
        x = bot.getX();
        for (auto* n : { "ring", "sync", "filt", "pwmirror" }) { btn (n)->setBounds (x, bot.getY(), w4, 34); x += w4 + 6; }
    }
    row.removeFromLeft (6);
    gEnv.setBounds (row);
    {
        auto in = row.reduced (14, 0).withTrimmedTop (22);
        knobRow (in, { "a", "d", "s", "r" }, 14);
        auto side = in.withTrimmedLeft (4 * (kKnob + 14) + 4);
        btn ("hr")->setBounds (side.getX(), in.getY() + 6, side.getWidth() - 58, 32);
        btn ("hrtest")->setBounds (side.getRight() - 54, in.getY() + 6, 54, 32);
        btn ("legato")->setBounds (side.getX(), in.getY() + 46, side.getWidth(), 32);
    }
    r.removeFromTop (4);

    // rivi 2: pulssi + sävel
    row = r.removeFromTop (128);
    a = row.removeFromLeft (450);
    gPulse.setBounds (a);
    {
        auto in = a.reduced (14, 0).withTrimmedTop (22);
        knobRow (in, { "pw", "pwsweep", "pwmin", "pwmax" }, 10);
        auto col = in.withTrimmedLeft (4 * (kKnob + 10) + 2).withTrimmedTop (2);
        if (auto* c = choiceOf ("pwmode")) placeChoice (*c, col.removeFromTop (42));
        col.removeFromTop (4);
        nPwNote.at (col.getRight() - ui::NewBadge::w, col.getY() + 1);
        if (auto* c = choiceOf ("pwnote")) placeChoice (*c, col.removeFromTop (42));
    }
    row.removeFromLeft (6);
    gPitch.setBounds (row);
    {
        const auto in = row.reduced (14, 0).withTrimmedTop (22);
        const int gap = jlimit (2, 10, (in.getWidth() - 5 * kKnob) / 4);
        knobRow (in, { "oct", "fine", "glide", "sweep", "scoop" }, gap);
        nScoop.at (in.getX() + 4 * (kKnob + gap) + 38, in.getY() + 2);
    }
    r.removeFromTop (4);

    // rivi 3: arpeggio + vibrato
    row = r.removeFromTop (150);
    a = row.removeFromLeft (450);
    gArp.setBounds (a);
    {
        auto in = a.reduced (16, 0).withTrimmedTop (22).withTrimmedBottom (10);
        auto left = in.removeFromLeft (150);
        if (auto* c = choiceOf ("arp")) placeChoice (*c, left.removeFromTop (42));
        left.removeFromTop (4);
        if (auto* c = choiceOf ("arpspeed")) placeChoice (*c, left.removeFromTop (42));
        in.removeFromLeft (12);
        auto mid = in.removeFromLeft (128);
        if (auto* c = choiceOf ("arpdir")) placeChoice (*c, mid.removeFromTop (42));
        mid.removeFromTop (4);
        chordLabel.setBounds (mid.removeFromTop (15));
        chordEdit.setBounds (mid.removeFromTop (26));
        chordError.setBounds (mid.removeFromTop (16).withWidth (260));
        in.removeFromLeft (10);
        knobRow (in, { "arpoct" }, 0);
    }
    row.removeFromLeft (6);
    gVib.setBounds (row);
    knobRow (row.reduced (14, 0).withTrimmedTop (26), { "vibdepth", "vibrate", "vibdelay", "fenv", "fenvtime" }, 6);
    if (auto* c = choiceOf ("vel"))
    {
        auto v = row.reduced (16, 0).removeFromBottom (36).withHeight (24);
        c->label.setBounds (v.removeFromLeft (72));
        nVel.at (v.getX(), v.getY() + 6);
        v.removeFromLeft (ui::NewBadge::w + 10);
        btn ("vibtri")->setBounds (v.removeFromRight (76));
        c->box.setBounds (v.withTrimmedRight (6));
    }
    r.removeFromTop (4);

    // rivi 4: taulukko
    gTable.setBounds (r);
    openDesk.setBounds (r.getRight() - 208, r.getY(), 192, 22);
    desk.setBounds (getLocalBounds());
    {
        auto in = r.reduced (16, 0).withTrimmedTop (24).withTrimmedBottom (8);
        auto right = in.removeFromRight (kKnob + 4);
        knobRow (right, { "tblspeed" }, 0);
        in.removeFromRight (12);
        auto buttons = [] (Rectangle<int> rowR, std::vector<std::unique_ptr<TextButton>>& bs)
        {
            const int n = (int) bs.size(), w = (rowR.getWidth() - (n - 1) * 6) / n;
            for (int k = 0; k < n; ++k) bs[(size_t) k]->setBounds (rowR.getX() + k * (w + 6), rowR.getY(), w, 24);
        };
        // aaltotaulukko koko leveydellä: teksti, askelruudut, ohje (tai virhe) ja valmiit
        tableEdit.setBounds (in.removeFromTop (28));
        in.removeFromTop (3);
        waveSteps.setBounds (in.removeFromTop (32));
        in.removeFromTop (1);
        tableHelp.setBounds (in.removeFromTop (16));
        tableError.setBounds (tableHelp.getBounds());
        in.removeFromTop (2);
        buttons (in.removeFromTop (24), examples);
        in.removeFromTop (8);
        // suodin- ja pulssitaulukko rinnakkain
        auto column = [&buttons] (Rectangle<int> c, Label& label, TextEditor& edit, StepStrip& strip, Label& help, Label& error,
                                  std::vector<std::unique_ptr<TextButton>>& bs)
        {
            label.setBounds (c.removeFromTop (15));
            c.removeFromTop (2);
            edit.setBounds (c.removeFromTop (28));
            c.removeFromTop (3);
            strip.setBounds (c.removeFromTop (32));
            c.removeFromTop (1);
            help.setBounds (c.removeFromTop (16));
            error.setBounds (help.getBounds());
            c.removeFromTop (2);
            buttons (c.removeFromTop (24), bs);
        };
        auto colF = in.removeFromLeft ((in.getWidth() - 14) / 2);
        in.removeFromLeft (14);
        column (colF, ftableLabel, ftableEdit, filterSteps, ftableHelp, ftableError, fexamples);
        column (in, ptableLabel, ptableEdit, pulseSteps, ptableHelp, ptableError, pexamples);
        nPulse.at (in.getX() + 96, in.getY() + 1);
        nSteps.at (gTable.getX() + 246, gTable.getY() + 2);
    }
}
