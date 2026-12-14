// world.h -- the world of package P5 (docs/DFBHD.md): the terrain map, the
// mission and .bms files, NovaWorld, the server ini, the player, the
// powerups, the effects, the rounds and the glass. Only the fields that the
// code uses are named; the others keep their offsets.

#ifndef WORLD_H
#define WORLD_H

#include "dfint.h"
#include "object.h"

// A field of an object, of a definition or of a model that object.h and
// model.h do not name (yet): the byte offset and the type.
#define FIELD(p, offset, type) (*(type *)((char *)(p) + (offset)))

// The number of an object of g_Objects (0x715900).
#ifndef OBJINDEX
#define OBJINDEX(o) (((unsigned int)(o) - (unsigned int)g_Objects) / sizeof(OBJECT))
#endif

// A matrix of floats (Direct3D), for the draw of the models.
struct FMATRIX {
    float m[16];
};

// The model of the renderer that the draw functions take (only the fields
// that they use).
struct GANIM {
    short unknown00;
    short frames;                               // +0x02
    char unknown04[0x1a - 0x04];
    short rate;                                 // +0x1a
};

struct GMODEL {
    char unknown00[0x10];
    int numparts;                               // +0x10
    char unknown14[0x20 - 0x14];
    GANIM anim;                                 // +0x20
    char unknown3c[0x50 - 0x3c];
    int flags;                                  // +0x50
};

// The functions of the model of an object type (effects.cpp; 0x10 bytes):
// the draw function, a function that is called before it and the matrices
// of the parts.
typedef void (*MODELDRAWFN)(GMODEL *model, int unused, OBJECT *obj);
typedef MATRIX *(*MODELMATRIXFN2)(struct MODEL *model, OBJECT *obj);

struct MODELFNS {
    int tag;                                    // the 4-letter tag of the map, e.g. 'bldg'
    MODELDRAWFN draw;
    MODELDRAWFN before;
    MODELMATRIXFN2 matrices;
};

// A generator of 16-bit numbers (novaworld.cpp).
struct NWRANDOM {
    unsigned int seed;
    unsigned int mult;
    int count;
    void Next(void);                            // 0x485120
};

// A list of names with values (novaworld.cpp): a node has its two texts
// after it, in the one block.
struct NAMELIST;

struct NAMEVALUE {
    NAMELIST *list;                             // +0x00
    NAMEVALUE *prev;                            // +0x04
    NAMEVALUE *next;                            // +0x08
    char *name;                                 // +0x0c
    char *value;                                // +0x10
};

struct NAMELIST {
    NAMEVALUE *head;
    NAMEVALUE *tail;
    int count;
    int Save(char *file);                       // 0x4868e0 (serverini.cpp)
};

// The length of (x, y, z), rounded by the FPU (as script.h's Length3).
inline int VecLength(int x, int y, int z)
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

// A position and angles in floats whose position starts at 0 (VIEWSTATE).
struct ZPLACE {
    float x, y, z;
    float yaw, pitch, roll;
    ZPLACE() { x = 0.0f; y = 0.0f; z = 0.0f; }
};

// The view of the scope of a weapon (waypoint.cpp; 0x58 bytes, two of them:
// 0x96b618 and 0x96c230): a move of the view from a place to a target in
// steps.
struct VIEWSTATE {
    PLACE cur;                                  // +0x00
    ZPLACE step;                                // +0x18
    ZPLACE target;                              // +0x30
    struct WEAPON *weapon;                      // +0x48
    int moving;                                 // +0x4c
    int zoom;                                   // +0x50
    int start;                                  // +0x54
    VIEWSTATE();
    void Step(void);                            // 0x48b140
    void Move(unsigned int frames, VECTOR *to, PLACE *from); // 0x48b280
};

inline VIEWSTATE::VIEWSTATE()
{
    cur.pos.x = 0;
    cur.pos.y = 0;
    cur.pos.z = 0;
    target = step;
    start = 1;
    zoom = 0;
    weapon = 0;
    moving = 0;
}

// A mark of a hit on an object (glass.cpp; 0x34 bytes, 30 of them at
// 0x9d71c8, the count at 0x96ed50).
struct HOLE {
    VECTOR pos;                                 // +0x00
    VECTOR angle;                               // +0x0c
    int id;                                     // +0x18, OBJECT+0x38 of the object
    OBJECT *obj;                                // +0x1c
    DFINT unknown20;                              // +0x20
    DFINT unknown24;                              // +0x24
    short unknown28;                            // +0x28
    float unknown2c;                            // +0x2c
    int unknown30;                              // +0x30
};

// An object that is tracked (rounds.cpp; 0x18 bytes, 128 of them at
// 0x96ed70).
struct TRACK {
    OBJECT *obj;                                // +0x00
    int time;                                   // +0x04
    VECTOR pos;                                 // +0x08
    int arg;                                    // +0x14
};

// The definition of a powerup (0xb8 bytes, "PowerUp Defs": at most 64,
// g_Powerups 0x96d1b8). The powerup object keeps a pointer to it at
// OBJECT+0x198.
struct POWERUPDEF {
    char name[0x20];                            // +0x00, the name of the object type
    struct ACTION *pickup;                      // +0x20, "powerup_pickup"
    struct ACTION *respawn;                     // +0x24, "powerup_respawn"
    int respawntime;                            // +0x28, in seconds
    int health;                                 // +0x2c, -1: the full health
    int mana;                                   // +0x30, -1: the full ammunition of class 1
    int weapon;                                 // +0x34, -1 or 0: none
    int unknown38;                              // +0x38, 1: the player's ammunition
    char unknown3c[0x48 - 0x3c];
    int ammo[30 - 3];                           // +0x48, the classes 3..29
    char unknownb4[0xb8 - 0xb4];
};

#include "player.h"

#endif
