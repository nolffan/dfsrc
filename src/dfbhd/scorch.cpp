// scorch.cpp -- the scorch marks and the scars of the bullets and the
// broken glass on the walls of the world: their textures (scorch1.tga,
// the glass), their memory ("SCAR MEM BASE"), their vertex and index
// buffers.
// Reconstructed for dfsrc from dfbhd.exe (0x526f80..0x52a8d0).

#include "dfint.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <d3dx8math.h>
#include "render.h"
#include "render1.h"
#include "game.h"

extern "C" {
// nlib.h (P12) gives mem_InitHeap three parameters; the game gives four.
int mem_InitHeap(void *heap, int base, int size, char *name); // 0x563de0
void mem_FreeHeap(void *heap);                               // 0x563e00
void *mem_HeapFree(void *heap, void *p);                     // 0x563e50
extern char g_NoText[];                                      // 0x71e014
void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out);     // 0x560160 (fixmath.cpp)
void D3DToVec(VECTOR *out, D3DVECTOR *v);                    // 0x55d610 (fixmath.cpp)
void VecToD3D(D3DVECTOR *out, VECTOR *v);                    // 0x55d5d0 (fixmath.cpp)
void FPlaceMatrix(D3DXMATRIX *m, PLACE *place);              // 0x55db60 (fixmath.cpp)
D3DXMATRIX *FMatrixInvert(D3DXMATRIX *m);                    // 0x55d920 (fixmath.cpp)
int ClipSphere(struct VIEW *v, VECTOR *p, int r);            // 0x4187e0 (chardefs.cpp)
extern char g_Camera[];                                      // 0x715930 (client.h's VIEW)
}

extern OBJECT *g_Objects2;                                   // 0x715908
extern int g_ObjectMasks[];                                  // 0xdc3e54 (render.cpp)

// A texture of the scorch marks (0x1c bytes).
struct SCORCHTEX {
    char name[0x10];                            // +0x00
    GTexture *tex;                              // +0x10
    GMaterial *mat;                             // +0x14
    int flags;                                  // +0x18
};

// A scar on an object (0x40 bytes, 0x400 at 0xdf4820).
struct SCAR {
    VECTOR n;                                   // +0x00, the normal of the face
    VECTOR u;                                   // +0x0c, the axes of the mark (16.16)
    VECTOR v;                                   // +0x18
    VECTOR pos;                                 // +0x24
    int radius;                                 // +0x30
    SCORCHTEX *tex;                             // +0x34, 0: free
    OBJECT *obj;                                // +0x38
    unsigned char onobj;                        // +0x3c, not 0: drawn with obj
    char unknown3d[0x40 - 0x3d];
};

// A vertex of a scar (0x28 bytes, the format 0x212): the place, the
// normal and two pairs of texture coordinates.
struct SCARVTX {
    float x, y, z;                              // +0x00
    float nx, ny, nz;                           // +0x0c
    float u, v;                                 // +0x18
    float u2, v2;                               // +0x20
};

// The scars of an object (OBJECT+0x28c): blocks of eight.
// Each of the eight slots is a level of detail of the model.
struct SCARBLOCK {
    SCORCHTEX *tex;                             // +0x00
    VECTOR pos;                                 // +0x04, the hit
    int size;                                   // +0x10
    int nlods;                                  // +0x14
    int nfaces[8];                              // +0x18
    int nverts[8];                              // +0x38
    short *faces[8];                            // +0x58, three indices a face
    SCARVTX *verts[8];                          // +0x78
    unsigned int flags;                         // +0x98, 1: drawn in this frame
    SCARBLOCK *next;                            // +0x9c
};

struct SCARLIST {
    int count;                                  // +0x00, the blocks
    SCARBLOCK *first;                           // +0x04
};

#define OBJSCARS(obj) (*(SCARLIST **)((char *)(obj) + 0x28c))
#define OBJSCARS2(obj) (*(int *)((char *)(obj) + 0x290))

D3DXMATRIX g_ScorchMatrix;                                   // (an empty constructor, 0x526f80)
GVertexBuffer g_ScorchVB;                                    // 0xdf4800
GIndexBuffer g_ScorchIB;                                     // 0xdf47e8
GVertexBuffer g_GlassVB;                                     // 0xdf47c8
GIndexBuffer g_GlassIB;                                      // 0xdf4730
char g_ScorchHeap[0x7c];                                     // 0xdf4748, a HEAP (nlib.h)
SCAR g_Scars[0x400];                                         // 0xdf4820
OBJECT *g_ScarObject;                                        // 0xdf4728
int g_ScarHeapOk;                                            // 0xe04820, not 0: the heap of the scars is there
SCAR *g_VisScars[0x400];                                     // 0xdf3728
int g_NumVisScars;                                           // 0xdf481c
SCAR *g_ScarList = g_Scars;                                  // 0x64d6d0
SCORCHTEX g_ScorchTex[] = {                                  // 0x64d6d8
    { "scorch1.tga", 0, 0, 0 },
    { "scorch2.tga", 0, 0, 0 },
    { "scorch3.tga", 0, 0, 0 },
    { "scorch4.tga", 0, 0, 0 },
    { "bigscar.tga", 0, 0, 0x80000 },
    { "brkglsa.tga", 0, 0, 0x40000 },
    { "brkglsb.tga", 0, 0, 0x40000 },
    { "brkglsc.tga", 0, 0, 0x40000 },
    { "brkglsd.tga", 0, 0, 0x40000 },
    { "eurgls1.tga", 0, 0, 0x40000 },
    { "eurgls2.tga", 0, 0, 0x40000 },
    { "cglas1a.tga", 0, 0, 0x40000 },
    { "cglas1b.tga", 0, 0, 0x40000 },
    { "cglas2a.tga", 0, 0, 0x40000 },
    { "cglas2b.tga", 0, 0, 0x40000 },
    { "atgls1a.tga", 0, 0, 0x40000 },
    { "atgls1b.tga", 0, 0, 0x40000 },
    { "atgls2a.tga", 0, 0, 0x40000 },
    { "atgls2b.tga", 0, 0, 0x40000 },
    { "atgls3a.tga", 0, 0, 0x40000 },
    { "atgls3b.tga", 0, 0, 0x40000 },
    { "atgls4a.tga", 0, 0, 0x40000 },
    { "atgls4b.tga", 0, 0, 0x40000 },
    { "cglwd1.tga", 0, 0, 0x40000 },
    { "atgls5a.tga", 0, 0, 0x40000 },
    { "atgls5b.tga", 0, 0, 0x40000 },
    { "atgls6a.tga", 0, 0, 0x40000 },
    { "" }
};


// A kind of glass or of scar: the textures first..last of g_ScorchTex and
// the size (16.16). Retail bug: the search of a kind stops at -1, but the
// table ends with 0.
struct GLASSKIND {
    int kind;                                   // +0x00
    int first;                                  // +0x04
    int last;                                   // +0x08
    int size;                                   // +0x0c
};

// An effect of broken glass and the chance of it (0..1).
struct GLASSEFFECT {
    char name[0x20];                            // +0x00
    float hit;                                  // +0x20, the chance on a hit
    float blast;                                // +0x24, on a blast
};

// A part of a model that is glass (0xc0 bytes): the name of the part, of
// the user point at its middle and of the model; the effects when it
// breaks, its kind (GLASSKIND) and its half size (16.16).
struct GLASSPART {
    char part[0x10];                            // +0x00
    char point[0x10];                           // +0x10
    char model[0x10];                           // +0x20
    char effects[4][0x20];                      // +0x30
    int kind;                                   // +0xb0
    int size;                                   // +0xb4
    int atpoint;                                // +0xb8, the effect at the user point (else at the hit)
    int breaks;                                 // +0xbc, 1: it breaks (BreakGlass), 0: a scar
};

