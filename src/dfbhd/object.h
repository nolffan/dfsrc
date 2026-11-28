// object.h -- the objects of the world and the structures that several
// files of the game share. Only the fields that the code uses are named;
// the others keep their offsets. Many fields of OBJECT, OBJDEF and OBJINFO
// mean a different thing for each type of object: those are unions of
// the names that the types use.

#ifndef OBJECT_H
#define OBJECT_H

struct OBJECT;

typedef void (*OBJFN)(OBJECT *obj, int event, int arg);

struct VECTOR {
    int x, y, z;                                // 16.16 fixed point
};

// A position and its angles (0x18 bytes, OBJECT+0x08), copied as one block.
struct PLACE {
    VECTOR pos;
    VECTOR angle;                               // x is the yaw
};

// A position that is given by value (0x0c bytes). Its copy constructor is
// not inlined at a by-value argument (0x403060).
struct POINT3 {
    int x, y, z;
    POINT3(const VECTOR &v);
};

inline POINT3::POINT3(const VECTOR &v)
{
    x = v.x;
    y = v.y;
    z = v.z;
}

// A 64-byte transform matrix (made from a PLACE).
struct MATRIX {
    int m[16];
};

struct MESHVERT {                               // 8 bytes
    short x, y, z;
    short unknown06;
};

struct MESHFACE {                               // 0x2c bytes
    short v[3];                                 // +0x00
    char unknown06[0x28 - 6];
    char kind;                                  // +0x28, 0x11 is a special surface
    char unknown29[3];
};

// One part (group of faces, or user point) of a mesh (0x80 bytes).
struct MESHPART {
    char unknown00[8];
    MESHVERT *verts;                            // +0x08
    int numfaces;                               // +0x0c
    MESHFACE *faces;                            // +0x10
    char unknown14[0x34 - 0x14];
    VECTOR center;                              // +0x34
    char unknown40[0x80 - 0x40];
};

// The geometry of a model.
struct MESH {
    char unknown00[0x18];
    int minx;                                   // +0x18
    int maxx;                                   // +0x1c
    int miny;                                   // +0x20
    int maxy;                                   // +0x24
    char unknown28[0x40 - 0x28];
    int density;                                // +0x40, faces per step: step = (density << 8) / 150
    char unknown44[0x48 - 0x44];
    int numparts;                               // +0x48
    MESHPART *parts;                            // +0x4c
};

struct MESHSET {
    char unknown00[0x10];
    int numgroups;                              // +0x10
};

// A point of a model that effects start from (0x30 bytes).
struct USERPOINT {
    char unknown00[0x30];
};

struct MODEL;
typedef MATRIX *(*MODELMATRIXFN)(MESH *mesh, OBJECT *obj, int flags);

// The model (shape) of an object.
struct MODEL {
    char unknown00[8];
    char name[0x60 - 8];                        // +0x08, e.g. "scrane"
    int unknown60;                              // +0x60
    int radius;                                 // +0x64
    int height;                                 // +0x68
    char unknown6c[0x80 - 0x6c];
    MODELMATRIXFN matrix;                       // +0x80
    MESH *mesh;                                 // +0x84
    char unknown88[0x90 - 0x88];
    MESHSET *set;                               // +0x90
    char unknown94[0xb0 - 0x94];
    int numpoints;                              // +0xb0
    USERPOINT *points;                          // +0xb4
};

