// gsys.cpp -- GSys, the state of the model renderer: the path of the
// textures, the stack of the states (GSTATE, render1.h), the flags of the
// card, the textures of GSys, the clip counts and the cube map.
// The game's file (src/dfbhd/gsys.cpp) in an older version, of which the
// object editor links the functions below (/OPT:REF).
// Reconstructed for dfsrc from df4oed.exe (0x416fb0..0x417420). The name
// of the file is ours.

#include <math.h>
#include <string.h>
#include <d3dx8math.h>
#include "render1.h"
#include "matcolor.h"
#include "oed.h"

extern char g_TexturePath[0x100];                            // 0x4dfbd8 (texcache.cpp)
GSTATE g_GStates[256];                                       // 0x4dfe20 (0x5c00 bytes)
GSTATE *g_GState = g_GStates;                                // 0x4b8198
GSTATE g_GStateBase;                                         // 0x4e5a68, the first state of a frame
int g_GSysFlags;                                             // 0x4e6d28
GHWCAPS g_GSysCaps;                                          // 0x4e6b10
GTexture *g_ReflectRamp;                                     // 0x4e5ad4
extern GMaterial *g_ReflectMat;                              // 0x4e6b9c (texcache.cpp)
extern GTexture *g_GSysClip;                                 // 0x4e5ac8 (texcache.cpp)
extern GTexture *g_GSysGray;                                 // 0x4e6be8 (mdtcache.cpp)
extern GTexture *g_GSysPhong;                                // 0x4e5a64 (mdtcache.cpp)
extern RECT g_GClip;                                         // 0x4e6b00 (mdtcache.cpp)
RECT g_GClipSaved;                                           // 0x4e6ae4
int g_Unknownb7a040;                                         // 0x4e5acc, the count of g_Draws

extern int g_SoftwareBlend;                                  // 0x4e6af8 (mdtcache.cpp)

// 0x416f80: the vertex processing in software (sw) or in hardware, and
// the flag of it. In the game, SetVertexBlend does this itself.
void SetSoftwareVertexProcessing(IDirect3DDevice8 *dev, int sw)
{
    dev->SetRenderState(D3DRS_SOFTWAREVERTEXPROCESSING, sw);
    g_SoftwareBlend = sw != 0;
}

// 0x416fb0: the path of the textures, with a '\' at its end.
void SetTexturePath(char *path)
{
    if (*path) {
        strcpy(g_TexturePath, path);
        if (path[strlen(path) - 1] != '\\')
            strcat(g_TexturePath, "\\");
    } else
        g_TexturePath[0] = 0;
}

// 0x417010
// dfbhd.exe 0x4f8f40 (this version only copies the state)
void PushGState(void)
{
    g_GState[1] = g_GState[0];
    g_GState++;
}

// 0x417040
// dfbhd.exe 0x4f8f80
void PopGState(void)
{
    if (g_GState > g_GStates)
        g_GState--;
}

// 0x417080
// dfbhd.exe 0x4f9060: the flags turn features of the card off.
// Workaround: auto_inline(off) keeps it out of InitGSys (0x4193e0), which
// calls it; the original source probably had them in other files.
#pragma auto_inline(off)
void SetGSysFlags(int flags)
{
    g_GSysFlags = flags;
    Ghw_GetDeviceCaps(&g_GSysCaps);
    if (g_GSysFlags & 1)
        g_GSysCaps.rangeFog = 0;
    if (g_GSysFlags & 2)
        ((int *)&g_GSysCaps)[0x4c / 4] = 0;
    if (g_GSysFlags & 4)
        ((int *)&g_GSysCaps)[0x50 / 4] = 0;
    if (g_GSysFlags & 8)
        ((int *)&g_GSysCaps)[0x54 / 4] = 0;
}
#pragma auto_inline(on)

extern float g_Float64b4ec;                                  // 0x4b8190 (texcache.cpp)
extern float g_Float64b4f0;                                  // 0x4b8194 (texcache.cpp)
#include "blk_gsys.h"
#define g_Unknownb7fefc (g_Unknownb7fe60[0x27])              // 0x4e6e2c
MATCOLORS g_MatColorBlock;                                   // 0x550130 (matcolor.h)
float g_MatAlphaTab[4];                                      // 0x4e6c30 (render1.h)
extern D3DMATRIX g_StageMatrix[24];                          // 0x2524b90 (gpermute.cpp)
void Ghw_SetClearZ(float z);                                 // 0x47bf40 (glib.cpp)
void GSysUnknown(int v);                                     // 0x411c20 (oeddlg.cpp, empty)