GLASSKIND g_GlassKinds[] = {                                 // 0x64da08
    { 1, 0, 3, 0x2000 },
    { 2, 4, 4, 0x20000 },
    { 3, 5, 8, 0x3cccc },
    { 4, 9, 10, 0x29999 },
    { 7, 11, 12, 0x79999 },
    { 8, 13, 14, 0x33333 },
    { 9, 15, 16, 0x23333 },
    { 10, 17, 18, 0x46666 },
    { 11, 19, 20, 0x140000 },
    { 12, 21, 22, 0xccccc },
    { 13, 23, 23, 0xb3333 },
    { 14, 17, 18, 0x4b851 },
    { 15, 24, 25, 0x10cccc },
    { 16, 24, 25, 0xe147a },
    { 17, 26, 26, 0x40000 },
    { 0 },
#ifdef DFSRC_MODERN
    { -1 },     // the end that the searches look for (RETAIL_BUGS.md)
#endif
};
GLASSEFFECT g_GlassEffects[] = {                             // 0x64db08
    { "Effect_BldGlassExp", 1.0f, 0.33f },
    { "Effect_BldPaperExp", 0.1f, 0.05f },
    { "Effect_BldFireExp", 0.2f, 0.05f },
    { "Effect_BldDustExp", 0.33f, 0.1f },
    { "" },
};
GLASSPART g_GlassParts[] = {                                 // 0x64dbd0
    { "GLASS1", "GLASS", "eurhr2", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 3, 0x20000, 1, 1 },
    { "GLASS1", "GLASS", "eurhr2a", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 3, 0x20000, 1, 1 },
    { "GLASS1", "GLASS", "eurhr2b", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 3, 0x20000, 1, 1 },
    { "GLASS2", "GLASS02", "eurhr1", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 4, 0x20000, 1, 1 },
    { "GLASS2", "GLASS02", "eurhr1b", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 4, 0x20000, 1, 1 },
    { "GLASS2", "GLASS02", "eurhr1c", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 4, 0x20000, 1, 1 },
    { "GLASS2", "GLASS02", "eurhr3", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 4, 0x20000, 1, 1 },
    { "GLASS2", "GLASS02", "eurhr3b", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 4, 0x20000, 1, 1 },
    { "GLASS2", "GLASS02", "eurhr3c", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 4, 0x20000, 1, 1 },
    { "GLASS1", "GLASS1", "atrm2a", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 9, 0x8000, 1, 1 },
    { "GLASS2", "GLASS2", "atrm2a", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 14, 0x10000, 1, 1 },
    { "GLASS3", "GLASS3", "atrm2a", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 16, 0x40000, 1, 1 },
    { "GLASS1", "GLASS1", "atrm2b", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 9, 0x8000, 1, 1 },
    { "GLASS2", "GLASS2", "atrm2b", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 14, 0x10000, 1, 1 },
    { "GLASS3", "GLASS3", "atrm2b", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 15, 0x40000, 1, 1 },
    { "GLASS1", "GLASS1", "atrm2c", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 9, 0x8000, 1, 1 },
    { "GLASS2", "GLASS2", "atrm2c", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 14, 0x10000, 1, 1 },
    { "GLASS3", "GLASS3", "atrm2c", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 15, 0x40000, 1, 1 },
    { "GLASS1", "GLASS1", "ctrblda", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 7, 0x20000, 1, 1 },
    { "GLASS2", "GLASS2", "ctrblda", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 8, 0x10000, 1, 1 },
    { "GLASS1", "GLASS1", "ctrbldb", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 7, 0x20000, 1, 1 },
    { "GLASS2", "GLASS2", "ctrbldb", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 8, 0x10000, 1, 1 },
    { "GLASS1", "GLASS01", "airtowr1", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 13, 0x20000, 1, 1 },
    { "GLASS1", "GLASS1", "atrm1a", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 9, 0x8000, 1, 1 },
    { "GLASS2", "GLASS2", "atrm1a", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 10, 0x10000, 1, 1 },
    { "GLASS3", "GLASS3", "atrm1a", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 11, 0x80000, 1, 1 },
    { "GLASS4", "GLASS4", "atrm1a", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 12, 0x20000, 1, 1 },
    { "GLASS1", "GLASS1", "atrm1b", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 9, 0x8000, 1, 1 },
    { "GLASS2", "GLASS2", "atrm1b", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 10, 0x10000, 1, 1 },
    { "GLASS3", "GLASS3", "atrm1b", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 11, 0x80000, 1, 1 },
    { "GLASS4", "GLASS4", "atrm1b", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 12, 0x20000, 1, 1 },
    { "GLASS1", "GLASS1", "atrm1c", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 9, 0x8000, 1, 1 },
    { "GLASS2", "GLASS2", "atrm1c", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 10, 0x10000, 1, 1 },
    { "GLASS3", "GLASS3", "atrm1c", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 11, 0x80000, 1, 1 },
    { "GLASS4", "GLASS4", "atrm1c", { "Effect_BldGlassExp", "Effect_BldPaperExp", "Effect_BldFireExp", "Effect_BldDustExp" }, 12, 0x20000, 1, 1 },
    { "" },
};

// 0x527050
void InitScorch(void)
{
    memset(g_Scars, 0, sizeof(g_Scars));
    g_ScarList = g_Scars;
    mem_FreeHeap(g_ScorchHeap);
    g_ScarHeapOk = 0;
    g_ScarHeapOk = !mem_InitHeap(g_ScorchHeap, 0xbad00000, 0x100000, "SCAR MEM BASE");
}

// 0x5270b0
void LoadScorchTextures(void)
{
    SCORCHTEX *t;

    for (t = g_ScorchTex; t->name[0]; t++) {
        t->tex = LoadTexture2(t->name, g_NoText, 0, t->flags | 1);
        t->mat = Ghw_NewMaterial(t->tex, 0x20651);
        t->mat->Set44(1, 0, 0, 0);
    }
}

// 0x527110
void InitScorchBuffers(void)
{
    g_ScorchVB.Init(0x142, 0x18, 1000);
    g_ScorchIB.Init(0x834);
    g_GlassVB.Init(0x212, 0x28, 1000);
    g_GlassIB.Init(0x834);
}

// 0x527160
void FreeScorchBuffers(void)
{
    g_ScorchIB.Free();
    g_ScorchVB.Free();
    g_GlassIB.Free();
    g_GlassVB.Free();
}

// 0x527190
void ResetScorch(void)
{
    memset(g_Scars, 0, sizeof(g_Scars));
    g_ScarList = g_Scars;
    mem_FreeHeap(g_ScorchHeap);
    g_ScarHeapOk = 0;
}

// 0x5271d0: the buffers are filled from the start again.
void DiscardScorchBuffers(void)
{
    g_ScorchVB.m_Discard = 1;
    g_ScorchIB.m_Discard = 1;
    g_GlassVB.m_Discard = 1;
    g_GlassIB.m_Discard = 1;
}

// 0x5271f0: out is v of length 1; returns the length of v.
float NormalizeVec(D3DXVECTOR3 *out, D3DXVECTOR3 *v)
{
    float len = (float)sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    float s = 1.0f / len;

    out->x = s * v->x;
    out->y = s * v->y;
    out->z = s * v->z;
    return len;
}

extern "C" {
void PlaceMatrixEx(MATRIX *m, PLACE *place, int scale);      // 0x55f260 (game.h)
void PlaceMatrix(MATRIX *m, PLACE *place);                   // 0x55eee0 (fixmath.cpp)
void TransformDir(MATRIX *m, VECTOR *in, VECTOR *out);       // 0x560240 (game.h)
EFFECT *SpawnParticle(PARTICLE *particle, int flags);        // 0x55bf40 (dialog.h)
int BreakGlass(OBJECT *obj, DFINT part, int x, int y, int z, int kind, int a); // 0x529a00
}

// The kind of glass k: the texture (a random one of first..last).
inline SCORCHTEX *GlassTex(unsigned char k)
{
    GLASSKIND *g;
    int n;

    for (g = g_GlassKinds; g->kind != -1; g++) {
        if (g->kind == k) {
            n = g->last - g->first;
            if (n <= 0)
                return &g_ScorchTex[g->first];
            return &g_ScorchTex[rand() % (n + 1) + g->first];
        }
    }
    return 0;
}

// The size of the kind k (16.16).
inline int GlassSize(unsigned char k)
{
    GLASSKIND *g;

    for (g = g_GlassKinds; g->kind != -1; g++) {
        if (g->kind == k)
            return g->size;
    }
    return 0x10000;
}

// The glass part name of the model.
inline GLASSPART *FindGlass(char *name, MODEL *model)
{
    GLASSPART *g;

    for (g = g_GlassParts; g->part[0]; g++) {
        if (!_stricmp(g->part, name) && !_stricmp(g->model, (char *)model + 8))
            return g;
    }
    return 0;
}

