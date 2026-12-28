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
//               Kanava 4 = DIGI (samplet $D418:n kautta), jos se on päällä.
//        SPLIT = kuten ARP, mutta pääkanavan nuotit jakopisteen alla menevät ääneen 2 (basso).
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>
#include "residfp/residfp.h"
#include "Table.h"
#include "Beat.h"
#include "Pattern.h"
#include "SidX.h"
#include "../lib/kirjasto/include/Classics.h"
#include "Digi.h"

namespace sd
{
constexpr int kMaxChips = 4;
constexpr int kMaxVoices = kMaxChips * 3;
constexpr int kMaxHeld = 16;

enum Mode { mPoly = 0, mArp, mSplit };
enum ArpMode { aOff = 0, aHeld, aChord };
enum ArpDir { dUp = 0, dDown, dUpDown, dPlayed, dRandom };
enum VelDest { vOff = 0, vSustain, vFilterEnv };
enum DigiSrc { gOff = 0, gCh4, gCh4Keys };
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
    SidXSettings sidx;
    int wave = wPulse;          // T/S/P/N-bitit (0x10..0x80)
    bool ring = false, sync = false, filter = false;
    int a = 0, d = 8, s = 10, r = 6;
    double pw = 0.5, pwSweep = 0.0, pwMin = 0.1, pwMax = 0.9;   // pw 0..1, sweep = yksikköä (0..4095) kehyksessä
    int pwMode = pwOff;
    bool pwKeep = false;        // pulssi jatkaa nuotista toiseen (Hubbard); muuten jokainen nuotti alkaa alusta (Tel, Galway)
    int arpMode = aHeld, arpSpeed = 0, arpDir = dUp, arpOct = 1;
    int tableSpeed = 1;
    int oct = 0;
    double fine = 0;            // sentteinä
    double glideMs = 0;
    bool legato = true, hardRestart = true, testBit = false;   // testBit: hard restart myös testibitillä (Hülsbeck, Laxity)
    double vibDepth = 0, vibRate = 5, vibDelayMs = 300;   // vibDepth puolisävelinä
    double sweep = 0;           // puolisäveliä sekunnissa (rummut, liu'ut)
    double scoop = 0;           // nuotti alkaa näin monta puolisäveltä sivusta ja liukuu kohdalleen
    double fEnv = 0;            // suotimen cutoffin lisäys nuotin alussa (-1..1 koko alueesta)
    double fEnvMs = 200;        // ...ja sen paluuaika
    int velDest = vOff;         // mihin velocity vaikuttaa
    Table table;
    FilterTable ftable;
    PulseTable ptable;
    Chord chord;
    ArpTable atable;
    bool registerVib = false, mirrorPulse = false;
};

struct Global
{
    WaveRam waveRam;
    ChipWear wear;
    bool sidxOn=false;
    double sidxFeedback=0, sidxTune=.48;
    int mode = mArp, chips = 1, model = 0, ntsc = 0, quality = 0, combined = 1;
    double cutoff = 0.5, curve = 0.5;          // 0..1
    int reso = 8, vol = 15;
    bool lp = true, bp = false, hp = false;
    int split = 60;
    double bendRange = 2;
    bool stereo = false;                       // 2SID: kaksi piiriä vasemmalle ja oikealle
    double width = 1, detune = 6;              // 0..1; piirien viritysero sentteinä (ARP ja SPLIT)
    int digiSrc = gOff, digiSlot = 0;
    bool digiPitched = false, digiGate = false, digiBoost = true;
    double digiRate = 8000, digiLevel = 1;
};

// ---------------------------------------------------------------------------------------------------------------
class Engine
{
public:
    Engine() { for (auto& c : chips) c = std::make_unique<Chip>(); }

    void prepare (double sampleRate)
    {
        resetBeat();
        fs = sampleRate;
        seq = {};
        for (int i=0;i<kMaxChips;++i)
        {
            auto& c=*chips[i];
            c.extra={}; c.feedback={}; c.supply={};
            c.lp.prepare (fs, 750u+i);
            c.mix=0;
        }
        configureChips (true);
        for (auto& v : voices) v = Voice();
        for (int i = 0; i < kMaxVoices; ++i) { voices[(size_t) i].chip = i / 3; voices[(size_t) i].idx = i % 3; }
        assignInstruments();
        clearKeys();
        digiPlay = {};
        digiVal = -1;
        rng = 0x1234567u;
    }

    // Asetukset: kutsutaan lohkon alussa (äänisäie). Muuttuneet piiriasetukset otetaan käyttöön heti.
    void setGlobal (const Global& g)
    {
        const bool reconf = g.model != glob.model || g.ntsc != glob.ntsc || g.quality != glob.quality
                         || g.combined != glob.combined || g.chips != glob.chips;
        const bool modeChanged = g.mode != glob.mode || g.chips != glob.chips || g.stereo != glob.stereo;
        glob = g;
        glob.chips = std::clamp (glob.chips, 1, kMaxChips);
        if (reconf) configureChips (false);
        if (modeChanged) allNotesOff (true);
    }
    void setPattern (const Pattern& a)
    {
        if (seq.on && pattern.chips!=a.chips) stopPattern();
        pattern=a;
    }
    void stopPattern()
    {
        if (seq.on) allNotesOff (true);
    }
    void startPattern (int page, int row, bool chain)
    {
        allNotesOff (true);
        seq.on=true; seq.chain=chain;
        seq.page=std::clamp(page,0,pattern.count-1);
        seq.next=std::clamp(row,0,pattern.length-1);
        assignInstruments();
    }
    bool hosted() const { return seq.host; }
    // Called at the start of each host buffer. PPQ is in quarter notes.
    // On discontinuity, chase held notes, but never replay old drum hits.
    void syncHost(double ppq,double tempo,int lines,int samples)
    {
        if(!std::isfinite(ppq) || std::abs(ppq)>1.e10 || !std::isfinite(tempo) || tempo<=1 || tempo>999)
        { stopPattern(); return; }
        lines=std::clamp(lines,1,32);
        const double rate=tempo/(60.*fs);
        const double period=1./(rate*lines);
        const int cycle=pattern.length*pattern.count;
        double pos=std::fmod(ppq*lines, double(cycle));
        if(pos<0) pos+=cycle;
        if(std::abs(pos-std::round(pos))<1.e-8) pos=std::round(pos);
        if(pos>=cycle) pos=0;
        const int at=int(pos);
        const double frac=pos-at;
        bool seek=!seq.host || seq.lpb!=lines || seq.cycle!=cycle || seq.rows!=pattern.length
                  || std::abs(seq.expect-ppq)>rate*2;
        if(seek)
        {
            startPattern(at/pattern.length,at%pattern.length,true);
            seq.host=true;
            seq.lpb=lines;
            seq.cycle=cycle;
            seq.rows=pattern.length;
            for(int i=0;i<pattern.chips*3;++i)
            {
                if(pattern.data[seq.page][seq.next][i].note) continue;
                for(int back=at-1;back>=0;--back)
                {
                    const int note=pattern.data[back/pattern.length][back%pattern.length][i].note;
                    if(!note) continue;
                    if(note<Pattern::off) playCell(i,{note,0});
                    break;
                }
            }
        }
        seq.expect=ppq+samples*rate;
        seq.period=period;
        // An exact boundary may occur between callbacks. Advance it once.
        if(seek || seq.page*pattern.length+seq.row!=at || seq.left<=0)
        {
            seq.page=at/pattern.length; seq.next=at%pattern.length;
            seq.left=0;
            nextRow();
            if(seek && frac*period>1) seq.hits={};
        }
        seq.left=(1-frac)*period;
    }
    int patternPosition() const { return seq.on && !seq.preview ? seq.page*64+seq.row : -1; }
    void previewCell (int lane, int key)
    {
        if ((seq.on && !seq.preview) || lane<0 || lane>=3*pattern.chips || key<1 || key>133) return;
        startPattern(0,0,false);
        seq.preview=true;
        seq.left=fs*.27;
        playCell(lane,{key,0});
    }
    void setBeat (const Beat& b)
    {
        if (b.enabled != beat.enabled) resetBeat();
        if (b.protect && ! beat.protect) borrowed[2] = {};
        beat = b;
    }
    void runBeat (bool on)
    {
        if (on) stopPattern();
        if (! on)
        {
            resetBeat();
            waitRelease = held[0].n || held[1].n || held[2].n;
        }
        else if (beatOn()) { manualBeat = true; waitRelease = false; }
    }
    void auditionHit (int kit, int level = 3) { borrow (kit, level); }
    bool manualRunning() const { return manualBeat; }
    int beatPosition() const { return beatStep; }
    int borrowedKit (int i) const { return borrowed[std::clamp (i, 0, 2)].kit; }

