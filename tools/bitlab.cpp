// Build as tools/sidx.cpp. Takes 0..5 emit 48 kHz stereo float32 to stdout.
#include "TrioBank.h"
#include <cstdio>
#include <cstdlib>

int main(int argc,char** argv)
{
    if(argc!=2) return 1;
    const int take=std::atoi(argv[1]);
    if(take<0 || take>5) return 1;
    auto t=sd::trioBank()[0];
    auto& g=t.global;
    g.sidxOn=true;
    auto& lead=t.parts[2].sidx;
    lead.ram=.87;
    lead.morph=.23;
    lead.swarm=.38;
    auto& bits=lead.bits;
    bits.rate=take==2 ? 18 : 9;
    sd::BitProgram::parse(sd::BitProgram::presets[take==2 ? 1:0],bits.program);
    if(take==1 || take==2) bits.depth=.92;
    if(take==3) bits.bend=.88;
    if(take==4) g.wear={.75,.4,.76,.58,0};
    if(take==5)
    {
        g.wear={.38,.14,.29,.26,0};
        lead.swarm=.72;
        t.parts[0].sidx.ram=.35;
        auto& arp=t.parts[0].sidx.bits;
        sd::BitProgram::parse(sd::BitProgram::presets[3],arp.program);
        arp.rate=13.5;
        arp.depth=.44;
        g.sidxFeedback=.28;
    }
    sd::Pattern a;
    a.count=3; a.chips=3; a.length=64;
    const int roots[]={38,34,41,36,38,43,34,33,38,41,36,38};
    const int melody[]={69,72,76,77, 74,69,65,69, 72,77,81,79, 76,72,67,69,
                        74,77,81,84, 82,79,74,70, 72,74,77,81, 76,73,69,67,
                        65,69,74,76, 77,81,84,81, 79,76,72,67, 69,65,64,62};
    for(int r=0;r<192;r++)
    {
        auto& row=a.data[r/64][r%64];
        int b=r/16,n=roots[b],third=(n==38||n==43)?3:4;
        int arp[]={0,7,12,12+third,19,12,7,third};
        if(!(r%4) && (r>=32 || !(r%8))) row[2]={melody[r/4],r%16==12?2:0};
        if(r<32) continue;
        if(r%8==0 || r%8==3 || r%8==6) row[1]={n+(r%8==6?12:0),0};
        if(r%8==5) row[1]={128,0};
        if(r>=64 && r<176)
        {
            row[3]={n+12+arp[r%8],0};
            if(!(r%16)) row[4]={n+7,0};
            if(r%16==10) row[4]={128,0};
            if(!(r%4)) row[6]={129,0};
            if(r%8==4) row[7]={130,0};
            if(r%2==0) row[8]={r%8==6?132:131,0};
        }
        if(r==176) for(int j:{3,4,6,7,8}) row[j]={128,0};
    }
    sd::Engine e;
    e.prepare(48000);
    e.setPattern(a);
    for(int i=0;i<3;i++) e.setInstr(i,t.parts[i]);
    constexpr int frames=1024000;
    float l[256],r[256];
    for(int pos=0;pos<frames;pos+=256)
    {
        const double x=double(pos)/frames;
        if(take==4 || take==5) bits.rot=x*(take==4?1.:.64);
        if(take==5)
        {
            bits.bend=.16+.55*x;
            bits.depth=.18+.58*x;
            lead.morph=.2+.19*std::sin(x*12.56637);
            g.wear.clock=.5*std::max(0.,1.-std::abs(x-.8)*12.);
        }
        e.setInstr(2,t.parts[2]);
        e.setGlobal(g);
        e.syncHost(pos*135./2880000.,135,4,256);
        e.process(l,r,256,135);
        for(int i=0;i<256;i++)
        {
            float gain=std::min(1.f,(frames-pos-i)/12000.f);
            float pair[]={gain*l[i],gain*r[i]};
            if(std::fwrite(pair,sizeof(float),2,stdout)!=2) return 2;
        }
    }
}
