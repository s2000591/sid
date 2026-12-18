#pragma once
// Moottori (ei JUCEa): reSIDfp-piirit ja niiden päällä C64-musiikin soittorutiini.
//
// Soittorutiini toimii kuten C64:n musiikkirutiinit: kehyksen välein (PAL 50,125 Hz, NTSC 59,826 Hz) jokaisen äänen
// taajuus-, aalto- ja pulssirekisterit kirjoitetaan uudelleen taulukoiden, vibraton ja pulssipyyhkäisyn mukaan.
// Arpeggio ei käynnistä verhokäyrää uudelleen: vain taajuusrekisteri vaihtuu, kuten C64:llä.
// Arpeggion askel lasketaan näytetarkasti (kehyksinä tai tempoon), ei vain kehysten välein.
//
// Tilat: POLY = kaikki nuotit soittimella 1 vapaille äänille (1–4 piiriä = 3–12 ääntä).
//        ARP  = MIDI-kanava 2 → ääni 2 (soitin 2), kanava 3 → ääni 3 (soitin 3), muut → ääni 1 (soitin 1),
//               jolla kaikki pohjassa olevat nuotit arpeggioituvat (Arp mode = Held).
//        SPLIT = kuten ARP, mutta pääkanavan nuotit jakopisteen alla menevät ääneen 2 (basso).
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>
#include "residfp/residfp.h"
#include "Table.h"

namespace sd
{
constexpr int kMaxChips = 4;
constexpr int kMaxVoices = kMaxChips * 3;
constexpr int kMaxHeld = 16;

enum Mode { mPoly = 0, mArp, mSplit };
enum ArpMode { aOff = 0, aHeld, aChord };
enum ArpDir { dUp = 0, dDown, dUpDown, dPlayed, dRandom };
enum PwMode { pwOff = 0, pwBounce, pwLoop };

// Arpeggion nopeusvalinnat: kehyksiä askeleelle tai nuottiarvo tempoon (neljäsosina)
struct ArpSpeed { const char* name; int frames; double beats; };
inline const std::array<ArpSpeed, 13>& arpSpeeds()
{
    static const std::array<ArpSpeed, 13> s { {
        { "1 frame", 1, 0 }, { "2 frames", 2, 0 }, { "3 frames", 3, 0 }, { "4 frames", 4, 0 }, { "6 frames", 6, 0 },
        { "8 frames", 8, 0 }, { "1/8", 0, 0.5 }, { "1/12", 0, 1.0 / 3.0 }, { "1/16", 0, 0.25 }, { "1/24", 0, 1.0 / 6.0 },
        { "1/32", 0, 0.125 }, { "1/48", 0, 1.0 / 12.0 }, { "1/64", 0, 0.0625 } } };
    return s;
}

struct Instr
{
    int wave = wPulse;          // T/S/P/N-bitit (0x10..0x80)
    bool ring = false, sync = false, filter = false;
    int a = 0, d = 8, s = 10, r = 6;
    double pw = 0.5, pwSweep = 0.0, pwMin = 0.1, pwMax = 0.9;   // pw 0..1, sweep = yksikköä (0..4095) kehyksessä
    int pwMode = pwOff;
    int arpMode = aHeld, arpSpeed = 0, arpDir = dUp, arpOct = 1;
    int tableSpeed = 1;
    int oct = 0;
    double fine = 0;            // sentteinä
    double glideMs = 0;
    bool legato = true, hardRestart = true, testBit = false;   // testBit: hard restart myös testibitillä (Hülsbeck, Laxity)
    double vibDepth = 0, vibRate = 5, vibDelayMs = 300;   // vibDepth puolisävelinä
    double sweep = 0;           // puolisäveliä sekunnissa (rummut, liu'ut)
    double fEnv = 0;            // suotimen cutoffin lisäys nuotin alussa (-1..1 koko alueesta)
    double fEnvMs = 200;        // ...ja sen paluuaika
    Table table;
    FilterTable ftable;
    Chord chord;
};

struct Global
{
    int mode = mArp, chips = 1, model = 0, ntsc = 0, quality = 0, combined = 1;
    double cutoff = 0.5, curve = 0.5;          // 0..1
    int reso = 8, vol = 15;
    bool lp = true, bp = false, hp = false;
    int split = 60;
    double bendRange = 2;
};

// ---------------------------------------------------------------------------------------------------------------
class Engine
{
public:
    Engine() { for (auto& c : chips) c = std::make_unique<Chip>(); }

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        configureChips (true);
        for (auto& v : voices) v = Voice();
        for (int i = 0; i < kMaxVoices; ++i) { voices[(size_t) i].chip = i / 3; voices[(size_t) i].idx = i % 3; }
        held.fill ({});
        frameAcc = 0;
        rng = 0x1234567u;
    }

