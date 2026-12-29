#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "Engine.h"
#include "Params.h"
#include "Delays.h"
#include "SafetyChain.h"
#include "Dirt.h"

class SidProcessor : public juce::AudioProcessor, private juce::ValueTree::Listener
{
public:
    SidProcessor();
    ~SidProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return SD_PRODUCT_NAME; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // tekstikentät (viestisäie): taulukko ja sointu, jäsennysvirhe käyttöliittymälle
    // kind: 0 = aaltotaulukko, 1 = sointu, 2 = suodintaulukko (vanha bool-rajapinta: true = 0, false = 1)
    void setText (int instr, bool table, const juce::String& text) { setTextK (instr, table ? 0 : 1, text); }
    juce::String getText (int instr, bool table) const { return getTextK (instr, table ? 0 : 1); }
    juce::String textError (int instr, bool table) const { return textErrorK (instr, table ? 0 : 1); }
    void setTextK (int instr, int kind, const juce::String& text);
    juce::String getTextK (int instr, int kind) const;
    juce::String textErrorK (int instr, int kind) const;

    // DIGI-paikat (viestisäie). Tiedosto muunnetaan 8-bittiseksi ja tallentuu projektiin; tyhjä = tehdasrumpu.
    bool loadDigi (int slot, const juce::File& file, juce::String& error);
    void clearDigi (int slot);
    std::shared_ptr<const sd::DigiSample> digiSample (int slot) const;
    bool digiIsFactory (int slot) const;
    void auditionDigi (int slot) { audition = slot; }

    juce::AudioProcessorValueTreeState apvts;
    juce::String bitText(int part) const
    {
        return apvts.state.getProperty(sd::ip(part,"bits"),sd::BitProgram::presets[part]).toString();
    }

    sd::Pattern getPattern() const;
    void setPattern (const sd::Pattern&);
    // 1..256 = loop, 257..512 = chain. Negative stops the tracker.
    std::atomic<int> songCommand {0}, songCursor {-1}, songPreview {0};
    std::atomic<int> clockState {0}, clockBpm {0};
    std::atomic<unsigned> songRevision {0};

    sd::Beat getBeat() const;
    void setBeat (const sd::Beat&);
    std::atomic<int> beatCommand { 0 }, previewDrum { -1 }, beatRow { -1 };
    std::atomic<bool> beatRunning { false };
    std::array<std::atomic<int>, 3> borrowedKit;

    // näyttö (äänisäie kirjoittaa)
    std::array<std::atomic<int>, sd::kMaxVoices> shownNote;
    std::atomic<int> shownVoices { 3 };
    std::array<std::atomic<int>, 16> shownHeld;
    std::atomic<int> shownHeldN { 0 };
    std::array<std::atomic<int>, 3> shownTable, shownFilter, shownPulse, shownArp;   // taulukoiden soiva askel, -1 = ei soi
    std::atomic<int> shownDigi { -1 };

private:
    void valueTreePropertyChanged (juce::ValueTree&, const juce::Identifier&) override;
    void reparseTexts();
    void rebuildDigi (int slot);

    const sd::Reader rd { apvts };
    sd::Engine engine;
    std::array<sd::Instr, 3> instr;
    juce::SpinLock textLock;
    std::array<sd::BitProgram,3> pendingBits;
    std::array<sd::Table, 3> pendingTable;
    std::array<sd::Chord, 3> pendingChord;
    std::array<sd::ArpTable, 3> pendingArp;
    std::array<sd::FilterTable, 3> pendingFilter;
    std::array<sd::PulseTable, 3> pendingPulse;
    double fallbackBeat=0;
    bool hostMuted=false;
    sd::Pattern pendingPattern;
    std::atomic<bool> songDirty {true};
    void readPattern();
    sd::Beat pendingBeat;
    std::atomic<bool> beatDirty { true };
    void readBeat();
    std::atomic<bool> textsDirty { true };
    std::array<juce::String, 15> errors;   // 3 instruments, 5 text fields each
    kh::Suodin post[2][2];   // [suodin][kanava]
    int postType[2] { -2, -2 };
    kfx::Perusviive echo;
    sd::Dirt dirt[2];
    // liveDigi on äänisäikeen, pendingDigi viestisäikeen. Vaihto swapilla: vanhan muistin vapauttaa aina viestisäie.
    std::array<std::shared_ptr<const sd::DigiSample>, sd::kDigiSlots> liveDigi, pendingDigi, uiDigi;
    std::array<bool, sd::kDigiSlots> digiChanged {};
    std::atomic<bool> digiDirty { false };
    std::atomic<int> audition { -1 };
    kh::SafetyChain safety;
    std::vector<float> bufL, bufR;
    double fs = 48000;
    int currentProgram = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SidProcessor)
};