// The effect name of the broken glass, by its chance on a hit.
inline void GlassEffect(PARTICLE *p, char *name)
{
    GLASSEFFECT *e;

    if (name) {
        if (!*name)
            return;
        for (e = g_GlassEffects; e->name[0]; e++) {
            if (!_stricmp(e->name, name)) {
                srand(rand());
                if (rand() % 100 > (int)(e->hit * 100.0f))
                    return;
                break;
            }
        }
    }
    if (*name) {
        p->name = name;
        p->particle = 0;
        SpawnParticle(p, 0);
    }
}

// The same on a blast.
inline void GlassBlastEffect(PARTICLE *p, char *name)
{
    GLASSEFFECT *e;

    if (name) {
        if (!*name)
            return;
        for (e = g_GlassEffects; e->name[0]; e++) {
            if (!_stricmp(e->name, name)) {
                srand(rand());
                if (rand() % 100 > (int)(e->blast * 100.0f))
                    return;
                break;
            }
        }
    }
    if (*name) {
        p->name = name;
        p->particle = 0;
        SpawnParticle(p, 0);
    }
}

// The model that an object shows: its other model when it has one and
// the flag 8 is set.
inline MODEL *ObjectModel(OBJECT *obj)
{
    MODEL *m;

    if ((obj->flags & 8) && (m = (MODEL *)obj->unknown2c) != 0)
        return m;
    return obj->model;
}

// 0x527240: a hit at (x, y, z) on the part name of the glass of obj: each
// user point of the glass that is near the hit breaks (BreakGlass) or
// gets a scar, with the effects of the glass. Returns the points hit.
// near: retail has an epilogue for each early return.
int HitGlass(char *name, OBJECT *obj, int part, int x, int y, int z, int kind)
{
    MATRIX m;
    PARTICLE p;
    int i;
    VECTOR v;
    MODEL *model;
    GLASSPART *g;
    USERPOINT *pt;
    int n;
    int r;

    if (!obj || !obj->def)
        return 0;
    if (obj->def->flags & 0x10000000)
        return 0;
    if (!(obj->flags & 8) || !(model = (MODEL *)obj->unknown2c))
        model = obj->model;
    if (!model)
        return 0;
    g = FindGlass(name, model);
    if (!g)
        return 0;
    if (!GlassTex((unsigned char)kind))
        return 0;
    if (!GlassTex((unsigned char)g->kind))
        return 0;
    GlassSize((unsigned char)g->kind);
    memset(&p, 0, sizeof(p));
    pt = *(USERPOINT **)((char *)model + 0xb4);
    n = 0;
    if (obj->unknown12c)
        PlaceMatrixEx(&m, &obj->place, obj->unknown12c);
    else if (obj->def->unknown184)
        PlaceMatrixEx(&m, &obj->place, obj->def->unknown184);
    else
        PlaceMatrix(&m, &obj->place);
    for (i = 0; i < *(int *)((char *)model + 0xb0); i++, pt++) {
        if (_stricmp(pt->name, g->point))
            continue;
        v = pt->pos;
        TransformPoint(&m, &v, &p.pos);
        r = g->size;
        if (x < p.pos.x - r || x > r + p.pos.x || y < p.pos.y - r || y > r + p.pos.y
            || z < p.pos.z - r || z > r + p.pos.z)
            continue;
        n++;
        if (!g->atpoint) {
            p.pos.x = x;
            p.pos.y = y;
            p.pos.z = z;
        }
        if (g->breaks) {
            if (!BreakGlass(obj, part, p.pos.x, p.pos.y, p.pos.z, g->kind, 0))
                continue;
        } else {
            AddScar(obj, part, p.pos.x, p.pos.y, p.pos.z, g->kind, 1);
        }
        v = *(VECTOR *)((char *)pt + 0xc);
        TransformDir(&m, &v, &v);
        p.dir = v;
        p.type = 2;
        GlassEffect(&p, g->effects[0]);
        GlassEffect(&p, g->effects[1]);
        GlassEffect(&p, g->effects[2]);
        GlassEffect(&p, g->effects[3]);
    }
    return n;
}

// 0x527850: a blast at pos with the radius r on the glass name of obj (a
// static object): each user point of the glass in the radius that is not
// broken yet breaks or gets a scar, with the effects of the glass.
// near: the registers; our frame is 8 bytes larger (0x68, retail 0x60),
// and retail tests the model after the join of its two choices (ours
// tests it in the second choice). The if/else and ?: forms of the choice
// of the model change nothing.
void BlastGlass(OBJECT *obj, VECTOR *pos, int r, char *name)
{
    PARTICLE p;
    VECTOR c;
    D3DXVECTOR3 a;
    D3DXVECTOR3 b;
    D3DXVECTOR3 d;
    VECTOR v;
    int i;
    MODEL *model;
    GLASSPART *g;
    USERPOINT *pt;
    SCARLIST *list;
    SCARBLOCK *blk;

    if (!obj || obj->def->category != 5)
        return;
    memset(&p, 0, sizeof(p));
    if (!(obj->flags & 8) || !(model = (MODEL *)obj->unknown2c))
        model = obj->model;
    if (!model)
        return;
    g = FindGlass(name, model);
    if (!g)
        return;
    if (!GlassTex((unsigned char)g->kind))
        return;
    memset(&p, 0, sizeof(p));
    pt = *(USERPOINT **)((char *)model + 0xb4);
    UpdateObjMatrix(obj);
    for (i = 0; i < *(int *)((char *)model + 0xb0); i++, pt++) {
        if (_stricmp(pt->name, g->point))
            continue;
        v = pt->pos;
        TransformPoint(OBJMATRIX(obj), &v, &v);
        list = OBJSCARS(obj);
        if (list) {
            for (blk = list->first; blk; blk = blk->next) {
                if (blk->pos.x == v.x && blk->pos.y == v.y && blk->pos.z == v.z)
                    break;
            }
            if (blk)
                continue;
        }
        c = v;
        a.x = pos->x * (1.0f / 65536.0f);
        a.y = pos->y * (1.0f / 65536.0f);
        a.z = pos->z * (1.0f / 65536.0f);
        b.x = v.x * (1.0f / 65536.0f);
        b.y = v.y * (1.0f / 65536.0f);
        b.z = v.z * (1.0f / 65536.0f);
        d = a - b;
        if ((int)(D3DXVec3Length(&d) * 65536.0f) > r)
            continue;
        if (!g->atpoint)
            c = *pos;
        if (g->breaks) {
            if (!BreakGlass(obj, 0, c.x, c.y, c.z, g->kind, 0))
                continue;
        } else {
            AddScar(obj, 0, c.x, c.y, c.z, g->kind, 1);
        }
        v = *(VECTOR *)((char *)pt + 0xc);
        TransformDir(OBJMATRIX(obj), &v, &v);
        p.pos = c;
        p.dir = v;
        p.type = 2;
        GlassBlastEffect(&p, g->effects[0]);
        GlassBlastEffect(&p, g->effects[1]);
        GlassBlastEffect(&p, g->effects[2]);
        GlassBlastEffect(&p, g->effects[3]);
    }
}

#pragma warning(disable: 4035)
// The dot product (16.16) of a and b with a 64-bit sum.
inline int ScarDot(VECTOR *a, VECTOR *b)
{
#ifdef DFSRC_NOASM
    return dfsrc_dot3_shr(a->x, b->x, a->y, b->y, a->z, b->z, 16, 0);
#else
    __asm {
        mov esi, a
        mov edi, b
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
        shrd eax, edx, 16
    }
#endif
}
#pragma warning(default: 4035)

extern "C" {
void SinCos2(int angle, int *sin, int *cos);                 // 0x55e6e0 (fixmath.cpp)
void Cross(VECTOR *out, VECTOR *a, VECTOR *b);               // 0x55e8b0 (fixmath.cpp)
}
extern int g_NumObjects2;                                    // 0x683f14
extern int g_Frame;                                          // 0x9f374c

// The length of a vector of doubles.
inline double ScarLen(double x, double y, double z)
{
    return sqrt(x * x + y * y + z * z);
}

