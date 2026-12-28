#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <map>
#include "PluginProcessor.h"
#include "ui/Theme.h"
#include "ui/Tooltip.h"
#include "ui/Area.h"
#include "TablePanels.h"
#include "PatternPanel.h"
#include "SidXPanel.h"

// Ulkoasu Vinegarista (Pumin teemamoottori ja vektorinupit). Komponentin "area" valitsee väriteemoissa korostusvärin.
class SidLook : public juce::LookAndFeel_V4
{
public:
    SidLook();
    void refresh();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawGroupComponentOutline (juce::Graphics&, int w, int h, const juce::String& text, const juce::Justification&, juce::GroupComponent&) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return sd::ui::mono (13.5f); }
    juce::Font getPopupMenuFont() override { return sd::ui::mono (14.0f); }
    juce::Font getTextButtonFont (juce::TextButton&, int h) override { return sd::ui::mono (juce::jmin (13.5f, (float) h * 0.6f), true); }
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void fillTextEditorBackground (juce::Graphics&, int w, int h, juce::TextEditor&) override;
    void drawTextEditorOutline (juce::Graphics&, int w, int h, juce::TextEditor&) override;
    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String& t, juce::Point<int> p, juce::Rectangle<int> a) override
        { return kh::ui::tooltipBounds (t, p, a); }
    void drawTooltip (juce::Graphics& g, const juce::String& t, int w, int h) override { kh::ui::drawTooltip (*this, g, t, w, h); }
};

// Yhden soittimen säätimet (kolme kappaletta, näkyvissä yksi kerrallaan)
class InstrPanel : public juce::Component
{
public:
    InstrPanel (SidProcessor& p, int index);
    void resized() override;
    void refreshTexts();          // esiasetuksen vaihdon jälkeen
    void refreshEnablement();
    void pollSteps();             // soiva askel

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    };
    struct Toggle
    {
        juce::TextButton button;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> att;
    };
    struct Choice
    {
        juce::ComboBox box;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;
    };

private:
    Knob& knob (const char* name, const juce::String& label, const juce::String& tip);
    Toggle& toggle (const char* name, const juce::String& label, const juce::String& tip);
    Choice& choice (const char* name, const juce::String& label, const juce::String& tip);
    void placeKnobs (juce::Rectangle<int> r, std::initializer_list<Knob*> ks);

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

// DIGI-välilehti: samplet äänenvoimakkuusrekisterin kautta
class DigiPanel : public juce::Component
{
public:
    explicit DigiPanel (SidProcessor&);
    void resized() override;
    void poll();

private:
    SidProcessor& proc;
    juce::GroupComponent gSet, gSlots;
    InstrPanel::Choice src, mode;
    InstrPanel::Knob rate, level, slot;
    InstrPanel::Toggle gate, boost;
    juce::Label help;
    std::vector<std::unique_ptr<DigiSlot>> slots;
    sd::ui::NewBadge badge;
};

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
    InstrPanel::Knob& knob (const char* pid, const juce::String& label, const juce::String& tip);
    InstrPanel::Toggle& toggle (const char* pid, const juce::String& label, const juce::String& tip);
    InstrPanel::Choice& choice (const char* pid, const juce::String& label, const juce::String& tip);
    struct Stepper { juce::ComboBox* box; juce::TextButton prev { juce::String::fromUTF8 ("\xe2\x97\x80") }, next { juce::String::fromUTF8 ("\xe2\x96\xb6") }; };
    void addStepper (juce::ComboBox& box);
    void placeWithSteppers (juce::ComboBox& box, juce::Rectangle<int> r);
    void updateTabNames();

    SidProcessor& proc;
    SidLook look;
    std::vector<std::unique_ptr<InstrPanel::Knob>> knobs;
    std::vector<std::unique_ptr<InstrPanel::Toggle>> toggles;
    std::vector<std::unique_ptr<InstrPanel::Choice>> choices;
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
