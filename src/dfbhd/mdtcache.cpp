// mdtcache.cpp -- the cache of the .mdt model files and the drawing of
// the model meshes (GSys). Reconstructed for dfsrc from dfbhd.exe
// (0x4fcbd0..0x5009c0). The name of the file is ours.

#include <string.h>
#include <windows.h>
#include <mmsystem.h>
#include <d3dx8math.h>
#include "render1.h"

// The initialiser 0x4fcbd0 is only `ret` (a class with an empty
// constructor; not known yet).
struct MDTUNKNOWN {
    int unknown00;
    MDTUNKNOWN() {}
};
MDTUNKNOWN g_MdtUnknown;                                     // (0x4fcbd0)

int g_Unknownb807b8;                                         // 0xb807b8
int g_Unknownb7a03c;                                         // 0xb7a03c
char g_Unknownbe96e0[0x100];                                 // 0xbe96e0
int g_Unknownb7fefc;                                         // 0xb7fefc
RECT g_GClip;                                                // 0xbe8bb0
int g_Unknownbe8b70[16];                                     // 0xbe8b70

extern int g_Unknownb807bc;                                  // 0xb807bc (texcache.cpp)
int g_Wireframe;                                             // 0xbea810

// 0x4fcbe0
void ResetUnknownb807b8(void)
{
    g_Unknownb807b8 = 0;
}

// 0x4fd440
void SetUnknownb7a03c(int v)
{
    g_Unknownb7a03c = v;
    Ghw_SetE9e6b4(v);
}

// 0x4fd840
void *GetUnknownbe96e0(void)
{
    return g_Unknownbe96e0;
}

// 0x4fedb0
void SetUnknownb7fefc(int v)
{
    g_Unknownb7fefc = v;
}

int g_Toggle64b504 = 1;                                      // 0x64b504
int g_Toggle64b508 = 1;                                      // 0x64b508

// 0x500980
void Toggle64b504(void)
{
    g_Toggle64b504 = !g_Toggle64b504;
}

// 0x5009a0
void Toggle64b508(void)
{
    g_Toggle64b508 = !g_Toggle64b508;
}

// 0x4ffb20
void DrawModels(int a, int b)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    DWORD fill;

    if (!g_Toggle64b508)
        return;
    if (g_Wireframe) {
        dev->GetRenderState(D3DRS_FILLMODE, &fill);
        dev->SetRenderState(D3DRS_FILLMODE, D3DFILL_WIREFRAME);
    }
    g_Unknownb807bc = timeGetTime();
    Unknown4ff0c0(a, b, 0, 0);
    Unknown4fd330();
    if (g_Wireframe)
        dev->SetRenderState(D3DRS_FILLMODE, fill);
}

// 0x4ffba0
void DrawModels2(int a, int b)
{
    if (g_Toggle64b504) {
        g_Unknownb807bc = timeGetTime();
        Unknown4ffd60(a, b, 0, 0);
        Unknown4fd330();
    }
}

// A part of a mesh of the model draw (0x48 bytes).
struct MDTPART {
    char unknown00[0x45];
    unsigned char flags;                        // +0x45
    char unknown46[0x48 - 0x46];
};
// A mesh of the model draw.
struct MDTMESH {
    char unknown00[0x10];
    int numparts;                               // +0x10
    MDTPART *parts;                             // +0x14
    char unknown18[0x70 - 0x18];
    int type;                                   // +0x70, 2 or 3
};
extern GHWCAPS g_GSysCaps;                                   // 0xb80720 (gsys.cpp)
#define GSYSCAP(off) (*(int *)((char *)&g_GSysCaps + (off)))
extern "C" {
void Unknown500050(MDTMESH *m, int a, int b, int c, int mode); // 0x500050
void Unknown500750(MDTMESH *m, int a, int b, int c);         // 0x500750
}

#pragma auto_inline(off)
// 0x4ffd60: the draw of a mesh by its type (3: with the mode of the
// features of the card).
void Unknown4ffd60(int mesh, int a, int b, int c)
{
    MDTMESH *m = (MDTMESH *)mesh;
    int flags = GSYSCAP(0x4c);
    int i;

    for (i = 0; i < m->numparts; i++)
        flags |= m->parts[i].flags;
    if (m->type == 2) {
        Unknown500750(m, a, b, c);
        return;
    }
    if (m->type == 3)
        Unknown500050(m, a, b, c, flags ? 1 : GSYSCAP(0x54) ? 3 : GSYSCAP(0x48) ? 2 : 3);
}
#pragma auto_inline(on)

