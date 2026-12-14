// mapfile.cpp -- the map file of a mission (.bmx: the saved game; the
// sections of the teams, the brains, the lights...) and the numbers of the
// objects in it.
// Reconstructed for dfsrc from dfbhd.exe (0x46e1a0..0x471ef0). The name of
// the file is ours.

#include "dfint.h"
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "nlib.h"
#include "action.h"
#include "objtype.h"
#include "world.h"
#include "server.h"
#include "trace.h"

struct TEAMSAVE;
struct BRAINSAVE;

void LoadTeams(TEAMSAVE *s, unsigned int size);              // 0x40ee50 (aiteam.cpp)
void LoadBrains(BRAINSAVE *s, unsigned int size);            // 0x409d30 (aibrain.cpp)

struct TRIGGER;
struct TRIGACTION;
struct GAMESTATS;
extern int g_NumTriggers;                                    // 0x8172dc (triggers.cpp)
extern TRIGGER *g_Triggers;                                  // 0x8172e0
extern TRIGACTION *g_Conds;                                  // 0x8172e8
extern TRIGACTION *g_Actions;                                // 0x8172f0
extern int g_7fc4c4;                                         // 0x7fc4c4
extern int g_8172d8;                                         // 0x8172d8
extern int g_80dacc;                                         // 0x80dacc
extern int g_80e0d0;                                         // 0x80e0d0
extern int g_626008;                                         // 0x626008 (triggers.cpp)
extern int g_Frame;                                          // 0x9f374c (gameloop.cpp)
extern GAMESTATS g_Stats;                                    // 0x9eaa30 (srvgame.cpp)
extern int g_NumConds;                                       // 0x8172e4 (triggers.cpp)
extern int g_NumActions;                                     // 0x8172ec
extern char g_9f1f62[];                                      // 0x9f1f62, the name of the map
int SaveTeams(TEAMSAVE *s);                                  // 0x40ed70 (aiteam.cpp)
int SaveBrains(BRAINSAVE *s);                                // 0x409cb0 (aibrain.cpp)

extern "C" {
int ReadSaveGame(char *name);
unsigned char WriteSaveGame(char *name, char *slot);
char *MenuText(char *section, char *key);                    // 0x4b4e50 (gameloop.cpp)
int GetNodeVars(int *vars);                                  // 0x4084b0 (ainode.cpp)
void ScriptSave(void *s);                                    // 0x496ae0 (script.cpp: a SCRIPTSTATE)
struct RADIOMSG;
extern "C++" void SaveRadio(RADIOMSG *s);                                     // 0x443550 (radiomsg.cpp: a RADIOMSG)
void SaveMusic(void *save);                                  // 0x5610f0 (a VMSAVE)
int SaveHudState(void *file, void *dir);                     // 0x50bfa0 (hud.cpp: a SAVEDIR)
void GetSky(void *sky);                                      // 0x4f6130 (sky.cpp: a SKYINFO)
void GetLightScales(int *out);                               // 0x50c040 (lights.cpp)
extern "C++" void SaveViewPcx(char *name);                                // 0x536550 (shadow.cpp)
void fmem_TempFree(void *p);                                 // 0x5639f0
int ReadObjectSections(HANDLE f, char *header);
int ReadRoundsSection(HANDLE f, char *header);
int GetUnknown70dde0(void);                                  // 0x416b00 (items.cpp)
void SetNodeVars(int *vars, int size);                       // 0x4084e0 (ainode.cpp)
extern "C++" void LoadRadio(RADIOMSG *s);                                     // 0x443650 (dlgitems.cpp: a RADIOMSG)
void ScriptLoad(void *s);                                    // 0x496b00 (script.cpp: a SCRIPTSTATE)
void SetSky(void *sky);                                      // 0x4f6110 (sky.cpp: a SKYINFO)
int LoadHudState(void *file, void *dir);                     // 0x50bf40 (hud.cpp: a SAVEDIR)
void LoadMusic(void *save);                                  // 0x561100 (a VMSAVE)
int RecordToObject(char *rec, OBJECT *obj);
void LoadVehicleAI(OBJECT *obj, char *rec);                  // 0x457740 (explode.cpp)
void FreeObject(OBJECT *obj);                                // 0x4418b0
void FindObjectPlane(OBJECT *obj);                           // 0x475460 (bms.cpp)
int ObjectToRecord(char *rec, OBJECT *obj);
int IsObject(OBJECT *obj);                                   // 0x43c120 (savegame.cpp)
void SaveVehicleAI(char *rec, OBJECT *obj);                  // 0x4574b0 (explode.cpp)
void VehSinkObject(OBJECT *obj);                             // 0x459920 (explode.cpp)
void ShipSinkObject(OBJECT *obj);                            // 0x459b40
void ShipBurnSink(OBJECT *obj);                             // 0x459f90
void ShipBurnObject(OBJECT *obj);                            // 0x45a870
void VehFallObject(OBJECT *obj);                             // 0x459760 (explode.cpp)
void FallMove(OBJECT *obj);                                  // 0x457ea0 (explode.cpp)
void SetLightScales(int *in);                                // 0x50c070 (lights.cpp)

void SetObjectFns(char *tag, OBJDEF *def);
DFINT ObjectNumber(OBJECT *obj);
OBJECT *ObjectByNumber(DFINT n);
int LoadMapFile(void *data, char *name, int kind);
int ReadTeamsSection(HANDLE f, char *header);
int ReadBrainsSection(HANDLE f, char *header);
int ReadLightsSection(HANDLE f, char *header);
int ReadAmmoSection(HANDLE f, char *header);
int ReadWeaponsSection(HANDLE f, char *header);
WEAPONDEF *FindWeaponDef(DFINT id);                            // 0x4cabe0 (weapon.cpp)
WEAPON *FindWeapon(WEAPONDEF *def, WEAPON *slots, OBJECT *owner); // 0x4cac10 (weapon.cpp: two parameters)
int WeaponDefIndex(WEAPONDEF *def);                          // 0x4cad90 (weapon.cpp)
WEAPON *VehicleWeapon(OBJECT *obj);                          // 0x4d47b0 (arty.cpp)
void SetSlotAmmo(int slot, OBJECT *obj, int n);              // 0x4cd420 (weapon.cpp)
int SetAmmo(int n, int cls, OBJECT *obj);                    // 0x4cd7e0 (weapon.cpp)
OBJINFO *NewObjInfo(OBJECT *obj);                            // 0x416880 (items.cpp)
void ResetHealth(OBJECT *obj);                               // 0x441ad0
int LoadAnimMap(char *name, int magic, struct ANIMOBJ **obj); // 0x413260 (animmap.c)
void SetModelFns(void *model);                             // 0x414840
void NewAnimObj(OBJECT *obj);                             // 0x414960
void TouchObject(OBJECT *obj);                               // 0x441a80
void SetupObject(OBJECT *obj);                             // 0x415740

void SetObjectDef(int *rec, OBJECT *obj);
int WriteAmmoSection(HANDLE f, char *header);
int WriteAiSections(HANDLE f, char *header);
int WriteWeaponsSection(HANDLE f, char *header);
int WriteDoorsSection(HANDLE f, char *header);
int WriteRoundsSection(HANDLE f, char *header);
int WritePlayerSection(HANDLE f, char *header);
int ReadTriggerSections(HANDLE f, char *header);
int WriteTriggerSections(HANDLE f, char *header);
int ReadPlayerSection(HANDLE f, char *header);
WEAPONDEF *WeaponDef(int id);                                // 0x4cab90 (weapon.cpp)
int EwepEnter(OBJECT *obj, OBJECT *veh, unsigned char seat, int force); // 0x4d43f0 (arty.cpp)
int WriteObjectSections(HANDLE f, char *header);
int FindAmmoDef(char *name);                                 // 0x40f520 (ammodef.cpp)
struct AMMODEF *GetAmmoDef(int id);                          // 0x40f4f0 (ammodef.cpp)
}

// The section of the ammunition of the player in a saved map (0x550
// bytes).
struct AMMOSAVE {
    int rounds[250];                            // +0x000, in the clip of each weapon
    struct {
        int unknown00;
        int slot;                               // the clips of the ammo slot
        int ammo;                               // the rounds of the class
    } classes[30];                              // +0x3e8
};

// The functions of an object type by its tag (0x10 bytes): the update
// (OBJDEF+0x12c) and OBJDEF+0x130.
extern OBJFNS g_ObjFns[];                                    // 0x63b328 (itemdefs.cpp: "cmch", ...)
extern int g_NumObjFns;                                      // 0x63b4ec

// The functions of the map objects by their tag (the default table,
// after that of the game, g_ObjFns). The functions that have no name
// yet are UnknownXXXXXX.
extern "C" {
void dplay_Nop(void);                                        // 0x5382e0 (one copy of many empty functions)
void PlayAmbientSounds(void);                                // 0x46c3d0 (terrain.cpp)
void EwepPlace(void);                                    // 0x4d3ac0 (arty.cpp)
void FloatOnCarrier(void);                                   // 0x46d3e0 (terrain.cpp)
void LiftUpdate(void);                                       // 0x46d440 (terrain.cpp)
void Unknown46d670(void);                                    // 0x46d670 (terrain.cpp)
void Ele1Update(void);                                       // 0x467470 (itemdefs.cpp)
void GullFly(void);                                          // 0x46d6f0 (terrain.cpp)
void PrnhMove(void);                                         // 0x46df40 (terrain.cpp)
void SinkObject(void);                                       // 0x46d520 (terrain.cpp)
extern "C++" void PengMove(OBJECT *obj);                                    // 0x46d950 (terrain.cpp)
void DoorModelFns(void);                                     // 0x46d580 (terrain.cpp)
extern "C++" void PartUpdate(OBJECT *obj);                                       // 0x46c780 (terrain.cpp)
void RideCarrier(void);                                    // 0x46cc40 (terrain.cpp)
void SoldierInit2(void);                                     // 0x477310 (bms.cpp)
void SoldierUpdate2(void);                                   // 0x477350 (bms.cpp)
void PlayerSoldierUpdate(void);                              // 0x47ca90 (bms.cpp)
void ObjectEffects(void);                                    // 0x46c230 (terrain.cpp)
void NadeMove(void);                                    // 0x4cf2c0 (projectile.cpp)
void RockMove(void);                                    // 0x4cfa80 (projectile.cpp)
void SchlMove(void);                                    // 0x4d1580 (projectile.cpp)
void ClymMove(void);                                    // 0x4d0710 (projectile.cpp)
extern "C++" void SquibMove(OBJECT *obj);                                    // 0x43ff30 (dlgitems.cpp)
}
#define OFN(f) ((OBJFN)(f))

OBJFNS g_MapObjFns[] = {                                     // 0x63bdf8
    { "null", OFN(dplay_Nop), 0 },
    { "envs", OFN(PlayAmbientSounds), 0 },
    { "ewep", OFN(EwepPlace), 0 },
    { "carg", OFN(FloatOnCarrier), 0 },
    { "loco", OFN(LiftUpdate), 0 },
    { "slgt", OFN(Unknown46d670), 0 },
    { "ele0", OFN(Ele1Update), 0 },
    { "sgul", OFN(GullFly), 0 },
    { "prnh", OFN(PrnhMove), 0 },
    { "para", OFN(SinkObject), 0 },
    { "peng", OFN(PengMove), 0 },
    { "door", OFN(DoorModelFns), 0 },
    { "towr", OFN(PartUpdate), 0 },
    { "genx", OFN(RideCarrier), 0 },
    { "org0", OFN(SoldierInit2), 0 },
    { "org1", OFN(SoldierUpdate2), 0 },
    { "org2", OFN(PlayerSoldierUpdate), 0 },
    { "upfx", OFN(ObjectEffects), 0 },
    { "nade", OFN(NadeMove), 0 },
    { "rock", OFN(RockMove), 0 },
    { "schl", OFN(SchlMove), 0 },
    { "clym", OFN(ClymMove), 0 },
    { "squib", OFN(SquibMove), 0 },
};
int g_NumMapObjFns = sizeof(g_MapObjFns) / sizeof(g_MapObjFns[0]); // 0x63bf68

