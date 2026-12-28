#pragma once
// Parametrit: tunnisteet, alueet ja lukeminen moottorin rakenteisiin. Soittimet 1–3 tunnisteilla "i1_…", "i2_…", "i3_…".
// Tekstikentät (taulukko ja sointu) ovat apvts.staten ominaisuuksia "i1_table" ja "i1_chord", eivät parametreja.
#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"
#include "Suotimet.h"

namespace sd
{
inline juce::String ramId(int i) { return "xcell"+juce::String(i); }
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

inline juce::StringArray pwNoteNames() { return { "Restart", "Keep running" }; }
inline juce::StringArray velNames() { return { "Off", "Sustain", "Filter env" }; }
inline juce::StringArray stereoNames() { return { "Mono", "2SID stereo" }; }
inline juce::StringArray digiSrcNames() { return { "Off", "Channel 4", "Ch 4 + C2-G2" }; }
inline juce::StringArray digiModeNames() { return { "Kit (key = slot)", "Pitched (one slot)" }; }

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

    // 0.4.0: oletuksilla vanhat projektit soivat kuten ennen
    c ("stereo", "Chip output", stereoNames(), 0);
    f ("width", "Stereo width", 0.0f, 1.0f, 1.0f, 0.0f, 1.0f, pct);
    f ("detune", "Chip detune", 0.0f, 50.0f, 6.0f, 0.0f, 12.0f, [] (float v, int) { return String (v, 1) + " ct"; });
    c ("digi_src", "Digi input", digiSrcNames(), 0);
    c ("digi_mode", "Digi mode", digiModeNames(), 0);
    f ("digi_rate", "Digi rate", 2000.0f, 16000.0f, 8000.0f, 0.0f, 7000.0f, [] (float v, int) { return String (v / 1000.0f, 1) + " kHz"; });
    f ("digi_level", "Digi level", 0.0f, 1.0f, 1.0f, 0.0f, 1.0f, pct);
    in ("digi_slot", "Digi slot", 1, kDigiSlots, 1);
    b ("digi_gate", "Digi stops on note off", false);
    b ("digi_boost", "Digiboost (8580)", true);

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
        c (ip (i, "pwnote"), n + "PW on new note", pwNoteNames(), 0);
        f (ip (i, "scoop"), n + "Scoop", -12.0f, 12.0f, 0.0f, 0.0f, 1.0f, [] (float v, int) { return String (v, 1) + " st"; });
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
        c (ip (i, "vel"), n + "Velocity to", velNames(), 0);
        f (ip (i, "fenvtime"), n + "Filter env time", 10.0f, 2000.0f, 200.0f, 0.0f, 250.0f, ms);
    }
    // Lisäykset loppuun, jotta entiset parametri-indeksit säilyvät myös soittimille 2 ja 3.
    for (int i = 0; i < 3; ++i)
    {
        const String n = "I" + String (i + 1) + " ";
        b (ip (i, "vibtri"), n + "Register vibrato", false);
        b (ip (i, "pwmirror"), n + "Mirror pulse on second SID", false);
    }
    b ("hostsync","Pattern host sync",false);
    in ("hostlpb","Pattern lines per beat",1,32,4);
    b ("sidx","SID-X enabled",false);
    for(int i=0;i<3;++i)
    {
        const String n="I"+String(i+1)+" ";
        f(ip(i,"swarm"),n+"Super PWM",0,1,0,0,1,pct);
        f(ip(i,"xfm"),n+"Cross FM",0,1,0,0,1,pct);
    }
    f("sidxfb","SID-X feedback",0,1,0,0,1,pct);
    f("sidxtune","SID-X resonator",0,1,.48f,0,1,[](float v,int){return String(juce::roundToInt(110*std::exp2(5*v)))+" Hz";});
    for(int i=0;i<3;i++)
    {
        f(ip(i,"xram"),"I"+String(i+1)+" Wave RAM",0,1,0,0,1,pct);
        f(ip(i,"xmorph"),"I"+String(i+1)+" Morph",0,1,0,0,1,pct);
    }
    for(int i=0;i<64;i++)
        in(ramId(i),String(i<32?"RAM A ":"RAM B ")+String(i%32+1),0,15,WaveRam::factory(i));
    for(int i=0;i<3;i++)
    {
        const String prefix="I"+String(i+1)+" ";
        f(ip(i,"xrate"),prefix+"Bit rate",1,400,8,.01f,24,
          [](float v,int){return String(v,2)+" Hz";});
        f(ip(i,"xdepth"),prefix+"Bit depth mix",0,1,0,0,1,pct);
        f(ip(i,"xbend"),prefix+"Phase distortion",0,1,0,0,1,pct);
        f(ip(i,"xrot"),prefix+"Bit rot",0,1,0,0,1,pct);
    }
    f("xdrift","RAM clock drift",0,1,0,0,1,pct);
    f("xbleed","Voice bleed",0,1,0,0,1,pct);
    f("xdac","DAC error",0,1,0,0,1,pct);
    f("xsag","Voltage sag",0,1,0,0,1,pct);
    f("xclock","RAM overclock",0,1,0,0,1,pct);
    for (int i = 0; i < 3; ++i)
    {
        const String prefix = "I" + String (i + 1) + " ";
        in (ip (i, "pulsespeed"), prefix + "Pulse steps (0 = link)", 0, 8, 0);
        in (ip (i, "filterspeed"), prefix + "Filter steps (0 = link)", 0, 8, 0);
    }
    return { p.begin(), p.end() };
}

