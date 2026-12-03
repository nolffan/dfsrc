// gpm.cpp -- the models of the GPM format (.3DI): the load of the models,
// the lists of the models of each kind of vertex buffer (segmented,
// skinned, with tangents; in system or in video memory), the vertex
// buffers, the user points and the frame of the models.
// Reconstructed for dfsrc from dfbhd.exe (0x50fb80..0x519180).

#pragma warning(disable: 4786)
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <deque>
#include <windows.h>
#include <mmsystem.h>
#include "render.h"

extern "C++" GTexture *LoadTexture(char *name, int a, int flags); // 0x4f9f30 (render1.h)

// The lists of the models of each kind: the models whose vertex buffer is
// in system memory and those in video memory. The definitions are
// explicit specializations of a template's static members: each has its
// own constructor and a destructor that is guarded (0x50fb90..0x510c10).
template <class T> class CModelList {
public:
    static std::deque<T *> s_Sys;
    static std::deque<T *> s_Vid;
};

std::deque<CSegmented1 *> CModelList<CSegmented1>::s_Sys;       // 0xd06198
std::deque<CSegmented2 *> CModelList<CSegmented2>::s_Sys;       // 0xd06220
std::deque<CSegTangent *> CModelList<CSegTangent>::s_Sys;       // 0xd06030
std::deque<CSkinned *> CModelList<CSkinned>::s_Sys;             // 0xc517f0
std::deque<CSkinTangent *> CModelList<CSkinTangent>::s_Sys;     // 0xd06250
std::deque<CSkinnedOld *> CModelList<CSkinnedOld>::s_Sys;       // 0xc51858
std::deque<CSegmented1 *> CModelList<CSegmented1>::s_Vid;       // 0xd061c8
std::deque<CSegmented2 *> CModelList<CSegmented2>::s_Vid;       // 0xc51fe0
std::deque<CSegTangent *> CModelList<CSegTangent>::s_Vid;       // 0xc51828
std::deque<CSkinned *> CModelList<CSkinned>::s_Vid;             // 0xc517b8
std::deque<CSkinTangent *> CModelList<CSkinTangent>::s_Vid;     // 0xc51fb0
std::deque<CSkinnedOld *> CModelList<CSkinnedOld>::s_Vid;       // 0xd06068

// The vertex and index buffers of the models in video memory: static
// members of a template too (their destructors are guarded).
template <class T> class CModelBuffers {
public:
    static GVertexBuffer s_VB;
    static GIndexBuffer s_IB;
};

GVertexBuffer CModelBuffers<CModel>::s_VB;                   // 0xc51f88
GIndexBuffer CModelBuffers<CModel>::s_IB;                    // 0xc51910
#define g_ModelVB CModelBuffers<CModel>::s_VB
#define g_ModelIB CModelBuffers<CModel>::s_IB

CModel *g_ModelList;                                         // 0xc51fa4
int g_LoadFlags;                                             // 0xc51fa8
int g_LoadMask = -1;                                         // 0x64c1b0
int g_ModelDetail = 0x10000;                                 // 0x64c1b4 (?)
int g_LodScale;                                              // 0xd061fc
int g_ModelLight = -1;                                       // 0xd06218
int g_d06284;                                             // 0xd06284
int g_NoShadowMask;                                          // 0xc51f7c
int g_NumVB;                                                 // 0xd061f8
int g_NumMaterials;                                          // 0xd06280
int g_VBSize;                                                // 0xd06288
int g_IBSize;                                                // 0xd0628c
int g_ModelCount;                                            // 0xd06060
GHWCAPS g_ModelCaps;                                         // 0xc51888
int g_ShaderOff[4];                                          // 0xc518d0
int *g_ModelIds;                                             // 0xc51928
int g_ModelMemUsed;                                          // 0xc5192c
unsigned int g_NumModelIds;                                  // 0xc52010
GPMMATERIAL g_Materials[0x1000];                             // 0xc52018
IUnknown *g_unkd06018[2];                                    // 0xd06018
IUnknown *g_unkd06200[2];                                    // 0xd06200
MODELVB g_VBs[64];                                           // 0xc51930
char g_ModelText[0x100];                                     // 0xd06098
extern DWORD g_VShadere0c938;                                // 0xe0c938 (vshaders.cpp)
extern DWORD g_VShadere088f8[2];                             // 0xe088f8 (vshaders.cpp)

// 0x510c90: frees the data of the model and takes it out of the list.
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
    if (bufd8)
        fmem_Free(bufd8);
    verts = 0;
    bufcc = 0;
    bufc4 = 0;
    bufd0 = 0;
    bufbc = 0;
    bufd8 = 0;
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

// 0x511b10 (near: registers; retail keeps a in ecx): the counts of the
// records of the surfaces of the objects
// that have indices: with the flag +0x0c not set in *a, set in *b.
void CModel::CountRecords(int *a, int *b)
{
    GPMOBJ *o;
    int i, j, k;
    GPMRECLIST *l;
    char *r;

    *a = 0;
    *b = 0;
    for (i = 0; i < numobjs; i++) {
        o = objs[i];
        if (!o)
            continue;
        if (unknownf8) {
            if (unknownfc != 3)
                continue;
            l = *o->reclist;
            r = l->a;
            for (k = 0; k < l->numa; k++) {
                if (GPMREC_COUNT(r)) {
                    if (GPMREC_FLAG(r))
                        (*b)++;
                    else
                        (*a)++;
                }
                r += 0x30 + GPMREC_COUNT(r) * 2;
            }
        } else {
            for (j = 0; j < o->numgroups; j++) {
                l = *(GPMRECLIST **)(o->groups + j * 0x48);
                r = l->a;
                for (k = 0; k < l->numa; k++) {
                    if (GPMREC_COUNT(r))
                        (*(GPMREC_FLAG(r) ? b : a))++;
                    r += 0x28 + GPMREC_COUNT(r) * 2;
                }
                r = l->b;
                for (k = 0; k < l->numb; k++) {
                    if (GPMREC_COUNT(r))
                        (*(GPMREC_FLAG(r) ? b : a))++;
                    r += 0x28 + GPMREC_COUNT(r) * 2;
                }
            }
        }
    }
}

// 0x511c50 (near: retail stores mat before it loads tex for the second
// material): makes the vertex and index buffers of the surfaces again (the
// memory of the vertex buffers in id[1]) and loads the textures and the
// materials of the surfaces.
void CModel::Restore()
{
    int mem;
    int i, j, k;
    GPMOBJ *o;
    char *e;
    char *x;
    char *y;
    char *vb;
    char *ib;
    unsigned char env;
    GPMSURF *surf;

    mem = 0;
    for (i = 0; i < numobjs; i++) {
        o = objs[i];
        if (!o)
            continue;
        for (k = 0; k < o->numdescs; k++) {
            e = o->descs + k * 0x98;
            if (unknownf8)
                MakeSurfBuffers((GPMSURFDESC *)e);
            else
                MakeSurfBuffers2((GPMSURFDESC *)e);
            x = 0;
            y = 0;
            if (*(char **)(e + 0x74))
                x = *(char **)(e + 0x74);
            env = e[0x3d];
            if (env)
                y = *(char **)(e + 0x98 + 0x74);
            vb = x ? *(char **)(x + 0x2c) : 0;
            ib = y ? *(char **)(y + 0x30) : 0;
            if (vb)
                mem += *(int *)(vb + 0x24);
            if (ib)
                mem += *(int *)(ib + 0x24);
            if (env)
                k++;
        }
        if (o->numsurf) {
            for (j = 0; j < o->numsurf; j++) {
                surf = &o->surf[j];
                surf->tex = LoadTexture(*(char **)(surf->texinfo + 0x74) + 0x10, 0, 0x40001);
                surf->mat = Ghw_NewMaterial(surf->tex, 0x406);
                surf->mat2 = Ghw_CreateMaterial(surf->tex, 0x632);
            }
        }
    }
    id[1] = mem;
}

// 0x511de0: releases the textures and the materials of the model.
void CModel::Release()
{
    GPMOBJ *o;
    GPMSURF *surf;
    int i, j;

    for (i = 0; i < numobjs; i++) {
        o = objs[i];
        if (o && o->numsurf) {
            for (j = 0; j < o->numsurf; j++) {
                surf = &o->surf[j];
                if (surf->mat2)
                    Ghw_DestroyMaterial(surf->mat2);
                if (surf->mat)
                    Ghw_DestroyMaterial(surf->mat);
                if (surf->tex)
                    Ghw_DestroyTexture(surf->tex);
                surf->mat2 = 0;
                surf->mat = 0;
                surf->tex = 0;
            }
        }
    }
}

// 0x511eb0: starts the animation id of the model.
void CModel::SetAnim(int a, int b, int c, int d, int e, int arg, int id)
{
    if (animid[0] == id) {
        anim[0].a = a;
        anim[0].b = b;
        anim[0].c = c;
        anim[0].d = d;
        anim[0].e = e;
        if (id == 1)
            anim[0].loop = 1;
        else if (id == 2)
            anim[0].loop = 0;
    }
    if (animid[1] == id) {
        anim[1].a = a;
        anim[1].b = b;
        anim[1].c = c;
        anim[1].d = d;
        anim[1].e = e;
        if (id == 1)
            anim[1].loop = 1;
        else if (id == 2)
            anim[1].loop = 0;
    }
    animarg = arg;
    animtime = (int)verts;
}

