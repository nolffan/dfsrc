// gsys.cpp -- GSys, the state of the model renderer: the stack of the
// states (GSTATE, render1.h), the matrices, the render targets of the
// shadows, the phong and gray ramps (ReflectRamp, gsys_phong, GSysGray,
// GSysClip). Reconstructed for dfsrc from dfbhd.exe (0x4f8ec0..0x4f9f30).
// The name of the file is ours.

#include <math.h>
#include "dfsrc_blocks.h"
#include <string.h>
#include <d3dx8math.h>
#include "render1.h"
#include "model.h"

extern "C" void SinCos2(int angle, int *sin, int *cos);     // 0x55e6e0 (fixmath.cpp)

// The initialisers 0x4f8ec0..0x4f8f00 and 0x4f8f30 are only `ret`: six
// globals of classes with empty constructors (not known yet).
struct GSYSUNKNOWN {
    int unknown00;
    GSYSUNKNOWN() {}
};
GSYSUNKNOWN g_GSysUnknown1;                                  // (0x4f8ec0)
GSYSUNKNOWN g_GSysUnknown2;                                  // (0x4f8ed0)
GSYSUNKNOWN g_GSysUnknown3;                                  // (0x4f8ee0)
GSYSUNKNOWN g_GSysUnknown4;                                  // (0x4f8ef0)
GSYSUNKNOWN g_GSysUnknown5;                                  // (0x4f8f00)
static const float s_One = 1.0f;
float g_Unknownbea6f8 = 1.0f / s_One;                        // 0xbea6f8 (0x4f8f10)
GSYSUNKNOWN g_GSysUnknown6;                                  // (0x4f8f30)

GSTATE g_GStates[16];                                        // 0xb7a248
GSTATE *g_GState = g_GStates;                                // 0x64b4f4
extern D3DMATRIX g_StageMatrix[24];                          // 0xe9f128 (gpermute.cpp)
GTarget *g_ModelTarget;                                      // 0xbea74c
GTarget *g_ModelTarget2;                                     // 0xb79ff8
int g_Unknownbea744;                                         // 0xbea744
int g_Unknownb807ac;                                         // 0xb807ac
int g_Unknownb807a8;                                         // 0xb807a8
int g_GSysFlags;                                             // 0xbea80c
GHWCAPS g_GSysCaps;                                          // 0xb80720
int g_Unknown64b4f8 = 3;                                     // 0x64b4f8, the passes of the textures (mdtcache.cpp)
int g_Unknown64b4fc = 2;                                     // 0x64b4fc
RECT g_GClipSaved;                                           // 0xb7fe48
int g_Unknownb7a040;                                         // 0xb7a040
RECT g_GClipStack;                                           // 0xbea750

// 0x4f8f40
void PushGState(void)
{
    GSTATE *st;

    g_GState[1] = g_GState[0];
    st = ++g_GState;
    st->flags |= 0x20000;
    st->unknown1c = 0;
    st->unknown28 = 1;
}

// 0x4f8f80
void PopGState(void)
{
    if (g_GState > g_GStates)
        g_GState--;
}

// 0x4f8fa0
void PushGState2(void)
{
    g_GState[1] = g_GState[0];
    g_GState++;
    g_GState->unknown24 = 1;
}

// 0x4f8fd0
void PushGMatrix(MATRIX *m)
{
    GSTATE *st;

    g_GState[1] = g_GState[0];
    st = ++g_GState;
    st->unknown2c = st->unknown30 = 1;
    *(MATRIX *)&g_StageMatrix[12] = *m;
    st->unknown38 = 0x80;
}

// 0x4f9020
void SetModelTarget(GTarget *t)
{
    g_ModelTarget = t;
}

// 0x4f9030
void SetModelTarget2(GTarget *t)
{
    g_ModelTarget2 = t;
}

// 0x4f9040
void SetGSys3(int a, int b, int c)
{
    g_Unknownbea744 = a;
    g_Unknownb807ac = b;
    g_Unknownb807a8 = c;
}

// 0x4f9060: the flags turn features of the card off.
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

// 0x4f90b0
void SetGSysUnknown64b4fc(int v)
{
    g_Unknown64b4fc = v;
}

