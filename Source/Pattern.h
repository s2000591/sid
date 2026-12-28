#pragma once
#include <array>
#include <algorithm>
#include <string>
#include <cstdint>

namespace sd
{
struct Pattern
{
    static constexpr int lanes=9, rows=64, pages=4;
    enum { off=128, drum=129 };
    struct Cell { int note=0, fx=0; }; // zero holds, 1..127 = MIDI
    using Row = std::array<Cell,lanes>;
    std::array<std::array<Row,rows>,pages> data {};
    int chips=1, length=32, count=1, tempo=0;
    struct LP { int mode=0, cutoff=70, resonance=35, drive=20; };
    std::array<LP,3> lp {};

    // Fixed-size hex representation. Reject malformed or incomplete host state.
    std::string encode() const
    {
        std::string s="P1";
        auto put=[&](int n) {
            const char* hex="0123456789ABCDEF";
            s+=hex[(n>>4)&15]; s+=hex[n&15];
        };
        put(chips); put(length); put(count); put(tempo);
        for (auto f:lp) { put(f.mode); put(f.cutoff); put(f.resonance); put(f.drive); }
        for (auto& p:data) for (auto& r:p) for (auto c:r) { put(c.note); put(c.fx); }
        return s;
    }
    static Pattern decode (const std::string& s)
    {
        Pattern a;
        if (s.size()!=34+4*rows*lanes*pages || s.substr(0,2)!="P1") return {};
        size_t pos=2;
        bool ok=true;
        auto digit=[&]() {
            char c=s[pos++];
            if(c>='0' && c<='9') return c-'0';
            if(c>='A' && c<='F') return c-'A'+10;
            ok=false; return 0;
        };
        auto get=[&](int lo,int hi) {
            int v=digit()*16; v+=digit();
            if (v<lo || v>hi) ok=false;
            return v;
        };
        a.chips=get(1,3); a.length=get(1,64); a.count=get(1,4); a.tempo=get(0,240);
        if (a.tempo && a.tempo<40) ok=false;
        for(auto& f:a.lp) f={get(0,2),get(0,100),get(0,100),get(0,100)};
        for(auto& p:a.data) for(auto& r:p) for(auto& c:r) c={get(0,133),get(0,6)};
        return ok ? a : Pattern{};
    }
    static Pattern example()
    {
        Pattern a;
        a.chips=3; a.count=2; a.tempo=126;
        a.lp[1]={1,65,46,26};
        const int roots[]={38,34,41,36,38,43,34,33};
        const int line[]={69,72,76,77,74,72,69,65, 69,74,81,79,77,76,72,73};
        for(int p=0;p<2;++p) for(int r=0;r<32;++r)
        {
            auto& row=a.data[p][r];
            int b=p*4+r/8, n=roots[b], third=(b==0||b==4||b==5)?3:4;
            int arp[]={0,7,12,third+12,19,third+12,12,7};
            row[0]={n+12+arp[r%8],0};
            if (!(r%4)) row[1]={n,0};
            if (!(r%4)) row[2]={line[b*2+(r%8)/4],r%8?2:0};
            if (!(r%8)) { row[3]={n+24,0}; row[5]={n+24+third,0}; }
            if(r%4==2) row[4]={n+12,0};
            if(r%4==3) row[4]={off,0};
            if(!(r%4)) row[6]={drum,0};
            if(r%8==4) row[7]={drum+1,0};
            if(r%2==0) row[8]={drum+(r%8==6?3:2),0};
        }
        return a;
    }
};
}