// 0x511f70 (near: retail loads numparts again after the test): reports the models without bounding data and the models
// with ladder volumes (into a text that nothing shows).
void ReportModels(void)
{
    CModel *m;
    GPMPART *part;
    int *face;
    int i, j;
    int n;

    for (m = g_ModelList; m; m = m->next) {
        if (!m->mesh->bounds)
            sprintf(g_ModelText, "'%s' has no bounding data\n", m->name);
    }
    for (m = g_ModelList; m; m = m->next) {
        if (m->mesh->numparts) {
            part = m->mesh->parts;
            n = 0;
            for (i = 0; i < m->mesh->numparts; i++, part++) {
                face = (int *)part->volumes;
                for (j = 0; j < part->numvolumes; j++, face += 0x18) {
                    if (*face == 4)
                        n++;
                }
            }
            if (n)
                sprintf(g_ModelText, "'%s' has %d ladder volume(s)\n", m->name, n);
        }
    }
}

// 0x512020: the list of the ids of the models that are not copies.
void MakeModelIds(void)
{
    CModel *m;
    int n = 0;
    int i;

    for (m = g_ModelList; m; m = m->next) {
        if (!m->copy)
            n++;
    }
    g_NumModelIds = n;
    g_ModelMemUsed = n;
    g_ModelIds = (int *)fmem_Alloc(n * 4, 16, 0);
    memset(g_ModelIds, 0, g_ModelMemUsed * 4);
    i = 0;
    for (m = g_ModelList; m; m = m->next) {
        if (!m->copy)
            g_ModelIds[i++] = m->id[0] + m->id[1] + m->id[2] + m->id[3];
    }
}

// The vertex buffers of the lists of the models of each kind (below
// PrintVBStats, in the order of retail).
void CreateModelVB(IDirect3DVertexBuffer8 **bufs, std::deque<CSegmented1 *> *list, int mem);   // 0x513240
void CreateModelVB(IDirect3DVertexBuffer8 **bufs, std::deque<CSegmented2 *> *list, int mem);   // 0x513780
void CreateModelVB(IDirect3DVertexBuffer8 **bufs, std::deque<CSegTangent *> *list, int mem);   // 0x512c00
void CreateModelVB(IDirect3DVertexBuffer8 **bufs, std::deque<CSkinned *> *list, int mem);      // 0x5141d0
void CreateModelVB(IDirect3DVertexBuffer8 **bufs, std::deque<CSkinTangent *> *list, int mem);  // 0x514710
void CreateModelVB(IDirect3DVertexBuffer8 **bufs, std::deque<CSkinnedOld *> *list, int mem);   // 0x513ca0

// The model m into the list of its kind: the list in system memory when
// the model wants it (1), the list in video memory (2); a model whose two
// wishes are not the same goes into both.
#define ADDMODEL(T) \
    if (m->animid[1] == 1) \
        CModelList<T>::s_Sys.push_back((T *&)m); \
    if (m->animid[1] == 2) \
        CModelList<T>::s_Vid.push_back((T *&)m); \
    if (m->animid[0] != m->animid[1]) { \
        if (m->animid[0] == 1) \
            CModelList<T>::s_Sys.push_back((T *&)m); \
        if (m->animid[0] == 2) \
            CModelList<T>::s_Vid.push_back((T *&)m); \
    }

// 0x5120c0 (near: the registers of the inline push_back; retail keeps the end
// of the block in ebx): puts each model into the list of its kind and
// reports the counts of the lists. The inline budget of VC6 runs out: the
// last push_back calls are calls of the COMDAT 0x518c10.
extern "C" void ReportModelCount(void)
{
    CModel *m;

    for (m = g_ModelList; m; m = m->next) {
        if (m->frame || m->drawn)
            continue;
        if (m->unknownf8) {
            if (m->unknownfc == 3) {
                if (m->bufd0 && g_ShaderOff[0]) {
                    ADDMODEL(CSkinTangent)
                } else {
                    ADDMODEL(CSkinned)
                }
            } else {
                ADDMODEL(CSkinnedOld)
            }
        } else {
            if (m->bufd0 && g_ShaderOff[0]) {
                ADDMODEL(CSegTangent)
            } else if (*(int *)((char *)m + 0x104)) {
                ADDMODEL(CSegmented2)
            } else {
                ADDMODEL(CSegmented1)
            }
        }
    }
    sprintf(g_ModelText, "Model Count - Vid Segmented1:  %ld\n", CModelList<CSegmented1>::s_Vid.size());
    sprintf(g_ModelText, "Model Count - Vid Segmented2:  %ld\n", CModelList<CSegmented2>::s_Vid.size());
    sprintf(g_ModelText, "Model Count - Vid SegTangent:  %ld\n", CModelList<CSegTangent>::s_Vid.size());
    sprintf(g_ModelText, "Model Count - Vid Skinned:     %ld\n", CModelList<CSkinned>::s_Vid.size());
    sprintf(g_ModelText, "Model Count - Vid SkinTangent: %ld\n", CModelList<CSkinTangent>::s_Vid.size());
    sprintf(g_ModelText, "Model Count - Vid Skinned Old: %ld\n", CModelList<CSkinnedOld>::s_Vid.size());
    sprintf(g_ModelText, "Model Count - Sys Segmented1:  %ld\n", CModelList<CSegmented1>::s_Sys.size());
    sprintf(g_ModelText, "Model Count - Sys Segmented2:  %ld\n", CModelList<CSegmented2>::s_Sys.size());
    sprintf(g_ModelText, "Model Count - Sys SegTangent:  %ld\n", CModelList<CSegTangent>::s_Sys.size());
    sprintf(g_ModelText, "Model Count - Sys Skinned:     %ld\n", CModelList<CSkinned>::s_Sys.size());
    sprintf(g_ModelText, "Model Count - Sys SkinTangent: %ld\n", CModelList<CSkinTangent>::s_Sys.size());
    sprintf(g_ModelText, "Model Count - Sys Skinned Old: %ld\n", CModelList<CSkinnedOld>::s_Sys.size());
}

// 0x512b00: the counts of the models (in video memory, then in system
// memory) and the memory of the vertex buffers.
void PrintVBStats(void)
{
    int total;
    int i;

    ReportModelCount();
    CreateModelVB(0, &CModelList<CSegmented1>::s_Vid, 2);
    CreateModelVB(0, &CModelList<CSegmented2>::s_Vid, 2);
    CreateModelVB(0, &CModelList<CSegTangent>::s_Vid, 2);
    CreateModelVB(0, &CModelList<CSkinned>::s_Vid, 2);
    CreateModelVB(0, &CModelList<CSkinTangent>::s_Vid, 2);
    CreateModelVB(0, &CModelList<CSkinnedOld>::s_Vid, 2);
    CreateModelVB(0, &CModelList<CSegmented1>::s_Sys, 1);
    CreateModelVB(0, &CModelList<CSegmented2>::s_Sys, 1);
    CreateModelVB(0, &CModelList<CSegTangent>::s_Sys, 1);
    CreateModelVB(0, &CModelList<CSkinned>::s_Sys, 1);
    CreateModelVB(0, &CModelList<CSkinTangent>::s_Sys, 1);
    CreateModelVB(0, &CModelList<CSkinnedOld>::s_Sys, 1);
    total = 0;
    for (i = 0; i < g_NumVB; i++)
        total += g_VBs[i].size;
    sprintf(g_ModelText, "Total VB Usage: %3.2fMb\n", total * (1.0f / 1048576.0f));
}

// The vertex of a model in its file (0x28 bytes) and its tangent
// (0x18 bytes).
struct GPMVERT {
    int v[10];
};
struct GPMTANGENT {
    int v[6];
};
struct GPMVERT32 {
    int v[8];
};
struct GPMVERT56 {
    int v[14];
};

