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
    const juce::String getName() const override { return "Sid"; }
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
    void setText (int instr, bool table, const juce::String& text);
    juce::String getText (int instr, bool table) const;
    juce::String textError (int instr, bool table) const;

    juce::AudioProcessorValueTreeState apvts;

    // näyttö (äänisäie kirjoittaa)
    std::array<std::atomic<int>, sd::kMaxVoices> shownNote;
    std::atomic<int> shownVoices { 3 };
    std::array<std::atomic<int>, 16> shownHeld;
    std::atomic<int> shownHeldN { 0 };

private:
    void valueTreePropertyChanged (juce::ValueTree&, const juce::Identifier&) override;
    void reparseTexts();

    sd::Engine engine;
    std::array<sd::Instr, 3> instr;
    juce::SpinLock textLock;
    std::array<sd::Table, 3> pendingTable;
    std::array<sd::Chord, 3> pendingChord;
    std::atomic<bool> textsDirty { true };
    std::array<juce::String, 6> errors;
    kh::Suodin post[2];
    int postType[2] { -2, -2 };
    kfx::Perusviive echo;
    sd::Dirt dirt;
    kh::SafetyChain safety;
    std::vector<float> mono;
    double fs = 48000;
    int currentProgram = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SidProcessor)
};