// near (1472 of 1471 bytes, 448 instructions): one difference is left.
// Retail keeps obj in ecx and the temporary values (the end of the array,
// the definition, the set, the matrix function) in eax, from 0x527e2c to
// the `call *%eax` at 0x527e8a; ours has obj in eax and the others in ecx
// (`call *%ecx`). Tried: "g_Objects2 + n", the test of the range written
// with &&, "(*model->matrix)(...)", the tests of the model in other
// forms. Wave 6, without result: three `if` for the range, the test of
// kind in the same condition, the operands of the comparisons exchanged,
// a local for the mesh, a conditional expression for the model.
// Done in wave 6: the length is an inline function of three doubles (its
// arguments are loaded z, y, x, and VC6 keeps the conversion of u.x in a
// slot for the later product); the vector of the second cross product is
// also the copy of u (one variable, thus the stores of its fields are
// not moved after the next loads); u and v are copied field by field.
// 0x527e10: a scar of the kind kind at (x, y, z) on the face of obj that
// the hit hit (+0x7c: the part of the mesh, +0x80: the face); rnd turns
// it at random. The scars are used in a ring.
// The part (+0x7c of hit) is read again in each expression.
void AddScar(OBJECT *obj, DFINT hit, int x, int y, int z, int kind, int rnd)
{
    MODEL *model;
    MATRIX *m;
    MESH *mesh;
    MESHPART *mp;
    char *f;
    MESHVERT *nv;
    int face;
    VECTOR n;
    int ax, ay, az;
    double len;
    int sn, cs;
    VECTOR u;

    if (!kind)
        return;
    if (obj < g_Objects2 || obj >= &g_Objects2[g_NumObjects2] || !obj->def)
        return;
    if (z <= g_Sky.water)
        return;
    if (!(obj->flags & 8) || !(model = (MODEL *)obj->unknown2c)) {
        model = obj->model;
        if (!model)
            return;
    }
    if (!model->mesh || !model->set || !model->matrix)
        return;
    m = model->matrix(model->mesh, obj, 0);
    if (*(int *)((char *)hit + 0x7c) < 0 || *(int *)((char *)hit + 0x7c) >= model->mesh->numparts)
        return;
    m += *(int *)((char *)hit + 0x7c);
    if (!m)
        return;
    mp = &model->mesh->parts[*(int *)((char *)hit + 0x7c)];
    if (!mp)
        return;
    face = *(int *)((char *)hit + 0x80);
    if (face < 0 || face >= mp->numfaces)
        return;
    f = (char *)&mp->faces[face];
    if (!f)
        return;
    if (*(int *)(f + 0x24) & 0x400)
        return;
    nv = &(*(MESHVERT **)((char *)mp + 0x18))[*(short *)(f + 6)];
    if (!nv)
        return;
    n.x = nv->x << 2;
    n.y = nv->y << 2;
    n.z = nv->z << 2;
    TransformDir(m, &n, &n);
    g_ScarList->n.x = n.x;
    g_ScarList->n.y = n.y;
    g_ScarList->n.z = n.z;
    ax = abs(n.x);
    ay = abs(n.y);
    az = abs(n.z);
    if (ax > ay && ax > az) {
        if (ay > az) {
            g_ScarList->u.x = n.y;
            g_ScarList->u.y = -n.x;
            g_ScarList->u.z = 0;
        } else {
            g_ScarList->u.x = n.z;
            g_ScarList->u.y = 0;
            g_ScarList->u.z = -n.x;
        }
    } else if (ay > ax && ay > az) {
        if (ax > az) {
            g_ScarList->u.x = -n.y;
            g_ScarList->u.y = n.x;
            g_ScarList->u.z = 0;
        } else {
            g_ScarList->u.x = 0;
            g_ScarList->u.y = n.z;
            g_ScarList->u.z = -n.y;
        }
    } else if (ax > ay) {
        g_ScarList->u.x = -n.z;
        g_ScarList->u.y = 0;
        g_ScarList->u.z = n.x;
    } else {
        g_ScarList->u.x = 0;
        g_ScarList->u.y = -n.z;
        g_ScarList->u.z = n.y;
    }
    len = ScarLen(g_ScarList->u.x, g_ScarList->u.y, g_ScarList->u.z);
    if (len != 0.0) {
        len = 65536.0 / len;
        g_ScarList->u.x = (int)(g_ScarList->u.x * len);
        g_ScarList->u.y = (int)(g_ScarList->u.y * len);
        g_ScarList->u.z = (int)(g_ScarList->u.z * len);
    }
    Cross(&g_ScarList->v, &g_ScarList->n, &g_ScarList->u);
    Cross(&u, &g_ScarList->v, &g_ScarList->u);
    if (ScarDot(&u, &g_ScarList->n) < 0) {
        g_ScarList->u.x = -g_ScarList->u.x;
        g_ScarList->u.y = -g_ScarList->u.y;
        g_ScarList->u.z = -g_ScarList->u.z;
    }
    if (rnd)
        SinCos2(rand() << 16, &sn, &cs);
    else
        SinCos2(0, &sn, &cs);
    {
    VECTOR v;

    u.x = g_ScarList->u.x;
    u.y = g_ScarList->u.y;
    u.z = g_ScarList->u.z;
    v.x = g_ScarList->v.x;
    v.y = g_ScarList->v.y;
    v.z = g_ScarList->v.z;
    g_ScarList->u.x = FixedMul22(cs, u.x) - FixedMul22(sn, v.x);
    g_ScarList->u.y = FixedMul22(cs, u.y) - FixedMul22(sn, v.y);
    g_ScarList->u.z = FixedMul22(cs, u.z) - FixedMul22(sn, v.z);
    g_ScarList->v.x = FixedMul22(sn, u.x) + FixedMul22(cs, v.x);
    g_ScarList->v.y = FixedMul22(sn, u.y) + FixedMul22(cs, v.y);
    g_ScarList->v.z = FixedMul22(sn, u.z) + FixedMul22(cs, v.z);
    }
    g_ScarList->pos.x = x;
    g_ScarList->pos.y = y;
    g_ScarList->pos.z = z;
    g_ScarList->obj = obj;
    g_ScarList->onobj = obj->def->category == 5;
    g_ScarList->tex = GlassTex((unsigned char)kind);
    if (!g_ScarList->tex)
        return;
    g_ScarList->radius = GlassSize((unsigned char)kind);
    if (++g_ScarList >= &g_Scars[0x400])
        g_ScarList = g_Scars;
}

