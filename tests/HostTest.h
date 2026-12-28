#pragma once
#include "Engine.h"
#include <stdexcept>

inline void testHost()
{
    auto require=[](bool ok){ if(!ok) throw std::runtime_error("host position / SID-X regression"); };
    sd::Engine e;
    float l[1024],r[1024];
    auto song=sd::Pattern::example();
    song.tempo=82; // deliberately disagrees with host
    for(int rate:{44100,48000,96000})
    {
        e.prepare(rate);
        e.setPattern(song);
        for(int lpb:{3,4,8,12,16,32})
        {
            double q=0;
            for(int i=0;i<80;++i)
            {
                if(i==32) q=8.125;
                if(i==62) q=.75;
                int n=(i*383)%1024+1;
                double bpm=i<45 ? 137:85;
                e.syncHost(q,bpm,lpb,n);
                e.process(l,r,n,bpm);
                int at=int(std::floor((q+(n-1)*bpm/(60*rate))*lpb+1.e-9))%64;
                require(e.patternPosition()==at%32+64*(at/32));
                q+=n*bpm/(60*rate);
            }
        }
        e.stopPattern();
        song.data[0][0][2]={66,0};
        song.data[0][1][2]={0,0};
        e.setPattern(song);
        e.syncHost(.27,120,4,512);
        e.process(l,r,512,120);
        require(e.voiceGate(2) && e.lastNote(2)==66);
        e.stopPattern();
    }
    sd::FilterReturn loop;
    double tail=0;
    for(int i=0;i<48000;++i)
    {
        const float y=loop.process(i<2400 ? float(.3*std::sin(.1*i)):0.f,1,870,48000,.004,.004);
        require(std::isfinite(y) && std::abs(y)<1);
        if(i>47000) tail+=y*y;
    }
    require(tail<1.e-8);
    sd::SidXVoice x;
    sd::SidXSettings cfg {0,1};
    std::fill_n(l,1024,0.f);
    x.add(l,1024,48000,440,1,cfg,true,{0,110,0,.5});
    for(float sample:l) require(sample==0);
    x.add(l,1024,48000,440,1,cfg,true,{0,110,1,.5});
    require(*std::max_element(l,l+1024)>.01f);
}
