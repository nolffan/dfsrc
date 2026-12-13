// lights.cpp -- the dynamic lights: the table of the lights (muzzle
// flashes, explosions, flares), their fades, the search of the lights
// that touch a box, the lights of Direct3D and the pixel shaders of the
// lit textures (texlightspot1d, texlight2d).
// The game's file (src/dfbhd/lights.cpp) in an older version, of which
// the object editor links the functions below (/OPT:REF).
// Reconstructed for dfsrc from df4oed.exe (0x41d500..0x41ee00).

#include <math.h>
#include <string.h>
#include "render.h"
#include "sky.h"
#include <d3dx8core.h>
#include "trace.h"

extern int g_CtrlRegs[256];                                  // 0x4df758 (lod.cpp)
#define g_FlickerRand (g_CtrlRegs[9])                       // 0xb5bb18

int g_LightBase = 6;                                         // 0x64c0b8, the first light of Direct3D
float g_LightColor[3] = { 1.0f, 1.0f, 1.0f };                // 0x64c0c0
#define g_SavedScales (g_CtrlRegs + 32)                      // 0xb5bb74, 4 registers

int g_NumFound;                                              // 0xbf6f08
int g_LightScale[4];                                         // 0xbf6f14
int g_ViewOwner2;                                            // 0xbf6f28
int g_ViewOwner;                                             // 0xbf6f30
int g_LightFrame;                                            // 0xbf6f34
GUserTexture *g_LightTexture;                                // 0xbf6f38
int g_ViewOwner2b;                                           // 0xbf6f40
LIGHT g_Lights[MAX_LIGHTS];                                  // 0xbf6f48
int g_FoundLights[MAX_LIGHTS];                               // 0xc4af4c
float g_AmbientB;                                            // 0xc4ef4c
int g_NumSet;                                                // 0xc4ef50
float g_AmbientR;                                            // 0xc4ef54
float g_AmbientG;                                            // 0xc4ef58
DWORD g_LightShader;                                         // 0xc4ef5c
int g_NumLights;                                             // 0xc4ef68
int g_ViewOwnerB;                                            // 0xc4ef6c
int g_LightsOff;                                             // 0xc4ef74
GMaterial *g_LightSpotMat;                                   // 0xbf6f10
GMaterial *g_LightMat;                                       // 0xbf6f3c
GMaterial *g_LightPSSpotMat;                                 // 0xbf6f2c
GMaterial *g_LightPSMat;                                     // 0xc4ef64
GTexture *g_TexLight2d;                                      // 0xc4af48
GTexture *g_TexLightSpot1d;                                  // 0xc4ef70
GTexture *g_TexLightCrn;                                     // 0xbf6f0c
GMaterial *g_LightColorMat;                                  // 0xc4ef60
GMaterial *g_LightCrnMat;                                    // 0xbf6f24
extern GTexture *g_StageTex[32];                             // 0xe9f728 (gpermute.cpp)
extern "C" {
void *fmem_TempAlloc(int size);                              // 0x563980 (nlib.h)
void fmem_TempFree(void *p);                                 // 0x5639f0 (nlib.h)
}

// The texture matrices of the stages 0 and 1 (GLib2's).
extern "C++" D3DMATRIX g_StageMatrix[24];
#define g_e9f528 (*(D3DXMATRIX *)((char *)&g_StageMatrix + 0x400)) // g_StageMatrix+0x400; 0xe9f528
#define g_e9f568 (*(D3DXMATRIX *)((char *)&g_StageMatrix + 0x440)) // g_StageMatrix+0x440; 0xe9f568
#define g_e9f5a8 (*(D3DXMATRIX *)((char *)&g_StageMatrix + 0x480)) // g_StageMatrix+0x480; 0xe9f5a8
extern D3DXMATRIX g_b808c8;                                  // 0xb808c8 (render1.h)