// 0x512c00: the vertex buffers of the models of the list (SegTangent, 0x40
// bytes for each vertex: the vertex and its tangent): the models go into
// one buffer until it has 0x7fff vertices. bufs: the vertex and the index
// buffer to use, or 0 to make them (mem 1: in system memory, 2: in video
// memory).
void CreateModelVB(IDirect3DVertexBuffer8 **bufs, std::deque<CSegTangent *> *list, int mem)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    CModel *m;
    int nverts, ninds;
    std::deque<CSegTangent *> batch;
    IDirect3DIndexBuffer8 *ib;
    IDirect3DVertexBuffer8 *vb;
    GPMTANGENT *tan;
    DWORD pool, usage;
    GPMVERT *src;
    unsigned short *idata;
    int n;
    unsigned char *vdata;
    int hastan;
    unsigned char *dst;
    int i;
    MODELVB *e;

    switch (mem) {
    case 0:
        return;
    case 1:
        usage = D3DUSAGE_WRITEONLY | D3DUSAGE_SOFTWAREPROCESSING;
        pool = D3DPOOL_SYSTEMMEM;
        break;
    case 2:
        usage = D3DUSAGE_WRITEONLY;
        pool = D3DPOOL_DEFAULT;
        break;
    }
    while (list->size()) {
        nverts = 0;
        ninds = 0;
        while (list->size()) {
            if ((*(CModel **)&list->front())->numverts + nverts >= 0x7fff)
                break;
            m = (CModel *)list->front();
            list->pop_front();
            batch.push_back((CSegTangent *&)m);
            nverts += m->numverts;
            ninds += m->numindices;
            m->frame = 1;
        }
        if (batch.size()) {
            if (bufs) {
                vb = bufs[0];
                ib = (IDirect3DIndexBuffer8 *)bufs[1];
            } else {
                vb = 0;
                if (dev->CreateVertexBuffer(nverts * 64, usage, 0, (D3DPOOL)pool, &vb) < 0)
                    return;
                ib = 0;
                if (dev->CreateIndexBuffer(ninds * 2, usage, D3DFMT_INDEX16, (D3DPOOL)pool, &ib) < 0)
                    return;
                e = &g_VBs[g_NumVB];
                e->vb = vb;
                e->ib = ib;
                e->size = nverts * 64;
                e->isize = ninds * 2;
                e->vid = mem == 2;
                e->kind = 2;
                g_NumVB++;
                sprintf(g_ModelText, "Created VB - SegTangent: %ld models  (%ldk)  v =%5ld i =%5ld\n",
                    batch.size(), (nverts * 64) >> 10, nverts, ninds);
            }
            if (vb->Lock(0, 0, &vdata, 0) >= 0) {
                if (ib->Lock(0, 0, (BYTE **)&idata, 0) >= 0) {
                    nverts = 0;
                    ninds = 0;
                    while (batch.size()) {
                        m = (CModel *)batch.front();
                        batch.pop_front();
                        src = (GPMVERT *)m->verts;
                        tan = (GPMTANGENT *)((char *)m->bufd0 + 0x10);
                        dst = vdata + nverts * 64;
                        hastan = m->bufd0 != 0;
                        for (i = 0; i < m->numverts; i++) {
                            *(GPMVERT *)dst = *src;
                            if (hastan)
                                *(GPMTANGENT *)(dst + 0x28) = *tan;
                            else
                                memset(dst + 0x28, 0, sizeof(GPMTANGENT));
                            src++;
                            tan++;
                            dst += 0x40;
                        }
                        m->GetIndices(idata + ninds, &n);
                        m->SetAnim((int)vb, nverts, (int)ib, ninds, 0x40, g_VShadere0c938, mem);
                        nverts += m->numverts;
                        ninds += n;
                    }
                    ib->Unlock();
                }
                vb->Unlock();
            }
        }
    }
}

// 0x513240: as the SegTangent list (Segmented1, 0x20 bytes for each vertex: the first 0x20 bytes of the vertex of the file).
void CreateModelVB(IDirect3DVertexBuffer8 **bufs, std::deque<CSegmented1 *> *list, int mem)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    CModel *m;
    int nverts, ninds;
    std::deque<CSegmented1 *> batch;
    IDirect3DIndexBuffer8 *ib;
    IDirect3DVertexBuffer8 *vb;
    DWORD pool, usage;
    GPMVERT *src;
    unsigned short *idata;
    int n;
    unsigned char *vdata;
    GPMVERT32 *dst;
    int i;
    MODELVB *e;

    switch (mem) {
    case 0:
        return;
    case 1:
        usage = D3DUSAGE_WRITEONLY | D3DUSAGE_SOFTWAREPROCESSING;
        pool = D3DPOOL_SYSTEMMEM;
        break;
    case 2:
        usage = D3DUSAGE_WRITEONLY;
        pool = D3DPOOL_DEFAULT;
        break;
    }
    while (list->size()) {
        nverts = 0;
        ninds = 0;
        while (list->size()) {
            if ((*(CModel **)&list->front())->numverts + nverts >= 0x7fff)
                break;
            m = (CModel *)list->front();
            list->pop_front();
            batch.push_back((CSegmented1 *&)m);
            nverts += m->numverts;
            ninds += m->numindices;
            m->frame = 1;
        }
        if (batch.size()) {
            if (bufs) {
                vb = bufs[0];
                ib = (IDirect3DIndexBuffer8 *)bufs[1];
            } else {
                vb = 0;
                if (dev->CreateVertexBuffer(nverts * 32, usage, 0, (D3DPOOL)pool, &vb) < 0)
                    return;
                ib = 0;
                if (dev->CreateIndexBuffer(ninds * 2, usage, D3DFMT_INDEX16, (D3DPOOL)pool, &ib) < 0)
                    return;
                e = &g_VBs[g_NumVB];
                e->vb = vb;
                e->ib = ib;
                e->size = nverts * 32;
                e->isize = ninds * 2;
                e->vid = mem == 2;
                e->kind = 1;
                g_NumVB++;
                sprintf(g_ModelText, "Created VB - Segmented1: %ld models  (%ldk)  v =%5ld i =%5ld\n",
                    batch.size(), (nverts * 32) >> 10, nverts, ninds);
            }
            if (vb->Lock(0, 0, &vdata, 0) >= 0) {
                if (ib->Lock(0, 0, (BYTE **)&idata, 0) >= 0) {
                    nverts = 0;
                    ninds = 0;
                    while (batch.size()) {
                        m = (CModel *)batch.front();
                        batch.pop_front();
                        src = (GPMVERT *)m->verts;
                        dst = (GPMVERT32 *)(vdata + nverts * 32);
                        for (i = 0; i < m->numverts; i++) {
                            *dst = *(GPMVERT32 *)src;
                            src++;
                            dst++;
                        }
                        m->GetIndices(idata + ninds, &n);
                        m->SetAnim((int)vb, nverts, (int)ib, ninds, 0x20, 0x112, mem);
                        nverts += m->numverts;
                        ninds += n;
                    }
                    ib->Unlock();
                }
                vb->Unlock();
            }
        }
    }
}

// 0x513780: as the SegTangent list (Segmented2, 0x28 bytes for each vertex: the vertices of the file).
void CreateModelVB(IDirect3DVertexBuffer8 **bufs, std::deque<CSegmented2 *> *list, int mem)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    CModel *m;
    int nverts, ninds;
    std::deque<CSegmented2 *> batch;
    IDirect3DIndexBuffer8 *ib;
    IDirect3DVertexBuffer8 *vb;
    DWORD pool, usage;
    unsigned short *idata;
    int n;
    unsigned char *vdata;
    MODELVB *e;

    switch (mem) {
    case 0:
        return;
    case 1:
        usage = D3DUSAGE_WRITEONLY | D3DUSAGE_SOFTWAREPROCESSING;
        pool = D3DPOOL_SYSTEMMEM;
        break;
    case 2:
        usage = D3DUSAGE_WRITEONLY;
        pool = D3DPOOL_DEFAULT;
        break;
    }
    while (list->size()) {
        nverts = 0;
        ninds = 0;
        while (list->size()) {
            if ((*(CModel **)&list->front())->numverts + nverts >= 0x7fff)
                break;
            m = (CModel *)list->front();
            list->pop_front();
            batch.push_back((CSegmented2 *&)m);
            nverts += m->numverts;
            ninds += m->numindices;
            m->frame = 1;
        }
        if (batch.size()) {
            if (bufs) {
                vb = bufs[0];
                ib = (IDirect3DIndexBuffer8 *)bufs[1];
            } else {
                vb = 0;
                if (dev->CreateVertexBuffer(nverts * 40, usage, 0, (D3DPOOL)pool, &vb) < 0)
                    return;
                ib = 0;
                if (dev->CreateIndexBuffer(ninds * 2, usage, D3DFMT_INDEX16, (D3DPOOL)pool, &ib) < 0)
                    return;
                e = &g_VBs[g_NumVB];
                e->vb = vb;
                e->ib = ib;
                e->size = nverts * 40;
                e->isize = ninds * 2;
                e->vid = mem == 2;
                e->kind = 1;
                g_NumVB++;
                sprintf(g_ModelText, "Created VB - Segmented2: %ld models  (%ldk)  v =%5ld i =%5ld\n",
                    batch.size(), (nverts * 40) >> 10, nverts, ninds);
            }
            if (vb->Lock(0, 0, &vdata, 0) >= 0) {
                if (ib->Lock(0, 0, (BYTE **)&idata, 0) >= 0) {
                    nverts = 0;
                    ninds = 0;
                    while (batch.size()) {
                        m = (CModel *)batch.front();
                        batch.pop_front();
                        memcpy(vdata + nverts * 40, m->verts, m->numverts * 40);
                        m->GetIndices(idata + ninds, &n);
                        m->SetAnim((int)vb, nverts, (int)ib, ninds, 0x28, 0x212, mem);
                        nverts += m->numverts;
                        ninds += n;
                    }
                    ib->Unlock();
                }
                vb->Unlock();
            }
        }
    }
}

