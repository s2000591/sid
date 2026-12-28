// g++ -O3 -std=c++17 -ISource -Ilib/residfp tools/pattern.cpp lib/residfp/*.cpp lib/residfp/resample/*.cpp lib/residfp/residfp/*.cpp -o pattern
// 1 2 3 = stacked parts, 4 5 6 = bypass / Korg35 / OTA, 7 = extended arrangement.
// Writes float32 stereo, 48 kHz. All parts use the same pattern engine as the plug-in.
#include "TrioBank.h"
#include <cstdio>
#include <cstdlib>

int main(int argc,char** argv)
{
    const int take=argc==2 ? std::atoi(argv[1]):0;
    if(take<1 || take>7) return 1;
    auto t=sd::trioBank()[0];
    auto a=sd::Pattern::example();
    if(take<=3) a.chips=take;
    const bool solo=take>=4 && take<=6;
    if(solo)
    {
        a.chips=1;
        a.lp[0]={take-4,38,78,56};
        t.parts[1].wave=sd::wSaw;
        t.parts[1].filter=false;
        for(auto& page:a.data) for(auto& row:page) row[2]={};
    }
    sd::Engine e;
    e.prepare(48000);
    e.setGlobal(t.global);
    for(int i=0;i<3;++i) e.setInstr(i,t.parts[i]);
    e.setPattern(a);
    e.startPattern(0,0,true);
    const int cycles=take==7 ? 16 : solo ? 3 : 4;
    int total=int(std::round(cycles*64*48000.0*15/a.tempo));
    int section=-1;
    for(int at=0;at<total;)
    {
        int n=std::min(total-at,256);
        double cycle=at*a.tempo/(64.0*48000*15);
        if(solo)
        {
            a.lp[0].cutoff=int(49-27*std::cos(cycle*6.28318530718));
            e.setPattern(a);
        }
        if(take==7 && section!=int(cycle))
        {
            section=int(cycle);
            a=sd::Pattern::example();
            for(int p=0;p<2;++p) for(int r=0;r<32;++r)
            {
                auto& row=a.data[p][r];
                int beat=p*32+r;
                if(section==0 || section==8 || section==15) row[1]={128,0};
                if(section<2 || section==8 || section==15)
                    for(int i=6;i<9;++i) row[i]={128,0};
                if(section<3 || section==7 || section==15) row[2]={128,0};
                if(section<4 || section==9 || section==14)
                    for(int i=3;i<6;++i) row[i]={128,0};
                if(section>=5 && section<=12 && row[2].note>0 && row[2].note<128)
                {
                    if(section==8 || section==9) row[2].note-=12;
                    if(section>=10 && beat%16==12) row[2].fx=1;
                    if((section==6 || section==12) && r%4==0)
                        a.data[p][r+3][2]={row[2].note+12,0};
                }
                if(section==7 || section==11 || section==12)
                {
                    if(beat%8==3) row[6]={129,0};
                    if(beat>=60) row[7]={133,0};
                    if(beat%4==2) row[0].fx=3;
                }
                if(section==8 || section==9) row[0]={128,0};
                if(section==15 && beat>=48)
                    for(auto& c:row) c={128,0};
            }
            if(section<4 || section>=13) a.lp[0]={1,36+section%4*11,48,30};
            if(section==7 || section==11 || section==12) a.lp[2]={2,65,66,80};
            e.setPattern(a);
        }
        float l[256],r[256];
        e.process(l,r,n,120);
        for(int i=0;i<n;++i)
        {
            float gain=std::min(1.f,(total-at-i)/12000.f);
            float pair[]={gain*l[i],gain*r[i]};
            if(std::fwrite(pair,sizeof(float),2,stdout)!=2) return 2;
        }
        at+=n;
    }
}
