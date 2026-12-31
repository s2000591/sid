#pragma once
#include "PluginProcessor.h"
#include "ui/Theme.h"

class PlusPanel final : public juce::Component
{
    using State=juce::AudioProcessorValueTreeState;
    struct Part
    {
        juce::Slider sub, mix, depth;
        juce::ComboBox shape, ratio;
        std::unique_ptr<State::SliderAttachment> subAtt, mixAtt, depthAtt;
        std::unique_ptr<State::ComboBoxAttachment> shapeAtt, ratioAtt;
    };
    Part part[3];
    juce::TextButton power {"SID+ ON"};
    std::unique_ptr<State::ButtonAttachment> powerAtt;
    int rowHeight() const { return (getHeight()-166)/3; }
    int column() const { return (getWidth()-38)/5; }

public:
    explicit PlusPanel(SidProcessor& p)
    {
        power.setClickingTogglesState(true);
        addAndMakeVisible(power);
        powerAtt=std::make_unique<State::ButtonAttachment>(p.apvts,"plus",power);
        auto update=[this] {
            power.setButtonText(power.getToggleState() ? "SID+ ON" : "SID+ OFF");
            repaint();
        };
        power.onStateChange=update;
        update();
        for(int i=0;i<3;++i)
        {
            auto& row=part[i];
            auto slider=[&](juce::Slider& s,const char* key)
            {
                s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
                s.setTextBoxStyle(juce::Slider::TextBoxBelow,false,78,20);
                addAndMakeVisible(s);
                return std::make_unique<State::SliderAttachment>(p.apvts,sd::ip(i,key),s);
            };
            row.subAtt=slider(row.sub,"sub");
            row.mixAtt=slider(row.mix,"fm");
            row.depthAtt=slider(row.depth,"fmindex");
            row.shape.addItemList({"Sine","Triangle"},1);
            row.ratio.addItemList({"0.5","1","2","3","3.5","5","7.01"},1);
            addAndMakeVisible(row.shape); addAndMakeVisible(row.ratio);
            row.shapeAtt=std::make_unique<State::ComboBoxAttachment>(p.apvts,sd::ip(i,"subshape"),row.shape);
            row.ratioAtt=std::make_unique<State::ComboBoxAttachment>(p.apvts,sd::ip(i,"fmratio"),row.ratio);
        }
    }
    void resized() override
    {
        power.setBounds(getWidth()-152,14,140,34);
        int w=column();
        for(int i=0;i<3;++i)
        {
            auto& r=part[i];
            int y=84+i*rowHeight()+48;
            r.sub.setBounds(19,y,w,94);
            r.shape.setBounds(29+w,y+26,w-20,32);
            r.mix.setBounds(19+2*w,y,w,94);
            r.depth.setBounds(19+3*w,y,w,94);
            r.ratio.setBounds(29+4*w,y+26,w-20,32);
        }
    }
    void paint(juce::Graphics& g) override
    {
        const auto& p=sd::ui::base();
        g.fillAll(p.bg);
        g.setColour(p.bright);
        g.setFont(sd::ui::title(32));
        g.drawText("SID+   /   OSCILLATORS",12,8,getWidth()-168,38,juce::Justification::centredLeft);
        g.setColour(p.mid);
        g.setFont(sd::ui::mono(14));
        g.drawText("Parallel voices follow the SID pitch register and envelope.",12,46,getWidth()-24,24,juce::Justification::centredLeft);
        const char* title[]={"01   MAIN / ARP","02   BASS","03   LEAD"};
        const char* label[]={"SUB LEVEL","SUB WAVE","FM MIX","FM DEPTH","FM RATIO"};
        for(int i=0;i<3;++i)
        {
            int y=84+i*rowHeight();
            auto colour=sd::ui::area(i).bright;
            g.setColour(colour.withAlpha(.08f));
            g.fillRoundedRectangle(5.f,float(y),float(getWidth()-10),float(rowHeight()-9),5);
            g.setColour(colour);
            g.setFont(sd::ui::mono(15,true));
            g.drawText(title[i],19,y+6,200,20,juce::Justification::centredLeft);
            g.setFont(sd::ui::mono(13));
            for(int k=0;k<5;++k)
                g.drawText(label[k],19+k*column(),y+29,column(),19,juce::Justification::centred);
        }
        g.setColour(p.mid);
        g.drawText("SUB    One octave down. Triangle adds harmonics for small speakers.",14,getHeight()-74,getWidth()-28,22,juce::Justification::centredLeft);
        g.drawText("FM     Try 2 for a hollow tone or 7.01 for a metallic edge.",14,getHeight()-50,getWidth()-28,22,juce::Justification::centredLeft);
        g.drawText("PATH   SID + oscillators   >   per-chip MS-20   >   output effects",14,getHeight()-26,getWidth()-28,22,juce::Justification::centredLeft);
    }
};
