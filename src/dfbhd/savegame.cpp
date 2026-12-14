// savegame.cpp -- the save and the load of a single player game (the
// texts STROVER_SAVEGAME* and STROVER_LOADGAME* of the section
// "Overlays"), and the objects of the world by their identifier: the
// search, the copy of a template into a free object, the change of a
// group, the areas that the replay records, the take and the drop of an
// object that a soldier carries.
// Reconstructed for dfsrc from dfbhd.exe (0x43c000..0x43d6a0). The name
// of the file is ours.

#include "dfint.h"
#include <stdio.h>
#include <string.h>
#include "object.h"
#include "objtype.h"
#include "nlib.h"
#include "sky.h"
#include "player.h"

// The fields of OBJECT that object.h does not name yet.
#define OBJ_INT(o, off) (*(int *)((char *)(o) + (off)))
#define OBJ_CHAR(o, off) (*((char *)(o) + (off)))

// The counts of the save games (0x9eaaac).
struct SAVECOUNT {
    unsigned int max : 8;                       // +0x00
    unsigned int used : 8;                      // +0x01
};

// An empty object (the two initialisers 0x43c000 and 0x43c010).
struct SAVEEMPTY {
    SAVEEMPTY() {}
};

// The bounds of a part of a mesh (MESHPART+0x40).
struct PARTBOUNDS {
    char unknown00[0x40];
    int x1, x2;                                 // +0x40
    int y1, y2;                                 // +0x48
    int z1, z2;                                 // +0x50
    char unknown58[0x80 - 0x58];
};

// An area of the map (0x20 bytes, 0x70dde8).
struct AREA {
    int unknown00;
    int x1, x2;                                 // +0x04
    int y1, y2;                                 // +0x0c
    int z1, z2;                                 // +0x14
    unsigned int flags;                         // +0x1c, 1: the player must stay in it, 2: the heights count
};

// The trigger data that GroupInArea tests.
struct AREATEST {
    char unknown00[0x0c];
    int group;                                  // +0x0c
    int area;                                   // +0x10
};

// A mark of the replay (0x28 bytes).
struct REPLAYMARK {
    int flags;                                  // +0x00
    int kind;                                   // +0x04
    int x1, x2;                                 // +0x08
    int y1, y2;                                 // +0x10
    int z1, z2;                                 // +0x18
    DFINT value;                                  // +0x20
    int time;                                   // +0x24, the marks with a time
};

// The slot of a player that CreateSoldier makes the soldier of.
struct PLAYERSLOT {
    char unknown00[0x0c];
    char unknown0c;                             // +0x0c
    char unknown0d[0x18 - 0x0d];
    OBJECT *obj;                                // +0x18
    char unknown1c[0x90 - 0x1c];
    char side;                                  // +0x90
};

// A position of an artillery round.
struct ARTYPOS {
    int x, y, z;                                // +0x00
    int unknown0c;                              // +0x0c
};

// The position of a round of a fire mission.
struct ROUNDPOS {
    int x, y, z;
    int yaw;
    int pitch;
    int unknown14;
};

struct SOUNDFILE;
struct PARTDEF;