// 0x513ca0: as the SegTangent list (Skinned OLD, 0x2c bytes for each vertex; always in system memory).
void CreateModelVB(IDirect3DVertexBuffer8 **bufs, std::deque<CSkinnedOld *> *list, int mem)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    CModel *m;
    int nverts, ninds;
    std::deque<CSkinnedOld *> batch;
    IDirect3DIndexBuffer8 *ib;
    IDirect3DVertexBuffer8 *vb;
    DWORD pool, usage;
    unsigned short *idata;
    int n;
    unsigned char *vdata;
    MODELVB *e;

    switch (mem) {
    case 0:
        return;
    case 1:
        usage = D3DUSAGE_WRITEONLY | D3DUSAGE_SOFTWAREPROCESSING;
        pool = D3DPOOL_SYSTEMMEM;
        break;
    case 2:
        usage = D3DUSAGE_WRITEONLY | D3DUSAGE_SOFTWAREPROCESSING;
        pool = D3DPOOL_SYSTEMMEM;
        break;
    }
    while (list->size()) {
        nverts = 0;
        ninds = 0;
        while (list->size()) {
            if ((*(CModel **)&list->front())->numverts + nverts >= 0x7fff)
                break;
            m = (CModel *)list->front();
            list->pop_front();
            batch.push_back((CSkinnedOld *&)m);
            nverts += m->numverts;
            ninds += m->numindices;
            m->frame = 1;
        }
        if (batch.size()) {
            if (bufs) {
                vb = bufs[0];
                ib = (IDirect3DIndexBuffer8 *)bufs[1];
            } else {
                vb = 0;
                if (dev->CreateVertexBuffer(nverts * 44, usage, 0, (D3DPOOL)pool, &vb) < 0)
                    return;
                ib = 0;
                if (dev->CreateIndexBuffer(ninds * 2, usage, D3DFMT_INDEX16, (D3DPOOL)pool, &ib) < 0)
                    return;
                e = &g_VBs[g_NumVB];
                e->vb = vb;
                e->ib = ib;
                e->size = nverts * 44;
                e->isize = ninds * 2;
                e->vid = mem == 2;
                e->kind = 3;
                g_NumVB++;
                sprintf(g_ModelText, "Created VB - Skinned OLD: %ld models  (%ldk)  v =%5ld i =%5ld\n",
                    batch.size(), (nverts * 44) >> 10, nverts, ninds);
            }
            if (vb->Lock(0, 0, &vdata, 0) >= 0) {
                if (ib->Lock(0, 0, (BYTE **)&idata, 0) >= 0) {
                    nverts = 0;
                    ninds = 0;
                    while (batch.size()) {
                        m = (CModel *)batch.front();
                        batch.pop_front();
                        memcpy(vdata + nverts * 44, m->verts, m->numverts * 44);
                        m->GetIndices(idata + ninds, &n);
                        m->SetAnim((int)vb, nverts, (int)ib, ninds, 0x2c, 0x216, mem);
                        nverts += m->numverts;
                        ninds += n;
                    }
                    ib->Unlock();
                }
                vb->Unlock();
            }
        }
    }
}

// 0x5141d0: as the SegTangent list (Skinned, 0x38 bytes for each vertex).
void CreateModelVB(IDirect3DVertexBuffer8 **bufs, std::deque<CSkinned *> *list, int mem)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    CModel *m;
    int nverts, ninds;
    std::deque<CSkinned *> batch;
    IDirect3DIndexBuffer8 *ib;
    IDirect3DVertexBuffer8 *vb;
    DWORD pool, usage;
    unsigned short *idata;
    int n;
    unsigned char *vdata;
    MODELVB *e;

    switch (mem) {
    case 0:
        return;
    case 1:
        usage = D3DUSAGE_SOFTWAREPROCESSING;
        pool = D3DPOOL_SYSTEMMEM;
        break;
    case 2:
        usage = D3DUSAGE_WRITEONLY;
        pool = D3DPOOL_DEFAULT;
        break;
    }
    while (list->size()) {
        nverts = 0;
        ninds = 0;
        while (list->size()) {
            if ((*(CModel **)&list->front())->numverts + nverts >= 0x7fff)
                break;
            m = (CModel *)list->front();
            list->pop_front();
            batch.push_back((CSkinned *&)m);
            nverts += m->numverts;
            ninds += m->numindices;
            m->frame = 1;
        }
        if (batch.size()) {
            if (bufs) {
                vb = bufs[0];
                ib = (IDirect3DIndexBuffer8 *)bufs[1];
            } else {
                vb = 0;
                if (dev->CreateVertexBuffer(nverts * 56, usage, 0, (D3DPOOL)pool, &vb) < 0)
                    return;
                ib = 0;
                if (dev->CreateIndexBuffer(ninds * 2, usage, D3DFMT_INDEX16, (D3DPOOL)pool, &ib) < 0)
                    return;
                e = &g_VBs[g_NumVB];
                e->vb = vb;
                e->ib = ib;
                e->size = nverts * 56;
                e->isize = ninds * 2;
                e->vid = mem == 2;
                e->kind = 4;
                g_NumVB++;
                sprintf(g_ModelText, "Created VB - Skinned: %ld models  (%ldk)  v =%5ld i =%5ld\n",
                    batch.size(), (nverts * 56) >> 10, nverts, ninds);
            }
            if (vb->Lock(0, 0, &vdata, 0) >= 0) {
                if (ib->Lock(0, 0, (BYTE **)&idata, 0) >= 0) {
                    nverts = 0;
                    ninds = 0;
                    while (batch.size()) {
                        m = (CModel *)batch.front();
                        batch.pop_front();
                        memcpy(vdata + nverts * 56, m->verts, m->numverts * 56);
                        m->GetIndices(idata + ninds, &n);
                        m->SetAnim((int)vb, nverts, (int)ib, ninds, 0x38, g_VShadere088f8[0], mem);
                        nverts += m->numverts;
                        ninds += n;
                    }
                    ib->Unlock();
                }
                vb->Unlock();
            }
        }
    }
}

// 0x514710: as the SegTangent list (SkinnedTangent, 0x50 bytes for each vertex: the vertex (0x38 bytes) and its tangent).
void CreateModelVB(IDirect3DVertexBuffer8 **bufs, std::deque<CSkinTangent *> *list, int mem)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    CModel *m;
    int nverts, ninds;
    std::deque<CSkinTangent *> batch;
    IDirect3DIndexBuffer8 *ib;
    IDirect3DVertexBuffer8 *vb;
    GPMTANGENT *tan;
    DWORD pool, usage;
    GPMVERT56 *src;
    unsigned short *idata;
    int n;
    unsigned char *vdata;
    unsigned char *dst;
    int i;
    MODELVB *e;

    switch (mem) {
    case 0:
        return;
    case 1:
        usage = D3DUSAGE_WRITEONLY | D3DUSAGE_SOFTWAREPROCESSING;
        pool = D3DPOOL_SYSTEMMEM;
        break;
    case 2:
        usage = D3DUSAGE_WRITEONLY;
        pool = D3DPOOL_DEFAULT;
        break;
    }
    while (list->size()) {
        nverts = 0;
        ninds = 0;
        while (list->size()) {
            if ((*(CModel **)&list->front())->numverts + nverts >= 0x7fff)
                break;
            m = (CModel *)list->front();
            list->pop_front();
            batch.push_back((CSkinTangent *&)m);
            nverts += m->numverts;
            ninds += m->numindices;
            m->frame = 1;
        }
        if (batch.size()) {
            if (bufs) {
                vb = bufs[0];
                ib = (IDirect3DIndexBuffer8 *)bufs[1];
            } else {
                vb = 0;
                if (dev->CreateVertexBuffer(nverts * 80, usage, 0, (D3DPOOL)pool, &vb) < 0)
                    return;
                ib = 0;
                if (dev->CreateIndexBuffer(ninds * 2, usage, D3DFMT_INDEX16, (D3DPOOL)pool, &ib) < 0)
                    return;
                e = &g_VBs[g_NumVB];
                e->vb = vb;
                e->ib = ib;
                e->size = nverts * 80;
                e->isize = ninds * 2;
                e->vid = mem == 2;
                e->kind = 5;
                g_NumVB++;
                sprintf(g_ModelText, "Created VB - SkinnedTangent: %ld models  (%ldk)  v =%5ld i =%5ld\n",
                    batch.size(), (nverts * 80) >> 10, nverts, ninds);
            }
            if (vb->Lock(0, 0, &vdata, 0) >= 0) {
                if (ib->Lock(0, 0, (BYTE **)&idata, 0) >= 0) {
                    nverts = 0;
                    ninds = 0;
                    while (batch.size()) {
                        m = (CModel *)batch.front();
                        batch.pop_front();
                        tan = (GPMTANGENT *)((char *)m->bufd0 + 0x10);
                        src = (GPMVERT56 *)m->verts;
                        dst = vdata + nverts * 80;
                        for (i = 0; i < m->numverts; i++) {
                            *(GPMVERT56 *)dst = *src;
                            *(GPMTANGENT *)(dst + 0x38) = *tan;
                            src++;
                            tan++;
                            dst += 0x50;
                        }
                        m->GetIndices(idata + ninds, &n);
                        m->SetAnim((int)vb, nverts, (int)ib, ninds, 0x50, g_VShadere088f8[1], mem);
                        nverts += m->numverts;
                        ninds += n;
                    }
                    ib->Unlock();
                }
                vb->Unlock();
            }
        }
    }
}

// 0x514c80: releases the vertex and index buffers of the models.
void FreeModelLists(void)
{
    int i;

    for (i = g_NumVB - 1; i >= 0; i--) {
        if (g_VBs[i].vb)
            g_VBs[i].vb->Release();
        g_VBs[i].vb = 0;
        if (g_VBs[i].ib)
            g_VBs[i].ib->Release();
        g_VBs[i].ib = 0;
    }
    g_NumVB = 0;
    if (g_unkd06018[0])
        g_unkd06018[0]->Release();
    if (g_unkd06018[1])
        g_unkd06018[1]->Release();
    if (g_unkd06200[0])
        g_unkd06200[0]->Release();
    if (g_unkd06200[1])
        g_unkd06200[1]->Release();
    g_unkd06018[0] = 0;
    g_unkd06018[1] = 0;
    g_unkd06200[0] = 0;
    g_unkd06200[1] = 0;
    g_ModelIB.Free();
    g_ModelVB.Free();
}

// 0x514d40
void GetIdList(int **list, unsigned int *count)
{
    if (list)
        *list = g_ModelIds;
    if (count)
        *count = g_NumModelIds;
}

