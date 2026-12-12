// landmine.cpp -- the land mines ("lndm"): the mines of a mine field (the
// user points "smlmarked", "small", "lrgmarked", "large" of its model, 14
// at most), their state in the saved games, the clearing of a field, and
// the test for a satchel charge in an area.
// Reconstructed for dfsrc from dfbhd.exe (0x4d4cd0..0x4d5ea0; the
// `marker.cpp` row of the first map). The name of the file is ours; its
// boundaries are not proven (the literals "large".."smlmarked" are its
// own; the draw of the mines 0x4d4cd0 is put here for its subject).

#include <stdlib.h>
#include <string.h>
#include "world.h"
#include "ammodef.h"
#include "script.h"
#include "game.h"

// The state of a mine field (OBJECT+0x18c, 0x78 bytes).
struct MINEFIELD {
    int ammo;                                   // +0x00, "LANDMINE"
    int ammo2;                                  // +0x04, "EXPLOSV"
    short x[14];                                // +0x08, the places of the mines
    short y[14];                                // +0x24 (from the object, >> 8)
    short z[14];                                // +0x40
    char armed[14];                             // +0x5c, by mine (1, 3: drawn)
    signed char angle[14];                      // +0x6a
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
void DrawLndm(GMODEL *model, int unused, OBJECT *obj, int lod);
void FMatrixFrom(FMATRIX *m, MATRIX *from);                  // 0x55d400 (fixmath.cpp)
void DrawModels(GMODEL *model, FMATRIX *m);                  // 0x4ffb20
void DrawModels2(GMODEL *model, FMATRIX *m);                 // 0x4ffba0
void ClearMineField(OBJECT *obj);
int SatchelInArea(int *args);
void FreeObject(OBJECT *obj);                                // 0x4418b0
int RandomC(void);                                           // 0x55e7d0 (fixmath.cpp)
}

extern OBJECT *g_Objects;                                   // 0x715900
extern AMMODEF *g_AmmoDefs;                                  // 0x683ee8
extern AMMODEF *g_Satchel;                                   // 0xa1150c (weapon.cpp)
extern AREA g_Areas[128];                                    // 0x70dde8
extern FMATRIX g_DrawMatrices[50];                           // 0x96d208 (effects.cpp)

// 0x4d4cd0 ("lndm"): the draw of the mines of a field: each mine that is
// armed (1: the model at OBJECT+0x30, 3: the one at +0x2c; lod: the model
// of that detail), at its place and turned by its angle.
void DrawLndm(GMODEL *model, int unused, OBJECT *obj, int lod)
{
    GMODEL *gm;
    char *models;
    int i;
    int j;
    MATRIX m;
    FMATRIX fm;
    MINEFIELD *f;

    f = MINES(obj);
    for (i = 0; i < 14; i++) {
        if (f->armed[i] == 1 && (models = FIELD(obj, 0x30, char *)) != 0
            || f->armed[i] == 3 && (models = FIELD(obj, 0x2c, char *)) != 0) {
            gm = FIELD(models, 0x90 + lod * 4, GMODEL *);
            if (gm) {
                m = *OBJMATRIX(obj);
                m.m[3] += f->x[i] << 8;
                m.m[7] += f->y[i] << 8;
                m.m[11] += f->z[i] << 8;
                RotateMatrix(&m, f->angle[i] << 26, (f->angle[i] << 24) >> 4, 0);
                FMatrixFrom(&fm, &m);
                for (j = 0; j < gm->numparts; j++)
                    g_DrawMatrices[j] = fm;
                if (gm->flags & 1)
                    DrawModels2(gm, g_DrawMatrices);
                else
                    DrawModels(gm, g_DrawMatrices);
            }
        }
    }
}

// 0x4d4e00: the start of a mine field: its matrix, its ammunition
// (OBJDEF+0x519, +0x539) and a mine at each user point "smlmarked" (1),
// "small" (2), "lrgmarked" (3) or "large" (4) of its model, 14 at most,
// on the ground, with a random angle.
void LndmInit(OBJECT *obj, int event, int arg)
{
    OBJDEF *def;
    MINEFIELD *f;
    MODEL *model;
    int n;
    USERPOINT *pt;
    int i;
    char kind;
    MATRIX m;

    def = obj->def;
    f = MINES(obj);
    if (obj->unknown12c)
        PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->unknown12c);
    else if (def && FIELD(def, 0x184, int))
        PlaceMatrixEx(OBJMATRIX(obj), &obj->place, FIELD(def, 0x184, int));
    else
        PlaceMatrix(OBJMATRIX(obj), &obj->place);
    obj->flags |= 0x80000;
    memset(f, 0, sizeof(MINEFIELD));
    model = obj->model;
    if (!model)
        return;
    FIELD(obj, 0x218, int) = OBJINDEX(obj) + 7;
    if (FIELD(def, 0x519, char))
        f->ammo = FindAmmoDef((char *)def + 0x519);
    if (FIELD(def, 0x539, char))
        f->ammo2 = FindAmmoDef((char *)def + 0x539);
    n = 0;
    pt = model->points;
    for (i = 0; i < model->numpoints; i++, pt++) {
        kind = 0;
        if (!_stricmp(pt->name, "smlmarked"))
            kind = 1;
        if (!_stricmp(pt->name, "small"))
            kind = 2;
        if (!_stricmp(pt->name, "lrgmarked"))
            kind = 3;
        if (!_stricmp(pt->name, "large"))
            kind = 4;
        if (kind) {
            f->armed[n] = kind;
            PartPointMatrix(&m, OBJMATRIX(obj), obj, (PARTPOINT *)pt, (GMODELINST *)model);
            m.m[11] = GroundHeight(m.m[3], m.m[7]);
            f->x[n] = (short)((m.m[3] - obj->pos.x) >> 8);
            f->y[n] = (short)((m.m[7] - obj->pos.y) >> 8);
            f->z[n] = (short)((m.m[11] - obj->pos.z) >> 8);
            f->angle[n] = (signed char)RandomC();
            n++;
        }
        if (n == 14)
            break;
    }
    obj->flags |= 0x20000000;
}

