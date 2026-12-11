// gpm.cpp -- the models of the GPM format (.3DI) of the mission editor:
// an earlier version of the game's gpm.cpp (src/dfbhd/gpm.cpp). It has
// the lists of the models, the load of the models, the vertex shaders of
// the models and the user points.
// Reconstructed for dfsrc from dfbhdmed.exe (0x4400d0..0x443bc7).

#pragma warning(disable: 4786)
#include <math.h>
#include <string.h>
#include <deque>
#include "../dfbhd/glib.h"

extern "C" {
void fmem_Free(void *p);                                     // 0x48f5f0
void *fmem_AllocAlign(int size, int align, int a, char *name, int tag); // 0x48f5c0
int file_ReadEx(void *buf, int size);                        // 0x48ff20
}

// The kinds of the models of the lists (no other code of the editor uses
// the lists).
class CSegmented1;
class CSegmented2;
class CSegTangent;
class CSkinned;

// The lists of the models of each kind: the models whose vertex buffer is
// in system memory and those in video memory. As in the game, the
// definitions are explicit specializations of a template's static
// members: each has its own constructor and a guarded destructor
// (0x4400e0..0x440bdf).
template <class T> class CModelList {
public:
    static std::deque<T *> s_Sys;
    static std::deque<T *> s_Vid;
};

std::deque<CSegmented1 *> CModelList<CSegmented1>::s_Sys;       // 0x5c0a80
std::deque<CSegmented2 *> CModelList<CSegmented2>::s_Sys;       // 0x5c0ab0
std::deque<CSegTangent *> CModelList<CSegTangent>::s_Sys;       // 0x5686f8
std::deque<CSkinned *> CModelList<CSkinned>::s_Sys;             // 0x568760
std::deque<CSegmented1 *> CModelList<CSegmented1>::s_Vid;       // 0x5c0c20
std::deque<CSegmented2 *> CModelList<CSegmented2>::s_Vid;       // 0x568730
std::deque<CSegTangent *> CModelList<CSegTangent>::s_Vid;       // 0x5686c0
std::deque<CSkinned *> CModelList<CSkinned>::s_Vid;             // 0x5c0ae8

// The vertex and index buffers of the models in video memory.
template <class T> class CModelBuffers {
public:
    static GVertexBuffer s_VB;
    static GIndexBuffer s_IB;
};

class CModel;
GVertexBuffer CModelBuffers<CModel>::s_VB;                   // 0x568950
GIndexBuffer CModelBuffers<CModel>::s_IB;                    // 0x568818

// The geometry of a GPM model (0x80 bytes).
struct GPMPART {
    char unknown00[0x04];
    int num04;                                  // +0x04
    char *list08;                               // +0x08, 8 bytes each (in GPMMESH's list34)
    int num0c;                                  // +0x0c
    char *list10;                               // +0x10, 0x2c bytes each (list44)
    int num14;                                  // +0x14
    char *list18;                               // +0x18, 8 bytes each (list3c)
    int numvolumes;                             // +0x1c
    struct GPMVOLUME *volumes;                  // +0x20 (vols)
    char unknown24[0x80 - 0x24];
};

// A volume of a part (0x60 bytes): +0x00 is the kind (4: ladder).
struct GPMVOLUME {
    int kind;                                   // +0x00
    char unknown04[0x48 - 0x04];
    int num48;                                  // +0x48
    char *list4c;                               // +0x4c, 0x10 bytes each (list5c)
    char unknown50[0x60 - 0x50];
};

// The mesh of a model (0x88 bytes in the file); the lists are in data.
struct GPMMESH {
    char unknown00[0x04];
    int size;                                   // +0x04, of data
    void *data;                                 // +0x08 (fmem)
    char unknown0c[0x30 - 0x0c];
    int num30;                                  // +0x30
    char *list34;                               // +0x34
    int num38;                                  // +0x38
    char *list3c;                               // +0x3c
    int num40;                                  // +0x40
    char *list44;                               // +0x44
    int numparts;                               // +0x48
    GPMPART *parts;                             // +0x4c
    int num50;                                  // +0x50
    char *list54;                               // +0x54, 0x0c bytes each
    int num58;                                  // +0x58
    char *list5c;                               // +0x5c
    int bounds;                                 // +0x60, the number of the volumes
    GPMVOLUME *vols;                            // +0x64
    char unknown68[0x88 - 0x68];
};

