#include "ChipMixerTest.h"
#include "BitTest.h"
#include "HostTest.h"
#include "PatternTest.h"
// Offline-renderöinti oikean prosessorin läpi: kaikki esiasetukset + kuunneltavat demot WAViksi
// ja käyttöliittymän kuvakaappaukset. SD_BUILD_TESTS=ON; ajo: RenderTest [kansio] (Linuxilla xvfb-run)
#include <juce_audio_formats/juce_audio_formats.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"
#include "LeadTest.h"
#include "LeadStateTest.h"

#include <set>

using namespace juce;

namespace
{
const double SR = 48000.0;
const int BLOCK = 256;
int failures = 0;
void check (bool ok, const String& what) { if (! ok) { ++failures; std::printf ("FAIL: %s\n", what.toRawUTF8()); } }

struct TestHost final : AudioPlayHead
{
    PositionInfo info;
    juce::Optional<PositionInfo> getPosition() const override { return info; }
};

struct Ev { double t; int ch, note; bool on; };

void setParam (SidProcessor& p, const char* pid, float v)
{
    auto* prm = p.apvts.getParameter (pid);
    prm->setValueNotifyingHost (prm->convertTo0to1 (v));
}

AudioBuffer<float> render (SidProcessor& proc, std::vector<Ev> ev, double seconds)
{
    std::stable_sort (ev.begin(), ev.end(), [] (const Ev& a, const Ev& b) { return a.t < b.t; });
    proc.prepareToPlay (SR, BLOCK);
    const int total = (int) (seconds * SR);
    AudioBuffer<float> out (2, total), buf (2, BLOCK);
    size_t e = 0;
    for (int pos = 0; pos < total; pos += BLOCK)
    {
        const int len = jmin (BLOCK, total - pos);
        buf.setSize (2, len, false, false, true);
        MidiBuffer midi;
        while (e < ev.size() && (int) std::lround (ev[e].t * SR) < pos + len)
        {
            const auto& x = ev[e++];
            const int at = jmax (0, (int) std::lround (x.t * SR) - pos);
            midi.addEvent (x.on ? MidiMessage::noteOn (x.ch, x.note, (uint8) 100) : MidiMessage::noteOff (x.ch, x.note), at);
        }
        proc.processBlock (buf, midi);
        for (int c = 0; c < 2; ++c) out.copyFrom (c, pos, buf, c, 0, len);
    }
    return out;
}

void stats (const AudioBuffer<float>& b, const String& name)
{
    float peak = 0; double sum = 0; bool bad = false;
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const float x = b.getSample (c, i);
            if (! std::isfinite (x)) bad = true;
            peak = jmax (peak, std::abs (x)); sum += (double) x * x;
        }
    const double rms = std::sqrt (sum / jmax (1, b.getNumSamples() * b.getNumChannels()));
    std::printf ("  %-34s peak %.3f  rms %.4f\n", name.toRawUTF8(), peak, rms);
    check (! bad, name + ": NaN/inf");
    check (peak > 0.02f, name + ": silent");
    check (peak <= 1.0f, name + ": clips");
}

void writeWav (const AudioBuffer<float>& b, const File& f)
{
    f.deleteFile();
    WavAudioFormat wav;
    std::unique_ptr<AudioFormatWriter> w (wav.createWriterFor (new FileOutputStream (f), SR, 2, 24, {}, 0));
    if (w) w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}

int presetIndex (const char* name)
{
    const auto& p = sd::presets();
    for (size_t i = 0; i < p.size(); ++i) if (String (p[i].name) == name) return (int) i;
    check (false, String ("no preset ") + name);
    return 0;
}

// sointu (nuottilista) koko tahdin ajan
void chord (std::vector<Ev>& ev, double t0, double len, int ch, std::initializer_list<int> notes)
{
    for (int n : notes) { ev.push_back ({ t0, ch, n, true }); ev.push_back ({ t0 + len - 0.02, ch, n, false }); }
}
void note (std::vector<Ev>& ev, double t0, double len, int ch, int n) { ev.push_back ({ t0, ch, n, true }); ev.push_back ({ t0 + len, ch, n, false }); }

// Moottori suoraan, ilman prosessoria. Mitat ovat samoja, joilla viat löydettiin.
struct Rig
{
    sd::Engine e; sd::Global g; sd::Instr in[3];
    std::vector<float> l, r;
    Rig() { in[0].arpMode = in[1].arpMode = in[2].arpMode = sd::aOff; g.model = 1; }
    void start() { push(); e.prepare (SR); run (0.1); }
    void push() { e.setGlobal (g); for (int i = 0; i < 3; ++i) e.setInstr (i, in[i]); }
    void run (double sec)
    {
        const int n = (int) std::lround (sec * SR);
        l.assign ((size_t) n, 0.0f); r = l;
        for (int i = 0; i < n; i += BLOCK) e.process (l.data() + i, r.data() + i, jmin (BLOCK, n - i), 120.0);
    }
    // kehys kerrallaan (PAL): ensimmäinen kutsu pysähtyy kehyksen puoliväliin, joten rekisterit luetaan aina kehysten välistä
    double frameAcc = -0.5;
    void frame()
    {
        frameAcc += 1.0;
        const double period = SR / (985248.0 / 19656.0);
        const int n = (int) (frameAcc * period);
        frameAcc -= n / period;
        run (n / SR);
    }
    double pitch (int v = 0) const { return 69.0 + 12.0 * std::log2 (jmax (1, e.freqRegister (v)) * 985248.0 / 16777216.0 / 440.0); }
    double rms (double a, double b, bool right = false) const
    {
        const auto& x = right ? r : l;
        const int i0 = (int) (a * SR), i1 = (int) (b * SR);
        double m = 0, s = 0;
        for (int i = i0; i < i1; ++i) m += x[(size_t) i];
        m /= i1 - i0;
        for (int i = i0; i < i1; ++i) s += (x[(size_t) i] - m) * (x[(size_t) i] - m);
        return std::sqrt (s / (i1 - i0));
    }
};