    // Asetukset: kutsutaan lohkon alussa (äänisäie). Muuttuneet piiriasetukset otetaan käyttöön heti.
    void setGlobal (const Global& g)
    {
        const bool reconf = g.model != glob.model || g.ntsc != glob.ntsc || g.quality != glob.quality
                         || g.combined != glob.combined || g.chips != glob.chips;
        const bool modeChanged = g.mode != glob.mode || g.chips != glob.chips;
        glob = g;
        glob.chips = std::clamp (glob.chips, 1, kMaxChips);
        if (reconf) configureChips (false);
        if (modeChanged) allNotesOff (true);
    }
    void setInstr (int i, const Instr& in) { instr[(size_t) std::clamp (i, 0, 2)] = in; }
    const Global& global() const { return glob; }

    // ---- MIDI ----
    void noteOn (int channel, int note, float /*vel*/)
    {
        const int part = partFor (channel, note);
        if (glob.mode == mPoly) { polyOn (note); return; }
        auto& h = held[(size_t) part];
        h.remove (note);
        h.push (note);
        updatePart (part, true);
    }
    void noteOff (int channel, int note)
    {
        if (glob.mode == mPoly) { polyOff (note); return; }
        // nuotti voi olla siirtynyt jakopisteen yli kanavan vaihtuessa: poistetaan kaikista osista, joissa se on
        for (int p = 0; p < 3; ++p)
            if (held[(size_t) p].contains (note) && (p == partFor (channel, note) || channel <= 0))
            {
                held[(size_t) p].remove (note);
                updatePart (p, false);
            }
        (void) channel;
    }
    void pitchBend (double v) { bend = std::clamp (v, -1.0, 1.0); }   // -1..1
    void modWheel (double v) { mod = std::clamp (v, 0.0, 1.0); }
    void allNotesOff (bool hard = false)
    {
        held.fill ({});
        for (auto& v : voices)
        {
            v.notes.clear();
            if (v.active) { v.gate = false; v.releasing = true; }
            if (hard) { v.active = false; v.releasing = false; }
        }
        if (hard) for (auto& c : chips) c->sid.reset();
    }

    // ---- ääni ----
    // out: mono, n näytettä. bpm arpeggion tempotahdistukseen.
    void process (float* out, int n, double bpmIn)
    {
        bpm = bpmIn > 1.0 ? bpmIn : 120.0;
        const double frameRate = clockHz() / (glob.ntsc ? 17095.0 : 19656.0);
        const double framePeriod = fs / frameRate;
        int pos = 0;
        while (pos < n)
        {
            const int len = std::min (kSub, n - pos);
            // kehykset tämän alilohkon alkuun
            frameAcc += len;
            while (frameAcc >= framePeriod) { frameAcc -= framePeriod; frameTick (frameRate); }
            arpTick (len, framePeriod);
            pendingTick();
            writeAll();
            render (out + pos, len);
            pos += len;
        }
    }

    // käyttöliittymälle: soiva arpeggion nuotti (äänisäie kirjoittaa)
    int displayNote (int voice) const
    {
        const auto& v = voices[(size_t) std::clamp (voice, 0, kMaxVoices - 1)];
        return v.active && v.gate ? v.lastNote : -1;
    }
    int numHeld (int part) const { return held[(size_t) std::clamp (part, 0, 2)].n; }
    int heldNote (int part, int i) const { return held[(size_t) std::clamp (part, 0, 2)].v[(size_t) std::clamp (i, 0, kMaxHeld - 1)]; }
    bool voiceGate (int v) const { return voices[(size_t) std::clamp (v, 0, kMaxVoices - 1)].gate; }
    int activeVoices() const { return glob.mode == mPoly ? glob.chips * 3 : 3; }

private:
    static constexpr int kSub = 32;   // alilohko: MIDI ja arpeggio tällä tarkkuudella (~0,7 ms)