// A surface of an object of a model (0xe8 bytes).
struct GPMSURF {
    char unknown00[0x80];
    char *texinfo;                              // +0x80
    char unknown84[0xe8 - 0x84];
};

// An object (a level of detail) of a model (0x88 bytes in the file).
struct GPMOBJ {
    int size;                                   // +0x00, of data
    void *data;                                 // +0x04 (fmem)
    int numdescs;                               // +0x08
    char *descs;                                // +0x0c, 0x98 bytes each
    int numgroups;                              // +0x10
    char *groups;                               // +0x14, 0x48 bytes each
    char unknown18[0x50 - 0x18];
    int flags;                                  // +0x50, 1: the records are in reclist
    struct GPMRECLIST **reclist;                // +0x54
    char unknown58[0x60 - 0x58];
    int numrecs;                                // +0x60
    char *recs;                                 // +0x64
    int numsurf;                                // +0x68
    GPMSURF *surf;                              // +0x6c
    char unknown70[0x88 - 0x70];
};

// A user point of a model (0x30 bytes): its name at +0x20.
struct USERPOINT {
    char unknown00[0x20];
    char name[0x10];                            // +0x20
};

// A material of the models (0x54 bytes, 0x1000 at 0x56ca80).
struct GPMMATERIAL {
    char unknown00[0x54];
};

// A model of the GPM format (0x170 bytes; "GPM CModel"). The models are
// in a list (g_ModelList). The fields to +0x104 are those of the game's
// CModel; the fields after them are 4 bytes lower than in the game.
class CModel {
public:
    CModel *next;                               // +0x00
    char unknown04[0x20 - 0x04];
    int numobjs;                                // +0x20
    char unknown24[0x88 - 0x24];
    GPMMESH *mesh;                              // +0x88
    int numverts;                               // +0x8c
    char *verts;                                // +0x90 (fmem)
    GPMOBJ *objs[7];                            // +0x94
    int numpoints;                              // +0xb0
    USERPOINT *points;                          // +0xb4
    void *bufb8;                                // +0xb8 (delete)
    void *bufbc;                                // +0xbc (fmem)
    int unknownc0;
    void *bufc4;                                // +0xc4 (fmem)
    int unknownc8;
    void *bufcc;                                // +0xcc (fmem)
    void *bufd0;                                // +0xd0 (fmem)
    int numocc;                                 // +0xd4, the number of the occluders
    char unknownd8[0xf0 - 0xd8];
    void *buff0;                                // +0xf0 (delete), 0x3c bytes each
    int unknownf4;                              // +0xf4, the number of buff0
    int unknownf8;                              // +0xf8
    int unknownfc;                              // +0xfc
    int unknown100;
    int numindices;                             // +0x104
    char name[0x128 - 0x108];                   // +0x108
    unsigned int flagsor;                       // +0x128
    unsigned int flagsand;                      // +0x12c
    char anim[0x170 - 0x130];                   // +0x130
    CModel(char *file);
    ~CModel();                                                  // 0x440c60
    int Load(char *file);                                       // 0x440dc0, 0: loaded
    GPMMESH *ReadMesh();                                        // 0x4419b0
    struct GPMOCC *ReadOccluders();                             // 0x441b50
    GPMOBJ *ReadObject();                                       // 0x441d80
};

CModel *g_ModelList;                                         // 0x568a6c
int g_LoadFlags;                                             // 0x568a70
int g_LoadMask = -1;                                         // 0x4aea3c
int g_ModelDetail = 1;                                       // 0x4aea40
int g_NoShadowMask;                                          // 0x568948
int g_MapHeader;                                             // 0x5c0c74
int g_VBSize;                                                // 0x5c0c78
int g_IBSize;                                                // 0x5c0c7c
int g_NumVB;                                                 // 0x5c0c54
int g_5c0c60;                                                // 0x5c0c60
int g_NumMaterials;                                          // 0x5c0c6c
int g_ModelCount;                                            // 0x5c0ae0
GHWCAPS g_ModelCaps;                                         // 0x568790
int g_ShaderOff[3];                                          // 0x5687d8
GPMMATERIAL g_Materials[0x1000];                             // 0x56ca80

// Ghw_GetDeviceCaps (glib.h): 0x482550 in the editor.

