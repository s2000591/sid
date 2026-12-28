#pragma once
#include "Engine.h"
#include <stdexcept>

inline void testHost()
{
    auto require=[](bool ok){ if(!ok) throw std::runtime_error("host position / SID+ regression"); };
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
    // Analytic sub tap at half the carrier frequency.
    sd::PlusVoice osc;
    sd::PlusSettings cfg;
    cfg.sub=1;
    double half=0,base=0;
    for(int i=0;i<100;++i)
    {
        std::fill_n(l,480,0.f);
        osc.add(l,480,48000,200,1,cfg,true);
        if(i>10) for(int j=0;j<480;++j)
        {
            half+=l[j]*std::sin(sd::PlusVoice::tau*j/480);
            base+=l[j]*std::sin(sd::PlusVoice::tau*j/240);
        }
    }
    require(half>4000 && std::abs(base)<.1);
}
