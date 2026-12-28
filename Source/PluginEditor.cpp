#include "PluginEditor.h"
#include "Presets.h"

using namespace juce;
namespace ui = sd::ui;

using ui::palOf; using ui::panelOf; using ui::setArea; using ui::kKnob; using ui::kLabel;

// ===============================================================================================================
SidLook::SidLook() { refresh(); }

void SidLook::refresh()
{
    const auto& p = ui::base();
    const auto panel = panelOf (p);
    setColour (ResizableWindow::backgroundColourId, p.bg);
    setColour (TooltipWindow::backgroundColourId, p.bg.withAlpha (0.96f));
    setColour (TooltipWindow::textColourId, p.bright);
    setColour (TooltipWindow::outlineColourId, p.mid.withAlpha (0.7f));
    setColour (Slider::textBoxTextColourId, p.bright);
    setColour (Slider::textBoxOutlineColourId, p.dim);
    setColour (Slider::textBoxBackgroundColourId, p.bg);
    setColour (Label::textColourId, p.mid);
    setColour (Label::textWhenEditingColourId, p.bright);
    setColour (Label::backgroundWhenEditingColourId, p.bg);
    setColour (Label::outlineWhenEditingColourId, p.mid);
    setColour (TextEditor::textColourId, p.bright);
    setColour (TextEditor::backgroundColourId, p.bg);
    setColour (TextEditor::highlightColourId, p.mid.withAlpha (0.4f));
    setColour (TextEditor::highlightedTextColourId, p.bright);
    setColour (TextEditor::outlineColourId, p.dim);
    setColour (TextEditor::focusedOutlineColourId, p.mid);
    setColour (CaretComponent::caretColourId, p.bright);
    setColour (ComboBox::backgroundColourId, p.bg);
    setColour (ComboBox::outlineColourId, p.dim);
    setColour (ComboBox::textColourId, p.bright);
    setColour (ComboBox::arrowColourId, p.mid);
    setColour (PopupMenu::backgroundColourId, p.bg);
    setColour (PopupMenu::textColourId, p.mid);
    setColour (PopupMenu::highlightedBackgroundColourId, p.dim);
    setColour (PopupMenu::highlightedTextColourId, p.bright);
    setColour (PopupMenu::headerTextColourId, p.bright);
    setColour (TextButton::buttonColourId, panel);
    setColour (TextButton::buttonOnColourId, p.mid);
    setColour (TextButton::textColourOffId, p.mid);
    setColour (TextButton::textColourOnId, p.bg);
    setColour (ScrollBar::thumbColourId, p.dim);
}

Typeface::Ptr SidLook::getTypefaceForFont (const Font& f)
{
    if (f.getTypefaceName() == Font::getDefaultSansSerifFontName() || f.getTypefaceName() == Font::getDefaultMonospacedFontName())
        return ui::monoTypeface (f.isBold());
    return LookAndFeel_V4::getTypefaceForFont (f);
}