    void setInstr (int i, const Instr& in) { instr[(size_t) std::clamp (i, 0, 2)] = in; }
    const Global& global() const { return glob; }

    // ---- MIDI ----
    // Jokainen nuotti muistaa, mihin osaan se meni: note off löytää perille, vaikka jakopiste tai asetukset muuttuisivat.
    void noteOn (int channel, int note, float vel)
    {
        if (seq.on) return;
        const int ch = std::clamp (channel, 0, 16);
        note = std::clamp (note, 0, 127);
        auto& own = owner[(size_t) ch][(size_t) note];
        pedalled[(size_t) ch][(size_t) note] = false;
        if (beatOn() && channel == 10)
        {
            const int kit = note == 36 ? Beat::kick : note == 38 ? Beat::snare : note == 42 ? Beat::closed :
                            note == 46 ? Beat::open : note == 45 ? Beat::tom : -1;
            if (kit >= 0)
            {
                if (own > 0 && own <= 3) dropNote (own - 1, note);
                own = 0;
                if (vel > 0) borrow (kit, vel > .78f ? 3 : vel > .42f ? 2 : 1);
                return;
            }
        }
        if (toDigi (channel, note)) { own = kDigiOwner; digiNote (channel, note); return; }
        const int part = partFor (channel, note);
        if (own > 0 && own != part + 1 && own != kDigiOwner && glob.mode != mPoly) dropNote (own - 1, note);
        own = (int8_t) (part + 1);
        partVel[(size_t) part] = std::clamp ((double) vel, 0.0, 1.0);
        if (glob.mode == mPoly) { polyOn (note); return; }
        auto& h = held[(size_t) part];
        h.remove (note);
        h.push (note);
        updatePart (part, true);
    }
    void noteOff (int channel, int note)
    {
        if (seq.on) return;
        const int ch = std::clamp (channel, 0, 16);
        note = std::clamp (note, 0, 127);
        const int own = owner[(size_t) ch][(size_t) note];
        if (own == 0) return;
        if (own == kDigiOwner)
        {
            owner[(size_t) ch][(size_t) note] = 0;
            if (glob.digiGate && digiPlay.note == note) digiPlay.on = false;
            return;
        }
        if (pedal[(size_t) ch]) { pedalled[(size_t) ch][(size_t) note] = true; return; }
        endNote (ch, note);
    }
    // sustain-pedaali (CC 64) kanavittain: nostettaessa vapautuvat nuotit, joiden kosketin on jo ylhäällä
    void sustain (int channel, bool down)
    {
        if (seq.on) return;
        const int ch = std::clamp (channel, 0, 16);
        pedal[(size_t) ch] = down;
        if (down) return;
        for (int n = 0; n < 128; ++n)
            if (pedalled[(size_t) ch][(size_t) n]) { pedalled[(size_t) ch][(size_t) n] = false; endNote (ch, n); }
    }
    // DIGI: paikan sample (omistaja pitää elossa); vaihtuessa soiva loppuu
    void setDigi (int slot, const DigiSample* smp)
    {
        auto& d = digi[(size_t) std::clamp (slot, 0, kDigiSlots - 1)];
        if (d != smp && digiPlay.smp == d) digiPlay = {};
        d = smp;
    }
    void playDigi (int slot, int note = -1, double semis = 0)
    {
        slot = std::clamp (slot, 0, kDigiSlots - 1);
        const auto* smp = digi[(size_t) slot];
        if (smp == nullptr || smp->data.empty()) return;
        digiPlay = {};
        digiPlay.smp = smp; digiPlay.on = true; digiPlay.slot = slot; digiPlay.note = note;
        digiPlay.ratio = std::pow (2.0, semis / 12.0);
    }
    int lastNote (int v) const { return voices[(size_t) std::clamp (v, 0, kMaxVoices - 1)].lastNote; }
    int volumeRegister() const { return chips[0]->reg[0x18] & 15; }
    int digiPlaying() const { return digiPlay.on ? digiPlay.slot : -1; }
    void pitchBend (double v) { bend = std::clamp (v, -1.0, 1.0); }   // -1..1
    void modWheel (double v) { mod = std::clamp (v, 0.0, 1.0); }
    void allNotesOff (bool hard = false)
    {
        hard = hard || seq.on;
        seq = {};
        resetBeat();
        clearKeys();
        digiPlay.on = false;
        for (auto& v : voices)
        {
            v.notes.clear();
            v.collapseIn = 0;
            if (v.active) { v.gate = false; v.releasing = true; v.pendingGate = 0; }
            if (hard) { v.active = false; v.releasing = false; }
        }
        if (hard) assignInstruments();
        if (hard)
            for (auto& c : chips)
            {
                c->sid.reset();
                c->lp.reset(); c->mix=0; c->extra={}; c->feedback={}; c->supply={};
                c->reg.fill (0);
                c->written.fill (-1);   // piirin rekisterit nollautuivat: kaikki kirjoitetaan uudelleen (muuten voimakkuus jäi nollaan)
                c->ftInstr = -1; c->fsweep = 0;
            }
    }

