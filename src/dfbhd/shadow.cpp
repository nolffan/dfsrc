// shadow.cpp -- the shadows of the objects: a pool of 256 shadows, the
// targets that the shadows are drawn into (shadowztex), their textures
// and their vertex buffers.
// Reconstructed for dfsrc from dfbhd.exe (0x533d20..0x536af0).

#include <math.h>
#include <stdio.h>
#include <string.h>
#include "render.h"
#include "player.h"
#include "sky.h"
#include "terrain.h"

extern "C" {
GTexture *LoadAlphaTexture(char *name, int a, int flags);       // 0x4fa500 (package P9)
void PushGState(void);                                       // 0x4f8f40 (render1.h)
void PopGState(void);                                        // 0x4f8f80 (render1.h)
void SunDirF(float *v);                                      // 0x4f9e50 (render1.h)
void PushGState2(void);                                      // 0x4f8fa0 (render1.h)
void PushGClip(void);                                        // 0x4f9d90 (render1.h)
void PopGClip(void);                                         // 0x4f9dc0 (render1.h)
void GetGClip(int *x, int *y, int *z);                       // 0x4f9df0 (render1.h)
void Unknown4fcb70(void *m);                                 // 0x4fcb70 (texcache.cpp)
void FlushObjects(void);                                     // 0x4f9e40 (render1.h)
}
void Unknown4fb880(D3DVECTOR *dir, float size);              // 0x4fb880 (texcache.cpp)

extern int g_CamMode;                                         // 0x7f2dd0
extern "C" char g_Camera[];                                  // 0x715930 (render.cpp)
extern int g_ShadowDetail;                                   // 0x9f20c4

// A shadow (0x6c bytes).
struct SHADOW {
    int kind;                                   // +0x00
    int unknown04;                              // +0x04
    int level;                                  // +0x08, the index of its target size
    int unknown0c;                              // +0x0c
    OBJECT *obj;                                // +0x10
    int target;                                 // +0x14, not 0: it has a target
    VECTOR pos;                                 // +0x18, of the object
    int size;                                   // +0x24
    int size1;                                  // +0x28
    int index;                                  // +0x2c
    int vbase;                                  // +0x30, the first vertex in g_ShadowIB
    int x;                                      // +0x34
    int z;                                      // +0x38
    int gridx;                                  // +0x3c, of the last grid
    int gridz;                                  // +0x40
    float x44;                                  // +0x44, the place of the grid
    float y48;                                  // +0x48
    float z4c;                                  // +0x4c
    float f50;                                  // +0x50
    int i54;                                    // +0x54
    D3DXVECTOR3 dir;                            // +0x58
    int light;                                  // +0x64, the light of the shadow
    int hidden;                                 // +0x68
    SHADOW() { memset(this, 0, sizeof(*this)); }
    ~SHADOW() {}
    void MakeGrid();                                            // 0x533db0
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
GMaterial *g_ShadowMat0;                                     // 0xe0ca74
GMaterial *g_ShadowMat1;                                     // 0xe14290
GMaterial *g_ShadowMat2;                                     // 0xe0ca7c
extern GTexture *g_StageTex[32];                             // 0xe9f728 (gpermute.cpp)
int g_ShadowLights;                                          // 0xe0ca84
int g_ShadowTime;                                            // 0xe0cb00
int g_ShadowCount;                                           // 0xe0caa4
int g_ShadowAvg;                                             // 0xe0cb9c
int g_ShadowLevel;                                           // 0xe14294
GTarget *g_ShadowTarget2;                                    // 0xe142a0
int g_ShadowTarget2W;                                        // 0xe142a4
int g_ShadowTarget2H;                                        // 0xe142a8
int g_ShadowFrame;                                           // 0xe1426c
extern int g_AllShadows;                                     // 0xe14298
// The statistics of the shadows in a frame.
struct SHADOWSTATS {
    int time;                                   // +0x00, the time of the targets
    int unknown04;
    int unknown08;
    int time2;                                  // +0x0c
};

SHADOWSTATS g_ShadowStats;                                   // 0xe0ca60
SHADOWSTATS g_ShadowPrev;                                    // 0xe0ca90, of the last frame
int g_ShadowTimes[8];                                        // 0xe14270
int g_ShadowTimes2[8];                                       // 0xe0d3a4

extern "C" {
void PrepareShadows(void);                                   // Makes the length of a vector 1.0 (16.16); a vector of length 0 becomes 0.
inline void VecNormalize(VECTOR *p)
{
    float x, y, z;
    int len;

    y = (float)p->y;
    z = (float)p->z;
    x = (float)p->x;
    len = (int)sqrt(x * x + z * z + y * y);
    if (len) {
        p->x = FixedDiv(p->x, len);
        p->y = FixedDiv(p->y, len);
        p->z = FixedDiv(p->z, len);
    } else
        p->x = p->y = p->z = 0;
}

inline int VecDot(VECTOR *a, VECTOR *b)
{
    return FixedMul(a->x, b->x) + FixedMul(a->y, b->y) + FixedMul(a->z, b->z);
}

// 0x534d30
void InitShadowZTex(void);
void UpdateShadow(int id, OBJECT *obj);                      // 0x535110
void DrawShadowTarget(int i, OBJECT *obj, MODEL *model);     // 0x535570
int GroundZ(int x, int y);                                   // 0x540900 (terrain.h)
}

// A vertex of the grid of a shadow on the ground (0x28 bytes).
struct SHADOWVERT {
    float x, y, z;
    float nx, ny, nz;
    DWORD unknown18[4];
};

DWORD g_LockFlags;                                           // 0xe1410c
int g_ShadowUsage;                                           // 0xe0ca80
int g_ShadowFirst[20];                                       // 0xe140bc
int g_ShadowTris[20];                                        // 0xe14114
int g_ShadowVerts[20];                                       // 0xe0caac

// 0x533db0: the vertices of the grid of the shadow on the ground (size1
// x size1 points, 1.0 apart), when the shadow moved to a new cell.
// near: registers (retail keeps gx in esi, gz in eax at the start) and the
// place of the store of z.
void SHADOW::MakeGrid()
{
    int gz, gx;
    SHADOWVERT *v;
    int i, j;
    float fy, fz, fx, px;

    gx = (x - (size << 15)) & 0xfffe0000;
    gz = ((size << 15) + z) & 0xfffe0000;
    if (gx == gridx && gz == gridz)
        return;
    gridz = gz;
    gridx = gx;
    v = 0;
    if (((IDirect3DVertexBuffer8 *)g_ShadowIB)->Lock(vbase * sizeof(SHADOWVERT), 0x44e8, (BYTE **)&v, g_LockFlags) < 0)
        return;
    fy = size1 * 0.004f;
    fz = -gz * (1.0f / 65536);
    fx = gx * (1.0f / 65536);
    for (j = 0; j < size1; j++, gx += 0x10000) {
        for (i = 0; i < size1; i++) {
            px = j + fx;
            v->x = i + fz;
            v->y = GroundZ(gx, gz - (i << 16)) * (1.0f / 65536) + fy;
            v->z = px;
            v->nx = 0;
            v->ny = 1.0f;
            v->nz = 0;
            v->unknown18[0] = 0;
            v->unknown18[1] = 0;
            v->unknown18[2] = 0;
            v->unknown18[3] = 0;
            v++;
        }
    }
    ((IDirect3DVertexBuffer8 *)g_ShadowIB)->Unlock();
}

// The fields of the definition of an object that its shadow uses.
#define DEFSHADOWMAT(d) (*(GMaterial **)((char *)(d) + 0xe0))
#define DEFFLOAT(d, off) (*(float *)((char *)(d) + (off)))

// The two sizes of a definition (+0xe8, +0xec). Read through a local
// pointer: then VC6 compares with "fcomp mem" as retail does (when each
// operand reads obj->def again, it loads both and uses fcompp).
struct DEFSIZES {
    char pad[0xe8];
    float size1, size2;
};

extern D3DXMATRIX g_b808c8;                                  // 0xb808c8 (render1.h)
extern D3DXMATRIX g_e9f3a8;                                  // 0xe9f3a8, the texture matrix of the stage 0 (glib)

extern "C" {
D3DXMATRIX *FMulMatrix(D3DXMATRIX *a, D3DXMATRIX *b);        // 0x55d780 (fixmath.cpp)
void SinCos2(int angle, int *sin, int *cos);                 // 0x55e6e0 (fixmath.cpp)
}

// 0x533f40: draws the grid of the shadow on the ground with the shadow
// texture of the definition of the object, turned with the object.
void SHADOW::Draw()
{
    IDirect3DDevice8 *dev;
    D3DMATERIAL8 mat;
    D3DXMATRIX rm;
    D3DXMATRIX tm;
    D3DXMATRIX world;
    float sx, sz;
    int s, c;
    SHADOW *sh = this;
    DEFSIZES *d;
    D3DXMATRIX *p;

    dev = Ghw_GetDevice();
    if (!DEFSHADOWMAT(obj->def))
        return;
    dev->SetRenderState(D3DRS_AMBIENT, 0xffffff);
    memset(&mat, 0, sizeof(mat));
    mat.Ambient.a = 1.0f;
    dev->SetMaterial(&mat);
    D3DXMatrixIdentity(&world);
    dev->SetTransform(D3DTS_WORLD, &world);
    d = (DEFSIZES *)obj->def;
    sx = 1.0f / d->size1;
    sz = 1.0f / d->size2;
    memset(&tm, 0, sizeof(tm));
    tm._11 = 1.0f;
    tm._32 = 1.0f;
    tm._44 = 1.0f;
    tm._41 = -x44;
    tm._42 = -z4c;
    tm = *FMulMatrix(&g_b808c8, &tm);
    memset(&rm, 0, sizeof(rm));
    SinCos2(sh->obj->angle.x - 0x80000000, &s, &c);
    rm._11 = c * sx * (1.0f / 4194304.0f);
    rm._21 = s * sx * (1.0f / 4194304.0f);
    rm._12 = -s * sz * (1.0f / 4194304.0f);
    rm._22 = c * sz * (1.0f / 4194304.0f);
    rm._41 = DEFFLOAT(sh->obj->def, 0xf0) + 0.5f;
    rm._42 = DEFFLOAT(sh->obj->def, 0xf4) + 0.5f;
    rm._44 = 1.0f;
    p = FMulMatrix(&tm, &rm);
    tm = *p;
    g_e9f3a8 = *p;
    Ghw_SelectMaterial(DEFSHADOWMAT(sh->obj->def), 0x100000);
    dev->SetStreamSource(0, (IDirect3DVertexBuffer8 *)g_ShadowIB, sizeof(SHADOWVERT));
    dev->SetIndices((IDirect3DIndexBuffer8 *)g_ShadowVB, sh->vbase);
    dev->SetVertexShader(0x212);
    dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, g_ShadowVerts[sh->size - 1], g_ShadowFirst[sh->size - 1],
                              g_ShadowTris[sh->size - 1]);
}

