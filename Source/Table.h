#pragma once
// Taulukot tekstinä (ei JUCEa): aaltomuototaulukko ja arpeggion sointu.
//
// AALTOMUOTOTAULUKKO: askeleet välilyönnein, yksi askel per taulukkotikki (Table speed = kehyksiä askeleelle).
//   Askel = [aalto][sävel][xN]
//     aalto: kirjaimet T (kolmio), S (saha), P (pulssi), N (kohina), R (rengasmodulaatio), Y (synkka),
//            * = soittimen oma aaltomuoto, 0 = ei aaltomuotoa (hiljaisuus), - = gate pois (release alkaa)
//     sävel: +n / -n = puolisäveliä soitetusta nuotista, =n = kiinteä MIDI-nuotti (rummut), puuttuu = +0
//     xN:   askel kestää N tikkiä
//   | merkitsee silmukan alun: taulukon lopusta palataan siihen. Ilman |-merkkiä viimeinen askel jää voimaan.
//   Esimerkit: kick "N=84 P=48 P=40 P=36 P=33 P=31", pluck "N+24 *", oktaavi-arp "|*+0 *+12"
//
// SUODINTAULUKKO: askeleet välilyönnein, sama tahti kuin aaltotaulukolla. Askel = [tila][cutoff][xN] tai Rn.
//   tila: L B H (alipäästö, kaistanpäästö, ylipäästö, yhdistelmät käyvät: LB), puuttuu = ei muutosta
//   cutoff: =n asettaa (0–2047), +n / -n muuttaa joka tikillä (xN:llä pyyhkäisy), puuttuu = ei muutosta
//   Rn: resonanssi 0–15.  | = silmukan alku.  Taulukko alkaa nupin Cutoff-arvosta.
//   Esimerkit: pyyhkäisy alas "=1800 -40x30", wah "|+30x12 -30x12", zap "=2047 -200x8 =300"
//
// SOINTU (Chord-arpeggio): intervallit puolisävelinä välilyönnein, esim. "0 4 7" tai "0 3 7 10 12".
//   Trackerien lyhenteet käyvät myös: Impulse Trackerin "J47" (duuri) ja "J37" (molli), Renoisen "0A47",
//   ProTrackerin "047" (heksana, kuten tracker: "0C7" = 0 12 7).
#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <string>