    // ---- ääni ----
    // outL, outR: n näytettä (monona samat). bpm arpeggion tempotahdistukseen.
    void process (float* outL, float* outR, int n, double bpmIn)
    {
        bpm = std::isfinite (bpmIn) && bpmIn > 1.0 && bpmIn < 10000 ? bpmIn : 120.0;
        const double frameRate = frameHz();
        const double framePeriod = fs / frameRate;
        int pos = 0;
        while (pos < n)
        {
            int len = std::min (kSub, n - pos);
            if(seq.on && seq.left<=0)
            {
                if(seq.preview) stopPattern();
                else nextRow();
            }
            const int nv=activeVoices();
            if(seq.on)
            {
                len=std::min(len,int(std::ceil(seq.left)));
                for(auto& h:seq.hits) if(h.kit>=0) len=std::min(len,h.length-h.age);
            }
            if (beatOn())
            {
                beatTick();
                if (remaining > 0) len = std::min (len, int (std::ceil (remaining)));
                for (auto& hit : borrowed)
                    if (hit.kit >= 0) len = std::min (len, hit.length - hit.age);
            }
            for (int i = 0; i < nv; ++i) if (voices[(size_t) i].pendingGate > 0) len = std::min (len, voices[(size_t) i].pendingGate);
            // kehykset: jokaisella äänellä on oma kello, joka alkaa nuotista. Taulukon ensimmäinen askel on siis aina yhtä pitkä.
            for (int i = 0; i < nv; ++i)
            {
                auto& v = voices[(size_t) i];
                if (! v.active) continue;
                v.frameAcc += len;
                while (v.frameAcc >= framePeriod) { v.frameAcc -= framePeriod; voiceFrame (v, frameRate); }
            }
            for (int ci = 0; ci < activeChips(); ++ci)
            {
                auto& c = *chips[(size_t) ci];
                c.frameAcc += len;
                while (c.frameAcc >= framePeriod) { c.frameAcc -= framePeriod; chipFrame (c, frameRate); }
            }
            collapseTick (len);
            arpTick (len, framePeriod);
            digiTick (len);
            writeAll();
            render (outL + pos, outR + pos, len);
            if (beatOn()) beatAdvance (len);
            if(seq.on)
            {
                seq.left-=len;
                for(auto& h:seq.hits) if(h.kit>=0 && (h.age+=len)>=h.length) h={};
            }
            for (int i = 0; i < nv; ++i)
            {
                auto& v = voices[(size_t) i];
                if (v.pendingGate > 0 && (v.pendingGate -= len) <= 0)
                {
                    v.pendingGate = 0;
                    if (! v.releasing) { v.gate = true; chips[(size_t) v.chip]->sid.restartRate (v.idx); }
                }
            }
            pos += len;
        }
    }