extern OBJECT *g_Objects;                                    // 0x715900
extern OBJECT *g_ObjectsB;                                   // 0x715904
extern OBJECT *g_Objects2;                                   // 0x715908
extern OBJECT *g_PathObjects;                                // 0x71590c
extern int g_NumPathObjects;                                 // 0x70ddd8
extern OBJDEF *g_ObjDefs;                                    // 0x87a7c8
extern PLAYERSTATE g_PlayerState;                            // 0x96c290
extern DOOR g_Doors[0x9600];                                 // 0x87a7d8
extern unsigned int g_TrigBits7fbcc4[0x80][4];               // 0x7fbcc4 (triggers.cpp)
extern unsigned int g_TrigBits7fc4c8[0x80][2];               // 0x7fc4c8 (triggers.cpp)
extern unsigned int g_TrigBits80c8c8[0x80][4];               // 0x80c8c8 (triggers.cpp)
extern unsigned int g_TrigBits80d0c8[0x40][2];               // 0x80d0c8 (triggers.cpp)
extern unsigned int g_TrigBits80d2c8[0x80][2];               // 0x80d2c8 (triggers.cpp)
extern unsigned int g_TrigBits80d6c8[0x80][2];               // 0x80d6c8 (triggers.cpp)
extern unsigned int g_TrigBits80dad0[0x40][2];               // 0x80dad0 (triggers.cpp)
extern unsigned int g_TrigBits80dcd0[0x80][2];               // 0x80dcd0 (triggers.cpp)
extern unsigned int g_TrigBits80e0d4[0x80][4];               // 0x80e0d4 (triggers.cpp)
extern unsigned int g_TrigBits80e8d8[0x80][2];               // 0x80e8d8 (triggers.cpp)
extern unsigned int g_TrigBits816cd8[0x40][2];               // 0x816cd8 (triggers.cpp)
extern unsigned int g_TrigBits816ed8[0x80][2];               // 0x816ed8 (triggers.cpp)
// The bits of the paths of triggers.cpp, written as bytes.
extern int g_PathNodeBits[0x40 * 0x80];                      // 0x80ecd8
extern int g_PathScriptBits[0x80 * 0x80];                    // 0x7fc8c8
#define g_80ecd8 (*(char (*)[0x8000])g_PathNodeBits)
#define g_7fc8c8 (*(char (*)[0x10000])g_PathScriptBits)

// 0x46e1a0: the functions of def from its tag: the first table, then
// that of the map; else those of "null".
void SetObjectFns(char *tag, OBJDEF *def)
{
    int i;

    for (i = 0; i < g_NumObjFns; i++)
        if (!_stricmp(g_ObjFns[i].tag, tag)) {
            FIELD(def, 0x12c, OBJFN) = g_ObjFns[i].update;
            FIELD(def, 0x130, OBJFN) = g_ObjFns[i].fn130;
            return;
        }
    for (i = 0; i < g_NumMapObjFns; i++)
        if (!_stricmp(g_MapObjFns[i].tag, tag)) {
            FIELD(def, 0x12c, OBJFN) = g_MapObjFns[i].update;
            FIELD(def, 0x130, OBJFN) = g_MapObjFns[i].fn130;
            return;
        }
    FIELD(def, 0x12c, OBJFN) = g_MapObjFns[0].update;
    FIELD(def, 0x130, OBJFN) = g_MapObjFns[0].fn130;
}

// 0x46e270: the number of obj (1 for the first object), 0 for none.
DFINT ObjectNumber(OBJECT *obj)
{
    if (obj)
        return (unsigned int)((char *)obj - (char *)g_Objects) / sizeof(OBJECT) + 1;
    return 0;
}

// 0x46e2a0: the object of the number n (see ObjectNumber).
OBJECT *ObjectByNumber(DFINT n)
{
    if (n)
        return &g_Objects[n - 1];
    return 0;
}

// 0x46e2d0: the load of the map file name of the kind 0 or 1.
int LoadMapFile(void *data, char *name, int kind)
{
    if (kind == 0)
        return RecordToObject(name, (OBJECT *)data);
    if (kind == 1)
        return ObjectToRecord(name, (OBJECT *)data);
    return 0;
}

// The save functions of the object classes ("GENERIC", ...: 0x63bf78, the
// name of OBJDEF+0x134), ended by an empty name.
struct SAVEFN {
    char name[0x10];
    int (*fn)(OBJECT *obj, char *save, int event);
};

extern "C" {
int PowerupReset(void);                                      // 0x48c9f0 (powerup.cpp)
int SaveObjectLinks(void);                                   // 0x441da0 (dlgitems.cpp)
int SaveObjectLinks2(void);                                  // 0x441ea0 (dlgitems.cpp)
int LoadObjectInfo(void);                                    // 0x441ec0 (dlgitems.cpp)
int SaveGunner(void);                                        // 0x441f00 (dlgitems.cpp)
int SaveEffectObject(void);                                  // 0x442070 (dlgitems.cpp)
}
int LndmFn2(OBJECT *obj, int a, int b);                      // 0x4d54d0 (landmine.cpp)
int ClymFn(OBJECT *obj, int a, int b);                       // 0x4d06f0 (projectile.cpp)
#define SFN(f) ((int (*)(OBJECT *, char *, int))(f))

SAVEFN g_SaveFns[] = {                                       // 0x63bf78
    { "GENERIC", SFN(LoadMapFile) },
    { "POWERUP", SFN(PowerupReset) },
    { "ORGANIC", SFN(SaveObjectLinks) },
    { "PLAYER", SFN(SaveObjectLinks2) },
    { "HELO", SFN(LoadObjectInfo) },
    { "EMPLACE", SFN(SaveGunner) },
    { "LANDMINE", SFN(LndmFn2) },
    { "EXPLOSV", SFN(ClymFn) },
    { "MARKER", SFN(SaveEffectObject) },
    { "", 0 },
};

extern "C" int SaveObjectRecord(HANDLE f, OBJECT *obj, char *buf, DWORD size, int event); // 0x46e310

// 0x46e310: the record (0x5b4 bytes) of an object in the map file f: read
// (event 0: the object is the one of its number +0x20) or written (event
// 1), with the save function of its class.
int SaveObjectRecord(HANDLE f, OBJECT *obj, char *buf, DWORD size, int event)
{
    char local[0x5b4];
    SAVEFN *e;
    int (*fn)(OBJECT *, char *, int);
    OBJECT *o;
    char *name;
    char *rec;

    if (buf)
        rec = buf;
    else
        rec = local;
    fn = 0;
    if (event == 0) {
        DWORD n;

        ReadFile(f, rec, size, &n, 0);
        if (n != size)
            return 0;
        if (*(int *)(rec + 0x20))
            o = &g_Objects[*(int *)(rec + 0x20) - 1];
        else
            o = 0;
        SetObjectDef((int *)rec, o);
        if (o && o->def) {
            name = (char *)o->def + 0x134;
            if (*name) {
                for (e = g_SaveFns; e->name[0]; e++) {
                    if (!_stricmp(name, e->name)) {
                        fn = e->fn;
                        goto found;
                    }
                }
                fn = 0;
            }
        }
found:
        RecordToObject(rec, o);
        if (fn) {
            fn(o, rec, 0);
            return 1;
        }
    } else if (event == 1) {
        DWORD n;

        ObjectToRecord(rec, obj);
        if (obj && obj->def) {
            name = (char *)obj->def + 0x134;
            for (e = g_SaveFns; e->name[0]; e++) {
                if (!_stricmp(name, e->name)) {
                    if (e->fn)
                        e->fn(obj, rec, 1);
                    break;
                }
            }
        }
        WriteFile(f, rec, 0x5b4, &n, 0);
        if (n != 0x5b4)
            return 0;
    }
    return 1;
}

// A section of a saved game in its header: the offset in the file, the
// count and the size of the records.
#define SEC_OFS(h, o) FIELD(h, o, int)
#define SEC_LEN(h, o) (FIELD(h, (o) + 4, int) * FIELD(h, (o) + 8, int))
#ifdef DFSRC_MODERN
// The sizes of the sections come from the file. Retail reads them into
// its buffers without a test; the modern build stops the load when a size
// is larger than the buffer (RETAIL_BUGS.md).
#define SAVEFITS(m, cap) if ((DWORD)(m) > (DWORD)(cap)) goto done;
#define TRIGHALF(n) (n)
#define SAVEFITS0(m, cap) if ((DWORD)(m) > (DWORD)(cap)) return 0;
#else
#define SAVEFITS(m, cap)
#define TRIGHALF(n) ((n) / 2)   // retail writes the first half of 3 blocks
#define SAVEFITS0(m, cap)
#endif

