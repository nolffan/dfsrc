// effect.h -- the effects that an object owns.
// Split out of object.h, which includes it (docs/DFBHD.md, "The shared
// headers": only its owner package changes it).

#ifndef EFFECT_H
#define EFFECT_H

struct OBJECT;

struct EFFECT {
    OBJECT *owner;
};

#endif
