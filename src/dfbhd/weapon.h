// weapon.h -- the item and weapon definitions, and the weapons that objects carry.
// Split out of action.h, which includes it (docs/DFBHD.md, "The shared
// headers": only its owner package changes it).

#ifndef WEAPON_H
#define WEAPON_H

#include "object.h"

struct ITEMDEF {
    char unknown00[0x30];
    int shake;                                  // +0x30
    int shakeamount;                            // +0x34
};

struct WEAPONSTATS {
    char unknown00[0x20];
    char unknown20;                             // +0x20
    char unknown21[3];
    char unknown24;                             // +0x24
};

// A weapon (or other carried item) definition.
struct WEAPONDEF {
    char unknown00[0x24];
    int item;                                   // +0x24
    char unknown28[0xc0 - 0x28];
    MODEL *fpmodel;                             // +0xc0, the first-person model
    char unknownc4[4];
    MODEL *model;                               // +0xc8
    char unknowncc[0x1b8 - 0xcc];
    int soundset;                               // +0x1b8
    char unknown1bc[0x1c8 - 0x1bc];
    WEAPONSTATS *stats;                         // +0x1c8
};

// A weapon that an object carries.
struct WEAPON {
    char unknown00;                             // +0x00
    char unknown01[0x24 - 1];
    int particle;                               // +0x24
    int particlemode;                           // +0x28
    int mode;                                   // +0x2c
    char unknown30[8];
    WEAPONDEF *def;                             // +0x38
    char unknown3c[0x59 - 0x3c];
    char unknown59;                             // +0x59
    char heat;                                  // +0x5a
};

#endif