// The definition (type) of an object (OBJECT+0x24). The fields from 0x790
// are different for each type of object.
struct OBJDEF {
    char unknown00[0x30];
    int kind;                                   // +0x30
    int flags;                                  // +0x34
    int category;                               // +0x38, 1 and 3 are kinds of soldier
    char unknown3c[0xbc - 0x3c];
    MODEL *model;                               // +0xbc
    char unknownc0[0xcc - 0xc0];
    char numparts;                              // +0xcc
    char unknowncd[0x15c - 0xcd];
    short maxhealth;                            // +0x15c
    char unknown15e[0x184 - 0x15e];
    int unknown184;                             // +0x184
    char unknown188[0x234 - 0x188];
    int ambient;                                // +0x234
    char unknown238[0x2c4 - 0x238];
    char effect[0x4bd - 0x2c4];                 // +0x2c4, the name of the death effect
    char deadname[0x74c - 0x4bd];               // +0x4bd, the model when it is dead
    int sound;                                  // +0x74c (door: the open sound)
    int sound2;                                 // +0x750 (door: the close sound)
    int deathsound;                             // +0x754
    char unknown758[0x790 - 0x758];
    union {
        struct {
            int delay;                          // +0x790 (towr; envs: the sound delay)
            int delayrandom;                    // +0x794
        };
        struct {
            char numdoors;                      // +0x790 (door, target)
            char firstnode;                     // +0x791
        };
    };
};

// The per-object data block (OBJECT+0x38): different for each type of
// object.
struct OBJINFO {
    struct OBJECT *obj;                         // +0x00, 0: the entry is free (items.cpp)
    char unknown04[0x14 - 0x04];
    char text[0x20];                            // +0x14, the text of the team order
    unsigned int flags;                         // +0x34
    char unknown38[0x40 - 0x38];
    int unknown40;                              // +0x40
    int unknown44;                              // +0x44
    int unknown48;                              // +0x48
    char unknown4c[0x50 - 0x4c];
    int lockcount;                              // +0x50
    int unknown54;                              // +0x54
    int time;                                   // +0x58
    OBJECT *target;                             // +0x5c
    VECTOR aim;                                 // +0x60, the last known position of the target
    VECTOR home;                                // +0x6c (flag)
    char unknown78[0x8c - 0x78];
    int unknown8c;                              // +0x8c
    char unknown90[0x98 - 0x90];
    int chance;                                 // +0x98, 16.16 factor
    char unknown9c[0xb8 - 0x9c];
    int firedelay;                              // +0xb8
    char unknownbc[0x104 - 0xbc];
    unsigned int fov;                           // +0x104
    char unknown108;                            // +0x108
    char unknown109[0x110 - 0x109];
    signed char order;                          // +0x110, the team order 0..3
    char unknown111[0x11c - 0x111];
    int mode;                                   // +0x11c, not 0: it follows its path
    char unknown120[0x134 - 0x120];
    OBJECT *goal;                               // +0x134
    int unknown138;                             // +0x138
    int path;                                   // +0x13c, index in g_Paths
    int node;                                   // +0x140, node of the path
    char unknown144[0x156 - 0x144];
    unsigned short lastainode;                  // +0x156, the AI node it used before
    unsigned short ainode;                      // +0x158, the AI node it uses (ainode.cpp)
    char unknown15a[0x15c - 0x15a];
    short pathindex;                            // +0x15c, the next node of its path (aipath.cpp)
    char unknown15e[0x174 - 0x15e];
    unsigned short covernode;                   // +0x174, the node that it takes cover at
    char unknown176[0x180 - 0x176];
    class CAIBrain *brain;                      // +0x180 (ai.h)
};

struct EFFECT {
    OBJECT *owner;
};

