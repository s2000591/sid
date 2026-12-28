#pragma once
// Tehdasesiasetukset. Jokainen alkaa oletuksista (kaikki parametrit oletusarvoon), sitten muutokset.
// Arvot annetaan "luonnollisina" (esim. ADSR 0–15, cutoff 0..1, valintojen indeksi), ei 0..1-normaalina.
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>
#include <utility>
#include "DeskBank.h"

namespace sd
{
struct Preset
{
    const char* name;
    std::vector<std::pair<const char*, float>> values;   // ei initializer_list: sen taulukko ei elä staattisessa vektorissa
    const char* table[3];
    const char* chord[3];
    const char* ftable[3] = { "", "", "" };   // suodintaulukot (valinnainen)
    const char* ptable[3] = { "", "", "" };   // pulssitaulukot (valinnainen)
    const char* atable[3] = { "", "", "" };
};

// i1_… = soitin 1 (ARP-tilassa pääkanava ja arpeggio), i2_… = soitin 2 (basso), i3_… = soitin 3 (lead)
inline const std::vector<Preset>& presets()
{
    // Rakennetaan yksi kerrallaan: MSVC kaatui (C1001) yhteen isoon alustuslausekkeeseen.
    static const std::vector<Preset> p = []
    {
        std::vector<Preset> v;
        v.push_back (Preset { "Trio: Arp / Bass / Lead",
          { { "mode", 1 }, { "cutoff", 0.32f }, { "reso", 9 },
            { "i1_pul", 1 }, { "i1_filt", 1 }, { "i1_a", 0 }, { "i1_d", 6 }, { "i1_s", 11 }, { "i1_r", 5 }, { "i1_pw", 0.3f }, { "i1_pwsweep", 24 },
            { "i1_pwmin", 0.15f }, { "i1_pwmax", 0.85f }, { "i1_pwmode", 1 }, { "i1_arp", 1 }, { "i1_arpspeed", 0 },
            { "i2_pul", 1 }, { "i2_filt", 1 }, { "i2_a", 0 }, { "i2_d", 9 }, { "i2_s", 6 }, { "i2_r", 3 }, { "i2_pw", 0.25f },
            { "i2_oct", -1 }, { "i2_fenv", 0.35f }, { "i2_fenvtime", 180 },
            { "i3_pul", 0 }, { "i3_saw", 1 }, { "i3_a", 1 }, { "i3_d", 8 }, { "i3_s", 12 }, { "i3_r", 7 }, { "i3_vibdepth", 0.35f },
            { "i3_vibdelay", 350 }, { "i3_glide", 40 }, { "dly_mix", 0.18f } },
          { "", "P-12 |*", "" }, { "0 4 7", "0 4 7", "0 4 7" } });
        v.push_back (Preset { "Hubbard Arp (1 frame)",
          { { "mode", 1 }, { "cutoff", 0.6f }, { "reso", 7 }, { "i1_filt", 1 }, { "i1_pul", 1 }, { "i1_a", 0 }, { "i1_d", 0 }, { "i1_s", 15 }, { "i1_r", 3 }, { "i1_pw", 0.2f },
            { "i1_pwsweep", 32 }, { "i1_pwmin", 0.1f }, { "i1_pwmax", 0.6f }, { "i1_pwmode", 1 }, { "i1_arp", 1 }, { "i1_arpspeed", 0 } },
          { "", "", "" }, { "", "", "" } });
        v.push_back (Preset { "Octave Arp Up-Down",
          { { "mode", 1 }, { "cutoff", 0.5f }, { "reso", 9 }, { "i1_filt", 1 }, { "i1_pul", 1 }, { "i1_a", 0 }, { "i1_d", 4 }, { "i1_s", 12 }, { "i1_r", 4 }, { "i1_pw", 0.45f },
            { "i1_pwsweep", 12 }, { "i1_pwmode", 1 }, { "i1_arp", 1 }, { "i1_arpspeed", 1 }, { "i1_arpdir", 2 }, { "i1_arpoct", 2 },
            { "dly_mix", 0.22f }, { "dly_time", 2 } },
          { "", "", "" }, { "", "", "" } });
        v.push_back (Preset { "One Finger J47 (major)",
          { { "mode", 1 }, { "i1_pul", 1 }, { "i1_a", 0 }, { "i1_d", 2 }, { "i1_s", 13 }, { "i1_r", 4 }, { "i1_pw", 0.35f },
            { "i1_pwsweep", 20 }, { "i1_pwmode", 1 }, { "i1_arp", 2 }, { "i1_arpspeed", 0 } },
          { "", "", "" }, { "J47", "", "" } });
        v.push_back (Preset { "One Finger J37 (minor)",
          { { "mode", 1 }, { "i1_pul", 1 }, { "i1_a", 0 }, { "i1_d", 2 }, { "i1_s", 13 }, { "i1_r", 4 }, { "i1_pw", 0.35f },
            { "i1_pwsweep", 20 }, { "i1_pwmode", 1 }, { "i1_arp", 2 }, { "i1_arpspeed", 0 } },
          { "", "", "" }, { "J37", "", "" } });
        v.push_back (Preset { "Minor 7 Filter Sweep",
          { { "mode", 1 }, { "cutoff", 0.18f }, { "reso", 12 }, { "i1_pul", 0 }, { "i1_saw", 1 }, { "i1_filt", 1 }, { "i1_a", 0 },
            { "i1_d", 9 }, { "i1_s", 9 }, { "i1_r", 6 }, { "i1_arp", 2 }, { "i1_arpspeed", 1 }, { "i1_arpoct", 2 },
            { "i1_fenv", 0.55f }, { "i1_fenvtime", 450 }, { "dly_mix", 0.25f } },
          { "", "", "" }, { "0 3 7 10", "", "" } });
        v.push_back (Preset { "PWM Moan (mono lead)",
          { { "mode", 1 }, { "cutoff", 0.36f }, { "reso", 13 }, { "dirt_grit", 0.55f }, { "dirt_tone", 8500 }, { "i1_pul", 1 }, { "i1_filt", 1 }, { "i1_a", 3 }, { "i1_d", 9 },
            { "i1_s", 13 }, { "i1_r", 9 }, { "i1_pw", 0.08f }, { "i1_pwsweep", 7 }, { "i1_pwmin", 0.04f }, { "i1_pwmax", 0.6f },
            { "i1_pwmode", 1 }, { "i1_arp", 0 }, { "i1_glide", 90 }, { "i1_vibdepth", 0.3f }, { "i1_vibrate", 4.5f },
            { "i1_vibdelay", 450 }, { "i1_hr", 0 }, { "dly_mix", 0.2f }, { "dly_time", 3 } },
          { "", "", "" }, { "", "", "" } });
        v.push_back (Preset { "PWM Moan Pad (poly)",
          { { "mode", 0 }, { "chips", 2 }, { "model", 1 }, { "cutoff", 0.5f }, { "reso", 6 }, { "i1_pul", 1 }, { "i1_filt", 1 },
            { "i1_a", 9 }, { "i1_d", 10 }, { "i1_s", 12 }, { "i1_r", 10 }, { "i1_pw", 0.1f }, { "i1_pwsweep", 5 },
            { "i1_pwmin", 0.05f }, { "i1_pwmax", 0.55f }, { "i1_pwmode", 1 }, { "i1_arp", 0 }, { "i1_vibdepth", 0.12f },
            { "i1_vibrate", 3.5f }, { "i1_vibdelay", 600 }, { "dly_mix", 0.28f }, { "dly_time", 4 }, { "dly_fb", 0.45f } },
          { "", "", "" }, { "", "", "" } });
        v.push_back (Preset { "Galway Bass",
          { { "mode", 1 }, { "cutoff", 0.15f }, { "reso", 13 }, { "i1_pul", 1 }, { "i1_filt", 1 }, { "i1_a", 0 }, { "i1_d", 8 },
            { "i1_s", 7 }, { "i1_r", 2 }, { "i1_pw", 0.22f }, { "i1_arp", 0 }, { "i1_oct", -1 }, { "i1_fenv", 0.5f },
            { "i1_fenvtime", 140 }, { "i1_legato", 0 } },
          { "P-12 |*", "", "" }, { "", "", "" } });
        v.push_back (Preset { "Noise Pluck Lead",
          { { "mode", 1 }, { "i1_pul", 1 }, { "i1_saw", 0 }, { "i1_a", 0 }, { "i1_d", 9 }, { "i1_s", 9 }, { "i1_r", 6 },
            { "i1_pw", 0.4f }, { "i1_arp", 0 }, { "i1_vibdepth", 0.25f }, { "i1_vibdelay", 250 }, { "i1_legato", 0 },
            { "dly_mix", 0.2f } },
          { "N+24 |*", "", "" }, { "", "", "" } });
        v.push_back (Preset { "Split: Bass + Arp",
          { { "mode", 2 }, { "split", 55 }, { "cutoff", 0.28f }, { "reso", 10 },
            { "i1_pul", 1 }, { "i1_a", 0 }, { "i1_d", 3 }, { "i1_s", 12 }, { "i1_r", 4 }, { "i1_pw", 0.3f }, { "i1_pwsweep", 18 },
            { "i1_pwmode", 1 }, { "i1_arp", 1 }, { "i1_arpspeed", 0 },
            { "i2_pul", 1 }, { "i2_filt", 1 }, { "i2_a", 0 }, { "i2_d", 8 }, { "i2_s", 8 }, { "i2_r", 3 }, { "i2_pw", 0.25f },
            { "i2_fenv", 0.4f }, { "i2_legato", 0 } },
          { "", "P-12 |*", "" }, { "", "", "" } });
        v.push_back (Preset { "Random Arp 1/32",
          { { "mode", 1 }, { "model", 1 }, { "i1_pul", 0 }, { "i1_tri", 1 }, { "i1_a", 0 }, { "i1_d", 3 }, { "i1_s", 14 },
            { "i1_r", 5 }, { "i1_arp", 1 }, { "i1_arpspeed", 10 }, { "i1_arpdir", 4 }, { "i1_arpoct", 3 }, { "dly_mix", 0.3f },
            { "dly_time", 1 } },
          { "", "", "" }, { "", "", "" } });
        v.push_back (Preset { "Ring Bell",
          { { "mode", 0 }, { "chips", 2 }, { "i1_pul", 0 }, { "i1_tri", 1 }, { "i1_ring", 1 }, { "i1_a", 0 }, { "i1_d", 10 },
            { "i1_s", 0 }, { "i1_r", 10 }, { "i1_arp", 0 }, { "dly_mix", 0.3f } },
          { "", "", "" }, { "", "", "" } });
        // Purettu Chris Hülsbeckin R-Type-introsta (HVSC, 1988) rekisterilokista: ei suodinta lainkaan,
        // joka nuotti alkaa kohinaiskulla, arpeggiot käännettyinä sointuina (0 5 9 / 0 5 8) yhden kehyksen tahdissa,
        // lead liukuu sävelen alle ja nousee kohdalleen (N+3 P-9 P-4).
        v.push_back (Preset { "R-Type style (Huelsbeck)",
          { { "mode", 1 }, { "dirt_grit", 0.4f },
            { "i1_pul", 1 }, { "i1_a", 0 }, { "i1_d", 9 }, { "i1_s", 9 }, { "i1_r", 6 }, { "i1_pw", 0.3f }, { "i1_pwsweep", 30 },
            { "i1_pwmin", 0.12f }, { "i1_pwmax", 0.6f }, { "i1_pwmode", 1 }, { "i1_arp", 2 }, { "i1_arpspeed", 0 },
            { "i2_pul", 1 }, { "i2_a", 0 }, { "i2_d", 9 }, { "i2_s", 0 }, { "i2_r", 9 }, { "i2_pw", 0.13f }, { "i2_pwsweep", 32 },
            { "i2_pwmin", 0.1f }, { "i2_pwmax", 0.55f }, { "i2_pwmode", 1 }, { "i2_legato", 0 },
            { "i3_pul", 1 }, { "i3_saw", 0 }, { "i3_a", 0 }, { "i3_d", 7 }, { "i3_s", 6 }, { "i3_r", 9 }, { "i3_pw", 0.4f },
            { "i3_pwsweep", 20 }, { "i3_pwmode", 1 }, { "i3_vibdepth", 0.3f }, { "i3_vibdelay", 300 }, { "i3_legato", 0 } },
          { "N+24 P+12 |P+0", "N=93 |P+0", "N+3 P-9 P-4 |P+0" }, { "0 5 9", "0 4 7", "0 4 7" } });
        // Purettu Jeroen Telin Turbo Outrun -titlestä (HVSC, 1989): kaikki äänet suotimen läpi (LP+BP, reso 3, cutoff 1568),
        // arpeggiot kahden kehyksen tahdissa (0 4 9 / 0 3 8), nuotti alkaa hiljaisella kehyksellä ja korkealla kohinaklikillä,
        // lead pulssi + synkka pitkinä nuotteina, melodia liukuu alhaalta (0-4 T-4 P-4).
        v.push_back (Preset { "Turbo Outrun style (Tel)",
          { { "mode", 1 }, { "cutoff", 0.766f }, { "reso", 3 }, { "flp", 1 }, { "fbp", 1 }, { "dirt_grit", 0.4f },
            { "i1_pul", 1 }, { "i1_filt", 1 }, { "i1_a", 0 }, { "i1_d", 0 }, { "i1_s", 10 }, { "i1_r", 9 }, { "i1_pw", 0.35f },
            { "i1_pwsweep", 24 }, { "i1_pwmode", 1 }, { "i1_arp", 1 }, { "i1_arpspeed", 1 },
            { "i2_pul", 1 }, { "i2_filt", 1 }, { "i2_a", 0 }, { "i2_d", 8 }, { "i2_s", 10 }, { "i2_r", 9 }, { "i2_pw", 0.3f },
            { "i2_pwsweep", 18 }, { "i2_pwmode", 1 }, { "i2_legato", 0 },
            { "i3_pul", 1 }, { "i3_saw", 0 }, { "i3_sync", 1 }, { "i3_filt", 1 }, { "i3_a", 0 }, { "i3_d", 0 }, { "i3_s", 4 },
            { "i3_r", 14 }, { "i3_pw", 0.5f }, { "i3_vibdepth", 0.25f }, { "i3_vibdelay", 400 } },
          { "0 N=106 |P+0", "P-12 |P+0", "0 N=106 |*" }, { "0 4 9", "0 4 7", "0 4 7" } });
        // --- Säveltäjätyylit 69 klassikon purun perusteella (docs/sid-analyysi.md). Arvot ovat tilastojen mediaaneja,
        //     eivät yhden kappaleen kopioita.
        v.push_back (Preset { "Hubbard Lead (style)",
          { { "mode", 1 }, { "i1_pul", 1 }, { "i1_a", 0 }, { "i1_d", 8 }, { "i1_s", 4 }, { "i1_r", 7 }, { "i1_pw", 0.25f },
            { "i1_pwsweep", 32 }, { "i1_pwmin", 0.08f }, { "i1_pwmax", 0.55f }, { "i1_pwmode", 1 }, { "i1_arp", 0 },
            { "i1_vibdepth", 0.29f }, { "i1_vibrate", 5.9f }, { "i1_vibdelay", 200 }, { "i1_legato", 0 } },
          { "", "", "" }, { "", "", "" } });
        v.push_back (Preset { "Hubbard Octave Arp (style)",
          { { "mode", 1 }, { "i1_pul", 1 }, { "i1_a", 0 }, { "i1_d", 9 }, { "i1_s", 10 }, { "i1_r", 10 }, { "i1_pw", 0.3f },
            { "i1_pwsweep", 32 }, { "i1_pwmode", 1 }, { "i1_arp", 2 }, { "i1_arpspeed", 0 } },
          { "", "", "" }, { "0 12", "", "" } });
        v.push_back (Preset { "Hubbard Bass (style)",
          { { "mode", 1 }, { "i1_pul", 0 }, { "i1_tri", 1 }, { "i1_a", 0 }, { "i1_d", 9 }, { "i1_s", 0 }, { "i1_r", 10 },
            { "i1_arp", 0 }, { "i1_legato", 0 } },
          { "T+0 N+0 |T+0", "", "" }, { "", "", "" } });
        v.push_back (Preset { "Galway PWM Lead (style)",
          { { "mode", 1 }, { "i1_pul", 1 }, { "i1_a", 0 }, { "i1_d", 9 }, { "i1_s", 8 }, { "i1_r", 9 }, { "i1_pw", 0.15f },
            { "i1_pwsweep", 40 }, { "i1_pwmin", 0.05f }, { "i1_pwmax", 0.7f }, { "i1_pwmode", 1 }, { "i1_arp", 0 },
            { "i1_vibdepth", 0.24f }, { "i1_vibrate", 3.7f }, { "i1_vibdelay", 300 } },
          { "", "", "" }, { "", "", "" } });
        v.push_back (Preset { "Daglish Vibrato Lead (style)",
          { { "mode", 1 }, { "i1_pul", 1 }, { "i1_a", 1 }, { "i1_d", 8 }, { "i1_s", 5 }, { "i1_r", 10 }, { "i1_pw", 0.3f },
            { "i1_pwsweep", 46 }, { "i1_pwmode", 1 }, { "i1_arp", 0 }, { "i1_vibdepth", 0.24f }, { "i1_vibrate", 5.2f },
            { "i1_vibdelay", 120 } },
          { "", "", "" }, { "", "", "" } });
        v.push_back (Preset { "Follin Filter Arp (style)",
          { { "mode", 1 }, { "cutoff", 0.3f }, { "reso", 15 }, { "i1_pul", 1 }, { "i1_filt", 1 }, { "i1_a", 0 }, { "i1_d", 8 },
            { "i1_s", 8 }, { "i1_r", 8 }, { "i1_pw", 0.35f }, { "i1_pwsweep", 60 }, { "i1_pwmode", 1 }, { "i1_arp", 1 },
            { "i1_arpspeed", 2 }, { "i1_fenv", 0.4f }, { "i1_fenvtime", 250 } },
          { "", "", "" }, { "", "", "" }, { "=1500 -30x20 |=700", "", "" } });
        v.push_back (Preset { "Rowlands Filter Lead (style)",
          { { "mode", 1 }, { "cutoff", 0.35f }, { "reso", 12 }, { "i1_pul", 1 }, { "i1_filt", 1 }, { "i1_a", 0 }, { "i1_d", 8 },
            { "i1_s", 9 }, { "i1_r", 9 }, { "i1_pw", 0.3f }, { "i1_pwsweep", 80 }, { "i1_pwmode", 1 }, { "i1_arp", 0 },
            { "i1_vibdepth", 0.23f }, { "i1_vibrate", 7.8f }, { "i1_vibdelay", 250 }, { "i1_fenv", 0.3f }, { "i1_fenvtime", 400 } },
          { "", "", "" }, { "", "", "" } });
        v.push_back (Preset { "Laxity Test-bit Lead (style)",
          { { "mode", 1 }, { "model", 1 }, { "cutoff", 0.4f }, { "reso", 15 }, { "i1_pul", 1 }, { "i1_filt", 1 }, { "i1_hrtest", 1 },
            { "i1_a", 0 }, { "i1_d", 9 }, { "i1_s", 6 }, { "i1_r", 9 }, { "i1_pw", 0.4f }, { "i1_pwsweep", 32 }, { "i1_pwmode", 1 },
            { "i1_arp", 0 }, { "i1_vibdepth", 0.32f }, { "i1_vibrate", 3.6f }, { "i1_fenv", 0.5f }, { "i1_fenvtime", 300 } },
          { "N+0 |*", "", "" }, { "", "", "" }, { "=1100 |+24x14 -24x14", "", "" } });
        // --- Suodintaulukko (0.3.0): datassa puolet säveltäjistä liikuttaa cutoffia jatkuvasti
        v.push_back (Preset { "Filter Table Bass",
          { { "mode", 1 }, { "reso", 13 }, { "i1_pul", 1 }, { "i1_saw", 1 }, { "i1_filt", 1 }, { "i1_a", 0 }, { "i1_d", 8 }, { "i1_s", 6 },
            { "i1_r", 4 }, { "i1_pw", 0.3f }, { "i1_arp", 0 }, { "i1_oct", -1 }, { "i1_legato", 0 } },
          { "P-12 |*", "", "" }, { "", "", "" }, { "L=1900 -90x6 -25x20 |=380", "", "" } });
        v.push_back (Preset { "Wah Lead (filter table)",
          { { "mode", 1 }, { "reso", 14 }, { "i1_pul", 1 }, { "i1_filt", 1 }, { "i1_a", 1 }, { "i1_d", 9 }, { "i1_s", 10 }, { "i1_r", 8 },
            { "i1_pw", 0.35f }, { "i1_pwsweep", 24 }, { "i1_pwmode", 1 }, { "i1_arp", 0 }, { "i1_vibdepth", 0.25f }, { "i1_vibdelay", 300 } },
          { "", "", "" }, { "", "", "" }, { "LB=400 |+40x18 -40x18", "", "" } });
        v.push_back (Preset { "Zap Arp (filter table)",
          { { "mode", 1 }, { "reso", 15 }, { "i1_pul", 1 }, { "i1_filt", 1 }, { "i1_a", 0 }, { "i1_d", 6 }, { "i1_s", 10 }, { "i1_r", 5 },
            { "i1_pw", 0.4f }, { "i1_pwsweep", 30 }, { "i1_pwmode", 1 }, { "i1_arp", 1 }, { "i1_arpspeed", 0 } },
          { "", "", "" }, { "", "", "" }, { "L=2000 -180x6 =700 |-4x50 +4x50", "", "" } });
        v.push_back (Preset { "Hollow HP Sweep",
          { { "mode", 0 }, { "chips", 2 }, { "reso", 12 }, { "i1_saw", 1 }, { "i1_pul", 0 }, { "i1_filt", 1 }, { "i1_a", 6 }, { "i1_d", 10 },
            { "i1_s", 11 }, { "i1_r", 10 }, { "i1_arp", 0 }, { "i1_vibdepth", 0.15f }, { "i1_vibdelay", 500 }, { "dly_mix", 0.25f } },
          { "", "", "" }, { "", "", "" }, { "H=200 +12x60 |BH+6x40 -6x40", "", "" } });
        v.push_back (Preset { "Tel Scoop Lead",
          { { "mode", 1 }, { "cutoff", 0.766f }, { "reso", 3 }, { "flp", 1 }, { "fbp", 1 },
            { "i1_pul", 1 }, { "i1_filt", 1 }, { "i1_a", 0 }, { "i1_d", 8 }, { "i1_s", 8 }, { "i1_r", 9 }, { "i1_pw", 0.4f },
            { "i1_pwsweep", 16 }, { "i1_pwmode", 1 }, { "i1_arp", 0 }, { "i1_vibdepth", 0.3f }, { "i1_vibdelay", 350 },
            { "i1_legato", 0 } },
          { "0-4 T-4 P-4 |P+0", "", "" }, { "", "", "" } });
        v.push_back (Preset { "Kick (table)",
          { { "mode", 0 }, { "chips", 1 }, { "i1_pul", 1 }, { "i1_a", 0 }, { "i1_d", 8 }, { "i1_s", 0 }, { "i1_r", 8 },
            { "i1_pw", 0.5f }, { "i1_arp", 0 } },
          { "N=84 P=50 P=45 P=41 P=38 P=36 P=34 T=33 T=32 |T=31", "", "" }, { "", "", "" } });
        v.push_back (Preset { "Snare (table)",
          { { "mode", 0 }, { "chips", 1 }, { "i1_pul", 1 }, { "i1_a", 0 }, { "i1_d", 9 }, { "i1_s", 0 }, { "i1_r", 9 },
            { "i1_pw", 0.5f }, { "i1_arp", 0 } },
          { "N=92 P=52 P=48 N=88 N=86 N=84 |N=82", "", "" }, { "", "", "" } });
        v.push_back (Preset { "Hi-hat (table)",
          { { "mode", 0 }, { "chips", 1 }, { "i1_pul", 0 }, { "i1_noi", 1 }, { "i1_a", 0 }, { "i1_d", 5 }, { "i1_s", 0 },
            { "i1_r", 4 }, { "i1_arp", 0 } },
          { "N=110 |N=106", "", "" }, { "", "", "" } });
        // --- 0.4.0: DIGI ja 2SID
        v.push_back (Preset { "NEW Digi Drums + Arp (ch 4)",
          { { "mode", 1 }, { "digi_src", 2 }, { "digi_rate", 8000 }, { "cutoff", 0.32f }, { "reso", 9 }, { "dirt_grit", 0.4f },
            { "i1_pul", 1 }, { "i1_a", 0 }, { "i1_d", 6 }, { "i1_s", 10 }, { "i1_r", 5 }, { "i1_pw", 0.3f }, { "i1_pwsweep", 24 },
            { "i1_pwmin", 0.15f }, { "i1_pwmax", 0.8f }, { "i1_pwmode", 1 }, { "i1_arp", 1 }, { "i1_arpspeed", 0 },
            { "i2_pul", 1 }, { "i2_filt", 1 }, { "i2_d", 9 }, { "i2_s", 6 }, { "i2_r", 3 }, { "i2_pw", 0.25f }, { "i2_fenv", 0.35f },
            { "i2_fenvtime", 180 }, { "i2_legato", 0 },
            { "i3_pul", 0 }, { "i3_saw", 1 }, { "i3_a", 1 }, { "i3_d", 8 }, { "i3_s", 11 }, { "i3_r", 7 }, { "i3_vibdepth", 0.3f } },
          { "", "P-12 |*", "" }, { "0 4 7", "0 4 7", "0 4 7" } });
        v.push_back (Preset { "NEW 2SID Wide Arp",
          { { "mode", 1 }, { "stereo", 1 }, { "detune", 9 }, { "cutoff", 0.55f }, { "reso", 8 }, { "i1_filt", 1 }, { "i1_pul", 1 },
            { "i1_a", 0 }, { "i1_d", 4 }, { "i1_s", 12 }, { "i1_r", 8 }, { "i1_pw", 0.3f }, { "i1_pwsweep", 18 }, { "i1_pwmin", 0.12f },
            { "i1_pwmax", 0.7f }, { "i1_pwmode", 1 }, { "i1_arp", 1 }, { "i1_arpspeed", 0 }, { "dly_mix", 0.18f } },
          { "", "", "" }, { "", "", "" } });
        v.push_back (Preset { "NEW 2SID Wide Lead",
          { { "mode", 1 }, { "stereo", 1 }, { "detune", 12 }, { "model", 1 }, { "i1_pul", 1 }, { "i1_a", 1 }, { "i1_d", 8 }, { "i1_s", 12 },
            { "i1_r", 8 }, { "i1_pw", 0.2f }, { "i1_pwsweep", 9 }, { "i1_pwmin", 0.08f }, { "i1_pwmax", 0.55f }, { "i1_pwmode", 1 },
            { "i1_arp", 0 }, { "i1_glide", 45 }, { "i1_vibdepth", 0.25f }, { "i1_vibdelay", 350 }, { "i1_vel", 1 }, { "dly_mix", 0.2f } },
          { "N+24 |*", "", "" }, { "", "", "" } });
        // --- 0.4.1: PWM-leadit oikeiden kappaleiden rekisterilokeista (docs/sid-analyysi.md, "PWM-leadit")
        v.push_back (Preset { "NEW Tel Moan Lead (style)",      // Cybernoid: pulssi aukeaa nopeasti, sitten hidas edestakainen
          { { "mode", 1 }, { "i1_pul", 1 }, { "i1_a", 0 }, { "i1_d", 10 }, { "i1_s", 12 }, { "i1_r", 10 }, { "i1_pw", 1536.0f / 4095.0f },
            { "i1_pwsweep", 16 }, { "i1_pwmin", 1536.0f / 4095.0f }, { "i1_pwmax", 3328.0f / 4095.0f }, { "i1_pwmode", 1 }, { "i1_arp", 0 },
            { "i1_legato", 0 }, { "i1_vibdepth", 0.5f }, { "i1_vibrate", 5.0f }, { "i1_vibdelay", 640 } },
          { "", "", "" }, { "", "", "" }, { "", "", "" }, { "+192x2 +160x2 +80x12", "", "" } });
        v.push_back (Preset { "NEW Tel Scoop Moan (style)",     // Hawkeye: sama idea suotimen läpi, nuotti liukuu kaksi puolisäveltä alhaalta
          { { "mode", 1 }, { "cutoff", 1152.0f / 2047.0f }, { "reso", 15 }, { "i1_pul", 1 }, { "i1_filt", 1 }, { "i1_a", 2 }, { "i1_d", 0 },
            { "i1_s", 11 }, { "i1_r", 10 }, { "i1_pw", 768.0f / 4095.0f }, { "i1_pwsweep", 48 }, { "i1_pwmin", 1248.0f / 4095.0f },
            { "i1_pwmax", 2592.0f / 4095.0f }, { "i1_pwmode", 1 }, { "i1_arp", 0 }, { "i1_legato", 0 }, { "i1_scoop", -2 },
            { "i1_vibdepth", 0.3f }, { "i1_vibrate", 5.0f }, { "i1_vibdelay", 320 } },
          { "", "", "" }, { "", "", "" }, { "", "", "" }, { "+96x3 +64x3 +32x3", "", "" } });
        v.push_back (Preset { "NEW Hubbard Running PWM (style)",   // Commando: nopea pulssi jatkaa nuotista toiseen, vibrato heti
          { { "mode", 1 }, { "i1_pul", 1 }, { "i1_a", 2 }, { "i1_d", 9 }, { "i1_s", 5 }, { "i1_r", 10 }, { "i1_pw", 0.6f }, { "i1_pwsweep", 224 },
            { "i1_pwmin", 2080.0f / 4095.0f }, { "i1_pwmax", 3648.0f / 4095.0f }, { "i1_pwmode", 1 }, { "i1_pwnote", 1 }, { "i1_arp", 0 },
            { "i1_legato", 0 }, { "i1_vibdepth", 0.19f }, { "i1_vibrate", 6.3f }, { "i1_vibdelay", 0 } },
          { "", "", "" }, { "", "", "" } });
        v.push_back (Preset { "NEW Galway Slow Opener (style)",   // Ocean Loader 2: ohut alku, hidas isku, pulssi kiertää ympäri
          { { "mode", 1 }, { "i1_pul", 1 }, { "i1_a", 8 }, { "i1_d", 3 }, { "i1_s", 10 }, { "i1_r", 10 }, { "i1_pw", 100.0f / 4095.0f },
            { "i1_pwsweep", 25 }, { "i1_pwmin", 0.01f }, { "i1_pwmax", 0.99f }, { "i1_pwmode", 2 }, { "i1_arp", 0 }, { "i1_legato", 0 },
            { "i1_vibdepth", 0.2f }, { "i1_vibrate", 4.2f }, { "i1_vibdelay", 800 } },
          { "", "", "" }, { "", "", "" }, { "", "", "" }, { "+70x20", "", "" } });
        // Uusi pankki aina loppuun. Ensimmäinen soitin toimii yksin, ilman jälkikäsittelyä.
        for (const auto& patch : leadBank())
        {
            const auto& g = patch.global;
            const auto& i = patch.instrument;
            v.push_back (Preset { patch.name,
              { { "mode", (float) g.mode }, { "model", (float) g.model }, { "cutoff", (float) g.cutoff }, { "reso", (float) g.reso },
                { "stereo", (float) g.stereo }, { "width", (float) g.width }, { "detune", (float) g.detune },
                { "i1_arp", (float) i.arpMode }, { "i1_filt", (float) i.filter }, { "i2_filt", 0 },
                { "i1_pul", (float) (i.wave == wPulse) }, { "i1_tri", (float) (i.wave == wTri) }, { "i1_saw", (float) (i.wave == wSaw) },
                { "i1_a", (float) i.a }, { "i1_d", (float) i.d }, { "i1_s", (float) i.s }, { "i1_r", (float) i.r },
                { "i1_pw", (float) i.pw }, { "i1_pwmin", (float) i.pwMin }, { "i1_pwmax", (float) i.pwMax },
                { "i1_pwsweep", (float) i.pwSweep }, { "i1_pwmode", (float) i.pwMode }, { "i1_pwnote", (float) i.pwKeep },
                { "i1_scoop", (float) i.scoop }, { "i1_glide", (float) i.glideMs },
                { "i1_vibdepth", (float) i.vibDepth }, { "i1_vibrate", (float) i.vibRate }, { "i1_vibdelay", (float) i.vibDelayMs },
                { "i1_vibtri", (float) i.registerVib }, { "i1_pwmirror", (float) i.mirrorPulse },
                { "dirt_grit", 0 }, { "dirt_hum", 0 }, { "dirt_noise", 0 }, { "dirt_tone", 20000 } },
              { patch.wave, "", "" }, { "", "", "" }, { patch.filter, "", "" }, { patch.pulse, "", "" } });
        }
        // Keep existing program indices. Each trio uses the same settings as the offline player.
        const auto firstTrio = v.size();
        for (const auto& t : trioBank())
        {
            const auto& g = t.global;
            Preset pr { t.name, { { "mode", 1 }, { "model", (float) g.model }, { "cutoff", (float) g.cutoff },
                { "reso", (float) g.reso }, { "stereo", (float) g.stereo }, { "detune", (float) g.detune },
                { "width", (float) g.width }, { "dirt_grit", 0 }, { "dirt_hum", 0 }, { "dirt_noise", 0 },
                { "dirt_tone", 20000 } }, { "", "", t.leadWave }, { "", "", "" },
                { "", "", t.leadFilter }, { "", "", t.leadPulse } };
            const auto& arp = t.parts[0];
            const auto& bass = t.parts[1];
            const auto& lead = t.parts[2];
            pr.values.insert (pr.values.end(), {
                { "i1_pul", float(arp.wave == wPulse) }, { "i1_tri", float(arp.wave == wTri) },
                { "i1_saw", float(arp.wave == wSaw) }, { "i1_arpspeed", float(arp.arpSpeed) },
                { "i1_arpdir", float(arp.arpDir) }, { "i1_arpoct", float(arp.arpOct) },
                { "i1_pw", float(arp.pw) }, { "i1_pwmin", float(arp.pwMin) }, { "i1_pwmax", float(arp.pwMax) },
                { "i1_pwmode", float(arp.pwMode) }, { "i1_pwsweep", float(arp.pwSweep) }, { "i1_pwnote", 1 },
                { "i1_a", float(arp.a) }, { "i1_d", float(arp.d) }, { "i1_s", float(arp.s) }, { "i1_r", float(arp.r) },
                { "i2_legato", 0 }, { "i2_pw", float(bass.pw) }, { "i2_filt", float(bass.filter) },
                { "i2_d", float(bass.d) }, { "i2_s", float(bass.s) }, { "i2_r", float(bass.r) },
                { "i3_pul", float(lead.wave == wPulse) }, { "i3_tri", float(lead.wave == wTri) },
                { "i3_saw", float(lead.wave == wSaw) }, { "i3_filt", float(lead.filter) },
                { "i3_a", float(lead.a) }, { "i3_d", float(lead.d) }, { "i3_s", float(lead.s) }, { "i3_r", float(lead.r) },
                { "i3_pw", float(lead.pw) }, { "i3_pwmin", float(lead.pwMin) }, { "i3_pwmax", float(lead.pwMax) },
                { "i3_pwmode", float(lead.pwMode) }, { "i3_pwsweep", float(lead.pwSweep) },
                { "i3_scoop", float(lead.scoop) }, { "i3_glide", float(lead.glideMs) },
                { "i3_vibdepth", float(lead.vibDepth) }, { "i3_vibrate", float(lead.vibRate) },
                { "i3_vibdelay", float(lead.vibDelayMs) }, { "i3_vibtri", float(lead.registerVib) },
                { "i3_pwmirror", float(lead.mirrorPulse) } });
            v.push_back (std::move (pr));
        }
        for (const auto& d : deskBank)
        {
            auto pr = v[firstTrio + (size_t) d.trio];
            pr.name = d.name;
            pr.table[0] = d.wave; pr.ptable[0] = d.pulse;
            pr.atable[0] = d.arp; pr.ftable[0] = d.filter;
            for (auto& pair : pr.values)
            {
                if (std::string (pair.first) == "i1_arpspeed") pair.second = (float) d.speed;
                if (std::string (pair.first) == "i1_s") pair.second = 8;
                if (std::string (pair.first) == "i1_pwnote") pair.second = 0;
                if (std::string (pair.first) == "i2_filt") pair.second = 0;
            }
            pr.values.insert (pr.values.end(), { { "i1_arp", 0 }, { "i1_filt", 1 } });
            v.push_back (std::move (pr));
        }
        return v;
    }();
    return p;
}

inline void applyPreset (juce::AudioProcessorValueTreeState& s, int index)
{
    const auto& all = presets();
    const auto& pr = all[(size_t) juce::jlimit (0, (int) all.size() - 1, index)];
    for (auto* p : s.processor.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (rp->paramID != "gain" && rp->paramID != "hostsync" && rp->paramID != "hostlpb")
                rp->setValueNotifyingHost (rp->getDefaultValue());
    for (const auto& [id, val] : pr.values)
        if (auto* rp = s.getParameter (id))
            rp->setValueNotifyingHost (rp->convertTo0to1 (val));
    for (int i = 0; i < 3; ++i)
    {
        s.state.setProperty ("i" + juce::String (i + 1) + "_table", juce::String (pr.table[i]), nullptr);
        s.state.setProperty ("i" + juce::String (i + 1) + "_chord", juce::String (pr.chord[i][0] ? pr.chord[i] : "0 4 7"), nullptr);
        s.state.setProperty ("i" + juce::String (i + 1) + "_ftable", juce::String (pr.ftable[i]), nullptr);
        s.state.setProperty ("i" + juce::String (i + 1) + "_atable", juce::String (pr.atable[i]), nullptr);
        s.state.setProperty ("i" + juce::String (i + 1) + "_ptable", juce::String (pr.ptable[i]), nullptr);
    }
}
} // namespace sd
