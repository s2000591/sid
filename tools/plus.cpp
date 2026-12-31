// g++ -O3 -std=c++17 -ISource -Ilib/residfp tools/plus.cpp lib/residfp/*.cpp lib/residfp/resample/*.cpp lib/residfp/residfp/*.cpp -o plus
// ./plus 0..3 > take.raw (48 kHz stereo float32)
#include "TrioBank.h"
#include <cstdio>
#include <cstdlib>

int main(int argc,char** argv)
{
    if(argc!=2) return 1;
    int take=std::atoi(argv[1]);
    if(take<0 || take>3) return 1;
    auto t=sd::trioBank()[0];
    auto a=sd::Pattern::example();
    a.chips=1;
    // Original 8-bar loop, bass and lead answer each other.
    const int root[]={45,41,38,43,45,48,41,40};
    const int line[]={76,79,81,84,81,76,72,74, 77,81,76,74,71,74,79,83,
                      81,79,76,72,76,79,83,84, 81,76,77,72,71,68,71,76};
    for(int r=0;r<64;++r)
    {
        auto& row=a.data[r/32][r%32];
        row={};
        int b=r/8, n=root[b], third=(b==0||b==2||b==4)?3:4;
        const int notes[]={0,7,12,12+third,19,12+third,12,7};
        if(r%8==0 || r%8==3 || r%8==6) row[1]={n+(r%8==6?12:0),0};
        if(r%8==5) row[1]={128,0};
        if(r%2==0) row[2]={line[r/2],r%8==6?sd::Beat::vibrato:0};
        if(r>=32) row[0]={n+12+notes[r%8],0};
        else if(r==0) row[0]={128,0};
    }
    t.global.plusOn=take!=0;
    if(take&1) t.parts[1].plus={.78,0,.35,1,2};
    if(take&2)
    {
        t.parts[2].plus={0,.57,.72,0,4};
        t.parts[0].plus={0,.22,.35,0,2};
    }
    sd::Engine e;
    e.prepare(48000);
    e.setGlobal(t.global); e.setPattern(a);
    for(int i=0;i<3;++i) e.setInstr(i,t.parts[i]);
    const int frames=24*48000;
    float l[256],r[256];
    for(int pos=0;pos<frames;pos+=256)
    {
        int n=std::min(frames-pos,256);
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