extern "C" {
void Report(char *text, int color, int unknown);             // 0x462eb0
char *MenuText(char *section, char *key);                    // 0x4b4e50
OBJINFO *NewObjInfo(OBJECT *obj);                            // 0x416880
void NewAnimObj(OBJECT *obj);                             // 0x414960
void CountAliveGroups(void);                                    // 0x416a10
int ReadSaveGame(char *name);                                // 0x46e4a0
unsigned char WriteSaveGame(char *name, DFINT unknown);                // 0x470200
int TestSaveFile(DFINT a, DFINT b);                             // 0x472030
void SaveFileName(int a, char *player, int slot, char *name); // 0x4721d0
void ResetObjects(void);                                    // 0x4742a0
extern "C++" void ChangeTeam(OBJECT *obj, int group, int newgroup);    // 0x40e050
PARTDEF *AmmoParticle(int id);                               // 0x40f280
void FlagTaken(OBJECT *holder, OBJECT *obj);             // 0x4a6b20
void ServerDoor(OBJECT *obj);                             // 0x4ace00
void FallObject(OBJECT *obj, int event, int arg);         // 0x473490
void FindObjectPlane(OBJECT *obj);                           // 0x475460
void FireRound(ROUNDPOS *pos, OBJECT *obj, int delay);   // 0x48ed90
void AddHole(void *list, VECTOR *pos, OBJECT *obj, int a, int b, int c, int d, int e); // 0x492c50
EVENT *GetEvent(void);                                       // 0x494110
void PlaySound3(DFINT sound, VECTOR *pos, OBJECT *src);        // 0x4be5d0
void PlaySoundDelayed(SOUNDFILE *sound, VECTOR *pos, OBJECT *src); // 0x4be660
void PlaySound2(DFINT sound, VECTOR *pos);                     // 0x4be910
void RemoveObjectScars(OBJECT *obj);                             // 0x528be0
int GroundHeight(int x, int y);                              // 0x5409a0
void SpawnEffect(DFINT a, DFINT b, VECTOR *pos, int sound);      // 0x55c0e0
void SinCos2(int angle, int *sin, int *cos);                 // 0x55e6e0
int Random(void);                                            // 0x55e820
void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out);     // 0x560160
SOUNDFILE *FindSoundSet(char *name, void *sets);             // 0x562a40
int FindObjDef(int id);                                      // 0x466cc0
void LoadItem(int item);                                     // 0x43d6a0
int GetCammo(int character, int slot);                       // 0x418f20
void SetupObject(OBJECT *obj);                             // 0x415740
int LoadAnimMap(char *name, int magic, struct ANIMOBJ **obj); // 0x413260
void SetModelFns(void *model);                             // 0x414840
void PlacePlayer(struct PLAYERSLOT *p, int a);             // 0x4abc50
}

extern OBJECT *g_Objects;                                    // 0x715900, 256
extern OBJECT *g_ObjectsB;                                   // 0x715904, 1200 static things
extern OBJECT *g_Objects2;                                   // 0x715908, 1200 vehicles
extern OBJECT *g_PathObjects;                                // 0x71590c, 768
extern OBJECT *g_ObjectsEnd;                                 // 0x715910, 128
extern int g_NumObjects;                                     // 0x683f10
extern int g_NumObjects2;                                    // 0x683f14
extern int g_NumObjectsB;                                    // 0x70dddc
extern int g_Multiplayer;                                    // 0x9f2188
extern int g_IsHost;                                         // 0x9f2190
extern int g_9f25a4;                                         // 0x9f25a4
extern char g_9f1f62[];                                      // 0x9f1f62
// A field of g_Stats (0x9eaa30, a GAMESTATS of srvgame.cpp: 0x84 bytes).
struct GAMESTATS;
extern GAMESTATS g_Stats;                                    // 0x9eaa30
#define g_SaveCount (*(SAVECOUNT *)((char *)&g_Stats + 0x7c)) // 0x9eaaac
extern int g_GameState;                                      // 0x9f3704
extern char g_LoadName[0x20];                                // 0x7f5a30
extern int g_7fab10;                                         // 0x7fab10
extern int g_LoadError;                                      // 0x7fab14, 1: failed, 2: no file
extern int g_ArtySound;                                      // 0xe91d68
extern struct AMMODEF *g_KzM406HE;                                     // 0xa11484
extern DFINT g_HitSound;                                       // 0xa02134
extern DFINT g_TakeSound;                                      // 0xa021a0
extern int g_FlagReturn;                                     // 0x9f21e4
extern char g_SoundBank[];                                   // 0x9fb900
// Fields of g_MapHeader (0x715698, a MAPHEADER of items.cpp: 0x268 bytes).
struct MAPHEADER;
extern "C" MAPHEADER g_MapHeader;                            // 0x715698
#define g_NumAreas (*(short *)((char *)&g_MapHeader + 0x240)) // 0x7158d8
extern AREA g_Areas[];                                       // 0x70dde8
extern int g_OutTime;                                        // 0x7f832c
extern REPLAYMARK g_Marks2[0xff];                            // 0x7f2e50
extern REPLAYMARK g_Marks1[0xff];                            // 0x7f5a50
extern REPLAYMARK g_TimedMarks[0xff];                        // 0x7f8330
extern int g_NumMarks1;                                      // 0x7fab08
extern int g_NumMarks2;                                      // 0x7fab0c
extern int g_7f569c;                                         // 0x7f569c
#define g_Unknown71571c (*(int *)((char *)&g_MapHeader + 0x84)) // 0x71571c
extern OBJDEF *g_ObjDefs;                                    // 0x87a7c8
extern int g_9f217c;                                         // 0x9f217c, -1: easy, 1: hard

