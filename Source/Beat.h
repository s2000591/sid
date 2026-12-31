#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <string>

namespace sd
{
// Five one-shots and three tracker lanes share a sixteen-step pattern.
struct Beat
{
    enum Kit { kick, snare, closed, open, tom, drums };
    enum Effect { none, portamento, vibrato, retrigger, drop, fade, rise, effects };
    static constexpr int lanes = drums + 3;
    bool enabled = false, protect = true;
    int length = 16, swing = 0;
    std::array<std::array<unsigned char, 16>, lanes> cells {};

    static Beat example (int which)
    {
        Beat b;
        b.enabled = true;
        const char* patterns[][lanes] = {
            { "3000002030000200", "0000300000003000", "1020102010201020", "0000000000000010", "0000000000000002",
              "0000000000000000", "0000000000000040", "0000000200000000" },
            { "3000200030020000", "0000300000003000", "0020002000200020", "0000000000000000", "0000000000000021",
              "0000000000000000", "0000003000000004", "0000100200000050" },
            { "3000002000300200", "0000300100003000", "1012012011020010", "0000000001000000", "0000000000000002",
              "0000000600000000", "0004000000000000", "0000020000300000" }
        };
        which = std::clamp (which, 0, 2);
        b.swing = which == 2 ? 18 : 0;
        for (int l = 0; l < lanes; ++l)
            for (int i = 0; i < 16; ++i) b.cells[l][i] = (unsigned char) (patterns[which][l][i] - '0');
        return b;
    }

    // Only the message thread encodes and decodes patterns.
    std::string encode() const
    {
        std::string s = "1";
        for (int n : { int (enabled), int (protect), length / 10, length % 10, swing / 10, swing % 10 })
            s += char ('0' + n);
        for (auto& row : cells) for (auto v : row) s += char ('0' + v);
        return s;
    }
    static Beat decode (const std::string& s)
    {
        if (s.size() != 7 + lanes * 16 || s[0] != '1' || s.find_first_not_of ("0123456789") != std::string::npos) return {};
        Beat b;
        b.enabled = s[1] == '1'; b.protect = s[2] != '0';
        b.length = (s[3]-'0')*10 + s[4]-'0';
        b.swing = (s[5]-'0')*10 + s[6]-'0';
        if (b.length < 1 || b.length > 16 || b.swing > 50) return {};
        for (int l = 0; l < lanes; ++l)
            for (int i = 0; i < 16; ++i)
            {
                const int v = s[7 + l*16 + i]-'0';
                if (v >= (l < drums ? 4 : int (effects))) return {};
                b.cells[l][i] = (unsigned char) v;
            }
        return b;
    }
};

struct Borrow
{
    int kit = -1, age = 0, length = 0, level = 0;
    void start (int k, int v, double rate)
    {
        static constexpr int ms[] = { 79, 65, 24, 108, 91 };
        kit = k; age = 0; level = v;
        length = int (rate * ms[k] * .001);
    }
    // Return a SID waveform and frequency, never a separate audio stream.
    double voice (double rate, int& wave, int& pw) const
    {
        const double ms = age * 1000.0 / rate;
        pw = 1550;
        switch (kit)
        {
            case Beat::kick:
                wave = ms < 2.2 ? 0x80 : ms < 19 ? 0x40 : 0x10;
                pw = 1100;
                return ms < 2.2 ? 2300 : 55 + 236 * std::exp (-(ms-2.2) / 10);
            case Beat::snare:
                wave = ms < 5 || ms >= 14 ? 0x80 : 0x40;
                return wave == 0x80 ? 2900 - ms * 16 : 225 - ms * 3;
            case Beat::tom:
                wave = ms < 8 ? 0x20 : 0x10;
                return 115 + 240 * std::exp (-ms / 24);
            default:
                wave = 0x80;
                return (kit == Beat::open ? 3250 : 3670) + 60 * std::sin (ms);
        }
    }
};
}
