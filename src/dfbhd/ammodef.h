// ammodef.h -- the ammunition definitions (ammodef.cpp): the "ammo"
// records of the ammo file, and the effects (particles, sounds) that an
// ammunition makes on each kind of impact.

#ifndef AMMODEF_H
#define AMMODEF_H

#include "dfint.h"
#include "object.h"

struct PARTDEF;

// One effect of an ammunition (0x10 bytes): what it makes on an impact of
// a kind (type, 0..23).
struct AMMOEFFECT {
    int type;                                   // +0x00
    unsigned short sound;                       // +0x04
    short unknown06;
    PARTDEF *particle;                          // +0x08
    unsigned short unknown0c;                   // +0x0c
    short unknown0e;
};

// An ammunition definition (0xcc bytes, g_AmmoDefs at 0x683ee8). The
// first definition gives the defaults of the others.
struct AMMODEF {
    int unknown00;                              // +0x00
    int unknown04;                              // +0x04
    int unknown08;                              // +0x08
    int unknown0c;                              // +0x0c
    DFINT sound1;                                 // +0x10
    DFINT sound2;                                 // +0x14
    int unknown18;                              // +0x18
    int unknown1c;                              // +0x1c
    DFINT unknown20;                              // +0x20
    int unknown24;                              // +0x24
    int unknown28;                              // +0x28
    int unknown2c;                              // +0x2c
    int unknown30;                              // +0x30
    int unknown34;                              // +0x34
    short unknown38;                            // +0x38
    short unknown3a;                            // +0x3a
    short unknown3c;                            // +0x3c
    short unknown3e;
    int unknown40;                              // +0x40
    int unknown44;                              // +0x44
    int unknown48;                              // +0x48
    int unknown4c;                              // +0x4c
    DFINT unknown50;                              // +0x50
    int unknown54;                              // +0x54
    int unknown58;                              // +0x58
    DFINT unknown5c;                              // +0x5c
    int unknown60;                              // +0x60
    int unknown64;                              // +0x64
    int unknown68;                              // +0x68
    int unknown6c;                              // +0x6c
    int unknown70;                              // +0x70
    short unknown74;                            // +0x74
    short unknown76;                            // +0x76
    AMMOEFFECT *effects;                        // +0x78
    unsigned short numeffects;                  // +0x7c
    char unknown7e[0x80 - 0x7e];
    int unknown80;                              // +0x80
    short unknown84;                            // +0x84
    unsigned short unknown86;                   // +0x86
    int unknown88;                              // +0x88
    int unknown8c;                              // +0x8c
    int unknown90;                              // +0x90
    int unknown94;                              // +0x94, the radius of the impact light
    int unknown98;                              // +0x98
    int unknown9c;                              // +0x9c
    char name[0x20];                            // +0xa0
    char unknownc0[0xc8 - 0xc0];
    char unknownc8;                             // +0xc8
    char unknownc9;                             // +0xc9
    char unknownca;
    char unknowncb;                             // +0xcb
};

// The impact that AmmoEffect handles.
struct IMPACT {
    DFINT unknown00;                              // +0x00
    DFINT unknown04;                              // +0x04
    VECTOR pos;                                 // +0x08
    unsigned int flags;                         // +0x14, 0x80000000: particles, 0x40000000: sound and light
    DFINT unknown18;                              // +0x18
};

extern "C" {
PARTDEF *AmmoParticle(int id);                               // 0x40f280
void LoadAmmoDefs(char *file);                               // 0x40f2e0
void FreeAmmoDefs(void);                                     // 0x40f460
AMMODEF *GetAmmoDef(int id);                                 // 0x40f4f0
int FindAmmoDef(char *name);                                 // 0x40f520
void PrecacheAmmoDefs(void);                                 // 0x40f570
void AmmoEffect(AMMODEF *a, int type, IMPACT *p);            // 0x40f5f0
}

#endif
