#pragma once
// DIGI: samplet SID:n äänenvoimakkuusrekisterin ($D418) kautta (ei JUCEa).
// 6581:n lähtöasteessa on tasajännite, jonka voimakkuusrekisteri skaalaa: kun rekisterin alinta neljää bittiä
// kirjoitetaan tuhansia kertoja sekunnissa, tasajännite piirtää aaltomuodon. Emulaatio tekee tämän itse, joten
// sample myös heiluttaa muiden äänten voimakkuutta kuten oikeassa koneessa.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace sd
{
constexpr int kDigiSlots = 8;
constexpr int kDigiBaseNote = 36;                 // paikat 1–8 = nuotit 36–43
constexpr double kDigiMaxSeconds = 4.0;
constexpr double kDigiStoreRate = 22050.0;        // tallennustaajuus enintään

struct DigiSample
{
    std::vector<int8_t> data;                     // normalisoitu, 8 bittiä (soitto pyöristää neljään)
    double rate = 11025.0;
    std::string name;
};

// Oletusrummut lasketaan, jotta kanava soi heti ilman tiedostoja.
inline DigiSample factoryDigi (int slot)
{
    static const char* names[kDigiSlots] = { "Kick", "Snare", "Hat", "Clap", "Low tom", "High tom", "Cowbell", "Zap" };
    static const double lens[kDigiSlots] = { 0.30, 0.24, 0.07, 0.24, 0.36, 0.28, 0.26, 0.30 };
    slot = std::clamp (slot, 0, kDigiSlots - 1);
    DigiSample s;
    s.rate = 16000.0;
    s.name = names[slot];
    const int n = (int) (lens[slot] * s.rate);
    std::vector<double> x ((size_t) n);
    uint32_t r = 0x9e3779b9u + (uint32_t) slot;
    double ph = 0, ph2 = 0, prev = 0, peak = 1e-9;
    const double tau = 6.283185307179586;
    for (int i = 0; i < n; ++i)
    {
        const double t = i / s.rate;
        r = r * 1664525u + 1013904223u;
        const double w = (double) (int32_t) r / 2147483648.0, hp = w - prev;
        prev = w;
        auto drop = [&] (double f0, double f1, double k) { ph += (f1 + (f0 - f1) * std::exp (-t * k)) / s.rate; return std::sin (tau * ph); };
        double y = 0;
        switch (slot)
        {
            case 0: y = 1.4 * drop (260, 48, 38) * std::exp (-t * 9) + 0.5 * w * std::exp (-t * 400); break;
            case 1: y = drop (330, 180, 30) * std::exp (-t * 22) + 0.9 * w * std::exp (-t * 17); break;
            case 2: y = hp * std::exp (-t * 65); break;
            case 3: { double e = std::exp (-std::max (0.0, t - 0.03) * 22) * (t >= 0.03 ? 1.0 : 0.0);
                      for (double d : { 0.0, 0.01, 0.02 }) if (t >= d && t < d + 0.01) e = std::exp (-(t - d) * 260);
                      y = (0.6 * w + 0.4 * hp) * e; break; }
            case 4: y = drop (190, 85, 14) * std::exp (-t * 8) + 0.15 * w * std::exp (-t * 90); break;
            case 5: y = drop (330, 165, 16) * std::exp (-t * 10) + 0.15 * w * std::exp (-t * 90); break;
            case 6: ph += 562.0 / s.rate; ph2 += 845.0 / s.rate;
                    y = ((std::fmod (ph, 1.0) < 0.5 ? 1 : -1) + (std::fmod (ph2, 1.0) < 0.5 ? 1 : -1)) * (0.7 * std::exp (-t * 45) + 0.3 * std::exp (-t * 11)); break;
            default: y = drop (3200, 60, 20) * std::exp (-t * 8); break;
        }
        y = std::tanh (y * 1.3);
        x[(size_t) i] = y;
        peak = std::max (peak, std::abs (y));
    }
    s.data.resize ((size_t) n);
    for (int i = 0; i < n; ++i) s.data[(size_t) i] = (int8_t) std::lround (127.0 * x[(size_t) i] / peak * std::min (1.0, (n - i) / 160.0));
    return s;
}
} // namespace sd