// apvts → moottori (äänisäie). Tekstit jäsennetään muualla.
// Osoittimet haetaan kerran: nimillä hakeminen varasi joka lohkossa muistia yli sadasti äänisäikeessä.
#define SD_GLOBAL_PARAMS(X) X(mode) X(chips) X(model) X(video) X(quality) X(combined) X(cutoff) X(reso) X(flp) X(fbp) X(fhp) \
    X(vol) X(curve) X(split) X(bend) X(fa_type) X(fa_cut) X(fa_res) X(fa_drive) X(fa_char) X(fb_type) X(fb_cut) X(fb_res) \
    X(fb_drive) X(fb_char) X(dirt_grit) X(dirt_hum) X(dirt_noise) X(dirt_tone) X(dirt_crush) X(dly_time) X(dly_fb) X(dly_mix) \
    X(dly_spread) X(gain) X(stereo) X(width) X(detune) X(digi_src) X(digi_mode) X(digi_rate) X(digi_level) X(digi_slot) \
    X(digi_gate) X(digi_boost) X(sidx) X(sidxfb) X(sidxtune) X(hostsync) X(hostlpb) X(xdrift) X(xbleed) X(xdac) X(xsag) X(xclock)
#define SD_INSTR_PARAMS(X) X(tri) X(saw) X(pul) X(noi) X(ring) X(sync) X(filt) X(a) X(d) X(s) X(r) X(pw) X(pwsweep) X(pwmin) \
    X(pwmax) X(pwmode) X(arp) X(arpspeed) X(arpdir) X(arpoct) X(tblspeed) X(pulsespeed) X(filterspeed) X(oct) X(fine) X(glide) X(legato) X(hr) X(hrtest) \
    X(vibdepth) X(vibrate) X(vibdelay) X(sweep) X(fenv) X(fenvtime) X(vel) X(pwnote) X(scoop) X(vibtri) X(pwmirror) X(swarm) X(xfm) X(xram) X(xmorph) X(xrate) X(xdepth) X(xbend) X(xrot)

struct Reader
{
    struct P
    {
        std::atomic<float>* p = nullptr;
        operator float() const { return p->load (std::memory_order_relaxed); }
        int i() const { return juce::roundToInt ((float) *this); }
        bool b() const { return (float) *this > 0.5f; }
    };
#define X(name) P name;
    struct G { SD_GLOBAL_PARAMS (X) } g;
    struct I { SD_INSTR_PARAMS (X) };
#undef X
    std::array<I, 3> ins;
    std::array<P,64> cells;