    struct Chip
    {
        reSIDfp::residfp sid;
        std::array<int, 25> reg {}, written {};
        double fsweep = 0, fsweepDecay = 0;
        // suodintaulukko: viimeksi soitetun suodatetun soittimen taulukko ohjaa piirin suodinta
        int ftInstr = -1, ftPos = 0, ftTick = 0, ftRep = 0, ftMode = -1, ftReso = -1;
        double ftCut = 0;
        std::vector<short> buf;
    };
    struct NoteList
    {
        std::array<int, kMaxHeld> v {};
        int n = 0;
        void push (int x) { if (n < kMaxHeld) v[(size_t) n++] = x; else { std::rotate (v.begin(), v.begin() + 1, v.end()); v[kMaxHeld - 1] = x; } }
        bool contains (int x) const { for (int i = 0; i < n; ++i) if (v[(size_t) i] == x) return true; return false; }
        void remove (int x) { int k = 0; for (int i = 0; i < n; ++i) if (v[(size_t) i] != x) v[(size_t) k++] = v[(size_t) i]; n = k; }
        void clear() { n = 0; }
        int last() const { return n > 0 ? v[(size_t) n - 1] : -1; }
    };
    struct Voice
    {
        int chip = 0, idx = 0, instr = 0;
        bool active = false, gate = false, releasing = false;
        NoteList notes;                 // soitettavat nuotit (arpeggio kiertää näitä)
        double cur = 60, target = 60;   // glide
        int lastNote = 60;
        // arpeggio
        std::array<int, 64> seq {};
        int seqN = 0, seqPos = 0, seqDir = 1;
        double arpAcc = 0;
        // taulukko ja modulaatiot
        int tPos = 0, tTick = 0, tRep = 0;
        bool tGateOff = false;
        int frames = 0;
        double pw = 2048; int pwDir = 1;
        double sweepOff = 0, vibPh = 0;
        int pendingGate = 0;            // hard restart: monenko alilohkon päästä gate päälle
        int relFrames = 0;
        uint32_t age = 0;
    };

    // ---- piirit ----
    double clockHz() const { return glob.ntsc ? 1022727.0 : 985248.0; }
    void configureChips (bool reset)
    {
        for (auto& c : chips)
        {
            c->sid.setChipModel (glob.model == 0 ? reSIDfp::MOS6581 : reSIDfp::CSG8580);
            c->sid.setCombinedWaveforms (glob.combined == 0 ? reSIDfp::WEAK : glob.combined == 2 ? reSIDfp::STRONG : reSIDfp::AVERAGE);
            c->sid.setSamplingParameters (clockHz(), glob.quality == 0 ? reSIDfp::RESAMPLE : reSIDfp::DECIMATE, fs);
            if (reset) c->sid.reset();
            c->written.fill (-1);
            c->buf.assign (kSub + 16, 0);
        }
    }
    void wr (Chip& c, int r, int v) { c.reg[(size_t) r] = v & 255; }
    void flush (Chip& c)
    {
        for (int r = 0; r < 25; ++r)
            if (c.reg[(size_t) r] != c.written[(size_t) r])
            {
                c.sid.write (r, (unsigned char) c.reg[(size_t) r]);
                c.written[(size_t) r] = c.reg[(size_t) r];
            }
    }
    void render (float* out, int n)
    {
        std::fill (out, out + n, 0.0f);
        const int nc = glob.mode == mPoly ? glob.chips : 1;
        for (int ci = 0; ci < nc; ++ci)
        {
            auto& c = *chips[(size_t) ci];
            flush (c);
            c.sid.clock (c.buf.data(), n);
            for (int i = 0; i < n; ++i) out[i] += (float) c.buf[(size_t) i] * (1.0f / 32768.0f);
        }
    }

