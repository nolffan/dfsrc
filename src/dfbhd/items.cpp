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
#include <stdio.h>
#include <string.h>
#include <string>
#include "object.h"
#include "objtype.h"
#include "ai.h"
#include "script.h"
#include "session.h"

// The header of a map file (0x268 bytes): "BMS" 0x11.
struct MAPHEADER {
    char magic[4];                              // +0x000
    char name[0x80];                            // +0x004
    char unknown084[0xa4 - 0x084];
    int numitems;                               // +0x0a4, at most 1200
    int numdecos;                               // +0x0a8, at most 1200
    int nummarkers;                             // +0x0ac, at most 768
    int numorganics;                            // +0x0b0, at most 256
    char unknown0b4[0x242 - 0x0b4];
    short size1;                                // +0x242, the size of the first block
    short unknown244;
    short size2;                                // +0x246, the size of the second block
    char unknown248[0x268 - 0x248];
};

extern "C" {
void ClearItems(void);
void StartObjects(void);
void DumpItems(char *map);
int LoadMapHeader(char *name, int disk);
int file_FileSizeEx(char *name);                              // 0x5646d0
void *file_LoadFileEx(char *name);                            // 0x564890
void mem_DumpStatsToFile(char *file);                         // 0x563d40
void *fmem_Free(void *p);                                     // 0x563a20
int Crc32(void *p, int size);                              // 0x4c6010
void ShowErrorBox(char *caption, char *text);                 // 0x46a790
void SetupObject(OBJECT *obj);
void ResetObjects(void);                                      // 0x4742a0 (bms.cpp)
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
void InitTeams(void);                                        // 0x40d740 (aiteam.cpp)
int file_SeekEx(int offset, int whence);                     // 0x564670
void SetMapHeader(int unknown);                              // 0x518630 (gpm.cpp)
void LoadTriggers(FILE *f);                                  // 0x445b40
int FindObjDef(int id);                                      // 0x466cc0
int NewDoor(void);                                           // 0x466df0
char **text_Find(void *res, char *label, char *name);        // 0x565120 (text.c)
void FreeObjects(void);
void Nothing(void);                                           // 0x5382e0 (folded empty function)
void FreeTeams(void);                                         // 0x40d770
void ClearTriggers(void);                                     // 0x445cf0
int file_SetDiskFirst(int on);                                // 0x563fa0
int file_CloseEx(void);                                       // 0x5641e0
int file_ExistsEx(char *name);                                // 0x564200
int file_OpenEx(char *name);                                  // 0x564380
int file_ReadEx(void *buf, int size);                          // 0x564610
int file_Exists(char *name);                                  // 0x564040
int file_Open(char *name);                                    // 0x564080
unsigned int file_Read(void *buf, unsigned int size);         // 0x564170
int file_Close(void);                                         // 0x564190
void SoldierInit2(OBJECT *obj, int event, int arg);         // 0x477310
void SoldierUpdate2(OBJECT *obj, int event, int arg);        // 0x477350
void PlayerSoldierUpdate(OBJECT *obj, int event, int arg);   // 0x47ca90
USERPOINT *FindUserPoint(MODEL *model, char *name);          // 0x518ab0
void PlaceMatrix(MATRIX *m, PLACE *place);                   // 0x55eee0
void PlaceMatrixEx(MATRIX *m, PLACE *place, int scale);      // 0x55f260
int AddShadow(OBJECT *obj, int kind);                        // 0x534c20 (shadow.cpp)
int NewModelInst(int a, char *file);                         // 0x4f67e0
void *LoadShadowMaterial(char *name);                        // 0x534af0
}

CAIBrain *GetBrain(OBJECT *obj);                             // 0x409640
CAITeam *GetTeam(int id);                                    // 0x40d7b0

extern "C" struct FILESTATE g_File;                          // 0xf65680 (file.c)
#define g_FileSource (*(int *)((char *)&g_File + 0x14))      // 0xf65694, g_File.diskFirst
extern OBJDEF *g_ObjDefs;                                    // 0x87a7c8 (itemdefs.cpp)
extern int g_NumObjDefs;                                     // 0x87a7cc
extern DOOR g_Doors[];                                       // 0x87a7d8 (itemdefs.cpp)
extern int g_Multiplayer;                                    // 0x9f2188 (links.cpp)
extern int g_MaxPlayers;                                     // 0x9f2198 (links.cpp)
extern int g_GameType;                                       // 0x9f21a4 (links.cpp)
extern int g_9f21c0;                                         // 0x9f21c0 (clientovr.cpp)
extern "C++" char g_9f2470[0x12c];                           // (its file)
#define g_9f2574 (*(int *)((char *)&g_9f2470 + 0x104))       // 0x9f2574
extern int g_NumDoors;                                       // 0x95b7d8 (itemdefs.cpp)