SAVEEMPTY g_SaveEmpty1;
SAVEEMPTY g_SaveEmpty2;
int g_OverlayColor = -1;                                     // 0x625d34

extern "C" {

void AddMarker(int x, int y, int z, int r, int kind, int flags, int perm, int value);
void AddTimedMark(VECTOR *p, int r, int kind, int flags, int perm, DFINT value, int time);

// 0x43c020: tests that a height is under the water.
int BelowWater(int z)
{
    return z <= g_Sky.water - 0x8000;
}

// Finds the object of an identifier in a list.
inline OBJECT *FindInList(OBJECT *list, int count, int id)
{
    OBJECT *o = list;
    int i;

    for (i = 0; i < count; i++, o++) {
        if (o->def && o->pathid == id)
            return o;
    }
    return 0;
}

// 0x43c040: finds an object by its identifier.
OBJECT *FindObjectById(int id)
{
    OBJECT *o;

    if ((o = FindInList(g_Objects, 0x100, id)) != 0)
        return o;
    if ((o = FindInList(g_ObjectsB, 0x4b0, id)) != 0)
        return o;
    if ((o = FindInList(g_Objects2, 0x4b0, id)) != 0)
        return o;
    if ((o = FindInList(g_PathObjects, 0x300, id)) != 0)
        return o;
    if ((o = FindInList(g_ObjectsEnd, 0x80, id)) != 0)
        return o;
    return 0;
}

// 0x43c120: tests that p points to an object of the world.
int IsObject(OBJECT *p)
{
    if (p >= g_Objects && p < g_PathObjects)
        return ((unsigned int)p - (unsigned int)g_Objects) % sizeof(OBJECT) == 0;
    return 0;
}

// 0x43c150
int Unknown43c150(DFINT a, DFINT b)
{
    return TestSaveFile(a, b);
}

// 0x43c170: saves the game in a slot (-1: the next one). Returns 1 when
// the game was saved.
int SaveGame(int slot, DFINT unknown)
{
    char name[0x20];
    char text[0x80];

    if (slot == -1)
        slot = g_SaveCount.max - g_SaveCount.used + 1;
    if (!g_Multiplayer && !(g_PlayerState.player->flags & 4)) {
        SaveFileName(g_9f25a4, g_9f1f62, slot, name);
        switch (WriteSaveGame(name, unknown)) {
        case 0:
            sprintf(text, MenuText("Overlays", "STROVER_SAVEGAME"), g_SaveCount.used);
            Report(text, g_OverlayColor, 0x3a2);
            g_OverlayColor ^= 0x3f3f3f;
            return 1;
        case 1:
            Report(MenuText("Overlays", "STROVR_NO_SAVES_LEFT"), g_OverlayColor, 0x3a2);
            break;
        case 2:
            Report(MenuText("Overlays", "STROVR_NO_MIS"), g_OverlayColor, 0x3a2);
            break;
        case 3:
            Report(MenuText("Overlays", "STROVR_NO_FILE"), g_OverlayColor, 0x3a2);
            break;
        case 4:
            Report(MenuText("Overlays", "STROVR_NO_WRITE"), g_OverlayColor, 0x3a2);
            break;
        }
        Report(MenuText("Overlays", "STROVER_SAVEGAMEFAIL"), g_OverlayColor, 0x3a2);
        g_OverlayColor ^= 0x3f3f3f;
    }
    return 0;
}

// 0x43c300: reports an error of the last load.
void ReportLoadError(void)
{
    if (g_LoadError == 1)
        Report(MenuText("Overlays", "STROVER_LOADGAMEFAIL"), g_OverlayColor, 0x3a2);
    if (g_LoadError == 2)
        Report(MenuText("Overlays", "STROVER_SAVEGAME_FNF"), g_OverlayColor, 0x3a2);
    g_LoadError = 0;
}

// 0x43c370: loads the game of g_LoadName.
int LoadGame(void)
{
    int disk = file_SetDiskFirst(1);

    if (!g_Multiplayer) {
        if (file_ExistsEx(g_LoadName)) {
            if (ReadSaveGame(g_LoadName)) {
                ResetObjects();
                CountAliveGroups();
                Report(MenuText("Overlays", "STROVER_LOADGAME"), g_OverlayColor, 0x136);
                g_OverlayColor ^= 0x3f3f3f;
                file_SetDiskFirst(disk);
                g_LoadError = 0;
                return 1;
            }
            Report(MenuText("Overlays", "STROVER_LOADGAMEFAIL"), g_OverlayColor, 0x3a2);
            g_OverlayColor ^= 0x3f3f3f;
            file_SetDiskFirst(disk);
            g_LoadError = 1;
            return 0;
        }
        g_LoadError = 2;
    }
    file_SetDiskFirst(disk);
    return 0;
}

// 0x43c470: asks for the load of a save game file.
void RequestLoad(char *name)
{
    int disk = file_SetDiskFirst(1);

    if (!g_Multiplayer && name && file_ExistsEx(name)) {
        g_GameState = 4;
        g_7fab10 = 1;
        strncpy(g_LoadName, name, 0x1f);
    }
    file_SetDiskFirst(disk);
}

// 0x43c4d0: asks for the load of a save game slot.
void RequestLoadSlot(int slot)
{
    char name[0x104];

    SaveFileName(g_9f25a4, g_9f1f62, slot, name);
    RequestLoad(name);
}

// Marks an object as changed.
inline void Touch(OBJECT *o)
{
    if (o) {
        if (OBJ_CHAR(o, 0x267))
            OBJ_CHAR(o, 0x267) = 0;
        OBJ_CHAR(o, 0x267) = 1;
    }
}

// The item of the soldier of a class.
inline float SoldierItem(int cls)
{
    switch (g_Unknown71571c) {
    case 1:
        return (float)GetCammo(cls, 10);
    case 2:
        return (float)GetCammo(cls, 12);
    default:
        return (float)GetCammo(cls, 11);
    }
}

// 0x43c560: makes the soldier of a player in a free object of g_Objects.
// near: retail does not pop the arguments of GetCammo in each case of
// SoldierItem: it pops them with the argument of FindObjDef (add $0xc).
// Tried: SoldierItem with a float or int local and break, as if/else, and
// the switch written in CreateSoldier.
OBJECT *CreateSoldier(PLAYERSLOT *p, int ammo, int unused, int cls)
{
    OBJDEF *def;
    OBJECT *o;
    int id, i;
    short health;

    id = FindObjDef((int)SoldierItem(cls));
    def = &g_ObjDefs[id];
    for (i = 0, o = g_Objects; i < 0x100; i++, o++) {
        if (!o->used)
            break;
    }
    if (i >= 0x100)
        return 0;
    if (i >= g_NumObjects)
        g_NumObjects = i + 1;
    o = &g_Objects[i];
    memset(o, 0, sizeof(OBJECT));
    OBJ_CHAR(o, 0x124) = p->unknown0c;
    p->obj = o;
    o->used = id;
    o->def = def;
    o->side = p->side;
    o->flags |= 3;
    o->func224 = (OBJFN)OBJ_INT(def, 0x12c);
    PlacePlayer(p, 0);
    Touch(o);
    o->model = def->model;
    o->unknown2c = OBJ_INT(def, 0xc0);
    OBJ_INT(o, 0x30) = OBJ_INT(def, 0xc4);
    OBJ_INT(o, 0x154) = OBJ_INT(def, 0x170);
    NewObjInfo(o);
    SetupObject(o);
    if (OBJ_CHAR(o->def, 0x9c)) {
        LoadAnimMap((char *)o->def + 0x9c, 0x2a5a8ead, 0);
        SetModelFns(o->def->model);
        SetModelFns((void *)OBJ_INT(o->def, 0xc8));
        NewAnimObj(o);
    }
    o->flags &= ~2;
    ResetObjects();
    if (OBJ_INT(o->def, 0x11c))
        ((void (*)(OBJECT *))OBJ_INT(o->def, 0x11c))(o);
    o->flags |= 3;
    o->group = 1;
    OBJ_INT(o, 0x16c) = ammo;
    o->func22c = (OBJFN)OBJ_INT(def, 0x10c);
    OBJ_INT(o, 0x228) = OBJ_INT(def, 0x130);
    health = 0;
    if (o->def) {
        health = o->def->maxhealth;
        if (!g_Multiplayer && o == g_PlayerState.player) {
            if (g_9f217c == -1)
                health *= 2;
            else if (g_9f217c == 1)
                health /= 2;
        }
    }
    if (o->health < health)
        o->health = health;
    *(short *)((char *)o + 0xe4) = *(short *)((char *)def + 0x15e);
    OBJ_INT(o, 0x244) = (char)cls;
    return o;
}

// 0x43c7d0: copies a template into a free object of g_Objects.
OBJECT *CopyToObjects(OBJECT *t)
{
    OBJECT *o;
    int i;

    if (t->used) {
        for (i = 0, o = g_Objects; i < 0x100; i++, o++) {
            if (!o->used && !OBJ_INT(o, 0x298)) {
                *o = *t;
                if (i + 1 > g_NumObjects)
                    g_NumObjects = i + 1;
                if (o->def->flags & 0x100000) {
                    NewObjInfo(o);
                    if (!o->info)
                        return 0;
                    *o->info = *t->info;
                    o->info->brain = 0;
                }
                OBJ_INT(o, 0x27c) = 0;
                NewAnimObj(o);
                Touch(o);
                return o;
            }
        }
    }
    return 0;
}

// 0x43c890: copies a template into a free object of g_ObjectsB.
OBJECT *CopyToObjectsB(OBJECT *t)
{
    OBJECT *o;
    int i;

    if (t->used) {
        for (i = 0, o = g_ObjectsB; i < 0x4b0; i++, o++) {
            if (!o->used && !OBJ_INT(o, 0x298)) {
                *o = *t;
                if (i + 1 > g_NumObjectsB)
                    g_NumObjectsB = i + 1;
                if (o->def->flags & 0x100000) {
                    NewObjInfo(o);
                    if (!o->info)
                        return 0;
                    *o->info = *t->info;
                }
                Touch(o);
                return o;
            }
        }
    }
    return 0;
}

// 0x43c930: copies a template into a free object of the list of its
// kind.
OBJECT *SpawnObject(OBJECT *t)
{
    OBJECT *o;
    int i, kind;

    if (!t->used)
        return 0;
    kind = t->def->category;
    if (kind == 3) {
        for (i = 0, o = g_Objects; i < 0x100; i++, o++) {
            if (!o->used) {
                *o = *t;
                if (i + 1 > g_NumObjects)
                    g_NumObjects = i + 1;
                if (o->def->flags & 0x100000) {
                    NewObjInfo(o);
                    if (!o->info)
                        return 0;
                    *o->info = *t->info;
                    o->info->brain = 0;
                }
                OBJ_INT(o, 0x27c) = 0;
                NewAnimObj(o);
                Touch(o);
                return o;
            }
        }
        return 0;
    } else if (kind == 6 || kind == 1) {
        for (i = 0, o = g_ObjectsB; i < 0x4b0; i++, o++) {
            if (!o->used) {
                *o = *t;
                if (i + 1 > g_NumObjectsB)
                    g_NumObjectsB = i + 1;
                if (o->def->flags & 0x100000) {
                    NewObjInfo(o);
                    if (!o->info)
                        return 0;
                    *o->info = *t->info;
                }
                Touch(o);
                return o;
            }
        }
        return 0;
    } else if (kind == 5 || kind == 2) {
        for (i = 0, o = g_Objects2; i < 0x4b0; i++, o++) {
            if (!o->used) {
                *o = *t;
                if (i + 1 > g_NumObjects2)
                    g_NumObjects2 = i + 1;
                if (o->def->flags & 0x100000) {
                    NewObjInfo(o);
                    if (!o->info)
                        return 0;
                    *o->info = *t->info;
                }
                Touch(o);
                return o;
            }
        }
        return 0;
    }
    return 0;
}

// 0x43cb00: the rounds of an artillery strike at pos (n at most 8): the
// sound, the explosion, the marks of the replay and, in a single player
// game, the rounds around it.
// The two Random() values in locals before the stores (as FireSmoke) and
// two loops "for (i = 0; i < n; i++)" give the retail loops (each tests n).
void FireArty(OBJECT *obj, ARTYPOS *pos, int n)
{
    int a;
    int b;
    ROUNDPOS r;
    PARTDEF *part;
    int i;

    if (n > 8)
        n = 8;
    SpawnEffect(0, 0, (VECTOR *)pos, g_ArtySound);
    AddHole(g_KzM406HE, (VECTOR *)pos, obj, 0, 0, 0, 0, 0);
    if (obj)
        part = AmmoParticle(OBJ_INT(obj, 0x16c));
    else
        part = AmmoParticle(0);
    PlaySoundDelayed((SOUNDFILE *)part, (VECTOR *)pos, obj);
    AddMarker(pos->x, pos->y, pos->z, 0xc80000, 0, 0, 0, 0);
    if (!g_Multiplayer) {
        n >>= 1;
        r.x = pos->x;
        r.y = pos->y;
        r.z = pos->z;
        for (i = 0; i < n; i++) {
            a = Random() << 16;
            b = Random() << 15;
            r.yaw = pos->unknown0c + a;
            r.pitch = b;
            FireRound(&r, obj, (Random() | 0x100) * 20);
        }
        for (i = 0; i < n; i++) {
            a = Random() << 16;
            b = Random() << 16;
            r.yaw = pos->unknown0c + a;
            r.pitch = b;
            FireRound(&r, obj, (Random() | 0x100) * 20);
        }
    }
}

// 0x43cc60: the sound of a hit on a part of an object.
void PartHitSound(OBJECT *obj, int part, DFINT unused, VECTOR *pos)
{
    MODEL *model;
    MODELMATRIXFN fn;
    MATRIX *m;
    PARTBOUNDS *b;
    int dx, dy, dz;
    VECTOR lo, hi;

    if (part && !(obj->hitmask & (1 << part)) && obj->def) {
        model = obj->model;
        fn = model->matrix;
        m = fn(model->mesh, obj, 0);
        b = (PARTBOUNDS *)&model->mesh->parts[part];
        if (m) {
            dx = b->x2 - b->x1;
            dy = b->y2 - b->y1;
            dz = b->z2 - b->z1;
            if (dy > dx && dx < dz)
                FixedMul(dy, dz);
            else if (dy < dx && dy < dz)
                FixedMul(dx, dz);
            else
                FixedMul(dx, dy);
            lo.x = b->x1;
            lo.y = b->y1;
            lo.z = b->z1;
            TransformPoint(m, &lo, &lo);
            hi.x = b->x2;
            hi.y = b->y2;
            hi.z = b->z2;
            TransformPoint(m, &hi, &hi);
            PlaySound3(g_HitSound, pos, obj);
        }
    }
}

// 0x43cd80: moves the objects of a group to another group.
void ChangeGroup(int group, int newgroup)
{
    OBJECT *o;
    int i;

    if (group) {
        for (i = 0, o = g_Objects2; i < g_NumObjects2; i++, o++) {
            if (o->group == group)
                o->group = newgroup;
        }
        for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) {
            if (o->group == group && !(o->flags & 4)) {
                ChangeTeam(o, group, newgroup);
                o->group = newgroup;
            }
        }
        for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++) {
            if (o->group == group)
                o->group = newgroup;
        }
        CountAliveGroups();
    }
}