// 0x5283d0: a hit on the object makes a crack in its glass or a scar.
void ImpactMark(OBJECT *obj, DFINT part, int x, int y, int z, int kind)
{
#ifdef DFSRC_MODERN
    if (kind && obj && part && obj->def && !(obj->def->flags & 0x10000000) && !(obj->flags & 2)) {
#else
    if (kind && obj && part && !(obj->def->flags & 0x10000000) && !(obj->flags & 2) && obj->def) {
#endif
        if (HitGlass("GLASS1", obj, part, x, y, z, kind))
            return;
        if (HitGlass("GLASS2", obj, part, x, y, z, kind))
            return;
        if (HitGlass("GLASS3", obj, part, x, y, z, kind))
            return;
        if (HitGlass("GLASS4", obj, part, x, y, z, kind))
            return;
        if (kind != 2)
            AddScar(obj, part, x, y, z, 1, 1);
    }
}

// 0x5284c0: the list of the scars that can be seen: near the camera, on
// an object that is drawn (or that holds a drawn object), and in the view.
// near: we keep r + range in a slot over the loop of the held objects;
// retail adds it again after the loop (one slot fewer). Tried: range + r
// (no change), s->radius + range in the last test (2 bytes more).
// Wave 6, without result (same code): a local for the sum of the first
// two tests, an unsigned sum in the last test, the operands of the last
// test exchanged, s->radius in the first two tests. `r +
// g_Sky.fogdist` gives 413 bytes, `abs(out.x) - range >= r` 408.
void FindVisibleScars(void)
{
    int vis;
    int range;
    int n;
    int bit;
    int r;
    VECTOR cam;
    VECTOR out;
    SCAR *s;
    unsigned int *held;
    int k;

    cam = *(VECTOR *)(g_Camera + 4);
    range = g_Sky.fogdist;
    g_NumVisScars = 0;
    s = g_Scars;
    for (n = 0x400; n; n--, s++) {
        if (!s->tex || !s->obj)
            continue;
        r = s->radius;
        if (abs(s->pos.x - cam.x) > r + range)
            continue;
        if (abs(s->pos.y - cam.y) > r + range)
            continue;
        if (s->onobj) {
            if (!(g_ObjectMasks[s->obj - g_Objects2] & 0xfffffff))
                continue;
        } else if (*(unsigned int *)((char *)s->obj + 0x234)) {
            vis = 0;
            held = (unsigned int *)((char *)s->obj + 0x234);
            for (k = 0; k < 4; k++, held++) {
                if (*held) {
                    bit = 1 << ((*held >> 12) & 0x1f);
                    if (g_ObjectMasks[&g_Objects2[*held >> 20] - g_Objects2] & bit)
                        vis = 1;
                }
            }
            if (!vis)
                continue;
        }
        TransformPoint((MATRIX *)(g_Camera + 0xbc), &s->pos, &out);
        if (abs(out.x) >= r + range)
            continue;
        if (ClipSphere((struct VIEW *)g_Camera, &out, r) == 1)
            continue;
        g_VisScars[g_NumVisScars++] = s;
    }
}

// A vertex of a scorch mark (0x18 bytes, the format 0x142).
struct SCORCHVTX {
    D3DXVECTOR3 pos;                            // +0x00
    DWORD color;                                // +0x0c
    float u, v;                                 // +0x10
};

// 0x528660: draws the visible scars (g_VisScars) that are not on an
// object: a quad each, the scars of one material in one batch.
// near: the registers and the slots of the temporaries.
void DrawVisibleScars(void)
{
    IDirect3DDevice8 *dev;
    D3DXMATRIX m;
    int full;
    int left;
    GMaterial *mat;
    int i;
    SCAR **ps;
    SCAR *s;
    unsigned vcount, icount, vstart, istart;
    SCORCHVTX *vdata;
    short *idata;
    int nv, ni;
    int base;
    D3DXVECTOR3 p, da, db;
    VECTOR a, b;

    dev = Ghw_GetDevice();
    if (!g_NumVisScars)
        return;
    SetObjectLight();
    Ghw_SetBlendMode(0);
    D3DXMatrixIdentity(&m);
    dev->SetTransform(D3DTS_WORLD, &m);
    dev->SetVertexShader(0x142);
    dev->SetStreamSource(0, g_ScorchVB.m_pVB, 0x18);
    dev->SetIndices(g_ScorchIB.m_pIB, 0);
    left = g_NumVisScars;
    while (left) {
        ni = 0;
        nv = 0;
        if (g_ScorchVB.LockAll(&vcount, &vstart, (void **)&vdata)) {
            g_ScorchVB.Unlock();
            return;
        }
        if (g_ScorchIB.LockAll(&icount, &istart, (void **)&idata)) {
            g_ScorchVB.Unlock();
            return;
        }
        mat = 0;
        base = vstart;
        for (i = 0, ps = g_VisScars; i < g_NumVisScars; i++, ps++) {
            s = *ps;
            if (!s)
                continue;
            if (s->tex->mat != mat) {
                if (mat)
                    continue;
                mat = s->tex->mat;
            }
            if (vcount < 4 || icount < 6) {
                full = 1;
                break;
            }
            VecToD3D((D3DVECTOR *)&p, &s->pos);
            a.x = FixedMul(s->u.x, s->radius);
            a.y = FixedMul(s->u.y, s->radius);
            a.z = FixedMul(s->u.z, s->radius);
            b.x = FixedMul(s->v.x, s->radius);
            b.y = FixedMul(s->v.y, s->radius);
            b.z = FixedMul(s->v.z, s->radius);
            VecToD3D((D3DVECTOR *)&da, &a);
            VecToD3D((D3DVECTOR *)&db, &b);
            vdata[0].pos = p - da - db;
            vdata[0].color = 0xff7f7f7f;
            vdata[0].u = 0.0f;
            vdata[0].v = 0.0f;
            vdata[1].pos = da + p - db;
            vdata[1].color = 0xff7f7f7f;
            vdata[1].u = 1.0f;
            vdata[1].v = 0.0f;
            vdata[2].pos = p - da + db;
            vdata[2].color = 0xff7f7f7f;
            vdata[2].u = 0.0f;
            vdata[2].v = 1.0f;
            vdata[3].pos = da + p + db;
            vdata[3].color = 0xff7f7f7f;
            vdata[3].u = 1.0f;
            vdata[3].v = 1.0f;
            *idata++ = base;
            *idata++ = base + 1;
            *idata++ = base + 2;
            *idata++ = base + 1;
            *idata++ = base + 3;
            *idata++ = base + 2;
            vdata += 4;
            nv += 4;
            ni += 6;
            vcount -= 4;
            icount -= 6;
            base += 4;
            *ps = 0;
            left--;
        }
        if (full) {
            g_ScorchIB.Unlock(icount + ni);
            g_ScorchVB.Unlock(vcount + nv);
            full = 0;
        } else {
            g_ScorchIB.Unlock(ni);
            g_ScorchVB.Unlock(nv);
        }
        if (nv) {
            Ghw_SelectMaterial(mat, 0x10100000);
            dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, vstart, nv, istart, (unsigned)ni / 3);
        }
    }
}

// 0x528be0: removes the scars of the object; returns their number.
int RemoveObjectScars(OBJECT *obj)
{
    SCAR *s = g_Scars;
    int n = 0;
    int i;

    for (i = 0; i < 0x400; i++, s++) {
        if (s->obj == obj) {
            s->obj = 0;
            n++;
        }
    }
    FreeObjectScars(obj);
    return n;
}

// A vertex of the mesh that a scar is cut from (0x18 bytes): the place and
// the normal.
struct SCARVERT {
    D3DVECTOR pos;                              // +0x00
    float nx, ny, nz;                           // +0x0c
};


// 0x528c20: the triangle a, b, c (moved by m) can touch the cube of the
// half size r around p, and its mean normal faces the direction n.
int ScarTriangle(VECTOR *p, int r, MATRIX *m, SCARVERT *a, SCARVERT *b, SCARVERT *c, short *n)
{
    VECTOR na;
    VECTOR nv;
    VECTOR pa;
    VECTOR pb;
    VECTOR pc;
    D3DVECTOR t;
    VECTOR hi;
    int x0, y0, z0;

    t = a->pos;
    D3DToVec(&pa, &t);
    t = b->pos;
    D3DToVec(&pb, &t);
    t = c->pos;
    D3DToVec(&pc, &t);
    TransformPoint(m, &pa, &pa);
    TransformPoint(m, &pb, &pb);
    TransformPoint(m, &pc, &pc);
    x0 = p->x - r;
    y0 = p->y - r;
    z0 = p->z - r;
    hi.x = p->x + r;
    hi.y = p->y + r;
    hi.z = p->z + r;
    if (pa.x < x0 && pb.x < x0 && pc.x < x0)
        return 0;
    if (pa.x > hi.x && pb.x > hi.x && pc.x > hi.x)
        return 0;
    if (pa.y < y0 && pb.y < y0 && pc.y < y0)
        return 0;
    if (pa.y > hi.y && pb.y > hi.y && pc.y > hi.y)
        return 0;
    if (pa.z < z0 && pb.z < z0 && pc.z < z0)
        return 0;
    if (pa.z > hi.z && pb.z > hi.z && pc.z > hi.z)
        return 0;
    nv.x = -(n[1] << 2);
    nv.y = n[2] << 2;
    nv.z = n[0] << 2;
    na.x = (int)(65536.0f * ((a->nx + b->nx + c->nx) * (1.0f / 3.0f)));
    na.y = (int)(65536.0f * ((a->ny + b->ny + c->ny) * (1.0f / 3.0f)));
    na.z = (int)(65536.0f * ((a->nz + b->nz + c->nz) * (1.0f / 3.0f)));
    return ScarDot(&na, &nv) >= -0x4000;
}