// 0x4193e0
// dfbhd.exe 0x4f90c0: the start of GSys (n: a count, at least 1): the caps
// of the device, the first state, the matrices of the stages.
void InitGSys(int n)
{
    D3DMATRIX m;

    if (n < 1)
        n = 1;
    g_Float64b4ec = (float)n;
    g_Float64b4f0 = 0.2f;
    SetGSysFlags(g_GSysFlags);
    GSysUnknown(1);
    Ghw_SetClearZ(0.999969482421875f);
    ((int *)&g_GStateBase)[4] = 0;
    ((int *)&g_GStateBase)[1] = 0;
    ((int *)&g_GStateBase)[8] = 0;
    ((int *)&g_GStateBase)[9] = 0;
    ((int *)&g_GStateBase)[10] = 0;
    ((int *)&g_GStateBase)[11] = 0;
    ((int *)&g_GStateBase)[12] = 0;
    ((int *)&g_GStateBase)[13] = 0;
    ((int *)&g_GStateBase)[14] = 0;
    ((int *)&g_GStateBase)[15] = 0;
    ((int *)&g_GStateBase)[16] = 0;
    ((int *)&g_GStateBase)[17] = 0;
    ((int *)&g_GStateBase)[18] = 0;
    ((int *)&g_GStateBase)[19] = 0;
    ((int *)&g_GStateBase)[20] = 0;
    ((int *)&g_GStateBase)[21] = 0;
    ((int *)&g_GStateBase)[22] = 0;
    ((int *)&g_GStateBase)[2] = 1;
    ((int *)&g_GStateBase)[3] = 1;
    ((int *)&g_GStateBase)[5] = 1;
    ((int *)&g_GStateBase)[6] = 1;
    ((int *)&g_GStateBase)[7] = 1;
    g_GStateBase.flags = 0x10000;
    g_GStates[0] = g_GStateBase;
    memset(g_Unknownb7fe60, 0, sizeof(g_Unknownb7fe60));
    memset(&m, 0, sizeof(m));
    m._44 = m._33 = m._22 = m._11 = 1.0f;
    g_StageMatrix[0] = m;
    g_StageMatrix[1] = m;
    g_MatColorTab[0].r = 0;
    g_MatColorTab[0].g = 0;
    g_MatColorTab[0].b = 0;
    g_MatColorTab[0].a = 0;
    g_Unknownb79ffc = 0;
    g_MatColorTab[1].r = 1.0f;
    g_MatColorTab[1].g = 1.0f;
    g_MatColorTab[1].b = 1.0f;
    g_MatColorTab[1].a = 1.0f;
    g_GState = g_GStates;
    *(float *)&g_Unknownb7fefc = 1.0f;
    g_Unknownb7a000 = 1.0f;
}

// 0x4170d0: the grey texture of the stages on or off; the first state of
// the stack starts again from g_GStateBase.
void ToggleGSysGray(void)
{
    g_GStateBase.unknown20 = g_GStateBase.unknown20 ? 0 : (int)g_GSysGray;
    g_GStates[0] = g_GStateBase;
}

// 0x417110
// dfbhd.exe 0x4f92c0: the textures of GSys: the reflection ramp (64 x 8
// greys), the clip texture (4 x 4: alpha on every second pair of
// columns), the grey and the phong map (256 x 256: alpha, red, green and
// blue are the highlights 1, 4, 16 and 64 of the two coordinates). This
// version calls pow (not the intrinsic) and keeps the floats in memory
// (/Op); the alpha in the inner loop gives retail's hoisted code.
#pragma function(pow)
#pragma optimize("p", on)
void InitGSysTextures(void)
{
    DWORD *p, *q;
    int k, c, i, j, a, r, g, b;
    float f;

    p = new DWORD[0x200];
    q = p;
    for (k = 0; k < 8; k++) {
        for (c = 0; c < 0x40; c++)
            *q++ = c * 0x40404 + 0xff000000;
    }
    g_ReflectRamp = Ghw_CreateTexture("ReflectRamp", p, 0x40, 8, 0, 1);
    g_ReflectMat = Ghw_CreateMaterial(g_ReflectRamp, 0x606);
    delete p;
    p = new DWORD[0x10];
    for (i = 0; i < 0x10; i++)
        p[i] = (((BYTE)i & 2) ? 0xff000000 : 0) + 0x7f7f7f;
    g_GSysClip = Ghw_CreateTexture("GSysClip", p, 4, 4, 0, 0x140003);
    delete p;
    p = new DWORD[0x10];
    for (i = 0; i < 0x10; i++)
        p[i] = 0xff808080;
    g_GSysGray = Ghw_CreateTexture("GSysGray", p, 4, 4, 0, 0);
    delete p;
    p = new DWORD[0x10000];
    for (i = 0; i < 0x100; i++) {
        for (j = 0; j < 0x100; j++) {
            a = (int)(-255.0f * (i * 0.0039215689f)) << 8;
            f = j * 0.0039215689f;
            r = (int)(pow(f, 4.0) * 255.0);
            g = (int)(pow(f, 16.0) * 255.0);
            b = (int)(pow(f, 64.0) * -255.0);
            p[j * 0x100 + i] = ((((r - a) << 8) + g) << 8) - b;
        }
    }
    g_GSysPhong = Ghw_CreateTexture("gsys_phong", p, 0x100, 0x100, 2, 0x100001);
    delete p;
}
#pragma optimize("", on)

