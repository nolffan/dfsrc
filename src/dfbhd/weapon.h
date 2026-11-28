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

struct ACTION;

// A weapon (or other carried item) definition.
struct WEAPONDEF {
    int slot;                                   // +0x00, the weapon slots 0..9
    int index;                                  // +0x04, the place in the slot 0..24
    char unknown08[0x24 - 0x08];
    int item;                                   // +0x24, the ammunition (g_AmmoDefs)
    unsigned int flags;                         // +0x28
    char unknown2c[0x34 - 0x2c];
    int unknown34;                              // +0x34
    int clipsize;                               // +0x38
    int rounds;                                 // +0x3c
    char unknown40[0xc0 - 0x40];
    MODEL *fpmodel;                             // +0xc0, the first-person model
    char unknownc4[4];
    MODEL *model;                               // +0xc8
    char unknowncc[0x1b8 - 0xcc];
    int soundset;                               // +0x1b8
    char unknown1bc[0x1c8 - 0x1bc];             // +0x1bc, the actions by mode
    WEAPONSTATS *stats;                         // +0x1c8
};

// A weapon that an object carries (0x60 bytes; 250 for each object: ten
// slots of 25).
struct WEAPON {
    union {
        char unknown00;                         // +0x00
        int delay;                              // the frames to the next action
    };
    int unknown04;                              // +0x04
    int unknown08;                              // +0x08
    char clips;                                 // +0x0c
    char unknown0d[3];
    int unknown10;                              // +0x10
    int unknown14;                              // +0x14
    char unknown18[0x24 - 0x18];
    int particle;                               // +0x24
    int particlemode;                           // +0x28
    int mode;                                   // +0x2c, the action that runs
    int next;                                   // +0x30, the action to change to
    int last;                                   // +0x34
    WEAPONDEF *def;                             // +0x38
    OBJECT *owner;                              // +0x3c
    char unknown40[0x59 - 0x40];
    char unknown59;                             // +0x59, the state of the action
    char heat;                                  // +0x5a
    char unknown5b;                             // +0x5b
    char unknown5c[0x60 - 0x5c];
};

// The weapon definitions (weapon.cpp): 60 of 0x338 bytes at 0xa05360.
#define WEAPONDEFSIZE 0x338
#define NUMWEAPONDEFS 60
#define WPNDEFID(def) (*(int *)((char *)(def) + 0x08))
#define WPNDEFUSED(def) (*((char *)(def) + 0x1e3))
#define WPNDEFMODEL(def) (*(void **)((char *)(def) + 0xd0))

// The action of a weapon definition for a mode (the table at +0x1bc
// covers the modes 0..8, over the fields after it).
#define WPNACTION(def, i) (((ACTION **)((char *)(def) + 0x1bc))[i])

// The saved state of a weapon (0x0c bytes).
struct WEAPONSAVE {
    int unknown08;
    int unknown10;
    char clips;
};

#endif
