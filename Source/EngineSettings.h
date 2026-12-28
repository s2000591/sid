#pragma once
#include <array>
#include "Table.h"
#include "SidX.h"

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
    // Zero preserves the shared clock used by projects up to 0.11.1.
    int pulseSpeed = 0, filterSpeed = 0;
    int pulseFrames() const { return pulseSpeed > 0 ? pulseSpeed : tableSpeed; }
    int filterFrames() const { return filterSpeed > 0 ? filterSpeed : tableSpeed; }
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
}
