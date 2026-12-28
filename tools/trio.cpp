// g++ -O3 -std=c++17 -ISource -Ilib/residfp tools/trio.cpp lib/residfp/*.cpp lib/residfp/resample/*.cpp lib/residfp/residfp/*.cpp -o trio
// Input: patch index, tempo, beats, then rows of start beat, length, MIDI channel, key.
// Output: interleaved stereo float32 at 48 kHz on stdout (little-endian Linux).
#include "DeskBank.h"
#include <iostream>
#include <cstdio>
#include <string>
struct Event { int frame, channel, key; bool on; };
int main(int argc, char** argv)
{
    int preset, bpm, beats;
    if (!(std::cin >> preset >> bpm >> beats) || preset < 0 || preset >= int(sd::trioBank().size()+sd::deskBank.size())
        || bpm < 30 || bpm > 300 || beats < 1 || beats > 1024) return 2;
    const int desk = preset - int(sd::trioBank().size());
    auto t = sd::trioBank()[desk < 0 ? preset : sd::deskBank[desk].trio];
    if (desk >= 0)
    {
        const auto& d = sd::deskBank[desk];
        auto& i = t.parts[0];
        i.arpMode=sd::aOff; i.arpSpeed=d.speed; i.pwKeep=false;
        i.filter=true; i.s=8; t.parts[1].filter=false;
        i.table=sd::parseTable(d.wave);
        i.ptable=sd::parsePulseTable(d.pulse);
        i.ftable=sd::parseFilterTable(d.filter);
        std::string err;
        i.atable=sd::parseArpTable(d.arp,err);
        if (!err.empty() || !i.table.ok || !i.ptable.ok || !i.ftable.ok) return 2;
    }
    sd::Engine e;
    e.prepare(48000);
    e.setGlobal(t.global);
    // Settle the chip's DC transient before measuring one-shot drum levels.
    if (argc > 1 && std::string(argv[1]) == "kit")
    {
        float l[240], r[240];
        for (int k=0; k<100; ++k) e.process(l,r,240,bpm);
    }
    if (argc > 1 && std::string(argv[1]) != "clean")
    {
        const std::string mode = argv[1];
        if (mode == "kit")
        {
            sd::Beat b;
            b.enabled = true;
            e.setBeat(b);
        }
        else
        {
            if (mode.size()!=1 || mode[0]<'0' || mode[0]>'2') return 2;
            auto b=sd::Beat::example(mode[0]-'0');
            if (argc > 2 && std::string(argv[2])=="dry")
                for(int i=sd::Beat::drums; i<sd::Beat::lanes; ++i) b.cells[i].fill(0);
            e.setBeat(b);
            e.runBeat(true);
        }
    }
    for (int i=0; i<3; ++i) e.setInstr(i,t.parts[i]);
    const auto at = [bpm](double beat) { return int(std::round(beat*2880000/bpm)); };
    double start, len;
    int channel, key;
    std::vector<Event> notes;
    while (std::cin >> start >> len >> channel >> key)
    {
        if (!(start>=0 && len>0 && start+len<=beats) || channel<1 || (channel>3 && channel!=10) || key<0 || key>127
            || at(start)==at(start+len)) return 2;
        notes.push_back({at(start),channel,key,true});
        notes.push_back({at(start+len),channel,key,false});
    }
    if (!std::cin.eof() || notes.empty()) return 2;
    std::stable_sort(notes.begin(),notes.end(),[](auto a,auto b) {
        return a.frame==b.frame ? a.on<b.on : a.frame<b.frame;
    });
    auto it=notes.begin();
    for (int pos=0, stop=at(beats)+72000; pos<stop;)
    {
        if (argc > 1 && pos == at(beats)) e.runBeat(false);
        while (it!=notes.end() && it->frame==pos)
        {
            if (it->on) e.noteOn(it->channel,it->key,.85f);
            else e.noteOff(it->channel,it->key);
            ++it;
        }
        const int n=std::min({240,(it==notes.end()?stop:it->frame)-pos,(argc>1 && pos<at(beats)?at(beats):stop)-pos});
        float l[240],r[240],lr[480];
        e.process(l,r,n,bpm);
        for (int i=0;i<n;++i) { lr[2*i]=l[i]; lr[2*i+1]=r[i]; }
        if (std::fwrite(lr,sizeof(float)*2,n,stdout)!=size_t(n)) return 1;
        pos+=n;
    }
}
