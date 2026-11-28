// particle.h -- the description of a particle effect to spawn.
// Split out of object.h, which includes it (docs/DFBHD.md, "The shared
// headers": only its owner package changes it).

#ifndef PARTICLE_H
#define PARTICLE_H

#include "vecmath.h"

struct OBJECT;
struct WEAPON;

// The description of a particle effect to spawn (0x30 bytes).
struct PARTICLE {
    int type;                                   // +0x00
    int particle;                               // +0x04
    int unknown08;
    OBJECT *target;                             // +0x0c
    VECTOR pos;                                 // +0x10
    VECTOR dir;                                 // +0x1c
    int keep;                                   // +0x28
    struct WEAPON *weapon;                      // +0x2c
};

#endif
