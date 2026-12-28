#pragma once
#include "BitLane.h"

namespace sd
{
struct WaveRam
{
    // One mirrored triangle and one brighter, folded cycle.
    static constexpr int factory(int i)
    {
        constexpr int folded[]={8,12,15,15,10,5,4,8,14,15,13,7,5,6,9,10};
        if(i<32) return i<16 ? i : 31-i;
        return i<48 ? folded[i-32] : 15-folded[i-48];
    }
    std::array<int,64> data{};
    WaveRam() { for(int i=0;i<64;i++) data[i]=factory(i); }
};

struct RamVoice
{
    double level=0, blend=0, bend=0, phaseOffset=0, wander=0;
    std::array<double,64> table{};
    BitLane lane;
    void prepare(const WaveRam& bank,const BitSettings& cfg,double morph,int n,double fs)
    {
        if(level==0 || lane.previousSize!=cfg.program.size) lane.start(cfg.program);
        if(cfg.program.size && cfg.program.code[lane.pc]<192)
            lane.cmd=cfg.program.code[lane.pc];
        const double coeff=level==0 ? 1. : 1-std::exp(-250*n/fs);
        if(level==0) blend=morph;
        const int op=lane.cmd>>4, arg=lane.cmd&15;
        for(int base : {0,32})
        {
            double raw[32],mean=0;
            for(int i=0;i<32;i++)
            {
                const int val=bank.data[base+i];
                const int src=bank.data[base+BitLane::address(i,op,arg)];
                const int mix=BitLane::map(src,op,arg);
                const int mask=lane.decay(i+base,cfg.rot);
                raw[i]=(val^mask)+cfg.depth*((mix^mask)-(val^mask));
                mean+=raw[i]/32.;
            }
            for(int i=0;i<32;i++)
                table[base+i]+=coeff*((raw[i]-mean)/7.5-table[base+i]);
        }
    }
    double process(double phase,double step,double fs,double target,double morph,
                   const BitSettings& cfg,const ChipWear& wear,double slew)
    {
        level+=(target-level)*slew;
        blend+=(morph-blend)*slew;
        bend+=(cfg.bend-bend)*slew;
        const double p=phase+phaseOffset;
        double q=p-std::floor(p);
        if(bend>0)
        {
            const double pivot=.5-.42*bend;
            q=q<pivot ? .5*q/pivot : .5+.5*(q-pivot)/(1-pivot);
        }
        const double pos=32*q;
        const int j=int(pos)&31,k=(j+1)&31;
        const double t=pos-std::floor(pos);
        const double a=table[j]+t*(table[k]-table[j]);
        const double b=table[j+32]+t*(table[k+32]-table[j+32]);
        wander+=.31/fs; if(wander>=1) wander-=1;
        phaseOffset+=step*(wear.clock+.009*wear.drift*std::sin(6.28318530718*wander));
        phaseOffset-=std::floor(phaseOffset);
        return .235*level*(a+blend*(b-a));
    }
};
}