int g_NumObjects;                                            // 0x683f10
int g_NumObjects2;                                           // 0x683f14
OBJINFO g_ObjInfos[1456];                                    // 0x683f18
int g_NumPathObjects;                                        // 0x70ddd8
int g_NumObjectsB;                                           // 0x70dddc
int g_Unknown70dde0;                                         // 0x70dde0
AREA g_Areas[128];                                           // 0x70dde8
int g_NumRegions;                                            // 0x70ede8
REGION g_Regions[128];                                       // 0x70edf0
PATH g_Paths[128];                                           // 0x70fff0
int g_Unknown7143f0[8];                                      // 0x7143f0
int g_Unknown714410[8];                                      // 0x714410
GROUPSTATE g_Groups[64];                                     // 0x714430
int g_Unknown715690;                                         // 0x715690
extern "C" { MAPHEADER g_MapHeader; }                                       // 0x715698
OBJECT *g_Objects;                                           // 0x715900, 256 people
OBJECT *g_ObjectsB;                                          // 0x715904, 1200 static things
OBJECT *g_Objects2;                                          // 0x715908, 1200 vehicles and moving things
OBJECT *g_PathObjects;                                       // 0x71590c
OBJECT *g_ObjectsEnd;                                        // 0x715910
char *g_ObjectMemory;                                        // 0x715914

// 0x414c30: clears the objects, the paths, the groups, the data blocks
// of the objects, the doors and the triggers before a map is loaded.
void ClearItems(void)
{
    Nothing();
    FreeTeams();
    memset(&g_MapHeader, 0, sizeof(g_MapHeader));
    memset(g_Objects, 0, 256 * sizeof(OBJECT));
    memset(g_ObjectsB, 0, 1200 * sizeof(OBJECT));
    memset(g_Objects2, 0, 1200 * sizeof(OBJECT));
    memset(g_PathObjects, 0, 0x7d400);
    memset(g_ObjectsEnd, 0, 0x14e00);
    memset(g_Paths, 0, sizeof(g_Paths));
    // 0x1000 bytes: more than the block, it also clears g_Groups but its
    // last 0x20 bytes (the size of g_Groups, or one structure).
    memset(g_Unknown714410, 0, 0x1000);
    memset(g_ObjInfos, 0, sizeof(g_ObjInfos));
    memset(g_Doors, 0, 0xe1000);
    g_NumObjects = 0;
    g_NumObjectsB = 0;
    g_NumObjects2 = 0;
    g_NumPathObjects = 0;
    g_Unknown715690 = 0;
    memset(g_Unknown7143f0, 0, sizeof(g_Unknown7143f0));
    g_NumDoors = 0;
    ClearTriggers();
    strcpy(g_MapHeader.name, "No Name Loaded");
}

#ifndef OBJF
#define OBJF(o, T, off) (*(T *)((char *)(o) + (off)))
#endif

// An item of a map file (0xb0 bytes; the fields are not aligned).
#pragma pack(push, 1)
struct MAPITEM {
    int kind;                                   // +0x00, the id of the definition
    int name;                                   // +0x04, STRNAME%03i of PeopleNames
    int path;                                   // +0x08
    int flags;                                  // +0x0c
    VECTOR pos;                                 // +0x10
    int scale;                                  // +0x1c
    short unknown20;                            // +0x20
    short unknown22;                            // +0x22
    int unknown24;                              // +0x24
    int unknown28;                              // +0x28
    int unknown2c;                              // +0x2c
    int unknown30;                              // +0x30
    short yaw;                                  // +0x34, degrees
    short pitch;                                // +0x36, degrees
    short unknown38;                            // +0x38, degrees
    short unknown3a;                            // +0x3a
    short unknown3c;                            // +0x3c
    short unknown3e;                            // +0x3e
    short unknown40;                            // +0x40
    char unknown42;                             // +0x42
    char side;                                  // +0x43
    char maxplayers;                            // +0x44
    char minplayers;                            // +0x45
    char unknown46;                             // +0x46
    char unknown47;                             // +0x47
    char group;                                 // +0x48
    char unknown49;                             // +0x49
    char unknown4a;                             // +0x4a
    char unknown4b;                             // +0x4b, degrees
    char unknown4c;                             // +0x4c
    char unknown4d[0x54 - 0x4d];
    int unknown54;                              // +0x54
    int weapon;                                 // +0x58, STRWPNAME%03i of WPNames
    char unknown5c[0x61 - 0x5c];
    int unknown61;                              // +0x61
    char unknown65[0x6d - 0x65];
    int unknown6d;                              // +0x6d
    int unknown71;                              // +0x71
    char text[0x95 - 0x75];                     // +0x75
    char unknown95;                             // +0x95
    char unknown96;                             // +0x96
    char unknown97;
    short unknown98;                            // +0x98
    char unknown9a[0x9c - 0x9a];
    int unknown9c;                              // +0x9c
    int unknowna0;                              // +0xa0
    char unknowna4[0xa8 - 0xa4];
    char unknowna8;                             // +0xa8
    char unknowna9[0xb0 - 0xa9];
};
#pragma pack(pop)

// Marks the bit n (not 0) of g_Unknown7143f0 as used.
inline void SetItemBit(int n)
{
    if (n)
        ((char *)g_Unknown7143f0)[n / 8] |= 1 << (n - n / 8 * 8);
}