extern "C" {
int Distance(int adx, int ady, int adz);                     // 0x55e6a0 (fixmath.cpp)
void ShadowTexMatrices(D3DMATRIX *m1, D3DMATRIX *m2, D3DVECTOR *dir, float size,
                       float *pos, D3DVECTOR *dir2, int inv);     // 0x4fb510 (render1.h)
}
extern D3DXMATRIX g_e9f3e8;                                  // 0xe9f3e8, the texture matrix of the stage 1 (glib)

// 0x534210: draws the grid of the shadow on the ground with the target of
// the shadow (a picture of the object from the light), fading out from
// 40 to 80 units from the camera; its light (half grey, negative) as the
// light 4.
void SHADOW::DrawTarget()
{
    SHADOW *sh = this;
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    float fade;
    int d, dx, dy, dz;
    D3DXVECTOR3 dir1, dir2;
    D3DXVECTOR3 p;
    D3DXMATRIX m1, m2;
    D3DLIGHT8 light;
    D3DMATERIAL8 mat;
    D3DMATRIX world;
    float lum, k, a;

    dx = abs(pos.x - ((VECTOR *)(g_Camera + 4))->x);
    dy = abs(pos.y - ((VECTOR *)(g_Camera + 4))->y);
    dz = abs(pos.z - ((VECTOR *)(g_Camera + 4))->z);
    d = Distance(dx, dy, dz);
    if (d < 0x280000) {
        fade = 0;
    } else {
        if (d >= 0x500000)
            return;
        fade = (d - 0x280000) * (1.0f / 2621440.0f);
    }
    dir1 = dir;
    dir2 = dir;
    if (obj->def->category == 3)
        dir2.y *= 4.0f;
    p.x = x44 - dir1.x;
    p.y = y48 - dir1.y;
    p.z = z4c - dir1.z;
    ShadowTexMatrices(&m1, &m2, &dir1, f50, (float *)&p, &dir2, 1);
    g_e9f3a8 = m1;
    g_e9f3e8 = m2;
    g_StageTex[8] = (GTexture *)g_ShadowTargets[sh->level];
    Ghw_SelectMaterial(g_ShadowMat1, 0x100000);
    GTarget_SetTexture(g_ShadowTargets[sh->level], 0);
    dev->SetRenderState(D3DRS_AMBIENT, 0xffffff);
    if (sh->light) {
        if (!GetD3DLight(sh->light, &light)) {
            lum = light.Diffuse.r * 0.3f + light.Diffuse.g * 0.6f + light.Diffuse.b * 0.1f;
            light.Diffuse.r = (light.Diffuse.r + lum) * 0.5f;
            light.Diffuse.g = (light.Diffuse.g + lum) * 0.5f;
            light.Diffuse.b = (light.Diffuse.b + lum) * 0.5f;
            k = (1.0f - fade) * -2.0f;
            light.Diffuse.r *= k;
            light.Diffuse.g *= k;
            light.Diffuse.b *= k;
            dev->SetLight(4, &light);
            dev->LightEnable(4, TRUE);
        }
        memset(&mat, 0, sizeof(mat));
        mat.Ambient.b = 1.0f;
        mat.Ambient.g = 1.0f;
        mat.Ambient.r = 1.0f;
        mat.Diffuse.b = 1.0f;
        mat.Diffuse.g = 1.0f;
        mat.Diffuse.r = 1.0f;
        dev->SetMaterial(&mat);
    } else {
        a = fade * 0.25f + 0.75f;
        memset(&mat, 0, sizeof(mat));
        mat.Ambient.b = a;
        mat.Ambient.g = a;
        mat.Ambient.r = a;
        dev->SetMaterial(&mat);
    }
    world._44 = 1.0f;
    world._43 = 0;
    world._42 = 0;
    world._41 = 0;
    world._34 = 0;
    world._33 = 1.0f;
    world._32 = 0;
    world._31 = 0;
    world._24 = 0;
    world._23 = 0;
    world._22 = 1.0f;
    world._21 = 0;
    world._14 = 0;
    world._13 = 0;
    world._12 = 0;
    world._11 = 1.0f;
    dev->SetTransform(D3DTS_WORLD, &world);
    dev->SetStreamSource(0, (IDirect3DVertexBuffer8 *)g_ShadowIB, sizeof(SHADOWVERT));
    dev->SetIndices((IDirect3DIndexBuffer8 *)g_ShadowVB, sh->vbase);
    dev->SetVertexShader(0x212);
    dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, g_ShadowVerts[sh->size - 1], g_ShadowFirst[sh->size - 1],
                              g_ShadowTris[sh->size - 1]);
    Ghw_SelectMaterial(Ghw_GetMaterial(1), 0);
    dev->LightEnable(4, FALSE);
}