// A part of a skinned mesh: its vertices and its bones.
struct MDTSKIN {
    char unknown00[0x10];
    int first;                                  // +0x10, the first vertex
    unsigned count;                             // +0x14
    char bones[0x17];                           // +0x18
    char numbones;                              // +0x2f
};
// A vertex of a skinned mesh (0x38 bytes).
struct MDTVERT {
    char unknown00[0x38];
};
extern GVertexBuffer g_SkinVB;                               // 0xc51f88
extern "C" void Unknown536950(MDTVERT *src, void *dst, unsigned count, D3DMATRIX *mats); // 0x536950 (P10)

// 0x4fff70: a skinned part in software: its bone matrices, its vertices
// transformed into the vertex buffer, and its stream. (The row 0x500000
// of the function table is inside it.)
void SkinPart(MDTSKIN *s, D3DMATRIX *mats, int a, IDirect3DIndexBuffer8 *ib, int b, MDTVERT *verts)
{
    unsigned start;
    void *data;
    IDirect3DDevice8 *dev;
    D3DMATRIX m[24];
    int i;

    dev = Ghw_GetDevice();
    data = 0;
    start = 0;
    for (i = 0; i < s->numbones; i++)
        m[i] = mats[s->bones[i]];
    if (g_SkinVB.Lock(s->count, &start, &data) >= 0) {
        Unknown536950(verts + s->first, data, s->count, m);
        g_SkinVB.Unlock(s->count);
    }
    dev->SetStreamSource(0, g_SkinVB.m_pVB, 0x2c);
    dev->SetIndices(ib, start);
    dev->SetVertexShader(0x252);
}

// The bone matrices for the vertex shader: transposed (0..15) and
// inverted (16..31); the light direction of each bone in the row 3 of the
// first.
D3DMATRIX g_ShaderBones[32];                                // 0xb7ff10
extern "C" {
void SinCos2(int angle, int *sin, int *cos);                 // 0x55e6e0 (fixmath.cpp)
void Unknown4fedc0(void);                                    // 0x4fedc0
}

// A stream of vertices of the model draw.
struct MDTSTREAM {
    char unknown00[0x08];
    int base;                                   // +0x08
    char unknown0c[0x10 - 0x0c];
    int stride;                                 // +0x10
};

// The direction of the sun, as gsys.cpp's SunDir and SunDirF (they are
// inlined here).
static void SunDirFixed(VECTOR *v)
{
    int s, c;

    SinCos2(0x9ffff600, &s, &c);
    v->x = FixedMul(0xfc1c, s >> 6);
    v->y = 0x2c74;
    v->z = FixedMul(0xfc1c, -c >> 6);
}

static void SunDirInline(float *v)
{
    VECTOR d;

    SunDirFixed(&d);
    *(DWORD *)&v[0] = 0xbe31d000;
    v[1] = d.z * (1.0f / 65536);
    v[2] = d.x * (1.0f / 65536);
}

// 0x4ffdf0: a skinned part in the vertex shader: its bone matrices, the
// direction of the sun in the space of each bone, and its stream.
void ShaderSkinPart(MDTSKIN *s, D3DXMATRIX *mats, IDirect3DVertexBuffer8 *vb, IDirect3DIndexBuffer8 *ib, MDTSTREAM *st, DWORD shader)
{
    IDirect3DDevice8 *dev;
    D3DXVECTOR3 dir;
    int i;

    dev = Ghw_GetDevice();
    SunDirInline((float *)&dir);
    D3DXVec3Normalize(&dir, &dir);
    dir.x *= -1.0f;
    dir.y *= -1.0f;
    dir.z *= -1.0f;
    for (i = 0; i < s->numbones; i++) {
        D3DXMatrixTranspose((D3DXMATRIX *)&g_ShaderBones[i], &mats[s->bones[i]]);
        D3DXMatrixInverse((D3DXMATRIX *)&g_ShaderBones[i + 16], 0, &mats[s->bones[i]]);
        D3DXVec3TransformNormal((D3DXVECTOR3 *)&g_ShaderBones[i]._41, &dir, (D3DXMATRIX *)&g_ShaderBones[i]);
        g_ShaderBones[i]._44 = 1.0f;
    }
    dev->SetVertexShaderConstant(0x20, g_ShaderBones, s->numbones * 4);
    Unknown4fedc0();
    dev->SetStreamSource(0, vb, st->stride);
    dev->SetIndices(ib, s->first + st->base);
    dev->SetVertexShader(shader);
}
