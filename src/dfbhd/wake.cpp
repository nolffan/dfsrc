// wake.cpp -- the wakes and the splashes on the water, and the release
// and restore of the renderer's device objects (they call the other
// renderer files). Reconstructed for dfsrc from dfbhd.exe
// (0x4eb490..0x4ebea0). The name of the file is ours.

#include <math.h>
#include <string.h>
#include "glib.h"
#include "render1.h"

extern "C" char g_NoText[];                                  // 0x71e014 (dcb.cpp)
extern int g_Unknowne90a0c;                                  // 0xe90a0c

// A static member of the class: its destructor at exit has a guard
// (0x4eb4c0, the flag 0xaa8eac); that of a global array has none.
SPLASH SPLASH::all[128];                                     // 0xb19868 (0x4eb490)

// The vertices of the wakes (0x4eb4f0: an empty constructor).
struct WAKEVERTS {
    char data[0x70000];
    WAKEVERTS() {}
};
WAKEVERTS g_WakeVerts;                                       // 0xaa9848
GVertexBuffer g_WakeVB;                                      // 0xaa9828 (0x4eb500)
GIndexBuffer g_WakeIB;                                       // 0xaa9810 (0x4eb530)

WAKE g_Wakes[100];                                           // 0xaa8eb0
int g_WakeFrame;                                             // 0xaa8ea8
float g_WakePhase;                                           // 0xb19848
IDirect3DIndexBuffer8 *g_SplashIB;                           // 0xaa9844
IDirect3DVertexBuffer8 *g_SplashVB;                          // 0xb1984c
GMaterial *g_WakeMat;                                        // 0xb19854
GTexture *g_WakeTex;                                         // 0xb19858
GTexture *g_WakeGrad;                                        // 0xb1a468
int g_NumWakes;                                              // 0xb19860

// 0x4eb670: the splashes grow for 12 frames and shrink for 20; then they
// are removed (the later ones move down). near: retail keeps a pointer for
// each field and computes the index from the pointer of `used`.
static const float s_PhaseStep = 0.6032639741897583f;
static const float s_PhaseAdd = 2.0f;
static const float s_PhaseScale = 0.00390625f;

void UpdateSplashes(void)
{
    int i, j, t;

    g_WakePhase += (sin(++g_WakeFrame * s_PhaseStep) + s_PhaseAdd) * s_PhaseScale;
    for (i = 0; i < 128; i++) {
        if (!SPLASH::all[i].used)
            continue;
        t = ++SPLASH::all[i].time;
        if (t < 12) {
            SPLASH::all[i].scale = t * 0.0833333358168602f * SPLASH::all[i].size;
        } else if (t < 32) {
            SPLASH::all[i].scale = (32 - t) * 0.05f * SPLASH::all[i].size;
        } else {
            SPLASH::all[i].used = 0;
            if (i < 127) {
                for (j = i; j < 127; j++)
                    SPLASH::all[j] = SPLASH::all[j + 1];
            }
            i--;
        }
    }
}

// A vertex of the splashes (0x24 bytes).
struct SPLASHVERT {
    float x, y, z;
    DWORD color;                                // +0x0c
    int unknown10;
    float u0, v0;                               // +0x14
    float u1, v1;                               // +0x1c
};

