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
    used = g_SaveCount.used;
    return (int)((float)used / max * total);
}
