#pragma once
#include "PluginProcessor.h"
#include "ui/Theme.h"

class BitPanel final : public juce::Component, private juce::Timer
{
    using Link=juce::AudioProcessorValueTreeState::SliderAttachment;
    SidProcessor& proc;
    juce::TextButton parts[3], presets[4], mask[4], insert, apply, revert;
    juce::ComboBox operation;
    juce::TextEditor editor;
    juce::Slider control[11];
    std::unique_ptr<Link> link[11];
    juce::String status,saved;
    int part=2;
    bool valid=true;
    void timerCallback() override
    {
        auto text=proc.bitText(part);
        if(saved!=text) load();
    }
    void load()
    {
        saved=proc.bitText(part);
        editor.setText(saved,false);
        validate();
    }
    void validate()
    {
        auto text=editor.getText();
        sd::BitProgram p;
        valid=sd::BitProgram::parse(text.toStdString(),p);
        status=valid ? juce::String(p.size)+" / 64   "+(saved==text?"LIVE":"PRESS APPLY")
                     : "Check hex pairs, length and jump targets";
        apply.setEnabled(valid && saved!=text);
        for(int i=0;i<3;i++) parts[i].setEnabled(i!=part && saved==text);
        repaint();
    }
    void commit()
    {
        validate();
        if(!valid) return;
        proc.apvts.state.setProperty(sd::ip(part,"bits"),editor.getText(),nullptr);
        proc.updateHostDisplay(juce::AudioProcessor::ChangeDetails().withNonParameterStateChanged(true));
        load();
    }
    void choose(int i)
    {
        part=i;
        const char* keys[]={"xram","xmorph","xrate","xdepth","xbend","xrot"};
        for(int k=0;k<6;k++)
        {
            link[k].reset();
            link[k]=std::make_unique<Link>(proc.apvts,sd::ip(i,keys[k]),control[k]);
        }
        load();
    }
    void visibilityChanged() override
    {
        if(isShowing()) { timerCallback(); startTimerHz(5); }
        else stopTimer();
    }
public:
    explicit BitPanel(SidProcessor& p) : proc(p)
    {
        auto button=[this](juce::TextButton& b,juce::String name,auto action){
            addAndMakeVisible(b); b.setButtonText(name); b.onClick=action;
        };
        const char* voices[]={"MAIN / ARP","BASS","LEAD"};
        const char* patterns[]={"XOR","SPIN","MIRROR","WRAP"};
        for(int i=0;i<3;i++) button(parts[i],voices[i],[this,i]{choose(i);});
        for(int i=0;i<4;i++)
        {
            button(presets[i],patterns[i],[this,i]{
                editor.setText(sd::BitProgram::presets[i],false); commit();
            });
            button(mask[i],"0",[this,i]{ mask[i].setButtonText(mask[i].getToggleState()?"1":"0"); });
            mask[i].setClickingTogglesState(true);
        }
        mask[3].setToggleState(true,juce::sendNotificationSync);
        addAndMakeVisible(operation);
        operation.addItemList(juce::StringArray{"0 Pass","1 XOR","2 AND","3 OR","4 Rotate","5 Reverse bits",
            "6 Shift wave","7 Mirror wave","8 Add","9 Multiply","A Gray","B Invert","C Jump 00","D Jump 10","E Jump 20","F Jump 30"},1);
        operation.setSelectedId(2,juce::dontSendNotification);
        button(insert,"INSERT",[this]{
            int arg=0;
            for(auto& m:mask) arg=arg*2+int(m.getToggleState());
            auto text=editor.getText();
            const auto selection=editor.getHighlightedRegion();
            juce::String word=juce::String::toHexString(256+16*(operation.getSelectedId()-1)+arg).substring(1).toUpperCase();
            auto left=text.substring(0,selection.getStart()).trimEnd();
            auto right=text.substring(selection.getEnd()).trimStart();
            auto prefix=left+(left.isEmpty()?"":" ")+word;
            editor.setText(prefix+(right.isEmpty()?"":" ")+right,false);
            editor.setCaretPosition(prefix.length()); validate();
        });
        button(apply,"APPLY",[this]{commit();});
        button(revert,"REVERT",[this]{load();});
        addAndMakeVisible(editor);
        editor.setMultiLine(true,true);
        editor.setFont(sd::ui::mono(18));
        editor.onTextChange=[this]{validate();};
        const char* global[]={"xdrift","xbleed","xdac","xsag","xclock"};
        for(int i=0;i<11;i++)
        {
            auto& c=control[i]; addAndMakeVisible(c);
            c.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            c.setTextBoxStyle(juce::Slider::TextBoxBelow,false,90,19);
            if(i>=6) link[i]=std::make_unique<Link>(p.apvts,global[i-6],c);
        }
        choose(2);
    }
    void resized() override
    {
        int w=getWidth()-28,h=getHeight();
        for(int i=0;i<3;i++) parts[i].setBounds(14+i*114,5,109,32);
        for(int i=0;i<4;i++)
        {
            presets[i].setBounds(14+w-95*(4-i),5,90,32);
            mask[i].setBounds(202+i*46,56,41,32);
        }
        operation.setBounds(14,56,176,32);
        insert.setBounds(395,56,92,32);
        editor.setBounds(14,102,w,h-468);
        apply.setBounds(w-86,h-356,100,30);
        revert.setBounds(w-194,h-356,100,30);
        for(int i=0;i<6;i++) control[i].setBounds(14+i*w/6,h-271,w/6,100);
        for(int i=0;i<5;i++) control[i+6].setBounds(14+i*w/5,h-111,w/5,100);
    }
    void paint(juce::Graphics& g) override
    {
        const auto& p=sd::ui::base();
        g.fillAll(p.bg);
        int w=getWidth()-28,h=getHeight();
        g.setColour(p.bright); g.setFont(sd::ui::mono(15,true));
        g.drawText("8   4   2   1    /    HEX MASK",497,56,w-485,32,juce::Justification::centred);
        g.drawText("CHIP WEAR   /   ALL PARTS",14,h-164,w,23,juce::Justification::centredLeft);
        g.setColour(valid?p.bright:juce::Colours::orange);
        const char* names[]={"MAIN","BASS","LEAD"};
        g.drawText(juce::String(names[part])+"   /   "+status,14,h-356,w-218,30,juce::Justification::centredLeft);
        const char* labels[]={"RAM LEVEL","MORPH","RATE","BIT MIX","PHASE","BIT ROT","DRIFT","BLEED","DAC ERROR","SAG","OVERCLOCK"};
        g.setColour(p.mid);
        for(int i=0;i<11;i++)
        {
            auto r=control[i].getBounds();
            g.drawText(labels[i],r.getX(),r.getY()-23,r.getWidth(),22,juce::Justification::centred);
        }
    }
};
