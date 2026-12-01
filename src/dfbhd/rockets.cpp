// rockets.cpp -- the AI of the vehicles with rockets (SIDEWINDER,
// STINGER, AI_ROCKET, AI_LAW, %s.aip).
// Reconstructed for dfsrc from dfbhd.exe (0x4545a0..0x455050).

#include <string.h>
#include "dialog.h"

extern VECTOR g_EyePos;                                      // 0x715934
extern int g_Frame;                                          // 0x9f374c

extern "C" {
void Unknown454870(OBJECT *obj, int a, int b);               // 0x454870
void Unknown454a70(OBJECT *obj);                             // 0x454a70
void Unknown454cd0(OBJECT *obj, int a, int b);               // 0x454cd0
void PointEffects(OBJECT *obj, MODEL *model, char *name, int particle); // 0x454eb0
void TransformDir(MATRIX *m, VECTOR *in, VECTOR *out);       // 0x560240
}

// 0x454850
void Call454870(OBJECT *obj, int a, int b)
{
    Unknown454870(obj, a, b);
}

// 0x454a50
void Call454a70(OBJECT *obj)
{
    Unknown454a70(obj);
}

// 0x454cb0
void Call454cd0(OBJECT *obj, int a, int b)
{
    Unknown454cd0(obj, a, b);
}

// 0x454eb0: starts the effect particle at the user points with the name
// name of a model of obj, when obj is near the eye (75 units; 150 in one
// frame of four).
void PointEffects(OBJECT *obj, MODEL *model, char *name, int particle)
{
    int range;
    VECTOR v;
    PARTICLE p;
    MATRIX m;
    char *pt;
    int i;
    int dx;
    int dy;

    if (!model)
        return;
    memset(&p, 0, sizeof(p));
    pt = (char *)model->points;
    range = (g_Frame & 3) ? 0x12c0000 : 0x2580000;
    dx = obj->pos.x - g_EyePos.x;
    dy = obj->pos.y - g_EyePos.y;
    if (Distance(abs(dx), abs(dy), 0) > range)
        return;
    if (obj->unknown12c)
        PlaceMatrixEx(&m, &obj->place, obj->unknown12c);
    else if (obj->def && obj->def->unknown184)
        PlaceMatrixEx(&m, &obj->place, obj->def->unknown184);
    else
        PlaceMatrix(&m, &obj->place);
    memset(&p, 0, sizeof(p));
    p.particle = particle;
    for (i = 0; i < model->numpoints; i++, pt += 0x30) {
        if (_stricmp(pt + 0x20, name))
            continue;
        v.x = ((VECTOR *)pt)->x;
        v.y = ((VECTOR *)pt)->y;
        v.z = ((VECTOR *)pt)->z;
        TransformPoint(&m, &v, &v);
        p.pos.x = v.x;
        p.pos.y = v.y;
        p.pos.z = v.z;
        v.x = ((VECTOR *)(pt + 0xc))->x;
        v.y = ((VECTOR *)(pt + 0xc))->y;
        v.z = ((VECTOR *)(pt + 0xc))->z;
        TransformDir(&m, &v, &v);
        p.dir.x = v.x;
        p.dir.y = v.y;
        p.dir.z = v.z;
        p.type = 2;
        p.target = obj;
        SpawnParticle(&p, 0);
    }
}