// An object of the world (0x29c bytes): the player, a soldier, a vehicle,
// a building, a path node...
struct OBJECT {
    int used;                                   // +0x00
    union {
        int radius;                             // +0x04, path node: the speed
        unsigned int size;
        int speed04;
    };
    union {
        struct {
            VECTOR pos;                         // +0x08
            VECTOR angle;                       // +0x14
        };
        struct {
            char unknown08[0x14 - 0x08];
            int yaw;                            // +0x14
            int pitch;                          // +0x18
            int roll;                           // +0x1c
        };
        PLACE place;                            // +0x08
    };
    int flags;                                  // +0x20
    OBJDEF *def;                                // +0x24
    MODEL *model;                               // +0x28
    int unknown2c;                              // +0x2c
    char unknown30[0x38 - 0x30];
    OBJINFO *info;                              // +0x38
    char unknown3c[0x4c - 0x3c];
    int pathid;                                 // +0x4c
    int unknown50;                              // +0x50
    VECTOR aim;                                 // +0x54
    char unknown60[0x68 - 0x60];
    int spin;                                   // +0x68
    union {
        int motion[6];                          // +0x6c
        VECTOR vel;
    };
    char unknown84[0xe0 - 0x84];
    short group;                                // +0xe0
    short health;                               // +0xe2
    char unknowne4[0xf6 - 0xe4];
    char side;                                  // +0xf6
    char unknownf7[0x104 - 0xf7];
    int hitmask;                                // +0x104
    int partmask;                               // +0x108, the parts that are gone
    char unknown10c[0x12c - 0x10c];
    int unknown12c;                             // +0x12c
    union {
        int attach;                             // +0x130
        OBJECT *attached;
    };
    int unknown134;                             // +0x134
    int explosion;                              // +0x138
    union {
        OBJECT *carrier;                        // +0x13c
        int unknown13c;
    };
    OBJECT *partner;                            // +0x140
    char unknown144[0x14c - 0x144];
    int wantyaw;                                // +0x14c
    int deathtime;                              // +0x150
    char unknown154[0x15a - 0x154];
    short unknown15a;                           // +0x15a
    char unknown15c[0x15e - 0x15c];
    unsigned short unknown15e;                  // +0x15e
    union {
        int speed;                              // +0x160
        int lastx;
        int collapse;
    };
    union {
        int unknown164;                         // +0x164
        int lasty;
    };
    union {
        int anim;                               // +0x168
        int timer;
    };
    union {
        int wantspeed;                          // +0x16c
        int unknown16c;
    };
    char unknown170[0x174 - 0x170];
    OBJECT *holder;                             // +0x174
    int weapondef;                              // +0x178
    char unknown17c[0x18c - 0x17c];
    union {
        int doormask;                           // +0x18c
        int unknown18c;
    };
    int unknown190;                             // +0x190
    union {
        int turning;                            // +0x194
        int unknown194;
    };
    int counter;                                // +0x198
    int state;                                  // +0x19c
    int rank;                                   // +0x1a0
    char unknown1a4[0x1d2 - 0x1a4];
    short firstdoor;                            // +0x1d2
    union {
        unsigned char damage[0x218 - 0x1d4];    // +0x1d4, per part
        struct {
            char unknown1d4[0x1da - 0x1d4];
            char unknown1da;                    // +0x1da
            char part;                          // +0x1db
            char unknown1dc[0x1e0 - 0x1dc];
            int unknown1e0;                     // +0x1e0
        };
    };
    int delay;                                  // +0x218, the time to the next update
    char unknown21c[0x224 - 0x21c];
    OBJFN func224;                              // +0x224
    char unknown228[0x22c - 0x228];
    OBJFN func22c;                              // +0x22c
    EFFECT *effect;                             // +0x230
    char unknown234[0x29c - 0x234];
};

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

// A path (0x88 bytes, g_Paths at 0x70fff0).
struct PATH {
    int flags;                                  // +0x00, bit 0: stop at the end
    int count;                                  // +0x04
    int nodes[32];                              // +0x08
};

// (a * b) >> 16 and (a * b) >> 22 with a 64-bit product; the result is in
// eax.
#pragma warning(disable: 4035)
inline int FixedMul(int a, int b)
{
    __asm {
        mov eax, a
        imul b
        shrd eax, edx, 16
    }
}

inline int FixedMul22(int a, int b)
{
    __asm mov eax, a
    __asm imul b
    __asm shrd eax, edx, 22
}

// (a << 16) / b with a 64-bit dividend.
inline int FixedDiv(int a, int b)
{
    __asm {
        mov eax, a
        mov ecx, b
        cdq
        shld edx, eax, 16
        shl eax, 16
        idiv ecx
    }
}
#pragma warning(default: 4035)

#endif