    explicit Reader (juce::AudioProcessorValueTreeState& st)
    {
        auto get = [&st] (const juce::String& id) { auto* p = st.getRawParameterValue (id); jassert (p != nullptr); return P { p }; };
#define X(name) g.name = get (#name);
        SD_GLOBAL_PARAMS (X)
#undef X
#define X(name) ins[(size_t) k].name = get (ip (k, #name));
        for (int k = 0; k < 3; ++k) { SD_INSTR_PARAMS (X) }
        for(int i=0;i<64;i++) cells[i]=get(ramId(i));
#undef X
    }

    Global global() const
    {
        Global o; o.wear={g.xdrift,g.xbleed,g.xdac,g.xsag,g.xclock}; o.sidxOn=g.sidx.b(); o.sidxFeedback=g.sidxfb; o.sidxTune=g.sidxtune;
        for(int i=0;i<64;i++) o.waveRam.data[i]=cells[i].i();
        o.mode = g.mode.i(); o.chips = g.chips.i(); o.model = g.model.i(); o.ntsc = g.video.i();
        o.quality = g.quality.i(); o.combined = g.combined.i();
        o.cutoff = g.cutoff; o.reso = g.reso.i(); o.lp = g.flp.b(); o.bp = g.fbp.b(); o.hp = g.fhp.b();
        o.vol = g.vol.i(); o.curve = g.curve; o.split = g.split.i(); o.bendRange = g.bend;
        o.stereo = g.stereo.i() == 1; o.width = g.width; o.detune = g.detune;
        o.digiSrc = g.digi_src.i(); o.digiPitched = g.digi_mode.i() == 1; o.digiRate = g.digi_rate; o.digiLevel = g.digi_level;
        o.digiSlot = g.digi_slot.i() - 1; o.digiGate = g.digi_gate.b(); o.digiBoost = g.digi_boost.b();
        return o;
    }
    void instr (int k, Instr& in) const   // ei koske taulukkoon eikä sointuun
    {
        const auto& q = ins[(size_t) k];
        in.wave = (q.tri.b() ? wTri : 0) | (q.saw.b() ? wSaw : 0) | (q.pul.b() ? wPulse : 0) | (q.noi.b() ? wNoise : 0);
        in.ring = q.ring.b(); in.sync = q.sync.b(); in.filter = q.filt.b();
        in.a = q.a.i(); in.d = q.d.i(); in.s = q.s.i(); in.r = q.r.i();
        in.pw = q.pw; in.pwSweep = q.pwsweep; in.pwMin = q.pwmin; in.pwMax = q.pwmax; in.pwMode = q.pwmode.i(); in.pwKeep = q.pwnote.i() == 1; in.scoop = q.scoop;
        in.arpMode = q.arp.i(); in.arpSpeed = q.arpspeed.i(); in.arpDir = q.arpdir.i(); in.arpOct = q.arpoct.i();
        in.tableSpeed = q.tblspeed.i();
        in.pulseSpeed = q.pulsespeed.i();
        in.filterSpeed = q.filterspeed.i();
        in.oct = q.oct.i(); in.fine = q.fine; in.glideMs = q.glide;
        in.legato = q.legato.b(); in.hardRestart = q.hr.b(); in.testBit = q.hrtest.b();
        in.vibDepth = q.vibdepth; in.vibRate = q.vibrate; in.vibDelayMs = q.vibdelay;
        auto& x=in.sidx;
        x.swarm=q.swarm; x.cross=q.xfm; x.ram=q.xram; x.morph=q.xmorph;
        x.bits.rate=q.xrate; x.bits.depth=q.xdepth; x.bits.bend=q.xbend; x.bits.rot=q.xrot;
        in.registerVib = q.vibtri.b(); in.mirrorPulse = q.pwmirror.b();
        in.sweep = q.sweep; in.fEnv = q.fenv; in.fEnvMs = q.fenvtime; in.velDest = q.vel.i();
    }
};
#undef SD_GLOBAL_PARAMS
#undef SD_INSTR_PARAMS
} // namespace sd
