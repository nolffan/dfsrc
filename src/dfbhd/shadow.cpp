// shadow.cpp -- the shadows of the objects: a pool of 256 shadows, the
// targets that the shadows are drawn into (shadowztex), their textures
// and their vertex buffers.
// Reconstructed for dfsrc from dfbhd.exe (0x533d20..0x536af0).

#include <math.h>
#include <string.h>
#include "render.h"
#include "player.h"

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
extern int g_ShadowDetail;                                   // 0x9f20c4

// A shadow (0x6c bytes).
struct SHADOW {
    int kind;                                   // +0x00
    int unknown04;                              // +0x04
    int level;                                  // +0x08, the index of its target size
    int unknown0c;                              // +0x0c
    OBJECT *obj;                                // +0x10
    int target;                                 // +0x14, not 0: it has a target
    char unknown18[0x24 - 0x18];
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
void PrepareShadows(void);                                   // 0x534d30
void InitShadowZTex(void);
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

extern D3DXMATRIX g_b808c8;                                  // 0xb808c8 (render1.h)
extern D3DXMATRIX g_e9f3a8;                                  // 0xe9f3a8, the texture matrix of the stage 0 (glib)

extern "C" {
D3DXMATRIX *FMulMatrix(D3DXMATRIX *a, D3DXMATRIX *b);        // 0x55d780 (fixmath.cpp)
void SinCos2(int angle, int *sin, int *cos);                 // 0x55e6e0 (fixmath.cpp)
}

// 0x533f40 (near: retail loads the 1.0 first in the two reciprocals):
// draws the grid of the shadow on the ground with the shadow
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

    dev = Ghw_GetDevice();
    if (!DEFSHADOWMAT(obj->def))
        return;
    dev->SetRenderState(D3DRS_AMBIENT, 0xffffff);
    memset(&mat, 0, sizeof(mat));
    mat.Ambient.a = 1.0f;
    dev->SetMaterial(&mat);
    D3DXMatrixIdentity(&world);
    dev->SetTransform(D3DTS_WORLD, &world);
    sx = 1.0f / DEFFLOAT(obj->def, 0xe8);
    sz = 1.0f / DEFFLOAT(obj->def, 0xec);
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
    g_e9f3a8 = tm = *FMulMatrix(&tm, &rm);
    Ghw_SelectMaterial(DEFSHADOWMAT(sh->obj->def), 0x100000);
    dev->SetStreamSource(0, (IDirect3DVertexBuffer8 *)g_ShadowIB, sizeof(SHADOWVERT));
    dev->SetIndices((IDirect3DIndexBuffer8 *)g_ShadowVB, sh->vbase);
    dev->SetVertexShader(0x212);
    dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, g_ShadowVerts[sh->size - 1], g_ShadowFirst[sh->size - 1],
                              g_ShadowTris[sh->size - 1]);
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
extern "C" char g_Camera[];                                  // 0x715930 (render.cpp)
#define CAMPLANE(i) ((float *)(g_Camera + 0x13c + (i) * 16))

// 0x535990 (near: the float order of the planes): the shadows that a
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
        *(float *)&range = sh->obj->radius * (1.0f / 65536.0f) * -5.0f;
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
