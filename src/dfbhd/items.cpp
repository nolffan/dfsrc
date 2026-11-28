// items.cpp -- the items of the world: the memory of the object arrays
// (the people, the static things, the vehicles and moving things, the
// path nodes), the data blocks of the objects (OBJINFO), the counts of the
// groups, and the header of the map files ("BMS"). The name of the file
// is not known; the messages call the objects items ("OITEMS", "DITEMS",
// "MITEMS").
// Reconstructed for dfsrc from dfbhd.exe (0x414c20..0x416fb0); the tenth
// object of the link. Only some functions are written.

#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include "object.h"
#include "objtype.h"
#include "ai.h"

// The header of a map file (0x268 bytes): "BMS" 0x11.
struct MAPHEADER {
    char magic[4];                              // +0x000
    char unknown004[0x242 - 0x004];
    short size1;                                // +0x242, the size of the first block
    short unknown244;
    short size2;                                // +0x246, the size of the second block
    char unknown248[0x268 - 0x248];
};

extern "C" {
OBJINFO *NewObjInfo(OBJECT *obj);
void CountGroups(void);
void CountAliveGroups(void);
int GetUnknown70dde0(void);
int ReadMapHeader(char *name, MAPHEADER *h);
int ReadPackMapHeader(char *name, MAPHEADER *h);
int ReadMapHeaderBlocks(char *name, MAPHEADER *h, void *block1, void *block2);
int ReadPackMapHeaderBlocks(char *name, MAPHEADER *h, void *block1, void *block2);
void SetGroupState0(int group);
void SetGroupState1(int group);
void SetGroupState2(int group);
void AllocObjects(void);
void FreeObjects(void);
int file_SetDiskFirst(int on);                                // 0x563fa0
int file_CloseEx(void);                                       // 0x5641e0
int file_ExistsEx(char *name);                                // 0x564200
int file_OpenEx(char *name);                                  // 0x564380
int file_ReadEx(void *buf, int size);                          // 0x564610
int file_Exists(char *name);                                  // 0x564040
int file_Open(char *name);                                    // 0x564080
unsigned int file_Read(void *buf, unsigned int size);         // 0x564170
int file_Close(void);                                         // 0x564190
void SoldierUpdate(OBJECT *obj, int event, int arg);         // 0x477310
void SoldierUpdate2(OBJECT *obj, int event, int arg);        // 0x477350
void PlayerSoldierUpdate(OBJECT *obj, int event, int arg);   // 0x47ca90
}

CAIBrain *GetBrain(OBJECT *obj);                             // 0x409640
CAITeam *GetTeam(int id);                                    // 0x40d7b0

extern int g_FileSource;                                     // 0xf65694

int g_NumObjects;                                            // 0x683f10
int g_NumObjects2;                                           // 0x683f14
OBJINFO g_ObjInfos[1456];                                    // 0x683f18
int g_NumObjectsB;                                           // 0x70dddc
int g_Unknown70dde0;                                         // 0x70dde0
GROUPSTATE g_Groups[64];                                     // 0x714430
OBJECT *g_Objects;                                           // 0x715900, 256 people
OBJECT *g_ObjectsB;                                          // 0x715904, 1200 static things
OBJECT *g_Objects2;                                          // 0x715908, 1200 vehicles and moving things
OBJECT *g_PathObjects;                                       // 0x71590c
OBJECT *g_ObjectsEnd;                                        // 0x715910
char *g_ObjectMemory;                                        // 0x715914

// 0x416880: a free data block for obj, with its brain; a soldier joins
// its team (the player's soldier joins team 1).
OBJINFO *NewObjInfo(OBJECT *obj)
{
    OBJINFO *info;
    int i;
    int team;
    CAITeam *t;

    for (info = g_ObjInfos, i = 0; i < 1456; i++, info++)
        if (!info->obj) {
            memset(info, 0, sizeof(OBJINFO));
            info->obj = obj;
            obj->info = info;
            info->brain = GetBrain(obj);
            if (obj->func224 == SoldierUpdate || obj->func224 == SoldierUpdate2
                || obj->func224 == PlayerSoldierUpdate) {
                team = obj->group;
                if (obj->func224 == PlayerSoldierUpdate)
                    team = 1;
                if (team) {
                    t = GetTeam(team);
                    t->AddBrain(info->brain);
                }
            }
            info->ainode = 0xffff;
            info->lastainode = 0xffff;
            return info;
        }
    return 0;
}

// 0x416930: counts the objects of each group.
void CountGroups(void)
{
    int i;
    OBJECT *o;

    for (i = 0; i < 64; i++) {
        g_Groups[i].count = 0;
        g_Groups[i].counts = 0;
    }
    for (i = 0, o = g_Objects2; i < g_NumObjects2; i++, o++)
        g_Groups[o->group].count++;
    for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++)
        g_Groups[o->group].count++;
    for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++)
        g_Groups[o->group].count++;
    g_Groups[0].count = 0;
    for (i = 0; i < 64; i++)
        g_Groups[i].alive = g_Groups[i].count;
}

