// objtype.h -- the object types (objtype.cpp): the table of the types of
// object and the structures that their update functions use.

#ifndef OBJTYPE_H
#define OBJTYPE_H

#include "object.h"

#define RAD2ANGLE 683565275.57643158                // 0x611420, 2^31/pi

// One entry of the table of object types (0x18 bytes).
struct OBJTYPE {
    char tag[8];
    OBJFN fn[4];                                // fn[0] is the update ("think") function
};

// The update functions of a type of map object (mapfile.cpp; the tables
// g_ObjFns of itemdefs.cpp and g_MapObjFns).
struct OBJFNS {
    char tag[8];
    OBJFN update;
    OBJFN fn130;
};

// The record that SetObjectType fills (an element of the table at
// 0x87a7c8).
struct OBJCLASS {
    char unknown00[0x10c];
    OBJFN think;                                // +0x10c
    char unknown110[0x11c - 0x110];
    OBJFN fn1;                                  // +0x11c
    OBJFN fn2;                                  // +0x120
    char unknown124[0x13c - 0x124];
    OBJFN fn3;                                  // +0x13c
};

// The parameters of an effect (0x84 bytes).
struct EFFECTPARAMS {
    char unknown00[0x5c];
    int yaw;                                    // +0x5c
    int pitch;                                  // +0x60
    VECTOR dir;                                 // +0x64
    char unknown70[0x84 - 0x70];
};

// The event (hit, destruction) that is being handled (0x494110).
struct EVENT {
    union {
        PLACE place;                            // +0x00, where it happens
        char unknown00[0x30];
    };
    char damage;                                // +0x30
    char unknown31[0x38 - 0x31];
    union {
        int kind;                               // +0x38
        int part;
    };
    char unknown3c[0x40 - 0x3c];
    OBJECT *source;                             // +0x40
    char unknown44[0x50 - 0x44];
};

// One entry of the table at 0x683ee8 (0xcc bytes), indexed by OBJECT+0x16c
// of the hit's source.
struct HITDEF {
    char unknown00[0x58];
    int particle;                               // +0x58
    char unknown5c[0xc8 - 0x5c];
    unsigned char unknownc8;                    // +0xc8
    unsigned char unknownc9;                    // +0xc9
    char unknownca[2];
};

// The state of a group of objects (0x40 bytes, g_Groups at 0x714430,
// items.cpp), by OBJECT::group.
struct GROUPSTATE {
    int unknown00;                              // +0x00
    int state;                                  // +0x04, 0..2
    int count;                                  // +0x08, the objects of the group
    int alive;                                  // +0x0c, the objects that are not destroyed
    char unknown10[0x18 - 0x10];
    int counts;                                 // +0x18, the times that alive was counted
    int active;                                 // +0x1c
    char unknown20[0x40 - 0x20];
};

// The integer square root, rounded by the FPU.
inline int ISqrt(int n)
{
#ifdef DFSRC_NOASM
    n = dfsrc_isqrt(n);
#else
    __asm {
        fild n
        fsqrt
        fistp n
    }
#endif
    return n;
}

extern OBJTYPE g_ObjTypes[];
extern int g_NumObjTypes;

#endif