// near: the registers of some stores to the OBJINFO.
// 0x414d20: makes the object obj from the item of a map file. An item
// that is not for this game (the count of players, single or
// multiplayer, the type of game, the side) is not made. names is the text
// of the people names and of the waypoint names.
void InitMapItem(OBJECT *obj, MAPITEM *item, void *names)
{
    int idx;
    int flags;
    int n;
    char key[32];
    char **text;
    int i;
    int door;

    memset(obj, 0, sizeof(OBJECT));
    if (item->kind == 0x14b9) {
        if (g_Multiplayer || (g_GameFlags & 0x20))
            return;
        item->kind = g_9f2574 + 0x1387;
        OBJF(obj, int, 0x244) = g_9f2574;
    }
    idx = FindObjDef(item->kind);
    flags = item->flags;
    if ((flags & 0x10) && (!g_Multiplayer || g_MaxPlayers < item->minplayers))
        return;
    if ((flags & 0x20) && g_Multiplayer && g_MaxPlayers > item->maxplayers)
        return;
    if ((flags & 0x40) && g_Multiplayer)
        return;
    if ((flags & 0x80) && !g_Multiplayer)
        return;
    if (g_ObjDefs[idx].flags & 0x10000) {
        if (!g_Multiplayer)
            return;
        if (g_GameType != 1 && g_GameType != 3 && g_GameType != 8)
            return;
        if (g_9f21c0 != 4)
            return;
    } else if (g_9f21c0 != 4 && (item->side == 3 || item->side == 4))
        return;
    obj->pos.x = item->pos.x;
    obj->pos.y = item->pos.y;
    obj->pos.z = item->pos.z;
    obj->yaw = ((90 - item->yaw) << 16) / 360 << 16;
    obj->pitch = (item->pitch << 16) / 360 << 16;
    obj->side = item->side;
    obj->group = item->group;
    obj->pathid = item->path;
    OBJF(obj, char, 0x285) = item->unknown95;
    OBJF(obj, short, 0xe6) = item->unknown4c;
    OBJF(obj, char, 0x289) = item->unknowna8;
    obj->used = idx;
    obj->def = &g_ObjDefs[idx];
    if (item->unknown95)
        SetItemBit(item->unknown95);
    if (item->unknowna0)
        obj->unknown164 = item->unknowna0;
    obj->func22c = OBJF(&g_ObjDefs[idx], OBJFN, 0x10c);
    obj->func224 = OBJF(&g_ObjDefs[idx], OBJFN, 0x12c);
    OBJF(obj, int, 0x228) = OBJF(&g_ObjDefs[idx], int, 0x130);
    OBJF(obj, char, 0x286) = item->unknown96;
    obj->delay = g_Unknown715690 % 60;
    g_Unknown715690 += 11;
    if (item->name && names) {
        sprintf(key, "STRNAME%03i", item->name);
        text = text_Find(names, "PeopleNames", key);
        if (text && *text)
            strncpy((char *)obj + 0xc8, *text, 15);
    }
    if (item->flags & 0x200000)
        obj->flags |= 0x40000000;
    if (obj->def->flags & 0x100000) {
        NewObjInfo(obj);
        OBJF(obj->info, int, 0x114) = 0;
        memset((char *)obj->info + 0x144, 0, 16);
        OBJF(obj->info, int, 0x144) = item->unknown6d;
        OBJF(obj->info, int, 0x148) = item->unknown71;
        if (item->flags & 1)
            OBJF(obj->info, int, 0x34) |= 1;
        if (item->flags & 2)
            OBJF(obj->info, int, 0x34) |= 2;
        if (item->flags & 4)
            OBJF(obj->info, int, 0x34) |= 8;
        if (item->flags & 8)
            OBJF(obj->info, int, 0x34) |= 4;
        if (item->flags & 0x100)
            OBJF(obj->info, int, 0x34) |= 0x10;
        if (item->flags & 0x200)
            OBJF(obj->info, int, 0x34) |= 0x20;
        if (item->flags & 0x400)
            OBJF(obj->info, int, 0x34) |= 0x100;
        if (item->flags & 0x800)
            OBJF(obj->info, int, 0x34) |= 0x200;
        if (item->flags & 0x1000)
            OBJF(obj->info, int, 0x34) |= 0x400;
        if (item->flags & 0x2000)
            OBJF(obj->info, int, 0x34) |= 0x800;
        if (item->flags & 0x8000)
            OBJF(obj->info, int, 0x34) |= 0x8000;
        if (item->flags & 0x10000)
            OBJF(obj->info, int, 0x34) |= 0x10000;
        if (item->flags & 0x4000)
            OBJF(obj->info, int, 0x34) |= 0x40000;
        if (item->flags & 0x40000)
            OBJF(obj->info, int, 0x34) |= 0x80000;
        if (item->flags & 0x80000)
            OBJF(obj->info, int, 0x34) |= 0x100000;
        if (item->flags & 0x100000)
            OBJF(obj->info, int, 0x34) |= 0x200000;
        if (item->flags & 0x20000) {
            obj->doormask = 0x14000000;
            obj->speed = 0x10000;
        }
        OBJF(obj->info, char, 0x108) = item->unknown42;
        OBJF(obj->info, int, 0x80) = item->unknown46;
        OBJF(obj->info, int, 0x84) = item->unknown47;
        if (item->unknown20) {
            OBJF(obj->info, int, 0x90) = 100 - item->unknown20;
            if (OBJF(obj->info, int, 0x90) < 0)
                OBJF(obj->info, int, 0x90) = 0;
        } else
            OBJF(obj->info, int, 0x90) = 100;
        if (item->unknown22) {
            OBJF(obj->info, int, 0x94) = 100 - item->unknown22;
            if (OBJF(obj->info, int, 0x94) < 0)
                OBJF(obj->info, int, 0x94) = 0;
        } else
            OBJF(obj->info, int, 0x94) = 100;
        OBJF(obj->info, int, 0x98) = (item->unknown24 << 16) / 100;
        if ((OBJF(&g_MapHeader, int, 0x88) & 0x100000) && OBJF(obj->info, int, 0x98) > 0x4ccc)
            OBJF(obj->info, int, 0x98) -= 0x2666;
        OBJF(obj->info, int, 0x9c) = (item->unknown28 << 16) / 100;
        if (item->unknown9c)
            OBJF(obj->info, int, 0xa4) = item->unknown9c << 16;
        else
            OBJF(obj->info, int, 0xa4) = item->unknown30 << 16;
        if (item->unknown2c)
            OBJF(obj->info, int, 0xa8) = item->unknown2c << 16;
        else
            OBJF(obj->info, int, 0xa8) = item->unknown30 << 16;
        OBJF(obj->info, int, 0xac) = item->unknown30 << 16;
        OBJF(obj->info, int, 0x104) = (item->unknown38 << 16) / 360;
        OBJF(obj->info, int, 0xa0) = (item->unknown4b << 8) / 360;
        OBJF(obj->info, int, 0xb0) = item->unknown3a * 62;
        OBJF(obj->info, int, 0xb4) = item->unknown3c * 62;
        OBJF(obj->info, int, 0xb8) = item->unknown3e * 62;
        OBJF(obj->info, int, 0xbc) = item->unknown40 * 62;
        OBJF(obj->info, int, 0xc0) = item->unknown54 * 62;
        if (item->unknown49) {
            OBJF(obj->info, int, 0x11c) = 1;
            OBJF(obj->info, int, 0x13c) = item->unknown49;
            OBJF(obj->info, int, 0x140) = item->unknown4a;
        }
    }
    if (item->kind == 0x1775) {
        if (item->unknown3a)
            OBJF(obj, int, 0x118) = item->unknown3a * 62;
        else
            OBJF(obj, int, 0x118) = 0;
        OBJF(obj, int, 0x278) = item->unknown61;
        if (item->scale)
            obj->radius = item->scale << 16;
        else
            obj->radius = 0x10000;
        obj->unknown164 = item->weapon;
        OBJF(obj, short, 0x280) = item->unknown98;
        sprintf(key, "STRWPNAME%03i", item->weapon);
        text = text_Find(names, "WPNames", key);
        if (text && *text) {
            if (strlen(*text) > 15)
                (*text)[15] = 0;
            strcpy((char *)obj + 0xc8, *text);
        }
        if (item->flags & 0x400000)
            OBJF(obj, char, 0x287) = 1;
        else
            OBJF(obj, char, 0x287) = 0;
        OBJF(obj, char, 0x288) = 0;
    }
    if (item->kind == 0x17c8)
        strncpy((char *)obj + 0x18c, item->text, 31);
    if (item->kind == 0x1776) {
        if (item->scale)
            obj->radius = item->scale << 16;
        else
            obj->radius = 0x10000;
        obj->unknown164 = item->weapon;
    }
    if (item->kind == 0x17c8)
        obj->speed = item->unknown4a;
    if ((g_ObjDefs[idx].category == 5 || g_ObjDefs[idx].category == 2) && (g_ObjDefs[idx].flags & 0x80)) {
        n = g_ObjDefs[idx].numdoors;
        for (i = 1; i <= n; i++) {
            door = NewDoor();
            if (i == 1)
                obj->firstdoor = door;
            if (door > -1) {
                OBJF(&g_Doors[door], int, 0x00) = 0;
                OBJF(&g_Doors[door], int, 0x04) = 0;
                OBJF(&g_Doors[door], int, 0x0c) = OBJF(&g_ObjDefs[idx], int, 0x7a0);
                OBJF(&g_Doors[door], int, 0x08) = OBJF(&g_ObjDefs[idx], int, 0x79c);
                OBJF(&g_Doors[door], OBJECT *, 0x10) = obj;
                OBJF(&g_Doors[door], int, 0x14) = i;
            }
        }
    }
}

