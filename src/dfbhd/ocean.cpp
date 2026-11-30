// ocean.cpp -- the marks of the objects on the map (0x200), the sea and
// the sky that it reflects (ps.1.1 texm, sky1/sky2, w2a/w2b): its target,
// its vertex buffer and its draw.
// Reconstructed for dfsrc from dfbhd.exe (0x51de90..0x521600).

#include <string.h>
#include "render.h"

// A mark of an object (0x2c bytes).
struct MARK {
    int id;                                     // +0x00, -1: free
    char unknown04[0x1c - 0x04];
    int color;                                  // +0x1c
    unsigned char kind;                         // +0x20
    char unknown21[0x24 - 0x21];
    int time;                                   // +0x24
    char unknown28[0x2c - 0x28];
};

D3DXMATRIX g_OceanMatrix;                                    // (an empty constructor, 0x51de90)
MARK g_Marks[0x200];                                         // 0xd068f8
GVertexBuffer g_OceanVB;                                     // 0xd787e8
GTarget *g_OceanTarget;                                      // 0xd96848
int g_OceanSize;                                             // 0xd9684c
GTexture *g_OceanTex[2];                                     // 0xd96810, 0xd96818
GMaterial *g_OceanMat[2];                                    // 0xd96814, 0xd9681c
GTexture *g_OceanWaveTex;                                    // 0xd96824
int g_OceanWaveOwned;                                        // 0xd96828
GMaterial *g_OceanMats[3];                                   // 0xd9682c..0xd96834
DWORD g_OceanShader;                                         // 0xd96850

extern int g_ShotFlags;                                      // 0x95b9e8
extern OBJECT *g_Objects;                                    // 0x715900

extern "C" {
void FlushHudPrims(void);                                    // 0x506750 (hud.h)
void DrawObjMark(OBJECT *obj, int a, int b, int c, int d, int e, int f, int color, int kind); // 0x506f00 (P9)
}

#define MODELD4(m) (*(int *)((char *)(m) + 0xd4))
extern PLACE g_7f2dd8;                                       // 0x7f2dd8, the camera

// 0x51dea0: the marks of the objects on the map: those of 256..511 on
// the vehicles first, then the others, then those of 0..255.
// near: retail keeps d and e in registers (and the counters of the last
// loops in the slot of e); we keep e and f.
void DrawMarks(int a, int b, int c, int d, int e, int f)
{
    MARK *m;
    OBJECT *o;
    int i;

    m = &g_Marks[0x100];
    for (i = 0; i < 0x100; i++, m++) {
        if (m->id != -1) {
            o = &g_Objects[m->id];
            if (o && o->def && o->def->category == 5 && o->model && MODELD4(o->model))
                DrawObjMark(o, a, b, c, d, e - o->yaw, f, m->color, m->kind);
        }
    }
    FlushHudPrims();
    {
        int n;

        m = &g_Marks[0x100];
        for (n = 0; n < 0x100; n++, m++) {
            if (m->id != -1) {
                o = &g_Objects[m->id];
                if (o && o->model && ((o->def && o->def->category != 5) || !MODELD4(o->model)))
                    DrawObjMark(o, a, b, c, d, e - o->yaw, f, m->color, m->kind);
            }
        }
    }
    {
        int n;

        m = g_Marks;
        for (n = 0; n < 0x100; n++, m++) {
            if (m->id != -1) {
                o = &g_Objects[m->id];
                if (o && o->model)
                    DrawObjMark(o, a, b, c, d, e - o->yaw, f, m->color, m->kind);
            }
        }
    }
    FlushHudPrims();
}

// 0x51e030: counts down the time of the marks (of the first 256 only).
void UpdateMarks(int dt)
{
    MARK *m = g_Marks;
    int i;

    for (i = 0; i < 0x100; i++, m++) {
        if (m->id != -1) {
            m->time -= dt;
            if (m->time <= 0)
                m->id = -1;
        }
    }
}

// 0x51e070
void ClearMarks(void)
{
    MARK *m = g_Marks;
    int i;

    memset(m, 0, sizeof(g_Marks));
    for (i = 0; i < 0x200; i++, m++)
        m->id = -1;
}

// 0x51ea30: the target of the reflection: 256 or 512 pixels.
void CreateOceanTarget(void)
{
    g_OceanSize = g_ShotFlags ? 0x200 : 0x100;
    g_OceanTarget = GTarget_New(g_OceanSize, g_OceanSize);
    // 0x5b2560 is GMaterial::SetMode (folded with the method of the
    // targets).
    ((GMaterial *)g_OceanTarget)->SetMode(1);
}

// 0x51ea70: frees the materials, the textures and the pixel shader of
// the sea.
void FreeOceanMaterials(void)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();

    if (g_OceanMat[0]) {
        Ghw_DestroyMaterial(g_OceanMat[0]);
        g_OceanMat[0] = 0;
    }
    if (g_OceanMat[1]) {
        Ghw_DestroyMaterial(g_OceanMat[1]);
        g_OceanMat[1] = 0;
    }
    if (g_OceanMats[0]) {
        Ghw_DestroyMaterial(g_OceanMats[0]);
        g_OceanMats[0] = 0;
    }
    if (g_OceanMats[1]) {
        Ghw_DestroyMaterial(g_OceanMats[1]);
        g_OceanMats[1] = 0;
    }
    if (g_OceanMats[2]) {
        Ghw_DestroyMaterial(g_OceanMats[2]);
        g_OceanMats[2] = 0;
    }
    if (g_OceanTex[0]) {
        Ghw_DestroyTexture(g_OceanTex[0]);
        g_OceanTex[0] = 0;
    }
    if (g_OceanTex[1]) {
        Ghw_DestroyTexture(g_OceanTex[1]);
        g_OceanTex[1] = 0;
    }
    if (g_OceanWaveOwned || g_OceanWaveTex) {
        Ghw_DestroyTexture(g_OceanWaveTex);
        g_OceanWaveTex = 0;
    }
    if (g_OceanShader) {
        dev->DeletePixelShader(g_OceanShader);
        g_OceanShader = 0;
    }
}

// 0x51eb60
void FreeOceanTarget(void)
{
    if (g_OceanTarget) {
        GTarget_Delete(g_OceanTarget);
        g_OceanTarget = 0;
    }
}

// 0x51eb80
void FreeOceanVB(void)
{
    g_OceanVB.Free();
}

// 0x51eb90
void InitOceanVB(void)
{
    g_OceanVB.Init(0x1404c4, 0x40, 1000);
}

// 0x520f80: draws the sea from the camera.
void DrawOcean(void)
{
    PLACE p;

    p.pos.x = g_7f2dd8.pos.x;
    p.pos.y = g_7f2dd8.pos.y;
    p.pos.z = g_7f2dd8.pos.z;
    p.angle.x = g_7f2dd8.angle.x;
    p.angle.y = g_7f2dd8.angle.y;
    p.angle.z = g_7f2dd8.angle.z;
    DrawOceanFrom(&p);
}
