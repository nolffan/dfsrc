// client.h -- the structures of package P1 (docs/DFBHD.md): the character
// classes, the view of the renderer that chardefs.cpp tests against, the
// object blocks (DCB) and the network client and its overlays.

#ifndef CLIENT_H
#define CLIENT_H

#include "vecmath.h"

// A character class of "charattr.def" (0x7c bytes, g_CharAttrs at
// 0x715b80).
struct CHARATTR {
    int used;                                   // +0x00
    char id;                                    // +0x04, 1..14
    char unknown05[0x08 - 0x05];
    float stealth;                              // +0x08, attribute 2
    float hpbonus;                              // +0x0c, attribute 3
    float manabonus;                            // +0x10, attribute 4
    float recoil;                               // +0x14, attribute 5
    float reload;                               // +0x18, attribute 9
    float xhair;                                // +0x1c, attribute 6
    float xhairdx;                              // +0x20, attribute 8
    float scope;                                // +0x24, attribute 7
    int flags;                                  // +0x28, attribute 0: the bits of "ATTRIBUTES"
    int jungle;                                 // +0x2c, attribute 10
    int desert;                                 // +0x30, attribute 11
    int arctic;                                 // +0x34, attribute 12
    int run;                                    // +0x38, attribute 13
    char unknown3c[0x7c - 0x3c];
};

// A clip plane of the view: the normal (10.22 fixed point) and the
// distance.
struct VIEWPLANE {
    int x, y, z, d;
};

// The view of the renderer (only the fields that P1 uses).
struct VIEW {
    char unknown00[0x40];
    int focal;                                  // +0x40
    char unknown44[0x4c - 0x44];
    int cx;                                     // +0x4c, the centre of the screen (16.16)
    int cy;                                     // +0x50
    char unknown54[0x6c - 0x54];
    VIEWPLANE planes[5];                        // +0x6c, near, left, right, top, bottom
    char unknownbc[0x18c - 0xbc];
    int clip;                                   // +0x18c, the clip flags of the last test
    int scale;                                  // +0x190, the size of the last sphere on the screen
};

#endif