// 0x43ce50: gives a side to the objects of a group.
void SetGroupSide(int group, char side)
{
    OBJECT *o;
    int i;

    if (group) {
        for (i = 0, o = g_Objects2; i < g_NumObjects2; i++, o++) {
            if (o->group == group)
                o->side = side;
        }
        for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) {
            if (o->group == group)
                o->side = side;
        }
        for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++) {
            if (o->group == group)
                o->side = side;
        }
    }
}

#pragma auto_inline(off)

// 0x43cf00: tests that the player is out of the areas that he must stay
// in.
int PlayerOutOfArea(void)
{
    AREA *a;
    int i, found, inside;

    found = 0;
    inside = 0;
    if (g_PlayerState.player && (i = g_NumAreas) > 0) {
        for (a = g_Areas; i; i--, a++) {
            if (a->flags & 1) {
                found = 1;
                if (g_PlayerState.player->pos.x >= a->x1 && g_PlayerState.player->pos.x <= a->x2 &&
                    g_PlayerState.player->pos.y >= a->y1 && g_PlayerState.player->pos.y <= a->y2)
                    inside = 1;
            }
        }
        if (found)
            return !inside;
    }
    return 0;
}

#pragma auto_inline(on)

// 0x43cf80
void ResetOutTime(void)
{
    g_OutTime = 0;
}

