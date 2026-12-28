#include "EngineSettings.h"
#include <cassert>
int main() {
    sd::Instr voice;
    for(int w=1;w<=8;w++) {
        voice.tableSpeed=w;
        for(int p=0;p<=8;p++) for(int f=0;f<=8;f++) {
            voice.pulseSpeed=p;
            voice.filterSpeed=f;
            assert(voice.pulseFrames()==(p?p:w));
            assert(voice.filterFrames()==(f?f:w));
        }
    }
}
