#pragma once
// DIRT: oikean C64:n äänipolku piirin jälkeen (ei JUCEa). reSIDfp mallintaa piirin, tämä lisää sen ympärille
// sen, mikä tekee nauhoituksista karheita: lähtöasteen epäsymmetrinen särö, 50 Hz:n verkkohurina (tasasuuntautunut,
// paljon yläsävelsiä), taustakohina, television / RF-modulaattorin kaventama diskantti ja valinnainen bittimurska.
// Kaikki nollassa = ohi (bittitarkasti).
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace sd
{
class Dirt
{
public:
    void prepare (double sampleRate, uint32_t seed = 0x2468aceu) { fs = sampleRate; rng = seed; reset(); }
    void reset() { lp1 = lp2 = 0; hold = 0; holdAcc = 0; humPh = 0; noiseLp = 0; dc = 0; }
    // grit, hum, noise, crush 0..1; toneHz = diskantin raja (>= 20 kHz = ohi)
    void set (double grit_, double hum_, double noise_, double toneHz, double crush_)
    {
        grit = std::clamp (grit_, 0.0, 1.0); hum = std::clamp (hum_, 0.0, 1.0); noise = std::clamp (noise_, 0.0, 1.0);
        crush = std::clamp (crush_, 0.0, 1.0);
        tone = toneHz;
        lpK = toneHz >= 19999.0 ? 1.0 : 1.0 - std::exp (-2.0 * 3.14159265358979 * std::clamp (toneHz, 500.0, 20000.0) / fs);
    }
    float process (float xin)
    {
        double x = xin;
        if (grit > 0)
        {
            // lähtöasteen särö: epäsymmetrinen, parilliset yläsävelet (transistoriaste), tasot säilyvät hiljaisilla
            const double k = 1.0 + grit * 5.0, b = 0.22 * grit;
            const double y = (std::tanh (k * (x + b)) - std::tanh (k * b)) / k;
            x = x + grit * (y * (1.0 + 0.6 * grit) - x);
            dc += 0.0005 * (x - dc);
            x -= dc;
        }
        if (crush > 0)
        {
            // bittimurska: näytetaajuus alas (sample & hold) ja bitit 16 → 5
            holdAcc += 1.0;
            const double period = 1.0 + crush * crush * 7.0;
            if (holdAcc >= period) { holdAcc -= period; hold = x; }
            const double bits = 16.0 - crush * 11.0, q = std::pow (2.0, bits - 1.0);
            x = std::round (hold * q) / q;
        }
        if (hum > 0)
        {
            // 50 Hz verkkohurina tasasuuntaajan jälkeen: 100 Hz:n "surina" ja hieman 50 Hz:iä
            humPh += 50.0 / fs; if (humPh >= 1.0) humPh -= 1.0;
            const double s = std::sin (2.0 * 3.14159265358979 * humPh);
            const double buzz = std::abs (s) - 0.6366 + 0.25 * s;
            x += hum * hum * 0.02 * buzz;
        }
        if (noise > 0)
        {
            rng = rng * 1664525u + 1013904223u;
            const double w = (double) (int32_t) rng / 2147483648.0;
            noiseLp += 0.35 * (w - noiseLp);
            x += noise * noise * 0.012 * noiseLp;
        }
        if (lpK < 1.0)
        {
            lp1 += lpK * (x - lp1);
            lp2 += lpK * (lp1 - lp2);
            x = lp2;
        }
        return (float) x;
    }

private:
    double fs = 48000, grit = 0, hum = 0, noise = 0, crush = 0, tone = 20000, lpK = 1;
    double lp1 = 0, lp2 = 0, hold = 0, holdAcc = 0, humPh = 0, noiseLp = 0, dc = 0;
    uint32_t rng = 0x2468aceu;
};
} // namespace sd