// 0x41d500
// dfbhd.exe 0x50c0a0: the 64 x 64 texels of a light texture: a cone (kind 1) or
// a gaussian spot (kind 2); the edges are black.
void FillLightTexture(unsigned int *bits, int size, int kind)
{
    int x, y;
    float fx, fy;
    float ex, ey;
    int v;

    switch (kind) {
    case 1:
        for (y = 0; y < size; y++) {
            for (x = 0; x < size; x++) {
                if (x == 0 || x == 63 || y == 0 || y == 63)
                    bits[y * 64 + x] = 0;
                else {
                    fx = (x * 2.0f + 1.0f) / size - 1.0f;
                    fy = (y * 2.0f + 1.0f) / size - 1.0f;
                    v = (int)((1.0 - (fy * fy + fx * fx)) * 255.0);
                    if (v < 0)
                        v = 0;
                    bits[y * 64 + x] = v * 0x10101 | 0xff000000;
                }
            }
        }
        break;
    case 2:
        for (y = 0; y < size; y++) {
            for (x = 0; x < size; x++) {
                fx = (x * 2.0f + 1.0f) / size - 1.0f;
                fy = (y * 2.0f + 1.0f) / size - 1.0f;
                if (x == 0 || x == 63 || y == 0 || y == 63)
                    bits[y * 64 + x] = 0;
                else {
                    ey = (float)exp(-(fy * fy * 4.0f));
                    ex = (float)exp(-(fx * fx * 4.0f));
                    v = (int)(ey * ex * 255.0f);
                    if (v < 0)
                        v = 0;
                    else if (v > 255)
                        v = 255;
                    bits[y * 64 + x] = v * 0x10101 | 0xff000000;
                }
            }
        }
        break;
    }
}

