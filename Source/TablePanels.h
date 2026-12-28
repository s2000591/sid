#pragma once
// Askelnäkymä (taulukon askeleet ruutuina, soiva palaa) ja DIGI-paneeli.
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "ui/Area.h"

class StepStrip : public juce::Component, public juce::SettableTooltipClient
{
public:
    StepStrip();
    struct Cell { juce::String text; int src = 0, len = 0, repeat = 1; };
    void setCells (std::vector<Cell> c, int loopStart);
    void setWave (const juce::String& text);     // jäsentää aaltotaulukon
    void setFilter (const juce::String& text);   // jäsentää suodintaulukon
    void setPulse (const juce::String& text);    // jäsentää pulssitaulukon
    void setPlaying (int step);
    std::function<void (int start, int length)> onPick;   // napsautus: valitse askel tekstikentästä
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    float cellWidth() const;
    std::vector<Cell> cells;
    int loop = -1, playing = -1;
};

class DigiSlot : public juce::Component, public juce::FileDragAndDropTarget
{
public:
    DigiSlot (SidProcessor&, int index);
    void paint (juce::Graphics&) override;
    void resized() override;
    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; }
    void fileDragEnter (const juce::StringArray&, int, int) override { drag = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { drag = false; repaint(); }
    void filesDropped (const juce::StringArray&, int, int) override;
    void poll (int playingSlot);
    std::function<void (int slot, const juce::StringArray&)> onFiles;   // useampi tiedosto täyttää seuraavat paikat
    bool load (const juce::File&);

private:
    SidProcessor& proc;
    int idx;
    bool drag = false, lit = false;
    juce::String error;
    std::shared_ptr<const sd::DigiSample> shown;
    juce::TextButton play { "PLAY" }, open { "LOAD" }, reset { "RESET" };
    std::unique_ptr<juce::FileChooser> chooser;
};

// A shared view of the four text programs, with independent playback cursors.
class InstrumentDesk final : public juce::Component
{
public:
    InstrumentDesk (SidProcessor&, int);
    void refresh();
    void poll();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    juce::TextButton close { "BACK" };
private:
    struct Lane
    {
        juce::TextEditor editor;
        juce::StringArray tokens;
        std::vector<int> starts;
        int loop = -1, playing = -1;
        juce::String error;
    };
    static constexpr int kinds[4] = { 0, 3, 4, 2 };
    static constexpr int rows = 16, top = 146;
    SidProcessor& proc;
    int index, page = 0;
    Lane lanes[4];
    juce::TextButton prev { "<" }, next { ">" };
    juce::ComboBox arpSpeed, tableSpeed, pulseSpeed, filterSpeed;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> arpLink, tableLink, pulseLink, filterLink;
    void read (int);
    void showPage (int);
    int columnWidth() const { return (getWidth() - 48) / 4; }
    int rowHeight() const { return juce::jmax (1, (getHeight() - top - 40) / rows); }
};

class BeatPanel final : public juce::Component
{
public:
    explicit BeatPanel (SidProcessor&);
    void poll();
    void resized() override;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    SidProcessor& proc;
    sd::Beat pattern, backup;
    juce::TextButton enable { "ON" }, loop { "PLAY" }, guard { "LOCK LEAD" }, clear { "CLEAR" }, undo { "UNDO" };
    juce::ComboBox examples;
    juce::Slider length, swing;
    juce::TextButton pads[sd::Beat::drums];
    static constexpr int gridX = 120, gridY = 162, dy = 42;
    int dx() const { return juce::jmax (1, (getWidth() - gridX - 10) / 16); }
    int y (int lane) const { return gridY + dy * lane + (lane >= sd::Beat::drums ? 15 : 0); }
    void commit (sd::Beat);
};