// 0x534610: the vertex buffer of the grids and the index buffer of the
// grids of the 20 sizes (n x n cells, two triangles each): the first
// index, the number of triangles and of vertices of each size.
void InitShadowStates(void)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    WORD *p;
    int base;
    int size;
    int i, n, w, x, y;

    g_ShadowUsage = 0x208;
    g_LockFlags = 0x1000;
    size = 0;
    for (i = 1; i <= 20; i++)
        size += i * i * 6 * sizeof(WORD);
    dev->CreateIndexBuffer(size, D3DUSAGE_WRITEONLY, D3DFMT_INDEX16, D3DPOOL_DEFAULT, (IDirect3DIndexBuffer8 **)&g_ShadowVB);
    g_ShadowIB = 0;
    dev->CreateVertexBuffer(0xceb80, g_ShadowUsage, 0x212, D3DPOOL_DEFAULT, (IDirect3DVertexBuffer8 **)&g_ShadowIB);
    if (((IDirect3DIndexBuffer8 *)g_ShadowVB)->Lock(0, 0, (BYTE **)&p, 0) < 0)
        return;
    base = 0;
    for (n = 1; n <= 20; n++) {
        g_ShadowFirst[n - 1] = base;
        g_ShadowTris[n - 1] = n * n * 2;
        w = n + 1;
        g_ShadowVerts[n - 1] = w * w;
        for (y = 0; y < n; y++) {
            for (x = 0; x < n; x++) {
                *p++ = y * w + x;
                *p++ = (y + 1) * w + x + 1;
                *p++ = (y + 1) * w + x;
                *p++ = y * w + x;
                *p++ = y * w + x + 1;
                *p++ = (y + 1) * w + x + 1;
                base += 6;
            }
        }
    }
    ((IDirect3DIndexBuffer8 *)g_ShadowVB)->Unlock();
}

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
    g_StageTex[9] = (GTexture *)g_ShadowDepth;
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

// 0x5348e0: the depth texture of the shadows ("shadowztex", 32 x 4: grey
// at column 16 and black after it in the three first rows, white else)
// and the materials that draw with it.
// near: the pointer of the first loop is in edx (retail: esi) and -1 in esi
// (retail: edx). Tried: tex[x + y * 32], the tests the other way round,
// (DWORD)-1, a two-dimensional array; in wave 2: the order of x and y, of
// tex and d, the white test first, ++ in the for, a constant index 16, a
// local for white, two ifs in place of else-if.
void InitShadowZTex(void)
{
    DWORD tex[4 * 32];
    GSTAGEDESC d;
    int y, x;

    for (y = 0; y < 4; y++) {
        for (x = 0; x < 32; x++) {
            if (y < 3 && x >= 16) {
                if (x == 16)
                    tex[y * 32 + x] = 0xff808080;
                else if (x > 16)
                    tex[y * 32 + x] = 0xff000000;
            } else
                tex[y * 32 + x] = 0xffffffff;
        }
    }
    g_StageTex[9] = (GTexture *)(g_ShadowDepth = (int)Ghw_CreateTexture("shadowztex", tex, 32, 4, 0, 1));
    g_ShadowMat0 = Ghw_CreateMaterial(0, 0x1000600);
    memset(&d, 0, sizeof(d));
    d.color[3] = 1;
    d.color[1] = 9;
    d.color[2] = 1;
    d.color[0] = 2;
    d.stage0.state[4] = 7;
    d.stage0.state[6] = 2;
    d.stage0.state[7] = 0;
    d.stage0.state[0] = 2;
    d.stage0.state[2] = 2;
    d.stage0.state[3] = 0;
    d.stage1.state[4] = 7;
    d.stage1.state[6] = 2;
    d.stage1.state[7] = 1;
    d.stage1.state[0] = 4;
    d.stage1.state[2] = 2;
    d.stage1.state[3] = 1;
    g_ShadowMat1 = Ghw_NewStageMaterial2(0, (GTexture *)g_ShadowDepth, &d, 0x1520000);
    if (g_ShadowMat1) {
        g_ShadowMat1->Set44(1, 0, 0, 0);
        g_ShadowMat1->SetStage(0, 0xc, 0xa);
        g_ShadowMat1->SetStage(1, 0xc, 0xb);
    }
    memset(&d, 0, sizeof(d));
    d.color[3] = 1;
    d.color[1] = 9;
    d.color[2] = 1;
    d.color[0] = 3;
    d.stage0.state[4] = 2;
    d.stage0.state[6] = 2;
    d.stage0.state[7] = 0;
    d.stage0.state[0] = 2;
    d.stage0.state[2] = 2;
    d.stage0.state[3] = 0;
    d.stage1.state[4] = 7;
    d.stage1.state[6] = 2;
    d.stage1.state[7] = 1;
    d.stage1.state[0] = 4;
    d.stage1.state[2] = 2;
    d.stage1.state[3] = 1;
    d.stage2.state[4] = 7;
    d.stage2.state[6] = 0;
    d.stage2.state[7] = 1;
    d.stage2.state[0] = 2;
    d.stage2.state[2] = 1;
    d.stage2.state[3] = 1;
    g_ShadowMat2 = Ghw_NewStageMaterial2(0, (GTexture *)g_ShadowDepth, &d, 0x1100000);
    g_ShadowMat2->Set44(1, 0, 0, 0);
}

