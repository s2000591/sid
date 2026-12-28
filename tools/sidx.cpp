// g++ -O3 -std=c++17 -ISource -Ilib/residfp tools/sidx.cpp lib/residfp/*.cpp lib/residfp/resample/*.cpp lib/residfp/residfp/*.cpp -o sidx
// ./sidx 0..7 > take.raw (48 kHz stereo float32)
#include "TrioBank.h"
#include <cstdio>
#include <cstdlib>

int main(int argc,char** argv)
{
    if(argc!=2) return 1;
    int take=std::atoi(argv[1]);
    if(take<0 || take>7) return 1;
    auto t=sd::trioBank()[0];
    sd::Pattern a;
    a.count=4;
    const int root[]={40,36,43,38,40,45,36,35};
    const int melody[]={71,74,78,79, 76,74,71,67, 69,71,74,76, 78,76,74,69,
                        67,71,76,83, 81,79,76,72, 71,67,64,67, 66,71,75,78};
    for(int r=0;r<128;++r)
    {
        auto& row=a.data[r/32][r%32];
        int b=r/16, n=root[b], third=(b==0||b==4||b==5)?3:4;
        const int notes[]={0,7,12,12+third,19,12,7,third};
        if(r%8==0 || r%8==3 || r%8==6) row[1]={n+(r%8==6?12:0),0};
        if(r%8==5) row[1]={128,0};
        if(r%4==0) row[2]={melody[r/4],r%16==12?sd::Beat::vibrato:0};
        if(r>=32 && r<112) row[0]={n+12+notes[r%8],0};
        else if(r%16==0) row[0]={128,0};
    }
    t.global.sidxOn=take!=0;
    // Lasi RAM comparison: hold notes over a four-second morph.
    if(take>=5)
    {
        const int tune[]={64,71,74,67,69,76};
        a.count=3;
        for(int i=0;i<96;i++)
        {
            auto& row=a.data[i/32][i%32];
            row[0]={}; row[1]={}; row[2]={};
            if(i%16==0) row[2]={tune[i/16],0};
            if(i>=32 && i%8==0) row[1]={i<64?40:45,0};
            if(i>=64 && i%2==0) row[0]={57+((i/2)%3==0?0:(i/2)%3==1?7:12),0};
        }
        t.parts[2].sidx.ram=.96;
    }
    if(take==1 || take==4)
    {
        t.parts[0].sidx.swarm=.48;
        t.parts[1].sidx.swarm=.21;
        t.parts[2].sidx.swarm=.74;
    }
    if(take==2 || take==4)
    {
        t.parts[2].sidx.cross=.83;
        t.parts[0].sidx.cross=.54;
    }
    if(take==3 || take==4) t.global.sidxFeedback=.78;
    sd::Engine e;
    e.prepare(48000);
    e.setPattern(a);
    for(int i=0;i<3;++i) e.setInstr(i,t.parts[i]);
    const int frames=(take>=5?12:24)*48000;
    float l[256],r[256];
    for(int pos=0;pos<frames;pos+=256)
    {
        int n=std::min(frames-pos,256);
        t.global.sidxTune=.51-.28*std::cos(pos*6.28318530718/(8*48000));
        if(take>=5)
        {
            t.parts[2].sidx.morph=take==5 ? 0. : take==6 ? 1. :
                .5-.5*std::cos(pos*6.28318530718/(4*48000));
            e.setInstr(2,t.parts[2]);
        }
        e.setGlobal(t.global);
        e.syncHost(pos/24000.,120,4,n);
        e.process(l,r,n,120);
        for(int i=0;i<n;++i)
        {
            float gain=std::min(1.f,(frames-pos-i)/9600.f);
            float pair[]={gain*l[i],gain*r[i]};
            if(std::fwrite(pair,sizeof(float),2,stdout)!=2) return 2;
        }
    }
}