// A colour of four floats (D3DXCOLOR without d3dx8math.h).
struct GSYSCOLOR {
    float r, g, b, a;
    GSYSCOLOR() {}
    GSYSCOLOR(float r, float g, float b, float a)
    {
        this->r = r;
        this->g = g;
        this->b = b;
        this->a = a;
    }
};
extern float g_Float64b4ec;                                  // 0x64b4ec (texcache.cpp)
extern float g_Float64b4f0;                                  // 0x64b4f0 (texcache.cpp)
extern int g_Unknownb7fefc;                                  // 0xb7fefc (mdtcache.cpp)
// 0xb7fe60..0xb80718 is cleared as one block: it holds g_Unknownb7fefc
// and g_ShaderBones (mdtcache.cpp), thus it is one structure there.
extern int g_Unknownb7fe60[0x22e];                           // 0xb7fe60
GSTATE g_GStateDefault;                                      // 0xbea7a8
GSYSCOLOR g_GSysColor0;                                      // 0xb807c0
GSYSCOLOR g_GSysColor1;                                      // 0xb807d0
int g_Unknownb79ffc;                                         // 0xb79ffc
float g_Unknownb7a000;                                       // 0xb7a000
float g_Unknownb7a004;                                       // 0xb7a004, the alpha of the material
float g_Unknownb7a008;                                       // 0xb7a008, the alpha of the material now

// 0x4f90c0: the start of GSys (n: a count, at least 1): the caps of the
// device, the first state, the matrices of the stages. near: retail
// keeps 1 in ebx and 0 in esi (and tests the flag 1 with bl); ours the
// reverse. Tried: "n <= 0" (worse: 0 in ebx before the test).
void InitGSys(int n)
{
    D3DMATRIX m;

    if (n < 1)
        n = 1;
    g_Float64b4ec = (float)n;
    g_Float64b4f0 = 0.2f;
    SetGSysFlags(g_GSysFlags);
    ((void (*)(int))Unknown5382e0)(1);
    Ghw_SetClearZ(0.999969482421875f);
    ((int *)&g_GStateDefault)[4] = 0;
    ((int *)&g_GStateDefault)[1] = 0;
    ((int *)&g_GStateDefault)[8] = 0;
    ((int *)&g_GStateDefault)[9] = 0;
    ((int *)&g_GStateDefault)[10] = 0;
    ((int *)&g_GStateDefault)[11] = 0;
    ((int *)&g_GStateDefault)[12] = 0;
    ((int *)&g_GStateDefault)[13] = 0;
    ((int *)&g_GStateDefault)[14] = 0;
    ((int *)&g_GStateDefault)[15] = 0;
    ((int *)&g_GStateDefault)[16] = 0;
    ((int *)&g_GStateDefault)[17] = 0;
    ((int *)&g_GStateDefault)[18] = 0;
    ((int *)&g_GStateDefault)[19] = 0;
    ((int *)&g_GStateDefault)[20] = 0;
    ((int *)&g_GStateDefault)[21] = 0;
    ((int *)&g_GStateDefault)[22] = 0;
    ((int *)&g_GStateDefault)[2] = 1;
    ((int *)&g_GStateDefault)[3] = 1;
    ((int *)&g_GStateDefault)[5] = 1;
    ((int *)&g_GStateDefault)[6] = 1;
    ((int *)&g_GStateDefault)[7] = 1;
    g_GStateDefault.flags = 0x10000;
    g_GStates[0] = g_GStateDefault;
#ifdef DFSRC_MODERN
    DfsrcClearBlock(0xb7fe60);  /* a block in retail (dfsrc_blocks.h) */
#else
    memset(g_Unknownb7fe60, 0, sizeof(g_Unknownb7fe60));
#endif
    memset(&m, 0, sizeof(m));
    m._44 = m._33 = m._22 = m._11 = 1.0f;
    g_StageMatrix[0] = m;
    g_StageMatrix[1] = m;
    g_GSysColor0 = GSYSCOLOR(0, 0, 0, 0);
    g_Unknownb79ffc = 0;
    g_GSysColor1 = GSYSCOLOR(1.0f, 1.0f, 1.0f, 1.0f);
    g_GState = g_GStates;
    *(float *)&g_Unknownb7fefc = 1.0f;
    g_Unknownb7a000 = 1.0f;
}

GTexture *g_ReflectRamp;                                     // 0xb7a244
extern GMaterial *g_ReflectMat;                              // 0xb80908 (texcache.cpp)
extern GTexture *g_GSysClip;                                 // 0xb808c4 (texcache.cpp)
extern GTexture *g_GSysGray;                                 // 0xbea740 (mdtcache.cpp)
extern GTexture *g_GSysPhong;                                // 0xbea760 (mdtcache.cpp)