// 0x46e4a0: the load of the saved game name: its header (the size first,
// the magic "701B" at +4, the version of the game at +0x38, the state of
// the triggers and the frame at +0x3c..+0x50), then the sections: the
// objects, the player, his ammunition and weapons, the two blocks of the
// AI, the triggers, their events (the pointers of each event are kept),
// conditions and actions, the doors (their states), the rounds, the
// statistics, the script, the radio, the music, the variables of the
// nodes, the HUD, the sky, the lights, the teams and the brains. The
// result is 1 when all of them load.
// near (1514 of 1509 bytes). Wave 4: retail calls the three section
// readers at the end (0x46ebb0, 0x46ea90, 0x46eb20); `#pragma
// auto_inline(off)` around them gives the calls. Wave 6 found: the length
// of a section is size * count in that order (SEC_LEN), the loop of the
// triggers is a `for` with the count (an `if` with a `do` loop makes VC6
// copy the body), the loop of the doors counts down with two pointers.
// Left: (1) retail has 0 in esi from the start (`xor %esi,%esi; mov
// %esi,-0x14(%ebp)`) and pushes esi for each 0 up to the load of
// SetFilePointer; it pushes edi after the test of the handle, and the
// first failure jumps to its own exit at the end (`mov %esi,%eax`); ours
// has `movl $0,-0x14(%ebp)`, pushes edi at the start and has a `ret` after
// the test. A second store of 0 (`n = 0`) gives the zero register, but
// retail has no such store. Tried: a goto to a second `return result` at
// the end, `i = 0` as the first argument of the 0s, result as an argument.
// (2) n is at -0xc and the pointer of the triggers in the slot of name
// (ours -4 and -0xc). (3) Retail loads the header values +0x3c, +0x40 and
// +0x44 before the first store, and +0x48 after it; ours loads +0x3c,
// +0x48, +0x40 (three locals for the first loads change nothing).
int ReadSaveGame(char *name)
{
    int result;
    DWORD size;
    DWORD n;
    int disk;
    HANDLE f;
    int i;
    int cnt;
    char *p;
    DWORD m;
    char trig[0x18];
    char header[0x428];
    char music[0x90];
    char radio[0x1a0];
    char sky[0xacc];
    char script[0x189c];
    unsigned char doors[0x9600];

    result = 0;
    disk = file_SetDiskFirst(1);
    f = CreateFileA(name, GENERIC_READ, 0, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
    if (f == INVALID_HANDLE_VALUE)
        return result;
    ReadFile(f, &size, 4, &n, 0);
    if (n != 4)
        goto done;
    SetFilePointer(f, 0, 0, FILE_BEGIN);
    SAVEFITS(size, sizeof(header))
    ReadFile(f, header, size, &n, 0);
    if (n != size)
        goto done;
    if (FIELD(header, 0x04, int) != 'B107')
        goto done;
    if (GetUnknown70dde0() != FIELD(header, 0x38, int))
        goto done;
    file_SetDiskFirst(disk);
    {
        int v3c = FIELD(header, 0x3c, int);
        int v40 = FIELD(header, 0x40, int);
        int v44 = FIELD(header, 0x44, int);

        g_7fc4c4 = v3c;
        g_80e0d0 = FIELD(header, 0x48, int);
        g_8172d8 = v40;
        g_80dacc = v44;
        g_626008 = FIELD(header, 0x4c, int);
        g_Frame = FIELD(header, 0x50, int);
    }
    if (!ReadObjectSections(f, header))
        goto done;
    if (!ReadPlayerSection(f, header))
        goto done;
    if (!ReadAmmoSection(f, header))
        goto done;
    if (!ReadWeaponsSection(f, header))
        goto done;
    m = SEC_LEN(header, 0x238);
    SetFilePointer(f, SEC_OFS(header, 0x238), 0, FILE_BEGIN);
    SAVEFITS(m, sizeof(g_PathNodeBits))
    ReadFile(f, g_PathNodeBits, m, (DWORD *)&disk, 0);
    if ((DWORD)disk != m)
        goto done;
    m = SEC_LEN(header, 0x248);
    SetFilePointer(f, SEC_OFS(header, 0x248), 0, FILE_BEGIN);
    SAVEFITS(m, sizeof(g_PathScriptBits))
    ReadFile(f, g_PathScriptBits, m, (DWORD *)&disk, 0);
    if ((DWORD)disk != m)
        goto done;
    if (!ReadTriggerSections(f, header))
        goto done;
    p = (char *)g_Triggers;
    SetFilePointer(f, SEC_OFS(header, 0x208), 0, FILE_BEGIN);
    for (disk = FIELD(header, 0x20c, int); disk; disk--) {
        memcpy(trig, p, sizeof(trig));
        SAVEFITS(FIELD(header, 0x210, int), sizeof(trig))
        ReadFile(f, p, FIELD(header, 0x210, int), &n, 0);
        if (n != FIELD(header, 0x210, DWORD))
            goto done;
        FIELD(p, 0x04, int) = FIELD(trig, 0x04, int);
        FIELD(p, 0x08, int) = FIELD(trig, 0x08, int);
        p += 0x18;
    }
    g_NumTriggers = FIELD(header, 0x20c, int);
    m = SEC_LEN(header, 0x218);
    SetFilePointer(f, SEC_OFS(header, 0x218), 0, FILE_BEGIN);
    ReadFile(f, g_Conds, m, &n, 0);
    if (n != m)
        goto done;
    m = SEC_LEN(header, 0x228);
    SetFilePointer(f, SEC_OFS(header, 0x228), 0, FILE_BEGIN);
    ReadFile(f, g_Actions, m, &n, 0);
    if (n != m)
        goto done;
    SetFilePointer(f, SEC_OFS(header, 0x258), 0, FILE_BEGIN);
    m = SEC_LEN(header, 0x258);
    SAVEFITS(m, sizeof(doors))
    ReadFile(f, doors, m, &n, 0);
    if (m != n)
        goto done;
    {
        DOOR *d = g_Doors;
        unsigned char *s = doors;

        SAVEFITS(FIELD(header, 0x25c, int), sizeof(doors))
        for (cnt = FIELD(header, 0x25c, int); cnt > 0; cnt--, d++, s++)
            if (d->obj)
                d->state = *s;
    }
    if (!ReadRoundsSection(f, header))
        goto done;
    m = SEC_LEN(header, 0x278);
    SetFilePointer(f, SEC_OFS(header, 0x278), 0, FILE_BEGIN);
    SAVEFITS(m, 0x84)   // g_Stats (GAMESTATS, items.cpp)
    ReadFile(f, &g_Stats, m, &n, 0);
    FIELD(&g_Stats, 0x7e, char)++;
    if (n != m)
        goto done;
    m = SEC_LEN(header, 0x288);
    SetFilePointer(f, SEC_OFS(header, 0x288), 0, FILE_BEGIN);
    SAVEFITS(m, sizeof(script))
    ReadFile(f, script, m, &n, 0);
    if (n != m)
        goto done;
    ScriptLoad(script);
    m = SEC_LEN(header, 0x2a8);
    SetFilePointer(f, SEC_OFS(header, 0x2a8), 0, FILE_BEGIN);
    SAVEFITS(m, sizeof(radio))
    ReadFile(f, radio, m, &n, 0);
    if (n != m)
        goto done;
    LoadRadio((RADIOMSG *)radio);
    m = SEC_LEN(header, 0x298);
    SetFilePointer(f, SEC_OFS(header, 0x298), 0, FILE_BEGIN);
    SAVEFITS(m, sizeof(music))
    ReadFile(f, music, m, &n, 0);
    if (n != m)
        goto done;
    LoadMusic(music);
    m = SEC_LEN(header, 0x2b8);
    SetFilePointer(f, SEC_OFS(header, 0x2b8), 0, FILE_BEGIN);
    if (m) {
        p = (char *)fmem_TempAlloc(m);
        if (!p)
            goto done;
        ReadFile(f, p, m, &n, 0);
        if (n != m) {
            fmem_TempFree(p);
            CloseHandle(f);
            return result;
        }
        SetNodeVars((int *)p, m);
        fmem_TempFree(p);
    }
    if (!LoadHudState(f, header))
        goto done;
    m = SEC_LEN(header, 0x2d8);
    SetFilePointer(f, SEC_OFS(header, 0x2d8), 0, FILE_BEGIN);
    SAVEFITS(m, sizeof(sky))
    ReadFile(f, sky, m, &n, 0);
    if (n != m)
        goto done;
    SetSky(sky);
    if (!ReadLightsSection(f, header))
        goto done;
    if (!ReadTeamsSection(f, header))
        goto done;
    if (!ReadBrainsSection(f, header))
        goto done;
    result = 1;
done:
    CloseHandle(f);
    return result;
}

// Retail calls the next three functions from ReadSaveGame: it does not
// inline them (the inline budget, docs/DFBHD.md).
#pragma auto_inline(off)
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
    SAVEFITS0(n, sizeof(scales))
    ReadFile(f, scales, n, (DWORD *)&header, 0);
    if ((int)header != n)
        return 0;
    SetLightScales(scales);
    return 1;
}
#pragma auto_inline(on)

// A round that is made again (0x2c bytes; client.h's SHOTREQ).
struct ROUNDREQ {
    PLACE *pl;                                  // +0x00
    OBJECT *obj;                                // +0x04
    int id;                                     // +0x08
    int def;                                    // +0x0c
    int bar;                                    // +0x10
    char c;                                     // +0x14
    int unknown18;                              // +0x18
    int unknown1c;                              // +0x1c
    int unknown20;                              // +0x20
    int unknown24;                              // +0x24
    int d;                                      // +0x28
};

// A round of a saved map (0x4c bytes).
struct ROUNDSAVE {
    DFINT owner;                                  // +0x00, its number
    int side;                                   // +0x04, of the owner
    int kind;                                   // +0x08, OBJDEF+0x30
    int flags;                                  // +0x0c
    int unknown10;                              // +0x10
    PLACE pl;                                   // +0x14
    int motion[6];                              // +0x2c
    int delay;                                  // +0x44
    int id;                                     // +0x48
};

extern unsigned short g_RoundId;                             // 0x9d7a7c (glass.cpp)

extern "C" {
int ReadRoundsSection(HANDLE f, char *header);               // 0x46ec20
int FireShot(ROUNDREQ *req);                            // 0x48e2c0
OBJECT *GetRounds(void);                                     // 0x48e210
}

// 0x46ec20: near: the size is retail's. One instruction is at a different
// place: retail computes the address of the place (`lea -0x34(%ebx),%ecx`)
// after the load of r->id and after the `lea` of the request; ours
// computes it before the store of g_RoundId. Tried: id before pl (2 bytes
// less), g_RoundId first, obj after pl or after g_RoundId. Wave 5: the
// store of the id before the store of the place, and the id through a
// local (the two move the base of the loop pointer from +0x48 to +0x14:
// worse). Not tried: the request filled by an inline function.
// The section of the rounds that fly (+0x138: the offset,
// +0x13c: the count, +0x140: the size of a record): each is fired again
// and gets its flags, motion and time. Retail reads the definition of the
// owner also when the record has none (number 0).
int ReadRoundsSection(HANDLE f, char *header)
{
    ROUNDREQ req;
    char *buf;
    DWORD got;
    ROUNDSAVE *r;
    OBJECT *owner;
    OBJECT *o;
    unsigned int i;
    int n;
    int k;

#ifdef DFSRC_MODERN
    // the records are ROUNDSAVE, at most the 512 rounds (the file gives
    // the size and the count)
    if (FIELD(header, 0x140, int) != sizeof(ROUNDSAVE)
        || FIELD(header, 0x13c, unsigned int) > 512)
        return 0;
#endif
    n = FIELD(header, 0x140, int) * FIELD(header, 0x13c, int);
    buf = (char *)fmem_AllocNamed(n, 0x10, 0, "temp rounds");
    if (!buf)
        return 0;
    SetFilePointer(f, FIELD(header, 0x138, int), 0, FILE_BEGIN);
    ReadFile(f, buf, n, &got, 0);
#ifdef DFSRC_MODERN
    if (got != (DWORD)n) {
        fmem_Free(buf);         // retail does not free it (RETAIL_BUGS.md)
        return 0;
    }
#else
    if (got != (DWORD)n)
        return 0;
#endif
    for (i = 0; i < FIELD(header, 0x13c, unsigned int); i++) {
        r = (ROUNDSAVE *)buf + i;
#ifdef DFSRC_MODERN
        if (r->owner < 0 || r->owner > 256 + 1200 + 1200)
            continue;
#endif
        if (r->owner)
            owner = &g_Objects[r->owner - 1];
        else
            owner = 0;
#ifdef DFSRC_MODERN
        // a record without an owner (retail reads its definition at the
        // address 0x24: RETAIL_BUGS.md)
        if (!owner || !owner->def)
            continue;
#else
        if (!owner->def)
            continue;
#endif
        memset(&req, 0, sizeof(req));
        req.c = 0;
        g_RoundId = 0xffff;
        req.obj = owner;
        req.pl = &r->pl;
        req.id = r->id;
        req.def = 0;
        req.bar = 0;
        req.unknown18 = 0;
        req.unknown1c = 0;
        req.unknown20 = 0;
        req.unknown24 = 0;
        req.d = 0;
        k = FireShot(&req);
        if (k) {
            o = &GetRounds()[k];
            o->flags = r->flags;
            OBJ_FIELD(o, int, 0xd8) = r->unknown10;
            memcpy(o->motion, r->motion, sizeof(r->motion));
            o->delay = r->delay;
        }
    }
    fmem_Free(buf);
    return 1;
}

