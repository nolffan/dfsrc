// tiles.cpp -- the terrain of the renderer: the start of the terrain of a
// map (the TIL files), the reset and the restore of its device objects with
// those of the other parts of the renderer, the view of the terrain; a
// doubly linked list of pointers (PtrList, ptrlist.h).
// Reconstructed for dfsrc from dfbhd.exe (0x542300..0x54b440).

#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include <map>
#include <fstream>
#include <sstream>
#include "render.h"
#include "render1.h"
#include "ptrlist.h"
#include "terrain.h"

// The empty method of CLod that the renderer calls (the link folded it
// into 0x5382e0).
class CLodEx : public CLod {
public:
    void Nop();                                                  // 0x5382e0
};

extern "C" {
void LoadTerrainPart(int part);
void RestoreTerrain(void);
void CreateTerrainTargets(void);
void FreeTerrain(void);
void ReleaseTerrain(void);
void FreeTerrainTargets(void);
void SetTerrainColors(void);
void ResetTerrain(void);
void ResetTerrain2(void);
void DrawTerrainView(void);
void Unknown4f4ff0(void);                                    // 0x4f4ff0
void Unknown496b20(void);                                    // 0x496b20
void Unknown4f50c0(void);                                    // 0x4f50c0
void Unknown5379f0(GColor a, GColor b);                      // 0x5379f0
void Unknown4981b0(void);                                    // 0x4981b0
void Unknown5348e0(void);                                    // 0x5348e0
void Unknown534810(void);                                    // 0x534810
}

extern "C" int g_ShadowLevel;                                // 0x9f20c4
extern "C" int g_LodDist;                                    // 0xb635a8
extern "C" int g_FogColor;                                   // 0xb63474
extern "C" GColor g_AmbientColor;                            // 0xb634a4
extern "C" int g_FarClip;                                    // 0xb63584
extern "C" char g_Camera[];                                 // 0x715930 (VIEWCAM)
#define g_ViewCam (*(VIEWCAM *)g_Camera)

// 0x5424b0
void LoadTerrainPart(int part)
{
    switch (part) {
    case 0:
        LoadTerrainTextures();
        return;
    case 1:
        if (g_ShadowLevel > 0)
            Unknown5348e0();
        return;
    case 2:
        g_Lod.LoadTextures();
        return;
    case 3:
        InitLights();
        return;
    case 4:
        LoadTerrainMaps();
        return;
    }
}

// 0x542510
void RestoreTerrain(void)
{
    RestoreTerrainStates();
    if (g_ShadowLevel > 0)
        RestoreShadowStates();
    g_Lod.Restore();
    g_Lod.SetDist(g_LodDist * (1.0f / 65536.0f));
}

// 0x542550
void CreateTerrainTargets(void)
{
    CreateTerrainBuffers();
    if (g_ShadowLevel > 0)
        CreateShadowTargets();
    ((CLodEx *)&g_Lod)->Nop();
}

// 0x542570
void FreeTerrain(void)
{
    FreeLights();
    g_Lod.FreeTextures();
    if (g_ShadowLevel > 0)
        Nothing();
    FreeTerrainTextures();
}

// 0x5425a0
void ReleaseTerrain(void)
{
    g_Lod.Release();
    if (g_ShadowLevel > 0)
        ReleaseShadowBuffers();
    ReleaseTerrainBuffers();
}

// 0x5425c0
void FreeTerrainTargets(void)
{
    ((CLodEx *)&g_Lod)->Nop();
    if (g_ShadowLevel > 0)
        FreeShadowTargets();
    FreeTerrainBuffers();
}

// 0x5425e0
void SetTerrainColors(void)
{
    Unknown4f4ff0();
    Unknown496b20();
    Unknown4f50c0();
    SetTerrainFog(g_FogColor, g_AmbientColor);
    Unknown5379f0(g_FogColor, g_AmbientColor);
}

// 0x542640
void ResetTerrain(void)
{
    ResetTerrainMaps();
    if (g_ShadowLevel > 0)
        Nothing();
    Unknown4981b0();
    Nothing();
}

// 0x542660
void ResetTerrain2(void)
{
    ResetTerrainState();
    if (g_ShadowLevel > 0)
        Unknown534810();
    ResetLights();
}

