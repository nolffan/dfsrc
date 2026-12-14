// grminst.h -- the models of the objects (grm.cpp, package P9).
// render1.h includes it. script.cpp (the faces) and player.cpp include
// this header alone (render1.h does not agree with nlib.h).

#ifndef GRMINST_H
#define GRMINST_H

#include "dfint.h"
#include <string.h>

struct GRMMESH;
struct OBJECT;

struct GRMXY {
    int a, b;
};

// A model of an object (0x64 bytes, 256 at 0xb63e10; OBJECT+0x15c - 1).
struct GRMINST {
    int unknown00;                              // +0x00
    int target;                                 // +0x04, 0..2: g_TargetA/B
    int unknown08;                              // +0x08
    union {
        DFINT unknown0c;                          // +0x0c
        struct OBJECT *obj;                     // the object of the model
    };
    GRMXY pos;                                  // +0x10
    int unknown18;                              // +0x18
    GRMMESH *mesh;                              // +0x1c
    int unknown20;                              // +0x20
    int unknown24;                              // +0x24
    float unknown28;                            // +0x28, the part of the blink that is done
    int unknown2c;                              // +0x2c
    int unknown30;                              // +0x30
    int unknown34;                              // +0x34
    float eyex;                                 // +0x38, where the eyes look
    float eyey;                                 // +0x3c
    float wantx;                                // +0x40, at random
    float wanty;                                // +0x44
    float lookx;                                // +0x48, given
    float looky;                                // +0x4c
    int look;                                   // +0x50, frames to look at lookx, looky
    char unknown54[0x64 - 0x54];
    GRMINST();
    ~GRMINST() {}
    void Unknown4f6260();                                        // 0x4f6260
    void Unknown4f63a0();                                        // 0x4f63a0
    static GRMINST all[256];                    // 0xb63e10
};

// 0x4f6230 (the copy that grm.cpp makes)
inline GRMINST::GRMINST()
{
    memset(this, 0, sizeof(*this));
    unknown20 = 0;
    unknown24 = 0;
    unknown34 = -1;
    unknown28 = 0;
    unknown2c = -1;
}

#endif