namespace sd
{
enum WaveBits : int { wTri = 0x10, wSaw = 0x20, wPulse = 0x40, wNoise = 0x80, wRing = 0x04, wSync = 0x02 };

// Numero tekstistä ilman ylivuotoa: liian pitkä luku leikataan (std::stoi heittäisi poikkeuksen ja kaataisi isännän).
inline int toInt (const std::string& s)
{
    size_t i = 0;
    bool neg = false;
    if (i < s.size() && (s[i] == '-' || s[i] == '+')) neg = s[i++] == '-';
    int v = 0;
    for (; i < s.size() && std::isdigit ((unsigned char) s[i]); ++i) v = std::min (1000000, v * 10 + (s[i] - '0'));
    return neg ? -v : v;
}

struct TableStep
{
    bool useInstrWave = true;   // *
    int wave = 0;               // ohjausrekisterin bitit 0x02..0x80 (ilman gatea)
    bool gateOff = false;
    bool absolute = false;
    int pitch = 0;              // suhteellinen puolisävel tai absoluuttinen MIDI-nuotti
    int repeat = 1;
    int src = 0, srcLen = 0;    // askeleen paikka tekstissä (askelnäkymä)
};

struct Table
{
    static constexpr int maxSteps = 64;
    std::array<TableStep, maxSteps> steps {};
    int count = 0;          // 0 = ei taulukkoa: soittimen aalto, ei sävelmuutosta
    int loop = -1;          // -1 = viimeinen askel jää voimaan
    bool ok = true;         // jäsennys onnistui
    std::string error;
};

inline Table parseTable (const std::string& text)
{
    Table t;
    size_t i = 0;
    const size_t n = text.size();
    auto fail = [&t] (const std::string& e) { t.ok = false; if (t.error.empty()) t.error = e; };
    while (i < n)
    {
        while (i < n && (std::isspace ((unsigned char) text[i]) || text[i] == ',')) ++i;
        if (i >= n) break;
        if (text[i] == '|') { t.loop = t.count; ++i; continue; }
        const size_t start = i;
        while (i < n && ! std::isspace ((unsigned char) text[i]) && text[i] != ',' && text[i] != '|') ++i;
        const std::string tok = text.substr (start, i - start);
        if (t.count >= Table::maxSteps) { fail ("too many steps (max 64)"); break; }
        TableStep s;
        size_t k = 0;
        bool anyWave = false;
        // aalto-osa
        while (k < tok.size())
        {
            const char c = (char) std::toupper ((unsigned char) tok[k]);
            if (c == 'T') { s.wave |= wTri; anyWave = true; }
            else if (c == 'S') { s.wave |= wSaw; anyWave = true; }
            else if (c == 'P') { s.wave |= wPulse; anyWave = true; }
            else if (c == 'N') { s.wave |= wNoise; anyWave = true; }
            else if (c == 'R') { s.wave |= wRing; anyWave = true; }
            else if (c == 'Y') { s.wave |= wSync; anyWave = true; }
            else if (c == '*') { anyWave = true; s.useInstrWave = true; ++k; continue; }
            else if (c == '0') { anyWave = true; s.wave = 0; s.useInstrWave = false; ++k; continue; }
            else if (c == '-' && ! (k + 1 < tok.size() && std::isdigit ((unsigned char) tok[k + 1]))) { s.gateOff = true; ++k; continue; }   // "-" yksin = gate pois, "-12" = sävel
            else break;
            s.useInstrWave = false;
            ++k;
        }
        // '*' yhdistettynä kirjaimiin: kirjaimet voittavat (R/Y voi lisätä soittimen aaltoon: "*R")
        if (tok.find ('*') != std::string::npos && (s.wave & ~(wRing | wSync)) == 0) s.useInstrWave = true;
        if (! anyWave && ! s.gateOff) s.useInstrWave = true;
        // sävel
        if (k < tok.size() && (tok[k] == '+' || tok[k] == '-' || tok[k] == '='))
        {
            const char sign = tok[k++];
            size_t d = k;
            while (d < tok.size() && std::isdigit ((unsigned char) tok[d])) ++d;
            if (d == k) { fail ("missing number after " + std::string (1, sign) + " in '" + tok + "'"); continue; }
            const int v = toInt (tok.substr (k, d - k));
            k = d;
            if (sign == '=') { s.absolute = true; s.pitch = std::clamp (v, 0, 127); }
            else s.pitch = std::clamp (sign == '-' ? -v : v, -96, 96);
        }
        // toisto
        if (k < tok.size() && (tok[k] == 'x' || tok[k] == 'X'))
        {
            ++k;
            size_t d = k;
            while (d < tok.size() && std::isdigit ((unsigned char) tok[d])) ++d;
            if (d == k) { fail ("missing number after x in '" + tok + "'"); continue; }
            s.repeat = std::clamp (toInt (tok.substr (k, d - k)), 1, 255);
            k = d;
        }
        if (k != tok.size()) { fail ("can't read '" + tok + "'"); continue; }
        s.src = (int) start; s.srcLen = (int) tok.size();
        t.steps[(size_t) t.count++] = s;
    }
    if (t.loop >= t.count) t.loop = -1;
    return t;
}

// Fixed-size playback data only. Parsing and diagnostics stay off the audio thread.
struct ArpTable
{
    struct Step { int pitch = 0, repeat = 1, src = 0, srcLen = 0; };
    std::array<Step, 64> steps {};
    int count = 0, loop = -1;
};

inline ArpTable parseArpTable (const std::string& text, std::string& error)
{
    ArpTable t;
    error.clear();
    auto fail = [&] (const char* reason) { error = reason; return ArpTable {}; };
    size_t i = 0;
    auto digit = [&] { return i < text.size() && std::isdigit ((unsigned char) text[i]); };
    auto number = [&]
    {
        int n = 0;
        while (digit()) n = std::min (1000, n * 10 + text[i++] - '0');
        return n;
    };
    while (i < text.size())
    {
        const char c = text[i];
        if (std::isspace ((unsigned char) c) || c == ',') { ++i; continue; }
        if (c == '|')
        {
            if (t.loop >= 0) return fail ("only one loop marker");
            t.loop = t.count;
            ++i;
            continue;
        }
        if (t.count >= (int) t.steps.size()) return fail ("max 64 steps");
        auto& step = t.steps[(size_t) t.count++];
        step.src = (int) i;
        if (c == '+' || c == '-') ++i;
        if (! digit()) return fail ("use semitones, e.g. 0 +7 -5");
        step.pitch = (c == '-' ? -1 : 1) * number();
        if (std::abs (step.pitch) > 48) return fail ("range -48 to +48");
        if (i < text.size() && (text[i] == 'x' || text[i] == 'X'))
        {
            ++i;
            step.repeat = number();
            if (step.repeat < 1 || step.repeat > 255) return fail ("repeat x1 to x255");
        }
        step.srcLen = (int) i - step.src;
        if (i < text.size() && text[i] != '|' && text[i] != ',' && ! std::isspace ((unsigned char) text[i]))
            return fail ("separate steps with spaces");
    }
    if (t.loop == t.count) return fail ("missing loop step");
    return t;
}

struct FilterStep
{
    int mode = -1;        // -1 = ei muutosta, muuten bitit 1 LP, 2 BP, 4 HP
    bool setCut = false;
    int cut = 0;          // asetus (=n) tai muutos tikillä (+n/-n)
    int reso = -1;        // -1 = ei muutosta
    int repeat = 1;
    int src = 0, srcLen = 0;    // askeleen paikka tekstissä (askelnäkymä)
};

struct FilterTable
{
    static constexpr int maxSteps = 64;
    std::array<FilterStep, maxSteps> steps {};
    int count = 0, loop = -1;
    bool ok = true;
    std::string error;
};

inline FilterTable parseFilterTable (const std::string& text)
{
    FilterTable t;
    size_t i = 0;
    const size_t n = text.size();
    auto fail = [&t] (const std::string& e) { t.ok = false; if (t.error.empty()) t.error = e; };
    auto num = [] (const std::string& s, size_t& k, int& out) -> bool
    {
        size_t d = k;
        while (d < s.size() && std::isdigit ((unsigned char) s[d])) ++d;
        if (d == k) return false;
        out = toInt (s.substr (k, d - k)); k = d; return true;
    };
    while (i < n)
    {
        while (i < n && (std::isspace ((unsigned char) text[i]) || text[i] == ',')) ++i;
        if (i >= n) break;
        if (text[i] == '|') { t.loop = t.count; ++i; continue; }
        const size_t start = i;
        while (i < n && ! std::isspace ((unsigned char) text[i]) && text[i] != ',' && text[i] != '|') ++i;
        const std::string tok = text.substr (start, i - start);
        if (t.count >= FilterTable::maxSteps) { fail ("too many steps (max 64)"); break; }
        FilterStep s;
        size_t k = 0;
        bool bad = false;
        if (k < tok.size() && (tok[k] == 'R' || tok[k] == 'r'))
        {
            ++k; int v;
            if (! num (tok, k, v)) bad = true; else s.reso = std::clamp (v, 0, 15);
        }
        else
        {
            int m = 0;
            while (k < tok.size())
            {
                const char c = (char) std::toupper ((unsigned char) tok[k]);
                if (c == 'L') m |= 1; else if (c == 'B') m |= 2; else if (c == 'H') m |= 4; else break;
                ++k;
            }
            if (m) s.mode = m;
            if (k < tok.size() && (tok[k] == '=' || tok[k] == '+' || tok[k] == '-'))
            {
                const char sign = tok[k++]; int v;
                if (! num (tok, k, v)) bad = true;
                else if (sign == '=') { s.setCut = true; s.cut = std::clamp (v, 0, 2047); }
                else s.cut = std::clamp (sign == '-' ? -v : v, -2047, 2047);
            }
        }
        if (! bad && k < tok.size() && (tok[k] == 'x' || tok[k] == 'X'))
        {
            ++k; int v;
            if (! num (tok, k, v)) bad = true; else s.repeat = std::clamp (v, 1, 255);
        }
        if (bad || k != tok.size()) { fail ("can't read '" + tok + "'"); continue; }
        s.src = (int) start; s.srcLen = (int) tok.size();
        t.steps[(size_t) t.count++] = s;
    }
    if (t.loop >= t.count) t.loop = -1;
    return t;
}

// Pulssitaulukko: pulssinleveys (0–4095) askel askeleelta nuotin alusta. "=n" asettaa, "+n"/"-n" siirtää joka tikillä,
// "xN" toistaa, "|" aloittaa silmukan. Ilman silmukkaa taulukon jälkeen jatkaa nuppien pyyhkäisy (Sweep, Min, Max).
struct PulseStep
{
    bool set = false;
    int val = 0;          // asetus (=n) tai muutos tikillä (+n/-n)
    int repeat = 1;
    int src = 0, srcLen = 0;
};

struct PulseTable
{
    static constexpr int maxSteps = 32;
    std::array<PulseStep, maxSteps> steps {};
    int count = 0, loop = -1;
    bool ok = true;
    std::string error;
};

inline PulseTable parsePulseTable (const std::string& text)
{
    PulseTable t;
    size_t i = 0;
    const size_t n = text.size();
    auto fail = [&t] (const std::string& e) { t.ok = false; if (t.error.empty()) t.error = e; };
    auto num = [] (const std::string& s, size_t& k, int& out) -> bool
    {
        size_t d = k;
        while (d < s.size() && std::isdigit ((unsigned char) s[d])) ++d;
        if (d == k) return false;
        out = toInt (s.substr (k, d - k)); k = d; return true;
    };
    while (i < n)
    {
        while (i < n && (std::isspace ((unsigned char) text[i]) || text[i] == ',')) ++i;
        if (i >= n) break;
        if (text[i] == '|') { t.loop = t.count; ++i; continue; }
        const size_t start = i;
        while (i < n && ! std::isspace ((unsigned char) text[i]) && text[i] != ',' && text[i] != '|') ++i;
        const std::string tok = text.substr (start, i - start);
        if (t.count >= PulseTable::maxSteps) { fail ("too many steps (max 32)"); break; }
        PulseStep s;
        size_t k = 0;
        int v = 0;
        bool bad = tok.empty() || (tok[0] != '=' && tok[0] != '+' && tok[0] != '-');
        if (! bad)
        {
            const char sign = tok[k++];
            if (! num (tok, k, v)) bad = true;
            else if (sign == '=') { s.set = true; s.val = std::clamp (v, 0, 4095); }
            else s.val = std::clamp (sign == '-' ? -v : v, -4095, 4095);
        }
        if (! bad && k < tok.size() && (tok[k] == 'x' || tok[k] == 'X'))
        {
            ++k;
            if (! num (tok, k, v)) bad = true; else s.repeat = std::clamp (v, 1, 255);
        }
        if (bad || k != tok.size()) { fail ("can't read '" + tok + "' (use =n, +n, -n, xN)"); continue; }
        s.src = (int) start; s.srcLen = (int) tok.size();
        t.steps[(size_t) t.count++] = s;
    }
    if (t.loop >= t.count) t.loop = -1;
    return t;
}

struct Chord
{
    std::array<int, 16> iv {};
    int count = 0;
    bool ok = true;
};

inline int hexDigit (char ch)
{
    if (ch >= '0' && ch <= '9') return ch - '0';
    ch = (char) std::toupper ((unsigned char) ch);
    return ch >= 'A' && ch <= 'F' ? ch - 'A' + 10 : -1;
}

inline Chord parseChord (const std::string& text)
{
    Chord c;
    // tracker-lyhenne: J47 (IT/S3M), 0A47 (Renoise), 047 (ProTracker / FastTracker 0xy) → 0 x y
    {
        std::string t;
        for (char ch : text) if (! std::isspace ((unsigned char) ch)) t += ch;
        std::string xy;
        if (t.size() == 3 && (t[0] == 'J' || t[0] == 'j')) xy = t.substr (1);
        else if (t.size() == 4 && t[0] == '0' && (t[1] == 'A' || t[1] == 'a')) xy = t.substr (2);
        else if (t.size() == 3 && t[0] == '0' && hexDigit (t[1]) >= 0 && hexDigit (t[2]) >= 0) xy = t.substr (1);
        if (xy.size() == 2 && hexDigit (xy[0]) >= 0 && hexDigit (xy[1]) >= 0)
        {
            c.iv[0] = 0; c.iv[1] = hexDigit (xy[0]); c.iv[2] = hexDigit (xy[1]); c.count = 3;
            return c;
        }
    }
    size_t i = 0;
    while (i < text.size())
    {
        while (i < text.size() && (std::isspace ((unsigned char) text[i]) || text[i] == ',')) ++i;
        if (i >= text.size()) break;
        size_t d = i;
        if (text[d] == '-' || text[d] == '+') ++d;
        const size_t digits = d;
        while (d < text.size() && std::isdigit ((unsigned char) text[d])) ++d;
        if (d == digits || (d < text.size() && ! std::isspace ((unsigned char) text[d]) && text[d] != ','))
        {
            c.ok = false;
            while (d < text.size() && ! std::isspace ((unsigned char) text[d])) ++d;
        }
        else if (c.count < 16) c.iv[(size_t) c.count++] = std::clamp (toInt (text.substr (i, d - i)), -48, 48);
        i = d;
    }
    if (c.count == 0) { c.iv[0] = 0; c.count = 1; }
    return c;
}
} // namespace sd