// Vektorinuppi (Vinegarista): ohut rengas, asteikon ruksit, arvo nupin sisällä
void SidLook::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider& s)
{
    const auto p = palOf (s);
    const auto b = Rectangle<int> (x, y, w, h).toFloat().reduced (2.0f);
    const float R = jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float ang = start + pos * (end - start);
    const float alpha = s.isEnabled() ? 1.0f : 0.35f;
    const bool bipolar = s.getMinimum() < 0 && s.getMaximum() > 0;
    const float from = bipolar ? (float) s.valueToProportionOfLength (0.0) : 0.0f;
    const float lo = jmin (from, pos), hi = jmax (from, pos);
    const bool glow = p.colored && s.isEnabled();
    const int n = 20;
    for (int i = 0; i <= n; ++i)
    {
        const float v = (float) i / (float) n, a = start + v * (end - start);
        const bool on = v >= lo - 1.0e-4f && v <= hi + 1.0e-4f && hi - lo > 1.0e-4f;
        const float r0 = R - 6.0f, r1 = (i % 5 == 0) ? R : R - 3.0f;
        const Line<float> ln (c.getPointOnCircumference (r0, a), c.getPointOnCircumference (r1, a));
        if (on && glow) { g.setColour (p.mid.withAlpha (0.22f)); g.drawLine (ln, 3.5f); }
        g.setColour ((on ? p.mid : p.dim).withMultipliedAlpha (alpha));
        g.drawLine (ln, on ? 1.4f : 1.0f);
    }
    const float rr = R - 9.5f;
    if (glow)
        for (int i = 3; i >= 1; --i)
        {
            g.setColour (p.mid.withAlpha (0.06f * (float) (4 - i)));
            g.drawEllipse (c.x - rr, c.y - rr, rr * 2, rr * 2, 1.0f + 2.2f * (float) i);
        }
    g.setColour ((s.isMouseOverOrDragging() ? p.bright : p.mid).withMultipliedAlpha (alpha));
    g.drawEllipse (c.x - rr, c.y - rr, rr * 2, rr * 2, 1.2f);
    const auto dot = c.getPointOnCircumference (rr, ang);
    if (glow) { g.setColour (p.bright.withAlpha (0.3f)); g.fillEllipse (Rectangle<float> (9.0f, 9.0f).withCentre (dot)); }
    g.setColour (p.bright.withMultipliedAlpha (alpha));
    g.fillEllipse (Rectangle<float> (5.5f, 5.5f).withCentre (dot));
    auto txt = s.getTextFromValue (s.getValue());
    String num = txt, unit;
    if (const int sp = txt.lastIndexOfChar (' '); sp > 0 && txt.substring (sp + 1).containsOnly ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ%/"))
        { num = txt.substring (0, sp); unit = txt.substring (sp + 1); }
    const float tw = rr * 1.75f;
    auto fit = [&] (const String& t, float hgt, bool med)
    {
        auto f = ui::mono (hgt, med);
        while (f.getHeight() > 7.5f && GlyphArrangement::getStringWidth (f, t) > tw) f = ui::mono (f.getHeight() - 0.5f, med);
        return f;
    };
    g.setColour (p.bright.withMultipliedAlpha (alpha));
    g.setFont (fit (num, jmin (14.0f, rr * 0.6f), true));
    const float lineH = g.getCurrentFont().getHeight();
    g.drawText (num, Rectangle<float> (tw, lineH).withCentre ({ c.x, c.y - (unit.isEmpty() ? 0.0f : 4.5f) }), Justification::centred, false);
    if (unit.isNotEmpty())
    {
        g.setColour (p.mid.withMultipliedAlpha (alpha));
        g.setFont (ui::mono (10.0f));
        g.drawText (unit, Rectangle<float> (tw, 11.0f).withCentre ({ c.x, c.y + 8.0f }), Justification::centred, false);
    }
}

void SidLook::drawGroupComponentOutline (Graphics& g, int w, int h, const String& text, const Justification&, GroupComponent& gc)
{
    const auto p = palOf (gc);
    auto b = Rectangle<int> (0, 0, w, h).toFloat().reduced (4.0f).withTrimmedTop (3.0f);
    g.setColour (panelOf (p).withAlpha (ui::light() ? 0.5f : 0.35f));
    g.fillRoundedRectangle (b, 4.0f);
    ui::glowFrame (g, b, p.colored ? p.mid : p.dim, p.colored, 4.0f);
    g.setFont (ui::mono (12.5f, true));
    const int tw = GlyphArrangement::getStringWidthInt (g.getCurrentFont(), text) + 12;
    g.setColour (ui::base().bg);
    g.fillRect (12, 0, tw, 15);
    g.setColour (p.mid);
    g.drawText (text, 18, 0, tw, 15, Justification::centredLeft);
}

void SidLook::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box)
{
    const auto p = palOf (box);
    const auto r = Rectangle<int> (w, h).toFloat().reduced (0.5f);
    g.setColour (p.bg);
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (box.hasKeyboardFocus (true) ? p.mid : p.dim);
    g.drawRoundedRectangle (r, 3.0f, 1.0f);
    Path arrow;
    const float ax = (float) w - 12.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4.0f, ay - 2.5f, ax + 4.0f, ay - 2.5f, ax, ay + 3.0f);
    g.setColour (p.mid.withAlpha (box.isEnabled() ? 1.0f : 0.4f));
    g.fillPath (arrow);
    box.setColour (ComboBox::textColourId, p.bright.withAlpha (box.isEnabled() ? 1.0f : 0.4f));
}

