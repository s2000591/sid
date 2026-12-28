#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>

namespace sd
{
struct BitProgram
{
    std::array<unsigned char,64> code{};
    int size=0;
    static constexpr const char* presets[]={
        "00 11 13 12 16 17 15 14 18 14 15 17 16 12 13 11",
        "00 41 42 43 50 51 52 53 60 62 64 66 68 6A 6C 6E",
        "00 7F 7E 7C 78 71 72 74 78 7C 7E 7F 00 20 24 28",
        "00 81 82 84 88 8F 91 93 97 9F A1 A3 A7 AF B0 C2"};
    static bool parse(const std::string& text,BitProgram& dst)
    {
        BitProgram tmp;
        int n=0,v=0;
        auto finish=[&] {
            if(!n) return true;
            if(n!=2 || tmp.size==64) return false;
            tmp.code[tmp.size++]=static_cast<unsigned char>(v);
            n=v=0;
            return true;
        };
        for(unsigned char c:text)
        {
            if(c==' '||c=='\n'||c=='\t'||c=='\r') { if(!finish()) return false; continue; }
            if(c>='a'&&c<='f') c-=32;
            int digit=c>='0'&&c<='9'?c-'0':c>='A'&&c<='F'?c-'A'+10:-1;
            if(digit<0 || ++n>2) return false;
            v=v*16+digit;
        }
        if(!finish()) return false;
        for(int i=0;i<tmp.size;i++)
            if(tmp.code[i]>=192 && (tmp.code[i]&63)>=tmp.size) return false;
        dst=tmp;
        return true;
    }
};

struct BitSettings
{
    double rate=8, depth=0, bend=0, rot=0;
    BitProgram program;
};
struct ChipWear { double drift=0, bleed=0, dac=0, sag=0, clock=0; };

// One instruction per tick. Jumps hold the last output and cannot spin.
struct BitLane
{
    int pc=0,cmd=0;
    uint32_t tick=0;
    double elapsed=0;
    int previousSize=-1;
    void start(const BitProgram& p)
    {
        pc=cmd=0; tick=0; elapsed=0; previousSize=p.size;
        if(p.size && p.code[0]<192) cmd=p.code[0];
    }
    void advance(const BitProgram& p,double cycles)
    {
        elapsed+=cycles;
        if(elapsed<1.) return;
        elapsed-=1.; ++tick;
        if(!p.size) return;
        pc=p.code[pc]>=192 ? p.code[pc]&63 : (pc+1)%p.size;
        if(p.code[pc]<192) cmd=p.code[pc];
    }
    static int map(int value,int op,int arg)
    {
        switch(op)
        {
            case 1:return value^arg;
            case 2:return value&arg;
            case 3:return value|arg;
            case 4:return ((value<<(arg&3))|(value>>(4-(arg&3))))&15;
            case 5:return ((value>>3)|((value>>1)&2)|((value<<1)&4)|((value<<3)&8))^arg;
            case 8:return (value+arg)&15;
            case 9:return (value*arg)&15;
            case 10:return (value^(value>>1))^arg;
            case 11:return (15-value+arg)&15;
            default:return value;
        }
    }
    static int address(int i,int op,int arg)
    {
        return op==6 ? (i+2*arg)&31 : op==7 ? (31-i+2*arg)&31 : i;
    }
    int decay(int i,double amount) const
    {
        if(amount<=0) return 0;
        uint32_t seed=(tick+1)*2654435761u+uint32_t(i)*2246822519u;
        seed^=seed>>16; seed*=0x7feb352du; seed^=seed>>15;
        return (seed&65535u)<amount*24576 ? 1<<((seed>>16)&3) : 0;
    }
};

struct Supply
{
    double power=0, sag=0, dac=0;
    float process(float x,const ChipWear& cfg,bool enabled,double slew)
    {
        const double a=enabled?cfg.sag:0,b=enabled?cfg.dac:0;
        if(a==0 && b==0 && sag<1.e-7 && dac<1.e-7) { *this={}; return x; }
        sag+=slew*(a-sag); dac+=slew*(b-dac);
        power+=slew*(std::abs(x)>power?.65:.035)*(std::abs(x)-power);
        const double v=x/(1+3.8*sag*power);
        // Uneven converter steps, symmetric around zero.
        const double quant=std::round(v*48)/48;
        return float(v+dac*(quant+.009*std::sin(quant*39)-v));
    }
};
}