// The start function of a definition (OBJDEF+0x11c).
typedef void (*STARTFN)(OBJECT *obj);
#define DEF_START(def) (*(STARTFN *)((char *)(def) + 0x11c))

// 0x415590: starts the objects of the map: the vehicles and moving things,
// the static things, the path objects and the people.
void StartObjects(void)
{
    int i;
    OBJECT *o;

    for (i = 0; i < g_NumObjDefs; i++)
        *(int *)((char *)&g_ObjDefs[i] + 0xe0) = 0;
    for (i = 0; i < g_NumObjects2; i++)
        if (g_Objects2[i].def)
            SetupObject(&g_Objects2[i]);
    for (i = 0; i < g_NumObjectsB; i++)
        if (g_ObjectsB[i].def)
            SetupObject(&g_ObjectsB[i]);
    for (i = 0; i < g_NumObjects2; i++)
        if (g_Objects2[i].def && DEF_START(g_Objects2[i].def))
            DEF_START(g_Objects2[i].def)(&g_Objects2[i]);
    for (i = 0; i < g_NumObjectsB; i++)
        if (g_ObjectsB[i].def && DEF_START(g_ObjectsB[i].def))
            DEF_START(g_ObjectsB[i].def)(&g_ObjectsB[i]);
    for (i = 0; i < g_NumPathObjects; i++) {
        o = &g_PathObjects[i];
        if (o->def) {
            SetupObject(o);
            if (DEF_START(o->def))
                DEF_START(o->def)(o);
        }
    }
    ResetObjects();
    for (i = 0; i < g_NumObjects; i++) {
        o = &g_Objects[i];
        if (o->def) {
            SetupObject(o);
            if (DEF_START(o->def))
                DEF_START(o->def)(o);
        }
    }
}