// 0x43cf90: counts the frames that the player is out of his areas.
void UpdateOutTime(void)
{
    if (PlayerOutOfArea())
        g_OutTime++;
    else
        g_OutTime = 0;
}

// 0x43cfb0
int OutTime(void)
{
    return g_OutTime;
}

// 0x43cfc0: tests that an object of a group is in an area.
int GroupInArea(AREATEST *t)
{
    AREA *a;
    OBJECT *o;
    int x1, x2, y1, y2, group, z1, z2, i;

    a = &g_Areas[t->area];
    group = t->group;
    if (group) {
        x1 = a->x1;
        x2 = a->x2;
        y1 = a->y1;
        y2 = a->y2;
        if (!(a->flags & 2)) {
            z1 = 0xc0000000;
            z2 = 0x40000000;
        } else {
            z1 = a->z1;
            z2 = a->z2;
        }
        for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) {
            if (o->group == group && o->pos.x >= x1 && o->pos.x <= x2 &&
                o->pos.y >= y1 && o->pos.y <= y2 && o->pos.z >= z1 && o->pos.z <= z2)
                return 1;
        }
        for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++) {
            if (o->group == group && o->pos.x >= x1 && o->pos.x <= x2 &&
                o->pos.y >= y1 && o->pos.y <= y2 && o->pos.z >= z1 && o->pos.z <= z2)
                return 1;
        }
    }
    return 0;
}