// 0x46ed90: the twelve blocks of the bits of the triggers (triggers.cpp)
// of a saved map: for each, the header gives the place, the count and the
// size of an element.
int ReadTriggerSections(HANDLE f, char *header)
{
    DWORD n;
    DWORD size;

    size = FIELD(header, 0x150, int) * FIELD(header, 0x14c, int);
    SetFilePointer(f, FIELD(header, 0x148, int), 0, FILE_BEGIN);
    SAVEFITS0(size, sizeof(g_TrigBits80dad0))
    ReadFile(f, g_TrigBits80dad0, size, &n, 0);
    if (n != size)
        return 0;
    size = FIELD(header, 0x160, int) * FIELD(header, 0x15c, int);
    SetFilePointer(f, FIELD(header, 0x158, int), 0, FILE_BEGIN);
    SAVEFITS0(size, sizeof(g_TrigBits80d0c8))
    ReadFile(f, g_TrigBits80d0c8, size, &n, 0);
    if (n != size)
        return 0;
    size = FIELD(header, 0x170, int) * FIELD(header, 0x16c, int);
    SetFilePointer(f, FIELD(header, 0x168, int), 0, FILE_BEGIN);
    SAVEFITS0(size, sizeof(g_TrigBits816cd8))
    ReadFile(f, g_TrigBits816cd8, size, &n, 0);
    if (n != size)
        return 0;
    size = FIELD(header, 0x180, int) * FIELD(header, 0x17c, int);
    SetFilePointer(f, FIELD(header, 0x178, int), 0, FILE_BEGIN);
    SAVEFITS0(size, sizeof(g_TrigBits816ed8))
    ReadFile(f, g_TrigBits816ed8, size, &n, 0);
    if (n != size)
        return 0;
    size = FIELD(header, 0x190, int) * FIELD(header, 0x18c, int);
    SetFilePointer(f, FIELD(header, 0x188, int), 0, FILE_BEGIN);
    SAVEFITS0(size, sizeof(g_TrigBits80dcd0))
    ReadFile(f, g_TrigBits80dcd0, size, &n, 0);
    if (n != size)
        return 0;
    size = FIELD(header, 0x1a0, int) * FIELD(header, 0x19c, int);
    SetFilePointer(f, FIELD(header, 0x198, int), 0, FILE_BEGIN);
    SAVEFITS0(size, sizeof(g_TrigBits7fc4c8))
    ReadFile(f, g_TrigBits7fc4c8, size, &n, 0);
    if (n != size)
        return 0;
    size = FIELD(header, 0x1b0, int) * FIELD(header, 0x1ac, int);
    SetFilePointer(f, FIELD(header, 0x1a8, int), 0, FILE_BEGIN);
    SAVEFITS0(size, sizeof(g_TrigBits80d2c8))
    ReadFile(f, g_TrigBits80d2c8, size, &n, 0);
    if (n != size)
        return 0;
    size = FIELD(header, 0x1c0, int) * FIELD(header, 0x1bc, int);
    SetFilePointer(f, FIELD(header, 0x1b8, int), 0, FILE_BEGIN);
    SAVEFITS0(size, sizeof(g_TrigBits80d6c8))
    ReadFile(f, g_TrigBits80d6c8, size, &n, 0);
    if (n != size)
        return 0;
    size = FIELD(header, 0x1d0, int) * FIELD(header, 0x1cc, int);
    SetFilePointer(f, FIELD(header, 0x1c8, int), 0, FILE_BEGIN);
    SAVEFITS0(size, sizeof(g_TrigBits80e8d8))
    ReadFile(f, g_TrigBits80e8d8, size, &n, 0);
    if (n != size)
        return 0;
    size = FIELD(header, 0x1e0, int) * FIELD(header, 0x1dc, int);
    SetFilePointer(f, FIELD(header, 0x1d8, int), 0, FILE_BEGIN);
    SAVEFITS0(size, sizeof(g_TrigBits7fbcc4))
    ReadFile(f, g_TrigBits7fbcc4, size, &n, 0);
    if (n != size)
        return 0;
    size = FIELD(header, 0x1f0, int) * FIELD(header, 0x1ec, int);
    SetFilePointer(f, FIELD(header, 0x1e8, int), 0, FILE_BEGIN);
    SAVEFITS0(size, sizeof(g_TrigBits80c8c8))
    ReadFile(f, g_TrigBits80c8c8, size, &n, 0);
    if (n != size)
        return 0;
    size = FIELD(header, 0x200, int) * FIELD(header, 0x1fc, int);
    SetFilePointer(f, FIELD(header, 0x1f8, int), 0, FILE_BEGIN);
    SAVEFITS0(size, sizeof(g_TrigBits80e0d4))
    ReadFile(f, g_TrigBits80e0d4, size, &n, 0);
    return n == size;
}

// 0x46f0d0: the section of the ammunition of the player (the header gives
// its offset at +0x128, the size of a record at +0x12c and their count at
// +0x130): the ammunition of each class and the rounds in the clips.
int ReadAmmoSection(HANDLE f, char *header)
{
    DWORD n;
    SVRPLAYER *pl;
    int size;
    int i;
    AMMOSAVE s;

    pl = FindPlayer(g_PlayerState.player);
    SetFilePointer(f, FIELD(header, 0x128, int), 0, FILE_BEGIN);
    size = FIELD(header, 0x130, int) * FIELD(header, 0x12c, int);
#ifdef DFSRC_MODERN
    // the size comes from the file: at most the record
    if (size < 0 || size > (int)sizeof(s))
        return 0;
#endif
    ReadFile(f, &s, size, &n, 0);
    if (n != (DWORD)size)
        return 0;
    for (i = 0; i < 30; i++) {
        SetSlotAmmo(i, g_PlayerState.player, s.classes[i].slot);
        SetAmmo(s.classes[i].ammo, i, g_PlayerState.player);
    }
    for (i = 0; i < 250; i++)
        if (pl->weapons[0][i].def && !pl->weapons[0][i].def->ammoslot)
            pl->weapons[0][i].rounds = s.rounds[i];
    return 1;
}

// 0x46f1b0: the section of the weapons of the player (the header gives
// its offset at +0x308, the size of a record at +0x30c and their count at
// +0x310; the weapon in the hands at +0x54): the 250 weapons with their
// definitions and owners from their numbers.
int ReadWeaponsSection(HANDLE f, char *header)
{
    WEAPON *w;
    DWORD n;
    int size;
    int i;
    WEAPON s[250];

    SetFilePointer(f, FIELD(header, 0x308, int), 0, FILE_BEGIN);
    size = FIELD(header, 0x310, int) * FIELD(header, 0x30c, int);
#ifdef DFSRC_MODERN
    // the size comes from the file: at most the array (the save game
    // sections do not test it in retail)
    if (size < 0 || size > (int)sizeof(s))
        return 0;
#endif
    ReadFile(f, s, size, &n, 0);
    if (n != (DWORD)size)
        return 0;
    for (i = 0; i < 250; i++) {
        s[i].owner = s[i].owner ? &g_Objects[(int)s[i].owner - 1] : 0;
        if (s[i].def)
            s[i].def = FindWeaponDef((DFINT)s[i].def);
    }
    memcpy(g_PlayerState.weapons, s, size);
    if (g_PlayerState.player->attach) {
        g_PlayerState.player->flags &= ~0x40;
        if (g_PlayerState.player->info->flags & 2)
            g_PlayerState.player->unknown164 = 0x5e;
        w = VehicleWeapon(g_PlayerState.player->attached);
        FIELD(g_PlayerState.player, 0xdc, WEAPON *) = w;
        g_PlayerState.player->weapondef = WeaponDefIndex(w->def);
        return 1;
    }
    if (FIELD(header, 0x54, int)) {
        WEAPONDEF *def = FindWeaponDef(FIELD(header, 0x54, int));

        FIELD(g_PlayerState.player, 0xdc, WEAPON *) = FindWeapon(def, g_PlayerState.weapons, g_PlayerState.player);
    }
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
                SetModelFns(obj->def->model);
                SetModelFns(FIELD(obj->def, 0xc8, void *));
                NewAnimObj(obj);
            }
            TouchObject(obj);
            obj->func22c = FIELD(obj->def, 0x10c, OBJFN);
            obj->func224 = FIELD(obj->def, 0x12c, OBJFN);
            FIELD(obj, 0x228, OBJFN) = FIELD(obj->def, 0x130, OBJFN);
            SetupObject(obj);
            if (FIELD(obj->def, 0x11c, OBJFN))
                ((void (*)(OBJECT *))FIELD(obj->def, 0x11c, OBJFN))(obj);
        }
    }
}

// The part of a record of the map at +0x1cc: its constructor is called
// before the records of the static things and the vehicles are read.
struct RECTAIL {
    int unknown00;
    RECTAIL();
};

extern int g_NumObjects;                                     // 0x683f10
extern int g_NumObjects2;                                    // 0x683f14
extern int g_NumObjectsB;                                    // 0x70dddc

extern "C" {
int ReadObjectSections(HANDLE f, char *header);              // 0x46fcd0
void SkipAnimation(OBJECT *obj);                             // 0x4809b0
}

// A field of a record of an object (OBJREC, 0x5b4 bytes): its place, its
// motion, its state, its objects as their numbers, the move of a death of
// a vehicle (OBJECT+0x224) as a number, the state of its AI (OBJINFO) and
// of its vehicle.
#define REC(r, off, type) FIELD(r, off, type)

// The count of the effects of the damage of the definition def.
inline int DamageEffects(OBJDEF *def)
{
    int n = 0;

    if (FIELD(def, 0x2c4, char) && def->category == 1)
        n = 1;
    if (FIELD(def, 0x2e4, char))
        n++;
    if (FIELD(def, 0x304, char))
        n++;
    if (FIELD(def, 0x166, char) == 1)
        n++;
    if (FIELD(def, 0x166, char) == 2)
        n++;
    if (FIELD(def, 0x166, char) == 3)
        n++;
    if (FIELD(def, 0x166, char) == 4)
        n++;
    if (FIELD(def, 0x166, char) == 5)
        n++;
    if (FIELD(def, 0x166, char) == 6)
        n++;
    if (FIELD(def, 0x166, char) == 7)
        n++;
    if (FIELD(def, 0x166, char) == 8)
        n++;
    if (FIELD(def, 0x166, char) == 10)
        n++;
    if (FIELD(def, 0x166, char) == 11)
        n++;
    return n;
}

