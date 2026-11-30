// flares.cpp -- the commands of the vehicles (the queue of VEHMSG) and the
// flares ("flare", "prim", "sec", GROUND_FLARE).
// Reconstructed for dfsrc from dfbhd.exe (0x44b6a0..0x44c380).

#include <string.h>
#include "dialog.h"

extern "C" {
int Unknown472290(VECTOR *pos, OBJECT *obj, int *out, int c);  // 0x472290
}


// 0x44b900: tests that a vehicle is 4 units above the ground at least (the
// vehicles of the kinds 3, 14, 15, 23 and 24 are never).
int AboveGround(OBJECT *obj)
{
    int *kind = OBJ_FIELD(obj, int *, 0x34);
    int out;

    if (kind == 0)
        return 0;
    switch (kind[4]) {
    case 3:
    case 14:
    case 15:
    case 23:
    case 24:
        return 0;
    }
    return obj->pos.z - Unknown472290(&obj->pos, obj, &out, 0) >= 0x40000;
}

// 0x44b980: puts a command into the queue.
void QueueVehMsg(VEHMSG *msg)
{
    AddVehMsg(msg);
}
