#pragma once
// Samat rekisteriasetukset ja taulukot pluginille ja JUCEsta riippumattomalle testille.
#include "Engine.h"

namespace sd
{
struct LeadPatch
{
    const char* name = "";
    Global global;
    Instr instrument;
    const char* wave = "";
    const char* filter = "";
    const char* pulse = "";
};

inline const std::array<LeadPatch, 7>& leadBank()
{
    static const auto bank = []
    {
        std::array<LeadPatch, 7> patches {};
        auto setup = [&] (size_t idx, const char* name, int model, int wave, int attack, int decay, int sustain, int release,
                          double scoop, double glide, double depth, double rate, double delay) -> LeadPatch&
        {
            auto& p = patches[idx];
            p.name = name;
            p.global.model = model;
            auto& i = p.instrument;
            i.wave = wave;
            i.arpMode = aOff;
            i.a = attack; i.d = decay; i.s = sustain; i.r = release;
            i.scoop = scoop; i.glideMs = glide;
            i.vibDepth = depth; i.vibRate = rate; i.vibDelayMs = delay;
            i.registerVib = true;
            return p;
        };
        auto pwm = [] (LeadPatch& p, double start, const char* attack, double lo, double hi, int step)
        {
            auto& i = p.instrument;
            i.pw = start;
            p.pulse = attack;
            i.pwMin = lo; i.pwMax = hi; i.pwSweep = step; i.pwMode = pwBounce;
        };
        auto filter = [] (LeadPatch& p, double cutoff, int resonance, const char* table)
        {
            p.instrument.filter = true;
            p.global.cutoff = cutoff; p.global.reso = resonance;
            p.filter = table;
        };

        // Ensimmäinen avaus on lyhyt. Nuottien välissä liuku ja pulssin jatko toimivat erikseen.
        auto& a = setup (0, "PWM: Mouru", 1, wPulse, 0, 7, 12, 7, -0.85, 100, 0.31, 5.3, 235);
        pwm (a, 0.055, "+315x4 +130x3", 0.065, 0.51, 79);

        auto& b = setup (1, "PWM: Ilves 6581", 0, wPulse, 0, 8, 11, 6, 0.53, 78, 0.24, 6.1, 295);
        pwm (b, 0.49, "-260x5 -74x4", 0.082, 0.48, 47);
        filter (b, 0.32, 13, "+65x6 |-14x26 +14x26");

        auto& c = setup (2, "PWM: Yosumu 8580", 1, wPulse, 5, 9, 13, 9, -0.42, 170, 0.18, 4.7, 430);
        pwm (c, 0.075, "+138x5 +48x7", 0.09, 0.53, 24);
        c.instrument.pwKeep = true;
        c.instrument.registerVib = false;
        filter (c, 0.16, 8, "+18x15 |-6x38 +6x38");

        auto& d = setup (3, "PWM: Kaksoset 2SID", 1, wPulse, 1, 7, 11, 8, -0.67, 117, 0.21, 5.7, 310);
        pwm (d, 0.095, "+290x5 -110x4", 0.075, 0.46, 52);
        d.global.stereo = true; d.global.detune = 7; d.global.width = 0.8;
        d.instrument.mirrorPulse = true;

        auto& e = setup (4, "Saw: Vaski 6581", 0, wSaw, 2, 8, 11, 6, -0.32, 75, 0.15, 5.1, 320);
        e.wave = "N S";
        filter (e, 0.30, 11, "+92x7 -34x12 +0");

        auto& f = setup (5, "Tri: Huilu 8580", 1, wTri, 4, 8, 12, 8, -0.28, 95, 0.19, 5.6, 360);
        f.wave = "P T";
        f.instrument.pw = 0.08;

        auto& g = setup (6, "Bass: Routa 6581", 0, wPulse, 0, 7, 9, 4, 0.0, 38, 0, 5, 0);
        g.wave = "S P";
        pwm (g, 0.12, "+460x3", 0.29, 0.47, 21);
        filter (g, 0.23, 12, "+142x3 -38x12 +0");

        for (auto& p : patches)
        {
            p.instrument.table = parseTable (p.wave);
            p.instrument.ftable = parseFilterTable (p.filter);
            p.instrument.ptable = parsePulseTable (p.pulse);
        }
        return patches;
    }();
    return bank;
}
} // namespace sd