// 0x43d0e0: tests that a soldier of a group carries an object of another
// group.
int GroupCarries(int group, int carried)
{
    OBJECT *o;
    int i;

    if (group && carried) {
        for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) {
            if (o->used && o->holder && o->group == group && o->holder->group == carried)
                return 1;
        }
    }
    return 0;
}

// 0x43d150
void ClearTimedMarks(void)
{
    REPLAYMARK *m;
    int i;

    for (m = g_TimedMarks, i = 0xff; i; i--, m++)
        m->time = 0;
}

// 0x43d170
void AgeTimedMarks(void)
{
    REPLAYMARK *m;
    int i;

    for (m = g_TimedMarks, i = 0xff; i; i--, m++) {
        if (m->time)
            m->time--;
    }
}

// 0x43d190
void ClearMarks1(void)
{
    g_NumMarks1 = 0;
}

// 0x43d1a0
void ClearMarks2(void)
{
    g_NumMarks2 = 0;
}

// 0x43d1b0: adds a mark (a box of the size 2 r) to the replay.
void AddMarker(int x, int y, int z, int r, int kind, int flags, int perm, int value)
{
    VECTOR p;
    REPLAYMARK *m;

    p.x = x;
    p.y = y;
    p.z = z;
    if (!g_IsHost)
        return;
    if (flags & 4) {
        AddTimedMark(&p, r, kind, flags, perm, value, 0x1f);
        return;
    }
    if (perm) {
        if (g_NumMarks2 >= 0xff)
            return;
        m = &g_Marks2[g_NumMarks2++];
    } else {
        if (g_NumMarks1 >= 0xff)
            return;
        m = &g_Marks1[g_NumMarks1++];
    }
    m->flags = flags;
    m->kind = kind;
    m->x1 = x - r;
    m->x2 = x + r;
    m->y1 = y - r;
    m->y2 = y + r;
    m->z1 = z - r;
    m->z2 = z + r;
    m->value = value;
}

