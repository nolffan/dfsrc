// scorch.cpp -- the scorch marks and the scars of the bullets and the
// broken glass on the walls of the world: their textures (scorch1.tga,
// the glass), their memory ("SCAR MEM BASE"), their vertex and index
// buffers.
// Reconstructed for dfsrc from dfbhd.exe (0x526f80..0x52a8d0).

#include <math.h>
#include <stdlib.h>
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
    char unknown00[0x24];
    VECTOR pos;                                 // +0x24
    int radius;                                 // +0x30
    int used;                                   // +0x34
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
    char unknown04[0x18 - 0x04];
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
char g_ScorchHeap[0x18];                                     // 0xdf4748
SCAR g_Scars[0x400];                                         // 0xdf4820
OBJECT *g_ScarObject;                                        // 0xdf4728
int g_ScarMemFailed;                                         // 0xe04820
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

// 0x5284c0: the list of the scars that can be seen: near the camera, on
// an object that is drawn (or that holds a drawn object), and in the view.
// near: we keep r + range in a slot over the loop of the held objects;
// retail adds it again after the loop (one slot fewer).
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
        if (!s->used || !s->obj)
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

#pragma warning(disable: 4035)
// The dot product (16.16) of a and b with a 64-bit sum.
inline int ScarDot(VECTOR *a, VECTOR *b)
{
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
}
#pragma warning(default: 4035)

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

// 0x528f10 (near: the order of the float terms): the texture coordinates
// (u at +0x18, v at +0x1c) of the vertices a, b and c of a scar: the hit,
// in the space of the object, on the plane of the triangle, along the
// largest axis of its normal.
void ScarTexCoords(SCARHIT *h, OBJECT *obj, float *a, float *b, float *c)
{
    D3DXMATRIX m;
    D3DXVECTOR3 p;
    D3DXVECTOR3 v;
    float size;
    float e1x, e1y, e1z, e2x, e2y, e2z;
    float nx, ny, nz, k, d;
    float ax, ay;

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
    if (ax >= ay && ax >= (float)fabs(nz)) {
        a[7] = (p.y - a[1]) / size + 0.5f;
        a[6] = (p.z - a[2]) / size + 0.5f;
        b[7] = (p.y - b[1]) / size + 0.5f;
        b[6] = (p.z - b[2]) / size + 0.5f;
        c[7] = (p.y - c[1]) / size + 0.5f;
        c[6] = (p.z - c[2]) / size + 0.5f;
    } else if (ay >= ax && ay >= (float)fabs(nz)) {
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