#ifndef OBJF
#define OBJF(o, T, off) (*(T *)((char *)(o) + (off)))
#endif

// The squared length of a 16.16 vector, with one 64-bit sum.
#pragma warning(disable: 4035)
inline int FixedDot3(int x, int y, int z)
{
    __asm {
        mov eax, x
        imul x
        mov ebx, eax
        mov ecx, edx
        mov eax, y
        imul y
        add ebx, eax
        adc ecx, edx
        mov eax, z
        imul z
        add eax, ebx
        adc edx, ecx
        shrd eax, edx, 16
    }
}
#pragma warning(default: 4035)

extern int g_ShadowDetail;                                   // 0x9f20c4 (shadow.cpp)

// The index + 1 of a user point of a model, 0 when the model has none.
#define USERPOINTNO(model, up) ((char)(((up) - (model)->points)) + 1)

// near: 15 bytes over; the loop of the four user points keeps the offset
// in a register and the index in a slot (retail: the other way round).
// 0x415740: sets up an object of the map from its definition: the flags,
// the user points of the definition (TARGET, LOOK and four more names),
// the center and the size of the model, the matrix, the shadow.
void SetupObject(OBJECT *obj)
{
    OBJDEF *def = obj->def;
    MODEL *model = obj->model;
    int i;
    int k;
    int scale;
    int radius;
    MESH *box;
    int minx;
    int miny;
    int minz;
    int maxx;
    int maxy;
    int maxz;
    int sx;
    int sy;
    int sz;
    USERPOINT *up;
    char *name;
    int kind;

    if (def->flags & 0x100)
        obj->flags |= 0x80000000;
    i = 0;
    if (!def->maxhealth) {
        obj->flags |= 0x4000000c;
        OBJF(obj, char, 0x284) = (char)0xff;
    }
    scale = 0;
    if (model) {
        radius = model->unknown60;
        if (obj->unknown12c)
            scale = obj->unknown12c;
        else if (def->unknown184)
            scale = def->unknown184;
        if (!OBJF(def, char, 0x4f4)) {
            up = FindUserPoint(model, "TARGET");
            if (up)
                OBJF(obj->def, char, 0x4f4) = USERPOINTNO(model, up);
            else
                OBJF(obj->def, char, 0x4f4) = 0;
        }
        if (!OBJF(obj->def, char, 0x4f5)) {
            up = FindUserPoint(model, "LOOK");
            if (up)
                OBJF(obj->def, char, 0x4f5) = USERPOINTNO(model, up);
            else
                OBJF(obj->def, char, 0x4f5) = 0;
        }
        for (k = 0; k < 0x2c; k += 0xb, i++) {
            name = (char *)obj->def + 0x250 + k;
            if (*name) {
                up = FindUserPoint(model, name);
                if (up)
                    OBJF(obj->def, char, 0x28c + i) = USERPOINTNO(model, up);
                else
                    OBJF(obj->def, char, 0x28c + i) = 0;
            }
        }
        box = model->mesh;
        minx = 0x40000000;
        miny = 0x40000000;
        minz = 0x40000000;
        maxx = 0xc0000000;
        maxy = 0xc0000000;
        maxz = 0xc0000000;
        if (box->minx < 0x40000000)
            minx = box->minx;
        if (box->miny < 0x40000000)
            miny = box->miny;
        if (OBJF(box, int, 0x28) < 0x40000000)
            minz = OBJF(box, int, 0x28);
        if (box->maxx > (int)0xc0000000)
            maxx = box->maxx;
        if (box->maxy > (int)0xc0000000)
            maxy = box->maxy;
        if (OBJF(box, int, 0x2c) > (int)0xc0000000)
            maxz = OBJF(box, int, 0x2c);
        minx += (maxx - minx) >> 1;
        miny += (maxy - miny) >> 1;
        minz += (maxz - minz) >> 1;
        sx = abs(maxx - minx) >> 4;
        sy = abs(maxy - miny) >> 4;
        sz = abs(maxz - minz) >> 4;
        OBJF(obj, int, 0x268) = minx;
        OBJF(obj, int, 0x26c) = miny;
        OBJF(obj, int, 0x270) = minz;
        if (scale) {
            OBJF(obj, int, 0x268) = FixedMul(minx, scale);
            OBJF(obj, int, 0x26c) = FixedMul(OBJF(obj, int, 0x26c), scale);
            OBJF(obj, int, 0x270) = FixedMul(OBJF(obj, int, 0x270), scale);
            sx = FixedMul(sx, scale);
            sy = FixedMul(sy, scale);
            sz = FixedMul(sz, scale);
            radius = FixedMul(radius, scale);
        }
        OBJF(obj, int, 0x274) = ISqrt(FixedDot3(sx, sy, sz)) << 12;
        obj->radius = radius + 0x4000;
    }
    if (obj->unknown12c)
        PlaceMatrixEx(&OBJF(obj, MATRIX, 0x88), &obj->place, obj->unknown12c);
    else if (obj->def && obj->def->unknown184)
        PlaceMatrixEx(&OBJF(obj, MATRIX, 0x88), &obj->place, obj->def->unknown184);
    else
        PlaceMatrix(&OBJF(obj, MATRIX, 0x88), &obj->place);
    kind = obj->def->category;
    if ((obj->func224 == 0) | (kind == 6) | (kind == 5) | (kind == 2))
        obj->flags |= 0x80000;
    if (obj->info) {
        obj->info->home.x = obj->pos.x;
        OBJF(obj->info, int, 0x70) = obj->pos.y;
        OBJF(obj->info, int, 0x74) = obj->pos.z;
        OBJF(obj->info, int, 0x78) = obj->yaw;
    }
    def = obj->def;
    OBJF(obj, short, 0x146) = OBJF(def, short, 0x156);
    OBJF(obj, short, 0x148) = OBJF(def, short, 0x154);
    *(PLACE *)&obj->aim = obj->place;
    if (g_ShadowDetail > 0) {
        if (def->category == 3) {
            if (!obj->unknown15a)
                obj->unknown15a = AddShadow(obj, 1);
            if (!OBJF(obj, short, 0x15c))
                OBJF(obj, short, 0x15c) = NewModelInst((int)obj, (char *)obj->def + 0x3c);
        } else if (OBJF(def, char, 0x7c)) {
            if (!OBJF(def, void *, 0xe0))
                OBJF(obj->def, void *, 0xe0) = LoadShadowMaterial((char *)def + 0x7c);
            if (!obj->unknown15a && OBJF(obj->def, void *, 0xe0))
                obj->unknown15a = AddShadow(obj, 0);
        }
    }
}

