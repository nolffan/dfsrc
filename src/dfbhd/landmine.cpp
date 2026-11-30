// landmine.cpp -- the land mines ("lndm"): the mines of a mine field (the
// user points "smlmarked", "small", "lrgmarked", "large" of its model, 14
// at most), their state in the saved games, the clearing of a field, and
// the test for a satchel charge in an area.
// Reconstructed for dfsrc from dfbhd.exe (0x4d4e00..0x4d5ea0; the
// `marker.cpp` row of the first map). The name of the file is ours; its
// boundaries are not proven (the literals "large".."smlmarked" are its
// own).

#include <string.h>
#include "object.h"
#include "ammodef.h"
#include "script.h"
#include "game.h"

// The state of a mine field (OBJECT+0x18c, 0x78 bytes).
struct MINEFIELD {
    int ammo;                                   // +0x00, "LANDMINE"
    int ammo2;                                  // +0x04, "EXPLOSV"
    char unknown08[0x5c - 0x08];
    char armed[14];                             // +0x5c, by mine
    char unknown6a[0x78 - 0x6a];
};
#define MINES(obj) ((MINEFIELD *)((char *)(obj) + 0x18c))

// The save and the load of the state of an object (the fourth function
// of an object type).
struct OBJIO {
    int unknown00;
    int unknown04;
    char *end;                                  // +0x08
    char *p;                                    // +0x0c
    OBJECT *obj;                                // +0x10
    int op;                                     // +0x14, 1: save, 2: load
    int kind;                                   // +0x18
};

void LndmInit(OBJECT *obj, int event, int arg);
void LndmUpdate(OBJECT *obj, int event, int arg);
int LndmFn4(OBJIO *io);
int LndmFn2(OBJECT *obj, int event, int arg);

extern "C" {
void ClearMineField(OBJECT *obj);
int SatchelInArea(int *args);
void FreeObject(OBJECT *obj);                                // 0x4418b0
}

extern AMMODEF *g_AmmoDefs;                                  // 0x683ee8
extern AMMODEF *g_Satchel;                                   // 0xa1150c (weapon.cpp)
extern AREA g_Areas[128];                                    // 0x70dde8

// 0x4d5420: the save (op 1) and the load (op 2) of the armed mines.
// near: retail puts the return of -1 after the cases and keeps the write
// pointer in edi.
int LndmFn4(OBJIO *io)
{
    MINEFIELD *f;
    int mask;
    int i;

    f = MINES(io->obj);
    mask = 0;
    switch (io->op) {
    case 2:
        if (io->kind >= 11 && io->kind <= 12) {
            io->p += 2;
            mask = ((short *)io->p)[-1];
            for (i = 0; i < 14; i++)
                if (!(mask & 1 << i))
                    f->armed[i] = 0;
        }
        return 0;
    case 1:
        for (i = 0; i < 14; i++)
            if (f->armed[i] > 0)
                mask |= 1 << i;
        if (io->kind >= 11 && io->kind <= 12) {
            io->p += 2;
            if (io->p < io->end)
                ((short *)io->p)[-1] = mask;
        }
        return 0;
    }
    return -1;
}

// 0x4d54d0: the ammunition of the mines (OBJDEF+0x519, +0x539).
// near: retail loads obj before the test of arg.
int LndmFn2(OBJECT *obj, int event, int arg)
{
    if (!arg) {
        if (*((char *)obj->def + 0x519))
            MINES(obj)->ammo = FindAmmoDef((char *)obj->def + 0x519);
        if (*((char *)obj->def + 0x539))
            MINES(obj)->ammo2 = FindAmmoDef((char *)obj->def + 0x539);
    }
    return 0;
}

// 0x4d5530: the mines of the field of obj (OBJECT+0x285) are taken away.
void ClearMineField(OBJECT *obj)
{
    char field;
    OBJECT *o;
    int i;

    field = OBJCHAR(obj, 0x285);
    o = g_ObjectsB;
    for (i = 0; i < g_NumObjectsB; i++, o++) {
        if (obj != o && OBJCHAR(o, 0x285) == field && (o->def->flags & 0x20))
            FreeObject(o);
    }
    OBJCHAR(obj, 0x285) = 0;
}

// 0x4d5590: is there a satchel charge in the area args[3]? (without the
// flag 2, the area has no limits of height)
int SatchelInArea(int *args)
{
    AREA *a;
    int x1, x2, y1, y2, z1, z2;
    OBJECT *o;
    int i;

    a = &g_Areas[args[3]];
    x1 = a->x1;
    x2 = a->x2;
    y1 = a->y1;
    y2 = a->y2;
    if (!(a->unknown1c & 2)) {
        z1 = 0xc0000000;
        z2 = 0x40000000;
    } else {
        z1 = a->z1;
        z2 = a->z2;
    }
    o = g_ObjectsB;
    for (i = 0; i < g_NumObjectsB; i++, o++) {
        if (o->used && &g_AmmoDefs[OBJFIELD(o, 0x16c)] == g_Satchel
            && o->pos.x >= x1 && o->pos.x <= x2
            && o->pos.y >= y1 && o->pos.y <= y2
            && o->pos.z >= z1 && o->pos.z <= z2)
            return 1;
    }
    return 0;
}