    // ---- MIDI-reititys ----
    int partFor (int channel, int note) const
    {
        if (glob.mode == mPoly) return 0;
        if (channel == 2) return 1;
        if (channel == 3) return 2;
        if (glob.mode == mSplit && note < glob.split) return 1;
        return 0;
    }
    void polyOn (int note)
    {
        const int nv = glob.chips * 3;
        int best = -1;
        for (int i = 0; i < nv; ++i) if (voices[(size_t) i].notes.n == 0 && ! voices[(size_t) i].active) { best = i; break; }
        if (best < 0) for (int i = 0; i < nv; ++i) if (voices[(size_t) i].notes.n == 0) { if (best < 0 || voices[(size_t) i].age < voices[(size_t) best].age) best = i; }
        if (best < 0) { best = 0; for (int i = 1; i < nv; ++i) if (voices[(size_t) i].age < voices[(size_t) best].age) best = i; }
        auto& v = voices[(size_t) best];
        v.instr = 0;
        v.notes.clear();
        v.notes.push (note);
        trigger (v, true);
    }
    void polyOff (int note)
    {
        for (int i = 0; i < glob.chips * 3; ++i)
        {
            auto& v = voices[(size_t) i];
            if (v.notes.contains (note)) { v.notes.remove (note); if (v.notes.n == 0) release (v); }
        }
    }
    // osan nuotit muuttuivat: päivitetään osan ääni (osa p = ääni p piirillä 0)
    void updatePart (int p, bool added)
    {
        auto& v = voices[(size_t) p];
        v.instr = p;
        const auto& in = instr[(size_t) p];
        const auto& h = held[(size_t) p];
        const bool wasSilent = v.notes.n == 0;
        if (h.n == 0) { v.notes.clear(); release (v); return; }
        v.notes.clear();
        if (in.arpMode == aHeld) for (int i = 0; i < h.n; ++i) v.notes.push (h.v[(size_t) i]);
        else v.notes.push (h.last());   // mono: viimeisin nuotti
        if (wasSilent || ! v.gate) { trigger (v, true); return; }
        // soi jo: legato (ei uutta verhokäyrää) tai uusi isku monotilassa
        if (in.arpMode == aHeld && h.n > 1) { rebuildSeq (v, false); return; }
        if (added && ! in.legato) { trigger (v, true); return; }
        rebuildSeq (v, false);
        v.target = (double) v.notes.last();
        if (in.glideMs <= 0) v.cur = v.target;
    }

    // ---- nuotin alku ja loppu ----
    void trigger (Voice& v, bool resetTable)
    {
        const auto& in = instr[(size_t) v.instr];
        v.active = true; v.releasing = false; v.relFrames = 0;
        v.age = ++ageCounter;
        rebuildSeq (v, true);
        v.target = (double) v.notes.last();
        const bool slide = in.glideMs > 0 && v.gate;
        if (! slide) v.cur = v.target;
        if (resetTable) { v.tPos = 0; v.tTick = 0; v.tRep = 0; v.tGateOff = false; v.frames = 0; v.sweepOff = 0; v.vibPh = 0; }
        v.pw = in.pw * 4095.0; v.pwDir = 1;
        auto& c = *chips[(size_t) v.chip];
        if (in.filter && in.fEnv != 0) { c.fsweep = in.fEnv * 2047.0; c.fsweepDecay = in.fEnvMs; }
        if (in.filter && in.ftable.count > 0)
        {
            c.ftInstr = v.instr; c.ftPos = 0; c.ftTick = 0; c.ftRep = 0; c.ftMode = -1; c.ftReso = -1;
            c.ftCut = glob.cutoff * 2047.0;
            applyFilterStep (c, in.ftable.steps[0], true);
        }
        const int base = v.idx * 7;
        if (in.hardRestart)
        {
            // hard restart: verhokäyrä nollaan ja gate pois hetkeksi, jotta isku on joka kerta sama (ADSR-bugi)
            wr (c, base + 5, 0); wr (c, base + 6, 0);
            wr (c, base + 4, c.reg[(size_t) base + 4] & ~1);
            v.gate = false;
            v.pendingGate = 2;
        }
        else
        {
            wr (c, base + 4, c.reg[(size_t) base + 4] & ~1);
            flush (c);   // gate pois → päälle samalla hetkellä: uusi attack
            v.gate = true;
            v.pendingGate = 0;
        }
    }
    void release (Voice& v)
    {
        if (! v.active) return;
        v.gate = false; v.releasing = true; v.pendingGate = 0;
    }

