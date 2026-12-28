#pragma once
#include "TablePanels.h"
#include "ui/Controls.h"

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
    sd::ui::Choice src, mode;
    sd::ui::Knob rate, level, slot;
    sd::ui::Toggle gate, boost;
    juce::Label help;
    std::vector<std::unique_ptr<DigiSlot>> slots;
    sd::ui::NewBadge badge;
};
