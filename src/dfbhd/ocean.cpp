// ocean.cpp -- the marks of the objects on the map (0x200), the sea and
// the sky that it reflects (ps.1.1 texm, sky1/sky2, w2a/w2b): its target,
// its vertex buffer and its draw.
// Reconstructed for dfsrc from dfbhd.exe (0x51de90..0x521600).

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "render.h"
#include "sky.h"

// A mark of an object (0x2c bytes).
struct MARK {
    int id;                                     // +0x00, -1: free
    PLACE place;                                // +0x04
    int color;                                  // +0x1c
    unsigned char kind;                         // +0x20
    unsigned char flags;                        // +0x21
    char unknown22[0x24 - 0x22];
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
extern DWORD g_MarkColors[];                                 // 0x64b588 (P9)
extern DWORD g_MarkColors2[];                                // 0x64b5c0 (P9)
unsigned char g_OceanNoise[128 * 128];                       // 0xd6c6e8
unsigned char g_OceanWave[256];                              // 0xd786e8
unsigned char g_OceanBuf[128 * 128];                         // 0xd706e8
unsigned char g_OceanBuf2[128 * 128];                        // 0xd746e8
DWORD g_OceanBits[128 * 128];                                // 0xd4c6e8
DWORD g_OceanNormals[128 * 128];                             // 0xd5c6e8
int g_OceanPhase;                                            // 0xd96808
int g_OceanShift;                                            // 0xd96864
extern int g_Unknown9f3730;                                  // 0x9f3730, a count of frames
GMaterial *g_OceanMat3c;                                     // 0xd9683c
GMaterial *g_OceanMat40;                                     // 0xd96840
int g_SeaWaveX;                                              // 0xd96854
int g_SeaWaveY;                                              // 0xd96858
float g_SeaWaveT;                                            // 0xd9685c
int g_SeaWaveZ;                                              // 0xd96860
extern float g_64d350;                                       // 0x64d350, the depth of the sea in the fog
extern float g_64d354;                                       // 0x64d354
extern int g_Detail;                                         // 0x9f20c0 (render.cpp)
extern "C" char g_Camera[];                                  // 0x715930 (render.cpp)

extern "C" {
void FlushHudPrims(void);                                    // 0x506750 (hud.h)
void DrawObjMark(OBJECT *obj, int a, int b, int c, int d, int e, int f, int color, int kind); // 0x506f00 (P9)
int RandomB(void);                                           // 0x55e780 (fixmath.cpp)
}

#define MODELD4(m) (*(int *)((char *)(m) + 0xd4))
extern PLACE g_CamPlace;                                       // 0x7f2dd8, the camera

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

// The mark of an object, or 0 (inlined).
static MARK *FindMark(int id)
{
    MARK *m = g_Marks;
    unsigned int i;

    for (i = 0; i < 0x200; i++, m++) {
        if (m->id == id)
            return m;
    }
    return 0;
}

// 0x51e0a0: the mark of an object on the map: a new one, a change of
// it, or its removal (flags 0x20). Flags 0x10: one of the marks 256..511.
void AddMark(int id, unsigned char kind, unsigned char ci, unsigned char flags)
{
    OBJECT *o;
    MARK *m;
    PLACE place;
    DWORD color;
    unsigned int i;

    id &= 0xffff;
    o = &g_Objects[id];
    if (!o)
        return;
    place = o->place;
    m = FindMark(id);
    if (ci < 0x20)
        color = g_MarkColors[ci];
    else {
        ci -= 0x21;
        if (ci > 9)
            ci = 9;
        color = g_MarkColors2[ci];
        if (!(color & 0xff000000))
            return;
    }
    if (m) {
        if (flags & 0x20) {
            m->time = 0;
            m->id = -1;
            return;
        }
        m->place = place;
        m->color = color;
        m->kind = kind;
        m->flags = flags;
        m->time = 0xf8;
        return;
    }
    if (flags & 0x20)
        return;
    m = (flags & 0x10) ? &g_Marks[0x100] : g_Marks;
    for (i = 0; i < 0x100; i++, m++) {
        if (m->id == -1) {
            m->id = id;
            m->place = place;
            m->kind = kind;
            m->flags = flags;
            m->color = color;
            m->time = 0xf8;
            return;
        }
    }
}

// 0x51e210: the noise of the waves (128 x 128 bytes) and the table of
// the sine of the waves.
void InitOceanNoise(void)
{
    int *noise = (int *)malloc(0x10000);
    int *spare = (int *)malloc(0x10000);
    int x, y;
    int lo, hi;
    int range;
    int i;

    for (y = 0; y < 128; y++) {
        for (x = 0; x < 128; x++)
            noise[y * 128 + x] = RandomB() * 2 - 0x10000;
    }
    lo = 0x40000000;
    hi = -0x40000000;
    for (y = 0; y < 128; y++) {
        for (x = 0; x < 128; x++) {
            i = noise[(x & 0x7f) + ((y & 0x7f) << 7)];
            if (i < lo)
                lo = i;
            if (i > hi)
                hi = i;
        }
    }
    range = hi - lo;
    range += range >> 8;
    for (y = 0; y < 128; y++) {
        for (x = 0; x < 128; x++)
            g_OceanNoise[(x & 0x7f) + ((y & 0x7f) << 7)] = ((noise[(x & 0x7f) + ((y & 0x7f) << 7)] - lo) << 8) / range;
    }
    free(noise);
    free(spare);
    for (i = 0; i < 256; i++)
        g_OceanWave[i] = (int)(sin(i * 0.024543693f) * 64.0);
}

// 0x51e340 (near: the loops of the blur): the waves of this frame: the
// noise moved by the phase through
// the table of the sine, smoothed two times, into the texture of the
// waves (the height in the alpha) and the texture of their normals.
// Retail bug: the clamp of dy writes dx.
void UpdateOceanWaves(void)
{
    unsigned char *src;
    unsigned char *dst;
    DWORD *out;
    int t;
    int x, y, n, v;
    int x1, y1;
    int a, b;

    g_OceanShift = g_Unknown9f3730 * 3 << 24;
    t = g_Unknown9f3730 >> 1;
    g_OceanPhase = t;
    src = g_OceanNoise;
    dst = g_OceanBuf;
    for (y = 128; y; y--) {
        for (x = 128; x; x--) {
            n = *src++;
            v = (signed char)g_OceanWave[(n + ((n & 1) + 1) * t * 2) & 0xff] + 0x80;
            if (v < 0)
                v = 0;
            else if (v > 0xff)
                v = 0xff;
            *dst++ = v;
        }
    }
    for (y = 0; y < 128; y++) {
        y1 = ((y + 1) & 0x7f) << 7;
        a = (y & 0x7f) << 7;
        for (x = 0; x < 128; x++) {
            x1 = (x + 1) & 0x7f;
            g_OceanBuf2[a + (x & 0x7f)] = (g_OceanBuf[y1 + (x & 0x7f)] + g_OceanBuf[a + x1] + g_OceanBuf[y1 + x1]
                                           + g_OceanBuf[a + (x & 0x7f)]) >> 2;
        }
    }
    for (y = 0; y < 128; y++) {
        y1 = ((y + 1) & 0x7f) << 7;
        a = (y & 0x7f) << 7;
        for (x = 0; x < 128; x++) {
            x1 = (x + 1) & 0x7f;
            g_OceanBuf[a + (x & 0x7f)] = (g_OceanBuf2[y1 + (x & 0x7f)] + g_OceanBuf2[a + x1] + g_OceanBuf2[y1 + x1]
                                          + g_OceanBuf2[a + (x & 0x7f)]) >> 2;
        }
    }
    out = g_OceanBits;
    for (y = 0; y < 128; y++) {
        y1 = ((y + 1) & 0x7f) << 7;
        a = (y & 0x7f) << 7;
        for (x = 0; x < 128; x++) {
            x1 = (x + 1) & 0x7f;
            v = ((g_OceanBuf[a + (x & 0x7f)] + g_OceanBuf[y1 + (x & 0x7f)] + g_OceanBuf[a + x1]
                  + g_OceanBuf[y1 + x1]) >> 2) - 0x80;
            v = 0x80 - abs(v);
            if (v < 0)
                v = 0;
            b = v * v >> 9;
            if (b < 0)
                b = 0;
            *out++ = -(b + 1) << 24 | v * 0x10101;
        }
    }
    ((int (*)(GTexture *, DWORD *))Ghw_SetTextureLod)(g_OceanWaveTex, g_OceanBits);
    for (y = 0; y < 128; y++) {
        a = (y & 0x7f) << 7;
        for (x = 0; x < 128; x++) {
            int i = (x & 0x7f) + a;
            int dx = ((g_OceanBits[i] & 0xff) - (g_OceanBits[((x - 1) & 0x7f) + a] & 0xff)) * 2 + 0x80;
            int dy = ((g_OceanBits[i] & 0xff) - (g_OceanBits[((y - 1) & 0x7f) * 128 + (x & 0x7f)] & 0xff)) * 2 + 0x80;
            if (dx < 0)
                dx = 0;
            else if (dx > 0xff)
                dx = 0xff;
            if (dy < 0)
                dx = 0;
            else if (dy > 0xff)
                dx = 0xff;
            g_OceanNormals[i] = ((dx << 8) + dy << 8) + 0xff;
        }
    }
    ((int (*)(GTexture *, DWORD *))Ghw_SetTextureLod)((GTexture *)g_OceanWaveOwned, g_OceanNormals);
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

// The viewport of the camera (g_Camera +0x24: x0, y0, x1, y1; terrain.h's
// VIEWCAM).
extern "C" char g_Camera[];                                  // 0x715930
#define CAMVIEW(i) (((int *)(g_Camera + 0x24))[i])

// 0x51ebb0: the line through x, y with the slope k, cut by the edges of
// the viewport: the points out[0..1] and out[2..3]; out[4] is 1 when both are
// on the edges of the viewport. near: retail copies the bounds to stack
// slots before it converts them; VC6 here loads x0 from the global.
void ClipToMap(float x, float y, float k, float *out)
{
    float inv = 1.0f / k;
    int x0 = CAMVIEW(0);
    int y0 = CAMVIEW(1);
    int x1 = CAMVIEW(2) + 1;
    int y1 = CAMVIEW(3) + 1;
    float fx0, fx1, fy0;
    float a, b;

    fx0 = (float)x0;
    out[0] = fx0;
    out[1] = a = y - (x - fx0) * inv;
    fx1 = (float)x1;
    out[2] = fx1;
    out[3] = b = y - (x - fx1) * inv;
    fy0 = (float)y0;
    if (a < fy0) {
        out[1] = fy0;
        out[0] = x - (y - fy0) * k;
    } else if (a > (float)y1) {
        out[0] = x - (y - (float)y1) * k;
        out[1] = (float)y1;
    }
    if (b < fy0) {
        out[3] = fy0;
        out[2] = x - (y - fy0) * k;
    } else if (b > (float)y1) {
        out[2] = x - (y - (float)y1) * k;
        out[3] = (float)y1;
    }
    if (out[0] >= fx0 && out[0] <= fx1 && out[1] >= fy0 && out[1] <= (float)y1
        && out[2] >= fx0 && out[2] <= fx1 && out[3] >= fy0 && out[3] <= (float)y1)
        out[4] = 1;
    else
        out[4] = 0;
}

extern "C" {
void Unknown4fd330(void);                                    // 0x4fd330 (render1.h)
void SetUnknownb7a03c(int v);                                // 0x4fd440 (render1.h)
void DrawSplashes(void);                                     // 0x4ebcd0 (P9)
void DrawSeaPlane(int water, DWORD color, int under, float a, float b, float c, int d, int kind); // 0x51f300
void DrawSeaWaves(int water, int under);                     // 0x520290
}

// 0x520c50 (near): the sea, seen from over it (under 0) or from under it
// (under 1): the waves of the frame, then a plane or the waves with the
// material of the detail.
void DrawSea(int under)
{
    GHWCAPS caps;
    float d;

    Unknown4fd330();
    SetUnknownb7a03c(0);
    Ghw_SetBlendMode(0);
    if (!g_Sky.water)
        return;
    if (under) {
        if (*(int *)(g_Camera + 0x0c) >= g_Sky.water)
            return;
    } else if (*(int *)(g_Camera + 0x0c) <= g_Sky.water)
        return;
    UpdateOceanWaves();
    d = (float)(g_Sky.fogdist >> 16);
    d = d / (d - 0.2f);
    g_64d350 = d * 0.999969482421875f;
    g_64d354 = d * 0.2f * 0.999969482421875f;
    if (!under) {
        if (g_OceanMats[2]) {
            g_SeaWaveT = (*(int *)g_Sky.unknown260 >> 10) * (1.0f / 1048576.0f);
            g_SeaWaveX = under;
            g_SeaWaveY = under;
            g_SeaWaveZ = under;
            Ghw_GetDeviceCaps(&caps);
            if (g_Detail == 0) {
                Ghw_SelectMaterial(Ghw_GetMaterial(2), 0x100000);
                DrawSeaPlane(g_Sky.water, 0x8060607f, 0, 0.015625f, 1.0f / 8192.0f, 0.1f,
                             *(int *)(g_Camera + 0x0c) - g_Sky.loddist + g_Sky.water, 2);
                DrawSplashes();
                return;
            }
            if (g_Detail == 1) {
                Ghw_SelectMaterial(g_OceanMats[2], 0x100000);
                Ghw_SetAlphaRef(0x20);
                DrawSeaPlane(g_Sky.water, 0xc0808080, 0, 0.015625f, 1.0f / 8192.0f, 0.1f,
                             *(int *)(g_Camera + 0x0c) - g_Sky.loddist + g_Sky.water, 2);
            } else if (g_Detail == 2) {
                Ghw_SelectMaterial(g_OceanMat3c, 0x500000);
                Ghw_SetAlphaRef(0x20);
                DrawSeaPlane(g_Sky.water, 0x80606060, 0, 16.0f, 2.0f, 0.1f,
                             *(int *)(g_Camera + 0x0c) - g_Sky.loddist + g_Sky.water, 3);
            } else if (g_Detail > 2) {
                Ghw_SelectMaterial(g_OceanMat3c, 0x500000);
                Ghw_SetAlphaRef(0x20);
                DrawSeaWaves(g_Sky.water, 0);
                DrawSplashes();
                return;
            }
        }
        DrawSplashes();
        return;
    }
    if (g_Detail < 2) {
        DWORD c;

        if (!g_OceanMats[0])
            return;
        c = g_Sky.unknown254;
        g_SeaWaveX = 0;
        g_SeaWaveY = 0;
        g_SeaWaveT = 0;
        g_SeaWaveZ = 0;
        ((unsigned char *)&c)[3] = 0xff;
        Ghw_SelectMaterial(g_OceanMats[0], 0x500000);
        DrawSeaPlane(g_Sky.water, c, under, 128.0f, 2.0f, 0.1f, 0, 2);
        return;
    }
    if (g_Detail == 2) {
        Ghw_SelectMaterial(g_OceanMat40, 0x500000);
        Ghw_SetAlphaRef(0x20);
        DrawSeaPlane(g_Sky.water, 0x80606060, under, 16.0f, 2.0f, 0.1f,
                     *(int *)(g_Camera + 0x0c) - g_Sky.loddist + g_Sky.water, 3);
        return;
    }
    if (g_Detail >= 3) {
        Ghw_SelectMaterial(g_OceanMat40, 0x500000);
        Ghw_SetAlphaRef(0x20);
        DrawSeaWaves(g_Sky.water, under);
    }
}

// 0x520f80: draws the sea from the camera.
void DrawOcean(void)
{
    PLACE p;

    p.pos.x = g_CamPlace.pos.x;
    p.pos.y = g_CamPlace.pos.y;
    p.pos.z = g_CamPlace.pos.z;
    p.angle.x = g_CamPlace.angle.x;
    p.angle.y = g_CamPlace.angle.y;
    p.angle.z = g_CamPlace.angle.z;
    DrawOceanFrom(&p);
}