void SidLook::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    const auto p = palOf (b);
    const auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();
    if (on && p.colored)
        for (int i = 2; i >= 1; --i) { g.setColour (p.mid.withAlpha (0.10f * (float) (3 - i))); g.drawRoundedRectangle (r, 3.0f, 1.0f + 2.5f * (float) i); }
    g.setColour (on ? p.mid : down ? p.dim : over ? panelOf (p).interpolatedWith (p.dim, 0.5f) : panelOf (p));
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (on || over ? p.mid : p.dim);
    g.drawRoundedRectangle (r, 3.0f, 1.0f);
    b.setColour (TextButton::textColourOffId, over ? p.bright : p.mid);
    b.setColour (TextButton::textColourOnId, p.bg);
}

void SidLook::fillTextEditorBackground (Graphics& g, int w, int h, TextEditor& e)
{
    g.setColour (palOf (e).bg);
    g.fillRoundedRectangle (Rectangle<int> (w, h).toFloat(), 3.0f);
}
void SidLook::drawTextEditorOutline (Graphics& g, int w, int h, TextEditor& e)
{
    const auto p = palOf (e);
    g.setColour (e.hasKeyboardFocus (true) ? p.mid : p.dim);
    g.drawRoundedRectangle (Rectangle<int> (w, h).toFloat().reduced (0.5f), 3.0f, 1.0f);
}

// ===============================================================================================================
static void setupKnob (InstrPanel::Knob& k, Component& parent, const String& label, const String& tip)
{
    k.slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    k.slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    k.slider.setTooltip (tip);
    k.slider.setPopupDisplayEnabled (true, true, nullptr);
    k.label.setText (label, dontSendNotification);
    k.label.setJustificationType (Justification::centred);
    k.label.setFont (ui::mono (11.5f));
    k.label.setInterceptsMouseClicks (false, false);
    parent.addAndMakeVisible (k.slider);
    parent.addAndMakeVisible (k.label);
}
static void setupChoice (InstrPanel::Choice& c, Component& parent, const String& label, const String& tip)
{
    c.box.setTooltip (tip);
    c.label.setText (label, dontSendNotification);
    c.label.setFont (ui::mono (11.5f));
    c.label.setJustificationType (Justification::centredLeft);
    parent.addAndMakeVisible (c.box);
    parent.addAndMakeVisible (c.label);
}
static void placeKnob (InstrPanel::Knob& k, int x, int y)
{
    k.slider.setBounds (x, y, kKnob, kKnob);
    k.label.setBounds (x - 8, y + kKnob, kKnob + 16, kLabel);
}
static void placeChoice (InstrPanel::Choice& c, Rectangle<int> r)
{
    c.label.setBounds (r.removeFromTop (15));
    c.box.setBounds (r.withHeight (24));
}

// ===============================================================================================================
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
    knob ("tblspeed", "Speed", "Frames per table step (1 = 50 steps a second).");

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

InstrPanel::Knob& InstrPanel::knob (const char* name, const String& label, const String& tip)
{
    auto k = std::make_unique<Knob>();
    setupKnob (*k, *this, label, tip);
    k->att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, sd::ip (idx, name), k->slider);
    byName[name] = &k->slider;
    knobs.push_back (std::move (k));
    return *knobs.back();
}
InstrPanel::Toggle& InstrPanel::toggle (const char* name, const String& label, const String& tip)
{
    auto t = std::make_unique<Toggle>();
    t->button.setButtonText (label);
    t->button.setClickingTogglesState (true);
    t->button.setTooltip (tip);
    addAndMakeVisible (t->button);
    t->att = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, sd::ip (idx, name), t->button);
    byName[name] = &t->button;
    toggles.push_back (std::move (t));
    return *toggles.back();
}
InstrPanel::Choice& InstrPanel::choice (const char* name, const String& label, const String& tip)
{
    auto c = std::make_unique<Choice>();
    setupChoice (*c, *this, label, tip);
    if (auto* p = dynamic_cast<AudioParameterChoice*> (proc.apvts.getParameter (sd::ip (idx, name))))
        c->box.addItemList (p->choices, 1);
    c->att = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, sd::ip (idx, name), c->box);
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