// The functions of the file that the C files of the editor call have C
// linkage (as in the game).
extern "C" {
void InitVertexShaders(void);                                // 0x442670
void InitPixelShaders(void);                                 // 0x442380
void ResetGpmModels(int flags);                              // 0x443910
void SetModelDetail(int detail);                             // 0x4439a0
CModel *LoadGpmModel(char *name, int *loaded);               // 0x4439b0
USERPOINT *FindUserPoint(CModel *model, char *name);         // 0x443b70
}

// 0x440c60: frees the data of the model and takes it out of the list.
CModel::~CModel()
{
    int i;
    CModel *m;
    GPMMESH *msh;
    GPMOBJ *o;

    msh = mesh;
    if (msh) {
        if (msh->data)
            fmem_Free(msh->data);
        delete msh;
    }
    for (i = 0; i < numobjs; i++) {
        o = objs[i];
        if (o) {
            if (o->data)
                fmem_Free(o->data);
            delete o;
        }
    }
    if (bufb8)
        delete bufb8;
    if (buff0)
        delete buff0;
    bufb8 = 0;
    buff0 = 0;
    if (verts)
        fmem_Free(verts);
    if (bufcc)
        fmem_Free(bufcc);
    if (bufc4)
        fmem_Free(bufc4);
    if (bufd0)
        fmem_Free(bufd0);
    if (bufbc)
        fmem_Free(bufbc);
    verts = 0;
    bufcc = 0;
    bufc4 = 0;
    bufd0 = 0;
    bufbc = 0;
    if (g_ModelList == this)
        g_ModelList = next;
    else {
        for (m = g_ModelList; m; m = m->next) {
            if (m->next == this)
                m->next = next;
        }
    }
    g_ModelCount--;
}

// 0x4419b0: reads the mesh of the model from the open file: its header,
// then its data; sets the lists in the data. (The game's version also
// adds the bytes of the data and finds the bounds of each part.)
GPMMESH *CModel::ReadMesh()
{
    GPMMESH *m;
    int i, n;
    char *q;

    m = (GPMMESH *)operator new(0x88);
    file_ReadEx(m, 0x88);
    m->data = fmem_AllocAlign(m->size, 16, 0, "GPM CModel", 0xaaaa);
    if (!m->data)
        return 0;
    file_ReadEx(m->data, m->size);
    q = (char *)m->data;
    m->list34 = q;
    q += m->num30 * 8;
    m->list3c = q;
    q += m->num38 * 8;
    m->list44 = q;
    q += m->num40 * 0x2c;
    m->parts = (GPMPART *)q;
    q += m->numparts * 0x80;
    m->list54 = q;
    q += m->num50 * 0xc;
    m->list5c = q;
    q += m->num58 * 0x10;
    m->vols = (GPMVOLUME *)q;
    n = 0;
    for (i = 0; i < m->numparts; i++) {
        m->parts[i].list08 = m->list34 + n * 8;
        n += m->parts[i].num04;
    }
    n = 0;
    for (i = 0; i < m->numparts; i++) {
        m->parts[i].list10 = m->list44 + n * 0x2c;
        n += m->parts[i].num0c;
    }
    n = 0;
    for (i = 0; i < m->numparts; i++) {
        m->parts[i].list18 = m->list3c + n * 8;
        n += m->parts[i].num14;
    }
    n = 0;
    for (i = 0; i < m->numparts; i++) {
        m->parts[i].volumes = &m->vols[n];
        n += m->parts[i].numvolumes;
    }
    n = 0;
    for (i = 0; i < m->bounds; i++) {
        m->vols[i].list4c = m->list5c + n * 0x10;
        n += m->vols[i].num48;
    }
    return m;
}

// An occluder of a model (0x3c bytes; CModel+0xd4 of them after the
// mesh in the file): its centre, its radius and its points.
struct GPMOCC {
    int unknown00;
    float cx, cy, cz;                           // +0x04
    float radius;                               // +0x10
    int numpoints;                              // +0x14
    float *points;                              // +0x18, 3 floats each
    int num1c;                                  // +0x1c
    char *list20;                               // +0x20, 0x10 bytes each
    int num24;                                  // +0x24
    char *list28;                               // +0x28, 0x0c bytes each
    char unknown2c[0x3c - 0x2c];
};

