// mapfile.cpp -- the map file of a mission (.bmx: the saved game; the
// sections of the teams, the brains, the lights...) and the numbers of the
// objects in it.
// Reconstructed for dfsrc from dfbhd.exe (0x46e1a0..0x471ef0). The name of
// the file is ours.

#include <windows.h>
#include "nlib.h"
#include "action.h"
#include "objtype.h"
#include "world.h"

struct TEAMSAVE;
struct BRAINSAVE;

unsigned int LoadTeams(TEAMSAVE *s, unsigned int size);      // 0x40ee50 (aiteam.cpp)
void LoadBrains(BRAINSAVE *s, unsigned int size);            // 0x409d30 (aibrain.cpp)

extern "C" {
int LoadMapFileB(char *name, void *data);                    // 0x46f460
int LoadMapFileA(char *name, void *data);                    // 0x471540
void SetLightScales(int *in);                                // 0x50c070 (lights.cpp)

int ObjectNumber(OBJECT *obj);
OBJECT *ObjectByNumber(int n);
int LoadMapFile(void *data, char *name, int kind);
int ReadTeamsSection(HANDLE f, char *header);
int ReadBrainsSection(HANDLE f, char *header);
int ReadLightsSection(HANDLE f, char *header);
OBJINFO *NewObjInfo(OBJECT *obj);                            // 0x416880 (items.cpp)
void ResetHealth(OBJECT *obj);                               // 0x441ad0
int LoadAnimMap(char *name, int magic, struct ANIMOBJ **obj); // 0x413260 (animmap.c)
void Unknown414840(void *model);                             // 0x414840
void Unknown414960(OBJECT *obj);                             // 0x414960
void TouchObject(OBJECT *obj);                               // 0x441a80
void Unknown415740(OBJECT *obj);                             // 0x415740

void SetObjectDef(int *rec, OBJECT *obj);
int WriteAiSections(HANDLE f, char *header);
int WriteWeaponsSection(HANDLE f, char *header);
int WriteDoorsSection(HANDLE f, char *header);
}

extern OBJECT *g_Objects;                                    // 0x715900
extern OBJDEF *g_ObjDefs;                                    // 0x87a7c8
extern PLAYERSTATE g_PlayerState;                            // 0x96c290
extern DOOR g_Doors[0x9600];                                 // 0x87a7d8
extern char g_80ecd8[0x8000];                                // 0x80ecd8
extern char g_7fc8c8[0x10000];                               // 0x7fc8c8

// 0x46e270: the number of obj (1 for the first object), 0 for none.
int ObjectNumber(OBJECT *obj)
{
    if (obj)
        return (unsigned int)((char *)obj - (char *)g_Objects) / sizeof(OBJECT) + 1;
    return 0;
}

// 0x46e2a0: the object of the number n (see ObjectNumber).
OBJECT *ObjectByNumber(int n)
{
    if (n)
        return &g_Objects[n - 1];
    return 0;
}

// 0x46e2d0: the load of the map file name of the kind 0 or 1.
int LoadMapFile(void *data, char *name, int kind)
{
    if (kind == 0)
        return LoadMapFileB(name, data);
    if (kind == 1)
        return LoadMapFileA(name, data);
    return 0;
}

// 0x46ea90: the section of the teams of a saved map (the header gives its
// offset at +0x2f8, the size of a record at +0x2fc and their count at
// +0x300).
int ReadTeamsSection(HANDLE f, char *header)
{
    int n;
    void *buf;

    n = FIELD(header, 0x300, int) * FIELD(header, 0x2fc, int);
    SetFilePointer(f, FIELD(header, 0x2f8, int), 0, FILE_BEGIN);
    if (n) {
        buf = fmem_TempAlloc(n);
        if (!buf)
            return 0;
        ReadFile(f, buf, n, (DWORD *)&header, 0);
        if ((int)header != n) {
            fmem_TempFree(buf);
            return 0;
        }
        LoadTeams((TEAMSAVE *)buf, n);
        fmem_TempFree(buf);
    }
    return 1;
}

// 0x46eb20: the section of the brains (+0x2e8, +0x2ec, +0x2f0).
int ReadBrainsSection(HANDLE f, char *header)
{
    int n;
    void *buf;

    n = FIELD(header, 0x2f0, int) * FIELD(header, 0x2ec, int);
    SetFilePointer(f, FIELD(header, 0x2e8, int), 0, FILE_BEGIN);
    if (n) {
        buf = fmem_TempAlloc(n);
        if (!buf)
            return 0;
        ReadFile(f, buf, n, (DWORD *)&header, 0);
        if ((int)header != n) {
            fmem_TempFree(buf);
            return 0;
        }
        LoadBrains((BRAINSAVE *)buf, n);
        fmem_TempFree(buf);
    }
    return 1;
}