// 0x4f92c0: the textures of GSys: the reflection ramp (64 x 8 greys), the
// clip texture (4 x 4: alpha on every second pair of columns), the grey
// and the phong map (256 x 256: alpha, red, green and blue are the four
// highlights 1, 4, 16 and 64 of the two coordinates). near: our compiler
// takes `a * 0xffff00` out of the inner loop; retail takes only `a << 8`.
// Tried: (a << 24) - (a << 8), a * 0x1000000 - a * 0x100, (a << 8) *
// 0xffff, a shifted by 8 where it is set and a * 0xffff (all hoisted).
extern "C" void Unknown4f92c0(void)
{
    DWORD *p, *q;
    int k, c, i, j, a;
    float f;

    p = new DWORD[0x200];
    q = p;
    for (k = 8; k; k--) {
        for (c = 0; c < 0x1010100; c += 0x40404)
            *q++ = c + 0xff000000;
    }
    g_ReflectRamp = Ghw_CreateTexture("ReflectRamp", p, 0x40, 8, 0, 1);
    g_ReflectMat = Ghw_CreateMaterial(g_ReflectRamp, 0x606);
    delete p;
    p = new DWORD[0x10];
    for (i = 0; i < 0x10; i++)
        p[i] = ((i & 2) ? 0xff000000 : 0) + 0x7f7f7f;
    g_GSysClip = Ghw_CreateTexture("GSysClip", p, 4, 4, 0, 0x140003);
    delete p;
    p = new DWORD[0x10];
    for (i = 0; i < 0x10; i++)
        p[i] = 0xff808080;
    g_GSysGray = Ghw_CreateTexture("GSysGray", p, 4, 4, 0, 0);
    delete p;
    p = new DWORD[0x10000];
    for (i = 0; i < 0x100; i++) {
        a = (int)(-255.0f * (i * 0.0039215689f));
        for (j = 0; j < 0x100; j++) {
            f = j * 0.0039215689f;
            p[j * 0x100 + i] = ((a * 0xffff00 - (int)(pow(f, 4.0) * -255.0)) * 0x100
                                - (int)(pow(f, 16.0) * -255.0)) * 0x100 - (int)(pow(f, 64.0) * -255.0);
        }
    }
    g_GSysPhong = Ghw_CreateTexture("gsys_phong", p, 0x100, 0x100, 2, 0x100001);
    delete p;
}

// 0x4f9d20
void ResetBlendMode(void)
{
    Ghw_SetBlendMode(-1);
    Ghw_SetBlendMode(0);
}

// 0x4f9d40
void SaveGClip(void)
{
    g_GClipSaved = g_GClip;
    memset(&g_GClip, 0, sizeof(g_GClip));
    g_Unknownb7a040 = 0;
}

// 0x4f9d90
void PushGClip(void)
{
    g_GClipStack = g_GClip;
}

// 0x4f9dc0
void PopGClip(void)
{
    g_GClip = g_GClipStack;
}

// 0x4f9df0
void GetGClip(int *x, int *y, int *z)
{
    *x = g_GClip.left;
    *y = g_GClip.top;
    *z = g_GClip.bottom + g_GClipSaved.right;
}

// 0x4f9e20
void ClearUnknownbe8b70(void)
{
    memset(g_AnimRegs, 0, sizeof(g_AnimRegs));
}

// 0x4f9e40
void FlushObjects(void)
{
    Unknown4fe810();
}

GEnvCube *g_EnvCube1;                                        // 0xb807a4
GEnvCube *g_EnvCube2;                                        // 0xbea748
GEnvCube *g_EnvCube3;                                        // 0xb807b4

extern int g_BlendMode;                                      // 0xbea804 (mdtcache.cpp)
extern "C" {
void CreateEnvCubes(void);                                   // 0x4f94d0
void RenderCubeMap(float x, float y, float z, void (*face)(int, int, int)); // 0x4f9b00
}

// A light of an environment cube (0x18 bytes).
struct GCUBELIGHT {
    float x, y, z;                              // +0x00, its direction
    unsigned char b, g, r, a;                   // +0x0c
    float scale;                                // +0x10
    int power;                                  // +0x14
};

// A cube of the size of the detail setting (size for an other setting).
static inline GEnvCube *NewEnvCube(int size)
{
    if (g_Unknown64b4fc == 0)
        return new GEnvCube(64, 64, 0);
    if (g_Unknown64b4fc == 1)
        return new GEnvCube(128, 128, 0);
    if (g_Unknown64b4fc == 2)
        return new GEnvCube(256, 256, 0);
    return new GEnvCube(size, size, 0);
}