// ===============================================================================================================
DigiPanel::DigiPanel (SidProcessor& p) : proc (p)
{
    gSet.setText ("DIGI: SAMPLES THROUGH THE VOLUME REGISTER ($D418)"); gSlots.setText ("SAMPLES (DROP FILES HERE)");
    setArea (gSet, 0); setArea (gSlots, 1);
    addAndMakeVisible (gSet); addAndMakeVisible (gSlots);
    auto& st = proc.apvts;
    auto ch = [&] (InstrPanel::Choice& c, const char* id, const char* label, const char* tip)
    {
        setupChoice (c, *this, label, tip);
        if (auto* q = dynamic_cast<AudioParameterChoice*> (st.getParameter (id))) c.box.addItemList (q->choices, 1);
        c.att = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (st, id, c.box);
    };
    auto kn = [&] (InstrPanel::Knob& k, const char* id, const char* label, const char* tip)
    {
        setupKnob (k, *this, label, tip);
        k.att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (st, id, k.slider);
    };
    auto tg = [&] (InstrPanel::Toggle& t, const char* id, const char* label, const char* tip)
    {
        t.button.setButtonText (label);
        t.button.setClickingTogglesState (true);
        t.button.setTooltip (tip);
        addAndMakeVisible (t.button);
        t.att = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (st, id, t.button);
    };
    ch (src, "digi_src", "Play from", "Off = no digis. Channel 4 = MIDI channel 4 plays the samples. Ch 4 + C2-G2 = also the keys C2-G2 on every channel, "
                                      "so you can play drums and arpeggios from one keyboard.");
    ch (mode, "digi_mode", "Channel 4 keys", "Kit = each key plays its own slot (C2 = slot 1, repeats every 8 keys). Pitched = all keys play one slot, C4 = original pitch.");
    kn (rate, "digi_rate", "Rate", "How often the volume register is written. C64 games used about 4-8 kHz: lower = rougher.");
    kn (level, "digi_level", "Level", "Lower levels use fewer of the 16 volume steps, so they also get dirtier.");
    kn (slot, "digi_slot", "Slot", "Pitched mode: which sample the keys play.");
    tg (gate, "digi_gate", "STOP ON NOTE OFF", "On = the sample stops when the key is released. Off = always plays to the end.");
    tg (boost, "digi_boost", "8580 DIGIBOOST", "The newer 8580 chip plays digis very quietly. This adds the classic fix: a constant voltage into the chip's audio input. No effect on the 6581.");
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

// ===============================================================================================================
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

InstrPanel::Knob& SidEditor::knob (const char* pid, const String& label, const String& tip)
{
    auto k = std::make_unique<InstrPanel::Knob>();
    setupKnob (*k, *this, label, tip);
    k->att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, pid, k->slider);
    byId[pid] = &k->slider;
    knobs.push_back (std::move (k));
    return *knobs.back();
}
InstrPanel::Toggle& SidEditor::toggle (const char* pid, const String& label, const String& tip)
{
    auto t = std::make_unique<InstrPanel::Toggle>();
    t->button.setButtonText (label);
    t->button.setClickingTogglesState (true);
    t->button.setTooltip (tip);
    addAndMakeVisible (t->button);
    t->att = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, pid, t->button);
    byId[pid] = &t->button;
    toggles.push_back (std::move (t));
    return *toggles.back();
}
InstrPanel::Choice& SidEditor::choice (const char* pid, const String& label, const String& tip)
{
    auto c = std::make_unique<InstrPanel::Choice>();
    setupChoice (*c, *this, label, tip);
    if (auto* p = dynamic_cast<AudioParameterChoice*> (proc.apvts.getParameter (pid))) c->box.addItemList (p->choices, 1);
    c->att = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, pid, c->box);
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
    auto choiceOf = [this] (const char* id) -> InstrPanel::Choice* { for (auto& c : choices) if (&c->box == byId[id]) return c.get(); return nullptr; };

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
