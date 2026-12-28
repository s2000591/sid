#pragma once
#include "PluginProcessor.h"
#include "ui/Theme.h"

class WavePanel final : public juce::Component, private juce::Timer
{
    using State=juce::AudioProcessorValueTreeState;
    State& state;
    juce::Slider knobs[6];
    std::unique_ptr<State::SliderAttachment> links[6];
    juce::TextButton reset[2];
    int last=-1, level=0, bank=0;
    int values[64]{};

    juce::Rectangle<int> plot(int b) const
    {
        const int h=(getHeight()-166)/2;
        return {18,40+b*h,getWidth()-36,h-49};
    }
    void timerCallback() override
    {
        bool changed=false;
        for(int i=0;i<64;i++)
        {
            const int v=juce::roundToInt(state.getRawParameterValue(sd::ramId(i))->load());
            if(values[i]!=v) { values[i]=v; changed=true; }
        }
        if(changed) repaint();
    }
    void write(int i,int v)
    {
        auto* param=state.getParameter(sd::ramId(i));
        const auto norm=param->convertTo0to1(float(v));
        if(param->getValue()!=norm)
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost(norm);
            param->endChangeGesture();
        }
        values[i]=v;
    }
    void mouseDown(const juce::MouseEvent& e) override
    {
        last=-1;
        for(int b:{0,1})
            if(plot(b).contains(e.getPosition()))
            {
                bank=b;
                last=(e.x-plot(b).getX())*32/plot(b).getWidth();
                mouseDrag(e);
                break;
            }
    }
    void mouseDrag(const juce::MouseEvent& e) override
    {
        if(last<0) return;
        auto r=plot(bank);
        int x=juce::jlimit(0,31,(e.x-r.getX())*32/r.getWidth());
        int y=15-juce::jlimit(0,15,(e.y-r.getY())*16/r.getHeight());
        // Interpolate skipped columns on fast strokes in either direction.
        int d=x>=last ? 1:-1;
        for(int i=last+d;i!=x+d;i+=d)
            write(32*bank+i,juce::roundToInt(level+double(y-level)*(i-last)/(x-last)));
        if(x==last) write(32*bank+x,y);
        last=x; level=y;
        repaint();
    }
public:
    explicit WavePanel(State& s) : state(s)
    {
        for(int i=0;i<6;i++)
        {
            auto& k=knobs[i];
            addAndMakeVisible(k);
            k.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            k.setTextBoxStyle(juce::Slider::TextBoxBelow,false,78,19);
            links[i]=std::make_unique<State::SliderAttachment>(state,sd::ip(i/2,i%2?"xmorph":"xram"),k);
        }
        for(int b:{0,1})
        {
            addAndMakeVisible(reset[b]);
            reset[b].setButtonText(b?"Reset B":"Reset A");
            reset[b].onClick=[this,b] {
                for(int i=32*b;i<32*b+32;i++) write(i,sd::WaveRam::factory(i));
                repaint();
            };
        }
        timerCallback();
    }
    void visibilityChanged() override
    {
        if(isShowing()) { timerCallback(); startTimerHz(24); }
        else stopTimer();
    }
    void resized() override
    {
        for(int b:{0,1}) reset[b].setBounds(getWidth()-118,plot(b).getY()-34,100,26);
        for(int i=0;i<6;i++) knobs[i].setBounds(i*getWidth()/6,getHeight()-106,getWidth()/6,96);
    }
    void paint(juce::Graphics& g) override
    {
        const auto& p=sd::ui::base();
        g.fillAll(p.bg);
        for(int b:{0,1})
        {
            auto r=plot(b);
            auto ink=b?p.mid:p.bright;
            g.setColour(ink);
            g.setFont(sd::ui::mono(16,true));
            g.drawText(b?"B   /   FOLDED     32 x 4 BIT":"A   /   TRIANGLE   32 x 4 BIT",18,r.getY()-34,410,26,juce::Justification::centredLeft);
            for(int j=0;j<32;j++)
            {
                int x=r.getX()+j*r.getWidth()/32;
                int w=r.getX()+(j+1)*r.getWidth()/32-x-1;
                int v=15-values[32*b+j];
                for(int k=0;k<16;k++)
                {
                    int y=r.getY()+k*r.getHeight()/16;
                    int h=r.getY()+(k+1)*r.getHeight()/16-y-1;
                    bool fill=k>=std::min(v,8) && k<=std::max(v,7);
                    g.setColour(ink.withAlpha(k==v?1.f:fill?.42f:j%4==0?.14f:.08f));
                    g.fillRect(x,y,w,h);
                }
            }
        }
        const char* names[]={"MAIN / ARP","BASS","LEAD"};
        for(int i=0;i<6;i++)
        {
            g.setColour(sd::ui::area(i/2).bright);
            g.setFont(sd::ui::mono(16,true));
            if(i%2==0) g.drawText(names[i/2],i*getWidth()/6,getHeight()-157,getWidth()/3,24,juce::Justification::centred);
            g.setFont(sd::ui::mono(14));
            g.drawText(i%2?"MORPH A-B":"RAM LEVEL",i*getWidth()/6,getHeight()-130,getWidth()/6,22,juce::Justification::centred);
        }
    }
};