    // ---- arpeggio ----
    void rebuildSeq (Voice& v, bool restart)
    {
        const auto& in = instr[(size_t) v.instr];
        std::array<int, kMaxHeld> base {};
        int nb = 0;
        if (in.arpMode == aChord)
        {
            const int root = v.notes.last();
            for (int i = 0; i < in.chord.count && nb < kMaxHeld; ++i) base[(size_t) nb++] = root + in.chord.iv[(size_t) i];
        }
        else
        {
            for (int i = 0; i < v.notes.n; ++i) base[(size_t) nb++] = v.notes.v[(size_t) i];
            if (in.arpMode == aOff && nb > 0) { base[0] = base[(size_t) nb - 1]; nb = 1; }
        }
        if (nb == 0) { base[0] = 60; nb = 1; }
        if (in.arpDir != dPlayed && in.arpMode != aChord) std::sort (base.begin(), base.begin() + nb);
        const int oct = nb > 1 || in.arpMode == aChord ? std::clamp (in.arpOct, 1, 4) : 1;
        int n = 0;
        for (int o = 0; o < oct; ++o)
            for (int i = 0; i < nb && n < 64; ++i) v.seq[(size_t) n++] = base[(size_t) i] + 12 * o;
        if (in.arpDir == dDown) std::reverse (v.seq.begin(), v.seq.begin() + n);
        v.seqN = std::max (1, n);
        if (restart) { v.seqPos = in.arpDir == dDown ? 0 : 0; v.seqDir = 1; v.arpAcc = 0; }
        else v.seqPos %= v.seqN;
        v.lastNote = v.seq[(size_t) v.seqPos];
    }
    void arpTick (int len, double framePeriod)
    {
        const int nv = activeVoices();
        for (int i = 0; i < nv; ++i)
        {
            auto& v = voices[(size_t) i];
            if (! v.active || v.seqN <= 1) continue;
            const auto& in = instr[(size_t) v.instr];
            const auto& sp = arpSpeeds()[(size_t) std::clamp (in.arpSpeed, 0, (int) arpSpeeds().size() - 1)];
            const double stepLen = sp.frames > 0 ? sp.frames * framePeriod : sp.beats * 60.0 / bpm * fs;
            v.arpAcc += len;
            while (v.arpAcc >= stepLen) { v.arpAcc -= stepLen; stepArp (v, in.arpDir); }
        }
    }
    void stepArp (Voice& v, int dir)
    {
        if (dir == dRandom) { rng = rng * 1664525u + 1013904223u; v.seqPos = (int) ((rng >> 8) % (uint32_t) v.seqN); }
        else if (dir == dUpDown)
        {
            if (v.seqN > 1)
            {
                if (v.seqPos + v.seqDir >= v.seqN || v.seqPos + v.seqDir < 0) v.seqDir = -v.seqDir;
                v.seqPos += v.seqDir;
            }
        }
        else v.seqPos = (v.seqPos + 1) % v.seqN;
        v.lastNote = v.seq[(size_t) v.seqPos];
    }

