// gsys.cpp -- GSys, the state of the model renderer: the stack of the
// states (GSTATE, render1.h), the matrices, the render targets of the
// shadows, the phong and gray ramps (ReflectRamp, gsys_phong, GSysGray,
// GSysClip). Reconstructed for dfsrc from dfbhd.exe (0x4f8ec0..0x4f9f30).
// The name of the file is ours.

#include <string.h>
#include "render1.h"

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
extern MATRIX g_GMatrix;                                     // 0xe9f428 (in the .bss of GLib2, P13)
GTarget *g_ModelTarget;                                      // 0xbea74c
GTarget *g_ModelTarget2;                                     // 0xb79ff8
int g_Unknownbea744;                                         // 0xbea744
int g_Unknownb807ac;                                         // 0xb807ac
int g_Unknownb807a8;                                         // 0xb807a8
int g_GSysFlags;                                             // 0xbea80c
GHWCAPS g_GSysCaps;                                          // 0xb80720
int g_Unknown64b4fc;                                         // 0x64b4fc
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
    g_GMatrix = *m;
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
    memset(g_Unknownbe8b70, 0, sizeof(g_Unknownbe8b70));
}

// 0x4f9e40
void FlushObjects(void)
{
    Unknown4fe810();
}

GEnvCube *g_EnvCube1;                                        // 0xb807a4
GEnvCube *g_EnvCube2;                                        // 0xbea748
GEnvCube *g_EnvCube3;                                        // 0xb807b4

// A vertex of the screen (GVERTEX without its destructor).
struct SCREENVERT {
    float x, y, z, rhw;
    DWORD diffuse;
    DWORD specular;
    float u0, v0;
    float u1, v1;
};

// 0x4f9980: the screen (w by h) multiplied by a grey (0x606060). near:
// the order of the stores of the corners (the scheduling).
void DarkenScreen(int w, int h)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    SCREENVERT v[4];
    float fw = (float)w;
    float fh = (float)h;

    v[0].x = 0;
    v[0].y = 0;
    v[1].x = fw;
    v[1].y = 0;
    v[2].x = 0;
    v[2].y = fh;
    v[3].x = fw;
    v[3].y = fh;
    v[0].z = 0.5f;
    v[1].z = 0.5f;
    v[2].z = 0.5f;
    v[3].z = 0.5f;
    v[0].rhw = 0.5f;
    v[1].rhw = 0.5f;
    v[2].rhw = 0.5f;
    v[3].rhw = 0.5f;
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
    *(DWORD *)&v[0] = 0xbe31d000;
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
