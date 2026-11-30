// rockets.cpp -- the AI of the vehicles with rockets (SIDEWINDER,
// STINGER, AI_ROCKET, AI_LAW, %s.aip).
// Reconstructed for dfsrc from dfbhd.exe (0x4545a0..0x455050).

#include "dialog.h"

extern "C" {
void Unknown454870(OBJECT *obj, int a, int b);               // 0x454870
void Unknown454a70(OBJECT *obj);                             // 0x454a70
void Unknown454cd0(OBJECT *obj, int a, int b);               // 0x454cd0
}

// 0x454850
void Call454870(OBJECT *obj, int a, int b)
{
    Unknown454870(obj, a, b);
}

// 0x454a50
void Call454a70(OBJECT *obj)
{
    Unknown454a70(obj);
}

// 0x454cb0
void Call454cd0(OBJECT *obj, int a, int b)
{
    Unknown454cd0(obj, a, b);
}