    // käyttöliittymälle: taulukoiden soiva askel (-1 = ei soi)
    int tablePos (int i) const
    {
        const auto* v = shownVoice (i);
        return v != nullptr && instr[(size_t) i].table.count > 0 ? v->tPos : -1;
    }
    int arpTablePos (int i) const
    {
        const auto* v = shownVoice (i);
        return v && v->aPos < instr[(size_t) i].atable.count ? v->aPos : -1;
    }
    int pulsePos (int i) const
    {
        const auto* v = shownVoice (i);
        return v != nullptr && instr[(size_t) i].ptable.count > 0 && ! v->pDone ? v->pPos : -1;
    }
    // testeille: äänen rekisterit sellaisina kuin ne piirille kirjoitetaan
    int pulseRegister (int v) const { const auto& c = *chips[(size_t) (v / 3)]; const int b = (v % 3) * 7; return c.reg[(size_t) b + 2] | (c.reg[(size_t) b + 3] << 8); }
    int freqRegister (int v) const { const auto& c = *chips[(size_t) (v / 3)]; const int b = (v % 3) * 7; return c.reg[(size_t) b] | (c.reg[(size_t) b + 1] << 8); }
    int filterPos (int i) const
    {
        const auto* v = shownVoice (i);
        if (v == nullptr) return -1;
        const auto& c = *chips[(size_t) v->chip];
        return c.ftInstr == i && instr[(size_t) i].ftable.count > 0 ? c.ftPos : -1;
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
    int activeChips() const { return seq.on ? pattern.chips : glob.mode == mPoly ? glob.chips : glob.stereo ? 2 : 1; }
    int activeVoices() const { return activeChips() * 3; }
    bool isStereo() const { return (seq.on || glob.stereo) && activeChips() > 1; }

private:
    static constexpr int kSub = 32;   // alilohko: MIDI ja arpeggio tällä tarkkuudella (~0,7 ms)
    static constexpr int8_t kDigiOwner = 9;
    static constexpr double kRestartMs = 1.3;   // hard restart: gate pois näin kauan
    static constexpr double kCollapseMs = 60;   // arpeggion nuotit irtoavat vasta tämän jälkeen (häntä soi sointuna)

    struct Chip
    {
        reSIDfp::residfp sid;
        std::array<int, 25> reg {}, written {};
        double fsweep = 0, fsweepDecay = 0;
        double frameAcc = 0, curveSet = -1;
        // suodintaulukko: viimeksi soitetun suodatetun soittimen taulukko ohjaa piirin suodinta
        int ftInstr = -1, ftPos = 0, ftTick = 0, ftRep = 0, ftMode = -1, ftReso = -1;
        double ftCut = 0;
        std::vector<short> buf;
        std::array<SidXVoice,3> extra {};
        FilterReturn feedback;
        Supply supply;
        kh::Korg35 lp;
        float mix=0;
        double hz=2000;
    };
    Pattern pattern;
    struct Transport
    {
        bool on=false, chain=false, preview=false, host=false;
        int lpb=4, cycle=0, rows=0;
        double expect=0;
        int page=0, row=0, next=0;
        double left=0, period=1;
        std::array<int,9> effects {}, last {}, from {};
        std::array<Borrow,9> hits {};
    } seq;
    void playCell (int i, Pattern::Cell cell)
    {
        auto& v=voices[i];
        seq.effects[i]=cell.fx;
        seq.from[i]=seq.last[i];
        if (!cell.note) return;
        seq.hits[i]={};
        v.notes.clear();
        if (cell.note>=Pattern::off)
        {
            release(v);
            if(cell.note>=Pattern::drum)
                seq.hits[i].start(cell.note-Pattern::drum,3,fs);
            return;
        }
        v.notes.push(cell.note);
        v.vel=1;
        trigger(v,true);
    }
    void nextRow()
    {
        if(seq.next>=pattern.length)
        {
            seq.next=0;
            if(seq.chain) ++seq.page;
        }
        seq.page%=pattern.count;
        seq.row=seq.next++;
        if(!seq.host) seq.period=fs*15.0/(pattern.tempo ? pattern.tempo : bpm);
        seq.left+=seq.period;
        for(int i=0;i<pattern.chips*3;++i) playCell(i,pattern.data[seq.page][seq.row][i]);
    }
    Beat beat;
    std::array<Borrow, 3> borrowed {};
    std::array<int, 3> fx {}, previousPitch {}, startPitch {};

    bool manualBeat = false, waitRelease = false;
    int beatStep = -1, beatAge = 0, idleSamples = 0;
    double remaining = 0, stepSamples = 1;

    bool beatOn() const { return !seq.on && beat.enabled && glob.mode != mPoly; }
    void resetBeat()
    {
        borrowed = {}; fx = {}; previousPitch = {}; startPitch = {};
        manualBeat = waitRelease = false;
        beatStep = -1; remaining = 0; idleSamples = 0; beatAge = 0;
    }
    void borrow (int kit, int level)
    {
        if (! beatOn() || kit < 0 || kit >= Beat::drums || level < 1) return;
        const int preferred = kit == Beat::kick || kit == Beat::tom ? 1 : 0;
        const int limit = beat.protect ? 2 : 3;
        int target = -1;
        if (kit == Beat::closed || kit == Beat::open)
            for (int k = 0; k < limit; ++k)
                if (borrowed[k].kit == Beat::open || borrowed[k].kit == Beat::closed) target = k;
        // First use a silent voice, then borrow a sounding part. Never displace a simultaneous hit.
        for (int pass = 0; pass < 3 && target < 0; ++pass)
            for (int i = 0; i < limit; ++i)
            {
                const int k = i == 0 ? preferred : i == 1 ? 1 - preferred : 2;
                if (pass == 0 && (voices[k].gate || voices[k].pendingGate)) continue;
                if (borrowed[k].kit >= 0 && (pass < 2 || borrowed[k].age == 0)) continue;
                target = k; break;
            }
        if (target >= 0) borrowed[target].start (kit, std::clamp (level, 1, 3), fs);
    }
    void beatTick()
    {
        if (! beatOn()) return;
        if (waitRelease)
        {
            if (held[0].n || held[1].n || held[2].n) return;
            waitRelease = false;
        }
        if (manualBeat || held[0].n || held[1].n || held[2].n) idleSamples = 0;
        else if (beatStep < 0 || idleSamples >= fs * 15.0 / bpm)
        {
            beatStep = -1; fx = {}; remaining = 0;
            return;
        }
        else if (remaining <= 0) { fx = {}; return; }
        if (remaining > 0) return;
        beatStep = (beatStep + 1) % std::clamp (beat.length, 1, 16);
        const double swing = (beat.length % 2 && beatStep == beat.length - 1) ? 0 : std::clamp (beat.swing, 0, 50) * .01;
        stepSamples = std::max (1.0, fs * 15.0 / bpm * (1 + (beatStep % 2 ? -swing : swing)));
        remaining += stepSamples;
        beatAge = 0;
        for (int k = 0; k < 3; ++k)
        {
            fx[k] = beat.cells[Beat::drums+k][beatStep];
            startPitch[k] = previousPitch[k];
        }
        for (int k : { Beat::kick, Beat::snare, Beat::tom, Beat::closed, Beat::open })
            if (beat.cells[k][beatStep]) borrow (k, beat.cells[k][beatStep]);
    }
    void beatAdvance (int n)
    {
        if (beatStep >= 0)
        {
            if (remaining > 0) { remaining -= n; beatAge += n; }
            if (! manualBeat && ! held[0].n && ! held[1].n && ! held[2].n) idleSamples += n;
        }
        for (auto& hit : borrowed)
            if (hit.kit >= 0 && (hit.age += n) >= hit.length) hit = {};
    }
    double progress() const { return std::min (1.0, beatAge / stepSamples); }
    void writeHit (Chip& c, int k, const Borrow& hit)
    {
        int wave, pw;
        const int reg = 7 * k;
        const int freq = std::clamp (int (std::lround (hit.voice (fs, wave, pw) * 16777216.0 / clockHz())), 1, 65535);
        const bool start = hit.age < fs * .0009, end = hit.length - hit.age < fs * .002;
        if (hit.age == 0) c.sid.restartRate (k);
        wr (c, reg, freq); wr (c, reg + 1, freq >> 8);
        wr (c, reg + 2, pw); wr (c, reg + 3, pw >> 8);
        wr (c, reg + 4, wave | (start || end ? 0 : 1));
        const int decay = hit.kit == Beat::closed ? 2 : hit.kit == Beat::open ? 6 : 5;
        wr (c, reg + 5, decay + hit.level - 2);
        wr (c, reg + 6, 0);
    }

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
        int aPos = 0, aRep = 0;
        // taulukko ja modulaatiot
        int tPos = 0, tTick = 0, tRep = 0;
        bool tGateOff = false;
        int frames = 0;
        double pw = 2048; int pwDir = 1;
        int pPos = 0, pTick = 0, pRep = 0;   // pulssitaulukko
        bool pDone = true, pwInit = false;
        double sweepOff = 0, vibPh = 0;
        bool vibOn = false;
        double scoopOff = 0, scoopStep = 0;
        int pendingGate = 0;            // hard restart: monenko näytteen päästä gate päälle
        int collapseIn = 0;             // irrotetut nuotit poistuvat arpeggiosta näin monen näytteen päästä
        double frameAcc = 0, vel = 1;
        int relFrames = 0;
        uint32_t age = 0;
    };

