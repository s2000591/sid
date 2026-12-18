#pragma once
// Parametrit: tunnisteet, alueet ja lukeminen moottorin rakenteisiin. Soittimet 1–3 tunnisteilla "i1_…", "i2_…", "i3_…".
// Tekstikentät (taulukko ja sointu) ovat apvts.staten ominaisuuksia "i1_table" ja "i1_chord", eivät parametreja.
#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"
#include "Suotimet.h"

namespace sd
{
inline juce::String ip (int i, const char* name) { return "i" + juce::String (i + 1) + "_" + name; }

inline juce::StringArray modeNames() { return { "POLY 3-12", "C64 ARP", "C64 SPLIT" }; }
inline juce::StringArray arpModeNames() { return { "Off", "Held notes", "Chord" }; }
inline juce::StringArray arpDirNames() { return { "Up", "Down", "Up-Down", "As played", "Random" }; }
inline juce::StringArray pwModeNames() { return { "Off", "Bounce", "Loop" }; }
inline juce::StringArray arpSpeedNames() { juce::StringArray s; for (auto& a : arpSpeeds()) s.add (a.name); return s; }
inline juce::StringArray postFilterNames()
{
    juce::StringArray s { "Off" };
    for (int t = 0; t < kh::Suodin::tCount; ++t) s.add (kh::Suodin::name (t));
    return s;
}
inline juce::StringArray delayTimeNames() { return { "1/16", "1/8", "1/8 dotted", "1/4", "1/4 dotted", "1/2", "3 frames", "6 frames", "12 frames" }; }
inline double delayBeats (int i)
{
    static const double b[] = { 0.25, 0.5, 0.75, 1.0, 1.5, 2.0, -3, -6, -12 };   // negatiivinen = PAL-kehyksiä
    return b[juce::jlimit (0, 8, i)];
}

inline juce::String noteName (int n)
{
    static const char* nm[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    return n < 0 ? juce::String ("--") : juce::String (nm[n % 12]) + juce::String (n / 12 - 1);
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    auto f = [&p] (const String& id, const String& name, float lo, float hi, float def, float step = 0.0f, float skew = 1.0f,
                   std::function<String (float, int)> txt = nullptr)
    {
        NormalisableRange<float> r (lo, hi, step);
        if (skew != 1.0f) r.setSkewForCentre (skew);
        auto attr = AudioParameterFloatAttributes();
        if (txt) attr = attr.withStringFromValueFunction (txt);
        p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def, attr));
    };
    auto in = [&p] (const String& id, const String& name, int lo, int hi, int def)
        { p.push_back (std::make_unique<AudioParameterInt> (ParameterID { id, 1 }, name, lo, hi, def)); };
    auto b = [&p] (const String& id, const String& name, bool def)
        { p.push_back (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def)); };
    auto c = [&p] (const String& id, const String& name, const StringArray& items, int def)
        { p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, items, def)); };
    auto pct = [] (float v, int) { return String (juce::roundToInt (v * 100.0f)) + " %"; };
    auto ms = [] (float v, int) { return v >= 1000.0f ? String (v / 1000.0f, 2) + " s" : String (juce::roundToInt (v)) + " ms"; };

    // globaalit
    c ("mode", "Mode", modeNames(), 1);
    p.push_back (std::make_unique<AudioParameterInt> (ParameterID { "chips", 1 }, "Poly chips", 1, 4, 2,
        AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return String (v * 3) + " voices"; })));
    c ("model", "Chip", { "6581", "8580" }, 0);
    c ("video", "Clock", { "PAL", "NTSC" }, 0);
    c ("quality", "Quality", { "HQ (sinc)", "Fast" }, 0);
    c ("combined", "Combined waves", { "Weak", "Average", "Strong" }, 1);
    f ("cutoff", "Cutoff", 0.0f, 1.0f, 0.45f, 0.0f, 1.0f, [] (float v, int) { return String (juce::roundToInt (v * 2047.0f)); });
    in ("reso", "Resonance", 0, 15, 8);
    b ("flp", "LP", true);
    b ("fbp", "BP", false);
    b ("fhp", "HP", false);
    in ("vol", "Chip volume", 0, 15, 15);
    f ("curve", "Filter curve", 0.0f, 1.0f, 0.5f, 0.0f, 1.0f, pct);
    in ("split", "Split", 24, 96, 60);
    in ("bend", "Bend range", 0, 24, 2);
    for (int k = 0; k < 2; ++k)
    {
        const String px = k == 0 ? "fa_" : "fb_", nm = k == 0 ? "Filter A " : "Filter B ";
        c (px + "type", nm + "type", postFilterNames(), 0);
        f (px + "cut", nm + "cutoff", 20.0f, 18000.0f, 3000.0f, 0.0f, 800.0f, [] (float v, int) { return v >= 1000 ? String (v / 1000.0f, 1) + " kHz" : String (juce::roundToInt (v)) + " Hz"; });
        f (px + "res", nm + "reso", 0.0f, 1.0f, 0.3f, 0.0f, 1.0f, pct);
        f (px + "drive", nm + "drive", 0.0f, 1.0f, 0.2f, 0.0f, 1.0f, pct);
        f (px + "char", nm + "character", 0.0f, 1.0f, 0.5f, 0.0f, 1.0f, pct);
    }
    f ("dirt_grit", "Grit", 0.0f, 1.0f, 0.35f, 0.0f, 1.0f, pct);
    f ("dirt_hum", "Hum", 0.0f, 1.0f, 0.2f, 0.0f, 1.0f, pct);
    f ("dirt_noise", "Hiss", 0.0f, 1.0f, 0.25f, 0.0f, 1.0f, pct);
    f ("dirt_tone", "Tone", 2000.0f, 20000.0f, 11000.0f, 0.0f, 8000.0f, [] (float v, int) { return v >= 19999 ? String ("open") : String (v / 1000.0f, 1) + " kHz"; });
    f ("dirt_crush", "Crush", 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, pct);
    c ("dly_time", "Echo time", delayTimeNames(), 2);
    f ("dly_fb", "Echo feedback", 0.0f, 0.95f, 0.35f, 0.0f, 1.0f, pct);
    f ("dly_mix", "Echo mix", 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, pct);
    f ("dly_spread", "Echo ping-pong", 0.0f, 1.0f, 0.6f, 0.0f, 1.0f, pct);
    f ("gain", "Output", -24.0f, 12.0f, 0.0f, 0.1f, 1.0f, [] (float v, int) { return String (v, 1) + " dB"; });

    // soittimet
    for (int i = 0; i < 3; ++i)
    {
        const String n = "I" + String (i + 1) + " ";
        b (ip (i, "tri"), n + "Triangle", false);
        b (ip (i, "saw"), n + "Saw", i == 2);
        b (ip (i, "pul"), n + "Pulse", i != 2);
        b (ip (i, "noi"), n + "Noise", false);
        b (ip (i, "ring"), n + "Ring", false);
        b (ip (i, "sync"), n + "Sync", false);
        b (ip (i, "filt"), n + "Filter", i == 1);
        in (ip (i, "a"), n + "Attack", 0, 15, 0);
        in (ip (i, "d"), n + "Decay", 0, 15, 8);
        in (ip (i, "s"), n + "Sustain", 0, 15, 10);
        in (ip (i, "r"), n + "Release", 0, 15, 6);
        f (ip (i, "pw"), n + "Pulse width", 0.01f, 0.99f, 0.5f, 0.0f, 1.0f, pct);
        f (ip (i, "pwsweep"), n + "PW sweep", 0.0f, 200.0f, 0.0f, 0.0f, 30.0f, [] (float v, int) { return String (v, 1); });
        f (ip (i, "pwmin"), n + "PW min", 0.01f, 0.99f, 0.1f, 0.0f, 1.0f, pct);
        f (ip (i, "pwmax"), n + "PW max", 0.01f, 0.99f, 0.9f, 0.0f, 1.0f, pct);
        c (ip (i, "pwmode"), n + "PW mode", pwModeNames(), 0);
        c (ip (i, "arp"), n + "Arp mode", arpModeNames(), i == 0 ? 1 : 0);
        c (ip (i, "arpspeed"), n + "Arp speed", arpSpeedNames(), 0);
        c (ip (i, "arpdir"), n + "Arp direction", arpDirNames(), 0);
        in (ip (i, "arpoct"), n + "Arp octaves", 1, 4, 1);
        in (ip (i, "tblspeed"), n + "Table speed", 1, 8, 1);
        in (ip (i, "oct"), n + "Octave", -3, 3, 0);
        f (ip (i, "fine"), n + "Fine", -100.0f, 100.0f, 0.0f, 1.0f, 1.0f, [] (float v, int) { return String (juce::roundToInt (v)) + " ct"; });
        f (ip (i, "glide"), n + "Glide", 0.0f, 1000.0f, 0.0f, 0.0f, 120.0f, ms);
        b (ip (i, "legato"), n + "Legato", true);
        b (ip (i, "hr"), n + "Hard restart", true);
        b (ip (i, "hrtest"), n + "Test bit restart", false);
        f (ip (i, "vibdepth"), n + "Vibrato depth", 0.0f, 2.0f, 0.0f, 0.0f, 0.5f, [] (float v, int) { return String (v, 2) + " st"; });
        f (ip (i, "vibrate"), n + "Vibrato rate", 0.5f, 12.0f, 5.5f, 0.0f, 1.0f, [] (float v, int) { return String (v, 1) + " Hz"; });
        f (ip (i, "vibdelay"), n + "Vibrato delay", 0.0f, 1500.0f, 300.0f, 0.0f, 300.0f, ms);
        f (ip (i, "sweep"), n + "Pitch sweep", -96.0f, 96.0f, 0.0f, 0.0f, 1.0f, [] (float v, int) { return String (v, 1) + " st/s"; });
        f (ip (i, "fenv"), n + "Filter env", -1.0f, 1.0f, 0.0f, 0.0f, 1.0f, [] (float v, int) { return String (juce::roundToInt (v * 100.0f)) + " %"; });
        f (ip (i, "fenvtime"), n + "Filter env time", 10.0f, 2000.0f, 200.0f, 0.0f, 250.0f, ms);
    }
    return { p.begin(), p.end() };
}