// 0x41d9e0
// dfbhd.exe 0x50c2b0: the textures of the lights (texlight2d: a spot, 64 x 64;
// texlightspot1d: the falloff of a spot, 64 x 8; texlightcrn: a cone,
// 128 x 128), their materials and, when the card has pixel shaders, the
// pixel shader of the lit textures and its two materials. Retail bug:
// it also fills a cube of 32 x 32 x 32 texels on the stack that nothing
// uses, and it does not release the code of the shader.
void InitLightShaders(void)
{
    DWORD cube[32 * 32 * 32];
    DWORD *bits;
    DWORD *bits2;
    int x, y, z;
    int v;
    GHWCAPS caps;
    GPERMDATA p;

    bits = (DWORD *)fmem_TempAlloc(0x10000);
    bits2 = (DWORD *)fmem_TempAlloc(0x10000);
    if (!bits || !bits2)
        return;
    FillLightTexture((unsigned int *)bits, 64, 2);
    g_TexLight2d = Ghw_CreateTexture("texlight2d", bits, 64, 64, 0, 0x40001);
    for (y = 0; y < 8; y++) {
        for (x = 0; x < 64; x++) {
            if (x == 0 || x == 63) {
                bits2[y * 64 + x] = 0xffffffff;
            } else if (x > 0) {
                v = (y + 1) * x >> 1;
                bits2[y * 64 + x] = v * 0x10101 | 0xff000000;
            } else {
                bits2[y * 64 + x] = 0xff000000;
            }
        }
    }
    g_TexLightSpot1d = Ghw_CreateTexture("texlightspot1d", bits2, 64, 8, 0, 0x40001);
    for (y = 0; y < 128; y++) {
        for (x = 0; x < 128; x++) {
            float fx, fy;

            fx = abs(x - 64) * (1.0f / 64.0f);
            fy = abs(y - 64) * (1.0f / 64.0f);
            if (x == 0 || x == 127 || y == 0 || y == 127) {
                bits[y * 128 + x] = 0;
            } else {
                v = (int)((0.4 - sqrt(fy * fy + fx * fx) * 0.45) * 255.0);
                if (v < 0)
                    v = 0;
                bits[y * 128 + x] = v * 0x10101 | 0xff000000;
            }
        }
    }
    g_TexLightCrn = Ghw_CreateTexture("texlightcrn", bits, 128, 128, 0, 1);
    for (z = 0; z < 32; z++) {
        for (y = 0; y < 32; y++) {
            for (x = 0; x < 32; x++) {
                float fx, fy, fz;

                fx = abs(x - 16) * (1.0f / 14.0f);
                fy = abs(y - 16) * (1.0f / 14.0f);
                fz = abs(z - 16) * (1.0f / 14.0f);
                if (x == 0 || x == 31 || y == 0 || y == 31 || z == 0 || z == 31) {
                    cube[(z * 32 + y) * 32 + x] = 0;
                } else {
                    v = (int)((1.0 - sqrt(fz * fz + fy * fy + fx * fx)) * 255.0);
                    if (v < 0)
                        v = 0;
                    cube[(z * 32 + y) * 32 + x] = v * 0x10101 | 0xff000000;
                }
            }
        }
    }
    g_LightTexture = 0;
    g_LightSpotMat = Ghw_NewColorMaterial2(0x17, 0x17, 0x600, 0);
    g_LightSpotMat->Set44(1, 0, 0, 0);
    g_LightSpotMat->SetStage(0, 0xc, 0x11);
    g_LightSpotMat->SetStage(1, 0xc, 0x12);
    g_LightMat = Ghw_NewColorMaterial2(0x17, 0x17, 0x602, 0);
    g_LightMat->Set44(1, 0, 0, 0);
    g_LightMat->SetStage(0, 0xc, 0x11);
    g_LightMat->SetStage(1, 0xc, 0x12);
    g_LightColorMat = Ghw_CreateColorMaterial(0x17, 0x16, 0x602, 6);
    g_LightCrnMat = Ghw_NewMaterial(g_TexLightCrn, 0x20602);
    g_LightCrnMat->Set44((BYTE *)0);
    Ghw_GetDeviceCaps(&caps);
    if (caps.pshaders && (unsigned)caps.filter >= 4) {
        char ps[] =
        "\r\n"
        " ps.1.1\r\n"
        "  tex t0\r\n"
        "  tex t1\r\n"
        "  tex t2\r\n"
        "  tex t3\r\n"
        "  mov\t\tr0, t0\r\n"
        "  dp3_sat\tr0, r0_bx2, t1_bx2\r\n"
        "  mov\t\tr1, t2\r\n"
        "  mul\t\tr1, r1, t3\r\n"
        "  mul\t\tr0, r0, r1\r\n"
        "  mul\t\tr0, r0, c0\r\n";
        IDirect3DDevice8 *dev = Ghw_GetDevice();
        ID3DXBuffer *code;

        memset(&p, 0, sizeof(p));
        code = 0;
        g_LightShader = 0;
        D3DXAssembleShader(ps, sizeof(ps) - 1, 0, 0, &code, 0);
        dev->CreatePixelShader((DWORD *)code->GetBufferPointer(), &g_LightShader);
        p.color[3] = 0;
        p.color[1] = 2;
        p.color[2] = 1;
        p.m_a4 = g_LightShader;
        g_LightPSSpotMat = Ghw_NewColorStageMaterial(0x10, 3, 0x17, 0x17, (GPERM *)&p, 0);
        g_LightPSSpotMat->Set44((BYTE *)0);
        g_LightPSSpotMat->SetStage(0, 0xd, 0x10);
        g_LightPSSpotMat->SetStage(2, 0xc, 0x11);
        g_LightPSSpotMat->SetStage(3, 0xc, 0x12);
        p.color[3] = 1;
        p.color[1] = 2;
        p.color[2] = 2;
        g_LightPSMat = Ghw_NewColorStageMaterial(0x10, 3, 0x17, 0x17, (GPERM *)&p, 0);
        g_LightPSMat->Set44((BYTE *)0);
        g_LightPSMat->SetStage(0, 0xd, 0x10);
        g_LightPSMat->SetStage(2, 0xc, 0x11);
        g_LightPSMat->SetStage(3, 0xc, 0x12);
    }
    g_StageTex[22] = g_TexLightSpot1d;
    g_StageTex[23] = g_TexLight2d;
    g_StageTex[24] = (GTexture *)g_LightTexture;
    fmem_TempFree(bits);
    fmem_TempFree(bits2);
}

// 0x41df40
// dfbhd.exe 0x50c7f0
void InitLights(void)
{
    g_NumLights = 0;
    g_LightsOff = 0;
    g_LightFrame = 0;
    memset(g_Lights, 0, sizeof(g_Lights));
    g_LightScale[0] = 0x10000;
    g_LightScale[1] = 0x10000;
    g_LightScale[2] = 0x10000;
    g_LightScale[3] = 0x10000;
    g_NumFound = 0;
    g_NumSet = 0;
    InitLightShaders();
}

// 0x41df90
// dfbhd.exe 0x50c840
void ResetLights(void)
{
    DisableAllLights();
    g_NumLights = 0;
    g_LightsOff = 0;
    g_LightFrame = 0;
    memset(g_Lights, 0, sizeof(g_Lights));
    g_LightScale[0] = 0x10000;
    g_LightScale[1] = 0x10000;
    g_LightScale[2] = 0x10000;
    g_LightScale[3] = 0x10000;
}

