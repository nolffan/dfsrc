// model.h -- the meshes and the models (shapes) of the objects.
// Split out of object.h, which includes it (docs/DFBHD.md, "The shared
// headers": only its owner package changes it).

#ifndef MODEL_H
#define MODEL_H

#include "vecmath.h"

struct OBJECT;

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
    union {
        char unknown00[0x30];                   // (flares.cpp reads the name at +0x20)
        struct {
            VECTOR pos;                         // +0x00
            char unknown0c[0x20 - 0x0c];
            char name[0x10];                    // +0x20
        };
    };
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

// mdtcache.cpp: the registers of the animated materials (16 at 0xbe8b70;
// a material adds g_AnimRegs[reg] to its frame). [1] and [2]: the frames
// of the animation of the model drawn; [4]: the side of the object drawn.
extern int g_AnimRegs[16];                                   // 0xbe8b70

#endif