// 0x534af0: the material of a texture of the shadows.
GMaterial *LoadShadowMaterial(char *name)
{
    GTexture *tex;
    GMaterial *mat;

    tex = LoadAlphaTexture(name, 0, 0x40101);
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

// 0x534c20: the shadow of obj (a new one if it has none); its id is the
// index | 0x8000, 0 when all 256 are used.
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
        DEFSIZES *d = (DEFSIZES *)obj->def;
        n = (int)(d->size1 > d->size2 ? d->size1 : d->size2) + 7;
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


// A shadow and its distance from the camera, for the sort of the shadows
// (the nearest ones get the targets).
struct SHADOWSORT {
    SHADOW *s;
    int dist;
};
SHADOWSORT g_ShadowSort[256];                                // 0xe0cba0
extern "C" {
void InvertMatrix(MATRIX *m, MATRIX *out);                   // 0x55ee80 (fixmath.cpp)
void MatrixColumn0(MATRIX *m, VECTOR *v);                    // 0x560310 (fixmath.cpp)
}

// near (PrepareShadows): 4 bytes, only in the fourth loop (the places and
// the levels). The other loops are retail's. What is left: retail loads
// s->kind into ecx, keeps a zero in edx for the block of the levels and
// writes each 1 as an immediate; it has one copy of that block. Ours
// keeps the 1 in edx, compares s->kind in memory and has a second copy of
// the start of the block after the search loop. Tried: `j = s->kind; if
// (j)`, the search loop in an inline function with `return` (no change);
// the search loop with only `break` in it and `if (j < 48)` after it (one
// copy and the zero in edx, as retail, but a compare with 48 more and the
// 1 in ecx in the last block: 2 bytes over). Not tried: other forms of
// the block of the levels.
// What made the other loops identical in wave 5: the entries as
// g_ShadowSort[i] and g_Shadows[i] without pointer locals (the bases of the
// loop pointers); the inline functions VecNormalize and VecDot with
// pointers (the copies of the operands of the divisions and the y of r in
// a register); `v.z = r.z = 0`; the inner bound of the sort written
// `g_NumShadows - 1` again (retail tests it in each pass); `i < 48 && i <
// g_NumShadows` in this order (the count is compared at the top of the loop).
// 0x534d30: the shadows by their distance in front of the camera: the 48
// nearest have a grid (and a place in the vertex buffer), the 12 nearest
// of the kinds with a target have a target (the nearest the largest).
void PrepareShadows(void)
{
    SHADOWSORT t;
    SHADOW *s;
    int i, j, k, n;
    int dx, dy;
    float x, y, z;
    VECTOR r;
    VECTOR v;
    MATRIX m;
    int sorted;

    for (i = 0; i < g_NumShadows; i++) {
        g_ShadowSort[i].s = &g_Shadows[i];
        if (!g_Shadows[i].obj) {
            g_ShadowSort[i].dist = 0x40000000;
            continue;
        }
        if (g_Shadows[i].obj->flags & 2) {
            g_ShadowSort[i].dist = 0x40000000;
            continue;
        }
        dx = abs(g_Shadows[i].pos.x - ((VECTOR *)(g_Camera + 4))->x);
        x = (float)dx;
        dy = abs(g_Shadows[i].pos.y - ((VECTOR *)(g_Camera + 4))->y);
        y = (float)dy;
        g_ShadowSort[i].dist = (int)sqrt(x * x + y * y);
        if (g_ShadowSort[i].dist > 0x500000) {
            g_ShadowSort[i].dist = 0x40000000;
            continue;
        }
        InvertMatrix((MATRIX *)(g_Camera + 0xbc), &m);
        MatrixColumn0(&m, &v);
        r.x = g_Shadows[i].pos.x - ((VECTOR *)(g_Camera + 4))->x;
        r.y = g_Shadows[i].pos.y - ((VECTOR *)(g_Camera + 4))->y;
        v.z = r.z = 0;
        VecNormalize(&r);
        VecNormalize(&v);
        g_ShadowSort[i].dist = FixedMul(g_ShadowSort[i].dist, 0x18000 - VecDot(&r, &v));
    }
    n = g_NumShadows - 1;
    for (i = 0; i < n; i++) {
        sorted = 1;
        for (j = 0; j < g_NumShadows - 1; j++) {
            if (g_ShadowSort[j].dist > g_ShadowSort[j + 1].dist) {
                t = g_ShadowSort[j];
                g_ShadowSort[j] = g_ShadowSort[j + 1];
                g_ShadowSort[j + 1] = t;
                sorted = 0;
            }
        }
        if (sorted)
            break;
    }
    for (i = 0; i < g_NumShadows; i++) {
        s = g_ShadowSort[i].s;
        if ((g_ShadowSort[i].dist == 0x40000000 || i >= 48) && s->target) {
            g_ShadowUsed[s->index] = 0;
            s->target = 0;
            s->index = 0;
            s->vbase = 0;
            s->gridx = -1;
            s->gridz = -1;
            if (s->kind) {
                s->level = -1;
                s->unknown04 = 0;
            }
        }
    }
    k = 0;
    for (i = 0; i < 48 && i < g_NumShadows; i++) {
        if (g_ShadowSort[i].dist == 0x40000000)
            continue;
        s = g_ShadowSort[i].s;
        if (!s->target) {
            s->target = 1;
            for (j = 0; j < 48; j++) {
                if (!g_ShadowUsed[j]) {
                    s->vbase = j * 441;
                    s->index = j;
                    s->gridx = -1;
                    s->gridz = -1;
                    g_ShadowUsed[j] = 1;
                    break;
                }
            }
        }
        if (s->kind) {
            if (k < 12) {
                j = k++;
                if (s->level == j) {
                    s->unknown0c = 0;
                    s->unknown04 = 1;
                } else {
                    s->level = j;
                    s->unknown0c = 1;
                    s->unknown04 = 1;
                }
            } else {
                s->level = -1;
                s->unknown04 = 0;
                s->unknown0c = 0;
            }
        }
    }
    for (i = 0; i < 48 && i < g_NumShadows; i++)
        g_ShadowSort[i].s->MakeGrid();
}

#define OBJINT(o, off) (*(int *)((char *)(o) + (off)))
extern OBJECT *g_Objects2;                                   // 0x715908

// 0x535110 (near: retail keeps only d.x * d.x in a slot (0x5352d3) and
// computes z * z + y * y again for the length (0x535324); ours keeps
// z * z + y * y in a second slot. With D3DXVec3LengthSq in the first
// expression VC6 keeps the whole sum and computes the colours before the
// division. Tried: the colours as the first factor, D3DXVec3Dot, the
// sqrt of the same sum by hand. Wave 4: the colours are in the order 0,
// 1, 2 in the source (VC6 loads them in the reverse order)): the shadow id follows obj: its place, the direction of its
// light (the sun, or the strongest light near the object that is not
// too weak: the light then gives the shadow) and the place on the
// ground where the shadow falls.
void UpdateShadow(int id, OBJECT *obj)
{
    SHADOW *s = &g_Shadows[id & 0x7fff];
    int x, y, z;
    int sx, sy, sz;
    float best;
    VECTOR min, max;
    int *lights;
    int n, i;
    D3DXVECTOR3 p;
    D3DXVECTOR3 d;
    float lpos[4], color[4], atten[4];
    float f, len;
    OBJECT *o;
    unsigned int held;

    x = obj->pos.x;
    y = obj->pos.y;
    z = obj->pos.z;
    s->pos.y = y;
    s->pos.z = z;
    s->pos.x = x;
    s->x44 = -y * (1.0f / 65536.0f);
    s->y48 = z * (1.0f / 65536.0f);
    s->z4c = x * (1.0f / 65536.0f);
    if (!s->target || !s->obj)
        return;
    s->dir = g_ShadowSun;
    s->light = 0;
    s->hidden = 0;
    best = 0.1f;
    if (OBJINT(obj, 0x234)) {
        s->hidden = 1;
        best = 0;
    }
    o = s->obj;
    min.x = o->pos.x - o->radius;
    min.y = o->pos.y - o->radius;
    min.z = o->pos.z - o->radius;
    max.x = o->pos.x + o->radius;
    max.y = o->pos.y + o->radius;
    max.z = o->pos.z + o->radius;
    lights = FindLights(&min, &max, &n, 4);
    held = OBJINT(obj, 0x234);
    if (held)
        SetLightView((int)&g_Objects2[held >> 20], (held >> 12) & 0x1f);
    else
        SetLightView(0, 0);
    for (i = 0; i < n; i++, lights++) {
        if (!LightVisible(*lights))
            continue;
        if (GetLightConsts(*lights, lpos, color, atten))
            continue;
        VecToD3D(&p, &s->obj->pos);
        d.x = p.x - lpos[0];
        d.y = p.y - lpos[1];
        d.z = p.z - lpos[2];
        f = 1.0f / ((d.x * d.x + (d.y * d.y + d.z * d.z)) * atten[2] + atten[0]) * (color[0] * 0.3f + color[1] * 0.6f + color[2] * 0.1f);
        if (f > best) {
            len = D3DXVec3Length(&d);
            if (len != 0.0f) {
                len = 1.0f / len;
                d.x *= len;
                d.y *= len;
                d.z *= len;
            } else {
                d.z = 0;
                d.y = 0;
                d.x = 0;
            }
            best = f;
            s->dir = d;
            s->light = *lights;
            s->hidden = 0;
        }
    }
    if (!s->kind) {
        s->x = x;
        s->z = y;
        return;
    }
    d = s->dir;
    len = 1.0f / (float)sqrt(d.x * d.x + d.z * d.z);
    d.x *= len;
    d.y *= len;
    sx = (int)(d.z * len * 65536.0f);
    sy = (int)(-(d.x * 65536.0f));
    sz = (int)(d.y * 65536.0f);
    if (sz >= 0)
        sz = -0x8000;
    while (GroundZ(x, y) < z) {
        x += sx;
        y += sy;
        z += sz;
    }
    s->x = x;
    s->z = y;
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
            && (g_Shadows[i].obj != g_PlayerState.player || g_CamMode || (!g_PlayerState.flag20 && g_ShadowDetail >= 2))) {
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

// The parts of a MODEL that the shadows use: the number of the levels of
// detail (+0x1c), the draw function (+0x70) and the mesh set (+0x90) of
// each level.
typedef void (*MODELDRAWFN)(void *set, int a, OBJECT *obj, int lod);
#define MODELLODS(m) (*(int *)((char *)(m) + 0x1c))
#define MODELDRAW(m, i) (((MODELDRAWFN *)((char *)(m) + 0x70))[i])
#define MODELSET(m, i) (((void **)((char *)(m) + 0x90))[i])
// The draw function of a type of object (OBJDEF +0x114), the matrix of
// an object (OBJECT +0x88).
#define DEFDRAW(d) (*(MODELDRAWFN *)((char *)(d) + 0x114))
#define OBJMATRIX(o) (*(D3DXMATRIX *)((char *)(o) + 0x88))

// 0x535570: draws the model of obj into the target of its shadow id (as
// seen from the light), and a frame around the target. A shadow far from
// the camera is drawn in one frame of 4 (or of 8).
void DrawShadowTarget(int id, OBJECT *obj, MODEL *model)
{
    SHADOW *s = &g_Shadows[id & 0x7fff];
    D3DXVECTOR3 dir;
    PLACE place;
    int m[24];
    DWORD color;
    int mask;
    MODELDRAWFN fn;
    void *set;
    int lod;
    int n;

    if (!s->obj || !s->kind || !s->unknown04)
        return;
    color = s->light ? 0xffffff : 0x404040;
    if (!g_AllShadows) {
        mask = g_ShadowDetail < 2 ? 7 : 3;
        if (obj != g_PlayerState.player || g_CamMode || g_ShadowDetail < 3) {
            if ((g_ShadowFrame & mask) != (mask & id) && !s->unknown0c)
                return;
        }
    }
    GTarget_Select(g_ShadowTargets[s->level], color, 0.99995f);
    if (!Ghw_BeginScene()) {
        if (model) {
            s->f50 = model->unknown60 * 1.9073486e-5f;
            s->i54 = model->unknown60;
            dir = s->dir;
            Unknown4fb880(&dir, s->f50);
            memset(m, 0, sizeof(m));
            Unknown4fcb70(m);
            DisableFoundLights();
            Ghw_SetBackColor(0);
            if (MODELLODS(model) > 2) {
                fn = MODELDRAW(model, 2);
                lod = 2;
            } else if (MODELLODS(model) > 1) {
                fn = MODELDRAW(model, 1);
                lod = 1;
            } else {
                fn = MODELDRAW(model, 0);
                lod = 0;
            }
            set = MODELSET(model, lod);
            if (DEFDRAW(obj->def))
                fn = DEFDRAW(obj->def);
            place.pos = obj->pos;
            place.angle = obj->angle;
            D3DXMATRIX mat = OBJMATRIX(obj);
            obj->pos.x = obj->pos.y = obj->pos.z = 0;
            OBJMATRIX(obj)._14 = OBJMATRIX(obj)._24 = OBJMATRIX(obj)._34 = 0;
            fn(set, 0, obj, lod);
            obj->place = place;
            OBJMATRIX(obj) = mat;
            FlushObjects();
        }
        Ghw_SetColor(GColor(0xffffff));
        Ghw_SelectMaterial(Ghw_GetMaterial(1), 0x300000);
        n = g_ShadowSizes[s->level] - 1;
        Ghw_LineXY(0, 0, n, 0);
        Ghw_LineToXY(n, n);
        Ghw_LineToXY(0, n);
        Ghw_LineToXY(0, 0);
        Ghw_EndScene();
    }
    GTarget_End(g_ShadowTargets[s->level]);
}

// 0x535810: the statistics of the frame, and (if draw) the targets of
// the shadows with the time that they take (the mean of 8 frames).
void UpdateShadows(int draw)
{
    int t0, u0, v0;
    int u1, v1;
    int i;
    int s0, s1;

    g_ShadowFrame++;
    g_ShadowPrev = g_ShadowStats;
    memset(&g_ShadowStats, 0, sizeof(g_ShadowStats));
    if (!draw)
        return;
    PrepareShadows();
    GetGClip(&t0, &u0, &v0);
    PushGClip();
    PushGState2();
    Ghw_SaveTarget();
    for (i = 0; i < g_NumShadows; i++) {
        if (g_Shadows[i].obj && g_Shadows[i].kind && g_Shadows[i].unknown04)
            DrawShadowTarget(i, g_Shadows[i].obj,
                             (g_Shadows[i].obj->flags & 8) && g_Shadows[i].obj->unknown2c
                             ? (MODEL *)g_Shadows[i].obj->unknown2c : g_Shadows[i].obj->model);
    }
    Ghw_RestoreTarget();
    PopGState();
    GetGClip(&draw, &u1, &v1);
    PopGClip();
    g_ShadowTimes[g_ShadowFrame & 7] = draw - t0;
    g_ShadowTimes2[g_ShadowFrame & 7] = v1 - v0;
    s0 = 0;
    s1 = 0;
    for (i = 0; i < 8; i++) {
        s0 += g_ShadowTimes[i];
        s1 += g_ShadowTimes2[i];
    }
    g_ShadowStats.time += s0 / 8;
    g_ShadowStats.time2 += s1 / 8;
}

SHADOW *g_LitShadows[48];                                    // 0xe14194
int g_NumLitShadows;                                         // 0xe14268

// The planes of the view of the camera (four D3DXPLANE, g_Camera + 0x13c).
#define CAMPLANE(i) ((float *)(g_Camera + 0x13c + (i) * 16))

// 0x535990 (near: retail stores r + 16.0f in the slot of range (`fstps
// 0xc(%ebp)` at 0x535a6c) and compares each fabs with it in memory
// (`fcomps 0xc(%ebp); test $0x41,%ah; je`); ours keeps it on the FPU stack
// (`fld %st(1); fcompp; test $0x1,%ah; jne`). Also the float order of the
// planes. Wave 4: -5.0f is a second multiplication in retail (the constant
// first in the source); `x * (1.0f / 65536.0f) * -5.0f` folds the two): the shadows that a
// light at pos with the range range (16.16) touches and that the camera
// sees (g_LitShadows, 48 at most); not 0 if there are some.
int FindLitShadows(VECTOR *pos, int range)
{
    int i;
    SHADOW *sh;
    float r;
    D3DXVECTOR3 p;
    D3DXVECTOR3 dir;
    D3DXVECTOR3 d;
    D3DXVECTOR3 c;
    float b, rr;

    r = range * (1.0f / 65536.0f);
    g_NumLitShadows = 0;
    for (i = 0; i < g_NumShadows; i++) {
        sh = &g_Shadows[i];
        if (sh->hidden || !sh->kind || !sh->unknown04 || !sh->obj || (sh->obj->flags & 2))
            continue;
        if (!g_AllShadows && sh->level >= g_ShadowLevel)
            continue;
        VecToD3D((D3DVECTOR *)&p, pos);
        c = *(D3DXVECTOR3 *)&sh->x44;
        d.x = c.x - p.x;
        dir = sh->dir;
        d.y = c.y - p.y;
        d.z = c.z - p.z;
        *(float *)&range = r + 16.0f;
        if (fabs(d.x) > *(float *)&range || fabs(d.z) > *(float *)&range || fabs(d.y) > *(float *)&range)
            continue;
        rr = r + sh->f50;
        b = dir.y * d.y + dir.z * d.z + dir.x * d.x;
        if (b * b - (d.y * d.y + d.z * d.z + d.x * d.x - rr * rr) < 0.0f)
            continue;
        *(float *)&range = -5.0f * (sh->obj->radius * (1.0f / 65536.0f));
        if (c.y * CAMPLANE(0)[1] + c.z * CAMPLANE(0)[2] + CAMPLANE(0)[0] * c.x + CAMPLANE(0)[3] < *(float *)&range)
            continue;
        if (CAMPLANE(1)[1] * c.y + c.z * CAMPLANE(1)[2] + CAMPLANE(1)[0] * c.x + CAMPLANE(1)[3] < *(float *)&range)
            continue;
        if (CAMPLANE(2)[2] * c.z + CAMPLANE(2)[1] * c.y + CAMPLANE(2)[0] * c.x + CAMPLANE(2)[3] < *(float *)&range)
            continue;
        if (CAMPLANE(3)[2] * c.z + CAMPLANE(3)[1] * c.y + CAMPLANE(3)[0] * c.x + CAMPLANE(3)[3] < *(float *)&range)
            continue;
        g_LitShadows[g_NumLitShadows++] = sh;
        if (g_NumLitShadows >= 48)
            break;
    }
    return g_NumLitShadows ? 1 : 0;
}

extern "C" void SetShaderMatrices(D3DVECTOR *dir, float size, float *pos, D3DVECTOR *dir2); // 0x4fb7e0 (render1.h)

// The constant 0 of the shaders of the shadows: a static object with an
// empty destructor (its atexit function 0x536060 is only ret).
struct SHADOWZERO {
    D3DXVECTOR4 v;
    SHADOWZERO() : v(0, 0, 0, 0) {}
    ~SHADOWZERO() {}
};

// near (1084/1096 bytes): retail does not copy the test of the two loops
// of the search to their ends (it jumps back to the test). The for (;;),
// a goto loop, a do-while on the light and a while on the count all give
// the copy here. The rest is scheduling of the float stores.
// 0x535c20:
// the next shadow of the list of FindLitShadows that has a light
// (lit) or that has none: its object in *obj, its target as the texture
// of stage 8, and its light (half grey, negative) as the light 4 and the
// constants 0x15..0x17 of the vertex shaders. 0 at the end of the list.
int NextLitShadow(OBJECT **obj, int lit)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    SHADOW *s;
    D3DXVECTOR3 dir, dir2;
    D3DXVECTOR3 pos;
    D3DMATERIAL8 mat;
    D3DLIGHT8 light;
    float lpos[4], atten[4];
    D3DLIGHT8 sun;
    float lum;

    if (lit) {
        for (;;) {
            if (g_ShadowLights >= g_NumLitShadows)
                goto none;
            s = g_LitShadows[g_ShadowLights++];
            if (s->light)
                goto found;
        }
    } else {
        for (;;) {
            if (g_ShadowLights >= g_NumLitShadows)
                goto none;
            s = g_LitShadows[g_ShadowLights++];
            if (!s->light)
                goto found;
        }
    }
none:
    return 0;
found:
    *obj = s->obj;
    dir = s->dir;
    dir2 = dir;
    pos.x = s->x44;
    pos.y = s->y48;
    pos.z = s->z4c;
    SetShaderMatrices(&dir, s->f50, (float *)&pos, &dir2);
    g_StageTex[8] = (GTexture *)g_ShadowTargets[s->level];
    Ghw_SelectMaterial(g_ShadowMat2, 0);
    GTarget_SetTexture(g_ShadowTargets[s->level], 0);
    dev->SetRenderState(D3DRS_AMBIENT, 0xffffff);
    if (s->light) {
        float color[4];

        if (!GetD3DLight(s->light, &light)) {
            lum = light.Diffuse.r * 0.3f + light.Diffuse.g * 0.6f + light.Diffuse.b * 0.1f;
            light.Diffuse.r = (light.Diffuse.r + lum) * 0.5f;
            light.Diffuse.g = (light.Diffuse.g + lum) * 0.5f;
            light.Diffuse.b = (light.Diffuse.b + lum) * 0.5f;
            light.Diffuse.r *= -3.0f;
            light.Diffuse.g *= -3.0f;
            light.Diffuse.b *= -3.0f;
            dev->SetLight(4, &light);
            dev->LightEnable(4, TRUE);
            GetLightConsts(s->light, lpos, color, atten);
            color[0] = (color[0] + lum) * 0.5f;
            color[1] = (color[1] + lum) * 0.5f;
            color[2] = (color[2] + lum) * 0.5f;
            color[0] *= -3.0f;
            color[1] *= -3.0f;
            color[2] *= -3.0f;
            color[3] *= -3.0f;
            dev->SetVertexShaderConstant(0x15, lpos, 1);
            dev->SetVertexShaderConstant(0x16, color, 1);
            dev->SetVertexShaderConstant(0x17, atten, 1);
        }
        memset(&mat, 0, sizeof(mat));
        mat.Ambient.b = 1.0f;
        mat.Ambient.g = 1.0f;
        mat.Ambient.r = 1.0f;
        mat.Diffuse.b = 1.0f;
        mat.Diffuse.g = 1.0f;
        mat.Diffuse.r = 1.0f;
        dev->SetMaterial(&mat);
    } else {
        D3DXVECTOR3 v;

        memset(&mat, 0, sizeof(mat));
        mat.Ambient.b = 0.75f;
        mat.Ambient.g = 0.75f;
        mat.Ambient.r = 0.75f;
        mat.Diffuse.b = 1.0f;
        mat.Diffuse.g = 1.0f;
        mat.Diffuse.r = 1.0f;
        dev->SetMaterial(&mat);
        memset(&sun, 0, sizeof(sun));
        v.x = -dir.x;
        v.y = -dir.y;
        v.z = -dir.z;
        sun.Type = D3DLIGHT_DIRECTIONAL;
        sun.Diffuse.b = 1.0f;
        sun.Diffuse.g = 1.0f;
        sun.Diffuse.r = 1.0f;
        sun.Direction = *D3DXVec3Normalize(&v, &v);
        sun.Attenuation0 = 1.0f;
        sun.Range = 100000.0f;
        dev->SetLight(4, &sun);
        dev->LightEnable(4, TRUE);
        static SHADOWZERO zero;
        dev->SetVertexShaderConstant(0x15, &zero, 1);
        dev->SetVertexShaderConstant(0x16, &zero, 1);
        dev->SetVertexShaderConstant(0x17, &zero, 1);
    }
    return 1;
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

// A skinned vertex of a model (0x38 bytes): three weights (the fourth is
// the rest of 1) and four indices of the matrices.
struct SKINVERT {
    D3DXVECTOR3 pos;                            // +0x00
    float w[3];                                 // +0x0c
    unsigned char idx[4];                       // +0x18
    D3DXVECTOR3 normal;                         // +0x1c
    DWORD rest[4];                              // +0x28
};

// The vertex that the skinning gives (0x2c bytes).
struct SKINOUT {
    D3DXVECTOR3 pos;                            // +0x00
    D3DXVECTOR3 normal;                         // +0x0c
    DWORD diffuse;                              // +0x18
    DWORD rest[4];                              // +0x1c
};

extern "C" {
void SetCamera(void *camera, void *view);                    // 0x4181a0 (chardefs.cpp)
void TerrainFn53f720(TERRAINVIEW *v);                        // 0x53f720 (polytrn2.cpp)
void SetViewport3D(DWORD x, DWORD y, DWORD w, DWORD h);      // 0x4fb450 (render1.h)
void SetViewMatrixAt(D3DXMATRIX *m, float fov, float sx, float sy); // 0x4fbed0 (render1.h)
void Unknown4fd330(void);                                    // 0x4fd330 (render1.h)
void LightingOff(void);                                      // 0x4fb430 (render1.h)
void DrawLod(void);                                          // 0x4f3740 (render1.h)
int WeaponMode1(void);                                       // 0x488d90 (player.cpp)
int WeaponMode2(void);                                       // 0x488dc0 (player.cpp)
int ClampZoom(void);                                         // 0x488260 (waypoint.cpp)
void DrawWeaponView(float zoom);                             // 0x488a10 (player.cpp)
void DrawSightLines(void);                                   // 0x488e20 (player.cpp)
void DrawTerrainLitAt(float sx, float sy);                   // 0x542af0 (tiles.cpp: int there)
}
void DrawScopeRing(void);                                    // 0x52c470 (shaders.cpp)
extern OBJECT *g_CamTarget;                                  // 0x7f2dd4
#define g_96c4bc (g_PlayerState.unknown22c)                  // 0x96c4bc

// The view of the camera of the renderer (CINEVIEW of cinema.cpp).
struct SHADOWVIEW {
    int unknown00;
    PLACE place;                                // +0x04
    int width;                                  // +0x1c
    int height;                                 // +0x20
    int left;                                   // +0x24
    int top;                                    // +0x28
    int right;                                  // +0x2c
    int bottom;                                 // +0x30
    int unknown34[2];
    int fov;                                    // +0x3c
};
// The view of the screen (game.h's VIEWPORT): its size and its clip.
struct VIEWPORT {
    int width;                                  // +0x00
    int height;                                 // +0x04
    int clip[4];                                // +0x08
};
extern VIEWPORT g_Viewport;                                  // 0x9f72c0 (gameloop.cpp)

// Fields of the camera of the renderer (g_Camera).
#define CAMPOS (*(VECTOR *)(g_Camera + 4))                  // 0x715934
#define CAMX0 (*(int *)(g_Camera + 0x24))                    // 0x715954
#define CAMY0 (*(int *)(g_Camera + 0x28))
#define CAMX1 (*(int *)(g_Camera + 0x2c))
#define CAMY1 (*(int *)(g_Camera + 0x30))
#define CAMFOV (*(int *)(g_Camera + 0x3c))                   // 0x71596c
#define CAMMATRIX (*(D3DXMATRIX *)(g_Camera + 0xfc))         // 0x715a2c

// 0x5361b0: the view from place (with the zoom and the sway of the
// player) drawn into the second target (g_ShadowTarget2): the terrain,
// the models, the shadows, the world and the sights of the weapon.
void DrawViewTarget2(PLACE *place)
{
    float fov;
    SHADOWVIEW view;
    TERRAINVIEW tv;
    VIEWPORT saved;
    int mode1, mode2;
    DWORD color;

    fov = (float)g_Sky.unknown280;
    if (IsThirdPerson()) {
        if (WeaponMode1())
            fov = 1.0f / ClampZoom() * 5242880.0f;
        if (WeaponMode2())
            fov = 4194304.0f;
    }
    if (g_PlayerState.unknown220)
        fov = 1310720.0f;
    view.place = *place;
    if (g_PlayerState.unknown220) {
        view.place.angle.x += g_PlayerState.swayx;
        view.place.angle.y += g_PlayerState.swayy;
    }
    view.height = view.width = g_ShadowTarget2W;
    view.top = view.left = 0;
    view.bottom = view.right = g_ShadowTarget2W - 1;
    view.fov = (int)fov;
    SetCamera(g_Camera, &view);
    tv.matrix = CAMMATRIX;
    tv.eye.x = (float)-CAMPOS.y * (1.0f / 65536.0f);
    tv.eye.y = (float)CAMPOS.z * (1.0f / 65536.0f);
    tv.eye.z = (float)CAMPOS.x * (1.0f / 65536.0f);
    tv.fov = (float)CAMFOV * (1.0f / 65536.0f);
    tv.unknown54 = 1.0f;
    tv.unknown5c = 0;
    tv.unknown60 = 0;
    tv.unknown68 = 1;
    tv.unknown6c = 4;
    tv.unknown70 = 0;
    tv.farclip = (float)(g_Sky.fogdist >> 16);
    if (g_Sky.water) {
        tv.unknown64 = 1;
        *(float *)&tv.unknown50 = (float)g_Sky.water * (1.0f / 65536.0f) - 0.1f;
    } else {
        tv.unknown64 = 0;
    }
    TerrainFn53f720(&tv);
    color = g_Sky.fades[4].cur;
    Ghw_SetClearColor(GColor(color));
    Ghw_SetClearZ(0.99996948f);
    GTarget_Select(g_ShadowTarget2, color, 0.99996948f);
    Ghw_BeginScene();
    SetViewport3D(CAMX0, CAMY0, CAMX1 - CAMX0 + 1, CAMY1 - CAMY0 + 1);
    SetViewMatrixAt(&CAMMATRIX, (float)CAMFOV * (1.0f / 65536.0f), 1.0f, 0.75f);
    Unknown4fd330();
    Ghw_SetBlendMode(0);
    saved = g_Viewport;
    g_Viewport.clip[0] = 0;
    g_Viewport.clip[1] = 0;
    g_Viewport.clip[2] = g_ShadowTarget2W;
    g_Viewport.clip[3] = g_ShadowTarget2H;
    g_Viewport.width = g_ShadowTarget2W;
    g_Viewport.height = g_ShadowTarget2H;
    mode1 = 0;
    mode2 = 0;
    if (IsThirdPerson()) {
        if (WeaponMode1())
            mode1 = 1;
        if (WeaponMode2())
            mode2 = 1;
    }
    if (g_96c4bc) {
        DrawShaderTargets();
        if (g_PlayerState.unknown220)
            DrawShaderRect();
        else if (mode1)
            DrawScopeRing();
    } else {
        DrawLod();
        if (g_CamTarget == g_PlayerState.player && !g_CamMode && !mode1 && !mode2 && !g_PlayerState.unknown220) {
            DrawWeaponView(0.75f);
            SetViewport3D(CAMX0, CAMY0, CAMX1 - CAMX0 + 1, CAMY1 - CAMY0 + 1);
            SetViewMatrixAt(&CAMMATRIX, (float)CAMFOV * (1.0f / 65536.0f), 1.0f, 0.75f);
        }
        DrawTerrainLitAt(1.0f, 0.75f);
        if (g_ShadowDetail > 0)
            DrawShadows();
        DrawWorld((struct RCAMERA *)g_Camera, 0);
        LightingOff();
        if (g_PlayerState.unknown220)
            DrawShaderRect();
        else if (mode2)
            DrawSightLines();
        else if (mode1)
            DrawScopeRing();
    }
    g_Viewport = saved;
    Ghw_EndScene();
    GTarget_End(g_ShadowTarget2);
}

extern "C" {
void *fmem_AllocNamed(int size, int unused1, int unused2, char *name); // 0x5638a0 (nlib.h)
void *fmem_TempAlloc(int size);                              // 0x563980 (nlib.h)
void fmem_TempFree(void *p);                                 // 0x5639f0 (nlib.h)
void SetExtension(char *name, char *ext);                    // 0x4c5f90 (tokfile.cpp)
}
extern PLACE g_CamPlace;                                     // 0x7f2dd8

// The header of a PCX file (without its filler).
struct PCXHEAD {
    char manufacturer;
    char version;
    char encoding;
    char bits;
    short xmin, ymin, xmax, ymax;
    short hdpi, vdpi;
    unsigned char colormap[48];                 // (not used: the palette is a local)
    char reserved;
    char planes;
    short bytes;
    short paltype;
};

// 0x536550 (near: registers and one int less in the frame): a picture of the view of the camera (DrawViewTarget2) into the
// file name with the extension .pcx: a PCX file of 8 bits, three planes,
// run-length coded.
void SaveViewPcx(char *name)
{
    char path[0x100];
    FILE *f;
    int w, h;
    int bpl;
    DWORD *pixels;
    unsigned char *line;
    unsigned char *src;
    PLACE place;
    int x, y, i, n;
    char run;
    unsigned char c, b;
    unsigned char col;
    PCXHEAD h1;
    unsigned char palette[48];
    char filler[58];

    strcpy(path, name);
    SetExtension(path, "pcx");
    f = fopen(path, "wb");
    if (!f)
        return;
    w = g_ShadowTarget2W;
    h = g_ShadowTarget2H;
    bpl = w;
    if (w & 1)
        bpl = w + 1;
    pixels = (DWORD *)fmem_AllocNamed(w * h * 4, 0x10, 0, "Snap Buffer for PCX ss");
    if (!pixels) {
        fclose(f);
        return;
    }
    place.pos = g_CamPlace.pos;
    place.angle = g_CamPlace.angle;
    DrawViewTarget2(&place);
    g_ShadowTarget2->GetSnapshot(0, pixels, h, 1);
    h1.manufacturer = 10;
    h1.version = 5;
    h1.encoding = 1;
    h1.bits = 8;
    h1.xmin = 0;
    h1.ymin = 0;
    h1.xmax = w - 1;
    h1.ymax = h - 1;
    h1.hdpi = 75;
    h1.vdpi = 75;
    h1.reserved = 0;
    h1.planes = 3;
    h1.bytes = bpl;
    h1.paltype = 1;
    col = 16;
    for (i = 0; i < 48; i += 3) {
        col--;
        palette[i] = col;
        palette[i + 1] = col;
        palette[i + 2] = col;
    }
    memset(filler, 0, sizeof(filler));
    fwrite(&h1.manufacturer, 1, 1, f);
    fwrite(&h1.version, 1, 1, f);
    fwrite(&h1.encoding, 1, 1, f);
    fwrite(&h1.bits, 1, 1, f);
    fwrite(&h1.xmin, 2, 1, f);
    fwrite(&h1.ymin, 2, 1, f);
    fwrite(&h1.xmax, 2, 1, f);
    fwrite(&h1.ymax, 2, 1, f);
    fwrite(&h1.hdpi, 2, 1, f);
    fwrite(&h1.vdpi, 2, 1, f);
    fwrite(palette, 48, 1, f);
    fwrite(&h1.reserved, 1, 1, f);
    fwrite(&h1.planes, 1, 1, f);
    fwrite(&h1.bytes, 2, 1, f);
    fwrite(&h1.paltype, 2, 1, f);
    fwrite(filler, 58, 1, f);
    line = (unsigned char *)fmem_TempAlloc(0x2000);
    if (!line) {
        fmem_Free(pixels);
        fclose(f);
        return;
    }
    src = (unsigned char *)pixels;
    for (y = 0; y < h; y++, src += w * 4) {
        for (x = 0; x < w; x++) {
            line[x] = src[x * 4 + 2];
            line[w + x] = src[x * 4 + 1];
            line[w * 2 + x] = src[x * 4];
        }
        n = bpl * 3;
        for (i = 0; i < n; i += run) {
            c = line[i];
            for (run = 1; run < 0x3f && line[i + run] == c; run++)
                ;
            if (i + run > n)
                run = bpl * 3 - i;
            if (run == 1) {
                if ((c & 0xc0) == 0xc0) {
                    b = 0xc1;
                    fwrite(&b, 1, 1, f);
                    fwrite(&c, 1, 1, f);
                } else {
                    fwrite(&c, 1, 1, f);
                }
            } else {
                b = run | 0xc0;
                fwrite(&b, 1, 1, f);
                fwrite(&c, 1, 1, f);
            }
        }
    }
    fmem_TempFree(line);
    fmem_Free(pixels);
    fclose(f);
}

// 0x536950: the skinning of n vertices by the matrices m (the normal by
// the matrix of the first index only). near: retail bases its pointers
// on &in->w and &out->pos.z and reads m from its slot each time.
void SkinVertices(SKINVERT *in, SKINOUT *out, int n, D3DXMATRIX *m)
{
    int i;
    float w3;
    float w;
    D3DXVECTOR3 t;
    D3DXVECTOR3 p;
    D3DXVECTOR3 nrm;

    for (i = 0; i < n; i++, in++, out++) {
        w3 = 1.0f - (in->w[0] + in->w[2] + in->w[1]);
        D3DXVec3TransformCoord(&t, &in->pos, &m[in->idx[0]]);
        w = in->w[0];
        p.x = t.x * w;
        p.y = t.y * w;
        p.z = t.z * w;
        D3DXVec3TransformCoord(&t, &in->pos, &m[in->idx[1]]);
        w = in->w[1];
        p.x = t.x * w + p.x;
        p.y = t.y * w + p.y;
        p.z = t.z * w + p.z;
        D3DXVec3TransformCoord(&t, &in->pos, &m[in->idx[2]]);
        w = in->w[2];
        p.x = w * t.x + p.x;
        p.y = t.y * w + p.y;
        p.z = t.z * w + p.z;
        D3DXVec3TransformCoord(&t, &in->pos, &m[in->idx[3]]);
        p.x = t.x * w3 + p.x;
        p.y = t.y * w3 + p.y;
        p.z = t.z * w3 + p.z;
        out->pos = p;
        D3DXVec3TransformNormal(&nrm, &in->normal, &m[in->idx[0]]);
        out->normal = nrm;
        out->diffuse = 0;
        out->rest[0] = in->rest[0];
        out->rest[1] = in->rest[1];
        out->rest[2] = in->rest[2];
        out->rest[3] = in->rest[3];
    }
}
