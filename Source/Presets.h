#pragma once
// Tehdasesiasetukset. Jokainen alkaa oletuksista (kaikki parametrit oletusarvoon), sitten muutokset.
// Arvot annetaan "luonnollisina" (esim. ADSR 0–15, cutoff 0..1, valintojen indeksi), ei 0..1-normaalina.
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>
#include <utility>

namespace sd
{
struct Preset
{
    const char* name;
    std::vector<std::pair<const char*, float>> values;   // ei initializer_list: sen taulukko ei elä staattisessa vektorissa
    const char* table[3];
    const char* chord[3];
};

// i1_… = soitin 1 (ARP-tilassa pääkanava ja arpeggio), i2_… = soitin 2 (basso), i3_… = soitin 3 (lead)
inline const std::vector<Preset>& presets()
{
    static const std::vector<Preset> p {
        { "Trio: Arp / Bass / Lead",
          { { "mode", 1 }, { "cutoff", 0.32f }, { "reso", 9 },
            { "i1_pul", 1 }, { "i1_filt", 1 }, { "i1_a", 0 }, { "i1_d", 6 }, { "i1_s", 11 }, { "i1_r", 5 }, { "i1_pw", 0.3f }, { "i1_pwsweep", 24 },
            { "i1_pwmin", 0.15f }, { "i1_pwmax", 0.85f }, { "i1_pwmode", 1 }, { "i1_arp", 1 }, { "i1_arpspeed", 0 },
            { "i2_pul", 1 }, { "i2_filt", 1 }, { "i2_a", 0 }, { "i2_d", 9 }, { "i2_s", 6 }, { "i2_r", 3 }, { "i2_pw", 0.25f },
            { "i2_oct", -1 }, { "i2_fenv", 0.35f }, { "i2_fenvtime", 180 },
            { "i3_pul", 0 }, { "i3_saw", 1 }, { "i3_a", 1 }, { "i3_d", 8 }, { "i3_s", 12 }, { "i3_r", 7 }, { "i3_vibdepth", 0.35f },
            { "i3_vibdelay", 350 }, { "i3_glide", 40 }, { "dly_mix", 0.18f } },
          { "", "P-12 |*", "" }, { "0 4 7", "0 4 7", "0 4 7" } },
        { "Hubbard Arp (1 frame)",
          { { "mode", 1 }, { "cutoff", 0.6f }, { "reso", 7 }, { "i1_filt", 1 }, { "i1_pul", 1 }, { "i1_a", 0 }, { "i1_d", 0 }, { "i1_s", 15 }, { "i1_r", 3 }, { "i1_pw", 0.2f },
            { "i1_pwsweep", 32 }, { "i1_pwmin", 0.1f }, { "i1_pwmax", 0.6f }, { "i1_pwmode", 1 }, { "i1_arp", 1 }, { "i1_arpspeed", 0 } },
          { "", "", "" }, { "", "", "" } },
        { "Octave Arp Up-Down",
          { { "mode", 1 }, { "cutoff", 0.5f }, { "reso", 9 }, { "i1_filt", 1 }, { "i1_pul", 1 }, { "i1_a", 0 }, { "i1_d", 4 }, { "i1_s", 12 }, { "i1_r", 4 }, { "i1_pw", 0.45f },
            { "i1_pwsweep", 12 }, { "i1_pwmode", 1 }, { "i1_arp", 1 }, { "i1_arpspeed", 1 }, { "i1_arpdir", 2 }, { "i1_arpoct", 2 },
            { "dly_mix", 0.22f }, { "dly_time", 2 } },
          { "", "", "" }, { "", "", "" } },
        { "One Finger J47 (major)",
          { { "mode", 1 }, { "i1_pul", 1 }, { "i1_a", 0 }, { "i1_d", 2 }, { "i1_s", 13 }, { "i1_r", 4 }, { "i1_pw", 0.35f },
            { "i1_pwsweep", 20 }, { "i1_pwmode", 1 }, { "i1_arp", 2 }, { "i1_arpspeed", 0 } },
          { "", "", "" }, { "J47", "", "" } },
        { "One Finger J37 (minor)",
          { { "mode", 1 }, { "i1_pul", 1 }, { "i1_a", 0 }, { "i1_d", 2 }, { "i1_s", 13 }, { "i1_r", 4 }, { "i1_pw", 0.35f },
            { "i1_pwsweep", 20 }, { "i1_pwmode", 1 }, { "i1_arp", 2 }, { "i1_arpspeed", 0 } },
          { "", "", "" }, { "J37", "", "" } },
        { "Minor 7 Filter Sweep",
          { { "mode", 1 }, { "cutoff", 0.18f }, { "reso", 12 }, { "i1_pul", 0 }, { "i1_saw", 1 }, { "i1_filt", 1 }, { "i1_a", 0 },
            { "i1_d", 9 }, { "i1_s", 9 }, { "i1_r", 6 }, { "i1_arp", 2 }, { "i1_arpspeed", 1 }, { "i1_arpoct", 2 },
            { "i1_fenv", 0.55f }, { "i1_fenvtime", 450 }, { "dly_mix", 0.25f } },
          { "", "", "" }, { "0 3 7 10", "", "" } },
        { "PWM Moan (mono lead)",
          { { "mode", 1 }, { "cutoff", 0.36f }, { "reso", 13 }, { "dirt_grit", 0.55f }, { "dirt_tone", 8500 }, { "i1_pul", 1 }, { "i1_filt", 1 }, { "i1_a", 3 }, { "i1_d", 9 },
            { "i1_s", 13 }, { "i1_r", 9 }, { "i1_pw", 0.08f }, { "i1_pwsweep", 7 }, { "i1_pwmin", 0.04f }, { "i1_pwmax", 0.6f },
            { "i1_pwmode", 1 }, { "i1_arp", 0 }, { "i1_glide", 90 }, { "i1_vibdepth", 0.3f }, { "i1_vibrate", 4.5f },
            { "i1_vibdelay", 450 }, { "i1_hr", 0 }, { "dly_mix", 0.2f }, { "dly_time", 3 } },
          { "", "", "" }, { "", "", "" } },
        { "PWM Moan Pad (poly)",
          { { "mode", 0 }, { "chips", 2 }, { "model", 1 }, { "cutoff", 0.5f }, { "reso", 6 }, { "i1_pul", 1 }, { "i1_filt", 1 },
            { "i1_a", 9 }, { "i1_d", 10 }, { "i1_s", 12 }, { "i1_r", 10 }, { "i1_pw", 0.1f }, { "i1_pwsweep", 5 },
            { "i1_pwmin", 0.05f }, { "i1_pwmax", 0.55f }, { "i1_pwmode", 1 }, { "i1_arp", 0 }, { "i1_vibdepth", 0.12f },
            { "i1_vibrate", 3.5f }, { "i1_vibdelay", 600 }, { "dly_mix", 0.28f }, { "dly_time", 4 }, { "dly_fb", 0.45f } },
          { "", "", "" }, { "", "", "" } },
        { "Galway Bass",
          { { "mode", 1 }, { "cutoff", 0.15f }, { "reso", 13 }, { "i1_pul", 1 }, { "i1_filt", 1 }, { "i1_a", 0 }, { "i1_d", 8 },
            { "i1_s", 7 }, { "i1_r", 2 }, { "i1_pw", 0.22f }, { "i1_arp", 0 }, { "i1_oct", -1 }, { "i1_fenv", 0.5f },
            { "i1_fenvtime", 140 }, { "i1_legato", 0 } },
          { "P-12 |*", "", "" }, { "", "", "" } },
        { "Noise Pluck Lead",
          { { "mode", 1 }, { "i1_pul", 1 }, { "i1_saw", 0 }, { "i1_a", 0 }, { "i1_d", 9 }, { "i1_s", 9 }, { "i1_r", 6 },
            { "i1_pw", 0.4f }, { "i1_arp", 0 }, { "i1_vibdepth", 0.25f }, { "i1_vibdelay", 250 }, { "i1_legato", 0 },
            { "dly_mix", 0.2f } },
          { "N+24 |*", "", "" }, { "", "", "" } },
        { "Split: Bass + Arp",
          { { "mode", 2 }, { "split", 55 }, { "cutoff", 0.28f }, { "reso", 10 },
            { "i1_pul", 1 }, { "i1_a", 0 }, { "i1_d", 3 }, { "i1_s", 12 }, { "i1_r", 4 }, { "i1_pw", 0.3f }, { "i1_pwsweep", 18 },
            { "i1_pwmode", 1 }, { "i1_arp", 1 }, { "i1_arpspeed", 0 },
            { "i2_pul", 1 }, { "i2_filt", 1 }, { "i2_a", 0 }, { "i2_d", 8 }, { "i2_s", 8 }, { "i2_r", 3 }, { "i2_pw", 0.25f },
            { "i2_fenv", 0.4f }, { "i2_legato", 0 } },
          { "", "P-12 |*", "" }, { "", "", "" } },
        { "Random Arp 1/32",
          { { "mode", 1 }, { "model", 1 }, { "i1_pul", 0 }, { "i1_tri", 1 }, { "i1_a", 0 }, { "i1_d", 3 }, { "i1_s", 14 },
            { "i1_r", 5 }, { "i1_arp", 1 }, { "i1_arpspeed", 10 }, { "i1_arpdir", 4 }, { "i1_arpoct", 3 }, { "dly_mix", 0.3f },
            { "dly_time", 1 } },
          { "", "", "" }, { "", "", "" } },
        { "Ring Bell",
          { { "mode", 0 }, { "chips", 2 }, { "i1_pul", 0 }, { "i1_tri", 1 }, { "i1_ring", 1 }, { "i1_a", 0 }, { "i1_d", 10 },
            { "i1_s", 0 }, { "i1_r", 10 }, { "i1_arp", 0 }, { "dly_mix", 0.3f } },
          { "", "", "" }, { "", "", "" } },
        { "Kick (table)",
          { { "mode", 0 }, { "chips", 1 }, { "i1_pul", 1 }, { "i1_a", 0 }, { "i1_d", 8 }, { "i1_s", 0 }, { "i1_r", 8 },
            { "i1_pw", 0.5f }, { "i1_arp", 0 } },
          { "N=84 P=50 P=45 P=41 P=38 P=36 P=34 T=33 T=32 |T=31", "", "" }, { "", "", "" } },
        { "Snare (table)",
          { { "mode", 0 }, { "chips", 1 }, { "i1_pul", 1 }, { "i1_a", 0 }, { "i1_d", 9 }, { "i1_s", 0 }, { "i1_r", 9 },
            { "i1_pw", 0.5f }, { "i1_arp", 0 } },
          { "N=92 P=52 P=48 N=88 N=86 N=84 |N=82", "", "" }, { "", "", "" } },
        { "Hi-hat (table)",
          { { "mode", 0 }, { "chips", 1 }, { "i1_pul", 0 }, { "i1_noi", 1 }, { "i1_a", 0 }, { "i1_d", 5 }, { "i1_s", 0 },
            { "i1_r", 4 }, { "i1_arp", 0 } },
          { "N=110 |N=106", "", "" }, { "", "", "" } },
    };
    return p;
}

inline void applyPreset (juce::AudioProcessorValueTreeState& s, int index)
{
    const auto& all = presets();
    const auto& pr = all[(size_t) juce::jlimit (0, (int) all.size() - 1, index)];
    for (auto* p : s.processor.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (rp->paramID != "gain")
                rp->setValueNotifyingHost (rp->getDefaultValue());
    for (const auto& [id, val] : pr.values)
        if (auto* rp = s.getParameter (id))
            rp->setValueNotifyingHost (rp->convertTo0to1 (val));
    for (int i = 0; i < 3; ++i)
    {
        s.state.setProperty ("i" + juce::String (i + 1) + "_table", juce::String (pr.table[i]), nullptr);
        s.state.setProperty ("i" + juce::String (i + 1) + "_chord", juce::String (pr.chord[i][0] ? pr.chord[i] : "0 4 7"), nullptr);
    }
}
} // namespace sd
