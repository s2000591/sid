#pragma once
#include "PluginProcessor.h"
#include "ui/SidLook.h"
#include "InstrPanel.h"
#include "DigiPanel.h"
#include "PatternPanel.h"
#include "SidXPanel.h"

class SidEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SidEditor (SidProcessor&);
    ~SidEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void applyTheme();
    void selectInstr (int i);
    void showBits(bool on) { sidxPanel->showBits(on); }
    void showWaves(bool on) { sidxPanel->showWaves(on); }
    void pollNow() { timerCallback(); }
    bool keyPressed(const juce::KeyPress& k) override
    {
        if(k.getKeyCode()==juce::KeyPress::F2Key)
        {
            selectInstr(5);
            patterns->grabKeyboardFocus();
            return true;
        }
        if(k.getKeyCode()==juce::KeyPress::F8Key)
        {
            proc.songPreview=0;
            proc.songCommand=-1;
            return true;
        }
        return false;
    }

private:
    void timerCallback() override;
    sd::ui::Knob& knob (const char* pid, const juce::String& label, const juce::String& tip);
    sd::ui::Toggle& toggle (const char* pid, const juce::String& label, const juce::String& tip);
    sd::ui::Choice& choice (const char* pid, const juce::String& label, const juce::String& tip);
    struct Stepper { juce::ComboBox* box; juce::TextButton prev { juce::String::fromUTF8 ("\xe2\x97\x80") }, next { juce::String::fromUTF8 ("\xe2\x96\xb6") }; };
    void addStepper (juce::ComboBox& box);
    void placeWithSteppers (juce::ComboBox& box, juce::Rectangle<int> r);
    void updateTabNames();

    SidProcessor& proc;
    SidLook look;
    std::vector<std::unique_ptr<sd::ui::Knob>> knobs;
    std::vector<std::unique_ptr<sd::ui::Toggle>> toggles;
    std::vector<std::unique_ptr<sd::ui::Choice>> choices;
    std::map<juce::String, juce::Component*> byId;
    std::vector<std::unique_ptr<Stepper>> steppers;
    std::unique_ptr<InstrPanel> panels[3];
    std::unique_ptr<DigiPanel> digiPanel;
    std::unique_ptr<BeatPanel> beats;
    std::unique_ptr<PatternPanel> patterns;
    std::unique_ptr<SidXPanel> sidxPanel;
    juce::TextButton tabs[7];
    int current = 0;
    juce::GroupComponent gChip, gPostA, gPostB, gEcho, gOut, gPlay, gDirt, gStereo;
    sd::ui::NewBadge nDigi, nStereo, nSplit, nChipOut;
    juce::ComboBox presetBox, themeBox;
    juce::Label themeLabel, status;
    juce::TooltipWindow tooltips { this, 500 };
    juce::String lastStatus;
    int lastProgram = -1;
    std::array<juce::String, 6> lastTexts;
};
