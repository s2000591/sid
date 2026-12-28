#pragma once
#include <algorithm>
#include <cmath>

namespace sd
{
// Optional parallel signal. No writes to SID memory or additional SID voices.
struct PlusSettings
{
    double sub=0, fm=0, index=0.35;
    int shape=0, ratio=2;
};

struct PlusVoice
{
    double phase=0, mod=0, subGain=0, fmGain=0, depth=0, env=0, colour=0;
    static constexpr double tau=6.283185307179586;
    static constexpr double ratios[]={0.5,1,2,3,3.5,5,7.01};

    void add(float* out,int n,double fs,double hz,double target,const PlusSettings& s,bool enable)
    {
        const double a=enable ? s.sub : 0, b=enable ? s.fm : 0;
        if(a==0 && b==0 && subGain<1.e-6 && fmGain<1.e-6)
        {
            env=target;
            subGain=fmGain=0;
            return;
        }
        const double slew=1-std::exp(-250/fs);
        const double step=hz/fs, ratio=ratios[std::clamp(s.ratio,0,6)];
        // Reduce the modulation index as the upper sidebands approach Nyquist.
        const double limit=std::max(0.0,(.43*fs/std::max(1.,hz)-1)/ratio-1);
        const double index=std::min(6*s.index*s.index,limit);
        const double envStep=(target-env)/n;
        for(int i=0;i<n;++i)
        {
            subGain+=(a-subGain)*slew;
            fmGain+=(b-fmGain)*slew;
            depth+=(index-depth)*slew;
            colour+=(s.shape-colour)*slew;
            env+=envStep;
            const double sine=std::sin(tau*phase);
            // Triangle shifted a quarter cycle to match the sine's zero crossing.
            const double triangle=phase<.25 ? 4*phase : phase<.75 ? 2-4*phase : 4*phase-4;
            const double sub=sine+colour*(triangle-sine);
            const double fm=std::sin(2*tau*phase+std::min(depth,limit)*std::sin(tau*mod));
            out[i]+=float(env*(.24*subGain*sub+.17*fmGain*fm));
            phase+=.5*step; phase-=std::floor(phase);
            mod+=step*ratio; mod-=std::floor(mod);
        }
        env=target;
    }
};
}