// 0x46ebb0: the section of the scales of the lights (+0x318, +0x31c,
// +0x320; 16 bytes).
int ReadLightsSection(HANDLE f, char *header)
{
    int n;
    int scales[4];

    n = FIELD(header, 0x320, int) * FIELD(header, 0x31c, int);
    SetFilePointer(f, FIELD(header, 0x318, int), 0, FILE_BEGIN);
    ReadFile(f, scales, n, (DWORD *)&header, 0);
    if ((int)header != n)
        return 0;
    SetLightScales(scales);
    return 1;
}

// 0x46f320: the definition of obj from a record of the map (its first
// int is the index of the definition): its model, its animations, its
// functions; nothing when it has it already.
void SetObjectDef(int *rec, OBJECT *obj)
{
    if (obj && rec) {
        obj->used = *rec;
        if (!obj->def || obj->def != &g_ObjDefs[obj->used]) {
            obj->def = &g_ObjDefs[obj->used];
            if ((obj->def->flags & 0x100000) && !obj->info) {
                NewObjInfo(obj);
                obj->info->obj = obj;
            }
            obj->model = obj->def->model;
            FIELD(obj, 0x2c, int) = FIELD(obj->def, 0xc0, int);
            FIELD(obj, 0x30, int) = FIELD(obj->def, 0xc4, int);
            ResetHealth(obj);
            if (((char *)obj->def + 0x9c)[0]) {
                LoadAnimMap((char *)obj->def + 0x9c, 0x2a5a8ead, 0);
                Unknown414840(obj->def->model);
                Unknown414840(FIELD(obj->def, 0xc8, void *));
                Unknown414960(obj);
            }
            TouchObject(obj);
            obj->func22c = FIELD(obj->def, 0x10c, OBJFN);
            obj->func224 = FIELD(obj->def, 0x12c, OBJFN);
            FIELD(obj, 0x228, OBJFN) = FIELD(obj->def, 0x130, OBJFN);
            Unknown415740(obj);
            if (FIELD(obj->def, 0x11c, OBJFN))
                ((void (*)(OBJECT *))FIELD(obj->def, 0x11c, OBJFN))(obj);
        }
    }
}

// 0x471010: two blocks of the AI (0x80ecd8, 0x7fc8c8) at the end of f,
// with their places in the header.
int WriteAiSections(HANDLE f, char *header)
{
    DWORD n;

    FIELD(header, 0x238, int) = SetFilePointer(f, 0, 0, FILE_CURRENT);
    FIELD(header, 0x23c, int) = 0x2000;
    FIELD(header, 0x240, int) = 4;
    WriteFile(f, g_80ecd8, sizeof(g_80ecd8), &n, 0);
    if (n != sizeof(g_80ecd8))
        return 0;
    FIELD(header, 0x248, int) = SetFilePointer(f, 0, 0, FILE_CURRENT);
    FIELD(header, 0x24c, int) = 0x4000;
    FIELD(header, 0x250, int) = 4;
    WriteFile(f, g_7fc8c8, sizeof(g_7fc8c8), &n, 0);
    return n == sizeof(g_7fc8c8);
}

// 0x4711a0: the 250 weapons of the player (the definitions as their ids,
// the owner as the number of the player).
int WriteWeaponsSection(HANDLE f, char *header)
{
    DWORD n;
    int i;
    WEAPON w[250];

    FIELD(header, 0x308, int) = SetFilePointer(f, 0, 0, FILE_CURRENT);
    FIELD(header, 0x30c, int) = 250;
    FIELD(header, 0x310, int) = sizeof(WEAPON);
    memcpy(w, g_PlayerState.weapons, sizeof(w));
    for (i = 0; i < 250; i++) {
        w[i].owner = (OBJECT *)ObjectNumber(g_PlayerState.player);
        if (w[i].def)
            w[i].def = (WEAPONDEF *)w[i].def->id;
    }
    WriteFile(f, w, sizeof(w), &n, 0);
    return n == sizeof(w);
}

// 0x471270: the states of the 0x9600 doors (opening as open, closing as
// closed).
int WriteDoorsSection(HANDLE f, char *header)
{
    DWORD n;
    int i;
    DOOR *d;
    char *p;
    char states[0x9600];

    FIELD(header, 0x258, int) = SetFilePointer(f, 0, 0, FILE_CURRENT);
    FIELD(header, 0x25c, int) = sizeof(states);
    FIELD(header, 0x260, int) = 1;
    memset(states, 0, sizeof(states));
    d = g_Doors;
    p = states;
    for (i = 0; i < 0x9600; i++, d++, p++) {
        if (FIELD(d, 0x10, int)) {
            *p = (char)d->state;
            if (*p == 1)
                *p = 2;
            if (*p == 3)
                *p = 0;
        }
    }
    WriteFile(f, states, sizeof(states), &n, 0);
    return n == sizeof(states);
}