// 0x46f460: obj from its record rec (see ObjectToRecord): its place, its
// motion, its state, its objects from their numbers, the move of a death
// of a vehicle, its AI and its vehicle; the plane under it. A dead object
// with effects of damage stops them (OBJECT+0x18c..+0x1cc); an object
// that has none (+0x28) is freed.
int RecordToObject(char *rec, OBJECT *obj)
{
    if (!obj)
        return 0;
    obj->place = REC(rec, 0x04, PLACE);
    obj->flags = REC(rec, 0x1c, int);
    if ((obj->flags & 4) && FIELD(obj, 0x30, int)) {
        obj->unknown2c = FIELD(obj, 0x30, int);
        FIELD(obj, 0x30, int) = 0;
    }
    obj->unknown50 = REC(rec, 0x2c, int);
    FIELD(obj, 0x54, PLACE) = REC(rec, 0x30, PLACE);
    FIELD(obj, 0x6c, PLACE) = REC(rec, 0x48, PLACE);
    FIELD(obj, 0x84, int) = REC(rec, 0x60, int);
    obj->health = REC(rec, 0x64, short);
    obj->group = (short)REC(rec, 0x90, int);
    obj->side = (char)REC(rec, 0x94, int);
    FIELD(obj, 0xe4, short) = REC(rec, 0x66, short);
    FIELD(obj, 0xe8, short) = REC(rec, 0x68, short);
    FIELD(obj, 0xea, short) = REC(rec, 0x6a, short);
    FIELD(obj, 0xec, short) = REC(rec, 0x6c, short);
    FIELD(obj, 0xee, short) = REC(rec, 0x6e, short);
    FIELD(obj, 0xf0, short) = REC(rec, 0x70, short);
    FIELD(obj, 0xf2, short) = REC(rec, 0x72, short);
    FIELD(obj, 0xfc, int) = REC(rec, 0x7c, int);
    FIELD(obj, 0x100, int) = REC(rec, 0x80, int);
    obj->hitmask = REC(rec, 0x84, int);
    obj->partmask = REC(rec, 0x88, int);
    FIELD(obj, 0x118, int) = REC(rec, 0x8c, int);
    FIELD(obj, 0x144, char) = REC(rec, 0x98, char);
    FIELD(obj, 0x146, short) = REC(rec, 0x9a, short);
    FIELD(obj, 0x148, short) = REC(rec, 0x9c, short);
    FIELD(obj, 0x14c, int) = REC(rec, 0xa0, int);
    FIELD(obj, 0x150, int) = REC(rec, 0xa4, int);
    FIELD(obj, 0x154, int) = REC(rec, 0xa8, int);
    FIELD(obj, 0x160, int) = REC(rec, 0xac, int);
    FIELD(obj, 0x164, int) = REC(rec, 0xb0, int);
    FIELD(obj, 0x168, int) = REC(rec, 0xb4, int);
    FIELD(obj, 0x218, int) = REC(rec, 0xb8, int);
    FIELD(obj, 0x244, int) = REC(rec, 0xbc, int);
    FIELD(obj, 0x284, char) = REC(rec, 0xc0, char);
    FIELD(obj, 0x294, int) = REC(rec, 0xc4, int);
    FIELD(obj, 0x178, int) = REC(rec, 0xc8, int);
    obj->pathid = REC(rec, 0x24, int);
    FIELD(obj, 0x16c, int) = REC(rec, 0xcc, int);
    FIELD(obj, 0x11c, short) = REC(rec, 0x510, short);
    FIELD(obj, 0x11e, short) = REC(rec, 0x512, short);
    FIELD(obj, 0x120, short) = REC(rec, 0x514, short);
    FIELD(obj, 0x122, short) = REC(rec, 0x516, short);
    FIELD(obj, 0x288, char) = REC(rec, 0x518, char);
    switch (REC(rec, 0x5ac, int)) {
    case 0:
        obj->func224 = 0;
        break;
    case 1:
        obj->func224 = (OBJFN)VehSinkObject;
        break;
    case 2:
        obj->func224 = (OBJFN)ShipSinkObject;
        break;
    case 3:
        obj->func224 = (OBJFN)ShipBurnSink;
        break;
    case 4:
        obj->func224 = (OBJFN)ShipBurnObject;
        break;
    case 5:
        obj->func224 = (OBJFN)VehFallObject;
        break;
    case 6:
        obj->func224 = (OBJFN)FallMove;
        break;
    }
    if (!REC(rec, 0x5b0, int))
        FIELD(obj, 0x228, int) = 0;
    if (REC(rec, 0x28, int))
        obj->health = -1;
    memcpy((char *)obj + 0x18c, rec + 0x51c, 0x90);
    if (REC(rec, 0xd0, int))
        FIELD(obj, 0x174, OBJECT *) = ObjectByNumber(REC(rec, 0xd0, int));
    else
        FIELD(obj, 0x174, int) = REC(rec, 0x78, int);
    FIELD(obj, 0x170, OBJECT *) = ObjectByNumber(REC(rec, 0xd4, int));
    FIELD(obj, 0x178, int) = REC(rec, 0xc8, int);
    obj->attached = ObjectByNumber(REC(rec, 0xdc, int));
    FIELD(obj, 0x134, OBJECT *) = ObjectByNumber(REC(rec, 0xe0, int));
    FIELD(obj, 0x138, OBJECT *) = ObjectByNumber(REC(rec, 0xe4, int));
    obj->carrier = ObjectByNumber(REC(rec, 0xe8, int));
    obj->partner = ObjectByNumber(REC(rec, 0xec, int));
    if (obj->info) {
        FIELD(obj->info, 0x38, int) = REC(rec, 0x130, int);
        FIELD(obj->info, 0xa4, int) = REC(rec, 0x124, int);
        FIELD(obj->info, 0xa8, int) = REC(rec, 0x128, int);
        FIELD(obj->info, 0xac, int) = REC(rec, 0x12c, int);
        FIELD(obj->info, 0x34, int) = REC(rec, 0xf0, int);
        FIELD(obj->info, 0x3c, int) = REC(rec, 0xf4, int);
        FIELD(obj->info, 0x40, int) = REC(rec, 0xf8, int);
        FIELD(obj->info, 0x44, int) = REC(rec, 0xfc, int);
        FIELD(obj->info, 0x48, int) = REC(rec, 0x100, int);
        FIELD(obj->info, 0x4c, int) = REC(rec, 0x104, int);
        FIELD(obj->info, 0x50, int) = REC(rec, 0x108, int);
        FIELD(obj->info, 0x54, int) = REC(rec, 0x10c, int);
        FIELD(obj->info, 0x58, int) = REC(rec, 0x110, int);
        FIELD(obj->info, 0x60, int) = REC(rec, 0x118, int);
        FIELD(obj->info, 0x64, int) = REC(rec, 0x11c, int);
        FIELD(obj->info, 0x68, int) = REC(rec, 0x120, int);
        FIELD(obj->info, 0xc8, int) = REC(rec, 0x134, int);
        FIELD(obj->info, 0xcc, int) = REC(rec, 0x138, int);
        FIELD(obj->info, 0xd0, int) = REC(rec, 0x13c, int);
        FIELD(obj->info, 0xd4, int) = REC(rec, 0x140, int);
        FIELD(obj->info, 0xd8, PLACE) = REC(rec, 0x144, PLACE);
        FIELD(obj->info, 0xf0, int) = REC(rec, 0x15c, int);
        FIELD(obj->info, 0xf4, int) = REC(rec, 0x160, int);
        FIELD(obj->info, 0xf8, char) = REC(rec, 0x164, char);
        FIELD(obj->info, 0x108, char) = REC(rec, 0x165, char);
        FIELD(obj->info, 0x109, char) = REC(rec, 0x166, char);
        FIELD(obj->info, 0x114, int) = REC(rec, 0x168, int);
        FIELD(obj->info, 0x118, int) = REC(rec, 0x16c, int);
        FIELD(obj->info, 0x11c, int) = REC(rec, 0x170, int);
        FIELD(obj->info, 0x120, int) = REC(rec, 0x174, int);
        FIELD(obj->info, 0x124, int) = REC(rec, 0x178, int);
        FIELD(obj->info, 0x128, int) = REC(rec, 0x17c, int);
        FIELD(obj->info, 0x12c, int) = REC(rec, 0x180, int);
        FIELD(obj->info, 0x130, int) = REC(rec, 0x184, int);
        FIELD(obj->info, 0x138, int) = REC(rec, 0x188, int);
        FIELD(obj->info, 0x13c, int) = REC(rec, 0x18c, int);
        FIELD(obj->info, 0x140, int) = REC(rec, 0x190, int);
        FIELD(obj->info, 0x154, short) = REC(rec, 0x198, short);
        FIELD(obj->info, 0x160, int) = REC(rec, 0x19c, int);
        FIELD(obj->info, 0x164, int) = REC(rec, 0x1a0, int);
        FIELD(obj->info, 0x168, VECTOR) = REC(rec, 0x1a4, VECTOR);
        FIELD(obj->info, 0x178, int) = REC(rec, 0x1b4, int);
        strncpy((char *)obj->info + 0x144, rec + 0x1bc, 0x10);
        if (FIELD(obj->info, 0x144, char) && strcmp((char *)obj->info + 0x144, "null")
            && obj->def && FIELD(obj->def, 0x11c, OBJFN))
            ((void (*)(OBJECT *))FIELD(obj->def, 0x11c, OBJFN))(obj);
        FIELD(obj->info, 0x5c, OBJECT *) = ObjectByNumber(REC(rec, 0x114, int));
        FIELD(obj->info, 0x158, short) = REC(rec, 0x194, short);
        FIELD(obj->info, 0x156, short) = REC(rec, 0x196, short);
        FIELD(obj->info, 0x17c, short) = REC(rec, 0x1b8, short);
        FIELD(obj->info, 0x17e, short) = REC(rec, 0x1ba, short);
        FIELD(obj->info, 0x178, int) = REC(rec, 0x1b4, int);
    }
    if (FIELD(obj, 0x34, int))
        LoadVehicleAI(obj, rec);
    FindObjectPlane(obj);
    if (DamageEffects(obj->def) && (obj->flags & 0xc)) {
        memset((char *)obj + 0x18c, 0, 0x10);
        memset((char *)obj + 0x19c, 0, 0x10);
        memset((char *)obj + 0x1ac, 0, 0x10);
        memset((char *)obj + 0x1bc, 0, 0x10);
    }
    if (REC(rec, 0x28, int))
        FreeObject(obj);
    return 1;
}

// 0x46fcd0: the records of the objects of a saved map: the soldiers
// (+0xf8: the offset, +0xfc: the count, +0x100: the size), the vehicles
// (+0xd8), the static things (+0xe8) and the path objects (+0x118).
int ReadObjectSections(HANDLE f, char *header)
{
    char rec[0x5b4];
    int size;
    int i;
    int n;

    if (FIELD(header, 0x100, unsigned int) > 0x5b4)
        return 0;
    SetFilePointer(f, FIELD(header, 0xf8, int), 0, FILE_BEGIN);
    n = FIELD(header, 0xfc, int);
    size = FIELD(header, 0x100, int);
    for (i = 0; i < n; i++) {
        if (!SaveObjectRecord(f, 0, rec, size, 0))
            return 0;
    }
    if (FIELD(header, 0xfc, int) + 1 > g_NumObjects)
        g_NumObjects = FIELD(header, 0xfc, int) + 1;
    for (i = 0; i < g_NumObjects; i++) {
        if (g_Objects[i].used)
            SkipAnimation(&g_Objects[i]);
    }
    SetFilePointer(f, FIELD(header, 0xd8, int), 0, FILE_BEGIN);
    n = FIELD(header, 0xdc, int);
    size = FIELD(header, 0xe0, int);
    ((RECTAIL *)(rec + 0x1cc))->RECTAIL::RECTAIL();
    for (i = 0; i < n; i++) {
        if (!SaveObjectRecord(f, 0, rec, size, 0))
            return 0;
    }
    if (FIELD(header, 0xdc, int) > g_NumObjects2)
        g_NumObjects2 = FIELD(header, 0xdc, int);
    SetFilePointer(f, FIELD(header, 0xe8, int), 0, FILE_BEGIN);
    n = FIELD(header, 0xec, int);
    size = FIELD(header, 0xf0, int);
    ((RECTAIL *)(rec + 0x1cc))->RECTAIL::RECTAIL();
    for (i = 0; i < n; i++) {
        if (!SaveObjectRecord(f, 0, rec, size, 0))
            return 0;
    }
    if (FIELD(header, 0xec, int) > g_NumObjectsB)
        g_NumObjectsB = FIELD(header, 0xec, int);
    SetFilePointer(f, FIELD(header, 0x118, int), 0, FILE_BEGIN);
    {
        int len = FIELD(header, 0x120, int);
        int count = FIELD(header, 0x11c, int);
        int k;

        for (k = 0; k < count; k++) {
            if (!SaveObjectRecord(f, 0, rec, len, 0))
                return 0;
        }
    }
    return 1;
}

// 0x46fee0
#pragma auto_inline(off)
RECTAIL::RECTAIL()
{
}
#pragma auto_inline(on)

// A record of an object in the map file (0x5b4 bytes; RECTAIL at +0x1cc
// has a constructor).
struct OBJREC {
    char head[0x1cc];
    RECTAIL tail;                               // +0x1cc
    char rest[0x5b4 - 0x1d0];
};

// The state of the player as the map file keeps it: the block of 0xe48
// bytes at 0x96c290 (g_PlayerState and the globals of player.cpp after
// it), with the objects as their numbers and the weapons as their places.
struct PLAYERSAVE {
    char data[0xe48];
};
#define PS_OBJ(s, off) FIELD(&(s), off, OBJECT *)
#define PS_INT(s, off) FIELD(&(s), off, int)