    // ---- kehys: taulukot ja modulaatiot ----
    void frameTick (double frameRate)
    {
        const int nv = activeVoices();
        for (int i = 0; i < nv; ++i)
        {
            auto& v = voices[(size_t) i];
            if (! v.active) continue;
            const auto& in = instr[(size_t) v.instr];
            ++v.frames;
            // taulukko
            if (in.table.count > 0)
            {
                if (++v.tTick >= std::max (1, in.tableSpeed))
                {
                    v.tTick = 0;
                    const auto& st = in.table.steps[(size_t) v.tPos];
                    if (++v.tRep >= st.repeat)
                    {
                        v.tRep = 0;
                        if (v.tPos + 1 < in.table.count) ++v.tPos;
                        else if (in.table.loop >= 0) v.tPos = in.table.loop;
                    }
                }
                if (in.table.steps[(size_t) v.tPos].gateOff && v.gate) { v.gate = false; v.tGateOff = true; }
            }
            // pulssi
            if (in.pwMode != pwOff && in.pwSweep > 0)
            {
                const double lo = std::min (in.pwMin, in.pwMax) * 4095.0, hi = std::max (in.pwMin, in.pwMax) * 4095.0;
                v.pw += in.pwSweep * v.pwDir;
                if (in.pwMode == pwBounce)
                {
                    if (v.pw > hi) { v.pw = hi; v.pwDir = -1; }
                    if (v.pw < lo) { v.pw = lo; v.pwDir = 1; }
                }
                else if (v.pw > hi) v.pw = lo;
            }
            // glide, pyyhkäisy ja vibrato
            if (in.glideMs > 0)
            {
                const double k = 1.0 - std::exp (-1000.0 / (frameRate * in.glideMs) * 2.3);
                v.cur += (v.target - v.cur) * k;
            }
            else v.cur = v.target;
            v.sweepOff += in.sweep / frameRate;
            v.vibPh += in.vibRate / frameRate;
            if (v.vibPh > 1.0) v.vibPh -= 1.0;
            // vapautunut ääni hiljenee verhokäyrän mukaan; pidetään auki release-ajan + taulukon ajan
            if (v.releasing && v.frames > 0 && ++v.relFrames > (int) (frameRate * 12.0)) { v.active = false; v.releasing = false; }
        }
        // suotimen pyyhkäisy ja suodintaulukko
        for (auto& cp : chips)
        {
            auto& c = *cp;
            if (c.ftInstr >= 0)
            {
                const auto& in = instr[(size_t) c.ftInstr];
                const auto& ft = in.ftable;
                if (ft.count == 0) c.ftInstr = -1;
                else if (++c.ftTick >= std::max (1, in.tableSpeed))
                {
                    c.ftTick = 0;
                    if (++c.ftRep >= ft.steps[(size_t) c.ftPos].repeat)
                    {
                        c.ftRep = 0;
                        if (c.ftPos + 1 < ft.count) { ++c.ftPos; applyFilterStep (c, ft.steps[(size_t) c.ftPos], true); }
                        else if (ft.loop >= 0) { c.ftPos = ft.loop; applyFilterStep (c, ft.steps[(size_t) c.ftPos], true); }
                        else applyFilterStep (c, ft.steps[(size_t) c.ftPos], false);
                    }
                    else applyFilterStep (c, ft.steps[(size_t) c.ftPos], false);
                }
            }
            if (c.fsweep != 0)
            {
                const double k = std::exp (-1000.0 / (frameRate * std::max (5.0, c.fsweepDecay)) * 2.3);
                c.fsweep *= k;
                if (std::abs (c.fsweep) < 1.0) c.fsweep = 0;
            }
        }
    }
    void pendingTick()
    {
        const int nv = activeVoices();
        for (int i = 0; i < nv; ++i)
        {
            auto& v = voices[(size_t) i];
            if (v.pendingGate > 0 && --v.pendingGate == 0 && ! v.releasing) v.gate = true;
        }
    }