// 0x43d290: adds a mark that lasts time frames.
void AddTimedMark(VECTOR *p, int r, int kind, int flags, int perm, DFINT value, int time)
{
    REPLAYMARK *m;
    int i;

    if (!g_IsHost)
        return;
    for (m = g_TimedMarks, i = 0; i < 0xff; m++, i++) {
        if (!m->time) {
            m->flags = flags;
            m->kind = kind;
            m->x1 = p->x - r;
            m->x2 = p->x + r;
            m->y1 = p->y - r;
            m->y2 = p->y + r;
            m->z1 = p->z - r;
            m->z2 = p->z + r;
            m->value = value;
            m->time = time;
            return;
        }
    }
}

// 0x43d310: a soldier takes an object (a flag, a satchel...).
void TakeObject(OBJECT *holder, OBJECT *obj)
{
    if (obj->def) {
        holder->holder = obj;
        obj->unknown134 = (DFINT)holder;
        obj->flags |= 2;
        switch (obj->def->kind) {
        case 0xffb:
        case 0xffd:
        case 0xfff:
            break;
        default:
            PlaySound2(g_TakeSound, &holder->pos);
            return;
        }
        RemoveObjectScars(obj);
        obj->func224 = (OBJFN)OBJ_INT(obj->def, 0x12c);
        OBJ_INT(obj, 0x228) = OBJ_INT(obj->def, 0x130);
        FlagTaken(holder, obj);
        if (g_IsHost && g_Multiplayer) {
            if (g_FlagReturn >= 5) {
                obj->anim = g_FlagReturn;
                ServerDoor(obj);
                return;
            }
            obj->anim = 0xd2;
            ServerDoor(obj);
        }
    }
}

