#pragma once
#include "PluginProcessor.h"
#include "WavePanel.h"
#include "BitPanel.h"
#include "ui/Theme.h"

class SidXPanel final : public juce::Component
{
    using State=juce::AudioProcessorValueTreeState;
    juce::TextButton power, page;
    WavePanel waves;
    BitPanel bits;
    juce::TextButton bitPage;
    juce::Slider controls[8];
    std::unique_ptr<State::SliderAttachment> bindings[8];
    std::unique_ptr<State::ButtonAttachment> powerBinding;
    int pitch() const { return (getHeight()-142)/4; }
public:
    void showBits(bool on)
    {
        showWaves(false);
        bits.setVisible(on);
        bitPage.setButtonText(on?"CHIP":"BITS");
        for(auto& c:controls) c.setVisible(!on);
        repaint();
    }
    void showWaves(bool on)
    {
        bits.setVisible(false);
        bitPage.setButtonText("BITS");
        waves.setVisible(on);
        for(auto& c:controls) c.setVisible(!on);
        page.setButtonText(on ? "CHIP" : "WAVE RAM");
        repaint();
    }
    explicit SidXPanel(SidProcessor& p) : waves(p.apvts), bits(p)
    {
        addChildComponent(waves);
        addChildComponent(bits);
        addAndMakeVisible(bitPage);
        bitPage.setButtonText("BITS");
        bitPage.onClick=[this]{ showBits(!bits.isVisible()); };
        addAndMakeVisible(page);
        page.setButtonText("WAVE RAM");
        page.onClick=[this]{ showWaves(!waves.isVisible()); };
        addAndMakeVisible(power);
        power.setClickingTogglesState(true);
        powerBinding=std::make_unique<State::ButtonAttachment>(p.apvts,"sidx",power);
        power.onStateChange=[this] {
            power.setButtonText(power.getToggleState() ? "SID-X ON" : "SID-X OFF");
            repaint();
        };
        power.onStateChange();
        for(int i=0;i<8;++i)
        {
            auto& ctrl=controls[i];
            ctrl.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            ctrl.setTextBoxStyle(juce::Slider::TextBoxBelow,false,78,19);
            ctrl.setTooltip(i==7?"Resonator centre, 110 to 3520 Hz":i==6?"Saturated feedback around the dedicated band-pass filter":
                i%2?"Phase modulation from the previous voice. Both notes must sound.":"Detuned pulses follow this voice's SID pulse width.");
            addAndMakeVisible(ctrl);
            auto id=i<6 ? sd::ip(i/2,i%2?"xfm":"swarm") : juce::String(i==6?"sidxfb":"sidxtune");
            bindings[i]=std::make_unique<State::SliderAttachment>(p.apvts,id,ctrl);
        }
    }
    void resized() override
    {
        bitPage.setBounds(getWidth()-394,15,84,34);
        page.setBounds(getWidth()-300,15,136,34);
        waves.setBounds(0,72,getWidth(),getHeight()-72);
        bits.setBounds(waves.getBounds());
        power.setBounds(getWidth()-153,15,140,34);
        for(int i=0;i<8;++i)
            controls[i].setBounds(getWidth()-331+(i%2)*166,106+(i/2)*pitch(),144,94);
    }
    void paint(juce::Graphics& g) override
    {
        const auto& p=sd::ui::base();
        g.fillAll(p.bg);
        g.setColour(p.bright);
        g.setFont(sd::ui::title(32));
        g.drawText(bits.isVisible()?"SID-X   /   BIT LAB":waves.isVisible()?"SID-X   /   WAVE RAM":"SID-X   /   EXPERIMENTAL CHIP",12,8,getWidth()-410,38,juce::Justification::centredLeft);
        g.setColour(p.mid);
        g.setFont(sd::ui::mono(14));
        if(bits.isVisible())
        {
            g.drawText("Raise RAM LEVEL and BIT MIX. Select a hex pair to replace it, then APPLY.",12,46,getWidth()-24,24,juce::Justification::centredLeft);
            return;
        }
        if(waves.isVisible())
        {
            g.drawText("Draw both waves. Raise RAM LEVEL and automate MORPH during a note.",12,46,getWidth()-24,24,juce::Justification::centredLeft);
            return;
        }
        g.drawText("Each chip has three coupled voices and one feedback loop.",12,46,getWidth()-24,24,juce::Justification::centredLeft);
        const char* names[]={"01   MAIN / ARP","02   BASS","03   LEAD","04   RESONATOR"};
        const char* notes[]={"LEAD modulates MAIN","MAIN modulates BASS","BASS modulates LEAD","Band-pass return before the MS-20"};
        for(int i=0;i<4;++i)
        {
            int y=80+i*pitch();
            auto colour=sd::ui::area(i).bright;
            g.setColour(colour.withAlpha(.08f));
            g.fillRoundedRectangle(6.f,float(y),float(getWidth()-12),float(pitch()-8),5);
            g.setColour(colour);
            g.setFont(sd::ui::mono(19,true));
            g.drawText(names[i],24,y+31,320,28,juce::Justification::centredLeft);
            g.setFont(sd::ui::mono(14));
            g.drawText(notes[i],24,y+65,360,22,juce::Justification::centredLeft);
            g.drawText(i==3?"FEEDBACK":"SUPER PWM",getWidth()-331,y+7,144,18,juce::Justification::centred);
            g.drawText(i==3?"TUNE":"CROSS FM",getWidth()-165,y+7,144,18,juce::Justification::centred);
        }
        g.setColour(p.mid);
        g.drawText("SUPER PWM    Two detuned pulses follow the pulse-width register.",14,getHeight()-54,getWidth()-24,20,juce::Justification::centredLeft);
        g.drawText("CROSS FM     Hold two notes on separate voices of the same chip.",14,getHeight()-30,getWidth()-24,20,juce::Justification::centredLeft);
    }
};
