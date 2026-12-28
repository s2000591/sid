#pragma once
#include <algorithm>
#include <cmath>
#include <array>

namespace sd
{
// Optional parallel signal. No writes to SID memory or additional SID voices.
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

struct SidXSettings
{
    double swarm=0, cross=0, ram=0, morph=0;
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
    double ramLevel=0, blend=0;
    std::array<double,64> table{};
    bool silent() const { return pwmLevel==0 && crossLevel==0 && ramLevel==0; }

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
             Neighbour src={},const WaveRam* bank=nullptr)
    {
        const double pwm=enable ? s.swarm:0, cross=enable ? s.cross:0;
        const double ram=enable && bank ? s.ram : 0.;
        if(pwm==0 && cross==0 && ram==0 && ramLevel<1.e-6
           && pwmLevel<1.e-6 && crossLevel<1.e-6)
        {
            env=target;
            pwmLevel=crossLevel=sourceEnv=ramLevel=0;
            return;
        }
        const double slew=1-std::exp(-250/fs);
        const bool reading=ram>0 || ramLevel>0;
        if(reading && bank)
        {
            // Centre each drawing independently. Smooth live edits once per sub-block.
            const double coeff=ramLevel==0 ? 1. : 1-std::exp(-250*n/fs);
            for(int base : {0,32})
            {
                double mean=0;
                for(int j=base;j<base+32;++j) mean+=bank->data[j]/32.;
                for(int j=base;j<base+32;++j)
                    table[j]+=coeff*((bank->data[j]-mean)/7.5-table[j]);
            }
            if(ramLevel==0) blend=s.morph;
        }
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
                ramLevel+=(ram-ramLevel)*slew;
                blend+=(s.morph-blend)*slew;
                const double pos=32*phase;
                const int j=int(pos), k=(j+1)&31;
                const double t=pos-j;
                const double a=table[j]+t*(table[k]-table[j]);
                const double b=table[j+32]+t*(table[k+32]-table[j+32]);
                out[i]+=float(.235*env*ramLevel*(a+blend*(b-a)));
            }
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
        if(!ram && ramLevel<1.e-6) ramLevel=0;
        if(!pwm && pwmLevel<1.e-6) pwmLevel=0;
        if(!cross && crossLevel<1.e-6) crossLevel=0;
    }
};
}