// 0x415bc0: writes the items of the map to <map>.nfo.
void DumpItems(char *map)
{
    char name[16];
    char *p;
    FILE *f;
    int k;
    int n;
    int i;
    OBJECT *o;
    OBJINFO *info;

    strncpy(name, map, 15);
    p = strstr(name, ".");
    if (p)
        strcpy(p, ".nfo");
    f = fopen(name, "w+");
    if (!f)
        return;
    for (k = 0; k < 3; k++) {
        switch (k) {
        case 0:
            n = g_NumObjects;
            o = g_Objects;
            fprintf(f, "\nNumber of OITEMS (people and players):\t%d\n\n", n);
            break;
        case 1:
            n = g_NumObjectsB;
            o = g_ObjectsB;
            fprintf(f, "\nNumber of MITEMS (vehicles and moving things):\t%d\n\n", n);
            break;
        case 2:
            n = g_NumObjects2;
            o = g_Objects2;
            fprintf(f, "\nNumber of DITEMS (static things):\t%d\n\n", n);
            break;
        }
        for (i = 0; i < n; i++, o++) {
            info = o->info;
            if (info) {
                if (*((char *)info + 0x144))
                    fprintf(f, "Item AI (new):\t%s\t%s\n", (char *)o->def + 0x104, (char *)info + 0x144);
                else
                    fprintf(f, "Item AI (old):\t%s\n", (char *)o->def + 0x104);
            } else if (o->def)
                fprintf(f, "Item Static:\t%10s %s\n", (char *)o->def + 0x104, o->def);
            else
                fprintf(f, "Item CRASH PREVENTION/n");
        }
    }
    fprintf(f, "\n\n");
    fclose(f);
}

// near: retail keeps f in esi (spilled while data is there) and disk in
// ebx, and does not merge the two ends.
// 0x415d50: reads the header of a map file (from the disk with disk, else
// from the files) into g_MapHeader, and the checksum of the whole file.
// Returns 0 when it is not a "BMS" file of version 0x11 or later.
int LoadMapHeader(char *name, int disk)
{
    FILE *f = 0;
    int size;
    char text[128];

    g_Unknown70dde0 = 0xcccccccc;
    size = file_FileSizeEx(name);
    if (size != -1) {
        void *data = file_LoadFileEx(name);

        if (!data)
            mem_DumpStatsToFile("_crcfail.txt");
        else
            g_Unknown70dde0 = Crc32(data, size);
        fmem_Free(data);
    }
    if (disk) {
        f = fopen(name, "rb");
        if (!f)
            return 0;
        fread(&g_MapHeader, sizeof(g_MapHeader), 1, f);
    } else {
        if (!file_ExistsEx(name))
            return 0;
        file_OpenEx(name);
        file_ReadEx(&g_MapHeader, sizeof(g_MapHeader));
    }
    if (g_MapHeader.magic[0] != 'B' || g_MapHeader.magic[1] != 'M'
        || g_MapHeader.magic[2] != 'S' || g_MapHeader.magic[3] < 0x11) {
        if (disk)
            fclose(f);
        else
            file_CloseEx();
        return 0;
    }
    if (g_MapHeader.numitems > 1200) {
        sprintf(text, "Too many items %i (max is %i)", g_MapHeader.numitems, 1200);
        ShowErrorBox("Error", text);
    }
    if (g_MapHeader.numdecos > 1200) {
        sprintf(text, "Too many decorations %i (max is %i)", g_MapHeader.numdecos, 1200);
        ShowErrorBox("Error", text);
    }
    if (g_MapHeader.nummarkers > 768) {
        sprintf(text, "Too many markers %i (max is %i)", g_MapHeader.nummarkers, 768);
        ShowErrorBox("Error", text);
    }
    if (g_MapHeader.numorganics > 256) {
        sprintf(text, "Too many organics %i (max is %i)", g_MapHeader.numorganics, 256);
        ShowErrorBox("Error", text);
    }
    if (disk)
        fclose(f);
    else
        file_CloseEx();
    return 1;
}