    // ---- piirit ----
    double clockHz() const { return glob.ntsc ? 1022727.0 : 985248.0; }
    double frameHz() const { return clockHz() / (glob.ntsc ? 17095.0 : 19656.0); }
    // tilassa ARP ja SPLIT ääni k soittaa aina soitinta k, POLY:ssa kaikki soitinta 1 (myös hiljaisen äänen suodinreititys)
    void assignInstruments() { for (auto& v : voices) v.instr = !seq.on && glob.mode == mPoly ? 0 : v.idx; }
    void configureChips (bool reset)
    {
        for (auto& c : chips)
        {
            c->sid.setChipModel (glob.model == 0 ? reSIDfp::MOS6581 : reSIDfp::CSG8580);
            c->sid.setCombinedWaveforms (glob.combined == 0 ? reSIDfp::WEAK : glob.combined == 2 ? reSIDfp::STRONG : reSIDfp::AVERAGE);
            c->sid.setSamplingParameters (clockHz(), glob.quality == 0 ? reSIDfp::RESAMPLE : reSIDfp::DECIMATE, fs);
            if (reset) c->sid.reset();
            c->written.fill (-1);
            c->curveSet = -1;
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
    void render (float* outL, float* outR, int n)
    {
        std::fill (outL, outL + n, 0.0f);
        std::fill (outR, outR + n, 0.0f);
        const int nc = activeChips();
        const bool st = isStereo();
        const float w = (float) std::clamp (glob.width, 0.0, 1.0);
        for (int ci = 0; ci < nc; ++ci)
        {
            auto& c = *chips[(size_t) ci];
            flush (c);
            const bool ext = glob.digiSrc != gOff && glob.model == 1 && glob.digiBoost;
            c.sid.input (ext ? -32000 : 0);   // digiboost: tasajännite EXT IN -tuloon, kuten 8580-koneisiin tehtiin
            double initialPhase[3] {};
            for(int k=0;k<3;++k)
                if(glob.sidxOn || c.extra[k].crossLevel>0)
                    initialPhase[k]=c.sid.voicePhase(k)/16777216.;
            // DIGI kirjoittaa $D418:n kesken alilohkon
            int done = 0;
            if (digiOnChip (ci))
                for (int k = 0; k < digiEvN; ++k)
                {
                    const auto& e = digiEv[(size_t) k];
                    if (e.at > done) { c.sid.clock (c.buf.data() + done, e.at - done); done = e.at; }
                    const int r = (c.reg[0x18] & 0xf0) | e.val;
                    c.reg[0x18] = c.written[0x18] = r;
                    c.sid.write (0x18, (unsigned char) r);
                }
            if (done < n) c.sid.clock (c.buf.data() + done, n - done);
            // ARP/SPLIT: sama soitto kahdella piirillä, summa pitää yhden piirin tason. POLY: piirit vuorotellen laidoille.
            float gl = 1, gr = 1;
            if (seq.on && nc>1)
            {
                const float pan=ci==0 ? -.38f : ci==1 ? .38f : 0.f;
                const float gain=1.f/std::sqrt(float(nc));
                gl=gain*(1-pan); gr=gain*(1+pan);
            }
            else if (st)
            {
                const float near = glob.mode == mPoly ? 1.0f : 0.5f * (1.0f + w), far = glob.mode == mPoly ? 1.0f - w : 0.5f * (1.0f - w);
                gl = (ci & 1) == 0 ? near : far;
                gr = (ci & 1) == 0 ? far : near;
            }
            float extra[kSub] {};
            for(int k=0;k<3;++k)
            {
                auto& osc=c.extra[k];
                if(!glob.sidxOn && osc.silent()) continue;
                const int vi=3*ci+k;
                const auto& v=voices[vi];
                const auto& in=instr[v.instr].sidx;
                const bool hit=(seq.on ? seq.hits[vi] : borrowed[k]).kit>=0;
                const double pitch=freqRegister(vi)*clockHz()/16777216.0;
                const double env=v.active && !hit ? c.sid.voiceEnvelope(k)/255.*glob.vol/15. : 0.;
                const int src=(k+2)%3, si=3*ci+src;
                const bool valid=voices[si].active && (seq.on ? seq.hits[si] : borrowed[src]).kit<0;
                const double width=(c.reg[k*7+2]+256*(c.reg[k*7+3]&15))/4096.;
                Neighbour modulator { initialPhase[src],freqRegister(si)*clockHz()/16777216.,
                                     valid ? c.sid.voiceEnvelope(src)/255.:0.,width };
                osc.add(extra,n,fs,pitch,env,in,glob.sidxOn,modulator,&glob.waveRam,glob.wear);
            }
            const auto f=ci<3 ? pattern.lp[ci] : Pattern::LP{};
            const bool wet=f.mode!=0;
            const double send=glob.sidxOn ? glob.sidxFeedback:0;
            const double tune=110*std::exp2(5*glob.sidxTune);
            const double slew=1-std::exp(-200/fs), pole=1-std::exp(-220/fs);
            const double hz=60*std::exp2(f.cutoff*.08);
            if(wet)
            {
                if(c.mix==0) { c.lp.reset(); c.hz=hz; }
                c.lp.setVariant(f.mode-1);
                c.lp.setResonance(f.resonance*.008);
                c.lp.setDrive(f.drive*.01);
            }
            for (int i = 0; i < n; ++i)
            {
                float x = (float) c.buf[(size_t) i] * (1.0f / 32768.0f) + extra[i];
                x=c.supply.process(x,glob.wear,glob.sidxOn,slew);
                if(send>0 || c.feedback.gain>0)
                    x=c.feedback.process(x,send,tune,fs,slew,pole);
                if(wet || c.mix>0)
                {
                    c.mix=std::clamp(c.mix+float((wet?200:-200)/fs),0.f,1.f);
                    c.hz+=(hz-c.hz)*(1-std::exp(-200/fs));
                    c.lp.setCutoff(c.hz);
                    x+=c.mix*(.5f*c.lp.process(2*x)-x);
                }
                outL[i] += x * gl; outR[i] += x * gr;
            }
        }
    }

    // ---- DIGI ----
    bool digiOnChip (int ci) const { return ci == 0 || (ci == 1 && isStereo()); }
    bool toDigi (int channel, int note) const
    {
        if (glob.digiSrc == gOff) return false;
        return channel == 4 || (glob.digiSrc == gCh4Keys && note >= kDigiBaseNote && note < kDigiBaseNote + kDigiSlots);
    }
    void digiNote (int channel, int note)
    {
        if (glob.digiPitched && channel == 4) playDigi (glob.digiSlot, note, note - 60);
        else playDigi ((((note - kDigiBaseNote) % kDigiSlots) + kDigiSlots) % kDigiSlots, note);
    }
    // alilohkon rekisterikirjoitukset valitulla näytetaajuudella; lopuksi voimakkuus palaa nupin arvoon
    void digiTick (int len)
    {
        digiEvN = 0;
        auto put = [this] (int at, int val) { if (val != digiVal && digiEvN < (int) digiEv.size()) { digiEv[(size_t) digiEvN++] = { at, val < 0 ? std::clamp (glob.vol, 0, 15) : val }; digiVal = val; } };
        if (! digiPlay.on || digiPlay.smp == nullptr) { put (0, -1); return; }
        const double step = std::max (1.0, fs / std::clamp (glob.digiRate, 1000.0, 22050.0));
        const auto& d = digiPlay.smp->data;
        const double inc = digiPlay.smp->rate / fs * step * digiPlay.ratio;
        while (digiPlay.next < len)
        {
            const int at = std::clamp ((int) digiPlay.next, 0, len - 1);
            const auto i0 = (size_t) digiPlay.pos;
            if (i0 >= d.size()) { digiPlay.on = false; put (at, -1); return; }
            // kirjoitusten välin keskiarvo: vaimentaa laskostumista ennen neljän bitin pyöristystä
            const size_t cnt = std::min (d.size() - i0, (size_t) std::clamp (inc, 1.0, 64.0));
            double sum = 0;
            for (size_t k = 0; k < cnt; ++k) sum += d[i0 + k];
            const double x = sum / (double) cnt / 127.0;
            put (at, std::clamp ((int) std::lround (7.5 + 7.5 * std::clamp (glob.digiLevel, 0.0, 1.0) * x), 0, 15));
            digiPlay.pos += inc;
            digiPlay.next += step;
        }
        digiPlay.next -= len;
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
    void clearKeys()
    {
        held.fill ({});
        for (auto& a : owner) a.fill (0);
        for (auto& a : pedalled) a.fill (false);
        pedal.fill (false);
    }
    void endNote (int ch, int note)
    {
        const int own = owner[(size_t) ch][(size_t) note];
        owner[(size_t) ch][(size_t) note] = 0;
        if (own <= 0 || own == kDigiOwner) return;
        if (glob.mode == mPoly) polyOff (note); else dropNote (own - 1, note);
    }
    void dropNote (int part, int note)
    {
        auto& h = held[(size_t) part];
        if (! h.contains (note)) return;
        h.remove (note);
        if (! held[0].n && ! held[1].n && ! held[2].n) waitRelease = false;
        updatePart (part, false);
    }
    const Voice* shownVoice (int i) const
    {
        const Voice* best = nullptr;
        if (glob.mode != mPoly) best = &voices[(size_t) std::clamp (i, 0, 2)];
        else if (i == 0) for (int k = 0; k < glob.chips * 3; ++k) if (voices[(size_t) k].active && (best == nullptr || voices[(size_t) k].age > best->age)) best = &voices[(size_t) k];
        return best != nullptr && best->active && (best->gate || best->pendingGate > 0 || best->relFrames < 50) ? best : nullptr;
    }
    void polyOn (int note)
    {
        const int nv = glob.chips * 3;
        int best = -1;
        for (int i = 0; i < nv; ++i) if (voices[(size_t) i].notes.contains (note)) { best = i; break; }   // sama nuotti uudelleen (pedaali)
        // stereona vapaat äänet otetaan piireiltä vuorotellen, jotta sointu jakautuu laidoille
        if (best < 0) for (int k = 0; k < nv; ++k)
        {
            const int i = glob.stereo ? (k % glob.chips) * 3 + k / glob.chips : k;
            if (voices[(size_t) i].notes.n == 0 && ! voices[(size_t) i].active) { best = i; break; }
        }
        if (best < 0) for (int i = 0; i < nv; ++i) if (voices[(size_t) i].notes.n == 0) { if (best < 0 || voices[(size_t) i].age < voices[(size_t) best].age) best = i; }
        if (best < 0) { best = 0; for (int i = 1; i < nv; ++i) if (voices[(size_t) i].age < voices[(size_t) best].age) best = i; }
        auto& v = voices[(size_t) best];
        v.instr = 0;
        v.vel = partVel[0];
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
    // osan nuotit muuttuivat: päivitetään osan ääni (osa p = ääni p piirillä 0, 2SID:ssä myös piirillä 1)
    void updatePart (int p, bool added)
    {
        for (int ci = 0; ci < activeChips(); ++ci) updatePartVoice (voices[(size_t) (ci * 3 + p)], p, added, false);
    }
    void updatePartVoice (Voice& v, int p, bool added, bool collapse)
    {
        v.instr = p;
        const auto& in = instr[(size_t) p];
        const auto& h = held[(size_t) p];
        const bool wasSilent = v.notes.n == 0;
        // kaikki irti: arpeggion sävelet jäävät kiertämään release-ajaksi
        if (h.n == 0) { v.notes.clear(); v.collapseIn = 0; release (v); return; }
        // osa irti: odotetaan hetki, koska sormet eivät nouse yhtä aikaa
        if (! added && ! collapse && in.arpMode == aHeld && ! wasSilent) { v.collapseIn = std::max (1, (int) (kCollapseMs * 0.001 * fs)); return; }
        v.collapseIn = 0;
        v.notes.clear();
        if (in.arpMode == aHeld) for (int i = 0; i < h.n; ++i) v.notes.push (h.v[(size_t) i]);
        else v.notes.push (h.last());   // mono: viimeisin nuotti
        if (added) v.vel = partVel[(size_t) p];
        if (wasSilent || (! v.gate && v.pendingGate == 0)) { if (added || ! v.tGateOff) trigger (v, true); return; }
        // soi jo: legato (ei uutta verhokäyrää) tai uusi isku monotilassa
        if (in.arpMode == aHeld && h.n > 1) { rebuildSeq (v, false); return; }
        if (added && ! in.legato) { trigger (v, true); return; }
        rebuildSeq (v, false);
        v.target = (double) v.notes.last();
        if (in.glideMs <= 0) v.cur = v.target;
    }
    void collapseTick (int len)
    {
        if (glob.mode == mPoly) return;
        for (int i = 0; i < activeVoices(); ++i)
        {
            auto& v = voices[(size_t) i];
            if (v.collapseIn > 0 && (v.collapseIn -= len) <= 0) { v.collapseIn = 0; updatePartVoice (v, v.idx, false, true); }
        }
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
        if (resetTable) { v.tPos = 0; v.tTick = 0; v.tRep = 0; v.tGateOff = false; v.frames = 0; v.sweepOff = 0; v.vibPh = 0; v.vibOn = false; }
        if (! (in.pwKeep && v.pwInit)) startPulse (v, in);
        v.pwInit = true;
        // scoop: uusi isku alkaa sivusta ja liukuu kohdalleen tasaisesti (Glide-ajassa, tai 12 kehyksessä kuten Jeroen Telillä)
        v.scoopOff = slide ? 0.0 : in.scoop;
        v.scoopStep = in.scoop / std::max (1.0, in.glideMs > 0 ? in.glideMs * 0.001 * frameHz() : 12.0);
        // kehyskello ja arpeggio alkavat siitä, kun gate aukeaa
        const int restart = in.hardRestart ? std::max (1, (int) std::lround (kRestartMs * 0.001 * fs)) : 0;
        v.frameAcc = -restart;
        v.arpAcc = -restart;
        v.aPos = v.aRep = 0;
        auto& c = *chips[(size_t) v.chip];
        const double fEnv = in.fEnv * (in.velDest == vFilterEnv ? v.vel : 1.0);
        if (in.filter && (fEnv != 0 || in.ftable.count > 0)) c.frameAcc = -restart;
        if (in.filter && in.fEnv != 0) { c.fsweep = fEnv * 2047.0; c.fsweepDecay = in.fEnvMs; }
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
            v.pendingGate = restart;
            flush (c);
            c.sid.restartRate (v.idx);   // nopea release (R=0) alkaa heti
        }
        else
        {
            wr (c, base + 4, c.reg[(size_t) base + 4] & ~1);
            flush (c);   // gate pois → päälle samalla hetkellä: uusi attack
            v.gate = true;
            v.pendingGate = 0;
        }
    }
    void startPulse (Voice& v, const Instr& in)
    {
        v.pw = in.pw * 4095.0;
        v.pwDir = in.pw > std::max (in.pwMin, in.pwMax) ? -1 : 1;   // alueen yläpuolelta alaspäin, muuten ylös
        v.pPos = v.pTick = v.pRep = 0;
        v.pDone = in.ptable.count == 0;
        if (! v.pDone && in.ptable.steps[0].set) v.pw = in.ptable.steps[0].val;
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
        if (restart) { v.seqPos = 0; v.seqDir = 1; v.arpAcc = 0; }
        else v.seqPos %= v.seqN;
        v.lastNote = v.seq[(size_t) v.seqPos];
    }
    void arpTick (int len, double framePeriod)
    {
        const int nv = activeVoices();
        for (int i = 0; i < nv; ++i)
        {
            auto& v = voices[(size_t) i];
            if (! v.active) continue;
            const auto& in = instr[(size_t) v.instr];
            const auto& t = in.atable;
            if (v.aPos >= t.count) v.aPos = v.aRep = 0;
            if (v.seqN <= 1 && ! t.count) continue;
            const auto& sp = arpSpeeds()[(size_t) std::clamp (in.arpSpeed, 0, (int) arpSpeeds().size() - 1)];
            const double stepLen = sp.frames > 0 ? sp.frames * framePeriod : sp.beats * 60.0 / bpm * fs;
            v.arpAcc += len;
            while (v.arpAcc >= stepLen)
            {
                v.arpAcc -= stepLen;
                if (v.seqN > 1) stepArp (v, in.arpDir);
                if (t.count && ++v.aRep >= t.steps[(size_t) v.aPos].repeat)
                {
                    v.aRep = 0;
                    if (v.aPos + 1 < t.count) ++v.aPos;
                    else if (t.loop >= 0) v.aPos = t.loop;
                }
            }
        }
    }
    void stepArp (Voice& v, int dir)
    {
        if (dir == dRandom && glob.mode != mPoly && v.chip > 0) v.seqPos = voices[(size_t) v.idx].seqPos % v.seqN;   // 2SID: sama sävel molemmilla
        else if (dir == dRandom) { rng = rng * 1664525u + 1013904223u; v.seqPos = (int) ((rng >> 8) % (uint32_t) v.seqN); }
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
    void voiceFrame (Voice& v, double frameRate)
    {
        {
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
            // pulssi: ensin taulukko (jos on), sen jälkeen nuppien pyyhkäisy siitä mihin taulukko jäi
            if (! v.pDone && in.ptable.count > 0)
            {
                if (++v.pTick >= std::max (1, in.tableSpeed))
                {
                    v.pTick = 0;
                    v.pPos = std::min (v.pPos, in.ptable.count - 1);   // taulukkoa voi muokata kesken nuotin
                    const auto& st = in.ptable.steps[(size_t) v.pPos];
                    if (st.set) v.pw = st.val;
                    else if (st.val != 0) { v.pw = std::clamp (v.pw + st.val, 0.0, 4095.0); v.pwDir = st.val > 0 ? 1 : -1; }
                    if (++v.pRep >= st.repeat)
                    {
                        v.pRep = 0;
                        if (v.pPos + 1 < in.ptable.count) ++v.pPos;
                        else if (in.ptable.loop >= 0) v.pPos = in.ptable.loop;
                        else v.pDone = true;
                    }
                }
            }
            else if (in.pwMode != pwOff && in.pwSweep > 0)
            {
                const double lo = std::min (in.pwMin, in.pwMax) * 4095.0, hi = std::max (in.pwMin, in.pwMax) * 4095.0;
                if (in.pwMode == pwBounce)
                {
                    // käännytään vain reunaa kohti kuljettaessa: alueen ulkopuolelta aloittava pulssi kulkee ensin alueelle
                    v.pw += in.pwSweep * v.pwDir;
                    if (v.pwDir > 0 && v.pw >= hi - 0.5) { v.pw = hi; v.pwDir = -1; }      // puolikas vara: nupin arvo on liukuluku
                    else if (v.pwDir < 0 && v.pw <= lo + 0.5) { v.pw = lo; v.pwDir = 1; }
                }
                else
                {
                    v.pw += in.pwSweep;
                    if (v.pw > hi + 0.5) v.pw = lo;
                }
            }
            else if (in.ptable.count == 0) v.pw = in.pw * 4095.0;   // ei liikettä: nuppi vaikuttaa soivaan nuottiin
            if (v.scoopOff != 0)
            {
                const double next = v.scoopOff - v.scoopStep;
                v.scoopOff = next * v.scoopOff > 0 ? next : 0.0;
            }
            // glide, pyyhkäisy ja vibrato
            if (in.glideMs > 0)
            {
                const double k = 1.0 - std::exp (-1000.0 / (frameRate * in.glideMs) * 2.3);
                v.cur += (v.target - v.cur) * k;
            }
            else v.cur = v.target;
            v.sweepOff += in.sweep / frameRate;
            // vibrato alkaa viiveen jälkeen nollasta (ei hyppyä); modulaatiopyörä käynnistää sen heti
            if (v.vibOn) { v.vibPh += in.vibRate / frameRate; if (v.vibPh > 1.0) v.vibPh -= 1.0; }
            else if (v.frames >= in.vibDelayMs * 0.001 * frameRate || mod > 0) { v.vibOn = true; v.vibPh = 0; }
            // vapautunut ääni hiljenee verhokäyrän mukaan; pidetään auki release-ajan + taulukon ajan
            if (v.releasing && v.frames > 0 && ++v.relFrames > (int) (frameRate * 12.0)) { v.active = false; v.releasing = false; }
        }
    }
    // suotimen pyyhkäisy ja suodintaulukko
    void chipFrame (Chip& c, double frameRate)
    {
        {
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
    // ---- rekisterit ----
    void writeAll()
    {
        const int nv = activeVoices();
        const int nc = activeChips();
        for (int ci = 0; ci < nc; ++ci)
        {
            auto& c = *chips[(size_t) ci];
            int route = 0;
            for (int k = 0; k < 3; ++k)
            {
                const int vi = ci * 3 + k;
                if (vi >= nv) continue;
                auto& v = voices[(size_t) vi];
                v.instr = !seq.on && glob.mode == mPoly ? 0 : v.idx;
                const auto& in = instr[(size_t) v.instr];
                // Keep all musical clocks running while replacing only the physical registers.
                const auto& hit=seq.on ? seq.hits[vi] : borrowed[k];
                const bool onLoan = hit.kit >= 0;
                if (in.filter && ! onLoan) route |= 1 << k;
                writeVoice (c, v, in);
                if (onLoan) writeHit (c, k, hit);
            }
            const double baseCut = c.ftInstr >= 0 ? c.ftCut : glob.cutoff * 2047.0;
            const int cut = std::clamp ((int) std::lround (baseCut + c.fsweep), 0, 2047);
            const int reso = c.ftInstr >= 0 && c.ftReso >= 0 ? c.ftReso : std::clamp (glob.reso, 0, 15);
            const int mode = c.ftInstr >= 0 && c.ftMode >= 0 ? c.ftMode : (glob.lp ? 1 : 0) | (glob.bp ? 2 : 0) | (glob.hp ? 4 : 0);
            wr (c, 0x15, cut & 7);
            wr (c, 0x16, cut >> 3);
            wr (c, 0x17, (reso << 4) | route);
            const bool dg = digiOnChip (ci) && (digiVal >= 0 || digiEvN > 0);
            wr (c, 0x18, (mode << 4) | (dg ? c.reg[0x18] & 15 : std::clamp (glob.vol, 0, 15)));   // soiva DIGI omistaa voimakkuuden
        }
        // käyrän vaihto laskee suotimen taulukon uudelleen (raskas): vain kun nuppi on liikkunut
        for (int ci = 0; ci < nc; ++ci)
        {
            auto& c = *chips[(size_t) ci];
            if (c.curveSet == glob.curve) continue;
            c.curveSet = glob.curve;
            c.sid.setFilter6581Curve (glob.curve);
            c.sid.setFilter8580Curve (glob.curve);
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
        double note, regMod = 0;
        const int playNote = v.seqN > 1 ? v.seq[(size_t) v.seqPos] : -1;
        const double baseNote = playNote >= 0 ? (double) playNote + (v.cur - v.target) : v.cur;
        const int offset = v.aPos < in.atable.count ? in.atable.steps[(size_t) v.aPos].pitch : 0;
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
            note += offset + in.oct * 12 + in.fine / 100.0 + bend * glob.bendRange;
            const double depth = (v.frames >= in.vibDelayMs * 0.001 * frameHz() ? in.vibDepth : 0.0) + mod * 0.5;
            if (depth > 0 && v.vibOn)
            {
                if (in.registerVib)
                {
                    // Kolmio taajuusrekisterissä, keskikohdasta ylöspäin. Syvyys määrää ylähuipun.
                    const double ph = v.vibPh;
                    const double tri = ph < 0.25 ? 4 * ph : (ph < 0.75 ? 2 - 4 * ph : 4 * ph - 4);
                    regMod = tri * (std::exp2 (depth / 12.0) - 1.0);
                }
                else note += depth * std::sin (2.0 * 3.14159265358979 * v.vibPh);
            }
            note += v.scoopOff;
        }
        note += v.sweepOff;
        if (!seq.on && glob.stereo && glob.mode != mPoly) note += (v.chip == 0 ? -0.005 : 0.005) * glob.detune;
        v.lastNote = (int) std::lround (baseNote) + ((in.table.count && in.table.steps[(size_t) v.tPos].absolute) ? 0 : offset);
        const int lane=v.chip*3+v.idx;
        const int effect = seq.on ? seq.effects[lane] : fx[v.idx];
        const double t = seq.on ? std::clamp(1-seq.left/seq.period,0.0,1.0) : progress();
        if(seq.on) seq.last[lane]=int(std::lround(note));
        const int from=seq.on ? seq.from[lane] : startPitch[v.idx];
        if (beatOn() && v.chip == 0) previousPitch[v.idx] = (int) std::lround (note);
        if (effect == Beat::portamento && from > 0)
            note += std::clamp (from - note, -12.0, 12.0) * (1 - t);
        if (effect == Beat::vibrato) note += .48 * std::sin (t * 6.28318530718);
        if (effect == Beat::drop) note -= 12 * t * t;
        if (effect == Beat::rise) note += 7 * t;
        const double hz = 440.0 * std::pow (2.0, (note - 69.0) / 12.0);
        const int centre = (int) std::lround (hz * 16777216.0 / clockHz());
        const int f = std::clamp (centre + (int) std::lround (centre * regMod), 0, 65535);
        wr (c, base + 0, f & 255);
        wr (c, base + 1, f >> 8);
        int pw = std::clamp ((int) std::lround (v.pw), 0, 4095);
        // Peilaa valmis 12-bittinen arvo. Molemmat piirit pitävät saman taulukon ja suunnan.
        if (!seq.on && in.mirrorPulse && glob.stereo && glob.mode != mPoly && v.chip == 1)
            pw = std::min (4095, 4096 - pw);
        wr (c, base + 2, pw & 255);
        wr (c, base + 3, pw >> 8);
        if (v.pendingGate == 0 || ! in.hardRestart)
        {
            int sus = in.velDest == vSustain ? (int) std::lround (in.s * (0.2 + 0.8 * v.vel)) : in.s;
            if (effect == Beat::fade) sus = int (std::round (sus * (1 - t)));
            wr (c, base + 5, (std::clamp (in.a, 0, 15) << 4) | std::clamp (in.d, 0, 15));
            wr (c, base + 6, (std::clamp (sus, 0, 15) << 4) | std::clamp (in.r, 0, 15));
        }
        const bool test = in.hardRestart && in.testBit && v.pendingGate > 0;
        const bool retrig = effect == Beat::retrigger && std::fmod (t * 3, 1.0) < .09;
        const bool fadeEnd = effect == Beat::fade && t > .96;
        const bool cut = retrig || fadeEnd;
        if (cut) { wr (c, base + 5, 0); wr (c, base + 6, 0); }
        wr (c, base + 4, (wave & 0xfe) | (v.gate && ! cut ? 1 : 0) | (test ? 0x08 : 0));
    }

    double fs = 48000, bpm = 120;
    double bend = 0, mod = 0;
    uint32_t rng = 1, ageCounter = 0;
    Global glob;
    std::array<Instr, 3> instr;
    std::array<std::unique_ptr<Chip>, kMaxChips> chips;
    std::array<Voice, kMaxVoices> voices;
    std::array<NoteList, 3> held;
    std::array<double, 3> partVel { 1, 1, 1 };
    std::array<std::array<int8_t, 128>, 17> owner {};     // kanava, nuotti → osa + 1 (0 = ei pohjassa)
    std::array<std::array<bool, 128>, 17> pedalled {};
    std::array<bool, 17> pedal {};
    // DIGI
    struct DigiPlay { const DigiSample* smp = nullptr; bool on = false; int slot = 0, note = -1; double pos = 0, next = 0, ratio = 1; };
    struct DigiEvent { int at = 0, val = 0; };
    std::array<const DigiSample*, kDigiSlots> digi {};
    DigiPlay digiPlay;
    std::array<DigiEvent, kSub + 2> digiEv {};
    int digiEvN = 0, digiVal = -1;
};
} // namespace sd