// 0x41dfd0
// dfbhd.exe 0x50c8c0
void FreeLights(void)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();

    DisableAllLights();
    if (g_LightTexture) {
        delete g_LightTexture;
        g_LightTexture = 0;
    }
    if (g_LightShader) {
        dev->DeletePixelShader(g_LightShader);
        g_LightShader = 0;
    }
    g_NumLights = 0;
}

extern GHWCAPS g_GSysCaps;                                   // 0xb80720 (gsys.cpp)

// A light that touches a box and its distance to the centre of the box.
struct LIGHTDIST {
    int i;
    int dist;
};

// 0x41e030
// dfbhd.exe 0x50d030: the light of Direct3D for a light; -1 if the light is off.
int GetD3DLight(int id, D3DLIGHT8 *out)
{
    LIGHT *l = &g_Lights[id & 0x7fff];
    D3DVECTOR pos;
    D3DCOLORVALUE c;

    if (!l->flags)
        return -1;
    if (l->flags & 2)
        return -1;
    VecToD3D(&pos, &l->pos);
    memset(out, 0, sizeof(D3DLIGHT8));
    out->Type = D3DLIGHT_POINT;
    out->Diffuse.r = l->r * l->intensity * g_LightColor[0] * 1.5f;
    out->Diffuse.g = l->g * l->intensity * g_LightColor[1] * 1.5f;
    out->Diffuse.b = l->b * l->intensity * g_LightColor[2] * 1.5f;
    if (l->flicker) {
        g_FlickerRand = g_Sky.randtable[((l->pos.x >> 14) + (l->pos.y >> 14) + g_Sky.randindex + (l->pos.z >> 15)) & 0xff];
        c = FlickerColor(l->flicker);
        out->Diffuse.r = c.r * out->Diffuse.r;
        out->Diffuse.g = c.g * out->Diffuse.g;
        out->Diffuse.b = c.b * out->Diffuse.b;
    }
    out->Position.x = pos.x;
    out->Position.y = pos.y;
    out->Position.z = pos.z;
    out->Range = l->radius * (1.25f / 65536);
    out->Attenuation0 = 1.0f;
    out->Attenuation1 = 0;
    out->Attenuation2 = 15.0f / (out->Range * out->Range);
    return 0;
}

// 0x41e180
// dfbhd.exe 0x50d1a0
void SetAllLights(void)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    D3DLIGHT8 light;
    int i;

    for (i = 0; i < g_NumLights; i++) {
        if (!GetD3DLight(i, &light))
            dev->SetLight(g_LightBase + i, &light);
    }
}

// 0x41d770
// dfbhd.exe 0x50d1f0
void SetLightView(int owner, int owner2)
{
    g_ViewOwner = owner;
    g_ViewOwnerB = owner2;
}

// EnableFoundLights calls it: not inline.
#pragma auto_inline(off)
// 0x41d790
// dfbhd.exe 0x50d230
int LightVisible(int id)
{
    LIGHT *l = &g_Lights[id & 0x7fff];

    if (l->owner) {
        if (l->owner != g_ViewOwner)
            return l->owner == g_ViewOwner2;
        if (g_ViewOwnerB) {
            if (l->owner2 != g_ViewOwnerB)
                return 0;
        } else if (l->owner2 != g_ViewOwner2b)
            return 0;
    }
    return 1;
}
#pragma auto_inline(on)

// 0x41d7f0
// dfbhd.exe 0x50d2a0: the constants of the light shaders for a light: its
// position and 1/radius, its colour and its attenuation.
int GetLightConsts(int id, float *pos, float *color, float *atten)
{
    LIGHT *l = &g_Lights[id & 0x7fff];
    float range;
    D3DCOLORVALUE c;

    if (!(id & LIGHT_ID))
        return -1;
    if (!l->flags)
        return -1;
    if (l->flags & 2)
        return -1;
    VecToD3D((D3DVECTOR *)pos, &l->pos);
    pos[3] = 65536.0f / l->radius;
    color[0] = l->r * l->intensity * g_LightColor[0];
    color[1] = l->g * l->intensity * g_LightColor[1];
    color[2] = l->b * l->intensity * g_LightColor[2];
    color[3] = 1.0f;
    if (l->flicker) {
        g_FlickerRand = g_Sky.randtable[((l->pos.x >> 14) + (l->pos.y >> 14) + g_Sky.randindex + (l->pos.z >> 15)) & 0xff];
        c = FlickerColor(l->flicker);
        color[0] = c.r * color[0];
        color[1] = c.g * color[1];
        color[2] = c.b * color[2];
    }
    range = l->radius * (1.25f / 65536);
    atten[0] = 1.0f;
    atten[1] = 0;
    atten[3] = 1.0f;
    atten[2] = 15.0f / (range * range);
    return 0;
}