// The second cube: the light of the sky from above and the sun.
static inline void LightEnvCube(void)
{
    GCUBELIGHT l[2];
    float d[3];
    float len, inv;

    l[0].x = 0;
    l[0].y = -1.0f;
    l[0].z = 0;
    l[0].r = 0x40;
    l[0].g = 0x80;
    l[0].b = 0xff;
    l[0].scale = 0.15f;
    l[0].power = 1;
    SunDirF(d);
    len = (float)sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    if (len != 0.0f) {
        inv = 1.0f / len;
        d[0] *= inv;
        d[1] *= inv;
        d[2] *= inv;
    } else {
        d[0] = d[1] = d[2] = 0.0f;
    }
    l[1].x = -d[0];
    l[1].y = -d[1];
    l[1].z = -d[2];
    l[1].r = 0xff;
    l[1].g = 0xf0;
    l[1].b = 0xa0;
    l[1].scale = 1.5f;
    l[1].power = 8;
    g_EnvCube2->FillLights(l, 2, 1);
}

// 0x4f94d0: the three environment cubes: the first one of the scene, the
// second one of the sky light and the sun, the third one filled.
void CreateEnvCubes(void)
{
    g_EnvCube1 = NewEnvCube(128);
    g_EnvCube1->Create();
    if (g_GSysCaps.rangeFog && g_GSysCaps.cubeMap)
        RenderCubeMap(0, 0, 0, 0);
    g_EnvCube2 = new GEnvCube(64, 64, 0);
    g_EnvCube2->Create();
    if (g_GSysCaps.rangeFog && g_GSysCaps.cubeMap)
        LightEnvCube();
    g_EnvCube3 = NewEnvCube(256);
    g_EnvCube3->Create();
    if (g_GSysCaps.rangeFog && g_GSysCaps.cubeMap)
        g_EnvCube3->Fill();
}

// 0x4f9790: the second and third cubes again (after a loss of the device).
void Unknown4f9790(void)
{
    if (g_EnvCube3 && g_GSysCaps.rangeFog && g_GSysCaps.cubeMap)
        g_EnvCube3->Fill();
    if (g_EnvCube2 && g_GSysCaps.rangeFog && g_GSysCaps.cubeMap)
        LightEnvCube();
    g_BlendMode = -1;
}

// 0x4f9b00: the first cube: the scene at (x, y, z) through the face
// function, else five lights (the sky above and below, three suns).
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

// A vertex of the screen (GVERTEX without its destructor).
struct SCREENVERT {
    float x, y, z, rhw;
    DWORD diffuse;
    DWORD specular;
    float u0, v0;
    float u1, v1;
};

// 0x4f9980: the screen (w by h) multiplied by a grey (0x606060).
void DarkenScreen(int w, int h)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    SCREENVERT v[4];
    float fw;
    float fh;

    fw = (float)w;
    v[0].x = 0;
    v[0].y = 0;
    v[1].x = fw;
    fh = (float)h;
    v[1].y = 0;
    v[2].x = 0;
    v[2].y = fh;
    v[3].x = fw;
    v[3].y = fh;
    v[3].z = 0.5f;
    v[2].z = 0.5f;
    v[1].z = 0.5f;
    v[0].z = 0.5f;
    v[3].rhw = 0.5f;
    v[2].rhw = 0.5f;
    v[1].rhw = 0.5f;
    v[0].rhw = 0.5f;
    v[0].u0 = 0;
    v[0].v0 = 0;
    v[1].u0 = 1.0f;
    v[1].v0 = 0;
    v[2].u0 = 0;
    v[2].v0 = 1.0f;
    v[3].u0 = 1.0f;
    v[3].v0 = 1.0f;
    v[1].v1 = 0;
    v[1].u1 = 0;
    v[0].v1 = 0;
    v[0].u1 = 0;
    v[3].v1 = 0;
    v[3].u1 = 0;
    v[2].v1 = 0;
    v[2].u1 = 0;
    Ghw_SelectMaterial(Ghw_GetMaterial(2), 0x300000);
    dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_DESTCOLOR);
    dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ZERO);
    v[3].diffuse = 0xff606060;
    v[2].diffuse = 0xff606060;
    v[1].diffuse = 0xff606060;
    v[0].diffuse = 0xff606060;
    Ghw_DrawPrimitive(D3DPT_TRIANGLESTRIP, (GVERTEX *)v, 4);
    dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
}

// 0x4f9910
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
}

// 0x4f9e50: the direction of the sun (floats; 0xa0000000 - 0xa00 is its
// angle).
void SunDirF(float *v)
{
    VECTOR d;

    SunDir(&d);
    v[0] = -d.y * (1.0f / 65536);
    v[1] = d.z * (1.0f / 65536);
    v[2] = d.x * (1.0f / 65536);
}

// 0x4f9ed0: the same in 16.16 fixed point.
void SunDir(VECTOR *v)
{
    int s, c;

    SinCos2(0x9ffff600, &s, &c);
    v->x = FixedMul(0xfc1c, s >> 6);
    v->y = 0x2c74;
    v->z = FixedMul(0xfc1c, -c >> 6);
}