// 0x542680
// near: the schedule of the float conversions.
void DrawTerrainView(void)
{
    TERRAINVIEW v;

    v.matrix = g_ViewCam.matrix;
    v.eye.x = (float)-g_ViewCam.pos.y * (1.0f / 65536.0f);
    v.eye.y = (float)g_ViewCam.pos.z * (1.0f / 65536.0f);
    v.eye.z = (float)g_ViewCam.pos.x * (1.0f / 65536.0f);
    v.unknown54 = 1.0f;
    v.farclip = (float)(g_FarClip >> 16);
    v.unknown5c = 0;
    v.unknown60 = 0;
    v.unknown64 = 0;
    v.unknown68 = 1;
    v.unknown6c = 100;
    v.unknown70 = 0;
    DrawTerrain(&v);
}
// The definitions of the particle files (the sections of a file, by
// name): the value type of the std::map whose code (the COMDATs of
// <map>, <string>, <fstream> and <sstream>) the link put in this object,
// 0x543de0..0x54b3e0.
struct PDEFVALUE {
    std::string name;
    int a, b, c;
};

struct PDEFSECTION {
    std::string name;
    std::vector<PDEFVALUE> values;
};

typedef std::map<std::string, PDEFSECTION> PDEFMAP;

PDEFMAP g_PdefSections;

// Not in the game: it uses the library templates as the functions of
// 0x543de0..0x5449ff (todo) do, so that the compiler emits them here.
// Remove it when those functions are written.
int UsePdefTemplates(char *file)
{
    std::ifstream in(file);
    std::string line;
    PDEFSECTION sec;
    PDEFVALUE v;
    int x;
    float f;
    char buf[256];

    in.getline(buf, sizeof(buf));
    std::istringstream is(buf);
    is >> line >> x >> f;
    v.name = line;
    sec.values.push_back(v);
    g_PdefSections[line] = sec;
    g_PdefSections.insert(PDEFMAP::value_type(line, sec));
    PDEFMAP::iterator i = g_PdefSections.find(line);
    if (i != g_PdefSections.end())
        g_PdefSections.erase(i);
    std::ostringstream os;
    os << x << f << line;
    g_PdefSections.clear();
    return x;
}

// 0x543bf0
PtrList::PtrList()
{
    PtrNode *t;

    head.sentinel = 1;
    head.data = 0;
    head.list = this;
    t = &tail;
    t->sentinel = 1;
    t->data = 0;
    t->next = 0;
    t->list = this;
    count = 0;
    cur = (PtrNode *)this;
    head.next = &tail;
    tail.prev = &head;
}

// 0x543c20
void PtrList::RemoveAll()
{
    PtrNode *n;

    while ((n = head.next) != &tail) {
        if (n->prev)
            n->prev->next = n->next;
        if (n->next)
            n->next->prev = n->prev;
        delete n;
    }
    count = 0;
    cur = 0;
}

// 0x543c80
PtrNode *PtrList::Insert(void *data, PtrNode *before)
{
    PtrNode *n;

    if (!count || !before)
        before = &tail;
    n = new PtrNode;
    if (n) {
        n->sentinel = 0;
        n->data = data;
        n->next = before;
        n->list = this;
        if (before) {
            if (before->prev)
                before->prev->next = n;
            n->prev = n->next->prev;
            n->next->prev = n;
        }
    } else
        n = 0;
    if (!cur)
        cur = n;
    count++;
    return n;
}

// 0x543cf0
PtrNode *PtrList::AddTail(void *data)
{
    return Insert(data, &tail);
}

// 0x543d10
void *PtrList::Remove(PtrNode *node)
{
    void *data = node->data;

    if (node->prev)
        node->prev->next = node->next;
    if (node->next)
        node->next->prev = node->prev;
    delete node;
    count--;
    if (cur == node)
        cur = 0;
    return data;
}

// 0x543d60
int PtrList::Count()
{
    return count;
}

// 0x543d70
PtrNode *PtrList::GetNode(int i)
{
    PtrNode *n;

    if (i >= count)
        return 0;
    n = head.next;
    for (; i > 0; i--)
        n = n->next;
    return n;
}

// 0x543da0
PtrNode *PtrList::Find(void *data)
{
    PtrNode *n;

    if (!count)
        return 0;
    for (n = head.next; n != &tail; n = n->next)
        if (n->data == data)
            break;
    return n->data == data ? n : 0;
}