// 0x416a10: counts the objects of each group that are not destroyed.
void CountAliveGroups(void)
{
    int i;
    OBJECT *o;

    for (i = 0; i < 64; i++) {
        g_Groups[i].alive = 0;
        g_Groups[i].counts++;
    }
    for (i = 0, o = g_Objects2; i < g_NumObjects2; i++, o++)
        if (!(o->flags & 4) && o->health > 0)
            g_Groups[o->group].alive++;
    for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++)
        if (!(o->flags & 4) && o->health > 0)
            g_Groups[o->group].alive++;
    for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++)
        if (!(o->flags & 4) && o->health > 0)
            g_Groups[o->group].alive++;
    g_Groups[0].alive = 0;
}

// 0x416b00
int GetUnknown70dde0(void)
{
    return g_Unknown70dde0;
}

// 0x416b10: reads the header of the map file name (from the files, not
// the packs); 0 if it is not a map.
int ReadMapHeader(char *name, MAPHEADER *h)
{
    int source;

    memset(h, 0, sizeof(MAPHEADER));
    source = g_FileSource;
    file_SetDiskFirst(0);
    if (!file_ExistsEx(name)) {
        file_SetDiskFirst(source);
        return 0;
    }
    file_OpenEx(name);
    file_ReadEx(h, sizeof(MAPHEADER));
    file_CloseEx();
    file_SetDiskFirst(source);
    if (h->magic[0] == 'B' && h->magic[1] == 'M' && h->magic[2] == 'S' && h->magic[3] == 0x11)
        return 1;
    memset(h, 0, sizeof(MAPHEADER));
    return 0;
}

// 0x416bb0: the same from the packs.
int ReadPackMapHeader(char *name, MAPHEADER *h)
{
    memset(h, 0, sizeof(MAPHEADER));
    if (file_Exists(name)) {
        file_Open(name);
        file_Read(h, sizeof(MAPHEADER));
        file_Close();
        if (h->magic[0] == 'B' && h->magic[1] == 'M' && h->magic[2] == 'S' && h->magic[3] == 0x11)
            return 1;
        memset(h, 0, sizeof(MAPHEADER));
    }
    return 0;
}

// 0x416c20: the header and the two blocks after it (from the files).
int ReadMapHeaderBlocks(char *name, MAPHEADER *h, void *block1, void *block2)
{
    int source;
    int ok;

    memset(h, 0, sizeof(MAPHEADER));
    source = g_FileSource;
    file_SetDiskFirst(0);
    if (!file_ExistsEx(name)) {
        file_SetDiskFirst(source);
        return 0;
    }
    file_OpenEx(name);
    file_ReadEx(h, sizeof(MAPHEADER));
    if (h->magic[0] == 'B' && h->magic[1] == 'M' && h->magic[2] == 'S' && h->magic[3] == 0x11) {
        if (h->size1)
            file_ReadEx(block1, h->size1);
        if (h->size2)
            file_ReadEx(block2, h->size2);
        ok = 1;
    } else {
        memset(h, 0, sizeof(MAPHEADER));
        ok = 0;
    }
    file_CloseEx();
    file_SetDiskFirst(source);
    return ok;
}

// 0x416cf0: the same from the packs.
int ReadPackMapHeaderBlocks(char *name, MAPHEADER *h, void *block1, void *block2)
{
    int ok;

    memset(h, 0, sizeof(MAPHEADER));
    if (!file_Exists(name))
        return 0;
    file_Open(name);
    file_Read(h, sizeof(MAPHEADER));
    if (h->magic[0] == 'B' && h->magic[1] == 'M' && h->magic[2] == 'S' && h->magic[3] == 0x11) {
        if (h->size1)
            file_Read(block1, h->size1);
        if (h->size2)
            file_Read(block2, h->size2);
        ok = 1;
    } else {
        memset(h, 0, sizeof(MAPHEADER));
        ok = 0;
    }
    file_Close();
    return ok;
}

// 0x416db0
void SetGroupState0(int group)
{
    g_Groups[group].state = 0;
}

// 0x416dd0
void SetGroupState1(int group)
{
    g_Groups[group].state = 1;
}

// 0x416df0
void SetGroupState2(int group)
{
    g_Groups[group].state = 2;
}

// 0x416e10: one block for all the object arrays, at a random offset of
// 0..15 times 8 bytes (from the tick count).
void AllocObjects(void)
{
    int offset = (GetTickCount() >> 2 & 0xf) * 8;

    g_ObjectMemory = (char *)malloc(0x243480 + offset);
    memset(g_ObjectMemory + offset, 0, 0x243480);
    g_Objects = (OBJECT *)(g_ObjectMemory + offset);
    g_ObjectsB = g_Objects + 256;
    g_Objects2 = g_ObjectsB + 1200;
    g_PathObjects = g_Objects2 + 1200;
    g_ObjectsEnd = (OBJECT *)((char *)g_PathObjects + 0x7d400);
}

// 0x416e80
void FreeObjects(void)
{
    free(g_ObjectMemory);
    g_Objects = 0;
    g_ObjectsB = 0;
    g_Objects2 = 0;
    g_PathObjects = 0;
    g_ObjectsEnd = 0;
}