// 0x514d70: reads the mesh of the model from the open file: its header,
// then its data (the sum of its bytes into id[2]); sets the lists in the
// data and the bounds of each part from its volumes.
GPMMESH *CModel::ReadMesh()
{
    GPMMESH *m;
    int i, j, n;
    GPMPART *part;
    GPMVOLUME *v;
    unsigned char *p;
    char *q;

    m = (GPMMESH *)operator new(0x88);
    file_ReadEx(m, 0x88);
    m->data = fmem_AllocAlign(m->size, 16, 0, "GPM CModel", 0xaaaa);
    if (!m->data)
        return 0;
    file_ReadEx(m->data, m->size);
    n = 0;
    p = (unsigned char *)m->data;
    for (i = m->size; i > 0; i--)
        n += *p++;
    id[2] = n;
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
    for (i = 0; i < m->numparts; i++) {
        part = &m->parts[i];
        for (j = 0; j < part->numvolumes; j++) {
            v = &part->volumes[j];
            if (v->box[0] < part->box[0])
                part->box[0] = v->box[0];
            if (v->box[2] < part->box[2])
                part->box[2] = v->box[2];
            if (v->box[4] < part->box[4])
                part->box[4] = v->box[4];
            if (v->box[1] > part->box[1])
                part->box[1] = v->box[1];
            if (v->box[3] > part->box[3])
                part->box[3] = v->box[3];
            if (v->box[5] > part->box[5])
                part->box[5] = v->box[5];
        }
    }
    return m;
}

// An occluder of a model (0x3c bytes; CModel+0xd4 of them after the
// mesh in the file): its centre, its radius, its points and the radius of
// its thinnest side over the radius.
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
    float ratio;                                // +0x2c
    char unknown30[0x3c - 0x30];
};

// 0x514fb0 (near: the float schedule): reads the occluders of the model
// from the open file (their
// records, then their lists) and finds the centre and the radii of each.
// Retail bug: the copy of the records is not freed when the allocation
// fails.
GPMOCC *CModel::ReadOccluders()
{
    GPMOCC *tmp;
    GPMOCC *occ;
    GPMOCC *o;
    int size, total;
    int i, j, n;
    char *p;
    float *v;
    float sx, sy, sz;
    float r, a, b, c;
    float inv;
    float dx, dy, dz;
    float dx2, dy2, dz2, yz;
    float d;

    tmp = (GPMOCC *)operator new(unknownd4 * sizeof(GPMOCC));
    size = unknownd4 * sizeof(GPMOCC);
    file_ReadEx(tmp, size);
    total = size;
    for (i = unknownd4, o = tmp; i; i--, o++)
        total += o->num1c * 16 + (o->numpoints + o->num24) * 12;
    occ = (GPMOCC *)fmem_AllocAlign(total, 16, 0, "GPM OccData", 0xaaaa);
    if (!occ)
        return 0;
    memcpy(occ, tmp, size);
    p = (char *)occ + size;
    file_ReadEx(p, total - size);
    operator delete(tmp);
    for (i = 0, o = occ; i < unknownd4; i++, o++) {
        o->points = (float *)p;
        o->list20 = p + o->numpoints * 12;
        o->list28 = o->list20 + o->num1c * 16;
        p = o->list28 + o->num24 * 12;
    }
    for (i = 0, o = occ; i < unknownd4; i++, o++) {
        sx = sy = sz = 0.0f;
        r = 0;
        a = 0;
        b = 0;
        c = 0;
        n = 0;
        if (o->numpoints > 0) {
            v = o->points;
            for (j = o->numpoints; j; j--, v += 3) {
                sx += v[0];
                sy += v[1];
                sz += v[2];
            }
            n = o->numpoints;
        }
        inv = 1.0f / n;
        sx = inv * sx;
        sy = inv * sy;
        sz = inv * sz;
        if (o->numpoints > 0) {
            v = o->points;
            for (j = o->numpoints; j; j--, v += 3) {
                dx = v[0] - sx;
                dy = v[1] - sy;
                dz = v[2] - sz;
                dz2 = dz * dz;
                dy2 = dy * dy;
                yz = dy2 + dz2;
                dx2 = dx * dx;
                d = (float)sqrt(dx2 + yz);
                if (d > r)
                    r = d;
                d = (float)sqrt(yz);
                if (d > a)
                    a = d;
                d = (float)sqrt(dx2 + dz2);
                if (d > b)
                    b = d;
                d = (float)sqrt(dx2 + dy2);
                if (d > c)
                    c = d;
            }
        }
        o->cx = sx;
        o->cz = sz;
        o->cy = sy;
        o->radius = r;
        if (a < b && a < c)
            d = a;
        else if (b < a && b < c)
            d = b;
        else
            d = c;
        o->ratio = d / r;
    }
    return occ;
}

// A part of kind 2, 3 or 5 of a model (a portal or an occluder, 0x3c
// bytes; render.cpp's RPORTAL).
struct GPMPORTALFACE {
    unsigned char v;                            // +0x00, the first vertex
    unsigned char unknown01[2];
    unsigned char plane;                        // +0x03
    unsigned short edges[3];                    // +0x04: two vertices, bit 15 the direction
    short unknown0a;
};

struct GPMPORTAL {
    char unknown00[0x18];
    D3DXVECTOR3 *verts;                         // +0x18
    int unknown1c;
    D3DXVECTOR4 *planes;                        // +0x20
    int nfaces;                                 // +0x24
    GPMPORTALFACE *faces;                       // +0x28
};

// v moved by the matrix m.
#define GPM_POINT(r, m, v)                                                         \
    {                                                                              \
        (r).x = (m)->_21 * (v).y + (m)->_11 * (v).x + (m)->_31 * (v).z + (m)->_41; \
        (r).y = (m)->_22 * (v).y + (m)->_12 * (v).x + (m)->_32 * (v).z + (m)->_42; \
        (r).z = (m)->_13 * (v).x + (m)->_33 * (v).z + (m)->_23 * (v).y + (m)->_43; \
    }

// n turned by the matrix m.
#define GPM_DIR(r, m, n)                                                           \
    {                                                                              \
        (r).x = (m)->_31 * (n).z + (m)->_11 * (n).x + (m)->_21 * (n).y;            \
        (r).y = (m)->_32 * (n).z + (m)->_22 * (n).y + (m)->_12 * (n).x;            \
        (r).z = (m)->_13 * (n).x + (m)->_33 * (n).z + (m)->_23 * (n).y;            \
    }

// 0x515280: the planes of the part (a portal) of a model at m, seen from
// eye: back (nback) are the planes through the eye and each edge of the
// outline of the faces that face away from the eye; front (nfront) are
// the planes of the faces that face the eye, one for each plane.
// near: the x87 order.
void PortalPlanes(GPMPORTAL *part, D3DXMATRIX *m, D3DXVECTOR3 *eye, D3DXVECTOR4 *back, int *nback,
                  D3DXVECTOR4 *front, int *nfront)
{
    unsigned short fronts[0x80];
    unsigned short edges[0x80];
    GPMPORTALFACE *f;
    int nf;
    int ne;
    int k, c, q;
    unsigned short e;
    unsigned short code;
    D3DXVECTOR3 p, n, a, b, u, w, nrm;
    float len;

    nf = 0;
    ne = 0;
    for (k = 0, f = part->faces; k < part->nfaces; k++, f++) {
        GPM_POINT(p, m, part->verts[f->v]);
        GPM_DIR(n, m, part->planes[f->plane]);
        if ((p.x - eye->x) * n.x + (p.y - eye->y) * n.y + (p.z - eye->z) * n.z <= 0.0f) {
            for (c = 0; c < 3; c++) {
                e = f->edges[c];
                for (q = 0; q < ne; q++) {
                    if (!((edges[q] ^ e) & 0x7fff)) {
                        edges[q--] = edges[--ne];
                        break;
                    }
                }
                if (q >= ne)
                    edges[ne++] = e;
            }
        } else {
            code = (f->v << 8) + f->plane;
            for (q = 0; q < nf; q++) {
                if ((unsigned char)code == (unsigned char)fronts[q])
                    break;
            }
            if (q >= nf)
                fronts[nf++] = code;
        }
    }
    for (k = 0; k < ne; k++, back++) {
        e = edges[k];
        GPM_POINT(a, m, part->verts[e & 0xff]);
        GPM_POINT(b, m, part->verts[(e >> 8) & 0x7f]);
        u.x = b.x - a.x;
        u.y = b.y - a.y;
        u.z = b.z - a.z;
        w.x = eye->x - a.x;
        w.y = eye->y - a.y;
        w.z = eye->z - a.z;
        if (e & 0x8000)
            D3DXVec3Cross(&nrm, &u, &w);
        else
            D3DXVec3Cross(&nrm, &w, &u);
        len = D3DXVec3Length(&nrm);
        if (len != 0.0f) {
            len = 1.0f / len;
            nrm.x = len * nrm.x;
            nrm.y = len * nrm.y;
            nrm.z = len * nrm.z;
        } else {
            nrm.x = nrm.y = nrm.z = 0.0f;
        }
        back->x = nrm.x;
        back->y = nrm.y;
        back->z = nrm.z;
        back->w = -(nrm.z * a.z + nrm.y * a.y + nrm.x * a.x);
    }
    *nback = ne;
    for (k = 0; k < nf; k++, front++) {
        code = fronts[k];
        GPM_DIR(n, m, part->planes[code & 0xff]);
        GPM_POINT(p, m, part->verts[code >> 8]);
        front->x = n.x;
        front->y = n.y;
        front->z = n.z;
        front->w = -(n.z * p.z + n.y * p.y + n.x * p.x);
    }
    *nfront = nf;
}