// 0x41d920
// dfbhd.exe 0x50d3f0
void DisableAllLights(void)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    int i;

    for (i = 0; i < g_NumLights; i++)
        dev->LightEnable(g_LightBase + i, FALSE);
}


// 0x41e1d0
// dfbhd.exe 0x50d4a0 (near: the add of the last loop has its registers swapped):
// FindLights for the box min..max that also sets the lights of
// Direct3D: it disables all of them and enables the nearest four.
void SetBoxLights(VECTOR *min, VECTOR *max)
{
    int i;
    int j;
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    LIGHT *l;
    int n;
    int in;
    int count;
    LIGHTDIST t;
    int dx, dz, dy;
    count = 0;
    LIGHTDIST list[64];
    n = 0;
    g_NumFound = 0;
    g_NumSet = 0;
    if (g_LightsOff)
        return;
    l = g_Lights;
    for (i = 0; i < g_NumLights; i++, l++) {
        in = 1;
        if ((l->flags == 0 || (l->flags & 2)) != 0)
            in = 0;
        else {
            if (l->min.x > max->x)
                in = 0;
            if (l->min.y > max->y)
                in = 0;
            if (l->min.z > max->z)
                in = 0;
            if (l->max.x < min->x)
                in = 0;
            if (l->max.y < min->y)
                in = 0;
            if (l->max.z < min->z || (in && ++count >= 64))
                in = 0;
        }
        dev->LightEnable(g_LightBase + i, FALSE);
        if (in) {
            list[n].i = i;
            dx = l->pos.x - ((min->x + max->x) >> 1);
            dy = l->pos.y - ((min->y + max->y) >> 1);
            dz = l->pos.z - ((min->z + max->z) >> 1);
            list[n].dist = FixedMul(dx, dx) + FixedMul(dy, dy) + FixedMul(dz, dz);
            n++;
        }
    }
    for (i = 0; i < n - 1; i++) {
        for (j = 0; n - 1 > j; j++) {
            if (list[j].dist > list[j + 1].dist) {
                t = list[j];
                list[j] = list[j + 1];
                list[j + 1] = t;
            }
        }
    }
    g_NumSet = n;
    for (i = 0; i < n; i++)
        g_FoundLights[i] = list[i].i | LIGHT_ID;
    if (n > 4)
        n = 4;
    for (i = 0; i < n; i++)
        dev->LightEnable(list[i].i + g_LightBase, TRUE);
    g_NumFound = n;
}

// 0x41d960
// dfbhd.exe 0x50d6c0 (near: the compiler puts the block of the owner before the
// disable, retail after it; the blocks after the return with gotos and
// one condition with ?: do not give it; retail's lea has id as the base): enables the lights that FindLights found and that the view
// can see (four at most) and disables the others.
int EnableFoundLights(void)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    int n = 0;
    int i;
    int light;

    for (i = 0; i < g_NumSet; i++) {
        light = (g_FoundLights[i] & 0x7fff) + g_LightBase;
        if (LightVisible(g_FoundLights[i]) && n < 4) {
            dev->LightEnable(light, TRUE);
            n++;
        } else {
            dev->LightEnable(light, FALSE);
        }
    }
    return 1;
}

extern "C++" D3DXMATRIX g_Unknownbea768;                     // (its file)
#define g_bea768 (*(D3DXMATRIX *)((char *)&g_Unknownbea768)) // 0xbea768
extern "C" {
void MatrixRow0(MATRIX *m, VECTOR *v);                       // 0x55e310 (fixmath.cpp)
void MatrixRow1(MATRIX *m, VECTOR *v);                       // 0x55e2f0 (fixmath.cpp)
int PackColor(float r, float g, float b);                    // 0x4fc310 (render1.h)
void DrawWakePrims(int type, void *verts, unsigned count);   // 0x4ebd70 (P9)
int ObjectMask(OBJECT *obj, int bit);                        // 0x524c10 (render.cpp)
extern char g_Camera[];                                      // 0x715930 (render.cpp)
}