extern "C" {
int Distance(int adx, int ady, int adz);                     // 0x55e6a0
int DropHeight(VECTOR *pos, OBJECT *obj, int *out, int c);   // 0x472290 (bms.cpp)
void ShotEffects(PLACE *pl, OBJECT *obj, int ammo);          // 0x4c95c0 (weapon.cpp)
}
extern int g_NumObjects;                                     // 0x683f10

// 0x4d5030: the frame of a mine field: the field goes when it has no
// armed mine; in a game on the server, a mine goes off (the ammunition
// of its kind) when a soldier (by his stance) or a vehicle (OBJDEF+0x38
// is 1, on the ground) comes in 0.75 m of it.
// near: registers and stack slots (retail keeps the count of the mines in
// esi in the first loop).
void LndmUpdate(OBJECT *obj, int event, int arg)
{
    int i;
    int j;
    char c;
    int n;
    OBJECT *o;
    int prone;
    int x, y, z;
    int crouch;
    MINEFIELD *f;
    VECTOR pos[14];
    char idx[14];

    f = MINES(obj);
    n = 0;
    for (i = 0; i < 14; i++) {
        c = f->armed[i];
        if (c > 0) {
            pos[n].x = (f->x[i] << 8) + OBJMATRIX(obj)->m[3];
            pos[n].y = (f->y[i] << 8) + OBJMATRIX(obj)->m[7];
            pos[n].z = (f->z[i] << 8) + OBJMATRIX(obj)->m[11];
            idx[n++] = i + 1;
        }
    }
    if (!n) {
        FreeObject(obj);
        return;
    }
    if (!g_IsHost) {
        obj->delay = 0x3e;
        return;
    }
    obj->delay = 2;
    o = g_Objects;
    for (i = 0; i < g_NumObjects; i++, o++) {
        if (!o->used || (o->flags & 2))
            continue;
        if (Distance(abs(o->pos.x - obj->pos.x), abs(o->pos.y - obj->pos.y), abs(o->pos.z - obj->pos.z)) > obj->radius)
            continue;
        prone = OBJFIELD(o, 0x100) & 0x40;
        crouch = OBJFIELD(o, 0x100) & 0x20;
        for (j = 0; j < n; j++) {
            c = idx[j];
            if (!c || (c & 0x80))
                continue;
            x = o->pos.x;
            y = o->pos.y;
            z = o->pos.z;
            if (crouch) {
                if (prone)
                    z -= 0x8000;
            } else if (prone)
                z -= 0x8000;
            else
                z -= 0x10000;
            if (Distance(abs(x - pos[j].x), abs(y - pos[j].y), abs(z - pos[j].z)) < 0xc000)
                idx[j] = c | 0x80;
        }
    }
    o = g_ObjectsB;
    for (i = 0; i < g_NumObjectsB; i++, o++) {
        if (!o->used || (o->flags & 2) || !o->def || FIELD(o->def, 0x38, int) != 1)
            continue;
        if (Distance(abs(o->pos.x - obj->pos.x), abs(o->pos.y - obj->pos.y), abs(o->pos.z - obj->pos.z)) > obj->radius)
            continue;
        for (j = 0; j < n; j++) {
            c = idx[j];
            if (!c || (c & 0x80))
                continue;
            {
                VECTOR v;

                v = o->pos;
                v.z += 0x1000;
                z = DropHeight(&v, o, 0, o->flags & 0x10) + 0x8000;
                if (Distance(abs(v.x - pos[j].x), abs(v.y - pos[j].y), abs(z - pos[j].z)) < 0xc000)
                    idx[j] = c | 0x80;
            }
        }
    }
    for (j = 0; j < n; j++) {
        c = idx[j];
        if (!(c & 0x80))
            continue;
        {
            PLACE p;

            p = obj->place;
            p.pos = pos[j];
            i = (c & 0x7f) - 1;
            switch (f->armed[i]) {
            case 1:
            case 2:
                ShotEffects(&p, obj, f->ammo);
                break;
            case 3:
            case 4:
                ShotEffects(&p, obj, f->ammo2);
                break;
            }
            f->armed[i] = 0;
        }
    }
}

// 0x4d5420: the save (op 1) and the load (op 2) of the armed mines. The
// save of a kind other than 11 and 12 returns -1.
int LndmFn4(OBJIO *io)
{
    MINEFIELD *f;
    short mask;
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
            return 0;
        }
        break;
    case 1:
        for (i = 0; i < 14; i++)
            if (f->armed[i] > 0)
                mask |= 1 << i;
        if (io->kind < 11 || io->kind > 12)
            return -1;
        io->p += 2;
        if (io->p < io->end)
            ((short *)io->p)[-1] = mask;
        break;
    default:
        return -1;
    }
    return 0;
}

// 0x4d54d0: the ammunition of the mines (OBJDEF+0x519, +0x539).
int LndmFn2(OBJECT *obj, int event, int arg)
{
    MINEFIELD *m = MINES(obj);

    if (!arg) {
        if (*((char *)obj->def + 0x519))
            m->ammo = FindAmmoDef((char *)obj->def + 0x519);
        if (*((char *)obj->def + 0x539))
            m->ammo2 = FindAmmoDef((char *)obj->def + 0x539);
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
