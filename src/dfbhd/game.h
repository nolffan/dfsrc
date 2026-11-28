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

#endif