// A vertex of a halo (0x24 bytes).
struct HALOVTX {
    D3DXVECTOR3 pos;                            // +0x00
    DWORD diffuse;                              // +0x0c
    DWORD specular;                             // +0x10
    float u, v;                                 // +0x14
    float u2, v2;                               // +0x1c
};

#pragma warning(disable: 4035)
// The view depth of v (row 0 of the matrix m, 2.22 rounded) without the
// translation.
inline int HaloDepth(int *m, VECTOR *v)
{
    __asm {
        mov esi, m
        mov edi, v
        mov eax, [esi]
        imul dword ptr [edi]
        mov ebx, eax
        mov eax, [esi+4]
        mov ecx, edx
        imul dword ptr [edi+4]
        add ebx, eax
        mov eax, [esi+8]
        adc ecx, edx
        imul dword ptr [edi+8]
        add eax, ebx
        adc edx, ecx
        add eax, 0x200000
        adc edx, 0
        shrd eax, edx, 22
    }
}

// The distance (16.16) from the eye. Retail has it inline in
// DrawLightHalos; cl does not inline a function with __asm without
// __forceinline.
__forceinline int HaloDist(int x, int y, int z)
{
    int d;

    __asm {
        mov eax, x
        imul x
        mov ebx, eax
        mov ecx, edx
        mov eax, y
        imul y
        add ebx, eax
        adc ecx, edx
        mov eax, z
        imul z
        add eax, ebx
        adc edx, ecx
        shrd eax, edx, 16
        mov d, eax
    }
    if (d > 0x800000) {
        __asm {
            fild d
            fsqrt
            fistp d
        }
        return d << 8;
    }
    d <<= 8;
    __asm {
        fild d
        fsqrt
        fistp d
    }
    return d << 4;
}
#pragma warning(default: 4035)

#define CAMEYE (*(VECTOR *)(g_Camera + 0x04))                // 0x715934
#define CAMROW0 ((int *)(g_Camera + 0xbc))                   // 0x7159ec
#define CAMROW0T (*(int *)(g_Camera + 0xc8))                 // 0x7159f8
#define CAMNEAR (*(int *)(g_Camera + 0x78))                  // 0x7159a8

