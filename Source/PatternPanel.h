#pragma once
#include "PluginProcessor.h"
#include "ui/Theme.h"
#include <deque>
#include <sstream>

// Editing is confined to the message thread. Publish one snapshot per operation.
class PatternPanel final : public juce::Component
{
    using Song=sd::Pattern;
    using Str=juce::String;
    SidProcessor& proc;
    Song song;
    std::deque<Song> undo, redo;
    unsigned revision;
    int page=0, row=0, col=0, top=0, anchorR=0, anchorC=0;
    int octave=3, step=1, play=-1, filter=0;
    bool fx=false, follow=false, dragging=false;
    int lastClock=-1, lastTempo=-1, lastLines=-1;
    bool synced() const { return proc.apvts.getRawParameterValue("hostsync")->load()>.5f; }
    int lines() const { return juce::roundToInt(proc.apvts.getRawParameterValue("hostlpb")->load()); }
    void clockControl(int index,int d)
    {
        if(index>1) return;
        auto* param=proc.apvts.getParameter(index==0 ? "hostsync":"hostlpb");
        float value=index==0 ? float(!synced()):float(std::clamp(lines()+d,1,32));
        param->beginChangeGesture();
        param->setValueNotifyingHost(param->convertTo0to1(value));
        param->endChangeGesture();
        repaint();
    }
    static constexpr int gridY=150, gutter=38, line=19;
    int lanes() const { return song.chips*3; }
    int cw() const { return (getWidth()-gutter)/lanes(); }
    int visibleRows() const { return std::max(1,(getHeight()-gridY-85)/line); }
    int firstR() const { return std::min(row,anchorR); }
    int firstC() const { return std::min(col,anchorC); }
    int lastR() const { return std::max(row,anchorR); }
    int lastC() const { return std::max(col,anchorC); }
    void moveTo(int r,int c,bool mark=false)
    {
        row=std::clamp(r,0,song.length-1);
        col=std::clamp(c,0,lanes()-1);
        if(!mark) { anchorR=row; anchorC=col; }
        top=std::clamp(top,std::max(0,row-visibleRows()+1),row);
        top=std::min(top,std::max(0,song.length-visibleRows()));
        repaint();
    }
    void save()
    {
        proc.setPattern(song);
        revision=proc.songRevision.load();
        page=std::min(page,song.count-1);
        moveTo(row,col);
    }
    void remember()
    {
        if(undo.size()>=48) undo.pop_front();
        undo.push_back(song); redo.clear();
    }
    void history(bool forward)
    {
        auto& src=forward ? redo : undo;
        if(src.empty()) return;
        (forward ? undo : redo).push_back(song);
        song=src.back(); src.pop_back(); save();
    }
    void copy()
    {
        std::ostringstream s;
        s<<"SID7 "<<lastR()-firstR()+1<<" "<<lastC()-firstC()+1<<"\n";
        for(int r=firstR();r<=lastR();++r)
        {
            for(int c=firstC();c<=lastC();++c)
            {
                auto a=song.data[page][r][c];
                s<<a.note<<" "<<a.fx<<" ";
            }
            s<<"\n";
        }
        juce::SystemClipboard::copyTextToClipboard(Str(s.str()));
    }
    void paste()
    {
        std::istringstream s(juce::SystemClipboard::getTextFromClipboard().toStdString());
        int h,w; std::string id;
        if(!(s>>id>>h>>w) || id!="SID7" || h<1 || h>64 || w<1 || w>9) return;
        auto p=song.data[page];
        for(int r=0;r<h;++r) for(int c=0;c<w;++c)
        {
            int k,e;
            if(!(s>>k>>e) || k<0 || k>133 || e<0 || e>6) return;
            if(row+r<song.length && col+c<lanes()) p[row+r][col+c]={k,e};
        }
        remember(); song.data[page]=p; save();
    }
    void erase()
    {
        remember();
        for(int r=firstR();r<=lastR();++r) for(int c=firstC();c<=lastC();++c)
            song.data[page][r][c]={};
        save();
    }
    void transport(int n)
    {
        proc.songPreview=0;
        proc.songCommand=n==0 ? 257 : n==1 ? page*64+1 : n==2 ? page*64+row+1 : -1;
    }
    static Str name(int n)
    {
        static const char* names[]={"C-","C#","D-","D#","E-","F-","F#","G-","G#","A-","A#","B-"};
        static const char* drum[]={"OFF","KIK","SNR","HAT","OPN","TOM"};
        if(!n) return "...";
        if(n>=128) return drum[n-128];
        return Str(names[n%12])+Str(n/12-1);
    }
    static Str num(int n) { return Str(n).paddedLeft('0',2); }
    void adjust(int band,int i,int d)
    {
        if(!band && i<4) { transport(i); return; }
        if(!band && i==4) follow=!follow;
        else if(band==1 && i==0) page=(page+song.count+d)%song.count;
        else if(band==1 && i==4) octave=std::clamp(octave+d,0,7);
        else if(band==1 && i==5) step=std::clamp(step+d,0,16);
        else if(band==1 && i==6) fx=!fx;
        else if(band==2 && !i) filter=(filter+3+d)%3;
        else
        {
            remember();
            auto& f=song.lp[filter];
            if(!band && i==5) song.chips=(song.chips+2+d)%3+1;
            if(!band && i==6) { song=Song::example(); page=0; row=col=0; }
            if(band==1)
            {
                if(i==1) song.count=(song.count+3+d)%4+1;
                if(i==2) song.length=std::clamp(song.length+d,1,64);
                if(i==3 && !synced()) song.tempo=song.tempo==0 ? (d>0 ? 120:0) :
                    song.tempo+d<40 ? 0 : std::min(240,song.tempo+d);
            }
            if(band==2)
            {
                if(i==1) f.mode=(f.mode+3+d)%3;
                if(i==2) f.cutoff=std::clamp(f.cutoff+d,0,100);
                if(i==3) f.resonance=std::clamp(f.resonance+d,0,100);
                if(i==4) f.drive=std::clamp(f.drive+d,0,100);
            }
            save();
        }
        moveTo(row,col);
    }
public:
    explicit PatternPanel(SidProcessor& p):proc(p),song(p.getPattern()),revision(p.songRevision.load())
    {
        setWantsKeyboardFocus(true);
        setMouseClickGrabsKeyboardFocus(true);
    }
    void poll()
    {
        if(revision!=proc.songRevision.load())
        {
            revision=proc.songRevision.load(); song=proc.getPattern();
            undo.clear(); redo.clear(); page=0; moveTo(0,0);
        }
        int next=proc.songCursor.load();
        int clock=proc.clockState.load(), tempo=proc.clockBpm.load(), lpb=lines();
        if(clock!=lastClock || tempo!=lastTempo || lpb!=lastLines)
        { lastClock=clock; lastTempo=tempo; lastLines=lpb; repaint(); }
        if(next==play) return;
        play=next;
        if(follow && play>=0 && play/64<song.count) { page=play/64; moveTo(play%64,col); }
        repaint();
    }
    void mouseDown(const juce::MouseEvent& e) override
    {
        grabKeyboardFocus();
        dragging=false;
        if(e.y>=90 && e.y<120) clockControl(e.x*4/getWidth(),e.mods.isRightButtonDown() ? -1:1);
        else if(e.y<90)
        {
            int band=e.y/30;
            adjust(band,e.x*(band==2 ? 5:7)/getWidth(),e.mods.isRightButtonDown() ? -1:1);
        }
        else if(e.y>=gridY && e.y<gridY+visibleRows()*line && e.x>=gutter)
        {
            dragging=true;
            fx=(e.x-gutter)%cw()>=cw()*7/10;
            moveTo(top+(e.y-gridY)/line,(e.x-gutter)/cw(),e.mods.isShiftDown());
        }
    }
    void mouseDrag(const juce::MouseEvent& e) override
    {
        if(dragging) moveTo(top+(e.y-gridY)/line,(e.x-gutter)/cw(),true);
    }
    void mouseWheelMove(const juce::MouseEvent& e,const juce::MouseWheelDetails& w) override
    {
        int d=w.deltaY>0 ? 1:-1;
        if(e.y>=90 && e.y<120)
        {
            if(e.x*4/getWidth()==1) clockControl(1,d);
        }
        else if(e.y<90)
        {
            int b=e.y/30, i=e.x*(b==2 ? 5:7)/getWidth();
            if(b || i==5) adjust(b,i,d);
        }
        else moveTo(row-3*d,col,e.mods.isShiftDown());
    }
    bool keyPressed(const juce::KeyPress& key) override
    {
        using K=juce::KeyPress;
        int k=key.getKeyCode();
        auto m=key.getModifiers();
        bool shift=m.isShiftDown();
        if(m.isCtrlDown() || m.isCommandDown())
        {
            if(k=='C') copy();
            else if(k=='X') { copy(); erase(); }
            else if(k=='V') paste();
            else if(k=='Z'||k=='Y') history(shift || k=='Y');
            else if(k=='A') { moveTo(0,0); moveTo(song.length-1,lanes()-1,true); }
            else return false;
            return true;
        }
        if(k==K::F2Key) return true;
        if(k==K::F5Key || k==K::F6Key || k==K::F7Key || k==K::F8Key)
        { transport(k==K::F5Key ? 0:k==K::F6Key ? 1:k==K::F7Key ? 2:3); return true; }
        if(k==K::spaceKey) { transport(play<0 ? 2:3); return true; }
        if(shift) follow=false;
        if(k==K::escapeKey) { moveTo(row,col); return true; }
        if(k==K::upKey || k==K::downKey || k==K::pageUpKey || k==K::pageDownKey || k==K::homeKey || k==K::endKey)
        {
            moveTo(k==K::homeKey ? 0:k==K::endKey ? song.length-1:
                   row+(k==K::upKey ? -1:k==K::downKey ? 1:k==K::pageUpKey ? -16:16),col,shift);
            return true;
        }
        if(k==K::leftKey || k==K::rightKey || k==K::tabKey)
        { moveTo(row,col+(k==K::leftKey || (k==K::tabKey && shift) ? -1:1),shift && k!=K::tabKey); return true; }
        if(k==K::returnKey) { fx=!fx; repaint(); return true; }

        if(k==K::numberPadDivide || k==K::numberPadMultiply || k=='/' || k=='*')
        { adjust(1,4,k==K::numberPadDivide || k=='/' ? -1:1); return true; }
        if(k==K::numberPadAdd || k==K::numberPadSubtract)
        { adjust(1,0,k==K::numberPadAdd ? 1:-1); return true; }
        if(k==K::backspaceKey || (k==K::deleteKey && (anchorR!=row || anchorC!=col)))
        { erase(); return true; }
        if(k==K::insertKey || k==K::deleteKey)
        {
            remember(); auto& p=song.data[page];
            if(k==K::insertKey)
            {
                for(int r=song.length-1;r>row;--r) p[r][col]=p[r-1][col];
                p[row][col]={};
            }
            else
            {
                for(int r=row;r+1<song.length;++r) p[r][col]=p[r+1][col];
                p[song.length-1][col]={};
            }
            save(); return true;
        }
        int value=-1;
        if(k=='.' || key.getTextCharacter()=='.') value=0;
        else if(fx) value=Str(".GVRDFU").indexOfChar(juce::juce_wchar(k));
        else if(k=='1' || k=='-') value=128;
        else if(k>=K::numberPad1 && k<=K::numberPad5) value=129+k-K::numberPad1;
        else
        {
            int i=Str("ZSXDCVGBHNJM").indexOfChar(juce::juce_wchar(k));
            int j=Str("Q2W3ER5T6Y7UI9O0P").indexOfChar(juce::juce_wchar(k));
            if(i>=0 || j>=0) value=std::min(127,12*(octave+1)+(i>=0?i:12+j));
        }
        if(value<0) return false;
        follow=false;
        remember();
        auto& a=song.data[page][row][col];
        if(fx) a.fx=value;
        else { a.note=value; if(value && value!=128) proc.songPreview=256*col+value; }
        save(); moveTo((row+step)%song.length,col); return true;
    }
    void paint(juce::Graphics& g) override
    {
        const auto& p=sd::ui::base();
        const int width=getWidth();
        g.fillAll(p.bg);
        g.setFont(sd::ui::mono(13,true));
        auto bar=[&](int y, std::initializer_list<Str> labels, int active)
        {
            int i=0, n=int(labels.size());
            for(auto label:labels)
            {
                auto box=juce::Rectangle<int>(i*width/n,y,width/n-3,26);
                g.setColour(i==active ? p.bright:p.mid.withAlpha(.18f));
                g.fillRoundedRectangle(box.toFloat(),3);
                g.setColour(i==active ? p.bg:p.bright);
                g.drawText(label,box,juce::Justification::centred);
                ++i;
            }
        };
        bar(0,{"F5 SONG","F6 LOOP","F7 HERE","F8 STOP",follow?"FOLLOW ON":"FOLLOW OFF",Str(song.chips)+" SID","DEMO"},follow?4:5);
        bar(30,{"PAT "+num(page+1),"CHAIN "+Str(song.count),"ROWS "+Str(song.length),
                synced() ? Str("HOST RATE") : song.tempo ? Str(song.tempo)+" BPM":Str("HOST BPM"),"OCT "+Str(octave),"STEP "+Str(step),fx?"FX":"NOTE"},6);
        auto f=song.lp[filter];
        bar(60,{"FILTER SID "+Str(filter+1),f.mode==0?"LPF OFF":f.mode==1?"MS-20 KORG35":"MS-20 OTA",
                "CUT "+Str(int(60*std::exp2(f.cutoff*.08)))+" Hz","RES "+Str(f.resonance),"DRIVE "+Str(f.drive)},f.mode ? 1:-1);
        const char* status[]={"LOCAL","NO HOST","ARMED","MUTED","PPQ LOCK","TEMPO ONLY"};
        bar(90,{synced()?"HOST SYNC ON":"HOST SYNC OFF","LPB  "+Str(lines()),
            status[proc.clockState.load()],Str(.1*proc.clockBpm.load(),1)+" HOST BPM"},synced()?0:-1);
        auto cell=[&](int c,int y) { return juce::Rectangle<int>(gutter+c*cw(),y,cw()-2,line); };
        const char* labels[]={"MAIN","BASS","LEAD"};
        for(int c=0;c<lanes();++c)
        {
            g.setColour(c/3==filter ? p.bright:p.mid);
            g.drawText(Str(c/3+1)+" "+labels[c%3],cell(c,126),juce::Justification::centred);
        }
        for(int r=top;r<std::min(song.length,top+visibleRows());++r)
        {
            int y=gridY+line*(r-top);
            bool playing=play==page*64+r;
            g.setColour(playing ? p.bright:p.mid);
            g.drawText(playing ? ">"+num(r):num(r),0,y,gutter-4,line,juce::Justification::centredRight);
            for(int c=0;c<lanes();++c)
            {
                auto box=cell(c,y);
                bool cursor=r==row && c==col;
                bool selected=r>=firstR() && r<=lastR() && c>=firstC() && c<=lastC();
                g.setColour(cursor ? p.bright:p.mid.withAlpha(selected?.53f:playing?.38f:r%(synced()?lines():4)==0?.19f:c/3==1?.09f:.035f));
                g.fillRect(box);
                auto a=song.data[page][r][c];
                auto note=box.removeFromLeft(cw()*7/10);
                g.setColour(cursor ? p.bg:a.note ? p.bright:p.mid);
                g.drawText(name(a.note),note,juce::Justification::centred);
                g.setColour(cursor ? p.bg:a.fx ? p.bright:p.mid);
                g.drawText(Str(".GVRDFU").substring(a.fx,a.fx+1),box,juce::Justification::centred);
                if(cursor) { auto field=fx?box:note; g.fillRect(field.removeFromBottom(2)); }
            }
        }
        int y=getHeight()-78;
        g.setColour(p.bright);
        g.drawText(play<0 ? Str("STOPPED"):"PLAY  "+num(play/64+1)+" / "+num(play%64),
                   0,y,150,18,juce::Justification::centredLeft);
        g.drawText("Z S X ... / Q 2 W ...    1 OFF    PAD 1-5 DRUMS    / * OCTAVE",150,y,width-150,18,juce::Justification::centredRight);
        g.setColour(p.mid);
        g.drawText("ENTER NOTE/FX     G Glide   V Vibrato   R Retrig   D Drop   F Fade   U Rise",0,y+20,width,18,juce::Justification::centredLeft);
        g.drawText("SHIFT + ARROWS Select    CTRL X/C/V/Z/Y    INS/DEL Shift    . Clear field",0,y+40,width,18,juce::Justification::centredLeft);
        g.drawText("Click / right-click or scroll to adjust    DEMO replaces song (Ctrl+Z to undo)",0,y+60,width,18,juce::Justification::centredLeft);
    }
};