// 0x417360
// dfbhd.exe 0x4f9d20
void ResetBlendMode(void)
{
    Ghw_SetBlendMode(-1);
    Ghw_SetBlendMode(0);
}

// 0x417380
// dfbhd.exe 0x4f9d40
void SaveGClip(void)
{
    g_GClipSaved = g_GClip;
    memset(&g_GClip, 0, sizeof(g_GClip));
    g_Unknownb7a040 = 0;
}

// 0x4173d0
// dfbhd.exe 0x4f9df0
void GetGClip(int *x, int *y, int *z)
{
    *x = g_GClipSaved.left;
    *y = g_GClipSaved.top;
    *z = g_GClipSaved.bottom + g_GClipSaved.right;
}

// GEnvCube::LoadFile is only in this version (gtarget.cpp); glib.h is
// shared with the game and does not declare it.
class GEnvCubeFile : public GEnvCube {
public:
    int LoadFile(char *name);                                   // 0x47ed90 (gtarget.cpp)
};
extern "C" int file_Exists(char *name);                      // 0x486e20 (file.c)
GEnvCube *g_EnvCube1;                                        // 0x4e6b98
// The render targets of the models (the game makes them; no code of the
// editor sets them, thus the stages use the textures 1 and 3).
GTarget *g_ModelTarget;                                      // 0x4e6c70 (dfbhd.exe 0xbea74c)
GTarget *g_ModelTarget2;                                     // 0x4e6ae0 (dfbhd.exe 0xb79ff8)

// 0x417400: the first cube from a file, if the file is there.
void LoadCubeMap(char *name)
{
    if (file_Exists(name))
        ((GEnvCubeFile *)g_EnvCube1)->LoadFile(name);
}

GEnvCube *g_EnvCube2;                                        // 0x4e6b94
GEnvCube *g_EnvCube3;                                        // 0x4e5ac4
int g_Unknown64b4fc = 2;                                     // 0x4b81a0, the detail of the cubes
extern "C" void SinCos2(int angle, int *sin, int *cos);      // 0x41d480 (fixmath.cpp)
void RenderCubeMap(float x, float y, float z, void (*face)(int, int, int)); // 0x419650

// A light of an environment cube (0x18 bytes).
struct GCUBELIGHT {
    float x, y, z;                              // +0x00, its direction
    unsigned char b, g, r, a;                   // +0x0c
    float scale;                                // +0x10
    int power;                                  // +0x14
};

// The same with an empty constructor (CreateEnvCubes makes its array with
// the `vector constructor iterator`).
struct GCUBELIGHT2 : GCUBELIGHT {
    GCUBELIGHT2() {}
};

// 0x419580
// dfbhd.exe 0x4f9910
void FreeEnvCubes(void)
{
    if (g_EnvCube1) {
        delete g_EnvCube1;
        g_EnvCube1 = 0;
    }
    if (g_EnvCube2) {
        delete g_EnvCube2;
        g_EnvCube2 = 0;
    }
    if (g_EnvCube3) {
        delete g_EnvCube3;
        g_EnvCube3 = 0;
    }
    if (g_ReflectRamp) {
        Ghw_DestroyTexture(g_ReflectRamp);
        g_ReflectRamp = 0;
    }
    if (g_GSysClip) {
        Ghw_DestroyTexture(g_GSysClip);
        g_GSysClip = 0;
    }
    if (g_GSysGray) {
        Ghw_DestroyTexture(g_GSysGray);
        g_GSysGray = 0;
    }
    if (g_GSysPhong) {
        Ghw_DestroyTexture(g_GSysPhong);
        g_GSysPhong = 0;
    }
}