// 0x43d3e0
void TryTakeObject(OBJECT *holder, OBJECT *obj)
{
    if (obj->def && (!g_Multiplayer || g_IsHost) && !obj->unknown134)
        TakeObject(holder, obj);
}

// 0x43d420: a soldier drops the object that he carries.
// near: the stack slots and the scratch registers of the two SinCos2 calls
// (retail: s1 in the home slot of holder, c1 -0xc, c2 -8, s2 -4; the angle
// in eax). Tried: the 24 orders of the declarations, an unsigned angle, s1
// and c1 in a block.
void DropObject(OBJECT *holder)
{
    OBJECT *o;
    int s2, c2, c1, s1;
    char *name;

    o = holder->holder;
    holder->holder = 0;
    if (o) {
        o->unknown134 = 0;
        o->flags &= ~0x12;
        if (holder->flags & 0x10)
            o->flags |= 0x10;
        if (holder->flags & 4)
            o->pos.z = !(holder->flags & 0x10) ? GroundHeight(o->pos.x, o->pos.y) : holder->pos.z;
        SinCos2(holder->yaw, &s1, &c1);
        SinCos2(holder->pitch, &s2, &c2);
        o->motion[0] = 0;
        o->motion[1] = 0;
        o->motion[2] = FixedMul22(0x400, s2);
        OBJ_INT(o, 0x228) = 0;
        OBJ_CHAR(o, 0x125) = 0x10;
        o->func224 = FallObject;
        o->yaw = holder->yaw + 0x40000000;
        o->pos.x = holder->pos.x;
        o->pos.y = holder->pos.y;
        o->pos.z = holder->pos.z + 0x4000;
        *(ARTYPOS *)((char *)o + 0x234) = *(ARTYPOS *)((char *)holder + 0x234);
        FindObjectPlane(o);
        if (o->def) {
            name = (char *)o->def + 0x5c9;
            if (name)
                PlaySoundDelayed(FindSoundSet(name, g_SoundBank), &holder->pos, holder);
            if (g_IsHost && g_Multiplayer)
                ServerDoor(o);
        }
    }
}

// 0x43d570: kills the objects of a group.
void KillGroup(int group)
{
    EVENT *e;
    OBJECT *o;
    int i;

    e = GetEvent();
    if (group) {
        for (i = 0, o = g_Objects2; i < g_NumObjects2; i++, o++) {
            if (o->group == group) {
                o->health = 0;
                *(int *)&e->damage = 0;
                *(int *)((char *)e + 0x44) = 0;
                o->func22c(o, 1, 0);
            }
        }
        for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++) {
            if (o->group == group) {
                o->health = 0;
                *(int *)&e->damage = 0;
                *(int *)((char *)e + 0x44) = 0;
                o->func22c(o, 1, 0);
            }
        }
        for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++) {
            if (o->group == group) {
                o->health = 0;
                *(int *)&e->damage = 0;
                *(int *)((char *)e + 0x44) = 0;
                o->func22c(o, 1, 0);
            }
        }
    }
}

// 0x43d680: loads the item 0x770.
void LoadItem770(void)
{
    g_7f569c = FindObjDef(0x770);
    LoadItem(g_7f569c);
}

}
