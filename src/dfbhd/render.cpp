// render.cpp -- the lists of the things to draw: the objects of the
// world, the planes of the clip (render_TOC, render_VPT) and the items of
// the render.
// Reconstructed for dfsrc from dfbhd.exe (0x521600..0x526f80).

#include <stdlib.h>
#include <string.h>
#include "render.h"

// An item of the render (0x88 bytes, at 0xdef320).
struct RITEM {
    int a;                                      // +0x00
    int time;                                   // +0x04
    VECTOR min;                                 // +0x08
    VECTOR max;                                 // +0x14
    VECTOR pos;                                 // +0x20
    MATRIX m;                                   // +0x2c
    int b;                                      // +0x6c
    int c;                                      // +0x70
    int c3;                                     // +0x74, c * 3
    int radius;                                 // +0x78
    int d;                                      // +0x7c
    int unknown80;                              // +0x80
    int unknown84;                              // +0x84
};

D3DXMATRIX g_RenderView;                                     // (an empty constructor, 0x521600)
D3DXMATRIX g_RenderProj;                                     // (an empty constructor, 0x521610)
RITEM g_RenderItems[0x80];                                   // 0xdef320
int g_NumRenderItems2;                                       // 0xdf3720
int g_NumRenderItems;                                        // 0xdf3724
int g_ObjectMasks[0x4b1];                                    // 0xdc3e54

extern OBJECT *g_Player;                                     // 0x96c290
extern OBJECT *g_Objects2;                                   // 0x715908
extern int g_7f2dd4;                                         // 0x7f2dd4
extern int g_Frame;                                          // 0x9f374c
extern int g_WaterLevel;                                     // 0xb63374
extern int g_NumObjects2;                                    // 0x683f14

// A part of a model (0x3c bytes; MODEL +0xd0 counts them, +0xd4 points to
// them): +0x00 is its kind.
#define MODELNUMPARTS(m) (*(int *)((char *)(m) + 0xd0))
#define MODELPARTS(m) (*(char **)((char *)(m) + 0xd4))
#define OBJBYTE(o, off) (*((char *)(o) + (off)))
extern int g_Detail;                                         // 0x9f20c0
extern D3DXMATRIX g_b808c8;                                  // 0xb808c8

D3DXMATRIX g_ReflectMatrix;                                  // 0xd96918
int g_Reflecting;                                            // 0xd96868

extern "C" {
void Unknown4fd330(void);                                    // 0x4fd330 (render1.h)
void FlushObjects(void);                                     // 0x4f9e40 (render1.h)
void FindHulls(void);                                        // 0x4f3a30 (render1.h)
void DrawHulls(void);                                        // 0x4f3cf0 (render1.h)
D3DXMATRIX *FMulMatrix(D3DXMATRIX *a, D3DXMATRIX *b);        // 0x55d780 (fixmath.cpp)
void DrawParticles(void);                                    // 0x55cac0 (ptlfiles.cpp)
void Unknown5244a0(void);                                    // 0x5244a0
void Unknown523810(void);                                    // 0x523810
void Unknown523690(void);                                    // 0x523690
void FPlaceMatrix(D3DXMATRIX *m, PLACE *place);              // 0x55db60 (fixmath.cpp)
void Unknown524670(void);                                    // 0x524670
void Unknown4fcbf0(MODEL *model, D3DXMATRIX *m);             // 0x4fcbf0 (P9)
int Unknown540c80(int x, int y, int z);                      // 0x540c80 (P11)
void Unknown524200(OBJECT *obj, int light);                  // 0x524200
void Unknown523450(void);                                    // 0x523450
void Unknown523c30(void);                                    // 0x523c30
void Unknown50de30(int a);                                   // 0x50de30 (lights.cpp)
}

#define OBJHELD(obj) (*(unsigned int *)((char *)(obj) + 0x234))

// 0x5220c0: draws the player when he is in or on obj.
void DrawPlayerIn(OBJECT *obj)
{
    int saved = g_7f2dd4;

    g_7f2dd4 = 0;
    if (g_Player->carrier == obj
        || (OBJHELD(g_Player) && &g_Objects2[OBJHELD(g_Player) >> 20] == obj))
        DrawObject(g_Player, 0xc80000, 0);
    g_7f2dd4 = saved;
}

// 0x523370
void PrepareRender(void)
{
    Unknown523690();
    Unknown523450();
    MarkVehicleParts();
}

