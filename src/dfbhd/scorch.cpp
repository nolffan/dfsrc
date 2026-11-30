// scorch.cpp -- the scorch marks and the scars of the bullets and the
// broken glass on the walls of the world: their textures (scorch1.tga,
// the glass), their memory ("SCAR MEM BASE"), their vertex and index
// buffers.
// Reconstructed for dfsrc from dfbhd.exe (0x526f80..0x52a8d0).

#include <math.h>
#include <string.h>
#include <d3dx8math.h>
#include "render.h"
#include "render1.h"

extern "C" {
// nlib.h (P12) gives mem_InitHeap three parameters; the game gives four.
int mem_InitHeap(void *heap, int base, int size, char *name); // 0x563de0
void mem_FreeHeap(void *heap);                               // 0x563e00
void *mem_HeapFree(void *heap, void *p);                     // 0x563e50
extern char g_NoText[];                                      // 0x71e014
}

// A texture of the scorch marks (0x1c bytes).
struct SCORCHTEX {
    char name[0x10];                            // +0x00
    GTexture *tex;                              // +0x10
    GMaterial *mat;                             // +0x14
    int flags;                                  // +0x18
};

// A scar on an object (0x40 bytes, 0x400 at 0xdf4820).
struct SCAR {
    char unknown00[0x38];
    OBJECT *obj;                                // +0x38
    char unknown3c[0x40 - 0x3c];
};

// The scars of an object (OBJECT+0x28c): blocks of eight.
struct SCARBLOCK {
    char unknown00[0x58];
    void *verts[8];                             // +0x58
    void *faces[8];                             // +0x78
    char unknown98[0x9c - 0x98];
    SCARBLOCK *next;                            // +0x9c
};

struct SCARLIST {
    int unknown00;
    SCARBLOCK *first;                           // +0x04
};

#define OBJSCARS(obj) (*(SCARLIST **)((char *)(obj) + 0x28c))
#define OBJSCARS2(obj) (*(int *)((char *)(obj) + 0x290))

D3DXMATRIX g_ScorchMatrix;                                   // (an empty constructor, 0x526f80)
GVertexBuffer g_ScorchVB;                                    // 0xdf4800
GIndexBuffer g_ScorchIB;                                     // 0xdf47e8
GVertexBuffer g_GlassVB;                                     // 0xdf47c8
GIndexBuffer g_GlassIB;                                      // 0xdf4730
char g_ScorchHeap[0x18];                                     // 0xdf4748
SCAR g_Scars[0x400];                                         // 0xdf4820
OBJECT *g_ScarObject;                                        // 0xdf4728
int g_ScarMemFailed;                                         // 0xe04820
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

// 0x527050
void InitScorch(void)
{
    memset(g_Scars, 0, sizeof(g_Scars));
    g_ScarList = g_Scars;
    mem_FreeHeap(g_ScorchHeap);
    g_ScarMemFailed = 0;
    g_ScarMemFailed = !mem_InitHeap(g_ScorchHeap, 0xbad00000, 0x100000, "SCAR MEM BASE");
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
    g_ScarMemFailed = 0;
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

// 0x5283d0: a hit on the object makes a crack in its glass or a scar.
void ImpactMark(OBJECT *obj, int part, int x, int y, int z, int kind)
{
    if (kind && obj && part && !(obj->def->flags & 0x10000000) && !(obj->flags & 2) && obj->def) {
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
            mem_HeapFree(g_ScorchHeap, list->first->verts[i]);
            mem_HeapFree(g_ScorchHeap, list->first->faces[i]);
        }
        mem_HeapFree(g_ScorchHeap, list->first);
        list->first = next;
    }
    mem_HeapFree(g_ScorchHeap, OBJSCARS(obj));
    OBJSCARS(obj) = 0;
    OBJSCARS2(obj) = 0;
}
