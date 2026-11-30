// shadow.cpp -- the shadows of the objects: a pool of 256 shadows, the
// targets that the shadows are drawn into (shadowztex), their textures
// and their vertex buffers.
// Reconstructed for dfsrc from dfbhd.exe (0x533d20..0x536af0).

#include <string.h>
#include "render.h"

extern "C" {
GTexture *Unknown4fa500(char *name, int a, int flags);       // 0x4fa500 (package P9)
}

// A shadow (0x6c bytes).
struct SHADOW {
    int unknown00;                              // +0x00
    int unknown04;                              // +0x04
    char unknown08[0x10 - 0x08];
    OBJECT *obj;                                // +0x10
    int target;                                 // +0x14, not 0: it has a target
    char unknown18[0x2c - 0x18];
    int index;                                  // +0x2c
    char unknown30[0x6c - 0x30];
    SHADOW() { memset(this, 0, sizeof(*this)); }
    ~SHADOW() {}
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
int g_ShadowUsed[64];                                        // 0xe13fc8
IUnknown *g_ShadowVB;                                        // 0xe0cafc
IUnknown *g_ShadowIB;                                        // 0xe0d3a0
int g_ShadowDepth;                                           // 0xe0caa0
extern int g_DepthFormat;                                    // 0xe9f74c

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