// 0x441b50: reads the occluders of the model from the open file (their
// records, then their lists) and finds the centre and the radius of each.
// near: retail loads o->numpoints again for the second loop (count in
// esi); ours keeps it in edx from the first loop (as the game's copy).
// Retail bug: the copy of the records is not freed when the allocation
// fails.
GPMOCC *CModel::ReadOccluders()
{
    GPMOCC *tmp;
    GPMOCC *occ;
    GPMOCC *o;
    int total;
    int i, j, n;
    char *p;
    float *v;
    float sx, sy, sz;
    float r;
    float inv;
    float dx, dy, dz;
    float d;

    tmp = (GPMOCC *)operator new(numocc * sizeof(GPMOCC));
    total = numocc * sizeof(GPMOCC);
    n = total;
    file_ReadEx(tmp, total);
    for (i = 0, o = tmp; i < numocc; i++, o++)
        total += o->num1c * 16 + (o->numpoints + o->num24) * 12;
    occ = (GPMOCC *)fmem_AllocAlign(total, 16, 0, "GPM OccData", 0xaaaa);
    if (!occ)
        return 0;
    memcpy(occ, tmp, n);
    p = (char *)occ + n;
    file_ReadEx(p, total - n);
    operator delete(tmp);
    for (i = 0, o = occ; i < numocc; i++, o++) {
        o->points = (float *)p;
        o->list20 = p + o->numpoints * 12;
        o->list28 = o->list20 + o->num1c * 16;
        p = o->list28 + o->num24 * 12;
    }
    for (i = 0, o = occ; i < numocc; i++, o++) {
        sx = 0;
        sy = 0;
        sz = 0;
        r = 0;
        n = 0;
        if (o->numpoints > 0) {
            v = o->points;
            n = o->numpoints;
            for (j = 0; j < o->numpoints; j++, v += 3) {
                sx += v[0];
                sy += v[1];
                sz += v[2];
            }
        }
        inv = 1.0f / n;
        sx = inv * sx;
        sy = inv * sy;
        sz = inv * sz;
        if (o->numpoints > 0) {
            v = o->points;
            for (j = 0; j < o->numpoints; j++, v += 3) {
                dx = v[0] - sx;
                dy = v[1] - sy;
                dz = v[2] - sz;
                d = (float)sqrt(dz * dz + dy * dy + dx * dx);
                if (d > r)
                    r = d;
            }
        }
        o->cx = sx;
        o->cy = sy;
        o->cz = sz;
        o->radius = r;
    }
    return occ;
}

#define I32(p, off) (*(int *)((char *)(p) + (off)))
#define U16(p, off) (*(unsigned short *)((char *)(p) + (off)))
#define U8(p, off) (*(unsigned char *)((char *)(p) + (off)))
#define PTR(p, off) (*(char **)((char *)(p) + (off)))