// 0x4eb790: the buffers of the splashes: a disc of 9 rings of 19 points
// (every 20 degrees) and the 8 x 18 quads between them. near: retail
// converts the ring through the slot of r (-0xc), ours through that of
// the point (-0x10). Function-scope locals, the order of the declarations,
// n in the inner block, j and i for the loops and a float local for the
// ring do not change it.
void CreateWakeBuffers(void)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    WORD *idx;
    SPLASHVERT *v;
    int base, j, i;

    dev->CreateIndexBuffer(0x6c0, D3DUSAGE_WRITEONLY, D3DFMT_INDEX16, D3DPOOL_DEFAULT, &g_SplashIB);
    g_SplashVB = 0;
    dev->CreateVertexBuffer(0x180c, D3DUSAGE_WRITEONLY, 0x2c2, D3DPOOL_DEFAULT, &g_SplashVB);
    if (g_SplashIB->Lock(0, 0, (BYTE **)&idx, 0) >= 0) {
        base = 0;
        for (j = 0; j < 8; j++) {
            for (i = 0; i < 18; i++) {
                *idx++ = base + i;
                *idx++ = i + 19 + base;
                *idx++ = i + 20 + base;
                *idx++ = base + i;
                *idx++ = i + 20 + base;
                *idx++ = i + 1 + base;
            }
            base += 19;
        }
        g_SplashIB->Unlock();
    }
    if (g_SplashVB->Lock(0, 0, (BYTE **)&v, 0) >= 0) {
        int ring, n;

        for (ring = 0; ring < 9; ring++) {
            float r = ring + 0.1f;
            float fv = ring * 0.25f;
            float fv1 = ring * 0.125f;

            for (n = 0; n < 19; n++) {
                float a = n * 0.34906587f;

                v->x = (float)sin(a) * r * 2.5f;
                v->y = 0;
                v->z = (float)cos(a) * r * 2.5f;
                v->color = 0xff606060;
                v->unknown10 = 0;
                v->u0 = n * 0.22222222f;
                v->v0 = fv;
                v->u1 = n * 0.055555556f;
                v->v1 = fv1;
                v++;
            }
        }
        g_SplashVB->Unlock();
    }
}

extern int g_Unknown9f3730;                                  // 0x9f3730, a count of frames
extern "C" void VecToD3D(D3DVECTOR *out, VECTOR *v);         // 0x55d5d0 (fixmath.cpp)

static inline void TranslateMatrix(D3DMATRIX *m, float x, float y, float z)
{
    memset(m, 0, sizeof(*m));
    m->_11 = m->_22 = m->_33 = m->_44 = 1.0f;
    m->_41 = x;
    m->_42 = y;
    m->_43 = z;
}

static inline void TextureMatrix(D3DMATRIX *m, float u, float v)
{
    memset(m, 0, sizeof(*m));
    m->_31 = u;
    m->_32 = v;
    m->_11 = m->_22 = m->_33 = m->_44 = 1.0f;
}
// Ghw_Draw2D (glib.h) with its third argument as a matrix.
typedef void (*DRAW2DFN)(int a, int b, D3DMATRIX *m);

// 0x4eb960: the splash at the water level, its texture moved by the time.
// near: retail pushes the address of the texture matrix before the store
// of _31, ours after the store of _32.
void SPLASH::Draw()
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    VECTOR p;
    D3DVECTOR v;
    D3DMATRIX m;
    D3DMATERIAL8 mat;

    if (!g_WakeMat)
        return;
    p.x = x;
    p.y = z;
    p.z = g_Sky.water;
    VecToD3D(&v, &p);
    TranslateMatrix(&m, v.x, v.y, v.z);
    dev->SetTransform(D3DTS_WORLD, &m);
    dev->SetRenderState(D3DRS_AMBIENT, 0xffffff);
    memset(&mat, 0, sizeof(mat));
    mat.Ambient.r = 0.4f;
    mat.Ambient.g = 0.4f;
    mat.Ambient.b = 0.4f;
    mat.Diffuse.a = scale;
    dev->SetMaterial(&mat);
    Ghw_SelectMaterial(g_WakeMat, 0x100000);
    TextureMatrix(&m, (g_Unknown9f3730 & 0x1ff) * 0.001953125f, (g_Unknown9f3730 & 0x3ff) * -0.01171875f);
    ((DRAW2DFN)Ghw_Draw2D)(0, 8, &m);
    dev->SetStreamSource(0, g_SplashVB, 0x24);
    dev->SetIndices(g_SplashIB, 0);
    dev->SetVertexShader(0x2c2);
    dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0xab, 0, 0x120);
    Ghw_SelectMaterial(Ghw_GetMaterial(1), 0);
}

// 0x4eb560: before the device is reset.
void ReleaseRender(void)
{
    Unknown5382e0();
    FreeLightShaders();
    g_Lod.Release();
    FreeOceanVB();
    ReleaseShadowBuffers();
    FreeWakeBuffers();
    FreeScorchBuffers();
    ParticlesRestore();
    FreeModelBuffers();
    Unknown53f6e0();
    FreeShaderTargets();
}