void engineTests()
{
    std::printf ("engine:\n");
    {   // hard restart: jokainen isku yhtä voimakas
        Rig t; auto& in = t.in[0]; in.legato = false; in.d = 9; in.s = 8; in.r = 9; t.start();
        double lo = 1e9, hi = 0;
        for (int k = 0; k < 40; ++k)
        {
            t.e.noteOn (1, 57, 1.0f); t.run (0.02);
            if (k > 0) { lo = jmin (lo, t.rms (0.002, 0.02)); hi = jmax (hi, t.rms (0.002, 0.02)); }
            t.run (0.06 + k * 0.0029); t.e.noteOff (1, 57); t.run (0.015 + k * 0.0011);
        }
        const double spread = 20.0 * std::log10 (hi / lo);
        std::printf ("  hard restart level spread %.2f dB\n", spread);
        check (spread < 1.0, "hard restart: attacks differ");
    }
    {   // taulukon 1. askel yhtä pitkä nuotin ajankohdasta riippumatta
        double lo = 1e9, hi = 0;
        for (int k = 0; k < 10; ++k)
        {
            Rig t; auto& in = t.in[0]; in.d = 0; in.s = 15; in.table = sd::parseTable ("N=110 0"); t.start(); t.run (0.1 + k * 0.002);
            t.e.noteOn (1, 60, 1.0f); t.run (0.06);
            float pk = 0; int last = 0;
            for (size_t i = 1; i < t.l.size(); ++i) pk = jmax (pk, std::abs (t.l[i] - t.l[i - 1]));
            for (size_t i = 1; i < t.l.size(); ++i) if (std::abs (t.l[i] - t.l[i - 1]) > pk * 0.1f) last = (int) i;
            lo = jmin (lo, last / SR * 1000.0); hi = jmax (hi, last / SR * 1000.0);
        }
        std::printf ("  first table step %.1f-%.1f ms\n", lo, hi);
        check (hi - lo < 1.0 && lo > 17.0, "first table step length varies");
    }
    {   // Width vaikuttaa soivaan nuottiin
        Rig t; t.in[0].s = 15; t.start(); t.e.noteOn (1, 60, 1.0f); t.run (0.2);
        const double a = t.rms (0.1, 0.2); t.in[0].pw = 0.03; t.push(); t.run (0.2);
        check (t.rms (0.1, 0.2) < a * 0.7, "pulse width knob ignored while a note plays");
    }
    {   // jakopisteen siirto ei jätä nuottia soimaan
        Rig t; t.g.mode = sd::mSplit; t.start(); t.e.noteOn (1, 55, 1.0f); t.run (0.05); t.g.split = 40; t.push(); t.e.noteOff (1, 55); t.run (0.05);
        check (! t.e.voiceGate (0) && ! t.e.voiceGate (1), "stuck note after moving split");
    }
    {   // soinnun häntä jatkaa arpeggiota, mutta pohjaan jäänyt nuotti jää yksin
        Rig t; t.in[0].arpMode = sd::aHeld; t.in[0].r = 10; t.start();
        for (int n : { 60, 64, 67 }) t.e.noteOn (1, n, 1.0f);
        t.run (0.2);
        for (int n : { 60, 64, 67 }) { t.e.noteOff (1, n); t.run (0.015); }
        auto pitches = [&t] { std::set<int> s; for (int k = 0; k < 20; ++k) { t.run (0.01); s.insert (t.e.lastNote (0)); } return (int) s.size(); };
        check (pitches() == 3, "arpeggio tail collapses to one note");
        for (int n : { 60, 64, 67 }) t.e.noteOn (1, n, 1.0f);
        t.run (0.2); t.e.noteOff (1, 64); t.e.noteOff (1, 67); t.run (0.1);
        check (pitches() == 1 && t.e.voiceGate (0), "released notes stay in a held arpeggio");
    }
    {   // sustain-pedaali, mono ja poly
        for (int mode : { sd::mArp, sd::mPoly })
        {
            Rig t; t.g.mode = mode; t.start();
            t.e.noteOn (1, 60, 1.0f); t.run (0.05); t.e.sustain (1, true); t.e.noteOff (1, 60); t.run (0.05);
            check (t.e.voiceGate (0), "sustain pedal does not hold");
            t.e.sustain (1, false); t.run (0.05);
            check (! t.e.voiceGate (0), "sustain pedal does not release");
        }
    }
    {   // velocity: oletuksena ei vaikuta
        auto level = [] (int dest, float vel) { Rig t; t.in[0].velDest = dest; t.in[0].d = 3; t.start(); t.e.noteOn (1, 57, vel); t.run (0.5); return t.rms (0.3, 0.5); };
        check (std::abs (level (sd::vOff, 0.2f) / level (sd::vOff, 1.0f) - 1.0) < 0.02, "velocity changes level when off");
        check (level (sd::vSustain, 0.2f) < 0.6 * level (sd::vSustain, 1.0f), "velocity to sustain");
    }
    {   // DIGI: 6581 soi kovaa, 8580 vasta digiboostilla; voimakkuus palaa lopuksi
        auto digi = [] (int model, bool boost)
        {
            static const auto smp = sd::factoryDigi (0);
            Rig t; t.g.model = model; t.g.digiSrc = sd::gCh4; t.g.digiBoost = boost; t.start(); t.e.setDigi (0, &smp); t.run (0.5);
            t.e.noteOn (4, 36, 1.0f); t.run (0.1);
            const double lev = t.rms (0.02, 0.1);
            t.run (0.5);
            check (t.e.digiPlaying() < 0 && t.e.volumeRegister() == 15, "digi does not restore the volume");
            return lev;
        };
        const double a = digi (0, false), b = digi (1, false), c = digi (1, true);
        std::printf ("  digi level: 6581 %.3f, 8580 %.3f, 8580 boost %.3f\n", a, b, c);
        check (a > 0.05 && c > 2.0 * b, "digi levels");
    }
    {   // 2SID: laidat eroavat, leveys 0 = mono
        Rig t; t.g.stereo = true; t.g.detune = 10; t.start(); t.e.noteOn (1, 57, 1.0f); t.run (0.5);
        double d = 0, s = 0;
        for (size_t i = 0; i < t.l.size(); ++i) { d += std::abs (t.l[i] - t.r[i]); s += std::abs (t.l[i]); }
        check (d > 0.1 * s && t.rms (0.2, 0.5, true) > 0.01, "2SID is not stereo");
        t.g.width = 0; t.push(); t.run (0.1); d = 0;
        for (size_t i = 0; i < t.l.size(); ++i) d += std::abs (t.l[i] - t.r[i]);
        check (d < 1.0e-3, "2SID width 0 is not mono");
    }
    {   // PWM-lead kehys kehykseltä kuten oikeissa kappaleissa (rekisterilokit: docs/sid-analyysi.md, "PWM-leadit")
        struct Case { const char* name; int start, lo, hi; double sweep; const char* table; std::vector<int> pw; };
        const Case cases[] = {
            { "Cybernoid", 1536, 1536, 3328, 16, "+192x2 +160x2 +80x12",
              { 1536, 1728, 1920, 2080, 2240, 2320, 2400, 2480, 2560, 2640, 2720, 2800, 2880, 2960, 3040, 3120, 3200, 3216, 3232, 3248,
                3264, 3280, 3296, 3312, 3328, 3312, 3296, 3280, 3264, 3248 } },
            { "Hawkeye", 768, 1248, 2592, 48, "+96x3 +64x3 +32x3",
              { 768, 864, 960, 1056, 1120, 1184, 1248, 1280, 1312, 1344, 1392, 1440, 1488, 1536, 1584, 1632, 1680, 1728, 1776, 1824,
                1872, 1920, 1968, 2016, 2064, 2112, 2160, 2208, 2256, 2304, 2352, 2400, 2448, 2496, 2544, 2592, 2544, 2496 } } };
        for (const auto& c : cases)
        {
            Rig t; auto& in = t.in[0];
            in.hardRestart = false; in.pw = c.start / 4095.0; in.pwMin = c.lo / 4095.0; in.pwMax = c.hi / 4095.0; in.pwSweep = c.sweep;
            in.pwMode = sd::pwBounce; in.ptable = sd::parsePulseTable (c.table);
            t.start(); t.e.noteOn (1, 60, 1.0f);
            int wrong = 0;
            for (int want : c.pw) { t.frame(); if (t.e.pulseRegister (0) != want) ++wrong; }
            std::printf ("  pulse table vs %s: %d of %d frames differ\n", c.name, wrong, (int) c.pw.size());
            check (wrong == 0, String ("pulse table does not follow ") + c.name);
        }
    }
    {   // pulssi alueen alapuolelta kulkee alueelle (ei hyppää reunaan), ja Width-nuppi vaikuttaa kun pyyhkäisy on nollassa
        Rig t; auto& in = t.in[0]; in.hardRestart = false; in.pw = 768 / 4095.0; in.pwMin = 1248 / 4095.0; in.pwMax = 2592 / 4095.0;
        in.pwSweep = 48; in.pwMode = sd::pwBounce; t.start(); t.e.noteOn (1, 60, 1.0f); t.frame(); t.frame();
        check (t.e.pulseRegister (0) == 816, "pulse below the range jumps to the edge");
        in.pwSweep = 0; in.pw = 0.25; t.push(); t.frame(); t.frame();
        check (t.e.pulseRegister (0) == 1024, "width knob ignored when sweep is 0");
    }
    {   // New note: Restart aloittaa alusta, Keep running jatkaa
        for (bool keep : { false, true })
        {
            Rig t; auto& in = t.in[0]; in.legato = false; in.pw = 0.3; in.pwMin = 0.2; in.pwMax = 0.8; in.pwSweep = 37; in.pwMode = sd::pwBounce; in.pwKeep = keep;
            t.start(); t.e.noteOn (1, 60, 1.0f); t.run (0.3); t.e.noteOff (1, 60); t.run (0.1); t.e.noteOn (1, 62, 1.0f); t.run (0.005);
            const bool restarted = std::abs (t.e.pulseRegister (0) - 0.3 * 4095.0) < 2.0;
            check (restarted != keep, keep ? "keep running: pulse restarts" : "restart: pulse does not restart");
        }
    }
    {   // scoop: alkaa 2 puolisäveltä alhaalta, kohdalla 12 kehyksen päästä
        Rig t; auto& in = t.in[0]; in.hardRestart = false; in.scoop = -2; t.start(); t.e.noteOn (1, 69, 1.0f);
        t.frame(); const double a = t.pitch();
        for (int k = 0; k < 6; ++k) t.frame();
        const double b = t.pitch();
        for (int k = 0; k < 7; ++k) t.frame();
        std::printf ("  scoop: %.2f, %.2f, %.2f st\n", a - 69.0, b - 69.0, t.pitch() - 69.0);
        check (std::abs (a - 67.0) < 0.05 && std::abs (b - 68.0) < 0.05 && std::abs (t.pitch() - 69.0) < 0.01, "scoop");
    }
    {   // vibrato alkaa viiveen jälkeen nollasta: ei hyppyä
        Rig t; auto& in = t.in[0]; in.hardRestart = false; in.vibDepth = 1.0; in.vibRate = 5.5; in.vibDelayMs = 300; t.start(); t.e.noteOn (1, 69, 1.0f);
        double prev = 69.0, jump = 0, peak = 0;
        for (int k = 0; k < 40; ++k) { t.frame(); jump = jmax (jump, std::abs (t.pitch() - prev)); prev = t.pitch(); peak = jmax (peak, std::abs (prev - 69.0)); }
        std::printf ("  vibrato: biggest step %.2f st per frame, peak %.2f st\n", jump, peak);
        check (jump < 0.72 && peak > 0.9, "vibrato onset jumps");
    }
    {   // ylipitkät numerot eivät kaada
        const auto t = sd::parseTable ("P=99999999999 *x99999999999"); const auto f = sd::parseFilterTable ("=99999999999 R99999999999"); const auto c = sd::parseChord ("0 99999999999");
        check (t.steps[0].pitch == 127 && t.steps[1].repeat == 255 && f.steps[0].cut == 2047 && c.iv[1] == 48, "huge numbers in tables");
        const auto p = sd::parsePulseTable ("=99999999999 +5x3 | -99999999999x99999999999");
        check (p.ok && p.count == 3 && p.loop == 2 && p.steps[0].set && p.steps[0].val == 4095 && p.steps[1].repeat == 3
               && p.steps[2].val == -4095 && p.steps[2].repeat == 255 && ! sd::parsePulseTable ("P+12").ok, "pulse table parse");
    }
    {   // tyhjäkäynnin kuorma: vertailuluku, ei rajaa (kone vaihtelee)
        Rig t; t.start(); const auto t0 = Time::getMillisecondCounterHiRes(); t.run (4.0);
        std::printf ("  idle CPU, one chip: %.1f %%\n", (Time::getMillisecondCounterHiRes() - t0) / 40.0);
    }
}

