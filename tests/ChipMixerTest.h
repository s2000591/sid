#pragma once
#include "ChipMixer.h"
#include <stdexcept>

inline void testChipMixer()
{
    using Mixer = sd::ChipMixer;
    auto require = [](bool ok) { if (!ok) throw std::runtime_error("chip mixer routing regression"); };
    sd::Global g;
    g.width = .5;
    auto a = Mixer::gains(0,2,false,true,g);
    auto b = Mixer::gains(1,2,false,true,g);
    require(a.left == .75f && a.right == .25f && a.left == b.right && a.right == b.left);
    g.mode = sd::mPoly;
    a = Mixer::gains(0,4,false,true,g);
    require(a.left == 1 && a.right == .5f);
    a = Mixer::gains(0,3,true,false,g);
    b = Mixer::gains(1,3,true,false,g);
    auto centre = Mixer::gains(2,3,true,false,g);
    require(a.left > a.right && a.left == b.right && a.right == b.left);
    require(centre.left == centre.right && std::abs(centre.left - 1/std::sqrt(3.f)) < 1.e-6f);

    Mixer m;
    m.prepare(48000,750);
    Mixer::Taps taps {};
    sd::SidXSettings settings;
    settings.ram = .8;
    for (auto& tap : taps) tap = {&settings,0,220,1,.5};
    short dry[] = {16384,-16384,0};
    float l[] = {0,0,.25f}, r[] = {0,0,-.25f};
    m.mix(dry,taps,g,{}, {1,.5f},l,r,3);
    require(l[0]==.5f && l[1]==-.5f && l[2]==.25f);
    require(r[0]==.25f && r[1]==-.25f && r[2]==-.25f);
    g.sidxOn=true;
    g.sidxFeedback=.75;
    m.mix(dry,taps,g,{1,74,40,20},{1,1},l,r,3);
    require(m.hasTail());
    m.reset();
    require(!m.hasTail());
    g.sidxOn=false;
    l[0]=r[0]=0;
    m.mix(dry,{},g,{}, {1,1},l,r,1);
    require(l[0]==.5f && r[0]==.5f);
}