// 0x46fef0: the section of the player (see WritePlayerSection): the state
// of the player but his weapons, with the objects from their numbers; the
// record of the object of the player; his weapon (or the one that he had),
// the emplaced weapon that he controls, his grenades.
int ReadPlayerSection(HANDLE f, char *header)
{
    OBJREC rec;
    WEAPON *next;
    WEAPON *weapons;
    DFINT unknown0c;
    WEAPON *w;
    DWORD n;
    int i;
    PLAYERSAVE s;

    next = g_PlayerState.next;
    weapons = g_PlayerState.weapons;
    unknown0c = g_PlayerState.unknown0c;
    SetFilePointer(f, FIELD(header, 0x108, int), 0, FILE_BEGIN);
#ifdef DFSRC_MODERN
    if (FIELD(header, 0x110, DWORD) > sizeof(s))  // the size comes from the file
        return 0;
#endif
    ReadFile(f, &s, FIELD(header, 0x110, int), &n, 0);
    if (n != FIELD(header, 0x110, DWORD))
        return 0;
    memcpy(&g_PlayerState, &s, sizeof(s));
    g_PlayerState.next = next;
    g_PlayerState.weapons = weapons;
    g_PlayerState.unknown0c = unknown0c;
    PS_OBJ(g_PlayerState, 0x17c) = ObjectByNumber(PS_INT(g_PlayerState, 0x17c));
    PS_OBJ(g_PlayerState, 0x184) = ObjectByNumber(PS_INT(g_PlayerState, 0x184));
    g_PlayerState.grenades = 0;
    g_PlayerState.grenades2 = 0;
    for (i = 0; i < 8; i++) {
        PS_OBJ(g_PlayerState, 0x46c + i * 4) = ObjectByNumber(PS_INT(g_PlayerState, 0x46c + i * 4));
        PS_OBJ(g_PlayerState, 0x48c + i * 4) = ObjectByNumber(PS_INT(g_PlayerState, 0x48c + i * 4));
    }
    for (i = 0; i < g_PlayerState.unknown23c; i++)
        g_PlayerState.objects[i] = ObjectByNumber((DFINT)g_PlayerState.objects[i]);
    PS_OBJ(g_PlayerState, 0x448) = ObjectByNumber(PS_INT(g_PlayerState, 0x448));
    PS_OBJ(g_PlayerState, 0x240) = ObjectByNumber(PS_INT(g_PlayerState, 0x240));
    SaveObjectRecord(f, 0, (char *)&rec, sizeof(rec), 0);
    g_PlayerState.player = ObjectByNumber((DFINT)g_PlayerState.player);
    w = FIELD(g_PlayerState.player, 0xdc, WEAPON *);
    FIELD(g_PlayerState.player, 0xdc, WEAPON *) = FindWeapon(WeaponDef(g_PlayerState.player->weapondef), g_PlayerState.weapons, g_PlayerState.player);
    if (!FIELD(g_PlayerState.player, 0xdc, WEAPON *))
        FIELD(g_PlayerState.player, 0xdc, WEAPON *) = w;
    if (g_PlayerState.player->attached && (g_PlayerState.player->attached->def->flags & 0x20)) {
        EwepEnter(g_PlayerState.player, g_PlayerState.player->attached,
                  FIELD(g_PlayerState.player->attached, 0x212, unsigned char), 1);
        if (!FIELD(g_PlayerState.player, 0xdc, WEAPON *)->def)
            FIELD(g_PlayerState.player, 0xdc, WEAPON *)->def = WeaponDef(g_PlayerState.player->attached->weapondef);
    }
    if (PS_INT(s, 0x18))
        g_PlayerState.grenades2 = (DFINT)&g_PlayerState.weapons[PS_INT(s, 0x18)];
    if (PS_INT(s, 0x14))
        g_PlayerState.grenades = &g_PlayerState.weapons[PS_INT(s, 0x14)];
    return 1;
}

extern OBJECT g_Rounds[512];                                 // 0x983970 (rounds.cpp)

// The end of a failed save: the file is deleted.
#define SAVEFAIL { CloseHandle(f); DeleteFileA(name); return 4; }

// A section of a saved game in the header: its offset (where the file is),
// the count and the size of its records.
#define SEC_SET(h, o, n, size) \
    FIELD(h, o, int) = SetFilePointer(f, 0, 0, FILE_CURRENT); \
    FIELD(h, (o) + 4, int) = (n); \
    FIELD(h, (o) + 8, int) = (size)