// apvts → moottori (äänisäie). Tekstit jäsennetään muualla.
struct Reader
{
    juce::AudioProcessorValueTreeState& s;
    float v (const juce::String& id) const { return s.getRawParameterValue (id)->load(); }
    int iv (const juce::String& id) const { return juce::roundToInt (v (id)); }
    bool bv (const juce::String& id) const { return v (id) > 0.5f; }

    Global global() const
    {
        Global g;
        g.mode = iv ("mode"); g.chips = iv ("chips"); g.model = iv ("model"); g.ntsc = iv ("video");
        g.quality = iv ("quality"); g.combined = iv ("combined");
        g.cutoff = v ("cutoff"); g.reso = iv ("reso"); g.lp = bv ("flp"); g.bp = bv ("fbp"); g.hp = bv ("fhp");
        g.vol = iv ("vol"); g.curve = v ("curve"); g.split = iv ("split"); g.bendRange = v ("bend");
        return g;
    }
    void instr (int i, Instr& in) const   // ei koske taulukkoon eikä sointuun
    {
        in.wave = (bv (ip (i, "tri")) ? wTri : 0) | (bv (ip (i, "saw")) ? wSaw : 0) | (bv (ip (i, "pul")) ? wPulse : 0) | (bv (ip (i, "noi")) ? wNoise : 0);
        in.ring = bv (ip (i, "ring")); in.sync = bv (ip (i, "sync")); in.filter = bv (ip (i, "filt"));
        in.a = iv (ip (i, "a")); in.d = iv (ip (i, "d")); in.s = iv (ip (i, "s")); in.r = iv (ip (i, "r"));
        in.pw = v (ip (i, "pw")); in.pwSweep = v (ip (i, "pwsweep")); in.pwMin = v (ip (i, "pwmin")); in.pwMax = v (ip (i, "pwmax"));
        in.pwMode = iv (ip (i, "pwmode"));
        in.arpMode = iv (ip (i, "arp")); in.arpSpeed = iv (ip (i, "arpspeed")); in.arpDir = iv (ip (i, "arpdir")); in.arpOct = iv (ip (i, "arpoct"));
        in.tableSpeed = iv (ip (i, "tblspeed"));
        in.oct = iv (ip (i, "oct")); in.fine = v (ip (i, "fine")); in.glideMs = v (ip (i, "glide"));
        in.legato = bv (ip (i, "legato")); in.hardRestart = bv (ip (i, "hr")); in.testBit = bv (ip (i, "hrtest"));
        in.vibDepth = v (ip (i, "vibdepth")); in.vibRate = v (ip (i, "vibrate")); in.vibDelayMs = v (ip (i, "vibdelay"));
        in.sweep = v (ip (i, "sweep")); in.fEnv = v (ip (i, "fenv")); in.fEnvMs = v (ip (i, "fenvtime"));
    }
};
} // namespace sd
