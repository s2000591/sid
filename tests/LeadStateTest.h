#pragma once
#include "LeadTest.h"
#include "PluginProcessor.h"
#include "Presets.h"

namespace leadtest
{
inline void state()
{
    auto proc = std::make_unique<SidProcessor>();
    auto& p = *proc;
    const auto& bank = sd::leadBank();
    constexpr int first = 38; // 0.4.1:n tehdaspankki jää paikoilleen
    sd::Reader reader (p.apvts);

    check (p.getNumPrograms() >= first + (int) bank.size(), "missing factory bank");
    for (int k = 0; k < first; ++k)
    {
        p.setCurrentProgram (k);
        for (auto& i : reader.ins) check (! i.vibtri.b() && ! i.pwmirror.b(), "legacy switches");
    }

    for (size_t k = 0; k < bank.size(); ++k)
    {
        p.setCurrentProgram (first + (int) k);
        const auto& patch = bank[k];
        check (p.getProgramName (first + (int) k) == patch.name, "program name");
        for (const auto& [id, value] : sd::presets()[(size_t) first + k].values)
        {
            auto* raw = p.apvts.getRawParameterValue (id);
            check (raw && std::abs (raw->load() - value) < 0.001f, id);
        }
        check (p.apvts.state["i1_table"].toString() == patch.wave
            && p.apvts.state["i1_ftable"].toString() == patch.filter
            && p.apvts.state["i1_ptable"].toString() == patch.pulse, "preset table");
        sd::Instr in;
        reader.instr (0, in);
        check (in.wave == patch.instrument.wave && in.arpMode == sd::aOff
            && in.registerVib == patch.instrument.registerVib && in.mirrorPulse == patch.instrument.mirrorPulse
            && reader.global().stereo == patch.global.stereo, "parameter mapping");
    }

    const int trioStart = first + (int) bank.size();
    check (p.getNumPrograms() >= trioStart + (int) sd::trioBank().size(), "missing trios");
    for (size_t k = 0; k < sd::trioBank().size(); ++k)
    {
        const auto& t = sd::trioBank()[k];
        p.setCurrentProgram (trioStart + (int) k);
        check (p.getProgramName (trioStart + (int) k) == t.name, "trio name");
        check (reader.global().stereo == t.global.stereo && reader.global().model == t.global.model, "trio chip");
        for (int j = 0; j < 3; ++j)
        {
            sd::Instr actual;
            reader.instr (j, actual);
            const auto& part = t.parts[j];
            check (actual.wave == part.wave && actual.filter == part.filter && actual.arpMode == part.arpMode
                && actual.arpSpeed == part.arpSpeed && actual.arpDir == part.arpDir && actual.arpOct == part.arpOct
                && actual.mirrorPulse == part.mirrorPulse && actual.legato == part.legato, "trio voice");
        }
        check (p.apvts.state["i3_table"].toString() == t.leadWave
            && p.apvts.state["i3_ftable"].toString() == t.leadFilter
            && p.apvts.state["i3_ptable"].toString() == t.leadPulse, "trio tables");
    }

    const int deskStart = trioStart + (int) sd::trioBank().size();
    for (size_t n = 0; n < sd::deskBank.size(); ++n)
    {
        p.setCurrentProgram (deskStart + (int) n);
        const auto& d = sd::deskBank[n];
        check (p.getTextK (0, 4) == d.arp && p.textErrorK (0, 4).isEmpty(), "desk program");
        sd::Instr i;
        reader.instr (0, i);
        check (i.arpSpeed == d.speed && i.arpMode == sd::aOff && i.filter, "desk parameters");
    }
    p.setTextK (1, 4, "|0 7x2");
    p.setBeat (sd::Beat::example (2));
    juce::MemoryBlock deskState;
    p.getStateInformation (deskState);
    p.setCurrentProgram (0);
    check (p.getTextK (0, 4).isEmpty() && p.getTextK (1, 4).isEmpty(), "clear desk on preset change");
    p.setBeat ({});
    p.setStateInformation (deskState.getData(), (int) deskState.getSize());
    check (p.getBeat().encode() == sd::Beat::example (2).encode(), "tracker recall");
    check (p.getTextK (1, 4) == "|0 7x2", "desk state restore");

    // Prosessorin oikea MIDI-polku, yksi erillinen testiääni per esiasetus.
    for (size_t k = 0; k < bank.size(); ++k)
    {
        auto instrument = std::make_unique<SidProcessor>();
        instrument->setCurrentProgram (first + (int) k);
        instrument->prepareToPlay (48000, 256);
        juce::AudioBuffer<float> audio (2, 256);
        juce::MidiBuffer midi;
        float peak = 0;
        for (int block = 0; block < 160; ++block)
        {
            audio.clear();
            midi.clear();
            if (block == 0) midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.85f), 0);
            if (block == 150) midi.addEvent (juce::MidiMessage::noteOff (1, 60), 0);
            instrument->processBlock (audio, midi);
            if (block >= 100 && block < 150) peak = std::max (peak, audio.getMagnitude (0, 256));
        }
        check (peak > 0.01f && peak < 1.0f, "processor level");
    }

    p.setCurrentProgram (first + 3);
    juce::MemoryBlock data;
    p.getStateInformation (data);
    p.setCurrentProgram (0);
    check (! reader.ins[0].vibtri.b() && ! reader.ins[0].pwmirror.b(), "legacy preset");
    p.setStateInformation (data.getData(), (int) data.getSize());
    check (reader.ins[0].vibtri.b() && reader.ins[0].pwmirror.b(), "state restore");

    // Vanhassa tilassa molemmat parametrit puuttuvat kaikilta kolmelta soittimelta.
    auto old = p.apvts.copyState();
    for (int i = 0; i < 3; ++i)
        for (auto key : { "pwmirror", "vibtri" })
        {
            const auto id = sd::ip (i, key);
            old.removeChild (old.getChildWithProperty ("id", id), nullptr);
            p.apvts.getParameter (id)->setValueNotifyingHost (1.0f);
        }
    old.removeProperty ("tracker", nullptr);
    old.removeProperty ("i1_atable", nullptr);
    p.setTextK (0, 4, "|0 7");
    juce::AudioProcessor::copyXmlToBinary (*old.createXml(), data);
    p.setStateInformation (data.getData(), (int) data.getSize());
    check (! p.getBeat().enabled, "tracker off in legacy state");
    check (p.getTextK (0, 4).isEmpty(), "legacy state has no arp table");
    for (auto& i : reader.ins) check (! i.vibtri.b() && ! i.pwmirror.b(), "legacy state");
}
} // namespace leadtest