// 0x41e400
// dfbhd.exe 0x50de30: the halos of the lights: three quads that face the eye at
// each light that can be seen (masked: only the lights of the objects
// that are drawn), faded by the fog, in batches of 32 quads.
// near: the x87 order of the corners. Wave 4 (2140 of 2220 bytes):
// retail keeps the factor of `right *=` and `up *=` on the FPU stack
// (`fmul %st(1),%st`, 0x50e18b): the argument is an expression, not a
// variable (done for these two: `right *= (hr = rad * 0.5f); up *= rad *
// 0.5f;`). The colour product starts with l->r (0x50e087): `g_LightColor[0]
// * (l->r * l->intensity)` (done). Not done: the same check for `dir *=
// off`, `right *= 0.66f` and the code after 0x50e1c2 (the direction: retail
// keeps dir.y in a slot, ours keeps other terms), and the zero stores of
// the prologue (retail has 7 more at 0x50de5f: probably a larger local
// aggregate that is set to 0).
void DrawLightHalos(int masked)
{
    HALOVTX verts[0xc0];
    D3DXVECTOR3 uv[6];
    D3DXVECTOR3 pos[6];
    D3DXMATRIX m;
    D3DCOLORVALUE fc;
    IDirect3DDevice8 *dev;
    LIGHT *l;
    int i, k;
    int n;
    VECTOR p;
    int dx, dy, dz;
    int d;
    float rad;
    float col[3];
    D3DXVECTOR3 c;
    D3DXVECTOR3 right;
    D3DXVECTOR3 up;
    D3DXVECTOR3 dir;
    D3DXVECTOR3 q0, q1;
    float hr;
    float a;
    float len;
    float off;
    int layers;
    DWORD color;

    dev = Ghw_GetDevice();
    if (g_LightsOff)
        return;
    D3DXMatrixIdentity(&m);
    dev->SetTransform(D3DTS_WORLD, &m);
    Ghw_SetBlendMode(2);
    Ghw_SelectMaterial(g_LightCrnMat, 0x500000);
    n = 0;
    for (i = 0, l = g_Lights; i < g_NumLights; i++, l++) {
        if (!l->flags || (l->flags & 2))
            continue;
        if (masked && l->owner && !ObjectMask((OBJECT *)l->owner, l->owner2))
            continue;
        p = l->pos;
        if (l->flags & 0x100)
            p.z -= l->radius >> 1;
        switch (g_LightFrame & 3) {
        case 0:
            p.x += 0x200;
            break;
        case 1:
            p.x -= 0x200;
            break;
        case 2:
            p.y += 0x200;
            break;
        case 3:
            p.y -= 0x200;
            break;
        }
        dx = p.x - CAMEYE.x;
        dy = p.y - CAMEYE.y;
        dz = p.z - CAMEYE.z;
        d = HaloDist(dx, dy, dz);
        if (!d || d > 0x640000)
            continue;
        if (HaloDepth(CAMROW0, &p) + CAMROW0T <= CAMNEAR)
            continue;
        rad = l->radius * (1.0f / 65536.0f);
        col[0] = g_LightColor[0] * (l->r * l->intensity) * 0.0625f;
        col[1] = g_LightColor[1] * (l->g * l->intensity) * 0.0625f;
        col[2] = g_LightColor[2] * (l->b * l->intensity) * 0.0625f;
        if (l->flicker) {
            g_FlickerRand = g_Sky.randtable[((l->pos.x >> 14) + (l->pos.y >> 14) + g_Sky.randindex + (l->pos.z >> 15)) & 0xff];
            fc = FlickerColor(l->flicker);
            col[0] = fc.r * col[0];
            col[1] = fc.g * col[1];
            col[2] = fc.b * col[2];
        }
        VecToD3D((D3DVECTOR *)&c, &p);
        MatrixRow0((MATRIX *)&g_b808c8, (VECTOR *)&right);
        MatrixRow1((MATRIX *)&g_b808c8, (VECTOR *)&up);
        right *= (hr = rad * 0.5f);
        up *= rad * 0.5f;
        dir.x = g_b808c8._41 - c.x;
        dir.y = g_b808c8._42 - c.y;
        dir.z = g_b808c8._43 - c.z;
        len = D3DXVec3Length(&dir);
        if (len != 0.0f) {
            len = 1.0f / len;
            dir.x = len * dir.x;
            dir.y = len * dir.y;
            dir.z = len * dir.z;
        } else {
            dir.x = dir.y = dir.z = 0.0f;
        }
        off = rad * 0.1f;
        dir *= off;
        uv[0].x = 0;
        uv[0].y = 0;
        uv[1].x = 1.0f;
        uv[1].y = 0;
        uv[2].x = 0;
        uv[2].y = 1.0f;
        uv[3].x = 1.0f;
        uv[3].y = 0;
        uv[4].x = 1.0f;
        uv[4].y = 1.0f;
        uv[5].x = 0;
        uv[5].y = 1.0f;
        layers = 3;
        do {
            c += dir;
            a = (g_bea768._33 * c.z + g_bea768._23 * c.y + g_bea768._13 * c.x + g_bea768._43) / hr;
            if (a > 1.0f)
                a = 1.0f;
            else if (a < 0.0f)
                a = 0.0f;
            color = PackColor(a * col[0], a * col[1], a * col[2]);
            q0 = c - right;
            q1 = right + c;
            pos[0] = q0 + up;
            pos[1] = q1 + up;
            pos[2] = q0 - up;
            pos[3] = q1 + up;
            pos[4] = q1 - up;
            pos[5] = q0 - up;
            for (k = 0; k < 6; k++) {
                verts[n + k].pos = pos[k];
                verts[n + k].diffuse = color;
                verts[n + k].specular = 0;
                verts[n + k].u = uv[k].x;
                verts[n + k].v = uv[k].y;
                verts[n + k].u2 = 0.5f;
                verts[n + k].v2 = 0.5f;
            }
            n += 6;
            if (n >= 0xc0) {
                DrawWakePrims(4, verts, n);
                n = 0;
            }
            right *= 0.66f;
            up *= 0.66f;
            c += dir;
        } while (--layers);
    }
    if (n)
        DrawWakePrims(4, verts, n);
}

// 0x41ee00: the halos of all the lights (the editor does not mask them).
void DrawHalos(void)
{
    DrawLightHalos(0);
}
