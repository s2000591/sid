#pragma once
// Yksi paikallaan pidetty testiääni per itsenäinen mittaus. Ei tiedostovientiä.
#include "LeadBank.h"
#include <iostream>
#include <stdexcept>

namespace leadtest
{
inline void check (bool passed, const char* message)
{
    if (! passed) throw std::runtime_error (message);
}

inline void measure (const sd::LeadPatch& p)
{
    const auto& in = p.instrument;
    check (in.table.ok && in.ftable.ok && in.ptable.ok && in.arpMode == sd::aOff, "table or arp");
    sd::Engine e;
    constexpr int rate = 48000, block = 240, held = 800;
    e.prepare (rate);
    e.setGlobal (p.global);
    e.setInstr (0, in);
    e.noteOn (1, 60, 0.85f);
    double sum = 0, tail = 0, peak = 0, side = 0;
    int lo = 4095, hi = 0, bottom = 65535, top = 0;
    for (int k = 0; k < held + 400; ++k)
    {
        if (k == held) e.noteOff (1, 60);
        float l[block], r[block];
        e.process (l, r, block, 120.0);
        if (k >= 100 && k < held)
        {
            const int pw = e.pulseRegister (0), f = e.freqRegister (0);
            lo = std::min (lo, pw); hi = std::max (hi, pw);
            bottom = std::min (bottom, f); top = std::max (top, f);
            if (in.mirrorPulse) check (pw + e.pulseRegister (3) == 4096, "mirror");
        }
        for (int j = 0; j < block; ++j)
        {
            check (std::isfinite (l[j]) && std::isfinite (r[j]), "non-finite sample");
            const double level = 0.5 * (l[j] * l[j] + r[j] * r[j]);
            peak = std::max (peak, (double) std::max (std::abs (l[j]), std::abs (r[j])));
            if (k >= 100 && k < held) sum += level;
            if (k >= held + 360) tail += level;
            side += std::abs (l[j] - r[j]);
        }
    }
    const double rms = std::sqrt (sum / ((held - 100) * block));
    const double end = std::sqrt (tail / (40 * block));
    std::cout << p.name << " PW " << lo << ".." << hi << " F " << bottom << ".." << top
              << " rms " << rms << " peak " << peak << " tail " << end << std::endl;
    check (rms > 0.005 && peak < 1.0 && end < rms * 0.1 && ! e.voiceGate (0), "level or release");
    check ((side > 0) == p.global.stereo, "stereo");
    if (in.vibDepth > 0) check (top > bottom, "vibrato");
    if (in.pwMode == sd::pwBounce)
        check (lo == std::lround (in.pwMin * 4095) && hi == std::lround (in.pwMax * 4095), "PW limits");
}

// Nollakohta, nousu ja lasku tunnetulla kahdeksan kehyksen jaksolla.
// Sama testi erikseen kummallekin kellolle ja vibratolle.
inline void vibrato (bool ntsc, bool triangle)
{
    sd::Global g;
    g.ntsc = ntsc;
    const double clock = ntsc ? 1022727.0 : 985248.0;
    const double fps = clock / (ntsc ? 17095.0 : 19656.0);
    sd::Instr in;
    in.hardRestart = false;
    in.vibRate = fps / 8;
    in.vibDepth = 0.5;
    in.vibDelayMs = 3.5 * 1000 / fps;
    in.registerVib = triangle;
    sd::Engine e;
    e.prepare (44100);
    e.setGlobal (g);
    e.setInstr (0, in);
    e.noteOn (1, 69, 0.85f);
    int pos = 0;
    const double freq = 440.0 * 16777216.0 / clock;
    const long base = std::lround (freq);
    const int steps[] = { 0, 0, 0, 0, 0, 1, 2, 1, 0, -1, -2, -1, 0 };
    for (int frame = 0; frame <= 12; ++frame)
    {
        const int stop = (int) std::ceil ((frame + 0.25) * 44100 / fps);
        float l[1024], r[1024];
        e.process (l, r, stop - pos, 120.0);
        pos = stop;
        const double sine = frame < 4 ? 0.0 : std::sin ((frame - 4) * 3.14159265358979 / 4);
        const auto expected = triangle ? base + std::lround (base * (std::exp2 (in.vibDepth / 12) - 1) * steps[frame] / 2)
                                       : std::lround (freq * std::exp2 (sine * in.vibDepth / 12));
        check (e.freqRegister (0) == expected, "vibrato frame");
    }
    e.noteOff (1, 69);
}

inline void desk()
{
    std::string error;
    for (const char* bad : { "0 |", "7x", "2x0", "-49", "0 +7 | 4 | 5", "++7", "12x256", "0+5" })
    {
        const auto invalid = sd::parseArpTable (bad, error);
        check (! error.empty() && invalid.count == 0, "arp syntax");
    }
    std::string full;
    for (int i = 0; i < 64; ++i) full += "0 ";
    check (sd::parseArpTable (full, error).count == 64, "full arp table");
    check (sd::parseArpTable (full + "0", error).count == 0 && ! error.empty(), "arp overflow");
    sd::Engine e;
    e.prepare (48000);
    sd::Instr in;
    in.arpMode = sd::aOff; in.arpSpeed = 8; in.hardRestart = false;
    in.atable = sd::parseArpTable ("0 |+12x2 -5", error);
    check (error.empty() && in.atable.loop == 1, "arp loop");
    e.setInstr (0, in);
    e.noteOn (1, 60, .85f);
    auto render = [&] (int samples)
    {
        float l[240], r[240];
        for (int pos = 0; pos < samples; pos += 240)
            e.process (l, r, std::min (240, samples - pos), 120);
    };
    render (240);
    const int base = e.freqRegister (0);
    check (base > 0 && e.arpTablePos (0) == 0, "arp start");
    for (int pos : { 1, 1, 2, 1, 1, 2 })
    {
        render (6000);
        check (e.arpTablePos (0) == pos && e.voiceGate (0), "arp cursor and continuous gate");
        check (std::abs (e.freqRegister (0) - base * std::exp2 ((pos == 1 ? 12 : -5) / 12.0)) < 2, "arp frequency");
    }
    in.atable = sd::parseArpTable ("7", error);
    e.setInstr (0, in); render (240);
    check (e.arpTablePos (0) == 0 && e.lastNote (0) == 67, "live shortening");
    in.table = sd::parseTable ("P=60");
    e.setInstr (0, in); render (240);
    check (e.freqRegister (0) == base, "absolute pitch wins");
    in.atable = {}; in.table = {};
    e.setInstr (0, in); render (240);
    check (e.arpTablePos (0) == -1 && e.freqRegister (0) == base, "empty arp bypass");
}

inline void run()
{
    desk();
    for (const auto& p : sd::leadBank()) measure (p);
    for (bool ntsc : { false, true })
        for (bool triangle : { false, true }) vibrato (ntsc, triangle);
}
} // namespace leadtest