// 0x4eb5e0: after the device is reset.
void RestoreRender(void)
{
    CreateShaderTargets();
    ResetTerrainTargets();
    RebuildModels();
    ParticlesLost();
    InitScorchBuffers();
    InitWakeBuffers();
    InitShadowDepth();
    InitOceanVB();
    g_Lod.Restore();
    Unknown4fd330();
    g_Unknowne90a0c = 0;
    Unknown4f9790();
    RestoreLightShaders();
}

// 0x4ebb30
void InitWakeBuffers(void)
{
    CreateWakeBuffers();
    g_WakeVB.Init(0x2c2, 0x24, 0x400);
    g_WakeIB.Init(0x400);
}

// 0x4ebb60: the test of g_WakeMat is a separate statement after the if/else
// (the zero path then jumps over it).
void LoadWakeTextures(void)
{
    g_WakeTex = LoadTexture2("wake5.tga", g_NoText, 0, 0x100000);
    g_WakeGrad = LoadTexture2("wakegrad.tga", g_NoText, 0, 0x100000);
    if (g_WakeTex && g_WakeGrad)
        g_WakeMat = Ghw_NewMaterial2(g_WakeTex, g_WakeGrad, 0x651, 2);
    else
        g_WakeMat = 0;
    if (g_WakeMat)
        g_WakeMat->Set44(1, 0, 0, 0);
}

// 0x4ebbe0
void FreeWakeBuffers(void)
{
    g_WakeIB.Free();
    g_WakeVB.Free();
    if (g_SplashIB) {
        g_SplashIB->Release();
        g_SplashIB = 0;
    }
    if (g_SplashVB) {
        g_SplashVB->Release();
        g_SplashVB = 0;
    }
}

// 0x4ebc30
void FreeWakeTextures(void)
{
    Ghw_DestroyMaterial(g_WakeMat);
    Ghw_DestroyTexture(g_WakeTex);
    Ghw_DestroyTexture(g_WakeGrad);
    g_WakeMat = 0;
    g_WakeTex = 0;
    g_WakeGrad = 0;
}

static inline SPLASH *FreeSplash(void)
{
    int i;

    for (i = 0; i < 128; i++) {
        if (!SPLASH::all[i].used)
            return &SPLASH::all[i];
    }
    return 0;
}

// 0x4ebc70
void AddSplash(int x, int z, float size)
{
    SPLASH *s = FreeSplash();

    if (s) {
        s->used = 1;
        s->x = x & 0xfffe0000;
        s->z = z & 0xfffe0000;
        s->size = size;
        s->time = 0;
    }
}

// 0x4ebcd0
void DrawSplashes(void)
{
    int i;

    for (i = 0; i < 128; i++) {
        if (SPLASH::all[i].used)
            SPLASH::all[i].Draw();
    }
}

// 0x4ebcf0
void UpdateWakes(void)
{
    int i;

    UpdateSplashes();
    for (i = 0; i < g_NumWakes; i++) {
        if (g_Wakes[i].time && --g_Wakes[i].time == 0) {
            g_Wakes[i] = g_Wakes[g_NumWakes - 1];
            i--;
            g_NumWakes--;
        }
    }
}

// 0x4ebd70: draw vertices (0x24 bytes each) through the wake buffer.
void DrawWakePrims(int type, void *verts, unsigned count)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    unsigned start;
    void *data;

    dev->SetVertexShader(0x2c2);
    dev->SetStreamSource(0, g_WakeVB.m_pVB, 0x24);
    data = 0;
    if (g_WakeVB.Lock(count, &start, &data))
        return;
    memcpy(data, verts, count * 0x24);
    g_WakeVB.Unlock();
    if (type == D3DPT_TRIANGLELIST)
        dev->DrawPrimitive(D3DPT_TRIANGLELIST, start, count / 3);
    else if (type == D3DPT_TRIANGLESTRIP)
        dev->DrawPrimitive(D3DPT_TRIANGLESTRIP, start, count - 2);
    else if (type == D3DPT_TRIANGLEFAN)
        dev->DrawPrimitive(D3DPT_TRIANGLEFAN, start, count - 2);
    else if (type == D3DPT_LINELIST)
        dev->DrawPrimitive(D3DPT_LINELIST, start, count / 2);
    else if (type == D3DPT_LINESTRIP)
        dev->DrawPrimitive(D3DPT_LINESTRIP, start, count - 1);
}
