#pragma once
#include <map>
#include "TablePanels.h"
#include "ui/Controls.h"

// Yhden soittimen säätimet (kolme kappaletta, näkyvissä yksi kerrallaan)
class InstrPanel : public juce::Component
{
public:
    InstrPanel (SidProcessor& p, int index);
    void resized() override;
    void refreshTexts();          // esiasetuksen vaihdon jälkeen
    void refreshEnablement();
    void pollSteps();             // soiva askel

    using Knob = sd::ui::Knob;
    using Toggle = sd::ui::Toggle;
    using Choice = sd::ui::Choice;

private:
    Knob& knob (const char* name, const juce::String& label, const juce::String& tip);
    Toggle& toggle (const char* name, const juce::String& label, const juce::String& tip);
    Choice& choice (const char* name, const juce::String& label, const juce::String& tip);

    SidProcessor& proc;
    int idx;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<std::unique_ptr<Toggle>> toggles;
    std::vector<std::unique_ptr<Choice>> choices;
    std::map<juce::String, juce::Component*> byName;
    juce::GroupComponent gWave, gEnv, gPulse, gPitch, gArp, gVib, gTable;
    juce::TextEditor chordEdit, tableEdit, ftableEdit;
    juce::Label chordLabel, tableHelp, tableError, chordError, ftableLabel, ftableHelp, ftableError;
    std::vector<std::unique_ptr<juce::TextButton>> examples, fexamples;
    StepStrip waveSteps, filterSteps, pulseSteps;
    juce::TextButton openDesk { "INSTRUMENT DESK" };
    InstrumentDesk desk;
    juce::String shownWave { "?" }, shownFilter { "?" }, shownPulse { "?" };
    juce::Label ptableLabel, ptableHelp, ptableError;
    juce::TextEditor ptableEdit;
    std::vector<std::unique_ptr<juce::TextButton>> pexamples;
    sd::ui::NewBadge nSteps, nVel, nPulse, nPwNote, nScoop;
};
