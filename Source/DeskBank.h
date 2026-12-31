#pragma once
#include "TrioBank.h"

namespace sd
{
struct DeskPatch
{
    const char* name;
    int trio, speed;
    const char *wave, *pulse, *arp, *filter;
};
inline constexpr std::array<DeskPatch, 3> deskBank {{
    { "Desk: Lyhty", 0, 8, "S P", "=480 |+53x24 -53x24", "|0x2 +7 +12 +14x2 +7 +12", "=430 |+17x20 -17x20" },
    { "Desk: Siru", 3, 0, "N |Px9 Tx3", "=360 |+106x12 -106x12", "12 7 |0 3 7 12 7 3", "=1280 -42x18 +0" },
    { "Desk: Vuoksi", 2, 9, "|Px18 Tx6", "=1880 |-37x36 +37x36", "|0 +12 +7 +16x2 +19 +14 +7 +12", "=290 |+9x45 -9x45" }
}};
}
