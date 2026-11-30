// shadow.cpp -- the shadows of the objects: a pool of 256 shadows, the
// targets that the shadows are drawn into (shadowztex), their textures
// and their vertex buffers.
// Reconstructed for dfsrc from dfbhd.exe (0x533d20..0x536af0).

#include <string.h>
#include "render.h"

extern "C" {
GTexture *Unknown4fa500(char *name, int a, int flags);       // 0x4fa500 (package P9)
void PushGState(void);                                       // 0x4f8f40 (render1.h)
void PopGState(void);                                        // 0x4f8f80 (render1.h)
void SunDirF(float *v);                                      // 0x4f9e50 (render1.h)
void Unknown4fcb70(void *m);                                 // 0x4fcb70 (texcache.cpp)
}

extern OBJECT *g_Player;                                     // 0x96c290
extern int g_7f2dd0;                                         // 0x7f2dd0
extern int g_96c3e8;                                         // 0x96c3e8 (world.h: g_PlayerState.flag20)
extern int g_ShadowDetail;                                   // 0x9f20c4

// A shadow (0x6c bytes).
struct SHADOW {
    int kind;                                   // +0x00
    int unknown04;                              // +0x04
    char unknown08[0x10 - 0x08];
    OBJECT *obj;                                // +0x10
    int target;                                 // +0x14, not 0: it has a target
    char unknown18[0x24 - 0x18];
    int size;                                   // +0x24
    int size1;                                  // +0x28
    int index;                                  // +0x2c
    char unknown30[0x58 - 0x30];
    D3DXVECTOR3 dir;                            // +0x58
    char unknown64[0x6c - 0x64];
    SHADOW() { memset(this, 0, sizeof(*this)); }
    ~SHADOW() {}
    void Draw();                                                // 0x533f40
    void DrawTarget();                                          // 0x534210
};

// The pool of the shadows: the static member of a template (its
// destructor is guarded).
template <class T> class CShadowPool {
public:
    static T s_Items[256];
};

SHADOW CShadowPool<SHADOW>::s_Items[256];                    // 0xe0d3c8
#define g_Shadows CShadowPool<SHADOW>::s_Items

D3DXMATRIX g_ShadowMatrix;                                   // (an empty constructor, 0x533d80)
GTarget *g_ShadowTargets[12];                                // 0xe14164
int g_ShadowSizes[12];                                       // 0xe14088
int g_ShadowUsed[48];                                        // 0xe13fc8
GHWCAPS g_ShadowCaps;                                        // 0xe0cb08
D3DXVECTOR3 g_ShadowSun;                                     // 0xe0cb90, the direction of the light
int g_NumShadows;                                            // 0xe0ca70
IUnknown *g_ShadowVB;                                        // 0xe0cafc
IUnknown *g_ShadowIB;                                        // 0xe0d3a0
int g_ShadowDepth;                                           // 0xe0caa0
extern int g_DepthFormat;                                    // 0xe9f74c
int g_ShadowLights;                                          // 0xe0ca84
int g_ShadowTime;                                            // 0xe0cb00
int g_ShadowCount;                                           // 0xe0caa4
int g_ShadowAvg;                                             // 0xe0cb9c
int g_ShadowLevel;                                           // 0xe14294
GTarget *g_ShadowTarget2;                                    // 0xe142a0
int g_ShadowTarget2W;                                        // 0xe142a4
int g_ShadowTarget2H;                                        // 0xe142a8

// 0x5347c0
void ReleaseShadowBuffers(void)
{
    if (g_ShadowVB) {
        g_ShadowVB->Release();
        g_ShadowVB = 0;
    }
    if (g_ShadowIB) {
        g_ShadowIB->Release();
        g_ShadowIB = 0;
    }
}

// 0x534800
void InitShadowDepth(void)
{
    InitShadowStates();
    g_DepthFormat = g_ShadowDepth;
}

// 0x534810: the direction of the light of the shadows (from the sun).
void InitShadowLight(void)
{
    float l;

    Ghw_GetDeviceCaps(&g_ShadowCaps);
    SunDirF((float *)&g_ShadowSun);
    g_ShadowSun = -g_ShadowSun;
    g_NumShadows = 0;
    g_ShadowLevel = 12;
    memset(g_ShadowUsed, 0, sizeof(g_ShadowUsed));
    l = 1.0f / D3DXVec3Length(&g_ShadowSun);
    g_ShadowSun *= l;
}

// 0x534af0: the material of a texture of the shadows.
GMaterial *LoadShadowMaterial(char *name)
{
    GTexture *tex;
    GMaterial *mat;

    tex = Unknown4fa500(name, 0, 0x40101);
    if (!tex)
        return 0;
    mat = Ghw_NewMaterial(tex, 0x420231);
    if (mat) {
        mat->Set44(1, 0, 0, 0);
        mat->SetStage(0, 0xc, 0xa);
    }
    return mat;
}

// 0x534b50
void RestoreShadowStates(void)
{
    InitShadowStates();
}

