// gpm.cpp -- the models of the GPM format (.3DI) of the mission editor:
// an earlier version of the game's gpm.cpp (src/dfbhd/gpm.cpp). It has
// the lists of the models, the load of the models, the vertex shaders of
// the models and the user points.
// Reconstructed for dfsrc from dfbhdmed.exe (0x4400d0..0x443bc7).

#pragma warning(disable: 4786)
#include <string.h>
#include <deque>
#include "../dfbhd/glib.h"

extern "C" {
void fmem_Free(void *p);                                     // 0x48f5f0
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

// The mesh of a model (0x88 bytes in the file); the lists are in data.
struct GPMMESH {
    char unknown00[0x04];
    int size;                                   // +0x04, of data
    void *data;                                 // +0x08 (fmem)
    char unknown0c[0x88 - 0x0c];
};

// An object (a level of detail) of a model.
struct GPMOBJ {
    char unknown00[0x04];
    void *data;                                 // +0x04 (fmem)
    char unknown08[0x70 - 0x08];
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
    char unknownd4[0xf0 - 0xd4];
    void *buff0;                                // +0xf0 (delete)
    char unknownf4[0x108 - 0xf4];
    char name[0x128 - 0x108];                   // +0x108
    unsigned int flagsor;                       // +0x128
    unsigned int flagsand;                      // +0x12c
    char unknown130[0x170 - 0x130];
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
int g_NumVB;                                                 // 0x5c0c54
int g_5c0c60;                                                // 0x5c0c60
int g_NumMaterials;                                          // 0x5c0c6c
int g_ModelCount;                                            // 0x5c0ae0
GHWCAPS g_ModelCaps;                                         // 0x568790
int g_ShaderOff[3];                                          // 0x5687d8
GPMMATERIAL g_Materials[0x1000];                             // 0x56ca80

void Ghw_GetDeviceCaps(GHWCAPS *caps);                       // 0x482550
void InitVertexShaders(void);                                // 0x442670
void InitPixelShaders(void);                                 // 0x442380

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
