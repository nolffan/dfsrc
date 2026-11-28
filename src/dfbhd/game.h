// game.h -- the game loop, the mission load, the score and the other
// files of package P7 (docs/DFBHD.md): the structures that these files
// share. Only the fields that the code uses are named; the others keep
// their offsets.

#ifndef GAME_H
#define GAME_H

#include "object.h"

// A user point of a model (MODEL+0xb4, 0x30 bytes; model.h's USERPOINT
// with its fields).
struct MODELPOINT {
    VECTOR pos;                                 // +0x00
    VECTOR dir;                                 // +0x0c
    char unknown18[0x20 - 0x18];
    char name[0x30 - 0x20];                     // +0x20
};

// The matrix of an object (OBJECT+0x88).
#define OBJMATRIX(obj) ((MATRIX *)((char *)(obj) + 0x88))

// A field of an object or of an object definition that object.h does not
// name yet.
#define OBJFIELD(obj, offset) (*(int *)((char *)(obj) + (offset)))
#define DEFFIELD(def, offset) (*(int *)((char *)(def) + (offset)))

// The definitions of the objects are 0x7b8 bytes (g_ObjDefs, 0x87a7c8);
// object.h's OBJDEF names only the first 0x798.
#define OBJDEFSIZE 0x7b8
#define OBJDEFAT(i) ((OBJDEF *)((char *)g_ObjDefs + (i) * OBJDEFSIZE))

// A font (0x0c bytes; g_Fonts, 0x95b9b0: the small and big Arial fonts
// and the Impact fonts of 22 and 38 points).
struct FONT {
    int unknown00[3];
};

// A picture that is loaded from a file (0x2c bytes).
struct IMAGE {
    char unknown00[0x20];
    short width;                                // +0x20
    short height;                               // +0x22
    char unknown24[0x28 - 0x24];
    void *data;                                 // +0x28
};

// A view of the world to render (0x40 bytes).
struct CAMERA {
    int unknown00;
    int pos[3];                                 // +0x04
    int yaw;                                    // +0x10
    int pitch;                                  // +0x14
    int roll;                                   // +0x18
    int width;                                  // +0x1c
    int height;                                 // +0x20
    int left;                                   // +0x24
    int top;                                    // +0x28
    int right;                                  // +0x2c
    int bottom;                                 // +0x30
    int unknown34[2];
    int fov;                                    // +0x3c, 16.16 degrees
};

// The view that the menus and the HUD draw in (g_Viewport, 0x9f72c0).
struct VIEWPORT {
    int width;                                  // +0x00
};

// A color of the graphics library (0x00rrggbb), given by value.
struct GCOLOR {
    unsigned int rgb;
    GCOLOR(unsigned int c) { rgb = c; }
};

// A block of tagged data (a tag, a size, the data; mutex.cpp's methods).
struct DATABLOCK {
    char *Data(void);                           // 0x446910
    int Length(void);                           // 0x446920
    void Reset(int a);                          // 0x446930
    void Write(void *data, int size);           // 0x446ad0
    void Size(int size);                        // 0x446bb0
    void Tag(char *tag);                        // 0x446bd0
};

// An entry of a list of names and ids; the last entry has no name.
struct IDNAME {
    int id;
    char *name;
};

// An entry of a SORTLIST (0x10 bytes).
struct SORTENTRY {
    int key;
    int a, b, c;
};

// A list of entries that is sorted by their keys (sortlist.cpp); the
// entries follow the header in the same block.
struct SORTLIST {
    int max;                                    // +0x00
    SORTENTRY *entries;                         // +0x04
    int count;                                  // +0x08

    SORTENTRY *Add(int key, int a, int b, int c);
    void Clear(void);
    void Sort(void);
    void SortDown(void);
};

#endif
