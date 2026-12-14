// weapon.h -- the item and weapon definitions, and the weapons that objects carry.
// Split out of action.h, which includes it (docs/DFBHD.md, "The shared
// headers": only its owner package changes it).

#ifndef WEAPON_H
#define WEAPON_H

#include "dfint.h"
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

// A weapon (or other carried item) definition (0x338 bytes; weapon.def).
struct WEAPONDEF {
    int slot;                                   // +0x00, the weapon slots 0..9
    int index;                                  // +0x04, the place in the slot 0..24
    DFINT id;                                     // +0x08, "statid"
    int unknown0c;                              // +0x0c, "clipsize": 1 by default; -1: no reload
    int unknown10;                              // +0x10, "startrounds": -1 by default
    int classrounds[4];                         // +0x14, "classrounds": for cqb, medic, sniper, gunner
    int item;                                   // +0x24, "round_type": the ammunition (g_AmmoDefs)
    unsigned int flags;                         // +0x28
    int unknown2c;                              // +0x2c
    int unknown30;                              // +0x30
    int unknown34;                              // +0x34
    int clipsize;                               // +0x38
    int rounds;                                 // +0x3c
    int specialhold;                            // +0x40, "special_hold"
    int attackanim;                             // +0x44, "attack_anim" (FireAction: 1 and 2 set bytes of the shooter)
    int runanim;                                // +0x48, "run_anim"
    int errorup;                                // +0x4c, "error_up"
    int errorhip;                               // +0x50, "error_hip"

    int itemid;                                 // +0x54, the id of its item (powerup) definition
    int ammoclass;                              // +0x58, the class of its ammunition (CLASS_*)
    int ammoslot;                               // +0x5c, 1..9: the clips are counted in g_SlotAmmo
    int ammoper;                                // +0x60, the rounds of a clip; 1 when it is 0 and +0x58 is set
    char unknown64[0xbc - 0x64];
    float unknownbc;                            // +0xbc, 80 by default
    MODEL *fpmodel;                             // +0xc0, the first-person model
    void *unknownc4;                            // +0xc4
    MODEL *model;                               // +0xc8
    void *unknowncc;                            // +0xcc
    struct ANIMOBJ *animobj;                    // +0xd0, the anim object (animadm) while it is parsed
    char unknownd4[0x17c - 0xd4];
    int unknown17c;                             // +0x17c
    char unknown180[0x1b0 - 0x180];
    DFINT sound1;                                 // +0x1b0
    DFINT sound2;                                 // +0x1b4
    DFINT soundset;                               // +0x1b8
    union {
        ACTION *actions[9];                     // +0x1bc, the action of each mode 0..8
        struct {
            char unknown1bc[0x1c8 - 0x1bc];
            WEAPONSTATS *stats;                 // +0x1c8: really actions[3] (action.cpp)
        };
    };
    char point;                                 // +0x1e0, index + 1 of the user point pointname
    char scopepoint;                            // +0x1e1, index + 1 of the user point "scope"
    char unknown1e2;
    char name[0x203 - 0x1e3];                   // +0x1e3, empty: the entry is free
    char pointname[0x213 - 0x203];              // +0x203
    char sound1name[0x22b - 0x213];             // +0x213
    char sound2name[0x243 - 0x22b];             // +0x22b
    char soundsetname[0x25b - 0x243];           // +0x243
    char unknown25b[0x280 - 0x25b];
    char *title;                                // +0x280, the name when it is empty
    char unknown284[0x294 - 0x284];
    int drop[40];                               // +0x294, the aim angle for each 25 m of range
    int cycle;                                  // +0x334, the frames of a fire cycle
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
    int rounds;                                 // +0x18, in the clip (no ammo slot)
    char unknown1c[0x24 - 0x1c];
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
    unsigned char unknown5b;                    // +0x5b, the argument of FireAt
    char unknown5c[0x60 - 0x5c];
};

// The weapon definitions (weapon.cpp): 60 of 0x338 bytes at 0xa05360.
#define WEAPONDEFSIZE 0x338
#define NUMWEAPONDEFS 60

// The modes of a weapon and their default handlers (wpnslots.cpp,
// 0x64255c: idle, emptyidle, fire, ..., switchrank).
struct WEAPON;
struct WPNMODE {
    char *name;
    int (*handler)(ACTION *action, WEAPON *weapon, OBJECT *target, VECTOR *pos);
};

// The data of an animation of an anim object.
struct ANIMDATA {
    char unknown00[8];
    unsigned int rate;                          // +0x08
    unsigned int frames;                        // +0x0c
};

struct ANIMSEQ {
    char unknown00[0x40];
    ANIMDATA *data;                             // +0x40
    ANIMSEQ *next;                              // +0x44
};

// An anim object (animmap.c's LoadAnimMap): its animations by id.
struct ANIMOBJ {
    char unknown00[0x48];
    ANIMSEQ **anims;                            // +0x48
};

// A texture of a weapon and the blend that it is drawn with.
struct WPNTEXTURE {
    void *texture;
    DFINT blend;
};

// A name and its value (the tables of wpnslots.cpp's .data: the classes
// of ammunition, CLASS_*, 0x642660).
struct WPNNAME {
    char *name;
    int value;
};

// The ammunition of a player of a network game (the server's record of
// the player, 0x4b1650).
struct PLAYERAMMO {
    char unknown00[0x6800];
    int ammo[30];                               // +0x6800, by class
    int slots[10];                              // +0x6878, by slot
};

// The action of a weapon definition for a mode.
#define WPNACTION(def, i) (((WEAPONDEF *)(def))->actions[i])

// An entry of a list of the weapons that an object carries (0x28 bytes,
// 60 entries; LoadWeaponSlots): a flag (0: the entry is free), the name
// of the weapon and its definition.
struct WPNSLOT {
    char used;
    char name[0x23];                            // +0x01
    WEAPONDEF *def;                             // +0x24
};

// The saved state of a weapon (0x0c bytes).
struct WEAPONSAVE {
    int unknown08;
    int unknown10;
    char clips;
};

#endif