// Tiedostosta ladattu sample säilyy projektissa; 0.3.0:n projekti (ilman uusia parametreja) avautuu oletuksilla
void digiStateTest (const File& dir)
{
    AudioBuffer<float> b (2, (int) SR);
    for (int c = 0; c < 2; ++c) for (int i = 0; i < b.getNumSamples(); ++i) b.setSample (c, i, 0.1f * (float) std::sin (i * 0.05));
    const File f = dir.getChildFile ("digi_test.wav");
    writeWav (b, f);
    SidProcessor p, q;
    String err;
    check (p.loadDigi (2, f, err) && ! p.digiIsFactory (2), "digi load: " + err);
    check (! p.loadDigi (3, dir.getChildFile ("missing.wav"), err) && err.isNotEmpty(), "missing file gives no error");
    f.deleteFile();
    setParam (p, "digi_src", 1);
    MemoryBlock mb; p.getStateInformation (mb); q.setStateInformation (mb.getData(), (int) mb.getSize());
    check (q.digiSample (2)->data == p.digiSample (2)->data && q.digiSample (2)->name == "digi_test", "digi lost in project save");
    q.clearDigi (2);
    check (q.digiIsFactory (2) && q.digiSample (2)->name == "Hat", "digi reset");

    SidProcessor old;
    auto st = p.apvts.copyState();
    for (int i = st.getNumChildren(); --i >= 0;)
    {
        const auto id = st.getChild (i).getProperty ("id").toString();
        if (id.startsWith ("digi") || id == "stereo" || id == "width" || id == "detune" || id.endsWith ("_vel") || id.endsWith ("_pwnote") || id.endsWith ("_scoop")) st.removeChild (i, nullptr);
    }
    setParam (old, "digi_src", 2); setParam (old, "stereo", 1);
    MemoryBlock ob;
    if (auto xml = st.createXml()) AudioProcessor::copyXmlToBinary (*xml, ob);
    old.setStateInformation (ob.getData(), (int) ob.getSize());
    check (old.apvts.getRawParameterValue ("digi_src")->load() < 0.5f && old.apvts.getRawParameterValue ("stereo")->load() < 0.5f, "0.3.0 project opens with new features on");
}
} // namespace

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI gui;
    if (argc > 1 && String (argv[1]) == "--lead-test")
    {
        leadtest::state();
        leadtest::run();
        return 0;
    }
    leadtest::beatTest();
    testPattern();
    testHost();
    testBits();
    testChipMixer();
    leadtest::desk();
    leadtest::state();
    const File dir = argc > 1 ? File::getCurrentWorkingDirectory().getChildFile (argv[1]) : File::getCurrentWorkingDirectory().getChildFile ("render");
    dir.createDirectory();

    // 0) jäsentimet: jokaisen esiasetuksen taulukot ja soinnut kelpaavat
    {
        const auto t = sd::parseTable ("P-12 |* T-4 - N=90x3");
        check (t.ok && t.count == 5 && t.steps[0].pitch == -12 && ! t.steps[0].gateOff && t.steps[3].gateOff && t.steps[4].repeat == 3,
               "wave table: minus = pitch, lone minus = gate off");
        for (const auto& pr : sd::presets())
            for (int i = 0; i < 3; ++i)
            {
                check (sd::parseTable (pr.table[i]).ok, String (pr.name) + ": wave table '" + pr.table[i] + "'");
                check (sd::parseFilterTable (pr.ftable[i]).ok, String (pr.name) + ": filter table '" + pr.ftable[i] + "'");
                check (sd::parsePulseTable (pr.ptable[i]).ok, String (pr.name) + ": pulse table '" + pr.ptable[i] + "'");
                check (sd::parseChord (pr.chord[i]).ok, String (pr.name) + ": chord '" + pr.chord[i] + "'");
            }
    }

    // 0b) moottorin mittaukset (0.4.0:n korjaukset pysyvät korjattuina)
    engineTests();
    digiStateTest (dir);

    // 1) kaikki esiasetukset: lyhyt sointu + nuotti, ei NaN, ei hiljaisuutta, ei leikkausta
    std::printf ("presets:\n");
    for (int i = 0; i < (int) sd::presets().size(); ++i)
    {
        SidProcessor p;
        p.setCurrentProgram (i);
        std::vector<Ev> ev;
        chord (ev, 0.0, 1.2, 1, { 57, 60, 64 });
        note (ev, 1.3, 0.5, 1, 45);
        note (ev, 1.3, 0.5, 2, 33);
        note (ev, 1.3, 0.5, 3, 69);
        stats (render (p, ev, 2.4), p.getProgramName (i));
    }

    // 2) demot
    std::printf ("demos:\n");
    const double bar = 2.0;   // 120 BPM, 4/4
    const int prog[4][3] = { { 57, 60, 64 }, { 53, 57, 60 }, { 48, 52, 55 }, { 55, 59, 62 } };   // Am F C G
    {
        SidProcessor p; p.setCurrentProgram (presetIndex ("Hubbard Arp (1 frame)"));
        std::vector<Ev> ev;
        for (int r = 0; r < 2; ++r) for (int b = 0; b < 4; ++b) chord (ev, (r * 4 + b) * bar, bar, 1, { prog[b][0], prog[b][1], prog[b][2] });
        auto out = render (p, ev, 8 * bar + 0.6); stats (out, "arp_hubbard_1frame"); writeWav (out, dir.getChildFile ("arp_hubbard_1frame.wav"));
    }
    {
        SidProcessor p; p.setCurrentProgram (presetIndex ("Octave Arp Up-Down"));
        std::vector<Ev> ev;
        for (int b = 0; b < 4; ++b) chord (ev, b * bar, bar, 1, { prog[b][0], prog[b][1], prog[b][2] });
        auto out = render (p, ev, 4 * bar + 1.0); stats (out, "arp_octave_updown"); writeWav (out, dir.getChildFile ("arp_octave_updown.wav"));
    }
    {
        SidProcessor p; p.setCurrentProgram (presetIndex ("One Finger J47 (major)"));
        std::vector<Ev> ev;
        // J47 duurina, sitten soinnuksi vaihdetaan J37 molli kesken (tekstikenttä)
        const int mel[] = { 60, 60, 65, 67 };
        for (int b = 0; b < 4; ++b) note (ev, b * 0.5, 0.45, 1, mel[b]);
        auto a = render (p, ev, 2.2);
        p.setText (0, false, "J37");
        auto b2 = render (p, ev, 2.2);
        AudioBuffer<float> out (2, a.getNumSamples() + b2.getNumSamples());
        for (int c = 0; c < 2; ++c) { out.copyFrom (c, 0, a, c, 0, a.getNumSamples()); out.copyFrom (c, a.getNumSamples(), b2, c, 0, b2.getNumSamples()); }
        stats (out, "one_finger_J47_then_J37"); writeWav (out, dir.getChildFile ("one_finger_J47_then_J37.wav"));
    }
    {
        SidProcessor p; p.setCurrentProgram (presetIndex ("PWM Moan (mono lead)"));
        std::vector<Ev> ev;
        // hidas melodia, legato ja glide: E A G (pitkä) F E D E
        const double q = 0.5;
        const std::pair<int, double> mel[] = { { 64, 2 }, { 69, 2 }, { 67, 4 }, { 65, 2 }, { 64, 2 }, { 62, 2 }, { 64, 6 } };
        double t = 0;
        for (auto [n, beats] : mel) { ev.push_back ({ t, 1, n, true }); ev.push_back ({ t + beats * q + 0.03, 1, n, false }); t += beats * q; }
        auto out = render (p, ev, t + 1.5); stats (out, "pwm_moan_lead"); writeWav (out, dir.getChildFile ("pwm_moan_lead.wav"));
    }
    {
        SidProcessor p; p.setCurrentProgram (presetIndex ("PWM Moan Pad (poly)"));
        std::vector<Ev> ev;
        for (int b = 0; b < 4; ++b) chord (ev, b * bar * 1.5, bar * 1.5, 1, { prog[b][0] - 12, prog[b][0], prog[b][1], prog[b][2] });
        auto out = render (p, ev, 4 * bar * 1.5 + 2.5); stats (out, "pwm_moan_pad_poly"); writeWav (out, dir.getChildFile ("pwm_moan_pad_poly.wav"));
    }
    {
        SidProcessor p; p.setCurrentProgram (presetIndex ("Minor 7 Filter Sweep"));
        std::vector<Ev> ev;
        const int roots[] = { 57, 50, 52, 57 };
        for (int b = 0; b < 4; ++b) note (ev, b * bar, bar - 0.05, 1, roots[b]);
        auto out = render (p, ev, 4 * bar + 1.0); stats (out, "minor7_filter_sweep"); writeWav (out, dir.getChildFile ("minor7_filter_sweep.wav"));
    }
    {
        // pieni C64-kappale: arpeggio (kanava 1), basso (kanava 2) ja lead (kanava 3) samasta pluginista
        SidProcessor p; p.setCurrentProgram (presetIndex ("Trio: Arp / Bass / Lead"));
        std::vector<Ev> ev;
        const double e8 = bar / 8.0;
        for (int r = 0; r < 2; ++r)
            for (int b = 0; b < 4; ++b)
            {
                const double t0 = (r * 4 + b) * bar;
                chord (ev, t0, bar, 1, { prog[b][0] + 12, prog[b][1] + 12, prog[b][2] + 12 });
                const int root = prog[b][0] - 12;
                const int bass[8] = { root, root, root + 12, root, root + 7, root, root + 12, root + 10 };
                for (int k = 0; k < 8; ++k) note (ev, t0 + k * e8, e8 * 0.7, 2, bass[k]);
            }
        const std::pair<int, double> lead[] = { { 76, 1.5 }, { 74, 0.5 }, { 72, 1 }, { 69, 1 }, { 72, 2 }, { 71, 2 },
                                                { 72, 1 }, { 74, 1 }, { 76, 2 }, { 79, 1.5 }, { 77, 0.5 }, { 76, 1 }, { 74, 1 }, { 71, 4 } };
        double t = 4 * bar;
        for (auto [n, beats] : lead) { note (ev, t, beats * 0.5 - 0.03, 3, n); t += beats * 0.5; }
        auto out = render (p, ev, 8 * bar + 1.0); stats (out, "trio_c64_tune"); writeWav (out, dir.getChildFile ("trio_c64_tune.wav"));
    }
    for (const char* style : { "R-Type style (Huelsbeck)", "Turbo Outrun style (Tel)" })
    {
        // sama pieni kappale purettujen tyylien esiasetuksilla
        SidProcessor p; p.setCurrentProgram (presetIndex (style));
        std::vector<Ev> ev;
        const double e8 = bar / 8.0;
        for (int b = 0; b < 4; ++b)
        {
            const double t0 = b * bar;
            for (int k = 0; k < 4; ++k) note (ev, t0 + k * bar / 4, bar / 4 - 0.03, 1, prog[b][0] + 12);
            const int root = prog[b][0] - 12;
            const int bass[8] = { root, root, root + 12, root, root + 7, root, root + 12, root + 10 };
            for (int k = 0; k < 8; ++k) note (ev, t0 + k * e8, e8 * 0.7, 2, bass[k]);
        }
        const std::pair<int, double> lead[] = { { 76, 1.5 }, { 74, 0.5 }, { 72, 1 }, { 69, 1 }, { 72, 2 }, { 71, 2 }, { 72, 1 }, { 74, 1 }, { 76, 4 } };
        double t = 0;
        for (auto [n, beats] : lead) { note (ev, t, beats * 0.5 - 0.03, 3, n); t += beats * 0.5; }
        auto out = render (p, ev, 4 * bar + 1.0);
        const String nm = String (style).upToFirstOccurrenceOf (" ", false, false).toLowerCase().replace ("-", "") + "_style_tune";
        stats (out, nm); writeWav (out, dir.getChildFile (nm + ".wav"));
    }
    {
        // säveltäjätyylit peräkkäin: sama melodia jokaisella lead-esiasetuksella
        const char* names[] = { "Hubbard Lead (style)", "Galway PWM Lead (style)", "Daglish Vibrato Lead (style)",
                                "Rowlands Filter Lead (style)", "Laxity Test-bit Lead (style)", "Hubbard Octave Arp (style)" };
        const std::pair<int, double> mel[] = { { 69, 1 }, { 72, 1 }, { 76, 2 }, { 74, 0.5 }, { 72, 0.5 }, { 71, 1 }, { 69, 3 } };
        std::vector<AudioBuffer<float>> parts;
        int total = 0;
        for (auto* nm : names)
        {
            SidProcessor p; p.setCurrentProgram (presetIndex (nm));
            std::vector<Ev> ev;
            double t = 0;
            for (auto [n, beats] : mel) { note (ev, t, beats * 0.45 - 0.03, 1, n); t += beats * 0.45; }
            parts.push_back (render (p, ev, t + 0.9));
            total += parts.back().getNumSamples();
        }
        AudioBuffer<float> out (2, total);
        int pos = 0;
        for (auto& pb : parts) { for (int c = 0; c < 2; ++c) out.copyFrom (c, pos, pb, c, 0, pb.getNumSamples()); pos += pb.getNumSamples(); }
        stats (out, "composer_styles"); writeWav (out, dir.getChildFile ("composer_styles.wav"));
    }
    {
        // suodintaulukko: jäsennys ja kuunneltava demo
        const auto ft = sd::parseFilterTable ("LB=400 |+40x18 -40x18 R12");
        check (ft.ok && ft.count == 4 && ft.loop == 1 && ft.steps[0].mode == 3 && ft.steps[0].setCut && ft.steps[1].repeat == 18
               && ft.steps[3].reso == 12, "filter table parse");
        check (! sd::parseFilterTable ("=12x").ok && ! sd::parseFilterTable ("Q5").ok, "filter table errors");
        const char* names[] = { "Filter Table Bass", "Wah Lead (filter table)", "Zap Arp (filter table)" };
        std::vector<AudioBuffer<float>> parts;
        int total = 0;
        for (int k = 0; k < 3; ++k)
        {
            SidProcessor p; p.setCurrentProgram (presetIndex (names[k]));
            std::vector<Ev> ev;
            if (k == 0) { const int bl[] = { 45, 45, 57, 45, 48, 50, 45, 43 }; for (int i = 0; i < 8; ++i) note (ev, i * 0.25, 0.2, 1, bl[i]); }
            else if (k == 1) { note (ev, 0.0, 1.4, 1, 69); note (ev, 1.5, 0.5, 1, 72); }
            else { chord (ev, 0.0, 1.0, 1, { 57, 60, 64 }); chord (ev, 1.0, 1.0, 1, { 53, 57, 60 }); }
            parts.push_back (render (p, ev, 2.6));
            total += parts.back().getNumSamples();
        }
        AudioBuffer<float> out (2, total);
        int pos = 0;
        for (auto& pb : parts) { for (int c = 0; c < 2; ++c) out.copyFrom (c, pos, pb, c, 0, pb.getNumSamples()); pos += pb.getNumSamples(); }
        stats (out, "filter_tables"); writeWav (out, dir.getChildFile ("filter_tables.wav"));
    }
    {
        // rummut: kolme esiasetusta omina instansseinaan, summattuna
        const char* names[] = { "Kick (table)", "Snare (table)", "Hi-hat (table)" };
        const double s16 = 0.125;
        const bool pat[3][16] = { { 1,0,0,0, 0,0,0,0, 1,0,1,0, 0,0,0,0 }, { 0,0,0,0, 1,0,0,0, 0,0,0,0, 1,0,0,1 }, { 1,0,1,0, 1,0,1,1, 1,0,1,0, 1,0,1,1 } };
        AudioBuffer<float> mix (2, (int) (4.5 * SR));
        mix.clear();
        for (int d = 0; d < 3; ++d)
        {
            SidProcessor p; p.setCurrentProgram (presetIndex (names[d]));
            std::vector<Ev> ev;
            for (int rep = 0; rep < 2; ++rep) for (int s = 0; s < 16; ++s) if (pat[d][s]) note (ev, (rep * 16 + s) * s16, 0.1, 1, 60);
            auto out = render (p, ev, 4.5);
            for (int c = 0; c < 2; ++c) mix.addFrom (c, 0, out, c, 0, out.getNumSamples(), 0.7f);
        }
        stats (mix, "drums_from_tables"); writeWav (mix, dir.getChildFile ("drums_from_tables.wav"));
    }

    {
        // DIGI-rummut ja kolme ääntä samasta piiristä
        SidProcessor p; p.setCurrentProgram (presetIndex ("NEW Digi Drums + Arp (ch 4)"));
        std::vector<Ev> ev;
        const double s16 = bar / 16.0;
        const char* pat = "K.h.S.h.K.KhS.hC";
        for (int b = 0; b < 4; ++b)
        {
            chord (ev, b * bar, bar, 1, { prog[b][0] + 12, prog[b][1] + 12, prog[b][2] + 12 });
            for (int k = 0; k < 8; ++k) note (ev, b * bar + k * bar / 8, bar / 8 * 0.7, 2, prog[b][0] - 12 + (k % 4 == 2 ? 12 : 0));
            for (int k = 0; k < 16; ++k)
            {
                const int slot = pat[k] == 'K' ? 0 : pat[k] == 'S' ? 1 : pat[k] == 'h' ? 2 : pat[k] == 'C' ? 3 : -1;
                if (slot >= 0) note (ev, b * bar + k * s16, s16 * 0.8, 4, 36 + slot);
            }
        }
        auto out = render (p, ev, 4 * bar + 0.6); stats (out, "digi_drums"); writeWav (out, dir.getChildFile ("digi_drums.wav"));
    }
    {
        SidProcessor p; p.setCurrentProgram (presetIndex ("NEW 2SID Wide Arp"));
        std::vector<Ev> ev;
        for (int b = 0; b < 4; ++b) chord (ev, b * bar, bar, 1, { prog[b][0], prog[b][1], prog[b][2] });
        auto out = render (p, ev, 4 * bar + 1.0); stats (out, "2sid_wide_arp"); writeWav (out, dir.getChildFile ("2sid_wide_arp.wav"));
    }

    {
        // PWM-leadit: sama oma melodia neljällä uudella esiasetuksella (katkonaisia ja pitkiä nuotteja)
        AudioBuffer<float> all (2, 0);
        const int mel[][2] = { { 69, 1 }, { 72, 1 }, { 76, 2 }, { 74, 1 }, { 72, 1 }, { 69, 2 }, { 67, 1 }, { 69, 1 }, { 72, 3 }, { 71, 1 }, { 69, 4 } };
        for (auto* nm : { "NEW Tel Moan Lead (style)", "NEW Tel Scoop Moan (style)", "NEW Hubbard Running PWM (style)", "NEW Galway Slow Opener (style)" })
        {
            SidProcessor p; p.setCurrentProgram (presetIndex (nm));
            std::vector<Ev> ev;
            double t = 0;
            for (auto& m : mel) { note (ev, t, m[1] * 0.5 - 0.06, 1, m[0]); t += m[1] * 0.5; }
            auto out = render (p, ev, t + 0.8);
            const int at = all.getNumSamples();
            all.setSize (2, at + out.getNumSamples(), true);
            for (int c = 0; c < 2; ++c) all.copyFrom (c, at, out, c, 0, out.getNumSamples());
        }
        stats (all, "pwm_leads"); writeWav (all, dir.getChildFile ("pwm_leads.wav"));
    }

    // 3) kuvakaappaukset (teema on koneen asetus: vaihdetaan ja palautetaan)
    {
        SidProcessor p; p.setCurrentProgram (0);
        SidEditor ed (p);
        // soiva nuotti, jotta askelnäkymän valo näkyy kuvissa
        p.setTextK (0, 0, "N+24 P+12 |* *+12 *+7"); p.setTextK (0, 2, "L=1900 -90x6 -25x20 |=380"); p.setTextK (0, 3, "+192x2 +160x2 +80x12");
        setParam (p, "digi_src", 2);
        render (p, { { 0.0, 1, 57, true }, { 0.0, 1, 60, true }, { 0.0, 1, 64, true }, { 0.0, 2, 33, true }, { 0.2, 4, 36, true } }, 0.24);
        const int orig = sd::ui::theme();
        struct Shot { int theme; int tab; const char* file; };
        const Shot shots[] = { { 3, 0, "ui_c64_arp.png" }, { 3, 1, "ui_c64_bass.png" }, { 4, 2, "ui_neon_lead.png" }, { 0, 0, "ui_amber.png" }, { 3, 3, "ui_c64_digi.png" } };
        for (auto& s : shots)
        {
            sd::ui::setTheme (s.theme);
            ed.applyTheme();
            ed.selectInstr (s.tab);
            ed.pollNow();
            auto img = ed.createComponentSnapshot (ed.getLocalBounds(), true, 1.0f);
            const File f = dir.getChildFile (s.file);
            f.deleteFile();
            FileOutputStream fo (f);
            PNGImageFormat().writeImageToStream (img, fo);
        }
        p.setCurrentProgram (presetIndex ("Desk: Lyhty"));
        render (p, { { 0.0, 1, 50, true } }, 0.40);
        check (p.shownArp[0].load() == 2, "Lyhty step after 400 ms at 120 BPM");
        ed.selectInstr (0);
        ed.pollNow();
        bool foundDesk = false;
        for (auto* panel : ed.getChildren())
            if (panel->isVisible() && dynamic_cast<InstrPanel*> (panel))
                for (auto* child : panel->getChildren())
                    if (auto* desk = dynamic_cast<InstrumentDesk*> (child))
                    {
                        desk->setVisible (true);
                        desk->refresh();
                        desk->poll();
                        foundDesk = desk->getWidth() > 750 && desk->getHeight() > 500;
                    }
        check (foundDesk, "instrument desk layout");
        const auto shot = ed.createComponentSnapshot (ed.getLocalBounds(), true, 1.0f);
        const auto target = dir.getChildFile ("ui_c64_desk.png");
        target.deleteFile();
        FileOutputStream stream (target);
        check (PNGImageFormat().writeImageToStream (shot, stream), "desk snapshot");
        p.setBeat (sd::Beat::example (1));
        render (p, { { 0.0, 1, 50, true }, { 0.0, 2, 38, true }, { 0.0, 3, 74, true } }, .52);
        ed.selectInstr (4);
        ed.pollNow();
        const auto beatShot = ed.createComponentSnapshot (ed.getLocalBounds(), true, 1.0f);
        const auto beatFile = dir.getChildFile ("ui_tracker.png");
        beatFile.deleteFile();
        FileOutputStream beatStream (beatFile);
        check (PNGImageFormat().writeImageToStream (beatShot, beatStream), "tracker snapshot");
        p.setPattern(sd::Pattern::example());
        ed.selectInstr(5);
        ed.pollNow();
        const auto patternShot=ed.createComponentSnapshot(ed.getLocalBounds(),true,1.0f);
        const auto file=dir.getChildFile("ui_pattern.png");
        file.deleteFile();
        FileOutputStream patternStream(file);
        check(PNGImageFormat().writeImageToStream(patternShot,patternStream),"pattern snapshot");
        bool testedKeys=false;
        for(auto* child:ed.getChildren())
            if(auto* panel=dynamic_cast<PatternPanel*>(child))
            {
                auto key=[&](int code,int mod=0)
                {
                    check(panel->keyPressed(KeyPress(code,ModifierKeys(mod),0)), "pattern key handled");
                };
                key('Z'); key('Q');
                key(KeyPress::homeKey);
                key(KeyPress::downKey,ModifierKeys::shiftModifier);
                key('C',ModifierKeys::ctrlModifier);
                key(KeyPress::rightKey);
                key('V',ModifierKeys::ctrlModifier);
                auto state=p.getPattern();
                check(state.data[0][1][1].note==48 && state.data[0][2][1].note==60,"two row clipboard");
                key('Z',ModifierKeys::ctrlModifier);
                check(p.getPattern().data[0][1][1].note==0,"undo paste");
                key('Y',ModifierKeys::ctrlModifier);
                check(p.getPattern().encode()==state.encode(),"redo paste");
                key(KeyPress::F7Key);
                check(p.songCommand.load()==2,"play from cursor");
                key(KeyPress::F8Key);
                check(p.songCommand.load()==-1,"stop pattern");
                MemoryBlock saved;
                p.getStateInformation(saved);
                p.setPattern({});
                p.setStateInformation(saved.getData(),int(saved.getSize()));
                check(p.getPattern().encode()==state.encode(),"pattern state round trip");
                testedKeys=true;
            }
        check(testedKeys,"pattern panel");
        TestHost host;
        p.setPlayHead(&host);
        host.info.setBpm(142.);
        host.info.setIsPlaying(true);
        host.info.setPpqPosition(9.25);
        p.setPattern(sd::Pattern::example());
        setParam(p,"hostsync",1);
        setParam(p,"hostlpb",4);
        setParam(p,"sidx",1);
        setParam(p,"i1_swarm",.48f);
        setParam(p,"i2_swarm",.21f);
        setParam(p,"i3_swarm",.74f);
        setParam(p,"i3_xfm",.63f);
        setParam(p,"sidxfb",.45f);
        setParam(p,"i3_xram",.85f);
        setParam(p,"i3_xmorph",.41f);
        setParam(p,"xcell31",12);
        sd::Reader xReader(p.apvts);
        sd::Instr leadX;
        xReader.instr(2,leadX);
        check(std::abs(leadX.sidx.swarm-.74)<.001 && std::abs(leadX.sidx.cross-.63)<.001
              && std::abs(xReader.global().sidxFeedback-.45)<.001,"SID-X automation mapping");
        check(xReader.global().waveRam.data[31]==12 && std::abs(leadX.sidx.ram-.85)<.001
              && std::abs(leadX.sidx.morph-.41)<.001,"Wave RAM mapping");
        setParam(p,"xcell31",0);
        AudioBuffer<float> tmp(2,256);
        MidiBuffer midi;
        auto tick=[&] { p.processBlock(tmp,midi); };
        tick();
        check(p.songCursor==69 && p.clockState==4,"host start at second page");
        host.info.setPpqPosition(2.5);
        tick();
        check(p.songCursor==10,"backward loop");
        setParam(p,"i3_xdepth",.78f);
        setParam(p,"i3_xbend",.39f);
        setParam(p,"i3_xrot",.22f);
        setParam(p,"xsag",.45f);
        xReader.instr(2,leadX);
        check(std::abs(leadX.sidx.bits.depth-.78)<.001 && std::abs(xReader.global().wear.sag-.45)<.001,"Bit lab mapping");
        for(int tab:{5,6,7,8})
        {
            ed.selectInstr(std::min(tab,6)); ed.showWaves(tab==7); if(tab==8) ed.showBits(true); ed.pollNow();
            auto picture=ed.createComponentSnapshot(ed.getLocalBounds(),true,1.f);
            auto png=dir.getChildFile(tab==5?"ui_host.png":tab==6?"ui_sidx.png":tab==7?"ui_wave.png":"ui_bits.png");
            png.deleteFile();
            FileOutputStream output(png);
            check(PNGImageFormat().writeImageToStream(picture,output),"host and oscillator snapshots");
        }
        host.info.setIsPlaying(false);
        tick();
        check(p.songCursor==-1 && p.clockState==2,"host stop");
        host.info=AudioPlayHead::PositionInfo{};
        host.info.setIsPlaying(true);
        tick();
        check(p.clockState==5 && p.songCursor==0,"tempo-only fallback");
        p.setPlayHead(nullptr);
        tick();
        check(p.songCursor==-1,"host detached");
        sd::ui::setTheme (orig);
    }

    std::printf (failures == 0 ? "OK\n" : "%d FAILURES\n", failures);
    return failures == 0 ? 0 : 1;
}