// 0x523380: which kinds of parts (1, 2, 5) the models of the vehicles
// have.
void MarkVehicleParts(void)
{
    int i, j;
    OBJECT *o;
    MODEL *m;
    char *p;

    for (i = 0; i < g_NumObjects2; i++) {
        o = &g_Objects2[i];
        if (o->used && o->def && o->def->category == 5 && o->model && MODELPARTS(o->model)) {
            m = o->model;
            OBJBYTE(o, 0x1e4) = 0;
            OBJBYTE(o, 0x1e5) = 0;
            OBJBYTE(o, 0x1e6) = 0;
            OBJBYTE(o, 0x1e7) = 0;
            for (j = 0; j < MODELNUMPARTS(m); j++) {
                p = MODELPARTS(m) + j * 0x3c;
                if (*p == 2)
                    OBJBYTE(o, 0x1e5) = 1;
                if (*p == 5)
                    OBJBYTE(o, 0x1e6) = 1;
                if (*p == 1)
                    OBJBYTE(o, 0x1e4) = 1;
            }
        }
    }
}

// 0x523b50: the lights of obj: those of the vehicle that holds it, or
// those of its place.
// near: the registers of the arguments of 0x540c80 and of the last sum.
void SetObjectLights(OBJECT *obj)
{
    OBJECT *c;
    MODEL *m;
    VECTOR min, max;
    D3DXMATRIX mat;

    if (OBJHELD(obj)) {
        int part;

        c = &g_Objects2[OBJHELD(obj) >> 20];
        m = c->model;
        part = (OBJHELD(obj) >> 12) & 0x1f;
        if (m) {
            FPlaceMatrix(&mat, &c->place);
            Unknown524670();
            Unknown4fcbf0(m, &mat);
            SetLightView((int)c, part);
        }
    } else {
        Unknown524200(obj, Unknown540c80(obj->pos.x, obj->pos.y, obj->pos.z));
        SetLightView(0, 0);
    }
    min.x = obj->pos.x - obj->radius;
    min.y = obj->pos.y - obj->radius;
    min.z = obj->pos.z - obj->radius;
    max.x = obj->pos.x + obj->radius;
    max.y = obj->pos.y + obj->radius;
    max.z = obj->pos.z + obj->radius;
    SetBoxLights(&min, &max);
}

// 0x5240b0 (near: the order of the stores of the corners): a quad over the whole view in the colour color; mode
// selects the blend (0: material 3, 1 and 2: material 2).
void DrawViewQuad(int a, int b, int c, DWORD color, int mode)
{
    static GVERTEX v[4];
    RECT r;

    Ghw_GetViewport(&r);
    v[2].x = v[0].x = (float)r.left;
    v[1].y = v[0].y = (float)r.top;
    v[1].x = v[3].x = (float)r.right;
    v[3].y = v[2].y = (float)r.bottom;
    v[0].z = v[1].z = v[2].z = v[3].z = 0.5f;
    v[0].rhw = v[1].rhw = v[2].rhw = v[3].rhw = 1.0f;
    v[0].diffuse = v[1].diffuse = v[2].diffuse = v[3].diffuse = color;
    v[0].specular = v[1].specular = v[2].specular = v[3].specular = 0;
    switch (mode) {
    case 0:
        Ghw_SelectMaterial(Ghw_GetMaterial(3), 0x300000);
        break;
    case 1:
        Ghw_SelectMaterial(Ghw_GetMaterial(2), 0x300000);
        break;
    case 2:
        Ghw_SelectMaterial(Ghw_GetMaterial(2), 0x300000);
        break;
    }
    Ghw_DrawPrimitive(D3DPT_TRIANGLESTRIP, v, 4);
}

// 0x524b50: the world in the water, upside down.
// near: retail puts a push and two stores before the float subtraction.
void DrawReflection(void)
{
    Unknown4fd330();
    Unknown5244a0();
    memset(&g_ReflectMatrix, 0, sizeof(g_ReflectMatrix));
    g_ReflectMatrix._11 = 0;
    g_ReflectMatrix._21 = 1.0f;
    g_ReflectMatrix._41 = 0.5f - g_WaterLevel * (1.0f / 65536.0f);
    g_ReflectMatrix._31 = 0;
    g_ReflectMatrix._44 = 1.0f;
    g_ReflectMatrix = *FMulMatrix(&g_b808c8, &g_ReflectMatrix);
    g_Reflecting = 1;
    Unknown523810();
    Unknown523c30();
    FlushObjects();
    if (g_Detail >= 3) {
        FindHulls();
        Nothing();
        DrawHulls();
        DrawParticles();
        FlushObjects();
        Unknown50de30(1);
    }
}

