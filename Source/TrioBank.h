#pragma once
#include "LeadBank.h"

namespace sd
{
struct TrioPatch
{
    const char* name;
    Global global;
    std::array<Instr, 3> parts;
    const char* leadWave;
    const char* leadFilter;
    const char* leadPulse;
};

inline const std::array<TrioPatch, 4>& trioBank()
{
    static const auto bank = []
    {
        std::array<TrioPatch, 4> result {};
        auto make = [&] (int index, const char* name, int lead, int speed, int direction, int octaves,
                         int wave, double width, int sweep, int level)
        {
            const auto& src = leadBank()[lead];
            auto& t = result[index];
            t.name = name;
            t.global = src.global;
            t.leadWave = src.wave;
            t.leadFilter = src.filter;
            t.leadPulse = src.pulse;
            t.parts[2] = src.instrument;
            auto& arp = t.parts[0];
            arp.arpSpeed = speed; arp.arpDir = direction; arp.arpOct = octaves;
            arp.wave = wave; arp.pw = width; arp.pwMin = .13; arp.pwMax = .48;
            arp.pwMode = pwBounce; arp.pwSweep = sweep; arp.pwKeep = true;
            arp.a = 1; arp.d = 5; arp.s = level; arp.r = 5;
            auto& bass = t.parts[1];
            bass.arpMode = aOff; bass.legato = false;
            bass.pw = .32; bass.a = 0; bass.d = 6; bass.s = 9; bass.r = 4;
            bass.filter = !src.instrument.filter;
            if (bass.filter) { t.global.cutoff = .20; t.global.reso = 7; }
        };
        make (0, "Trio: Loiste", 0, 0, dUp, 1, wPulse, .21, 17, 5);
        make (1, "Trio: Kide", 5, 8, dUpDown, 2, wPulse, .17, 9, 5);
        make (2, "Trio: Kajo 2SID", 3, 7, dPlayed, 1, wTri, .5, 0, 10);
        make (3, "Trio: Kipina 6581", 1, 1, dDown, 1, wSaw, .5, 0, 6);
        result[3].parts[1].pw = .19;
        return result;
    }();
    return bank;
}
}