    // ---- rekisterit ----
    void writeAll()
    {
        const int nv = activeVoices();
        const int nc = glob.mode == mPoly ? glob.chips : 1;
        for (int ci = 0; ci < nc; ++ci)
        {
            auto& c = *chips[(size_t) ci];
            int route = 0;
            for (int k = 0; k < 3; ++k)
            {
                const int vi = ci * 3 + k;
                if (vi >= nv) continue;
                auto& v = voices[(size_t) vi];
                const auto& in = instr[(size_t) v.instr];
                if (in.filter) route |= 1 << k;
                writeVoice (c, v, in);
            }
            const double baseCut = c.ftInstr >= 0 ? c.ftCut : glob.cutoff * 2047.0;
            const int cut = std::clamp ((int) std::lround (baseCut + c.fsweep), 0, 2047);
            const int reso = c.ftInstr >= 0 && c.ftReso >= 0 ? c.ftReso : std::clamp (glob.reso, 0, 15);
            const int mode = c.ftInstr >= 0 && c.ftMode >= 0 ? c.ftMode : (glob.lp ? 1 : 0) | (glob.bp ? 2 : 0) | (glob.hp ? 4 : 0);
            wr (c, 0x15, cut & 7);
            wr (c, 0x16, cut >> 3);
            wr (c, 0x17, (reso << 4) | route);
            wr (c, 0x18, (mode << 4) | std::clamp (glob.vol, 0, 15));
        }
        for (auto& cp : chips)
        {
            cp->sid.setFilter6581Curve (glob.curve);
            cp->sid.setFilter8580Curve (glob.curve);
        }
    }
    // suodintaulukon askel: uusi askel (enter) asettaa tilan/resonanssin/cutoffin, muutos tehdään joka tikillä
    static void applyFilterStep (Chip& c, const FilterStep& s, bool enter)
    {
        if (enter)
        {
            if (s.mode >= 0) c.ftMode = s.mode;
            if (s.reso >= 0) c.ftReso = s.reso;
            if (s.setCut) c.ftCut = s.cut;
        }
        if (! s.setCut && s.cut != 0) c.ftCut = std::clamp (c.ftCut + s.cut, 0.0, 2047.0);
    }

    void writeVoice (Chip& c, Voice& v, const Instr& in)
    {
        const int base = v.idx * 7;
        if (! v.active) { wr (c, base + 4, c.reg[(size_t) base + 4] & ~1); return; }
        // aalto ja sävel taulukosta
        int wave = in.wave | (in.ring ? wRing : 0) | (in.sync ? wSync : 0);
        double note;
        const int playNote = v.seqN > 1 ? v.seq[(size_t) v.seqPos] : -1;
        const double baseNote = playNote >= 0 ? (double) playNote + (v.cur - v.target) : v.cur;
        note = baseNote;
        if (in.table.count > 0)
        {
            const auto& st = in.table.steps[(size_t) v.tPos];
            if (! st.useInstrWave) wave = st.wave | (in.ring ? wRing : 0) | (in.sync ? wSync : 0);
            else wave |= st.wave & (wRing | wSync);
            if (st.absolute) note = (double) st.pitch;
            else note = baseNote + st.pitch;
        }
        if (! (in.table.count > 0 && in.table.steps[(size_t) v.tPos].absolute))
        {
            note += in.oct * 12 + in.fine / 100.0 + bend * glob.bendRange;
            const double vdel = in.vibDelayMs / 1000.0 * 50.0;
            const double depth = in.vibDepth + mod * 0.5;
            if (depth > 0 && v.frames >= vdel) note += depth * std::sin (2.0 * 3.14159265358979 * v.vibPh);
        }
        note += v.sweepOff;
        v.lastNote = (int) std::lround (baseNote);
        const double hz = 440.0 * std::pow (2.0, (note - 69.0) / 12.0);
        const int f = std::clamp ((int) std::lround (hz * 16777216.0 / clockHz()), 0, 65535);
        wr (c, base + 0, f & 255);
        wr (c, base + 1, f >> 8);
        const int pw = std::clamp ((int) std::lround (v.pw), 0, 4095);
        wr (c, base + 2, pw & 255);
        wr (c, base + 3, pw >> 8);
        if (v.pendingGate == 0 || ! in.hardRestart)
        {
            wr (c, base + 5, (std::clamp (in.a, 0, 15) << 4) | std::clamp (in.d, 0, 15));
            wr (c, base + 6, (std::clamp (in.s, 0, 15) << 4) | std::clamp (in.r, 0, 15));
        }
        const bool test = in.hardRestart && in.testBit && v.pendingGate > 0;
        wr (c, base + 4, (wave & 0xfe) | (v.gate ? 1 : 0) | (test ? 0x08 : 0));
    }

    double fs = 48000, bpm = 120, frameAcc = 0;
    double bend = 0, mod = 0;
    uint32_t rng = 1, ageCounter = 0;
    Global glob;
    std::array<Instr, 3> instr;
    std::array<std::unique_ptr<Chip>, kMaxChips> chips;
    std::array<Voice, kMaxVoices> voices;
    std::array<NoteList, 3> held;
};
} // namespace sd
