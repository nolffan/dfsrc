// gpm.cpp -- the models of the GPM format (.3DI) of the mission editor:
// an earlier version of the game's gpm.cpp (src/dfbhd/gpm.cpp). It has
// the lists of the models, the load of the models, the vertex shaders of
// the models and the user points.
// Reconstructed for dfsrc from dfbhdmed.exe (0x4400d0..0x443bc7).

#pragma warning(disable: 4786)
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <deque>
#include "../dfbhd/glib.h"
#include <d3dx8core.h>

extern "C" {
void fmem_Free(void *p);                                     // 0x48f5f0
void *fmem_AllocAlign(int size, int align, int a, char *name, int tag); // 0x48f5c0
int file_ReadEx(void *buf, int size);                        // 0x48ff20
int file_CloseEx(void);                                      // 0x48fd20
int file_ExistsEx(char *name);                               // 0x48fd40
int file_OpenEx(char *name);                                 // 0x48fe10
int file_SeekEx(int offset, int whence);                     // 0x48ff80
int FindCtrlReg(char *name);                                 // 0x420cc0 (lod.c)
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
    struct GPMOCC *bufd8;                       // +0xd8, the occluders
    char unknowndc[0xf0 - 0xdc];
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
int g_ShaderOff[4];                                          // 0x5687d8
GPMMATERIAL g_Materials[0x1000];                             // 0x56ca80
char g_ModelText[0x100];                                     // 0x5c0b20
unsigned int g_ModelTint;                                    // 0x5c0c5c, 0: no tint (no code sets it)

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

#define I32(p, off) (*(int *)((char *)(p) + (off)))
#define U16(p, off) (*(unsigned short *)((char *)(p) + (off)))
#define U8(p, off) (*(unsigned char *)((char *)(p) + (off)))
#define PTR(p, off) (*(char **)((char *)(p) + (off)))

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

// The header of a .3DI file (0xec bytes): "GPM", "GPS" or "GPP" and the
// version 2; it is copied to the model at +0x04.
struct GPMHEADER {
    char tag[3];                                // +0x00
    unsigned char version;                      // +0x03
    int size;                                   // +0x04, at most 0x103
    char unknown08[0xec - 0x08];
};

// A control register of a model (0x2c bytes): its name, and the index
// that FindCtrlReg gives (+0x10).
#define CTRLREG(m, i) (*(unsigned char *)((char *)(m)->bufc4 + 0x10 + (i) * 0x2c))

// The number of the user points of a model (+0xb4; their array is
// bufb8, 0x30 bytes each).
#define POINTS_COUNT(m) (*(int *)((char *)(m) + 0xb4))

// A control register of a model (0x2c bytes).
struct GPMCTRLREG {
    char name[0x10];
    int index;                                  // +0x10, from FindCtrlReg
    char unknown14[0x2c - 0x14];
};

// A colour of a vertex: blue, green, red, alpha.
union GPMCOLOR {
    unsigned int c;
    struct {
        unsigned char b, g, r, a;
    } s;
};

// 0x440dc0: loads the model from the .3DI file: the header, the user
// points, the mesh, the vertices (of three kinds: GPM, GPS with tangents,
// GPP skinned; their colours are multiplied by g_ModelTint), the objects,
// the control registers, the matrices, the light information, the vertex
// stream and the occluders. Then the indices of the control registers in
// the surfaces, and the kinds of vertex buffer that the model needs.
// Returns 0, or -1 for an error.
// Retail bug: the kind of the object is stored before the test of the
// pointer of the object.
// near: the stack slots of two spilled induction variables of the loop of
// the control registers (&objs[i] and j * 0x5c: retail 0x28 and 0x18,
// ours the reverse), and the registers of the address of the control
// register (retail bufc4 + off, ours off + bufc4). Tried: &descs[j * 0x98]
// (that one is better), a struct for the stages, one array for the light
// information and the vertex stream, an if block for continue.
int CModel::Load(char *file)
{
    int i, j, k;
    GPMOBJ *o;
    char *g;
    char *r;
    char *rl;
    int kind;
    unsigned int t;
    GPMCOLOR out;
    unsigned int *p;
    GPMHEADER hdr;

    sprintf(g_ModelText, "Loading '%s'\n", file);
    if (!file_ExistsEx(file))
        return -1;
    if (!file_ExistsEx(file))
        return -1;
    file_OpenEx(file);
    file_ReadEx(&hdr, 0xec);
    if (hdr.version != 2) {
        file_CloseEx();
        return -1;
    }
    if (hdr.size > 0x103) {
        file_CloseEx();
        return -1;
    }
    kind = 0;
    if (hdr.tag[0] == 'G' && hdr.tag[1] == 'P') {
        if (hdr.tag[2] == 'M')
            kind = 1;
        else if (hdr.tag[2] == 'S')
            kind = 2;
        else if (hdr.tag[2] == 'P')
            kind = 3;
    }
    unknownfc = kind;
    if (!kind) {
        file_CloseEx();
        return -1;
    }
    memcpy((char *)this + 4, &hdr, 0xec);
    mesh = 0;
    objs[0] = 0;
    objs[1] = 0;
    objs[2] = 0;
    objs[3] = 0;
    bufb8 = 0;
    if (POINTS_COUNT(this)) {
        bufb8 = operator new(POINTS_COUNT(this) * 0x30);
        file_ReadEx(bufb8, POINTS_COUNT(this) * 0x30);
    } else
        bufb8 = 0;
    file_ReadEx(&unknownf4, 4);
    buff0 = operator new(unknownf4 * 0x3c);
    file_ReadEx(buff0, unknownf4 * 0x3c);
    for (i = 0; i < unknownf4; i++) {
        *(int *)((char *)buff0 + i * 0x3c + 0x2c) = 0;
        *(int *)((char *)buff0 + i * 0x3c + 0x30) = 0;
    }
    mesh = ReadMesh();
    if (kind == 1) {
        verts = (char *)fmem_AllocAlign(numverts * 0x2c, 16, 0, "GPM RVerts", 0xaaaa);
        file_ReadEx(verts, numverts * 0x2c);
        if (g_ModelTint) {
            for (i = 0; i < numverts; i++) {
                GPMCOLOR c;

                p = (unsigned int *)(verts + i * 0x2c + 0x18);
                c.c = *p;
                t = (unsigned int)((GPMCOLOR *)&g_ModelTint)->s.r * c.s.r >> 7;
                if (t > 0xff)
                    t = 0xff;
                out.s.r = (unsigned char)t;
                t = (unsigned int)((GPMCOLOR *)&g_ModelTint)->s.g * c.s.g >> 7;
                if (t > 0xff)
                    t = 0xff;
                out.s.g = (unsigned char)t;
                t = (unsigned int)((GPMCOLOR *)&g_ModelTint)->s.b * c.s.b >> 7;
                if (t > 0xff)
                    t = 0xff;
                out.s.b = (unsigned char)t;
                out.s.a = c.s.a;
                *p = out.c;
            }
        }
        unknownf8 = 0;
    } else if (kind == 2) {
        verts = (char *)fmem_AllocAlign(numverts * 0x30, 16, 0, "GPM RPSVerts", 0xaaaa);
        file_ReadEx(verts, numverts * 0x30);
        if (g_ModelTint) {
            for (i = 0; i < numverts; i++) {
                GPMCOLOR c;

                p = (unsigned int *)(verts + i * 0x30 + 0x1c);
                c.c = *p;
                t = (unsigned int)((GPMCOLOR *)&g_ModelTint)->s.r * c.s.r >> 7;
                if (t > 0xff)
                    t = 0xff;
                out.s.r = (unsigned char)t;
                t = (unsigned int)((GPMCOLOR *)&g_ModelTint)->s.g * c.s.g >> 7;
                if (t > 0xff)
                    t = 0xff;
                out.s.g = (unsigned char)t;
                t = (unsigned int)((GPMCOLOR *)&g_ModelTint)->s.b * c.s.b >> 7;
                if (t > 0xff)
                    t = 0xff;
                out.s.b = (unsigned char)t;
                out.s.a = c.s.a;
                *p = out.c;
            }
        }
        unknownf8 = 1;
    } else if (kind == 3) {
        verts = (char *)fmem_AllocAlign(numverts * 0x3c, 16, 0, "GPM RPSVerts", 0xaaaa);
        file_ReadEx(verts, numverts * 0x3c);
        if (g_ModelTint) {
            for (i = 0; i < numverts; i++) {
                GPMCOLOR c;

                p = (unsigned int *)(verts + i * 0x3c + 0x28);
                c.c = *p;
                out.s.r = (unsigned char)((unsigned int)((GPMCOLOR *)&g_ModelTint)->s.r * c.s.r >> 8);
                out.s.g = (unsigned char)((unsigned int)((GPMCOLOR *)&g_ModelTint)->s.g * c.s.g >> 8);
                out.s.b = (unsigned char)((unsigned int)((GPMCOLOR *)&g_ModelTint)->s.b * c.s.b >> 8);
                out.s.a = c.s.a;
                *p = out.c;
            }
        }
        unknownf8 = 1;
    }
    numindices = 0;
    for (i = 0; i < numobjs; i++)
        objs[i] = ReadObject();
    for (; i < 4; i++)
        objs[i] = 0;
    if (unknownc0) {
        bufc4 = fmem_AllocAlign(unknownc0 * 0x2c, 16, 0, "GPM CtrlReg", 0xaaaa);
        if (bufc4) {
            file_ReadEx(bufc4, unknownc0 * 0x2c);
            for (i = 0; i < unknownc0; i++)
                ((GPMCTRLREG *)bufc4)[i].index = FindCtrlReg(((GPMCTRLREG *)bufc4)[i].name);
        }
    } else
        bufc4 = 0;
    if (unknownc8) {
        bufcc = fmem_AllocAlign(unknownc8 * 0x40, 16, 0, "GPM RMatrix", 0xaaaa);
        if (bufcc)
            file_ReadEx(bufcc, unknownc8 * 0x40);
    } else
        bufcc = 0;
    if (*(unsigned char *)((char *)this + 0x1c) & 1) {
        int li[2];
        char *q;

        file_ReadEx(li, 8);
        if (li[0] < 0x100) {
            file_SeekEx(li[1], 1);
            q = 0;
        } else {
            q = (char *)fmem_AllocAlign(li[1], 16, 0, "GPM Lightinfo", 0xaaaa);
            if (!q) {
                file_SeekEx(li[1], 1);
                q = 0;
            } else {
                file_ReadEx(q, li[1]);
                *(char **)(q + 0x28) = q + 0x3c;
            }
        }
        bufbc = q;
    } else
        bufbc = 0;
    if (*(unsigned char *)((char *)this + 0x1c) & 2) {
        int vs[4];
        int *q;

        file_ReadEx(vs, 0x10);
        q = (int *)fmem_AllocAlign(vs[1] + 0x10, 16, 0, "GPM VStream", 0xaaaa);
        if (!q) {
            file_SeekEx(vs[1], 1);
            q = 0;
        } else {
            memcpy(q, vs, 0x10);
            file_ReadEx(q + 4, vs[1]);
        }
        bufd0 = q;
    } else
        bufd0 = 0;
    if (*(unsigned char *)((char *)this + 0x1c) & 4)
        bufd8 = ReadOccluders();
    else
        bufd8 = 0;
    file_CloseEx();
    if (bufc4) {
        for (i = 0; i < numobjs; i++) {
            o = objs[i];
            if (!o)
                continue;
            for (j = 0; j < o->numdescs; j++) {
                char *d = &o->descs[j * 0x98];

                if (U8(d, 0x50) > 0x70)
                    U8(d, 0x51) = CTRLREG(this, U8(d, 0x51));
                if (U8(d, 0x58) > 0x70)
                    U8(d, 0x59) = CTRLREG(this, U8(d, 0x59));
                if (U8(d, 0x60) > 0x70)
                    U8(d, 0x61) = CTRLREG(this, U8(d, 0x61));
                if (U8(d, 0x6c) > 0x70)
                    U8(d, 0x6d) = CTRLREG(this, U8(d, 0x6d));
            }
            if (PTR(o, 0x58)) {
                for (j = 0; j < o->numgroups; j++) {
                    char *s = &PTR(o, 0x58)[j * 0x5c];
                    unsigned int f = *(unsigned int *)s;

                    if (!(f & 1))
                        continue;
                    if (f & 0x10) {
                        if (U8(s, 0x24) > 0x70)
                            U8(s, 0x25) = CTRLREG(this, U8(s, 0x25));
                    } else if (f & 0x20) {
                        if (U8(s, 0x24) > 0x70)
                            U8(s, 0x25) = CTRLREG(this, U8(s, 0x25));
                        if (U8(s, 0x2c) > 0x70)
                            U8(s, 0x2d) = CTRLREG(this, U8(s, 0x2d));
                        if (U8(s, 0x34) > 0x70)
                            U8(s, 0x35) = CTRLREG(this, U8(s, 0x35));
                    }
                    if (f & 4) {
                        if (U8(s, 0x0c) > 0x70)
                            U8(s, 0x0d) = CTRLREG(this, U8(s, 0x0d));
                        if (U8(s, 0x14) > 0x70)
                            U8(s, 0x15) = CTRLREG(this, U8(s, 0x15));
                        if (U8(s, 0x1c) > 0x70)
                            U8(s, 0x1d) = CTRLREG(this, U8(s, 0x1d));
                    }
                }
            }
        }
    }
    for (i = 0; i < numobjs; i++) {
        if (objs[i])
            PTR(objs[i], 0x5c) = (char *)bufcc;
    }
    unknown100 = 0;
    for (i = 0; i < numobjs; i++) {
        o = objs[i];
        I32(o, 0x70) = unknownfc;
        if (!o)
            continue;
        if (unknownf8) {
            if (unknownfc == 3) {
                for (j = 0; j < o->numgroups; j++) {
                    g = &o->groups[j * 0x48];
                    U8(g, 0x44) = 0;
                    U8(g, 0x45) = 0;
                    unknown100 = 0;
                    if (g_ShaderOff[1]) {
                        U8(g, 0x45) = 1;
                        unknown100 = 1;
                    } else
                        U8(g, 0x44) = 1;
                }
            }
        } else {
            for (j = 0; j < o->numgroups; j++) {
                g = o->groups + j * 0x48;
                rl = PTR(g, 0);
                r = PTR(rl, 0);
                U8(g, 0x44) = 0;
                if (!g_ShaderOff[1])
                    U8(g, 0x44) = 1;
                U8(g, 0x45) = 0;
                for (k = 0; k < I32(rl, 4); k++) {
                    if (!g_ShaderOff[0] || !(U8(PTR(r, 0), 0x11) & 2))
                        U8(g, 0x44) = 1;
                    else {
                        U8(g, 0x45) = 1;
                        unknown100 = 1;
                    }
                    r += U16(r, 8) * 2 + 0x28;
                }
            }
        }
    }
    if (unknownfc != 3) {
        if (!g_ShaderOff[0]) {
            I32(this, 0x168) = 1;
            I32(this, 0x16c) = 1;
        } else if (g_ShaderOff[1]) {
            I32(this, 0x168) = 2;
            I32(this, 0x16c) = 2;
        } else {
            I32(this, 0x168) = 2;
            if (unknown100)
                I32(this, 0x16c) = 1;
            else
                I32(this, 0x16c) = 0;
        }
    } else {
        I32(this, 0x168) = 2;
        I32(this, 0x16c) = 2;
        if (!g_ShaderOff[1]) {
            if (g_ShaderOff[3]) {
                I32(this, 0x168) = 2;
                I32(this, 0x16c) = 1;
            } else if (g_ShaderOff[0]) {
                I32(this, 0x168) = 1;
                I32(this, 0x16c) = 1;
            } else {
                I32(this, 0x168) = 1;
                I32(this, 0x16c) = 1;
            }
        }
    }
    return 0;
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
// Retail has a frame of 0x18 bytes, ours 0x14. Tried: a loop on a count
// n, a for loop that counts down, a do/while loop, and n in other blocks.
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

// The handles of the pixel shaders of the models (InitPixelShaders; no
// other code of the editor uses them).
DWORD g_PShader568938;                                       // 0x568938
DWORD g_PShader56ca78;                                       // 0x56ca78
DWORD g_PShader5c0c70;                                       // 0x5c0c70
DWORD g_PShader5c0b18;                                       // 0x5c0b18
DWORD g_PShader56ca74;                                       // 0x56ca74
DWORD g_PShader5c0c64;                                       // 0x5c0c64
DWORD g_PShader5686b8;                                       // 0x5686b8
DWORD g_PShader56894c;                                       // 0x56894c

// 0x442380: assembles the pixel shaders (ps.1.1) of the models, when the
// card has them (g_ShaderOff[2]).
void InitPixelShaders(void)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    char ps0[] =
        "\r\n"
        "  ps.1.1\r\n"
        "\r\n"
        "  tex t0\r\n"
        "  tex t1\r\n"
        "\r\n"
        "  dp3_sat r0, t0_bx2, v0_bx2\r\n"
        "  mul r0, r0, c4\r\n"
        "  add r0, r0, v1\r\n"
        "  mul_x2 r0, r0, t1\r\n"
        "  mov r0.a, t1.a\r\n";
    char ps1[] =
        "\r\n"
        "  ps.1.1\r\n"
        "\r\n"
        "  tex t0\r\n"
        "  tex t1\r\n"
        "  tex t2\r\n"
        "\r\n"
        "  mov      r0, t0\r\n"
        "  dp3_sat  r0, r0_bx2, t1_bx2\r\n"
        "  mul      r0, r0, v0\r\n"
        "  mul      r0, r0, t2\r\n"
        "  mov      r0.a, t1.a\r\n";
    char ps2[] =
        "\r\n"
        "  ps.1.1\r\n"
        "\r\n"
        "  tex t0\r\n"
        "  tex t1\r\n"
        "  tex t2\r\n"
        "\r\n"
        "  dp3_sat r0, t0_bx2, v0_bx2\r\n"
        "  mul r0, r0, c4\r\n"
        "  add r0, r0, v1\r\n"
        "  mul r0, r0, t1\r\n"
        "  mul_x2 r0, r0, t2\r\n";
    char ps3[] =
        "\r\n"
        "  ps.1.1\r\n"
        "  def c0, 0.0f, 0.0f, 0.0f, 0.0f\r\n"
        "\r\n"
        "  tex t0\r\n"
        "  texm3x2pad t1, t0_bx2\r\n"
        "  texm3x2tex t2, t0_bx2\r\n"
        "  tex t3\r\n"
        "\r\n"
        "  add r0, t2, c0\r\n"
        "  mul r0, r0, t3\r\n"
        "  mad r0, t2.a, t2.a, r0\r\n";
    char ps4[] =
        "\r\n"
        "  ps.1.1\r\n"
        "  def c0, 0.0f, 0.0f, 0.0f, 0.0f\r\n"
        "  def c1, 0.30f, 0.30f, 0.30f, 0.30f\r\n"
        "\r\n"
        "  tex t0\r\n"
        "  texm3x3pad   t1, t0_bx2\r\n"
        "  texm3x3pad   t2, t0_bx2\r\n"
        "  texm3x3vspec t3, t0_bx2\r\n"
        "\r\n"
        "  mov r0, t3";
    char ps5[] =
        "\r\n"
        "  ps.1.1\r\n"
        "\r\n"
        "  tex t0\r\n"
        "  texm3x3pad   t1, t0_bx2\r\n"
        "  texm3x3pad   t2, t0_bx2\r\n"
        "  texm3x3vspec t3, t0_bx2\r\n"
        "\r\n"
        "  mov r0, t3";
    char ps6[] =
        "\r\n"
        "  ps.1.1\r\n"
        "\r\n"
        "  tex t0\r\n"
        "\r\n"
        "  mov r0, t0.a";
    char ps7[] =
        "\r\n"
        " ps.1.1\r\n"
        " def c0, 0.0f, 0.0f, 0.0f, 0.0f\r\n"
        "\r\n"
        "  tex t0\r\n"
        "\r\n"
        "  add r0, t0, t0.a";
    ID3DXBuffer *code;

    g_PShader568938 = 0;
    g_PShader56ca78 = 0;
    g_PShader5c0c70 = 0;
    g_PShader5c0b18 = 0;
    g_PShader56ca74 = 0;
    g_PShader5c0c64 = 0;
    g_PShader5686b8 = 0;
    g_PShader56894c = 0;
    if (!g_ShaderOff[2])
        return;
    code = 0;
    D3DXAssembleShader(ps0, sizeof(ps0) - 1, 0, 0, &code, 0);
    dev->CreatePixelShader((DWORD *)code->GetBufferPointer(), &g_PShader568938);
    code->Release();
    code = 0;
    D3DXAssembleShader(ps2, sizeof(ps2) - 1, 0, 0, &code, 0);
    dev->CreatePixelShader((DWORD *)code->GetBufferPointer(), &g_PShader56ca78);
    code->Release();
    code = 0;
    D3DXAssembleShader(ps1, sizeof(ps1) - 1, 0, 0, &code, 0);
    dev->CreatePixelShader((DWORD *)code->GetBufferPointer(), &g_PShader5c0c70);
    code->Release();
    code = 0;
    D3DXAssembleShader(ps3, sizeof(ps3) - 1, 0, 0, &code, 0);
    dev->CreatePixelShader((DWORD *)code->GetBufferPointer(), &g_PShader5c0b18);
    code->Release();
    code = 0;
    D3DXAssembleShader(ps4, sizeof(ps4) - 1, 0, 0, &code, 0);
    dev->CreatePixelShader((DWORD *)code->GetBufferPointer(), &g_PShader56ca74);
    code->Release();
    code = 0;
    D3DXAssembleShader(ps5, sizeof(ps5) - 1, 0, 0, &code, 0);
    dev->CreatePixelShader((DWORD *)code->GetBufferPointer(), &g_PShader5c0c64);
    code->Release();
    code = 0;
    D3DXAssembleShader(ps6, sizeof(ps6) - 1, 0, 0, &code, 0);
    dev->CreatePixelShader((DWORD *)code->GetBufferPointer(), &g_PShader5686b8);
    code->Release();
    code = 0;
    D3DXAssembleShader(ps7, sizeof(ps7) - 1, 0, 0, &code, 0);
    dev->CreatePixelShader((DWORD *)code->GetBufferPointer(), &g_PShader56894c);
    code->Release();
}

// The text of a vertex shader while it is assembled (0x4000 bytes).
char g_ShaderText[0x4000];                                   // 0x568a74
DWORD g_VShader5686f0;                                       // 0x5686f0
DWORD g_VShader568940;                                       // 0x568940
DWORD g_VShader568830;                                       // 0x568830
DWORD g_VShader5c0b1c;                                       // 0x5c0b1c
DWORD g_VShader568834;                                       // 0x568834
DWORD g_VShader5c0c50;                                       // 0x5c0c50
DWORD g_VShader56ca7c;                                       // 0x56ca7c
DWORD g_VShader56893c;                                       // 0x56893c
DWORD g_VShader568944;                                       // 0x568944
DWORD g_VShader56872c;                                       // 0x56872c

int CreateVertexShaderMed();                                 // 0x422660 (vshader.cpp)

// 0x442670: assembles the vertex shaders (vs.1.1) of the models from parts
// of their text and makes them with the declaration of one stream, and
// the fixed function shader. g_ShaderOff[0] and [1] select the software
// vertex processing.
void InitVertexShaders(void)
{
    IDirect3DDevice8 *dev;
    int sw1;
    int sw2;
    DWORD u1;
    DWORD u2;
    HRESULT hr;
    LPD3DXBUFFER bA, bB, bC, bD, bE, bF, bG, bH, bI;
    dev = Ghw_GetDevice();
    if (!g_ShaderOff[0]) {
        sw1 = 1;
        sw2 = 1;
        u1 = 0x10;
        u2 = 0x10;
    } else {
        u2 = 0;
        sw2 = 0;
        if (g_ShaderOff[1]) {
            sw1 = 0;
            u1 = 0;
        } else {
            sw1 = 1;
            u1 = 0x10;
        }
    }
    {
        DWORD decl[] = { 0x20000000, 0x40020000, 0x40020003, 0x40040005, 0x40010007, 0x40010008, 0x40020009, 0x4002000a, 0xffffffff };
        char s18[] =
            "\r\n"
            " vs.1.1\r\n";
        char s74[] =
            "\r\n"
            "  m4x4  oPos, v0, c0";
        char s22c[] =
            "\r\n"
            "  dp3 r0.x, -v3, c[4]\r\n"
            "  dp3 r0.y, -v3, c[5]\r\n"
            "  dp3 r0.z, -v3, c[6]\r\n"
            "  dp3 r1.x, -v9, c[4]\r\n"
            "  dp3 r1.y, -v9, c[5]\r\n"
            "  dp3 r1.z, -v9, c[6]\r\n"
            "  dp3 r2.x, -v10, c[4]\r\n"
            "  dp3 r2.y, -v10, c[5]\r\n"
            "  dp3 r2.z, -v10, c[6]";
        char s300[] =
            "\r\n"
            "  dp3 r3.x, r1.xyz, c16\r\n"
            "  dp3 r3.y, r2.xyz, c16\r\n"
            "  dp3 r3.z, r0.xyz, c16\r\n"
            "  dp3 r3.w, r3.xyz, r3.xyz\r\n"
            "  rsq r3.w, r3.w\r\n"
            "  mul r3.w, r3.w, c16.w\r\n"
            "  mul r3.xyz, r3.xyz, r3.w";
        char sbd4[] =
            "\r\n"
            "  dp4 r4.x, v0, c[4]\r\n"
            "  dp4 r4.y, v0, c[5]\r\n"
            "  dp4 r4.z, v0, c[6]\r\n"
            "  add r5.xyz, r4.xyz, -c[21].xyz\r\n"
            "  dp3 r6.w, r5.xyz, r5.xyz\r\n"
            "  rsq r5.w, r6.w\r\n"
            "  dst r6, r6.wwww, r5.wwww\r\n"
            "  dp3 r6.w, r6, c[23]\r\n"
            "  rcp r5.w, r6.w\r\n"
            "  dp3 r3.x, r1.xyz, r5\r\n"
            "  dp3 r3.y, r2.xyz, r5\r\n"
            "  dp3 r3.z, r0.xyz, r5\r\n"
            "  dp3 r3.w, r3.xyz, r3.xyz\r\n"
            "  rsq r3.w, r3.w\r\n"
            "  mul r3.w, r3.w, c16.w\r\n"
            "  mul r3.xyz, r3.xyz, r3.w\r\n"
            "  mul r3.xyz, r3.xyz, r5.w";
        char sa3c[] =
            "\r\n"
            "  dp4 r4.x, v0, c[4]\r\n"
            "  dp4 r4.y, v0, c[5]\r\n"
            "  dp4 r4.z, v0, c[6]\r\n"
            "  add r5.xyz, r4.xyz, -c[21].xyz\r\n"
            "  dp3 r6.w, r5.xyz, r5.xyz\r\n"
            "  rsq r5.w, r6.w\r\n"
            "  dst r6, r6.wwww, r5.wwww\r\n"
            "  dp3 r6.w, r6, c[23]\r\n"
            "  rcp r5.w, r6.w\r\n"
            "  dp3 r3.x, r1.xyz, r5\r\n"
            "  dp3 r3.y, r2.xyz, r5\r\n"
            "  dp3 r3.z, r0.xyz, r5\r\n"
            "  dp3 r3.w, r3.xyz, r3.xyz\r\n"
            "  rsq r3.w, r3.w\r\n"
            "  mul r3.w, r3.w, c16.w\r\n"
            "  mul r3.xyz, r3.xyz, r3.w\r\n"
            "  mov r3.w, r5.w";
        char se4[] =
            "\r\n"
            "  mad r3, r3, c10.y, c10.y\r\n"
            "  mov r3.w, c10.z\r\n"
            "  mov oD0, r3";
        char scc[] =
            "\r\n"
            "  mov oD0.xyz, r3.w";
        char sa0[] =
            "\r\n"
            "  mov oD0, c13";
        char s400[] =
            "\r\n"
            "  dp3 r1.y, v3, c[5]\r\n"
            "  mad r2.x, r1.y, c10.y, c10.y\r\n"
            "  sub r2.y, c10.z, r2.x\r\n"
            "  mul r3, r2.x, c9\r\n"
            "  mad r3, r2.y, c8, r3\r\n"
            "  mov oD1, r3";
        char s5fc[] =
            "\r\n"
            "  dp3 r1.y, v3, c[5]\r\n"
            "  mad r2.x, r1.y, c10.y, c10.y\r\n"
            "  sub r2.y, c10.z, r2.x\r\n"
            "  mul r3, r2.x, c12\r\n"
            "  mad r3, r2.y, c11, r3\r\n"
            "  mov oD1, r3";
        char sb4[] =
            "\r\n"
            "  mov oD1, c22.xyz";
        char s8c[] =
            "\r\n"
            "  mov oD1, c10.x";
        char s124[] =
            "\r\n"
            "  dp4 r1, v0, c[2]\r\n"
            "  add r1, r1, -c[20].x\r\n"
            "  mad oFog.x, -r1.x, c[20].y, c[20].z";
        char s178[] =
            "\r\n"
            "  dp4 r1, v0, c[2]\r\n"
            "  add r1, r1, -c[20].x\r\n"
            "  mad oFog.x, -r1.x, c[20].w, c[20].z";
        char s1cc[] =
            "\r\n"
            "  mov oT0.xy, v7.xy           ; Tex coords 0\r\n"
            "  mov oT1.xy, v7.xy           ; Tex coords 1";
        char s4ec[] =
            "\r\n"
            "  mov oT0.xy, v7.xy           ; Tex coords 0\r\n"
            "  mov oT1.xy, v8.xy           ; Tex coords 1";
        char s68c[] =
            "\r\n"
            "  mov oT0.xy, v7.xy           ; Tex coords 0\r\n"
            "  mov oT1.xy, v7.xy           ; Tex coords 0\r\n"
            "  mov oT2.xy, v8.xy           ; Tex coords 1";
        char s54c[] =
            "\r\n"
            "  dp4 r4.x, v0, c[4]\r\n"
            "  dp4 r4.y, v0, c[5]\r\n"
            "  dp4 r4.z, v0, c[6]\r\n"
            "  add r5.xyz, -r4.xyz, c[17].xyz\r\n"
            "  dp3 r5.w, r5.xyz, r5.xyz\r\n"
            "  rsq r5.w, r5.w\r\n"
            "  mul r5.xyz, r5.xyz, r5.w";
        char s93c[] =
            "\r\n"
            "  add r5.xyz, r5.xyz, c[16].xyz\r\n"
            "  dp3 r5.w, r5.xyz, r5.xyz\r\n"
            "  rsq r5.w, r5.w\r\n"
            "  mul r5.xyz, r5.xyz, r5.w\r\n"
            "  dp3 r6.x, r1.xyz, r5\r\n"
            "  dp3 r6.y, r2.xyz, r5\r\n"
            "  dp3 r6.z, r0.xyz, r5\r\n"
            "  dp3 r6.w, r6.xyz, r6.xyz\r\n"
            "  rsq r6.w, r6.w\r\n"
            "  mul r6.xyz, r6.xyz, r6.w";
        char s718[] =
            "\r\n"
            "  mov oT0.xy, v7.xy           ; Tex coords 0\r\n"
            "  mov oT1.xyz, r3.xyz         ; L\r\n"
            "  mov oT2.xyz, r6.xyz         ; H\r\n"
            "  mov oT3.xy, v8.xy           ; Tex coords 1";
        char s48c[] =
            "\r\n"
            "  mov oT0.xy, v7.xy           ; Tex coords 0\r\n"
            "  mov oT1.xyz, r3.xyz         ; Light Vector";
        char s3b0[] =
            "\r\n"
            "  mul r7.xyz, r5.xyz, c[21].www\r\n"
            "  mad oT2.xyz, r7.xyz, c[10].yyy, c[10].yyy";
        char s860[] =
            "\r\n"
            "  dp3 oT1.z, -v3, c[4]\r\n"
            "  dp3 oT2.z, -v3, c[5]\r\n"
            "  dp3 oT3.z, -v3, c[6]\r\n"
            "  dp3 oT1.x, -v9, c[4]\r\n"
            "  dp3 oT2.x, -v9, c[5]\r\n"
            "  dp3 oT3.x, -v9, c[6]\r\n"
            "  dp3 oT1.y, -v10, c[4]\r\n"
            "  dp3 oT2.y, -v10, c[5]\r\n"
            "  dp3 oT3.y, -v10, c[6]";
        char s7bc[] =
            "\r\n"
            "  mov oT0.xy, v7.xy       ; Tex coords for normal map\r\n"
            "  mov oT1.w, r5.x         ; eye.x\r\n"
            "  mov oT2.w, r5.y         ; eye.y\r\n"
            "  mov oT3.w, r5.z         ; eye.z";
        char s10[] =
            "\r\n";
        char sd74[] =
            "\r\n"
            " vs.1.1\r\n"
            "\r\n"
            "  dp4 oPos.x, v0, c[0]\r\n"
            "  dp4 oPos.y, v0, c[1]\r\n"
            "  dp4 oPos.z, v0, c[2]\r\n"
            "  dp4 oPos.w, v0, c[3]\r\n"
            "  dp3 r1.x, -v10, c[4]\r\n"
            "  dp3 r1.y, -v10, c[5]\r\n"
            "  dp3 r1.z, -v10, c[6]\r\n"
            "  dp4 r4.x, v0, c[4]\r\n"
            "  dp4 r4.y, v0, c[5]\r\n"
            "  dp4 r4.z, v0, c[6]\r\n"
            "  add r5.xyz, -r4.xyz, -c[17].xyz\r\n"
            "  dp3 r5.w, r5.xyz, r5.xyz\r\n"
            "  rsq r5.w, r5.w\r\n"
            "  mul r5.xyz, r5.xyz, r5.w\r\n"
            "  add r3, r5, c[16]\r\n"
            "  dp3 r3.w, r3.xyz, r3.xyz\r\n"
            "  rsq r3.w, r3.w\r\n"
            "  mul r3.xyz, r3.xyz, r3.w\r\n"
            "  dp3 r6.x, c[16], r1\r\n"
            "  dp3 r6.y, r3, r1\r\n"
            "  mad oT0.xy, r6.xy, c[10].y, c[10].y\r\n";

        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s18);
        strcat(g_ShaderText, s74);
        strcat(g_ShaderText, s22c);
        strcat(g_ShaderText, s300);
        strcat(g_ShaderText, se4);
        strcat(g_ShaderText, s5fc);
        strcat(g_ShaderText, s178);
        strcat(g_ShaderText, s1cc);
        strcat(g_ShaderText, s10);
        if (D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, 0, &bA, 0) < 0)
            return;
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s18);
        strcat(g_ShaderText, s74);
        strcat(g_ShaderText, s22c);
        strcat(g_ShaderText, sbd4);
        strcat(g_ShaderText, se4);
        strcat(g_ShaderText, sb4);
        strcat(g_ShaderText, s178);
        strcat(g_ShaderText, s1cc);
        strcat(g_ShaderText, s10);
        if (D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, 0, &bB, 0) < 0)
            return;
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s18);
        strcat(g_ShaderText, s74);
        strcat(g_ShaderText, s22c);
        strcat(g_ShaderText, sa3c);
        strcat(g_ShaderText, scc);
        strcat(g_ShaderText, sb4);
        strcat(g_ShaderText, s178);
        strcat(g_ShaderText, s48c);
        strcat(g_ShaderText, s3b0);
        strcat(g_ShaderText, s10);
        if (D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, 0, &bC, 0) < 0)
            return;
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s18);
        strcat(g_ShaderText, s74);
        strcat(g_ShaderText, s22c);
        strcat(g_ShaderText, s300);
        strcat(g_ShaderText, se4);
        strcat(g_ShaderText, s400);
        strcat(g_ShaderText, s124);
        strcat(g_ShaderText, s1cc);
        strcat(g_ShaderText, s10);
        if (D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, 0, &bD, 0) < 0)
            return;
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s18);
        strcat(g_ShaderText, s74);
        strcat(g_ShaderText, s22c);
        strcat(g_ShaderText, s300);
        strcat(g_ShaderText, se4);
        strcat(g_ShaderText, s400);
        strcat(g_ShaderText, s124);
        strcat(g_ShaderText, s68c);
        strcat(g_ShaderText, s10);
        if (D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, 0, &bE, 0) < 0)
            return;
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s18);
        strcat(g_ShaderText, s74);
        strcat(g_ShaderText, s124);
        strcat(g_ShaderText, sa0);
        strcat(g_ShaderText, s8c);
        strcat(g_ShaderText, s4ec);
        strcat(g_ShaderText, s10);
        if (D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, 0, &bF, 0) < 0)
            return;
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s18);
        strcat(g_ShaderText, s74);
        strcat(g_ShaderText, s22c);
        strcat(g_ShaderText, s54c);
        strcat(g_ShaderText, s93c);
        strcat(g_ShaderText, s300);
        strcat(g_ShaderText, s718);
        strcat(g_ShaderText, s10);
        if (D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, 0, &bG, 0) < 0)
            return;
        g_ShaderText[0] = 0;
        strcat(g_ShaderText, s18);
        strcat(g_ShaderText, s74);
        strcat(g_ShaderText, s860);
        strcat(g_ShaderText, s54c);
        strcat(g_ShaderText, s124);
        strcat(g_ShaderText, s7bc);
        strcat(g_ShaderText, s10);
        if (D3DXAssembleShader(g_ShaderText, strlen(g_ShaderText), 0, 0, &bH, 0) < 0)
            return;
        if (D3DXAssembleShader(sd74, sizeof(sd74) - 1, 0, 0, &bI, 0) < 0)
            return;
        dev->SetRenderState(D3DRS_SOFTWAREVERTEXPROCESSING, sw1);
        dev->CreateVertexShader(decl, (DWORD *)bA->GetBufferPointer(), &g_VShader5686f0, u1);
        dev->CreateVertexShader(decl, (DWORD *)bB->GetBufferPointer(), &g_VShader568940, u1);
        dev->CreateVertexShader(decl, (DWORD *)bC->GetBufferPointer(), &g_VShader568830, u1);
        dev->CreateVertexShader(decl, (DWORD *)bD->GetBufferPointer(), &g_VShader5c0b1c, u1);
        dev->CreateVertexShader(decl, (DWORD *)bE->GetBufferPointer(), &g_VShader568834, u1);
        dev->CreateVertexShader(decl, (DWORD *)bF->GetBufferPointer(), &g_VShader5c0c50, u1);
        dev->CreateVertexShader(decl, (DWORD *)bG->GetBufferPointer(), &g_VShader56ca7c, u1);
        dev->CreateVertexShader(decl, (DWORD *)bH->GetBufferPointer(), &g_VShader56893c, u1);
        dev->CreateVertexShader(decl, (DWORD *)bI->GetBufferPointer(), &g_VShader568944, u1);
        dev->SetRenderState(D3DRS_SOFTWAREVERTEXPROCESSING, sw2);
        hr = dev->CreateVertexShader(decl, 0, &g_VShader56872c, u2);
        dev->SetRenderState(D3DRS_SOFTWAREVERTEXPROCESSING, 0);
        bA->Release();
        bB->Release();
        bC->Release();
        bD->Release();
        bE->Release();
        bF->Release();
        bG->Release();
        bH->Release();
        bI->Release();
        if (hr >= 0)
            CreateVertexShaderMed();
    }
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