// 0x534b60: twelve targets of 256 x 256 pixels and smaller.
void CreateShadowTargets(void)
{
    int size = 0x100;
    int i;

    for (i = 0; i < 12; i++) {
        g_ShadowTargets[i] = GTarget_NewDepth(size, size, 0);
        g_ShadowSizes[i] = size;
        if ((i & 1) && size > 0x20)
            size >>= 1;
    }
}

// 0x534ba0
void FreeShadowTargets(void)
{
    int i;

    for (i = 0; i < 12; i++) {
        if (g_ShadowTargets[i]) {
            GTarget_Delete(g_ShadowTargets[i]);
            g_ShadowTargets[i] = 0;
        }
    }
}

// 0x534bd0
void RemoveShadow(OBJECT *obj)
{
    SHADOW *s;

    if (obj->unknown15a) {
        s = &g_Shadows[obj->unknown15a & 0x7fff];
        if (s->target)
            g_ShadowUsed[s->index] = 0;
        memset(s, 0, sizeof(SHADOW));
    }
}

// The size of an object for its shadow (OBJDEF +0xe8, +0xec).
#define DEFSIZE1(d) (*(float *)((char *)(d) + 0xe8))
#define DEFSIZE2(d) (*(float *)((char *)(d) + 0xec))

// 0x534c20: the shadow of obj (a new one if it has none); its id is the
// index | 0x8000, 0 when all 256 are used.
// near: our compilers load both sizes and use fcompp; retail uses fcomp.
int AddShadow(OBJECT *obj, int kind)
{
    SHADOW *s = 0;
    int id = 0;
    int i, n;

    for (i = 0; i < g_NumShadows; i++) {
        if (g_Shadows[i].obj == obj) {
            s = &g_Shadows[i];
            id = i | 0x8000;
        }
    }
    if (!s) {
        if (g_NumShadows < 256) {
            id = g_NumShadows | 0x8000;
            s = &g_Shadows[g_NumShadows++];
        } else {
            return 0;
        }
    }
    s->obj = obj;
    s->kind = kind;
    s->target = 0;
    s->unknown04 = 0;
    s->dir = g_ShadowSun;
    if (!kind) {
        n = (int)(DEFSIZE1(obj->def) > DEFSIZE2(obj->def) ? DEFSIZE1(obj->def) : DEFSIZE2(obj->def)) + 7;
        if (n < 2)
            n = 2;
        else if (n > 20)
            n = 20;
    } else {
        n = 8;
    }
    s->size = n;
    s->size1 = n + 1;
    return id;
}

// 0x5354a0: draws the shadows.
void DrawShadows(void)
{
    int i;
    int m[24];

    memset(m, 0, sizeof(m));
    Unknown4fcb70(m);
    DisableFoundLights();
    for (i = 0; i < g_NumShadows; i++) {
        if (g_Shadows[i].target && g_Shadows[i].size >= 2 && g_Shadows[i].obj
            && !(g_Shadows[i].obj->flags & 2)
            && (g_Shadows[i].obj != g_Player || g_7f2dd0 || (!g_96c3e8 && g_ShadowDetail >= 2))) {
            if (g_Shadows[i].kind && g_Shadows[i].unknown04) {
                Ghw_SetBlendMode(3);
                g_Shadows[i].DrawTarget();
            } else {
                Ghw_SetBlendMode(0);
                g_Shadows[i].Draw();
            }
        }
    }
}

// 0x536070: the lights off for the drawing of the shadows.
void ShadowLightsOff(void)
{
    IDirect3DDevice8 *dev;

    g_ShadowLights = 0;
    PushGState();
    dev = Ghw_GetDevice();
    dev->LightEnable(0, FALSE);
    dev->LightEnable(2, FALSE);
    dev->LightEnable(3, FALSE);
}

// 0x5360b0
void ShadowLightsOn(void)
{
    IDirect3DDevice8 *dev;

    PopGState();
    dev = Ghw_GetDevice();
    dev->LightEnable(0, TRUE);
    dev->LightEnable(2, TRUE);
    dev->LightEnable(3, TRUE);
    dev->LightEnable(4, FALSE);
}

// 0x536100: the time that the shadows took (of n shadows) sets the level
// of the shadows, 1..12.
void SetShadowTime(int t, int n)
{
    int avg;

    g_ShadowTime = t;
    g_ShadowCount = n;
    if (n)
        avg = g_ShadowAvg = (t / n + g_ShadowAvg) >> 1;
    else
        avg = g_ShadowAvg;
    if (t > 10000) {
        if (g_ShadowLevel > 1)
            g_ShadowLevel--;
    } else if (avg + t < 12 && g_ShadowLevel < 12) {
        g_ShadowLevel++;
    }
}

// 0x536170
void CreateShadowTarget2(void)
{
    g_ShadowTarget2W = g_ShadowTarget2H = 0x80;
    g_ShadowTarget2 = GTarget_New(0x80, 0x80);
}

// 0x536190
void FreeShadowTarget2(void)
{
    if (g_ShadowTarget2) {
        GTarget_Delete(g_ShadowTarget2);
        g_ShadowTarget2 = 0;
    }
}
