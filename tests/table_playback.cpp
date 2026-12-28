#include "Engine.h"
#include <iostream>

int main() {
    for (bool ntsc : {false,true}) for (bool link : {false,true}) {
        auto engine = std::make_unique<sd::Engine>();
        sd::Global settings;
        settings.ntsc = ntsc;
        engine->prepare(48000);
        engine->setGlobal(settings);
        sd::Instr voice;
        voice.hardRestart = false;
        voice.filter = true;
        voice.tableSpeed = 2;
        voice.pulseSpeed = link ? 0 : 3;
        voice.filterSpeed = link ? 0 : 5;
        voice.table = sd::parseTable("|P S T");
        voice.ptable = sd::parsePulseTable("|=800 =1600 =2400");
        voice.ftable = sd::parseFilterTable("|=400 =800 =1200");
        engine->setInstr(0,voice);
        engine->noteOn(1,60,0.8f);
        const double hz = ntsc ? 1022727.0/17095 : 985248.0/19656;
        float left[128]{}, right[128]{};
        int rendered = 0;
        for (int frame=0; frame<=90; ++frame) {
            int target = int((frame+0.5)*48000/hz);
            while (rendered<target) {
                int n = std::min(target-rendered,128);
                engine->process(left,right,n,120);
                rendered += n;
            }
            if (engine->tablePos(0)!=frame/2%3 ||
                engine->pulsePos(0)!=frame/(link?2:3)%3 ||
                engine->filterPos(0)!=frame/(link?2:5)%3) {
                std::cerr << "ntsc=" << ntsc << " link=" << link << " frame=" << frame
                          << " wave/pulse/filter " << engine->tablePos(0) << "/"
                          << engine->pulsePos(0) << "/" << engine->filterPos(0) << "\n";
                return 1;
            }
        }
    }
}
