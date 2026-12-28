// Stream a deterministic stereo fixture per configuration for before/after comparison.
// Link the same reSIDfp objects and use the same compiler flags for both revisions.
#include "Engine.h"
#include <cstdio>
#include <cmath>

int main()
{
    for (int rate : {44100, 48000, 96000})
    for (int block : {1, 31, 32, 257, 1024})
    for (int mode = 0; mode < 6; ++mode)
    {
        sd::Engine e;
        e.prepare(rate);
        sd::Global g;
        g.model=mode%2;
        g.mode=mode==0 ? sd::mPoly : mode==2 ? sd::mSplit : sd::mArp;
        g.chips=mode==0 ? 4 : 1;
        g.stereo=mode==1 || mode==2;
        g.width=.71;
        g.sidxOn=true;
        g.sidxFeedback=.48;
        g.wear={.2,.3,.1,.4,.05};
        e.setGlobal(g);
        for(int i=0;i<3;i++)
        {
            sd::Instr v;
            v.sidx={.43,.57,.53,.27};
            auto& bits=v.sidx.bits;
            bits.rate=147; bits.depth=.62; bits.rot=.23; bits.bend=.36;
            if(!sd::BitProgram::parse(sd::BitProgram::presets[i],bits.program)) return 1;
            e.setInstr(i,v);
        }
        auto song=sd::Pattern::example();
        song.chips=std::max(1,mode-2);
        song.lp[0]={2,67,48,31};
        if(mode>=3) { e.setPattern(song); e.startPattern(0,0,true); }
        else for(int i=0;i<12;i++) e.noteOn(1+i%3,48+i,.85f);
        float l[1024],r[1024];
        double energy=0;
        for(int stage=0;stage<4;stage++)
        {
            if(stage==1) { g.sidxOn=false; e.setGlobal(g); song.lp[0].mode=0; e.setPattern(song); }
            if(stage==2) { g.sidxOn=true; e.setGlobal(g); }
            if(stage==3) e.allNotesOff(true);
            for (int left=rate/20;left>0;)
            {
                const int n=std::min(block,left);
                e.process(l,r,n,127.);
                for(int i=0;i<n;++i) energy+=double(l[i])*l[i]+double(r[i])*r[i];
                if(std::fwrite(l,sizeof(float),n,stdout)!=size_t(n) ||
                   std::fwrite(r,sizeof(float),n,stdout)!=size_t(n)) return 2;
                left-=n;
            }
        }
        if(!std::isfinite(energy) || energy<.0001) return 3;
    }
}