// 0x528e50
void FreeObjectScars(OBJECT *obj)
{
    SCARLIST *list;
    SCARBLOCK *next;
    int i;

    if (obj == g_ScarObject || !obj || !(list = OBJSCARS(obj)))
        return;
    while (list->first) {
        next = list->first->next;
        for (i = 0; i < 8; i++) {
            mem_HeapFree(g_ScorchHeap, list->first->faces[i]);
            mem_HeapFree(g_ScorchHeap, list->first->verts[i]);
        }
        mem_HeapFree(g_ScorchHeap, list->first);
        list->first = next;
    }
    mem_HeapFree(g_ScorchHeap, OBJSCARS(obj));
    OBJSCARS(obj) = 0;
    OBJSCARS2(obj) = 0;
}

// A hit that makes a scar: the place and the size (16.16).
struct SCARHIT {
    int unknown00;
    VECTOR pos;                                 // +0x04
    int size;                                   // +0x10
};

// 0x528f10: the texture coordinates (u at +0x18, v at +0x1c) of the
// vertices a, b and c of a scar: the hit, in the space of the object, on
// the plane of the triangle, along the largest axis of its normal.
// near: 58 bytes short. Retail copies the y and the z of a, of b and then
// of c into locals with integer moves (a: -0x8 and -0x4; b, then c:
// -0x20 and -0x1c) before it subtracts them; it reads the x values from
// the pointers (flds (ecx); flds (edx); fsub st(1); ... fsubrs (esi)).
// Ours subtracts directly from the pointers. Tried: four float locals
// for these copies (VC6 removes them: same code), two D3DXVECTOR3 copies
// (the size is 823 for 824 but the x values are copied too).
void ScarTexCoords(SCARHIT *h, OBJECT *obj, float *a, float *b, float *c)
{
    D3DXMATRIX m;
    D3DXVECTOR3 p;
    D3DXVECTOR3 v;
    float size;
    float e1x, e1y, e1z, e2x, e2y, e2z;
    float nx, ny, nz, k, d;
    float ax, ay, az;

    VecToD3D((D3DVECTOR *)&v, &h->pos);
    FPlaceMatrix(&m, (PLACE *)((char *)obj + 8));
    m = *FMatrixInvert(&m);
    p.x = m._11 * v.x + m._21 * v.y + m._31 * v.z + m._41;
    p.y = m._12 * v.x + m._22 * v.y + m._32 * v.z + m._42;
    p.z = m._13 * v.x + m._23 * v.y + m._33 * v.z + m._43;
    size = h->size * (1.0f / 65536.0f);
    e1x = b[0] - a[0];
    e1y = b[1] - a[1];
    e1z = b[2] - a[2];
    e2x = c[0] - a[0];
    e2y = c[1] - a[1];
    e2z = c[2] - a[2];
    nx = e2z * e1y - e2y * e1z;
    ny = e1z * e2x - e2z * e1x;
    nz = e2y * e1x - e1y * e2x;
    k = 1.0f / (float)sqrt(nx * nx + ny * ny + nz * nz);
    nx = k * nx;
    ny = k * ny;
    nz = k * nz;
    d = nx * (p.x - a[0]) + ny * (p.y - a[1]) + nz * (p.z - a[2]);
    p.x = -(nx * d) + p.x;
    p.y = -(ny * d) + p.y;
    p.z = -(nz * d) + p.z;
    ax = (float)fabs(nx);
    ay = (float)fabs(ny);
    az = (float)fabs(nz);
    if (ax >= ay && ax >= az) {
        a[7] = (p.y - a[1]) / size + 0.5f;
        a[6] = (p.z - a[2]) / size + 0.5f;
        b[7] = (p.y - b[1]) / size + 0.5f;
        b[6] = (p.z - b[2]) / size + 0.5f;
        c[7] = (p.y - c[1]) / size + 0.5f;
        c[6] = (p.z - c[2]) / size + 0.5f;
    } else if (ay >= ax && ay >= az) {
        a[6] = (p.x - a[0]) / size + 0.5f;
        a[7] = (p.z - a[2]) / size + 0.5f;
        b[6] = (p.x - b[0]) / size + 0.5f;
        b[7] = (p.z - b[2]) / size + 0.5f;
        c[6] = (p.x - c[0]) / size + 0.5f;
        c[7] = (p.z - c[2]) / size + 0.5f;
    } else {
        a[6] = (p.x - a[0]) / size + 0.5f;
        a[7] = (p.y - a[1]) / size + 0.5f;
        b[6] = (p.x - b[0]) / size + 0.5f;
        b[7] = (p.y - b[1]) / size + 0.5f;
        c[6] = (p.x - c[0]) / size + 0.5f;
        c[7] = (p.y - c[1]) / size + 0.5f;
    }
}

extern "C" {
void *mem_HeapAlloc(void *heap, int size, int unused1, int unused2, char *name); // 0x563e10 (nlib.h)
void *mem_HeapRealloc(void *heap, void *p, int size, int unused); // 0x563e60 (nlib.h: three parameters)
}

// Frees the scars of the object with the oldest scars (not g_ScarObject).
#define FREE_OLDEST_SCARS()                                                        \
    {                                                                              \
        OBJECT *o_;                                                                \
        OBJECT *old_ = 0;                                                          \
        int i_;                                                                    \
        for (i_ = 0, o_ = g_Objects2; i_ < g_NumObjects2; i_++, o_++) {            \
            if (OBJSCARS(o_) && o_ != g_ScarObject                                 \
                && (!old_ || OBJSCARS2(o_) < OBJSCARS2(old_)))                     \
                old_ = o_;                                                         \
        }                                                                          \
        if (old_)                                                                  \
            FreeObjectScars(old_);                                                 \
    }

// size bytes of the heap of the scars, cleared: when the heap is full,
// the oldest scars are freed, up to four times.
inline void *ScarAlloc(int size, char *name)
{
    void *p;
    int tries = 4;

    if (!g_ScarHeapOk)
        return 0;
    p = mem_HeapAlloc(g_ScorchHeap, size, 4, 0, name);
    while (!p) {
        if (!tries)
            return p;
        FREE_OLDEST_SCARS();
        if (!--tries)
            Unknown5382e0();
        p = mem_HeapAlloc(g_ScorchHeap, size, 4, 0, name);
    }
    memset(p, 0, size);
    return p;
}

// p = old with size bytes. A macro: retail computes the size after the
// test of the heap.
#define SCAR_REALLOC(p, old, size)                                                 \
    {                                                                              \
        int tries_ = 4;                                                            \
        if (!g_ScarHeapOk) {                                                       \
            p = 0;                                                                 \
        } else {                                                                   \
            p = mem_HeapRealloc(g_ScorchHeap, old, size, 4);                       \
            while (!p && tries_) {                                                 \
                FREE_OLDEST_SCARS();                                               \
                if (!--tries_)                                                     \
                    Unknown5382e0();                                               \
                p = mem_HeapRealloc(g_ScorchHeap, old, size, 4);                   \
            }                                                                      \
        }                                                                          \
    }

#define SCAR_ALLOC(p, size, name) p = ScarAlloc(size, name)

// The vertex v of a triangle at the level lod of blk: when out is not set
// yet, a new vertex of the block.
#define SCAR_VERTEX(blk, lod, v, out)                                              \
    if ((out) == 0xffff) {                                                           \
        void *p_ = (blk)->verts[lod];                                              \
        int n_ = (blk)->nverts[lod];                                               \
        if (!p_)                                                                   \
            (blk)->verts[lod] = (SCARVTX *)ScarAlloc((n_ + 1) * (int)sizeof(SCARVTX), "SCAR RVERTS"); \
        else {                                                                     \
            void *q_;                                                              \
            SCAR_REALLOC(q_, p_, (n_ + 1) * (int)sizeof(SCARVTX));                 \
            (blk)->verts[lod] = (SCARVTX *)q_;                                     \
        }                                                                          \
        if ((blk)->verts[lod]) {                                                   \
            (blk)->verts[lod][n_] = v;                                             \
            (out) = n_;                                                            \
            n_++;                                                                  \
            (blk)->nverts[lod] = n_;                                               \
        }                                                                          \
    }

extern "C" void AddScarTriangle(OBJECT *obj, SCARBLOCK *blk, unsigned short *out, int lod, SCARVTX *a, SCARVTX *b,
                                SCARVTX *c);                 // 0x529250

