#pragma once
#include "SidX.h"
#include <stdexcept>
inline void testBits()
{
    using namespace sd;
    auto require=[](bool ok){ if(!ok) throw std::runtime_error("SID-X bit program regression"); };
    BitProgram p;
    for(auto preset:BitProgram::presets) require(BitProgram::parse(preset,p));
    require(BitProgram::parse("1a 42 C0",p));
    for(auto bad:{"1","ffff","cc","0Z","11 C2"}) require(!BitProgram::parse(bad,p));
    require(p.size==3 && p.code[0]==26);
    BitLane l;
    l.start(p);
    for(int cmd:{26,66,66,26}) { require(l.cmd==cmd); l.advance(p,1); }
    require(BitLane::map(9,4,1)==3 && BitLane::map(2,5,0)==4);
    for(int i=0;i<16;i++) for(int a=0;a<16;a++) for(int op=0;op<12;op++)
    {
        int val=BitLane::map(i,op,a);
        require(val>=0 && val<16);
        require(BitLane::map(i,1,a)==(i^a));
    }
    for(int fs:{44100,48000,96000})
    {
        WaveRam w;
        const auto copy=w.data;
        ChipWear wear{1,1,1,1,1};
        SidXSettings s{.2,.3,1,.6};
        s.bits={400,1,1,1,p};
        SidXVoice voice;
        Supply supply;
        for(int i=0;i<fs;i+=32)
        {
            float buf[32]{};
            voice.add(buf,32,fs,220,1,s,true,{0,110,.7,.5},&w,wear);
            for(float x:buf) require(std::isfinite(x) && std::abs(supply.process(x,wear,true,.004))<2);
        }
        require(w.data==copy && voice.wave.lane.tick>=399 && voice.wave.lane.tick<=400);
    }
}