// The number of a free bit of g_Unknown7143f0 (not 0), or 0.
inline char FreeItemBit(void)
{
    char n = 0;
    unsigned int i;
    int j;

    for (i = 0; i < 32; i++) {
        for (j = 0; j < 8; j++)
            if ((j || i) && !(((char *)g_Unknown7143f0)[i] & (1 << j))) {
                n = (char)(i * 8 + j);
                break;
            }
        if (n)
            break;
    }
    return n;
}

// near: the order of the blocks and the registers.
// 0x415f70: loads the items of a map file (from the disk with disk, else
// from the files): the header, the items, the decorations, the markers,
// the organics, the paths, the groups, the areas, the triggers and the
// regions. Then it makes the items that the definitions of the items and
// decorations attach (four names at OBJDEF+0x250). Returns 0 when the
// file is not a "BMS" file of version 0x11 or later.
int LoadMapItems(char *name, int disk)
{
    FILE *f = 0;
    int i;
    REGION *r;
    int t;
    int k;
    OBJECT *o;
    OBJECT *p;
    MAPITEM item;
    MAPITEM add;
    char text[128];

    ClearItems();
    Nothing();
    InitTeams();
    if (disk) {
        f = fopen(name, "rb");
        if (!f)
            return 0;
        fread(&g_MapHeader, sizeof(g_MapHeader), 1, f);
    } else {
        if (!file_ExistsEx(name))
            return 0;
        file_OpenEx(name);
        file_ReadEx(&g_MapHeader, sizeof(g_MapHeader));
    }
    if (g_MapHeader.magic[0] != 'B' || g_MapHeader.magic[1] != 'M'
        || g_MapHeader.magic[2] != 'S' || g_MapHeader.magic[3] < 0x11) {
        if (disk)
            fclose(f);
        else
            file_CloseEx();
        return 0;
    }
    if (g_MapHeader.numitems > 1200) {
        sprintf(text, "Too many items %i (max is %i)", g_MapHeader.numitems, 1200);
        ShowErrorBox("Error", text);
    }
    if (g_MapHeader.numdecos > 1200) {
        sprintf(text, "Too many decorations %i (max is %i)", g_MapHeader.numdecos, 1200);
        ShowErrorBox("Error", text);
    }
    if (g_MapHeader.nummarkers > 768) {
        sprintf(text, "Too many markers %i (max is %i)", g_MapHeader.nummarkers, 768);
        ShowErrorBox("Error", text);
    }
    if (g_MapHeader.numorganics > 256) {
        sprintf(text, "Too many organics %i (max is %i)", g_MapHeader.numorganics, 256);
        ShowErrorBox("Error", text);
    }
    if (g_MapHeader.size1) {
        if (disk)
            fseek(f, g_MapHeader.size1, SEEK_CUR);
        else
            file_SeekEx(g_MapHeader.size1, SEEK_CUR);
    }
    if (g_MapHeader.size2) {
        if (disk)
            fseek(f, g_MapHeader.size2, SEEK_CUR);
        else
            file_SeekEx(g_MapHeader.size2, SEEK_CUR);
    }
    for (i = 0; i < g_MapHeader.numitems; i++) {
        if (disk)
            fread(&item, 0xb0, 1, f);
        else
            file_ReadEx(&item, 0xb0);
        InitMapItem(&g_ObjectsB[i], &item, 0);
    }
    g_NumObjectsB = g_MapHeader.numitems;
    for (i = 0; i < g_MapHeader.numdecos; i++) {
        if (disk)
            fread(&item, 0xb0, 1, f);
        else
            file_ReadEx(&item, 0xb0);
        InitMapItem(&g_Objects2[i], &item, 0);
    }
    g_NumObjects2 = g_MapHeader.numdecos;
    for (i = 0; i < g_MapHeader.nummarkers; i++) {
        if (disk)
            fread(&item, 0xb0, 1, f);
        else
            file_ReadEx(&item, 0xb0);
        InitMapItem(&g_PathObjects[i], &item, 0);
    }
    g_NumPathObjects = g_MapHeader.nummarkers;
    for (i = 0; i < g_MapHeader.numorganics; i++) {
        if (disk)
            fread(&item, 0xb0, 1, f);
        else
            file_ReadEx(&item, 0xb0);
        InitMapItem(&g_Objects[i], &item, 0);
    }
    g_NumObjects = g_MapHeader.numorganics;
    SetMapHeader(OBJF(&g_MapHeader, int, 0x84));
    if (disk)
        fread(g_Paths, sizeof(PATH), 128, f);
    else
        file_ReadEx(g_Paths, sizeof(g_Paths));
    for (i = 0; i < 128; i++)
        if (g_Paths[i].count == 1)
            g_Paths[i].flags |= 1;
    for (i = 0; i < 64; i++) {
        int rec[8];

        if (disk)
            fread(rec, sizeof(rec), 1, f);
        else
            file_ReadEx(rec, sizeof(rec));
        OBJF(&g_Groups[i], int, -0x20) = rec[0];
        OBJF(&g_Groups[i], int, 0x10) = rec[2];
        OBJF(&g_Groups[i], int, 0x14) = rec[3];
    }
    for (i = 0; i < 32; i++) {
        char skip[20];

        if (disk)
            fread(skip, sizeof(skip), 1, f);
        else
            file_ReadEx(skip, sizeof(skip));
    }
    for (i = 0; i < OBJF(&g_MapHeader, short, 0x240); i++) {
        if (disk)
            fread(&g_Areas[i], sizeof(AREA), 1, f);
        else
            file_ReadEx(&g_Areas[i], sizeof(AREA));
    }
    LoadTriggers(f);
    if (disk)
        fread(&g_NumRegions, 4, 1, f);
    else
        file_ReadEx(&g_NumRegions, 4);
    for (i = 0; i < g_NumRegions; i++) {
        r = &g_Regions[i];
        if (disk)
            fread(r, sizeof(REGION), 1, f);
        else
            file_ReadEx(r, sizeof(REGION));
        if (r->x1 > r->x2) {
            t = r->x1;
            r->x1 = r->x2;
            r->x2 = t;
        }
        if (r->y1 > r->y2) {
            t = r->y1;
            r->y1 = r->y2;
            r->y2 = t;
        }
        if (r->z1 > r->z2) {
            t = r->z1;
            r->z1 = r->z2;
            r->z2 = t;
        }
    }
    if (disk)
        fclose(f);
    else
        file_CloseEx();
    for (i = 0; i < g_NumObjectsB; i++) {
        o = &g_ObjectsB[i];
        for (k = 0; k < 4; k++) {
            if (!o->def || !*((char *)o->def + 0x250 + k * 0xb))
                continue;
            memset(&add, 0, sizeof(add));
            if (!OBJF(o, char, 0x285)) {
                OBJF(o, char, 0x285) = FreeItemBit();
                SetItemBit(OBJF(o, char, 0x285));
            }
            p = &g_ObjectsB[g_MapHeader.numitems];
            add.kind = OBJF(o->def, int, 0x27c + k * 4);
            add.side = o->side;
            add.group = (char)o->group;
            add.unknown95 = OBJF(o, char, 0x285);
            add.pos.x = o->pos.x;
            add.pos.y = o->pos.y;
            add.pos.z = o->pos.z;
            add.yaw = (short)o->yaw;
            add.pitch = (short)o->pitch;
            InitMapItem(p, &add, 0);
            g_MapHeader.numitems++;
            p->flags = o->flags;
            p->carrier = o;
            OBJF(p, char, 0x284) = (char)k;
        }
    }
    for (i = 0; i < g_NumObjects2; i++) {
        o = &g_Objects2[i];
        for (k = 0; k < 4; k++) {
            if (!o->def || !*((char *)o->def + 0x250 + k * 0xb))
                continue;
            memset(&add, 0, sizeof(add));
            if (!OBJF(o, char, 0x285)) {
                OBJF(o, char, 0x285) = FreeItemBit();
                SetItemBit(OBJF(o, char, 0x285));
            }
            p = &g_ObjectsB[g_MapHeader.numitems];
            add.kind = OBJF(o->def, int, 0x27c + k * 4);
            add.side = o->side;
            add.group = (char)o->group;
            add.unknown95 = OBJF(o, char, 0x285);
            add.pos.x = o->pos.x;
            add.pos.y = o->pos.y;
            add.pos.z = o->pos.z;
            add.yaw = (short)o->yaw;
            add.pitch = (short)o->pitch;
            InitMapItem(p, &add, 0);
            g_MapHeader.numitems++;
            p->flags = o->flags;
            p->carrier = o;
            OBJF(p, char, 0x284) = (char)k;
        }
    }
    g_NumObjectsB = g_MapHeader.numitems;
    return 1;
}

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
            if (obj->func224 == SoldierInit2 || obj->func224 == SoldierUpdate2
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

// The statistics of the game (srvgame.cpp, 0x9eaa30; 0x84 bytes).
struct GAMESTATS {
    int n[0x84 / 4];
};

// The counts of the save games (savegame.cpp, 0x9eaaac).
struct SAVECOUNT {
    unsigned int max : 8;                       // +0x00
    unsigned int used : 8;                      // +0x01
};

extern GAMESTATS g_Stats;                                    // 0x9eaa30
#define g_SaveCount (*(SAVECOUNT *)((char *)&g_Stats + 0x7c)) // 0x9eaaac, a field of g_Stats

// near: retail adds the first two terms as two loaded values (faddp), and
// takes `used` with xor edx,edx; mov dl,ch.
// 0x416eb0: a rating of the mission from the statistics, scaled by the
// part of the save games that were used.
// near: retail loads n[7] with fild and adds it with faddp; ours uses
// fiadd. The form `total = (float)g_Stats.n[7]; total = (float)(n[9] +
// n[21]) + total;` is identical, but then the linked check finds that
// srvgame.cpp ObjectKilled (0x4a5e60) names g_Stats fields 0x30 bytes
// too high (retail: 0x9eaa48..0x9eaa74), and it is no longer identical.
// Use that form when srvgame.cpp is corrected.
extern "C" int MissionRating(void)
{
    float total = (float)(g_Stats.n[9] + g_Stats.n[21]) + (float)g_Stats.n[7];
    int max;
    int used;

    total += g_Stats.n[11] + g_Stats.n[23];
    total += g_Stats.n[13] + g_Stats.n[25];
    total += g_Stats.n[17] + g_Stats.n[29];
    total += g_Stats.n[15] + g_Stats.n[27];
    total += g_Stats.n[19];

    total *= 0.25f;
    if (total < 0.0f)
        total = 0.0f;
    max = g_SaveCount.max;
    if (max < 1)
        max = 1;
    else if (max > 9)
        max = 9;
    used = ((unsigned char *)&g_SaveCount)[1];
    return (int)((float)used / max * total);
}