// near: the registers. Retail keeps blk in ebx and lod in edi (here blk
// in edi and lod in ebx), loads blk again after each search of the
// oldest scars, and keeps the count n in the slot of c (here n + 1 in a
// register in some places). Wave 5 made the structure equal to retail's:
// the array is stored in each branch, ScarAlloc is an inline function
// with `tries = 4` before the test of the heap and `return p` in its
// loop, the realloc is a macro (retail computes its size after the test
// of the heap). Tried: the realloc as an inline function, the loop of
// ScarAlloc as `while (!p && tries)` and with `return 0`, the size as
// `n * size + size`, `n_++` for the new count: all change the registers
// and none gives retail's.
// 0x529250: the three vertices of a triangle of a scar of obj at the
// level lod of blk (with their texture coordinates): out gets their
// indices. The indices are unsigned (retail stores and compares 0xffff).
void AddScarTriangle(OBJECT *obj, SCARBLOCK *blk, unsigned short *out, int lod, SCARVTX *a, SCARVTX *b, SCARVTX *c)
{
    SCARVTX va;
    SCARVTX vb;
    SCARVTX vc;
    SCARVTX *v;
    int i;

    va.x = a->x;
    va.y = a->y;
    va.z = a->z;
    vb.x = b->x;
    vb.y = b->y;
    vb.z = b->z;
    vc.x = c->x;
    vc.y = c->y;
    vc.z = c->z;
    ScarTexCoords((SCARHIT *)blk, obj, (float *)&va, (float *)&vb, (float *)&vc);
    out[0] = out[1] = out[2] = 0xffff;
    v = blk->verts[lod];
    if (v) {
        for (i = 0; i < blk->nverts[lod]; i++, v++) {
            if ((float)fabs(v->x - va.x) <= 0.1f && (float)fabs(v->y - va.y) <= 0.1f
                && (float)fabs(v->z - va.z) <= 0.1f && (float)fabs(v->u - va.u) <= 0.1f
                && (float)fabs(v->v - va.v) <= 0.1f)
                out[0] = i;
            if ((float)fabs(v->x - vb.x) <= 0.1f && (float)fabs(v->y - vb.y) <= 0.1f
                && (float)fabs(v->z - vb.z) <= 0.1f && (float)fabs(v->u - vb.u) <= 0.1f
                && (float)fabs(v->v - vb.v) <= 0.1f)
                out[1] = i;
            if ((float)fabs(v->x - vc.x) <= 0.1f && (float)fabs(v->y - vc.y) <= 0.1f
                && (float)fabs(v->z - vc.z) <= 0.1f && (float)fabs(v->u - vc.u) <= 0.1f
                && (float)fabs(v->v - vc.v) <= 0.1f)
                out[2] = i;
        }
    }
    SCAR_VERTEX(blk, lod, va, out[0]);
    SCAR_VERTEX(blk, lod, vb, out[1]);
    SCAR_VERTEX(blk, lod, vc, out[2]);
}

// A face of a scar: three vertices of its block.
#ifdef DFSRC_MODERN
// A failure frees the scars that BreakGlass made: g_ScarObject (which
// FreeObjectScars skips) is cleared first (RETAIL_BUGS.md).
#define SCAR_FREE(obj) { g_ScarObject = 0; FreeObjectScars(obj); }
#else
#define SCAR_FREE(obj) FreeObjectScars(obj)
#endif
#define SCAR_FAIL(obj)                                                             \
    {                                                                              \
        SCAR_FREE(obj);                                                            \
        return 0;                                                                  \
    }

#define SCAR_FACE(f, blk, lod, fail)                                               \
    {                                                                              \
        void *p_ = (blk)->faces[lod];                                              \
        int n_ = (blk)->nfaces[lod];                                               \
        if (!p_)                                                                   \
            p_ = ScarAlloc(6, "SCAR RFACES");                                      \
        else {                                                                     \
            void *q_;                                                              \
            SCAR_REALLOC(q_, p_, (n_ + 1) * 6);                                    \
            p_ = q_;                                                               \
        }                                                                          \
        (blk)->faces[lod] = (short *)p_;                                  \
        if (!p_)                                                                   \
            fail                                                                   \
        f = (unsigned short *)p_ + n_ * 3;                                         \
        (blk)->nfaces[lod]++;                                                      \
        if (!f)                                                                    \
            fail                                                                   \
    }

// A list of the triangles of a GPM model (0x28 bytes, then the indices).
struct GPMTRIS {
    char **desc;                                // +0x00, +0x3c of *desc: its kind
    char unknown04[0x08 - 0x04];
    unsigned short count;                       // +0x08
    short unknown0a;
    int strip;                                  // +0x0c, 1: a strip, 0: a list
    int base;                                   // +0x10, the first vertex
    char unknown14[0x28 - 0x14];
    unsigned short idx[1];                      // +0x28
};

// Makes the list of the scars of obj when it has none. Returns 0 when
// the heap is full.
inline int ScarListOf(OBJECT *obj)
{
    void *p;

    if (!OBJSCARS(obj)) {
        p = ScarAlloc(8, "SCAR RNDR INFO");
        OBJSCARS(obj) = (SCARLIST *)p;
        if (!p)
            return 0;
        ((SCARLIST *)p)->count = 0;
        ((SCARLIST *)p)->first = 0;
    }
    return 1;
}