// 0x470200: the save of the game into the file name (see ReadSaveGame):
// the header (the name of the map, the text slot (or the slot of the
// overlay), the version, the state of the triggers, the frame, the
// weapon), then all the sections; the header is written again at the end
// with the places of the sections. A map .bmx gets a picture of the view
// (.pcx). The result is 0, 1 when the game has no saves left, 3 when the
// file cannot be made and 4 when a write fails.
unsigned char WriteSaveGame(char *name, char *slot)
{
    HANDLE f;
    DWORD n;
    char *t;
    int lights[4];
    char header[0x428];
    char music[0x90];
    char radio[0x1a0];
    char sky[0xacc];
    char script[0x189c];

    if (!FIELD(&g_Stats, 0x7d, char))
        return 1;
    memset(header, 0, sizeof(header));
    memset(header + 0x58, 0xff, 0x80);
    memset(header + 0x328, 0xff, 0x100);
    FIELD(header, 0x00, int) = sizeof(header);
    FIELD(header, 0x04, int) = 'B107';
    sprintf(header + 0x08, g_9f1f62);
    if (slot && strlen(slot))
        strncpy(header + 0x20, slot, 0x17);
    else if ((t = MenuText("Overlays", "STROVER_SLOT")) != 0)
        strncpy(header + 0x20, t, 0x17);
    FIELD(header, 0x38, int) = GetUnknown70dde0();
    FIELD(header, 0x3c, int) = g_7fc4c4;
    FIELD(header, 0x40, int) = g_8172d8;
    FIELD(header, 0x44, int) = g_80dacc;
    FIELD(header, 0x48, int) = g_80e0d0;
    FIELD(header, 0x4c, int) = g_626008;
    FIELD(header, 0x50, int) = g_Frame;
    if (FIELD(g_PlayerState.player, 0xdc, WEAPON *) && FIELD(g_PlayerState.player, 0xdc, WEAPON *)->def)
        FIELD(header, 0x54, int) = FIELD(FIELD(g_PlayerState.player, 0xdc, WEAPON *)->def, 0x08, int);
    f = CreateFileA(name, GENERIC_READ | GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (f == INVALID_HANDLE_VALUE)
        return 3;
    WriteFile(f, header, sizeof(header), &n, 0);
    if (n != sizeof(header))
        SAVEFAIL
    if (!WriteObjectSections(f, header))
        SAVEFAIL
    if (!WritePlayerSection(f, header))
        SAVEFAIL
    if (!WriteAmmoSection(f, header))
        SAVEFAIL
    if (!WriteWeaponsSection(f, header))
        SAVEFAIL
    if (!WriteAiSections(f, header))
        SAVEFAIL
    if (!WriteTriggerSections(f, header))
        SAVEFAIL
    {
        DWORD m;
        DWORD w;

        SEC_SET(header, 0x208, g_NumTriggers, 0x18);
        WriteFile(f, g_Triggers, m = g_NumTriggers * 0x18, &w, 0);
        if (w != m)
            SAVEFAIL
    }
    {
        DWORD m;
        DWORD w;

        SEC_SET(header, 0x218, g_NumConds, 0x20);
        WriteFile(f, g_Conds, m = g_NumConds * 0x20, &w, 0);
        if (w != m)
            SAVEFAIL
    }
    {
        DWORD m;
        DWORD w;

        SEC_SET(header, 0x228, g_NumActions, 0x20);
        WriteFile(f, g_Actions, m = g_NumActions * 0x20, &w, 0);
        if (w != m)
            SAVEFAIL
    }
    if (!WriteDoorsSection(f, header))
        SAVEFAIL
    if (!WriteRoundsSection(f, header))
        SAVEFAIL
    FIELD(&g_Stats, 0x7d, char)--;
    {
        DWORD m;

        SEC_SET(header, 0x278, 1, 0x84);
        WriteFile(f, &g_Stats, 0x84, &m, 0);
        if (m != 0x84)
            SAVEFAIL
    }
    ScriptSave(script);
    {
        DWORD m;

        SEC_SET(header, 0x288, 1, sizeof(script));
        WriteFile(f, script, sizeof(script), &m, 0);
        if (m != sizeof(script))
            SAVEFAIL
    }
    SaveRadio((RADIOMSG *)radio);
    {
        DWORD m;

        SEC_SET(header, 0x2a8, 1, sizeof(radio));
        WriteFile(f, radio, sizeof(radio), &m, 0);
        if (m != sizeof(radio))
            SAVEFAIL
    }
    SaveMusic(music);
    {
        DWORD m;

        SEC_SET(header, 0x298, 1, sizeof(music));
        WriteFile(f, music, sizeof(music), &m, 0);
        if (m != sizeof(music))
            SAVEFAIL
    }
    {
        DWORD m;
        char *p;
        DWORD w;

        m = GetNodeVars(0);
        SEC_SET(header, 0x2b8, 1, m);
        if (m) {
            p = (char *)fmem_TempAlloc(m);
            if (p) {
                GetNodeVars((int *)p);
                WriteFile(f, p, m, &w, 0);
                fmem_TempFree(p);
            }
            if (!p || w != m)
                SAVEFAIL
        }
    }
    if (!SaveHudState(f, header))
        SAVEFAIL
    GetSky(sky);
    {
        DWORD m;

        SEC_SET(header, 0x2d8, 1, sizeof(sky));
        WriteFile(f, sky, sizeof(sky), &m, 0);
        if (m != sizeof(sky))
            SAVEFAIL
    }
    {
        DWORD m;
        char *p;
        DWORD w;

        m = SaveTeams(0);
        SEC_SET(header, 0x2f8, 1, m);
        if (m) {
            p = (char *)fmem_TempAlloc(m);
            if (p) {
                SaveTeams((TEAMSAVE *)p);
                WriteFile(f, p, m, &w, 0);
                fmem_TempFree(p);
            }
            if (!p || w != m)
                SAVEFAIL
        }
    }
    {
        DWORD m;
        char *p;
        DWORD w;

        m = SaveBrains(0);
        SEC_SET(header, 0x2e8, 1, m);
        if (m) {
            p = (char *)fmem_TempAlloc(m);
            if (p) {
                SaveBrains((BRAINSAVE *)p);
                WriteFile(f, p, m, &w, 0);
                fmem_TempFree(p);
            }
            if (!p || w != m)
                SAVEFAIL
        }
    }
    GetLightScales(lights);
    {
        DWORD m;

        SEC_SET(header, 0x318, 1, sizeof(lights));
        WriteFile(f, lights, sizeof(lights), &m, 0);
        if (m != sizeof(lights))
            SAVEFAIL
    }
    SetFilePointer(f, 0, 0, FILE_BEGIN);
    WriteFile(f, header, sizeof(header), &n, 0);
    if (n != sizeof(header))
        SAVEFAIL
    CloseHandle(f);
    char *p = strstr(_strlwr(name), ".bmx");
    if (p) {
        *p = 0;
        strcat(name, ".pcx");
        SaveViewPcx(name);
    }
    return 0;
}

// 0x470ab0: the rounds in flight (with a time and an update function).
int WriteRoundsSection(HANDLE f, char *header)
{
    DWORD n;
    int count;
    int i;
    int size;
    OBJECT *r;
    ROUNDSAVE *buf;
    ROUNDSAVE *p;

    count = 0;
    GetAmmoDef(FindAmmoDef("satchel"));
    GetAmmoDef(FindAmmoDef("claymore"));
    r = g_Rounds;
    for (i = 0; i < 512; i++, r++)
        if (r->delay && r->func224)
            count++;
    FIELD(header, 0x138, int) = SetFilePointer(f, 0, 0, FILE_CURRENT);
    FIELD(header, 0x13c, int) = count;
    FIELD(header, 0x140, int) = sizeof(ROUNDSAVE);
    size = count * sizeof(ROUNDSAVE);
    buf = (ROUNDSAVE *)fmem_AllocNamed(size, 0x10, 0, "temp rounds");
    if (!buf)
        return 0;
    memset(buf, 0, size);
    p = buf;
    r = g_Rounds;
    for (i = 0; i < 512; i++, r++) {
        if (r->delay && r->func224) {
            p->owner = ObjectNumber(FIELD(r, 0x134, OBJECT *));
#ifdef DFSRC_MODERN
            p->side = FIELD(r, 0x134, OBJECT *) ? FIELD(r, 0x134, OBJECT *)->side : 0;
#else
            p->side = FIELD(r, 0x134, OBJECT *)->side;
#endif
            p->kind = r->def->kind;
            p->flags = r->flags;
            p->unknown10 = FIELD(r, 0xd8, int);
            p->pl = r->place;
            memcpy(p->motion, r->motion, sizeof(p->motion));
            p->delay = r->delay;
            p->id = FIELD(r, 0x16c, int);
            p++;
        }
    }
    WriteFile(f, buf, size, &n, 0);
#ifdef DFSRC_MODERN
    fmem_Free(buf);             // also when the write fails (RETAIL_BUGS.md)
    return n == (DWORD)size;
#else
    if (n != (DWORD)size)
        return 0;
    fmem_Free(buf);
    return 1;
#endif
}

// 0x470c70: the twelve blocks of the bits of the triggers at the end of f
// (see ReadTriggerSections), with their places in the header.
// Retail bug: of the three blocks of 0x800 bytes (0x7fbcc4, 0x80c8c8,
// 0x80e0d4) it writes only the first half.
int WriteTriggerSections(HANDLE f, char *header)
{
    DWORD n;
    DWORD size;

    FIELD(header, 0x148, int) = SetFilePointer(f, 0, 0, FILE_CURRENT);
    FIELD(header, 0x14c, int) = sizeof(g_TrigBits80dad0) / 4;
    FIELD(header, 0x150, int) = 4;
    size = FIELD(header, 0x14c, int) * FIELD(header, 0x150, int);
    WriteFile(f, g_TrigBits80dad0, size, &n, 0);
    if (n != size)
        return 0;
    FIELD(header, 0x158, int) = SetFilePointer(f, 0, 0, FILE_CURRENT);
    FIELD(header, 0x15c, int) = sizeof(g_TrigBits80d0c8) / 4;
    FIELD(header, 0x160, int) = 4;
    WriteFile(f, g_TrigBits80d0c8, sizeof(g_TrigBits80d0c8), &n, 0);
    if (n != sizeof(g_TrigBits80d0c8))
        return 0;
    FIELD(header, 0x168, int) = SetFilePointer(f, 0, 0, FILE_CURRENT);
    FIELD(header, 0x16c, int) = sizeof(g_TrigBits816cd8) / 4;
    FIELD(header, 0x170, int) = 4;
    WriteFile(f, g_TrigBits816cd8, sizeof(g_TrigBits816cd8), &n, 0);
    if (n != sizeof(g_TrigBits816cd8))
        return 0;
    FIELD(header, 0x178, int) = SetFilePointer(f, 0, 0, FILE_CURRENT);
    FIELD(header, 0x17c, int) = sizeof(g_TrigBits816ed8) / 4;
    FIELD(header, 0x180, int) = 4;
    WriteFile(f, g_TrigBits816ed8, sizeof(g_TrigBits816ed8), &n, 0);
    if (n != sizeof(g_TrigBits816ed8))
        return 0;
    FIELD(header, 0x188, int) = SetFilePointer(f, 0, 0, FILE_CURRENT);
    FIELD(header, 0x18c, int) = sizeof(g_TrigBits80dcd0) / 4;
    FIELD(header, 0x190, int) = 4;
    WriteFile(f, g_TrigBits80dcd0, sizeof(g_TrigBits80dcd0), &n, 0);
    if (n != sizeof(g_TrigBits80dcd0))
        return 0;
    FIELD(header, 0x198, int) = SetFilePointer(f, 0, 0, FILE_CURRENT);
    FIELD(header, 0x19c, int) = sizeof(g_TrigBits7fc4c8) / 4;
    FIELD(header, 0x1a0, int) = 4;
    WriteFile(f, g_TrigBits7fc4c8, sizeof(g_TrigBits7fc4c8), &n, 0);
    if (n != sizeof(g_TrigBits7fc4c8))
        return 0;
    FIELD(header, 0x1a8, int) = SetFilePointer(f, 0, 0, FILE_CURRENT);
    FIELD(header, 0x1ac, int) = sizeof(g_TrigBits80d2c8) / 4;
    FIELD(header, 0x1b0, int) = 4;
    WriteFile(f, g_TrigBits80d2c8, sizeof(g_TrigBits80d2c8), &n, 0);
    if (n != sizeof(g_TrigBits80d2c8))
        return 0;
    FIELD(header, 0x1b8, int) = SetFilePointer(f, 0, 0, FILE_CURRENT);
    FIELD(header, 0x1bc, int) = sizeof(g_TrigBits80d6c8) / 4;
    FIELD(header, 0x1c0, int) = 4;
    WriteFile(f, g_TrigBits80d6c8, sizeof(g_TrigBits80d6c8), &n, 0);
    if (n != sizeof(g_TrigBits80d6c8))
        return 0;
    FIELD(header, 0x1c8, int) = SetFilePointer(f, 0, 0, FILE_CURRENT);
    FIELD(header, 0x1cc, int) = sizeof(g_TrigBits80e8d8) / 4;
    FIELD(header, 0x1d0, int) = 4;
    WriteFile(f, g_TrigBits80e8d8, sizeof(g_TrigBits80e8d8), &n, 0);
    if (n != sizeof(g_TrigBits80e8d8))
        return 0;
    FIELD(header, 0x1d8, int) = SetFilePointer(f, 0, 0, FILE_CURRENT);
#ifdef DFSRC_MODERN
    FIELD(header, 0x1dc, int) = sizeof(g_TrigBits7fbcc4) / 4;   // all of it (retail: the first half)
#else
    FIELD(header, 0x1dc, int) = sizeof(g_TrigBits7fbcc4) / 8;
#endif
    FIELD(header, 0x1e0, int) = 4;
    WriteFile(f, g_TrigBits7fbcc4, TRIGHALF(sizeof(g_TrigBits7fbcc4)), &n, 0);
    if (n != TRIGHALF(sizeof(g_TrigBits7fbcc4)))
        return 0;
    FIELD(header, 0x1e8, int) = SetFilePointer(f, 0, 0, FILE_CURRENT);
#ifdef DFSRC_MODERN
    FIELD(header, 0x1ec, int) = sizeof(g_TrigBits80c8c8) / 4;   // all of it (retail: the first half)
#else
    FIELD(header, 0x1ec, int) = sizeof(g_TrigBits80c8c8) / 8;
#endif
    FIELD(header, 0x1f0, int) = 4;
    WriteFile(f, g_TrigBits80c8c8, TRIGHALF(sizeof(g_TrigBits80c8c8)), &n, 0);
    if (n != TRIGHALF(sizeof(g_TrigBits80c8c8)))
        return 0;
    FIELD(header, 0x1f8, int) = SetFilePointer(f, 0, 0, FILE_CURRENT);
#ifdef DFSRC_MODERN
    FIELD(header, 0x1fc, int) = sizeof(g_TrigBits80e0d4) / 4;   // all of it (retail: the first half)
#else
    FIELD(header, 0x1fc, int) = sizeof(g_TrigBits80e0d4) / 8;
#endif
    FIELD(header, 0x200, int) = 4;
    WriteFile(f, g_TrigBits80e0d4, TRIGHALF(sizeof(g_TrigBits80e0d4)), &n, 0);
    return n == TRIGHALF(sizeof(g_TrigBits80e0d4));
}

// Retail calls this function from WriteSaveGame.
#pragma auto_inline(off)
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

#pragma auto_inline(on)

// 0x4710c0: the section of the ammunition of the player (one record of
// 0x550 bytes; see ReadAmmoSection).
// Retail bug: the clips of the ammo slots are taken for all 30 classes,
// but the player has 10 ammo slots: the classes 10..29 get the 20 ints
// after slotammo (the class of the soldier, ...).
int WriteAmmoSection(HANDLE f, char *header)
{
    DWORD n;
    SVRPLAYER *pl;
    int i;
    AMMOSAVE s;

    pl = FindPlayer(g_PlayerState.player);
    memset(&s, 0, sizeof(s));
    FIELD(header, 0x128, int) = SetFilePointer(f, 0, 0, FILE_CURRENT);
    FIELD(header, 0x12c, int) = 1;
    FIELD(header, 0x130, int) = sizeof(s);
    for (i = 0; i < 30; i++) {
#ifdef DFSRC_MODERN
        // 10 ammo slots; retail writes the 20 ints after them, which
        // SetSlotAmmo does not use (RETAIL_BUGS.md)
        s.classes[i].slot = i < 10 ? pl->slotammo[i] : 0;
#else
        s.classes[i].slot = pl->slotammo[i];
#endif
        s.classes[i].ammo = pl->ammo[i];
        s.classes[i].unknown00 = i;
    }
    for (i = 0; i < 250; i++)
        if (pl->weapons[0][i].def && !pl->weapons[0][i].def->ammoslot)
            s.rounds[i] = pl->weapons[0][i].rounds;
    WriteFile(f, &s, sizeof(s), &n, 0);
    return n == sizeof(s);
}

// Retail calls this function from WriteSaveGame.
#pragma auto_inline(off)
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

#pragma auto_inline(on)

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


// 0x471320: the section of the player (one record of 0xe48 bytes), then
// the record of the object of the player.
int WritePlayerSection(HANDLE f, char *header)
{
    int i;
    DWORD n;
    PLAYERSAVE s;

    FIELD(header, 0x108, int) = SetFilePointer(f, 0, 0, FILE_CURRENT);
    FIELD(header, 0x10c, int) = 1;
    FIELD(header, 0x110, int) = sizeof(s);
    memcpy(&s, &g_PlayerState, sizeof(s));
    memset(&FIELD(&s, 0x4b4, int), 0, 8 * sizeof(int));
    PS_INT(s, 0x1a4) = 0;
    PS_INT(s, 0x000) = ObjectNumber(PS_OBJ(s, 0x000));
    PS_INT(s, 0x17c) = ObjectNumber(PS_OBJ(s, 0x17c));
    PS_INT(s, 0x184) = ObjectNumber(PS_OBJ(s, 0x184));
    if (FIELD(&s, 0x14, WEAPON *))
        PS_INT(s, 0x14) = FIELD(&s, 0x14, WEAPON *)->def->slot * 25 + FIELD(&s, 0x14, WEAPON *)->def->index;
    if (FIELD(&s, 0x18, WEAPON *))
        PS_INT(s, 0x18) = FIELD(&s, 0x18, WEAPON *)->def->slot * 25 + FIELD(&s, 0x18, WEAPON *)->def->index;
    for (i = 0; i < 8; i++) {
        PS_INT(s, 0x46c + i * 4) = ObjectNumber(PS_OBJ(s, 0x46c + i * 4));
        PS_INT(s, 0x48c + i * 4) = ObjectNumber(PS_OBJ(s, 0x48c + i * 4));
    }
    PS_INT(s, 0x448) = ObjectNumber(PS_OBJ(s, 0x448));
    PS_INT(s, 0x240) = ObjectNumber(PS_OBJ(s, 0x240));
    for (i = 0; i < PS_INT(s, 0x23c); i++)
        PS_INT(s, 0x244 + i * 4) = ObjectNumber(PS_OBJ(s, 0x244 + i * 4));
    WriteFile(f, &s, sizeof(s), &n, 0);
    if (n != sizeof(s))
        return 0;
    return SaveObjectRecord(f, g_PlayerState.player, 0, 0, 1);
}

// The records of the count objects of objs that have a definition (or
// +0x298), not the player; -1 when a write fails.
inline int WriteObjects(HANDLE f, OBJECT *objs, int count)
{
    int n;
    int i;
    OBJECT *o;

    n = 0;
    o = objs;
    for (i = 0; i < count; i++, o++) {
        if ((o->def || FIELD(o, 0x298, int)) && g_PlayerState.player != o) {
            if (!SaveObjectRecord(f, o, 0, 0, 1))
                return -1;
            n++;
        }
    }
    return n;
}


// 0x471540: the record rec of obj (see RecordToObject).
int ObjectToRecord(char *rec, OBJECT *obj)
{
    OBJINFO *info;
    DFINT fn;

    memset(rec, 0, sizeof(OBJREC));
    REC(rec, 0x00, int) = obj->used;
    REC(rec, 0x04, PLACE) = obj->place;
    REC(rec, 0x1c, int) = obj->flags;
    REC(rec, 0x20, int) = ObjectNumber(obj);
    REC(rec, 0x24, int) = obj->pathid;
    REC(rec, 0x28, int) = FIELD(obj, 0x298, int);
    REC(rec, 0x2c, int) = obj->unknown50;
    REC(rec, 0x30, PLACE) = FIELD(obj, 0x54, PLACE);
    REC(rec, 0x48, PLACE) = FIELD(obj, 0x6c, PLACE);
    REC(rec, 0x60, int) = FIELD(obj, 0x84, int);
    REC(rec, 0x64, short) = obj->health;
    REC(rec, 0x90, int) = obj->group;
    REC(rec, 0x94, int) = obj->side;
    REC(rec, 0x66, short) = FIELD(obj, 0xe4, short);
    REC(rec, 0x68, short) = FIELD(obj, 0xe8, short);
    REC(rec, 0x6a, short) = FIELD(obj, 0xea, short);
    REC(rec, 0x6c, short) = FIELD(obj, 0xec, short);
    REC(rec, 0x6e, short) = FIELD(obj, 0xee, short);
    REC(rec, 0x70, short) = FIELD(obj, 0xf0, short);
    REC(rec, 0x72, short) = FIELD(obj, 0xf2, short);
    REC(rec, 0x7c, int) = FIELD(obj, 0xfc, int);
    REC(rec, 0x80, int) = FIELD(obj, 0x100, int);
    REC(rec, 0x84, int) = obj->hitmask;
    REC(rec, 0x88, int) = obj->partmask;
    REC(rec, 0x8c, int) = FIELD(obj, 0x118, int);
    REC(rec, 0x98, char) = FIELD(obj, 0x144, char);
    REC(rec, 0x9a, short) = FIELD(obj, 0x146, short);
    REC(rec, 0x9c, short) = FIELD(obj, 0x148, short);
    REC(rec, 0xa0, int) = FIELD(obj, 0x14c, int);
    REC(rec, 0xa4, int) = FIELD(obj, 0x150, int);
    REC(rec, 0xa8, int) = FIELD(obj, 0x154, int);
    REC(rec, 0xac, int) = FIELD(obj, 0x160, int);
    REC(rec, 0xb0, int) = FIELD(obj, 0x164, int);
    REC(rec, 0xb4, int) = FIELD(obj, 0x168, int);
    REC(rec, 0xb8, int) = FIELD(obj, 0x218, int);
    REC(rec, 0xbc, int) = FIELD(obj, 0x244, int);
    REC(rec, 0xc0, char) = FIELD(obj, 0x284, char);
    REC(rec, 0xc4, int) = FIELD(obj, 0x294, int);
    REC(rec, 0xcc, int) = FIELD(obj, 0x16c, int);
    REC(rec, 0x510, short) = FIELD(obj, 0x11c, short);
    REC(rec, 0x512, short) = FIELD(obj, 0x11e, short);
    REC(rec, 0x514, short) = FIELD(obj, 0x120, short);
    REC(rec, 0x516, short) = FIELD(obj, 0x122, short);
    REC(rec, 0x518, char) = FIELD(obj, 0x288, char);
    REC(rec, 0xc8, int) = FIELD(obj, 0x178, int);
    memcpy(rec + 0x51c, (char *)obj + 0x18c, 0x90);
    if ((obj->flags & 1) && FIELD(obj, 0x174, OBJECT *))
        REC(rec, 0xd0, int) = ObjectNumber(FIELD(obj, 0x174, OBJECT *));
    else
        REC(rec, 0x78, int) = FIELD(obj, 0x174, int);
    if (IsObject(FIELD(obj, 0x170, OBJECT *)))
        REC(rec, 0xd4, int) = ObjectNumber(FIELD(obj, 0x170, OBJECT *));
    REC(rec, 0xc8, int) = FIELD(obj, 0x178, int);
    REC(rec, 0xdc, int) = ObjectNumber(obj->attached);
    REC(rec, 0xe0, int) = ObjectNumber(FIELD(obj, 0x134, OBJECT *));
    REC(rec, 0xe4, int) = ObjectNumber(FIELD(obj, 0x138, OBJECT *));
    REC(rec, 0xe8, int) = ObjectNumber(obj->carrier);
    REC(rec, 0xec, int) = ObjectNumber(obj->partner);
    fn = (DFINT)obj->func224;
    if (!fn)
        REC(rec, 0x5ac, int) = 0;
    else if (fn == (int)VehSinkObject)
        REC(rec, 0x5ac, int) = 1;
    else if (fn == (int)ShipSinkObject)
        REC(rec, 0x5ac, int) = 2;
    else if (fn == (int)ShipBurnSink)
        REC(rec, 0x5ac, int) = 3;
    else if (fn == (int)ShipBurnObject)
        REC(rec, 0x5ac, int) = 4;
    else if (fn == (int)VehFallObject)
        REC(rec, 0x5ac, int) = 5;
    else if (fn == (int)FallMove)
        REC(rec, 0x5ac, int) = 6;
    else
        REC(rec, 0x5ac, int) = 0xffff;
    if (!FIELD(obj, 0x228, int))
        REC(rec, 0x5b0, int) = 0;
    else
        REC(rec, 0x5b0, int) = 0xffff;
    if (obj->info) {
        REC(rec, 0x130, int) = FIELD(obj->info, 0x38, int);
        REC(rec, 0x124, int) = FIELD(obj->info, 0xa4, int);
        REC(rec, 0x128, int) = FIELD(obj->info, 0xa8, int);
        REC(rec, 0x12c, int) = FIELD(obj->info, 0xac, int);
        REC(rec, 0xf0, int) = FIELD(obj->info, 0x34, int);
        REC(rec, 0xf4, int) = FIELD(obj->info, 0x3c, int);
        REC(rec, 0xf8, int) = FIELD(obj->info, 0x40, int);
        REC(rec, 0xfc, int) = FIELD(obj->info, 0x44, int);
        REC(rec, 0x100, int) = FIELD(obj->info, 0x48, int);
        REC(rec, 0x104, int) = FIELD(obj->info, 0x4c, int);
        REC(rec, 0x108, int) = FIELD(obj->info, 0x50, int);
        REC(rec, 0x10c, int) = FIELD(obj->info, 0x54, int);
        REC(rec, 0x110, int) = FIELD(obj->info, 0x58, int);
        REC(rec, 0x118, int) = FIELD(obj->info, 0x60, int);
        REC(rec, 0x11c, int) = FIELD(obj->info, 0x64, int);
        REC(rec, 0x120, int) = FIELD(obj->info, 0x68, int);
        REC(rec, 0x134, int) = FIELD(obj->info, 0xc8, int);
        REC(rec, 0x138, int) = FIELD(obj->info, 0xcc, int);
        REC(rec, 0x13c, int) = FIELD(obj->info, 0xd0, int);
        REC(rec, 0x140, int) = FIELD(obj->info, 0xd4, int);
        REC(rec, 0x144, PLACE) = FIELD(obj->info, 0xd8, PLACE);
        REC(rec, 0x15c, int) = FIELD(obj->info, 0xf0, int);
        REC(rec, 0x160, int) = FIELD(obj->info, 0xf4, int);
        REC(rec, 0x164, char) = FIELD(obj->info, 0xf8, char);
        REC(rec, 0x165, char) = FIELD(obj->info, 0x108, char);
        REC(rec, 0x166, char) = FIELD(obj->info, 0x109, char);
        REC(rec, 0x168, int) = FIELD(obj->info, 0x114, int);
        REC(rec, 0x16c, int) = FIELD(obj->info, 0x118, int);
        REC(rec, 0x170, int) = FIELD(obj->info, 0x11c, int);
        REC(rec, 0x174, int) = FIELD(obj->info, 0x120, int);
        REC(rec, 0x178, int) = FIELD(obj->info, 0x124, int);
        REC(rec, 0x17c, int) = FIELD(obj->info, 0x128, int);
        REC(rec, 0x180, int) = FIELD(obj->info, 0x12c, int);
        REC(rec, 0x184, int) = FIELD(obj->info, 0x130, int);
        REC(rec, 0x188, int) = FIELD(obj->info, 0x138, int);
        if (FIELD(obj->info, 0x134, int) && IsObject(FIELD(obj->info, 0x134, OBJECT *)))
            FIELD(obj->info, 0x134, int) = 0;
        REC(rec, 0x18c, int) = FIELD(obj->info, 0x13c, int);
        REC(rec, 0x190, int) = FIELD(obj->info, 0x140, int);
        REC(rec, 0x198, short) = FIELD(obj->info, 0x154, short);
        REC(rec, 0x19c, int) = FIELD(obj->info, 0x160, int);
        REC(rec, 0x1a0, int) = FIELD(obj->info, 0x164, int);
        REC(rec, 0x1a4, VECTOR) = FIELD(obj->info, 0x168, VECTOR);
        REC(rec, 0x1b4, int) = FIELD(obj->info, 0x178, int);
        strncpy(rec + 0x1bc, (char *)obj->info + 0x144, 0x10);
        REC(rec, 0x114, int) = ObjectNumber(FIELD(obj->info, 0x5c, OBJECT *));
        REC(rec, 0x194, short) = FIELD(obj->info, 0x158, short);
        REC(rec, 0x196, short) = FIELD(obj->info, 0x156, short);
        REC(rec, 0x1b8, short) = FIELD(obj->info, 0x17c, short);
        REC(rec, 0x1ba, short) = FIELD(obj->info, 0x17e, short);
        REC(rec, 0x1b4, int) = FIELD(obj->info, 0x178, int);
    }
    if (FIELD(obj, 0x34, int))
        SaveVehicleAI(rec, obj);
    return 1;
}

// 0x471cc0: the records of the objects of the map in f: the 256 objects
// of g_Objects, the 1200 of g_Objects2 and of g_ObjectsB; then the path
// objects that have an effect. The header gives the place and the count
// of each group.
int WriteObjectSections(HANDLE f, char *header)
{
    FIELD(header, 0xf8, int) = SetFilePointer(f, 0, 0, FILE_CURRENT);
    FIELD(header, 0x100, int) = 0x5b4;
    OBJECT *objs = g_Objects;
    DEBUGTRACE(header);
    if (-1 == (FIELD(header, 0xfc, int) = WriteObjects(f, objs, 0x100)))
        return 0;
    FIELD(header, 0xd8, int) = SetFilePointer(f, 0, 0, FILE_CURRENT);
    FIELD(header, 0xe0, int) = 0x5b4;
    if ((FIELD(header, 0xdc, int) = WriteObjects(f, g_Objects2, 0x4b0)) == -1)
        return 0;
    FIELD(header, 0xe8, int) = SetFilePointer(f, 0, 0, FILE_CURRENT);
    FIELD(header, 0xf0, int) = 0x5b4;
    if ((FIELD(header, 0xec, int) = WriteObjects(f, g_ObjectsB, 0x4b0)) == -1)
        return 0;
    FIELD(header, 0x118, int) = SetFilePointer(f, 0, 0, FILE_CURRENT);
    FIELD(header, 0x120, int) = 0x5b4;
    FIELD(header, 0x11c, int) = 0;
    {
        int i;
        OBJECT *o;

        o = g_PathObjects;
        for (i = 0; i < g_NumPathObjects; i++, o++) {
            if (o->effect) {
                if (!SaveObjectRecord(f, o, 0, 0, 1))
                    return 0;
                FIELD(header, 0x11c, int)++;
            }
        }
    }
    return 1;
}
