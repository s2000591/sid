#pragma once
#include <algorithm>
#include <cmath>
#include "RamVoice.h"

namespace sd
{
// Optional parallel signal. No writes to SID memory or additional SID voices.
struct SidXSettings
{
    double swarm=0, cross=0, ram=0, morph=0;
    BitSettings bits;
};

// One tap per receiving voice. Phase is sampled before clocking the SID,
// velocity and waveform changes cannot feed a recursive modulation loop.
struct Neighbour
{
    double phase=0, hz=0, env=0, width=.5;
};

struct FilterReturn
{
    double memory=0, dc=0, gain=0, hz=550, z1=0, z2=0, activity=0;
    // Dedicated TPT band-pass inside a bounded, one-sample feedback path.
    // Excitation is measured at the dry input, so the loop cannot keep itself open.
    float process(float x,double target,double tune,double fs,double slew,double pole)
    {
        gain+=(target-gain)*slew;
        if(gain<1.e-7 && target==0) { *this={}; return x; }
        hz+=(tune-hz)*slew;
        dc+=pole*(x-dc);
        const double dry=x-dc;
        activity=std::max(std::abs(dry),activity*(1-slew*.15));
        const double k=.92, g=std::tan(3.14159265358979*std::min(.35,hz/fs));
        const double send=gain*std::min(1.,activity*24.);
        const double drive=dry+.21*send*std::tanh(3.9*memory);
        const double bp=(z1+g*(drive-z2))/(1+g*(g+k));
        const double lp=z2+g*bp;
        z1=2*bp-z1; z2=2*lp-z2;
        memory=bp;
        return x+float(.22*send*std::tanh(5*bp));
    }
};

struct SidXVoice
{
    double phase=0, env=0;
    static constexpr double tau=6.283185307179586;
    double pwmLevel=0, crossLevel=0, sourceEnv=0, width=.5;
    double left=.15, right=.72, drift=0;
    RamVoice wave;
    double leak=0;
    bool silent() const { return leak<1.e-7 && pwmLevel==0 && crossLevel==0 && wave.level==0; }

    static double edge(double t,double d)
    {
        if(t<d) { double a=t/d-1; return -a*a; }
        if(t>1-d) { double a=(t-1)/d+1; return a*a; }
        return 0;
    }
    static double pulse(double& ph,double step,double duty)
    {
        step=std::clamp(step,1.e-8,.4);
        duty=std::clamp(duty,std::max(.05,step),std::min(.95,1-step));
        double t=ph-duty;
        double v=(t<0 ? 1.:0.)-duty+.5*(edge(ph,step)-edge(t<0?t+1:t,step));
        ph+=step; if(ph>=1) ph-=1;
        return v;
    }
    void add(float* out,int n,double fs,double hz,double target,const SidXSettings& s,bool enable,
             Neighbour src={},const WaveRam* bank=nullptr,const ChipWear& wear={})
    {
        if(n<=0) return;
        const double pwm=enable ? s.swarm:0, cross=enable ? s.cross:0;
        const double ram=enable && bank ? s.ram : 0.;
        if((!enable || wear.bleed==0) && leak<1.e-7 && pwm==0 && cross==0 && ram==0 && wave.level<1.e-6
           && pwmLevel<1.e-6 && crossLevel<1.e-6)
        {
            env=target;
            pwmLevel=crossLevel=sourceEnv=wave.level=0;
            return;
        }
        const double slew=1-std::exp(-250/fs);
        const bool reading=ram>0 || wave.level>0;
        if(reading && bank) wave.prepare(*bank,s.bits,s.morph,n,fs);
        const double step=hz/fs;
        const double envStep=(target-env)/n;
        const double srcStep=(src.env-sourceEnv)/n;
        const double maxCross=std::clamp((.42*fs-hz)/std::max(1.,src.hz)-1.,0.,5.);
        const bool pwmActive=pwm>0 || pwmLevel>0, crossActive=cross>0 || crossLevel>0;
        for(int i=0;i<n;++i)
        {
            env+=envStep;
            if(reading)
            {
                out[i]+=float(env*wave.process(phase,step,fs,ram,s.morph,s.bits,wear,slew));
                if(s.bits.depth>0 || s.bits.rot>0)
                    wave.lane.advance(s.bits.program,s.bits.rate/fs);
            }
            leak+=slew*((enable?wear.bleed:0)-leak);
            if(leak>1.e-7)
                out[i]+=float(.085*env*leak*src.env*std::sin(tau*src.phase));
            if(!crossActive && leak>1.e-7) src.phase+=src.hz/fs;
            if(pwmActive)
            {
                pwmLevel+=(pwm-pwmLevel)*slew;
                width+=(src.width-width)*slew;
                const double amount=.015+.09*pwmLevel;
                const double wobble=amount*std::sin(tau*drift);
                drift+=.39/fs; if(drift>=1) drift-=1;
                const double detune=.001+.007*pwmLevel;
                double pair=pulse(left,step*(1-detune),width+wobble)
                          + pulse(right,step*(1+detune),width-wobble);
                out[i]+=float(.21*env*pwmLevel*pair);
            }
            if(crossActive)
            {
                crossLevel+=(cross-crossLevel)*slew;
                sourceEnv+=srcStep;
                const double amount=std::min(5*crossLevel,maxCross)*sourceEnv;
                const double carrier=tau*phase;
                const double y=std::sin(carrier+amount*std::sin(tau*src.phase))-std::sin(carrier);
                out[i]+=float(.145*env*crossLevel*y);
                src.phase+=src.hz/fs;
            }
            phase+=step; phase-=std::floor(phase);

        }
        env=target;
        sourceEnv=src.env;
        if(!ram && wave.level<1.e-6) wave.level=0;
        if(!pwm && pwmLevel<1.e-6) pwmLevel=0;
        if(!cross && crossLevel<1.e-6) crossLevel=0;
    }
};
}