// 0x524c10: not 0 when the bit of the object is set (and for an object
// out of the table).
int ObjectMask(OBJECT *obj, int bit)
{
    int i = obj - g_Objects2;

    if (i < 0)
        return 1;
    if (i > 0x4b0)
        return 1;
    return (g_ObjectMasks[i] & (1 << bit)) != 0;
}

// 0x526060
void ClearRenderItems(void)
{
    g_NumRenderItems = 0;
    g_NumRenderItems2 = 0;
}

// 0x526070
int AddRenderItem(int a, int b, int c, int d)
{
    RITEM *p = &g_RenderItems[g_NumRenderItems++];

    memset(p, 0, sizeof(RITEM));
    p->a = a;
    p->c = c;
    p->b = b;
    p->c3 = c * 3;
    p->d = d;
    p->time = g_Frame;
    p->unknown80 = 0;
    p->unknown84 = 0;
    return (p - g_RenderItems) | 0x8000;
}

// 0x5260f0: moves the item id (that a made) to the matrix m.
// near: the registers of the last sum and the place of a store.
void MoveRenderItem(int id, int a, MATRIX *m, int radius, int d)
{
    int i = id & 0x7fff;
    RITEM *p = &g_RenderItems[i];
    int r;

    if (i < g_NumRenderItems && p->a == a) {
        p->m = *m;
        p->radius = radius;
        p->pos.x = m->m[3];
        p->pos.y = m->m[7];
        p->pos.z = m->m[11];
        p->min.x = p->pos.x - p->c3 - radius;
        r = p->c3 + radius;
        p->max.x = p->pos.x + r;
        p->min.y = p->pos.y - p->c3 - radius;
        p->max.y = p->pos.y + r;
        p->min.z = p->pos.z - p->c3 - radius;
        p->max.z = r + p->pos.z;
        p->d = d;
        p->time = g_Frame;
    }
}

// The integer square root, rounded by the FPU (objtype.h's ISqrt).
inline int RenderSqrt(int n)
{
    __asm {
        fild n
        fsqrt
        fistp n
    }
    return n;
}

// 0x526b00: the item of the render (an id: index | 0x8000) whose box holds
// p and whose centre is the nearest, within its range (c3); 0 if none.
int FindRenderItem(VECTOR *p)
{
    unsigned int best = 0xffffffff;
    RITEM *found = 0;
    int i;
    RITEM *r;
    VECTOR v;

    if (g_NumRenderItems2)
        return g_NumRenderItems2;
    for (i = 0, r = g_RenderItems; i < g_NumRenderItems; i++, r++) {
        if (r->d >= 0x2000 && r->d
            && p->x >= r->min.x && p->y >= r->min.y && p->z >= r->min.z
            && p->x <= r->max.x && p->y <= r->max.y && p->z <= r->max.z) {
            v.x = r->pos.x - p->x;
            v.y = r->pos.y - p->y;
            v.z = r->pos.z - p->z;
            {
                unsigned int d = RenderSqrt(FixedMul22(v.x, v.x) + FixedMul22(v.y, v.y) + FixedMul22(v.z, v.z)) << 11;

                if (d < (unsigned int)r->c3 && d < best) {
                    best = d;
                    found = r;
                }
            }
        }
    }
    if (found)
        return (found - g_RenderItems) | 0x8000;
    return 0;
}

// 0x526c30: the item of the render nearest to p within range (not below
// p, and in the cone of its size); 0 if none.
RITEM *FindRenderItemNear(VECTOR *p, int range)
{
    RITEM *found = 0;
    int i;
    RITEM *r;
    int dx, dy, dz;
    int d;

    for (i = 0, r = g_RenderItems; i < g_NumRenderItems; i++, r++) {
        if (r->d >= 0x2000) {
            dx = abs(r->pos.x - p->x);
            if (dx <= range) {
                dy = abs(r->pos.y - p->y);
                if (dy <= range) {
                    dz = (r->pos.z - p->z) >> 1;
                    if (dz >= 0 && dz <= FixedMul(r->d, range)) {
                        d = RenderSqrt(FixedMul22(dx, dx) + FixedMul22(dy, dy) + FixedMul22(dz, dz)) << 11;
                        if (d < range) {
                            range = d;
                            found = r;
                        }
                    }
                }
            }
        }
    }
    return found;
}