// near: the registers; the calls and the exits are in retail's order.
// Retail keeps obj in memory: edx up to the model, a new load for each
// later use (here ebx from the start), z in edi up to the search of the
// blocks, and the model in ebx. Retail's frame is 0x6c bytes (here
// 0x78). Retail's exits: two blocks for the failures in the loops (the
// first for a face that is not made in the list loop and for an index
// that is not made in the strip loop; the second for a face in the strip
// loop), then `return 1`, then the failure of the first part, which the
// index test of the list loop also uses. Here the failures in the loops
// are all after `return 1` (other registers for obj, thus other
// merges). Wave 5 made the structure equal to retail's: the triangles
// through the index (retail's pointer is at idx[t + 2]), the failures
// of the first part as nested ifs with one failure at the end, the
// inline functions ScarAlloc, ScarListOf and ObjectModel, the face
// stored before its test, unsigned indices. Tried: a label `fail` with
// `goto` for all failures or for the first three (VC6 puts the block at
// the first goto, or before `return 1`), the forms of ScarAlloc and of
// the realloc that the note of AddScarTriangle lists.
// 0x529a00: the block of the scars of the hit at (x, y, z) on obj: the
// triangles of each level of detail of its model near the hit, with the
// texture of the kind kind. rnd: the size of the kind, else 0x8000.
// Returns 0 when it cannot be made. Retail bug: on a failure
// g_ScarObject is still obj, thus FreeObjectScars does not free them.
// The nearcheck FIELD finding is the pointer to the three indices
// of a triangle at another base (the same +0x28, +0x2a, +0x2c).
int BreakGlass(OBJECT *obj, DFINT hit, int x, int y, int z, int kind, int rnd)
{
    MATRIX m;
    GPMRECLIST *rl;
    int g;
    int k;
    MESHVERT *nv;
    SCARVTX *vc;
    SCARVTX *vb;
    int n;
    int flip;
    GPMTRIS *rec;
    SCARVTX *va;
    MODEL *model;
    SCARLIST *list;
    SCARBLOCK *blk;
    MESH *mesh;
    MESHPART *mp;
    char *f;
    int idx, face;
    int lod;
    int t;
    unsigned short *fc;
    void *p;
    char *o;
    SCARVTX *verts;

    if (!obj || !hit)
        return 0;
    if (obj < g_Objects2 || obj >= &g_Objects2[g_NumObjects2])
        return 0;
    if (z <= g_Sky.water)
        return 0;
    model = ObjectModel(obj);
    if (!model)
        return 0;
    mesh = model->mesh;
    if (!mesh || !model->set || (*(int *)((char *)model->set + 0x50) & 1) || !model->matrix)
        return 0;
    {
        MATRIX *pm = model->matrix(mesh, obj, 0);

        idx = *(int *)((char *)hit + 0x7c);
        if (idx < 0 || idx >= model->mesh->numparts)
            return 0;
        pm += idx;
        if (!pm)
            return 0;
    }
    mp = &model->mesh->parts[idx];
    if (!mp)
        return 0;
    face = *(int *)((char *)hit + 0x80);
    if (face < 0 || face >= mp->numfaces)
        return 0;
    f = (char *)&mp->faces[face];
    if (!f)
        return 0;
    if (*(int *)(f + 0x24) & 0x400)
        return 0;
    nv = &(*(MESHVERT **)((char *)mp + 0x18))[*(short *)(f + 6)];
    if (obj->unknown12c)
        PlaceMatrixEx(&m, &obj->place, obj->unknown12c);
    else if (obj->def && obj->def->unknown184)
        PlaceMatrixEx(&m, &obj->place, obj->def->unknown184);
    else
        PlaceMatrix(&m, &obj->place);
    GlassTex((unsigned char)kind);
    list = OBJSCARS(obj);
    if (list) {
        for (blk = list->first; blk; blk = blk->next) {
            if (blk->pos.x == x && blk->pos.y == y && blk->pos.z == z)
                return 0;
        }
    }
    g_ScarObject = obj;
    OBJSCARS2(obj) = g_Frame;
    if (ScarListOf(obj)) {
    list = OBJSCARS(obj);
    SCAR_ALLOC(p, 0xa0, "SCAR RDATA");
    blk = (SCARBLOCK *)p;
    if (blk) {
    blk->next = list->first;
    list->first = blk;
    list->count++;
    blk->tex = GlassTex((unsigned char)kind);
    if (blk->tex) {
    blk->nlods = *(int *)((char *)model + 0x1c);
    blk->pos.x = x;
    blk->pos.y = y;
    blk->pos.z = z;
    blk->size = GlassSize((unsigned char)kind);
    for (lod = 0; lod < *(int *)((char *)model + 0x1c); lod++) {
        o = ((char **)((char *)model + 0x90))[lod];
        for (g = 0; g < *(int *)(o + 0x10); g++) {
            rl = *(GPMRECLIST **)(*(char **)(o + 0x14) + g * 0x48);
            rec = (GPMTRIS *)rl->a;
            for (k = 0; k < rl->numa; k++, rec = (GPMTRIS *)((char *)rec + 0x28 + rec->count * 2)) {
                if ((unsigned char)(*rec->desc)[0x3c] > 1)
                    continue;
                verts = *(SCARVTX **)((char *)model + 0x8c);
                if (!rec->strip) {
                    for (t = 0; t < rec->count; t += 3) {
                        va = &verts[rec->idx[t] + rec->base];
                        vb = &verts[rec->idx[t + 1] + rec->base];
                        vc = &verts[rec->idx[t + 2] + rec->base];
                        if (va == vb || va == vc || vb == vc)
                            continue;
                        if (!ScarTriangle(&blk->pos, rnd ? blk->size : 0x8000, &m, (SCARVERT *)va, (SCARVERT *)vb,
                                          (SCARVERT *)vc, &nv->x))
                            continue;
                        SCAR_FACE(fc, blk, lod, SCAR_FAIL(obj));
                        AddScarTriangle(obj, blk, fc, lod, va, vb, vc);
                        if (fc[0] == 0xffff || fc[1] == 0xffff || fc[2] == 0xffff) {
                            SCAR_FREE(obj);
                            return 0;
                        }
                    }
                } else if (rec->strip == 1) {
                    flip = 0;
                    for (t = 0; t < rec->count - 2; t++) {
                        va = &verts[rec->idx[t] + rec->base];
                        vb = &verts[rec->idx[t + 1] + rec->base];
                        vc = &verts[rec->idx[t + 2] + rec->base];
                        if (flip) {
                            SCARVTX *s = va;

                            va = vc;
                            vc = s;
                        }
                        if (va != vb && va != vc && vb != vc
                            && ScarTriangle(&blk->pos, blk->size, &m, (SCARVERT *)va, (SCARVERT *)vb,
                                            (SCARVERT *)vc, &nv->x)) {
                            SCAR_FACE(fc, blk, lod, SCAR_FAIL(obj));
                            AddScarTriangle(obj, blk, fc, lod, va, vb, vc);
                            if (fc[0] == 0xffff || fc[1] == 0xffff || fc[2] == 0xffff) {
                                SCAR_FREE(obj);
                                return 0;
                            }
                        }
                        flip = !flip;
                    }
                }
            }
        }
    }
    g_ScarObject = 0;
    return 1;
    }
    }
    }
    SCAR_FREE(obj);
    return 0;
}

// 0x52a510: draws the glass scars of the object at the level of detail
// lod. The blocks of one material go into the buffers together; a block
// that does not fit is drawn in the next pass.
// near: the registers and the stack slots of the locals.
void DrawObjectScars(OBJECT *obj, int lod)
{
    int full;
    int count;
    int nv;
    int done;
    int ni;
    unsigned icount;
    unsigned vcount;
    GMaterial *mat;
    SCARVTX *vdata;
    unsigned k;
    int vfull;
    int tri;
    unsigned base;
    unsigned vstart;
    int more;
    IDirect3DDevice8 *dev;
    unsigned istart;
    SCARLIST *list;
    SCARBLOCK *blk;
    short *idata;
    short *src;
    D3DXMATRIX m;

    dev = Ghw_GetDevice();
    full = 0;
    done = 0;
    if (!OBJSCARS(obj))
        return;
    if (!(obj->flags & 0xc)) {
        SetObjectLight();
        Ghw_SetBlendMode(0);
        FPlaceMatrix(&m, &obj->place);
        dev->SetTransform(D3DTS_WORLD, &m);
        dev->SetVertexShader(0x212);
        dev->SetStreamSource(0, g_GlassVB.m_pVB, 0x28);
        dev->SetIndices(g_GlassIB.m_pIB, 0);
        list = OBJSCARS(obj);
        count = list->count;
        mat = 0;
        for (blk = list->first; blk; blk = blk->next)
            blk->flags = 0;
        if (count <= 0)
            return;
        do {
            more = 0;
            vfull = 0;
            nv = 0;
            ni = 0;
            if (g_GlassVB.LockAll(&vcount, &vstart, (void **)&vdata)) {
                g_GlassVB.Unlock();
                return;
            }
            if (g_GlassIB.LockAll(&icount, &istart, (void **)&idata)) {
                g_GlassVB.Unlock();
                return;
            }
            base = vstart;
            if (!full)
                blk = list->first;
            while (blk) {
                if (!full) {
                    if (!blk->nfaces[lod]) {
                        count--;
                        blk = blk->next;
                        continue;
                    }
                    if (blk->flags & 1) {
                        blk = blk->next;
                        continue;
                    }
                    if (blk->tex->mat != mat) {
                        if (mat) {
                            blk = blk->next;
                            continue;
                        }
                        mat = blk->tex->mat;
                    }
                }
                if (vcount < (unsigned)blk->nverts[lod]) {
                    full = 1;
                    vfull = 1;
                    break;
                }
                vfull = 0;
                k = (blk->nfaces[lod] - done) * 3;
                if (icount < k) {
                    full = 1;
                    k = icount;
                    more = 1;
                } else {
                    full = 0;
                }
                tri = (int)k / 3;
                src = blk->faces[lod] + done * 3;
                memcpy(vdata, blk->verts[lod], blk->nverts[lod] * sizeof(SCARVTX));
                for (int i = 0; i < tri; i++) {
                    *idata++ = src[0] + (short)base;
                    *idata++ = src[1] + (short)base;
                    *idata++ = src[2] + (short)base;
                    src += 3;
                    done++;
                }
                base += blk->nverts[lod];
                vdata += blk->nverts[lod];
                nv += blk->nverts[lod];
                vcount -= blk->nverts[lod];
                ni += k;
                icount -= k;
                if (full)
                    break;
                count--;
                blk->flags |= 1;
                done = 0;
                blk = blk->next;
            }
            if (more || vfull) {
                g_GlassIB.Unlock(ni + icount);
                g_GlassVB.Unlock(vcount + nv);
            } else {
                g_GlassIB.Unlock(ni);
                g_GlassVB.Unlock(nv);
            }
            if (nv) {
                Ghw_SelectMaterial(mat, 0x100000);
                dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, vstart, nv, istart, (unsigned)ni / 3);
            } else if (vfull) {
                blk->flags |= 1;
                count--;
                blk = blk->next;
            }
            if (!full)
                mat = 0;
        } while (count > 0);
    } else {
        FreeObjectScars(obj);
    }
}