// 0x441d80: reads an object (a level of detail) of the model from the open
// file: its header and its data; sets the lists in the data, the surfaces
// of the records and the counts of the indices.
// near: the registers; retail loads the whole int of the record at +0x18
// and +0x1c before it stores its low byte (ours loads the byte).
GPMOBJ *CModel::ReadObject()
{
    GPMOBJ *o;
    char *q;
    char *r;
    char *rl;
    char *ent;
    char *ents;
    char *g;
    char *d;
    char *t;
    int i, j, k;
    int idx;

    o = (GPMOBJ *)operator new(0x88);
    file_ReadEx(o, 0x88);
    o->data = fmem_AllocAlign(I32(o, 0), 16, 0, "GPM RModel", 0xaaaa);
    if (!o->data)
        return 0;
    file_ReadEx(o->data, I32(o, 0));
    q = (char *)o->data;
    PTR(o, 0x1c) = q;
    q += I32(o, 0x18) * 12;
    o->groups = q;
    if (o->flags & 1) {
        if (unknownfc == 3) {
            rl = q + o->numgroups * 0x48;
            o->reclist = (GPMRECLIST **)rl;
            ents = rl + 0x1c;
            r = ents + I32(rl, 4) * 0x20;
            PTR(rl, 0) = ents;
            for (i = 0, ent = ents; i < I32(rl, 4); i++, ent += 0x20) {
                PTR(ent, 0) = r;
                for (k = I32(ent, 4); k > 0; k--)
                    r += 0x30 + U16(r, 8) * 2;
                PTR(ent, 8) = r;
                for (k = I32(ent, 0xc); k > 0; k--)
                    r += 0x30 + U16(r, 8) * 2;
            }
        } else {
            rl = q + o->numgroups * 0x48;
            o->reclist = (GPMRECLIST **)rl;
            ents = rl + 0x1c;
            r = ents + I32(rl, 4) * 0x20;
            PTR(rl, 0) = ents;
            for (i = 0, ent = ents; i < I32(rl, 4); i++, ent += 0x20) {
                U8(r, 0x18) = (unsigned char)I32(r, 0x18);
                I32(r, 0x14)++;
                U8(r, 0x19) = (unsigned char)I32(r, 0x1c);
                U8(r, 0x2f) = 2;
                PTR(ent, 0) = r;
                for (k = 0; k < I32(ent, 4); k++) {
                    U8(r, 0x5f + U16(r, 8) * 2) = 2;
                    r += 0x30 + U16(r, 8) * 2;
                    U8(r, 0x18) = (unsigned char)I32(r, 0x18);
                    U8(r, 0x19) = (unsigned char)I32(r, 0x1c);
                    I32(r, 0x14)++;
                }
                PTR(ent, 8) = r;
                for (k = 0; k < I32(ent, 0xc); k++) {
                    U8(r, 0x5f + U16(r, 8) * 2) = 2;
                    r += 0x30 + U16(r, 8) * 2;
                    U8(r, 0x18) = (unsigned char)I32(r, 0x18);
                    U8(r, 0x19) = (unsigned char)I32(r, 0x1c);
                    I32(r, 0x14)++;
                }
            }
        }
    } else {
        r = q + o->numgroups * 0x48;
        for (i = 0, g = q; i < o->numgroups; i++, g += 0x48) {
            PTR(g, 0) = r;
            r += I32(g, 4) * 0x20;
        }
        for (i = 0, g = q; i < o->numgroups; i++, g += 0x48) {
            for (j = 0; j < I32(g, 4); j++) {
                ent = PTR(g, 0) + j * 0x20;
                PTR(ent, 0) = r;
                for (k = I32(ent, 4); k > 0; k--)
                    r += 0x28 + U16(r, 8) * 2;
                PTR(ent, 8) = r;
                for (k = I32(ent, 0xc); k > 0; k--)
                    r += 0x28 + U16(r, 8) * 2;
            }
        }
    }
    o->descs = r;
    r += o->numdescs * 0x98;
    if (o->flags & 2) {
        PTR(o, 0x58) = r;
        r += o->numgroups * 0x5c;
    } else {
        PTR(o, 0x58) = 0;
    }
    if (o->numrecs) {
        o->recs = r;
        for (k = o->numrecs; k > 0; k--)
            r += 0x58 + U16(r, 0x38) * 2;
    } else {
        o->recs = 0;
    }
    if (o->numsurf)
        o->surf = (GPMSURF *)r;
    else
        o->surf = 0;
    if (o->flags & 1) {
        for (i = 0, ent = ents; i < I32(o->reclist, 4); i++, ent += 0x20) {
            r = PTR(ent, 0);
            for (k = 0; k < I32(ent, 4) + I32(ent, 0xc); k++) {
                PTR(r, 0) = o->descs + I32(r, 0) * 0x98;
                I32(r, 4) = numindices;
                numindices += U16(r, 8);
                if (g_VBSize <= I32(r, 0x14))
                    g_VBSize = I32(r, 0x14);
                if (g_IBSize <= U16(r, 8))
                    g_IBSize = U16(r, 8);
                r += 0x30 + U16(r, 8) * 2;
            }
        }
    } else {
        for (i = 0, g = q; i < o->numgroups; i++, g += 0x48) {
            for (j = 0; j < I32(g, 4); j++) {
                ent = PTR(g, 0) + j * 0x20;
                r = PTR(ent, 0);
                for (k = 0; k < I32(ent, 4) + I32(ent, 0xc); k++) {
                    PTR(r, 0) = o->descs + I32(r, 0) * 0x98;
                    I32(r, 4) = numindices;
                    numindices += U16(r, 8);
                    r += 0x28 + U16(r, 8) * 2;
                }
            }
        }
    }
    if (o->recs) {
        r = o->recs;
        for (k = 0; k < o->numrecs; k++) {
            PTR(r, 0x30) = o->descs + I32(r, 0x30) * 0x98;
            I32(r, 0x34) = numindices;
            numindices += U16(r, 0x38);
            r += 0x58 + U16(r, 0x38) * 2;
        }
    }
    if (o->surf) {
        for (k = 0; k < o->numsurf; k++)
            o->surf[k].texinfo = o->descs + (int)o->surf[k].texinfo * 0x98;
    }
    for (i = 0; i < o->numdescs; i++) {
        d = o->descs + i * 0x98;
        if (U8(d, 0x10) & 0x10)
            *(short *)(d + 0x14) = (short)(*(short *)(d + 0x14) * 0.62);
        if (U8(d, 0x38) == 2)
            idx = *(signed char *)(d + g_MapHeader + 0x28);
        else if (U8(d, 0x39) == 2)
            idx = *(signed char *)(d + 0x2b);
        else
            idx = -1;
        t = d + g_MapHeader * 3 + 0x1f;
        I32(d, 0x18) = (U8(t, 0) << 8 | U8(t, 1)) << 8 | U8(t, 2);
        if (idx >= 0) {
            t = (char *)buff0;
            for (k = 0; k < unknownf4; k++, t += 0x3c) {
                if (*(short *)(t + 0x24) == idx) {
                    PTR(d, 0x74) = t;
                    break;
                }
            }
        } else {
            PTR(d, 0x74) = 0;
        }
    }
    if (o->flags & 1) {
        PTR(o->reclist, 8) = (char *)anim;
        return o;
    }
    for (i = 0; i < o->numgroups; i++)
        PTR(o->groups + i * 0x48, 8) = (char *)anim;
    if (o->recs) {
        r = o->recs;
        for (k = 0; k < o->numrecs; k++) {
            PTR(r, 0x1c) = (char *)anim;
            r += 0x58 + U16(r, 0x38) * 2;
        }
    }
    return o;
}