#define I32(p, off) (*(int *)((char *)(p) + (off)))
#define U16(p, off) (*(unsigned short *)((char *)(p) + (off)))
#define U8(p, off) (*(unsigned char *)((char *)(p) + (off)))
#define PTR(p, off) (*(char **)((char *)(p) + (off)))

// 0x5157f0: reads an object (a level of detail) of the model from the open
// file: its header and its data (the sum of its bytes into id[3]); sets
// the lists in the data, the surfaces of the records and the counts of
// the indices.
// near: the registers.
GPMOBJ *CModel::ReadObject()
{
    GPMOBJ *o;
    char *q;
    char *r;
    char *rl;
    char *ent;
    char *g;
    char *d;
    char *t;
    unsigned char *p;
    int i, j, k, n;
    int total;
    int idx;

    o = (GPMOBJ *)operator new(0x88);
    file_ReadEx(o, 0x88);
    o->data = fmem_AllocAlign(I32(o, 0), 16, 0, "GPM RModel", 0xaaaa);
    if (!o->data)
        return 0;
    file_ReadEx(o->data, I32(o, 0));
    n = 0;
    p = (unsigned char *)o->data;
    for (i = I32(o, 0); i > 0; i--)
        n += *p++;
    id[3] = n;
    q = (char *)o->data;
    PTR(o, 0x1c) = q;
    q += I32(o, 0x18) * 12;
    o->groups = q;
    if (o->flags & 1) {
        if (unknownfc == 3) {
            rl = q + o->numgroups * 0x48;
            o->reclist = (GPMRECLIST **)rl;
            ent = rl + 0x1c;
            r = ent + I32(rl, 4) * 0x20;
            PTR(rl, 0) = ent;
            for (i = 0; i < I32(rl, 4); i++, ent += 0x20) {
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
            ent = rl + 0x1c;
            r = ent + I32(rl, 4) * 0x20;
            PTR(rl, 0) = ent;
            for (i = 0; i < I32(rl, 4); i++, ent += 0x20) {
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
        rl = (char *)o->reclist;
        for (i = 0; i < I32(rl, 4); i++) {
            ent = PTR(rl, 0) + i * 0x20;
            r = PTR(ent, 0);
            total = I32(ent, 4) + I32(ent, 0xc);
            for (k = 0; k < total; k++) {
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
        for (i = 0, g = o->groups; i < o->numgroups; i++, g += 0x48) {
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
            idx = *(signed char *)(d + g_d06284 + 0x28);
        else if (U8(d, 0x39) == 2)
            idx = *(signed char *)(d + 0x2b);
        else
            idx = -1;
        t = d + g_d06284 * 3 + 0x1f;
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

// 0x515e30: the indices of all the records of the objects, one after the
// other, into out; their number into count.
void CModel::GetIndices(unsigned short *out, int *count)
{
    unsigned short *p;
    int k, j;
    int i;
    char *r;

    p = out;
    for (i = 0; i < numobjs; i++) {
        if (objs[i]->flags & 1) {
            GPMRECLIST *l = *objs[i]->reclist;

            r = l->a;
            for (k = 0; k < l->numa; k++) {
                memcpy(p, r + 0x30, GPMREC_COUNT(r) * 2);
                p += GPMREC_COUNT(r);
                r += 0x30 + GPMREC_COUNT(r) * 2;
            }
            r = l->b;
            for (k = 0; k < l->numb; k++) {
                memcpy(p, r + 0x30, GPMREC_COUNT(r) * 2);
                p += GPMREC_COUNT(r);
                r += 0x30 + GPMREC_COUNT(r) * 2;
            }
        } else {
            for (j = 0; j < objs[i]->numgroups; j++) {
                GPMRECLIST *l = *(GPMRECLIST **)(objs[i]->groups + j * 0x48);

                r = l->a;
                for (k = 0; k < l->numa; k++) {
                    memcpy(p, r + 0x28, GPMREC_COUNT(r) * 2);
                    p += GPMREC_COUNT(r);
                    r += 0x28 + GPMREC_COUNT(r) * 2;
                }
                r = l->b;
                for (k = 0; k < l->numb; k++) {
                    memcpy(p, r + 0x28, GPMREC_COUNT(r) * 2);
                    p += GPMREC_COUNT(r);
                    r += 0x28 + GPMREC_COUNT(r) * 2;
                }
            }
            r = objs[i]->recs;
            if (r) {
                for (j = 0; j < objs[i]->numrecs; j++) {
                    memcpy(p, r + 0x58, *(unsigned short *)(r + 0x38) * 2);
                    p += *(unsigned short *)(r + 0x38);
                    r += 0x58 + *(unsigned short *)(r + 0x38) * 2;
                }
            }
        }
    }
    *count = p - out;
}

// The texture of a surface of a model (its names, its flags, the size of
// its stand-in and the textures of its two slots and of its bumps).
struct GPMTEX {
    char name[0x10];                            // +0x00
    char name2[0x10];                           // +0x10, of the alpha
    char unknown20[0x26 - 0x20];
    unsigned short flags;                       // +0x26, 8: alpha only, 0x100: name + alpha
    short w;                                    // +0x28
    short h;                                    // +0x2a
    GTexture *tex[2];                           // +0x2c
    GTexture *bump;                             // +0x34
};

extern "C" {
GTexture *LoadColorTexture(char *name, int c, unsigned flags); // 0x4fa360 (render1.h)
extern "C++" GTexture *LoadTexture2(char *name, char *path, int a, int flags); // 0x4fa6a0 (render1.h)
extern "C++" GTexture *LoadBumpAlphaTexture(char *name, char *name2, int slot, unsigned flags, float scale); // 0x4fadf0
}

// The stand-in of a texture that does not load: a checker of w x h.
#define CHECKERTEX(t, slot) \
    { \
        int w = t->w; \
        int h = t->h; \
        unsigned int *bits = (unsigned int *)operator new(w * h * 4); \
        unsigned int *p; \
        int x, y; \
        char name[0x100]; \
        for (y = 0, p = bits; y < h; y++, p += w) { \
            for (x = 0; x < w; x++) \
                p[x] = (x ^ y) & 4 ? 0xff505050 : 0xff303030; \
        } \
        sprintf(name, "S%ldW%ldH%ld", slot, w, h); \
        t->tex[slot] = Ghw_CreateTexture(name, bits, w, h, slot, 0); \
        operator delete(bits); \
    }

// 0x516050 (near): loads the texture of the slot (0 or 1) of t, or its
// bumps; a checker when it does not load.
extern "C" void __stdcall LoadModelTexture(GPMTEX *t, int slot, int bump)
{
    char text[0x100];
    int alpha = 0;
    int named = 0;
    unsigned int flags;

    timeGetTime();
    flags = g_LodScale;
    if (!(t->flags & 8) && t->name[0]) {
        if (t->flags & 0x100) {
            named = 1;
            flags |= 0x100000;
        }
    } else {
        alpha = 1;
        flags |= 0x200000;
    }
    if (g_NoShadowMask) {
        if (t->w > 0x100)
            t->w = 0x100;
        if (t->h > 0x100)
            t->h = 0x100;
    }
    if (!g_ModelDetail)
        flags |= 0x10000000;
    if (slot == 0) {
        if (bump) {
            if (!t->bump) {
                t->bump = LoadBumpAlphaTexture(t->name, t->name2, 0, flags | 0x1000, 0.015625f);
                sprintf(text, "'%s'", t->name);
            }
            return;
        }
        if (t->tex[0])
            return;
        if (alpha) {
            t->tex[0] = LoadColorTexture(t->name2, 0, flags);
            sprintf(text, "'%s'", t->name2);
        } else if (named) {
            t->tex[0] = LoadTexture2(t->name, t->name2, 0, flags);
            sprintf(text, "'%s' + '%s'", t->name, t->name2);
        } else {
            t->tex[0] = LoadTexture(t->name, 0, flags);
            sprintf(text, "'%s'", t->name);
        }
        timeGetTime();
        if (!t->tex[0])
            CHECKERTEX(t, 0)
    } else if (slot == 1) {
        if (t->tex[1])
            return;
        if (bump) {
            t->bump = LoadBumpAlphaTexture(t->name, t->name2, 1, flags, 0.015625f);
            sprintf(text, "'%s'", t->name);
        } else if (alpha) {
            t->tex[1] = LoadColorTexture(t->name2, 1, flags);
            sprintf(text, "'%s'", t->name2);
        } else if (named) {
            t->tex[1] = LoadTexture2(t->name, t->name2, 1, flags);
            sprintf(text, "'%s' + '%s'", t->name, t->name2);
        } else {
            t->tex[1] = LoadTexture(t->name, 1, flags);
            sprintf(text, "'%s'", t->name);
        }
        timeGetTime();
        if (!t->tex[1])
            CHECKERTEX(t, 1)
    }
}

// 0x5163f0: the flags of the material of the surface s.
unsigned int CModel::SurfFlags(GPMSURFDESC *s)
{
    unsigned int f = 0;

    if (s->blend == 1)
        f = 0x200;
    if (s->blend == 2)
        f |= 0x600;
    if (s->alpha == 0)
        f |= 0x20;
    if (s->alpha == 1)
        f |= 0x20;
    if (s->alpha == 2)
        f |= 0x50;
    if (s->light == 2)
        f |= 1;
    if (s->light == 3)
        f |= 0xb;
    if (s->light == 4)
        f |= 2;
    if (s->light == 5)
        f |= 8;
    if (s->light > 1)
        f |= 0x100000;
    if (s->light <= 2)
        f |= 0x20000;
    if (s->flags & 2)
        f |= 0x40000;
    if (s->flags & 4)
        f |= 0x40000;
    if (s->flags & 8)
        f |= 0x1000000;
    if (s->env && (s->flagsa8 & 8))
        f |= 0x2000000;
    if (s->flags & 1)
        f |= 0x400000;
    return (flagsand & f) | flagsor;
}

// 0x517c60: the states of the stage of the material of the surface s.
void MakeStageDesc(GPMSTAGEDESC *d, GPMSURFDESC *s)
{
    char alpha1 = s->alpha == 1;
    char blend1 = s->blend == 1;
    char tex = s->format == 0x18 || s->format == 0x71 || (s->format & 0xf0) == 0x30;
    char bump;
    unsigned char *op;

    bump = s->format == 0x72 || (s->format & 0xf0) == 0x40;
    op = d->op;
    memset(op, 0, 12);
    d->b27 = 3;
    d->b26 = alpha1 ? 2 : 1;
    if (tex) {
        d->b2a = 0;
        d->b28 = 0;
        d->b29 = 0;
        op[0] = 4;
    } else if (bump) {
        d->b2a = 0;
        d->b28 = 0;
        d->b29 = 0;
        d->op[2] = 4;
    } else {
        d->b2a = 0;
        d->b28 = 0;
        d->b29 = 0;
    }
    if (!(s->flags & 0x100)) {
        d->b24 = 1;
        d->b23 = 6;
    }
    d->b2b = 10;
    d->b25 = blend1 ? 2 : 1;
}

// The description of a material of the vertex shaders (0xb0 bytes): only
// its first stage goes into the material.
struct GPMMATDESC {
    DWORD shader;                               // +0x00
    char unknown04[3];
    unsigned char b07;                          // +0x07
    DWORD v08;                                  // +0x08
    char unknown0c[0x23 - 0x0c];
    unsigned char b23;                          // +0x23
    unsigned char b24;                          // +0x24
    unsigned char b25;                          // +0x25
    unsigned char b26;                          // +0x26
    unsigned char b27;                          // +0x27
    unsigned char b28;                          // +0x28
    unsigned char b29;                          // +0x29
    unsigned char b2a;                          // +0x2a
    unsigned char b2b;                          // +0x2b
    char unknown2c[0xb0 - 0x2c];
};

extern DWORD g_VShadere088ac;                                // 0xe088ac (vshaders.cpp)
extern DWORD g_VShadere0890c;                                // 0xe0890c
extern DWORD g_VShadere08928;                                // 0xe08928
extern DWORD g_VShadere0c978;                                // 0xe0c978
extern DWORD g_VShadere0ca34;                                // 0xe0ca34
extern DWORD g_VShadere0ca58;                                // 0xe0ca58

GPMMATERIAL *g_ShaderMat0;                                   // 0xc51f30
GPMMATERIAL *g_ShaderMat1;                                   // 0xc517e8
GPMMATERIAL *g_ShaderMat2;                                   // 0xc51f78
GPMMATERIAL *g_ShaderMat3;                                   // 0xd0621c
GPMMATERIAL *g_ShaderMat4;                                   // 0xc51f34
GPMMATERIAL *g_ShaderMat5;                                   // 0xc51f80

// A new material of one stage; 0 when the table is full.
inline GPMMATERIAL *AddShaderMaterial(GPMMATDESC *d)
{
    GPMMATERIAL *m = &g_Materials[g_NumMaterials];

    if (g_NumMaterials >= 0x1000)
        return 0;
    m->stage[0] = *(GPMSTAGE *)d;
    m->numstages = 1;
    m->unknownb0 = 1;
    g_NumMaterials++;
    return m;
}

// 0x517d20 (near: in the last material VC6 puts the two byte stores
// before the copy of the stage): the materials of the vertex shaders of
// the models.
void RestoreModelShaders(void)
{
    GPMMATDESC d;

    memset(&d, 0, sizeof(d));
    d.shader = g_VShadere0c978;
    d.b07 = 3;
    g_ShaderMat0 = AddShaderMaterial(&d);
    memset(&d, 0, sizeof(d));
    d.shader = g_VShadere0ca34;
    d.b07 = 3;
    d.v08 = g_VShadere0890c;
    g_ShaderMat1 = AddShaderMaterial(&d);
    memset(&d, 0, sizeof(d));
    d.v08 = g_VShadere0890c;
    d.shader = g_VShadere0ca34;
    d.b07 = 3;
    g_ShaderMat2 = AddShaderMaterial(&d);
    memset(&d, 0, sizeof(d));
    d.shader = g_VShadere088ac;
    d.b07 = 0;
    d.b26 = 1;
    d.b27 = 3;
    d.b2a = 0;
    d.b28 = 0;
    d.b29 = 0;
    d.b24 = 1;
    d.b23 = 6;
    d.b25 = 1;
    d.b2b = 10;
    g_ShaderMat3 = AddShaderMaterial(&d);
    memset(&d, 0, sizeof(d));
    d.shader = g_VShadere08928;
    d.b07 = 0;
    d.b26 = 1;
    d.b27 = 3;
    d.b2a = 0;
    d.b28 = 0;
    d.b29 = 0;
    d.b24 = 1;
    d.b23 = 6;
    d.b25 = 1;
    d.b2b = 10;
    g_ShaderMat4 = AddShaderMaterial(&d);
    memset(&d, 0, sizeof(d));
    d.shader = g_VShadere0ca58;
    d.b07 = 0;
    d.b26 = 1;
    d.b27 = 3;
    d.b2a = 0;
    d.b28 = 0;
    d.b29 = 0;
    d.b24 = 1;
    d.b23 = 6;
    d.b25 = 1;
    d.b2b = 10;
    g_ShaderMat5 = AddShaderMaterial(&d);
}

// 0x518080
void FreeModelBuffers(void)
{
    FreeModelLists();
    FreePixelShaders();
    FreeVertexShaders();
}

// 0x518090 (near: retail adds the offset of the entry to its base in
// another register): makes the shaders, the shadows, the vertex and index buffers
// and the materials of the models again (a new device).
void RebuildModels(void)
{
    CModel *m;
    GPMMATERIAL *mat;
    GPMOBJ *o;
    char *e;
    int i, j, k;

    InitVertexShaders();
    InitPixelShaders();
    RestoreShaderMaterials();
    for (m = g_ModelList; m; m = m->next)
        m->frame = 0;
    PrintVBStats();
    g_ModelVB.Init(0x252, 0x2c, g_VBSize > 200 ? g_VBSize : 200);
    g_ModelIB.Init(g_IBSize);
    g_unkd06018[0] = 0;
    g_unkd06018[1] = 0;
    g_unkd06200[0] = 0;
    g_unkd06200[1] = 0;
    for (i = 0; i < g_NumMaterials; i++) {
        mat = &g_Materials[i];
        for (j = 0; j < mat->numstages; j++) {
            if (mat->stage[j].mat) {
                Ghw_DestroyMaterial(mat->stage[j].mat);
                mat->stage[j].mat = 0;
            }
        }
        memset(mat, 0, sizeof(*mat));
    }
    g_NumMaterials = 0;
    RestoreModelShaders();
    for (m = g_ModelList; m; m = m->next) {
        for (i = 0; i < m->numobjs; i++) {
            o = m->objs[i];
            if (!o)
                continue;
            for (k = 0; k < o->numdescs; k++) {
                e = o->descs + k * 0x98;
                if (m->unknownf8)
                    m->MakeSurfBuffers((GPMSURFDESC *)e);
                else
                    m->MakeSurfBuffers2((GPMSURFDESC *)e);
                if (e[0x3d])
                    k++;
            }
        }
    }
}

extern int g_CtrlRegs[256];                                  // 0xb5baf4 (lod.cpp)
class CWaveTables {
public:
    int Value(int wave, int phase);                             // 0x536dc0 (rstream1.cpp)
};
extern CWaveTables g_WaveTables;                             // 0xe142b0 (rstream1.cpp)

// The texture matrix of the animated textures of the models.
D3DMATRIX g_TexWaveMatrix;                                   // 0xc51f38

// 0x518230 (near: retail merges the stores of the cases):
// the texture matrix of the two waves u and v of a material at
// the time t (each wave: the kind, the control register, the speed and the
// range): a scroll (0x10, 0x11), a turn about the centre (0x20, 0x21), a
// value of a wave table (0x30..0x60) or of a control register (0x71..0x74)
// as the offset or the scale.
D3DMATRIX *TexWaveMatrix(int t, unsigned char *u, unsigned char *v)
{
    unsigned char k, hi;
    int x;
    float a, lo, range, val, c, s;

    memset(&g_TexWaveMatrix, 0, sizeof(g_TexWaveMatrix));
    g_TexWaveMatrix._44 = 1.0f;
    g_TexWaveMatrix._33 = 1.0f;
    k = u[0];
    hi = k & 0xf0;
    if (hi) {
        x = ((*(unsigned short *)(u + 2) * t) & 0xffff) + (u[1] << 8);
        if (hi == 0x10) {
            if (k == 0x10) {
                g_TexWaveMatrix._11 = 1.0f;
                g_TexWaveMatrix._31 = x * (1.0f / 65536.0f);
            } else if (k == 0x11) {
                g_TexWaveMatrix._11 = 1.0f;
                g_TexWaveMatrix._31 = x * (-1.0f / 65536.0f);
            }
        } else if (hi == 0x20) {
            if (k == 0x20) {
                a = x * 9.58738e-05f;
                c = (float)cos(a);
                g_TexWaveMatrix._11 = c;
                s = (float)sin(a);
                g_TexWaveMatrix._21 = s;
                g_TexWaveMatrix._31 = 0.5f - (c + s) * 0.5f;
            } else if (k == 0x21) {
                a = x * 9.58738e-05f;
                c = (float)cos(a);
                g_TexWaveMatrix._11 = c;
                s = (float)sin(a);
                g_TexWaveMatrix._21 = -s;
                g_TexWaveMatrix._31 = 0.5f - (c - s) * 0.5f;
            }
        } else {
            lo = *(short *)(u + 4) * 0.00390625f;
            range = *(short *)(u + 6) * 0.00390625f - lo;
            if (k > 0x70) {
                val = g_CtrlRegs[u[1]] * range * (1.0f / 65536.0f) + lo;
                if (k == 0x71) {
                    g_TexWaveMatrix._31 = val;
                } else if (k == 0x72) {
                    g_TexWaveMatrix._31 = val;
                    g_TexWaveMatrix._11 = 1.0f;
                } else if (k == 0x73) {
                    g_TexWaveMatrix._21 = val;
                    g_TexWaveMatrix._11 = 1.0f;
                } else if (k == 0x74) {
                    g_TexWaveMatrix._11 = val;
                }
            } else {
                val = g_WaveTables.Value(k, x) * 1.5259022e-05f * range + lo;
                if (hi == 0x30) {
                    g_TexWaveMatrix._31 = val;
                } else if (hi == 0x40) {
                    g_TexWaveMatrix._31 = val;
                    g_TexWaveMatrix._11 = 1.0f;
                } else if (hi == 0x50) {
                    g_TexWaveMatrix._21 = val;
                    g_TexWaveMatrix._11 = 1.0f;
                } else if (hi == 0x60) {
                    g_TexWaveMatrix._11 = val;
                }
            }
        }
    } else {
        g_TexWaveMatrix._11 = 1.0f;
    }
    k = v[0];
    hi = k & 0xf0;
    if (hi) {
        x = ((*(unsigned short *)(v + 2) * t) & 0xffff) + (v[1] << 8);
        if (hi == 0x10) {
            if (k == 0x10) {
                g_TexWaveMatrix._22 = 1.0f;
                g_TexWaveMatrix._32 = x * (1.0f / 65536.0f);
            } else if (k == 0x11) {
                g_TexWaveMatrix._22 = 1.0f;
                g_TexWaveMatrix._32 = x * (-1.0f / 65536.0f);
            }
        } else if (hi == 0x20) {
            if (k == 0x20) {
                a = x * 9.58738e-05f;
                s = (float)sin(a);
                g_TexWaveMatrix._12 = -s;
                c = (float)cos(a);
                g_TexWaveMatrix._22 = c;
                g_TexWaveMatrix._32 = 0.5f - (c - s) * 0.5f;
            } else if (k == 0x21) {
                a = x * 9.58738e-05f;
                s = (float)sin(a);
                g_TexWaveMatrix._12 = s;
                c = (float)cos(a);
                g_TexWaveMatrix._22 = c;
                g_TexWaveMatrix._32 = 0.5f - (c + s) * 0.5f;
            }
        } else {
            lo = *(short *)(v + 4) * 0.00390625f;
            range = *(short *)(v + 6) * 0.00390625f - lo;
            if (k > 0x70) {
                val = g_CtrlRegs[v[1]] * range * (1.0f / 65536.0f) + lo;
                if (k == 0x71) {
                    g_TexWaveMatrix._32 = val;
                } else if (k == 0x72) {
                    g_TexWaveMatrix._32 = val;
                    g_TexWaveMatrix._22 = 1.0f;
                } else if (k == 0x73) {
                    g_TexWaveMatrix._12 = val;
                    g_TexWaveMatrix._22 = 1.0f;
                } else if (k == 0x74) {
                    g_TexWaveMatrix._22 = val;
                }
            } else {
                val = g_WaveTables.Value(k, x) * 1.5259022e-05f * range + lo;
                if (hi == 0x30) {
                    g_TexWaveMatrix._32 = val;
                } else if (hi == 0x40) {
                    g_TexWaveMatrix._32 = val;
                    g_TexWaveMatrix._22 = 1.0f;
                } else if (hi == 0x50) {
                    g_TexWaveMatrix._12 = val;
                    g_TexWaveMatrix._22 = 1.0f;
                } else if (hi == 0x60) {
                    g_TexWaveMatrix._22 = val;
                }
            }
        }
    } else {
        g_TexWaveMatrix._22 = 1.0f;
    }
    return &g_TexWaveMatrix;
}

// 0x518630
void SetMapHeader(int header)
{
    g_d06284 = header;
}

// 0x518640
void SetLoadFlags(int flags, int mask)
{
    g_LoadFlags = flags;
    g_LoadMask = ~mask;
}

// 0x518660
void SetLodScale(int mode)
{
    if (mode == 2)
        g_LodScale = 0x20000;
    else
        g_LodScale = mode == 1 ? 0x10000 : 0;
}

// 0x518690: frees all the models and the materials.
void ResetGpmModels(int flags)
{
    while (g_ModelList)
        delete g_ModelList;
    g_NumVB = 0;
    memset(g_Materials, 0, sizeof(g_Materials));
    g_NumMaterials = 0;
    Ghw_GetDeviceCaps(&g_ModelCaps);
    if (flags & 1)
        g_ShaderOff[0] = 0;
    if (flags & 2)
        g_ShaderOff[1] = 0;
    if (flags & 4)
        g_ShaderOff[2] = 0;
    if (flags & 8)
        g_ShaderOff[3] = 0;
    InitShaders(flags);
    InitVertexShaders();
    InitPixelShaders();
}

// 0x518730
void FreeModels(void)
{
    ReportModels();
    while (g_ModelList)
        delete g_ModelList;
    FreeModelLists();
    FreePixelShaders();
    FreeVertexShaders();
}

// 0x518770
void ResetModelLight(void)
{
    g_ModelLight = -1;
}

// 0x518780
void SetNoShadowMask(int mask)
{
    g_NoShadowMask = ~mask;
}

// 0x518790
void SetModelDetail(int detail)
{
    g_ModelDetail = detail;
}

// 0x5187a0: the model of the file name (with the extension .3DI): the one
// that is loaded, or a new one (then *loaded is 1); 0 if it fails. It
// gives the model from its field +4.
// near: registers (retail keeps loaded in ebx and m in esi).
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
        m = new CModel;
        if (m) {
            strcpy(m->name, file);
            m->flagsor = g_LoadFlags;
            m->flagsand = g_LoadMask;
            m->next = g_ModelList;
            g_ModelList = m;
            g_ModelCount++;
        }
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

// 0x518950
void RestoreModels(void)
{
    CModel *m;

    RestoreShaderMaterials();
    RestoreModelShaders();
    for (m = g_ModelList; m; m = m->next) {
        m->Restore();
        LoadProgressNow();
    }
    MakeModelIds();
}

// 0x518980
void ReleaseModels(void)
{
    GPMMATERIAL *mat;
    int i, j;

    for (i = 0; i < g_NumMaterials; i++) {
        mat = &g_Materials[i];
        for (j = 0; j < mat->numstages; j++) {
            if (mat->stage[j].mat) {
                Ghw_DestroyMaterial(mat->stage[j].mat);
                mat->stage[j].mat = 0;
            }
        }
        memset(mat, 0, sizeof(GPMMATERIAL));
    }
    g_NumMaterials = 0;
    for (CModel *m = g_ModelList; m; m = m->next)
        m->Release();
    Nothing();
    fmem_Free(g_ModelIds);
    g_ModelMemUsed = 0;
    g_NumModelIds = 0;
}

// 0x518a40
void InitModelVB(void)
{
    int n;

    PrintVBStats();
    n = g_VBSize;
    if (n <= 200)
        n = 200;
    g_ModelVB.Init(0x252, 0x2c, n);
    g_ModelIB.Init(g_IBSize);
    g_unkd06018[0] = 0;
    g_unkd06018[1] = 0;
    g_unkd06200[0] = 0;
    g_unkd06200[1] = 0;
}

// 0x518a90
void ClearModelFrames(void)
{
    CModel *m;

    for (m = g_ModelList; m; m = m->next)
        m->frame = 0;
    FreeModelLists();
}

// 0x518ab0
USERPOINT *FindUserPoint(MODEL *model, char *name)
{
    USERPOINT *p;
    int i;

    if (model && *name) {
        p = model->points;
        for (i = 0; i < model->numpoints; i++, p++) {
            if (!_stricmp((char *)p + 0x20, name))
                return p;
        }
    }
    return 0;
}

// 0x518b20
void DrawModel(int a, int b, int c, int d, int e, int f, int g)
{
    PortalPlanes((GPMPORTAL *)a, (D3DXMATRIX *)b, (D3DXVECTOR3 *)c, (D3DXVECTOR4 *)d, (int *)e,
                 (D3DXVECTOR4 *)f, (int *)g);
}

// 0x518b50
void SetModelDrawn(CModel *m)
{
    m->drawn = 1;
}
