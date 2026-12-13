// script.h -- the mission scripts (script.cpp): the commands and the
// conditions of a script, the state that a save game keeps, the speech of
// a script. Owner: package P6.

#ifndef SCRIPT_H
#define SCRIPT_H

#include "object.h"

// The state of the scripts that a save game keeps (0x189c bytes,
// g_ScriptState at 0x9d84c0). ScriptSave and ScriptLoad copy it whole.
struct SCRIPTSTATE {
    int vars[0x100];                            // +0x000, the variables of the mission
    int gvars[0x100];                           // +0x400, kept in a campaign
    int times[0x400];                           // +0x800, the time that each line became true (-1: not yet)
    unsigned int seed;                          // +0x1800, of the random numbers
    int fired[10];                              // +0x1804, weaponfired
    int blockfire[10];                          // +0x182c
    int squadid[4];                             // +0x1854, the squad events
    int squada[4];                              // +0x1864
    int squadb[4];                              // +0x1874
    int squadon[4];                             // +0x1884
    int unknown1894;                            // +0x1894
    int time;                                   // +0x1898, the time of the script
};

// A condition or a command of the scripts (0x14 bytes): the tables at
// 0x63d0c8 (the conditions) and 0x63d3c0 (the commands).
typedef int (*SCRIPTFN)();
struct SCRIPTCMD {
    char name[12];
    SCRIPTFN fn;                                // +0x0c
    int nargs;                                  // +0x10
};

// An area of the mission (0x20 bytes, 128 at 0x70dde8).
struct AREA {
    int id;                                     // +0x00
    int x1, x2;                                 // +0x04
    int y1, y2;                                 // +0x0c
    int z1, z2;                                 // +0x14
    int unknown1c;                              // +0x1c
};

// A region of the map (0x24 bytes, at 0x70edf0, the count at 0x70ede8).
struct REGION {
    int x1, y1, z1;                             // +0x00
    int x2, y2, z2;                             // +0x0c
    int type;                                   // +0x18, 5: a location
    int id;                                     // +0x1c
    int unknown20;                              // +0x20
};

// The animation state of a face (100 bytes, at 0xb63e10).
struct FACESTATE {
    char unknown00[0x2c];
    int face;                                   // +0x2c
    int time;                                   // +0x30
    char unknown34[100 - 0x34];
};

// The listener of the sounds (dbf.cpp, 0x9fbaa0).
struct LISTENER {
    int x, y, z;
    int yaw;                                    // +0x0c
    int unknown10;
};

// The message of a vehicle command (0x14 bytes, 0x44b980).
struct VEHMSG {
    int type;                                   // +0x00
    short unknown04;                            // +0x04
    short vehicle;                              // +0x06
    int unknown08;                              // +0x08
    int value;                                  // +0x0c
    int unknown10;                              // +0x10
};

// The length of a vector (fild, fsqrt, fistp in the FPU).
inline int Length3(int x, int y, int z)
{
#ifdef DFSRC_NOASM
    x = dfsrc_length3(x, y, z);
#else
    __asm {
        fild x
        fmul st, st(0)
        fild y
        fmul st, st(0)
        fild z
        fmul st, st(0)
        faddp st(1), st
        faddp st(1), st
        fsqrt
        fistp x
    }
#endif
    return x;
}

#ifndef OBJ_FIELD
#define OBJ_FIELD(o, type, off) (*(type *)((char *)(o) + (off)))
#endif

#endif