// 0x419650
// dfbhd.exe 0x4f9b00: the first cube: the scene at (x, y, z) through the
// face function, else five lights (the sky above and below, three suns).
void RenderCubeMap(float x, float y, float z, void (*face)(int, int, int))
{
    GCUBELIGHT l[8];
    D3DXVECTOR3 d;

    if (face) {
        g_EnvCube1->Render(x, y, z, face);
        return;
    }
    l[0].x = 0;
    l[0].y = -1.0f;
    l[0].z = 0;
    l[0].r = 0x40;
    l[0].g = 0x40;
    l[0].b = 0xff;
    l[0].scale = 0.3f;
    l[0].power = 2;
    l[1].x = 0;
    l[1].y = 1.0f;
    l[1].z = 0;
    l[1].r = 0xff;
    l[1].g = 0xc0;
    l[1].b = 0;
    l[1].scale = 0.25f;
    l[1].power = 3;
    d = D3DXVECTOR3(-0.15f, -1.0f, -0.2f);
    D3DXVec3Normalize(&d, &d);
    l[2].x = d.x;
    l[2].y = d.y;
    l[2].z = d.z;
    l[2].r = 0xff;
    l[2].g = 0xf0;
    l[2].b = 0x80;
    l[2].scale = 1.25f;
    l[2].power = 50;
    d = D3DXVECTOR3(-0.5f, -1.0f, -0.65f);
    D3DXVec3Normalize(&d, &d);
    l[3].x = d.x;
    l[3].y = d.y;
    l[3].z = d.z;
    l[3].r = 0xff;
    l[3].g = 0xf0;
    l[3].b = 0x80;
    l[3].scale = 1.0f;
    l[3].power = 60;
    d = D3DXVECTOR3(-0.45f, -1.0f, 0.5f);
    D3DXVec3Normalize(&d, &d);
    l[4].x = d.x;
    l[4].y = d.y;
    l[4].z = d.z;
    l[4].r = 0xff;
    l[4].g = 0xf0;
    l[4].b = 0x80;
    l[4].scale = 1.0f;
    l[4].power = 60;
    g_EnvCube1->FillLights(l, 5, 1);
}

// 0x419840
// dfbhd.exe 0x4f9ed0: the direction of the sun in 16.16 fixed point.
void SunDir(VECTOR *v)
{
    int s, c;

    SinCos2(0x5ffffa00, &s, &c);
    v->x = FixedMul(0xfc1c, s >> 6);
    v->y = 0x2c74;
    v->z = FixedMul(0xfc1c, -c >> 6);
}

// 0x41b250
// dfbhd.exe 0x4f94d0: the three environment cubes: the first one of the
// scene, the second one of the sky light and the sun, the third one
// filled. near: retail stores g_EnvCube3 from ecx, ours from eax (one
// byte). Tried: a ternary, a local, if (!x), switch forms.
#pragma optimize("p", on)
void CreateEnvCubes(void)
{
    g_EnvCube1 = new GEnvCube(64, 64, 0);
    g_EnvCube1->Create();
    if (g_GSysCaps.rangeFog && g_GSysCaps.cubeMap)
        RenderCubeMap(0, 0, 0, 0);
    g_EnvCube2 = new GEnvCube(64, 64, 0);
    g_EnvCube2->Create();
    if (g_GSysCaps.rangeFog && g_GSysCaps.cubeMap) {
        GCUBELIGHT2 l[2];
        VECTOR sd;
        VEC3 d;

        l[0].x = 0;
        l[0].y = -1.0f;
        l[0].z = 0;
        l[0].r = 0x40;
        l[0].g = 0x80;
        l[0].b = 0xff;
        l[0].scale = 0.15f;
        l[0].power = 1;
        SunDir(&sd);
        d.x = -sd.y * (1.0f / 65536);
        d.y = sd.z * (1.0f / 65536);
        d.z = sd.x * (1.0f / 65536);
        d.Normalize();
        l[1].x = -d.x;
        l[1].y = -d.y;
        l[1].z = -d.z;
        l[1].r = 0xff;
        l[1].g = 0xf0;
        l[1].b = 0xa0;
        l[1].scale = 1.5f;
        l[1].power = 8;
        g_EnvCube2->FillLights(l, 2, 1);
    }
    if (g_Unknown64b4fc == 0)
        g_EnvCube3 = new GEnvCube(64, 64, 0);
    else if (g_Unknown64b4fc == 1)
        g_EnvCube3 = new GEnvCube(128, 128, 0);
    else
        g_EnvCube3 = new GEnvCube(256, 256, 0);
    g_EnvCube3->Create();
    if (g_GSysCaps.rangeFog && g_GSysCaps.cubeMap)
        g_EnvCube3->Fill();
}
#pragma optimize("", on)