// 0x443910: frees all the models and the materials.
void ResetGpmModels(int flags)
{
    while (g_ModelList)
        delete g_ModelList;
    g_NumVB = 0;
    g_5c0c60 = 0;
    memset(g_Materials, 0, sizeof(g_Materials));
    g_NumMaterials = 0;
    Ghw_GetDeviceCaps(&g_ModelCaps);
    if (flags & 1)
        g_ShaderOff[0] = 0;
    if (flags & 2)
        g_ShaderOff[1] = 0;
    if (flags & 4)
        g_ShaderOff[2] = 0;
    InitVertexShaders();
    InitPixelShaders();
}

// 0x4439a0
void SetModelDetail(int detail)
{
    g_ModelDetail = detail;
}

// The new model of the file: it is first in the list (inline: in
// LoadGpmModel).
inline CModel::CModel(char *file)
{
    memset(this, 0, sizeof(*this));
    strcpy(name, file);
    flagsor = g_LoadFlags;
    flagsand = g_LoadMask;
    next = g_ModelList;
    g_ModelList = this;
    g_ModelCount++;
}

// 0x4439b0: the model of the file name (with the extension .3DI): the one
// that is loaded, or a new one (then *loaded is 1); 0 if it fails. It
// gives the model from its field +4.
CModel *LoadGpmModel(char *name, int *loaded)
{
    char file[0x80];
    char *dot;
    CModel *m;

    *loaded = 0;
    strcpy(file, name);
    dot = strstr(file, ".");
    if (dot)
        strcpy(dot, ".3DI");
    else
        strcat(file, ".3DI");
    for (m = g_ModelList; m; m = m->next) {
        if (!_stricmp(file, m->name))
            break;
    }
    if (!m) {
        m = new CModel(file);
        if (m->Load(file)) {
            delete m;
            return 0;
        }
        *loaded = 1;
        g_NoShadowMask = 1;
        g_LoadFlags = 0;
        g_LoadMask = -1;
    }
    return (CModel *)m->unknown04;
}

// 0x443b70: the user point of the model by its name; 0 if it has none.
USERPOINT *FindUserPoint(CModel *model, char *name)
{
    USERPOINT *p;
    int i;

    p = model->points;
    if (*name) {
        for (i = 0; i < model->numpoints; i++, p++) {
            if (!_stricmp(p->name, name))
                return p;
        }
    }
    return 0;
}
