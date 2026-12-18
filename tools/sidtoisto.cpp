// Rekisterilokin toisto reSIDfp:llä WAViksi (vertailu ja kuuntelu).
// Käyttö: sidtoisto loki.txt ulos.wav [6581|8580] [kehystaajuus]
// loki.txt: rivi per kehys, "rekisteri arvo" -parit välilyönnein (sidloki.py --txt).
#include "residfp/residfp.h"
#include <cstdio>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

static void wav (const char* path, const std::vector<short>& s, int sr)
{
    FILE* f = std::fopen (path, "wb");
    auto u32 = [&] (uint32_t v) { std::fwrite (&v, 4, 1, f); };
    auto u16 = [&] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); u32 (36 + (uint32_t) s.size() * 2); std::fwrite ("WAVEfmt ", 1, 8, f);
    u32 (16); u16 (1); u16 (1); u32 ((uint32_t) sr); u32 ((uint32_t) sr * 2); u16 (2); u16 (16);
    std::fwrite ("data", 1, 4, f); u32 ((uint32_t) s.size() * 2); std::fwrite (s.data(), 2, s.size(), f); std::fclose (f);
}

int main (int argc, char** argv)
{
    if (argc < 3) return 1;
    const bool m8580 = argc > 3 && std::string (argv[3]) == "8580";
    const double rate = argc > 4 ? std::stod (argv[4]) : 50.125;
    const int sr = 48000;
    reSIDfp::residfp sid;
    sid.setChipModel (m8580 ? reSIDfp::CSG8580 : reSIDfp::MOS6581);
    sid.setSamplingParameters (985248, reSIDfp::RESAMPLE, sr);
    std::ifstream in (argv[1]);
    std::string line;
    std::vector<short> out;
    double acc = 0;
    const double perFrame = sr / rate;
    std::vector<short> buf (4096);
    while (std::getline (in, line))
    {
        std::istringstream ss (line);
        int r, v;
        while (ss >> r >> v) sid.write (r, (unsigned char) v);
        acc += perFrame;
        const int n = (int) acc;
        acc -= n;
        if ((int) buf.size() < n) buf.resize ((size_t) n);
        sid.clock (buf.data(), n);
        out.insert (out.end(), buf.begin(), buf.begin() + n);
    }
    wav (argv[2], out, sr);
    std::printf ("%zu samples\n", out.size());
}
