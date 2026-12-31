#pragma once
#include "Engine.h"
#include <stdexcept>
inline void testPattern()
{
    auto require=[](bool pass) { if(!pass) throw std::runtime_error("SID pattern regression"); };
    auto a=sd::Pattern::example();
    auto s=a.encode();
    require(sd::Pattern::decode(s).encode()==s);
    require(sd::Pattern::decode(s.substr(1)).chips==1);
    s[2]='Z';
    require(sd::Pattern::decode(s).chips==1);
    sd::Engine e;
    e.prepare(48000);
    float l[257],r[257];
    auto render=[&](int count)
    {
        while(count>0)
        {
            int n=std::min(count,257);
            e.process(l,r,n,120);
            for(int i=0;i<n;++i) require(std::isfinite(l[i]) && std::isfinite(r[i]));
            count-=n;
        }
    };
    for(int nc=1;nc<=3;++nc)
    {
        a={}; a.chips=nc; a.count=2; a.length=4;
        for(int i=0;i<nc*3;++i)
        {
            a.data[0][3][i]={42+i,0};
            a.data[1][0][i]={128,0};
        }
        e.setPattern(a); e.startPattern(0,3,true); render(6000);
        require(e.activeChips()==nc && e.patternPosition()==3);
        for(int i=0;i<nc*3;++i) require(e.voiceGate(i) && e.lastNote(i)==42+i);
        render(1); require(e.patternPosition()==64);
        for(int i=0;i<nc*3;++i) require(!e.voiceGate(i));
        e.stopPattern(); require(e.patternPosition()==-1 && e.activeChips()==1);
    }
    a=sd::Pattern::example(); a.lp[2].mode=2;
    e.setPattern(a); e.startPattern(1,31,false); render(6000);
    require(e.patternPosition()==64);
    e.allNotesOff(); e.previewCell(8,64); render(14000); require(e.activeChips()==1);
}
